#include "MonsterData.h"
#include <cstdlib>
#include <algorithm>
#include <algorithm>
#include <cassert>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace
{
	// ---------- 文字列から enum への変換表 ----------

	const std::unordered_map<std::string, ElementType>& ElementTable(void)
	{
		static const std::unordered_map<std::string, ElementType> table =
		{
			{ "",               ElementType::NONE },	// 空欄はタイプなし（タイプ2用）
			{ "NONE",           ElementType::NONE },
			{ "FIRE",           ElementType::FIRE },
			{ "WATER",          ElementType::WATER },
			{ "WIND",           ElementType::WIND },
			{ "NORMAL",         ElementType::NORMAL },
			{ "JEWELRY",        ElementType::JEWELRY },
			{ "MACHINE",        ElementType::MACHINE },
			{ "SPIRIT",         ElementType::SPIRIT },
			{ "LIGHT",          ElementType::LIGHT },
			{ "DARK",           ElementType::DARK },
			{ "DRAGON",         ElementType::DRAGON },
			{ "SOUND",          ElementType::SOUND },
			{ "ILLUSION",       ElementType::ILLUSION },
			{ "KARMA",          ElementType::KARMA },
			{ "ICE",            ElementType::ICE },
			{ "POISON",         ElementType::POISON },
			{ "SOIL",           ElementType::SOIL },
			{ "MARTIAL_COMBAT", ElementType::MARTIAL_COMBAT },
			{ "GOD",            ElementType::GOD },
		};
		return table;
	}

	const std::unordered_map<std::string, MoveEffect>& EffectTable(void)
	{
		static const std::unordered_map<std::string, MoveEffect> table =
		{
			{ "",          MoveEffect::NONE },
			{ "NONE",      MoveEffect::NONE },
			{ "POISON",    MoveEffect::POISON },
			{ "PARALYSIS", MoveEffect::PARALYSIS },
			{ "ATK_UP",    MoveEffect::ATK_UP },
			{ "DEF_DOWN",  MoveEffect::DEF_DOWN },
			{ "HEAL",      MoveEffect::HEAL },
			{ "RECOIL",    MoveEffect::RECOIL },
			{ "SLEEP",     MoveEffect::SLEEP },
			{ "BURN",      MoveEffect::BURN },
			{ "DREAM",     MoveEffect::DREAM },
			{ "COLD",      MoveEffect::COLD },
			{ "ATK_DOWN",  MoveEffect::ATK_DOWN },
			{ "DEF_UP",    MoveEffect::DEF_UP },
			{ "SPD_UP",    MoveEffect::SPD_UP },
			{ "SPD_DOWN",  MoveEffect::SPD_DOWN },
			{ "SPATK_UP",  MoveEffect::SPATK_UP },
			{ "SPATK_DOWN", MoveEffect::SPATK_DOWN },
			{ "SPDEF_UP",  MoveEffect::SPDEF_UP },
			{ "SPDEF_DOWN", MoveEffect::SPDEF_DOWN },
			{ "FLINCH",    MoveEffect::FLINCH },
			{ "MULTI_HIT", MoveEffect::MULTI_HIT },
			{ "DRAIN",     MoveEffect::DRAIN },
			{ "HIGH_CRIT", MoveEffect::HIGH_CRIT },
			{ "RECHARGE",  MoveEffect::RECHARGE },
			{ "PROTECT",   MoveEffect::PROTECT },
			{ "BIND",      MoveEffect::BIND },
			{ "WEATHER",   MoveEffect::WEATHER },
			{ "ATK_SPD_UP", MoveEffect::ATK_SPD_UP },
			{ "ATK_DEF_UP", MoveEffect::ATK_DEF_UP },
			{ "SPATK_SPDEF_UP", MoveEffect::SPATK_SPDEF_UP },
			{ "FAKE_OUT",  MoveEffect::FAKE_OUT },
			{ "ACC_UP", MoveEffect::ACC_UP },
			{ "ACC_DOWN", MoveEffect::ACC_DOWN },
			{ "EVA_UP", MoveEffect::EVA_UP },
			{ "EVA_DOWN", MoveEffect::EVA_DOWN },
			{ "CHARGE", MoveEffect::CHARGE },
			{ "SUBSTITUTE", MoveEffect::SUBSTITUTE },
			{ "REFLECT", MoveEffect::REFLECT },
			{ "LIGHT_SCREEN", MoveEffect::LIGHT_SCREEN },
			{ "BREAK_WALL", MoveEffect::BREAK_WALL },
			{ "SPIKES", MoveEffect::SPIKES },
			{ "TOXIC_SPIKES", MoveEffect::TOXIC_SPIKES },
			{ "STONES", MoveEffect::STONES },
			{ "CLEAR_HAZARD", MoveEffect::CLEAR_HAZARD },
			{ "OHKO", MoveEffect::OHKO },
			{ "FRIENDSHIP", MoveEffect::FRIENDSHIP },
		};
		return table;
	}

	const std::unordered_map<std::string, AbilityEffect>& AbilityEffectTable(void)
	{
		static const std::unordered_map<std::string, AbilityEffect> table =
		{
			{ "NONE", AbilityEffect::NONE }, { "PINCH", AbilityEffect::PINCH }, { "TYPE_BOOST", AbilityEffect::TYPE_BOOST },
			{ "ABSORB", AbilityEffect::ABSORB }, { "IMMUNE", AbilityEffect::IMMUNE }, { "RESIST", AbilityEffect::RESIST },
			{ "INTIMIDATE", AbilityEffect::INTIMIDATE }, { "CONTACT_STATUS", AbilityEffect::CONTACT_STATUS },
			{ "STATUS_IMMUNE", AbilityEffect::STATUS_IMMUNE }, { "GUTS", AbilityEffect::GUTS },
			{ "SPEED_BOOST", AbilityEffect::SPEED_BOOST }, { "REGEN", AbilityEffect::REGEN }, { "STURDY", AbilityEffect::STURDY },
			{ "TECHNICIAN", AbilityEffect::TECHNICIAN }, { "ADAPTABILITY", AbilityEffect::ADAPTABILITY },
			{ "SERENE", AbilityEffect::SERENE }, { "INNER_FOCUS", AbilityEffect::INNER_FOCUS }, { "CRIT_UP", AbilityEffect::CRIT_UP },
			{ "WEATHER_SET", AbilityEffect::WEATHER_SET }, { "WEATHER_SPEED", AbilityEffect::WEATHER_SPEED },
			{ "WEATHER_HEAL", AbilityEffect::WEATHER_HEAL }, { "CLEAR_BODY", AbilityEffect::CLEAR_BODY },
			{ "MULTISCALE", AbilityEffect::MULTISCALE }, { "RUN_AWAY", AbilityEffect::RUN_AWAY },
			{ "ACCURACY", AbilityEffect::ACCURACY }, { "MOXIE", AbilityEffect::MOXIE },
		};
		return table;
	}

	const std::unordered_map<std::string, StatusAilment>& AilmentTable(void)
	{
		static const std::unordered_map<std::string, StatusAilment> table =
		{
			{ "POISON", StatusAilment::POISON }, { "SLEEP", StatusAilment::SLEEP }, { "BURN", StatusAilment::BURN },
			{ "DREAM", StatusAilment::DREAM }, { "COLD", StatusAilment::COLD }, { "PARALYSIS", StatusAilment::PARALYSIS },
		};
		return table;
	}

	const std::unordered_map<std::string, Weather>& WeatherTable(void)
	{
		static const std::unordered_map<std::string, Weather> table =
		{
			{ "SUN", Weather::SUN }, { "RAIN", Weather::RAIN }, { "SAND", Weather::SAND }, { "SNOW", Weather::SNOW },
		};
		return table;
	}

	const std::unordered_map<std::string, AnimPos>& AnimPosTable(void)
	{
		static const std::unordered_map<std::string, AnimPos> table =
		{
			{ "",       AnimPos::TARGET },
			{ "TARGET", AnimPos::TARGET },
			{ "USER",   AnimPos::USER },
			{ "CENTER", AnimPos::CENTER },
		};
		return table;
	}

	const std::unordered_map<std::string, GrowthRate>& GrowthTable(void)
	{
		static const std::unordered_map<std::string, GrowthRate> table =
		{
			{ "FAST",   GrowthRate::FAST },
			{ "MEDIUM", GrowthRate::MEDIUM },
			{ "SLOW",   GrowthRate::SLOW },
		};
		return table;
	}

	// 変換表から探す。見つからなければ false（CSVの書き間違い）
	template <typename T>
	bool ParseEnum(const std::unordered_map<std::string, T>& table, const std::string& key, T& out)
	{
		auto it = table.find(key);
		if (it == table.end())
		{
			return false;
		}
		out = it->second;
		return true;
	}

	// 空欄は0、数字以外が入っていれば例外（呼び出し側でcatchする）
	int ToInt(const std::string& s)
	{
		return s.empty() ? 0 : std::stoi(s);
	}

	// ---------- CSVの読み込み ----------
	// 行ごとにセルへ分割して返す。空行と、#で始まる行は飛ばす。
	// 末尾が空欄のセルも残す（"a,b," は3セル）。
	bool ReadCsv(const std::string& path, std::vector<std::vector<std::string>>& rows)
	{
		std::ifstream ifs(path);
		if (!ifs.is_open())
		{
			return false;
		}

		rows.clear();
		std::string line;
		while (std::getline(ifs, line))
		{
			if (!line.empty() && line.back() == '\r')
			{
				line.pop_back();
			}
			if (line.empty() || line[0] == '#')
			{
				continue;
			}

			std::vector<std::string> cells;
			size_t start = 0;
			while (true)
			{
				size_t pos = line.find(',', start);
				if (pos == std::string::npos)
				{
					cells.push_back(line.substr(start));
					break;
				}
				cells.push_back(line.substr(start, pos - start));
				start = pos + 1;
			}

			// Excelが出力する「,,,,」だけの行は飛ばす
			bool allEmpty = true;
			for (const auto& c : cells)
			{
				if (!c.empty())
				{
					allEmpty = false;
					break;
				}
			}
			if (allEmpty)
			{
				continue;
			}

			rows.push_back(cells);
		}
		return true;
	}
}

