#include <DxLib.h>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>
#include <stdexcept>
#include "StageManager.h"
#include <algorithm>
#include "../../../Utility/Utility.h"
#include "../../../AppSystem/Camera/Camera2D.h"

namespace
{
	// 水の チップ（BlockList.csv の「水」と おなじ。海・浜の ふち）
	bool IsWaterChipNo(int chipNo)
	{
		switch (chipNo)
		{
		case 6: case 7: case 8: case 16: case 17: case 18: case 27: case 28:
			return true;
		default:
			return false;
		}
	}
}

StageManager* StageManager::instance_ = nullptr;

namespace
{
	// ---------- 道のオートタイル ----------
	// マップには これまでどおり 道のチップ（下の SAND_GRASS / SAND_CONCRETE）を ぬっておけば、
	// 読み込んだときに まわりの マスを見て、つながった形のチップ（47まい）に 自動で 置きかえる。
	// 47まいの チップは mapchip1.png の 200～246（草のふち）と 250～296（コンクリートのふち）。

	// 草のふちの 道（この番号の どれを ぬっても 同じ あつかい）
	const int SAND_GRASS[] = { 0, 1, 2, 10, 11, 12, 20, 21, 22 };
	// コンクリートのふちの 道
	const int SAND_CONCRETE[] = { 3, 4, 5, 13, 14, 15, 23, 24, 25 };
	// 道と つながる（あいだに ふちを 描かない）チップ：水・浜
	const int CONNECT_CHIPS[] = { 6, 7, 8, 16, 17, 18, 27, 28 };

	const int AUTO_TILE_GRASS_BASE = 200;		// 草のふちの 47まいの 先頭の番号
	const int AUTO_TILE_CONCRETE_BASE = 250;	// コンクリートのふちの 47まいの 先頭の番号
	const int AUTO_TILE_COUNT = 47;

	// 家の 扉の チップ（BlockList.csv では 通れる。乗ると WarpList.csv の 行き先へ ワープする）
	//   行き先が 書かれていない 扉は「かぎの かかった 扉」として 通れなくする（StageManager::BuildLockedDoors）
	const int HOUSE_DOOR_CHIPS[] = { 125, 128, 141, 142, 155, 156, 187 };
	bool IsHouseDoorChip(int chip)
	{
		for (int c : HOUSE_DOOR_CHIPS)
		{
			if (c == chip)
			{
				return true;
			}
		}
		return false;
	}

	// ---------- 街の外壁 ----------
	// 300～346 の どれを ぬっても、まわりの 壁に あわせた 形（町がわに 正面が 見える）に 置きかえる
	const int WALL_BASE = 300;

	// ---------- 橋 ----------
	// 東西に わたる 橋：350～353（350 てすり両方 / 351 北だけ / 352 南だけ / 353 なし）
	// 南北に わたる 橋：354～357（354 てすり両方 / 355 西だけ / 356 東だけ / 357 なし）
	// どれを ぬっても、となりが 同じ 向きの 橋でない がわに てすりが つく
	const int BRIDGE_H_BASE = 350;
	const int BRIDGE_V_BASE = 354;
	const int BRIDGE_VARIANTS = 4;

	// ---------- 見た目を なおす 追加チップ（Tools/make_edge_chips.py で 作る） ----------
	const int PAVE_ROAD = 730;			// 石だたみの 道 → 740～786（まわりに 縁石）
	const int DUNE_ROAD = 731;			// 砂の 上の 道 → 790～836（ふちが やわらかい）
	const int PAVE_BASE = 740;
	const int DUNE_BASE = 790;
	const int WHEAT = 368;				// はたけ → 840～886（まわりに 土の ふち）
	const int WHEAT_BASE = 840;
	const int SHORE_GRASS_BASE = 890;	// 水の 上に 重ねる 草の 岸
	const int SHORE_SAND_BASE = 940;	// 水の 上に 重ねる 砂の 岸
	// 追加の かべ：どれを ぬっても、町の かべと 同じ しくみで 形が きまる（同じ 種類の かべ どうしで つながる）
	//   1050 さがん（遺跡・ピラミッド） 1200 どうくつの いわ  1250 がけ（草地）  1300 ゆきの がけ  1350 こおりの かべ
	const int EXTRA_WALL_BASES[] = { 1050, 1200, 1250, 1300, 1350 };
	// 岸を つける 水
	const int WATER_CHIPS[] = { 6, 7, 8 };
	// 水と つながる（岸を 描かない）チップ：水・浜・桟橋・はしご
	const int WATER_LIKE[] = { 6, 7, 8, 16, 17, 18, 27, 28, 9, 19, 26, 29 };
	// となりが これなら 砂の 岸に する（道・砂地）
	const int SANDY[] = { 0, 1, 2, 10, 11, 12, 20, 21, 22, 3, 4, 5, 13, 14, 15, 23, 24, 25, 731, 367 };

	// となりの マスの ビット（そのマスが 道と つながるなら 1）
	enum : int
	{
		DIR_N = 1, DIR_E = 2, DIR_S = 4, DIR_W = 8,
		DIR_NE = 16, DIR_SE = 32, DIR_SW = 64, DIR_NW = 128,
	};

	template <size_t N>
	bool Contains(const int (&list)[N], int chip)
	{
		return std::find(std::begin(list), std::end(list), chip) != std::end(list);
	}

	bool IsSandGrass(int chip) { return Contains(SAND_GRASS, chip); }
	bool IsSandConcrete(int chip) { return Contains(SAND_CONCRETE, chip); }
	bool IsWall(int chip) { return chip >= WALL_BASE && chip < WALL_BASE + AUTO_TILE_COUNT; }
	// 追加の かべなら その 先頭の 番号、ちがえば -1
	int ExtraWallBase(int chip)
	{
		for (int base : EXTRA_WALL_BASES)
		{
			if (chip >= base && chip < base + AUTO_TILE_COUNT) return base;
		}
		return -1;
	}
	bool IsBridgeH(int chip) { return chip >= BRIDGE_H_BASE && chip < BRIDGE_H_BASE + BRIDGE_VARIANTS; }
	bool IsBridgeV(int chip) { return chip >= BRIDGE_V_BASE && chip < BRIDGE_V_BASE + BRIDGE_VARIANTS; }
	bool ConnectsToRoad(int chip)
	{
		return IsSandGrass(chip) || IsSandConcrete(chip) || chip == PAVE_ROAD || chip == DUNE_ROAD
			|| Contains(CONNECT_CHIPS, chip) || IsBridgeH(chip) || IsBridgeV(chip);
	}
	// マップの外（-2）・水・浜・橋は 水と つながっている あつかい
	bool IsWaterLike(int chip) { return chip == -2 || Contains(WATER_LIKE, chip) || IsBridgeH(chip) || IsBridgeV(chip); }

