# そらをとぶ（マップ画面からの ワープ）の 表 Data/CSVData/FlyMap.csv を 作る
#   python Tools/make_fly_map.py   （Game フォルダで 実行。マップや ワープを かえたら 作りなおす）
import sys, collections, os
sys.path.insert(0, os.path.join(os.getcwd(), 'Tools'))
from make_region_maps import load_csv, read_lines, write_lines, MAPDIR
from PIL import Image

st = {}
for l in read_lines(MAPDIR + 'StageList.csv'):
    if l.startswith('#') or not l.strip(): continue
    c = l.split(','); st[int(c[0])] = (c[1], c[2], c[8] if len(c) > 8 else '')
block = set()
for l in read_lines(MAPDIR + 'BlockList.csv'):
    c = l.split(',')
    try:
        if int(c[0]) == -1: block.add(int(c[1]))
    except (ValueError, IndexError): pass
warps = collections.defaultdict(list)
for l in read_lines(MAPDIR + 'WarpList.csv'):
    c = l.split(',')
    try: w = [int(v) for v in c[:6]]
    except ValueError: continue
    if len(w) == 6: warps[w[0]].append(w)

# マップ画面が 読みこむ 画像（この 画像の ピクセルで 場所を 書く）
MAP_IMAGE = 'Data/Image/UI/Map/Map/map.png'

# ---------- ダンジョンの しるしを マップ画像に 描く ----------
# もとの 絵は Tools/map_base.png。そこに 森・洞窟・ピラミッドなどを 描いて map.png に 書きだす
# （マップの 絵を 描きなおす ときは map_base.png の ほうを なおして、この ツールを 動かす）
from PIL import ImageDraw
MAP_BASE = 'Tools/map_base.png'
ROAD = (209, 215, 42, 255)
INK = (0, 0, 0, 255)

