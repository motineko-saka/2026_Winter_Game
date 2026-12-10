# パレス（宮殿）8つの 中を 作る
#   python Tools/make_region_maps.py の さいごで よばれる（Game フォルダで 実行）。これだけ 動かしても よい
#
#   どの パレスも：入り口 → クイズ1 → しかけ（前半）→ クイズ2 → しかけ（後半）＋手下 → クイズ3 → 主
#     グランドシティ … 風の 矢印（のると ながされる）           サラウンド … 流砂と すなどけい（流砂の ばしょが いれかわる）
#     サニー         … 光の 転移陣（ワープの 迷路）              トモノ     … 貝の スイッチで 水位が かわる
#     イヨカゼ       … ゆげの かべの 迷路と おんせん（回復）     ブレイド   … みがかれた 板の間（すべる床）
#     ワルツ         … ダンスの ステップ（お手本どおりに ふむ）   セトカ     … レシピの じゅんに 材料を いれる
#   しかけは 乱数で なんども 作って、とけるか しらべ、いちばん 歯ごたえの ある ものを つかう（毎回 同じ 結果）
import collections
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

MAPDIR = 'Data/Map/Mapcsv/'
STORY = 'Data/Story/'
CSVDIR = 'Data/CSVData/'
MARK = '# ---- パレス（Tools/make_palaces.py） ----'

W, H = 22, 36                 # パレスの 大きさ
GATES = (31, 18, 5)           # クイズの 門の 行（入り口に ちかい 順）。門は x=10
SEC_A = (19, 30)              # しかけ（前半）の 行
SEC_B = (6, 17)               # しかけ（後半）の 行
X0, X1 = 2, 19                # 中の 列
ENTRY_IN = [(10, H - 2), (11, H - 2)]     # 町から 入った ときに 立つ マス（make_region_maps.py が つかう）
ENTRY_EXIT = [(10, H - 1), (11, H - 1)]   # 町へ 出る マット

VOID, DOOR = 50, 59
POST_L, POST_R, TORCH, VASE, PILLAR_T, PILLAR_B = 733, 734, 195, 197, 34, 44
QUICKSAND = 992

# パレスの 内装の チップ（Tools/chips_palace.py）
ARROW = {'^': 1460, 'v': 1461, '<': 1462, '>': 1463}
ARROW_DIR = {1460: (0, -1), 1461: (0, 1), 1462: (-1, 0), 1463: (1, 0)}
CALM, VANE = 1464, 1465
SAND_FLOOR, PIT_DRY, GLASS, PALM, SAND_WALL, GLYPH_WALL, SUN_DISK, GLASS_FLIP = 1470, 1471, 1472, 1473, 1474, 1475, 1476, 1477
SUN_FLOOR, WARP_PAD, MIRROR, GLASS_WALL = 1480, 1481, 1482, 1483
AQUA, WATER, SHELL, CORAL, WET, WAVE_WALL, SHELL_ON = 1490, 1491, 1492, 1493, 1494, 1495, 1496
DECK, STEAM, SPRING, LANTERN, BAMBOO, SPRING_ROCK = 1500, 1501, 1502, 1503, 1504, 1505
TATAMI, POLISHED, ARMOR, BONSAI, SHOJI, KAKEJIKU, ARMOR_P = 1510, 1511, 1512, 1513, 1514, 1515, 1516
BALLROOM, STEP_R, STEP_B, STEP_Y, STEP_G, MIRROR_WALL, PIANO_L, PIANO_R, STAGE = 1520, 1521, 1522, 1523, 1524, 1525, 1526, 1527, 1528
KITCHEN, RECIPE, CAULDRON, BREAD, FISH, VEG, MUSH, SPICE, BANQUET = 1530, 1531, 1532, 1533, 1534, 1535, 1536, 1537, 1538

NEW_BLOCKED = [VANE, GLASS, PALM, SAND_WALL, GLYPH_WALL, GLASS_FLIP, MIRROR, GLASS_WALL, WATER, SHELL, CORAL, WAVE_WALL, SHELL_ON,
               STEAM, SPRING, LANTERN, BAMBOO, SPRING_ROCK, ARMOR, BONSAI, SHOJI, KAKEJIKU, ARMOR_P, MIRROR_WALL, PIANO_L, PIANO_R,
               RECIPE, CAULDRON, BREAD, FISH, VEG, MUSH, SPICE, BANQUET]

# ステージ: パレスID（Palace.csv）, ファイル名, いろ（じゅうたんの チップ）, 町, 床, かべ, かざりの かべ, しかけ
PALACES = {
    4:  dict(pid=1, key='kamishiro_palace', carpet=496, town=16, floor=190, wall=192, deco=192, gim='wind', theme='かぜ'),
    50: dict(pid=2, key='palace_sound', carpet=526, town=17, floor=SAND_FLOOR, wall=SAND_WALL, deco=GLYPH_WALL, gim='sand', theme='すな'),
    51: dict(pid=8, key='palace_sunny', carpet=706, town=18, floor=SUN_FLOOR, wall=GLASS_WALL, deco=GLASS_WALL, gim='warp', theme='ひかり'),
    52: dict(pid=3, key='palace_tomono', carpet=556, town=19, floor=AQUA, wall=WAVE_WALL, deco=WAVE_WALL, gim='water', theme='なみ'),
    53: dict(pid=6, key='palace_iyokaze', carpet=646, town=20, floor=DECK, wall=BAMBOO, deco=BAMBOO, gim='steam', theme='いやし'),
    54: dict(pid=5, key='palace_blade', carpet=616, town=21, floor=TATAMI, wall=SHOJI, deco=KAKEJIKU, gim='slide', theme='やいば'),
    55: dict(pid=7, key='palace_waltz', carpet=676, town=22, floor=BALLROOM, wall=MIRROR_WALL, deco=MIRROR_WALL, gim='dance', theme='まい'),
    56: dict(pid=4, key='palace_setoka', carpet=586, town=23, floor=KITCHEN, wall=193, deco=193, gim='cook', theme='うたげ'),
}


# =====================================================================
#                              マップ
# =====================================================================
class Palace:
    def __init__(self, sid, cfg, blocked):
        self.sid, self.c = sid, cfg
        self.pid = cfg['pid']
        self.g = [[VOID] * W for _ in range(H)]
        self.o = [[-1] * W for _ in range(H)]
        self.blocked_chips = blocked
        self.events = []          # (x, y, trigger, cond, script_name or text, once, image)
        self.scripts = {}         # ファイル名 → 本文
        self.warps = []           # (x, y, dx, dy) 同じ ステージ
        self.flag_tiles = []      # (x, y, cond, ground, obj)
        self.trainers = []        # (x, y, id, dir, sight)
        self.skeleton()

    # ---- 骨組み：玉座・クイズの 門・入り口 ----
    def skeleton(self):
        c, g, o = self.c, self.g, self.o
        F, WL, carpet = c['floor'], c['wall'], c['carpet']
        for y in range(1, H - 1):
            for x in range(X0, X1 + 1):
                g[y][x] = F
        o[0][10], o[0][11] = carpet + 2, carpet + 3                 # 玉座
        for x in range(X0, X1 + 1):
            g[1][x] = WL
        o[1][10], o[1][11] = carpet + 10, carpet + 11
        for x in (4, 7, 14, 17):
            o[1][x] = carpet + 1                                     # はた
        for y in (2, 3, 4):
            g[y][10] = g[y][11] = carpet
        o[2][6] = o[2][15] = TORCH
        o[4][3] = o[4][18] = VASE
        for gy in GATES:                                             # クイズの 門
            for x in range(X0, X1 + 1):
                g[gy][x] = WL
            g[gy][9], g[gy][10], g[gy][11] = POST_L, carpet, POST_R
            g[gy][5] = g[gy][15] = c['deco']
        for y in (H - 4, H - 3, H - 2):                              # 入り口の 広間
            g[y][10] = g[y][11] = carpet
        for x in (4, 17):
            o[H - 4][x], o[H - 3][x] = PILLAR_T, PILLAR_B
        o[H - 2][3] = o[H - 2][18] = VASE
        g[H - 1][10] = g[H - 1][11] = DOOR

    def put(self, x, y, ground=None, obj=None):
        if ground is not None:
            self.g[y][x] = ground
        if obj is not None:
            self.o[y][x] = obj

    def is_blocked_chip(self, x, y):
        return self.g[y][x] in self.blocked_chips or (self.o[y][x] >= 0 and self.o[y][x] in self.blocked_chips)

    def walkable(self, x, y):
        return 0 <= x < W and 0 <= y < H and not self.is_blocked_chip(x, y)

    def event(self, x, y, trigger, cond, script, once=0, image=''):
        self.events.append((x, y, trigger, cond, script, once, image))


# =====================================================================
#                     しかけの 床の 動き（エンジンと 同じ）
# =====================================================================
DIRS = [(0, -1), (0, 1), (-1, 0), (1, 0)]


def resolve(pal, x, y, d, extra, floor):
    """(x,y) に 入った あと 止まる マス。むげんに まわるなら None"""
    seen = set()
    while True:
        k = floor(x, y)
        if k is None:
            return (x, y)
        if k == 'SLIDE':
            nd = d
        else:
            nd = k
        if (x, y, nd) in seen:
            return None
        seen.add((x, y, nd))
        nx, ny = x + nd[0], y + nd[1]
        if not pal.walkable(nx, ny) or (nx, ny) in extra:
            return (x, y)
        x, y, d = nx, ny, nd


def loops_from(pal, x, y):
    """(x,y) から 矢印を たどって もとに もどって しまうか"""
    seen = set()
    while pal.g[y][x] in ARROW_DIR:
        if (x, y) in seen:
            return True
        seen.add((x, y))
        dx, dy = ARROW_DIR[pal.g[y][x]]
        if not pal.walkable(x + dx, y + dy):
            return False
        x, y = x + dx, y + dy
    return False


def moves_from(pal, pos, extra, floor, region=None):
    out = []
    for d in DIRS:
        nx, ny = pos[0] + d[0], pos[1] + d[1]
        if not pal.walkable(nx, ny) or (nx, ny) in extra:
            continue
        if region and not region(nx, ny):
            continue
        r = resolve(pal, nx, ny, d, extra, floor)
        if r is None:
            return None
        out.append(r)
    return out


