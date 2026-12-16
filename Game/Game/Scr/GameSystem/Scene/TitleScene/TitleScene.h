#pragma once

#include <vector>
#include "../SceneBase.h"

// =============================================================
// タイトル画面
//   まっくら → 真ん中が きらりと光る → 白い光の中から レガルフレアが あらわれる
//   → 帯の 画面（下から ほのお・右に 御三家が 入れかわる・左下に ロゴ）
//   → 20秒 おさないと 黒く なって デモを もう一度
//   → PUSH SPACE（スペース）→ はじめから / つづきから
// =============================================================
class TitleScene : public SceneBase
{
public:

	TitleScene(void);				// コンストラクタ
	~TitleScene(void) override;		// デストラクタ

public:

	void Init(void)		override;	// 初期化
	void Load(void)		override;	// 読み込み
	void LoadEnd(void)	override;	// 読み込み後の処理
	void Update(void)	override;	// 更新
	void Draw(void)		override;	// 描画
	void Release(void)	override;	// 解放

private:

	enum class Menu
	{
		NEW_GAME,		// はじめから
		CONTINUE,		// つづきから
		MAX
	};

	// 画面の 段階
	enum class State
	{
		INTRO,			// 演出中（決定キーで とばせる）
		PRESS,			// PUSH SPACE を まっている
		MENU,			// はじめから / つづきから
		FADE_OUT,		// しばらく おされなかった → 黒く して デモへ
	};

	// 今 どの モンスターを どこに 出すか
	struct View
	{
		int index = 0;			// 出す モンスター（THEMES の 番号）
		float offsetX = 0.0f;	// 入れかわり中の 横の ずれ
		float arriveWhite = 0.0f;	// 入ってきた ときの 白い光
		int themeA = 0;			// 背景の 色：前
		int themeB = 0;			// 背景の 色：次
		float themeT = 0.0f;	// 前 → 次 の 割合
		int sinceArrive = 0;	// 着いてからの フレーム（入れかわり中は -1）
	};
	static constexpr int MONSTER_MAX = 3;

	// 火の粉・光の粒
	struct Particle
	{
		float x, y;
		float vx, vy;
		float drag;		// 1フレームごとに 速さに かける値
		int life;		// のこり
		int maxLife;
		float size;
		int r, g, b;
	};

	void Decide(void);			// 選んだ項目を実行する
	void Restart(void);			// デモを 最初から
	View CalcView(void) const;	// 御三家の 入れかわり
	void CreateResources(void);	// 光の テクスチャなどを つくる
	void SpawnFlame(void);		// レガルフレアの まわりに 火の粉を出す
	void SpawnGroundFlame(void);	// 背景の 下から 立ちのぼる ほのお
	void SpawnBurst(void);		// 光った しゅんかんの 光の粒
	void UpdateParticles(void);
	void UpdateParticleList(std::vector<Particle>& list);

	// ---- 描画の 部品 ----
	void DrawBackground(void);		// 帯・グラデーション・ほのお・クレジット
	void DrawDust(void);			// 背景の ちいさな星
	void DrawMonster(void);			// レガルフレア（白く光りながら あらわれる）
	void DrawGlint(void);			// 真ん中の きらり
	void DrawFlash(void);			// 画面ぜんたいの 白い光
	void DrawTitleLogo(void);		// 左下の ロゴ画像＋まわりの キラキラ
	void DrawPushSpace(void);		// 上の帯の PUSH SPACE
	void DrawMenu(void);			// メニューの まど
	void DrawParticles(const std::vector<Particle>& list);
	void DrawSparkle(float cx, float cy, float size, float angle, int r, int g, int b, int alpha);

	bool created_ = false;
	int monster_[MONSTER_MAX] = { -1, -1, -1 };			// 御三家の 最終進化の 正面画像
	int monsterWhite_[MONSTER_MAX] = { -1, -1, -1 };	// 同じ形の まっ白な 画像（光る用）
	int glowTex_ = -1;		// まるい ぼかし光
	int starTex_ = -1;		// 4本の 光の すじ（キラキラ）
	int monW_ = 0;
	int monH_ = 0;
	int logo_ = -1;			// タイトルロゴ（Title/TitleLogo.png）
	int logoWhite_ = -1;	// ロゴと 同じ形の まっ白な 画像（光る用）
	int logoW_ = 0;
	int logoH_ = 0;
	int pushFont_ = -1;
	int smallFont_ = -1;

	State state_ = State::INTRO;
	int frame_ = 0;			// 演出の 経過フレーム
	int bgmFrame_ = 0;		// BGM が はじまってからの フレーム（曲の おわりで デモを くりかえす）
	int stateFrame_ = 0;	// 今の State に なってからの フレーム
	bool burstDone_ = false;
	std::vector<Particle> particles_;		// レガルフレアの 火の粉
	std::vector<Particle> groundFlames_;	// 背景の ほのお

	int cursor_ = 0;		// 選んでいる項目（Menu の値）
};