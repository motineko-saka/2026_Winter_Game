#include "NameInputScene.h"
#include <algorithm>
#include <DxLib.h>
#include "../SceneManager.h"
#include "../../UI/UiSkin.h"
#include "../../Object/NameFilter/NameFilter.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../../AppSystem/Audio/AudioManager.h"

namespace
{
	// 文字盤（ページ × 段 × 列）。空の ます は ""
	const char* const GRID[3][7][10] =
	{
		{	// ひらがな
			{ "あ", "い", "う", "え", "お", "か", "き", "く", "け", "こ" },
			{ "さ", "し", "す", "せ", "そ", "た", "ち", "つ", "て", "と" },
			{ "な", "に", "ぬ", "ね", "の", "は", "ひ", "ふ", "へ", "ほ" },
			{ "ま", "み", "む", "め", "も", "や", "ゆ", "よ", "わ", "ん" },
			{ "ら", "り", "る", "れ", "ろ", "を", "ー", "ゃ", "ゅ", "ょ" },
			{ "ぁ", "ぃ", "ぅ", "ぇ", "ぉ", "っ", "゛", "゜", "！", "？" },
			{ "、", "。", "・", "「", "」", "♪", "☆", "★", "○", "～" },
		},
		{	// カタカナ
			{ "ア", "イ", "ウ", "エ", "オ", "カ", "キ", "ク", "ケ", "コ" },
			{ "サ", "シ", "ス", "セ", "ソ", "タ", "チ", "ツ", "テ", "ト" },
			{ "ナ", "ニ", "ヌ", "ネ", "ノ", "ハ", "ヒ", "フ", "ヘ", "ホ" },
			{ "マ", "ミ", "ム", "メ", "モ", "ヤ", "ユ", "ヨ", "ワ", "ン" },
			{ "ラ", "リ", "ル", "レ", "ロ", "ヲ", "ー", "ャ", "ュ", "ョ" },
			{ "ァ", "ィ", "ゥ", "ェ", "ォ", "ッ", "゛", "゜", "！", "？" },
			{ "、", "。", "・", "「", "」", "♪", "☆", "★", "○", "～" },
		},
		{	// 英数
			{ "A", "B", "C", "D", "E", "F", "G", "H", "I", "J" },
			{ "K", "L", "M", "N", "O", "P", "Q", "R", "S", "T" },
			{ "U", "V", "W", "X", "Y", "Z", ".", "-", "_", "!" },
			{ "a", "b", "c", "d", "e", "f", "g", "h", "i", "j" },
			{ "k", "l", "m", "n", "o", "p", "q", "r", "s", "t" },
			{ "u", "v", "w", "x", "y", "z", "?", "&", "#", "*" },
			{ "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" },
		},
	};

	// ゛ を つける（もとの文字 → 濁音）
	const char* const DAKUTEN[][2] = { { "か", "が" }, { "き", "ぎ" }, { "く", "ぐ" }, { "け", "げ" }, { "こ", "ご" }, { "さ", "ざ" }, { "し", "じ" }, { "す", "ず" }, { "せ", "ぜ" }, { "そ", "ぞ" }, { "た", "だ" }, { "ち", "ぢ" }, { "つ", "づ" }, { "て", "で" }, { "と", "ど" }, { "は", "ば" }, { "ひ", "び" }, { "ふ", "ぶ" }, { "へ", "べ" }, { "ほ", "ぼ" }, { "カ", "ガ" }, { "キ", "ギ" }, { "ク", "グ" }, { "ケ", "ゲ" }, { "コ", "ゴ" }, { "サ", "ザ" }, { "シ", "ジ" }, { "ス", "ズ" }, { "セ", "ゼ" }, { "ソ", "ゾ" }, { "タ", "ダ" }, { "チ", "ヂ" }, { "ツ", "ヅ" }, { "テ", "デ" }, { "ト", "ド" }, { "ハ", "バ" }, { "ヒ", "ビ" }, { "フ", "ブ" }, { "ヘ", "ベ" }, { "ホ", "ボ" }, { "ウ", "ヴ" } };
	// ゜ を つける（もとの文字 → 半濁音）
	const char* const HANDAKUTEN[][2] = { { "は", "ぱ" }, { "ひ", "ぴ" }, { "ふ", "ぷ" }, { "へ", "ぺ" }, { "ほ", "ぽ" }, { "ハ", "パ" }, { "ヒ", "ピ" }, { "フ", "プ" }, { "ヘ", "ペ" }, { "ホ", "ポ" } };

