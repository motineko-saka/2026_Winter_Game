#pragma once

#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "../SceneBase.h"

class MonsterData;
class MonsterParty;
class MonsterBox;
struct MonsterInstance;

// ボックス画面（モンスターの預かりシステム。ポケモンでいうPC）
//   左：てもち　右：ボックス（Q / E でボックスを切り替え）
//   あずける／てもちに くわえる／いれかえる／いどう（ほかの ボックスへも）／にがす／ボックスの なまえを かえる
//
// 使い方（フィールド側）：
//   auto box = std::make_shared<BoxScene>();
//   box->Setup(&monsterData, &monsterParty, &monsterBox);
//   SceneManager::GetInstance()->PushScene(box);
//
// 操作：
//   ↑↓←→ / WASD … カーソル移動（ボックスの左端で←を押すと、てもちへ）
//   Q / E        … ボックスの切り替え　　R … ボックスの なまえを かえる
//   M（パッドY） … ボックス いちらん（えらんだ ボックスへ とぶ）
//   F（パッドLT）… しぼりこみ（タイプ・なまえ。あわない モンスターは くらく なる）
//   Shift（パッドX）… まとめて いどう（Enter で えらぶ → Shift で うつす先の ボックスへ）
//   Enter/Space/Z … 決定　　ESC/BackSpace/X … 戻る・閉じる
class BoxScene : public SceneBase
{
public:

	BoxScene(void);					// コンストラクタ
	~BoxScene(void) override;		// デストラクタ

public:

	void Init(void)		override;	// 初期化
	void Load(void)		override;	// 読み込み
	void LoadEnd(void)	override;	// 読み込み後の初期化
	void Update(void)	override;	// 更新
	void Draw(void)		override;	// 描画
	void Release(void)	override;	// 解放

public:

	// ボックスで使うデータを渡す（PushScene の前に呼ぶ）
	void Setup(const MonsterData* data, MonsterParty* party, MonsterBox* box);

private:

	// 今どの画面か
	enum class Mode
	{
		SELECT,			// カーソルでモンスターを選ぶ
		ACTION,			// 選んだモンスターへの操作を選ぶ
		SWAP_SELECT,	// いれかえる：てもちの相手を選ぶ
		CONFIRM_RELEASE,// にがす：本当に逃がすか確認
		MOVE,			// いどう：うつす 先の マスを えらぶ（Q / E で ほかの ボックスへ）
		BOX_LIST,		// ボックス いちらん：とぶ 先の ボックスを えらぶ
		FILTER,			// しぼりこみの せってい
		MULTI_SELECT,	// まとめて いどう：うごかす モンスターを えらぶ（ほかの ボックスの 子も えらべる）
		MULTI_MOVE,		// まとめて いどう：うつす 先の ボックスを えらぶ
		MESSAGE,		// メッセージ表示（Enterで元の画面へ）
	};

	// カーソルがあるのはどちらか
	enum class Panel
	{
		PARTY,
		BOX,
	};

	// 操作の種類
	enum class ActionId
	{
		DEPOSIT,		// あずける（てもち → ボックス）
		WITHDRAW,		// てもちに くわえる（ボックス → てもち）
		SWAP,			// いれかえる
		RELEASE,		// にがす
		MOVE,			// いどう（ボックスの 中・ほかの ボックスへ）
		RENAME_BOX,		// ボックスの なまえを かえる
		BACK,			// もどる
		MULTI,			// まとめて いどう
	};

private:

	// ---------- 更新 ----------
	void UpdateSelect(void);
	void UpdateAction(void);
	void UpdateSwapSelect(void);
	void UpdateMove(void);
	void SwitchBox(void);												// Q / E で ボックスを きりかえる
	void RenameBox(void);												// 開いている ボックスの なまえを かえる
	void UpdateConfirmRelease(void);
	void UpdateMessage(void);
	void UpdateBoxList(void);
	void UpdateFilter(void);
	void UpdateMultiSelect(void);
	void UpdateMultiMove(void);

