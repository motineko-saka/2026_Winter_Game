#include "SoundManager.h"
#include <DxLib.h>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <vector>

namespace
{
	const char* const SOUND_TABLE = "Data/CSVData/Sound.csv";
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

SoundManager& SoundManager::GetInstance(void)
{
	static SoundManager instance;
	return instance;
}

void SoundManager::Load(void)
{
	if (loaded_)
	{
		return;
	}
	loaded_ = true;

	std::ifstream ifs(SOUND_TABLE);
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
		const std::vector<std::string> c = Split(line, ',');
		if (c.size() < 2 || c[0].empty() || c[1].empty())
		{
			continue;
		}
		Entry e;
		e.path = c[1];
		e.volume = std::max(0, std::min(100, ToIntOr(c.size() > 2 ? c[2] : "", 100)));
		e.loop = ToIntOr(c.size() > 3 ? c[3] : "", 1) != 0;
		table_[c[0]] = e;
	}

	LoadConfig();
}

void SoundManager::Release(void)
{
	StopBgm();
	for (auto& pair : table_)
	{
		if (pair.second.handle >= 0)
		{
			DeleteSoundMem(pair.second.handle);
		}
		pair.second.handle = -2;
	}
}

bool SoundManager::HasSound(const std::string& key) const
{
	return table_.count(key) > 0;
}

int SoundManager::GetHandle(Entry& e)
{
	if (e.handle == -2)
	{
		e.handle = LoadSoundMem(e.path.c_str());	// 失敗したら -1（以後は読み込みを試さない）
	}
	return e.handle;
}

void SoundManager::ApplyVolume(const Entry& e, bool isBgm)
{
	if (e.handle < 0)
	{
		return;
	}
	const int master = isBgm ? bgmVolume_ : seVolume_;
	ChangeVolumeSoundMem(255 * master * e.volume / 10000, e.handle);
}

void SoundManager::PlayBgm(const std::string& key)
{
	if (key == bgmKey_)
	{
		return;		// もう鳴っている（ループしないBGMが鳴り終わっていても、鳴らし直さない）
	}
	StopBgm();
	bgmKey_ = key;

	auto it = table_.find(key);
	if (it == table_.end() || GetHandle(it->second) < 0)
	{
		return;		// 素材がない：無音のまま
	}
	ApplyVolume(it->second, true);
	PlaySoundMem(it->second.handle, it->second.loop ? DX_PLAYTYPE_LOOP : DX_PLAYTYPE_BACK);
}

void SoundManager::StopBgm(void)
{
	auto it = table_.find(bgmKey_);
	if (it != table_.end() && it->second.handle >= 0)
	{
		StopSoundMem(it->second.handle);
	}
	bgmKey_.clear();
}

void SoundManager::PlaySe(const std::string& key)
{
	auto it = table_.find(key);
	if (it == table_.end() || GetHandle(it->second) < 0)
	{
		return;
	}
	ApplyVolume(it->second, false);
	PlaySoundMem(it->second.handle, DX_PLAYTYPE_BACK);	// 同じSEは頭から鳴らし直す
}

void SoundManager::SetBgmVolume(int volume)
{
	bgmVolume_ = std::max(0, std::min(100, volume));
	auto it = table_.find(bgmKey_);
	if (it != table_.end())
	{
		ApplyVolume(it->second, true);	// 鳴っているBGMにもすぐ反映する
	}
}

void SoundManager::SetSeVolume(int volume)
{
	seVolume_ = std::max(0, std::min(100, volume));
}

void SoundManager::SetTextSpeed(int speed)
{
	textSpeed_ = std::max(0, std::min(TEXT_SPEED_COUNT - 1, speed));
}

double SoundManager::GetTextCharsPerSec(void) const
{
	// おそい・ふつう・はやい
	static const double CPS[TEXT_SPEED_COUNT] = { 15.0, 30.0, 70.0 };
	return CPS[std::max(0, std::min(TEXT_SPEED_COUNT - 1, textSpeed_))];
}

void SoundManager::LoadConfig(void)
{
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
		if (c[0] == "bgm")
		{
			bgmVolume_ = std::max(0, std::min(100, ToIntOr(c[1], bgmVolume_)));
		}
		else if (c[0] == "se")
		{
			seVolume_ = std::max(0, std::min(100, ToIntOr(c[1], seVolume_)));
		}
		else if (c[0] == "text_speed")
		{
			SetTextSpeed(ToIntOr(c[1], textSpeed_));
		}
		else if (c[0] == "move_effect")
		{
			moveEffect_ = (ToIntOr(c[1], moveEffect_ ? 1 : 0) != 0);
		}
	}
}

bool SoundManager::SaveConfig(void) const
{
	std::ofstream ofs(CONFIG_PATH, std::ios::trunc);
	if (!ofs.is_open())
	{
		return false;
	}
	ofs << "CONFIG,1\n";
	ofs << "bgm," << bgmVolume_ << "\n";
	ofs << "se," << seVolume_ << "\n";
	ofs << "text_speed," << textSpeed_ << "\n";
	ofs << "move_effect," << (moveEffect_ ? 1 : 0) << "\n";
	return static_cast<bool>(ofs);
}
