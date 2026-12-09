#include "BattleTransitionScene.h"
#include <algorithm>
#include <cmath>
#include <DxLib.h>
#include <fstream>
#include <map>
#include <string>
#include "../../Object/Stage/StageManager.h"
#include "../SceneManager.h"
#include "../BattleScene/BattleScene.h"
#include "../../../AppSystem/Audio/AudioManager.h"

namespace
{
	// ---------- 野生（草むら） ----------
	const int FLASH_FRAMES = 16;		// はじめに 画面が 2回 光る
	const int GRASS_RISE_FRAMES = 34;	// 草が 下から のびて 画面を おおう
	const int GRASS_PART_FRAMES = 32;	// 戦闘画面で 草を 左右に かきわける

	// ---------- トレーナー（四角が 裏返る） ----------
	const int TILE_ROWS = 9;			// 画面の 縦を 何まいに わけるか（1280x720 なら 80px の 四角）
	const int TILE_STEP = 2;			// となりの ななめの 列が 裏返りはじめるまでの フレーム数
	const int TILE_FLIP = 10;			// 1まいが 裏返るのに かかる フレーム数
	const int REVEAL_STEP = 1;			// 戦闘画面で 裏返して 見せるとき（すこし はやく）
	const int REVEAL_FLIP = 8;

	const int HOLD_FRAMES = 8;			// おおい おわってから 戦闘画面に かわるまで

	// 色
	unsigned int GRASS_DARK = 0x1B5E20;		// 草の 色（森では こい 色に かわる：SetStyleColors）
	unsigned int GRASS_MID = 0x2E7D32;
	unsigned int GRASS_LIGHT = 0x43A047;
	unsigned int GRASS_TIP = 0x66BB6A;
	unsigned int TILE_FACE = 0x0A0A14;		// 裏返った 四角（ほぼ 黒。場所で 色みが かわる）

	// ---------- 場所ごとの 演出（BattleBackground.csv の 4列め） ----------
	//   GRASS 草むら　FOREST 森（こい 草）　DUST 洞窟（土けむり）　SNOW 雪（ふぶき）
	//   SAND 砂（すなあらし）　WATER 海（波）　GHOST おばけ（やみが とじる）
	//   PALACE_GRAND など … パレス（パレスの いろの まくが しまって、まんなかに 紋章が 光る。トレーナー戦も これ）
	enum class Style { GRASS, FOREST, DUST, SNOW, SAND, WATER, GHOST, PALACE };
	Style g_style = Style::GRASS;			// いま 使っている 演出（Start で きめる）
	int g_palace = 0;						// パレスの 番号（PALACE_NAMES の じゅん）

	const char* const PALACE_NAMES[8] = { "GRAND", "SOUND", "SUNNY", "TOMONO", "IYOKAZE", "BLADE", "WALTZ", "SETOKA" };
	struct PalaceColors
	{
		unsigned int curtain, dark, trim, emblem, symbol;
	};
	//                                   まく      こい まく  ふち      紋章の 地   しるし
	const PalaceColors PALACE_COLORS[8] = {
		{ 0x2448A0, 0x152C66, 0xE8C048, 0xF4F0E6, 0x2A6CD0 },	// グランドシティ（風）
		{ 0xC07830, 0x7A4818, 0xF0D070, 0xF6E6C4, 0xB07020 },	// サラウンド（砂時計）
		{ 0xE8A020, 0x9A6410, 0xFFF0A0, 0xFFF8E0, 0xF08020 },	// サニー（太陽）
		{ 0x1E9AA8, 0x106068, 0xE8F4F8, 0xEAF8FA, 0x2070C0 },	// トモノ（波）
		{ 0x3C9A5A, 0x205E36, 0xF0D890, 0xF4F0E0, 0xD05050 },	// イヨカゼ（おんせん）
		{ 0x6A3C9C, 0x3E2260, 0xE0C060, 0xF2EEE4, 0x404050 },	// ブレイド（刀）
		{ 0xC0306A, 0x781C40, 0xF4D070, 0xFAEEF2, 0xC0306A },	// ワルツ（音符）
		{ 0xC83A34, 0x80201C, 0xF4D070, 0xFFF6E6, 0xD08020 },	// セトカ（星）
	};

	const char* const BATTLE_BG_CSV = "Data/CSVData/BattleBackground.csv";

	Style ParseStyle(const std::string& s)
	{
		if (s == "FOREST") return Style::FOREST;
		if (s == "DUST") return Style::DUST;
		if (s == "SNOW") return Style::SNOW;
		if (s == "SAND") return Style::SAND;
		if (s == "WATER") return Style::WATER;
		if (s == "GHOST") return Style::GHOST;
		if (s.compare(0, 7, "PALACE_") == 0) return Style::PALACE;
		return Style::GRASS;
	}

	int ParsePalace(const std::string& s)
	{
		for (int i = 0; i < 8; i++)
		{
			if (s == std::string("PALACE_") + PALACE_NAMES[i]) return i;
		}
		return 0;
	}

	// マップID → 演出（最初の 1回だけ 読む。-1 の 行は 書いていない マップ）
	Style StyleForStage(int stageId)
	{
		static std::map<int, Style> table;
		static std::map<int, int> palaces;
		static bool loaded = false;
		if (!loaded)
		{
			loaded = true;
			std::ifstream ifs(BATTLE_BG_CSV);
			std::string line;
			while (std::getline(ifs, line))
			{
				if (!line.empty() && line.back() == '\r') line.pop_back();
				if (line.empty() || line[0] == '#') continue;
				std::string cells[4];
				int n = 0;
				for (char c : line)
				{
					if (c == ',')
					{
						if (++n >= 4) break;
						continue;
					}
					cells[n] += c;
				}
				try
				{
					table[std::stoi(cells[0])] = ParseStyle(cells[3]);
					palaces[std::stoi(cells[0])] = ParsePalace(cells[3]);
				}
				catch (const std::exception&)
				{
					// 数字に なっていない 行は 読みとばす
				}
			}
		}
		auto it = table.find(stageId);
		if (it == table.end()) it = table.find(-1);
		if (it != table.end())
		{
			g_palace = palaces[it->first];
		}
		return (it != table.end()) ? it->second : Style::GRASS;
	}

	void SetStyleColors(Style st)
	{
		const bool forest = (st == Style::FOREST);
		GRASS_DARK = forest ? 0x0F3A18 : 0x1B5E20;
		GRASS_MID = forest ? 0x1C4D22 : 0x2E7D32;
		GRASS_LIGHT = forest ? 0x2E6E30 : 0x43A047;
		GRASS_TIP = forest ? 0x8FBF5A : 0x66BB6A;
		switch (st)
		{
		case Style::FOREST: TILE_FACE = 0x08140A; break;
		case Style::DUST:   TILE_FACE = 0x1A120C; break;
		case Style::SNOW:   TILE_FACE = 0x0E1A30; break;
		case Style::SAND:   TILE_FACE = 0x22160A; break;
		case Style::WATER:  TILE_FACE = 0x06142A; break;
		case Style::GHOST:  TILE_FACE = 0x16081E; break;
		case Style::PALACE: TILE_FACE = PALACE_COLORS[g_palace].dark; break;
		default:            TILE_FACE = 0x0A0A14; break;
		}
	}

