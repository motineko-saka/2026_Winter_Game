#include "DebugMonsterScene.h"
#include <algorithm>
#include <DxLib.h>
#include "../SceneManager.h"
#include "../NameInputScene/NameInputScene.h"
#include "../../Object/Monster/MonsterGrowth.h"
#include "../../UI/UiSkin.h"
#include "../../../AppSystem/Application/Application.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../../AppSystem/Audio/AudioManager.h"

namespace
{
	const int REPEAT_WAIT = 20;		// おしっぱなしで くりかえしが 始まるまで
	const int REPEAT_STEP = 3;
	const int PICK_ROWS = 14;
	const int ROW_H = 32;
	const int EGG_STEP_MAX = 99999;
	const int AILMENT_COUNT = static_cast<int>(StatusAilment::PARALYSIS) + 1;
	const int TYPE_COUNT = static_cast<int>(ElementType::MAX);

	const char* const PAGE_NAMES[] = { "きほん", "わざ", "のうりょく", "そうさ" };

	bool Trg(int key)
	{
		return InputManager::GetInstance()->IsTrgDown(key);
	}

	void Se(SoundID id)
	{
		AudioManager::GetInstance()->PlaySE(id);
	}

	const char* TypeName(int type)
	{
		static const char* const NAMES[] =
		{
			"炎", "水", "風", "ノーマル", "宝石", "機械", "霊", "光", "闇",
			"龍", "音", "幻", "業", "氷", "毒", "土", "武闘", "神",
		};
		return (type >= 0 && type < static_cast<int>(sizeof(NAMES) / sizeof(NAMES[0]))) ? NAMES[type] : "";
	}

	const char* AilmentName(StatusAilment a)
	{
		switch (a)
		{
		case StatusAilment::POISON:		return "どく";
		case StatusAilment::SLEEP:		return "ねむり";
		case StatusAilment::BURN:		return "やけど";
		case StatusAilment::DREAM:		return "ゆめ";
		case StatusAilment::COLD:		return "かぜ";
		case StatusAilment::PARALYSIS:	return "まひ";
		default:						return "げんき";
		}
	}

	const char* CategoryName(MoveCategory c)
	{
		return (c == MoveCategory::PHYSICAL) ? "ぶつり" : (c == MoveCategory::SPECIAL) ? "とくしゅ" : "へんか";
	}

	int Clamp(int v, int lo, int hi)
	{
		return (v < lo) ? lo : (v > hi) ? hi : v;
	}

	// 0 ～ count-1 を ぐるぐる まわす（いくつ 足しても よい）
	int Wrap(int v, int count)
	{
		return (count <= 0) ? 0 : ((v % count) + count) % count;
	}

	// はばに 入るように 折り返して 書く（1文字の とちゅうでは きらない）
	void DrawWrapped(int x, int y, int width, int maxLines, const std::string& text, unsigned int color)
	{
		std::string line;
		int row = 0;
		for (size_t i = 0; i < text.size() && row < maxLines;)
		{
			const unsigned char c = static_cast<unsigned char>(text[i]);
			const size_t len = (((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC)) && i + 1 < text.size()) ? 2 : 1;
			const std::string next = line + text.substr(i, len);
			if (!line.empty() && GetDrawStringWidth(next.c_str(), static_cast<int>(next.size())) > width)
			{
				DrawString(x, y + row * 28, line.c_str(), color);
				row++;
				line = text.substr(i, len);
			}
			else
			{
				line = next;
			}
			i += len;
		}
		if (!line.empty() && row < maxLines)
		{
			DrawString(x, y + row * 28, line.c_str(), color);
		}
	}
}

DebugMonsterScene::DebugMonsterScene(const MonsterData* data, const ItemData* items, MonsterParty* party, BattleFunc battle)
	: data_(data), items_(items), party_(party), battle_(std::move(battle)), backup_(*party)
{
}

DebugMonsterScene::~DebugMonsterScene(void)
{
}

void DebugMonsterScene::Init(void)
{
	index_ = 0;
	page_ = (party_->GetCount() > 0) ? PAGE_BASIC : PAGE_TOOLS;
	cursor_ = 0;
	pick_ = Pick::NONE;
	holdKey_ = -1;
	messageTimer_ = 0;
}

void DebugMonsterScene::Load(void)
{
}

void DebugMonsterScene::LoadEnd(void)
{
	Init();
}

void DebugMonsterScene::Release(void)
{
}

MonsterInstance* DebugMonsterScene::Current(void) const
{
	return party_->Get(index_);
}

void DebugMonsterScene::Message(const std::string& text)
{
	message_ = text;
	messageTimer_ = 120;
}

bool DebugMonsterScene::Repeat(int key)
{
	if (Trg(key))
	{
		holdKey_ = key;
		holdFrames_ = 0;
		return true;
	}
	if (holdKey_ != key)
	{
		return false;
	}
	if (!InputManager::GetInstance()->IsNew(key))
	{
		holdKey_ = -1;
		return false;
	}
	holdFrames_++;
	return holdFrames_ >= REPEAT_WAIT && (holdFrames_ - REPEAT_WAIT) % REPEAT_STEP == 0;
}

