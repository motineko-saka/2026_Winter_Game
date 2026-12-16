#include "AudioManager.h"

#include <DxLib.h>
#include <algorithm>

AudioManager* AudioManager::instance_ = nullptr;

namespace
{
	// 0 ～ max に収める
	int Clamp(int v, int max)
	{
		return std::max(0, std::min(max, v));
	}

	// 音量の初期値（config.csv が無いとき）
	const int DEFAULT_BGM_VOLUME = 70;
	const int DEFAULT_SE_VOLUME = 80;
}

AudioManager::AudioManager(void)
{
	currentBgm_ = SoundID::NONE;
	currentLoopSe_ = SoundID::NONE;
	bgmVolume_ = DEFAULT_BGM_VOLUME;
	seVolume_ = DEFAULT_SE_VOLUME;
	masterVolume_ = VOLUME_MAX;
}

AudioManager::~AudioManager(void)
{
	// 念のため削除関数
	DeleteAll();
}

void AudioManager::Init(void)
{
	// 現在再生されているBGM
	currentBgm_ = SoundID::NONE;
	currentLoopSe_ = SoundID::NONE;

	bgmVolume_ = DEFAULT_BGM_VOLUME;	// bgm音量
	seVolume_ = DEFAULT_SE_VOLUME;		// se音量
	masterVolume_ = VOLUME_MAX;			// master音量
}

void AudioManager::LoadSceneSound(LoadScene scene)
{
	// シーンで読み込みたいテーブルを取得
	const SoundTableMap* table = SoundTable::GetTable(scene);

	// 存在しないテーブルを選んでいたら処理しない
	if (table == nullptr) return;

	// 指定したテーブルのサウンドを全て読み込む
	for (const auto& pair : *table)
	{
		// 読み込み済み（失敗済みも含む）なら二重に読み込まない
		if (handles_.count(pair.first) > 0) continue;

		// サウンドを読み込む（失敗したら -1）
		handles_[pair.first] = LoadSoundMem(pair.second.path.c_str());
	}
}

void AudioManager::DeleteSceneSound(LoadScene scene)
{
	// シーンで削除したいテーブルを取得
	const SoundTableMap* table = SoundTable::GetTable(scene);

	// 存在しないテーブルを選んでいたら処理しない
	if (table == nullptr) return;

	// 指定したテーブルのサウンドを削除する
	for (const auto& pair : *table)
	{
		const SoundID id = pair.first;

		// IDからサウンドハンドルを抽出
		auto it = handles_.find(id);

		// サウンドが読み込まれているか？
		if (it == handles_.end()) continue;

		// 削除する（読み込み失敗の -1 は消すものが無い）
		if (it->second >= 0)
		{
			DeleteSoundMem(it->second);
		}

		// 配列からも削除
		handles_.erase(it);

		// 鳴らしていた音なら、鳴っていない状態にする
		if (currentBgm_ == id) currentBgm_ = SoundID::NONE;
		if (fadeBgm_ == id) fadeBgm_ = SoundID::NONE;
		if (currentLoopSe_ == id) currentLoopSe_ = SoundID::NONE;
	}
}

void AudioManager::PlayBGM(SoundID id, int fadeFrames)
{
	const SoundData* data = SoundTable::Find(id);

	// 現在のBGMが同じならスキップ
	if (currentBgm_ == id)
	{
		// 前の 曲が 小さくなるのを まっている（もう すぐ 鳴る）
		if (fadeBgm_ != SoundID::NONE && fadeFrames > 0)
			return;

		const int handle = GetHandle(id);

		// 素材が無い・鳴っている・ループしないBGMが鳴り終わった（鳴らし直さない）
		if (handle < 0 || CheckSoundMem(handle) == 1 || (data != nullptr && !data->loop))
			return;
	}

	if (fadeFrames > 0)
	{
		// 小さくしている とちゅうの 曲に もどる：音量を もどして そのまま つづける
		if (fadeBgm_ == id)
		{
			fadeBgm_ = SoundID::NONE;
			currentBgm_ = id;
			ApplyVolume(id, GetHandle(id), BgmLevel());
			return;
		}

		// 今の 曲を だんだん 小さくする（おわったら Update が つぎの 曲を 鳴らす）
		StopBGM(fadeFrames);
		if (fadeBgm_ != SoundID::NONE)
		{
			currentBgm_ = id;
			return;
		}
	}

	// 別のBGMが再生中なら停止
	StopBGM();

	// BGMを更新（素材が無くても「このBGMの番」として覚えておく：毎フレーム読み込みを試さない）
	currentBgm_ = id;
	StartCurrentBgm();
}

void AudioManager::StartCurrentBgm(void)
{
	const SoundID id = currentBgm_;
	const SoundData* data = SoundTable::Find(id);

	// サウンドハンドルを取得（素材が無ければ無音のまま）
	const int handle = GetHandle(id);
	if (handle < 0) return;

	// 音量を変更
	ApplyVolume(id, handle, BgmLevel());

	// ループするBGMはループ再生
	const bool loop = (data == nullptr) || data->loop;
	PlaySoundMem(handle, loop ? DX_PLAYTYPE_LOOP : DX_PLAYTYPE_BACK, true);
}