	// 橋の てすり：side1（北か西）・side2（南か東）に てすりが あるか → 4まいの 何番目か
	int BridgeVariant(bool side1, bool side2)
	{
		if (side1 && side2) return 0;
		if (side1) return 1;
		if (side2) return 2;
		return 3;
	}

	// ななめの マスは、となりの 2マスが どちらも つながっているときだけ 形に えいきょうする
	int ReduceMask(int m)
	{
		if (!((m & DIR_N) && (m & DIR_E))) m &= ~DIR_NE;
		if (!((m & DIR_S) && (m & DIR_E))) m &= ~DIR_SE;
		if (!((m & DIR_S) && (m & DIR_W))) m &= ~DIR_SW;
		if (!((m & DIR_N) && (m & DIR_W))) m &= ~DIR_NW;
		return m;
	}

	// fromMs から 今までに 何フレーム（60 で 1秒）たったか
	//   GetNowCount は PC を 起動してからの ミリ秒なので、そのまま 60 を かけると int を こえる。
	//   unsigned で 引き算して（一周しても 正しい 差になる）、long long で 計算する
	long long ElapsedFrames(int fromMs)
	{
		const unsigned int diff = static_cast<unsigned int>(GetNowCount()) - static_cast<unsigned int>(fromMs);
		return static_cast<long long>(diff) * 60 / 1000;
	}

	// ビットの くみあわせ → 47まいの 何番目か（チップ画像を作った ツールと 同じ ならび：小さい順）
	int AutoTileIndex(int mask)
	{
		static std::vector<int> table;
		if (table.empty())
		{
			std::vector<int> masks;
			for (int m = 0; m < 256; m++)
			{
				masks.push_back(ReduceMask(m));
			}
			std::sort(masks.begin(), masks.end());
			masks.erase(std::unique(masks.begin(), masks.end()), masks.end());
			table.assign(256, 0);
			for (int i = 0; i < static_cast<int>(masks.size()); i++)
			{
				table[masks[i]] = i;
			}
		}
		return table[ReduceMask(mask) & 0xFF];
	}
}

StageManager::StageManager()
{
	// 初期状態では空にしておく
	mapChipHandle_.clear();
}

StageManager::~StageManager()
{
}

void StageManager::Init()
{
	Load();

	// マップデータを読み込む
	LoadStageList("Data/Map/Mapcsv/StageList.csv");

	// ワープデータを読み込む
	LoadWarpData("Data/Map/Mapcsv/WarpList.csv");

	// エンカウントデータを読み込む
	LoadEncounterData("Data/CSVData/EncounterList.csv");

	// 通行不可チップを読み込む
	LoadBlockData("Data/Map/Mapcsv/BlockList.csv");

	// 動くチップ（草むら・海）を読み込む（ファイルが なければ 動かないだけ）
	LoadTileAnim("Data/Map/Mapcsv/TileAnim.csv");

	// パレスの しかけ（すべる床・矢印の 床 / フラグで かわる マス）。ファイルが なければ なにも しない
	LoadFloorGimmicks("Data/Map/Mapcsv/FloorGimmick.csv");
	LoadFlagTiles("Data/Map/Mapcsv/FlagTile.csv");

	ChangeStage(0);
}

void StageManager::Load()
{
}

void StageManager::LoadEnd()
{
	Init();
}

void StageManager::Update()
{

}

void StageManager::Draw()
{
	// 背景を黒で塗りつぶす
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, GetColor(0, 0, 0), true);

	// 現在のマップのサイズに合わせて描画ループを回す
	for (int y = 0; y < currentMap.height; y++)
	{
		for (int x = 0; x < currentMap.width; x++)
		{
			int index = y * currentMap.width + x;
			// 定数ではなく現在のチップサイズを使う
			int px = x * currentChipSizeX;
			int py = y * currentChipSizeY;

			// まず「背景（地面）」レイヤーを描画（道は オートタイルで 置きかえた 番号）
			const std::vector<int>& ground = (drawGroundTiles_.size() == currentMap.groundTiles.size())
				? drawGroundTiles_ : currentMap.groundTiles;
			if (index < ground.size())
			{
				int chipNo = ground[index];
				if (chipNo >= 0 && chipNo < mapChipHandle_.size())
				{
					// 動くチップは CSV の 番号で さがす（道の オートタイルは 動かない）
					const int handle = (chipNo == currentMap.groundTiles[index])
						? GetTileHandle(chipNo, x, y, true) : mapChipHandle_[chipNo];
					if (handle != -1) {
						DrawGraph(
							Camera2D::GetInstance()->WorldToScreenX(px),
							Camera2D::GetInstance()->WorldToScreenY(py),
							handle,
							true);
					}
				}
			}

			// 水の 岸など、地面の 上に 重ねる チップ
			for (const std::vector<int>* layer : { &overlayTiles_, &overlayTiles2_ })
			{
				if (index >= layer->size()) continue;
				const int over = (*layer)[index];
				if (over >= 0 && over < static_cast<int>(mapChipHandle_.size()) && mapChipHandle_[over] != -1)
				{
					DrawGraph(
						Camera2D::GetInstance()->WorldToScreenX(px),
						Camera2D::GetInstance()->WorldToScreenY(py),
						mapChipHandle_[over],
						true);
				}
			}

			// その上から「オブジェクト」レイヤーを重ねて描画 
			if (index < currentMap.objectTiles.size())
			{
				int objChipNo = currentMap.objectTiles[index];
				if (objChipNo >= 0 && objChipNo < mapChipHandle_.size() && overChips_.count(objChipNo) == 0)
				{
					const int handle = GetTileHandle(objChipNo, x, y, false);
					if (handle != -1) {
						DrawGraph(
							Camera2D::GetInstance()->WorldToScreenX(px),
							Camera2D::GetInstance()->WorldToScreenY(py),
							handle,
							true);
					}
				}
			}
		}
	}
}