// =============================================================
// こうもく
// =============================================================

std::vector<int> DebugMonsterScene::RowsOf(int page) const
{
	switch (page)
	{
	case PAGE_BASIC:
		return { ROW_SPECIES, ROW_LEVEL, ROW_NAME, ROW_ABILITY, ROW_NATURE, ROW_ITEM, ROW_GENDER, ROW_SHINY,
			ROW_FRIEND, ROW_HP, ROW_AILMENT, ROW_EGG };
	case PAGE_MOVES:
		return { ROW_MOVE1, ROW_MOVE2, ROW_MOVE3, ROW_MOVE4, ROW_PP, ROW_MOVE_RESET };
	case PAGE_STATS:
	{
		std::vector<int> rows;
		for (int i = 0; i < STAT_COUNT; i++) { rows.push_back(ROW_IV + i); }
		for (int i = 0; i < STAT_COUNT; i++) { rows.push_back(ROW_EV + i); }
		rows.push_back(ROW_IV_MAX);
		rows.push_back(ROW_EV_ZERO);
		return rows;
	}
	default:
		return { ROW_HEAL, ROW_ADD, ROW_COPY, ROW_FIRST, ROW_REMOVE, ROW_FIGHT, ROW_FIGHT_COPY, ROW_UNDO };
	}
}

std::string DebugMonsterScene::RowName(int row) const
{
	if (row >= ROW_IV && row <= ROW_IV_LAST)
	{
		return std::string("こたいち　") + MonsterParty::StatShortName(row - ROW_IV);
	}
	if (row >= ROW_EV && row <= ROW_EV_LAST)
	{
		return std::string("どりょくち　") + MonsterParty::StatShortName(row - ROW_EV);
	}
	switch (row)
	{
	case ROW_SPECIES:		return "しゅるい";
	case ROW_LEVEL:			return "レベル";
	case ROW_NAME:			return "なまえ";
	case ROW_ABILITY:		return "とくせい";
	case ROW_NATURE:		return "せいかく";
	case ROW_ITEM:			return "もちもの";
	case ROW_GENDER:		return "せいべつ";
	case ROW_SHINY:			return "いろちがい";
	case ROW_FRIEND:		return "なつき度";
	case ROW_HP:			return "HP";
	case ROW_AILMENT:		return "じょうたい";
	case ROW_EGG:			return "タマゴ";
	case ROW_MOVE1:			return "わざ 1";
	case ROW_MOVE2:			return "わざ 2";
	case ROW_MOVE3:			return "わざ 3";
	case ROW_MOVE4:			return "わざ 4";
	case ROW_PP:			return "PPを ぜんぶ 1に する";
	case ROW_MOVE_RESET:	return "レベルどおりの わざに もどす";
	case ROW_IV_MAX:		return "こたいちを ぜんぶ 31に する";
	case ROW_EV_ZERO:		return "どりょくちを ぜんぶ 0に する";
	case ROW_HEAL:			return "みんなを ぜんかいふく";
	case ROW_ADD:			return "あたらしく くわえる";
	case ROW_COPY:			return "この子を コピーして くわえる";
	case ROW_FIRST:			return "この子を せんとうに する";
	case ROW_REMOVE:		return "この子を 手持ちから けす";
	case ROW_FIGHT:			return "ためしに たたかう（あいてを えらぶ）";
	case ROW_FIGHT_COPY:	return "ためしに たたかう（この子の コピーと）";
	case ROW_UNDO:			return "ひらいた ときの 手持ちに もどす";
	default:				return "";
	}
}

std::string DebugMonsterScene::RowValue(int row) const
{
	const MonsterInstance* mon = Current();
	const MonsterMasterData* master = (mon != nullptr) ? data_->GetMonster(mon->monsterId) : nullptr;
	if (master == nullptr)
	{
		return "";
	}
	if (row >= ROW_IV && row <= ROW_IV_LAST)
	{
		return std::to_string(mon->iv[row - ROW_IV]);
	}
	if (row >= ROW_EV && row <= ROW_EV_LAST)
	{
		return std::to_string(mon->ev[row - ROW_EV]);
	}
	switch (row)
	{
	case ROW_SPECIES:
		return std::to_string(master->id) + "　" + master->name;
	case ROW_LEVEL:
		return std::to_string(mon->level);
	case ROW_NAME:
		return mon->nickname;
	case ROW_ABILITY:
	{
		const AbilityData* ability = data_->GetAbilityOf(*mon);
		return (ability != nullptr) ? ability->name : "なし";
	}
	case ROW_NATURE:
		return (mon->nature >= 0) ? MonsterParty::NatureName(mon->nature) : "きまっていない";
	case ROW_ITEM:
	{
		const ItemMasterData* item = (mon->heldItemId > 0) ? items_->GetItem(mon->heldItemId) : nullptr;
		return (item != nullptr) ? item->name : "なし";
	}
	case ROW_GENDER:
		return (mon->gender == MonsterParty::GENDER_MALE) ? "♂ オス" : (mon->gender == MonsterParty::GENDER_FEMALE) ? "♀ メス" : "なし";
	case ROW_SHINY:
		return mon->shiny ? "★ いろちがい" : "ふつう";
	case ROW_FRIEND:
		return std::to_string(mon->friendship);
	case ROW_HP:
		return std::to_string(mon->currentHp) + " / " + std::to_string(MonsterParty::GetMaxHp(*data_, *mon));
	case ROW_AILMENT:
		return AilmentName(mon->ailment);
	case ROW_EGG:
		return mon->IsEgg() ? "あと " + std::to_string(mon->eggSteps) + "ほで かえる" : "タマゴでは ない";
	case ROW_MOVE1:
	case ROW_MOVE2:
	case ROW_MOVE3:
	case ROW_MOVE4:
	{
		const MoveSlot& slot = mon->moves[row - ROW_MOVE1];
		const MoveData* move = data_->GetMove(slot.moveId);
		return (move != nullptr) ? move->name + "　PP " + std::to_string(slot.currentPp) + "/" + std::to_string(move->pp) : "なし";
	}
	default:
		return "";
	}
}

