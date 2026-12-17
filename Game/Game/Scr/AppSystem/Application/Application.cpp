#include "../Audio/AudioManager.h"
#include "../Config/GameConfig.h"
#include "Application.h"

#include <DxLib.h>

#include "../FpsControl/FpsControl.h"
#include "../../Common/DebugView.h"
#include "../InputManager/InputManager.h"
#include "../Camera/Camera2D.h"
#include "../../GameSystem/Scene/SceneManager.h"
#include "../../GameSystem/Tools/DataChecker.h"
#include "../../GameSystem/UI/UiSkin.h"

Application* Application::instance_ = nullptr;

const std::string Application::PATH_IMAGE = "Image/";
const std::string Application::PATH_DATA = "Data/";
const std::string Application::PATH_MAP_DATA = PATH_DATA + "GameAsset/GameScene/Map/Map.csv";
const std::string Application::PATH_IMG_PLAYER1 = PATH_DATA + "GameAsset/GameScene/Image/P1/";
const std::string Application::PATH_IMG_PLAYER2 = PATH_IMAGE + "GameAsset/GameScene/Image/P2/";

// コンストラクタ
Application::Application(void)
{
	isInitFail_ = false;
	isReleaseFail_ = false;
	fps_ = nullptr;
}

// デストラクタ
Application::~Application(void)
{
}

// 初期化
void Application::Init(void)
{
	// アプリケーションの初期設定
	SetWindowText("まりもん～まりあ様と不思議なモンスター～");

	// ウィンドウ関連
	SetGraphMode(SCREEN_SIZE_X, SCREEN_SIZE_Y, 32);	// サイズ変更
	ChangeWindowMode(false);	// false = フルスクリーン

	// DxLibの初期化
	SetUseDirect3DVersion(DX_DIRECT3D_11);
	isInitFail_ = false;
	if (DxLib_Init() == -1)
	{
		// 初期化失敗
		isInitFail_ = true;
		return;
	}

	// 描画先画面を裏にする
	SetDrawScreen(DX_SCREEN_BACK);

	// 背景色を白に設定
	SetBackgroundColor(0, 255, 255);

	// UI スキン（フォントと まど・カーソルなどの 画像）
	UiSkin::Init();

	// キー制御初期化
	SetUseDirectInputFlag(true);
	InputManager::CreateInstance();
	InputManager::GetInstance()->Init();

	// Camera2D のシングルトンを生成
	Camera2D::CreateInstance();

	// サウンド（鳴らす音は SoundTable、音量などの設定は Data/Save/config.csv）
	AudioManager::CreateInstance();
	AudioManager::GetInstance()->Init();
	GameConfig::GetInstance().Load();
	AudioManager::GetInstance()->LoadSceneSound(LoadScene::SYSTEM);	// どこでも鳴る音は先に読み込んでおく

	// データチェック（Debug ビルドだけ。CSV や 台本の まちがいを DataCheck.txt に 書き出す）
	DataChecker::RunAtStartup();

	// シーン管理初期化
	SceneManager::CreateInstance();
	SceneManager::GetInstance()->Init();

	// FPS初期化
	fps_ = new FpsControl;
	fps_->Init();
}

// ゲームループ
void Application::Run(void)
{
	// ゲームループ
	while (ProcessMessage() == 0)
	{
		// シーンがゲーム終了を選んだ
		if (SceneManager::GetInstance()->GetGameEnd()) return;

		// フレームレート更新
		// 1/60秒経過していないなら再ループさせる
		if (!fps_->UpdateFrameRate()) continue;

		// 画面を初期化
		ClearDrawScreen();

		InputManager::GetInstance()->Update();	// 入力制御更新
		SceneManager::GetInstance()->Update();	// シーン管理更新
		AudioManager::GetInstance()->Update();	// BGMの フェード
		DebugView::Update();					// デバッグ表示の 出し入れ（Debug ビルドの F3）
		SceneManager::GetInstance()->Draw();	// シーン管理描画

		fps_->CalcFrameRate();	// フレームレート計算
		fps_->DrawFrameRate();	// フレームレート描画

		ScreenFlip();
	}
}

// 解放
void Application::Release(void)
{
	// 入力制御削除
	InputManager::GetInstance()->DeleteInstance();

	// Camera2D を破棄
	Camera2D::DeleteInstance();

	// シーン管理解放・削除
	SceneManager::GetInstance()->Release();
	SceneManager::GetInstance()->DeleteInstance();

	// フレームレート解放
	delete fps_;

	// UI スキン解放（DxLib_End より前に）
	UiSkin::Release();

	// サウンド解放（DxLib_End より前に）
	AudioManager::GetInstance()->DeleteAll();
	AudioManager::DeleteInstance();

	// DxLib終了
	if (DxLib_End() == -1)
	{
		isReleaseFail_ = true;
	}
}
