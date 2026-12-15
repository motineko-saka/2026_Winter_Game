#include "MonsterParty.h"
#include "MonsterGrowth.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <random>
#include <sstream>
#include <stdexcept>

namespace
{
	// 種族値（StatIndex の 順に とりだす）
	int BaseOf(const MonsterMasterData& master, int stat)
	{
		switch (stat)
		{
		case STAT_HP:		return master.baseHp;
		case STAT_ATK:		return master.baseAttack;
		case STAT_DEF:		return master.baseDefense;
		case STAT_SPATK:	return master.baseSpAttack;
		case STAT_SPDEF:	return master.baseSpDefense;
		case STAT_SPD:		return master.baseSpeed;
		default:			return 0;
		}
	}

	// 個体値を きめる ための 乱数
	std::mt19937& Rng(void)
	{
		static std::mt19937 rng{ std::random_device{}() };
		return rng;
	}

	int ClampLevel(int level)
	{
		if (level < 1)
		{
			return 1;
		}
		if (level > MonsterParty::LEVEL_MAX)
		{
			return MonsterParty::LEVEL_MAX;
		}
		return level;
	}
}

namespace
{
	// ---------- セーブデータの形式 ----------
	//  1行目：MONSTER_PARTY,バージョン
	//  2行目：手持ちの数
	//  3行目以降（1匹1行）：
	//    図鑑番号,レベル,経験値,現在HP,状態異常,技ID1,PP1,技ID2,PP2,技ID3,PP3,技ID4,PP4,[H持ち物ID,]I個体値,E努力値,G性別,[S1,]Fなつき度,[T歩数,]ニックネーム
	//  ニックネームは最後なので、カンマが含まれていても読める。
	//  持ち物は「H21」のように H を付けて書く（持っていなければ書かない）。
	//  個体値・努力値は「I31/20/5/0/12/7」「E0/4/0/0/0/12」のように 6つを / で つなぐ（HP,攻撃,防御,特攻,特防,素早さ の順）。
	//  G は 0=オス 1=メス 2=なし、S1 は 色違い、F は なつき度（0～255）、T は タマゴの のこり歩数。
	//  H や I・E・G・F が無い古いセーブもそのまま読める（個体値が 無ければ、読み込んだときに ランダムで きめる）。
	const char* const SAVE_MAGIC = "MONSTER_PARTY";
	const int SAVE_VERSION = 1;
	const int NUM_FIELDS = 13;	// ニックネームより前の数値の数

	// 状態異常の最大値（StatusAilmentに追加したらここも更新する）
	const int STATUS_MAX = static_cast<int>(StatusAilment::PARALYSIS);

	// 数字だけの文字列のときだけ true
	bool ToIntStrict(const std::string& s, int& out)
	{
		if (s.empty())
		{
			return false;
		}
		try
		{
			size_t pos = 0;
			out = std::stoi(s, &pos);
			return pos == s.size();
		}
		catch (const std::exception&)
		{
			return false;
		}
	}

	void StripCr(std::string& s)
	{
		if (!s.empty() && s.back() == '\r')
		{
			s.pop_back();
		}
	}

	// 改行が入るとセーブデータの行が壊れるので、空白に置き換える
	std::string SanitizeName(std::string name)
	{
		for (auto& ch : name)
		{
			if (ch == '\r' || ch == '\n')
			{
				ch = ' ';
			}
		}
		return name;
	}

	// 「a/b/c/d/e/f」を 6つの 数に する（0～maxValue に 収める）。書式が ちがえば false
	bool ParseSix(const std::string& text, std::array<int, STAT_COUNT>& out, int maxValue)
	{
		std::array<int, STAT_COUNT> values{};
		size_t start = 0;
		for (int i = 0; i < STAT_COUNT; i++)
		{
			size_t slash = text.find('/', start);
			if (slash == std::string::npos)
			{
				if (i != STAT_COUNT - 1)
				{
					return false;
				}
				slash = text.size();
			}
			if (!ToIntStrict(text.substr(start, slash - start), values[i]))
			{
				return false;
			}
			values[i] = std::max(0, std::min(values[i], maxValue));
			start = slash + 1;
		}
		out = values;
		return true;
	}

