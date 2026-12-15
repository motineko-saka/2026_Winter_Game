# どうぐの 一覧・アイコン・ショップの 品ぞろえ（ここが 正本）
#   python Tools/item_catalog.py      （Game フォルダで 実行。make_region_maps.py の さいごにも 自動で 呼ばれる）
#   → Data/CSVData/Item.csv・Data/CSVData/Shop.csv・Data/Image/Item/<ID>.png を 書く
#     Event.csv の ショップ（@shop:）は 町ごとの 品ぞろえに かえる
#
#   リュウシ地方の どうぐ：ボール → ○○の宝珠（オーブ）／ 回復 → やくそう・しずく／ 能力アップ → おふだ／ 技を おぼえる → まきもの
#   ・まきもの（分類 SCROLL・効果 TEACH_MOVE・効果値＝技ID）は フィールドで つかう。なんどでも つかえる（へらない）
#     おぼえられるのは「技の タイプが モンスターの タイプと おなじ」「ノーマル タイプの 技」「レベルで おぼえる 技」のとき
import math, os, sys
from PIL import Image, ImageDraw

ITEM_CSV = 'Data/CSVData/Item.csv'
SHOP_CSV = 'Data/CSVData/Shop.csv'
ICON_DIR = 'Data/Image/Item/'
MOVE_CSV = 'Data/CSVData/Move.csv'

