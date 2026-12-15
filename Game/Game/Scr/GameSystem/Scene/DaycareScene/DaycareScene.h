#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include "../SceneBase.h"

class MonsterData;
class MonsterParty;
class MonsterDaycare;
struct MonsterInstance;

// あずかりやの 画面（左：てもち　右：あずけている 2ひき と タマゴ）
//   Event.csv の 台本欄に「@daycare」と 書いた 場所に 話しかけると ひらく
class DaycareScene : public SceneBase
{
public:

	DaycareScene(void);
	~DaycareScene(void) override;

	void Init(void)		override;
	void Load(void)		override;
	void LoadEnd(void)	override;
	void Update(void)	override;
	void Draw(void)		override;
	void Release(void)	override;

	// PushScene の前に呼ぶ。money は 所持金（ひきとる ときに へる）
	void Setup(const MonsterData* data, MonsterParty* party, MonsterDaycare* daycare, int* money);

private:

	void DoDeposit(void);
	void DoWithdraw(void);
	void DoTakeEgg(void);
	bool HasOtherAlive(int exceptIndex) const;
	void ShowMessage(const std::vector<std::string>& lines);
	void Close(void);
	std::string HintText(void) const;			// 2ひきの なかの よさ
	void DrawMonsterRow(const MonsterInstance& mon, int x, int y, int width, bool selected, const std::string& sub);

	int GetImage(const std::string& path);
	void DrawImageFit(int img, int x, int y, int size);
	int SX(int x) const;
	int SY(int y) const;

	const MonsterData* data_ = nullptr;
	MonsterParty* party_ = nullptr;
	MonsterDaycare* daycare_ = nullptr;
	int* money_ = nullptr;

	bool right_ = false;		// カーソルが 右がわに あるか
	int partyCursor_ = 0;
	int careCursor_ = 0;		// 0・1=あずけている モンスター 2=タマゴ
	bool confirm_ = false;		// ひきとる ときの 確認（お金が いる）
	int confirmCursor_ = 0;
	std::vector<std::string> msg_;	// 空でなければ メッセージを 出している

	std::unordered_map<std::string, int> images_;
};