	// 1行を MonsterInstance に変換する。構造的におかしければ false。
	// HPとPPは、マスターデータの調整で上限が変わっても読めるように範囲内へ丸める。
	bool ParseMonsterLine(const std::string& line, const MonsterData& data, MonsterInstance& out)
	{
		int nums[NUM_FIELDS] = {};
		size_t start = 0;
		for (int i = 0; i < NUM_FIELDS; i++)
		{
			size_t pos = line.find(',', start);
			if (pos == std::string::npos)
			{
				return false;
			}
			if (!ToIntStrict(line.substr(start, pos - start), nums[i]))
			{
				return false;
			}
			start = pos + 1;
		}
		std::string nickname = line.substr(start);

		// 持ち物・個体値・努力値（"H21," "I1/2/3/4/5/6," "E…," の形のときだけ。どれも 省略できる）
		int heldItemId = 0;
		int ballId = 0;
		int nature = -1;
		int abilitySlot = -1;
		std::array<int, STAT_COUNT> iv{};
		std::array<int, STAT_COUNT> ev{};
		bool hasIv = false;
		int gender = -1;
		bool shiny = false;
		int friendship = MonsterParty::FRIENDSHIP_BASE;
		int eggSteps = 0;
		std::string usedKeys;		// もう 読んだ 記号
		for (int guard = 0; guard < 12; guard++)
		{
			const size_t comma = nickname.find(',');
			if (comma == std::string::npos || comma < 2)
			{
				break;
			}
			const std::string token = nickname.substr(0, comma);
			if (usedKeys.find(token[0]) != std::string::npos)
			{
				break;	// おなじ 記号が 2回めなら ニックネーム（「G1,～」のような 名前）
			}
			int value = 0;
			if (token[0] == 'H' && ToIntStrict(token.substr(1), value) && value > 0)
			{
				heldItemId = value;
			}
			else if (token[0] == 'B' && ToIntStrict(token.substr(1), value) && value > 0)
			{
				ballId = value;		// つかまえた 宝珠（ふるい セーブには ない）
			}
			else if (token[0] == 'N' && ToIntStrict(token.substr(1), value) && value >= 0 && value < MonsterParty::NATURE_COUNT)
			{
				nature = value;		// せいかく（ふるい セーブには ない）
			}
			else if (token[0] == 'A' && ToIntStrict(token.substr(1), value) && value >= 0 && value <= 1)
			{
				abilitySlot = value;	// とくせいの どちらか（ふるい セーブには ない）
			}
			else if (token[0] == 'G' && ToIntStrict(token.substr(1), value) && value >= 0 && value <= 2)
			{
				gender = value;			// 性別（ふるい セーブには ない）
			}
			else if (token == "S1")
			{
				shiny = true;			// 色違い
			}
			else if (token[0] == 'F' && ToIntStrict(token.substr(1), value) && value >= 0 && value <= MonsterParty::FRIENDSHIP_MAX)
			{
				friendship = value;		// なつき度（ふるい セーブには ない）
			}
			else if (token[0] == 'T' && ToIntStrict(token.substr(1), value) && value > 0)
			{
				eggSteps = value;		// タマゴの のこり歩数
			}
			else if (token[0] == 'I' && ParseSix(token.substr(1), iv, MonsterParty::IV_MAX))
			{
				hasIv = true;
			}
			else if (token[0] == 'E' && ParseSix(token.substr(1), ev, MonsterParty::EV_MAX))
			{
			}
			else
			{
				break;	// ここからは ニックネーム
			}
			usedKeys += token[0];
			nickname = nickname.substr(comma + 1);
		}

		const MonsterMasterData* master = data.GetMonster(nums[0]);
		if (master == nullptr)
		{
			return false;	// 存在しない図鑑番号
		}
		const int level = nums[1];
		if (level < 1 || level > MonsterParty::LEVEL_MAX)
		{
			return false;
		}
		if (nums[2] < 0 || nums[4] < 0 || nums[4] > STATUS_MAX)
		{
			return false;
		}

		out = MonsterInstance{};
		out.monsterId = nums[0];
		out.level = level;
		out.exp = nums[2];
		out.nickname = nickname.empty() ? master->name : nickname;
		out.ev = ev;
		if (hasIv)
		{
			out.iv = iv;
		}
		else
		{
			MonsterParty::RollIvs(out);	// 個体値が なかった 古いセーブ
		}

		const int maxHp = MonsterParty::CalcMaxHp(*master, out);
		out.currentHp = std::max(0, std::min(nums[3], maxHp));
		out.ailment = static_cast<StatusAilment>(nums[4]);
		out.heldItemId = heldItemId;
		if (ballId > 0)
		{
			out.ballId = ballId;
		}
		// せいかく・とくせいが なかった 古いセーブ：ここで きめる（つぎの セーブから のこる）
		MonsterParty::RollNature(out);
		if (nature >= 0)
		{
			out.nature = nature;
		}
		if (abilitySlot >= 0)
		{
			out.abilitySlot = abilitySlot;
		}
		// 性別が なかった 古いセーブ：ここで きめる（色違いには しない）
		MonsterParty::RollGender(*master, out);
		if (gender >= 0)
		{
			out.gender = gender;
		}
		out.shiny = shiny;
		out.friendship = friendship;
		out.eggSteps = eggSteps;

		for (size_t i = 0; i < out.moves.size(); i++)
		{
			const int moveId = nums[5 + i * 2];
			const int pp = nums[6 + i * 2];
			if (moveId == MonsterParty::MOVE_NONE)
			{
				continue;	// 空スロット
			}
			const MoveData* move = data.GetMove(moveId);
			if (move == nullptr)
			{
				return false;	// 存在しない技
			}
			out.moves[i].moveId = moveId;
			out.moves[i].currentPp = std::max(0, std::min(pp, move->pp));
		}
		return true;
	}
}

