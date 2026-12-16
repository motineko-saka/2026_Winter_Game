#include "DebugItemScene.h"
#include <algorithm>
#include <DxLib.h>
#include "../SceneManager.h"
#include "../../UI/UiSkin.h"
#include "../../../Common/DebugItem.h"
#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../../AppSystem/Audio/AudioManager.h"

namespace
{
	const int REPEAT_WAIT = 20;			// おしっぱなしで くりかえしが 始まるまで
	const int REPEAT_STEP = 3;
	const int ROWS = 14;
	const int ROW_H = 32;
	const int LIST_Y = 120;
	const int MONEY_STEP = 1000;
	const int MONEY_MAX = 999999;		// ShopScene と おなじ

	struct Filter
	{
		const char* name;
		ItemCategory category;
	};
	const Filter FILTERS[] =		// 0番は「ぜんぶ」（分類は 見ない）
	{
		{ "ぜんぶ", ItemCategory::MEDICINE },
		{ "くすり", ItemCategory::MEDICINE },
		{ "宝珠", ItemCategory::BALL },
		{ "バトル", ItemCategory::BATTLE },
		{ "しんか", ItemCategory::EVOLUTION },
		{ "もちもの", ItemCategory::HOLD },
		{ "まきもの", ItemCategory::SCROLL },
		{ "だいじ", ItemCategory::KEY },
	};
	const int FILTER_COUNT = static_cast<int>(sizeof(FILTERS) / sizeof(FILTERS[0]));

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

DebugItemScene::DebugItemScene(const ItemData* items, Inventory* inventory, int* money)
	: items_(items), inventory_(inventory), money_(money)
{
}

DebugItemScene::~DebugItemScene(void)
{
}

void DebugItemScene::Init(void)
{
	filter_ = 0;
	holdKey_ = -1;
	BuildList();
}

void DebugItemScene::Load(void)
{
}

void DebugItemScene::LoadEnd(void)
{
	Init();
}

void DebugItemScene::Release(void)
{
}

void DebugItemScene::BuildList(void)
{
	ids_.clear();
	for (int id : items_->GetItemIds())
	{
		const ItemMasterData* item = items_->GetItem(id);
		if (item != nullptr && (filter_ == 0 || item->category == FILTERS[filter_].category))
		{
			ids_.push_back(id);
		}
	}
	cursor_ = 0;
	top_ = 0;
}

int DebugItemScene::ItemIdAt(int row) const
{
	const int i = row - CMD_COUNT;
	return (i >= 0 && i < static_cast<int>(ids_.size())) ? ids_[i] : 0;
}

bool DebugItemScene::Repeat(int key)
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

void DebugItemScene::MoveCursor(int add)
{
	const int count = CMD_COUNT + static_cast<int>(ids_.size());
	cursor_ = (cursor_ + add + count) % count;
	top_ = (std::min)(top_, cursor_);
	top_ = (std::max)(top_, cursor_ - ROWS + 1);
	Se(SoundID::SE_CURSOR);
}

void DebugItemScene::Change(int add)
{
	if (cursor_ == CMD_INFINITE)
	{
		DebugItem::Toggle();
		return;
	}
	if (cursor_ == CMD_MONEY)
	{
		*money_ = (std::max)(0, (std::min)(*money_ + add * MONEY_STEP, MONEY_MAX));
		return;
	}
	const int id = ItemIdAt(cursor_);
	if (id > 0)
	{
		inventory_->SetCount(id, inventory_->GetCount(id) + add);
	}
}

void DebugItemScene::Decide(void)
{
	const int full = Inventory::COUNT_MAX;
	switch (cursor_)
	{
	case CMD_INFINITE:
		DebugItem::Toggle();
		break;
	case CMD_ALL_MAX:
	case CMD_ALL_ZERO:
		for (int id : ids_)
		{
			inventory_->SetCount(id, (cursor_ == CMD_ALL_MAX) ? full : 0);
		}
		break;
	case CMD_MONEY:
		*money_ = (*money_ >= MONEY_MAX) ? 0 : MONEY_MAX;
		break;
	default:
	{
		const int id = ItemIdAt(cursor_);
		inventory_->SetCount(id, (inventory_->GetCount(id) >= full) ? 0 : full);
		break;
	}
	}
	Se(SoundID::SE_DECIDE);
}

void DebugItemScene::Update(void)
{
	if (Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK) || Trg(KEY_INPUT_F6))
	{
		Se(SoundID::SE_CANCEL);
		SceneManager::GetInstance()->PopScene();	// この あと this は 消えている
		return;
	}
	if (Trg(KEY_INPUT_TAB) || Trg(KEY_INPUT_E) || Trg(KEY_INPUT_Q))
	{
		filter_ = (filter_ + (Trg(KEY_INPUT_Q) ? FILTER_COUNT - 1 : 1)) % FILTER_COUNT;
		BuildList();
		Se(SoundID::SE_CURSOR);
		return;
	}

