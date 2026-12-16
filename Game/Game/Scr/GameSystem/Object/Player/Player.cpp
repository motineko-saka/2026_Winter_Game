#include "Player.h"

#include <string>
#include <cmath>
#include <algorithm>
#include <DxLib.h>

#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../../AppSystem/Camera/Camera2D.h"
#include "../../../Utility/Utility.h"
#include "../../Scene/SceneManager.h"
#include "../../Scene/GameScene/GameScene.h"
#include "../Stage/StageManager.h"

#include "../../../Common/Debug.h"
#include "../../../Common/DebugView.h"
#include "../../../Common/DebugWalk.h"

namespace
{
	// 当たり判定（足もとの 四角）。画像の 中心からの ずれ（ピクセル）
	//   キャラは 64x64 の 画像を 0.5倍（32x32）で 中心に 描いているので、下半身くらいの 大きさに している
	//   マス（64x64）より 十分 小さいので、1マスの 通路や ドアにも 入れる
	const float HIT_HALF_W = 12.0f;		// 左右の はば（中心から）
	const float HIT_TOP = 0.0f;			// 上の はし（キャラの 中心。中心が かならず 通れる マスに あるように：イベントや ワープは 中心の マスで きまる）
	const float HIT_BOTTOM = 15.0f;		// 下の はし（足もと）

	// 草むらで かくす はんい（中心からの ピクセル）
	const int GRASS_COVER_HALF_W = 16;	// 絵の 横はばの 半分
	const int GRASS_COVER_TOP = 8;		// ここから 下を かくす
	const int GRASS_COVER_BOTTOM = 16;	// 絵の 下はし

	// すべる床・矢印の 床で 流される はやさ（ピクセル／フレーム。マスの 大きさ 64 を わりきれる 数）
	const float FORCE_SPEED = 8.0f;

	// 段差の ジャンプ：かかる フレームと とぶ 高さ（ピクセル）
	const int JUMP_FRAMES = 22;
	const float JUMP_HEIGHT = 18.0f;

	// 角に 少しだけ ひっかかったときに、自動で ずらして とおす 量（ピクセル）
	const int CORNER_ASSIST = 20;

	// 足もとの 四角が 通れない マスに かかっているか
	bool HitBlocked(float x, float y)
	{
		if (DebugWalk::IsOn())
		{
			// デバッグ：かべも 人も すりぬける（マップの 外だけ 止まる）
			return StageManager::GetInstance()->IsAreaOutside(x - HIT_HALF_W, y + HIT_TOP, x + HIT_HALF_W, y + HIT_BOTTOM);
		}
		return StageManager::GetInstance()->IsAreaBlocked(x - HIT_HALF_W, y + HIT_TOP, x + HIT_HALF_W, y + HIT_BOTTOM);
	}
}

Player::Player() : ObjectBase()
{
	// 状態の登録
	stateTable_[STATE_NOMAL] = StateNormal;

	// 移動状態の登録
	moveStateTable_[MOVE_STATE_IDLE] = MoveStateIdle;
	moveStateTable_[MOVE_STATE_WALK] = MoveStateWalk;
	moveStateTable_[MOVE_STATE_RUN] = MoveStateRun;
	moveStateTable_[MOVE_STATE_UP] = MoveStateUp;
	moveStateTable_[MOVE_STATE_DOWN] = MoveStateDown;

	// 初期向きのデフォルト
	initialReverseFlg_ = false;
}

void Player::Init(void)
{
	curState_ = STATE_NOMAL;			// 状態の初期化
	curMoveState_ = MOVE_STATE_IDLE;	// 移動状態の初期化

	image_.pos.x = 50;
	image_.pos.y = 300;
	image_.scale = 0.5f;


	curPlayerAnim_ = IDLE;
	moveAnimDelay_ = 0;
	reverseFlg_ = false;
	isRun_ = false;
	facing_ = FACING_DOWN;
	hasPendingWarp_ = false;
	moveLockFrames_ = 0;

	// 初期向きを記憶
	reverseFlg_ = initialReverseFlg_;
}

