#include "NetTrade.h"
#include "NetJson.h"
#include "../Object/Monster/MonsterParty.h"

void NetTrade::Start(bool magic, const std::string& code, const std::string& myName, const MonsterData* data)
{
	data_ = data;
	magic_ = magic;
	phase_ = Phase::CONNECTING;
	if (!magic_)
	{
		hasOffer_ = false;
	}
	myRev_ = 0;
	oppRev_ = 0;
	myAccepted_ = false;
	oppAcceptMy_ = -1;
	oppAcceptOpp_ = -1;
	error_.clear();
	net_.Start(magic ? "magictrade" : "trade", magic ? std::string() : code, myName);
}

void NetTrade::SetOffer(const MonsterInstance& mon)
{
	myOffer_ = mon;
	hasOffer_ = true;
	if (phase_ == Phase::CHOOSE || phase_ == Phase::REVIEW || phase_ == Phase::WAIT_OFFER)
	{
		SendOffer();
		phase_ = (oppRev_ > 0) ? Phase::REVIEW : Phase::WAIT_OFFER;
	}
}

void NetTrade::SendOffer(void)
{
	myRev_++;
	myAccepted_ = false;
	net_.Send("O" + std::to_string(myRev_) + ":" + NetJson::ToHex(MonsterParty::ToSaveLine(myOffer_)));
}

void NetTrade::Accept(void)
{
	if (myRev_ <= 0 || oppRev_ <= 0 || phase_ == Phase::DONE)
	{
		return;
	}
	myAccepted_ = true;
	net_.Send("A" + std::to_string(myRev_) + "," + std::to_string(oppRev_));
	phase_ = Phase::WAIT_ACCEPT;
	CheckDone();
}

void NetTrade::ChooseAgain(void)
{
	// 「こうかんする」と いったあと（WAIT_ACCEPT）は えらびなおせない（いまの ポケモンと おなじ）
	if (phase_ == Phase::REVIEW || phase_ == Phase::WAIT_OFFER)
	{
		phase_ = Phase::CHOOSE;
	}
}

void NetTrade::Cancel(void)
{
	if (phase_ == Phase::DONE)
	{
		return;
	}
	if (net_.GetState() == NetSession::State::MATCHED)
	{
		net_.Send("X");
	}
	net_.Leave();
	phase_ = Phase::CANCELLED;
}

std::string NetTrade::GetError(void) const
{
	if (!error_.empty())
	{
		return error_;
	}
	return net_.GetError();
}

void NetTrade::Update(void)
{
	net_.Update();
	if (phase_ == Phase::DONE || phase_ == Phase::CANCELLED || phase_ == Phase::FAILED)
	{
		return;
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
		if (phase_ == Phase::CONNECTING || phase_ == Phase::WAITING)
		{
			// つながった：マジカルは すぐ 出す。あいことばは えらぶ ところから
			if (magic_ && hasOffer_)
			{
				SendOffer();
				phase_ = Phase::WAIT_OFFER;
			}
			else
			{
				phase_ = Phase::CHOOSE;
			}
		}
		break;
	default:
		break;
	}

	std::string msg;
	while (net_.PopMessage(msg))
	{
		HandleMessage(msg);
		if (phase_ == Phase::DONE || phase_ == Phase::CANCELLED || phase_ == Phase::FAILED)
		{
			return;
		}
	}

	// とどいた メッセージを ぜんぶ 見てから、とじていたら おしまい
	if (net_.GetState() == NetSession::State::CLOSED)
	{
		phase_ = Phase::CANCELLED;
	}
}

void NetTrade::HandleMessage(const std::string& msg)
{
	if (msg.empty())
	{
		return;
	}
	switch (msg[0])
	{
	case 'O':
	{
		const size_t colon = msg.find(':');
		std::string line;
		MonsterInstance mon{};
		int rev = 0;
		try { rev = std::stoi(msg.substr(1, colon - 1)); } catch (...) { rev = 0; }
		if (colon == std::string::npos || rev <= oppRev_ || data_ == nullptr
			|| !NetJson::FromHex(msg.substr(colon + 1), line)
			|| !MonsterParty::FromSaveLine(line, *data_, mon))
		{
			error_ = "あいての データが おかしいので やめました";
			net_.Send("X");
			net_.Leave();
			phase_ = Phase::FAILED;
			return;
		}
		oppOffer_ = mon;
		oppRev_ = rev;
		myAccepted_ = false;	// あいてが えらびなおしたら、もういちど きめなおす
		if (magic_)
		{
			Accept();			// マジカルは 見ずに こうかん
		}
		else if (phase_ == Phase::WAIT_OFFER || phase_ == Phase::WAIT_ACCEPT || phase_ == Phase::REVIEW)
		{
			phase_ = Phase::REVIEW;
		}
		CheckDone();
		break;
	}
	case 'A':
	{
		const size_t comma = msg.find(',');
		if (comma == std::string::npos)
		{
			return;
		}
		try
		{
			oppAcceptOpp_ = std::stoi(msg.substr(1, comma - 1));	// あいてが 出した 番号
			oppAcceptMy_ = std::stoi(msg.substr(comma + 1));		// あいてが 見た じぶんの 番号
		}
		catch (...)
		{
			return;
		}
		CheckDone();
		break;
	}
	case 'X':
		phase_ = Phase::CANCELLED;
		net_.Leave();
		break;
	default:
		break;
	}
}

void NetTrade::CheckDone(void)
{
	// 2人とも「いまの くみあわせ」で こうかんすると いったら せいりつ
	if (myAccepted_ && oppAcceptOpp_ == oppRev_ && oppAcceptMy_ == myRev_ && myRev_ > 0 && oppRev_ > 0)
	{
		phase_ = Phase::DONE;
		net_.Leave();
	}
}