	const char* const COMMAND_LABELS[5] = { "ひらがな", "カタカナ", "英数", "けす", "けってい" };
	enum Command { CMD_HIRAGANA, CMD_KATAKANA, CMD_ALNUM, CMD_DELETE, CMD_DECIDE };

	const int BASE_W = 640;
	const int BASE_H = 480;

	// 文字盤の 配置（640x480 基準）
	const int GRID_X = 90;
	const int GRID_Y = 150;
	const int CELL_W = 46;
	const int CELL_H = 32;

	const unsigned int BLACK = 0x000000;
	const unsigned int WHITE = 0xFFFFFF;
	const unsigned int GRAY = 0x888888;
	const unsigned int ORANGE = 0xFF8800;
	const unsigned int NG_RED = 0xFF7A6B;

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
	}

	// 押しっぱなしで くりかえす（リストの カーソル移動用）
	bool Rep(int key)
	{
		return InputManager::GetInstance()->IsTrgRepeat(key);
	}
}

NameInputScene::NameInputScene(void)
{
}

NameInputScene::~NameInputScene(void)
{
}

void NameInputScene::Setup(const std::string& title, const std::string& defaultName, DoneFunc onDone)
{
	title_ = title;
	defaultName_ = defaultName;
	onDone_ = std::move(onDone);
}

void NameInputScene::Init(void)
{
	name_.clear();
	page_ = HIRAGANA;
	cursorX_ = 0;
	cursorY_ = 0;
	blink_ = 0;
	finished_ = false;
	rejected_ = false;
}

void NameInputScene::Load(void)
{
}

void NameInputScene::LoadEnd(void)
{
}

void NameInputScene::Release(void)
{
}

std::string NameInputScene::CellText(int page, int row, int col) const
{
	return GRID[page][row][col];
}

int NameInputScene::NameBytes(void) const
{
	int bytes = 0;
	for (const std::string& ch : name_)
	{
		bytes += static_cast<int>(ch.size());
	}
	return bytes;
}

std::string NameInputScene::NameText(void) const
{
	std::string s;
	for (const std::string& ch : name_)
	{
		s += ch;
	}
	return s;
}

int NameInputScene::SX(int x) const
{
	int w = 0;
	int h = 0;
	GetDrawScreenSize(&w, &h);
	return x * w / BASE_W;
}

int NameInputScene::SY(int y) const
{
	int w = 0;
	int h = 0;
	GetDrawScreenSize(&w, &h);
	return y * h / BASE_H;
}

// =============================================================
// 更新
// =============================================================

