#pragma once
#include <functional>
#include <string>
#include <vector>
#include "../SceneBase.h"
#include "../../Object/DebugStory/DebugStoryData.h"

// デバッグの「ものがたり」（Debug ビルドで フィールドの F7）
//   場面の ページ   … Enter で その 場面の 直前に して、その ばしょへ とぶ（F なら すすみ具合だけ かえる）
//   こべつの ページ … Enter で 1つずつ オン・オフする
//
//   TAB … ページ　　↑↓ … えらぶ（おしっぱなしで つづけて）　　←→ … 10こ とばす
//   Q … 手持ちの レベルも あわせるか　　R … ひとつ まえの すすみ具合に もどす　　ESC … とじる
class DebugStoryScene : public SceneBase
{
public:

	// じっさいに かえる ところは GameScene が もつ
	struct Hooks
	{
		std::function<int(void)> getCurrent;						// いま どの 場面か
		std::function<bool(int)> isPartOn;
		std::function<void(int index, bool warp, bool matchLevel)> apply;
		std::function<void(int index, bool on)> setPart;
		std::function<bool(void)> undo;								// もどす ものが なければ false
		std::function<std::string(int stageId)> getPlaceName;
	};

	DebugStoryScene(const DebugStoryData* data, Hooks hooks);
	~DebugStoryScene(void) override;

	void Init(void)		override;
	void Load(void)		override;
	void LoadEnd(void)	override;
	void Update(void)	override;
	void Draw(void)		override;
	void Release(void)	override;

private:

	const std::vector<DebugStoryData::Row>& Rows(void) const;
	void ResetCursor(void);
	void SetCursor(int row);
	bool Repeat(int key);
	void Message(const std::string& text);

	const DebugStoryData* data_;
	Hooks hooks_;

	int page_ = 0;				// 0=場面 1=こべつ
	int cursor_ = 0;
	int top_ = 0;
	int current_ = 0;
	bool matchLevel_ = true;
	int holdKey_ = -1;
	int holdFrames_ = 0;
	std::string message_;
	int messageTimer_ = 0;
};
