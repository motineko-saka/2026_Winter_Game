#include "SaveSlotScene.h"

#include <algorithm>
#include <DxLib.h>
#include "../SceneManager.h"
#include "../../UI/UiSkin.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../../AppSystem/Audio/AudioManager.h"

namespace
{
	const int ROW_HEIGHT = 72;
	const int ROW_TOP = 70;
	const int MARGIN_X = 40;

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
	}

	// 押しっぱなしで くりかえす（リストの カーソル移動用）
	bool Rep(int key)
	{
		return InputManager::GetInstance()->IsTrgRepeat(key);
	}

	bool IsDecideTrg(void)
	{
		return Trg(KEY_INPUT_RETURN) || Trg(KEY_INPUT_Z);
	}

	void Se(SoundID id)
	{
		AudioManager::GetInstance()->PlaySE(id);
	}
}

SaveSlotScene::SaveSlotScene(void)
{
}

SaveSlotScene::~SaveSlotScene(void)
{
}

void SaveSlotScene::Setup(Mode mode, DecideFunc onDecide, int currentSlot)
{
	mode_ = mode;
	onDecide_ = std::move(onDecide);
	startSlot_ = currentSlot;

	// Init より先に Draw/Update が呼ばれても落ちないよう、ここでも情報を読んでおく
	Refresh();
	cursor_ = SaveSystem::IsValidSlot(startSlot_) ? startSlot_ : 0;
	top_ = (cursor_ / VISIBLE_ROWS) * VISIBLE_ROWS;
}

void SaveSlotScene::Init(void)
{
	Refresh();

	state_ = State::SELECT;
	messageTimer_ = 0;
	cursor_ = SaveSystem::IsValidSlot(startSlot_) ? startSlot_ : 0;
	top_ = (cursor_ / VISIBLE_ROWS) * VISIBLE_ROWS;
}

void SaveSlotScene::Load(void)
{
}

void SaveSlotScene::LoadEnd(void)
{
}

void SaveSlotScene::Release(void)
{
}

void SaveSlotScene::Refresh(void)
{
	infos_.assign(SaveSystem::SLOT_COUNT, SaveSystem::SlotInfo());
	for (int i = 0; i < SaveSystem::SLOT_COUNT; i++)
	{
		SaveSystem::ReadInfo(i, infos_[i]);
	}
}

void SaveSlotScene::MoveCursor(int delta)
{
	const int n = SaveSystem::SLOT_COUNT;
	cursor_ = ((cursor_ + delta) % n + n) % n;

	// カーソルが画面の外に出たら、見えるところまでずらす
	if (cursor_ < top_)
	{
		top_ = cursor_;
	}
	else if (cursor_ >= top_ + VISIBLE_ROWS)
	{
		top_ = cursor_ - VISIBLE_ROWS + 1;
	}
	top_ = std::max(0, std::min(top_, n - VISIBLE_ROWS));
}

void SaveSlotScene::Decide(int slot)
{
	// PopScene すると this が消えるかもしれないので、先にコピーしておく
	const DecideFunc func = onDecide_;
	SceneManager::GetInstance()->PopScene();
	if (func)
	{
		func(slot);
	}
}

void SaveSlotScene::Update(void)
{
	if (infos_.empty())
	{
		return;
	}

	if (messageTimer_ > 0)
	{
		messageTimer_--;
	}

	if (state_ == State::SELECT)
	{
		UpdateSelect();
	}
	else
	{
		UpdateConfirm();
	}
}

void SaveSlotScene::UpdateSelect(void)
{
	if (Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK))	// BackSpace（パッドの B）でも もどる
	{
		Se(SoundID::SE_CANCEL);
		SceneManager::GetInstance()->PopScene();
		return;
	}

	if (Rep(KEY_INPUT_UP)) { MoveCursor(-1); }
	if (Rep(KEY_INPUT_DOWN)) { MoveCursor(1); }
	if (Rep(KEY_INPUT_LEFT)) { MoveCursor(-VISIBLE_ROWS); }		// 前のページ
	if (Rep(KEY_INPUT_RIGHT)) { MoveCursor(VISIBLE_ROWS); }		// 次のページ

	if (Rep(KEY_INPUT_UP) || Rep(KEY_INPUT_DOWN) || Rep(KEY_INPUT_LEFT) || Rep(KEY_INPUT_RIGHT))
	{
		Se(SoundID::SE_CURSOR);
	}

	const SaveSystem::SlotInfo& info = infos_[cursor_];

	if (Trg(KEY_INPUT_DELETE) && info.exists)
	{
		Se(SoundID::SE_DECIDE);
		state_ = State::CONFIRM_DELETE;
		confirmYes_ = false;		// 誤操作を防ぐため、最初は「いいえ」
		return;
	}

	if (IsDecideTrg())
	{
		if (mode_ == Mode::LOAD)
		{
			if (!info.exists)
			{
				Se(SoundID::SE_CANCEL);
				message_ = "このスロットには セーブデータがありません";
				messageTimer_ = 90;
				return;
			}
			Se(SoundID::SE_DECIDE);
			Decide(cursor_);
			return;
		}

		// SAVE
		Se(SoundID::SE_DECIDE);
		if (info.exists)
		{
			state_ = State::CONFIRM_OVERWRITE;
			confirmYes_ = false;
			return;
		}
		Decide(cursor_);
	}
}

