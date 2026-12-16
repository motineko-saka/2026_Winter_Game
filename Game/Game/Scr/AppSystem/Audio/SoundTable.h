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
	// ---- 場所・相手ごとの 曲（Tools/make_bgm.py。はじめて 鳴らす ときに 読み込む） ----
	BGM_CITY,			// 大きな 街
	BGM_CAVE,			// 洞窟・チャンピオンロード
	BGM_RUINS,			// ピラミッド
	BGM_MANSION,		// まよいやしき
	BGM_SNOW,			// 雪原・こおりの どうくつ
	BGM_SEA,			// すいどう
	BGM_HIDEOUT,		// ムサホー団の アジト
	BGM_GRAND_PALACE,	// 大宮殿
	BGM_BATTLE_MASTER,	// 宮殿の 主・幹部・ライバルとの 戦闘
	BGM_BATTLE_CHAMPION,	// 四柱・統率者との 戦闘
	BGM_BATTLE_LEGEND,	// 伝説の モンスターとの 戦闘
	// ---- ストーリーの 曲（台本の「@bgm 名前」。場面の わりあては Tools/make_story_bgm.py） ----
	BGM_EV_MUSAHO,	// ムサホー団の したっぱ
	BGM_EV_GASATSU,	// 幹部 ガサツ
	BGM_EV_ZUBORA,	// 幹部 ズボラ
	BGM_EV_VANDAL,	// 総帥 ヴァンダル
	BGM_EV_SEBAS,	// ライバル セバス
	BGM_EV_CRISIS,	// たいへん！（ひめい・地ひびき）
	BGM_EV_MYSTERY,	// ふしぎな けはい・伝説の まえぶれ
	BGM_EV_TENDER,	// やさしい きもち
	BGM_EV_DREAM,	// ゆめ
	BGM_EV_COMICAL,	// ほのぼの・どたばた
	BGM_EV_HAKASE,	// はかせ・旅立ち
	BGM_EV_RASETSU,	// おにがみ ラセツ
	BGM_EV_TRIUMPH,	// やった！（ロザリオなど）
	BGM_EV_STREAM,	// 主人公の 配信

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
	// ---- 能力の 変化・状態異常・タイトル（Tools/make_se.py。技ごとの 音は AudioManager::PlayMoveSe） ----
	SE_STAT_UP,			// 能力が あがった
	SE_STAT_UP2,		// ぐーんと あがった
	SE_STAT_DOWN,		// 能力が さがった
	SE_STAT_DOWN2,		// ぐーんと さがった
	SE_ST_POISON,		// どく
	SE_ST_SLEEP,		// ねむり
	SE_ST_BURN,			// やけど
	SE_ST_DREAM,		// ゆめ
	SE_ST_COLD,			// かぜ
	SE_ST_PARALYSIS,	// まひ
	SE_ST_CURE,			// 状態異常が なおった
	SE_TITLE_GLINT,		// タイトル：光の点
	SE_TITLE_FLASH,		// タイトル：ぱっと 光って モンスター登場
	SE_TITLE_LOGO,		// タイトル：ロゴ
	SE_TITLE_SLIDE,		// タイトル：モンスターの 入れかわり
	SE_TITLE_START,		// タイトル：PUSH SPACE を おした
};

// 読み込むシーン（テーブルの単位）
enum class LoadScene
{
	SYSTEM,		// システム（起動中ずっと読み込んでおく：メニューなどどこでも鳴る音）
	TITLE,		// タイトル
	GAME,		// ゲーム（フィールド）
	BATTLE,		// バトル
	GAME_CLEAR,	// ゲームクリア
	EXTRA,		// 場所・相手ごとの 曲（まとめて 読み込まず、はじめて 鳴らす ときに 読み込む）
};

// すべての LoadScene（データチェックなどで全テーブルを回すとき用）
constexpr LoadScene ALL_LOAD_SCENES[] =
{
	LoadScene::SYSTEM,
	LoadScene::TITLE,
	LoadScene::GAME,
	LoadScene::BATTLE,
	LoadScene::GAME_CLEAR,
	LoadScene::EXTRA,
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
namespace SoundTable_Extra		{ extern const SoundTableMap Table; }

namespace SoundTable
{
	// シーンのテーブルを取得（無ければ nullptr）
	const SoundTableMap* GetTable(LoadScene scene);

	// ID のサウンド属性を、すべてのテーブルから探す（無ければ nullptr）
	const SoundData* Find(SoundID id);

	// BGM を 名前（ファイル名から .ogg を とった もの。ev_sebas など）で さがす（無ければ SoundID::NONE）。台本の @bgm で 使う
	SoundID FindBgm(const std::string& name);

	// ステージID に合うフィールドBGM（専用の曲がなければ BGM_FIELD）
	//   townId … 建物の 中なら その 町の ステージID（MapScene::PlaceOf。わからなければ -1）。家に 入っても 町の 曲が つづく
	SoundID GetFieldBgm(int stageId, int townId = -1);
}
