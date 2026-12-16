#include "TitleScene.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <DxLib.h>
#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/Audio/AudioManager.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../UI/UiSkin.h"
#include "../SceneManager.h"
#include "../GameEndScene/GameEndScene.h"
#include "../GameScene/GameScene.h"
#include "../SaveSlotScene/SaveSlotScene.h"

namespace
{
	// ---- 画面 ----
	constexpr int SW = Application::SCREEN_SIZE_X;
	constexpr int SH = Application::SCREEN_SIZE_Y;

	// ---- 御三家の 最終進化（じゅんばんに 入れかわる） ----
	// 色は タイプに 合わせる：ほのお＝赤、みず＝青、かぜ＝緑
	struct Theme
	{
		const char* path;	// 正面画像
		int bg[3];			// 背景の 下の 色
		int band[3];		// 上下の 帯の 色
		int aura[3];		// うしろの オーラ
		int aura2[3];		// オーラの 下の 光
		int rim[3];			// からだの まわりの 光の ふち
		int flame[3][3];	// 背景の 下から 立ちのぼる 光
		int spark[2][3];	// からだの まわりの 光の粒
	};
	const Theme THEMES[] =
	{
		// レガルフレア（ほのお）
		{ "Data/Image/Monster/6/006_flont.png",
			{ 100, 14, 42 }, { 120, 14, 36 }, { 255, 70, 130 }, { 255, 170, 120 }, { 255, 130, 190 },
			{ { 255, 240, 220 }, { 255, 170, 80 }, { 255, 80, 130 } }, { { 255, 235, 245 }, { 255, 110, 160 } } },
			// サイリュウ（みず）
			{ "Data/Image/Monster/9/009_flont.png",
				{ 12, 44, 125 }, { 14, 38, 116 }, { 50, 130, 255 }, { 120, 220, 255 }, { 110, 190, 255 },
				{ { 220, 245, 255 }, { 90, 190, 255 }, { 40, 100, 240 } }, { { 225, 245, 255 }, { 100, 180, 255 } } },
				// シルフィーネ（かぜ）
				{ "Data/Image/Monster/3/003_flont.png",
					{ 14, 88, 46 }, { 16, 84, 40 }, { 70, 230, 130 }, { 200, 255, 160 }, { 150, 255, 190 },
					{ { 240, 255, 230 }, { 160, 245, 120 }, { 50, 200, 120 } }, { { 240, 255, 240 }, { 150, 245, 190 } } },
	};
	constexpr int MON_COUNT = static_cast<int>(sizeof(THEMES) / sizeof(THEMES[0]));
	constexpr int SHOW_LEN = 300;			// 1体が 出ている 時間（入れかわりも ふくむ）
	constexpr int TRANS_LEN = 50;			// 入れかわりに かかる 時間
	constexpr float OUT_PART = 0.4f;		// そのうち 前の1体が はける 割合
	constexpr int SLIDE_OUT = 1300;			// 左へ はける きょり
	constexpr int SLIDE_IN = 620;			// 右から 入ってくる きょり

	// ---- スペースを おさないと デモを もう一度 ----
	constexpr int BGM_FRAMES = 4605;		// タイトル曲の 長さ（76.75秒。曲を さしかえたら ここも かえる）
	constexpr int IDLE_LIMIT = 60 * 10;		// PUSH SPACE の まま 10秒 以上 たって、曲が おわる ところで デモを もう一度
	constexpr int FADE_LEN = 45;			// 黒く なるまで
	constexpr int MON_CX = 970;				// 右がわに 大きく
	constexpr int MON_CY = 330;
	constexpr double MON_SCALE = 5.0;		// 80px → 400px（整数倍で ドットを くっきり）
	constexpr int GLINT_X = SW / 2;			// 最初に きらりと光る 場所（真ん中）
	constexpr int GLINT_Y = SH / 2;

	// ---- 画面の 帯（上から じゅんに） ----
	constexpr int TOP_BAND_Y2 = 56;			// 上の帯（PUSH SPACE）
	constexpr int MID_Y1 = 120;				// まんなかの 背景（ほのおが ゆれる ところ）
	constexpr int MID_Y2 = 580;
	constexpr int BOTTOM_BAND_Y1 = 668;		// 下の帯（クレジット）

	// ---- タイトル ----
	const char* const LOGO_PATH = "Data/Image/UI/Title/TitleLogo.png";	// 724x241（等倍で 描く）
	const char* const PUSH_TEXT = "PUSH SPACE";
	const char* const MENU_GUIDE = "↑↓：えらぶ　SPACE：けってい　X：もどる";
	const char* const CREDIT_TEXT = "(C) 2026  MARIMON PROJECT";	// ← 自分の 名前に かえてね
	constexpr int TITLE_X = 30;				// ロゴの 左上
	constexpr int TITLE_Y = 420;			// （下の ふちが 背景の 下に かさなる 高さ）
	constexpr int PUSH_CY = TOP_BAND_Y2 / 2;

	// ---- 演出の 時間（60fps の フレーム数） ----
	constexpr int T_GLINT = 40;				// まっくら → 真ん中に 光の点
	constexpr int T_FLASH = 105;			// ぱっと 白く光る（ここで レガルフレア 登場）
	constexpr int FLASH_LEN = 40;			// 白い光が 消えるまで
	constexpr int T_WHITE_END = 200;		// 白い すがた → 本当の 色に なりきる
	constexpr int T_SWEEP = 175;			// レガルフレアの 上を 光の帯が 走る
	constexpr int SWEEP_LEN = 40;
	constexpr int T_TITLE = 215;			// タイトルが あらわれる
	constexpr int TITLE_LEN = 45;
	constexpr int T_INTRO_END = 285;		// PUSH SPACE
	constexpr int TITLE_SWEEP_CYCLE = 240;	// タイトルの 光の帯の くりかえし


