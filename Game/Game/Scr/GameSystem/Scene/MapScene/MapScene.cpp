#include "MapScene.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include "../SceneManager.h"
#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../../AppSystem/Audio/AudioManager.h"
#include "../../../Utility/Utility.h"

namespace
{
	// マップ画像の 大きさ（FlyMap.csv の 座標は この 画像の ピクセルで 書く）。読みこんだ 画像から とりなおす
	int IMAGE_W = 1200;
	int IMAGE_H = 675;
	const char* const MAP_IMAGE = "Data/Image/UI/Map/Map/map.png";
	const char* const ICON_IMAGE = "Data/Image/Player/Idle.png";
	const char* const DATA_FILE = "Data/CSVData/FlyMap.csv";

	// 画面の 中で マップを 描く ところ（上の 地名の 帯と 下の 説明の 間。たて横の 比は 画像と 同じ 16:9）
	const int MAP_TOP = 48;
	const int PANEL_H = 84;

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
	}

	std::vector<std::string> SplitBy(const std::string& s, char sep)
	{
		std::vector<std::string> out;
		std::string cur;
		for (char c : s)
		{
			if (c == sep)
			{
				out.push_back(cur);
				cur.clear();
			}
			else
			{
				cur += c;
			}
		}
		out.push_back(cur);
		return out;
	}

	int ToInt(const std::string& s, int def = 0)
	{
		try { return std::stoi(s); }
		catch (const std::exception&) { return def; }
	}
}

std::vector<MapScene::Place> MapScene::places_;
std::map<int, int> MapScene::parent_;
bool MapScene::loaded_ = false;
MapScene::VisitedFunc MapScene::visitedFunc_;
MapScene::FlyFunc MapScene::flyFunc_;
MapScene::CurrentFunc MapScene::currentFunc_;
bool MapScene::debugAll_ = false;

MapScene::MapScene(int closeCount)
	: closeCount_((std::max)(1, closeCount))
{
}

MapScene::~MapScene(void)
{
	Release();		// PopScene では Release が 呼ばれないので、ここでも 画像を 消す
}

// =============================================================
// ゲーム画面との つなぎ
// =============================================================

void MapScene::SetGameHooks(VisitedFunc visited, FlyFunc fly, CurrentFunc current)
{
	visitedFunc_ = std::move(visited);
	flyFunc_ = std::move(fly);
	currentFunc_ = std::move(current);
}

void MapScene::ClearGameHooks(void)
{
	visitedFunc_ = nullptr;
	flyFunc_ = nullptr;
	currentFunc_ = nullptr;
}

void MapScene::LoadData(void)
{
	if (loaded_)
	{
		return;
	}
	loaded_ = true;
	places_.clear();
	parent_.clear();

	std::ifstream ifs(DATA_FILE);
	std::string line;
	while (std::getline(ifs, line))
	{
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty() || line[0] == '#') continue;
		std::vector<std::string> c = SplitBy(line, ',');
		if (c.size() < 3 || c[0].empty()) continue;

		if (c[0] == "INNER")
		{
			// INNER,ステージID,親のステージID
			parent_[ToInt(c[1], -1)] = ToInt(c[2], -1);
			continue;
		}
		if (c.size() < 6) continue;

		// 種類,ステージID,名前,着地X,着地Y,マップの四角,色
		Place p;
		if (c[0] == "TOWN") p.kind = Kind::TOWN;
		else if (c[0] == "ROUTE") p.kind = Kind::ROUTE;
		else if (c[0] == "SEA") p.kind = Kind::SEA;
		else if (c[0] == "SPOT") p.kind = Kind::SPOT;
		else continue;
		p.stageId = ToInt(c[1], -1);
		p.name = c[2];
		p.landX = ToInt(c[3]);
		p.landY = ToInt(c[4]);
		int bestArea = -1;
		for (const std::string& r : SplitBy(c[5], '/'))
		{
			std::vector<std::string> v = SplitBy(r, ':');
			if (v.size() < 4) continue;
			Rect rc{ ToInt(v[0]), ToInt(v[1]), ToInt(v[2]), ToInt(v[3]) };
			p.rects.push_back(rc);
			// いちばん 大きい 四角の まんなかを、その 場所の まんなかに する
			const int area = (rc.x2 - rc.x1) * (rc.y2 - rc.y1);
			if (area > bestArea)
			{
				bestArea = area;
				p.cx = (rc.x1 + rc.x2) / 2;
				p.cy = (rc.y1 + rc.y2) / 2;
			}
		}
		if (c.size() >= 7 && c[6].size() >= 6)
		{
			p.hasColor = true;
			p.color = static_cast<unsigned int>(std::strtoul(c[6].c_str(), nullptr, 16));
		}
		if (c.size() >= 10 && !c[7].empty())
		{
			p.maskPath = c[7];
			p.maskX = ToInt(c[8]);
			p.maskY = ToInt(c[9]);
		}
		if (p.stageId >= 0 && !p.rects.empty())
		{
			places_.push_back(p);
		}
	}
}

