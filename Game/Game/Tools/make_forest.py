# こもれびの もり（1ばんどうろ と グランドシティの あいだ。ステージ 25〜27）を 作る
#   python Tools/make_forest.py      （Game フォルダで 実行。make_region_maps.py の さいごに 自動で 呼ばれる）
#
#   1ばんどうろの 東 → もりの 入り口（ひろば）→ 西の ゲート（ステージ25）→ もり（26）→ 東の ゲート（27）→ グランドシティ
#   ゲートは 南の 入り口から 入って 北の うらぐちから 出る（ポケモンの ゲートと 同じ）
#   もりの 中：むしとりしょうねんたち・おちている どうぐ・きりかぶに かくれた どうぐ・もりの ぬし ドクダケオウ（Lv12）
import math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

MAPDIR = 'Data/Map/Mapcsv/'
STORY = 'Data/Story/'
MARK = '# ---- こもれびの もり（Tools/make_forest.py） ----'
import json as _json
ROWS = _json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'region_chips.json'), encoding='utf-8'))['rows']   # チップ画像の 行数

GRASS, TALL, FLOWER, SAND = 40, 41, 42, 11
TREES = [998, 999, 998, 158]        # もりの 木（こい みどりが おおめ）
BUSH, STUMP, SHROOMS, SIGN = 159, 1000, 1001, 152
MAT_DOWN, MAT_UP = 59, 1003
GATEHOUSE = [[1150 + r * 10 + c for c in range(5)] for r in range(3)]   # もりの ゲート（Tools/make_edge_chips.py）
GATE_DOOR = 1172
W, H = 44, 34
FOREST, GATE_W, GATE_E = 26, 25, 27
NAME = 'こもれびの もり'

# 西の ゲート（入り口の ひろばの 北）と 東の ゲート（もりの 北東）
GW = (7, 25)      # ゲートの 左上（よこ5・たて3）。入り口 (9,27)・うらぐち (9,24)
GE = (34, 5)      # 入り口 (36,7)・うらぐち (36,4)

# 道（中心を むすぶ）・ひろば（だ円）・わき道
MAIN = [(9, 23), (9, 18), (5, 14), (5, 7), (12, 3), (23, 3), (25, 9), (20, 14), (27, 18), (34, 15), (36, 11), (36, 8)]
CLEARINGS = [(6, 10, 4, 3), (17, 4, 5, 2), (22, 15, 5, 3), (31, 25, 6, 4), (13, 20, 4, 3), (40, 18, 3, 3)]
BRANCHES = [[(20, 14), (15, 18), (13, 20)], [(27, 18), (29, 21), (31, 24)], [(5, 7), (2, 3)], [(34, 15), (39, 16), (40, 18)]]

# トレーナー：(x, y, ID, 向き, 視線)   どうぐ：(x, y, 道具ID, 個数, 名前)   かくれた どうぐ：きりかぶ (x, y, ...)
TRAINERS = [(5, 12, 301, 'DOWN', 3), (19, 3, 302, 'LEFT', 4), (24, 13, 303, 'RIGHT', 3), (35, 13, 304, 'UP', 3)]
ITEMS = [(2, 2, 12, 3, 'こはくの宝珠'), (11, 21, 1, 2, 'やくそう'), (42, 19, 5, 2, 'げどくそう'), (34, 27, 13, 1, 'るりの宝珠')]
HIDDEN = [(15, 21, 2, 1, 'じょうやくそう'), (21, 16, 18, 2, 'しびれとりのは')]
BOSS = (31, 24)
GATE_NPCS = {
    GATE_W: [(7, 5, 'guard.png@3x4', 'forest_gate_w.txt')],
    GATE_E: [(11, 4, 'elder.png@3x4', 'forest_gate_e.txt'), (11, 5, '', 'forest_gate_e.txt')],   # カウンターの おく（まえは カウンターの 上に いた）。(11,5) は カウンターごしに 話す ため
}

