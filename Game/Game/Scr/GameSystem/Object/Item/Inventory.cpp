#include "Inventory.h"
#include "ItemData.h"
#include "../../../Common/DebugItem.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <stdexcept>

namespace
{
	// ---------- セーブデータの形式 ----------
	//  1行目：INVENTORY,バージョン
	//  2行目：アイテムの種類数
	//  3行目以降（1種類1行・バッグの ならび順）：アイテムID,個数,NEW（1＝まだ 見ていない）
	//  ※ バージョン1（アイテムID,個数）も 読める
	const char* const SAVE_MAGIC = "INVENTORY";
	const int SAVE_VERSION = 2;
	const int SAVE_VERSION_OLD = 1;

	// 数字だけの文字列のときだけ true
	bool ToIntStrict(const std::string& s, int& out)
	{
		if (s.empty())
		{
			return false;
		}
		try
		{
			size_t pos = 0;
			out = std::stoi(s, &pos);
			return pos == s.size();
		}
		catch (const std::exception&)
		{
			return false;
		}
	}

	void StripCr(std::string& s)
	{
		if (!s.empty() && s.back() == '\r')
		{
			s.pop_back();
		}
	}
}

Inventory::Inventory()
{
}

Inventory::~Inventory()
{
}

void Inventory::Init(void)
{
	items_.clear();
	order_.clear();
	newItems_.clear();
}

void Inventory::Release(void)
{
	Init();
}

// ---------- ポケット ----------

BagPocket Inventory::GetPocket(const ItemMasterData& item)
{
	switch (item.category)
	{
	case ItemCategory::MEDICINE:	return BagPocket::MEDICINE;
	case ItemCategory::BALL:		return BagPocket::BALL;
	case ItemCategory::BATTLE:		return BagPocket::BATTLE;
	case ItemCategory::SCROLL:		return BagPocket::SCROLL;
	case ItemCategory::KEY:			return BagPocket::KEY;
	case ItemCategory::HOLD:
		switch (item.effect)
		{
		case ItemEffect::HOLD_BERRY_HP:
		case ItemEffect::HOLD_BERRY_STAT:
		case ItemEffect::HOLD_BERRY_RESIST:
		case ItemEffect::HOLD_BERRY_PP:
			return BagPocket::BERRY;
		default:
			return BagPocket::OTHER;
		}
	default:						return BagPocket::OTHER;	// 進化の 石 など
	}
}

const char* Inventory::PocketName(BagPocket pocket)
{
	switch (pocket)
	{
	case BagPocket::MEDICINE:	return "かいふく";
	case BagPocket::BALL:		return "ほうじゅ";
	case BagPocket::BATTLE:		return "バトル";
	case BagPocket::BERRY:		return "きのみ";
	case BagPocket::OTHER:		return "どうぐ";
	case BagPocket::SCROLL:		return "まきもの";
	case BagPocket::KEY:		return "たいせつなもの";
	default:					return "";
	}
}

std::vector<int> Inventory::GetPocketItems(const ItemData& data, BagPocket pocket) const
{
	std::vector<int> list;
	for (int id : order_)
	{
		const ItemMasterData* item = data.GetItem(id);
		if (item != nullptr && GetPocket(*item) == pocket && GetCount(id) > 0)
		{
			list.push_back(id);
		}
	}
	return list;
}

bool Inventory::HasNewInPocket(const ItemData& data, BagPocket pocket) const
{
	for (int id : newItems_)
	{
		const ItemMasterData* item = data.GetItem(id);
		if (item != nullptr && GetPocket(*item) == pocket)
		{
			return true;
		}
	}
	return false;
}

// ---------- ならびかえ ----------

void Inventory::SortPocket(const ItemData& data, BagPocket pocket, SortType type)
{
	// その ポケットの アイテムが ある 場所（order_ の 番号）は そのままに、中身だけ ならべかえる
	std::vector<size_t> slots;
	std::vector<int> ids;
	for (size_t i = 0; i < order_.size(); i++)
	{
		const ItemMasterData* item = data.GetItem(order_[i]);
		if (item != nullptr && GetPocket(*item) == pocket)
		{
			slots.push_back(i);
			ids.push_back(order_[i]);
		}
	}

	auto byId = [](int a, int b) { return a < b; };
	switch (type)
	{
	case SortType::NAME:
		std::stable_sort(ids.begin(), ids.end(), [&data](int a, int b)
			{
				return data.GetItem(a)->name < data.GetItem(b)->name;
			});
		break;
	case SortType::COUNT_DESC:
		std::sort(ids.begin(), ids.end(), byId);
		std::stable_sort(ids.begin(), ids.end(), [this](int a, int b)
			{
				return GetCount(a) > GetCount(b);
			});
		break;
	default:
		std::sort(ids.begin(), ids.end(), byId);
		break;
	}

	for (size_t i = 0; i < slots.size(); i++)
	{
		order_[slots[i]] = ids[i];
	}
}

void Inventory::MoveInPocket(int itemId, int beforeItemId)
{
	if (itemId == beforeItemId)
	{
		return;
	}
	auto it = std::find(order_.begin(), order_.end(), itemId);
	if (it == order_.end())
	{
		return;
	}
	order_.erase(it);

	auto dest = std::find(order_.begin(), order_.end(), beforeItemId);
	order_.insert(dest, itemId);	// 見つからなければ いちばん うしろ
}

