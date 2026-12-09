#include "GameScene.h"
#include "../../../AppSystem/Audio/AudioManager.h"

#include <algorithm>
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
#include "../SaveSlotScene/SaveSystem.h"
#include "../../../AppSystem/InputManager/InputManager.h"
#include "../../Object/Player/Player.h"
#include "../../../AppSystem/Camera/Camera2D.h"
#include "../BattleTransition/BattleTransitionScene.h"
#include "../../../Common/DebugView.h"
#include "../../Object/Stage/StageManager.h"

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
		{ 1, 3 },	// キズぐすり
		{ 12, 5 },	// モンスターボール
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

	trainerData_.Init();
	eventData_.Init();
	shopData_.Init();
	flags_.Clear();
	autoFired_.clear();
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
}

void GameScene::Update(void)
{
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
				if (s.trainerId == rematchId && s.stageId == StageManager::GetInstance()->GetCurrentStageId())
				{
					StartTrainerBattle(s);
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

#ifdef _DEBUG
	// デバッグ：F1 でロザリオを全部もらう（大宮殿のテスト用）
	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_F1))
	{
		for (const auto& p : palaceData_.GetPalaces())
		{
			flags_.On(PalaceData::RosarioFlag(p.id));
		}
	}
#endif

	// フィールドのBGM（ステージ専用の曲があればそれ、なければ BGM_FIELD。SoundTable::GetFieldBgm）
	AudioManager::GetInstance()->PlayBGM(SoundTable::GetFieldBgm(StageManager::GetInstance()->GetCurrentStageId()));

	if (stageNameTimer_ > 0)
	{
		stageNameTimer_--;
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

	// ポーズ画面を積む
	if (InputManager::GetInstance()->IsTrgDown(KEY_INPUT_ESCAPE))
	{
		// メニュー画面を積む（手持ち・バッグ・セーブ処理を渡す）
		auto pause = std::make_shared<PauseScene>();
		pause->Setup(&monsterData_, &monsterParty_, &itemData_, &inventory_,
			[this]() { return SaveGame(); });
		pause->SetBox(&monsterBox_);		// メニューの「ボックス」で開けるように
		pause->SetDex(&dex_);				// メニューの「ずかん」で開けるように
		pause->SetPlayerInfo(money_, palaceData_.SyncRosarioFlags(flags_), palaceData_.GetRequiredRosarios());
		pause->SetPlayTime(playFrames_ / 60);	// 「トレーナー」画面の プレイじかん
		SceneManager::GetInstance()->PushScene(pause);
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

	// うごく トレーナー（あたりを 見まわす・いったり きたり・うろうろ）
	UpdateTrainerMoves();

	// 足もとを 知らせる（草むらに ふみこんだら ガサガサ ゆれる）
	StageManager::GetInstance()->NotifyStep(static_cast<float>(player_->GetWorldPosX()), static_cast<float>(player_->GetWorldPosY() + 12));

	// ステージが切り替わったら、トレーナーが立っているマスを通行不可にし直す
	if (StageManager::GetInstance()->GetCurrentStageId() != lastStageId_)
	{
		lastStageId_ = StageManager::GetInstance()->GetCurrentStageId();
		RebuildTrainerBlocks();

		// 行ったことの ある 場所を おぼえる（マップ画面で 明るく なり、そらをとぶで 行ける。建物の 中は その 町）
		const int place = MapScene::PlaceOf(lastStageId_);
		if (place >= 0)
		{
			flags_.On("visited_" + std::to_string(place));
		}

		// 地名を出す（StageList.csv の9列目）。同じ名前のマップどうしの移動では出さない
		// 地名が空のマップ（家の中など）では何も出さず、前の地名を覚えたままにする
		// （家から外に出たときに、町の名前がもう一度出ないように）
		const std::string name = StageManager::GetInstance()->GetStageName(lastStageId_);
		if (!name.empty() && name != stageName_)
		{
			stageNameTimer_ = STAGE_NAME_FRAMES;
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

	// マップ上のイベント（手持ちがいなくても動く）
	if (CheckEvents())
	{
		return;
	}

	// エンカウント判定(指定チップを踏んだ時に確率で遭遇)
	// 戦えるモンスターがいない／バトル結果の処理待ちのときは判定しない
	if (battle_ == nullptr && monsterParty_.HasAlive())
	{
		// 隣のトレーナーに話しかけたら勝負（宮殿の主など、視線0のトレーナーはこれでだけ始まる）
		if (CheckTrainerTalk())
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
			player_->GetWorldPosX(), player_->GetWorldPosY(), monsterId, level))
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
	player_->Draw();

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

	// 地名
	DrawStageName();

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

void GameScene::StartBattle(int monsterId, int level)
{
	battle_ = std::make_shared<BattleScene>();
	battle_->Setup(&monsterData_, &monsterParty_, monsterId, level);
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
	novel->SetDex(&dex_);
	novel->SetTrainers(&trainerData_);	// 台本の @trainer（はかせとの お試しバトル）
	novel->SetExtraCommand([this](const std::string& name, const std::vector<std::string>& args)
		{
			return OnStoryCommand(name, args);
		});
	SceneManager::GetInstance()->PushScene(novel);
}

// 台本から呼ばれる、フィールド側のコマンド
bool GameScene::OnStoryCommand(const std::string& name, const std::vector<std::string>& args)
{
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

		// 統率者（グランドマスター）に勝ったら、ゲームクリアへ
		// ※GrandPalace.csv が無いときは CLEAR_TRAINER_ID に勝ったらクリア
		const int clearId = (palaceData_.GetGrandMasterId() > 0) ? palaceData_.GetGrandMasterId() : CLEAR_TRAINER_ID;
		if (trainerId == clearId)
		{
			SceneManager::GetInstance()->PushScene(std::make_shared<GameClearScene>());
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
	DrawBox(x1, y1, x2, y2, GetColor(255, 255, 255), true);
	DrawBox(x1, y1, x2, y2, GetColor(0, 0, 0), false);

	const int black = GetColor(0, 0, 0);
	DrawFormatString(x1 + 20, y1 + 25, black, "てもちの モンスターが みんな たおれてしまった…");
	DrawFormatString(x1 + 20, y1 + 55, black, "さいごに やすんだ ばしょに もどされ、モンスターは かいふくした！");

	// 点滅する「次へ」の合図
	if ((defeatTimer_ / 30) % 2 == 0)
	{
		DrawFormatString(x2 - 40, y2 - 28, black, "▼");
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
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha * 220 / 255);
	DrawBox(x1, y1, x1 + w + 48, y1 + 44, 0xFFFFFF, true);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawBox(x1, y1, x1 + w + 48, y1 + 44, 0x333333, false);
	DrawString(x1 + 24, y1 + 14, stageName_.c_str(), 0x000000);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void GameScene::RememberHealPoint(void)
{
	healStageId_ = StageManager::GetInstance()->GetCurrentStageId();
	healPosX_ = static_cast<float>(player_->GetWorldPosX());
	healPosY_ = static_cast<float>(player_->GetWorldPosY());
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
	std::string header, line2, line3, line4;
	std::getline(ifs, header);
	std::getline(ifs, line2);
	std::getline(ifs, line3);
	std::getline(ifs, line4);		// 古いセーブには無い（そのときは、はじまりの位置に戻る）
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
		if (s.stageId != stageId || defeatedTrainers_.count(s.trainerId) > 0)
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
		if (s.stageId != stageId)
		{
			continue;
		}
		int ox = s.tileX;
		int oy = s.tileY;
		GetTrainerTile(s, ox, oy);

		// 上下左右のとなり（イベントの ACTION と同じ判定）
		if (std::abs(px - ox) + std::abs(py - oy) == 1)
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

	std::string s;
	s += "#" + speaker + "\n";
	s += ask + "\n";
	s += "@choice \"はい\" yes \"いいえ\" no\n";
	s += "*yes\n";
	s += "@rematch " + std::to_string(trainerId) + "\n";
	s += "@jump fin\n";
	s += "*no\n";
	s += "#" + speaker + "\n";
	s += decline + "\n";
	s += "*fin\n";
	return s;
}

void GameScene::RebuildTrainerBlocks(void)
{
	const int stageId = StageManager::GetInstance()->GetCurrentStageId();

	std::vector<std::pair<int, int>> tiles;
	for (const TrainerSpawn& s : trainerData_.GetSpawns())
	{
		if (s.stageId == stageId)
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
		if (s.stageId != stageId)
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
			DrawBox(bx - 8, by - 22, bx + 8, by, 0xFFFFFF, true);
			DrawBox(bx - 8, by - 22, bx + 8, by, 0x000000, false);
			DrawFormatString(bx - 3, by - 19, 0xCC0000, "!");
		}
	}
}

// ---------------------------------------------------------------------------
// イベント
// ---------------------------------------------------------------------------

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
	// 台本欄が「@shop:ID」ならショップ、「@box」ならボックス、「@quiz:ID」なら宮殿の マナー問題。それ以外は台本（ノベル）を再生する
	if (e.script.compare(0, 6, "@shop:") == 0)
	{
		OpenShop(std::atoi(e.script.c_str() + 6));
	}
	else if (e.script == "@box")
	{
		OpenBox();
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

		bool fire = false;
		switch (e.trigger)
		{
		case EventTrigger::ACTION:
			// 同じマス、または上下左右の隣で、決定キーを押した
			fire = actionKey && (std::abs(px - e.tileX) + std::abs(py - e.tileY) <= 1);
			break;
		case EventTrigger::TOUCH:
			fire = tileChanged && px == e.tileX && py == e.tileY;
			break;
		case EventTrigger::AUTO:
			fire = (autoFired_.count(e.id) == 0);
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
		if (s.stageId != stageId || s.move == 0)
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
	StageManager* sm = StageManager::GetInstance();
	sm->ChangeStage(stageId);
	const float x = static_cast<float>(tileX * sm->GetChipSizeX() + sm->GetChipSizeX() / 2);
	const float y = static_cast<float>(tileY * sm->GetChipSizeY() + sm->GetChipSizeY() / 2);
	player_->SetWorldPos(x, y);
	Camera2D::GetInstance()->ScreenMove(player_->GetWorldPosX(), player_->GetWorldPosY());
	// lastStageId_ は そのまま にして、次の Update で 地名・トレーナー・イベントを やりなおす
}
