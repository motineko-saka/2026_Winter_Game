#pragma once

#include <array>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>
#include "../SceneBase.h"
#include "../../Object/Monster/MonsterData.h"	
#include "../../Object/Monster/BallEffectData.h"
#include "../BattleTransition/BattleTransitionScene.h"

enum class ItemEffect;
enum class SoundID;

class MonsterParty;
class MonsterBox;
class MonsterDex;
class ItemData;
struct ItemMasterData;
class Inventory;
struct TrainerMasterData;
class BattleNetLink;

// 野生モンスターとの1対1バトルシーン
//
// 使い方（フィールド側）：
//   auto battle = std::make_shared<BattleScene>();
//   battle->Setup(&monsterData, &monsterParty, 野生の図鑑番号, レベル);
//   battle->SetItems(&itemData, &inventory);	// バッグを使うなら（省略するとバッグは空扱い）
//   SceneManager::GetInstance()->PushScene(battle);
//   ※終了後の結果は battle->GetResult() で取れる（PopScene後もshared_ptrを持っていれば）
class BattleScene : public SceneBase
{
public:

	// バトルの結果
	enum class Result
	{
		NONE,		// 戦闘中
		WIN,		// 勝った
		LOSE,		// 全滅した
		ESCAPED,	// 逃げた（開始できなかった場合も含む）
		CAUGHT,		// 捕まえた（野生モンスターは手持ちに加わっている）
	};

	BattleScene(void);				// コンストラクタ
	~BattleScene(void) override;	// デストラクタ

public:

	void Init(void)		override;	// 初期化
	void Load(void)		override;	// 読み込み
	void LoadEnd(void)	override;	// 読み込み後の処理
	void Update(void)	override;	// 更新
	void Draw(void)		override;	// 描画
	void Release(void)	override;	// 解放

public:

	// バトルの準備（PushScene の前に呼ぶ）
	void Setup(const MonsterData* data, MonsterParty* party, int wildMonsterId, int wildLevel);

	// 通信対戦の準備（Setup の代わりに使う。PushScene の前に呼ぶ）
	//   myParty … こちらの 3匹（レベル50に そろえた コピー。たいせんの あとは すてる）
	//   oppTeam … あいての 3匹（出す じゅん）
	//   link    … あいてとの 通信（NetBattle）。mySide／seed は サーバーが きめた 値（2人で そろえる）
	//   ・2人が おなじ たいせんを 同時に 計算する（おくるのは まいターンの コマンドだけ）
	//   ・経験値・道具・つかまえる・にげる は なし（にげる の かわりに こうさん）
	void SetupOnline(const MonsterData* data, MonsterParty* myParty, const std::vector<MonsterInstance>& oppTeam,
		const std::string& oppName, BattleNetLink* link, int mySide, int seed);
	bool IsOnline(void) const { return online_; }
	bool IsDraw(void) const { return netDraw_; }					// 通信対戦：ひきわけ（result は ESCAPED）
	bool IsDisconnected(void) const { return netDisconnected_; }	// 通信対戦：とちゅうで きれた・ずれた（result は ESCAPED）
	// 野生の あいてを この 個体に する（デバッグの「ためしに たたかう」。Setup の あと、PushScene の前に呼ぶ）
	void SetWildInstance(const MonsterInstance& mon) { wildPreset_ = mon; hasWildPreset_ = true; }

	Result GetResult(void) const { return result_; }

	// バッグ（アイテム）を使えるようにする（PushScene の前に呼ぶ）
	void SetItems(const ItemData* items, Inventory* inventory);

	// 手持ちが満員のときに、捕まえたモンスターを送るボックス（PushScene の前に呼ぶ）
	//   渡さない（nullptr）と、手持ちが満員のときは捕まえられない
	void SetBox(MonsterBox* box) { box_ = box; }

	// 図鑑（相手を見たら「見つけた」、捕まえたら「つかまえた」にする。PushScene の前に呼ぶ。省略可）
	void SetDex(MonsterDex* dex) { dex_ = dex; }

	// トレーナー戦の準備（PushScene の前に呼ぶ。Setup の代わりに使う）
	//   ・相手の手持ちが順番に出てくる／ボールは使えない／逃げられない
	void SetupTrainer(const MonsterData* data, MonsterParty* party, const TrainerMasterData* trainer);

	// この たたかいの BGM（相手で かわる：野生・伝説・トレーナー・宮殿の 主など・四柱）
	SoundID GetBgm(void) const;

	// 戦闘画面の 最初に 入れる 演出（BattleTransitionScene::Start が 呼ぶ）
	void SetIntro(BattleIntro intro) { intro_ = intro; introFrame_ = 0; }

	// 勝ったときにもらえる賞金（トレーナー戦のみ。WINのあとに読む）
	int GetPrize(void) const { return prize_; }

	// モンスターを出すときのボールの種類（BallEffect.csv の id）。PushScene の前に呼ぶ
	//   MonsterInstance にボールIDを持たせたら、GetBallId の中身をそちらに差し替える
	//   ボールを投げて捕まえるときは、BallEffect.csv の id に「そのボールのアイテムID」を書いた行の演出になる
	//   （無ければここで決めたボール、それも無ければ仮のボール）
	void SetBall(int playerBallId, int enemyBallId = 12) { playerBallId_ = playerBallId; enemyBallId_ = enemyBallId; }