void Inventory::EraseItem(int itemId)
{
	items_.erase(itemId);
	order_.erase(std::remove(order_.begin(), order_.end(), itemId), order_.end());
	newItems_.erase(itemId);
}

bool Inventory::Add(int itemId, int count)
{
	if (itemId <= 0 || count <= 0)
	{
		return false;
	}

	int& have = items_[itemId];
	const int before = have;
	const int maxCount = COUNT_MAX;
	have = std::min(maxCount, have + count);
	if (have == before)
	{
		if (before == 0)
		{
			items_.erase(itemId);
		}
		return false;	// すでに上限
	}
	if (before == 0)
	{
		// はじめて 手に入れた ものは ポケットの いちばん うしろに 入れて「NEW」を つける
		order_.push_back(itemId);
		newItems_.insert(itemId);
	}
	return true;
}

bool Inventory::Remove(int itemId, int count)
{
	if (count <= 0)
	{
		return false;
	}
	auto it = items_.find(itemId);
	if (it == items_.end() || it->second < count)
	{
		return false;
	}

	if (DebugItem::IsInfinite())
	{
		return true;	// デバッグ：つかっても へらない
	}

	it->second -= count;
	if (it->second <= 0)
	{
		EraseItem(itemId);	// 0個になったら一覧から消す
	}
	return true;
}

void Inventory::SetCount(int itemId, int count)
{
	if (itemId <= 0)
	{
		return;
	}
	if (count <= 0)
	{
		EraseItem(itemId);
		return;
	}
	const int maxCount = COUNT_MAX;
	if (items_.count(itemId) == 0)
	{
		order_.push_back(itemId);
		newItems_.insert(itemId);
	}
	items_[itemId] = std::min(maxCount, count);
}

int Inventory::GetCount(int itemId) const
{
	auto it = items_.find(itemId);
	return (it != items_.end()) ? it->second : 0;
}

bool Inventory::Has(int itemId, int count) const
{
	return GetCount(itemId) >= count;
}

bool Inventory::Save(const std::string& path) const
{
	// いったん別名で書いてから差し替える（書き込み途中で失敗しても元のセーブが壊れない）
	const std::string tmpPath = path + ".tmp";
	{
		std::ofstream ofs(tmpPath, std::ios::trunc);
		if (!ofs.is_open())
		{
			return false;
		}

		ofs << SAVE_MAGIC << "," << SAVE_VERSION << "\n";
		ofs << order_.size() << "\n";
		for (int id : order_)
		{
			ofs << id << "," << GetCount(id) << "," << (IsNew(id) ? 1 : 0) << "\n";
		}

		ofs.flush();
		if (!ofs)
		{
			ofs.close();
			std::remove(tmpPath.c_str());
			return false;
		}
	}

	std::remove(path.c_str());	// Windowsではrenameの前に既存ファイルを消す必要がある
	return std::rename(tmpPath.c_str(), path.c_str()) == 0;
}

bool Inventory::Load(const std::string& path, const ItemData& data)
{
	std::ifstream ifs(path);
	if (!ifs.is_open())
	{
		return false;	// セーブデータがない
	}

	std::string line;

	if (!std::getline(ifs, line))
	{
		return false;
	}
	StripCr(line);
	const std::string magic = std::string(SAVE_MAGIC) + ",";
	int version = 0;
	if (line.compare(0, magic.size(), magic) != 0 || !ToIntStrict(line.substr(magic.size()), version)
		|| (version != SAVE_VERSION && version != SAVE_VERSION_OLD))
	{
		return false;
	}

	if (!std::getline(ifs, line))
	{
		return false;
	}
	StripCr(line);
	int count = 0;
	if (!ToIntStrict(line, count) || count < 0)
	{
		return false;
	}

	std::map<int, int> loaded;
	std::vector<int> order;
	std::set<int> news;
	for (int i = 0; i < count; i++)
	{
		if (!std::getline(ifs, line))
		{
			return false;
		}
		StripCr(line);

		// カンマで 分ける（バージョン1は 2こ、バージョン2は 3こ）
		std::vector<std::string> cols;
		size_t start = 0;
		while (true)
		{
			const size_t pos = line.find(',', start);
			cols.push_back(line.substr(start, pos - start));
			if (pos == std::string::npos)
			{
				break;
			}
			start = pos + 1;
		}
		const size_t need = (version == SAVE_VERSION) ? 3 : 2;
		if (cols.size() != need)
		{
			return false;
		}

		int id = 0;
		int num = 0;
		int isNew = 0;
		if (!ToIntStrict(cols[0], id) || !ToIntStrict(cols[1], num)
			|| (need == 3 && !ToIntStrict(cols[2], isNew)))
		{
			return false;
		}
		if (data.GetItem(id) == nullptr || num < 1 || num > COUNT_MAX || loaded.count(id) != 0)
		{
			return false;	// 存在しないアイテム・個数が範囲外・IDの重複
		}
		loaded[id] = num;
		order.push_back(id);
		if (isNew != 0)
		{
			news.insert(id);
		}
	}

	// 全部読めてから反映する
	items_ = loaded;
	order_ = order;
	newItems_ = news;
	return true;
}