MonsterData::MonsterData()
{
}

MonsterData::~MonsterData()
{
}

void MonsterData::Init(void)
{
}

void MonsterData::Load(void)
{
	// 順番に注意：習得技・進化は、モンスターと技を先に読み込んでおく必要がある
	bool ok = true;
	ok &= LoadTypeChart("Data/CSVData/TypeChart.csv");
	ok &= LoadMoves("Data/CSVData/Move.csv");
	ok &= LoadMonsters("Data/CSVData/MonsterMaster.csv");
	ok &= LoadLearnset("Data/CSVData/MonsterLearnset.csv");
	ok &= LoadEvolution("Data/CSVData/MonsterEvolution.csv");
	ok &= LoadMoveAnims("Data/CSVData/MoveAnim.csv");
	LoadBreed("Data/CSVData/MonsterBreed.csv");		// 性別・タマゴ（なくても うごく）

	// バトルの ついか要素（ファイルが なくても うごく）
	LoadMoveExtras("Data/CSVData/MoveExtra.csv");
	LoadAbilities("Data/CSVData/Ability.csv");
	LoadMonsterAbilities("Data/CSVData/MonsterAbility.csv");

	//// 失敗したらパスやCSVの内容（タイプの綴りなど）を確認する
	//assert(ok && "CSVの読み込みに失敗しました");
}

