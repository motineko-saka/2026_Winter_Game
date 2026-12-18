#include "NetSession.h"
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include "NetConfig.h"
#include "NetHttp.h"
#include "NetJson.h"

namespace
{
	const int WAKE_TIMEOUT_MS = 75000;		// ねている 無料サーバーが おきるまで（さいしょの 1回）
	const int REQUEST_TIMEOUT_MS = 15000;	// ふだんの 問いあわせ
	const int POLL_WAITING_MS = 1000;		// あいてを まっている ときの 問いあわせ間隔
	const int POLL_MATCHED_MS = 400;		// つながっている ときの 問いあわせ間隔
	const int POLL_FAIL_LIMIT = 8;			// つづけて しっぱいしたら あきらめる
	const int SLOW_START_MS = 4000;			// これより かかったら「サーバーを おこしています」

	long long NowMs(void)
	{
		using namespace std::chrono;
		return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
	}

	const char* ErrorText(const std::string& code)
	{
		if (code == "version")	{ return "ゲームの バージョンが ちがいます"; }
		if (code == "busy")		{ return "サーバーが こんでいます。あとで ためしてね"; }
		if (code == "need_code"){ return "あいことばを いれてね"; }
		return "サーバーで エラーが おきました";
	}
}

// 裏の スレッド：たのまれた 通信を 1つずつ じゅんばんに して、こたえを ためておく
struct NetSession::Core
{
	struct Job
	{
		std::string api;
		std::string json;
		int timeoutMs;
	};
	struct Done
	{
		std::string api;
		bool ok;
		std::string body;
	};

	std::string baseUrl;
	std::mutex mtx;
	std::condition_variable cv;
	std::deque<Job> jobs;
	std::deque<Done> done;
	bool stop = false;
	int pending = 0;			// まだ こたえの ない 通信の 数

	void Run(void)
	{
		for (;;)
		{
			Job job;
			{
				std::unique_lock<std::mutex> lock(mtx);
				cv.wait(lock, [this] { return stop || !jobs.empty(); });
				if (jobs.empty())
				{
					return;		// やめる（のこりの 通信は もう ない）
				}
				job = jobs.front();
				jobs.pop_front();
			}
			const NetHttp::Result r = NetHttp::Post(baseUrl + job.api, job.json, job.timeoutMs);
			std::lock_guard<std::mutex> lock(mtx);
			done.push_back({ job.api, r.ok, r.body });
			pending--;
		}
	}
};

NetSession::NetSession(void)
{
}

NetSession::~NetSession(void)
{
	Leave();
	if (core_ != nullptr)
	{
		// 裏の スレッドは のこりの 通信（leave）を おえたら 自分で おわる
		std::lock_guard<std::mutex> lock(core_->mtx);
		core_->stop = true;
		core_->cv.notify_all();
	}
}

void NetSession::Start(const std::string& kind, const std::string& code, const std::string& name)
{
	if (core_ == nullptr)
	{
		core_ = std::make_shared<Core>();
		core_->baseUrl = NetConfig::ServerUrl();
		std::shared_ptr<Core> core = core_;
		std::thread([core]() { core->Run(); }).detach();
	}

	state_ = State::CONNECTING;
	error_.clear();
	sid_.clear();
	pid_.clear();
	oppName_.clear();
	lastSeq_ = 0;
	closedByOpp_ = false;
	pollBusy_ = false;
	pollFails_ = 0;
	inbox_.clear();
	startAt_ = NowMs();

	std::lock_guard<std::mutex> lock(core_->mtx);
	core_->jobs.push_back({ "/api/match", NetJson::Writer()
		.Int("v", NetConfig::PROTOCOL_VERSION)
		.Str("kind", kind)
		.Str("code", NetJson::ToHex(code))
		.Str("name", NetJson::ToHex(name))
		.Build(), WAKE_TIMEOUT_MS });
	core_->pending++;
	core_->cv.notify_all();
}

bool NetSession::IsSlowStart(void) const
{
	return state_ == State::CONNECTING && NowMs() - startAt_ > SLOW_START_MS;
}

void NetSession::Request(const std::string& api, const std::string& json)
{
	if (core_ == nullptr)
	{
		return;
	}
	std::lock_guard<std::mutex> lock(core_->mtx);
	core_->jobs.push_back({ api, json, REQUEST_TIMEOUT_MS });
	core_->pending++;
	core_->cv.notify_all();
}