void NameInputScene::Update(void)
{
	if (finished_)
	{
		return;
	}
	blink_++;

	AudioManager* sound = AudioManager::GetInstance();

	// カーソル（文字の段は 1ますずつ、いちばん下の段は 2ますずつ＝ボタン1こ ぶん）
	if (Rep(KEY_INPUT_UP))
	{
		cursorY_ = (cursorY_ + ROWS) % (ROWS + 1);
		sound->PlaySE(SoundID::SE_CURSOR);
	}
	else if (Rep(KEY_INPUT_DOWN))
	{
		cursorY_ = (cursorY_ + 1) % (ROWS + 1);
		sound->PlaySE(SoundID::SE_CURSOR);
	}
	else if (Rep(KEY_INPUT_LEFT))
	{
		cursorX_ = (cursorY_ == COMMAND_ROW) ? (cursorX_ / 2 * 2 + COLS - 2) % COLS : (cursorX_ + COLS - 1) % COLS;
		sound->PlaySE(SoundID::SE_CURSOR);
	}
	else if (Rep(KEY_INPUT_RIGHT))
	{
		cursorX_ = (cursorY_ == COMMAND_ROW) ? (cursorX_ / 2 * 2 + 2) % COLS : (cursorX_ + 1) % COLS;
		sound->PlaySE(SoundID::SE_CURSOR);
	}

	if (Trg(KEY_INPUT_ESCAPE))
	{
		sound->PlaySE(SoundID::SE_CANCEL);
		Finish(false);		// この あと this は 消えている
		return;
	}
	if (Trg(KEY_INPUT_BACK))
	{
		sound->PlaySE(SoundID::SE_CANCEL);
		Backspace();
		return;
	}
	if (Trg(KEY_INPUT_RETURN))	// スペースも おなじ キーとして あつかわれる
	{
		InputCell();		// けってい なら この中で 画面が 閉じる（this は 消えている）
		return;
	}
}

void NameInputScene::InputCell(void)
{
	AudioManager* sound = AudioManager::GetInstance();

	if (cursorY_ == COMMAND_ROW)
	{
		switch (cursorX_ / 2)
		{
		case CMD_HIRAGANA:	page_ = HIRAGANA;	sound->PlaySE(SoundID::SE_DECIDE);	break;
		case CMD_KATAKANA:	page_ = KATAKANA;	sound->PlaySE(SoundID::SE_DECIDE);	break;
		case CMD_ALNUM:		page_ = ALNUM;		sound->PlaySE(SoundID::SE_DECIDE);	break;
		case CMD_DELETE:	sound->PlaySE(SoundID::SE_CANCEL);	Backspace();	break;
		case CMD_DECIDE:
			if (!NameFilter::GetInstance().IsAllowed(NameText()))
			{
				rejected_ = true;	// つけられない 名前。画面は とじないで 直してもらう
				sound->PlaySE(SoundID::SE_CANCEL);
				return;
			}
			sound->PlaySE(SoundID::SE_DECIDE);
			Finish(true);	// この あと this は 消えている
			return;
		}
		return;
	}

	const std::string ch = CellText(page_, cursorY_, cursorX_);
	if (ch.empty())
	{
		return;
	}
	if (ch == "゛" || ch == "゜")
	{
		ApplyMark(ch);
	}
	else
	{
		AddChar(ch);
	}
}

void NameInputScene::AddChar(const std::string& ch)
{
	if (NameBytes() + static_cast<int>(ch.size()) > MAX_BYTES)
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);	// もう 入らない
		return;
	}
	name_.push_back(ch);
	rejected_ = false;
	AudioManager::GetInstance()->PlaySE(SoundID::SE_DECIDE);

	// いっぱいに なったら「けってい」に カーソルを 移す
	if (NameBytes() >= MAX_BYTES)
	{
		cursorY_ = COMMAND_ROW;
		cursorX_ = CMD_DECIDE * 2;
	}
}

void NameInputScene::ApplyMark(const std::string& mark)
{
	if (name_.empty())
	{
		return;
	}
	std::string& last = name_.back();
	const bool dakuten = (mark == "゛");
	const size_t count = dakuten ? (sizeof(DAKUTEN) / sizeof(DAKUTEN[0])) : (sizeof(HANDAKUTEN) / sizeof(HANDAKUTEN[0]));
	for (size_t i = 0; i < count; i++)
	{
		const char* from = dakuten ? DAKUTEN[i][0] : HANDAKUTEN[i][0];
		const char* to = dakuten ? DAKUTEN[i][1] : HANDAKUTEN[i][1];
		if (last == from)
		{
			last = to;		// か → が
			rejected_ = false;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_DECIDE);
			return;
		}
		if (last == to)
		{
			last = from;	// が → か（もう一度 おすと もどる）
			rejected_ = false;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_DECIDE);
			return;
		}
	}
	AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);	// 濁点を つけられない 文字
}

