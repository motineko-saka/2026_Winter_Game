#pragma once

// デバッグの「どこでも はいれる モード」（F2 で 入れる／切る。GameScene）
//
//   入れて いる あいだ
//     ・かべ・見はりの 人・かぎの かかった とびら・しかけを すりぬけて 歩ける（マップの 外へは 出られない）
//     ・やせいの モンスターも トレーナーも 勝負を しかけて こない
//     ・ふんだだけ・入っただけで 始まる 話は 始まらない（話しかけるのは できる）
//   フラグや セーブデータは かえない。切れば もとどおり
//
//   Release ビルドでは いつも 切れたまま（キーも きかない）
namespace DebugWalk
{
#ifdef _DEBUG
	inline bool& Flag(void)
	{
		static bool on = false;
		return on;
	}

	inline bool IsOn(void)
	{
		return Flag();
	}

	inline void Toggle(void)
	{
		Flag() = !Flag();
	}
#else
	inline bool IsOn(void)
	{
		return false;
	}
#endif
}
