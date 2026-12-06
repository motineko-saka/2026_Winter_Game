#pragma once
#include <string>
#include <unordered_map>

// サウンドID
// ※ 音を増やすときは、ここに ID を足して SoundTable.cpp のどれかのテーブルにパスを書く
enum class SoundID
{
	NONE = -1,			// 何も鳴らしていない

	// ---------- BGM ----------
	BGM_TITLE,			// タイトル
	BGM_FIELD,			// フィールド（ステージ専用の曲がないとき）
	BGM_FIELD_3,		// フィールド（ステージ3）
	BGM_FIELD_4,		// フィールド（ステージ4）
	BGM_BATTLE_WILD,	// 野生との戦闘
	BGM_BATTLE_TRAINER,	// トレーナーとの戦闘
	BGM_VICTORY,		// 戦闘勝利
	BGM_CLEAR,			// ゲームクリア

	// ---------- 効果音 ----------
	SE_CURSOR,			// カーソル移動
	SE_DECIDE,			// 決定
	SE_CANCEL,			// キャンセル
	SE_HIT,				// 攻撃が当たった
	SE_HIT_SUPER,		// 効果ばつぐん
	SE_HIT_WEAK,		// 効果いまひとつ
	SE_FAINT,			// たおれた
	SE_LEVELUP,			// レベルアップ
	SE_CATCH,			// つかまえた
	SE_HEAL,			// 回復
	SE_ITEM,			// アイテム入手
	SE_BUY,				// 買い物
	SE_ALERT,			// トレーナーに見つかった
};

// 読み込むシーン（テーブルの単位）
enum class LoadScene
{
	SYSTEM,		// システム（起動中ずっと読み込んでおく：メニューなどどこでも鳴る音）
	TITLE,		// タイトル
	GAME,		// ゲーム（フィールド）
	BATTLE,		// バトル
	GAME_CLEAR,	// ゲームクリア
};

// すべての LoadScene（データチェックなどで全テーブルを回すとき用）
constexpr LoadScene ALL_LOAD_SCENES[] =
{
	LoadScene::SYSTEM,
	LoadScene::TITLE,
	LoadScene::GAME,
	LoadScene::BATTLE,
	LoadScene::GAME_CLEAR,
};

// サウンド属性
struct SoundData
{
	std::string path;	// サウンドのパス
	int volume = 100;	// この音だけの音量（%）。素材ごとの大きさのばらつきを合わせる
	bool loop = false;	// BGM をループするか（SE は無視）
};

// サウンドID から サウンド属性を引くテーブル
using SoundTableMap = std::unordered_map<SoundID, SoundData>;

// サウンドテーブル（名称被りや拡張性の為に namespace で分ける）
// 中身は SoundTable.cpp
namespace SoundTable_System		{ extern const SoundTableMap Table; }
namespace SoundTable_Title		{ extern const SoundTableMap Table; }
namespace SoundTable_Game		{ extern const SoundTableMap Table; }
namespace SoundTable_Battle		{ extern const SoundTableMap Table; }
namespace SoundTable_GameClear	{ extern const SoundTableMap Table; }

namespace SoundTable
{
	// シーンのテーブルを取得（無ければ nullptr）
	const SoundTableMap* GetTable(LoadScene scene);

	// ID のサウンド属性を、すべてのテーブルから探す（無ければ nullptr）
	const SoundData* Find(SoundID id);

	// ステージID に合うフィールドBGM（専用の曲がなければ BGM_FIELD）
	SoundID GetFieldBgm(int stageId);
}