	// ボールを投げるプレイヤーのスプライトシート（任意。PushScene の前に呼ぶ）
	//   投げるモーションを frames コマ並べた画像。未設定ならプレイヤーは描かない
	void SetPlayerSprite(const std::string& path, int frames, int columns, int frameW, int frameH);

	// 投げモーションが1枚ずつ別の画像のとき（任意。順番に再生される）
	void SetPlayerImages(const std::vector<std::string>& paths) { playerImagePaths_ = paths; }

private:

	// ---------- 内部で使う型 ----------

	enum class Phase
	{
		MESSAGE,		// メッセージ表示中（Enterで次へ）
		COMMAND,		// たたかう／いれかえ／にげる
		MOVE_SELECT,	// 技選択
		PARTY_SELECT,	// 交代先選択
		LEARN_SELECT,	// 技を忘れて新しい技を覚えるか選ぶ
		BAG,			// バッグ（使うアイテムを選ぶ）
		ITEM_TARGET,	// アイテムを使う手持ちを選ぶ
		EVOLVING,		// 進化演出中（BACKでキャンセルできる）
		EVOLVE_SELECT,	// 進化先を選ぶ（分岐進化）
		NICKNAME_ASK,	// つかまえた モンスターに ニックネームを つけるか（はい／いいえ）
		NICKNAME_WAIT,	// ニックネームの 入力画面が とじるのを まつ
		SHIFT_ASK,		// トレーナーが つぎを 出す まえに「いれかえますか？」（オプションが いれかえ のとき）
		NET_WAIT,		// 通信対戦：あいての コマンド・交代を まっている
		NET_SURRENDER,	// 通信対戦：「こうさんしますか？」
		END,			// 終了（Enterでシーンを閉じる）
	};

	enum class ActionType
	{
		MOVE,
		SWITCH,
		RUN,
		ITEM,
	};

	// 戦闘中だけ持つ情報（ランク補正など）
	struct Combatant
	{
		MonsterInstance* mon = nullptr;
		const MonsterMasterData* master = nullptr;
		int atkRank = 0;		// -6〜+6
		int defRank = 0;		// -6〜+6
		int spdRank = 0;		// -6〜+6（素早さ）
		int spAtkRank = 0;		// -6〜+6（特攻）
		int spDefRank = 0;		// -6〜+6（特防）
		int sleepTurns = 0;		// 睡眠の残りターン（戦闘中のみ）
		int dreamTurns = 0;		// ゆめの残りターン（戦闘中のみ）
		// ---- バトルの ついか要素（出ている あいだだけ。交代すると もとに もどる） ----
		bool acted = false;		// このターン もう 行動したか（ひるみの 判定）
		bool flinch = false;	// ひるんだ（このターン うごけない）
		bool protecting = false;	// まもりのかまえ 中（このターン）
		bool usedProtect = false;	// このターン まもりのかまえを つかった
		int protectChain = 0;	// つづけて まもりのかまえを せいこう させた 回数
		bool recharge = false;	// つぎの ターンは はんどうで うごけない
		int bindTurns = 0;		// しめつけの のこりターン
		int turnsOut = 0;		// 出てから すぎた ターン数（FAKE_OUT）
		int accRank = 0;		// -6〜+6（めいちゅう）
		int evaRank = 0;		// -6〜+6（かいひ）
		int chargeSlot = -1;	// ため技を ためている 技スロット（-1 なら ためていない）
		int hideKind = 0;		// ため技で かくれている（1=そら 2=ちちゅう 3=すいちゅう 4=かげ）
		bool releasing = false;	// ためた 技を この行動で 出す
		int subHp = 0;			// みがわりの のこりHP（0 なら いない）
		int choiceSlot = -1;	// 「いちずな〜」の 持ち物で きまった 技スロット
		float dispHp = 0.0f;	// HPバーの表示用（なめらかに減らす）
		int image = -1;			// 表示する画像ハンドル（敵＝正面、味方＝背面）
	};

	// 場の かたがわ（交代しても のこる）：壁と 設置技
	struct FieldSide
	{
		int reflect = 0;		// ぶつりの 壁の のこりターン
		int lightScreen = 0;	// とくしゅの 壁の のこりターン
		int spikes = 0;			// いばら（0〜3だん）
		bool toxicSpikes = false;	// どくの とげ
		bool stones = false;	// とがった ほうせき
	};

	// 相手の このターンの 行動
	struct EnemyAct
	{
		ActionType type = ActionType::MOVE;
		int arg = 0;			// 技スロット／出す 手持ちの 番号／アイテムID
	};

	// 進化の進行状況
	enum class EvolveState
	{
		NONE,		// 進化していない
		INTRO,		// 「おや…？」のメッセージ中
		SELECT,		// 進化先を選択中（分岐進化のとき）
		ANIM,		// 進化演出中（BACKでキャンセルできる）
		RESULT,		// 進化した／止まったのメッセージ中
	};

	// 進化待ちの個体
	struct EvolveEntry
	{
		MonsterInstance* mon = nullptr;
		int toId = 0;			// 進化先の図鑑番号（選ばれたもの）
		std::vector<int> candidates;	// 進化できる先の候補（2つ以上なら選ばせる）
	};

	// 技の演出の進行（前に出る → エフェクト → 食らう → 戻る）
	enum class MoveAnimStage
	{
		LUNGE,		// 技を使う側が、少し前に出る
		EFFECT,		// 技エフェクトの再生
		HIT,		// 技を受けた側が、赤く点滅して左右に揺れる
		RETURN,		// 技を使った側が、元の位置に戻る
	};

