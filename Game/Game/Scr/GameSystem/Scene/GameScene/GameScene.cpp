#include "GameScene.h"
#include "../../../AppSystem/Audio/AudioManager.h"

#include <algorithm>
#include <queue>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include "../SceneManager.h"
#include "../PauseScene/PauseScene.h"
#include "../TitleScene/TitleScene.h"
#include "../BattleScene/BattleScene.h"
#include "../MapScene/MapScene.h"
#include "../GameClerScene/GameClerScene.h"
#include "../NovelScene/NovelScene.h"
#include "../ShopScene/ShopScene.h"
#include "../BoxScene/BoxScene.h"
#include "../DexScene/DexScene.h"
#include "../DaycareScene/DaycareScene.h"
#include "../SaveSlotScene/SaveSystem.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../Object/Player/Player.h"
#include "../../../AppSystem/Camera/Camera2D.h"
#include "../BattleTransition/BattleTransitionScene.h"
#include "../../../Common/DebugView.h"
#include "../../../Common/DebugWalk.h"
#include "../DebugStageScene/DebugStageScene.h"
#include "../DebugMonsterScene/DebugMonsterScene.h"
#include "../DebugItemScene/DebugItemScene.h"
#include "../DebugStoryScene/DebugStoryScene.h"
#include "../../../Common/DebugItem.h"
#include "../../Object/Stage/StageManager.h"
#include "../../UI/UiSkin.h"
#include "../NameInputScene/NameInputScene.h"
#include "../../Object/Player/PlayerProfile.h"
#include "../../Object/Monster/MonsterGrowth.h"

namespace
{
	// 文字列を区切り文字で分ける（空の要素も残す）
	std::vector<std::string> SplitBy(const std::string& s, char sep)
	{
		std::vector<std::string> out;
		size_t start = 0;
		while (true)
		{
			const size_t pos = s.find(sep, start);
			if (pos == std::string::npos)
			{
				out.push_back(s.substr(start));
				break;
			}
			out.push_back(s.substr(start, pos - start));
			start = pos + 1;
		}
		return out;
	}

	// 歩きのコマを切り替えるピクセル数（これだけ歩くごとに次のコマ）
	const int TRAINER_WALK_ANIM_PIXELS = 12;

	// NPC（トレーナー・画像付きイベント）を描く高さ（ピクセル）
	// 画像の大きさに関係なく、この高さにそろえて描く（横は縦横比を保つ）
	// プレイヤーは 64x64 の画像を 0.5倍で描いている → 32。プレイヤーの倍率を変えたら、ここも 64×倍率 にする
	const int TRAINER_DRAW_HEIGHT = 32;

	// 地名を出しておくフレーム数（最後の30フレームで消えていく）
	const int STAGE_NAME_FRAMES = 150;

	// ---------- ゲームクリア（α版） ----------
	// このトレーナー（Trainer.csv の id）に勝ったらゲームクリア
	// ※GrandPalace.csv の統率者（グランドマスター）がいればそちらが優先。これは CSV が無いときの予備
	const int CLEAR_TRAINER_ID = 105;

	// 統率者（グランドマスター）に はじめて 勝ったとき、クリア画面の まえに 再生する エンディングの 台本（Tools/story_scripts.py）
	const char* const ENDING_SCRIPT = "Data/Story/ending.txt";

	// ---------- はじめからのときの持ち物 ----------
	// true にすると、テスト用に Item.csv の ID 1〜20 を5個ずつ持たせる（デバッグ用）
	const bool DEBUG_GIVE_ALL_ITEMS = false;
	const int START_MONEY = 3000;		// はじめの所持金

	// 「はじめから」の開始位置：自分の家の2階（StageList.csv の 15）、ベッドの横
	const int NEW_GAME_STAGE_ID = 15;
	const int NEW_GAME_TILE_X = 7;
	const int NEW_GAME_TILE_Y = 5;

	// 全滅して、まだ一度も回復していないときに戻る場所：自分の家の1階（おかあさんの前）
	const int HOME_STAGE_ID = 6;
	const int HOME_TILE_X = 11;
	const int HOME_TILE_Y = 5;
	// はじめの持ち物：{ アイテムID, 個数 }
	const int START_ITEMS[][2] =
	{
		{ 1, 3 },	// やくそう
		{ 12, 10 },	// こはくの宝珠（レビュー「ボールが すくない」で 5 → 10）
	};

	// 画像をタイルの中央に、高さ TRAINER_DRAW_HEIGHT にそろえて描く（mirror = 左右反転）
	void DrawTrainerImage(int img, int tileX, int tileY, int csx, int csy, bool mirror)
	{
		int w = 0;
		int h = 0;
		GetGraphSize(img, &w, &h);
		const double scale = (h > 0) ? static_cast<double>(TRAINER_DRAW_HEIGHT) / h : 1.0;
		const int dw = static_cast<int>(w * scale);
		const int dh = static_cast<int>(h * scale);
		const int x0 = tileX + (csx - dw) / 2;
		const int y0 = tileY + (csy - dh) / 2;
		if (mirror)
		{
			DrawExtendGraph(x0 + dw, y0, x0, y0 + dh, img, true);
		}
		else
		{
			DrawExtendGraph(x0, y0, x0 + dw, y0 + dh, img, true);
		}
	}

	// 「@」以降の指定を読み取る。  "ken.png@4" → 列4、 "ken.png@3x4" → 列3・行4
	// 指定がない、または書式が違うときは false（path などは変更しない）
	bool ParseSuffix(const std::string& spec, std::string& path, int& cols, int& rows)
	{
		const size_t at = spec.rfind('@');
		if (at == std::string::npos || at == 0 || at + 1 >= spec.size())
		{
			return false;
		}

		const std::string s = spec.substr(at + 1);
		try
		{
			size_t pos = 0;
			const int c = std::stoi(s, &pos);
			int r = 0;
			if (pos < s.size())
			{
				if (s[pos] != 'x' || pos + 1 >= s.size())
				{
					return false;
				}
				size_t pos2 = 0;
				r = std::stoi(s.substr(pos + 1), &pos2);
				if (pos + 1 + pos2 != s.size())
				{
					return false;
				}
			}
			if (c < 1 || c > 16 || r < 0 || r > 16)
			{
				return false;
			}
			path = spec.substr(0, at);
			cols = c;
			rows = r;
			return true;
		}
		catch (const std::exception&)
		{
			return false;
		}
	}

	// 1枚の画像を横に n 等分して読み込む（n が1なら普通に1枚）。失敗したら空
	std::vector<int> LoadFrames(const std::string& path, int n)
	{
		std::vector<int> out;
		const int whole = LoadGraph(path.c_str());
		if (whole < 0)
		{
			return out;
		}
		if (n <= 1)
		{
			out.push_back(whole);
			return out;
		}

		int w = 0;
		int h = 0;
		GetGraphSize(whole, &w, &h);
		DeleteGraph(whole);
		if (w < n || h <= 0)
		{
			return out;
		}

		std::vector<int> handles(n, -1);
		if (LoadDivGraph(path.c_str(), n, n, 1, w / n, h, handles.data()) != -1)
		{
			out = handles;
		}
		return out;
	}

	// 立ち絵＋歩きA＋歩きB のコマを作る（読み込めなかったものは飛ばす。全部ないなら空）
	// 立ち絵がないときは、歩きAを立ち絵として使う
	std::vector<int> BuildFrames(int stand, int walkA, int walkB)
	{
		std::vector<int> v;
		const int first = (stand >= 0) ? stand : ((walkA >= 0) ? walkA : walkB);
		if (first < 0)
		{
			return v;
		}
		v.push_back(first);
		if (walkA >= 0)
		{
			v.push_back(walkA);
		}
		if (walkB >= 0)
		{
			v.push_back(walkB);
		}
		return v;
	}

	// 画像の指定を読み込む（書き方は TrainerData.h のコメント参照）
	TrainerSprite LoadTrainerSprite(const std::string& spec)
	{
		TrainerSprite sp;
		if (spec.empty())
		{
			return sp;
		}

		// フォルダ指定（末尾が / ）：プレイヤーと同じファイル名の画像を読み込む
		//   Idle.png                … 立ち絵（下向き）
		//   Walk_1.png, Walk_2.png        … 下向きの歩き
		//   Back_Walk_1.png, Back_Walk_2.png … 上向きの歩き
		//   Beside_1.png, Beside_2.png    … 右向きの歩き（左向きは、これを左右反転して使う）
		//   省略できる立ち絵：Back_Idle.png（上向き）、Beside_Idle.png（横向き）。なければ歩きAを使う
		if (spec.back() == '/' || spec.back() == '\\')
		{
			auto load = [&spec](const char* name) { return LoadGraph((spec + name).c_str()); };

			const int idle = load("Idle.png");
			const int down1 = load("Walk_1.png");
			const int down2 = load("Walk_2.png");
			const int up1 = load("Back_Walk_1.png");
			const int up2 = load("Back_Walk_2.png");
			const int back = load("Back_Idle.png");
			const int side1 = load("Beside_1.png");
			const int side2 = load("Beside_2.png");
			const int sideIdle = load("Beside_Idle.png");

			const int UP = static_cast<int>(TrainerDir::UP);
			const int DOWN = static_cast<int>(TrainerDir::DOWN);
			const int LEFT = static_cast<int>(TrainerDir::LEFT);
			const int RIGHT = static_cast<int>(TrainerDir::RIGHT);

			sp.frames[DOWN] = BuildFrames(idle, down1, down2);
			sp.frames[UP] = BuildFrames(back, up1, up2);
			sp.frames[RIGHT] = BuildFrames(sideIdle, side1, side2);

			// 左向きは右向きと同じ画像を、左右反転して使う
			sp.frames[LEFT] = sp.frames[RIGHT];
			sp.mirror[LEFT] = true;
			return sp;
		}

		// 向きごとに指定：上|下|左|右 （それぞれ ken.png または ken.png@3）
		if (spec.find('|') != std::string::npos)
		{
			const std::vector<std::string> parts = SplitBy(spec, '|');
			for (size_t i = 0; i < sp.frames.size() && i < parts.size(); i++)
			{
				if (parts[i].empty())
				{
					continue;
				}
				std::string path = parts[i];
				int cols = 1;
				int rows = 0;
				ParseSuffix(parts[i], path, cols, rows);
				sp.frames[i] = LoadFrames(path, cols);
			}
			return sp;
		}

		std::string path;
		int cols = 1;
		int rows = 0;
		if (ParseSuffix(spec, path, cols, rows))
		{
			// ken.png@4 … 横に4等分。左から 上・下・左・右（歩きなし）
			if (rows == 0 && cols == 4)
			{
				const std::vector<int> handles = LoadFrames(path, 4);
				if (handles.size() == 4)
				{
					for (size_t i = 0; i < 4; i++)
					{
						sp.frames[i].push_back(handles[i]);
					}
				}
				return sp;
			}

			// ken.png@3x4 … 横が歩きのコマ、縦が 上・下・左・右
			if (rows == 4)
			{
				const int whole = LoadGraph(path.c_str());
				if (whole < 0)
				{
					return sp;
				}
				int w = 0;
				int h = 0;
				GetGraphSize(whole, &w, &h);
				DeleteGraph(whole);

				std::vector<int> handles(static_cast<size_t>(cols) * 4, -1);
				if (w >= cols && h >= 4
					&& LoadDivGraph(path.c_str(), cols * 4, cols, 4, w / cols, h / 4, handles.data()) != -1)
				{
					for (int d = 0; d < 4; d++)
					{
						sp.frames[d].assign(handles.begin() + d * cols, handles.begin() + (d + 1) * cols);
					}
				}
			}
			return sp;	// 上記以外の書き方は読み込まない
		}

		// 1枚だけ：どの向きでも同じ画像
		const int handle = LoadGraph(spec.c_str());
		if (handle >= 0)
		{
			for (auto& f : sp.frames)
			{
				f.push_back(handle);
			}
		}
		return sp;
	}

	// 表示するコマを選ぶ。立っているときは先頭のコマ。
	//   歩いているとき … 3コマ以上なら、先頭（立ち絵）を除いたコマを順に。2コマなら交互に。
	int PickFrame(const std::vector<int>& frames, bool walking, int walkedPixels)
	{
		const int n = static_cast<int>(frames.size());
		if (n == 0)
		{
			return -1;
		}
		if (!walking || n == 1)
		{
			return frames[0];
		}

		const int step = walkedPixels / TRAINER_WALK_ANIM_PIXELS;
		if (n == 2)
		{
			return frames[step % 2];
		}
		return frames[1 + step % (n - 1)];
	}

	// 向きを1マス分の移動量に直す
	void DirToVector(TrainerDir dir, int& dx, int& dy)
	{
		dx = 0;
		dy = 0;
		switch (dir)
		{
		case TrainerDir::UP:	dy = -1;	break;
		case TrainerDir::DOWN:	dy = 1;		break;
		case TrainerDir::LEFT:	dx = -1;	break;
		case TrainerDir::RIGHT:	dx = 1;		break;
		}
	}

	// (fromX, fromY) のマスから、となりの (toX, toY) のマスを見る向き
	// 同じマスのときは false（向きを変えない）
	bool DirToward(int fromX, int fromY, int toX, int toY, TrainerDir& dir)
	{
		const int dx = toX - fromX;
		const int dy = toY - fromY;
		if (dx == 0 && dy == 0)
		{
			return false;
		}
		if (std::abs(dx) >= std::abs(dy))
		{
			dir = (dx > 0) ? TrainerDir::RIGHT : TrainerDir::LEFT;
		}
		else
		{
			dir = (dy > 0) ? TrainerDir::DOWN : TrainerDir::UP;
		}
		return true;
	}
}

GameScene::GameScene(void)
{
}

GameScene::~GameScene(void)
{
}

void GameScene::Init(void)
{

	//mainScreenId_ = MakeScreen(Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, true);
	StageManager::GetInstance()->Init();

	player_->Init();

	// マップ画面（そらをとぶ）と つなぐ
	MapScene::SetGameHooks(
		[this](int placeStageId) { return flags_.IsOn("visited_" + std::to_string(placeStageId)); },
		[this](int stageId, int tileX, int tileY) { FlyTo(stageId, tileX, tileY); },
		[]() { return StageManager::GetInstance()->GetCurrentStageId(); });

	monsterData_.Init();
	monsterParty_.Init();

	itemData_.Init();
	inventory_.Init();
	monsterBox_.Init();
	dex_.Init();
	daycare_.Init();
	stepStageId_ = -1;

	trainerData_.Init();
	eventData_.Init();
	shopData_.Init();
	flags_.Clear();
	autoFired_.clear();
	retryWait_.clear();
	eventFacing_.clear();
	trainerFacing_.clear();
	lastEventTileX_ = -1;
	lastEventTileY_ = -1;
	defeatedTrainers_.clear();
	battleTrainerId_ = -1;
	lastStageId_ = -1;
	money_ = 0;
	trainerTileOverride_.clear();
	trainerMoves_.clear();
	trainerEventPhase_ = TrainerEventPhase::NONE;
	currentSlot_ = -1;
	pendingRematchId_ = -1;
	playFrames_ = 0;

	healStageId_ = -1;
	healPosX_ = 0.0f;
	healPosY_ = 0.0f;

	PlayerProfile::SetName("");		// 名前は もとに もどす（つづきから なら セーブデータで 上書き）
	askPlayerName_ = false;

	warpPhase_ = WarpPhase::NONE;
	warpTimer_ = 0;
	arrivalTimer_ = 0;
	arrivalName_.clear();

	// はじめの持ち物と所持金（DEBUG_GIVE_ALL_ITEMS が true なら、テスト用に全部5個ずつ）
	if (DEBUG_GIVE_ALL_ITEMS)
	{
		for (int id = 1; id <= 20; id++)
		{
			if (itemData_.GetItem(id) != nullptr)
			{
				inventory_.Add(id, 5);
			}
		}
	}
	else
	{
		for (const auto& entry : START_ITEMS)
		{
			if (itemData_.GetItem(entry[0]) != nullptr)
			{
				inventory_.Add(entry[0], entry[1]);
			}
		}
	}
	money_ = START_MONEY;

	// 「はじめから」は自分の家の2階で目をさますところから（「つづきから」は、このあとセーブ位置で上書きされる）
	PlaceAtNewGameStart();

	// 図鑑番号7番のモンスターをLv5で手持ちに入れる
	//MonsterInstance starter;
	//if (MonsterParty::Create(monsterData_, 7, 5, starter))
	//{
	//	monsterParty_.Add(starter);
	//}
}

void GameScene::Load(void)
{
	StageManager::GetInstance()->CreateInstance();
	StageManager::GetInstance()->Load();

	player_ = new Player();

	player_->Load();

	monsterData_.Load();
	itemData_.Load();
	trainerData_.Load();
	palaceData_.Load();		// Palace.csv / GrandPalace.csv
	eventData_.Load();
	shopData_.Load();
	fieldSound_.Load("Data/Map/Mapcsv/FootStep.csv");	// あるく 音
}

void GameScene::LoadEnd(void)
{
	// サウンド：タイトルの音を消して、フィールドとバトルの音を読み込む
	// （バトルはフィールドの上に急に積まれるので、先に読み込んでおく）
	AudioManager* audio = AudioManager::GetInstance();
	audio->DeleteSceneSound(LoadScene::TITLE);
	audio->DeleteSceneSound(LoadScene::GAME_CLEAR);
	audio->LoadSceneSound(LoadScene::GAME);
	audio->LoadSceneSound(LoadScene::BATTLE);

	StageManager::GetInstance()->LoadEnd();

	player_->LoadEnd();

	// 初期化
	Init();

	// 「つづきから」のときは、初期化のあとにセーブデータを上書きして読み込む
	if (loadSlot_ >= 0)
	{
		LoadGame(loadSlot_);
		loadSlot_ = -1;
	}
	else
	{
		askPlayerName_ = true;		// 「はじめから」：さいしょに 名前を きめる
	}
}