	const int step = InputManager::GetInstance()->IsNew(KEY_INPUT_LSHIFT) ? 10 : 1;
	if (Repeat(KEY_INPUT_UP))			{ MoveCursor(-1); }
	else if (Repeat(KEY_INPUT_DOWN))	{ MoveCursor(1); }
	else if (cursor_ == CMD_INFINITE && (Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_RIGHT)))	{ Change(1); }
	else if (cursor_ != CMD_INFINITE && Repeat(KEY_INPUT_LEFT))		{ Change(-step); }
	else if (cursor_ != CMD_INFINITE && Repeat(KEY_INPUT_RIGHT))	{ Change(step); }
	else if (Trg(KEY_INPUT_RETURN))		{ Decide(); }	// スペースも おなじ キーとして あつかわれる
}

void DebugItemScene::Draw(void)
{
	const int SW = Application::SCREEN_SIZE_X;
	const int SH = Application::SCREEN_SIZE_Y;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
	DrawBox(0, 0, SW, SH, 0x000000, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	UiSkin::DrawWindow(20, 12, SW - 20, SH - 12);
	UiSkin::DrawTitle(56, 34, "[DEBUG] どうぐ へんしゅう");

	// しゅるい
	for (int i = 0; i < FILTER_COUNT; i++)
	{
		const int x = 56 + i * 146;
		UiSkin::DrawFrame((i == filter_) ? UiSkin::Frame::CARD_SEL : UiSkin::Frame::CARD, x, 70, x + 138, 104);
		DrawString(x + 14, 74, FILTERS[i].name, (i == filter_) ? UiSkin::GOLD : UiSkin::TEXT_SUB);
	}

	const int count = CMD_COUNT + static_cast<int>(ids_.size());
	for (int i = 0; i < ROWS && top_ + i < count; i++)
	{
		const int row = top_ + i;
		const int y = LIST_Y + i * ROW_H;
		const bool selected = (row == cursor_);
		const unsigned int color = selected ? UiSkin::GOLD : UiSkin::TEXT;
		if (selected)
		{
			UiSkin::DrawSelectRow(80, y, 800);
			UiSkin::DrawCursor(60, y);
		}
		switch (row)
		{
		case CMD_INFINITE:
			DrawString(90, y, "つかっても へらない", color);
			DrawString(640, y, DebugItem::IsInfinite() ? "オン" : "オフ", DebugItem::IsInfinite() ? UiSkin::ALERT : color);
			break;
		case CMD_ALL_MAX:
			DrawFormatString(90, y, color, "「%s」を みんな 99こに する", FILTERS[filter_].name);
			break;
		case CMD_ALL_ZERO:
			DrawFormatString(90, y, color, "「%s」を みんな 0こに する", FILTERS[filter_].name);
			break;
		case CMD_MONEY:
			DrawString(90, y, "おかね", color);
			DrawFormatString(640, y, color, "%d円", *money_);
			break;
		default:
		{
			const int id = ItemIdAt(row);
			const int have = inventory_->GetCount(id);
			const ItemMasterData* item = items_->GetItem(id);
			DrawFormatString(90, y, UiSkin::TEXT_SUB, "%3d", id);
			DrawString(150, y, (item != nullptr) ? item->name.c_str() : "", color);
			DrawFormatString(640, y, (have > 0 || selected) ? color : UiSkin::TEXT_OFF, "%2dこ", have);
			break;
		}
		}
	}
	if (top_ > 0)				{ UiSkin::DrawScrollArrow(820, LIST_Y, true); }
	if (top_ + ROWS < count)	{ UiSkin::DrawScrollArrow(820, LIST_Y + (ROWS - 1) * ROW_H, false); }

	// 右：せつめい
	UiSkin::DrawDividerV(860, 114, SH - 110);
	const ItemMasterData* item = items_->GetItem(ItemIdAt(cursor_));
	std::string note;
	if (item != nullptr)
	{
		DrawString(880, LIST_Y, item->name.c_str(), UiSkin::GOLD);
		note = item->description;
	}
	else if (cursor_ == CMD_INFINITE)
	{
		note = "オンの あいだは、つかっても 売っても もたせても バッグの 数が へらない。もっていない 道具は つかえないので、先に 入れておく";
	}
	DrawWrapped(880, LIST_Y + 40, SW - 60 - 880, 12, note, UiSkin::TEXT);

	DrawString(56, SH - 66, "TAB：しゅるい　↑↓：えらぶ　←→：数（左Shiftで10ずつ）　Enter：99こ　ESC：もどる", UiSkin::TEXT_SUB);
}
