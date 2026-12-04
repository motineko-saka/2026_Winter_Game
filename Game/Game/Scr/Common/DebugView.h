#pragma once
#include <DxLib.h>

// デバッグ表示（左上の 文字・右上の FPS・プレイヤーの 当たり判定の 四角）を 出すか
//
//   Release ビルド … いつも 出さない（デバッグ表示の コードも 入らない）
//   Debug ビルド   … はじめは 出す。F3 キーで 出す／消す を きりかえられる
//
// 使い方：
//   #ifdef _DEBUG
//   if (DebugView::IsVisible()) { …デバッグ表示… }
//   #endif
//   Application の 毎フレームで DebugView::Update() を 呼ぶ（F3 の きりかえ）
namespace DebugView
{
#ifdef _DEBUG
	inline bool& VisibleFlag(void)
	{
		static bool visible = true;		// Debug ビルドで 起動したときに 出すか
		return visible;
	}

	inline bool IsVisible(void)
	{
		return VisibleFlag();
	}

	inline void Update(void)
	{
		static bool prev = false;
		const bool now = (CheckHitKey(KEY_INPUT_F3) != 0);
		if (now && !prev)
		{
			VisibleFlag() = !VisibleFlag();
		}
		prev = now;
	}
#else
	inline bool IsVisible(void)
	{
		return false;
	}

	inline void Update(void)
	{
	}
#endif
}