# (ID, 名前, 分類, 効果, 効果値, 状態異常, 買値, バトル, フィールド, へる, アイコンの 形, 説明)
ITEMS = [
    # ---- やくそう・しずく（回復） ----
    (1, 'やくそう', 'MEDICINE', 'HEAL_HP', 20, '', 300, 1, 1, 1, ('herb', (96, 180, 80)), 'のはらの やくそう。HPを 20 かいふくする'),
    (2, 'じょうやくそう', 'MEDICINE', 'HEAL_HP', 50, '', 700, 1, 1, 1, ('herb', (60, 160, 150)), 'よく きく やくそう。HPを 50 かいふくする'),
    (3, 'せんねんやくそう', 'MEDICINE', 'HEAL_HP', 200, '', 1500, 1, 1, 1, ('herb', (220, 190, 70)), '1000ねん いきた やくそう。HPを 200 かいふく'),
    (4, 'りゅうのしずく', 'MEDICINE', 'HEAL_HP', 9999, '', 2500, 1, 1, 1, ('drop', (110, 170, 250)), '竜の なみだ と いわれる しずく。HPが ぜんかい'),
    (5, 'げどくそう', 'MEDICINE', 'CURE_STATUS', 0, 'POISON', 200, 1, 1, 1, ('herb', (170, 110, 200)), 'どくを けす にがい くさ'),
    (6, 'めざめのハーブ', 'MEDICINE', 'CURE_STATUS', 0, 'SLEEP', 200, 1, 1, 1, ('herb', (230, 140, 60)), 'つんとした かおりで ねむりから さめる'),
    (7, 'ひやしぐさ', 'MEDICINE', 'CURE_STATUS', 0, 'BURN', 200, 1, 1, 1, ('herb', (120, 200, 240)), 'ひんやりした くさ。やけどを なおす'),
    (8, 'ばんのうやくそう', 'MEDICINE', 'CURE_STATUS', 0, '', 600, 1, 1, 1, ('herb', (240, 120, 160)), 'どんな じょうたいいじょうも なおす やくそう'),
    (9, 'いのちのめぶき', 'MEDICINE', 'REVIVE', 50, '', 1500, 1, 1, 1, ('sprout', (120, 210, 90)), 'ひんしから HPの はんぶんで ふっかつ'),
    (10, 'よみがえりのはな', 'MEDICINE', 'REVIVE', 100, '', 3000, 1, 1, 1, ('flower', (250, 120, 150)), 'ひんしから HP まんたんで ふっかつ'),
    (11, 'わざのおこう', 'MEDICINE', 'RESTORE_PP', 10, '', 1500, 1, 1, 1, ('incense', (200, 150, 230)), 'かおりで わざの PPが 10 もどる'),
    (18, 'しびれとりのは', 'MEDICINE', 'CURE_STATUS', 0, 'PARALYSIS', 200, 1, 1, 1, ('herb', (240, 220, 80)), 'しびれを とる はっぱ'),
    (19, 'うつつのみ', 'MEDICINE', 'CURE_STATUS', 0, 'DREAM', 200, 1, 1, 1, ('nut', (190, 120, 220)), 'かじると ゆめから うつつに もどる きのみ'),
    (20, 'しょうがゆ', 'MEDICINE', 'CURE_STATUS', 0, 'COLD', 200, 1, 1, 1, ('cup', (230, 170, 80)), 'あったかい しょうがの のみもの。かぜを なおす'),
    (31, 'マカロン', 'MEDICINE', 'HEAL_HP', 80, '', 1000, 1, 1, 1, ('macaron', (250, 160, 190)), 'まりあの だいこうぶつ。HPを 80 かいふく'),
    (32, 'おんせんたまご', 'MEDICINE', 'HEAL_HP', 120, '', 1200, 1, 1, 1, ('egg', (250, 240, 220)), 'イヨカゼ めいぶつ。HPを 120 かいふく'),
    (33, 'しんぴのこうすい', 'MEDICINE', 'RESTORE_PP', 999, '', 0, 1, 1, 1, ('bottle', (240, 120, 200)), 'すべての わざの PPが ぜんぶ もどる'),
    # ---- 宝珠（ほかく） ----
    (12, 'こはくの宝珠', 'BALL', 'CATCH', 100, '', 200, 1, 0, 1, ('orb', (236, 150, 50)), 'モンスターを つかまえる こはくいろの 宝珠'),
    (13, 'るりの宝珠', 'BALL', 'CATCH', 150, '', 600, 1, 0, 1, ('orb', (60, 100, 220)), 'こはくより つかまえやすい るりいろの 宝珠'),
    (30, 'つきあかりの宝珠', 'BALL', 'CATCH', 175, '', 900, 1, 0, 1, ('orb', (220, 220, 250)), 'つきの ひかりを とじこめた 宝珠'),
    (14, 'こうぎょくの宝珠', 'BALL', 'CATCH', 200, '', 1200, 1, 0, 1, ('orb', (220, 40, 70)), 'とても つかまえやすい しんくの 宝珠'),
    (29, 'こくようの宝珠', 'BALL', 'CATCH', 255, '', 0, 1, 0, 1, ('orb', (40, 30, 56)), 'かならず つかまえられる という くろい 宝珠'),
    # ---- おふだ（戦闘中の 能力アップ） ----
    (15, 'ちからのおふだ', 'BATTLE', 'ATK_UP', 1, '', 500, 1, 0, 1, ('ofuda', (220, 60, 50)), 'たたかいの あいだ こうげきが あがる'),
    (16, 'まもりのおふだ', 'BATTLE', 'DEF_UP', 1, '', 500, 1, 0, 1, ('ofuda', (60, 110, 220)), 'たたかいの あいだ ぼうぎょが あがる'),
    # ---- 進化 ----
    (17, 'めざめのいし', 'EVOLUTION', 'EVOLVE', 0, '', 2100, 0, 1, 1, ('gem', (120, 230, 200)), 'ふしぎな ちからを ひめた いし'),
    (42, 'たいようのいし', 'EVOLUTION', 'EVOLVE', 0, '', 2100, 0, 1, 1, ('gem', (250, 170, 60)), 'おひさまの ように あたたかい いし。進化する モンスターが いる'),
    (43, 'つきのいし', 'EVOLUTION', 'EVOLVE', 0, '', 2100, 0, 1, 1, ('gem', (150, 160, 240)), 'つきの ひかりを ためた いし。進化する モンスターが いる'),
    # ---- まよけの おふだ（効果値＝歩数。先頭の 子より よわい 野生が 出なくなる） ----
    (44, 'まよけのおふだ', 'BATTLE', 'REPEL', 100, '', 350, 0, 1, 1, ('ofuda', (90, 160, 90)), '100ぽの あいだ よわい 野生の モンスターが よってこない'),
    (45, 'じょうまよけのおふだ', 'BATTLE', 'REPEL', 200, '', 600, 0, 1, 1, ('ofuda', (60, 170, 190)), '200ぽの あいだ よわい 野生の モンスターが よってこない'),
    (46, 'ごくまよけのおふだ', 'BATTLE', 'REPEL', 250, '', 750, 0, 1, 1, ('ofuda', (210, 170, 60)), '250ぽの あいだ よわい 野生の モンスターが よってこない'),
    # ---- じょうけんつきの 宝珠（じょうけんは 下の PARAM。あった とき 効果値% の つかまえやすさ） ----
    (47, 'さんごの宝珠', 'BALL', 'CATCH', 350, '', 1000, 1, 0, 1, ('orb', (250, 130, 120)), 'みず・こおりタイプの モンスターを つかまえやすい 宝珠'),
    (48, 'あさつゆの宝珠', 'BALL', 'CATCH', 500, '', 1000, 1, 0, 1, ('orb', (170, 230, 240)), 'たたかいの 1ターンめに なげると とても つかまえやすい 宝珠'),
    (49, 'ときわの宝珠', 'BALL', 'CATCH', 400, '', 1000, 1, 0, 1, ('orb', (70, 150, 90)), 'ターンが すぎるほど つかまえやすく なる 宝珠'),
    (50, 'よいやみの宝珠', 'BALL', 'CATCH', 300, '', 1000, 1, 0, 1, ('orb', (80, 60, 130)), 'どうくつなど くらい ばしょで つかまえやすい 宝珠'),
    (51, 'ゆめみの宝珠', 'BALL', 'CATCH', 400, '', 1000, 1, 0, 1, ('orb', (230, 150, 220)), 'ねむりや ゆめの あいてを つかまえやすい 宝珠'),
    (52, 'なじみの宝珠', 'BALL', 'CATCH', 350, '', 1000, 1, 0, 1, ('orb', (190, 120, 70)), 'つかまえたことの ある しゅるいを つかまえやすい 宝珠'),
    (53, 'ひなたの宝珠', 'BALL', 'CATCH', 400, '', 1000, 1, 0, 1, ('orb', (250, 220, 110)), 'レベルの ひくい モンスターほど つかまえやすい 宝珠'),
    (54, 'なかよしの宝珠', 'BALL', 'CATCH', 100, '', 1000, 1, 0, 1, ('orb', (245, 140, 170)), 'つかまえた モンスターが すぐに なついてくれる 宝珠'),
    (55, 'いやしの宝珠', 'BALL', 'CATCH', 100, '', 500, 1, 0, 1, ('orb', (160, 240, 190)), 'つかまえた モンスターの きずが すっかり なおる 宝珠'),
    (56, 'いげんの宝珠', 'BALL', 'CATCH', 800, '', 1000, 1, 0, 1, ('orb', (160, 40, 60)), 'こちらの レベルが 高いほど つかまえやすい 宝珠'),
    (57, 'しおさいの宝珠', 'BALL', 'CATCH', 350, '', 1000, 1, 0, 1, ('orb', (40, 130, 190)), 'なみのりを して いるときに つかまえやすい 宝珠'),
    # ---- もたせる どうぐ：タイプの 技が 20% つよくなる ----
    (58, 'ほのおのおうぎ', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('fan', (230, 80, 50)), 'もたせると ほのおわざの いりょくが あがる'),
    (59, 'しずくのこびん', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('bottle', (60, 130, 230)), 'もたせると みずわざの いりょくが あがる'),
    (60, 'そよかぜのふうりん', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('chime', (110, 210, 170)), 'もたせると かぜわざの いりょくが あがる'),
    (61, 'しろいハンカチ', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('cloth', (240, 236, 226)), 'もたせると ノーマルわざの いりょくが あがる'),
    (62, 'ほうせきのゆびわ', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('ring', (240, 130, 180)), 'もたせると ほうせきわざの いりょくが あがる'),
    (63, 'ぎんのはぐるま', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('gear', (170, 180, 195)), 'もたせると きかいわざの いりょくが あがる'),
    (64, 'おくりびのちょうちん', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('lantern', (150, 130, 220)), 'もたせると れいわざの いりょくが あがる'),
    (65, 'あけぼののレンズ', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('lens', (245, 215, 80)), 'もたせると ひかりわざの いりょくが あがる'),
    (66, 'よるのベール', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('cloth', (80, 60, 110)), 'もたせると やみわざの いりょくが あがる'),
    (67, 'りゅうのツノかざり', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('horn', (90, 80, 210)), 'もたせると りゅうわざの いりょくが あがる'),
    (68, 'ぎんのオルゴール', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('box', (240, 150, 60)), 'もたせると おとわざの いりょくが あがる'),
    (69, 'ゆめのまくら', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('cloth', (235, 150, 220)), 'もたせると まぼろしわざの いりょくが あがる'),
    (70, 'いんがのてんびん', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('scales', (170, 40, 60)), 'もたせると ごうわざの いりょくが あがる'),
    (71, 'こおりのかんざし', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('pin', (150, 220, 245)), 'もたせると こおりわざの いりょくが あがる'),
    (72, 'どくのこうすい', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('bottle', (160, 70, 190)), 'もたせると どくわざの いりょくが あがる'),
    (73, 'だいちのすなどけい', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('hourglass', (190, 140, 80)), 'もたせると つちわざの いりょくが あがる'),
    (74, 'こうけんのはちまき', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('ribbon', (210, 110, 60)), 'もたせると かくとうわざの いりょくが あがる'),
    (75, 'かみのおすず', 'HOLD', 'HOLD_TYPE', 20, '', 2500, 0, 0, 0, ('chime', (236, 206, 100)), 'もたせると かみわざの いりょくが あがる'),
    # ---- もたせる どうぐ：たたかいの くせもの ----
    (76, 'いちずなてぶくろ', 'HOLD', 'HOLD_CHOICE_ATK', 50, '', 8000, 0, 0, 0, ('gauntlet', (220, 70, 70)), 'こうげきが 1.5ばいに なるが おなじ 技しか 出せない'),
    (77, 'いちずなめがね', 'HOLD', 'HOLD_CHOICE_SPATK', 50, '', 8000, 0, 0, 0, ('glasses', (120, 90, 220)), 'とくこうが 1.5ばいに なるが おなじ 技しか 出せない'),
    (78, 'いちずなブーツ', 'HOLD', 'HOLD_CHOICE_SPD', 50, '', 8000, 0, 0, 0, ('shoe', (60, 120, 210)), 'すばやさが 1.5ばいに なるが おなじ 技しか 出せない'),
    (79, 'いのちがけのゆびわ', 'HOLD', 'HOLD_LIFE_ORB', 30, '', 8000, 0, 0, 0, ('ring', (200, 30, 50)), '技の いりょくが 1.3ばいに なるが 当てるたび HPが へる'),
    (80, 'まもりのおび', 'HOLD', 'HOLD_SASH', 0, '', 4000, 0, 0, 0, ('belt', (220, 60, 90)), 'HPが まんたんなら 1かいだけ たおれずに すむ'),
    (81, 'おどろきのツノ', 'HOLD', 'HOLD_FLINCH', 10, '', 5000, 0, 0, 0, ('horn', (230, 220, 200)), 'こうげきした あいてが ときどき ひるむ'),
    (82, 'はやうちのツメ', 'HOLD', 'HOLD_QUICK', 20, '', 5000, 0, 0, 0, ('horn', (240, 200, 90)), 'ときどき あいてより さきに うごける'),
    (83, 'しゃげきのめがね', 'HOLD', 'HOLD_CRIT', 0, '', 5000, 0, 0, 0, ('glasses', (200, 60, 60)), '技が きゅうしょに あたりやすく なる'),
    (84, 'いばらのティアラ', 'HOLD', 'HOLD_SPIKY', 0, '', 5000, 0, 0, 0, ('tiara', (70, 140, 70)), 'ぶつりわざを うけると あいてに きずを おわせる'),
    (85, 'まばゆいこな', 'HOLD', 'HOLD_DODGE', 10, '', 5000, 0, 0, 0, ('bottle', (250, 236, 150)), 'あいての 技が すこし あたりにくく なる'),
    (86, 'よくみえるモノクル', 'HOLD', 'HOLD_AIM', 10, '', 4000, 0, 0, 0, ('lens', (150, 200, 240)), '技が すこし あたりやすく なる'),
    (87, 'てんきのかがみ', 'HOLD', 'HOLD_LONG_WEATHER', 8, '', 4000, 0, 0, 0, ('lens', (90, 200, 220)), '天気を かえる 技が 8ターン つづく'),
    (88, 'とばりのいと', 'HOLD', 'HOLD_LONG_WALL', 8, '', 4000, 0, 0, 0, ('spool', (200, 210, 250)), 'とばりの 技が 8ターン つづく'),
    (89, 'なかよしのすず', 'HOLD', 'HOLD_FRIEND', 50, '', 4000, 0, 0, 0, ('chime', (245, 150, 180)), 'もたせると はやく なかよく なれる'),
    (90, 'こばんのおまもり', 'HOLD', 'HOLD_MONEY', 100, '', 6000, 0, 0, 0, ('koban', (240, 200, 70)), 'たたかいに 出ると しょうきんが 2ばいに なる'),
    (91, 'めざましのおちゃ', 'HOLD', 'HOLD_NO_CHARGE', 0, '', 1500, 0, 0, 0, ('teacup', (120, 170, 90)), 'ためて 出す 技を 1かいだけ すぐに 出せる'),
    (92, 'がんじょうブーツ', 'HOLD', 'HOLD_HAZARD_GUARD', 0, '', 4000, 0, 0, 0, ('shoe', (140, 100, 70)), '足もとの わなを ふんでも へいきに なる'),
    # ---- きのみ（もたせると じぶんで たべる。たべると なくなる） ----
    (160, 'まるもものみ', 'HOLD', 'HOLD_BERRY_HP', 25, '', 400, 0, 0, 0, ('nut', (250, 160, 170)), 'HPが はんぶんに なると たべて かいふくする'),
    (161, 'まっかなみ', 'HOLD', 'HOLD_BERRY_STAT', 1, '', 1200, 0, 0, 0, ('nut', (220, 50, 50)), 'ピンチに なると たべて こうげきが あがる'),
    (162, 'かちかちのみ', 'HOLD', 'HOLD_BERRY_STAT', 1, '', 1200, 0, 0, 0, ('nut', (150, 120, 80)), 'ピンチに なると たべて ぼうぎょが あがる'),
    (163, 'むらさきのみ', 'HOLD', 'HOLD_BERRY_STAT', 1, '', 1200, 0, 0, 0, ('nut', (150, 80, 210)), 'ピンチに なると たべて とくこうが あがる'),
    (164, 'しらたまのみ', 'HOLD', 'HOLD_BERRY_STAT', 1, '', 1200, 0, 0, 0, ('nut', (236, 236, 244)), 'ピンチに なると たべて とくぼうが あがる'),
    (165, 'はじけるみ', 'HOLD', 'HOLD_BERRY_STAT', 1, '', 1200, 0, 0, 0, ('nut', (240, 210, 70)), 'ピンチに なると たべて すばやさが あがる'),
    (166, 'ひらめきのみ', 'HOLD', 'HOLD_BERRY_PP', 10, '', 800, 0, 0, 0, ('nut', (120, 210, 200)), 'わざの PPが なくなると たべて 10 かいふくする'),
    # ---- もたせる どうぐ ----
    (21, 'ちからのリボン', 'HOLD', 'HOLD_ATK', 10, '', 1500, 0, 0, 0, ('ribbon', (220, 50, 60)), 'もたせると こうげきが すこし あがる'),
    (22, 'まもりのブローチ', 'HOLD', 'HOLD_DEF', 10, '', 1500, 0, 0, 0, ('brooch', (70, 120, 230)), 'もたせると ぼうぎょが すこし あがる'),
    (23, 'まりょくのティアラ', 'HOLD', 'HOLD_SPATK', 10, '', 1500, 0, 0, 0, ('tiara', (200, 90, 230)), 'もたせると とくこうが すこし あがる'),
    (24, 'いのりのペンダント', 'HOLD', 'HOLD_SPDEF', 10, '', 1500, 0, 0, 0, ('pendant', (90, 200, 220)), 'もたせると とくぼうが すこし あがる'),
    (25, 'はやてのくつ', 'HOLD', 'HOLD_SPD', 10, '', 1500, 0, 0, 0, ('shoe', (90, 200, 110)), 'もたせると すばやさが すこし あがる'),
    (26, 'おやつのクッキー', 'HOLD', 'HOLD_HEAL', 6, '', 2000, 0, 0, 0, ('cookie', (210, 160, 90)), 'もたせると ターンの おわりに すこし かいふく'),
    (27, 'おまもりのはっぱ', 'HOLD', 'HOLD_CURE', 0, '', 800, 0, 0, 0, ('leaf', (80, 170, 80)), 'じょうたいいじょうを 1かいだけ なおす'),
    (28, 'まなびのしおり', 'HOLD', 'HOLD_EXP', 50, '', 3000, 0, 0, 0, ('bookmark', (230, 200, 120)), 'もらえる けいけんちが 1.5ばいに なる'),
    (34, 'きんのティーカップ', 'HOLD', 'HOLD_HEAL', 10, '', 0, 0, 0, 0, ('teacup', (236, 196, 70)), 'おちゃの じかんを わすれない。まいターン かいふく'),
    (35, 'りゅうのうろこ', 'HOLD', 'HOLD_ATK', 20, '', 0, 0, 0, 0, ('scale', (70, 90, 200)), 'もたせると こうげきが ぐんと あがる'),
    (36, 'くろバラのコサージュ', 'HOLD', 'HOLD_SPATK', 20, '', 0, 0, 0, 0, ('rose', (60, 20, 40)), 'もたせると とくこうが ぐんと あがる'),
    (37, 'しろがねのこて', 'HOLD', 'HOLD_DEF', 20, '', 0, 0, 0, 0, ('gauntlet', (200, 205, 220)), 'もたせると ぼうぎょが ぐんと あがる'),
    (38, 'せいれいのはごろも', 'HOLD', 'HOLD_SPDEF', 20, '', 0, 0, 0, 0, ('robe', (220, 240, 250)), 'もたせると とくぼうが ぐんと あがる'),
    (39, 'かぜきりのはね', 'HOLD', 'HOLD_SPD', 20, '', 0, 0, 0, 0, ('feather', (120, 220, 200)), 'もたせると すばやさが ぐんと あがる'),
    (40, 'ロザリオのおまもり', 'HOLD', 'HOLD_EXP', 80, '', 0, 0, 0, 0, ('rosary', (214, 180, 70)), 'もらえる けいけんちが 1.8ばいに なる'),
    (41, 'すずらんのかみかざり', 'HOLD', 'HOLD_CURE', 0, 'POISON', 600, 0, 0, 0, ('bell', (240, 240, 240)), 'どくに なったら 1かいだけ なおす'),
]

