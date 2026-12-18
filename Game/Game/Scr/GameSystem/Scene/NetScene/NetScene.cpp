#include "NetScene.h"
#include <algorithm>
#include <DxLib.h>
#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/Audio/AudioManager.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../Net/NetBattle.h"
#include "../../Net/NetTrade.h"
#include "../BattleScene/BattleScene.h"
#include "../BattleTransition/BattleTransitionScene.h"
#include "../../Object/Monster/MonsterParty.h"
#include "../../Object/Monster/Monsterbox.h"
#include "../../Object/Player/PlayerProfile.h"
#include "../../UI/UiSkin.h"
#include "../NameInputScene/NameInputScene.h"
#include "../SceneManager.h"

namespace
{
	// トップの 項目
	enum TopItem
	{
		TOP_MAGIC,			// マジカルこうかん
		TOP_CODE_TRADE,		// あいことばで こうかん
		TOP_RANDOM_BATTLE,	// ランダムたいせん（じゅんびちゅう）
		TOP_CODE_BATTLE,	// あいことばで たいせん（じゅんびちゅう）
		TOP_BACK,
		TOP_COUNT,
	};
	const char* const TOP_LABELS[TOP_COUNT] =
	{
		"マジカルこうかん", "あいことばで こうかん", "ランダムたいせん", "あいことばで たいせん", "もどる",
	};
	const char* const TOP_HELP[TOP_COUNT] =
	{
		"だす モンスターを きめると、せかいの だれかと こうかんします。なにが くるかは おたのしみ！",
		"おなじ あいことばを いれた ともだちと、モンスターを 見せあって こうかんします。",
		"だれかと たいせん！ レベル50・3匹 えらぶ・どうぐ なし",
		"おなじ あいことばの ともだちと たいせん！ レベル50・3匹 えらぶ・どうぐ なし",
		"メニューに もどります。",
	};

	// えらぶ ときの 一覧
	const int PICK_ROWS = 7;
	const int PICK_ROW_H = 34;

	// あいての なまえは ながすぎたら きる（Shift-JIS の 文字の とちゅうで きらない）
	std::string ClipName(const std::string& s, size_t maxBytes)
	{
		size_t i = 0;
		while (i < s.size())
		{
			const unsigned char c = static_cast<unsigned char>(s[i]);
			const size_t len = ((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC)) ? 2 : 1;
			if (i + len > maxBytes || c < 0x20)
			{
				break;
			}
			i += len;
		}
		return s.substr(0, i);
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

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
	}
	bool Rep(int key)
	{
		return InputManager::GetInstance()->IsTrgRepeat(key);
	}
	bool WithSe(bool pressed, SoundID se)
	{
		if (pressed)
		{
			AudioManager::GetInstance()->PlaySE(se);
		}
		return pressed;
	}
	bool IsDecide(void) { return WithSe(Trg(KEY_INPUT_RETURN), SoundID::SE_DECIDE); }
	bool IsCancel(void) { return WithSe(Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK), SoundID::SE_CANCEL); }
	bool IsUp(void) { return WithSe(Rep(KEY_INPUT_UP), SoundID::SE_CURSOR); }
	bool IsDown(void) { return WithSe(Rep(KEY_INPUT_DOWN), SoundID::SE_CURSOR); }

	void MoveCursor(int& cursor, int count)
	{
		if (count <= 0)
		{
			cursor = 0;
			return;
		}
		if (IsUp())
		{
			cursor = (cursor + count - 1) % count;
		}
		else if (IsDown())
		{
			cursor = (cursor + 1) % count;
		}
	}
}

NetScene::NetScene(void)
{
}

NetScene::~NetScene(void)
{
	Release();
}

void NetScene::Setup(const MonsterData* data, MonsterParty* party, MonsterBox* box, std::function<bool(void)> saveFunc,
	const ItemData* items)
{
	data_ = data;
	party_ = party;
	box_ = box;
	saveFunc_ = std::move(saveFunc);
	items_ = items;
}

void NetScene::Init(void)
{
	mode_ = Mode::TOP;
	returnMode_ = Mode::TOP;
	topCursor_ = 0;
	pickPage_ = 0;
	pickCursor_ = 0;
	confirmCursor_ = 1;
	reviewCursor_ = 0;
	magicPicking_ = false;
	hasPendingCode_ = false;
	frame_ = 0;
	trade_.reset();
	battleNet_.reset();
	battle_.reset();
	teamPicks_.clear();
	hasPendingBattleCode_ = false;
	msg_.clear();
}

void NetScene::Load(void)
{
}

void NetScene::LoadEnd(void)
{
}

void NetScene::Release(void)
{
	trade_.reset();		// とちゅうなら サーバーに「やめる」を おくる
	battleNet_.reset();
	battle_.reset();
	for (auto& pair : images_)
	{
		if (pair.second >= 0)
		{
			DeleteGraph(pair.second);
		}
	}
	images_.clear();
}

void NetScene::Close(void)
{
	Release();
	SceneManager::GetInstance()->PopScene();
}

// =============================================================
// 更新
// =============================================================

