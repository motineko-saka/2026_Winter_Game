#pragma once
#include <string>
#include "NetSession.h"
#include "../Object/Monster/MonsterData.h"

// =============================================================
// 通信交換の 手順（画面とは べつ。NetScene が つかう）
//
//   マジカルこうかん：さいしょに 出す モンスターを きめてから さがす。つながったら 見ずに こうかん
//   あいことばこうかん：つながってから 出す モンスターを えらぶ → あいての モンスターを 見て きめる
//
//   あいてと やりとりする メッセージ（すべて ASCII）
//     O<番号>:<16進>   … 出す モンスター（えらびなおす たびに 番号が ふえる）
//     A<じぶんの番号>,<あいての番号> … その くみあわせで こうかんする
//     X               … やめる
//   2人とも おなじ くみあわせで A を おくったら こうかん せいりつ
// =============================================================
class NetTrade
{
public:

	enum class Phase
	{
		CONNECTING,		// サーバーへ つないでいる
		WAITING,		// あいてを まっている
		CHOOSE,			// 出す モンスターを えらぶ（あいことば だけ）
		WAIT_OFFER,		// あいてが えらぶのを まっている
		REVIEW,			// あいての モンスターを 見て きめる（あいことば だけ）
		WAIT_ACCEPT,	// 「こうかんする」を えらんで、あいての へんじを まっている
		DONE,			// こうかん せいりつ（GetReceived で うけとる）
		CANCELLED,		// あいてが やめた・いなくなった・じぶんが やめた
		FAILED,			// サーバーに つながらない など（GetError）
	};

	void Start(bool magic, const std::string& code, const std::string& myName, const MonsterData* data);
	void Update(void);

	// あいことば：出す モンスターを きめる（えらびなおしも これ）。マジカル：Start の まえに よぶ
	void SetOffer(const MonsterInstance& mon);
	void Accept(void);			// 「こうかんする」
	void ChooseAgain(void);		// 「えらびなおす」
	void Cancel(void);			// 「やめる」

	Phase GetPhase(void) const { return phase_; }
	bool IsMagic(void) const { return magic_; }
	bool HasOppOffer(void) const { return oppRev_ > 0; }
	const MonsterInstance& GetOppOffer(void) const { return oppOffer_; }
	const MonsterInstance& GetMyOffer(void) const { return myOffer_; }
	const std::string& GetOppName(void) const { return net_.GetOppName(); }
	std::string GetError(void) const;
	bool IsSlowStart(void) const { return net_.IsSlowStart(); }

private:

	void HandleMessage(const std::string& msg);
	void SendOffer(void);
	void CheckDone(void);

	NetSession net_;
	const MonsterData* data_ = nullptr;
	Phase phase_ = Phase::CONNECTING;
	bool magic_ = false;
	bool hasOffer_ = false;

	MonsterInstance myOffer_{};
	MonsterInstance oppOffer_{};
	int myRev_ = 0;				// じぶんが 出した 番号
	int oppRev_ = 0;			// あいてが 出した 番号
	bool myAccepted_ = false;	// いまの くみあわせで A を おくった
	int oppAcceptMy_ = -1;		// あいての A（あいてから 見た じぶんの番号＝あいての 番号, あいての番号＝じぶんの 番号）
	int oppAcceptOpp_ = -1;
	std::string error_;
};