void MonsterData::LoadEnd(void)
{
}

void MonsterData::Update(void)
{
}

void MonsterData::Draw(void)
{
}

void MonsterData::Release(void)
{
	moves_.clear();
	monsters_.clear();
	moveAnims_.clear();
}

bool MonsterData::LoadTypeChart(const std::string& path)
{
	// 未記入の部分は等倍(1.0)にしておく
	for (auto& row : typeChart_)
	{
		row.fill(1.0f);
	}

	std::ifstream ifs(path);
	if (!ifs.is_open())
	{
		return false;	// ファイルが開けない
	}

	const int max = static_cast<int>(ElementType::MAX);
	std::string line;
	for (int a = 0; a < max && std::getline(ifs, line); a++)
	{
		std::stringstream ss(line);
		std::string cell;
		for (int d = 0; d < max && std::getline(ss, cell, ','); d++)
		{
			typeChart_[a][d] = std::stof(cell);
		}
	}
	return true;
}

float MonsterData::GetTypeEffectiveness(ElementType atk, ElementType def1, ElementType def2) const
{
	if (atk == ElementType::NONE || def1 == ElementType::NONE)
	{
		return 1.0f;
	}

	float rate = typeChart_[static_cast<int>(atk)][static_cast<int>(def1)];
	if (def2 != ElementType::NONE)	// NONEは-1なので添字に使わない
	{
		rate *= typeChart_[static_cast<int>(atk)][static_cast<int>(def2)];
	}
	return rate;
}

