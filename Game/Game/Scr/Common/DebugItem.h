#pragma once

// デバッグの「どうぐが へらない モード」（F6 の 画面で 入れる／切る。DebugItemScene）
//   入れて いる あいだは、つかっても 売っても もたせても バッグの 数が へらない（Inventory::Remove）
//   セーブデータには のこらない。Release ビルドでは いつも 切れたまま
namespace DebugItem
{
#ifdef _DEBUG
	inline bool& Flag(void)
	{
		static bool on = false;
		return on;
	}

	inline bool IsInfinite(void)
	{
		return Flag();
	}

	inline void Toggle(void)
	{
		Flag() = !Flag();
	}
#else
	inline bool IsInfinite(void)
	{
		return false;
	}

	inline void Toggle(void)
	{
	}
#endif
}
