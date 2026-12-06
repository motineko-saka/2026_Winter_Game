#include "BattleTransitionScene.h"
#include <algorithm>
#include <cmath>
#include <DxLib.h>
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
	const unsigned int GRASS_DARK = 0x1B5E20;
	const unsigned int GRASS_MID = 0x2E7D32;
	const unsigned int GRASS_LIGHT = 0x43A047;
	const unsigned int GRASS_TIP = 0x66BB6A;
	const unsigned int TILE_FACE = 0x0A0A14;	// 裏返った 四角（ほぼ 黒）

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
	if (intro_ == BattleIntro::TRAINER)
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
	if (intro_ == BattleIntro::TRAINER)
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
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, std::max(0, alpha));
		DrawBox(0, 0, sw, sh, 0xFFFFFF, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		return;
	}

	// 草が 下から ゆれながら のびてくる
	const float t = EaseOut(Clamp01(static_cast<float>(frame_ - FLASH_FRAMES) / GRASS_RISE_FRAMES));
	const float bladeH = sh * 0.22f;
	const float top = sh + bladeH - (sh + bladeH * 2.0f) * t;	// t=1 で 草の 先まで 画面の 上に 出る
	DrawGrassRow(sw, sh, top, frame_);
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
