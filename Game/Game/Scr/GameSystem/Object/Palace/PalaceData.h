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

// 宮殿の マナー問題（Data/CSVData/PalaceQuiz.csv の1行）
//   Event.csv の 台本欄に「@quiz:問題ID」と書くと、その人に 話しかけたときに 出題される
//   正解すると flag が立つ（Event.csv の 条件に「!flag」と書いておけば、正解後は その人が いなくなる）
struct PalaceQuizInfo
{
	int id = 0;							// 問題ID
	int palaceId = 0;					// どの宮殿の問題か（Palace.csv のパレスID）
	std::string flag;					// 正解したときに立てるフラグ
	std::string speaker;				// 話す人の名前
	std::string intro;					// 問題の前の ひとこと（空なら なし）
	std::string question;				// 問題文
	std::vector<std::string> choices;	// 選択肢（CSV では | で区切る）
	int answer = 0;						// 正解の番号（1から）
	std::string correctText;			// 正解のときの セリフ
	std::string wrongText;				// まちがえたときの セリフ
	int penaltyMonsterId = 0;			// まちがえたときの おしおきバトル（0なら なし）
	int penaltyLevel = 0;
	std::string retryText;				// まちがえた あとの セリフ（空なら なし）
	std::string hint;					// ヒント（メモ。ゲームでは使わない）
};

struct GrandPalaceInfo
{
	int order = 0;				// 戦う順番
	int trainerId = 0;			// トレーナーID
	std::string title;			// 肩書き（守護者の四柱／統率者）
	bool isMaster = false;		// true なら統率者（勝つとクリア）
	int strongId = 0;			// クリア後の「ほんきの しょうぶ」の トレーナーID（0なら なし）
};

class PalaceData
{
public:

	// Data/CSVData/Palace.csv と GrandPalace.csv を読む（なくても落ちない）
	void Load(void);

	const std::vector<PalaceInfo>& GetPalaces(void) const { return palaces_; }
	const std::vector<GrandPalaceInfo>& GetGrandPalace(void) const { return grand_; }
	const std::vector<PalaceQuizInfo>& GetQuizzes(void) const { return quizzes_; }

	const PalaceQuizInfo* FindQuiz(int quizId) const;		// 問題IDから（なければ nullptr）

	// 問題1つぶんの 台本（ノベルの 文字列）を作る
	static std::string BuildQuizScript(const PalaceQuizInfo& quiz);

	const PalaceInfo* FindByMaster(int trainerId) const;	// パレスの主なら、そのパレス
	bool IsGrandPalaceTrainer(int trainerId) const;			// 大宮殿のトレーナーか
	int GetGrandMasterId(void) const;						// 統率者のトレーナーID（いなければ -1）
	int GetStrongId(int trainerId) const;					// その人の「ほんきの しょうぶ」の トレーナーID（なければ 0）
	bool IsStrongTrainer(int trainerId) const;				// 「ほんきの しょうぶ」の トレーナーか

	int GetRequiredRosarios(void) const { return static_cast<int>(palaces_.size()); }

	// ロザリオの数を数えて、フラグ rosario と grand_palace_open を更新する。持っている数を返す
	int SyncRosarioFlags(GameFlags& flags) const;

	// 大宮殿で負けたとき：大宮殿のトレーナーの勝ちを取り消すためのID一覧
	std::vector<int> GetGrandPalaceTrainerIds(void) const;

	static std::string RosarioFlag(int palaceId) { return "rosario_" + std::to_string(palaceId); }

private:

	std::vector<PalaceInfo> palaces_;
	std::vector<GrandPalaceInfo> grand_;
	std::vector<PalaceQuizInfo> quizzes_;
};