void GameScene::Update(void)
{
	// 台本で 出した 人は、台本が おわったら きえる
	//（全滅の 暗転中は、まっくらに なるまで のこす。RecoverFromDefeat で けす）
	if (defeatPhase_ != DefeatPhase::FADE_OUT && (!storyActors_.empty() || playerEmoteTimer_ > 0))
	{
		storyActors_.clear();
		playerEmoteTimer_ = 0;
	}

	// 「はじめから」：さいしょに 主人公の 名前を きめる（何も 入れずに けってい／やめる なら もとの 名前）
	if (askPlayerName_)
	{
		askPlayerName_ = false;
		auto scene = std::make_shared<NameInputScene>();
		scene->Setup("あなたの なまえは？", PlayerProfile::DefaultName(),
			[](bool decided, const std::string& name)
			{
				if (decided)
				{
					PlayerProfile::SetName(name);
				}
			});
		SceneManager::GetInstance()->PushScene(scene);
		return;
	}

	// プレイ時間
	playFrames_++;

	// 再戦の確認で「はい」を選んだら、台本が終わってこの画面に戻ってきたところで勝負を始める
	if (pendingRematchId_ >= 0)
	{
		const int rematchId = pendingRematchId_;
		pendingRematchId_ = -1;
		if (battle_ == nullptr && monsterParty_.HasAlive())
		{
			for (const TrainerSpawn& s : trainerData_.GetSpawns())
			{
				// 大宮殿の「ほんきの しょうぶ」は、マップに 立っている 人とは べつの トレーナーID
				const bool strong = (palaceData_.GetStrongId(s.trainerId) == rematchId);
				if ((s.trainerId == rematchId || strong) && s.stageId == StageManager::GetInstance()->GetCurrentStageId())
				{
					TrainerSpawn foe = s;
					foe.trainerId = rematchId;
					StartTrainerBattle(foe);
					return;
				}
			}
		}
	}

	// バトルが終わっていたら、結果を受け取って処理する
	CheckBattleResult();

	// 手持ち・ボックスにいるモンスターを図鑑に「つかまえた」として記録する（もらった・進化した も含む）
	dex_.SyncCaught(monsterParty_, &monsterBox_);

	// ロザリオの数をフラグ rosario に、8個そろったら grand_palace_open を立てる（Event.csv の条件用）
	palaceData_.SyncRosarioFlags(flags_);
	SyncLegendFlags();

#ifdef _DEBUG
	// デバッグ：F1 でロザリオを全部もらう（大宮殿のテスト用）
	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_F1))
	{
		for (const auto& p : palaceData_.GetPalaces())
		{
			flags_.On(PalaceData::RosarioFlag(p.id));
		}
	}

	// デバッグ：F2 で「どこでも はいれる モード」を 入れる／切る（Common/DebugWalk.h）
	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_F2))
	{
		DebugWalk::Toggle();
		AudioManager::GetInstance()->PlaySE(DebugWalk::IsOn() ? SoundID::SE_DECIDE : SoundID::SE_CANCEL);
	}
#endif

	// フィールドのBGM（ステージ専用の曲があればそれ、なければ BGM_FIELD。SoundTable::GetFieldBgm）
	{
		const int stageId = StageManager::GetInstance()->GetCurrentStageId();
		AudioManager::GetInstance()->PlayBGM(SoundTable::GetFieldBgm(stageId, MapScene::PlaceOf(stageId)), AudioManager::BGM_FADE);
	}

	if (stageNameTimer_ > 0)
	{
		stageNameTimer_--;
	}

	// 相打ちで 勝った などで、手持ちが みんな たおれたまま フィールドに もどってきたら 全滅あつかい
	if (defeatPhase_ == DefeatPhase::NONE && battle_ == nullptr
		&& monsterParty_.GetCount() > 0 && !monsterParty_.HasAlive())
	{
		StartDefeat();
	}

	// 全滅演出中は操作を受け付けない
	if (defeatPhase_ != DefeatPhase::NONE)
	{
		UpdateDefeat();
		return;
	}

	// トレーナーに見つかった演出中は操作を受け付けない
	if (trainerEventPhase_ != TrainerEventPhase::NONE)
	{
		UpdateTrainerEvent();
		return;
	}

	// 扉・階段の ワープ中（暗転・明転）は操作を受け付けない
	if (warpPhase_ != WarpPhase::NONE)
	{
		UpdateWarp();
		return;
	}

	// 到着の 演出（はじめて おとずれた 町）は 時間で 消える（そのあいだも 歩ける）
	if (arrivalTimer_ > 0)
	{
		arrivalTimer_--;
	}

	// メニュー画面を作る（手持ち・バッグ・セーブ処理を渡す）
	auto makePause = [this]()
		{
			auto pause = std::make_shared<PauseScene>();
			pause->Setup(&monsterData_, &monsterParty_, &itemData_, &inventory_,
				[this]() { return SaveGame(); });
			pause->SetBox(&monsterBox_);		// メニューの「ボックス」で開けるように
			pause->SetDex(&dex_);				// メニューの「ずかん」で開けるように
			pause->SetPlayerInfo(money_, palaceData_.SyncRosarioFlags(flags_), palaceData_.GetRequiredRosarios());
			pause->SetPlayTime(playFrames_ / 60);	// 「トレーナー」画面の プレイじかん
			{
				// 「トレーナー」画面の しょうごう
				const int masterId = palaceData_.GetGrandMasterId();
				const int strongId = palaceData_.GetStrongId(masterId);
				if (strongId > 0 && defeatedTrainers_.count(strongId) > 0)	{ pause->SetTitle("しんの グランドマスター"); }
				else if (defeatedTrainers_.count(masterId) > 0)				{ pause->SetTitle("グランドマスター"); }
			}
			pause->SetObjective(GetObjectiveText());	// メニューに「つぎの もくてき」
			pause->SetOnRepel([this](int steps)			// まよけの おふだ
				{
					if (flags_.Get(REPEL_FLAG) > 0)
					{
						return false;
					}
					flags_.Set(REPEL_FLAG, steps);
					return true;
				});
			return pause;
		};

	// ポーズ画面を積む（ESC か TAB）
	auto* input = InputManager::GetInstance();
	if (input->IsTrgDown(KEY_INPUT_ESCAPE) || input->IsTrgDown(KEY_INPUT_TAB))
	{
		SceneManager::GetInstance()->PushScene(makePause());
	}
	// ---- ショートカット（メニューを とばして ひらく。もどると フィールドへ） ----
	else if (input->IsTrgDown(KEY_INPUT_B) || input->IsTrgDown(KEY_INPUT_Q))		// B（パッドの LB＝Q）：バッグ
	{
		auto pause = makePause();
		pause->SetStartPage(PauseScene::StartPage::BAG);
		SceneManager::GetInstance()->PushScene(pause);
	}
	else if (input->IsTrgDown(KEY_INPUT_N) || input->IsTrgDown(KEY_INPUT_E))		// N（パッドの RB＝E）：てもちの モンスター
	{
		auto pause = makePause();
		pause->SetStartPage(PauseScene::StartPage::PARTY);
		SceneManager::GetInstance()->PushScene(pause);
	}
	else if (input->IsTrgDown(KEY_INPUT_C))		// C：ボックス
	{
		auto boxScene = std::make_shared<BoxScene>();
		boxScene->Setup(&monsterData_, &monsterParty_, &monsterBox_);
		SceneManager::GetInstance()->PushScene(boxScene);
	}
	else if (input->IsTrgDown(KEY_INPUT_V))		// V：ずかん
	{
		auto dexScene = std::make_shared<DexScene>();
		dexScene->Setup(&monsterData_, &dex_);
		SceneManager::GetInstance()->PushScene(dexScene);
	}

	// バトル画面に遷移
	//if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_RETURN))
	//{
	//	SceneManager::GetInstance()->PushScene(std::make_shared<BattleScene>());
	//}

	// マップ画面に遷移
	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_M))
	{
		SceneManager::GetInstance()->PushScene(std::make_shared<MapScene>());
	}

#ifdef _DEBUG
	// デバッグ：F5 で「モンスター へんしゅう」
	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_F5))
	{
		SceneManager::GetInstance()->PushScene(std::make_shared<DebugMonsterScene>(&monsterData_, &itemData_, &monsterParty_,
			[this](const MonsterInstance& enemy) { debugEnemy_ = std::make_shared<MonsterInstance>(enemy); }));
		return;
	}
	// デバッグ：F6 で「どうぐ へんしゅう」
	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_F6))
	{
		SceneManager::GetInstance()->PushScene(std::make_shared<DebugItemScene>(&itemData_, &inventory_, &money_));
		return;
	}
	// デバッグ：F7 で「ものがたり」（すすみ具合を かえる）
	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_F7))
	{
		OpenDebugStory();
		return;
	}
	if (debugEnemy_ != nullptr)
	{
		const std::shared_ptr<MonsterInstance> enemy = debugEnemy_;
		debugEnemy_ = nullptr;
		if (battle_ == nullptr && monsterParty_.HasAlive())
		{
			StartBattle(enemy->monsterId, enemy->level, enemy.get());
			return;
		}
	}

	// デバッグ：F4 で「ばしょ いちらん」（ぜんぶの 町・道・建物の 中へ とべる）
	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_F4))
	{
		SceneManager::GetInstance()->PushScene(std::make_shared<DebugStageScene>(
			[this](int stageId, int tileX, int tileY)
			{
				StageManager* sm = StageManager::GetInstance();
				const float x = static_cast<float>(tileX * sm->GetChipSizeX() + sm->GetChipSizeX() / 2);
				const float y = static_cast<float>(tileY * sm->GetChipSizeY() + sm->GetChipSizeY() / 2);
				StartWarp(stageId, x, y, MapFade::KindOf(sm->GetCurrentStageId(), stageId));
			}));
		return;
	}
#endif

	// ストーリーを再生（テスト用：Nキー。本番ではマップのイベントやNPCから StartStory を呼ぶ）
	//if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_N))
	//{
	//	StartStory("Data/Story/prologue.txt");
	//	return;
	//}

	// フラグで かわる マス（FlagTile.csv：パレスの 水位 など）を いまの フラグに あわせる
	StageManager::GetInstance()->ApplyFlagTiles([this](const std::string& cond) { return flags_.Check(cond); });

	// イベントの出現条件はフラグで変わるので、通行不可マスは毎フレーム作り直す
	RebuildTrainerBlocks();

	StageManager::GetInstance()->Update();

	player_->Update();

	// 扉・階段に 乗ったら、すぐには とばずに 画面を 暗くしてから 行き先へ（UpdateWarp）
	{
		int warpStage = -1;
		float warpX = 0.0f;
		float warpY = 0.0f;
		if (player_->TakePendingWarp(warpStage, warpX, warpY))
		{
			StartWarp(warpStage, warpX, warpY, MapFade::KindOf(StageManager::GetInstance()->GetCurrentStageId(), warpStage));
			return;
		}
	}

	// あるく 音（地面の チップで かわる。FootStep.csv）
	fieldSound_.UpdateStep(static_cast<float>(player_->GetWorldPosX()), static_cast<float>(player_->GetWorldPosY()),
		player_->IsRunning(), player_->IsForcedMoving(), player_->IsJumping(), StageManager::GetInstance()->IsSurfing());

	// うごく トレーナー（あたりを 見まわす・いったり きたり・うろうろ）
	UpdateTrainerMoves();

	// 足もとを 知らせる（草むらに ふみこんだら ガサガサ ゆれる）
	StageManager::GetInstance()->NotifyStep(static_cast<float>(player_->GetWorldPosX()), static_cast<float>(player_->GetWorldPosY() + 12));

	// ステージが切り替わったら、トレーナーが立っているマスを通行不可にし直す
	const bool stageChanged = (StageManager::GetInstance()->GetCurrentStageId() != lastStageId_);
	if (stageChanged)
	{
		lastStageId_ = StageManager::GetInstance()->GetCurrentStageId();
		RebuildTrainerBlocks();

		// 行ったことの ある 場所を おぼえる（マップ画面で 明るく なり、そらをとぶで 行ける。建物の 中は その 町）
		const int place = MapScene::PlaceOf(lastStageId_);
		if (!retryWait_.empty() && place != retryWaitPlace_)
		{
			retryWait_.clear();		// 負けた 町を 出た：つぎに 来たら もういちど いどめる
		}
		bool firstVisit = false;
		if (place >= 0)
		{
			firstVisit = !flags_.IsOn("visited_" + std::to_string(place));
			flags_.On("visited_" + std::to_string(place));
		}

		// はじめて おとずれた 町なら「ようやく ついた！」の 演出（大きな 地名）
		if (firstVisit && place == lastStageId_ && MapScene::IsTown(lastStageId_))
		{
			const std::string townName = StageManager::GetInstance()->GetStageName(lastStageId_);
			if (!townName.empty())
			{
				arrivalName_ = townName;
				arrivalTimer_ = ARRIVAL_FRAMES;
				FieldSound::Play("town_first");
			}
		}

		// 地名を出す（StageList.csv の9列目）。同じ名前のマップどうしの移動では出さない
		// 地名が空のマップ（家の中など）では何も出さず、前の地名を覚えたままにする
		// （家から外に出たときに、町の名前がもう一度出ないように）
		const std::string name = StageManager::GetInstance()->GetStageName(lastStageId_);
		if (!name.empty() && name != stageName_ && arrivalTimer_ <= 0)
		{
			stageNameTimer_ = STAGE_NAME_FRAMES;	// 到着の 演出を 出すときは 小さい 地名は 出さない
			if (MapScene::IsTown(lastStageId_) && !stageName_.empty())
			{
				FieldSound::Play("town");		// 町に もどってきた
			}
		}
		if (!name.empty())
		{
			stageName_ = name;
		}

		// 新しいマップに来たので、AUTO イベントと TOUCH の判定をやり直す
		autoFired_.clear();

		// 話しかけて こちらを向いた人は、元の向きに戻す
		eventFacing_.clear();
		trainerFacing_.clear();

		// 見つけて歩いてきたトレーナーは、マップを移動したら元の立ち位置に戻す（うごく トレーナーも）
		trainerTileOverride_.clear();
		trainerMoves_.clear();
		RebuildTrainerBlocks();
		lastEventTileX_ = -1;
		lastEventTileY_ = -1;
	}

	// プレイヤーのワールド座標を渡す
	Camera2D::GetInstance()->ScreenMove(player_->GetWorldPosX(), player_->GetWorldPosY());

	// なみのり：足もとが 水なら なみのり中（ワープで 水の 上に 来たときも）、陸に あがったら おわり
	UpdateSurf();

	// 1歩 あるいた：まよけ・なつき度・タマゴ・あずかりや
	if (OnStep())
	{
		return;
	}

	// マップ上のイベント（手持ちがいなくても動く）
	if (CheckEvents())
	{
		return;
	}

	// かぎの かかった 扉（中に 入れない 家）を 調べた
	if (CheckLockedDoor())
	{
		return;
	}

	// 水の ほうを 向いて しらべた：なみのり
	if (CheckSurfStart())
	{
		return;
	}

	// エンカウント判定(指定チップを踏んだ時に確率で遭遇)
	// 戦えるモンスターがいない／バトル結果の処理待ちのときは判定しない
	//（デバッグの「どこでも はいれる モード」の あいだは、話しかけた ときだけ）
	if (battle_ == nullptr && monsterParty_.HasAlive())
	{
		// 隣のトレーナーに話しかけたら勝負（宮殿の主など、視線0のトレーナーはこれでだけ始まる）
		if (CheckTrainerTalk())
		{
			return;
		}

		if (DebugWalk::IsOn())
		{
			return;
		}

		// トレーナーに見つかったら勝負（野生のエンカウントより優先）
		if (CheckTrainerSight())
		{
			return;
		}

		int monsterId, level;
		if (StageManager::GetInstance()->CheckEncounter(
			player_->GetWorldPosX(), player_->GetWorldPosY(), monsterId, level)
			&& !(flags_.Get(REPEL_FLAG) > 0 && level < LeadLevel()))	// まよけ：先頭の 子より よわい 野生は 出ない
		{
			StartBattle(monsterId, level);
		}
	}
}