void Player::Load(void)
{
	animHandle_[IDLE] = LoadGraph("Data/Image/Player/Idle.png");
	animHandle_[WALK_A] = LoadGraph("Data/Image/Player/Beside_1.png");
	animHandle_[WALK_B] = LoadGraph("Data/Image/Player/Beside_2.png");
	animHandle_[UP_A] = LoadGraph("Data/Image/Player/Back_Walk_1.png");
	animHandle_[UP_B] = LoadGraph("Data/Image/Player/Back_Walk_2.png");
	animHandle_[DOWN_A] = LoadGraph("Data/Image/Player/Walk_1.png");
	animHandle_[DOWN_B] = LoadGraph("Data/Image/Player/Walk_2.png");
	animHandle_[UP_IDLE] = LoadGraph("Data/Image/Player/Back_Idle.png");

#ifdef _DEBUG
	// 読み込み失敗の確認用（失敗すると -1 になり、何も描画されない）
	if (animHandle_[UP_IDLE] == -1)
	{
		LogMessage("Back_Idle.png の読み込みに失敗", "playerLog.txt");
	}
#endif // _DEBUG
}

void Player::LoadEnd(void)
{
}

void Player::Draw(void)
{
	// 修正：ワールド座標 → スクリーン座標 に変換して描画
	int screenX = Camera2D::GetInstance()->WorldToScreenX(GetWorldPosX());
	int screenY = Camera2D::GetInstance()->WorldToScreenY(GetWorldPosY());

	// 段差を とんでいる とちゅう：足もとに かげ、からだは 上に うく
	if (jumpFrame_ > 0)
	{
		const float t = 1.0f - static_cast<float>(jumpFrame_) / JUMP_FRAMES;
		const int lift = static_cast<int>(JUMP_HEIGHT * std::sin(t * 3.14159265f));
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 110);
		DrawOval(screenX, screenY + 14, 10, 4, GetColor(0, 0, 0), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		screenY -= lift;
	}

	DrawRotaGraph(
		screenX,
		screenY,
		image_.scale,
		image_.angle,
		animHandle_[curPlayerAnim_],
		true,
		reverseFlg_
	);

	// 草むらに いるときは、体の 下の ほうを 草で かくす（ポケモンの 草むらと 同じ 見え方）
	//   絵は 64×64 を 0.5倍 → 32×32。中心から 8 下（スカートの すそ）から 16 下（足もと）までを かくす
	StageManager::GetInstance()->DrawFront(GetWorldPosX(), GetWorldPosY(), GRASS_COVER_HALF_W, GRASS_COVER_TOP, GRASS_COVER_BOTTOM);

#ifdef _DEBUG
	// デバッグ表示（左上の 文字）。Release ビルドでは 出ない。Debug ビルドでは F3 で 出す／消す
	if (DebugView::IsVisible())
	{
		DebugDraw();
	}
#endif
}

void Player::Release(void)
{
	// 画像の削除
	for (int i = 0; i < MAX; i++)
	{
		DeleteGraph(animHandle_[i]);
	}
}

void Player::StateNormal(ObjectBase& obj)
{
	Player& player = static_cast<Player&>(obj);
}

void Player::MoveStateIdle(ObjectBase& obj)
{
	Player& player = static_cast<Player&>(obj);

	// 最後に向いていた向きの待機画像にする（向き自体は変更しない）
	player.SetIdleAnim();
	player.moveAnimDelay_ = 0;
}