// 倒したときに もらえる 努力値（MonsterMaster.csv の 19列目）
//   書き方：「能力:数」を | で つなぐ。例）SPATK:2|SPD:1
//   能力：HP ATK DEF SPATK SPDEF SPD。空なら 何も もらえない。まちがった つづりは 無視する（データチェックで 見つかる）
static void ParseEvYield(const std::string& text, std::array<int, STAT_COUNT>& out)
{
	out.fill(0);
	static const char* const KEYS[STAT_COUNT] = { "HP", "ATK", "DEF", "SPATK", "SPDEF", "SPD" };
	size_t start = 0;
	while (start < text.size())
	{
		size_t bar = text.find('|', start);
		if (bar == std::string::npos)
		{
			bar = text.size();
		}
		const std::string entry = text.substr(start, bar - start);
		start = bar + 1;
		const size_t colon = entry.find(':');
		if (colon == std::string::npos)
		{
			continue;
		}
		const std::string key = entry.substr(0, colon);
		const int value = std::atoi(entry.substr(colon + 1).c_str());
		for (int i = 0; i < STAT_COUNT; i++)
		{
			if (key == KEYS[i])
			{
				out[i] = std::max(0, value);
			}
		}
	}
}

// 技：#技ID,技名,タイプ,威力,命中率,最大PP,優先度,追加効果,効果の数値,効果の発動確率,説明,アニメID(省略可),相手用アニメID(省略可)
bool MonsterData::LoadMoves(const std::string& path)
{
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}

	moves_.clear();
	try
	{
		for (const auto& r : rows)
		{
			if (r.size() < 11)
			{
				return false;	// 列が足りない
			}

			// 技名が空の行は「あとで作る予定の枠」として飛ばす
			if (r[1].empty())
			{
				continue;
			}

			MoveData m{};
			m.id = ToInt(r[0]);
			m.name = r[1];
			if (!ParseEnum(ElementTable(), r[2], m.type))
			{
				return false;	// タイプの綴り間違い
			}
			m.power = ToInt(r[3]);
			m.accuracy = ToInt(r[4]);
			m.pp = ToInt(r[5]);
			m.priority = ToInt(r[6]);
			if (!ParseEnum(EffectTable(), r[7], m.effect))
			{
				return false;	// 追加効果の綴り間違い
			}
			m.effectValue = ToInt(r[8]);
			m.effectChance = ToInt(r[9]);
			m.description = r[10];
			m.animId = (r.size() > 11) ? ToInt(r[11]) : 0;	// 技エフェクトのID（省略可）
			m.enemyAnimId = (r.size() > 12) ? ToInt(r[12]) : 0;	// 相手が使うときのエフェクトID（省略可）

			// 分類（省略可）。空なら、威力があれば物理・なければ変化
			const std::string cat = (r.size() > 13) ? r[13] : "";
			if (cat == "SPECIAL")		{ m.category = MoveCategory::SPECIAL; }
			else if (cat == "STATUS")	{ m.category = MoveCategory::STATUS; }
			else if (cat == "PHYSICAL")	{ m.category = MoveCategory::PHYSICAL; }
			else if (cat.empty())		{ m.category = (m.power > 0) ? MoveCategory::PHYSICAL : MoveCategory::STATUS; }
			else						{ return false;	/* 分類の綴り間違い */ }
			if (m.power <= 0)
			{
				m.category = MoveCategory::STATUS;	// 威力0は必ず変化技
			}

			moves_[m.id] = m;
		}
	}
	catch (const std::exception&)
	{
		return false;	// 数字の列に数字以外が入っている
	}
	return true;
}