void StageManager::Release()
{
	for (int handle : mapChipHandle_) {
		if (handle != -1) {
			DeleteGraph(handle);
		}
	}
	mapChipHandle_.clear();
	ReleaseAnimImages();
}

bool StageManager::LoadStageList(const std::string& listFilename)
{
	std::ifstream ifs(listFilename);
	if (!ifs) {
		MessageBoxA(NULL, "ステージリストファイルが開けませんでした", "エラー", MB_OK);
		return false;
	}

	stageListMap.clear();
	std::string line;
	while (getline(ifs, line)) {
		if (line.empty() || line[0] == '#') continue; // コメント行スキップ

		std::vector<std::string> strSplit = Utility::Split(line, ',');
		if (strSplit.size() >= 8) {
			StageInfo info;
			info.id = std::stoi(strSplit[0]);
			info.groundCsv = strSplit[1];
			info.objectCsv = strSplit[2];
			info.chipImagePath = strSplit[3];
			info.chipSizeX = std::stoi(strSplit[4]);
			info.chipSizeY = std::stoi(strSplit[5]);
			info.chipNumX = std::stoi(strSplit[6]);
			info.chipNumY = std::stoi(strSplit[7]);
			info.name = (strSplit.size() >= 9) ? strSplit[8] : "";
			if (!info.name.empty() && info.name.back() == '\r')
			{
				info.name.pop_back();
			}

			stageListMap[info.id] = info;
		}
	}
	return true;
}

bool StageManager::LoadSingleCsv(const std::string& filename, int& outWidth, int& outHeight, std::vector<int>& outTiles)
{
	std::ifstream ifs(filename);
	if (!ifs) return false;

	std::string line;
	std::vector<std::vector<int>> tempGrid;

	while (getline(ifs, line)) {
		if (line.empty()) continue;

		std::vector<std::string> strSplit = Utility::Split(line, ',');
		std::vector<int> rowData;
		for (const auto& valStr : strSplit) {
			rowData.push_back(std::stoi(valStr));
		}
		tempGrid.push_back(rowData);
	}

	outHeight = static_cast<int>(tempGrid.size());
	if (outHeight == 0) return false;
	outWidth = static_cast<int>(tempGrid[0].size());

	outTiles.clear();
	outTiles.resize(outWidth * outHeight);

	for (int y = 0; y < outHeight; y++) {
		for (int x = 0; x < outWidth; x++) {
			outTiles[y * outWidth + x] = tempGrid[y][x];
		}
	}
	return true;
}

bool StageManager::LoadMapData(const std::string& filename, MapData& outMap)
{
	// 背景（地面）レイヤーのCSVを読み込む
	if (!LoadSingleCsv(filename, outMap.width, outMap.height, outMap.groundTiles)) {
		std::string err_msg = "背景マップファイルが開けませんでした: " + filename;
		MessageBoxA(NULL, err_msg.c_str(), "エラー", MB_OK);
		return false;
	}

	// オブジェクトレイヤーのCSVファイルパスを自動生成して読み込む
	std::string objFilename = filename;
	size_t dotPos = objFilename.find_last_of('.');
	if (dotPos != std::string::npos) {
		objFilename.insert(dotPos, "_object");
	}

	// オブジェクト用CSVの読み込み（ファイルがなくてもクラッシュしないようチェック）
	int objW, objH;
	LoadSingleCsv(objFilename, objW, objH, outMap.objectTiles);

	return true;
}

bool StageManager::LoadWarpData(const std::string& filename)
{
	warpList.clear();
	std::ifstream ifs = std::ifstream(filename);
	if (!ifs) return false;

	std::string line;
	while (getline(ifs, line)) {
		if (line.empty() || line[0] == '#') continue;

		std::vector<std::string> strSplit = Utility::Split(line, ',');
		if (strSplit.size() >= 6) {
			WarpData warp;
			warp.stageId = std::stoi(strSplit[0]);     // ステージID
			warp.x = std::stoi(strSplit[1]);           // ワープ元X
			warp.y = std::stoi(strSplit[2]);           // ワープ元Y
			warp.nextStageId = std::stoi(strSplit[3]); // 移動先ステージID
			warp.destX = std::stoi(strSplit[4]);       // 移動先X
			warp.destY = std::stoi(strSplit[5]);       // 移動先Y
			warpList.push_back(warp);
		}
	}
	return true;
}

void StageManager::ChangeStage(int stageId)
{
	if (stageListMap.find(stageId) == stageListMap.end()) {
		MessageBoxA(NULL, "指定されたステージIDが見つかりません", "エラー", MB_OK);
		return;
	}

	currentStageId = stageId;

	// ステージ情報を取得
	StageInfo info = stageListMap[stageId];

	// ここで先にチップサイズなどの変数を更新しておく
	currentChipSizeX = info.chipSizeX;
	currentChipSizeY = info.chipSizeY;
	currentChipNumX = info.chipNumX;
	currentChipNumY = info.chipNumY;

	// 古い画像を解放し、新しい分割数に合わせて配列サイズを確保
	Release();
	int allNum = currentChipNumX * currentChipNumY;
	mapChipHandle_.resize(allNum, -1);

	// 動的なサイズと分割数で画像をロード
	int err = LoadDivGraph(info.chipImagePath.c_str(), allNum,
		currentChipNumX, currentChipNumY,
		currentChipSizeX, currentChipSizeY, mapChipHandle_.data());
	if (err == -1) {
		MessageBoxA(NULL, "マップチップ画像の読み込みに失敗しました", "エラー", MB_OK);
	}

	// 動くチップの 画像（チップの 大きさに あわせて 切り分ける）
	LoadAnimImages();
	animStartMs_ = GetNowCount();
	rustles_.clear();
	lastStepTileX_ = -1;
	lastStepTileY_ = -1;

	// 背景（地面）CSVの読み込み
	MapData newMap;
	if (!LoadSingleCsv(info.groundCsv, newMap.width, newMap.height, newMap.groundTiles)) {
		MessageBoxA(NULL, "背景マップCSVの読み込みに失敗しました", "エラー", MB_OK);
		return;
	}

	// オブジェクトCSVの読み込み
	int objW, objH;
	LoadSingleCsv(info.objectCsv, objW, objH, newMap.objectTiles);

	currentMap = newMap;

	// 道の形を まわりに 合わせる
	BuildAutoTiles();

	// フラグで かわる マスは、あたらしい マップで もとの チップを おぼえなおす
	for (FlagTile& f : flagTiles_)
	{
		f.origGround = -2;
		f.origObject = -2;
	}

	// エンカウント判定のマス記憶をリセット
	lastEncTileX_ = -1;
	lastEncTileY_ = -1;

	// 行き先の ない 扉（ハリボテの 家）を 通れなく する
	BuildLockedDoors();
}