void GameScene::Draw(void)
{

	// 画面のズーム処理
	//SetDrawScreen(mainScreenId_);

	//ClearDrawScreen();

	StageManager::GetInstance()->Draw();
	DrawTrainers();
	DrawEvents();
	DrawStoryActors(true);		// プレイヤーより うえ（おく）に いる 人
	DrawSurfRide();				// なみのり中の のりもの（プレイヤーの 下）
	player_->Draw();
	DrawStoryActors(false);		// プレイヤーより した（てまえ）に いる 人・ふきだし

	// 鳥居の 上の 横木など、くぐる ものは キャラより 上に 描く（TileAnim.csv の OVER）
	StageManager::GetInstance()->DrawOver();

#ifdef _DEBUG
	// デバッグ表示：今いるマスのチップ番号と、足元が通行不可かどうか（F3 で 出す／消す）
	if (DebugView::IsVisible())
	{
		StageManager* sm = StageManager::GetInstance();
		int tx, ty, ground, object;
		sm->GetChipNos(player_->GetWorldPosX(), player_->GetWorldPosY(), tx, ty, ground, object);
		DrawFormatString(0, 60, 0xffff00, "Stage=%d Tile=(%d,%d) ground=%d object=%d",
			sm->GetCurrentStageId(), tx, ty, ground, object);
		// 足もとの 当たり判定の 四角（数値は Player.cpp の HIT_HALF_W・HIT_TOP・HIT_BOTTOM と おなじ）
		const float px = static_cast<float>(player_->GetWorldPosX());
		const float py = static_cast<float>(player_->GetWorldPosY());
		const bool blocked = sm->IsAreaBlocked(px - 12.0f, py + 0.0f, px + 12.0f, py + 15.0f);
		DrawFormatString(0, 80, 0xffff00, "HitBlocked=%d", blocked ? 1 : 0);
		Camera2D* cam = Camera2D::GetInstance();
		DrawBox(cam->WorldToScreenX(static_cast<int>(px - 12.0f)), cam->WorldToScreenY(static_cast<int>(py + 0.0f)),
			cam->WorldToScreenX(static_cast<int>(px + 12.0f)), cam->WorldToScreenY(static_cast<int>(py + 15.0f)),
			blocked ? 0xff0000 : 0x00ffff, FALSE);
	}
#endif

#ifdef _DEBUG
	// デバッグ：「どこでも はいれる モード」の しるし（F3 で 消しても これは のこす）
	if (DebugWalk::IsOn())
	{
		DrawString(10, Application::SCREEN_SIZE_Y - 34, "[DEBUG] どこでも はいれる（F2：おわり　F4：ばしょ いちらん）", 0xff7878);
	}
	if (DebugItem::IsInfinite())
	{
		DrawString(10, Application::SCREEN_SIZE_Y - 64, "[DEBUG] どうぐが へらない（F6）", 0xff7878);
	}
#endif

	// 地名
	DrawStageName();

	// はじめて おとずれた 町の 到着演出
	DrawArrival();

	// 扉・階段の 暗転
	DrawWarpFade();

	// 全滅演出（暗転とメッセージ）
	DrawDefeat();

	//SetDrawScreen(DX_SCREEN_BACK);

	//ClearDrawScreen();

	//DrawRotaGraph(
	//	Application::SCREEN_SIZE_X / 2, 
	//	Application::SCREEN_SIZE_Y / 2, 
	//	2.0, 0.0, mainScreenId_, true);

}

void GameScene::Release(void)
{
	MapScene::ClearGameHooks();

	player_->Release();
	delete player_;

	StageManager::GetInstance()->Release();
	StageManager::DeleteInstance();

	battle_ = nullptr;

	// 同じ画像を複数の向きで使っていることがあるので、重複を除いてから削除する
	std::set<int> handles;
	for (auto& pair : trainerImages_)
	{
		for (const auto& frames : pair.second.frames)
		{
			for (int h : frames)
			{
				if (h >= 0)
				{
					handles.insert(h);
				}
			}
		}
	}
	for (int h : handles)
	{
		DeleteGraph(h);
	}
	trainerImages_.clear();
	trainerData_.Release();
	eventData_.Release();
	shopData_.Release();
	monsterBox_.Release();


	inventory_.Release();
	itemData_.Release();
	monsterData_.Release();
}

void GameScene::StartBattle(int monsterId, int level, const MonsterInstance* preset)
{
	battle_ = std::make_shared<BattleScene>();
	battle_->Setup(&monsterData_, &monsterParty_, monsterId, level);
	if (preset != nullptr)
	{
		battle_->SetWildInstance(*preset);
	}
	battle_->SetItems(&itemData_, &inventory_);		// バッグを使えるようにする
	battle_->SetBox(&monsterBox_);					// 手持ちが満員のときの捕獲先（ボックス）
	battle_->SetDex(&dex_);							// 図鑑に記録する
	battle_->SetPlayerImages({
	"Data/Image/Player/1.png",
	"Data/Image/Player/2.png",
	"Data/Image/Player/3.png",
	"Data/Image/Player/4.png",
	"Data/Image/Player/5.png",
		});
	BattleTransitionScene::Start(battle_, BattleIntro::WILD);	// 草むらを かきわけて 出てくる 演出
}

void GameScene::StartStory(const std::string& scriptPath, const std::string& scriptText)
{
	auto novel = std::make_shared<NovelScene>();
	novel->Setup(scriptPath, &monsterData_, &monsterParty_, &itemData_, &inventory_, &flags_);
	if (!scriptText.empty())
	{
		novel->SetScriptText(scriptText);
	}
	novel->SetOnHeal([this]() { RememberHealPoint(); });	// 台本の @heal で回復したら、ここを復活地点にする
	const int eventId = storyEventId_;
	novel->SetOnDefeat([this, eventId]() { OnStoryDefeat(eventId); });	// 台本の バトルで 全滅したら、最後に回復した場所へ
	novel->SetFieldBgm([]()										// 台本の「@bgm back」：いまの 場所の 曲
		{
			const int stageId = StageManager::GetInstance()->GetCurrentStageId();
			return SoundTable::GetFieldBgm(stageId, MapScene::PlaceOf(stageId));
		});
	novel->SetDex(&dex_);
	novel->SetBox(&monsterBox_);							// 手持ちが いっぱいでも つかまえた モンスターは ボックスへ
	novel->SetOnPrize([this](int prize) { money_ += prize; });	// 台本の トレーナー戦でも 賞金を もらう
	novel->SetTrainers(&trainerData_);	// 台本の @trainer（はかせとの お試しバトル）
	novel->SetExtraCommand([this](const std::string& name, const std::vector<std::string>& args)
		{
			return OnStoryCommand(name, args);
		});
	// 台本の @actor・@walk など：人を 毎フレーム うごかし、うごいている あいだは 台本を とめる
	novel->SetFieldTick([this]() { UpdateStoryActors(); }, [this]() { return IsStoryActorBusy(); });
	SceneManager::GetInstance()->PushScene(novel);
}

// 台本から呼ばれる、フィールド側のコマンド
bool GameScene::OnStoryCommand(const std::string& name, const std::vector<std::string>& args)
{
	if (StoryActorCommand(name, args))
	{
		return true;
	}

	// @berry きのみの木の番号 道具番号 [数]：プレイ時間で 30分 ごとに 実が なる（さいしょは すぐ とれる）
	//   とれたら フラグ berry_ok が 1（台本で「@if $berry_ok とれた」）
	if (name == "berry")
	{
		if (args.size() < 2)
		{
			return false;
		}
		const std::string key = "berry_" + args[0];
		const int minutes = playFrames_ / 3600 + 1;			// 0 は「まだ とっていない」に つかう
		const int last = flags_.Get(key);
		const bool ripe = (last == 0) || (minutes - last >= BERRY_MINUTES);
		if (ripe)
		{
			inventory_.Add(std::atoi(args[1].c_str()), (args.size() > 2) ? std::max(1, std::atoi(args[2].c_str())) : 1);
			flags_.Set(key, minutes);
		}
		flags_.Set("berry_ok", ripe ? 1 : 0);
		return true;
	}

	// @surf：なみのりを はじめる（向いている 水の マスへ のる）
	if (name == "surf")
	{
		StageManager* sm = StageManager::GetInstance();
		const int csx = sm->GetChipSizeX();
		const int csy = sm->GetChipSizeY();
		int dx = 0, dy = 0;
		player_->GetFacingStep(dx, dy);
		const int tx = player_->GetWorldPosX() / csx + dx;
		const int ty = player_->GetWorldPosY() / csy + dy;
		if (csx > 0 && csy > 0 && sm->IsWaterTile(tx, ty))
		{
			sm->SetSurfing(true);
			FieldSound::Play("surf_on");
			player_->SetWorldPos(static_cast<float>(tx * csx + csx / 2), static_cast<float>(ty * csy + csy / 2));
			Camera2D::GetInstance()->ScreenMove(player_->GetWorldPosX(), player_->GetWorldPosY());
		}
		return true;
	}

	// @cry 図鑑番号：モンスターの 鳴き声を 鳴らす
	if (name == "cry")
	{
		const MonsterMasterData* m = args.empty() ? nullptr : monsterData_.GetMonster(std::atoi(args[0].c_str()));
		if (m == nullptr)
		{
			return false;
		}
		AudioManager::GetInstance()->PlayCry(m->crySoundPath);
		return true;
	}

	// @tradeevolve 番号：手持ちの その番号（0から）の モンスターを こうかんで 進化させる（こうかんやさん）
	if (name == "tradeevolve")
	{
		MonsterInstance* mon = args.empty() ? nullptr : monsterParty_.Get(std::atoi(args[0].c_str()));
		const int toId = (mon != nullptr) ? MonsterGrowth::GetTradeEvolution(monsterData_, *mon) : 0;
		if (toId == 0)
		{
			return false;
		}
		MonsterGrowth::Evolve(monsterData_, *mon, toId);
		MonsterGrowth::LearnMovesAtLevel(monsterData_, *mon, mon->level);
		AudioManager::GetInstance()->PlaySE(SoundID::SE_LEVELUP);
		AudioManager::GetInstance()->PlayCry(monsterData_.GetMonster(toId)->crySoundPath);
		return true;
	}

	// @rematch トレーナーID：台本が終わったら、そのトレーナーと もう一度 勝負する（再戦の確認で「はい」）
	if (name == "rematch")
	{
		if (args.empty())
		{
			return false;
		}
		pendingRematchId_ = std::atoi(args[0].c_str());
		return true;
	}

	// @warp [ステージID] X Y：その マスへ とぶ（パレスの 流砂・ステップの やりなおし など）
	if (name == "warp")
	{
		StageManager* sm = StageManager::GetInstance();
		int stage = sm->GetCurrentStageId();
		size_t i = 0;
		if (args.size() >= 3)
		{
			stage = std::atoi(args[0].c_str());
			i = 1;
		}
		else if (args.size() < 2)
		{
			return false;
		}
		const int tx = std::atoi(args[i].c_str());
		const int ty = std::atoi(args[i + 1].c_str());
		if (stage != sm->GetCurrentStageId())
		{
			sm->ChangeStage(stage);
		}
		const float px = static_cast<float>(tx * sm->GetChipSizeX() + sm->GetChipSizeX() / 2);
		const float py = static_cast<float>(ty * sm->GetChipSizeY() + sm->GetChipSizeY() / 2);
		player_->SetWorldPos(px, py);
		player_->StopForcedMove();
		prevFramePosX_ = px;
		prevFramePosY_ = py;
		lastEventTileX_ = tx;		// とんだ 先の マスの TOUCH は、いちど 出てから また 入るまで うごかない
		lastEventTileY_ = ty;
		hasStepBack_ = false;
		Camera2D::GetInstance()->ScreenMove(player_->GetWorldPosX(), player_->GetWorldPosY());
		return true;
	}

	// @stepback：入ってきた方向へ1マス押し戻す（モンスターを もらう前に町の外へ出ようとしたときなど）
	if (name == "stepback")
	{
		if (!hasStepBack_)
		{
			return false;
		}
		player_->StopForcedMove();
		player_->SetWorldPos(stepBackPosX_, stepBackPosY_);
		prevFramePosX_ = stepBackPosX_;
		prevFramePosY_ = stepBackPosY_;

		// 戻ったマスを「今いるマス」にしておく（もう一度 入ろうとすると、また TOUCH が動く）
		StageManager* sm = StageManager::GetInstance();
		if (sm->GetChipSizeX() > 0 && sm->GetChipSizeY() > 0)
		{
			lastEventTileX_ = player_->GetWorldPosX() / sm->GetChipSizeX();
			lastEventTileY_ = player_->GetWorldPosY() / sm->GetChipSizeY();
		}
		Camera2D::GetInstance()->ScreenMove(player_->GetWorldPosX(), player_->GetWorldPosY());
		return true;
	}
	return false;
}


// ---------------------------------------------------------------------------
// ストーリーの 人（台本から マップに 人を 出して うごかす）
//
//   @actor 名前 絵 X Y [むき]   人を 出す。絵は Npc の ファイル名（musaho_m など）か Trainer.csv と おなじ 書き方
//                              X Y … 数字＝マス／ ~2 ~-1 ＝プレイヤーから の ずれ／ near 4 ＝プレイヤーから 4マスくらいの 入れる マス
//   @walk 名前 R R U ...       1マスずつ あるく（U D L R）。名前は「a,b」で いっしょに うごかせる
//   @walkto 名前 X Y           その マスまで みちを さがして あるく
//   @approach 名前             プレイヤーの となりまで あるいてきて、おたがいに むきあう
//   @leave 名前 [マス]         プレイヤーから はなれる ほうへ あるいて きえる（ふつう 6マス）
//   @face 名前|player むき|player|名前   むきを かえる
//   @emote 名前|player ! ? … ♪   頭の 上に ふきだし
//   @remove 名前|all           すぐに けす
//   あるく・ふきだしの あいだは 台本が とまる。台本が おわると 人は きえる
// ---------------------------------------------------------------------------
namespace
{
	const int ACTOR_EMOTE_FRAMES = 45;		// ふきだしを 出す 長さ
	const int ACTOR_SEARCH_LIMIT = 40;		// みちを さがす はんい（マス）

	bool ParseActorDir(const std::string& s, TrainerDir& out)
	{
		if (s == "U" || s == "UP" || s == "u" || s == "up")		{ out = TrainerDir::UP;		return true; }
		if (s == "D" || s == "DOWN" || s == "d" || s == "down")	{ out = TrainerDir::DOWN;	return true; }
		if (s == "L" || s == "LEFT" || s == "l" || s == "left")	{ out = TrainerDir::LEFT;	return true; }
		if (s == "R" || s == "RIGHT" || s == "r" || s == "right")	{ out = TrainerDir::RIGHT;	return true; }
		return false;
	}

	TrainerDir DirFromStep(int dx, int dy)
	{
		if (std::abs(dx) >= std::abs(dy) && dx != 0)
		{
			return (dx < 0) ? TrainerDir::LEFT : TrainerDir::RIGHT;
		}
		return (dy < 0) ? TrainerDir::UP : TrainerDir::DOWN;
	}

	// 「~2」＝ base + 2 ／「5」＝ 5
	int ParseActorCoord(const std::string& s, int base)
	{
		if (!s.empty() && s[0] == '~')
		{
			return base + std::atoi(s.c_str() + 1);
		}
		return std::atoi(s.c_str());
	}

	// 「a,b」→ { a, b }
	std::vector<std::string> SplitActorIds(const std::string& s)
	{
		std::vector<std::string> out;
		std::string cur;
		for (char c : s)
		{
			if (c == ',')
			{
				if (!cur.empty()) out.push_back(cur);
				cur.clear();
			}
			else
			{
				cur += c;
			}
		}
		if (!cur.empty()) out.push_back(cur);
		return out;
	}

	// 頭の 上の ふきだし（「!」は いつもの ふきだし、ほかは 白い ふきだしに もじ）
	void DrawActorEmote(const std::string& emote, int cx, int bottom)
	{
		if (emote == "!")
		{
			UiSkin::DrawExclaim(cx, bottom);
			return;
		}
		const int w = GetDrawStringWidth(emote.c_str(), static_cast<int>(emote.size()));
		const int h = GetFontSize();
		const int bw = std::max(w + 16, h + 12);
		const int bh = h + 12;
		const int x1 = cx - bw / 2;
		const int y1 = bottom - 8 - bh;
		DrawRoundRect(x1 - 2, y1 - 2, x1 + bw + 2, y1 + bh + 2, 10, 10, GetColor(60, 40, 50), TRUE);
		DrawRoundRect(x1, y1, x1 + bw, y1 + bh, 8, 8, GetColor(255, 255, 255), TRUE);
		DrawTriangle(cx - 6, y1 + bh, cx + 6, y1 + bh, cx, bottom, GetColor(255, 255, 255), TRUE);
		DrawString(cx - w / 2, y1 + 6, emote.c_str(), GetColor(60, 40, 50));
	}
}

void GameScene::GetPlayerTile(int& tx, int& ty) const
{
	StageManager* sm = StageManager::GetInstance();
	tx = player_->GetWorldPosX() / std::max(1, sm->GetChipSizeX());
	ty = player_->GetWorldPosY() / std::max(1, sm->GetChipSizeY());
}

StoryActor* GameScene::FindStoryActor(const std::string& id)
{
	for (StoryActor& a : storyActors_)
	{
		if (a.id == id)
		{
			return &a;
		}
	}
	return nullptr;
}

bool GameScene::IsActorTileFree(int tx, int ty, const StoryActor* self) const
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (tx < 0 || ty < 0)
	{
		return false;
	}
	if (sm->IsBlocked(static_cast<float>(tx * csx + csx / 2), static_cast<float>(ty * csy + csy / 2)))
	{
		return false;
	}
	int px, py;
	GetPlayerTile(px, py);
	if (tx == px && ty == py)
	{
		return false;
	}
	for (const StoryActor& a : storyActors_)
	{
		if (&a == self)
		{
			continue;
		}
		if (a.tileX == tx && a.tileY == ty)
		{
			return false;
		}
		// これから いく マス（さいご）も あけておく
		if (!a.path.empty() && a.path.back().first == tx && a.path.back().second == ty)
		{
			return false;
		}
	}
	return true;
}