TRAINER_DATA = [
    (301, 'むしとりしょうねん ケイタ', 'bugboy', 120, 'もりは むしモンスターの たからばこだ！　しょうぶ！', 'うわっ　にげられた……', '33:5|87:5', 'あみを なおしたよ！　もういっかい しょうぶ！', 'ちぇー'),
    (302, 'むしとりしょうねん リク', 'bugboy2', 130, 'きのこの においが する ところには つよい やつが いるんだ', 'まけたけど いい しょうぶ だった！', '21:6|33:6', 'こんどは まけないぞ！　しょうぶ だ！', 'また あそぼうね'),
    (303, 'むしとりしょうねん ソウマ', 'bugboy', 150, 'みつけた！　きみの モンスターも つかまえちゃうぞ！', 'トレーナーの モンスターは つかまえられないんだった……', '87:5|85:6|33:6', 'もう いちど たたかって くれる？', 'そっかあ'),
    (304, 'もりガール ノノカ', 'forest_girl', 200, 'こもれびが きれいでしょ？　ちょっと あそんでいって', 'グランドシティの 宮殿も がんばってね', '76:7|33:7', 'また もりで あそびましょ', 'うふふ　またね'),
]
NPC_STYLES = {
    'bugboy': dict(child=True, hair='short', hair_c=(60, 44, 40), hat='sun', hat_c=(238, 214, 140), top_c=(96, 170, 90),
                   outfit='tshirt', accent=(250, 250, 240), lower='shorts', lower_c=(70, 90, 150), shoe=(200, 80, 60), rod=True),
    'bugboy2': dict(child=True, hair='tousled', hair_c=(120, 80, 50), hat='sun', hat_c=(238, 214, 140), top_c=(236, 190, 70),
                    outfit='tshirt', accent=(250, 250, 240), lower='shorts', lower_c=(110, 80, 60), shoe=(60, 120, 200), rod=True),
    'forest_girl': dict(female=True, hair='long', hair_c=(150, 96, 60), hat='sun', hat_c=(236, 220, 170), accent2=(110, 170, 90),
                        top_c=(240, 236, 220), outfit='girl', lower='dress_short', shoe=(140, 100, 70), basket=True,
                        accent=(230, 120, 140)),
}
ENCOUNTER = (12, [(33, 22, 3, 7), (76, 22, 3, 7), (21, 14, 4, 7), (87, 14, 4, 7), (85, 10, 4, 7), (16, 8, 3, 6),
                  (104, 6, 4, 7), (81, 4, 4, 7)])

SCRIPTS = {
    'forest_sign.txt': """// もりの 入り口の かんばん
#かんばん
この さき %s\\nぬけると グランドシティ
""" % NAME,
    'forest_gate_w.txt': """// 西の ゲートの ばんにん
#ばんにん
この さきは %s。\\nむしとりしょうねんたちが あちこちで まちかまえて いるぞ。
#ばんにん
くさむらに はいるまえに やくそうを よういして おきなさい。
""" % NAME,
    'forest_gate_e.txt': """// 東の ゲートの おじいさん
#おじいさん
もりは どうだったかね？
#おじいさん
きりかぶを よく しらべてみると　だれかが かくした どうぐが みつかる ことが あるんじゃ。
#おじいさん
それと　もりの おくの おおきな キノコには　ちかづかない ほうが いい。\\nもりの ぬしが ねむって おるからの。
""",
    'forest_boss.txt': """// もりの ぬし：ドクダケオウ（Lv12）
#ナレーション
おおきな キノコが ゆらりと うごいた……！
#ナレーション
もりの ぬしが めを さました！
@battle 22 12
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
もりの ぬしは まだ こちらを みている……
@jump fin
*caught
@on forest_boss_done
#ナレーション
もりの ぬし ドクダケオウを つかまえた！
@jump fin
*beat
@on forest_boss_done
#ナレーション
ドクダケオウは もりの おくへ きえていった……
@jump fin
*lost
#ナレーション
……きが つくと　キノコの かおりで からだが かるく なっていた。
@heal
*fin
""",
}

def chest_script(item, count, name, hidden):
    head = 'きりかぶの なかに なにか ある！' if hidden else 'ひかる たまが おちている！'
    return """// %s
@item %d %d
#ナレーション
%s\\n%sを %dこ ひろった！
""" % ('きりかぶに かくれた どうぐ' if hidden else 'おちている どうぐ', item, count, head, name, count)

