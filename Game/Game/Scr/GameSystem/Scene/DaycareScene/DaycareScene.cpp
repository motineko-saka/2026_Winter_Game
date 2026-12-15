#include "DaycareScene.h"
#include <algorithm>
#include <DxLib.h>
#include "../SceneManager.h"
#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/Audio/AudioManager.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../Object/Monster/MonsterData.h"
#include "../../Object/Monster/MonsterParty.h"
#include "../../Object/Monster/MonsterDaycare.h"
#include "../../UI/UiSkin.h"

namespace
{
	const unsigned int BLACK = 0x000000;
	const int BASE_W = 640;
	const int BASE_H = 480;
	const int ROW_H = 48;

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
	}

	bool WithSe(bool pressed, SoundID se)
	{
		if (pressed)
		{
			AudioManager::GetInstance()->PlaySE(se);
		}
		return pressed;
	}

	bool IsDecide(void) { return WithSe(Trg(KEY_INPUT_RETURN) || Trg(KEY_INPUT_SPACE), SoundID::SE_DECIDE); }
	bool IsCancel(void) { return WithSe(Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK), SoundID::SE_CANCEL); }
	bool IsUp(void) { return WithSe(Trg(KEY_INPUT_UP) || Trg(KEY_INPUT_W), SoundID::SE_CURSOR); }
	bool IsDown(void) { return WithSe(Trg(KEY_INPUT_DOWN) || Trg(KEY_INPUT_S), SoundID::SE_CURSOR); }
	bool IsSide(void)
	{
		return WithSe(Trg(KEY_INPUT_LEFT) || Trg(KEY_INPUT_A) || Trg(KEY_INPUT_RIGHT) || Trg(KEY_INPUT_D), SoundID::SE_CURSOR);
	}
}

DaycareScene::DaycareScene(void)
{
}

DaycareScene::~DaycareScene(void)
{
}

void DaycareScene::Setup(const MonsterData* data, MonsterParty* party, MonsterDaycare* daycare, int* money)
{
	data_ = data;
	party_ = party;
	daycare_ = daycare;
	money_ = money;
}

void DaycareScene::Init(void)
{
	right_ = (daycare_ != nullptr && daycare_->GetCount() > 0);
	partyCursor_ = 0;
	careCursor_ = (daycare_ != nullptr && daycare_->HasEgg()) ? MonsterDaycare::SLOT_COUNT : 0;
	confirm_ = false;
	msg_.clear();
}

void DaycareScene::Load(void)
{
}

void DaycareScene::LoadEnd(void)
{
}

void DaycareScene::Update(void)
{
	if (data_ == nullptr || party_ == nullptr || daycare_ == nullptr || money_ == nullptr)
	{
		Close();
		return;
	}
	if (!msg_.empty())
	{
		if (IsDecide() || IsCancel())
		{
			msg_.clear();
		}
		return;
	}
	if (confirm_)
	{
		if (IsCancel())
		{
			confirm_ = false;
			return;
		}
		if (IsUp() || IsDown() || IsSide())
		{
			confirmCursor_ = 1 - confirmCursor_;
		}
		if (IsDecide())
		{
			confirm_ = false;
			if (confirmCursor_ == 0)
			{
				DoWithdraw();
			}
		}
		return;
	}
	if (IsCancel())
	{
		Close();
		return;
	}
	if (IsSide())
	{
		right_ = !right_;
	}
	const int step = IsUp() ? -1 : (IsDown() ? 1 : 0);
	if (right_)
	{
		const int count = MonsterDaycare::SLOT_COUNT + 1;
		careCursor_ = (careCursor_ + step + count) % count;
	}
	else if (party_->GetCount() > 0)
	{
		partyCursor_ = (partyCursor_ + step + party_->GetCount()) % party_->GetCount();
	}

	if (!IsDecide())
	{
		return;
	}
	if (!right_)
	{
		DoDeposit();
	}
	else if (careCursor_ >= MonsterDaycare::SLOT_COUNT)
	{
		DoTakeEgg();
	}
	else if (daycare_->IsUsed(careCursor_))
	{
		if (party_->IsFull())
		{
			ShowMessage({ "てもちが いっぱいで ひきとれません。" });
		}
		else
		{
			confirm_ = true;
			confirmCursor_ = 0;
		}
	}
}

bool DaycareScene::HasOtherAlive(int exceptIndex) const
{
	for (int i = 0; i < party_->GetCount(); i++)
	{
		if (i != exceptIndex && party_->Get(i)->currentHp > 0)
		{
			return true;
		}
	}
	return false;
}

