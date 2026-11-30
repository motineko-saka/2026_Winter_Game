#pragma once
#include <map>
#include <string>

class MonsterParty;
class MonsterBox;

// 図鑑の記録（見つけた／つかまえた）。セーブ対象（スロットの dex.csv）
//
//   ・バトルで相手のモンスターを見る      → 見つけた
//   ・手持ち・ボックスにいる（捕獲・もらう・進化） → つかまえた
class MonsterDex
{
public:

	enum class State
	{
		NONE = 0,		// まだ見ていない
		SEEN = 1,		// 見つけた
		CAUGHT = 2,		// つかまえた
	};

	void Init(void) { states_.clear(); }

	void MarkSeen(int monsterId);
	void MarkCaught(int monsterId);
	State Get(int monsterId) const;

	int CountSeen(void) const;		// 見つけた数（つかまえたものも含む）
	int CountCaught(void) const;	// つかまえた数

	// 手持ち・ボックスにいるモンスターを「つかまえた」にする（毎フレーム呼んでも軽い）
	void SyncCaught(const MonsterParty& party, const MonsterBox* box);

	// セーブ形式：1行目 DEX,1　2行目以降 図鑑番号,状態(1=見つけた 2=つかまえた)
	bool Save(const std::string& path) const;
	bool Load(const std::string& path);		// ファイルがなければ空の図鑑にして true

private:

	std::map<int, int> states_;		// 図鑑番号 → State
};