MonsterParty::MonsterParty()
{
}

MonsterParty::~MonsterParty()
{
}

void MonsterParty::Init(void)
{
	party_.clear();
}

void MonsterParty::Release(void)
{
	party_.clear();
}

bool MonsterParty::Add(const MonsterInstance& monster)
{
	if (IsFull())
	{
		return false;
	}
	party_.push_back(monster);
	return true;
}

bool MonsterParty::Remove(int index)
{
	if (index < 0 || index >= GetCount())
	{
		return false;
	}
	party_.erase(party_.begin() + index);
	return true;
}

bool MonsterParty::Swap(int a, int b)
{
	if (a < 0 || a >= GetCount() || b < 0 || b >= GetCount())
	{
		return false;
	}
	std::swap(party_[a], party_[b]);
	return true;
}

int MonsterParty::GetCount(void) const
{
	return static_cast<int>(party_.size());
}

bool MonsterParty::IsFull(void) const
{
	return GetCount() >= PARTY_MAX;
}

MonsterInstance* MonsterParty::Get(int index)
{
	if (index < 0 || index >= GetCount())
	{
		return nullptr;
	}
	return &party_[index];
}

const MonsterInstance* MonsterParty::Get(int index) const
{
	if (index < 0 || index >= GetCount())
	{
		return nullptr;
	}
	return &party_[index];
}

bool MonsterParty::HasAlive(void) const
{
	for (const auto& m : party_)
	{
		if (m.currentHp > 0)
		{
			return true;
		}
	}
	return false;
}

MonsterInstance* MonsterParty::GetFirstAlive(void)
{
	for (auto& m : party_)
	{
		if (m.currentHp > 0)
		{
			return &m;
		}
	}
	return nullptr;
}

void MonsterParty::HealAll(const MonsterData& data)
{
	for (auto& m : party_)
	{
		Heal(data, m);
	}
}