void Player::SetIdleAnim(void)
{
	switch (facing_)
	{
	case FACING_SIDE:
		// 横向きの待機は横歩きの1コマ目を使う（左右は reverseFlg_ で反転）
		curPlayerAnim_ = WALK_A;
		break;
	case FACING_UP:
		// Back_Idle.png が読み込めていない場合（ハンドルが -1）は上歩きの1コマ目で代用する
		curPlayerAnim_ = (animHandle_[UP_IDLE] != -1) ? UP_IDLE : UP_A;
		break;
	case FACING_DOWN:
	default:
		curPlayerAnim_ = IDLE;
		break;
	}
}

void Player::MoveStateWalk(ObjectBase& obj)
{
	Player& player = static_cast<Player&>(obj);

	// 歩きアニメ―ションの切り替え
	if (player.moveAnimDelay_++ > WALK_ANIM_DELAY)
	{
		player.curPlayerAnim_ == WALK_A ? player.curPlayerAnim_ = WALK_B : player.curPlayerAnim_ = WALK_A;
		player.moveAnimDelay_ = 0;
	}
}

void Player::MoveStateRun(ObjectBase& obj)
{
	Player& player = static_cast<Player&>(obj);

	// 動いてないならアニメーションせず、向きに応じた待機画像にする
	if (player.movedPos_.x == 0)
	{
		player.SetIdleAnim();
		player.moveAnimDelay_ = 0;
	}
	else
	{
		// 歩きアニメ―ションの切り替え
		if (player.moveAnimDelay_++ > RUN_ANIM_DELAY)
		{
			player.curPlayerAnim_ == WALK_A ? player.curPlayerAnim_ = WALK_B : player.curPlayerAnim_ = WALK_A;
			player.moveAnimDelay_ = 0;
		}
	}
}

void Player::MoveStateUp(ObjectBase& obj)
{
	Player& player = static_cast<Player&>(obj);

	// アニメーションを上昇に
	if (player.curPlayerAnim_ != UP_A && player.curPlayerAnim_ != UP_B)
	{
		player.curPlayerAnim_ = UP_A;
		player.moveAnimDelay_ = 0;
	}
	else
	{
		// 歩きアニメ―ションの切り替え（ダッシュ中は速く）
		const int delay = player.isRun_ ? RUN_ANIM_DELAY : WALK_ANIM_DELAY;
		if (player.moveAnimDelay_++ > delay)
		{
			player.curPlayerAnim_ == UP_A ? player.curPlayerAnim_ = UP_B : player.curPlayerAnim_ = UP_A;
			player.moveAnimDelay_ = 0;
		}
	}
}

void Player::MoveStateDown(ObjectBase& obj)
{
	Player& player = static_cast<Player&>(obj);
	// アニメーションを下降に
	if (player.curPlayerAnim_ != DOWN_A && player.curPlayerAnim_ != DOWN_B)
	{
		player.curPlayerAnim_ = DOWN_A;
		player.moveAnimDelay_ = 0;
	}
	else
	{
		// 歩きアニメ―ションの切り替え（ダッシュ中は速く）
		const int delay = player.isRun_ ? RUN_ANIM_DELAY : WALK_ANIM_DELAY;
		if (player.moveAnimDelay_++ > delay)
		{
			player.curPlayerAnim_ == DOWN_A ? player.curPlayerAnim_ = DOWN_B : player.curPlayerAnim_ = DOWN_A;
			player.moveAnimDelay_ = 0;
		}
	}
}