	constexpr float PI = 3.14159265f;

	float Clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
	float Progress(int now, int start, int len) { return Clamp01(static_cast<float>(now - start) / static_cast<float>(len)); }
	float EaseOut(float t) { const float u = 1.0f - t; return 1.0f - u * u * u; }
	int Mix(int a, int b, float t) { return static_cast<int>(a + (b - a) * t); }
	unsigned int MixColor(const int a[3], const int b[3], float t) { return GetColor(Mix(a[0], b[0], t), Mix(a[1], b[1], t), Mix(a[2], b[2], t)); }
	float Rand01(void) { return static_cast<float>(GetRand(10000)) / 10000.0f; }
	float RandRange(float a, float b) { return a + (b - a) * Rand01(); }

	// 加算で 色を のせる（SetDrawBright で 色づけ）
	void BeginAdd(int alpha, int r = 255, int g = 255, int b = 255)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, std::max(0, std::min(255, alpha)));
		SetDrawBright(r, g, b);
	}
	void EndBlend(void)
	{
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		SetDrawBright(255, 255, 255);
	}

	// まるい ぼかし光（白・中心が いちばん明るい）
	int MakeGlowTexture(int size)
	{
		const int soft = MakeARGB8ColorSoftImage(size, size);
		for (int y = 0; y < size; y++)
		{
			for (int x = 0; x < size; x++)
			{
				const float dx = (x + 0.5f) / size * 2.0f - 1.0f;
				const float dy = (y + 0.5f) / size * 2.0f - 1.0f;
				const float r = std::sqrt(dx * dx + dy * dy);
				float a = Clamp01(1.0f - r);
				a = a * a;
				// 色は まっ白、明るさは アルファで（加算ブレンドは アルファを かけて たされる）
				DrawPixelSoftImage(soft, x, y, 255, 255, 255, static_cast<int>(a * 255.0f));
			}
		}
		const int handle = CreateGraphFromSoftImage(soft);
		DeleteSoftImage(soft);
		return handle;
	}

	// 4本すじの キラキラ（ラフの ✦ の形）
	int MakeStarTexture(int size)
	{
		const int soft = MakeARGB8ColorSoftImage(size, size);
		for (int y = 0; y < size; y++)
		{
			for (int x = 0; x < size; x++)
			{
				const float dx = (x + 0.5f) / size * 2.0f - 1.0f;
				const float dy = (y + 0.5f) / size * 2.0f - 1.0f;
				const float r = std::sqrt(dx * dx + dy * dy);
				const float ray = 0.012f / (std::fabs(dx * dy) + 0.012f);	// たて・よこに のびる すじ
				const float fade = Clamp01(1.0f - r);
				const float core = std::exp(-r * r * 40.0f);				// 真ん中の 明るい点
				const float a = Clamp01(ray * fade * fade + core);
				DrawPixelSoftImage(soft, x, y, 255, 255, 255, static_cast<int>(a * 255.0f));
			}
		}
		const int handle = CreateGraphFromSoftImage(soft);
		DeleteSoftImage(soft);
		return handle;
	}

	// 画像と 同じ形の まっ白な 画像（白く光りながら 出てくる 用）
	int MakeWhiteSilhouette(const char* path)
	{
		const int soft = LoadSoftImage(path);
		if (soft < 0)
		{
			return -1;
		}
		int w = 0;
		int h = 0;
		GetSoftImageSize(soft, &w, &h);
		const int out = MakeARGB8ColorSoftImage(w, h);
		for (int y = 0; y < h; y++)
		{
			for (int x = 0; x < w; x++)
			{
				int r = 0, g = 0, b = 0, a = 0;
				GetPixelSoftImage(soft, x, y, &r, &g, &b, &a);
				DrawPixelSoftImage(out, x, y, 255, 255, 255, a);
			}
		}
		const int handle = CreateGraphFromSoftImage(out);
		DeleteSoftImage(out);
		DeleteSoftImage(soft);
		return handle;
	}

	// 背景の ちいさな星（毎回 同じ 場所に 出るように 固定）
	struct Dust { int x, y; float phase, speed, size; };
	const Dust DUSTS[] =
	{
		{  90,  160, 0.0f, 0.050f, 10 }, { 210,  260, 1.3f, 0.040f,  8 }, { 160,  400, 2.1f, 0.060f, 12 },
		{ 330,  170, 3.7f, 0.035f,  7 }, { 300,  340, 0.7f, 0.055f,  9 }, {  60,  300, 4.4f, 0.045f,  8 },
		{ 450,  230, 5.2f, 0.050f,  6 }, {1220,  150, 0.4f, 0.050f, 10 }, { 560,  380, 2.6f, 0.040f,  8 },
		{1240,  420, 1.8f, 0.060f, 12 }, { 640,  160, 4.9f, 0.035f,  7 }, { 520,  290, 3.1f, 0.055f,  9 },
	};

	// レガルフレアの まわりで ときどき 光る 大きめの キラキラ（ラフの 左の ✦✦✦）
	struct Twinkle { int dx, dy; float phase; float size; };
	const Twinkle MON_TWINKLES[] =
	{
		{ -250, -140, 0.0f, 70 }, { -300,   10, 2.2f, 90 }, { -220,   90, 4.1f, 60 },
		{  230, -150, 1.2f, 60 }, {  280,   30, 3.3f, 75 },
	};
}

TitleScene::TitleScene(void)
{
}

TitleScene::~TitleScene(void)
{
	Release();
}

void TitleScene::Init(void)
{
	CreateResources();
	Restart();
}

