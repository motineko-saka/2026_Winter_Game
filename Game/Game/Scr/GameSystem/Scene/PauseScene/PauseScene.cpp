#include "PauseScene.h"
#include "../../../AppSystem/Audio/AudioManager.h"
#include "../../../AppSystem/Config/GameConfig.h"

#include <algorithm>
#include <cstring>
#include <memory>
#include <DxLib.h>

#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../Object/Monster/MonsterData.h"
#include "../../Object/Monster/MonsterParty.h"
#include "../../Object/Monster/MonsterGrowth.h"
#include "../../Object/Item/ItemData.h"
#include "../../Object/Item/Inventory.h"
#include "../../Object/Item/ItemUse.h"
#include "../../Object/Monster/MonsterDex.h"

#include "../SceneManager.h"
#include "../MapScene/MapScene.h"
#include "../BoxScene/BoxScene.h"
#include "../NetScene/NetScene.h"
#include "../DexScene/DexScene.h"
#include "../TitleScene/TitleScene.h"
#include "../NameInputScene/NameInputScene.h"
#include "../../UI/StatRadar.h"
#include "../../UI/UiSkin.h"
#include "../../Object/Player/PlayerProfile.h"

namespace
{
	// メインメニューの項目
	enum MenuItem
	{
		MENU_PARTY,
		MENU_BAG,
		MENU_HEAL,		// まとめて かいふく（もっている くすりを 自動で つかう）
		MENU_DEX,
		MENU_BOX,
		MENU_NET,		// つうしん（通信交換・通信対戦）
		MENU_MAP,
		MENU_TRAINER,
		MENU_SAVE,
		MENU_OPTION,
		MENU_TITLE,
		MENU_COUNT,
	};

	const char* const MENU_LABELS[MENU_COUNT] =
	{
		"モンスター", "もちもの", "まとめて かいふく", "ずかん", "ボックス", "つうしん", "マップ", "トレーナー", "セーブ", "オプション", "タイトルへ もどる",
	};

	// てもちを選んだあとの項目
	enum ActionItem
	{
		ACTION_DETAIL,		// つよさを みる
		ACTION_HOLD,		// もちもの
		ACTION_RENAME,		// なまえを かえる
		ACTION_SWAP,		// ならびかえ
		ACTION_REMEMBER,	// わざを おもいだす
		ACTION_FORGET,		// わざを わすれる
		ACTION_BACK,		// もどる
		ACTION_COUNT,
	};
	const char* const ACTION_LABELS[ACTION_COUNT] =
	{
		"つよさを みる", "もちもの", "なまえを かえる", "ならびかえ", "わざを おもいだす", "わざを わすれる", "もどる",
	};

	const int MOVE_LIST_VISIBLE = 8;	// 思い出す技の一覧に一度に出す行数
	const int LEARN_GIVE_UP = 4;		// 技を覚える画面の「あきらめる」の行

	// 技の名前（見つからなければ「？」）
	std::string MoveName(const MonsterData* data, int moveId)
	{
		const MoveData* move = (data != nullptr) ? data->GetMove(moveId) : nullptr;
		return (move != nullptr) ? move->name : "？";
	}

	// てもちの「もちもの」の項目
	const int HOLD_COUNT = 3;
	const char* const HOLD_LABELS[HOLD_COUNT] = { "もたせる", "とる", "もどる" };

	const int BAG_VISIBLE = 8;		// もたせる どうぐの 一覧に一度に出す行数

	// ---------- バッグ（いまの ポケモンと おなじ しくみ） ----------
	const int BAG_ROWS = 7;			// バッグの 一覧に 一度に 出す 行数
	const int POCKET_COUNT = static_cast<int>(BagPocket::COUNT);

	// 前に ひらいていた ポケットと カーソル（つぎに ひらいた ときも おなじ 場所から）
	int g_lastPocket = 0;
	int g_pocketCursor[static_cast<int>(BagPocket::COUNT)] = {};

	// アイテムを えらんだ ときの メニュー
	enum BagAction
	{
		BAG_ACT_USE,	// つかう
		BAG_ACT_GIVE,	// もたせる
		BAG_ACT_MOVE,	// いどう（ならび順を かえる）
		BAG_ACT_TOSS,	// すてる
		BAG_ACT_CANCEL,	// やめる
	};
	const char* BagActionLabel(int action)
	{
		switch (action)
		{
		case BAG_ACT_USE:	return "つかう";
		case BAG_ACT_GIVE:	return "もたせる";
		case BAG_ACT_MOVE:	return "いどう";
		case BAG_ACT_TOSS:	return "すてる";
		default:			return "やめる";
		}
	}

	// ならびかえ（R キー）
	const int SORT_COUNT = 4;
	const char* const SORT_LABELS[SORT_COUNT] = { "ばんごう じゅん", "なまえ じゅん", "おおい じゅん", "やめる" };

	const int TOSS_STEP = 10;		// すてる 数を ←→ で かえる ときの はば

	// プレイヤーの なまえは PlayerProfile（はじめから／トレーナーカードで かえられる）

	// オプションの項目
	const int OPTION_COUNT = 5;
	const char* const TEXT_SPEED_LABELS[GameConfig::TEXT_SPEED_COUNT] = { "おそい", "ふつう", "はやい" };

	const char* CategoryName(MoveCategory c)
	{
		switch (c)
		{
		case MoveCategory::PHYSICAL:	return "ぶつり";
		case MoveCategory::SPECIAL:		return "とくしゅ";
		default:						return "へんか";
		}
	}

	// 色（0xRRGGBB）
	const unsigned int BLACK = 0x000000;
	const unsigned int WHITE = 0xFFFFFF;
	const unsigned int GRAY = 0x999999;
	const unsigned int RED = 0xCC2222;
	const unsigned int ORANGE = 0xFF8800;
	const unsigned int BLUE = 0x3366CC;

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
	}

	// 押しっぱなしで くりかえす（リストの カーソル移動用）
	bool Rep(int key)
	{
		return InputManager::GetInstance()->IsTrgRepeat(key);
	}

	// 押されたら効果音も鳴らす（SoundTable の SE_DECIDE / SE_CANCEL / SE_CURSOR）
	bool WithSe(bool pressed, SoundID se)
	{
		if (pressed)
		{
			AudioManager::GetInstance()->PlaySE(se);
		}
		return pressed;
	}

	bool IsDecide(void)
	{
		return WithSe(Trg(KEY_INPUT_RETURN) || Trg(KEY_INPUT_SPACE), SoundID::SE_DECIDE);
	}

	bool IsCancel(void)
	{
		return WithSe(Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK), SoundID::SE_CANCEL);
	}

	const char* TypeName(ElementType t)
	{
		static const char* const names[] =
		{
			"炎", "水", "風", "ノーマル", "宝石", "機械", "霊", "光", "闇",
			"龍", "音", "幻", "業", "氷", "毒", "土", "武闘", "神",
		};
		const int i = static_cast<int>(t);
		if (i < 0 || i >= static_cast<int>(sizeof(names) / sizeof(names[0])))
		{
			return "";
		}
		return names[i];
	}

	const char* AilmentName(StatusAilment a)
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

	// フィールドで使えるアイテムか（回復系だけ）
	// 鳴き声
	void PlayPartyCry(const MonsterData* data, const MonsterInstance* mon)
	{
		const MonsterMasterData* master = (data != nullptr && mon != nullptr && !mon->IsEgg()) ? data->GetMonster(mon->monsterId) : nullptr;
		if (master != nullptr)
		{
			AudioManager::GetInstance()->PlayCry(master->crySoundPath);
		}
	}

	bool IsFieldUsable(const ItemMasterData& item)
	{
		if (!item.usableInField)
		{
			return false;
		}
		switch (item.effect)
		{
		case ItemEffect::HEAL_HP:
		case ItemEffect::REVIVE:
		case ItemEffect::CURE_STATUS:
		case ItemEffect::RESTORE_PP:
		case ItemEffect::EVOLVE:		// 進化の 石
		case ItemEffect::REPEL:			// まよけの おふだ（あいてを えらばずに つかう）
		case ItemEffect::TEACH_MOVE:	// まきもの：モンスターを えらんで わざを おぼえさせる
			return true;
		default:
			return false;
		}
	}
}

PauseScene::PauseScene(void)
{
}

PauseScene::~PauseScene(void)
{
}

void PauseScene::Setup(const MonsterData* data, MonsterParty* party,
	const ItemData* items, Inventory* inventory,
	std::function<bool(void)> saveFunc)
{
	data_ = data;
	party_ = party;
	items_ = items;
	inventory_ = inventory;
	saveFunc_ = std::move(saveFunc);
}

void PauseScene::Init(void)
{
	mode_ = Mode::MENU;
	returnMode_ = Mode::MENU;
	menuCursor_ = 0;
	partyCursor_ = 0;
	actionCursor_ = 0;
	swapFrom_ = 0;
	bagCursor_ = 0;
	targetCursor_ = 0;
	confirmCursor_ = 1;
	usingItemId_ = 0;
	bagList_.clear();
	msg_.clear();
	msgPages_.clear();
	rememberList_.clear();
	rememberCursor_ = 0;
	forgetCursor_ = 0;
	learnQueue_.clear();
	learnCursor_ = 0;
	learnReturnMode_ = Mode::PARTY_ACTION;

	// フィールドの ショートカットで 開いたときは、メニューを とばして その画面へ
	directOpen_ = (startPage_ != StartPage::MENU);
	if (startPage_ == StartPage::PARTY)
	{
		menuCursor_ = MENU_PARTY;
		OpenParty();
	}
	else if (startPage_ == StartPage::BAG)
	{
		menuCursor_ = MENU_BAG;
		OpenBag();
	}
}

void PauseScene::OpenBag(void)
{
	// 前に 見ていた ポケットと 場所から ひらく
	bagPocket_ = std::max(0, std::min(g_lastPocket, POCKET_COUNT - 1));
	bagCursor_ = g_pocketCursor[bagPocket_];
	RefreshBagList();
	mode_ = Mode::BAG;
}

void PauseScene::OpenParty(void)
{
	if (party_ == nullptr || party_->GetCount() == 0)
	{
		ShowMessage({ "てもちの モンスターが いません" }, Mode::MENU);
	}
	else
	{
		partyCursor_ = 0;
		mode_ = Mode::PARTY;
	}
}

void PauseScene::Load(void)
{
}

void PauseScene::LoadEnd(void)
{
}

void PauseScene::Update(void)
{
	// ショートカットで 開いた 画面から もどったら、メニューを 出さずに フィールドへ
	if (directOpen_ && mode_ == Mode::MENU)
	{
		SceneManager::GetInstance()->PopScene();
		return;
	}

#ifdef _DEBUG
	// デバッグ：てもち画面で P を押すと、選んでいるモンスターに ふしぎなアメ（レベル+1）
	if ((mode_ == Mode::PARTY || mode_ == Mode::PARTY_ACTION || mode_ == Mode::PARTY_DETAIL)
		&& Trg(KEY_INPUT_P))
	{
		DebugRareCandy();
		return;
	}
#endif

	switch (mode_)
	{
	case Mode::MENU:			UpdateMenu();			break;
	case Mode::PARTY:			UpdateParty();			break;
	case Mode::PARTY_ACTION:	UpdatePartyAction();	break;
	case Mode::PARTY_DETAIL:	UpdatePartyDetail();	break;
	case Mode::PARTY_SWAP:		UpdatePartySwap();		break;
	case Mode::PARTY_HOLD:		UpdatePartyHold();		break;
	case Mode::PARTY_HOLD_SELECT:	UpdatePartyHoldSelect();	break;
	case Mode::PARTY_REMEMBER:	UpdatePartyRemember();	break;
	case Mode::PARTY_FORGET:	UpdatePartyForget();	break;
	case Mode::PARTY_FORGET_CONFIRM:	UpdatePartyForgetConfirm();	break;
	case Mode::LEARN_REPLACE:	UpdateLearnReplace();	break;
	case Mode::BAG:				UpdateBag();			break;
	case Mode::BAG_ACTION:		UpdateBagAction();		break;
	case Mode::BAG_TARGET:		UpdateBagTarget();		break;
	case Mode::BAG_GIVE:		UpdateBagGive();		break;
	case Mode::BAG_TOSS_COUNT:	UpdateBagTossCount();	break;
	case Mode::BAG_TOSS_CONFIRM:	UpdateBagTossConfirm();	break;
	case Mode::BAG_SORT:		UpdateBagSort();		break;
	case Mode::BAG_MOVE:		UpdateBagMove();		break;
	case Mode::TRAINER:			UpdateTrainer();		break;
	case Mode::OPTION:			UpdateOption();			break;
	case Mode::CONFIRM_TITLE:	UpdateConfirmTitle();	break;
	case Mode::HEAL_CONFIRM:	UpdateHealConfirm();	break;
	case Mode::MESSAGE:			UpdateMessage();		break;
	}
}

void PauseScene::Draw(void)
{
	if (directOpen_ && mode_ == Mode::MENU)
	{
		return;		// もうすぐ とじる（メニューを 一瞬 見せない）
	}

	// 後ろのゲーム画面を暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 127);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, BLACK, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	if (mode_ == Mode::MESSAGE)
	{
		DrawScreen(returnMode_);
		DrawMessage();
	}
	else
	{
		DrawScreen(mode_);
	}
}

void PauseScene::Release(void)
{
	for (auto& pair : images_)
	{
		if (pair.second >= 0)
		{
			DeleteGraph(pair.second);
		}
	}
	images_.clear();
}

// =============================================================
// 更新
// =============================================================

