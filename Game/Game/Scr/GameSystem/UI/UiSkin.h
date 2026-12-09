#pragma once
#include <string>

// =============================================================
// UI スキン（黒・赤・金の お嬢様テーマ / ドット絵）
//   まど・カーソル・バー などを 画像で 描く。フォントも ここで 読み込む。
//   画像は Data/Image/UI/Skin/（Tools/make_ui_skin.py で 作りなおせる）
//   フォントは Data/Font/（PixelMplus / M+ FONT LICENSE）
// =============================================================
namespace UiSkin
{
	// ---- 文字の 色（くらい まどの 上で 読みやすい 色） ----
	constexpr unsigned int TEXT = 0xF4EADB;		// ふつうの 文字（クリーム色）
	constexpr unsigned int TEXT_SUB = 0xB49C7C;	// 説明・操作ガイド（くすんだ 金）
	constexpr unsigned int TEXT_OFF = 0x6E625A;	// つかえない もの
	constexpr unsigned int GOLD = 0xF0C866;		// えらんでいる もの・強調
	constexpr unsigned int ALERT = 0xFF6A7C;	// ひんし・注意
	constexpr unsigned int COOL = 0x9DB8FF;		// いまひとつ・情報
	constexpr unsigned int AILMENT = 0xE89CFF;	// 状態異常
	constexpr unsigned int EDGE = 0x140508;		// 見出しの ふち

	// ---- 9スライスの 枠 ----
	enum class Frame
	{
		WINDOW,		// 大きな まど（金の 二重わく＋ルビー）
		SUB,		// 小さな まど
		STATUS,		// バトルの HP 表示板
		PLATE,		// 深紅の 名前札
		CARD,		// カード（セーブ・せんたくし）
		CARD_SEL,	// えらんでいる カード
		CELL,		// マス（ボックス・もじ入力）
		CELL_SEL,	// えらんでいる マス
		SELECT,		// えらんでいる 行の 帯
		MARK,		// 「えらんだ もの」の 金の 帯
		BAR,		// ゲージの わく
		COUNT,
	};

	// ---- ゲージの 色 ----
	enum class Gauge
	{
		EXP,		// けいけんち（金）
		EV,			// どりょくち（緑）
		EV_MAX,		// いっぱい（金）
		TOTAL,		// ごうけい（ばら色）
		VOLUME,		// 音量など（深紅）
	};

	// DxLib_Init の あとで 1回だけ 呼ぶ（フォントと 画像を 読み込む）
	void Init(void);
	// DxLib_End の 前に 呼ぶ
	void Release(void);

	// ---- フォント ----
	int FontSize(void);			// ふつうの 文字の 大きさ（DrawString などで 使われる）
	int TitleFont(void);		// 見出し用（太字）
	int SmallFont(void);		// 小さい 文字用

	// ---- まど ----
	void DrawFrame(Frame frame, int x1, int y1, int x2, int y2);
	void DrawWindow(int x1, int y1, int x2, int y2, bool ornament = true);	// 大きな まど（はばが あれば 上に バラの かざり）
	void DrawSubWindow(int x1, int y1, int x2, int y2);
	void DrawMessageWindow(int x1, int y1, int x2, int y2);
	void DrawPlate(int x1, int y1, int x2, int y2);
	void DrawMenuBackground(void);	// 画面ぜんたいの 背景（セーブ画面など）
	void DrawTopBar(int x1, int y1, int x2, int y2);

	// ---- えらぶ ----
	void DrawCursor(int x, int y);					// 「>」を 描いていた 位置（文字の 左上）を わたす
	void DrawSelect(int x1, int y1, int x2, int y2);
	void DrawSelectRow(int x1, int y, int x2);		// 文字の 行（y＝文字の 上）に あわせた 帯
	void DrawMarkRow(int x1, int y, int x2);		// ならびかえ元 などの 金の 帯
	void DrawNextMark(int x, int y);				// 「▼」の かわり（ぴょこぴょこ うごく ハート）
	void DrawScrollArrow(int x, int y, bool up);	// 「▲」「▼」の かわり

	// ---- ゲージ ----
	void DrawHpBar(int x, int y, int w, int h, float ratio);	// 緑→黄→赤（宝石の 色）
	void DrawGauge(int x, int y, int w, int h, float ratio, Gauge kind);
	void DrawPip(int x1, int y1, int x2, int y2, bool on);	// メーターの 1こ

	// ---- かざり ----
	void DrawDivider(int x1, int y, int x2);		// 金の くぎり線（よこ）
	void DrawDividerV(int x, int y1, int y2);		// 金の くぎり線（たて）
	void DrawTitle(int x, int y, const std::string& text);	// バラ＋見出し文字
	void DrawRosario(int cx, int cy, int h, bool got);
	void DrawCaughtMark(int cx, int cy);			// ずかん「つかまえた」の しるし
	void DrawExclaim(int cx, int bottom);			// 「！」の ふきだし（bottom＝しっぽの 先）
	void DrawSparkle(int cx, int cy, double scale, double angle);
	void DrawGameClear(int cx, int cy);
}