# ---------- マップを つくる ----------
def build_forest():
    rng = random.Random(2612)
    g = [[GRASS] * W for _ in range(H)]
    o = [[-1] * W for _ in range(H)]
    open_ = [[False] * W for _ in range(H)]

    def carve(x, y, r=1):
        for yy in range(y - r, y + r + 1):
            for xx in range(x - r, x + r + 1):
                if 1 <= xx < W - 1 and 1 <= yy < H - 1:
                    open_[yy][xx] = True

    def line(a, b, width=1):
        (x0, y0), (x1, y1) = a, b
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            t = i / n
            x = round(x0 + (x1 - x0) * t + (0.6 * math.sin(t * 6.0 + x0) if n > 4 else 0))
            y = round(y0 + (y1 - y0) * t + (0.6 * math.cos(t * 5.0 + y0) if n > 4 else 0))
            carve(x, y, width)

    for a, b in zip(MAIN, MAIN[1:]):
        line(a, b, 1)
    for br in BRANCHES:
        for a, b in zip(br, br[1:]):
            line(a, b, 1)
    for cx, cy, rx, ry in CLEARINGS:
        for y in range(cy - ry - 1, cy + ry + 2):
            for x in range(cx - rx - 1, cx + rx + 2):
                d = ((x - cx) / (rx + 0.5)) ** 2 + ((y - cy) / (ry + 0.5)) ** 2
                if d <= 1.0 + rng.uniform(-0.15, 0.1) and 1 <= x < W - 1 and 1 <= y < H - 1:
                    open_[y][x] = True

    # 入り口の ひろば（南西・もりの 外）と 出口の ひろば（北東・もりの 外）
    for y in range(28, 33):
        for x in range(1, 16):
            open_[y][x] = True
    for y in range(1, 4):
        for x in range(30, W - 1):
            open_[y][x] = True
    for y in (29, 30, 31):                                   # 西の 出口（1ばんどうろ）
        open_[y][0] = True
    for y in (1, 2, 3):                                      # 東の 出口（グランドシティ）
        open_[y][W - 1] = True
    # ゲートの まわりは 木の かべ（入り口と うらぐちだけ あける）
    for y in range(24, 28):
        for x in range(0, 17):
            open_[y][x] = False
    for y in range(4, 8):
        for x in range(28, W):
            open_[y][x] = False
    open_[24][GW[0] + 2] = True; open_[23][GW[0] + 2] = True
    open_[4][GE[0] + 2] = True; open_[8][GE[0] + 2] = True
    # もりの 中と 外を わける（北東の ひろばに もりから 入れないように）
    for x in range(28, W):
        open_[0][x] = False

    # 地面と 木
    for y in range(H):
        for x in range(W):
            if not open_[y][x]:
                o[y][x] = rng.choice(TREES)
    # 道（土の みち）：入り口から ゲートまで と もりの 中の 本道
    def road(a, b):
        (x0, y0), (x1, y1) = a, b
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            x = round(x0 + (x1 - x0) * i / n); y = round(y0 + (y1 - y0) * i / n)
            for dx in (0, 1):
                if open_[y][min(W - 1, x + dx)]:
                    g[y][min(W - 1, x + dx)] = SAND
    for a, b in [((0, 30), (8, 30)), ((8, 30), (8, 28)), ((35, 2), (W - 1, 2)), ((35, 3), (35, 2))]:
        road(a, b)
    # くさむら：ひろばの 中・道の わき
    for cx, cy, rx, ry in CLEARINGS[:3] + CLEARINGS[4:]:
        for y in range(cy - ry, cy + ry + 1):
            for x in range(cx - rx, cx + rx + 1):
                if open_[y][x] and g[y][x] == GRASS and rng.random() < 0.7:
                    g[y][x] = TALL
    for (x, y) in [(xx, yy) for yy in range(8, 24) for xx in range(1, W - 1)]:
        if open_[y][x] and g[y][x] == GRASS and rng.random() < 0.18:
            g[y][x] = TALL
    # 入り口の ひろばは 花と 草
    for y in range(28, 33):
        for x in range(1, 16):
            if g[y][x] == GRASS and rng.random() < 0.12:
                g[y][x] = FLOWER
    for y in range(1, 4):
        for x in range(30, W - 1):
            if g[y][x] == GRASS and rng.random() < 0.12:
                g[y][x] = FLOWER
    # ゲートの 家
    for gx, gy in (GW, GE):
        for r in range(3):
            for c in range(5):
                o[gy + r][gx + c] = GATEHOUSE[r][c]
                g[gy + r][gx + c] = GRASS
        g[gy - 1][gx + 2] = MAT_UP                            # うらぐちの マット
        o[gy - 1][gx + 2] = -1
    # ぬしの ひろば：キノコの わ
    bx, by = BOSS
    for dx, dy in ((-2, -1), (2, -1), (-2, 1), (2, 1), (0, -2), (0, 2), (-3, 0), (3, 0)):
        if open_[by + dy][bx + dx] and o[by + dy][bx + dx] == -1:
            o[by + dy][bx + dx] = SHROOMS
            g[by + dy][bx + dx] = GRASS
    for y in range(by - 3, by + 4):
        for x in range(bx - 4, bx + 5):
            if g[y][x] == TALL: g[y][x] = GRASS                  # ぬしの まわりは くさむらに しない
    # きりかぶ（かくれた どうぐ）と かんばん
    for x, y, *_ in HIDDEN:
        o[y][x] = STUMP; g[y][x] = GRASS
    o[29][12] = SIGN
    for x, y, *_ in ITEMS + [(t[0], t[1]) for t in TRAINERS] + [BOSS]:
        if g[y][x] == TALL: g[y][x] = GRASS
        o[y][x] = -1 if o[y][x] not in (STUMP,) else o[y][x]
    return g, o, open_

