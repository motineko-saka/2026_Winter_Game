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

	SoundID GetFieldBgm(int stageId)
	{
		// ステージ専用の曲（増やすときはここに足す）
		static const std::unordered_map<int, SoundID> FIELD_BGM =
		{
			{ 3, SoundID::BGM_FIELD_3 },
			{ 4, SoundID::BGM_FIELD_4 },
		};
		auto it = FIELD_BGM.find(stageId);
		return (it != FIELD_BGM.end()) ? it->second : SoundID::BGM_FIELD;
	}
}