void Player::MoveController(void)
{
	movedPos_.x = 0.0f;
	movedPos_.y = 0.0f;

	// 段差を とんでいる とちゅう（キーは きかない）
	if (jumpFrame_ > 0)
	{
		movedPos_.x = jumpStepX_;
		movedPos_.y = jumpStepY_;
		jumpFrame_--;
		return;
	}

	// すべる床・矢印の 床で 流されている あいだは、キーで うごかせない
	if (UpdateForcedMove())
	{
		return;
	}

	// ワープの 予約中は うごかない（暗転が おわるのを まつ）
	if (hasPendingWarp_)
	{
		this->SetMoveState(MOVE_STATE_IDLE);
		return;
	}

	// ワープの あと：方向キーを いったん はなすまで（または しばらく たつまで）止まっておく
	if (moveLockFrames_ > 0)
	{
		InputManager* in = InputManager::GetInstance();
		const bool holding = in->IsNew(KEY_INPUT_W) || in->IsNew(KEY_INPUT_A)
			|| in->IsNew(KEY_INPUT_S) || in->IsNew(KEY_INPUT_D);
		moveLockFrames_ = holding ? (moveLockFrames_ - 1) : 0;
		if (holding)
		{
			this->SetMoveState(MOVE_STATE_IDLE);
			return;
		}
	}

	MoveState moveState = MOVE_STATE_IDLE;

	// 走り
	if (InputManager::GetInstance()->IsNew(KEY_INPUT_LSHIFT))
	{
		moveState = MOVE_STATE_RUN;
	}
	// ダッシュ中かどうかを記録（上下移動で moveState が上書きされる前に保存）
	isRun_ = (moveState == MOVE_STATE_RUN);

	// 左に移動
	if (InputManager::GetInstance()->IsNew(KEY_INPUT_A))
	{
		// 向きを左に
		reverseFlg_ = true;
		facing_ = FACING_SIDE;

		switch (moveState)
		{
		case MOVE_STATE_RUN:	// 走り
			movedPos_.x = -RUN_SPEED;
			break;
		default:
			// 通常移動
			movedPos_.x = -WALK_SPEED;
			moveState = MOVE_STATE_WALK;
			break;
		}
	}
	// 右に移動
	else if (InputManager::GetInstance()->IsNew(KEY_INPUT_D))
	{
		// 向きを右に
		reverseFlg_ = false;
		facing_ = FACING_SIDE;

		switch (moveState)
		{
		case MOVE_STATE_RUN:	// 走り
			movedPos_.x = RUN_SPEED;
			break;
		default:
			// 通常移動
			movedPos_.x = WALK_SPEED;
			moveState = MOVE_STATE_WALK;
			break;
		}
	}
	// 上に移動
	else if (InputManager::GetInstance()->IsNew(KEY_INPUT_W))
	{
		facing_ = FACING_UP;
		movedPos_.y = isRun_ ? -RUN_SPEED : -WALK_SPEED;
		moveState = MOVE_STATE_UP;
	}
	// 下に移動
	else if (InputManager::GetInstance()->IsNew(KEY_INPUT_S))
	{
		facing_ = FACING_DOWN;
		movedPos_.y = isRun_ ? RUN_SPEED : WALK_SPEED;
		moveState = MOVE_STATE_DOWN;
	}

	// 進む先で 足もとの 四角が 通れない マスに かかるなら 止まる（向きとアニメーションはそのまま）
	//   ただし 角に 少しだけ ひっかかっている ときは、横（縦）に ずらして とおれるように する
	const int wantDx = (movedPos_.x > 0.0f) ? 1 : ((movedPos_.x < 0.0f) ? -1 : 0);
	const int wantDy = (movedPos_.y > 0.0f) ? 1 : ((movedPos_.y < 0.0f) ? -1 : 0);
	if (movedPos_.x != 0.0f || movedPos_.y != 0.0f)
	{
		const float x = image_.pos.x;
		const float y = image_.pos.y;

		// もう 重なっている（古いセーブの 位置 など）ときは、出られるように そのまま 動かす
		if (!HitBlocked(x, y) && HitBlocked(x + movedPos_.x, y + movedPos_.y))
		{
			const float step = std::fabs(movedPos_.x) + std::fabs(movedPos_.y);
			const bool horizontal = (movedPos_.x != 0.0f);
			float nudgeX = 0.0f;
			float nudgeY = 0.0f;
			for (int off = 1; off <= CORNER_ASSIST; off++)
			{
				const float o = static_cast<float>(off);
				const float move = (std::min)(step, o);
				if (horizontal)
				{
					// 上か 下に o ずれていれば 進めるなら、そちらへ 寄る
					if (!HitBlocked(x + movedPos_.x, y - o) && !HitBlocked(x, y - move)) { nudgeY = -move; break; }
					if (!HitBlocked(x + movedPos_.x, y + o) && !HitBlocked(x, y + move)) { nudgeY = move; break; }
				}
				else
				{
					if (!HitBlocked(x - o, y + movedPos_.y) && !HitBlocked(x - move, y)) { nudgeX = -move; break; }
					if (!HitBlocked(x + o, y + movedPos_.y) && !HitBlocked(x + move, y)) { nudgeX = move; break; }
				}
			}
			movedPos_.x = nudgeX;
			movedPos_.y = nudgeY;
		}
	}

	// 進めなかった 向きに 段差が あれば とびおりる
	if (movedPos_.x == 0.0f && movedPos_.y == 0.0f && (wantDx != 0 || wantDy != 0) && TryStartLedgeJump(wantDx, wantDy))
	{
		this->SetMoveState(moveState);
		return;
	}

	// 進んだ 向きを おぼえる（すべる床に 入った ときの 向きに つかう）
	lastDirX_ = (movedPos_.x > 0.0f) ? 1 : ((movedPos_.x < 0.0f) ? -1 : 0);
	lastDirY_ = (movedPos_.y > 0.0f) ? 1 : ((movedPos_.y < 0.0f) ? -1 : 0);

	// 移動状態をセット
	this->SetMoveState(moveState);
}

