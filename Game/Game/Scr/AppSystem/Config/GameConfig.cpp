#include "GameConfig.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "../Audio/AudioManager.h"

namespace
{
	const char* const CONFIG_PATH = "Data/Save/config.csv";

	std::vector<std::string> Split(const std::string& s, char sep)
	{
		std::vector<std::string> out;
		std::stringstream ss(s);
		std::string cell;
		while (std::getline(ss, cell, sep))
		{
			out.push_back(cell);
		}
		return out;
	}

	int ToIntOr(const std::string& s, int fallback)
	{
		try
		{
			return s.empty() ? fallback : std::stoi(s);
		}
		catch (const std::exception&)
		{
			return fallback;
		}
	}
}

GameConfig& GameConfig::GetInstance(void)
{
	static GameConfig instance;
	return instance;
}

void GameConfig::Load(void)
{
	AudioManager* audio = AudioManager::GetInstance();

	std::ifstream ifs(CONFIG_PATH);
	std::string line;
	while (ifs.is_open() && std::getline(ifs, line))
	{
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}
		const std::vector<std::string> c = Split(line, ',');
		if (c.size() < 2)
		{
			continue;
		}
		if (c[0] == "bgm" && audio != nullptr)
		{
			audio->SetBgmVolume(ToIntOr(c[1], audio->GetBgmVolume()));
		}
		else if (c[0] == "se" && audio != nullptr)
		{
			audio->SetSeVolume(ToIntOr(c[1], audio->GetSeVolume()));
		}
		else if (c[0] == "text_speed")
		{
			SetTextSpeed(ToIntOr(c[1], textSpeed_));
		}
		else if (c[0] == "move_effect")
		{
			moveEffect_ = (ToIntOr(c[1], moveEffect_ ? 1 : 0) != 0);
		}
		else if (c[0] == "battle_style")
		{
			SetBattleStyle(ToIntOr(c[1], battleStyle_));
		}
	}
}

bool GameConfig::Save(void) const
{
	const AudioManager* audio = AudioManager::GetInstance();

	std::ofstream ofs(CONFIG_PATH, std::ios::trunc);
	if (!ofs.is_open())
	{
		return false;
	}
	ofs << "CONFIG,1\n";
	if (audio != nullptr)
	{
		ofs << "bgm," << audio->GetBgmVolume() << "\n";
		ofs << "se," << audio->GetSeVolume() << "\n";
	}
	ofs << "text_speed," << textSpeed_ << "\n";
	ofs << "move_effect," << (moveEffect_ ? 1 : 0) << "\n";
	ofs << "battle_style," << battleStyle_ << "\n";
	return static_cast<bool>(ofs);
}

void GameConfig::SetTextSpeed(int speed)
{
	textSpeed_ = std::max(0, std::min(TEXT_SPEED_COUNT - 1, speed));
}

double GameConfig::GetTextCharsPerSec(void) const
{
	// おそい・ふつう・はやい
	static const double CPS[TEXT_SPEED_COUNT] = { 15.0, 30.0, 70.0 };
	return CPS[std::max(0, std::min(TEXT_SPEED_COUNT - 1, textSpeed_))];
}
