#include "BoxScene.h"
#include "../../UI/StatRadar.h"
#include "../../UI/UiSkin.h"
#include "../../../AppSystem/Audio/AudioManager.h"

#include <algorithm>
#include <DxLib.h>

#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../Object/Monster/MonsterData.h"
#include "../../Object/Monster/MonsterParty.h"
#include "../../Object/Monster/Monsterbox.h"
#include "../SceneManager.h"
#include "../NameInputScene/NameInputScene.h"

namespace
{
	// 操作メニューの表示名（BoxScene::ActionId の順）
	const char* const ACTION_LABELS[] =
	{
		"あずける", "てもちに くわえる", "いれかえる", "にがす", "いどう", "ボックスの なまえ", "もどる",
	};

	// 色（0xRRGGBB）
	const unsigned int BLACK = 0x000000;
	const unsigned int WHITE = 0xFFFFFF;
	const unsigned int GRAY = 0x999999;
	const unsigned int RED = 0xCC2222;
	const unsigned int ORANGE = 0xFF8800;

	const int PARTY_ROW_H = 44;		// てもち1匹分の高さ
	const int CELL_SIZE = 52;		// ボックスの1マスの大きさ

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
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

	bool IsUp(void) { return WithSe(Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_W), SoundID::SE_CURSOR); }
	bool IsDown(void) { return WithSe(Trg(KEY_INPUT_DOWN) || Trg(KEY_INPUT_S), SoundID::SE_CURSOR); }
	bool IsLeft(void) { return WithSe(Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_A), SoundID::SE_CURSOR); }
	bool IsRight(void) { return WithSe(Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_D), SoundID::SE_CURSOR); }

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
}

BoxScene::BoxScene(void)
{
}

BoxScene::~BoxScene(void)
{
}

void BoxScene::Setup(const MonsterData* data, MonsterParty* party, MonsterBox* box)
{
	data_ = data;
	party_ = party;
	box_ = box;
}

void BoxScene::Init(void)
{
	// ボックスの1画面（列 x 行）が、1ボックスの収容数と合っているか
	static_assert(GRID_COLS * GRID_ROWS == MonsterBox::SLOT_COUNT,
		"ボックスの列数x行数が SLOT_COUNT と合っていません");

	mode_ = Mode::SELECT;
	returnMode_ = Mode::SELECT;
	panel_ = Panel::PARTY;
	partyCursor_ = 0;
	boxIndex_ = 0;
	boxCursor_ = 0;
	actionCursor_ = 0;
	swapCursor_ = 0;
	confirmCursor_ = 1;
	actions_.clear();
	msg_.clear();
}

void BoxScene::Load(void)
{
}

void BoxScene::LoadEnd(void)
{
}

void BoxScene::Update(void)
{
	// 必要なデータが渡されていなければ、何もせず閉じる
	if (data_ == nullptr || party_ == nullptr || box_ == nullptr)
	{
		Close();
		return;
	}

	switch (mode_)
	{
	case Mode::SELECT:			UpdateSelect();			break;
	case Mode::ACTION:			UpdateAction();			break;
	case Mode::SWAP_SELECT:		UpdateSwapSelect();		break;
	case Mode::CONFIRM_RELEASE:	UpdateConfirmRelease();	break;
	case Mode::MOVE:			UpdateMove();			break;
	case Mode::MESSAGE:			UpdateMessage();		break;
	}
}

void BoxScene::Draw(void)
{
	// 後ろのゲーム画面を暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 127);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, BLACK, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	if (data_ == nullptr || party_ == nullptr || box_ == nullptr)
	{
		return;
	}

	DrawWindow(SX(20), SY(20), SX(620), SY(460));
	UiSkin::DrawTitle(SX(36), SY(28), "ボックス");

	DrawPartyPanel();
	DrawBoxPanel();
	DrawInfoPanel();

	switch (mode_)
	{
	case Mode::ACTION:				DrawActionWindow();		break;
	case Mode::CONFIRM_RELEASE:		DrawConfirmWindow();	break;
	case Mode::MESSAGE:				DrawMessage();			break;
	default:												break;
	}
}

