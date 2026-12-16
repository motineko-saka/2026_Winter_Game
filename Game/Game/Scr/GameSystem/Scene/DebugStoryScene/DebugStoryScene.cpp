#include "DebugStoryScene.h"
#include <algorithm>
#include <DxLib.h>
#include "../SceneManager.h"
#include "../../UI/UiSkin.h"
#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../../AppSystem/Audio/AudioManager.h"

namespace
{
	const int REPEAT_WAIT = 20;		// おしっぱなしで くりかえしが 始まるまで
	const int REPEAT_STEP = 3;
	const int ROWS = 14;
	const int ROW_H = 32;
	const int LIST_Y = 120;
	const char* const PAGE_NAMES[] = { "場面", "こべつ" };
	const int PAGE_COUNT = 2;

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
	}

	void Se(SoundID id)
	{
		AudioManager::GetInstance()->PlaySE(id);
	}

	// はばに 入るように 折り返して 書く（1文字の とちゅうでは きらない）
	void DrawWrapped(int x, int y, int width, int maxLines, const std::string& text, unsigned int color)
	{
		std::string line;
		int row = 0;
		for (size_t i = 0; i < text.size() && row < maxLines;)
		{
			const unsigned char c = static_cast<unsigned char>(text[i]);
			const size_t len = (((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC)) && i + 1 < text.size()) ? 2 : 1;
			const std::string next = line + text.substr(i, len);
			if (!line.empty() && GetDrawStringWidth(next.c_str(), static_cast<int>(next.size())) > width)
			{
				DrawString(x, y + row * 28, line.c_str(), color);
				row++;
				line = text.substr(i, len);
			}
			else
			{
				line = next;
			}
			i += len;
		}
		if (!line.empty() && row < maxLines)
		{
			DrawString(x, y + row * 28, line.c_str(), color);
		}
	}
}

DebugStoryScene::DebugStoryScene(const DebugStoryData* data, Hooks hooks)
	: data_(data), hooks_(std::move(hooks))
{
}

DebugStoryScene::~DebugStoryScene(void)
{
}

void DebugStoryScene::Init(void)
{
	page_ = 0;
	holdKey_ = -1;
	messageTimer_ = 0;
	ResetCursor();
}

void DebugStoryScene::Load(void)
{
}

void DebugStoryScene::LoadEnd(void)
{
	Init();
}

void DebugStoryScene::Release(void)
{
}

const std::vector<DebugStoryData::Row>& DebugStoryScene::Rows(void) const
{
	return (page_ == 0) ? data_->Scenes() : data_->Parts();
}

void DebugStoryScene::ResetCursor(void)
{
	current_ = hooks_.getCurrent();
	top_ = 0;
	SetCursor((page_ == 0) ? current_ : 0);
}

void DebugStoryScene::SetCursor(int row)
{
	const int count = static_cast<int>(Rows().size());
	cursor_ = (std::max)(0, (std::min)(row, count - 1));
	top_ = (std::min)(top_, cursor_);
	top_ = (std::max)(top_, cursor_ - ROWS + 1);
}

void DebugStoryScene::Message(const std::string& text)
{
	message_ = text;
	messageTimer_ = 150;
}

bool DebugStoryScene::Repeat(int key)
{
	if (Trg(key))
	{
		holdKey_ = key;
		holdFrames_ = 0;
		return true;
	}
	if (holdKey_ != key)
	{
		return false;
	}
	if (!InputManager::GetInstance()->IsNew(key))
	{
		holdKey_ = -1;
		return false;
	}
	holdFrames_++;
	return holdFrames_ >= REPEAT_WAIT && (holdFrames_ - REPEAT_WAIT) % REPEAT_STEP == 0;
}

