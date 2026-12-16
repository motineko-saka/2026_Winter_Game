#include "DebugStageScene.h"
#include <algorithm>
#include <map>
#include <queue>
#include <set>
#include <DxLib.h>
#include "../SceneManager.h"
#include "../MapScene/MapScene.h"
#include "../../Object/Stage/StageManager.h"
#include "../../UI/UiSkin.h"
#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../../AppSystem/Audio/AudioManager.h"

namespace
{
	const int ROWS = 15;		// 1画面に 出す 行の 数
	const int ROW_H = 32;
	const int LIST_X = 110;
	const int LIST_Y = 130;

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
	}

	// 地名の ない マップ（建物の 中）の よびかた。マップの ファイル名から きめる
	std::string KindName(const std::string& file)
	{
		static const char* const TABLE[][2] =
		{
			{ "home_1f", "じぶんの いえ 1F" }, { "home_2f", "じぶんの いえ 2F" }, { "_lab", "けんきゅうじょ" },
			{ "chapel", "せいどう" }, { "shop", "おみせ" }, { "forest_gate", "もりの ゲート" },
			{ "lighthouse", "とうだい" }, { "shrine", "ほこら" }, { "onsen", "おんせん" },
			{ "office", "オフィス" }, { "tower", "ビル" }, { "house", "いえ" },
		};
		for (const auto& t : TABLE)
		{
			if (file.find(t[0]) != std::string::npos)
			{
				return t[1];
			}
		}
		return "たてもの";
	}
}

DebugStageScene::DebugStageScene(GoFunc go)
	: go_(std::move(go))
{
}

DebugStageScene::~DebugStageScene(void)
{
}

void DebugStageScene::Init(void)
{
	BuildGroups();

	// いま いる ところから 始める
	group_ = 0;
	room_ = 0;
	top_ = 0;
	const int current = StageManager::GetInstance()->GetCurrentStageId();
	for (int g = 0; g < static_cast<int>(groups_.size()); g++)
	{
		for (int r = 0; r < static_cast<int>(groups_[g].rooms.size()); r++)
		{
			if (groups_[g].rooms[r].stageId == current)
			{
				group_ = g;
				room_ = 0;
				MoveRoom(r);
				return;
			}
		}
	}
}

void DebugStageScene::Load(void)
{
}

void DebugStageScene::LoadEnd(void)
{
	Init();
}

void DebugStageScene::Release(void)
{
}

void DebugStageScene::BuildGroups(void)
{
	groups_.clear();
	StageManager* sm = StageManager::GetInstance();
	std::map<int, Group> byPlace;

	for (int id : sm->GetStageIds())
	{
		// どの 町・道の 中か：マップ画面の 表に なければ、とびらを たどって さがす
		int place = -1;
		std::queue<int> open;
		std::set<int> seen;
		open.push(id);
		seen.insert(id);
		while (!open.empty() && place < 0)
		{
			const int s = open.front();
			open.pop();
			place = MapScene::PlaceOf(s);
			for (int next : sm->GetWarpTargets(s))
			{
				if (seen.insert(next).second)
				{
					open.push(next);
				}
			}
		}

		Group& g = byPlace[place];
		Room room;
		room.stageId = id;
		room.name = sm->GetStageName(id);
		if (room.name.empty())
		{
			room.name = KindName(sm->GetStageFile(id));
		}
		if (id == place)
		{
			g.placeId = place;
			g.name = room.name;
			g.rooms.insert(g.rooms.begin(), room);	// 町・道 そのものは いちばん 上
		}
		else
		{
			g.rooms.push_back(room);
		}
	}

	// 町を 先に、道などを あとに ならべる
	for (int pass = 0; pass < 2; pass++)
	{
		for (auto& it : byPlace)
		{
			if (MapScene::IsTown(it.first) == (pass == 0))
			{
				if (it.second.name.empty())
				{
					it.second.name = "そのほか";
				}
				groups_.push_back(it.second);
			}
		}
	}
}

void DebugStageScene::MoveGroup(int add)
{
	const int count = static_cast<int>(groups_.size());
	group_ = (group_ + add + count) % count;
	room_ = 0;
	top_ = 0;
	AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
}

void DebugStageScene::MoveRoom(int add)
{
	const int count = static_cast<int>(groups_[group_].rooms.size());
	room_ = (room_ + add + count) % count;
	top_ = (std::min)(top_, room_);
	top_ = (std::max)(top_, room_ - ROWS + 1);
}

void DebugStageScene::Update(void)
{
	if (groups_.empty() || Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK) || Trg(KEY_INPUT_F4))
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
		SceneManager::GetInstance()->PopScene();	// この あと this は 消えている
		return;
	}

	if (Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_A))		{ MoveGroup(-1); }
	else if (Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_D))	{ MoveGroup(1); }
	else if (Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_W))
	{
		MoveRoom(-1);
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
	else if (Trg(KEY_INPUT_DOWN) || Trg(KEY_INPUT_S))
	{
		MoveRoom(1);
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}

	if (Trg(KEY_INPUT_RETURN) || Trg(KEY_INPUT_SPACE))
	{
		const int stageId = groups_[group_].rooms[room_].stageId;
		int x = 0;
		int y = 0;
		if (!StageManager::GetInstance()->FindEntrance(stageId, x, y))
		{
			AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);	// 入口が ない マップ
			return;
		}
		AudioManager::GetInstance()->PlaySE(SoundID::SE_DECIDE);
		const GoFunc go = go_;
		if (go)
		{
			go(stageId, x, y);
		}
		SceneManager::GetInstance()->PopScene();	// この あと this は 消えている
	}
}

void DebugStageScene::Draw(void)
{
	const int SW = Application::SCREEN_SIZE_X;
	const int SH = Application::SCREEN_SIZE_Y;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
	DrawBox(0, 0, SW, SH, 0x000000, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	UiSkin::DrawWindow(60, 24, SW - 60, SH - 24);
	UiSkin::DrawTitle(100, 48, "[DEBUG] ばしょ いちらん");
	if (groups_.empty())
	{
		return;
	}

	const Group& g = groups_[group_];
	const int count = static_cast<int>(g.rooms.size());
	DrawFormatString(LIST_X, 92, UiSkin::GOLD, "＜ %s ＞　%d / %d", g.name.c_str(), group_ + 1, static_cast<int>(groups_.size()));

	const int current = StageManager::GetInstance()->GetCurrentStageId();
	for (int i = 0; i < ROWS && top_ + i < count; i++)
	{
		const Room& r = g.rooms[top_ + i];
		const int y = LIST_Y + i * ROW_H;
		const bool selected = (top_ + i == room_);
		if (selected)
		{
			UiSkin::DrawSelectRow(LIST_X - 10, y, SW - 110);
			UiSkin::DrawCursor(LIST_X - 30, y);
		}
		DrawFormatString(LIST_X, y, selected ? UiSkin::GOLD : UiSkin::TEXT, "%3d　%s%s",
			r.stageId, r.name.c_str(), (r.stageId == current) ? "　（いま ここ）" : "");
	}
	if (top_ > 0)					{ UiSkin::DrawScrollArrow(SW - 100, LIST_Y, true); }
	if (top_ + ROWS < count)		{ UiSkin::DrawScrollArrow(SW - 100, LIST_Y + (ROWS - 1) * ROW_H, false); }

	DrawString(LIST_X, SH - 72, "←→：町・道　↑↓：たてもの　Enter：とぶ　ESC：やめる", UiSkin::TEXT_SUB);
}