// =============================================================
// なおす
// =============================================================

bool DebugMonsterScene::IsFull(const MonsterInstance& mon) const
{
	return mon.currentHp >= MonsterParty::GetMaxHp(*data_, mon);
}

void DebugMonsterScene::KeepHp(MonsterInstance& mon, bool wasFull, bool wasAlive)
{
	const int maxHp = MonsterParty::GetMaxHp(*data_, mon);
	if (mon.IsEgg() || !wasAlive)
	{
		mon.currentHp = 0;
	}
	else
	{
		mon.currentHp = wasFull ? maxHp : Clamp(mon.currentHp, 1, maxHp);
	}
}

void DebugMonsterScene::SetSpecies(MonsterInstance& mon, int monsterId)
{
	const MonsterMasterData* to = data_->GetMonster(monsterId);
	const MonsterMasterData* from = data_->GetMonster(mon.monsterId);
	if (to == nullptr)
	{
		return;
	}
	const bool full = IsFull(mon);
	const bool alive = mon.currentHp > 0;
	if (from == nullptr || mon.nickname == from->name)
	{
		mon.nickname = to->name;	// ニックネームを つけていなければ 名前も かわる
	}
	mon.monsterId = monsterId;
	mon.exp = MonsterGrowth::GetExpForLevel(to->growthRate, mon.level);
	if ((to->malePercent < 0) != (mon.gender == MonsterParty::GENDER_NONE))
	{
		MonsterParty::RollGender(*to, mon);	// 性別の ある・なしが かわった
	}
	KeepHp(mon, full, alive);
}

void DebugMonsterScene::SetLevel(MonsterInstance& mon, int level)
{
	const MonsterMasterData* master = data_->GetMonster(mon.monsterId);
	if (master == nullptr)
	{
		return;
	}
	const bool full = IsFull(mon);
	const bool alive = mon.currentHp > 0;
	mon.level = Clamp(level, 1, static_cast<int>(MonsterParty::LEVEL_MAX));
	mon.exp = MonsterGrowth::GetExpForLevel(master->growthRate, mon.level);
	KeepHp(mon, full, alive);
}

void DebugMonsterScene::SetMove(MonsterInstance& mon, int slot, int moveId)
{
	if (moveId == MonsterParty::MOVE_NONE)
	{
		if (mon.moves[slot].moveId == MonsterParty::MOVE_NONE)
		{
			return;
		}
		if (!MonsterGrowth::ForgetMove(mon, slot))
		{
			Message("さいごの 1つは けせません");
		}
		return;
	}
	const MoveData* move = data_->GetMove(moveId);
	if (move == nullptr)
	{
		return;
	}
	for (int i = 0; i < static_cast<int>(mon.moves.size()); i++)
	{
		if (i != slot && mon.moves[i].moveId == moveId)
		{
			Message(move->name + "は もう おぼえています");
			return;
		}
	}
	// あいだが あかないように、空いている いちばん 上に 入れる
	for (int i = 0; i < slot; i++)
	{
		if (mon.moves[i].moveId == MonsterParty::MOVE_NONE)
		{
			slot = i;
			break;
		}
	}
	mon.moves[slot].moveId = moveId;
	mon.moves[slot].currentPp = move->pp;
}

void DebugMonsterScene::ResetMoves(MonsterInstance& mon)
{
	MonsterInstance fresh{};
	if (MonsterParty::Create(*data_, mon.monsterId, mon.level, fresh))
	{
		mon.moves = fresh.moves;
	}
}

