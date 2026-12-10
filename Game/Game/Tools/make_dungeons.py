# 洞窟・雪山・おばけやしき・チャンピオンロードを 作る
#   python Tools/make_dungeons.py      （Game フォルダで 実行。make_region_maps.py の さいごに 自動で 呼ばれる）
#
#   イワネの どうくつ（28 1F・29 B1F）   … 4ばんどうろの 北の がけ → どうくつ → カミシロタウン
#   しろがね雪原（49）→ こおりの どうくつ（57）→ おく（58：フユゴモリ）… 12ばんどうろの 東
#   まよいやしき（59 1F・69 2F）        … 13ばんどうろの ふるい やしき
#   チャンピオンロード（79 1F・80 2F）    … グランドロードの 北の がけ → どうくつ → 大宮殿
import math, os, random, sys, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

MAPDIR = 'Data/Map/Mapcsv/'
STORY = 'Data/Story/'
MARK = '# ---- 洞窟・雪山・おばけやしき・チャンピオンロード（Tools/make_dungeons.py） ----'
ROWS = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'region_chips.json'), encoding='utf-8'))['rows']

# ---------- チップ ----------
CAVE_FLOOR, LADDER_DOWN, LADDER_UP, BOULDER, CRYSTAL, STALAG = 1180, 1181, 1182, 1183, 1184, 1185
ICICLE, SNOW_PINE, SNOW_GRASS, SNOW, ICE = 1186, 1187, 1188, 1189, 1190
BOARDS, TATAMI, M_WALL, CANDLE, COBWEB, SCREEN, HITODAMA = 1191, 1192, 1193, 1194, 1195, 1196, 1197
ICE_DOWN, ICE_UP = 1198, 1199
ROCK, CLIFF, SNOW_CLIFF, ICE_WALL = 1200, 1250, 1300, 1350
CAVE_MOUTH = [[1400, 1401, 1402], [1410, 1411, 1412]]
ICE_MOUTH = [[1403, 1404, 1405], [1413, 1414, 1415]]
MANSION = [[1420 + r * 10 + c for c in range(5)] for r in range(4)]
VOID, MAT, STAIR_UP_TOP, STAIR_UP, STAIR_DN_TOP, STAIR_DN = 50, 59, 9, 19, 169, 179
GRASS, SAND = 40, 11

BLOCKED = [BOULDER, CRYSTAL, STALAG, ICICLE, SNOW_PINE, M_WALL, CANDLE, SCREEN] + \
          [b + i for b in (ROCK, CLIFF, SNOW_CLIFF, ICE_WALL) for i in range(47)] + \
          [n for row in CAVE_MOUTH + ICE_MOUTH for n in row if n not in (1411, 1414)] + \
          [n for row in MANSION for n in row if n != 1452]

# ---------- けずって 作る マップ（洞窟・雪原） ----------
class Carve:
    def __init__(self, w, h, floor, wall, seed):
        self.w, self.h = w, h
        self.g = [[wall] * w for _ in range(h)]
        self.o = [[-1] * w for _ in range(h)]
        self.open = [[False] * w for _ in range(h)]
        self.keep = set()          # 道（ものを おかない）
        self.floor, self.wall = floor, wall
        self.rng = random.Random(seed)

    def dig(self, x, y, r=1, keep=True):
        for yy in range(y - r, y + r + 1):
            for xx in range(x - r, x + r + 1):
                if 1 <= xx < self.w - 1 and 1 <= yy < self.h - 1:
                    self.open[yy][xx] = True
                    if keep and abs(xx - x) + abs(yy - y) <= r: self.keep.add((xx, yy))

    def path(self, pts, r=1):
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            n = max(abs(x1 - x0), abs(y1 - y0), 1)
            for i in range(n + 1):
                t = i / n
                wob = 0.7 * math.sin(t * 6.0 + x0 * 0.7) if n > 5 else 0
                x = round(x0 + (x1 - x0) * t + (wob if abs(y1 - y0) > abs(x1 - x0) else 0))
                y = round(y0 + (y1 - y0) * t + (wob if abs(x1 - x0) >= abs(y1 - y0) else 0))
                self.dig(x, y, r)

    def room(self, cx, cy, rx, ry):
        for y in range(cy - ry - 1, cy + ry + 2):
            for x in range(cx - rx - 1, cx + rx + 2):
                d = ((x - cx) / (rx + 0.5)) ** 2 + ((y - cy) / (ry + 0.5)) ** 2
                if d <= 1.0 + self.rng.uniform(-0.18, 0.08) and 1 <= x < self.w - 1 and 1 <= y < self.h - 1:
                    self.open[y][x] = True

    def edge(self, x, y):
        """マップの はしの 出入り口（そこだけ あける）"""
        self.open[y][x] = True
        self.keep.add((x, y))

    def finish(self):
        for y in range(self.h):
            for x in range(self.w):
                if self.open[y][x]:
                    self.g[y][x] = self.floor

    def scatter(self, chip, count, near_wall=True):
        cells = [(x, y) for y in range(1, self.h - 1) for x in range(1, self.w - 1)
                 if self.open[y][x] and (x, y) not in self.keep and self.o[y][x] == -1 and self.g[y][x] == self.floor]
        self.rng.shuffle(cells)
        n = 0
        for x, y in cells:
            if n >= count: break
            walls = sum(1 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)) if not self.open[y + dy][x + dx])
            if near_wall and walls == 0: continue
            if walls >= 3: continue
            self.o[y][x] = chip
            n += 1

    def patches(self, chip, rects, prob=0.75):
        for x0, y0, x1, y1 in rects:
            for y in range(y0, y1 + 1):
                for x in range(x0, x1 + 1):
                    if 0 <= x < self.w and 0 <= y < self.h and self.open[y][x] and self.g[y][x] == self.floor \
                            and self.o[y][x] == -1 and self.rng.random() < prob:
                        self.g[y][x] = chip

