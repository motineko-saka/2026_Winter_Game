#include "GameEndScene.h"

#include <DxLib.h>
#include <cstring>

#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../../AppSystem/Audio/AudioManager.h"

#include "../SceneManager.h"
#include "../../UI/UiSkin.h"

GameEndScene::GameEndScene(void)
{
}

GameEndScene::~GameEndScene(void)
{
}

void GameEndScene::Init(void)
{
	selectGameEnd_ = false;
}

void GameEndScene::Load(void)
{
}

void GameEndScene::LoadEnd(void)
{
}

void GameEndScene::Update(void)
{
	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_ESCAPE)
		|| InputManager::GetInstance()->IsTrgDown(KEY_INPUT_BACK))	// BackSpace（パッドの B）でも とじる
	{
		// 自分自身を消す
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
		SceneManager::GetInstance()->PopScene();
		return;
	}

	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_LEFT))
	{
		selectGameEnd_ = true;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}
	else if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_RIGHT))
	{
		selectGameEnd_ = false;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}

	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_RETURN))
	{
		AudioManager::GetInstance()->PlaySE(selectGameEnd_ ? SoundID::SE_DECIDE : SoundID::SE_CANCEL);
		if (selectGameEnd_) SceneManager::GetInstance()->GameEnd();
		else SceneManager::GetInstance()->PopScene();
	}
}

void GameEndScene::Draw(void)
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 127);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	const int cx = Application::SCREEN_SIZE_X / 2;
	const int cy = Application::SCREEN_SIZE_Y / 2;
	UiSkin::DrawWindow(cx - 200, cy - 90, cx + 200, cy + 90);

	const char* question = "ゲームを終了しますか？";
	const int qw = GetDrawStringWidth(question, static_cast<int>(strlen(question)));
	DrawString(cx - qw / 2, cy - 44, question, UiSkin::TEXT);

	// はい／いいえ（えらんでいる 方に 帯と カーソル）
	const int yesX = cx - 110;
	const int noX = cx + 40;
	const int y = cy + 14;
	const int selX = selectGameEnd_ ? yesX : noX;
	UiSkin::DrawSelectRow(selX - 10, y, selX + 90);
	UiSkin::DrawCursor(selX - 26, y);
	DrawString(yesX, y, "はい", selectGameEnd_ ? UiSkin::GOLD : UiSkin::TEXT_SUB);
	DrawString(noX, y, "いいえ", selectGameEnd_ ? UiSkin::TEXT_SUB : UiSkin::GOLD);
}

void GameEndScene::Release(void)
{
}
