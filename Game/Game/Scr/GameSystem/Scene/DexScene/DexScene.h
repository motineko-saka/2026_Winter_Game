#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include "../SceneBase.h"

class MonsterData;
class MonsterDex;

// 図鑑画面（ポーズメニューの「ずかん」から開く）
//   左：図鑑番号の一覧（見ていないモンスターは ？？？）
//   右：えらんだモンスターの すがた・タイプ・せつめい
//       見つけただけ … すがたとタイプ
//       つかまえた   … せつめいと 種族値も見られる
//
// 使い方：
//   auto dex = std::make_shared<DexScene>();
//   dex->Setup(&monsterData, &monsterDex);
//   SceneManager::GetInstance()->PushScene(dex);
//
// 操作：↑↓ 1つずつ / ←→ 1ページずつ / ESC・BackSpace でとじる
class DexScene : public SceneBase
{
public:

	DexScene(void);
	~DexScene(void) override;

	void Init(void)		override;
	void Load(void)		override;
	void LoadEnd(void)	override;
	void Update(void)	override;
	void Draw(void)		override;
	void Release(void)	override;

	void Setup(const MonsterData* data, const MonsterDex* dex);

private:

	static const int BASE_W = 640;		// 画面レイアウトの基準サイズ（640x480）
	static const int BASE_H = 480;
	static const int ROWS = 12;			// 一覧に1度に出す行数

	void Close(void);
	int GetImage(const std::string& path);
	int SX(int x) const;
	int SY(int y) const;

	const MonsterData* data_ = nullptr;
	const MonsterDex* dex_ = nullptr;

	std::vector<int> ids_;		// 図鑑番号（小さい順）
	int cursor_ = 0;			// ids_ の何番目か
	int top_ = 0;				// 一覧の一番上に出ている行

	std::unordered_map<std::string, int> images_;	// 画像パス → ハンドル
};
