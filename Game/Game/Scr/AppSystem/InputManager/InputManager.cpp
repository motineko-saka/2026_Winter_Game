#include <algorithm>
#include <DxLib.h>
#include "InputManager.h"

InputManager* InputManager::instance_ = nullptr;

namespace
{
	// ============================================================
	// Xbox パッドのボタン割り当て（ボタン → キーボードのキー）
	// ここを書きかえれば、ボタンの役割を変えられます。
	// ※割り当てるキーは、下の Init で Add() しておくこと（Add していないキーは判定されない）
	// ============================================================
	struct PadBind
	{
		int button;		// XINPUT_BUTTON_～
		int key;		// KEY_INPUT_～
	};

	const PadBind PAD_BINDS[] =
	{
		// 十字キー（左スティックは UpdatePadKeys の中で同じキーにしている）
		{ XINPUT_BUTTON_DPAD_UP,		KEY_INPUT_UP },
		{ XINPUT_BUTTON_DPAD_DOWN,		KEY_INPUT_DOWN },
		{ XINPUT_BUTTON_DPAD_LEFT,		KEY_INPUT_LEFT },
		{ XINPUT_BUTTON_DPAD_RIGHT,		KEY_INPUT_RIGHT },

		{ XINPUT_BUTTON_A,				KEY_INPUT_RETURN },	// A：けってい・はなしかける・会話を すすめる
		{ XINPUT_BUTTON_B,				KEY_INPUT_BACK },	// B：キャンセル・もどる（名前入力では 1文字けす）
		{ XINPUT_BUTTON_B,				KEY_INPUT_LSHIFT },	// B（おしながら移動）：はしる
		{ XINPUT_BUTTON_X,				KEY_INPUT_LSHIFT },	// X（おしながら移動）：はしる
		{ XINPUT_BUTTON_Y,				KEY_INPUT_M },		// Y：マップ（そらをとぶ）を ひらく・とじる
		{ XINPUT_BUTTON_Y,				KEY_INPUT_DELETE },	// Y：セーブ画面で セーブデータを けす
		{ XINPUT_BUTTON_START,			KEY_INPUT_ESCAPE },	// メニュー：メニューを ひらく・とじる／タイトルで おわる
		{ XINPUT_BUTTON_BACK,			KEY_INPUT_L },		// ビュー：会話の ログ
		{ XINPUT_BUTTON_LEFT_SHOULDER,	KEY_INPUT_Q },		// LB：ページ・ボックスの きりかえ
		{ XINPUT_BUTTON_RIGHT_SHOULDER,	KEY_INPUT_E },		// RB：ページ・ボックスの きりかえ
	};

	// トリガー（0～255）
	const int TRIGGER_ON = 128;					// これ以上 押しこんだら「押している」
	const int LT_KEY = KEY_INPUT_F;				// LT：会話の オート（Novel.hpp で F を オート に使っている）
	const int RT_KEY = KEY_INPUT_LCONTROL;		// RT（おしっぱなし）：会話の スキップ

	// 左スティック（-32768～32767）。これより たおしたら 十字キーと同じ
	const int STICK_DEAD_ZONE = 16000;

	// 押しっぱなしの くりかえし（IsTrgRepeat）。60fps で 約0.4秒 待ってから 1秒に 15回
	const int REPEAT_WAIT = 24;		// くりかえしが 始まるまでの フレーム数
	const int REPEAT_STEP = 4;		// くりかえしの 間隔（フレーム）

	// 調べるパッド（つながっている Xbox パッドなら どれでも操作できる）
	const int PAD_INPUTS[] = { DX_INPUT_PAD1, DX_INPUT_PAD2, DX_INPUT_PAD3, DX_INPUT_PAD4 };
}