void BoxScene::Release(void)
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

void BoxScene::UpdateSelect(void)
{
	if (IsCancel())
	{
		Close();
		return;
	}

	// ボックスの切り替え
	SwitchBox();
	if (Trg(KEY_INPUT_R))
	{
		RenameBox();
		return;
	}

	if (panel_ == Panel::PARTY)
	{
		const int count = party_->GetCount();
		if (count > 0)
		{
			if (IsUp())
			{
				partyCursor_ = (partyCursor_ + count - 1) % count;
			}
			else if (IsDown())
			{
				partyCursor_ = (partyCursor_ + 1) % count;
			}
		}

		if (IsRight())
		{
			panel_ = Panel::BOX;
		}
		else if (IsDecide() && party_->Get(partyCursor_) != nullptr)
		{
			OpenAction();
		}
	}
	else
	{
		MoveInBox();

		if (panel_ == Panel::BOX && IsDecide())
		{
			OpenAction();
		}
	}
}

void BoxScene::SwitchBox(void)
{
	if (Trg(KEY_INPUT_Q))
	{
		boxIndex_ = (boxIndex_ + MonsterBox::BOX_COUNT - 1) % MonsterBox::BOX_COUNT;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
	else if (Trg(KEY_INPUT_E))
	{
		boxIndex_ = (boxIndex_ + 1) % MonsterBox::BOX_COUNT;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
}

void BoxScene::RenameBox(void)
{
	const int index = boxIndex_;
	auto scene = std::make_shared<NameInputScene>();
	scene->Setup("ボックスの あたらしい なまえは？", box_->GetBoxName(index),
		[this, index](bool decided, const std::string& name)
		{
			if (decided && !name.empty())
			{
				box_->SetBoxName(index, name);
			}
		});
	SceneManager::GetInstance()->PushScene(scene);
}

// いどう：うつす 先を えらぶ。あいている マスなら うつし、ほかの 子が いたら 入れかえる
void BoxScene::UpdateMove(void)
{
	if (IsCancel())
	{
		boxIndex_ = moveBox_;		// やめる：もとの 場所に もどる
		boxCursor_ = moveSlot_;
		mode_ = Mode::SELECT;
		return;
	}
	SwitchBox();
	MoveInBox();
	panel_ = Panel::BOX;			// てもちの ほうへは 行かない
	if (!IsDecide())
	{
		return;
	}
	mode_ = Mode::SELECT;
	if (boxIndex_ == moveBox_ && boxCursor_ == moveSlot_)
	{
		return;		// うごかして いない
	}
	const MonsterInstance* from = box_->Get(moveBox_, moveSlot_);
	if (from == nullptr)
	{
		return;
	}
	const MonsterInstance* to = box_->Get(boxIndex_, boxCursor_);
	const std::string name = from->IsEgg() ? std::string("タマゴ") : NameOf(*from);
	const std::string other = (to == nullptr) ? std::string() : (to->IsEgg() ? std::string("タマゴ") : NameOf(*to));
	if (!box_->Move(moveBox_, moveSlot_, boxIndex_, boxCursor_))
	{
		ShowMessage({ "うつすことが できなかった！" }, Mode::SELECT);
	}
	else if (!other.empty())
	{
		ShowMessage({ name + "と " + other + "の", "ばしょを いれかえた！" }, Mode::SELECT);
	}
	else if (boxIndex_ != moveBox_)
	{
		ShowMessage({ name + "を", box_->GetBoxName(boxIndex_) + "に うつした！" }, Mode::SELECT);
	}
}

void BoxScene::MoveInBox(void)
{
	int col = boxCursor_ % GRID_COLS;
	int row = boxCursor_ / GRID_COLS;

	if (IsUp())
	{
		row = (row + GRID_ROWS - 1) % GRID_ROWS;
	}
	else if (IsDown())
	{
		row = (row + 1) % GRID_ROWS;
	}
	else if (IsLeft())
	{
		if (col == 0)
		{
			// 左端でさらに左：てもちへ
			panel_ = Panel::PARTY;
			ClampCursors();
			return;
		}
		col--;
	}
	else if (IsRight())
	{
		col = (col + 1) % GRID_COLS;
	}

	boxCursor_ = row * GRID_COLS + col;
}

void BoxScene::OpenAction(void)
{
	actions_.clear();
	if (panel_ == Panel::PARTY)
	{
		actions_.push_back(ActionId::DEPOSIT);
	}
	else if (box_->Get(boxIndex_, boxCursor_) != nullptr)
	{
		actions_.push_back(ActionId::WITHDRAW);
		actions_.push_back(ActionId::SWAP);
		actions_.push_back(ActionId::MOVE);
		actions_.push_back(ActionId::RELEASE);
	}
	if (panel_ == Panel::BOX)
	{
		actions_.push_back(ActionId::RENAME_BOX);
	}
	actions_.push_back(ActionId::BACK);

	actionCursor_ = 0;
	mode_ = Mode::ACTION;
}

void BoxScene::UpdateAction(void)
{
	if (IsCancel())
	{
		mode_ = Mode::SELECT;
		return;
	}

	const int count = static_cast<int>(actions_.size());
	if (IsUp())
	{
		actionCursor_ = (actionCursor_ + count - 1) % count;
	}
	else if (IsDown())
	{
		actionCursor_ = (actionCursor_ + 1) % count;
	}

	if (!IsDecide())
	{
		return;
	}

	switch (actions_[actionCursor_])
	{
	case ActionId::DEPOSIT:
		DoDeposit();
		break;

	case ActionId::WITHDRAW:
		DoWithdraw();
		break;

	case ActionId::SWAP:
		if (party_->GetCount() == 0)
		{
			ShowMessage({ "いれかえる てもちの モンスターが いない！" }, Mode::SELECT);
		}
		else
		{
			swapCursor_ = std::min(partyCursor_, party_->GetCount() - 1);
			mode_ = Mode::SWAP_SELECT;
		}
		break;

	case ActionId::RELEASE:
		confirmCursor_ = 1;		// 最初は「いいえ」
		mode_ = Mode::CONFIRM_RELEASE;
		break;

	case ActionId::MOVE:
		moveBox_ = boxIndex_;
		moveSlot_ = boxCursor_;
		mode_ = Mode::MOVE;
		break;

	case ActionId::RENAME_BOX:
		mode_ = Mode::SELECT;
		RenameBox();
		break;

	case ActionId::BACK:
		mode_ = Mode::SELECT;
		break;
	}
}

void BoxScene::UpdateSwapSelect(void)
{
	if (IsCancel())
	{
		mode_ = Mode::SELECT;
		return;
	}

	const int count = party_->GetCount();
	if (count <= 0)
	{
		mode_ = Mode::SELECT;
		return;
	}

	if (IsUp())
	{
		swapCursor_ = (swapCursor_ + count - 1) % count;
	}
	else if (IsDown())
	{
		swapCursor_ = (swapCursor_ + 1) % count;
	}

	if (IsDecide())
	{
		DoSwap(swapCursor_);
	}
}

void BoxScene::UpdateConfirmRelease(void)
{
	if (IsCancel())
	{
		mode_ = Mode::SELECT;
		return;
	}

	if (IsLeft() || IsRight() || IsUp() || IsDown())
	{
		confirmCursor_ = 1 - confirmCursor_;
	}

	if (!IsDecide())
	{
		return;
	}

	if (confirmCursor_ == 0)
	{
		DoRelease();
	}
	else
	{
		mode_ = Mode::SELECT;
	}
}

void BoxScene::UpdateMessage(void)
{
	if (IsDecide() || IsCancel())
	{
		mode_ = returnMode_;
	}
}

// -------------------------------------------------------------
// 操作の実行（モンスターを動かしたあとはポインタが無効になるので、名前は先に控えておく）
// -------------------------------------------------------------

void BoxScene::DoDeposit(void)
{
	const MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr)
	{
		mode_ = Mode::SELECT;
		return;
	}
	const std::string name = NameOf(*mon);

	if (!HasOtherAlive(partyCursor_))
	{
		ShowMessage({ "そのモンスターを あずけると",
			"たたかえる モンスターが いなくなる！" }, Mode::SELECT);
		return;
	}

	// 開いているボックスに空きがあればそこへ、満杯なら空きのあるボックスへ
	int destBox = boxIndex_;
	if (box_->GetCount(boxIndex_) >= MonsterBox::SLOT_COUNT)
	{
		destBox = box_->FindEmptyBox();
	}
	if (destBox < 0)
	{
		ShowMessage({ "ボックスが すべて いっぱいだ！" }, Mode::SELECT);
		return;
	}

	if (!box_->Deposit(*party_, partyCursor_, destBox))
	{
		ShowMessage({ "あずけることが できなかった！" }, Mode::SELECT);
		return;
	}

	ClampCursors();
	ShowMessage({ name + "を", box_->GetBoxName(destBox) + "に あずけた！" }, Mode::SELECT);
}

void BoxScene::DoWithdraw(void)
{
	const MonsterInstance* mon = box_->Get(boxIndex_, boxCursor_);
	if (mon == nullptr)
	{
		mode_ = Mode::SELECT;
		return;
	}
	const std::string name = NameOf(*mon);

	if (party_->IsFull())
	{
		ShowMessage({ "てもちが いっぱいだ！" }, Mode::SELECT);
		return;
	}

	if (!box_->Withdraw(*party_, boxIndex_, boxCursor_))
	{
		ShowMessage({ "てもちに くわえられなかった！" }, Mode::SELECT);
		return;
	}

	ShowMessage({ name + "を てもちに くわえた！" }, Mode::SELECT);
}

void BoxScene::DoSwap(int partyIndex)
{
	const MonsterInstance* partyMon = party_->Get(partyIndex);
	const MonsterInstance* boxMon = box_->Get(boxIndex_, boxCursor_);
	if (partyMon == nullptr || boxMon == nullptr)
	{
		mode_ = Mode::SELECT;
		return;
	}
	const std::string partyName = NameOf(*partyMon);
	const std::string boxName = NameOf(*boxMon);

	if (!box_->SwapWithParty(*party_, partyIndex, boxIndex_, boxCursor_))
	{
		ShowMessage({ "いれかえると たたかえる モンスターが",
			"いなくなってしまう！" }, Mode::SELECT);
		return;
	}

	ShowMessage({ partyName + "と " + boxName + "を",
		"いれかえた！" }, Mode::SELECT);
}

void BoxScene::DoRelease(void)
{
	const MonsterInstance* mon = box_->Get(boxIndex_, boxCursor_);
	if (mon == nullptr)
	{
		mode_ = Mode::SELECT;
		return;
	}
	const std::string name = NameOf(*mon);

	if (!box_->Remove(boxIndex_, boxCursor_))
	{
		ShowMessage({ "にがすことが できなかった！" }, Mode::SELECT);
		return;
	}

	ShowMessage({ name + "を にがした。", "さようなら、" + name + "！" }, Mode::SELECT);
}

void BoxScene::ShowMessage(const std::vector<std::string>& lines, Mode returnMode)
{
	msg_ = lines;
	returnMode_ = returnMode;
	mode_ = Mode::MESSAGE;
}

void BoxScene::ClampCursors(void)
{
	const int last = std::max(0, party_->GetCount() - 1);
	partyCursor_ = std::max(0, std::min(partyCursor_, last));
	swapCursor_ = std::max(0, std::min(swapCursor_, last));
}

bool BoxScene::HasOtherAlive(int exceptPartyIndex) const
{
	for (int i = 0; i < party_->GetCount(); i++)
	{
		const MonsterInstance* mon = party_->Get(i);
		if (i != exceptPartyIndex && mon != nullptr && mon->currentHp > 0)
		{
			return true;
		}
	}
	return false;
}

void BoxScene::Close(void)
{
	// PopScene では Release が呼ばれないので、ここで先に解放しておく
	// （PopScene のあとは、この画面が消えている可能性があるので何も触らない）
	Release();
	SceneManager::GetInstance()->PopScene();
}

const MonsterInstance* BoxScene::GetCursorMonster(void) const
{
	if (mode_ == Mode::SWAP_SELECT)
	{
		return party_->Get(swapCursor_);
	}
	if (panel_ == Panel::PARTY)
	{
		return party_->Get(partyCursor_);
	}
	return box_->Get(boxIndex_, boxCursor_);
}

// =============================================================
// 描画
// =============================================================

void BoxScene::DrawWindow(int x1, int y1, int x2, int y2)
{
	UiSkin::DrawWindow(x1, y1, x2, y2);
}

void BoxScene::DrawHpBar(int x, int y, int w, int h, float ratio)
{
	// 宝石いろの ゲージ（緑→黄→赤）
	UiSkin::DrawHpBar(x, y, w, h, ratio);
}

void BoxScene::DrawPartyPanel(void)
{
	const int x1 = SX(32);
	const int y1 = SY(52);
	UiSkin::DrawSubWindow(x1, y1, SX(262), SY(350));
	DrawFormatString(x1 + SX(10), y1 + SY(7), UiSkin::TEXT, "てもち  %d / %d", party_->GetCount(), MonsterParty::PARTY_MAX);

	const bool cursorVisible = (panel_ == Panel::PARTY) || (mode_ == Mode::SWAP_SELECT);
	const int cursor = (mode_ == Mode::SWAP_SELECT) ? swapCursor_ : partyCursor_;

	for (int i = 0; i < MonsterParty::PARTY_MAX; i++)
	{
		const int y = y1 + SY(28 + i * PARTY_ROW_H);
		const MonsterInstance* mon = party_->Get(i);
		if (mon == nullptr)
		{
			DrawFormatString(x1 + SX(40), y + SY(8), UiSkin::TEXT_SUB, "---");
			continue;
		}

		if (cursorVisible && i == cursor)
		{
			UiSkin::DrawSelect(x1 + SX(4), y, SX(258), y + SY(PARTY_ROW_H - 4));
			UiSkin::DrawCursor(x1 + SX(6), y + SY(8));
		}

		const MonsterMasterData* master = data_->GetMonster(mon->monsterId);
		if (master != nullptr)
		{
			DrawImageFit(GetImage(MonsterData::PictureOf(master->iconPath, *mon)), x1 + SX(22), y, SY(40));
		}

		const int maxHp = std::max(1, MonsterParty::GetMaxHp(*data_, *mon));
		const int hp = std::max(0, mon->currentHp);

		if (mon->IsEgg())
		{
			DrawFormatString(x1 + SX(72), y + SY(8), UiSkin::TEXT, "タマゴ");
			continue;
		}
		DrawFormatString(x1 + SX(72), y + SY(2), UiSkin::TEXT, "%s  Lv%d", MonsterParty::Label(*mon).c_str(), mon->level);
		DrawHpBar(x1 + SX(72), y + SY(24), SX(130), SY(8), static_cast<float>(hp) / static_cast<float>(maxHp));
		if (hp <= 0)
		{
			DrawFormatString(x1 + SX(150), y + SY(2), UiSkin::ALERT, "ひんし");
		}
	}
}

void BoxScene::DrawBoxPanel(void)
{
	const int x1 = SX(274);
	const int y1 = SY(52);
	UiSkin::DrawSubWindow(x1, y1, SX(608), SY(350));

	DrawFormatString(x1 + SX(10), y1 + SY(7), (mode_ == Mode::MOVE) ? UiSkin::GOLD : UiSkin::TEXT, "< %s >  %d / %d",
		box_->GetBoxName(boxIndex_).c_str(), box_->GetCount(boxIndex_), MonsterBox::SLOT_COUNT);
	DrawFormatString(x1 + SX(250), y1 + SY(7), UiSkin::TEXT_SUB, "Q / E");

	const int gridX = x1 + SX(8);
	const int gridY = y1 + SY(30);
	const bool cursorVisible = (panel_ == Panel::BOX) || (mode_ == Mode::SWAP_SELECT);

	for (int i = 0; i < MonsterBox::SLOT_COUNT; i++)
	{
		const int cx = gridX + SX((i % GRID_COLS) * CELL_SIZE);
		const int cy = gridY + SY((i / GRID_COLS) * CELL_SIZE);
		const int cw = SX(CELL_SIZE);
		const int ch = SY(CELL_SIZE);

		const bool selected = cursorVisible && i == boxCursor_;
		UiSkin::DrawFrame(selected ? UiSkin::Frame::CELL_SEL : UiSkin::Frame::CELL, cx + 1, cy + 1, cx + cw - 1, cy + ch - 1);
		if (mode_ == Mode::MOVE && boxIndex_ == moveBox_ && i == moveSlot_)
		{
			UiSkin::DrawFrame(UiSkin::Frame::MARK, cx + 1, cy + 1, cx + cw - 1, cy + ch - 1);	// うごかす もとの マス
		}

		const MonsterInstance* mon = box_->Get(boxIndex_, i);
		if (mon != nullptr)
		{
			const MonsterMasterData* master = data_->GetMonster(mon->monsterId);
			if (master != nullptr)
			{
				DrawImageFit(GetImage(MonsterData::PictureOf(master->iconPath, *mon)), cx + SX(4), cy + SY(2), SY(44));
			}

			// ひんしのモンスターは暗くする
			if (mon->currentHp <= 0 && !mon->IsEgg())
			{
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, 110);
				DrawBox(cx + 3, cy + 3, cx + cw - 3, cy + ch - 3, BLACK, true);
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			}
		}
	}
}

