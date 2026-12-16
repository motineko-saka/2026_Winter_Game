#pragma once
#pragma once
#include <vector>
#include <string>
#include <map>
#include <set>
#include <functional>
#include "../../../Common/Vector2.h"
#include "../../../AppSystem/Application/Application.h"

// 1つのマップデータを表す構造体
struct MapData {
	int width = 0;                          // マップの横マス数
	int height = 0;                         // マップの縦マス数
	std::vector<int> tiles;                 // チップIDの配列（サイズは width * height）
	std::vector<int> groundTiles;		    // 背景（地面）レイヤーのタイル配列
	std::vector<int> objectTiles;		    // オブジェクトレイヤーのタイル配列
};

// ワープ情報を表す構造体
struct WarpData {
	int stageId;
	int x, y;               // 発動するマップのマス座標 (X, Y)
	int nextStageId;	    // 移動先のCSVファイルパス
	int destX, destY;       // 移動先のマップでの出現マス座標 (X, Y)
};

// エンカウント情報を表す構造体
struct EncounterData {
	int stageId;            // 対象ステージID
	int chipNo;             // エンカウント対象のマップチップ番号
	int rate;               // 1歩ごとの遭遇確率(%)
	int monsterId;          // 出現するモンスターの図鑑番号
	int minLv;              // 最小レベル
	int maxLv;              // 最大レベル
	int weight;             // 出現の重み
};

// ステージ情報を表す構造体
struct StageInfo {
	int id;
	std::string groundCsv;
	std::string objectCsv;
	std::string chipImagePath;
	int chipSizeX;
	int chipSizeY;
	int chipNumX;
	int chipNumY;
	std::string name;	// 地名（StageList.csv の9列目。入ったときに画面に出す。空なら出さない）
};

class StageManager
{
public:
	// シングルトン（生成・取得・削除）
	static void CreateInstance(void) { if (instance_ == nullptr) { instance_ = new StageManager(); } };
	static StageManager* GetInstance(void) { return instance_; };
	static void DeleteInstance(void) { if (instance_ != nullptr) { delete instance_; instance_ = nullptr; } }

private:
	// デフォルトコンストラクタをprivateにして、
	// 外部から生成できない様にする
	StageManager(void);
	// デストラクタも同様
	~StageManager(void);

	// コピー・ムーブ操作を禁止
	StageManager(const StageManager&) = delete;
	StageManager& operator=(const StageManager&) = delete;
	StageManager(StageManager&&) = delete;
	StageManager& operator=(StageManager&&) = delete;

	// 下記をコンパイルエラーさせるため 上記を追加
	// SceneManager copy = *SceneManager::GetInstance();
	// SceneManager copied(*SceneManager::GetInstance());
	// SceneManager moved = std::move(*SceneManager::GetInstance());
public:

	void Init(void);								// 初期化
	void Load(void);								// 読み込み
	void LoadEnd(void);							// 読み込み後の処理
	void Update(void);								// 更新
	void Draw(void);								// 描画
	void Release(void);								// 解放

public:

	// ステージリスト（CSV）を読み込む関数
	bool LoadStageList(const std::string& listFilename);

	// 任意のCSVファイルから1層分のマップデータを読み込むヘルパー関数
	bool LoadSingleCsv(const std::string& filename, int& outWidth, int& outHeight, std::vector<int>& outTiles);

	// 任意のCSVファイルから任意のサイズのマップを読み込む関数
	bool LoadMapData(const std::string& filename, MapData& outMap);

	// マップのワープするとこをcsvから読み込む関数
	bool LoadWarpData(const std::string& filename);

	// ステージIDを指定してマップを切り替える
	void ChangeStage(int stageId);

	// プレイヤーの現在位置（ピクセル）からワープを判定する関数
	// 引数に「次のマップファイル名」「移動先の新ピクセル座標」が格納される
	bool CheckWarp(float playerX, float playerY, int& outNextStageId, float& outNewPx, float& outNewPy);

	// エンカウントデータをcsvから読み込む関数
	bool LoadEncounterData(const std::string& filename);

	// プレイヤー位置(ピクセル)からエンカウント判定を行う関数
	// マスが変わった時だけ判定する。遭遇したらモンスター番号とレベルが格納される
	bool CheckEncounter(float playerX, float playerY, int& outMonsterId, int& outLevel);

	// 通行不可チップの定義をcsvから読み込む関数
	bool LoadBlockData(const std::string& filename);

	// ワールド座標(ピクセル)のマスが通行不可か判定する関数
	bool IsBlocked(float worldX, float worldY) const;

	// 四角（ワールド座標の 左・上・右・下）が 通れない マスに 少しでも かかっていれば true
	bool IsAreaBlocked(float left, float top, float right, float bottom) const;