	void OpenBoxList(void);												// ボックス いちらんを ひらく（とじたら 今の 画面に もどる）
	void StartMulti(void);												// まとめて いどうを はじめる（カーソルの 子を えらんだ 状態で）
	void DoMultiMove(void);												// えらんだ 子を 開いている ボックスの あいている ところへ うつす
	bool IsFilterOn(void) const;										// しぼりこみ中か
	bool MatchesFilter(const MonsterInstance& mon) const;				// しぼりこみに あう モンスターか
	int CountMatches(int boxIndex) const;								// その ボックスで しぼりこみに あう 数

	void OpenAction(void);												// 今のカーソルのモンスターに使える操作を並べて、選ばせる
	void DoDeposit(void);
	void DoWithdraw(void);
	void DoSwap(int partyIndex);
	void DoRelease(void);

	void MoveInBox(void);												// ボックスの中のカーソル移動
	void ShowMessage(const std::vector<std::string>& lines, Mode returnMode);
	void ClampCursors(void);											// 手持ちの数が変わったあとにカーソルを直す
	bool HasOtherAlive(int exceptPartyIndex) const;						// 指定の1匹以外に、戦えるモンスターが手持ちにいるか
	void Close(void);													// 画面を閉じる

	const MonsterInstance* GetCursorMonster(void) const;				// 今カーソルがある場所のモンスター（なければnullptr）

	// ---------- 描画 ----------
	void DrawWindow(int x1, int y1, int x2, int y2);
	void DrawPartyPanel(void);
	void DrawBoxPanel(void);
	void DrawInfoPanel(void);
	void DrawActionWindow(void);
	void DrawConfirmWindow(void);
	void DrawMessage(void);
	void DrawBoxList(void);
	void DrawFilterWindow(void);
	void DrawHpBar(int x, int y, int w, int h, float ratio);

	// ---------- 補助 ----------
	int GetImage(const std::string& path);								// 画像を読み込む（同じパスはキャッシュを返す）
	void DrawImageFit(int img, int x, int y, int size);					// 正方形の枠に収めて描く
	std::string NameOf(const MonsterInstance& mon) const;				// 表示名（ニックネーム）
	int SX(int x) const;												// 640x480基準のX座標を実画面に合わせる
	int SY(int y) const;												// 640x480基準のY座標を実画面に合わせる

private:

	static const int BASE_W = 640;
	static const int BASE_H = 480;

	static const int GRID_COLS = 6;										// ボックスの列数（30匹 = 6列 x 5行）
	static const int GRID_ROWS = 5;

	// 外部から渡されるもの
	const MonsterData* data_ = nullptr;
	MonsterParty* party_ = nullptr;
	MonsterBox* box_ = nullptr;

	Mode mode_ = Mode::SELECT;
	Mode returnMode_ = Mode::SELECT;									// メッセージを閉じたあとに戻る画面
	Panel panel_ = Panel::PARTY;

	int partyCursor_ = 0;
	int boxIndex_ = 0;													// 開いているボックス
	int boxCursor_ = 0;													// ボックス内のスロット（0〜29）
	int moveBox_ = 0;													// いどう：もとの ボックスと マス
	int moveSlot_ = 0;
	int actionCursor_ = 0;
	int swapCursor_ = 0;												// いれかえる相手（てもちの番号）
	int confirmCursor_ = 1;												// 0:はい 1:いいえ

	// ボックス いちらん
	Mode listReturnMode_ = Mode::SELECT;								// いちらんを とじたら もどる 画面
	int listCursor_ = 0;

	// しぼりこみ
	int filterType_ = -1;												// ElementType の 番号（-1＝すべて）
	std::string filterName_;											// なまえの 一部（からなら しぼらない）
	int filterCursor_ = 0;

	// まとめて いどう：えらんだ 子（ボックス番号, マス）
	std::set<std::pair<int, int>> marked_;

	std::vector<ActionId> actions_;										// 今選べる操作
	std::vector<std::string> msg_;										// 表示中のメッセージ

	std::unordered_map<std::string, int> images_;						// パス→画像ハンドルのキャッシュ
};