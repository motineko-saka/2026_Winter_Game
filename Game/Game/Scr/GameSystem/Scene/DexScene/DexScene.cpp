#include "DexScene.h"
#include "../../../AppSystem/Audio/AudioManager.h"

#include <algorithm>
#include <DxLib.h>

#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../Object/Monster/MonsterData.h"
#include "../../Object/Monster/MonsterDex.h"
#include "../SceneManager.h"
#include "../../UI/UiSkin.h"

namespace
{
	const unsigned int BLACK = 0x000000;
	const unsigned int WHITE = 0xFFFFFF;
	const unsigned int GRAY = 0x999999;
	const unsigned int RED = 0xCC2222;
	const unsigned int ORANGE = 0xFF8800;
	const unsigned int BLUE = 0x3366CC;

	const int NORMAL_DEX_MAX = 120;		// ふつうに 一覧へ 出す さいごの 図鑑番号

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
	}

	// 押しっぱなしで くりかえす（リストの カーソル移動用）
	bool Rep(int key)
	{
		return InputManager::GetInstance()->IsTrgRepeat(key);
	}

	const char* TypeName(ElementType t)
	{
		static const char* const names[] =
		{
			"炎", "水", "風", "ノーマル", "宝石", "機械", "霊", "光", "闇",
			"龍", "音", "幻", "業", "氷", "毒", "土", "武闘", "神",
		};
		const int i = static_cast<int>(t);
		if (i < 0 || i >= static_cast<int>(sizeof(names) / sizeof(names[0])))
		{
			return "";
		}
		return names[i];
	}

	// せつめいを「。」のところで行に分ける（「。」は行の最後に残す）
	std::vector<std::string> SplitSentences(const std::string& text)
	{
		static const std::string PERIOD = "。";
		std::vector<std::string> lines;
		size_t start = 0;
		while (start < text.size())
		{
			const size_t pos = text.find(PERIOD, start);
			if (pos == std::string::npos)
			{
				lines.push_back(text.substr(start));
				break;
			}
			lines.push_back(text.substr(start, pos + PERIOD.size() - start));
			start = pos + PERIOD.size();
		}
		return lines;
	}

	void DrawWindow(int x1, int y1, int x2, int y2)
	{
		UiSkin::DrawWindow(x1, y1, x2, y2);
	}
}

DexScene::DexScene(void)
{
}

DexScene::~DexScene(void)
{
}

void DexScene::Setup(const MonsterData* data, const MonsterDex* dex)
{
	data_ = data;
	dex_ = dex;
}

void DexScene::Init(void)
{
	cursor_ = 0;
	top_ = 0;
	ids_.clear();
	if (data_ != nullptr)
	{
		for (int id : data_->GetMonsterIds())
		{
			// 121番から先は とくべつな モンスター。みつけるまでは 一覧に 出さない
			if (id > NORMAL_DEX_MAX && (dex_ == nullptr || dex_->Get(id) == MonsterDex::State::NONE))
			{
				continue;
			}
			ids_.push_back(id);
		}
	}
}

void DexScene::Load(void)
{
	Init();
}

void DexScene::LoadEnd(void)
{
}

void DexScene::Update(void)
{
	if (data_ == nullptr || dex_ == nullptr || ids_.empty()
		|| Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK)
		|| Trg(KEY_INPUT_V))	// V（フィールドの ショートカット）でも とじる
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
		Close();
		return;
	}

	const int count = static_cast<int>(ids_.size());
	int next = cursor_;
	if (Rep(KEY_INPUT_UP) || Rep(KEY_INPUT_W))			{ next = cursor_ - 1; }
	else if (Rep(KEY_INPUT_DOWN) || Rep(KEY_INPUT_S))	{ next = cursor_ + 1; }
	else if (Rep(KEY_INPUT_LEFT) || Rep(KEY_INPUT_A))	{ next = cursor_ - ROWS; }
	else if (Rep(KEY_INPUT_RIGHT) || Rep(KEY_INPUT_D))	{ next = cursor_ + ROWS; }
	next = std::max(0, std::min(next, count - 1));

	if (next != cursor_)
	{
		cursor_ = next;
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CURSOR);
	}

	// Enter：鳴き声を きく（みつけた モンスターだけ）
	if (Trg(KEY_INPUT_RETURN) || Trg(KEY_INPUT_SPACE))
	{
		const MonsterMasterData* m = data_->GetMonster(ids_[cursor_]);
		if (m != nullptr && dex_->Get(ids_[cursor_]) != MonsterDex::State::NONE)
		{
			AudioManager::GetInstance()->PlayCry(m->crySoundPath);
		}
	}

	// カーソルが見える範囲に一覧をずらす
	if (cursor_ < top_)
	{
		top_ = cursor_;
	}
	else if (cursor_ >= top_ + ROWS)
	{
		top_ = cursor_ - ROWS + 1;
	}
}

