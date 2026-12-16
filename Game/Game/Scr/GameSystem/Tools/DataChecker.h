#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>

// データチェックツール
//
// Data/ の CSV と、そこから使われている台本（Data/Story/*.txt）を ぜんぶ読んで、
// 「ゲームが正しく動かない まちがい」を さがして DataCheck.txt に書き出す。
//
//   ・エラー … このままだと 動かない／読み込まれない（存在しないID、見つからないファイル、つづりまちがい など）
//   ・注意   … 動くけれど たぶん まちがい（どこでも立てていないフラグ、作りかけの行 など）
//
// 使い方：
//   ・Debug ビルドで起動すると、自動で チェックする（Application::Init から RunAtStartup を呼ぶ）
//     問題が あれば ダイアログで知らせる。くわしくは 実行フォルダの DataCheck.txt
//   ・ほかの場所から呼ぶときは  DataChecker checker; checker.Run("DataCheck.txt");
//
// ゲーム本体の 読み込み処理は 使わず、CSV を じぶんで読む（読み込み処理が だまって飛ばす行も 見つけるため）。
class DataChecker
{
public:

	// ぜんぶ調べて、結果を reportPath に書く。エラーの数を返す
	int Run(const std::string& reportPath);

	int GetErrorCount(void) const { return errorCount_; }
	int GetWarningCount(void) const { return warningCount_; }

	// 起動時に呼ぶ（Debug ビルドだけ動く）。問題が あれば ダイアログを出す
	static void RunAtStartup(void);

private:

	// CSV の1行（# の行と 空行は 入らない）
	struct Row
	{
		int line = 0;						// ファイルの 何行目か
		std::vector<std::string> cells;
	};

	struct StageInfo
	{
		int width = 0;
		int height = 0;
	};

	struct Message
	{
		bool error = false;
		std::string text;
	};

	// ---------- 結果 ----------
	void Error(const std::string& where, const std::string& text);
	void Warn(const std::string& where, const std::string& text);
	static std::string At(const std::string& file, int line);

	// ---------- 読み込みの 補助 ----------
	bool ReadRows(const std::string& path, std::vector<Row>& rows, bool required);
	void CheckEncoding(const std::string& path);

	// ---------- 各ファイルの チェック ----------
	void CheckStages(void);
	void CheckWarps(void);
	void CheckBlocks(void);
	void CheckMonsters(void);
	void CheckMoveAnims(void);
	void CheckMoves(void);
	void CheckLearnsets(void);
	void CheckEvolutions(void);
	void CheckItems(void);
	void CheckShops(void);
	void CheckEncounters(void);
	void CheckTrainers(void);
	void CheckTrainerSpawns(void);
	void CheckBattleBackgrounds(void);
	void CheckPalaceGimmicks(void);	// FloorGimmick.csv・FlagTile.csv（パレスの しかけ）	// BattleBackground.csv（背景画像と 戦闘に 入る 演出）
	void CheckPalaces(void);
	void CheckGrandPalace(void);
	void CheckNgNames(void);
	void CheckDebugStory(void);
	void CheckQuizzes(void);
	void CheckEvents(void);
	void CheckBallEffects(void);
	void CheckSounds(void);
	void CheckScripts(void);
	void CheckScript(const std::string& path, const std::string& usedBy);
	void CheckFlags(void);
	void ListUnusedScripts(void);

	// ---------- 共通の チェック ----------
	void CheckImageSpec(const std::string& spec, const std::string& where);	// Trainer.csv／Event.csv の 画像欄
	void CheckFile(const std::string& path, const std::string& where, const std::string& what, bool required);
	bool CheckTile(int stageId, int x, int y, const std::string& where, const std::string& what);
	void UseCondition(const std::string& condition, const std::string& where);	// Event.csv の 条件に 出てくる フラグ
	void UseScript(const std::string& path, const std::string& usedBy);		// 台本を チェック対象に 入れる

	// ---------- 読んだ データ ----------
	std::map<int, StageInfo> stages_;
	std::set<int> monsters_;
	std::set<int> moves_;
	std::set<int> moveAnims_;
	std::set<int> items_;
	std::set<int> trainers_;
	std::set<int> shops_;
	std::set<int> palaces_;
	std::map<int, std::string> quizFlags_;			// 問題ID → 正解で立てる フラグ
	std::set<std::string> setFlags_;				// どこかで 立てている フラグ
	std::map<std::string, std::string> usedFlags_;	// 条件で 使っている フラグ → 最初に 使っている場所
	std::map<std::string, std::string> scripts_;	// 台本 → 最初に 使っている場所

	std::vector<Message> messages_;
	std::vector<std::string> notes_;				// 数に入れない メモ（使われていない台本 など）
	int errorCount_ = 0;
	int warningCount_ = 0;
};