def build_gate(exit_text):
    """20×12。部屋は 5〜14列・3〜8行。下の マット (9,9)・上の うらぐち (9,2)"""
    g = [[50] * 20 for _ in range(12)]
    o = [[-1] * 20 for _ in range(12)]
    for x in range(5, 14):
        g[3][x] = 51
        for y in range(4, 9):
            g[y][x] = 55
    g[3][9] = 55                                              # うらぐちの とおりみち
    g[2][9] = MAT_UP
    g[9][9] = MAT_DOWN
    o[4][5] = 81; o[4][13] = 81; o[8][5] = 99; o[8][13] = 99   # はちうえ・たる
    o[5][10] = 90; o[5][11] = 91; o[5][12] = 92              # カウンター
    return g, o

def write_csv(path, rows):
    with open(path, 'wb') as f:
        f.write('\r\n'.join(','.join(str(v) for v in r) for r in rows).encode('cp932') + b'\r\n')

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
        cut = lines.index(MARK)
        rest = lines[cut + 1:]
        nxt = next((i for i, l in enumerate(rest) if l.startswith('# ---- ') and l != MARK), len(rest))
        lines = lines[:cut] + rest[nxt:]          # ほかの ツールの 区切りより うしろは のこす
    while lines and lines[-1] == '': lines.pop()
    write_lines(path, lines + [MARK] + new_lines)

