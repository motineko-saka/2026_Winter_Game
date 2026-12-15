#include "MonsterDaycare.h"
#include "MonsterParty.h"
#include "MonsterGrowth.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <random>

namespace
{
	std::mt19937& Rng(void)
	{
		static std::mt19937 rng{ std::random_device{}() };
		return rng;
	}

	int Rand(int lo, int hi)
	{
		return std::uniform_int_distribution<int>(lo, hi)(Rng());
	}

	bool IsMirror(const MonsterMasterData& m)
	{
		return std::find(m.eggGroups.begin(), m.eggGroups.end(), std::string(MonsterDaycare::MIRROR_GROUP)) != m.eggGroups.end();
	}
}

void MonsterDaycare::Init(void)
{
	slots_ = {};
	eggSteps_ = 0;
	eggReady_ = false;
}

bool MonsterDaycare::IsUsed(int slot) const
{
	return slot >= 0 && slot < SLOT_COUNT && slots_[slot].used;
}

const MonsterInstance* MonsterDaycare::Get(int slot) const
{
	return IsUsed(slot) ? &slots_[slot].mon : nullptr;
}

int MonsterDaycare::GetCount(void) const
{
	int count = 0;
	for (const Slot& s : slots_)
	{
		count += s.used ? 1 : 0;
	}
	return count;
}

bool MonsterDaycare::Deposit(MonsterParty& party, int partyIndex)
{
	const MonsterInstance* mon = party.Get(partyIndex);
	if (mon == nullptr || mon->IsEgg())
	{
		return false;
	}
	for (Slot& s : slots_)
	{
		if (!s.used)
		{
			s.used = true;
			s.mon = *mon;
			s.steps = 0;
			party.Remove(partyIndex);
			return true;
		}
	}
	return false;
}

MonsterInstance MonsterDaycare::Grown(const MonsterData& data, int slot) const
{
	MonsterInstance mon = slots_[slot].mon;
	if (slots_[slot].steps > 0)
	{
		MonsterGrowth::GainExp(data, mon, slots_[slot].steps);	// 技が いっぱいなら あたらしい 技は おぼえない（あとで おもいだせる）
	}
	return mon;
}

bool MonsterDaycare::Withdraw(const MonsterData& data, MonsterParty& party, int slot)
{
	if (!IsUsed(slot) || party.IsFull())
	{
		return false;
	}
	party.Add(Grown(data, slot));
	slots_[slot] = Slot{};
	eggSteps_ = 0;
	return true;
}

int MonsterDaycare::GetLevelNow(const MonsterData& data, int slot) const
{
	return IsUsed(slot) ? Grown(data, slot).level : 0;
}

int MonsterDaycare::GetPrice(const MonsterData& data, int slot) const
{
	if (!IsUsed(slot))
	{
		return 0;
	}
	return PRICE_BASE + PRICE_PER_LEVEL * (GetLevelNow(data, slot) - slots_[slot].mon.level);
}

bool MonsterDaycare::Step(const MonsterData& data)
{
	for (Slot& s : slots_)
	{
		if (s.used)
		{
			s.steps++;
		}
	}
	if (GetCount() < SLOT_COUNT || eggReady_)
	{
		return false;
	}
	if (++eggSteps_ < EGG_CHECK_STEPS)
	{
		return false;
	}
	eggSteps_ = 0;
	if (Rand(1, 100) <= GetCompatibility(data) && MakeEgg(data, egg_))
	{
		eggReady_ = true;
		return true;
	}
	return false;
}

int MonsterDaycare::GetCompatibility(const MonsterData& data) const
{
	if (GetCount() < SLOT_COUNT)
	{
		return 0;
	}
	const MonsterMasterData* a = data.GetMonster(slots_[0].mon.monsterId);
	const MonsterMasterData* b = data.GetMonster(slots_[1].mon.monsterId);
	if (a == nullptr || b == nullptr || a->eggGroups.empty() || b->eggGroups.empty())
	{
		return 0;		// でんせつ など、タマゴが できない しゅるい
	}
	const bool mirrorA = IsMirror(*a);
	const bool mirrorB = IsMirror(*b);
	if (mirrorA || mirrorB)
	{
		return (mirrorA && mirrorB) ? 0 : 35;
	}
	const int ga = slots_[0].mon.gender;
	const int gb = slots_[1].mon.gender;
	if (ga == gb || ga > MonsterParty::GENDER_FEMALE || gb > MonsterParty::GENDER_FEMALE)
	{
		return 0;
	}
	for (const std::string& g : a->eggGroups)
	{
		if (std::find(b->eggGroups.begin(), b->eggGroups.end(), g) != b->eggGroups.end())
		{
			return (a->id == b->id) ? 60 : 35;
		}
	}
	return 0;
}

int MonsterDaycare::GetBaseForm(const MonsterData& data, int monsterId)
{
	const std::vector<int> ids = data.GetMonsterIds();
	for (int guard = 0; guard < 8; guard++)
	{
		int before = 0;
		for (int id : ids)
		{
			for (const Evolution& e : data.GetMonster(id)->evolutions)
			{
				if (e.toId == monsterId && id != monsterId)
				{
					before = id;
				}
			}
		}
		if (before == 0)
		{
			break;
		}
		monsterId = before;
	}
	return monsterId;
}

