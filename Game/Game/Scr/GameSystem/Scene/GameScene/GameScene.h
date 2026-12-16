#pragma once

#include <array>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "../SceneBase.h"
#include "../../Object/Monster/MonsterData.h"
#include "../../Object/Monster/MonsterParty.h"
#include "../../Object/Item/ItemData.h"
#include "../../Object/Item/Inventory.h"
#include "../../Object/Monster/Monsterbox.h"
#include "../../Object/Monster/MonsterDex.h"
#include "../../Object/Monster/MonsterDaycare.h"
#include "../MapFade/MapFade.h"
#include "../../Object/Stage/FieldSound.h"
#include "../../Object/Palace/PalaceData.h"
#include "../../Object/Shop/ShopData.h"
#include "../../Object/NPC/TrainerData.h"
#include "../../Flag/GameFlags.h"
#include "../../Event/EventData.h"
#include "../../Object/DebugStory/DebugStoryData.h"

class Player;
class BattleScene;

// トレーナーの画像（向きごとに、立ち絵＋歩きのコマを持つ）
//   frames[向き] … 向きは TrainerDir の順（UP,DOWN,LEFT,RIGHT）。先頭のコマが立ち絵。
struct TrainerSprite
{
	std::array<std::vector<int>, 4> frames;
	std::array<bool, 4> mirror{};		// true の向きは、左右反転して描く（左向きは右向きの画像を反転して使う）
};

// ストーリーで マップに 出てくる 人（台本の @actor で 出して @walk・@approach・@leave で うごかす）
//   台本が おわると きえる。うごいている あいだは 台本が とまる（NovelScene::SetFieldTick）
struct StoryActor
{
	std::string id;						// 台本で よぶ 名前（@actor の 1つめ）
	std::string image;					// 絵の 指定（Trainer.csv と おなじ 書き方）
	int tileX = 0;						// いる マス（あるいて いる ときは 行き先の マス）
	int tileY = 0;
	TrainerDir dir = TrainerDir::DOWN;	// むき
	std::vector<std::pair<int, int>> path;	// これから あるく マス（先頭から じゅんに）
	size_t pathIndex = 0;
	bool moving = false;				// 1マス あるいている とちゅう
	int walked = 0;						// その マスで あるいた ピクセル
	int animPixels = 0;					// あるきの アニメ用（あるいた ぶんだけ ふえる）
	bool removeWhenDone = false;		// あるき おわったら きえる（@leave）
	std::string emote;					// 頭の 上の ふきだし（! ? … ♪ など）
	int emoteTimer = 0;
};

class GameScene : public SceneBase
{
public:

	GameScene(void);				// コンストラクタ
	~GameScene(void) override;		// デストラクタ

public:

	void Init(void)		override;	// 初期化
	void Load(void)		override;	// 読み込み
	void LoadEnd(void)	override;	// 読み込み後の処理
	void Update(void)	override;	// 更新
	void Draw(void)		override;	// 描画
	void Release(void)	override;	// 解放

public:

	// このスロットのセーブデータから始める（PushScene / ChangeScene の前に呼ぶ。呼ばなければ「はじめから」）
	void SetLoadSlot(int slot) { loadSlot_ = slot; }

	// そらをとぶ：ステージを かえて、その マスに 立つ（マップ画面から 呼ばれる）
	void FlyTo(int stageId, int tileX, int tileY);

private:

	// ---------- トレーナー ----------
	void StartTrainerEvent(const TrainerSpawn& spawn, int tileX, int tileY, int gap);	// 見つかった演出（！→歩いてくる）を始める
	void UpdateTrainerEvent(void);							// 見つかった演出の更新
	void FinishTrainerEvent(void);							// 演出が終わったので、トレーナー戦を始める
	bool IsSpawnHere(const TrainerSpawn& spawn, int stageId) const;	// いま その マップに 立っているか
	void GetTrainerTile(const TrainerSpawn& spawn, int& tileX, int& tileY) const;	// トレーナーが今立っているマス
	void StartTrainerBattle(const TrainerSpawn& spawn);		// トレーナー戦を始める
	std::string BuildRematchScript(int trainerId) const;
	std::string GetObjectiveText(void);					// つぎの もくてき（Objective.csv の 条件が あう 最初の 行）
	std::vector<std::pair<std::string, std::string>> objectives_;	// Objective.csv（条件, 文）
	bool objectivesLoaded_ = false;	// 倒したトレーナーに話しかけたときの「再戦する？ はい／いいえ」の台本
	bool CheckTrainerTalk(void);			// 隣のトレーナーに話しかけたら勝負（視線0のトレーナーはこれでしか始まらない）
	bool CheckTrainerSight(void);							// プレイヤーがトレーナーに見つかったか（見つかったら戦闘開始）
	void RebuildTrainerBlocks(void);						// トレーナーと、画像つきイベントが立っているマスを通行不可にする
	void DrawTrainers(void);								// マップ上のトレーナーを描く
	const TrainerSprite& GetTrainerSprite(const std::string& spec);	// 画像の指定から、向きごとの画像を読み込む（同じ指定はキャッシュを返す）

	// ---------- イベント（Data/CSVData/Event.csv） ----------
	bool CheckEvents(void);									// きっかけを満たしたイベントがあれば台本を始める（始めたらtrue）
	bool IsEventActive(const EventSpawn& e) const;			// 出現条件を満たしていて、まだ終わっていないか
	void RunEvent(const EventSpawn& e);						// イベントの台本を始める
	void DrawEvents(void);									// 画像つきイベントを描く

	bool SaveGame(void);						// セーブする（成功したらtrue）。保存先は currentSlot_（なければ空きスロット）
	bool SaveClearData(void);					// クリアしたあとの セーブ（手持ちを 回復して、自分の 部屋から 再開。GameClearScene が よぶ）
	bool LoadGame(int slot);					// 指定スロットのセーブデータを読み込む（成功したらtrue）
	void StartBattle(int monsterId, int level, const MonsterInstance* preset = nullptr);	// バトルシーンを積む
	void StartStory(const std::string& scriptPath, const std::string& scriptText = "");	// scriptText が空でなければ そちらを再生	// ストーリー（ノベルパート）を再生する
	void OpenShop(int shopId);					// ショップ画面を開く（Event.csv の台本欄「@shop:ID」）
	void OpenBox(void);							// ボックス画面を開く（Event.csv の台本欄「@box」）
	void CheckBattleResult(void);				// バトル終了後の結果を受け取って処理する
	void StartDefeat(void);						// 全滅演出を始める
	void UpdateDefeat(void);					// 全滅演出の更新
	void DrawDefeat(void) const;				// 全滅演出の描画
	void RecoverFromDefeat(void);				// 全回復して開始位置に戻す
	void HealParty(void);						// 手持ちを全回復する
	void DrawStageName(void) const;				// マップに入ったときの地名表示
	void RememberHealPoint(void);				// 今いる場所を「最後に回復した場所」にする（全滅したらここに戻る）
	void SyncTrainerFlags(void);				// 倒したトレーナーを、フラグ trainer_<ID>_won にも反映する（Event.csv の条件で使える）

private:

	// 全滅演出の進行
	enum class DefeatPhase
	{
		NONE,		// 演出なし
		FADE_OUT,	// 画面が暗くなる
		MESSAGE,	// 暗転中にメッセージ表示（Enterで次へ）
		FADE_IN,	// 画面が明るくなる
	};

	static const int DEFEAT_FADE_FRAMES = 30;	// 暗転・明転にかけるフレーム数

	int mainScreenId_ = 0;

	// セーブスロット
	int loadSlot_ = -1;			// 始めるときに読み込むスロット（-1 なら「はじめから」）
	int currentSlot_ = -1;		// 今のプレイの保存先スロット（-1 なら、最初のセーブで空きスロットを使う）
	int pendingRematchId_ = -1;		// 再戦で「はい」を選んだトレーナーのID（台本が終わったら勝負を始める。なければ -1）
	std::shared_ptr<MonsterInstance> debugEnemy_;	// デバッグ：「ためしに たたかう」の あいて（つぎの Update で 始める）