// sx,sy から gx,gy（adjacent なら gx,gy の となり）までの みち。out には 1歩目から ゴールまでの マスが はいる
bool GameScene::FindActorPath(int sx, int sy, int gx, int gy, bool adjacent, const StoryActor* self,
	std::vector<std::pair<int, int>>& out) const
{
	out.clear();
	auto isGoal = [&](int x, int y)
		{
			return adjacent ? (std::abs(x - gx) + std::abs(y - gy) == 1) : (x == gx && y == gy);
		};
	if (isGoal(sx, sy))
	{
		return true;
	}
	std::map<std::pair<int, int>, std::pair<int, int>> from;
	std::queue<std::pair<int, int>> q;
	q.push({ sx, sy });
	from[{ sx, sy }] = { sx, sy };
	const int dxs[4] = { 0, 0, -1, 1 };
	const int dys[4] = { -1, 1, 0, 0 };
	while (!q.empty())
	{
		const std::pair<int, int> cur = q.front();
		q.pop();
		for (int i = 0; i < 4; i++)
		{
			const int nx = cur.first + dxs[i];
			const int ny = cur.second + dys[i];
			if (from.count({ nx, ny }) > 0) continue;
			if (std::abs(nx - sx) > ACTOR_SEARCH_LIMIT || std::abs(ny - sy) > ACTOR_SEARCH_LIMIT) continue;
			if (!IsActorTileFree(nx, ny, self)) continue;
			from[{ nx, ny }] = cur;
			if (isGoal(nx, ny))
			{
				std::pair<int, int> p = { nx, ny };
				while (!(p.first == sx && p.second == sy))
				{
					out.push_back(p);
					p = from[p];
				}
				std::reverse(out.begin(), out.end());
				return true;
			}
			q.push({ nx, ny });
		}
	}
	return false;
}

// プレイヤーから あるいて distance マスの ところ（とどかなければ いちばん とおい ところ）。プレイヤーの むいている ほうを 優先
bool GameScene::FindNearTile(int distance, int& outX, int& outY) const
{
	int px, py;
	GetPlayerTile(px, py);
	int fdx = 0, fdy = 0;
	player_->GetFacingStep(fdx, fdy);
	std::vector<std::pair<int, int>> dirs = { { fdx, fdy }, { 0, 1 }, { 0, -1 }, { -1, 0 }, { 1, 0 } };
	std::map<std::pair<int, int>, int> depth;
	std::queue<std::pair<int, int>> q;
	q.push({ px, py });
	depth[{ px, py }] = 0;
	bool found = false;
	int bestDepth = -1;
	while (!q.empty())
	{
		const std::pair<int, int> cur = q.front();
		q.pop();
		const int d = depth[cur];
		if (d > 0 && d > bestDepth)
		{
			bestDepth = d;
			outX = cur.first;
			outY = cur.second;
			found = true;
		}
		if (d >= distance) continue;
		for (const auto& v : dirs)
		{
			if (v.first == 0 && v.second == 0) continue;
			const std::pair<int, int> n = { cur.first + v.first, cur.second + v.second };
			if (depth.count(n) > 0 || !IsActorTileFree(n.first, n.second, nullptr)) continue;
			depth[n] = d + 1;
			q.push(n);
		}
	}
	return found;
}

bool GameScene::StoryActorCommand(const std::string& name, const std::vector<std::string>& args)
{
	auto arg = [&](size_t i) { return (i < args.size()) ? args[i] : std::string(); };
	int px, py;
	GetPlayerTile(px, py);

	if (name == "actor")
	{
		if (args.size() < 4)
		{
			return false;
		}
		StoryActor a;
		a.id = arg(0);
		a.image = arg(1);
		if (a.image.find('/') == std::string::npos)
		{
			a.image = "Data/Image/Character/Npc/" + a.image + ".png@3x4";	// musaho_m → 町の 人の 絵
		}
		int tx = 0, ty = 0;
		bool ok = false;
		if (arg(2) == "near")
		{
			ok = FindNearTile(std::max(1, std::atoi(arg(3).c_str())), tx, ty);
		}
		else
		{
			tx = ParseActorCoord(arg(2), px);
			ty = ParseActorCoord(arg(3), py);
			ok = IsActorTileFree(tx, ty, nullptr) || FindNearTile(3, tx, ty);
		}
		if (!ok)
		{
			tx = px;
			ty = py + 1;		// どこにも 入れない ときは プレイヤーの した（かさなって 見えても 台本は すすむ）
		}
		a.tileX = tx;
		a.tileY = ty;
		TrainerDir d;
		a.dir = ParseActorDir(arg(4), d) ? d : DirFromStep(px - tx, py - ty);
		GetTrainerSprite(a.image);		// 絵を さきに よんでおく
		if (StoryActor* old = FindStoryActor(a.id))
		{
			*old = a;
		}
		else
		{
			storyActors_.push_back(a);
		}
		return true;
	}

	if (name == "remove")
	{
		if (arg(0) == "all" || arg(0).empty())
		{
			storyActors_.clear();
			return true;
		}
		for (const std::string& id : SplitActorIds(arg(0)))
		{
			storyActors_.erase(std::remove_if(storyActors_.begin(), storyActors_.end(),
				[&](const StoryActor& a) { return a.id == id; }), storyActors_.end());
		}
		return true;
	}

	if (name == "walk" || name == "walkto" || name == "approach" || name == "leave")
	{
		const std::vector<std::string> ids = SplitActorIds(arg(0));
		StoryActor* first = nullptr;
		for (const std::string& id : ids)
		{
			StoryActor* a = FindStoryActor(id);
			if (a == nullptr)
			{
				continue;
			}
			if (first == nullptr) first = a;
			a->path.clear();
			a->pathIndex = 0;
			if (name == "walk")
			{
				int x = a->tileX, y = a->tileY;
				for (size_t i = 1; i < args.size(); i++)
				{
					TrainerDir d;
					if (!ParseActorDir(args[i], d)) continue;
					int dx = 0, dy = 0;
					DirToVector(d, dx, dy);
					x += dx;
					y += dy;
					a->path.push_back({ x, y });
				}
			}
			else if (name == "walkto")
			{
				FindActorPath(a->tileX, a->tileY, ParseActorCoord(arg(1), px), ParseActorCoord(arg(2), py), false, a, a->path);
			}
			else if (name == "approach")
			{
				FindActorPath(a->tileX, a->tileY, px, py, true, a, a->path);
			}
			else	// leave：プレイヤーから いちばん はなれる マスへ（N マス いない）
			{
				const int limit = arg(1).empty() ? 6 : std::max(1, std::atoi(arg(1).c_str()));
				std::map<std::pair<int, int>, std::pair<int, int>> from;
				std::map<std::pair<int, int>, int> depth;
				std::queue<std::pair<int, int>> q;
				const std::pair<int, int> start = { a->tileX, a->tileY };
				q.push(start);
				from[start] = start;
				depth[start] = 0;
				std::pair<int, int> best = start;
				int bestScore = 0;
				while (!q.empty())
				{
					const std::pair<int, int> cur = q.front();
					q.pop();
					const int score = std::abs(cur.first - px) + std::abs(cur.second - py);
					if (score > bestScore)
					{
						bestScore = score;
						best = cur;
					}
					if (depth[cur] >= limit) continue;
					const int dxs[4] = { 0, 0, -1, 1 };
					const int dys[4] = { -1, 1, 0, 0 };
					for (int i = 0; i < 4; i++)
					{
						const std::pair<int, int> n = { cur.first + dxs[i], cur.second + dys[i] };
						if (from.count(n) > 0 || !IsActorTileFree(n.first, n.second, a)) continue;
						from[n] = cur;
						depth[n] = depth[cur] + 1;
						q.push(n);
					}
				}
				for (std::pair<int, int> p = best; p != start; p = from[p])
				{
					a->path.push_back(p);
				}
				std::reverse(a->path.begin(), a->path.end());
				a->removeWhenDone = true;
			}
		}
		// approach：プレイヤーは さいしょの 人の ほうを むく（ついた マスで）
		if (name == "approach" && first != nullptr)
		{
			const std::pair<int, int> goal = first->path.empty() ? std::make_pair(first->tileX, first->tileY) : first->path.back();
			player_->FaceStep((goal.first > px) - (goal.first < px), (goal.second > py) - (goal.second < py));
		}
		return true;
	}

	if (name == "face")
	{
		const std::string target = arg(1);
		int tx = 0, ty = 0;
		bool toPoint = false;
		TrainerDir d = TrainerDir::DOWN;
		const bool byDir = ParseActorDir(target, d);
		if (!byDir)
		{
			if (target == "player")
			{
				tx = px; ty = py; toPoint = true;
			}
			else if (StoryActor* t = FindStoryActor(target))
			{
				tx = t->path.empty() ? t->tileX : t->path.back().first;
				ty = t->path.empty() ? t->tileY : t->path.back().second;
				toPoint = true;
			}
		}
		if (arg(0) == "player")
		{
			int dx = 0, dy = 0;
			if (byDir)
			{
				DirToVector(d, dx, dy);
			}
			else if (toPoint)
			{
				dx = (tx > px) - (tx < px);
				dy = (ty > py) - (ty < py);
				if (dx != 0 && dy != 0) dy = 0;
			}
			player_->FaceStep(dx, dy);
			return true;
		}
		for (const std::string& id : SplitActorIds(arg(0)))
		{
			StoryActor* a = FindStoryActor(id);
			if (a == nullptr) continue;
			a->dir = byDir ? d : (toPoint ? DirFromStep(tx - a->tileX, ty - a->tileY) : a->dir);
		}
		return true;
	}

	if (name == "emote")
	{
		const std::string mark = arg(1).empty() ? "!" : arg(1);
		FieldSound::PlayEmote(mark);
		if (arg(0) == "player")
		{
			playerEmote_ = mark;
			playerEmoteTimer_ = ACTOR_EMOTE_FRAMES;
			return true;
		}
		for (const std::string& id : SplitActorIds(arg(0)))
		{
			if (StoryActor* a = FindStoryActor(id))
			{
				a->emote = mark;
				a->emoteTimer = ACTOR_EMOTE_FRAMES;
			}
		}
		return true;
	}
	return false;
}

void GameScene::UpdateStoryActors(void)
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (playerEmoteTimer_ > 0)
	{
		playerEmoteTimer_--;
	}
	for (StoryActor& a : storyActors_)
	{
		if (a.emoteTimer > 0)
		{
			a.emoteTimer--;
		}
		if (!a.moving && a.pathIndex < a.path.size())
		{
			const std::pair<int, int> next = a.path[a.pathIndex++];
			a.dir = DirFromStep(next.first - a.tileX, next.second - a.tileY);
			a.tileX = next.first;
			a.tileY = next.second;
			a.moving = true;
			a.walked = 0;
		}
		if (a.moving)
		{
			int dx = 0, dy = 0;
			DirToVector(a.dir, dx, dy);
			const int dist = (dx != 0) ? csx : csy;
			a.walked += TRAINER_WALK_SPEED;
			a.animPixels += TRAINER_WALK_SPEED;
			if (a.walked >= dist)
			{
				a.walked = 0;
				a.moving = false;
			}
		}
	}
	// あるき おわった @leave の 人は きえる
	storyActors_.erase(std::remove_if(storyActors_.begin(), storyActors_.end(),
		[](const StoryActor& a) { return a.removeWhenDone && !a.moving && a.pathIndex >= a.path.size(); }), storyActors_.end());
}

bool GameScene::IsStoryActorBusy(void) const
{
	if (playerEmoteTimer_ > 0)
	{
		return true;
	}
	for (const StoryActor& a : storyActors_)
	{
		if (a.moving || a.pathIndex < a.path.size() || a.emoteTimer > 0)
		{
			return true;
		}
	}
	return false;
}

void GameScene::DrawStoryActors(bool beforePlayer)
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	int px, py;
	GetPlayerTile(px, py);
	Camera2D* cam = Camera2D::GetInstance();

	for (const StoryActor& a : storyActors_)
	{
		if ((a.tileY <= py) != beforePlayer)
		{
			continue;
		}
		int offX = 0, offY = 0;
		if (a.moving)
		{
			int dx = 0, dy = 0;
			DirToVector(a.dir, dx, dy);
			const int dist = (dx != 0) ? csx : csy;
			offX = -dx * (dist - a.walked);
			offY = -dy * (dist - a.walked);
		}
		const int x = cam->WorldToScreenX(a.tileX * csx + offX);
		const int y = cam->WorldToScreenY(a.tileY * csy + offY);
		const TrainerSprite& sprite = GetTrainerSprite(a.image);
		const int img = PickFrame(sprite.frames[static_cast<int>(a.dir)], a.moving, a.animPixels);
		if (img >= 0)
		{
			DrawTrainerImage(img, x, y, csx, csy, sprite.mirror[static_cast<int>(a.dir)]);
		}
		if (a.emoteTimer > 0)
		{
			DrawActorEmote(a.emote, x + csx / 2, y - 4);
		}
	}
	// プレイヤーの ふきだしは さいごに
	if (!beforePlayer && playerEmoteTimer_ > 0)
	{
		DrawActorEmote(playerEmote_, cam->WorldToScreenX(player_->GetWorldPosX()), cam->WorldToScreenY(player_->GetWorldPosY() - csy / 2) - 4);
	}
}

void GameScene::PlaceAtNewGameStart(void)
{
	StageManager* sm = StageManager::GetInstance();
	sm->ChangeStage(NEW_GAME_STAGE_ID);
	player_->SetWorldPos(static_cast<float>(NEW_GAME_TILE_X * sm->GetChipSizeX() + sm->GetChipSizeX() / 2),
		static_cast<float>(NEW_GAME_TILE_Y * sm->GetChipSizeY() + sm->GetChipSizeY() / 2));	// マスの まんなか
	prevFramePosX_ = static_cast<float>(player_->GetWorldPosX());
	prevFramePosY_ = static_cast<float>(player_->GetWorldPosY());
	hasStepBack_ = false;
	lastStageId_ = -1;
	Camera2D::GetInstance()->ScreenMove(player_->GetWorldPosX(), player_->GetWorldPosY());
}

void GameScene::OpenShop(int shopId)
{
	// 品ぞろえが見つからなくても画面は開く（「いま うれるものは ありません」と出る）
	std::vector<int> stock;
	const ShopMasterData* shop = shopData_.GetShop(shopId);
	if (shop != nullptr)
	{
		stock = shop->itemIds;
	}

	auto shopScene = std::make_shared<ShopScene>();
	shopScene->Setup(&itemData_, &inventory_, &money_, stock);
	SceneManager::GetInstance()->PushScene(shopScene);
}

void GameScene::OpenBox(void)
{
	auto boxScene = std::make_shared<BoxScene>();
	boxScene->Setup(&monsterData_, &monsterParty_, &monsterBox_);
	SceneManager::GetInstance()->PushScene(boxScene);
}

void GameScene::CheckBattleResult(void)
{
	if (battle_ == nullptr)
	{
		return;
	}

	const BattleScene::Result result = battle_->GetResult();
	if (result == BattleScene::Result::NONE)
	{
		return;		// まだ戦闘中
	}

	const int prize = battle_->GetPrize();
	const int trainerId = battleTrainerId_;
	battle_ = nullptr;
	battleTrainerId_ = -1;

	// 前に倒したトレーナーとの再戦か（再戦では、ロザリオや クリアなどの「はじめて勝ったとき」の処理をしない）
	const bool isRematch = (trainerId >= 0 && defeatedTrainers_.count(trainerId) > 0);

	// トレーナーに勝ったら、倒した記録をつけて賞金を受け取る（再戦でも 賞金は もらえる）
	if (result == BattleScene::Result::WIN && trainerId >= 0 && isRematch)
	{
		money_ += prize;
	}
	else if (result == BattleScene::Result::WIN && trainerId >= 0)
	{
		defeatedTrainers_.insert(trainerId);
		money_ += prize;
		SyncTrainerFlags();		// Event.csv の条件「trainer_<ID>_won」で使えるように

		// パレスの主に勝ったら、ロザリオを手に入れる
		const PalaceInfo* palace = palaceData_.FindByMaster(trainerId);
		if (palace != nullptr)
		{
			flags_.On(PalaceData::RosarioFlag(palace->id));
			palaceData_.SyncRosarioFlags(flags_);
			AudioManager::GetInstance()->PlaySE(SoundID::SE_ITEM);
			if (!palace->winScript.empty())
			{
				StartStory(palace->winScript);		// 「ロザリオを てにいれた！」などの演出
			}
		}

		// 大宮殿の「ほんきの しょうぶ」に はじめて 勝った：ごほうび（Tools/make_grand_palace.py）
		if (palaceData_.IsStrongTrainer(trainerId))
		{
			StartStory("Data/Story/grand_strong_" + std::to_string(trainerId) + ".txt");
		}

		// 守護者の四柱に 勝ったら、おくの とびらが ひらく（FlagTile.csv。Tools/make_grand_palace.py）
		if (palaceData_.IsGrandPalaceTrainer(trainerId) && trainerId != palaceData_.GetGrandMasterId())
		{
			StartStory("", "@se stone_door\n#ナレーション\nゴゴゴゴ……\\nおくの とびらが ひらいた！\n");
		}

		// 統率者（グランドマスター）に勝ったら、ゲームクリアへ
		// ※GrandPalace.csv が無いときは CLEAR_TRAINER_ID に勝ったらクリア
		const int clearId = (palaceData_.GetGrandMasterId() > 0) ? palaceData_.GetGrandMasterId() : CLEAR_TRAINER_ID;
		if (trainerId == clearId)
		{
			// クリア画面を 先に 積んで、その上で エンディングの 台本を 再生する（台本が 終わると クリア画面が 出る）
			//   台本が 終わって クリア画面に なった ときに セーブする（SaveClearData）
			auto clearScene = std::make_shared<GameClearScene>();
			clearScene->SetOnClear([this]() { return SaveClearData(); });
			SceneManager::GetInstance()->PushScene(clearScene);
			StartStory(ENDING_SCRIPT);
		}
	}

	// 勝ち・逃げた・捕まえた は手持ちやバッグがバトル側で更新済みなので、ここでは何もしない
	if (result == BattleScene::Result::LOSE)
	{
		// 大宮殿で負けたら、守護者の四柱の勝ちを取り消す（最初から挑戦し直し）
		// ※再戦で負けたときは取り消さない
		if (trainerId >= 0 && !isRematch && palaceData_.IsGrandPalaceTrainer(trainerId))
		{
			for (int id : palaceData_.GetGrandPalaceTrainerIds())
			{
				defeatedTrainers_.erase(id);
				flags_.Off("trainer_" + std::to_string(id) + "_won");
			}
		}
		StartDefeat();
	}
}