void DebugStoryScene::Update(void)
{
	if (messageTimer_ > 0)
	{
		messageTimer_--;
	}
	if (Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK) || Trg(KEY_INPUT_F7))
	{
		Se(SoundID::SE_CANCEL);
		SceneManager::GetInstance()->PopScene();	// この あと this は 消えている
		return;
	}
	if (Trg(KEY_INPUT_TAB))
	{
		page_ = (page_ + 1) % PAGE_COUNT;
		ResetCursor();
		Se(SoundID::SE_CURSOR);
		return;
	}
	if (Trg(KEY_INPUT_Q))
	{
		matchLevel_ = !matchLevel_;
		Se(SoundID::SE_DECIDE);
		return;
	}
	if (Trg(KEY_INPUT_R))
	{
		const bool ok = hooks_.undo();
		Se(ok ? SoundID::SE_DECIDE : SoundID::SE_CANCEL);
		Message(ok ? "ひとつ まえの すすみ具合に もどしました" : "もどす ものが ありません");
		current_ = hooks_.getCurrent();
		return;
	}

	const int count = static_cast<int>(Rows().size());
	if (count == 0)
	{
		return;
	}
	int next = cursor_;
	if (Repeat(KEY_INPUT_UP))			{ next = (cursor_ == 0) ? count - 1 : cursor_ - 1; }
	else if (Repeat(KEY_INPUT_DOWN))	{ next = (cursor_ == count - 1) ? 0 : cursor_ + 1; }
	else if (Repeat(KEY_INPUT_LEFT))	{ next = cursor_ - 10; }
	else if (Repeat(KEY_INPUT_RIGHT))	{ next = cursor_ + 10; }
	if (next != cursor_)
	{
		SetCursor(next);
		Se(SoundID::SE_CURSOR);
		return;
	}

	const bool enter = Trg(KEY_INPUT_RETURN);	// スペースも おなじ キーとして あつかわれる
	if (page_ == 1)
	{
		if (enter)
		{
			hooks_.setPart(cursor_, !hooks_.isPartOn(cursor_));
			current_ = hooks_.getCurrent();
			Se(SoundID::SE_DECIDE);
		}
		return;
	}
	if (enter)
	{
		Se(SoundID::SE_DECIDE);
		hooks_.apply(cursor_, true, matchLevel_);
		SceneManager::GetInstance()->PopScene();	// この あと this は 消えている
		return;
	}
	if (Trg(KEY_INPUT_F))
	{
		Se(SoundID::SE_DECIDE);
		hooks_.apply(cursor_, false, matchLevel_);
		current_ = hooks_.getCurrent();
		Message("すすみ具合だけ かえました");
	}
}

void DebugStoryScene::Draw(void)
{
	const int SW = Application::SCREEN_SIZE_X;
	const int SH = Application::SCREEN_SIZE_Y;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
	DrawBox(0, 0, SW, SH, 0x000000, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	UiSkin::DrawWindow(20, 12, SW - 20, SH - 12);
	UiSkin::DrawTitle(56, 34, "[DEBUG] ものがたり");

	for (int i = 0; i < PAGE_COUNT; i++)
	{
		const int x = 56 + i * 146;
		UiSkin::DrawFrame((i == page_) ? UiSkin::Frame::CARD_SEL : UiSkin::Frame::CARD, x, 70, x + 138, 104);
		DrawString(x + 14, 74, PAGE_NAMES[i], (i == page_) ? UiSkin::GOLD : UiSkin::TEXT_SUB);
	}
	if (page_ == 0)
	{
		DrawString(400, 74, matchLevel_ ? "Q：手持ちの レベルも あわせる　オン" : "Q：手持ちの レベルも あわせる　オフ",
			matchLevel_ ? UiSkin::GOLD : UiSkin::TEXT_SUB);
	}

	const std::vector<DebugStoryData::Row>& rows = Rows();
	const int count = static_cast<int>(rows.size());
	for (int i = 0; i < ROWS && top_ + i < count; i++)
	{
		const int r = top_ + i;
		const int y = LIST_Y + i * ROW_H;
		const bool selected = (r == cursor_);
		const unsigned int color = selected ? UiSkin::GOLD : UiSkin::TEXT;
		if (selected)
		{
			UiSkin::DrawSelectRow(80, y, 800);
			UiSkin::DrawCursor(60, y);
		}
		if (page_ == 0)
		{
			DrawFormatString(90, y, UiSkin::TEXT_SUB, "%2d", r + 1);
			DrawString(130, y, rows[r].name.c_str(), color);
			if (r == current_)
			{
				DrawString(710, y, "いま", UiSkin::ALERT);
			}
		}
		else
		{
			const bool on = hooks_.isPartOn(r);
			DrawString(90, y, rows[r].name.c_str(), color);
			DrawString(710, y, on ? "オン" : "オフ", on ? UiSkin::ALERT : UiSkin::TEXT_OFF);
		}
	}
	if (top_ > 0)				{ UiSkin::DrawScrollArrow(820, LIST_Y, true); }
	if (top_ + ROWS < count)	{ UiSkin::DrawScrollArrow(820, LIST_Y + (ROWS - 1) * ROW_H, false); }

	// 右：せつめい
	UiSkin::DrawDividerV(860, 114, SH - 110);
	if (cursor_ < count)
	{
		const DebugStoryData::Row& row = rows[cursor_];
		int y = LIST_Y;
		if (page_ == 0)
		{
			DrawWrapped(880, y, SW - 60 - 880, 2, hooks_.getPlaceName(row.stageId), UiSkin::GOLD);
			DrawFormatString(880, y + 60, UiSkin::TEXT, "めやす　Lv%d", row.level);
			y += 104;
		}
		DrawWrapped(880, y, SW - 60 - 880, 9, row.note, UiSkin::TEXT);
	}

	if (messageTimer_ > 0)
	{
		DrawString(56, SH - 98, message_.c_str(), UiSkin::ALERT);
	}
	DrawString(56, SH - 66, (page_ == 0)
		? "TAB：ページ　Enter：そこへ とぶ　F：すすみ具合だけ　R：もとに もどす　ESC：とじる"
		: "TAB：ページ　Enter：オン・オフ　R：もとに もどす　ESC：とじる", UiSkin::TEXT_SUB);
}