int MapScene::PlaceOf(int stageId)
{
	LoadData();
	for (const Place& p : places_)
	{
		if (p.stageId == stageId)
		{
			return stageId;
		}
	}
	auto it = parent_.find(stageId);
	return (it != parent_.end()) ? it->second : -1;
}

// =============================================================
// シーン
// =============================================================

void MapScene::Init(void)
{
	Load();
}

void MapScene::Load(void)
{
	LoadData();
	map_handle_ = LoadGraph(MAP_IMAGE);
	if (map_handle_ != -1)
	{
		int w = 0;
		int h = 0;
		GetGraphSize(map_handle_, &w, &h);
		if (w > 0 && h > 0)
		{
			IMAGE_W = w;
			IMAGE_H = h;
		}
	}
	icon_handle_ = LoadGraph(ICON_IMAGE);
	masks_.clear();
	for (const Place& p : places_)
	{
		masks_.push_back(p.maskPath.empty() ? -1 : LoadGraph(p.maskPath.c_str()));
	}
	layer_ = MakeScreen(IMAGE_W, IMAGE_H, FALSE);

	// いまの 場所から はじめる
	const int stage = currentFunc_ ? currentFunc_() : -1;
	current_ = FindPlaceIndex(PlaceOf(stage));
	cursor_ = (current_ >= 0) ? current_ : 0;
	confirm_ = false;
	frame_ = 0;
	message_.clear();
	messageTimer_ = 0;
}

void MapScene::LoadEnd(void)
{
	Init();
}

int MapScene::FindPlaceIndex(int stageId) const
{
	for (int i = 0; i < static_cast<int>(places_.size()); i++)
	{
		if (places_[i].stageId == stageId)
		{
			return i;
		}
	}
	return -1;
}

bool MapScene::IsVisited(const Place& p) const
{
	if (current_ >= 0 && places_[current_].stageId == p.stageId)
	{
		return true;
	}
	return visitedFunc_ ? visitedFunc_(p.stageId) : false;
}

bool MapScene::CanFly(const Place& p) const
{
	if (!flyFunc_)
	{
		return false;
	}
	if (debugAll_)
	{
		return true;
	}
	return IsVisited(p) && (p.kind == Kind::TOWN || p.kind == Kind::ROUTE);
}