def paint_dungeons():
    im = Image.open(MAP_BASE).convert('RGBA')
    d = ImageDraw.Draw(im)
    def blob(cx, cy, r, fill):
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=fill, outline=INK, width=2)

    # こもれびの もり（1ばんどうろと グランドシティの あいだ）：森の アイコン（もみの木 3本）
    d.rounded_rectangle((320, 192, 364, 233), 8, fill=(120, 190, 90, 255), outline=INK, width=2)
    def pine(cx, top, h, w, dark, light):
        d.rectangle((cx - 1, top + h, cx + 1, top + h + 4), fill=(96, 60, 30, 255))     # みき
        for i in range(3):                                                               # 3だんの 葉
            y0 = top + i * h // 3
            hw = w * (i + 2) // 4
            d.polygon([(cx, y0), (cx - hw, y0 + h // 2), (cx + hw, y0 + h // 2)], fill=dark, outline=INK)
            d.polygon([(cx, y0 + 1), (cx - hw // 2, y0 + h // 2 - 1), (cx, y0 + h // 2 - 1)], fill=light)
    pine(331, 202, 18, 9, (20, 104, 44, 255), (60, 150, 64, 255))
    pine(353, 202, 18, 9, (20, 104, 44, 255), (60, 150, 64, 255))
    pine(342, 196, 22, 11, (14, 88, 38, 255), (50, 140, 58, 255))

    # イワネの どうくつ（4ばんどうろと カミシロタウンの あいだ）：岩山に 黒い 入り口
    d.polygon([(572, 94), (577, 74), (588, 66), (599, 74), (604, 94)], fill=(140, 96, 58, 255), outline=INK)
    d.line([(572, 94), (604, 94)], fill=INK, width=2)
    d.polygon([(580, 72), (588, 67), (596, 72), (592, 75), (584, 75)], fill=(176, 130, 86, 255))
    d.pieslice((581, 80, 595, 104), 180, 360, fill=(20, 16, 12, 255))

    # ピラミッド（6ばんどうろの 西）
    d.rectangle((806, 183, 814, 190), fill=ROAD)
    d.polygon([(770, 192), (788, 158), (806, 192)], fill=(232, 196, 104, 255), outline=INK)
    d.polygon([(788, 158), (806, 192), (790, 192)], fill=(196, 152, 70, 255))
    d.line([(770, 192), (788, 158), (806, 192), (770, 192)], fill=INK, width=2)
    d.rectangle((785, 184, 791, 191), fill=(40, 28, 16, 255))

    # しろがね雪原（12ばんどうろの 東）と こおりの どうくつ
    d.rectangle((456, 499, 470, 507), fill=ROAD)
    d.rounded_rectangle((470, 482, 514, 524), 8, fill=(236, 244, 252, 255), outline=INK, width=2)
    d.polygon([(478, 518), (492, 492), (506, 518)], fill=(150, 190, 225, 255), outline=(60, 90, 140, 255))
    d.polygon([(486, 503), (492, 492), (498, 503), (492, 500)], fill=(255, 255, 255, 255))
    d.pieslice((487, 510, 497, 526), 180, 360, fill=(40, 70, 120, 255))

    # まよいやしき（13ばんどうろの 東）：むらさきの おやしき
    d.rectangle((709, 497, 722, 505), fill=ROAD)
    d.rectangle((724, 494, 748, 512), fill=(120, 92, 150, 255), outline=INK, width=2)
    d.polygon([(720, 495), (736, 481), (752, 495)], fill=(70, 50, 90, 255), outline=INK)
    for wx in (728, 741):
        d.rectangle((wx, 499, wx + 3, 503), fill=(250, 230, 120, 255))
    d.rectangle((734, 505, 738, 512), fill=(40, 26, 40, 255))

    # チャンピオンロード（グランドロードの おわりから 大宮殿まで）：岩の 道
    d.rectangle((1007, 216, 1031, 232), fill=(118, 108, 98, 255), outline=INK)
    for x, y in ((1011, 220), (1018, 227), (1025, 219), (1014, 229), (1028, 228)):
        d.rectangle((x, y, x + 2, y + 1), fill=(70, 62, 56, 255))
    d.pieslice((1007, 219, 1017, 239), 180, 360, fill=(20, 16, 12, 255), outline=INK)   # 洞窟の 入り口
    im.save(MAP_IMAGE)
paint_dungeons()

R = lambda *r: [r]
PLACES = [
    # 種類, ステージ, 四角（左, 上, 右, 下）, 色（画像に ない 道だけ。いまは なし）
    ('TOWN', 0, R(123, 186, 168, 228), ''),       # シモウミタウン
    ('TOWN', 16, R(370, 190, 418, 235), ''),      # グランドシティ
    ('TOWN', 3, R(565, 21, 608, 64), ''),         # カミシロタウン
    ('TOWN', 17, R(804, 105, 849, 148), ''),      # サラウンドタウン
    ('TOWN', 19, R(586, 248, 633, 294), ''),      # トモノタウン
    ('TOWN', 18, R(738, 250, 786, 296), ''),      # サニーシティ
    ('TOWN', 20, R(280, 441, 324, 487), ''),      # イヨカゼシティ
    ('TOWN', 23, R(677, 408, 728, 455), ''),      # セトカシティ
    ('TOWN', 21, R(426, 558, 469, 599), ''),      # ブレイドタウン
    ('TOWN', 22, R(671, 554, 714, 594), ''),      # ワルツタウン
    ('TOWN', 24, R(917, 398, 969, 447), ''),      # せきしょの町
    ('SPOT', 5, R(1031, 211, 1059, 238), ''),     # 大宮殿
    ('ROUTE', 1, R(168, 203, 317, 222), ''),
    ('ROUTE', 2, R(418, 204, 475, 224), ''),
    ('ROUTE', 30, R(475, 204, 753, 224), ''),
    ('ROUTE', 31, R(578, 96, 598, 204), ''),
    ('ROUTE', 32, R(753, 204, 831, 224), ''),
    ('ROUTE', 33, R(814, 148, 831, 204), ''),
    ('ROUTE', 34, R(753, 224, 769, 250), ''),
    ('ROUTE', 35, R(633, 266, 738, 285), ''),
    ('ROUTE', 36, R(475, 224, 495, 441), ''),
    ('ROUTE', 37, R(515, 224, 534, 301), ''),
    ('SEA', 45, [(514, 302, 535, 400), (515, 401, 534, 441)], ''),
    ('ROUTE', 38, R(324, 441, 677, 455), ''),
    ('ROUTE', 39, R(435, 455, 456, 558), ''),
    ('ROUTE', 40, R(690, 455, 709, 554), ''),
    ('ROUTE', 41, R(728, 420, 917, 436), ''),
    ('ROUTE', 42, R(753, 296, 769, 420), ''),
    ('ROUTE', 43, [(940, 309, 954, 398), (940, 300, 1007, 309), (996, 220, 1007, 300)], ''),
    ('SEA', 44, [(130, 228, 153, 456), (153, 441, 280, 456)], ''),
    # ダンジョン（SPOT：マップに 出るが、そらをとぶ では 行けない）
    ('SPOT', 26, R(318, 190, 366, 235), ''),                          # こもれびの もり
    ('SPOT', 28, R(572, 66, 604, 95), ''),                            # イワネの どうくつ
    ('SPOT', 46, [(770, 158, 806, 192), (806, 183, 814, 190)], ''),   # ピラミッド
    ('SPOT', 49, [(470, 482, 514, 524), (456, 499, 470, 507)], ''),   # しろがね雪原
    ('SPOT', 59, [(720, 481, 752, 512), (709, 497, 720, 505)], ''),   # まよいやしき
    ('SPOT', 79, R(1007, 216, 1031, 232), ''),                        # チャンピオンロード
]
place_ids = {p[1] for p in PLACES}

# ---------- 場所ごとの マスク（地図の どの ピクセルが その 場所か。ふちの にじみも ふくむ） ----------
MASK_DIR = 'Data/Image/UI/Map/Map/mask/'
def make_masks():
    src = Image.open(MAP_IMAGE).convert('RGBA')
    px = src.load()
    W, H = src.size
    def is_feature(c):
        # 陸の みどりと 海（とうめい・黒）では ない ＝ 町・道・水道と その ふち
        if c[3] == 0 or (c[0] < 20 and c[1] < 20 and c[2] < 20):
            return False
        return not (c[0] < 25 and 160 <= c[1] <= 190 and c[2] < 25)
    owner = {}
    GROW = 3
    for kind, sid, rects, col in PLACES:
        for (x1, y1, x2, y2) in rects:
            for y in range(max(0, y1 - GROW), min(H, y2 + GROW + 1)):
                for x in range(max(0, x1 - GROW), min(W, x2 + GROW + 1)):
                    if not is_feature(px[x, y]):
                        continue
                    d = max(x1 - x, x - x2, y1 - y, y - y2, 0)       # 四角からの きょり（中は 0）
                    owner.setdefault((x, y), []).append((d, sid))
    pixels = {}
    for xy, cands in owner.items():
        best = min(d for d, _ in cands)
        for d, sid in cands:
            if d == best:                                        # 中なら 重なる 場所 ぜんぶ、外なら いちばん 近い 場所
                pixels.setdefault(sid, []).append(xy)
    os.makedirs(MASK_DIR, exist_ok=True)
    info = {}
    for sid, pts in pixels.items():
        xs = [x for x, _ in pts]; ys = [y for _, y in pts]
        x0, y0 = min(xs), min(ys)
        m = Image.new('RGBA', (max(xs) - x0 + 1, max(ys) - y0 + 1), (0, 0, 0, 0))
        mp = m.load()
        for (x, y) in pts:
            mp[x - x0, y - y0] = (255, 255, 255, 255)
        path = MASK_DIR + '%d.png' % sid
        m.save(path)
        info[sid] = (path, x0, y0)
    return info
MASKS = make_masks()

def layers(sid):
    g = load_csv(st[sid][0])
    o = load_csv(st[sid][1]) if st[sid][1] else [[-1] * len(g[0]) for _ in g]
    return g, o

def walkable(sid, x, y):
    g, o = layers(sid)
    if not (0 <= y < len(g) and 0 <= x < len(g[0])): return False
    return g[y][x] not in block and (o[y][x] < 0 or o[y][x] not in block)

# ---------- 道路・すいどう：はじめて 入る ところ ----------
# はじまりの町（自分の 家の 前）から 歩いて、それぞれの 道路に いちばん はじめに 入る 出入り口を さがす。
# とんだ ときは その 出入り口から 入った すぐの マスに 立つ
def first_entries():
    cache = {}
    def lay(sid):
        if sid not in cache:
            cache[sid] = layers(sid)
        return cache[sid]
    def ok(sid, x, y):
        if sid not in st: return False
        g, o = lay(sid)
        if not (0 <= y < len(g) and 0 <= x < len(g[0])): return False
        return g[y][x] not in block and (o[y][x] < 0 or o[y][x] not in block)
    wmap = {}
    for src, ws in warps.items():
        for w in ws:
            wmap[(w[0], w[1], w[2])] = (w[3], w[4], w[5])
    start = (0, 4, 6)
    seen = {start}
    q = collections.deque([start])
    entry = {}
    while q:
        cur = q.popleft()
        nexts = []
        if cur in wmap:
            nexts.append(wmap[cur])
        sid, x, y = cur
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nexts.append((sid, x + dx, y + dy))
        for n in nexts:
            if n in seen or not ok(*n):
                continue
            seen.add(n)
            if n[0] != sid and n[0] not in entry:
                entry[n[0]] = (n[1], n[2])          # この ステージに はじめて 入った マス
            q.append(n)
    return entry
ENTRY = first_entries()

ROADS = set(range(0, 26)) | {33} | set(range(200, 297)) | set(range(350, 358))
def land_tile(sid):
    if sid == 0:
        return (4, 6)                                   # 自分の 家の 前
    if sid == 5:
        return (10, 23)                                 # 大宮殿の 入り口
    if sid in ENTRY and sid in (26, 28, 46, 49, 59, 79):
        return ENTRY[sid]                               # ダンジョン：はじめて 入る マス
    # 町：回復の 聖堂の 前（聖堂の 中から 外へ 出る ワープの 行き先）
    for chapel in list(range(60, 69)) + [8]:
        for w in warps.get(chapel, []):
            if w[3] == sid:
                return (w[4], w[5])
    # 道路・すいどう：はじめて 入る 出入り口の すぐ 内がわ
    if sid in ENTRY:
        return ENTRY[sid]
    # 歩いて 入れない ところ（波乗りが いる すいどう）は、まんなかに いちばん 近い 歩ける マス
    g, o = layers(sid)
    H, W = len(g), len(g[0])
    best = None
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            if not (g[y][x] not in block and (o[y][x] < 0 or o[y][x] not in block)):
                continue
            d = abs(x - W / 2) + abs(y - H / 2) + (0 if g[y][x] in ROADS else 20) + (0 if g[y][x] not in (6, 7, 8, 16, 17, 18) else 999)
            if best is None or d < best[0]:
                best = (d, x, y)
    return best[1], best[2]

# 建物の 中 → どの 場所に いることに するか（ワープを たどって いちばん 近い 場所）
def parent_of(sid):
    seen = {sid}; q = collections.deque([sid])
    while q:
        s = q.popleft()
        for w in warps.get(s, []):
            d = w[3]
            if d in place_ids: return d
            if d not in seen: seen.add(d); q.append(d)
    return -1

lines = [
    '#種類,ステージID,名前,着地X,着地Y,マップの四角,色,マスク画像,マスクX,マスクY',
    '#  そらをとぶ（マップ画面の ワープ）の 表。Tools/make_fly_map.py で 作りなおせる',
    '#  種類 … TOWN（町）/ ROUTE（道路）/ SEA（すいどう）/ SPOT（とくべつな 場所）。とべるのは 行ったことの ある TOWN と ROUTE だけ',
    '#         （デバッグビルドで L を おすと、ぜんぶの 場所に とべる）',
    '#  着地X,Y … とんだ ときに 立つ マス',
    '#  マップの四角 … マップ画像（Data/Image/UI/Map/Map/map.png）の ピクセルで 書いた 場所。左:上:右:下 を / で つなぐ（道は 何本かの 四角で あらわせる）',
    '#  色 … マップ画像に 描いていない 道だけ、ゲームが この色（RRGGBB）で 描く',
    '#  マスク画像,マスクX,マスクY … その 場所の ピクセル（白）。暗く したり 光らせたり するのに 使う（Tools/make_fly_map.py が 作る）',
    '#  INNER,ステージID,親のステージID … 建物の 中など。マップでは 親の 場所に いることに する',
]
for kind, sid, rects, col in PLACES:
    lx, ly = land_tile(sid)
    assert walkable(sid, lx, ly), (sid, lx, ly)
    mpath, mx, my = MASKS.get(sid, ('', 0, 0))
    lines.append('%s,%d,%s,%d,%d,%s,%s,%s,%d,%d' % (kind, sid, {46: 'ピラミッド'}.get(sid, st[sid][2]), lx, ly, '/'.join(':'.join(str(v) for v in r) for r in rects), col, mpath, mx, my))
lines.append(',')
for sid in sorted(st):
    if sid in place_ids: continue
    p = parent_of(sid)
    if p >= 0:
        lines.append('INNER,%d,%d' % (sid, p))
write_lines('Data/CSVData/FlyMap.csv', lines)
print('\n'.join(lines[8:]))
