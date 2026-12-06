#pragma once

#include "../SceneBase.h"

class GameClearScene : public SceneBase
{
public:

	// 自動セーブの結果（画面の下に表示する）
	enum class SaveResult
	{
		NONE,		// セーブしていない（表示しない）
		SAVED,		// セーブできた
		FAILED,		// セーブできなかった（空きスロットがない など）
	};

	GameClearScene(void);			// コンストラクタ
	~GameClearScene(void) override;	// デストラクタ

public:

	void Init(void)		override;	// 初期化
	void Load(void)		override;	// 読み込み
	void LoadEnd(void)	override;	// 読み込み後の処理
	void Update(void)	override;	// 更新
	void Draw(void)		override;	// 描画
	void Release(void)	override;	// 解放

private:

	int timer_ = 0;
	SaveResult saveResult_ = SaveResult::NONE;

public:

	// 自動セーブの結果を渡す（PushScene のあとに呼ぶ。Init で消されないように）
	void SetSaveResult(SaveResult result) { saveResult_ = result; }
};