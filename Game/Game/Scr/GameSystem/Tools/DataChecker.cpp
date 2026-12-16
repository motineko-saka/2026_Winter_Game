#include "DataChecker.h"
#include "../../AppSystem/Audio/SoundTable.h"
#include "../Object/NameFilter/NameFilter.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dirent.h>
#endif

namespace
{
	// ---------------------------------------------------------------------
	// ファイルの場所
	// ---------------------------------------------------------------------
	const std::string CSV_DIR = "Data/CSVData/";
	const std::string MAP_DIR = "Data/Map/Mapcsv/";
	const std::string STORY_DIR = "Data/Story/";
	const std::string CHARA_DIR = "Data/Image/Character/";		// 台本の @chara
	const std::string CHOICE_DIR = "Data/Image/Monster/nobel/";	// 台本の @choicecard

	// ---------------------------------------------------------------------
	// 使える つづり（ゲーム本体の 読み込み処理の 表と そろえること）
	// ---------------------------------------------------------------------
	const std::set<std::string> ELEMENTS = {
		"FIRE", "WATER", "WIND", "NORMAL", "JEWELRY", "MACHINE", "SPIRIT", "LIGHT", "DARK",
		"DRAGON", "SOUND", "ILLUSION", "KARMA", "ICE", "POISON", "SOIL", "MARTIAL_COMBAT", "GOD" };
	const std::set<std::string> GROWTHS = { "FAST", "MEDIUM", "SLOW" };
	const std::set<std::string> MOVE_EFFECTS = {
		"NONE", "POISON", "PARALYSIS", "ATK_UP", "DEF_DOWN", "HEAL", "RECOIL", "SLEEP", "BURN", "DREAM",
		"COLD", "ATK_DOWN", "DEF_UP", "SPD_UP", "SPD_DOWN", "SPATK_UP", "SPATK_DOWN", "SPDEF_UP", "SPDEF_DOWN",
		"FLINCH", "MULTI_HIT", "DRAIN", "HIGH_CRIT", "RECHARGE", "PROTECT", "BIND", "WEATHER",
		"ATK_SPD_UP", "ATK_DEF_UP", "SPATK_SPDEF_UP", "FAKE_OUT",
		"ACC_UP", "ACC_DOWN", "EVA_UP", "EVA_DOWN", "CHARGE", "SUBSTITUTE", "REFLECT", "LIGHT_SCREEN", "BREAK_WALL",
		"SPIKES", "TOXIC_SPIKES", "STONES", "CLEAR_HAZARD", "OHKO", "FRIENDSHIP" };
	const std::set<std::string> MOVE_CATEGORIES = { "", "PHYSICAL", "SPECIAL", "STATUS" };
	const std::set<std::string> ANIM_BLENDS = { "", "NORMAL", "ADD" };
	const std::set<std::string> ANIM_POSITIONS = { "", "TARGET", "USER", "CENTER" };
	const std::set<std::string> ITEM_CATEGORIES = { "MEDICINE", "BALL", "BATTLE", "EVOLUTION", "KEY", "HOLD", "SCROLL" };
	const std::set<std::string> ITEM_EFFECTS = {
		"NONE", "HEAL_HP", "REVIVE", "CURE_STATUS", "RESTORE_PP", "CATCH", "ATK_UP", "DEF_UP", "EVOLVE",
		"HOLD_ATK", "HOLD_DEF", "HOLD_SPATK", "HOLD_SPDEF", "HOLD_SPD", "HOLD_HEAL", "HOLD_CURE", "HOLD_EXP", "TEACH_MOVE",
		"REPEL", "HOLD_TYPE", "HOLD_CHOICE_ATK", "HOLD_CHOICE_SPATK", "HOLD_CHOICE_SPD", "HOLD_LIFE_ORB", "HOLD_SASH",
		"HOLD_FLINCH", "HOLD_QUICK", "HOLD_CRIT", "HOLD_SPIKY", "HOLD_DODGE", "HOLD_AIM", "HOLD_LONG_WEATHER", "HOLD_LONG_WALL",
		"HOLD_FRIEND", "HOLD_MONEY", "HOLD_NO_CHARGE", "HOLD_HAZARD_GUARD",
		"HOLD_BERRY_HP", "HOLD_BERRY_STAT", "HOLD_BERRY_RESIST", "HOLD_BERRY_PP" };
	const std::set<std::string> BALL_CONDITIONS = { "", "FIRST", "TURN", "DARK", "SEA", "SLEEP", "CAUGHT", "LOWLV", "LEVEL", "FRIEND", "HEAL" };
	const std::set<std::string> BERRY_STATS = { "ATK", "DEF", "SPATK", "SPDEF", "SPD" };
	const std::set<std::string> AILMENTS = { "", "ALL", "POISON", "SLEEP", "BURN", "DREAM", "COLD", "PARALYSIS" };
	const std::set<std::string> DIRECTIONS = { "UP", "DOWN", "LEFT", "RIGHT" };
	const std::set<std::string> TRIGGERS = { "ACTION", "TOUCH", "AUTO" };

	// 台本で 使える コマンド（Novel.hpp と NovelScene・GameScene の ぶん）
	const std::set<std::string> SCRIPT_COMMANDS = {
		"bg", "chara", "hide", "bgm", "bgmstop", "se", "wait", "clear", "jump", "end", "set", "on", "off",
		"if", "else", "endif", "choice", "choicecard",
		"give", "heal", "battle", "item", "trainer", "stepback", "nickname", "warp", "rematch",
		"actor", "walk", "walkto", "approach", "leave", "face", "emote", "remove",
		"surf", "trade", "check", "berry", "cry", "tradeevolve" };

	// ---------------------------------------------------------------------
	// 文字列の 補助
	// ---------------------------------------------------------------------
	bool IsSjisLead(unsigned char c)
	{
		return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
	}

	std::string Trim(const std::string& s)
	{
		const size_t a = s.find_first_not_of(" \t\r");
		const size_t b = s.find_last_not_of(" \t\r");
		return (a == std::string::npos) ? std::string() : s.substr(a, b - a + 1);
	}

	// 区切り文字で わける（Shift-JIS の 2バイト文字の 中では 区切らない）
	std::vector<std::string> SplitSjis(const std::string& s, char delim)
	{
		std::vector<std::string> out;
		std::string cur;
		for (size_t i = 0; i < s.size(); i++)
		{
			const unsigned char c = static_cast<unsigned char>(s[i]);
			if (IsSjisLead(c) && i + 1 < s.size())
			{
				cur += s[i];
				cur += s[i + 1];
				i++;
			}
			else if (s[i] == delim)
			{
				out.push_back(cur);
				cur.clear();
			}
			else
			{
				cur += s[i];
			}
		}
		out.push_back(cur);
		return out;
	}

	// 整数か（空は false）
	bool ParseInt(const std::string& text, int& out)
	{
		const std::string s = Trim(text);
		if (s.empty())
		{
			return false;
		}
		char* end = nullptr;
		const long v = std::strtol(s.c_str(), &end, 10);
		if (end == nullptr || *end != '\0')
		{
			return false;
		}
		out = static_cast<int>(v);
		return true;
	}

	bool FileExists(const std::string& path)
	{
		std::ifstream f(path.c_str(), std::ios::binary);
		return static_cast<bool>(f);
	}

	std::string Cell(const std::vector<std::string>& r, size_t i)
	{
		return (i < r.size()) ? Trim(r[i]) : std::string();
	}

	// 「a, b, c」の形に つなげる（エラーメッセージで 使える つづりを 見せる）
	std::string Join(const std::set<std::string>& names)
	{
		std::string s;
		for (const auto& n : names)
		{
			if (n.empty())
			{
				continue;
			}
			if (!s.empty())
			{
				s += ", ";
			}
			s += n;
		}
		return s;
	}

