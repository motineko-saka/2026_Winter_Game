# リュウシ地方の マップを まとめて 作る（町・道路・すいどう・パレスの中・回復と店の中）
#   python make_region_maps.py   （Game フォルダで 実行）
# ※ 作りなおすと、ここで 作った マップの CSV は 上書きされます（手で なおした ところも 消えます）
import make_palaces                      # パレスの 大きさ・しかけ
import json, os, random, re, sys

ROOT = os.getcwd()
MAPDIR = 'Data/Map/Mapcsv/'
CHIPS = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'region_chips.json'), encoding='utf-8'))
C = CHIPS['chips']
ROWS = CHIPS['rows']

# ---------- よく使う チップ ----------
GRASS, TALL, FLOWER, FLAT, LGRASS = 40, 41, 42, 30, 31
SAND, CSAND = 11, 14                 # 道（草のふち／コンクリートのふち）。形は ゲームが 自動で きめる
WATER, SHORE = 7, 16
PAVE = 730                           # 石だたみ（都会の 道）。縁石は ゲームが 自動で つける（Tools/make_edge_chips.py）
DUNE_ROAD = 731                      # 砂の 上の 道（ふちが やわらかい）
DTALL = 732                          # さばくの 草むら（かれ草）
PINE1 = 737                          # 1マスの 松（138・148 は 2マスで 1本）
TALL_PINE = [[138], [148]]           # 2マスの 松
SAND_CHIPS = {0, 1, 2, 10, 11, 12, 20, 21, 22}
CSAND_CHIPS = {3, 4, 5, 13, 14, 15, 23, 24, 25}
WALL = 300
BRIDGE_H, BRIDGE_V = 350, 354
TREE, BUSH, PINE_S, PINE = 158, 159, 138, 148
SIGN, LAMP, FENCE = 152, 153, 150
STATUE = [[139], [149]]
FOUNTAIN = [[38, 39], [48, 49]]
CHAPEL = [[100 + r * 10 + c for c in range(4)] for r in range(5)]
SHOP = [[166 + r * 10 + c for c in range(3)] for r in range(3)]
HOUSE_R = [[104 + r * 10 + c for c in range(3)] for r in range(3)]
HOUSE_B = [[107 + r * 10 + c for c in range(3)] for r in range(3)]
OFFICE = [[134 + r * 10 + c for c in range(4)] for r in range(3)]
PILLAR = [[347], [348]]

def grid(name):
    v = C[name]
    return v if isinstance(v, list) else [[v]]

TORII = grid('torii')

