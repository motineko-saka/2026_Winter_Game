#include "MonsterDex.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include "MonsterParty.h"
#include "Monsterbox.h"

void MonsterDex::MarkSeen(int monsterId)
{
	if (monsterId <= 0)
	{
		return;
	}
	int& s = states_[monsterId];
	if (s < static_cast<int>(State::SEEN))
	{
		s = static_cast<int>(State::SEEN);
	}
}

void MonsterDex::MarkCaught(int monsterId)
{
	if (monsterId <= 0)
	{
		return;
	}
	states_[monsterId] = static_cast<int>(State::CAUGHT);
}

MonsterDex::State MonsterDex::Get(int monsterId) const
{
	auto it = states_.find(monsterId);
	return (it != states_.end()) ? static_cast<State>(it->second) : State::NONE;
}

int MonsterDex::CountSeen(void) const
{
	int n = 0;
	for (const auto& pair : states_)
	{
		if (pair.second >= static_cast<int>(State::SEEN))
		{
			n++;
		}
	}
	return n;
}

int MonsterDex::CountCaught(void) const
{
	int n = 0;
	for (const auto& pair : states_)
	{
		if (pair.second >= static_cast<int>(State::CAUGHT))
		{
			n++;
		}
	}
	return n;
}

void MonsterDex::SyncCaught(const MonsterParty& party, const MonsterBox* box)
{
	for (int i = 0; i < party.GetCount(); i++)
	{
		const MonsterInstance* mon = party.Get(i);
		if (mon != nullptr && !mon->IsEgg())		// タマゴの なかみは まだ わからない
		{
			MarkCaught(mon->monsterId);
		}
	}
	if (box == nullptr)
	{
		return;
	}
	for (int b = 0; b < MonsterBox::BOX_COUNT; b++)
	{
		if (box->GetCount(b) == 0)
		{
			continue;
		}
		for (int s = 0; s < MonsterBox::SLOT_COUNT; s++)
		{
			const MonsterInstance* mon = box->Get(b, s);
			if (mon != nullptr && !mon->IsEgg())
			{
				MarkCaught(mon->monsterId);
			}
		}
	}
}

bool MonsterDex::Save(const std::string& path) const
{
	std::ofstream ofs(path, std::ios::trunc);
	if (!ofs.is_open())
	{
		return false;
	}
	ofs << "DEX,1\n";
	for (const auto& pair : states_)
	{
		if (pair.second > 0)
		{
			ofs << pair.first << "," << pair.second << "\n";
		}
	}
	return static_cast<bool>(ofs);
}

bool MonsterDex::Load(const std::string& path)
{
	states_.clear();
	std::ifstream ifs(path);
	if (!ifs.is_open())
	{
		return true;	// 図鑑ができる前のセーブ：空の図鑑から（手持ち・ボックスは SyncCaught で入る）
	}

	std::string line;
	std::getline(ifs, line);	// DEX,1
	while (std::getline(ifs, line))
	{
		const size_t comma = line.find(',');
		if (comma == std::string::npos)
		{
			continue;
		}
		try
		{
			const int id = std::stoi(line.substr(0, comma));
			const int state = std::stoi(line.substr(comma + 1));
			if (id > 0 && state > 0)
			{
				states_[id] = std::min(state, static_cast<int>(State::CAUGHT));
			}
		}
		catch (const std::exception&)
		{
			// 壊れた行は飛ばす
		}
	}
	return true;
}
