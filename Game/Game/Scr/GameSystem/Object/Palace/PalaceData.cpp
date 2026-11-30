#include "PalaceData.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include "../../Flag/GameFlags.h"

namespace
{
	const char* const PALACE_CSV = "Data/CSVData/Palace.csv";
	const char* const GRAND_CSV = "Data/CSVData/GrandPalace.csv";

	// 1行ずつ読み、# で始まる行と空行を飛ばしてカンマで分ける
	std::vector<std::vector<std::string>> ReadRows(const char* path)
	{
		std::vector<std::vector<std::string>> rows;
		std::ifstream ifs(path);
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
			std::vector<std::string> cells;
			std::stringstream ss(line);
			std::string cell;
			while (std::getline(ss, cell, ','))
			{
				cells.push_back(cell);
			}
			if (!cells.empty() && !cells[0].empty())
			{
				rows.push_back(cells);
			}
		}
		return rows;
	}

	int ToInt(const std::vector<std::string>& r, size_t i)
	{
		try
		{
			return (i < r.size() && !r[i].empty()) ? std::stoi(r[i]) : 0;
		}
		catch (const std::exception&)
		{
			return 0;
		}
	}

	std::string Str(const std::vector<std::string>& r, size_t i)
	{
		return (i < r.size()) ? r[i] : "";
	}
}

void PalaceData::Load(void)
{
	palaces_.clear();
	grand_.clear();

	// パレスID,名前,町,主のトレーナーID,ロザリオの名前,勝ったあとの台本
	for (const auto& r : ReadRows(PALACE_CSV))
	{
		PalaceInfo p;
		p.id = ToInt(r, 0);
		p.name = Str(r, 1);
		p.town = Str(r, 2);
		p.masterTrainerId = ToInt(r, 3);
		p.rosarioName = Str(r, 4);
		p.winScript = Str(r, 5);
		if (p.id > 0)
		{
			palaces_.push_back(p);
		}
	}

	// 順番,トレーナーID,肩書き,統率者(1/0)
	for (const auto& r : ReadRows(GRAND_CSV))
	{
		GrandPalaceInfo g;
		g.order = ToInt(r, 0);
		g.trainerId = ToInt(r, 1);
		g.title = Str(r, 2);
		g.isMaster = ToInt(r, 3) != 0;
		if (g.trainerId > 0)
		{
			grand_.push_back(g);
		}
	}
	std::sort(grand_.begin(), grand_.end(),
		[](const GrandPalaceInfo& a, const GrandPalaceInfo& b) { return a.order < b.order; });
}

const PalaceInfo* PalaceData::FindByMaster(int trainerId) const
{
	for (const auto& p : palaces_)
	{
		if (p.masterTrainerId > 0 && p.masterTrainerId == trainerId)
		{
			return &p;
		}
	}
	return nullptr;
}

bool PalaceData::IsGrandPalaceTrainer(int trainerId) const
{
	for (const auto& g : grand_)
	{
		if (g.trainerId == trainerId)
		{
			return true;
		}
	}
	return false;
}

int PalaceData::GetGrandMasterId(void) const
{
	for (const auto& g : grand_)
	{
		if (g.isMaster)
		{
			return g.trainerId;
		}
	}
	return -1;
}

int PalaceData::SyncRosarioFlags(GameFlags& flags) const
{
	int count = 0;
	for (const auto& p : palaces_)
	{
		if (flags.IsOn(RosarioFlag(p.id)))
		{
			count++;
		}
	}
	if (flags.Get("rosario") != count)
	{
		flags.Set("rosario", count);
	}
	const bool open = !palaces_.empty() && count >= GetRequiredRosarios();
	if (flags.IsOn("grand_palace_open") != open)
	{
		flags.Set("grand_palace_open", open ? 1 : 0);
	}
	return count;
}

std::vector<int> PalaceData::GetGrandPalaceTrainerIds(void) const
{
	std::vector<int> ids;
	for (const auto& g : grand_)
	{
		ids.push_back(g.trainerId);
	}
	return ids;
}