	// 再生中の技の演出
	struct MoveAnimPlay
	{
		bool active = false;
		MoveAnimStage stage = MoveAnimStage::LUNGE;
		const MoveAnimData* anim = nullptr;			// nullptrなら画像エフェクトなし
		const std::vector<int>* frames = nullptr;	// 分割済みの画像ハンドル
		int attacker = 0;		// 技を使った側（PLAYER / ENEMY）
		int side = 0;			// エフェクトを描く側（PLAYER / ENEMY）
		bool lunge = false;		// 前に出る演出をするか（攻撃技のみ）
		bool hit = false;		// 相手にダメージが入ったか（入ったら食らう演出をする）
		int timer = 0;			// 今のステージの経過フレーム
		int moveId = -1;		// 技の 音（エフェクトと いっしょに 鳴らす。鳴らしたら -1）
	};
	SoundID hitSe_ = static_cast<SoundID>(-1);	// NONE： あたった ときの 音（食らう 演出と いっしょに 鳴らす。鳴らしたら NONE）
	int hitSeWait_ = 0;			// 技の 演出が ない とき、技の 音から 少し おくらせる フレーム
	void PlayHitSe(void);

	// モンスターを出す演出の進行（投げる → バウンド → 開く → 出てくる）
	enum class SendOutStage
	{
		THROW,		// ボールが弧を描いて飛ぶ（プレイヤーは投げモーション）
		BOUNCE,		// 地面で何回かバウンドする
		OPEN,		// ボールが開いてエフェクトが出る
		EMERGE,		// モンスターが中央から光りながら大きくなって出てくる
	};

	struct SendOutPlay
	{
		bool active = false;
		SendOutStage stage = SendOutStage::THROW;
		int side = 0;
		int timer = 0;
		const BallEffectMaster* ball = nullptr;		// このボールの設定（CSV）
		int ballImg = -1;
		int openImg = -1;
		const std::vector<int>* effectFrames = nullptr;	// 開いたときのエフェクト（分割済み）
	};

	// 捕まえる演出の進行（投げる → 吸い込む → 落ちる → ゆれる → 成功／失敗）
	enum class CatchStage
	{
		THROW,		// ボールが手前から飛んでくる
		ABSORB,		// ボールが開いて、モンスターが光になって吸い込まれる
		DROP,		// ボールが地面に落ちてバウンドする
		SHAKE,		// ボールがゆれる（回数は捕獲判定の結果）
		SUCCESS,	// 捕まえた：光と星が広がる
		FAIL,		// 出てきてしまった：ボールが開いてモンスターが出てくる
	};

	struct CatchPlay
	{
		bool active = false;		// 演出中
		bool hold = false;			// 捕まえたあと、ボールが地面に残っている
		CatchStage stage = CatchStage::THROW;
		int timer = 0;				// 今のステージの経過フレーム
		int shakes = 0;				// ゆれる回数（0〜3）
		bool caught = false;		// 捕まえられたか
		const BallEffectMaster* ball = nullptr;			// このボールの設定（CSV）
		int ballImg = -1;
		int openImg = -1;
		const std::vector<int>* openFrames = nullptr;	// 吸い込み・出てくるときのエフェクト（モンスターを出す演出と同じ）
		const std::vector<int>* catchFrames = nullptr;	// 捕まえたときの光
	};

	// 1ステップ＝1メッセージ分の処理
	using Step = std::function<void(void)>;

private:

	// ---------- 進行管理 ----------
	void Say(const std::string& text);		// メッセージを表示する（このステップはここで止まる）
	void Push(Step step);					// 今実行中のステップの直後に処理を差し込む
	void PushSay(const std::string& text);
	void PushFaint(int side);
	void RunNextStep(void);					// 次のステップを実行（メッセージが出るまで進める）
	void StartMessages(void);				// MESSAGEフェーズに入って最初のステップを実行
	void Finish(void);						// ステップが尽きたとき、次のフェーズを決める

	// ---------- ターン処理 ----------
	void BeginTurn(ActionType type, int arg);
	int ChooseEnemyMove(void);				// -1ならわるあがき
	int GetPriority(int side, int slot) const;
	void ExecMove(int atk, int slot);		// 行動前の状態異常チェック → ExecMoveBody
	void ExecMoveBody(int atk, int slot);	// 技を出す（PP消費・命中・ダメージ・追加効果）
	int EffectiveSpeed(int side) const;		// 素早さ（ランク補正・まひ込み）
	int ScoreEnemyMove(int slot) const;		// トレーナーAI用：技の良さを点数にする
	bool CanCatch(std::string& reason) const;	// 今ボールを投げられるか（だめなら理由が入る）
	void TryCatch(int itemId, double ballRate, const std::string& ballName, bool sure = false);	// ボールを投げて捕獲判定をする
	void UseItem(int itemId, int partyIndex);	// アイテムを使う（ターンの中で実行される）
	void RefreshBagList(void);				// バッグに出す（戦闘中に使える）アイテムの一覧を作り直す（bagForCatch_ に合わせる）
	void ApplyEffect(int atk, const MoveData& move, int dealt);
	void ChangeRank(int side, bool isAttack, int delta);
	enum class RankStat { ATTACK, DEFENSE, SPEED, SP_ATTACK, SP_DEFENSE, ACCURACY, EVASION };
	float HeldStatMul(int side, RankStat stat) const;	// 持ち物による能力の倍率（なければ1.0）
	const ItemMasterData* HeldItemOf(const MonsterInstance* mon) const;	// 持たせている道具（なければnullptr）
	void EndOfTurnHeld(int side);			// ターンの終わりの持ち物の効果（回復）
	void TryHeldCure(int side);				// 状態異常になったとき、持ち物で治す
	void ChangeStatRank(int side, RankStat stat, int delta, bool byFoe = false);	// byFoe＝相手の 技・とくせいで さげられた（おじょうさまのほこり で ふせぐ）