void NameInputScene::Backspace(void)
{
	rejected_ = false;
	if (!name_.empty())
	{
		name_.pop_back();
	}
}

void NameInputScene::Finish(bool decided)
{
	// 空のまま けってい したら「やめた」と おなじ（名前は 変えない）
	const std::string name = NameText();
	const bool ok = decided && !name.empty();
	DoneFunc done = onDone_;
	finished_ = true;

	if (done)
	{
		done(ok, name);
	}
	// 画面を 閉じる。PopScene で この シーンは 消えるので、このあと メンバーに さわらないこと
	SceneManager::GetInstance()->PopScene();
}

// =============================================================
// 描画
// =============================================================

void NameInputScene::Draw(void)
{
	int sw = 0;
	int sh = 0;
	GetDrawScreenSize(&sw, &sh);

	// うしろを 暗く
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
	DrawBox(0, 0, sw, sh, BLACK, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// わく
	UiSkin::DrawWindow(SX(40), SY(24), SX(600), SY(456));

	// 題 と 入力中の 名前
	UiSkin::DrawTitle(SX(70), SY(42), title_);
	UiSkin::DrawFrame(UiSkin::Frame::CELL_SEL, SX(160), SY(72), SX(480), SY(110));
	const std::string text = NameText();
	DrawString(SX(176), SY(84), text.c_str(), UiSkin::TEXT);
	if ((blink_ / 20) % 2 == 0 && NameBytes() < MAX_BYTES)
	{
		const int tw = GetDrawStringWidth(text.c_str(), static_cast<int>(text.size()));
		DrawString(SX(176) + tw, SY(84), "＿", UiSkin::GOLD);
	}
	if (rejected_)
	{
		DrawString(SX(176), SY(116), "その なまえは つけられません", NG_RED);
	}
	else if (!defaultName_.empty())
	{
		const std::string note = "（空のまま けってい すると「" + defaultName_ + "」のまま）";
		DrawString(SX(176), SY(116), note.c_str(), UiSkin::TEXT_SUB);
	}

	// 文字盤
	for (int row = 0; row < ROWS; row++)
	{
		for (int col = 0; col < COLS; col++)
		{
			const int x = SX(GRID_X + col * CELL_W);
			const int y = SY(GRID_Y + row * CELL_H);
			const std::string cell = CellText(page_, row, col);
			const bool selected = (row == cursorY_ && col == cursorX_);
			if (selected || !cell.empty())
			{
				UiSkin::DrawFrame(selected ? UiSkin::Frame::CELL_SEL : UiSkin::Frame::CELL,
					x - SX(4), y - SY(4), x + SX(CELL_W - 14), y + SY(CELL_H - 10));
			}
			DrawString(x + SX(6), y, cell.c_str(), selected ? UiSkin::GOLD : UiSkin::TEXT);
		}
	}

	// いちばん下の段（ボタン）
	const int by = SY(GRID_Y + ROWS * CELL_H + 12);
	for (int i = 0; i < COMMAND_COUNT; i++)
	{
		const int x = SX(GRID_X + i * CELL_W * 2);
		const bool selected = (cursorY_ == COMMAND_ROW && cursorX_ / 2 == i);
		const bool currentPage = (i == page_);
		UiSkin::DrawFrame(selected ? UiSkin::Frame::CARD_SEL : UiSkin::Frame::CARD,
			x - SX(4), by - SY(4), x + SX(CELL_W * 2 - 14), by + SY(22));
		if (currentPage)
		{
			UiSkin::DrawFrame(UiSkin::Frame::MARK, x - SX(1), by - SY(2), x + SX(CELL_W * 2 - 17), by + SY(20));
		}
		DrawString(x + SX(4), by, COMMAND_LABELS[i], (selected || currentPage) ? UiSkin::GOLD : UiSkin::TEXT);
	}

	DrawString(SX(70), SY(430), "Enter：えらぶ　BackSpace：1文字 けす　ESC：やめる", UiSkin::TEXT_SUB);
}
