# フィールドに ひかる たまに はいった どうぐを おく（町・道路・森・洞窟・雪原・やしき・ピラミッド・チャンピオンロード）
#   python Tools/make_field_items.py      （Game フォルダで 実行。make_region_maps.py の さいごにも 自動で 呼ばれる）
#
#   ・道の まんなかや 出入り口の 前には おかない。かべぎわ・すみっこ・行きどまりを えらぶ（たんさくの ごほうび）
#   ・おいても 出入り口・トレーナー・イベントへ いけなく ならないことを たしかめてから おく
#   ・中身は その場所の レベルに あわせて えらぶ（はじめの ほうは やくそうや 宝珠、あとの ほうは りゅうのしずく など）
#   ・ひろうと きえる（Event.csv の Once=1）
#   ・絵は Data/Image/Event/item_ball.png（ゲームの こはくの宝珠と おなじ 赤い たま）
#     ほかの「おちている どうぐ」（ふくろの 絵）も この 絵に そろえる
import collections, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

MAPDIR = 'Data/Map/Mapcsv/'
STORY = 'Data/Story/'
MARK = '# ---- フィールドの アイテム（Tools/make_field_items.py） ----'
BALL_IMG = 'Data/Image/Event/item_ball.png'
POUCH_IMG = 'Data/Image/Event/pouch.png'
FIRST_ID = 9001

# ステージ: (おく 数, レベルの めやす)
PLACES = {
    0: (3, 5), 1: (5, 5), 2: (5, 8), 26: (6, 6), 16: (3, 12), 3: (3, 15),
    30: (6, 12), 31: (5, 13), 28: (4, 15), 29: (4, 16), 32: (3, 16), 33: (3, 18), 17: (3, 20),
    46: (3, 24), 47: (3, 28), 34: (5, 16), 18: (3, 22), 35: (4, 18), 19: (3, 24),
    36: (5, 20), 37: (3, 22), 38: (6, 23), 20: (3, 27), 39: (5, 25), 21: (3, 30), 49: (4, 27),
    57: (4, 30), 40: (5, 26), 59: (3, 27), 69: (3, 30), 22: (3, 33), 23: (3, 35), 41: (6, 28),
    42: (5, 24), 24: (3, 40), 43: (5, 42), 79: (4, 42), 80: (4, 45),
}

# レベルごとの 中身（道具ID, 個数, 重み）。名前は Tools/item_catalog.py から
#   1 やくそう 2 じょうやくそう 3 せんねんやくそう 4 りゅうのしずく 5〜8・18〜20 じょうたいいじょうを なおす
#   9 いのちのめぶき 10 よみがえりのはな 11 わざのおこう 12 こはく 13 るり 30 つきあかり 14 こうぎょくの宝珠
#   15・16 おふだ 17 めざめのいし 31 マカロン 32 おんせんたまご 101〜138 まきもの
TABLE = [
    (0, [(1, 2, 30), (12, 3, 30), (5, 1, 10), (18, 1, 10), (6, 1, 8), (7, 1, 8), (2, 1, 8), (31, 1, 4)]),
    (14, [(2, 2, 24), (13, 2, 24), (8, 1, 10), (9, 1, 10), (15, 1, 5), (16, 1, 5), (20, 1, 5), (19, 1, 5),
          (31, 2, 5), (117, 1, 2), (119, 1, 2), (133, 1, 2)]),
    (24, [(3, 2, 20), (14, 1, 10), (30, 2, 12), (9, 2, 12), (11, 1, 10), (8, 2, 8), (32, 2, 6), (17, 1, 4),
          (118, 1, 2), (120, 1, 2), (124, 1, 2), (128, 1, 2)]),
    (36, [(4, 1, 22), (14, 3, 20), (10, 1, 16), (11, 2, 12), (3, 3, 12), (17, 1, 6), (33, 1, 4),
          (102, 1, 2), (118, 1, 2), (121, 1, 2), (136, 1, 2)]),
]
# めずらしい どうぐは 1つずつ、きまった ところに（さがす たのしみ）
SPECIAL = {26: 27, 29: 21, 33: 25, 37: 22, 39: 23, 57: 24, 69: 26,
           47: 34, 49: 37, 59: 36, 79: 35, 80: 29, 42: 39, 41: 38, 43: 40, 40: 33}

