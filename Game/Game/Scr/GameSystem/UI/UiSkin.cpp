#include "UiSkin.h"

#include <algorithm>
#include <cmath>
#include <DxLib.h>

#include "../../AppSystem/Application/Application.h"

namespace
{
	// ---- フォント ----
	// PixelMplus（M+ FONT LICENSE。Data/Font/PixelMplus_LICENSE_J.txt）
	//   12ドットの 字を ちょうど 2倍（24）で 使うと、ドットが くっきり そろう
	const char* const FONT_FILES[] =
	{
		"Data/Font/PixelMplus12-Regular.ttf",
		"Data/Font/PixelMplus12-Bold.ttf",
		"Data/Font/PixelMplus10-Regular.ttf",
	};
	const int FONT_FILE_COUNT = sizeof(FONT_FILES) / sizeof(FONT_FILES[0]);
	const char* const FONT_BODY_NAME = "PixelMplus12";
	const char* const FONT_SMALL_NAME = "PixelMplus10";
	const int BODY_SIZE = 24;	// 12 x 2
	const int TITLE_SIZE = 24;	// 12 x 2（太字）
	const int SMALL_SIZE = 20;	// 10 x 2

	bool fontAdded[FONT_FILE_COUNT] = {};
	int titleFont = -1;
	int smallFont = -1;

	// ---- 9スライスの 表（Tools/make_ui_skin.py の 画像と そろえる） ----
	struct FrameDef
	{
		const char* file;
		int cx;		// 左右の 角の はば
		int cy;		// 上下の 角の 高さ
		int handle;
		int w;
		int h;
	};

	FrameDef frames[static_cast<int>(UiSkin::Frame::COUNT)] =
	{
		{ "window.png",     12, 12, -1, 0, 0 },	// WINDOW
		{ "window_sub.png", 10, 10, -1, 0, 0 },	// SUB
		{ "status.png",     14, 14, -1, 0, 0 },	// STATUS
		{ "plate.png",       8,  8, -1, 0, 0 },	// PLATE
		{ "card.png",       10, 10, -1, 0, 0 },	// CARD
		{ "card_sel.png",   10, 10, -1, 0, 0 },	// CARD_SEL
		{ "cell.png",        8,  8, -1, 0, 0 },	// CELL
		{ "cell_sel.png",    8,  8, -1, 0, 0 },	// CELL_SEL
		{ "select.png",      4,  4, -1, 0, 0 },	// SELECT
		{ "mark.png",        4,  4, -1, 0, 0 },	// MARK
		{ "bar_frame.png",   4,  4, -1, 0, 0 },	// BAR
	};

	// ---- 1まい絵 ----
	enum Img
	{
		IMG_CURSOR,
		IMG_NEXT,
		IMG_CAUGHT,
		IMG_ARROW_UP,
		IMG_ARROW_DOWN,
		IMG_BAR_GREEN,
		IMG_BAR_YELLOW,
		IMG_BAR_RED,
		IMG_BAR_GOLD,
		IMG_BAR_ROSE,
		IMG_DIVIDER,
		IMG_DIVIDER_V,
		IMG_GEM,
		IMG_PIP_ON,
		IMG_PIP_OFF,
		IMG_ROSARIO_ON,
		IMG_ROSARIO_OFF,
		IMG_EXCLAIM,
		IMG_ORNAMENT,
		IMG_ROSE,
		IMG_SPARKLE,
		IMG_BG_MENU,
		IMG_BG_FRAME,
		IMG_TOPBAR,
		IMG_GAMECLEAR,
		IMG_COUNT,
	};

	const char* const IMG_FILES[IMG_COUNT] =
	{
		"cursor.png", "next.png", "caught.png", "arrow_up.png", "arrow_down.png",
		"bar_green.png", "bar_yellow.png", "bar_red.png", "bar_gold.png", "bar_rose.png",
		"divider.png", "divider_v.png", "gem.png", "pip_on.png", "pip_off.png",
		"rosario_on.png", "rosario_off.png", "exclaim.png", "ornament.png", "rose.png",
		"sparkle.png", "bg_menu.png", "bg_frame.png", "topbar.png", "gameclear.png",
	};

	int images[IMG_COUNT] = {};
	const char* const SKIN_DIR = "Data/Image/UI/Skin/";

	int Load(const char* file)
	{
		const std::string path = std::string(SKIN_DIR) + file;
		return LoadGraph(path.c_str());
	}