void MapScene::MoveCursor(int dx, int dy)
{
	if (places_.empty())
	{
		return;
	}
	const Place& from = places_[cursor_];
	int best = -1;
	double bestScore = 1e18;
	for (int i = 0; i < static_cast<int>(places_.size()); i++)
	{
		if (i == cursor_) continue;
		const double vx = places_[i].cx - from.cx;
		const double vy = places_[i].cy - from.cy;
		const double along = vx * dx + vy * dy;			// おした 向きへの きょり
		if (along <= 0) continue;
		const double side = std::fabs(vx * dy - vy * dx);	// 横への ずれ
		const double score = along + side * 2.5;
		if (score < bestScore)
		{
			bestScore = score;
			best = i;
		}
	}
	if (best >= 0)
	{
		cursor_ = best;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
}

void MapScene::Update(void)
{
	frame_++;
	if (messageTimer_ > 0)
	{
		messageTimer_--;
	}

#ifdef _DEBUG
	// デバッグ：L で「ぜんぶの 場所に とべる」を 切りかえ
	if (Trg(KEY_INPUT_L))
	{
		debugAll_ = !debugAll_;
		message_ = debugAll_ ? "[DEBUG] ぜんぶの ばしょに とべるように しました" : "[DEBUG] もとに もどしました";
		messageTimer_ = 120;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_DECIDE);
	}
#endif

	if (places_.empty())
	{
		if (Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK) || Trg(KEY_INPUT_M))
		{
			SceneManager::GetInstance()->PopScene();
		}
		return;
	}

	// 「とびますか？」の 確認
	if (confirm_)
	{
		if (Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_DOWN))
		{
			confirmCursor_ = 1 - confirmCursor_;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
		}
		if (Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK))
		{
			confirm_ = false;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
			return;
		}
		if (Trg(KEY_INPUT_RETURN) || Trg(KEY_INPUT_SPACE))
		{
			if (confirmCursor_ != 0)
			{
				confirm_ = false;
				AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
				return;
			}
			// とぶ（ワープしてから、マップ（と メニュー）を 閉じる）
			const Place p = places_[cursor_];
			const int closeCount = closeCount_;
			const FlyFunc fly = flyFunc_;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_DECIDE);
			if (fly)
			{
				fly(p.stageId, p.landX, p.landY);
			}
			// PopScene で この シーンは 消えるので、ここから あとは メンバーを さわらない
			for (int i = 0; i < closeCount; i++)
			{
				SceneManager::GetInstance()->PopScene();
			}
			return;
		}
		return;
	}

	// とじる
	if (Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK) || Trg(KEY_INPUT_M))
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
		SceneManager::GetInstance()->PopScene();
		return;
	}

	// カーソル
	if (Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_A)) MoveCursor(-1, 0);
	else if (Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_D)) MoveCursor(1, 0);
	else if (Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_W)) MoveCursor(0, -1);
	else if (Trg(KEY_INPUT_DOWN) || Trg(KEY_INPUT_S)) MoveCursor(0, 1);

	// とぶ
	if (Trg(KEY_INPUT_RETURN) || Trg(KEY_INPUT_SPACE))
	{
		const Place& p = places_[cursor_];
		if (CanFly(p))
		{
			confirm_ = true;
			confirmCursor_ = 0;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_DECIDE);
		}
		else
		{
			if (!IsVisited(p))
			{
				message_ = "まだ いったことが ない ばしょだ";
			}
			else if (!flyFunc_)
			{
				message_ = "いまは とべない";
			}
			else
			{
				message_ = "ここへは とべない";
			}
			messageTimer_ = 90;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
		}
	}
}

// =============================================================
// 描画
// =============================================================

// マップを 描く 四角（画面の 座標。たて横の 比は 画像と 同じ）
static void MapArea(int& x0, int& y0, int& w, int& h)
{
	h = Application::SCREEN_SIZE_Y - MAP_TOP - PANEL_H - 16;
	w = h * IMAGE_W / IMAGE_H;
	if (w > Application::SCREEN_SIZE_X)
	{
		w = Application::SCREEN_SIZE_X;
		h = w * IMAGE_H / IMAGE_W;
	}
	x0 = (Application::SCREEN_SIZE_X - w) / 2;
	y0 = MAP_TOP;
}