void PauseScene::UpdateMenu(void)
{
	// ESC・BackSpace のほか、TAB でも とじる（TAB で ひらいて TAB で とじられる）
	if (IsCancel() || WithSe(Trg(KEY_INPUT_TAB), SoundID::SE_CANCEL))
	{
		// メニューを閉じてゲームに戻る
		SceneManager::GetInstance()->PopScene();
		return;
	}

	MoveCursor(menuCursor_, MENU_COUNT);

	if (!IsDecide())
	{
		return;
	}

	switch (menuCursor_)
	{
	case MENU_PARTY:
		OpenParty();
		break;

	case MENU_BAG:
		OpenBag();
		break;

	case MENU_HEAL:
	{
		if (party_ == nullptr || party_->GetCount() == 0)
		{
			ShowMessage({ "てもちの モンスターが いません" }, Mode::MENU);
			break;
		}
		std::map<int, int> used;
		int healed = 0;
		int fainted = 0;
		bool needHeal = false;
		RunAutoHeal(false, used, healed, fainted, needHeal);	// ためしに 計算するだけ
		if (healed > 0)
		{
			healUsed_ = used;
			confirmCursor_ = 0;		// はい から
			mode_ = Mode::HEAL_CONFIRM;
		}
		else if (needHeal)
		{
			ShowMessage({ "かいふくの どうぐが たりません。", "ショップで やくそうを かっておこう！" }, Mode::MENU);
		}
		else if (fainted > 0)
		{
			ShowMessage({ "ひんしの モンスターは まとめて かいふく できません。", "いのちのめぶきを つかうか、せいどうで やすもう。" }, Mode::MENU);
		}
		else
		{
			ShowMessage({ "みんな げんき いっぱいです！" }, Mode::MENU);
		}
		break;
	}

	case MENU_BOX:
		// ボックス画面を重ねて開く（閉じるとこのメニューに戻る）
		if (data_ == nullptr || party_ == nullptr || box_ == nullptr)
		{
			ShowMessage({ "ボックスは いま つかえません" }, Mode::MENU);
		}
		else
		{
			auto boxScene = std::make_shared<BoxScene>();
			boxScene->Setup(data_, party_, box_);
			SceneManager::GetInstance()->PushScene(boxScene);
		}
		break;

	case MENU_DEX:
		// 図鑑画面を重ねて開く（閉じるとこのメニューに戻る）
		if (data_ == nullptr || dex_ == nullptr)
		{
			ShowMessage({ "ずかんは いま つかえません" }, Mode::MENU);
		}
		else
		{
			auto dexScene = std::make_shared<DexScene>();
			dexScene->Setup(data_, dex_);
			SceneManager::GetInstance()->PushScene(dexScene);
		}
		break;

	case MENU_NET:
		// つうしん画面を重ねて開く（こうかんの あとの セーブも わたす）
		if (data_ == nullptr || party_ == nullptr || box_ == nullptr)
		{
			ShowMessage({ "つうしんは いま つかえません" }, Mode::MENU);
		}
		else
		{
			auto netScene = std::make_shared<NetScene>();
			netScene->Setup(data_, party_, box_, saveFunc_, items_);
			SceneManager::GetInstance()->PushScene(netScene);
		}
		break;

	case MENU_MAP:
		SceneManager::GetInstance()->PushScene(std::make_shared<MapScene>(2));	// とんだら マップと メニューを 閉じる
		break;

	case MENU_TRAINER:
		mode_ = Mode::TRAINER;
		break;

	case MENU_SAVE:
		if (saveFunc_ && saveFunc_())
		{
			ShowMessage({ "セーブしました！" }, Mode::MENU);
		}
		else
		{
			ShowMessage({ "セーブに しっぱいしました…" }, Mode::MENU);
		}
		break;

	case MENU_OPTION:
		mode_ = Mode::OPTION;
		break;

	case MENU_TITLE:
		confirmCursor_ = 1;		// 誤操作を防ぐため「いいえ」から始める
		mode_ = Mode::CONFIRM_TITLE;
		break;
	}
}

void PauseScene::UpdateParty(void)
{
	// フィールドから N で ひらいたときは、もう一度 N で とじる
	if (directOpen_ && WithSe(Trg(KEY_INPUT_N), SoundID::SE_CANCEL))
	{
		SceneManager::GetInstance()->PopScene();
		return;
	}
	if (IsCancel())
	{
		mode_ = Mode::MENU;
		return;
	}

	MoveCursor(partyCursor_, party_->GetCount());

	if (IsDecide())
	{
		actionCursor_ = 0;
		mode_ = Mode::PARTY_ACTION;
	}
}

void PauseScene::UpdatePartyAction(void)
{
	if (IsCancel())
	{
		mode_ = Mode::PARTY;
		return;
	}

	MoveCursor(actionCursor_, ACTION_COUNT);

	if (!IsDecide())
	{
		return;
	}

	// タマゴに できるのは ならびかえ だけ
	{
		const MonsterInstance* egg = party_->Get(partyCursor_);
		if (egg != nullptr && egg->IsEgg() && actionCursor_ != ACTION_SWAP && actionCursor_ != ACTION_BACK)
		{
			std::string text = "なかから おとは しない。まだまだ じかんが かかりそう。";
			if (egg->eggSteps <= 250)		{ text = "なかから おとが きこえる！ もうすぐ うまれそう！"; }
			else if (egg->eggSteps <= 1000)	{ text = "ときどき うごいている。うまれるまで もう すこし。"; }
			else if (egg->eggSteps <= 2500)	{ text = "かすかに あたたかい。なにが うまれるのかしら？"; }
			ShowMessage({ "タマゴ", text }, Mode::PARTY_ACTION);
			return;
		}
	}

	switch (actionCursor_)
	{
	case ACTION_DETAIL:		// つよさを みる
		detailMoveCursor_ = 0;
		detailSwapFrom_ = -1;
		detailPage_ = 0;
		mode_ = Mode::PARTY_DETAIL;
		PlayPartyCry(data_, party_->Get(partyCursor_));
		break;

	case ACTION_HOLD:		// もちもの（道具を もたせる／とる）
		if (items_ == nullptr || inventory_ == nullptr)
		{
			ShowMessage({ "いまは もちものを さわれません" }, Mode::PARTY_ACTION);
		}
		else
		{
			holdCursor_ = 0;
			mode_ = Mode::PARTY_HOLD;
		}
		break;

	case ACTION_RENAME:		// なまえを かえる（ニックネーム）
	{
		MonsterInstance* mon = party_->Get(partyCursor_);
		if (mon != nullptr)
		{
			const int index = partyCursor_;
			auto scene = std::make_shared<NameInputScene>();
			scene->Setup(mon->nickname + "の あたらしい なまえは？", mon->nickname,
				[this, index](bool decided, const std::string& newName)
				{
					MonsterInstance* m = party_->Get(index);
					if (decided && m != nullptr)
					{
						m->nickname = newName;
					}
				});
			SceneManager::GetInstance()->PushScene(scene);
		}
		break;
	}

	case ACTION_SWAP:		// ならびかえ
		if (party_->GetCount() < 2)
		{
			ShowMessage({ "いれかえる あいてが いません" }, Mode::PARTY_ACTION);
		}
		else
		{
			swapFrom_ = partyCursor_;
			mode_ = Mode::PARTY_SWAP;
		}
		break;

	case ACTION_REMEMBER:	// わざを おもいだす
	{
		MonsterInstance* mon = party_->Get(partyCursor_);
		RefreshRememberList();
		if (mon == nullptr || rememberList_.empty())
		{
			ShowMessage({ (mon != nullptr ? mon->nickname : std::string("")) + "が おもいだせる わざは ありません" }, Mode::PARTY_ACTION);
		}
		else
		{
			rememberCursor_ = 0;
			mode_ = Mode::PARTY_REMEMBER;
		}
		break;
	}

	case ACTION_FORGET:		// わざを わすれる
	{
		MonsterInstance* mon = party_->Get(partyCursor_);
		if (mon == nullptr || MonsterGrowth::CountMoves(*mon) <= 1)
		{
			ShowMessage({ "わざが 1つしか ないので", "これ いじょう わすれさせられません" }, Mode::PARTY_ACTION);
		}
		else
		{
			forgetCursor_ = 0;
			mode_ = Mode::PARTY_FORGET;
		}
		break;
	}

	default:	// もどる
		mode_ = Mode::PARTY;
		break;
	}
}

void PauseScene::UpdatePartyDetail(void)
{
	const int count = party_->GetCount();

	// 左右で、ほかのモンスターのつよさに切り替える（ならびかえの とちゅうなら やめる）
	auto move = [this, count](int step)
		{
			for (int i = 0; i < count; i++)		// タマゴは とばす
			{
				partyCursor_ = (partyCursor_ + step + count) % count;
				if (!party_->Get(partyCursor_)->IsEgg())
				{
					break;
				}
			}
			PlayPartyCry(data_, party_->Get(partyCursor_));
		};
	if (Trg(KEY_INPUT_LEFT))
	{
		move(-1);
		detailMoveCursor_ = 0;
		detailSwapFrom_ = -1;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
	else if (Trg(KEY_INPUT_RIGHT))
	{
		move(1);
		detailMoveCursor_ = 0;
		detailSwapFrom_ = -1;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}

	// Q／E で ページを きりかえる（つよさ・わざ ⇔ のうりょく・どりょくち）
	if (Trg(KEY_INPUT_Q) || Trg(KEY_INPUT_E))
	{
		detailPage_ = 1 - detailPage_;
		detailSwapFrom_ = -1;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
	if (detailPage_ == 1)
	{
		if (IsCancel())
		{
			mode_ = Mode::PARTY_ACTION;
		}
		return;
	}

	// 上下で、わざを えらぶ（くわしい情報が 右に 出る）
	const std::vector<int> slots = DetailMoveSlots();
	const int moveCount = static_cast<int>(slots.size());
	MoveCursor(detailMoveCursor_, moveCount);

	// ESC：ならびかえの とちゅうなら やめる。そうでなければ もどる
	if (IsCancel())
	{
		if (detailSwapFrom_ >= 0)
		{
			detailSwapFrom_ = -1;
		}
		else
		{
			mode_ = Mode::PARTY_ACTION;
		}
		return;
	}

	// Enter：わざの ならびかえ（1つめを えらぶ → 2つめで 入れかえる）
	if (IsDecide() && moveCount >= 2)
	{
		if (detailSwapFrom_ < 0)
		{
			detailSwapFrom_ = detailMoveCursor_;
		}
		else if (detailSwapFrom_ == detailMoveCursor_)
		{
			detailSwapFrom_ = -1;	// おなじ わざを もう一度 えらんだら やめる
		}
		else if (MonsterInstance* mon = party_->Get(partyCursor_))
		{
			// わざと 残りPP を いっしょに 入れかえる
			std::swap(mon->moves[slots[detailSwapFrom_]], mon->moves[slots[detailMoveCursor_]]);
			detailSwapFrom_ = -1;
		}
	}
}

std::vector<int> PauseScene::DetailMoveSlots(void) const
{
	// 空きスロットと、Move.csv に ない わざは 出さないので、画面の 行と スロット番号は ずれることがある
	std::vector<int> slots;
	const MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr)
	{
		return slots;
	}
	for (int i = 0; i < static_cast<int>(mon->moves.size()); i++)
	{
		const MoveSlot& slot = mon->moves[i];
		if (slot.moveId != MonsterParty::MOVE_NONE && data_->GetMove(slot.moveId) != nullptr)
		{
			slots.push_back(i);
		}
	}
	return slots;
}

void PauseScene::UpdatePartySwap(void)
{
	if (IsCancel())
	{
		partyCursor_ = swapFrom_;
		mode_ = Mode::PARTY;
		return;
	}

	MoveCursor(partyCursor_, party_->GetCount());

	if (IsDecide())
	{
		if (partyCursor_ != swapFrom_)
		{
			party_->Swap(swapFrom_, partyCursor_);
		}
		mode_ = Mode::PARTY;
	}
}

void PauseScene::UpdateBag(void)
{
	// フィールドから B で ひらいたときは、もう一度 B で とじる（マップの M と おなじ）
	if (directOpen_ && WithSe(Trg(KEY_INPUT_B), SoundID::SE_CANCEL))
	{
		ClearPocketNew();
		SceneManager::GetInstance()->PopScene();
		return;
	}
	if (IsCancel())
	{
		ClearPocketNew();
		mode_ = Mode::MENU;
		return;
	}

	// ←→（Q／E）で ポケットを きりかえる
	if (Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_Q))
	{
		ChangeBagPocket(-1);
		return;
	}
	if (Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_E))
	{
		ChangeBagPocket(1);
		return;
	}

	MoveCursor(bagCursor_, static_cast<int>(bagList_.size()));
	g_lastPocket = bagPocket_;
	g_pocketCursor[bagPocket_] = bagCursor_;

	// R：ポケットの なかを ならびかえる
	if (bagList_.size() >= 2 && WithSe(Trg(KEY_INPUT_R), SoundID::SE_DECIDE))
	{
		bagSortCursor_ = 0;
		mode_ = Mode::BAG_SORT;
		return;
	}

	if (!IsDecide() || bagList_.empty())
	{
		return;
	}

	const ItemMasterData* item = (items_ != nullptr) ? items_->GetItem(SelectedBagItem()) : nullptr;
	if (item == nullptr)
	{
		return;
	}

	// えらんだ アイテムで できる ことだけ メニューに 出す
	const BagPocket pocket = Inventory::GetPocket(*item);
	bagActions_.clear();
	if (IsFieldUsable(*item))
	{
		bagActions_.push_back(BAG_ACT_USE);
	}
	if (pocket != BagPocket::KEY && pocket != BagPocket::SCROLL)
	{
		bagActions_.push_back(BAG_ACT_GIVE);
	}
	if (bagList_.size() >= 2)
	{
		bagActions_.push_back(BAG_ACT_MOVE);
	}
	if (pocket != BagPocket::KEY)
	{
		bagActions_.push_back(BAG_ACT_TOSS);
	}
	bagActions_.push_back(BAG_ACT_CANCEL);
	bagActionCursor_ = 0;
	mode_ = Mode::BAG_ACTION;
}

void PauseScene::UpdateBagAction(void)
{
	if (IsCancel())
	{
		mode_ = Mode::BAG;
		return;
	}
	MoveCursor(bagActionCursor_, static_cast<int>(bagActions_.size()));
	if (!IsDecide() || bagActions_.empty())
	{
		return;
	}

	const ItemMasterData* item = (items_ != nullptr) ? items_->GetItem(SelectedBagItem()) : nullptr;
	if (item == nullptr)
	{
		mode_ = Mode::BAG;
		return;
	}

	switch (bagActions_[bagActionCursor_])
	{
	case BAG_ACT_USE:
		mode_ = Mode::BAG;
		UseBagItem(*item);
		break;

	case BAG_ACT_GIVE:
		if (party_ == nullptr || party_->GetCount() == 0)
		{
			ShowMessage({ "もたせる あいてが いません" }, Mode::BAG);
		}
		else
		{
			usingItemId_ = item->id;
			targetCursor_ = 0;
			mode_ = Mode::BAG_GIVE;
		}
		break;

	case BAG_ACT_MOVE:
		bagMoveFrom_ = item->id;
		mode_ = Mode::BAG_MOVE;
		break;

	case BAG_ACT_TOSS:
		usingItemId_ = item->id;
		tossCount_ = 1;
		mode_ = Mode::BAG_TOSS_COUNT;
		break;

	default:	// やめる
		mode_ = Mode::BAG;
		break;
	}
}

