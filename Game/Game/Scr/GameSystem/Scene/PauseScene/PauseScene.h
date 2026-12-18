#pragma once

#include <deque>
#include <map>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include "../SceneBase.h"

class MonsterData;
class MonsterParty;
class ItemData;
class Inventory;
class MonsterBox;
class MonsterDex;
struct MoveData;

// ESCで開くメニュー画面
//   モンスター／もちもの／ずかん／ボックス／マップ／トレーナー／セーブ／オプション／タイトルへ もどる
//
// 使い方（フィールド側）：
//   auto pause = std::make_shared<PauseScene>();
//   pause->Setup(&monsterData, &monsterParty, &itemData, &inventory, [this]() { return SaveGame(); });
//   SceneManager::GetInstance()->PushScene(pause);
struct ItemMasterData;
struct MonsterInstance;

class PauseScene : public SceneBase
{
public:

	PauseScene(void);				// コンストラクタ
	~PauseScene(void) override;		// デストラクタ

public:

	void Init(void)		override;	// 初期化
	void Load(void)		override;	// 読み込み
	void LoadEnd(void)	override;	// 読み込み後の初期化
	void Update(void)	override;	// 更新
	void Draw(void)		override;	// 描画
	void Release(void)	override;	// 解放

public:

	// メニューで使うデータを渡す（PushScene の前に呼ぶ）
	// saveFunc … 「セーブ」を選んだときに呼ぶ関数（成功したらtrueを返す）
	void Setup(const MonsterData* data, MonsterParty* party,
		const ItemData* items, Inventory* inventory,
		std::function<bool(void)> saveFunc);

	// メニューを とばして いきなり 開く 画面（フィールドの ショートカット用。PushScene の前に呼ぶ）
	//   その画面で もどると、メニューを 出さずに フィールドへ もどる
	enum class StartPage
	{
		MENU,	// ふつうに メニューから
		PARTY,	// モンスター（てもち）
		BAG,	// バッグ
	};
	void SetStartPage(StartPage page) { startPage_ = page; }

	// メニューの「ボックス」で開くボックス（PushScene の前に呼ぶ）
	//   渡さない（nullptr）と、「ボックス」を選んでも開けない
	void SetBox(MonsterBox* box) { box_ = box; }

	// メニューの「ずかん」で開く図鑑（PushScene の前に呼ぶ。渡さないと開けない）
	void SetDex(const MonsterDex* dex) { dex_ = dex; }

	// メニューに出すプレイヤーの情報（おかね・ロザリオの数）
	void SetPlayerInfo(int money, int rosario, int rosarioMax)
	{
		money_ = money;
		rosario_ = rosario;
		rosarioMax_ = rosarioMax;
	}

	// 「トレーナー」画面に出す プレイじかん（秒）
	void SetTitle(const std::string& title) { title_ = title; }	// 「トレーナー」画面の しょうごう（空なら 出さない）
	void SetPlayTime(int seconds) { playSeconds_ = seconds; }

	// つぎの もくてき（メニューの 左に 出す。から なら 出さない）
	void SetObjective(const std::string& text) { objective_ = text; }

	// まよけの おふだ（REPEL）を つかった ときに よばれる（歩数を わたす。もう きいている なら false を かえす）
	void SetOnRepel(std::function<bool(int)> func) { onRepel_ = func; }

private:

	// 今どの画面か
	enum class Mode
	{
		MENU,			// メインメニュー
		PARTY,			// てもち一覧
		PARTY_ACTION,	// てもち：つよさを みる／いれかえる
		PARTY_DETAIL,	// てもち：つよさ画面
		PARTY_SWAP,		// てもち：入れ替え先を選ぶ
		PARTY_HOLD,		// てもち：もちもの（もたせる／とる）
		PARTY_HOLD_SELECT,	// てもち：もたせる道具を選ぶ
		PARTY_REMEMBER,	// てもち：思い出させる技を選ぶ
		PARTY_FORGET,	// てもち：忘れさせる技を選ぶ
		PARTY_FORGET_CONFIRM,	// てもち：本当に忘れさせるか確認
		LEARN_REPLACE,	// 技がいっぱいのとき、忘れる技を選んで新しい技を覚える
		BAG,			// バッグ（ポケットごとの 一覧）
		BAG_ACTION,		// バッグ：つかう／もたせる／いどう／すてる／やめる
		BAG_TARGET,		// バッグ：使う相手を選ぶ
		BAG_GIVE,		// バッグ：もたせる 相手を選ぶ
		BAG_TOSS_COUNT,	// バッグ：すてる 数を選ぶ
		BAG_TOSS_CONFIRM,	// バッグ：本当に すてるか確認
		BAG_SORT,		// バッグ：ならびかえ（ポケットまるごと）
		BAG_MOVE,		// バッグ：いどう先を選ぶ
		TRAINER,		// トレーナー（ずかん・プレイじかん・ロザリオ）
		OPTION,			// オプション
		CONFIRM_TITLE,	// タイトルへ戻るか確認
		HEAL_CONFIRM,	// まとめて かいふく：つかう どうぐを 見せて 確認
		MESSAGE,		// メッセージ表示（Enterで元の画面へ）
	};

private:

