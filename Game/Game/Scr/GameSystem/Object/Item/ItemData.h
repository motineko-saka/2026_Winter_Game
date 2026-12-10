#pragma once
#include <string>
#include <unordered_map>
#include "../Monster/MonsterData.h"

// アイテムの分類（バッグのポケット分けや、使える場面の目安に使う）
enum class ItemCategory
{
	MEDICINE,   // 回復薬
	BALL,       // 捕獲用のボール
	BATTLE,     // 戦闘中に能力を上げるもの
	EVOLUTION,  // 進化アイテム
	KEY,        // 大事なもの
	HOLD,       // モンスターに持たせる道具
	SCROLL,     // まきもの（技を覚える。フィールドで使う）
};

// アイテムの効果（Item.csv の「効果」列に書く名前と対応）
//   効果値の意味は効果ごとに違う：
//     HEAL_HP      … 回復するHP（9999など大きい値で全回復）
//     REVIVE       … ひんしから復活したときのHP割合（%）。50で半分、100で全快
//     CURE_STATUS  … 使わない（治す状態異常は「状態異常」列で指定。空欄ならすべて）
//     RESTORE_PP   … 各技が回復するPP（999など大きい値で全回復）
//     CATCH        … 捕獲補正（%）。100で等倍、150で1.5倍、255以上でほぼ確実
//     ATK_UP       … 攻撃ランクの上昇段階（戦闘中のみ）
//     DEF_UP       … 防御ランクの上昇段階（戦闘中のみ）
//     EVOLVE       … 使わない（どのモンスターが進化するかは MonsterEvolution.csv の必要アイテムIDで決まる）
//   ---- 持たせる道具（分類 HOLD。てもちメニューの「もちもの」で持たせる） ----
//     HOLD_ATK / HOLD_DEF / HOLD_SPATK / HOLD_SPDEF / HOLD_SPD
//                  … その能力が 効果値% 上がる（10なら1.1倍）
//     HOLD_HEAL    … ターンの終わりに最大HPの 効果値% 回復する
//     HOLD_CURE    … 状態異常になったら1回だけ治す（治す状態異常は「状態異常」列。空欄ならすべて）。使うとなくなる
//     HOLD_EXP     … もらえる経験値が 効果値% 増える（50なら1.5倍）
//   ---- まきもの（分類 SCROLL。もちものから モンスターを 選んで 使う） ----
//     TEACH_MOVE   … 効果値の 技ID の 技を 覚える（技の タイプが モンスターの タイプと 同じ／ノーマル技／レベルで覚える技 のとき）
enum class ItemEffect
{
	NONE,
	HEAL_HP,       // HP回復
	REVIVE,        // ひんし回復
	CURE_STATUS,   // 状態異常の回復
	RESTORE_PP,    // PP回復
	CATCH,         // 捕獲（ボール）
	ATK_UP,        // 攻撃ランク上昇（戦闘中）
	DEF_UP,        // 防御ランク上昇（戦闘中）
	EVOLVE,        // 進化
	HOLD_ATK,      // 持ち物：攻撃アップ
	HOLD_DEF,      // 持ち物：防御アップ
	HOLD_SPATK,    // 持ち物：特攻アップ
	HOLD_SPDEF,    // 持ち物：特防アップ
	HOLD_SPD,      // 持ち物：素早さアップ
	HOLD_HEAL,     // 持ち物：ターンの終わりに回復
	HOLD_CURE,     // 持ち物：状態異常を1回治す
	HOLD_EXP,      // 持ち物：経験値アップ
	TEACH_MOVE,    // まきもの：技を覚える
};

// ---------- マスターデータ（変わらない定義） ----------

struct ItemMasterData
{
	int id;                  // アイテムID（1から始めること。0は「なし」として使う）
	std::string name;        // 名前
	ItemCategory category;   // 分類
	ItemEffect effect;       // 効果
	int effectValue;         // 効果の数値
	StatusAilment cureTarget;// CURE_STATUS で治す状態異常（NONEなら全部）
	int price;               // 買値（売値は半額などにする想定）
	bool usableInBattle;     // 戦闘中に使えるか
	bool usableInField;      // フィールドで使えるか
	bool consumable;         // 使うと減るか
	std::string iconPath;    // アイコン画像のパス
	std::string description; // 説明
};

// アイテムのマスターデータを管理するクラス（MonsterData と同じ作り）
class ItemData
{

public:

	ItemData();
	~ItemData();

public:

	void Init(void);	// 初期化
	void Load(void);	// 読み込み（Data/CSVData/Item.csv）
	void LoadEnd(void);	// 読み込み後の処理
	void Update(void);	// 更新
	void Draw(void);	// 描画
	void Release(void);	// 解放

public:

	// アイテムのマスターデータをCSVから読み込む関数（失敗したらfalse）
	bool LoadItems(const std::string& path);

	// アイテムのマスターデータを取得する関数（なければnullptr）
	const ItemMasterData* GetItem(int id) const;

private:

	std::unordered_map<int, ItemMasterData> items_;
};