// バッグで「つかう」を えらんだ
void PauseScene::UseBagItem(const ItemMasterData& itemRef)
{
	const ItemMasterData* item = &itemRef;
	if (item->category == ItemCategory::HOLD)
	{
		ShowMessage({ "モンスターに もたせる どうぐです", "バッグの「もたせる」で もたせてね" }, Mode::BAG);
	}
	else if (!IsFieldUsable(*item))
	{
		ShowMessage({ "それは ここでは つかえない！" }, Mode::BAG);
	}
	else if (item->effect == ItemEffect::REPEL)
	{
		if (onRepel_ && onRepel_(item->effectValue))
		{
			const std::string name = item->name;
			inventory_->Remove(item->id);
			RefreshBagList();
			bagCursor_ = std::min(bagCursor_, std::max(0, static_cast<int>(bagList_.size()) - 1));
			ShowMessage({ name + "を つかった！", "しばらく よわい 野生の モンスターが よってこない" }, Mode::BAG);
		}
		else
		{
			ShowMessage({ "まえに つかった おふだの", "こうかが まだ のこっている！" }, Mode::BAG);
		}
	}
	else if (party_ == nullptr || party_->GetCount() == 0)
	{
		ShowMessage({ "つかう あいてが いません" }, Mode::BAG);
	}
	else
	{
		usingItemId_ = item->id;
		targetCursor_ = 0;
		mode_ = Mode::BAG_TARGET;
	}
}

// もたせる 相手を えらぶ
void PauseScene::UpdateBagGive(void)
{
	if (IsCancel())
	{
		mode_ = Mode::BAG;
		return;
	}
	MoveCursor(targetCursor_, party_->GetCount());
	if (!IsDecide())
	{
		return;
	}

	MonsterInstance* mon = party_->Get(targetCursor_);
	const ItemMasterData* item = (items_ != nullptr) ? items_->GetItem(usingItemId_) : nullptr;
	if (mon == nullptr || item == nullptr || inventory_ == nullptr)
	{
		mode_ = Mode::BAG;
		return;
	}
	if (mon->IsEgg())
	{
		ShowMessage({ "タマゴには もたせられない！" }, Mode::BAG_GIVE);
		return;
	}
	if (mon->heldItemId == item->id)
	{
		ShowMessage({ mon->nickname + "は すでに " + item->name + "を もっています" }, Mode::BAG_GIVE);
		return;
	}
	const ItemMasterData* old = (mon->heldItemId > 0) ? items_->GetItem(mon->heldItemId) : nullptr;
	if (old != nullptr && inventory_->GetCount(old->id) >= Inventory::COUNT_MAX)
	{
		ShowMessage({ "バッグの " + old->name + "が いっぱいで", "いれかえられない！" }, Mode::BAG_GIVE);
		return;
	}
	if (!inventory_->Remove(item->id, 1))
	{
		mode_ = Mode::BAG;
		return;
	}

	std::vector<std::string> lines;
	// すでに持っていたら、それはバッグに もどす（入れかえ）
	if (old != nullptr)
	{
		inventory_->Add(old->id, 1);
		lines.push_back(mon->nickname + "から " + old->name + "を あずかって");
	}
	mon->heldItemId = item->id;
	lines.push_back(mon->nickname + "に " + item->name + "を もたせた！");
	RefreshBagList();
	ShowMessage(lines, Mode::BAG);
}

// すてる 数を えらぶ（↑↓：1こずつ　←→：10こずつ）
void PauseScene::UpdateBagTossCount(void)
{
	if (IsCancel())
	{
		mode_ = Mode::BAG;
		return;
	}
	const int have = (inventory_ != nullptr) ? inventory_->GetCount(usingItemId_) : 0;
	if (have <= 0)
	{
		mode_ = Mode::BAG;
		return;
	}

	const int before = tossCount_;
	if (Rep(KEY_INPUT_UP))
	{
		tossCount_ = (tossCount_ >= have) ? 1 : tossCount_ + 1;
	}
	else if (Rep(KEY_INPUT_DOWN))
	{
		tossCount_ = (tossCount_ <= 1) ? have : tossCount_ - 1;
	}
	else if (Rep(KEY_INPUT_RIGHT))
	{
		tossCount_ = std::min(have, tossCount_ + TOSS_STEP);
	}
	else if (Rep(KEY_INPUT_LEFT))
	{
		tossCount_ = std::max(1, tossCount_ - TOSS_STEP);
	}
	tossCount_ = std::max(1, std::min(tossCount_, have));
	if (tossCount_ != before)
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}

	if (IsDecide())
	{
		confirmCursor_ = 1;		// うっかり すてないように「いいえ」から
		mode_ = Mode::BAG_TOSS_CONFIRM;
	}
}

void PauseScene::UpdateBagTossConfirm(void)
{
	if (IsCancel())
	{
		mode_ = Mode::BAG_TOSS_COUNT;
		return;
	}
	if (Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_DOWN))
	{
		confirmCursor_ = 1 - confirmCursor_;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
	if (!IsDecide())
	{
		return;
	}
	if (confirmCursor_ != 0)
	{
		mode_ = Mode::BAG_TOSS_COUNT;
		return;
	}

	const ItemMasterData* item = (items_ != nullptr) ? items_->GetItem(usingItemId_) : nullptr;
	if (item == nullptr || inventory_ == nullptr || !inventory_->Remove(usingItemId_, tossCount_))
	{
		mode_ = Mode::BAG;
		return;
	}
	const std::string name = item->name;
	RefreshBagList();
	ShowMessage({ name + "を " + std::to_string(tossCount_) + "こ すてた" }, Mode::BAG);
}

// ポケットの なかを まとめて ならびかえる
void PauseScene::UpdateBagSort(void)
{
	if (IsCancel())
	{
		mode_ = Mode::BAG;
		return;
	}
	MoveCursor(bagSortCursor_, SORT_COUNT);
	if (!IsDecide())
	{
		return;
	}

	if (bagSortCursor_ < SORT_COUNT - 1 && inventory_ != nullptr && items_ != nullptr)
	{
		static const Inventory::SortType TYPES[SORT_COUNT - 1] =
		{
			Inventory::SortType::NUMBER, Inventory::SortType::NAME, Inventory::SortType::COUNT_DESC,
		};
		inventory_->SortPocket(*items_, static_cast<BagPocket>(bagPocket_), TYPES[bagSortCursor_]);
		bagCursor_ = 0;
		RefreshBagList();
	}
	mode_ = Mode::BAG;
}

// いどう：えらんだ アイテムを カーソルの 場所へ うごかす
void PauseScene::UpdateBagMove(void)
{
	auto indexOf = [this](int id)
		{
			auto it = std::find(bagList_.begin(), bagList_.end(), id);
			return (it != bagList_.end()) ? static_cast<int>(it - bagList_.begin()) : -1;
		};

	const int from = indexOf(bagMoveFrom_);
	if (from < 0)
	{
		mode_ = Mode::BAG;
		return;
	}
	if (IsCancel())
	{
		bagCursor_ = from;
		mode_ = Mode::BAG;
		return;
	}

	const int total = static_cast<int>(bagList_.size());
	MoveCursor(bagCursor_, total);
	if (!IsDecide())
	{
		return;
	}

	const int to = bagCursor_;
	if (to != from && inventory_ != nullptr)
	{
		// 下へ うごかす ときは カーソルの アイテムの うしろ、上へ うごかす ときは まえに 入れる
		int beforeId = 0;
		if (to > from)
		{
			beforeId = (to + 1 < total) ? bagList_[to + 1] : 0;
		}
		else
		{
			beforeId = bagList_[to];
		}
		inventory_->MoveInPocket(bagMoveFrom_, beforeId);
		RefreshBagList();
		const int moved = indexOf(bagMoveFrom_);
		bagCursor_ = (moved >= 0) ? moved : 0;
	}
	g_pocketCursor[bagPocket_] = bagCursor_;
	mode_ = Mode::BAG;
}

void PauseScene::ChangeBagPocket(int dir)
{
	ClearPocketNew();
	g_pocketCursor[bagPocket_] = bagCursor_;
	bagPocket_ = (bagPocket_ + dir + POCKET_COUNT) % POCKET_COUNT;
	bagCursor_ = g_pocketCursor[bagPocket_];
	RefreshBagList();
	g_lastPocket = bagPocket_;
	AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
}

void PauseScene::ClearPocketNew(void)
{
	if (inventory_ == nullptr)
	{
		return;
	}
	for (int id : bagList_)
	{
		inventory_->ClearNew(id);
	}
}

int PauseScene::SelectedBagItem(void) const
{
	if (bagCursor_ < 0 || bagCursor_ >= static_cast<int>(bagList_.size()))
	{
		return 0;
	}
	return bagList_[bagCursor_];
}

void PauseScene::UpdateBagTarget(void)
{
	if (IsCancel())
	{
		mode_ = Mode::BAG;
		return;
	}

	MoveCursor(targetCursor_, party_->GetCount());

	if (IsDecide())
	{
		UseItemOnTarget();
	}
}

void PauseScene::UpdateOption(void)
{
	// ↑↓で項目、←→で変える（音量は10ずつ）。Enter／ESCで保存してもどる
	MoveCursor(optionCursor_, OPTION_COUNT);

	int dir = 0;
	if (Rep(KEY_INPUT_LEFT))
	{
		dir = -1;
	}
	else if (Rep(KEY_INPUT_RIGHT))
	{
		dir = 1;
	}
	if (dir != 0)
	{
		AudioManager* sound = AudioManager::GetInstance();
		GameConfig& config = GameConfig::GetInstance();
		switch (optionCursor_)
		{
		case 0:	sound->SetBgmVolume(sound->GetBgmVolume() + dir * 10);	break;
		case 1:	sound->SetSeVolume(sound->GetSeVolume() + dir * 10);		break;
		case 2:	config.SetTextSpeed(config.GetTextSpeed() + dir);			break;	// おそい／ふつう／はやい
		case 3:	config.SetMoveEffectOn(dir < 0);							break;	// ←：みる　→：みない
		case 4:	config.SetBattleStyle(dir < 0 ? GameConfig::BATTLE_STYLE_SHIFT : GameConfig::BATTLE_STYLE_SET);	break;	// ←：いれかえ　→：かちぬき
		}
		sound->PlaySE(SoundID::SE_CURSOR);		// SEの音量を確かめられるように
	}

	if (IsCancel() || IsDecide())
	{
		GameConfig::GetInstance().Save();
		mode_ = Mode::MENU;
	}
}

void PauseScene::UpdateTrainer(void)
{
	if (IsCancel())
	{
		mode_ = Mode::MENU;
		return;
	}

	// Enter：主人公の 名前を かえる
	if (IsDecide())
	{
		auto scene = std::make_shared<NameInputScene>();
		scene->Setup("あなたの なまえは？", PlayerProfile::GetName(),
			[](bool decided, const std::string& name)
			{
				if (decided)
				{
					PlayerProfile::SetName(name);
				}
			});
		SceneManager::GetInstance()->PushScene(scene);
	}
}

void PauseScene::UpdateHealConfirm(void)
{
	if (IsCancel())
	{
		mode_ = Mode::MENU;
		return;
	}
	if (Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_DOWN))
	{
		confirmCursor_ = 1 - confirmCursor_;
	}
	if (!IsDecide())
	{
		return;
	}
	if (confirmCursor_ != 0)
	{
		mode_ = Mode::MENU;
		return;
	}

	// ほんとうに つかう
	std::map<int, int> used;
	int healed = 0;
	int fainted = 0;
	bool needHeal = false;
	RunAutoHeal(true, used, healed, fainted, needHeal);
	AudioManager::GetInstance()->PlaySE(SoundID::SE_HEAL);

	std::vector<std::string> lines;
	lines.push_back(std::to_string(healed) + "ひきを かいふくした！");
	if (fainted > 0)
	{
		lines.push_back("（ひんしの " + std::to_string(fainted) + "ひきは そのまま です）");
	}
	ShowMessage(lines, Mode::MENU);
}

void PauseScene::RunAutoHeal(bool apply, std::map<int, int>& used, int& healed, int& fainted, bool& needHeal)
{
	used.clear();
	healed = 0;
	fainted = 0;
	needHeal = false;
	if (party_ == nullptr || data_ == nullptr || items_ == nullptr || inventory_ == nullptr)
	{
		return;
	}

	// フィールドで つかえる 回復の どうぐ
	std::vector<const ItemMasterData*> hpItems;		// HPを かいふく（効果値の 小さい 順）
	std::vector<const ItemMasterData*> cureItems;	// じょうたいいじょうを なおす（その 状態 専用 → ばんのうやくそう の 順）
	for (const auto& kv : inventory_->GetAll())
	{
		const ItemMasterData* item = items_->GetItem(kv.first);
		if (item == nullptr || kv.second <= 0 || !item->usableInField)
		{
			continue;
		}
		if (item->effect == ItemEffect::HEAL_HP)
		{
			hpItems.push_back(item);
		}
		else if (item->effect == ItemEffect::CURE_STATUS)
		{
			cureItems.push_back(item);
		}
	}
	std::sort(hpItems.begin(), hpItems.end(),
		[](const ItemMasterData* a, const ItemMasterData* b) { return a->effectValue < b->effectValue; });
	std::sort(cureItems.begin(), cureItems.end(),
		[](const ItemMasterData* a, const ItemMasterData* b)
		{
			const bool aAll = (a->cureTarget == StatusAilment::NONE);
			const bool bAll = (b->cureTarget == StatusAilment::NONE);
			if (aAll != bAll)
			{
				return !aAll;		// 専用の くすりを 先に つかう
			}
			return a->price < b->price;
		});

	// のこり（もっている 数 － つかう 予定の 数）
	auto left = [this, &used](int id)
		{
			auto it = used.find(id);
			return inventory_->GetCount(id) - ((it != used.end()) ? it->second : 0);
		};

	for (int i = 0; i < party_->GetCount(); i++)
	{
		MonsterInstance* real = party_->Get(i);
		if (real == nullptr)
		{
			continue;
		}
		MonsterInstance work = *real;					// ためすときは コピーで
		MonsterInstance& mon = apply ? *real : work;
		if (mon.IsEgg())
		{
			continue;
		}
		if (mon.currentHp <= 0)
		{
			fainted++;
			continue;
		}

		const int maxHp = MonsterParty::GetMaxHp(*data_, mon);
		if (mon.currentHp < maxHp || mon.ailment != StatusAilment::NONE)
		{
			needHeal = true;
		}
		bool changed = false;

		// じょうたいいじょう
		if (mon.ailment != StatusAilment::NONE)
		{
			for (const ItemMasterData* cure : cureItems)
			{
				if (left(cure->id) <= 0)
				{
					continue;
				}
				if (cure->cureTarget != StatusAilment::NONE && cure->cureTarget != mon.ailment)
				{
					continue;
				}
				std::string msg;
				if (ItemUse::ApplyToMonster(*data_, *cure, mon, msg))
				{
					used[cure->id]++;
					changed = true;
				}
				break;
			}
		}

		// HP：たりない ぶんを うめられる いちばん 小さい くすり。なければ いちばん 大きい くすり
		for (int guard = 0; guard < 99 && mon.currentHp < maxHp; guard++)
		{
			const int missing = maxHp - mon.currentHp;
			const ItemMasterData* pick = nullptr;
			for (const ItemMasterData* item : hpItems)
			{
				if (left(item->id) <= 0)
				{
					continue;
				}
				pick = item;
				if (item->effectValue >= missing)
				{
					break;
				}
			}
			if (pick == nullptr)
			{
				break;		// もう くすりが ない
			}
			std::string msg;
			if (!ItemUse::ApplyToMonster(*data_, *pick, mon, msg))
			{
				break;
			}
			used[pick->id]++;
			changed = true;
		}

		if (changed)
		{
			healed++;
		}
	}

	// ほんとうに つかったら バッグから へらす
	if (apply)
	{
		for (const auto& kv : used)
		{
			const ItemMasterData* item = items_->GetItem(kv.first);
			if (item != nullptr && item->consumable && kv.second > 0)
			{
				inventory_->Remove(kv.first, kv.second);
			}
		}
	}
}