void DexScene::Draw(void)
{
	// 後ろの画面を暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 160);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, BLACK, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	if (data_ == nullptr || dex_ == nullptr)
	{
		return;
	}

	// 見出し
	UiSkin::DrawSubWindow(SX(20), SY(14), SX(620), SY(54));
	UiSkin::DrawTitle(SX(36), SY(25), "モンスターずかん");
	DrawFormatString(SX(300), SY(26), UiSkin::TEXT, "みつけた かず：%d　　つかまえた かず：%d",
		dex_->CountSeen(), dex_->CountCaught());

	// ---------- 左：一覧 ----------
	DrawWindow(SX(20), SY(60), SX(250), SY(460));
	for (int row = 0; row < ROWS; row++)
	{
		const int i = top_ + row;
		if (i >= static_cast<int>(ids_.size()))
		{
			break;
		}
		const int id = ids_[i];
		const MonsterDex::State st = dex_->Get(id);
		const MonsterMasterData* m = data_->GetMonster(id);
		const int y = SY(70 + row * 32);

		if (i == cursor_)
		{
			UiSkin::DrawSelectRow(SX(40), y, SX(240));
			UiSkin::DrawCursor(SX(28), y);
		}
		if (st == MonsterDex::State::CAUGHT)
		{
			UiSkin::DrawCaughtMark(SX(48), y + UiSkin::FontSize() / 2);		// つかまえた印
		}
		DrawFormatString(SX(60), y, UiSkin::TEXT, "No.%03d", id);
		const bool known = (st != MonsterDex::State::NONE) && m != nullptr;
		DrawFormatString(SX(130), y, known ? UiSkin::TEXT : UiSkin::TEXT_SUB, "%s", known ? m->name.c_str() : "？？？？？");
	}
	// スクロールの印
	if (top_ > 0)
	{
		UiSkin::DrawScrollArrow(SX(230), SY(62), true);
	}
	if (top_ + ROWS < static_cast<int>(ids_.size()))
	{
		UiSkin::DrawScrollArrow(SX(230), SY(440), false);
	}

	// ---------- 右：くわしく ----------
	DrawWindow(SX(260), SY(60), SX(620), SY(460));
	const int id = ids_.empty() ? 0 : ids_[cursor_];
	const MonsterMasterData* m = data_->GetMonster(id);
	const MonsterDex::State st = dex_->Get(id);
	if (m == nullptr)
	{
		return;
	}

	DrawFormatString(SX(276), SY(72), UiSkin::TEXT, "No.%03d", id);
	if (st == MonsterDex::State::NONE)
	{
		DrawFormatString(SX(276), SY(100), UiSkin::TEXT_SUB, "まだ みつけていない モンスター");
		return;
	}

	DrawFormatString(SX(346), SY(72), UiSkin::GOLD, "%s", m->name.c_str());
	UiSkin::DrawDivider(SX(272), SY(94), SX(608));

	// すがた（見つけただけなら影だけ）
	const int img = GetImage(m->frontPath);
	if (img >= 0)
	{
		int w = 0;
		int h = 0;
		GetGraphSize(img, &w, &h);
		const int box = SY(170);
		const double scale = (w > 0 && h > 0) ? std::min(static_cast<double>(box) / w, static_cast<double>(box) / h) : 1.0;
		const int dw = static_cast<int>(w * scale);
		const int dh = static_cast<int>(h * scale);
		const int cx = SX(440);
		const int top = SY(100);
		if (st != MonsterDex::State::CAUGHT)
		{
			SetDrawBright(40, 40, 60);		// まだ つかまえていない：かげ
		}
		DrawExtendGraph(cx - dw / 2, top + (box - dh), cx + dw / 2, top + box, img, true);
		SetDrawBright(255, 255, 255);
	}

	// タイプ
	std::string types = TypeName(m->type1);
	if (m->type2 != ElementType::NONE)
	{
		types += "／";
		types += TypeName(m->type2);
	}
	DrawFormatString(SX(276), SY(284), UiSkin::TEXT, "タイプ：%s", types.c_str());

	if (st != MonsterDex::State::CAUGHT)
	{
		DrawFormatString(SX(276), SY(316), UiSkin::TEXT_SUB, "つかまえると くわしく わかる");
		return;
	}

	// 種族値
	DrawFormatString(SX(276), SY(306), UiSkin::COOL, "HP %3d　こうげき %3d　ぼうぎょ %3d",
		m->baseHp, m->baseAttack, m->baseDefense);
	DrawFormatString(SX(276), SY(326), UiSkin::COOL, "とくこう %3d　とくぼう %3d　すばやさ %3d",
		m->baseSpAttack, m->baseSpDefense, m->baseSpeed);

	// せつめい
	const std::vector<std::string> lines = SplitSentences(m->description);
	for (size_t i = 0; i < lines.size() && i < 4; i++)
	{
		DrawFormatString(SX(276), SY(352 + static_cast<int>(i) * 22), UiSkin::TEXT, "%s", lines[i].c_str());
	}

	DrawFormatString(SX(276), SY(438), UiSkin::TEXT_SUB, "↑↓：えらぶ　Enter：なきごえ　ESC：とじる");
}

void DexScene::Release(void)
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

void DexScene::Close(void)
{
	// PopScene では Release が呼ばれないので、ここで先に解放しておく
	Release();
	SceneManager::GetInstance()->PopScene();
}

int DexScene::GetImage(const std::string& path)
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
	images_[path] = handle;		// 失敗(-1)も覚えておき、毎フレーム読み直さない
	return handle;
}

int DexScene::SX(int x) const
{
	return x * Application::SCREEN_SIZE_X / BASE_W;
}

int DexScene::SY(int y) const
{
	return y * Application::SCREEN_SIZE_Y / BASE_H;
}
