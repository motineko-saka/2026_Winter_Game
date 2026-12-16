#pragma once
#include <string>
#include <vector>
#include <array>
#include <unordered_map>

// タイプ（相性表のインデックスとして使う）
enum class ElementType
{
	NONE = -1,   // タイプ2なしなど
	FIRE,     // 炎
	WATER,    // 水
	WIND,     // 風
	NORMAL,   // ノーマル
	JEWELRY,  // 宝石
	MACHINE,  // 機械
	SPIRIT,   // 霊
	LIGHT,	  // 光
	DARK,     // 闇
	DRAGON,   // 龍
	SOUND,    // 音
	ILLUSION, // 幻
	KARMA,    // 業
	ICE,      // 氷
	POISON,   // 毒
	SOIL,     // 土
	MARTIAL_COMBAT, // 武闘
	GOD,      // 神
	MAX
};

// タイプ相性表（攻撃側×防御側）
using TypeChart = std::array<std::array<float, static_cast<int>(ElementType::MAX)>,
	static_cast<int>(ElementType::MAX)>;

// 技の追加効果の種類
enum class MoveEffect
{
	NONE,
	POISON,         // 毒
	PARALYSIS,      // 麻痺
	ATK_UP,         // 攻撃ランク上昇
	DEF_DOWN,       // 防御ランク低下
	HEAL,           // 回復
	RECOIL,         // 反動
	SLEEP,          // 睡眠
	BURN,           // 火傷
	DREAM,          // 夢（ゆめうつつで自分を攻撃することがある）
	COLD,           // 風邪（くしゃみで動けないことがある・防御が下がる）
	ATK_DOWN,       // 攻撃ランク低下（相手）
	DEF_UP,         // 防御ランク上昇（自分）
	SPD_UP,         // 素早さランク上昇（自分）
	SPD_DOWN,       // 素早さランク低下（相手）
	SPATK_UP,       // 特攻ランク上昇（自分）
	SPATK_DOWN,     // 特攻ランク低下（相手）
	SPDEF_UP,       // 特防ランク上昇（自分）
	SPDEF_DOWN,     // 特防ランク低下（相手）
	// ---- バトルの ついか要素（MoveExtra.csv で もとの 技にも つけられる） ----
	FLINCH,         // ひるみ（さきに 当てたときだけ。相手は そのターン うごけない）
	MULTI_HIT,      // 2～5かい れんぞくで あたる（効果の数値が あれば その回数）
	DRAIN,          // あたえた ダメージの 効果の数値%（0なら50%）を かいふく
	HIGH_CRIT,      // きゅうしょに あたりやすい
	RECHARGE,       // つぎの ターンは はんどうで うごけない
	PROTECT,        // そのターン 相手の 技を うけない（つづけて つかうと しっぱい しやすい）
	BIND,           // 4～5ターン しめつけて、ターンの おわりに 最大HPの 1/8 の ダメージ
	WEATHER,        // 天気を かえる（効果の数値：1=ひざし 2=あめ 3=すなあらし 4=ゆき。5ターン）
	ATK_SPD_UP,     // こうげき と すばやさ が あがる
	ATK_DEF_UP,     // こうげき と ぼうぎょ が あがる
	SPATK_SPDEF_UP, // とくこう と とくぼう が あがる
	FAKE_OUT,       // 出てきた さいしょの ターンだけ つかえて、かならず ひるませる
	// ---- さらに ついか（命中・回避、ため技、みがわり、壁、設置技、一撃必殺） ----
	ACC_UP,         // めいちゅうが あがる（自分）
	ACC_DOWN,       // めいちゅうを さげる（相手）
	EVA_UP,         // かいひが あがる（自分）
	EVA_DOWN,       // かいひを さげる（相手）
	CHARGE,         // ため技：1ターンめに ためて 2ターンめに 出す（効果の数値：0=ためるだけ 1=そら 2=ちちゅう 3=すいちゅう 4=かげ。1～4は そのあいだ 技が あたらない）
	SUBSTITUTE,     // みがわり：HPの 1/4 を つかって みがわりを 出す
	REFLECT,        // 壁：味方が うける ぶつりわざの ダメージが 5ターン はんぶん
	LIGHT_SCREEN,   // 壁：味方が うける とくしゅわざの ダメージが 5ターン はんぶん
	BREAK_WALL,     // あいての 壁を こわしてから 当てる
	SPIKES,         // 設置技：出てきた あいてに ダメージ（3回まで かさねられる。ういている ものには きかない）
	TOXIC_SPIKES,   // 設置技：出てきた あいてを どくに する
	STONES,         // 設置技：出てきた あいてに ほうせきタイプの あいしょうで ダメージ
	CLEAR_HAZARD,   // 当てると 自分の 足もとの 設置技と しめつけを はらう
	OHKO,           // 一撃必殺：あたれば かならず たおす（レベルが 高い あいてには きかない）
	FRIENDSHIP,     // なつき度が 高いほど いりょくが あがる（最大 102）
};

