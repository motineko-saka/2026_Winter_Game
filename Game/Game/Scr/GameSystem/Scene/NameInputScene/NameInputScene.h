#pragma once
#include <functional>
#include <string>
#include <vector>
#include "../SceneBase.h"

// ニックネームを 入力する画面（文字盤から 1文字ずつ えらぶ）
//
//   ↑↓←→ / WASD … 文字を えらぶ
//   Enter / Space … 入力（下の段の「ひらがな／カタカナ／英数／けす／けってい」も これで えらぶ）
//   BackSpace     … 1文字 けす
//   ESC           … やめる（名前は 変わらない）
//
// 使い方：
//   auto scene = std::make_shared<NameInputScene>();
//   scene->Setup("シルフの ニックネームは？", "シルフ", [](bool decided, const std::string& name) { … });
//   SceneManager::GetInstance()->PushScene(scene);
//   → けってい／やめる で 関数が よばれて、画面は 自動で とじる
//     つけられない 名前（NgName.csv）は けってい できず、入力の つづきに もどる
//     decided が false（やめた・空のまま けってい）なら、名前は 変えないこと
class NameInputScene : public SceneBase
{
public:

	using DoneFunc = std::function<void(bool decided, const std::string& name)>;

	// 名前の 長さの 上限（バイト数。全角なら 8文字、半角なら 16文字）
	static const int MAX_BYTES = 16;

	NameInputScene(void);
	~NameInputScene(void) override;

	void Init(void)		override;
	void Load(void)		override;
	void LoadEnd(void)	override;
	void Update(void)	override;
	void Draw(void)		override;
	void Release(void)	override;

	// PushScene の 前に 呼ぶ
	//   title       … 上に 出す ことば（例：シルフの ニックネームは？）
	//   defaultName … 何も 入れずに けってい したときの 名前の 説明用（例：シルフ）
	void Setup(const std::string& title, const std::string& defaultName, DoneFunc onDone);

private:

	enum Page { HIRAGANA, KATAKANA, ALNUM, PAGE_COUNT };

	static const int COLS = 10;
	static const int ROWS = 7;			// 文字の 段
	static const int COMMAND_ROW = ROWS;	// いちばん下の 段（ページ切り替え・けす・けってい）
	static const int COMMAND_COUNT = 5;

	void InputCell(void);				// カーソルの ところを 入力する
	void AddChar(const std::string& ch);
	void ApplyMark(const std::string& mark);	// ゛ ゜ を 前の文字に つける
	void Backspace(void);
	void Finish(bool decided);			// 関数を 呼んで 画面を とじる

	std::string CellText(int page, int row, int col) const;
	int NameBytes(void) const;
	std::string NameText(void) const;
	int SX(int x) const;
	int SY(int y) const;

	std::string title_;
	std::string defaultName_;
	DoneFunc onDone_;

	std::vector<std::string> name_;		// 入力した 文字（1文字ずつ）
	int page_ = HIRAGANA;
	int cursorX_ = 0;
	int cursorY_ = 0;
	int blink_ = 0;
	bool finished_ = false;
	bool rejected_ = false;				// つけられない 名前を けってい しようとした（名前を 直すと 消える）
};