void BoxScene::DrawInfoPanel(void)
{
	const int x1 = SX(32);
	const int y1 = SY(358);
	UiSkin::DrawSubWindow(x1, y1, SX(608), SY(448));

	const MonsterInstance* mon = (mode_ == Mode::MOVE) ? box_->Get(moveBox_, moveSlot_) : GetCursorMonster();
	if (mon == nullptr)
	{
		DrawFormatString(x1 + SX(12), y1 + SY(10), UiSkin::TEXT_SUB, "モンスターを えらんでください");
	}
	else if (mon->IsEgg())
	{
		DrawImageFit(GetImage(MonsterData::EGG_IMAGE), x1 + SX(10), y1 + SY(8), SY(56));
		DrawFormatString(x1 + SX(80), y1 + SY(8), UiSkin::TEXT, "タマゴ");
		DrawFormatString(x1 + SX(80), y1 + SY(36), UiSkin::TEXT_SUB, "てもちに いれて あるくと かえる");
	}
	else
	{
		const MonsterMasterData* master = data_->GetMonster(mon->monsterId);
		if (master != nullptr)
		{
			DrawImageFit(GetImage(MonsterData::PictureOf(master->iconPath, *mon)), x1 + SX(10), y1 + SY(8), SY(56));
		}

		const int maxHp = std::max(1, MonsterParty::GetMaxHp(*data_, *mon));
		const int hp = std::max(0, mon->currentHp);

		DrawFormatString(x1 + SX(80), y1 + SY(8), UiSkin::TEXT, "%s   Lv%d", MonsterParty::Label(*mon).c_str(), mon->level);

		if (master != nullptr)
		{
			if (master->type2 != ElementType::NONE)
			{
				DrawFormatString(x1 + SX(80), y1 + SY(36), UiSkin::TEXT, "タイプ %s / %s", TypeName(master->type1), TypeName(master->type2));
			}
			else
			{
				DrawFormatString(x1 + SX(80), y1 + SY(36), UiSkin::TEXT, "タイプ %s", TypeName(master->type1));
			}
		}

		if (hp <= 0)
		{
			DrawFormatString(x1 + SX(330), y1 + SY(8), UiSkin::ALERT, "ひんし");
		}
		else
		{
			DrawFormatString(x1 + SX(330), y1 + SY(8), UiSkin::TEXT, "HP %d / %d", hp, maxHp);
		}

		const char* ailment = AilmentName(mon->ailment);
		if (ailment[0] != '\0')
		{
			DrawFormatString(x1 + SX(330), y1 + SY(36), UiSkin::ALERT, "%s", ailment);
		}

		// 個体値（0〜31）の 6角形グラフ。31（さいこう）の 能力は ラベルの 色が かわる
		DrawFormatString(x1 + SX(410), y1 + SY(34), UiSkin::TEXT_SUB, "こたいち");
		StatRadar::Draw(x1 + SX(503), y1 + SY(45), SY(24), mon->iv, MonsterParty::IV_MAX, 0xE8B84A, StatRadar::Labels::SHORT);
	}

	DrawFormatString(x1 + SX(12), y1 + SY(68), UiSkin::TEXT_SUB, "%s", (mode_ == Mode::MOVE)
		? "どこに うつしますか？  Enter:おく  Q/E:ほかの ボックス  ESC:やめる"
		: "Enter:けってい  ESC:とじる  Q/E:ボックスきりかえ  R:ボックスの なまえ");
}

