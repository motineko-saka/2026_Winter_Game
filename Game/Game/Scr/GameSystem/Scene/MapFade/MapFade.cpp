#include "MapFade.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <string>
#include <DxLib.h>
#include "../../../AppSystem/Application/Application.h"
#include "../../Object/Stage/StageManager.h"

namespace
{
	const int W = Application::SCREEN_SIZE_X;
	const int H = Application::SCREEN_SIZE_Y;

	// 色
	const unsigned int BLACK = 0x000000;
	const unsigned int CURTAIN = 0x5A1024;		// 深紅の カーテン
	const unsigned int CURTAIN_DARK = 0x43091A;	// カーテンの ひだ
	const unsigned int GOLD = 0xF0C866;
	const unsigned int GOLD_DARK = 0xA87C30;
	const unsigned int CLOUD = 0xFFFFFF;
	const unsigned int CLOUD_SHADE = 0xD6E6F6;

	float Clamp01(float v)
	{
		return std::max(0.0f, std::min(1.0f, v));
	}

	float Smooth(float t)
	{
		t = Clamp01(t);
		return t * t * (3.0f - 2.0f * t);
	}

	// ステージ → 戦闘背景の パス（BattleBackground.csv）
	const std::string& BackgroundOf(int stageId)
	{
		static std::map<int, std::string> table;
		static bool loaded = false;
		static const std::string empty;
		if (!loaded)
		{
			loaded = true;
			std::ifstream ifs("Data/CSVData/BattleBackground.csv");
			std::string line;
			while (std::getline(ifs, line))
			{
				const size_t comma = line.find(',');
				if (line.empty() || line[0] == '#' || comma == std::string::npos)
				{
					continue;
				}
				table[std::atoi(line.c_str())] = line.substr(comma + 1, line.find(',', comma + 1) - comma - 1);
			}
		}
		auto it = table.find(stageId);
		return (it != table.end()) ? it->second : empty;
	}

	bool HasAny(const std::string& path, std::initializer_list<const char*> keys)
	{
		for (const char* key : keys)
		{
			if (path.find(key) != std::string::npos)
			{
				return true;
			}
		}
		return false;
	}

	// いちばん 遠い すみまでの きょり（この 半径なら 画面が ぜんぶ 見える）
	float FullRadius(int x, int y)
	{
		const float fx = static_cast<float>(std::max(x, W - x));
		const float fy = static_cast<float>(std::max(y, H - y));
		return std::sqrt(fx * fx + fy * fy) + 8.0f;
	}

	// まるい あなの 外がわを ぬる
	void FillOutside(int x, int y, float r)
	{
		if (r < 1.0f)
		{
			DrawBox(0, 0, W, H, BLACK, TRUE);
			return;
		}
		const int STEP = 4;		// ドット絵に あわせて 4ドットずつ
		for (int top = 0; top < H; top += STEP)
		{
			const float dy = static_cast<float>(top + STEP / 2 - y);
			const float in = r * r - dy * dy;
			if (in <= 0.0f)
			{
				DrawBox(0, top, W, top + STEP, BLACK, TRUE);
				continue;
			}
			const int half = static_cast<int>(std::sqrt(in)) / STEP * STEP;
			if (x - half > 0)
			{
				DrawBox(0, top, x - half, top + STEP, BLACK, TRUE);
			}
			if (x + half < W)
			{
				DrawBox(x + half, top, W, top + STEP, BLACK, TRUE);
			}
		}
	}

	// 建物の 出入り。open＝あなの ひらきぐあい（0〜1）
	void DrawDoor(float open, int x, int y)
	{
		const float r = FullRadius(x, y) * open * open;		// 小さい ところは ゆっくり
		FillOutside(x, y, r);
		if (r > 6.0f)
		{
			DrawCircle(x, y, static_cast<int>(r) + 2, GOLD, FALSE, 5);		// 金の ふち
			DrawCircle(x, y, static_cast<int>(r) + 10, GOLD_DARK, FALSE, 2);
		}
	}

