#include "BattleScene.h"
#include "../../../AppSystem/Audio/AudioManager.h"
#include "../../../AppSystem/Config/GameConfig.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <DxLib.h>
#include "../../Object/Stage/StageManager.h"
#include "../SceneManager.h"
#include "../PauseScene/PauseScene.h"
#include "../NameInputScene/NameInputScene.h"
#include "../../Object/Player/PlayerProfile.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../../AppSystem/Application/Application.h"
#include "../../Object/Monster/MonsterParty.h"	
#include "../../Object/Monster/MonsterGrowth.h"
#include "../../Object/Monster/Monsterbox.h"
#include "../../Object/Monster/MonsterDex.h"
#include "../../Object/Item/ItemData.h"
#include "../../Object/Item/Inventory.h"
#include "../../Object/Item/ItemUse.h"
#include "../../Object/NPC/TrainerData.h"
#include "../../UI/UiSkin.h"
#include "../../Net/BattleNetLink.h"

namespace
{
	// ---------- 入力の共通化（キー割り当てをここで一元管理） ----------
	// 押されたら効果音も鳴らす（SoundTable の SE_DECIDE / SE_CANCEL / SE_CURSOR）
	bool WithSe(bool pressed, SoundID se)
	{
		if (pressed)
		{
			AudioManager::GetInstance()->PlaySE(se);
		}
		return pressed;
	}

	bool IsConfirm(InputManager* in)	// 決定：Enter / Space
	{
		return WithSe(in->IsTrgDown(KEY_INPUT_RETURN) || in->IsTrgDown(KEY_INPUT_SPACE), SoundID::SE_DECIDE);
	}

	bool IsCancel(InputManager* in)		// 戻る・キャンセル：BackSpace / Esc
	{
		return WithSe(in->IsTrgDown(KEY_INPUT_BACK) || in->IsTrgDown(KEY_INPUT_ESCAPE), SoundID::SE_CANCEL);
	}

	bool IsUp(InputManager* in)			// 上：↑ / W
	{
		return WithSe(in->IsTrgDown(KEY_INPUT_UP) || in->IsTrgDown(KEY_INPUT_W), SoundID::SE_CURSOR);
	}

	bool IsDown(InputManager* in)		// 下：↓ / S
	{
		return WithSe(in->IsTrgDown(KEY_INPUT_DOWN) || in->IsTrgDown(KEY_INPUT_S), SoundID::SE_CURSOR);
	}

	// 押しっぱなしで くりかえす 上下（リストの カーソル移動用）
	bool IsUpRep(InputManager* in)
	{
		return WithSe(in->IsTrgRepeat(KEY_INPUT_UP), SoundID::SE_CURSOR);
	}

	bool IsDownRep(InputManager* in)
	{
		return WithSe(in->IsTrgRepeat(KEY_INPUT_DOWN), SoundID::SE_CURSOR);
	}

	bool IsLeft(InputManager* in)		// 左：← / A
	{
		return WithSe(in->IsTrgDown(KEY_INPUT_LEFT) || in->IsTrgDown(KEY_INPUT_A), SoundID::SE_CURSOR);
	}

	bool IsRight(InputManager* in)		// 右：→ / D
	{
		return WithSe(in->IsTrgDown(KEY_INPUT_RIGHT) || in->IsTrgDown(KEY_INPUT_D), SoundID::SE_CURSOR);
	}

	// スプライトシートを1コマずつに分割して読み込む（keyごとにキャッシュ）。画像なし・読み込み失敗ならnullptr
	const std::vector<int>* LoadSheetCached(std::unordered_map<int, std::vector<int>>& cache, int key,
		const std::string& path, int columns, int frameCount, int frameW, int frameH)
	{
		if (key <= 0 || path.empty() || frameW <= 0 || frameH <= 0)
		{
			return nullptr;
		}

		auto it = cache.find(key);
		if (it != cache.end())
		{
			return it->second.empty() ? nullptr : &it->second;
		}

		const int cols = std::max(1, columns);
		const int count = std::max(1, frameCount);
		const int rows = (count + cols - 1) / cols;
		std::vector<int> handles(count, -1);
		if (LoadDivGraph(path.c_str(), count, cols, rows, frameW, frameH, handles.data()) == -1)
		{
			handles.clear();	// 読み込み失敗：エフェクトなしで進める
		}

		std::vector<int>& slot = cache[key];
		slot = std::move(handles);
		return slot.empty() ? nullptr : &slot;
	}

	const int RANK_MAX = 6;

	// バトルのコマンド（並び順）
	enum Command
	{
		CMD_FIGHT,		// たたかう
		CMD_MONSTER,	// モンスター（いれかえ）
		CMD_ITEM,		// アイテム
		CMD_CATCH,		// ほかく（ボールを投げる）
		CMD_RUN,		// にげる
		COMMAND_COUNT,
	};

	// ---------- 状態異常の調整値（ここを変えればバランスを変えられる） ----------
	const int HIT_SE_WAIT_FRAMES = 18;			// 技の エフェクトを みない とき、技の 音から あたった 音までの 間
	const int PARALYSIS_STOP_PERCENT = 25;		// まひ：しびれて動けない確率(%)
	const float PARALYSIS_SPEED_MUL = 0.5f;		// まひ：素早さの倍率
	const int COLD_SNEEZE_PERCENT = 20;			// かぜ：くしゃみで動けない確率(%)
	const float COLD_DEFENSE_MUL = 0.75f;		// かぜ：防御の倍率
	const int DREAM_SELF_HIT_PERCENT = 33;		// ゆめ：ゆめうつつで自分を攻撃する確率(%)
	const int DREAM_SELF_HIT_POWER = 40;		// ゆめ：自分を攻撃するときの威力
	const int DREAM_MIN_TURNS = 2;				// ゆめ：続くターン数（最小）
	const int DREAM_MAX_TURNS = 4;				// ゆめ：続くターン数（最大）

	// ランク補正の倍率（+1で1.5倍、-1で約0.67倍…）
	float RankMul(int rank)
	{
		return (rank >= 0) ? (2.0f + rank) / 2.0f : 2.0f / (2.0f - rank);
	}

	const char* AilmentText(StatusAilment a)
	{
		switch (a)
		{
		case StatusAilment::POISON:	return "どく";
		case StatusAilment::SLEEP:	return "ねむり";
		case StatusAilment::BURN:	return "やけど";
		case StatusAilment::DREAM:	return "ゆめ";
		case StatusAilment::COLD:	return "かぜ";
		case StatusAilment::PARALYSIS:	return "まひ";
		default:					return "";
		}
	}

	// 技・モンスターのタイプ名
	const char* ElementText(ElementType t)
	{
		switch (t)
		{
		case ElementType::FIRE:			return "炎";
		case ElementType::WATER:		return "水";
		case ElementType::WIND:			return "風";
		case ElementType::NORMAL:		return "ノーマル";
		case ElementType::JEWELRY:		return "宝石";
		case ElementType::MACHINE:		return "機械";
		case ElementType::SPIRIT:		return "霊";
		case ElementType::LIGHT:		return "光";
		case ElementType::DARK:			return "闇";
		case ElementType::DRAGON:		return "龍";
		case ElementType::SOUND:		return "音";
		case ElementType::ILLUSION:		return "幻";
		case ElementType::KARMA:		return "業";
		case ElementType::ICE:			return "氷";
		case ElementType::POISON:		return "毒";
		case ElementType::SOIL:			return "土";
		case ElementType::MARTIAL_COMBAT:	return "武闘";
		case ElementType::GOD:			return "神";
		default:						return "－";
		}
	}
}

namespace
{
	// バトル背景の決まり（マップID → 背景画像）
	const char* BATTLE_BG_CSV = "Data/CSVData/BattleBackground.csv";
	const int BATTLE_BG_DEFAULT_ID = -1;	// CSV で マップIDを -1 にした行 ＝ 書いていないマップの背景

	// BattleBackground.csv を読む（最初の1回だけ。あとは覚えておく）
	const std::map<int, std::string>& GetBattleBackgrounds(void)
	{
		static std::map<int, std::string> table;
		static bool loaded = false;
		if (loaded)
		{
			return table;
		}
		loaded = true;

		std::ifstream ifs(BATTLE_BG_CSV);
		std::string line;
		while (std::getline(ifs, line))
		{
			if (!line.empty() && line.back() == '\r')
			{
				line.pop_back();
			}
			if (line.empty() || line[0] == '#')
			{
				continue;	// 空行・コメント
			}
			const size_t comma = line.find(',');
			if (comma == std::string::npos)
			{
				continue;
			}
			std::string path = line.substr(comma + 1);
			const size_t comma2 = path.find(',');	// 3列目より うしろ（メモなど）は つかわない
			if (comma2 != std::string::npos)
			{
				path = path.substr(0, comma2);
			}
			try
			{
				table[std::stoi(line.substr(0, comma))] = path;
			}
			catch (const std::exception&)
			{
				// 数字になっていない行は 読み飛ばす
			}
		}
		return table;
	}
}

BattleScene::BattleScene(void)
	: rng_(std::random_device{}())
{
}

void BattleScene::LoadBackground(void)
{
	bgLoaded_ = true;
	bgHandle_ = -1;

	const std::map<int, std::string>& table = GetBattleBackgrounds();
	const int stageId = (StageManager::GetInstance() != nullptr) ? StageManager::GetInstance()->GetCurrentStageId() : BATTLE_BG_DEFAULT_ID;

	auto it = table.find(stageId);
	if (it == table.end())
	{
		it = table.find(BATTLE_BG_DEFAULT_ID);	// 書いていないマップは ふつうの背景
	}
	if (it != table.end())
	{
		bgHandle_ = LoadMonsterImage(it->second);	// 読めなかったら -1（いままでの 単色の背景になる）
	}
}

BattleScene::~BattleScene(void)
{
}

void BattleScene::Setup(const MonsterData* data, MonsterParty* party, int wildMonsterId, int wildLevel)
{
	data_ = data;
	party_ = party;
	wildId_ = wildMonsterId;
	wildLevel_ = wildLevel;
	trainer_ = nullptr;
	prize_ = 0;
}

void BattleScene::SetupTrainer(const MonsterData* data, MonsterParty* party, const TrainerMasterData* trainer)
{
	data_ = data;
	party_ = party;
	trainer_ = trainer;
	prize_ = 0;
}

void BattleScene::SetupOnline(const MonsterData* data, MonsterParty* myParty, const std::vector<MonsterInstance>& oppTeam,
	const std::string& oppName, BattleNetLink* link, int mySide, int seed)
{
	data_ = data;
	party_ = myParty;
	prize_ = 0;
	online_ = true;
	link_ = link;
	mySide_ = (mySide == 1) ? 1 : 0;
	netSeed_ = seed;
	netOppTeam_ = oppTeam;

	// あいては トレーナー あつかい（ボールは なげられない・つぎつぎ 出てくる）。なまえ だけ つかう
	netTrainer_ = std::make_shared<TrainerMasterData>();
	netTrainer_->id = 0;
	netTrainer_->name = oppName.empty() ? std::string("あいて") : oppName;
	netTrainer_->prize = 0;
	netTrainer_->smart = 0;
	trainer_ = netTrainer_.get();
}

SoundID BattleScene::GetBgm(void) const
{
	if (trainer_ != nullptr)
	{
		// Trainer.csv の 12列目（Tools/trainer_parties.py の MASTER_BGM・CHAMPION_BGM）
		if (trainer_->bgm == "CHAMPION")	{ return SoundID::BGM_BATTLE_CHAMPION; }
		if (trainer_->bgm == "MASTER")		{ return SoundID::BGM_BATTLE_MASTER; }
		return SoundID::BGM_BATTLE_TRAINER;
	}
	// いちど だけ 会える 伝説の モンスター
	const bool legend = (wildId_ >= 114 && wildId_ <= 122) || (wildId_ >= 147 && wildId_ <= 151);
	return legend ? SoundID::BGM_BATTLE_LEGEND : SoundID::BGM_BATTLE_WILD;
}

void BattleScene::SetItems(const ItemData* items, Inventory* inventory)
{
	items_ = items;
	inventory_ = inventory;
}

void BattleScene::SetPlayerSprite(const std::string& path, int frames, int columns, int frameW, int frameH)
{
	playerSpritePath_ = path;
	playerSpriteFrames_ = frames;
	playerSpriteColumns_ = columns;
	playerSpriteW_ = frameW;
	playerSpriteH_ = frameH;
}

void BattleScene::Init(void)
{
	// 野生とトレーナーで BGM を変える（SoundTable の BGM_BATTLE_WILD / BGM_BATTLE_TRAINER）
	// ※PushScene では Init だけが呼ばれる（Load / LoadEnd は呼ばれない）ので、ここで鳴らす
	AudioManager::GetInstance()->PlayBGM(GetBgm());

	sendOut_ = {};
	catch_ = {};
	hidden_ = { false, false };
	steps_.clear();
	learnQueue_.clear();
	learnMons_.clear();
	participated_.clear();
	evolveQueue_.clear();
	evolveState_ = EvolveState::NONE;
	evolveBegun_ = false;
	needSwitch_ = false;
	runAttempts_ = 0;
	field_ = {};
	turn_ = 0;
	enemyItems_ = (trainer_ != nullptr) ? trainer_->items : std::vector<int>();
	enemySwitchWait_ = 0;
	plannedEnemy_ = -1;
	shinyTimer_ = { { -1, -1 } };
	wildCried_ = false;
	moneyBonus_ = 0;
	bagList_.clear();
	bagPockets_.clear();
	bagPocketIndex_ = 0;
	usingItemId_ = 0;
	itemTarget_ = 0;
	result_ = Result::NONE;
	cursor_ = 0;

	// 通信対戦：2人で おなじ たねから らんすうを つくる
	if (online_)
	{
		for (int i = 0; i < 3; i++)
		{
			netRng_[i].seed(static_cast<unsigned int>(netSeed_) * 2654435761u + static_cast<unsigned int>(i) * 40503u + 1u);
		}
		actor_ = -1;
		netWait_ = NetWait::NONE;
		remoteCmds_.clear();
		remoteRepl_.clear();
		myHash_.clear();
		remoteHash_.clear();
		myReplIdx_ = -1;
		replDoneTurn_ = -1;
		hashSentTurn_ = -1;
		netDraw_ = false;
		netDisconnected_ = false;
	}

	// わるあがき：PPが尽きたときの固定技（威力50、与えたダメージの1/4の反動）
	struggle_ = MoveData{};
	struggle_.id = -1;
	struggle_.name = "わるあがき";
	struggle_.type = ElementType::NONE;
	struggle_.power = 50;
	struggle_.accuracy = 0;
	struggle_.effect = MoveEffect::RECOIL;
	struggle_.effectValue = 25;
	struggle_.effectChance = 100;

	// 準備ができていない／戦えるモンスターがいない場合は開始しない
	int first = -1;
	if (party_ != nullptr)
	{
		for (int i = 0; i < party_->GetCount(); i++)
		{
			if (party_->Get(i)->currentHp > 0)
			{
				first = i;
				break;
			}
		}
	}
	if (data_ == nullptr || first < 0
		|| !CreateEnemy()
		|| data_->GetMonster(party_->Get(first)->monsterId) == nullptr)
	{
		result_ = Result::ESCAPED;
		phase_ = Phase::END;
		msg_ = "バトルを始められなかった…";
		return;
	}

	activeIndex_ = first;
	SetCombatant(PLAYER, party_->Get(first));
	SetCombatant(ENEMY, &enemy_);
	ResetParticipants();

	// ボール演出の設定を外部ファイルから読む（無ければ仮のボールで進む）
	ballData_.Load(BALL_EFFECT_CSV);

	// ボールから出てくるまでは姿を隠す（野生の敵は最初から見えている）
	hidden_[PLAYER] = true;
	hidden_[ENEMY] = (trainer_ != nullptr);

	// トレーナー戦：モンスターを出す前に、トレーナーの立ち絵を出す
	trainerImg_ = -1;
	showTrainer_ = false;
	if (trainer_ != nullptr)
	{
		trainerImg_ = LoadTrainerPortrait(trainer_->imagePath);
		showTrainer_ = (trainerImg_ != -1);
	}

	// 開始メッセージ
	if (online_)
	{
		Say(trainer_->name + "との つうしんたいせん！");
		Push([this]()
			{
				Say(trainer_->name + "は " + enemy_.nickname + "を くりだした！");
				StartSendOut(ENEMY);
			});
	}
	else if (trainer_ != nullptr)
	{
		Say(trainer_->name + "が しょうぶを しかけてきた！");
		if (!trainer_->introMessage.empty())
		{
			PushSay(trainer_->name + "「" + PlayerProfile::Apply(trainer_->introMessage) + "」");
		}
		Push([this]()
			{
				showTrainer_ = false;	// ここで立ち絵は消える（ボールを投げる演出へ）
				Say(trainer_->name + "は " + enemy_.nickname + "を くりだした！");
				StartSendOut(ENEMY);
			});
	}
	else
	{
		Say(Name(ENEMY) + "が あらわれた！");
	}
	Push([this]()
		{
			Say("ゆけっ！ " + side_[PLAYER].mon->nickname + "！");
			StartSendOut(PLAYER);
			// マップの 天気（さばく なら すなあらし など）→ 出てきたときの とくせい
			Push([this]()
				{
					if (weather_ != Weather::NONE)
					{
						Say(WeatherNowText(weather_));
					}
				});
			// 出てきたときの とくせいは、通信対戦では 2人で おなじ じゅん（サーバーの がわ 0 → 1）
			if (online_ && mySide_ == 1)
			{
				Push([this]() { OnEnterField(ENEMY); });
				Push([this]() { OnEnterField(PLAYER); });
			}
			else
			{
				Push([this]() { OnEnterField(PLAYER); });
				Push([this]() { OnEnterField(ENEMY); });
			}
		});
	if (!online_)
	{
		LoadStageWeather();		// マップの 天気（通信対戦は 2人の いる 場所が ちがうので つかわない）
	}
	phase_ = Phase::MESSAGE;
}

void BattleScene::Load(void)
{
}

void BattleScene::LoadEnd(void)
{
}

void BattleScene::Update(void)
{
	weatherFrame_++;	// 天気の 演出
	// 戦闘に 入る 演出（草を かきわける／四角が 裏返る）の あいだは すすめない
	if (intro_ != BattleIntro::NONE)
	{
		introFrame_++;
		if (introFrame_ < BattleTransitionScene::RevealFrames(intro_))
		{
			return;
		}
		intro_ = BattleIntro::NONE;
	}

	// 野生が すがたを 見せた：鳴き声
	if (!wildCried_)
	{
		wildCried_ = true;
		if (trainer_ == nullptr && side_[ENEMY].mon != nullptr)
		{
			PlayAppear(ENEMY);
		}
	}
	for (int& t : shinyTimer_)
	{
		if (t >= 0 && ++t > SHINY_FRAMES)
		{
			t = -1;
		}
	}

	UpdateMoveAnim();
	UpdateFx();
	UpdateAura();
	UpdateSendOut();
	UpdateCatch();
	UpdateHpBars();
	PumpNet();		// 通信対戦：あいてからの コマンドなどを うけとる

	// ポーズ画面を積む
	//if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_ESCAPE))
	//{
	//	SceneManager::GetInstance()->PushScene(std::make_shared<PauseScene>());
	//	return;
	//}

	switch (phase_)
	{
	case Phase::MESSAGE:
		// 文字を1文字ずつ出す。出している途中で Enter を押すと、全部いっきに出す
		if (IsMessageTyping())
		{
			UpdateMessageTyping();
			if (IsConfirm(InputManager::GetInstance()))
			{
				msgShown_ = static_cast<float>(msg_.size());
			}
			break;
		}
		// 技・ボール・能力変化の演出中はEnterを受け付けない（演出が終わってから次へ進める）
		if (!moveAnim_.active && !fx_.active && !sendOut_.active && !catch_.active && IsConfirm(InputManager::GetInstance()))
		{
			RunNextStep();
		}
		break;
	case Phase::COMMAND:
		UpdateCommand();
		break;
	case Phase::MOVE_SELECT:
		UpdateMoveSelect();
		break;
	case Phase::PARTY_SELECT:
		UpdatePartySelect();
		break;
	case Phase::LEARN_SELECT:
		UpdateLearnSelect();
		break;
	case Phase::BAG:
		UpdateBag();
		break;
	case Phase::ITEM_TARGET:
		UpdateItemTarget();
		break;
	case Phase::EVOLVING:
		UpdateEvolve();
		break;
	case Phase::EVOLVE_SELECT:
		UpdateEvolveSelect();
		break;
	case Phase::NICKNAME_ASK:
		UpdateNicknameAsk();
		break;
	case Phase::NICKNAME_WAIT:
		UpdateNicknameWait();
		break;
	case Phase::SHIFT_ASK:
		UpdateShiftAsk();
		break;
	case Phase::NET_WAIT:
		UpdateNetWait();
		break;
	case Phase::NET_SURRENDER:
		UpdateNetSurrender();
		break;
	case Phase::END:
		if (IsMessageTyping())
		{
			UpdateMessageTyping();
			if (IsConfirm(InputManager::GetInstance()))
			{
				msgShown_ = static_cast<float>(msg_.size());
			}
			break;
		}
		if (IsConfirm(InputManager::GetInstance()))
		{
			if (online_ && link_ != nullptr)
			{
				link_->Finish();	// 通信対戦：サーバーから ぬける
			}
			// バトルが完全に終わったあとで進化する（進化がなければそのままゲーム画面に戻る）
			evolveBegun_ = true;
			if (!StartNextEvolve())
			{
				SceneManager::GetInstance()->PopScene();
			}
		}
		break;
	}
}

void BattleScene::Draw(void)
{
	// 現在の描画先サイズを取得（画面サイズ変更にも追従）
	GetDrawScreenSize(&screenW_, &screenH_);

	// 背景（画面全体）。マップに合わせた画像。なければ いままでの 単色
	if (!bgLoaded_)
	{
		LoadBackground();
	}
	if (bgHandle_ != -1)
	{
		DrawExtendGraph(0, 0, screenW_, screenH_, bgHandle_, FALSE);
	}
	else
	{
		DrawBox(0, 0, screenW_, screenH_, GetColor(190, 230, 190), TRUE);
	}

	// 進化中は専用の画面
	if (evolveState_ != EvolveState::NONE)
	{
		DrawEvolve();
		return;
	}

	// モンスター画像（敵＝右上、味方＝左下）
	// ボールから出てくるまでは描かない（出てくる最中は DrawSendOut が描く）
	for (int side : { ENEMY, PLAYER })
	{
		if (side == ENEMY && catch_.active)
		{
			continue;
		}
		if (!hidden_[side])
		{
			int cx = 0, bottom = 0, size = 0;
			GetMonsterLayout(side, cx, bottom, size);
			DrawMonsterImage(side, cx, bottom, size);
			DrawAura(side);		// 状態異常の あいだ ついている エフェクト
		}
	}
	DrawCatch();	// 捕まえる演出
	DrawSendOut();	// ボールの演出
	DrawMoveAnim();	// 技エフェクト（ステータス枠より下に描く）
	DrawFx();		// 能力変化・状態異常に なった ときの エフェクト
	DrawShiny();	// 色違いの きらめき
	DrawTrainerPortrait();	// トレーナーの立ち絵（戦闘の最初と、勝ったあと）
	DrawWeather();			// 天気（あめ・ゆき など）

	// 敵（左上）とプレイヤー（右下）の情報
	if (!hidden_[ENEMY])
	{
		DrawStatusBox(ENEMY, SX(30), SY(30));
	}
	if (!hidden_[PLAYER])
	{
		DrawStatusBox(PLAYER, SX(370), SY(250));
	}

	// 手持ちの 数（自分は いつも、トレーナー戦は 相手も）
	DrawPartyBalls(PLAYER, SX(610), SY(232));
	if (trainer_ != nullptr && (!hidden_[ENEMY] || showTrainer_))
	{
		DrawPartyBalls(ENEMY, SX(270), SY(90));
	}

	switch (phase_)
	{
	case Phase::MESSAGE:
	case Phase::END:
		DrawMessageBox(ShownMessage());
		break;
	case Phase::COMMAND:
		DrawMessageBox(side_[PLAYER].mon->nickname + " は どうする？");
		DrawCommandMenu();
		break;
	case Phase::MOVE_SELECT:
		DrawMoveMenu();
		break;
	case Phase::PARTY_SELECT:
		DrawMessageBox((needSwitch_ || shiftSelect_) ? "どのモンスターを出す？" : "だれと入れ替える？");
		DrawPartyMenu();
		break;
	case Phase::LEARN_SELECT:
		DrawLearnMenu();
		break;
	case Phase::BAG:
		DrawBagMenu();
		break;
	case Phase::ITEM_TARGET:
		DrawMessageBox("だれに つかう？");
		DrawPartyMenu();
		break;
	case Phase::EVOLVING:
	case Phase::EVOLVE_SELECT:
		break;	// DrawEvolveで描画済み
	case Phase::NICKNAME_ASK:
	case Phase::NICKNAME_WAIT:
		DrawMessageBox(ShownMessage());
		if (phase_ == Phase::NICKNAME_ASK)
		{
			DrawNicknameAsk();
		}
		break;
	case Phase::SHIFT_ASK:
		DrawMessageBox(ShownMessage());
		DrawShiftAsk();
		break;
	case Phase::NET_WAIT:
		DrawMessageBox((netWait_ == NetWait::REPLACE) ? "あいてが つぎの モンスターを えらんでいます…" : "あいての こうどうを まっています…");
		break;
	case Phase::NET_SURRENDER:
		DrawMessageBox("こうさん しますか？（まけに なります）");
		DrawNetSurrender();
		break;
	}

	// 戦闘に 入る 演出の 後半（いちばん 上に 描く）
	if (intro_ != BattleIntro::NONE)
	{
		BattleTransitionScene::DrawReveal(intro_, introFrame_);
	}
}

void BattleScene::Release(void)
{
	for (auto& pair : images_)
	{
		if (pair.second != -1)
		{
			DeleteGraph(pair.second);
		}
	}
	for (auto& pair : animFrames_)
	{
		for (int h : pair.second)
		{
			if (h != -1)
			{
				DeleteGraph(h);
			}
		}
	}
	animFrames_.clear();
	for (auto& pair : ballFrames_)
	{
		for (int h : pair.second)
		{
			if (h != -1)
			{
				DeleteGraph(h);
			}
		}
	}
	ballFrames_.clear();
	for (auto& pair : catchFrames_)
	{
		for (int h : pair.second)
		{
			if (h != -1)
			{
				DeleteGraph(h);
			}
		}
	}
	catchFrames_.clear();
	catch_ = {};
	for (int h : playerSprite_)
	{
		if (h != -1)
		{
			DeleteGraph(h);
		}
	}
	playerSprite_.clear();
	sendOut_ = {};
	moveAnim_ = {};
	hitSe_ = SoundID::NONE;
	images_.clear();
	bgHandle_ = -1;			// 画像は images_ といっしょに消えている
	bgLoaded_ = false;
	steps_.clear();
	learnQueue_.clear();
	learnMons_.clear();
	participated_.clear();
	evolveQueue_.clear();
	evolveState_ = EvolveState::NONE;
	evolveBegun_ = false;
	bagList_.clear();
	side_ = {};
}

// =============================================================
// 進行管理
// =============================================================

void BattleScene::Say(const std::string& text)
{
	msg_ = text;
	said_ = true;
	msgShown_ = 0.0f;	// 1文字目から出しなおす
}

void BattleScene::UpdateMessageTyping(void)
{
	if (!IsMessageTyping())
	{
		return;
	}
	// 1フレーム（1/60秒）に すすむ文字数。全角は2バイトなので、バイト数に なおして足す
	const float chars = static_cast<float>(GameConfig::GetInstance().GetTextCharsPerSec() / 60.0);
	msgShown_ = std::min(static_cast<float>(msg_.size()), msgShown_ + chars * 2.0f);
}

std::string BattleScene::ShownMessage(void) const
{
	// Shift-JIS の2バイト文字を途中で切らないように、文字の区切りまで数える
	const size_t limit = static_cast<size_t>(msgShown_);
	size_t i = 0;
	while (i < msg_.size())
	{
		const unsigned char ch = static_cast<unsigned char>(msg_[i]);
		const size_t len = ((ch >= 0x81 && ch <= 0x9F) || (ch >= 0xE0 && ch <= 0xFC)) ? 2 : 1;
		if (i + len > limit)
		{
			break;
		}
		i += len;
	}
	return msg_.substr(0, std::min(i, msg_.size()));
}

void BattleScene::Push(Step step)
{
	// 実行中のステップから呼ばれた順に、先頭へ並べて差し込む
	steps_.insert(steps_.begin() + insertIdx_, std::move(step));
	insertIdx_++;
}

void BattleScene::PushSay(const std::string& text)
{
	Push([this, text]() { Say(text); });
}

void BattleScene::PushFaint(int side)
{
	Push([this, side]() { OnFaint(side); });
}

void BattleScene::RunNextStep(void)
{
	// メッセージが出るまで、メッセージを出さないステップは続けて実行する
	said_ = false;
	while (!said_ && !steps_.empty())
	{
		Step step = std::move(steps_.front());
		steps_.pop_front();
		insertIdx_ = 0;
		step();
	}
	if (!said_)
	{
		Finish();
	}
}

void BattleScene::StartMessages(void)
{
	phase_ = Phase::MESSAGE;
	RunNextStep();
}

void BattleScene::Finish(void)
{
	cursor_ = 0;

	// 進化の進行：「おや…？」のあとは演出へ、結果メッセージのあとは通常の流れへ戻る
	if (evolveState_ == EvolveState::INTRO)
	{
		if (evolveCur_.candidates.size() > 1)
		{
			// 分岐進化：進化先を選ばせる
			evolveState_ = EvolveState::SELECT;
			phase_ = Phase::EVOLVE_SELECT;
			return;
		}
		BeginEvolveAnim();
		return;
	}
	if (evolveState_ == EvolveState::RESULT)
	{
		evolveState_ = EvolveState::NONE;
	}

	if (online_)
	{
		FinishOnline();
		return;
	}

	// ひんしになったので、次に出すモンスターを選ばせる
	if (needSwitch_ && result_ == Result::NONE)
	{
		phase_ = Phase::PARTY_SELECT;
		for (int i = 0; i < party_->GetCount(); i++)
		{
			if (party_->Get(i)->currentHp > 0)
			{
				cursor_ = i;
				break;
			}
		}
		return;
	}

	// 技を覚えたいが枠が埋まっている
	if (!learnQueue_.empty())
	{
		phase_ = Phase::LEARN_SELECT;
		learnConfirm_ = false;
		learnConfirmCursor_ = 1;
		learnGuardFrames_ = LEARN_GUARD_FRAMES;	// メッセージ送りの 連打で、すぐに 技を えらんで しまわない ように
		return;
	}

	if (result_ != Result::NONE)
	{
		// 戦闘終了後の進化の最中：次の進化へ。全部終わったらシーンを閉じる
		if (evolveBegun_)
		{
			if (!StartNextEvolve())
			{
				SceneManager::GetInstance()->PopScene();
			}
			return;
		}
		phase_ = Phase::END;
		return;
	}

	// はんどうで うごけない：コマンドを えらばずに ターンが すすむ
	if (side_[PLAYER].recharge && side_[PLAYER].mon != nullptr && side_[PLAYER].mon->currentHp > 0)
	{
		BeginTurn(ActionType::MOVE, SLOT_RECHARGE);
		return;
	}

	// ため技を ためている：つぎの ターンは かならず その 技を 出す
	if (side_[PLAYER].chargeSlot >= 0 && side_[PLAYER].mon != nullptr && side_[PLAYER].mon->currentHp > 0)
	{
		BeginTurn(ActionType::MOVE, side_[PLAYER].chargeSlot);
		return;
	}

	phase_ = Phase::COMMAND;
}

