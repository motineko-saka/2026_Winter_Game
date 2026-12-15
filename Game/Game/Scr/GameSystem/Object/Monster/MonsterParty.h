#pragma once
#include <vector>
#include "MonsterData.h"

// 手持ちモンスターの管理クラス
// ・手持ち（最大6匹）の追加／削除／入れ替え
// ・マスターデータからの個体生成（Create）
// ・能力値の計算、全回復
class MonsterParty
{
public:

	static const int PARTY_MAX = 6;		// 手持ちの最大数
	static const int LEVEL_MAX = 100;	// レベルの上限
	static const int MOVE_NONE = 0;		// 技スロットが空のときのID（技IDは1から始めること）

	MonsterParty();
	~MonsterParty();

	void Init(void);	// 初期化（手持ちを空にする）
	void Release(void);	// 解放

public:

	// ---------- 手持ちの操作 ----------

	bool Add(const MonsterInstance& monster);	// 末尾に追加（満員ならfalse）
	bool Remove(int index);						// 指定の位置を削除（後ろは詰める）
	bool Swap(int a, int b);					// 2匹の位置を入れ替える

	// ---------- 取得 ----------

	int GetCount(void) const;					// 手持ちの数
	bool IsFull(void) const;					// 満員か
	MonsterInstance* Get(int index);			// 範囲外ならnullptr
	const MonsterInstance* Get(int index) const;
	bool HasAlive(void) const;					// 戦えるモンスターがいるか
	MonsterInstance* GetFirstAlive(void);		// 先頭の戦えるモンスター（いなければnullptr）

	// ---------- 回復 ----------

	void HealAll(const MonsterData& data);		// 手持ち全員を全回復

public:

	// ---------- 個体の生成・能力値（状態を持たないのでstatic） ----------

	// マスターデータから個体を作る（IDが存在しなければfalse）
	// 覚えている技は「そのレベルまでに習得する技のうち、最後の4つ」
	static bool Create(const MonsterData& data, int monsterId, int level, MonsterInstance& out);

	// 1匹を全回復（HP・状態異常・PP）
	static void Heal(const MonsterData& data, MonsterInstance& monster);

	// ---------- 個体値・努力値 ----------
	static const int IV_MAX = 31;			// 個体値の 上限（0～31）
	static const int EV_MAX = 252;			// 努力値の 上限（1つの 能力）
	static const int EV_TOTAL_MAX = 510;	// 努力値の 上限（6つの 合計）

	// ---------- せいかく ----------
	// 25しゅるい。番号 n で こうげき・ぼうぎょ・とくこう・とくぼう・すばやさ の
	// n/5 ばんめが 1.1ばい、n%5 ばんめが 0.9ばい（おなじ なら 補正なし）
	static const int NATURE_COUNT = 25;
	static const char* NatureName(int nature);				// せいかくの なまえ（-1 なら ""）
	static int NatureUpStat(int nature);					// あがる 能力（StatIndex。補正なしなら -1）
	static int NatureDownStat(int nature);					// さがる 能力（StatIndex。補正なしなら -1）
	static const char* StatShortName(int stat);			// 「こうげき」など

	// せいかく・とくせいの どちら を もつか を ランダムに きめる（生まれたとき）
	static void RollNature(MonsterInstance& monster);

	// 能力値の計算（ポケモンと おなじ 式。せいかくで 1.1ばい／0.9ばい）
	//   HP     ＝ (種族値×2 ＋ 個体値 ＋ 努力値÷4) × レベル ÷ 100 ＋ レベル ＋ 10
	//   それ以外 ＝ (種族値×2 ＋ 個体値 ＋ 努力値÷4) × レベル ÷ 100 ＋ 5
	static int CalcStat(const MonsterMasterData& master, const MonsterInstance& monster, int stat);
	static int CalcMaxHp(const MonsterMasterData& master, const MonsterInstance& monster) { return CalcStat(master, monster, STAT_HP); }
	static int CalcAttack(const MonsterMasterData& master, const MonsterInstance& monster) { return CalcStat(master, monster, STAT_ATK); }
	static int CalcDefense(const MonsterMasterData& master, const MonsterInstance& monster) { return CalcStat(master, monster, STAT_DEF); }
	static int CalcSpeed(const MonsterMasterData& master, const MonsterInstance& monster) { return CalcStat(master, monster, STAT_SPD); }
	static int CalcSpAttack(const MonsterMasterData& master, const MonsterInstance& monster) { return CalcStat(master, monster, STAT_SPATK); }
	static int CalcSpDefense(const MonsterMasterData& master, const MonsterInstance& monster) { return CalcStat(master, monster, STAT_SPDEF); }

	// 個体値を ランダムに きめる（0～31。モンスターが 生まれたとき）
	static void RollIvs(MonsterInstance& monster);

	// ---------- 性別・色違い・なつき度 ----------
	enum Gender { GENDER_MALE, GENDER_FEMALE, GENDER_NONE };
	static const int SHINY_ODDS = 1024;			// 色違いに なる かくりつ（1/この数）。ここを かえれば 出やすさが かわる
	static const int FRIENDSHIP_MAX = 255;
	static const int FRIENDSHIP_BASE = 70;		// つかまえた ときの なつき度
	static const int FRIENDSHIP_HATCH = 120;	// タマゴから かえった ときの なつき度
	static void RollGender(const MonsterMasterData& master, MonsterInstance& monster);	// 性別を きめる
	static void RollShiny(MonsterInstance& monster);									// 色違いかどうかを きめる
	static void AddFriendship(MonsterInstance& monster, int delta);
	static const char* GenderMark(const MonsterInstance& monster);	// "♂" "♀"（なければ ""）
	static std::string Label(const MonsterInstance& monster);		// 「なまえ♂」「なまえ♀★」（★は 色違い）。タマゴなら「タマゴ」
	static const char* FriendshipText(int friendship);				// なつきぐあいの ことば

	// 努力値を 足す（1つ 252・合計 510 まで）。最大HPが 上がったぶん、いまの HP も 上がる。実際に 足した 合計を 返す
	static int AddEvs(const MonsterData& data, MonsterInstance& monster, const std::array<int, STAT_COUNT>& gain);

	// 努力値の 合計
	static int GetEvTotal(const MonsterInstance& monster);

	// 個体の最大HP（マスターが見つからなければ0）
	static int GetMaxHp(const MonsterData& data, const MonsterInstance& monster);

public:

	// ---------- セーブ／ロード ----------

	// 手持ちをテキストファイルに保存する（保存先のフォルダは先に作っておくこと）
	bool Save(const std::string& path) const;

	// 手持ちをファイルから読み込む。
	// 失敗した場合（ファイルなし・壊れている等）はfalseを返し、今の手持ちは変更しない。
	bool Load(const std::string& path, const MonsterData& data);

	// 1匹分のセーブ用の1行（ボックスのセーブなど、他のクラスからも使う）
	static std::string ToSaveLine(const MonsterInstance& monster);
	static bool FromSaveLine(const std::string& line, const MonsterData& data, MonsterInstance& out);

private:

	std::vector<MonsterInstance> party_;	// 手持ち（先頭が先発）
};