void AudioManager::Update(void)
{
	if (fadeBgm_ == SoundID::NONE)
		return;

	fadeFrame_++;
	if (fadeFrame_ < fadeTotal_)
	{
		auto it = handles_.find(fadeBgm_);
		if (it != handles_.end())
			ApplyVolume(fadeBgm_, it->second, BgmLevel() * (fadeTotal_ - fadeFrame_) / fadeTotal_);
		return;
	}

	// 小さくなりきった：止めて、まっていた 曲を 鳴らす
	CutFade();
	if (currentBgm_ != SoundID::NONE)
		StartCurrentBgm();
}

void AudioManager::CutFade(void)
{
	if (fadeBgm_ == SoundID::NONE)
		return;
	auto it = handles_.find(fadeBgm_);
	if (it != handles_.end() && it->second >= 0)
		StopSoundMem(it->second);
	fadeBgm_ = SoundID::NONE;
}

void AudioManager::StopBGM(int fadeFrames)
{
	if (fadeFrames > 0)
	{
		// もう 小さくしている とちゅう：つぎに 鳴らす 曲だけ とりけす
		if (fadeBgm_ != SoundID::NONE)
		{
			currentBgm_ = SoundID::NONE;
			return;
		}
		auto now = handles_.find(currentBgm_);
		if (currentBgm_ != SoundID::NONE && now != handles_.end() && now->second >= 0 && CheckSoundMem(now->second) == 1)
		{
			fadeBgm_ = currentBgm_;
			fadeFrame_ = 0;
			fadeTotal_ = fadeFrames;
			currentBgm_ = SoundID::NONE;
			return;
		}
	}
	CutFade();

	// 何も再生されていないなら何もしない
	if (currentBgm_ == SoundID::NONE)
		return;

	// IDからサウンドハンドルを抽出
	auto it = handles_.find(currentBgm_);

	// サウンドが読み込まれているか？
	if (it != handles_.end() && it->second >= 0)
		// 読み込まれているのでサウンドを止める
		StopSoundMem(it->second);

	// 現在のBGMを再生していない状態に更新
	currentBgm_ = SoundID::NONE;
}

void AudioManager::PlaySE(SoundID id)
{
	// サウンドハンドルを取得
	const int handle = GetHandle(id);

	// 素材が無いので終了
	if (handle < 0)
		return;

	// 音量を変更
	ApplyVolume(id, handle, SeLevel());

	// 同じSEは頭から鳴らし直す
	PlaySoundMem(handle, DX_PLAYTYPE_BACK, true);
}

void AudioManager::PlayCry(const std::string& path, bool faint)
{
	if (path.empty())
		return;

	auto it = cries_.find(path);
	if (it == cries_.end())
	{
		// 読み込みすぎない ように、たまったら いちど 消す
		if (cries_.size() >= 24)
		{
			for (const auto& pair : cries_)
			{
				if (pair.second >= 0)
					DeleteSoundMem(pair.second);
			}
			cries_.clear();
		}
		it = cries_.emplace(path, LoadSoundMem(path.c_str())).first;	// 失敗(-1)も おぼえておく
	}
	const int handle = it->second;
	if (handle < 0)
		return;

	ChangeVolumeSoundMem(RealVolume(CRY_VOLUME, SeLevel()), handle);

	// たおれた ときは ひくく ゆっくり（22050Hz の 音を 7わりの はやさで 鳴らす）
	if (faint)
		SetFrequencySoundMem(22050 * 7 / 10, handle);
	else
		ResetFrequencySoundMem(handle);
	PlaySoundMem(handle, DX_PLAYTYPE_BACK, true);
}

void AudioManager::PlayMoveSe(int moveId)
{
	PlaySeFile("Data/Sound/SE/Move/" + std::to_string(moveId) + ".ogg", MOVE_SE_VOLUME);
}

void AudioManager::PlaySeFile(const std::string& path, int volume, int pitch)
{
	auto it = fileSes_.find(path);
	if (it == fileSes_.end())
	{
		// 読み込みすぎない ように、たまったら 鳴りおわった ものを 消す
		if (fileSes_.size() >= 64)
		{
			for (auto i = fileSes_.begin(); i != fileSes_.end();)
			{
				if (i->second >= 0 && CheckSoundMem(i->second) == 1)
				{
					++i;
					continue;
				}
				if (i->second >= 0)
					DeleteSoundMem(i->second);
				i = fileSes_.erase(i);
			}
		}
		it = fileSes_.emplace(path, LoadSoundMem(path.c_str())).first;	// 失敗(-1)も おぼえておく
	}
	if (it->second < 0)
		return;

	ChangeVolumeSoundMem(RealVolume(volume, SeLevel()), it->second);
	ResetFrequencySoundMem(it->second);
	if (pitch != 100)
		SetFrequencySoundMem(GetFrequencySoundMem(it->second) * pitch / 100, it->second);
	PlaySoundMem(it->second, DX_PLAYTYPE_BACK, true);
}

