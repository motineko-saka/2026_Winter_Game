# 道路に トレーナーを たくさん おく（3〜15ばんどうろ・グランドロード）
#   python Tools/make_route_trainers.py      （Game フォルダで 実行。make_region_maps.py の さいごに 自動で 呼ばれる）
#
#   ・道路ごとに ふんいきに あった トレーナーの しゅるいを えらぶ（うみべは ふなのり、竹林は からておう など）
#   ・手持ちは その道路に 出る モンスター ＋ しゅるいの すきな タイプ。進化後は 進化レベル いじょうの ときだけ
#   ・道の わきに 立って 道の ほうを 向く（とおると みつかる）。道や 出口・イベントを ふさがない ことを たしかめて おく
import os, sys, random, collections, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

MAPDIR = 'Data/Map/Mapcsv/'
MARK = '# ---- 道路の トレーナー（Tools/make_route_trainers.py） ----'
FIRST_ID = 501

# 道路: (しゅるい, 人数)   レベルは EncounterList から とる
ROUTES = {
    30: (['tanpan', 'lass', 'camper', 'picnic'], 4),
    31: (['maiko', 'psychic', 'tanpan'], 3),
    34: (['lass', 'musician', 'picnic'], 3),
    35: (['sailor', 'fisher', 'beauty'], 3),
    36: (['sailor', 'fisher', 'birdkeeper'], 3),
    37: (['fisher', 'sailor'], 2),
    38: (['farmer', 'gentleman', 'lady', 'picnic', 'tanpan'], 5),
    39: (['karate', 'maiko', 'psychic'], 3),
    40: (['dancer', 'maiko', 'musician'], 3),
    41: (['farmer', 'cook', 'picnic', 'camper'], 4),
    42: (['birdkeeper', 'lass', 'musician'], 3),
    43: (['ace_m', 'ace_f', 'veteran', 'karate'], 4),
}

