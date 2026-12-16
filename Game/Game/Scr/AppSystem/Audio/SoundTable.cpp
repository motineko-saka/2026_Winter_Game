#include "SoundTable.h"

// サウンドID から サウンド属性を取得
// { ID, { パス, 音量(%), ループ } }
// ※ ファイルが無い音は、鳴らそうとしても無音で進む（素材がそろっていなくても落ちない）

// システム用（起動中ずっと読み込んでおく）
namespace SoundTable_System
{
	const SoundTableMap Table =
	{
		{ SoundID::SE_CURSOR,	{ "Data/Sound/SE/cursor.wav",	60 } },
		{ SoundID::SE_DECIDE,	{ "Data/Sound/SE/decide.wav",	70 } },
		{ SoundID::SE_CANCEL,	{ "Data/Sound/SE/cancel.wav",	70 } },
		{ SoundID::SE_LEVELUP,	{ "Data/Sound/SE/levelup.wav",	90 } },	// バトル・ポーズ（ふしぎなアメ）
		{ SoundID::SE_ITEM,		{ "Data/Sound/SE/item.wav",		90 } },	// フィールド・会話
		{ SoundID::SE_HEAL,		{ "Data/Sound/SE/heal.wav",		90 } },	// 会話（回復）
	};
}

// タイトル画面用
namespace SoundTable_Title
{
	const SoundTableMap Table =
	{
		{ SoundID::BGM_TITLE,	{ "Data/Sound/BGM/title.ogg",	100, true } },
		{ SoundID::SE_TITLE_GLINT,	{ "Data/Sound/SE/title_glint.wav",	70 } },
		{ SoundID::SE_TITLE_FLASH,	{ "Data/Sound/SE/title_flash.wav",	85 } },
		{ SoundID::SE_TITLE_LOGO,	{ "Data/Sound/SE/title_logo.wav",	80 } },
		{ SoundID::SE_TITLE_SLIDE,	{ "Data/Sound/SE/title_slide.wav",	45 } },
		{ SoundID::SE_TITLE_START,	{ "Data/Sound/SE/title_start.wav",	100 } },
	};
}

// ゲーム画面（フィールド）用
namespace SoundTable_Game
{
	const SoundTableMap Table =
	{
		{ SoundID::BGM_FIELD,	{ "Data/Sound/BGM/field.ogg",	100, true } },
		{ SoundID::BGM_FIELD_3,	{ "Data/Sound/BGM/field_3.ogg",	100, true } },
		{ SoundID::BGM_FIELD_4,	{ "Data/Sound/BGM/field_4.ogg",	100, true } },
		{ SoundID::SE_BUY,		{ "Data/Sound/SE/buy.wav",		90 } },
		{ SoundID::SE_ALERT,	{ "Data/Sound/SE/alert.wav",	90 } },
	};
}

// バトル用
namespace SoundTable_Battle
{
	const SoundTableMap Table =
	{
		{ SoundID::BGM_BATTLE_WILD,		{ "Data/Sound/BGM/battle_wild.ogg",		100, true } },
		{ SoundID::BGM_BATTLE_TRAINER,	{ "Data/Sound/BGM/battle_trainer.ogg",	100, true } },
		{ SoundID::BGM_VICTORY,			{ "Data/Sound/BGM/victory.ogg",			100, true } },
		{ SoundID::SE_HIT,				{ "Data/Sound/SE/hit.wav",				100 } },
		{ SoundID::SE_HIT_SUPER,		{ "Data/Sound/SE/hit_super.wav",		100 } },
		{ SoundID::SE_HIT_WEAK,			{ "Data/Sound/SE/hit_weak.wav",			100 } },
		{ SoundID::SE_FAINT,			{ "Data/Sound/SE/faint.wav",			90 } },
		{ SoundID::SE_CATCH,			{ "Data/Sound/SE/catch.wav",			90 } },
		{ SoundID::SE_STAT_UP,			{ "Data/Sound/SE/stat_up.wav",		90 } },
		{ SoundID::SE_STAT_UP2,			{ "Data/Sound/SE/stat_up2.wav",		90 } },
		{ SoundID::SE_STAT_DOWN,		{ "Data/Sound/SE/stat_down.wav",		90 } },
		{ SoundID::SE_STAT_DOWN2,		{ "Data/Sound/SE/stat_down2.wav",		90 } },
		{ SoundID::SE_ST_POISON,		{ "Data/Sound/SE/st_poison.wav",		90 } },
		{ SoundID::SE_ST_SLEEP,			{ "Data/Sound/SE/st_sleep.wav",		90 } },
		{ SoundID::SE_ST_BURN,			{ "Data/Sound/SE/st_burn.wav",		90 } },
		{ SoundID::SE_ST_DREAM,			{ "Data/Sound/SE/st_dream.wav",		90 } },
		{ SoundID::SE_ST_COLD,			{ "Data/Sound/SE/st_cold.wav",		90 } },
		{ SoundID::SE_ST_PARALYSIS,		{ "Data/Sound/SE/st_paralysis.wav",		90 } },
		{ SoundID::SE_ST_CURE,			{ "Data/Sound/SE/st_cure.wav",		90 } },
	};
}