void TitleScene::Restart(void)
{
	state_ = State::INTRO;
	frame_ = 0;
	bgmFrame_ = 0;
	stateFrame_ = 0;
	burstDone_ = false;
	cursor_ = 0;
	particles_.clear();
	particles_.reserve(512);
	groundFlames_.clear();
	groundFlames_.reserve(512);
}

void TitleScene::Load(void)
{
	// 光の テクスチャは CPU で つくるので、非同期読み込みでは なく Init で つくる
}

void TitleScene::LoadEnd(void)
{
	// サウンド：ゲーム中の音を消して、タイトルの音を読み込む
	AudioManager* audio = AudioManager::GetInstance();
	audio->DeleteSceneSound(LoadScene::GAME);
	audio->DeleteSceneSound(LoadScene::BATTLE);
	audio->DeleteSceneSound(LoadScene::GAME_CLEAR);
	audio->LoadSceneSound(LoadScene::TITLE);

	Init();
}

void TitleScene::CreateResources(void)
{
	if (created_)
	{
		return;
	}
	created_ = true;

	for (int i = 0; i < MON_COUNT; i++)
	{
		monster_[i] = LoadGraph(THEMES[i].path);
		monsterWhite_[i] = MakeWhiteSilhouette(THEMES[i].path);
	}
	if (monster_[0] >= 0)
	{
		GetGraphSize(monster_[0], &monW_, &monH_);
	}
	logo_ = LoadGraph(LOGO_PATH);
	logoWhite_ = MakeWhiteSilhouette(LOGO_PATH);
	if (logo_ >= 0)
	{
		GetGraphSize(logo_, &logoW_, &logoH_);
	}
	glowTex_ = MakeGlowTexture(128);
	starTex_ = MakeStarTexture(128);

	// PixelMplus12（UiSkin::Init で 登録ずみ）。12 の 整数倍で ドットを そろえる
	pushFont_ = CreateFontToHandle("PixelMplus12", 36, 7, DX_FONTTYPE_EDGE, -1, 3);		// PUSH SPACE・メニュー
	smallFont_ = CreateFontToHandle("PixelMplus12", 24, 4, DX_FONTTYPE_EDGE, -1, 2);	// クレジット・操作説明
}

void TitleScene::Update(void)
{
	AudioManager::GetInstance()->PlayBGM(SoundID::BGM_TITLE);
	InputManager* input = InputManager::GetInstance();

	frame_++;
	bgmFrame_++;
	stateFrame_++;

	// 演出に あわせた 効果音
	if (frame_ == T_GLINT)
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_TITLE_GLINT);
	}
	if (frame_ == T_TITLE)
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_TITLE_LOGO);
	}
	// モンスターの 入れかわり（メニューを ひらいている ときは 鳴らさない）
	if (state_ == State::PRESS && frame_ > T_INTRO_END && (frame_ - T_INTRO_END) % SHOW_LEN == SHOW_LEN - TRANS_LEN)
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_TITLE_SLIDE);
	}

	// 光った しゅんかんに 光の粒を はじけさせる
	if (!burstDone_ && frame_ >= T_FLASH)
	{
		burstDone_ = true;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_TITLE_FLASH);
		SpawnBurst();
	}
	if (frame_ >= T_FLASH && state_ != State::FADE_OUT)
	{
		if (CalcView().offsetX == 0.0f)
		{
			SpawnFlame();
		}
		SpawnGroundFlame();
	}
	UpdateParticles();

	// ポーズ画面を積む
	if (input->IsTrgDown(KEY_INPUT_ESCAPE))
	{
		SceneManager::GetInstance()->PushScene(std::make_shared<GameEndScene>());
		return;
	}

	const bool decide = input->IsTrgDown(KEY_INPUT_RETURN)
		|| input->IsTrgDown(KEY_INPUT_Z)
		|| input->IsTrgDown(KEY_INPUT_SPACE);

	switch (state_)
	{
	case State::INTRO:
		// 決定キーで 演出を とばす
		if (decide && frame_ < T_INTRO_END)
		{
			if (frame_ < T_TITLE)
			{
				AudioManager::GetInstance()->PlaySE(SoundID::SE_TITLE_LOGO);
			}
			frame_ = T_INTRO_END;
			if (!burstDone_)
			{
				burstDone_ = true;
				SpawnBurst();
			}
		}
		if (frame_ >= T_INTRO_END)
		{
			state_ = State::PRESS;
			stateFrame_ = 0;
		}
		break;

	case State::PRESS:
		if (decide)
		{
			AudioManager::GetInstance()->PlaySE(SoundID::SE_TITLE_START);
			state_ = State::MENU;
			stateFrame_ = 0;
			cursor_ = 0;
		}
		else if (stateFrame_ >= IDLE_LIMIT && bgmFrame_ % BGM_FRAMES >= BGM_FRAMES - FADE_LEN)
		{
			// しばらく おされなかったら 黒く して デモを もう一度
			state_ = State::FADE_OUT;
			stateFrame_ = 0;
		}
		break;

	case State::FADE_OUT:
		if (decide)
		{
			// とちゅうで おしたら もどる
			state_ = State::PRESS;
			stateFrame_ = 0;
		}
		else if (stateFrame_ >= FADE_LEN)
		{
			AudioManager::GetInstance()->StopBGM();	// 曲も はじめから（演出と あわせる）
			Restart();
		}
		break;

	case State::MENU:
	{
		const int n = static_cast<int>(Menu::MAX);
		if (input->IsTrgDown(KEY_INPUT_UP))
		{
			cursor_ = (cursor_ + n - 1) % n;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
		}
		if (input->IsTrgDown(KEY_INPUT_DOWN))
		{
			cursor_ = (cursor_ + 1) % n;
			AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
		}
		if (input->IsTrgDown(KEY_INPUT_X) || input->IsTrgDown(KEY_INPUT_BACK))
		{
			AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
			state_ = State::PRESS;
			stateFrame_ = 0;
		}
		else if (decide && stateFrame_ > 1)
		{
			AudioManager::GetInstance()->PlaySE(SoundID::SE_DECIDE);
			Decide();
		}
		break;
	}
	}
}