void StageManager::BuildLockedDoors(void)
{
	lockedDoorTiles_.clear();
	for (int y = 0; y < currentMap.height; y++)
	{
		for (int x = 0; x < currentMap.width; x++)
		{
			const int index = y * currentMap.width + x;
			const int groundNo = (index < static_cast<int>(currentMap.groundTiles.size())) ? currentMap.groundTiles[index] : -1;
			const int objectNo = (index < static_cast<int>(currentMap.objectTiles.size())) ? currentMap.objectTiles[index] : -1;
			if (!IsHouseDoorChip(groundNo) && !IsHouseDoorChip(objectNo))
			{
				continue;
			}
			// WarpList.csv に この マスからの 行き先が あれば、ふつうの 扉（乗ると 中へ）
			bool hasWarp = false;
			for (const auto& warp : warpList)
			{
				if (warp.stageId == currentStageId && warp.x == x && warp.y == y)
				{
					hasWarp = true;
					break;
				}
			}
			if (!hasWarp)
			{
				lockedDoorTiles_.insert(std::make_pair(x, y));
			}
		}
	}
}

bool StageManager::CheckWarp(float playerX, float playerY, int& outNextStageId, float& outNewPx, float& outNewPy)
{
	int tileX = static_cast<int>(playerX) / currentChipSizeX;
	int tileY = static_cast<int>(playerY) / currentChipSizeY;

	for (const auto& warp : warpList) {
		// 「現在のステージID」かつ「指定の座標」に一致するものを探す
		if (warp.stageId == currentStageId && warp.x == tileX && warp.y == tileY) {
			outNextStageId = warp.nextStageId;
			// 行き先の マスの まんなかに 立つ（角だと 見た目が 4マスに またがる）
			outNewPx = static_cast<float>(warp.destX * currentChipSizeX + currentChipSizeX / 2);
			outNewPy = static_cast<float>(warp.destY * currentChipSizeY + currentChipSizeY / 2);
			return true;
		}
	}
	return false;
}

bool StageManager::LoadEncounterData(const std::string& filename)
{
	encounterList_.clear();
	std::ifstream ifs(filename);
	if (!ifs) return false;

	std::string line;
	while (getline(ifs, line)) {
		if (line.empty() || line[0] == '#') continue;

		std::vector<std::string> s = Utility::Split(line, ',');
		if (s.size() >= 7) {
			EncounterData e;
			e.stageId = std::stoi(s[0]);
			e.chipNo = std::stoi(s[1]);
			e.rate = std::stoi(s[2]);
			e.monsterId = std::stoi(s[3]);
			e.minLv = std::stoi(s[4]);
			e.maxLv = std::stoi(s[5]);
			e.weight = std::stoi(s[6]);
			encounterList_.push_back(e);
		}
	}
	return true;
}

bool StageManager::CheckEncounter(float playerX, float playerY, int& outMonsterId, int& outLevel)
{
	int tileX = static_cast<int>(playerX) / currentChipSizeX;
	int tileY = static_cast<int>(playerY) / currentChipSizeY;

	// 同じマスにいる間は判定しない(1歩につき1回)
	if (tileX == lastEncTileX_ && tileY == lastEncTileY_) return false;
	lastEncTileX_ = tileX;
	lastEncTileY_ = tileY;

	if (tileX < 0 || tileY < 0 || tileX >= currentMap.width || tileY >= currentMap.height) return false;

	int index = tileY * currentMap.width + tileX;
	int groundNo = (index < currentMap.groundTiles.size()) ? currentMap.groundTiles[index] : -1;
	int objectNo = (index < currentMap.objectTiles.size()) ? currentMap.objectTiles[index] : -1;

	// このステージ・このチップに該当する行を集める
	std::vector<const EncounterData*> candidates;
	int totalWeight = 0;
	for (const auto& e : encounterList_) {
		if (e.stageId == currentStageId && (e.chipNo == groundNo || e.chipNo == objectNo)) {
			candidates.push_back(&e);
			totalWeight += e.weight;
		}
	}
	if (candidates.empty() || totalWeight <= 0) return false;

	// 確率判定
	if (GetRand(99) >= candidates[0]->rate) return false;

	// 重み付き抽選
	int r = GetRand(totalWeight - 1);
	for (const auto* e : candidates) {
		if (r < e->weight) {
			outMonsterId = e->monsterId;
			outLevel = e->minLv + GetRand(e->maxLv - e->minLv);
			return true;
		}
		r -= e->weight;
	}
	return false;
}

bool StageManager::LoadBlockData(const std::string& filename)
{
	blockSet_.clear();
	std::ifstream ifs(filename);
	if (!ifs) return false;

	std::string line;
	while (getline(ifs, line)) {
		if (line.empty() || line[0] == '#') continue;

		std::vector<std::string> s = Utility::Split(line, ',');
		if (s.size() >= 2) {
			try {
				int stageId = std::stoi(s[0]);	// -1なら全ステージ共通
				int chipNo = std::stoi(s[1]);
				blockSet_.insert(std::make_pair(stageId, chipNo));
			}
			catch (const std::exception&) {
				// 「1,」のように数字になっていない行は読み飛ばす
			}
		}
	}
	return true;
}