	// 中身が UTF-8 に 見えるか（日本語を ふくみ、UTF-8 として 正しい並び）
	//   このゲームの CSV と 台本は Shift-JIS で保存する。UTF-8 だと 文字化けしたり 読めなかったりする
	bool LooksUtf8(const std::string& bytes)
	{
		size_t i = 0;
		if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF
			&& static_cast<unsigned char>(bytes[1]) == 0xBB && static_cast<unsigned char>(bytes[2]) == 0xBF)
		{
			return true;	// BOM つき UTF-8
		}
		int multi = 0;
		while (i < bytes.size())
		{
			const unsigned char c = static_cast<unsigned char>(bytes[i]);
			int n = 0;
			if (c < 0x80) { i++; continue; }
			else if ((c & 0xE0) == 0xC0) n = 1;
			else if ((c & 0xF0) == 0xE0) n = 2;
			else if ((c & 0xF8) == 0xF0) n = 3;
			else return false;
			for (int k = 1; k <= n; k++)
			{
				if (i + k >= bytes.size() || (static_cast<unsigned char>(bytes[i + k]) & 0xC0) != 0x80)
				{
					return false;
				}
			}
			multi++;
			i += n + 1;
		}
		return multi > 0;
	}

	// 台本の コマンド行を 単語に わける（"…" は ひとまとまり）
	std::vector<std::string> Tokenize(const std::string& s)
	{
		std::vector<std::string> out;
		std::string cur;
		bool quote = false;
		bool has = false;
		for (size_t i = 0; i < s.size(); i++)
		{
			const char c = s[i];
			const unsigned char uc = static_cast<unsigned char>(c);
			if (IsSjisLead(uc) && i + 1 < s.size())
			{
				cur += c;
				cur += s[i + 1];
				i++;
				has = true;
			}
			else if (c == '"')
			{
				quote = !quote;
				has = true;
			}
			else if (!quote && (c == ' ' || c == '\t'))
			{
				if (has)
				{
					out.push_back(cur);
					cur.clear();
					has = false;
				}
			}
			else
			{
				cur += c;
				has = true;
			}
		}
		if (has)
		{
			out.push_back(cur);
		}
		return out;
	}

	// 画像ファイル（拡張子なしで 書かれていたら .png などを 試す）
	bool ImageExists(const std::string& dir, const std::string& name)
	{
		static const char* const EXTS[] = { "", ".png", ".jpg", ".jpeg", ".bmp", ".webp" };
		for (const char* e : EXTS)
		{
			if (FileExists(dir + name + e))
			{
				return true;
			}
		}
		return false;
	}

	// 条件式（a & !b & c>=3）から フラグ名を とりだす
	std::vector<std::string> FlagsInCondition(const std::string& condition)
	{
		std::vector<std::string> names;
		for (const std::string& raw : SplitSjis(condition, '&'))
		{
			std::string term = Trim(raw);
			if (term.empty())
			{
				continue;
			}
			static const char* const OPS[] = { "==", "!=", ">=", "<=", ">", "<" };
			size_t pos = std::string::npos;
			for (const char* o : OPS)
			{
				const size_t p = term.find(o);
				if (p != std::string::npos && p < pos)
				{
					pos = p;
				}
			}
			if (pos != std::string::npos)
			{
				term = Trim(term.substr(0, pos));
			}
			if (!term.empty() && term[0] == '!')
			{
				term = Trim(term.substr(1));
			}
			if (!term.empty() && term[0] == '$')
			{
				term = term.substr(1);
			}
			if (!term.empty())
			{
				names.push_back(term);
			}
		}
		return names;
	}

	// ゲーム本体が 自動で 立てる フラグか
	bool IsSystemFlag(const std::string& name)
	{
		if (name == "rosario" || name == "grand_palace_open")
		{
			return true;
		}
		auto numberedBetween = [&name](const std::string& head, const std::string& tail)
			{
				if (name.size() <= head.size() + tail.size()
					|| name.compare(0, head.size(), head) != 0
					|| name.compare(name.size() - tail.size(), tail.size(), tail) != 0)
				{
					return false;
				}
				const std::string mid = name.substr(head.size(), name.size() - head.size() - tail.size());
				return mid.find_first_not_of("0123456789") == std::string::npos;
			};
		return numberedBetween("event_", "_done")		// Event.csv の Once
			|| numberedBetween("trainer_", "_won")		// トレーナーに 勝った
			|| numberedBetween("rosario_", "")			// ロザリオ
			|| numberedBetween("caught_", "");			// でんせつの モンスターを つかまえた
	}

	// マップCSV の 大きさ（行数 × いちばん長い行の 列数）
	bool ReadMapSize(const std::string& path, int& w, int& h)
	{
		std::ifstream ifs(path.c_str());
		if (!ifs)
		{
			return false;
		}
		w = 0;
		h = 0;
		std::string line;
		while (std::getline(ifs, line))
		{
			line = Trim(line);
			if (line.empty())
			{
				continue;
			}
			const int cols = static_cast<int>(std::count(line.begin(), line.end(), ',')) + 1;
			w = std::max(w, cols);
			h++;
		}
		return true;
	}

	// フォルダの中の .txt を 並べる
	std::vector<std::string> ListTxt(const std::string& dir)
	{
		std::vector<std::string> names;
#ifdef _WIN32
		WIN32_FIND_DATAA fd;
		HANDLE h = FindFirstFileA((dir + "*.txt").c_str(), &fd);
		if (h != INVALID_HANDLE_VALUE)
		{
			do
			{
				if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				{
					names.push_back(fd.cFileName);
				}
			} while (FindNextFileA(h, &fd));
			FindClose(h);
		}
#else
		DIR* d = opendir(dir.c_str());
		if (d != nullptr)
		{
			while (dirent* e = readdir(d))
			{
				const std::string n = e->d_name;
				if (n.size() > 4 && n.compare(n.size() - 4, 4, ".txt") == 0)
				{
					names.push_back(n);
				}
			}
			closedir(d);
		}
#endif
		std::sort(names.begin(), names.end());
		return names;
	}
}

// =============================================================
// 結果
// =============================================================

std::string DataChecker::At(const std::string& file, int line)
{
	return file + " " + std::to_string(line) + "行目";
}

void DataChecker::Error(const std::string& where, const std::string& text)
{
	messages_.push_back({ true, "[エラー] " + where + "：" + text });
	errorCount_++;
}

void DataChecker::Warn(const std::string& where, const std::string& text)
{
	messages_.push_back({ false, "[注意]   " + where + "：" + text });
	warningCount_++;
}

// =============================================================
// 実行
// =============================================================

int DataChecker::Run(const std::string& reportPath)
{
	messages_.clear();
	notes_.clear();
	errorCount_ = 0;
	warningCount_ = 0;

	// 読む順番が だいじ（あとの チェックは まえに 読んだ ID を 使う）
	CheckStages();
	CheckWarps();
	CheckBlocks();
	CheckMoveAnims();
	CheckMoves();
	CheckMonsters();
	CheckLearnsets();
	CheckItems();
	CheckEvolutions();
	CheckShops();
	CheckEncounters();
	CheckTrainers();
	CheckTrainerSpawns();
	CheckBattleBackgrounds();
	CheckPalaceGimmicks();
	CheckPalaces();
	CheckGrandPalace();
	CheckNgNames();
	CheckDebugStory();
	CheckQuizzes();
	CheckEvents();
	CheckBallEffects();
	CheckSounds();
	CheckScripts();
	CheckFlags();
	ListUnusedScripts();

	std::ofstream ofs(reportPath.c_str(), std::ios::trunc);
	if (ofs)
	{
		ofs << "データチェックの けっか\n";
		ofs << "エラー " << errorCount_ << "件 ／ 注意 " << warningCount_ << "件\n";
		ofs << "  エラー … このままだと 動かない・読み込まれない\n";
		ofs << "  注意   … 動くけれど たぶん まちがい（わざとなら そのままで よい）\n\n";
		if (messages_.empty())
		{
			ofs << "問題は 見つかりませんでした。\n";
		}
		// エラーを 先に、注意を あとに
		for (int pass = 0; pass < 2; pass++)
		{
			for (const Message& m : messages_)
			{
				if (m.error == (pass == 0))
				{
					ofs << m.text << "\n";
				}
			}
		}
		if (!notes_.empty())
		{
			ofs << "\n---- メモ（数には 入れていません） ----\n";
			for (const std::string& n : notes_)
			{
				ofs << n << "\n";
			}
		}
	}
	return errorCount_;
}

void DataChecker::RunAtStartup(void)
{
#ifdef _DEBUG
	DataChecker checker;
	checker.Run("DataCheck.txt");
	if (checker.GetErrorCount() > 0 || checker.GetWarningCount() > 0)
	{
		const std::string text = "データチェック：エラー " + std::to_string(checker.GetErrorCount())
			+ "件 ／ 注意 " + std::to_string(checker.GetWarningCount()) + "件\n\n"
			+ "くわしくは 実行フォルダの DataCheck.txt を 見てください。\n"
			+ "（このチェックは Debug ビルドの ときだけ 動きます）";
#ifdef _WIN32
		MessageBoxA(NULL, text.c_str(), "データチェック", MB_OK | (checker.GetErrorCount() > 0 ? MB_ICONERROR : MB_ICONWARNING));
#endif
	}
#endif
}

// =============================================================
// 読み込みの 補助
// =============================================================

bool DataChecker::ReadRows(const std::string& path, std::vector<Row>& rows, bool required)
{
	rows.clear();
	std::ifstream ifs(path.c_str(), std::ios::binary);
	if (!ifs)
	{
		if (required)
		{
			Error(path, "ファイルが 見つかりません");
		}
		return false;
	}
	std::stringstream ss;
	ss << ifs.rdbuf();
	const std::string bytes = ss.str();
	if (LooksUtf8(bytes))
	{
		Error(path, "文字コードが UTF-8 に なっています。Shift-JIS（ANSI）で 保存しなおしてください");
	}

	std::istringstream in(bytes);
	std::string line;
	int lineNo = 0;
	while (std::getline(in, line))
	{
		lineNo++;
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}
		if (Trim(line).empty() || line[0] == '#')
		{
			continue;
		}
		Row r;
		r.line = lineNo;
		r.cells = SplitSjis(line, ',');
		rows.push_back(r);
	}
	return true;
}