void NetScene::Update(void)
{
	if (data_ == nullptr || party_ == nullptr || box_ == nullptr)
	{
		Close();
		return;
	}
	frame_++;

	// あいことば入力から もどってきた
	if (hasPendingCode_)
	{
		hasPendingCode_ = false;
		StartCode(pendingCode_);
		return;
	}
	if (hasPendingBattleCode_)
	{
		hasPendingBattleCode_ = false;
		StartBattle(pendingBattleCode_);
		return;
	}

	// 対戦が おわって もどってきた
	if (battle_ != nullptr)
	{
		if (battle_->GetResult() == BattleScene::Result::NONE)
		{
			return;		// まだ はじまる ところ（演出中）
		}
		const BattleScene::Result r = battle_->GetResult();
		battleResult_ = (r == BattleScene::Result::WIN) ? 0
			: (r == BattleScene::Result::LOSE) ? 1
			: battle_->IsDraw() ? 2 : 3;
		battle_.reset();
		EndBattleNet();
		if (prevBgm_ >= 0)
		{
			AudioManager::GetInstance()->PlayBGM(static_cast<SoundID>(prevBgm_), AudioManager::BGM_FADE);
		}
		mode_ = Mode::BATTLE_RESULT;
		return;
	}

	// 対戦の じゅんび中
	if (battleNet_ != nullptr)
	{
		battleNet_->Update();
		UpdateBattleState();
		if (battle_ != nullptr)
		{
			return;		// たいせんを はじめた
		}
	}

	// 通信中は どの 画面でも 問いあわせを つづける
	if (trade_ != nullptr)
	{
		trade_->Update();
		UpdateTradeState();
	}

	switch (mode_)
	{
	case Mode::TOP:				UpdateTop();			break;
	case Mode::PICK:			UpdatePick();			break;
	case Mode::PICK_CONFIRM:	UpdatePickConfirm();	break;
	case Mode::CONNECT:			UpdateConnect();		break;
	case Mode::REVIEW:			UpdateReview();			break;
	case Mode::RESULT:			UpdateResult();			break;
	case Mode::TEAM:			UpdateTeam();			break;
	case Mode::TEAM_CONFIRM:	UpdateTeamConfirm();	break;
	case Mode::BATTLE_RESULT:	UpdateResult();			break;
	case Mode::MESSAGE:			UpdateMessage();		break;
	}
}

void NetScene::UpdateTop(void)
{
	if (IsCancel())
	{
		Close();
		return;
	}
	MoveCursor(topCursor_, TOP_COUNT);
	if (!IsDecide())
	{
		return;
	}

	switch (topCursor_)
	{
	case TOP_MAGIC:
		magicPicking_ = true;
		pickPage_ = 0;
		pickCursor_ = 0;
		BuildPickList();
		mode_ = Mode::PICK;
		break;

	case TOP_CODE_TRADE:
	{
		auto scene = std::make_shared<NameInputScene>();
		scene->Setup("あいことばを いれてね（ともだちと おなじに する）", code_,
			[this](bool decided, const std::string& name)
			{
				if (decided && !name.empty())
				{
					pendingCode_ = name;
					hasPendingCode_ = true;
				}
			});
		SceneManager::GetInstance()->PushScene(scene);
		break;
	}

	case TOP_RANDOM_BATTLE:
	case TOP_CODE_BATTLE:
	{
		std::vector<MonsterInstance> list;
		for (int i = 0; i < party_->GetCount(); i++)
		{
			list.push_back(*party_->Get(i));
		}
		if (NetBattle::MakeTeam(*data_, list).empty())
		{
			ShowMessage({ "たたかえる モンスターが いません" }, Mode::TOP);
			break;
		}
		if (topCursor_ == TOP_RANDOM_BATTLE)
		{
			StartBattle("");
			break;
		}
		auto scene = std::make_shared<NameInputScene>();
		scene->Setup("あいことばを いれてね（ともだちと おなじに する）", code_,
			[this](bool decided, const std::string& name)
			{
				if (decided && !name.empty())
				{
					pendingBattleCode_ = name;
					hasPendingBattleCode_ = true;
				}
			});
		SceneManager::GetInstance()->PushScene(scene);
		break;
	}

	default:
		Close();
		break;
	}
}

void NetScene::StartMagic(void)
{
	const MonsterInstance* mon = GetPick(offer_);
	if (mon == nullptr)
	{
		mode_ = Mode::TOP;
		return;
	}
	trade_ = std::make_unique<NetTrade>();
	trade_->SetOffer(*mon);
	trade_->Start(true, "", PlayerProfile::GetName(), data_);
	magicPicking_ = false;
	mode_ = Mode::CONNECT;
}

void NetScene::StartCode(const std::string& code)
{
	code_ = code;
	trade_ = std::make_unique<NetTrade>();
	trade_->Start(false, code_, PlayerProfile::GetName(), data_);
	magicPicking_ = false;
	mode_ = Mode::CONNECT;
}

void NetScene::EndTrade(void)
{
	if (trade_ != nullptr)
	{
		trade_->Cancel();
		trade_.reset();
	}
	magicPicking_ = false;
}