bool MonsterParty::Create(const MonsterData& data, int monsterId, int level, MonsterInstance& out)
{
	const MonsterMasterData* master = data.GetMonster(monsterId);
	if (master == nullptr)
	{
		return false;
	}

	level = ClampLevel(level);

	out = MonsterInstance{};
	out.monsterId = monsterId;
	out.nickname = master->name;	// 初期のニックネームは種族名
	out.level = level;
	out.exp = MonsterGrowth::GetExpForLevel(master->growthRate, level);	// そのレベルの最低経験値
	RollIvs(out);								// 個体値は 生まれたときに きまる
	RollNature(out);							// せいかく・とくせいも 生まれたときに きまる
	RollGender(*master, out);					// 性別
	RollShiny(out);								// 色違い
	out.currentHp = CalcMaxHp(*master, out);
	out.ailment = StatusAilment::NONE;

	// 習得レベル順に並べ、今のレベルまでに覚える技を集める
	std::vector<LearnEntry> learnset = master->learnset;
	std::stable_sort(learnset.begin(), learnset.end(),
		[](const LearnEntry& a, const LearnEntry& b) { return a.level < b.level; });

	std::vector<int> learned;
	for (const auto& e : learnset)
	{
		if (e.level > level)
		{
			break;
		}
		if (std::find(learned.begin(), learned.end(), e.moveId) != learned.end())
		{
			continue;	// 同じ技の重複は無視
		}
		learned.push_back(e.moveId);
	}

	// スロット数（4）を超えたら古い技から外す
	//   のこる 4つが ぜんぶ へんか技に なる ときは、外す 技の なかで いちばん あたらしい こうげき技を のこす
	if (learned.size() > out.moves.size())
	{
		auto isAttack = [&data](int moveId)
			{
				const MoveData* move = data.GetMove(moveId);
				return move != nullptr && move->power > 0;
			};
		const auto firstKept = learned.end() - out.moves.size();
		int attack = 0;
		if (std::none_of(firstKept, learned.end(), isAttack))
		{
			for (auto it = learned.begin(); it != firstKept; ++it)
			{
				if (isAttack(*it))
				{
					attack = *it;
				}
			}
		}
		learned.erase(learned.begin(), firstKept);
		if (attack != 0)
		{
			learned.front() = attack;
		}
	}

	for (size_t i = 0; i < learned.size(); i++)
	{
		const MoveData* move = data.GetMove(learned[i]);
		out.moves[i].moveId = learned[i];
		out.moves[i].currentPp = (move != nullptr) ? move->pp : 0;
	}

	return true;
}

void MonsterParty::Heal(const MonsterData& data, MonsterInstance& monster)
{
	const MonsterMasterData* master = data.GetMonster(monster.monsterId);
	if (master == nullptr || monster.IsEgg())
	{
		return;		// タマゴは かいふくしない（HP 0 の まま）
	}

	monster.currentHp = CalcMaxHp(*master, monster);
	monster.ailment = StatusAilment::NONE;

	for (auto& slot : monster.moves)
	{
		if (slot.moveId == MOVE_NONE)
		{
			continue;
		}
		const MoveData* move = data.GetMove(slot.moveId);
		if (move != nullptr)
		{
			slot.currentPp = move->pp;
		}
	}
}

// クラスの 中で 値を きめた 定数の 定義（std::min などに 参照で わたすため）
const int MonsterParty::IV_MAX;
const int MonsterParty::EV_MAX;
const int MonsterParty::EV_TOTAL_MAX;

int MonsterParty::CalcStat(const MonsterMasterData& master, const MonsterInstance& monster, int stat)
{
	if (stat < 0 || stat >= STAT_COUNT)
	{
		return 0;
	}
	const int level = ClampLevel(monster.level);
	const int iv = std::max(0, std::min(monster.iv[stat], IV_MAX));
	const int ev = std::max(0, std::min(monster.ev[stat], EV_MAX));
	const int core = (BaseOf(master, stat) * 2 + iv + ev / 4) * level / 100;
	if (stat == STAT_HP)
	{
		return core + level + 10;
	}
	int value = core + 5;
	if (stat == NatureUpStat(monster.nature))
	{
		value = value * 110 / 100;
	}
	else if (stat == NatureDownStat(monster.nature))
	{
		value = value * 90 / 100;
	}
	return value;
}

namespace
{
	// せいかくで かわる 能力の ならび（番号 n：n/5 が あがる、n%5 が さがる）
	const int NATURE_STATS[5] = { STAT_ATK, STAT_DEF, STAT_SPATK, STAT_SPDEF, STAT_SPD };
	const char* const NATURE_NAMES[MonsterParty::NATURE_COUNT] =
	{
		"ひたむき", "むてっぽう", "ちからじまん", "けんかっぱやい", "どっしり",
		"やさしい", "かたぶつ", "がんじょう", "いじっぱり", "のんびりや",
		"ものしり", "ゆめみがち", "まじめ", "うっかりや", "ていねい",
		"しとやか", "きまぐれ", "しんちょう", "おじょうさま", "おおらか",
		"おくびょう", "せっかち", "ようき", "むじゃき", "すなお",
	};
}

const char* MonsterParty::NatureName(int nature)
{
	return (nature >= 0 && nature < NATURE_COUNT) ? NATURE_NAMES[nature] : "";
}