void PauseScene::UpdateConfirmTitle(void)
{
	if (IsCancel())
	{
		mode_ = Mode::MENU;
		return;
	}

	if (Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_DOWN))
	{
		confirmCursor_ = 1 - confirmCursor_;
	}

	if (!IsDecide())
	{
		return;
	}

	if (confirmCursor_ == 0)
	{
		// タイトルへ戻る（ゲーム画面も含めて全シーンを解放してから切り替える）
		SceneManager::GetInstance()->ChangeSceneAll(std::make_shared<TitleScene>());
	}
	else
	{
		mode_ = Mode::MENU;
	}
}

void PauseScene::UpdateMessage(void)
{
	if (IsDecide() || IsCancel())
	{
		// 次のページがあれば出す。なければ元の画面へ
		if (!msgPages_.empty())
		{
			msg_ = msgPages_.front();
			msgPages_.pop_front();
		}
		else
		{
			mode_ = returnMode_;
		}
	}
}

void PauseScene::MoveCursor(int& cursor, int count)
{
	if (count <= 0)
	{
		cursor = 0;
		return;
	}

	if (Rep(KEY_INPUT_UP))
	{
		cursor = (cursor + count - 1) % count;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
	else if (Rep(KEY_INPUT_DOWN))
	{
		cursor = (cursor + 1) % count;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
}

void PauseScene::ShowMessage(const std::vector<std::string>& lines, Mode returnMode)
{
	msgPages_.clear();
	msg_ = lines;
	returnMode_ = returnMode;
	mode_ = Mode::MESSAGE;
}

void PauseScene::ShowMessages(const std::vector<std::vector<std::string>>& pages, Mode returnMode)
{
	if (pages.empty())
	{
		mode_ = returnMode;
		return;
	}
	ShowMessage(pages.front(), returnMode);
	msgPages_.assign(pages.begin() + 1, pages.end());
}

// ---------- てもちの「もちもの」 ----------

void PauseScene::UpdatePartyHold(void)
{
	if (IsCancel())
	{
		mode_ = Mode::PARTY_ACTION;
		return;
	}
	MoveCursor(holdCursor_, HOLD_COUNT);
	if (!IsDecide())
	{
		return;
	}

	MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr)
	{
		mode_ = Mode::PARTY;
		return;
	}

	switch (holdCursor_)
	{
	case 0:		// もたせる
		RefreshHoldList();
		if (holdList_.empty())
		{
			ShowMessage({ "もたせられる どうぐを もっていません" }, Mode::PARTY_HOLD);
		}
		else
		{
			holdSelectCursor_ = 0;
			mode_ = Mode::PARTY_HOLD_SELECT;
		}
		break;

	case 1:		// とる（バッグに もどす）
	{
		const ItemMasterData* held = (mon->heldItemId > 0) ? items_->GetItem(mon->heldItemId) : nullptr;
		if (held == nullptr)
		{
			mon->heldItemId = 0;
			ShowMessage({ mon->nickname + "は なにも もっていません" }, Mode::PARTY_HOLD);
		}
		else if (inventory_->GetCount(held->id) >= Inventory::COUNT_MAX)
		{
			ShowMessage({ "バッグの " + held->name + "が いっぱいで", "あずかれない！" }, Mode::PARTY_HOLD);
		}
		else
		{
			inventory_->Add(held->id, 1);
			mon->heldItemId = 0;
			ShowMessage({ mon->nickname + "から " + held->name + "を あずかった" }, Mode::PARTY_HOLD);
		}
		break;
	}

	default:	// もどる
		mode_ = Mode::PARTY_ACTION;
		break;
	}
}

void PauseScene::UpdatePartyHoldSelect(void)
{
	if (IsCancel())
	{
		mode_ = Mode::PARTY_HOLD;
		return;
	}
	MoveCursor(holdSelectCursor_, static_cast<int>(holdList_.size()));
	if (!IsDecide() || holdList_.empty())
	{
		return;
	}

	MonsterInstance* mon = party_->Get(partyCursor_);
	const ItemMasterData* item = items_->GetItem(holdList_[holdSelectCursor_]);
	if (mon == nullptr || item == nullptr || !inventory_->Remove(item->id, 1))
	{
		mode_ = Mode::PARTY_HOLD;
		return;
	}

	std::vector<std::string> lines;
	// すでに持っていたら、それはバッグに もどす（入れかえ）
	if (mon->heldItemId > 0)
	{
		const ItemMasterData* old = items_->GetItem(mon->heldItemId);
		if (old != nullptr)
		{
			inventory_->Add(old->id, 1);
			lines.push_back(old->name + "を バッグに もどして");
		}
	}
	mon->heldItemId = item->id;
	lines.push_back(mon->nickname + "に " + item->name + "を もたせた！");
	ShowMessage(lines, Mode::PARTY_HOLD);
}

void PauseScene::RefreshHoldList(void)
{
	holdList_.clear();
	if (items_ == nullptr || inventory_ == nullptr)
	{
		return;
	}
	for (int id : inventory_->GetOrder())	// バッグの ならび順で 出す
	{
		const ItemMasterData* item = items_->GetItem(id);
		if (item != nullptr && item->category == ItemCategory::HOLD && inventory_->GetCount(id) > 0)
		{
			holdList_.push_back(id);
		}
	}
}

void PauseScene::DrawPartyHold(void)
{
	const int x1 = SX(400);
	const int y1 = SY(260);
	DrawWindow(x1, y1, SX(620), y1 + SY(60 + HOLD_COUNT * 36));

	// いま持っているもの
	const MonsterInstance* mon = party_->Get(partyCursor_);
	const ItemMasterData* held = (mon != nullptr && mon->heldItemId > 0 && items_ != nullptr) ? items_->GetItem(mon->heldItemId) : nullptr;
	DrawFormatString(x1 + SX(14), y1 + SY(12), UiSkin::TEXT_SUB, "もちもの： %s", held != nullptr ? held->name.c_str() : "なし");

	for (int i = 0; i < HOLD_COUNT; i++)
	{
		const int y = y1 + SY(46 + i * 36);
		if (i == holdCursor_)
		{
			UiSkin::DrawSelectRow(x1 + SX(26), y, SX(606));
			UiSkin::DrawCursor(x1 + SX(12), y);
		}
		DrawFormatString(x1 + SX(34), y, UiSkin::TEXT, "%s", HOLD_LABELS[i]);
	}
}

void PauseScene::DrawPartyHoldSelect(void)
{
	DrawWindow(SX(20), SY(20), SX(620), SY(460));
	DrawFormatString(SX(36), SY(30), UiSkin::TEXT, "なにを もたせますか？");

	const int total = static_cast<int>(holdList_.size());
	int top = holdSelectCursor_ - BAG_VISIBLE / 2;
	top = std::max(0, std::min(top, total - BAG_VISIBLE));
	for (int row = 0; row < BAG_VISIBLE && top + row < total; row++)
	{
		const int index = top + row;
		const ItemMasterData* item = items_->GetItem(holdList_[index]);
		if (item == nullptr)
		{
			continue;
		}
		const int y = SY(70 + row * 36);
		if (index == holdSelectCursor_)
		{
			UiSkin::DrawSelectRow(SX(54), y, SX(560));
			UiSkin::DrawCursor(SX(40), y);
		}
		DrawFormatString(SX(64), y, UiSkin::TEXT, "%s", item->name.c_str());
		DrawFormatString(SX(520), y, UiSkin::TEXT, "x%d", inventory_->GetCount(item->id));
	}

	// 説明
	if (!holdList_.empty())
	{
		const ItemMasterData* sel = items_->GetItem(holdList_[holdSelectCursor_]);
		if (sel != nullptr)
		{
			DrawFormatString(SX(40), SY(380), UiSkin::TEXT, "%s", sel->description.c_str());
		}
	}
	DrawFormatString(SX(40), SY(430), UiSkin::TEXT_SUB, "Enter：もたせる　ESC：もどる");
}

// ---------- てもちの「わざを おもいだす」「わざを わすれる」 ----------

void PauseScene::RefreshRememberList(void)
{
	rememberList_.clear();
	const MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr || data_ == nullptr)
	{
		return;
	}
	for (const LearnEntry& e : MonsterGrowth::GetRememberableMoves(*data_, *mon))
	{
		RememberItem item;
		item.moveId = e.moveId;
		item.level = e.level;
		rememberList_.push_back(item);
	}
	const int last = std::max(0, static_cast<int>(rememberList_.size()) - 1);
	rememberCursor_ = std::min(rememberCursor_, last);
}

void PauseScene::UpdatePartyRemember(void)
{
	if (IsCancel())
	{
		mode_ = Mode::PARTY_ACTION;
		return;
	}

	MoveCursor(rememberCursor_, static_cast<int>(rememberList_.size()));

	if (!IsDecide() || rememberList_.empty())
	{
		return;
	}

	MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr)
	{
		mode_ = Mode::PARTY;
		return;
	}

	const int moveId = rememberList_[rememberCursor_].moveId;
	if (MonsterGrowth::LearnMove(*data_, *mon, moveId))
	{
		// 空きスロットがあったので そのまま おぼえた
		RefreshRememberList();
		ShowMessage({ mon->nickname + "は " + MoveName(data_, moveId) + "を おもいだした！" }, Mode::PARTY_REMEMBER);
	}
	else
	{
		// 技が いっぱい：忘れる技を えらばせる
		learnQueue_.clear();
		learnQueue_.push_back(moveId);
		StartLearnReplace(Mode::PARTY_REMEMBER);
	}
}

void PauseScene::UpdatePartyForget(void)
{
	if (IsCancel())
	{
		mode_ = Mode::PARTY_ACTION;
		return;
	}

	const std::vector<int> slots = DetailMoveSlots();
	MoveCursor(forgetCursor_, static_cast<int>(slots.size()));

	if (!IsDecide() || slots.empty())
	{
		return;
	}

	if (slots.size() <= 1)
	{
		ShowMessage({ "わざが 1つしか ないので", "これ いじょう わすれさせられません" }, Mode::PARTY_FORGET);
		return;
	}
	confirmCursor_ = 1;		// 誤操作を防ぐため「いいえ」から始める
	mode_ = Mode::PARTY_FORGET_CONFIRM;
}

void PauseScene::UpdatePartyForgetConfirm(void)
{
	if (IsCancel())
	{
		mode_ = Mode::PARTY_FORGET;
		return;
	}

	if (Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_DOWN))
	{
		confirmCursor_ = 1 - confirmCursor_;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}

	if (!IsDecide())
	{
		return;
	}

	if (confirmCursor_ != 0)
	{
		mode_ = Mode::PARTY_FORGET;		// いいえ
		return;
	}

	MonsterInstance* mon = party_->Get(partyCursor_);
	const std::vector<int> slots = DetailMoveSlots();
	if (mon == nullptr || forgetCursor_ < 0 || forgetCursor_ >= static_cast<int>(slots.size()))
	{
		mode_ = Mode::PARTY_FORGET;
		return;
	}

	const int slot = slots[forgetCursor_];
	const std::string name = MoveName(data_, mon->moves[slot].moveId);
	if (MonsterGrowth::ForgetMove(*mon, slot))
	{
		const int last = std::max(0, static_cast<int>(DetailMoveSlots().size()) - 1);
		forgetCursor_ = std::min(forgetCursor_, last);
		ShowMessage({ mon->nickname + "は " + name + "を", "きれいに わすれた！" }, Mode::PARTY_FORGET);
	}
	else
	{
		ShowMessage({ "わざが 1つしか ないので", "これ いじょう わすれさせられません" }, Mode::PARTY_FORGET);
	}
}

void PauseScene::StartLearnReplace(Mode returnMode)
{
	learnReturnMode_ = returnMode;
	learnCursor_ = 0;
	mode_ = learnQueue_.empty() ? returnMode : Mode::LEARN_REPLACE;
}

void PauseScene::UpdateLearnReplace(void)
{
	MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr || learnQueue_.empty())
	{
		learnQueue_.clear();
		mode_ = learnReturnMode_;
		return;
	}

	MoveCursor(learnCursor_, LEARN_GIVE_UP + 1);	// 0～3：忘れる技　4：あきらめる

	// ESC は「あきらめる」にカーソルを移すだけ（うっかり あきらめないように）
	if (IsCancel())
	{
		learnCursor_ = LEARN_GIVE_UP;
		return;
	}
	if (!IsDecide())
	{
		return;
	}

	const int newMoveId = learnQueue_.front();
	learnQueue_.pop_front();
	const std::string newName = MoveName(data_, newMoveId);

	std::vector<std::string> lines;
	if (learnCursor_ < LEARN_GIVE_UP)
	{
		const int oldMoveId = mon->moves[learnCursor_].moveId;
		const bool hadMove = (oldMoveId != MonsterParty::MOVE_NONE);
		const std::string oldName = MoveName(data_, oldMoveId);
		if (MonsterGrowth::ReplaceMove(*data_, *mon, learnCursor_, newMoveId))
		{
			if (hadMove)
			{
				lines = { mon->nickname + "は " + oldName + "を わすれて", newName + "を おぼえた！" };
			}
			else
			{
				lines = { mon->nickname + "は " + newName + "を おぼえた！" };
			}
		}
		else
		{
			lines = { mon->nickname + "は " + newName + "を おぼえなかった。" };
		}
	}
	else
	{
		lines = { mon->nickname + "は " + newName + "を", "おぼえるのを あきらめた。" };
	}

	// 思い出す画面に もどるなら、一覧を 作り直しておく（忘れた技が 一覧に もどる）
	if (learnReturnMode_ == Mode::PARTY_REMEMBER)
	{
		RefreshRememberList();
	}

	learnCursor_ = 0;
	ShowMessage(lines, learnQueue_.empty() ? learnReturnMode_ : Mode::LEARN_REPLACE);
}