// 通信の ようすで 画面を うごかす
void NetScene::UpdateTradeState(void)
{
	if (trade_ == nullptr || mode_ == Mode::MESSAGE)
	{
		return;
	}

	switch (trade_->GetPhase())
	{
	case NetTrade::Phase::CHOOSE:
		if (mode_ == Mode::CONNECT || mode_ == Mode::REVIEW)
		{
			pickPage_ = 0;
			pickCursor_ = 0;
			BuildPickList();
			mode_ = Mode::PICK;
		}
		break;

	case NetTrade::Phase::REVIEW:
		if (mode_ == Mode::CONNECT)
		{
			reviewCursor_ = 0;
			mode_ = Mode::REVIEW;
		}
		break;

	case NetTrade::Phase::DONE:
		ApplyTrade();
		trade_.reset();
		mode_ = Mode::RESULT;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_LEVELUP);
		break;

	case NetTrade::Phase::CANCELLED:
		trade_.reset();
		ShowMessage({ "こうかんは とりやめに なりました。", "（あいてが やめたか、つうしんが きれました）" }, Mode::TOP);
		break;

	case NetTrade::Phase::FAILED:
	{
		const std::string err = trade_->GetError();
		trade_.reset();
		ShowMessage({ err.empty() ? std::string("つうしんに しっぱいしました") : err,
			"サーバーの せってい（Data/net_config.txt）も たしかめてね" }, Mode::TOP);
		break;
	}

	default:
		break;
	}
}

void NetScene::UpdatePick(void)
{
	if (IsCancel())
	{
		EndTrade();
		mode_ = Mode::TOP;
		return;
	}

	// ページ（てもち・ボックス）を かえる
	const int pages = PageCount();
	int dir = 0;
	if (Rep(KEY_INPUT_LEFT) || Trg(KEY_INPUT_Q))
	{
		dir = -1;
	}
	else if (Rep(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_E))
	{
		dir = 1;
	}
	if (dir != 0)
	{
		pickPage_ = (pickPage_ + dir + pages) % pages;
		pickCursor_ = 0;
		BuildPickList();
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}

	MoveCursor(pickCursor_, static_cast<int>(pickList_.size()));
	if (!IsDecide() || pickList_.empty())
	{
		return;
	}

	std::string reason;
	if (!CanOffer(pickList_[pickCursor_], reason))
	{
		ShowMessage({ reason }, Mode::PICK);
		return;
	}
	offer_ = pickList_[pickCursor_];
	confirmCursor_ = 0;
	mode_ = Mode::PICK_CONFIRM;
}

void NetScene::UpdatePickConfirm(void)
{
	if (IsCancel())
	{
		mode_ = Mode::PICK;
		return;
	}
	if (WithSe(Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_DOWN), SoundID::SE_CURSOR))
	{
		confirmCursor_ = 1 - confirmCursor_;
	}
	if (!IsDecide())
	{
		return;
	}
	if (confirmCursor_ != 0)
	{
		mode_ = Mode::PICK;
		return;
	}

	if (magicPicking_)
	{
		StartMagic();
		return;
	}
	const MonsterInstance* mon = GetPick(offer_);
	if (trade_ == nullptr || mon == nullptr)
	{
		mode_ = Mode::TOP;
		return;
	}
	trade_->SetOffer(*mon);
	mode_ = (trade_->GetPhase() == NetTrade::Phase::REVIEW) ? Mode::REVIEW : Mode::CONNECT;
	reviewCursor_ = 0;
}

void NetScene::UpdateConnect(void)
{
	if (battleNet_ != nullptr)
	{
		if (IsCancel())
		{
			EndBattleNet();
			ShowMessage({ "たいせんを やめました" }, Mode::TOP);
		}
		return;
	}
	if (trade_ == nullptr)
	{
		mode_ = Mode::TOP;
		return;
	}
	if (IsCancel())
	{
		EndTrade();
		ShowMessage({ "こうかんを やめました" }, Mode::TOP);
	}
}

void NetScene::UpdateReview(void)
{
	if (trade_ == nullptr)
	{
		mode_ = Mode::TOP;
		return;
	}
	// あいてが えらびなおしたら そのまま 見せかえる（REVIEW の まま）
	if (IsCancel())
	{
		EndTrade();
		ShowMessage({ "こうかんを やめました" }, Mode::TOP);
		return;
	}
	MoveCursor(reviewCursor_, 3);
	if (!IsDecide())
	{
		return;
	}
	switch (reviewCursor_)
	{
	case 0:		// こうかんする
		trade_->Accept();
		mode_ = Mode::CONNECT;
		break;
	case 1:		// えらびなおす
		trade_->ChooseAgain();
		pickPage_ = 0;
		pickCursor_ = 0;
		BuildPickList();
		mode_ = Mode::PICK;
		break;
	default:	// やめる
		EndTrade();
		ShowMessage({ "こうかんを やめました" }, Mode::TOP);
		break;
	}
}

void NetScene::ApplyTrade(void)
{
	received_ = trade_->GetOppOffer();
	oppName_ = ClipName(trade_->GetOppName(), 24);
	const MonsterInstance& sent = trade_->GetMyOffer();
	sentName_ = sent.IsEgg() ? std::string("タマゴ") : NameOf(sent);

	// だした モンスターが いた 場所に、うけとった モンスターを いれる
	MonsterInstance* slot = offer_.fromParty ? party_->Get(offer_.index) : box_->Get(offer_.box, offer_.slot);
	if (slot != nullptr)
	{
		*slot = received_;
	}
	else if (!party_->Add(received_))
	{
		box_->Add(received_);	// ねんのため（ふつうは 通らない）
	}

	// こうかんの あとは すぐ セーブ（ゲームを とじても きえないように）
	saved_ = saveFunc_ ? saveFunc_() : false;
}

