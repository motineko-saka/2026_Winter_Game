#pragma once
#include <string>

// =============================================================
// かんたんな HTTP 通信（POST で JSON を おくって、こたえを うけとる）
//   ・Windows では WinHTTP を つかう（https も OK）
//   ・とまって まつので、かならず 裏の スレッドから よぶこと（NetSession が そうしている）
// =============================================================
namespace NetHttp
{
	struct Result
	{
		bool ok = false;		// 通信が できたか（status が 200 番台）
		int status = 0;			// HTTP の ステータス（つながらなければ 0）
		std::string body;		// こたえの 中身
		std::string error;		// しっぱいした ときの わけ（ログ用）
	};

	// url の 例：https://xxxx.onrender.com/api/match
	Result Post(const std::string& url, const std::string& json, int timeoutMs);
}