bool StageManager::IsBlocked(float worldX, float worldY) const
{
	// マップの外を通行不可にするか（マップから出したくなければtrue）
	static const bool BLOCK_OUTSIDE_MAP = true;

	// マップの外（負の座標は0に丸められてしまうので先に弾く）
	if (worldX < 0.0f || worldY < 0.0f) return BLOCK_OUTSIDE_MAP;

	int tileX = static_cast<int>(worldX) / currentChipSizeX;
	int tileY = static_cast<int>(worldY) / currentChipSizeY;
	if (tileX >= currentMap.width || tileY >= currentMap.height) return BLOCK_OUTSIDE_MAP;

	// トレーナーなどが立っているマスは通れない
	if (extraBlockTiles_.count(std::make_pair(tileX, tileY)) > 0) return true;

	// 行き先の ない 扉（中に 入れない 家）は 通れない
	if (lockedDoorTiles_.count(std::make_pair(tileX, tileY)) > 0) return true;

	int index = tileY * currentMap.width + tileX;
	int groundNo = (index < currentMap.groundTiles.size()) ? currentMap.groundTiles[index] : -1;
	int objectNo = (index < currentMap.objectTiles.size()) ? currentMap.objectTiles[index] : -1;

	// 地面レイヤー・オブジェクトレイヤーのどちらかが通行不可チップなら通れない
	for (int chipNo : { groundNo, objectNo }) {
		if (chipNo < 0) continue;
		if (surfing_ && IsWaterChipNo(chipNo)) continue;	// なみのり中は 水の 上を すすめる
		if (blockSet_.count(std::make_pair(currentStageId, chipNo)) > 0) return true;
		if (blockSet_.count(std::make_pair(-1, chipNo)) > 0) return true;
	}
	return false;
}

int StageManager::GetLedgeDir(int tileX, int tileY) const
{
	if (tileX < 0 || tileY < 0 || tileX >= currentMap.width || tileY >= currentMap.height) return 0;
	const size_t index = static_cast<size_t>(tileY * currentMap.width + tileX);
	for (int chipNo : { (index < currentMap.objectTiles.size()) ? currentMap.objectTiles[index] : -1,
		(index < currentMap.groundTiles.size()) ? currentMap.groundTiles[index] : -1 }) {
		if (chipNo == 1010) return 1;	// 下へ
		if (chipNo == 1013) return 2;	// 左へ
		if (chipNo == 1014) return 3;	// 右へ
	}
	return 0;
}

bool StageManager::IsWaterTile(int tileX, int tileY) const
{
	if (tileX < 0 || tileY < 0 || tileX >= currentMap.width || tileY >= currentMap.height) return false;
	const size_t index = static_cast<size_t>(tileY * currentMap.width + tileX);
	const int groundNo = (index < currentMap.groundTiles.size()) ? currentMap.groundTiles[index] : -1;
	const int objectNo = (index < currentMap.objectTiles.size()) ? currentMap.objectTiles[index] : -1;
	if (objectNo >= 0 && !IsWaterChipNo(objectNo)) return false;	// 岩や 木が のっている
	if (extraBlockTiles_.count(std::make_pair(tileX, tileY)) > 0) return false;	// 人が いる
	return IsWaterChipNo(groundNo);
}

bool StageManager::IsAreaBlocked(float left, float top, float right, float bottom) const
{
	// 四角の 中を マスの 大きさより 細かい 間かくで しらべる（四すみ と、マスより 大きい ときの あいだ）
	const float stepX = (std::max)(1.0f, (std::min)(static_cast<float>(currentChipSizeX), right - left));
	const float stepY = (std::max)(1.0f, (std::min)(static_cast<float>(currentChipSizeY), bottom - top));
	for (float y = top; ; y += stepY)
	{
		const float yy = (std::min)(y, bottom);
		for (float x = left; ; x += stepX)
		{
			const float xx = (std::min)(x, right);
			if (IsBlocked(xx, yy))
			{
				return true;
			}
			if (xx >= right)
			{
				break;
			}
		}
		if (yy >= bottom)
		{
			break;
		}
	}
	return false;
}

std::vector<int> StageManager::GetStageIds(void) const
{
	std::vector<int> ids;
	for (const auto& s : stageListMap)
	{
		ids.push_back(s.first);
	}
	std::sort(ids.begin(), ids.end());
	return ids;
}

std::string StageManager::GetStageFile(int stageId) const
{
	auto it = stageListMap.find(stageId);
	return (it != stageListMap.end()) ? it->second.groundCsv : std::string();
}

std::vector<int> StageManager::GetWarpTargets(int stageId) const
{
	std::vector<int> out;
	for (const auto& warp : warpList)
	{
		if (warp.stageId == stageId && warp.nextStageId != stageId)
		{
			out.push_back(warp.nextStageId);
		}
	}
	return out;
}

bool StageManager::FindEntrance(int stageId, int& tileX, int& tileY) const
{
	for (const auto& warp : warpList)
	{
		if (warp.nextStageId == stageId && warp.stageId != stageId)
		{
			tileX = warp.destX;
			tileY = warp.destY;
			return true;
		}
	}
	return false;
}

bool StageManager::IsAreaOutside(float left, float top, float right, float bottom) const
{
	return left < 0.0f || top < 0.0f
		|| right >= static_cast<float>(currentMap.width * currentChipSizeX)
		|| bottom >= static_cast<float>(currentMap.height * currentChipSizeY);
}

bool StageManager::GetChipNos(float worldX, float worldY, int& outTileX, int& outTileY, int& outGround, int& outObject) const
{
	outTileX = -1;
	outTileY = -1;
	outGround = -1;
	outObject = -1;

	if (worldX < 0.0f || worldY < 0.0f) return false;

	int tileX = static_cast<int>(worldX) / currentChipSizeX;
	int tileY = static_cast<int>(worldY) / currentChipSizeY;
	outTileX = tileX;
	outTileY = tileY;
	if (tileX >= currentMap.width || tileY >= currentMap.height) return false;

	int index = tileY * currentMap.width + tileX;
	if (index < currentMap.groundTiles.size()) outGround = currentMap.groundTiles[index];
	if (index < currentMap.objectTiles.size()) outObject = currentMap.objectTiles[index];
	return true;
}

