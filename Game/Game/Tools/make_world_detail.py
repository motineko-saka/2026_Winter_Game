# -*- coding: utf-8 -*-
"""
道路を ポケモンの 道路らしく し、町の 建物に 入れるように して、人と イベントを ふやす。

  python Tools/make_world_detail.py        （Game フォルダで 実行。make_region_maps.py の とちゅうでも よばれる）

1. 道路（1・2・3〜15ばんどうろ・グランドロード。さばくと すいどうは のぞく）
   ・木の かべで かこまれた くねくね道。わかれ道・いきどまり・ひらけた 草むら
   ・段差（上から だけ とびおりられる。チップ 1010=下 1013=左 1014=右）
   ・池・さく・花だん、道路の 看板、すんでいる 人、きのみの木（30分ごとに 実が なる）
2. 町
   ・入れなかった 家・ビル・旅館・おんせん・神社・灯台 ぜんぶに 中を 作る（ステージ 100〜）
   ・中には 住人。町ごとの はなし・ゲームの ヒント・まりあとの かけあい
   ・もらえる・こうかん・見せると くれる・図鑑の じょしゅ・おつかい などの イベント

作る／書きかえる もの（なんど 実行しても おなじに なる）：
  Data/Map/Mapcsv/<道路>.csv・_obj.csv（作りなおす）、1xx_interior_*.csv
  Data/Map/Mapcsv/StageList.csv・WarpList.csv・BlockList.csv（この ツールの 区切りの 中）
  Data/CSVData/Event.csv（区切りの 中）、Data/Story/wd_*.txt
  Data/Image/Map/mapchip1.png の 1010〜1014（段差）
"""
import collections
import heapq
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import town_voice  # noqa: E402

MAPDIR = 'Data/Map/Mapcsv/'
STORY = 'Data/Story/'
NPC = 'Data/Image/Character/Npc/'
ENC = 'cp932'
MARK = '# ---- 道路と 町の つくりこみ（Tools/make_world_detail.py） ----'
SHEET = 'Data/Image/Map/mapchip1.png'
SHEET_ROWS = 154

# ---------- チップ ----------
GRASS, TALL, FLOWER = 40, 41, 42
SAND = 11
SAND_CHIPS = {0, 1, 2, 10, 11, 12, 20, 21, 22}
WATER = 7
FENCE = 150
SIGN = 152
LEDGE_S, LEDGE_W, LEDGE_E = 1010, 1013, 1014
BERRY_TREES = [363, 364]               # みかん・もも の 木（きのみの木）
TREE, BUSH, PINE1 = 158, 159, 737
DECOR = {158, 159, 138, 148, 737, 360, 361, 362, 363, 364, 365, 366, 369, 370, 380, 371, 381, 139, 149}
TERRAIN_GROUND = {GRASS, TALL, FLOWER, 30, 31} | SAND_CHIPS

ROUTES = {
    # ステージ: (木, かざり, 草むらの チップ)
    1: ([TREE, TREE, BUSH], [BUSH, 365], TALL),
    2: ([TREE, TREE, BUSH], [BUSH, 365], TALL),
    30: ([TREE, TREE, BUSH], [BUSH, PINE1], TALL),
    31: ([TREE, 369], [369, TREE], TALL),
    34: ([TREE, 364], [365, 364], TALL),
    35: ([TREE, BUSH], [BUSH], TALL),
    36: ([TREE, BUSH], [BUSH], TALL),
    37: ([TREE, BUSH], [BUSH], TALL),
    38: ([TREE, 363], [363, BUSH], TALL),
    39: ([TREE, 362, TREE], [361, 362], TALL),     # 竹（361）は 草むらに 見えるので かざりだけ
    40: ([TREE, 369], [366, 369], TALL),
    41: ([TREE, 363], [363, BUSH], TALL),
    42: ([TREE, 364], [365, 364], TALL),
    43: ([PINE1, PINE1, TREE], [PINE1], TALL),
    45: ([TREE, BUSH, TREE], [370, BUSH], TALL),      # 2すいどうの 南の 陸（18行め から 下だけ）
}
LAND_FROM_ROW = {45: 18}      # この 行より 上は 海と 島（さわらない）
ROUTE_NAMES = {1: '1ばんどうろ', 2: '2ばんどうろ'}


# =====================================================================
#  ファイル
# =====================================================================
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


def sections(path):
    """ファイルを 区切り（# ---- ）ごとに わける → [(見出し, [行])]"""
    out, head, cur = [], '', []
    for l in read_lines(path):
        if l.startswith('# ---- '):
            out.append((head, cur))
            head, cur = l, []
        else:
            cur.append(l)
    out.append((head, cur))
    return out


def rows_of(lines):
    return [l.split(',') for l in lines if l and not l.startswith('#') and l.split(',')[0].strip().lstrip('-').isdigit()]


def csv_rows(path):
    return rows_of(read_lines(path))


def grid(path):
    return [[int(v) for v in l.split(',')] for l in open(path, encoding=ENC).read().split() if l]


def write_grid(path, g):
    with open(path, 'wb') as f:
        f.write(('\r\n'.join(','.join(str(v) for v in r) for r in g) + '\r\n').encode(ENC))


LINE_MAX = 30          # メッセージ 1行の 文字数（これより ながいと 空白で おりかえす）


def wrap_segment(seg):
    out = []
    while len(seg) > LINE_MAX:
        cut = max(seg.rfind(' ', 0, LINE_MAX + 1), seg.rfind('、', 0, LINE_MAX) + 1, seg.rfind('　', 0, LINE_MAX + 1))
        if cut <= 4:
            cut = LINE_MAX
        out.append(seg[:cut].rstrip(' 　'))
        seg = seg[cut:].lstrip(' 　')
    out.append(seg)
    return out


def wrap_script(text):
    """台本の 文の 行を おりかえす（1ページ 2行まで。あまれば つぎの ページ）"""
    lines = []
    for l in text.replace('\r\n', '\n').split('\n'):
        if not l or l.startswith(('@', '*', '#', '//')):
            lines.append(l)
            continue
        segs = []
        for s in l.split('\\n'):
            segs += wrap_segment(s)
        for i in range(0, len(segs), 2):
            lines.append('\\n'.join(segs[i:i + 2]))
    return '\n'.join(lines)


def write_text(path, text):
    with open(path, 'wb') as f:
        f.write(wrap_script(text).replace('\n', '\r\n').encode(ENC))


