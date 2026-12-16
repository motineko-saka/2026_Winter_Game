#include "NameFilter.h"
#include <fstream>
#include <map>
#include <set>

namespace
{
	const char* const NG_CSV = "Data/CSVData/NgName.csv";

	// おなじ 文字として あつかう 表（カタカナ → ひらがな、ちいさい字 → おおきい字、全角 → 半角）
	const char* const FOLD[][2] =
	{
		{ "ぁ", "あ" }, { "ァ", "あ" }, { "ア", "あ" }, { "ぃ", "い" }, { "ィ", "い" }, { "イ", "い" }, { "ぅ", "う" }, { "ゥ", "う" },
		{ "ウ", "う" }, { "ぇ", "え" }, { "ェ", "え" }, { "エ", "え" }, { "ぉ", "お" }, { "ォ", "お" }, { "オ", "お" }, { "カ", "か" },
		{ "ガ", "が" }, { "キ", "き" }, { "ギ", "ぎ" }, { "ク", "く" }, { "グ", "ぐ" }, { "ケ", "け" }, { "ゲ", "げ" }, { "コ", "こ" },
		{ "ゴ", "ご" }, { "サ", "さ" }, { "ザ", "ざ" }, { "シ", "し" }, { "ジ", "じ" }, { "ス", "す" }, { "ズ", "ず" }, { "セ", "せ" },
		{ "ゼ", "ぜ" }, { "ソ", "そ" }, { "ゾ", "ぞ" }, { "タ", "た" }, { "ダ", "だ" }, { "チ", "ち" }, { "ぢ", "じ" }, { "ヂ", "じ" },
		{ "ッ", "っ" }, { "ツ", "つ" }, { "づ", "ず" }, { "ヅ", "ず" }, { "テ", "て" }, { "デ", "で" }, { "ト", "と" }, { "ド", "ど" },
		{ "ナ", "な" }, { "ニ", "に" }, { "ヌ", "ぬ" }, { "ネ", "ね" }, { "ノ", "の" }, { "ハ", "は" }, { "バ", "ば" }, { "パ", "ぱ" },
		{ "ヒ", "ひ" }, { "ビ", "び" }, { "ピ", "ぴ" }, { "フ", "ふ" }, { "ブ", "ぶ" }, { "プ", "ぷ" }, { "ヘ", "へ" }, { "ベ", "べ" },
		{ "ペ", "ぺ" }, { "ホ", "ほ" }, { "ボ", "ぼ" }, { "ポ", "ぽ" }, { "マ", "ま" }, { "ミ", "み" }, { "ム", "む" }, { "メ", "め" },
		{ "モ", "も" }, { "ゃ", "や" }, { "ャ", "や" }, { "ヤ", "や" }, { "ゅ", "ゆ" }, { "ュ", "ゆ" }, { "ユ", "ゆ" }, { "ょ", "よ" },
		{ "ョ", "よ" }, { "ヨ", "よ" }, { "ラ", "ら" }, { "リ", "り" }, { "ル", "る" }, { "レ", "れ" }, { "ロ", "ろ" }, { "ゎ", "わ" },
		{ "ヮ", "わ" }, { "ワ", "わ" }, { "ゐ", "い" }, { "ヰ", "い" }, { "ゑ", "え" }, { "ヱ", "え" }, { "を", "お" }, { "ヲ", "お" },
		{ "ン", "ん" }, { "ヴ", "ぶ" }, { "ヵ", "か" }, { "ヶ", "け" }, { "Ａ", "a" }, { "ａ", "a" }, { "Ｂ", "b" }, { "ｂ", "b" },
		{ "Ｃ", "c" }, { "ｃ", "c" }, { "Ｄ", "d" }, { "ｄ", "d" }, { "Ｅ", "e" }, { "ｅ", "e" }, { "Ｆ", "f" }, { "ｆ", "f" },
		{ "Ｇ", "g" }, { "ｇ", "g" }, { "Ｈ", "h" }, { "ｈ", "h" }, { "Ｉ", "i" }, { "ｉ", "i" }, { "Ｊ", "j" }, { "ｊ", "j" },
		{ "Ｋ", "k" }, { "ｋ", "k" }, { "Ｌ", "l" }, { "ｌ", "l" }, { "Ｍ", "m" }, { "ｍ", "m" }, { "Ｎ", "n" }, { "ｎ", "n" },
		{ "Ｏ", "o" }, { "ｏ", "o" }, { "Ｐ", "p" }, { "ｐ", "p" }, { "Ｑ", "q" }, { "ｑ", "q" }, { "Ｒ", "r" }, { "ｒ", "r" },
		{ "Ｓ", "s" }, { "ｓ", "s" }, { "Ｔ", "t" }, { "ｔ", "t" }, { "Ｕ", "u" }, { "ｕ", "u" }, { "Ｖ", "v" }, { "ｖ", "v" },
		{ "Ｗ", "w" }, { "ｗ", "w" }, { "Ｘ", "x" }, { "ｘ", "x" }, { "Ｙ", "y" }, { "ｙ", "y" }, { "Ｚ", "z" }, { "ｚ", "z" },
		{ "０", "0" }, { "１", "1" }, { "２", "2" }, { "３", "3" }, { "４", "4" }, { "５", "5" }, { "６", "6" }, { "７", "7" },
		{ "８", "8" }, { "９", "9" },
	};