// つぎの もくてき：Data/CSVData/Objective.csv を 上から しらべて、条件が あう 最初の 行の 文
// （ファイルが ない・どれも あわない ときは から。{rosario} は ロザリオの 数、{player} は 名前に かわる）
std::string GameScene::GetObjectiveText(void)
{
	if (!objectivesLoaded_)
	{
		objectivesLoaded_ = true;
		std::ifstream ifs("Data/CSVData/Objective.csv");
		std::string line;
		while (std::getline(ifs, line))
		{
			if (!line.empty() && line.back() == '\r')
			{
				line.pop_back();
			}
			if (line.empty() || line[0] == '#')
			{
				continue;
			}
			const size_t comma = line.find(',');
			if (comma == std::string::npos)
			{
				continue;
			}
			objectives_.emplace_back(line.substr(0, comma), line.substr(comma + 1));
		}
	}

	palaceData_.SyncRosarioFlags(flags_);
	for (const auto& row : objectives_)
	{
		if (!flags_.Check(row.first))
		{
			continue;
		}
		std::string text = row.second;
		const std::string key = "{rosario}";
		for (size_t p = text.find(key); p != std::string::npos; p = text.find(key))
		{
			text.replace(p, key.size(), std::to_string(flags_.Get("rosario")));
		}
		return PlayerProfile::Apply(text);
	}
	return "";
}

void GameScene::OnStoryDefeat(int eventId)
{
	for (const EventSpawn& e : eventData_.GetEvents())
	{
		if (e.id != eventId)
		{
			continue;
		}
		if (e.once)
		{
			flags_.Off(EventData::DoneFlagName(e.id));	// 「1回だけ」の 話も もういちど いどめる
		}
		// 町に 入った だけで 始まる 話は、町を いちど 出るまで 待つ
		if (e.trigger == EventTrigger::AUTO && MapScene::PlaceOf(e.stageId) == e.stageId)
		{
			retryWait_.insert(e.id);
			retryWaitPlace_ = e.stageId;
		}
		break;
	}
	StartDefeat();
}

void GameScene::StartDefeat(void)
{
	defeatPhase_ = DefeatPhase::FADE_OUT;
	defeatTimer_ = 0;
}

void GameScene::UpdateDefeat(void)
{
	switch (defeatPhase_)
	{
	case DefeatPhase::FADE_OUT:
		if (++defeatTimer_ >= DEFEAT_FADE_FRAMES)
		{
			// 真っ暗になったところで、裏で回復と移動を済ませる
			RecoverFromDefeat();
			defeatPhase_ = DefeatPhase::MESSAGE;
			defeatTimer_ = 0;
		}
		break;

	case DefeatPhase::MESSAGE:
		defeatTimer_++;
		if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_RETURN))
		{
			defeatPhase_ = DefeatPhase::FADE_IN;
			defeatTimer_ = 0;
		}
		break;

	case DefeatPhase::FADE_IN:
		if (++defeatTimer_ >= DEFEAT_FADE_FRAMES)
		{
			defeatPhase_ = DefeatPhase::NONE;
			defeatTimer_ = 0;
		}
		break;

	default:
		break;
	}
}

void GameScene::DrawDefeat(void) const
{
	if (defeatPhase_ == DefeatPhase::NONE)
	{
		return;
	}

	// 暗転の濃さ（0〜255）
	int alpha = 255;
	if (defeatPhase_ == DefeatPhase::FADE_OUT)
	{
		alpha = 255 * defeatTimer_ / DEFEAT_FADE_FRAMES;
	}
	else if (defeatPhase_ == DefeatPhase::FADE_IN)
	{
		alpha = 255 - 255 * defeatTimer_ / DEFEAT_FADE_FRAMES;
	}

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, GetColor(0, 0, 0), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	if (defeatPhase_ != DefeatPhase::MESSAGE)
	{
		return;
	}

	// メッセージウィンドウ
	const int x1 = 40;
	const int x2 = Application::SCREEN_SIZE_X - 40;
	const int y1 = Application::SCREEN_SIZE_Y - 160;
	const int y2 = Application::SCREEN_SIZE_Y - 40;
	UiSkin::DrawMessageWindow(x1, y1, x2, y2);

	const unsigned int black = UiSkin::TEXT;
	DrawFormatString(x1 + 20, y1 + 25, black, "てもちの モンスターが みんな たおれてしまった…");
	DrawFormatString(x1 + 20, y1 + 55, black, "さいごに やすんだ ばしょに もどされ、モンスターは かいふくした！");

	// 点滅する「次へ」の合図
	if ((defeatTimer_ / 30) % 2 == 0)
	{
		UiSkin::DrawNextMark(x2 - 44, y2 - 36);
	}
}

void GameScene::RecoverFromDefeat(void)
{
	// 手持ちを全回復して、最後に回復した場所（まだなければ最初の街）に戻す
	HealParty();
	if (healStageId_ >= 0)
	{
		StageManager::GetInstance()->ChangeStage(healStageId_);
		player_->SetWorldPos(healPosX_, healPosY_);
	}
	else
	{
		// まだ一度も回復していなければ、自分の家（おかあさんの前）に戻る
		StageManager* sm = StageManager::GetInstance();
		sm->ChangeStage(HOME_STAGE_ID);
		player_->SetWorldPos(static_cast<float>(HOME_TILE_X * sm->GetChipSizeX() + sm->GetChipSizeX() / 2),
			static_cast<float>(HOME_TILE_Y * sm->GetChipSizeY() + sm->GetChipSizeY() / 2));	// マスの まんなか
	}
	lastStageId_ = -1;		// 通行不可マスやイベントの判定をやり直す
	autoFired_.clear();
	storyActors_.clear();	// 台本で 出ていた 人を かたづける
	playerEmoteTimer_ = 0;
	StageManager::GetInstance()->SetSurfing(false);

	// 暗転中はUpdateが止まっているので、カメラもここで合わせておく
	Camera2D::GetInstance()->ScreenMove(player_->GetWorldPosX(), player_->GetWorldPosY());
}

void GameScene::DrawStageName(void) const
{
	if (stageNameTimer_ <= 0 || stageName_.empty())
	{
		return;
	}
	const int alpha = std::min(255, stageNameTimer_ * 255 / 30);
	const int w = GetDrawStringWidth(stageName_.c_str(), static_cast<int>(stageName_.size()));
	const int x1 = 24;
	const int y1 = 24;
	// 深紅の 名前札（金の ふち）
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	UiSkin::DrawPlate(x1, y1, x1 + w + 48, y1 + 44);
	DrawString(x1 + 24, y1 + 22 - UiSkin::FontSize() / 2, stageName_.c_str(), UiSkin::GOLD);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void GameScene::RememberHealPoint(void)
{
	healStageId_ = StageManager::GetInstance()->GetCurrentStageId();
	healPosX_ = static_cast<float>(player_->GetWorldPosX());
	healPosY_ = static_cast<float>(player_->GetWorldPosY());
}

// =============================================================
// デバッグ：F7「ものがたり」（Debug ビルドの ときだけ ひらける。表は Data/CSVData/DebugStory.csv）
// =============================================================

void GameScene::OpenDebugStory(void)
{
	if (!debugStory_.Load())
	{
		AudioManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);	// 表が ない
		return;
	}
	DebugStoryScene::Hooks hooks;
	hooks.getCurrent = [this]() { return debugStory_.FindCurrent(flags_, defeatedTrainers_); };
	hooks.isPartOn = [this](int index) { return debugStory_.IsPartOn(index, flags_, defeatedTrainers_); };
	hooks.apply = [this](int index, bool warp, bool matchLevel) { ApplyDebugStory(index, warp, matchLevel); };
	hooks.setPart = [this](int index, bool on)
		{
			KeepDebugStoryBackup();
			debugStory_.SetPart(index, on, eventData_, flags_, defeatedTrainers_);
			RefreshAfterDebugStory();
		};
	hooks.undo = [this]()
		{
			if (debugStoryBackup_ == nullptr)
			{
				return false;
			}
			const DebugStoryBackup before = *debugStoryBackup_;
			KeepDebugStoryBackup();		// もう いちど もどすと、もどす まえに なる
			flags_ = before.flags;
			defeatedTrainers_ = before.defeated;
			monsterParty_ = before.party;
			inventory_ = before.inventory;
			RefreshAfterDebugStory();
			return true;
		};
	hooks.getPlaceName = [](int stageId)
		{
			StageManager* sm = StageManager::GetInstance();
			const std::string name = sm->GetStageName(stageId);
			return !name.empty() ? name : sm->GetStageName(MapScene::PlaceOf(stageId)) + "の たてもの";
		};
	SceneManager::GetInstance()->PushScene(std::make_shared<DebugStoryScene>(&debugStory_, hooks));
}

void GameScene::KeepDebugStoryBackup(void)
{
	debugStoryBackup_ = std::make_shared<DebugStoryBackup>();
	debugStoryBackup_->flags = flags_;
	debugStoryBackup_->defeated = defeatedTrainers_;
	debugStoryBackup_->party = monsterParty_;
	debugStoryBackup_->inventory = inventory_;
}

void GameScene::RefreshAfterDebugStory(void)
{
	SyncTrainerFlags();
	palaceData_.SyncRosarioFlags(flags_);
	trainerTileOverride_.clear();
	trainerMoves_.clear();
	eventFacing_.clear();
	trainerFacing_.clear();
	RebuildTrainerBlocks();
}

void GameScene::ApplyDebugStory(int index, bool warp, bool matchLevel)
{
	const std::vector<DebugStoryData::Row>& rows = debugStory_.Scenes();
	if (index < 0 || index >= static_cast<int>(rows.size()))
	{
		return;
	}
	KeepDebugStoryBackup();
	debugStory_.Apply(index, eventData_, flags_, defeatedTrainers_);
	const DebugStoryData::Row& row = rows[index];

	// そこまでに もらう 道具と、行った ことの ある 町（そらをとぶ・マップ画面）
	for (int i = 0; i <= index; i++)
	{
		for (int id : rows[i].items)
		{
			if (itemData_.GetItem(id) != nullptr && !inventory_.Has(id))
			{
				inventory_.Add(id, 1);
			}
		}
		const int place = MapScene::PlaceOf(rows[i].stageId);
		if (i < index && place >= 0)
		{
			flags_.On("visited_" + std::to_string(place));
		}
	}

	// 手持ち：モンスターを もらった あとなのに いなければ 1ぴき くわえる
	if (flags_.IsOn("got_starter") && monsterParty_.GetCount() == 0)
	{
		const int starter = flags_.Get("starter");
		const int id = (starter == 2) ? 4 : (starter == 3) ? 7 : 1;		// orb_fire / orb_water / orb_wind の 台本と おなじ
		MonsterInstance mon{};
		if (MonsterParty::Create(monsterData_, id, (std::max)(5, matchLevel ? row.level : 5), mon))
		{
			monsterParty_.Add(mon);
		}
	}
	// めやすより 低い 子だけ 上げる（技は その レベルで おぼえる ものに なる）
	for (int i = 0; matchLevel && i < monsterParty_.GetCount(); i++)
	{
		MonsterInstance* mon = monsterParty_.Get(i);
		const MonsterMasterData* master = (mon != nullptr) ? monsterData_.GetMonster(mon->monsterId) : nullptr;
		if (master == nullptr || mon->IsEgg() || mon->level >= row.level)
		{
			continue;
		}
		MonsterInstance fresh{};
		if (MonsterParty::Create(monsterData_, mon->monsterId, row.level, fresh))
		{
			mon->level = row.level;
			mon->exp = MonsterGrowth::GetExpForLevel(master->growthRate, row.level);
			mon->moves = fresh.moves;
		}
	}
	HealParty();
	RefreshAfterDebugStory();

	if (!warp)
	{
		return;
	}
#ifdef _DEBUG
	if (DebugWalk::IsOn())
	{
		DebugWalk::Toggle();	// 「どこでも はいれる モード」の ままだと、着いても 話が 始まらない
	}
#endif
	StageManager* sm = StageManager::GetInstance();
	int tx = row.tileX;
	int ty = row.tileY;
	if ((tx < 0 || ty < 0) && !sm->FindEntrance(row.stageId, tx, ty))
	{
		return;
	}
	autoFired_.clear();			// おなじ マップへ とぶ ときも、入った ときの 話を 始められるように
	lastStageId_ = -1;
	const float x = static_cast<float>(tx * sm->GetChipSizeX() + sm->GetChipSizeX() / 2);
	const float y = static_cast<float>(ty * sm->GetChipSizeY() + sm->GetChipSizeY() / 2);
	StartWarp(row.stageId, x, y, MapFade::KindOf(sm->GetCurrentStageId(), row.stageId));
}

void GameScene::SyncTrainerFlags(void)
{
	for (int id : defeatedTrainers_)
	{
		flags_.On("trainer_" + std::to_string(id) + "_won");

		// 宮殿の主に勝っていれば、ロザリオも持っていることにする（ロザリオができる前のセーブ用）
		const PalaceInfo* palace = palaceData_.FindByMaster(id);
		if (palace != nullptr)
		{
			flags_.On(PalaceData::RosarioFlag(palace->id));
		}
	}
}

void GameScene::HealParty(void)
{
	for (int i = 0; i < monsterParty_.GetCount(); i++)
	{
		MonsterInstance* mon = monsterParty_.Get(i);
		if (mon == nullptr)
		{
			continue;
		}

		if (mon->IsEgg())
		{
			continue;	// タマゴは そのまま
		}
		mon->currentHp = MonsterParty::GetMaxHp(monsterData_, *mon);
		mon->ailment = StatusAilment::NONE;

		for (MoveSlot& slot : mon->moves)
		{
			if (slot.moveId == MonsterParty::MOVE_NONE)
			{
				continue;
			}
			const MoveData* move = monsterData_.GetMove(slot.moveId);
			if (move != nullptr)
			{
				slot.currentPp = move->pp;
			}
		}
	}
}

bool GameScene::SaveGame(void)
{
	// 保存先：今のプレイのスロット。まだ決まっていなければ空きスロット
	int slot = currentSlot_;
	if (!SaveSystem::IsValidSlot(slot))
	{
		slot = SaveSystem::FindEmptySlot();
	}
	if (slot < 0 || !SaveSystem::PrepareSlot(slot))
	{
		return false;		// 空きスロットがない、またはフォルダを作れなかった
	}

	// 手持ちとバッグ
	bool ok = true;
	ok = monsterParty_.Save(SaveSystem::SlotFile(slot, "party.csv").c_str()) && ok;
	ok = inventory_.Save(SaveSystem::SlotFile(slot, "inventory.csv").c_str()) && ok;
	ok = flags_.Save(SaveSystem::SlotFile(slot, "flags.csv").c_str()) && ok;	// ゲーム全体のフラグ
	ok = monsterBox_.Save(SaveSystem::SlotFile(slot, "box.csv")) && ok;			// ボックス
	ok = dex_.Save(SaveSystem::SlotFile(slot, "dex.csv")) && ok;				// 図鑑
	ok = daycare_.Save(SaveSystem::SlotFile(slot, "daycare.csv")) && ok;		// あずかりや

	// ゲームの進行状態（今いるステージとプレイヤーの位置）
	// いったん別名で書いてから差し替える（書き込み途中で失敗しても元のセーブが壊れない）
	const std::string path = SaveSystem::SlotFile(slot, "game.csv");
	const std::string tmpPath = path + ".tmp";
	{
		std::ofstream ofs(tmpPath, std::ios::trunc);
		if (!ofs.is_open())
		{
			return false;
		}

		// 2行目：ステージID,X,Y,所持金
		ofs << "GAME,2\n";
		ofs << StageManager::GetInstance()->GetCurrentStageId() << ","
			<< player_->GetWorldPosX() << ","
			<< player_->GetWorldPosY() << ","
			<< money_ << "\n";

		// 3行目：倒したトレーナーのID（カンマ区切り。いなければ空行）
		bool firstId = true;
		for (int id : defeatedTrainers_)
		{
			if (!firstId)
			{
				ofs << ",";
			}
			ofs << id;
			firstId = false;
		}
		ofs << "\n";

		// 4行目：最後に回復した場所（ステージID,X,Y）。全滅したらここに戻る
		ofs << healStageId_ << "," << static_cast<int>(healPosX_) << "," << static_cast<int>(healPosY_) << "\n";

		// 5行目：主人公の 名前（古い セーブには ない。そのときは もとの 名前）
		ofs << PlayerProfile::GetName() << "\n";

		ofs.flush();
		if (!ofs)
		{
			ofs.close();
			std::remove(tmpPath.c_str());
			return false;
		}
	}
	std::remove(path.c_str());
	ok = (std::rename(tmpPath.c_str(), path.c_str()) == 0) && ok;

	// 最後に meta.csv を書く（meta がある＝セーブ済みスロット。途中で失敗したら「あき」のまま）
	if (ok)
	{
		SaveSystem::SlotInfo info;
		info.savedAt = SaveSystem::NowString();
		info.playSeconds = playFrames_ / 60;
		info.stageId = StageManager::GetInstance()->GetCurrentStageId();
		info.partyCount = monsterParty_.GetCount();
		info.money = money_;
		ok = SaveSystem::WriteInfo(slot, info);
	}

	if (ok)
	{
		currentSlot_ = slot;	// 次からは同じスロットに上書きする
	}
	return ok;
}