TitleScene::View TitleScene::CalcView(void) const
{
	View v;
	const int cycle = frame_ - T_INTRO_END;
	if (cycle < 0)
	{
		return v;	// デモ中は 1体目
	}
	const int k = cycle / SHOW_LEN;
	const int ph = cycle % SHOW_LEN;
	const int cur = k % MON_COUNT;
	const int nxt = (k + 1) % MON_COUNT;
	v.index = cur;
	v.themeA = cur;
	v.themeB = cur;
	v.sinceArrive = ph;

	if (ph >= SHOW_LEN - TRANS_LEN)
	{
		// 入れかわり：前の1体が 左へ すっと はけて、次の1体が 右から すべりこむ
		const float t = static_cast<float>(ph - (SHOW_LEN - TRANS_LEN)) / TRANS_LEN;
		v.themeB = nxt;
		v.themeT = t;
		if (t < OUT_PART)
		{
			const float u = t / OUT_PART;
			v.offsetX = -u * u * SLIDE_OUT;
		}
		else
		{
			const float u = (t - OUT_PART) / (1.0f - OUT_PART);
			v.index = nxt;
			v.offsetX = (1.0f - EaseOut(u)) * SLIDE_IN;
			v.arriveWhite = 0.6f;
			v.sinceArrive = -1;
		}
	}
	else if (k > 0 && ph < 24)
	{
		// 着いた ところで 白い光が すっと 消える
		v.arriveWhite = 0.6f * (1.0f - ph / 24.0f);
	}
	return v;
}

void TitleScene::Decide(void)
{
	switch (static_cast<Menu>(cursor_))
	{
	case Menu::NEW_GAME:
		// はじめから：ロードせずにゲームを始める
		SceneManager::GetInstance()->ChangeScene(std::make_shared<GameScene>());
		break;

	case Menu::CONTINUE:
	{
		// つづきから：セーブデータを選ぶ画面を重ねる（選ばれたらゲームへ）
		auto scene = std::make_shared<SaveSlotScene>();
		scene->Setup(SaveSlotScene::Mode::LOAD, [](int slot)
			{
				auto game = std::make_shared<GameScene>();
				game->SetLoadSlot(slot);
				SceneManager::GetInstance()->ChangeScene(game);
			});
		SceneManager::GetInstance()->PushScene(scene);
		break;
	}

	default:
		break;
	}
}

// ============================================================
// 粒
// ============================================================
void TitleScene::SpawnFlame(void)
{
	// レガルフレアの 下半分から 白・ばら色の 火の粉が 立ちのぼる
	for (int i = 0; i < 2; i++)
	{
		Particle p;
		p.x = MON_CX + RandRange(-150.0f, 150.0f);
		p.y = MON_CY + RandRange(0.0f, 150.0f);
		p.vx = RandRange(-0.4f, 0.4f);
		p.vy = RandRange(-2.6f, -0.9f);
		p.drag = 0.995f;
		p.maxLife = p.life = 60 + GetRand(70);
		p.size = RandRange(10.0f, 30.0f);
		const View v = CalcView();
		const int* c = THEMES[v.themeT < 0.5f ? v.themeA : v.themeB].spark[GetRand(2) == 0 ? 0 : 1];
		p.r = c[0]; p.g = c[1]; p.b = c[2];
		particles_.push_back(p);
	}
}

void TitleScene::SpawnGroundFlame(void)
{
	// 背景の 下の ふちから ゆらゆら 立ちのぼる ほのお（はば いっぱい）
	for (int i = 0; i < 3; i++)
	{
		Particle p;
		p.x = RandRange(-40.0f, SW + 40.0f);
		p.y = MID_Y2 + RandRange(0.0f, 30.0f);
		p.vx = RandRange(-0.3f, 0.3f);
		p.vy = RandRange(-2.2f, -0.8f);
		p.drag = 0.998f;
		p.maxLife = p.life = 50 + GetRand(60);
		p.size = RandRange(50.0f, 120.0f);
		const View v = CalcView();
		const int pick = GetRand(3);
		const int* c = THEMES[v.themeT < 0.5f ? v.themeA : v.themeB].flame[pick == 0 ? 0 : (pick == 1 ? 1 : 2)];
		p.r = c[0]; p.g = c[1]; p.b = c[2];
		groundFlames_.push_back(p);
	}
}

void TitleScene::SpawnBurst(void)
{
	for (int i = 0; i < 90; i++)
	{
		const float ang = RandRange(0.0f, PI * 2.0f);
		const float spd = RandRange(3.0f, 14.0f);
		Particle p;
		p.x = static_cast<float>(MON_CX);
		p.y = static_cast<float>(MON_CY);
		p.vx = std::cos(ang) * spd;
		p.vy = std::sin(ang) * spd;
		p.drag = 0.94f;
		p.maxLife = p.life = 40 + GetRand(50);
		p.size = RandRange(8.0f, 26.0f);
		p.r = 255; p.g = 220 + GetRand(35); p.b = 200 + GetRand(55);
		particles_.push_back(p);
	}
}

void TitleScene::UpdateParticles(void)
{
	UpdateParticleList(particles_);
	UpdateParticleList(groundFlames_);
}