void BoxScene::DrawActionWindow(void)
{
	const int count = static_cast<int>(actions_.size());
	const int x1 = (panel_ == Panel::PARTY) ? SX(120) : SX(380);
	const int y1 = SY(120);
	DrawWindow(x1, y1, x1 + SX(190), y1 + SY(20 + count * 34));

	for (int i = 0; i < count; i++)
	{
		const int y = y1 + SY(12 + i * 34);
		if (i == actionCursor_)
		{
			UiSkin::DrawSelectRow(x1 + SX(24), y, x1 + SX(180));
			UiSkin::DrawCursor(x1 + SX(10), y);
		}
		DrawFormatString(x1 + SX(32), y, UiSkin::TEXT, "%s", ACTION_LABELS[static_cast<int>(actions_[i])]);
	}
}

void BoxScene::DrawConfirmWindow(void)
{
	const MonsterInstance* mon = box_->Get(boxIndex_, boxCursor_);
	const std::string name = (mon != nullptr) ? NameOf(*mon) : std::string();

	DrawWindow(SX(150), SY(170), SX(490), SY(290));
	DrawFormatString(SX(170), SY(184), UiSkin::TEXT, "%s を にがしますか？", name.c_str());
	DrawFormatString(SX(170), SY(212), UiSkin::ALERT, "にがすと もとには もどりません。");

	const char* labels[2] = { "はい", "いいえ" };
	for (int i = 0; i < 2; i++)
	{
		const int x = SX(210 + i * 140);
		if (i == confirmCursor_)
		{
			UiSkin::DrawCursor(x - SX(22), SY(252));
		}
		DrawFormatString(x, SY(252), UiSkin::TEXT, "%s", labels[i]);
	}
}

void BoxScene::DrawMessage(void)
{
	DrawWindow(SX(20), SY(360), SX(620), SY(450));

	for (size_t i = 0; i < msg_.size(); i++)
	{
		DrawFormatString(SX(40), SY(376) + static_cast<int>(i) * SY(28), UiSkin::TEXT, "%s", msg_[i].c_str());
	}
}

// =============================================================
// 補助
// =============================================================

int BoxScene::GetImage(const std::string& path)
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

void BoxScene::DrawImageFit(int img, int x, int y, int size)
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

std::string BoxScene::NameOf(const MonsterInstance& mon) const
{
	if (!mon.nickname.empty())
	{
		return mon.nickname;
	}
	const MonsterMasterData* master = data_->GetMonster(mon.monsterId);
	return (master != nullptr) ? master->name : std::string("???");
}

int BoxScene::SX(int x) const
{
	return x * Application::SCREEN_SIZE_X / BASE_W;
}

int BoxScene::SY(int y) const
{
	return y * Application::SCREEN_SIZE_Y / BASE_H;
}