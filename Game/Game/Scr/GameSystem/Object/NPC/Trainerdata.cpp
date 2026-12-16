#include "TrainerData.h"
#include <fstream>
#include <stdexcept>

namespace
{
	// 文字列を区切り文字で分ける（空の要素も残す）
	std::vector<std::string> SplitBy(const std::string& s, char sep)
	{
		std::vector<std::string> out;
		size_t start = 0;
		while (true)
		{
			const size_t pos = s.find(sep, start);
			if (pos == std::string::npos)
			{
				out.push_back(s.substr(start));
				break;
			}
			out.push_back(s.substr(start, pos - start));
			start = pos + 1;
		}
		return out;
	}

	// 行ごとにセルへ分割して返す。空行と、#で始まる行は飛ばす。
	bool ReadCsv(const std::string& path, std::vector<std::vector<std::string>>& rows)
	{
		std::ifstream ifs(path);
		if (!ifs.is_open())
		{
			return false;
		}

		rows.clear();
		std::string line;
		bool first = true;
		while (std::getline(ifs, line))
		{
			// 先頭のBOMは取り除く
			if (first && line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
			{
				line.erase(0, 3);
			}
			first = false;

			if (!line.empty() && line.back() == '\r')
			{
				line.pop_back();
			}
			if (line.empty() || line[0] == '#')
			{
				continue;
			}
			rows.push_back(SplitBy(line, ','));
		}
		return true;
	}

	bool ParseDir(const std::string& s, TrainerDir& out)
	{
		if (s == "UP")		{ out = TrainerDir::UP;		return true; }
		if (s == "DOWN")	{ out = TrainerDir::DOWN;	return true; }
		if (s == "LEFT")	{ out = TrainerDir::LEFT;	return true; }
		if (s == "RIGHT")	{ out = TrainerDir::RIGHT;	return true; }
		return false;
	}
}

TrainerData::TrainerData()
{
}

TrainerData::~TrainerData()
{
}

void TrainerData::Init(void)
{
}

void TrainerData::Load(void)
{
	// 失敗したらパスやCSVの内容を確認する
	LoadTrainers("Data/CSVData/Trainer.csv");
	LoadSpawns("Data/CSVData/TrainerSpawn.csv");
}

void TrainerData::Release(void)
{
	trainers_.clear();
	spawns_.clear();
}

// トレーナー：#ID,名前,画像,賞金,出会い台詞,負け台詞,手持ち（図鑑番号:レベル[:持ち物ID[:技ID/技ID…]] を | でつなぐ）,再戦,再戦ことわり,道具（アイテムID を | でつなぐ）,かしこさ（0～2）
bool TrainerData::LoadTrainers(const std::string& path)
{
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}

	trainers_.clear();
	for (const auto& r : rows)
	{
		if (r.size() < 7)
		{
			continue;	// 列が足りない行は読み飛ばす
		}

		try
		{
			TrainerMasterData t{};
			t.id = std::stoi(r[0]);
			t.name = r[1];
			t.imagePath = r[2];
			t.prize = r[3].empty() ? 0 : std::stoi(r[3]);
			t.introMessage = r[4];
			t.defeatMessage = r[5];
			t.rematchMessage = (r.size() > 7) ? r[7] : "";			// 8列目（なくてもよい）
			t.rematchDeclineMessage = (r.size() > 8) ? r[8] : "";	// 9列目（なくてもよい）

			for (const std::string& entry : SplitBy(r[6], '|'))
			{
				const std::vector<std::string> kv = SplitBy(entry, ':');
				if (kv.size() >= 2)
				{
					TrainerPartyEntry pe;
					pe.monsterId = std::stoi(kv[0]);
					pe.level = std::stoi(kv[1]);
					pe.heldItemId = (kv.size() > 2 && !kv[2].empty()) ? std::stoi(kv[2]) : 0;
					if (kv.size() > 3)
					{
						for (const std::string& mv : SplitBy(kv[3], '/'))
						{
							if (!mv.empty())
							{
								pe.moves.push_back(std::stoi(mv));
							}
						}
					}
					t.party.push_back(pe);
				}
			}

			if (r.size() > 9)		// 10列目：たたかいで つかう 道具（なくてもよい）
			{
				for (const std::string& id : SplitBy(r[9], '|'))
				{
					if (!id.empty())
					{
						t.items.push_back(std::stoi(id));
					}
				}
			}
			t.smart = (r.size() > 10 && !r[10].empty()) ? std::stoi(r[10]) : 0;		// 11列目：かしこさ（なくてもよい）
			t.bgm = (r.size() > 11) ? r[11] : "";			// 12列目：戦闘の 曲（なくてもよい）

			if (t.id > 0 && !t.party.empty())
			{
				trainers_[t.id] = t;
			}
		}
		catch (const std::exception&)
		{
			// 数字になっていない行は読み飛ばす
		}
	}
	return true;
}

// 配置：#ステージID,マスX,マスY,トレーナーID,向き(UP/DOWN/LEFT/RIGHT),視線のマス数
bool TrainerData::LoadSpawns(const std::string& path)
{
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}

	spawns_.clear();
	for (const auto& r : rows)
	{
		if (r.size() < 6)
		{
			continue;
		}

		try
		{
			TrainerSpawn s{};
			s.stageId = std::stoi(r[0]);
			s.tileX = std::stoi(r[1]);
			s.tileY = std::stoi(r[2]);
			s.trainerId = std::stoi(r[3]);
			s.sight = std::stoi(r[5]);
			// 7列目（省略可）：LOOK / WALK:マス数 / WANDER:はんい
			if (r.size() > 6 && !r[6].empty())
			{
				const std::string mv = r[6];
				const size_t colon = mv.find(':');
				const std::string kind = mv.substr(0, colon);
				const int range = (colon != std::string::npos) ? std::stoi(mv.substr(colon + 1)) : 0;
				if (kind == "LOOK")			{ s.move = 1; }
				else if (kind == "WALK")	{ s.move = 2; s.moveRange = (range > 0) ? range : 2; }
				else if (kind == "WANDER")	{ s.move = 3; s.moveRange = (range > 0) ? range : 2; }
			}
			// 8列目（省略可）：出る 条件
			if (r.size() > 7)
			{
				s.condition = r[7];
			}
			if (ParseDir(r[4], s.dir))
			{
				spawns_.push_back(s);
			}
		}
		catch (const std::exception&)
		{
			// 数字になっていない行は読み飛ばす
		}
	}
	return true;
}

const TrainerMasterData* TrainerData::GetTrainer(int id) const
{
	auto it = trainers_.find(id);
	return (it != trainers_.end()) ? &it->second : nullptr;
}