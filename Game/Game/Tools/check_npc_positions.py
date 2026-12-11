# -*- coding: utf-8 -*-
"""
人（トレーナー・イベントの 人）が 壁や 岩の 上に いないか、
段差を とびおりた さきで 出られなく なる ばしょ（つみ）が ないか しらべる。

  python Tools/check_npc_positions.py

なにも 出なければ OK。マップを 作りなおしたあとに 実行してください。
（宮殿の しかけ・カウンターの むこうの 人・つくえの 上の 宝珠 などは わざと なので しらべない）
"""
import os
import collections

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
DOORS = {125, 128, 141, 142, 155, 156, 187}


def rows(path):
    out = []
    for l in open(path, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n'):
        c = l.split(',')
        if l and not l.startswith('#') and c[0].strip().lstrip('-').isdigit():
            out.append(c)
    return out


def grid(path):
    return [[int(v) for v in l.split(',')] for l in open(path, encoding='cp932').read().split() if l]


stages, names = {}, {}
for c in rows('Data/Map/Mapcsv/StageList.csv'):
    sid = int(c[0])
    stages[sid] = (grid(c[1]), grid(c[2]) if c[2] and os.path.exists(c[2]) else None)
    names[sid] = c[8] if len(c) > 8 else ''
blocked = collections.defaultdict(set)
for c in rows('Data/Map/Mapcsv/BlockList.csv'):
    blocked[int(c[0])].add(int(c[1]))


def walkable(sid, x, y):
    g, o = stages[sid]
    if not (0 <= y < len(g) and 0 <= x < len(g[0])):
        return False
    b = blocked[-1] | blocked[sid]
    gv, ov = g[y][x], (o[y][x] if o else -1)
    if gv in DOORS or ov in DOORS:
        return True
    return gv not in b and (ov == -1 or ov not in b)


trainers = {int(c[0]): c[1] for c in rows('Data/CSVData/Trainer.csv')}
bad = 0
for c in rows('Data/CSVData/TrainerSpawn.csv'):
    sid, x, y, tid = int(c[0]), int(c[1]), int(c[2]), int(c[3])
    if sid in stages and not walkable(sid, x, y):
        print('トレーナー', tid, trainers.get(tid, '?'), '：', sid, names.get(sid, ''), (x, y), 'は 通れない マスの 上')
        bad += 1
for c in rows('Data/CSVData/Event.csv'):
    if len(c) > 8 and 'Character' in c[8] and c[4] != 'AUTO':
        sid, x, y = int(c[1]), int(c[2]), int(c[3])
        if sid in stages and not walkable(sid, x, y):
            print('イベントの 人', c[0], os.path.basename(c[6]), '：', sid, names.get(sid, ''), (x, y), 'は 通れない マスの 上')
            bad += 1

# ---- 段差の つみ：出口から 行けるのに、出口へ もどれない マス ----
LEDGE = {1010: (0, 1), 1013: (-1, 0), 1014: (1, 0)}
warps = [tuple(int(v) for v in c[:6]) for c in rows('Data/Map/Mapcsv/WarpList.csv') if len(c) >= 6]
event_solid = collections.defaultdict(set)
for c in rows('Data/CSVData/Event.csv'):
    if len(c) > 8 and c[8].strip() and c[4] != 'AUTO':
        event_solid[int(c[1])].add((int(c[2]), int(c[3])))
for c in rows('Data/CSVData/TrainerSpawn.csv'):
    event_solid[int(c[0])].add((int(c[1]), int(c[2])))
for sid, (g, o) in sorted(stages.items()):
    if o is None or not any(v in LEDGE for row in o for v in row):
        continue
    H, W = len(g), len(g[0])
    ok = lambda x, y: walkable(sid, x, y) and (x, y) not in event_solid[sid]
    ents = {(x, y) for (s, x, y, d, dx, dy) in warps if s == sid} | {(dx, dy) for (s, x, y, d, dx, dy) in warps if d == sid}
    ents = {p for p in ents if 0 <= p[0] < W and 0 <= p[1] < H}

    def nexts(x, y):
        for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + a, y + b
            if 0 <= nx < W and 0 <= ny < H:
                if ok(nx, ny):
                    yield (nx, ny)
                elif o[ny][nx] in LEDGE and LEDGE[o[ny][nx]] == (a, b):
                    lx, ly = nx + a, ny + b
                    if 0 <= lx < W and 0 <= ly < H and ok(lx, ly):
                        yield (lx, ly)
    fwd, st = set(ents), list(ents)
    while st:
        p = st.pop()
        for q in nexts(*p):
            if q not in fwd:
                fwd.add(q); st.append(q)
    rev = collections.defaultdict(list)
    for p in fwd:
        for q in nexts(*p):
            rev[q].append(p)
    back, st = set(e for e in ents if e in fwd), [e for e in ents if e in fwd]
    while st:
        p = st.pop()
        for q in rev[p]:
            if q not in back:
                back.add(q); st.append(q)
    # 段差の おりる ところが ふさがっている（とびおりられない 段差）
    for y in range(H):
        for x in range(W):
            if o[y][x] in LEDGE:
                a, b = LEDGE[o[y][x]]
                lx, ly = x + a, y + b
                if 0 <= lx < W and 0 <= ly < H and (lx, ly) in event_solid[sid]:
                    print('段差の 下に 人・どうぐ', sid, names.get(sid, ''), (lx, ly))
                    bad += 1
    trap = sorted(fwd - back)
    if trap:
        print('つみ', sid, names.get(sid, ''), len(trap), 'マス 例', trap[:5])
        bad += 1

# ---- 水の 上に 木・かざり・さく・段差・看板 が のっていないか ----
ON_WATER_NG = {158, 159, 138, 148, 737, 360, 361, 362, 363, 364, 365, 366, 369, 370, 380, 150, 151, 152, 1010, 1013, 1014}
WATER_CHIPS = {6, 7, 8, 16, 17, 18, 27, 28}
for sid, (g, o) in sorted(stages.items()):
    if o is None:
        continue
    ng = [(x, y) for y in range(len(g)) for x in range(len(g[0])) if g[y][x] in WATER_CHIPS and o[y][x] in ON_WATER_NG]
    if ng:
        print('水の 上に もの', sid, names.get(sid, ''), ng[:5])
        bad += 1
print('OK' if bad == 0 else '%d こ おかしい' % bad)
