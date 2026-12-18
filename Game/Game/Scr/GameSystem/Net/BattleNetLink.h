#pragma once
#include <string>

// =============================================================
// 通信対戦で BattleScene が あいてと やりとりする ための 口
//   （NetBattle が これを うけもつ。BattleScene は 通信の しくみを 知らなくて よい）
// =============================================================
class BattleNetLink
{
public:
	virtual ~BattleNetLink(void) = default;
	virtual void Pump(void) = 0;								// 毎フレーム よぶ（通信を すすめる）
	virtual void SendLine(const std::string& line) = 0;			// あいてへ おくる（ASCII だけ）
	virtual bool PopLine(std::string& out) = 0;					// あいてから とどいた もの
	virtual bool IsClosed(void) const = 0;						// あいてが いなくなった・きれた
	virtual void Finish(void) = 0;								// たいせんが おわった（サーバーから ぬける）
};