	// ---------- バトルの ついか要素（とくせい・天気・ひるみ など） ----------
	static const int SLOT_RECHARGE = -2;	// はんどうで うごけない ターン（ExecMove の slot）

	// ---------- 壁・設置技・みがわり・ため技 ----------
	std::array<FieldSide, 2> field_{};
	std::array<int, 2> subImg_{ { -1, -1 } };
	int turn_ = 0;									// 何ターンめか（条件つきの 宝珠）
	void EnterHazards(int side);					// 出てきたとき 設置技を ふむ
	void OnEnterAbility(int side);					// 出てきたときの とくせい
	void EndOfTurnWalls(int side);					// 壁の のこりターン
	bool StartCharge(int atk, const MoveData& move, int slot);	// ため始めたら true（このターンは ここまで）
	bool IsGrounded(int side) const;				// じめんに ついているか（かぜタイプ・ふわふわ は ういている）
	bool HasHeld(int side, ItemEffect effect) const;
	int HeldValue(int side, ItemEffect effect) const;	// その 効果の 持ち物を もっていれば 効果値（なければ 0）
	void CheckBerry(int side);						// きのみを 食べるか しらべる
	void ConsumeHeld(int side) { side_[side].mon->heldItemId = 0; }
	int MovePower(int side, const MoveData& move) const;	// 技の いりょく（なつき度で かわる 技を ふくむ）
	double BallRate(const ItemMasterData& item) const;		// 宝珠の つかまえやすさ（条件つきの 宝珠を ふくむ）
	static bool IsDarkPlace(void);					// どうくつ・いせき・やしき など

	// ---------- 相手トレーナーの 交代・道具 ----------
	std::vector<int> enemyItems_;					// のこりの 道具
	int enemySwitchWait_ = 0;						// 交代した あと しばらく 交代しない
	int plannedEnemy_ = -1;							// つぎに 出す 手持ち（いれかえますか？ で 言った もの）
	EnemyAct ChooseEnemyAction(void);
	int ChooseEnemyItem(void) const;				// つかう 道具（なければ 0）
	int ChooseEnemySwitch(void);					// 交代で 出す 手持ち（しないなら -1）
	float MatchScore(const MonsterInstance& me) const;	// 自分の モンスターとの 相性の よさ（大きいほど 有利）
	int NextEnemyIndex(void) const;					// つぎに 出す 手持ち（いなければ -1）
	void EnemySwitch(int index);
	void EnemyUseItem(int itemId);

	// ---------- 色違い・鳴き声 ----------
	std::array<int, 2> shinyTimer_{ { -1, -1 } };	// 色違いの きらめき（-1 なら 出していない）
	static const int SHINY_FRAMES = 70;
	bool wildCried_ = false;
	void PlayAppear(int side);						// すがたを 見せた とき：鳴き声と 色違いの きらめき
	void DrawShiny(void) const;
	int moneyBonus_ = 0;							// 賞金が ふえる わりあい（%）
	const AbilityData* AbilityOf(int side) const;					// 出ている モンスターの とくせい
	bool HasAbility(int side, AbilityEffect effect) const;
	std::string AbilityTag(int side) const;							// 「○○の △△！」
	void OnEnterField(int side);									// 出てきたとき（いあつ・天気）
	void SetWeather(Weather weather, int turns, bool announce);		// 天気を かえる（turns<0 なら ずっと）
	static std::string WeatherStartText(Weather weather);
	static std::string WeatherNowText(Weather weather);
	void EndOfTurnField(void);										// ターンの おわり（天気・とくせい・しめつけ）
	void EndOfTurnWeatherDamage(int side);
	void EndOfTurnAbility(int side);
	void EndOfTurnBind(int side);
	void EndOfTurnWeatherCount(void);
	float WeatherMoveMul(ElementType type) const;
	int CalcMoveDamage(int atk, const MoveData& move, float eff, bool& crit);	// 1かいぶんの ダメージ（ダメージ計算の 本体）
	void DrawWeather(void) const;
	void LoadStageWeather(void);									// BattleWeather.csv（マップごとの はじめの 天気）
	// 状態異常にする（すでに何かなっている・タイプで防げるときは失敗。showFail=失敗メッセージを出すか）
	bool InflictAilment(int side, StatusAilment ailment, bool showFail);
	void EndOfTurnDamage(int side);
	void OnFaint(int side);
	bool CreateEnemy(void);					// 相手のモンスターを作る（野生なら1匹、トレーナーなら手持ち全部）
	bool HasNextEnemy(void) const;			// トレーナーの手持ちに、次に出せるモンスターがいるか
	void SendNextEnemy(void);				// トレーナーが次のモンスターを出す
	void OnTrainerDefeated(void);			// トレーナーに勝ったときのメッセージと賞金
	void GainPartyExp(int amount, const std::array<int, STAT_COUNT>& evs);	// 手持ち全員に経験値を配る（参加した個体は満額、それ以外は2/3）。参加した個体は 努力値も もらう
	void GainMonsterExp(int partyIndex, int amount);	// 手持ち1匹に経験値を与える
	void CheckEvolution(MonsterInstance& mon, int level);	// レベルアップ後に進化できるか調べて、できれば待ち行列へ
	bool StartNextEvolve(void);				// 待ち行列から、始められる進化を探して始める（なければfalse）
	bool StartEvolve(void);					// 待ち行列の先頭の進化を始める（始められなければfalse）
	void ApplyEvolution(MonsterInstance& mon, int toId);	// 種族・HP・名前などを進化後に書き換える
	void BeginEvolveAnim(void);				// 進化演出を始める
	void CancelEvolve(void);				// 進化をキャンセルする
	void LearnEvolutionMoves(MonsterInstance& mon);	// 進化後の種族がそのレベルで覚える技を習得させる
	void SwitchPlayer(int partyIndex);
	void MarkParticipant(int partyIndex);	// 今の相手との戦いに出たことを記録する
	void ResetParticipants(void);			// 相手が変わったので記録をリセット（今場に出ている個体だけ参加扱い）
	void SetCombatant(int side, MonsterInstance* mon);

