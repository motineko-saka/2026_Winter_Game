#include "NetBattle.h"
#include <algorithm>
#include "NetJson.h"
#include "../Object/Monster/MonsterParty.h"

std::vector<MonsterInstance> NetBattle::MakeTeam(const MonsterData& data, const std::vector<MonsterInstance>& party)
{
	std::vector<MonsterInstance> team;
	for (const MonsterInstance& src : party)
	{
		if (src.IsEgg() || data.GetMonster(src.monsterId) == nullptr)
		{
			continue;
		}
		MonsterInstance m = src;
		m.level = LEVEL;			// レベルは 50 に そろえる（上も 下も）
		MonsterParty::Heal(data, m);	// HP・状態異常・PP を ぜんぶ もとに もどす
		team.push_back(m);
		if (team.size() >= static_cast<size_t>(MonsterParty::PARTY_MAX))
		{
			break;
		}
	}
	return team;
}

void NetBattle::Start(const std::string& code, const std::string& myName, const MonsterData* data, const std::vector<MonsterInstance>& myTeam)
{
	data_ = data;
	// あいてが うけとる ものと まったく おなじに なるよう、セーブの 1行に して もどした ものを つかう
	myTeam_.clear();
	for (const MonsterInstance& m : myTeam)
	{
		MonsterInstance copy{};
		if (data_ != nullptr && MonsterParty::FromSaveLine(MonsterParty::ToSaveLine(m), *data_, copy))
		{
			myTeam_.push_back(copy);
		}
	}
	if (data_ != nullptr)
	{
		myTeam_ = MakeTeam(*data_, myTeam_);
	}
	oppTeam_.clear();
	myPicks_.clear();
	oppPicks_.clear();
	teamSent_ = false;
	random_ = code.empty();
	error_.clear();
	phase_ = Phase::CONNECTING;
	net_.Start("battle", code, myName);
}

std::string NetBattle::GetError(void) const
{
	return error_.empty() ? net_.GetError() : error_;
}

void NetBattle::Fail(const std::string& message)
{
	error_ = message;
	net_.Send("X");
	net_.Leave();
	phase_ = Phase::FAILED;
}

void NetBattle::Cancel(void)
{
	if (net_.GetState() == NetSession::State::MATCHED)
	{
		net_.Send("X");
	}
	net_.Leave();
	if (phase_ != Phase::FAILED)
	{
		phase_ = Phase::CANCELLED;
	}
}

void NetBattle::Update(void)
{
	net_.Update();
	if (phase_ == Phase::READY || phase_ == Phase::CANCELLED || phase_ == Phase::FAILED)
	{
		return;		// READY の あとは BattleScene が PopLine で うけとる
	}

	switch (net_.GetState())
	{
	case NetSession::State::FAILED:
		phase_ = Phase::FAILED;
		return;
	case NetSession::State::WAITING:
		phase_ = Phase::WAITING;
		return;
	case NetSession::State::MATCHED:
		if (!teamSent_)
		{
			// つながった：チームを 見せる
			std::string lines;
			for (const MonsterInstance& m : myTeam_)
			{
				if (!lines.empty())
				{
					lines += '\n';
				}
				lines += MonsterParty::ToSaveLine(m);
			}
			net_.Send("T" + NetJson::ToHex(lines));
			teamSent_ = true;
		}
		break;
	default:
		break;
	}

	std::string msg;
	while (phase_ != Phase::READY && net_.PopMessage(msg))
	{
		HandleMessage(msg);
		if (phase_ == Phase::CANCELLED || phase_ == Phase::FAILED)
		{
			return;
		}
	}

	// あいての チームが とどいたら えらぶ
	if (phase_ == Phase::CONNECTING || phase_ == Phase::WAITING)
	{
		if (!oppTeam_.empty() && teamSent_)
		{
			phase_ = Phase::TEAM;
		}
	}
	// 2人とも えらんだら はじめる
	if (phase_ == Phase::WAIT_PICK && !oppPicks_.empty())
	{
		phase_ = Phase::READY;
		return;
	}

	if (net_.GetState() == NetSession::State::CLOSED)
	{
		phase_ = Phase::CANCELLED;
	}
}

