#pragma once
#include <string>
#include <vector>

class GameFlags;

// パレス（宮殿）と大宮殿（グランド・パレス）の定義
//
//   ・パレスの主（Palace.csv の「主のトレーナーID」）に勝つと、ロザリオがもらえる
//       → フラグ rosario_<パレスID> が立ち、フラグ rosario に「持っている数」が入る
//   ・ロザリオを REQUIRED 個（Palace.csv の行数。8個）集めると、大宮殿に挑戦できる
//       → フラグ grand_palace_open が立つ（Event.csv の条件で門番をどかすのに使う）
//   ・大宮殿は GrandPalace.csv の順に、守護者の四柱 → 統率者（グランドマスター）
//       → 統率者に勝つとゲームクリア
//       → 大宮殿で負けたら、四柱の勝ちはなかったことになる（最初からやり直し）
struct PalaceInfo
{
	int id = 0;					// パレスID（1〜8）
	std::string name;			// 名前（例：カミシロの宮殿）
	std::string town;			// ある町
	int masterTrainerId = 0;	// 主のトレーナーID（0ならまだ作っていない）
	std::string rosarioName;	// もらえるロザリオの名前
	std::string winScript;		// 主に勝ったあとの台本（空ならメッセージだけ）
};

struct GrandPalaceInfo
{
	int order = 0;				// 戦う順番
	int trainerId = 0;			// トレーナーID
	std::string title;			// 肩書き（守護者の四柱／統率者）
	bool isMaster = false;		// true なら統率者（勝つとクリア）
};

class PalaceData
{
public:

	// Data/CSVData/Palace.csv と GrandPalace.csv を読む（なくても落ちない）
	void Load(void);

	const std::vector<PalaceInfo>& GetPalaces(void) const { return palaces_; }
	const std::vector<GrandPalaceInfo>& GetGrandPalace(void) const { return grand_; }

	const PalaceInfo* FindByMaster(int trainerId) const;	// パレスの主なら、そのパレス
	bool IsGrandPalaceTrainer(int trainerId) const;			// 大宮殿のトレーナーか
	int GetGrandMasterId(void) const;						// 統率者のトレーナーID（いなければ -1）

	int GetRequiredRosarios(void) const { return static_cast<int>(palaces_.size()); }

	// ロザリオの数を数えて、フラグ rosario と grand_palace_open を更新する。持っている数を返す
	int SyncRosarioFlags(GameFlags& flags) const;

	// 大宮殿で負けたとき：大宮殿のトレーナーの勝ちを取り消すためのID一覧
	std::vector<int> GetGrandPalaceTrainerIds(void) const;

	static std::string RosarioFlag(int palaceId) { return "rosario_" + std::to_string(palaceId); }

private:

	std::vector<PalaceInfo> palaces_;
	std::vector<GrandPalaceInfo> grand_;
};
