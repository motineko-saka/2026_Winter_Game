#pragma once
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "../SceneBase.h"
#include "../../Object/Monster/MonsterData.h"
#include "../../Object/Monster/MonsterParty.h"

class MonsterBox;
class NetTrade;
class NetBattle;
class BattleScene;
class ItemData;

// =============================================================
// つうしん画面（中継サーバーを とおして、ちがう Wi-Fi の 人とも あそべる）
//   ・マジカルこうかん：だす モンスターを きめて、だれかと 見ずに こうかん
//   ・あいことばで こうかん：おなじ あいことばの 人と、モンスターを 見せあって こうかん
//   ・ランダムたいせん／あいことばで たいせん：レベル50・6匹から 3匹 えらぶ・バッグの どうぐは つかえない
//     （2人の ゲームが おなじ たいせんを 同時に 計算する。てもちの モンスターは かわらない）
//   ・こうかんが おわったら すぐ セーブする
//
// サーバーの アドレスは Data/net_config.txt（NetConfig.h）
// =============================================================
class NetScene : public SceneBase
{
public:

	NetScene(void);
	~NetScene(void) override;

	void Init(void)		override;
	void Load(void)		override;
	void LoadEnd(void)	override;
	void Update(void)	override;
	void Draw(void)		override;
	void Release(void)	override;

	// PushScene の 前に よぶ。saveFunc は こうかんの あとの セーブ（成功で true）
	//   items は 対戦で もちものの 効果を つかうため（なくても うごく）
	void Setup(const MonsterData* data, MonsterParty* party, MonsterBox* box, std::function<bool(void)> saveFunc,
		const ItemData* items = nullptr);

private:

	enum class Mode
	{
		TOP,			// なにを するか えらぶ
		PICK,			// だす モンスターを えらぶ
		PICK_CONFIRM,	// これを だすか かくにん
		CONNECT,		// つないでいる・まっている
		REVIEW,			// あいての モンスターを 見て きめる
		RESULT,			// こうかん せいりつ
		TEAM,			// 対戦：3匹 えらぶ（あいての チームも 見える）
		TEAM_CONFIRM,	// 対戦：この 3匹で いいか
		BATTLE_RESULT,	// 対戦：かった・まけた
		MESSAGE,		// おしらせ（Enter で returnMode_ へ）
	};

	// えらべる モンスター 1匹ぶん（てもち か ボックスの どこに いるか）
	struct PickEntry
	{
		bool fromParty = true;
		int index = 0;		// てもちの 番号
		int box = 0;		// ボックスの 番号
		int slot = 0;		// ボックスの マス
	};

	// ---------- 更新 ----------
	void UpdateTop(void);
	void UpdatePick(void);
	void UpdatePickConfirm(void);
	void UpdateConnect(void);
	void UpdateReview(void);
	void UpdateTradeState(void);		// 通信の ようすを 見て 画面を かえる（どの 画面でも よぶ）
	void UpdateResult(void);
	void UpdateMessage(void);
	void UpdateTeam(void);
	void UpdateTeamConfirm(void);
	void UpdateBattleState(void);			// 対戦の 通信の ようすで 画面を かえる
	void StartBattle(const std::string& code);	// 対戦の あいてを さがす（code が 空なら ランダム）
	void EndBattleNet(void);

	void StartMagic(void);
	void StartCode(const std::string& code);
	void EndTrade(void);					// 通信を おえて つうしんの トップへ
	void ApplyTrade(void);					// うけとった モンスターを だした 場所に いれて セーブ
	void BuildPickList(void);				// いまの ページ（てもち・ボックス）の 一覧を つくる
	int PageCount(void) const;				// てもち ＋ ボックスの数
	const MonsterInstance* GetPick(const PickEntry& e) const;
	bool CanOffer(const PickEntry& e, std::string& reason) const;
	void ShowMessage(const std::vector<std::string>& lines, Mode returnMode);
	void Close(void);

	// ---------- 描画 ----------
	void DrawTop(void);
	void DrawPick(void);
	void DrawConnect(void);
	void DrawReview(void);
	void DrawResult(void);
	void DrawTeam(void);
	void DrawBattleResult(void);
	void DrawMessage(void);
	void DrawMonsterCard(int x1, int y1, int x2, int y2, const char* label, const MonsterInstance& mon);
	void DrawYesNo(const std::string& question, int cursor);

	// ---------- 補助 ----------
	int GetImage(const std::string& path);
	void DrawImageFit(int img, int x, int y, int size);
	std::string NameOf(const MonsterInstance& mon) const;
	std::string PictureOf(const MonsterInstance& mon) const;
	int SX(int x) const;
	int SY(int y) const;

	static const int BASE_W = 640;
	static const int BASE_H = 480;

	const MonsterData* data_ = nullptr;
	MonsterParty* party_ = nullptr;
	MonsterBox* box_ = nullptr;
	std::function<bool(void)> saveFunc_;
	const ItemData* items_ = nullptr;

	Mode mode_ = Mode::TOP;
	Mode returnMode_ = Mode::TOP;
	int topCursor_ = 0;
	int pickPage_ = 0;					// 0＝てもち、1〜＝ボックス
	int pickCursor_ = 0;
	std::vector<PickEntry> pickList_;
	PickEntry offer_;					// だした モンスターの 場所
	int confirmCursor_ = 1;				// 0:はい 1:いいえ
	int reviewCursor_ = 0;
	bool magicPicking_ = false;			// マジカルこうかんの まえの えらび中
	std::string code_;					// あいことば
	std::string pendingCode_;			// あいことば入力から もどってきたら はじめる
	bool hasPendingCode_ = false;
	int frame_ = 0;

	std::unique_ptr<NetTrade> trade_;	// 通信中だけ ある
	MonsterInstance received_{};		// うけとった モンスター（結果の 画面用）
	std::string sentName_;				// おくった モンスターの なまえ
	std::string oppName_;
	bool saved_ = false;

	// ---------- 対戦 ----------
	std::unique_ptr<NetBattle> battleNet_;	// 対戦の 通信中だけ ある
	std::shared_ptr<BattleScene> battle_;	// たたかっている あいだ
	MonsterParty battleParty_;				// たたかう 3匹（レベル50の コピー）
	std::vector<int> teamPicks_;			// えらんだ じゅん（チームの 番号）
	int teamCursor_ = 0;
	bool battleCode_ = false;				// あいことば対戦か
	std::string pendingBattleCode_;
	bool hasPendingBattleCode_ = false;
	int battleResult_ = 0;					// 0＝かち 1＝まけ 2＝ひきわけ 3＝きれた
	std::string battleOppName_;
	int prevBgm_ = -1;						// 対戦の まえの BGM（おわったら もどす）

	std::vector<std::string> msg_;
	std::unordered_map<std::string, int> images_;
};