# しゅるい: 名前, 絵, 賞金（レベル ×）, すきな タイプ, 出あい, まけ, 再戦, ことわり
CLASSES = {
    'tanpan': ('たんぱんこぞう', 'ken', 20, ['NORMAL', 'SOIL'],
               ['めが あったら しょうぶだ！', 'ぼくの モンスター みて！', 'はしるのも しょうぶも まけないぞ！'],
               ['まけた〜！', 'くやしい〜！', 'もっと きたえるぞ！'], 'また しょうぶ しようよ！', 'ちぇっ'),
    'lass': ('ミニスカート', 'lass', 22, ['NORMAL', 'LIGHT', 'ILLUSION'],
             ['わたしの かわいい モンスターを みて！', 'ちょっと まって！　しょうぶ しましょ！', 'あなた つよそうね！'],
             ['えー　うそでしょ〜', 'かわいさでは まけて ないもん', 'つよいのね……'], 'もう いっかい やろうよ！', 'そっか〜'),
    'camper': ('キャンプボーイ', 'camper', 22, ['SOIL', 'FIRE', 'NORMAL'],
               ['キャンプの まえに ひと しょうぶ！', 'テントを はる ばしょを かけて しょうぶだ！'],
               ['たきびの ひが きえちゃった……', 'まいったなあ'], 'もう ひと しょうぶ しないか？', 'そうか'),
    'picnic': ('ピクニックガール', 'mina', 24, ['SOIL', 'LIGHT', 'NORMAL'],
               ['おべんとうの まえに しょうぶよ！', 'いい おてんきね！　しょうぶ しましょ'],
               ['おなか すいちゃった', 'まけちゃった　でも たのしかった'], 'もう いちど どう？', 'また こんどね'),
    'maiko': ('まいこ', 'maiko', 40, ['ILLUSION', 'SOUND', 'SPIRIT'],
              ['ようこそ おこしやす。ひとさし おあいて しておくれやす', 'まいの ように しなやかに まいります'],
              ['おみごとどす', 'まあ　つよいおかた'], 'もう いちど おあいて しておくれやす', 'ほな また'),
    'psychic': ('サイキッカー', 'psychic', 36, ['ILLUSION', 'LIGHT', 'KARMA'],
                ['きみが くることは わかって いたよ', 'ぼくの ちからを みせて あげよう'],
                ['これは よそう できなかった……', 'みらいが かわった……'], 'もう いちど みらいを よもう', 'そうか'),
    'musician': ('ギタリスト', 'musician', 32, ['SOUND', 'WIND'],
                 ['いっきょく きいて いきな！', 'ロックな しょうぶを しようぜ！'],
                 ['げんが きれた……', 'アンコールは なしだ'], 'アンコール いくぜ！', 'イェー'),
    'sailor': ('ふなのり', 'sailor', 34, ['WATER', 'MARTIAL_COMBAT', 'ICE'],
               ['うみの おとこを なめるなよ！', 'おう！　ふねが でるまで あいてを しろ！'],
               ['しおが ひいたぜ……', 'ふねよい したか……'], 'もう ひと しょうぶ だ！', 'おう'),
    'fisher': ('つりびと', 'gorou', 30, ['WATER', 'POISON'],
               ['つれないから しょうぶ しよう', 'おっ　なにか かかった……　と おもったら トレーナーか！'],
               ['ボウズだ……', 'きょうは ひがわるい'], 'また しょうぶ するか？', 'そうか'),
    'beauty': ('おとなのおねえさん', 'beauty', 60, ['WATER', 'LIGHT', 'JEWELRY'],
               ['うみべで しょうぶなんて すてきね', 'わたしの モンスター きれいでしょ？'],
               ['あら　やるわね', 'つよい ひとって すてき'], 'もう いちど おあいて して？', 'ざんねん'),
    'birdkeeper': ('とりつかい', 'birdkeeper', 32, ['WIND'],
                   ['そらの したで しょうぶだ！', 'わたしの とりは はやいぞ！'],
                   ['とりたちが つかれて しまった', 'はねを やすめよう'], 'もう ひとっとび いくか？', 'そうか'),
    'farmer': ('のうか', 'farmer', 30, ['SOIL', 'NORMAL', 'POISON'],
               ['はたけを あらす やつは ゆるさん！　……ちがうのか？　まあ しょうぶだ', 'ことしは ほうさくだ！'],
               ['いい うでだ', 'たいひ でも まいて きたえなおすか'], 'もう いっちょ やるか？', 'そうかい'),
    'gentleman': ('ジェントルマン', 'gentleman', 70, ['NORMAL', 'JEWELRY'],
                  ['しんしの たしなみとして おあいて しよう', 'ごきげんよう。いっせん いかがかな'],
                  ['みごとだ', 'わたしの まけだ。かたじけない'], 'もう いちど おねがい できるかね', 'では ごきげんよう'),
    'lady': ('おじょうさま', 'lady', 80, ['LIGHT', 'JEWELRY', 'NORMAL'],
             ['わたくしの モンスターは いっきゅうひんですのよ', 'あそんで さしあげますわ'],
             ['まあ……　しんじられませんわ', 'パパに いいつけますわ！'], 'もう いちど おあいて なさい', 'そう'),
    'karate': ('からておう', 'karate', 36, ['MARTIAL_COMBAT'],
               ['おす！　しゅぎょうの せいかを みせる！', 'こぶしで かたりあおう！'],
               ['おす……　まいった', 'まだまだ しゅぎょうが たりん'], 'おす！　もう いっぽん！', 'おす'),
    'dancer': ('おどりこ', 'dancer', 34, ['SOUND', 'FIRE', 'NORMAL'],
               ['おまつりだ！　おどりながら しょうぶよ！', 'ちょうちんの したで いっしょうぶ！'],
               ['おどり つかれちゃった', 'また らいねんの おまつりで'], 'もう ひとおどり しよう！', 'またね'),
    'cook': ('コック', 'cook', 36, ['FIRE', 'SOIL', 'NORMAL'],
             ['とれたての やさいで りょうりを する まえに しょうぶだ！', 'あじみを してくれ！'],
             ['こげちゃった……', 'したごしらえが たりなかった'], 'おかわり どうだい？', 'またの ごらいてんを'),
    'ace_m': ('エリートトレーナー', 'ace_m', 70, ['DRAGON', 'MARTIAL_COMBAT', 'MACHINE', 'FIRE'],
              ['大宮殿を めざすなら この みちで ちからを しめせ', 'ここまで きた ことは みとめよう'],
              ['みごとだ', 'きみなら いけるかも しれない'], 'もう いちど てあわせ ねがおう', 'そうか'),
    'ace_f': ('エリートトレーナー', 'ace_f', 70, ['ILLUSION', 'LIGHT', 'WATER', 'ICE'],
              ['あなたの じつりょく みせて もらうわ', 'グランドロードを あるく しかくが あるか しら'],
              ['やるわね', 'あなた ほんもの ね'], 'また しょうぶ して くれる？', 'ざんねん'),
    'veteran': ('ベテラン', 'veteran', 80, ['SOIL', 'DRAGON', 'DARK', 'KARMA'],
                ['わかいの　すこし あいて して もらおうか', 'としは とっても うでは おちて おらんぞ'],
                ['ほっほっ　まいった', 'いい しょうぶ じゃった'], 'もう いっせん どうじゃ', 'ほっほっ'),
}
MALE_NAMES = ['タケル', 'ユウキ', 'ハヤト', 'ソウタ', 'リョウ', 'ダイキ', 'カズマ', 'シュン', 'レン', 'コウタ', 'ヒロト', 'タクヤ', 'イツキ',
              'ゲンジ', 'テツオ', 'マサル', 'ノブ', 'トシオ', 'サトル', 'ツバサ', 'ジュン', 'マコト', 'ショウ', 'アキラ', 'ケンタ', 'ゴロウタ']