void NetScene::UpdateResult(void)
{
	if (IsDecide() || IsCancel())
	{
		mode_ = Mode::TOP;
	}
}

void NetScene::UpdateMessage(void)
{
	if (IsDecide() || IsCancel())
	{
		mode_ = returnMode_;
		// とちゅうで 通信が おわっていたら トップへ
		if ((mode_ == Mode::CONNECT || mode_ == Mode::REVIEW) && trade_ == nullptr && battleNet_ == nullptr)
		{
			mode_ = Mode::TOP;
		}
		if ((mode_ == Mode::TEAM || mode_ == Mode::TEAM_CONFIRM) && battleNet_ == nullptr)
		{
			mode_ = Mode::TOP;
		}
	}
}

// -------------------------------------------------------------
// 対戦
// -------------------------------------------------------------

void NetScene::StartBattle(const std::string& code)
{
	std::vector<MonsterInstance> list;
	for (int i = 0; i < party_->GetCount(); i++)
	{
		list.push_back(*party_->Get(i));
	}
	battleCode_ = !code.empty();
	if (battleCode_)
	{
		code_ = code;
	}
	battleNet_ = std::make_unique<NetBattle>();
	battleNet_->Start(code, PlayerProfile::GetName(), data_, NetBattle::MakeTeam(*data_, list));
	teamPicks_.clear();
	teamCursor_ = 0;
	mode_ = Mode::CONNECT;
}

void NetScene::EndBattleNet(void)
{
	if (battleNet_ != nullptr)
	{
		battleNet_->Cancel();
		battleNet_.reset();
	}
}

void NetScene::UpdateBattleState(void)
{
	if (battleNet_ == nullptr || mode_ == Mode::MESSAGE)
	{
		return;
	}
	switch (battleNet_->GetPhase())
	{
	case NetBattle::Phase::TEAM:
		if (mode_ == Mode::CONNECT)
		{
			teamPicks_.clear();
			teamCursor_ = 0;
			mode_ = Mode::TEAM;
		}
		break;

	case NetBattle::Phase::READY:
	{
		// 2人とも えらんだ：たいせん かいし（てもちの かわりに レベル50の コピーで たたかう）
		battleParty_.Init();
		for (const MonsterInstance& m : battleNet_->GetMyPicked())
		{
			battleParty_.Add(m);
		}
		battleOppName_ = ClipName(battleNet_->GetOppName(), 24);
		prevBgm_ = static_cast<int>(AudioManager::GetInstance()->GetCurrentBgm());
		battle_ = std::make_shared<BattleScene>();
		battle_->SetupOnline(data_, &battleParty_, battleNet_->GetOppPicked(), battleOppName_,
			battleNet_.get(), battleNet_->GetSide(), battleNet_->GetSeed());
		battle_->SetItems(items_, nullptr);		// もちものの 効果だけ（バッグは つかわない）
		BattleTransitionScene::Start(battle_, BattleIntro::TRAINER);
		break;
	}

	case NetBattle::Phase::CANCELLED:
		battleNet_.reset();
		ShowMessage({ "たいせんは とりやめに なりました。", "（あいてが やめたか、つうしんが きれました）" }, Mode::TOP);
		break;

	case NetBattle::Phase::FAILED:
	{
		const std::string err = battleNet_->GetError();
		battleNet_.reset();
		ShowMessage({ err.empty() ? std::string("つうしんに しっぱいしました") : err,
			"サーバーの せってい（Data/net_config.txt）も たしかめてね" }, Mode::TOP);
		break;
	}

	default:
		break;
	}
}

void NetScene::UpdateTeam(void)
{
	if (battleNet_ == nullptr)
	{
		mode_ = Mode::TOP;
		return;
	}
	if (IsCancel())
	{
		if (!teamPicks_.empty())
		{
			teamPicks_.pop_back();		// えらんだ ものを 1つ もどす
			return;
		}
		EndBattleNet();
		ShowMessage({ "たいせんを やめました" }, Mode::TOP);
		return;
	}

	const auto& team = battleNet_->GetMyTeam();
	MoveCursor(teamCursor_, static_cast<int>(team.size()));
	if (!IsDecide() || team.empty())
	{
		return;
	}

	// えらぶ／はずす（えらんだ じゅんに 1・2・3。1ばんが さいしょに 出る）
	auto it = std::find(teamPicks_.begin(), teamPicks_.end(), teamCursor_);
	if (it != teamPicks_.end())
	{
		teamPicks_.erase(it);
		return;
	}
	const int need = NetBattle::PickCount(static_cast<int>(team.size()));
	if (static_cast<int>(teamPicks_.size()) < need)
	{
		teamPicks_.push_back(teamCursor_);
	}
	if (static_cast<int>(teamPicks_.size()) == need)
	{
		confirmCursor_ = 0;
		mode_ = Mode::TEAM_CONFIRM;
	}
}