def main():
    g, o, _ = build_forest()
    write_csv(MAPDIR + '%02d_komorebi_forest.csv' % FOREST, g)
    write_csv(MAPDIR + '%02d_komorebi_forest_obj.csv' % FOREST, o)
    for sid in (GATE_W, GATE_E):
        gg, oo = build_gate('')
        write_csv(MAPDIR + '%02d_forest_gate_%s.csv' % (sid, 'w' if sid == GATE_W else 'e'), gg)
        write_csv(MAPDIR + '%02d_forest_gate_%s_obj.csv' % (sid, 'w' if sid == GATE_W else 'e'), oo)

    replace_section(MAPDIR + 'StageList.csv', [
        '%d,%s%02d_forest_gate_w.csv,%s%02d_forest_gate_w_obj.csv,Data/Image/Map/mapchip1.png,64,64,10,%d,' % (GATE_W, MAPDIR, GATE_W, MAPDIR, GATE_W, ROWS),
        '%d,%s%02d_komorebi_forest.csv,%s%02d_komorebi_forest_obj.csv,Data/Image/Map/mapchip1.png,64,64,10,%d,%s' % (FOREST, MAPDIR, FOREST, MAPDIR, FOREST, ROWS, NAME),
        '%d,%s%02d_forest_gate_e.csv,%s%02d_forest_gate_e_obj.csv,Data/Image/Map/mapchip1.png,64,64,10,%d,' % (GATE_E, MAPDIR, GATE_E, MAPDIR, GATE_E, ROWS),
    ])

    wx, wy = GW[0] + 2, GW[1]          # 西の ゲート：入り口 (wx, wy+2)・うらぐちの マット (wx, wy-1)
    ex, ey = GE[0] + 2, GE[1]
    warps = []
    for i in range(3):
        warps.append((1, 31, 17 + i, FOREST, 1, 29 + i))         # 1ばんどうろの 東 → もりの 入り口
        warps.append((FOREST, 0, 29 + i, 1, 30, 17 + i))
        warps.append((FOREST, W - 1, 1 + i, 16, 1, 19 + i))       # もりの 東 → グランドシティの 西
        warps.append((16, 0, 19 + i, FOREST, W - 2, 1 + i))
    warps += [
        (FOREST, wx, wy + 2, GATE_W, 9, 8), (GATE_W, 9, 9, FOREST, wx, wy + 3),       # 西の ゲート 南
        (GATE_W, 9, 2, FOREST, wx, wy - 2), (FOREST, wx, wy - 1, GATE_W, 9, 3),       # 西の ゲート 北（うらぐち）
        (FOREST, ex, ey + 2, GATE_E, 9, 8), (GATE_E, 9, 9, FOREST, ex, ey + 3),
        (GATE_E, 9, 2, FOREST, ex, ey - 2), (FOREST, ex, ey - 1, GATE_E, 9, 3),
    ]
    replace_section(MAPDIR + 'WarpList.csv', [','.join(str(v) for v in w) for w in warps])

    for name, text in SCRIPTS.items():
        with open(STORY + name, 'wb') as f:
            f.write(text.replace('\n', '\r\n').encode('cp932'))
    ev, eid = [], 3000
    def add(sid, x, y, trig, cond, script, once, image=''):
        nonlocal eid
        ev.append('%d,%d,%d,%d,%s,%s,%s,%d,%s' % (eid, sid, x, y, trig, cond, script, once, image)); eid += 1
    add(FOREST, 12, 29, 'ACTION', '', STORY + 'forest_sign.txt', 0)
    for n, (x, y, item, cnt, nm) in enumerate(ITEMS):
        path = STORY + 'forest_item_%d.txt' % (n + 1)
        with open(path, 'wb') as f: f.write(chest_script(item, cnt, nm, False).replace('\n', '\r\n').encode('cp932'))
        add(FOREST, x, y, 'ACTION', '', path, 1, 'Data/Image/Event/item_ball.png')
    for n, (x, y, item, cnt, nm) in enumerate(HIDDEN):
        path = STORY + 'forest_hidden_%d.txt' % (n + 1)
        with open(path, 'wb') as f: f.write(chest_script(item, cnt, nm, True).replace('\n', '\r\n').encode('cp932'))
        add(FOREST, x, y, 'ACTION', '', path, 1)
    add(FOREST, BOSS[0], BOSS[1], 'ACTION', '!forest_boss_done', STORY + 'forest_boss.txt', 0, 'Data/Image/Event/big_mushroom.png')
    for sid, npcs in GATE_NPCS.items():
        for x, y, img, script in npcs:
            add(sid, x, y, 'ACTION', '', STORY + script, 0, ('Data/Image/Character/Npc/' + img) if img else '')
    replace_section('Data/CSVData/Event.csv', ev)

    moves = {301: 'WANDER:2', 302: 'LOOK', 303: 'WANDER:2', 304: ''}   # うごきかた（7列め）
    replace_section('Data/CSVData/TrainerSpawn.csv', ['%d,%d,%d,%d,%s,%d,%s' % (FOREST, x, y, tid, d, s, moves.get(tid, '')) for x, y, tid, d, s in TRAINERS])
    replace_section('Data/CSVData/Trainer.csv', ['%d,%s,Data/Image/Character/Npc/%s.png@3x4,%d,%s,%s,%s,%s,%s' % t for t in TRAINER_DATA])
    import trainer_parties; trainer_parties.apply(quiet=True)   # 手持ちは Tools/trainer_parties.py の 表に そろえる
    try:
        import make_npc_sprites as npc
        for key, style in NPC_STYLES.items():
            npc.sheet(style).save('Data/Image/Character/Npc/%s.png' % key)
    except Exception as e:
        print('NPC の 絵を 作れませんでした:', e)
    rate, mons = ENCOUNTER
    replace_section('Data/CSVData/EncounterList.csv', ['%d,%d,%d,%d,%d,%d,%d' % (FOREST, TALL, rate, m, lo, hi, w) for m, w, lo, hi in mons])
    replace_section(MAPDIR + 'BlockList.csv', ['-1,998', '-1,999', '-1,1000'] +
                    ['-1,%d' % n for row in GATEHOUSE for n in row if n != GATE_DOOR])
    replace_section('Data/CSVData/BattleBackground.csv', ['%d,Data/Image/Battle/bg_forest.png,%s,FOREST' % (FOREST, NAME)])

if __name__ == '__main__':
    main()
    print('ok')