// =============================================================
// ターン処理
// =============================================================

void BattleScene::BeginTurn(ActionType type, int arg)
{
	steps_.clear();
	insertIdx_ = 0;

	// ターンの はじめ：このターンだけの じょうたいを もどす
	for (Combatant& c : side_)
	{
		c.acted = false;
		c.flinch = false;
		c.protecting = false;
		c.usedProtect = false;
	}

	turn_++;
	const EnemyAct enemyAct = ChooseEnemyAction();
	const bool enemyMoves = (enemyAct.type == ActionType::MOVE);
	const int enemySlot = enemyMoves ? enemyAct.arg : -1;

	// 相手トレーナーの 交代・道具は、技より さき
	auto pushEnemyAct = [this, enemyAct]()
		{
			if (enemyAct.type == ActionType::SWITCH)
			{
				const int index = enemyAct.arg;
				Push([this, index]() { EnemySwitch(index); });
			}
			else if (enemyAct.type == ActionType::ITEM)
			{
				const int itemId = enemyAct.arg;
				Push([this, itemId]() { EnemyUseItem(itemId); });
			}
		};
	auto pushEnemyMove = [this, enemyMoves, enemySlot]()
		{
			if (enemyMoves)
			{
				Push([this, enemySlot]() { ExecMove(ENEMY, enemySlot); });
			}
		};

	if (type == ActionType::SWITCH)
	{
		// 交代は技より先（通信対戦で 2人とも 交代する ときは、2人で おなじ じゅん：がわ 0 → 1）
		if (online_ && mySide_ == 1 && enemyAct.type == ActionType::SWITCH)
		{
			pushEnemyAct();
			Push([this, arg]() { SwitchPlayer(arg); });
		}
		else
		{
			Push([this, arg]() { SwitchPlayer(arg); });
			pushEnemyAct();
		}
		pushEnemyMove();
	}
	else if (type == ActionType::ITEM)
	{
		// アイテム：arg＝アイテムID。ボールが成功すれば result_ が CAUGHT になり、敵の行動は行われない
		const int target = itemTarget_;
		Push([this, arg, target]() { UseItem(arg, target); });
		pushEnemyAct();
		pushEnemyMove();
	}
	else if (type == ActionType::RUN)
	{
		Push([this]()
			{
				runAttempts_++;
				if (trainer_ == nullptr && HasAbility(PLAYER, AbilityEffect::RUN_AWAY))
				{
					result_ = Result::ESCAPED;
					Say(AbilityTag(PLAYER) + "うまく にげきれた！");
					return;
				}
				const int ps = EffectiveSpeed(PLAYER);
				const int es = EffectiveSpeed(ENEMY);
				const int f = ps * 128 / std::max(1, es) + 30 * runAttempts_;
				if (f >= 256 || Rand(0, 255) < f)
				{
					result_ = Result::ESCAPED;
					Say("うまく にげきれた！");
				}
				else
				{
					Say("にげられない！");
				}
			});
		pushEnemyAct();
		pushEnemyMove();
	}
	else
	{
		// 技：優先度 → 素早さの順（同じならランダム）
		const int slot = arg;
		const int pPrio = GetPriority(PLAYER, slot);
		const int ePrio = GetPriority(ENEMY, enemySlot);
		bool playerFirst = true;
		if (!enemyMoves)
		{
			// 相手が 技を つかわない（交代など）：じゅんばんを きめる ひつようが ない
			// （らんすうも ひかない。通信対戦で 相手の ゲームと ひく 回数を そろえる ため）
		}
		else if (pPrio != ePrio)
		{
			playerFirst = pPrio > ePrio;
		}
		else
		{
			const int ps = EffectiveSpeed(PLAYER);
			const int es = EffectiveSpeed(ENEMY);
			if (ps != es)
			{
				playerFirst = ps > es;
			}
			else
			{
				// 同点：通信対戦では「がわ 0 が さきか」を 2人で おなじ 目で きめる
				actor_ = -1;
				const bool firstRoll = (Rand(0, 1) == 0);
				playerFirst = online_ ? (firstRoll == (mySide_ == 0)) : firstRoll;
			}

			// はやうちの 持ち物：ときどき さきに うごける（それぞれの がわの らんすうで）
			const int pq = HeldValue(PLAYER, ItemEffect::HOLD_QUICK);
			const int eq = HeldValue(ENEMY, ItemEffect::HOLD_QUICK);
			actor_ = PLAYER;
			const bool pFast = (pq > 0 && Rand(1, 100) <= pq);
			actor_ = ENEMY;
			const bool eFast = (eq > 0 && Rand(1, 100) <= eq);
			actor_ = -1;
			if (enemyMoves && pFast != eFast && pFast != playerFirst)
			{
				playerFirst = pFast;
				const int fast = pFast ? PLAYER : ENEMY;
				PushSay(Name(fast) + "は " + HeldItemOf(side_[fast].mon)->name + "で はやく うごけた！");
			}
		}

		if (!enemyMoves)
		{
			pushEnemyAct();
			Push([this, slot]() { ExecMove(PLAYER, slot); });
		}
		else if (playerFirst)
		{
			Push([this, slot]() { ExecMove(PLAYER, slot); });
			Push([this, enemySlot]() { ExecMove(ENEMY, enemySlot); });
		}
		else
		{
			Push([this, enemySlot]() { ExecMove(ENEMY, enemySlot); });
			Push([this, slot]() { ExecMove(PLAYER, slot); });
		}
	}

	// ターン終了時の状態異常ダメージ
	Push([this]() { EndOfTurnDamage(PLAYER); });
	Push([this]() { EndOfTurnDamage(ENEMY); });
	Push([this]() { EndOfTurnHeld(PLAYER); });
	Push([this]() { EndOfTurnHeld(ENEMY); });
	Push([this]() { EndOfTurnField(); });	// 天気・とくせい・しめつけ

	StartMessages();
}

int BattleScene::ChooseEnemyMove(void)
{
	if (side_[ENEMY].recharge)
	{
		return SLOT_RECHARGE;	// はんどうで うごけない
	}
	if (side_[ENEMY].chargeSlot >= 0)
	{
		return side_[ENEMY].chargeSlot;	// ためている 技を 出す
	}
	std::vector<int> usable;
	for (size_t i = 0; i < enemy_.moves.size(); i++)
	{
		if (side_[ENEMY].choiceSlot >= 0 && static_cast<int>(i) != side_[ENEMY].choiceSlot)
		{
			continue;	// 「いちずな〜」で 技が きまっている
		}
		if (enemy_.moves[i].moveId != MonsterParty::MOVE_NONE && enemy_.moves[i].currentPp > 0)
		{
			usable.push_back(static_cast<int>(i));
		}
	}
	if (usable.empty())
	{
		return -1;	// わるあがき
	}

	// 野生はランダム。トレーナーは点数の高い技ほど選ばれやすい（たまに外すので読み切られない）
	if (trainer_ == nullptr)
	{
		return usable[Rand(0, static_cast<int>(usable.size()) - 1)];
	}

	int total = 0;
	std::vector<int> weights;
	for (int slot : usable)
	{
		const int w = std::max(1, ScoreEnemyMove(slot));
		weights.push_back(w * w);	// 2乗して、良い技との差をはっきりさせる
		total += w * w;
	}
	int r = Rand(0, std::max(0, total - 1));
	for (size_t i = 0; i < usable.size(); i++)
	{
		if (r < weights[i])
		{
			return usable[i];
		}
		r -= weights[i];
	}
	return usable.back();
}

// ---------- 相手トレーナーの 交代・道具 ----------

BattleScene::EnemyAct BattleScene::ChooseEnemyAction(void)
{
	if (online_)
	{
		return remoteAct_;		// あいてが えらんだ 行動（通信で とどいた もの）
	}
	EnemyAct act;
	const Combatant& me = side_[ENEMY];
	if (enemySwitchWait_ > 0)
	{
		enemySwitchWait_--;
	}
	// トレーナー戦だけ。はんどう・ため技の とちゅうは ほかの 行動が できない
	if (trainer_ != nullptr && !me.recharge && me.chargeSlot < 0)
	{
		const int itemId = ChooseEnemyItem();
		if (itemId > 0)
		{
			act.type = ActionType::ITEM;
			act.arg = itemId;
			return act;
		}
		const int index = ChooseEnemySwitch();
		if (index >= 0)
		{
			act.type = ActionType::SWITCH;
			act.arg = index;
			return act;
		}
	}
	act.arg = ChooseEnemyMove();
	return act;
}

int BattleScene::ChooseEnemyItem(void) const
{
	if (items_ == nullptr)
	{
		return 0;
	}
	const int maxHp = MonsterParty::GetMaxHp(*data_, enemy_);
	for (int id : enemyItems_)
	{
		const ItemMasterData* item = items_->GetItem(id);
		if (item == nullptr)
		{
			continue;
		}
		if (item->effect == ItemEffect::HEAL_HP && enemy_.currentHp * 3 <= maxHp)
		{
			return id;		// HPが 1/3 いか
		}
		if (item->effect == ItemEffect::CURE_STATUS && enemy_.ailment != StatusAilment::NONE
			&& (item->cureTarget == StatusAilment::NONE || item->cureTarget == enemy_.ailment)
			&& enemy_.currentHp * 2 > maxHp)
		{
			return id;		// まだ 元気な ときだけ 状態異常を なおす
		}
	}
	return 0;
}

float BattleScene::MatchScore(const MonsterInstance& me) const
{
	const MonsterMasterData* mine = data_->GetMonster(me.monsterId);
	const MonsterMasterData* foe = side_[PLAYER].master;
	if (mine == nullptr || foe == nullptr)
	{
		return 0.0f;
	}
	// こちらの 技の いちばん よい 相性
	float attack = 0.0f;
	for (const MoveSlot& slot : me.moves)
	{
		const MoveData* move = (slot.currentPp > 0) ? data_->GetMove(slot.moveId) : nullptr;
		if (move != nullptr && move->power > 0)
		{
			attack = std::max(attack, data_->GetTypeEffectiveness(move->type, foe->type1, foe->type2));
		}
	}
	// 相手の タイプの 技を うけたときの 相性
	float defend = data_->GetTypeEffectiveness(foe->type1, mine->type1, mine->type2);
	if (foe->type2 != ElementType::NONE)
	{
		defend = std::max(defend, data_->GetTypeEffectiveness(foe->type2, mine->type1, mine->type2));
	}
	return attack - defend;
}

int BattleScene::ChooseEnemySwitch(void)
{
	const Combatant& me = side_[ENEMY];
	if (trainer_->smart <= 0 || enemySwitchWait_ > 0 || me.bindTurns > 0 || me.turnsOut < 1 || !HasNextEnemy())
	{
		return -1;
	}
	const float now = MatchScore(enemy_);
	const bool weak = (me.atkRank <= -3 || me.spAtkRank <= -3 || me.accRank <= -3);
	if (now > -0.9f && !weak)
	{
		return -1;		// そんなに ふりでは ない
	}
	if (Rand(1, 100) > (trainer_->smart >= 2 ? 65 : 30))
	{
		return -1;
	}
	int best = -1;
	float bestScore = now + 0.9f;		// はっきり よくなる ときだけ
	for (int i = 0; i < static_cast<int>(enemyParty_.size()); i++)
	{
		if (i == enemyIndex_ || enemyParty_[i].currentHp <= 0)
		{
			continue;
		}
		const float score = MatchScore(enemyParty_[i]);
		if (score > bestScore)
		{
			bestScore = score;
			best = i;
		}
	}
	return best;
}

void BattleScene::EnemySwitch(int index)
{
	if (result_ != Result::NONE || enemy_.currentHp <= 0
		|| index < 0 || index >= static_cast<int>(enemyParty_.size()) || enemyParty_[index].currentHp <= 0)
	{
		return;
	}
	enemySwitchWait_ = 3;
	Say(trainer_->name + "は " + enemy_.nickname + "を ひっこめた！");
	Push([this, index]()
		{
			enemyParty_[enemyIndex_] = enemy_;		// いまの HP などを のこしておく
			enemyIndex_ = index;
			enemy_ = enemyParty_[index];
			SetCombatant(ENEMY, &enemy_);
			Say(trainer_->name + "は " + enemy_.nickname + "を くりだした！");
			StartSendOut(ENEMY);
			Push([this]() { OnEnterField(ENEMY); });
		});
}

void BattleScene::EnemyUseItem(int itemId)
{
	if (result_ != Result::NONE || enemy_.currentHp <= 0)
	{
		return;
	}
	auto it = std::find(enemyItems_.begin(), enemyItems_.end(), itemId);
	const ItemMasterData* item = (items_ != nullptr) ? items_->GetItem(itemId) : nullptr;
	if (it == enemyItems_.end() || item == nullptr)
	{
		return;
	}
	enemyItems_.erase(it);
	Say(trainer_->name + "は " + item->name + "を つかった！");
	std::string msg;
	if (ItemUse::ApplyToMonster(*data_, *item, enemy_, msg))
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_HEAL);
		PushSay("あいての " + msg);
	}
}

// トレーナーAI：技の良さを点数にする（大きいほど良い）
int BattleScene::ScoreEnemyMove(int slot) const
{
	const Combatant& me = side_[ENEMY];
	const Combatant& foe = side_[PLAYER];
	const MoveData* move = data_->GetMove(me.mon->moves[slot].moveId);
	if (move == nullptr || foe.master == nullptr)
	{
		return 1;
	}

	if (move->effect == MoveEffect::FAKE_OUT && me.turnsOut > 0)
	{
		return 1;	// さいしょの ターンしか つかえない
	}
	if (move->power > 0)
	{
		float eff = data_->GetTypeEffectiveness(move->type, foe.master->type1, foe.master->type2);
		const AbilityData* fa = data_->GetAbilityOf(*foe.mon);
		if (fa != nullptr && fa->type == move->type
			&& (fa->effect == AbilityEffect::IMMUNE || fa->effect == AbilityEffect::ABSORB))
		{
			eff = 0.0f;		// とくせいで きかない
		}
		if (eff <= 0.0f)
		{
			return 1;	// 効かない技はほぼ使わない
		}
		eff *= WeatherMoveMul(move->type);
		if (move->effect == MoveEffect::FAKE_OUT)
		{
			eff *= 2.0f;	// さいしょの ターンは つかいたい
		}
		if (move->effect == MoveEffect::OHKO)
		{
			return (foe.mon->level <= me.mon->level) ? 4 : 1;
		}
		if (move->effect == MoveEffect::CHARGE)
		{
			eff *= (move->effectValue > 0) ? 0.7f : 0.55f;	// 2ターン かかる
		}
		float score = MovePower(ENEMY, *move) * eff * (move->accuracy > 0 ? move->accuracy / 100.0f : 1.0f);
		if (move->type == me.master->type1 || move->type == me.master->type2)
		{
			score *= 1.5f;
		}

		// 物理技は「自分の攻撃 ÷ 相手の防御」、特殊技は「自分の特攻 ÷ 相手の特防」で強さが変わる
		// （得意なほうの技を選びやすくする。極端にならないよう 0.5〜2倍に収める）
		const bool special = (move->category == MoveCategory::SPECIAL);
		float attack = special
			? MonsterParty::CalcSpAttack(*me.master, *me.mon) * RankMul(me.spAtkRank)
			: MonsterParty::CalcAttack(*me.master, *me.mon) * RankMul(me.atkRank);
		if (!special && me.mon->ailment == StatusAilment::BURN)
		{
			attack *= 0.5f;	// やけど中は物理技が弱い
		}
		const float defense = special
			? MonsterParty::CalcSpDefense(*foe.master, *foe.mon) * RankMul(foe.spDefRank)
			: MonsterParty::CalcDefense(*foe.master, *foe.mon) * RankMul(foe.defRank);
		const float ratio = attack / std::max(1.0f, defense);
		score *= std::min(2.0f, std::max(0.5f, ratio));

		return static_cast<int>(score / 10.0f) + 1;
	}

	// 変化技：意味のあるときだけ点数をつける
	switch (move->effect)
	{
	case MoveEffect::POISON: case MoveEffect::PARALYSIS: case MoveEffect::SLEEP:
	case MoveEffect::BURN: case MoveEffect::DREAM: case MoveEffect::COLD:
		return (foe.mon->ailment == StatusAilment::NONE) ? 8 : 1;
	case MoveEffect::HEAL:
	{
		const int maxHp = MonsterParty::CalcMaxHp(*me.master, *me.mon);
		return (me.mon->currentHp * 2 < maxHp) ? 10 : 1;
	}
	case MoveEffect::ATK_UP:	return (me.atkRank < 2) ? 6 : 1;
	case MoveEffect::DEF_UP:	return (me.defRank < 2) ? 5 : 1;
	case MoveEffect::SPD_UP:	return (me.spdRank < 2) ? 5 : 1;
	case MoveEffect::ATK_DOWN:	return (foe.atkRank > -2) ? 5 : 1;
	case MoveEffect::DEF_DOWN:	return (foe.defRank > -2) ? 5 : 1;
	case MoveEffect::SPD_DOWN:	return (foe.spdRank > -2) ? 4 : 1;
	case MoveEffect::SPATK_UP:	return (me.spAtkRank < 2) ? 6 : 1;
	case MoveEffect::SPDEF_UP:	return (me.spDefRank < 2) ? 5 : 1;
	case MoveEffect::SPATK_DOWN:	return (foe.spAtkRank > -2) ? 5 : 1;
	case MoveEffect::SPDEF_DOWN:	return (foe.spDefRank > -2) ? 5 : 1;
	case MoveEffect::WEATHER:	return (weather_ != static_cast<Weather>(move->effectValue)) ? 6 : 1;
	case MoveEffect::PROTECT:	return (me.protectChain == 0) ? 3 : 1;
	case MoveEffect::ATK_SPD_UP:	return (me.atkRank < 2) ? 7 : 1;
	case MoveEffect::ACC_UP:	return (me.accRank < 1) ? 3 : 1;
	case MoveEffect::EVA_UP:	return (me.evaRank < 2) ? 5 : 1;
	case MoveEffect::ACC_DOWN:	return (foe.accRank > -2) ? 5 : 1;
	case MoveEffect::EVA_DOWN:	return (foe.evaRank > 0) ? 4 : 1;
	case MoveEffect::REFLECT:	return (field_[ENEMY].reflect <= 0) ? 7 : 1;
	case MoveEffect::LIGHT_SCREEN:	return (field_[ENEMY].lightScreen <= 0) ? 7 : 1;
	case MoveEffect::SUBSTITUTE:
		return (me.subHp <= 0 && me.mon->currentHp * 2 > MonsterParty::CalcMaxHp(*me.master, *me.mon)) ? 6 : 1;
	case MoveEffect::SPIKES: case MoveEffect::TOXIC_SPIKES: case MoveEffect::STONES:
	{
		int rest = 0;		// 相手に まだ ひかえが いる ときだけ いみが ある
		for (int i = 0; i < party_->GetCount(); i++)
		{
			rest += (i != activeIndex_ && party_->Get(i)->currentHp > 0) ? 1 : 0;
		}
		const FieldSide& fs = field_[PLAYER];
		const bool set = (move->effect == MoveEffect::SPIKES) ? (fs.spikes >= 1)
			: (move->effect == MoveEffect::TOXIC_SPIKES) ? fs.toxicSpikes : fs.stones;
		return (rest >= 2 && !set) ? 8 : 1;
	}
	case MoveEffect::ATK_DEF_UP:	return (me.atkRank < 2) ? 6 : 1;
	case MoveEffect::SPATK_SPDEF_UP:	return (me.spAtkRank < 2) ? 6 : 1;
	default:					return 2;
	}
}

// 持たせている道具（なければnullptr）
const ItemMasterData* BattleScene::HeldItemOf(const MonsterInstance* mon) const
{
	if (mon == nullptr || mon->heldItemId <= 0 || items_ == nullptr)
	{
		return nullptr;
	}
	return items_->GetItem(mon->heldItemId);
}

// 持ち物による能力の倍率（例：効果値10 → 1.1倍）
float BattleScene::HeldStatMul(int side, RankStat stat) const
{
	const ItemMasterData* item = HeldItemOf(side_[side].mon);
	if (item == nullptr)
	{
		return 1.0f;
	}
	ItemEffect want = ItemEffect::NONE;
	switch (stat)
	{
	case RankStat::ATTACK:		want = ItemEffect::HOLD_ATK; break;
	case RankStat::DEFENSE:		want = ItemEffect::HOLD_DEF; break;
	case RankStat::SPEED:		want = ItemEffect::HOLD_SPD; break;
	case RankStat::SP_ATTACK:	want = ItemEffect::HOLD_SPATK; break;
	case RankStat::SP_DEFENSE:	want = ItemEffect::HOLD_SPDEF; break;
	default: return 1.0f;
	}
	// 「いちずな〜」：あがるが おなじ 技しか 出せない
	if ((item->effect == ItemEffect::HOLD_CHOICE_ATK && stat == RankStat::ATTACK)
		|| (item->effect == ItemEffect::HOLD_CHOICE_SPATK && stat == RankStat::SP_ATTACK)
		|| (item->effect == ItemEffect::HOLD_CHOICE_SPD && stat == RankStat::SPEED))
	{
		return 1.0f + item->effectValue / 100.0f;
	}
	return (item->effect == want) ? 1.0f + item->effectValue / 100.0f : 1.0f;
}

bool BattleScene::HasHeld(int side, ItemEffect effect) const
{
	const ItemMasterData* item = HeldItemOf(side_[side].mon);
	return item != nullptr && item->effect == effect;
}

int BattleScene::HeldValue(int side, ItemEffect effect) const
{
	return HasHeld(side, effect) ? HeldItemOf(side_[side].mon)->effectValue : 0;
}

// きのみ：HPが へった・PPが なくなった ときに じぶんで 食べる
void BattleScene::CheckBerry(int side)
{
	Combatant& c = side_[side];
	const ItemMasterData* item = HeldItemOf(c.mon);
	if (result_ != Result::NONE || item == nullptr || c.mon->currentHp <= 0)
	{
		return;
	}
	const int maxHp = MonsterParty::CalcMaxHp(*c.master, *c.mon);
	const std::string eat = Name(side) + "は " + item->name + "を たべた！";
	switch (item->effect)
	{
	case ItemEffect::HOLD_BERRY_HP:
		if (c.mon->currentHp * 2 <= maxHp)
		{
			c.mon->currentHp = std::min(maxHp, c.mon->currentHp + std::max(1, maxHp * item->effectValue / 100));
			ConsumeHeld(side);
			Say(eat);
			PushSay(Name(side) + "の HPが かいふくした！");
		}
		break;

	case ItemEffect::HOLD_BERRY_STAT:
		if (c.mon->currentHp * 4 <= maxHp)
		{
			RankStat stat = RankStat::ATTACK;
			if (item->param == "DEF")			{ stat = RankStat::DEFENSE; }
			else if (item->param == "SPATK")	{ stat = RankStat::SP_ATTACK; }
			else if (item->param == "SPDEF")	{ stat = RankStat::SP_DEFENSE; }
			else if (item->param == "SPD")		{ stat = RankStat::SPEED; }
			const int up = std::max(1, item->effectValue);
			ConsumeHeld(side);
			Say(eat);
			ChangeStatRank(side, stat, up);
		}
		break;

	case ItemEffect::HOLD_BERRY_PP:
		for (MoveSlot& slot : c.mon->moves)
		{
			const MoveData* move = (slot.moveId != MonsterParty::MOVE_NONE) ? data_->GetMove(slot.moveId) : nullptr;
			if (move != nullptr && slot.currentPp <= 0)
			{
				slot.currentPp = std::min(move->pp, item->effectValue);
				ConsumeHeld(side);
				Say(eat);
				PushSay(move->name + "の PPが かいふくした！");
				break;
			}
		}
		break;

	default:
		break;
	}
}

int BattleScene::MovePower(int side, const MoveData& move) const
{
	if (move.effect == MoveEffect::FRIENDSHIP && side_[side].mon != nullptr)
	{
		return std::max(1, side_[side].mon->friendship * 2 / 5);	// なつき度 255 で 102
	}
	return move.power;
}

// ターンの終わり：持ち物で回復する（HOLD_HEAL）
void BattleScene::EndOfTurnHeld(int side)
{
	if (result_ != Result::NONE)
	{
		return;
	}
	Combatant& c = side_[side];
	const ItemMasterData* item = HeldItemOf(c.mon);
	if (item == nullptr || item->effect != ItemEffect::HOLD_HEAL || c.mon->currentHp <= 0)
	{
		return;
	}
	const int maxHp = MonsterParty::CalcMaxHp(*c.master, *c.mon);
	if (c.mon->currentHp >= maxHp)
	{
		return;
	}
	const int heal = std::max(1, maxHp * item->effectValue / 100);
	c.mon->currentHp = std::min(maxHp, c.mon->currentHp + heal);
	Say(Name(side) + "は " + item->name + "で すこし かいふくした！");
}

// 状態異常になったとき：持ち物で治す（HOLD_CURE。1回使うとなくなる）
void BattleScene::TryHeldCure(int side)
{
	Combatant& c = side_[side];
	const ItemMasterData* item = HeldItemOf(c.mon);
	if (item == nullptr || item->effect != ItemEffect::HOLD_CURE || c.mon->ailment == StatusAilment::NONE)
	{
		return;
	}
	if (item->cureTarget != StatusAilment::NONE && item->cureTarget != c.mon->ailment)
	{
		return;
	}
	const std::string itemName = item->name;
	c.mon->ailment = StatusAilment::NONE;
	c.mon->heldItemId = 0;	// 使ったのでなくなる
	PushSaySe(Name(side) + "は " + itemName + "で じょうたいが もとに もどった！", SoundID::SE_ST_CURE);
}

// 素早さ（ランク補正・まひ込み）
int BattleScene::EffectiveSpeed(int side) const
{
	const Combatant& c = side_[side];
	float spd = MonsterParty::CalcSpeed(*c.master, *c.mon) * RankMul(c.spdRank) * HeldStatMul(side, RankStat::SPEED);
	if (c.mon->ailment == StatusAilment::PARALYSIS)
	{
		spd *= PARALYSIS_SPEED_MUL;
	}
	const AbilityData* ab = AbilityOf(side);
	if (ab != nullptr && ab->effect == AbilityEffect::WEATHER_SPEED && ab->weather == weather_ && weather_ != Weather::NONE)
	{
		spd *= 2.0f;	// ひなたぼっこ など
	}
	return std::max(1, static_cast<int>(spd));
}

int BattleScene::GetPriority(int side, int slot) const
{
	if (slot < 0)
	{
		return 0;
	}
	const MoveData* move = data_->GetMove(side_[side].mon->moves[slot].moveId);
	return (move != nullptr) ? move->priority : 0;
}

bool BattleScene::CanCatch(std::string& reason) const
{
	if (trainer_ != nullptr)
	{
		reason = "ひとの モンスターは とれない！";
		return false;
	}
	if (side_[ENEMY].master->catchRate <= 0)
	{
		reason = "この モンスターは つかまえられない！";
		return false;
	}
	if (side_[ENEMY].hideKind > 0)
	{
		reason = "すがたが みえなくて なげられない！";
		return false;
	}
	// 手持ちが満員でも、ボックスに空きがあれば捕まえられる（捕まえたらボックスへ送られる）
	if (party_->IsFull() && (box_ == nullptr || box_->IsFull()))
	{
		reason = (box_ == nullptr) ? "てもちが いっぱいで つかまえられない！"
			: "てもちも ボックスも いっぱいで つかまえられない！";
		return false;
	}
	return true;
}

// アイテムを使う（BeginTurn のステップとして呼ばれる）
// 効果の中身は Item.csv の「効果」「効果値」で決まる。
void BattleScene::UseItem(int itemId, int partyIndex)
{
	const ItemMasterData* item = (items_ != nullptr) ? items_->GetItem(itemId) : nullptr;
	if (item == nullptr || inventory_ == nullptr || !inventory_->Has(itemId))
	{
		Say("しかし なにも おこらなかった！");
		return;
	}
	if (item->consumable)
	{
		inventory_->Remove(itemId);
	}

	switch (item->effect)
	{
	case ItemEffect::CATCH:
		TryCatch(itemId, BallRate(*item), item->name, item->effectValue >= 255);
		return;

	case ItemEffect::ATK_UP:
	case ItemEffect::DEF_UP:
		Say(item->name + "を つかった！");
		ChangeRank(PLAYER, item->effect == ItemEffect::ATK_UP, item->effectValue);
		return;

	case ItemEffect::HEAL_HP:
	case ItemEffect::REVIVE:
	case ItemEffect::CURE_STATUS:
	case ItemEffect::RESTORE_PP:
	{
		MonsterInstance* target = party_->Get(partyIndex);
		std::string msg;
		Say(item->name + "を つかった！");
		if (target != nullptr && ItemUse::ApplyToMonster(*data_, *item, *target, msg))
		{
			PushSay(msg);
		}
		else
		{
			PushSay("しかし なにも おこらなかった！");
		}
		return;
	}

	default:
		Say("しかし なにも おこらなかった！");
		return;
	}
}

