#pragma once

enum PlayerAnimation
{
	FRONT,		// 正面
	IDLE,		// 待機
	WALK_A,		// 移動A
	WALK_B,		// 移動B
	CLIMB_A,	// 登るA
	CLIMB_B,	// 登るB
	HIT,		// 被ダメ4
	UP_A,		// 上昇A
	UP_B,		// 上昇B
	UP_IDLE,	// 上昇待機
	DOWN_A,		// 下降A
	DOWN_B,		// 下降B

	MAX,		// 最大
};

// 1フレームに すすむ ピクセル数（前は 移動を 2回 足していたので、2.5 と 4.0 で この速さに なっていた）
//   レビュー「マップが 広いので 移動を はやく」を うけて 少し はやくした（前は 5.0 と 8.0）
static constexpr float WALK_SPEED = 6.0f;
static constexpr float DUCK_SPEED = 0.5f;
static constexpr float RUN_SPEED = 11.0f;

static constexpr int WALK_ANIM_DELAY = 4;
static constexpr int RUN_ANIM_DELAY = 1;

static constexpr float JUMP_POWOR = 5;
static constexpr float JUMP_TIME = 30;