bool MonsterDaycare::MakeEgg(const MonsterData& data, MonsterInstance& out) const
{
	if (GetCompatibility(data) <= 0)
	{
		return false;
	}
	// 母親（かがみの モンスターが いるときは、もう かたほう）と おなじ しゅるいの、いちばん はじめの すがた
	int mother = (slots_[0].mon.gender == MonsterParty::GENDER_FEMALE) ? 0 : 1;
	for (int i = 0; i < SLOT_COUNT; i++)
	{
		if (IsMirror(*data.GetMonster(slots_[i].mon.monsterId)))
		{
			mother = 1 - i;
		}
	}
	const MonsterInstance& mom = slots_[mother].mon;
	const MonsterInstance& dad = slots_[1 - mother].mon;
	const int baseId = GetBaseForm(data, mom.monsterId);
	if (!MonsterParty::Create(data, baseId, 1, out))
	{
		return false;
	}
	const MonsterMasterData* master = data.GetMonster(baseId);

	// 個体値：3つの 能力を どちらかの 親から うけつぐ
	std::array<int, STAT_COUNT> order{ { 0, 1, 2, 3, 4, 5 } };
	std::shuffle(order.begin(), order.end(), Rng());
	for (int i = 0; i < 3; i++)
	{
		out.iv[order[i]] = (Rand(0, 1) == 0 ? mom : dad).iv[order[i]];
	}
	// とくせい：6わりで 母親と おなじ ほう
	if (Rand(1, 100) <= 60)
	{
		out.abilitySlot = mom.abilitySlot;
	}
	out.ballId = mom.ballId;

	// タマゴわざ：どちらかの 親が おぼえている タマゴわざを うけつぐ
	for (const MonsterInstance* parent : { &dad, &mom })
	{
		for (const MoveSlot& slot : parent->moves)
		{
			if (std::find(master->eggMoves.begin(), master->eggMoves.end(), slot.moveId) == master->eggMoves.end())
			{
				continue;
			}
			if (!MonsterGrowth::LearnMove(data, out, slot.moveId) && MonsterGrowth::CountMoves(out) >= 4)
			{
				MonsterGrowth::ForgetMove(out, 0);		// いっぱいなら いちばん 上の 技を わすれて おぼえる
				MonsterGrowth::LearnMove(data, out, slot.moveId);
			}
		}
	}

	out.eggSteps = master->hatchSteps;
	out.currentHp = 0;		// かえるまでは たたかえない
	return true;
}

bool MonsterDaycare::TakeEgg( MonsterParty& party)
{
	if (!eggReady_ || party.IsFull() || !egg_.IsEgg())
	{
		return false;
	}
	party.Add(egg_);
	eggReady_ = false;
	eggSteps_ = 0;
	return true;
}

void MonsterDaycare::Hatch(const MonsterData& data, MonsterInstance& egg)
{
	egg.eggSteps = 0;
	egg.friendship = MonsterParty::FRIENDSHIP_HATCH;
	egg.ailment = StatusAilment::NONE;
	egg.currentHp = MonsterParty::GetMaxHp(data, egg);
}

// 1行目：DAYCARE,1　2行目：タマゴが あるか,歩数[;タマゴ]　3行目から：あずけてからの 歩数;モンスター（いなければ「-」）
bool MonsterDaycare::Save(const std::string& path) const
{
	std::ofstream ofs(path, std::ios::trunc);
	if (!ofs.is_open())
	{
		return false;
	}
	ofs << "DAYCARE,1\n" << (eggReady_ ? 1 : 0) << "," << eggSteps_;
	if (eggReady_)
	{
		ofs << ";" << MonsterParty::ToSaveLine(egg_);
	}
	ofs << "\n";
	for (const Slot& s : slots_)
	{
		if (s.used)
		{
			ofs << s.steps << ";" << MonsterParty::ToSaveLine(s.mon) << "\n";
		}
		else
		{
			ofs << "-\n";
		}
	}
	return static_cast<bool>(ofs);
}

void MonsterDaycare::Load(const std::string& path, const MonsterData& data)
{
	Init();
	std::ifstream ifs(path);
	std::string line;
	if (!ifs.is_open() || !std::getline(ifs, line) || line.compare(0, 7, "DAYCARE") != 0 || !std::getline(ifs, line) || line.empty())
	{
		return;
	}
	if (line.back() == '\r')
	{
		line.pop_back();
	}
	const size_t eggPos = line.find(';');
	eggReady_ = (std::atoi(line.c_str()) != 0) && eggPos != std::string::npos
		&& MonsterParty::FromSaveLine(line.substr(eggPos + 1), data, egg_) && egg_.IsEgg();
	const size_t comma = line.find(',');
	eggSteps_ = (comma != std::string::npos) ? std::atoi(line.c_str() + comma + 1) : 0;
	for (Slot& s : slots_)
	{
		if (!std::getline(ifs, line))
		{
			break;
		}
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}
		const size_t semi = line.find(';');
		if (semi == std::string::npos)
		{
			continue;
		}
		if (MonsterParty::FromSaveLine(line.substr(semi + 1), data, s.mon))
		{
			s.used = true;
			s.steps = std::atoi(line.c_str());
		}
	}
}
