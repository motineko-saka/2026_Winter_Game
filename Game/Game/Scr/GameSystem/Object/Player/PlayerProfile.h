#pragma once
#include <string>

// =============================================================
// プレイヤー（主人公）の なまえ
//   ・「はじめから」で 名前を きめる／メニューの「トレーナー」で かえられる
//   ・セーブデータ（game.csv の 5行目）に 入る
//   ・台本（Data/Story/*.txt）や Trainer.csv の セリフに {player} と 書くと、この 名前に おきかわる
// =============================================================
namespace PlayerProfile
{
	// 何も きめていない ときの 名前
	inline const char* DefaultName(void) { return "まりあ"; }

	// いまの 名前（ゲーム全体で 1つ）
	inline std::string& NameRef(void)
	{
		static std::string name = DefaultName();
		return name;
	}

	inline const std::string& GetName(void) { return NameRef(); }

	// 空なら もとの 名前に もどす
	inline void SetName(const std::string& name)
	{
		NameRef() = name.empty() ? std::string(DefaultName()) : name;
	}

	// 文章の {player} を 名前に おきかえる
	inline std::string Apply(std::string text)
	{
		static const std::string TOKEN = "{player}";
		size_t pos = 0;
		while ((pos = text.find(TOKEN, pos)) != std::string::npos)
		{
			text.replace(pos, TOKEN.size(), GetName());
			pos += GetName().size();
		}
		return text;
	}
}