	// ドット絵なので、のばすときも ぼかさない（ニアレスト）
	class SmoothScope
	{
	public:
		SmoothScope(void) : prev_(GetDrawMode()) { SetDrawMode(DX_DRAWMODE_NEAREST); }
		~SmoothScope(void) { SetDrawMode(prev_); }
	private:
		int prev_;
	};

	// 画像の 大きさを 気にせず、中心に あわせて 描く
	void DrawCenter(int img, int cx, int cy)
	{
		if (img < 0)
		{
			return;
		}
		int w = 0;
		int h = 0;
		GetGraphSize(img, &w, &h);
		DrawGraph(cx - w / 2, cy - h / 2, img, TRUE);
	}

	double Wave(double speed)
	{
		return std::sin(GetNowCount() * speed);
	}

	// HP の のこりで 色を かえる（エメラルド → トパーズ → ルビー）
	int HpFill(float ratio)
	{
		if (ratio <= 0.2f)
		{
			return images[IMG_BAR_RED];
		}
		if (ratio <= 0.5f)
		{
			return images[IMG_BAR_YELLOW];
		}
		return images[IMG_BAR_GREEN];
	}

	// わくを 外がわに 4（2ドット）ひろげて、中に ゲージの 色を つめる
	void DrawBarBody(int x, int y, int w, int h, float ratio, int fill)
	{
		ratio = std::max(0.0f, std::min(1.0f, ratio));
		UiSkin::DrawFrame(UiSkin::Frame::BAR, x - 4, y - 4, x + w + 4, y + h + 4);
		const int fw = static_cast<int>(w * ratio + 0.5f);
		if (fw > 0 && fill >= 0)
		{
			SmoothScope smooth;
			DrawExtendGraph(x, y, x + fw, y + h, fill, TRUE);
		}
	}
}

namespace UiSkin
{
	void Init(void)
	{
		// ---- フォント（このゲームの中だけで つかう。パソコンには インストールしない） ----
		for (int i = 0; i < FONT_FILE_COUNT; i++)
		{
			fontAdded[i] = AddFontResourceExA(FONT_FILES[i], FR_PRIVATE, nullptr) > 0;
		}

		// ふつうの 文字（DrawString / DrawFormatString）を ドットフォントに する
		// アンチエイリアスなし（ドットを ぼかさない）＋ 黒い ふちどり
		ChangeFont(FONT_BODY_NAME);
		ChangeFontType(DX_FONTTYPE_EDGE);
		SetFontSize(BODY_SIZE);
		SetFontThickness(4);

		titleFont = CreateFontToHandle(FONT_BODY_NAME, TITLE_SIZE, 7, DX_FONTTYPE_EDGE, -1, 1);
		smallFont = CreateFontToHandle(FONT_SMALL_NAME, SMALL_SIZE, 4, DX_FONTTYPE_EDGE, -1, 1);

		// ---- 画像 ----
		for (FrameDef& f : frames)
		{
			f.handle = Load(f.file);
			if (f.handle >= 0)
			{
				GetGraphSize(f.handle, &f.w, &f.h);
			}
		}
		for (int i = 0; i < IMG_COUNT; i++)
		{
			images[i] = Load(IMG_FILES[i]);
		}
	}

	void Release(void)
	{
		for (FrameDef& f : frames)
		{
			if (f.handle >= 0)
			{
				DeleteGraph(f.handle);
				f.handle = -1;
			}
		}
		for (int& img : images)
		{
			if (img >= 0)
			{
				DeleteGraph(img);
				img = -1;
			}
		}
		if (titleFont >= 0)
		{
			DeleteFontToHandle(titleFont);
			titleFont = -1;
		}
		if (smallFont >= 0)
		{
			DeleteFontToHandle(smallFont);
			smallFont = -1;
		}
		for (int i = 0; i < FONT_FILE_COUNT; i++)
		{
			if (fontAdded[i])
			{
				RemoveFontResourceExA(FONT_FILES[i], FR_PRIVATE, nullptr);
				fontAdded[i] = false;
			}
		}
	}

	int FontSize(void)
	{
		return GetFontSize();
	}

	int TitleFont(void)
	{
		return titleFont;
	}

	int SmallFont(void)
	{
		return smallFont;
	}

	// =========================================================
	// まど
	// =========================================================