void TitleScene::UpdateParticleList(std::vector<Particle>& list)
{
	for (Particle& p : list)
	{
		p.x += p.vx;
		p.y += p.vy;
		p.vx *= p.drag;
		p.vy *= p.drag;
		p.vx += std::sin((p.y + p.life * 3.0f) * 0.02f) * 0.03f;	// ゆらゆら
		p.life--;
	}
	list.erase(
		std::remove_if(list.begin(), list.end(), [](const Particle& p) { return p.life <= 0; }),
		list.end());
}

// ============================================================
// 描画
// ============================================================
void TitleScene::Draw(void)
{
	// 光の テクスチャは なめらかに 拡大する（ドット絵は DrawMonster の中で NEAREST に する）
	const int prevMode = GetDrawMode();
	SetDrawMode(DX_DRAWMODE_BILINEAR);

	// 背景は まっくろ
	DrawBox(0, 0, SW, SH, GetColor(0, 0, 0), TRUE);

	DrawBackground();
	DrawParticles(particles_);
	DrawMonster();
	DrawGlint();
	DrawFlash();
	DrawTitleLogo();
	DrawPushSpace();
	DrawMenu();

	// デモを もう一度 する 前に 黒く
	if (state_ == State::FADE_OUT)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * Progress(stateFrame_, 0, FADE_LEN)));
		DrawBox(0, 0, SW, SH, GetColor(0, 0, 0), TRUE);
	}

	EndBlend();
	SetDrawArea(0, 0, SW, SH);
	SetDrawMode(prevMode);
}

void TitleScene::DrawBackground(void)
{
	// 白い光が 消えると、帯の 画面が あらわれる（光の 下で きりかわる）
	if (frame_ < T_FLASH)
	{
		return;
	}

	const View v = CalcView();
	const Theme& ta = THEMES[v.themeA];
	const Theme& tb = THEMES[v.themeB];
	int bg[3];
	int band[3];
	int glow[3];
	for (int i = 0; i < 3; i++)
	{
		bg[i] = Mix(ta.bg[i], tb.bg[i], v.themeT);
		band[i] = Mix(ta.band[i], tb.band[i], v.themeT);
		glow[i] = Mix(ta.flame[2][i], tb.flame[2][i], v.themeT);
	}

	// ---- まんなかの 背景：上は まっくら → 下に いくほど タイプの 色 ----
	const int h = MID_Y2 - MID_Y1;
	for (int y = 0; y < h; y += 4)
	{
		const float t = static_cast<float>(y) / h;
		const float k = t * t;
		DrawBox(0, MID_Y1 + y, SW, MID_Y1 + y + 4,
			GetColor(static_cast<int>(8 + bg[0] * k), static_cast<int>(6 + bg[1] * k), static_cast<int>(12 + bg[2] * k)), TRUE);
	}

	SetDrawArea(0, MID_Y1, SW, MID_Y2);
	DrawDust();
	// 下の ふちの ほのお（背景の 中だけ）
	if (glowTex_ >= 0)
	{
		const float pulse = 0.85f + 0.15f * std::sin(frame_ * 0.05f);
		BeginAdd(static_cast<int>(200 * pulse), glow[0], glow[1], glow[2]);
		DrawExtendGraph(-200, MID_Y2 - 110, SW + 200, MID_Y2 + 110, glowTex_, TRUE);
		EndBlend();
	}
	DrawParticles(groundFlames_);
	SetDrawArea(0, 0, SW, SH);

	// ---- 背景の 上と下の ふちに 金の 細い線 ----
	DrawBox(0, MID_Y1 - 3, SW, MID_Y1 - 1, GetColor(150, 110, 50), TRUE);
	DrawBox(0, MID_Y2 + 1, SW, MID_Y2 + 3, GetColor(150, 110, 50), TRUE);

	// ---- 上下の 帯（深紅＋金の ふち） ----
	const unsigned int bandColor = GetColor(band[0], band[1], band[2]);
	DrawBox(0, 0, SW, TOP_BAND_Y2, bandColor, TRUE);
	DrawBox(0, TOP_BAND_Y2 - 4, SW, TOP_BAND_Y2, GetColor(240, 200, 102), TRUE);
	DrawBox(0, BOTTOM_BAND_Y1, SW, SH, bandColor, TRUE);
	DrawBox(0, BOTTOM_BAND_Y1, SW, BOTTOM_BAND_Y1 + 4, GetColor(240, 200, 102), TRUE);

	// クレジット
	if (pushFont_ >= 0 && smallFont_ >= 0)
	{
		const int len = static_cast<int>(std::strlen(CREDIT_TEXT));
		const int w = GetDrawStringWidthToHandle(CREDIT_TEXT, len, smallFont_);
		const int fh = GetFontSizeToHandle(smallFont_);
		DrawStringToHandle(SW / 2 - w / 2, (BOTTOM_BAND_Y1 + 4 + SH) / 2 - fh / 2, CREDIT_TEXT, UiSkin::TEXT, smallFont_, UiSkin::EDGE);
	}
}

void TitleScene::DrawSparkle(float cx, float cy, float size, float angle, int r, int g, int b, int alpha)
{
	if (starTex_ < 0 || size <= 0.5f || alpha <= 0)
	{
		return;
	}
	BeginAdd(alpha, r, g, b);
	DrawRotaGraphF(cx, cy, size / 128.0f, angle, starTex_, TRUE);
	// 真ん中を すこし 白く
	BeginAdd(alpha / 2);
	DrawRotaGraphF(cx, cy, size / 128.0f * 0.5f, angle, starTex_, TRUE);
	EndBlend();
}

