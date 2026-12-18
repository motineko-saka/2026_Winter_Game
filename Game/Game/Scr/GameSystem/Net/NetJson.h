#pragma once
#include <string>
#include <vector>
#include <utility>

// =============================================================
// サーバーとの やりとりに つかう、かんたんな JSON
//   ・おくる：{"key":"value","n":1} の ような 1だんの オブジェクトだけ
//   ・うけとる：1だんの オブジェクトから 文字・数・真偽を とりだす
//   ・文字は ASCII だけ（日本語は 16進に してから のせる）
// =============================================================
namespace NetJson
{
	class Writer
	{
	public:
		Writer& Str(const std::string& key, const std::string& value)
		{
			Key(key);
			text_ += '"';
			for (char c : value)
			{
				if (c == '"' || c == '\\')
				{
					text_ += '\\';
				}
				text_ += c;
			}
			text_ += '"';
			return *this;
		}
		Writer& Int(const std::string& key, long long value)
		{
			Key(key);
			text_ += std::to_string(value);
			return *this;
		}
		std::string Build(void) const { return "{" + text_ + "}"; }

	private:
		void Key(const std::string& key)
		{
			if (!text_.empty())
			{
				text_ += ',';
			}
			text_ += '"' + key + "\":";
		}
		std::string text_;
	};

	// key の 値を 文字列の まま とりだす（"..." なら 中身、数や true/false は そのまま）
	inline bool GetRaw(const std::string& json, const std::string& key, std::string& out)
	{
		const std::string pat = "\"" + key + "\"";
		size_t pos = 0;
		while ((pos = json.find(pat, pos)) != std::string::npos)
		{
			size_t p = pos + pat.size();
			while (p < json.size() && (json[p] == ' ' || json[p] == '\t'))
			{
				p++;
			}
			if (p >= json.size() || json[p] != ':')
			{
				pos = p;		// 値の 中に 同じ 文字が あった
				continue;
			}
			p++;
			while (p < json.size() && (json[p] == ' ' || json[p] == '\t'))
			{
				p++;
			}
			if (p >= json.size())
			{
				return false;
			}
			out.clear();
			if (json[p] == '"')
			{
				for (p++; p < json.size() && json[p] != '"'; p++)
				{
					if (json[p] == '\\' && p + 1 < json.size())
					{
						p++;
					}
					out += json[p];
				}
				return p < json.size();
			}
			while (p < json.size() && json[p] != ',' && json[p] != '}')
			{
				out += json[p++];
			}
			return true;
		}
		return false;
	}

	inline std::string GetStr(const std::string& json, const std::string& key)
	{
		std::string v;
		return GetRaw(json, key, v) ? v : std::string();
	}

	inline long long GetInt(const std::string& json, const std::string& key, long long def = 0)
	{
		std::string v;
		if (!GetRaw(json, key, v) || v.empty())
		{
			return def;
		}
		try
		{
			return std::stoll(v);
		}
		catch (...)
		{
			return def;
		}
	}

	inline bool GetBool(const std::string& json, const std::string& key)
	{
		std::string v;
		return GetRaw(json, key, v) && v == "true";
	}

	// ---------- 16進（日本語や 記号を ASCII に して のせる） ----------
	inline std::string ToHex(const std::string& bytes)
	{
		static const char* const DIGITS = "0123456789abcdef";
		std::string out;
		out.reserve(bytes.size() * 2);
		for (unsigned char c : bytes)
		{
			out += DIGITS[c >> 4];
			out += DIGITS[c & 15];
		}
		return out;
	}

	inline bool FromHex(const std::string& hex, std::string& out)
	{
		if (hex.size() % 2 != 0)
		{
			return false;
		}
		auto val = [](char c) -> int
			{
				if (c >= '0' && c <= '9') { return c - '0'; }
				if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
				if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
				return -1;
			};
		out.clear();
		out.reserve(hex.size() / 2);
		for (size_t i = 0; i < hex.size(); i += 2)
		{
			const int hi = val(hex[i]);
			const int lo = val(hex[i + 1]);
			if (hi < 0 || lo < 0)
			{
				return false;
			}
			out += static_cast<char>(hi * 16 + lo);
		}
		return true;
	}
}