void StageManager::BuildAutoTiles(void)
{
	drawGroundTiles_ = currentMap.groundTiles;
	overlayTiles_.clear();
	overlayTiles2_.clear();

	const int w = currentMap.width;
	const int h = currentMap.height;
	if (static_cast<int>(drawGroundTiles_.size()) < w * h)
	{
		return;
	}

	// チップ画像に その番号が なければ 置きかえない（CSV の 番号のまま 描く）
	const int chipCount = static_cast<int>(mapChipHandle_.size());
	const bool hasRoad = chipCount >= AUTO_TILE_CONCRETE_BASE + AUTO_TILE_COUNT;
	const bool hasWall = chipCount >= WALL_BASE + AUTO_TILE_COUNT;
	const bool hasBridge = chipCount >= BRIDGE_V_BASE + BRIDGE_VARIANTS;
	const bool hasExtra = chipCount >= SHORE_SAND_BASE + AUTO_TILE_COUNT;	// 追加チップ（730番～）が あるか
	overlayTiles_.assign(static_cast<size_t>(w) * h, -1);
	overlayTiles2_.assign(static_cast<size_t>(w) * h, -1);

	// マップの外は -2（「つながっている」あつかいに するため、ふつうの チップと 区別する）
	auto chipAt = [&](int x, int y) {
		return (x < 0 || y < 0 || x >= w || y >= h) ? -2 : currentMap.groundTiles[y * w + x];
	};

	struct Dir { int dx; int dy; int bit; };
	static const Dir DIRS[8] =
	{
		{ 0, -1, DIR_N }, { 1, 0, DIR_E }, { 0, 1, DIR_S }, { -1, 0, DIR_W },
		{ 1, -1, DIR_NE }, { 1, 1, DIR_SE }, { -1, 1, DIR_SW }, { -1, -1, DIR_NW },
	};

	for (int y = 0; y < h; y++)
	{
		for (int x = 0; x < w; x++)
		{
			const int chip = currentMap.groundTiles[y * w + x];
			int& out = drawGroundTiles_[y * w + x];

			// 橋：となりが 同じ 向きの 橋でない がわに てすり（マップの外には つけない）
			if (hasBridge && IsBridgeH(chip))
			{
				const int n = chipAt(x, y - 1);
				const int s = chipAt(x, y + 1);
				out = BRIDGE_H_BASE + BridgeVariant(n != -2 && !IsBridgeH(n), s != -2 && !IsBridgeH(s));
				continue;
			}
			if (hasBridge && IsBridgeV(chip))
			{
				const int wv = chipAt(x - 1, y);
				const int ev = chipAt(x + 1, y);
				out = BRIDGE_V_BASE + BridgeVariant(wv != -2 && !IsBridgeV(wv), ev != -2 && !IsBridgeV(ev));
				continue;
			}

			// 追加チップ：石だたみ・砂の 道・はたけ・水の 岸
			if (hasExtra)
			{
				// connected(n) が true の となりと つながる 形の 番号
				auto maskOf = [&](auto connected) {
					int m = 0;
					for (const Dir& d : DIRS)
					{
						if (connected(chipAt(x + d.dx, y + d.dy))) m |= d.bit;
					}
					return m;
				};
				if (chip == PAVE_ROAD)
				{
					out = PAVE_BASE + AutoTileIndex(maskOf([](int n) { return n == -2 || ConnectsToRoad(n) || IsWall(n); }));
					continue;
				}
				if (chip == DUNE_ROAD)
				{
					out = DUNE_BASE + AutoTileIndex(maskOf([](int n) { return n == -2 || ConnectsToRoad(n); }));
					continue;
				}
				if (chip == WHEAT)
				{
					out = WHEAT_BASE + AutoTileIndex(maskOf([](int n) { return n == -2 || n == WHEAT; }));
					continue;
				}
				if (Contains(WATER_CHIPS, chip))
				{
					// 岸は 向きごとに となりに あわせる：草の となりは 草の 岸、道・砂地の となりは 砂の 岸
					// （草の 岸と 砂の 岸を べつべつに 作って 重ねる。とうめいな ところは 水が 見える）
					const int mg = maskOf([](int n) { return IsWaterLike(n) || Contains(SANDY, n); });
					const int ms = maskOf([](int n) { return IsWaterLike(n) || !Contains(SANDY, n); });
					if (mg != 0xFF) overlayTiles_[y * w + x] = SHORE_GRASS_BASE + AutoTileIndex(mg);
					if (ms != 0xFF) overlayTiles2_[y * w + x] = SHORE_SAND_BASE + AutoTileIndex(ms);
					continue;	// 水は アニメの まま 描く（置きかえない）
				}
			}

			// 道と 壁：まわり 8マスで 47まいから えらぶ
			const int extraBase = ExtraWallBase(chip);
			const bool ruin = (extraBase >= 0) && (chipCount >= extraBase + AUTO_TILE_COUNT);
			const bool wall = (hasWall && IsWall(chip)) || ruin;
			const bool grass = hasRoad && IsSandGrass(chip);
			const bool concrete = hasRoad && IsSandConcrete(chip);
			if (!wall && !grass && !concrete)
			{
				continue;
			}

			int mask = 0;
			for (const Dir& d : DIRS)
			{
				const int n = chipAt(x + d.dx, y + d.dy);
				// マップの外は つながっている あつかい（はしに ふちを 描かない）
				const bool connected = (n == -2) || (wall ? (ruin ? ExtraWallBase(n) == extraBase : IsWall(n)) : ConnectsToRoad(n));
				if (connected)
				{
					mask |= d.bit;
				}
			}
			const int base = ruin ? extraBase : (wall ? WALL_BASE : (grass ? AUTO_TILE_GRASS_BASE : AUTO_TILE_CONCRETE_BASE));
			out = base + AutoTileIndex(mask);
		}
	}
}

// =============================================================
// 動くチップ（草むらの そよぎ・ふみこんだ ときの ゆれ・海の ゆらめき）
// =============================================================

bool StageManager::LoadTileAnim(const std::string& filename)
{
	loopAnims_.clear();
	stepAnims_.clear();
	frontImagePaths_.clear();
	overChips_.clear();
	animSheetPath_.clear();

	std::ifstream ifs(filename);
	if (!ifs) return false;

	std::string line;
	while (getline(ifs, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty() || line[0] == '#') continue;

		std::vector<std::string> s = Utility::Split(line, ',');
		if (s.size() < 2 || s[0].empty()) continue;
		const std::string& type = s[0];

		try {
			if (type == "SHEET") {
				// SHEET,画像のパス
				animSheetPath_ = s[1];
			}
			else if (type == "OVER") {
				// OVER,チップ番号,チップ番号,...（オブジェクトレイヤーの チップを キャラより 上に 描く）
				for (size_t i = 1; i < s.size(); i++) {
					if (!s[i].empty()) overChips_.insert(std::stoi(s[i]));
				}
			}
			else if (type == "FRONT" && s.size() >= 3) {
				// FRONT,チップ番号,手前に 重ねる 画像
				frontImagePaths_[std::stoi(s[1])] = s[2];
			}
			else if ((type == "LOOP" || type == "STEP") && s.size() >= 4) {
				// LOOP（または STEP）,チップ番号,1コマの長さ,コマ,コマ,...
				TileAnim anim;
				anim.wait = (std::max)(1, std::stoi(s[2]));
				for (size_t i = 3; i < s.size(); i++) {
					if (!s[i].empty()) anim.frames.push_back(std::stoi(s[i]));
				}
				if (anim.frames.empty()) continue;
				(type == "LOOP" ? loopAnims_ : stepAnims_)[std::stoi(s[1])] = anim;
			}
		}
		catch (const std::exception&) {
			// 数字に なっていない 行は 読み飛ばす
		}
	}
	return true;
}