int MapScene::SX(int x) const
{
	int x0, y0, w, h;
	MapArea(x0, y0, w, h);
	return x0 + x * w / IMAGE_W;
}

int MapScene::SY(int y) const
{
	int x0, y0, w, h;
	MapArea(x0, y0, w, h);
	return y0 + y * h / IMAGE_H;
}

void MapScene::Draw(void)
{
	const int SW = Application::SCREEN_SIZE_X;
	const int SH = Application::SCREEN_SIZE_Y;
	const unsigned int BLACK = GetColor(0, 0, 0);
	const unsigned int WHITE = GetColor(255, 255, 255);

	DrawBox(0, 0, SW, SH, BLACK, TRUE);

	if (places_.empty())
	{
		if (map_handle_ != -1)
		{
			DrawExtendGraph(SX(0), SY(0), SX(IMAGE_W), SY(IMAGE_H), map_handle_, TRUE);
		}
		DrawFormatString(40, SH - 60, WHITE, "FlyMap.csv が よみこめません　ESC：もどる");
		return;
	}

	// マップ・まだ 行っていない 場所の 暗さ・えらんでいる 場所の 光り
	DrawMapLayer();
	const Place& sel = places_[cursor_];

	// いま いる 場所（主人公の アイコンが ぴょこぴょこ）
	if (current_ >= 0)
	{
		const Place& cur = places_[current_];
		const int x = SX(cur.cx);
		const int y = SY(cur.cy) - 18 - static_cast<int>(std::fabs(std::sin(frame_ * 0.12)) * 6.0);
		DrawOval(x, SY(cur.cy) + 6, 12, 4, GetColor(0, 0, 0), TRUE);
		if (icon_handle_ != -1)
		{
			DrawRotaGraph(x, y, 0.75, 0.0, icon_handle_, TRUE);
		}
		else
		{
			DrawCircle(x, y, 10, GetColor(230, 40, 40), TRUE);
			DrawCircle(x, y, 10, WHITE, FALSE);
		}
	}

	// 上：タイトル
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
	DrawBox(0, 0, SW, 44, BLACK, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	DrawFormatString(20, 14, WHITE, "リュウシ地方");
	if (current_ >= 0)
	{
		DrawFormatString(200, 14, GetColor(255, 220, 120), "いま いる ところ： %s", places_[current_].name.c_str());
	}
	if (debugAll_)
	{
		DrawFormatString(SW - 300, 14, GetColor(255, 120, 120), "[DEBUG] ぜんぶ とべる（L）");
	}

	// 下：えらんでいる 場所
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 200);
	DrawBox(20, SH - PANEL_H - 12, SW - 20, SH - 12, BLACK, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	DrawBox(20, SH - PANEL_H - 12, SW - 20, SH - 12, WHITE, FALSE);
	const bool visited = IsVisited(sel);
	DrawFormatString(40, SH - PANEL_H, WHITE, "%s", visited || debugAll_ ? sel.name.c_str() : "？？？");
	const char* status = "";
	if (current_ == cursor_) status = "いま いる ところ";
	else if (CanFly(sel)) status = "Enter：ここへ とぶ";
	else if (!visited) status = "まだ いったことが ない";
	else status = "ここへは とべない";
	DrawFormatString(360, SH - PANEL_H, CanFly(sel) ? GetColor(255, 230, 120) : GetColor(170, 170, 170), "%s", status);
	if (messageTimer_ > 0)
	{
		DrawFormatString(40, SH - PANEL_H + 34, GetColor(255, 160, 160), "%s", message_.c_str());
	}
	else
	{
		DrawFormatString(40, SH - PANEL_H + 34, GetColor(170, 170, 170), "↑↓←→：えらぶ　Enter：とぶ　ESC／M：もどる");
	}

	// 「とびますか？」
	if (confirm_)
	{
		const int x1 = SW / 2 - 220;
		const int y1 = SH / 2 - 70;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 230);
		DrawBox(x1, y1, x1 + 440, y1 + 140, BLACK, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		DrawBox(x1, y1, x1 + 440, y1 + 140, WHITE, FALSE);
		DrawFormatString(x1 + 30, y1 + 26, WHITE, "%s へ とびますか？", sel.name.c_str());
		const char* labels[2] = { "はい", "いいえ" };
		for (int i = 0; i < 2; i++)
		{
			const int x = x1 + 110 + i * 160;
			if (i == confirmCursor_)
			{
				DrawFormatString(x - 24, y1 + 86, GetColor(255, 170, 40), ">");
			}
			DrawFormatString(x, y1 + 86, WHITE, "%s", labels[i]);
		}
	}
}

void MapScene::DrawShade(int index, int r, int g, int b, int alpha) const
{
	const Place& p = places_[index];
	const int mask = (index < static_cast<int>(masks_.size())) ? masks_[index] : -1;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	if (mask != -1)
	{
		// マスク（白）を 色を かけて 描く → その 場所の ピクセルだけ ぬれる
		SetDrawBright(r, g, b);
		DrawGraph(p.maskX, p.maskY, mask, TRUE);
		SetDrawBright(255, 255, 255);
	}
	else
	{
		for (const Rect& rc : p.rects)
		{
			DrawBox(rc.x1, rc.y1, rc.x2 + 1, rc.y2 + 1, GetColor(r, g, b), TRUE);	// DrawBox は 右下を ふくまない
		}
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void MapScene::DrawMapLayer(void)
{
	// うらの 画面が 作れなかったら、そのまま のばして 描く（暗さは なし）
	if (layer_ == -1)
	{
		if (map_handle_ != -1)
		{
			DrawExtendGraph(SX(0), SY(0), SX(IMAGE_W), SY(IMAGE_H), map_handle_, TRUE);
		}
		return;
	}

	// 1. 画像の 大きさの まま うらの 画面に 描く（ここでは のばさないので、マスクと ピクセルが ぴったり 合う）
	const int prevScreen = GetDrawScreen();
	SetDrawScreen(layer_);
	ClearDrawScreen();
	if (map_handle_ != -1)
	{
		DrawGraph(0, 0, map_handle_, TRUE);
	}

	// 画像に 描いていない 道（色の 指定が ある ときだけ）
	for (const Place& p : places_)
	{
		if (p.hasColor)
		{
			for (const Rect& rc : p.rects)
			{
				DrawBox(rc.x1, rc.y1, rc.x2 + 1, rc.y2 + 1, p.color, TRUE);
			}
		}
	}

	// まだ 行ったことの ない 場所は 暗く
	for (int i = 0; i < static_cast<int>(places_.size()); i++)
	{
		if (!IsVisited(places_[i]))
		{
			DrawShade(i, 0, 0, 0, 175);
		}
	}

	// えらんでいる 場所は 点めつして 光る
	const bool blink = (frame_ / 15) % 2 == 0;
	DrawShade(cursor_, 255, 255, 140, blink ? 150 : 70);

	SetDrawScreen(prevScreen);

	// 2. 画面に 合わせて のばす
	DrawExtendGraph(SX(0), SY(0), SX(IMAGE_W), SY(IMAGE_H), layer_, FALSE);
}

void MapScene::Release(void)
{
	for (int h : masks_)
	{
		if (h != -1)
		{
			DeleteGraph(h);
		}
	}
	masks_.clear();
	if (layer_ != -1)
	{
		DeleteGraph(layer_);
		layer_ = -1;
	}
	// 読み込んだグラフィックハンドルを解放
	if (map_handle_ != -1)
	{
		DeleteGraph(map_handle_);
		map_handle_ = -1;
	}
	if (icon_handle_ != -1)
	{
		DeleteGraph(icon_handle_);
		icon_handle_ = -1;
	}
}