# タイプの ならび（58〜75 と 167〜184 の もちものは この じゅん）
TYPE_ORDER = ['FIRE', 'WATER', 'WIND', 'NORMAL', 'JEWELRY', 'MACHINE', 'SPIRIT', 'LIGHT', 'DARK', 'DRAGON', 'SOUND',
              'ILLUSION', 'KARMA', 'ICE', 'POISON', 'SOIL', 'MARTIAL_COMBAT', 'GOD']
TYPE_ITEM_FIRST, RESIST_BERRY_FIRST = 58, 167
# 対象（Item.csv の 13列め）：タイプ・能力・宝珠の じょうけん（いみは BattleScene::BallRate の 上）
PARAM = {47: 'TYPE:WATER|ICE', 48: 'FIRST', 49: 'TURN', 50: 'DARK', 51: 'SLEEP', 52: 'CAUGHT', 53: 'LOWLV', 54: 'FRIEND',
         55: 'HEAL', 56: 'LEVEL', 57: 'SEA', 161: 'ATK', 162: 'DEF', 163: 'SPATK', 164: 'SPDEF', 165: 'SPD'}
for _i, _t in enumerate(TYPE_ORDER):
    PARAM[TYPE_ITEM_FIRST + _i] = _t
    PARAM[RESIST_BERRY_FIRST + _i] = _t