// バトルの 天気
enum class Weather
{
	NONE,
	SUN,    // ひざしが つよい：ほのお 1.5ばい・みず 0.5ばい
	RAIN,   // あめ：みず 1.5ばい・ほのお 0.5ばい
	SAND,   // すなあらし：まいターン ダメージ（つち・ほうせき・きかい は へいき）。つち・ほうせき の とくぼう 1.5ばい
	SNOW,   // ゆき：まいターン ダメージ（こおり は へいき）。こおり の ぼうぎょ 1.5ばい
};

// とくせいの はたらき（Ability.csv の 3列目。いみは Tools/make_battle_ext.py の 上の ほう）
enum class AbilityEffect
{
	NONE,
	PINCH, TYPE_BOOST, ABSORB, IMMUNE, RESIST, INTIMIDATE, CONTACT_STATUS, STATUS_IMMUNE, GUTS,
	SPEED_BOOST, REGEN, STURDY, TECHNICIAN, ADAPTABILITY, SERENE, INNER_FOCUS, CRIT_UP,
	WEATHER_SET, WEATHER_SPEED, WEATHER_HEAL, CLEAR_BODY, MULTISCALE, RUN_AWAY, ACCURACY, MOXIE,
};

// 状態異常
enum class StatusAilment
{
	NONE,
	POISON,    // 毒
	SLEEP,     // 睡眠
	BURN,      // 火傷
	DREAM,     // 夢
	COLD,      // 風邪
	PARALYSIS, // 麻痺（セーブの数値がずれないよう末尾に追加）
};

// 経験値の成長曲線
enum class GrowthRate
{
	FAST,    // 早い
	MEDIUM,  // 普通
	SLOW,    // 遅い
};

// 技エフェクトの表示位置
enum class AnimPos
{
	TARGET,   // 技を受ける側
	USER,     // 技を使った側
	CENTER,   // 画面中央
};

// ---------- マスターデータ（変わらない定義） ----------

// 技
// 技の分類：物理は「攻撃・防御」、特殊は「特攻・特防」でダメージを計算する
enum class MoveCategory
{
	PHYSICAL,	// 物理
	SPECIAL,	// 特殊
	STATUS,		// 変化（ダメージなし）
};

struct MoveData
{
	int id;              // 技のID
	std::string name;    // 技名
	ElementType type;    // タイプ
	int power;           // 0なら変化技として扱う
	int accuracy;        // 命中率（%）
	int pp;              // 最大PP
	int priority;        // 優先度（先制技は+1など）
	MoveEffect effect;   // 追加効果
	int effectValue;     // 効果の数値（上昇段階、回復量など）
	int effectChance;    // 効果発動確率（%）
	std::string description; // 説明
	MoveCategory category = MoveCategory::PHYSICAL;	// 物理／特殊／変化
	int animId = 0;      // 技エフェクトのID（自分が使うとき。0ならエフェクトなし）
	int enemyAnimId = 0; // 相手が使うときのエフェクトID（0なら animId と同じ）
};

// 技エフェクト（1枚のスプライトシートをコマ送りで再生する）
struct MoveAnimData
{
	int id = 0;
	std::string imagePath;   // スプライトシートのパス
	int frameW = 0;          // 1コマの幅
	int frameH = 0;          // 1コマの高さ
	int frameCount = 1;      // コマ数
	int columns = 0;         // シートの横のコマ数
	int frameTime = 3;       // 1コマを見せるフレーム数
	int scalePercent = 100;  // 拡大率(%)
	int loops = 1;           // 繰り返し回数
	bool additive = false;   // 加算合成で描くか
	AnimPos pos = AnimPos::TARGET;	// 表示位置
};