// ゲームクリア用
namespace SoundTable_GameClear
{
	const SoundTableMap Table =
	{
		{ SoundID::BGM_CLEAR,	{ "Data/Sound/BGM/clear.ogg",	100, true } },
	};
}

// 場所・相手ごとの 曲（はじめて 鳴らす ときに 読み込む）。曲は Tools/make_bgm.py で 作る
namespace SoundTable_Extra
{
	const SoundTableMap Table =
	{
		{ SoundID::BGM_CITY, { "Data/Sound/BGM/city.ogg", 100, true } },
		{ SoundID::BGM_CAVE, { "Data/Sound/BGM/cave.ogg", 100, true } },
		{ SoundID::BGM_RUINS, { "Data/Sound/BGM/ruins.ogg", 100, true } },
		{ SoundID::BGM_MANSION, { "Data/Sound/BGM/mansion.ogg", 100, true } },
		{ SoundID::BGM_SNOW, { "Data/Sound/BGM/snow.ogg", 100, true } },
		{ SoundID::BGM_SEA, { "Data/Sound/BGM/sea.ogg", 100, true } },
		{ SoundID::BGM_HIDEOUT, { "Data/Sound/BGM/hideout.ogg", 100, true } },
		{ SoundID::BGM_GRAND_PALACE, { "Data/Sound/BGM/grand_palace.ogg", 100, true } },
		{ SoundID::BGM_BATTLE_MASTER, { "Data/Sound/BGM/battle_master.ogg", 100, true } },
		{ SoundID::BGM_BATTLE_CHAMPION, { "Data/Sound/BGM/battle_champion.ogg", 100, true } },
		{ SoundID::BGM_BATTLE_LEGEND, { "Data/Sound/BGM/battle_legend.ogg", 100, true } },
		// ストーリーの 曲（台本の @bgm）
		{ SoundID::BGM_EV_MUSAHO, { "Data/Sound/BGM/ev_musaho.ogg", 100, true } },
		{ SoundID::BGM_EV_GASATSU, { "Data/Sound/BGM/ev_gasatsu.ogg", 100, true } },
		{ SoundID::BGM_EV_ZUBORA, { "Data/Sound/BGM/ev_zubora.ogg", 100, true } },
		{ SoundID::BGM_EV_VANDAL, { "Data/Sound/BGM/ev_vandal.ogg", 100, true } },
		{ SoundID::BGM_EV_SEBAS, { "Data/Sound/BGM/ev_sebas.ogg", 100, true } },
		{ SoundID::BGM_EV_CRISIS, { "Data/Sound/BGM/ev_crisis.ogg", 100, true } },
		{ SoundID::BGM_EV_MYSTERY, { "Data/Sound/BGM/ev_mystery.ogg", 100, true } },
		{ SoundID::BGM_EV_TENDER, { "Data/Sound/BGM/ev_tender.ogg", 100, true } },
		{ SoundID::BGM_EV_DREAM, { "Data/Sound/BGM/ev_dream.ogg", 100, true } },
		{ SoundID::BGM_EV_COMICAL, { "Data/Sound/BGM/ev_comical.ogg", 100, true } },
		{ SoundID::BGM_EV_HAKASE, { "Data/Sound/BGM/ev_hakase.ogg", 100, true } },
		{ SoundID::BGM_EV_RASETSU, { "Data/Sound/BGM/ev_rasetsu.ogg", 100, true } },
		{ SoundID::BGM_EV_TRIUMPH, { "Data/Sound/BGM/ev_triumph.ogg", 100, true } },
		{ SoundID::BGM_EV_STREAM, { "Data/Sound/BGM/ev_stream.ogg", 100, true } },
	};
}

namespace SoundTable
{
	const SoundTableMap* GetTable(LoadScene scene)
	{
		switch (scene)
		{
		case LoadScene::SYSTEM:		return &SoundTable_System::Table;
		case LoadScene::TITLE:		return &SoundTable_Title::Table;
		case LoadScene::GAME:		return &SoundTable_Game::Table;
		case LoadScene::BATTLE:		return &SoundTable_Battle::Table;
		case LoadScene::GAME_CLEAR:	return &SoundTable_GameClear::Table;
		case LoadScene::EXTRA:		return &SoundTable_Extra::Table;
		}
		return nullptr;
	}