# ---------- 1. イワネの どうくつ ----------
def cave():
    f1 = Carve(40, 30, CAVE_FLOOR, ROCK, 2801)
    # 南の 入り口がわ（くだり はしご L1 まで）
    f1.path([(20, 28), (20, 22), (12, 20), (8, 14), (6, 9)])
    f1.path([(20, 22), (30, 24), (34, 20)])
    f1.path([(12, 20), (5, 24)])
    for r in [(20, 24, 4, 3), (8, 13, 3, 3), (32, 22, 3, 2), (5, 24, 2, 2)]: f1.room(*r)
    # 北の 出口がわ（B1F から のぼって くる L2 から 出口まで）
    f1.path([(17, 6), (24, 4), (30, 4), (30, 1)])
    f1.path([(24, 4), (36, 8)])
    for r in [(24, 5, 4, 2), (35, 8, 2, 2)]: f1.room(*r)
    for x in (19, 20, 21): f1.edge(x, 29)
    for x in (30, 31): f1.edge(x, 0)
    f1.finish()
    f1.g[8][6] = LADDER_DOWN; f1.g[5][16] = LADDER_DOWN
    f1.scatter(BOULDER, 10); f1.scatter(STALAG, 10)
    b1 = Carve(36, 26, CAVE_FLOOR, ROCK, 2901)
    b1.path([(5, 20), (12, 18), (14, 10), (22, 12), (26, 20), (32, 16), (30, 5)])
    b1.path([(14, 10), (6, 4)]); b1.path([(26, 20), (20, 23)])
    for r in [(10, 18, 3, 2), (18, 11, 4, 3), (28, 18, 4, 3), (30, 6, 3, 2), (6, 4, 2, 1)]: b1.room(*r)
    b1.finish()
    b1.g[20][4] = LADDER_UP; b1.g[4][30] = LADDER_UP
    b1.scatter(CRYSTAL, 12); b1.scatter(BOULDER, 6); b1.scatter(STALAG, 6)
    return f1, b1

# ---------- 2. しろがね雪原・こおりの どうくつ ----------
def snow():
    sf = Carve(40, 28, SNOW, SNOW_CLIFF, 4901)
    sf.path([(1, 14), (10, 14), (16, 8), (26, 6), (32, 10), (34, 5)])
    sf.path([(32, 10), (34, 18), (28, 22), (22, 22)])
    sf.path([(10, 14), (8, 22)])
    for r in [(10, 14, 4, 3), (20, 7, 5, 3), (33, 15, 4, 4), (22, 22, 5, 3), (8, 22, 3, 2)]: sf.room(*r)
    for y in (13, 14, 15): sf.edge(0, y)
    sf.finish()
    for x in range(30, 37):                    # こおりの どうくつの 入り口の まわりは がけ
        for y in range(2, 5):
            sf.open[y][x] = False; sf.g[y][x] = SNOW_CLIFF
    for r in range(2):
        for c in range(3):
            sf.o[3 + r][33 + c] = ICE_MOUTH[r][c]
    sf.g[4][34] = SNOW; sf.open[4][34] = True; sf.keep.add((34, 5))
    for y in range(13, 18):                    # こおった いけ
        for x in range(31, 36):
            if sf.open[y][x] and (x, y) not in sf.keep: sf.g[y][x] = ICE
    sf.patches(SNOW_GRASS, [(7, 12, 13, 16), (16, 5, 24, 9), (19, 20, 26, 24), (6, 21, 10, 23), (2, 13, 5, 15)])
    sf.scatter(SNOW_PINE, 26, near_wall=True)
    ic = Carve(36, 28, ICE, ICE_WALL, 5701)
    ic.path([(18, 26), (18, 20), (10, 17), (8, 9), (16, 6), (24, 9), (30, 5)])
    ic.path([(18, 20), (28, 21), (31, 15)]); ic.path([(8, 9), (3, 4)])
    for r in [(18, 21, 4, 2), (9, 13, 3, 4), (20, 8, 4, 2), (30, 15, 3, 3), (30, 5, 2, 2), (4, 4, 2, 1)]: ic.room(*r)
    for x in (17, 18, 19): ic.edge(x, 27)
    ic.finish()
    ic.g[4][31] = ICE_DOWN
    ic.scatter(ICICLE, 18)
    dp = Carve(20, 14, ICE, ICE_WALL, 5801)
    dp.room(10, 7, 7, 4)
    dp.path([(10, 12), (10, 4)])
    dp.finish()
    dp.g[12][10] = ICE_UP
    for x, y in ((6, 4), (14, 4), (5, 8), (15, 8), (7, 10), (13, 10)): dp.o[y][x] = ICICLE
    return sf, ic, dp