	// くらべる ときに とりのぞく 全角の 記号
	const char* const SYMBOLS[] =
	{
		"゛", "゜", "！", "？", "、", "。", "・", "「", "」", "♪", "☆", "★", "○", "～", "　", "＿", "－", "．", "，"
	};

	// この 文字から はじまる 1文字の バイト数
	//   Windows の ビルドでは 文字列は Shift-JIS（全角は 2バイト）
	//   ソースを UTF-8 の まま うごかす 環境では 1〜4バイト
	size_t CharBytes(const std::string& s, size_t i)
	{
		const unsigned char c = static_cast<unsigned char>(s[i]);
		size_t n = 1;
		if (sizeof("あ") == 4)
		{
			n = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : (c >= 0xC0) ? 2 : 1;
		}
		else if ((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC))
		{
			n = 2;
		}
		return (i + n <= s.size()) ? n : 1;
	}

	bool IsDigit(const std::string& ch)
	{
		return ch.size() == 1 && ch[0] >= '0' && ch[0] <= '9';
	}

	std::string Trim(const std::string& s)
	{
		const size_t a = s.find_first_not_of(" \t\r");
		const size_t b = s.find_last_not_of(" \t\r");
		return (a == std::string::npos) ? std::string() : s.substr(a, b - a + 1);
	}
}

NameFilter& NameFilter::GetInstance(void)
{
	static NameFilter instance;
	return instance;
}

void NameFilter::Load(void)
{
	loaded_ = true;
	contains_.clear();
	equals_.clear();
	allows_.clear();

	std::ifstream ifs(NG_CSV);
	std::string line;
	while (ifs.is_open() && std::getline(ifs, line))
	{
		if (line.empty() || line[0] == '#')
		{
			continue;
		}
		const size_t comma = line.find(',');
		Word w;
		w.source = Trim(line.substr(0, comma));
		w.text = Fold(w.source);
		if (w.text.empty())
		{
			continue;	// 空や 記号だけの 行（ぜんぶの 名前が だめに ならないように）
		}
		std::string kind = (comma == std::string::npos) ? std::string() : line.substr(comma + 1);
		kind = Trim(kind.substr(0, kind.find(',')));
		if (kind == "ゆるす")
		{
			allows_.push_back(w);
		}
		else if (kind == "ふくむ")
		{
			contains_.push_back(w);
		}
		else
		{
			equals_.push_back(w);
		}
	}
}

NameFilter::Text NameFilter::Split(const std::string& s)
{
	Text out;
	for (size_t i = 0; i < s.size();)
	{
		const size_t n = CharBytes(s, i);
		out.push_back(s.substr(i, n));
		i += n;
	}
	return out;
}