def bfs_moves(pal, start, extra, floor, region=None):
    dist = {start: 0}
    q = collections.deque([start])
    while q:
        p = q.popleft()
        nxt = moves_from(pal, p, extra, floor, region)
        if nxt is None:
            return None
        for n in nxt:
            if n not in dist:
                dist[n] = dist[p] + 1
                q.append(n)
    return dist


def no_softlock(pal, start, dist, extra, floor, region):
    """とどく どこからでも 入り口へ もどれるか"""
    rev = collections.defaultdict(set)
    for p in dist:
        for n in moves_from(pal, p, extra, floor, region) or []:
            rev[n].add(p)
    back = {start}
    q = collections.deque([start])
    while q:
        p = q.popleft()
        for n in rev[p]:
            if n not in back:
                back.add(n)
                q.append(n)
    return all(p in back for p in dist)


def section_region(sec):
    return lambda x, y: X0 <= x <= X1 and sec[0] <= y <= sec[1]


# =====================================================================
#                         しかけ（前半・後半）
# =====================================================================
def gen_wind(pal, sec, seed, hard):
    """風の 矢印：入り口（下）から 出口（上の 門の 下）へ"""
    y0, y1 = sec
    entry, goal = (10, y1), (10, y0)
    region = section_region(sec)
    best = None
    rnd = random.Random(seed)
    order = [(x, y) for y in range(y0, y1) for x in range(X0, X1 + 1) if (x, y) not in (entry, goal)]
    for _ in range(300):
        cells = {}
        rnd.shuffle(order)
        for (x, y) in order:
            r = rnd.random()
            if r < 0.07:
                cells[(x, y)] = 'W'
                pal.put(x, y, pal.c['floor'], VANE)
            elif r < (0.62 if hard else 0.52):
                dirs = list('^v<>')
                rnd.shuffle(dirs)
                for ch in dirs:                   # 矢印が ぐるぐる まわらない 向きだけ おく
                    pal.put(x, y, ARROW[ch])
                    if not loops_from(pal, x, y):
                        cells[(x, y)] = ch
                        break
                    pal.put(x, y, pal.c['floor'])
        floor = lambda x, y: ARROW_DIR.get(pal.g[y][x]) if pal.g[y][x] in ARROW_DIR else None
        dist = bfs_moves(pal, entry, set(), floor, region)
        ok = dist is not None and goal in dist and no_softlock(pal, entry, dist, set(), floor, region)
        score = dist[goal] if ok else -1
        if ok and (best is None or score > best[0]) and score <= (30 if hard else 22):
            best = (score, dict(cells))
        for (x, y) in cells:
            pal.put(x, y, pal.c['floor'], -1)
    score, cells = best
    for (x, y), ch in cells.items():
        if ch == 'W':
            pal.put(x, y, pal.c['floor'], VANE)
        else:
            pal.put(x, y, ARROW[ch], -1)
    for x in (X0, X1):                               # 風の とまる 円（ここで 止まれる）
        for y in (y0 + 3, y1 - 3):
            if pal.g[y][x] == pal.c['floor'] and pal.o[y][x] < 0:
                pal.put(x, y, CALM)
    floor = lambda x, y: ARROW_DIR.get(pal.g[y][x]) if pal.g[y][x] in ARROW_DIR else None
    return dict(kind='moves', entry=entry, goal=goal, floor=floor, region=region, score=score)


def gen_slide(pal, sec, seed, hard):
    """みがかれた 板の間：すべって かべや おきものに ぶつかるまで とまらない"""
    y0, y1 = sec
    entry, goal = (10, y1), (10, y0)
    region = section_region(sec)
    rnd = random.Random(seed)
    best = None
    for _ in range(700):
        obst = set()
        mats = set()
        for y in range(y0, y1 + 1):
            for x in range(X0, X1 + 1):
                if (x, y) in (entry, goal) or (y == y1 and abs(x - 10) <= 1):
                    continue
                r = rnd.random()
                if r < (0.13 if hard else 0.11):
                    obst.add((x, y))
                elif r < (0.145 if hard else 0.14):
                    mats.add((x, y))
        for y in range(y0, y1 + 1):
            for x in range(X0, X1 + 1):
                pal.put(x, y, POLISHED, -1)
        for p in mats | {entry, goal, (9, y1), (11, y1)}:
            pal.put(p[0], p[1], TATAMI)
        for p in obst:
            pal.put(p[0], p[1], POLISHED, rnd.choice([ARMOR_P, BONSAI]))
        floor = lambda x, y: 'SLIDE' if pal.g[y][x] == POLISHED else None
        dist = bfs_moves(pal, entry, set(), floor, region)
        ok = dist is not None and goal in dist and no_softlock(pal, entry, dist, set(), floor, region)
        if ok and (best is None or dist[goal] > best[0]) and dist[goal] <= (14 if hard else 10):
            best = (dist[goal], obst, mats, [pal.o[p[1]][p[0]] for p in sorted(obst)])
    score, obst, mats, objs = best
    for y in range(y0, y1 + 1):
        for x in range(X0, X1 + 1):
            pal.put(x, y, POLISHED, -1)
    for p in mats | {entry, goal, (9, y1), (11, y1)}:
        pal.put(p[0], p[1], TATAMI)
    for p, ob in zip(sorted(obst), objs):
        pal.put(p[0], p[1], POLISHED, ob)
    floor = lambda x, y: 'SLIDE' if pal.g[y][x] == POLISHED else None
    return dict(kind='moves', entry=entry, goal=goal, floor=floor, region=region, score=score)


def gen_warp(pal, sec, seed, hard):
    """光の 転移陣：へやを 3×2 に わけ、転移陣で つなぐ（ふむと ペアの 陣の となりへ）"""
    y0, y1 = sec
    entry, goal = (10, y1), (10, y0)
    wl = pal.c['wall']
    mid = y0 + 6
    for y in range(y0, y1 + 1):
        pal.put(8, y, wl)
        pal.put(13, y, wl)
    for x in range(X0, X1 + 1):
        pal.put(x, mid, wl)
    rooms = []
    for (ya, yb) in ((y0, mid - 1), (mid + 1, y1)):
        for (xa, xb) in ((X0, 7), (9, 12), (14, X1)):
            rooms.append([(x, y) for y in range(ya, yb + 1) for x in range(xa, xb + 1)])
    room_of = {p: i for i, r in enumerate(rooms) for p in r}
    start_room, goal_room = room_of[entry], room_of[goal]
    rnd = random.Random(seed)
    best = None
    for _ in range(400):
        pads = []
        for i, r in enumerate(rooms):
            cand = [p for p in r if p not in (entry, goal) and abs(p[0] - entry[0]) + abs(p[1] - entry[1]) > 1
                    and abs(p[0] - goal[0]) + abs(p[1] - goal[1]) > 1]
            k = 2 if i not in (start_room, goal_room) else (1 if not hard else 2)
            chosen = []
            while len(chosen) < k:
                p = rnd.choice(cand)
                if all(abs(p[0] - q[0]) + abs(p[1] - q[1]) > 2 for q in chosen):
                    chosen.append(p)
            pads += [(p, i) for p in chosen]
        rnd.shuffle(pads)
        pairs = []
        left = list(pads)
        okp = True
        while left:
            a = left.pop()
            mates = [b for b in left if b[1] != a[1]]
            if not mates:
                okp = False
                break
            b = rnd.choice(mates)
            left.remove(b)
            pairs.append((a, b))
        if not okp:
            continue
        adj = collections.defaultdict(set)
        for (pa, ra), (pb, rb) in pairs:
            adj[ra].add(rb)
            adj[rb].add(ra)
        dist = {start_room: 0}
        q = collections.deque([start_room])
        while q:
            r = q.popleft()
            for n in adj[r]:
                if n not in dist:
                    dist[n] = dist[r] + 1
                    q.append(n)
        if goal_room in dist and len(dist) == len(rooms):
            sc = dist[goal_room] * 10 + sum(dist.values())
            if best is None or sc > best[0]:
                best = (sc, pairs, dist[goal_room])
    _, pairs, hops = best
    pad_set = {p for (a, b) in pairs for p in (a[0], b[0])}

    def landing(p, room):
        for d in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (-1, 1), (1, -1), (-1, -1)):
            q = (p[0] + d[0], p[1] + d[1])
            if q in rooms[room] and q not in pad_set and q not in (entry, goal):
                return q
        raise RuntimeError('landing')
    for (pa, ra), (pb, rb) in pairs:
        pal.put(pa[0], pa[1], WARP_PAD)
        pal.put(pb[0], pb[1], WARP_PAD)
        la, lb = landing(pa, ra), landing(pb, rb)
        pal.warps.append((pa[0], pa[1], lb[0], lb[1]))
        pal.warps.append((pb[0], pb[1], la[0], la[1]))
    for (x, y) in ((8, y0), (13, y0), (8, y1), (13, y1)):
        pal.put(x, y, pal.c['floor'], MIRROR)
    return dict(kind='warp', entry=entry, goal=goal, score=hops)