# まきもの（技を おぼえる）：(ID, 技ID, 買値)。名前と 説明は Move.csv から 作る
SCROLLS = [
    (101, 66, 3000), (102, 74, 4000), (103, 15, 2000), (104, 13, 2000),       # ノーマル：のしかかり ぜんりょくビーム ひとやすみ みをかためる
    (105, 208, 4000), (106, 23, 4000),                                        # ほのお
    (107, 49, 4000), (108, 53, 3000),                                         # みず
    (109, 244, 3000), (110, 60, 4000), (111, 19, 2000),                       # かぜ（かぜのり）
    (112, 409, 3000), (113, 35, 3000), (114, 37, 2000),                       # まぼろし（いのり）
    (115, 28, 3000), (116, 123, 3000),                                        # りゅう
    (117, 462, 3000), (118, 457, 4000),                                       # どく
    (119, 81, 3000), (120, 254, 4000),                                        # ほうせき
    (121, 93, 4000), (122, 89, 3000),                                         # きかい
    (123, 101, 3000), (124, 298, 3000),                                       # れい
    (125, 106, 3000), (126, 110, 4000),                                       # ひかり
    (127, 118, 3000), (128, 336, 3000),                                       # やみ
    (129, 377, 3000), (130, 132, 4000),                                       # おと
    (131, 434, 3000), (132, 146, 4000),                                       # ごう
    (133, 437, 3000), (134, 155, 4000),                                       # こおり
    (135, 174, 4000), (136, 173, 4000),                                       # つち
    (137, 181, 3000), (138, 188, 4000),                                       # かくとう
    # バトルの ついか要素（Tools/make_battle_ext.py の 新しい 技）
    (139, 1001, 0),                                                           # なみのり（ムサホー団の 支部で もらう。うっていない）
    (140, 1002, 3000), (141, 1003, 3000), (142, 1004, 3000), (143, 1005, 3000),  # 天気の 技
    (144, 1006, 2500),                                                        # まもりのかまえ
    (145, 1011, 3000), (146, 1012, 3000), (147, 1013, 3000), (148, 1014, 3000),  # みがわり・はがねのとばり・ひかりのとばり・とばりやぶり
    (149, 1015, 3000), (150, 1016, 3000), (151, 1017, 3000), (152, 1018, 2500),  # いばらのわな・どくのとげわな・とがったほうせき・つむじはらい
    (153, 1022, 3000), (154, 1007, 1500),                                     # きずなのいちげき・ねらいをさだめる
]
TYPE_JP = {'NORMAL': 'ノーマル', 'FIRE': 'ほのお', 'WATER': 'みず', 'WIND': 'かぜ', 'ILLUSION': 'まぼろし', 'DRAGON': 'りゅう',
           'POISON': 'どく', 'JEWELRY': 'ほうせき', 'MACHINE': 'きかい', 'SPIRIT': 'れい', 'LIGHT': 'ひかり', 'DARK': 'やみ',
           'SOUND': 'おと', 'KARMA': 'ごう', 'ICE': 'こおり', 'SOIL': 'つち', 'MARTIAL_COMBAT': 'かくとう', 'GOD': 'かみ'}