NameFilter::Text NameFilter::Fold(const std::string& s)
{
	static std::map<std::string, std::string> table;
	static std::set<std::string> symbols;
	if (table.empty())
	{
		for (const auto& f : FOLD)
		{
			table[f[0]] = f[1];
		}
		for (const char* sym : SYMBOLS)
		{
			symbols.insert(sym);
		}
	}

	Text out;
	for (const std::string& ch : Split(s))
	{
		if (ch.size() == 1)
		{
			const char c = ch[0];
			if (c >= 'A' && c <= 'Z')
			{
				out.push_back(std::string(1, static_cast<char>(c - 'A' + 'a')));
			}
			else if ((c >= 'a' && c <= 'z') || IsDigit(ch))
			{
				out.push_back(ch);
			}
			continue;	// 半角の 記号は とる
		}
		if (symbols.count(ch) != 0)
		{
			continue;
		}
		const auto it = table.find(ch);
		out.push_back(it != table.end() ? it->second : ch);
	}
	return out;
}

std::vector<NameFilter::Text> NameFilter::MakeForms(const Text& base)
{
	std::vector<Text> forms;
	forms.push_back(base);

	// いまある ぜんぶの 形に、もう ひとつの 直しかたを した 形を くわえる
	auto addAll = [&forms](Text(*change)(const Text&))
		{
			const size_t count = forms.size();
			for (size_t i = 0; i < count; i++)
			{
				const Text t = change(forms[i]);
				if (!t.empty() && t != forms[i])
				{
					forms.push_back(t);
				}
			}
		};

	// 数字で ごまかす（s3x など）
	addAll([](const Text& t)
		{
			Text o;
			for (const std::string& c : t)
			{
				o.push_back(c == "0" ? "o" : c == "1" ? "i" : c == "3" ? "e" : c == "4" ? "a" : c == "5" ? "s" : c);
			}
			return o;
		});
	// 数字を はさむ
	addAll([](const Text& t)
		{
			Text o;
			for (const std::string& c : t)
			{
				if (!IsDigit(c))
				{
					o.push_back(c);
				}
			}
			return o;
		});
	// 「ー」を はさむ
	addAll([](const Text& t)
		{
			Text o;
			for (const std::string& c : t)
			{
				if (c != "ー")
				{
					o.push_back(c);
				}
			}
			return o;
		});
	// 「っ」を はさむ
	addAll([](const Text& t)
		{
			Text o;
			for (const std::string& c : t)
			{
				if (c != "っ")
				{
					o.push_back(c);
				}
			}
			return o;
		});
	// おなじ 文字を かさねる
	addAll([](const Text& t)
		{
			Text o;
			for (const std::string& c : t)
			{
				if (o.empty() || o.back() != c)
				{
					o.push_back(c);
				}
			}
			return o;
		});
	return forms;
}

size_t NameFilter::Find(const Text& text, const Text& word, size_t from)
{
	for (size_t i = from; i + word.size() <= text.size(); i++)
	{
		size_t k = 0;
		while (k < word.size() && text[i + k] == word[k])
		{
			k++;
		}
		if (k == word.size())
		{
			return i;
		}
	}
	return std::string::npos;
}

std::string NameFilter::FindNgWord(const std::string& name)
{
	if (!loaded_)
	{
		Load();
	}

	// 「ゆるす」ことばの ところは 先に ぬいておく（かわりに 区切りを 入れて、前後が つながらないように する）
	Text base = Fold(name);
	for (const Word& w : allows_)
	{
		for (size_t at = Find(base, w.text, 0); at != std::string::npos; at = Find(base, w.text, at + 1))
		{
			base.erase(base.begin() + at, base.begin() + at + w.text.size());
			base.insert(base.begin() + at, "|");
		}
	}

	for (const Text& form : MakeForms(base))
	{
		for (const Word& w : contains_)
		{
			if (Find(form, w.text, 0) != std::string::npos)
			{
				return w.source;
			}
		}
		for (const Word& w : equals_)
		{
			if (form == w.text)
			{
				return w.source;
			}
		}
	}
	return std::string();
}

bool NameFilter::IsAllowed(const std::string& name)
{
	return FindNgWord(name).empty();
}