	// ---------- 入力 ----------
	void UpdateCommand(void);
	void UpdateMoveSelect(void);
	void UpdatePartySelect(void);
	void UpdateLearnSelect(void);
	void BeginLearnPrompt(void);
	void AskShift(void);				// いれかえ ルール：トレーナーが つぎを 出す まえに きく
	void UpdateShiftAsk(void);
	void DrawShiftAsk(void) const;		// 技を おぼえる 画面を その場で ひらく（レベルアップの メッセージの すぐあと）
	void UpdateBag(void);
	void UpdateItemTarget(void);
	void UpdateEvolve(void);
	void UpdateEvolveSelect(void);
	void MoveCursor(int count);
	bool HasUsableMove(void) const;
	void UpdateHpBars(void);

	// ---------- 描画 ----------
	void DrawStatusBox(int side, int x, int y) const;
	void DrawHpBar(int x, int y, int w, int h, float ratio) const;
	void DrawMessageBox(const std::string& text) const;
	void DrawCommandMenu(void) const;
	void DrawMoveMenu(void) const;
	void DrawPartyMenu(void) const;
	void DrawLearnMenu(void) const;
	void DrawBagMenu(void) const;
	void DrawEvolve(void) const;
	void DrawMonsterImage(int side, int cx, int bottomY, int size) const;
	void DrawImageFit(int img, int cx, int bottomY, int size) const;	// 画像ハンドルを指定して描く
	void StartMoveAnim(const MoveData& move, int atk);	// 技のエフェクトを始める
	void UpdateMoveAnim(void);							// エフェクトの更新
	void DrawMoveAnim(void) const;						// エフェクトの描画
	int MoveAnimStageFrames(void) const;				// 今の演出ステージの長さ（0なら飛ばす）
	void GetMonsterAnimOffset(int side, int& ox, int& oy, bool& red) const;	// モンスター画像のずれ（前に出る・揺れる）と赤点滅
	const std::vector<int>* LoadAnimFrames(const MoveAnimData& anim);	// シートを分割して読み込む（キャッシュあり）

	// ---------- モンスターを出す演出 ----------
	void StartSendOut(int side);				// ボールを投げて出す演出を始める（出るまでモンスターは隠れる）
	void UpdateSendOut(void);
	void DrawSendOut(void) const;
	void DrawBallSprite(int x, int y, int size, double angle, int alpha, int img) const;
	void DrawThrower(void) const;				// ボールを投げるプレイヤー
	int SendOutStageFrames(void) const;			// 今のステージの長さ
	int GetBallId(int side) const;	// 出す ときの 宝珠（プレイヤーは その モンスターを つかまえた 宝珠。きろくが なければ こはく）
	void GetMonsterLayout(int side, int& cx, int& bottomY, int& size) const;	// モンスター画像の配置（DrawとDrawSendOutで共通）
	const std::vector<int>* LoadBallFrames(const BallEffectMaster& ball);	// エフェクトのシートを分割して読み込む（キャッシュあり）

	// ---------- 捕まえる演出 ----------
	void StartCatch(int itemId, int shakes, bool caught);	// ボールを投げて捕まえる演出を始める（終わるまでEnterは効かない）
	void UpdateCatch(void);
	void DrawCatch(void) const;
	int CatchStageFrames(void) const;						// 今のステージの長さ
	void DrawOpenEffect(int x, int y, int timer, float t, int size, const std::vector<int>* frames, const BallEffectMaster& ball) const;	// ボールが開いたときのエフェクト
	void DrawCatchSparkle(int x, int y, float t, const BallEffectMaster& ball) const;	// 捕まえたときの簡易エフェクト（星と光の輪）
	const BallEffectMaster* GetCatchBall(int itemId) const;	// 投げるボールの設定を決める
	const std::vector<int>* LoadCatchFrames(const BallEffectMaster& ball);	// 捕まえたときの光のシートを読み込む（キャッシュあり）

	// ---------- 補助 ----------
	int LoadMonsterImage(const std::string& path);	// パスから画像を読み込む（同じパスはキャッシュを返す）

