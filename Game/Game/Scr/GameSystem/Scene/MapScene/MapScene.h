#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>
#include "../SceneBase.h"

// マップ画面（Mキー／メニューの「マップ」）
//   ・いま いる 場所に 主人公の アイコンが 出る（建物の 中なら その 町）
//   ・まだ 行ったことの ない 場所は 暗く なる
//   ・行ったことの ある 町と 道路を えらんで Enter で「そらをとぶ」（その 場所へ ワープ）
//   ・デバッグビルドでは L で「ぜんぶ とべる」を 切りかえ
//   場所の 一覧は Data/CSVData/FlyMap.csv
class MapScene : public SceneBase
{
public:

	// closeCount … とんだ ときに 閉じる 画面の 数（メニューから 開いたら 2：マップと メニュー）
	explicit MapScene(int closeCount = 1);
	~MapScene(void) override;

public:

	void Init(void)		override;	// 初期化
	void Load(void)		override;	// 読み込み
	void LoadEnd(void)	override;	// 読み込み後の処理
	void Update(void)	override;	// 更新
	void Draw(void)		override;	// 描画
	void Release(void)	override;	// 解放

public:

	// ---------- ゲーム画面と つなぐ（GameScene が 始まるときに 呼ぶ） ----------
	using VisitedFunc = std::function<bool(int placeStageId)>;			// その 場所に 行ったことが あるか
	using FlyFunc = std::function<void(int stageId, int tileX, int tileY)>;	// その マスへ ワープする
	using CurrentFunc = std::function<int(void)>;						// いまの ステージID
	static void SetGameHooks(VisitedFunc visited, FlyFunc fly, CurrentFunc current);
	static void ClearGameHooks(void);

	// ステージ → マップの 上の 場所（建物の 中なら 親の 町）。わからなければ -1
	static int PlaceOf(int stageId);

	// そのステージが 町（FlyMap.csv の 種類が TOWN）か。到着の 演出に つかう
	static bool IsTown(int stageId);

private:

	enum class Kind { TOWN, ROUTE, SEA, SPOT };

	struct Rect { int x1, y1, x2, y2; };

	struct Place
	{
		int stageId = -1;
		std::string name;
		Kind kind = Kind::TOWN;
		int landX = 0;					// とんだ ときに 立つ マス
		int landY = 0;
		std::vector<Rect> rects;		// マップ画像の 上の 場所（画像の ピクセル）
		bool hasColor = false;			// 画像に 描いていない 道は この色で 描く
		unsigned int color = 0;
		int cx = 0;						// まんなか（カーソルの 移動に 使う）
		int cy = 0;
		std::string maskPath;			// その 場所の ピクセル（白）の 画像
		int maskX = 0;					// マスクを おく 場所（マップ画像の ピクセル）
		int maskY = 0;
	};

	static void LoadData(void);
	static std::vector<Place> places_;
	static std::map<int, int> parent_;		// 建物の 中 → 親の 場所
	static bool loaded_;
	static VisitedFunc visitedFunc_;
	static FlyFunc flyFunc_;
	static CurrentFunc currentFunc_;
	static bool debugAll_;					// デバッグ：ぜんぶ とべる

	bool IsVisited(const Place& p) const;
	bool CanFly(const Place& p) const;
	int FindPlaceIndex(int stageId) const;
	void MoveCursor(int dx, int dy);		// いちばん 近い となりの 場所へ
	int SX(int x) const;					// 画像の 座標 → 画面の 座標
	int SY(int y) const;
	void DrawShade(int index, int r, int g, int b, int alpha) const;	// その 場所の ピクセルだけを ぬる（マップ画像の 座標で）
	void DrawMapLayer(void);				// マップと 暗さ・光りを 画像の 大きさの まま 描いてから、画面に 合わせて のばす

private:

	int map_handle_ = -1;			// マップ画像のハンドル
	int icon_handle_ = -1;			// いま いる 場所に 出す 主人公の 絵
	int layer_ = -1;				// マップを 画像の 大きさの まま 描く ための うらの 画面
	std::vector<int> masks_;		// places_ と 同じ 順の マスク画像
	int closeCount_ = 1;
	int cursor_ = 0;				// えらんでいる 場所（places_ の 番号）
	int current_ = -1;				// いま いる 場所（places_ の 番号）
	bool confirm_ = false;			// 「とびますか？」の 確認中
	int confirmCursor_ = 0;			// 0:はい 1:いいえ
	int frame_ = 0;
	std::string message_;			// 下に 出す 一言（とべない ときなど）
	int messageTimer_ = 0;
};
