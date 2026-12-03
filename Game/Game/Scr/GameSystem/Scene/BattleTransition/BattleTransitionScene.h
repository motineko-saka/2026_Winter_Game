#pragma once
#include <memory>
#include "../SceneBase.h"

class BattleScene;

// 戦闘に 入るときの 演出の 種類
enum class BattleIntro
{
	NONE,		// 演出なし
	WILD,		// 野生：草が 下から のびて 画面を おおう → 戦闘画面で 草を 左右に かきわけて 出てくる
	TRAINER,	// トレーナー：右上から 順に 小さい 四角が 裏返って 黒くなる → 戦闘画面で 逆に 裏返って 見える
};

// 戦闘に 入るときの 演出（前半：フィールドを おおう）
//
//   フィールドの 上に 重ねて 画面を おおい、おおい おわったら 自分を とじて 戦闘画面を 積む。
//   戦闘画面の 最初に、おおいを 外す 演出（後半）が 入る（BattleScene が DrawReveal を 呼ぶ）。
//
// 使い方（PushScene(battle) の かわりに）：
//   BattleTransitionScene::Start(battle, BattleIntro::WILD);
class BattleTransitionScene : public SceneBase
{
public:

	// 演出を はじめる（battle は まだ 積まないで わたす）
	static void Start(std::shared_ptr<BattleScene> battle, BattleIntro intro);

	// ---------- 後半（戦闘画面の 上に 描く） ----------
	static int RevealFrames(BattleIntro intro);					// おおいを 外すのに かかる フレーム数
	static void DrawReveal(BattleIntro intro, int frame);		// frame：0 〜 RevealFrames-1

	BattleTransitionScene(void);
	~BattleTransitionScene(void) override;

	void Init(void)		override;
	void Load(void)		override;
	void LoadEnd(void)	override;
	void Update(void)	override;
	void Draw(void)		override;
	void Release(void)	override;

private:

	int CoverFrames(void) const;		// 前半に かかる フレーム数（おおったまま 少し まつ ぶんも ふくむ）
	void DrawWildCover(void);
	void DrawTrainerCover(void);

	std::shared_ptr<BattleScene> battle_;
	BattleIntro intro_ = BattleIntro::WILD;
	int frame_ = 0;
	int captured_ = -1;		// 演出を はじめたときの 画面（四角が 裏返るときに 表の 絵として 使う）
	bool done_ = false;
};