// モンスター：#図鑑番号,名前,タイプ1,タイプ2,HP,攻撃,防御,素早さ,成長率,基礎経験値,捕獲率,
//             アイコン,正面,背面,鳴き声,説明
bool MonsterData::LoadMonsters(const std::string& path)
{
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}

	monsters_.clear();
	try
	{
		for (const auto& r : rows)
		{
			if (r.size() < 16)
			{
				return false;
			}

			// 名前や成長率・HPが空の行は「まだ作っていないモンスター」として飛ばす
			// （以前はここで読み込みが止まり、それ以降のモンスターが全部読めなかった）
			if (r[1].empty() || r[8].empty() || r[4].empty())
			{
				continue;
			}

			MonsterMasterData m{};
			m.id = ToInt(r[0]);
			m.name = r[1];
			if (!ParseEnum(ElementTable(), r[2], m.type1)
				|| !ParseEnum(ElementTable(), r[3], m.type2)
				|| !ParseEnum(GrowthTable(), r[8], m.growthRate))
			{
				return false;
			}
			m.baseHp = ToInt(r[4]);
			m.baseAttack = ToInt(r[5]);
			m.baseDefense = ToInt(r[6]);
			m.baseSpeed = ToInt(r[7]);
			// 特攻・特防（16・17列目。省略したら攻撃・防御と同じ）
			m.baseSpAttack = (r.size() > 16 && !r[16].empty()) ? ToInt(r[16]) : m.baseAttack;
			m.baseSpDefense = (r.size() > 17 && !r[17].empty()) ? ToInt(r[17]) : m.baseDefense;
			m.baseExp = ToInt(r[9]);
			m.catchRate = ToInt(r[10]);
			m.iconPath = r[11];
			m.frontPath = r[12];
			m.backPath = r[13];
			m.crySoundPath = r[14];
			m.description = r[15];
			ParseEvYield((r.size() > 18) ? r[18] : std::string(), m.evYield);	// 倒したときの 努力値（省略可）

			monsters_[m.id] = m;
		}
	}
	catch (const std::exception&)
	{
		return false;
	}
	return true;
}

// 習得技：#図鑑番号,習得レベル,技ID （モンスター・技を先に読み込むこと）
bool MonsterData::LoadLearnset(const std::string& path)
{
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}

	for (auto& pair : monsters_)
	{
		pair.second.learnset.clear();
	}

	bool ok = true;
	try
	{
		for (const auto& r : rows)
		{
			if (r.size() < 3)
			{
				return false;
			}

			auto it = monsters_.find(ToInt(r[0]));
			if (it == monsters_.end() || GetMove(ToInt(r[2])) == nullptr)
			{
				ok = false;		// 存在しないモンスターか技を指している（この行だけ飛ばす）
				continue;
			}

			LearnEntry e{};
			e.level = ToInt(r[1]);
			e.moveId = ToInt(r[2]);
			it->second.learnset.push_back(e);
		}
	}
	catch (const std::exception&)
	{
		return false;
	}
	return ok;
}

// 進化：#図鑑番号,進化先図鑑番号,必要レベル,必要アイテムID,条件(FRIEND:なつき度 / TRADE。省略可)
bool MonsterData::LoadEvolution(const std::string& path)
{
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}

	for (auto& pair : monsters_)
	{
		pair.second.evolutions.clear();
	}

	bool ok = true;
	try
	{
		for (const auto& r : rows)
		{
			if (r.size() < 4)
			{
				return false;
			}

			auto it = monsters_.find(ToInt(r[0]));
			if (it == monsters_.end() || GetMonster(ToInt(r[1])) == nullptr)
			{
				ok = false;		// 存在しないモンスターを指している（この行だけ飛ばす）
				continue;
			}

			Evolution e{};
			e.toId = ToInt(r[1]);
			e.level = ToInt(r[2]);
			e.itemId = ToInt(r[3]);
			// 5列目（省略可）：FRIEND:なつき度 ／ TRADE（こうかん）
			const std::string cond = (r.size() > 4) ? r[4] : "";
			if (cond == "TRADE")
			{
				e.trade = true;
			}
			else if (cond.compare(0, 6, "FRIEND") == 0)
			{
				e.friendship = (cond.size() > 7) ? ToInt(cond.substr(7)) : 160;
			}
			it->second.evolutions.push_back(e);
		}
	}
	catch (const std::exception&)
	{
		return false;
	}
	return ok;
}