void DataChecker::CheckEncoding(const std::string& path)
{
	std::ifstream ifs(path.c_str(), std::ios::binary);
	if (!ifs)
	{
		return;
	}
	std::stringstream ss;
	ss << ifs.rdbuf();
	if (LooksUtf8(ss.str()))
	{
		Error(path, "文字コードが UTF-8 に なっています。Shift-JIS（ANSI）で 保存しなおしてください");
	}
}

void DataChecker::CheckFile(const std::string& path, const std::string& where, const std::string& what, bool required)
{
	if (path.empty())
	{
		if (required)
		{
			Error(where, what + "が 空です");
		}
		return;
	}
	if (!FileExists(path))
	{
		Error(where, what + "「" + path + "」が 見つかりません");
	}
}

void DataChecker::CheckImageSpec(const std::string& spec, const std::string& where)
{
	if (spec.empty())
	{
		return;	// 画像なし（仮の 四角で 表示される）
	}
	// フォルダ指定（/ で おわる）→ その中の Idle.png
	if (spec.back() == '/' || spec.back() == '\\')
	{
		CheckFile(spec + "Idle.png", where, "画像", true);
		return;
	}
	// 向きごと（| 区切り）／ 末尾の @3x4 などは とりのぞく
	for (std::string part : SplitSjis(spec, '|'))
	{
		part = Trim(part);
		const size_t at = part.rfind('@');
		if (at != std::string::npos)
		{
			part = part.substr(0, at);
		}
		if (!part.empty())
		{
			CheckFile(part, where, "画像", true);
		}
	}
}

bool DataChecker::CheckTile(int stageId, int x, int y, const std::string& where, const std::string& what)
{
	auto it = stages_.find(stageId);
	if (it == stages_.end())
	{
		Error(where, what + "の ステージID " + std::to_string(stageId) + " は StageList.csv に ありません");
		return false;
	}
	const StageInfo& st = it->second;
	if (st.width > 0 && (x < 0 || y < 0 || x >= st.width || y >= st.height))
	{
		Error(where, what + "の マス (" + std::to_string(x) + "," + std::to_string(y) + ") が マップの 外です（ステージ "
			+ std::to_string(stageId) + " は " + std::to_string(st.width) + "×" + std::to_string(st.height) + "）");
		return false;
	}
	return true;
}

void DataChecker::UseCondition(const std::string& condition, const std::string& where)
{
	for (const std::string& name : FlagsInCondition(condition))
	{
		if (usedFlags_.find(name) == usedFlags_.end())
		{
			usedFlags_[name] = where;
		}
	}
}

void DataChecker::UseScript(const std::string& path, const std::string& usedBy)
{
	if (path.empty())
	{
		return;
	}
	if (scripts_.find(path) == scripts_.end())
	{
		scripts_[path] = usedBy;
	}
}

// =============================================================
// マップ
// =============================================================

void DataChecker::CheckStages(void)
{
	const std::string file = MAP_DIR + "StageList.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, true);
	// マップID,地面csv,オブジェクトcsv,マップチップ画像,チップ幅,チップ高さ,横の数,縦の数,地名
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int id = 0;
		if (!ParseInt(Cell(r.cells, 0), id))
		{
			Error(at, "マップIDが 数字では ありません");
			continue;
		}
		if (stages_.count(id) > 0)
		{
			Error(at, "マップID " + std::to_string(id) + " が 2回 出てきます");
		}
		StageInfo info;
		const std::string ground = Cell(r.cells, 1);
		CheckFile(ground, at, "地面の CSV", true);
		if (!ground.empty() && FileExists(ground))
		{
			ReadMapSize(ground, info.width, info.height);
		}
		const std::string object = Cell(r.cells, 2);
		if (!object.empty())
		{
			CheckFile(object, at, "オブジェクトの CSV", false);
			int ow = 0;
			int oh = 0;
			if (FileExists(object) && ReadMapSize(object, ow, oh) && (ow != info.width || oh != info.height))
			{
				Warn(at, "地面（" + std::to_string(info.width) + "×" + std::to_string(info.height) + "）と オブジェクト（"
					+ std::to_string(ow) + "×" + std::to_string(oh) + "）の 大きさが ちがいます");
			}
		}
		CheckFile(Cell(r.cells, 3), at, "マップチップ画像", true);
		for (int c = 4; c <= 7; c++)
		{
			int v = 0;
			if (!ParseInt(Cell(r.cells, c), v) || v <= 0)
			{
				Error(at, std::to_string(c + 1) + "列目（チップの 大きさ・数）が 正しい数字では ありません");
			}
		}
		stages_[id] = info;
	}
}

void DataChecker::CheckWarps(void)
{
	const std::string file = MAP_DIR + "WarpList.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, false);
	// ステージID,ワープ元X,ワープ元Y,移動先ステージID,移動先X,移動先Y
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int v[6] = {};
		bool ok = true;
		for (int i = 0; i < 6; i++)
		{
			ok = ok && ParseInt(Cell(r.cells, i), v[i]);
		}
		if (!ok)
		{
			Error(at, "数字では ない 列が あります");
			continue;
		}
		CheckTile(v[0], v[1], v[2], at, "ワープ元");
		CheckTile(v[3], v[4], v[5], at, "ワープ先");
	}
}

void DataChecker::CheckBlocks(void)
{
	const std::string file = MAP_DIR + "BlockList.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, false);
	for (const Row& r : rows)
	{
		int stage = 0;
		int chip = 0;
		if (!ParseInt(Cell(r.cells, 0), stage) || !ParseInt(Cell(r.cells, 1), chip))
		{
			Error(At(file, r.line), "数字では ない 列が あります");
			continue;
		}
		if (stage != -1 && stages_.count(stage) == 0)
		{
			Error(At(file, r.line), "ステージID " + std::to_string(stage) + " は StageList.csv に ありません（全ステージなら -1）");
		}
	}
}

// =============================================================
// モンスター・技
// =============================================================

void DataChecker::CheckMoveAnims(void)
{
	const std::string file = CSV_DIR + "MoveAnim.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, false);
	// エフェクトID,パス,1コマ幅,1コマ高さ,コマ数,横のコマ数,1コマのフレーム数,拡大率,繰り返し,合成,位置
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int id = 0;
		if (!ParseInt(Cell(r.cells, 0), id))
		{
			Error(at, "エフェクトIDが 数字では ありません");
			continue;
		}
		if (Cell(r.cells, 1).empty())
		{
			continue;	// まだ 作っていない行
		}
		moveAnims_.insert(id);
		CheckFile(Cell(r.cells, 1), at, "エフェクト画像", true);
		if (ANIM_BLENDS.count(Cell(r.cells, 9)) == 0)
		{
			Error(at, "合成「" + Cell(r.cells, 9) + "」は ありません（NORMAL, ADD）");
		}
		if (ANIM_POSITIONS.count(Cell(r.cells, 10)) == 0)
		{
			Error(at, "位置「" + Cell(r.cells, 10) + "」は ありません（" + Join(ANIM_POSITIONS) + "）");
		}
	}
}

void DataChecker::CheckMoves(void)
{
	const std::string file = CSV_DIR + "Move.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, true);
	// 技ID,技名,タイプ,威力,命中率,最大PP,優先度,追加効果,効果の数値,発動確率,説明,自分のエフェクト,相手のエフェクト,分類
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int id = 0;
		if (!ParseInt(Cell(r.cells, 0), id))
		{
			Error(at, "技IDが 数字では ありません");
			continue;
		}
		if (Cell(r.cells, 1).empty())
		{
			continue;	// まだ 作っていない行
		}
		if (moves_.count(id) > 0)
		{
			Error(at, "技ID " + std::to_string(id) + " が 2回 出てきます");
		}
		moves_.insert(id);
		const std::string name = Cell(r.cells, 1);
		if (!FileExists("Data/Sound/SE/Move/" + std::to_string(id) + ".ogg"))
		{
			Warn(at, name + "：技の 音 Data/Sound/SE/Move/" + std::to_string(id) + ".ogg が ありません（無音に なります。Tools/make_se.py で 作れます）");
		}
		if (ELEMENTS.count(Cell(r.cells, 2)) == 0)
		{
			Error(at, name + "：タイプ「" + Cell(r.cells, 2) + "」は ありません（" + Join(ELEMENTS) + "）");
		}
		int power = 0;
		int dummy = 0;
		if (!ParseInt(Cell(r.cells, 3), power) || !ParseInt(Cell(r.cells, 4), dummy) || !ParseInt(Cell(r.cells, 5), dummy))
		{
			Error(at, name + "：威力・命中率・PP に 数字では ないものが あります");
		}
		if (MOVE_EFFECTS.count(Cell(r.cells, 7)) == 0)
		{
			Error(at, name + "：追加効果「" + Cell(r.cells, 7) + "」は ありません（" + Join(MOVE_EFFECTS) + "）");
		}
		const std::string category = Cell(r.cells, 13);
		if (MOVE_CATEGORIES.count(category) == 0)
		{
			Error(at, name + "：分類「" + category + "」は ありません（PHYSICAL, SPECIAL, STATUS）");
		}
		else if (power > 0 && category == "STATUS")
		{
			Warn(at, name + "：威力が あるのに 分類が STATUS です");
		}
		else if (power <= 0 && (category == "PHYSICAL" || category == "SPECIAL"))
		{
			Warn(at, name + "：威力 0 なので 分類は STATUS として あつかわれます");
		}
		else if (power > 0 && category.empty())
		{
			Warn(at, name + "：分類が 空なので PHYSICAL として あつかわれます（特殊技なら SPECIAL と 書く）");
		}
		for (int c = 11; c <= 12; c++)
		{
			int anim = 0;
			if (ParseInt(Cell(r.cells, c), anim) && anim > 0 && moveAnims_.count(anim) == 0)
			{
				Error(at, name + "：エフェクトID " + std::to_string(anim) + " は MoveAnim.csv に ありません");
			}
		}
	}
}