void TitleScene::DrawDust(void)
{
	const float appear = Progress(frame_, T_FLASH, 60);
	if (appear <= 0.0f)
	{
		return;
	}
	for (const Dust& d : DUSTS)
	{
		const float tw = std::sin(frame_ * d.speed + d.phase);
		if (tw <= 0.0f)
		{
			continue;
		}
		DrawSparkle(static_cast<float>(d.x), static_cast<float>(d.y), d.size * 3.0f * tw, 0.0f,
			255, 200, 220, static_cast<int>(200 * tw * appear));
	}
}

void TitleScene::DrawParticles(const std::vector<Particle>& list)
{
	if (glowTex_ < 0)
	{
		return;
	}
	for (const Particle& p : list)
	{
		const float t = 1.0f - static_cast<float>(p.life) / p.maxLife;	// 0→1
		const float a = std::sin(t * PI);								// ふわっと出て ふわっと消える
		BeginAdd(static_cast<int>(220 * a), p.r, p.g, p.b);
		const float s = p.size * (1.0f - t * 0.5f) / 128.0f;
		DrawRotaGraphF(p.x, p.y, s, 0.0, glowTex_, TRUE);
	}
	EndBlend();
}

void TitleScene::DrawMonster(void)
{
	if (frame_ < T_FLASH)
	{
		return;
	}
	const View v = CalcView();
	const int mon = monster_[v.index];
	const int monWhite = monsterWhite_[v.index];
	if (mon < 0)
	{
		return;
	}
	const Theme& ta = THEMES[v.themeA];
	const Theme& tb = THEMES[v.themeB];
	const int mx = MON_CX + static_cast<int>(v.offsetX);

	const int t = frame_ - T_FLASH;
	// 光の中から ぐっと ひろがって 出てくる
	const float pop = EaseOut(Progress(frame_, T_FLASH, 30));
	const double scale = MON_SCALE * (0.75 + 0.25 * pop);
	// 登場後は ゆっくり 息をするように 上下（ドットなので 整数で）
	const int bob = (frame_ > T_WHITE_END) ? static_cast<int>(std::round(std::sin((frame_ - T_WHITE_END) * 0.04) * 4.0)) : 0;
	const int cy = MON_CY + bob;
	// 白い すがた → 本当の 色
	const float white = std::max(1.0f - Progress(frame_, T_FLASH + 15, T_WHITE_END - T_FLASH - 15), v.arriveWhite);
	const float colorIn = Progress(frame_, T_FLASH + 10, 60);

	// ---- うしろの オーラ（ずっと ゆっくり 脈うつ） ----
	if (glowTex_ >= 0)
	{
		const float pulse = 0.85f + 0.15f * std::sin(t * 0.05f);
		const float aura = Progress(frame_, T_FLASH, 40) * pulse;
		// オーラは その場に のこして 色だけ かわる
		BeginAdd(static_cast<int>(200 * aura), Mix(ta.aura[0], tb.aura[0], v.themeT), Mix(ta.aura[1], tb.aura[1], v.themeT), Mix(ta.aura[2], tb.aura[2], v.themeT));
		DrawRotaGraph(MON_CX, cy + 20, 5.5 * pulse, 0.0, glowTex_, TRUE);
		BeginAdd(static_cast<int>(110 * aura), Mix(ta.aura2[0], tb.aura2[0], v.themeT), Mix(ta.aura2[1], tb.aura2[1], v.themeT), Mix(ta.aura2[2], tb.aura2[2], v.themeT));
		DrawRotaGraph(MON_CX, cy + 60, 3.2, 0.0, glowTex_, TRUE);
		EndBlend();
	}

	// ---- 外がわの 光の ふち（白い すがたを すこし大きく、なめらかに 加算） ----
	if (monWhite >= 0)
	{
		const Theme& tm = THEMES[v.index];
		const float rim = 0.3f + 0.7f * white + 0.1f * std::sin(t * 0.07f);
		const double rims[] = { 1.04, 1.08, 1.13, 1.19 };
		for (int i = 0; i < 4; i++)
		{
			BeginAdd(static_cast<int>((60 - i * 10) * rim), tm.rim[0], tm.rim[1], tm.rim[2]);
			DrawRotaGraph(mx, cy, scale * rims[i], 0.0, monWhite, TRUE);
		}
		EndBlend();
	}

	const int prevMode = GetDrawMode();
	SetDrawMode(DX_DRAWMODE_NEAREST);	// ドット絵は くっきり

	// ---- 本体 ----
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * colorIn));
	DrawRotaGraph(mx, cy, scale, 0.0, mon, TRUE);
	EndBlend();

	// ---- 白く 光らせる（ブレンド） ----
	if (monWhite >= 0 && white > 0.0f)
	{
		BeginAdd(static_cast<int>(255 * white));
		DrawRotaGraph(mx, cy, scale, 0.0, monWhite, TRUE);
		EndBlend();
	}

	// ---- 光の帯が 左から右へ 走る（最初の1回＋そのあと ときどき） ----
	if (monWhite >= 0)
	{
		int sweepT = -1;
		if (frame_ >= T_SWEEP && frame_ < T_SWEEP + SWEEP_LEN)
		{
			sweepT = frame_ - T_SWEEP;
		}
		else if (v.sinceArrive >= 60 && v.sinceArrive < 60 + SWEEP_LEN)
		{
			sweepT = v.sinceArrive - 60;	// 入れかわって 少したったら
		}
		if (sweepT >= 0)
		{
			const float half = static_cast<float>(monW_) * static_cast<float>(scale) * 0.5f;
			const float x = MON_CX - half - 40.0f + (half * 2.0f + 80.0f) * EaseOut(static_cast<float>(sweepT) / SWEEP_LEN);
			const int widths[] = { 56, 28, 10 };
			const int alphas[] = { 50, 70, 120 };
			for (int i = 0; i < 3; i++)
			{
				SetDrawArea(static_cast<int>(x) - widths[i], 0, static_cast<int>(x) + widths[i], SH);
				BeginAdd(alphas[i]);
				DrawRotaGraph(mx, cy, scale, 0.0, monWhite, TRUE);
			}
			SetDrawArea(0, 0, SW, SH);
			EndBlend();
		}
	}

	SetDrawMode(prevMode);

	// ---- まわりで ときどき キラッ ----
	if (frame_ >= T_WHITE_END && v.offsetX == 0.0f)
	{
		for (const Twinkle& tw : MON_TWINKLES)
		{
			const float s = std::sin(frame_ * 0.035f + tw.phase);
			if (s <= 0.6f)
			{
				continue;
			}
			const float k = (s - 0.6f) / 0.4f;
			DrawSparkle(static_cast<float>(MON_CX + tw.dx), static_cast<float>(MON_CY + tw.dy),
				tw.size * 1.4f * k, frame_ * 0.01f, 255, 225, 235, static_cast<int>(255 * k));
		}
	}
}