	void DrawFrame(Frame frame, int x1, int y1, int x2, int y2)
	{
		const FrameDef& f = frames[static_cast<int>(frame)];
		const int w = x2 - x1;
		const int h = y2 - y1;
		if (f.handle < 0 || w <= 0 || h <= 0)
		{
			return;
		}

		// まどが 小さいときは 角も 小さくする（たて・よこ 同じ わりあいで）
		const double k = std::min(1.0, std::min(static_cast<double>(w) / (f.cx * 2), static_cast<double>(h) / (f.cy * 2)));
		const int cx = static_cast<int>(f.cx * k);
		const int cy = static_cast<int>(f.cy * k);
		const int dx[4] = { x1, x1 + cx, x2 - cx, x2 };
		const int dy[4] = { y1, y1 + cy, y2 - cy, y2 };
		const int sx[4] = { 0, f.cx, f.w - f.cx, f.w };
		const int sy[4] = { 0, f.cy, f.h - f.cy, f.h };

		SmoothScope smooth;
		for (int row = 0; row < 3; row++)
		{
			for (int col = 0; col < 3; col++)
			{
				if (dx[col + 1] <= dx[col] || dy[row + 1] <= dy[row])
				{
					continue;
				}
				DrawRectExtendGraph(dx[col], dy[row], dx[col + 1], dy[row + 1],
					sx[col], sy[row], sx[col + 1] - sx[col], sy[row + 1] - sy[row], f.handle, TRUE);
			}
		}
	}

	void DrawWindow(int x1, int y1, int x2, int y2, bool ornament)
	{
		DrawFrame(Frame::WINDOW, x1, y1, x2, y2);
		if (ornament && x2 - x1 >= 480 && y2 - y1 >= 100)
		{
			DrawCenter(images[IMG_ORNAMENT], (x1 + x2) / 2, y1 + 4);
		}
	}

	void DrawSubWindow(int x1, int y1, int x2, int y2)
	{
		DrawFrame(Frame::SUB, x1, y1, x2, y2);
	}

	void DrawMessageWindow(int x1, int y1, int x2, int y2)
	{
		DrawWindow(x1, y1, x2, y2, true);
	}

	void DrawPlate(int x1, int y1, int x2, int y2)
	{
		DrawFrame(Frame::PLATE, x1, y1, x2, y2);
	}

	void DrawMenuBackground(void)
	{
		const int w = Application::SCREEN_SIZE_X;
		const int h = Application::SCREEN_SIZE_Y;
		SmoothScope smooth;
		if (images[IMG_BG_MENU] >= 0)
		{
			DrawExtendGraph(0, 0, w, h, images[IMG_BG_MENU], FALSE);
		}
		else
		{
			DrawBox(0, 0, w, h, 0x0C0507, TRUE);
		}
		if (images[IMG_BG_FRAME] >= 0)
		{
			DrawExtendGraph(0, 0, w, h, images[IMG_BG_FRAME], TRUE);
		}
	}

	void DrawTopBar(int x1, int y1, int x2, int y2)
	{
		if (images[IMG_TOPBAR] < 0)
		{
			return;
		}
		SmoothScope smooth;
		DrawExtendGraph(x1, y1, x2, y2, images[IMG_TOPBAR], TRUE);
	}

	// =========================================================
	// えらぶ
	// =========================================================

	void DrawCursor(int x, int y)
	{
		// 「>」の 文字の 左上 → 矢じりの 先が 文字の あたりに 来るように
		const int bob = (Wave(0.008) > 0.0) ? 2 : 0;	// 2ドットぶん ぴょこぴょこ（ドット絵らしく カクカク）
		const int img = images[IMG_CURSOR];
		if (img < 0)
		{
			DrawString(x, y, ">", GOLD);
			return;
		}
		int w = 0;
		int h = 0;
		GetGraphSize(img, &w, &h);
		DrawGraph(x - 4 + bob, y + GetFontSize() / 2 - h / 2, img, TRUE);
	}

	void DrawSelect(int x1, int y1, int x2, int y2)
	{
		DrawFrame(Frame::SELECT, x1, y1, x2, y2);
	}

	void DrawSelectRow(int x1, int y, int x2)
	{
		const int fs = GetFontSize();
		DrawFrame(Frame::SELECT, x1, y - fs / 3, x2, y + fs + fs / 3);
	}

	void DrawMarkRow(int x1, int y, int x2)
	{
		const int fs = GetFontSize();
		DrawFrame(Frame::MARK, x1, y - fs / 3, x2, y + fs + fs / 3);
	}

	void DrawNextMark(int x, int y)
	{
		// 「▼」の 文字の 左上 → ハートの 中心
		const int bob = (Wave(0.006) > 0.0) ? 2 : 0;
		const int fs = GetFontSize();
		if (images[IMG_NEXT] < 0)
		{
			DrawString(x, y, "▼", GOLD);
			return;
		}
		DrawCenter(images[IMG_NEXT], x + fs / 2, y + fs / 2 + bob - 2);
	}