// クリアしたあとの セーブ。手持ちを 回復して、自分の 部屋から 再開できるように する
//   （エンディングの「わたくしの へや」に つながる。統率者に 勝った 記録は CheckBattleResult で つけてある）
bool GameScene::SaveClearData(void)
{
	HealParty();
	PlaceAtNewGameStart();
	return SaveGame();
}

bool GameScene::LoadGame(int slot)
{
	SaveSystem::SlotInfo info;
	if (!SaveSystem::ReadInfo(slot, info))
	{
		return false;
	}

	// game.csv を先に読んで、壊れていたら何も変えずに終わる
	std::ifstream ifs(SaveSystem::SlotFile(slot, "game.csv"));
	if (!ifs.is_open())
	{
		return false;
	}
	std::string header, line2, line3, line4, line5;
	std::getline(ifs, header);
	std::getline(ifs, line2);
	std::getline(ifs, line3);
	std::getline(ifs, line4);		// 古いセーブには無い（そのときは、はじまりの位置に戻る）
	std::getline(ifs, line5);		// 主人公の 名前（古いセーブには無い）
	if (!line5.empty() && line5.back() == '\r')
	{
		line5.pop_back();
	}
	if (header.compare(0, 4, "GAME") != 0)
	{
		return false;
	}

	int stageId = 0;
	int posX = 0;
	int posY = 0;
	int money = 0;
	if (sscanf_s(line2.c_str(), "%d,%d,%d,%d", &stageId, &posX, &posY, &money) != 4)
	{
		return false;
	}

	std::set<int> defeated;
	for (const std::string& token : SplitBy(line3, ','))
	{
		if (!token.empty() && token != "\r")
		{
			defeated.insert(std::atoi(token.c_str()));
		}
	}

	// 手持ち・バッグ・フラグを読み込む（マスターデータは Load() で読み込み済み）
	bool ok = true;
	ok = monsterParty_.Load(SaveSystem::SlotFile(slot, "party.csv"), monsterData_) && ok;
	ok = inventory_.Load(SaveSystem::SlotFile(slot, "inventory.csv"), itemData_) && ok;	// ★要確認：Inventory.h の Load の引数
	ok = flags_.Load(SaveSystem::SlotFile(slot, "flags.csv").c_str()) && ok;
	ok = dex_.Load(SaveSystem::SlotFile(slot, "dex.csv")) && ok;	// 無いときは空の図鑑（古いセーブ）

	daycare_.Load(SaveSystem::SlotFile(slot, "daycare.csv"), monsterData_);	// あずかりや（無い古いセーブは から）

	// ボックス（box.csv が無い古いセーブは、空のボックスとして始める）
	{
		const std::string boxPath = SaveSystem::SlotFile(slot, "box.csv");
		std::ifstream boxFile(boxPath);
		if (boxFile.is_open())
		{
			boxFile.close();
			ok = monsterBox_.Load(boxPath, monsterData_) && ok;
		}
		else
		{
			monsterBox_.Init();
		}
	}
	if (!ok)
	{
		return false;
	}

	// 進行状態を反映する
	StageManager::GetInstance()->ChangeStage(stageId);
	if (stageId == 5)
	{
		// 大宮殿の 大広間は みじかく なった：まえの ひろい 大宮殿の おくで セーブしていたら、入り口に もどす
		StageManager* sm = StageManager::GetInstance();
		if (sm->IsBlocked(static_cast<float>(posX), static_cast<float>(posY)))
		{
			posX = 10 * sm->GetChipSizeX() + sm->GetChipSizeX() / 2;
			posY = 24 * sm->GetChipSizeY() + sm->GetChipSizeY() / 2;
		}
	}
	player_->SetWorldPos(static_cast<float>(posX), static_cast<float>(posY));
	money_ = money;
	defeatedTrainers_ = defeated;
	SyncTrainerFlags();		// 古いセーブでも、倒したトレーナーのフラグを立てておく
	{
		int hs = -1, hx = 0, hy = 0;
		if (sscanf_s(line4.c_str(), "%d,%d,%d", &hs, &hx, &hy) == 3)
		{
			healStageId_ = hs;
			healPosX_ = static_cast<float>(hx);
			healPosY_ = static_cast<float>(hy);
		}
		else
		{
			healStageId_ = -1;
		}
	}
	playFrames_ = info.playSeconds * 60;
	currentSlot_ = slot;					// このあとのセーブは、このスロットに上書きする
	PlayerProfile::SetName(line5);			// 空なら もとの 名前

	// ステージが変わったので、通行不可マスやイベントの判定をやり直す
	lastStageId_ = -1;
	autoFired_.clear();
	lastEventTileX_ = -1;
	lastEventTileY_ = -1;
	Camera2D::GetInstance()->ScreenMove(player_->GetWorldPosX(), player_->GetWorldPosY());
	return true;
}

void GameScene::StartTrainerBattle(const TrainerSpawn& spawn)
{
	const TrainerMasterData* trainer = trainerData_.GetTrainer(spawn.trainerId);
	if (trainer == nullptr)
	{
		return;
	}

	battleTrainerId_ = spawn.trainerId;
	battle_ = std::make_shared<BattleScene>();
	battle_->SetupTrainer(&monsterData_, &monsterParty_, trainer);
	battle_->SetItems(&itemData_, &inventory_);
	battle_->SetDex(&dex_);
	battle_->SetPlayerImages({
		"Data/Image/Player/1.png",
		"Data/Image/Player/2.png",
		"Data/Image/Player/3.png",
		"Data/Image/Player/4.png",
		"Data/Image/Player/5.png",
		});
	BattleTransitionScene::Start(battle_, BattleIntro::TRAINER);	// 右上から 四角が 裏返る 演出
}

bool GameScene::CheckTrainerSight(void)
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();

	// プレイヤーのいるマス（エンカウント判定と同じ座標を使う）
	const int px = static_cast<int>(player_->GetWorldPosX()) / csx;
	const int py = static_cast<int>(player_->GetWorldPosY()) / csy;
	const int stageId = sm->GetCurrentStageId();

	for (const TrainerSpawn& s : trainerData_.GetSpawns())
	{
		// 別のステージ、またはもう倒したトレーナーは見ない
		if (!IsSpawnHere(s, stageId) || defeatedTrainers_.count(s.trainerId) > 0)
		{
			continue;
		}

		// トレーナーが今立っているマス（歩いて動いたあとは、そのマス）
		int ox = s.tileX;
		int oy = s.tileY;
		GetTrainerTile(s, ox, oy);

		const TrainerDir sightDir = GetTrainerSightDir(s);	// うごく トレーナーは いま 向いている ほう
		int dx = 0;
		int dy = 0;
		switch (sightDir)
		{
		case TrainerDir::UP:	dy = -1;	break;
		case TrainerDir::DOWN:	dy = 1;		break;
		case TrainerDir::LEFT:	dx = -1;	break;
		case TrainerDir::RIGHT:	dx = 1;		break;
		}

		// 向いている方向に、視線の長さだけ1マスずつ調べる
		for (int k = 1; k <= s.sight; k++)
		{
			const int tx = ox + dx * k;
			const int ty = oy + dy * k;

			if (tx == px && ty == py)
			{
				// 見つかった！「！」を出して、プレイヤーの前まで歩いてから勝負を始める
				TrainerSpawn seen = s;
				seen.dir = sightDir;
				auto mv = trainerMoves_.find(s.trainerId);
				if (mv != trainerMoves_.end())
				{
					mv->second.moving = false;		// 歩いている とちゅうなら その マスで 止まる
					mv->second.walked = 0;
				}
				StartTrainerEvent(seen, ox, oy, k - 1);
				return true;
			}

			// 壁やほかのトレーナーがあれば、その先は見えない
			if (sm->IsBlocked(static_cast<float>(tx * csx + csx / 2), static_cast<float>(ty * csy + csy / 2)))
			{
				break;
			}
		}
	}
	return false;
}

bool GameScene::CheckTrainerTalk(void)
{
	const InputManager* input = InputManager::GetInstance();
	const bool actionKey = input->IsTrgDown(KEY_INPUT_RETURN)
		|| input->IsTrgDown(KEY_INPUT_SPACE)
		|| input->IsTrgDown(KEY_INPUT_Z);
	if (!actionKey)
	{
		return false;
	}

	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (csx <= 0 || csy <= 0)
	{
		return false;
	}
	const int px = static_cast<int>(player_->GetWorldPosX()) / csx;
	const int py = static_cast<int>(player_->GetWorldPosY()) / csy;
	const int stageId = sm->GetCurrentStageId();

	for (const TrainerSpawn& s : trainerData_.GetSpawns())
	{
		if (!IsSpawnHere(s, stageId))
		{
			continue;
		}
		int ox = s.tileX;
		int oy = s.tileY;
		GetTrainerTile(s, ox, oy);

		// 向いている ほうの すぐ前（イベントの ACTION と同じ判定）
		if (std::abs(px - ox) + std::abs(py - oy) == 1 && IsActionReachable(ox, oy))
		{
			// 話しかけられたら、プレイヤーのほうを向く
			TrainerDir face;
			if (DirToward(ox, oy, px, py, face))
			{
				auto mv = trainerMoves_.find(s.trainerId);
				if (mv != trainerMoves_.end())
				{
					mv->second.dir = face;			// うごく トレーナーは しばらく こちらを 向いて 止まる
					mv->second.wait = 180;
				}
				else
				{
					trainerFacing_[s.trainerId] = face;
				}
			}

			// もう倒したトレーナー：再戦するか きいてから勝負
			if (defeatedTrainers_.count(s.trainerId) > 0)
			{
				StartStory("", BuildRematchScript(s.trainerId));
				return true;
			}

			StartTrainerBattle(s);
			return true;
		}
	}
	return false;
}

std::string GameScene::BuildRematchScript(int trainerId) const
{
	// ノベルの台本と同じ書き方：セリフ → @choice はい／いいえ → はいなら @rematch
	// セリフは Trainer.csv の 8列目（再戦する？）・9列目（いいえ のとき）。空なら下の ふつうのセリフ
	const TrainerMasterData* trainer = trainerData_.GetTrainer(trainerId);
	const std::string speaker = (trainer != nullptr && !trainer->name.empty()) ? trainer->name : "トレーナー";
	const std::string ask = (trainer != nullptr && !trainer->rematchMessage.empty())
		? trainer->rematchMessage : "もういちど しょうぶ する？";
	const std::string decline = (trainer != nullptr && !trainer->rematchDeclineMessage.empty())
		? trainer->rematchDeclineMessage : "そうか。また いつでも かかってきな！";

	// 大宮殿の 四柱・統率者：クリア後は「ほんきの しょうぶ」も えらべる
	const int strongId = palaceData_.GetStrongId(trainerId);
	const TrainerMasterData* strong = (strongId > 0) ? trainerData_.GetTrainer(strongId) : nullptr;
	const int masterId = palaceData_.GetGrandMasterId();
	const bool showStrong = (strong != nullptr && defeatedTrainers_.count(masterId) > 0);

	std::string s;
	s += "#" + speaker + "\n";
	s += ask + "\n";
	if (showStrong)
	{
		// 統率者の ほんきは、四柱 ぜんいんの ほんきに 勝ってから
		bool ready = true;
		if (trainerId == masterId)
		{
			for (int id : palaceData_.GetGrandPalaceTrainerIds())
			{
				const int other = palaceData_.GetStrongId(id);
				ready = ready && (id == masterId || other <= 0 || defeatedTrainers_.count(other) > 0);
			}
		}
		s += "@choice \"ほんきの しょうぶ\" strong \"ふつうの しょうぶ\" yes \"やめる\" no\n";
		s += "*strong\n";
		s += "#" + speaker + "\n";
		if (ready)
		{
			s += (strong->rematchMessage.empty() ? "では ほんきで いこう！" : strong->rematchMessage) + "\n";
			s += "@rematch " + std::to_string(strongId) + "\n";
		}
		else
		{
			s += (strong->rematchDeclineMessage.empty() ? "まずは 四柱の ほんきを こえて きなさい。" : strong->rematchDeclineMessage) + "\n";
		}
		s += "@jump fin\n";
	}
	else
	{
		s += "@choice \"はい\" yes \"いいえ\" no\n";
	}
	s += "*yes\n";
	s += "@rematch " + std::to_string(trainerId) + "\n";
	s += "@jump fin\n";
	s += "*no\n";
	s += "#" + speaker + "\n";
	s += decline + "\n";
	s += "*fin\n";
	return s;
}

// その マップに いま 立っている トレーナーか（TrainerSpawn.csv の 8列目の 条件も みる）
bool GameScene::IsSpawnHere(const TrainerSpawn& spawn, int stageId) const
{
	return spawn.stageId == stageId && flags_.Check(spawn.condition);
}

void GameScene::RebuildTrainerBlocks(void)
{
	const int stageId = StageManager::GetInstance()->GetCurrentStageId();

	std::vector<std::pair<int, int>> tiles;
	for (const TrainerSpawn& s : trainerData_.GetSpawns())
	{
		if (IsSpawnHere(s, stageId))
		{
			int tx = s.tileX;
			int ty = s.tileY;
			GetTrainerTile(s, tx, ty);
			tiles.push_back(std::make_pair(tx, ty));
			auto mv = trainerMoves_.find(s.trainerId);
			if (mv != trainerMoves_.end() && mv->second.moving)
			{
				tiles.push_back(std::make_pair(mv->second.fromX, mv->second.fromY));
			}
		}
	}

	// 画像つきイベント（話しかける相手など）も、立っているマスは通れない
	for (const EventSpawn& e : eventData_.GetEvents())
	{
		if (e.stageId == stageId && !e.image.empty() && IsEventActive(e))
		{
			tiles.push_back(std::make_pair(e.tileX, e.tileY));
		}
	}
	StageManager::GetInstance()->SetExtraBlockTiles(tiles);
}

void GameScene::DrawTrainers(void)
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	const int stageId = sm->GetCurrentStageId();

	for (const TrainerSpawn& s : trainerData_.GetSpawns())
	{
		if (!IsSpawnHere(s, stageId))
		{
			continue;
		}

		int tileX = s.tileX;
		int tileY = s.tileY;
		GetTrainerTile(s, tileX, tileY);

		// 歩いてくる演出中のトレーナーは、歩いた分だけずらして描く
		int offX = 0;
		int offY = 0;
		const bool isEventTrainer = (trainerEventPhase_ != TrainerEventPhase::NONE && s.trainerId == eventSpawn_.trainerId);
		auto mv = trainerMoves_.find(s.trainerId);
		const bool stepping = !isEventTrainer && mv != trainerMoves_.end() && mv->second.moving;
		if (isEventTrainer)
		{
			int dx = 0;
			int dy = 0;
			DirToVector(eventSpawn_.dir, dx, dy);
			offX = dx * eventWalked_;
			offY = dy * eventWalked_;
		}
		else if (stepping)
		{
			// うごく トレーナー：行き先の マスから、のこりの ぶんだけ もどして 描く
			int dx = 0;
			int dy = 0;
			DirToVector(mv->second.dir, dx, dy);
			const int dist = (dx != 0) ? csx : csy;
			offX = -dx * (dist - mv->second.walked);
			offY = -dy * (dist - mv->second.walked);
		}

		const int x = Camera2D::GetInstance()->WorldToScreenX(tileX * csx + offX);
		const int y = Camera2D::GetInstance()->WorldToScreenY(tileY * csy + offY);

		const TrainerMasterData* trainer = trainerData_.GetTrainer(s.trainerId);
		const TrainerSprite& sprite = GetTrainerSprite((trainer != nullptr) ? trainer->imagePath : "");
		const bool walking = (isEventTrainer && trainerEventPhase_ == TrainerEventPhase::WALK) || stepping;
		const TrainerDir facing = isEventTrainer ? eventSpawn_.dir : GetTrainerFacing(s);	// 歩いてくる演出中は、歩く向き
		const int img = PickFrame(sprite.frames[static_cast<int>(facing)], walking, stepping ? mv->second.walked : eventWalked_);
		if (img >= 0)
		{
			DrawTrainerImage(img, x, y, csx, csy, sprite.mirror[static_cast<int>(facing)]);
		}
		else
		{
			// 画像がないときは仮の四角（倒したあとは灰色）。向いている方向に白い印を出す
			const bool defeated = defeatedTrainers_.count(s.trainerId) > 0;
			DrawBox(x + 4, y + 4, x + csx - 4, y + csy - 4, defeated ? 0x888888 : 0xCC3333, true);

			int mx = x + csx / 2;
			int my = y + csy / 2;
			switch (facing)
			{
			case TrainerDir::UP:	my = y + 8;			break;
			case TrainerDir::DOWN:	my = y + csy - 8;	break;
			case TrainerDir::LEFT:	mx = x + 8;			break;
			case TrainerDir::RIGHT:	mx = x + csx - 8;	break;
			}
			DrawBox(mx - 3, my - 3, mx + 3, my + 3, 0xFFFFFF, true);
		}

		// 見つけた瞬間は、頭の上に「！」を出す
		if (isEventTrainer && trainerEventPhase_ == TrainerEventPhase::ALERT)
		{
			const int bx = x + csx / 2;
			const int by = y - 4;
			UiSkin::DrawExclaim(bx, by);
		}
	}
}

