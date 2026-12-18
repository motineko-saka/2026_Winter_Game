#pragma once
#include <string>
#include <vector>
#include "MonsterData.h"

class MonsterParty;

// ボックス（預かりシステム）
// ・ボックス（さいしょ BOX_COUNT_START 個、BOX_COUNT_MAX 個まで ふえる）に、それぞれSLOT_COUNT匹まで預けられる
// ・スロットの位置は固定（途中が空いていてもよい）
// ・手持ちとのやりとり（預ける／引き出す／入れ替え）もここで行う
class MonsterBox
{
public:

	// ボックスの数は さいしょ 8こ。うしろから 2ばんめの ボックス（7・15・23ばんめ）が
	// いっぱいに なると 8こずつ ふえる（8 → 16 → 24 → 32）
	static const int BOX_COUNT_START = 8;	// さいしょの ボックスの数
	static const int BOX_COUNT_STEP = 8;	// 1かいに ふえる ボックスの数
	static const int BOX_COUNT_MAX = 32;	// いちばん 多い ときの ボックスの数
	static const int SLOT_COUNT = 30;	// 1ボックスの収容数

	MonsterBox();
	~MonsterBox();

	void Init(void);	// 空のボックスを作る
	void Release(void);	// 解放

public:

	// ---------- 手持ちとのやりとり ----------
	// 手持ちが空、または「戦えるモンスターがいない」状態になる操作は失敗する（falseを返す）

	// 手持ち → ボックス。boxIndexが-1なら最初に空きのあるボックスへ
	bool Deposit(MonsterParty& party, int partyIndex, int boxIndex = -1);

	// ボックス → 手持ち（手持ちが満員ならfalse）
	bool Withdraw(MonsterParty& party, int boxIndex, int slotIndex);

	// 手持ちとボックスのスロットを入れ替える（スロットが空なら預けるのと同じ）
	bool SwapWithParty(MonsterParty& party, int partyIndex, int boxIndex, int slotIndex);

	// ---------- ボックスの操作 ----------

	// 空きスロットの先頭に追加（捕獲時に手持ちが満員のときなど）。boxIndexが-1なら空きのあるボックスへ
	bool Add(const MonsterInstance& monster, int boxIndex = -1);

	bool Remove(int boxIndex, int slotIndex);	// 逃がす・削除

	// ボックス内の移動。移動先が埋まっていれば入れ替える
	bool Move(int fromBox, int fromSlot, int toBox, int toSlot);

	// ---------- 取得 ----------

	MonsterInstance* Get(int boxIndex, int slotIndex);	// 空・範囲外ならnullptr
	const MonsterInstance* Get(int boxIndex, int slotIndex) const;

	int GetBoxCount(void) const { return static_cast<int>(boxes_.size()); }	// いまの ボックスの数
	int TakeAddedBoxes(void);				// 前に よんでから ふえた ボックスの数（よぶと 0 に もどる。メッセージ用）

	int GetCount(int boxIndex) const;		// そのボックスの匹数
	int GetTotalCount(void) const;			// 全ボックスの匹数
	int FindEmptyBox(void) const;			// 空きのある最初のボックス（なければ-1）
	bool IsFull(void) const;				// 全ボックスが満杯か

	const std::string& GetBoxName(int boxIndex) const;
	bool SetBoxName(int boxIndex, const std::string& name);

	// ---------- セーブ／ロード ----------

	bool Save(const std::string& path) const;
	// 失敗した場合はfalseを返し、今のボックスは変更しない
	bool Load(const std::string& path, const MonsterData& data);

private:

	struct BoxSlot
	{
		bool used = false;
		MonsterInstance monster{};
	};

	struct Box
	{
		std::string name;
		std::vector<BoxSlot> slots;
	};

	bool IsValidPosition(int boxIndex, int slotIndex) const;
	bool ExpandIfNeeded(void);					// うしろから 2ばんめが いっぱいなら ボックスを ふやす
	int FindEmptySlot(int boxIndex) const;		// ボックス内の空きスロット（なければ-1）

	void AppendBoxes(std::vector<Box>& boxes, int count) const;	// うしろに ボックスを たす（BOX_COUNT_MAX まで）

	std::vector<Box> boxes_;
	int addedBoxes_ = 0;	// まだ 知らせていない ふえた ボックスの数
};