#pragma once

#include <functional>
#include <string>
#include <utility>
#include "../SceneBase.h"

class GameClearScene : public SceneBase
{
public:

	GameClearScene(void);			// コンストラクタ
	~GameClearScene(void) override;	// デストラクタ

	// クリアデータを セーブする 処理（PushScene の 前に 渡す。成功なら true を かえす）
	//   エンディングの 台本が おわって、この画面が うごきはじめた ときに 1回だけ よぶ
	void SetOnClear(std::function<bool(void)> func) { onClear_ = std::move(func); }

public:

	void Init(void)		override;	// 初期化
	void Load(void)		override;	// 読み込み
	void LoadEnd(void)	override;	// 読み込み後の処理
	void Update(void)	override;	// 更新
	void Draw(void)		override;	// 描画
	void Release(void)	override;	// 解放

private:

	int timer_ = 0;
	std::function<bool(void)> onClear_;	// クリアデータを セーブする 処理
	std::string saveText_;				// セーブの 結果の メッセージ
};