	void DrawScrollArrow(int x, int y, bool up)
	{
		const int fs = GetFontSize();
		const int bob = ((Wave(0.006) > 0.0) ? 2 : 0) * (up ? -1 : 1);
		DrawCenter(images[up ? IMG_ARROW_UP : IMG_ARROW_DOWN], x + fs / 2, y + fs / 2 + bob);
	}

	// =========================================================
	// ゲージ
	// =========================================================

	void DrawHpBar(int x, int y, int w, int h, float ratio)
	{
		DrawBarBody(x, y, w, h, ratio, HpFill(ratio));
	}

	void DrawGauge(int x, int y, int w, int h, float ratio, Gauge kind)
	{
		int fill = images[IMG_BAR_GOLD];
		switch (kind)
		{
		case Gauge::EXP:	fill = images[IMG_BAR_GOLD];	break;
		case Gauge::EV:		fill = images[IMG_BAR_GREEN];	break;
		case Gauge::EV_MAX:	fill = images[IMG_BAR_GOLD];	break;
		case Gauge::TOTAL:	fill = images[IMG_BAR_ROSE];	break;
		case Gauge::VOLUME:	fill = images[IMG_BAR_RED];		break;
		}
		DrawBarBody(x, y, w, h, ratio, fill);
	}

	void DrawPip(int x1, int y1, int x2, int y2, bool on)
	{
		// ドット絵は のばさず、わくの まん中に そのまま 置く
		DrawCenter(images[on ? IMG_PIP_ON : IMG_PIP_OFF], (x1 + x2) / 2, (y1 + y2) / 2);
	}

	// =========================================================
	// かざり
	// =========================================================

	void DrawDivider(int x1, int y, int x2)
	{
		SmoothScope smooth;
		if (images[IMG_DIVIDER] >= 0)
		{
			DrawExtendGraph(x1, y - 2, x2, y + 2, images[IMG_DIVIDER], TRUE);
		}
		DrawCenter(images[IMG_GEM], (x1 + x2) / 2, y);
	}

	void DrawDividerV(int x, int y1, int y2)
	{
		SmoothScope smooth;
		if (images[IMG_DIVIDER_V] >= 0)
		{
			DrawExtendGraph(x - 2, y1, x + 2, y2, images[IMG_DIVIDER_V], TRUE);
		}
	}

	void DrawTitle(int x, int y, const std::string& text)
	{
		// バラの 紋章 → 見出し（金色・太字）。文字の 上の 位置は ふつうの 文字と そろえる
		const int fs = GetFontSize();
		const int roseImg = images[IMG_ROSE];
		int tx = x;
		if (roseImg >= 0)
		{
			DrawCenter(roseImg, x + 11, y + fs / 2);
			tx += 28;
		}
		if (titleFont >= 0)
		{
			const int th = GetFontSizeToHandle(titleFont);
			DrawStringToHandle(tx, y + fs / 2 - th / 2 - 1, text.c_str(), GOLD, titleFont, EDGE);
		}
		else
		{
			DrawString(tx, y, text.c_str(), GOLD);
		}
	}

	void DrawRosario(int cx, int cy, int h, bool got)
	{
		// ドット絵（3倍）を そのままの 大きさで 置く
		(void)h;
		DrawCenter(images[got ? IMG_ROSARIO_ON : IMG_ROSARIO_OFF], cx, cy);
	}

	void DrawCaughtMark(int cx, int cy)
	{
		DrawCenter(images[IMG_CAUGHT], cx, cy);
	}

	void DrawExclaim(int cx, int bottom)
	{
		const int img = images[IMG_EXCLAIM];
		if (img < 0)
		{
			return;
		}
		int w = 0;
		int h = 0;
		GetGraphSize(img, &w, &h);
		DrawGraph(cx - w / 2, bottom - h, img, TRUE);
	}

	void DrawSparkle(int cx, int cy, double scale, double angle)
	{
		// ドット絵は まわすと くずれるので、angle は「またたき」に つかう（scale は 整数に まるめる）
		if (images[IMG_SPARKLE] < 0 || std::sin(angle) < -0.4)
		{
			return;
		}
		const double s = std::max(1.0, std::floor(scale + 0.5));
		SmoothScope smooth;
		DrawRotaGraph(cx, cy, s, 0.0, images[IMG_SPARKLE], TRUE);
	}

	void DrawGameClear(int cx, int cy)
	{
		DrawCenter(images[IMG_GAMECLEAR], cx, cy);
	}
}
