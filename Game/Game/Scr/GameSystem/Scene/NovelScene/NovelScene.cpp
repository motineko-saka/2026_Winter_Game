#include "NovelScene.h"
#include "../../../AppSystem/Audio/AudioManager.h"
#include "../../../AppSystem/Config/GameConfig.h"
#include <cstdlib>
#include "../SceneManager.h"
#include "../BattleScene/BattleScene.h"
#include "../NameInputScene/NameInputScene.h"
#include "../../Object/Player/PlayerProfile.h"
#include "../BattleTransition/BattleTransitionScene.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../Object/Monster/MonsterData.h"
#include "../../Object/Monster/MonsterParty.h"
#include "../../Object/Item/Inventory.h"
#include "../../Flag/GameFlags.h"
#include "../../Object/NPC/TrainerData.h"

NovelScene::NovelScene(void)
{
}

NovelScene::~NovelScene(void)
{
}

void NovelScene::Setup(const std::string& scriptPath, const MonsterData* data, MonsterParty* party,
	const ItemData* items, Inventory* inventory, GameFlags* flags)
{
	scriptPath_ = scriptPath;
	data_ = data;
	party_ = party;
	items_ = items;
	inventory_ = inventory;
	flags_ = flags;
}

void NovelScene::Init(void)
{
	battle_.reset();
	lastGivenIndex_ = -1;
	waitingName_ = false;
	nameDone_ = false;

	// 文字コードは DxLib の設定に合わせる（スクリプトファイルもその文字コードで保存すること）
	novel_.cfg.utf8 = (GetUseCharCodeFormat() == DX_CHARCODEFORMAT_UTF8);

	// キーボード操作のみ（マウスは使わない）
	novel_.cfg.useMouse = false;

	// キーは InputManager から読む（Xbox パッドのボタンも キーとして入ってくる）
	novel_.cfg.keyDown = [](int key) { return InputManager::GetInstance()->IsRawNew(key); };
	novel_.cfg.bgmVolume = AudioManager::GetInstance()->GetBgmVolume();	// オプションの音量に合わせる
	novel_.cfg.seVolume = AudioManager::GetInstance()->GetSeVolume();
	novel_.cfg.charsPerSec = GameConfig::GetInstance().GetTextCharsPerSec();	// オプションの「文字の はやさ」

	// 画面サイズに合わせる
	novel_.cfg.charaDir = "Data/Image/Character";
	novel_.cfg.choiceDir = "Data/Image/Monster/nobel";

	// ゲーム全体のフラグを、台本の $名前 から使えるようにする
	if (flags_ != nullptr)
	{
		novel_.SetGlobalFlags(&flags_->Map());
	}

	// 素材やラベルが見つからないときの警告を、出力ウィンドウに出す
	novel_.onWarning = [](const std::string& m)
		{
			OutputDebugStringA(("[novel] " + m + "\n").c_str());
		};

	novel_.SetCommandHandler([this](const std::string& name, const std::vector<std::string>& args)
		{
			return OnCommand(name, args);
		});

	// 台本の {player} を プレイヤーの 名前に する
	novel_.preprocess = [](const std::string& text) { return PlayerProfile::Apply(text); };

	// 読み込めなければ何も表示せず、最初の Update で閉じる（Load が警告を出す）
	if (!scriptText_.empty())
	{
		novel_.LoadFromString(scriptText_);	// 文字列の台本（マナー問題など）
	}
	else
	{
		novel_.Load(scriptPath_);
	}

	// ゲーム側の状態をスクリプトから見られるようにする（@if party_count >= 2 ... など）
	if (party_ != nullptr)
	{
		novel_.SetVar("party_count", party_->GetCount());
	}
}

void NovelScene::Load(void)
{
}

void NovelScene::LoadEnd(void)
{
}

void NovelScene::Update(void)
{
	// フィールドの 人（@actor など）を うごかす。@walk などの あとは うごき おわるまで 台本を とめる
	if (fieldTick_)
	{
		fieldTick_();
	}
	if (waitingField_)
	{
		if (fieldBusy_ && fieldBusy_())
		{
			return;
		}
		waitingField_ = false;
		novel_.Wait(0);	// 待ちを 解除して、つぎの 行から 再開する
	}

	// ニックネームの 入力画面から もどってきた：つづきから 再開する
	if (waitingName_)
	{
		if (!nameDone_)
		{
			return;
		}
		waitingName_ = false;
		nameDone_ = false;
		novel_.ResetInput();	// 入力画面を とじた Enter で 文字送り しないように
		novel_.Wait(0);
	}

	// バトルから戻ってきた：結果を変数に入れて、ノベルを再開する
	if (battle_ != nullptr)
	{
		const BattleScene::Result result = battle_->GetResult();
		if (result == BattleScene::Result::NONE)
		{
			return;	// まだ戦闘中
		}

		int value = 2;	// 逃げた
		if (result == BattleScene::Result::WIN)
		{
			value = 1;
		}
		else if (result == BattleScene::Result::LOSE)
		{
			value = 0;
		}
		else if (result == BattleScene::Result::CAUGHT)
		{
			value = 3;
		}
		novel_.SetVar("battle_result", value);
		if (party_ != nullptr)
		{
			novel_.SetVar("party_count", party_->GetCount());
		}
		battle_.reset();
		novel_.Wait(0);	// 待ち状態を解除して、@battle の次の行から再開する
	}

	novel_.Update();

	// スクリプトが終わったら元の画面に戻る（PopScene後は this を触らない）
	if (novel_.IsFinished())
	{
		SceneManager::GetInstance()->PopScene();
	}
}