void NetScene::UpdateTeamConfirm(void)
{
	if (battleNet_ == nullptr)
	{
		mode_ = Mode::TOP;
		return;
	}
	if (IsCancel())
	{
		teamPicks_.pop_back();
		mode_ = Mode::TEAM;
		return;
	}
	if (WithSe(Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_DOWN), SoundID::SE_CURSOR))
	{
		confirmCursor_ = 1 - confirmCursor_;
	}
	if (!IsDecide())
	{
		return;
	}
	if (confirmCursor_ != 0)
	{
		teamPicks_.pop_back();
		mode_ = Mode::TEAM;
		return;
	}
	battleNet_->SetPicks(teamPicks_);
	mode_ = Mode::CONNECT;		// あいてを まつ（そろえば すぐ はじまる）
}

void NetScene::ShowMessage(const std::vector<std::string>& lines, Mode returnMode)
{
	msg_ = lines;
	returnMode_ = returnMode;
	mode_ = Mode::MESSAGE;
}

// -------------------------------------------------------------
// モンスター えらび
// -------------------------------------------------------------

int NetScene::PageCount(void) const
{
	return 1 + box_->GetBoxCount();
}

void NetScene::BuildPickList(void)
{
	pickList_.clear();
	if (pickPage_ == 0)
	{
		for (int i = 0; i < party_->GetCount(); i++)
		{
			PickEntry e;
			e.fromParty = true;
			e.index = i;
			pickList_.push_back(e);
		}
	}
	else
	{
		const int b = pickPage_ - 1;
		for (int s = 0; s < MonsterBox::SLOT_COUNT; s++)
		{
			if (box_->Get(b, s) != nullptr)
			{
				PickEntry e;
				e.fromParty = false;
				e.box = b;
				e.slot = s;
				pickList_.push_back(e);
			}
		}
	}
	pickCursor_ = std::max(0, std::min(pickCursor_, static_cast<int>(pickList_.size()) - 1));
}

const MonsterInstance* NetScene::GetPick(const PickEntry& e) const
{
	return e.fromParty ? party_->Get(e.index) : box_->Get(e.box, e.slot);
}

bool NetScene::CanOffer(const PickEntry& e, std::string& reason) const
{
	if (GetPick(e) == nullptr)
	{
		reason = "そこには モンスターが いません";
		return false;
	}
	if (e.fromParty)
	{
		// てもちに たたかえる モンスターが のこるか
		for (int i = 0; i < party_->GetCount(); i++)
		{
			const MonsterInstance* m = party_->Get(i);
			if (i != e.index && m != nullptr && !m->IsEgg() && m->currentHp > 0)
			{
				return true;
			}
		}
		reason = "その モンスターを だすと たたかえる モンスターが いなくなります";
		return false;
	}
	return true;
}

// =============================================================
// 描画
// =============================================================

void NetScene::Draw(void)
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 127);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	if (data_ == nullptr || party_ == nullptr || box_ == nullptr)
	{
		return;
	}

	UiSkin::DrawWindow(SX(20), SY(20), SX(620), SY(460));
	UiSkin::DrawTitle(SX(36), SY(28), "つうしん");

	const Mode shown = (mode_ == Mode::MESSAGE) ? returnMode_ : mode_;
	switch (shown)
	{
	case Mode::TOP:				DrawTop();		break;
	case Mode::PICK:			DrawPick();		break;
	case Mode::PICK_CONFIRM:
		DrawPick();
		{
			const MonsterInstance* mon = GetPick(offer_);
			DrawYesNo((mon != nullptr ? NameOf(*mon) : std::string("？")) + "を こうかんに だしますか？", confirmCursor_);
		}
		break;
	case Mode::CONNECT:			DrawConnect();	break;
	case Mode::REVIEW:			DrawReview();	break;
	case Mode::RESULT:			DrawResult();	break;
	case Mode::TEAM:			DrawTeam();		break;
	case Mode::TEAM_CONFIRM:
		DrawTeam();
		DrawYesNo("この じゅんばんで たたかいますか？", confirmCursor_);
		break;
	case Mode::BATTLE_RESULT:	DrawBattleResult();	break;
	default:									break;
	}
	if (mode_ == Mode::MESSAGE)
	{
		DrawMessage();
	}
}

void NetScene::DrawTop(void)
{
	for (int i = 0; i < TOP_COUNT; i++)
	{
		const int y = SY(80 + i * 40);
		if (i == topCursor_)
		{
			UiSkin::DrawSelectRow(SX(60), y, SX(320));
			UiSkin::DrawCursor(SX(44), y);
		}
		DrawFormatString(SX(68), y, UiSkin::TEXT, "%s", TOP_LABELS[i]);
	}

	UiSkin::DrawSubWindow(SX(32), SY(320), SX(608), SY(444));
	DrawFormatString(SX(50), SY(336), UiSkin::TEXT, "%s", TOP_HELP[topCursor_]);
	DrawFormatString(SX(50), SY(400), UiSkin::TEXT_SUB, "インターネットで つながります（おなじ Wi-Fi で なくても OK）");
}