# まりあの ひとこと（ときどき）
QUIPS = [
    'あら、おとしもの かしら……？\nありがたく つかわせて いただきますわ。',
    'たまの なかに どうぐ……。\nリュウシ地方の かたは しまいかたが ユニーク ですわね。',
    'みつけましたわ！\nお嬢様は さがしものも とくい ですの♪',
    'ちゃんと ひろって おきましょう。\nポイすては マナー いはん ですものね。',
    'きらっと ひかったと おもったら……。\nラッキー ですわ！',
]

# 道（ものを おかない）：砂・コンクリートの 道、石だたみ、さばくの 道と その ふち
ROAD = set(range(0, 26)) | {730, 731} | set(range(740, 837)) | set(range(200, 297))
DOORS = {125, 128, 141, 142, 155, 156, 187}
DIRS = [(1, 0), (-1, 0), (0, 1), (0, -1)]


def read_lines(path):
    if not os.path.exists(path):
        return []
    return open(path, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n')


def write_lines(path, lines):
    while lines and lines[-1] == '':
        lines.pop()
    with open(path, 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))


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


def csv_rows(path, skip_mark=False):
    out, mine = [], False
    for l in read_lines(path):
        if l.startswith('# ---- '):
            mine = (l == MARK)
        c = l.split(',')
        if skip_mark and mine:
            continue
        if l and not l.startswith('#') and c[0].strip().lstrip('-').isdigit():
            out.append(c)
    return out


def grid(path):
    return [[int(v) for v in l.split(',')] for l in open(path, encoding='cp932').read().split() if l]


def ball_image():
    """ゲームの こはくの宝珠（赤い たまに 白い まる）に あわせた 32×32 の 絵"""
    from PIL import Image
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    p = im.load()
    cx, cy, r = 15.5, 17.5, 10.5
    for y in range(32):                                          # かげ
        for x in range(32):
            if ((x - 15.5) / 10.0) ** 2 + ((y - 28.0) / 2.6) ** 2 <= 1.0:
                p[x, y] = (0, 0, 0, 70)
    for y in range(32):
        for x in range(32):
            d = ((x - cx) ** 2 + (y - cy) ** 2) ** 0.5
            if d <= r:
                if d > r - 1.2:
                    c = (60, 24, 28)                             # ふち
                else:
                    lx, ly = (x - cx) / r, (y - cy) / r
                    k = 1.0 - 0.45 * max(0.0, lx * 0.5 + ly * 0.8)   # みぎしたが くらい
                    c = tuple(int(v * k) for v in (226, 54, 60))
                p[x, y] = c + (255,)
    for y in range(32):                                          # 白い まる（ゲームの 宝珠の えんしゅつと おなじ）
        for x in range(32):
            if ((x - 11.5) ** 2 + (y - 13.5) ** 2) <= 3.2 ** 2:
                p[x, y] = (255, 255, 255, 255)
            elif ((x - 11.5) ** 2 + (y - 13.5) ** 2) <= 4.2 ** 2:
                p[x, y] = (250, 170, 170, 255)
    for x, y in ((19, 23), (20, 22), (21, 21)):                  # つや
        p[x, y] = (150, 30, 40, 255)
    return im