void NetBattle::HandleMessage(const std::string& msg)
{
	if (msg.empty())
	{
		return;
	}
	switch (msg[0])
	{
	case 'T':
	{
		std::string lines;
		if (!NetJson::FromHex(msg.substr(1), lines) || data_ == nullptr)
		{
			Fail("あいての データが おかしいので やめました");
			return;
		}
		std::vector<MonsterInstance> raw;
		size_t start = 0;
		while (start <= lines.size())
		{
			size_t end = lines.find('\n', start);
			if (end == std::string::npos)
			{
				end = lines.size();
			}
			MonsterInstance m{};
			if (end > start)
			{
				if (!MonsterParty::FromSaveLine(lines.substr(start, end - start), *data_, m))
				{
					Fail("あいての データが おかしいので やめました");
					return;
				}
				raw.push_back(m);
			}
			start = end + 1;
		}
		// こちらでも おなじ ように そろえる（2人で まったく おなじ データに する）
		oppTeam_ = MakeTeam(*data_, raw);
		if (oppTeam_.empty() || oppTeam_.size() != raw.size())
		{
			Fail("あいての チームが ルールに あっていません");
			return;
		}
		break;
	}
	case 'P':
	{
		std::vector<int> picks;
		size_t start = 1;
		while (start < msg.size())
		{
			size_t end = msg.find(',', start);
			if (end == std::string::npos)
			{
				end = msg.size();
			}
			try { picks.push_back(std::stoi(msg.substr(start, end - start))); } catch (...) { picks.clear(); break; }
			start = end + 1;
		}
		// かずと 番号を たしかめる（おなじ 子を 2回は だめ）
		std::vector<int> sorted = picks;
		std::sort(sorted.begin(), sorted.end());
		const bool unique = std::adjacent_find(sorted.begin(), sorted.end()) == sorted.end();
		const bool inRange = std::all_of(picks.begin(), picks.end(),
			[this](int i) { return i >= 0 && i < static_cast<int>(oppTeam_.size()); });
		if (static_cast<int>(picks.size()) != PickCount(static_cast<int>(oppTeam_.size())) || !unique || !inRange)
		{
			Fail("あいての えらびかたが おかしいので やめました");
			return;
		}
		oppPicks_ = picks;
		break;
	}
	case 'X':
		net_.Leave();
		phase_ = Phase::CANCELLED;
		break;
	default:
		break;
	}
}

void NetBattle::SetPicks(const std::vector<int>& picks)
{
	if (phase_ != Phase::TEAM)
	{
		return;
	}
	myPicks_ = picks;
	std::string line = "P";
	for (size_t i = 0; i < picks.size(); i++)
	{
		line += (i > 0 ? "," : "") + std::to_string(picks[i]);
	}
	net_.Send(line);
	phase_ = oppPicks_.empty() ? Phase::WAIT_PICK : Phase::READY;
}

std::vector<MonsterInstance> NetBattle::GetMyPicked(void) const
{
	std::vector<MonsterInstance> out;
	for (int i : myPicks_)
	{
		out.push_back(myTeam_[i]);
	}
	return out;
}

std::vector<MonsterInstance> NetBattle::GetOppPicked(void) const
{
	std::vector<MonsterInstance> out;
	for (int i : oppPicks_)
	{
		out.push_back(oppTeam_[i]);
	}
	return out;
}

void NetBattle::Pump(void)
{
	net_.Update();
}

bool NetBattle::PopLine(std::string& out)
{
	return net_.PopMessage(out);
}

bool NetBattle::IsClosed(void) const
{
	const NetSession::State s = net_.GetState();
	return s == NetSession::State::CLOSED || s == NetSession::State::FAILED;
}