void NetSession::Update(void)
{
	if (core_ == nullptr)
	{
		return;
	}

	// 裏で おわった 通信の こたえを 反映する
	std::deque<Core::Done> finished;
	{
		std::lock_guard<std::mutex> lock(core_->mtx);
		finished.swap(core_->done);
	}
	for (const auto& d : finished)
	{
		HandleResponse(d.api, d.ok, d.body);
	}

	// ていきてきに 問いあわせる（あいての ようす・メッセージ）
	if ((state_ == State::WAITING || state_ == State::MATCHED) && !pollBusy_ && NowMs() >= nextPollAt_)
	{
		pollBusy_ = true;
		Request("/api/poll", NetJson::Writer().Str("sid", sid_).Str("pid", pid_).Int("after", lastSeq_).Build());
	}
}

void NetSession::HandleResponse(const std::string& api, bool ok, const std::string& body)
{
	const bool apiOk = ok && NetJson::GetBool(body, "ok");

	if (api == "/api/match")
	{
		if (state_ != State::CONNECTING)
		{
			// つなぐ とちゅうで やめた：サーバーに のこった 待ちを けしておく（ほかの 人が つながらないように）
			if (apiOk)
			{
				Request("/api/leave", NetJson::Writer().Str("sid", NetJson::GetStr(body, "sid"))
					.Str("pid", NetJson::GetStr(body, "pid")).Build());
			}
			return;
		}
		if (!ok)
		{
			Fail("サーバーに つながりませんでした");
			return;
		}
		if (!apiOk)
		{
			Fail(ErrorText(NetJson::GetStr(body, "error")));
			return;
		}
		sid_ = NetJson::GetStr(body, "sid");
		pid_ = NetJson::GetStr(body, "pid");
		side_ = static_cast<int>(NetJson::GetInt(body, "side"));
		state_ = (NetJson::GetStr(body, "state") == "matched") ? State::MATCHED : State::WAITING;
		nextPollAt_ = 0;		// すぐに 問いあわせる（あいての なまえを もらう）
		return;
	}

	if (api == "/api/poll")
	{
		pollBusy_ = false;
		if (state_ != State::WAITING && state_ != State::MATCHED)
		{
			return;
		}
		if (!apiOk)
		{
			if (++pollFails_ >= POLL_FAIL_LIMIT)
			{
				Fail("つうしんが きれました");
			}
			nextPollAt_ = NowMs() + POLL_WAITING_MS;
			return;
		}
		pollFails_ = 0;

		std::string name;
		if (NetJson::FromHex(NetJson::GetStr(body, "opp"), name))
		{
			oppName_ = name;
		}
		seed_ = static_cast<int>(NetJson::GetInt(body, "seed"));

		// メッセージ：「番号:中身;番号:中身」
		const std::string msgs = NetJson::GetStr(body, "msgs");
		size_t start = 0;
		while (start < msgs.size())
		{
			size_t end = msgs.find(';', start);
			if (end == std::string::npos)
			{
				end = msgs.size();
			}
			const std::string item = msgs.substr(start, end - start);
			const size_t colon = item.find(':');
			if (colon != std::string::npos)
			{
				long long seq = 0;
				try { seq = std::stoll(item.substr(0, colon)); } catch (...) { seq = 0; }
				if (seq > lastSeq_)
				{
					lastSeq_ = seq;
					inbox_.push_back(item.substr(colon + 1));
				}
			}
			start = end + 1;
		}

		const std::string st = NetJson::GetStr(body, "state");
		if (st == "matched")
		{
			state_ = State::MATCHED;
		}
		else if (st == "closed")
		{
			state_ = State::CLOSED;
			closedByOpp_ = true;
		}
		nextPollAt_ = NowMs() + ((state_ == State::MATCHED) ? POLL_MATCHED_MS : POLL_WAITING_MS);
		return;
	}
	// send / leave の こたえは つかわない
}

void NetSession::Send(const std::string& data)
{
	if (state_ != State::MATCHED || data.empty() || data.find(';') != std::string::npos)
	{
		return;
	}
	Request("/api/send", NetJson::Writer().Str("sid", sid_).Str("pid", pid_).Str("data", data).Build());
}

bool NetSession::PopMessage(std::string& out)
{
	if (inbox_.empty())
	{
		return false;
	}
	out = inbox_.front();
	inbox_.pop_front();
	return true;
}

void NetSession::Leave(void)
{
	if (state_ == State::WAITING || state_ == State::MATCHED)
	{
		Request("/api/leave", NetJson::Writer().Str("sid", sid_).Str("pid", pid_).Build());
	}
	if (state_ != State::IDLE && state_ != State::FAILED)
	{
		state_ = State::CLOSED;
	}
}

void NetSession::Fail(const std::string& message)
{
	state_ = State::FAILED;
	error_ = message;
}