void TitleScene::DrawGlint(void)
{
	// まっくらな 真ん中に 光の点 → すじが のびて きらり
	if (frame_ < T_GLINT || frame_ > T_FLASH + 20)
	{
		return;
	}
	float k = 0.0f;
	if (frame_ <= T_FLASH)
	{
		const float p = Progress(frame_, T_GLINT, T_FLASH - T_GLINT);
		k = p * p;
	}
	else
	{
		k = 1.0f - Progress(frame_, T_FLASH, 20);
	}

	// 横に のびる 光の すじ（レンズの 光の ように）
	if (glowTex_ >= 0)
	{
		const int len = static_cast<int>(40 + 700 * k);
		const int th = static_cast<int>(2 + 6 * k);
		BeginAdd(static_cast<int>(255 * Clamp01(k * 1.5f)), 255, 200, 230);
		DrawExtendGraph(GLINT_X - len, GLINT_Y - th, GLINT_X + len, GLINT_Y + th, glowTex_, TRUE);
		const int vlen = static_cast<int>(20 + 260 * k);
		DrawExtendGraph(GLINT_X - th, GLINT_Y - vlen, GLINT_X + th, GLINT_Y + vlen, glowTex_, TRUE);
		// 真ん中の まるい光
		BeginAdd(static_cast<int>(255 * Clamp01(k * 1.2f)), 255, 160, 200);
		DrawRotaGraph(GLINT_X, GLINT_Y, 0.3 + 2.5 * k, 0.0, glowTex_, TRUE);
		EndBlend();
	}
	// 大きな キラキラ（ゆっくり まわる）
	DrawSparkle(static_cast<float>(GLINT_X), static_cast<float>(GLINT_Y), 30.0f + 330.0f * k,
		frame_ * 0.02f, 255, 240, 250, static_cast<int>(255 * Clamp01(k * 1.3f)));
	// まばたきする 小さな光（はじまりの 合図）
	if (frame_ < T_GLINT + 30)
	{
		const float b = std::sin(Progress(frame_, T_GLINT, 30) * PI);
		DrawSparkle(static_cast<float>(GLINT_X), static_cast<float>(GLINT_Y), 90.0f * b, 0.0f, 255, 255, 255, static_cast<int>(255 * b));
	}
}

void TitleScene::DrawFlash(void)
{
	// T_FLASH の 少し前から 白く なり、ゆっくり 消える
	float a = 0.0f;
	if (frame_ >= T_FLASH - 6 && frame_ < T_FLASH)
	{
		a = Progress(frame_, T_FLASH - 6, 6);
	}
	else if (frame_ >= T_FLASH)
	{
		const float p = Progress(frame_, T_FLASH, FLASH_LEN);
		a = 1.0f - p;
		a = a * a;
	}
	if (a <= 0.0f)
	{
		return;
	}
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * a));
	DrawBox(0, 0, SW, SH, GetColor(255, 245, 250), TRUE);
	EndBlend();
}