# ---------- 5. チャンピオンロード ----------
def victory():
    v1 = Carve(40, 32, CAVE_FLOOR, ROCK, 7901)
    v1.path([(20, 30), (20, 24), (10, 22), (6, 14), (12, 6), (22, 8), (30, 4), (35, 10), (33, 20), (26, 16), (22, 12)])
    v1.path([(10, 22), (4, 28)]); v1.path([(35, 10), (37, 26)]); v1.path([(12, 6), (4, 3)])
    for r in [(20, 25, 4, 2), (7, 14, 3, 4), (22, 8, 4, 2), (34, 9, 3, 3), (26, 16, 4, 2), (4, 27, 2, 2), (37, 25, 1, 2)]: v1.room(*r)
    for x in (19, 20, 21): v1.edge(x, 31)
    v1.finish()
    v1.g[12][22] = LADDER_UP
    v1.scatter(BOULDER, 16); v1.scatter(STALAG, 12); v1.scatter(CRYSTAL, 4)
    v2 = Carve(40, 32, CAVE_FLOOR, ROCK, 8001)
    v2.path([(6, 27), (14, 26), (18, 18), (10, 12), (14, 5), (24, 6), (30, 14), (34, 24), (28, 28), (24, 22), (26, 10), (20, 3), (20, 1)])
    v2.path([(18, 18), (4, 18)]); v2.path([(30, 14), (37, 6)]); v2.path([(34, 24), (38, 29)])
    for r in [(7, 26, 3, 2), (17, 18, 3, 3), (12, 7, 3, 2), (30, 14, 3, 3), (32, 25, 3, 2), (24, 9, 3, 2), (4, 18, 2, 2)]: v2.room(*r)
    for x in (19, 20): v2.edge(x, 0)
    v2.finish()
    v2.g[27][5] = LADDER_DOWN
    v2.scatter(BOULDER, 16); v2.scatter(STALAG, 12); v2.scatter(CRYSTAL, 6)
    return v1, v2

# ---------- 3. まよいやしき（間取り） ----------
#  #=やみ  W=かべ  .=いたの ま  t=たたみ  c=ろうそく  w=くものす  s=ふすま  h=ひとだま
#  M=出口の マット  U=のぼり かいだん  D=くだり かいだん  i=どうぐ  T=トレーナー  G=ふしぎな 女の子  B=ふるい かがみ
MANSION_1F = [
    "########################",
    "#WWWWWWWWWW##WWWWWWWWWW#",
    "#c..tttt..W##w.....U..c#",
    "#...tttt..W##..........#",
    "#.i.tttt..W##...T....s.#",
    "#..T......WWWW..WWWW...#",
    "#w....h..........h.....#",
    "#WWWW..WWWWWWWW..WWWWWW#",
    "#c........W...........c#",
    "#.tttt....W..tttttt....#",
    "#.tttt..G.W..tttttt..i.#",
    "#.tttt....W..tttttt....#",
    "#.........s............#",
    "#WWWWWWW....WWWWWWWWWWW#",
    "#c.....h....h.........c#",
    "#......................#",
    "############M###########",
]
MANSION_2F = [
    "########################",
    "#WWWWWWWWWWWWWWWWWWWWWW#",
    "#c....W.....B.....W...c#",
    "#.....W...tttt....W....#",
    "#..i..W...tttt....W.T..#",
    "#.....W...........W....#",
    "#WW..WWWWWW...WWWWWW..W#",
    "#w.....h...........h..w#",
    "#..T...................#",
    "#WWWWWW..WWWWWW..WWWWWW#",
    "#c...tttt....W.........#",
    "#....tttt....W....i....#",
    "#....tttt....W.........#",
    "#........h...s......D..#",
    "########################",
]
M_LEGEND = {'#': (VOID, -1), 'W': (M_WALL, -1), '.': (BOARDS, -1), 't': (TATAMI, -1), 'c': (BOARDS, CANDLE),
            'w': (BOARDS, COBWEB), 's': (BOARDS, SCREEN), 'h': (BOARDS, HITODAMA), 'M': (MAT, -1),
            'U': (BOARDS, STAIR_UP), 'D': (BOARDS, STAIR_DN), 'i': (BOARDS, -1), 'T': (BOARDS, -1), 'G': (BOARDS, -1), 'B': (TATAMI, -1)}

def mansion_map(plan):
    h, w = len(plan), len(plan[0])
    assert all(len(r) == w for r in plan), [len(r) for r in plan]
    g = [[VOID] * w for _ in range(h)]; o = [[-1] * w for _ in range(h)]; marks = {}
    for y, row in enumerate(plan):
        for x, ch in enumerate(row):
            gg, oo = M_LEGEND[ch]
            g[y][x], o[y][x] = gg, oo
            marks.setdefault(ch, []).append((x, y))
            if ch == 'U': o[y - 1][x] = STAIR_UP_TOP
            if ch == 'D': o[y - 1][x] = STAIR_DN_TOP
    return g, o, marks