FEMALE_NAMES = ['ミサキ', 'アヤ', 'ユイ', 'サキ', 'ハルカ', 'モモ', 'カナ', 'リナ', 'マユ', 'ナツミ', 'チヒロ', 'アオイ', 'ヒナ', 'ミオ',
                'ヨシエ', 'キヨ', 'フミ', 'スズ', 'カエデ', 'コハル', 'ナギサ', 'ツムギ', 'サクラコ', 'ユリ']
FEMALE = {'lass', 'picnic', 'maiko', 'beauty', 'lady', 'dancer', 'ace_f'}
# うごきかた（TrainerSpawn.csv の 7列め）：こどもは うろうろ、みはりの すきな しゅるいは あたりを 見まわす
MOVES = {'tanpan': 'WANDER:2', 'lass': 'WANDER:2', 'camper': 'WANDER:2', 'picnic': 'WANDER:2',
         'sailor': 'LOOK', 'fisher': 'LOOK', 'birdkeeper': 'LOOK', 'psychic': 'LOOK', 'ace_f': 'LOOK', 'veteran': 'LOOK'}
# トレーナーが もたない モンスター（ごさんけ・めずらしい りゅう・でんせつ）
NOT_FOR_TRAINERS = set(range(1, 10)) | {64, 65, 66, 70, 98, 113} | set(range(114, 123)) | {151}