void DataChecker::CheckMonsters(void)
{
	const std::string file = CSV_DIR + "MonsterMaster.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, true);
	// 図鑑番号,名前,タイプ1,タイプ2,HP,攻撃,防御,素早さ,成長率,基礎経験値,捕獲率,アイコン,正面,背面,鳴き声,説明,特攻,特防
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int id = 0;
		if (!ParseInt(Cell(r.cells, 0), id))
		{
			Error(at, "図鑑番号が 数字では ありません");
			continue;
		}
		const std::string name = Cell(r.cells, 1);
		if (name.empty())
		{
			continue;	// まだ 作っていない行
		}
		if (Cell(r.cells, 8).empty() || Cell(r.cells, 4).empty())
		{
			Warn(at, name + "：成長率か HP が 空なので、まだ ゲームに 読み込まれません（作りかけ？）");
			continue;
		}
		if (r.cells.size() < 16)
		{
			Error(at, name + "：列が 足りません（16列 以上 必要）");
			continue;
		}
		if (monsters_.count(id) > 0)
		{
			Error(at, "図鑑番号 " + std::to_string(id) + " が 2回 出てきます");
		}
		monsters_.insert(id);
		if (ELEMENTS.count(Cell(r.cells, 2)) == 0)
		{
			Error(at, name + "：タイプ1「" + Cell(r.cells, 2) + "」は ありません（" + Join(ELEMENTS) + "）");
		}
		if (!Cell(r.cells, 3).empty() && ELEMENTS.count(Cell(r.cells, 3)) == 0)
		{
			Error(at, name + "：タイプ2「" + Cell(r.cells, 3) + "」は ありません（なしなら 空に する）");
		}
		if (GROWTHS.count(Cell(r.cells, 8)) == 0)
		{
			Error(at, name + "：成長率「" + Cell(r.cells, 8) + "」は ありません（FAST, MEDIUM, SLOW）");
		}
		const int statCols[] = { 4, 5, 6, 7, 9, 10 };
		for (int c : statCols)
		{
			int v = 0;
			if (!ParseInt(Cell(r.cells, c), v) || v < 0)
			{
				Error(at, name + "：" + std::to_string(c + 1) + "列目が 正しい数字では ありません");
			}
		}
		for (int c = 16; c <= 17; c++)
		{
			int v = 0;
			if (Cell(r.cells, c).empty())
			{
				Warn(at, name + "：" + std::string(c == 16 ? "特攻" : "特防") + "が 空なので "
					+ std::string(c == 16 ? "攻撃" : "防御") + "と 同じ値に なります");
			}
			else if (!ParseInt(Cell(r.cells, c), v))
			{
				Error(at, name + "：" + std::string(c == 16 ? "特攻" : "特防") + "が 数字では ありません");
			}
		}
		// 倒したときに もらえる 努力値（19列目）「ATK:2|SPD:1」の形
		const std::string evText = Cell(r.cells, 18);
		if (!evText.empty())
		{
			static const std::set<std::string> EV_KEYS = { "HP", "ATK", "DEF", "SPATK", "SPDEF", "SPD" };
			int total = 0;
			for (const std::string& entry : SplitSjis(evText, '|'))
			{
				const size_t colon = entry.find(':');
				int v = 0;
				if (colon == std::string::npos || EV_KEYS.count(Trim(entry.substr(0, colon))) == 0
					|| !ParseInt(entry.substr(colon + 1), v) || v < 0)
				{
					Error(at, name + "：努力値「" + entry + "」の 書き方が ちがいます（HP ATK DEF SPATK SPDEF SPD の どれか:数）");
					continue;
				}
				total += v;
			}
			if (total > 3)
			{
				Warn(at, name + "：倒したときの 努力値が 合計 " + std::to_string(total) + " です（ふつうは 1〜3）");
			}
		}
		else
		{
			Warn(at, name + "：倒したときに もらえる 努力値（19列目）が 空です");
		}
		CheckFile(Cell(r.cells, 11), at, name + "の アイコン画像", false);
		CheckFile(Cell(r.cells, 12), at, name + "の 正面画像", true);
		CheckFile(Cell(r.cells, 13), at, name + "の 背面画像", true);
		CheckFile(Cell(r.cells, 14), at, name + "の 鳴き声", false);
	}
}

void DataChecker::CheckLearnsets(void)
{
	const std::string file = CSV_DIR + "MonsterLearnset.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, true);
	std::set<int> hasMoves;
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int mon = 0;
		int level = 0;
		int move = 0;
		if (!ParseInt(Cell(r.cells, 0), mon))
		{
			continue;	// 空行など
		}
		if (!ParseInt(Cell(r.cells, 1), level) || !ParseInt(Cell(r.cells, 2), move))
		{
			Error(at, "習得レベルか 技IDが 数字では ありません");
			continue;
		}
		if (monsters_.count(mon) == 0)
		{
			Error(at, "図鑑番号 " + std::to_string(mon) + " は MonsterMaster.csv に ありません");
		}
		if (moves_.count(move) == 0)
		{
			Error(at, "技ID " + std::to_string(move) + " は Move.csv に ありません");
		}
		if (level < 1 || level > 100)
		{
			Warn(at, "習得レベル " + std::to_string(level) + " は 1〜100 の 外です");
		}
		hasMoves.insert(mon);
	}
	for (int mon : monsters_)
	{
		if (hasMoves.count(mon) == 0)
		{
			Warn(file, "図鑑番号 " + std::to_string(mon) + " は 覚える技が 1つも ありません（わるあがき しか できない）");
		}
	}
}

void DataChecker::CheckItems(void)
{
	const std::string file = CSV_DIR + "Item.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, true);
	// アイテムID,名前,分類,効果,効果値,状態異常,価格,バトル中,フィールド,消費,アイコン,説明
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int id = 0;
		if (!ParseInt(Cell(r.cells, 0), id))
		{
			Error(at, "アイテムIDが 数字では ありません");
			continue;
		}
		const std::string name = Cell(r.cells, 1);
		if (name.empty())
		{
			continue;
		}
		if (items_.count(id) > 0)
		{
			Error(at, "アイテムID " + std::to_string(id) + " が 2回 出てきます");
		}
		items_.insert(id);
		if (ITEM_CATEGORIES.count(Cell(r.cells, 2)) == 0)
		{
			Error(at, name + "：分類「" + Cell(r.cells, 2) + "」は ありません（" + Join(ITEM_CATEGORIES) + "）");
		}
		if (ITEM_EFFECTS.count(Cell(r.cells, 3)) == 0)
		{
			Error(at, name + "：効果「" + Cell(r.cells, 3) + "」は ありません（" + Join(ITEM_EFFECTS) + "）");
		}
		if (AILMENTS.count(Cell(r.cells, 5)) == 0)
		{
			Error(at, name + "：状態異常「" + Cell(r.cells, 5) + "」は ありません（" + Join(AILMENTS) + "）");
		}
		CheckFile(Cell(r.cells, 10), at, name + "の アイコン", false);

		// 13列め：対象（タイプ・能力・宝珠の じょうけん）
		const std::string effect = Cell(r.cells, 3);
		const std::string param = Cell(r.cells, 12);
		if ((effect == "HOLD_TYPE" || effect == "HOLD_BERRY_RESIST") && ELEMENTS.count(param) == 0)
		{
			Error(at, name + "：対象「" + param + "」は タイプでは ありません（" + Join(ELEMENTS) + "）");
		}
		if (effect == "HOLD_BERRY_STAT" && BERRY_STATS.count(param) == 0)
		{
			Error(at, name + "：対象「" + param + "」は 能力では ありません（" + Join(BERRY_STATS) + "）");
		}
		if (effect == "CATCH")
		{
			if (param.compare(0, 5, "TYPE:") == 0)
			{
				for (const std::string& t : SplitSjis(param.substr(5), '|'))
				{
					if (ELEMENTS.count(t) == 0)
					{
						Error(at, name + "：じょうけんの タイプ「" + t + "」は ありません（" + Join(ELEMENTS) + "）");
					}
				}
			}
			else if (BALL_CONDITIONS.count(param) == 0)
			{
				Error(at, name + "：じょうけん「" + param + "」は ありません（TYPE:タイプ または " + Join(BALL_CONDITIONS) + "）");
			}
		}
	}
}