	// 土けむり・ふぶき・すなあらし・波・やみ の 色
	const unsigned int DUST_DARK = 0x4A3424;
	const unsigned int DUST_MID = 0x7A5C40;
	const unsigned int DUST_LIGHT = 0xA88A66;
	const unsigned int DUST_HI = 0xC8AE88;
	const unsigned int SNOW_WHITE = 0xEEF4FF;
	const unsigned int SNOW_BLUE = 0xB8CCEE;
	const unsigned int SAND_DARK = 0xB88A48;
	const unsigned int SAND_MID = 0xD8AE68;
	const unsigned int SAND_LIGHT = 0xF0D49A;
	const unsigned int WATER_DARK = 0x0E4A8A;
	const unsigned int WATER_MID = 0x1E6EB8;
	const unsigned int WATER_LIGHT = 0x5AA8E6;
	const unsigned int WATER_FOAM = 0xE6F6FF;
	const unsigned int GHOST_DARK = 0x120818;
	const unsigned int GHOST_EDGE = 0x5A2A78;
	const unsigned int GHOST_GLOW = 0xA070D0;

	float Clamp01(float v)
	{
		return std::max(0.0f, std::min(1.0f, v));
	}

	float EaseOut(float t)
	{
		return 1.0f - (1.0f - t) * (1.0f - t);
	}

	float EaseIn(float t)
	{
		return t * t;
	}

	// 草の 1本ごとの ばらつき（0〜1。毎回 おなじ 値に なるように 番号から 作る）
	float Rand01(int i)
	{
		unsigned int x = static_cast<unsigned int>(i) * 2654435761u + 12345u;
		x ^= x >> 13;
		x *= 0x5bd1e995u;
		x ^= x >> 15;
		return (x & 0xFFFF) / 65535.0f;
	}

	void ScreenSize(int& w, int& h)
	{
		GetDrawScreenSize(&w, &h);
	}

	// 横向きの 草の ふち（下が 草で うまっていて、上に 草が はえている）
	//   top … 草が うまっている ところの 上の はし
	void DrawGrassRow(int sw, int sh, float top, int frame)
	{
		const float bladeH = sh * 0.22f;
		const float bladeW = sw / 28.0f;
		const int count = static_cast<int>(sw / bladeW) + 3;

		// うしろの 草（こい色・せが 高い）
		for (int i = -1; i < count; i++)
		{
			const float x = i * bladeW - bladeW * 0.5f;
			const float h = bladeH * (0.75f + 0.35f * Rand01(i * 3 + 1));
			const float sway = std::sin(frame * 0.35f + i * 0.9f) * bladeW * 0.35f;
			DrawTriangle(static_cast<int>(x), static_cast<int>(top + 4),
				static_cast<int>(x + bladeW * 1.7f), static_cast<int>(top + 4),
				static_cast<int>(x + bladeW * 0.85f + sway), static_cast<int>(top - h), GRASS_DARK, TRUE);
		}
		// うまっている ところ
		DrawBox(0, static_cast<int>(top), sw, sh, GRASS_MID, TRUE);
		// まえの 草（あかるい色・すこし ひくい）
		for (int i = -1; i < count; i++)
		{
			const float x = i * bladeW;
			const float h = bladeH * (0.45f + 0.3f * Rand01(i * 7 + 5));
			const float sway = std::sin(frame * 0.45f + i * 1.7f) * bladeW * 0.45f;
			const int tipX = static_cast<int>(x + bladeW * 0.6f + sway);
			const int tipY = static_cast<int>(top + bladeH * 0.15f - h);
			DrawTriangle(static_cast<int>(x), static_cast<int>(top + bladeH * 0.2f),
				static_cast<int>(x + bladeW * 1.2f), static_cast<int>(top + bladeH * 0.2f),
				tipX, tipY, GRASS_LIGHT, TRUE);
			DrawLine(static_cast<int>(x + bladeW * 0.6f), static_cast<int>(top + bladeH * 0.2f), tipX, tipY, GRASS_TIP);
		}
	}

	// 縦向きの 草の カーテンの うまっている ところ。dir = +1 なら 左の カーテン、-1 なら 右の カーテン
	void DrawGrassCurtainBody(int sw, int sh, float edge, int dir)
	{
		if (dir > 0)
		{
			DrawBox(0, 0, static_cast<int>(edge), sh, GRASS_MID, TRUE);
		}
		else
		{
			DrawBox(static_cast<int>(edge), 0, sw, sh, GRASS_MID, TRUE);
		}
	}

	// 縦向きの 草の カーテンの ふちに はえる 草。dir = +1 なら 右むき、-1 なら 左むき
	void DrawGrassCurtain(int sw, int sh, float edge, int dir, int frame)
	{
		(void)sw;
		const float bladeLen = sw * 0.12f;
		const float bladeW = sh / 16.0f;
		const int count = static_cast<int>(sh / bladeW) + 3;

		for (int layer = 0; layer < 2; layer++)
		{
			const unsigned int color = (layer == 0) ? GRASS_DARK : GRASS_LIGHT;
			for (int i = -1; i < count; i++)
			{
				const float y = i * bladeW + (layer == 0 ? 0.0f : bladeW * 0.5f);
				const float len = bladeLen * ((layer == 0 ? 0.8f : 0.5f) + 0.35f * Rand01(i * 5 + layer * 31 + (dir > 0 ? 0 : 99)));
				const float sway = std::sin(frame * 0.4f + i * 1.3f + layer) * bladeW * 0.4f;
				const int baseX = static_cast<int>(edge - dir * 4);
				const int tipX = static_cast<int>(edge + dir * len);
				const int tipY = static_cast<int>(y + bladeW * 0.8f + sway);
				DrawTriangle(baseX, static_cast<int>(y), baseX, static_cast<int>(y + bladeW * 1.6f), tipX, tipY, color, TRUE);
				if (layer == 1)
				{
					DrawLine(baseX, static_cast<int>(y + bladeW * 0.8f), tipX, tipY, GRASS_TIP);
				}
			}
		}
	}

	// 四角の 並び（右上から ななめに 順番）
	void TileGrid(int sw, int sh, int& size, int& cols, int& rows)
	{
		size = std::max(8, sh / TILE_ROWS);
		cols = (sw + size - 1) / size;
		rows = (sh + size - 1) / size;
	}

	int TileOrder(int col, int row, int cols)
	{
		return (cols - 1 - col) + row;	// 右上が 0。左下に いくほど 大きい
	}

