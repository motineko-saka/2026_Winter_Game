#pragma once
#include <string>

#include "SoundTable.h"

// BGM と効果音（SE）をまとめて鳴らすクラス
//
// 鳴らす音は SoundTable.cpp に、シーンごとのテーブルで書く。
// コードからは ID で呼ぶだけ：
//   AudioManager::GetInstance()->PlayBGM(SoundID::BGM_FIELD);	// 同じBGMが鳴っていれば何もしない（毎フレーム呼んでよい）
//   AudioManager::GetInstance()->PlaySE(SoundID::SE_DECIDE);
// LoadSceneSound で先に読み込んでおくと、鳴らした瞬間の読み込み待ちが無くなる。
// 読み込んでいない音を鳴らしたときは、その場で読み込んでから鳴らす。
// ファイルが無い音は、何も鳴らさずに進む（素材がそろっていなくても落ちない）。
//
// 音量（BGM / SE / マスター それぞれ 0〜100）は、ポーズメニューの「オプション」で変えられる。
// 保存は GameConfig（Data/Save/config.csv）が行う。
class AudioManager
{
public:
	static constexpr int VOLUME_MAX = 100;

	// シングルトン（生成・取得・削除）
	static void CreateInstance(void) { if (instance_ == nullptr) { instance_ = new AudioManager(); } }
	static AudioManager* GetInstance(void) { return instance_; }
	static void DeleteInstance(void) { if (instance_ != nullptr) { delete instance_; instance_ = nullptr; } }

private:
	// 静的インスタンス
	static AudioManager* instance_;

	AudioManager(void);		// コンストラクタ
	~AudioManager(void);	// デストラクタ

	// コピー・ムーブ操作を禁止
	AudioManager(const AudioManager&) = delete;
	AudioManager& operator=(const AudioManager&) = delete;
	AudioManager(AudioManager&&) = delete;
	AudioManager& operator=(AudioManager&&) = delete;

public:
	// 初期化
	void Init(void);

	// サウンド制御
	// 指定したシーンのサウンドテーブルを読み込む（読み込み済みの音はそのまま）
	void LoadSceneSound(LoadScene scene);

	// 指定したシーンのサウンドテーブルを削除する
	void DeleteSceneSound(LoadScene scene);

	// BGMを再生（同じBGMが鳴っていれば何もしない）
	//   fadeFrames … 今の 曲を この フレーム数で 小さくしてから 鳴らす（0 なら すぐ 切りかえる）
	void PlayBGM(SoundID id, int fadeFrames = 0);
	void StopBGM(int fadeFrames = 0);	// BGMを止める（fadeFrames … だんだん 小さくしてから 止める）
	void Update(void);				// BGMの フェードを すすめる（毎フレーム 1回。Application から 呼ぶ）
	static const int BGM_FADE = 30;	// 場面が かわる ときの フェードの 長さ（60で 1びょう）
	void PlaySE(SoundID id);		// SEを再生（同じSEは頭から鳴らし直す）
	void PlayCry(const std::string& path, bool faint = false);	// モンスターの 鳴き声（path は MonsterMaster.csv の 鳴き声パス。faint なら ひくい 声）
	static const int CRY_VOLUME = 90;	// 鳴き声の 音量（%）
	// ファイルを えらんで 効果音を 鳴らす（あるく 音・台本の @se など）。volume は %、pitch は 高さ（%。100 で そのまま）
	void PlaySeFile(const std::string& path, int volume, int pitch = 100);
	void PlayMoveSe(int moveId);	// 技の 音（Data/Sound/SE/Move/<技ID>.ogg。0 は わるあがき。Tools/make_se.py で 作る）
	static const int MOVE_SE_VOLUME = 95;	// 技の 音の 音量（%）

	// ゲーム全体の BGM と SE の つりあい（%）。オプションの 音量に さらに かける
	//   BGMを もっと 下げたい → BGM_MIX を 小さく ／ SEを もっと 上げたい → SE_MIX を 大きく
	static const int BGM_MIX = 75;
	static const int SE_MIX = 135;
	void LoopSE(SoundID id);		// SEをループ再生
	void StopSE(void);				// ループSEを止める
	void DeleteAll(void);			// 全てのサウンド削除

	// 今鳴らしているBGM（鳴らしていなければ SoundID::NONE）
	SoundID GetCurrentBgm(void) const { return currentBgm_; }

	// 音量設定（0～100）
	void SetBgmVolume(int volume);
	void SetSeVolume(int volume);
	void SetMasterVolume(int volume);

	int GetBgmVolume(void) const { return bgmVolume_; }
	int GetSeVolume(void) const { return seVolume_; }
	int GetMasterVolume(void) const { return masterVolume_; }

private:
	// ハンドルを取得（読み込んでいなければその場で読み込む。失敗なら -1）
	int GetHandle(SoundID id);

	// 音量を反映する（categoryVolume は BgmLevel か SeLevel）
	void ApplyVolume(SoundID id, int handle, int categoryVolume) const;

	// オプションの 音量 × つりあい（%。SE は 100 を こえる ことも ある）
	int BgmLevel(void) const { return bgmVolume_ * BGM_MIX / 100; }
	int SeLevel(void) const { return seVolume_ * SE_MIX / 100; }

	// currentBgm_ を 鳴らしはじめる
	void StartCurrentBgm(void);

	// 小さくしている とちゅうの 曲を すぐ 止める
	void CutFade(void);

	// 実音量（0～255）＝ 255 × 音ごと(%) × BGM/SE × マスター
	int RealVolume(int soundVolume, int categoryVolume) const;

	// 鳴っているBGM・ループSEに今の音量を反映する
	void RefreshPlayingVolume(void);

	std::unordered_map<SoundID, int> handles_;	// ハンドル管理用（-1 = 読み込み失敗。何度も読み込みを試さない）
	std::unordered_map<std::string, int> cries_;	// 鳴き声（パス → ハンドル。さいしょに 鳴らすときに 読み込む）
	std::unordered_map<std::string, int> fileSes_;	// PlaySeFile の 音（パス → ハンドル。さいしょに 鳴らすときに 読み込む）

	// 現在再生されているBGM
	SoundID currentBgm_;

	// だんだん 小さくしている 曲（無ければ NONE）。おわったら currentBgm_ を 鳴らす
	SoundID fadeBgm_ = SoundID::NONE;
	int fadeFrame_ = 0;
	int fadeTotal_ = 0;

	// 現在のループSE
	SoundID currentLoopSe_;

	int bgmVolume_;		// bgm音量
	int seVolume_;		// se音量
	int masterVolume_;	// master音量
};