void InputManager::Init(void)
{
	// ゲームで使用したいキーを、
	// 事前にここで登録しておいてください
	Add(KEY_INPUT_0);
	Add(KEY_INPUT_1);
	Add(KEY_INPUT_2);
	Add(KEY_INPUT_3);
	Add(KEY_INPUT_4);
	Add(KEY_INPUT_5);
	Add(KEY_INPUT_6);
	Add(KEY_INPUT_7);
	Add(KEY_INPUT_8);
	Add(KEY_INPUT_8);
	Add(KEY_INPUT_9);

	Add(KEY_INPUT_RETURN);
	Add(KEY_INPUT_SPACE);

	Add(KEY_INPUT_W);
	Add(KEY_INPUT_A);
	Add(KEY_INPUT_S);
	Add(KEY_INPUT_D);

	Add(KEY_INPUT_UP);
	Add(KEY_INPUT_DOWN);
	Add(KEY_INPUT_LEFT);
	Add(KEY_INPUT_RIGHT);

	Add(KEY_INPUT_Q);
	Add(KEY_INPUT_E);
	Add(KEY_INPUT_R);
	Add(KEY_INPUT_F);
	Add(KEY_INPUT_Z);
	Add(KEY_INPUT_X);
	Add(KEY_INPUT_M);
	Add(KEY_INPUT_B);		// フィールド：バッグ
	Add(KEY_INPUT_N);		// フィールド：てもち（モンスター）
	Add(KEY_INPUT_C);		// フィールド：ボックス
	Add(KEY_INPUT_V);		// フィールド：ずかん
	Add(KEY_INPUT_L);		// 会話のログ（パッドのビュー）／マップのデバッグ
	Add(KEY_INPUT_P);		// メニューのデバッグ（ふしぎなアメ）

	Add(KEY_INPUT_ESCAPE);
	Add(KEY_INPUT_TAB);
	Add(KEY_INPUT_LSHIFT);
	Add(KEY_INPUT_LCONTROL);
	Add(KEY_INPUT_RCONTROL);	// 会話のスキップ
	Add(KEY_INPUT_BACK);
	Add(KEY_INPUT_DELETE);

	Add(KEY_INPUT_F1);		// デバッグ：ロザリオを全部もらう
	Add(KEY_INPUT_F2);		// デバッグ：どこでも はいれる モード
	Add(KEY_INPUT_F4);		// デバッグ：ばしょ いちらん
	Add(KEY_INPUT_F5);		// デバッグ：モンスター へんしゅう
	Add(KEY_INPUT_F6);		// デバッグ：どうぐ へんしゅう
	Add(KEY_INPUT_F7);		// デバッグ：ものがたり

	InputManager::MouseInfo info;

	// 左クリック
	info = InputManager::MouseInfo();
	info.key = MOUSE_INPUT_LEFT;
	info.keyOld = false;
	info.keyNew = false;
	info.keyTrgDown = false;
	info.keyTrgUp = false;
	mouseInfos_.emplace(info.key, info);

	// 右クリック
	info = InputManager::MouseInfo();
	info.key = MOUSE_INPUT_RIGHT;
	info.keyOld = false;
	info.keyNew = false;
	info.keyTrgDown = false;
	info.keyTrgUp = false;
	mouseInfos_.emplace(info.key, info);
}

void InputManager::Update(void)
{
	// Xbox パッドの入力を、キーボードのキーに置きかえて読む
	UpdatePadKeys();

	// キーボード検知（パッドで押されているキーも「押している」にする）
	for (auto& p : keyInfos_)
	{
		p.second.keyOld = p.second.keyNew;
		p.second.keyNew = (CheckHitKey(p.second.key) != 0) || (padKeys_.count(p.second.key) > 0);
		p.second.keyTrgDown = p.second.keyNew && !p.second.keyOld;
		p.second.keyTrgUp = !p.second.keyNew && p.second.keyOld;
		p.second.holdFrames = p.second.keyNew ? p.second.holdFrames + 1 : 0;
	}

	// マウス検知
	mouseInput_ = GetMouseInput();

	// int 型で取得
	int x, y;
	GetMousePoint(&x, &y);  

	mousePos_.x = x;
	mousePos_.y = y;
	
	for (auto& p : mouseInfos_)
	{
		p.second.keyOld = p.second.keyNew;
		p.second.keyNew = mouseInput_ == p.second.key;
		p.second.keyTrgDown = p.second.keyNew && !p.second.keyOld;
		p.second.keyTrgUp = !p.second.keyNew && p.second.keyOld;
	}

	// パッド情報
	SetJPadInState(JOYPAD_NO::KEY_PAD1);
	SetJPadInState(JOYPAD_NO::PAD1);
	SetJPadInState(JOYPAD_NO::PAD2);
	SetJPadInState(JOYPAD_NO::PAD3);
	SetJPadInState(JOYPAD_NO::PAD4);
}

