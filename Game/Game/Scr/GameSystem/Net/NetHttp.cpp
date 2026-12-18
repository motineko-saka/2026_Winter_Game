#include "NetHttp.h"

#ifdef _WIN32
// ---------------------------------------------------------------
// Windows：WinHTTP
// ---------------------------------------------------------------
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winhttp.h>
#include <vector>
#pragma comment(lib, "winhttp.lib")

namespace
{
	std::wstring Widen(const std::string& s)
	{
		// URL は ASCII だけなので そのまま ひろげれば よい
		return std::wstring(s.begin(), s.end());
	}

	struct Handle
	{
		HINTERNET h = nullptr;
		explicit Handle(HINTERNET v) : h(v) {}
		~Handle() { if (h != nullptr) { WinHttpCloseHandle(h); } }
		Handle(const Handle&) = delete;
		Handle& operator=(const Handle&) = delete;
	};
}

NetHttp::Result NetHttp::Post(const std::string& url, const std::string& json, int timeoutMs)
{
	Result r;

	const std::wstring wurl = Widen(url);
	URL_COMPONENTS uc = {};
	uc.dwStructSize = sizeof(uc);
	wchar_t host[256] = {};
	wchar_t path[1024] = {};
	uc.lpszHostName = host;
	uc.dwHostNameLength = 255;
	uc.lpszUrlPath = path;
	uc.dwUrlPathLength = 1023;
	if (!WinHttpCrackUrl(wurl.c_str(), 0, 0, &uc))
	{
		r.error = "bad url";
		return r;
	}

	Handle session(WinHttpOpen(L"GameNet/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
	if (session.h == nullptr)
	{
		r.error = "WinHttpOpen";
		return r;
	}
	WinHttpSetTimeouts(session.h, timeoutMs, timeoutMs, timeoutMs, timeoutMs);

	Handle connect(WinHttpConnect(session.h, host, uc.nPort, 0));
	if (connect.h == nullptr)
	{
		r.error = "WinHttpConnect";
		return r;
	}

	const DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
	Handle request(WinHttpOpenRequest(connect.h, L"POST", path, nullptr,
		WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags));
	if (request.h == nullptr)
	{
		r.error = "WinHttpOpenRequest";
		return r;
	}

	const wchar_t* headers = L"Content-Type: application/json\r\n";
	if (!WinHttpSendRequest(request.h, headers, static_cast<DWORD>(-1L),
		const_cast<char*>(json.data()), static_cast<DWORD>(json.size()), static_cast<DWORD>(json.size()), 0)
		|| !WinHttpReceiveResponse(request.h, nullptr))
	{
		r.error = "send/receive " + std::to_string(GetLastError());
		return r;
	}

	DWORD status = 0;
	DWORD size = sizeof(status);
	WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
		WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX);
	r.status = static_cast<int>(status);

	for (;;)
	{
		DWORD avail = 0;
		if (!WinHttpQueryDataAvailable(request.h, &avail) || avail == 0)
		{
			break;
		}
		std::vector<char> buf(avail);
		DWORD read = 0;
		if (!WinHttpReadData(request.h, buf.data(), avail, &read) || read == 0)
		{
			break;
		}
		r.body.append(buf.data(), read);
		if (r.body.size() > 1024 * 1024)
		{
			break;		// おかしな 大きさ
		}
	}

	r.ok = (r.status >= 200 && r.status < 300);
	return r;
}

#else
// ---------------------------------------------------------------
// Windows 以外（テスト用）：http:// だけ。ソケットで そのまま 話す
// ---------------------------------------------------------------
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <cstring>

NetHttp::Result NetHttp::Post(const std::string& url, const std::string& json, int timeoutMs)
{
	Result r;
	const std::string prefix = "http://";
	if (url.compare(0, prefix.size(), prefix) != 0)
	{
		r.error = "only http";
		return r;
	}
	std::string rest = url.substr(prefix.size());
	const size_t slash = rest.find('/');
	std::string hostPort = rest.substr(0, slash);
	const std::string path = (slash == std::string::npos) ? "/" : rest.substr(slash);
	std::string port = "80";
	const size_t colon = hostPort.find(':');
	if (colon != std::string::npos)
	{
		port = hostPort.substr(colon + 1);
		hostPort = hostPort.substr(0, colon);
	}

	addrinfo hints = {};
	hints.ai_socktype = SOCK_STREAM;
	addrinfo* res = nullptr;
	if (getaddrinfo(hostPort.c_str(), port.c_str(), &hints, &res) != 0 || res == nullptr)
	{
		r.error = "resolve";
		return r;
	}
	const int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
	timeval tv = { timeoutMs / 1000, (timeoutMs % 1000) * 1000 };
	setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
	if (connect(fd, res->ai_addr, res->ai_addrlen) != 0)
	{
		freeaddrinfo(res);
		close(fd);
		r.error = "connect";
		return r;
	}
	freeaddrinfo(res);

	const std::string req = "POST " + path + " HTTP/1.0\r\nHost: " + hostPort
		+ "\r\nContent-Type: application/json\r\nContent-Length: " + std::to_string(json.size())
		+ "\r\nConnection: close\r\n\r\n" + json;
	send(fd, req.data(), req.size(), 0);

	std::string all;
	char buf[4096];
	ssize_t n;
	while ((n = recv(fd, buf, sizeof(buf), 0)) > 0)
	{
		all.append(buf, static_cast<size_t>(n));
	}
	close(fd);

	const size_t sp = all.find(' ');
	const size_t hdrEnd = all.find("\r\n\r\n");
	if (sp == std::string::npos || hdrEnd == std::string::npos)
	{
		r.error = "bad response";
		return r;
	}
	r.status = std::atoi(all.c_str() + sp + 1);
	r.body = all.substr(hdrEnd + 4);
	r.ok = (r.status >= 200 && r.status < 300);
	return r;
}
#endif
