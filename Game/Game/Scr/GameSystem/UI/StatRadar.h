#pragma once
#include <array>
#include "../Object/Monster/MonsterData.h"

// 6つの 能力を 6角形の グラフ（レーダーチャート）で 描く
//
//   ・上が HP、そこから 時計まわりに こうげき → ぼうぎょ → すばやさ → とくぼう → とくこう（ポケモンと おなじ 並び）
//   ・values は StatIndex の 順（HP, 攻撃, 防御, 特攻, 特防, 素早さ）で わたす
//   ・座標と 半径は 実際の 画面の ピクセル（640x480 基準なら 呼ぶ側で 変換してから わたす）
//
// 使いどころ：ボックスの 個体値（最大 31）、手持ちの 努力値（最大 252）
namespace StatRadar
{
	enum class Labels
	{
		NONE,		// ラベルなし
		SHORT,		// 「攻31」のような 短い ラベル（せまい 場所 用）
		FULL,		// 「こうげき 31」のような ラベル
	};

	void Draw(int cx, int cy, int radius, const std::array<int, STAT_COUNT>& values, int maxValue,
		unsigned int fillColor, Labels labels);
}