void InputManager::Add(int key)
{
	InputManager::Info info = InputManager::Info();
	info.key = key;
	info.keyOld = false;
	info.keyNew = false;
	info.keyTrgDown = false;
	info.keyTrgUp = false;
	info.holdFrames = 0;
	keyInfos_.emplace(key, info);
}

void InputManager::Clear(void)
{
	keyInfos_.clear();
}

// WASD と矢印キー、決定（エンター・スペース・Z）、キャンセル（BackSpace・X）は、どのシーンでも同じキーとして扱う
// （例：IsTrgDown(KEY_INPUT_UP) は W を押しても、IsTrgDown(KEY_INPUT_RETURN) は Z を押しても true になる）
const int* InputManager::GetSameKeys(int key, int& count)
{
	static const int UP_KEYS[] = { KEY_INPUT_UP, KEY_INPUT_W };
	static const int DOWN_KEYS[] = { KEY_INPUT_DOWN, KEY_INPUT_S };
	static const int LEFT_KEYS[] = { KEY_INPUT_LEFT, KEY_INPUT_A };
	static const int RIGHT_KEYS[] = { KEY_INPUT_RIGHT, KEY_INPUT_D };
	static const int DECIDE_KEYS[] = { KEY_INPUT_RETURN, KEY_INPUT_SPACE, KEY_INPUT_Z };
	static const int CANCEL_KEYS[] = { KEY_INPUT_BACK, KEY_INPUT_X };

	count = 2;
	switch (key)
	{
	case KEY_INPUT_UP:		case KEY_INPUT_W:		return UP_KEYS;
	case KEY_INPUT_DOWN:	case KEY_INPUT_S:		return DOWN_KEYS;
	case KEY_INPUT_LEFT:	case KEY_INPUT_A:		return LEFT_KEYS;
	case KEY_INPUT_RIGHT:	case KEY_INPUT_D:		return RIGHT_KEYS;
	case KEY_INPUT_RETURN:	case KEY_INPUT_SPACE:	case KEY_INPUT_Z:
		count = 3;
		return DECIDE_KEYS;
	case KEY_INPUT_BACK:	case KEY_INPUT_X:		return CANCEL_KEYS;
	default:
		count = 0;
		return nullptr;
	}
}

bool InputManager::IsAnyNew(int key) const
{
	int count = 0;
	const int* keys = GetSameKeys(key, count);
	if (keys == nullptr)
	{
		return Find(key).keyNew;
	}
	for (int i = 0; i < count; i++)
	{
		if (Find(keys[i]).keyNew)
		{
			return true;
		}
	}
	return false;
}

bool InputManager::IsAnyOld(int key) const
{
	int count = 0;
	const int* keys = GetSameKeys(key, count);
	if (keys == nullptr)
	{
		return Find(key).keyOld;
	}
	for (int i = 0; i < count; i++)
	{
		if (Find(keys[i]).keyOld)
		{
			return true;
		}
	}
	return false;
}

bool InputManager::IsRawNew(int key) const
{
	return Find(key).keyNew;
}

void InputManager::UpdatePadKeys(void)
{
	padKeys_.clear();
	padConnected_ = false;

	for (int pad : PAD_INPUTS)
	{
		XINPUT_STATE x;
		if (GetJoypadXInputState(pad, &x) != 0)
		{
			continue;	// つながっていない、または XInput（Xbox）のパッドではない
		}
		padConnected_ = true;

		// ボタン
		for (const PadBind& b : PAD_BINDS)
		{
			if (x.Buttons[b.button] != 0)
			{
				padKeys_.insert(b.key);
			}
		}

		// 左スティック（上が プラス）
		if (x.ThumbLY > STICK_DEAD_ZONE)	{ padKeys_.insert(KEY_INPUT_UP); }
		if (x.ThumbLY < -STICK_DEAD_ZONE)	{ padKeys_.insert(KEY_INPUT_DOWN); }
		if (x.ThumbLX < -STICK_DEAD_ZONE)	{ padKeys_.insert(KEY_INPUT_LEFT); }
		if (x.ThumbLX > STICK_DEAD_ZONE)	{ padKeys_.insert(KEY_INPUT_RIGHT); }

		// トリガー
		if (x.LeftTrigger >= TRIGGER_ON)	{ padKeys_.insert(LT_KEY); }
		if (x.RightTrigger >= TRIGGER_ON)	{ padKeys_.insert(RT_KEY); }
	}
}