#ifdef _DEBUG
void PauseScene::DebugRareCandy(void)
{
	MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr || data_ == nullptr)
	{
		return;
	}

	const Mode back = mode_;
	const std::string nick = mon->nickname;
	std::vector<std::vector<std::string>> pages;
	if (mon->IsEgg())
	{
		mon->eggSteps = 1;		// タマゴなら つぎの 1歩で かえる
		ShowMessage({ "[DEBUG] タマゴが もうすぐ かえる！" }, back);
		return;
	}

	if (mon->level >= MonsterParty::LEVEL_MAX)
	{
		ShowMessage({ "[DEBUG] ふしぎなアメを つかった！", nick + "の レベルは もう あがらない！" }, back);
		return;
	}

	const GrowthResult r = MonsterGrowth::LevelUpOnce(*data_, *mon);
	if (r.newLevel <= r.oldLevel)
	{
		ShowMessage({ "[DEBUG] ふしぎなアメを つかった！", "しかし なにも おこらなかった！" }, back);
		return;
	}

	AudioManager::GetInstance()->PlaySE(SoundID::SE_LEVELUP);
	pages.push_back({ "[DEBUG] ふしぎなアメを つかった！", nick + "は レベル" + std::to_string(r.newLevel) + "に あがった！" });
	for (int id : r.learnedMoves)
	{
		pages.push_back({ nick + "は " + MoveName(data_, id) + "を おぼえた！" });
	}
	std::vector<int> pending = r.pendingMoves;

	// レベル進化（アイテム進化は ここでは あつかわない）
	const MonsterMasterData* master = data_->GetMonster(mon->monsterId);
	const Evolution* evo = nullptr;
	if (master != nullptr)
	{
		for (const Evolution& e : master->evolutions)
		{
			if (MonsterGrowth::CanEvolveByLevel(e, *mon) && data_->GetMonster(e.toId) != nullptr)
			{
				evo = &e;
				break;
			}
		}
	}
	if (evo != nullptr)
	{
		const int toId = evo->toId;
		if (MonsterGrowth::Evolve(*data_, *mon, toId))
		{
			AudioManager::GetInstance()->PlaySE(SoundID::SE_LEVELUP);
			pages.push_back({ "おや…？ " + nick + "の ようすが…！", "おめでとう！ " + nick + "は " + data_->GetMonster(toId)->name + "に しんかした！" });

			// 進化後の種族が このレベルで 覚える技
			const GrowthResult evoMoves = MonsterGrowth::LearnMovesAtLevel(*data_, *mon, mon->level);
			for (int id : evoMoves.learnedMoves)
			{
				pages.push_back({ mon->nickname + "は " + MoveName(data_, id) + "を おぼえた！" });
			}
			for (int id : evoMoves.pendingMoves)
			{
				if (std::find(pending.begin(), pending.end(), id) == pending.end())
				{
					pending.push_back(id);
				}
			}
		}
	}

	// 技が いっぱいで 覚えられなかった技は、メッセージのあとに 忘れる技を えらばせる
	detailMoveCursor_ = 0;
	detailSwapFrom_ = -1;
	learnQueue_.assign(pending.begin(), pending.end());
	if (learnQueue_.empty())
	{
		ShowMessages(pages, back);
	}
	else
	{
		learnReturnMode_ = back;
		learnCursor_ = 0;
		ShowMessages(pages, Mode::LEARN_REPLACE);
	}
}
#endif

void PauseScene::DrawPartyRemember(void)
{
	DrawWindow(SX(20), SY(20), SX(620), SY(460));

	const MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr)
	{
		return;
	}
	DrawFormatString(SX(36), SY(30), UiSkin::TEXT, "%sに どの わざを おもいださせますか？", mon->nickname.c_str());
	UiSkin::DrawDivider(SX(36), SY(54), SX(604));

	const int total = static_cast<int>(rememberList_.size());
	if (total == 0)
	{
		DrawFormatString(SX(60), SY(80), UiSkin::TEXT_SUB, "おもいだせる わざは ありません");
	}

	// 左：一覧（スクロール）
	int top = rememberCursor_ - MOVE_LIST_VISIBLE / 2;
	top = std::max(0, std::min(top, total - MOVE_LIST_VISIBLE));
	for (int row = 0; row < MOVE_LIST_VISIBLE && top + row < total; row++)
	{
		const int index = top + row;
		const RememberItem& item = rememberList_[index];
		const MoveData* move = data_->GetMove(item.moveId);
		if (move == nullptr)
		{
			continue;
		}
		const int y = SY(66 + row * 32);
		if (index == rememberCursor_)
		{
			UiSkin::DrawSelectRow(SX(54), y, SX(300));
			UiSkin::DrawCursor(SX(40), y);
		}
		DrawFormatString(SX(60), y, UiSkin::TEXT_SUB, "Lv%d", item.level);
		DrawFormatString(SX(120), y, UiSkin::TEXT, "%s", move->name.c_str());
		DrawFormatString(SX(240), y, UiSkin::TEXT, "PP %d", move->pp);
	}
	if (top > 0)
	{
		UiSkin::DrawScrollArrow(SX(290), SY(60), true);
	}
	if (top + MOVE_LIST_VISIBLE < total)
	{
		UiSkin::DrawScrollArrow(SX(290), SY(66 + MOVE_LIST_VISIBLE * 32 - 20), false);
	}

	UiSkin::DrawDividerV(SX(310), SY(62), SY(418));

	// 右上：えらんでいる わざの くわしい情報
	if (total > 0)
	{
		const MoveData* sel = data_->GetMove(rememberList_[rememberCursor_].moveId);
		if (sel != nullptr)
		{
			DrawMoveInfo(*sel, SX(326), SY(66), SX(280));
		}
	}

	// 右下：いま おぼえている わざ
	DrawFormatString(SX(326), SY(230), UiSkin::TEXT_SUB, "いま おぼえている わざ");
	int row = 0;
	for (const MoveSlot& slot : mon->moves)
	{
		const int y = SY(256 + row * 28);
		const MoveData* move = (slot.moveId != MonsterParty::MOVE_NONE) ? data_->GetMove(slot.moveId) : nullptr;
		if (move != nullptr)
		{
			DrawFormatString(SX(340), y, UiSkin::TEXT, "%s", move->name.c_str());
			DrawFormatString(SX(480), y, UiSkin::TEXT, "PP %d / %d", slot.currentPp, move->pp);
		}
		else
		{
			DrawFormatString(SX(340), y, UiSkin::TEXT_SUB, "－");
		}
		row++;
	}

	DrawFormatString(SX(40), SY(430), UiSkin::TEXT_SUB, "↑↓：えらぶ　Enter：おもいだす　ESC：もどる");
}

void PauseScene::DrawPartyForget(void)
{
	DrawWindow(SX(20), SY(20), SX(620), SY(460));

	const MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr)
	{
		return;
	}
	DrawFormatString(SX(36), SY(30), UiSkin::TEXT, "%sに どの わざを わすれさせますか？", mon->nickname.c_str());
	UiSkin::DrawDivider(SX(36), SY(54), SX(604));

	const std::vector<int> slots = DetailMoveSlots();
	const MoveData* selected = nullptr;
	for (int row = 0; row < static_cast<int>(slots.size()); row++)
	{
		const MoveSlot& slot = mon->moves[slots[row]];
		const MoveData* move = data_->GetMove(slot.moveId);
		if (move == nullptr)
		{
			continue;
		}
		const int y = SY(70 + row * 36);
		if (row == forgetCursor_)
		{
			UiSkin::DrawSelectRow(SX(54), y, SX(300));
			UiSkin::DrawCursor(SX(40), y);
			selected = move;
		}
		DrawFormatString(SX(60), y, UiSkin::TEXT, "%s", move->name.c_str());
		DrawFormatString(SX(200), y, UiSkin::TEXT, "PP %d / %d", slot.currentPp, move->pp);
	}

	UiSkin::DrawDividerV(SX(310), SY(62), SY(418));
	if (selected != nullptr)
	{
		DrawMoveInfo(*selected, SX(326), SY(70), SX(280));
	}

	DrawFormatString(SX(40), SY(400), UiSkin::TEXT_SUB, "わすれた わざは「わざを おもいだす」で もどせます");
	DrawFormatString(SX(40), SY(430), UiSkin::TEXT_SUB, "↑↓：えらぶ　Enter：わすれる　ESC：もどる");
}

void PauseScene::DrawPartyForgetConfirm(void)
{
	const MonsterInstance* mon = party_->Get(partyCursor_);
	const std::vector<int> slots = DetailMoveSlots();
	if (mon == nullptr || forgetCursor_ < 0 || forgetCursor_ >= static_cast<int>(slots.size()))
	{
		return;
	}
	const std::string name = MoveName(data_, mon->moves[slots[forgetCursor_]].moveId);

	DrawWindow(SX(100), SY(190), SX(540), SY(320));
	DrawFormatString(SX(124), SY(206), UiSkin::TEXT, "%sの %sを", mon->nickname.c_str(), name.c_str());
	DrawFormatString(SX(124), SY(234), UiSkin::TEXT, "わすれさせますか？");

	const char* labels[2] = { "はい", "いいえ" };
	for (int i = 0; i < 2; i++)
	{
		const int x = SX(180 + i * 160);
		if (i == confirmCursor_)
		{
			UiSkin::DrawCursor(x - SX(22), SY(280));
		}
		DrawFormatString(x, SY(280), UiSkin::TEXT, "%s", labels[i]);
	}
}

void PauseScene::DrawLearnReplace(void)
{
	DrawWindow(SX(20), SY(20), SX(620), SY(460));

	const MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr || learnQueue_.empty())
	{
		return;
	}
	const MoveData* newMove = data_->GetMove(learnQueue_.front());

	DrawFormatString(SX(36), SY(30), UiSkin::TEXT, "%sは %sを おぼえたい！", mon->nickname.c_str(),
		newMove != nullptr ? newMove->name.c_str() : "？");
	DrawFormatString(SX(36), SY(54), UiSkin::TEXT, "でも わざが いっぱいです。どの わざを わすれますか？");
	UiSkin::DrawDivider(SX(36), SY(78), SX(604));

	// 左：いまの わざ ＋ あきらめる
	const MoveData* selected = nullptr;
	for (int i = 0; i < LEARN_GIVE_UP; i++)
	{
		const MoveSlot& slot = mon->moves[i];
		const MoveData* move = (slot.moveId != MonsterParty::MOVE_NONE) ? data_->GetMove(slot.moveId) : nullptr;
		const int y = SY(96 + i * 36);
		if (i == learnCursor_)
		{
			UiSkin::DrawSelectRow(SX(54), y, SX(300));
			UiSkin::DrawCursor(SX(40), y);
			selected = move;
		}
		if (move != nullptr)
		{
			DrawFormatString(SX(60), y, UiSkin::TEXT, "%s", move->name.c_str());
			DrawFormatString(SX(200), y, UiSkin::TEXT, "PP %d / %d", slot.currentPp, move->pp);
		}
		else
		{
			DrawFormatString(SX(60), y, UiSkin::TEXT_SUB, "－");
		}
	}
	{
		const int y = SY(96 + LEARN_GIVE_UP * 36 + 10);
		if (learnCursor_ == LEARN_GIVE_UP)
		{
			UiSkin::DrawSelectRow(SX(54), y, SX(300));
			UiSkin::DrawCursor(SX(40), y);
		}
		DrawFormatString(SX(60), y, UiSkin::TEXT, "おぼえるのを あきらめる");
	}

	UiSkin::DrawDividerV(SX(310), SY(86), SY(418));

	// 右上：あたらしい わざ　右下：えらんでいる わざ（くらべられるように）
	DrawFormatString(SX(326), SY(90), UiSkin::GOLD, "あたらしい わざ：%s", newMove != nullptr ? newMove->name.c_str() : "？");
	if (newMove != nullptr)
	{
		DrawMoveInfo(*newMove, SX(326), SY(114), SX(280));
	}
	if (selected != nullptr)
	{
		UiSkin::DrawDivider(SX(320), SY(252), SX(604));
		DrawFormatString(SX(326), SY(262), UiSkin::COOL, "わすれる わざ：%s", selected->name.c_str());
		DrawMoveInfo(*selected, SX(326), SY(286), SX(280));
	}

	DrawFormatString(SX(40), SY(430), UiSkin::TEXT_SUB, "↑↓：えらぶ　Enter：けってい　ESC：あきらめるへ");
}

void PauseScene::RefreshBagList(void)
{
	bagList_.clear();
	if (items_ != nullptr && inventory_ != nullptr)
	{
		bagList_ = inventory_->GetPocketItems(*items_, static_cast<BagPocket>(bagPocket_));
	}
	const int last = std::max(0, static_cast<int>(bagList_.size()) - 1);
	bagCursor_ = std::max(0, std::min(bagCursor_, last));
}

// 石で 進化させる（進化 → その レベルで おぼえる 技。技が いっぱいなら わすれる 技を えらぶ）
void PauseScene::EvolveByItem(const ItemMasterData& item, MonsterInstance& mon, int toId)
{
	const std::string itemName = item.name;
	const std::string nick = mon.nickname;
	if (!MonsterGrowth::Evolve(*data_, mon, toId))
	{
		ShowMessage({ "しかし なにも おこらなかった！" }, Mode::BAG);
		return;
	}
	if (item.consumable)
	{
		inventory_->Remove(item.id);
	}
	RefreshBagList();
	bagCursor_ = std::min(bagCursor_, std::max(0, static_cast<int>(bagList_.size()) - 1));

	AudioManager::GetInstance()->PlaySE(SoundID::SE_LEVELUP);
	PlayPartyCry(data_, &mon);

	std::vector<std::vector<std::string>> pages;
	pages.push_back({ itemName + "を つかった！", "おや…？ " + nick + "の ようすが…！" });
	pages.push_back({ "おめでとう！", nick + "は " + data_->GetMonster(toId)->name + "に しんかした！" });
	const GrowthResult moves = MonsterGrowth::LearnMovesAtLevel(*data_, mon, mon.level);
	for (int id : moves.learnedMoves)
	{
		pages.push_back({ mon.nickname + "は " + MoveName(data_, id) + "を おぼえた！" });
	}
	partyCursor_ = targetCursor_;		// LEARN_REPLACE は partyCursor_ の モンスターを つかう
	learnQueue_.assign(moves.pendingMoves.begin(), moves.pendingMoves.end());
	if (learnQueue_.empty())
	{
		ShowMessages(pages, Mode::BAG);
	}
	else
	{
		learnReturnMode_ = Mode::BAG;
		learnCursor_ = 0;
		ShowMessages(pages, Mode::LEARN_REPLACE);
	}
}