// レベルアップで覚える技
struct LearnEntry
{
	int level;           // 覚えるレベル
	int moveId;          // MoveDataのid
};

// 進化条件
struct Evolution
{
	int toId;            // 進化先の図鑑番号
	int level;           // 必要レベル（0なら不要）
	int itemId;          // 必要アイテム（0なら不要）
	int friendship = 0;  // 必要な なつき度（0なら不要。レベルアップの ときに しらべる）
	bool trade = false;  // こうかんで 進化する
};

// モンスター（種族の設計図）
// 能力の 番号（個体値・努力値・倒したときに もらえる 努力値 の 並び）
enum StatIndex
{
	STAT_HP,		// HP
	STAT_ATK,		// こうげき
	STAT_DEF,		// ぼうぎょ
	STAT_SPATK,		// とくこう
	STAT_SPDEF,		// とくぼう
	STAT_SPD,		// すばやさ
	STAT_COUNT,
};

struct MonsterMasterData
{
	int id;             // 図鑑番号
	std::string name;   // 名前
	ElementType type1;  // タイプ1
	ElementType type2;  // タイプ2（NONEなら1タイプ）

	// 種族値
	int baseHp;         // HP
	int baseAttack;     // 攻撃
	int baseDefense;    // 防御
	int baseSpeed;      // 素早さ
	int baseSpAttack;   // 特攻（特殊技のダメージに使う）
	int baseSpDefense;  // 特防（特殊技のダメージを減らす）

	// 成長・捕獲
	GrowthRate growthRate; // 成長率
	int baseExp;         // 倒したときの基礎経験値
	int catchRate;       // 捕獲率
	std::array<int, STAT_COUNT> evYield{};	// 倒したときに もらえる 努力値（StatIndex の順）

	// 習得・進化
	std::vector<LearnEntry> learnset;     // レベルアップで覚える技のリスト
	std::vector<Evolution> evolutions;    // 進化のリスト

	// リソース（パスのみ。ロードは別クラスで）
	std::string iconPath;    // アイコン画像のパス
	std::string frontPath;   // 正面画像のパス
	std::string backPath;    // 背面画像のパス
	std::string crySoundPath; // 鳴き声のパス

	// 図鑑用
	std::string description; // 説明

	// とくせいの こうほ（MonsterAbility.csv。1つか 2つ。個体ごとに どちらかを もつ）
	std::vector<int> abilities;

	// 性別・タマゴ（MonsterBreed.csv）
	int malePercent = 50;					// オスの わりあい（%）。-1 なら 性別なし
	std::vector<std::string> eggGroups;		// タマゴグループ（おなじ ものが 1つでも あれば タマゴが できる。空なら できない）
	int hatchSteps = 2000;					// タマゴが かえるまでの 歩数
	std::vector<int> eggMoves;				// 親から うけつぐ わざ（タマゴわざ）
};

// とくせい（Ability.csv）
struct AbilityData
{
	int id = 0;
	std::string name;
	AbilityEffect effect = AbilityEffect::NONE;
	ElementType type = ElementType::NONE;			// 対象の タイプ（PINCH・ABSORB など）
	StatusAilment ailment = StatusAilment::NONE;	// 対象の じょうたいいじょう（CONTACT_STATUS・STATUS_IMMUNE）
	Weather weather = Weather::NONE;				// 対象の 天気（WEATHER_SET など）
	int value = 0;									// 数値（かくりつ・ばいりつ など）
	std::string description;
};

// ---------- 個体データ（手持ち1匹分・セーブ対象） ----------

struct MoveSlot
{
	int moveId;          // 技のID
	int currentPp;       // 現在のPP
};