def gen_toggle(pal, sec, seed, hard, mode):
    """水位（water）／流砂（sand）：3×3 の へやを みず（流砂）の みちで つなぐ。
    スイッチで A の みちと B の みちが いれかわる（A は フラグ OFF の とき とおれない）"""
    y0, y1 = sec
    entry, goal = (10, y1), (10, y0)
    tag = 'a' if sec == SEC_A else 'b'
    flag = 'p%d_%s_%s' % (pal.pid, 'water' if mode == 'water' else 'glass', tag)
    if mode == 'water':
        active, dry, sw_off, sw_on, fill = WATER, WET, SHELL, SHELL_ON, WATER
    else:
        active, dry, sw_off, sw_on, fill = QUICKSAND, PIT_DRY, GLASS, GLASS_FLIP, pal.c['wall']
    cols = [(X0, 6), (8, 12), (14, X1)]
    rows = [(y0, y0 + 2), (y0 + 4, y0 + 6), (y0 + 8, y1)]
    vch, hch = (7, 13), (y0 + 3, y0 + 7)
    room = {}
    for r, (ya, yb) in enumerate(rows):
        for c, (xa, xb) in enumerate(cols):
            for y in range(ya, yb + 1):
                for x in range(xa, xb + 1):
                    room[(x, y)] = r * 3 + c
    # みちの マス（となりの へやの あいだ）
    links = {}
    for r, (ya, yb) in enumerate(rows):
        my = (ya + yb) // 2
        for c in range(2):
            links[(r * 3 + c, r * 3 + c + 1)] = [(vch[c], my), (vch[c], my + 1)] if yb - ya >= 3 else [(vch[c], my)]
    for r in range(2):
        for c, (xa, xb) in enumerate(cols):
            mx = (xa + xb) // 2
            links[(r * 3 + c, (r + 1) * 3 + c)] = [(mx, hch[r]), (mx + 1, hch[r])]
    start_room, goal_room = room[entry], room[goal]
    rnd = random.Random(seed)
    best = None
    for _ in range(3000):
        kinds = {e: rnd.choice('AABBX') for e in links}     # A / B / X（かべ）
        sw_rooms = rnd.sample(range(9), rnd.choice((2, 3)) if not hard else rnd.choice((2, 3, 4)))
        adj = collections.defaultdict(list)
        for (ra, rb), k in kinds.items():
            if k != 'X':
                adj[ra].append((rb, k))
                adj[rb].append((ra, k))
        start = (start_room, 0)
        dist = {start: 0}
        q = collections.deque([start])
        while q:
            rm, f = q.popleft()
            for nb, k in adj[rm]:
                if (k == 'A') == bool(f):                   # とおれる
                    n = (nb, f)
                    if n not in dist:
                        dist[n] = dist[(rm, f)]
                        q.appendleft(n)
            if rm in sw_rooms:
                n = (rm, 1 - f)
                if n not in dist:
                    dist[n] = dist[(rm, f)] + 1
                    q.append(n)
        reach = [d for (rm, f), d in dist.items() if rm == goal_room]
        if not reach:
            continue
        toggles = min(reach)
        rooms_seen = len({rm for rm, f in dist})
        sc = (toggles, rooms_seen, -len(sw_rooms))
        if toggles >= 2 and (best is None or sc > best[0]):
            best = (sc, kinds, sw_rooms)
        if best and best[0][0] >= (4 if hard else 3):
            break
    (toggles, _, _), kinds, sw_rooms = best
    # かべと みち
    for y in range(y0, y1 + 1):
        for x in vch:
            pal.put(x, y, fill, -1)
    for y in hch:
        for x in range(X0, X1 + 1):
            pal.put(x, y, fill, -1)
    types = {}
    for e, cells in links.items():
        for (x, y) in cells:
            if kinds[e] == 'X':
                continue
            types[(x, y)] = kinds[e]
            base = active if kinds[e] == 'A' else dry
            alt = dry if kinds[e] == 'A' else active
            pal.put(x, y, base, -1)
            pal.flag_tiles.append((x, y, flag, alt, -1))
            if mode == 'sand':
                cond = ('!' + flag) if kinds[e] == 'A' else flag
                pal.event(x, y, 'TOUCH', cond, 'palace%d_quicksand_%s' % (pal.pid, tag))
    switches = []
    for rm in sorted(sw_rooms):
        cells = [p for p, r in room.items() if r == rm and p not in (entry, goal)
                 and all((p[0] + dx, p[1] + dy) not in types for dx, dy in DIRS)
                 and abs(p[0] - entry[0]) + abs(p[1] - entry[1]) > 1 and abs(p[0] - goal[0]) + abs(p[1] - goal[1]) > 1]
        cells.sort(key=lambda p: (min(abs(p[0] - X0), abs(p[0] - X1), abs(p[0] - 7), abs(p[0] - 13)) + min(abs(p[1] - y) for y in (y0 - 1, y1 + 1) + hch), p))
        x, y = cells[rnd.randrange(min(4, len(cells)))]
        switches.append((x, y))
        pal.put(x, y, pal.c['floor'], sw_off)
        pal.flag_tiles.append((x, y, flag, -1, sw_on))
        pal.event(x, y, 'ACTION', '', 'palace%d_switch_%s' % (pal.pid, tag))
    deco = CORAL if mode == 'water' else PALM
    for (x, y) in ((X0, y0), (X1, y0), (X0, y1), (X1, y1)):
        if pal.o[y][x] < 0 and (x, y) not in switches and pal.g[y][x] == pal.c['floor']:
            pal.put(x, y, obj=deco)
    return dict(kind='toggle', entry=entry, goal=goal, flag=flag, score=toggles, switches=switches, types=types)


