#pragma once
#include <map>
#include <string>

// BGM と効果音（SE）をまとめて鳴らすクラス
//
// 鳴らす音は Data/CSVData/Sound.csv に「キー,ファイル,音量(%),ループ(0/1)」で書く。
// コードからはキーで呼ぶだけ：
//   SoundManager::GetInstance().PlayBgm("field");   // 同じBGMが鳴っていれば何もしない（毎フレーム呼んでよい）
//   SoundManager::GetInstance().PlaySe("decide");
// ファイルが無いキーは、何も鳴らさずに進む（素材がそろっていなくても落ちない）。
//
// 音量（BGM / SE それぞれ 0〜100）はポーズメニューの「オプション」で変えられ、
// Data/Save/config.csv に保存される。
class SoundManager
{
public:

	static SoundManager& GetInstance(void);

	void Load(void);			// Sound.csv と config.csv を読み込む（起動時に1回）
	void Release(void);			// 読み込んだ音をすべて解放する

	// ---------- BGM ----------
	void PlayBgm(const std::string& key);		// 同じキーが鳴っていれば何もしない
	void StopBgm(void);
	bool HasSound(const std::string& key) const;	// Sound.csv にキーがあるか
	const std::string& GetCurrentBgm(void) const { return bgmKey_; }

	// ---------- 効果音 ----------
	void PlaySe(const std::string& key);

	// ---------- 音量（0〜100） ----------
	int GetBgmVolume(void) const { return bgmVolume_; }
	int GetSeVolume(void) const { return seVolume_; }
	void SetBgmVolume(int volume);
	void SetSeVolume(int volume);
	bool SaveConfig(void) const;	// Data/Save/config.csv に保存する

private:

	SoundManager(void) = default;
	~SoundManager(void) = default;
	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;

	struct Entry
	{
		std::string path;
		int volume = 100;	// このファイルだけの音量（%）
		bool loop = true;	// BGMをループするか（SEは無視）
		int handle = -2;	// -2 = まだ読み込んでいない / -1 = 読み込み失敗
	};

	int GetHandle(Entry& e);					// 必要なら読み込んでハンドルを返す（失敗なら -1）
	void ApplyVolume(const Entry& e, bool isBgm);	// 音量を反映する
	void LoadConfig(void);

	std::map<std::string, Entry> table_;
	std::string bgmKey_;			// 今鳴らしているBGMのキー（鳴らしていなければ空）
	int bgmVolume_ = 70;
	int seVolume_ = 80;
	bool loaded_ = false;
};
