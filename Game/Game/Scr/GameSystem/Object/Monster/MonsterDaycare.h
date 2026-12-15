#pragma once
#include <array>
#include <string>
#include "MonsterData.h"

class MonsterParty;

// あずかりや：モンスターを 2ひきまで あずかる
//   ・歩くと 1歩で けいけんち 1 が たまる（ひきとる ときに レベルが あがる）
//   ・なかの よい 2ひき（おなじ タマゴグループの オスと メス、または かがみの モンスターと だれか）なら、ときどき タマゴが 見つかる
//   ・タマゴの データ（グループ・歩数・タマゴわざ）は Data/CSVData/MonsterBreed.csv
class MonsterDaycare
{
public:

	static const int SLOT_COUNT = 2;
	static const int EGG_CHECK_STEPS = 256;		// この歩数ごとに タマゴが できるか しらべる
	static const int PRICE_BASE = 100;			// ひきとる ときの ねだん（これ ＋ あがった レベル×100）
	static const int PRICE_PER_LEVEL = 100;
	static constexpr const char* MIRROR_GROUP = "MIRROR";	// この グループは だれとでも タマゴが できる

	void Init(void);

	bool IsUsed(int slot) const;
	const MonsterInstance* Get(int slot) const;
	int GetCount(void) const;

	bool Deposit(MonsterParty& party, int partyIndex);									// あずける（いっぱいなら false）
	bool Withdraw(const MonsterData& data, MonsterParty& party, int slot);				// ひきとる（手持ちが いっぱいなら false）
	int GetLevelNow(const MonsterData& data, int slot) const;							// いま ひきとったら なんレベルか
	int GetPrice(const MonsterData& data, int slot) const;

	// 1歩 あるいた。タマゴが 見つかったら true
	bool Step(const MonsterData& data);

	int GetCompatibility(const MonsterData& data) const;								// あいしょう（%。0 なら タマゴは できない）
	bool HasEgg(void) const { return eggReady_; }
	bool TakeEgg(MonsterParty& party);							// タマゴを うけとる（手持ちが いっぱいなら false）
	bool MakeEgg(const MonsterData& data, MonsterInstance& out) const;					// いまの 2ひきの タマゴを 作る

	// タマゴから かえす
	static void Hatch(const MonsterData& data, MonsterInstance& egg);
	// いちばん はじめの すがた（進化まえ）の 図鑑番号
	static int GetBaseForm(const MonsterData& data, int monsterId);

	bool Save(const std::string& path) const;
	void Load(const std::string& path, const MonsterData& data);						// ファイルが ない 古いセーブは から

private:

	struct Slot
	{
		bool used = false;
		MonsterInstance mon{};
		int steps = 0;			// あずけてから あるいた 歩数
	};

	MonsterInstance Grown(const MonsterData& data, int slot) const;		// けいけんちを 足した すがた

	std::array<Slot, SLOT_COUNT> slots_{};
	int eggSteps_ = 0;
	bool eggReady_ = false;
	MonsterInstance egg_{};			// 見つかった タマゴ（うけとるまで とっておく）
};