// バッグに出すのは「持っていて、戦闘中に使える」アイテムだけ（バッグの ならび順）
//   「アイテム」から ひらいた ときは ポケット（かいふく／バトル など）ごとに 分ける
void BattleScene::RefreshBagList(void)
{
	bagList_.clear();
	bagPockets_.clear();
	if (items_ == nullptr || inventory_ == nullptr)
	{
		return;
	}

	std::vector<int> usable;
	for (int id : inventory_->GetOrder())
	{
		const ItemMasterData* item = items_->GetItem(id);
		if (item == nullptr || !item->usableInBattle || inventory_->GetCount(id) <= 0)
		{
			continue;
		}
		// 「捕獲」ではボールだけ、「アイテム」ではボール以外を出す
		const bool isBall = (item->effect == ItemEffect::CATCH);
		if (isBall != bagForCatch_)
		{
			continue;
		}
		usable.push_back(id);
		const BagPocket pocket = Inventory::GetPocket(*item);
		if (std::find(bagPockets_.begin(), bagPockets_.end(), static_cast<int>(pocket)) == bagPockets_.end())
		{
			bagPockets_.push_back(static_cast<int>(pocket));
		}
	}
	std::sort(bagPockets_.begin(), bagPockets_.end());	// ポケットの 順（かいふく→バトル→…）

	if (bagForCatch_ || bagPockets_.empty())
	{
		bagList_ = usable;
		return;
	}
	bagPocketIndex_ = std::max(0, std::min(bagPocketIndex_, static_cast<int>(bagPockets_.size()) - 1));
	const int pocket = bagPockets_[bagPocketIndex_];
	for (int id : usable)
	{
		if (static_cast<int>(Inventory::GetPocket(*items_->GetItem(id))) == pocket)
		{
			bagList_.push_back(id);
		}
	}
}

// くらい 場所か（いまの マップの 戦闘背景で きめる）
bool BattleScene::IsDarkPlace(void)
{
	const std::map<int, std::string>& table = GetBattleBackgrounds();
	const int stageId = (StageManager::GetInstance() != nullptr) ? StageManager::GetInstance()->GetCurrentStageId() : BATTLE_BG_DEFAULT_ID;
	auto it = table.find(stageId);
	if (it == table.end())
	{
		return false;
	}
	for (const char* key : { "cave", "ruins", "mansion", "victory", "hideout" })
	{
		if (it->second.find(key) != std::string::npos)
		{
			return true;
		}
	}
	return false;
}

// 宝珠の つかまえやすさ。効果値（%）は「条件が あった ときの ばいりつ」、条件は Item.csv の 13列目
//   TYPE:WATER|ICE … その タイプ ／ FIRST … 1ターンめ ／ TURN … ターンが すぎるほど（さいだい 効果値）
//   DARK … どうくつ など くらい 場所 ／ SEA … なみのり中 ／ SLEEP … ねむり・ゆめ の あいて
//   CAUGHT … 図鑑に いる しゅるい ／ LOWLV … レベルが ひくいほど ／ LEVEL … こちらの レベルが 高いほど
//   FRIEND・HEAL … ばいりつは そのまま（つかまえた あとに いいことが ある）
double BattleScene::BallRate(const ItemMasterData& item) const
{
	const double value = item.effectValue / 100.0;
	const std::string& cond = item.param;
	if (cond.empty() || cond == "FRIEND" || cond == "HEAL")
	{
		return value;
	}
	const Combatant& e = side_[ENEMY];
	const int level = e.mon->level;
	bool ok = false;
	if (cond.compare(0, 5, "TYPE:") == 0)
	{
		size_t start = 5;
		while (start <= cond.size())
		{
			size_t bar = cond.find('|', start);
			if (bar == std::string::npos)
			{
				bar = cond.size();
			}
			ElementType t = ElementType::NONE;
			if (MonsterData::ParseElement(cond.substr(start, bar - start), t) && (e.master->type1 == t || e.master->type2 == t))
			{
				ok = true;
			}
			start = bar + 1;
		}
	}
	else if (cond == "FIRST")	{ ok = (turn_ <= 1); }
	else if (cond == "DARK")	{ ok = IsDarkPlace(); }
	else if (cond == "SEA")		{ ok = (StageManager::GetInstance() != nullptr && StageManager::GetInstance()->IsSurfing()); }
	else if (cond == "SLEEP")	{ ok = (e.mon->ailment == StatusAilment::SLEEP || e.mon->ailment == StatusAilment::DREAM); }
	else if (cond == "CAUGHT")	{ ok = (dex_ != nullptr && dex_->Get(e.mon->monsterId) == MonsterDex::State::CAUGHT); }
	else if (cond == "TURN")	{ return std::min(value, 1.0 + (turn_ - 1) * 0.3); }
	else if (cond == "LOWLV")	{ return std::max(1.0, std::min(value, (41 - level) / 10.0)); }
	else if (cond == "LEVEL")
	{
		const int mine = side_[PLAYER].mon->level;
		return (mine >= level * 4) ? value : (mine >= level * 2) ? value / 2.0 : (mine > level) ? value / 4.0 : 1.0;
	}
	return ok ? value : 1.0;
}

// 捕獲判定（ポケモン第3世代に近い式）
//  捕獲値 a = (3*最大HP - 2*現在HP) * 捕獲率 * ボール補正 * 状態異常補正 / (3*最大HP)
//  a >= 255 なら確定で捕獲。そうでなければ4回のゆれ判定をすべて通れば捕獲。
//  捕獲率は 1〜255 の想定（MonsterMaster.csv の値）。
void BattleScene::TryCatch(int itemId, double ballRate, const std::string& ballName, bool sure)
{
	Combatant& e = side_[ENEMY];
	const std::string name = e.mon->nickname;

	Say(ballName + "を なげた！");

	const double maxHp = std::max(1, MonsterParty::GetMaxHp(*data_, *e.mon));
	const double hp = std::max(1, e.mon->currentHp);

	double statusRate = 1.0;
	if (e.mon->ailment == StatusAilment::SLEEP || e.mon->ailment == StatusAilment::DREAM)
	{
		statusRate = 2.0;
	}
	else if (e.mon->ailment != StatusAilment::NONE)
	{
		statusRate = 1.5;
	}

	double a = (3.0 * maxHp - 2.0 * hp) * e.master->catchRate * ballRate * statusRate / (3.0 * maxHp);
	a = std::max(1.0, a);

	// ゆれる回数（0〜3）を決める。4回目まで通れば捕獲成功
	int shakes = 0;
	bool caught = false;
	if (a >= 255.0 || sure)	// 効果値 255 いじょうの 宝珠（こくようの宝珠）は かならず つかまえる
	{
		caught = true;
		shakes = 3;
	}
	else
	{
		const double b = 1048560.0 / std::sqrt(std::sqrt(16711680.0 / a));
		while (shakes < 4 && Rand(0, 65535) < b)
		{
			shakes++;
		}
		caught = (shakes >= 4);
		shakes = std::min(shakes, 3);
	}

	// ボールを投げて捕まえる演出（ゆれる回数もここで見せる。終わるまでEnterは効かない）
	StartCatch(itemId, shakes, caught);

	if (caught)
	{
		result_ = Result::CAUGHT;
		enemy_.ballId = itemId;		// つかまえた 宝珠（出す ときの 演出に つかう。セーブにも のこる）
		{
			const ItemMasterData* ballItem = (items_ != nullptr) ? items_->GetItem(itemId) : nullptr;
			if (ballItem != nullptr && ballItem->param == "FRIEND")
			{
				enemy_.friendship = 200;		// なかよしの宝珠：さいしょから なついている
			}
			if (ballItem != nullptr && ballItem->param == "HEAL")
			{
				MonsterParty::Heal(*data_, enemy_);		// いやしの宝珠：元気に なる
			}
		}
		if (dex_ != nullptr)
		{
			dex_->MarkCaught(enemy_.monsterId);
		}
		{
			const std::string text = "やった！ " + name + "を つかまえた！";
			Push([this, text]() { AudioManager::GetInstance()->PlaySE(SoundID::SE_CATCH); Say(text); });
		}
		// ニックネームを つけるか きいてから、手持ち（満員なら ボックス）に 入れる
		Push([this]() { AskNickname(); });
		Push([this]() { StoreCaughtMonster(); });
		return;
	}

	static const char* const failMsg[4] =
	{
		"ああっ！ 宝珠から でてしまった！",
		"ううっ！ 宝珠から でてしまった！",
		"ざんねん！ あと すこしだったのに！",
		"おしい！ もうすこしで つかまえられたのに！",
	};
	PushSay(failMsg[shakes]);	// 出てきたあとのメッセージ
}

// =============================================================
// つかまえた モンスターの ニックネーム
// =============================================================

void BattleScene::AskNickname(void)
{
	nicknameCursor_ = 0;
	nicknameDone_ = false;
	Say(enemy_.nickname + "に ニックネームを つけますか？");
	phase_ = Phase::NICKNAME_ASK;
}

void BattleScene::UpdateNicknameAsk(void)
{
	auto* input = InputManager::GetInstance();
	if (IsMessageTyping())
	{
		UpdateMessageTyping();
		if (IsConfirm(input))
		{
			msgShown_ = static_cast<float>(msg_.size());
		}
		return;
	}

	if (IsUp(input) || IsDown(input))
	{
		nicknameCursor_ = 1 - nicknameCursor_;
	}

	const bool cancel = IsCancel(input);
	if (!cancel && !IsConfirm(input))
	{
		return;
	}

	if (!cancel && nicknameCursor_ == 0)
	{
		// 入力画面を 重ねて ひらく。とじたら UpdateNicknameWait で つづきへ
		phase_ = Phase::NICKNAME_WAIT;
		auto scene = std::make_shared<NameInputScene>();
		scene->Setup(enemy_.nickname + "の ニックネームは？", enemy_.nickname,
			[this](bool decided, const std::string& newName)
			{
				if (decided)
				{
					enemy_.nickname = newName;
				}
				nicknameDone_ = true;
			});
		SceneManager::GetInstance()->PushScene(scene);
		return;
	}

	// いいえ：そのまま つづける
	phase_ = Phase::MESSAGE;
	RunNextStep();
}

void BattleScene::UpdateNicknameWait(void)
{
	if (!nicknameDone_)
	{
		return;
	}
	nicknameDone_ = false;
	phase_ = Phase::MESSAGE;
	RunNextStep();
}

void BattleScene::DrawNicknameAsk(void) const
{
	if (IsMessageTyping())
	{
		return;
	}
	const unsigned int black = UiSkin::TEXT;
	const int x1 = SX(470);
	const int y1 = SY(270);
	UiSkin::DrawSubWindow(x1, y1, SX(600), SY(350));
	UiSkin::DrawSelectRow(x1 + SX(28), y1 + SY(14 + nicknameCursor_ * 30), SX(590));
	DrawString(x1 + SX(36), y1 + SY(14), "はい", black);
	DrawString(x1 + SX(36), y1 + SY(44), "いいえ", black);
	UiSkin::DrawCursor(x1 + SX(14), y1 + SY(14 + nicknameCursor_ * 30));
}

void BattleScene::StoreCaughtMonster(void)
{
	// 手持ちに加える。満員なら、空きのあるボックスへ送る
	// （両方とも満杯のときは、そもそも投げられない：CanCatch）
	if (party_->IsFull() && box_ != nullptr)
	{
		const int boxIndex = box_->FindEmptyBox();
		if (boxIndex >= 0 && box_->Add(enemy_, boxIndex))
		{
			Say(enemy_.nickname + "は " + box_->GetBoxName(boxIndex) + "に てんそうされた！");
			if (box_->TakeAddedBoxes() > 0)
			{
				Say("ボックスが " + std::to_string(box_->GetBoxCount()) + "こに ふえた！");
			}
		}
	}
	else
	{
		party_->Add(enemy_);
		// 手持ちの配列が再確保されても大丈夫なように、味方側のポインタを取り直す
		side_[PLAYER].mon = party_->Get(activeIndex_);
	}
}

void BattleScene::ExecMove(int atk, int slot)
{
	actor_ = atk;		// この 行動の あいだの らんすうは この がわの もの（通信対戦）
	const int def = 1 - atk;
	Combatant& a = side_[atk];
	Combatant& d = side_[def];

	// 戦闘が終わっている、どちらかがひんしなら何もしない
	if (result_ != Result::NONE || a.mon->currentHp <= 0 || d.mon->currentHp <= 0)
	{
		return;
	}
	a.acted = true;		// このターンの 行動（ひるみは まだ 行動していない あいてにだけ きく）

	// ためていた 技を 出す。うごけなかったら ためた ぶんは むだに なる
	a.releasing = (a.chargeSlot >= 0 && a.chargeSlot == slot);
	a.chargeSlot = -1;
	a.hideKind = 0;

	// はんどうで うごけない ターン（ぜんりょくビーム など の つぎ）
	if (slot == SLOT_RECHARGE || a.recharge)
	{
		a.recharge = false;
		Say(Name(atk) + "は はんどうで うごけない！");
		return;
	}

	switch (a.mon->ailment)
	{
	case StatusAilment::SLEEP:
		// 睡眠：残りターンの間は動けない（起きたターンも動けない）
		if (a.sleepTurns <= 0)
		{
			a.sleepTurns = Rand(1, 3);
		}
		a.sleepTurns--;
		if (a.sleepTurns > 0)
		{
			AudioManager::GetInstance()->PlaySE(SoundID::SE_ST_SLEEP);
			Say(Name(atk) + "は ぐうぐう ねむっている。");
		}
		else
		{
			a.mon->ailment = StatusAilment::NONE;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_ST_CURE);
			Say(Name(atk) + "は めをさました！");
		}
		return;

	case StatusAilment::PARALYSIS:
		if (Rand(1, 100) <= PARALYSIS_STOP_PERCENT)
		{
			AudioManager::GetInstance()->PlaySE(SoundID::SE_ST_PARALYSIS);
			Say(Name(atk) + "は からだが しびれて うごけない！");
			return;
		}
		break;

	case StatusAilment::COLD:
		if (Rand(1, 100) <= COLD_SNEEZE_PERCENT)
		{
			AudioManager::GetInstance()->PlaySE(SoundID::SE_ST_COLD);
			Say(Name(atk) + "は くしゃみが とまらない！");
			return;
		}
		break;

	case StatusAilment::DREAM:
	{
		// ゆめ：数ターンで覚める。覚めていない間は、ときどき自分を攻撃してしまう
		if (a.dreamTurns <= 0)
		{
			a.dreamTurns = Rand(DREAM_MIN_TURNS, DREAM_MAX_TURNS);
		}
		a.dreamTurns--;
		if (a.dreamTurns <= 0)
		{
			a.mon->ailment = StatusAilment::NONE;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_ST_CURE);
			Say(Name(atk) + "は ゆめから さめた！");
			Push([this, atk, slot]() { ExecMoveBody(atk, slot); });
			return;
		}
		AudioManager::GetInstance()->PlaySE(SoundID::SE_ST_DREAM);
		Say(Name(atk) + "は ゆめを みている…");
		if (Rand(1, 100) <= DREAM_SELF_HIT_PERCENT)
		{
			// タイプなし・威力固定で、自分の攻撃と防御から計算する
			const int level = a.mon->level;
			const float attack = MonsterParty::CalcAttack(*a.master, *a.mon) * RankMul(a.atkRank);
			const float defense = MonsterParty::CalcDefense(*a.master, *a.mon) * RankMul(a.defRank);
			const float dmgF = (2.0f * level / 5.0f + 2.0f) * DREAM_SELF_HIT_POWER * attack / std::max(1.0f, defense) / 50.0f + 2.0f;
			const int dmg = std::min(std::max(1, static_cast<int>(dmgF)), a.mon->currentHp);
			a.mon->currentHp -= dmg;
			PushSaySe("ゆめうつつで じぶんを こうげきした！", SoundID::SE_HIT);
			if (a.mon->currentHp <= 0)
			{
				PushFaint(atk);
			}
			return;
		}
		Push([this, atk, slot]() { ExecMoveBody(atk, slot); });
		return;
	}

	default:
		break;
	}

	ExecMoveBody(atk, slot);
}

void BattleScene::ExecMoveBody(int atk, int slot)
{
	const int def = 1 - atk;
	Combatant& a = side_[atk];
	Combatant& d = side_[def];

	if (result_ != Result::NONE || a.mon->currentHp <= 0 || d.mon->currentHp <= 0)
	{
		return;
	}

	// ひるんだ（さきに こうげきを うけて ひるみが きまった）
	if (a.flinch)
	{
		a.flinch = false;
		Say(Name(atk) + "は ひるんで わざが だせない！");
		return;
	}

	// 使う技を決める
	const MoveData* move = &struggle_;
	if (slot >= 0)
	{
		MoveSlot& ms = a.mon->moves[slot];
		move = data_->GetMove(ms.moveId);
		if (move == nullptr)
		{
			return;
		}
		if (ms.currentPp > 0 && !a.releasing)
		{
			ms.currentPp--;
		}
		// 「いちずな〜」の 持ち物：出ている あいだ この 技しか 出せない
		if (HasHeld(atk, ItemEffect::HOLD_CHOICE_ATK) || HasHeld(atk, ItemEffect::HOLD_CHOICE_SPATK) || HasHeld(atk, ItemEffect::HOLD_CHOICE_SPD))
		{
			a.choiceSlot = slot;
		}
		else
		{
			a.choiceSlot = -1;
		}
	}
	const bool releasing = a.releasing;
	a.releasing = false;

	Say(Name(atk) + "の " + move->name + "！");

	// まもりのかまえ：あとから つかう・つづけて つかう と しっぱい しやすい
	if (move->effect == MoveEffect::PROTECT)
	{
		a.usedProtect = true;
		int chance = 100;
		for (int i = 0; i < a.protectChain; i++)
		{
			chance /= 3;
		}
		if (d.acted || Rand(1, 100) > chance)
		{
			a.protectChain = 0;
			PushSay("しかし うまく きまらなかった！");
			return;
		}
		a.protecting = true;
		a.protectChain++;
		StartMoveAnim(*move, atk);
		PushSay(Name(atk) + "は まもりの かまえを とった！");
		return;
	}

	// ため技：1ターンめは ためるだけ
	if (move->effect == MoveEffect::CHARGE && !releasing && slot >= 0 && StartCharge(atk, *move, slot))
	{
		return;
	}

	// 自分に つかう 技（命中・まもり の 判定を しない）。設置技も あいての 足もとに おくので おなじ
	const MoveEffect e = move->effect;
	const bool selfMove = (move->power <= 0)
		&& (e == MoveEffect::ATK_UP || e == MoveEffect::DEF_UP || e == MoveEffect::SPD_UP || e == MoveEffect::SPATK_UP
			|| e == MoveEffect::SPDEF_UP || e == MoveEffect::HEAL || e == MoveEffect::WEATHER
			|| e == MoveEffect::ATK_SPD_UP || e == MoveEffect::ATK_DEF_UP || e == MoveEffect::SPATK_SPDEF_UP
			|| e == MoveEffect::ACC_UP || e == MoveEffect::EVA_UP || e == MoveEffect::SUBSTITUTE
			|| e == MoveEffect::REFLECT || e == MoveEffect::LIGHT_SCREEN
			|| e == MoveEffect::SPIKES || e == MoveEffect::TOXIC_SPIKES || e == MoveEffect::STONES);

	// あいてが まもっている
	if (!selfMove && d.protecting)
	{
		PushSay(Name(def) + "は まもりを かためている！");
		return;
	}

	// 出た さいしょの ターンだけ つかえる 技
	if (e == MoveEffect::FAKE_OUT && a.turnsOut > 0)
	{
		PushSay("しかし うまく きまらなかった！");
		return;
	}

	// あいてが ため技で かくれている（そら・ちちゅう など）
	if (!selfMove && d.hideKind > 0)
	{
		PushSay(Name(atk) + "の こうげきは はずれた！");
		return;
	}

	// 一撃必殺：レベルが 高い あいて・ふんばりごし には きかない
	if (e == MoveEffect::OHKO)
	{
		if (d.mon->level > a.mon->level || HasAbility(def, AbilityEffect::STURDY))
		{
			PushSay((HasAbility(def, AbilityEffect::STURDY) ? AbilityTag(def) : std::string()) + Name(def) + "には きかなかった！");
			return;
		}
	}

	// 命中判定（自分に使う変化技と、命中率0の技は必中）
	int accuracy = move->accuracy;
	if (accuracy > 0 && e == MoveEffect::OHKO)
	{
		accuracy += a.mon->level - d.mon->level;		// レベルの 差だけ あたりやすい
	}
	else if (accuracy > 0)
	{
		// 命中ランク − 回避ランク（3段かいで 2ばい／はんぶん）と 持ち物
		const int rank = std::max(-RANK_MAX, std::min(a.accRank - d.evaRank, RANK_MAX));
		accuracy = (rank >= 0) ? accuracy * (3 + rank) / 3 : accuracy * 3 / (3 - rank);
		accuracy = accuracy * (100 + HeldValue(atk, ItemEffect::HOLD_AIM)) / 100;
		accuracy = accuracy * (100 - HeldValue(def, ItemEffect::HOLD_DODGE)) / 100;
	}
	if (accuracy > 0 && HasAbility(atk, AbilityEffect::ACCURACY))
	{
		accuracy = accuracy * (100 + AbilityOf(atk)->value) / 100;
	}
	if (!selfMove && accuracy > 0 && Rand(1, 100) > accuracy)
	{
		PushSay(Name(atk) + "の こうげきは はずれた！");
		return;
	}

	// みがわり：へんか技は きかない（おとわざは つきぬける）
	const bool subBlocks = (!selfMove && d.subHp > 0 && move->type != ElementType::SOUND);
	if (subBlocks && move->power <= 0)
	{
		PushSay("しかし みがわりには きかなかった！");
		return;
	}

	// とくせいで きかない・すいとる（こうげき技）
	if (move->power > 0 && slot >= 0)
	{
		const AbilityData* da = AbilityOf(def);
		if (da != nullptr && da->type == move->type
			&& (da->effect == AbilityEffect::IMMUNE || da->effect == AbilityEffect::ABSORB))
		{
			const int maxHp = MonsterParty::CalcMaxHp(*d.master, *d.mon);
			if (da->effect == AbilityEffect::ABSORB && d.mon->currentHp < maxHp)
			{
				d.mon->currentHp = std::min(maxHp, d.mon->currentHp + std::max(1, maxHp / 4));
				PushSay(AbilityTag(def) + Name(def) + "の HPが かいふくした！");
			}
			else
			{
				PushSay(AbilityTag(def) + Name(atk) + "の こうげきは きかなかった！");
			}
			return;
		}
	}

	// 技の演出を開始（前に出る → エフェクト。命中したときだけ）
	StartMoveAnim(*move, atk);

	// ダメージ計算
	int dealt = 0;			// 本体に あたえた ダメージ
	int subDealt = 0;		// みがわりに あたえた ダメージ
	if (e == MoveEffect::BREAK_WALL && data_->GetTypeEffectiveness(move->type, d.master->type1, d.master->type2) > 0.0f
		&& (field_[def].reflect > 0 || field_[def].lightScreen > 0))
	{
		field_[def].reflect = 0;
		field_[def].lightScreen = 0;
		PushSay("とばりを うちやぶった！");
	}
	if (move->power > 0)
	{
		const float eff = data_->GetTypeEffectiveness(move->type, d.master->type1, d.master->type2);
		if (eff <= 0.0f)
		{
			PushSay("こうかが ないようだ…");
			return;
		}

		// れんぞく技：2〜5かい（効果の数値が あれば その回数）
		int hits = 1;
		if (e == MoveEffect::MULTI_HIT)
		{
			if (move->effectValue > 0)
			{
				hits = move->effectValue;
			}
			else
			{
				const int r = Rand(1, 100);
				hits = (r <= 35) ? 2 : (r <= 70) ? 3 : (r <= 85) ? 4 : 5;
			}
		}

		// きのみ：こうかばつぐんの 技を 1かいだけ はんぶんに する
		float berryMul = 1.0f;
		{
			const ItemMasterData* dh = HeldItemOf(d.mon);
			if (eff > 1.0f && !subBlocks && dh != nullptr && dh->effect == ItemEffect::HOLD_BERRY_RESIST && dh->paramType == move->type)
			{
				berryMul = 0.5f;
				PushSay(Name(def) + "は " + dh->name + "で いりょくを よわめた！");
				ConsumeHeld(def);
			}
		}

		const bool wasFull = (d.mon->currentHp >= MonsterParty::CalcMaxHp(*d.master, *d.mon));
		bool sturdy = false;
		bool sash = false;
		int landed = 0;
		for (int h = 0; h < hits && d.mon->currentHp > 0; h++)
		{
			bool crit = false;
			int dmg = CalcMoveDamage(atk, *move, eff, crit);
			dmg = std::max(1, static_cast<int>(dmg * berryMul));
			if (e == MoveEffect::OHKO)
			{
				dmg = subBlocks ? d.subHp : d.mon->currentHp;
				crit = false;
			}
			// みがわりが かわりに うける
			if (subBlocks)
			{
				if (d.subHp <= 0)
				{
					break;
				}
				dmg = std::min(dmg, d.subHp);
				d.subHp -= dmg;
				subDealt += dmg;
				landed++;
				if (crit)
				{
					PushSay("きゅうしょに あたった！");
				}
				continue;
			}
			// ふんばりごし：HPが まんたんなら 1かいで たおれない
			if (wasFull && h == 0 && dmg >= d.mon->currentHp && d.mon->currentHp > 1
				&& HasAbility(def, AbilityEffect::STURDY))
			{
				dmg = d.mon->currentHp - 1;
				sturdy = true;
			}
			// まもりのおび：HPが まんたんなら 1かいだけ たえる
			else if (wasFull && h == 0 && dmg >= d.mon->currentHp && d.mon->currentHp > 1 && HasHeld(def, ItemEffect::HOLD_SASH))
			{
				dmg = d.mon->currentHp - 1;
				sash = true;
			}
			dmg = std::min(dmg, d.mon->currentHp);
			d.mon->currentHp -= dmg;
			dealt += dmg;
			landed++;
			if (crit)
			{
				PushSay("きゅうしょに あたった！");
			}
		}

		// あたった 音は、技の 音の あと（食らう 演出と いっしょ）に 鳴らす
		hitSe_ = eff > 1.0f ? SoundID::SE_HIT_SUPER : (eff < 1.0f ? SoundID::SE_HIT_WEAK : SoundID::SE_HIT);
		hitSeWait_ = HIT_SE_WAIT_FRAMES;
		if (moveAnim_.active)
		{
			moveAnim_.hit = true;	// ダメージが入った：エフェクトのあとに、相手が赤く点滅して揺れる
		}

		if (eff > 1.0f)
		{
			PushSay("エレガントな一撃！");
		}
		else if (eff < 1.0f)
		{
			PushSay("こうかは いまひとつのようだ…");
		}
		if (hits > 1)
		{
			PushSay(std::to_string(landed) + "かい あたった！");
		}
		if (sturdy)
		{
			PushSay(AbilityTag(def) + Name(def) + "は こらえた！");
		}
		if (sash)
		{
			PushSay(Name(def) + "は " + HeldItemOf(d.mon)->name + "で もちこたえた！");
			ConsumeHeld(def);
		}
		if (e == MoveEffect::OHKO)
		{
			PushSay("いちげき ひっさつ！");
		}
		if (subDealt > 0)
		{
			PushSay(d.subHp > 0 ? Name(def) + "の みがわりが かわりに うけた！" : Name(def) + "の みがわりは きえてしまった…！");
		}
	}

	// 追加効果（みがわりに あたった ときは、自分に かかわる ものだけ）
	if (subDealt <= 0)
	{
		ApplyEffect(atk, *move, dealt);
	}
	else if (e == MoveEffect::RECOIL || e == MoveEffect::RECHARGE || e == MoveEffect::CLEAR_HAZARD)
	{
		ApplyEffect(atk, *move, subDealt);
	}

	// 持ち物：ひるませる・いばら・いのちがけ
	if (dealt > 0 && d.mon->currentHp > 0 && !d.acted && Rand(1, 100) <= HeldValue(atk, ItemEffect::HOLD_FLINCH)
		&& !HasAbility(def, AbilityEffect::INNER_FOCUS))
	{
		d.flinch = true;
	}
	if (dealt > 0 && move->category == MoveCategory::PHYSICAL && a.mon->currentHp > 0 && HasHeld(def, ItemEffect::HOLD_SPIKY))
	{
		const int hurt = std::max(1, MonsterParty::CalcMaxHp(*a.master, *a.mon) / 6);
		a.mon->currentHp = std::max(0, a.mon->currentHp - hurt);
		PushSay(Name(atk) + "は " + HeldItemOf(d.mon)->name + "で きずついた！");
	}
	if (dealt + subDealt > 0 && slot >= 0 && a.mon->currentHp > 0 && HasHeld(atk, ItemEffect::HOLD_LIFE_ORB))
	{
		const int hurt = std::max(1, MonsterParty::CalcMaxHp(*a.master, *a.mon) / 10);
		a.mon->currentHp = std::max(0, a.mon->currentHp - hurt);
		PushSay(Name(atk) + "は " + HeldItemOf(a.mon)->name + "で いのちが すこし けずられた！");
	}

	// とくせい：ぶつりわざを うけた（せいでんき など）
	if (dealt > 0 && move->category == MoveCategory::PHYSICAL && a.mon->currentHp > 0
		&& a.mon->ailment == StatusAilment::NONE)
	{
		const AbilityData* da = AbilityOf(def);
		if (da != nullptr && da->effect == AbilityEffect::CONTACT_STATUS && Rand(1, 100) <= da->value)
		{
			PushSay(AbilityTag(def) + "あいてに からだの ちからが つたわった！");
			InflictAilment(atk, da->ailment, false);
		}
	}

	// かちほこり：あいてを たおすと こうげきが あがる
	if (d.mon->currentHp <= 0 && a.mon->currentHp > 0 && HasAbility(atk, AbilityEffect::MOXIE))
	{
		PushSay(AbilityTag(atk) + "かちほこって いる！");
		ChangeStatRank(atk, RankStat::ATTACK, std::max(1, AbilityOf(atk)->value));
	}

	// ひんし判定（相手→自分の順）
	if (d.mon->currentHp <= 0)
	{
		PushFaint(def);
	}
	if (a.mon->currentHp <= 0)
	{
		PushFaint(atk);
	}

	// きのみ
	Push([this, def]() { CheckBerry(def); });
	Push([this, atk]() { CheckBerry(atk); });
}

bool BattleScene::StartCharge(int atk, const MoveData& move, int slot)
{
	Combatant& a = side_[atk];
	if (move.effectValue == 0 && move.type == ElementType::LIGHT && weather_ == Weather::SUN)
	{
		return false;		// ひざしが つよいと ひかりの 技は すぐ 出せる
	}
	if (HasHeld(atk, ItemEffect::HOLD_NO_CHARGE))
	{
		PushSay(Name(atk) + "は " + HeldItemOf(a.mon)->name + "で ちからが みなぎった！");
		ConsumeHeld(atk);
		return false;
	}
	a.chargeSlot = slot;
	a.hideKind = std::max(0, std::min(move.effectValue, 4));
	static const char* const TEXT[5] =
	{
		"は ちからを ためている！", "は そらたかく とびあがった！", "は じめんに もぐった！",
		"は みずの なかに もぐった！", "は かげの なかに きえた！",
	};
	PushSay(Name(atk) + TEXT[a.hideKind]);
	return true;
}