	// ---------- 更新 ----------
	void UpdateMenu(void);
	void UpdateParty(void);
	void UpdatePartyAction(void);
	void UpdatePartyDetail(void);
	void UpdatePartySwap(void);
	void UpdatePartyHold(void);
	void UpdatePartyHoldSelect(void);
	void RefreshHoldList(void);			// もたせられる道具（分類 HOLD）の一覧を作り直す
	void UpdatePartyRemember(void);
	void UpdatePartyForget(void);
	void UpdatePartyForgetConfirm(void);
	void UpdateLearnReplace(void);
	void RefreshRememberList(void);		// 思い出せる技の一覧を作り直す
	void StartLearnReplace(Mode returnMode);	// learnQueue_ の技を、忘れる技を選んで覚えさせる
	void UpdateBag(void);
	void OpenBag(void);												// バッグを 前に 見ていた ポケットから ひらく
	void OpenParty(void);											// てもちを ひらく（いなければ メッセージ）
	void UpdateBagAction(void);
	void UpdateBagTarget(void);
	void UpdateBagGive(void);
	void UpdateBagTossCount(void);
	void UpdateBagTossConfirm(void);
	void UpdateBagSort(void);
	void UpdateBagMove(void);
	void UseBagItem(const ItemMasterData& item);		// バッグで「つかう」を えらんだ
	void ChangeBagPocket(int dir);						// ポケットを となりに かえる（dir＝-1／+1）
	void ClearPocketNew(void);							// いまの ポケットの「NEW」を けす（見おわった）
	int SelectedBagItem(void) const;					// カーソルの アイテムID（なければ 0）
	void UpdateTrainer(void);
	void UpdateOption(void);
	void UpdateConfirmTitle(void);
	void UpdateHealConfirm(void);
	void UpdateMessage(void);

	void MoveCursor(int& cursor, int count);					// 上下キーでカーソルを動かす（ループする）
	void ShowMessage(const std::vector<std::string>& lines, Mode returnMode);
	void ShowMessages(const std::vector<std::vector<std::string>>& pages, Mode returnMode);	// 何ページかを順に出す
#ifdef _DEBUG
	void DebugRareCandy(void);			// デバッグ：Pキーで 選んでいるモンスターのレベルを1つ上げる
#endif
	void RefreshBagList(void);									// いまの ポケットの 一覧を作り直す（カーソルも 範囲に おさめる）
	void EvolveByItem(const ItemMasterData& item, MonsterInstance& mon, int toId);	// 石で 進化させる
	void UseItemOnTarget(void);									// 選んだアイテムを手持ちに使う

	// ---------- 描画 ----------
	void DrawScreen(Mode mode);
	void DrawWindow(int x1, int y1, int x2, int y2);
	void DrawMenu(void);
	void DrawPlayerCard(void);			// メニュー左のプレイヤー情報（おかね・ロザリオ）
	void DrawPartyList(int cursor, int markIndex, const char* title);
	void DrawPartyAction(void);
	void DrawPartyHold(void);
	void DrawPartyHoldSelect(void);
	void DrawPartyDetail(void);
	void DrawPartyAbility(void);		// つよさ画面の 2ページめ：能力値と 努力値（グラフ）
	void DrawPartyRemember(void);
	void DrawPartyForget(void);
	void DrawPartyForgetConfirm(void);
	void DrawLearnReplace(void);
	void DrawBag(void);
	void DrawBagAction(void);
	void DrawBagTossCount(void);
	void DrawBagTossConfirm(void);
	void DrawBagSort(void);
	void DrawTrainer(void);
	void DrawOption(void);
	void DrawRosarios(int x, int y, int spacing);		// ロザリオを 持っている数だけ 色をつけて並べる
	void DrawMoveInfo(const MoveData& move, int x, int y, int width);	// つよさ画面：えらんだ わざの くわしい情報
	std::vector<std::string> WrapText(const std::string& text, int maxWidth) const;	// 幅に収まるように 行を わける
	void DrawConfirmTitle(void);
	void DrawHealConfirm(void);