# ---------- トレーナー・どうぐ・ぬし ----------
TRAINER_DATA = [
    (401, 'やまおとこ ガンジ', 'hiker', 700, 'やまの おとこは いわより かたい！', 'いわが くだけた……', '18:14|74:14|19:16', 'もう いっぽん いくか！', 'そうか'),
    (402, 'やまおとこ イワオ', 'hiker', 720, 'どうくつの おくは まっくらだぞ', 'てらして くれて ありがとうよ', '89:15|23:15|35:16', 'また しょうぶ するか？', 'うむ'),
    (403, 'こうざんの むすめ アカネ', 'miner', 680, 'すいしょうを ほりに きたの！', 'すいしょうより きれいな しょうぶ だった', '23:16|35:16', 'もういっかい ほって みる？', 'またね'),
    (404, 'やまおとこ ドンタ', 'hiker', 760, 'カミシロタウンは もう すぐだ。そのまえに いっしょうぶ！', 'みちを あけよう', '74:17|19:17', 'またか！　よし こい！', 'ふむ'),
    (405, 'スキーヤー ユキ', 'skier', 1100, 'ゆきの うえなら まけないわ！', 'すべって ころんじゃった', '52:23|54:23', 'もう ひとすべり どう？', 'ざんねん'),
    (406, 'やまおとこ ホクト', 'hiker', 1150, 'さむさに まけない からだを みせてやる', 'からだが ひえて しまった……', '55:24|74:24', 'あたたまったぞ！　もういちど！', 'そうか'),
    (407, 'アイスクライマー カナタ', 'climber', 1300, 'こおりの かべを のぼるより しょうぶの ほうが あつい！', 'てっぺんは まだ とおいな', '109:26|52:27', 'もういちど のぼって みるか？', 'また こんど'),
    (408, 'スキーヤー シロウ', 'skier_m', 1350, 'おくには ねむる けものが いるらしいぜ', 'その つよさなら おこしても だいじょうぶ かもな', '54:27|55:28', 'もう いっぽん すべるか？', 'じゃあな'),
    (409, 'きもだめしの しょうねん タロウ', 'kid', 900, 'こ こわくなんか ないぞ！', 'うわあああ！　いま なにか うごいた！', '29:24|50:24', 'もう いっかい……　いっしょに いて くれる？', 'ひとりに しないでよお'),
    (410, 'れいばいし オババ', 'medium', 1400, 'この やしきには まよった たましいが たくさん おる……', 'おまえさんには たましいの こえが きこえぬか', '31:26|108:26|48:27', 'たましいが もういちど よんで おる……', 'そうかい'),
    (411, 'れいばいし ミコト', 'medium_y', 1450, 'うしろに……　だれか いますよ', 'ふふ　じょうだんです', '44:27|29:28', 'また あいましたね……', 'そうですか'),
    (412, 'やしきの あるじ ゲンサイ', 'ghost_master', 3000, 'わが やしきに なんの ようだ……', 'ひさしぶりに たのしかったぞ……', '30:30|108:30|32:32', 'また あそびに こい……', 'さらばだ'),
    (413, 'エリートトレーナー カイト', 'ace_m', 4200, 'ここまで きたなら ほんものだ。ためさせて もらう', 'きみなら 大宮殿でも やれるさ', '20:42|61:42|47:43', 'もういちど たのむ', 'そうか'),
    (414, 'エリートトレーナー サクラ', 'ace_f', 4200, 'チャンピオンロードを ぬけた ものだけが 大宮殿へ いけるのよ', 'みごと！　すすみなさい', '78:42|92:42|110:43', 'また しょうぶ してくれる？', 'またね'),
    (415, 'からておう ゴウ', 'karate', 4000, 'おす！　こぶしで かたれ！', 'おす……　まいった！', '59:43|102:42|43:42', 'おす！　もういっぽん！', 'おす'),
    (416, 'ベテラン ムサシ', 'veteran', 4600, 'わしも むかしは この みちを ぬけたものじゃ', 'わかいとは すばらしい', '65:43|75:43|28:43', 'もう いっせん どうじゃ', 'ほっほっ'),
    (417, 'エリートトレーナー ルナ', 'ace_f2', 4800, 'つきの ひかりが あなたの まけを つげているわ', 'わたしの よみが はずれた……', '97:44|84:43|45:44', 'もう いちど うらなって あげる', 'さようなら'),
    (418, 'エリートトレーナー ジン', 'ace_m2', 5000, 'さいごの かべだ。こえて いけ！', 'いけ！　大宮殿は すぐ そこだ！', '63:44|100:44|113:45', 'ふたたび たたかおう', 'いつでも まってるぞ'),
]
NPC_STYLES = {
    'hiker': dict(hair='short', hair_c=(60, 44, 36), beard=True, mustache=True, hat='bucket', hat_c=(120, 100, 70), top_c=(170, 80, 50),
                  outfit='vest', vest_c=(110, 86, 56), lower='pants', lower_c=(90, 80, 64), shoe=(70, 50, 34), blush=False),
    'miner': dict(female=True, hair='pony', hair_c=(150, 70, 40), hat='bucket', hat_c=(230, 190, 60), top_c=(220, 140, 60),
                  outfit='vest', vest_c=(90, 90, 110), lower='pants', lower_c=(80, 80, 100), shoe=(60, 50, 40)),
    'skier': dict(female=True, hair='pony', hair_c=(80, 50, 40), glasses=True, cap=True, accent2=(230, 70, 120), top_c=(240, 90, 140),
                  outfit='jacket', lower='pants', lower_c=(60, 60, 90), shoe=(240, 240, 250)),
    'skier_m': dict(hair='spiky', hair_c=(40, 40, 50), glasses=True, cap=True, accent2=(60, 140, 230), top_c=(60, 140, 230),
                    outfit='jacket', lower='pants', lower_c=(50, 50, 70), shoe=(240, 240, 250), blush=False),
    'climber': dict(hair='short', hair_c=(90, 60, 40), cap=True, accent2=(250, 180, 40), top_c=(250, 180, 40), outfit='jacket',
                    lower='pants', lower_c=(70, 90, 120), shoe=(60, 60, 60), rod=True, blush=False),
    'kid': dict(child=True, hair='short', hair_c=(40, 32, 30), top_c=(250, 250, 250), outfit='stripe', accent=(70, 110, 200),
                lower='shorts', lower_c=(60, 60, 80), shoe=(200, 60, 60)),
    'medium': dict(female=True, hair='bun', hair_c=(220, 220, 226), veil=False, top_c=(90, 60, 110), outfit='kimono',
                   lower='hakama', lower_c=(60, 40, 80), accent2=(150, 110, 180), staff=True, shoe=(60, 50, 50), blush=False),
    'medium_y': dict(female=True, hair='long', hair_c=(20, 20, 28), top_c=(244, 244, 244), outfit='kimono', lower='hakama',
                     lower_c=(190, 40, 50), accent2=(190, 40, 50), shoe=(60, 50, 50)),
    'ghost_master': dict(hair='bald_old', hair_c=(200, 200, 210), mustache=True, beard=True, top_c=(40, 36, 56), outfit='noble',
                         accent=(150, 120, 200), accent2=(90, 200, 220), cape=(30, 26, 44), lower='long', lower_c=(30, 26, 44),
                         shoe=(20, 20, 30), cane=True, blush=False),
    'ace_m': dict(hair='spiky', hair_c=(40, 40, 60), top_c=(40, 60, 120), outfit='jacket', accent2=(240, 200, 70), lower='pants',
                  lower_c=(30, 30, 40), shoe=(30, 30, 40), blush=False),
    'ace_m2': dict(hair='short', hair_c=(120, 40, 40), top_c=(150, 30, 40), outfit='jacket', accent2=(250, 250, 250), lower='pants',
                   lower_c=(30, 30, 40), shoe=(30, 30, 40), cape=(150, 30, 40), blush=False),
    'ace_f': dict(female=True, hair='long', hair_c=(230, 150, 180), top_c=(250, 230, 240), outfit='noble', accent=(240, 120, 160),
                  accent2=(240, 120, 160), lower='skirt', lower_c=(240, 120, 160), shoe=(200, 80, 120)),
    'ace_f2': dict(female=True, hair='bob', hair_c=(60, 60, 110), top_c=(50, 50, 100), outfit='dress', accent=(240, 230, 140),
                   lower='long', lower_c=(50, 50, 100), shoe=(30, 30, 60)),
    'karate': dict(hair='spiky', hair_c=(30, 26, 26), headband=True, accent2=(210, 40, 40), top_c=(246, 246, 240), outfit='kimono',
                   lower='hakama', lower_c=(246, 246, 240), shoe=(220, 190, 150), blush=False),
    'veteran': dict(hair='short', hair_c=(170, 170, 176), mustache=True, top_c=(80, 90, 70), outfit='jacket', accent2=(200, 170, 80),
                    lower='pants', lower_c=(60, 64, 54), shoe=(50, 40, 34), blush=False),
}