int MonsterParty::NatureUpStat(int nature)
{
	if (nature < 0 || nature >= NATURE_COUNT || nature / 5 == nature % 5)
	{
		return -1;
	}
	return NATURE_STATS[nature / 5];
}

int MonsterParty::NatureDownStat(int nature)
{
	if (nature < 0 || nature >= NATURE_COUNT || nature / 5 == nature % 5)
	{
		return -1;
	}
	return NATURE_STATS[nature % 5];
}

const char* MonsterParty::StatShortName(int stat)
{
	switch (stat)
	{
	case STAT_HP:		return "HP";
	case STAT_ATK:		return "こうげき";
	case STAT_DEF:		return "ぼうぎょ";
	case STAT_SPATK:	return "とくこう";
	case STAT_SPDEF:	return "とくぼう";
	case STAT_SPD:		return "すばやさ";
	default:			return "";
	}
}

void MonsterParty::RollNature(MonsterInstance& monster)
{
	std::uniform_int_distribution<int> nature(0, NATURE_COUNT - 1);
	std::uniform_int_distribution<int> slot(0, 1);
	monster.nature = nature(Rng());
	monster.abilitySlot = slot(Rng());
}

void MonsterParty::RollIvs(MonsterInstance& monster)
{
	std::uniform_int_distribution<int> dist(0, IV_MAX);
	for (int& v : monster.iv)
	{
		v = dist(Rng());
	}
}

void MonsterParty::RollGender(const MonsterMasterData& master, MonsterInstance& monster)
{
	if (master.malePercent < 0)
	{
		monster.gender = GENDER_NONE;
		return;
	}
	std::uniform_int_distribution<int> dist(0, 99);
	monster.gender = (dist(Rng()) < master.malePercent) ? GENDER_MALE : GENDER_FEMALE;
}

void MonsterParty::RollShiny(MonsterInstance& monster)
{
	std::uniform_int_distribution<int> dist(0, SHINY_ODDS - 1);
	monster.shiny = (dist(Rng()) == 0);
}

void MonsterParty::AddFriendship(MonsterInstance& monster, int delta)
{
	if (monster.IsEgg())
	{
		return;
	}
	const int maxValue = FRIENDSHIP_MAX;
	monster.friendship = std::max(0, std::min(monster.friendship + delta, maxValue));
}

const char* MonsterParty::GenderMark(const MonsterInstance& monster)
{
	if (monster.IsEgg())
	{
		return "";
	}
	return (monster.gender == GENDER_MALE) ? "♂" : (monster.gender == GENDER_FEMALE ? "♀" : "");
}

std::string MonsterParty::Label(const MonsterInstance& monster)
{
	if (monster.IsEgg())
	{
		return "タマゴ";
	}
	return monster.nickname + GenderMark(monster) + (monster.shiny ? "★" : "");
}

const char* MonsterParty::FriendshipText(int friendship)
{
	if (friendship >= 250) { return "だいすき！ さいこうの なかよし"; }
	if (friendship >= 200) { return "とても なついている"; }
	if (friendship >= 160) { return "だいぶ なついてきた"; }
	if (friendship >= 100) { return "すこし なついている"; }
	if (friendship >= 50)  { return "まだ なれていない"; }
	return "こころを ひらいて いない";
}

int MonsterParty::GetEvTotal(const MonsterInstance& monster)
{
	int total = 0;
	for (int v : monster.ev)
	{
		total += v;
	}
	return total;
}

int MonsterParty::AddEvs(const MonsterData& data, MonsterInstance& monster, const std::array<int, STAT_COUNT>& gain)
{
	const MonsterMasterData* master = data.GetMonster(monster.monsterId);
	if (master == nullptr)
	{
		return 0;
	}
	const int oldMaxHp = CalcMaxHp(*master, monster);

	int total = GetEvTotal(monster);
	int added = 0;
	for (int i = 0; i < STAT_COUNT; i++)
	{
		const int add = std::min(std::max(0, gain[i]), std::min(EV_MAX - monster.ev[i], EV_TOTAL_MAX - total));
		if (add > 0)
		{
			monster.ev[i] += add;
			total += add;
			added += add;
		}
	}

	// 最大HPが 上がったら、いまの HP も おなじだけ 上げる（ひんしの ときは そのまま）
	const int newMaxHp = CalcMaxHp(*master, monster);
	if (monster.currentHp > 0 && newMaxHp != oldMaxHp)
	{
		monster.currentHp = std::max(1, std::min(newMaxHp, monster.currentHp + (newMaxHp - oldMaxHp)));
	}
	return added;
}