void DebugMonsterScene::Change(int row, int add)
{
	MonsterInstance* mon = Current();
	const MonsterMasterData* master = (mon != nullptr) ? data_->GetMonster(mon->monsterId) : nullptr;
	if (master == nullptr)
	{
		return;
	}
	const bool full = IsFull(*mon);
	const bool alive = mon->currentHp > 0;
	const int dir = (add > 0) ? 1 : -1;

	if (row >= ROW_IV && row <= ROW_IV_LAST)
	{
		int& v = mon->iv[row - ROW_IV];
		v = Clamp(v + add, 0, static_cast<int>(MonsterParty::IV_MAX));
		KeepHp(*mon, full, alive);
		return;
	}
	if (row >= ROW_EV && row <= ROW_EV_LAST)
	{
		int& v = mon->ev[row - ROW_EV];
		const int others = MonsterParty::GetEvTotal(*mon) - v;
		const int room = (std::max)(0, MonsterParty::EV_TOTAL_MAX - others);	// 合計 510 まで
		const int top = (room < MonsterParty::EV_MAX) ? room : MonsterParty::EV_MAX;
		v = Clamp(v + add, 0, top);
		KeepHp(*mon, full, alive);
		return;
	}

	switch (row)
	{
	case ROW_SPECIES:
	{
		const std::vector<int> ids = data_->GetMonsterIds();
		const int count = static_cast<int>(ids.size());
		const int at = static_cast<int>(std::find(ids.begin(), ids.end(), mon->monsterId) - ids.begin());
		SetSpecies(*mon, ids[Wrap(at + add, count)]);
		break;
	}
	case ROW_LEVEL:
		SetLevel(*mon, mon->level + add);
		break;
	case ROW_ABILITY:
		if (master->abilities.size() >= 2)
		{
			mon->abilitySlot = (mon->abilitySlot == 0) ? 1 : 0;
		}
		else
		{
			Message("この しゅるいの とくせいは 1つだけです");
		}
		break;
	case ROW_NATURE:
		mon->nature = Wrap(mon->nature + dir, MonsterParty::NATURE_COUNT);
		break;
	case ROW_GENDER:
		mon->gender = Wrap(mon->gender + dir, 3);
		break;
	case ROW_SHINY:
		mon->shiny = !mon->shiny;
		break;
	case ROW_FRIEND:
		mon->friendship = Clamp(mon->friendship + add, 0, static_cast<int>(MonsterParty::FRIENDSHIP_MAX));
		break;
	case ROW_HP:
		if (mon->IsEgg())
		{
			Message("タマゴの HPは 0の ままです");
		}
		else
		{
			mon->currentHp = Clamp(mon->currentHp + add, 0, MonsterParty::GetMaxHp(*data_, *mon));
		}
		break;
	case ROW_AILMENT:
		mon->ailment = static_cast<StatusAilment>(Wrap(static_cast<int>(mon->ailment) + dir, AILMENT_COUNT));
		break;
	case ROW_EGG:
	{
		const bool egg = mon->IsEgg();
		mon->eggSteps = Clamp(mon->eggSteps + add, 0, EGG_STEP_MAX);
		if (mon->IsEgg())
		{
			mon->currentHp = 0;		// タマゴは たたかえない
			mon->ailment = StatusAilment::NONE;
		}
		else if (egg)
		{
			MonsterParty::Heal(*data_, *mon);
		}
		break;
	}
	default:
		return;
	}
}

bool DebugMonsterScene::Decide(int row)
{
	MonsterInstance* mon = Current();
	if (row == ROW_ADD)
	{
		if (party_->IsFull())
		{
			Se(SoundID::SE_CANCEL);
			Message("手持ちが いっぱいです");
			return false;
		}
		OpenPick(Pick::ADD, (mon != nullptr) ? mon->monsterId : 0);
		return false;
	}
	if (row == ROW_UNDO)
	{
		*party_ = backup_;
		ChangeMonster(0);
		Se(SoundID::SE_DECIDE);
		Message("ひらいた ときの 手持ちに もどしました");
		return false;
	}
	if (mon == nullptr)
	{
		Se(SoundID::SE_CANCEL);
		return false;
	}

	switch (row)
	{
	case ROW_SPECIES:
		OpenPick(Pick::SPECIES, mon->monsterId);
		return false;
	case ROW_ITEM:
		OpenPick(Pick::ITEM, mon->heldItemId);
		return false;
	case ROW_MOVE1:
	case ROW_MOVE2:
	case ROW_MOVE3:
	case ROW_MOVE4:
		pickSlot_ = row - ROW_MOVE1;
		pickFilter_ = 0;
		OpenPick(Pick::MOVE, mon->moves[pickSlot_].moveId);
		return false;
	case ROW_NAME:
	{
		const int index = index_;
		MonsterParty* party = party_;
		auto scene = std::make_shared<NameInputScene>();
		scene->Setup(mon->nickname + "の あたらしい なまえは？", mon->nickname,
			[party, index](bool decided, const std::string& name)
			{
				MonsterInstance* m = party->Get(index);
				if (decided && m != nullptr)
				{
					m->nickname = name;
				}
			});
		Se(SoundID::SE_DECIDE);
		SceneManager::GetInstance()->PushScene(scene);
		return false;
	}
	case ROW_PP:
		for (MoveSlot& slot : mon->moves)
		{
			slot.currentPp = (slot.moveId != MonsterParty::MOVE_NONE) ? 1 : 0;
		}
		break;
	case ROW_MOVE_RESET:
		ResetMoves(*mon);
		break;
	case ROW_IV_MAX:
	case ROW_EV_ZERO:
	{
		const bool full = IsFull(*mon);
		const bool alive = mon->currentHp > 0;
		if (row == ROW_IV_MAX)	{ mon->iv.fill(MonsterParty::IV_MAX); }
		else					{ mon->ev.fill(0); }
		KeepHp(*mon, full, alive);
		break;
	}
	case ROW_HEAL:
		party_->HealAll(*data_);
		Message("みんな げんきに なりました");
		break;
	case ROW_COPY:
	{
		const MonsterInstance copy = *mon;
		if (!party_->Add(copy))
		{
			Se(SoundID::SE_CANCEL);
			Message("手持ちが いっぱいです");
			return false;
		}
		index_ = party_->GetCount() - 1;
		Message("コピーを くわえました");
		break;
	}
	case ROW_FIRST:
		party_->Swap(0, index_);
		index_ = 0;
		break;
	case ROW_REMOVE:
		if (party_->GetCount() <= 1)
		{
			Se(SoundID::SE_CANCEL);
			Message("さいごの 1ぴきは けせません");
			return false;
		}
		party_->Remove(index_);
		ChangeMonster(0);
		break;
	case ROW_FIGHT:
	case ROW_FIGHT_COPY:
		if (!party_->HasAlive())
		{
			Se(SoundID::SE_CANCEL);
			Message("たたかえる モンスターが いません");
			return false;
		}
		if (row == ROW_FIGHT)
		{
			OpenPick(Pick::FIGHT, mon->monsterId);
			return false;
		}
		else
		{
			MonsterInstance enemy = *mon;
			enemy.eggSteps = 0;
			MonsterParty::Heal(*data_, enemy);
			Se(SoundID::SE_DECIDE);
			const BattleFunc battle = battle_;
			if (battle)
			{
				battle(enemy);
			}
			SceneManager::GetInstance()->PopScene();	// この あと this は 消えている
			return true;
		}
	default:
		Change(row, 1);
		break;
	}
	Se(SoundID::SE_DECIDE);
	return false;
}