bool InputManager::IsNew(int key) const
{
	return IsAnyNew(key);
}

bool InputManager::IsTrgDown(int key) const
{
	// 組のどれも押されていなかった状態から、どれかが押されたときだけ true
	// （W と ↑ を同時に押しても2回分にはならない）
	return IsAnyNew(key) && !IsAnyOld(key);
}

bool InputManager::IsTrgUp(int key) const
{
	return !IsAnyNew(key) && IsAnyOld(key);
}

bool InputManager::IsTrgRepeat(int key) const
{
	if (IsTrgDown(key))
	{
		return true;
	}

	// 組の中で いちばん 長く 押されている キーで 数える
	int hold = 0;
	int count = 0;
	const int* keys = GetSameKeys(key, count);
	if (keys == nullptr)
	{
		hold = Find(key).holdFrames;
	}
	for (int i = 0; i < count; i++)
	{
		hold = (std::max)(hold, Find(keys[i]).holdFrames);
	}
	return hold >= REPEAT_WAIT && (hold - REPEAT_WAIT) % REPEAT_STEP == 0;
}

Vector2 InputManager::GetMousePos(void) const
{
	return mousePos_;
}

int InputManager::GetMouse(void) const
{
	return mouseInput_;
}

bool InputManager::IsClickMouseLeft(void) const
{
	return mouseInput_ == MOUSE_INPUT_LEFT;
}

bool InputManager::IsClickMouseRight(void) const
{
	return mouseInput_ == MOUSE_INPUT_RIGHT;
}

bool InputManager::IsTrgMouseLeft(void) const
{
	return FindMouse(MOUSE_INPUT_LEFT).keyTrgDown;
}

bool InputManager::IsTrgMouseRight(void) const
{
	return FindMouse(MOUSE_INPUT_RIGHT).keyTrgDown;
}

InputManager::InputManager(void)
{
	mouseInput_ = -1;
}

InputManager::InputManager(const InputManager& manager)
{
}

InputManager::~InputManager(void)
{
}

const InputManager::Info& InputManager::Find(int key) const
{
	auto it = keyInfos_.find(key);
	if (it != keyInfos_.end())
	{
		return it->second;
	}

	return infoEmpty_;
}

const InputManager::MouseInfo& InputManager::FindMouse(int key) const
{
	auto it = mouseInfos_.find(key);
	if (it != mouseInfos_.end())
	{
		return it->second;
	}

	return mouseInfoEmpty_;
}

InputManager::JOYPAD_TYPE InputManager::GetJPadType(JOYPAD_NO no)
{
	return static_cast<InputManager::JOYPAD_TYPE>(GetJoypadType(static_cast<int>(no)));
}

DINPUT_JOYSTATE InputManager::GetJPadDInputState(JOYPAD_NO no)
{
	// コントローラ情報
	GetJoypadDirectInputState(static_cast<int>(no), &joyDInState_);
	return joyDInState_;
}

XINPUT_STATE InputManager::GetJPadXInputState(JOYPAD_NO no)
{
	// コントローラ情報
	GetJoypadXInputState(static_cast<int>(no), &joyXInState_);
	return joyXInState_;
}

void InputManager::SetJPadInState(JOYPAD_NO jpNo)
{
	int no = static_cast<int>(jpNo);
	auto stateNew = GetJPadInputState(jpNo);
	auto& stateNow = padInfos_[no];

	int max = static_cast<int>(JOYPAD_BTN::MAX);
	for (int i = 0; i < max; i++)
	{
		stateNow.ButtonsOld[i] = stateNow.ButtonsNew[i];
		stateNow.ButtonsNew[i] = stateNew.ButtonsNew[i];

		stateNow.IsOld[i] = stateNow.IsNew[i];
		//stateNow.IsNew[i] = stateNow.ButtonsNew[i] == 128 || stateNow.ButtonsNew[i] == 255;
		stateNow.IsNew[i] = stateNow.ButtonsNew[i] > 0;

		stateNow.IsTrgDown[i] = stateNow.IsNew[i] && !stateNow.IsOld[i];
		stateNow.IsTrgUp[i] = !stateNow.IsNew[i] && stateNow.IsOld[i];

		stateNow.AKeyLX = stateNew.AKeyLX;
		stateNow.AKeyLY = stateNew.AKeyLY;
		stateNow.AKeyRX = stateNew.AKeyRX;
		stateNow.AKeyRY = stateNew.AKeyRY;
	}
}