void NetScene::DrawPick(void)
{
	const std::string page = (pickPage_ == 0) ? std::string("てもち") : box_->GetBoxName(pickPage_ - 1);
	DrawFormatString(SX(200), SY(30), UiSkin::GOLD, "← %s →", page.c_str());
	DrawFormatString(SX(44), SY(62), UiSkin::TEXT_SUB, "こうかんに だす モンスターを えらんでね");

	if (pickList_.empty())
	{
		DrawFormatString(SX(60), SY(100), UiSkin::TEXT_SUB, "ここには モンスターが いません");
	}
	const int total = static_cast<int>(pickList_.size());
	int top = pickCursor_ - PICK_ROWS / 2;
	top = std::max(0, std::min(top, total - PICK_ROWS));
	for (int row = 0; row < PICK_ROWS && top + row < total; row++)
	{
		const int index = top + row;
		const MonsterInstance* mon = GetPick(pickList_[index]);
		if (mon == nullptr)
		{
			continue;
		}
		const int y = SY(94 + row * PICK_ROW_H);
		if (index == pickCursor_)
		{
			UiSkin::DrawSelectRow(SX(54), y, SX(586));
			UiSkin::DrawCursor(SX(40), y);
		}
		DrawImageFit(GetImage(PictureOf(*mon)), SX(58), y - SY(4), SY(28));
		std::string reason;
		const unsigned int color = CanOffer(pickList_[index], reason) ? UiSkin::TEXT : UiSkin::TEXT_OFF;
		DrawFormatString(SX(94), y, color, "%s", MonsterParty::Label(*mon).c_str());
		if (!mon->IsEgg())
		{
			DrawFormatString(SX(420), y, color, "Lv%d", mon->level);
		}
	}
	if (top > 0)
	{
		UiSkin::DrawScrollArrow(SX(590), SY(88), true);
	}
	if (top + PICK_ROWS < total)
	{
		UiSkin::DrawScrollArrow(SX(590), SY(94 + PICK_ROWS * PICK_ROW_H - 20), false);
	}

	UiSkin::DrawSubWindow(SX(32), SY(346), SX(608), SY(444));
	if (trade_ != nullptr && trade_->HasOppOffer())
	{
		const MonsterInstance& opp = trade_->GetOppOffer();
		DrawFormatString(SX(50), SY(358), UiSkin::TEXT, "あいての モンスター：%s  %s", opp.IsEgg() ? "タマゴ" : NameOf(opp).c_str(),
			opp.IsEgg() ? "" : ("Lv" + std::to_string(opp.level)).c_str());
	}
	else if (trade_ != nullptr)
	{
		DrawFormatString(SX(50), SY(358), UiSkin::TEXT_SUB, "あいて：%s（えらんでいます）", ClipName(trade_->GetOppName(), 24).c_str());
	}
	DrawFormatString(SX(50), SY(416), UiSkin::TEXT_SUB, "←→・Q/E：てもち／ボックス　Enter：えらぶ　ESC：やめる");
}

void NetScene::DrawConnect(void)
{
	std::string line1;
	std::string line2;
	if (battleNet_ != nullptr)
	{
		switch (battleNet_->GetPhase())
		{
		case NetBattle::Phase::CONNECTING:
			line1 = "サーバーに つないでいます";
			if (battleNet_->IsSlowStart())
			{
				line2 = "（サーバーを おこしています。1ぷんほど かかることが あります）";
			}
			break;
		case NetBattle::Phase::WAITING:
			line1 = battleCode_ ? "あいことば「" + code_ + "」で あいてを まっています" : "たいせんの あいてを さがしています";
			break;
		case NetBattle::Phase::WAIT_PICK:
		case NetBattle::Phase::READY:
			line1 = "あいてが モンスターを えらんでいます";
			break;
		default:
			line1 = "つうしん しています";
			break;
		}
	}
	else if (trade_ != nullptr)
	{
		switch (trade_->GetPhase())
		{
		case NetTrade::Phase::CONNECTING:
			line1 = "サーバーに つないでいます";
			if (trade_->IsSlowStart())
			{
				line2 = "（サーバーを おこしています。1ぷんほど かかることが あります）";
			}
			break;
		case NetTrade::Phase::WAITING:
			line1 = trade_->IsMagic() ? "こうかんの あいてを さがしています" : "あいことば「" + code_ + "」で あいてを まっています";
			break;
		case NetTrade::Phase::WAIT_OFFER:
			line1 = trade_->IsMagic() ? "こうかん しています" : "あいてが モンスターを えらんでいます";
			break;
		case NetTrade::Phase::WAIT_ACCEPT:
			line1 = trade_->IsMagic() ? "こうかん しています" : "あいての へんじを まっています";
			break;
		default:
			line1 = "つうしん しています";
			break;
		}
	}
	// 「・」が ふえたり へったり（うごいている ことが わかるように）
	const int dots = (frame_ / 20) % 4;
	for (int i = 0; i < dots; i++)
	{
		line1 += "・";
	}

	DrawFormatString(SX(80), SY(180), UiSkin::TEXT, "%s", line1.c_str());
	if (!line2.empty())
	{
		DrawFormatString(SX(80), SY(214), UiSkin::TEXT_SUB, "%s", line2.c_str());
	}
	if (trade_ != nullptr && (trade_->GetPhase() == NetTrade::Phase::WAIT_OFFER || trade_->GetPhase() == NetTrade::Phase::WAIT_ACCEPT))
	{
		const MonsterInstance& mine = trade_->GetMyOffer();
		DrawFormatString(SX(80), SY(260), UiSkin::TEXT_SUB, "だす モンスター：%s", mine.IsEgg() ? "タマゴ" : NameOf(mine).c_str());
		if (!trade_->IsMagic())
		{
			DrawFormatString(SX(80), SY(288), UiSkin::TEXT_SUB, "あいて：%s", ClipName(trade_->GetOppName(), 24).c_str());
		}
	}
	DrawFormatString(SX(80), SY(410), UiSkin::TEXT_SUB, "ESC：やめる");
}