	// どうくつ など：ふちが ぼんやりした ランプの あかり
	void DrawCave(float open, int x, int y)
	{
		const float r = FullRadius(x, y) * open * open;
		static const int LAYERS = 5;
		for (int i = 0; i < LAYERS; i++)
		{
			const float layer = r * (1.0f + 0.16f * i);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, (i == LAYERS - 1) ? 255 : 70);
			FillOutside(x, y, layer);
		}
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(120 * (1.0f - open)));	// 全体も すこし くらく
		DrawBox(0, 0, W, H, BLACK, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	// カーテン：進む 向きの さきから 出てきて、うしろへ ぬけていく
	void DrawRoad(bool opening, float t, int dx, int dy)
	{
		const bool horizontal = (dx != 0);
		const bool plus = horizontal ? (dx > 0) : (dy > 0);		// 右・下へ 進んでいる
		const int length = horizontal ? W : H;
		const int width = horizontal ? H : W;
		const int LACE = 30;									// レースの 山の 半径
		const float s = Smooth(t);

		// 「さき」から はかった きょりで 考える。おおう：0 → length、ひらく：さきの ほうから あいていく
		const int edge = static_cast<int>((length + LACE * 2 + 12) * s) - LACE - 6;
		const int from = opening ? edge : -LACE * 4;
		const int to = opening ? length + LACE * 4 : edge;

		// さきからの きょり a〜b・よこ p〜q の 四角
		auto box = [=](int a, int b, int p, int q, unsigned int color)
			{
				a = std::max(a, 0);
				b = std::min(b, length);
				if (a >= b)
				{
					return;
				}
				const int lo = plus ? length - b : a;
				const int hi = plus ? length - a : b;
				if (horizontal)
				{
					DrawBox(lo, p, hi, q, color, TRUE);
				}
				else
				{
					DrawBox(p, lo, q, hi, color, TRUE);
				}
			};
		auto circle = [=](int a, int p, int r, unsigned int color)
			{
				const int pos = plus ? length - a : a;
				DrawCircle(horizontal ? pos : p, horizontal ? p : pos, r, color, TRUE);
			};

		// レース（金の ふちどり → 布）
		for (int pass = 0; pass < 2; pass++)
		{
			for (int p = 0; p <= width + LACE; p += LACE * 2 - 8)
			{
				circle(edge, p, pass == 0 ? LACE + 5 : LACE, pass == 0 ? GOLD : CURTAIN);
			}
		}
		box(from, to, 0, width, CURTAIN);
		// ひだ（たて じま）
		for (int p = 18; p < width; p += 88)
		{
			box(from, to, p, p + 26, CURTAIN_DARK);
		}
		// ふちに そった 金の 線と 玉かざり
		const int in = opening ? 1 : -1;
		box(std::min(edge + in * 16, edge + in * 22), std::max(edge + in * 16, edge + in * 22), 0, width, GOLD);
		box(std::min(edge + in * 27, edge + in * 29), std::max(edge + in * 27, edge + in * 29), 0, width, GOLD_DARK);
		for (int p = 0; p <= width + LACE; p += LACE * 2 - 8)
		{
			circle(edge - in * 8, p, 6, GOLD);
		}
	}

	// くも：画面を マスに わけて、じゅんばんに ふくらむ
	void DrawFly(bool opening, float t)
	{
		const int COLS = 9;
		const int ROWS = 6;
		const float cell = static_cast<float>(W) / (COLS - 1);
		const float cellY = static_cast<float>(H) / (ROWS - 1);
		for (int pass = 0; pass < 2; pass++)		// 影 → くも
		{
			for (int j = 0; j < ROWS; j++)
			{
				for (int i = 0; i < COLS; i++)
				{
					// 下から わいて、上へ 晴れていく
					const float order = (static_cast<float>(ROWS - 1 - j) / (ROWS - 1)) * 0.45f + ((i * 5 + j * 3) % 4) * 0.04f;
					const float local = Smooth((t - order) / 0.43f);
					const float grow = opening ? 1.0f - local : local;
					const int r = static_cast<int>(134.0f * grow);
					if (r <= 1)
					{
						continue;
					}
					const int cx = static_cast<int>(i * cell) + ((j % 2 == 0) ? 0 : 24);
					const int cy = static_cast<int>(j * cellY) - static_cast<int>((opening ? -1.0f : 1.0f) * (grow - 1.0f) * 40.0f);
					if (pass == 0)
					{
						DrawCircle(cx, cy + 9, r + 5, CLOUD_SHADE, TRUE);
					}
					else
					{
						DrawCircle(cx, cy, r, CLOUD, TRUE);
					}
				}
			}
		}
	}
}

bool MapFade::IsDark(int stageId)
{
	return HasAny(BackgroundOf(stageId), { "cave", "ruins", "mansion", "victory", "hideout" });
}

bool MapFade::IsIndoor(int stageId)
{
	// 地名の ない マップは 家や お店の 中
	return HasAny(BackgroundOf(stageId), { "indoor", "palace" })
		|| StageManager::GetInstance()->GetStageName(stageId).empty();
}

MapFade::Kind MapFade::KindOf(int fromStage, int toStage)
{
	if (fromStage == toStage)
	{
		return Kind::SHORT;
	}
	if (IsDark(fromStage) || IsDark(toStage))
	{
		return Kind::CAVE;
	}
	if (IsIndoor(fromStage) || IsIndoor(toStage))
	{
		return Kind::DOOR;
	}
	return Kind::ROAD;
}

int MapFade::Frames(Kind kind, bool opening)
{
	switch (kind)		// 60 で 1びょう
	{
	case Kind::DOOR:	return opening ? 26 : 22;
	case Kind::ROAD:	return opening ? 24 : 22;
	case Kind::CAVE:	return opening ? 36 : 28;
	case Kind::FLY:		return opening ? 44 : 40;
	default:			return opening ? 14 : 12;
	}
}

void MapFade::Draw(Kind kind, bool opening, float t, int x, int y, int dx, int dy)
{
	t = Clamp01(t);
	// すっかり おおわれた ところ（ここで マップが きりかわる）
	const bool covered = opening ? (t <= 0.0f) : (t >= 1.0f);
	const float open = opening ? t : 1.0f - t;
	switch (kind)
	{
	case Kind::DOOR:
		DrawDoor(open, x, y);
		break;
	case Kind::CAVE:
		DrawCave(open, x, y);
		break;
	case Kind::ROAD:
		if (dx == 0 && dy == 0)
		{
			dx = 1;
		}
		DrawRoad(opening, t, dx, (dx != 0) ? 0 : dy);
		break;
	case Kind::FLY:
		if (covered)
		{
			DrawBox(0, 0, W, H, CLOUD, TRUE);
		}
		else
		{
			DrawFly(opening, t);
		}
		break;
	default:
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * (1.0f - open)));
		DrawBox(0, 0, W, H, BLACK, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		break;
	}
}