	// デバッグ：F7「ものがたり」（DebugStory.csv）
	struct DebugStoryBackup		// かえる まえの すすみ具合
	{
		GameFlags flags;
		std::set<int> defeated;
		MonsterParty party;
		Inventory inventory;
	};
	void OpenDebugStory(void);
	void KeepDebugStoryBackup(void);
	void ApplyDebugStory(int index, bool warp, bool matchLevel);
	void RefreshAfterDebugStory(void);	// フラグを かえた あと、人・とびら・イベントを 出しなおす
	DebugStoryData debugStory_;
	std::shared_ptr<DebugStoryBackup> debugStoryBackup_;
	int playFrames_ = 0;		// プレイ時間（フレーム数。60で割ると秒）

	Player* player_ = nullptr;

	MonsterData monsterData_;
	MonsterParty monsterParty_;

	ItemData itemData_;			// アイテムのマスターデータ
	Inventory inventory_;		// 所持アイテム（バッグ）
	MonsterBox monsterBox_;		// ボックス（預けているモンスター。セーブ対象）
	MonsterDex dex_;			// 図鑑（見つけた／つかまえた。セーブ対象）
	MonsterDaycare daycare_;	// あずかりや（セーブ対象）
	PalaceData palaceData_;		// パレス・大宮殿の定義（ロザリオは flags_ に入る）
	ShopData shopData_;			// ショップの品ぞろえ

	// 進行中のバトル（終了後に結果を読むため、PopSceneされても持っておく）
	std::shared_ptr<BattleScene> battle_;

	// トレーナー
	TrainerData trainerData_;						// トレーナーの定義と配置
	std::set<int> defeatedTrainers_;				// 倒したトレーナーのID
	int battleTrainerId_ = -1;						// 戦闘中のトレーナーのID（野生なら-1）
	int lastStageId_ = -1;							// 通行不可マスを設定したステージ
	std::map<std::string, TrainerSprite> trainerImages_;		// 画像の指定→向きごとの画像のキャッシュ
	std::map<int, TrainerDir> trainerFacing_;		// 話しかけられて プレイヤーのほうを向いたトレーナー（ID→向き）。マップを出ると元の向きに戻る
	TrainerDir GetTrainerFacing(const TrainerSpawn& spawn) const;
	TrainerDir GetTrainerSightDir(const TrainerSpawn& spawn) const;	// 視線の 向き（うごく トレーナーは いまの 向き）

	// うごく トレーナー（TrainerSpawn.csv の 7列目）。マップを でると もとの マスに もどる
	struct TrainerMove
	{
		int homeX = 0;					// もとの マス
		int homeY = 0;
		int fromX = 0;					// 歩きはじめの マス（歩いている あいだだけ）
		int fromY = 0;
		TrainerDir dir = TrainerDir::DOWN;	// いまの 向き（視線も この 向き）
		bool moving = false;			// 1マス 歩いている とちゅう
		int walked = 0;					// 歩いた ピクセル
		int wait = 0;					// つぎに うごくまでの フレーム
		bool back = false;				// WALK：もどる とちゅう
	};
	std::map<int, TrainerMove> trainerMoves_;		// トレーナーID → うごき
	void UpdateTrainerMoves(void);					// うごく トレーナーを すこし すすめる
	static const int TRAINER_MOVE_SPEED = 2;		// ふだん 歩く はやさ（1フレームの ピクセル）	// トレーナーの今の向き（見た目だけ。視線の判定は元の向きのまま）

	// トレーナーに見つかったときの演出
	enum class TrainerEventPhase
	{
		NONE,		// 演出なし
		ALERT,		// 頭の上に「！」が出る
		WALK,		// プレイヤーの前まで歩いてくる
	};

	static const int TRAINER_ALERT_FRAMES = 40;		// 「！」を出しておくフレーム数
	static const int TRAINER_WALK_SPEED = 3;		// 歩く速さ（1フレームあたりのピクセル）