	void Fill(int sw, int sh, unsigned int color, int alpha)
	{
		if (alpha <= 0) return;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, std::min(255, alpha));
		DrawBox(0, 0, sw, sh, color, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	// ---------- 土けむり（洞窟） ----------
	// 1つの けむりの かたまり：小さい 丸を 5つ 重ねた もくもくの 形（かげ → 本体 → 上の 明るい ところ）
	void DrawPuff(float x, float y, float r, int alpha)
	{
		if (r < 1.0f || alpha <= 0) return;
		static const float OX[5] = { 0.0f, -0.55f, 0.55f, -0.25f, 0.3f };
		static const float OY[5] = { 0.0f, 0.2f, 0.18f, -0.4f, -0.35f };
		static const float OR[5] = { 0.62f, 0.45f, 0.48f, 0.42f, 0.38f };
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, std::min(255, alpha));
		for (int k = 0; k < 5; k++)
		{
			DrawCircle(static_cast<int>(x + OX[k] * r), static_cast<int>(y + OY[k] * r + r * 0.1f), static_cast<int>(OR[k] * r), DUST_DARK, TRUE);
		}
		for (int k = 0; k < 5; k++)
		{
			DrawCircle(static_cast<int>(x + OX[k] * r), static_cast<int>(y + OY[k] * r), static_cast<int>(OR[k] * r * 0.92f), DUST_MID, TRUE);
		}
		for (int k = 3; k < 5; k++)
		{
			DrawCircle(static_cast<int>(x + OX[k] * r - r * 0.05f), static_cast<int>(y + OY[k] * r - r * 0.08f), static_cast<int>(OR[k] * r * 0.6f), DUST_LIGHT, TRUE);
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	const int PUFF_COUNT = 54;

	// t：0 → 1 で 下と 左右から 土けむりが もくもく わいて 画面を うめる（画面も ゆれる）
	void DrawDustCover(int sw, int sh, float t, int frame)
	{
		Fill(sw, sh, DUST_MID, static_cast<int>(Clamp01((t - 0.55f) / 0.45f) * 255));
		const float shake = (t < 0.9f) ? std::sin(frame * 1.7f) * 5.0f : 0.0f;
		for (int i = 0; i < PUFF_COUNT; i++)
		{
			const float delay = Rand01(i + 200) * 0.55f;
			const float u = EaseOut(Clamp01((t - delay) / 0.45f));
			if (u <= 0.0f) continue;
			const int side = i % 3;		// 0：下　1：左　2：右
			float x = Rand01(i) * sw;
			float y = sh * (0.55f + 0.5f * Rand01(i + 100));
			if (side == 1)
			{
				x = sw * 0.25f * Rand01(i + 50);
				y = sh * Rand01(i + 150);
			}
			if (side == 2)
			{
				x = sw - sw * 0.25f * Rand01(i + 60);
				y = sh * Rand01(i + 160);
			}
			y -= u * sh * 0.22f;	// もちあがる
			const float r = u * sh * (0.17f + 0.15f * Rand01(i + 300));
			DrawPuff(x + shake, y, r, 255);
		}
		// とびちる 小石
		for (int i = 0; i < 24; i++)
		{
			const float u = Clamp01((t - Rand01(i + 400) * 0.4f) / 0.6f);
			if (u <= 0.0f || u >= 1.0f) continue;
			const float x = sw * Rand01(i + 500) + (Rand01(i + 600) - 0.5f) * sw * 0.3f * u;
			const float y = sh - sh * 1.2f * u + sh * 0.9f * u * u;
			DrawBox(static_cast<int>(x), static_cast<int>(y), static_cast<int>(x) + 6, static_cast<int>(y) + 5, DUST_DARK, TRUE);
		}
	}

	// t：0 → 1 で けむりが 外へ ながれて うすれ、戦闘画面が 見える
	void DrawDustReveal(int sw, int sh, float t)
	{
		Fill(sw, sh, DUST_MID, static_cast<int>((1.0f - Clamp01(t * 1.8f)) * 255));
		const int alpha = static_cast<int>((1.0f - EaseIn(t)) * 255);
		for (int i = 0; i < 40; i++)
		{
			const float bx = sw * ((i % 8) + 0.5f) / 8.0f + (Rand01(i + 700) - 0.5f) * sw * 0.08f;
			const float by = sh * ((i / 8) + 0.5f) / 5.0f + (Rand01(i + 800) - 0.5f) * sh * 0.1f;
			const float dx = bx - sw * 0.5f;
			const float dy = by - sh * 0.5f;
			const float k = EaseIn(t) * 1.3f;
			const float r = sh * (0.2f + 0.08f * Rand01(i + 900)) * (1.0f - t * 0.5f);
			DrawPuff(bx + dx * k, by + dy * k - t * sh * 0.1f, r, alpha);
		}
	}

	// ---------- パレス（まくと 紋章） ----------
	float EaseOutBack(float t)
	{
		const float c = 1.70158f;
		const float u = t - 1.0f;
		return 1.0f + (c + 1.0f) * u * u * u + c * u * u;
	}

	// まくの 1まい。left が true なら 左の まく（内がわの はしが edge）
	void DrawCurtainPanel(int sw, int sh, float edge, bool left, int frame)
	{
		const PalaceColors& pc = PALACE_COLORS[g_palace];
		const int x0 = left ? static_cast<int>(edge - sw * 0.5f - 20) : static_cast<int>(edge);
		const int x1 = left ? static_cast<int>(edge) : static_cast<int>(edge + sw * 0.5f + 20);
		DrawBox(x0, 0, x1, sh, pc.dark, TRUE);
		// ひだ（ゆらゆら）
		const int fold = 48;
		for (int k = 0; k * fold < x1 - x0 + fold; k++)
		{
			const int fx = (left ? x1 - (k + 1) * fold : x0 + k * fold);
			const int sway = static_cast<int>(std::sin(frame * 0.15f + k) * 3.0f);
			DrawBox(fx + 6 + sway, 0, fx + fold - 10 + sway, sh, pc.curtain, TRUE);
			DrawBox(fx + 12 + sway, 0, fx + 18 + sway, sh, ((pc.curtain & 0xFEFEFE) >> 1) + 0x404040, TRUE);
		}
		// 内がわの 金の ふちと ふさ
		const int ex = left ? x1 - 12 : x0;
		DrawBox(ex, 0, ex + 12, sh, pc.trim, TRUE);
		DrawLine(left ? x1 - 13 : x0 + 12, 0, left ? x1 - 13 : x0 + 12, sh, 0x000000, 2);
		for (int y = 0; y < sh; y += 24)
		{
			const int tx = left ? x1 : x0;
			const int dir = left ? 1 : -1;
			DrawTriangle(tx, y, tx, y + 20, tx + dir * 10, y + 10, pc.trim, TRUE);
		}
		// すその ふさ
		for (int x = x0; x < x1; x += 16)
		{
			DrawTriangle(x, sh - 24, x + 16, sh - 24, x + 8, sh - 8, pc.trim, TRUE);
		}
		DrawBox(x0, sh - 30, x1, sh - 22, pc.trim, TRUE);
	}

	// 上の かざり布（まくの 上を とおる おび）
	void DrawValance(int sw, float y, int frame)
	{
		const PalaceColors& pc = PALACE_COLORS[g_palace];
		const int h = 56;
		DrawBox(0, static_cast<int>(y), sw, static_cast<int>(y) + h, pc.curtain, TRUE);
		for (int x = 0; x < sw + 64; x += 64)
		{
			DrawCircle(x + 32, static_cast<int>(y) + h, 32, pc.curtain, TRUE);
			DrawCircle(x + 32, static_cast<int>(y) + h, 32, pc.trim, FALSE, 3);
		}
		DrawBox(0, static_cast<int>(y) + 6, sw, static_cast<int>(y) + 14, pc.trim, TRUE);
		(void)frame;
	}

	void ThickWave(float cx, float cy, float w, float amp, float phase, unsigned int col, int thick)
	{
		const int N = 16;
		for (int i = 0; i < N; i++)
		{
			const float a = static_cast<float>(i) / N, b = static_cast<float>(i + 1) / N;
			DrawLine(static_cast<int>(cx - w / 2 + w * a), static_cast<int>(cy + std::sin(a * 6.283f + phase) * amp),
				static_cast<int>(cx - w / 2 + w * b), static_cast<int>(cy + std::sin(b * 6.283f + phase) * amp), col, thick);
		}
	}

	// まんなかの 紋章（r … 半径）
	void DrawEmblem(float cx, float cy, float r, int frame, bool withShadow = true)
	{
		if (r < 2.0f) return;
		const PalaceColors& pc = PALACE_COLORS[g_palace];
		const unsigned int c = pc.symbol;
		const int ix = static_cast<int>(cx), iy = static_cast<int>(cy);
		if (withShadow) DrawCircle(ix, iy + 6, static_cast<int>(r), 0x000000, TRUE);
		DrawCircle(ix, iy, static_cast<int>(r), pc.trim, TRUE);
		DrawCircle(ix, iy, static_cast<int>(r * 0.84f), pc.dark, TRUE);
		DrawCircle(ix, iy, static_cast<int>(r * 0.78f), pc.emblem, TRUE);
		for (int k = 0; k < 12; k++)
		{
			const float a = k * 6.283f / 12 + frame * 0.02f;
			DrawCircle(static_cast<int>(cx + std::cos(a) * r * 0.92f), static_cast<int>(cy + std::sin(a) * r * 0.92f),
				std::max(2, static_cast<int>(r * 0.05f)), 0xFFFFFF, TRUE);
		}
		const float s = r * 0.5f;
		const int th = std::max(3, static_cast<int>(r * 0.09f));
		switch (g_palace)
		{
		case 0:		// 風
			for (int k = -1; k <= 1; k++) ThickWave(cx, cy + k * s * 0.55f, s * 1.5f, s * 0.15f, frame * 0.2f + k, c, th);
			break;
		case 1:		// 砂時計
			DrawBox(ix - static_cast<int>(s * 0.8f), iy - static_cast<int>(s), ix + static_cast<int>(s * 0.8f), iy - static_cast<int>(s * 0.85f), c, TRUE);
			DrawBox(ix - static_cast<int>(s * 0.8f), iy + static_cast<int>(s * 0.85f), ix + static_cast<int>(s * 0.8f), iy + static_cast<int>(s), c, TRUE);
			DrawTriangle(ix - static_cast<int>(s * 0.6f), iy - static_cast<int>(s * 0.85f), ix + static_cast<int>(s * 0.6f), iy - static_cast<int>(s * 0.85f), ix, iy, c, TRUE);
			DrawTriangle(ix - static_cast<int>(s * 0.6f), iy + static_cast<int>(s * 0.85f), ix + static_cast<int>(s * 0.6f), iy + static_cast<int>(s * 0.85f), ix, iy, c, TRUE);
			break;
		case 2:		// 太陽
			for (int k = 0; k < 8; k++)
			{
				const float a = k * 6.283f / 8 + frame * 0.03f;
				DrawTriangle(static_cast<int>(cx + std::cos(a - 0.25f) * s * 0.55f), static_cast<int>(cy + std::sin(a - 0.25f) * s * 0.55f),
					static_cast<int>(cx + std::cos(a + 0.25f) * s * 0.55f), static_cast<int>(cy + std::sin(a + 0.25f) * s * 0.55f),
					static_cast<int>(cx + std::cos(a) * s * 1.05f), static_cast<int>(cy + std::sin(a) * s * 1.05f), c, TRUE);
			}
			DrawCircle(ix, iy, static_cast<int>(s * 0.5f), c, TRUE);
			break;
		case 3:		// 波
			for (int k = -1; k <= 1; k++) ThickWave(cx, cy + k * s * 0.5f, s * 1.6f, s * 0.22f, frame * 0.15f + k * 1.5f, c, th);
			break;
		case 4:		// おんせん
			DrawCircle(ix, iy + static_cast<int>(s * 0.45f), static_cast<int>(s * 0.55f), c, FALSE, th);
			for (int k = -1; k <= 1; k++)
			{
				const float x = cx + k * s * 0.4f;
				for (int i = 0; i < 6; i++)
				{
					const float y0 = cy - s * 0.95f + i * s * 0.18f, y1 = y0 + s * 0.18f;
					DrawLine(static_cast<int>(x + std::sin(i * 1.4f + frame * 0.2f) * s * 0.1f), static_cast<int>(y0),
						static_cast<int>(x + std::sin((i + 1) * 1.4f + frame * 0.2f) * s * 0.1f), static_cast<int>(y1), c, th);
				}
			}
			break;
		case 5:		// 刀
			DrawLine(ix - static_cast<int>(s), iy - static_cast<int>(s), ix + static_cast<int>(s), iy + static_cast<int>(s), c, th);
			DrawLine(ix + static_cast<int>(s), iy - static_cast<int>(s), ix - static_cast<int>(s), iy + static_cast<int>(s), c, th);
			DrawLine(ix + static_cast<int>(s * 0.45f), iy + static_cast<int>(s * 0.75f), ix + static_cast<int>(s * 0.75f), iy + static_cast<int>(s * 0.45f), pc.trim, th + 2);
			DrawLine(ix - static_cast<int>(s * 0.45f), iy + static_cast<int>(s * 0.75f), ix - static_cast<int>(s * 0.75f), iy + static_cast<int>(s * 0.45f), pc.trim, th + 2);
			break;
		case 6:		// 音符
			DrawCircle(ix - static_cast<int>(s * 0.35f), iy + static_cast<int>(s * 0.55f), static_cast<int>(s * 0.32f), c, TRUE);
			DrawBox(ix - static_cast<int>(s * 0.08f), iy - static_cast<int>(s * 0.9f), ix + static_cast<int>(s * 0.06f), iy + static_cast<int>(s * 0.55f), c, TRUE);
			DrawTriangle(ix, iy - static_cast<int>(s * 0.9f), ix + static_cast<int>(s * 0.6f), iy - static_cast<int>(s * 0.45f), ix, iy - static_cast<int>(s * 0.35f), c, TRUE);
			break;
		default:	// 星
			for (int k = 0; k < 5; k++)
			{
				const float a = -1.5708f + k * 6.283f / 5;
				DrawTriangle(ix, iy, static_cast<int>(cx + std::cos(a) * s), static_cast<int>(cy + std::sin(a) * s),
					static_cast<int>(cx + std::cos(a + 1.2566f) * s * 0.4f), static_cast<int>(cy + std::sin(a + 1.2566f) * s * 0.4f), c, TRUE);
				DrawTriangle(ix, iy, static_cast<int>(cx + std::cos(a) * s), static_cast<int>(cy + std::sin(a) * s),
					static_cast<int>(cx + std::cos(a - 1.2566f) * s * 0.4f), static_cast<int>(cy + std::sin(a - 1.2566f) * s * 0.4f), c, TRUE);
			}
			break;
		}
	}

	// t：0 → 1 で 上の かざり布が おりて、左右の まくが しまり、まんなかに 紋章が とびだす
	void DrawPalaceCover(int sw, int sh, float t, int frame)
	{
		const float c = EaseOut(Clamp01(t / 0.6f));
		DrawCurtainPanel(sw, sh, sw * 0.5f * c, true, frame);
		DrawCurtainPanel(sw, sh, sw - sw * 0.5f * c, false, frame + 3);
		DrawValance(sw, -70.0f + 70.0f * EaseOut(Clamp01(t / 0.3f)), frame);
		const float e = Clamp01((t - 0.55f) / 0.35f);
		if (e > 0.0f)
		{
			const float r = sh * 0.2f * EaseOutBack(e);
			DrawEmblem(sw * 0.5f, sh * 0.52f, r, frame);
			if (e >= 1.0f)
			{
				// きらっと 光る
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, 120);
				DrawCircle(sw / 2, static_cast<int>(sh * 0.52f), static_cast<int>(sh * 0.24f), 0xFFFFFF, FALSE, 6);
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			}
		}
	}

	// t：0 → 1 で 紋章が ひろがって きえ、まくが 左右に ひらく
	void DrawPalaceReveal(int sw, int sh, float t, int frame)
	{
		const float c = 1.0f - EaseIn(Clamp01(t * 1.1f));
		DrawCurtainPanel(sw, sh, sw * 0.5f * c, true, frame);
		DrawCurtainPanel(sw, sh, sw - sw * 0.5f * c, false, frame + 3);
		DrawValance(sw, -70.0f * EaseIn(Clamp01((t - 0.5f) * 2.0f)), frame);
		const float e = Clamp01(t * 2.5f);
		if (e < 1.0f)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>((1.0f - e) * 255));
			DrawEmblem(sw * 0.5f, sh * 0.52f, sh * 0.2f * (1.0f + e * 0.6f), frame, false);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
	}