// ---------------------------------------------------------------------------
// イベント
// ---------------------------------------------------------------------------

// =============================================================
// 1歩 あるく たびの こと
// =============================================================

int GameScene::LeadLevel(void) const
{
	for (int i = 0; i < monsterParty_.GetCount(); i++)
	{
		const MonsterInstance* mon = monsterParty_.Get(i);
		if (mon != nullptr && !mon->IsEgg())
		{
			return mon->level;
		}
	}
	return 0;
}

void GameScene::SyncLegendFlags(void)
{
	// いちど だけ 会える モンスター。イベントの 条件に「!caught_117」のように つかう（つかまえるまで また 会える）
	static const int LEGENDS[] = { 114, 115, 116, 117, 118, 119, 120, 121, 122, 147, 148, 149, 150, 151 };
	for (int id : LEGENDS)
	{
		if (dex_.Get(id) == MonsterDex::State::CAUGHT)
		{
			flags_.On("caught_" + std::to_string(id));
		}
	}
}

bool GameScene::OnStep(void)
{
	StageManager* sm = StageManager::GetInstance();
	if (sm->GetChipSizeX() <= 0 || sm->GetChipSizeY() <= 0)
	{
		return false;
	}
	const int stage = sm->GetCurrentStageId();
	const int tx = player_->GetWorldPosX() / sm->GetChipSizeX();
	const int ty = player_->GetWorldPosY() / sm->GetChipSizeY();
	const bool sameStage = (stage == stepStageId_);
	const bool moved = sameStage && (std::abs(tx - stepTileX_) + std::abs(ty - stepTileY_) == 1);	// ワープは 1歩に かぞえない
	stepStageId_ = stage;
	stepTileX_ = tx;
	stepTileY_ = ty;
	if (!moved)
	{
		return false;
	}

	// あずかりや
	daycare_.Step(monsterData_);

	// なつき度（「なかよしのすず」を もっていると はやい）
	const int steps = (flags_.Get("walk_steps") + 1) % (FRIENDSHIP_STEPS * 2);
	flags_.Set("walk_steps", steps);
	for (int i = 0; i < monsterParty_.GetCount(); i++)
	{
		MonsterInstance* mon = monsterParty_.Get(i);
		const ItemMasterData* held = (mon->heldItemId > 0) ? itemData_.GetItem(mon->heldItemId) : nullptr;
		const bool bell = (held != nullptr && held->effect == ItemEffect::HOLD_FRIEND);
		if (steps % FRIENDSHIP_STEPS == 0 || (bell && steps == FRIENDSHIP_STEPS / 2))
		{
			MonsterParty::AddFriendship(*mon, 1);
		}
	}

	// まよけの おふだ
	const int repel = flags_.Get(REPEL_FLAG);
	if (repel > 0)
	{
		flags_.Set(REPEL_FLAG, repel - 1);
		if (repel == 1)
		{
			StartStory("", "#ナレーション\nまよけの おふだの こうかが きれたようだ……。\n");
			return true;
		}
	}

	// タマゴ
	for (int i = 0; i < monsterParty_.GetCount(); i++)
	{
		MonsterInstance* mon = monsterParty_.Get(i);
		if (!mon->IsEgg())
		{
			continue;
		}
		if (mon->eggSteps > 1)
		{
			mon->eggSteps--;
			continue;
		}
		StartStory("", BuildHatchScript(i));
		return true;
	}
	return false;
}

std::string GameScene::BuildHatchScript(int partyIndex)
{
	MonsterInstance* mon = monsterParty_.Get(partyIndex);
	MonsterDaycare::Hatch(monsterData_, *mon);
	const std::string id = std::to_string(mon->monsterId);
	std::string s;
	s += "#ナレーション\nおや……？　タマゴの ようすが……！\n";
	s += "@se hatch\n@cry " + id + "\n";
	s += "#ナレーション\nタマゴから " + mon->nickname + "が うまれた！\n";
	if (mon->shiny)
	{
		s += "#{player}\nまあ！　めずらしい いろを して いますわ！\n";
	}
	s += "#ナレーション\nニックネームを つけますか？\n";
	s += "@choice \"はい\" hatch_yes \"いいえ\" hatch_no\n";
	s += "*hatch_yes\n@nickname " + std::to_string(partyIndex) + "\n";
	s += "*hatch_no\n@end\n";
	return s;
}

std::string GameScene::BuildTradeEvoScript(void)
{
	std::string s = "#こうかんやさん\nわたしは たびの こうかんやさん。\\nこうかんすると すがたが かわる モンスターが いるのよ。\n";
	for (int i = 0; i < monsterParty_.GetCount(); i++)
	{
		const MonsterInstance* mon = monsterParty_.Get(i);
		const int toId = MonsterGrowth::GetTradeEvolution(monsterData_, *mon);
		if (toId == 0)
		{
			continue;
		}
		const std::string nick = mon->nickname;
		const std::string now = monsterData_.GetMonster(mon->monsterId)->name;
		s += "#こうかんやさん\nあら！　" + nick + "は こうかんで すがたが かわる子ね！\\nわたしと いちど こうかんして、すぐに おかえし しましょうか？\n";
		s += "@choice \"おねがいする\" te_yes \"やめておく\" te_no\n";
		s += "*te_yes\n#ナレーション\n" + nick + "を いちど わたして、すぐに かえして もらった！\n";
		s += "#ナレーション\nおや……？　" + nick + "の ようすが……！\n";
		s += "@tradeevolve " + std::to_string(i) + "\n";
		s += "#ナレーション\nおめでとう！　" + now + "は " + monsterData_.GetMonster(toId)->name + "に しんかした！\n";
		s += "#{player}\nなんて すてきな すがた ですの！\n@end\n";
		s += "*te_no\n#こうかんやさん\nきが かわったら また きてね。\n@end\n";
		return s;
	}
	// どの モンスターが こうかんで 進化するか おしえてくれる
	s += "#こうかんやさん\nたとえば ";
	int shown = 0;
	for (int id : monsterData_.GetMonsterIds())
	{
		const MonsterMasterData* m = monsterData_.GetMonster(id);
		for (const Evolution& evo : m->evolutions)
		{
			if (evo.trade && shown < 3)
			{
				s += (shown > 0 ? "・" : "") + m->name;
				shown++;
			}
		}
	}
	s += " なんかが そうよ。\\nてもちに つれて きたら、こえを かけてね。\n@end\n";
	return s;
}

std::string GameScene::BuildFriendshipScript(void) const
{
	for (int i = 0; i < monsterParty_.GetCount(); i++)
	{
		const MonsterInstance* mon = monsterParty_.Get(i);
		if (mon->IsEgg())
		{
			continue;
		}
		return "#おねえさん\nあなたの " + mon->nickname + "の きもちを みて あげる！\n#おねえさん\n……ふむふむ。\\n「"
			+ std::string(MonsterParty::FriendshipText(mon->friendship))
			+ "」って かんじ ね！\n#おねえさん\nいっしょに あるいたり、レベルを あげたり すると なかよく なれるわ。\\nなかよしに なると 進化する 子も いるのよ。\n@end\n";
	}
	return "#おねえさん\nモンスターと なかよく なると いいこと あるわよ。\n@end\n";
}

bool GameScene::IsEventActive(const EventSpawn& e) const
{
	// 「1回だけ」で、もう終わっているイベントは出ない
	if (e.once && flags_.IsOn(EventData::DoneFlagName(e.id)))
	{
		return false;
	}
	return flags_.Check(e.condition);
}

void GameScene::RunEvent(const EventSpawn& e)
{
	// 台本の途中でセーブされても二度と出ないように、始める前にフラグを立てておく
	if (e.once)
	{
		flags_.On(EventData::DoneFlagName(e.id));
	}
	if (e.trigger == EventTrigger::AUTO)
	{
		autoFired_.insert(e.id);
	}
	storyEventId_ = e.id;	// 台本の バトルで 全滅したとき、この イベントを やりなおせるように
	// 台本欄が「@shop:ID」ならショップ、「@box」ならボックス、「@quiz:ID」なら宮殿の マナー問題。それ以外は台本（ノベル）を再生する
	if (e.script.compare(0, 6, "@shop:") == 0)
	{
		OpenShop(std::atoi(e.script.c_str() + 6));
	}
	else if (e.script == "@box")
	{
		OpenBox();
	}
	else if (e.script == "@daycare")
	{
		// あずかりや
		auto scene = std::make_shared<DaycareScene>();
		scene->Setup(&monsterData_, &monsterParty_, &daycare_, &money_);
		SceneManager::GetInstance()->PushScene(scene);
	}
	else if (e.script == "@tradeevo")
	{
		StartStory("", BuildTradeEvoScript());		// こうかんやさん
	}
	else if (e.script == "@friendship")
	{
		StartStory("", BuildFriendshipScript());	// なつきぐあいを みてくれる 人
	}
	else if (e.script.compare(0, 6, "@quiz:") == 0)
	{
		// 宮殿の マナー問題（PalaceQuiz.csv）
		const PalaceQuizInfo* quiz = palaceData_.FindQuiz(std::atoi(e.script.c_str() + 6));
		if (quiz != nullptr)
		{
			StartStory("", PalaceData::BuildQuizScript(*quiz));
		}
	}
	else
	{
		StartStory(e.script);
	}
	storyEventId_ = -1;
}

bool GameScene::CheckEvents(void)
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (csx <= 0 || csy <= 0)
	{
		return false;
	}

	// プレイヤーのいるマス（トレーナー判定やエンカウントと同じ座標を使う）
	const int px = player_->GetWorldPosX() / csx;
	const int py = player_->GetWorldPosY() / csy;
	const int stageId = sm->GetCurrentStageId();

	const bool tileChanged = (px != lastEventTileX_ || py != lastEventTileY_);

	// @stepback 用：別のマスに入った瞬間の「1フレーム前の位置」＝ 前のマスにいた最後の位置
	if (tileChanged)
	{
		stepBackPosX_ = prevFramePosX_;
		stepBackPosY_ = prevFramePosY_;
		hasStepBack_ = (lastEventTileX_ >= 0);	// マップに来たばかりのときは戻す先がない
	}
	prevFramePosX_ = static_cast<float>(player_->GetWorldPosX());
	prevFramePosY_ = static_cast<float>(player_->GetWorldPosY());
	const InputManager* input = InputManager::GetInstance();
	const bool actionKey = input->IsTrgDown(KEY_INPUT_RETURN)
		|| input->IsTrgDown(KEY_INPUT_SPACE)
		|| input->IsTrgDown(KEY_INPUT_Z);

	lastEventTileX_ = px;
	lastEventTileY_ = py;

	for (const EventSpawn& e : eventData_.GetEvents())
	{
		if (e.stageId != stageId || !IsEventActive(e))
		{
			continue;
		}
		if (DebugWalk::IsOn() && e.trigger != EventTrigger::ACTION)
		{
			continue;	// デバッグ：ふんだだけ・入っただけで 始まる 話は 始めない
		}

		bool fire = false;
		switch (e.trigger)
		{
		case EventTrigger::ACTION:
			// 同じマスか、向いている ほうの すぐ前で 決定キーを押した
			fire = actionKey && IsActionReachable(e.tileX, e.tileY);
			break;
		case EventTrigger::TOUCH:
			fire = tileChanged && px == e.tileX && py == e.tileY;
			break;
		case EventTrigger::AUTO:
			fire = (autoFired_.count(e.id) == 0) && (retryWait_.count(e.id) == 0);
			break;
		}

		if (fire)
		{
			// 話しかけたときは、その人が プレイヤーのほうを向く（となりのマスから話したときだけ）
			TrainerDir face;
			if (e.trigger == EventTrigger::ACTION && DirToward(e.tileX, e.tileY, px, py, face))
			{
				eventFacing_[e.id] = face;
			}
			RunEvent(e);
			return true;
		}
	}
	return false;
}

void GameScene::DrawEvents(void)
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	const int stageId = sm->GetCurrentStageId();

	for (const EventSpawn& e : eventData_.GetEvents())
	{
		if (e.stageId != stageId || e.image.empty() || !IsEventActive(e))
		{
			continue;
		}

		// 立ち絵を出す。ふだんは下向き、話しかけたあとは プレイヤーのほうを向く
		// その向きの絵がなければ、下向き → ある向きのもの の順に使う
		TrainerDir facing = TrainerDir::DOWN;
		auto faceIt = eventFacing_.find(e.id);
		if (faceIt != eventFacing_.end())
		{
			facing = faceIt->second;
		}

		const TrainerSprite& sprite = GetTrainerSprite(e.image);
		int dirIndex = static_cast<int>(facing);
		int img = PickFrame(sprite.frames[dirIndex], false, 0);
		if (img < 0)
		{
			dirIndex = static_cast<int>(TrainerDir::DOWN);
			img = PickFrame(sprite.frames[dirIndex], false, 0);
		}
		for (size_t d = 0; d < sprite.frames.size() && img < 0; d++)
		{
			dirIndex = static_cast<int>(d);
			img = PickFrame(sprite.frames[d], false, 0);
		}
		if (img < 0)
		{
			continue;
		}

		const int x = Camera2D::GetInstance()->WorldToScreenX(e.tileX * csx);
		const int y = Camera2D::GetInstance()->WorldToScreenY(e.tileY * csy + e.imageOffsetY);	// Event.csv の 上下ずらし
		DrawTrainerImage(img, x, y, csx, csy, sprite.mirror[dirIndex]);	// 左向きを右向きの反転で作っているときは反転
	}
}

const TrainerSprite& GameScene::GetTrainerSprite(const std::string& spec)
{
	auto it = trainerImages_.find(spec);
	if (it != trainerImages_.end())
	{
		return it->second;
	}

	// 失敗した向きは空のまま（仮の四角で表示される）。失敗も覚えておき、毎フレーム読み直さない
	return trainerImages_[spec] = LoadTrainerSprite(spec);
}

TrainerDir GameScene::GetTrainerFacing(const TrainerSpawn& spawn) const
{
	auto it = trainerFacing_.find(spawn.trainerId);
	if (it != trainerFacing_.end())
	{
		return it->second;
	}
	return GetTrainerSightDir(spawn);
}

TrainerDir GameScene::GetTrainerSightDir(const TrainerSpawn& spawn) const
{
	auto mv = trainerMoves_.find(spawn.trainerId);
	return (mv != trainerMoves_.end()) ? mv->second.dir : spawn.dir;
}

// うごく トレーナー：LOOK は ときどき 向きを かえる。WALK は 向いている ほうへ n マス いって もどる。
// WANDER は もとの マスから r マス いないを うろうろ。プレイヤーの いる マスと その となりには 入らない
void GameScene::UpdateTrainerMoves(void)
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (csx <= 0 || csy <= 0)
	{
		return;
	}
	const int stageId = sm->GetCurrentStageId();
	const int px = static_cast<int>(player_->GetWorldPosX()) / csx;
	const int py = static_cast<int>(player_->GetWorldPosY()) / csy;

	for (const TrainerSpawn& s : trainerData_.GetSpawns())
	{
		if (!IsSpawnHere(s, stageId) || s.move == 0)
		{
			continue;
		}
		auto found = trainerMoves_.find(s.trainerId);
		if (found == trainerMoves_.end())
		{
			TrainerMove m;
			GetTrainerTile(s, m.homeX, m.homeY);
			m.dir = s.dir;
			m.wait = 30 + GetRand(90);
			found = trainerMoves_.insert(std::make_pair(s.trainerId, m)).first;
		}
		TrainerMove& m = found->second;

		// 1マス 歩いている とちゅう
		if (m.moving)
		{
			m.walked += TRAINER_MOVE_SPEED;
			const int dist = (m.dir == TrainerDir::LEFT || m.dir == TrainerDir::RIGHT) ? csx : csy;
			if (m.walked >= dist)
			{
				m.moving = false;
				m.walked = 0;
				m.wait = 40 + GetRand(80);
			}
			continue;
		}
		if (--m.wait > 0)
		{
			continue;
		}

		// LOOK：ほかの 向きを 見る
		if (s.move == 1)
		{
			const TrainerDir dirs[4] = { TrainerDir::UP, TrainerDir::DOWN, TrainerDir::LEFT, TrainerDir::RIGHT };
			TrainerDir next = dirs[GetRand(3)];
			if (next == m.dir)
			{
				next = s.dir;
			}
			m.dir = next;
			m.wait = 70 + GetRand(110);
			continue;
		}

		int cx = m.homeX;
		int cy = m.homeY;
		GetTrainerTile(s, cx, cy);
		TrainerDir want = m.dir;
		if (s.move == 2)
		{
			// WALK：もとの 向きに そって いったり きたり
			int fx = 0;
			int fy = 0;
			DirToVector(s.dir, fx, fy);
			const int along = (cx - m.homeX) * fx + (cy - m.homeY) * fy;
			if (!m.back && along >= s.moveRange) m.back = true;
			if (m.back && along <= 0) m.back = false;
			const TrainerDir opposite = (s.dir == TrainerDir::UP) ? TrainerDir::DOWN : (s.dir == TrainerDir::DOWN) ? TrainerDir::UP
				: (s.dir == TrainerDir::LEFT) ? TrainerDir::RIGHT : TrainerDir::LEFT;
			want = m.back ? opposite : s.dir;
		}
		else
		{
			const TrainerDir dirs[4] = { TrainerDir::UP, TrainerDir::DOWN, TrainerDir::LEFT, TrainerDir::RIGHT };
			want = dirs[GetRand(3)];
		}
		int dx = 0;
		int dy = 0;
		DirToVector(want, dx, dy);
		const int tx = cx + dx;
		const int ty = cy + dy;
		m.dir = want;

		bool ok = (std::abs(tx - px) > 1 || std::abs(ty - py) > 1);	// プレイヤーの ちかくには 入らない
		if (s.move == 3)
		{
			ok = ok && (std::abs(tx - m.homeX) + std::abs(ty - m.homeY) <= s.moveRange);
		}
		ok = ok && !sm->IsBlocked(static_cast<float>(tx * csx + csx / 2), static_cast<float>(ty * csy + csy / 2));
		if (!ok)
		{
			if (s.move == 2) m.back = !m.back;		// ふさがって いたら ひきかえす
			m.wait = 30 + GetRand(60);
			continue;
		}
		m.fromX = cx;
		m.fromY = cy;
		m.moving = true;
		m.walked = 0;
		trainerTileOverride_[s.trainerId] = std::make_pair(tx, ty);
		RebuildTrainerBlocks();
	}
}