# ステージごとの 中身：トレーナー (x, y, ID, 向き, 視線)・どうぐ (x, y, 道具, 個数, 名前)
CONTENT = {
    28: dict(trainers=[(20, 20, 401, 'DOWN', 3), (34, 8, 404, 'LEFT', 3)], items=[(34, 20, 2, 2, 'じょうやくそう'), (5, 25, 13, 2, 'るりの宝珠')]),
    29: dict(trainers=[(18, 12, 402, 'DOWN', 3), (28, 17, 403, 'LEFT', 3)], items=[(6, 4, 17, 1, 'めざめのいし'), (20, 23, 9, 1, 'いのちのめぶき')]),
    49: dict(trainers=[(16, 9, 405, 'DOWN', 3), (32, 12, 406, 'LEFT', 3)], items=[(22, 24, 20, 2, 'しょうがゆ'), (8, 23, 14, 2, 'こうぎょくの宝珠')]),
    57: dict(trainers=[(10, 15, 407, 'UP', 3), (24, 9, 408, 'LEFT', 3)], items=[(3, 4, 3, 2, 'せんねんやくそう'), (31, 14, 10, 1, 'よみがえりのはな')]),
    58: dict(trainers=[], items=[(15, 6, 4, 1, 'りゅうのしずく')]),
    79: dict(trainers=[(20, 22, 413, 'DOWN', 3), (8, 12, 415, 'UP', 3), (33, 14, 414, 'LEFT', 3)],
             items=[(4, 28, 4, 2, 'りゅうのしずく'), (37, 26, 10, 2, 'よみがえりのはな')]),
    80: dict(trainers=[(17, 16, 416, 'DOWN', 3), (30, 12, 417, 'RIGHT', 3), (25, 8, 418, 'DOWN', 3)],
             items=[(4, 18, 14, 3, 'こうぎょくの宝珠'), (37, 6, 3, 3, 'せんねんやくそう'), (38, 29, 11, 2, 'わざのおこう')]),
}

# バトルの 背景 → 戦闘に 入るときの 演出（BattleBackground.csv の 4列め）
BG_INTRO = {'bg_cave': 'DUST', 'bg_victory': 'DUST', 'bg_snow': 'SNOW', 'bg_icecave': 'SNOW', 'bg_mansion': 'GHOST'}
STAGE_INFO = {   # ID: (ファイル名, 地名, バトルの 背景)
    28: ('iwane_cave_1f', 'イワネの どうくつ', 'bg_cave'), 29: ('iwane_cave_b1f', 'イワネの どうくつ B1F', 'bg_cave'),
    49: ('shirogane_snowfield', 'しろがね雪原', 'bg_snow'), 57: ('ice_cave', 'こおりの どうくつ', 'bg_icecave'),
    58: ('ice_cave_deep', 'こおりの どうくつの おく', 'bg_icecave'),
    59: ('mayoi_mansion_1f', 'まよいやしき', 'bg_mansion'), 69: ('mayoi_mansion_2f', 'まよいやしき 2F', 'bg_mansion'),
    79: ('victory_road_1f', 'チャンピオンロード', 'bg_victory'), 80: ('victory_road_2f', 'チャンピオンロード 2F', 'bg_victory'),
}
ENCOUNTERS = {   # ステージ: (チップ, 出やすさ%, [(図鑑, 重み, 下, 上)])
    28: (CAVE_FLOOR, 8, [(18, 25, 12, 15), (35, 25, 12, 15), (23, 15, 12, 15), (89, 12, 13, 15), (19, 4, 16, 17), (64, 2, 14, 15)]),
    29: (CAVE_FLOOR, 9, [(35, 28, 13, 17), (18, 20, 13, 16), (23, 20, 13, 17), (89, 15, 14, 17), (24, 3, 20, 20), (36, 2, 22, 22)]),
    49: (SNOW_GRASS, 12, [(52, 25, 22, 26), (54, 20, 22, 26), (109, 20, 22, 26), (55, 10, 22, 27), (53, 3, 30, 31), (98, 1, 30, 31)]),
    57: (ICE, 9, [(109, 25, 25, 30), (52, 20, 25, 29), (55, 20, 25, 30), (54, 10, 25, 28), (53, 8, 30, 31), (110, 4, 32, 33), (98, 2, 30, 33)]),
    59: (BOARDS, 9, [(29, 25, 24, 28), (31, 22, 24, 28), (108, 15, 24, 28), (50, 15, 24, 28), (111, 10, 24, 28), (30, 3, 26, 28)]),
    69: (BOARDS, 10, [(31, 22, 26, 30), (29, 18, 26, 30), (108, 18, 26, 30), (44, 15, 26, 30), (48, 12, 26, 30), (30, 8, 26, 30), (32, 2, 30, 31)]),
    79: (CAVE_FLOOR, 9, [(20, 18, 38, 42), (36, 18, 38, 42), (90, 15, 38, 42), (28, 12, 38, 42), (65, 10, 38, 42), (75, 10, 38, 42), (59, 5, 38, 42), (98, 2, 40, 42)]),
    80: (CAVE_FLOOR, 10, [(20, 18, 40, 45), (36, 16, 40, 45), (90, 15, 40, 45), (28, 12, 40, 45), (65, 12, 40, 45), (61, 10, 40, 45), (59, 6, 40, 45), (113, 1, 45, 46)]),
}