	TrainerEventPhase trainerEventPhase_ = TrainerEventPhase::NONE;
	TrainerSpawn eventSpawn_{};						// 見つけたトレーナー
	int eventStartX_ = 0;							// 歩き始めるマス(X)
	int eventStartY_ = 0;							// 歩き始めるマス(Y)
	int eventGap_ = 0;								// 歩くマス数
	int eventWalked_ = 0;							// 歩いたピクセル数
	int eventTimer_ = 0;

	// 歩いて動いたトレーナーの立っているマス（トレーナーID → マス）
	std::map<int, std::pair<int, int>> trainerTileOverride_;

	// 所持金（トレーナーに勝つと増える）
	int money_ = 0;

	// 地名表示（マップに入ったとき）
	std::string stageName_;
	int stageNameTimer_ = 0;

	// 最後に回復した場所（全滅したらここに戻る）。stage が -1 なら、はじまりの位置
	int healStageId_ = -1;
	float healPosX_ = 0.0f;
	float healPosY_ = 0.0f;

	// ゲーム全体のフラグ（台本の $名前、Event.csv の条件、セーブ対象）
	GameFlags flags_;

	// マップ上のイベント
	EventData eventData_;
	std::set<int> autoFired_;			// このマップ訪問中に、もう動いた AUTO イベントのID
	std::map<int, TrainerDir> eventFacing_;	// 話しかけられて プレイヤーのほうを向いた人（イベントID→向き）。マップを出ると下向きに戻る
	int lastEventTileX_ = -1;			// 前回調べたときのプレイヤーのマス（TOUCH の判定用）
	int lastEventTileY_ = -1;
	float prevFramePosX_ = 0.0f;		// 前のフレームのプレイヤー位置（@stepback 用）
	float prevFramePosY_ = 0.0f;
	float stepBackPosX_ = 0.0f;			// 今のマスに入る直前にいた位置（@stepback で戻す先）
	float stepBackPosY_ = 0.0f;
	bool hasStepBack_ = false;

	// 台本から呼ばれる、フィールド側のコマンド（@stepback）。処理したら true
	bool OnStoryCommand(const std::string& name, const std::vector<std::string>& args);

	// ---------- ストーリーの 人（@actor・@walk・@walkto・@approach・@leave・@face・@emote・@remove） ----------
	bool StoryActorCommand(const std::string& name, const std::vector<std::string>& args);	// あつかったら true
	void UpdateStoryActors(void);					// 1フレームぶん うごかす（台本の あいだは NovelScene から 毎フレーム）
	bool IsStoryActorBusy(void) const;				// あるいている・ふきだしを 出している 人が いるか
	void DrawStoryActors(bool beforePlayer);		// プレイヤーより うしろ（上）の 人／まえ（下）の 人を 描く
	StoryActor* FindStoryActor(const std::string& id);
	bool IsActorTileFree(int tx, int ty, const StoryActor* self) const;	// 人が はいれる マスか（かべ・プレイヤー・ほかの 人）
	bool FindActorPath(int sx, int sy, int gx, int gy, bool adjacent, const StoryActor* self, std::vector<std::pair<int, int>>& out) const;
	bool FindNearTile(int distance, int& outX, int& outY) const;	// プレイヤーから distance マスくらい はなれた 入れる マス
	void GetPlayerTile(int& tx, int& ty) const;
	std::vector<StoryActor> storyActors_;
	std::string playerEmote_;						// プレイヤーの 頭の 上の ふきだし
	int playerEmoteTimer_ = 0;

	// 「はじめから」の開始位置（自分の家の2階）に置く
	void PlaceAtNewGameStart(void);

	// 「はじめから」：最初の Update で 主人公の 名前を きく
	bool askPlayerName_ = false;

	// 台本の バトルで 全滅したとき
	int storyEventId_ = -1;				// いま 始める 台本の イベント番号（イベントで なければ -1）
	std::set<int> retryWait_;			// 負けた 町の AUTO イベント。町を いちど 出るまで 始めない（出るたびに つかまって きたえに 行けなく ならないように）
	int retryWaitPlace_ = -1;			// その 町
	void OnStoryDefeat(int eventId);	// 台本の バトルで 全滅した：イベントを やりなおせるように して 全滅演出を 始める