void TitleScene::DrawTitleLogo(void)
{
	if (frame_ < T_TITLE || logo_ < 0)
	{
		return;
	}
	const float p = EaseOut(Progress(frame_, T_TITLE, TITLE_LEN));
	const int x = TITLE_X - static_cast<int>(80.0f * (1.0f - p));	// 左から すべりこむ
	const int y = TITLE_Y;
	const int cy = y + logoH_ / 2;

	// ---- ロゴの うしろの 光 ----
	if (glowTex_ >= 0)
	{
		const float pulse = 0.85f + 0.15f * std::sin(frame_ * 0.06f);
		BeginAdd(static_cast<int>(200 * p * pulse), 220, 40, 90);
		DrawExtendGraph(x - 80, cy - 160, x + logoW_ + 80, cy + 160, glowTex_, TRUE);
		EndBlend();
	}

	// ---- ロゴ（ドットが くずれないように 等倍・NEAREST） ----
	const int prevMode = GetDrawMode();
	SetDrawMode(DX_DRAWMODE_NEAREST);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * p));
	DrawGraph(x, y, logo_, TRUE);
	EndBlend();

	if (logoWhite_ >= 0)
	{
		// 出てきた しゅんかんは 白く 光っている
		const float shine = 1.0f - Progress(frame_, T_TITLE + 5, 35);
		if (shine > 0.0f)
		{
			BeginAdd(static_cast<int>(255 * shine * p));
			DrawGraph(x, y, logoWhite_, TRUE);
			EndBlend();
		}

		// 光の帯が ロゴの上を 走る（くりかえし）
		const int c = (frame_ - T_TITLE - 20) % TITLE_SWEEP_CYCLE;
		if (frame_ >= T_TITLE + 20 && c < 50)
		{
			const float sx = x - 40.0f + (logoW_ + 80.0f) * (static_cast<float>(c) / 50.0f);
			const int widths[] = { 40, 18, 6 };
			const int alphas[] = { 50, 80, 140 };
			for (int k = 0; k < 3; k++)
			{
				SetDrawArea(static_cast<int>(sx) - widths[k], 0, static_cast<int>(sx) + widths[k], SH);
				BeginAdd(alphas[k]);
				DrawGraph(x, y, logoWhite_, TRUE);
			}
			SetDrawArea(0, 0, SW, SH);
			EndBlend();
		}
	}
	SetDrawMode(prevMode);

	// ---- ロゴの まわりで じゅんばんに キラキラ ----
	if (p >= 1.0f)
	{
		struct Pt { int dx, dy; float big; };
		const Pt pts[] =
		{
			{  70,  55, 1.0f }, { 300,  40, 0.7f }, { 530,  70, 0.8f },	// 「まりもん」の 上
			{  40, 175, 0.6f }, { 600, 205, 0.7f },						// 板の 左右
			{ 690,  30, 0.6f },											// 右の 鳥の あたり
		};
		int i = 0;
		for (const Pt& pt : pts)
		{
			const float s = std::sin(frame_ * 0.07f - i * 1.1f);
			i++;
			if (s <= 0.2f)
			{
				continue;
			}
			const float k = (s - 0.2f) / 0.8f;
			DrawSparkle(static_cast<float>(x + pt.dx), static_cast<float>(y + pt.dy), 130.0f * pt.big * k,
				0.0f, 255, 235, 180, static_cast<int>(255 * k));
		}
	}
}

void TitleScene::DrawPushSpace(void)
{
	// 上の帯の 中に 表示（メニュー中は 操作の 説明）
	if (pushFont_ < 0 || frame_ < T_FLASH)
	{
		return;
	}
	if (state_ == State::PRESS)
	{
		const float in = Progress(stateFrame_, 0, 20);
		// ちかちか 点めつ
		const bool on = ((stateFrame_ / 32) % 2) == 0 || stateFrame_ < 32;
		if (!on)
		{
			return;
		}
		const int len = static_cast<int>(std::strlen(PUSH_TEXT));
		const int w = GetDrawStringWidthToHandle(PUSH_TEXT, len, pushFont_);
		const int h = GetFontSizeToHandle(pushFont_);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * in));
		DrawStringToHandle(SW / 2 - w / 2, PUSH_CY - h / 2, PUSH_TEXT, UiSkin::TEXT, pushFont_, UiSkin::EDGE);
		EndBlend();
	}
	else if (state_ == State::MENU && smallFont_ >= 0)
	{
		const int len = static_cast<int>(std::strlen(MENU_GUIDE));
		const int w = GetDrawStringWidthToHandle(MENU_GUIDE, len, smallFont_);
		const int h = GetFontSizeToHandle(smallFont_);
		DrawStringToHandle(SW / 2 - w / 2, PUSH_CY - h / 2, MENU_GUIDE, UiSkin::TEXT, smallFont_, UiSkin::EDGE);
	}
}

void TitleScene::DrawMenu(void)
{
	if (state_ != State::MENU)
	{
		return;
	}
	const char* items[] = { "はじめから", "つづきから" };
	const int font = pushFont_;
	const int fh = GetFontSizeToHandle(font);

	// 左がわの あいている ところ（レガルフレアと ロゴに かさならない）
	const float in = EaseOut(Progress(stateFrame_, 0, 10));
	const int x1 = 90;
	const int y1 = 190 + static_cast<int>(20.0f * (1.0f - in));
	const int x2 = 470;
	const int y2 = y1 + 190;
	UiSkin::DrawWindow(x1, y1, x2, y2, true);

	const int tx = x1 + 90;
	const int ty = y1 + 46;
	const int lineH = 64;
	for (int i = 0; i < static_cast<int>(Menu::MAX); i++)
	{
		const bool selected = (i == cursor_);
		const int ly = ty + i * lineH;
		if (selected)
		{
			UiSkin::DrawSelect(x1 + 24, ly - 10, x2 - 24, ly + fh + 10);
			UiSkin::DrawCursor(tx - 40, ly + (fh - 24) / 2);
		}
		DrawStringToHandle(tx, ly, items[i], selected ? UiSkin::GOLD : UiSkin::TEXT, font, UiSkin::EDGE);
	}
}

void TitleScene::Release(void)
{
	for (int i = 0; i < MON_COUNT; i++)
	{
		if (monster_[i] >= 0) { DeleteGraph(monster_[i]); monster_[i] = -1; }
		if (monsterWhite_[i] >= 0) { DeleteGraph(monsterWhite_[i]); monsterWhite_[i] = -1; }
	}
	if (glowTex_ >= 0) { DeleteGraph(glowTex_); glowTex_ = -1; }
	if (starTex_ >= 0) { DeleteGraph(starTex_); starTex_ = -1; }
	if (logo_ >= 0) { DeleteGraph(logo_); logo_ = -1; }
	if (logoWhite_ >= 0) { DeleteGraph(logoWhite_); logoWhite_ = -1; }
	if (pushFont_ >= 0) { DeleteFontToHandle(pushFont_); pushFont_ = -1; }
	if (smallFont_ >= 0) { DeleteFontToHandle(smallFont_); smallFont_ = -1; }
	particles_.clear();
	groundFlames_.clear();
	created_ = false;
}