	// ---------- 落ち葉（森） ----------
	void DrawLeaves(int sw, int sh, int frame, int alpha)
	{
		if (alpha <= 0) return;
		static const unsigned int LEAF[4] = { 0x7FB040, 0xC8A030, 0xA86A28, 0x5E9A34 };
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, std::min(255, alpha));
		for (int i = 0; i < 40; i++)
		{
			const float fall = 5.0f + 5.0f * Rand01(i + 11);
			const float y = std::fmod(Rand01(i + 3) * (sh + 60) + frame * fall, static_cast<float>(sh + 60)) - 30;
			const float x = Rand01(i) * sw + std::sin(frame * 0.12f + i) * 40.0f;
			const float a = frame * 0.2f + i;			// くるくる まわる
			const float L = 28.0f + 14.0f * Rand01(i + 21);
			const float ca = std::cos(a) * L, sa = std::sin(a) * L * 0.5f;
			const unsigned int c = LEAF[i % 4];
			DrawTriangle(static_cast<int>(x - ca), static_cast<int>(y - sa), static_cast<int>(x + ca), static_cast<int>(y + sa),
				static_cast<int>(x - sa * 0.8f), static_cast<int>(y + ca * 0.4f), c, TRUE);
			DrawTriangle(static_cast<int>(x - ca), static_cast<int>(y - sa), static_cast<int>(x + ca), static_cast<int>(y + sa),
				static_cast<int>(x + sa * 0.8f), static_cast<int>(y - ca * 0.4f), c, TRUE);
			DrawLine(static_cast<int>(x - ca), static_cast<int>(y - sa), static_cast<int>(x + ca), static_cast<int>(y + sa), 0x3A2A14, 1);
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	// ---------- ふぶき（雪） ----------
	void DrawSnowflakes(int sw, int sh, int frame, int count, int alpha)
	{
		if (alpha <= 0) return;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, std::min(255, alpha));
		for (int i = 0; i < count; i++)
		{
			const float speed = 14.0f + 16.0f * Rand01(i + 40);
			const float span = static_cast<float>(sw + 80);
			const float x = sw + 40 - std::fmod(Rand01(i) * span + frame * speed, span);
			const float y = std::fmod(Rand01(i + 90) * (sh + 40) + frame * speed * 0.55f, static_cast<float>(sh + 40)) - 20;
			const int len = static_cast<int>(10 + 22 * Rand01(i + 130));
			const int r = 2 + static_cast<int>(3 * Rand01(i + 170));
			DrawLine(static_cast<int>(x), static_cast<int>(y), static_cast<int>(x + len), static_cast<int>(y - len * 0.55f), SNOW_BLUE, 2);
			DrawCircle(static_cast<int>(x), static_cast<int>(y), r, SNOW_WHITE, TRUE);
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	// 横に ふきぬける 風の おび
	void DrawWindBands(int sw, int sh, int frame, int alpha)
	{
		if (alpha <= 0) return;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, std::min(255, alpha));
		for (int i = 0; i < 7; i++)
		{
			const float y = sh * (i + 0.5f) / 7.0f + std::sin(frame * 0.2f + i) * 14.0f;
			const float w = sh * 0.05f * (1.0f + Rand01(i + 33));
			const float off = std::fmod(frame * 40.0f + Rand01(i) * sw, sw * 2.0f) - sw * 0.5f;
			DrawTriangle(static_cast<int>(sw - off), static_cast<int>(y), static_cast<int>(sw - off + sw * 0.6f), static_cast<int>(y - w),
				static_cast<int>(sw - off + sw * 0.6f), static_cast<int>(y + w), SNOW_WHITE, TRUE);
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	void DrawSnowCover(int sw, int sh, float t, int frame)
	{
		DrawWindBands(sw, sh, frame, static_cast<int>(120 + 100 * t));
		Fill(sw, sh, SNOW_WHITE, static_cast<int>(EaseIn(t) * 255));
		DrawSnowflakes(sw, sh, frame, 140, static_cast<int>(255 * (1.0f - t * 0.3f)));
	}

	void DrawSnowReveal(int sw, int sh, float t, int frame)
	{
		Fill(sw, sh, SNOW_WHITE, static_cast<int>((1.0f - EaseOut(t)) * 255));
		DrawSnowflakes(sw, sh, frame, 110, static_cast<int>((1.0f - t) * 255));
	}

	// ---------- すなあらし（砂漠） ----------
	const int SAND_ROWS = 10;

	// 1本の 砂の おび（left から right まで。右の ふちは 波うつ）
	void DrawSandBand(int sw, int sh, int row, float left, float right, int frame)
	{
		if (right <= left) return;
		const float h = static_cast<float>(sh) / SAND_ROWS;
		const int y0 = static_cast<int>(row * h);
		const int y1 = static_cast<int>((row + 1) * h) + 1;
		const unsigned int body = (row % 2 == 0) ? SAND_MID : SAND_DARK;
		DrawBox(static_cast<int>(left), y0, static_cast<int>(right), y1, body, TRUE);
		const float wave = std::sin(frame * 0.5f + row * 1.3f) * h * 0.35f;
		if (right < sw)
		{
			DrawTriangle(static_cast<int>(right), y0, static_cast<int>(right), y1, static_cast<int>(right + h * 0.8f + wave), (y0 + y1) / 2, body, TRUE);
		}
		// 風の すじ
		for (int k = 0; k < 3; k++)
		{
			const float sx = left + std::fmod(Rand01(row * 7 + k) * sw + frame * 30.0f, std::max(1.0f, right - left));
			const int sy = y0 + static_cast<int>(h * (0.25f + 0.25f * k));
			DrawLine(static_cast<int>(sx), sy, static_cast<int>(std::min(right, sx + h * 2.5f)), sy, SAND_LIGHT, 2);
		}
	}

	void DrawSandCover(int sw, int sh, float t, int frame)
	{
		for (int r = 0; r < SAND_ROWS; r++)
		{
			const float delay = Rand01(r + 11) * 0.3f;
			const float u = EaseOut(Clamp01((t - delay) / 0.7f));
			DrawSandBand(sw, sh, r, 0.0f, (sw + sh * 0.2f) * u, frame);
		}
		// 先に とんでくる 砂つぶ
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 200);
		for (int i = 0; i < 60; i++)
		{
			const float x = std::fmod(Rand01(i) * sw + frame * (30.0f + 20.0f * Rand01(i + 5)), static_cast<float>(sw));
			const float y = Rand01(i + 77) * sh;
			DrawLine(static_cast<int>(x), static_cast<int>(y), static_cast<int>(x + 16), static_cast<int>(y + 2), SAND_LIGHT, 2);
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	void DrawSandReveal(int sw, int sh, float t, int frame)
	{
		for (int r = 0; r < SAND_ROWS; r++)
		{
			const float delay = Rand01(r + 23) * 0.25f;
			const float u = EaseIn(Clamp01((t - delay) / 0.75f));
			DrawSandBand(sw, sh, r, (sw + sh * 0.2f) * u, static_cast<float>(sw) + 2.0f, frame);
		}
	}

	// ---------- 波（海） ----------
	// top より 下を 水で うめる（水面は 波うつ）
	void DrawWater(int sw, int sh, float top, int frame)
	{
		const float amp = sh * 0.05f;
		const int step = 16;
		for (int x = 0; x < sw + step; x += step)
		{
			const float y1 = top + std::sin(x * 0.02f + frame * 0.25f) * amp;
			const float y2 = top + std::sin((x + step) * 0.02f + frame * 0.25f) * amp;
			DrawTriangle(x, static_cast<int>(y1), x + step, static_cast<int>(y2), x, sh, WATER_MID, TRUE);
			DrawTriangle(x + step, static_cast<int>(y2), x + step, sh, x, sh, WATER_MID, TRUE);
			DrawLine(x, static_cast<int>(y1), x + step, static_cast<int>(y2), WATER_FOAM, 5);
			DrawLine(x, static_cast<int>(y1 + 7), x + step, static_cast<int>(y2 + 7), WATER_LIGHT, 3);
		}
		// 深い ところの すじと あわ
		for (int i = 0; i < 6; i++)
		{
			const int y = static_cast<int>(top + amp * 2.0f + i * sh * 0.14f);
			if (y < sh) DrawBox(0, y, sw, y + 4, WATER_DARK, TRUE);
		}
		for (int i = 0; i < 26; i++)
		{
			const float y = top + amp * 2 + std::fmod(Rand01(i + 3) * sh + 1000.0f * sh - frame * 4.0f, static_cast<float>(sh));
			if (y > sh) continue;
			DrawCircle(static_cast<int>(Rand01(i) * sw), static_cast<int>(y), 3 + static_cast<int>(5 * Rand01(i + 9)), WATER_FOAM, FALSE, 2);
		}
	}

	// ---------- やみ（おばけやしき） ----------
	// 画面の まんなかに 半径 r の 穴を あけて、まわりを やみで ぬる（ふちは ゆらゆら）
	void DrawIris(int sw, int sh, float r, int frame)
	{
		if (r <= 1.0f)
		{
			DrawBox(0, 0, sw, sh, GHOST_DARK, TRUE);
			return;
		}
		const float cx = sw * 0.5f;
		const float cy = sh * 0.5f;
		const float R = std::sqrt(static_cast<float>(sw * sw + sh * sh));
		const int N = 72;
		for (int i = 0; i < N; i++)
		{
			const float a0 = i * 6.2831853f / N;
			const float a1 = (i + 1) * 6.2831853f / N;
			const float r0 = std::max(0.0f, r + std::sin(a0 * 7.0f + frame * 0.25f) * 10.0f);
			const float r1 = std::max(0.0f, r + std::sin(a1 * 7.0f + frame * 0.25f) * 10.0f);
			const int ix0 = static_cast<int>(cx + std::cos(a0) * r0), iy0 = static_cast<int>(cy + std::sin(a0) * r0);
			const int ix1 = static_cast<int>(cx + std::cos(a1) * r1), iy1 = static_cast<int>(cy + std::sin(a1) * r1);
			const int mx0 = static_cast<int>(cx + std::cos(a0) * (r0 + 18)), my0 = static_cast<int>(cy + std::sin(a0) * (r0 + 18));
			const int mx1 = static_cast<int>(cx + std::cos(a1) * (r1 + 18)), my1 = static_cast<int>(cy + std::sin(a1) * (r1 + 18));
			const int ox0 = static_cast<int>(cx + std::cos(a0) * R), oy0 = static_cast<int>(cy + std::sin(a0) * R);
			const int ox1 = static_cast<int>(cx + std::cos(a1) * R), oy1 = static_cast<int>(cy + std::sin(a1) * R);
			DrawTriangle(ix0, iy0, ix1, iy1, mx1, my1, GHOST_EDGE, TRUE);		// ふちの むらさきの おび
			DrawTriangle(ix0, iy0, mx1, my1, mx0, my0, GHOST_EDGE, TRUE);
			DrawTriangle(mx0, my0, mx1, my1, ox1, oy1, GHOST_DARK, TRUE);		// その 外の やみ
			DrawTriangle(mx0, my0, ox1, oy1, ox0, oy0, GHOST_DARK, TRUE);
			DrawLine(ix0, iy0, ix1, iy1, GHOST_GLOW, 2);
		}
	}
}

// =============================================================
// 使い方の 入口
// =============================================================

void BattleTransitionScene::Start(std::shared_ptr<BattleScene> battle, BattleIntro intro)
{
	if (battle == nullptr)
	{
		return;
	}
	if (intro == BattleIntro::NONE)
	{
		SceneManager::GetInstance()->PushScene(battle);
		return;
	}
	battle->SetIntro(intro);	// 戦闘画面の 最初に おおいを 外す 演出を 入れる
	// いまいる 場所の 演出（洞窟なら 土けむり など。BattleBackground.csv の 4列め）
	const int stageId = (StageManager::GetInstance() != nullptr) ? StageManager::GetInstance()->GetCurrentStageId() : -1;
	g_style = StyleForStage(stageId);
	SetStyleColors(g_style);

	// 戦闘の BGM は 演出の はじめから 鳴らす（戦闘画面でも おなじ曲なので 鳴らしなおさない）
	AudioManager::GetInstance()->PlayBGM(intro == BattleIntro::TRAINER ? SoundID::BGM_BATTLE_TRAINER : SoundID::BGM_BATTLE_WILD);

	auto scene = std::make_shared<BattleTransitionScene>();
	scene->battle_ = battle;
	scene->intro_ = intro;
	SceneManager::GetInstance()->PushScene(scene);
}

BattleTransitionScene::BattleTransitionScene(void)
{
}

BattleTransitionScene::~BattleTransitionScene(void)
{
}

void BattleTransitionScene::Init(void)
{
	frame_ = 0;
	captured_ = -1;
	done_ = false;
}

void BattleTransitionScene::Load(void)
{
}

void BattleTransitionScene::LoadEnd(void)
{
}

void BattleTransitionScene::Release(void)
{
	if (captured_ >= 0)
	{
		DeleteGraph(captured_);
		captured_ = -1;
	}
}

int BattleTransitionScene::CoverFrames(void) const
{
	if (intro_ == BattleIntro::TRAINER && g_style != Style::PALACE)
	{
		int size = 0;
		int cols = 0;
		int rows = 0;
		int sw = 0;
		int sh = 0;
		ScreenSize(sw, sh);
		TileGrid(sw, sh, size, cols, rows);
		return (cols - 1 + rows - 1) * TILE_STEP + TILE_FLIP + HOLD_FRAMES;
	}
	return FLASH_FRAMES + GRASS_RISE_FRAMES + HOLD_FRAMES;
}

// =============================================================
// 更新・描画（前半：おおう）
// =============================================================

void BattleTransitionScene::Update(void)
{
	if (done_)
	{
		return;
	}
	frame_++;
	if (frame_ < CoverFrames())
	{
		return;
	}

	// おおい おわった：自分を とじて 戦闘画面を 積む
	// （PopScene で この シーンは 消えるので、先に 必要な ものを 手元に うつしておく）
	done_ = true;
	std::shared_ptr<BattleScene> battle = battle_;
	Release();
	SceneManager* sm = SceneManager::GetInstance();
	sm->PopScene();
	sm->PushScene(battle);
}

void BattleTransitionScene::Draw(void)
{
	if (intro_ == BattleIntro::TRAINER && g_style != Style::PALACE)
	{
		DrawTrainerCover();
	}
	else
	{
		DrawWildCover();
	}
}

void BattleTransitionScene::DrawWildCover(void)
{
	int sw = 0;
	int sh = 0;
	ScreenSize(sw, sh);

	// 2回 光る
	if (frame_ < FLASH_FRAMES)
	{
		const int half = FLASH_FRAMES / 2;
		const int f = frame_ % half;
		const int alpha = 210 - std::abs(f * 2 - half) * 210 / half;	// 0 → 210 → 0
		unsigned int flash = 0xFFFFFF;		// おばけやしきは くらく、洞窟・砂は 土色に 光る
		if (g_style == Style::GHOST) flash = 0x2A0E3A;
		if (g_style == Style::DUST) flash = 0xE8D2B0;
		if (g_style == Style::SAND) flash = 0xFFF0C8;
		if (g_style == Style::PALACE) flash = 0xFFF4D0;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, std::max(0, alpha));
		DrawBox(0, 0, sw, sh, flash, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		return;
	}
	{
		const float raw = Clamp01(static_cast<float>(frame_ - FLASH_FRAMES) / GRASS_RISE_FRAMES);
		const float diag = std::sqrt(static_cast<float>(sw * sw + sh * sh));
		switch (g_style)
		{
		case Style::DUST:  DrawDustCover(sw, sh, raw, frame_); return;
		case Style::SNOW:  DrawSnowCover(sw, sh, raw, frame_); return;
		case Style::SAND:  DrawSandCover(sw, sh, raw, frame_); return;
		case Style::WATER: DrawWater(sw, sh, sh * 1.06f - sh * 1.14f * EaseOut(raw), frame_); return;
		case Style::GHOST: DrawIris(sw, sh, (1.0f - EaseIn(raw)) * diag * 0.55f, frame_); return;
		case Style::PALACE: DrawPalaceCover(sw, sh, raw, frame_); return;
		default: break;		// GRASS・FOREST は 草
		}
	}

	// 草が 下から ゆれながら のびてくる
	const float t = EaseOut(Clamp01(static_cast<float>(frame_ - FLASH_FRAMES) / GRASS_RISE_FRAMES));
	const float bladeH = sh * 0.22f;
	const float top = sh + bladeH - (sh + bladeH * 2.0f) * t;	// t=1 で 草の 先まで 画面の 上に 出る
	DrawGrassRow(sw, sh, top, frame_);
	if (g_style == Style::FOREST)
	{
		DrawLeaves(sw, sh, frame_, 255);
	}
}

void BattleTransitionScene::DrawTrainerCover(void)
{
	int sw = 0;
	int sh = 0;
	ScreenSize(sw, sh);

	// はじめに 今の 画面を とっておく（裏返る 四角の 表の 絵に する）
	if (captured_ < 0)
	{
		captured_ = MakeGraph(sw, sh);
		if (captured_ >= 0)
		{
			GetDrawScreenGraph(0, 0, sw, sh, captured_);
		}
	}

	int size = 0;
	int cols = 0;
	int rows = 0;
	TileGrid(sw, sh, size, cols, rows);
	for (int r = 0; r < rows; r++)
	{
		for (int c = 0; c < cols; c++)
		{
			const float p = static_cast<float>(frame_ - TileOrder(c, r, cols) * TILE_STEP) / TILE_FLIP;
			if (p <= 0.0f)
			{
				continue;	// まだ 裏返っていない
			}
			const int x = c * size;
			const int y = r * size;
			DrawBox(x, y, x + size, y + size, 0x000000, TRUE);	// 裏返る あいだの すきま
			if (p >= 1.0f)
			{
				DrawBox(x, y, x + size, y + size, TILE_FACE, TRUE);
				continue;
			}
			if (p < 0.5f)
			{
				// 表（フィールドの 絵）が 横に ちぢむ
				const int w = static_cast<int>(size * (1.0f - p * 2.0f));
				const int dx = x + (size - w) / 2;
				if (captured_ >= 0 && w > 0)
				{
					DrawRectExtendGraph(dx, y, dx + w, y + size, x, y, size, size, captured_, FALSE);
				}
				DrawLine(dx, y, dx, y + size, 0xFFFFFF);
				DrawLine(dx + w, y, dx + w, y + size, 0xFFFFFF);
			}
			else
			{
				// 裏（黒い面）が 横に ひろがる
				const int w = static_cast<int>(size * (p * 2.0f - 1.0f));
				const int dx = x + (size - w) / 2;
				DrawBox(dx, y, dx + w, y + size, TILE_FACE, TRUE);
				DrawLine(dx, y, dx, y + size, 0x8888AA);
				DrawLine(dx + w, y, dx + w, y + size, 0x8888AA);
			}
		}
	}
}

// =============================================================
// 後半（戦闘画面の 上に 描く：おおいを 外す）
// =============================================================

int BattleTransitionScene::RevealFrames(BattleIntro intro)
{
	if (intro != BattleIntro::NONE && g_style == Style::PALACE)
	{
		return GRASS_PART_FRAMES;		// パレスは 野生も トレーナーも まくが ひらく
	}
	switch (intro)
	{
	case BattleIntro::WILD:
		return GRASS_PART_FRAMES;
	case BattleIntro::TRAINER:
	{
		int sw = 0;
		int sh = 0;
		int size = 0;
		int cols = 0;
		int rows = 0;
		ScreenSize(sw, sh);
		TileGrid(sw, sh, size, cols, rows);
		return (cols - 1 + rows - 1) * REVEAL_STEP + REVEAL_FLIP;
	}
	default:
		return 0;
	}
}

void BattleTransitionScene::DrawReveal(BattleIntro intro, int frame)
{
	int sw = 0;
	int sh = 0;
	ScreenSize(sw, sh);

	if (intro != BattleIntro::NONE && g_style == Style::PALACE)
	{
		DrawPalaceReveal(sw, sh, Clamp01(static_cast<float>(frame) / GRASS_PART_FRAMES), frame + 50);
		return;
	}
	if (intro == BattleIntro::WILD && g_style != Style::GRASS && g_style != Style::FOREST)
	{
		const float t = Clamp01(static_cast<float>(frame) / GRASS_PART_FRAMES);
		const float diag = std::sqrt(static_cast<float>(sw * sw + sh * sh));
		switch (g_style)
		{
		case Style::DUST:  DrawDustReveal(sw, sh, t); break;
		case Style::SNOW:  DrawSnowReveal(sw, sh, t, frame + 50); break;
		case Style::SAND:  DrawSandReveal(sw, sh, t, frame + 50); break;
		case Style::WATER: DrawWater(sw, sh, -sh * 0.06f + sh * 1.14f * EaseIn(t), frame + 50); break;
		case Style::GHOST: DrawIris(sw, sh, EaseIn(t) * diag * 0.55f, frame + 50); break;
		default: break;
		}
		return;
	}
	if (intro == BattleIntro::WILD)
	{
		// 草を まんなかから 左右に かきわける
		const float t = EaseIn(Clamp01(static_cast<float>(frame) / GRASS_PART_FRAMES));
		const float bladeLen = sw * 0.12f;
		const float open = (sw * 0.5f + bladeLen * 1.4f) * t;
		// 左右の 板を 先に ぬってから、ふちの 草を 描く（片方の 板で もう片方の 草が かくれないように）
		DrawGrassCurtainBody(sw, sh, sw * 0.5f - open, +1);
		DrawGrassCurtainBody(sw, sh, sw * 0.5f + open, -1);
		DrawGrassCurtain(sw, sh, sw * 0.5f - open, +1, frame);
		DrawGrassCurtain(sw, sh, sw * 0.5f + open, -1, frame + 7);
		if (g_style == Style::FOREST)
		{
			DrawLeaves(sw, sh, frame + 60, static_cast<int>((1.0f - t) * 255));
		}
		return;
	}

	if (intro == BattleIntro::TRAINER)
	{
		// 黒い 四角が 右上から 順に 裏返って、戦闘画面が 見える
		int size = 0;
		int cols = 0;
		int rows = 0;
		TileGrid(sw, sh, size, cols, rows);
		for (int r = 0; r < rows; r++)
		{
			for (int c = 0; c < cols; c++)
			{
				const float p = static_cast<float>(frame - TileOrder(c, r, cols) * REVEAL_STEP) / REVEAL_FLIP;
				const int x = c * size;
				const int y = r * size;
				if (p >= 1.0f)
				{
					continue;	// もう 戦闘画面が 見えている
				}
				if (p <= 0.0f)
				{
					DrawBox(x, y, x + size, y + size, TILE_FACE, TRUE);
					continue;
				}
				if (p < 0.5f)
				{
					// 黒い面が 横に ちぢむ（うしろは すきまの 黒）
					DrawBox(x, y, x + size, y + size, 0x000000, TRUE);
					const int w = static_cast<int>(size * (1.0f - p * 2.0f));
					const int dx = x + (size - w) / 2;
					DrawBox(dx, y, dx + w, y + size, TILE_FACE, TRUE);
					DrawLine(dx, y, dx, y + size, 0x8888AA);
					DrawLine(dx + w, y, dx + w, y + size, 0x8888AA);
				}
				else
				{
					// 戦闘画面の 面が 横に ひろがる（まだ 見えていない ところを 黒で かくす）
					const int w = static_cast<int>(size * (p * 2.0f - 1.0f));
					const int dx = x + (size - w) / 2;
					DrawBox(x, y, dx, y + size, 0x000000, TRUE);
					DrawBox(dx + w, y, x + size, y + size, 0x000000, TRUE);
					DrawLine(dx, y, dx, y + size, 0xFFFFFF);
					DrawLine(dx + w, y, dx + w, y + size, 0xFFFFFF);
				}
			}
		}
	}
}