void GameScene::GetTrainerTile(const TrainerSpawn& spawn, int& tileX, int& tileY) const
{
	auto it = trainerTileOverride_.find(spawn.trainerId);
	if (it != trainerTileOverride_.end())
	{
		tileX = it->second.first;
		tileY = it->second.second;
	}
	else
	{
		tileX = spawn.tileX;
		tileY = spawn.tileY;
	}
}

void GameScene::StartTrainerEvent(const TrainerSpawn& spawn, int tileX, int tileY, int gap)
{
	AudioManager::GetInstance()->PlaySE(SoundID::SE_ALERT);	// 見つかった！

	eventSpawn_ = spawn;
	eventStartX_ = tileX;
	eventStartY_ = tileY;
	eventGap_ = std::max(0, gap);
	eventWalked_ = 0;
	eventTimer_ = 0;
	trainerEventPhase_ = TrainerEventPhase::ALERT;
}

void GameScene::UpdateTrainerEvent(void)
{
	switch (trainerEventPhase_)
	{
	case TrainerEventPhase::ALERT:
		if (++eventTimer_ >= TRAINER_ALERT_FRAMES)
		{
			trainerEventPhase_ = TrainerEventPhase::WALK;
		}
		break;

	case TrainerEventPhase::WALK:
	{
		StageManager* sm = StageManager::GetInstance();
		const bool horizontal = (eventSpawn_.dir == TrainerDir::LEFT || eventSpawn_.dir == TrainerDir::RIGHT);
		const int distance = eventGap_ * (horizontal ? sm->GetChipSizeX() : sm->GetChipSizeY());

		eventWalked_ += TRAINER_WALK_SPEED;
		if (eventWalked_ >= distance)
		{
			FinishTrainerEvent();
		}
		break;
	}

	default:
		break;
	}
}

void GameScene::FinishTrainerEvent(void)
{
	// 歩いた先のマスを、トレーナーの新しい立ち位置にする（通行不可マスも更新）
	int dx = 0;
	int dy = 0;
	DirToVector(eventSpawn_.dir, dx, dy);
	trainerTileOverride_[eventSpawn_.trainerId] =
		std::make_pair(eventStartX_ + dx * eventGap_, eventStartY_ + dy * eventGap_);
	RebuildTrainerBlocks();

	trainerEventPhase_ = TrainerEventPhase::NONE;
	eventWalked_ = 0;

	StartTrainerBattle(eventSpawn_);
}

// そらをとぶ（マップ画面から）。ステージを かえて、その マスの まんなかに 立つ
void GameScene::FlyTo(int stageId, int tileX, int tileY)
{
	// 行き先の マスの まんなかへ。くもに おおわれた ところで ステージが かわる（マスの 大きさは どの マップも おなじ）
	StageManager* sm = StageManager::GetInstance();
	const float x = static_cast<float>(tileX * sm->GetChipSizeX() + sm->GetChipSizeX() / 2);
	const float y = static_cast<float>(tileY * sm->GetChipSizeY() + sm->GetChipSizeY() / 2);
	StartWarp(stageId, x, y, MapFade::Kind::FLY);
}

// ---------------------------------------------------------------------------
// 扉・階段の ワープ（暗転 → 行き先へ → 明転）
// ---------------------------------------------------------------------------

void GameScene::StartWarp(int stageId, float x, float y, MapFade::Kind kind)
{
	warpStageId_ = stageId;
	warpPosX_ = x;
	warpPosY_ = y;
	warpKind_ = kind;
	player_->GetFacingStep(warpDirX_, warpDirY_);
	warpPhase_ = WarpPhase::FADE_OUT;
	warpTimer_ = 0;
	const float footX = static_cast<float>(player_->GetWorldPosX());
	const float footY = static_cast<float>(player_->GetWorldPosY());
	FieldSound::Play(FieldSound::DepartSe(StageManager::GetInstance()->GetCurrentStageId(), stageId, kind, fieldSound_.GroundAt(footX, footY)));
}

void GameScene::UpdateWarp(void)
{
	switch (warpPhase_)
	{
	case WarpPhase::FADE_OUT:
		if (++warpTimer_ > MapFade::Frames(warpKind_, false))
		{
			// すっかり おおわれた ところで 行き先へ
			StageManager* sm = StageManager::GetInstance();
			if (warpStageId_ != sm->GetCurrentStageId())
			{
				sm->ChangeStage(warpStageId_);
			}
			player_->ApplyWarp(warpPosX_, warpPosY_);
			player_->LockMoveUntilRelease(WARP_MOVE_LOCK_FRAMES);	// ついたら いったん 止まる
			prevFramePosX_ = warpPosX_;
			prevFramePosY_ = warpPosY_;
			hasStepBack_ = false;
			fieldSound_.Reset(static_cast<float>(player_->GetWorldPosX()), static_cast<float>(player_->GetWorldPosY()));
			FieldSound::Play(FieldSound::ArriveSe(warpStageId_, warpKind_));
			Camera2D::GetInstance()->ScreenMove(player_->GetWorldPosX(), player_->GetWorldPosY());
			warpPhase_ = WarpPhase::FADE_IN;
			warpTimer_ = 0;
		}
		break;

	case WarpPhase::FADE_IN:
		if (++warpTimer_ >= MapFade::Frames(warpKind_, true))
		{
			warpPhase_ = WarpPhase::NONE;
			warpTimer_ = 0;
		}
		break;

	default:
		break;
	}
}

void GameScene::DrawWarpFade(void) const
{
	if (warpPhase_ == WarpPhase::NONE)
	{
		return;
	}
	const bool opening = (warpPhase_ == WarpPhase::FADE_IN);
	const float t = static_cast<float>(warpTimer_) / MapFade::Frames(warpKind_, opening);
	const Camera2D* cam = Camera2D::GetInstance();
	MapFade::Draw(warpKind_, opening, t,
		cam->WorldToScreenX(player_->GetWorldPosX()), cam->WorldToScreenY(player_->GetWorldPosY()), warpDirX_, warpDirY_);
}

// ---------------------------------------------------------------------------
// はじめて おとずれた 町の 到着演出（画面の まんなかに 大きな 地名）
// ---------------------------------------------------------------------------

void GameScene::DrawArrival(void) const
{
	if (arrivalTimer_ <= 0 || arrivalName_.empty())
	{
		return;
	}

	const int elapsed = ARRIVAL_FRAMES - arrivalTimer_;
	const int IN_FRAMES = 24;		// 出てくるまで
	const int OUT_FRAMES = 40;		// 消えるまで

	// 濃さ（出てくる → しばらく → 消える）
	int alpha = 255;
	if (elapsed < IN_FRAMES)
	{
		alpha = 255 * elapsed / IN_FRAMES;
	}
	else if (arrivalTimer_ < OUT_FRAMES)
	{
		alpha = 255 * arrivalTimer_ / OUT_FRAMES;
	}

	// 帯の 高さは 出てくる ときに ひらく
	const float open = (elapsed < IN_FRAMES) ? static_cast<float>(elapsed) / IN_FRAMES : 1.0f;
	const int cy = Application::SCREEN_SIZE_Y * 3 / 10;
	const int halfH = static_cast<int>(64 * open);

	// 半透明の 黒い 帯と、金の 線
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha * 170 / 255);
	DrawBox(0, cy - halfH, Application::SCREEN_SIZE_X, cy + halfH, GetColor(20, 5, 8), true);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	UiSkin::DrawDivider(Application::SCREEN_SIZE_X / 8, cy - halfH, Application::SCREEN_SIZE_X * 7 / 8);
	UiSkin::DrawDivider(Application::SCREEN_SIZE_X / 8, cy + halfH - 2, Application::SCREEN_SIZE_X * 7 / 8);

	if (open >= 1.0f)
	{
		// 大きな 地名（左右から すこし すべりこむ）
		const int font = UiSkin::TitleFont();
		const int slide = (elapsed < IN_FRAMES + 16) ? (IN_FRAMES + 16 - elapsed) * 3 : 0;
		const std::string title = "～ " + arrivalName_ + " ～";
		if (font >= 0)
		{
			const int w = GetDrawStringWidthToHandle(title.c_str(), static_cast<int>(title.size()), font);
			DrawStringToHandle(Application::SCREEN_SIZE_X / 2 - w / 2 + slide, cy - 34, title.c_str(), UiSkin::GOLD, font, UiSkin::EDGE);
		}
		else
		{
			const int w = GetDrawStringWidth(title.c_str(), static_cast<int>(title.size()));
			DrawString(Application::SCREEN_SIZE_X / 2 - w / 2 + slide, cy - 24, title.c_str(), UiSkin::GOLD);
		}

		// した の ことば
		const std::string sub = "はじめて おとずれた！";
		const int sw = GetDrawStringWidth(sub.c_str(), static_cast<int>(sub.size()));
		DrawString(Application::SCREEN_SIZE_X / 2 - sw / 2 - slide, cy + 20, sub.c_str(), UiSkin::TEXT);

		// きらきら（帯の まわりに ちらばる）
		for (int i = 0; i < 6; i++)
		{
			const int t = (elapsed * 2 + i * 37) % 120;
			const double scale = 0.4 + 0.6 * std::sin(t / 120.0 * DX_PI);
			const int sx = Application::SCREEN_SIZE_X / 8 + (i * 197) % (Application::SCREEN_SIZE_X * 3 / 4);
			const int sy = cy - halfH + ((i * 53) % (halfH * 2));
			UiSkin::DrawSparkle(sx, sy, scale, elapsed * 0.03 + i);
		}
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

// ---------------------------------------------------------------------------
// かぎの かかった 扉（WarpList.csv に 行き先の ない 扉）
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// なみのり
// ---------------------------------------------------------------------------

// 話しかけ・しらべる が とどくか：同じマス、または 向いている ほうの すぐ前（中心どうしが 0.85マス いない）
// （まえは「となりの マス」なら どこでも よかったので、マスの はしに いると はなれていても 話しかけられた）
bool GameScene::IsActionReachable(int tileX, int tileY) const
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (csx <= 0 || csy <= 0)
	{
		return false;
	}
	const int px = player_->GetWorldPosX();
	const int py = player_->GetWorldPosY();
	if (px / csx == tileX && py / csy == tileY)
	{
		return true;
	}
	int fx = 0, fy = 0;
	player_->GetFacingStep(fx, fy);
	const float dx = static_cast<float>(tileX * csx + csx / 2 - px);
	const float dy = static_cast<float>(tileY * csy + csy / 2 - py);
	const float along = dx * fx + dy * fy;					// 向いている ほうへの きょり
	const float side = std::abs(dx * fy) + std::abs(dy * fx);	// よこの ずれ
	const float size = static_cast<float>((fx != 0) ? csx : csy);
	return along > 0.0f && along <= size * 0.85f && side <= size * 0.6f;
}

void GameScene::UpdateSurf(void)
{
	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (csx <= 0 || csy <= 0)
	{
		return;
	}
	const bool water = sm->IsWaterTile(player_->GetWorldPosX() / csx, player_->GetWorldPosY() / csy);
	if (sm->IsSurfing() != water)
	{
		sm->SetSurfing(water);
		if (!water)
		{
			FieldSound::Play("surf_off");		// 陸に あがった
		}
	}
}

std::string GameScene::SurfUserName(void) const
{
	for (int i = 0; i < monsterParty_.GetCount(); i++)
	{
		const MonsterInstance* m = monsterParty_.Get(i);
		if (m->IsEgg())
		{
			continue;
		}
		for (const MoveSlot& s : m->moves)
		{
			if (s.moveId == SURF_MOVE_ID)
			{
				return m->nickname;
			}
		}
	}
	return "";
}

bool GameScene::CheckSurfStart(void)
{
	StageManager* sm = StageManager::GetInstance();
	if (sm->IsSurfing())
	{
		return false;
	}
	const InputManager* input = InputManager::GetInstance();
	const bool actionKey = input->IsTrgDown(KEY_INPUT_RETURN)
		|| input->IsTrgDown(KEY_INPUT_SPACE)
		|| input->IsTrgDown(KEY_INPUT_Z);
	if (!actionKey)
	{
		return false;
	}
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (csx <= 0 || csy <= 0)
	{
		return false;
	}
	int dx = 0, dy = 0;
	player_->GetFacingStep(dx, dy);
	const int tx = player_->GetWorldPosX() / csx + dx;
	const int ty = player_->GetWorldPosY() / csy + dy;
	if (!sm->IsWaterTile(tx, ty))
	{
		return false;
	}

	const std::string who = SurfUserName();
	std::string s;
	s += "#ナレーション\n";
	if (who.empty())
	{
		s += "うみが ひろがっている。\\nなみのりが できれば わたれそうだ。\n";
	}
	else
	{
		s += "うみが ひろがっている。\\n" + who + "の なみのりで わたりますか？\n";
		s += "@choice \"はい\" yes \"いいえ\" no\n";
		s += "*yes\n";
		s += "#{player}\n";
		s += "では " + who + "、おねがいしますわね！\\nいざ、うみへ～！\n";
		s += "@surf\n";
		s += "*no\n";
	}
	StartStory("", s);
	return true;
}

void GameScene::DrawSurfRide(void)
{
	StageManager* sm = StageManager::GetInstance();
	if (!sm->IsSurfing())
	{
		return;
	}
	Camera2D* cam = Camera2D::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	const int x = cam->WorldToScreenX(player_->GetWorldPosX());
	const int bob = static_cast<int>(2.0 * std::sin(playFrames_ / 12.0));
	const int y = cam->WorldToScreenY(player_->GetWorldPosY()) + csy / 4 + bob;
	const int rx = csx * 9 / 20;
	const int ry = csy / 5;

	// なみの わ（ひろがって きえる）
	const int t = playFrames_ % 60;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 200 - t * 3);
	DrawOval(x, y + ry / 2, rx + t / 3, ry + t / 6, GetColor(230, 245, 255), FALSE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	// 宝珠の いかだ（しんじゅいろの からと ふち）
	DrawOval(x, y + 3, rx, ry, GetColor(40, 60, 110), TRUE);
	DrawOval(x, y, rx, ry, GetColor(245, 230, 240), TRUE);
	DrawOval(x, y, rx, ry, GetColor(180, 120, 160), FALSE);
	DrawOval(x - rx / 3, y - ry / 3, rx / 4, ry / 3, GetColor(255, 255, 255), TRUE);
}

bool GameScene::CheckLockedDoor(void)
{
	const InputManager* input = InputManager::GetInstance();
	const bool actionKey = input->IsTrgDown(KEY_INPUT_RETURN)
		|| input->IsTrgDown(KEY_INPUT_SPACE)
		|| input->IsTrgDown(KEY_INPUT_Z);
	if (!actionKey)
	{
		return false;
	}

	StageManager* sm = StageManager::GetInstance();
	const int csx = sm->GetChipSizeX();
	const int csy = sm->GetChipSizeY();
	if (csx <= 0 || csy <= 0)
	{
		return false;
	}
	int dx = 0;
	int dy = 0;
	player_->GetFacingStep(dx, dy);
	const int tx = player_->GetWorldPosX() / csx + dx;
	const int ty = player_->GetWorldPosY() / csy + dy;
	if (!sm->IsLockedDoor(tx, ty))
	{
		return false;
	}
	FieldSound::Play("locked");
	StartStory("", BuildLockedDoorScript(sm->GetCurrentStageId(), tx, ty));
	return true;
}

std::string GameScene::BuildLockedDoorScript(int stageId, int tileX, int tileY) const
{
	// 家ごとに いつも おなじ ひとことが 出るように、場所から えらぶ
	static const char* const LINES[] =
	{
		"かぎが かかっている。\\nなかから おおきな いびきが きこえる……。",
		"かぎが かかっている。\\nドアに「ただいま りょこうちゅう」の はりがみが ある。",
		"かぎが かかっている。\\nなかから おいしそうな カレーの においが する！",
		"かぎが かかっている。\\nポストに てがみが ぎっしり つまっている……。",
		"かぎが かかっている。\\nドアの むこうで モンスターが くんくん においを かいでいる。",
		"かぎが かかっている。\\n「セールス おことわり」と かいてある。",
		"コンコン…… ノックしてみた。\\nへんじが ない。るすの ようだ。",
		"かぎが かかっている。\\nまどから テレビの おとが もれてくる。",
		"かぎが かかっている。\\nなかで だれかが ピアノの れんしゅうを している。",
		"かぎが かかっている。\\nげんかんに ちいさな くつが きちんと ならんでいる。",
	};
	const int count = static_cast<int>(sizeof(LINES) / sizeof(LINES[0]));
	const int index = std::abs(stageId * 31 + tileX * 7 + tileY * 13) % count;

	std::string s;
	s += "#ナレーション\n";
	s += std::string(LINES[index]) + "\n";
	return s;
}