bool BattleScene::IsGrounded(int side) const
{
	const Combatant& c = side_[side];
	if (c.master->type1 == ElementType::WIND || c.master->type2 == ElementType::WIND)
	{
		return false;
	}
	const AbilityData* ab = AbilityOf(side);
	return !(ab != nullptr && ab->effect == AbilityEffect::IMMUNE && ab->type == ElementType::SOIL);
}

// 1かいぶんの ダメージ（タイプ相性は eff で わたす。きゅうしょ かどうかが crit に 入る）
int BattleScene::CalcMoveDamage(int atk, const MoveData& move, float eff, bool& crit)
{
	const int def = 1 - atk;
	const Combatant& a = side_[atk];
	const Combatant& d = side_[def];
	const AbilityData* aa = AbilityOf(atk);
	const AbilityData* da = AbilityOf(def);

	// きゅうしょ：ふつう 1/24。きゅうしょに あたりやすい 技・するどいめ で 1/8、りょうほう で 1/2
	int critStage = 0;
	if (move.effect == MoveEffect::HIGH_CRIT)
	{
		critStage++;
	}
	if (aa != nullptr && aa->effect == AbilityEffect::CRIT_UP)
	{
		critStage++;
	}
	if (HasHeld(atk, ItemEffect::HOLD_CRIT))
	{
		critStage++;
	}
	static const int CRIT_DIV[3] = { 24, 8, 2 };
	crit = (Rand(1, CRIT_DIV[std::min(critStage, 2)]) == 1);

	const int level = a.mon->level;
	float power = static_cast<float>(MovePower(atk, move));
	if (aa != nullptr && aa->effect == AbilityEffect::TECHNICIAN && power <= 60.0f)
	{
		power *= 1.0f + aa->value / 100.0f;	// こわざのたつじん
	}

	// 物理技は「攻撃・防御」、特殊技は「特攻・特防」で計算する
	const bool special = (move.category == MoveCategory::SPECIAL);
	float attack = special
		? MonsterParty::CalcSpAttack(*a.master, *a.mon) * RankMul(a.spAtkRank) * HeldStatMul(atk, RankStat::SP_ATTACK)
		: MonsterParty::CalcAttack(*a.master, *a.mon) * RankMul(a.atkRank) * HeldStatMul(atk, RankStat::ATTACK);
	if (!special && aa != nullptr && aa->effect == AbilityEffect::GUTS && a.mon->ailment != StatusAilment::NONE)
	{
		attack *= 1.0f + aa->value / 100.0f;	// たんりょく（やけどでも さがらない）
	}
	else if (!special && a.mon->ailment == StatusAilment::BURN)
	{
		attack *= 0.5f;	// やけどで攻撃半減（物理技だけ）
	}
	float defense = special
		? MonsterParty::CalcSpDefense(*d.master, *d.mon) * RankMul(d.spDefRank) * HeldStatMul(def, RankStat::SP_DEFENSE)
		: MonsterParty::CalcDefense(*d.master, *d.mon) * RankMul(d.defRank) * HeldStatMul(def, RankStat::DEFENSE);
	if (d.mon->ailment == StatusAilment::COLD)
	{
		defense *= COLD_DEFENSE_MUL;	// かぜで防御が下がる
	}
	// 天気で かたくなる：すなあらしの つち・ほうせき は とくぼう、ゆきの こおり は ぼうぎょ
	auto defHas = [&d](ElementType t) { return d.master->type1 == t || d.master->type2 == t; };
	if (weather_ == Weather::SAND && special && (defHas(ElementType::SOIL) || defHas(ElementType::JEWELRY)))
	{
		defense *= 1.5f;
	}
	if (weather_ == Weather::SNOW && !special && defHas(ElementType::ICE))
	{
		defense *= 1.5f;
	}

	float dmg = (2.0f * level / 5.0f + 2.0f) * power * attack / std::max(1.0f, defense) / 50.0f + 2.0f;

	// タイプ一致ボーナス（いっしんどうたい なら 2ばい）
	if (move.type != ElementType::NONE && (move.type == a.master->type1 || move.type == a.master->type2))
	{
		dmg *= (aa != nullptr && aa->effect == AbilityEffect::ADAPTABILITY) ? 2.0f : 1.5f;
	}
	dmg *= eff;
	dmg *= WeatherMoveMul(move.type);

	// とくせい（こうげきがわ）
	if (aa != nullptr && move.type == aa->type)
	{
		const int maxHp = MonsterParty::CalcMaxHp(*a.master, *a.mon);
		if (aa->effect == AbilityEffect::PINCH && a.mon->currentHp * 3 <= maxHp)
		{
			dmg *= 1.0f + aa->value / 100.0f;
		}
		if (aa->effect == AbilityEffect::TYPE_BOOST)
		{
			dmg *= 1.0f + aa->value / 100.0f;
		}
	}
	// とくせい（うけるがわ）
	if (da != nullptr)
	{
		if (da->effect == AbilityEffect::RESIST && move.type == da->type)
		{
			dmg *= 0.5f;
		}
		if (da->effect == AbilityEffect::MULTISCALE && d.mon->currentHp >= MonsterParty::CalcMaxHp(*d.master, *d.mon))
		{
			dmg *= 0.5f;
		}
	}

	// 持ち物：タイプ強化・いのちがけ
	{
		const ItemMasterData* held = HeldItemOf(a.mon);
		if (held != nullptr && ((held->effect == ItemEffect::HOLD_TYPE && held->paramType == move.type)
			|| held->effect == ItemEffect::HOLD_LIFE_ORB))
		{
			dmg *= 1.0f + held->effectValue / 100.0f;
		}
	}
	// 壁（きゅうしょには きかない）
	if (!crit && (special ? field_[def].lightScreen : field_[def].reflect) > 0)
	{
		dmg *= 0.5f;
	}

	if (crit)
	{
		dmg *= 1.5f;
	}
	dmg *= Rand(85, 100) / 100.0f;
	return std::max(1, static_cast<int>(dmg));
}

void BattleScene::ApplyEffect(int atk, const MoveData& move, int dealt)
{
	if (move.effect == MoveEffect::NONE)
	{
		return;
	}

	const int def = 1 - atk;
	Combatant& a = side_[atk];
	Combatant& d = side_[def];

	// 反動：与えたダメージの effectValue %（必ず発動）
	if (move.effect == MoveEffect::RECOIL)
	{
		if (dealt <= 0)
		{
			return;
		}
		int recoil = std::max(1, dealt * move.effectValue / 100);
		recoil = std::min(recoil, a.mon->currentHp);
		a.mon->currentHp -= recoil;
		PushSay(Name(atk) + "は はんどうを うけた！");
		return;
	}

	// かくりつに かかわらない 効果
	switch (move.effect)
	{
	case MoveEffect::MULTI_HIT:
	case MoveEffect::HIGH_CRIT:
	case MoveEffect::PROTECT:
	case MoveEffect::CHARGE:
	case MoveEffect::BREAK_WALL:
	case MoveEffect::OHKO:
	case MoveEffect::FRIENDSHIP:
		return;		// ExecMoveBody・CalcMoveDamage で 処理ずみ

	case MoveEffect::CLEAR_HAZARD:
		if (dealt > 0)
		{
			FieldSide& fs = field_[atk];
			const bool any = (fs.spikes > 0 || fs.toxicSpikes || fs.stones || a.bindTurns > 0);
			fs.spikes = 0;
			fs.toxicSpikes = false;
			fs.stones = false;
			a.bindTurns = 0;
			if (any)
			{
				PushSay(Name(atk) + "は 足もとの わなを ふきとばした！");
			}
		}
		return;

	case MoveEffect::SUBSTITUTE:
	{
		const int cost = MonsterParty::CalcMaxHp(*a.master, *a.mon) / 4;
		if (a.subHp > 0 || cost <= 0 || a.mon->currentHp <= cost)
		{
			PushSay(a.subHp > 0 ? "もう みがわりが いる！" : "みがわりを 出す げんきが ない！");
			return;
		}
		a.mon->currentHp -= cost;
		a.subHp = cost;
		a.bindTurns = 0;
		subImg_[atk] = LoadMonsterImage(atk == ENEMY ? "Data/Image/Battle/substitute_front.png" : "Data/Image/Battle/substitute_back.png");
		PushSay(Name(atk) + "の みがわりが あらわれた！");
		return;
	}

	case MoveEffect::REFLECT:
	case MoveEffect::LIGHT_SCREEN:
	{
		const bool phys = (move.effect == MoveEffect::REFLECT);
		int& turns = phys ? field_[atk].reflect : field_[atk].lightScreen;
		if (turns > 0)
		{
			PushSay("しかし うまく きまらなかった！");
			return;
		}
		turns = std::max(5, HeldValue(atk, ItemEffect::HOLD_LONG_WALL));
		PushSay(std::string(atk == PLAYER ? "みかた" : "あいて") + (phys ? "は ぶつりわざに つよく なった！" : "は とくしゅわざに つよく なった！"));
		return;
	}

	case MoveEffect::SPIKES:
	case MoveEffect::TOXIC_SPIKES:
	case MoveEffect::STONES:
	{
		FieldSide& fs = field_[def];
		const bool full = (move.effect == MoveEffect::SPIKES) ? (fs.spikes >= 3)
			: (move.effect == MoveEffect::TOXIC_SPIKES) ? fs.toxicSpikes : fs.stones;
		if (full)
		{
			PushSay("しかし うまく きまらなかった！");
			return;
		}
		const std::string who = (def == PLAYER) ? "みかたの" : "あいての";
		if (move.effect == MoveEffect::SPIKES)
		{
			fs.spikes++;
			PushSay(who + " 足もとに いばらが ひろがった！");
		}
		else if (move.effect == MoveEffect::TOXIC_SPIKES)
		{
			fs.toxicSpikes = true;
			PushSay(who + " 足もとに どくの とげが ちらばった！");
		}
		else
		{
			fs.stones = true;
			PushSay(who + " まわりに とがった ほうせきが うかんだ！");
		}
		return;
	}

	case MoveEffect::DRAIN:
	{
		if (dealt <= 0 || a.mon->currentHp <= 0)
		{
			return;
		}
		const int maxHp = MonsterParty::CalcMaxHp(*a.master, *a.mon);
		const int heal = std::max(1, dealt * (move.effectValue > 0 ? move.effectValue : 50) / 100);
		if (a.mon->currentHp < maxHp)
		{
			a.mon->currentHp = std::min(maxHp, a.mon->currentHp + heal);
			PushSay(Name(def) + "から たいりょくを すいとった！");
		}
		return;
	}

	case MoveEffect::RECHARGE:
		if (dealt > 0)
		{
			a.recharge = true;	// つぎの ターンは うごけない
		}
		return;

	case MoveEffect::BIND:
		if (dealt > 0 && d.mon->currentHp > 0 && d.bindTurns <= 0)
		{
			d.bindTurns = Rand(4, 5);
			PushSay(Name(def) + "は しめつけられた！");
		}
		return;

	default:
		break;
	}

	// 発動確率（変化技で0なら必ず発動。しあわせのたね なら 2ばい）
	const bool isStatusMove = (move.power <= 0);
	int chance = move.effectChance;
	if (isStatusMove && chance <= 0)
	{
		chance = 100;
	}
	if (!isStatusMove && HasAbility(atk, AbilityEffect::SERENE))
	{
		chance = std::min(100, chance * 2);
	}
	if (Rand(1, 100) > chance)
	{
		if (isStatusMove)
		{
			PushSay("しかし うまく きまらなかった！");
		}
		return;
	}

	const int value = std::max(1, move.effectValue);

	switch (move.effect)
	{
	case MoveEffect::POISON:
		InflictAilment(def, StatusAilment::POISON, isStatusMove);
		break;

	case MoveEffect::PARALYSIS:
		InflictAilment(def, StatusAilment::PARALYSIS, isStatusMove);
		break;

	case MoveEffect::SLEEP:
		InflictAilment(def, StatusAilment::SLEEP, isStatusMove);
		break;

	case MoveEffect::BURN:
		InflictAilment(def, StatusAilment::BURN, isStatusMove);
		break;

	case MoveEffect::DREAM:
		InflictAilment(def, StatusAilment::DREAM, isStatusMove);
		break;

	case MoveEffect::COLD:
		InflictAilment(def, StatusAilment::COLD, isStatusMove);
		break;

	case MoveEffect::FLINCH:
	case MoveEffect::FAKE_OUT:
		// ひるみ：あいてが まだ 行動していない ときだけ きく
		if (d.mon->currentHp > 0 && !d.acted && !HasAbility(def, AbilityEffect::INNER_FOCUS))
		{
			d.flinch = true;
		}
		break;

	case MoveEffect::WEATHER:
	{
		const Weather w = static_cast<Weather>(std::max(1, std::min(move.effectValue, 4)));
		if (weather_ == w)
		{
			PushSay("しかし うまく きまらなかった！");
		}
		else
		{
			SetWeather(w, std::max(5, HeldValue(atk, ItemEffect::HOLD_LONG_WEATHER)), true);
		}
		break;
	}

	case MoveEffect::ATK_SPD_UP:
		ChangeStatRank(atk, RankStat::ATTACK, value);
		ChangeStatRank(atk, RankStat::SPEED, value);
		break;

	case MoveEffect::ATK_DEF_UP:
		ChangeStatRank(atk, RankStat::ATTACK, value);
		ChangeStatRank(atk, RankStat::DEFENSE, value);
		break;

	case MoveEffect::SPATK_SPDEF_UP:
		ChangeStatRank(atk, RankStat::SP_ATTACK, value);
		ChangeStatRank(atk, RankStat::SP_DEFENSE, value);
		break;

	case MoveEffect::ACC_UP:
		ChangeStatRank(atk, RankStat::ACCURACY, value);
		break;

	case MoveEffect::EVA_UP:
		ChangeStatRank(atk, RankStat::EVASION, value);
		break;

	case MoveEffect::ACC_DOWN:
	case MoveEffect::EVA_DOWN:
		if (d.mon->currentHp > 0)
		{
			ChangeStatRank(def, move.effect == MoveEffect::ACC_DOWN ? RankStat::ACCURACY : RankStat::EVASION, -value, true);
		}
		break;

	case MoveEffect::ATK_DOWN:
		if (d.mon->currentHp > 0)
		{
			ChangeStatRank(def, RankStat::ATTACK, -value, true);
		}
		break;

	case MoveEffect::DEF_UP:
		ChangeStatRank(atk, RankStat::DEFENSE, value);
		break;

	case MoveEffect::SPD_UP:
		ChangeStatRank(atk, RankStat::SPEED, value);
		break;

	case MoveEffect::SPD_DOWN:
		if (d.mon->currentHp > 0)
		{
			ChangeStatRank(def, RankStat::SPEED, -value, true);
		}
		break;

	case MoveEffect::SPATK_UP:
		ChangeStatRank(atk, RankStat::SP_ATTACK, value);
		break;

	case MoveEffect::SPDEF_UP:
		ChangeStatRank(atk, RankStat::SP_DEFENSE, value);
		break;

	case MoveEffect::SPATK_DOWN:
		if (d.mon->currentHp > 0)
		{
			ChangeStatRank(def, RankStat::SP_ATTACK, -value, true);
		}
		break;

	case MoveEffect::SPDEF_DOWN:
		if (d.mon->currentHp > 0)
		{
			ChangeStatRank(def, RankStat::SP_DEFENSE, -value, true);
		}
		break;

	case MoveEffect::ATK_UP:
		ChangeRank(atk, true, value);
		break;

	case MoveEffect::DEF_DOWN:
		if (d.mon->currentHp > 0)
		{
			ChangeStatRank(def, RankStat::DEFENSE, -value, true);
		}
		break;

	case MoveEffect::HEAL:
	{
		const int maxHp = MonsterParty::CalcMaxHp(*a.master, *a.mon);
		const int amount = (move.effectValue > 0) ? move.effectValue : maxHp / 2;
		const int before = a.mon->currentHp;
		a.mon->currentHp = std::min(maxHp, a.mon->currentHp + amount);
		if (a.mon->currentHp == before)
		{
			PushSay(Name(atk) + "の HPは まんたんだ！");
		}
		else
		{
			PushSay(Name(atk) + "は たいりょくを かいふくした！");
		}
		break;
	}

	default:
		break;
	}
}

void BattleScene::ChangeRank(int side, bool isAttack, int delta)
{
	ChangeStatRank(side, isAttack ? RankStat::ATTACK : RankStat::DEFENSE, delta);
}

void BattleScene::ChangeStatRank(int side, RankStat stat, int delta, bool byFoe)
{
	Combatant& c = side_[side];
	// おじょうさまのほこり：あいてに のうりょくを さげられない
	if (byFoe && delta < 0 && HasAbility(side, AbilityEffect::CLEAR_BODY))
	{
		PushSay(AbilityTag(side) + "のうりょくは さがらない！");
		return;
	}
	int* rankPtr = &c.atkRank;
	std::string statName = "こうげき";
	if (stat == RankStat::DEFENSE) { rankPtr = &c.defRank; statName = "ぼうぎょ"; }
	if (stat == RankStat::SPEED) { rankPtr = &c.spdRank; statName = "すばやさ"; }
	if (stat == RankStat::SP_ATTACK) { rankPtr = &c.spAtkRank; statName = "とくこう"; }
	if (stat == RankStat::SP_DEFENSE) { rankPtr = &c.spDefRank; statName = "とくぼう"; }
	if (stat == RankStat::ACCURACY) { rankPtr = &c.accRank; statName = "めいちゅう"; }
	if (stat == RankStat::EVASION) { rankPtr = &c.evaRank; statName = "かいひ"; }

	int& rank = *rankPtr;
	const int before = rank;
	rank = std::max(-RANK_MAX, std::min(rank + delta, RANK_MAX));

	if (rank == before)
	{
		PushSay(Name(side) + "の " + statName + "は もう " + (delta > 0 ? "あがらない！" : "さがらない！"));
		return;
	}
	PushSayFx(Name(side) + "の " + statName + "が "
		+ (std::abs(delta) >= 2 ? "ぐーんと " : "") + (delta > 0 ? "あがった！" : "さがった！"),
		side, StatFxId(stat, delta > 0),
		delta > 0 ? (delta >= 2 ? SoundID::SE_STAT_UP2 : SoundID::SE_STAT_UP) : (delta <= -2 ? SoundID::SE_STAT_DOWN2 : SoundID::SE_STAT_DOWN));
}

bool BattleScene::InflictAilment(int side, StatusAilment ailment, bool showFail)
{
	Combatant& c = side_[side];
	if (c.mon->currentHp <= 0)
	{
		return false;
	}

	// すでに状態異常、またはタイプで防げる（炎はやけど・毒はどく・氷はかぜにならない）
	auto hasType = [&c](ElementType t) { return c.master->type1 == t || c.master->type2 == t; };
	const bool immune =
		(ailment == StatusAilment::BURN && hasType(ElementType::FIRE)) ||
		(ailment == StatusAilment::POISON && hasType(ElementType::POISON)) ||
		(ailment == StatusAilment::COLD && hasType(ElementType::ICE));
	// とくせいで ならない（ねむらず など）
	const AbilityData* ab = AbilityOf(side);
	if (ab != nullptr && ab->effect == AbilityEffect::STATUS_IMMUNE && ab->ailment == ailment
		&& c.mon->ailment == StatusAilment::NONE)
	{
		if (showFail)
		{
			PushSay(AbilityTag(side) + Name(side) + "には きかない！");
		}
		return false;
	}
	if (c.mon->ailment != StatusAilment::NONE || immune)
	{
		if (showFail)
		{
			PushSay("しかし うまく きまらなかった！");
		}
		return false;
	}

	c.mon->ailment = ailment;
	const int fxId = AilmentFxId(ailment);	// メッセージと いっしょに 流す エフェクト
	const SoundID se = AilmentSe(ailment);
	switch (ailment)
	{
	case StatusAilment::POISON:		PushSayFx(Name(side) + "は どくを あびた！", side, fxId, se); break;
	case StatusAilment::PARALYSIS:	PushSayFx(Name(side) + "は まひして わざが でにくくなった！", side, fxId, se); break;
	case StatusAilment::SLEEP:		c.sleepTurns = 0; PushSayFx(Name(side) + "は ねむってしまった！", side, fxId, se); break;
	case StatusAilment::BURN:		PushSayFx(Name(side) + "は やけどを おった！", side, fxId, se); break;
	case StatusAilment::DREAM:		c.dreamTurns = 0; PushSayFx(Name(side) + "は ゆめの なかへ さそわれた！", side, fxId, se); break;
	case StatusAilment::COLD:		PushSayFx(Name(side) + "は かぜを ひいてしまった！", side, fxId, se); break;
	default: break;
	}
	TryHeldCure(side);		// 持ち物で すぐ治ることがある
	return true;
}

void BattleScene::EndOfTurnDamage(int side)
{
	if (result_ != Result::NONE)
	{
		return;
	}
	Combatant& c = side_[side];
	if (c.mon->currentHp <= 0)
	{
		return;
	}

	int div = 0;
	std::string text;
	if (c.mon->ailment == StatusAilment::POISON)
	{
		div = 8;
		text = "は どくの ダメージを うけている！";
	}
	else if (c.mon->ailment == StatusAilment::BURN)
	{
		div = 16;
		text = "は やけどの ダメージを うけている！";
	}
	if (div == 0)
	{
		return;
	}

	const int maxHp = MonsterParty::CalcMaxHp(*c.master, *c.mon);
	const int dmg = std::min(std::max(1, maxHp / div), c.mon->currentHp);
	c.mon->currentHp -= dmg;
	StartFx(side, AilmentFxId(c.mon->ailment), true);	// どく・やけどの エフェクト
	AudioManager::GetInstance()->PlaySE(AilmentSe(c.mon->ailment));
	Say(Name(side) + text);
	if (c.mon->currentHp <= 0)
	{
		PushFaint(side);
	}
}

void BattleScene::OnFaint(int side)
{
	Say(Name(side) + "は たおれた！");
	AudioManager::GetInstance()->PlaySE(SoundID::SE_FAINT);
	AudioManager::GetInstance()->PlayCry(side_[side].master->crySoundPath, true);
	side_[side].chargeSlot = -1;
	side_[side].hideKind = 0;
	side_[side].subHp = 0;
	if (side == PLAYER && !online_)		// 通信対戦では かえない（あいての 計算と ずれる ため）
	{
		MonsterParty::AddFriendship(*side_[PLAYER].mon, -1);	// たおれると すこし なつき度が さがる
	}
	else if (trainer_ != nullptr && enemyIndex_ < static_cast<int>(enemyParty_.size()))
	{
		enemyParty_[enemyIndex_] = enemy_;		// たおれた ことを 手持ちに きろくする
	}

	// 通信対戦：経験値は なし。交代と かちまけは ターンの おわり（FinishOnline）で 2人 そろって きめる
	if (online_)
	{
		return;
	}

	if (side == ENEMY)
	{
		// トレーナー戦では、経験値が増える（第3引数＝トレーナー戦かどうか）
		const int exp = MonsterGrowth::CalcGainExp(*side_[ENEMY].master, side_[ENEMY].mon->level, trainer_ != nullptr);
		const std::array<int, STAT_COUNT> evs = side_[ENEMY].master->evYield;	// 倒した モンスターの 努力値

		// トレーナーに次のモンスターがいるなら、経験値のあとに次を出す
		if (trainer_ != nullptr && result_ == Result::NONE && HasNextEnemy())
		{
			Push([this, exp, evs]() { GainPartyExp(exp, evs); });
			Push([this]() { AskShift(); });		// いれかえ ルールなら「いれかえますか？」
			Push([this]() { SendNextEnemy(); });
			return;
		}

		if (result_ == Result::NONE)
		{
			result_ = Result::WIN;
			AudioManager::GetInstance()->PlayBGM(SoundID::BGM_VICTORY);
		}
		Push([this, exp, evs]() { GainPartyExp(exp, evs); });
		if (trainer_ != nullptr)
		{
			Push([this]() { OnTrainerDefeated(); });
		}
		return;
	}

	if (result_ != Result::NONE)
	{
		return;
	}
	if (party_->HasAlive())
	{
		needSwitch_ = true;
	}
	else
	{
		result_ = Result::LOSE;
		PushSay("めのまえが まっくらになった…");
	}
}

// 戦闘に出た個体は満額、出ていない個体は2/3。ひんしの個体はもらえない。
// 1匹ごとにステップを積むので、メッセージは1匹ずつ順に出る。
void BattleScene::GainPartyExp(int amount, const std::array<int, STAT_COUNT>& evs)
{
	for (int i = 0; i < party_->GetCount(); i++)
	{
		const bool joined = (i < static_cast<int>(participated_.size())) && participated_[i];

		// 努力値は 戦いに 出て、たおれていない 個体だけ もらえる（メッセージは 出さない）
		MonsterInstance* m = party_->Get(i);
		if (joined && m != nullptr && m->currentHp > 0)
		{
			MonsterParty::AddEvs(*data_, *m, evs);
		}

		const int gain = joined ? amount : std::max(1, amount * 2 / 3);
		Push([this, i, gain]() { GainMonsterExp(i, gain); });
	}
}

void BattleScene::GainMonsterExp(int partyIndex, int amount)
{
	MonsterInstance* p = party_->Get(partyIndex);
	if (p == nullptr || p->currentHp <= 0)
	{
		return;
	}

	// 持ち物で経験値アップ（HOLD_EXP）
	const ItemMasterData* held = HeldItemOf(p);
	if (held != nullptr && held->effect == ItemEffect::HOLD_EXP)
	{
		amount = amount * (100 + held->effectValue) / 100;
	}

	const GrowthResult r = MonsterGrowth::GainExp(*data_, *p, amount);
	if (r.gainedExp <= 0)
	{
		return;	// 最大レベル
	}
	Say(p->nickname + "は " + std::to_string(r.gainedExp) + " けいけんちを もらった！");

	if (r.newLevel > r.oldLevel)
	{
		{
			const std::string text = p->nickname + "は レベル" + std::to_string(r.newLevel) + "に あがった！";
			Push([this, text]() { AudioManager::GetInstance()->PlaySE(SoundID::SE_LEVELUP); Say(text); });
		}
		// レベルアップで なつき度が あがる（なつくほど あがりにくい）
		{
			int up = (p->friendship < 100) ? 5 : (p->friendship < 200 ? 4 : 3);
			if (held != nullptr && held->effect == ItemEffect::HOLD_FRIEND)
			{
				up += std::max(1, up * held->effectValue / 100);
			}
			MonsterParty::AddFriendship(*p, up * (r.newLevel - r.oldLevel));
		}
		CheckEvolution(*p, r.newLevel);	// 実際の進化はバトル終了後（ENDでEnterを押したあと）
	}
	for (int moveId : r.learnedMoves)
	{
		const MoveData* m = data_->GetMove(moveId);
		if (m != nullptr)
		{
			PushSay(p->nickname + "は " + m->name + "を おぼえた！");
		}
	}
	for (int moveId : r.pendingMoves)
	{
		learnQueue_.push_back(moveId);
		learnMons_.push_back(p);
		// レベルアップの メッセージの すぐあとで 技を えらばせる（トレーナーが つぎの モンスターを 出す まえ）
		Push([this]() { BeginLearnPrompt(); });
	}
}

void BattleScene::BeginLearnPrompt(void)
{
	if (learnQueue_.empty())
	{
		return;		// もう えらび おわっている（なにも 言わずに つぎの ステップへ）
	}
	phase_ = Phase::LEARN_SELECT;
	cursor_ = 0;
	learnConfirm_ = false;
	learnConfirmCursor_ = 1;
	learnGuardFrames_ = LEARN_GUARD_FRAMES;	// メッセージ送りの 連打で、すぐに 技を えらんで しまわない ように
	said_ = true;	// ここで ステップの 実行を 止める（えらび おわったら のこりの ステップを つづける）
}

// レベルアップで進化できるか調べる（アイテム進化は戦闘では扱わない）
// 条件を満たす進化先が複数あれば、すべて候補として持ち、あとで選ばせる。
void BattleScene::CheckEvolution(MonsterInstance& mon, int level)
{
	const MonsterMasterData* master = data_->GetMonster(mon.monsterId);
	if (master == nullptr)
	{
		return;
	}

	EvolveEntry entry;
	for (const Evolution& e : master->evolutions)
	{
		if (e.level > level || !MonsterGrowth::CanEvolveByLevel(e, mon))		// レベル・なつき度
		{
			continue;
		}
		if (data_->GetMonster(e.toId) == nullptr)
		{
			continue;
		}
		if (std::find(entry.candidates.begin(), entry.candidates.end(), e.toId) != entry.candidates.end())
		{
			continue;	// 同じ進化先の重複は無視
		}
		entry.candidates.push_back(e.toId);
	}

	if (entry.candidates.empty())
	{
		return;
	}
	entry.mon = &mon;
	entry.toId = entry.candidates.front();
	evolveQueue_.push_back(entry);
}

bool BattleScene::StartNextEvolve(void)
{
	while (!evolveQueue_.empty())
	{
		if (StartEvolve())
		{
			return true;
		}
	}
	return false;
}

bool BattleScene::StartEvolve(void)
{
	evolveCur_ = evolveQueue_.front();
	evolveQueue_.pop_front();

	if (evolveCur_.mon == nullptr || evolveCur_.candidates.empty())
	{
		return false;
	}
	const MonsterMasterData* oldMaster = data_->GetMonster(evolveCur_.mon->monsterId);
	if (oldMaster == nullptr)
	{
		return false;
	}

	evolveOldImg_ = LoadMonsterImage(MonsterData::PictureOf(oldMaster->frontPath, *evolveCur_.mon));	// 進化画面は正面画像

	// 候補の正面画像を先に読んでおく（選択画面と演出で使う）
	evolveCandImgs_.clear();
	for (int id : evolveCur_.candidates)
	{
		evolveCandImgs_.push_back(LoadMonsterImage(MonsterData::PictureOf(data_->GetMonster(id)->frontPath, *evolveCur_.mon)));
	}

	// 候補が1つならそれで確定、複数なら選択後に上書きされる
	evolveCur_.toId = evolveCur_.candidates.front();
	evolveNewImg_ = evolveCandImgs_.front();

	evolved_ = false;
	evolveShowNew_ = false;
	evolveState_ = EvolveState::INTRO;

	phase_ = Phase::MESSAGE;
	Say("おや…？ " + evolveCur_.mon->nickname + "の ようすが…！");
	return true;
}

void BattleScene::BeginEvolveAnim(void)
{
	evolveState_ = EvolveState::ANIM;
	evolveTimer_ = 0;
	evolveFlip_ = 22;
	evolveShowNew_ = false;
	phase_ = Phase::EVOLVING;
}

// 次のレベルアップでまた進化できる
void BattleScene::CancelEvolve(void)
{
	evolved_ = false;
	evolveState_ = EvolveState::RESULT;
	steps_.clear();
	insertIdx_ = 0;
	PushSay("あれ…？ " + evolveCur_.mon->nickname + "の へんかが とまった！");
	StartMessages();
}