// 性別・タマゴ：#図鑑番号,オスの割合(%。-1=性別なし),タマゴグループ(|区切り),かえるまでの歩数,タマゴわざの技ID(|区切り)
bool MonsterData::LoadBreed(const std::string& path)
{
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}
	auto split = [](const std::string& s)
		{
			std::vector<std::string> out;
			std::stringstream ss(s);
			std::string cell;
			while (std::getline(ss, cell, '|'))
			{
				if (!cell.empty())
				{
					out.push_back(cell);
				}
			}
			return out;
		};
	bool ok = true;
	for (const auto& r : rows)
	{
		try
		{
			auto it = monsters_.find(ToInt(r[0]));
			if (it == monsters_.end() || r.size() < 4)
			{
				ok = false;
				continue;
			}
			MonsterMasterData& m = it->second;
			m.malePercent = ToInt(r[1]);
			m.eggGroups = split(r[2]);
			m.hatchSteps = std::max(1, ToInt(r[3]));
			m.eggMoves.clear();
			if (r.size() > 4)
			{
				for (const std::string& id : split(r[4]))
				{
					if (GetMove(ToInt(id)) != nullptr)
					{
						m.eggMoves.push_back(ToInt(id));
					}
				}
			}
		}
		catch (const std::exception&)
		{
			ok = false;
		}
	}
	return ok;
}

bool MonsterData::ParseElement(const std::string& name, ElementType& out)
{
	return !name.empty() && ParseEnum(ElementTable(), name, out);
}

std::string MonsterData::PictureOf(const std::string& path, const MonsterInstance& mon)
{
	if (mon.IsEgg())
	{
		return EGG_IMAGE;
	}
	if (!mon.shiny || path.empty())
	{
		return path;
	}
	// 色違いの 絵が あるかは 1回だけ しらべて おぼえておく
	static std::unordered_map<std::string, std::string> cache;
	auto it = cache.find(path);
	if (it != cache.end())
	{
		return it->second;
	}
	const size_t dot = path.rfind('.');
	std::string shinyPath = (dot == std::string::npos) ? path : path.substr(0, dot) + "_shiny" + path.substr(dot);
	std::ifstream ifs(shinyPath, std::ios::binary);
	if (!ifs.is_open())
	{
		shinyPath = path;
	}
	cache[path] = shinyPath;
	return shinyPath;
}

// 技エフェクト：#アニメID,画像パス,1コマ幅,1コマ高さ,コマ数,横のコマ数,1コマのフレーム数,拡大率(%),繰り返し,合成(NORMAL/ADD),位置(TARGET/USER/CENTER)
bool MonsterData::LoadMoveAnims(const std::string& path)
{
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}

	moveAnims_.clear();
	try
	{
		for (const auto& r : rows)
		{
			if (r.size() < 11)
			{
				return false;
			}

			MoveAnimData a{};
			a.id = ToInt(r[0]);
			a.imagePath = r[1];
			a.frameW = ToInt(r[2]);
			a.frameH = ToInt(r[3]);
			a.frameCount = ToInt(r[4]);
			a.columns = ToInt(r[5]);
			a.frameTime = ToInt(r[6]);
			a.scalePercent = ToInt(r[7]);
			a.loops = ToInt(r[8]);

			if (r[9] == "ADD")
			{
				a.additive = true;
			}
			else if (!r[9].empty() && r[9] != "NORMAL")
			{
				return false;	// 合成の綴り間違い
			}
			if (!ParseEnum(AnimPosTable(), r[10], a.pos))
			{
				return false;	// 位置の綴り間違い
			}

			// 空欄・0は既定値にする
			if (a.frameW <= 0 || a.frameH <= 0)
			{
				return false;	// コマのサイズは必須
			}
			if (a.frameCount <= 0) { a.frameCount = 1; }
			if (a.columns <= 0) { a.columns = a.frameCount; }
			if (a.frameTime <= 0) { a.frameTime = 3; }
			if (a.scalePercent <= 0) { a.scalePercent = 100; }
			if (a.loops <= 0) { a.loops = 1; }

			moveAnims_[a.id] = a;
		}
	}
	catch (const std::exception&)
	{
		return false;
	}
	return true;
}

// ---------------------------------------------------------------------------
// バトルの ついか要素：とくせい・技の 追加効果
// ---------------------------------------------------------------------------