void DebugMonsterScene::ChangePage(int add)
{
	page_ = Wrap(page_ + add, PAGE_COUNT);
	cursor_ = 0;
}

void DebugMonsterScene::ChangeMonster(int add)
{
	index_ = Wrap(index_ + add, party_->GetCount());
	if (add == 0 && index_ >= party_->GetCount())
	{
		index_ = 0;
	}
}

// =============================================================
// 一覧から えらぶ
// =============================================================

void DebugMonsterScene::OpenPick(Pick kind, int currentId)
{
	pick_ = kind;
	BuildPickList();
	pickCursor_ = 0;
	pickTop_ = 0;
	for (int i = 0; i < static_cast<int>(pickIds_.size()); i++)
	{
		if (pickIds_[i] == currentId)
		{
			pickCursor_ = i;
		}
	}
	pickTop_ = (std::max)(0, pickCursor_ - PICK_ROWS / 2);
	Se(SoundID::SE_DECIDE);
}

void DebugMonsterScene::BuildPickList(void)
{
	pickIds_.clear();
	switch (pick_)
	{
	case Pick::SPECIES:
	case Pick::ADD:
	case Pick::FIGHT:
		pickIds_ = data_->GetMonsterIds();
		break;
	case Pick::ITEM:
		pickIds_.push_back(0);		// なし
		for (int id : items_->GetItemIds())
		{
			const ItemMasterData* item = items_->GetItem(id);
			if (item != nullptr && item->category == ItemCategory::HOLD)
			{
				pickIds_.push_back(id);
			}
		}
		break;
	case Pick::MOVE:
	{
		pickIds_.push_back(MonsterParty::MOVE_NONE);	// なし（わすれる）
		const MonsterInstance* mon = Current();
		const MonsterMasterData* master = (mon != nullptr) ? data_->GetMonster(mon->monsterId) : nullptr;
		for (int id : data_->GetMoveIds())
		{
			const MoveData* move = data_->GetMove(id);
			bool ok = (pickFilter_ == 0);
			if (pickFilter_ == 1 && master != nullptr)
			{
				ok = std::find(master->eggMoves.begin(), master->eggMoves.end(), id) != master->eggMoves.end();
				for (const LearnEntry& e : master->learnset)
				{
					ok = ok || (e.moveId == id);
				}
			}
			else if (pickFilter_ >= 2)
			{
				ok = (static_cast<int>(move->type) == pickFilter_ - 2);
			}
			if (ok)
			{
				pickIds_.push_back(id);
			}
		}
		break;
	}
	default:
		break;
	}
}

std::string DebugMonsterScene::PickLabel(int id) const
{
	if (pick_ == Pick::MOVE)
	{
		const MoveData* move = data_->GetMove(id);
		return (move != nullptr) ? move->name : "なし（わすれる）";
	}
	if (pick_ == Pick::ITEM)
	{
		const ItemMasterData* item = items_->GetItem(id);
		return (item != nullptr) ? item->name : "なし";
	}
	const MonsterMasterData* master = data_->GetMonster(id);
	return (master != nullptr) ? master->name : "";
}

