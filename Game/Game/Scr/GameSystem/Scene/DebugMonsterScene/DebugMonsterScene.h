#pragma once
#include <functional>
#include <string>
#include <vector>
#include "../SceneBase.h"
#include "../../Object/Monster/MonsterParty.h"
#include "../../Object/Item/ItemData.h"

// デバッグの「モンスター へんしゅう」（Debug ビルドで フィールドの F5）
//   手持ちの モンスターの しゅるい・レベル・わざ・とくせい・もちもの・個体値・努力値 などを ぜんぶ かえられる。
//   かえた ことは すぐに 手持ちへ 入る（「そうさ」の ページから、ひらいた ときの 手持ちに もどせる）
//
//   Q/E … モンスターを えらぶ　　TAB … ページ（きほん・わざ・のうりょく・そうさ）
//   ↑↓ … こうもく　←→ … かえる（左Shift を おしながらだと 10ずつ。おしっぱなしで つづけて）
//   Enter / Space … 一覧から えらぶ・じっこう　　ESC … もどる
class DebugMonsterScene : public SceneBase
{
public:

	// 「ためしに たたかう」：この モンスターを やせいの あいてとして 戦闘を 始める（画面が とじたあとに 始めること）
	using BattleFunc = std::function<void(const MonsterInstance& enemy)>;

	DebugMonsterScene(const MonsterData* data, const ItemData* items, MonsterParty* party, BattleFunc battle);
	~DebugMonsterScene(void) override;

	void Init(void)		override;
	void Load(void)		override;
	void LoadEnd(void)	override;
	void Update(void)	override;
	void Draw(void)		override;
	void Release(void)	override;

private:

	enum Page { PAGE_BASIC, PAGE_MOVES, PAGE_STATS, PAGE_TOOLS, PAGE_COUNT };

	// こうもく
	enum Row
	{
		ROW_SPECIES, ROW_LEVEL, ROW_NAME, ROW_ABILITY, ROW_NATURE, ROW_ITEM, ROW_GENDER, ROW_SHINY,
		ROW_FRIEND, ROW_HP, ROW_AILMENT, ROW_EGG,
		ROW_MOVE1, ROW_MOVE2, ROW_MOVE3, ROW_MOVE4, ROW_MOVE_RESET, ROW_PP,
		ROW_IV, ROW_IV_LAST = ROW_IV + STAT_COUNT - 1,
		ROW_EV, ROW_EV_LAST = ROW_EV + STAT_COUNT - 1,
		ROW_IV_MAX, ROW_EV_ZERO,
		ROW_HEAL, ROW_ADD, ROW_COPY, ROW_FIRST, ROW_REMOVE, ROW_FIGHT, ROW_FIGHT_COPY, ROW_UNDO,
	};

	// 一覧から えらぶ もの
	enum class Pick { NONE, SPECIES, ITEM, MOVE, ADD, FIGHT };

	void UpdateEdit(void);
	void UpdatePick(void);
	void DrawEdit(void);
	void DrawPick(void);

	std::vector<int> RowsOf(int page) const;
	std::string RowName(int row) const;
	std::string RowValue(int row) const;
	void Change(int row, int add);			// ←→
	bool Decide(int row);					// Enter。画面を とじたら true（この あと this は 消えている）
	void ChangePage(int add);
	void ChangeMonster(int add);

	void OpenPick(Pick kind, int currentId);
	void BuildPickList(void);
	bool DecidePick(void);					// 画面を とじたら true
	std::string PickLabel(int id) const;

	void SetSpecies(MonsterInstance& mon, int monsterId);
	void SetLevel(MonsterInstance& mon, int level);
	void SetMove(MonsterInstance& mon, int slot, int moveId);	// moveId 0 で「なし」（うしろを つめる）
	void ResetMoves(MonsterInstance& mon);	// その レベルで おぼえている わざに もどす
	void KeepHp(MonsterInstance& mon, bool wasFull, bool wasAlive);	// 最大HPが かわった あとの HP
	bool IsFull(const MonsterInstance& mon) const;
	void Message(const std::string& text);

	bool Repeat(int key);					// おした しゅんかん と、おしっぱなしの あいだ くりかえし
	MonsterInstance* Current(void) const;

	const MonsterData* data_;
	const ItemData* items_;
	MonsterParty* party_;
	BattleFunc battle_;
	MonsterParty backup_;		// ひらいた ときの 手持ち

	int index_ = 0;				// えらんでいる モンスター
	int page_ = PAGE_BASIC;
	int cursor_ = 0;

	Pick pick_ = Pick::NONE;
	int pickSlot_ = 0;			// わざの 何番目か
	int pickFilter_ = 0;		// わざの しぼりこみ（0=ぜんぶ 1=この子が おぼえる わざ 2～=タイプ）
	int pickCursor_ = 0;
	int pickTop_ = 0;
	std::vector<int> pickIds_;

	int holdKey_ = -1;
	int holdFrames_ = 0;
	std::string message_;
	int messageTimer_ = 0;
};
