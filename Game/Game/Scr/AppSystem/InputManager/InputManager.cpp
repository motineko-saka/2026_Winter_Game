#include <DxLib.h>
#include "InputManager.h"

InputManager* InputManager::instance_ = nullptr;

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
	Add(KEY_INPUT_B);
	Add(KEY_INPUT_N);
	Add(KEY_INPUT_P);
	Add(KEY_INPUT_L);

	Add(KEY_INPUT_ESCAPE);
	Add(KEY_INPUT_TAB);
	Add(KEY_INPUT_LSHIFT);
	Add(KEY_INPUT_LCONTROL);
	Add(KEY_INPUT_BACK);
	Add(KEY_INPUT_DELETE);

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
	// キーボード検知
	for (auto& p : keyInfos_)
	{
		p.second.keyOld = p.second.keyNew;
		p.second.keyNew = CheckHitKey(p.second.key);
		p.second.keyTrgDown = p.second.keyNew && !p.second.keyOld;
		p.second.keyTrgUp = !p.second.keyNew && p.second.keyOld;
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
	keyInfos_.emplace(key, info);
}

void InputManager::Clear(void)
{
	keyInfos_.clear();
}

// WASD と矢印キー、スペースとエンターは、どのシーンでも同じキーとして扱う
// （例：IsTrgDown(KEY_INPUT_UP) は W を押しても true になる）
const int* InputManager::GetSameKeys(int key, int& count)
{
	static const int UP_KEYS[] = { KEY_INPUT_UP, KEY_INPUT_W };
	static const int DOWN_KEYS[] = { KEY_INPUT_DOWN, KEY_INPUT_S };
	static const int LEFT_KEYS[] = { KEY_INPUT_LEFT, KEY_INPUT_A };
	static const int RIGHT_KEYS[] = { KEY_INPUT_RIGHT, KEY_INPUT_D };
	static const int DECIDE_KEYS[] = { KEY_INPUT_RETURN, KEY_INPUT_SPACE };

	count = 2;
	switch (key)
	{
	case KEY_INPUT_UP:		case KEY_INPUT_W:		return UP_KEYS;
	case KEY_INPUT_DOWN:	case KEY_INPUT_S:		return DOWN_KEYS;
	case KEY_INPUT_LEFT:	case KEY_INPUT_A:		return LEFT_KEYS;
	case KEY_INPUT_RIGHT:	case KEY_INPUT_D:		return RIGHT_KEYS;
	case KEY_INPUT_RETURN:	case KEY_INPUT_SPACE:	return DECIDE_KEYS;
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