bool DebugMonsterScene::DecidePick(void)
{
	const int id = pickIds_[pickCursor_];
	const Pick kind = pick_;
	pick_ = Pick::NONE;
	Se(SoundID::SE_DECIDE);

	MonsterInstance* mon = Current();
	const int level = (mon != nullptr) ? mon->level : 50;
	if (kind == Pick::ADD)
	{
		MonsterInstance add{};
		if (MonsterParty::Create(*data_, id, level, add) && party_->Add(add))
		{
			index_ = party_->GetCount() - 1;
			page_ = PAGE_BASIC;
			cursor_ = 0;
			Message(add.nickname + "を くわえました");
		}
		return false;
	}
	if (kind == Pick::FIGHT)
	{
		MonsterInstance enemy{};
		const BattleFunc battle = battle_;
		if (battle && MonsterParty::Create(*data_, id, level, enemy))
		{
			battle(enemy);
			SceneManager::GetInstance()->PopScene();	// この あと this は 消えている
			return true;
		}
		return false;
	}
	if (mon == nullptr)
	{
		return false;
	}
	if (kind == Pick::SPECIES)		{ SetSpecies(*mon, id); }
	else if (kind == Pick::ITEM)	{ mon->heldItemId = id; }
	else if (kind == Pick::MOVE)	{ SetMove(*mon, pickSlot_, id); }
	return false;
}

// =============================================================
// 更新
// =============================================================

void DebugMonsterScene::Update(void)
{
	if (messageTimer_ > 0)
	{
		messageTimer_--;
	}
	if (pick_ != Pick::NONE)
	{
		UpdatePick();
	}
	else
	{
		UpdateEdit();
	}
}

void DebugMonsterScene::UpdateEdit(void)
{
	if (Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK) || Trg(KEY_INPUT_F5))
	{
		Se(SoundID::SE_CANCEL);
		SceneManager::GetInstance()->PopScene();	// この あと this は 消えている
		return;
	}
	if (Trg(KEY_INPUT_TAB))
	{
		ChangePage(1);
		Se(SoundID::SE_CURSOR);
		return;
	}
	if (Trg(KEY_INPUT_Q) || Trg(KEY_INPUT_E))
	{
		ChangeMonster(Trg(KEY_INPUT_E) ? 1 : -1);
		Se(SoundID::SE_CURSOR);
		return;
	}

	const std::vector<int> rows = RowsOf(page_);
	const int count = static_cast<int>(rows.size());
	if (Repeat(KEY_INPUT_UP))
	{
		cursor_ = Wrap(cursor_ - 1, count);
		Se(SoundID::SE_CURSOR);
		return;
	}
	if (Repeat(KEY_INPUT_DOWN))
	{
		cursor_ = Wrap(cursor_ + 1, count);
		Se(SoundID::SE_CURSOR);
		return;
	}

	const int step = InputManager::GetInstance()->IsNew(KEY_INPUT_LSHIFT) ? 10 : 1;
	if (Repeat(KEY_INPUT_LEFT))
	{
		Change(rows[cursor_], -step);
		return;
	}
	if (Repeat(KEY_INPUT_RIGHT))
	{
		Change(rows[cursor_], step);
		return;
	}
	if (Trg(KEY_INPUT_RETURN))		// スペースも おなじ キーとして あつかわれる
	{
		Decide(rows[cursor_]);		// 画面が とじる ことが ある（この あと this に さわらない）
	}
}

void DebugMonsterScene::UpdatePick(void)
{
	if (Trg(KEY_INPUT_ESCAPE) || Trg(KEY_INPUT_BACK))
	{
		pick_ = Pick::NONE;
		Se(SoundID::SE_CANCEL);
		return;
	}

	// わざは ←→ で しぼりこみ。ほかは ←→ で 10こ とばす
	const bool left = Repeat(KEY_INPUT_LEFT);
	const bool right = Repeat(KEY_INPUT_RIGHT);
	const int count = static_cast<int>(pickIds_.size());
	if ((left || right) && pick_ == Pick::MOVE)
	{
		pickFilter_ = Wrap(pickFilter_ + (right ? 1 : -1), TYPE_COUNT + 2);
		BuildPickList();
		pickCursor_ = 0;
		pickTop_ = 0;
		Se(SoundID::SE_CURSOR);
		return;
	}
	int move = 0;
	if (left || Repeat(KEY_INPUT_Q))		{ move = -10; }
	else if (right || Repeat(KEY_INPUT_E))	{ move = 10; }
	if (move != 0)
	{
		pickCursor_ = Clamp(pickCursor_ + move, 0, count - 1);
	}
	else if (Repeat(KEY_INPUT_UP))
	{
		move = -1;
		pickCursor_ = Wrap(pickCursor_ - 1, count);
	}
	else if (Repeat(KEY_INPUT_DOWN))
	{
		move = 1;
		pickCursor_ = Wrap(pickCursor_ + 1, count);
	}
	if (move != 0)
	{
		pickTop_ = (std::min)(pickTop_, pickCursor_);
		pickTop_ = (std::max)(pickTop_, pickCursor_ - PICK_ROWS + 1);
		Se(SoundID::SE_CURSOR);
		return;
	}
	if (Trg(KEY_INPUT_RETURN))
	{
		DecidePick();		// 画面が とじる ことが ある（この あと this に さわらない）
	}
}