def main():
    global NAMES
    import item_catalog
    NAMES = item_catalog.item_names()
    rng = random.Random(9001)
    stages = {}
    for c in csv_rows(MAPDIR + 'StageList.csv'):
        sid = int(c[0])
        if sid in PLACES:
            o = grid(c[2]) if c[2] and os.path.exists(c[2]) else None
            stages[sid] = (grid(c[1]), o)
    blocked = collections.defaultdict(set)
    for c in csv_rows(MAPDIR + 'BlockList.csv'):
        blocked[int(c[0])].add(int(c[1]))
    gimmick = {int(c[1]) for c in (l.split(',') for l in read_lines(MAPDIR + 'FloorGimmick.csv'))
               if len(c) > 1 and c[0] in ('ARROW', 'SLIDE', 'STOP') and c[1].strip().isdigit()}
    warps = collections.defaultdict(set)
    for c in csv_rows(MAPDIR + 'WarpList.csv'):
        warps[int(c[0])].add((int(c[1]), int(c[2])))
    flagtiles = collections.defaultdict(set)
    for c in csv_rows(MAPDIR + 'FlagTile.csv'):
        flagtiles[int(c[0])].add((int(c[1]), int(c[2])))
    events = collections.defaultdict(list)            # (x, y, 絵が あるか)
    for c in csv_rows('Data/CSVData/Event.csv', skip_mark=True):
        if c[4] != 'AUTO':
            events[int(c[1])].append((int(c[2]), int(c[3]), len(c) > 8 and c[8].strip() != ''))
    trainers = collections.defaultdict(list)          # (x, y, 向き, 視線)
    for c in csv_rows('Data/CSVData/TrainerSpawn.csv'):
        trainers[int(c[0])].append((int(c[1]), int(c[2]), c[4], int(c[5]) if c[5].strip().isdigit() else 0))
    dvec = {'UP': (0, -1), 'DOWN': (0, 1), 'LEFT': (-1, 0), 'RIGHT': (1, 0)}

    rows, ev_id = [], FIRST_ID
    for sid, (count, lv) in sorted(PLACES.items()):
        if sid not in stages:
            continue
        g, o = stages[sid]
        h, w = len(g), len(g[0])
        bl = blocked[-1] | blocked[sid]

        def chip_ok(x, y):
            gv, ov = g[y][x], (o[y][x] if o else -1)
            if gv in DOORS or ov in DOORS:
                return True
            return gv not in bl and (ov < 0 or ov not in bl)

        solid = set()
        for x, y, has_img in events[sid]:
            if has_img:
                solid.add((x, y))
        for x, y, _, _ in trainers[sid]:
            solid.add((x, y))

        def walk(x, y, extra):
            return 0 <= x < w and 0 <= y < h and chip_ok(x, y) and (x, y) not in solid and (x, y) not in extra

        def region(extra):
            starts = [p for p in warps[sid] if walk(p[0], p[1], extra)]
            seen = set(starts)
            q = collections.deque(starts)
            while q:
                x, y = q.popleft()
                for dx, dy in DIRS:
                    n = (x + dx, y + dy)
                    if n not in seen and walk(n[0], n[1], extra):
                        seen.add(n)
                        q.append(n)
            return seen

        def goals():
            """とどかないと こまる ところ：出入り口・話しかける 相手・トレーナーの となり"""
            gl = [('w', p) for p in warps[sid]]
            gl += [('a', (x, y)) for x, y, _ in events[sid]]
            gl += [('a', (x, y)) for x, y, _, _ in trainers[sid]]
            return gl

        def satisfied(seen):
            out = set()
            for kind, (x, y) in goals():
                if kind == 'w':
                    ok = (x, y) in seen
                else:
                    ok = (x, y) in seen or any((x + dx, y + dy) in seen for dx, dy in DIRS)
                out.add(((kind, x, y), ok))
            return out

        base = region(set())
        need = {k for k, ok in satisfied(base) if ok}
        sight = set()
        for x, y, d, s in trainers[sid]:
            dx, dy = dvec.get(d, (0, 0))
            for k in range(1, max(s, 1) + 1):
                sight.add((x + dx * k, y + dy * k))
        near = set()
        for x, y in warps[sid] | {(e[0], e[1]) for e in events[sid]}:
            for yy in range(y - 2, y + 3):
                for xx in range(x - 2, x + 3):
                    near.add((xx, yy))
        cands = []
        for (x, y) in base:
            if not (1 <= x < w - 1 and 1 <= y < h - 1):
                continue
            if (x, y) in near or (x, y) in sight or (x, y) in flagtiles[sid]:
                continue
            gv, ov = g[y][x], (o[y][x] if o else -1)
            if gv in ROAD or gv in gimmick or gv in DOORS or ov != -1:
                continue
            if o and (o[y - 1][x] == 1010 or o[y][x + 1] == 1013 or o[y][x - 1] == 1014):
                continue                                  # 段差の おりる ところには おかない
            walls = sum(1 for dx, dy in DIRS if not walk(x + dx, y + dy, set()))
            if walls >= 4:
                continue
            # すみっこ・行きどまり ほど えらばれやすい。道から はなれている ほど すこし うえ
            road_d = min([abs(x - xx) + abs(y - yy) for yy in range(max(0, y - 4), min(h, y + 5))
                          for xx in range(max(0, x - 4), min(w, x + 5)) if g[yy][xx] in ROAD] or [5])
            score = walls * 3 + min(road_d, 4) + rng.random() * 2
            cands.append((score, x, y))
        cands.sort(reverse=True)
        placed = []
        for score, x, y in cands:
            if len(placed) >= count:
                break
            if any(abs(x - px) + abs(y - py) < 7 for px, py in placed):
                continue
            extra = set(placed) | {(x, y)}
            seen = region(extra)
            if not any((x + dx, y + dy) in seen for dx, dy in DIRS):
                continue
            now = {k for k, ok in satisfied(seen) if ok}
            if not need <= now:
                continue
            # 行けて いた マスは ぜんぶ 行けたまま（段差の 下などが ふくろ小路に なって 出られなく ならない ように）
            if not (base - extra) <= seen:
                continue
            placed.append((x, y))
        if len(placed) < count:
            print('stage %d: %d / %d こ しか おけなかった' % (sid, len(placed), count))
        table = [t for lo, t in TABLE if lv >= lo][-1]
        for n, (x, y) in enumerate(sorted(placed, key=lambda p: (p[1], p[0]))):
            if n == 0 and sid in SPECIAL:
                item, cnt = SPECIAL[sid], 1
            else:
                item, cnt, _ = rng.choices(table, weights=[t[2] for t in table])[0]
            name = NAMES[item]
            path = STORY + 'fielditem_%d.txt' % ev_id
            text = '// フィールドの アイテム（Tools/make_field_items.py。ステージ %d）\n@item %d %d\n#ナレーション\n' \
                   'ひかる たまの なかに どうぐが はいっていた！\\n%sを %sこ てにいれた！\n' % (sid, item, cnt, name, cnt)
            if rng.random() < 0.3:
                text += '#{player}\n%s\n' % rng.choice(QUIPS).replace('\n', '\\n')
            with open(path, 'wb') as f:
                f.write(text.replace('\n', '\r\n').encode('cp932'))
            rows.append('%d,%d,%d,%d,ACTION,,%s,1,%s' % (ev_id, sid, x, y, path, BALL_IMG))
            ev_id += 1
    replace_section('Data/CSVData/Event.csv', rows)

    # ほかの「おちている どうぐ」も ひかる たまの 絵に そろえる（ふくろ → たま）
    lines = read_lines('Data/CSVData/Event.csv')
    write_lines('Data/CSVData/Event.csv', [l.replace(POUCH_IMG, BALL_IMG) for l in lines])
    for name in os.listdir(STORY):
        if name.startswith('pickup_') and name.endswith('.txt'):
            t = open(STORY + name, 'rb').read().decode('cp932')
            t2 = t.replace('どうぐぶくろが おちている！', 'ひかる たまが おちている！').replace('ボールが おちている！', 'ひかる たまが おちている！')
            if t2 != t:
                open(STORY + name, 'wb').write(t2.encode('cp932'))
    ball_image().save(BALL_IMG)
    return rows


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    r = main()
    print('items', len(r))