SCRIPTS = {
    'cave_sign.txt': "// 4ばんどうろ\n#かんばん\nこの さき イワネの どうくつ\\nぬけると カミシロタウン\n",
    'snow_sign.txt': "// 12ばんどうろの 東\n#かんばん\nこの さき しろがね雪原\\nさむさに ちゅうい！\n",
    'mansion_sign.txt': "// 13ばんどうろの やしき\n#かんばん\n……まよいやしき……\\n（もじが かすれて よめない）\n",
    'ghost_girl.txt': """// まよいやしきの ふしぎな 女の子（1回だけ）
#女の子
……あなた　わたしが みえるの？
#女の子
2かいの ふるい かがみには　ちかづかないでね……
#ナレーション
ふりかえると　女の子の すがたは なかった……
""",
    'mansion_mirror.txt': """// まよいやしきの ふるい かがみ：レイスロード（Lv33）
#ナレーション
ふるい かがみに　くらい かげが うつっている……
#ナレーション
かげが　かがみから ぬけだしてきた！
@battle 32 33
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
かげは まだ かがみの なかで わらっている……
@jump fin
*caught
@on mansion_mirror_done
#ナレーション
やしきの ぬし レイスロードを つかまえた！
@jump fin
*beat
@on mansion_mirror_done
#ナレーション
かげは　くろい けむりに なって きえた……\\nかがみは もう なにも うつしていない。
@jump fin
*lost
#ナレーション
……きが つくと　ろうそくの あかりが やさしく ゆれていた。
@heal
*fin
""",
    'ice_beast.txt': """// こおりの どうくつの おく：ふゆの けもの フユゴモリ（Lv50）
#ナレーション
ぶあつい こおりの なかで　なにかが ねむっている……
#ナレーション
こおりに ひびが はいった！　ふゆの けものが めを さました！
@battle 117 50
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
ふゆの けものは　また こおりの なかで めを とじた……
@jump fin
*caught
@on fuyugomori_done
#ナレーション
ふゆの けもの フユゴモリを つかまえた！
@jump fin
*beat
@on fuyugomori_done
#ナレーション
フユゴモリは　ふぶきと ともに すがたを けした……
@jump fin
*lost
#ナレーション
……きが つくと　つめたい かぜが きずを いやして くれていた。
@heal
*fin
""",
}
def item_script(item, cnt, name):
    return "// おちている どうぐ\n@item %d %d\n#ナレーション\nどうぐを みつけた！\\n%sを %dこ ひろった！\n" % (item, cnt, name, cnt)

# ---------- 入り口の 加工（道路の マップを すこし かえる） ----------
def read_csv(path):
    return [[int(v) for v in l.split(',')] for l in open(path, encoding='cp932').read().split() if l]

def write_csv(path, rows):
    with open(path, 'wb') as f:
        f.write('\r\n'.join(','.join(str(v) for v in r) for r in rows).encode('cp932') + b'\r\n')

def cliff_with_mouth(sid, key, mouth_x, rows=3):
    """道路の 上の はしを がけに して、まんなかに どうくつの 入り口（入り口は (mouth_x+1, 2)）"""
    g = read_csv(MAPDIR + '%02d_%s.csv' % (sid, key)); o = read_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, key))
    w = len(g[0])
    for y in range(rows):
        for x in range(w):
            g[y][x] = CLIFF; o[y][x] = -1
    for r in range(2):
        for c in range(3):
            o[1 + r][mouth_x + c] = CAVE_MOUTH[r][c]
    g[2][mouth_x + 1] = GRASS
    for x in range(mouth_x, mouth_x + 3):                    # 入り口の 前は とおれるように
        if o[3][x] != -1: o[3][x] = -1
    write_csv(MAPDIR + '%02d_%s.csv' % (sid, key), g); write_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, key), o)
    return (mouth_x + 1, 2)