// =============================================================
// 描画
// =============================================================

void DebugMonsterScene::Draw(void)
{
	const int SW = Application::SCREEN_SIZE_X;
	const int SH = Application::SCREEN_SIZE_Y;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
	DrawBox(0, 0, SW, SH, 0x000000, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	UiSkin::DrawWindow(20, 12, SW - 20, SH - 12);
	UiSkin::DrawTitle(56, 34, "[DEBUG] モンスター へんしゅう");

	if (pick_ != Pick::NONE)
	{
		DrawPick();
	}
	else
	{
		DrawEdit();
	}
	if (messageTimer_ > 0)
	{
		DrawString(56, SH - 98, message_.c_str(), UiSkin::ALERT);
	}
}

void DebugMonsterScene::DrawEdit(void)
{
	const int SH = Application::SCREEN_SIZE_Y;

	// 左：手持ち
	for (int i = 0; i < party_->GetCount(); i++)
	{
		const MonsterInstance* m = party_->Get(i);
		const int y = 92 + i * 64;
		UiSkin::DrawFrame((i == index_) ? UiSkin::Frame::CARD_SEL : UiSkin::Frame::CARD, 48, y, 300, y + 58);
		const unsigned int color = (i == index_) ? UiSkin::GOLD : UiSkin::TEXT;
		DrawString(62, y + 4, MonsterParty::Label(*m).c_str(), color);
		DrawFormatString(62, y + 30, UiSkin::TEXT_SUB, "Lv%d  HP%d", m->level, m->currentHp);
	}

	// 上：ページ
	for (int i = 0; i < PAGE_COUNT; i++)
	{
		const int x = 330 + i * 150;
		UiSkin::DrawFrame((i == page_) ? UiSkin::Frame::CARD_SEL : UiSkin::Frame::CARD, x, 72, x + 140, 106);
		DrawString(x + 12, 76, PAGE_NAMES[i], (i == page_) ? UiSkin::GOLD : UiSkin::TEXT_SUB);
	}

	// まんなか：こうもく
	const std::vector<int> rows = RowsOf(page_);
	const int valueX = (page_ == PAGE_MOVES) ? 450 : (page_ == PAGE_STATS) ? 620 : 520;
	for (int i = 0; i < static_cast<int>(rows.size()); i++)
	{
		const int y = 122 + i * ROW_H;
		const bool selected = (i == cursor_);
		if (selected)
		{
			UiSkin::DrawSelectRow(340, y, 900);
			UiSkin::DrawCursor(322, y);
		}
		DrawString(350, y, RowName(rows[i]).c_str(), selected ? UiSkin::GOLD : UiSkin::TEXT);
		DrawString(valueX, y, RowValue(rows[i]).c_str(), selected ? UiSkin::GOLD : UiSkin::TEXT);
	}

	// 右：いまの のうりょく・えらんでいる ものの せつめい
	const MonsterInstance* mon = Current();
	const MonsterMasterData* master = (mon != nullptr) ? data_->GetMonster(mon->monsterId) : nullptr;
	if (master != nullptr)
	{
		const int x = 940;
		UiSkin::DrawDividerV(920, 80, SH - 110);
		DrawFormatString(x, 84, UiSkin::TEXT_SUB, "タイプ　%s %s", TypeName(static_cast<int>(master->type1)), TypeName(static_cast<int>(master->type2)));
		for (int i = 0; i < STAT_COUNT; i++)
		{
			DrawString(x, 122 + i * 28, MonsterParty::StatShortName(i), UiSkin::TEXT);
			DrawFormatString(x + 130, 122 + i * 28, UiSkin::TEXT, "%d", MonsterParty::CalcStat(*master, *mon, i));
		}
		DrawFormatString(x, 298, UiSkin::TEXT_SUB, "どりょくち %d/%d", MonsterParty::GetEvTotal(*mon), MonsterParty::EV_TOTAL_MAX);

		const int row = rows[cursor_];
		std::string note;
		if (row >= ROW_MOVE1 && row <= ROW_MOVE4)
		{
			const MoveData* move = data_->GetMove(mon->moves[row - ROW_MOVE1].moveId);
			if (move != nullptr)
			{
				DrawFormatString(x, 340, UiSkin::GOLD, "%s　%s", TypeName(static_cast<int>(move->type)), CategoryName(move->category));
				DrawFormatString(x, 368, UiSkin::TEXT, "いりょく%d　めいちゅう%d", move->power, move->accuracy);
				note = move->description;
			}
		}
		else if (row == ROW_ABILITY)
		{
			const AbilityData* ability = data_->GetAbilityOf(*mon);
			note = (ability != nullptr) ? ability->description : "";
		}
		else if (row == ROW_NATURE && MonsterParty::NatureUpStat(mon->nature) >= 0)
		{
			DrawFormatString(x, 340, UiSkin::TEXT, "%s ↑", MonsterParty::StatShortName(MonsterParty::NatureUpStat(mon->nature)));
			DrawFormatString(x, 368, UiSkin::TEXT, "%s ↓", MonsterParty::StatShortName(MonsterParty::NatureDownStat(mon->nature)));
		}
		else if (row == ROW_ITEM)
		{
			const ItemMasterData* item = (mon->heldItemId > 0) ? items_->GetItem(mon->heldItemId) : nullptr;
			note = (item != nullptr) ? item->description : "";
		}
		DrawWrapped(x, 400, 290, 6, note, UiSkin::TEXT);
	}

	DrawString(56, SH - 66, "Q/E：モンスター　TAB：ページ　←→：かえる（左Shiftで10ずつ）　Enter：えらぶ　ESC：もどる", UiSkin::TEXT_SUB);
}

void DebugMonsterScene::DrawPick(void)
{
	const int SW = Application::SCREEN_SIZE_X;
	const int SH = Application::SCREEN_SIZE_Y;
	const int count = static_cast<int>(pickIds_.size());

	std::string head;
	switch (pick_)
	{
	case Pick::SPECIES:	head = "しゅるいを えらぶ";	break;
	case Pick::ADD:		head = "くわえる モンスターを えらぶ";	break;
	case Pick::FIGHT:	head = "たたかう あいてを えらぶ（レベルは いまの 子と おなじ）";	break;
	case Pick::ITEM:	head = "もちものを えらぶ";	break;
	case Pick::MOVE:
		head = "わざを えらぶ　＜ ";
		head += (pickFilter_ == 0) ? "ぜんぶ" : (pickFilter_ == 1) ? "この子が おぼえる わざ" : TypeName(pickFilter_ - 2);
		head += " ＞";
		break;
	default:
		break;
	}
	DrawString(60, 76, head.c_str(), UiSkin::GOLD);
	DrawFormatString(760, 76, UiSkin::TEXT_SUB, "%d / %d", pickCursor_ + 1, count);

	for (int i = 0; i < PICK_ROWS && pickTop_ + i < count; i++)
	{
		const int id = pickIds_[pickTop_ + i];
		const int y = 116 + i * ROW_H;
		const bool selected = (pickTop_ + i == pickCursor_);
		const unsigned int color = selected ? UiSkin::GOLD : UiSkin::TEXT;
		if (selected)
		{
			UiSkin::DrawSelectRow(70, y, 860);
			UiSkin::DrawCursor(50, y);
		}
		DrawFormatString(80, y, UiSkin::TEXT_SUB, "%3d", id);
		DrawString(140, y, PickLabel(id).c_str(), color);
		if (pick_ == Pick::MOVE)
		{
			const MoveData* move = data_->GetMove(id);
			if (move != nullptr)
			{
				DrawString(480, y, TypeName(static_cast<int>(move->type)), color);
				DrawString(600, y, CategoryName(move->category), color);
				DrawFormatString(720, y, color, "いりょく%3d", move->power);
			}
		}
		else if (pick_ != Pick::ITEM)
		{
			const MonsterMasterData* master = data_->GetMonster(id);
			if (master != nullptr)
			{
				DrawFormatString(480, y, color, "%s %s", TypeName(static_cast<int>(master->type1)), TypeName(static_cast<int>(master->type2)));
			}
		}
	}
	if (pickTop_ > 0)						{ UiSkin::DrawScrollArrow(880, 116, true); }
	if (pickTop_ + PICK_ROWS < count)		{ UiSkin::DrawScrollArrow(880, 116 + (PICK_ROWS - 1) * ROW_H, false); }

	// 右：せつめい
	std::string note;
	const int id = pickIds_[pickCursor_];
	if (pick_ == Pick::MOVE)
	{
		const MoveData* move = data_->GetMove(id);
		if (move != nullptr)
		{
			DrawFormatString(930, 116, UiSkin::TEXT, "めいちゅう %d", move->accuracy);
			DrawFormatString(930, 144, UiSkin::TEXT, "PP %d　ゆうせん度 %d", move->pp, move->priority);
			note = move->description;
		}
	}
	else if (pick_ == Pick::ITEM)
	{
		const ItemMasterData* item = items_->GetItem(id);
		note = (item != nullptr) ? item->description : "";
	}
	else
	{
		const MonsterMasterData* master = data_->GetMonster(id);
		note = (master != nullptr) ? master->description : "";
	}
	UiSkin::DrawDividerV(910, 110, SH - 110);
	DrawWrapped(930, 184, SW - 60 - 930, 10, note, UiSkin::TEXT);

	DrawString(56, SH - 66, (pick_ == Pick::MOVE)
		? "↑↓：わざ　Q/E：10こ とばす　←→：タイプで しぼる　Enter：きめる　ESC：やめる"
		: "↑↓：えらぶ　←→：10こ とばす　Enter：きめる　ESC：やめる", UiSkin::TEXT_SUB);
}
