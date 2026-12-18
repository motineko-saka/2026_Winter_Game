#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>

class ItemData;
struct ItemMasterData;

// バッグの ポケット（いまの ポケモンと おなじく 分類ごとに 分ける）
enum class BagPocket
{
	MEDICINE,	// かいふく
	BALL,		// ほうじゅ（ボール）
	BATTLE,		// バトル（おふだ・まよけ）
	BERRY,		// きのみ
	OTHER,		// どうぐ（もたせる道具・進化の石など）
	SCROLL,		// まきもの（わざマシン）
	KEY,		// たいせつな もの
	COUNT,
};

// 所持アイテムの管理クラス（バッグ）
// ・アイテムIDごとの所持数を持つ
// ・ならび順（手に入れた順。ならびかえで かえられる）と「NEW」の しるしを持つ
// ・追加／削除／所持数の取得
// ・セーブ／ロード
class Inventory
{
public:

	static const int COUNT_MAX = 999;	// 1種類あたりの所持数の上限（いまの ポケモンと おなじ）

	// ---------- ポケット ----------
	static BagPocket GetPocket(const ItemMasterData& item);	// その アイテムが 入る ポケット
	static const char* PocketName(BagPocket pocket);			// ポケットの なまえ

	Inventory();
	~Inventory();

	void Init(void);	// 初期化（空にする）
	void Release(void);	// 解放

public:

	// 追加する。上限を超える分は切り捨て。1個も入らなければfalse
	bool Add(int itemId, int count = 1);

	// 減らす。足りなければ何もせずfalse
	bool Remove(int itemId, int count = 1);

	// 所持数を ちょうど この数に する（0 なら なくす。上限を超える分は切り捨て。デバッグの「どうぐ へんしゅう」用）
	void SetCount(int itemId, int count);

	int GetCount(int itemId) const;						// 所持数（持っていなければ0）
	bool Has(int itemId, int count = 1) const;			// count個以上持っているか

	// 所持品の一覧（アイテムID → 個数。IDの小さい順）
	const std::map<int, int>& GetAll(void) const { return items_; }

	// 所持品の ならび順（アイテムID。バッグに 出す 順）
	const std::vector<int>& GetOrder(void) const { return order_; }

	// その ポケットの アイテムを ならび順に 返す（マスターに ない ものは 出さない）
	std::vector<int> GetPocketItems(const ItemData& data, BagPocket pocket) const;

	// ---------- NEW の しるし（手に入れて まだ 見ていない もの） ----------
	bool IsNew(int itemId) const { return newItems_.count(itemId) != 0; }
	void ClearNew(int itemId) { newItems_.erase(itemId); }
	bool HasNewInPocket(const ItemData& data, BagPocket pocket) const;

	// ---------- ならびかえ ----------
	enum class SortType
	{
		NUMBER,	// ばんごう じゅん（アイテムID）
		NAME,	// なまえ じゅん
		COUNT_DESC,	// おおい じゅん
	};
	void SortPocket(const ItemData& data, BagPocket pocket, SortType type);
	void MoveInPocket(int itemId, int beforeItemId);	// itemId を beforeItemId の まえに うごかす（0 なら いちばん うしろ）

public:

	// ---------- セーブ／ロード ----------

	// バッグをテキストファイルに保存する（保存先のフォルダは先に作っておくこと）
	bool Save(const std::string& path) const;

	// ファイルから読み込む。失敗した場合（ファイルなし・壊れている・存在しないアイテム等）は
	// falseを返し、今の中身は変更しない。
	bool Load(const std::string& path, const ItemData& data);

private:

	void EraseItem(int itemId);	// 一覧・ならび順・NEW から けす

	std::map<int, int> items_;	// アイテムID → 個数
	std::vector<int> order_;	// ならび順（items_ と おなじ IDが 入る）
	std::set<int> newItems_;	// NEW の しるしが ついている アイテム
};