	// ---------- なみのり ----------
	// 水の マス（海・池。チップ 6,7,8,16,17,18,27,28）か。オブジェクトが のっていれば false
	bool IsWaterTile(int tileX, int tileY) const;
	// なみのり中は 水の マスを 通れる（陸にも 上がれる）
	void SetSurfing(bool on) { surfing_ = on; }
	bool IsSurfing(void) const { return surfing_; }

	// ---------- 段差（上から だけ とびおりられる） ----------
	// その マスの 段差の 向き：0=なし 1=下へ 2=左へ 3=右へ（チップ 1010/1013/1014。Tools/make_world_detail.py）
	int GetLedgeDir(int tileX, int tileY) const;

	// デバッグ用：ワールド座標のマスと、そのマスのチップ番号を取得する（マップの外ならfalse）
	bool GetChipNos(float worldX, float worldY, int& outTileX, int& outTileY, int& outGround, int& outObject) const;

	// ---------- 動くチップ（TileAnim.csv） ----------

	// 動くチップの 定義を CSV から 読み込む
	bool LoadTileAnim(const std::string& filename);

	// キャラの 足もと（ワールド座標）を 毎フレーム 知らせる。
	// 足もとの マスが かわって、そこが ふみこむと ゆれる チップ（STEP）なら、ゆれを 始める
	void NotifyStep(float footX, float footY);

	// キャラを 描いた あとに よぶ：足もとが 草むら（FRONT）なら、キャラの 下の ほうを 草で かくす
	//   centerX, centerY … キャラの 中心（ワールド座標）
	//   halfW            … キャラの 絵の 横はばの 半分
	//   coverTop         … 中心から 何ピクセル 下から かくすか
	//   coverBottom      … 中心から 何ピクセル 下まで かくすか（絵の 下はし）
	void DrawFront(int centerX, int centerY, int halfW, int coverTop, int coverBottom);

	// キャラを 描いた あとに よぶ：OVER の チップ（鳥居の 上の 横木 など、下を くぐる もの）を キャラの 上に 描く
	void DrawOver(void);

	// 現在のステージID
	int GetCurrentStageId(void) const { return currentStageId; }

	// ---------- デバッグの「ばしょ いちらん」用 ----------
	std::vector<int> GetStageIds(void) const;				// StageList.csv の ぜんぶの ステージID（小さい順）
	std::string GetStageFile(int stageId) const;			// 地面の CSV の ファイル名（なければ 空）
	std::vector<int> GetWarpTargets(int stageId) const;		// その ステージの とびら・階段の 行き先
	bool FindEntrance(int stageId, int& tileX, int& tileY) const;	// ほかの マップから 入ってきた ときに 立つ マス
	// 四角が マップの 外に はみ出すか（どこでも はいれる モードの ときの 当たり判定）
	bool IsAreaOutside(float left, float top, float right, float bottom) const;

	// 地名（StageList.csv の9列目。なければ空）
	std::string GetStageName(int stageId) const
	{
		auto it = stageListMap.find(stageId);
		return (it != stageListMap.end()) ? it->second.name : std::string();
	}

	// マップチップの大きさ（ピクセル）
	int GetChipSizeX(void) const { return currentChipSizeX; }
	int GetChipSizeY(void) const { return currentChipSizeY; }

	// チップとは別に通行不可にするマス（トレーナーが立っているマスなど）を設定する
	// ステージを切り替えたら、呼び出し側で設定し直すこと
	void SetExtraBlockTiles(const std::vector<std::pair<int, int>>& tiles)
	{
		extraBlockTiles_.clear();
		for (const auto& t : tiles) { extraBlockTiles_.insert(t); }
	}

	// かぎの かかった 扉（扉の チップだが、WarpList.csv に 行き先が ない マス）か
	//   中に 入れない 家（ハリボテの 家）の 扉。通れない マスに なり、調べると ひとこと 出る
	bool IsLockedDoor(int tileX, int tileY) const { return lockedDoorTiles_.count(std::make_pair(tileX, tileY)) > 0; }

	// ---------- パレスの しかけ ----------

	// 床の しかけ（FloorGimmick.csv）
	//   SLIDE … すべる床（入った 向きの まま、ふつうの 床か かべまで すべる）
	//   ARROW … 矢印の 床（風・ベルト。矢印の 向きへ 流される）
	//   STOP  … 流されて きても ここで とまる 床
	enum class FloorMove { NONE, SLIDE, ARROW, STOP };
	bool LoadFloorGimmicks(const std::string& filename);
	// そのマスの 床の しかけ（オブジェクトの チップを 先に 見る）。ARROW なら dx, dy に 流される 向きが 入る
	FloorMove GetFloorMove(int tileX, int tileY, int& dx, int& dy) const;

