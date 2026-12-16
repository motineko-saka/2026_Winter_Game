#include "FieldSound.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>
#include <DxLib.h>
#include "StageManager.h"
#include "../../../AppSystem/Audio/AudioManager.h"

namespace
{
	const std::string FIELD_DIR = "Data/Sound/SE/Field/";
	const std::string STEP_DIR = "Data/Sound/SE/Step/";
	const int FIELD_VOLUME = 85;
	const int STEP_VARIANTS = 6;			// 足音の しゅるい（_1〜_6）
	const float FIRST_STEP = 24.0f;			// あるきはじめて 1歩めが 鳴るまでの 長さ（ピクセル）
	const float TELEPORT = 64.0f;			// 1フレームに これより うごいたら ワープと みなす

	bool IsPalace(int s)	{ return s == 4 || s == 5 || (s >= 50 && s <= 56) || s == 59 || (s >= 86 && s <= 90); }	// 59 は まよいやしき（大きな とびら）
	bool IsChapel(int s)	{ return s == 8 || s == 91 || (s >= 60 && s <= 68); }
	bool IsShop(int s)		{ return s == 9 || (s >= 70 && s <= 78); }
	bool IsHideout(int s)	{ return s >= 81 && s <= 85; }
}

void FieldSound::Play(const std::string& name)
{
	if (!name.empty())
	{
		AudioManager::GetInstance()->PlaySeFile(FIELD_DIR + name + ".wav", FIELD_VOLUME);
	}
}

void FieldSound::PlayEmote(const std::string& mark)
{
	if (mark == "!" || mark == "！")		{ Play("emote_surprise"); }
	else if (mark == "?" || mark == "？")	{ Play("emote_question"); }
	else if (mark == "♪")					{ Play("emote_happy"); }
	else									{ Play("emote_dots"); }
}

std::string FieldSound::DepartSe(int fromStage, int toStage, MapFade::Kind kind, const std::string& ground)
{
	switch (kind)
	{
	case MapFade::Kind::FLY:
		return "fly";

	case MapFade::Kind::SHORT:
		return (ground == "sand") ? "quicksand" : "warp";		// 流砂に のまれる ／ 転移陣

	case MapFade::Kind::ROAD:
		return "road";

	case MapFade::Kind::CAVE:
		// 中から 中へ：階段・はしご（おなじ どうくつの 1F ⇔ B1F など）
		if (MapFade::IsDark(fromStage) && MapFade::IsDark(toStage))
		{
			return "stairs";
		}
		if (IsPalace(fromStage) || IsPalace(toStage))		{ return "palace"; }
		if (IsHideout(fromStage) || IsHideout(toStage))		{ return "door"; }
		return "cave";

	case MapFade::Kind::DOOR:
		if (IsPalace(fromStage) || IsPalace(toStage))		{ return "palace"; }
		if (IsChapel(toStage))								{ return "chapel"; }
		if (IsShop(toStage))								{ return "shop"; }
		if (MapFade::IsIndoor(fromStage) && MapFade::IsIndoor(toStage))	{ return "stairs"; }
		return "door";
	}
	return "";
}

std::string FieldSound::ArriveSe(int toStage, MapFade::Kind kind)
{
	(void)toStage;
	return (kind == MapFade::Kind::DOOR) ? "door_close" : "";
}

void FieldSound::Load(const std::string& filename)
{
	groundKind_.clear();
	objectKind_.clear();
	std::ifstream ifs(filename.c_str());
	std::string line;
	while (std::getline(ifs, line))
	{
		while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == ','))
		{
			line.pop_back();
		}
		if (line.empty() || line[0] == '#')
		{
			continue;
		}
		std::vector<std::string> c;
		std::stringstream ss(line);
		std::string cell;
		while (std::getline(ss, cell, ','))
		{
			c.push_back(cell);
		}
		if (c.size() < 2)
		{
			continue;
		}
		if (c[0] == "VOLUME")		{ volume_ = std::atoi(c[1].c_str()); }
		else if (c[0] == "WALK")	{ walkDistance_ = static_cast<float>(std::max(16, std::atoi(c[1].c_str()))); }
		else if (c[0] == "RUN")		{ runDistance_ = static_cast<float>(std::max(16, std::atoi(c[1].c_str()))); }
		else if (c[0] == "GROUND" || c[0] == "OBJECT")
		{
			// GROUND,地面の 名前,チップ,チップ,…
			std::unordered_map<int, std::string>& table = (c[0] == "GROUND") ? groundKind_ : objectKind_;
			for (size_t i = 2; i < c.size(); i++)
			{
				table[std::atoi(c[i].c_str())] = c[1];
			}
		}
	}
}

std::string FieldSound::GroundAt(float worldX, float worldY) const
{
	int tx = 0;
	int ty = 0;
	int ground = -1;
	int object = -1;
	if (StageManager::GetInstance()->GetChipNos(worldX, worldY, tx, ty, ground, object))
	{
		auto o = objectKind_.find(object);
		if (o != objectKind_.end())
		{
			return o->second;
		}
		auto g = groundKind_.find(ground);
		if (g != groundKind_.end())
		{
			return g->second;
		}
	}
	return "dirt";
}

void FieldSound::Reset(float x, float y)
{
	lastX_ = x;
	lastY_ = y;
	moving_ = false;
	sliding_ = false;
	jumping_ = false;
}

void FieldSound::UpdateStep(float x, float y, bool running, bool sliding, bool jumping, bool surfing)
{
	const float moved = std::fabs(x - lastX_) + std::fabs(y - lastY_);
	lastX_ = x;
	lastY_ = y;
	if (moved > TELEPORT)
	{
		Reset(x, y);
		return;
	}

	// 段差を とんだ・おりた
	if (jumping != jumping_)
	{
		jumping_ = jumping;
		Play(jumping ? "jump" : "land");
		rest_ = running ? runDistance_ : walkDistance_;
	}
	// すべりはじめた
	if (sliding && !sliding_)
	{
		Play("slide");
	}
	sliding_ = sliding;

	if (moved < 0.5f)
	{
		moving_ = false;
		return;
	}
	if (jumping || sliding)
	{
		return;
	}
	const float step = surfing ? runDistance_ * 1.5f : (running ? runDistance_ : walkDistance_);
	if (!moving_)
	{
		moving_ = true;
		rest_ = FIRST_STEP;
	}
	rest_ = std::min(rest_, step) - moved;
	if (rest_ > 0.0f)
	{
		return;
	}
	rest_ += step;
	variant_ = (variant_ + 1 + GetRand(STEP_VARIANTS - 2)) % STEP_VARIANTS;	// まえと ちがう もの
	const std::string kind = surfing ? "swim" : GroundAt(x, y + 12.0f);
	// 1歩ごとに 大きさと 高さを 少し かえる（はしる ときは 強く ふむ）
	const int volume = std::min(100, volume_ * (running ? 120 : 100) * (88 + GetRand(20)) / 10000);
	const int pitch = (running ? 97 : 95) + GetRand(9);
	AudioManager::GetInstance()->PlaySeFile(STEP_DIR + kind + "_" + std::to_string(variant_ + 1) + ".wav", volume, pitch);
}