struct MonsterInstance
{
	int monsterId;       // MonsterMasterDataのid
	std::string nickname; // ニックネーム
	int level;           // レベル
	int exp;             // 経験値
	int currentHp;       // 現在のHP
	StatusAilment ailment; // 状態異常
	std::array<MoveSlot, 4> moves; // 技のスロット
	int ballId = 12;     // つかまえた 宝珠のID（出す ときの 演出に つかう。12=こはくの宝珠）
	int heldItemId = 0;  // 持たせているアイテムのID（0なら何も持っていない）
	int nature = -1;     // せいかく（0～24。-1 は まだ きまっていない＝補正なし）
	int abilitySlot = 0; // とくせいの どちら を もつか（0 か 1）
	std::array<int, STAT_COUNT> iv{};	// 個体値（0～31。生まれつき。StatIndex の順）
	std::array<int, STAT_COUNT> ev{};	// 努力値（0～252。合計 510 まで。倒した モンスターで ふえる）
	int gender = -1;         // 性別（0=オス 1=メス 2=なし。-1 は まだ きまっていない）
	bool shiny = false;      // 色違い
	int friendship = 70;     // なつき度（0～255）
	int eggSteps = 0;        // タマゴの のこり歩数（0 なら タマゴでは ない）。タマゴの あいだ HPは 0（たたかえない）

	bool IsEgg(void) const { return eggSteps > 0; }
};

class MonsterData
{

public:

	MonsterData();
	~MonsterData();

public:

	void Init(void);	// 初期化
	void Load(void);	// 読み込み
	void LoadEnd(void);	// 読み込み後の処理
	void Update(void);	// 更新
	void Draw(void);	// 描画
	void Release(void);	// 解放

public:

	// タイプ相性表をCSVから読み込む関数
	bool LoadTypeChart(const std::string& path);

	// タイプ相性を取得する関数（atk:攻撃側、def1:防御側タイプ1、def2:防御側タイプ2）
	float GetTypeEffectiveness(ElementType atk, ElementType def1, ElementType def2) const;

	// 技のマスターデータをCSVから読み込む関数
	bool LoadMoves(const std::string& path);

	// モンスターのマスターデータをCSVから読み込む関数
	bool LoadMonsters(const std::string& path);

	// レベルアップで覚える技のデータをCSVから読み込む関数
	bool LoadLearnset(const std::string& path);

	// 進化条件のデータをCSVから読み込む関数
	bool LoadEvolution(const std::string& path);

	// 性別・タマゴの データ（MonsterBreed.csv。LoadMonsters の あと）
	bool LoadBreed(const std::string& path);

	// その 個体を 描くときの 画像（タマゴなら タマゴの 絵、色違いなら 名前の うしろに _shiny の ついた 絵。なければ もとの 絵）
	static std::string PictureOf(const std::string& path, const MonsterInstance& mon);
	static bool ParseElement(const std::string& name, ElementType& out);	// 「FIRE」など → タイプ（ちがえば false）
	static constexpr const char* EGG_IMAGE = "Data/Image/Monster/egg.png";

	// 技エフェクトのデータをCSVから読み込む関数
	bool LoadMoveAnims(const std::string& path);

	// 技のマスターデータを取得する関数
	const MoveData* GetMove(int id) const;

	// モンスターのマスターデータを取得する関数
	const MonsterMasterData* GetMonster(int id) const;

	// 読み込めたモンスターの図鑑番号を小さい順に返す（図鑑用）
	std::vector<int> GetMonsterIds(void) const;

	// 読み込めた技のIDを小さい順に返す（デバッグの「モンスター へんしゅう」用）
	std::vector<int> GetMoveIds(void) const;

	// 技エフェクトのデータを取得する関数
	const MoveAnimData* GetMoveAnim(int id) const;

	// ---------- バトルの ついか要素 ----------
	bool LoadAbilities(const std::string& path);			// Ability.csv
	bool LoadMonsterAbilities(const std::string& path);		// MonsterAbility.csv（LoadMonsters の あと）
	bool LoadMoveExtras(const std::string& path);			// MoveExtra.csv（LoadMoves の あと。追加効果を うわがき）
	const AbilityData* GetAbility(int id) const;
	const AbilityData* GetAbilityOf(const MonsterInstance& mon) const;	// その 個体の とくせい（なければ nullptr）

private:

	TypeChart typeChart_;   // [攻撃側][防御側]

	// マスターデータのコンテナ（IDをキーにして高速検索）
	std::unordered_map<int, MonsterMasterData> monsters_;
	std::unordered_map<int, MoveData> moves_;
	std::unordered_map<int, MoveAnimData> moveAnims_;
	std::unordered_map<int, AbilityData> abilities_;
};