	// まとめて かいふく：もっている 回復の どうぐを 自動で えらんで、手持ちを かいふくする
	//   apply が false なら ためしに 計算するだけ（手持ちも バッグも かわらない）
	//   used … つかう どうぐ（アイテムID → 個数）／ healed … かいふくする モンスターの 数／ fainted … ひんしの 数（なおせない）
	//   needHeal … かいふくが ひつような モンスターが いるか（どうぐが たりなくても true）
	void RunAutoHeal(bool apply, std::map<int, int>& used, int& healed, int& fainted, bool& needHeal);
	std::map<int, int> healUsed_;		// 確認の まどに 出す「つかう どうぐ」
	void DrawMessage(void);
	void DrawHpBar(int x, int y, int w, int h, float ratio);

	// ---------- 補助 ----------
	int GetImage(const std::string& path);					// 画像を読み込む（同じパスはキャッシュを返す）
	void DrawImageFit(int img, int x, int y, int size);		// 正方形の枠に収めて描く
	int SX(int x) const;									// 640x480基準のX座標を実画面に合わせる
	int SY(int y) const;									// 640x480基準のY座標を実画面に合わせる

private:

	static const int BASE_W = 640;
	static const int BASE_H = 480;

	// 外部から渡されるもの
	const MonsterData* data_ = nullptr;
	MonsterParty* party_ = nullptr;
	const ItemData* items_ = nullptr;
	MonsterBox* box_ = nullptr;			// ボックス（外部から渡される）
	const MonsterDex* dex_ = nullptr;	// 図鑑（外部から渡される）
	std::string objective_;				// つぎの もくてき
	int money_ = -1;					// おかね（-1なら表示しない）
	int rosario_ = 0;					// 持っているロザリオの数
	int rosarioMax_ = 0;				// ロザリオの数（パレスの数）
	std::string title_;				// しょうごう
	int playSeconds_ = 0;				// プレイじかん（秒）
	Inventory* inventory_ = nullptr;
	std::function<bool(void)> saveFunc_;
	std::function<bool(int)> onRepel_;

	Mode mode_ = Mode::MENU;
	Mode returnMode_ = Mode::MENU;		// メッセージを閉じたあとに戻る画面

	int menuCursor_ = 0;
	int partyCursor_ = 0;
	int actionCursor_ = 0;
	int swapFrom_ = 0;					// 入れ替え元
	int bagCursor_ = 0;
	int targetCursor_ = 0;				// アイテムを使う相手
	int confirmCursor_ = 1;				// 0:はい 1:いいえ
	int optionCursor_ = 0;				// オプション：0=BGM 1=効果音 2=文字の はやさ 3=技の エフェクト
	int detailMoveCursor_ = 0;			// つよさ画面：くわしく見る わざ
	int detailPage_ = 0;				// つよさ画面の ページ：0=つよさ・わざ 1=のうりょく・どりょくち（Q／E で きりかえ）
	int detailSwapFrom_ = -1;			// つよさ画面：ならびかえで 1つめに えらんだ わざ（-1 なら えらんでいない）
	std::vector<int> DetailMoveSlots(void) const;	// つよさ画面に 出ている わざの スロット番号（上から順）
	int holdCursor_ = 0;				// もちもの：0=もたせる 1=とる 2=もどる
	int holdSelectCursor_ = 0;			// もたせる道具の一覧
	std::vector<int> holdList_;			// もたせられる道具のID
	int usingItemId_ = 0;

	// 技の 思い出し・忘れ
	struct RememberItem
	{
		int moveId = 0;		// 技のID
		int level = 0;		// 習得レベル（表示用）
	};
	std::vector<RememberItem> rememberList_;	// 思い出せる技
	int rememberCursor_ = 0;
	int forgetCursor_ = 0;				// 忘れさせる技（画面の行。DetailMoveSlots の番号）
	std::deque<int> learnQueue_;		// 覚えたいが技がいっぱいの技（partyCursor_ のモンスター）
	int learnCursor_ = 0;				// 0～3：忘れる技　4：あきらめる
	Mode learnReturnMode_ = Mode::PARTY_ACTION;	// 覚え終わったら戻る画面
	std::deque<std::vector<std::string>> msgPages_;	// まだ出していないメッセージのページ

	StartPage startPage_ = StartPage::MENU;	// ショートカットで 開いた 画面
	bool directOpen_ = false;			// ショートカットで 開いた（もどったら メニューを 出さずに とじる）

	std::vector<int> bagList_;			// いまの ポケットに 表示するアイテムID
	int bagPocket_ = 0;					// いまの ポケット（BagPocket）
	std::vector<int> bagActions_;		// バッグの メニューに 出す 項目
	int bagActionCursor_ = 0;
	int bagSortCursor_ = 0;
	int bagMoveFrom_ = 0;				// いどうする アイテムID
	int tossCount_ = 1;					// すてる 数
	std::vector<std::string> msg_;		// 表示中のメッセージ

	std::unordered_map<std::string, int> images_;	// パス→画像ハンドルのキャッシュ
};