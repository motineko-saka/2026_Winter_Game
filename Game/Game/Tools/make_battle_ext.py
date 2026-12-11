# -*- coding: utf-8 -*-
"""
バトルの ついか要素（とくせい・技の 追加効果・天気・なみのり）の データを 作る。

  python Tools/make_battle_ext.py

作る／書きかえる もの（なんど 実行しても おなじに なる）：
  Data/CSVData/Ability.csv         … とくせいの 一覧（ID,名前,はたらき,対象,数値,説明）
  Data/CSVData/MonsterAbility.csv  … モンスターごとの とくせい（図鑑番号,とくせい1,とくせい2）。進化しても おなじ
  Data/CSVData/MoveExtra.csv       … もとの 技に 足す 追加効果（ひるみ・れんぞく・きゅうしゅう など）
  Data/CSVData/BattleWeather.csv   … マップごとの はじめから の 天気（さばく＝すなあらし など）
  Data/CSVData/Move.csv            … 新しい 技（ID 1001〜：なみのり・天気の 技・まもりのかまえ）を うしろに 足す
  Data/CSVData/MonsterLearnset.csv … 新しい 技を おぼえる 行を 足す
  Data/CSVData/EncounterList.csv   … 水の 上（なみのり中）で でる モンスターを 足す
  Data/CSVData/Event.csv           … なみのりで いける 島に どうぐを おく

  make_region_maps.py の とちゅうで main_data()（item_catalog の まえ）と
  main_field()（make_field_items の あと）が よばれる。
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

CSV = 'Data/CSVData/'
MAPDIR = 'Data/Map/Mapcsv/'
STORY = 'Data/Story/'
ENC = 'cp932'
MARK = '# ---- バトルの ついか要素（Tools/make_battle_ext.py） ----'
EXTRA_FIRST_ID = 1001            # 新しい 技の ID（move_pack.py は 1000 より 前しか さわらない）
SURF_MOVE_ID = 1001              # なみのり（GameScene.cpp の SURF_MOVE_ID と そろえる）
BALL_IMG = 'Data/Image/Event/item_ball.png'


def read_lines(path):
    if not os.path.exists(path):
        return []
    return open(path, 'rb').read().decode(ENC).replace('\r\n', '\n').split('\n')


def write_lines(path, lines):
    while lines and lines[-1] == '':
        lines.pop()
    with open(path, 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode(ENC))


def replace_section(path, new_lines):
    lines = read_lines(path)
    if MARK in lines:
        cut = lines.index(MARK)
        rest = lines[cut + 1:]
        nxt = next((i for i, l in enumerate(rest) if l.startswith('# ---- ') and l != MARK), len(rest))
        lines = lines[:cut] + rest[nxt:]
    while lines and lines[-1] == '':
        lines.pop()
    write_lines(path, lines + [MARK] + new_lines)


def rows(path):
    out = []
    for l in read_lines(path):
        if l and not l.startswith('#') and l[0].isdigit():
            out.append(l.split(','))
    return out


# =====================================================================
#  とくせい
# =====================================================================
# はたらき（AbilityEffect）と 対象：
#   PINCH          … HPが 1/3 いかで 対象タイプの 技が 1.5ばい
#   TYPE_BOOST     … 対象タイプの 技が (100+数値)%
#   ABSORB         … 対象タイプの 技を うけると ダメージの かわりに HPが 1/4 かいふく
#   IMMUNE         … 対象タイプの 技が きかない
#   RESIST         … 対象タイプの 技の ダメージが はんぶん
#   INTIMIDATE     … 出てきたとき あいての こうげきを 1だん さげる
#   CONTACT_STATUS … ぶつりわざを うけると 数値% で あいてを 対象の じょうたいいじょうに する
#   STATUS_IMMUNE  … 対象の じょうたいいじょうに ならない
#   GUTS           … じょうたいいじょうの とき こうげきが 1.5ばい（やけどでも さがらない）
#   SPEED_BOOST    … ターンの おわりに すばやさが 1だん あがる
#   REGEN          … ターンの おわりに HPが 1/16 かいふく
#   STURDY         … HPが まんたんの とき、1かいで たおされず HP1 で のこる
#   TECHNICIAN     … いりょく 60 いかの 技が 1.5ばい
#   ADAPTABILITY   … タイプいっちの 技が 1.5ばい → 2ばい
#   SERENE         … 技の 追加効果が でる かくりつが 2ばい
#   INNER_FOCUS    … ひるまない
#   CRIT_UP        … きゅうしょに あたりやすい
#   WEATHER_SET    … 出てきたとき 対象の 天気に する（5ターン）
#   WEATHER_SPEED  … 対象の 天気の とき すばやさ 2ばい
#   WEATHER_HEAL   … 対象の 天気の とき ターンの おわりに HPが 1/16 かいふく（天気の ダメージも うけない）
#   CLEAR_BODY     … あいてに のうりょくを さげられない
#   MULTISCALE     … HPが まんたんの とき うける ダメージが はんぶん
#   RUN_AWAY       … やせいの バトルから かならず にげられる
#   ACCURACY       … 技の めいちゅうが 1.3ばい
#   MOXIE          … あいてを たおすと こうげきが 1だん あがる
TYPES = ['FIRE', 'WATER', 'WIND', 'NORMAL', 'JEWELRY', 'MACHINE', 'SPIRIT', 'LIGHT', 'DARK', 'DRAGON', 'SOUND',
         'ILLUSION', 'KARMA', 'ICE', 'POISON', 'SOIL', 'MARTIAL_COMBAT', 'GOD']
TYPE_JP = {'NORMAL': 'ノーマル', 'FIRE': 'ほのお', 'WATER': 'みず', 'WIND': 'かぜ', 'ILLUSION': 'まぼろし', 'DRAGON': 'りゅう',
           'POISON': 'どく', 'JEWELRY': 'ほうせき', 'MACHINE': 'きかい', 'SPIRIT': 'れい', 'LIGHT': 'ひかり', 'DARK': 'やみ',
           'SOUND': 'おと', 'KARMA': 'ごう', 'ICE': 'こおり', 'SOIL': 'つち', 'MARTIAL_COMBAT': 'かくとう', 'GOD': 'かみ'}
PINCH_NAMES = {'FIRE': 'ほむらのいじ', 'WATER': 'うしおのいじ', 'WIND': 'はやてのいじ', 'NORMAL': 'ふんばり',
               'JEWELRY': 'かがやくいじ', 'MACHINE': 'げんかいとっぱ', 'SPIRIT': 'うらみのちから', 'LIGHT': 'さいごのひかり',
               'DARK': 'やみのいじ', 'DRAGON': 'りゅうのいかり', 'SOUND': 'ラストステージ', 'ILLUSION': 'ゆめのつよさ',
               'KARMA': 'いんがのいじ', 'ICE': 'こおりのいじ', 'POISON': 'どくのいじ', 'SOIL': 'だいちのいじ',
               'MARTIAL_COMBAT': 'ふくつのこころ', 'GOD': 'かみのいじ'}

# (ID, 名前, はたらき, 対象, 数値, 説明)
ABILITIES = []
for i, t in enumerate(TYPES):
    ABILITIES.append((1 + i, PINCH_NAMES[t], 'PINCH', t, 50, 'ピンチの とき %sわざの いりょくが あがる' % TYPE_JP[t]))
ABILITIES += [
    (30, 'あいきょう', 'INTIMIDATE', '', 1, 'かわいさで みとれさせ、出てきたとき あいての こうげきを さげる'),
    (31, 'いあつかん', 'INTIMIDATE', '', 1, 'するどい めつきで、出てきたとき あいての こうげきを さげる'),
    (32, 'ひでりのまい', 'WEATHER_SET', 'SUN', 0, '出てきたとき ひざしを つよくする'),
    (33, 'あめよびのうた', 'WEATHER_SET', 'RAIN', 0, '出てきたとき あめを ふらせる'),
    (34, 'すなけむり', 'WEATHER_SET', 'SAND', 0, '出てきたとき すなあらしを おこす'),
    (35, 'ゆきよび', 'WEATHER_SET', 'SNOW', 0, '出てきたとき ゆきを ふらせる'),
    (36, 'ひなたぼっこ', 'WEATHER_SPEED', 'SUN', 0, 'ひざしが つよいと すばやさが 2ばいに なる'),
    (37, 'みずあそび', 'WEATHER_SPEED', 'RAIN', 0, 'あめの とき すばやさが 2ばいに なる'),
    (38, 'すなかぜのり', 'WEATHER_SPEED', 'SAND', 0, 'すなあらしの とき すばやさが 2ばいに なる'),
    (39, 'ゆきあそび', 'WEATHER_SPEED', 'SNOW', 0, 'ゆきの とき すばやさが 2ばいに なる'),
    (40, 'あまつゆ', 'WEATHER_HEAL', 'RAIN', 0, 'あめの とき すこしずつ HPが かいふくする'),
    (41, 'ゆきのころも', 'WEATHER_HEAL', 'SNOW', 0, 'ゆきの とき すこしずつ HPが かいふくする'),
    (42, 'みずのみ', 'ABSORB', 'WATER', 0, 'みずわざを うけると HPが かいふくする'),
    (43, 'ほのおすい', 'ABSORB', 'FIRE', 0, 'ほのおわざを うけると HPが かいふくする'),
    (44, 'ふわふわ', 'IMMUNE', 'SOIL', 0, 'ういているので つちわざが あたらない'),
    (45, 'みみせん', 'IMMUNE', 'SOUND', 0, 'おとわざが きかない'),
    (46, 'たいねつ', 'RESIST', 'FIRE', 0, 'ほのおわざの ダメージが はんぶんに なる'),
    (47, 'ぶあついけがわ', 'RESIST', 'ICE', 0, 'こおりわざの ダメージが はんぶんに なる'),
    (48, 'せいでんき', 'CONTACT_STATUS', 'PARALYSIS', 30, 'ぶつりわざを うけると あいてを まひ させることがある'),
    (49, 'どくのとげ', 'CONTACT_STATUS', 'POISON', 30, 'ぶつりわざを うけると あいてを どくに することがある'),
    (50, 'ほのおのからだ', 'CONTACT_STATUS', 'BURN', 30, 'ぶつりわざを うけると あいてを やけどに することがある'),
    (51, 'ねむけのこな', 'CONTACT_STATUS', 'SLEEP', 20, 'ぶつりわざを うけると あいてを ねむらせることがある'),
    (52, 'ねむらず', 'STATUS_IMMUNE', 'SLEEP', 0, 'ねむり じょうたいに ならない'),
    (53, 'めんえき', 'STATUS_IMMUNE', 'POISON', 0, 'どく じょうたいに ならない'),
    (54, 'みずのベール', 'STATUS_IMMUNE', 'BURN', 0, 'やけど じょうたいに ならない'),
    (55, 'じゅうなん', 'STATUS_IMMUNE', 'PARALYSIS', 0, 'まひ じょうたいに ならない'),
    (56, 'たんりょく', 'GUTS', '', 50, 'じょうたいいじょうの とき こうげきが あがる。おじょうさまは 胆力！'),
    (57, 'どりょく', 'SPEED_BOOST', '', 1, 'まいターン すばやさが あがる。おじょうさまは 努力！'),
    (58, 'さいせい', 'REGEN', '', 16, 'まいターン すこしずつ HPが かいふくする'),
    (59, 'ふんばりごし', 'STURDY', '', 0, 'HPが まんたんなら 1かいで たおされない'),
    (60, 'こわざのたつじん', 'TECHNICIAN', '', 50, 'いりょくの ひくい 技が つよくなる'),
    (61, 'いっしんどうたい', 'ADAPTABILITY', '', 0, 'タイプいっちの 技が さらに つよくなる'),
    (62, 'しあわせのたね', 'SERENE', '', 0, '技の 追加効果が でやすい'),
    (63, 'へいじょうしん', 'INNER_FOCUS', '', 0, 'ひるまない'),
    (64, 'するどいめ', 'CRIT_UP', '', 0, 'きゅうしょに あたりやすい'),
    (65, 'おじょうさまのほこり', 'CLEAR_BODY', '', 0, 'あいてに のうりょくを さげられない'),
    (66, 'ぶあついうろこ', 'MULTISCALE', '', 0, 'HPが まんたんの とき うける ダメージが へる'),
    (67, 'にげあし', 'RUN_AWAY', '', 0, 'やせいの モンスターから かならず にげられる'),
    (68, 'みとおすめ', 'ACCURACY', '', 30, '技が あたりやすい'),
    (69, 'かちほこり', 'MOXIE', '', 1, 'あいてを たおすと こうげきが あがる'),
    (70, 'ほうせきのかがやき', 'TYPE_BOOST', 'JEWELRY', 30, 'ほうせきわざの いりょくが あがる'),
    (71, 'はがねのうで', 'TYPE_BOOST', 'MACHINE', 30, 'きかいわざの いりょくが あがる'),
    (72, 'おとのちから', 'TYPE_BOOST', 'SOUND', 30, 'おとわざの いりょくが あがる'),
    (73, 'りゅうのちすじ', 'TYPE_BOOST', 'DRAGON', 30, 'りゅうわざの いりょくが あがる'),
]
BY_NAME = {a[1]: a[0] for a in ABILITIES}

# タイプごとの とくせいの こうほ（さいしょは ピンチ）
POOL = {
    'FIRE': ['ほむらのいじ', 'ほのおすい', 'ほのおのからだ', 'ひでりのまい', 'ひなたぼっこ', 'たいねつ'],
    'WATER': ['うしおのいじ', 'みずのみ', 'みずあそび', 'あめよびのうた', 'あまつゆ', 'みずのベール'],
    'WIND': ['はやてのいじ', 'ふわふわ', 'どりょく', 'するどいめ', 'にげあし'],
    'NORMAL': ['ふんばり', 'たんりょく', 'こわざのたつじん', 'にげあし', 'あいきょう', 'しあわせのたね'],
    'JEWELRY': ['かがやくいじ', 'ほうせきのかがやき', 'おじょうさまのほこり', 'ふんばりごし', 'すなけむり'],
    'MACHINE': ['げんかいとっぱ', 'はがねのうで', 'ふんばりごし', 'おじょうさまのほこり', 'せいでんき'],
    'SPIRIT': ['うらみのちから', 'ふわふわ', 'へいじょうしん', 'ねむけのこな'],
    'LIGHT': ['さいごのひかり', 'しあわせのたね', 'みとおすめ', 'ひでりのまい', 'さいせい'],
    'DARK': ['やみのいじ', 'いあつかん', 'かちほこり', 'するどいめ', 'ねむらず'],
    'DRAGON': ['りゅうのいかり', 'りゅうのちすじ', 'ぶあついうろこ', 'かちほこり', 'いあつかん'],
    'SOUND': ['ラストステージ', 'おとのちから', 'みみせん', 'せいでんき'],
    'ILLUSION': ['ゆめのつよさ', 'ねむらず', 'しあわせのたね', 'ねむけのこな', 'みとおすめ'],
    'KARMA': ['いんがのいじ', 'かちほこり', 'たんりょく', 'へいじょうしん'],
    'ICE': ['こおりのいじ', 'ゆきよび', 'ゆきあそび', 'ゆきのころも', 'ぶあついけがわ'],
    'POISON': ['どくのいじ', 'どくのとげ', 'めんえき', 'さいせい'],
    'SOIL': ['だいちのいじ', 'すなけむり', 'すなかぜのり', 'さいせい', 'ねむけのこな'],
    'MARTIAL_COMBAT': ['ふくつのこころ', 'たんりょく', 'へいじょうしん', 'こわざのたつじん', 'いっしんどうたい'],
    'GOD': ['かみのいじ', 'ぶあついうろこ', 'おじょうさまのほこり', 'いっしんどうたい', 'しあわせのたね'],
}
# 決めうち（図鑑番号: [とくせい1, とくせい2]）。進化先にも おなじものが つく
FIXED = {
    1: ['はやてのいじ', 'どりょく'],          # シルフ（さいしょの 3びき は ピンチ＋もう1つ）
    4: ['ほむらのいじ', 'あいきょう'],
    7: ['うしおのいじ', 'みずあそび'],
}


def monsters():
    out = {}
    for c in rows(CSV + 'MonsterMaster.csv'):
        if len(c) > 8 and c[1] and c[4] and c[8]:          # まだ 作っていない モンスター（名前・HP・成長率が 空）は とばす
            out[int(c[0])] = (c[1], c[2], c[3] if len(c) > 3 else '')
    return out


def family_roots(mons):
    parent = {}
    for c in rows(CSV + 'MonsterEvolution.csv'):
        a, b = int(c[0]), int(c[1])
        if b in mons and b not in parent:
            parent[b] = a
    root = {}
    for m in mons:
        r, seen = m, set()
        while r in parent and r not in seen:
            seen.add(r)
            r = parent[r]
        root[m] = r
    return root


def build_abilities(mons):
    root = family_roots(mons)
    table = {}
    for m in sorted(mons):
        r = root[m]
        if r in FIXED:
            names = FIXED[r]
        else:
            _, t1, t2 = mons[r]
            rnd = random.Random(r * 4241)
            p1 = POOL.get(t1, POOL['NORMAL'])
            first = p1[0] if rnd.random() < 0.5 else rnd.choice(p1)
            p2 = [n for n in POOL.get(t2 or t1, p1) + p1 if n != first]
            second = rnd.choice(p2)
            names = [first, second]
        table[m] = [BY_NAME[n] for n in names]
    return table


# =====================================================================
#  技
# =====================================================================
# もとの 技に 足す 効果：名前 → (効果, 数値, 確率, いりょく, 優先度)。None は そのまま
EXTRA = {}
for n, ch in [('かみつく', 30), ('ずつき', 30), ('おどろかす', 30), ('りゅうのキバ', 20), ('うしおのキバ', 20),
              ('ガーネットキバ', 20), ('つきよのキバ', 20), ('あくごうのキバ', 20), ('ひざげり', 30), ('たつまき', 20),
              ('ドラムビート', 20), ('シンバルクラッシュ', 20), ('りゅうのくびふり', 20), ('ゆきくずれ', 20),
              ('がけくずれ', 30), ('かかとおとし', 20), ('いわおとし', 20), ('しっこくのつばさ', 20)]:
    EXTRA[n] = ('FLINCH', 0, ch, None, None)
EXTRA['ねこパンチ'] = ('FAKE_OUT', 0, 100, None, 3)
for n in ['ミニミサイル', 'ドラムロール', 'げんえいれんだ', 'ひょうのあめ', 'どくばりれんしゃ']:
    EXTRA[n] = ('MULTI_HIT', 0, 0, None, None)
EXTRA['どくばりれんしゃ'] = ('MULTI_HIT', 0, 0, None, None)
EXTRA['れんぞくげり'] = ('MULTI_HIT', 2, 0, 30, None)
for n in ['たまぬき', 'ゆめをたべる', 'もりのいぶき', 'こんぱくだん']:
    EXTRA[n] = ('DRAIN', 50, 0, None, None)
for n in ['かまいたち', 'かざきり', 'ダイヤカッター', 'ナイトスラッシュ', 'クォーツスラッシュ', 'つむじぎり', 'こおりのやいば',
          'すなのやいば', 'うらぎりのつめ', 'こくうのつめ', 'ひょうけつのつめ', 'しにがみのかま', 'チェーンソー',
          'ジャイロカッター', 'しんけん']:
    EXTRA[n] = ('HIGH_CRIT', 0, 0, None, None)
EXTRA['ぜんりょくビーム'] = ('RECHARGE', 0, 0, 150, None)
EXTRA['プラズマほう'] = ('RECHARGE', 0, 0, 150, None)
EXTRA['りゅうのおどり'] = ('ATK_SPD_UP', 1, 0, None, None)
EXTRA['ぶじゅつのまい'] = ('ATK_SPD_UP', 1, 0, None, None)
EXTRA['せいしんとういつ'] = ('SPATK_SPDEF_UP', 1, 0, None, None)
EXTRA['ふしぎなおどり'] = ('SPATK_SPDEF_UP', 1, 0, None, None)
EXTRA['しゅぎょう'] = ('ATK_DEF_UP', 1, 0, None, None)
EXTRA['しめつける'] = ('BIND', 0, 100, None, None)
EXTRA['すなのうず'] = ('BIND', 0, 100, None, None)
EXTRA['かえんのうず'] = ('BIND', 0, 100, None, None)

# 新しい 技：(ID, 名前, タイプ, いりょく, めいちゅう, PP, 優先度, 効果, 数値, 確率, 説明, エフェクトを かりる 技, 分類)
NEW_MOVES = [
    (1001, 'なみのり', 'WATER', 90, 100, 15, 0, 'NONE', 0, 0,
     'おおきな なみに のって ぶつかる。フィールドで つかうと うみを わたれる', 'おおなみ', 'SPECIAL'),
    (1002, 'ひざしをよぶ', 'FIRE', 0, 0, 5, 0, 'WEATHER', 1, 0, '5ターン ひざしを つよくする。ほのおわざが つよくなる', 'かがりび', 'STATUS'),
    (1003, 'あまごいのうた', 'WATER', 0, 0, 5, 0, 'WEATHER', 2, 0, '5ターン あめを ふらせる。みずわざが つよくなる', 'しずかなあめ', 'STATUS'),
    (1004, 'すなあらし', 'SOIL', 0, 0, 10, 0, 'WEATHER', 3, 0, '5ターン すなあらしを おこす。まいターン ダメージ', 'すなかけ', 'STATUS'),
    (1005, 'ゆきをよぶ', 'ICE', 0, 0, 10, 0, 'WEATHER', 4, 0, '5ターン ゆきを ふらせる。まいターン ダメージ', 'ゆきげしき', 'STATUS'),
    (1006, 'まもりのかまえ', 'NORMAL', 0, 0, 10, 4, 'PROTECT', 0, 0, 'そのターン あいての 技を うけない。つづけて つかうと しっぱい しやすい', 'もこもこガード', 'STATUS'),
]
WEATHER_MOVE_BY_TYPE = {'FIRE': 1002, 'WATER': 1003, 'SOIL': 1004, 'ICE': 1005}


def move_table():
    by_name, anim = {}, {}
    for c in rows(CSV + 'Move.csv'):
        mid = int(c[0])
        if mid >= 1000:
            continue
        by_name[c[1]] = mid
        anim[c[1]] = (c[11], c[12])
    return by_name, anim


def write_moves():
    by_name, anim = move_table()
    lines = [l for l in read_lines(CSV + 'Move.csv')
             if not (l[:1].isdigit() and int(l.split(',')[0]) >= 1000)]
    out = []
    for mid, name, t, pw, acc, pp, prio, eff, val, ch, desc, fx, cat in NEW_MOVES:
        a, b = anim[fx]
        out.append('%d,%s,%s,%d,%d,%d,%d,%s,%d,%d,%s,%s,%s,%s' % (mid, name, t, pw, acc, pp, prio, eff, val, ch, desc, a, b, cat))
    write_lines(CSV + 'Move.csv', lines)
    replace_section(CSV + 'Move.csv', out)

    ex = ['#技ID,追加効果,効果の数値,発動確率,いりょく(空ならそのまま),優先度(空ならそのまま)',
          '#  Move.csv の 技に 追加効果を つける（Move.csv の 追加効果を うわがき する）。Tools/make_battle_ext.py の EXTRA から 作る',
          '#  FLINCH=ひるみ FAKE_OUT=さいしょの ターンだけ かならず ひるませる MULTI_HIT=2〜5かい（数値が あれば その回数）',
          '#  DRAIN=あたえた ダメージの 数値% かいふく HIGH_CRIT=きゅうしょに あたりやすい RECHARGE=つぎの ターン うごけない',
          '#  BIND=4〜5ターン しめつけて まいターン 1/8 ダメージ ATK_SPD_UP/ATK_DEF_UP/SPATK_SPDEF_UP=2つの のうりょくを あげる']
    for name, (eff, val, ch, pw, prio) in sorted(EXTRA.items(), key=lambda kv: by_name.get(kv[0], 0)):
        if name not in by_name:
            print('MoveExtra: 技が みつからない', name)
            continue
        ex.append('%d,%s,%d,%d,%s,%s' % (by_name[name], eff, val, ch, '' if pw is None else pw, '' if prio is None else prio))
    write_lines(CSV + 'MoveExtra.csv', ex)


def write_learnsets(mons):
    lines = [l for l in read_lines(CSV + 'MonsterLearnset.csv')
             if not (l[:1].isdigit() and len(l.split(',')) >= 3 and l.split(',')[2].strip().isdigit()
                     and int(l.split(',')[2]) >= 1000)]
    write_lines(CSV + 'MonsterLearnset.csv', lines)
    out = []
    for m, (name, t1, t2) in sorted(mons.items()):
        types = {t1, t2}
        rnd = random.Random(m * 613)
        # なみのり：みずタイプは レベルで おぼえる。こおり・りゅうは まきもので おぼえられる（Lv100 の 行）
        if 'WATER' in types:
            out.append('%d,%d,%d' % (m, 30 + rnd.randint(0, 8), SURF_MOVE_ID))
        elif types & {'ICE', 'DRAGON'}:
            out.append('%d,100,%d' % (m, SURF_MOVE_ID))
        wm = WEATHER_MOVE_BY_TYPE.get(t1)
        if wm:
            out.append('%d,%d,%d' % (m, 26 + rnd.randint(0, 10), wm))
    replace_section(CSV + 'MonsterLearnset.csv', out)


def write_ability_csv(mons):
    lines = ['#ID,名前,はたらき,対象(タイプ・じょうたいいじょう・天気),数値,説明',
             '#  はたらきの いみは Tools/make_battle_ext.py の 上の ほうに かいてある。この ファイルは そこから 作る']
    for aid, name, eff, tgt, val, desc in ABILITIES:
        lines.append('%d,%s,%s,%s,%d,%s' % (aid, name, eff, tgt, val, desc))
    write_lines(CSV + 'Ability.csv', lines)
    table = build_abilities(mons)
    lines = ['#図鑑番号,とくせい1,とくせい2（なければ 空）',
             '#  1ぴきずつ どちらかを もつ（生まれたときに きまる）。Tools/make_battle_ext.py から 作る']
    for m in sorted(table):
        a = table[m]
        lines.append('%d,%d,%s' % (m, a[0], a[1] if len(a) > 1 else ''))
    write_lines(CSV + 'MonsterAbility.csv', lines)


WEATHER_STAGES = {
    # ステージID: 天気。 SUN / RAIN / SAND / SNOW
    32: 'SAND', 33: 'SAND',          # 5・6ばんどうろ（さばく）
    49: 'SNOW',                      # しろがね雪原
    34: 'SUN', 42: 'SUN',            # 7・15ばんどうろ（晴れの街 サニーシティの まわり）
}


def write_weather():
    stage_names = {}
    for c in rows(MAPDIR + 'StageList.csv'):
        stage_names[int(c[0])] = c[8] if len(c) > 8 else ''
    table = dict(WEATHER_STAGES)
    lines = ['#ステージID,天気(SUN=ひざし RAIN=あめ SAND=すなあらし SNOW=ゆき),（地名）',
             '#  この マップで バトルを すると はじめから その天気（ずっと つづく）。Tools/make_battle_ext.py から 作る']
    for sid in sorted(table):
        lines.append('%d,%s,%s' % (sid, table[sid], stage_names.get(sid, '')))
    write_lines(CSV + 'BattleWeather.csv', lines)
    return table


def main_data():
    mons = monsters()
    write_moves()
    write_learnsets(mons)
    write_ability_csv(mons)
    w = write_weather()
    print('とくせい', len(ABILITIES), '／追加効果', len(EXTRA), '／新しい技', len(NEW_MOVES), '／天気の マップ', len(w))


# =====================================================================
#  なみのり：水の 上の モンスター と 島の どうぐ
# =====================================================================
WATER_CHIP = 7
SEA_STAGES = [0, 1, 2, 3, 17, 19, 20, 35, 36, 37, 44, 45]
SEA_MONS_LOW = [(69, 40), (71, 25), (101, 15), (54, 10), (73, 10)]
SEA_MONS_HIGH = [(69, 25), (72, 15), (71, 15), (101, 10), (55, 8), (73, 10), (75, 7), (70, 5), (94, 5)]
ISLAND_ITEMS = {44: [(3, 2), (24, 1), (40, 1)], 45: [(13, 3), (23, 1)]}   # (どうぐID, かず)
EVENT_FIRST = 9800
SEA_ROWS = {45: 17}      # 2すいどうは 17行めより 上（海と 島）だけ。下は 陸の 道路


def grid(path):
    return [[int(v) for v in l.split(',')] for l in read_lines(path) if l.strip() and (l[0].isdigit() or l[0] == '-')]


def main_field():
    import item_catalog
    names = item_catalog.item_names()
    # 水の 上の エンカウント：その マップの くさむらの レベルに あわせる
    lv = {}
    for c in rows(CSV + 'EncounterList.csv'):
        sid = int(c[0])
        lo, hi = int(c[4]), int(c[5])
        a, b = lv.get(sid, (99, 0))
        lv[sid] = (min(a, lo), max(b, hi))
    lv.setdefault(44, (26, 31))
    lv.setdefault(45, (27, 32))
    enc = []
    for sid in SEA_STAGES:
        lo, hi = lv.get(sid, (5, 9))
        pool = SEA_MONS_HIGH if hi >= 20 else SEA_MONS_LOW
        for mid, w in pool:
            enc.append('%d,%d,8,%d,%d,%d,%d' % (sid, WATER_CHIP, mid, lo, hi, w))
    replace_section(CSV + 'EncounterList.csv', enc)

    # 島の どうぐ（なみのりで しか とれない）
    stage_files = {int(c[0]): (c[1], c[2]) for c in rows(MAPDIR + 'StageList.csv')}
    ev, eid = [], EVENT_FIRST
    for sid, items in sorted(ISLAND_ITEMS.items()):
        g = grid(stage_files[sid][0])
        o = grid(stage_files[sid][1]) if stage_files[sid][1] and os.path.exists(stage_files[sid][1]) else None
        h, w = len(g), len(g[0])
        land = [(x, y) for y in range(1, min(h - 1, SEA_ROWS.get(sid, h))) for x in range(1, w - 1)
                if g[y][x] in (0, 1, 2, 10, 11, 12, 20, 21, 22) and (o is None or o[y][x] < 0)]
        rnd = random.Random(sid * 97)
        rnd.shuffle(land)
        picked = []
        for x, y in land:
            if len(picked) >= len(items):
                break
            if any(abs(x - px) + abs(y - py) < 6 for px, py in picked):
                continue
            picked.append((x, y))
        for (x, y), (item, cnt) in zip(picked, items):
            path = STORY + 'surfitem_%d.txt' % eid
            text = ('// なみのりで いける 島の どうぐ（Tools/make_battle_ext.py）\n@item %d %d\n#ナレーション\n'
                    'ひかる たまの なかに どうぐが はいっていた！\\n%sを %dこ てにいれた！\n#{player}\n'
                    'うみを わたった かいが ありましたわ～！\n' % (item, cnt, names[item], cnt))
            with open(path, 'wb') as f:
                f.write(text.replace('\n', '\r\n').encode(ENC))
            ev.append('%d,%d,%d,%d,ACTION,,%s,1,%s' % (eid, sid, x, y, path, BALL_IMG))
            eid += 1
    replace_section(CSV + 'Event.csv', ev)
    print('水の エンカウント', len(enc), '行／島の どうぐ', len(ev), 'こ')


def main():
    main_data()
    import item_catalog
    item_catalog.main()
    main_field()


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
    print('ok')