// 進化後の種族が「今のレベルちょうど」で覚える技を習得させる。
// 空き枠があればそのまま覚え、埋まっていれば忘れる技の選択（learnQueue_）に回す。
void BattleScene::LearnEvolutionMoves(MonsterInstance& mon)
{
	const MonsterMasterData* master = data_->GetMonster(mon.monsterId);
	if (master == nullptr)
	{
		return;
	}

	for (const LearnEntry& e : master->learnset)
	{
		if (e.level != mon.level)
		{
			continue;
		}
		const MoveData* move = data_->GetMove(e.moveId);
		if (move == nullptr)
		{
			continue;
		}

		// すでに覚えている／覚える予定の技は飛ばす
		bool known = std::find(learnQueue_.begin(), learnQueue_.end(), e.moveId) != learnQueue_.end();
		for (const MoveSlot& slot : mon.moves)
		{
			if (slot.moveId == e.moveId)
			{
				known = true;
			}
		}
		if (known)
		{
			continue;
		}

		MoveSlot* freeSlot = nullptr;
		for (MoveSlot& slot : mon.moves)
		{
			if (slot.moveId == MonsterParty::MOVE_NONE)
			{
				freeSlot = &slot;
				break;
			}
		}

		if (freeSlot != nullptr)
		{
			freeSlot->moveId = e.moveId;
			freeSlot->currentPp = move->pp;
			PushSay(mon.nickname + "は " + move->name + "を おぼえた！");
		}
		else
		{
			learnQueue_.push_back(e.moveId);
			learnMons_.push_back(&mon);
		}
	}
}

void BattleScene::ApplyEvolution(MonsterInstance& mon, int toId)
{
	const MonsterMasterData* oldMaster = data_->GetMonster(mon.monsterId);
	const MonsterMasterData* newMaster = data_->GetMonster(toId);
	if (oldMaster == nullptr || newMaster == nullptr)
	{
		return;
	}

	const int oldMaxHp = MonsterParty::CalcMaxHp(*oldMaster, mon);
	const int newMaxHp = MonsterParty::CalcMaxHp(*newMaster, mon);

	// ニックネームを付けていなければ、新しい種族名に変わる
	if (mon.nickname == oldMaster->name)
	{
		mon.nickname = newMaster->name;
	}
	mon.monsterId = toId;

	// 最大HPが増えた分だけ現在HPも増える（戦えるまま進化するので最低1は残す）
	mon.currentHp = std::max(1, std::min(mon.currentHp + (newMaxHp - oldMaxHp), newMaxHp));

	// 成長率が変わっても、今のレベルの最低経験値を下回らないようにする
	mon.exp = std::max(mon.exp, MonsterGrowth::GetExpForLevel(newMaster->growthRate, mon.level));

	// 戦闘中の表示も進化後に合わせる
	for (auto& c : side_)
	{
		if (c.mon == &mon)
		{
			c.master = newMaster;
			c.image = LoadMonsterImage(MonsterData::PictureOf(newMaster->backPath, mon));	// 戦闘中の味方は背面画像
		}
	}
}

void BattleScene::SwitchPlayer(int partyIndex)
{
	activeIndex_ = partyIndex;
	SetCombatant(PLAYER, party_->Get(partyIndex));
	MarkParticipant(partyIndex);
	Say("ゆけっ！ " + side_[PLAYER].mon->nickname + "！");
	StartSendOut(PLAYER);
	Push([this]() { OnEnterField(PLAYER); });
}

void BattleScene::MarkParticipant(int partyIndex)
{
	if (partyIndex < 0)
	{
		return;
	}
	if (static_cast<int>(participated_.size()) <= partyIndex)
	{
		participated_.resize(partyIndex + 1, false);
	}
	participated_[partyIndex] = true;
}

void BattleScene::ResetParticipants(void)
{
	participated_.assign(party_->GetCount(), false);
	MarkParticipant(activeIndex_);
}

void BattleScene::SetCombatant(int side, MonsterInstance* mon)
{
	Combatant& c = side_[side];
	c = Combatant{};
	c.mon = mon;
	c.master = data_->GetMonster(mon->monsterId);
	c.dispHp = static_cast<float>(mon->currentHp);
	if (side == PLAYER)
	{
		moneyBonus_ = std::max(moneyBonus_, HeldValue(PLAYER, ItemEffect::HOLD_MONEY));	// 1どでも 出たら 賞金が ふえる
	}

	// 相手が出てきたら図鑑に「見つけた」と記録する
	if (side == ENEMY && dex_ != nullptr)
	{
		dex_->MarkSeen(mon->monsterId);
	}

	// 敵は正面、味方は背面の画像を使う
	if (c.master != nullptr)
	{
		c.image = LoadMonsterImage(MonsterData::PictureOf(side == ENEMY ? c.master->frontPath : c.master->backPath, *mon));
	}
}

// シートを1コマずつに分割して読み込む。同じIDはキャッシュを返す。失敗したらnullptr
const std::vector<int>* BattleScene::LoadAnimFrames(const MoveAnimData& anim)
{
	auto it = animFrames_.find(anim.id);
	if (it != animFrames_.end())
	{
		return it->second.empty() ? nullptr : &it->second;
	}

	std::vector<int> handles(anim.frameCount, -1);
	const int rows = (anim.frameCount + anim.columns - 1) / anim.columns;
	if (LoadDivGraph(anim.imagePath.c_str(), anim.frameCount, anim.columns, rows,
		anim.frameW, anim.frameH, handles.data()) == -1)
	{
		handles.clear();	// 読み込み失敗：エフェクトなしで進める
	}

	std::vector<int>& slot = animFrames_[anim.id];
	slot = std::move(handles);
	return slot.empty() ? nullptr : &slot;
}

void BattleScene::StartMoveAnim(const MoveData& move, int atk)
{
	moveAnim_ = {};
	lastMoveAnimId_ = 0;
	hitSe_ = SoundID::NONE;
	const int seId = std::max(0, move.id);	// わるあがき（-1）は 0.ogg

	// オプションで「技の エフェクト：みない」なら、演出を とばす（ダメージや効果は そのまま）
	if (!GameConfig::GetInstance().IsMoveEffectOn())
	{
		AudioManager::GetInstance()->PlayMoveSe(seId);	// 音だけは 鳴らす
		return;
	}

	// 相手が使うときは、相手用のエフェクトがあればそちらを使う（なければ自分用で代用）
	const int animId = (atk == ENEMY && move.enemyAnimId > 0) ? move.enemyAnimId : move.animId;
	const MoveAnimData* anim = (animId > 0) ? data_->GetMoveAnim(animId) : nullptr;
	if (anim == nullptr && move.animId > 0)
	{
		anim = data_->GetMoveAnim(move.animId);
	}
	const std::vector<int>* frames = (anim != nullptr) ? LoadAnimFrames(*anim) : nullptr;
	if (frames == nullptr)
	{
		anim = nullptr;	// 画像が読めないときは、画像エフェクトなしで進める
	}

	// 前に出るのは攻撃技だけ（変化技は出ない）
	const bool lunge = (move.power > 0);
	if (!lunge && anim == nullptr)
	{
		AudioManager::GetInstance()->PlayMoveSe(seId);
		return;	// 何も演出しない
	}

	moveAnim_.active = true;
	moveAnim_.stage = MoveAnimStage::LUNGE;
	moveAnim_.anim = anim;
	lastMoveAnimId_ = (anim != nullptr) ? anim->id : 0;	// おなじ エフェクトを 能力変化で もう一度 流さない
	moveAnim_.frames = frames;
	moveAnim_.attacker = atk;
	moveAnim_.side = (anim != nullptr && anim->pos == AnimPos::USER) ? atk : 1 - atk;
	moveAnim_.lunge = lunge;
	moveAnim_.hit = false;
	moveAnim_.timer = 0;
	moveAnim_.moveId = seId;
	if (!lunge)
	{
		AudioManager::GetInstance()->PlayMoveSe(seId);	// 前に 出ない 技は すぐ エフェクトが はじまる
		moveAnim_.moveId = -1;
	}
}

void BattleScene::PlayHitSe(void)
{
	if (hitSe_ != SoundID::NONE)
	{
		AudioManager::GetInstance()->PlaySE(hitSe_);
		hitSe_ = SoundID::NONE;
	}
}

int BattleScene::MoveAnimStageFrames(void) const
{
	switch (moveAnim_.stage)
	{
	case MoveAnimStage::LUNGE:
		return moveAnim_.lunge ? MOVE_LUNGE_FRAMES : 0;
	case MoveAnimStage::EFFECT:
		if (moveAnim_.anim == nullptr)
		{
			return 0;
		}
		return moveAnim_.anim->frameCount * moveAnim_.anim->frameTime * moveAnim_.anim->loops;
	case MoveAnimStage::HIT:
		return moveAnim_.hit ? MOVE_HIT_FRAMES : 0;
	case MoveAnimStage::RETURN:
		return moveAnim_.lunge ? MOVE_LUNGE_FRAMES : 0;
	}
	return 0;
}

void BattleScene::UpdateMoveAnim(void)
{
	if (!moveAnim_.active)
	{
		// 「技の エフェクト：みない」の とき：技の 音から 少し おくらせて あたった 音
		if (hitSe_ != SoundID::NONE && --hitSeWait_ <= 0)
		{
			PlayHitSe();
		}
		return;
	}

	moveAnim_.timer++;

	// 今のステージが終わったら次へ（長さ0のステージは飛ばす）
	while (moveAnim_.timer >= MoveAnimStageFrames())
	{
		moveAnim_.timer = 0;
		switch (moveAnim_.stage)
		{
		case MoveAnimStage::LUNGE:
			moveAnim_.stage = MoveAnimStage::EFFECT;
			if (moveAnim_.moveId >= 0)
			{
				AudioManager::GetInstance()->PlayMoveSe(moveAnim_.moveId);
				moveAnim_.moveId = -1;
			}
			break;
		case MoveAnimStage::EFFECT:
			moveAnim_.stage = MoveAnimStage::HIT;
			PlayHitSe();
			break;
		case MoveAnimStage::HIT:
			moveAnim_.stage = MoveAnimStage::RETURN;
			break;
		case MoveAnimStage::RETURN:
			moveAnim_ = {};	// 演出おわり
			return;
		}
	}
}

// モンスター画像のずれと、赤い点滅（技の演出中だけ値が入る）
void BattleScene::GetMonsterAnimOffset(int side, int& ox, int& oy, bool& red) const
{
	ox = 0;
	oy = 0;
	red = false;
	if (!moveAnim_.active)
	{
		return;
	}

	// 技を使った側：前に出て、演出が終わったら戻る（味方は右上へ、敵は左下へ）
	if (side == moveAnim_.attacker && moveAnim_.lunge)
	{
		float rate = 1.0f;
		if (moveAnim_.stage == MoveAnimStage::LUNGE)
		{
			const float t = static_cast<float>(moveAnim_.timer) / MOVE_LUNGE_FRAMES;
			rate = 1.0f - (1.0f - t) * (1.0f - t);	// 出だしが速く、最後にゆっくり止まる
		}
		else if (moveAnim_.stage == MoveAnimStage::RETURN)
		{
			rate = 1.0f - static_cast<float>(moveAnim_.timer) / MOVE_LUNGE_FRAMES;
		}
		const int dir = (side == PLAYER) ? 1 : -1;
		ox = static_cast<int>(SX(30) * dir * rate);
		oy = static_cast<int>(-SY(20) * dir * rate);
	}

	// 技を受けた側：赤く点滅して、左右に揺れる（だんだん小さくなる）
	if (side != moveAnim_.attacker && moveAnim_.stage == MoveAnimStage::HIT && moveAnim_.hit)
	{
		const int t = moveAnim_.timer;
		const float decay = 1.0f - static_cast<float>(t) / MOVE_HIT_FRAMES;
		ox += static_cast<int>(std::sin(t * 1.3f) * SX(10) * decay);
		red = ((t / 4) % 2 == 0);
	}
}