void NetScene::DrawMonsterCard(int x1, int y1, int x2, int y2, const char* label, const MonsterInstance& mon)
{
	UiSkin::DrawSubWindow(x1, y1, x2, y2);
	DrawFormatString(x1 + SX(12), y1 + SY(10), UiSkin::GOLD, "%s", label);
	DrawImageFit(GetImage(PictureOf(mon)), x1 + SX(12), y1 + SY(40), SY(96));
	if (mon.IsEgg())
	{
		DrawFormatString(x1 + SX(120), y1 + SY(48), UiSkin::TEXT, "タマゴ");
		return;
	}
	DrawFormatString(x1 + SX(120), y1 + SY(48), UiSkin::TEXT, "%s", MonsterParty::Label(mon).c_str());
	DrawFormatString(x1 + SX(120), y1 + SY(76), UiSkin::TEXT, "Lv%d", mon.level);
	const MonsterMasterData* master = data_->GetMonster(mon.monsterId);
	if (master != nullptr)
	{
		if (master->type2 != ElementType::NONE)
		{
			DrawFormatString(x1 + SX(120), y1 + SY(104), UiSkin::TEXT_SUB, "%s / %s", TypeName(master->type1), TypeName(master->type2));
		}
		else
		{
			DrawFormatString(x1 + SX(120), y1 + SY(104), UiSkin::TEXT_SUB, "%s", TypeName(master->type1));
		}
		if (!mon.nickname.empty() && mon.nickname != master->name)
		{
			DrawFormatString(x1 + SX(12), y1 + SY(146), UiSkin::TEXT_SUB, "（%s）", master->name.c_str());
		}
	}
	if (mon.heldItemId > 0)
	{
		DrawFormatString(x1 + SX(12), y1 + SY(172), UiSkin::TEXT_SUB, "どうぐを もっている");
	}
}

void NetScene::DrawReview(void)
{
	if (trade_ == nullptr)
	{
		return;
	}
	DrawMonsterCard(SX(32), SY(60), SX(316), SY(270), "あなた", trade_->GetMyOffer());
	const std::string oppLabel = "あいて：" + ClipName(trade_->GetOppName(), 24);
	DrawMonsterCard(SX(324), SY(60), SX(608), SY(270), oppLabel.c_str(), trade_->GetOppOffer());

	static const char* const OPTIONS[3] = { "こうかんする", "えらびなおす", "やめる" };
	for (int i = 0; i < 3; i++)
	{
		const int y = SY(290 + i * 36);
		if (i == reviewCursor_)
		{
			UiSkin::DrawSelectRow(SX(60), y, SX(320));
			UiSkin::DrawCursor(SX(44), y);
		}
		DrawFormatString(SX(68), y, UiSkin::TEXT, "%s", OPTIONS[i]);
	}
	DrawFormatString(SX(340), SY(300), UiSkin::TEXT_SUB, "ふたりとも「こうかんする」を");
	DrawFormatString(SX(340), SY(326), UiSkin::TEXT_SUB, "えらぶと こうかん します");
}

void NetScene::DrawResult(void)
{
	DrawImageFit(GetImage(PictureOf(received_)), SX(250), SY(70), SY(140));
	const std::string recvName = received_.IsEgg() ? std::string("タマゴ") : NameOf(received_);
	DrawFormatString(SX(80), SY(230), UiSkin::TEXT, "%sを おくって", sentName_.c_str());
	DrawFormatString(SX(80), SY(262), UiSkin::GOLD, "%sが やってきた！", recvName.c_str());
	if (!oppName_.empty())
	{
		DrawFormatString(SX(80), SY(294), UiSkin::TEXT_SUB, "こうかんした あいて：%s", oppName_.c_str());
	}
	DrawFormatString(SX(80), SY(330), saved_ ? UiSkin::TEXT_SUB : UiSkin::ALERT, "%s",
		saved_ ? "レポートに しっかり かきのこしました" : "セーブに しっぱいしました。メニューから セーブしてね");
	DrawFormatString(SX(80), SY(410), UiSkin::TEXT_SUB, "Enter：もどる");
}

