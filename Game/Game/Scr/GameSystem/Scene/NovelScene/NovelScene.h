#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "../SceneBase.h"
#include "../../../AppSystem/Audio/SoundTable.h"
#include "Novel.hpp"	// ※このファイルと同じフォルダに置く

class MonsterData;
class MonsterParty;
class ItemData;
class Inventory;
class BattleScene;
class GameFlags;
class MonsterDex;
class MonsterBox;
class TrainerData;

// ストーリー（ノベルパート）を再生するシーン
//
// 使い方（フィールド側）：
//   auto novel = std::make_shared<NovelScene>();
//   novel->Setup("Data/Story/prologue.txt", &monsterData_, &monsterParty_, &itemData_, &inventory_);
//   SceneManager::GetInstance()->PushScene(novel);
//   → スクリプトが終わると自動で PopScene して、元の画面に戻る
//
// スクリプトから使える、ゲーム専用のコマンド：
//   @give 図鑑番号 レベル   手持ちにモンスターを加える（満員なら警告だけ出して何もしない）
//   @heal                   手持ちを全回復
//   @battle 図鑑番号 レベル 野生バトル。終わると変数 battle_result が入る（1=勝ち 0=負け 2=逃げた 3=捕まえた）
//   @bgm 名前               曲を かえる（Data/Sound/BGM/名前.ogg。ev_sebas など）。@bgm back で 場所の 曲、@bgmstop で 無音
//                           台本が おわると 場所の 曲に もどる。場面の わりあては Tools/make_story_bgm.py
//   @item 道具番号 個数     バッグに道具を入れる（個数は省略すると1。個数が負なら減らす）
//   @nickname               直前の @give で もらった モンスターに ニックネームを つける（入力画面を ひらく）
//   @trainer トレーナーID   Trainer.csv のトレーナーと勝負する（はかせとの お試しバトルなど）
//                           終わると battle_result が入る（1=勝ち 0=負け）
//   ※@battle・@trainer で 全滅したら、台本は そこで おわり、最後に 回復した 場所へ もどる（フィールドの バトルと おなじ）。
//     台本が 立てた フラグも バトルの 前に もどるので、もういちど いどめる。
//     「@trainer 番号 continue」と 書くと、負けても 台本が つづく（はかせとの お試しバトルだけ）
//   上のどれでもないコマンドは、SetExtraCommand で渡した関数に回す（フィールド側の @stepback など）
//
// フラグ（ゲーム全体で共有・セーブ対象）：Setup に GameFlags を渡すと、台本の「$名前」がそれになる
//   @on 名前 / @off 名前 / @set $名前 = 値 / @if $名前 ... @else ... @endif
//
// 操作：Enter / Z / Space または ↓ で文送り、↑ でバックログ、選択肢は ↑↓ で選んで Enter で決定（マウスは使わない）
class NovelScene : public SceneBase
{
public:

	NovelScene(void);				// コンストラクタ
	~NovelScene(void) override;		// デストラクタ

public:

	void Init(void)		override;	// 初期化（スクリプトの読み込みもここ）
	void Load(void)		override;	// 読み込み
	void LoadEnd(void)	override;	// 読み込み後の処理
	void Update(void)	override;	// 更新
	void Draw(void)		override;	// 描画
	void Release(void)	override;	// 解放

public:

	// PushScene の前に呼ぶ。items / inventory を渡すと、スクリプトのバトルでバッグが使える（省略するとバッグは空扱い）
	void Setup(const std::string& scriptPath, const MonsterData* data, MonsterParty* party,
		const ItemData* items = nullptr, Inventory* inventory = nullptr,
		GameFlags* flags = nullptr);

	// ファイルの かわりに、台本の 文字列を 直接 わたす（Setup のあと、PushScene の前に呼ぶ。マナー問題など）
	void SetScriptText(const std::string& text) { scriptText_ = text; }

	// 台本の @heal で回復したときに呼ぶ関数（フィールド側で「最後に回復した場所」を覚えるため。省略可）
	void SetOnHeal(std::function<void(void)> onHeal) { onHeal_ = std::move(onHeal); }

	// 台本の バトルで 全滅したときに 呼ぶ関数（フィールド側で 全滅演出を 始める。省略すると 負けても 台本が つづく）
	void SetOnDefeat(std::function<void(void)> onDefeat) { onDefeat_ = std::move(onDefeat); }