void BattleScene::DrawMoveAnim(void) const
{
	// 画像エフェクトを描くのは、エフェクトのステージの間だけ
	if (!moveAnim_.active || moveAnim_.stage != MoveAnimStage::EFFECT || moveAnim_.anim == nullptr)
	{
		return;
	}
	const MoveAnimData& a = *moveAnim_.anim;
	const int index = (moveAnim_.timer / a.frameTime) % static_cast<int>(moveAnim_.frames->size());

	// 表示位置（モンスター画像の中心。Drawの配置を変えたらここも合わせる）
	int x = SX(320);
	int y = SY(180);
	if (a.pos != AnimPos::CENTER)
	{
		if (moveAnim_.side == ENEMY)
		{
			x = SX(480);
			y = SY(120);
		}
		else
		{
			x = SX(170);
			y = SY(250);
		}
	}

	const double scale = a.scalePercent / 100.0 * screenH_ / BASE_H;
	if (a.additive)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
	}
	DrawRotaGraph(x, y, scale, 0.0, (*moveAnim_.frames)[index], TRUE);
	if (a.additive)
	{
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

int BattleScene::LoadMonsterImage(const std::string& path)
{
	if (path.empty())
	{
		return -1;
	}

	auto it = images_.find(path);
	if (it != images_.end())
	{
		return it->second;
	}

	int handle = LoadGraph(path.c_str());	// 失敗すると-1（その場合は描画をスキップする）
	images_[path] = handle;
	return handle;
}

// Trainer.csv の画像指定から、立ち絵に使う1枚（下向き・立ち）を読み込む
//   フォルダ指定（末尾が / ）… Idle.png
//   ken.png@3x4 … 2行目（下向き）の先頭コマ / ken.png@4 … 左から2番目（下向き）
//   上|下|左|右 … 「下」の画像（@N なら先頭コマ） / ken.png … その1枚
int BattleScene::LoadTrainerPortrait(const std::string& spec)
{
	if (spec.empty())
	{
		return -1;
	}

	const std::string key = "trainer:" + spec;
	auto it = images_.find(key);
	if (it != images_.end())
	{
		return it->second;
	}

	int result = -1;

	// フォルダ指定
	if (spec.back() == '/' || spec.back() == '\\')
	{
		result = LoadGraph((spec + "Idle.png").c_str());
		images_[key] = result;
		return result;
	}

	// 向きごと指定のときは「下」（2番目）だけを使う
	std::string one = spec;
	const size_t bar = spec.find('|');
	if (bar != std::string::npos)
	{
		const size_t next = spec.find('|', bar + 1);
		one = spec.substr(bar + 1, (next == std::string::npos) ? std::string::npos : next - bar - 1);
		if (one.empty())
		{
			images_[key] = -1;
			return -1;
		}
	}

	// 末尾の @3x4 / @4 / @3 を読む
	std::string path = one;
	int cols = 1;
	int rows = 0;
	const size_t at = one.rfind('@');
	if (at != std::string::npos)
	{
		path = one.substr(0, at);
		const std::string suffix = one.substr(at + 1);
		const size_t x = suffix.find('x');
		cols = std::max(1, std::atoi(suffix.substr(0, x).c_str()));
		rows = (x == std::string::npos) ? 0 : std::atoi(suffix.substr(x + 1).c_str());
	}

	if (cols == 1 && rows == 0)
	{
		result = LoadGraph(path.c_str());	// 1枚だけ
	}
	else
	{
		// 分割して、使う1コマだけ残す（ほかのハンドルは消す）
		const int rowCount = (rows > 0) ? rows : 1;
		const int whole = LoadGraph(path.c_str());
		if (whole != -1)
		{
			int w = 0, h = 0;
			GetGraphSize(whole, &w, &h);
			DeleteGraph(whole);

			std::vector<int> handles(static_cast<size_t>(cols) * rowCount, -1);
			if (w >= cols && h >= rowCount
				&& LoadDivGraph(path.c_str(), cols * rowCount, cols, rowCount, w / cols, h / rowCount, handles.data()) != -1)
			{
				// 3x4 … 下向きは2行目の先頭。@4 … 左から2番目。
				const size_t use = (rows == 4) ? static_cast<size_t>(1) * cols : (cols == 4 ? 1 : 0);
				result = handles[use];
				for (size_t i = 0; i < handles.size(); i++)
				{
					if (i != use && handles[i] != -1)
					{
						DeleteGraph(handles[i]);
					}
				}
			}
		}
	}

	images_[key] = result;
	return result;
}

// トレーナーの立ち絵を、相手モンスターの位置に描く（ドット絵なのでにじませず拡大する）
void BattleScene::DrawTrainerPortrait(void) const
{
	if (!showTrainer_ || trainerImg_ == -1)
	{
		return;
	}

	int cx = 0, bottom = 0, size = 0;
	GetMonsterLayout(ENEMY, cx, bottom, size);

	const int prevMode = GetDrawMode();	// 元の設定に戻せるように覚えておく
	SetDrawMode(DX_DRAWMODE_NEAREST);
	DrawImageFit(trainerImg_, cx, bottom, size);
	SetDrawMode(prevMode);
}

// =============================================================
// 入力
// =============================================================

void BattleScene::MoveCursor(int count)
{
	if (count <= 0)
	{
		return;
	}
	auto* input = InputManager::GetInstance();
	if (IsUpRep(input))
	{
		cursor_ = (cursor_ + count - 1) % count;
	}
	if (IsDownRep(input))
	{
		cursor_ = (cursor_ + 1) % count;
	}
}

bool BattleScene::HasUsableMove(void) const
{
	const int locked = side_[PLAYER].choiceSlot;
	for (int i = 0; i < static_cast<int>(side_[PLAYER].mon->moves.size()); i++)
	{
		const MoveSlot& m = side_[PLAYER].mon->moves[i];
		if (locked >= 0 && locked != i)
		{
			continue;
		}
		if (m.moveId != MonsterParty::MOVE_NONE && m.currentPp > 0)
		{
			return true;
		}
	}
	return false;
}

void BattleScene::UpdateCommand(void)
{
	auto* input = InputManager::GetInstance();
	MoveCursor(COMMAND_COUNT);

	if (!IsConfirm(input))
	{
		return;
	}

	switch (cursor_)
	{
	case CMD_FIGHT:	// たたかう
		if (HasUsableMove())
		{
			phase_ = Phase::MOVE_SELECT;
			cursor_ = 0;

			// 前の ターンに えらんだ 技に カーソルを おく（その 技が もう ない ときは いちばん 上）
			auto it = lastMoveCursor_.find(side_[PLAYER].mon);
			if (it != lastMoveCursor_.end() && it->second >= 0 && it->second < 4
				&& side_[PLAYER].mon->moves[it->second].moveId != MonsterParty::MOVE_NONE)
			{
				cursor_ = it->second;
			}
		}
		else
		{
			PlayerAct(ActionType::MOVE, -1);	// わるあがき
		}
		break;
	case CMD_MONSTER:	// モンスター（いれかえ）
		phase_ = Phase::PARTY_SELECT;
		cursor_ = activeIndex_;
		break;
	case CMD_ITEM:	// アイテム（ボール以外）
		if (online_)
		{
			steps_.clear();
			insertIdx_ = 0;
			PushSay("つうしんたいせんでは どうぐは つかえない！");
			StartMessages();
			break;
		}
		bagForCatch_ = false;
		RefreshBagList();
		phase_ = Phase::BAG;
		cursor_ = 0;
		break;
	case CMD_CATCH:	// 捕獲（ボールを選んで投げる）
	{
		if (online_)
		{
			steps_.clear();
			insertIdx_ = 0;
			PushSay("あいての モンスターは つかまえられない！");
			StartMessages();
			break;
		}
		std::string reason;
		bagForCatch_ = true;
		RefreshBagList();
		if (!CanCatch(reason) || bagList_.empty())
		{
			// 投げられないときはターンを使わず、理由だけ出す
			steps_.clear();
			insertIdx_ = 0;
			PushSay(reason.empty() ? "宝珠を もっていない！" : reason);
			StartMessages();
			break;
		}
		phase_ = Phase::BAG;
		cursor_ = 0;
		break;
	}
	case CMD_RUN:	// にげる（通信対戦では こうさん）
		if (online_)
		{
			surrenderCursor_ = 1;		// うっかり おさないよう「いいえ」から
			phase_ = Phase::NET_SURRENDER;
		}
		else if (trainer_ != nullptr)
		{
			// トレーナー戦では逃げられない（ターンは使わない）
			steps_.clear();
			insertIdx_ = 0;
			PushSay("トレーナーとの しょうぶからは にげられない！");
			StartMessages();
		}
		else
		{
			BeginTurn(ActionType::RUN, 0);
		}
		break;
	}
}

void BattleScene::UpdateMoveSelect(void)
{
	auto* input = InputManager::GetInstance();

	// 技は 2列×2行 に並んでいる（0 1 / 2 3）。上下で行、左右で列を移動する
	if (IsUp(input) || IsDown(input))
	{
		cursor_ = (cursor_ + 2) % 4;
	}
	if (IsLeft(input) || IsRight(input))
	{
		cursor_ = cursor_ ^ 1;
	}

	if (IsCancel(input))
	{
		phase_ = Phase::COMMAND;
		cursor_ = 0;
		return;
	}
	if (IsConfirm(input))
	{
		const MoveSlot& m = side_[PLAYER].mon->moves[cursor_];
		const int locked = side_[PLAYER].choiceSlot;
		if (locked >= 0 && locked != cursor_)
		{
			// 「いちずな〜」の 持ち物：はじめに 出した 技しか えらべない
			const MoveData* lockMove = data_->GetMove(side_[PLAYER].mon->moves[locked].moveId);
			steps_.clear();
			insertIdx_ = 0;
			PushSay((lockMove != nullptr ? lockMove->name : std::string("さいしょの 技")) + "しか 出せない！");
			StartMessages();
			return;
		}
		if (m.moveId != MonsterParty::MOVE_NONE && m.currentPp > 0)
		{
			lastMoveCursor_[side_[PLAYER].mon] = cursor_;	// つぎの ターンは ここから
			PlayerAct(ActionType::MOVE, cursor_);
		}
	}
}

void BattleScene::UpdatePartySelect(void)
{
	auto* input = InputManager::GetInstance();
	MoveCursor(party_->GetCount());

	// いれかえ ルール：もどる と いれかえずに すすむ／えらぶと 相手より さきに 出す（相手は 行動しない）
	if (shiftSelect_)
	{
		if (IsCancel(input))
		{
			shiftSelect_ = false;
			phase_ = Phase::MESSAGE;
			RunNextStep();
			return;
		}
		if (!IsConfirm(input))
		{
			return;
		}
		const MonsterInstance* pick = party_->Get(cursor_);
		if (pick == nullptr || pick->currentHp <= 0 || cursor_ == activeIndex_)
		{
			return;
		}
		const int pickIdx = cursor_;
		shiftSelect_ = false;
		insertIdx_ = 0;
		Push([this, pickIdx]() { SwitchPlayer(pickIdx); });	// のこりの ステップ（相手が つぎを 出す）の まえに
		phase_ = Phase::MESSAGE;
		RunNextStep();
		return;
	}

	// ひんしで強制的に選ぶとき以外は戻れる
	if (!needSwitch_ && IsCancel(input))
	{
		phase_ = Phase::COMMAND;
		cursor_ = 1;
		return;
	}
	if (!IsConfirm(input))
	{
		return;
	}

	const MonsterInstance* m = party_->Get(cursor_);
	if (m == nullptr || m->currentHp <= 0 || cursor_ == activeIndex_)
	{
		return;	// 出せない
	}

	const int idx = cursor_;
	if (online_ && needSwitch_)
	{
		// 通信対戦の ひんし交代：あいてにも つたえて、2人 そろったら 出す
		needSwitch_ = false;
		myReplIdx_ = idx;
		link_->SendLine("R" + std::to_string(turn_) + ":" + std::to_string(idx));
		FinishOnline();
		return;
	}
	if (needSwitch_)
	{
		// ひんし後の入れ替え：相手は行動しない
		needSwitch_ = false;
		steps_.clear();
		insertIdx_ = 0;
		Push([this, idx]() { SwitchPlayer(idx); });
		StartMessages();
	}
	else
	{
		PlayerAct(ActionType::SWITCH, idx);
	}
}

void BattleScene::UpdateLearnSelect(void)
{
	auto* input = InputManager::GetInstance();

	// 出たばかりの あいだは 決定キーを うけつけない（メッセージ送りの 連打で うっかり えらばない）
	if (learnGuardFrames_ > 0)
	{
		learnGuardFrames_--;
		return;
	}

	// ---- 確認の まど（はい／いいえ） ----
	if (learnConfirm_)
	{
		if (IsUp(input) || IsDown(input) || IsLeft(input) || IsRight(input))
		{
			learnConfirmCursor_ = 1 - learnConfirmCursor_;
		}
		if (IsCancel(input))
		{
			learnConfirm_ = false;		// えらびなおす
			return;
		}
		if (!IsConfirm(input))
		{
			return;
		}
		if (learnConfirmCursor_ != 0)
		{
			learnConfirm_ = false;		// いいえ：えらびなおす
			return;
		}
		learnConfirm_ = false;
		// はい：下で 決める
	}
	else
	{
		MoveCursor(5);	// 0〜3：忘れる技、4：あきらめる

		// 戻る／Escなら「あきらめる」にカーソルを移す（確定はしない）
		if (IsCancel(input))
		{
			cursor_ = 4;
			return;
		}

		if (!IsConfirm(input))
		{
			return;
		}

		// 本当に いいか きく（「いいえ」から はじめる）
		learnConfirm_ = true;
		learnConfirmCursor_ = 1;
		return;
	}

	MonsterInstance* p = learnMons_.front();
	const int newMoveId = learnQueue_.front();
	learnQueue_.pop_front();
	learnMons_.pop_front();
	const MoveData* newMove = data_->GetMove(newMoveId);
	const std::string newName = (newMove != nullptr) ? newMove->name : "？";

	if (cursor_ < 4)
	{
		const MoveData* oldMove = data_->GetMove(p->moves[cursor_].moveId);
		const std::string oldName = (oldMove != nullptr) ? oldMove->name : "？";
		if (MonsterGrowth::ReplaceMove(*data_, *p, cursor_, newMoveId))
		{
			Say(p->nickname + "は " + oldName + "を わすれて " + newName + "を おぼえた！");
		}
		else
		{
			Say(p->nickname + "は " + newName + "を おぼえなかった。");
		}
	}
	else
	{
		Say(p->nickname + "は " + newName + "を おぼえるのを あきらめた。");
	}

	// メッセージの あとは のこりの ステップ（つぎの 経験値・トレーナーの つぎの モンスター など）を つづける。
	// まだ 覚えたい 技が のこっていれば、その ステップか Finish で また えらぶ
	insertIdx_ = 0;
	phase_ = Phase::MESSAGE;
}

void BattleScene::UpdateBag(void)
{
	auto* input = InputManager::GetInstance();

	// ←→：ポケットを きりかえる（「アイテム」から ひらいた とき）
	if (!bagForCatch_ && bagPockets_.size() >= 2)
	{
		const int n = static_cast<int>(bagPockets_.size());
		int dir = 0;
		if (IsLeft(input))
		{
			dir = -1;
		}
		else if (IsRight(input))
		{
			dir = 1;
		}
		if (dir != 0)
		{
			bagPocketIndex_ = (bagPocketIndex_ + dir + n) % n;
			RefreshBagList();
			cursor_ = 0;
			return;
		}
	}

	MoveCursor(static_cast<int>(bagList_.size()));

	if (IsCancel(input))
	{
		phase_ = Phase::COMMAND;
		cursor_ = bagForCatch_ ? CMD_CATCH : CMD_ITEM;
		return;
	}
	if (!IsConfirm(input) || bagList_.empty())
	{
		return;
	}

	const int itemId = bagList_[cursor_];
	const ItemMasterData* item = items_->GetItem(itemId);
	if (item == nullptr)
	{
		return;
	}

	// 使えない場合はターンを使わず、メッセージだけ出してコマンドへ戻る
	auto refuse = [this](const std::string& reason)
		{
			steps_.clear();
			insertIdx_ = 0;
			PushSay(reason);
			StartMessages();
		};

	if (item->effect == ItemEffect::CATCH)
	{
		std::string reason;
		if (!CanCatch(reason))
		{
			refuse(reason);
			return;
		}
		BeginTurn(ActionType::ITEM, itemId);
	}
	else if (ItemUse::NeedsTarget(*item))
	{
		usingItemId_ = itemId;
		phase_ = Phase::ITEM_TARGET;
		cursor_ = activeIndex_;
	}
	else if (item->effect == ItemEffect::ATK_UP || item->effect == ItemEffect::DEF_UP)
	{
		BeginTurn(ActionType::ITEM, itemId);
	}
	else
	{
		refuse("いまは つかえない！");
	}
}

void BattleScene::UpdateItemTarget(void)
{
	auto* input = InputManager::GetInstance();
	MoveCursor(party_->GetCount());

	if (IsCancel(input))
	{
		// バッグに戻る（さっき選んでいたアイテムにカーソルを合わせる）
		phase_ = Phase::BAG;
		RefreshBagList();
		auto it = std::find(bagList_.begin(), bagList_.end(), usingItemId_);
		cursor_ = (it != bagList_.end()) ? static_cast<int>(it - bagList_.begin()) : 0;
		return;
	}
	if (!IsConfirm(input))
	{
		return;
	}

	const MonsterInstance* m = party_->Get(cursor_);
	const ItemMasterData* item = items_->GetItem(usingItemId_);
	if (m == nullptr || item == nullptr)
	{
		return;
	}

	std::string reason;
	if (!ItemUse::CanUseOnMonster(*data_, *item, *m, reason))
	{
		// 使っても意味がない：アイテムは減らさず、ターンも使わない
		steps_.clear();
		insertIdx_ = 0;
		PushSay(reason);
		StartMessages();
		return;
	}

	itemTarget_ = cursor_;
	BeginTurn(ActionType::ITEM, usingItemId_);
}

void BattleScene::UpdateEvolve(void)
{
	auto* input = InputManager::GetInstance();
	MonsterInstance* mon = evolveCur_.mon;

	// BACKでキャンセル
	if (IsCancel(input))
	{
		CancelEvolve();
		return;
	}

	evolveTimer_++;

	// 進化前と進化後の画像を交互に出す（だんだん速くなる）
	if (--evolveFlip_ <= 0)
	{
		evolveShowNew_ = !evolveShowNew_;
		evolveFlip_ = std::max(3, 22 - evolveTimer_ / 10);
	}

	if (evolveTimer_ >= EVOLVE_FRAMES)
	{
		const std::string oldNick = mon->nickname;
		const std::string newName = data_->GetMonster(evolveCur_.toId)->name;
		ApplyEvolution(*mon, evolveCur_.toId);
		AudioManager::GetInstance()->PlayCry(data_->GetMonster(evolveCur_.toId)->crySoundPath);

		evolved_ = true;
		evolveState_ = EvolveState::RESULT;
		steps_.clear();
		insertIdx_ = 0;
		PushSay("おめでとう！ " + oldNick + "は " + newName + "に しんかした！");
		LearnEvolutionMoves(*mon);	// 進化後の種族の技（結果メッセージのあとに続く）
		StartMessages();
	}
}

void BattleScene::UpdateEvolveSelect(void)
{
	auto* input = InputManager::GetInstance();
	const int count = static_cast<int>(evolveCur_.candidates.size());
	MoveCursor(count);

	if (IsCancel(input))
	{
		CancelEvolve();
		return;
	}
	if (IsConfirm(input))
	{
		evolveCur_.toId = evolveCur_.candidates[cursor_];
		evolveNewImg_ = evolveCandImgs_[cursor_];
		BeginEvolveAnim();
	}
}

void BattleScene::UpdateHpBars(void)
{
	// 前に出ている間とエフェクトの再生中は、HPバーを動かさない（食らう演出から減らす）
	if (moveAnim_.active
		&& (moveAnim_.stage == MoveAnimStage::LUNGE || moveAnim_.stage == MoveAnimStage::EFFECT))
	{
		return;
	}

	for (auto& c : side_)
	{
		if (c.mon == nullptr)
		{
			continue;
		}
		const float target = static_cast<float>(std::max(0, c.mon->currentHp));
		const float diff = target - c.dispHp;
		if (std::abs(diff) <= 0.5f)
		{
			c.dispHp = target;
		}
		else
		{
			c.dispHp += diff * 0.12f + (diff > 0 ? 0.3f : -0.3f);
		}
	}
}

// =============================================================
// 描画
// =============================================================

void BattleScene::DrawHpBar(int x, int y, int w, int h, float ratio) const
{
	// 宝石いろの ゲージ（金の わくつき）
	UiSkin::DrawHpBar(x, y, w, h, ratio);
}

void BattleScene::DrawMonsterImage(int side, int cx, int bottomY, int size) const
{
	if (side_[side].hideKind > 0)
	{
		return;		// ため技で かくれている
	}
	const int img = (side_[side].subHp > 0 && subImg_[side] != -1) ? subImg_[side] : side_[side].image;	// みがわり

	// 技の演出によるずれ（前に出る・揺れる）と、赤い点滅
	int ox = 0;
	int oy = 0;
	bool red = false;
	GetMonsterAnimOffset(side, ox, oy, red);

	if (red)
	{
		SetDrawBright(255, 70, 70);
	}
	else
	{
		// 状態異常の 体の 色（どく＝むらさき・やけど＝あか・かぜ＝あお など。ゆっくり 明るさが かわる）
		int r = 255, g = 255, b = 255;
		AilmentTint(side, r, g, b);
		SetDrawBright(r, g, b);
	}
	DrawImageFit(img, cx + ox, bottomY + oy, size);
	SetDrawBright(255, 255, 255);
	if (red)
	{
		// 赤を重ねて、暗い色のモンスターでも点滅が分かるようにする
		SetDrawBlendMode(DX_BLENDMODE_ADD, 110);
		SetDrawBright(255, 0, 0);
		DrawImageFit(img, cx + ox, bottomY + oy, size);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		SetDrawBright(255, 255, 255);
	}
}

// 画像の下端中央を(cx, bottomY)に合わせ、縦横の長い方がsizeに収まるよう縮尺して描く
void BattleScene::DrawImageFit(int img, int cx, int bottomY, int size) const
{
	if (img == -1)
	{
		return;	// 画像なし（パス未記入・読み込み失敗）
	}

	int w = 0, h = 0;
	GetGraphSize(img, &w, &h);
	if (w <= 0 || h <= 0)
	{
		return;
	}

	double scale = static_cast<double>(size) / std::max(w, h);
	int cy = bottomY - static_cast<int>(h * scale / 2);
	DrawRotaGraph(cx, cy, scale, 0.0, img, TRUE);
}

void BattleScene::DrawStatusBox(int side, int x, int y) const
{
	const Combatant& c = side_[side];
	if (c.mon == nullptr || c.master == nullptr)
	{
		return;
	}

	const unsigned int black = UiSkin::TEXT;
	const int maxHp = MonsterParty::CalcMaxHp(*c.master, *c.mon);
	const int boxW = SX(240);
	const int boxH = SY((side == PLAYER) ? 84 : 56);
	const int barW = SX(220);

	UiSkin::DrawFrame(UiSkin::Frame::STATUS, x, y, x + boxW, y + boxH);

	DrawFormatString(x + SX(10), y + SY(6), black, "%s  Lv%d", MonsterParty::Label(*c.mon).c_str(), c.mon->level);
	const char* ailment = AilmentText(c.mon->ailment);
	if (ailment[0] != '\0')
	{
		DrawFormatString(x + SX(180), y + SY(6), UiSkin::AILMENT, "%s", ailment);
	}

	DrawHpBar(x + SX(10), y + SY(28), barW, SY(10), c.dispHp / static_cast<float>(std::max(1, maxHp)));

	if (side == PLAYER)
	{
		const int dispHp = std::min(maxHp, std::max(0, static_cast<int>(c.dispHp + 0.5f)));
		DrawFormatString(x + SX(10), y + SY(44), black, "HP %d / %d", dispHp, maxHp);
		// 経験値バー
		const float expRatio = MonsterGrowth::GetExpRatio(*data_, *c.mon);
		UiSkin::DrawGauge(x + SX(10), y + SY(68), barW, SY(6), expRatio, UiSkin::Gauge::EXP);
	}
}

void BattleScene::DrawMessageBox(const std::string& text) const
{
	UiSkin::DrawMessageWindow(SX(3), SY(360), screenW_ - SX(3), screenH_ - SY(3));
	DrawFormatString(SX(24), SY(384), UiSkin::TEXT, "%s", text.c_str());

	if ((phase_ == Phase::MESSAGE || phase_ == Phase::END)
		&& !moveAnim_.active && !fx_.active && !sendOut_.active && !catch_.active && !IsMessageTyping())
	{
		UiSkin::DrawNextMark(SX(600), SY(450));
	}
}

void BattleScene::DrawCommandMenu(void) const
{
	static const char* const items[COMMAND_COUNT] = { "たたかう", "モンスター", "アイテム", "ほかく", "にげる" };

	UiSkin::DrawWindow(SX(400), SY(358), screenW_ - SX(3), screenH_ - SY(3), false);
	UiSkin::DrawSelectRow(SX(440), SY(365 + cursor_ * 21), screenW_ - SX(14));
	for (int i = 0; i < COMMAND_COUNT; i++)
	{
		// トレーナー戦では「ほかく」「にげる」を灰色にする（選ぶと理由が出る）
		// 通信対戦では「アイテム」「ほかく」が 灰色、「にげる」は「こうさん」
		const bool disabled = online_ ? (i == CMD_ITEM || i == CMD_CATCH)
			: ((trainer_ != nullptr) && (i == CMD_CATCH || i == CMD_RUN));
		const char* label = (online_ && i == CMD_RUN) ? "こうさん" : items[i];
		DrawFormatString(SX(450), SY(365 + i * 21), disabled ? UiSkin::TEXT_OFF : UiSkin::TEXT, "%s", label);
	}
	UiSkin::DrawCursor(SX(425), SY(365 + cursor_ * 21));
}

void BattleScene::DrawMoveMenu(void) const
{
	const unsigned int black = UiSkin::TEXT;
	const MonsterInstance* p = side_[PLAYER].mon;

	UiSkin::DrawMessageWindow(SX(3), SY(360), screenW_ - SX(3), screenH_ - SY(3));
	UiSkin::DrawSelectRow(SX(40 + (cursor_ % 2) * 220), SY(380 + (cursor_ / 2) * 36), SX(240 + (cursor_ % 2) * 220));
	UiSkin::DrawDividerV(SX(464), SY(372), SY(468));

	for (int i = 0; i < 4; i++)
	{
		const MoveSlot& slot = p->moves[i];
		const int x = SX(50 + (i % 2) * 220);
		const int y = SY(380 + (i / 2) * 36);
		const MoveData* move = (slot.moveId != MonsterParty::MOVE_NONE) ? data_->GetMove(slot.moveId) : nullptr;

		if (move == nullptr)
		{
			DrawString(x, y, "－", UiSkin::TEXT_OFF);
			continue;
		}
		const bool locked = (side_[PLAYER].choiceSlot >= 0 && side_[PLAYER].choiceSlot != i);
		const unsigned int color = (slot.currentPp > 0 && !locked) ? black : UiSkin::TEXT_OFF;
		DrawFormatString(x, y, color, "%s", move->name.c_str());
	}

	// カーソル（2列×2行の配置）
	UiSkin::DrawCursor(SX(25 + (cursor_ % 2) * 220), SY(380 + (cursor_ / 2) * 36));

	// 選択中の技の詳細
	const MoveSlot& sel = p->moves[cursor_];
	const MoveData* selMove = (sel.moveId != MonsterParty::MOVE_NONE) ? data_->GetMove(sel.moveId) : nullptr;
	if (selMove != nullptr)
	{
		DrawFormatString(SX(480), SY(368), black, "PP %d / %d", sel.currentPp, selMove->pp);
		DrawFormatString(SX(480), SY(388), black, "タイプ %s", ElementText(selMove->type));
		if (selMove->effect == MoveEffect::OHKO)
		{
			DrawFormatString(SX(480), SY(408), black, "威力 － 命中 %d", selMove->accuracy);
		}
		else
		{
			DrawFormatString(SX(480), SY(408), black, "威力 %d 命中 %d", MovePower(PLAYER, *selMove), selMove->accuracy);
		}

		// 分類（ぶつり／とくしゅ／へんか）
		const char* catText = "へんか";
		if (selMove->category == MoveCategory::PHYSICAL)		{ catText = "ぶつり"; }
		else if (selMove->category == MoveCategory::SPECIAL)	{ catText = "とくしゅ"; }
		DrawFormatString(SX(480), SY(428), black, "分類 %s", catText);

		// 相手モンスターへの相性（ダメージを与える技のみ）
		const Combatant& foe = side_[ENEMY];
		if (selMove->power > 0 && foe.master != nullptr)
		{
			const float eff = data_->GetTypeEffectiveness(selMove->type, foe.master->type1, foe.master->type2);
			const char* text = "等倍";
			unsigned int color = black;
			if (eff <= 0.0f)
			{
				text = "効果なし";
				color = UiSkin::TEXT_SUB;
			}
			else if (eff > 1.0f)
			{
				text = "効果抜群";
				color = UiSkin::ALERT;
			}
			else if (eff < 1.0f)
			{
				text = "いまひとつ";
				color = UiSkin::COOL;
			}
			DrawFormatString(SX(480), SY(448), color, "%s", text);
		}
	}
}

void BattleScene::DrawPartyMenu(void) const
{
	const unsigned int black = UiSkin::TEXT;

	UiSkin::DrawWindow(SX(60), SY(30), SX(580), SY(340));
	UiSkin::DrawSelect(SX(96), SY(48 + cursor_ * 48) - SY(7), SX(566), SY(48 + cursor_ * 48) + SY(33));

	for (int i = 0; i < party_->GetCount(); i++)
	{
		const MonsterInstance* m = party_->Get(i);
		const int y = SY(48 + i * 48);
		const int maxHp = MonsterParty::GetMaxHp(*data_, *m);

		if (m->IsEgg())
		{
			DrawString(SX(110), y, "タマゴ", UiSkin::TEXT_SUB);
			continue;
		}

		unsigned int color = black;
		if (m->currentHp <= 0)
		{
			color = UiSkin::ALERT;
		}
		else if (i == activeIndex_)
		{
			color = UiSkin::TEXT_SUB;
		}
		DrawFormatString(SX(110), y, color, "%s  Lv%d", MonsterParty::Label(*m).c_str(), m->level);
		DrawFormatString(SX(400), y, color, "HP %d / %d", std::max(0, m->currentHp), maxHp);
		DrawHpBar(SX(110), y + SY(22), SX(200), SY(8), static_cast<float>(m->currentHp) / static_cast<float>(std::max(1, maxHp)));
		if (i == activeIndex_)
		{
			DrawString(SX(330), y, "(戦闘中)", color);
		}
	}
	UiSkin::DrawCursor(SX(80), SY(48 + cursor_ * 48));
}

void BattleScene::DrawLearnMenu(void) const
{
	const unsigned int black = UiSkin::TEXT;
	const MonsterInstance* p = learnMons_.front();
	const MoveData* newMove = data_->GetMove(learnQueue_.front());

	if (learnConfirm_)
	{
		DrawLearnConfirm();
		return;
	}

	DrawMessageBox(p->nickname + "は " + (newMove != nullptr ? newMove->name : "？")
		+ "を おぼえたい！\nわすれる技を えらんでください。");

	UiSkin::DrawSubWindow(SX(380), SY(184), SX(620), SY(352));
	UiSkin::DrawSelectRow(SX(420), SY(202 + cursor_ * 26), SX(608));
	for (int i = 0; i < 4; i++)
	{
		const MoveData* m = data_->GetMove(p->moves[i].moveId);
		DrawFormatString(SX(430), SY(202 + i * 26), black, "%s", m != nullptr ? m->name.c_str() : "－");
	}
	DrawString(SX(430), SY(202 + 4 * 26), "あきらめる", black);
	UiSkin::DrawCursor(SX(405), SY(202 + cursor_ * 26));
}

void BattleScene::DrawLearnConfirm(void) const
{
	const MonsterInstance* p = learnMons_.front();
	const MoveData* newMove = data_->GetMove(learnQueue_.front());
	const std::string newName = (newMove != nullptr) ? newMove->name : "？";

	// まだ 何も かわっていない ことが わかる ように、えらんだ 技を 出して きく
	if (cursor_ < 4)
	{
		const MoveData* oldMove = data_->GetMove(p->moves[cursor_].moveId);
		const std::string oldName = (oldMove != nullptr) ? oldMove->name : "？";
		DrawMessageBox(p->nickname + "は " + oldName + "を わすれて\n" + newName + "を おぼえる。 よろしいですか？");
	}
	else
	{
		DrawMessageBox(newName + "を おぼえるのを\nあきらめますか？");
	}

	UiSkin::DrawSubWindow(SX(470), SY(270), SX(620), SY(352));
	const char* labels[2] = { "はい", "いいえ" };
	for (int i = 0; i < 2; i++)
	{
		const int y = SY(284 + i * 30);
		if (i == learnConfirmCursor_)
		{
			UiSkin::DrawSelectRow(SX(500), y, SX(608));
			UiSkin::DrawCursor(SX(485), y);
		}
		DrawFormatString(SX(510), y, UiSkin::TEXT, "%s", labels[i]);
	}
}

void BattleScene::DrawPartyBalls(int side, int rightX, int y) const
{
	// 6つぶん ならべる（右はしを そろえる）。元気＝金、じょうたいいじょう＝むらさき、ひんし＝灰色、いない＝わくだけ
	const int MAX_SLOTS = 6;
	const int r = std::max(4, SX(6));
	const int gap = r * 2 + std::max(2, SX(4));

	int count = 0;
	std::array<int, MAX_SLOTS> state{};		// 0=いない 1=元気 2=じょうたいいじょう 3=ひんし
	if (side == PLAYER)
	{
		count = std::min(MAX_SLOTS, party_->GetCount());
		for (int i = 0; i < count; i++)
		{
			const MonsterInstance* m = party_->Get(i);
			if (m != nullptr && m->IsEgg())
			{
				continue;	// タマゴは かぞえない
			}
			state[i] = (m == nullptr || m->currentHp <= 0) ? 3 : (m->ailment != StatusAilment::NONE ? 2 : 1);
		}
	}
	else
	{
		count = std::min(MAX_SLOTS, static_cast<int>(enemyParty_.size()));
		for (int i = 0; i < count; i++)
		{
			const MonsterInstance& m = (i == enemyIndex_) ? enemy_ : enemyParty_[i];
			state[i] = (m.currentHp <= 0) ? 3 : (m.ailment != StatusAilment::NONE ? 2 : 1);
		}
	}

	for (int i = 0; i < MAX_SLOTS; i++)
	{
		const int cx = rightX - r - (MAX_SLOTS - 1 - i) * gap;
		const int cy = y + r;
		switch (state[i])
		{
		case 1:
			DrawCircle(cx, cy, r, UiSkin::GOLD, TRUE);
			DrawLine(cx - r, cy, cx + r, cy, UiSkin::EDGE);			// ボールの まんなかの 線
			DrawCircle(cx, cy, std::max(1, r / 3), UiSkin::TEXT, TRUE);
			DrawCircle(cx, cy, r, UiSkin::EDGE, FALSE);
			break;
		case 2:
			DrawCircle(cx, cy, r, UiSkin::AILMENT, TRUE);
			DrawLine(cx - r, cy, cx + r, cy, UiSkin::EDGE);
			DrawCircle(cx, cy, r, UiSkin::EDGE, FALSE);
			break;
		case 3:
			DrawCircle(cx, cy, r, UiSkin::TEXT_OFF, TRUE);
			DrawLine(cx - r / 2, cy - r / 2, cx + r / 2, cy + r / 2, UiSkin::EDGE);	// ×
			DrawLine(cx - r / 2, cy + r / 2, cx + r / 2, cy - r / 2, UiSkin::EDGE);
			DrawCircle(cx, cy, r, UiSkin::EDGE, FALSE);
			break;
		default:
			DrawCircle(cx, cy, r, UiSkin::TEXT_OFF, FALSE);
			break;
		}
	}
}

void BattleScene::DrawBagMenu(void) const
{
	const unsigned int black = UiSkin::TEXT;
	const int VISIBLE = 7;	// 一度に表示する行数
	const int n = static_cast<int>(bagList_.size());

	UiSkin::DrawWindow(SX(280), SY(20), SX(620), SY(340));

	// ポケットの なまえ（「アイテム」から ひらいた ときは ←→ で きりかえ）
	{
		BagPocket pocket = BagPocket::BALL;
		if (!bagForCatch_)
		{
			pocket = BagPocket::MEDICINE;
			if (!bagPockets_.empty())
			{
				const int idx = std::max(0, std::min(bagPocketIndex_, static_cast<int>(bagPockets_.size()) - 1));
				pocket = static_cast<BagPocket>(bagPockets_[idx]);
			}
		}
		const char* name = Inventory::PocketName(pocket);
		if (!bagForCatch_ && bagPockets_.size() >= 2)
		{
			DrawFormatString(SX(310), SY(30), UiSkin::GOLD, "← %s →", name);
		}
		else
		{
			DrawFormatString(SX(310), SY(30), UiSkin::GOLD, "%s", name);
		}
	}

	if (n == 0)
	{
		DrawString(SX(310), SY(66), "つかえる どうぐが ない", black);
		DrawMessageBox("BACKキーで もどる");
		return;
	}

	// カーソルが見える範囲にスクロール
	const int first = std::max(0, std::min(cursor_ - 3, n - VISIBLE));
	for (int i = 0; i < VISIBLE && first + i < n; i++)
	{
		const int id = bagList_[first + i];
		const ItemMasterData* item = items_->GetItem(id);
		if (item == nullptr)
		{
			continue;
		}
		const int y = SY(62 + i * 34);
		if (first + i == cursor_)
		{
			UiSkin::DrawSelectRow(SX(318), y, SX(604));
		}
		DrawFormatString(SX(330), y, black, "%s", item->name.c_str());
		DrawFormatString(SX(530), y, black, "×%3d", inventory_->GetCount(id));
	}
	UiSkin::DrawCursor(SX(300), SY(62 + (cursor_ - first) * 34));
	if (first > 0)
	{
		UiSkin::DrawScrollArrow(SX(595), SY(52), true);
	}
	if (first + VISIBLE < n)
	{
		UiSkin::DrawScrollArrow(SX(595), SY(318), false);
	}

	// 選択中のアイテムの説明
	const ItemMasterData* sel = items_->GetItem(bagList_[cursor_]);
	DrawMessageBox((sel != nullptr) ? sel->description : "");
}

void BattleScene::DrawEvolve(void) const
{
	const unsigned int black = UiSkin::TEXT;

	// 進化先の選択画面：左に候補のプレビュー、右に候補の一覧
	if (evolveState_ == EvolveState::SELECT)
	{
		const int count = static_cast<int>(evolveCur_.candidates.size());
		DrawImageFit(evolveCandImgs_[cursor_], SX(190), SY(320), SY(240));

		const int boxH = SY(30 + count * 30);
		UiSkin::DrawSubWindow(SX(380), SY(60), SX(620), SY(60) + boxH);
		UiSkin::DrawSelectRow(SX(420), SY(75 + cursor_ * 30), SX(608));
		for (int i = 0; i < count; i++)
		{
			const MonsterMasterData* m = data_->GetMonster(evolveCur_.candidates[i]);
			DrawFormatString(SX(430), SY(75 + i * 30), black, "%s", (m != nullptr) ? m->name.c_str() : "？");
		}
		UiSkin::DrawCursor(SX(405), SY(75 + cursor_ * 30));

		DrawMessageBox("どの すがたに しんかする？");
		DrawString(SX(24), SY(430), "BACKキー：しんかを やめる", UiSkin::TEXT_SUB);
		return;
	}

	const int cx = SX(320);
	const int bottom = SY(320);
	const int size = SY(240);

	int img = -1;
	if (evolveState_ == EvolveState::ANIM)
	{
		img = evolveShowNew_ ? evolveNewImg_ : evolveOldImg_;
	}
	else
	{
		img = evolved_ ? evolveNewImg_ : evolveOldImg_;
	}
	DrawImageFit(img, cx, bottom, size);

	// 演出中は、時間がたつほど白く光らせる
	if (evolveState_ == EvolveState::ANIM)
	{
		const int glow = 40 + 160 * evolveTimer_ / EVOLVE_FRAMES;
		SetDrawBlendMode(DX_BLENDMODE_ADD, glow);
		DrawImageFit(img, cx, bottom, size);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	DrawMessageBox(msg_);
	if (evolveState_ == EvolveState::ANIM)
	{
		DrawString(SX(24), SY(430), "BACKキー：しんかを やめる", UiSkin::TEXT_SUB);
	}
}

// =============================================================
// 補助
// =============================================================

std::string BattleScene::Name(int side) const
{
	const std::string& n = side_[side].mon->nickname;
	if (side != ENEMY)
	{
		return n;
	}
	return (trainer_ != nullptr) ? "あいての " + n : "野生の " + n;
}

int BattleScene::Rand(int lo, int hi)
{
	if (online_)
	{
		const int stream = (actor_ == PLAYER || actor_ == ENEMY) ? Canon(actor_) : 2;
		return std::uniform_int_distribution<int>(lo, hi)(netRng_[stream]);
	}
	return std::uniform_int_distribution<int>(lo, hi)(rng_);
}

// 相手のモンスターを作る
bool BattleScene::CreateEnemy(void)
{
	enemyParty_.clear();
	enemyIndex_ = 0;

	// 通信対戦：あいてが えらんだ 3匹
	if (online_)
	{
		enemyParty_ = netOppTeam_;
		if (enemyParty_.empty())
		{
			return false;
		}
		enemy_ = enemyParty_[0];
		return data_->GetMonster(enemy_.monsterId) != nullptr;
	}

	// 野生：1匹だけ
	if (trainer_ == nullptr)
	{
		if (hasWildPreset_)
		{
			enemy_ = wildPreset_;
			return data_->GetMonster(enemy_.monsterId) != nullptr;
		}
		return MonsterParty::Create(*data_, wildId_, wildLevel_, enemy_);
	}

	// トレーナー：手持ち全部を作る（作れないものは飛ばす）
	for (const auto& e : trainer_->party)
	{
		MonsterInstance m{};
		if (MonsterParty::Create(*data_, e.monsterId, e.level, m))
		{
			m.shiny = false;
			m.heldItemId = e.heldItemId;
			for (size_t i = 0; i < e.moves.size() && i < m.moves.size(); i++)	// 技を きめてある とき
			{
				const MoveData* move = data_->GetMove(e.moves[i]);
				if (move != nullptr)
				{
					m.moves[i].moveId = move->id;
					m.moves[i].currentPp = move->pp;
				}
			}
			enemyParty_.push_back(m);
		}
	}
	if (enemyParty_.empty())
	{
		return false;
	}
	enemy_ = enemyParty_[0];
	return true;
}

bool BattleScene::HasNextEnemy(void) const
{
	return NextEnemyIndex() >= 0;
}

// つぎに 出す 手持ち：ふつうは 並び順。かしこさ 2 の トレーナーは 相性の いい もの（エースは さいご）
int BattleScene::NextEnemyIndex(void) const
{
	const int count = static_cast<int>(enemyParty_.size());
	int first = -1;
	int best = -1;
	float bestScore = 0.0f;
	int alive = 0;
	for (int i = 0; i < count; i++)
	{
		if (i == enemyIndex_ || enemyParty_[i].currentHp <= 0)
		{
			continue;
		}
		alive++;
		if (first < 0)
		{
			first = i;
		}
		if (i == count - 1 && alive > 1)
		{
			continue;		// エースは とっておく
		}
		const float score = MatchScore(enemyParty_[i]);
		if (best < 0 || score > bestScore)
		{
			best = i;
			bestScore = score;
		}
	}
	return (trainer_ != nullptr && trainer_->smart >= 2) ? best : first;
}

void BattleScene::SendNextEnemy(void)
{
	// このターンの残り（出てきたばかりの相手の行動など）は行わない
	steps_.clear();
	insertIdx_ = 0;

	const int next = (plannedEnemy_ >= 0) ? plannedEnemy_ : NextEnemyIndex();
	plannedEnemy_ = -1;
	if (next < 0)
	{
		return;
	}
	enemyIndex_ = next;
	enemy_ = enemyParty_[enemyIndex_];
	SetCombatant(ENEMY, &enemy_);
	ResetParticipants();	// 新しい相手：ここから出た個体だけが満額

	Say(trainer_->name + "は " + enemy_.nickname + "を くりだした！");
	StartSendOut(ENEMY);
	Push([this]() { OnEnterField(ENEMY); });

	// 相打ち（はんどう など）で こちらも たおれていたら、ここで「たおれた！」と 交代を する
	// （上の steps_.clear() で その ステップも きえて しまうため）
	if (side_[PLAYER].mon->currentHp <= 0)
	{
		PushFaint(PLAYER);
	}
}

int BattleScene::GetBallId(int side) const
{
	if (side == PLAYER)
	{
		const MonsterInstance* mon = side_[PLAYER].mon;
		return (mon != nullptr && mon->ballId > 0) ? mon->ballId : playerBallId_;
	}
	return enemyBallId_;
}

// いれかえ ルール：トレーナーが つぎの モンスターを 出す まえに、こちらも いれかえるか きく
void BattleScene::AskShift(void)
{
	if (GameConfig::GetInstance().GetBattleStyle() != GameConfig::BATTLE_STYLE_SHIFT
		|| trainer_ == nullptr || !HasNextEnemy() || result_ != Result::NONE
		|| side_[PLAYER].mon == nullptr || side_[PLAYER].mon->currentHp <= 0)
	{
		return;		// かちぬき ルール・こちらが ひんし など（なにも 言わずに つぎへ）
	}
	bool other = false;
	for (int i = 0; i < party_->GetCount(); i++)
	{
		if (i != activeIndex_ && party_->Get(i)->currentHp > 0)
		{
			other = true;
		}
	}
	if (!other)
	{
		return;
	}
	shiftCursor_ = 0;
	plannedEnemy_ = NextEnemyIndex();
	Say(trainer_->name + "は " + enemyParty_[plannedEnemy_].nickname + "を くりだそうと している。\nモンスターを いれかえますか？");
	phase_ = Phase::SHIFT_ASK;
}

void BattleScene::UpdateShiftAsk(void)
{
	auto* input = InputManager::GetInstance();
	if (IsMessageTyping())
	{
		UpdateMessageTyping();
		if (IsConfirm(input))
		{
			msgShown_ = static_cast<float>(msg_.size());
		}
		return;
	}
	if (IsUp(input) || IsDown(input))
	{
		shiftCursor_ = 1 - shiftCursor_;
	}
	const bool cancel = IsCancel(input);
	if (!cancel && !IsConfirm(input))
	{
		return;
	}
	if (!cancel && shiftCursor_ == 0)
	{
		// はい：出す モンスターを えらぶ（もどる と いれかえない）
		shiftSelect_ = true;
		phase_ = Phase::PARTY_SELECT;
		cursor_ = activeIndex_;
		for (int i = 0; i < party_->GetCount(); i++)
		{
			if (i != activeIndex_ && party_->Get(i)->currentHp > 0)
			{
				cursor_ = i;
				break;
			}
		}
		return;
	}
	// いいえ：そのまま あいてが つぎを 出す
	phase_ = Phase::MESSAGE;
	RunNextStep();
}

void BattleScene::DrawShiftAsk(void) const
{
	if (IsMessageTyping())
	{
		return;
	}
	const unsigned int black = UiSkin::TEXT;
	const int x1 = SX(470);
	const int y1 = SY(270);
	UiSkin::DrawSubWindow(x1, y1, SX(600), SY(350));
	UiSkin::DrawSelectRow(x1 + SX(28), y1 + SY(14 + shiftCursor_ * 30), SX(590));
	DrawString(x1 + SX(36), y1 + SY(14), "はい", black);
	DrawString(x1 + SX(36), y1 + SY(44), "いいえ", black);
	UiSkin::DrawCursor(x1 + SX(14), y1 + SY(14 + shiftCursor_ * 30));
}

void BattleScene::OnTrainerDefeated(void)
{
	// 倒れた相手モンスターと情報枠を消して、代わりにトレーナーの立ち絵を出す
	if (trainerImg_ != -1)
	{
		hidden_[ENEMY] = true;
		showTrainer_ = true;
	}
	Say(trainer_->name + "との しょうぶに かった！");
	if (!trainer_->defeatMessage.empty())
	{
		PushSay(trainer_->name + "「" + PlayerProfile::Apply(trainer_->defeatMessage) + "」");
	}
	if (trainer_->prize > 0)
	{
		prize_ = trainer_->prize * (100 + moneyBonus_) / 100;
		PushSay("しょうきんとして " + std::to_string(prize_) + "円を てにいれた！");
	}
}

// =============================================================
// モンスターを出す演出（ボールを投げる → バウンド → 開く → 出てくる）
// ボールごとの見た目・エフェクトは BallEffect.csv で変えられる
// =============================================================

// モンスター画像の配置（Draw と DrawSendOut で共通。ここを変えれば両方に反映される）
void BattleScene::GetMonsterLayout(int side, int& cx, int& bottomY, int& size) const
{
	if (side == ENEMY)
	{
		cx = SX(480);
		bottomY = SY(210);
		size = SY(180);
	}
	else
	{
		cx = SX(170);
		bottomY = SY(350);
		size = SY(200);
	}
}

// ボールが開いたときのエフェクトシートを分割して読み込む。画像なし・失敗ならnullptr
const std::vector<int>* BattleScene::LoadBallFrames(const BallEffectMaster& ball)
{
	return LoadSheetCached(ballFrames_, ball.id, ball.effectImage, ball.columns,
		ball.frameCount, ball.frameW, ball.frameH);
}

void BattleScene::StartSendOut(int side)
{
	hidden_[side] = true;	// 出てくるまでは隠す
	sendOut_ = {};

	// CSVにそのボールが無い（ファイルが無い）ときは、仮のボールで進める
	const BallEffectMaster* ball = ballData_.Get(GetBallId(side));
	if (ball == nullptr)
	{
		ball = &defaultBall_;
	}

	sendOut_.active = true;
	sendOut_.stage = SendOutStage::THROW;
	sendOut_.side = side;
	sendOut_.timer = 0;
	sendOut_.ball = ball;
	sendOut_.ballImg = LoadMonsterImage(ball->ballImage);
	sendOut_.openImg = ball->openImage.empty() ? sendOut_.ballImg : LoadMonsterImage(ball->openImage);
	sendOut_.effectFrames = LoadBallFrames(*ball);

	// プレイヤーの投げモーション（最初に使うときに読み込む）
	// 1枚ずつ別画像の場合：読み込めたものだけを順番に並べる
	if (side == PLAYER && playerSprite_.empty() && !playerImagePaths_.empty())
	{
		for (const std::string& path : playerImagePaths_)
		{
			const int handle = LoadGraph(path.c_str());
			if (handle != -1)
			{
				playerSprite_.push_back(handle);
			}
		}
	}
	// スプライトシートの場合
	if (side == PLAYER && playerSprite_.empty() && !playerSpritePath_.empty() && playerSpriteFrames_ > 0)
	{
		std::vector<int> handles(playerSpriteFrames_, -1);
		const int cols = std::max(1, playerSpriteColumns_);
		const int rows = (playerSpriteFrames_ + cols - 1) / cols;
		if (LoadDivGraph(playerSpritePath_.c_str(), playerSpriteFrames_, cols, rows,
			playerSpriteW_, playerSpriteH_, handles.data()) != -1)
		{
			playerSprite_ = std::move(handles);
		}
	}
}

int BattleScene::SendOutStageFrames(void) const
{
	const BallEffectMaster* ball = sendOut_.ball;
	switch (sendOut_.stage)
	{
	case SendOutStage::THROW:
		return SENDOUT_THROW_FRAMES;
	case SendOutStage::BOUNCE:
		return (ball != nullptr) ? std::max(0, ball->bounces) * SENDOUT_BOUNCE_FRAMES : 0;
	case SendOutStage::OPEN:
	{
		int f = SENDOUT_OPEN_MIN_FRAMES;
		if (ball != nullptr && sendOut_.effectFrames != nullptr)
		{
			f = std::max(f, static_cast<int>(sendOut_.effectFrames->size()) * ball->frameTime);
		}
		return f;
	}
	case SendOutStage::EMERGE:
		return SENDOUT_EMERGE_FRAMES;
	}
	return 0;
}

void BattleScene::UpdateSendOut(void)
{
	if (!sendOut_.active)
	{
		return;
	}

	sendOut_.timer++;

	// 今のステージが終わったら次へ（長さ0のステージは飛ばす）
	while (sendOut_.timer >= SendOutStageFrames())
	{
		sendOut_.timer = 0;
		switch (sendOut_.stage)
		{
		case SendOutStage::THROW:
			sendOut_.stage = SendOutStage::BOUNCE;
			break;
		case SendOutStage::BOUNCE:
			sendOut_.stage = SendOutStage::OPEN;
			break;
		case SendOutStage::OPEN:
			sendOut_.stage = SendOutStage::EMERGE;
			break;
		case SendOutStage::EMERGE:
			hidden_[sendOut_.side] = false;	// ここから通常の描画に戻る
			PlayAppear(sendOut_.side);		// 鳴き声
			sendOut_ = {};
			return;
		}
	}
}

// ボール1個を描く。画像が無いときは赤い円で代用する
void BattleScene::DrawBallSprite(int x, int y, int size, double angle, int alpha, int img) const
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, std::max(0, std::min(alpha, 255)));
	if (img != -1)
	{
		int w = 0, h = 0;
		GetGraphSize(img, &w, &h);
		if (w > 0 && h > 0)
		{
			DrawRotaGraph(x, y, static_cast<double>(size) / std::max(w, h), angle, img, TRUE);
		}
	}
	else
	{
		const int r = std::max(2, size / 2);
		DrawCircle(x, y, r, GetColor(220, 50, 50), TRUE);
		// 回転がわかるように、白い丸を円の内側で回す
		const int bx = x + static_cast<int>(std::cos(angle) * r * 0.45);
		const int by = y + static_cast<int>(std::sin(angle) * r * 0.45);
		DrawCircle(bx, by, std::max(2, r / 3), GetColor(255, 255, 255), TRUE);
		DrawCircle(x, y, r, GetColor(40, 40, 40), FALSE);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

// ボールを投げるプレイヤー：投げモーションのあと、左へ去っていく
void BattleScene::DrawThrower(void) const
{
	if (!sendOut_.active || sendOut_.side != PLAYER || playerSprite_.empty())
	{
		return;
	}

	const int n = static_cast<int>(playerSprite_.size());
	int index = n - 1;
	int offsetX = 0;
	if (sendOut_.stage == SendOutStage::THROW)
	{
		index = std::min(n - 1, sendOut_.timer * n / SENDOUT_THROW_FRAMES);
	}
	else if (sendOut_.stage == SendOutStage::BOUNCE)
	{
		offsetX = -static_cast<int>(SX(200) * std::min(1.0f, sendOut_.timer / 20.0f));
	}
	else
	{
		return;
	}
	DrawImageFit(playerSprite_[index], SX(70) + offsetX, SY(350), SY(190));
}

void BattleScene::DrawSendOut(void) const
{
	if (!sendOut_.active || sendOut_.ball == nullptr)
	{
		return;
	}

	const SendOutPlay& s = sendOut_;
	const BallEffectMaster& ball = *s.ball;

	int cx = 0, bottom = 0, size = 0;
	GetMonsterLayout(s.side, cx, bottom, size);

	const int landX = cx;				// ボールが落ちる場所（モンスターの足元）
	const int landY = bottom - SY(12);
	const int startX = (s.side == PLAYER) ? SX(100) : SX(600);	// 投げ始めの位置
	const int startY = (s.side == PLAYER) ? SY(240) : SY(30);
	const int ballSize = SY(ball.ballSize);
	const int total = std::max(1, SendOutStageFrames());
	const float t = std::min(1.0f, static_cast<float>(s.timer) / total);

	DrawThrower();

	switch (s.stage)
	{
	case SendOutStage::THROW:
	{
		// 山なりに飛んで、くるくる回る
		const int x = startX + static_cast<int>((landX - startX) * t);
		const int y = startY + static_cast<int>((landY - startY) * t - SY(90) * 4.0f * t * (1.0f - t));
		DrawBallSprite(x, y, ballSize, s.timer * 0.5, 255, s.ballImg);
		break;
	}

	case SendOutStage::BOUNCE:
	{
		// 落ちてから、だんだん小さくバウンドする
		const int k = s.timer / SENDOUT_BOUNCE_FRAMES;
		const float u = static_cast<float>(s.timer % SENDOUT_BOUNCE_FRAMES) / SENDOUT_BOUNCE_FRAMES;
		const float height = SY(36) * std::pow(0.55f, static_cast<float>(k));
		const int y = landY - static_cast<int>(height * 4.0f * u * (1.0f - u));
		DrawBallSprite(landX, y, ballSize, SENDOUT_THROW_FRAMES * 0.5 + s.timer * 0.1, 255, s.ballImg);
		break;
	}

	case SendOutStage::OPEN:
	{
		// ボールが開いてエフェクト。エフェクトはモンスターが出る位置の中心に出す
		const int ex = cx;
		const int ey = bottom - size / 2;

		const int ballAlpha = (t < 0.3f) ? 255 : static_cast<int>(255 * (1.0f - (t - 0.3f) / 0.7f));
		DrawBallSprite(landX, landY, ballSize, SENDOUT_THROW_FRAMES * 0.5, ballAlpha, s.openImg);

		if (s.effectFrames != nullptr && !s.effectFrames->empty())
		{
			const int index = std::min(static_cast<int>(s.effectFrames->size()) - 1, s.timer / ball.frameTime);
			const double scale = ball.scalePercent / 100.0 * screenH_ / BASE_H;
			if (ball.additive)
			{
				SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
			}
			DrawRotaGraph(ex, ey, scale, 0.0, (*s.effectFrames)[index], TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
		else
		{
			// エフェクト画像が無いときの簡易フラッシュ（広がりながら消える）
			const int radius = SY(20) + static_cast<int>(size * 0.6f * t);
			SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(220 * (1.0f - t)));
			DrawCircle(ex, ey, radius, GetColor(ball.glowR, ball.glowG, ball.glowB), TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
		break;
	}

	case SendOutStage::EMERGE:
	{
		// ボールのあった位置から、光りながら大きくなって出てくる
		const float e = 1.0f - (1.0f - t) * (1.0f - t);
		const int img = side_[s.side].image;
		const int curSize = std::max(4, static_cast<int>(size * e));
		const int curBottom = landY + static_cast<int>((bottom - landY) * e);

		DrawImageFit(img, cx, curBottom, curSize);

		// 出はじめは、ボールの色で光らせる（だんだん元の色に戻る）
		SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(255 * (1.0f - t)));
		SetDrawBright(ball.glowR, ball.glowG, ball.glowB);
		DrawImageFit(img, cx, curBottom, curSize);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		SetDrawBright(255, 255, 255);
		break;
	}
	}
}

// =============================================================
// 捕まえる演出（投げる → 吸い込む → 落ちる → ゆれる → 成功／失敗）
// ボールごとの見た目は BallEffect.csv で変えられる。
//   ・吸い込みと、失敗して出てくるときは、モンスターを出す演出と同じエフェクト（effectImage）を使う
//   ・捕まえたときの光は catchImage（空なら簡易の星と光の輪）
// =============================================================

// このアイテムで投げるボールの設定を決める
//   BallEffect.csv の id にアイテムIDを書くと、そのボールを投げたときの演出になる。
//   無ければ SetBall で決めたボール、それも無ければ仮のボール。
const BallEffectMaster* BattleScene::GetCatchBall(int itemId) const
{
	const BallEffectMaster* ball = ballData_.Get(itemId);
	if (ball == nullptr)
	{
		ball = ballData_.Get(playerBallId_);
	}
	return (ball != nullptr) ? ball : &defaultBall_;
}

// 捕まえたときの光のシートを読み込む。画像なし・失敗ならnullptr
const std::vector<int>* BattleScene::LoadCatchFrames(const BallEffectMaster& ball)
{
	return LoadSheetCached(catchFrames_, ball.id, ball.catchImage, ball.catchColumns,
		ball.catchFrameCount, ball.catchFrameW, ball.catchFrameH);
}

// ボールが開いたときのエフェクトを描く。画像があればそのシート、無ければ広がるフラッシュ
//   (x, y)＝中心 / timer＝このステージの経過フレーム / t＝進み具合（0〜1） / size＝モンスターの大きさ
void BattleScene::DrawOpenEffect(int x, int y, int timer, float t, int size,
	const std::vector<int>* frames, const BallEffectMaster& ball) const
{
	if (frames != nullptr && !frames->empty())
	{
		const int index = std::min(static_cast<int>(frames->size()) - 1, timer / ball.frameTime);
		const double scale = ball.scalePercent / 100.0 * screenH_ / BASE_H;
		if (ball.additive)
		{
			SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
		}
		DrawRotaGraph(x, y, scale, 0.0, (*frames)[index], TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		return;
	}

	// エフェクト画像が無いときの簡易フラッシュ（広がりながら消える）
	const int radius = SY(20) + static_cast<int>(size * 0.6f * t);
	SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(220 * (1.0f - t)));
	DrawCircle(x, y, radius, GetColor(ball.glowR, ball.glowG, ball.glowB), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

// ボールを投げて捕まえる演出を始める
//   shakes＝ゆれる回数（0〜3）、caught＝捕まえられたか（どちらも捕獲判定の結果）
void BattleScene::StartCatch(int itemId, int shakes, bool caught)
{
	const BallEffectMaster* ball = GetCatchBall(itemId);

	catch_ = {};
	catch_.active = true;
	catch_.stage = CatchStage::THROW;
	catch_.shakes = std::max(0, std::min(shakes, 3));
	catch_.caught = caught;
	catch_.ball = ball;
	catch_.ballImg = LoadMonsterImage(ball->ballImage);
	catch_.openImg = ball->openImage.empty() ? catch_.ballImg : LoadMonsterImage(ball->openImage);
	catch_.openFrames = LoadBallFrames(*ball);
	catch_.catchFrames = LoadCatchFrames(*ball);
}

int BattleScene::CatchStageFrames(void) const
{
	const BallEffectMaster* ball = catch_.ball;
	switch (catch_.stage)
	{
	case CatchStage::THROW:
		return CATCH_THROW_FRAMES;
	case CatchStage::ABSORB:
	case CatchStage::FAIL:
	{
		// ボールが開くエフェクトの長さに合わせる（短いときは最低限の長さ）
		int f = (catch_.stage == CatchStage::ABSORB) ? CATCH_ABSORB_MIN_FRAMES : CATCH_FAIL_MIN_FRAMES;
		if (ball != nullptr && catch_.openFrames != nullptr)
		{
			f = std::max(f, static_cast<int>(catch_.openFrames->size()) * ball->frameTime);
		}
		return f;
	}
	case CatchStage::DROP:
		return CATCH_DROP_FRAMES;
	case CatchStage::SHAKE:
		return CATCH_SHAKE_WAIT_FRAMES + catch_.shakes * CATCH_SHAKE_FRAMES + CATCH_SHAKE_END_FRAMES;
	case CatchStage::SUCCESS:
	{
		int f = CATCH_SUCCESS_MIN_FRAMES;
		if (ball != nullptr && catch_.catchFrames != nullptr)
		{
			f = std::max(f, static_cast<int>(catch_.catchFrames->size()) * ball->catchFrameTime);
		}
		return f;
	}
	}
	return 0;
}

void BattleScene::UpdateCatch(void)
{
	if (!catch_.active)
	{
		return;
	}

	catch_.timer++;

	// 今のステージが終わったら次へ
	while (catch_.timer >= CatchStageFrames())
	{
		catch_.timer = 0;
		switch (catch_.stage)
		{
		case CatchStage::THROW:
			catch_.stage = CatchStage::ABSORB;
			break;
		case CatchStage::ABSORB:
			hidden_[ENEMY] = true;		// 吸い込まれた：モンスターと情報枠を消す
			catch_.stage = CatchStage::DROP;
			break;
		case CatchStage::DROP:
			catch_.stage = CatchStage::SHAKE;
			break;
		case CatchStage::SHAKE:
			if (catch_.caught)
			{
				catch_.stage = CatchStage::SUCCESS;
			}
			else
			{
				hidden_[ENEMY] = false;	// 出てくる：情報枠を戻す
				catch_.stage = CatchStage::FAIL;
			}
			break;
		case CatchStage::SUCCESS:
			catch_.active = false;
			catch_.hold = true;			// ボールは地面に残る（シーンが終わるまで）
			return;
		case CatchStage::FAIL:
			catch_ = {};				// 出てきた：ここから通常の描画に戻る
			return;
		}
	}
}

// 捕まえたときの簡易エフェクト（画像が無いとき）：ボールの色の光の輪と、放射状に広がる星
void BattleScene::DrawCatchSparkle(int x, int y, float t, const BallEffectMaster& ball) const
{
	const unsigned int color = GetColor(ball.glowR, ball.glowG, ball.glowB);
	const float e = 1.0f - (1.0f - t) * (1.0f - t);		// 出だしが速く、だんだん止まる

	// カチッと閉まった瞬間の光
	if (t < 0.2f)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(200 * (1.0f - t / 0.2f)));
		DrawCircle(x, y, SY(22), color, TRUE);
	}

	SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(255 * (1.0f - t)));

	// 光の輪
	DrawCircle(x, y, SY(12) + static_cast<int>(SY(50) * e), color, FALSE, 2);

	// 星（8個）：十字の形で、遠くへ行くほど小さくなる
	for (int i = 0; i < 8; i++)
	{
		const float angle = i * 3.1415926f / 4.0f + 0.4f;
		const float dist = SY(10) + SY(56) * e * ((i % 2 == 0) ? 1.0f : 0.7f);
		const int sx = x + static_cast<int>(std::cos(angle) * dist);
		const int sy = y + static_cast<int>(std::sin(angle) * dist);
		const int r = std::max(1, static_cast<int>(SY(6) * (1.0f - t)) + 1);
		DrawLine(sx - r, sy, sx + r, sy, color, 2);
		DrawLine(sx, sy - r, sx, sy + r, color, 2);
		DrawCircle(sx, sy, std::max(1, r / 2), color, TRUE);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void BattleScene::DrawCatch(void) const
{
	const CatchPlay& c = catch_;
	if ((!c.active && !c.hold) || c.ball == nullptr)
	{
		return;
	}
	const BallEffectMaster& ball = *c.ball;

	int cx = 0, bottom = 0, size = 0;
	GetMonsterLayout(ENEMY, cx, bottom, size);

	const int centerY = bottom - size / 2;	// モンスターの中心（ボールが当たる場所）
	const int landY = bottom - SY(12);		// ボールが落ちる地面
	const int ballSize = SY(ball.ballSize);

	// 捕まえたあと：ボールは暗くなって地面に残る
	if (c.hold)
	{
		SetDrawBright(150, 150, 150);
		DrawBallSprite(cx, landY, ballSize, 0.0, 255, c.ballImg);
		SetDrawBright(255, 255, 255);
		return;
	}

	const int total = std::max(1, CatchStageFrames());
	const float t = std::min(1.0f, static_cast<float>(c.timer) / total);
	const int enemyImg = side_[ENEMY].image;

	// モンスターを描く（glowAlpha＝ボールの色で光らせる強さ 0〜255）
	auto drawMonster = [&](int bottomY, int sz, int glowAlpha)
		{
			DrawImageFit(enemyImg, cx, bottomY, sz);
			if (glowAlpha > 0)
			{
				SetDrawBlendMode(DX_BLENDMODE_ADD, std::min(255, glowAlpha));
				SetDrawBright(ball.glowR, ball.glowG, ball.glowB);
				DrawImageFit(enemyImg, cx, bottomY, sz);
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
				SetDrawBright(255, 255, 255);
			}
		};

	switch (c.stage)
	{
	case CatchStage::THROW:
	{
		// モンスターはそのまま。ボールが手前（左下）から山なりに飛んできて、くるくる回る
		DrawMonsterImage(ENEMY, cx, bottom, size);
		const int startX = SX(110);
		const int startY = SY(250);
		const int x = startX + static_cast<int>((cx - startX) * t);
		const int y = startY + static_cast<int>((centerY - startY) * t - SY(90) * 4.0f * t * (1.0f - t));
		DrawBallSprite(x, y, ballSize, c.timer * 0.6, 255, c.ballImg);
		break;
	}

	case CatchStage::ABSORB:
	{
		// ボールが開いて、モンスターが光になって吸い込まれ、最後にボールが閉じる
		const float k = std::max(0.0f, std::min(1.0f, (t - 0.15f) / 0.6f));
		const float e = k * k;		// 後半ほど速く吸い込まれる
		if (k < 1.0f)
		{
			const int curSize = std::max(2, static_cast<int>(size * (1.0f - e)));
			const int curBottom = bottom + static_cast<int>((centerY - bottom) * e);
			drawMonster(curBottom, curSize, static_cast<int>(255 * e));
		}
		DrawBallSprite(cx, centerY, ballSize, 0.0, 255, (t < 0.75f) ? c.openImg : c.ballImg);
		DrawOpenEffect(cx, centerY, c.timer, std::min(1.0f, t / 0.5f), size, c.openFrames, ball);
		break;
	}

	case CatchStage::DROP:
	{
		// 落ちて、1回バウンドする
		int y = landY;
		if (c.timer < CATCH_FALL_FRAMES)
		{
			const float u = static_cast<float>(c.timer) / CATCH_FALL_FRAMES;
			y = centerY + static_cast<int>((landY - centerY) * u * u);
		}
		else
		{
			const float u = static_cast<float>(c.timer - CATCH_FALL_FRAMES)
				/ std::max(1, CATCH_DROP_FRAMES - CATCH_FALL_FRAMES);
			y = landY - static_cast<int>(SY(24) * 4.0f * u * (1.0f - u));
		}
		DrawBallSprite(cx, y, ballSize, 0.0, 255, c.ballImg);
		break;
	}

	case CatchStage::SHAKE:
	{
		// 地面でゆれる（1回ごとに左右へ傾いて、もとに戻る。回ごとに向きが入れ替わる）
		double angle = 0.0;
		const int local = c.timer - CATCH_SHAKE_WAIT_FRAMES;
		if (local >= 0)
		{
			const int k = local / CATCH_SHAKE_FRAMES;
			if (k < c.shakes)
			{
				const float u = static_cast<float>(local % CATCH_SHAKE_FRAMES) / CATCH_SHAKE_FRAMES;
				if (u < 0.6f)
				{
					angle = 0.45 * std::sin(u / 0.6f * 6.2831853f) * ((k % 2 == 0) ? 1.0 : -1.0);
				}
			}
		}
		const int x = cx + static_cast<int>(angle * ballSize * 0.5);
		DrawBallSprite(x, landY, ballSize, angle, 255, c.ballImg);
		break;
	}

	case CatchStage::SUCCESS:
	{
		// カチッ：ボールが光って、星が広がる。そのあとボールは少し暗くなる（捕まえた印）
		const int bright = 255 - static_cast<int>(105 * std::min(1.0f, t * 2.0f));
		SetDrawBright(bright, bright, bright);
		DrawBallSprite(cx, landY, ballSize, 0.0, 255, c.ballImg);
		SetDrawBright(255, 255, 255);

		if (c.catchFrames != nullptr && !c.catchFrames->empty())
		{
			const int index = std::min(static_cast<int>(c.catchFrames->size()) - 1, c.timer / ball.catchFrameTime);
			const double scale = ball.catchScalePercent / 100.0 * screenH_ / BASE_H;
			if (ball.additive)
			{
				SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
			}
			DrawRotaGraph(cx, landY, scale, 0.0, (*c.catchFrames)[index], TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
		else
		{
			DrawCatchSparkle(cx, landY, t, ball);
		}
		break;
	}

	case CatchStage::FAIL:
	{
		// ボールが開いて、モンスターが出てくる（モンスターを出す演出と同じ）
		const float k = std::max(0.0f, (t - 0.25f) / 0.75f);
		if (k > 0.0f)
		{
			const float e = 1.0f - (1.0f - k) * (1.0f - k);
			const int curSize = std::max(4, static_cast<int>(size * e));
			const int curBottom = landY + static_cast<int>((bottom - landY) * e);
			drawMonster(curBottom, curSize, static_cast<int>(255 * (1.0f - k)));
		}
		const int ballAlpha = (t < 0.3f) ? 255 : static_cast<int>(255 * (1.0f - (t - 0.3f) / 0.7f));
		DrawBallSprite(cx, landY, ballSize, 0.0, ballAlpha, c.openImg);
		DrawOpenEffect(cx, centerY, c.timer, std::min(1.0f, t / 0.5f), size, c.openFrames, ball);
		break;
	}
	}
}
// =============================================================
// 能力変化・状態異常の 演出
// =============================================================

int BattleScene::StatFxId(RankStat stat, bool up)
{
	// MoveAnim.csv：300〜304 あがる（こうげき・ぼうぎょ・すばやさ・とくこう・とくぼう）、310〜314 さがる
	int index = 0;
	switch (stat)
	{
	case RankStat::ATTACK:		index = 0; break;
	case RankStat::DEFENSE:		index = 1; break;
	case RankStat::SPEED:		index = 2; break;
	case RankStat::SP_ATTACK:	index = 3; break;
	case RankStat::SP_DEFENSE:	index = 4; break;
	case RankStat::ACCURACY:	index = 0; break;
	case RankStat::EVASION:		index = 2; break;
	}
	return (up ? 300 : 310) + index;
}

int BattleScene::AilmentFxId(StatusAilment ailment)
{
	// 状態異常に なった ときに 1回 流す エフェクト（MoveAnim.csv の ID）
	switch (ailment)
	{
	case StatusAilment::POISON:		return 244;		// どくガス
	case StatusAilment::SLEEP:		return 322;		// Zzz
	case StatusAilment::BURN:		return 321;		// ほのお
	case StatusAilment::DREAM:		return 212;		// ゆめの けむり
	case StatusAilment::COLD:		return 323;		// ゆき
	case StatusAilment::PARALYSIS:	return 320;		// ばちばち
	default:						return 0;
	}
}

SoundID BattleScene::AilmentSe(StatusAilment ailment)
{
	switch (ailment)
	{
	case StatusAilment::POISON:		return SoundID::SE_ST_POISON;
	case StatusAilment::SLEEP:		return SoundID::SE_ST_SLEEP;
	case StatusAilment::BURN:		return SoundID::SE_ST_BURN;
	case StatusAilment::DREAM:		return SoundID::SE_ST_DREAM;
	case StatusAilment::COLD:		return SoundID::SE_ST_COLD;
	case StatusAilment::PARALYSIS:	return SoundID::SE_ST_PARALYSIS;
	default:						return SoundID::NONE;
	}
}

int BattleScene::AilmentAuraId(StatusAilment ailment)
{
	// 状態異常の あいだ ずっと ついている エフェクト（MoveAnim.csv の 500〜505）
	switch (ailment)
	{
	case StatusAilment::POISON:		return 500;
	case StatusAilment::SLEEP:		return 501;
	case StatusAilment::BURN:		return 502;
	case StatusAilment::DREAM:		return 503;
	case StatusAilment::COLD:		return 504;
	case StatusAilment::PARALYSIS:	return 505;
	default:						return 0;
	}
}

void BattleScene::PushSaySe(const std::string& text, SoundID se)
{
	Push([this, text, se]()
		{
			AudioManager::GetInstance()->PlaySE(se);
			Say(text);
		});
}

void BattleScene::PushSayFx(const std::string& text, int side, int animId, SoundID se)
{
	Push([this, text, side, animId, se]()
		{
			StartFx(side, animId);
			AudioManager::GetInstance()->PlaySE(se);
			Say(text);
		});
}

void BattleScene::StartFx(int side, int animId, bool allowSameAsMove)
{
	fx_ = {};
	if (animId <= 0 || !GameConfig::GetInstance().IsMoveEffectOn())
	{
		return;		// オプションで「技の エフェクト：みない」なら 出さない
	}
	if (!allowSameAsMove && animId == lastMoveAnimId_)
	{
		return;		// さっきの 技で おなじ エフェクトを 流したばかり（みをかためる → ぼうぎょが あがった など）
	}
	const MoveAnimData* anim = data_->GetMoveAnim(animId);
	const std::vector<int>* frames = (anim != nullptr) ? LoadAnimFrames(*anim) : nullptr;
	if (frames == nullptr)
	{
		return;		// 画像が ない ときは 何も 出さない
	}
	fx_.active = true;
	fx_.side = side;
	fx_.anim = anim;
	fx_.frames = frames;
	fx_.timer = 0;
}

void BattleScene::UpdateFx(void)
{
	if (!fx_.active)
	{
		return;
	}
	fx_.timer++;
	if (fx_.timer >= fx_.anim->frameCount * fx_.anim->frameTime * fx_.anim->loops)
	{
		fx_ = {};
	}
}

void BattleScene::GetFxCenter(int side, int& x, int& y) const
{
	// DrawMoveAnim と おなじ 位置（モンスターの まんなか）。前に出る・揺れる ぶんも あわせる
	if (side == ENEMY)
	{
		x = SX(480);
		y = SY(120);
	}
	else
	{
		x = SX(170);
		y = SY(250);
	}
	int ox = 0, oy = 0;
	bool red = false;
	GetMonsterAnimOffset(side, ox, oy, red);
	x += ox;
	y += oy;
}

void BattleScene::DrawFx(void) const
{
	if (!fx_.active || fx_.frames == nullptr || fx_.frames->empty())
	{
		return;
	}
	const MoveAnimData& a = *fx_.anim;
	const int index = (fx_.timer / std::max(1, a.frameTime)) % static_cast<int>(fx_.frames->size());
	int x = 0, y = 0;
	GetFxCenter(fx_.side, x, y);
	const double scale = a.scalePercent / 100.0 * screenH_ / BASE_H;
	if (a.additive)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
	}
	DrawRotaGraph(x, y, scale, 0.0, (*fx_.frames)[index], TRUE);
	if (a.additive)
	{
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

void BattleScene::UpdateAura(void)
{
	auraTimer_++;
	for (int side = 0; side < 2; side++)
	{
		const MonsterInstance* mon = side_[side].mon;
		const int id = (mon != nullptr && mon->currentHp > 0) ? AilmentAuraId(mon->ailment) : 0;
		if (id == auraId_[side])
		{
			continue;
		}
		auraId_[side] = id;
		auraAnim_[side] = (id > 0) ? data_->GetMoveAnim(id) : nullptr;
		auraFrames_[side] = (auraAnim_[side] != nullptr) ? LoadAnimFrames(*auraAnim_[side]) : nullptr;
	}
}

void BattleScene::DrawAura(int side) const
{
	if (auraFrames_[side] == nullptr || auraFrames_[side]->empty() || auraAnim_[side] == nullptr)
	{
		return;
	}
	const MonsterInstance* mon = side_[side].mon;
	if (mon == nullptr || mon->currentHp <= 0 || (side == ENEMY && catch_.active))
	{
		return;
	}
	const MoveAnimData& a = *auraAnim_[side];
	const int index = (auraTimer_ / std::max(1, a.frameTime)) % static_cast<int>(auraFrames_[side]->size());
	int x = 0, y = 0;
	GetFxCenter(side, x, y);
	const double scale = a.scalePercent / 100.0 * screenH_ / BASE_H;
	DrawRotaGraph(x, y, scale, 0.0, (*auraFrames_[side])[index], TRUE);
}

void BattleScene::AilmentTint(int side, int& r, int& g, int& b) const
{
	r = g = b = 255;
	const MonsterInstance* mon = side_[side].mon;
	if (mon == nullptr || mon->currentHp <= 0)
	{
		return;
	}
	// 0〜1 を ゆっくり いったり きたり
	const float wave = 0.5f + 0.5f * std::sin(auraTimer_ * 0.06f);
	auto mixTo = [wave](int tr, int tg, int tb, float strength, int& outR, int& outG, int& outB)
		{
			const float k = strength * (0.55f + 0.45f * wave);
			outR = static_cast<int>(255 + (tr - 255) * k);
			outG = static_cast<int>(255 + (tg - 255) * k);
			outB = static_cast<int>(255 + (tb - 255) * k);
		};
	switch (mon->ailment)
	{
	case StatusAilment::POISON:		mixTo(200, 130, 255, 0.6f, r, g, b); break;
	case StatusAilment::BURN:		mixTo(255, 140, 110, 0.55f, r, g, b); break;
	case StatusAilment::COLD:		mixTo(150, 200, 255, 0.6f, r, g, b); break;
	case StatusAilment::SLEEP:		mixTo(190, 190, 225, 0.5f, r, g, b); break;
	case StatusAilment::DREAM:		mixTo(255, 180, 235, 0.5f, r, g, b); break;
	case StatusAilment::PARALYSIS:
		// ときどき ぴかっと 黄色く なる
		if ((auraTimer_ / 6) % 9 == 0)
		{
			r = 255; g = 255; b = 120;
		}
		break;
	default:
		break;
	}
}

// =============================================================
// バトルの ついか要素：とくせい・天気・しめつけ
// =============================================================

const AbilityData* BattleScene::AbilityOf(int side) const
{
	const Combatant& c = side_[side];
	if (c.mon == nullptr || data_ == nullptr)
	{
		return nullptr;
	}
	return data_->GetAbilityOf(*c.mon);
}

bool BattleScene::HasAbility(int side, AbilityEffect effect) const
{
	const AbilityData* ab = AbilityOf(side);
	return ab != nullptr && ab->effect == effect;
}

// 「○○の △△！」（とくせいが はたらいた ときの 1行め。うしろに 改行つき）
std::string BattleScene::AbilityTag(int side) const
{
	const AbilityData* ab = AbilityOf(side);
	if (ab == nullptr)
	{
		return "";
	}
	return Name(side) + "の " + ab->name + "！\n";
}

// 出てきたとき：設置技を ふむ → とくせい
void BattleScene::OnEnterField(int side)
{
	if (result_ != Result::NONE || side_[side].mon == nullptr || side_[side].mon->currentHp <= 0)
	{
		return;
	}
	EnterHazards(side);
	Push([this, side]() { OnEnterAbility(side); });
}

void BattleScene::EnterHazards(int side)
{
	Combatant& c = side_[side];
	FieldSide& fs = field_[side];
	if ((fs.spikes <= 0 && !fs.toxicSpikes && !fs.stones) || HasHeld(side, ItemEffect::HOLD_HAZARD_GUARD))
	{
		return;
	}
	const int maxHp = MonsterParty::CalcMaxHp(*c.master, *c.mon);
	int dmg = 0;
	if (fs.stones)
	{
		const float eff = data_->GetTypeEffectiveness(ElementType::JEWELRY, c.master->type1, c.master->type2);
		if (eff > 0.0f)
		{
			dmg += std::max(1, static_cast<int>(maxHp * eff / 8.0f));
			PushSay(Name(side) + "に とがった ほうせきが くいこんだ！");
		}
	}
	if (fs.spikes > 0 && IsGrounded(side))
	{
		static const int DIV[3] = { 8, 6, 4 };
		dmg += std::max(1, maxHp / DIV[std::min(fs.spikes, 3) - 1]);
		PushSay(Name(side) + "は いばらで きずついた！");
	}
	c.mon->currentHp = std::max(0, c.mon->currentHp - dmg);
	if (c.mon->currentHp <= 0)
	{
		PushFaint(side);
		return;
	}
	if (fs.toxicSpikes && IsGrounded(side))
	{
		if (c.master->type1 == ElementType::POISON || c.master->type2 == ElementType::POISON)
		{
			fs.toxicSpikes = false;		// どくタイプが ふむと とりのぞく
			PushSay(Name(side) + "が どくの とげを とりのぞいた！");
		}
		else
		{
			InflictAilment(side, StatusAilment::POISON, false);
		}
	}
	if (dmg > 0)
	{
		Push([this, side]() { CheckBerry(side); });
	}
}

void BattleScene::EndOfTurnWalls(int side)
{
	if (result_ != Result::NONE)
	{
		return;
	}
	FieldSide& fs = field_[side];
	const std::string who = (side == PLAYER) ? "みかた" : "あいて";
	if (fs.reflect > 0 && --fs.reflect == 0)
	{
		PushSay(who + "の ぶつりの とばりが きえた！");
	}
	if (fs.lightScreen > 0 && --fs.lightScreen == 0)
	{
		PushSay(who + "の ひかりの とばりが きえた！");
	}
}

// すがたを 見せた とき：鳴き声。色違いなら きらめく
void BattleScene::PlayAppear(int side)
{
	const Combatant& c = side_[side];
	if (c.mon == nullptr || c.master == nullptr)
	{
		return;
	}
	AudioManager::GetInstance()->PlayCry(c.master->crySoundPath);
	if (c.mon->shiny)
	{
		shinyTimer_[side] = 0;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_ITEM);
	}
}

void BattleScene::DrawShiny(void) const
{
	BallEffectMaster gold = defaultBall_;
	gold.glowR = 255;
	gold.glowG = 230;
	gold.glowB = 130;
	for (int side : { PLAYER, ENEMY })
	{
		if (shinyTimer_[side] < 0 || hidden_[side])
		{
			continue;
		}
		int cx = 0, bottom = 0, size = 0;
		GetMonsterLayout(side, cx, bottom, size);
		DrawCatchSparkle(cx, bottom - size / 2, static_cast<float>(shinyTimer_[side]) / SHINY_FRAMES, gold);
	}
}

// 出てきたときの とくせい：あいきょう（あいての こうげきを さげる）・天気を かえる
void BattleScene::OnEnterAbility(int side)
{
	if (result_ != Result::NONE)
	{
		return;
	}
	const Combatant& c = side_[side];
	if (c.mon == nullptr || c.mon->currentHp <= 0)
	{
		return;
	}
	const AbilityData* ab = AbilityOf(side);
	if (ab == nullptr)
	{
		return;
	}
	const int foe = 1 - side;
	if (ab->effect == AbilityEffect::INTIMIDATE && side_[foe].mon != nullptr && side_[foe].mon->currentHp > 0)
	{
		Say(Name(side) + "の " + ab->name + "！");
		ChangeStatRank(foe, RankStat::ATTACK, -std::max(1, ab->value), true);
	}
	else if (ab->effect == AbilityEffect::WEATHER_SET && ab->weather != Weather::NONE && weather_ != ab->weather)
	{
		Say(Name(side) + "の " + ab->name + "！");
		SetWeather(ab->weather, 5, true);
	}
}

void BattleScene::SetWeather(Weather weather, int turns, bool announce)
{
	weather_ = weather;
	weatherTurns_ = turns;
	if (announce && weather != Weather::NONE)
	{
		PushSay(WeatherStartText(weather));
	}
}

std::string BattleScene::WeatherStartText(Weather weather)
{
	switch (weather)
	{
	case Weather::SUN:	return "ひざしが つよく なった！";
	case Weather::RAIN:	return "あめが ふりはじめた！";
	case Weather::SAND:	return "すなあらしが ふきはじめた！";
	case Weather::SNOW:	return "ゆきが ふりはじめた！";
	default:			return "";
	}
}

std::string BattleScene::WeatherNowText(Weather weather)
{
	switch (weather)
	{
	case Weather::SUN:	return "ひざしが つよい！";
	case Weather::RAIN:	return "あめが ふっている！";
	case Weather::SAND:	return "すなあらしが ふきあれている！";
	case Weather::SNOW:	return "ゆきが ふっている！";
	default:			return "";
	}
}

// 天気による 技の ばいりつ（ひざし：ほのお↑ みず↓／あめ：みず↑ ほのお↓）
float BattleScene::WeatherMoveMul(ElementType type) const
{
	if (weather_ == Weather::SUN)
	{
		if (type == ElementType::FIRE) return 1.5f;
		if (type == ElementType::WATER) return 0.5f;
	}
	if (weather_ == Weather::RAIN)
	{
		if (type == ElementType::WATER) return 1.5f;
		if (type == ElementType::FIRE) return 0.5f;
	}
	return 1.0f;
}

// ターンの おわり：天気の ダメージ → とくせい → しめつけ → 天気の のこりターン
void BattleScene::EndOfTurnField(void)
{
	Push([this]() { EndOfTurnWeatherDamage(PLAYER); });
	Push([this]() { EndOfTurnWeatherDamage(ENEMY); });
	Push([this]() { EndOfTurnAbility(PLAYER); });
	Push([this]() { EndOfTurnAbility(ENEMY); });
	Push([this]() { EndOfTurnBind(PLAYER); });
	Push([this]() { EndOfTurnBind(ENEMY); });
	Push([this]() { EndOfTurnWeatherCount(); });
	Push([this]() { EndOfTurnWalls(PLAYER); });
	Push([this]() { EndOfTurnWalls(ENEMY); });
	Push([this]() { CheckBerry(PLAYER); });
	Push([this]() { CheckBerry(ENEMY); });
	Push([this]()
		{
			for (Combatant& c : side_)
			{
				c.turnsOut++;
				if (!c.usedProtect)
				{
					c.protectChain = 0;		// まもりのかまえを つづけて いない
				}
			}
		});
}

void BattleScene::EndOfTurnWeatherDamage(int side)
{
	if (result_ != Result::NONE || (weather_ != Weather::SAND && weather_ != Weather::SNOW))
	{
		return;
	}
	Combatant& c = side_[side];
	if (c.mon == nullptr || c.mon->currentHp <= 0 || c.master == nullptr)
	{
		return;
	}
	auto has = [&c](ElementType t) { return c.master->type1 == t || c.master->type2 == t; };
	if (weather_ == Weather::SAND && (has(ElementType::SOIL) || has(ElementType::JEWELRY) || has(ElementType::MACHINE)))
	{
		return;
	}
	if (weather_ == Weather::SNOW && has(ElementType::ICE))
	{
		return;
	}
	const AbilityData* ab = AbilityOf(side);
	if (ab != nullptr && ab->weather == weather_
		&& (ab->effect == AbilityEffect::WEATHER_HEAL || ab->effect == AbilityEffect::WEATHER_SPEED || ab->effect == AbilityEffect::WEATHER_SET))
	{
		return;		// その天気に なれている
	}
	const int maxHp = MonsterParty::CalcMaxHp(*c.master, *c.mon);
	const int dmg = std::min(std::max(1, maxHp / 16), c.mon->currentHp);
	c.mon->currentHp -= dmg;
	Say(Name(side) + (weather_ == Weather::SAND ? "は すなあらしに まきこまれた！" : "は ゆきで こごえている！"));
	if (c.mon->currentHp <= 0)
	{
		PushFaint(side);
	}
}

void BattleScene::EndOfTurnAbility(int side)
{
	if (result_ != Result::NONE)
	{
		return;
	}
	Combatant& c = side_[side];
	if (c.mon == nullptr || c.mon->currentHp <= 0 || c.master == nullptr)
	{
		return;
	}
	const AbilityData* ab = AbilityOf(side);
	if (ab == nullptr)
	{
		return;
	}
	const int maxHp = MonsterParty::CalcMaxHp(*c.master, *c.mon);
	const bool regen = (ab->effect == AbilityEffect::REGEN)
		|| (ab->effect == AbilityEffect::WEATHER_HEAL && ab->weather == weather_ && weather_ != Weather::NONE);
	if (regen && c.mon->currentHp < maxHp)
	{
		const int div = (ab->value > 0) ? ab->value : 16;
		c.mon->currentHp = std::min(maxHp, c.mon->currentHp + std::max(1, maxHp / div));
		Say(AbilityTag(side) + Name(side) + "の HPが すこし かいふくした！");
		return;
	}
	if (ab->effect == AbilityEffect::SPEED_BOOST && c.spdRank < RANK_MAX && c.turnsOut >= 0)
	{
		Say(Name(side) + "の " + ab->name + "！");
		ChangeStatRank(side, RankStat::SPEED, std::max(1, ab->value));
	}
}

void BattleScene::EndOfTurnBind(int side)
{
	if (result_ != Result::NONE)
	{
		return;
	}
	Combatant& c = side_[side];
	if (c.mon == nullptr || c.mon->currentHp <= 0 || c.bindTurns <= 0 || c.master == nullptr)
	{
		return;
	}
	c.bindTurns--;
	if (c.bindTurns <= 0)
	{
		Say(Name(side) + "は しめつけから かいほうされた！");
		return;
	}
	const int maxHp = MonsterParty::CalcMaxHp(*c.master, *c.mon);
	const int dmg = std::min(std::max(1, maxHp / 8), c.mon->currentHp);
	c.mon->currentHp -= dmg;
	Say(Name(side) + "は しめつけの ダメージを うけている！");
	if (c.mon->currentHp <= 0)
	{
		PushFaint(side);
	}
}

void BattleScene::EndOfTurnWeatherCount(void)
{
	if (result_ != Result::NONE || weather_ == Weather::NONE || weatherTurns_ < 0)
	{
		return;		// ずっと つづく 天気（マップの 天気）
	}
	weatherTurns_--;
	if (weatherTurns_ > 0)
	{
		return;
	}
	const Weather old = weather_;
	weather_ = Weather::NONE;
	weatherTurns_ = 0;
	switch (old)
	{
	case Weather::SUN:	Say("ひざしが もとに もどった！"); break;
	case Weather::RAIN:	Say("あめが やんだ！"); break;
	case Weather::SAND:	Say("すなあらしが おさまった！"); break;
	case Weather::SNOW:	Say("ゆきが やんだ！"); break;
	default: break;
	}
}

// マップごとの はじめの 天気（Data/CSVData/BattleWeather.csv：ステージID,天気）
void BattleScene::LoadStageWeather(void)
{
	weather_ = Weather::NONE;
	weatherTurns_ = 0;
	const int stageId = StageManager::GetInstance()->GetCurrentStageId();
	std::ifstream ifs("Data/CSVData/BattleWeather.csv");
	std::string line;
	while (std::getline(ifs, line))
	{
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}
		if (line.empty() || line[0] == '#')
		{
			continue;
		}
		const size_t c1 = line.find(',');
		if (c1 == std::string::npos || std::atoi(line.substr(0, c1).c_str()) != stageId)
		{
			continue;
		}
		size_t c2 = line.find(',', c1 + 1);
		const std::string w = line.substr(c1 + 1, (c2 == std::string::npos) ? std::string::npos : c2 - c1 - 1);
		if (w == "SUN")			{ weather_ = Weather::SUN; }
		else if (w == "RAIN")	{ weather_ = Weather::RAIN; }
		else if (w == "SAND")	{ weather_ = Weather::SAND; }
		else if (w == "SNOW")	{ weather_ = Weather::SNOW; }
		weatherTurns_ = -1;		// ずっと
		break;
	}
}

// 天気の 演出（画面ぜんたいに うすく かさねる）と 右上の しるし
void BattleScene::DrawWeather(void) const
{
	if (weather_ == Weather::NONE || evolveState_ != EvolveState::NONE)
	{
		return;
	}
	const int f = weatherFrame_;
	const int w = std::max(1, screenW_);
	const int h = std::max(1, screenH_);
	switch (weather_)
	{
	case Weather::SUN:
		SetDrawBlendMode(DX_BLENDMODE_ADD, 28 + static_cast<int>(10.0 * std::sin(f / 40.0)));
		DrawBox(0, 0, w, h, GetColor(255, 200, 90), TRUE);
		break;
	case Weather::RAIN:
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 40);
		DrawBox(0, 0, w, h, GetColor(40, 60, 110), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
		for (int i = 0; i < 70; i++)
		{
			const int x = (i * 97 + f * 5) % (w + 40) - 20;
			const int y = (i * 53 + f * 16) % (h + 40) - 20;
			DrawLine(x, y, x - SX(4), y + SY(16), GetColor(190, 210, 255));
		}
		break;
	case Weather::SAND:
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 50);
		DrawBox(0, 0, w, h, GetColor(190, 150, 90), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
		for (int i = 0; i < 80; i++)
		{
			const int x = (i * 131 + f * 12) % (w + 40) - 20;
			const int y = (i * 71 + static_cast<int>(6.0 * std::sin((f + i * 9) / 15.0))) % h;
			DrawLine(x, y, x + SX(10), y + SY(1), GetColor(230, 200, 140));
		}
		break;
	case Weather::SNOW:
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 30);
		DrawBox(0, 0, w, h, GetColor(200, 220, 255), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 220);
		for (int i = 0; i < 60; i++)
		{
			const int x = (i * 89 + static_cast<int>(12.0 * std::sin((f + i * 13) / 30.0))) % w;
			const int y = (i * 61 + f * 2) % (h + 20) - 10;
			DrawCircle(x, y, (i % 3 == 0) ? SX(3) : SX(2), GetColor(255, 255, 255), TRUE);
		}
		break;
	default:
		break;
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	static const char* const LABELS[] = { "", "ひざしが つよい", "あめ", "すなあらし", "ゆき" };
	const char* label = LABELS[static_cast<int>(weather_)];
	const int lx = w - SX(12) - GetDrawStringWidth(label, static_cast<int>(std::strlen(label)));
	DrawString(lx + 1, SY(8) + 1, label, GetColor(30, 30, 40));
	DrawString(lx, SY(8), label, GetColor(255, 255, 255));
}

// =============================================================
// 通信対戦
//   2人の ゲームが おなじ たいせんを 同時に 計算する（おくるのは まいターンの コマンドだけ）。
//   ずれて いないかは まいターン 計算けっかを くらべて たしかめる
//
//   あいてと やりとりする メッセージ
//     C<ターン>:m,<技スロット>   … 技（-1＝わるあがき、-2＝はんどう）
//     C<ターン>:s,<手持ちの番号> … 交代
//     R<ターン>:<手持ちの番号>   … ひんしの かわりに 出す
//     H<ターン>:<16進>           … その ターンの けっか（ずれ チェック）
//     Q                          … こうさん
// =============================================================

void BattleScene::PlayerAct(ActionType type, int arg)
{
	if (!online_)
	{
		BeginTurn(type, arg);
		return;
	}
	myCmdType_ = type;
	myCmdArg_ = arg;
	link_->SendLine("C" + std::to_string(turn_ + 1) + ":" + (type == ActionType::SWITCH ? "s," : "m,") + std::to_string(arg));
	netWait_ = NetWait::COMMAND;
	phase_ = Phase::NET_WAIT;
	UpdateNetWait();	// もう とどいて いれば すぐ はじまる
}

void BattleScene::PumpNet(void)
{
	if (!online_ || link_ == nullptr)
	{
		return;
	}
	link_->Pump();

	std::string line;
	while (link_->PopLine(line))
	{
		if (line.empty())
		{
			continue;
		}
		const char kind = line[0];
		if (kind == 'Q' || kind == 'X')
		{
			if (result_ == Result::NONE)
			{
				NetEndBattle(Result::WIN, trainer_->name + "は こうさんした！");
			}
			continue;
		}
		const size_t colon = line.find(':');
		if (colon == std::string::npos)
		{
			continue;
		}
		int turn = 0;
		try { turn = std::stoi(line.substr(1, colon - 1)); } catch (...) { continue; }
		const std::string rest = line.substr(colon + 1);

		if (kind == 'C' && rest.size() >= 3 && rest[1] == ',')
		{
			EnemyAct act;
			act.type = (rest[0] == 's') ? ActionType::SWITCH : ActionType::MOVE;
			try { act.arg = std::stoi(rest.substr(2)); } catch (...) { continue; }
			remoteCmds_[turn] = act;
		}
		else if (kind == 'R')
		{
			try { remoteRepl_[turn] = std::stoi(rest); } catch (...) { continue; }
		}
		else if (kind == 'H')
		{
			remoteHash_[turn] = rest;
			CheckHash(turn);
		}
	}

	// あいてが いなくなった
	if (result_ == Result::NONE && link_->IsClosed() && !netDisconnected_)
	{
		netDisconnected_ = true;
		NetEndBattle(Result::ESCAPED, "あいてとの つうしんが きれました");
	}
}

bool BattleScene::ValidRemoteAct(const EnemyAct& act) const
{
	if (act.type == ActionType::SWITCH)
	{
		return act.arg >= 0 && act.arg < static_cast<int>(enemyParty_.size()) && act.arg != enemyIndex_
			&& enemyParty_[act.arg].currentHp > 0 && enemy_.currentHp > 0;
	}
	if (act.type != ActionType::MOVE)
	{
		return false;
	}
	if (act.arg == SLOT_RECHARGE || act.arg == -1)
	{
		return true;
	}
	return act.arg >= 0 && act.arg < 4 && enemy_.moves[act.arg].moveId != MonsterParty::MOVE_NONE;
}

void BattleScene::UpdateNetWait(void)
{
	if (result_ != Result::NONE)
	{
		return;
	}
	if (netWait_ == NetWait::COMMAND)
	{
		auto it = remoteCmds_.find(turn_ + 1);
		if (it == remoteCmds_.end())
		{
			return;
		}
		remoteAct_ = it->second;
		remoteCmds_.erase(it);
		netWait_ = NetWait::NONE;
		if (!ValidRemoteAct(remoteAct_))
		{
			NetEndBattle(Result::ESCAPED, "あいての こうどうが おかしいので しょうぶを ちゅうしします");
			return;
		}
		BeginTurn(myCmdType_, myCmdArg_);
	}
	else if (netWait_ == NetWait::REPLACE)
	{
		if (remoteRepl_.count(turn_) != 0)
		{
			netWait_ = NetWait::NONE;
			FinishOnline();
		}
	}
}

void BattleScene::FinishOnline(void)
{
	// 1. この ターンの けっかを あいてと くらべる（1ターンに 1回）
	if (turn_ > 0 && hashSentTurn_ != turn_ && result_ == Result::NONE)
	{
		hashSentTurn_ = turn_;
		myHash_[turn_] = NetStateHash();
		link_->SendLine("H" + std::to_string(turn_) + ":" + myHash_[turn_]);
		CheckHash(turn_);
	}
	if (result_ != Result::NONE)
	{
		phase_ = Phase::END;
		return;
	}

	// 2. かちまけ（2人で おなじ けっかに なる）
	bool oppAlive = false;
	for (int i = 0; i < static_cast<int>(enemyParty_.size()); i++)
	{
		const int hp = (i == enemyIndex_) ? enemy_.currentHp : enemyParty_[i].currentHp;
		if (hp > 0)
		{
			oppAlive = true;
		}
	}
	const bool myAlive = party_->HasAlive();
	if (!myAlive || !oppAlive)
	{
		steps_.clear();
		insertIdx_ = 0;
		if (!myAlive && !oppAlive)
		{
			result_ = Result::ESCAPED;
			netDraw_ = true;
			PushSay("おたがいの モンスターが たおれた！\nこの しょうぶは ひきわけ！");
		}
		else if (myAlive)
		{
			result_ = Result::WIN;
			AudioManager::GetInstance()->PlayBGM(SoundID::BGM_VICTORY);
			PushSay(trainer_->name + "との しょうぶに かった！");
		}
		else
		{
			result_ = Result::LOSE;
			PushSay(trainer_->name + "との しょうぶに まけた…");
		}
		StartMessages();
		return;
	}

	// 3. ひんしの 交代（2人とも きまったら、がわ 0 → 1 の じゅんに 出す）
	const bool myNeed = side_[PLAYER].mon->currentHp <= 0;
	const bool oppNeed = enemy_.currentHp <= 0;
	if ((myNeed || oppNeed) && replDoneTurn_ != turn_)
	{
		if (myNeed && myReplIdx_ < 0)
		{
			needSwitch_ = true;
			phase_ = Phase::PARTY_SELECT;
			for (int i = 0; i < party_->GetCount(); i++)
			{
				if (party_->Get(i)->currentHp > 0)
				{
					cursor_ = i;
					break;
				}
			}
			return;
		}
		if (oppNeed && remoteRepl_.count(turn_) == 0)
		{
			netWait_ = NetWait::REPLACE;
			phase_ = Phase::NET_WAIT;
			return;
		}

		const int myIdx = myNeed ? myReplIdx_ : -1;
		const int oppIdx = oppNeed ? remoteRepl_[turn_] : -1;
		if (oppNeed && (oppIdx < 0 || oppIdx >= static_cast<int>(enemyParty_.size())
			|| oppIdx == enemyIndex_ || enemyParty_[oppIdx].currentHp <= 0))
		{
			NetEndBattle(Result::ESCAPED, "あいての こうどうが おかしいので しょうぶを ちゅうしします");
			return;
		}
		replDoneTurn_ = turn_;
		myReplIdx_ = -1;
		remoteRepl_.erase(turn_);
		needSwitch_ = false;
		netWait_ = NetWait::NONE;

		steps_.clear();
		insertIdx_ = 0;
		auto pushMine = [this, myIdx]()
			{
				if (myIdx >= 0)
				{
					Push([this, myIdx]() { SwitchPlayer(myIdx); });
				}
			};
		auto pushOpp = [this, oppIdx]()
			{
				if (oppIdx >= 0)
				{
					Push([this, oppIdx]() { EnemyReplace(oppIdx); });
				}
			};
		if (mySide_ == 0)
		{
			pushMine();
			pushOpp();
		}
		else
		{
			pushOpp();
			pushMine();
		}
		StartMessages();
		return;
	}

	// 4. はんどう・ため技：コマンドを えらばずに すすむ（あいてには ふつうに おくる）
	if (side_[PLAYER].recharge)
	{
		PlayerAct(ActionType::MOVE, SLOT_RECHARGE);
		return;
	}
	if (side_[PLAYER].chargeSlot >= 0)
	{
		PlayerAct(ActionType::MOVE, side_[PLAYER].chargeSlot);
		return;
	}
	phase_ = Phase::COMMAND;
}

void BattleScene::EnemyReplace(int index)
{
	enemyIndex_ = index;
	enemy_ = enemyParty_[index];
	SetCombatant(ENEMY, &enemy_);
	Say(trainer_->name + "は " + enemy_.nickname + "を くりだした！");
	StartSendOut(ENEMY);
	Push([this]() { OnEnterField(ENEMY); });
}

void BattleScene::NetEndBattle(Result result, const std::string& text)
{
	steps_.clear();
	insertIdx_ = 0;
	needSwitch_ = false;
	netWait_ = NetWait::NONE;
	result_ = result;
	if (result == Result::WIN)
	{
		AudioManager::GetInstance()->PlayBGM(SoundID::BGM_VICTORY);
	}
	phase_ = Phase::MESSAGE;
	Say(text);
}

void BattleScene::CheckHash(int turn)
{
	auto mine = myHash_.find(turn);
	auto theirs = remoteHash_.find(turn);
	if (mine == myHash_.end() || theirs == remoteHash_.end())
	{
		return;		// まだ そろって いない
	}
	const bool same = (mine->second == theirs->second);
	myHash_.erase(mine);
	remoteHash_.erase(theirs);
	if (!same && result_ == Result::NONE)
	{
		netDisconnected_ = true;
		NetEndBattle(Result::ESCAPED, "つうしんの ずれが おきたので しょうぶを ちゅうしします");
	}
}

std::string BattleScene::NetStateHash(void) const
{
	// がわ 0 → がわ 1 の じゅんに、HP・状態・PP・能力変化などを ならべて ハッシュに する
	auto monText = [](const MonsterInstance& m)
		{
			std::string t = std::to_string(m.monsterId) + "," + std::to_string(m.currentHp) + ","
				+ std::to_string(static_cast<int>(m.ailment)) + "," + std::to_string(m.heldItemId);
			for (const auto& slot : m.moves)
			{
				t += "," + std::to_string(slot.currentPp);
			}
			return t + ";";
		};
	auto combText = [](const Combatant& c)
		{
			return std::to_string(c.atkRank) + "," + std::to_string(c.defRank) + "," + std::to_string(c.spdRank) + ","
				+ std::to_string(c.spAtkRank) + "," + std::to_string(c.spDefRank) + "," + std::to_string(c.accRank) + ","
				+ std::to_string(c.evaRank) + "," + std::to_string(c.sleepTurns) + "," + std::to_string(c.subHp) + "|";
		};

	std::string mine = "a" + std::to_string(activeIndex_) + ":" + combText(side_[PLAYER]);
	for (int i = 0; i < party_->GetCount(); i++)
	{
		mine += monText(*party_->Get(i));
	}
	std::string opp = "a" + std::to_string(enemyIndex_) + ":" + combText(side_[ENEMY]);
	for (int i = 0; i < static_cast<int>(enemyParty_.size()); i++)
	{
		opp += monText((i == enemyIndex_) ? enemy_ : enemyParty_[i]);
	}
	const std::string all = ((mySide_ == 0) ? mine + "#" + opp : opp + "#" + mine)
		+ "#w" + std::to_string(static_cast<int>(weather_)) + "," + std::to_string(weatherTurns_);

	// FNV-1a（64ビット）
	unsigned long long h = 1469598103934665603ull;
	for (unsigned char c : all)
	{
		h ^= c;
		h *= 1099511628211ull;
	}
	char buf[17];
	snprintf(buf, sizeof(buf), "%016llx", h);
	return buf;
}

void BattleScene::UpdateNetSurrender(void)
{
	auto* input = InputManager::GetInstance();
	if (input->IsTrgDown(KEY_INPUT_UP) || input->IsTrgDown(KEY_INPUT_DOWN))
	{
		surrenderCursor_ = 1 - surrenderCursor_;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
	if (input->IsTrgDown(KEY_INPUT_BACK) || input->IsTrgDown(KEY_INPUT_ESCAPE))
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
		phase_ = Phase::COMMAND;
		return;
	}
	if (!input->IsTrgDown(KEY_INPUT_RETURN))
	{
		return;
	}
	AudioManager::GetInstance()->PlaySE(SoundID::SE_DECIDE);
	if (surrenderCursor_ != 0)
	{
		phase_ = Phase::COMMAND;
		return;
	}
	link_->SendLine("Q");
	NetEndBattle(Result::LOSE, "こうさんした…");
}

void BattleScene::DrawNetSurrender(void) const
{
	const unsigned int black = UiSkin::TEXT;
	const int x1 = SX(470);
	const int y1 = SY(270);
	UiSkin::DrawSubWindow(x1, y1, SX(600), SY(350));
	UiSkin::DrawSelectRow(x1 + SX(28), y1 + SY(14 + surrenderCursor_ * 30), SX(590));
	DrawString(x1 + SX(36), y1 + SY(14), "はい", black);
	DrawString(x1 + SX(36), y1 + SY(44), "いいえ", black);
	UiSkin::DrawCursor(x1 + SX(14), y1 + SY(14 + surrenderCursor_ * 30));
}
