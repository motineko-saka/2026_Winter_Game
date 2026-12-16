#pragma once
#include <string>
#include <vector>
#include "../SceneBase.h"
#include "../../Object/Item/ItemData.h"
#include "../../Object/Item/Inventory.h"

// デバッグの「どうぐ へんしゅう」（Debug ビルドで フィールドの F6）
//   Item.csv の ぜんぶの 道具を すきな 数だけ バッグに 入れられる。おかねも かえられる
//
//   TAB / Q / E … しゅるい（くすり・宝珠 など）　　↑↓ … えらぶ
//   ←→ … 数を かえる（左Shift を おしながらだと 10ずつ）　　Enter / Space … 99こに する（99こなら 0こ）
//   ESC … もどる
class DebugItemScene : public SceneBase
{
public:

	DebugItemScene(const ItemData* items, Inventory* inventory, int* money);
	~DebugItemScene(void) override;

	void Init(void)		override;
	void Load(void)		override;
	void LoadEnd(void)	override;
	void Update(void)	override;
	void Draw(void)		override;
	void Release(void)	override;

private:

	// いちらんの はじめの 4行（そのあとが 道具）
	enum Command { CMD_INFINITE, CMD_ALL_MAX, CMD_ALL_ZERO, CMD_MONEY, CMD_COUNT };

	void BuildList(void);
	void Change(int add);
	void Decide(void);
	void MoveCursor(int add);
	int ItemIdAt(int row) const;		// 道具の 行でなければ 0
	bool Repeat(int key);				// おした しゅんかん と、おしっぱなしの あいだ くりかえし

	const ItemData* items_;
	Inventory* inventory_;
	int* money_;

	int filter_ = 0;					// 0=ぜんぶ、1～=しゅるい
	std::vector<int> ids_;
	int cursor_ = 0;
	int top_ = 0;
	int holdKey_ = -1;
	int holdFrames_ = 0;
};