void PauseScene::UseItemOnTarget(void)
{
	const ItemMasterData* item = (items_ != nullptr) ? items_->GetItem(usingItemId_) : nullptr;
	MonsterInstance* target = party_->Get(targetCursor_);
	std::string result;

	// 進化の 石
	if (item != nullptr && target != nullptr && item->effect == ItemEffect::EVOLVE)
	{
		const int toId = ItemUse::GetItemEvolution(*data_, *target, item->id);
		if (toId == 0 || data_->GetMonster(toId) == nullptr || inventory_ == nullptr || !inventory_->Has(usingItemId_))
		{
			ShowMessage({ target->IsEgg() ? std::string("タマゴには つかえない！") : target->nickname + "には こうかが ない みたい……" }, Mode::BAG);
			return;
		}
		EvolveByItem(*item, *target, toId);
		return;
	}
	if (item != nullptr && target != nullptr && target->IsEgg())
	{
		ShowMessage({ "タマゴには つかえない！" }, Mode::BAG);
		return;
	}

	// まきもの：わざを おぼえさせる（わざが いっぱいなら 忘れる わざを えらぶ 画面へ。まきものは へらない）
	if (item != nullptr && target != nullptr && item->effect == ItemEffect::TEACH_MOVE)
	{
		std::string reason;
		if (inventory_ == nullptr || !inventory_->Has(usingItemId_) || !ItemUse::CanLearnFromScroll(*data_, *item, *target, reason))
		{
			ShowMessage({ item->name + "を ひらいた！", reason }, Mode::BAG);
			return;
		}
		const int moveId = item->effectValue;
		if (item->consumable)
		{
			inventory_->Remove(usingItemId_);
			RefreshBagList();
			const int last = std::max(0, static_cast<int>(bagList_.size()) - 1);
			bagCursor_ = std::min(bagCursor_, last);
		}
		if (MonsterGrowth::LearnMove(*data_, *target, moveId))
		{
			ShowMessage({ item->name + "を ひらいた！", target->nickname + "は " + MoveName(data_, moveId) + "を おぼえた！" }, Mode::BAG);
		}
		else
		{
			partyCursor_ = targetCursor_;		// LEARN_REPLACE は partyCursor_ の モンスターを つかう
			learnQueue_.clear();
			learnQueue_.push_back(moveId);
			StartLearnReplace(Mode::BAG);
		}
		return;
	}

	if (item != nullptr && target != nullptr && inventory_ != nullptr
		&& inventory_->Has(usingItemId_)
		&& ItemUse::ApplyToMonster(*data_, *item, *target, result))
	{
		// 効果があったときだけ消費する
		if (item->consumable)
		{
			inventory_->Remove(usingItemId_);
		}

		RefreshBagList();
		const int last = std::max(0, static_cast<int>(bagList_.size()) - 1);
		bagCursor_ = std::min(bagCursor_, last);

		ShowMessage({ item->name + "を つかった！", result }, Mode::BAG);
	}
	else
	{
		ShowMessage({ "しかし なにも おこらなかった！" }, Mode::BAG);
	}
}

// =============================================================
// 描画
// =============================================================

void PauseScene::DrawScreen(Mode mode)
{
	switch (mode)
	{
	case Mode::MENU:
		DrawMenu();
		break;
	case Mode::PARTY:
		DrawPartyList(partyCursor_, -1, "モンスター");
		break;
	case Mode::PARTY_ACTION:
		DrawPartyList(partyCursor_, -1, "モンスター");
		DrawPartyAction();
		break;
	case Mode::PARTY_DETAIL:
		DrawPartyDetail();
		break;
	case Mode::PARTY_SWAP:
		DrawPartyList(partyCursor_, swapFrom_, "だれと いれかえますか？");
		break;
	case Mode::PARTY_HOLD:
		DrawPartyList(partyCursor_, -1, "モンスター");
		DrawPartyHold();
		break;
	case Mode::PARTY_HOLD_SELECT:
		DrawPartyHoldSelect();
		break;
	case Mode::PARTY_REMEMBER:
		DrawPartyRemember();
		break;
	case Mode::PARTY_FORGET:
		DrawPartyForget();
		break;
	case Mode::PARTY_FORGET_CONFIRM:
		DrawPartyForget();
		DrawPartyForgetConfirm();
		break;
	case Mode::LEARN_REPLACE:
		DrawLearnReplace();
		break;
	case Mode::BAG:
	case Mode::BAG_MOVE:
		DrawBag();
		break;
	case Mode::BAG_ACTION:
		DrawBag();
		DrawBagAction();
		break;
	case Mode::BAG_TOSS_COUNT:
		DrawBag();
		DrawBagTossCount();
		break;
	case Mode::BAG_TOSS_CONFIRM:
		DrawBag();
		DrawBagTossConfirm();
		break;
	case Mode::BAG_SORT:
		DrawBag();
		DrawBagSort();
		break;
	case Mode::BAG_TARGET:
		DrawPartyList(targetCursor_, -1, "だれに つかいますか？");
		break;
	case Mode::BAG_GIVE:
		DrawPartyList(targetCursor_, -1, "だれに もたせますか？");
		break;
	case Mode::TRAINER:
		DrawTrainer();
		break;
	case Mode::OPTION:
		DrawOption();
		break;
	case Mode::CONFIRM_TITLE:
		DrawMenu();
		DrawConfirmTitle();
		break;
	case Mode::HEAL_CONFIRM:
		DrawMenu();
		DrawHealConfirm();
		break;
	default:
		break;
	}
}

void PauseScene::DrawWindow(int x1, int y1, int x2, int y2)
{
	UiSkin::DrawWindow(x1, y1, x2, y2);
}

void PauseScene::DrawMenu(void)
{
	const int x1 = SX(420);
	const int y1 = SY(20);
	DrawWindow(x1, y1, SX(620), SY(20 + 20 + MENU_COUNT * 38));

	for (int i = 0; i < MENU_COUNT; i++)
	{
		const int y = SY(34 + i * 38);
		if (i == menuCursor_)
		{
			UiSkin::DrawSelectRow(x1 + SX(26), y, SX(606));
			UiSkin::DrawCursor(x1 + SX(12), y);
		}
		DrawFormatString(x1 + SX(34), y, UiSkin::TEXT, "%s", MENU_LABELS[i]);
	}

	DrawPlayerCard();
}

void PauseScene::DrawPlayerCard(void)
{
	if (money_ < 0)
	{
		return;
	}
	// ロザリオ・ずかん・プレイじかんは、メニューの「トレーナー」で見る
	const int x1 = SX(20);
	const int y1 = SY(20);
	DrawWindow(x1, y1, SX(400), SY(66));
	DrawFormatString(x1 + SX(16), y1 + SY(14), UiSkin::TEXT, "%s", PlayerProfile::GetName().c_str());
	DrawFormatString(x1 + SX(200), y1 + SY(14), UiSkin::TEXT, "おかね： %d円", money_);

	// つぎの もくてき（はばに あわせて 2行まで おりかえす）
	if (objective_.empty())
	{
		return;
	}
	const int oy = y1 + SY(56);
	const int maxW = SX(400) - x1 - SX(32);
	std::vector<std::string> lines(1);
	for (size_t i = 0; i < objective_.size();)
	{
		// Shift_JIS：1バイトめが 0x81～0x9F・0xE0～0xFC なら 2バイト文字
		const unsigned char c = static_cast<unsigned char>(objective_[i]);
		const size_t n = ((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC)) ? 2 : 1;
		const std::string ch = objective_.substr(i, n);
		const std::string next = lines.back() + ch;
		if (GetDrawStringWidth(next.c_str(), static_cast<int>(next.size())) > maxW && lines.size() < 3)
		{
			lines.push_back(ch);
		}
		else
		{
			lines.back() = next;
		}
		i += n;
	}
	const int lineH = SY(24);
	DrawWindow(x1, oy, SX(400), oy + SY(42) + lineH * static_cast<int>(lines.size()));
	DrawFormatString(x1 + SX(16), oy + SY(10), UiSkin::GOLD, "つぎの もくてき");
	for (size_t i = 0; i < lines.size(); i++)
	{
		DrawFormatString(x1 + SX(16), oy + SY(36) + lineH * static_cast<int>(i), UiSkin::TEXT, "%s", lines[i].c_str());
	}
}

void PauseScene::DrawRosarios(int x, int y, int spacing)
{
	// 十字の形。持っている数だけ 色がつく
	for (int i = 0; i < rosarioMax_; i++)
	{
		const int cx = x + i * spacing;
		const bool got = (i < rosario_);
		UiSkin::DrawRosario(cx, y + SY(1), SY(34), got);
	}
}

void PauseScene::DrawTrainer(void)
{
	const int x1 = SX(60);
	const int y1 = SY(50);
	const int x2 = SX(580);
	const int y2 = SY(410);
	DrawWindow(x1, y1, x2, y2);
	UiSkin::DrawTitle(x1 + SX(20), y1 + SY(16), "トレーナーカード");
	UiSkin::DrawDivider(x1 + SX(16), y1 + SY(40), x2 - SX(16));

	// 左：主人公の すがた
	DrawImageFit(GetImage("Data/Image/Player/Idle.png"), x1 + SX(24), y1 + SY(60), SY(140));

	// 右：じょうほう
	const int tx = x1 + SX(200);
	int y = y1 + SY(62);
	const int lh = SY(34);
	DrawFormatString(tx, y, UiSkin::TEXT, "なまえ　　　　%s", PlayerProfile::GetName().c_str());
	y += lh;
	if (!title_.empty())
	{
		DrawFormatString(tx, y, UiSkin::GOLD, "しょうごう　　%s", title_.c_str());
		y += lh;
	}
	if (money_ >= 0)
	{
		DrawFormatString(tx, y, UiSkin::TEXT, "おかね　　　　%d円", money_);
		y += lh;
	}
	if (dex_ != nullptr)
	{
		DrawFormatString(tx, y, UiSkin::TEXT, "ずかん　　　　つかまえた かず %d ひき", dex_->CountCaught());
		y += SY(24);
		DrawFormatString(tx, y, UiSkin::TEXT_SUB, "　　　　　　　（みつけた かず %d ひき）", dex_->CountSeen());
		y += lh;
	}
	const int hours = playSeconds_ / 3600;
	const int minutes = (playSeconds_ / 60) % 60;
	DrawFormatString(tx, y, UiSkin::TEXT, "プレイじかん　%d:%02d", hours, minutes);

	// 下：ロザリオ
	const int ry = y1 + SY(250);
	UiSkin::DrawDivider(x1 + SX(16), ry - SY(14), x2 - SX(16));
	DrawFormatString(x1 + SX(24), ry, UiSkin::TEXT, "ロザリオ　%d / %d", rosario_, rosarioMax_);
	DrawRosarios(x1 + SX(44), ry + SY(52), SX(42));

	DrawFormatString(x1 + SX(24), y2 - SY(26), UiSkin::TEXT_SUB, "Enter：なまえを かえる　　ESC：もどる");
}

void PauseScene::DrawHpBar(int x, int y, int w, int h, float ratio)
{
	// 宝石いろの ゲージ（緑→黄→赤）
	UiSkin::DrawHpBar(x, y, w, h, ratio);
}

void PauseScene::DrawPartyList(int cursor, int markIndex, const char* title)
{
	DrawWindow(SX(20), SY(20), SX(620), SY(460));
	UiSkin::DrawTitle(SX(36), SY(30), title);
#ifdef _DEBUG
	if (mode_ == Mode::PARTY || mode_ == Mode::PARTY_ACTION)
	{
		DrawFormatString(SX(400), SY(30), UiSkin::TEXT_SUB, "[DEBUG] P：ふしぎなアメ");
	}
#endif

	const int count = party_->GetCount();
	for (int i = 0; i < count; i++)
	{
		MonsterInstance* mon = party_->Get(i);
		if (mon == nullptr)
		{
			continue;
		}

		const int y = SY(58 + i * 66);
		const int x1 = SX(36);
		const int x2 = SX(604);
		const int y2 = y + SY(60);

		// 選択中の行を強調する
		if (i == cursor)
		{
			UiSkin::DrawSelect(x1, y, x2, y2);
		}
		else if (i == markIndex)
		{
			UiSkin::DrawFrame(UiSkin::Frame::MARK, x1, y, x2, y2);
		}

		const MonsterMasterData* master = data_->GetMonster(mon->monsterId);
		const int maxHp = std::max(1, MonsterParty::GetMaxHp(*data_, *mon));
		const int hp = std::max(0, mon->currentHp);

		if (master != nullptr)
		{
			DrawImageFit(GetImage(MonsterData::PictureOf(master->iconPath, *mon)), x1 + SX(6), y + SY(6), SY(48));
		}
		if (mon->IsEgg())
		{
			DrawFormatString(x1 + SX(64), y + SY(8), UiSkin::TEXT, "タマゴ");
			DrawFormatString(x1 + SX(64), y + SY(32), UiSkin::TEXT_SUB, "%s", (mon->eggSteps <= 250) ? "もうすぐ うまれそう！" : "げんきに あるいて あたためよう");
			continue;
		}

		DrawFormatString(x1 + SX(64), y + SY(8), UiSkin::TEXT, "%s   Lv%d", MonsterParty::Label(*mon).c_str(), mon->level);

		const char* ailment = AilmentName(mon->ailment);
		if (ailment[0] != '\0')
		{
			DrawFormatString(x1 + SX(280), y + SY(8), UiSkin::ALERT, "%s", ailment);
		}

		DrawHpBar(x1 + SX(64), y + SY(34), SX(220), SY(10), static_cast<float>(hp) / static_cast<float>(maxHp));

		if (hp <= 0)
		{
			DrawFormatString(x1 + SX(310), y + SY(30), UiSkin::ALERT, "ひんし");
		}
		else
		{
			DrawFormatString(x1 + SX(310), y + SY(30), UiSkin::TEXT, "HP %d / %d", hp, maxHp);
		}
	}
}