TYPE_COLOR = {'NORMAL': (200, 190, 160), 'FIRE': (230, 80, 50), 'WATER': (60, 130, 230), 'WIND': (110, 210, 170),
              'ILLUSION': (220, 100, 200), 'DRAGON': (90, 80, 210), 'POISON': (160, 70, 190), 'JEWELRY': (240, 130, 180),
              'MACHINE': (150, 160, 175), 'SPIRIT': (150, 130, 220), 'LIGHT': (245, 215, 80), 'DARK': (70, 50, 90),
              'SOUND': (240, 150, 60), 'KARMA': (150, 30, 50), 'ICE': (150, 220, 245), 'SOIL': (170, 120, 70),
              'MARTIAL_COMBAT': (210, 110, 60), 'GOD': (240, 240, 240)}

# ショップ（ID: 名前, 品ぞろえ）。町の ショップの ステージ → ショップID
def _types(*names):
    # その タイプの「技が つよくなる もちもの」と「こうかばつぐんを よわめる きのみ」
    out = []
    for n in names:
        out += [TYPE_ITEM_FIRST + TYPE_ORDER.index(n), RESIST_BERRY_FIRST + TYPE_ORDER.index(n)]
    return out


BASIC = [1, 5, 6, 7, 18, 12, 15, 16, 44]
MID = BASIC + [2, 13, 9, 8, 19, 20, 27, 144, 45, 160]
HIGH = MID + [3, 30, 14, 11, 21, 22, 23, 24, 25, 41, 46, 17, 166]
TOP = HIGH + [4, 10, 26, 28]
SHOPS = {
    1: ('グランドシティ', BASIC + [55, 160, 101, 109]),
    2: ('カミシロタウン', BASIC + [2, 13, 54, 160, 89, 115, 116, 154]),
    3: ('サラウンドタウン', MID + [50, 73, 182, 62, 171, 135, 136, 119, 142, 149, 151]),
    4: ('サニーシティ', MID + [53, 42] + _types('LIGHT', 'FIRE') + [125, 126, 105, 140, 147]),
    5: ('トモノタウン', MID + [47, 57, 48] + _types('WATER', 'ICE') + [107, 108, 134, 141, 152]),
    6: ('イヨカゼシティ', HIGH + [32, 51, 43] + _types('ILLUSION', 'GOD') + [112, 113, 103, 114, 145]),
    7: ('ブレイドタウン', HIGH + [56, 80, 82, 83] + _types('MARTIAL_COMBAT', 'POISON') + [137, 138, 131, 148, 150]),
    8: ('ワルツタウン', HIGH + [49, 43, 85, 91] + _types('SOUND', 'WIND') + [129, 130, 111, 110, 143, 153]),
    9: ('セトカシティ', TOP + [31, 52, 90, 81, 161, 162, 163, 164, 165] + _types('NORMAL') + [106, 132, 104]),
    10: ('せきしょの町', TOP + [31, 42, 43, 76, 77, 78, 79, 84, 86, 87, 88, 92] + _types('MACHINE', 'DARK', 'SPIRIT', 'KARMA', 'DRAGON')
         + [121, 122, 127, 128, 123, 124, 102, 146]),
}
SHOP_STAGE = {70: 1, 9: 2, 71: 3, 72: 4, 73: 5, 74: 6, 75: 7, 76: 8, 77: 9, 78: 10}


# =====================================================================
#  アイコン（32×32 の ドット絵。ふちは こい いろで かこむ）
# =====================================================================
def shade(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c[:3])