void DataChecker::CheckEvolutions(void)
{
	const std::string file = CSV_DIR + "MonsterEvolution.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, false);
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int from = 0;
		int to = 0;
		int level = 0;
		int item = 0;
		if (!ParseInt(Cell(r.cells, 0), from) || !ParseInt(Cell(r.cells, 1), to))
		{
			Error(at, "図鑑番号が 数字では ありません");
			continue;
		}
		ParseInt(Cell(r.cells, 2), level);
		ParseInt(Cell(r.cells, 3), item);
		if (monsters_.count(from) == 0)
		{
			Error(at, "進化前の 図鑑番号 " + std::to_string(from) + " が ありません");
		}
		if (monsters_.count(to) == 0)
		{
			Error(at, "進化先の 図鑑番号 " + std::to_string(to) + " が ありません");
		}
		if (item > 0 && items_.count(item) == 0)
		{
			Error(at, "必要アイテムID " + std::to_string(item) + " は Item.csv に ありません");
		}
		const std::string cond = Cell(r.cells, 4);		// 条件（省略可）
		if (!cond.empty() && cond != "TRADE" && cond != "FRIEND" && cond.compare(0, 7, "FRIEND:") != 0)
		{
			Error(at, "条件「" + cond + "」は ありません（TRADE / FRIEND:なつき度）");
		}
		if (level <= 0 && item <= 0 && cond.empty())
		{
			Warn(at, "レベルも アイテムも 0 なので 進化しません");
		}
	}

	// 性別・タマゴ（なくても うごく）
	const std::string breed = CSV_DIR + "MonsterBreed.csv";
	std::vector<Row> breedRows;
	ReadRows(breed, breedRows, false);
	for (const Row& r : breedRows)
	{
		const std::string at = At(breed, r.line);
		int id = 0;
		int male = 0;
		int steps = 0;
		if (!ParseInt(Cell(r.cells, 0), id) || !ParseInt(Cell(r.cells, 1), male) || !ParseInt(Cell(r.cells, 3), steps))
		{
			Error(at, "数字では ない 列が あります");
			continue;
		}
		if (monsters_.count(id) == 0)
		{
			Error(at, "図鑑番号 " + std::to_string(id) + " は MonsterMaster.csv に ありません");
		}
		if (male < -1 || male > 100)
		{
			Error(at, "オスの わりあい " + std::to_string(male) + " は -1（性別なし）か 0〜100 に してください");
		}
		if (steps <= 0)
		{
			Error(at, "かえるまでの 歩数は 1 いじょうに してください");
		}
		for (const std::string& mv : SplitSjis(Cell(r.cells, 4), '|'))
		{
			int moveId = 0;
			if (!mv.empty() && (!ParseInt(mv, moveId) || moves_.count(moveId) == 0))
			{
				Error(at, "タマゴわざ「" + mv + "」は Move.csv に ありません");
			}
		}
	}
}

void DataChecker::CheckShops(void)
{
	const std::string file = CSV_DIR + "Shop.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, false);
	for (const Row& r : rows)
	{
		int shop = 0;
		int item = 0;
		if (!ParseInt(Cell(r.cells, 0), shop) || !ParseInt(Cell(r.cells, 1), item))
		{
			Error(At(file, r.line), "数字では ない 列が あります");
			continue;
		}
		shops_.insert(shop);
		if (items_.count(item) == 0)
		{
			Error(At(file, r.line), "アイテムID " + std::to_string(item) + " は Item.csv に ありません");
		}
	}
}

void DataChecker::CheckEncounters(void)
{
	const std::string file = CSV_DIR + "EncounterList.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, false);
	// stageid,chipno,rate%,monsterid,minLv,maxLv,weight
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int v[7] = {};
		bool ok = true;
		for (int i = 0; i < 7; i++)
		{
			ok = ok && ParseInt(Cell(r.cells, i), v[i]);
		}
		if (!ok)
		{
			Error(at, "数字では ない 列が あります");
			continue;
		}
		if (stages_.count(v[0]) == 0)
		{
			Error(at, "ステージID " + std::to_string(v[0]) + " は StageList.csv に ありません");
		}
		if (monsters_.count(v[3]) == 0)
		{
			Error(at, "図鑑番号 " + std::to_string(v[3]) + " は MonsterMaster.csv に ありません");
		}
		if (v[4] > v[5])
		{
			Error(at, "最低レベル（" + std::to_string(v[4]) + "）が 最高レベル（" + std::to_string(v[5]) + "）より 大きいです");
		}
		if (v[2] < 0 || v[2] > 100)
		{
			Warn(at, "出現率 " + std::to_string(v[2]) + "% は 0〜100 の 外です");
		}
		if (v[6] <= 0)
		{
			Warn(at, "重み が 0 以下なので 出てきません");
		}
	}
}

// =============================================================
// トレーナー・宮殿
// =============================================================

void DataChecker::CheckTrainers(void)
{
	const std::string file = CSV_DIR + "Trainer.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, true);
	// id,name,imagePath,prize,introMessage,defeatMessage,party(monsterId:level|...)
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int id = 0;
		if (!ParseInt(Cell(r.cells, 0), id))
		{
			Error(at, "トレーナーIDが 数字では ありません");
			continue;
		}
		if (trainers_.count(id) > 0)
		{
			Error(at, "トレーナーID " + std::to_string(id) + " が 2回 出てきます");
		}
		trainers_.insert(id);
		if (r.cells.size() > 12)	// 8・9列めは 再戦の セリフ、10列めは 道具、11列めは かしこさ、12列めは 戦闘の 曲（なくても よい）
		{
			Error(at, "列が 多すぎます（セリフに 半角の , が 入っていませんか？）");
		}
		for (const std::string& t : SplitSjis(Cell(r.cells, 9), '|'))
		{
			int item = 0;
			if (!t.empty() && (!ParseInt(t, item) || items_.count(item) == 0))
			{
				Error(at, "つかう 道具「" + t + "」は Item.csv の アイテムIDでは ありません");
			}
		}
		{
			int smart = 0;
			const std::string s = Cell(r.cells, 10);
			if (!s.empty() && (!ParseInt(s, smart) || smart < 0 || smart > 2))
			{
				Error(at, "かしこさ「" + s + "」は 0〜2 に してください");
			}
		}
		{
			const std::string bgm = Cell(r.cells, 11);
			if (!bgm.empty() && bgm != "MASTER" && bgm != "CHAMPION")
			{
				Error(at, "戦闘の 曲「" + bgm + "」は ありません（MASTER / CHAMPION）");
			}
		}
		CheckImageSpec(Cell(r.cells, 2), at);
		const std::string party = Cell(r.cells, 6);
		if (party.empty())
		{
			Error(at, "手持ちが 空です");
			continue;
		}
		for (const std::string& entry : SplitSjis(party, '|'))
		{
			const std::vector<std::string> kv = SplitSjis(entry, ':');
			int mon = 0;
			int level = 0;
			if (kv.size() < 2 || !ParseInt(kv[0], mon) || !ParseInt(kv[1], level))
			{
				Error(at, "手持ち「" + entry + "」の 書き方が ちがいます（図鑑番号:レベル[:持ち物ID[:技ID/技ID]]）");
				continue;
			}
			int held = 0;
			if (kv.size() > 2 && !kv[2].empty() && (!ParseInt(kv[2], held) || (held > 0 && items_.count(held) == 0)))
			{
				Error(at, "手持ちの 持ち物「" + kv[2] + "」は Item.csv に ありません");
			}
			if (kv.size() > 3)
			{
				for (const std::string& mv : SplitSjis(kv[3], '/'))
				{
					int moveId = 0;
					if (!mv.empty() && (!ParseInt(mv, moveId) || moves_.count(moveId) == 0))
					{
						Error(at, "手持ちの 技「" + mv + "」は Move.csv に ありません");
					}
				}
			}
			if (monsters_.count(mon) == 0)
			{
				Error(at, "手持ちの 図鑑番号 " + std::to_string(mon) + " は MonsterMaster.csv に ありません");
			}
			if (level < 1 || level > 100)
			{
				Error(at, "手持ちの レベル " + std::to_string(level) + " は 1〜100 の 外です");
			}
		}
	}
}

