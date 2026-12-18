#pragma once
#include <string>
#include <vector>
#include "BattleNetLink.h"
#include "NetSession.h"
#include "../Object/Monster/MonsterData.h"

// =============================================================
// 通信対戦の 準備（つながる → チームを 見せあう → 3匹 えらぶ）と、たいせん中の 中継
//
//   ルール：レベルは みんな 50／てもち（6匹まで）から 3匹 えらぶ／バッグの どうぐは つかえない
//
//   あいてと やりとりする メッセージ
//     T<16進>        … チーム（レベル50に そろえて 回復した 6匹ぶん）
//     P<a>,<b>,<c>   … えらんだ 3匹（チームの 番号。先頭が さいしょに 出る）
//     そのあとは BattleScene が C（コマンド）／R（ひんしの 交代）／H（ずれ チェック）／Q（こうさん）を つかう
// =============================================================
class NetBattle : public BattleNetLink
{
public:

	static const int LEVEL = 50;		// みんな この レベルで たたかう
	static const int PICK_MAX = 3;		// えらぶ 数（てもちが 3匹より すくなければ いるだけ）

	enum class Phase
	{
		CONNECTING,		// サーバーへ つないでいる
		WAITING,		// あいてを まっている
		TEAM,			// チームを 見せあった：3匹 えらぶ
		WAIT_PICK,		// あいてが えらぶのを まっている
		READY,			// たいせん かいし できる
		CANCELLED,		// あいてが やめた・いなくなった
		FAILED,			// エラー
	};

	// てもちを レベル50に そろえて 全回復した コピー（タマゴは のぞく）
	static std::vector<MonsterInstance> MakeTeam(const MonsterData& data, const std::vector<MonsterInstance>& party);
	static int PickCount(int teamSize) { return teamSize < PICK_MAX ? teamSize : PICK_MAX; }

	// code が 空なら ランダムたいせん
	void Start(const std::string& code, const std::string& myName, const MonsterData* data, const std::vector<MonsterInstance>& myTeam);
	void Update(void);
	void SetPicks(const std::vector<int>& picks);	// TEAM の とき：えらんだ 3匹（myTeam の 番号）
	void Cancel(void);

	Phase GetPhase(void) const { return phase_; }
	const std::vector<MonsterInstance>& GetMyTeam(void) const { return myTeam_; }
	const std::vector<MonsterInstance>& GetOppTeam(void) const { return oppTeam_; }
	std::vector<MonsterInstance> GetMyPicked(void) const;	// えらんだ じゅんの 3匹
	std::vector<MonsterInstance> GetOppPicked(void) const;
	const std::string& GetOppName(void) const { return net_.GetOppName(); }
	int GetSide(void) const { return net_.GetSide(); }
	int GetSeed(void) const { return net_.GetSeed(); }
	std::string GetError(void) const;
	bool IsSlowStart(void) const { return net_.IsSlowStart(); }
	bool IsRandom(void) const { return random_; }

	// ---------- BattleNetLink（たいせん中） ----------
	void Pump(void) override;
	void SendLine(const std::string& line) override { net_.Send(line); }
	bool PopLine(std::string& out) override;
	bool IsClosed(void) const override;
	void Finish(void) override { net_.Leave(); }

private:

	void HandleMessage(const std::string& msg);
	void Fail(const std::string& message);

	NetSession net_;
	const MonsterData* data_ = nullptr;
	Phase phase_ = Phase::CONNECTING;
	bool random_ = true;
	bool teamSent_ = false;
	std::vector<MonsterInstance> myTeam_;
	std::vector<MonsterInstance> oppTeam_;
	std::vector<int> myPicks_;
	std::vector<int> oppPicks_;
	std::string error_;
};