void AudioManager::LoopSE(SoundID id)
{
	// サウンドハンドルを取得
	const int handle = GetHandle(id);

	// 素材が無いので終了
	if (handle < 0)
		return;

	// 同じループSEが既に再生中ならスキップ
	if (currentLoopSe_ == id && CheckSoundMem(handle) == 1)
		return;

	// 既に別のループSEが再生中なら止める
	StopSE();

	// ループSEを更新
	currentLoopSe_ = id;

	// 音量を変更（SE用）
	ApplyVolume(id, handle, SeLevel());

	// ループ再生
	PlaySoundMem(handle, DX_PLAYTYPE_LOOP, true);
}

void AudioManager::StopSE(void)
{
	// 何も再生されていないなら何もしない
	if (currentLoopSe_ == SoundID::NONE)
		return;

	// IDからサウンドハンドルを抽出
	auto it = handles_.find(currentLoopSe_);

	// サウンドが読み込まれているか？
	if (it != handles_.end() && it->second >= 0)
		// 読み込まれているのでサウンドを止める
		StopSoundMem(it->second);

	// 現在のループSEを再生していない状態に更新
	currentLoopSe_ = SoundID::NONE;
}

void AudioManager::DeleteAll(void)
{
	// 全てのサウンドを削除
	for (const auto& pair : handles_)
	{
		// 読み込み失敗（-1）は消すものが無い
		if (pair.second >= 0)
		{
			DeleteSoundMem(pair.second);
		}
	}

	// 配列をクリア
	handles_.clear();

	// 鳴き声
	for (const auto& pair : cries_)
	{
		if (pair.second >= 0)
		{
			DeleteSoundMem(pair.second);
		}
	}
	cries_.clear();

	// 技・あるく 音など
	for (const auto& pair : fileSes_)
	{
		if (pair.second >= 0)
		{
			DeleteSoundMem(pair.second);
		}
	}
	fileSes_.clear();

	currentBgm_ = SoundID::NONE;
	fadeBgm_ = SoundID::NONE;
	currentLoopSe_ = SoundID::NONE;
}

void AudioManager::SetBgmVolume(int volume)
{
	// 0 ～ 100 までに収める
	bgmVolume_ = Clamp(volume, VOLUME_MAX);

	// 鳴っているBGMにもすぐ反映する
	RefreshPlayingVolume();
}

void AudioManager::SetSeVolume(int volume)
{
	// 0 ～ 100 までに収める
	seVolume_ = Clamp(volume, VOLUME_MAX);

	// 鳴っているループSEにもすぐ反映する
	RefreshPlayingVolume();
}

void AudioManager::SetMasterVolume(int volume)
{
	// 0 ～ 100 までに収める
	masterVolume_ = Clamp(volume, VOLUME_MAX);

	// 鳴っているBGM・ループSEにもすぐ反映する
	RefreshPlayingVolume();
}

int AudioManager::GetHandle(SoundID id)
{
	// 読み込み済み（失敗済みも含む）ならそれを返す
	auto it = handles_.find(id);
	if (it != handles_.end())
		return it->second;

	// テーブルに無い ID
	const SoundData* data = SoundTable::Find(id);
	if (data == nullptr)
		return -1;

	// その場で読み込む（失敗したら -1 を覚えておき、以後は読み込みを試さない）
	const int handle = LoadSoundMem(data->path.c_str());
	handles_[id] = handle;
	return handle;
}

int AudioManager::RealVolume(int soundVolume, int categoryVolume) const
{
	return Clamp(255 * Clamp(soundVolume, 100) * categoryVolume / 100 * masterVolume_ / (VOLUME_MAX * VOLUME_MAX), 255);
}

void AudioManager::ApplyVolume(SoundID id, int handle, int categoryVolume) const
{
	if (handle < 0)
		return;

	// この音だけの音量（%）
	const SoundData* data = SoundTable::Find(id);
	const int soundVolume = (data != nullptr) ? Clamp(data->volume, 100) : 100;

	// 音量を変更
	ChangeVolumeSoundMem(RealVolume(soundVolume, categoryVolume), handle);
}

void AudioManager::RefreshPlayingVolume(void)
{
	// 再生中のBGM
	if (currentBgm_ != SoundID::NONE)
	{
		auto it = handles_.find(currentBgm_);
		if (it != handles_.end())
			ApplyVolume(currentBgm_, it->second, BgmLevel());
	}

	// 再生中のループSE
	if (currentLoopSe_ != SoundID::NONE)
	{
		auto it = handles_.find(currentLoopSe_);
		if (it != handles_.end())
			ApplyVolume(currentLoopSe_, it->second, SeLevel());
	}
}