void PauseScene::DrawPartyAction(void)
{
	const int x1 = SX(400);
	const int y1 = SY(460 - 20 - ACTION_COUNT * 36);	// 項目の数に あわせて 下に そろえる
	DrawWindow(x1, y1, SX(600), y1 + SY(20 + ACTION_COUNT * 36));

	for (int i = 0; i < ACTION_COUNT; i++)
	{
		const int y = y1 + SY(14 + i * 36);
		if (i == actionCursor_)
		{
			UiSkin::DrawSelectRow(x1 + SX(26), y, SX(586));
			UiSkin::DrawCursor(x1 + SX(12), y);
		}
		DrawFormatString(x1 + SX(34), y, UiSkin::TEXT, "%s", ACTION_LABELS[i]);
	}
}

void PauseScene::DrawPartyDetail(void)
{
	if (detailPage_ == 1)
	{
		DrawPartyAbility();
		return;
	}
	DrawWindow(SX(20), SY(20), SX(620), SY(460));

	MonsterInstance* mon = party_->Get(partyCursor_);
	const MonsterMasterData* master = (mon != nullptr) ? data_->GetMonster(mon->monsterId) : nullptr;
	if (mon == nullptr || master == nullptr)
	{
		return;
	}

	// 左：画像
	DrawImageFit(GetImage(MonsterData::PictureOf(master->frontPath, *mon)), SX(40), SY(50), SY(200));

	// 右：基本情報
	const int tx = SX(280);
	const int maxHp = std::max(1, MonsterParty::GetMaxHp(*data_, *mon));
	const int hp = std::max(0, mon->currentHp);

	DrawFormatString(tx, SY(40), UiSkin::TEXT, "%s   Lv%d", MonsterParty::Label(*mon).c_str(), mon->level);

	if (master->type2 != ElementType::NONE)
	{
		DrawFormatString(tx, SY(70), UiSkin::TEXT, "タイプ： %s / %s", TypeName(master->type1), TypeName(master->type2));
	}
	else
	{
		DrawFormatString(tx, SY(70), UiSkin::TEXT, "タイプ： %s", TypeName(master->type1));
	}

	DrawHpBar(tx, SY(102), SX(200), SY(10), static_cast<float>(hp) / static_cast<float>(maxHp));
	DrawFormatString(tx + SX(210), SY(98), UiSkin::TEXT, "HP %d / %d", hp, maxHp);

	const char* ailment = AilmentName(mon->ailment);
	DrawFormatString(tx, SY(124), (ailment[0] != '\0') ? UiSkin::ALERT : UiSkin::TEXT, "じょうたい： %s", (ailment[0] != '\0') ? ailment : "げんき");
	DrawFormatString(tx, SY(150), UiSkin::TEXT, "けいけんち： %d", mon->exp);

	// 能力（左：物理　右：特殊）
	const int tx2 = tx + SX(150);
	DrawFormatString(tx, SY(178), UiSkin::TEXT, "こうげき： %d", MonsterParty::CalcAttack(*master, *mon));
	DrawFormatString(tx2, SY(178), UiSkin::TEXT, "とくこう： %d", MonsterParty::CalcSpAttack(*master, *mon));
	DrawFormatString(tx, SY(200), UiSkin::TEXT, "ぼうぎょ： %d", MonsterParty::CalcDefense(*master, *mon));
	DrawFormatString(tx2, SY(200), UiSkin::TEXT, "とくぼう： %d", MonsterParty::CalcSpDefense(*master, *mon));
	DrawFormatString(tx, SY(222), UiSkin::TEXT, "すばやさ： %d", MonsterParty::CalcSpeed(*master, *mon));
	{
		const ItemMasterData* held = (items_ != nullptr && mon->heldItemId > 0) ? items_->GetItem(mon->heldItemId) : nullptr;
		DrawFormatString(tx2, SY(222), UiSkin::TEXT, "もちもの： %s", held != nullptr ? held->name.c_str() : "なし");
	}

	// 下：わざ（左に一覧、右に えらんだ わざの くわしい情報）
	UiSkin::DrawTitle(SX(40), SY(266), "わざ");
	int row = 0;
	const MoveData* selected = nullptr;
	for (const MoveSlot& slot : mon->moves)
	{
		if (slot.moveId == MonsterParty::MOVE_NONE)
		{
			continue;
		}
		const MoveData* move = data_->GetMove(slot.moveId);
		if (move == nullptr)
		{
			continue;
		}

		const int y = SY(298 + row * 30);
		if (row == detailSwapFrom_)
		{
			// ならびかえで 1つめに えらんだ わざ
			UiSkin::DrawMarkRow(SX(54), y, SX(300));
		}
		if (row == detailMoveCursor_)
		{
			UiSkin::DrawSelectRow(SX(54), y, SX(300));
			UiSkin::DrawCursor(SX(44), y);
			selected = move;
		}
		DrawFormatString(SX(60), y, UiSkin::TEXT, "%s", move->name.c_str());
		DrawFormatString(SX(200), y, UiSkin::TEXT, "PP %d / %d", slot.currentPp, move->pp);
		row++;
	}

	UiSkin::DrawDividerV(SX(310), SY(282), SY(418));
	if (selected != nullptr)
	{
		DrawMoveInfo(*selected, SX(326), SY(286), SX(280));
	}

	if (detailSwapFrom_ >= 0)
	{
		DrawFormatString(SX(40), SY(430), UiSkin::GOLD, "どの わざと いれかえますか？　Enter：いれかえる　ESC：やめる");
	}
	else
	{
		DrawFormatString(SX(40), SY(430), UiSkin::TEXT_SUB, "↑↓：わざ　Enter：ならびかえ　←→：ほかの モンスター　Q/E：のうりょく　ESC：もどる");
	}
}

void PauseScene::DrawPartyAbility(void)
{
	DrawWindow(SX(20), SY(20), SX(620), SY(460));

	const MonsterInstance* mon = party_->Get(partyCursor_);
	const MonsterMasterData* master = (mon != nullptr) ? data_->GetMonster(mon->monsterId) : nullptr;
	if (mon == nullptr || master == nullptr)
	{
		return;
	}

	DrawFormatString(SX(40), SY(36), UiSkin::TEXT, "%s   Lv%d", MonsterParty::Label(*mon).c_str(), mon->level);
	DrawFormatString(SX(400), SY(36), UiSkin::TEXT_SUB, "のうりょく と どりょくち");
	UiSkin::DrawDivider(SX(36), SY(58), SX(604));

	// 左：努力値の 6角形グラフ（1つの 能力の 上限 252 が 外わく）
	StatRadar::Draw(SX(170), SY(192), SY(82), mon->ev, MonsterParty::EV_MAX, 0xE0405A, StatRadar::Labels::FULL);

	// 右：能力値と 努力値の 表（努力値は 252 で いっぱいの バー）
	static const int ROWS[STAT_COUNT] = { STAT_HP, STAT_ATK, STAT_DEF, STAT_SPATK, STAT_SPDEF, STAT_SPD };
	static const char* const NAMES[STAT_COUNT] = { "HP", "こうげき", "ぼうぎょ", "とくこう", "とくぼう", "すばやさ" };	// StatIndex の 順
	const int tx = SX(330);
	DrawFormatString(tx, SY(78), UiSkin::TEXT_SUB, "のうりょく");
	DrawFormatString(tx + SX(140), SY(78), UiSkin::TEXT_SUB, "どりょくち");
	for (int i = 0; i < STAT_COUNT; i++)
	{
		const int stat = ROWS[i];
		const int y = SY(104 + i * 32);
		const int value = MonsterParty::CalcStat(*master, *mon, stat);
		const int ev = mon->ev[stat];
		// せいかくで あがる 能力は ↑（あか）、さがる 能力は ↓（あお）
		const bool up = (stat == MonsterParty::NatureUpStat(mon->nature));
		const bool down = (stat == MonsterParty::NatureDownStat(mon->nature));
		DrawFormatString(tx, y, up ? GetColor(220, 60, 60) : (down ? GetColor(60, 110, 220) : UiSkin::TEXT),
			"%s%s", NAMES[stat], up ? "↑" : (down ? "↓" : ""));
		DrawFormatString(tx + SX(96) - GetDrawFormatStringWidth("%d", value), y, UiSkin::TEXT, "%d", value);

		const int bx = tx + SX(140);
		const int bw = SX(100);
		UiSkin::DrawGauge(bx, y + SY(3), bw, SY(10), static_cast<float>(ev) / MonsterParty::EV_MAX,
			(ev >= MonsterParty::EV_MAX) ? UiSkin::Gauge::EV_MAX : UiSkin::Gauge::EV);
		DrawFormatString(bx + bw + SX(8), y, UiSkin::TEXT, "%d", ev);
	}

	// 合計（510 で いっぱい）
	const int total = MonsterParty::GetEvTotal(*mon);
	const int ty = SY(310);
	DrawFormatString(tx, ty, UiSkin::TEXT, "ごうけい");
	// 合計の 数字は 右はしに そろえる（わくから はみ出さない ように ゲージを みじかく する）
	UiSkin::DrawGauge(tx + SX(140), ty + SY(3), SX(64), SY(10), static_cast<float>(total) / MonsterParty::EV_TOTAL_MAX,
		(total >= MonsterParty::EV_TOTAL_MAX) ? UiSkin::Gauge::EV_MAX : UiSkin::Gauge::TOTAL);
	DrawFormatString(SX(604) - GetDrawFormatStringWidth("%d/%d", total, MonsterParty::EV_TOTAL_MAX), ty, UiSkin::TEXT,
		"%d/%d", total, MonsterParty::EV_TOTAL_MAX);

	// なつき度
	DrawFormatString(SX(40), SY(312), UiSkin::TEXT, "なつき： %s", MonsterParty::FriendshipText(mon->friendship));

	// せいかく と とくせい
	{
		const int up = MonsterParty::NatureUpStat(mon->nature);
		const int down = MonsterParty::NatureDownStat(mon->nature);
		if (up >= 0)
		{
			DrawFormatString(SX(40), SY(338), UiSkin::TEXT, "せいかく： %s（%sが あがりやすく %sが あがりにくい）",
				MonsterParty::NatureName(mon->nature), MonsterParty::StatShortName(up), MonsterParty::StatShortName(down));
		}
		else
		{
			DrawFormatString(SX(40), SY(338), UiSkin::TEXT, "せいかく： %s", mon->nature >= 0 ? MonsterParty::NatureName(mon->nature) : "ふつう");
		}
		const AbilityData* ability = data_->GetAbilityOf(*mon);
		DrawFormatString(SX(40), SY(362), UiSkin::TEXT, "とくせい： %s", ability != nullptr ? ability->name.c_str() : "なし");
		if (ability != nullptr)
		{
			const std::vector<std::string> lines = WrapText(ability->description, SX(560));
			if (!lines.empty())
			{
				DrawFormatString(SX(60), SY(384), UiSkin::TEXT_SUB, "%s", lines[0].c_str());
			}
		}
	}
	DrawFormatString(SX(40), SY(408), UiSkin::TEXT_SUB, "どりょくちは たおした モンスターで ふえる（4 ごとに のうりょく +1）");

	DrawFormatString(SX(40), SY(430), UiSkin::TEXT_SUB, "Q/E：つよさ・わざ　←→：ほかの モンスター　ESC：もどる");
}

void PauseScene::DrawMoveInfo(const MoveData& move, int x, int y, int width)
{
	DrawFormatString(x, y, UiSkin::TEXT, "タイプ：%s　　ぶんるい：%s", TypeName(move.type), CategoryName(move.category));

	// 威力0（へんかわざ）と 命中0（かならず あたる）は「－」
	const std::string power = (move.power > 0) ? std::to_string(move.power) : "－";
	const std::string accuracy = (move.accuracy > 0) ? std::to_string(move.accuracy) : "－";
	DrawFormatString(x, y + SY(24), UiSkin::TEXT, "いりょく：%s　　めいちゅう：%s", power.c_str(), accuracy.c_str());

	// せつめい（はみ出さないように 折り返す。入りきらない ぶんは 出さない）
	const std::vector<std::string> lines = WrapText(move.description, width);
	for (size_t i = 0; i < lines.size() && i < 4; i++)
	{
		DrawFormatString(x, y + SY(54 + static_cast<int>(i) * 20), UiSkin::TEXT, "%s", lines[i].c_str());
	}
}

std::vector<std::string> PauseScene::WrapText(const std::string& text, int maxWidth) const
{
	// Shift-JIS の文字を1つずつ足していき、幅を こえたら 行を かえる
	// （半角スペースが あれば、そこで わける。なければ 文字の とちゅうで わける）
	std::vector<std::string> lines;
	std::string cur;
	size_t i = 0;
	while (i < text.size())
	{
		const unsigned char ch = static_cast<unsigned char>(text[i]);
		const size_t len = std::min(text.size() - i,
			static_cast<size_t>(((ch >= 0x81 && ch <= 0x9F) || (ch >= 0xE0 && ch <= 0xFC)) ? 2 : 1));
		const std::string one = text.substr(i, len);
		i += len;

		const std::string next = cur + one;
		if (!cur.empty() && GetDrawStringWidth(next.c_str(), static_cast<int>(next.size())) > maxWidth)
		{
			const size_t space = cur.rfind(' ');	// 2バイト文字の2バイト目に 0x20 は来ないので、そのまま探してよい
			if (space != std::string::npos && space > 0)
			{
				lines.push_back(cur.substr(0, space));
				cur = cur.substr(space + 1) + one;
			}
			else
			{
				lines.push_back(cur);
				cur = one;
			}
			// 行の頭の スペースは けす
			while (!cur.empty() && cur[0] == ' ')
			{
				cur.erase(0, 1);
			}
		}
		else
		{
			cur = next;
		}
	}
	if (!cur.empty())
	{
		lines.push_back(cur);
	}
	return lines;
}