InputManager::JOYPAD_IN_STATE InputManager::GetJPadInputState(JOYPAD_NO no)
{
	JOYPAD_IN_STATE ret = JOYPAD_IN_STATE();

	auto type = GetJPadType(no);

	switch (type)
	{
	case InputManager::JOYPAD_TYPE::XBOX_ONE:
	{
		auto d = GetJPadDInputState(no);
		auto x = GetJPadXInputState(no);

		int idx;

		//   Y
		// X   B
		//   A

		idx = static_cast<int>(JOYPAD_BTN::TOP);
		ret.ButtonsNew[idx] = d.Buttons[3];// Y

		idx = static_cast<int>(JOYPAD_BTN::LEFT);
		ret.ButtonsNew[idx] = d.Buttons[2];// X

		idx = static_cast<int>(JOYPAD_BTN::RIGHT);
		ret.ButtonsNew[idx] = d.Buttons[1];// B

		idx = static_cast<int>(JOYPAD_BTN::DOWN);
		ret.ButtonsNew[idx] = d.Buttons[0];// A

		idx = static_cast<int>(JOYPAD_BTN::R_TRIGGER);
		ret.ButtonsNew[idx] = x.RightTrigger;// R_TRIGGER

		idx = static_cast<int>(JOYPAD_BTN::L_TRIGGER);
		ret.ButtonsNew[idx] = x.LeftTrigger; // L_TRIGGER

		// 左スティック
		ret.AKeyLX = d.X;
		ret.AKeyLY = d.Y;

		// 右スティック
		ret.AKeyRX = d.Rx;
		ret.AKeyRY = d.Ry;

	}
	break;
	case InputManager::JOYPAD_TYPE::DUAL_SENSE:
	{

		auto d = GetJPadDInputState(no);
		int idx;

		//   △
		// □  〇
		//   ×

		idx = static_cast<int>(JOYPAD_BTN::TOP);
		ret.ButtonsNew[idx] = d.Buttons[3];// △

		idx = static_cast<int>(JOYPAD_BTN::LEFT);
		ret.ButtonsNew[idx] = d.Buttons[0];// □

		idx = static_cast<int>(JOYPAD_BTN::RIGHT);
		ret.ButtonsNew[idx] = d.Buttons[2];// 〇

		idx = static_cast<int>(JOYPAD_BTN::DOWN);
		ret.ButtonsNew[idx] = d.Buttons[1];// ×

		// 左スティック
		ret.AKeyLX = d.X;
		ret.AKeyLY = d.Y;

		// 右スティック
		ret.AKeyRX = d.Z;
		ret.AKeyRY = d.Rz;
	}
	break;
	case InputManager::JOYPAD_TYPE::OTHER:
	case InputManager::JOYPAD_TYPE::XBOX_360:
	case InputManager::JOYPAD_TYPE::DUAL_SHOCK_4:
	case InputManager::JOYPAD_TYPE::SWITCH_JOY_CON_L:
	case InputManager::JOYPAD_TYPE::SWITCH_JOY_CON_R:
	case InputManager::JOYPAD_TYPE::SWITCH_PRO_CTRL:
	case InputManager::JOYPAD_TYPE::MAX:
		break;
	}

	return ret;
}

bool InputManager::IsPadBtnNew(JOYPAD_NO no, JOYPAD_BTN btn) const
{
	return padInfos_[static_cast<int>(no)].IsNew[static_cast<int>(btn)];
}

bool InputManager::IsPadBtnTrgDown(JOYPAD_NO no, JOYPAD_BTN btn) const
{
	return padInfos_[static_cast<int>(no)].IsTrgDown[static_cast<int>(btn)];
}

bool InputManager::IsPadBtnTrgUp(JOYPAD_NO no, JOYPAD_BTN btn) const
{
	return padInfos_[static_cast<int>(no)].IsTrgUp[static_cast<int>(btn)];
}