void DaycareScene::DoDeposit(void)
{
	const MonsterInstance* mon = party_->Get(partyCursor_);
	if (mon == nullptr)
	{
		return;
	}
	const std::string name = mon->nickname;
	if (mon->IsEgg())
	{
		ShowMessage({ "タマゴは あずかれません。", "いっしょに あるいて あたためて あげてね。" });
	}
	else if (daycare_->GetCount() >= MonsterDaycare::SLOT_COUNT)
	{
		ShowMessage({ "あずかれるのは 2ひきまで です。" });
	}
	else if (!HasOtherAlive(partyCursor_))
	{
		ShowMessage({ "その子を あずけると、", "たたかえる モンスターが いなくなります！" });
	}
	else if (daycare_->Deposit(*party_, partyCursor_))
	{
		partyCursor_ = std::max(0, std::min(partyCursor_, party_->GetCount() - 1));
		ShowMessage({ name + "を おあずかり しますね！", "たくさん あるくと つよく なりますよ。" });
	}
}

void DaycareScene::DoWithdraw(void)
{
	const MonsterInstance* mon = daycare_->Get(careCursor_);
	if (mon == nullptr)
	{
		return;
	}
	const std::string name = mon->nickname;
	const int price = daycare_->GetPrice(*data_, careCursor_);
	const int up = daycare_->GetLevelNow(*data_, careCursor_) - mon->level;
	if (*money_ < price)
	{
		ShowMessage({ "おかねが たりない みたいです……" });
		return;
	}
	if (!daycare_->Withdraw(*data_, *party_, careCursor_))
	{
		return;
	}
	*money_ -= price;
	if (up > 0)
	{
		ShowMessage({ name + "を ひきとった！", "レベルが " + std::to_string(up) + " あがって いた！" });
	}
	else
	{
		ShowMessage({ name + "を ひきとった！" });
	}
}

void DaycareScene::DoTakeEgg(void)
{
	if (!daycare_->HasEgg())
	{
		ShowMessage({ HintText() });
		return;
	}
	if (party_->IsFull())
	{
		ShowMessage({ "てもちが いっぱいで うけとれません。", "1ぴき ボックスに あずけて きてね。" });
		return;
	}
	if (daycare_->TakeEgg(*party_))
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_ITEM);
		ShowMessage({ "タマゴを うけとった！", "てもちに いれて あるくと かえります。" });
	}
}

std::string DaycareScene::HintText(void) const
{
	if (daycare_->HasEgg())
	{
		return "タマゴが 見つかりましたよ！ 右の「タマゴを うけとる」から どうぞ。";
	}
	if (daycare_->GetCount() < MonsterDaycare::SLOT_COUNT)
	{
		return "2ひき あずけると タマゴが 見つかる ことが あります。";
	}
	const int rate = daycare_->GetCompatibility(*data_);
	if (rate >= 60)	{ return "2ひきは とっても なかよし です！"; }
	if (rate > 0)	{ return "2ひきは まあまあ なかよし です。"; }
	return "2ひきは べつべつに あそんで いますね。";
}

void DaycareScene::ShowMessage(const std::vector<std::string>& lines)
{
	msg_ = lines;
}

void DaycareScene::Close(void)
{
	// PopScene では Release が呼ばれないので、ここで先に解放しておく
	Release();
	SceneManager::GetInstance()->PopScene();
}

// =============================================================
// 描画
// =============================================================

void DaycareScene::DrawMonsterRow(const MonsterInstance& mon, int x, int y, int width, bool selected, const std::string& sub)
{
	if (selected)
	{
		UiSkin::DrawSelect(x, y, x + width, y + SY(ROW_H - 4));
		UiSkin::DrawCursor(x + SX(2), y + SY(8));
	}
	const MonsterMasterData* master = data_->GetMonster(mon.monsterId);
	if (master != nullptr)
	{
		DrawImageFit(GetImage(MonsterData::PictureOf(master->iconPath, mon)), x + SX(18), y, SY(40));
	}
	if (mon.IsEgg())
	{
		DrawFormatString(x + SX(68), y + SY(12), UiSkin::TEXT, "タマゴ");
		return;
	}
	DrawFormatString(x + SX(68), y + SY(2), UiSkin::TEXT, "%s  Lv%d", MonsterParty::Label(mon).c_str(), mon.level);
	DrawFormatString(x + SX(68), y + SY(22), UiSkin::TEXT_SUB, "%s", sub.c_str());
}

