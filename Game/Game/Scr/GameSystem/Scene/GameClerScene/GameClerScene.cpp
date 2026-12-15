#include "GameClerScene.h"
#include "../../../AppSystem/Audio/AudioManager.h"
#include <cstring>
#include <memory>
#include <DxLib.h>
#include "../SceneManager.h"
#include "../TitleScene/TitleScene.h"
#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../UI/UiSkin.h"

namespace
{
	const int FADE_FRAMES = 60;		// 暗いところから明るくなるまで

	// 文字を画面の中央に、倍率つきで描く
	void DrawCenteredText(int y, int color, double scale, const char* text)
	{
		const int w = GetDrawStringWidth(text, static_cast<int>(std::strlen(text)));
		const int x = (Application::SCREEN_SIZE_X - static_cast<int>(w * scale)) / 2;
		DrawExtendString(x, y, scale, scale, text, color);
	}
}

GameClearScene::GameClearScene(void)
{
}

GameClearScene::~GameClearScene(void)
{
}

void GameClearScene::Init(void)
{
	timer_ = 0;

	// サウンド：クリアの音を読み込む（PushScene で積まれるので Init で読む）
	AudioManager::GetInstance()->LoadSceneSound(LoadScene::GAME_CLEAR);
}

void GameClearScene::Load(void)
{
}

void GameClearScene::LoadEnd(void)
{
}

void GameClearScene::Update(void)
{
	AudioManager::GetInstance()->PlayBGM(SoundID::BGM_CLEAR);

	// エンディングが おわって さいしょの 1回だけ：クリアデータを セーブする
	if (onClear_)
	{
		const std::function<bool(void)> save = std::move(onClear_);
		onClear_ = nullptr;
		saveText_ = save() ? "クリアデータを セーブしました" : "セーブに しっぱいしました…";
	}

	timer_++;

	// 文字が出きってから、Enterで次へ
	if (timer_ >= FADE_FRAMES && InputManager::GetInstance()->IsTrgDown(KEY_INPUT_RETURN))
	{
		// 積まれているシーン（GameScene など）をすべて解放して、タイトルへ戻る
		SceneManager::GetInstance()->ChangeSceneAll(std::make_shared<TitleScene>());
	}
}

void GameClearScene::Draw(void)
{
	// 背景（真っ暗）
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, GetColor(0, 0, 0), true);
	{
		// 背景も ゆっくり 出す
		const int bgAlpha = (timer_ >= FADE_FRAMES) ? 255 : 255 * timer_ / FADE_FRAMES;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, bgAlpha);
		UiSkin::DrawMenuBackground();
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	// 文字は少しずつ明るく出す
	const int alpha = (timer_ >= FADE_FRAMES) ? 255 : 255 * timer_ / FADE_FRAMES;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);

	const int cy = Application::SCREEN_SIZE_Y / 2;
	UiSkin::DrawGameClear(Application::SCREEN_SIZE_X / 2, cy - 60);		// 金の ロゴ
	DrawCenteredText(cy + 90, UiSkin::TEXT, 1.5, "あそんでくれて ありがとう！");
	DrawCenteredText(cy + 150, UiSkin::TEXT_SUB, 1.0, "(α版)");
	if (!saveText_.empty())
	{
		DrawCenteredText(cy + 190, UiSkin::TEXT, 1.0, saveText_.c_str());
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void GameClearScene::Release(void)
{
}