// 段差：下・左・右 に すすもうとして とまったとき、その さきが 同じ 向きの 段差なら 2マス さきへ とぶ
bool Player::TryStartLedgeJump(int dx, int dy)
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (csx <= 0 || csy <= 0 || dy < 0)
	{
		return false;	// 上には とべない
	}
	const int tx = static_cast<int>(image_.pos.x) / csx;
	const int ty = static_cast<int>(image_.pos.y) / csy;
	const int need = (dy > 0) ? 1 : ((dx < 0) ? 2 : 3);
	if (sm->GetLedgeDir(tx + dx, ty + dy) != need)
	{
		return false;
	}
	// （マスの まんなかから ずれていても とべる。おりる ときは マスの まんなかへ よせる）
	const float landX = static_cast<float>((tx + dx * 2) * csx + csx / 2);
	const float landY = static_cast<float>((ty + dy * 2) * csy + csy / 2);
	if (HitBlocked(landX, landY))
	{
		return false;	// おりる ところが ふさがっている
	}
	jumpFrame_ = JUMP_FRAMES;
	jumpStepX_ = (landX - image_.pos.x) / JUMP_FRAMES;
	jumpStepY_ = (landY - image_.pos.y) / JUMP_FRAMES;
	forceDx_ = 0;
	forceDy_ = 0;
	return true;
}

