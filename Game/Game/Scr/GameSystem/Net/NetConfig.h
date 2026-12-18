#pragma once
#include <fstream>
#include <string>

// =============================================================
// 通信の せってい
//   サーバーの アドレスは Data/net_config.txt の「url=」の 行で かえられる
//   （例）url=https://game-net-relay.onrender.com
// =============================================================
namespace NetConfig
{
	// サーバーと あわせる 通信の バージョン（Server/server.js の PROTOCOL_VERSION）
	constexpr int PROTOCOL_VERSION = 1;

	constexpr const char* CONFIG_PATH = "Data/net_config.txt";
	constexpr const char* DEFAULT_URL = "http://localhost:8080";

	inline std::string ServerUrl(void)
	{
		std::ifstream ifs(CONFIG_PATH);
		std::string line;
		while (std::getline(ifs, line))
		{
			while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '/'))
			{
				line.pop_back();
			}
			if (line.compare(0, 4, "url=") == 0 && line.size() > 4)
			{
				return line.substr(4);
			}
		}
		return DEFAULT_URL;
	}
}