NPC_STYLES = {
    'lass': dict(female=True, child=True, hair='pigtails', hair_c=(90, 56, 40), accent2=(240, 120, 160), top_c=(250, 250, 250),
                 outfit='girl', lower='skirt', lower_c=(60, 90, 180), shoe=(150, 70, 60)),
    'camper': dict(child=True, hair='short', hair_c=(70, 50, 36), cap=True, accent2=(70, 130, 70), top_c=(110, 150, 90),
                   outfit='vest', vest_c=(80, 110, 70), lower='shorts', lower_c=(140, 110, 70), shoe=(90, 60, 40)),
    'maiko': dict(female=True, hair='bun_tight', hair_c=(20, 18, 24), hairpin=True, accent2=(230, 80, 120), top_c=(220, 70, 110),
                  outfit='kimono', lower='long', lower_c=(220, 70, 110), shoe=(70, 40, 30), blush=True),
    'psychic': dict(hair='tousled', hair_c=(120, 60, 160), eye=(150, 60, 200), top_c=(70, 40, 110), outfit='noble',
                    accent=(230, 200, 90), accent2=(150, 90, 220), cape=(50, 30, 80), lower='pants', lower_c=(40, 30, 60),
                    shoe=(30, 20, 40), blush=False),
    'musician': dict(hair='spiky', hair_c=(230, 200, 80), top_c=(40, 40, 50), outfit='jacket', accent2=(220, 60, 60), lower='pants',
                     lower_c=(40, 50, 90), shoe=(30, 30, 30), blush=False),
    'sailor': dict(hair='short', hair_c=(50, 40, 34), cap=True, accent2=(250, 250, 250), top_c=(250, 250, 250), outfit='stripe',
                   accent=(50, 80, 170), lower='pants', lower_c=(40, 60, 130), shoe=(30, 30, 40), mustache=True, blush=False),
    'beauty': dict(female=True, hair='long', hair_c=(200, 150, 80), top_c=(70, 190, 210), outfit='dress', accent=(250, 250, 250),
                   lower='long', lower_c=(70, 190, 210), shoe=(240, 240, 240)),
    'birdkeeper': dict(hair='short', hair_c=(90, 60, 40), hat='bucket', hat_c=(90, 130, 80), top_c=(200, 190, 140), outfit='vest',
                       vest_c=(90, 130, 80), lower='pants', lower_c=(100, 90, 70), shoe=(70, 50, 36), blush=False),
    'farmer': dict(hair='short', hair_c=(60, 46, 36), hat='sun', hat_c=(236, 214, 150), top_c=(230, 120, 90), outfit='vest',
                   vest_c=(70, 100, 160), lower='pants', lower_c=(70, 100, 160), shoe=(80, 60, 40), blush=False),
    'gentleman': dict(hair='short', hair_c=(150, 150, 156), mustache=True, top_c=(40, 40, 46), outfit='suit', lower='pants',
                      lower_c=(40, 40, 46), shoe=(20, 20, 24), cane=True, blush=False, accent2=(170, 40, 50)),
    'dancer': dict(female=True, hair='bun', hair_c=(40, 30, 28), headband=True, accent2=(240, 90, 60), top_c=(250, 180, 60),
                   outfit='kimono', lower='hakama', lower_c=(220, 60, 60), shoe=(60, 40, 30)),
}

def read_csv(p):
    return [[int(v) for v in l.split(',')] for l in open(p, encoding='cp932').read().split() if l]

def read_lines(path):
    return open(path, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n') if os.path.exists(path) else []

def write_lines(path, lines):
    while lines and lines[-1] == '': lines.pop()
    with open(path, 'wb') as f: f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))

def replace_section(path, new_lines):
    lines = read_lines(path)
    if MARK in lines:
        cut = lines.index(MARK); rest = lines[cut + 1:]
        nxt = next((i for i, l in enumerate(rest) if l.startswith('# ---- ') and l != MARK), len(rest))
        lines = lines[:cut] + rest[nxt:]
    while lines and lines[-1] == '': lines.pop()
    write_lines(path, lines + [MARK] + new_lines)

def csv_rows(path):
    for l in read_lines(path):
        c = l.split(',')
        if l and not l.startswith('#') and c[0].strip().lstrip('-').isdigit():
            yield c

# ---------- モンスターの データ ----------
def monster_info():
    types, min_lv = {}, {}
    for c in csv_rows('Data/CSVData/MonsterMaster.csv'):
        if len(c) > 8 and c[1] and c[8] and c[4]:
            types[int(c[0])] = {c[2], c[3]} - {''}
    evo_from = {}
    for c in csv_rows('Data/CSVData/MonsterEvolution.csv'):
        evo_from[int(c[1])] = (int(c[0]), int(c[2]))
    def need(m):
        if m not in evo_from: return 1
        src, lv = evo_from[m]
        return max(lv, need(src))
    for m in types: min_lv[m] = need(m)
    return types, min_lv, evo_from