bool Player::UpdateForcedMove(void)
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (csx <= 0 || csy <= 0)
	{
		return false;
	}
	const int tx = static_cast<int>(image_.pos.x) / csx;
	const int ty = static_cast<int>(image_.pos.y) / csy;
	if (DebugWalk::IsOn())
	{
		// デバッグ：すべる床・矢印の 床でも 流されない
		forceDx_ = 0;
		forceDy_ = 0;
		lastTileX_ = tx;
		lastTileY_ = ty;
		return false;
	}
	const bool entered = (tx != lastTileX_ || ty != lastTileY_);
	lastTileX_ = tx;
	lastTileY_ = ty;

	int adx = 0;
	int ady = 0;
	if (forceDx_ == 0 && forceDy_ == 0)
	{
		// しかけの 床に 入った ときだけ 流されはじめる（とまった あとは ふつうに 歩ける）
		if (!entered)
		{
			return false;
		}
		const StageManager::FloorMove k = sm->GetFloorMove(tx, ty, adx, ady);
		if (k != StageManager::FloorMove::ARROW && k != StageManager::FloorMove::SLIDE)
		{
			return false;
		}
		// まず 入ってきた 向きの まま マスの まんなかへ（ワープで きた ときは 矢印の 向き）
		int dx = lastDirX_;
		int dy = lastDirY_;
		if (dx == 0 && dy == 0)
		{
			dx = adx;
			dy = ady;
		}
		if (dx == 0 && dy == 0)
		{
			return false;
		}
		if (dx != 0)
		{
			dy = 0;
			image_.pos.y = static_cast<float>(ty * csy + csy / 2);	// 進む 向きと 直角の ずれを なおす
		}
		else
		{
			image_.pos.x = static_cast<float>(tx * csx + csx / 2);
		}
		forceDx_ = dx;
		forceDy_ = dy;
	}

	const float cx = static_cast<float>(tx * csx + csx / 2);
	const float cy = static_cast<float>(ty * csy + csy / 2);
	const float along = (forceDx_ != 0) ? image_.pos.x : image_.pos.y;
	const float center = (forceDx_ != 0) ? cx : cy;
	const int dir = (forceDx_ != 0) ? forceDx_ : forceDy_;
	const float dist = (center - along) * dir;		// まんなかまでの のこり（うしろなら マイナス）

	if (dist >= 0.0f && dist < FORCE_SPEED)
	{
		// マスの まんなかで つぎの 向きを きめる
		const int oldDx = forceDx_;
		const int oldDy = forceDy_;
		const StageManager::FloorMove k = sm->GetFloorMove(tx, ty, adx, ady);
		if (k == StageManager::FloorMove::ARROW)
		{
			forceDx_ = adx;
			forceDy_ = ady;
		}
		else if (k != StageManager::FloorMove::SLIDE)
		{
			forceDx_ = 0;
			forceDy_ = 0;
		}
		// つぎの マスが 通れなければ ここで とまる
		if ((forceDx_ != 0 || forceDy_ != 0)
			&& HitBlocked(cx + forceDx_ * static_cast<float>(csx), cy + forceDy_ * static_cast<float>(csy)))
		{
			forceDx_ = 0;
			forceDy_ = 0;
		}
		const float rest = FORCE_SPEED - dist;
		movedPos_.x = oldDx * dist + forceDx_ * rest;
		movedPos_.y = oldDy * dist + forceDy_ * rest;
	}
	else
	{
		movedPos_.x = forceDx_ * FORCE_SPEED;
		movedPos_.y = forceDy_ * FORCE_SPEED;
		if (HitBlocked(image_.pos.x + movedPos_.x, image_.pos.y + movedPos_.y))
		{
			movedPos_.x = 0.0f;
			movedPos_.y = 0.0f;
			forceDx_ = 0;
			forceDy_ = 0;
		}
	}

	// 向きと アニメーション（流されている 向きを 向く）
	const int fdx = (forceDx_ != 0 || forceDy_ != 0) ? forceDx_ : ((movedPos_.x > 0) ? 1 : (movedPos_.x < 0 ? -1 : 0));
	const int fdy = (forceDx_ != 0 || forceDy_ != 0) ? forceDy_ : ((movedPos_.y > 0) ? 1 : (movedPos_.y < 0 ? -1 : 0));
	MoveState state = MOVE_STATE_IDLE;
	if (fdx != 0)
	{
		reverseFlg_ = (fdx < 0);
		facing_ = FACING_SIDE;
		state = MOVE_STATE_WALK;
	}
	else if (fdy < 0)
	{
		facing_ = FACING_UP;
		state = MOVE_STATE_UP;
	}
	else if (fdy > 0)
	{
		facing_ = FACING_DOWN;
		state = MOVE_STATE_DOWN;
	}
	isRun_ = false;
	lastDirX_ = fdx;
	lastDirY_ = fdy;
	this->SetMoveState(state);
	return true;
}

