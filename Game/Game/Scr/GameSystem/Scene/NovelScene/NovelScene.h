#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "../SceneBase.h"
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
//   @item 道具番号 個数     バッグに道具を入れる（個数は省略すると1。個数が負なら減らす）
//   @nickname               直前の @give で もらった モンスターに ニックネームを つける（入力画面を ひらく）
//   @trainer トレーナーID   Trainer.csv のトレーナーと勝負する（はかせとの お試しバトルなど）
//                           終わると battle_result が入る（1=勝ち 0=負け）。負けても全滅あつかいにはならない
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
};