	// ---------- 背景 ----------
	// いまいるマップ（StageManager の今のステージ）に合わせて、BattleBackground.csv の画像を使う
	int bgHandle_ = -1;			// 背景画像（images_ のキャッシュに入るので、ここでは消さない）
	bool bgLoaded_ = false;		// 背景を もう読んだか（最初の Draw で読む）
	void LoadBackground(void);
	int LoadTrainerPortrait(const std::string& spec);	// Trainer.csv の画像指定から、トレーナーの立ち絵（下向き・立ち）を1枚読み込む
	void DrawTrainerPortrait(void) const;					// トレーナーの立ち絵を、相手モンスターの位置に描く
	std::string Name(int side) const;
	int Rand(int lo, int hi);				// lo〜hi（両端を含む）
	int SX(int x) const { return x * screenW_ / BASE_W; }	// 640x480基準のX座標を実画面に合わせる
	int SY(int y) const { return y * screenH_ / BASE_H; }	// 640x480基準のY座標を実画面に合わせる

private:

	static const int PLAYER = 0;
	static const int ENEMY = 1;

	static const int EVOLVE_FRAMES = 240;	// 進化演出の長さ（60fpsで約4秒）
	static const int MOVE_LUNGE_FRAMES = 10;	// 技を出す前に前へ出る（戻る）フレーム数
	static const int MOVE_HIT_FRAMES = 30;		// 技を食らったときの点滅・揺れのフレーム数
	static const int SENDOUT_THROW_FRAMES = 40;		// ボールが飛ぶ長さ
	static const int SENDOUT_BOUNCE_FRAMES = 14;	// 1バウンドの長さ
	static const int SENDOUT_EMERGE_FRAMES = 24;	// モンスターが出てくる長さ
	static const int SENDOUT_OPEN_MIN_FRAMES = 20;	// ボールが開く演出の最低の長さ
	static const int CATCH_THROW_FRAMES = 36;			// 捕まえる：ボールが飛ぶ長さ
	static const int CATCH_ABSORB_MIN_FRAMES = 40;		// 捕まえる：吸い込む長さ（エフェクトが長ければそちらに合わせる）
	static const int CATCH_DROP_FRAMES = 30;			// 捕まえる：ボールが落ちてバウンドする長さ
	static const int CATCH_FALL_FRAMES = 16;			// 　うち、落ちるまでの長さ
	static const int CATCH_SHAKE_WAIT_FRAMES = 20;		// 捕まえる：落ちてから、ゆれはじめるまでの間
	static const int CATCH_SHAKE_FRAMES = 32;			// 捕まえる：1回ゆれる長さ
	static const int CATCH_SHAKE_END_FRAMES = 16;		// 捕まえる：最後にゆれてから、結果が出るまでの間
	static const int CATCH_SUCCESS_MIN_FRAMES = 60;		// 捕まえる：成功の光の長さ
	static const int CATCH_FAIL_MIN_FRAMES = 40;		// 捕まえる：失敗してモンスターが出てくる長さ
	static constexpr const char* BALL_EFFECT_CSV = "Data/CSVData/BallEffect.csv";	// ボール演出の外部ファイル

	// レイアウトの設計基準サイズ（この値を基準に実画面へ拡縮する）
	static const int BASE_W = 640;
	static const int BASE_H = 480;
	int screenW_ = BASE_W;			// 実際の画面サイズ（Drawの頭で更新）
	int screenH_ = BASE_H;

	// 外部から渡されるもの
	const MonsterData* data_ = nullptr;
	MonsterParty* party_ = nullptr;
	int wildId_ = 0;
	MonsterInstance wildPreset_{};		// SetWildInstance で わたされた あいて
	bool hasWildPreset_ = false;
	int wildLevel_ = 1;

	// 戦闘の状態
	MonsterDex* dex_ = nullptr;		// 図鑑（なくてもよい）
	MonsterInstance enemy_{};
	std::array<Combatant, 2> side_{};
	int activeIndex_ = 0;			// 場に出ている手持ちの番号
	MoveData struggle_{};			// わるあがき（PPが尽きたとき）
	Phase phase_ = Phase::MESSAGE;
	Result result_ = Result::NONE;
	int runAttempts_ = 0;
	Weather weather_ = Weather::NONE;	// 天気
	int weatherTurns_ = 0;				// 天気の のこりターン（-1 なら ずっと）
	int weatherFrame_ = 0;				// 天気の 演出の フレーム
	const ItemData* items_ = nullptr;	// アイテムのマスターデータ（外部から渡される）
	Inventory* inventory_ = nullptr;	// 所持アイテム（外部から渡される）
	MonsterBox* box_ = nullptr;			// 捕まえたモンスターの送り先（手持ちが満員のとき。外部から渡される）
	std::vector<int> bagList_;			// バッグに表示するアイテムID（戦闘中に使えるものだけ）
	bool bagForCatch_ = false;			// true＝「捕獲」から開いた（ボールだけ） / false＝「アイテム」から開いた（ボール以外）
	std::vector<int> bagPockets_;		// 「アイテム」の バッグに 出す ポケット（BagPocket。つかえる どうぐが ある ものだけ）
	int bagPocketIndex_ = 0;			// いま 見ている ポケット（bagPockets_ の 番号）
	int usingItemId_ = 0;				// 使おうとしているアイテム（対象選択中）
	int itemTarget_ = 0;				// アイテムを使う手持ちの番号

