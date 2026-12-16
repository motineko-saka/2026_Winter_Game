#pragma once
#include <set>
#include <string>
#include <vector>

class GameFlags;
class EventData;

// デバッグの「ものがたり」の 表（Data/CSVData/DebugStory.csv）
//   場面   … 物語の 順に ならんだ 行。Apply で「その 場面の 直前」の フラグに する
//   こべつ … 1つずつ オン・オフする 行（ロザリオ・クリア・でんせつの できごと など）
//
//   表に 出てこない フラグ（ひろった 道具・町の 人の おねがい など）には さわらない
class DebugStoryData
{
public:

	struct Row
	{
		std::string name;
		int stageId = -1;
		int tileX = -1;					// -1 なら マップの 入口
		int tileY = -1;
		int level = 0;					// めやすの レベル
		std::vector<std::string> flags;
		std::vector<int> trainers;		// 勝っている トレーナー
		std::vector<int> items;			// もっている 道具
		std::string note;
	};

	bool Load(void);

	const std::vector<Row>& Scenes(void) const { return scenes_; }
	const std::vector<Row>& Parts(void) const { return parts_; }

	// index 番目の 場面の 直前に する（まえの 行の ぶんは ぜんぶ 立て、あとの 行の ぶんは 消す）
	void Apply(int index, const EventData& events, GameFlags& flags, std::set<int>& defeated) const;

	// こべつの 行を オン・オフする
	void SetPart(int index, bool on, const EventData& events, GameFlags& flags, std::set<int>& defeated) const;
	bool IsPartOn(int index, const GameFlags& flags, const std::set<int>& defeated) const;

	// いまの フラグは どの 場面まで すすんで いるか（さいしょの 行から つづけて なりたつ ところ）
	int FindCurrent(const GameFlags& flags, const std::set<int>& defeated) const;

private:

	static void SetRow(const Row& row, bool on, GameFlags& flags, std::set<int>& defeated);
	static bool IsRowOn(const Row& row, const GameFlags& flags, const std::set<int>& defeated);

	// 1度だけの イベントの「もう やった」を、いまの フラグに あわせる
	void SyncOnceEvents(const EventData& events, GameFlags& flags) const;

	std::vector<Row> scenes_;
	std::vector<Row> parts_;
};