void NetScene::DrawTeam(void)
{
	if (battleNet_ == nullptr)
	{
		return;
	}
	const auto& team = battleNet_->GetMyTeam();
	const auto& opp = battleNet_->GetOppTeam();
	const int need = NetBattle::PickCount(static_cast<int>(team.size()));

	DrawFormatString(SX(200), SY(30), UiSkin::GOLD, "たたかう %dひきを えらんでね", need);

	// じぶんの チーム（えらんだ じゅんに 番号）
	UiSkin::DrawSubWindow(SX(32), SY(60), SX(372), SY(340));
	DrawFormatString(SX(44), SY(68), UiSkin::TEXT_SUB, "あなた（レベル50）");
	for (int i = 0; i < static_cast<int>(team.size()); i++)
	{
		const int y = SY(96 + i * 40);
		if (i == teamCursor_ && mode_ == Mode::TEAM)
		{
			UiSkin::DrawSelectRow(SX(54), y, SX(362));
			UiSkin::DrawCursor(SX(40), y);
		}
		auto it = std::find(teamPicks_.begin(), teamPicks_.end(), i);
		if (it != teamPicks_.end())
		{
			DrawFormatString(SX(330), y, UiSkin::GOLD, "%d", static_cast<int>(it - teamPicks_.begin()) + 1);
		}
		DrawImageFit(GetImage(PictureOf(team[i])), SX(58), y - SY(6), SY(32));
		DrawFormatString(SX(96), y, UiSkin::TEXT, "%s", MonsterParty::Label(team[i]).c_str());
	}

	// あいての チーム（見せあい）
	UiSkin::DrawSubWindow(SX(380), SY(60), SX(608), SY(340));
	DrawFormatString(SX(392), SY(68), UiSkin::TEXT_SUB, "あいて：%s", ClipName(battleNet_->GetOppName(), 16).c_str());
	for (int i = 0; i < static_cast<int>(opp.size()); i++)
	{
		const int y = SY(96 + i * 40);
		DrawImageFit(GetImage(PictureOf(opp[i])), SX(392), y - SY(6), SY(32));
		const MonsterMasterData* master = data_->GetMonster(opp[i].monsterId);
		DrawFormatString(SX(430), y, UiSkin::TEXT, "%s", master != nullptr ? master->name.c_str() : "???");
	}

	UiSkin::DrawSubWindow(SX(32), SY(346), SX(608), SY(444));
	const MonsterInstance* cur = (teamCursor_ < static_cast<int>(team.size())) ? &team[teamCursor_] : nullptr;
	if (cur != nullptr)
	{
		const MonsterMasterData* master = data_->GetMonster(cur->monsterId);
		if (master != nullptr)
		{
			std::string types = TypeName(master->type1);
			if (master->type2 != ElementType::NONE)
			{
				types += std::string(" / ") + TypeName(master->type2);
			}
			DrawFormatString(SX(50), SY(358), UiSkin::TEXT, "%s　%s　HP %d", MonsterParty::Label(*cur).c_str(), types.c_str(),
				MonsterParty::GetMaxHp(*data_, *cur));
		}
	}
	DrawFormatString(SX(50), SY(388), UiSkin::TEXT_SUB, "1ばんの モンスターが さいしょに 出ます");
	DrawFormatString(SX(50), SY(416), UiSkin::TEXT_SUB, "Enter：えらぶ／はずす　ESC：1つ もどす（なければ やめる）");
}

void NetScene::DrawBattleResult(void)
{
	static const char* const TEXTS[4] = { "かった！", "まけた…", "ひきわけ", "つうしんが きれました" };
	const int r = std::max(0, std::min(battleResult_, 3));
	DrawFormatString(SX(80), SY(170), (r == 0) ? UiSkin::GOLD : UiSkin::TEXT, "%s との たいせん：%s",
		battleOppName_.c_str(), TEXTS[r]);
	DrawFormatString(SX(80), SY(214), UiSkin::TEXT_SUB, "（てもちの モンスターは もとの まま です）");
	DrawFormatString(SX(80), SY(410), UiSkin::TEXT_SUB, "Enter：もどる");
}

void NetScene::DrawYesNo(const std::string& question, int cursor)
{
	UiSkin::DrawWindow(SX(90), SY(180), SX(550), SY(300));
	DrawFormatString(SX(114), SY(200), UiSkin::TEXT, "%s", question.c_str());
	const char* labels[2] = { "はい", "いいえ" };
	for (int i = 0; i < 2; i++)
	{
		const int x = SX(180 + i * 160);
		if (i == cursor)
		{
			UiSkin::DrawCursor(x - SX(22), SY(254));
		}
		DrawFormatString(x, SY(254), UiSkin::TEXT, "%s", labels[i]);
	}
}

void NetScene::DrawMessage(void)
{
	UiSkin::DrawMessageWindow(SX(20), SY(360), SX(620), SY(450));
	for (size_t i = 0; i < msg_.size() && i < 3; i++)
	{
		DrawFormatString(SX(40), SY(376) + static_cast<int>(i) * SY(26), UiSkin::TEXT, "%s", msg_[i].c_str());
	}
}

// =============================================================
// 補助
// =============================================================

int NetScene::GetImage(const std::string& path)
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
	images_[path] = handle;
	return handle;
}

void NetScene::DrawImageFit(int img, int x, int y, int size)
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

std::string NetScene::NameOf(const MonsterInstance& mon) const
{
	if (!mon.nickname.empty())
	{
		return ClipName(mon.nickname, 24);
	}
	const MonsterMasterData* master = data_->GetMonster(mon.monsterId);
	return (master != nullptr) ? master->name : std::string("???");
}

std::string NetScene::PictureOf(const MonsterInstance& mon) const
{
	if (mon.IsEgg())
	{
		return MonsterData::EGG_IMAGE;
	}
	const MonsterMasterData* master = data_->GetMonster(mon.monsterId);
	return (master != nullptr) ? MonsterData::PictureOf(master->iconPath, mon) : std::string();
}

int NetScene::SX(int x) const
{
	return x * Application::SCREEN_SIZE_X / BASE_W;
}

int NetScene::SY(int y) const
{
	return y * Application::SCREEN_SIZE_Y / BASE_H;
}