def outline(im):
    p = im.load()
    w, h = im.size
    edge = []
    for y in range(h):
        for x in range(w):
            if p[x, y][3] == 0 and any(0 <= x + dx < w and 0 <= y + dy < h and p[x + dx, y + dy][3] > 0
                                       for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                edge.append((x, y))
    for x, y in edge:
        p[x, y] = (40, 30, 36, 255)
    return im


def ball(d, cx, cy, r, c, light=True):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=c)
    d.ellipse([cx - r + r // 3, cy - r + r // 3, cx + r - 1, cy + r - 1], fill=shade(c, 0.82))
    d.ellipse([cx - r + 1, cy - r + 1, cx + r - r // 3, cy + r - r // 3], fill=c)
    if light:
        d.ellipse([cx - r // 2 - 1, cy - r // 2 - 1, cx - r // 2 + 2, cy - r // 2 + 2], fill=(255, 255, 255))


def icon(kind, c):
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    dk, lt = shade(c, 0.7), shade(c, 1.25)
    if kind == 'herb':
        d.line([(16, 29), (16, 14)], fill=(70, 120, 50), width=2)
        for (x0, y0, x1, y1) in ((5, 8, 16, 18), (16, 6, 27, 16), (9, 2, 21, 12)):
            d.ellipse([x0, y0, x1, y1], fill=c)
            d.line([((x0 + x1) // 2 - 2, (y0 + y1) // 2 + 2), ((x0 + x1) // 2 + 2, (y0 + y1) // 2 - 2)], fill=dk)
        d.rectangle([12, 23, 20, 26], fill=(230, 210, 150))                 # ひも
    elif kind == 'sprout':
        d.rectangle([9, 22, 23, 29], fill=(150, 100, 60))
        d.line([(16, 22), (16, 10)], fill=(70, 140, 60), width=2)
        d.ellipse([5, 7, 16, 15], fill=c); d.ellipse([16, 5, 27, 13], fill=lt)
    elif kind == 'flower':
        d.line([(16, 30), (16, 16)], fill=(70, 140, 60), width=2)
        for a in range(5):
            x = 16 + 7 * math.cos(a * 2 * math.pi / 5 - math.pi / 2); y = 12 + 7 * math.sin(a * 2 * math.pi / 5 - math.pi / 2)
            d.ellipse([x - 5, y - 5, x + 5, y + 5], fill=c)
        d.ellipse([12, 8, 20, 16], fill=(250, 220, 90))
    elif kind == 'drop':
        d.polygon([(16, 2), (25, 17), (16, 29), (7, 17)], fill=c)
        d.ellipse([7, 12, 25, 29], fill=c)
        d.ellipse([10, 14, 14, 20], fill=(240, 250, 255))
    elif kind == 'incense':
        d.rectangle([10, 22, 22, 29], fill=(160, 110, 70))
        d.line([(16, 22), (16, 10)], fill=(120, 80, 50), width=2)
        for k in range(3):
            d.arc([10 + k * 2, 0 + k * 3, 22 - k, 12 + k * 3], 200, 340, fill=c, width=2)
    elif kind == 'bottle':
        d.rectangle([13, 3, 19, 9], fill=(230, 210, 160))
        d.ellipse([6, 8, 26, 29], fill=c); d.ellipse([10, 12, 14, 17], fill=(255, 255, 255))
    elif kind == 'nut':
        d.ellipse([7, 8, 25, 29], fill=c); d.ellipse([9, 4, 23, 13], fill=(140, 100, 60))
        d.ellipse([11, 14, 15, 18], fill=lt)
    elif kind == 'cup':
        d.rectangle([7, 12, 23, 27], fill=(240, 236, 228)); d.rectangle([9, 13, 21, 17], fill=c)
        d.arc([19, 14, 28, 23], 270, 90, fill=(240, 236, 228), width=2)
        for x in (11, 16):
            d.arc([x - 2, 2, x + 3, 10], 90, 270, fill=(220, 220, 230), width=1)
    elif kind == 'macaron':
        d.ellipse([5, 7, 27, 17], fill=c); d.rectangle([7, 16, 25, 19], fill=(250, 240, 230))
        d.ellipse([5, 18, 27, 28], fill=c); d.ellipse([9, 9, 13, 12], fill=lt)
    elif kind == 'egg':
        d.ellipse([8, 4, 24, 29], fill=c); d.ellipse([11, 12, 21, 23], fill=(250, 200, 80))
    elif kind == 'orb':
        d.polygon([(8, 29), (24, 29), (21, 23), (11, 23)], fill=(214, 180, 70))     # だい
        ball(d, 16, 13, 10, c)
        d.arc([6, 3, 26, 23], 200, 250, fill=lt, width=1)
    elif kind == 'ofuda':
        d.rectangle([9, 2, 23, 30], fill=(244, 236, 210))
        d.rectangle([9, 2, 23, 5], fill=c)
        d.ellipse([12, 9, 20, 17], fill=c)
        for y in (20, 23, 26):
            d.line([(12, y), (20, y)], fill=(60, 50, 50))
    elif kind == 'gem':
        d.polygon([(16, 3), (27, 12), (16, 29), (5, 12)], fill=c)
        d.polygon([(16, 3), (21, 12), (16, 29), (11, 12)], fill=lt)
    elif kind == 'ribbon':
        d.polygon([(16, 14), (3, 6), (3, 22)], fill=c); d.polygon([(16, 14), (29, 6), (29, 22)], fill=c)
        d.polygon([(14, 16), (9, 29), (13, 28)], fill=dk); d.polygon([(18, 16), (23, 29), (19, 28)], fill=dk)
        d.ellipse([12, 10, 20, 18], fill=lt)
    elif kind == 'brooch':
        d.ellipse([5, 5, 27, 27], fill=(214, 180, 70)); d.ellipse([9, 9, 23, 23], fill=c); d.ellipse([11, 11, 15, 15], fill=lt)
    elif kind == 'tiara':
        d.polygon([(3, 24), (7, 10), (12, 18), (16, 5), (20, 18), (25, 10), (29, 24)], fill=(214, 180, 70))
        for x in (7, 16, 25):
            d.ellipse([x - 3, 8 if x != 16 else 3, x + 3, (14 if x != 16 else 9)], fill=c)
        d.rectangle([3, 23, 29, 27], fill=(214, 180, 70))
    elif kind == 'pendant':
        d.arc([5, 0, 27, 22], 20, 160, fill=(214, 180, 70), width=2)
        d.polygon([(16, 14), (24, 22), (16, 30), (8, 22)], fill=c); d.polygon([(16, 16), (20, 22), (16, 22)], fill=lt)
    elif kind == 'shoe':
        d.polygon([(4, 24), (6, 10), (14, 10), (16, 18), (28, 22), (28, 27), (4, 27)], fill=c)
        d.polygon([(6, 10), (2, 4), (10, 8)], fill=(250, 250, 250)); d.line([(8, 14), (14, 14)], fill=lt)
    elif kind == 'cookie':
        d.ellipse([4, 4, 28, 28], fill=c)
        for (x, y) in ((10, 10), (19, 9), (14, 17), (21, 20), (9, 20)):
            d.ellipse([x, y, x + 3, y + 3], fill=(90, 50, 30))
    elif kind == 'leaf':
        d.polygon([(4, 28), (8, 10), (22, 3), (28, 6), (24, 20), (10, 26)], fill=c)
        d.line([(4, 28), (24, 7)], fill=dk, width=1)
        d.rectangle([20, 18, 28, 27], fill=(220, 60, 60))                    # おまもりの ふくろ
    elif kind == 'bookmark':
        d.rectangle([9, 2, 23, 28], fill=c); d.polygon([(9, 28), (16, 23), (23, 28)], fill=(0, 0, 0, 0))
        d.line([(16, 0), (16, 6)], fill=(220, 60, 60), width=2); d.ellipse([12, 10, 20, 18], fill=lt)
    elif kind == 'teacup':
        d.ellipse([3, 22, 29, 29], fill=shade(c, 0.85))
        d.chord([6, 6, 26, 28], 0, 180, fill=c); d.rectangle([6, 12, 26, 17], fill=c)
        d.arc([22, 12, 30, 22], 270, 90, fill=c, width=2); d.line([(8, 14), (24, 14)], fill=(255, 250, 220))
    elif kind == 'scale':
        d.polygon([(16, 3), (28, 12), (24, 26), (8, 26), (4, 12)], fill=c)
        for y in (10, 16, 22):
            d.arc([7, y - 6, 25, y + 4], 20, 160, fill=lt, width=1)
    elif kind == 'rose':
        d.line([(16, 30), (16, 18)], fill=(40, 90, 40), width=2); d.ellipse([20, 20, 27, 25], fill=(50, 110, 50))
        d.ellipse([6, 3, 26, 21], fill=c); d.arc([10, 7, 22, 17], 0, 300, fill=(140, 40, 70), width=2)
        d.arc([13, 9, 19, 15], 90, 360, fill=(180, 60, 90), width=1)
    elif kind == 'gauntlet':
        d.rectangle([9, 16, 23, 29], fill=dk); d.rounded_rectangle([7, 3, 25, 19], 4, fill=c)
        for x in (11, 15, 19):
            d.line([(x, 4), (x, 10)], fill=dk)
    elif kind == 'robe':
        d.polygon([(16, 2), (28, 12), (25, 30), (7, 30), (4, 12)], fill=c)
        d.line([(16, 2), (16, 30)], fill=(214, 180, 70)); d.arc([2, 8, 30, 34], 200, 340, fill=(170, 200, 240), width=2)
    elif kind == 'feather':
        d.polygon([(26, 3), (20, 18), (8, 28), (6, 26), (14, 12)], fill=c); d.line([(26, 3), (5, 29)], fill=dk, width=1)
    elif kind == 'rosary':
        for a in range(10):
            x = 16 + 10 * math.cos(a * 2 * math.pi / 10); y = 11 + 8 * math.sin(a * 2 * math.pi / 10)
            d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=c)
        d.rectangle([15, 19, 17, 30], fill=c); d.rectangle([11, 22, 21, 24], fill=c)
    elif kind == 'bell':
        d.line([(16, 30), (16, 14)], fill=(60, 140, 60), width=2); d.ellipse([18, 16, 28, 26], fill=(80, 170, 80))
        for (x, y) in ((8, 6), (14, 12), (20, 7)):
            d.chord([x - 4, y - 4, x + 4, y + 5], 180, 360, fill=c); d.rectangle([x - 4, y, x + 4, y + 2], fill=c)
    elif kind == 'fan':
        d.pieslice([2, 4, 30, 32], 205, 335, fill=c)
        for a in (215, 245, 270, 295, 325):
            x = 16 + 14 * math.cos(math.radians(a)); y = 18 + 14 * math.sin(math.radians(a))
            d.line([(16, 25), (x, y)], fill=dk)
        d.rectangle([14, 23, 18, 29], fill=(120, 80, 50))
    elif kind == 'chime':
        d.arc([11, 1, 21, 9], 180, 360, fill=(120, 80, 50), width=2)
        d.chord([5, 4, 27, 28], 180, 360, fill=c); d.rectangle([5, 15, 27, 18], fill=dk)
        d.line([(16, 18), (16, 23)], fill=(90, 80, 70)); d.rectangle([13, 23, 19, 30], fill=(250, 246, 236)); d.ellipse([9, 8, 12, 12], fill=lt)
    elif kind == 'cloth':
        d.polygon([(4, 8), (25, 5), (28, 25), (7, 28)], fill=c); d.polygon([(25, 5), (28, 25), (18, 17)], fill=dk)
        d.line([(7, 11), (23, 9)], fill=lt); d.line([(9, 25), (25, 22)], fill=dk)
    elif kind == 'ring':
        d.ellipse([6, 10, 26, 30], outline=(214, 180, 70), width=3)
        d.polygon([(16, 2), (23, 8), (16, 15), (9, 8)], fill=c); d.polygon([(16, 2), (19, 8), (16, 12), (13, 8)], fill=lt)
    elif kind == 'gear':
        for a in range(8):
            x = 16 + 11 * math.cos(a * math.pi / 4); y = 16 + 11 * math.sin(a * math.pi / 4)
            d.rectangle([x - 3, y - 3, x + 3, y + 3], fill=dk)
        d.ellipse([6, 6, 26, 26], fill=c); d.ellipse([12, 12, 20, 20], fill=(60, 60, 70)); d.ellipse([9, 8, 12, 11], fill=lt)
    elif kind == 'lantern':
        d.rectangle([12, 2, 20, 5], fill=(60, 40, 40)); d.ellipse([6, 4, 26, 26], fill=c); d.ellipse([11, 8, 21, 22], fill=lt)
        for y in (10, 15, 20):
            d.line([(7, y), (25, y)], fill=dk)
        d.rectangle([12, 25, 20, 28], fill=(60, 40, 40))
    elif kind == 'lens':
        d.ellipse([4, 3, 24, 23], fill=(214, 180, 70)); d.ellipse([7, 6, 21, 20], fill=c); d.ellipse([10, 8, 14, 12], fill=(255, 255, 255))
        d.line([(21, 20), (28, 29)], fill=(150, 110, 50), width=3)
    elif kind == 'horn':
        d.polygon([(8, 28), (22, 28), (26, 4), (14, 14)], fill=c); d.polygon([(17, 28), (22, 28), (26, 4)], fill=dk)
        d.rectangle([6, 25, 24, 30], fill=(214, 180, 70))
    elif kind == 'box':
        d.rectangle([4, 14, 28, 28], fill=c); d.polygon([(4, 14), (8, 4), (28, 4), (28, 14)], fill=lt)
        d.rectangle([4, 20, 28, 22], fill=(214, 180, 70)); d.ellipse([14, 18, 18, 24], fill=(250, 240, 200))
    elif kind == 'scales':
        d.line([(16, 4), (16, 27)], fill=(214, 180, 70), width=2); d.line([(5, 9), (27, 9)], fill=(214, 180, 70), width=2)
        for x in (6, 26):
            d.line([(x, 9), (x, 17)], fill=(150, 130, 90)); d.chord([x - 5, 12, x + 5, 22], 0, 180, fill=c)
        d.rectangle([10, 26, 22, 29], fill=(214, 180, 70))
    elif kind == 'pin':
        d.line([(27, 4), (6, 27)], fill=(214, 180, 70), width=3)
        for a in range(6):
            x = 22 + 6 * math.cos(a * math.pi / 3); y = 9 + 6 * math.sin(a * math.pi / 3)
            d.line([(22, 9), (x, y)], fill=c, width=2); d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=lt)
    elif kind == 'hourglass':
        d.polygon([(8, 5), (24, 5), (16, 16), (24, 27), (8, 27), (16, 16)], fill=(220, 236, 246))
        d.polygon([(11, 9), (21, 9), (16, 16)], fill=c); d.polygon([(10, 27), (22, 27), (16, 20)], fill=c)
        d.rectangle([6, 2, 26, 5], fill=(150, 100, 60)); d.rectangle([6, 27, 26, 30], fill=(150, 100, 60))
    elif kind == 'glasses':
        for x in (9, 23):
            d.ellipse([x - 7, 9, x + 7, 23], fill=(50, 40, 50)); d.ellipse([x - 5, 11, x + 5, 21], fill=c); d.ellipse([x - 3, 12, x - 1, 15], fill=(255, 255, 255))
        d.line([(14, 14), (18, 14)], fill=(50, 40, 50), width=2)
    elif kind == 'belt':
        d.rectangle([2, 11, 30, 21], fill=c); d.rectangle([2, 14, 30, 15], fill=lt); d.rectangle([11, 8, 21, 24], fill=(214, 180, 70))
        d.rectangle([14, 11, 18, 21], fill=dk)
    elif kind == 'spool':
        d.rectangle([7, 3, 25, 8], fill=(170, 120, 70)); d.rectangle([7, 25, 25, 30], fill=(170, 120, 70)); d.rectangle([9, 8, 23, 25], fill=c)
        for y in range(10, 25, 3):
            d.line([(9, y), (23, y + 1)], fill=dk)
    elif kind == 'koban':
        d.ellipse([8, 2, 24, 30], fill=c); d.ellipse([11, 6, 21, 26], outline=dk)
        for y in (11, 16, 21):
            d.line([(13, y), (19, y)], fill=dk, width=2)
    elif kind == 'scroll':
        d.rectangle([6, 9, 26, 23], fill=(244, 232, 200))
        for x in (5, 27):
            d.rectangle([x - 2, 7, x + 2, 25], fill=(120, 80, 50))
        d.rectangle([15, 9, 18, 23], fill=c)                               # タイプの いろの おび
        for y in (12, 16, 20):
            d.line([(8, y), (13, y)], fill=(90, 80, 70)); d.line([(20, y), (24, y)], fill=(90, 80, 70))
    else:
        ball(d, 16, 16, 12, c)
    return outline(im)


# =====================================================================
#  書き出し
# =====================================================================
def moves():
    out = {}
    for l in open(MOVE_CSV, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n'):
        c = l.split(',')
        if l and c[0].isdigit():
            out[int(c[0])] = (c[1], c[2], int(c[3]))
    return out


def all_items():
    mv = moves()
    rows = list(ITEMS)
    for i, t in enumerate(TYPE_ORDER):          # こうかばつぐんの 技を 1かいだけ よわめる きのみ
        rows.append((RESIST_BERRY_FIRST + i, '%sよけのみ' % TYPE_JP[t], 'HOLD', 'HOLD_BERRY_RESIST', 50, '', 800, 0, 0, 0, ('nut', TYPE_COLOR[t]),
                     'こうかばつぐんの %sわざを 1かいだけ よわめる' % TYPE_JP[t]))
    for iid, mid, price in SCROLLS:
        name, typ, power = mv[mid]
        desc = '%sを おぼえる（%s・%s）。なんどでも つかえる' % (name, TYPE_JP[typ], 'いりょくが かわる' if power == 1 else 'いりょく%d' % power if power else 'へんか')
        rows.append((iid, '%sのまきもの' % name, 'SCROLL', 'TEACH_MOVE', mid, '', price, 0, 1, 0, ('scroll', TYPE_COLOR[typ]), desc))
    return sorted(rows)


def read_lines(path):
    return open(path, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n')


def write_lines(path, lines):
    while lines and lines[-1] == '':
        lines.pop()
    with open(path, 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))


def main():
    os.makedirs(ICON_DIR, exist_ok=True)
    items = all_items()
    head = [l for l in read_lines(ITEM_CSV) if l.startswith('#')][:1] or [
        '# アイテム：#アイテムID,名前,分類,効果,効果値,状態異常,価格,バトル中,フィールド,消費,アイコン,説明']
    out = head + ['# 分類 SCROLL・効果 TEACH_MOVE（まきもの）は 効果値＝おぼえる 技の ID。消費 0 なので なんどでも つかえる',
                  '# この ファイルは Tools/item_catalog.py が 作る（なおす ときは そちらを なおして 実行）',
                  '# 13列め（なくてもよい）：対象。タイプ・能力（きのみ）・宝珠の つかまえやすくなる じょうけん']
    for (iid, name, cat, eff, val, ail, price, bt, fd, cons, (shape, col), desc) in items:
        path = ICON_DIR + '%d.png' % iid
        icon(shape, col).save(path)
        assert ',' not in name + desc
        out.append('%d,%s,%s,%s,%d,%s,%d,%d,%d,%d,%s,%s%s' % (iid, name, cat, eff, val, ail, price, bt, fd, cons, path, desc,
                                                              ',' + PARAM[iid] if iid in PARAM else ''))
    write_lines(ITEM_CSV, out)

    sl = ['#ショップID,アイテムID',
          '#  1行に1品。同じショップIDの行が、そのショップの品ぞろえになります。',
          '#  アイテムIDは Item.csv のID。買値が0のアイテムは、ショップに出ても買えません。',
          '#  Event.csv の台本欄に「@shop:1」と書いた場所に話しかけると、ショップ1が開きます。',
          '#  ショップID は 町ごと。この ファイルは Tools/item_catalog.py の SHOPS から 作る']
    for sid, (town, stock) in sorted(SHOPS.items()):
        sl.append('# %d %s' % (sid, town))
        sl += ['%d,%d' % (sid, i) for i in stock]
    write_lines(SHOP_CSV, sl)

    ev = read_lines('Data/CSVData/Event.csv')
    for i, l in enumerate(ev):
        c = l.split(',')
        if len(c) > 6 and c[0].isdigit() and c[6].startswith('@shop:') and int(c[1]) in SHOP_STAGE:
            c[6] = '@shop:%d' % SHOP_STAGE[int(c[1])]
            ev[i] = ','.join(c)
    write_lines('Data/CSVData/Event.csv', ev)
    return items


def item_names():
    return {r[0]: r[1] for r in all_items()}


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    print('items', len(main()))
