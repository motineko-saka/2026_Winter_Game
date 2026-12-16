#include "DebugStoryData.h"
#include <cstdlib>
#include <fstream>
#include "../../Flag/GameFlags.h"
#include "../../Event/EventData.h"

namespace
{
	const char* const STORY_CSV = "Data/CSVData/DebugStory.csv";
	const char* const STARTER = "starter";				// もらった モンスター（1=風 2=炎 3=水。けんきゅうじょの 台本）
	const char* const GOT_STARTER = "got_starter";
	const char* const PICKED[] = { "picked_wind", "picked_fire", "picked_water" };

	std::vector<std::string> Split(const std::string& s, char sep)
	{
		std::vector<std::string> out;
		size_t start = 0;
		while (start <= s.size())
		{
			size_t end = s.find(sep, start);
			if (end == std::string::npos)
			{
				end = s.size();
			}
			out.push_back(s.substr(start, end - start));
			start = end + 1;
		}
		return out;
	}

	std::vector<int> ToInts(const std::string& s)
	{
		std::vector<int> out;
		for (const std::string& t : Split(s, '&'))
		{
			if (!t.empty())
			{
				out.push_back(std::atoi(t.c_str()));
			}
		}
		return out;
	}

	std::string WonFlag(int trainerId)
	{
		return "trainer_" + std::to_string(trainerId) + "_won";
	}
}

bool DebugStoryData::Load(void)
{
	scenes_.clear();
	parts_.clear();
	std::ifstream ifs(STORY_CSV);
	std::string line;
	while (ifs.is_open() && std::getline(ifs, line))
	{
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}
		if (line.empty() || line[0] == '#')
		{
			continue;
		}
		std::vector<std::string> c = Split(line, ',');
		c.resize(10);
		Row row;
		row.name = c[1];
		row.stageId = c[2].empty() ? -1 : std::atoi(c[2].c_str());
		row.tileX = c[3].empty() ? -1 : std::atoi(c[3].c_str());
		row.tileY = c[4].empty() ? -1 : std::atoi(c[4].c_str());
		row.level = std::atoi(c[5].c_str());
		for (const std::string& f : Split(c[6], '&'))
		{
			if (!f.empty())
			{
				row.flags.push_back(f);
			}
		}
		row.trainers = ToInts(c[7]);
		row.items = ToInts(c[8]);
		row.note = c[9];
		(c[0] == "場面" ? scenes_ : parts_).push_back(row);
	}
	return !scenes_.empty();
}

void DebugStoryData::SetRow(const Row& row, bool on, GameFlags& flags, std::set<int>& defeated)
{
	for (const std::string& f : row.flags)
	{
		flags.Set(f, on ? 1 : 0);
	}
	for (int id : row.trainers)
	{
		flags.Set(WonFlag(id), on ? 1 : 0);
		if (on)
		{
			defeated.insert(id);
		}
		else
		{
			defeated.erase(id);
		}
	}
}

bool DebugStoryData::IsRowOn(const Row& row, const GameFlags& flags, const std::set<int>& defeated)
{
	for (const std::string& f : row.flags)
	{
		if (!flags.IsOn(f))
		{
			return false;
		}
	}
	for (int id : row.trainers)
	{
		if (defeated.count(id) == 0)
		{
			return false;
		}
	}
	return true;
}

void DebugStoryData::Apply(int index, const EventData& events, GameFlags& flags, std::set<int>& defeated) const
{
	const int count = static_cast<int>(scenes_.size());
	for (int i = index + 1; i < count; i++)
	{
		SetRow(scenes_[i], false, flags, defeated);
	}
	for (int i = 0; i <= index && i < count; i++)
	{
		SetRow(scenes_[i], true, flags, defeated);
	}

	// さいしょの モンスター：もらった あとなら どれを もらったかも きめる（まだなら 風）
	if (flags.IsOn(GOT_STARTER))
	{
		if (flags.Get(STARTER) < 1 || flags.Get(STARTER) > 3)
		{
			flags.Set(STARTER, 1);
		}
	}
	else
	{
		flags.Set(STARTER, 0);
	}
	for (int i = 0; i < 3; i++)
	{
		flags.Set(PICKED[i], (flags.Get(STARTER) == i + 1) ? 1 : 0);
	}
	SyncOnceEvents(events, flags);

	// 条件の ない「入ったら 1度だけ」の 話（プロローグ・町に ついた ときの 話）：
	//   その マップが さいしょに 出てくる 場面を すぎていれば もう やった、まだなら これから
	std::set<int> seenStages;
	for (int i = 0; i < count; i++)
	{
		if (!seenStages.insert(scenes_[i].stageId).second)
		{
			continue;
		}
		for (const EventSpawn& e : events.GetEvents())
		{
			if (e.once && e.trigger == EventTrigger::AUTO && e.condition.empty() && e.stageId == scenes_[i].stageId)
			{
				flags.Set(EventData::DoneFlagName(e.id), (i < index) ? 1 : 0);
			}
		}
	}
}

void DebugStoryData::SetPart(int index, bool on, const EventData& events, GameFlags& flags, std::set<int>& defeated) const
{
	if (index < 0 || index >= static_cast<int>(parts_.size()))
	{
		return;
	}
	SetRow(parts_[index], on, flags, defeated);
	SyncOnceEvents(events, flags);
}

bool DebugStoryData::IsPartOn(int index, const GameFlags& flags, const std::set<int>& defeated) const
{
	return index >= 0 && index < static_cast<int>(parts_.size()) && IsRowOn(parts_[index], flags, defeated);
}

int DebugStoryData::FindCurrent(const GameFlags& flags, const std::set<int>& defeated) const
{
	int current = 0;
	for (int i = 0; i < static_cast<int>(scenes_.size()) && IsRowOn(scenes_[i], flags, defeated); i++)
	{
		current = i;
	}
	return current;
}

void DebugStoryData::SyncOnceEvents(const EventData& events, GameFlags& flags) const
{
	std::set<std::string> known;
	for (const Row& row : scenes_)
	{
		known.insert(row.flags.begin(), row.flags.end());
	}
	for (const Row& row : parts_)
	{
		known.insert(row.flags.begin(), row.flags.end());
	}

	// 「!st_b1」のような 条件の イベントは、st_b1 が 立っていれば もう やった、立っていなければ まだ
	for (const EventSpawn& e : events.GetEvents())
	{
		if (!e.once)
		{
			continue;
		}
		for (const std::string& term : Split(e.condition, '&'))
		{
			if (term.size() > 1 && term[0] == '!' && known.count(term.substr(1)) != 0)
			{
				flags.Set(EventData::DoneFlagName(e.id), flags.IsOn(term.substr(1)) ? 1 : 0);
			}
		}
	}
}
