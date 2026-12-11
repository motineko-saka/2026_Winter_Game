#pragma once

// ゲームの設定（ポーズメニューの「オプション」）
//
// Data/Save/config.csv に保存する：
//   ・BGM / SE の音量（値そのものは AudioManager が持つ。ここでは読み書きだけ）
//   ・文字の はやさ
//   ・技の エフェクト
//   ・バトルの ルール（いれかえ／かちぬき）
class GameConfig
{
public:

	static GameConfig& GetInstance(void);

	// config.csv を読み込む（起動時に1回。AudioManager を作ったあとに呼ぶ）
	void Load(void);

	// config.csv に保存する
	bool Save(void) const;

	// 文字の はやさ：0=おそい 1=ふつう 2=はやい（会話・バトルの メッセージ）
	static const int TEXT_SPEED_COUNT = 3;
	int GetTextSpeed(void) const { return textSpeed_; }
	void SetTextSpeed(int speed);
	double GetTextCharsPerSec(void) const;		// 1秒に出す文字数

	// 技の エフェクト：true=みる false=みない（バトルで 技の 演出を とばす）
	bool IsMoveEffectOn(void) const { return moveEffect_; }
	void SetMoveEffectOn(bool on) { moveEffect_ = on; }

	// バトルの ルール：いれかえ＝トレーナーが つぎを 出す まえに「いれかえますか？」と きく
	//                  かちぬき＝きかずに そのまま つづける
	static const int BATTLE_STYLE_SHIFT = 0;
	static const int BATTLE_STYLE_SET = 1;
	int GetBattleStyle(void) const { return battleStyle_; }
	void SetBattleStyle(int style) { battleStyle_ = (style == BATTLE_STYLE_SET) ? BATTLE_STYLE_SET : BATTLE_STYLE_SHIFT; }

private:

	GameConfig(void) = default;
	~GameConfig(void) = default;
	GameConfig(const GameConfig&) = delete;
	GameConfig& operator=(const GameConfig&) = delete;

	int textSpeed_ = 1;				// 文字の はやさ（0〜2）
	bool moveEffect_ = true;		// 技の エフェクトを みるか
	int battleStyle_ = BATTLE_STYLE_SHIFT;	// バトルの ルール
};
