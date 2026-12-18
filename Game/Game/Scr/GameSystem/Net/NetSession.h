#pragma once
#include <deque>
#include <memory>
#include <string>

// =============================================================
// 中継サーバーとの つながり（通信交換・通信対戦の どちらでも つかう）
//   ・Start で あいてを さがし、つながったら Send / PopMessage で メッセージを やりとりする
//   ・通信は 裏の スレッドで する。ゲームは 毎フレーム Update を よぶだけ（とまらない）
//   ・メッセージは ASCII の 文字だけ（日本語などは NetJson::ToHex で 16進に してから）
//
// つかいかた：
//   NetSession net;
//   net.Start("trade", "あいことば", PlayerProfile::GetName());
//   毎フレーム：net.Update(); if (net.GetState() == NetSession::State::MATCHED) { ... }
// =============================================================
class NetSession
{
public:

	enum class State
	{
		IDLE,		// まだ はじめていない
		CONNECTING,	// サーバーに つないでいる（ねていた サーバーを おこす ときは しばらく かかる）
		WAITING,	// あいてを まっている
		MATCHED,	// あいてと つながった
		CLOSED,		// おわった（じぶんが やめた・あいてが いなくなった）
		FAILED,		// サーバーに つながらない・エラー
	};

	// kind：「magictrade」マジカルこうかん／「trade」あいことばこうかん／「battle」たいせん
	// code：あいことば（ランダムなら 空）。name：じぶんの なまえ（どちらも Shift-JIS の まま でよい）
	NetSession(void);
	~NetSession(void);
	NetSession(const NetSession&) = delete;
	NetSession& operator=(const NetSession&) = delete;

	void Start(const std::string& kind, const std::string& code, const std::string& name);
	void Update(void);						// 毎フレーム よぶ（うけとった こたえの 反映・定期的な 問いあわせ）
	void Send(const std::string& data);		// あいてへ おくる（ASCII だけ。; は つかえない）
	bool PopMessage(std::string& out);		// あいてから とどいた メッセージ（ふるい 順）
	void Leave(void);						// やめる（あいてにも つたわる）

	State GetState(void) const { return state_; }
	const std::string& GetError(void) const { return error_; }		// FAILED の わけ（画面に 出す 文）
	const std::string& GetOppName(void) const { return oppName_; }	// あいての なまえ（Shift-JIS）
	int GetSide(void) const { return side_; }						// 0＝さきに まっていた がわ／1＝あとから
	int GetSeed(void) const { return seed_; }						// 2人で おなじ らんすうの たね（対戦用）
	bool IsClosedByOpponent(void) const { return closedByOpp_; }	// あいてが やめた・いなくなった
	bool IsSlowStart(void) const;									// サーバーを おこすのに 時間が かかっている

private:

	struct Core;							// 裏の スレッドと わけあう 部分
	std::shared_ptr<Core> core_;

	void HandleResponse(const std::string& api, bool ok, const std::string& body);
	void Request(const std::string& api, const std::string& json);
	void Fail(const std::string& message);

	State state_ = State::IDLE;
	std::string error_;
	std::string sid_;
	std::string pid_;
	std::string oppName_;
	int side_ = 0;
	int seed_ = 0;
	long long lastSeq_ = 0;				// うけとった メッセージの 番号
	bool closedByOpp_ = false;
	bool pollBusy_ = false;				// 問いあわせ中
	long long nextPollAt_ = 0;			// つぎに 問いあわせる 時刻（ミリ秒）
	long long startAt_ = 0;
	int pollFails_ = 0;
	std::deque<std::string> inbox_;
};
