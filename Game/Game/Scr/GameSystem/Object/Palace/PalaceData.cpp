#include "PalaceData.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include "../../Flag/GameFlags.h"

namespace
{
	const char* const PALACE_CSV = "Data/CSVData/Palace.csv";
	const char* const GRAND_CSV = "Data/CSVData/GrandPalace.csv";
	const char* const QUIZ_CSV = "Data/CSVData/PalaceQuiz.csv";

	// 文字列を | で わける（選択肢）
	//   Shift-JIS の2バイト文字は 2バイト目が | と同じ値のことがある（例：「ポ」= 0x83 0x7C）ので、
	//   2バイト文字は まとめて 読みとばす
	std::vector<std::string> SplitBar(const std::string& s)
	{
		std::vector<std::string> out;
		std::string cur;
		for (size_t i = 0; i < s.size(); i++)
		{
			const unsigned char ch = static_cast<unsigned char>(s[i]);
			const bool lead = (ch >= 0x81 && ch <= 0x9F) || (ch >= 0xE0 && ch <= 0xFC);
			if (lead && i + 1 < s.size())
			{
				cur += s[i];
				cur += s[i + 1];
				i++;
			}
			else if (ch == '|')
			{
				out.push_back(cur);
				cur.clear();
			}
			else
			{
				cur += s[i];
			}
		}
		out.push_back(cur);
		return out;
	}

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
	quizzes_.clear();

	// 問題ID,パレスID,フラグ,話す人,前置き,問題,選択肢(|区切り),正解の番号,正解のセリフ,まちがいのセリフ,おしおき(図鑑番号:レベル),まちがい後のセリフ,ヒント
	for (const auto& r : ReadRows(QUIZ_CSV))
	{
		PalaceQuizInfo q;
		q.id = ToInt(r, 0);
		q.palaceId = ToInt(r, 1);
		q.flag = Str(r, 2);
		q.speaker = Str(r, 3);
		q.intro = Str(r, 4);
		q.question = Str(r, 5);
		q.choices = SplitBar(Str(r, 6));
		q.answer = ToInt(r, 7);
		q.correctText = Str(r, 8);
		q.wrongText = Str(r, 9);
		const std::string penalty = Str(r, 10);
		const size_t colon = penalty.find(':');
		if (colon != std::string::npos)
		{
			q.penaltyMonsterId = std::atoi(penalty.substr(0, colon).c_str());
			q.penaltyLevel = std::atoi(penalty.substr(colon + 1).c_str());
		}
		q.retryText = Str(r, 11);
		q.hint = Str(r, 12);
		if (q.id > 0)
		{
			quizzes_.push_back(q);
		}
	}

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

	// 順番,トレーナーID,肩書き,統率者(1/0),ほんきの しょうぶの トレーナーID
	for (const auto& r : ReadRows(GRAND_CSV))
	{
		GrandPalaceInfo g;
		g.order = ToInt(r, 0);
		g.trainerId = ToInt(r, 1);
		g.title = Str(r, 2);
		g.isMaster = ToInt(r, 3) != 0;
		g.strongId = ToInt(r, 4);
		if (g.trainerId > 0)
		{
			grand_.push_back(g);
		}
	}
	std::sort(grand_.begin(), grand_.end(),
		[](const GrandPalaceInfo& a, const GrandPalaceInfo& b) { return a.order < b.order; });
}

const PalaceQuizInfo* PalaceData::FindQuiz(int quizId) const
{
	for (const auto& q : quizzes_)
	{
		if (q.id == quizId)
		{
			return &q;
		}
	}
	return nullptr;
}

std::string PalaceData::BuildQuizScript(const PalaceQuizInfo& q)
{
	// ノベルの 台本と おなじ 書き方の 文字列を 組み立てる
	//   #話す人 → 前置き → 問題 → @choice → 正解（フラグを立てる）／まちがい（おしおきバトル）
	std::string s;
	auto line = [&s](const std::string& text) { s += text + "\n"; };
	auto say = [&](const std::string& text)
		{
			if (!text.empty())
			{
				line("#" + q.speaker);
				line(text);
			}
		};

	say(q.intro);
	say(q.question);

	std::string choice = "@choice";
	for (size_t i = 0; i < q.choices.size(); i++)
	{
		const bool ok = (static_cast<int>(i) + 1 == q.answer);
		choice += " \"" + q.choices[i] + "\" " + (ok ? "ok" : "ng");
	}
	line(choice);

	line("*ok");
	say(q.correctText);
	if (!q.flag.empty())
	{
		line("@on " + q.flag);
	}
	line("@jump fin");

	line("*ng");
	say(q.wrongText);
	if (q.penaltyMonsterId > 0 && q.penaltyLevel > 0)
	{
		line("@battle " + std::to_string(q.penaltyMonsterId) + " " + std::to_string(q.penaltyLevel));
	}
	say(q.retryText);

	line("*fin");
	return s;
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

int PalaceData::GetStrongId(int trainerId) const
{
	for (const auto& g : grand_)
	{
		if (g.trainerId == trainerId)
		{
			return g.strongId;
		}
	}
	return 0;
}

bool PalaceData::IsStrongTrainer(int trainerId) const
{
	for (const auto& g : grand_)
	{
		if (g.strongId > 0 && g.strongId == trainerId)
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