	// フラグで かわる マス（FlagTile.csv）：条件が なりたつ あいだ、そのマスの チップを おきかえる
	bool LoadFlagTiles(const std::string& filename);
	// 毎フレーム よぶ（かわった ときだけ おきかえる）。check … 条件（Event.csv の 条件欄と 同じ 書き方）が なりたつか
	void ApplyFlagTiles(const std::function<bool(const std::string&)>& check);
private:
	struct FloorGimmick
	{
		FloorMove kind = FloorMove::NONE;
		int dx = 0;
		int dy = 0;
	};
	std::map<int, FloorGimmick> floorGimmicks_;	// チップ番号 → 床の しかけ
	struct FlagTile
	{
		int stage = -1;
		int x = 0;
		int y = 0;
		std::string flag;		// 条件
		int ground = -1;		// なりたつ あいだの 地面の チップ（-1 なら そのまま）
		int object = -1;		// なりたつ あいだの オブジェクトの チップ（-1 なら そのまま、-2 なら なにも おかない）
		int origGround = -2;	// もとの チップ（-2 は まだ おぼえていない）
		int origObject = -2;
	};
	std::vector<FlagTile> flagTiles_;
private:

	// 静的インスタンス
	static StageManager* instance_;

	std::vector<int> mapChipHandle_;        // マップチップのハンドル配列

	MapData currentMap;                     // 現在表示・管理しているマップデータ
	std::vector<WarpData> warpList;         // 現在のマップに存在するワープのリスト

	std::vector<EncounterData> encounterList_;  // エンカウント定義のリスト
	int lastEncTileX_ = -1;                     // 前回エンカウント判定したマス(X)
	int lastEncTileY_ = -1;                     // 前回エンカウント判定したマス(Y)

	// 通行不可チップ（ステージID, チップ番号）。ステージIDが-1なら全ステージ共通
	std::set<std::pair<int, int>> blockSet_;

	// 追加の通行不可マス（マス座標）
	std::set<std::pair<int, int>> extraBlockTiles_;
	bool surfing_ = false;		// なみのり中

	// かぎの かかった 扉の マス（ChangeStage で 作りなおす）
	std::set<std::pair<int, int>> lockedDoorTiles_;
	void BuildLockedDoors(void);

	// 道のオートタイル：地面レイヤーのうち、道のチップを「まわりに合わせた形」に置きかえたもの（描画だけに使う）
	// 通行判定・エンカウント・デバッグ表示は、これまでどおり CSV の番号（currentMap.groundTiles）を使う
	std::vector<int> drawGroundTiles_;
	// 地面の 上に 重ねて 描く チップ（水の 岸など。-1 なら なし）。水は アニメの まま、その 上に 岸を 描く
	std::vector<int> overlayTiles_;
	std::vector<int> overlayTiles2_;	// 2まいめ（水の 岸は 草の 岸と 砂の 岸を べつべつに 重ねる）
	void BuildAutoTiles(void);

	// 動くチップ
	struct TileAnim
	{
		int wait = 8;					// 1コマの 長さ（フレーム。60フレームで 1秒）
		std::vector<int> frames;		// コマ（アニメ画像の 番号）
	};
	std::map<int, TileAnim> loopAnims_;		// いつも くりかえす（チップ番号 → アニメ）
	std::map<int, TileAnim> stepAnims_;		// ふみこんだ ときに 1回だけ（チップ番号 → アニメ）
	std::map<int, std::string> frontImagePaths_;	// 足もとを かくす チップ → 手前に 重ねる 葉っぱの 画像
	std::map<int, int> frontImages_;		// チップ番号 → 葉っぱの 画像ハンドル
	std::set<int> overChips_;				// キャラより 上に 描く オブジェクトの チップ（OVER）
	std::string animSheetPath_;				// アニメの コマを ならべた 画像
	std::vector<int> animHandles_;			// アニメの コマの 画像ハンドル

	struct StepRustle
	{
		int tileX = 0;
		int tileY = 0;
		int startMs = 0;				// ゆれ始めた 時刻（GetNowCount）
	};
	std::vector<StepRustle> rustles_;		// いま ゆれている マス
	int animStartMs_ = 0;					// アニメを 始めた 時刻（GetNowCount）
	int lastStepTileX_ = -1;				// 前の フレームの 足もとの マス
	int lastStepTileY_ = -1;

	void LoadAnimImages(void);				// アニメの 画像を 読み込む（ステージを かえたとき）
	void ReleaseAnimImages(void);
	int GroundChipAt(int tileX, int tileY) const;	// CSV の 地面の チップ番号（マップの外は -1）
	int GetTileHandle(int chipNo, int tileX, int tileY, bool ground);	// アニメを ふくめた 今の コマの 画像

	// 全ステージの情報を保持するマップ（IDをキーにする）
	std::map<int, StageInfo> stageListMap;

	int currentChipSizeX = 32;
	int currentChipSizeY = 32;
	int currentChipNumX = 32;
	int currentChipNumY = 32;

	int currentStageId = 0; // 現在のステージID
};