	// トレーナー戦（野生のときは trainer_ が nullptr）
	const TrainerMasterData* trainer_ = nullptr;
	std::vector<MonsterInstance> enemyParty_;	// トレーナーの手持ち
	int enemyIndex_ = 0;						// 今出ている手持ちの番号
	int prize_ = 0;								// もらった賞金
	int trainerImg_ = -1;							// トレーナーの立ち絵（画像ハンドル。images_ が持つので Release で消える）
	bool showTrainer_ = false;						// 立ち絵を表示中か（戦闘の最初と、勝ったあと）

	// メッセージ進行
	std::string msg_;
	bool said_ = false;
	// つかまえた モンスターの ニックネーム
	int nicknameCursor_ = 0;		// 0=はい 1=いいえ
	int shiftCursor_ = 0;			// いれかえますか？ 0=はい 1=いいえ
	bool shiftSelect_ = false;		// いれかえ ルールで 出す モンスターを えらんでいる
	bool nicknameDone_ = false;		// 入力画面が とじた
	void AskNickname(void);			// 「ニックネームを つけますか？」
	void UpdateNicknameAsk(void);
	void UpdateNicknameWait(void);
	void DrawNicknameAsk(void) const;
	void StoreCaughtMonster(void);	// 手持ちか ボックスに 入れる（名前が きまってから）

	// 戦闘に 入る 演出の 後半（おおいを 外す）。BattleTransitionScene::Start が 設定する
	BattleIntro intro_ = BattleIntro::NONE;
	int introFrame_ = 0;

	float msgShown_ = 0.0f;			// msg_ のうち表示ずみの バイト数（1文字ずつ出す。オプションの「文字の はやさ」）
	bool IsMessageTyping(void) const { return msgShown_ < static_cast<float>(msg_.size()); }
	void UpdateMessageTyping(void);		// 1フレームぶん 文字を すすめる
	std::string ShownMessage(void) const;	// 表示ずみの ぶぶん
	std::deque<Step> steps_;
	size_t insertIdx_ = 0;
	bool needSwitch_ = false;		// ひんしになったので交代先を選ばせる
	std::deque<int> learnQueue_;	// 覚えたいが枠が埋まっている技
	std::deque<MonsterInstance*> learnMons_;	// learnQueue_ と同じ順：その技を覚えたいモンスター
	std::vector<bool> participated_;	// 今の相手モンスターとの戦いに出た手持ち（手持ちの番号で参照）

	// 進化
	std::deque<EvolveEntry> evolveQueue_;			// 進化待ち（戦闘後に順番に処理する）
	EvolveState evolveState_ = EvolveState::NONE;
	bool evolveBegun_ = false;						// 戦闘終了後の進化の処理に入ったか
	EvolveEntry evolveCur_{};						// 今進化させようとしている個体
	int evolveTimer_ = 0;							// 演出の経過フレーム
	int evolveFlip_ = 0;							// 次に画像を切り替えるまでのフレーム
	bool evolveShowNew_ = false;					// 演出中、進化後の画像を出しているか
	bool evolved_ = false;							// 進化が確定したか（結果表示用）
	int evolveOldImg_ = -1;							// 進化前の正面画像
	int evolveNewImg_ = -1;							// 進化後の正面画像
	std::vector<int> evolveCandImgs_;				// 進化先候補の正面画像（選択画面のプレビュー用）

	int cursor_ = 0;

	// 技えらびの カーソルを モンスターごとに おぼえる（つぎの ターンは 前に えらんだ 技から）
	std::unordered_map<const MonsterInstance*, int> lastMoveCursor_;

	// 技を わすれさせる ときの 確認（「はい／いいえ」。連打で うっかり わすれない ように）
	bool learnConfirm_ = false;			// 確認の まどを 出している
	int learnConfirmCursor_ = 1;		// 0=はい 1=いいえ（いいえ から はじめる）
	int learnGuardFrames_ = 0;			// 技えらびが 出てから しばらくは 決定キーを うけつけない
	static const int LEARN_GUARD_FRAMES = 24;
	void DrawLearnConfirm(void) const;

	// 手持ちの 数（ボールの しるし）。たおれた モンスターは 灰色
	void DrawPartyBalls(int side, int rightX, int y) const;

	std::unordered_map<std::string, int> images_;	// パス→画像ハンドルのキャッシュ

	std::mt19937 rng_;

	// ---------- 通信対戦 ----------
	//   2人の ゲームが まったく おなじ 計算を する（ロックステップ）。
	//   らんすうは「どちらの がわの 行動か」で 3つに わけて、計算の じゅんばんが ちがっても おなじ 目が 出るように する
	enum class NetWait
	{
		NONE,
		COMMAND,	// あいての コマンド（このターンの 行動）
		REPLACE,	// あいての ひんし交代
	};
	bool online_ = false;
	BattleNetLink* link_ = nullptr;
	int mySide_ = 0;								// サーバーが きめた がわ（0 か 1）
	int netSeed_ = 0;
	std::array<std::mt19937, 3> netRng_;			// [0][1]＝がわごと（サーバーの 番号）、[2]＝どちらでも ない（すばやさの 同点）
	int actor_ = -1;								// いま 行動している がわ（PLAYER／ENEMY。-1＝どちらでも ない）
	std::shared_ptr<TrainerMasterData> netTrainer_;	// あいてを トレーナー あつかいに する（なまえだけ）
	std::vector<MonsterInstance> netOppTeam_;
	NetWait netWait_ = NetWait::NONE;
	ActionType myCmdType_ = ActionType::MOVE;
	int myCmdArg_ = 0;
	EnemyAct remoteAct_{};							// このターンの あいての 行動（ChooseEnemyAction が かえす）
	std::map<int, EnemyAct> remoteCmds_;			// ターン → あいての コマンド（さきに とどいた ぶん）
	std::map<int, int> remoteRepl_;					// ターン → あいての 交代先
	std::map<int, std::string> myHash_;				// ターン → じぶんの 計算けっか（ずれ チェック）
	std::map<int, std::string> remoteHash_;
	int myReplIdx_ = -1;							// じぶんの 交代先（きまったら あいてにも おくる）
	int replDoneTurn_ = -1;							// 交代を おえた ターン
	int hashSentTurn_ = -1;
	bool netDraw_ = false;
	bool netDisconnected_ = false;
	int surrenderCursor_ = 1;						// こうさん 0=はい 1=いいえ