def make_party(rng, stage_mons, lo, hi, likes, types, min_lv, evo_from, n):
    lv_top = hi + 1
    pool = [m for m in stage_mons if min_lv.get(m, 1) <= lv_top and m not in NOT_FOR_TRAINERS]
    liked = [m for m in types if types[m] & set(likes) and min_lv[m] <= lv_top and m not in NOT_FOR_TRAINERS]
    # すきな タイプの うち 道路の レベルに あう ものを すこし まぜる（進化の とちゅうの ものを 優先）
    liked = [m for m in liked if min_lv[m] >= max(1, lo - 14)] or liked
    party = []
    for i in range(n):
        src = liked if (rng.random() < 0.7 and liked) else pool
        choices = [c for c in (src or pool or liked) if c not in [p[0] for p in party]] or (src or pool or liked)
        m = rng.choice(choices)
        lv = max(2, min(hi + 2, lo + 1 + i + rng.randint(0, 2)))
        # レベルが たりない 進化後は 進化前に もどす（もどした 結果 かぶったら えらびなおす）
        for _ in range(6):
            mm = m
            while min_lv.get(mm, 1) > lv and mm in evo_from:
                mm = evo_from[mm][0]
            if mm not in [p[0] for p in party]: break
            m = rng.choice(choices)
        party.append((mm, lv))
    party.sort(key=lambda t: t[1])
    return party

# ---------- おく ばしょ ----------
ROAD = {0, 1, 2, 10, 11, 12, 20, 21, 22, 3, 4, 5, 13, 14, 15, 23, 24, 25, 730, 731}
STAND = {40, 42, 30, 31, 367, 1189, 41, 732, 1188}
DIRS = {'RIGHT': (1, 0), 'LEFT': (-1, 0), 'DOWN': (0, 1), 'UP': (0, -1)}

def place(sid, key, count, rng, blocked, warps, solid_extra):
    g = read_csv(MAPDIR + '%02d_%s.csv' % (sid, key)); o = read_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, key))
    h, w = len(g), len(g[0])
    def walk(x, y, extra):
        return 0 <= x < w and 0 <= y < h and g[y][x] not in blocked and not (o[y][x] >= 0 and o[y][x] in blocked) \
            and (x, y) not in extra
    wtiles = {(x, y) for (s, x, y) in warps if s == sid}
    cands = []
    for y in range(3, h - 3):
        for x in range(3, w - 3):
            if g[y][x] not in STAND or o[y][x] != -1 or (x, y) in solid_extra or (x, y) in wtiles: continue
            if any(abs(x - wx) + abs(y - wy) < 4 for wx, wy in wtiles): continue
            # 段差の おりる ところには 立たない（とびおりられなく なる）
            if o[y - 1][x] == 1010 or o[y][x + 1] == 1013 or o[y][x - 1] == 1014: continue
            for d, (dx, dy) in DIRS.items():
                line = [(x + dx * k, y + dy * k) for k in range(1, 4)]
                if g[y + dy][x + dx] in ROAD and all(walk(px, py, solid_extra) for px, py in line[:2]):
                    cands.append((x, y, d))
    rng.shuffle(cands)
    # ふさがない ことの たしかめ：出口（ワープ）どうしと イベントの となりが つながったまま
    def reach(extra):
        starts = [t for t in wtiles if walk(t[0], t[1], extra)] or []
        if not starts: return set(), starts
        seen = {starts[0]}; q = collections.deque([starts[0]])
        while q:
            x, y = q.popleft()
            for dx, dy in DIRS.values():
                n = (x + dx, y + dy)
                if n not in seen and walk(n[0], n[1], extra):
                    seen.add(n); q.append(n)
        return seen, starts
    base, _ = reach(set(solid_extra))
    def ok(extra):
        seen, starts = reach(extra)
        if not starts: return True
        # 出口どうしが つながっていて、行けて いた マスも ぜんぶ 行けたまま（段差の 下を ふさがない）
        return all(t in seen for t in starts) and (base - set(extra)) <= seen
    chosen = []
    for x, y, d in cands:
        if len(chosen) >= count: break
        if any(abs(x - cx) + abs(y - cy) < 8 for cx, cy, _ in chosen): continue
        if any(abs(x - ex) + abs(y - ey) < 3 for ex, ey in solid_extra): continue
        extra = set(solid_extra) | {(cx, cy) for cx, cy, _ in chosen} | {(x, y)}
        if ok(extra):
            chosen.append((x, y, d))
    return chosen