void DataChecker::CheckTrainerSpawns(void)
{
	const std::string file = CSV_DIR + "TrainerSpawn.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, false);
	// stageId,tileX,tileY,trainerId,dir,sight
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int stage = 0;
		int x = 0;
		int y = 0;
		int trainer = 0;
		if (!ParseInt(Cell(r.cells, 0), stage) || !ParseInt(Cell(r.cells, 1), x)
			|| !ParseInt(Cell(r.cells, 2), y) || !ParseInt(Cell(r.cells, 3), trainer))
		{
			Error(at, "数字では ない 列が あります");
			continue;
		}
		CheckTile(stage, x, y, at, "トレーナー");
		if (trainers_.count(trainer) == 0)
		{
			Error(at, "トレーナーID " + std::to_string(trainer) + " は Trainer.csv に ありません");
		}
		if (DIRECTIONS.count(Cell(r.cells, 4)) == 0)
		{
			Error(at, "向き「" + Cell(r.cells, 4) + "」は ありません（UP, DOWN, LEFT, RIGHT）");
		}
		// 7列め（省略可）：うごきかた LOOK / WALK:マス数 / WANDER:はんい
		const std::string mv = Cell(r.cells, 6);
		if (!mv.empty())
		{
			const size_t colon = mv.find(':');
			const std::string kind = mv.substr(0, colon);
			int range = 0;
			const bool rangeOk = (colon == std::string::npos) || (ParseInt(mv.substr(colon + 1), range) && range > 0);
			if ((kind != "LOOK" && kind != "WALK" && kind != "WANDER") || !rangeOk)
			{
				Error(at, "うごきかた「" + mv + "」は ありません（LOOK / WALK:マス数 / WANDER:はんい）");
			}
		}
	}
}

void DataChecker::CheckBattleBackgrounds(void)
{
	// マップID,背景画像,メモ,演出（4列めは なくてもよい）
	static const std::set<std::string> INTROS = { "GRASS", "FOREST", "DUST", "SNOW", "SAND", "WATER", "GHOST" };
	const std::string file = CSV_DIR + "BattleBackground.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, false);
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int stage = 0;
		if (!ParseInt(Cell(r.cells, 0), stage))
		{
			Error(at, "マップIDが 数字では ありません");
			continue;
		}
		if (stage != -1 && stages_.count(stage) == 0)
		{
			Warn(at, "マップID " + std::to_string(stage) + " は StageList.csv に ありません");
		}
		CheckFile(Cell(r.cells, 1), at, "背景画像", true);
		const std::string intro = Cell(r.cells, 3);
		static const std::set<std::string> PALACES = { "PALACE_GRAND", "PALACE_SOUND", "PALACE_SUNNY", "PALACE_TOMONO",
			"PALACE_IYOKAZE", "PALACE_BLADE", "PALACE_WALTZ", "PALACE_SETOKA" };
		if (!intro.empty() && INTROS.count(intro) == 0 && PALACES.count(intro) == 0)
		{
			Error(at, "演出「" + intro + "」は ありません（GRASS / FOREST / DUST / SNOW / SAND / WATER / GHOST / PALACE_GRAND など）");
		}
	}
}

void DataChecker::CheckPalaceGimmicks(void)
{
	// 床の しかけ：SLIDE,チップ / ARROW,チップ,向き / STOP,チップ（ファイルが なければ なにも しない）
	{
		const std::string file = MAP_DIR + "FloorGimmick.csv";
		std::vector<Row> rows;
		if (FileExists(file))
		{
			ReadRows(file, rows, false);
		}
		for (const Row& r : rows)
		{
			const std::string at = At(file, r.line);
			const std::string kind = Cell(r.cells, 0);
			int chip = 0;
			if (kind != "SLIDE" && kind != "ARROW" && kind != "STOP")
			{
				Error(at, "しかけ「" + kind + "」は ありません（SLIDE / ARROW / STOP）");
				continue;
			}
			if (!ParseInt(Cell(r.cells, 1), chip) || chip < 0)
			{
				Error(at, "チップ番号が 数字では ありません");
			}
			if (kind == "ARROW" && DIRECTIONS.count(Cell(r.cells, 2)) == 0)
			{
				Error(at, "矢印の 向き「" + Cell(r.cells, 2) + "」は ありません（UP, DOWN, LEFT, RIGHT）");
			}
		}
	}
	// フラグで かわる マス：ステージID,X,Y,条件,地面の チップ,オブジェクトの チップ
	{
		const std::string file = MAP_DIR + "FlagTile.csv";
		std::vector<Row> rows;
		if (FileExists(file))
		{
			ReadRows(file, rows, false);
		}
		for (const Row& r : rows)
		{
			const std::string at = At(file, r.line);
			int stage = 0, x = 0, y = 0, g = 0, o = 0;
			if (!ParseInt(Cell(r.cells, 0), stage) || !ParseInt(Cell(r.cells, 1), x) || !ParseInt(Cell(r.cells, 2), y)
				|| !ParseInt(Cell(r.cells, 4), g) || !ParseInt(Cell(r.cells, 5), o))
			{
				Error(at, "数字では ない 列が あります");
				continue;
			}
			CheckTile(stage, x, y, at, "フラグで かわる マス");
			if (Cell(r.cells, 3).empty())
			{
				Error(at, "条件が 空です");
			}
			else
			{
				UseCondition(Cell(r.cells, 3), at);
			}
			if (g < -1 || o < -2)
			{
				Error(at, "チップ番号は -1（そのまま）か 0 いじょう（オブジェクトは -2 で なにも おかない）です");
			}
		}
	}
}

void DataChecker::CheckPalaces(void)
{
	const std::string file = CSV_DIR + "Palace.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, false);
	// パレスID,名前,町,主のトレーナーID,ロザリオの名前,勝ったあとの台本
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int id = 0;
		int master = 0;
		if (!ParseInt(Cell(r.cells, 0), id))
		{
			Error(at, "パレスIDが 数字では ありません");
			continue;
		}
		palaces_.insert(id);
		ParseInt(Cell(r.cells, 3), master);
		if (master <= 0)
		{
			Warn(at, Cell(r.cells, 1) + "：主の トレーナーが まだ 決まっていません");
		}
		else if (trainers_.count(master) == 0)
		{
			Error(at, Cell(r.cells, 1) + "：主の トレーナーID " + std::to_string(master) + " は Trainer.csv に ありません");
		}
		const std::string script = Cell(r.cells, 5);
		if (!script.empty())
		{
			CheckFile(script, at, "勝ったあとの 台本", true);
			UseScript(script, at);
		}
	}
	if (palaces_.size() != 8)
	{
		Warn(file, "宮殿が " + std::to_string(palaces_.size()) + "つ です（企画では 8つ。ロザリオを この数だけ 集めると 大宮殿が ひらく）");
	}
}

void DataChecker::CheckGrandPalace(void)
{
	const std::string file = CSV_DIR + "GrandPalace.csv";
	std::vector<Row> rows;
	if (!ReadRows(file, rows, false))
	{
		return;
	}
	int masters = 0;
	for (const Row& r : rows)
	{
		int trainer = 0;
		int isMaster = 0;
		ParseInt(Cell(r.cells, 1), trainer);
		ParseInt(Cell(r.cells, 3), isMaster);
		if (trainers_.count(trainer) == 0)
		{
			Error(At(file, r.line), "トレーナーID " + std::to_string(trainer) + " は Trainer.csv に ありません");
		}
		int strong = 0;
		if (!Cell(r.cells, 4).empty() && (!ParseInt(Cell(r.cells, 4), strong) || trainers_.count(strong) == 0))
		{
			Error(At(file, r.line), "ほんきの しょうぶの トレーナーID「" + Cell(r.cells, 4) + "」は Trainer.csv に ありません");
		}
		masters += (isMaster != 0) ? 1 : 0;
	}
	if (masters != 1)
	{
		Error(file, "統率者（4列目が 1）が " + std::to_string(masters) + "人 います（1人に してください）");
	}
}

// つけられない 名前の 一覧（なければ 何も 止めないだけ なので、ファイルは なくても よい）
void DataChecker::CheckNgNames(void)
{
	const std::string file = CSV_DIR + "NgName.csv";
	std::vector<Row> rows;
	if (!ReadRows(file, rows, false))
	{
		return;
	}
	for (const Row& r : rows)
	{
		const std::string kind = Cell(r.cells, 1);
		if (kind != "ふくむ" && kind != "おなじ" && kind != "ゆるす")
		{
			Error(At(file, r.line), "しらべかた「" + kind + "」は ありません（ふくむ, おなじ, ゆるす）");
		}
	}

	// もとの モンスターの 名前まで つけられなく なっていないか
	NameFilter filter;
	filter.Load();
	std::vector<Row> monsters;
	if (ReadRows(CSV_DIR + "MonsterMaster.csv", monsters, false))
	{
		for (const Row& r : monsters)
		{
			const std::string ng = filter.FindNgWord(Cell(r.cells, 1));
			if (!ng.empty())
			{
				Error(file, "「" + ng + "」の せいで モンスター「" + Cell(r.cells, 1) + "」の 名前が つけられません（「ゆるす」に 足してください）");
			}
		}
	}
}

