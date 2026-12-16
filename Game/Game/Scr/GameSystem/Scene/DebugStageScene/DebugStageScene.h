#pragma once
#include <functional>
#include <string>
#include <vector>
#include "../SceneBase.h"

// デバッグの「ばしょ いちらん」（Debug ビルドで フィールドの F4）
//   StageList.csv の ぜんぶの マップ（町・道・建物の 中）から えらんで、その 入口へ とぶ
//
//   ←→ / A D … 町・道を えらぶ　　↑↓ / W S … その 町の 建物を えらぶ
//   Enter / Space … とぶ　　ESC / BackSpace … やめる
class DebugStageScene : public SceneBase
{
public:

	using GoFunc = std::function<void(int stageId, int tileX, int tileY)>;

	explicit DebugStageScene(GoFunc go);
	~DebugStageScene(void) override;

	void Init(void)		override;
	void Load(void)		override;
	void LoadEnd(void)	override;
	void Update(void)	override;
	void Draw(void)		override;
	void Release(void)	override;

private:

	struct Room
	{
		int stageId = -1;
		std::string name;
	};

	struct Group
	{
		int placeId = -1;			// 町・道の ステージID（わからなければ -1）
		std::string name;
		std::vector<Room> rooms;	// 0番目は その 町・道
	};

	void BuildGroups(void);
	void MoveGroup(int add);
	void MoveRoom(int add);

	GoFunc go_;
	std::vector<Group> groups_;
	int group_ = 0;
	int room_ = 0;
	int top_ = 0;			// いちばん 上に 出ている 行
};