def gen_steam(pal, sec, seed, hard):
    """ゆげの かべの 迷路（かべは 床と ほぼ 同じ 見た目で、うすい ゆげが ゆれている）"""
    y0, y1 = sec
    entry, goal = (10, y1), (10, y0)
    cols = list(range(X0, 19, 2))                  # 2,4,…,18
    rows = list(range(y0 + 1, y1 + 1, 2))          # y0+1,…,y1
    for y in range(y0, y1 + 1):
        for x in range(X0, X1 + 1):
            pal.put(x, y, STEAM, -1)
    rnd = random.Random(seed)
    cells = [(x, y) for y in rows for x in cols]
    start = (10, rows[-1])
    seen = {start}
    stack = [start]
    pal.put(start[0], start[1], DECK)
    while stack:
        x, y = stack[-1]
        nb = [(x + dx * 2, y + dy * 2) for dx, dy in DIRS if (x + dx * 2, y + dy * 2) in cells and (x + dx * 2, y + dy * 2) not in seen]
        if not nb:
            stack.pop()
            continue
        n = rnd.choice(nb)
        pal.put((x + n[0]) // 2, (y + n[1]) // 2, DECK)
        pal.put(n[0], n[1], DECK)
        seen.add(n)
        stack.append(n)
    for _ in range(3 if hard else 6):              # すこし わき道を あける
        x, y = rnd.choice(cells)
        dx, dy = rnd.choice(DIRS)
        n = (x + dx * 2, y + dy * 2)
        if n in cells:
            pal.put(x + dx, y + dy, DECK)
    pal.put(goal[0], goal[1], DECK)                 # 出口
    pal.put(entry[0], entry[1], DECK)
    dist = plain_bfs(pal, entry, section_region(sec))
    spring = None
    if hard:                                       # いきどまりに おんせん（はなしかけると 回復）
        dead = [p for p in cells if p not in (start, (10, rows[0])) and
                sum(1 for dx, dy in DIRS if pal.walkable(p[0] + dx, p[1] + dy) and section_region(sec)(p[0] + dx, p[1] + dy)) == 1]
        dead.sort(key=lambda p: -dist.get(p, 0))
        spring = dead[0]
        pal.put(spring[0], spring[1], SPRING, -1)
        pal.event(spring[0], spring[1], 'ACTION', '', 'palace%d_spring' % pal.pid)
    return dict(kind='plain', entry=entry, goal=goal, score=dist.get(goal, -1), spring=spring)


def plain_bfs(pal, start, region, extra=frozenset()):
    dist = {start: 0}
    q = collections.deque([start])
    while q:
        x, y = q.popleft()
        for dx, dy in DIRS:
            n = (x + dx, y + dy)
            if n not in dist and region(*n) and pal.walkable(*n) and n not in extra:
                dist[n] = dist[(x, y)] + 1
                q.append(n)
    return dist


STEP_TILE = {'red': STEP_R, 'blue': STEP_B, 'yellow': STEP_Y, 'green': STEP_G}
STEP_NAME = {'red': 'あか', 'blue': 'あお', 'yellow': 'きいろ', 'green': 'みどり'}


def gen_dance(pal, sec, seed, hard):
    """ダンスの ステップ：お手本の じゅんに 色の 床を ふむと まくが あがる"""
    y0, y1 = sec
    entry, goal = (10, y1), (10, y0)
    tag = 'a' if sec == SEC_A else 'b'
    done = 'p%d_dance_%s' % (pal.pid, tag)
    for x in range(X0, X1 + 1):                    # まくの かべ
        pal.put(x, y0 + 1, pal.c['wall'])
    pal.put(9, y0 + 1, POST_L)
    pal.put(11, y0 + 1, POST_R)
    pal.put(10, y0 + 1, STAGE)
    pal.event(10, y0 + 1, 'ACTION', '!' + done, 'palace%d_curtain' % pal.pid, 0, 'Data/Image/Event/curtain.png')
    for x in range(X0, X1 + 1):
        pal.put(x, y0, STAGE)
    pal.put(4, y0, obj=PIANO_L)
    pal.put(5, y0, obj=PIANO_R)
    pal.put(16, y0, obj=VASE)
    cx, cy = 10, (y0 + 2 + y1) // 2 + 1
    spots = {'red': (cx - 4, cy), 'blue': (cx + 4, cy), 'yellow': (cx, cy + 3), 'green': (cx, cy - 3)}
    if hard:
        spots = {'red': (cx - 5, cy - 2), 'blue': (cx + 5, cy - 2), 'yellow': (cx - 2, cy + 3), 'green': (cx + 3, cy + 2)}
    for c, (x, y) in spots.items():
        pal.put(x, y, STEP_TILE[c])
    rnd = random.Random(seed)
    colors = list(spots)
    seq = []
    while len(seq) < (6 if hard else 4):
        c = rnd.choice(colors)
        if seq and seq[-1] == c:
            continue
        seq.append(c)
    var = '$p%d_step_%s' % (pal.pid, tag)
    for c, (x, y) in spots.items():
        name = 'palace%d_step_%s_%s' % (pal.pid, tag, c)
        lines = ['// ワルツの ステップ（%s・%s の 床）。お手本：%s' % (tag, STEP_NAME[c], ' → '.join(STEP_NAME[s] for s in seq))]
        for i, s in enumerate(seq):
            if s == c:
                lines.append('@if %s == %d ok%d' % (var, i, i))
        lines += ['@set %s = 0' % var, '#ナレーション', 'ステップを まちがえた！\\nさいしょから やりなおし！',
                  '@warp %d %d' % entry, '@end']
        for i, s in enumerate(seq):
            if s != c:
                continue
            lines.append('*ok%d' % i)
            if i + 1 < len(seq):
                lines += ['@set %s = %d' % (var, i + 1), '#ナレーション', '♪ %s！（%d／%d）' % (STEP_NAME[c], i + 1, len(seq)), '@end']
            else:
                lines += ['@on ' + done, '#ナレーション', '♪ %s！　みごとな ステップ！\\nまくが するすると あがった！' % STEP_NAME[c], '@end']
        pal.scripts[name] = '\n'.join(lines)
        pal.event(x, y, 'TOUCH', '!' + done, name)
    teacher = (X0 + 1, y1 - 1) if not hard else (X1 - 1, y1 - 1)
    tname = 'palace%d_teacher_%s' % (pal.pid, tag)
    pal.scripts[tname] = '\n'.join([
        '// ダンスの せんせい（お手本）',
        '@if $%s == 1 fin' % done,
        '#ダンスの せんせい',
        'まくを あげたいなら わたしの ステップを まねして ごらんなさい。',
        '#ダンスの せんせい',
        '%s。\\nいろの ゆかを この じゅんに ふむのよ。' % ' → '.join(STEP_NAME[s] for s in seq),
        '#ダンスの せんせい',
        'まちがえたら さいしょから。\\nほかの いろの ゆかを ふまないように きをつけてね。',
        '@end', '*fin', '#ダンスの せんせい', 'すてきな ステップだったわ！', ])
    pal.event(teacher[0], teacher[1], 'ACTION', '', tname, 0, 'Data/Image/Character/Npc/dancer.png@3x4')
    for (x, y) in ((X0, y0 + 2), (X1, y0 + 2), (X0, y1), (X1, y1)):
        if pal.o[y][x] < 0 and (x, y) != teacher:
            pal.put(x, y, obj=VASE)
    return dict(kind='seq', entry=entry, goal=goal, gate=(10, y0 + 1), tiles=list(spots.values()) + [
        (teacher[0], teacher[1] - 1)], score=len(seq), seq=seq, done=done)


COOK_ITEMS = [('bread', BREAD, 'パン'), ('fish', FISH, 'さかな'), ('veg', VEG, 'やさい'), ('mush', MUSH, 'きのこ'), ('spice', SPICE, 'スパイス')]


def gen_cook(pal, sec, seed, hard):
    """料理：レシピの じゅんに 材料を なべへ（まちがえると なべが ばくはつして おしおき）"""
    y0, y1 = sec
    entry, goal = (10, y1), (10, y0)
    tag = 'a' if sec == SEC_A else 'b'
    done = 'p%d_cook_%s' % (pal.pid, tag)
    for x in range(X0, X1 + 1):
        pal.put(x, y0 + 1, pal.c['wall'])
    pal.put(9, y0 + 1, POST_L)
    pal.put(11, y0 + 1, POST_R)
    pal.put(10, y0 + 1, pal.c['floor'])
    pal.event(10, y0 + 1, 'ACTION', '!' + done, 'palace%d_door' % pal.pid, 0, 'Data/Image/Event/kitchen_door.png')
    rnd = random.Random(seed)
    items = COOK_ITEMS[:] if hard else COOK_ITEMS[:4]
    # 材料の 台は かべぞいに
    spots = [(X0, y0 + 4), (X1, y0 + 4), (X0, y0 + 8), (X1, y0 + 8), (X0 + 4, y0 + 3)]
    rnd.shuffle(spots)
    placed = {}
    for (name, chip, jp), p in zip(items, spots):
        pal.put(p[0], p[1], pal.c['floor'], chip)
        placed[name] = (p, jp)
    pal.put(10, y0 + 6, pal.c['floor'], CAULDRON)             # まんなかの なべ（かざり）
    for (x, y) in ((6, y0 + 8), (14, y0 + 8)):
        pal.put(x, y, pal.c['floor'], BANQUET)
    seq = []
    pool = [n for n, _, _ in items]
    while len(seq) < (5 if hard else 3):
        c = rnd.choice(pool)
        if c in seq:
            continue
        seq.append(c)
    var = '$p%d_cook_%s' % (pal.pid, tag)
    penalty = {'a': (79, 33), 'b': (111, 35)}[tag]
    for name, (p, jp) in placed.items():
        sname = 'palace%d_cook_%s_%s' % (pal.pid, tag, name)
        lines = ['// セトカの 料理（%s・%s の 台）。レシピ：%s' % (tag, jp, ' → '.join(placed[s][1] for s in seq)),
                 '@if $%s == 1 fin' % done]
        for i, s in enumerate(seq):
            if s == name:
                lines.append('@if %s == %d ok%d' % (var, i, i))
        lines += ['@set %s = 0' % var, '#ナレーション', '%sを なべに いれた……\\nボンッ！　りょうりが しっぱいした！' % jp,
                  '#ナレーション', 'においに つられて モンスターが とびだしてきた！', '@battle %d %d' % penalty, '@end']
        for i, s in enumerate(seq):
            if s != name:
                continue
            lines.append('*ok%d' % i)
            if i + 1 < len(seq):
                lines += ['@set %s = %d' % (var, i + 1), '#ナレーション', '%sを なべに いれた！（%d／%d）' % (jp, i + 1, len(seq)), '@end']
            else:
                lines += ['@on ' + done, '#ナレーション', '%sを なべに いれた！\\nおいしそうな においが ひろがった……' % jp,
                          '#ナレーション', 'とびらの かぎが カチャリと ひらいた！', '@end']
        lines += ['*fin', '#ナレーション', 'もう りょうりは できあがっている。', '@end']
        pal.scripts[sname] = '\n'.join(lines)
        pal.event(p[0], p[1], 'ACTION', '', sname)
    board = (X0 + 2, y1 - 1) if not hard else (X1 - 2, y1 - 1)
    bname = 'palace%d_recipe_%s' % (pal.pid, tag)
    pal.put(board[0], board[1], pal.c['floor'], RECIPE)
    pal.scripts[bname] = '\n'.join([
        '// レシピの こくばん',
        '#レシピ',
        '「%s」\\nざいりょうを この じゅんに なべへ いれること。' % ('きょうの スープ' if not hard else 'うたげの フルコース'),
        '#レシピ',
        ' → '.join(placed[s][1] for s in seq),
        '#レシピ',
        'じゅんばんを まちがえると なべが ばくはつ します。ちゅうい！', ])
    pal.event(board[0], board[1], 'ACTION', '', bname)
    return dict(kind='seq', entry=entry, goal=goal, gate=(10, y0 + 1),
                tiles=[placed[n][0] for n in placed] + [board], score=len(seq), seq=seq, done=done, adjacent=True)


GENERATORS = {
    'wind': lambda p, s, seed, h: gen_wind(p, s, seed, h),
    'slide': lambda p, s, seed, h: gen_slide(p, s, seed, h),
    'warp': lambda p, s, seed, h: gen_warp(p, s, seed, h),
    'water': lambda p, s, seed, h: gen_toggle(p, s, seed, h, 'water'),
    'sand': lambda p, s, seed, h: gen_toggle(p, s, seed, h, 'sand'),
    'steam': lambda p, s, seed, h: gen_steam(p, s, seed, h),
    'dance': lambda p, s, seed, h: gen_dance(p, s, seed, h),
    'cook': lambda p, s, seed, h: gen_cook(p, s, seed, h),
}


def build_layout(sid, blocked):
    pal = Palace(sid, PALACES[sid], blocked)
    gim = pal.c['gim']
    pal.info_a = GENERATORS[gim](pal, SEC_A, sid * 7 + 1, False)
    pal.info_b = GENERATORS[gim](pal, SEC_B, sid * 7 + 2, True)
    return pal


# =====================================================================
#                         とけるかの しらべ
# =====================================================================
def verify(pal, info, extra=frozenset()):
    """しかけの 入り口から 出口へ いけるか（extra … トレーナーなどで ふさがる マス）"""
    entry, goal = info['entry'], info['goal']
    sec = SEC_A if entry[1] == SEC_A[1] else SEC_B
    region = section_region(sec)
    kind = info['kind']
    if kind == 'moves':
        d = bfs_moves(pal, entry, set(extra), info['floor'], region)
        return d is not None and goal in d and no_softlock(pal, entry, d, set(extra), info['floor'], region)
    if kind == 'plain':
        return goal in plain_bfs(pal, entry, region, extra)
    if kind == 'warp':
        wmap = {(x, y): (dx, dy) for x, y, dx, dy in pal.warps}
        seen = {entry}
        q = collections.deque([entry])
        while q:
            x, y = q.popleft()
            for dx, dy in DIRS:
                n = (x + dx, y + dy)
                if not region(*n) or not pal.walkable(*n) or n in extra:
                    continue
                n = wmap.get(n, n)
                if n not in seen:
                    seen.add(n)
                    q.append(n)
        return goal in seen
    if kind == 'toggle':
        ft = {(x, y): (g, o) for x, y, c, g, o in pal.flag_tiles}
        sw = set(info['switches'])

        def blocked(x, y, f):
            if not region(x, y) or (x, y) in extra:
                return True
            g, o = pal.g[y][x], pal.o[y][x]
            if f and (x, y) in ft:
                g = ft[(x, y)][0] if ft[(x, y)][0] >= 0 else g
            return g in pal.blocked_chips or g == QUICKSAND or (o >= 0 and o in pal.blocked_chips)
        start = (entry[0], entry[1], 0)
        seen = {start}
        q = collections.deque([start])
        while q:
            x, y, f = q.popleft()
            nxt = [(x + dx, y + dy, f) for dx, dy in DIRS if not blocked(x + dx, y + dy, f)]
            if any((x + dx, y + dy) in sw for dx, dy in DIRS) and not blocked(x, y, 1 - f):
                nxt.append((x, y, 1 - f))
            for n in nxt:
                if n not in seen:
                    seen.add(n)
                    q.append(n)
        return any((x, y) == goal for x, y, f in seen)
    if kind == 'seq':
        before = plain_bfs(pal, entry, region, set(extra) | {info['gate']})
        for t in info['tiles']:
            near = [t] + [(t[0] + dx, t[1] + dy) for dx, dy in DIRS]
            if not any(n in before for n in near):
                return False
        return goal in plain_bfs(pal, entry, region, extra)
    raise ValueError(kind)


# =====================================================================
#                     トレーナー・クイズ・せりふ
# =====================================================================
# パレスID: (主, 手下[3])。手下は 前半に 1人・後半に 2人
#   (ID, なまえ, 絵, 手持ち, はじめ, まけ, 再戦, ことわり)
def T(i, name, img, party, intro, lose, again='もういちど しょうぶ しませんか？', no='また いつでも どうぞ'):
    return (i, name, img, party, intro, lose, again, no)


TRAINERS = {
    1: (None, [T(611, 'かぜの けんきゅうしゃ ソヨ', 'psychic', [(13, 13), (35, 14)], 'かぜの 矢印に ながされて ばかり？　ふふ！', 'かぜを よまれたわ……'),
               None,
               T(612, 'とりつかい ツバサ', 'birdkeeper', [(13, 14), (99, 15)], 'かぜに のって とびまわれ！', 'おちちゃった……')]),
    2: (T(702, '宮殿の主 イサゴ', 'isago', [(89, 20), (24, 20), (75, 21), (90, 22)],
          'サラウンドの宮殿へ ようこそ。すなは すべてを のみこむ……　きみも ためしてみるか！',
          'すなに うもれぬ つよい こころ……　みとめよう', 'また きたか。すなあらしの なかで もういちど！', 'すなは いつでも ここに ある'),
        [T(621, 'キャラバンの ナジム', 'caravan', [(18, 18), (23, 18)], 'すなどけいを ひっくりかえすのは わたしの しごと！', 'すなが こぼれた……'),
         T(622, 'たんけんか サバナ', 'explorer_f', [(74, 19), (21, 19)], 'りゅうさに のまれずに ここまで きたのね', 'まいった！'),
         T(623, 'さばくの こ アミン', 'desert_kid', [(19, 20), (89, 20)], 'ぼくの すなモンスター つよいよ！', 'すなまみれだー')]),
    3: (T(703, '宮殿の主 ウシオ', 'ushio', [(73, 25), (95, 25), (55, 26), (102, 27)],
          'トモノの宮殿へ ようこそ！　しおの みちひきは おれの おもいのまま！',
          'まいった！　きみの ながれには かなわない', 'しおが みちたら また しょうぶだ！', 'うみは にげないさ'),
        [T(631, 'ふなのり ナミオ', 'sailor', [(69, 22), (71, 23)], 'かいの スイッチは おしてみたか？', 'しおが ひいた……'),
         T(632, 'みずぎの ルリ', 'beauty', [(101, 23), (54, 24)], 'みずの なかでも わたしは すてき！', 'びしょぬれよ……'),
         T(633, 'つりびと イソベ', 'gorou', [(94, 24), (74, 24)], 'おおものが かかったぞ！', 'にがした……')]),
    4: (T(704, '宮殿の主 ミツボシ', 'mitsuboshi', [(80, 36), (112, 36), (82, 37), (106, 38)],
          'セトカの宮殿へ ようこそ。さいごの ひとさらは わたしとの しょうぶだ！',
          'おみごと！　きみの しょうぶは まさに 三つ星だ', 'おかわりかね？　よろこんで あいてしよう', 'また おなかが すいたら きなさい'),
        [T(641, 'りょうりにん ブイヨン', 'cook', [(79, 33), (104, 34)], 'レシピは まもったか？', 'こげちゃった……'),
         T(642, 'しんし グルメ', 'gentleman', [(111, 34), (17, 35)], 'うたげの まえに いっしょうぶ！', 'ごちそうさま……'),
         T(643, 'ふじん マダム・ソース', 'lady', [(81, 35), (105, 35)], 'あら かわいい おきゃくさま', 'おほほ まけちゃった')]),
    5: (T(705, '宮殿の主 ジンナイ', 'jinnai', [(58, 30), (61, 30), (103, 31), (28, 32)],
          'ブレイドの宮殿へ よくぞ まいった。いざ じんじょうに しょうぶ！',
          'みごとな うでまえ……　これにて いっぽん！', 'ふたたび たちあわん！', 'しゅぎょうを つんで まって おる'),
        [T(651, 'からておう ゴウ', 'karate', [(57, 27), (26, 27)], 'すべる ゆかで ふんばって みせろ！', 'すべった……'),
         T(652, 'ぶしの ハヤト', 'ace_m', [(60, 28), (103, 28)], 'つるぎの みちは きびしいぞ', 'まだまだ しゅぎょうが たりぬ'),
         T(653, 'ろうけんし ゲンサイ', 'veteran', [(50, 29), (27, 29)], 'としよりと あなどるでない！', 'みごと……')]),
    6: (T(706, '宮殿の主 ユズハ', 'yuzuha', [(12, 27), (78, 27), (46, 28), (92, 29)],
          'イヨカゼの宮殿へ ようこそ。ゆっくり あたたまった？　では しょうぶよ',
          'ほっこり する バトルだったわ。あなたの かち', 'また ゆけむりの むこうで あいましょう', 'いつでも ゆっくりして いってね'),
        [T(661, 'シスター ミヨ', 'nun', [(10, 24), (46, 25)], 'ゆげの かべは みえにくいでしょう？', 'いやされました……'),
         T(662, 'みこ サクヤ', 'priestess', [(44, 25), (91, 26)], 'おんせんで げんきに なった？', 'まけちゃいました'),
         T(663, 'メイド カオル', 'maid', [(11, 26), (77, 26)], 'タオルの よういは できております', 'しつれい いたしました')]),
    7: (T(707, '宮殿の主 マイカ', 'maika', [(41, 33), (15, 33), (92, 34), (43, 35)],
          'ワルツの宮殿へ ようこそ！　さいごの ダンスの おあいては わたしよ！',
          'ブラボー！　あなたの ステップは かんぺきだったわ', 'もう いっきょく おどりましょう', 'つぎの ぶとうかいで まってるわ'),
        [T(671, 'おどりこ リズ', 'dancer', [(39, 30), (40, 31)], 'ステップを まちがえなかった？', 'つまずいちゃった'),
         T(672, 'まいこ コハル', 'maiko', [(42, 31), (91, 32)], 'まいの こころを おみせします', 'みごとどす'),
         T(673, 'ミュージシャン ジャズ', 'musician', [(14, 32), (92, 32)], 'ノリの いい きょくで いくぜ！', 'いい セッションだった')]),
    8: (T(708, '宮殿の主 ヒカル', 'hikaru', [(34, 23), (100, 23), (84, 24), (97, 25)],
          'サニーの宮殿へ ようこそ！　まぶしい ひかりで めを まわさないでね！',
          'あなたの こころも おひさまみたいに かがやいてる！', 'また ひかりの なかで しょうぶしよ！', 'いつでも てらして あげる'),
        [T(681, 'サイキッカー ミラ', 'psychic', [(33, 20), (62, 21)], '転移陣の さきを よめるかしら？', 'みえなかった……'),
         T(682, 'おねえさん ヒナタ', 'oneesan', [(99, 21), (77, 22)], 'ひなたぼっこの あとは バトル！', 'まぶしすぎた……'),
         T(683, 'おじょうさま ルミ', 'lady', [(96, 22), (33, 22)], 'わたくしの ひかりに ひれふしなさい', 'くらくら しますわ')]),
}

# 主の 絵（Tools/make_npc_sprites.py に たす）
MASTER_SPRITES = {
    'isago': dict(hair='short', hair_c=(96, 64, 40), eye=(120, 80, 40), top_c=(214, 172, 96), outfit='noble',
                  accent=(246, 206, 76), accent2=(176, 90, 50), cape=(176, 110, 60), lower='pants', lower_c=(150, 110, 70),
                  shoe=(110, 70, 40), blush=False, mustache=True),
    'hikaru': dict(female=True, hair='long', hair_c=(250, 206, 90), eye=(200, 120, 40), top_c=(250, 156, 50), outfit='noble',
                   accent=(255, 240, 160), accent2=(255, 220, 90), cape=(255, 236, 170), lower='long', lower_c=(240, 130, 40),
                   shoe=(170, 90, 30), crown=True),
    'ushio': dict(hair='spiky', hair_c=(40, 90, 150), eye=(30, 80, 140), top_c=(40, 100, 170), outfit='jacket',
                  accent2=(240, 246, 250), lower='pants', lower_c=(236, 240, 246), shoe=(40, 60, 100), blush=False),
    'yuzuha': dict(female=True, hair='bun', hair_c=(120, 80, 60), hairpin=True, top_c=(150, 204, 164), outfit='kimono',
                   accent2=(236, 150, 170), lower='long', lower_c=(120, 170, 140), shoe=(110, 80, 60), smile=True),
    'jinnai': dict(hair='short', hair_c=(40, 36, 40), mustache=True, top_c=(56, 56, 78), outfit='kimono', accent2=(180, 40, 50),
                   lower='hakama', lower_c=(110, 40, 50), shoe=(60, 50, 40), blush=False),
    'maika': dict(female=True, hair='pony', hair_c=(190, 40, 90), eye=(150, 40, 90), top_c=(200, 44, 96), outfit='dress',
                  accent=(250, 210, 90), lower='long', lower_c=(200, 44, 96), shoe=(120, 20, 50)),
    'mitsuboshi': dict(hair='short', hair_c=(110, 70, 46), hat='chef', hat_c=(250, 250, 252), mustache=True,
                       top_c=(248, 248, 250), outfit='chef', accent2=(246, 196, 60), lower='pants', lower_c=(40, 40, 52),
                       shoe=(30, 30, 36), blush=False),
}

# パレスの マナー問題（PalaceQuiz.csv）：パレスID → 3問
#   (前置き, 問題, 選択肢, 正解, 正解の せりふ, おしおき, 町の ヒント)
QUIZ = {
    2: [('ここは サラウンドの宮殿。さばくの たびびとの こころえを ためします。', 'だい1もん！\\nさばくで いちばん あつい おひるは？',
         'ひかげで やすむ|いそいで はしる|ぼうしを ぬぐ', 1, 'おみごと！　あつい ときは むりを せず ひかげで やすむ。', (18, 18),
         'さばくの おひるは ひかげで やすむのが いちばんだよ'),
        ('つぎの もんだいです。', 'だい2もん！\\nオアシスの みずを くむ ときは？',
         'おもいきり みずあびを する|あとの ひとの ことは きにしない|つかう ぶんだけ くむ', 3, 'おみごと！　みずは みんなの たからもの。', (18, 19),
         'オアシスの みずは つかう ぶんだけ くむのが きまりさ'),
        ('さいごの もんだいです。この さきに 宮殿の主が おられます。', 'だい3もん！\\nキャラバンの テントに まねかれたら？',
         'だまって はいる|あいさつを してから はいる|くつの まま ねころぶ', 2, 'おみごと！　まずは あいさつ。', (89, 20),
         'テントに まねかれたら まず あいさつ してから はいるんだ')],
    3: [('ここは トモノの宮殿。うみの マナーを ためします。', 'だい1もん！\\nうみで およぐ まえに することは？',
         'じゅんびうんどう|ごはんを たくさん たべる|すぐに とびこむ', 1, 'おみごと！　まずは じゅんびうんどう。', (69, 22),
         'およぐ まえには かならず じゅんびうんどう！'),
        ('つぎの もんだいです。', 'だい2もん！\\nはまべで あそんだ あとの ゴミは？',
         'すなに うめる|うみに ながす|もちかえる', 3, 'おみごと！　ゴミは もちかえる。', (69, 23),
         'はまべの ゴミは ちゃんと もちかえってね'),
        ('さいごの もんだいです。この さきに 宮殿の主が おられます。', 'だい3もん！\\nつりを している ひとの そばを とおる ときは？',
         'おおごえで はしる|しずかに とおる|いとを ひっぱる', 2, 'おみごと！　さかなが にげないように しずかに。', (71, 24),
         'つりびとの そばは しずかに とおるのが マナーだ')],
    4: [('ここは セトカの宮殿。しょくじの マナーを ためします。', 'だい1もん！\\nごはんを たべる まえの あいさつは？',
         'いただきます|ごちそうさま|おやすみなさい', 1, 'おみごと！　たべる まえは いただきます。', (79, 33),
         'たべる まえは「いただきます」だよ'),
        ('つぎの もんだいです。', 'だい2もん！\\nおはしで して いけない ことは？',
         'ごはんを はさむ|おはしで おさらを ひきよせる|つかった あと そろえて おく', 2, 'おみごと！「よせばし」は いけません。', (79, 34),
         'おはしで おさらを ひきよせるのは おぎょうぎが わるいのよ'),
        ('さいごの もんだいです。この さきに 宮殿の主が おられます。', 'だい3もん！\\nビュッフェで りょうりを とる ときは？',
         'ぜんぶ じぶんの おさらに|てで つまむ|たべきれる ぶんだけ とる', 3, 'おみごと！　のこさず たべられる ぶんだけ。', (104, 35),
         'ビュッフェは たべきれる ぶんだけ とるのが いちばん')],
    5: [('ここは ブレイドの宮殿。ぶしの れいぎを ためします。', 'だい1もん！\\nどうじょうに はいる ときは？',
         'れいを してから はいる|はしって はいる|くつの まま はいる', 1, 'みごと！　れいに はじまり れいに おわる。', (57, 27),
         'どうじょうに はいる ときは まず れい！'),
        ('つぎの もんだいだ。', 'だい2もん！\\nかたなを ひとに わたす ときは？',
         'はを あいてに むけて なげる|はを じぶんに むけて わたす|さやから ぬいて ふりまわす', 2, 'みごと！　はは じぶんの ほうへ。', (57, 28),
         'かたなを わたす ときは はを じぶんの ほうに むけるのだ'),
        ('さいごの もんだいだ。この さきに 宮殿の主が おられる。', 'だい3もん！\\nしあいが おわったら？',
         'かったら おおよろこびして おどる|まけたら ものを なげる|かっても まけても れいを する', 3, 'みごと！　しょうぶの あとも れいを わすれずに。', (58, 29),
         'しあいの あとは かっても まけても れいを するのが ぶしだ')],
    6: [('ここは イヨカゼの宮殿。おんせんの マナーを ためします。', 'だい1もん！\\nおんせんに はいる まえに することは？',
         'からだを あらう|タオルを ゆぶねに いれる|およぐ じゅんびを する', 1, 'おみごと！　まずは かけゆで からだを きれいに。', (10, 24),
         'おんせんに はいる まえには からだを あらうのよ'),
        ('つぎの もんだいです。', 'だい2もん！\\nゆぶねの なかで タオルは？',
         'ゆぶねに つける|あたまに のせるか そとに おく|しぼって ゆに ながす', 2, 'おみごと！　タオルは ゆに つけません。', (10, 25),
         'タオルは ゆぶねに いれないで あたまの うえに のせるといいよ'),
        ('さいごの もんだいです。この さきに 宮殿の主が おられます。', 'だい3もん！\\nおんせんから あがったら？',
         'ぬれたまま はしる|ゆを もちかえる|からだを ふいてから だついじょへ', 3, 'おみごと！　ゆかを ぬらさない こころづかい。', (46, 26),
         'おふろから あがったら からだを ふいてから だついじょへ いくの')],
    7: [('ここは ワルツの宮殿。ぶとうかいの マナーを ためします。', 'だい1もん！\\nダンスに さそう ときは？',
         'てを さしだして ていねいに|うでを ひっぱる|うしろから こえを かける', 1, 'すてき！　さそう ときは ていねいに。', (39, 30),
         'ダンスに さそう ときは てを さしだして ていねいにね'),
        ('つぎの もんだいよ。', 'だい2もん！\\nおどって いて あいての あしを ふんだら？',
         'きづかない ふり|すぐに あやまる|ふみかえす', 2, 'すてき！　すぐに あやまれば だいじょうぶ。', (39, 31),
         'あしを ふんじゃったら すぐに あやまれば いいのさ'),
        ('さいごの もんだいよ。この さきに 宮殿の主が おられます。', 'だい3もん！\\nぶとうかいが おわったら？',
         'だまって さきに かえる|おどった あいてに おれいを いう|ドレスを ぬぎすてる', 2, 'すてき！　さいごは おれいで しめくくり。', (40, 32),
         'ぶとうかいの あとは おどった あいてに おれいを いうんだよ')],
    8: [('ここは サニーの宮殿。ひかりの こころえを ためします。', 'だい1もん！\\nあさ ひとに あったら？',
         'こんばんは|おはよう ございます|なにも いわない', 2, 'おみごと！　あさは げんきに おはよう。', (33, 20),
         'あさは「おはよう ございます」で げんきいっぱい！'),
        ('つぎの もんだいです。', 'だい2もん！\\nひざしの つよい ひに そとで あそぶ ときは？',
         'ぼうしと みずを もつ|ひるまに ねる|なにも もたない', 1, 'おみごと！　ねっちゅうしょうに ちゅうい。', (33, 21),
         'ひざしの つよい ひは ぼうしと みずを わすれずに'),
        ('さいごの もんだいです。この さきに 宮殿の主が おられます。', 'だい3もん！\\nおひさまに むかって して いけない ことは？',
         'ひかげで やすむ|ぼうしを かぶる|ちょくせつ みつめる', 3, 'おみごと！　おひさまを ちょくせつ みては いけません。', (34, 22),
         'おひさまを ちょくせつ みつめちゃ ダメ！　めを いためるよ')],
}

GUIDE = {   # 入り口の あんないがかりの せりふ
    1: ['ここは グランドシティの宮殿。', 'なかには かぜの 矢印が あって、のると ながされて しまいます。\\nながされた さきで とまる ところを よく みて すすんでね。'],
    2: ['ここは サラウンドの宮殿。', 'りゅうさを ふむと へやの 入り口まで もどされます。\\nすなどけいを ひっくりかえすと りゅうさの ばしょが いれかわるわ。'],
    3: ['ここは トモノの宮殿。', 'かいの スイッチを おすと すいいが かわって、\\nとおれる みちが かわります。'],
    4: ['ここは セトカの宮殿。', 'とびらの かぎは りょうりが できると ひらきます。\\nこくばんの レシピの じゅんばんに ざいりょうを なべへ！'],
    5: ['ここは ブレイドの宮殿。', 'いたのまは みがきあげられて つるつる。\\nいちど すべりだすと なにかに ぶつかるまで とまれません。'],
    6: ['ここは イヨカゼの宮殿。', 'なかは ゆけむりで いっぱい。ゆげが ゆらゆら している ところは\\nかべに なって いて とおれません。おくには おんせんも ありますよ。'],
    7: ['ここは ワルツの宮殿。', 'ダンスの せんせいの おてほん どおりに\\nいろの ゆかを ふむと まくが あがります。'],
    8: ['ここは サニーの宮殿。', 'ひかりの 転移陣に のると べつの へやへ とばされます。\\nどの 陣が どこへ つながるか おぼえておくと いいわ。'],
}

WIN = {   # 主に 勝ったあとの せりふ（パレス2〜8）
    2: ('すなのロザリオ', 'りゅうさの なかでも まよわず すすむ ちから……\\nその あかしに これを うけとりなさい。'),
    3: ('なみのロザリオ', 'しおの みちひきを みきわめた きみに\\nこの ロザリオを たくそう！'),
    4: ('うたげのロザリオ', 'レシピを まもり、さいごまで あじわった。\\nこれは わたしからの デザートだ。'),
    5: ('やいばのロザリオ', 'すべる ゆかでも ぶれぬ こころ。\\nこの ロザリオを おぬしに さずけよう。'),
    6: ('いやしのロザリオ', 'ゆけむりの むこうまで よく きたわね。\\nこの ロザリオで あなたの なかまを いやしてあげて。'),
    7: ('まいのロザリオ', 'さいごまで ステップを ふみきった あなたに\\nこの ロザリオを おくるわ！'),
    8: ('ひかりのロザリオ', 'ひかりの みちを みつけた あなたに\\nこの ロザリオを あげる！'),
}


# =====================================================================
#                           ファイルの 読み書き
# =====================================================================
def read_lines(path):
    if not os.path.exists(path):
        return []
    return open(path, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n')


def write_lines(path, lines):
    while lines and lines[-1] == '':
        lines.pop()
    with open(path, 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))


def replace_section(path, new_lines, header=None):
    lines = read_lines(path)
    if not lines and header:
        lines = list(header)
    if MARK in lines:
        cut = lines.index(MARK)
        rest = lines[cut + 1:]
        nxt = next((i for i, l in enumerate(rest) if l.startswith('# ---- ') and l != MARK), len(rest))
        lines = lines[:cut] + rest[nxt:]
    while lines and lines[-1] == '':
        lines.pop()
    write_lines(path, lines + [MARK] + new_lines)


def write_csv(path, grid):
    with open(path, 'wb') as f:
        f.write(('\r\n'.join(','.join(str(v) for v in r) for r in grid) + '\r\n').encode('cp932'))


def load_csv(path):
    return [[int(v) for v in l.split(',')] for l in read_lines(path) if l.strip()]


def blocked_chips():
    b = set()
    for l in read_lines(MAPDIR + 'BlockList.csv'):
        c = l.split(',')
        if len(c) >= 2 and c[0] == '-1' and c[1].lstrip('-').isdigit():
            b.add(int(c[1]))
    return b | set(NEW_BLOCKED)


def edit_rows(path, key, fn):
    """ユーザーの 行を 1つずつ なおす（key(cells) が 真の 行だけ fn で おきかえる）"""
    out = []
    for l in read_lines(path):
        c = l.split(',')
        out.append(fn(c) if l and not l.startswith('#') and key(c) else l)
    write_lines(path, out)


def story(name, text):
    with open(STORY + name + '.txt', 'wb') as f:
        f.write((text.replace('\r\n', '\n').replace('\n', '\r\n') + '\r\n').encode('cp932'))


# =====================================================================
#                              まとめ
# =====================================================================
def place_trainers(pal, info, specs, rnd):
    """しかけの へやに トレーナーを おく（とけなく ならない ところ・かべぞい）"""
    y0, y1 = SEC_A if info['entry'][1] == SEC_A[1] else SEC_B
    busy = {(x, y) for x, y, *_ in pal.events} | {(x, y) for x, y, *_ in pal.warps} | \
           {(x, y) for x, y, *_ in pal.flag_tiles} | {(t[0], t[1]) for t in pal.trainers}
    cands = []
    for y in range(y0 + 1, y1):
        for x in range(X0, X1 + 1):
            if (x, y) in busy or not pal.walkable(x, y) or pal.g[y][x] in ARROW_DIR or pal.g[y][x] in (WARP_PAD,) + tuple(STEP_TILE.values()):
                continue
            if abs(x - 10) + abs(y - info['entry'][1]) <= 2 or abs(x - 10) + abs(y - info['goal'][1]) <= 2:
                continue
            if any((x + dx, y + dy) in busy for dx, dy in DIRS):
                continue
            edge = min(x - X0, X1 - x)
            cands.append((edge, rnd.random(), x, y))
    cands.sort()
    extra = {(t[0], t[1]) for t in pal.trainers}
    for spec in specs:
        for _, _, x, y in cands:
            if (x, y) in extra or any(abs(x - e[0]) + abs(y - e[1]) <= 3 for e in extra):
                continue
            if not verify(pal, info, frozenset(extra | {(x, y)})):
                continue
            d = 'RIGHT' if x < 10 else 'LEFT'
            pal.trainers.append((x, y, spec, d, 3))
            extra.add((x, y))
            break
        else:
            raise RuntimeError('trainer place %d' % pal.sid)


def town_hint_spots(town, palace_sid, blocked, taken, n=3):
    """町の 中に n人を ちらばらせて おく（1人めは パレスの 入り口の ちかく）。みちや 出入り口は ふさがない"""
    key = None
    for l in read_lines(MAPDIR + 'StageList.csv'):
        c = l.split(',')
        if c and c[0] == str(town):
            key = c[1], c[2]
    g, o = load_csv(key[0]), load_csv(key[1])
    h, w = len(g), len(g[0])
    warps = []
    door = None
    for l in read_lines(MAPDIR + 'WarpList.csv'):
        c = l.split(',')
        if len(c) >= 6 and c[0] == str(town) and c[1].lstrip('-').isdigit():
            warps.append((int(c[1]), int(c[2])))
            if c[3] == str(palace_sid) and door is None:
                door = (int(c[1]), int(c[2]))

    def walk(x, y, extra):
        return 0 <= x < w and 0 <= y < h and (x, y) not in extra and g[y][x] not in blocked and not (o[y][x] >= 0 and o[y][x] in blocked)

    def connected(extra):
        ws = [p for p in warps if walk(p[0], p[1], extra)]
        seen = {ws[0]}
        q = collections.deque([ws[0]])
        while q:
            x, y = q.popleft()
            for dx, dy in DIRS:
                nb = (x + dx, y + dy)
                if nb not in seen and walk(*nb, extra):
                    seen.add(nb)
                    q.append(nb)
        return all(p in seen or any((p[0] + dx, p[1] + dy) in seen for dx, dy in DIRS) for p in ws), seen

    base = set(taken)
    ok, reach = connected(base)
    def good(x, y, chosen, road=True):
        if (x, y) in base or (x, y) in chosen or not walk(x, y, base | set(chosen)):
            return False
        if (x, y) not in reach or any(abs(x - wx) + abs(y - wy) <= 2 for wx, wy in warps):
            return False
        if x < 4 or y < 4 or x > w - 5 or y > h - 5:
            return False
        # 道ばたに 立つ（となりが 道。道の 上には 立たない）
        if road and (g[y][x] in ROADS or not any(0 <= y + dy < h and 0 <= x + dx < w and g[y + dy][x + dx] in ROADS for dx, dy in DIRS)):
            return False
        # まわりが ひらけている（4方向の うち 3つ いじょう 歩ける）ところに 立つ
        if sum(1 for dx, dy in DIRS if walk(x + dx, y + dy, base)) < 3:
            return False
        return connected(base | set(chosen) | {(x, y)})[0]
    chosen = []
    # 1人め：パレスの 入り口の ちかく
    for road in (True, False):
        for r in range(3, 12):
            cand = [(door[0] + dx, door[1] + dy) for dy in range(-r, r + 1) for dx in range(-r, r + 1) if abs(dx) + abs(dy) == r and dy >= 0]
            cand = [p for p in sorted(cand) if good(p[0], p[1], chosen, road)]
            if cand:
                chosen.append(cand[0])
                break
        if chosen:
            break
    # のこり：いままでの 人から いちばん はなれた ところ
    cells = sorted(reach)
    while len(chosen) < n:
        best = None
        for (x, y) in cells:
            dmin = min(abs(x - cx) + abs(y - cy) for cx, cy in chosen)
            if best is not None and dmin <= best[0]:
                continue
            if good(x, y, chosen):
                best = (dmin, (x, y))
        chosen.append(best[1])
    return chosen


ROADS = {730, 731, 11}         # 町の 道（石だたみ・砂の 道・土の 道）

# 町の人（ヒントを 1つずつ）：(絵, なまえ, はなしの はじめ)
HINT_PEOPLE = [
    ('girl', 'まちの おんなのこ', 'ねえねえ、パレスの もんばんさんの クイズ しってる？'),
    ('elder', 'まちの おじいさん', 'ほっほっ。宮殿の もんばんは マナーに うるさくてのう。'),
    ('oneesan', 'まちの おねえさん', 'パレスに いくの？　それなら いいこと おしえてあげる。'),
]


def main():
    blocked = blocked_chips()
    events, spawns, trainers_rows, warps, flagrows, quiz_rows = [], [], [], [], [], []
    palace_rows = {}
    taken = collections.defaultdict(set)
    for l in read_lines(CSVDIR + 'Event.csv'):
        c = l.split(',')
        if len(c) > 4 and c[0].isdigit():
            taken[int(c[1])].add((int(c[2]), int(c[3])))
    for l in read_lines(CSVDIR + 'TrainerSpawn.csv'):
        c = l.split(',')
        if len(c) > 4 and c[0].isdigit():
            taken[int(c[0])].add((int(c[1]), int(c[2])))

    for sid, cfg in PALACES.items():
        pal = build_layout(sid, blocked)
        pid = pal.pid
        rnd = random.Random(sid)
        master, minions = TRAINERS[pid]
        # 手下（前半 1人・後半 2人）
        ids_a = [m[0] for m in minions[:1] if m]
        ids_b = [m[0] if m else 5 for m in minions[1:]]
        place_trainers(pal, pal.info_a, ids_a, rnd)
        place_trainers(pal, pal.info_b, ids_b, rnd)
        assert verify(pal, pal.info_a, frozenset((t[0], t[1]) for t in pal.trainers))
        assert verify(pal, pal.info_b, frozenset((t[0], t[1]) for t in pal.trainers))
        write_csv(MAPDIR + '%02d_%s.csv' % (sid, cfg['key']), pal.g)
        write_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, cfg['key']), pal.o)

        base = 5000 + pid * 100
        n = 10
        # しかけの イベント
        for (x, y, trig, cond, script, once, image) in pal.events:
            events.append('%d,%d,%d,%d,%s,%s,%s%s.txt,%d,%s' % (base + n, sid, x, y, trig, cond, STORY, script, once, image))
            n += 1
        # クイズの 門番（パレス1は ユーザーの 行 14〜16 を うごかす）
        for k, gy in enumerate(GATES):
            if pid == 1:
                continue
            qid = pid * 3 - 2 + k
            events.append('%d,%d,10,%d,ACTION,!palace%d_q%d,@quiz:%d,0,Data/Image/Character/Npc/guard.png@3x4' % (base + k, sid, gy, pid, k + 1, qid))
        # 入り口の あんないがかり
        g1, g2 = GUIDE[pid]
        story('palace%d_guide' % pid, '// %sの あんないがかり\n#あんないがかり\n%s\n#あんないがかり\n%s\n#あんないがかり\nもんばんの クイズの こたえは まちの ひとたちが おしえて くれるわ。\\nまちを あるいて いろんな ひとに はなしかけてみてね。' % (cfg['key'], g1, g2))
        events.append('%d,%d,7,%d,ACTION,,%spalace%d_guide.txt,0,Data/Image/Character/Npc/maid.png@3x4' % (base + 3, sid, H - 4, STORY, pid))
        # しかけの せりふ
        for tag, info in (('a', pal.info_a), ('b', pal.info_b)):
            ex, ey = info['entry']
            story('palace%d_quicksand_%s' % (pid, tag), '// りゅうさ（ふむと へやの 入り口へ）\n#ナレーション\nりゅうさに のみこまれた！\\nへやの 入り口まで ながされた……\n@warp %d %d' % (ex, ey))
            flag = info.get('flag')
            if flag:
                water = cfg['gim'] == 'water'
                what = 'かいの スイッチを おした！' if water else 'すなどけいを ひっくりかえした！'
                res = 'ゴゴゴ……　すいいが かわった！' if water else 'ザザザ……　りゅうさの ばしょが かわった！'
                story('palace%d_switch_%s' % (pid, tag), '\n'.join([
                    '// %s（フラグ %s を きりかえる）' % ('かいの スイッチ' if water else 'すなどけい', flag),
                    '@if $%s == 1 back' % flag, '@on ' + flag, '#ナレーション', what + '\\n' + res, '@end',
                    '*back', '@off ' + flag, '#ナレーション', what + '\\n' + res]))
        story('palace%d_spring' % pid, '// おんせん（回復）\n#ナレーション\nあたたかい おんせんだ。\\nモンスターたちを つからせて あげた。\n@heal\n#ナレーション\nみんな すっかり げんきに なった！')
        story('palace%d_curtain' % pid, '// ステージの まく\n#ナレーション\nまくが おりている。\\nダンスの せんせいに ステップを おそわろう。')
        story('palace%d_door' % pid, '// ちゅうぼうの とびら\n#ナレーション\nかぎが かかっている。\\nレシピどおりに りょうりを つくると ひらくらしい。')
        for name, text in pal.scripts.items():
            story(name, text)
        for (x, y, dx, dy) in pal.warps:
            warps.append('%d,%d,%d,%d,%d,%d' % (sid, x, y, sid, dx, dy))
        for (x, y, cond, gch, och) in pal.flag_tiles:
            flagrows.append('%d,%d,%d,%s,%d,%d' % (sid, x, y, cond, gch, och))
        # トレーナー
        for (x, y, tid, d, sight) in pal.trainers:
            if tid == 5:
                continue                                        # ユーザーの 行を うごかす
            spawns.append('%d,%d,%d,%d,%s,%d,LOOK' % (sid, x, y, tid, d, sight))
        pal_minion5 = [t for t in pal.trainers if t[2] == 5]
        for m in minions:
            if m:
                i, name, img, party, intro, lose, again, no = m
                lv = max(l for _, l in party)
                trainers_rows.append('%d,%s,Data/Image/Character/Npc/%s.png@3x4,%d,%s,%s,%s,%s,%s' % (
                    i, name, img, lv * 30, intro, lose, '|'.join('%d:%d' % p for p in party), again, no))
        if master:
            i, name, img, party, intro, lose, again, no = master
            lv = max(l for _, l in party)
            trainers_rows.append('%d,%s,Data/Image/Character/Npc/%s.png@3x4,%d,%s,%s,%s,%s,%s' % (
                i, name, img, lv * 80, intro, lose, '|'.join('%d:%d' % p for p in party), again, no))
            spawns.append('%d,10,2,%d,DOWN,0' % (sid, i))
            rosario, words = WIN[pid]
            story('palace%d_win' % pid, '// %sの 主に 勝ったあと（ロザリオの フラグは プログラムが 立てる）\n#%s\n%s\n#ナレーション\n%sを てにいれた！\n#%s\nのこりの ロザリオも あつめて 大宮殿（グランド・パレス）を めざしなさい。' % (
                name.split()[0], name, words, rosario, name))
            palace_rows[pid] = (i, '%spalace%d_win.txt' % (STORY, pid))
            # クイズと 町の ヒント
            hints = []
            for k, (intro, q, ch, ans, ok, pen, hint) in enumerate(QUIZ[pid]):
                qid = pid * 3 - 2 + k
                quiz_rows.append('%d,%d,palace%d_q%d,宮殿の門番,%s,%s,%s,%d,%s,ざんねん！　しつれいな かたには おしおきです！,%d:%d,まちの ひとの おはなしを よく きいて\\nもういちど いらしてください。,%s' % (
                    qid, pid, pid, k + 1, intro, q, ch, ans, ok, pen[0], pen[1], '町の ' + HINT_PEOPLE[k][1].replace('まちの ', '') + '（palace%d_hint%d）' % (pid, k + 1)))
                hints.append(hint)
            spots = town_hint_spots(cfg['town'], sid, blocked, taken[cfg['town']], 3)
            for k, (spot, hint, (img, who, opener)) in enumerate(zip(spots, hints, HINT_PEOPLE)):
                taken[cfg['town']].add(spot)
                story('palace%d_hint%d' % (pid, k + 1), '\n'.join([
                    '// %sの 町の人（クイズ だい%dもんの ヒント）' % (cfg['key'], k + 1),
                    '#' + who, opener, '#' + who, hint]))
                events.append('%d,%d,%d,%d,ACTION,,%spalace%d_hint%d.txt,0,Data/Image/Character/Npc/%s.png@3x4' % (
                    base + 4 + k, cfg['town'], spot[0], spot[1], STORY, pid, k + 1, img))
            if os.path.exists(STORY + 'palace%d_hint.txt' % pid):
                os.remove(STORY + 'palace%d_hint.txt' % pid)       # まえの 1人で ぜんぶ おしえる ばんの のこり
        else:
            # パレス1：ユーザーの 行（門番 14〜16・侍女 5）を 新しい 間取りに あわせる
            pos = {'14': GATES[0], '15': GATES[1], '16': GATES[2]}
            edit_rows(CSVDIR + 'Event.csv', lambda c: len(c) > 3 and c[0] in pos and c[1] == '4',
                      lambda c: ','.join(c[:2] + ['10', str(pos[c[0]])] + c[4:]))
            m5 = pal_minion5[0]
            edit_rows(CSVDIR + 'TrainerSpawn.csv', lambda c: len(c) > 4 and c[3] == '5' and c[0] == '4',
                      lambda c: ','.join(['4', str(m5[0]), str(m5[1]), '5', m5[3], '3'] + c[6:]))
        print('palace', sid, cfg['gim'], 'A', pal.info_a['score'], 'B', pal.info_b['score'])

    # ---- 書き出し ----
    replace_section(CSVDIR + 'Event.csv', events)
    replace_section(CSVDIR + 'TrainerSpawn.csv', spawns)
    replace_section(CSVDIR + 'Trainer.csv', trainers_rows)
    import trainer_parties; trainer_parties.apply(quiet=True)   # 手持ちは Tools/trainer_parties.py の 表に そろえる
    replace_section(CSVDIR + 'PalaceQuiz.csv', quiz_rows)
    replace_section(MAPDIR + 'WarpList.csv', warps)
    replace_section(MAPDIR + 'FlagTile.csv', flagrows, header=[
        '# フラグで かわる マス（パレスの 水位・流砂・スイッチ など）',
        '#   ステージID,X,Y,条件,地面の チップ,オブジェクトの チップ',
        '#   条件が なりたつ あいだだけ、その マスの チップを おきかえる（-1 は そのまま、オブジェクトの -2 は なにも おかない）',
        '#   条件は Event.csv の 条件欄と 同じ 書き方（flag / !flag / $n >= 2 / a&b）'])
    floor = ['ARROW,%d,%s' % (c, {(0, -1): 'UP', (0, 1): 'DOWN', (-1, 0): 'LEFT', (1, 0): 'RIGHT'}[d]) for c, d in sorted(ARROW_DIR.items())]
    floor += ['STOP,%d' % CALM, 'SLIDE,%d' % POLISHED]
    replace_section(MAPDIR + 'FloorGimmick.csv', floor, header=[
        '# 床の しかけ（チップ番号ごと）',
        '#   SLIDE,チップ        … すべる床（入った 向きの まま、ふつうの 床か かべまで すべる）',
        '#   ARROW,チップ,向き   … 矢印の 床（UP / DOWN / LEFT / RIGHT へ ながされる）',
        '#   STOP,チップ         … ながされて きても ここで とまる'])
    replace_section(MAPDIR + 'BlockList.csv', ['-1,%d' % c for c in NEW_BLOCKED])
    import chips_palace
    replace_section(MAPDIR + 'TileAnim.csv', chips_palace.ANIMS)
    # Palace.csv の 主と 勝ったあとの 台本
    edit_rows(CSVDIR + 'Palace.csv', lambda c: len(c) >= 6 and c[0].isdigit() and int(c[0]) in palace_rows,
              lambda c: ','.join(c[:3] + [str(palace_rows[int(c[0])][0]), c[4], palace_rows[int(c[0])][1]] + c[6:]))
    # 戦闘の 背景と 演出
    bg = []
    for sid, cfg in PALACES.items():
        bg.append('%d,Data/Image/Battle/bg_palace_%s.png,%s,PALACE_%s' % (sid, cfg['key'].replace('palace_', '').replace('kamishiro_palace', 'grand'),
                                                                         PALACE_NAMES[sid], cfg['key'].replace('palace_', '').replace('kamishiro_palace', 'grand').upper()))
    replace_section(CSVDIR + 'BattleBackground.csv', bg)


PALACE_NAMES = {4: 'グランドシティの宮殿', 50: 'サラウンドの宮殿', 51: 'サニーの宮殿', 52: 'トモノの宮殿', 53: 'イヨカゼの宮殿',
                54: 'ブレイドの宮殿', 55: 'ワルツの宮殿', 56: 'セトカの宮殿'}

if __name__ == '__main__':
    main()
