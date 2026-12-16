#pragma once
#include <string>
#include <unordered_map>
#include <vector>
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
	// ---- 追加（もちもの・まよけ） ----
	REPEL,             // 効果値の 歩数だけ、先頭の 子より よわい 野生が 出なくなる
	HOLD_TYPE,         // 持ち物：param の タイプの 技が 効果値% つよくなる
	HOLD_CHOICE_ATK,   // 持ち物：こうげきが 効果値% あがるが、おなじ 技しか 出せない
	HOLD_CHOICE_SPATK, // 持ち物：とくこうが 〃
	HOLD_CHOICE_SPD,   // 持ち物：すばやさが 〃
	HOLD_LIFE_ORB,     // 持ち物：技が 効果値% つよくなるが、当てるたびに 最大HPの 1/10 へる
	HOLD_SASH,         // 持ち物：HPが まんたんなら 1かいだけ たおれない（なくなる）
	HOLD_FLINCH,       // 持ち物：こうげき技で 効果値% の かくりつで ひるませる
	HOLD_QUICK,        // 持ち物：効果値% の かくりつで さきに うごける
	HOLD_CRIT,         // 持ち物：きゅうしょに あたりやすい
	HOLD_SPIKY,        // 持ち物：ぶつりわざを うけると あいてに 最大HPの 1/6 の ダメージ
	HOLD_DODGE,        // 持ち物：あいての 命中が 効果値% さがる
	HOLD_AIM,          // 持ち物：自分の 命中が 効果値% あがる
	HOLD_LONG_WEATHER, // 持ち物：天気の 技が 効果値 ターン つづく
	HOLD_LONG_WALL,    // 持ち物：壁の 技が 効果値 ターン つづく
	HOLD_FRIEND,       // 持ち物：なつき度が 効果値% あがりやすい
	HOLD_MONEY,        // 持ち物：たたかいに 出ると 賞金が 効果値% ふえる
	HOLD_NO_CHARGE,    // 持ち物：ため技を 1かいだけ すぐ 出せる（なくなる）
	HOLD_HAZARD_GUARD, // 持ち物：設置技を ふんでも へいき
	// きのみ（もたせて おくと じぶんで つかう。つかうと なくなる）
	HOLD_BERRY_HP,     // HPが はんぶん いかで 最大HPの 効果値% かいふく
	HOLD_BERRY_STAT,   // HPが 1/4 いかで param の 能力（ATK/DEF/SPATK/SPDEF/SPD）が 効果値 だん あがる
	HOLD_BERRY_RESIST, // param の タイプの こうかばつぐんの 技の ダメージを 1かいだけ はんぶん
	HOLD_BERRY_PP,     // わざの PPが 0に なったら 効果値 かいふく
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
	std::string param;       // 対象（13列目・省略可）。HOLD_TYPE・HOLD_BERRY_RESIST＝タイプ、HOLD_BERRY_STAT＝能力、CATCH＝つかまえやすくなる 条件（BattleScene::BallRate）
	ElementType paramType = ElementType::NONE;	// param が タイプの 名前の とき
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

	// 読み込めたアイテムのIDを小さい順に返す（デバッグの「モンスター へんしゅう」用）
	std::vector<int> GetItemIds(void) const;

private:

	std::unordered_map<int, ItemMasterData> items_;
};