void NovelScene::Draw(void)
{
	novel_.Draw();
}

void NovelScene::Release(void)
{
	novel_.ReleaseAssets();
	battle_.reset();
}

bool NovelScene::OnCommand(const std::string& name, const std::vector<std::string>& args)
{
	// @item 道具番号 個数  （バッグだけを使うので、手持ちがなくても動く）
	if (name == "item")
	{
		if (args.empty() || inventory_ == nullptr)
		{
			return false;
		}
		const int itemId = std::atoi(args[0].c_str());
		const int count = (args.size() > 1) ? std::atoi(args[1].c_str()) : 1;
		if (count >= 0)
		{
			AudioManager::GetInstance()->PlaySE(SoundID::SE_ITEM);
			return inventory_->Add(itemId, count);
		}
		return inventory_->Remove(itemId, -count);
	}

	if (data_ == nullptr || party_ == nullptr)
	{
		return extraCommand_ ? extraCommand_(name, args) : false;
	}

	// @give 図鑑番号 レベル
	if (name == "give")
	{
		if (args.size() < 2)
		{
			return false;
		}
		MonsterInstance monster;
		if (!MonsterParty::Create(*data_, std::atoi(args[0].c_str()), std::atoi(args[1].c_str()), monster)
			|| !party_->Add(monster))
		{
			return false;	// 存在しない図鑑番号、または手持ちが満員（警告に記録される）
		}
		novel_.SetVar("party_count", party_->GetCount());
		lastGivenIndex_ = party_->GetCount() - 1;	// @nickname で 使う
		return true;
	}

	// @nickname （直前の @give で もらった モンスターに 名前を つける）
	if (name == "nickname")
	{
		MonsterInstance* mon = (lastGivenIndex_ >= 0) ? party_->Get(lastGivenIndex_) : nullptr;
		if (mon == nullptr)
		{
			return false;	// @give の あとで 使う（警告に 記録される）
		}
		const int index = lastGivenIndex_;
		auto scene = std::make_shared<NameInputScene>();
		scene->Setup(mon->nickname + "の ニックネームは？", mon->nickname,
			[this, index](bool decided, const std::string& newName)
			{
				MonsterInstance* m = party_->Get(index);
				if (decided && m != nullptr)
				{
					m->nickname = newName;
				}
				nameDone_ = true;
			});
		SceneManager::GetInstance()->PushScene(scene);
		waitingName_ = true;
		nameDone_ = false;
		novel_.Wait(1000000000);	// 入力画面が とじるまで 止める（再開は Update 側）
		return true;
	}

	// @heal
	if (name == "heal")
	{
		party_->HealAll(*data_);
		AudioManager::GetInstance()->PlaySE(SoundID::SE_HEAL);
		if (onHeal_)
		{
			onHeal_();
		}
		return true;
	}

	// @battle 図鑑番号 レベル
	if (name == "battle")
	{
		if (args.size() < 2)
		{
			return false;
		}
		battle_ = std::make_shared<BattleScene>();
		battle_->Setup(data_, party_, std::atoi(args[0].c_str()), std::atoi(args[1].c_str()));
		battle_->SetItems(items_, inventory_);
		battle_->SetDex(dex_);
		battle_->SetPlayerImages({
		"Data/Image/Player/1.png",
		"Data/Image/Player/2.png",
		"Data/Image/Player/3.png",
		"Data/Image/Player/4.png",
		"Data/Image/Player/5.png",
			});
		BattleTransitionScene::Start(battle_, BattleIntro::WILD);	// 草むらを かきわけて 出てくる 演出

		// バトルが終わるまでノベルを止める（再開は Update 側）
		novel_.Wait(1000000000);
		return true;
	}

	// @trainer トレーナーID  （はかせとの お試しバトルなど。負けても全滅あつかいにはならない）
	if (name == "trainer")
	{
		if (args.empty() || trainers_ == nullptr || !party_->HasAlive())
		{
			return false;
		}
		const TrainerMasterData* trainer = trainers_->GetTrainer(std::atoi(args[0].c_str()));
		if (trainer == nullptr)
		{
			return false;	// Trainer.csv にないID（警告に記録される）
		}
		battle_ = std::make_shared<BattleScene>();
		battle_->SetupTrainer(data_, party_, trainer);
		battle_->SetItems(items_, inventory_);
		battle_->SetDex(dex_);
		battle_->SetPlayerImages({
		"Data/Image/Player/1.png",
		"Data/Image/Player/2.png",
		"Data/Image/Player/3.png",
		"Data/Image/Player/4.png",
		"Data/Image/Player/5.png",
			});
		BattleTransitionScene::Start(battle_, BattleIntro::TRAINER);	// 右上から 四角が 裏返る 演出

		// バトルが終わるまでノベルを止める（再開は Update 側）
		novel_.Wait(1000000000);
		return true;
	}

	// ここで処理しないコマンドは、フィールド側に回す（@stepback など）
	if (extraCommand_)
	{
		const bool handled = extraCommand_(name, args);
		if (handled && fieldBusy_ && fieldBusy_())
		{
			// 人が あるいている あいだは メッセージを けして まつ（再開は Update 側）
			waitingField_ = true;
			novel_.ClearPage();
			novel_.Wait(1000000000);
		}
		return handled;
	}
	return false;
}