int MonsterParty::GetMaxHp(const MonsterData& data, const MonsterInstance& monster)
{
	const MonsterMasterData* master = data.GetMonster(monster.monsterId);
	return (master != nullptr) ? CalcMaxHp(*master, monster) : 0;
}

bool MonsterParty::Save(const std::string& path) const
{
	// いったん別名で書いてから差し替える（書き込み途中で失敗しても元のセーブが壊れない）
	const std::string tmpPath = path + ".tmp";
	{
		std::ofstream ofs(tmpPath, std::ios::trunc);
		if (!ofs.is_open())
		{
			return false;	// フォルダがない等
		}

		ofs << SAVE_MAGIC << "," << SAVE_VERSION << "\n";
		ofs << party_.size() << "\n";
		for (const auto& m : party_)
		{
			ofs << ToSaveLine(m) << "\n";
		}

		ofs.flush();
		if (!ofs)
		{
			ofs.close();
			std::remove(tmpPath.c_str());
			return false;
		}
	}

	std::remove(path.c_str());	// Windowsではrenameの前に既存ファイルを消す必要がある
	return std::rename(tmpPath.c_str(), path.c_str()) == 0;
}

bool MonsterParty::Load(const std::string& path, const MonsterData& data)
{
	std::ifstream ifs(path);
	if (!ifs.is_open())
	{
		return false;	// セーブデータがない
	}

	std::string line;

	// 1行目：識別子とバージョン
	if (!std::getline(ifs, line))
	{
		return false;
	}
	StripCr(line);
	if (line != std::string(SAVE_MAGIC) + "," + std::to_string(SAVE_VERSION))
	{
		return false;
	}

	// 2行目：手持ちの数
	if (!std::getline(ifs, line))
	{
		return false;
	}
	StripCr(line);
	int count = 0;
	if (!ToIntStrict(line, count) || count < 0 || count > PARTY_MAX)
	{
		return false;
	}

	// 3行目以降：1匹ずつ
	std::vector<MonsterInstance> loaded;
	for (int i = 0; i < count; i++)
	{
		if (!std::getline(ifs, line))
		{
			return false;
		}
		StripCr(line);

		MonsterInstance m;
		if (!ParseMonsterLine(line, data, m))
		{
			return false;
		}
		loaded.push_back(m);
	}

	party_ = loaded;	// 全部読めてから反映する
	return true;
}

std::string MonsterParty::ToSaveLine(const MonsterInstance& monster)
{
	std::ostringstream oss;
	oss << monster.monsterId << "," << monster.level << "," << monster.exp << ","
		<< monster.currentHp << "," << static_cast<int>(monster.ailment);
	for (const auto& slot : monster.moves)
	{
		oss << "," << slot.moveId << "," << slot.currentPp;
	}
	if (monster.heldItemId > 0)
	{
		oss << ",H" << monster.heldItemId;	// 持ち物
	}
	if (monster.ballId > 0)
	{
		oss << ",B" << monster.ballId;		// つかまえた 宝珠
	}
	if (monster.nature >= 0)
	{
		oss << ",N" << monster.nature;		// せいかく
	}
	oss << ",A" << monster.abilitySlot;		// とくせいの どちらか
	// 個体値・努力値
	oss << ",I";
	for (int i = 0; i < STAT_COUNT; i++)
	{
		oss << (i > 0 ? "/" : "") << monster.iv[i];
	}
	oss << ",E";
	for (int i = 0; i < STAT_COUNT; i++)
	{
		oss << (i > 0 ? "/" : "") << monster.ev[i];
	}
	if (monster.gender >= 0)
	{
		oss << ",G" << monster.gender;			// 性別
	}
	if (monster.shiny)
	{
		oss << ",S1";							// 色違い
	}
	oss << ",F" << monster.friendship;			// なつき度
	if (monster.eggSteps > 0)
	{
		oss << ",T" << monster.eggSteps;		// タマゴの のこり歩数
	}
	oss << "," << SanitizeName(monster.nickname);
	return oss.str();
}

bool MonsterParty::FromSaveLine(const std::string& line, const MonsterData& data, MonsterInstance& out)
{
	return ParseMonsterLine(line, data, out);
}