	// 全滅演出
	DefeatPhase defeatPhase_ = DefeatPhase::NONE;
	int defeatTimer_ = 0;

	// ---------- マップの 移動（扉・階段・道路・そらをとぶ）。画面を おおう 演出は MapFade ----------
	enum class WarpPhase
	{
		NONE,		// ワープしていない
		FADE_OUT,	// 画面が 暗くなる（プレイヤーは 扉の 上で とまっている）
		FADE_IN,	// 行き先で 明るくなる
	};
	static const int WARP_MOVE_LOCK_FRAMES = 18;	// ついたあと、方向キーを おしっぱなしでも 止まっている フレーム数
	WarpPhase warpPhase_ = WarpPhase::NONE;
	int warpTimer_ = 0;
	int warpStageId_ = -1;
	float warpPosX_ = 0.0f;
	float warpPosY_ = 0.0f;
	FieldSound fieldSound_;						// あるく 音・マップ移動の 音
	MapFade::Kind warpKind_ = MapFade::Kind::SHORT;	// フェードの 種類
	int warpDirX_ = 0;							// 進む 向き（カーテンの 動く 向き）
	int warpDirY_ = 0;
	void StartWarp(int stageId, float x, float y, MapFade::Kind kind);	// フェードを 始める（おおわれた ところで とぶ）
	void UpdateWarp(void);						// フェードを すすめる
	void DrawWarpFade(void) const;				// フェードを 描く

	// ---------- はじめて おとずれた 町の 到着演出 ----------
	static const int ARRIVAL_FRAMES = 210;		// 出しておく フレーム数
	int arrivalTimer_ = 0;						// のこり（0 なら 出さない）
	std::string arrivalName_;					// 出す 地名
	void DrawArrival(void) const;

	// ---------- かぎの かかった 扉（中に 入れない 家） ----------
	bool CheckLockedDoor(void);					// 向いている 扉を 調べたら ひとこと 出す（出したら true）
	std::string BuildLockedDoorScript(int stageId, int tileX, int tileY) const;

	// ---------- 1歩 あるく たびの こと（まよけ・なつき度・タマゴ・あずかりや） ----------
	static const int FRIENDSHIP_STEPS = 128;		// この歩数ごとに てもちの なつき度が 1 あがる
	static constexpr const char* REPEL_FLAG = "repel_steps";	// まよけの おふだの のこり歩数（フラグに 入れて セーブする）
	int stepStageId_ = -1;						// さっき いた マス
	int stepTileX_ = -1;
	int stepTileY_ = -1;
	bool OnStep(void);							// 台本を 始めたら true
	int LeadLevel(void) const;					// 先頭の（タマゴでない）モンスターの レベル
	void SyncLegendFlags(void);					// でんせつの モンスターを つかまえて いるか（フラグ caught_図鑑番号）
	std::string BuildHatchScript(int partyIndex);	// タマゴを かえして、その 台本を 作る
	std::string BuildTradeEvoScript(void);			// こうかんで 進化する モンスターを いちど こうかんする 台本
	std::string BuildFriendshipScript(void) const;	// 先頭の 子の なつきぐあいを おしえてくれる 台本

	// ---------- なみのり ----------
	static const int BERRY_MINUTES = 30;			// きのみが また なるまでの プレイ時間（分）
	static const int SURF_MOVE_ID = 1001;		// なみのり（Tools/make_battle_ext.py の SURF_MOVE_ID と そろえる）
	bool IsActionReachable(int tileX, int tileY) const;	// 話しかけ・しらべる が とどくか（向いている ほうの すぐ前）
	void UpdateSurf(void);						// 足もとが 水なら なみのり中、陸なら おわり
	bool CheckSurfStart(void);					// 水の ほうを 向いて しらべたら「なみのりを つかいますか？」
	std::string SurfUserName(void) const;		// なみのりを おぼえている 手持ち（いなければ 空）
	void DrawSurfRide(void);					// なみのり中：プレイヤーの 下に のりもの（宝珠の いかだ）
};