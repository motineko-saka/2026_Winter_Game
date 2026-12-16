#pragma once
#include "PlayerParam.h"
#include "../ObjectBase.h"
#include "../../../Common/Common.h"
#include "../../../Utility/Utility.h"

class Player : public ObjectBase
{
public:
	// コンストラクタ
	Player(void);

	// デストラクタ
	~Player(void) {};

	void Init(void) override;
	void Load(void) override;
	void LoadEnd(void) override;
	void Draw(void) override;
	void Release(void) override;

public:

	// ワールド座標の取得
	int GetWorldPosX() const { return Utility::Round(image_.pos.x); }
	int GetWorldPosY() const { return Utility::Round(image_.pos.y); }

	// ワールド座標の設定（セーブデータの読み込みなどで使う）
	void SetWorldPos(float x, float y) { image_.pos.x = x; image_.pos.y = y; }

	// 床の しかけで 流されるのを やめる（台本の @warp などで 場所を かえたとき）
	void StopForcedMove(void) { forceDx_ = 0; forceDy_ = 0; lastTileX_ = -1; lastTileY_ = -1; lastDirX_ = 0; lastDirY_ = 0; }

	// 床の しかけで 流されている とちゅうか
	bool IsForcedMoving(void) const { return forceDx_ != 0 || forceDy_ != 0; }

	// ダッシュ中か
	bool IsRunning(void) const { return isRun_; }

	// 段差を とびおりている とちゅうか
	bool IsJumping(void) const { return jumpFrame_ > 0; }

	// ---------- ワープ（扉・階段） ----------
	// ワープの マスに 乗ったら、すぐには とばずに「予約」する（GameScene が 暗転してから ApplyWarp を よぶ）
	//   予約が あれば true を かえして、行き先を 入れる（予約は 消える）
	bool TakePendingWarp(int& stageId, float& x, float& y);

	// 予約していた 行き先へ 移動する（ステージの 切りかえは 呼び出し側）
	void ApplyWarp(float x, float y);

	// ワープの あと、方向キーを いったん はなすまで（または frames フレーム たつまで）動かない
	//   階段を おりた とたんに 歩きだして、また 階段に もどって しまわない ように
	void LockMoveUntilRelease(int frames) { moveLockFrames_ = frames; }

	// 向いている マス（となりの マス）の ずれ。調べる ときに つかう
	void GetFacingStep(int& dx, int& dy) const;

	// その 向きを むく（台本の @face player など。dx・dy は -1/0/1）
	void FaceStep(int dx, int dy);

private:
	// 状態の関数
	static void StateNormal(ObjectBase& obj);

private:
	// 最後に向いていた向き（停止時の待機画像の選択に使う）
	enum Facing
	{
		FACING_DOWN,	// 正面（下）
		FACING_SIDE,	// 横（左右の反転は reverseFlg_ で管理）
		FACING_UP,		// 後ろ（上）
	};

	// 向きに応じた待機画像をセットする
	void SetIdleAnim(void);

private:
	// 移動状態の関数
	static void MoveStateIdle(ObjectBase& obj);
	static void MoveStateWalk(ObjectBase& obj);
	static void MoveStateRun(ObjectBase& obj);
	static void MoveStateUp(ObjectBase& obj);
	static void MoveStateDown(ObjectBase& obj);

private:
	// 移動関数(ベースから継承 毎ループ呼ばれる)
	void MoveController(void) override;
	void MoveEnd(void) override;

	// すべる床・矢印の 床（StageManager::GetFloorMove）。流されている あいだは true を かえし、キー入力を つかわない
	bool UpdateForcedMove(void);
	int forceDx_ = 0;					// 流されている 向き（0,0 なら 流されていない）
	int forceDy_ = 0;
	int lastTileX_ = -1;				// 前の フレームの マス（マスに 入った ことを 知る ため）
	int lastTileY_ = -1;
	int lastDirX_ = 0;					// 前の フレームに 進んだ 向き
	int lastDirY_ = 0;

	// 段差の ジャンプ
	bool TryStartLedgeJump(int dx, int dy);		// 進めなかった 向きに 段差が あれば とぶ
	int jumpFrame_ = 0;					// のこりフレーム（0 なら とんでいない）
	float jumpStepX_ = 0.0f;			// 1フレームに すすむ 量
	float jumpStepY_ = 0.0f;

	// ワープの 予約
	bool hasPendingWarp_ = false;
	int pendingStageId_ = -1;
	float pendingX_ = 0.0f;
	float pendingY_ = 0.0f;

	// ワープの あとの 一時停止（のこり フレーム。0 なら 動ける）
	int moveLockFrames_ = 0;

public:

	Vector2 GetPlayerPos(void) { return playerPos_; }

private:

	Vector2F movedPos_;					// 移動計算用の座標			

	Image image_;						// 変数(画像は別で持つ)

	Vector2 playerPos_;					// プレイヤー表示座標

	// アニメーション
	PlayerAnimation curPlayerAnim_;		// 現在のアニメーション
	int animHandle_[MAX];				// アニメーションの画像
	int moveAnimDelay_;					// 移動アニメーションの切り替え時間
	bool reverseFlg_;					// 画像を反転させるか
	bool initialReverseFlg_;            // 初期の画像の向き
	bool isRun_;                        // ダッシュ中か（上下アニメ速度の切り替え用）
	Facing facing_;						// 最後に向いていた向き

#ifdef _DEBUG
private:
	void DebugDraw(void);
#endif // _DEBUG

};