	const SoundData* Find(SoundID id)
	{
		for (LoadScene scene : ALL_LOAD_SCENES)
		{
			const SoundTableMap* table = GetTable(scene);
			if (table == nullptr)
			{
				continue;
			}
			auto it = table->find(id);
			if (it != table->end())
			{
				return &it->second;
			}
		}
		return nullptr;
	}

	SoundID FindBgm(const std::string& name)
	{
		const std::string path = "Data/Sound/BGM/" + name + ".ogg";
		for (LoadScene scene : ALL_LOAD_SCENES)
		{
			const SoundTableMap* table = GetTable(scene);
			if (table == nullptr)
			{
				continue;
			}
			for (const auto& pair : *table)
			{
				if (pair.second.path == path)
				{
					return pair.first;
				}
			}
		}
		return SoundID::NONE;
	}

	SoundID GetFieldBgm(int stageId, int townId)
	{
		// ステージ専用の曲（増やすときはここに足す。下の「町」「宮殿」より 先に 見る）
		static const std::unordered_map<int, SoundID> FIELD_BGM =
		{
			{ 3, SoundID::BGM_FIELD_3 },
			{ 4, SoundID::BGM_FIELD_4 },
			{ 16, SoundID::BGM_CITY }, { 18, SoundID::BGM_CITY }, { 22, SoundID::BGM_CITY }, { 23, SoundID::BGM_CITY },
			{ 5, SoundID::BGM_GRAND_PALACE }, { 86, SoundID::BGM_GRAND_PALACE }, { 87, SoundID::BGM_GRAND_PALACE }, { 88, SoundID::BGM_GRAND_PALACE }, { 89, SoundID::BGM_GRAND_PALACE }, { 90, SoundID::BGM_GRAND_PALACE },	// 大広間と 四柱・統率者の 間
			{ 91, SoundID::BGM_FIELD_4 },	// 黒宝の聖堂（宮殿と おなじ おごそかな 曲）
			{ 92, SoundID::BGM_CITY },	// セトカシティの ラーメン屋
			{ 28, SoundID::BGM_CAVE }, { 29, SoundID::BGM_CAVE }, { 79, SoundID::BGM_CAVE }, { 80, SoundID::BGM_CAVE },
			{ 46, SoundID::BGM_RUINS }, { 47, SoundID::BGM_RUINS }, { 48, SoundID::BGM_RUINS },
			{ 59, SoundID::BGM_MANSION }, { 69, SoundID::BGM_MANSION },
			{ 49, SoundID::BGM_SNOW }, { 57, SoundID::BGM_SNOW }, { 58, SoundID::BGM_SNOW },
			{ 44, SoundID::BGM_SEA }, { 45, SoundID::BGM_SEA },
			{ 81, SoundID::BGM_HIDEOUT }, { 82, SoundID::BGM_HIDEOUT }, { 83, SoundID::BGM_HIDEOUT }, { 84, SoundID::BGM_HIDEOUT }, { 85, SoundID::BGM_HIDEOUT },
		};
		auto it = FIELD_BGM.find(stageId);
		if (it != FIELD_BGM.end())
		{
			return it->second;
		}

		// 町の 中（町・建物の 中）は 町の 曲、宮殿は 宮殿の 曲、それ以外（道路・森・洞窟など）は フィールドの 曲
		//   ステージIDは Data/Map/Mapcsv/StageList.csv を 見る
		const bool town =
			(stageId == 0)							// シモウミタウン
			|| (stageId >= 6 && stageId <= 15)		// シモウミ・カミシロの 建物の 中
			|| (stageId >= 16 && stageId <= 24)		// リュウシ地方の 町
			|| (stageId >= 60 && stageId <= 78)		// 町の 聖堂・ショップ
			|| (stageId >= 100 && stageId <= 299);	// 町の 家・ビルの 中（Tools/make_world_detail.py）
		if (town)
		{
			// 大きな 街の 建物の 中は、街の 曲の まま
			if (townId >= 0 && FIELD_BGM.count(townId) > 0 && FIELD_BGM.at(townId) == SoundID::BGM_CITY)
			{
				return SoundID::BGM_CITY;
			}
			return SoundID::BGM_FIELD_3;
		}
		const bool palace =
			(stageId == 5)							// 大宮殿
			|| (stageId >= 50 && stageId <= 56);	// 各地の 宮殿
		if (palace)
		{
			return SoundID::BGM_FIELD_4;
		}
		return SoundID::BGM_FIELD;
	}
}