void StageManager::LoadAnimImages(void)
{
	ReleaseAnimImages();

	// コマの 画像：チップと 同じ 大きさで、左上から 横に ならべて 切り分ける
	if (!animSheetPath_.empty()) {
		const int sheet = LoadGraph(animSheetPath_.c_str());
		if (sheet != -1) {
			int w = 0;
			int h = 0;
			GetGraphSize(sheet, &w, &h);
			const int cols = (currentChipSizeX > 0) ? w / currentChipSizeX : 0;
			const int rows = (currentChipSizeY > 0) ? h / currentChipSizeY : 0;
			for (int y = 0; y < rows; y++) {
				for (int x = 0; x < cols; x++) {
					animHandles_.push_back(DerivationGraph(
						x * currentChipSizeX, y * currentChipSizeY, currentChipSizeX, currentChipSizeY, sheet));
				}
			}
			// 切り分けた 画像は 元の 画像を 消すと 使えなくなるので、元は 最後に しまっておく
			animHandles_.push_back(sheet);
		}
	}

	for (const auto& pair : frontImagePaths_) {
		frontImages_[pair.first] = LoadGraph(pair.second.c_str());
	}
}

void StageManager::ReleaseAnimImages(void)
{
	// 切り分けた 画像を 先に 消し、元の 画像（最後に 入れた もの）を 最後に 消す
	for (int handle : animHandles_) {
		if (handle != -1) DeleteGraph(handle);
	}
	animHandles_.clear();
	for (const auto& pair : frontImages_) {
		if (pair.second != -1) DeleteGraph(pair.second);
	}
	frontImages_.clear();
}

int StageManager::GroundChipAt(int tileX, int tileY) const
{
	if (tileX < 0 || tileY < 0 || tileX >= currentMap.width || tileY >= currentMap.height) return -1;
	const size_t index = static_cast<size_t>(tileY * currentMap.width + tileX);
	return (index < currentMap.groundTiles.size()) ? currentMap.groundTiles[index] : -1;
}

int StageManager::GetTileHandle(int chipNo, int tileX, int tileY, bool ground)
{
	const int fallback = (chipNo >= 0 && chipNo < static_cast<int>(mapChipHandle_.size())) ? mapChipHandle_[chipNo] : -1;
	const int framesCount = static_cast<int>(animHandles_.size()) - 1;	// 最後は 元の 画像なので 数えない

	auto pick = [&](int frame) {
		return (frame >= 0 && frame < framesCount && animHandles_[frame] != -1) ? animHandles_[frame] : fallback;
	};

	// ふみこまれて ゆれている マス（地面だけ）
	if (ground) {
		auto step = stepAnims_.find(chipNo);
		if (step != stepAnims_.end()) {
			for (const StepRustle& r : rustles_) {
				if (r.tileX != tileX || r.tileY != tileY) continue;
				const long long k = ElapsedFrames(r.startMs) / step->second.wait;
				if (k >= 0 && k < static_cast<long long>(step->second.frames.size())) {
					return pick(step->second.frames[static_cast<size_t>(k)]);
				}
			}
		}
	}

	// いつも くりかえす アニメ（ぜんぶの マスで そろって 動く）
	auto loop = loopAnims_.find(chipNo);
	if (loop != loopAnims_.end()) {
		const TileAnim& a = loop->second;
		const long long k = (ElapsedFrames(animStartMs_) / a.wait) % static_cast<long long>(a.frames.size());
		return pick(a.frames[static_cast<size_t>(k)]);
	}
	return fallback;
}

void StageManager::NotifyStep(float footX, float footY)
{
	// 終わった ゆれは けす
	const int now = GetNowCount();
	rustles_.erase(std::remove_if(rustles_.begin(), rustles_.end(), [&](const StepRustle& r) {
		auto it = stepAnims_.find(GroundChipAt(r.tileX, r.tileY));
		if (it == stepAnims_.end()) return true;
		const long long len = static_cast<long long>(it->second.frames.size()) * it->second.wait;	// フレーム
		return ElapsedFrames(r.startMs) >= len;
	}), rustles_.end());

	if (footX < 0.0f || footY < 0.0f || currentChipSizeX <= 0 || currentChipSizeY <= 0) return;
	const int tx = static_cast<int>(footX) / currentChipSizeX;
	const int ty = static_cast<int>(footY) / currentChipSizeY;
	if (tx == lastStepTileX_ && ty == lastStepTileY_) return;

	// ワープの 直後（はじめの 1回）は ゆらさない
	const bool first = (lastStepTileX_ < 0);
	lastStepTileX_ = tx;
	lastStepTileY_ = ty;
	if (first) return;

	if (stepAnims_.count(GroundChipAt(tx, ty)) > 0) {
		StepRustle r;
		r.tileX = tx;
		r.tileY = ty;
		r.startMs = now;
		rustles_.push_back(r);
	}
}