void DaycareScene::Draw(void)
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 127);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, BLACK, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	if (data_ == nullptr || party_ == nullptr || daycare_ == nullptr || money_ == nullptr)
	{
		return;
	}

	UiSkin::DrawWindow(SX(20), SY(20), SX(620), SY(460));
	UiSkin::DrawTitle(SX(36), SY(28), "あずかりや");
	DrawFormatString(SX(440), SY(30), UiSkin::TEXT, "おかね  %d円", *money_);

	// 左：てもち
	const int lx = SX(32);
	const int ty = SY(54);
	UiSkin::DrawSubWindow(lx, ty, SX(312), SY(380));
	DrawFormatString(lx + SX(10), ty + SY(7), UiSkin::TEXT, "てもち（Enter：あずける）");
	for (int i = 0; i < party_->GetCount(); i++)
	{
		const MonsterInstance* mon = party_->Get(i);
		DrawMonsterRow(*mon, lx + SX(4), ty + SY(30 + i * ROW_H), SX(272), !right_ && i == partyCursor_,
			(mon->currentHp <= 0) ? "ひんし" : "HP " + std::to_string(mon->currentHp) + " / " + std::to_string(MonsterParty::GetMaxHp(*data_, *mon)));
	}

	// 右：あずけている モンスター と タマゴ
	const int rx = SX(322);
	UiSkin::DrawSubWindow(rx, ty, SX(608), SY(380));
	DrawFormatString(rx + SX(10), ty + SY(7), UiSkin::TEXT, "あずけている（Enter：ひきとる）");
	for (int i = 0; i < MonsterDaycare::SLOT_COUNT; i++)
	{
		const int y = ty + SY(30 + i * (ROW_H + 8));
		const bool selected = right_ && careCursor_ == i;
		const MonsterInstance* mon = daycare_->Get(i);
		if (mon == nullptr)
		{
			if (selected)
			{
				UiSkin::DrawSelectRow(rx + SX(24), y + SY(10), SX(600));
				UiSkin::DrawCursor(rx + SX(8), y + SY(10));
			}
			DrawFormatString(rx + SX(40), y + SY(10), UiSkin::TEXT_SUB, "---");
			continue;
		}
		DrawMonsterRow(*mon, rx + SX(4), y, SX(278), selected,
			"いま Lv" + std::to_string(daycare_->GetLevelNow(*data_, i)) + "　ひきとり " + std::to_string(daycare_->GetPrice(*data_, i)) + "円");
	}
	{
		const int y = ty + SY(30 + MonsterDaycare::SLOT_COUNT * (ROW_H + 8) + 10);
		if (right_ && careCursor_ >= MonsterDaycare::SLOT_COUNT)
		{
			UiSkin::DrawSelectRow(rx + SX(24), y, SX(600));
			UiSkin::DrawCursor(rx + SX(8), y);
		}
		DrawFormatString(rx + SX(30), y, daycare_->HasEgg() ? UiSkin::GOLD : UiSkin::TEXT_SUB, "%s",
			daycare_->HasEgg() ? "タマゴを うけとる" : "タマゴは まだ ありません");
		if (daycare_->HasEgg())
		{
			DrawImageFit(GetImage(MonsterData::EGG_IMAGE), rx + SX(100), y + SY(26), SY(96));
		}
	}

	DrawFormatString(SX(40), SY(392), UiSkin::TEXT, "%s", HintText().c_str());
	DrawFormatString(SX(40), SY(424), UiSkin::TEXT_SUB, "←→：てもち／あずかりちゅう　Enter：けってい　ESC：とじる");

	if (confirm_ && daycare_->IsUsed(careCursor_))
	{
		UiSkin::DrawWindow(SX(130), SY(180), SX(510), SY(290));
		DrawFormatString(SX(150), SY(196), UiSkin::TEXT, "%sを %d円で ひきとりますか？",
			daycare_->Get(careCursor_)->nickname.c_str(), daycare_->GetPrice(*data_, careCursor_));
		const char* const labels[2] = { "はい", "いいえ" };
		for (int i = 0; i < 2; i++)
		{
			const int x = SX(210 + i * 140);
			if (i == confirmCursor_)
			{
				UiSkin::DrawCursor(x - SX(22), SY(246));
			}
			DrawFormatString(x, SY(246), UiSkin::TEXT, "%s", labels[i]);
		}
	}
	if (!msg_.empty())
	{
		UiSkin::DrawWindow(SX(20), SY(360), SX(620), SY(450));
		for (size_t i = 0; i < msg_.size(); i++)
		{
			DrawFormatString(SX(40), SY(376) + static_cast<int>(i) * SY(28), UiSkin::TEXT, "%s", msg_[i].c_str());
		}
	}
}

void DaycareScene::Release(void)
{
	for (auto& pair : images_)
	{
		if (pair.second >= 0)
		{
			DeleteGraph(pair.second);
		}
	}
	images_.clear();
}

int DaycareScene::GetImage(const std::string& path)
{
	if (path.empty())
	{
		return -1;
	}
	auto it = images_.find(path);
	if (it != images_.end())
	{
		return it->second;
	}
	const int handle = LoadGraph(path.c_str());
	images_[path] = handle;
	return handle;
}

void DaycareScene::DrawImageFit(int img, int x, int y, int size)
{
	int w = 0;
	int h = 0;
	if (img < 0)
	{
		return;
	}
	GetGraphSize(img, &w, &h);
	if (w <= 0 || h <= 0)
	{
		return;
	}
	const double scale = std::min(static_cast<double>(size) / w, static_cast<double>(size) / h);
	const int dw = static_cast<int>(w * scale);
	const int dh = static_cast<int>(h * scale);
	DrawExtendGraph(x + (size - dw) / 2, y + (size - dh) / 2, x + (size + dw) / 2, y + (size + dh) / 2, img, true);
}

int DaycareScene::SX(int x) const
{
	return x * Application::SCREEN_SIZE_X / BASE_W;
}

int DaycareScene::SY(int y) const
{
	return y * Application::SCREEN_SIZE_Y / BASE_H;
}