	int Canon(int side) const { return (side == PLAYER) ? mySide_ : 1 - mySide_; }	// サーバーの がわ番号に なおす
	void PlayerAct(ActionType type, int arg);		// こちらの 行動を きめた（通信対戦なら あいてを まつ）
	void PumpNet(void);								// とどいた メッセージを よむ
	void UpdateNetWait(void);
	void UpdateNetSurrender(void);
	void DrawNetSurrender(void) const;
	void FinishOnline(void);						// ターンの おわり：ずれ チェック・かちまけ・ひんし交代
	void EnemyReplace(int index);					// あいてが ひんしの かわりを 出す
	void NetEndBattle(Result result, const std::string& text);	// とちゅうで おわる（こうさん・きれた・ずれ）
	void CheckHash(int turn);
	std::string NetStateHash(void) const;
	bool ValidRemoteAct(const EnemyAct& act) const;

	// モンスターを出す演出
	BallEffectData ballData_;
	BallEffectMaster defaultBall_{};				// CSVに無いときの仮のボール
	SendOutPlay sendOut_;
	std::array<bool, 2> hidden_{};					// 出てくるまでモンスターと情報枠を隠す
	int playerBallId_ = 12;		// モンスターを だす ときの 宝珠（BallEffect.csv の id＝こはくの宝珠）
	int enemyBallId_ = 12;
	std::unordered_map<int, std::vector<int>> ballFrames_;	// ボールID→エフェクトの画像ハンドル
	std::string playerSpritePath_;
	int playerSpriteFrames_ = 0;
	int playerSpriteColumns_ = 1;
	int playerSpriteW_ = 0;
	int playerSpriteH_ = 0;
	std::vector<std::string> playerImagePaths_;		// 1枚ずつ別画像で渡されたときのパス
	std::vector<int> playerSprite_;					// 投げモーションの画像ハンドル（シート分割でも個別画像でもここに入る）

	// 捕まえる演出
	CatchPlay catch_;
	std::unordered_map<int, std::vector<int>> catchFrames_;	// ボールID→捕まえたときの光の画像ハンドル

	MoveAnimPlay moveAnim_;

	// ---------- 能力変化・状態異常の 演出 ----------
	// 「こうげきが あがった！」「どくを あびた！」などの メッセージと いっしょに 1回 流す エフェクト
	//   （技の 追加効果・持ち物で かわった ときも 出る。おなじ エフェクトを 技で 流した 直後は 出さない）
	struct FxPlay
	{
		bool active = false;
		int side = 0;										// 出す 側（PLAYER / ENEMY）
		const MoveAnimData* anim = nullptr;
		const std::vector<int>* frames = nullptr;
		int timer = 0;
	};
	FxPlay fx_;
	int lastMoveAnimId_ = 0;								// さっきの 技で 流した エフェクトの ID
	void StartFx(int side, int animId, bool allowSameAsMove = false);
	void PushSayFx(const std::string& text, int side, int animId, SoundID se);	// メッセージと いっしょに エフェクトと 音を 流す
	void PushSaySe(const std::string& text, SoundID se);			// メッセージと いっしょに 音を 鳴らす
	void UpdateFx(void);
	void DrawFx(void) const;
	void GetFxCenter(int side, int& x, int& y) const;		// エフェクトを 出す モンスターの まんなか
	static int StatFxId(RankStat stat, bool up);			// 能力が あがった／さがった ときの エフェクト（MoveAnim.csv の ID）
	static int AilmentFxId(StatusAilment ailment);			// 状態異常に なった ときの エフェクト
	static SoundID AilmentSe(StatusAilment ailment);		// 状態異常の 音（なった とき・ダメージ・うごけない とき）
	static int AilmentAuraId(StatusAilment ailment);		// 状態異常の あいだ ついている エフェクト

	// 状態異常の あいだ モンスターに ついている エフェクト（くりかえし）と、体の 色
	std::array<const MoveAnimData*, 2> auraAnim_{};
	std::array<const std::vector<int>*, 2> auraFrames_{};
	std::array<int, 2> auraId_{};
	int auraTimer_ = 0;
	void UpdateAura(void);
	void DrawAura(int side) const;
	void AilmentTint(int side, int& r, int& g, int& b) const;	// 状態異常の 体の 色（255,255,255 なら そのまま）
	std::unordered_map<int, std::vector<int>> animFrames_;	// アニメID→分割した画像ハンドル
};