void StageManager::DrawFront(int centerX, int centerY, int halfW, int coverTop, int coverBottom)
{
	if (frontImages_.empty() || currentChipSizeX <= 0 || currentChipSizeY <= 0) return;

	Camera2D* cam = Camera2D::GetInstance();

	// 1. キャラの 下の ほう（四角）に、足もとの 草むらの チップを もう一度 描く（マス目に そろえて 描くので、まわりと つながる）
	const int left = centerX - halfW;
	const int right = centerX + halfW;
	const int top = centerY + coverTop;
	const int bottom = centerY + coverBottom;
	SetDrawArea(cam->WorldToScreenX(left), cam->WorldToScreenY(top), cam->WorldToScreenX(right), cam->WorldToScreenY(bottom));
	for (int ty = (std::max)(0, top) / currentChipSizeY; ty <= (std::max)(0, bottom - 1) / currentChipSizeY; ty++) {
		for (int tx = (std::max)(0, left) / currentChipSizeX; tx <= (std::max)(0, right - 1) / currentChipSizeX; tx++) {
			const int chip = GroundChipAt(tx, ty);
			if (frontImages_.count(chip) == 0) continue;
			const int handle = GetTileHandle(chip, tx, ty, true);
			if (handle != -1) {
				DrawGraph(cam->WorldToScreenX(tx * currentChipSizeX), cam->WorldToScreenY(ty * currentChipSizeY), handle, true);
			}
		}
	}
	SetDrawAreaFull();

	// 2. かくした さかいめに、手前の 葉っぱの 先を 重ねる（足もとの マスが 草むらの ときだけ）
	const int footTx = centerX / currentChipSizeX;
	const int footTy = (std::max)(0, bottom - 1) / currentChipSizeY;
	auto front = frontImages_.find(GroundChipAt(footTx, footTy));
	if (front == frontImages_.end() || front->second == -1) return;

	// ふみこんで ゆれている あいだは、葉っぱも 左右に ゆらす
	int sway = 0;
	for (const StepRustle& r : rustles_) {
		if (r.tileX == footTx && r.tileY == footTy) {
			sway = ((ElapsedFrames(r.startMs) / 5) % 2 == 0) ? 1 : -1;
		}
	}
	int w = 0;
	int h = 0;
	GetGraphSize(front->second, &w, &h);
	DrawGraph(cam->WorldToScreenX(centerX - w / 2 + sway), cam->WorldToScreenY(top + 2 - h), front->second, true);
}

void StageManager::DrawOver(void)
{
	if (overChips_.empty()) return;

	Camera2D* cam = Camera2D::GetInstance();
	for (int y = 0; y < currentMap.height; y++) {
		for (int x = 0; x < currentMap.width; x++) {
			const size_t index = static_cast<size_t>(y * currentMap.width + x);
			if (index >= currentMap.objectTiles.size()) continue;
			const int chip = currentMap.objectTiles[index];
			if (overChips_.count(chip) == 0) continue;
			const int handle = GetTileHandle(chip, x, y, false);
			if (handle != -1) {
				DrawGraph(cam->WorldToScreenX(x * currentChipSizeX), cam->WorldToScreenY(y * currentChipSizeY), handle, true);
			}
		}
	}
}

// =============================================================
// パレスの しかけ
// =============================================================
bool StageManager::LoadFloorGimmicks(const std::string& filename)
{
	floorGimmicks_.clear();
	std::ifstream ifs(filename);
	if (!ifs) return false;
	std::string line;
	while (getline(ifs, line))
	{
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty() || line[0] == '#') continue;
		std::vector<std::string> s = Utility::Split(line, ',');
		if (s.size() < 2) continue;
		FloorGimmick g;
		if (s[0] == "SLIDE") g.kind = FloorMove::SLIDE;
		else if (s[0] == "STOP") g.kind = FloorMove::STOP;
		else if (s[0] == "ARROW" && s.size() >= 3)
		{
			g.kind = FloorMove::ARROW;
			if (s[2] == "UP") g.dy = -1;
			else if (s[2] == "DOWN") g.dy = 1;
			else if (s[2] == "LEFT") g.dx = -1;
			else if (s[2] == "RIGHT") g.dx = 1;
			else continue;
		}
		else continue;
		try { floorGimmicks_[std::stoi(s[1])] = g; }
		catch (const std::exception&) {}
	}
	return true;
}

StageManager::FloorMove StageManager::GetFloorMove(int tileX, int tileY, int& dx, int& dy) const
{
	dx = 0;
	dy = 0;
	if (floorGimmicks_.empty() || tileX < 0 || tileY < 0 || tileX >= currentMap.width || tileY >= currentMap.height)
	{
		return FloorMove::NONE;
	}
	const size_t index = static_cast<size_t>(tileY * currentMap.width + tileX);
	const int obj = (index < currentMap.objectTiles.size()) ? currentMap.objectTiles[index] : -1;
	const int ground = (index < currentMap.groundTiles.size()) ? currentMap.groundTiles[index] : -1;
	for (int chip : { obj, ground })
	{
		auto it = floorGimmicks_.find(chip);
		if (chip >= 0 && it != floorGimmicks_.end())
		{
			dx = it->second.dx;
			dy = it->second.dy;
			return it->second.kind;
		}
	}
	return FloorMove::NONE;
}

bool StageManager::LoadFlagTiles(const std::string& filename)
{
	flagTiles_.clear();
	std::ifstream ifs(filename);
	if (!ifs) return false;
	std::string line;
	while (getline(ifs, line))
	{
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty() || line[0] == '#') continue;
		// ステージID,X,Y,条件,地面の チップ,オブジェクトの チップ
		std::vector<std::string> s = Utility::Split(line, ',');
		if (s.size() < 6) continue;
		try
		{
			FlagTile f;
			f.stage = std::stoi(s[0]);
			f.x = std::stoi(s[1]);
			f.y = std::stoi(s[2]);
			f.flag = s[3];
			f.ground = std::stoi(s[4]);
			f.object = std::stoi(s[5]);
			flagTiles_.push_back(f);
		}
		catch (const std::exception&) {}
	}
	return true;
}

void StageManager::ApplyFlagTiles(const std::function<bool(const std::string&)>& check)
{
	bool changed = false;
	for (FlagTile& f : flagTiles_)
	{
		if (f.stage != currentStageId || f.x < 0 || f.y < 0 || f.x >= currentMap.width || f.y >= currentMap.height)
		{
			continue;
		}
		const size_t index = static_cast<size_t>(f.y * currentMap.width + f.x);
		if (index >= currentMap.groundTiles.size()) continue;
		if (currentMap.objectTiles.size() < currentMap.groundTiles.size())
		{
			currentMap.objectTiles.resize(currentMap.groundTiles.size(), -1);
		}
		if (f.origGround == -2)
		{
			f.origGround = currentMap.groundTiles[index];
			f.origObject = currentMap.objectTiles[index];
		}
		const bool on = check(f.flag);
		const int g = (on && f.ground >= 0) ? f.ground : f.origGround;
		const int o = (on && f.object != -1) ? (f.object == -2 ? -1 : f.object) : f.origObject;
		if (currentMap.groundTiles[index] != g || currentMap.objectTiles[index] != o)
		{
			currentMap.groundTiles[index] = g;
			currentMap.objectTiles[index] = o;
			changed = true;
		}
	}
	if (changed)
	{
		BuildAutoTiles();	// 描く ための 地面を 作りなおす
	}
}