void Player::MoveEnd(void)
{
	// 移動予定の座標を確定させる
	image_.pos.x += movedPos_.x;
	image_.pos.y += movedPos_.y;

	int nextStageId;
	float newPx, newPy;

	// 現在のプレイヤーのワールド座標（GetWorldPosX, GetWorldPosY）を使ってチェック
	//   すぐには とばずに 予約だけ する（GameScene が 画面を 暗くしてから ApplyWarp で とばす）
	if (!hasPendingWarp_ && StageManager::GetInstance()->CheckWarp(GetWorldPosX(), GetWorldPosY(), nextStageId, newPx, newPy))
	{
		hasPendingWarp_ = true;
		pendingStageId_ = nextStageId;
		pendingX_ = newPx;
		pendingY_ = newPy;

		// 流されている とちゅうでも ここで とまる
		forceDx_ = 0;
		forceDy_ = 0;
	}
}

bool Player::TakePendingWarp(int& stageId, float& x, float& y)
{
	if (!hasPendingWarp_)
	{
		return false;
	}
	stageId = pendingStageId_;
	x = pendingX_;
	y = pendingY_;
	hasPendingWarp_ = false;
	return true;
}

void Player::ApplyWarp(float x, float y)
{
	// プレイヤーの座標を移動先のピクセル座標へワープさせる
	image_.pos.x = x;
	image_.pos.y = y;
	hasPendingWarp_ = false;

	// ワープしたら 流されるのは おしまい（ワープ先の マスを「いま いる マス」に する）
	forceDx_ = 0;
	forceDy_ = 0;
	lastDirX_ = 0;
	lastDirY_ = 0;
	StageManager* sm = StageManager::GetInstance();
	if (sm->GetChipSizeX() > 0 && sm->GetChipSizeY() > 0)
	{
		lastTileX_ = static_cast<int>(x) / sm->GetChipSizeX();
		lastTileY_ = static_cast<int>(y) / sm->GetChipSizeY();
	}
	SetIdleAnim();
}

void Player::FaceStep(int dx, int dy)
{
	if (dx < 0)
	{
		facing_ = FACING_SIDE;
		reverseFlg_ = true;
	}
	else if (dx > 0)
	{
		facing_ = FACING_SIDE;
		reverseFlg_ = false;
	}
	else if (dy < 0)
	{
		facing_ = FACING_UP;
	}
	else if (dy > 0)
	{
		facing_ = FACING_DOWN;
	}
	SetIdleAnim();
}

void Player::GetFacingStep(int& dx, int& dy) const
{
	dx = 0;
	dy = 0;
	switch (facing_)
	{
	case FACING_UP:		dy = -1; break;
	case FACING_DOWN:	dy = 1; break;
	case FACING_SIDE:	dx = reverseFlg_ ? -1 : 1; break;
	}
}

#ifdef _DEBUG
void Player::DebugDraw(void)
{
	switch (curMoveState_)
	{
	case MOVE_STATE_IDLE:DrawFormatString(0, 0, 0xff0000, "待機"); break;
	case MOVE_STATE_WALK:DrawFormatString(0, 0, 0xff0000, "歩行"); break;
	case MOVE_STATE_RUN:DrawFormatString(0, 0, 0xff0000, "走り"); break;
	case MOVE_STATE_UP:DrawFormatString(0, 0, 0xff0000, "上昇"); break;
	case MOVE_STATE_DOWN:DrawFormatString(0, 0, 0xff0000, "下降"); break;
	case MOVE_STATE_MAX:default:LogMessage("player->curMoveState->ありえない状態", "playerLog.txt"); break;
	}

	DrawFormatString(0, 20, 0xff0000, "PPos.x = %f  PPos.y = %f", image_.pos.x, image_.pos.y);
	DrawFormatString(0, 40, 0xff0000, "PMPos.x = %f  PMPos.y = %f", movedPos_.x, movedPos_.y);
}
#endif // _DEBUG