void PauseScene::DrawBag(void)
{
	DrawWindow(SX(20), SY(20), SX(620), SY(460));
	UiSkin::DrawTitle(SX(36), SY(30), "バッグ");

	// ---- ポケット（←→ で きりかえ） ----
	const BagPocket pocket = static_cast<BagPocket>(bagPocket_);
	const char* pocketName = Inventory::PocketName(pocket);
	const int nameW = GetDrawStringWidth(pocketName, static_cast<int>(std::strlen(pocketName)));
	const int cx = SX(400);
	DrawFormatString(cx - SX(120), SY(30), UiSkin::TEXT_SUB, "←");
	DrawFormatString(cx - nameW / 2, SY(30), UiSkin::GOLD, "%s", pocketName);
	DrawFormatString(cx + SX(104), SY(30), UiSkin::TEXT_SUB, "→");
	for (int i = 0; i < POCKET_COUNT; i++)
	{
		const int px = SX(400 - (POCKET_COUNT - 1) * 9 + i * 18);
		UiSkin::DrawPip(px - SX(6), SY(56), px + SX(6), SY(66), i == bagPocket_);
		// まだ 見ていない（NEW）アイテムが ある ポケットには 金の しるし
		if (items_ != nullptr && inventory_ != nullptr && inventory_->HasNewInPocket(*items_, static_cast<BagPocket>(i)))
		{
			DrawBox(px - SX(2), SY(70), px + SX(2), SY(74), UiSkin::GOLD, TRUE);
		}
	}
	UiSkin::DrawDivider(SX(36), SY(82), SX(604));

	// ---- 一覧（カーソルが画面外に出ないようにスクロールさせる） ----
	if (bagList_.empty())
	{
		DrawFormatString(SX(60), SY(100), UiSkin::TEXT_SUB, "この ポケットには なにも ありません");
	}
	else
	{
		const int total = static_cast<int>(bagList_.size());
		int top = bagCursor_ - BAG_ROWS / 2;
		top = std::max(0, std::min(top, total - BAG_ROWS));

		for (int row = 0; row < BAG_ROWS && top + row < total; row++)
		{
			const int index = top + row;
			const int id = bagList_[index];
			const ItemMasterData* item = items_->GetItem(id);
			if (item == nullptr)
			{
				continue;
			}

			const int y = SY(98 + row * 34);
			// ここで使えないもの（もたせる どうぐは のぞく）は灰色
			const bool usable = IsFieldUsable(*item) || item->category == ItemCategory::HOLD;
			const unsigned int color = usable ? UiSkin::TEXT : UiSkin::TEXT_OFF;

			if (mode_ == Mode::BAG_MOVE && id == bagMoveFrom_)
			{
				UiSkin::DrawMarkRow(SX(54), y, SX(560));		// いどうする アイテム
			}
			if (index == bagCursor_)
			{
				UiSkin::DrawSelectRow(SX(54), y, SX(560));
				UiSkin::DrawCursor(SX(40), y);
			}
			if (!item->iconPath.empty())
			{
				DrawImageFit(GetImage(item->iconPath), SX(58), y - SY(4), SY(26));	// アイコン（Data/Image/Item/）
			}
			DrawFormatString(SX(90), y, color, "%s", item->name.c_str());
			if (inventory_->IsNew(id))
			{
				DrawFormatString(SX(360), y, UiSkin::GOLD, "NEW");
			}
			if (pocket != BagPocket::KEY)	// たいせつな ものは 数を 出さない
			{
				DrawFormatString(SX(460), y, color, "×%3d", inventory_->GetCount(id));
			}
		}

		if (top > 0)
		{
			UiSkin::DrawScrollArrow(SX(580), SY(92), true);
		}
		if (top + BAG_ROWS < total)
		{
			UiSkin::DrawScrollArrow(SX(580), SY(98 + BAG_ROWS * 34 - 20), false);
		}
	}

	// ---- 説明と 操作 ----
	UiSkin::DrawSubWindow(SX(32), SY(346), SX(608), SY(444));
	const ItemMasterData* sel = (items_ != nullptr) ? items_->GetItem(SelectedBagItem()) : nullptr;
	if (sel != nullptr)
	{
		DrawFormatString(SX(50), SY(358), UiSkin::TEXT, "%s", sel->description.c_str());
		if (sel->category == ItemCategory::HOLD)
		{
			DrawFormatString(SX(50), SY(386), UiSkin::TEXT_SUB, "（モンスターに もたせて つかう どうぐ）");
		}
		else if (!IsFieldUsable(*sel))
		{
			DrawFormatString(SX(50), SY(386), UiSkin::TEXT_SUB, "（ここでは つかえません）");
		}
	}
	const char* guide = (mode_ == Mode::BAG_MOVE)
		? "↑↓：いどうさき　Enter：ここに いどう　ESC：やめる"
		: "←→：ポケット　↑↓：えらぶ　Enter：けってい　R：ならびかえ";
	DrawFormatString(SX(50), SY(416), UiSkin::TEXT_SUB, "%s", guide);
}

void PauseScene::DrawBagAction(void)
{
	const int n = static_cast<int>(bagActions_.size());
	const int x1 = SX(430);
	const int y1 = SY(130);
	DrawWindow(x1, y1, SX(610), y1 + SY(24 + n * 34));
	for (int i = 0; i < n; i++)
	{
		const int y = y1 + SY(14 + i * 34);
		if (i == bagActionCursor_)
		{
			UiSkin::DrawSelectRow(x1 + SX(26), y, SX(596));
			UiSkin::DrawCursor(x1 + SX(12), y);
		}
		DrawFormatString(x1 + SX(34), y, UiSkin::TEXT, "%s", BagActionLabel(bagActions_[i]));
	}
}

void PauseScene::DrawBagTossCount(void)
{
	const ItemMasterData* item = (items_ != nullptr) ? items_->GetItem(usingItemId_) : nullptr;
	if (item == nullptr)
	{
		return;
	}
	DrawWindow(SX(330), SY(190), SX(610), SY(320));
	DrawFormatString(SX(352), SY(206), UiSkin::TEXT, "%s", item->name.c_str());
	DrawFormatString(SX(352), SY(240), UiSkin::TEXT_SUB, "すてる かず");
	DrawFormatString(SX(490), SY(240), UiSkin::GOLD, "×%3d", tossCount_);
	UiSkin::DrawScrollArrow(SX(570), SY(232), true);
	UiSkin::DrawScrollArrow(SX(570), SY(252), false);
	DrawFormatString(SX(352), SY(280), UiSkin::TEXT_SUB, "↑↓：1こ　←→：10こ");
}

void PauseScene::DrawBagTossConfirm(void)
{
	const ItemMasterData* item = (items_ != nullptr) ? items_->GetItem(usingItemId_) : nullptr;
	if (item == nullptr)
	{
		return;
	}
	DrawWindow(SX(100), SY(190), SX(540), SY(320));
	DrawFormatString(SX(124), SY(206), UiSkin::TEXT, "%sを %dこ すてます。", item->name.c_str(), tossCount_);
	DrawFormatString(SX(124), SY(234), UiSkin::TEXT, "よろしいですか？");

	const char* labels[2] = { "はい", "いいえ" };
	for (int i = 0; i < 2; i++)
	{
		const int x = SX(180 + i * 160);
		if (i == confirmCursor_)
		{
			UiSkin::DrawCursor(x - SX(22), SY(280));
		}
		DrawFormatString(x, SY(280), UiSkin::TEXT, "%s", labels[i]);
	}
}

void PauseScene::DrawBagSort(void)
{
	const int x1 = SX(380);
	const int y1 = SY(120);
	DrawWindow(x1, y1, SX(610), y1 + SY(56 + SORT_COUNT * 34));
	DrawFormatString(x1 + SX(20), y1 + SY(14), UiSkin::TEXT_SUB, "どう ならべますか？");
	for (int i = 0; i < SORT_COUNT; i++)
	{
		const int y = y1 + SY(46 + i * 34);
		if (i == bagSortCursor_)
		{
			UiSkin::DrawSelectRow(x1 + SX(26), y, SX(596));
			UiSkin::DrawCursor(x1 + SX(12), y);
		}
		DrawFormatString(x1 + SX(34), y, UiSkin::TEXT, "%s", SORT_LABELS[i]);
	}
}

void PauseScene::DrawOption(void)
{
	DrawWindow(SX(120), SY(110), SX(520), SY(410));
	UiSkin::DrawTitle(SX(150), SY(130), "オプション");

	const AudioManager* sound = AudioManager::GetInstance();
	const GameConfig& config = GameConfig::GetInstance();
	const char* labels[OPTION_COUNT] = { "BGM の おおきさ", "こうかおんの おおきさ", "もじの はやさ", "わざの エフェクト", "バトルの ルール" };
	for (int i = 0; i < OPTION_COUNT; i++)
	{
		const int y = SY(175 + i * 40);
		if (i == optionCursor_)
		{
			UiSkin::DrawSelectRow(SX(142), y, SX(508));
			UiSkin::DrawCursor(SX(130), y);
		}
		DrawFormatString(SX(150), y, UiSkin::TEXT, "%s", labels[i]);

		if (i <= 1)
		{
			// 音量：10段階のメーター
			const int value = (i == 0) ? sound->GetBgmVolume() : sound->GetSeVolume();
			for (int k = 0; k < 10; k++)
			{
				const int bx = SX(340 + k * 16);
				const bool on = (k < value / 10);
				UiSkin::DrawPip(bx, y + SY(2), bx + SX(12), y + SY(16), on);
			}
			DrawFormatString(SX(510) - GetDrawFormatStringWidth("%d", value), y, UiSkin::TEXT, "%d", value);
		}
		else if (i == 2)
		{
			// 文字の はやさ：えらんでいる ものを 色つきで
			for (int k = 0; k < GameConfig::TEXT_SPEED_COUNT; k++)
			{
				const bool on = (k == config.GetTextSpeed());
				DrawFormatString(SX(340 + k * 58), y, on ? UiSkin::GOLD : UiSkin::TEXT_SUB, "%s", TEXT_SPEED_LABELS[k]);
			}
		}
		else if (i == 4)
		{
			// バトルの ルール：いれかえ／かちぬき
			const bool shift = (config.GetBattleStyle() == GameConfig::BATTLE_STYLE_SHIFT);
			DrawFormatString(SX(340), y, shift ? UiSkin::GOLD : UiSkin::TEXT_SUB, "いれかえ");
			DrawFormatString(SX(420), y, shift ? UiSkin::TEXT_SUB : UiSkin::GOLD, "かちぬき");
		}
		else
		{
			// 技の エフェクト：みる／みない
			const bool on = config.IsMoveEffectOn();
			DrawFormatString(SX(340), y, on ? UiSkin::GOLD : UiSkin::TEXT_SUB, "みる");
			DrawFormatString(SX(398), y, on ? UiSkin::TEXT_SUB : UiSkin::GOLD, "みない");
		}
	}
	DrawFormatString(SX(150), SY(380), UiSkin::TEXT_SUB, "↑↓：えらぶ　←→：かえる　Enter／ESC：もどる");
}

void PauseScene::DrawConfirmTitle(void)
{
	DrawWindow(SX(100), SY(190), SX(540), SY(320));
	DrawFormatString(SX(124), SY(206), UiSkin::TEXT, "セーブしていない データは きえます。");
	DrawFormatString(SX(124), SY(234), UiSkin::TEXT, "タイトルへ もどりますか？");

	const char* labels[2] = { "はい", "いいえ" };
	for (int i = 0; i < 2; i++)
	{
		const int x = SX(180 + i * 160);
		if (i == confirmCursor_)
		{
			UiSkin::DrawCursor(x - SX(22), SY(280));
		}
		DrawFormatString(x, SY(280), UiSkin::TEXT, "%s", labels[i]);
	}
}

void PauseScene::DrawHealConfirm(void)
{
	// つかう どうぐの 数だけ まどを のばす（多いときは 6行まで）
	const int MAX_ROWS = 6;
	const int rows = std::min(MAX_ROWS, static_cast<int>(healUsed_.size()));
	const int y1 = SY(130);
	const int y2 = SY(130 + 112 + rows * 26 + 50);
	DrawWindow(SX(100), y1, SX(540), y2);
	DrawFormatString(SX(124), y1 + SY(16), UiSkin::TEXT, "もっている くすりで まとめて かいふくします。");
	DrawFormatString(SX(124), y1 + SY(42), UiSkin::TEXT_SUB, "つかう どうぐ：");

	int y = y1 + SY(70);
	int shown = 0;
	for (const auto& kv : healUsed_)
	{
		if (shown >= MAX_ROWS)
		{
			break;
		}
		const ItemMasterData* item = (items_ != nullptr) ? items_->GetItem(kv.first) : nullptr;
		DrawFormatString(SX(150), y, UiSkin::TEXT, "%s", (item != nullptr) ? item->name.c_str() : "？");
		DrawFormatString(SX(400), y, UiSkin::TEXT, "× %d", kv.second);
		y += SY(26);
		shown++;
	}

	DrawFormatString(SX(124), y + SY(8), UiSkin::TEXT, "よろしいですか？");
	const char* labels[2] = { "はい", "いいえ" };
	for (int i = 0; i < 2; i++)
	{
		const int x = SX(300 + i * 120);
		if (i == confirmCursor_)
		{
			UiSkin::DrawCursor(x - SX(22), y + SY(8));
		}
		DrawFormatString(x, y + SY(8), UiSkin::TEXT, "%s", labels[i]);
	}
}

void PauseScene::DrawMessage(void)
{
	DrawWindow(SX(20), SY(360), SX(620), SY(450));

	for (size_t i = 0; i < msg_.size(); i++)
	{
		DrawFormatString(SX(40), SY(376) + static_cast<int>(i) * SY(28), UiSkin::TEXT, "%s", msg_[i].c_str());
	}
	UiSkin::DrawNextMark(SX(590), SY(424));
}

// =============================================================
// 補助
// =============================================================

int PauseScene::GetImage(const std::string& path)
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

	const int handle = LoadGraph(path.c_str());
	images_[path] = handle;		// 失敗(-1)も覚えておき、毎フレーム読み直さない
	return handle;
}

void PauseScene::DrawImageFit(int img, int x, int y, int size)
{
	if (img < 0)
	{
		return;
	}

	int w = 0;
	int h = 0;
	GetGraphSize(img, &w, &h);
	if (w <= 0 || h <= 0)
	{
		return;
	}

	const double scale = std::min(static_cast<double>(size) / w, static_cast<double>(size) / h);
	const int dw = static_cast<int>(w * scale);
	const int dh = static_cast<int>(h * scale);
	const int dx = x + (size - dw) / 2;
	const int dy = y + (size - dh) / 2;
	DrawExtendGraph(dx, dy, dx + dw, dy + dh, img, true);
}

int PauseScene::SX(int x) const
{
	return x * Application::SCREEN_SIZE_X / BASE_W;
}

int PauseScene::SY(int y) const
{
	return y * Application::SCREEN_SIZE_Y / BASE_H;
}