	// いまの 場所の 曲（台本の「@bgm back」と、バトルの あとに もどす 曲。省略可）
	void SetFieldBgm(std::function<SoundID(void)> f) { fieldBgm_ = std::move(f); }

	// 図鑑（台本の @battle で見たモンスターを記録する。省略可）
	void SetDex(MonsterDex* dex) { dex_ = dex; }

	// 預かりボックス（手持ちが いっぱいでも 台本の バトルで つかまえられる）
	void SetBox(MonsterBox* box) { box_ = box; }

	// 台本の トレーナー戦に 勝ったときの 賞金を うけとる
	void SetOnPrize(std::function<void(int)> f) { onPrize_ = std::move(f); }

	// トレーナーの定義（台本の @trainer で使う。省略すると @trainer は何もしない）
	void SetTrainers(const TrainerData* trainers) { trainers_ = trainers; }

	// このシーンで処理しないコマンドを受け取る関数（処理したら true を返す。省略可）
	void SetExtraCommand(std::function<bool(const std::string&, const std::vector<std::string>&)> f) { extraCommand_ = std::move(f); }

	// フィールドの 人（台本の @actor・@walk など）を うごかす
	//   tick … 毎フレーム よぶ（人を 1フレーム ぶん うごかす）／ busy … うごいている あいだ true（その あいだ 台本を とめる）
	void SetFieldTick(std::function<void()> tick, std::function<bool()> busy) { fieldTick_ = std::move(tick); fieldBusy_ = std::move(busy); }

	// スクリプト内の変数を読む（終了後のフラグ確認用。PopScene後もshared_ptrを持っていれば読める）
	int GetVar(const std::string& name) const { return novel_.GetVar(name); }

private:

	// スクリプトの未知コマンドを受け取る（処理したらtrue）
	bool OnCommand(const std::string& name, const std::vector<std::string>& args);

private:

	Novel::Engine novel_;

	std::string scriptPath_;
	std::string scriptText_;		// 空でなければ、ファイルの かわりに これを 再生する
	const MonsterData* data_ = nullptr;
	MonsterParty* party_ = nullptr;
	const ItemData* items_ = nullptr;
	Inventory* inventory_ = nullptr;
	GameFlags* flags_ = nullptr;
	std::function<void(void)> onHeal_;	// @heal のときに呼ぶ（なくてもよい）
	const TrainerData* trainers_ = nullptr;	// トレーナーの定義（なくてもよい）
	std::function<bool(const std::string&, const std::vector<std::string>&)> extraCommand_;	// フィールド側のコマンド
	std::function<void()> fieldTick_;	// フィールドの 人を うごかす（毎フレーム）
	std::function<bool()> fieldBusy_;	// フィールドの 人が うごいているか
	bool waitingField_ = false;			// フィールドの 人が うごき おわるのを まっている
	MonsterBox* box_ = nullptr;			// 預かりボックス（なくてもよい）
	std::function<void(int)> onPrize_;	// 賞金を わたす 先（なくてもよい）
	MonsterDex* dex_ = nullptr;			// 図鑑（なくてもよい）	// ゲーム全体のフラグ（台本の $名前）。nullptrなら $名前 もこのシーン限り

	// @nickname：入力画面が とじるまで ノベルを 止める
	int lastGivenIndex_ = -1;		// 直前の @give で 手持ちに 入った 位置
	bool waitingName_ = false;
	bool nameDone_ = false;

	// @battle で積んだバトル。終わるまで、ノベルの進行を止める
	std::shared_ptr<BattleScene> battle_;

	// 台本の 曲：@bgm 名前 ／ @bgm back（場所の 曲）／ @bgmstop（無音）
	bool PlayStoryBgm(const std::string& name);		// 空文字は 無音。曲が 無ければ false
	std::function<SoundID(void)> fieldBgm_;			// いまの 場所の 曲（なくてもよい）
	std::string storyBgm_ = "back";					// いまの 場面の 曲（バトルから もどったら これを 鳴らしなおす）

	// 台本の バトルで 全滅したとき
	std::function<void(void)> onDefeat_;			// フィールド側の 全滅演出を 始める（なくてもよい）
	std::shared_ptr<GameFlags> flagsBefore_;		// 台本の はじめの フラグ（1回め の バトルで 全滅したら これに もどす。勝ったら もう もどさない）
	bool continueOnLose_ = false;					// いまの バトルは 負けても 台本を つづける
	bool hadBattle_ = false;						// バトルの あとの @heal は「最後に 回復した 場所」に しない
};