// デバッグの「ものがたり」の 表（なくても ゲームは うごく）
void DataChecker::CheckDebugStory(void)
{
	const std::string file = CSV_DIR + "DebugStory.csv";
	std::vector<Row> rows;
	if (!ReadRows(file, rows, false))
	{
		return;
	}
	for (const Row& r : rows)
	{
		const std::string kind = Cell(r.cells, 0);
		if (kind != "場面" && kind != "こべつ")
		{
			Error(At(file, r.line), "しゅるい「" + kind + "」は ありません（場面, こべつ）");
		}
		int stage = 0;
		if (kind == "場面" && (!ParseInt(Cell(r.cells, 2), stage) || stages_.count(stage) == 0))
		{
			Error(At(file, r.line), "ステージID「" + Cell(r.cells, 2) + "」は StageList.csv に ありません");
		}
		std::stringstream trainers(Cell(r.cells, 7));
		std::string token;
		while (std::getline(trainers, token, '&'))
		{
			int id = 0;
			if (!ParseInt(token, id) || trainers_.count(id) == 0)
			{
				Error(At(file, r.line), "トレーナーID「" + token + "」は Trainer.csv に ありません");
			}
		}
	}
}

void DataChecker::CheckQuizzes(void)
{
	const std::string file = CSV_DIR + "PalaceQuiz.csv";
	std::vector<Row> rows;
	if (!ReadRows(file, rows, false))
	{
		return;
	}
	// 問題ID,パレスID,フラグ,話す人,前置き,問題,選択肢,正解,正解のセリフ,まちがいのセリフ,おしおき,まちがい後のセリフ,ヒント
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int id = 0;
		int palace = 0;
		if (!ParseInt(Cell(r.cells, 0), id))
		{
			Error(at, "問題IDが 数字では ありません");
			continue;
		}
		if (quizFlags_.count(id) > 0)
		{
			Error(at, "問題ID " + std::to_string(id) + " が 2回 出てきます");
		}
		if (r.cells.size() != 13)
		{
			Error(at, "列の数が " + std::to_string(r.cells.size()) + " です（13列。セリフに 半角の , が 入っていませんか？）");
		}
		if (!ParseInt(Cell(r.cells, 1), palace) || palaces_.count(palace) == 0)
		{
			Error(at, "パレスID「" + Cell(r.cells, 1) + "」は Palace.csv に ありません");
		}
		const std::string flag = Cell(r.cells, 2);
		if (flag.empty())
		{
			Error(at, "フラグが 空です（正解しても 何も 起きません）");
		}
		else
		{
			setFlags_.insert(flag);
		}
		quizFlags_[id] = flag;

		if (Cell(r.cells, 3).empty())
		{
			Warn(at, "話す人の 名前が 空です");
		}
		if (Cell(r.cells, 5).empty())
		{
			Error(at, "問題文が 空です");
		}
		const std::vector<std::string> choices = SplitSjis(Cell(r.cells, 6), '|');
		if (choices.size() < 2 || choices.size() > 4)
		{
			Error(at, "選択肢は 2〜4こ に してください（いま " + std::to_string(choices.size()) + "こ）");
		}
		for (const std::string& c : choices)
		{
			if (Trim(c).empty())
			{
				Error(at, "空の 選択肢が あります（| が 2つ 続いていませんか？）");
			}
			if (c.find('"') != std::string::npos)
			{
				Error(at, "選択肢に \" は 使えません");
			}
		}
		int answer = 0;
		if (!ParseInt(Cell(r.cells, 7), answer) || answer < 1 || answer > static_cast<int>(choices.size()))
		{
			Error(at, "正解の 番号「" + Cell(r.cells, 7) + "」が 選択肢の 数（" + std::to_string(choices.size()) + "）の 範囲に ありません");
		}
		// セリフが @ * # // で はじまると、台本の コマンドとして 読まれてしまう
		const int textCols[] = { 4, 5, 8, 9, 11 };
		for (int c : textCols)
		{
			const std::string t = Cell(r.cells, c);
			if (!t.empty() && (t[0] == '@' || t[0] == '*' || t[0] == '#' || t.compare(0, 2, "//") == 0))
			{
				Error(at, std::to_string(c + 1) + "列目の セリフが @ * # // の どれかで はじまっています（台本の 命令と まちがえられます）");
			}
		}
		const std::string penalty = Cell(r.cells, 10);
		if (!penalty.empty())
		{
			const size_t colon = penalty.find(':');
			int mon = 0;
			int level = 0;
			if (colon == std::string::npos || !ParseInt(penalty.substr(0, colon), mon) || !ParseInt(penalty.substr(colon + 1), level))
			{
				Error(at, "おしおき「" + penalty + "」の 書き方が ちがいます（図鑑番号:レベル）");
			}
			else if (monsters_.count(mon) == 0)
			{
				Error(at, "おしおきの 図鑑番号 " + std::to_string(mon) + " は MonsterMaster.csv に ありません");
			}
		}
	}
}

// =============================================================
// イベント
// =============================================================

void DataChecker::CheckEvents(void)
{
	const std::string file = CSV_DIR + "Event.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, true);
	std::set<int> ids;
	std::set<int> usedQuizzes;
	// ID,StageID,TileX,TileY,Trigger,Condition,Script,Once,Image
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int id = 0;
		int stage = 0;
		int x = 0;
		int y = 0;
		if (!ParseInt(Cell(r.cells, 0), id) || !ParseInt(Cell(r.cells, 1), stage)
			|| !ParseInt(Cell(r.cells, 2), x) || !ParseInt(Cell(r.cells, 3), y))
		{
			Error(at, "ID・ステージ・マスに 数字では ないものが あります");
			continue;
		}
		if (!ids.insert(id).second)
		{
			Error(at, "イベントID " + std::to_string(id) + " が 2回 出てきます（Once の フラグが まざります）");
		}
		const std::string trigger = Cell(r.cells, 4);
		if (TRIGGERS.count(trigger) == 0)
		{
			Error(at, "トリガー「" + trigger + "」は ありません（ACTION, TOUCH, AUTO）");
		}
		if (trigger == "AUTO")
		{
			if (stages_.count(stage) == 0)
			{
				Error(at, "ステージID " + std::to_string(stage) + " は StageList.csv に ありません");
			}
		}
		else
		{
			CheckTile(stage, x, y, at, "イベント");
		}

		const std::string condition = Cell(r.cells, 5);
		UseCondition(condition, at);

		const std::string script = Cell(r.cells, 6);
		if (script.compare(0, 6, "@shop:") == 0)
		{
			int shop = 0;
			if (!ParseInt(script.substr(6), shop) || shops_.count(shop) == 0)
			{
				Error(at, "ショップ「" + script + "」は Shop.csv に ありません");
			}
		}
		else if (script.compare(0, 6, "@quiz:") == 0)
		{
			int quiz = 0;
			if (!ParseInt(script.substr(6), quiz) || quizFlags_.count(quiz) == 0)
			{
				Error(at, "マナー問題「" + script + "」は PalaceQuiz.csv に ありません");
			}
			else
			{
				usedQuizzes.insert(quiz);
				const std::string& flag = quizFlags_[quiz];
				const std::vector<std::string> conds = SplitSjis(condition, '&');
				bool found = false;
				for (const std::string& c : conds)
				{
					found = found || (Trim(c) == "!" + flag);
				}
				if (!flag.empty() && !found)
				{
					Warn(at, "条件に「!" + flag + "」が ありません（正解しても この人が いなくならず、何度でも 出題されます）");
				}
			}
		}
		else if (script == "@box" || script == "@daycare" || script == "@tradeevo" || script == "@friendship")
		{
			// ボックス
		}
		else if (!script.empty() && script[0] == '@')
		{
			Error(at, "台本欄の「" + script + "」は わかりません（@shop:ID / @quiz:ID / @box / @daycare / @tradeevo / @friendship / 台本ファイル）");
		}
		else
		{
			CheckFile(script, at, "台本", true);
			UseScript(script, at);
		}

		int once = 0;
		const std::string onceText = Cell(r.cells, 7);
		if (!onceText.empty() && (!ParseInt(onceText, once) || (once != 0 && once != 1)))
		{
			Error(at, "Once は 0 か 1 です");
		}
		CheckImageSpec(Cell(r.cells, 8), at);
		int offsetY = 0;
		if (!Cell(r.cells, 9).empty() && !ParseInt(Cell(r.cells, 9), offsetY))
		{
			Error(at, "10列目（画像の 上下ずらし）が 数字では ありません");
		}
	}
	for (const auto& q : quizFlags_)
	{
		if (usedQuizzes.count(q.first) == 0)
		{
			Warn(CSV_DIR + "PalaceQuiz.csv", "問題ID " + std::to_string(q.first) + " は Event.csv の どこからも 出題されていません");
		}
	}
}

void DataChecker::CheckBallEffects(void)
{
	const std::string file = CSV_DIR + "BallEffect.csv";
	std::vector<Row> rows;
	ReadRows(file, rows, false);
	for (const Row& r : rows)
	{
		const std::string at = At(file, r.line);
		int id = 0;
		if (!ParseInt(Cell(r.cells, 0), id))
		{
			continue;
		}
		if (items_.count(id) == 0)
		{
			Error(at, "ID " + std::to_string(id) + " は Item.csv の ボールに ありません（ID は ボールの アイテムID）");
		}
		const int imageCols[] = { 2, 3, 6, 17 };
		for (int c : imageCols)
		{
			CheckFile(Cell(r.cells, c), at, "画像", false);
		}
	}
}