def mansion_on_route13():
    sid, key = 40, 'route13'
    g = read_csv(MAPDIR + '%02d_%s.csv' % (sid, key)); o = read_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, key))
    x0, y0 = 15, 10
    for y in range(y0 - 1, y0 + 6):
        for x in range(x0 - 1, x0 + 7):
            if 0 < x < len(g[0]) - 1:
                o[y][x] = -1; g[y][x] = GRASS
    for r in range(4):
        for c in range(5):
            o[y0 + r][x0 + c] = MANSION[r][c]
    door = (x0 + 2, y0 + 3)
    for x in range(13, door[0] + 1):                         # 道から 入り口まで
        g[y0 + 4][x] = SAND
    o[y0 + 4][x0 - 1] = -1
    write_csv(MAPDIR + '%02d_%s.csv' % (sid, key), g); write_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, key), o)
    return door

# ---------- データの 書き出し ----------
def read_lines(path):
    if not os.path.exists(path): return []
    return open(path, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n')

def write_lines(path, lines):
    while lines and lines[-1] == '': lines.pop()
    with open(path, 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))

def replace_section(path, new_lines):
    lines = read_lines(path)
    if MARK in lines:
        cut = lines.index(MARK); rest = lines[cut + 1:]
        nxt = next((i for i, l in enumerate(rest) if l.startswith('# ---- ') and l != MARK), len(rest))
        lines = lines[:cut] + rest[nxt:]
    while lines and lines[-1] == '': lines.pop()
    write_lines(path, lines + [MARK] + new_lines)