bool MonsterData::LoadMoveExtras(const std::string& path)
{
	// 技ID,追加効果,効果の数値,発動確率,いりょく(空なら そのまま),優先度(空なら そのまま)
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}
	bool ok = true;
	for (const auto& r : rows)
	{
		try
		{
			if (r.size() < 4)
			{
				ok = false;
				continue;
			}
			auto it = moves_.find(ToInt(r[0]));
			MoveEffect effect = MoveEffect::NONE;
			if (it == moves_.end() || !ParseEnum(EffectTable(), r[1], effect))
			{
				ok = false;
				continue;
			}
			MoveData& m = it->second;
			m.effect = effect;
			m.effectValue = ToInt(r[2]);
			m.effectChance = ToInt(r[3]);
			if (r.size() > 4 && !r[4].empty())
			{
				m.power = ToInt(r[4]);
			}
			if (r.size() > 5 && !r[5].empty())
			{
				m.priority = ToInt(r[5]);
			}
		}
		catch (const std::exception&)
		{
			ok = false;
		}
	}
	return ok;
}

bool MonsterData::LoadAbilities(const std::string& path)
{
	// ID,名前,はたらき,対象,数値,説明
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}
	abilities_.clear();
	bool ok = true;
	for (const auto& r : rows)
	{
		try
		{
			if (r.size() < 5)
			{
				ok = false;
				continue;
			}
			AbilityData a;
			a.id = ToInt(r[0]);
			a.name = r[1];
			if (!ParseEnum(AbilityEffectTable(), r[2], a.effect))
			{
				ok = false;
				continue;
			}
			// 対象は タイプ・じょうたいいじょう・天気 の どれか（空でもよい）
			const std::string& target = r[3];
			if (!target.empty()
				&& !ParseEnum(WeatherTable(), target, a.weather)
				&& !ParseEnum(AilmentTable(), target, a.ailment)
				&& !ParseEnum(ElementTable(), target, a.type))
			{
				ok = false;
				continue;
			}
			a.value = ToInt(r[4]);
			a.description = (r.size() > 5) ? r[5] : "";
			abilities_[a.id] = a;
		}
		catch (const std::exception&)
		{
			ok = false;
		}
	}
	return ok;
}

bool MonsterData::LoadMonsterAbilities(const std::string& path)
{
	// 図鑑番号,とくせい1,とくせい2
	std::vector<std::vector<std::string>> rows;
	if (!ReadCsv(path, rows))
	{
		return false;
	}
	bool ok = true;
	for (const auto& r : rows)
	{
		try
		{
			auto it = monsters_.find(ToInt(r[0]));
			if (it == monsters_.end())
			{
				ok = false;
				continue;
			}
			it->second.abilities.clear();
			for (size_t i = 1; i < r.size() && i <= 2; i++)
			{
				if (!r[i].empty() && abilities_.count(ToInt(r[i])) > 0)
				{
					it->second.abilities.push_back(ToInt(r[i]));
				}
			}
		}
		catch (const std::exception&)
		{
			ok = false;
		}
	}
	return ok;
}

const AbilityData* MonsterData::GetAbility(int id) const
{
	auto it = abilities_.find(id);
	return (it != abilities_.end()) ? &it->second : nullptr;
}

const AbilityData* MonsterData::GetAbilityOf(const MonsterInstance& mon) const
{
	const MonsterMasterData* master = GetMonster(mon.monsterId);
	if (master == nullptr || master->abilities.empty())
	{
		return nullptr;
	}
	const int slot = std::max(0, std::min(mon.abilitySlot, static_cast<int>(master->abilities.size()) - 1));
	return GetAbility(master->abilities[slot]);
}

const MoveAnimData* MonsterData::GetMoveAnim(int id) const
{
	auto it = moveAnims_.find(id);
	return (it != moveAnims_.end()) ? &it->second : nullptr;
}

const MoveData* MonsterData::GetMove(int id) const
{
	auto it = moves_.find(id);
	return (it != moves_.end()) ? &it->second : nullptr;
}

std::vector<int> MonsterData::GetMonsterIds(void) const
{
	std::vector<int> ids;
	ids.reserve(monsters_.size());
	for (const auto& pair : monsters_)
	{
		ids.push_back(pair.first);
	}
	std::sort(ids.begin(), ids.end());
	return ids;
}

std::vector<int> MonsterData::GetMoveIds(void) const
{
	std::vector<int> ids;
	ids.reserve(moves_.size());
	for (const auto& pair : moves_)
	{
		ids.push_back(pair.first);
	}
	std::sort(ids.begin(), ids.end());
	return ids;
}

const MonsterMasterData* MonsterData::GetMonster(int id) const
{
	auto it = monsters_.find(id);
	return (it != monsters_.end()) ? &it->second : nullptr;
}