void DataChecker::CheckSounds(void)
{
	// あるく 音（FootStep.csv に 書いた 地面の 音が あるか）
	{
		const std::string file = "Data/Map/Mapcsv/FootStep.csv";
		std::vector<Row> rows;
		ReadRows(file, rows, true);
		for (const Row& r : rows)
		{
			const std::string kind = Cell(r.cells, 0);
			if (kind != "GROUND" && kind != "OBJECT")
			{
				continue;
			}
			for (int i = 1; i <= 6; i++)
			{
				const std::string path = "Data/Sound/SE/Step/" + Cell(r.cells, 1) + "_" + std::to_string(i) + ".wav";
				if (!FileExists(path))
				{
					Warn(At(file, r.line), "あるく 音「" + path + "」が ありません（無音に なります）");
				}
			}
		}
	}
	// 音は SoundTable.cpp に書いてある
	for (LoadScene scene : ALL_LOAD_SCENES)
	{
		const SoundTableMap* table = SoundTable::GetTable(scene);
		if (table == nullptr)
		{
			continue;
		}
		for (const auto& pair : *table)
		{
			const SoundData& data = pair.second;
			if (!data.path.empty() && !FileExists(data.path))
			{
				// 音は 無くても 無音で 進むので 注意 だけ
				Warn("SoundTable.cpp", "音「" + data.path + "」が 見つかりません（無音に なります）");
			}
		}
	}
}

// =============================================================
// 台本
// =============================================================

void DataChecker::CheckScripts(void)
{
	for (const auto& s : scripts_)
	{
		if (FileExists(s.first))
		{
			CheckScript(s.first, s.second);
		}
	}
}

void DataChecker::CheckScript(const std::string& path, const std::string& usedBy)
{
	(void)usedBy;
	CheckEncoding(path);

	std::ifstream ifs(path.c_str(), std::ios::binary);
	std::string line;
	int lineNo = 0;
	std::set<std::string> labels;
	std::vector<std::pair<std::string, int>> refs;	// ジャンプ先 と 行
	int depth = 0;

	while (std::getline(ifs, line))
	{
		lineNo++;
		if (lineNo == 1 && line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF)
		{
			line.erase(0, 3);	// BOM
		}
		while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
		{
			line.pop_back();
		}
		if (line.empty() || line.compare(0, 2, "//") == 0)
		{
			continue;
		}
		const std::string at = At(path, lineNo);
		if (line[0] == '*')
		{
			labels.insert(Trim(line.substr(1)));
			continue;
		}
		if (line[0] != '@')
		{
			continue;	// 名前 や 文章
		}

		std::vector<std::string> t = Tokenize(line.substr(1));
		if (t.empty())
		{
			continue;
		}
		std::string cmd = t[0];
		std::transform(cmd.begin(), cmd.end(), cmd.begin(), [](char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; });
		t.erase(t.begin());
		auto arg = [&t](size_t i) { return (i < t.size()) ? t[i] : std::string(); };
		auto argInt = [&](size_t i, int& v) { return ParseInt(arg(i), v); };

		if (SCRIPT_COMMANDS.count(cmd) == 0)
		{
			Error(at, "「@" + cmd + "」という 命令は ありません");
			continue;
		}

		int v = 0;
		if (cmd == "jump")
		{
			refs.push_back(std::make_pair(arg(0), lineNo));
		}
		else if (cmd == "if")
		{
			// @if a / @if a op b … ブロック。 @if a ラベル / @if a op b ラベル … ジャンプ
			if (t.size() == 1 || t.size() == 3)
			{
				depth++;
			}
			else if (t.size() == 2)
			{
				refs.push_back(std::make_pair(t[1], lineNo));
			}
			else if (t.size() == 4)
			{
				refs.push_back(std::make_pair(t[3], lineNo));
			}
			else
			{
				Error(at, "@if の 書き方が ちがいます");
			}
			// $ の ついた 名前は ゲーム全体の フラグ
			const size_t condCount = (t.size() == 2) ? 1 : std::min<size_t>(t.size(), 3);
			for (size_t i = 0; i < condCount; i += 2)
			{
				std::string name = t[i];
				if (!name.empty() && name[0] == '!')
				{
					name = name.substr(1);
				}
				if (!name.empty() && name[0] == '$')
				{
					UseCondition(name.substr(1), at);
				}
			}
		}
		else if (cmd == "endif")
		{
			depth--;
			if (depth < 0)
			{
				Error(at, "@endif に 対応する @if が ありません");
				depth = 0;
			}
		}
		else if (cmd == "choice")
		{
			if (t.size() < 2 || t.size() % 2 != 0)
			{
				Error(at, "@choice は 「\"文字\" ラベル」の くりかえしです");
			}
			for (size_t i = 1; i < t.size(); i += 2)
			{
				refs.push_back(std::make_pair(t[i], lineNo));
			}
		}
		else if (cmd == "choicecard")
		{
			if (t.size() < 3 || t.size() % 3 != 0)
			{
				Error(at, "@choicecard は 「\"文字\" ラベル 画像」の くりかえしです");
			}
			for (size_t i = 1; i + 1 < t.size(); i += 3)
			{
				refs.push_back(std::make_pair(t[i], lineNo));
				if (!ImageExists(CHOICE_DIR, t[i + 1]))
				{
					Error(at, "カードの 画像「" + t[i + 1] + "」が " + CHOICE_DIR + " に ありません");
				}
			}
		}
		else if (cmd == "on" || cmd == "off")
		{
			std::string name = arg(0);
			if (!name.empty() && name[0] == '$')
			{
				name = name.substr(1);
			}
			if (name.empty())
			{
				Error(at, "@" + cmd + " に フラグの 名前が ありません");
			}
			else if (cmd == "on")
			{
				setFlags_.insert(name);
			}
		}
		else if (cmd == "set")
		{
			const std::string name = arg(0);
			if (!name.empty() && name[0] == '$')
			{
				setFlags_.insert(name.substr(1));
			}
		}
		else if (cmd == "give" || cmd == "battle")
		{
			int level = 0;
			if (!argInt(0, v) || !argInt(1, level))
			{
				Error(at, "@" + cmd + " は「図鑑番号 レベル」です");
			}
			else if (monsters_.count(v) == 0)
			{
				Error(at, "図鑑番号 " + std::to_string(v) + " は MonsterMaster.csv に ありません");
			}
		}
		else if (cmd == "trainer")
		{
			if (!argInt(0, v) || trainers_.count(v) == 0)
			{
				Error(at, "トレーナー「" + arg(0) + "」は Trainer.csv に ありません");
			}
		}
		else if (cmd == "item")
		{
			if (!argInt(0, v) || items_.count(v) == 0)
			{
				Error(at, "アイテム「" + arg(0) + "」は Item.csv に ありません");
			}
		}
		else if (cmd == "se")
		{
			if (!FileExists("Data/Sound/SE/Event/" + arg(0) + ".wav"))
			{
				Error(at, "効果音「Data/Sound/SE/Event/" + arg(0) + ".wav」が ありません");
			}
		}
		else if (cmd == "bgm")
		{
			if (arg(0) != "back" && (SoundTable::FindBgm(arg(0)) == SoundID::NONE || !FileExists("Data/Sound/BGM/" + arg(0) + ".ogg")))
			{
				Error(at, "曲「" + arg(0) + "」が ありません（Data/Sound/BGM と SoundTable.cpp）");
			}
		}
		else if (cmd == "chara")
		{
			if (arg(1).empty())
			{
				Error(at, "@chara は「名前 画像 位置」です");
			}
			else if (!ImageExists(CHARA_DIR, arg(1)))
			{
				Error(at, "立ち絵「" + arg(1) + "」が " + CHARA_DIR + " に ありません");
			}
		}
	}

	if (depth != 0)
	{
		Error(path, "@if と @endif の 数が あっていません");
	}
	for (const auto& ref : refs)
	{
		if (labels.count(ref.first) == 0)
		{
			Error(At(path, ref.second), "ジャンプ先の ラベル「*" + ref.first + "」が ありません");
		}
	}
}

// =============================================================
// フラグ
// =============================================================

void DataChecker::CheckFlags(void)
{
	for (const auto& f : usedFlags_)
	{
		const std::string& name = f.first;
		if (setFlags_.count(name) == 0 && !IsSystemFlag(name))
		{
			Warn(f.second, "フラグ「" + name + "」は どこでも 立てていません（つづりまちがい？）");
		}
	}
}

void DataChecker::ListUnusedScripts(void)
{
	for (const std::string& name : ListTxt(STORY_DIR))
	{
		const std::string path = STORY_DIR + name;
		if (scripts_.find(path) == scripts_.end())
		{
			notes_.push_back(path + " は どこからも 使われていません");
		}
	}
}