# =====================================================================
#  チップの 絵（段差）
# =====================================================================
def make_chips():
    from PIL import Image, ImageDraw
    sheet = Image.open(SHEET).convert('RGBA')
    T = 64

    def chip(n):
        return sheet.crop(((n % 10) * T, (n // 10) * T, (n % 10) * T + T, (n // 10) * T + T))

    def put(img, n):
        sheet.paste(img, ((n % 10) * T, (n // 10) * T))

    base = chip(GRASS).copy()

    def ledge(side):
        im = base.copy()
        d = ImageDraw.Draw(im)
        dark, mid, light, shadow = (62, 112, 52, 255), (88, 150, 70, 255), (150, 210, 110, 255), (40, 70, 40, 255)
        if side == 'S':
            d.rectangle((0, 40, 63, 52), fill=mid)
            d.rectangle((0, 50, 63, 56), fill=dark)
            d.line((0, 40, 63, 40), fill=light, width=2)
            d.line((0, 57, 63, 57), fill=shadow, width=2)
            for x in range(4, 64, 12):
                d.line((x, 43, x + 3, 48), fill=dark)
        else:
            x0 = 8 if side == 'W' else 44
            d.rectangle((x0, 0, x0 + 12, 63), fill=mid)
            dx = x0 if side == 'W' else x0 + 12
            d.rectangle((min(dx, dx + (-6 if side == 'W' else 6)), 0, max(dx, dx + (-6 if side == 'W' else 6)), 63), fill=dark)
            lx = x0 + 12 if side == 'W' else x0
            d.line((lx, 0, lx, 63), fill=light, width=2)
            for y in range(4, 64, 12):
                d.line((x0 + 4, y, x0 + 8, y + 3), fill=dark)
        return im

    put(ledge('S'), LEDGE_S)
    put(ledge('W'), LEDGE_W)
    put(ledge('E'), LEDGE_E)
    sheet.save(SHEET)


# =====================================================================
#  共通データ
# =====================================================================
class World:
    def __init__(self):
        self.stage = {}           # sid: [sid, ground, obj, sheet, ..., name]
        for c in csv_rows(MAPDIR + 'StageList.csv'):
            self.stage[int(c[0])] = c
        self.blocked = collections.defaultdict(set)
        for c in csv_rows(MAPDIR + 'BlockList.csv'):
            if len(c) > 1 and c[1].strip().isdigit():
                self.blocked[int(c[0])].add(int(c[1]))
        self.warps = [tuple(int(v) for v in c[:6]) for c in csv_rows(MAPDIR + 'WarpList.csv') if len(c) >= 6]
        # この あとで 作られる イベント・トレーナーは かぞえない（つくる じゅんばんで 結果が かわらない ように）
        later = {'Tools/make_story.py', 'Tools/make_field_items.py', 'Tools/make_battle_ext.py', 'Tools/make_world_detail.py'}
        self.events = collections.defaultdict(list)
        for head, lines in sections('Data/CSVData/Event.csv'):
            if any(k in head for k in later):
                continue
            for c in rows_of(lines):
                if len(c) > 4 and c[4] != 'AUTO':
                    self.events[int(c[1])].append((int(c[2]), int(c[3]), len(c) > 8 and c[8].strip() != ''))
        self.trainers = collections.defaultdict(list)
        for head, lines in sections('Data/CSVData/TrainerSpawn.csv'):
            if 'make_route_trainers' in head or 'make_world_detail' in head or 'make_story' in head:
                continue
            for c in rows_of(lines):
                d = {'UP': (0, -1), 'DOWN': (0, 1), 'LEFT': (-1, 0), 'RIGHT': (1, 0)}.get(c[4].strip(), (0, 1))
                self.trainers[int(c[0])].append((int(c[1]), int(c[2]), d, int(c[5]) if len(c) > 5 and c[5].strip().isdigit() else 3))

    def name(self, sid):
        c = self.stage.get(sid)
        n = c[8] if c is not None and len(c) > 8 else ''
        return n or ROUTE_NAMES.get(sid, '')

    def maps(self, sid):
        c = self.stage[sid]
        return grid(c[1]), (grid(c[2]) if c[2] and os.path.exists(c[2]) else None), c[1], c[2]

    def bl(self, sid):
        return self.blocked[-1] | self.blocked[sid]


# =====================================================================
#  道路
# =====================================================================
class RouteBuilder:
    def __init__(self, world, sid):
        self.w = world
        self.sid = sid
        self.g, self.o, self.gpath, self.opath = world.maps(sid)
        self.H, self.W = len(self.g), len(self.g[0])
        if self.o is None:
            self.o = [[-1] * self.W for _ in range(self.H)]
        self.rng = random.Random(sid * 4421 + 7)
        self.trees, self.decor, self.tall = ROUTES[sid]
        self.bset = world.bl(sid)
        self.events = []          # (x, y, trigger, cond, script, once, image)

    # ---- 判定 ----
    def inside(self, x, y):
        return 0 <= x < self.W and 0 <= y < self.H

    def walk_chip(self, x, y):
        gv, ov = self.g[y][x], self.o[y][x]
        if ov in (LEDGE_S, LEDGE_W, LEDGE_E):
            return False
        return gv not in self.bset and (ov < 0 or ov not in self.bset)

    def setup(self):
        H, W = self.H, self.W
        top = LAND_FROM_ROW.get(self.sid, 0)
        if top:
            # 陸の 上がわの 岸（チップ16 は「上が 砂・下が 海」の 絵なので、下が 陸の ときは へんに 見える）→ 草に
            for x in range(W):
                if self.g[top][x] == 16:
                    self.g[top][x] = GRASS
        # 作りなおせる マス（草・道・かざり）と、そのままの マス
        self.terrain = [[(y >= top) and (self.g[y][x] in TERRAIN_GROUND) and (self.o[y][x] < 0 or self.o[y][x] in DECOR)
                         for x in range(W)] for y in range(H)]
        self.fixed_walk = [[(not self.terrain[y][x]) and self.walk_chip(x, y) for x in range(W)] for y in range(H)]
        self.carve = [[False] * W for _ in range(H)]
        self.road = [[False] * W for _ in range(H)]
        self.protect = set()       # ふさいでは いけない マス（作りなおすときに かならず とおれる ように）
        self.solid = set()         # イベントの 絵などで ふさがる マス
        anchors = []
        for (s, x, y, d, dx, dy) in self.w.warps:
            if s == self.sid and self.inside(x, y):
                anchors.append((x, y))
            if d == self.sid and self.inside(dx, dy):
                anchors.append((dx, dy))
        for (x, y, img) in self.w.events[self.sid]:
            if not self.inside(x, y):
                continue
            if img or not self.walk_chip(x, y):
                self.solid.add((x, y))
                for ax, ay in ((x, y + 1), (x - 1, y), (x + 1, y), (x, y - 1)):
                    if self.inside(ax, ay) and (self.terrain[ay][ax] or self.fixed_walk[ay][ax]):
                        anchors.append((ax, ay))
                        break
            else:
                anchors.append((x, y))
        for (x, y, (dx, dy), sight) in self.w.trainers[self.sid]:
            self.solid.add((x, y))
            for k in range(1, sight + 1):
                if self.inside(x + dx * k, y + dy * k):
                    self.protect.add((x + dx * k, y + dy * k))
            anchors.append((x + dx, y + dy))
        # 橋などの とおれる マス（作りなおさない）も つながって いる ように
        seen = set()
        for y in range(H):
            for x in range(W):
                if self.fixed_walk[y][x] and (x, y) not in seen and (x, y) not in self.solid:
                    comp, st = [], [(x, y)]
                    seen.add((x, y))
                    while st:
                        cx, cy = st.pop()
                        comp.append((cx, cy))
                        for nx, ny in ((cx + 1, cy), (cx - 1, cy), (cx, cy + 1), (cx, cy - 1)):
                            if self.inside(nx, ny) and self.fixed_walk[ny][nx] and (nx, ny) not in seen:
                                seen.add((nx, ny))
                                st.append((nx, ny))
                    # 草地に となりあう ものだけ（海の 上の 出口などは のぞく）
                    touch = [p for p in comp if any(self.inside(p[0] + a, p[1] + b) and self.terrain[p[1] + b][p[0] + a]
                                                    for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))]
                    if touch:
                        anchors.append(touch[len(touch) // 2])
        # 同じ マスを まとめる
        top = LAND_FROM_ROW.get(self.sid, 0)
        if top:
            anchors.append((W // 2, top))       # 陸から 海へ 出られる（なみのり）ところを のこす
        out = []
        for a in anchors:
            if a not in out and (self.terrain[a[1]][a[0]] or self.fixed_walk[a[1]][a[0]]):
                out.append(a)
        self.anchors = out
        for a in out:
            self.protect.add(a)
        # でこぼこの 重み（くねくね させる）
        noise = [[self.rng.random() for _ in range(W)] for _ in range(H)]
        for _ in range(3):
            noise = [[sum(noise[yy][xx] for yy in range(max(0, y - 1), min(H, y + 2)) for xx in range(max(0, x - 1), min(W, x + 2)))
                      / len([1 for yy in range(max(0, y - 1), min(H, y + 2)) for xx in range(max(0, x - 1), min(W, x + 2))])
                      for x in range(W)] for y in range(H)]
        self.noise = noise

    # ---- 道を ほる ----
    def cost(self, x, y):
        if self.fixed_walk[y][x]:
            return 1.0
        if not self.terrain[y][x] or (x, y) in self.solid:
            return None
        edge = min(x, y, self.W - 1 - x, self.H - 1 - y)
        c = 1.0 + self.noise[y][x] * 9.0
        if edge <= 1:
            c += 25.0
        elif edge == 2:
            c += 6.0
        if self.carve[y][x]:
            c *= 0.35
        return c

    def astar(self, start, goals):
        goals = set(goals)
        dist = {start: 0.0}
        prev = {}
        pq = [(0.0, start)]
        while pq:
            d, p = heapq.heappop(pq)
            if p in goals:
                path = [p]
                while path[-1] in prev:
                    path.append(prev[path[-1]])
                return path[::-1]
            if d > dist.get(p, 1e18):
                continue
            x, y = p
            for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if not self.inside(nx, ny):
                    continue
                c = self.cost(nx, ny)
                if c is None and (nx, ny) not in goals:
                    continue
                nd = d + (c if c is not None else 1.0)
                if nd < dist.get((nx, ny), 1e18):
                    dist[(nx, ny)] = nd
                    prev[(nx, ny)] = p
                    heapq.heappush(pq, (nd, (nx, ny)))
        return None

    def dig(self, path, road=True, width=2):
        for i, (x, y) in enumerate(path):
            pts = [(x, y)]
            if width >= 2:
                # 進む 向きと 直角に もう1マス（はばを 2に）
                nx, ny = path[min(i + 1, len(path) - 1)]
                px, py = path[max(i - 1, 0)]
                horiz = abs(nx - px) >= abs(ny - py)
                pts.append((x, y + 1) if horiz else (x + 1, y))
            for (a, b) in pts:
                if self.inside(a, b) and self.terrain[b][a] and (a, b) not in self.solid:
                    self.carve[b][a] = True
                    if road:
                        self.road[b][a] = True

    def network(self):
        net = set()
        if not self.anchors:
            return
        first = self.anchors[0]
        net.add(first)
        self.carve[first[1]][first[0]] = self.terrain[first[1]][first[0]]
        rest = list(self.anchors[1:])
        while rest:
            rest.sort(key=lambda a: min(abs(a[0] - n[0]) + abs(a[1] - n[1]) for n in net))
            a = rest.pop(0)
            if a in net:
                continue
            # とちゅうに よりみち（くねくね させる）
            target = list(net)
            near = min(target, key=lambda n: abs(n[0] - a[0]) + abs(n[1] - a[1]))
            mx, my = (a[0] + near[0]) // 2, (a[1] + near[1]) // 2
            off = self.rng.randint(3, 7) * self.rng.choice((-1, 1))
            if abs(a[0] - near[0]) > abs(a[1] - near[1]):
                my += off
            else:
                mx += off
            mx = max(3, min(self.W - 4, mx))
            my = max(3, min(self.H - 4, my))
            path = None
            if self.terrain[my][mx]:
                p1 = self.astar(a, [(mx, my)])
                if p1:
                    for p in p1:
                        self.carve[p[1]][p[0]] = self.carve[p[1]][p[0]] or self.terrain[p[1]][p[0]]
                    p2 = self.astar((mx, my), target)
                    if p2:
                        path = p1 + p2[1:]
            if path is None:
                path = self.astar(a, target)
            if path is None:
                continue
            self.dig(path, road=True, width=2)
            net.update(path)
            for p in path:
                net.add(p)

    # ---- ひろば・草むら・池・わき道 ----
    def ellipse(self, cx, cy, rx, ry):
        pts = []
        for y in range(cy - ry, cy + ry + 1):
            for x in range(cx - rx, cx + rx + 1):
                if not self.inside(x, y):
                    continue
                v = ((x - cx) / (rx + 0.5)) ** 2 + ((y - cy) / (ry + 0.5)) ** 2
                if v <= 1.0 + (self.noise[y][x] - 0.5) * 0.6:
                    pts.append((x, y))
        return pts

    def clearings(self):
        roads = [(x, y) for y in range(self.H) for x in range(self.W) if self.road[y][x]]
        if not roads:
            return
        area = sum(1 for y in range(self.H) for x in range(self.W) if self.terrain[y][x])
        n = max(3, min(14, area // 75))
        self.rooms = []
        for k in range(n * 8):
            if len(self.rooms) >= n:
                break
            if k % 2 == 0:
                x, y = self.rng.choice(roads)
                dx, dy = self.rng.choice(((1, 0), (-1, 0), (0, 1), (0, -1)))
                d = self.rng.randint(3, 6)
                cx, cy = x + dx * d, y + dy * d
            else:
                # 道から はなれた 森の 中にも ひろば（ほそい 道で つなぐ）
                cx, cy = self.rng.randint(4, self.W - 5), self.rng.randint(4, self.H - 5)
                x, y = min(roads, key=lambda r: abs(r[0] - cx) + abs(r[1] - cy))
                if abs(x - cx) + abs(y - cy) > 14:
                    continue
            rx, ry = self.rng.randint(2, 5), self.rng.randint(2, 3)
            if not (3 <= cx < self.W - 3 and 3 <= cy < self.H - 3):
                continue
            pts = [p for p in self.ellipse(cx, cy, rx, ry) if self.terrain[p[1]][p[0]] and p not in self.solid
                   and min(p[0], p[1], self.W - 1 - p[0], self.H - 1 - p[1]) >= 2]
            if len(pts) < 8:
                continue
            if any(abs(cx - r[0]) + abs(cy - r[1]) < 6 for r in self.rooms):
                continue
            for (px, py) in pts:
                self.carve[py][px] = True
            # ひろばと 道を つなぐ
            path = self.astar((cx, cy), [(x, y)])
            if path:
                self.dig(path, road=False, width=1)
            self.rooms.append((cx, cy, rx, ry, pts))

    def side_paths(self):
        """いきどまりの わき道（さきに きのみの木 や どうぐ）"""
        self.dead_ends = []
        roads = [(x, y) for y in range(self.H) for x in range(self.W) if self.road[y][x]]
        for _ in range(40):
            if len(self.dead_ends) >= 3 or not roads:
                break
            x, y = self.rng.choice(roads)
            dx, dy = self.rng.choice(((1, 0), (-1, 0), (0, 1), (0, -1)))
            L = self.rng.randint(4, 8)
            ex, ey = x + dx * L, y + dy * L
            if not (2 <= ex < self.W - 2 and 2 <= ey < self.H - 2) or not self.terrain[ey][ex] or self.carve[ey][ex]:
                continue
            path = self.astar((x, y), [(ex, ey)])
            if not path or len(path) > L + 6:
                continue
            if sum(1 for p in path if self.carve[p[1]][p[0]]) > 3:
                continue
            for p in path:
                self.carve[p[1]][p[0]] = self.carve[p[1]][p[0]] or self.terrain[p[1]][p[0]]
            self.dead_ends.append((ex, ey))

    # ---- つながりの たしかめ ----
    def walkable_now(self, x, y, extra_solid=()):
        if (x, y) in self.solid or (x, y) in extra_solid:
            return False
        if self.terrain[y][x]:
            return self.carve[y][x] and self.o[y][x] < 0
        return self.fixed_walk[y][x]

    def connected(self, extra_solid=()):
        need = [a for a in self.anchors]
        if not need:
            return True
        start = need[0]
        seen = {start}
        st = [start]
        while st:
            x, y = st.pop()
            for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if self.inside(nx, ny) and (nx, ny) not in seen and self.walkable_now(nx, ny, extra_solid):
                    seen.add((nx, ny))
                    st.append((nx, ny))
        if not all(a in seen for a in need):
            return False
        # 歩ける マスは ぜんぶ 出口と 行き来できる こと（段差は かべ あつかい）
        #   → 段差を とびおりた さきが ふくろ小路に なって 出られなく なる ことが ない
        for y in range(self.H):
            for x in range(self.W):
                if self.terrain[y][x] and (x, y) not in seen and (x, y) not in self.exempt \
                        and self.walkable_now(x, y, extra_solid):
                    return False
        return True

    def prune(self):
        """出口から とどかない 草地（ふくろ小路の ひろば）を 木に もどす"""
        self.exempt = set()
        if not self.anchors:
            return
        start = self.anchors[0]
        seen = {start}
        st = [start]
        while st:
            x, y = st.pop()
            for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if self.inside(nx, ny) and (nx, ny) not in seen and self.walkable_now(nx, ny):
                    seen.add((nx, ny))
                    st.append((nx, ny))
        for y in range(self.H):
            for x in range(self.W):
                if self.terrain[y][x] and self.carve[y][x] and (x, y) not in seen:
                    if (x, y) in self.protect or (x, y) in self.solid:
                        self.exempt.add((x, y))
                    else:
                        self.carve[y][x] = False
                        self.road[y][x] = False
                        self.g[y][x] = GRASS

    # ---- 仕上げ ----
    def finish_ground(self):
        # 守る マス（出口・トレーナーの 視線）と イベント・トレーナーの マスは 木で うめない
        for (x, y) in list(self.protect) + list(self.solid):
            if self.inside(x, y) and self.terrain[y][x]:
                self.carve[y][x] = True
        for (x, y) in self.solid:
            self.protect.add((x, y))
        for y in range(self.H):
            for x in range(self.W):
                if not self.terrain[y][x]:
                    continue
                self.o[y][x] = -1
                if self.road[y][x]:
                    self.g[y][x] = SAND
                else:
                    self.g[y][x] = GRASS

    def add_tall_grass(self):
        for (cx, cy, rx, ry, pts) in getattr(self, 'rooms', []):
            kind = self.rng.random()
            inner = [p for p in pts if not self.road[p[1]][p[0]]]
            if kind < 0.75:
                # 草むら（まわりを 1マス あけることも ある）
                for (x, y) in inner:
                    if self.rng.random() < 0.9:
                        self.g[y][x] = self.tall
            elif kind < 0.9:
                for (x, y) in inner:
                    if self.rng.random() < 0.35:
                        self.g[y][x] = FLOWER
        # 道の とちゅうを 草むらに（さけて とおれない 草むら）
        roads = [(x, y) for y in range(self.H) for x in range(self.W) if self.road[y][x]]
        for _ in range(2 if len(roads) > 60 else 1):
            if not roads:
                break
            x, y = self.rng.choice(roads)
            for yy in range(y - 2, y + 3):
                for xx in range(x - 2, x + 3):
                    if self.inside(xx, yy) and self.road[yy][xx] and (xx, yy) not in self.protect \
                            and min(xx, yy, self.W - 1 - xx, self.H - 1 - yy) >= 3:
                        self.road[yy][xx] = False
                        self.g[yy][xx] = self.tall
                        for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                            if self.inside(xx + a, yy + b) and self.terrain[yy + b][xx + a] and not self.carve[yy + b][xx + a] \
                                    and min(xx + a, yy + b, self.W - 1 - xx - a, self.H - 1 - yy - b) >= 2:
                                self.carve[yy + b][xx + a] = True
                                self.g[yy + b][xx + a] = self.tall

    def add_ponds(self):
        made = 0
        for (cx, cy, rx, ry, pts) in getattr(self, 'rooms', []):
            if made >= 2 or rx < 3 or ry < 2 or self.rng.random() < 0.5:
                continue
            pond = [(x, y) for x in range(cx - 1, cx + 1) for y in range(cy - 1, cy + 1)]
            if self.rng.random() < 0.5:
                pond += [(cx + 1, cy - 1), (cx + 1, cy)]
            if not all(self.inside(x, y) and self.terrain[y][x] and self.carve[y][x] and not self.road[y][x]
                       and (x, y) not in self.protect for x, y in pond):
                continue
            # 池の まわり 1マスは 草地（道・海・木に くっつけない）、まわり 3マスに ほかの 水が ない
            ring = {(x + a, y + b) for (x, y) in pond for a in (-1, 0, 1) for b in (-1, 0, 1)} - set(pond)
            if not all(self.inside(x, y) and self.terrain[y][x] and self.carve[y][x] and not self.road[y][x]
                       and (x, y) not in self.solid for x, y in ring):
                continue
            if any(self.inside(x + a, y + b) and self.g[y + b][x + a] == WATER
                   for (x, y) in pond for a in range(-3, 4) for b in range(-3, 4)):
                continue
            old = {p: (self.g[p[1]][p[0]], self.carve[p[1]][p[0]]) for p in pond}
            for (x, y) in pond:
                self.g[y][x] = WATER
                self.carve[y][x] = False
            # まわりの 草むらを ふつうの 草に（池の ほとり）
            if not self.connected():
                for p, (gv, cv) in old.items():
                    self.g[p[1]][p[0]] = gv
                    self.carve[p[1]][p[0]] = cv
                continue
            made += 1
            for p in ring:
                self.protect.add(p)          # ほとりに 木や かざりを おかない
            for (x, y) in pond:
                for a in (-1, 0, 1):
                    for b in (-1, 0, 1):
                        if self.inside(x + a, y + b) and self.g[y + b][x + a] == self.tall:
                            self.g[y + b][x + a] = GRASS

    def add_flowerbeds(self):
        """さくで かこんだ 花だん（ひろばの すみ）"""
        made = 0
        for (cx, cy, rx, ry, pts) in getattr(self, 'rooms', []):
            if made >= 2 or self.rng.random() < 0.55:
                continue
            bx, by = cx - rx + 1, cy + ry - 1
            cells = [(bx + i, by) for i in range(3)]
            fence = [(bx + i, by + 1) for i in range(3)]
            if not all(self.inside(x, y) and self.terrain[y][x] and self.carve[y][x] and not self.road[y][x]
                       and (x, y) not in self.protect for x, y in cells + fence):
                continue
            if any(self.inside(x + a, y + b) and (self.road[y + b][x + a] or self.g[y + b][x + a] == WATER)
                   for (x, y) in cells + fence for a in (-1, 0, 1) for b in (-1, 0, 1)):
                continue
            for x, y in fence:
                self.o[y][x] = FENCE
            for x, y in cells:
                self.g[y][x] = FLOWER
            if not self.connected():
                for x, y in fence:
                    self.o[y][x] = -1
                continue
            made += 1

    def add_ledges(self):
        """段差：ひろばを よこぎる 下むきの 段差（上から とびおりる ちかみち）"""
        made = 0
        cands = []
        for y in range(3, self.H - 3):
            run = []
            for x in range(1, self.W - 1):
                ok = (self.terrain[y][x] and self.carve[y][x] and not self.road[y][x] and self.g[y][x] != WATER
                      and (x, y) not in self.protect and (x, y) not in self.solid
                      and self.walkable_now(x, y - 1) and self.walkable_now(x, y + 1)
                      and self.terrain[y + 1][x] and self.terrain[y - 1][x])
                if ok:
                    run.append(x)
                else:
                    if len(run) >= 3:
                        cands.append((y, run[:]))
                    run = []
            if len(run) >= 3:
                cands.append((y, run[:]))
        self.rng.shuffle(cands)
        used_rows = set()
        for (y, run) in cands:
            if made >= 3:
                break
            if any(abs(y - r) < 4 for r in used_rows):
                continue
            seg = run[:min(len(run), 8)]
            for x in seg:
                self.o[y][x] = LEDGE_S
                self.carve[y][x] = False
            if self.connected():
                used_rows.add(y)
                made += 1
                for x in seg:
                    self.g[y][x] = GRASS
                    if self.g[y + 1][x] == self.tall:
                        self.g[y + 1][x] = GRASS      # おりた ところは ふつうの 草
            else:
                for x in seg:
                    self.o[y][x] = -1
                    self.carve[y][x] = True
        # 左右の 段差（たての ならび）
        for x in range(3, self.W - 3):
            if made >= 4:
                break
            run = []
            for y in range(2, self.H - 2):
                ok = (self.terrain[y][x] and self.carve[y][x] and not self.road[y][x] and self.g[y][x] != WATER
                      and (x, y) not in self.protect and self.walkable_now(x - 1, y) and self.walkable_now(x + 1, y)
                      and self.o[y][x] < 0)
                run = run + [y] if ok else ([] if len(run) < 3 else run)
                if len(run) >= 4 and not ok:
                    break
            if len(run) >= 3 and self.rng.random() < 0.3:
                chip = self.rng.choice((LEDGE_W, LEDGE_E))
                seg = run[:6]
                for y in seg:
                    self.o[y][x] = chip
                    self.carve[y][x] = False
                if self.connected():
                    made += 1
                else:
                    for y in seg:
                        self.o[y][x] = -1
                        self.carve[y][x] = True

    def fill_trees(self):
        for y in range(self.H):
            for x in range(self.W):
                if self.terrain[y][x] and not self.carve[y][x] and self.o[y][x] < 0 and self.g[y][x] != WATER:
                    self.g[y][x] = GRASS
                    self.o[y][x] = self.rng.choice(self.trees)

    def scatter_decor(self):
        for (cx, cy, rx, ry, pts) in getattr(self, 'rooms', []):
            def near_bad(p):
                # 道・水の となりには かざりを おかない
                return any(self.inside(p[0] + a, p[1] + b) and (self.road[p[1] + b][p[0] + a] or self.g[p[1] + b][p[0] + a] == WATER)
                           for a in (-1, 0, 1) for b in (-1, 0, 1))
            edge = [p for p in pts if not self.road[p[1]][p[0]] and self.o[p[1]][p[0]] < 0 and p not in self.protect
                    and self.carve[p[1]][p[0]] and self.g[p[1]][p[0]] in (GRASS, FLOWER) and not near_bad(p)
                    and any(self.inside(p[0] + a, p[1] + b) and not self.carve[p[1] + b][p[0] + a]
                            and self.g[p[1] + b][p[0] + a] != WATER
                            for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))]
            self.rng.shuffle(edge)
            for (x, y) in edge[:self.rng.randint(0, 2)]:
                self.o[y][x] = self.rng.choice(self.decor)
                self.carve[y][x] = False
                if not self.connected():
                    self.o[y][x] = -1
                    self.carve[y][x] = True

    def spot_for_npc(self, near_road=True, taken=()):
        cands = []
        for y in range(2, self.H - 2):
            for x in range(2, self.W - 2):
                if not (self.terrain[y][x] and self.carve[y][x] and self.o[y][x] < 0) or (x, y) in self.protect:
                    continue
                if self.g[y][x] in (self.tall, WATER) or self.road[y][x] or (x, y) in taken:
                    continue
                if any(abs(x - tx) + abs(y - ty) < 6 for tx, ty in taken):
                    continue
                n = sum(1 for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)) if self.walkable_now(x + a, y + b))
                adj_road = any(self.inside(x + a, y + b) and self.road[y + b][x + a] for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                below_ledge = self.o[y - 1][x] == LEDGE_S or self.o[y][x + 1] == LEDGE_W or self.o[y][x - 1] == LEDGE_E
                if n >= 3 and (adj_road or not near_road) and not below_ledge:
                    cands.append((x, y))
        self.rng.shuffle(cands)
        for (x, y) in cands:
            if self.connected(extra_solid={(x, y)}):
                return (x, y)
        return None

    def build(self):
        self.setup()
        self.network()
        self.clearings()
        self.side_paths()
        self.exempt = set()
        self.finish_ground()
        self.prune()
        self.add_tall_grass()
        self.prune()
        self.add_ponds()
        self.add_flowerbeds()
        self.add_ledges()
        self.fill_trees()
        self.scatter_decor()
        ok = self.connected()
        return ok

    def save(self):
        write_grid(self.gpath, self.g)
        if not self.opath:
            # 上に かさねる ファイルが なかった マップ：作って StageList に 書きこむ
            self.opath = self.gpath[:-4] + '_obj.csv'
            lines = read_lines(MAPDIR + 'StageList.csv')
            for i, l in enumerate(lines):
                c = l.split(',')
                if len(c) > 2 and c[0] == str(self.sid) and c[1] == self.gpath:
                    c[2] = self.opath
                    lines[i] = ','.join(c)
            write_lines(MAPDIR + 'StageList.csv', lines)
        write_grid(self.opath, self.o)


# =====================================================================
#  すいどう（海）：島の かたちを しぜんに、海に 岩
# =====================================================================
ROCK = 1183
PALM_TOP, PALM_BOTTOM = 370, 380
SEA_MAPS = {44: (0, 4), 45: (17, 2)}      # ステージ: (この 行より 上が 海, 島の 数)


class SeaBuilder:
    def __init__(self, world, sid):
        self.w = world
        self.sid = sid
        self.g, self.o, self.gpath, self.opath = world.maps(sid)
        self.H, self.W = len(self.g), len(self.g[0])
        self.rng = random.Random(sid * 733 + 11)
        rows, self.n_islands = SEA_MAPS[sid]
        self.sea_h = rows if rows else self.H
        self.bset = world.bl(sid)

    def walk(self, x, y):
        gv, ov = self.g[y][x], self.o[y][x]
        if gv == WATER:
            return ov < 0                                   # なみのりで とおれる
        return gv not in self.bset and (ov < 0 or ov not in self.bset)

    def reach_all(self):
        """海の 出口から 歩ける・およげる マスが ぜんぶ つながって いるか"""
        starts = [(x, y) for (s, x, y, d, dx, dy) in self.w.warps if s == self.sid] + \
                 [(dx, dy) for (s, x, y, d, dx, dy) in self.w.warps if d == self.sid]
        starts = [p for p in starts if 0 <= p[0] < self.W and 0 <= p[1] < self.H and self.walk(*p)]
        if not starts:
            return True
        seen, st = {starts[0]}, [starts[0]]
        while st:
            x, y = st.pop()
            for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if 0 <= nx < self.W and 0 <= ny < self.H and (nx, ny) not in seen and self.walk(nx, ny):
                    seen.add((nx, ny))
                    st.append((nx, ny))
        allw = {(x, y) for y in range(self.H) for x in range(self.W) if self.walk(x, y)}
        return allw <= seen

    def build(self):
        H, W = self.H, self.W
        near_warp = set()
        for (s, x, y, d, dx, dy) in self.w.warps:
            for (px, py) in ((x, y) if s == self.sid else (None, None), (dx, dy) if d == self.sid else (None, None)):
                if px is None:
                    continue
                for a in range(-3, 4):
                    for b in range(-3, 4):
                        near_warp.add((px + a, py + b))
        # もとの 四角い 島を 海に もどす
        for y in range(self.sea_h):
            for x in range(W):
                if self.g[y][x] in SAND_CHIPS:
                    self.g[y][x] = WATER
                    self.o[y][x] = -1
        # しぜんな かたちの 島（ふちは 砂浜、なかは 草。ヤシの木・しげみ）
        islands = []
        for _ in range(200):
            if len(islands) >= self.n_islands:
                break
            rx, ry = self.rng.randint(2, 4), self.rng.randint(2, 3)
            cx, cy = self.rng.randint(rx + 3, W - rx - 4), self.rng.randint(ry + 3, self.sea_h - ry - 3)
            if any(abs(cx - ix) < rx + irx + 4 and abs(cy - iy) < ry + iry + 4 for ix, iy, irx, iry in islands):
                continue
            pts = []
            for y in range(cy - ry, cy + ry + 1):
                for x in range(cx - rx, cx + rx + 1):
                    v = ((x - cx) / (rx + 0.5)) ** 2 + ((y - cy) / (ry + 0.5)) ** 2
                    if v <= 1.0 + (self.rng.random() - 0.5) * 0.25:
                        pts.append((x, y, v))
            if len(pts) < 6 or any((x, y) in near_warp for x, y, _ in pts):
                continue
            for (x, y, v) in pts:
                self.g[y][x] = GRASS if (v < 0.45 and rx >= 3 and ry >= 2) else SAND
            islands.append((cx, cy, rx, ry))
            # ヤシの木（2マス：上が 葉・下が みき。どちらも 島の 上）
            sand = [(x, y) for (x, y, v) in pts if self.g[y][x] == SAND and (x, y - 1) in {(a, b) for a, b, _ in pts}]
            self.rng.shuffle(sand)
            for (x, y) in sand[:self.rng.randint(1, 2)]:
                if self.o[y][x] < 0 and self.o[y - 1][x] < 0:
                    self.o[y][x] = PALM_BOTTOM
                    self.o[y - 1][x] = PALM_TOP
                    if not self.reach_all():
                        self.o[y][x] = -1
                        self.o[y - 1][x] = -1
            grass = [(x, y) for (x, y, v) in pts if self.g[y][x] == GRASS and self.o[y][x] < 0]
            for (x, y) in grass[:1]:
                self.o[y][x] = BUSH
                if not self.reach_all():
                    self.o[y][x] = -1
        # 海の 岩（ところどころ。出口の ちかくと 島の すぐ よこには おかない）
        target = (W * self.sea_h) // 45
        placed = 0
        for _ in range(target * 20):
            if placed >= target:
                break
            x, y = self.rng.randint(1, W - 2), self.rng.randint(1, self.sea_h - 2)
            cluster = [(x, y)] + ([(x + 1, y)] if self.rng.random() < 0.4 else []) + ([(x, y + 1)] if self.rng.random() < 0.3 else [])
            ok = True
            for (px, py) in cluster:
                if not (0 < px < W - 1 and 0 < py < self.sea_h - 1) or (px, py) in near_warp:
                    ok = False
                    break
                if any(self.g[py + b][px + a] != WATER or self.o[py + b][px + a] >= 0 for a in (-1, 0, 1) for b in (-1, 0, 1)
                       if (px + a, py + b) not in cluster):
                    ok = False
                    break
            if not ok:
                continue
            for (px, py) in cluster:
                self.o[py][px] = ROCK
            if self.reach_all():
                placed += 1
            else:
                for (px, py) in cluster:
                    self.o[py][px] = -1
        return self.reach_all()

    def save(self):
        write_grid(self.gpath, self.g)
        write_grid(self.opath, self.o)


# =====================================================================
#  道路の 看板・人・きのみの木
# =====================================================================
DIR_JP = {'N': 'きた', 'S': 'みなみ', 'W': 'にし', 'E': 'ひがし'}


def route_neighbors(world, sid, W, H):
    """道路の はしの 出口 → となりの 場所の 名前"""
    out = {}
    for (s, x, y, d, dx, dy) in world.warps:
        if s != sid:
            continue
        side = 'W' if x == 0 else 'E' if x == W - 1 else 'N' if y == 0 else 'S' if y == H - 1 else None
        if side is None:
            continue
        nm = world.name(d)
        if nm and side not in out:
            out[side] = nm
    return out


ROUTE_TALK = [
    ['だんさは 上からなら ぴょんと とびおりられるけど、下からは のぼれないんだ。', 'まわりみちを さがしてね。'],
    ['くさむらには モンスターが かくれているよ。', 'よわっている ときは よけて とおるのも 手だね。'],
    ['きのみの木は しばらく たつと また 実が なるんだって。', 'とおりかかったら しらべてごらん。'],
    ['わき道の さきには ひかる たまが おちている ことが あるよ。', 'いきどまりも のぞいて みるもんだね。'],
    ['この みちは くねくね してるから まよいやすいんだ。', 'かんばんを よく みてね。'],
    ['トレーナーと めが あったら しょうぶの あいずさ！', 'てもちの げんきを たしかめてから とおろう。'],
    ['てんきが かわると わざの いりょくも かわるんだ。', 'あめの ひは みずわざが つよいよ。'],
    ['モンスターの とくせいって しってる？', 'たたかう まえに メニューの つよさで みておくと いいよ。'],
    ['さんぽ してたら まいごに なっちゃった……。', 'えっ　あなたも まよってるの？'],
    ['ここの けしきが すきで、まいにち あるいてるんだ。', 'いい てんきでしょ？'],
]
MARIA_REPLY = [
    'まあ！　ためになりますわ～！',
    'ふむふむ……おぼえておきますわね。',
    'ごきげんよう！　すてきな おはなし ありがとう ございますわ。',
    'わたくしも 900ねん いきて いますけれど、はじめて ききましたわ！',
    'さすが ちいきの かた ですわね！',
    'お嬢様は 努力、胆力、愛嬌！　がんばりますわ！',
]
BERRY_ITEMS = [(19, 'うつつのみ'), (1, 'やくそう'), (5, 'げどくそう'), (18, 'しびれとりのは'), (6, 'めざめのハーブ'), (7, 'ひやしぐさ')]
BERRY_COUNTER = [0]


def berry_script(key, item, name):
    return ('// きのみの木（Tools/make_world_detail.py）\n'
            '@berry %s %d 1\n'
            '@if $berry_ok ripe\n'
            '#ナレーション\n'
            'きのみの木だ。\\nまだ 実は なっていない……。\n'
            '@jump fin\n'
            '*ripe\n'
            '#ナレーション\n'
            'きのみの木に 実が なっている！\\n%sを 1こ てにいれた！\n'
            '#{player}\n'
            'もぎたて ですわ～！\\nまた あとで よりますわね。\n'
            '*fin\n' % (key, item, name))


def route_extras(world, rb, ev):
    sid = rb.sid
    taken = []
    # 看板（いちばん 大きい 道の 出口の ちかく）
    nb = route_neighbors(world, sid, rb.W, rb.H)
    name = world.name(sid)
    if nb:
        lines = [name] + ['%s：%s' % (DIR_JP[s], n) for s, n in sorted(nb.items(), key=lambda kv: 'NSWE'.index(kv[0]))]
        spot = rb.spot_for_npc(near_road=True, taken=taken)
        if spot:
            x, y = spot
            rb.o[y][x] = SIGN
            rb.carve[y][x] = False
            if rb.connected():
                path = STORY + 'wd_sign_%d.txt' % sid
                write_text(path, '// %s の かんばん（Tools/make_world_detail.py）\n#かんばん\n%s\n' % (name, '\\n'.join(lines[:3])))
                ev.append((sid, x, y, 'ACTION', '', path, 0, ''))
                taken.append(spot)
            else:
                rb.o[y][x] = -1
                rb.carve[y][x] = True
    # すんでいる 人（1〜2人）
    people = ['boy', 'girl', 'elder', 'lady', 'gentleman', 'kid', 'oneesan', 'shounen', 'farmer', 'explorer', 'hiker']
    for i in range(rb.rng.randint(1, 2)):
        spot = rb.spot_for_npc(near_road=True, taken=taken)
        if not spot:
            break
        x, y = spot
        talk = ROUTE_TALK[(sid * 3 + i * 7) % len(ROUTE_TALK)]
        img = people[(sid + i * 5) % len(people)]
        path = STORY + 'wd_route_%d_%d.txt' % (sid, i)
        text = '// %s の 人（Tools/make_world_detail.py）\n#%s\n%s\n' % (name, PEOPLE_TITLE[img], '\\n'.join(town_voice.say(PEOPLE_TITLE[img], talk)))
        if rb.rng.random() < 0.6:
            text += '#{player}\n%s\n' % town_voice.reply(talk, MARIA_REPLY[(sid + i) % len(MARIA_REPLY)])
        write_text(path, text)
        ev.append((sid, x, y, 'ACTION', '', path, 0, NPC + img + '.png@3x4'))
        rb.solid.add((x, y))
        taken.append(spot)
    # きのみの木（いきどまりの さき）
    for (x, y) in getattr(rb, 'dead_ends', [])[:2]:
        if rb.o[y][x] >= 0 or (x, y) in rb.protect or rb.g[y][x] == WATER:
            continue
        rb.o[y][x] = next((b for b in BERRY_TREES if b not in rb.trees), BERRY_TREES[0])   # まわりの 木と ちがう 木
        rb.carve[y][x] = False
        if not rb.connected():
            rb.o[y][x] = -1
            rb.carve[y][x] = True
            continue
        item, iname = BERRY_ITEMS[BERRY_COUNTER[0] % len(BERRY_ITEMS)]
        key = 'r%d_%d_%d' % (sid, x, y)
        BERRY_COUNTER[0] += 1
        path = STORY + 'wd_berry_%s.txt' % key
        write_text(path, berry_script(key, item, iname))
        ev.append((sid, x, y, 'ACTION', '', path, 0, ''))


PEOPLE_TITLE = {
    'boy': 'しょうねん', 'girl': 'おんなのこ', 'elder': 'おじいさん', 'lady': 'おくさま', 'gentleman': 'しんし',
    'kid': 'こども', 'oneesan': 'おねえさん', 'shounen': 'しょうねん', 'farmer': 'のうふ', 'explorer': 'たんけんか',
    'hiker': 'やまおとこ', 'teacher': 'せんせい', 'cook': 'コックさん', 'clerk': 'かいしゃいん', 'maid': 'メイドさん',
    'sailor': 'ふなのり', 'beauty': 'おねえさま', 'nun': 'シスター', 'priestess': 'みこ', 'mom': 'おかあさん',
    'musician': 'ギタリスト', 'veteran': 'ベテラン', 'lass': 'ミニスカート', 'camper': 'キャンプボーイ',
    'maiko': 'まいこ', 'dancer': 'おどりこ', 'karate': 'からておう', 'fisher': 'つりびと', 'gorou': 'つりびと',
    'psychic': 'サイキッカー', 'medium': 'きとうし', 'archaeologist': 'こうこがくしゃ', 'miner': 'こうふ',
    'mina': 'ピクニックガール', 'ken': 'たんぱんこぞう', 'climber': 'クライマー', 'caravan': 'たびの しょうにん',
}


# =====================================================================
#  町：建物の 中
# =====================================================================
def building_grids():
    import json
    C = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'region_chips.json'), encoding='utf-8'))['chips']
    return {
        # 種類: (かたち, 入り口の 列, 中の 種類)
        'house_r': ([[104 + r * 10 + c for c in range(3)] for r in range(3)], [1], 'house'),
        'house_b': ([[107 + r * 10 + c for c in range(3)] for r in range(3)], [1], 'house'),
        'office': ([[134 + r * 10 + c for c in range(4)] for r in range(3)], [1, 2], 'tower'),
        'tower_blue': (C['tower_blue'], [0, 1], 'tower'),
        'tower_beige': (C['tower_beige'], [0, 1], 'tower'),
        'jhouse': (C['jhouse'], [1], 'jhouse'),
        'onsen': (C['onsen'], [1], 'onsen'),
        'shrine': (C['shrine'], [2, 3], 'shrine'),
        'lighthouse': (C['lighthouse'], [0], 'lighthouse'),
    }


UNBLOCK_DOORS = [420, 421, 422, 423, 425, 451, 482, 483, 394]     # 入り口に なる チップ（とおれる ように する）
TOWNS = [0, 3, 16, 17, 18, 19, 20, 21, 22, 23, 24]
INTERIOR_FIRST = 100


def find_buildings(world, sid, reserved):
    g, o, _, _ = world.maps(sid)
    if o is None:
        return []
    H, W = len(o), len(o[0])
    warp_src = {(x, y) for (s, x, y, d, dx, dy) in world.warps if s == sid}
    out = []
    for kind, (gv, cols, inner) in building_grids().items():
        h, w = len(gv), len(gv[0])
        for y in range(H - h + 1):
            for x in range(W - w + 1):
                if all(o[y + r][x + c] == gv[r][c] for r in range(h) for c in range(w)):
                    doors = [(x + c, y + h - 1) for c in cols]
                    if any(d in warp_src or d in reserved for d in doors):
                        continue                                    # もう 入れる（または ストーリーで つかう）
                    fy = y + h
                    if fy >= H or not any(g[fy][d[0]] not in world.bl(sid) and (o[fy][d[0]] < 0 or o[fy][d[0]] not in world.bl(sid))
                                          for d in doors):
                        continue                                    # 入り口の まえが ふさがっている
                    out.append((kind, inner, x, y, doors))
    out.sort(key=lambda b: (b[3], b[2]))
    return out


def make_interior(inner, rng, ndoors):
    W, H = 20, 12
    g = [[50] * W for _ in range(H)]
    o = [[-1] * W for _ in range(H)]
    if inner in ('house', 'jhouse'):
        x0, y0, w, h = 6, 3, 8, 6
        wall, floor = rng.choice([51, 54, 53]) if inner == 'house' else 54, rng.choice([55, 56]) if inner == 'house' else 55
    elif inner == 'lighthouse':
        x0, y0, w, h = 7, 3, 6, 6
        wall, floor = 53, 55
    else:
        x0, y0, w, h = 5, 2, 10, 7
        wall = {'tower': rng.choice([53, 51]), 'onsen': 51, 'shrine': 53}[inner]
        floor = {'tower': rng.choice([57, 190, 56]), 'onsen': 56, 'shrine': 55}[inner]
    for x in range(x0, x0 + w):
        g[y0][x] = wall
        for y in range(y0 + 1, y0 + h):
            g[y][x] = floor
    mats = [(9, y0 + h)] if ndoors == 1 else [(9, y0 + h), (10, y0 + h)]
    for (mx, my) in mats:
        g[my][mx] = 59
    arrive = [(mx, my - 1) for (mx, my) in mats]
    keep = set(arrive) | {(ax, ay - 1) for ax, ay in arrive}
    counter = None          # (人の マス, カウンターの マス)

    def place(chips, x, y):
        """chips: [[上],[下]] の ように 上から。y は いちばん 上の 行"""
        cells = [(x + c, y + r) for r in range(len(chips)) for c in range(len(chips[0]))]
        if any(p in keep or o[p[1]][p[0]] >= 0 for p in cells):
            return False
        for r, row in enumerate(chips):
            for c, v in enumerate(row):
                o[y + r][x + c] = v
        return True

    tall = {'bed': [[60], [70]], 'shelf': [[61], [71]], 'clock': [[62], [72]], 'pc': [[63], [73]], 'fridge': [[69], [79]]}
    if inner in ('house', 'jhouse'):
        picks = rng.sample(['bed', 'shelf', 'clock', 'fridge', 'pc', 'shelf'], 3)
        for k, x in zip(picks, [x0, x0 + w - 1, x0 + 1]):
            place(tall[k], x, y0)
        if rng.random() < 0.6:
            place([[86, 87]], x0 + w - 3, y0 + 1)
        for x in rng.sample(range(x0 + 2, x0 + w - 2), 2):
            if o[y0][x] < 0:
                o[y0][x] = rng.choice([82, 82, 83])
        tx = rng.choice([x0 + 1, x0 + w - 4])
        if place([[65, 66], [75, 76]], tx, y0 + 3):
            place([[80]], tx - 1 if tx > x0 else tx + 2, y0 + 3)
        if rng.random() < 0.5:
            rx = x0 + w - 3 if tx == x0 + 1 else x0 + 1
            place([[67, 68], [77, 78]], rx, y0 + 3)
        place([[81]], x0, y0 + h - 1)
        place([[81]], x0 + w - 1, y0 + h - 1)
    elif inner == 'lighthouse':
        place(tall['clock'], x0, y0)
        o[y0][x0 + 2] = 82
        o[y0][x0 + 4] = 82
        place([[99]], x0, y0 + h - 1)
        place([[99]], x0 + w - 1, y0 + h - 1)
        place([[99]], x0 + w - 1, y0 + h - 2)
        place(tall['shelf'], x0 + w - 1, y0)
    else:
        # うけつけ（カウンターごしに 話す）
        cx = x0 + 3
        if inner == 'shrine':
            place([[93, 94]], cx + 1, y0 + 2)
            place([[85]], cx, y0 + 1)
            place([[84]], cx + 3, y0 + 1)
            place([[85]], cx + 4, y0 + 1)
            counter = ((cx + 1, y0 + 1), (cx + 1, y0 + 2))
            o[y0][x0 + 1] = 83
            o[y0][x0 + w - 2] = 83
        else:
            place([[90, 91, 92]], cx, y0 + 2)
            counter = ((cx + 1, y0 + 1), (cx + 1, y0 + 2))
            for x in (x0 + 1, x0 + 7):
                o[y0][x] = 82
        if inner == 'tower':
            place(tall['shelf'], x0, y0)
            place(tall['pc'], x0 + w - 1, y0)
            place([[93, 94]], x0 + w - 3, y0 + 4)
            place([[80]], x0 + w - 3, y0 + 5)
        if inner == 'onsen':
            for x in range(x0 + 6, x0 + 9):
                for y in range(y0 + 1, y0 + 3):
                    g[y][x] = WATER
            place(tall['shelf'], x0, y0)
        place([[81]], x0, y0 + h - 1)
        place([[81]], x0 + w - 1, y0 + h - 1)
    return dict(g=g, o=o, room=(x0, y0, w, h), mats=mats, arrive=arrive, counter=counter, floor=floor)


def interior_walk(it, x, y, solid):
    g, o = it['g'], it['o']
    if (x, y) in solid:
        return False
    return g[y][x] in (55, 56, 57, 58, 190, 191, 194) and (o[y][x] < 0 or o[y][x] in (67, 68, 77, 78))


def interior_spots(it, rng, count, solid):
    """人を おく マス（入り口から つながったまま）"""
    x0, y0, w, h = it['room']
    start = it['arrive'][0]

    def reach(extra):
        seen = {start}
        st = [start]
        while st:
            x, y = st.pop()
            for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if (nx, ny) not in seen and interior_walk(it, nx, ny, extra):
                    seen.add((nx, ny))
                    st.append((nx, ny))
        return seen

    base = reach(solid)
    cands = [p for p in base if p not in it['arrive'] and abs(p[0] - start[0]) + abs(p[1] - start[1]) >= 2]
    rng.shuffle(cands)
    out = []
    for p in cands:
        if len(out) >= count:
            break
        if any(abs(p[0] - q[0]) + abs(p[1] - q[1]) < 3 for q in out):
            continue
        extra = set(solid) | set(out) | {p}
        r = reach(extra)
        if all(q in r for q in base if q not in extra):
            out.append(p)
    return out


# =====================================================================
#  町の 人の はなし
# =====================================================================
TOWN_PEOPLE = {
    0: ['mom', 'boy', 'girl', 'elder', 'kid', 'oneesan'],
    3: ['elder', 'priestess', 'lady', 'kid', 'teacher', 'nun'],
    16: ['clerk', 'gentleman', 'lady', 'beauty', 'oneesan', 'shounen', 'maid'],
    17: ['desert_kid', 'caravan', 'archaeologist', 'musician', 'elder', 'girl'],
    18: ['girl', 'farmer', 'lady', 'kid', 'oneesan', 'boy'],
    19: ['sailor', 'gorou', 'elder', 'kid', 'beauty', 'mom'],
    20: ['maiko', 'elder', 'lady', 'oneesan', 'gentleman', 'kid'],
    21: ['karate', 'elder', 'veteran', 'shounen', 'maiko', 'boy'],
    22: ['dancer', 'musician', 'maiko', 'lady', 'kid', 'girl'],
    23: ['cook', 'farmer', 'gentleman', 'lady', 'kid', 'mom'],
    24: ['veteran', 'elder', 'gentleman', 'oneesan', 'climber', 'boy'],
}

TOWN_TALK = {
    0: [['シモウミタウンは ちいさな まちだけど、', 'うみの かぜが きもちいいでしょ？'],
        ['はかせの けんきゅうじょには めずらしい モンスターが いるんだって。'],
        ['きのうの よる、そらに くろい ほしが ながれたんだ。', 'なにか いいこと あるかな？'],
        ['たびに でるの？　てもちの モンスターを たいせつにね。'],
        ['うちの こは 1ばんどうろで むしとりに むちゅう なのよ。']],
    3: [['くろほうの せいどうは 900ねん まえから この まちを まもって いるの。'],
        ['ラセツという おにがみは「つみ」を くらう そうよ。', 'こわい はなしだねえ。'],
        ['しきの けもの……はる・なつ・あき・ふゆ の けものが いるって しってる？'],
        ['カミシロの じんじゃで おまいりすると こころが すっきり するんだ。'],
        ['むかしの おきさきさまは とても れいぎ ただしい かた だったそうな。'],
        ['シスターは まいにち くろほうに おいのり して いるのよ。']],
    16: [['グランドシティは リュウシ ちほうで いちばん おおきな まちさ。'],
         ['ビルが たかすぎて くびが いたく なるよ……。'],
         ['きゅうでんの しれんは しんししゅくじょの たしなみ を ためすんだ。', 'マナーも つよさの うち ってね。'],
         ['みなみの ビルに あやしい あかい ぼうしの れんちゅうが でいり してるんだ。'],
         ['この まちの おいしい ラーメンやは ぜんぶ まわったよ。', 'でも セトカの ほうが すごいって うわさ。'],
         ['かいしゃの やすみじかんは きゅうでんの にわで ひなたぼっこ するのが いちばん。'],
         ['ぎんいろの とうに すんでる ひとは みんな いそがしそうね。'],
         ['ドアの まえで ひとを まつ。それも りっぱな マナー なんだよ。']],
    17: [['サラウンドの きゅうでんは「おと」の しれんだよ。', 'みみを すませてね。'],
         ['さばくの いせきには ふるい おうさまが ねむって いるらしい。'],
         ['すなあらしの ひは そとに でない ほうが いいよ。', 'すなで けが ちくちく するからね。'],
         ['ピラミッドの おくには なつの けものが いる という つたえが ある。'],
         ['たびの しょうにんは さばくを こえて くるんだ。', 'ラクダは いないけどね。']],
    18: [['サニーシティは いつも はれ！', 'あめが ふった ことは ほとんど ないんだ。'],
         ['ひまわりばたけで ねころぶと しあわせな きもちに なるよ。'],
         ['ひかりの きゅうでんの あるじは まぶしい えがおの ひと なんだって。'],
         ['ひざしが つよいと ほのおわざが つよくなるの。', 'しってた？'],
         ['ももの きが たくさん あるでしょ？　あまい かおりが するよね。']],
    19: [['トモノタウンは みなとまち。', 'ふねで とおくの しまにも いけるんだ。'],
         ['とうだいの あかりは よるの うみを まもって いるのさ。'],
         ['にしの うみの むこうには ちいさな しまが あるらしい。', 'なみのりが できれば いけるかもね。'],
         ['ひがしの はしの いえ……さいきん だれも すんでない はずなんだけど。'],
         ['つりは しんぼうが だいじ。', 'しょうぶも おなじ だよ。'],
         ['うみの きゅうでんの あるじは ふなのり みたいに たくましい ひと さ。']],
    20: [['イヨカゼの おんせんは つかれも けがも なおして くれるよ。'],
         ['ゆかたで まちを あるくと きもちいいのよ。'],
         ['いやしの きゅうでんは こころの つよさを ためすんだって。'],
         ['おんせんたまごは この まちの めいぶつさ。'],
         ['あさぶろ ひるぶろ よるぶろ……いちにち 3かいは はいるね。']],
    21: [['ブレイドタウンは ぶしの まち。', 'れいに はじまり れいに おわる、これが きほん。'],
         ['やいばの きゅうでんの あるじは いっとう りょうだんの つかいて だ。'],
         ['かたなを ぬく まえに こころを ととのえよ。', 'モンスターも おなじ こと。'],
         ['どうじょうの しゅぎょうは きびしいぞ。', 'でも こしが つよく なる。'],
         ['わが いえの ごせんぞさまは この まちを ひらいた ぶし なのじゃ。']],
    22: [['ワルツタウンは まいと おまつりの まち！'],
         ['やぐらの まわりで おどる まつりは ひと ばんじゅう つづくのよ。'],
         ['まいの きゅうでんでは リズムかんが ためされるわ。', 'ステップを まちがえないでね。'],
         ['おどりは からだの しんが だいじ。', 'たいかんを きたえなさい！'],
         ['この まちの ひとは あいさつ がわりに くるっと まわるんだ。']],
    23: [['セトカシティは しょくの まち！', 'みかんも ラーメンも おいしいよ。'],
         ['みなみの ラーメンやは いつも ぎょうれつ。', 'ロットを みだすと おこられるよ。'],
         ['うたげの きゅうでんでは テーブルマナーが ためされるんだ。'],
         ['いただきます と ごちそうさま、ちゃんと いえる？'],
         ['みかんばたけの みかんは もぎたてが いちばん！']],
    24: [['せきしょの まちの おくに だいきゅうでんが ある。', 'ロザリオ 8つが ひつようだ。'],
         ['だいきゅうでんでは しゅごしゃの よんちゅうが まって いる。', 'その おくに グランドマスターだ。'],
         ['ここまで きた トレーナーは みんな つよい かおを してるね。'],
         ['チャンピオンロードは けわしいぞ。', 'くすりは たっぷり もっていけ。'],
         ['わしも むかしは だいきゅうでんを めざした ものじゃ……。']],
}

TIPS = [
    ['モンスターの せいかくで のびやすい のうりょくが ちがうんだ。', 'メニューの つよさで みてごらん。'],
    ['だんさは 上からなら とびおりられるけど、下からは のぼれないよ。'],
    ['とくせいの なかには てんきを かえる ものも あるんだって。'],
    ['さきに あてると あいてを ひるませる わざが あるよ。', 'すばやさが だいじだね。'],
    ['まもりのかまえは つづけて つかうと しっぱい しやすいよ。'],
    ['なみのりで うみを わたると、しまに めずらしい どうぐが あるかも。'],
    ['メニューの「つぎの もくてき」を みれば、まよっても だいじょうぶ。'],
    ['オプションで バトルの ルールを「かちぬき」に できるよ。', 'こうしゃ むけだね。'],
    ['つかまえた ときの 宝珠は おぼえて いるんだ。', 'だす ときに おなじ 宝珠から でてくるよ。'],
    ['こくようの宝珠は どんな モンスターでも かならず つかまえられるらしい。'],
    ['てもちが いっぱいでも、つかまえた こは あずかりボックスに いくよ。'],
    ['きのみの木は しばらく まつと また みが なるんだ。'],
    ['あめの ひは みずわざが つよく、ほのおわざが よわく なるよ。'],
    ['すなあらしの なかでは、つち・ほうせき・きかい いがいは ダメージを うけるよ。'],
]

MARIA_TOWN_REPLY = [
    'まあ！　とても すてきな おはなし ですわね。',
    'ごきげんよう！　わたくし、まりあと もうしますの。',
    'ふむふむ……メモ しておきますわ！',
    'おじょうさまの みみは じごくみみ。ばっちり ききましたわ！',
    'わかりますわ～！　わたくしも そう おもって いましたの。',
    '900ねん いきて いても、まだまだ しらない ことが ありますわね。',
    'ぜったい ろうすい だいおうじょう～！　……あら、かんけい ありませんでしたわ。',
    'それは たいへん！　わたくしに おまかせ くださいませ。',
]


# =====================================================================
#  町の イベント（もらえる・こうかん・見せる・図鑑・おつかい）
# =====================================================================
SPECIAL = {
    0: [('gift', 'momfriend', 'mom', 'おかあさんの ともだち', ['あら、たびに でるの？', 'おかあさんから きいてるわよ。これ もっていきなさい。'], 1, 5,
         'けがを したら すぐ つかうのよ。')],
    16: [('fan', 'fan', 'oneesan', 'たからものの かい かいいん'),
         ('dex', 'dex10', 'teacher', 'ずかんの じょしゅ', 10, 14, 5),
         ('trade', 'trade1', 'shounen', 'しょうねん', 16, 79, 12, 'ニャンタ'),
         ('gift', 'guardman', 'veteran', 'ガードマン', ['しごとがら まもりの わざには くわしくてね。', 'きみに この まきものを あげよう。'], 144, 1,
          'まもりのかまえで あいての こうげきを ふせぐんだ。'),
         ('show', 'show13', 'kid', 'こども', 13, 9, 1)],
    3: [('errand_start', 'errA', 'elder', 'おばあさん', 'トモノタウン', 'まご', 'おまもり'),
        ('trade', 'trade2', 'boy', 'しょうねん', 18, 37, 16, 'クロスケ'),
        ('dex', 'dex20', 'teacher', 'ずかんの じょしゅ', 20, 28, 1),
        ('shrine', 'shrine', 'priestess', 'みこ')],
    17: [('givemon', 'gift23', 'desert_kid', 'さばくの こども', 23, 20),
         ('show', 'show39', 'musician', 'ギタリスト', 39, 41, 1),
         ('gift', 'oshirase', 'archaeologist', 'こうこがくしゃ', ['いせきで ひろった おふだが あまって いてね。', 'たびの おまもりに どうぞ。'], 15, 2,
          'ちからのおふだは バトルの とちゅうで つかうと こうげきが あがるよ。')],
    18: [('dex', 'dex30', 'teacher', 'ずかんの じょしゅ', 30, 29, 1),
         ('gift', 'sunflower', 'lady', 'ひまわりの おくさま', ['この まちは いつも はれ。', 'その ひざしを よぶ まきものを あげるわ。'], 140, 1,
          'ほのおの モンスターに おぼえさせると いいわよ。'),
         ('show', 'show33', 'girl', 'おんなのこ', 33, 30, 3)],
    19: [('errand_end', 'errA', 'sailor', 'りょうしの せいねん', 'カミシロタウン', 'ばあちゃん', 'おまもり', 27),
         ('lighthouse', 'lighthouse', 'elder', 'とうだいもり'),
         ('trade', 'trade3', 'gorou', 'つりびと', 69, 54, 22, 'ペンペン'),
         ('show', 'show73', 'beauty', 'おねえさま', 73, 23, 1)],
    20: [('onsen', 'onsen', 'maiko', 'おんせんの おかみ'),
         ('givemon', 'gift83', 'elder', 'おじいさん', 83, 26),
         ('dex', 'dex40', 'teacher', 'ずかんの じょしゅ', 40, 33, 1)],
    21: [('errand_start', 'errB', 'veteran', 'かじや', 'ワルツタウン', 'おどりこの むすめ', 'てつの おうぎ'),
         ('show', 'show57', 'karate', 'からておう', 57, 37, 1),
         ('gift', 'seiken', 'karate', 'どうじょうの しはん', ['れいに はじまり れいに おわる。', 'その こころが あるなら この わざを さずけよう。'], 137, 1,
          'せいけんづきは かくとうの モンスターに ぴったりだ。')],
    22: [('errand_end', 'errB', 'dancer', 'おどりこの むすめ', 'ブレイドタウン', 'おとうさん', 'てつの おうぎ', 36),
         ('gift', 'kutsu', 'dancer', 'おどりの せんせい', ['あなた たいかんが しっかり してるわね！', 'これを はいて もっと かろやかに おどりなさい。'], 25, 1,
          'はやてのくつを もたせると すばやく うごけるわ。')],
    23: [('ramen', 'ramen', 'cook', 'ラーメンずきの おにいさん'),
         ('trade', 'trade4', 'cook', 'コックさん', 79, 106, 32, 'コバン'),
         ('dex', 'dex60', 'teacher', 'ずかんの じょしゅ', 60, 34, 1),
         ('show', 'show62', 'farmer', 'のうふ', 62, 35, 1)],
    24: [('dex', 'dex80', 'teacher', 'ずかんの じょしゅ', 80, 40, 1),
         ('gift', 'hagoromo', 'veteran', 'ベテラン', ['だいきゅうでんに いどむ ものよ。', 'わしの かつての あいぼうの もちものを たくそう。'], 38, 1,
          'さいごまで あきらめるでないぞ。')],
}


def special_script(sp, mons, items):
    kind, key = sp[0], sp[1]
    f = 'wd_' + key
    t = '// 町の イベント（Tools/make_world_detail.py）：%s\n' % key
    if kind == 'gift':
        _, _, img, title, lines, item, cnt, after = sp
        t += ('@if $%s done\n#%s\n%s\n@item %d %d\n@on %s\n#ナレーション\n%sを %dこ てにいれた！\n#{player}\n'
              'まあ！　ありがとう ございますわ～！\n@jump fin\n*done\n#%s\n%s\n*fin\n'
              % (f, title, '\\n'.join(lines), item, cnt, f, items[item], cnt, title, after))
    elif kind == 'givemon':
        _, _, img, title, mon, lv = sp
        t += ('@if $%s done\n#%s\nこの %sを つれて いって くれないか？\\nたびの なかまが ほしいって いうんだ。\n'
              '@if party_count >= 6 full\n@give %d %d\n@on %s\n#ナレーション\n%sを うけとった！\n#{player}\n'
              'よろしく おねがい しますわね、%s！\n@jump fin\n*full\n#%s\nてもちが いっぱい みたいだね。\\nひとり あけてから また きて。\n'
              '@jump fin\n*done\n#%s\n%sは げんきに してる？\\nかわいがって あげてね。\n*fin\n'
              % (f, title, mons[mon], mon, lv, f, mons[mon], mons[mon], title, title, mons[mon]))
    elif kind == 'trade':
        _, _, img, title, want, give, lv, nick = sp
        t += ('@if $%s done\n#%s\nねえ、%sを もってない？\\nぼくの %sと こうかん しようよ！\n'
              '@choice "こうかんする" yes "やめておく" no\n*yes\n@trade %d %d %d %s\n@if trade_result == 1 ok\n'
              '#%s\nあれ？　%sを もって いない みたい。\\nつかまえたら また きてね。\n@jump fin\n*ok\n@on %s\n#ナレーション\n'
              '%sと %s（%s）を こうかんした！\n#%s\nやったー！　%sを よろしくね！\n#{player}\n%s、これから よろしく ですわ！\n@jump fin\n'
              '*no\n#%s\nそっか……　きが かわったら いつでも きてね。\n@jump fin\n*done\n#%s\n%sは げんき？\\nだいじに してね！\n*fin\n'
              % (f, title, mons[want], mons[give], want, give, lv, nick, title, mons[want], f, mons[want], nick, mons[give],
                 title, nick, nick, title, title, nick))
    elif kind == 'show':
        _, _, img, title, mon, item, cnt = sp
        t += ('@if $%s done\n#%s\n%sって モンスター、いちど みて みたいんだ。\\nてもちに いたら みせてよ！\n@check has %d\n@if check == 1 ok\n'
              '#{player}\nざんねん、いまは つれて いませんの……。\n#%s\nそっか。つかまえたら みせに きてね！\n@jump fin\n*ok\n'
              '#{player}\nこの こ ですわね？　どうぞ ごらんあそばせ！\n#%s\nわあ……！　ほんものの %sだ！\\nみせて くれた おれいに これ あげる！\n'
              '@item %d %d\n@on %s\n#ナレーション\n%sを %dこ てにいれた！\n@jump fin\n*done\n#%s\n%s、かっこよかったなあ。\n*fin\n'
              % (f, title, mons[mon], mon, title, title, mons[mon], item, cnt, f, items[item], cnt, title, mons[mon]))
    elif kind == 'dex':
        _, _, img, title, n, item, cnt = sp
        t += ('@if $%s done\n#%s\nわたしは はかせの じょしゅ。\\nずかんに %dしゅるい いじょう つかまえた ひとに おくりものを しているの。\n'
              '@check dex %d\n@if check == 1 ok\n#%s\nまだ たりない みたいね。\\nいろんな ばしょで さがして みて！\n@jump fin\n*ok\n'
              '#%s\nすごい！　%dしゅるい いじょう あつめたのね！\\nこれは ごほうびよ。\n@item %d %d\n@on %s\n#ナレーション\n%sを %dこ てにいれた！\n'
              '#{player}\nコレクションは おじょうさまの たしなみ ですわ！\n@jump fin\n*done\n#%s\nずかん、この ちょうしで がんばってね！\n*fin\n'
              % (f, title, n, n, title, title, n, item, cnt, f, items[item], cnt, title))
    elif kind == 'errand_start':
        _, _, img, title, town, who, thing = sp
        t += ('@if $%s_done done\n@if $%s started\n#%s\n%sに %sが いるの。\\nこの %sを とどけて くれないかい？\n@on %s\n'
              '#ナレーション\n%sを あずかった！\n#{player}\nおまかせ くださいませ！　かならず とどけますわ。\n@jump fin\n'
              '*started\n#%s\n%sの %sに %s、よろしくね。\n@jump fin\n*done\n#%s\nとどけて くれたんだね。\\nほんとうに ありがとう。\n*fin\n'
              % (f, f, title, town, who, thing, f, thing, title, town, who, thing, title))
    elif kind == 'errand_end':
        _, _, img, title, town, who, thing, item = sp
        t += ('@if $%s_done done\n@if $%s has\n#%s\nふるさとの %sに あいたいなあ……。\\n%sの ほうの ひと なんだけど。\n@jump fin\n*has\n'
              '#{player}\n%sの %sから %sを おあずかり して きましたわ。\n#%s\nこ、これは……！　%sの %s！\\nとどけて くれて ありがとう。おれいに これを！\n'
              '@item %d 1\n@on %s_done\n#ナレーション\n%sを てにいれた！\n@jump fin\n*done\n#%s\nこんど %sに かえって みるよ。\n*fin\n'
              % (f, f, title, who, town, town, who, thing, title, who, thing, item, f, items[item], title, town))
    elif kind == 'fan':
        _, _, img, title = sp
        t += ('@if $%s done\n#%s\nあ、あの……！　もしかして……{player}さま ですか！？\n#{player}\nごきげんよう！　わたくしの たからもの……'
              'いえ、宝者さま ですの？\n#%s\nきゃー！　はいしん いつも みてます！\\nこれ、さしいれ です！　マカロン おすき でしたよね！\n'
              '@item 31 3\n@on %s\n#ナレーション\nマカロンを 3こ てにいれた！\n#{player}\nマカロン！　わかって いらっしゃいますわね～！\\nだいじに いただきますわ！\n'
              '@jump fin\n*done\n#%s\n{player}さまが この まちに……！\\nゆめ みたい……！\n#{player}\n（……ほんとうに ゆめ なのですけれどね。）\n*fin\n'
              % (f, title, title, f, title))
    elif kind == 'ramen':
        _, _, img, title = sp
        t += ('@if $%s done\n#%s\nラーメンは ヤサイ マシマシ ニンニク アブラ カラメ に かぎる！\\nきみも そう おもうだろ？\n'
              '#{player}\nわかって いらっしゃいますわね！\\nでも ロットを みだすのは ぜったい ダメ ですわよ。\n#%s\nそのとおり！　きにいった！\\n'
              'たべた あとに のむと いい これを あげよう。\n@item 20 3\n@on %s\n#ナレーション\nしょうがゆを 3こ てにいれた！\n@jump fin\n*done\n'
              '#%s\nつぎは まずは スープから のむんだぞ。\n*fin\n' % (f, title, title, f, title))
    elif kind == 'onsen':
        _, _, img, title = sp
        t += ('#%s\nいらっしゃいませ。\\nひとっぷろ あびて いきますか？\n@choice "はいる" yes "やめておく" no\n*yes\n@heal\n#ナレーション\n'
              'ゆったりと おんせんに つかった……。\\nてもちの モンスターが みんな げんきに なった！\n#{player}\nはぁ～　ごくらく……。\\n'
              'シャワーも すきですけれど、おんせんも さいこう ですわ～！\n@if $wd_onsen_egg fin\n#%s\nはじめての おきゃくさまには サービス です。\n'
              '@item 32 3\n@on wd_onsen_egg\n#ナレーション\nおんせんたまごを 3こ てにいれた！\n@jump fin\n*no\n#%s\nまた いつでも どうぞ。\n*fin\n'
              % (title, title, title))
    elif kind == 'shrine':
        _, _, img, title = sp
        t += ('#%s\nようこそ カミシロの じんじゃへ。\\n黒宝と ラセツの つたえを しって いますか？\n#%s\n'
              'むかし ラセツは ひとびとの「つみ」を くらい、\\nその ちからで あばれ まわったと いいます。\n#%s\n'
              'それを しずめた のが 黒宝 なのです。\n@if $st_b9 safe\n@if $st_b3 stolen\n*safe\n#%s\nいまは 聖堂で シスターが まもって います。\n'
              '@if !$st_b9 fin\n@if $%s fin\n#%s\n黒宝を とりもどして くれたのですね。\\nかみさまからの おれいです。\n@item 24 1\n@on %s\n'
              '#ナレーション\nいのりのペンダントを てにいれた！\n#{player}\nありがたく ちょうだい いたしますわ。\n@jump fin\n'
              '*stolen\n#%s\nその 黒宝が うばわれて しまうなんて……。\\nラセツが めざめなければ よいのですが。\n*fin\n'
              % (title, title, title, title, f, title, f, title))
    elif kind == 'lighthouse':
        _, _, img, title = sp
        t += ('#%s\nこの とうだいは 100ねん いじょう うみを てらして きた。\\nあらしの よるも かかさずにな。\n#{player}\n'
              'まあ、まるで わたくしの はいしんの ようですわ！　……なんて。\n@if $%s fin\n#%s\nゆかいな おじょうさん だ。\\n'
              'うみの おとこの わざを おしえて やろう。\n@item 108 1\n@on %s\n#ナレーション\nだくりゅうのまきものを てにいれた！\n*fin\n'
              % (title, f, title, f))
    return t


def generic_script(sid, rng, title, idx):
    pool = TOWN_TALK.get(sid, []) + TIPS
    a = pool[(idx * 7 + sid) % len(pool)]
    head, tail = town_voice.body(title, a)
    t = '// 町の 人（Tools/make_world_detail.py）\n' + head
    if rng.random() < 0.45:
        t += '#{player}\n%s\n' % town_voice.reply(a, MARIA_TOWN_REPLY[(idx + sid) % len(MARIA_TOWN_REPLY)])
    return t + tail


def name_tables():
    mons, items = {}, {}
    for c in csv_rows('Data/CSVData/MonsterMaster.csv'):
        mons[int(c[0])] = c[1]
    import item_catalog
    items = item_catalog.item_names()
    return mons, items


def build_towns(world, ev, warps, stages_out, unblock):
    import make_story
    reserved = {(make_story.TOMONO,) + tuple(make_story.TOMONO_DOOR)}
    reserved = {tuple(make_story.TOMONO_DOOR)} if True else set()
    reserved_by_stage = {make_story.TOMONO: {tuple(make_story.TOMONO_DOOR)},
                         make_story.GRAND: {tuple(d) for d in make_story.GRAND_DOORS}}
    mons, items = name_tables()
    sid_next = INTERIOR_FIRST
    count = 0
    for town in TOWNS:
        if town not in world.stage:
            continue
        rng = random.Random(town * 977 + 3)
        blds = find_buildings(world, town, reserved_by_stage.get(town, set()))
        specials = list(SPECIAL.get(town, []))
        # 特別な イベントは きまった じゅんで 建物に わりあてる（おんせんは おんせんに、灯台は 灯台に、神社は 神社に）
        slots = list(range(len(blds)))
        rng.shuffle(slots)
        assign = {}
        for sp in specials:
            want = {'onsen': 'onsen', 'lighthouse': 'lighthouse', 'shrine': 'shrine'}.get(sp[0])
            pick = None
            for i in slots:
                if i in assign:
                    continue
                inner = blds[i][1]
                if want and inner != want:
                    continue
                if not want and inner in ('onsen', 'lighthouse', 'shrine'):
                    continue
                pick = i
                break
            if pick is not None:
                assign[pick] = sp
        people = TOWN_PEOPLE.get(town, ['boy', 'girl'])
        for i, (kind, inner, bx, by, doors) in enumerate(blds):
            sid = sid_next
            sid_next += 1
            count += 1
            brng = random.Random(sid * 131)
            it = make_interior(inner, brng, len(doors))
            key = 'interior_%d_%s' % (town, kind)
            g_path = MAPDIR + '%d_%s_%d.csv' % (sid, key, i)
            o_path = MAPDIR + '%d_%s_%d_obj.csv' % (sid, key, i)
            write_grid(g_path, it['g'])
            write_grid(o_path, it['o'])
            stages_out.append('%d,%s,%s,%s,64,64,10,%d,' % (sid, g_path, o_path, SHEET, SHEET_ROWS))
            # 入り口 ⇔ マット
            for k, (dx, dy) in enumerate(doors):
                ax, ay = it['arrive'][min(k, len(it['arrive']) - 1)]
                warps.append((town, dx, dy, sid, ax, ay))
            for k, (mx, my) in enumerate(it['mats']):
                dx, dy = doors[min(k, len(doors) - 1)]
                warps.append((sid, mx, my, town, dx, dy + 1))
            for (dx, dy) in doors:
                g, o, _, _ = world.maps(town)
                if o[dy][dx] in UNBLOCK_DOORS:
                    unblock.add(o[dy][dx])
            # 人
            solid = set()
            sp = assign.get(i)
            if inner in ('onsen',) and sp is None and any(s[0] == 'onsen' for s in specials):
                sp = next(s for s in specials if s[0] == 'onsen')      # おんせんは どこでも 入れる
            if it['counter'] is not None:
                (px, py), (cx, cy) = it['counter']
                if sp is not None and sp[0] in ('onsen', 'shrine'):
                    img, script = sp[2], special_script(sp, mons, items)
                else:
                    img = people[brng.randrange(len(people))] if inner != 'tower' else brng.choice(['clerk', 'oneesan', 'gentleman'])
                    script = generic_script(town, brng, '%s' % PEOPLE_TITLE.get(img, 'うけつけ'), i)
                path = STORY + 'wd_in_%d_c.txt' % sid
                write_text(path, script)
                ev.append((sid, px, py, 'ACTION', '', path, 0, NPC + img + '.png@3x4'))
                ev.append((sid, cx, cy, 'ACTION', '', path, 0, ''))
                solid.add((px, py))
                if sp is not None and sp[0] in ('onsen', 'shrine'):
                    sp = None if sp[0] == 'shrine' else 'used'
            n_people = {'house': 1 + (brng.random() < 0.5), 'jhouse': 1 + (brng.random() < 0.4), 'tower': 1 + (brng.random() < 0.6),
                        'onsen': 1, 'shrine': 1, 'lighthouse': 0}[inner]
            if sp is not None and sp != 'used' and sp[0] == 'lighthouse':
                n_people = 1
            spots = interior_spots(it, brng, n_people + (1 if sp not in (None, 'used') else 0), solid)
            for k, (x, y) in enumerate(spots):
                path = STORY + 'wd_in_%d_%d.txt' % (sid, k)
                if k == 0 and sp not in (None, 'used'):
                    img, script = sp[2], special_script(sp, mons, items)
                else:
                    img = people[(brng.randrange(len(people)))]
                    script = generic_script(town, brng, PEOPLE_TITLE.get(img, 'まちの ひと'), i * 3 + k)
                write_text(path, script)
                ev.append((sid, x, y, 'ACTION', '', path, 0, NPC + img + '.png@3x4'))
    return count


def main():
    world = World()
    make_chips()
    ev, warps, stages_out = [], [], []
    report = []
    # ---- 道路 ----
    for sid in sorted(ROUTES):
        if sid not in world.stage:
            continue
        rb = RouteBuilder(world, sid)
        ok = rb.build()
        if not ok:
            report.append('%d: つながりが たしかめ られなかったので そのまま' % sid)
            continue
        route_extras(world, rb, ev)
        if not rb.connected():
            report.append('%d: 看板や 人で ふさがったので そのまま' % sid)
            ev[:] = [e for e in ev if e[0] != sid]
            continue
        rb.save()
    # ---- すいどう（道路の あとで：2すいどうの 陸は 道路と おなじに 作ってある） ----
    for sid in sorted(SEA_MAPS):
        if sid not in world.stage:
            continue
        sb = SeaBuilder(world, sid)
        if sb.build():
            sb.save()
        else:
            report.append('%d: 海が つながらなかったので そのまま' % sid)
    # ---- 町 ----
    unblock = set()
    n = build_towns(world, ev, warps, stages_out, unblock)
    # ---- 書きだし ----
    replace_section(MAPDIR + 'StageList.csv', stages_out)
    replace_section(MAPDIR + 'WarpList.csv', [','.join(str(v) for v in w) for w in warps])
    lines = read_lines(MAPDIR + 'BlockList.csv')
    lines = [l for l in lines if not (l.split(',')[0] == '-1' and len(l.split(',')) > 1 and l.split(',')[1].strip().isdigit()
                                      and int(l.split(',')[1]) in UNBLOCK_DOORS)]
    write_lines(MAPDIR + 'BlockList.csv', lines)
    replace_section(MAPDIR + 'BlockList.csv', ['-1,%d' % c for c in (LEDGE_S, LEDGE_W, LEDGE_E)])
    first = 20000
    rows = []
    for i, (sid, x, y, trig, cond, script, once, img) in enumerate(ev):
        rows.append('%d,%d,%d,%d,%s,%s,%s,%d,%s' % (first + i, sid, x, y, trig, cond, script, once, img))
    replace_section('Data/CSVData/Event.csv', rows)
    for r in report:
        print('  ', r)
    print('道路', len(ROUTES) - len(report), '／家・ビルの 中', n, '／イベント', len(ev))


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