def main():
    types, min_lv, evo_from = monster_info()
    blocked = {int(c[1]) for c in csv_rows(MAPDIR + 'BlockList.csv') if c[0] == '-1' and c[1].strip().isdigit()}
    warps = {(int(c[0]), int(c[1]), int(c[2])) for c in csv_rows(MAPDIR + 'WarpList.csv') if len(c) >= 6}
    keys = {}
    for c in csv_rows(MAPDIR + 'StageList.csv'):
        keys[int(c[0])] = os.path.basename(c[1])[3:-4]
    solid = collections.defaultdict(set)
    # この あとで 作りなおされる イベント（ストーリー・フィールドの どうぐ など）は かぞえない
    #   （まえに 作った ときの いちが のこっていて、マップを かえると 道を ふさいで しまう ため）
    later = ('Tools/make_story.py', 'Tools/make_field_items.py', 'Tools/make_battle_ext.py')
    head = ''
    for l in read_lines('Data/CSVData/Event.csv'):
        if l.startswith('# ---- '):
            head = l
            continue
        c = l.split(',')
        if any(k in head for k in later) or not l or l.startswith('#') or not c[0].strip().isdigit():
            continue
        if len(c) > 4: solid[int(c[1])].add((int(c[2]), int(c[3])))
    lines = read_lines('Data/CSVData/TrainerSpawn.csv')
    if MARK in lines: lines = lines[:lines.index(MARK)]
    for l in lines:
        c = l.split(',')
        if l and not l.startswith('#') and c[0].isdigit(): solid[int(c[0])].add((int(c[1]), int(c[2])))
    enc = collections.defaultdict(list)
    for c in csv_rows('Data/CSVData/EncounterList.csv'):
        enc[int(c[0])].append((int(c[3]), int(c[4]), int(c[5])))

    rng = random.Random(501)
    names = {False: list(MALE_NAMES), True: list(FEMALE_NAMES)}
    for v in names.values(): rng.shuffle(v)
    tid, spawn, data = FIRST_ID, [], []
    for sid, (classes, count) in ROUTES.items():
        spots = place(sid, keys[sid], count, random.Random(sid * 31), blocked, warps, solid[sid])
        mons = sorted({m for m, _, _ in enc[sid]})
        lo, hi = min(l for _, l, _ in enc[sid]), max(h for _, _, h in enc[sid])
        if sid == 43: lo, hi = 38, 44
        for i, (x, y, d) in enumerate(spots):
            cls = classes[i % len(classes)]
            title, img, mult, likes, intros, defeats, rematch, decline = CLASSES[cls]
            n = 1 + (hi >= 10) + (hi >= 18) + (hi >= 30) + (rng.random() < 0.4 and hi >= 20)
            party = make_party(rng, mons, lo, hi, likes, types, min_lv, evo_from, min(n, 5))
            name = names[cls in FEMALE].pop()
            data.append('%d,%s %s,Data/Image/Character/Npc/%s.png@3x4,%d,%s,%s,%s,%s,%s' % (
                tid, title, name, img, mult * max(l for _, l in party), rng.choice(intros), rng.choice(defeats),
                '|'.join('%d:%d' % p for p in party), rematch, decline))
            spawn.append('%d,%d,%d,%d,%s,%d,%s' % (sid, x, y, tid, d, 4, MOVES.get(cls, '')))
            tid += 1
    replace_section('Data/CSVData/TrainerSpawn.csv', spawn)
    replace_section('Data/CSVData/Trainer.csv', data)
    import trainer_parties; trainer_parties.apply(quiet=True)   # 手持ちは Tools/trainer_parties.py の 表に そろえる
    try:
        import make_npc_sprites as npc
        for k, style in NPC_STYLES.items():
            npc.sheet(style).save('Data/Image/Character/Npc/%s.png' % k)
    except Exception as e:
        print('NPC の 絵を 作れませんでした:', e)
    return spawn, data

if __name__ == '__main__':
    s, d = main()
    print('trainers', len(s))