# ---------- マップ ----------
class Map:
    def __init__(self, sid, key, name, w, h, ground=GRASS):
        self.sid, self.key, self.name, self.w, self.h = sid, key, name, w, h
        self.g = [[ground] * w for _ in range(h)]
        self.o = [[-1] * w for _ in range(h)]
        self.road = [[False] * w for _ in range(h)]     # 道（ものを 置かない）
        self.keep = [[False] * w for _ in range(h)]     # 入り口の 前など、ふさがない マス
        self.exits = []                                 # (side, pos, width, kind)
        self.events = []                                # (x, y, trigger, cond, script, once, image)
        self.doors = []                                 # (kind, door tiles, out tile)
        self.rng = random.Random(sid * 7919 + 13)
        self.border = None
        self.palace = None
        self.chips_name = 'mapchip1'

    def inside(self, x, y):
        return 0 <= x < self.w and 0 <= y < self.h

    def fill(self, x0, y0, x1, y1, chip):
        for y in range(max(0, y0), min(self.h - 1, y1) + 1):
            for x in range(max(0, x0), min(self.w - 1, x1) + 1):
                self.g[y][x] = chip

    def path(self, x0, y0, x1, y1, chip=SAND):
        self.fill(x0, y0, x1, y1, chip)
        for y in range(max(0, y0), min(self.h - 1, y1) + 1):
            for x in range(max(0, x0), min(self.w - 1, x1) + 1):
                self.road[y][x] = True
                self.o[y][x] = -1

    def free(self, x, y, w=1, h=1, ground_ok=None):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                if not self.inside(xx, yy) or self.road[yy][xx] or self.keep[yy][xx] or self.o[yy][xx] != -1:
                    return False
                if ground_ok is not None and self.g[yy][xx] not in ground_ok:
                    return False
        return True

    def stamp(self, gridv, x, y, force=False):
        h, w = len(gridv), len(gridv[0])
        if not force:
            assert self.free(x, y, w, h), (self.key, 'stamp', gridv[0][0], x, y)
        for r in range(h):
            for c in range(w):
                if gridv[r][c] is not None and gridv[r][c] >= 0:
                    self.o[y + r][x + c] = gridv[r][c]

    def put(self, chip, x, y):
        if self.free(x, y):
            self.o[y][x] = chip
            return True
        return False

    # ---- 建物（入り口つき） ----
    def building(self, kind, x, y, gridv=None):
        if kind == 'chapel':
            self.stamp(CHAPEL, x, y)
            door = [(x + 1, y + 4), (x + 2, y + 4)]
        elif kind == 'shop':
            self.stamp(SHOP, x, y)
            door = [(x + 1, y + 2)]
        elif kind == 'palace':
            self.stamp(gridv, x, y)
            door = [(x + 2, y + 2), (x + 3, y + 2)]
            self.palace = (x, y)
        elif kind.startswith('house:'):
            # 入れる 家（house:中の ステージID）
            self.stamp(gridv, x, y)
            door = [(x + 1, y + 2)]
        else:
            raise ValueError(kind)
        for (dx, dy) in door:
            assert self.road[dy + 1][dx] or self.g[dy + 1][dx] in (GRASS, PAVE, SAND, CSAND), (self.key, kind, 'door blocked')
            self.keep[dy + 1][dx] = True
        self.doors.append((kind, door))

    def sign(self, x, y, key, lines):
        assert self.free(x, y), (self.key, 'sign', x, y)
        self.o[y][x] = SIGN
        path = 'Data/Story/sign_%s.txt' % key
        write_text(path, '// %s の かんばん\n#かんばん\n%s\n' % (self.name, '\\n'.join(lines)))
        self.events.append((x, y, 'ACTION', '', path, 0, ''))

    def exit(self, side, pos, width=3, kind='land', road=SAND, length=None):
        self.exits.append((side, pos, width, kind))
        if kind != 'land':
            return
        L = length if length is not None else 3
        for i in range(width):
            if side == 'W':
                self.path(0, pos + i, L - 1, pos + i, road)
            elif side == 'E':
                self.path(self.w - L, pos + i, self.w - 1, pos + i, road)
            elif side == 'N':
                self.path(pos + i, 0, pos + i, L - 1, road)
            elif side == 'S':
                self.path(pos + i, self.h - L, pos + i, self.h - 1, road)

    def border_objs(self, choices, thickness=1):
        """まわりを 木などで かこむ（道・入り口・水は のぞく）"""
        for y in range(self.h):
            for x in range(self.w):
                edge = min(x, y, self.w - 1 - x, self.h - 1 - y)
                if edge >= thickness:
                    continue
                if self.road[y][x] or self.keep[y][x] or self.o[y][x] != -1:
                    continue
                if self.g[y][x] in (WATER, SHORE, 6, 8, 17, 18, 27, 28) or self.g[y][x] >= BRIDGE_H and self.g[y][x] < BRIDGE_H + 8:
                    continue
                self.o[y][x] = self.rng.choice(choices)

    def walls(self):
        for y in range(self.h):
            for x in range(self.w):
                if (x in (0, self.w - 1) or y in (0, self.h - 1)) and not self.road[y][x] and self.g[y][x] != WATER:
                    self.g[y][x] = WALL

    def scatter(self, choices, count, area=None, ground_ok=(GRASS,), margin=1, tries=400):
        x0, y0, x1, y1 = area or (1, 1, self.w - 2, self.h - 2)
        placed = 0
        for _ in range(tries):
            if placed >= count:
                break
            x, y = self.rng.randint(x0, x1), self.rng.randint(y0, y1)
            if not self.free(x, y, ground_ok=ground_ok):
                continue
            near = any(self.inside(x + dx, y + dy) and (self.road[y + dy][x + dx] or self.keep[y + dy][x + dx])
                       for dx in range(-margin, margin + 1) for dy in range(-margin, margin + 1))
            if near:
                continue
            ch = self.rng.choice(choices)
            if isinstance(ch, list):                 # 2マス以上
                h, w = len(ch), len(ch[0])
                if not self.free(x, y, w, h, ground_ok=ground_ok):
                    continue
                self.stamp(ch, x, y)
            else:
                self.o[y][x] = ch
            placed += 1

    def lots(self, choices, count, area=None, gap=1, face_road=True, ground_ok=(GRASS,)):
        """家などを 道に 面して ならべる（入り口が 道の がわ）"""
        x0, y0, x1, y1 = area or (1, 1, self.w - 2, self.h - 2)
        cands = [(x, y) for y in range(y0, y1 + 1) for x in range(x0, x1 + 1)]
        self.rng.shuffle(cands)
        placed = 0
        for (x, y) in cands:
            if placed >= count:
                break
            gv = self.rng.choice(choices)
            h, w = len(gv), len(gv[0])
            if x + w - 1 > x1 or y + h - 1 > y1:
                continue
            if face_road:
                by = y + h
                if not self.inside(x + w // 2, by) or not self.road[by][x + w // 2]:
                    continue
            ok = True
            for yy in range(y - gap, y + h + (0 if face_road else gap)):
                for xx in range(x - gap, x + w + gap):
                    if not self.inside(xx, yy) or self.road[yy][xx] or self.keep[yy][xx] or self.o[yy][xx] != -1:
                        ok = False
                        break
                    if x <= xx < x + w and y <= yy < y + h and ground_ok and self.g[yy][xx] not in ground_ok:
                        ok = False
                        break
                if not ok:
                    break
            if ok:
                self.stamp(gv, x, y)
                placed += 1
        return placed

    def patches(self, chip, count, wmin=3, wmax=6, hmin=2, hmax=4, area=None, ground_ok=(GRASS,), trim=True):
        """草むら・花畑などの 地面の かたまり"""
        x0, y0, x1, y1 = area or (2, 2, self.w - 3, self.h - 3)
        placed = 0
        for _ in range(300):
            if placed >= count:
                break
            w, h = self.rng.randint(wmin, wmax), self.rng.randint(hmin, hmax)
            x, y = self.rng.randint(x0, max(x0, x1 - w + 1)), self.rng.randint(y0, max(y0, y1 - h + 1))
            ok = True
            for yy in range(y - 1, y + h + 1):
                for xx in range(x - 1, x + w + 1):
                    if not self.inside(xx, yy) or self.road[yy][xx] or self.keep[yy][xx] or self.o[yy][xx] != -1 \
                            or self.g[yy][xx] not in ground_ok:
                        ok = False
            if not ok:
                continue
            # 角を すこし けずって 自然な 形に
            for yy in range(y, y + h):
                for xx in range(x, x + w):
                    corner = (xx in (x, x + w - 1)) and (yy in (y, y + h - 1))
                    if trim and corner and self.rng.random() < 0.6:
                        continue
                    self.g[yy][xx] = chip
            placed += 1

    def write(self):
        # 道の ふち：砂地の マップは 砂の 道（ふちが やわらかい）、ほかは 草の ふち（石の ふちは 草の 上で 岩に 見えるので 使わない）
        dune = any(v == C['dune'] for row in self.g for v in row)
        for row in self.g:
            for x, v in enumerate(row):
                if v in CSAND_CHIPS or (dune and v in SAND_CHIPS):
                    row[x] = DUNE_ROAD if dune else SAND
        base = '%02d_%s' % (self.sid, self.key)
        gpath, opath = MAPDIR + base + '.csv', MAPDIR + base + '_obj.csv'
        write_csv(gpath, self.g)
        write_csv(opath, self.o)
        return gpath, opath

def write_csv(path, rows):
    with open(path, 'wb') as f:
        f.write('\r\n'.join(','.join(str(v) for v in r) for r in rows).encode('cp932') + b'\r\n')

def write_text(path, text):
    with open(path, 'wb') as f:
        f.write(text.replace('\r\n', '\n').replace('\n', '\r\n').encode('cp932'))

def load_csv(path):
    rows = []
    for line in open(path, encoding='cp932'):
        line = line.strip()
        if line and not line.startswith('#'):
            rows.append([int(v) for v in line.split(',') if v.strip() != ''])
    return rows

# ---------- つながり（ワープ） ----------
WARPS = []      # (src_sid, x, y, dst_sid, dx, dy)

def edge_tiles(m, side, pos, width):
    out = []
    for i in range(width):
        if side == 'W':
            out.append(((0, pos + i), (1, pos + i)))
        elif side == 'E':
            out.append(((m.w - 1, pos + i), (m.w - 2, pos + i)))
        elif side == 'N':
            out.append(((pos + i, 0), (pos + i, 1)))
        elif side == 'S':
            out.append(((pos + i, m.h - 1), (pos + i, m.h - 2)))
    return out

def connect(a, side_a, pos_a, b, side_b, pos_b, width_a=3, width_b=None):
    width_b = width_b or width_a
    ea, eb = edge_tiles(a, side_a, pos_a, width_a), edge_tiles(b, side_b, pos_b, width_b)
    for i, (edge, _) in enumerate(ea):
        _, inner = eb[min(i, len(eb) - 1)]
        WARPS.append((a.sid, edge[0], edge[1], b.sid, inner[0], inner[1]))
    for i, (edge, _) in enumerate(eb):
        _, inner = ea[min(i, len(ea) - 1)]
        WARPS.append((b.sid, edge[0], edge[1], a.sid, inner[0], inner[1]))

def door_warp(town, door_tiles, inner_sid, inner_in, inner_exit):
    """建物の 入り口 ⇔ 中の マット"""
    out = (door_tiles[0][0], door_tiles[0][1] + 1)
    for i, (x, y) in enumerate(door_tiles):
        ix, iy = inner_in[min(i, len(inner_in) - 1)]
        WARPS.append((town.sid, x, y, inner_sid, ix, iy))
    for i, (x, y) in enumerate(inner_exit):
        dx, dy = door_tiles[min(i, len(door_tiles) - 1)]
        WARPS.append((inner_sid, x, y, town.sid, dx, dy + 1))

# ---------- 道路 ----------
def make_route(m, hub, theme, grass_patches=6):
    """出口から まんなか（hub）まで 道を つなぎ、草むら・木を おく"""
    hx, hy = hub
    for side, pos, width, kind in m.exits:
        if kind != 'land':
            continue
        if side in ('W', 'E'):
            xa, xb = (0, hx + width - 1) if side == 'W' else (hx, m.w - 1)
            m.path(xa, pos, xb, pos + width - 1)
            m.path(hx, min(pos, hy), hx + width - 1, max(pos + width - 1, hy + 2))
        else:
            ya, yb = (0, hy + width - 1) if side == 'N' else (hy, m.h - 1)
            m.path(pos, ya, pos + width - 1, yb)
            m.path(min(pos, hx), hy, max(pos + width - 1, hx + 2), hy + 2)
    t = THEMES[theme]
    if t.get('ground'):
        for y in range(m.h):
            for x in range(m.w):
                if m.g[y][x] == GRASS:
                    m.g[y][x] = t['ground']
    base = t.get('ground', GRASS)
    if t.get('fields'):
        m.patches(t['fields'], 3, 3, 5, 2, 3, ground_ok=(base,), trim=False)   # はたけは きれいな 長方形
    m.patches(t.get('tall', TALL), grass_patches, 3, 7, 2, 4, ground_ok=(base,))
    if base == GRASS:                                  # 砂の 上には 花畑を つくらない
        m.patches(FLOWER, 2, 2, 4, 2, 2, ground_ok=(base,))
    m.border_objs(t['border'], 1)
    m.scatter(t['decor'], t.get('decor_n', 10), ground_ok=(base,))
    if m.sid in ROUTE_SIGN:
        pass

THEMES = {
    'plain':   {'border': [TREE, TREE, BUSH], 'decor': [TREE, BUSH, PINE1]},
    'myth':    {'border': [TREE, C['autumn']], 'decor': [C['autumn'], TREE, grid('dragon')], 'decor_n': 8},
    'desert':  {'border': [C['cactus']], 'decor': [C['cactus'], grid('palm')], 'ground': C['dune'], 'tall': DTALL, 'decor_n': 12},
    'sunny':   {'border': [TREE, C['peach']], 'decor': [C['sunflower'], C['peach'], C['sunflower']], 'decor_n': 14},
    'coast':   {'border': [TREE, BUSH], 'decor': [grid('palm'), BUSH, TREE]},
    'bamboo':  {'border': [C['bamboo'], C['bamboo'], C['sakura']], 'decor': [C['bamboo'], C['sakura'], C['bamboo']], 'decor_n': 14},
    'festive': {'border': [TREE, C['autumn']], 'decor': [C['lantern'], C['autumn'], TREE], 'decor_n': 10},
    'food':    {'border': [TREE, C['mikan']], 'decor': [C['mikan'], TREE], 'fields': C['wheat'], 'decor_n': 8},
    'heal':    {'border': [TREE, C['mikan']], 'decor': [C['mikan'], C['mikan'], TREE], 'decor_n': 10},
    'grand':   {'border': [PINE1], 'decor': [TALL_PINE, STATUE], 'decor_n': 6},
}
ROUTE_SIGN = set()

def sea_map(m, islands=3):
    for y in range(m.h):
        for x in range(m.w):
            m.g[y][x] = WATER
    for _ in range(islands):
        w, h = m.rng.randint(3, 5), m.rng.randint(2, 3)
        x, y = m.rng.randint(3, m.w - w - 3), m.rng.randint(4, m.h - h - 6)
        m.fill(x, y, x + w - 1, y + h - 1, SAND)
        if m.rng.random() < 0.8:
            m.o[y + 1][x + w // 2] = C['palm'][1][0]          # 島は 2マス以上 あるので 木ぜんぶが 砂の 上
            m.o[y][x + w // 2] = C['palm'][0][0]

# =====================================================================
#                              町
# =====================================================================
PCOL = lambda name: C['palace_' + name]
HOUSES = [HOUSE_R, HOUSE_B]

def grand_city():
    m = Map(16, 'grand_city', 'グランドシティ', 56, 40, GRASS)
    m.exit('W', 19, 3, road=PAVE, length=2)
    m.exit('E', 19, 3, road=PAVE, length=2)
    m.walls()
    m.path(1, 19, 54, 21, PAVE)                        # 大通り
    # パレスの 中庭（かべで くぎる。門は 27・28 列）
    for x in range(1, 55):
        if x not in (27, 28):
            m.g[9][x] = WALL
    m.fill(1, 1, 54, 8, GRASS)
    m.path(27, 5, 28, 18, PAVE)
    m.path(20, 6, 35, 7, PAVE)
    m.building('palace', 25, 2, PCOL('grand'))
    m.stamp(PILLAR, 26, 8)
    m.stamp(PILLAR, 29, 8)
    m.guard = [(27, 9), (28, 9)]
    for x in (8, 18, 37, 47):
        m.stamp(FOUNTAIN, x, 3)
    m.patches(FLOWER, 6, 2, 4, 1, 2, area=(2, 1, 53, 7))
    # 通り（ごばんの目）
    m.path(1, 11, 54, 12, PAVE)
    m.path(1, 29, 54, 30, PAVE)
    m.path(8, 10, 9, 38, PAVE)
    m.path(46, 10, 47, 38, PAVE)
    m.path(1, 37, 54, 38, PAVE)                        # 南の 通り（ビルは この 通りに 面して たてる）
    m.path(27, 22, 28, 28, PAVE)
    m.path(22, 23, 33, 27, PAVE)                       # ひろば
    m.stamp(FOUNTAIN, 27, 24, force=True)
    m.stamp(grid('dragon'), 24, 24, force=True)
    m.stamp(grid('dragon'), 31, 24, force=True)
    m.building('chapel', 13, 24)
    m.building('shop', 40, 26)
    m.sign(2, 22, 'grand_city', ['ここは グランドシティ', 'リュウシ地方 いちばんの 都会の街'])
    # マナーの せんせいの 家（赤い屋根）と りょうりにんの 家（青い屋根）。中は ステージ13・14
    m.path(36, 35, 45, 35, PAVE)
    m.building('house:13', 36, 32, HOUSE_R)
    m.building('house:14', 40, 32, HOUSE_B)
    # 町の 人の 立つ ところ（Event.csv の ID → マス）。ふさがないように keep に する
    m.npcs = {
        '11': (26, 15),     # おとこのこ（宮殿の 門の ちかく）
        '12': (43, 28),     # おんなのこ（ショップの となり）
        '19': (17, 28),     # ふじん（聖堂の となり）
        '20': (23, 24),     # ほこらの もりびと（竜の 像の となり）
        '30': (24, 25),     # 竜の 像（しらべると もりびとの 話）
    }
    for (x, y) in m.npcs.values():
        m.keep[y][x] = True
    towers = [grid('tower_blue'), grid('tower_beige')]
    m.lots(towers + [OFFICE], 30, area=(1, 10, 54, 38), gap=0, ground_ok=(GRASS,))   # 中庭には たてない
    m.lots(towers, 10, area=(1, 31, 54, 36), gap=0)
    for x in range(4, 54, 4):
        for y in (18, 22, 10, 13):
            m.put(LAMP, x, y)
    m.scatter([TREE, BUSH], 14, area=(1, 10, 54, 38))
    return m

def kamishiro():
    """いまの カミシロタウン（32×24）は そのまま、東と 南に 新しい 町なみを 足して 48×36 に"""
    m = Map(3, 'kamishiro_town', 'カミシロタウン', 48, 36)
    og = load_csv(MAPDIR + '03_kamishiro_town.csv')
    oo = load_csv(MAPDIR + '03_kamishiro_town_obj.csv')
    if len(og[0]) == 32:                               # はじめての ときだけ（2回目からは 広げた CSV を 読む）
        for y in range(24):
            for x in range(32):
                m.g[y][x], m.o[y][x] = og[y][x], oo[y][x]
        m.o[0][13:19] = [-1] * 6
        m.o[1][13:19] = [-1] * 6
        m.o[2][13:19] = [-1] * 6
        m.stamp(grid('shrine'), 13, 0, force=True)
        for (x, y) in ((14, 3), (14, 4), (17, 3), (17, 4)):
            m.o[y][x] = -1
        m.o[3][14], m.o[3][15], m.o[3][16], m.o[3][17] = TORII[0]
        m.o[4][14], m.o[4][17] = TORII[1][0], TORII[1][3]
        for (x, y) in ((11, 2), (20, 2)):
            m.o[y][x], m.o[y + 1][x] = C['dragon'][0][0], C['dragon'][1][0]
        for y in (10, 11, 12):
            m.g[y][0] = WALL
    else:
        m.g, m.o = og, oo
        m.events.append((37, 13, 'ACTION', '', 'Data/Story/sign_kamishiro_east.txt', 0, ''))
        return finish_kamishiro(m)
    # 古い 町の 中の 道は さわらない
    for y in range(24):
        for x in range(32):
            if m.g[y][x] in (SAND, CSAND) or 0 <= m.g[y][x] < 26 and m.g[y][x] not in (6, 7, 8, 16, 17, 18):
                m.road[y][x] = True
            m.keep[y][x] = True
    # 外の かべ
    for y in range(36):
        for x in range(48):
            if (x in (0, 47) or y in (0, 35)) and not (x < 32 and y < 24):
                m.g[y][x] = WALL
    # 古い かべに 門を あける（東）と 南の 道を のばす
    m.path(26, 10, 46, 12, CSAND)
    m.path(15, 23, 16, 35, CSAND)
    m.path(1, 28, 46, 29, CSAND)
    m.path(38, 1, 39, 34, CSAND)
    # 新しい 区画
    m.stamp(grid('torii'), 37, 5, force=True)        # 東の 道を またぐ 鳥居
    m.stamp(grid('dragon'), 42, 2)
    m.stamp(grid('dragon'), 34, 2)
    m.stamp(FOUNTAIN, 25, 31)
    m.fill(3, 31, 10, 33, WATER)
    m.lots(HOUSES, 10, area=(1, 1, 46, 34))
    m.patches(FLOWER, 4, 2, 4, 2, 3, area=(1, 1, 46, 34))
    m.scatter([C['autumn'], TREE, C['sakura']], 18, area=(1, 1, 46, 34))
    m.sign(37, 13, 'kamishiro_east', ['カミシロタウン ひがし地区', 'りゅうを まつる 鳥居が たつ'])
    return finish_kamishiro(m)

def finish_kamishiro(m):
    m.h, m.w = len(m.g), len(m.g[0])
    # はじめて きたときの ナレーション（もとの town2_arrive は グランドシティへ うつした）
    write_text('Data/Story/kamishiro_arrive.txt',
               '// カミシロタウンに はじめて きたとき（1回だけ）\n#ナレーション\n'
               'カミシロタウンに ついた！\\nここは 竜の しんわが のこる 神話の土地。\n')
    m.events.append((0, 0, 'AUTO', '', 'Data/Story/kamishiro_arrive.txt', 1, ''))
    m.exits.append(('S', 15, 2, 'land'))
    return m

def shimoumi():
    """はじまりの町。いまの 32×32 は そのまま、東に 14 マス 広げる（出口は 新しい 東の はし）"""
    m = Map(0, 'shimoumi_town', 'シモウミタウン', 46, 32)
    og = load_csv(MAPDIR + '00_shimoumi_town.csv')
    oo = load_csv(MAPDIR + '00_shimoumi_town_obj.csv')
    if len(og[0]) != 32:
        m.g, m.o = og, oo
        return m
    for y in range(32):
        for x in range(32):
            m.g[y][x], m.o[y][x] = og[y][x], oo[y][x]
            m.keep[y][x] = True
        for x in range(32, 46):
            m.g[y][x] = og[y][30]
    for y in range(1, 26):                              # 東の 木の かべを とる
        if m.o[y][31] == TREE:
            m.o[y][31] = -1
    for y in range(32):
        for x in range(32, 46):
            if m.g[y][x] in (0, 1, 2, 10, 11, 12, 20, 21, 22):
                m.road[y][x] = True
    m.path(31, 17, 45, 19)
    m.path(37, 8, 38, 16)
    m.path(37, 20, 38, 25)
    for y in range(28, 31):                              # さんばし
        m.g[y][40] = BRIDGE_V
        m.g[y][41] = BRIDGE_V
    m.stamp(grid('boat'), 42, 30, force=True)
    m.stamp(HOUSE_B, 33, 4)
    m.stamp(HOUSE_R, 40, 4)
    m.stamp(HOUSE_R, 33, 21)
    m.stamp(grid('dragon'), 36, 13)
    m.patches(FLOWER, 3, 2, 3, 2, 2, area=(32, 1, 44, 25))
    m.border_objs([TREE], 1)
    for x in range(32, 46):                              # 海がわ（26 行め より 下）には 木を おかない
        for y in range(26, 32):
            if m.o[y][x] == TREE:
                m.o[y][x] = -1
    m.scatter([TREE, BUSH], 8, area=(32, 1, 44, 25))
    return m

def saround():
    m = Map(17, 'saround_town', 'サラウンドタウン', 48, 36, C['dune'])
    D = (C['dune'],)
    m.exit('S', 22, 3, road=CSAND)
    m.path(22, 6, 24, 35, CSAND)
    m.path(17, 6, 28, 7, CSAND)
    m.building('palace', 20, 3, PCOL('sound'))
    m.path(4, 18, 43, 19, CSAND)
    m.path(4, 28, 43, 29, CSAND)
    m.fill(3, 4, 11, 10, WATER)                          # オアシス
    m.fill(5, 11, 9, 11, WATER)
    m.fill(36, 22, 41, 25, WATER)
    m.building('chapel', 8, 13)
    m.building('shop', 34, 15)
    m.stamp(grid('dragon'), 26, 9)
    m.sign(21, 32, 'saround', ['ここは サラウンドタウン', 'すなに かこまれた 砂の町'])
    m.lots(HOUSES, 10, ground_ok=D)
    for (x, y) in ((2, 4), (12, 5), (12, 9), (2, 10), (10, 12), (35, 21), (42, 22), (35, 26)):
        if m.free(x, y - 1, 1, 2, ground_ok=D):
            m.stamp(grid('palm'), x, y - 1)
    m.border_objs([C['cactus']])
    m.scatter([C['cactus'], grid('palm'), C['cactus']], 26, ground_ok=D)
    return m

def sunny():
    m = Map(18, 'sunny_city', 'サニーシティ', 48, 36)
    m.exit('N', 22, 3)
    m.exit('S', 22, 3)
    m.exit('W', 17, 3)
    m.path(22, 0, 24, 35)
    m.path(0, 17, 24, 19)
    m.path(25, 9, 37, 10)
    m.path(35, 11, 36, 27)
    m.path(4, 27, 43, 28)
    m.building('palace', 34, 6, PCOL('sunny'))
    m.path(9, 12, 10, 16)
    m.building('chapel', 8, 7)
    m.path(31, 24, 31, 26)
    m.building('shop', 30, 21)
    m.stamp(grid('dragon'), 26, 13)
    m.sign(21, 21, 'sunny', ['ここは サニーシティ', 'いつも おひさまが かがやく 晴れの街'])
    for y in range(30, 34):                              # ひまわり畑
        for x in range(26, 45):
            if (x + y) % 2 == 0:
                m.put(C['sunflower'], x, y)
    for y in range(2, 6):                                # 桃の 木の 畑
        for x in range(28, 46, 2):
            m.put(C['peach'], x, y)
    m.lots(HOUSES, 10)
    m.patches(FLOWER, 6, 2, 4, 2, 3)
    m.border_objs([TREE, C['peach']])
    m.scatter([C['peach'], C['sunflower'], TREE], 16)
    return m

def tomono():
    m = Map(19, 'tomono_town', 'トモノタウン', 48, 36)
    m.exit('E', 12, 3)
    m.fill(0, 23, 47, 25, SAND)                          # 砂浜
    m.fill(0, 26, 47, 26, SHORE)
    m.fill(0, 27, 47, 35, WATER)
    m.path(4, 12, 47, 14)
    m.path(20, 6, 21, 11)
    m.building('palace', 18, 3, PCOL('tomono'))
    m.path(6, 9, 7, 11)
    m.building('chapel', 5, 4)
    m.path(31, 10, 31, 11)
    m.building('shop', 30, 7)
    m.path(24, 15, 26, 25)
    m.path(4, 19, 44, 20)
    for px in (13, 34):                                  # さんばし
        m.path(px, 23, px + 1, 25)
        for y in range(26, 32):
            m.g[y][px] = BRIDGE_V
            m.g[y][px + 1] = BRIDGE_V
    for (x, y) in ((10, 29), (16, 31), (31, 28), (37, 30), (24, 33)):
        m.stamp(grid('boat'), x, y, force=True)
    m.stamp(grid('lighthouse'), 44, 21)
    m.stamp(grid('dragon'), 28, 15)
    m.sign(45, 11, 'tomono', ['ここは トモノタウン', 'しおかぜ かおる 海辺の町'])
    m.lots(HOUSES, 12, area=(1, 1, 46, 22))
    for (x, y) in ((3, 22), (9, 22), (19, 22), (29, 22), (40, 22)):
        if m.free(x, y, 1, 2):
            m.stamp(grid('palm'), x, y)
    m.border_objs([TREE, BUSH])
    m.scatter([TREE, BUSH, grid('palm')], 12, area=(1, 1, 46, 21))
    return m

def iyokaze():
    m = Map(20, 'iyokaze_city', 'イヨカゼシティ', 48, 36)
    m.fill(0, 0, 3, 35, WATER)
    m.exit('W', 17, 3, kind='sea')
    m.exit('E', 17, 3)
    m.path(4, 17, 47, 19)
    m.path(23, 6, 24, 16)
    m.building('palace', 21, 3, PCOL('iyokaze'))
    m.path(9, 13, 10, 16)
    m.building('chapel', 8, 8)
    m.path(35, 14, 35, 16)
    m.building('shop', 34, 11)
    m.path(5, 25, 44, 26)
    m.path(23, 20, 24, 24)
    for (x, y) in ((7, 21), (14, 21), (7, 28), (14, 28)):  # 温泉
        m.stamp(grid('onsen'), x, y)
    m.stamp(grid('dragon'), 27, 8)
    m.sign(44, 15, 'iyokaze', ['ここは イヨカゼシティ', 'ゆけむり ただよう 癒しの街'])
    m.lots([grid('jhouse')], 8, area=(20, 1, 46, 34))
    for x in range(6, 46, 3):
        m.put(C['lantern'], x, 16)
        m.put(C['lantern'], x, 20)
    for y in range(2, 7):                                # みかん畑
        for x in range(34, 46, 2):
            m.put(C['mikan'], x, y)
    m.border_objs([TREE, C['mikan']])
    m.scatter([C['mikan'], C['mikan'], TREE], 14)
    return m

def blade():
    m = Map(21, 'blade_town', 'ブレイドタウン', 48, 36)
    m.exit('N', 22, 3, road=CSAND)
    m.path(22, 0, 24, 20, CSAND)
    m.path(6, 19, 41, 20, CSAND)
    m.path(16, 21, 17, 31, CSAND)
    m.path(30, 21, 31, 31, CSAND)
    m.path(16, 30, 31, 31, CSAND)
    m.building('palace', 20, 27, PCOL('blade'))
    m.path(7, 11, 21, 12, CSAND)
    m.building('chapel', 6, 6)
    m.path(25, 11, 37, 12, CSAND)
    m.building('shop', 36, 8)
    m.stamp(grid('dragon'), 26, 14)
    m.sign(21, 3, 'blade', ['ここは ブレイドタウン', 'さむらいの こころが いきる 武士の町'])
    for y in range(2, 18, 3):                            # 桜なみき
        m.put(C['sakura'], 20, y)
        m.put(C['sakura'], 26, y)
    m.lots([grid('jhouse')], 12)
    for (x0, y0) in ((2, 24), (37, 24), (2, 2)):          # 竹やぶ
        for y in range(y0, y0 + 8):
            for x in range(x0, x0 + 8):
                if m.rng.random() < 0.55:
                    m.put(C['bamboo'], x, y)
    m.border_objs([C['bamboo'], C['bamboo'], C['sakura']])
    m.scatter([C['sakura'], C['bamboo']], 12)
    return m

def waltz():
    m = Map(22, 'waltz_town', 'ワルツタウン', 48, 36)
    m.exit('N', 22, 3)
    m.path(22, 0, 24, 12)
    m.path(12, 12, 35, 22)                               # おどりの ひろば
    m.stamp(grid('yagura'), 22, 15, force=True)
    m.path(16, 23, 17, 32)
    m.path(16, 31, 31, 32)
    m.building('palace', 20, 28, PCOL('waltz'))
    m.path(5, 11, 12, 12)
    m.building('chapel', 4, 6)
    m.path(35, 10, 39, 11)
    m.building('shop', 38, 7)
    m.stamp(grid('dragon'), 28, 4)
    m.sign(21, 4, 'waltz', ['ここは ワルツタウン', 'まつりばやしが ひびく 舞踊の町'])
    for x in range(12, 36, 3):                           # ひろばを かこむ ちょうちん
        m.put(C['lantern'], x, 11)
        m.put(C['lantern'], x, 23)
    for (x, y) in ((13, 13), (32, 13), (13, 19), (32, 19)):   # 屋台
        m.stamp(grid('stall_red' if x < 20 else 'stall_green'), x, y, force=True)
    m.lots(HOUSES, 10)
    m.border_objs([TREE, C['autumn']])
    m.scatter([C['autumn'], C['lantern'], TREE], 14)
    return m

def setoka():
    m = Map(23, 'setoka_city', 'セトカシティ', 48, 36)
    m.exit('W', 17, 3)
    m.exit('E', 17, 3)
    m.exit('S', 22, 3)
    m.path(0, 17, 47, 19)
    m.path(22, 20, 24, 35)
    m.path(22, 6, 23, 16)
    m.building('palace', 20, 3, PCOL('setoka'))
    for i, x in enumerate(range(2, 46, 3)):              # 市場どおり（屋台が ならぶ）
        if x + 1 >= 20 and x <= 25:
            continue
        m.stamp(grid('stall_red' if i % 2 == 0 else 'stall_green'), x, 15)
        if not (x + 1 >= 21 and x <= 25):
            m.stamp(grid('stall_green' if i % 2 == 0 else 'stall_red'), x, 20)
    m.path(7, 30, 21, 31)
    m.building('chapel', 6, 25)
    m.path(25, 29, 35, 30)
    m.building('shop', 34, 26)
    m.stamp(grid('dragon'), 26, 8)
    m.sign(21, 10, 'setoka', ['ここは セトカシティ', 'おいしい においが あふれる 食の街'])
    m.fill(2, 2, 9, 7, C['wheat'])
    m.fill(37, 2, 45, 7, C['wheat'])
    m.fill(38, 32, 45, 34, C['wheat'])
    m.path(4, 11, 21, 12)
    m.path(24, 11, 43, 12)
    m.lots(HOUSES, 10)
    m.border_objs([TREE, C['mikan']])
    m.scatter([C['mikan'], TREE], 12)
    return m

def gate_town():
    m = Map(24, 'gate_town', 'せきしょの町', 36, 28)
    m.exit('W', 13, 3, road=PAVE, length=2)
    m.exit('N', 17, 3, road=PAVE, length=2)
    m.walls()
    m.path(1, 13, 19, 15, PAVE)
    m.path(17, 1, 19, 12, PAVE)
    m.stamp(PILLAR, 16, 0, force=True)
    m.stamp(PILLAR, 20, 0, force=True)
    m.path(5, 11, 6, 12, PAVE)
    m.building('chapel', 4, 6)
    m.path(20, 11, 24, 12, PAVE)
    m.building('shop', 23, 8)
    m.path(2, 21, 33, 22, PAVE)
    m.path(17, 16, 19, 20, PAVE)
    m.stamp(grid('dragon'), 12, 7)
    m.stamp(FOUNTAIN, 26, 17)
    m.sign(15, 17, 'gate_town', ['ここは せきしょの町（なまえ みてい）', 'この さき グランドロード'])
    m.lots(HOUSES, 6, area=(1, 1, 34, 26))
    m.scatter([TALL_PINE, TREE], 12, area=(1, 1, 34, 26))
    return m

# =====================================================================
#                       パレス・回復・店の 中
# =====================================================================
PALACE_SRC = (4, '04_kamishiro_palace')
CHAPEL_SRC = (8, '08_kamishiro_chapel')
SHOP_SRC = (9, '09_kamishiro_shop')

def recolor_palace_inner(g, o, color):
    # ほかの パレスの 色に なっていても、いったん もとの 番号に もどしてから 色を つける
    back = {}
    for key, v in C.items():
        if key.startswith('palace_inner_'):
            for src, n in v.items():
                back[n] = int(src)
    g = [[back.get(c, c) for c in r] for r in g]
    o = [[back.get(c, c) for c in r] for r in o]
    inner = C['palace_inner_' + color]
    g2 = [[inner.get(str(c), c) if c == 58 else c for c in r] for r in g]
    o2 = [[inner.get(str(c), c) if c in (43, 36, 37, 46, 47) else c for c in r] for r in o]
    return g2, o2

def copy_interior(src, sid, key, name, transform=None):
    _, base = src
    g = load_csv(MAPDIR + base + '.csv')
    o = load_csv(MAPDIR + base + '_obj.csv')
    if transform:
        g, o = transform(g, o)
    m = Map(sid, key, name, len(g[0]), len(g))
    m.g, m.o = g, o
    return m

# =====================================================================
#                              組み立て
# =====================================================================
def main():
    maps = {}
    def add(m):
        maps[m.sid] = m
        return m

    shimoumi_exits = []
    towns = [shimoumi(), grand_city(), kamishiro(), saround(), sunny(), tomono(), iyokaze(), blade(), waltz(), setoka(), gate_town()]
    for t in towns:
        add(t)
    T = {t.key: t for t in towns}

    def route(sid, key, name, w, h, exits, theme, hub=None, patches=6, prep=None):
        m = Map(sid, key, name, w, h)
        if prep:
            prep(m)
        for e in exits:
            m.exit(*e)
        make_route(m, hub or (w // 2 - 1, h // 2 - 1), theme, patches)
        return add(m)

    R3 = route(30, 'route3', '3ばんどうろ', 48, 24, [('W', 10), ('S', 8), ('S', 16), ('N', 26), ('S', 40), ('E', 10)], 'plain', hub=(23, 10), patches=8)
    R4 = route(31, 'route4', '4ばんどうろ', 24, 32, [('S', 10), ('N', 10)], 'myth', hub=(10, 14))
    R5 = route(32, 'route5', '5ばんどうろ', 32, 24, [('W', 10), ('N', 26)], 'desert', hub=(26, 10))
    R6 = route(33, 'route6', '6ばんどうろ', 24, 32, [('S', 10), ('N', 10)], 'desert', hub=(10, 14))
    R7 = route(34, 'route7', '7ばんどうろ', 24, 24, [('N', 10), ('S', 10)], 'sunny', hub=(10, 10))
    def r8prep(m):
        m.fill(0, 15, m.w - 1, 15, SHORE)
        m.fill(0, 16, m.w - 1, m.h - 1, WATER)
    R8 = route(35, 'route8', '8ばんどうろ', 32, 20, [('W', 8), ('E', 8)], 'coast', hub=(14, 8), prep=r8prep, patches=4)
    def r9prep(m):
        for y in range(m.h):
            for x in range(m.w):
                if x <= 3 or x >= m.w - 4:
                    m.g[y][x] = WATER
    R9 = route(36, 'route9', '9ばんどうろ', 24, 40, [('N', 10), ('S', 10)], 'coast', hub=(10, 18), prep=r9prep, patches=6)
    def r10prep(m):
        m.fill(0, 18, m.w - 1, 18, SHORE)
        m.fill(0, 19, m.w - 1, m.h - 1, WATER)
    R10 = route(37, 'route10', '10ばんどうろ', 24, 24, [('N', 10)], 'coast', hub=(10, 12), prep=r10prep, patches=4)
    R10.path(10, 12, 12, 17)
    for y in range(18, 22):                            # 海へ つきでた さんばし（波乗りが できたら この先へ）
        R10.g[y][11] = BRIDGE_V
    R10.exits.append(('S', 10, 3, 'sea'))
    S2 = add(Map(45, 'suido2', '2すいどう', 24, 24))
    sea_map(S2, 2)
    S2.fill(0, 19, 23, 23, GRASS)
    S2.fill(0, 18, 23, 18, SHORE)
    S2.exits += [('N', 10, 3, 'sea')]
    S2.exit('S', 10, 3)
    S2.path(10, 19, 12, 23)
    S2.border_objs([TREE, BUSH])
    R11 = route(38, 'route11', '11ばんどうろ', 56, 24, [('W', 10), ('S', 12), ('N', 28), ('N', 38), ('E', 10)], 'heal', hub=(26, 10), patches=10)
    R12 = route(39, 'route12', '12ばんどうろ', 24, 32, [('N', 10), ('S', 10), ('E', 14)], 'bamboo', hub=(10, 14))   # 東は しろがね雪原
    R13 = route(40, 'route13', '13ばんどうろ', 24, 32, [('N', 10), ('S', 10)], 'festive', hub=(10, 14))
    R14 = route(41, 'route14', '14ばんどうろ', 40, 24, [('W', 10), ('N', 8), ('E', 10)], 'food', hub=(18, 10), patches=7)
    R15 = route(42, 'route15', '15ばんどうろ', 24, 32, [('N', 10), ('S', 10)], 'sunny', hub=(10, 14))
    GR = route(43, 'grand_road', 'グランドロード', 24, 40, [('S', 10), ('N', 10)], 'grand', hub=(10, 18), patches=8)
    for y in range(0, 40):                             # 石だたみの 大通り
        for x in range(10, 13):
            if GR.road[y][x]:
                GR.g[y][x] = CSAND
    S1 = add(Map(44, 'suido1', '1すいどう', 32, 32))
    sea_map(S1, 4)
    S1.exits += [('N', 4, 3, 'sea'), ('E', 14, 3, 'sea')]

    # ---- 道どうしの つながり ----
    R1, R2 = 1, 2
    connect(R3, 'W', 10, Stub(R2, 32, 22), 'E', 10)
    connect(R3, 'N', 26, R4, 'S', 10)
    # 4ばんどうろ ⇔ カミシロタウン は イワネの どうくつを とおる（Tools/make_dungeons.py が つなぐ）
    connect(R3, 'E', 10, R5, 'W', 10)
    connect(R5, 'N', 26, R6, 'S', 10)
    connect(R6, 'N', 10, T['saround_town'], 'S', 22)
    connect(R3, 'S', 40, R7, 'N', 10)
    connect(R7, 'S', 10, T['sunny_city'], 'N', 22)
    connect(T['sunny_city'], 'W', 17, R8, 'E', 8)
    connect(R8, 'W', 8, T['tomono_town'], 'E', 12)
    connect(T['sunny_city'], 'S', 22, R15, 'N', 10)
    connect(R15, 'S', 10, R14, 'N', 8)
    connect(R3, 'S', 8, R9, 'N', 10)
    connect(R9, 'S', 10, R11, 'N', 28)
    connect(R3, 'S', 16, R10, 'N', 10)
    connect(R10, 'S', 10, S2, 'N', 10)
    connect(S2, 'S', 10, R11, 'N', 38)
    connect(R11, 'W', 10, T['iyokaze_city'], 'E', 17)
    connect(R11, 'S', 12, R12, 'N', 10)
    connect(R12, 'S', 10, T['blade_town'], 'N', 22)
    connect(R11, 'E', 10, T['setoka_city'], 'W', 17)
    connect(T['setoka_city'], 'S', 22, R13, 'N', 10)
    connect(R13, 'S', 10, T['waltz_town'], 'N', 22)
    connect(T['setoka_city'], 'E', 17, R14, 'W', 10)
    connect(R14, 'E', 10, T['gate_town'], 'W', 13)
    connect(T['gate_town'], 'N', 17, GR, 'S', 10)
    # 1ばんどうろ ⇔ グランドシティ は こもれびの もりを とおる（Tools/make_forest.py が つなぐ）
    connect(T['grand_city'], 'E', 19, Stub(2, 32, 22), 'W', 8)
    connect(T['shimoumi_town'], 'S', 4, S1, 'N', 4)
    connect(T['shimoumi_town'], 'E', 17, Stub(1, 32, 32), 'W', 17)
    connect(S1, 'E', 14, T['iyokaze_city'], 'W', 17)
    # グランドロード → 大宮殿（いまの ステージ5）
    # グランドロード ⇔ 大宮殿 は チャンピオンロードを とおる（Tools/make_dungeons.py が つなぐ）

    # ---- 建物の 中 ----
    import make_palaces
    inner = {}
    palace_color = {16: 'grand', 17: 'sound', 18: 'sunny', 19: 'tomono', 20: 'iyokaze', 21: 'blade', 22: 'waltz', 23: 'setoka'}
    palace_sid = {16: 4}
    psid = 50
    for tsid in (17, 18, 19, 20, 21, 22, 23):
        palace_sid[tsid] = psid
        psid += 1
    for i, tsid in enumerate([16, 17, 18, 19, 20, 21, 22, 23, 24]):
        t = maps[tsid]
        for kind, door in t.doors:
            if kind == 'palace':
                ps = palace_sid[tsid]
                col = palace_color[tsid]
                pm = copy_interior(PALACE_SRC, ps, 'palace_' + col if ps != 4 else 'kamishiro_palace',
                                   PALACE_NAMES[col], lambda g, o, c=col: recolor_palace_inner(g, o, c))
                add(pm)
                door_warp(t, door, ps, make_palaces.ENTRY_IN, make_palaces.ENTRY_EXIT)   # パレスの 大きさは Tools/make_palaces.py
            elif kind == 'chapel':
                cs = 60 + i
                add(copy_interior(CHAPEL_SRC, cs, t.key + '_chapel', ''))
                door_warp(t, door, cs, [(9, 9), (10, 9)], [(9, 10), (10, 10)])
                inner.setdefault('chapel', []).append(cs)
            elif kind.startswith('house:'):
                door_warp(t, door, int(kind.split(':')[1]), [(9, 8)], [(9, 9)])
            elif kind == 'shop':
                ss = 70 + i
                add(copy_interior(SHOP_SRC, ss, t.key + '_shop', ''))
                door_warp(t, door, ss, [(9, 8)], [(9, 9)])
                inner.setdefault('shop', []).append(ss)
    return maps, inner, palace_sid, palace_color

PALACE_NAMES = {
    'grand': 'グランドシティの宮殿', 'sound': 'サラウンドの宮殿', 'tomono': 'トモノの宮殿', 'setoka': 'セトカの宮殿',
    'blade': 'ブレイドの宮殿', 'iyokaze': 'イヨカゼの宮殿', 'waltz': 'ワルツの宮殿', 'sunny': 'サニーの宮殿',
}

class Stub:
    """いまある マップ（CSV を 作りなおさない もの）の かわり"""
    def __init__(self, sid, w, h):
        self.sid, self.w, self.h = sid, w, h



# =====================================================================
#                        データファイルに 書き出す
# =====================================================================
REGION_MARK = '# ---- リュウシ地方'

def read_lines(path, cut_region=False):
    raw = open(path, 'rb').read().decode('cp932')
    lines = raw.replace('\r\n', '\n').rstrip('\n').split('\n')
    if cut_region:
        # まえに 作った ぶん（しるしの 行から あと）は すてて 作りなおす
        for i, l in enumerate(lines):
            if l.startswith(REGION_MARK):
                return lines[:i]
    return lines

def write_lines(path, lines):
    with open(path, 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))

ENCOUNTERS = {   # ステージ → (出やすさ%, レベル下, レベル上, [(モンスター, 重み) か (モンスター, 重み, レベル下, レベル上)])
    30: (10, 8, 12, [(16, 20), (13, 15), (10, 12), (18, 12), (81, 12), (104, 10), (39, 8), (42, 5), (14, 5, 12, 14), (1, 2), (4, 2), (7, 2)]),
    31: (10, 10, 14, [(29, 22), (46, 15), (44, 12), (31, 12), (89, 12), (13, 10), (48, 4)]),
    32: (10, 12, 16, [(18, 20), (85, 18), (23, 12), (26, 12), (87, 10), (19, 5, 16, 17), (4, 5), (64, 3)]),
    33: (12, 14, 18, [(35, 18), (87, 15), (19, 15, 16, 18), (23, 10), (67, 10), (26, 10), (27, 4, 18, 19), (64, 4)]),
    34: (10, 12, 16, [(33, 20), (76, 18), (81, 12), (99, 12), (62, 10), (14, 10), (91, 5), (1, 3), (77, 3, 16, 17)]),
    35: (10, 14, 18, [(71, 20), (69, 20), (101, 12), (74, 12), (94, 10), (54, 8), (7, 5), (73, 3)]),
    36: (10, 16, 20, [(54, 18), (71, 15), (101, 12), (94, 12), (74, 10), (11, 10, 18, 20), (55, 6, 18, 20)]),
    37: (10, 16, 20, [(69, 25), (54, 15), (83, 12), (71, 12), (14, 10), (7, 5), (73, 4), (70, 1, 22, 24)]),
    38: (12, 18, 23, [(77, 15), (91, 12), (42, 12), (11, 12), (14, 12), (17, 12, 18, 22), (79, 10), (33, 8), (81, 8), (34, 8, 20, 23)]),
    39: (12, 20, 25, [(60, 15), (57, 15), (46, 10), (104, 10), (14, 10), (58, 5), (105, 3, 26, 27), (103, 1)]),
    40: (12, 22, 27, [(50, 15), (108, 10), (29, 10), (111, 10), (11, 10), (91, 8), (42, 8), (14, 8), (30, 5, 26, 27), (93, 3), (107, 2), (106, 1)]),
    41: (12, 24, 30, [(21, 15), (17, 12), (80, 10), (27, 10), (88, 10), (11, 10), (67, 8), (22, 4), (68, 3, 28, 30), (86, 3, 28, 30), (15, 3, 26, 30), (5, 2)]),
    42: (12, 20, 25, [(99, 15), (34, 12), (77, 12), (62, 10), (83, 10), (37, 10), (14, 10), (96, 8), (2, 2)]),
    43: (15, 35, 45, [(12, 6), (15, 6), (20, 5), (28, 5, 36, 45), (36, 5), (38, 5), (45, 5), (51, 5), (53, 5), (61, 5), (72, 5), (75, 5), (84, 5), (90, 5), (100, 5), (110, 5), (112, 5, 36, 45), (41, 4), (43, 4), (92, 4), (95, 4), (102, 4), (59, 3, 38, 45), (25, 3, 38, 45), (97, 3), (32, 3), (49, 3), (65, 3), (56, 3, 36, 45), (78, 3), (63, 3), (47, 2), (3, 2), (6, 2), (9, 2), (98, 1), (113, 1)]),
}

NEW_BLOCK = []

def blocked_new_chips():
    ids = set()
    for name in ('cactus', 'bamboo', 'sakura', 'mikan', 'peach', 'sunflower', 'lantern', 'autumn'):
        ids.add(C[name])
    for name in ('palm', 'dragon', 'boat', 'lighthouse', 'stall_red', 'stall_green', 'tower_blue', 'tower_beige',
                 'jhouse', 'yagura', 'onsen', 'shrine'):
        for row in C[name]:
            ids.update(row)
    t = C['torii']
    ids.update([t[0][0], t[0][3], t[1][0], t[1][3]])
    for key, v in C.items():
        if key.startswith('palace_') and not key.startswith('palace_inner_'):
            for r, row in enumerate(v):
                for c, n in enumerate(row):
                    if not (r == 2 and c in (2, 3)):       # 入り口は 通れる
                        ids.add(n)
        if key.startswith('palace_inner_'):
            for src, n in v.items():
                if src != '58':                            # じゅうたんは 通れる
                    ids.add(n)
    return sorted(ids)

def write_all(maps, inner, palace_sid, palace_color):
    for m in maps.values():
        m.write()

    # ---- StageList ----
    sl = read_lines(MAPDIR + 'StageList.csv', cut_region=True)
    out, have = [], set()
    for line in sl:
        if line.startswith('#') or not line.strip():
            out.append(line)
            continue
        c = line.split(',')
        sid = int(c[0])
        have.add(sid)
        if 'mapchip1.png' in c[3]:
            c[7] = str(ROWS)
        if sid == 4:
            c[8] = PALACE_NAMES['grand']
        out.append(','.join(c))
    out.append('# ---- リュウシ地方（Tools/make_region_maps.py で 作った マップ） ----')
    for sid in sorted(maps):
        if sid in have:
            continue
        m = maps[sid]
        base = '%02d_%s' % (sid, m.key)
        out.append('%d,%s%s.csv,%s%s_obj.csv,Data/Image/Map/mapchip1.png,64,64,10,%d,%s' % (sid, MAPDIR, base, MAPDIR, base, ROWS, m.name))
    write_lines(MAPDIR + 'StageList.csv', out)

    # ---- WarpList ----
    drop = {(3, 13), (13, 3), (3, 14), (14, 3), (0, 1), (1, 0), (1, 2), (2, 1), (2, 3), (3, 2), (3, 4), (4, 3), (3, 5), (5, 3)}
    wl = read_lines(MAPDIR + 'WarpList.csv', cut_region=True)
    out = []
    for line in wl:
        c = line.split(',')
        if not line.startswith('#') and len(c) >= 6 and c[0].strip().lstrip('-').isdigit():
            if (int(c[0]), int(c[3])) in drop:
                continue
        out.append(line)
    out.append('# ---- リュウシ地方（Tools/make_region_maps.py） ----')
    seen = set()
    for w in WARPS:
        if w[:3] in seen:
            continue
        seen.add(w[:3])
        out.append(','.join(str(v) for v in w))
    write_lines(MAPDIR + 'WarpList.csv', out)

    # ---- Event.csv ----
    ev = read_lines('Data/CSVData/Event.csv', cut_region=True)
    gt = maps[24]
    gx = [x for x in range(gt.w) if gt.road[1][x]]
    moved = {
        '9': (16,) + maps[16].guard[0], '10': (16,) + maps[16].guard[1],   # パレスの みはり → グランドシティの 門
        '17': (24, gx[0], 2), '18': (24, gx[1], 2),     # 大宮殿の 門番 → せきしょの町
        '13': (16, 0, 0),                               # 2番めの 町に ついた ナレーション → グランドシティ
    }
    for eid_, (x, y) in maps[16].npcs.items():           # カミシロタウンに いた 人 → グランドシティ（ストーリーの じゅんばん）
        moved[eid_] = (16, x, y)
    out, originals = [], {}
    for line in ev:
        c = line.split(',')
        if not line.startswith('#') and len(c) > 4:
            originals[c[0]] = c
            if c[1].strip() == '0' and c[0] in ('68', '69', '70', '71', '72'):
                c[2] = str(maps[0].w - 2)                 # はじまりの町の 東の 出口の 手前
                line = ','.join(c)
            if c[0] in moved:
                st, x, y = moved[c[0]]
                c[1], c[2], c[3] = str(st), str(x), str(y)
                line = ','.join(c)
        out.append(line)
    out.append('# ---- リュウシ地方（Tools/make_region_maps.py） ----')
    eid = 1000
    def add_ev(st, x, y, trig, cond, script, once, image):
        nonlocal eid
        out.append('%d,%d,%d,%d,%s,%s,%s,%d,%s' % (eid, st, x, y, trig, cond, script, once, image))
        eid += 1
    g18 = originals['18']
    add_ev(24, gx[2], 2, g18[4], g18[5], g18[6], int(g18[7]), g18[8])          # 3マスめの 門番
    for m in maps.values():
        for (x, y, trig, cond, script, once, image) in m.events:
            add_ev(m.sid, x, y, trig, cond, script, once, image)
    for cs in inner.get('chapel', []):
        for key in ('42', '43', '44'):
            o = originals[key]
            add_ev(cs, int(o[2]), int(o[3]), o[4], o[5], o[6], int(o[7]), o[8])
    for ss in inner.get('shop', []):
        for key in ('45', '46'):
            o = originals[key]
            add_ev(ss, int(o[2]), int(o[3]), o[4], o[5], o[6], int(o[7]), o[8])
    write_lines('Data/CSVData/Event.csv', out)

    # ---- EncounterList ----
    el = [l for l in read_lines('Data/CSVData/EncounterList.csv', cut_region=True) if not (l.split(',')[0].strip().isdigit() and int(l.split(',')[0]) >= 30)]
    el.append('# ---- リュウシ地方の 道路（Tools/make_region_maps.py） ----,,,,,,')
    for sid, (rate, lo, hi, mons) in sorted(ENCOUNTERS.items()):
        enc_chip = DTALL if any(DTALL in row for row in maps[sid].g) else TALL   # さばくは かれ草で 出る
        for ent in mons:
            mon, wgt = ent[0], ent[1]
            a, b = (ent[2], ent[3]) if len(ent) > 3 else (lo, hi)   # モンスターごとの レベル指定（省略可）
            el.append('%d,%d,%d,%d,%d,%d,%d' % (sid, enc_chip, rate, mon, a, b, wgt))
    write_lines('Data/CSVData/EncounterList.csv', el)

    # ---- BlockList ----
    bl = [l for l in read_lines(MAPDIR + 'BlockList.csv') if l.strip() != '-1,33']
    if '# ---- リュウシ地方の チップ（Tools/make_region_maps.py） ----' not in bl:
        bl.append('# ---- リュウシ地方の チップ（Tools/make_region_maps.py） ----')
        have = {l.strip() for l in bl}
        for n in blocked_new_chips():
            if '-1,%d' % n not in have:
                bl.append('-1,%d' % n)
    write_lines(MAPDIR + 'BlockList.csv', bl)

    # ---- TileAnim（鳥居の 横木は キャラより 上に） ----
    ta = read_lines(MAPDIR + 'TileAnim.csv')
    over = 'OVER,%d,%d' % (C['torii'][0][1], C['torii'][0][2])
    if over not in ta:
        ta += [',', '# 鳥居の 上の 横木（くぐる ので キャラより 上に 描く）', over]
    write_lines(MAPDIR + 'TileAnim.csv', ta)

    # ---- Palace.csv ----
    pl = read_lines('Data/CSVData/Palace.csv')
    head = [l for l in pl if l.startswith('#')]
    rows = {l.split(',')[0]: l.split(',') for l in pl if not l.startswith('#') and l.strip()}
    p1 = rows['1']
    new = head + [
        '1,グランドシティの宮殿,グランドシティ（都会の街）,%s,%s,%s' % (p1[3], p1[4], p1[5]),
        '2,サラウンドの宮殿,サラウンドタウン（砂の町）,0,すなのロザリオ,',
        '3,トモノの宮殿,トモノタウン（海辺の町）,0,なみのロザリオ,',
        '4,セトカの宮殿,セトカシティ（食の街）,0,うたげのロザリオ,',
        '5,ブレイドの宮殿,ブレイドタウン（武士の町）,0,やいばのロザリオ,',
        '6,イヨカゼの宮殿,イヨカゼシティ（癒しの街）,0,いやしのロザリオ,',
        '7,ワルツの宮殿,ワルツタウン（舞踊の町）,0,まいのロザリオ,',
        '8,サニーの宮殿,サニーシティ（晴れの街）,0,ひかりのロザリオ,',
    ]
    write_lines('Data/CSVData/Palace.csv', new)

    # ---- 「カミシロの宮殿」→「グランドシティの宮殿」 ----
    for path in ['Data/Story/gym_guard.txt', 'Data/Story/palace1_q1.txt', 'Data/Story/palace1_q2.txt',
                 'Data/Story/palace1_q3.txt', 'Data/Story/palace1_win.txt', 'Data/CSVData/PalaceQuiz.csv',
                 'Data/CSVData/Trainer.csv']:
        t = open(path, 'rb').read().decode('cp932')
        t2 = t.replace('カミシロの宮殿', 'グランドシティの宮殿').replace('カミシロの 宮殿', 'グランドシティの 宮殿')
        if t2 != t:
            open(path, 'wb').write(t2.encode('cp932'))

if __name__ == '__main__':
    write_all(*main())
    import make_desert_dungeon               # 5・6ばんどうろを 遺跡の 迷路に・ピラミッドを 作る
    make_desert_dungeon.main()
    import make_forest                       # 1ばんどうろ と グランドシティの あいだの もり
    make_forest.main()
    import make_dungeons                     # 洞窟・雪山・おばけやしき・チャンピオンロード
    make_dungeons.main()
    make_palaces.main()                      # パレスの 中（しかけ・クイズ・主）
    import make_world_detail                 # 道路を くねくね道に・町の 建物の 中と 住人・イベント（トレーナーより まえ）
    make_world_detail.main()
    import make_route_trainers               # 道路の トレーナー（いちばん さいご：マップが ぜんぶ できてから おく）
    make_route_trainers.main()
    import make_story                        # ストーリー・ムサホー団の アジト・まりあの せりふ（トレーナーを おいた あと）
    make_story.main()
    import make_battle_ext                   # とくせい・技の 追加効果・天気・なみのりの 技（どうぐの まえ：まきものが つかう）
    make_battle_ext.main_data()
    import make_breed                        # 性別・タマゴ・石／なつき／こうかんの 進化・あずかりや
    make_breed.main()
    import item_catalog                      # どうぐの 一覧・アイコン・町ごとの ショップ
    item_catalog.main()
    import make_orb_images                   # 宝珠の バトル演出の 画像と BallEffect.csv
    make_orb_images.main()
    import make_field_items                  # フィールドの ボールの アイテム（いちばん さいご：イベントと トレーナーが ぜんぶ おかれてから）
    make_field_items.main()
    make_battle_ext.main_field()             # 水の 上の モンスター・なみのりで いける 島の どうぐ
    import make_wild_new                     # 123〜146番の 野生
    make_wild_new.main()
    import make_guide                        # 新しい 要素を おしえてくれる 人（make_breed の あと）
    make_guide.main()
    import make_grand_palace                 # 大宮殿の 大広間と 四柱・統率者の へや
    make_grand_palace.main()
    import make_kokuhou                      # カミシロタウンの 黒宝の聖堂（外の 建物と 専用の へや）
    make_kokuhou.main()
    import make_ramen                        # セトカシティの ラーメン屋・本部の ソファ
    make_ramen.main()
    import make_talk                         # はかせの せりふ・町の 人の 口調
    make_talk.main()
    import make_story_se                     # ストーリーの 効果音（台本が ぜんぶ できてから）
    make_story_se.main()
    import make_story_bgm                    # 場面の 曲（効果音の あと）
    make_story_bgm.main()
    print('done')