void SaveSlotScene::UpdateConfirm(void)
{
	if (Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_DOWN))
	{
		confirmYes_ = !confirmYes_;
		Se(SoundID::SE_CURSOR);
	}

	if (Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK))
	{
		Se(SoundID::SE_CANCEL);
		state_ = State::SELECT;
		return;
	}

	if (!IsDecideTrg())
	{
		return;
	}

	Se(confirmYes_ ? SoundID::SE_DECIDE : SoundID::SE_CANCEL);

	if (!confirmYes_)
	{
		state_ = State::SELECT;
		return;
	}

	if (state_ == State::CONFIRM_OVERWRITE)
	{
		Decide(cursor_);
		return;
	}

	// 削除
	if (SaveSystem::Delete(cursor_))
	{
		message_ = "削除しました";
	}
	else
	{
		message_ = "削除できませんでした";
	}
	messageTimer_ = 90;
	infos_[cursor_] = SaveSystem::SlotInfo();
	state_ = State::SELECT;
}

void SaveSlotScene::Draw(void)
{
	if (infos_.empty())
	{
		return;
	}

	int sw = 0;
	int sh = 0;
	GetDrawScreenSize(&sw, &sh);

	const unsigned int white = UiSkin::TEXT;
	const unsigned int gray = UiSkin::TEXT_SUB;
	const unsigned int yellow = UiSkin::GOLD;

	// 背景（黒と深紅の ダマスク）
	UiSkin::DrawMenuBackground();

	// タイトル
	const char* title = (mode_ == Mode::LOAD) ? "つづきから　（セーブデータを えらぶ）" : "セーブ　（ほぞんさきを えらぶ）";
	UiSkin::DrawTitle(MARGIN_X, 26, title);

	const int pageCount = (SaveSystem::SLOT_COUNT + VISIBLE_ROWS - 1) / VISIBLE_ROWS;
	const int page = top_ / VISIBLE_ROWS + 1;
	DrawFormatString(sw - MARGIN_X - 140, 26, gray, "%d / %d ページ", page, pageCount);

	// スロット一覧
	for (int row = 0; row < VISIBLE_ROWS; row++)
	{
		const int slot = top_ + row;
		if (slot >= SaveSystem::SLOT_COUNT)
		{
			break;
		}

		const SaveSystem::SlotInfo& info = infos_[slot];
		const int y1 = ROW_TOP + row * ROW_HEIGHT;
		const int y2 = y1 + ROW_HEIGHT - 8;
		const bool selected = (slot == cursor_);

		UiSkin::DrawFrame(selected ? UiSkin::Frame::CARD_SEL : UiSkin::Frame::CARD, MARGIN_X, y1, sw - MARGIN_X, y2);

		DrawFormatString(MARGIN_X + 16, y1 + 10, selected ? yellow : white, "スロット %03d", slot + 1);

		if (!info.exists)
		{
			DrawFormatString(MARGIN_X + 16, y1 + 36, gray, "― あき ―");
			continue;
		}

		const int h = info.playSeconds / 3600;
		const int m = (info.playSeconds / 60) % 60;
		const int s = info.playSeconds % 60;
		DrawFormatString(MARGIN_X + 180, y1 + 10, white, "%s", info.savedAt.c_str());
		DrawFormatString(MARGIN_X + 16, y1 + 36, white,
			"プレイ %d:%02d:%02d　　ステージ %d　　てもち %d匹　　おかね %d",
			h, m, s, info.stageId, info.partyCount, info.money);
	}

	// 操作説明・メッセージ
	DrawFormatString(MARGIN_X, sh - 74, gray, "↑↓:えらぶ　←→:ページ　Enter/Z:けってい　Delete:さくじょ　Esc:もどる");
	if (messageTimer_ > 0)
	{
		DrawFormatString(MARGIN_X, sh - 48, yellow, "%s", message_);
	}

	// 確認ダイアログ
	if (state_ != State::SELECT)
	{
		const int bx1 = sw / 2 - 200;
		const int bx2 = sw / 2 + 200;
		const int by1 = sh / 2 - 70;
		const int by2 = sh / 2 + 70;
		UiSkin::DrawWindow(bx1, by1, bx2, by2);

		const char* text = (state_ == State::CONFIRM_OVERWRITE)
			? "このスロットに うわがきしますか？"
			: "このセーブデータを さくじょしますか？";
		DrawFormatString(bx1 + 24, by1 + 28, white, "%s", text);
		const int yesX = bx1 + 110;
		const int noX = bx1 + 250;
		UiSkin::DrawSelectRow((confirmYes_ ? yesX : noX) - 8, by1 + 90, (confirmYes_ ? yesX : noX) + 90);
		UiSkin::DrawCursor((confirmYes_ ? yesX : noX) - 24, by1 + 90);
		DrawFormatString(yesX, by1 + 90, confirmYes_ ? yellow : gray, "はい");
		DrawFormatString(noX, by1 + 90, confirmYes_ ? gray : yellow, "いいえ");
	}
}