def main():
    f1, b1 = cave()
    sf, ic, dp = snow()
    v1, v2 = victory()
    m1g, m1o, m1 = mansion_map(MANSION_1F)
    m2g, m2o, m2 = mansion_map(MANSION_2F)
    maps = {28: (f1.g, f1.o), 29: (b1.g, b1.o), 49: (sf.g, sf.o), 57: (ic.g, ic.o), 58: (dp.g, dp.o),
            59: (m1g, m1o), 69: (m2g, m2o), 79: (v1.g, v1.o), 80: (v2.g, v2.o)}
    for sid, (g, o) in maps.items():
        for x, y, *_ in CONTENT.get(sid, {}).get('items', []) + CONTENT.get(sid, {}).get('trainers', []):
            o[y][x] = -1
        write_csv(MAPDIR + '%02d_%s.csv' % (sid, STAGE_INFO[sid][0]), g)
        write_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, STAGE_INFO[sid][0]), o)

    # 道路の 入り口
    r4_door = cliff_with_mouth(31, 'route4', 10)
    gr_door = cliff_with_mouth(43, 'grand_road', 10)
    m_door = mansion_on_route13()
    signs = [(31, 'route4', 8, 4, 'cave_sign.txt'), (39, 'route12', 20, 13, 'snow_sign.txt'), (40, 'route13', 13, 13, 'mansion_sign.txt')]
    for sid, key, x, y, _ in signs:
        o = read_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, key)); o[y][x] = 152
        write_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, key), o)

    replace_section(MAPDIR + 'StageList.csv', [
        '%d,%s%02d_%s.csv,%s%02d_%s_obj.csv,Data/Image/Map/mapchip1.png,64,64,10,%d,%s'
        % (sid, MAPDIR, sid, k, MAPDIR, sid, k, ROWS, name) for sid, (k, name, _) in sorted(STAGE_INFO.items())])

    W = []
    def both(a, b):
        W.append(a); W.append(b)
    # 1. どうくつ：4ばんどうろ ⇔ 1F 南 / 1F 北 ⇔ カミシロタウン 南 / はしご
    W.append((31,) + r4_door + (28, 20, 28))
    for x in (19, 20, 21): W.append((28, x, 29, 31, r4_door[0], r4_door[1] + 1))
    for i, x in enumerate((30, 31)):
        both((28, x, 0, 3, 15 + i, 34), (3, 15 + i, 35, 28, x, 1))
    both((28, 6, 8, 29, 5, 20), (29, 4, 20, 28, 6, 9))           # L1 ⇔ U1
    both((28, 16, 5, 29, 30, 5), (29, 30, 4, 28, 16, 6))         # L2 ⇔ U2
    # 2. 雪山：12ばんどうろ 東 ⇔ 雪原 西 / こおりの どうくつ / おく
    for i in range(3):
        both((39, 23, 14 + i, 49, 1, 13 + i), (49, 0, 13 + i, 39, 22, 14 + i))
    W.append((49, 34, 4, 57, 18, 26))
    for x in (17, 18, 19): W.append((57, x, 27, 49, 34, 5))
    both((57, 31, 4, 58, 10, 11), (58, 10, 12, 57, 31, 5))
    # 3. やしき
    (mx, my) = m1['M'][0]
    both((40,) + m_door + (59, mx, my - 1), (59, mx, my, 40, m_door[0], m_door[1] + 1))
    (ux, uy), (dx_, dy_) = m1['U'][0], m2['D'][0]
    both((59, ux, uy, 69, dx_ - 1, dy_), (69, dx_, dy_, 59, ux - 1, uy))
    # 5. チャンピオンロード：グランドロード ⇔ 1F 南 / はしご / 2F 北 ⇔ 大宮殿
    W.append((43,) + gr_door + (79, 20, 30))
    for x in (19, 20, 21): W.append((79, x, 31, 43, gr_door[0], gr_door[1] + 1))
    both((79, 22, 12, 80, 6, 27), (80, 5, 27, 79, 22, 13))
    for i, x in enumerate((19, 20)):
        both((80, x, 0, 5, 10 + i, 24), (5, 10 + i, 25, 80, x, 1))
    replace_section(MAPDIR + 'WarpList.csv', [','.join(str(v) for v in w) for w in W])

    # イベント
    for name, text in SCRIPTS.items():
        with open(STORY + name, 'wb') as f: f.write(text.replace('\n', '\r\n').encode('cp932'))
    ev, eid = [], 4000
    def add(sid, x, y, trig, cond, script, once, image=''):
        nonlocal eid
        ev.append('%d,%d,%d,%d,%s,%s,%s,%d,%s' % (eid, sid, x, y, trig, cond, script, once, image)); eid += 1
    for sid, key, x, y, script in signs:
        add(sid, x, y, 'ACTION', '', STORY + script, 0)
    for sid, c in sorted(CONTENT.items()):
        for n, (x, y, item, cnt, nm) in enumerate(c['items']):
            path = STORY + 'dungeon_item_%d_%d.txt' % (sid, n + 1)
            with open(path, 'wb') as f: f.write(item_script(item, cnt, nm).replace('\n', '\r\n').encode('cp932'))
            add(sid, x, y, 'ACTION', '', path, 1, 'Data/Image/Event/item_ball.png')
    (gx, gy), (bx, by) = m1['G'][0], m2['B'][0]
    add(59, gx, gy, 'ACTION', '', STORY + 'ghost_girl.txt', 1, 'Data/Image/Character/Npc/girl.png@3x4')
    add(69, bx, by, 'ACTION', '!mansion_mirror_done', STORY + 'mansion_mirror.txt', 0, 'Data/Image/Event/old_mirror.png')
    add(58, 10, 5, 'ACTION', '!fuyugomori_done', STORY + 'ice_beast.txt', 0, 'Data/Image/Event/ice_block.png')
    replace_section('Data/CSVData/Event.csv', ev)

    # トレーナー
    spawn = []
    for sid, c in sorted(CONTENT.items()):
        for x, y, tid, d, s in c['trainers']:
            move = 'LOOK' if tid in (401, 402, 404, 406, 413, 414, 416, 417) else ('WANDER:2' if tid in (403, 405, 408) else '')
            spawn.append('%d,%d,%d,%d,%s,%d,%s' % (sid, x, y, tid, d, s, move))
    for (x, y), tid, d in zip(m1['T'], (410, 409), ('DOWN', 'RIGHT')):     # 間取りの T（上から じゅんに）
        spawn.append('59,%d,%d,%d,%s,3,%s' % (x, y, tid, d, 'LOOK' if tid == 410 else ''))
    for (x, y), tid, d, s in zip(m2['T'], (412, 411), ('DOWN', 'RIGHT'), (2, 3)):
        spawn.append('69,%d,%d,%d,%s,%d' % (x, y, tid, d, s))
    replace_section('Data/CSVData/TrainerSpawn.csv', spawn)
    replace_section('Data/CSVData/Trainer.csv', ['%d,%s,Data/Image/Character/Npc/%s.png@3x4,%d,%s,%s,%s,%s,%s' % t for t in TRAINER_DATA])
    import trainer_parties; trainer_parties.apply(quiet=True)   # 手持ちは Tools/trainer_parties.py の 表に そろえる
    try:
        import make_npc_sprites as npc
        for k, style in NPC_STYLES.items():
            npc.sheet(style).save('Data/Image/Character/Npc/%s.png' % k)
    except Exception as e:
        print('NPC の 絵を 作れませんでした:', e)
    make_event_images()

    enc = []
    for sid, (chip, rate, mons) in sorted(ENCOUNTERS.items()):
        for m, w, lo, hi in mons: enc.append('%d,%d,%d,%d,%d,%d,%d' % (sid, chip, rate, m, lo, hi, w))
    replace_section('Data/CSVData/EncounterList.csv', enc)
    replace_section('Data/CSVData/BattleBackground.csv',
                    ['%d,Data/Image/Battle/%s.png,%s,%s' % (sid, bg, name, BG_INTRO.get(bg, '')) for sid, (_, name, bg) in sorted(STAGE_INFO.items())])
    replace_section(MAPDIR + 'BlockList.csv', ['-1,%d' % n for n in BLOCKED])
    replace_section(MAPDIR + 'TileAnim.csv', ['LOOP,%d,12,130,131,132,133,134,135,136,137' % SNOW_GRASS,
                                              'STEP,%d,5,140,141,142,143' % SNOW_GRASS,
                                              'FRONT,%d,Data/Image/Map/snow_front.png' % SNOW_GRASS])
    return maps, dict(m1=m1, m2=m2, r4=r4_door, gr=gr_door, md=m_door)

def make_event_images():
    from PIL import Image
    d = 'Data/Image/Event/'
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0)); p = im.load()        # こおりの かたまり（フユゴモリ）
    for y in range(2, 31):
        for x in range(2, 30):
            if abs(x - 16) + abs(y - 18) * 0.8 < 15:
                c = (200, 236, 252) if x < 16 else (160, 210, 240)
                if abs(x - 16) + abs(y - 18) * 0.8 > 13.5: c = (70, 120, 170)
                if 12 < x < 20 and 12 < y < 24: c = (120, 140, 160)     # なかの かげ
                p[x, y] = c + (255,)
    im.save(d + 'ice_block.png')
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0)); p = im.load()        # ふるい かがみ
    for y in range(1, 31):
        for x in range(6, 26):
            edge = x in (6, 7, 24, 25) or y in (1, 2, 29, 30)
            c = (110, 80, 40) if edge else ((60, 64, 84) if (x + y) % 7 else (90, 96, 120))
            if not edge and ((x - 16) ** 2 + (y - 14) ** 2) < 20: c = (20, 16, 26)
            p[x, y] = c + (255,)
    im.save(d + 'old_mirror.png')

if __name__ == '__main__':
    main()
    print('ok')
