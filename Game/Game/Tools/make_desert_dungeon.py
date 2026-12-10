# 砂漠の 遺跡（5・6ばんどうろ）と ピラミッド（ステージ 46〜48）を 作る
#   python Tools/make_desert_dungeon.py      （Game フォルダで 実行）
#   ※ make_region_maps.py の さいごに 自動で 呼ばれる（あちらが 5・6ばんどうろを 作りなおしても、ここで 上書きする）
#
#   5ばんどうろ・6ばんどうろ … さがんの かべで できた 迷路。りゅうさを ふむと 入り口へ もどされる
#   6ばんどうろの 西に ピラミッド（ステージ46 1F → 47 B1F → 48 おく）
#   B1F の いしの とびらは ロザリオを 6つ もっていると ひらく。おくには たいようの けもの ナツビ（Lv50）
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

MAPDIR = 'Data/Map/Mapcsv/'
MARK = '# ---- 砂漠の 遺跡・ピラミッド（Tools/make_desert_dungeon.py） ----'
import json as _json
ROWS = _json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'region_chips.json'), encoding='utf-8'))['rows']   # チップ画像の 行数

# ---------- チップ ----------
DUNE, FLOOR, ALTAR_FLOOR = 367, 990, 991
DRY, DUNE_ROAD, QUICKSAND = 732, 731, 992
STAIRS_DOWN, STAIRS_UP = 993, 994
BRAZIER, PILLAR, GLYPH = 995, 996, 997
WALL = 1050
CACTUS = 360
PALM = [[370], [380]]
SIGN = 152
PYRAMID = [[1100 + r * 10 + c for c in range(7)] for r in range(5)]
PYRAMID_DOOR = 1143

# ---------- 間取り ----------
ROUTE5 = [
    "##########################...###",
    "#,,,,,......#......,,,,..#...#.#",
    "#,,,,,..c...#......,,,,..#...#.#",
    "#,,,,,......#..######....#...#.#",
    "#...........#..#....#....#...#.#",
    "######..#####..#.i..#..........#",
    "#.......#......#....####..###..#",
    "#..p....#..,,,,,....#.....#....#",
    "#.......#..,,,,,....#.....#....#",
    "####S...#..,,,,,..T.#..11.#..###",
    "........#...........#..11.#....#",
    "...........######...#.........,#",
    "........T..#.......c#####..#..,#",
    "#######....#.,,,,.......#..#..,#",
    "#.....#....#.,,,,.......#..#####",
    "#.i...#....#.,,,,..###..#......#",
    "#.....#....#.......#....#..,,,.#",
    "#.....######..p....#..###..,,,.#",
    "#..........#.......#.......,,,.#",
    "#..,,,,....#####...#...c...#####",
    "#..,,,,............#.......#...#",
    "#..,,,,..c....p....#####...T...#",
    "#.........................#....#",
    "################################",
]
ROUTE6 = [
    "##########...###########",
    "#,,,,....#...#.......,,#",
    "#,,,,....#...#..c....,,#",
    "#........#...#..####...#",
    "####..####...#..#..#...#",
    "#.......T....#..#i.#...#",
    "#..,,,,......#..#..#...#",
    "#..,,,,..#####..#..#...#",
    "#..,,,,..#.........#####",
    "#........#....11.......#",
    "#####..###....11.......#",
    "#.........######..T....#",
    "#.Y..........#....#....#",
    "#............#....#..,,#",
    "#............#..###..,,#",
    "#............#.......,,#",
    "#............######..###",
    "#................#.....#",
    "##########..p....#..c..#",
    "#.......#........#.....#",
    "#..i....#..####..###...#",
    "#.......#..#..#....#...#",
    "#####..##..#..#....#...#",
    "#..........#..#..T.....#",
    "#..,,,,,...#..#####..###",
    "#..,,,,,...#.....22....#",
    "#..,,,,,......#..22....#",
    "#.........c...#..,,,,..#",
    "####..#########..,,,,..#",
    "#.................,,,..#",
    "#.............p........#",
    "##########...###########",
]
PYR1 = [
    "########################",
    "#B..G........G......B..#",
    "#....#####..#####......#",
    "#.i..#...#..#...#..T...#",
    "#....#.D.#..#.i.#......#",
    "#....#...#..#...#..##..#",
    "##.###...#..#...#..##..#",
    "#..#.....#..##.##......#",
    "#..#..T..#...........###",
    "#..#.....#####..11...#.#",
    "#..#.........#..11...#.#",
    "#..####..I...#.......#.#",
    "#........#...######..#.#",
    "#.33.....#.......#...#.#",
    "#.33.....#..I....#.T.#.#",
    "#........#.......#...#.#",
    "######...######..#.....#",
    "#B....................B#",
    "#.....................I#",
    "###########..###########",
]
PYR2 = [
    "########################",
    "#B..G...#......#...G..B#",
    "#.......#..D...#.......#",
    "#...I...#......#...I...#",
    "#.......####XX##.......#",
    "####..##........##..####",
    "#..#..#.............#..#",
    "#..#..#..T..........#..#",
    "#..#..########..##..#..#",
    "#.i#.........11..#..#i.#",
    "#..#.............#.....#",
    "#..######..#######..##.#",
    "#..........#.....#..#..#",
    "#..........#..T..#..#..#",
    "#..........#.....#..#..#",
    "#####..#####..I..#..####",
    "#..........#.....#.....#",
    "#..........#.....#..T..#",
    "#B...U.....#..........B#",
    "########################",
]
PYR3 = [
    "################",
    "#G....G..G....G#",
    "#.B..*****...B.#",
    "#....*****.....#",
    "#.I..**A**...I.#",
    "#....*****.....#",
    "#....*****.....#",
    "#.I..*****...I.#",
    "#..............#",
    "#.B....i.....B.#",
    "#......U.......#",
    "################",
]

# ステージ: (図面, 外か, キー, 名前)
STAGES = {
    32: (ROUTE5, True, 'route5', '5ばんどうろ'),
    33: (ROUTE6, True, 'route6', '6ばんどうろ'),
    46: (PYR1, False, 'pyramid_1f', 'ピラミッド 1F'),
    47: (PYR2, False, 'pyramid_b1f', 'ピラミッド B1F'),
    48: (PYR3, False, 'pyramid_deep', 'ピラミッドの おく'),
}
# りゅうさ：(ステージ, 番号) → (行き先ステージ, x, y)
SAND = {
    (32, '1'): (32, 2, 11),
    (33, '1'): (33, 11, 30), (33, '2'): (33, 11, 30),
    (46, '1'): (47, 2, 16), (46, '3'): (47, 21, 16),
    (47, '1'): (47, 5, 17),
}
# トレーナー（あらわれる じゅん）：(ID, 向き, 視線)
TRAINERS = {
    32: [(201, 'LEFT', 3), (202, 'RIGHT', 3), (203, 'UP', 3)],
    33: [(204, 'RIGHT', 3), (205, 'DOWN', 3), (206, 'LEFT', 3)],
    46: [(207, 'DOWN', 3), (208, 'RIGHT', 3), (209, 'UP', 3)],
    47: [(210, 'DOWN', 3), (211, 'DOWN', 2), (212, 'LEFT', 3)],
}
# たからばこ（あらわれる じゅん）：(道具ID, 個数, 道具名)
CHESTS = {
    32: [(2, 2, 'じょうやくそう'), (13, 3, 'るりの宝珠')],
    33: [(25, 1, 'はやてのくつ'), (19, 2, 'うつつのみ')],
    46: [(10, 1, 'よみがえりのはな'), (17, 1, 'めざめのいし')],
    47: [(23, 1, 'まりょくのティアラ'), (14, 3, 'こうぎょくの宝珠')],
    48: [(4, 2, 'りゅうのしずく')],
}

TRAINER_DATA = [
    # id, 名前, 絵, 賞金, 出あい, まけ, 手持ち, 再戦, ことわり
    (201, 'たんけんか ダイチ', 'explorer', 900, 'この いせきの おくには おたからが ねむってるんだ！', 'おたからより きみの ほうが すごいや', '18:14|85:15', 'また あったね！　もういちど しょうぶ しよう！', 'そっか。おたから さがし がんばって'),
    (202, 'さばくの こども リコ', 'desert_kid', 600, 'すなの なかで まいごに なっちゃった……　しょうぶ して！', 'でぐちは あっちかなあ', '23:14|87:14', 'まだ まよってるの……　もういっかい やろう！', 'うん……　またね'),
    (203, 'キャラバン ハルク', 'caravan', 1100, 'ラクダより たよりに なる なかまを みせて やろう', 'いい たびを してきたようだな', '64:16|35:15|19:16', 'たびの とちゅうだ。もう いちど てあわせ するか？', 'そうか。すなあらしに きをつけな'),
    (204, 'たんけんか ミライ', 'explorer_f', 900, 'ピラミッドを めざしてるの？　わたしも よ！', 'あなたなら おくまで いけそう', '111:16|23:17', 'また あったわね！　しょうぶ しましょ！', 'そう？　じゃあ きをつけてね'),
    (205, 'さばくの こども ソラ', 'desert_kid', 650, 'りゅうさに おちたら いりぐちまで もどされちゃうよ！', 'ぼくも なんども おちたんだ', '87:16|85:16', 'また しょうぶ しよう！', 'ちぇっ'),
    (206, 'キャラバン アズマ', 'caravan', 1200, 'この みちを ぬけたら サラウンドタウンだ。そのまえに いっしょうぶ！', 'みごとだ！　まちは もう すぐだぞ', '19:18|64:17|111:17', 'もういちど みせて くれるか？', 'また いつでも こい'),
    (207, 'こうこがくしゃ イセキ', 'archaeologist', 1600, 'この ピラミッドは たいようを まつる ための ものなんだ', 'ふうむ……　きみの つよさも けんきゅう したいね', '89:20|23:19|24:21', 'けんきゅうの つづきだ。もういちど たのむよ', 'ざんねん。また こんど'),
    (208, 'おはかもり サラ', 'tomb_keeper', 1500, 'ここは ねむりの ばしょ。しずかに しなさい', 'あなたの こころは けがれて いないようね', '29:20|31:21', 'もういちど しれんを うけますか？', 'では しずかに おとおりなさい'),
    (209, 'こうこがくしゃ ハニワ', 'archaeologist', 1700, 'はにわの なかまを あつめるのが しゅみでね', 'はにわより かたい いしだな きみは', '89:21|90:23', 'また はにわを みせびらかしたい！　どうだい？', 'そうか ざんねん'),
    (210, 'いせきの ばんにん ガルド', 'ruin_guard', 2200, 'この さきへ すすむ ものは わたしを たおして いけ！', 'とおるが よい……　ただし とびらは ロザリオで しか ひらかぬ', '90:24|65:24|30:25', 'ふたたび てあわせ ねがおう', 'うむ'),
    (211, 'のろいの みこ アヌ', 'priestess', 2000, 'たいようの けものを おこしては ならぬ……', 'あなたなら けものと わかりあえるかも しれない', '44:24|31:25|49:26', 'もういちど あなたの ちからを みせて', 'そう……　また おいでなさい'),
    (212, 'たんけんか ダイチ', 'explorer', 1800, 'また あったね！　こんどは ほんきで いくよ！', 'やっぱり きみは すごいや！', '19:24|86:25|24:24', 'もう いっかい たのむよ！', 'じゃあ また あとで'),
]
NPC_STYLES = {
    'explorer': dict(hair='short', hair_c=(92, 60, 40), hat='bucket', hat_c=(196, 170, 112), top_c=(214, 196, 150),
                     outfit='vest', vest_c=(150, 110, 66), lower='pants', lower_c=(120, 100, 70), shoe=(90, 62, 40),
                     accent=(200, 70, 50), blush=False),
    'explorer_f': dict(female=True, hair='pony', hair_c=(150, 86, 50), hat='bucket', hat_c=(196, 170, 112),
                       top_c=(236, 220, 180), outfit='vest', vest_c=(150, 110, 66), lower='pants', lower_c=(120, 100, 70),
                       shoe=(90, 62, 40), accent=(60, 140, 120)),
    'desert_kid': dict(child=True, hair='short', hair_c=(60, 40, 30), hat='sun', hat_c=(236, 214, 150), top_c=(240, 236, 220),
                       outfit='tshirt', accent=(220, 120, 60), lower='shorts', lower_c=(170, 120, 70), shoe=(150, 100, 60)),
    'caravan': dict(hair='short', hair_c=(40, 30, 26), mustache=True, top_c=(176, 70, 52), outfit='jacket',
                    accent2=(240, 196, 80), cape=(230, 210, 170), lower='pants', lower_c=(230, 216, 180), shoe=(110, 70, 40),
                    blush=False),
    'archaeologist': dict(hair='tousled', hair_c=(120, 110, 100), glasses=True, mustache=True, hat='bucket',
                          hat_c=(170, 150, 100), top_c=(222, 210, 180), outfit='vest', vest_c=(110, 90, 60), lower='pants',
                          lower_c=(100, 90, 70), shoe=(80, 60, 40), blush=False),
    'tomb_keeper': dict(female=True, hair='long', hair_c=(30, 28, 40), veil=True, top_c=(240, 236, 224), outfit='nun',
                        lower='long', lower_c=(240, 236, 224), shoe=(170, 130, 60), accent=(230, 186, 70)),
    'ruin_guard': dict(hair='helmet', top_c=(190, 150, 80), outfit='guard', lower='pants', lower_c=(120, 90, 50),
                       spear=True, shoe=(80, 60, 40), blush=False, accent=(250, 210, 80), accent2=(60, 120, 170),
                       metal=(210, 170, 90)),
    'priestess': dict(female=True, hair='long', hair_c=(24, 22, 30), eye=(150, 110, 40), top_c=(240, 236, 226), outfit='noble',
                      accent=(240, 200, 80), accent2=(70, 130, 190), cape=(214, 170, 80), lower='long',
                      lower_c=(236, 230, 214), shoe=(200, 160, 70), crown=True),
}

ENCOUNTERS = {   # ステージ: (出やすさ%, [(図鑑, 重み, 下, 上)])
    46: (8, [(89, 25, 18, 22), (29, 20, 18, 22), (35, 20, 18, 22), (23, 15, 18, 22), (31, 10, 19, 22), (48, 5, 20, 22),
             (90, 3, 34, 34), (111, 2, 20, 22)]),
    47: (10, [(89, 20, 22, 26), (90, 6, 34, 36), (29, 15, 22, 26), (31, 15, 22, 26), (24, 12, 22, 26), (36, 10, 23, 26),
              (48, 8, 22, 26), (111, 8, 22, 26), (30, 4, 26, 27), (65, 2, 28, 29)]),
}

# ---------- 台本 ----------
STORY = 'Data/Story/'
SCRIPTS = {
    'desert_sign.txt': """// 5ばんどうろの 入り口の かんばん
#かんばん
この さき 砂の いせき。\\nりゅうさを ふむと 入り口まで もどされます。
""",
    'pyramid_enter.txt': """// ピラミッドに はじめて 入ったとき
#ナレーション
ひんやりと した くうきが ただよっている……\\nかべには たいようの もようが きざまれている。
""",
    'pyramid_door.txt': """// B1F の いしの とびら（ロザリオを 6つ もっていると ひらく）
@if $rosario >= 6 open
#ナレーション
いしの とびらに たいようの もようが きざまれている。
#ナレーション
「8つの ロザリオの うち 6つを もつ ものよ　すすめ」\\n……と かいてある。
@jump fin
*open
#ナレーション
もっている ロザリオが ひかりだした！\\nいしの とびらが ゆっくりと ひらいていく……
@on desert_door_open
*fin
""",
    'pyramid_altar.txt': """// ピラミッドの おく：たいようの けもの ナツビ（Lv50）
#ナレーション
さいだんの うえで まばゆい ひかりが うずを まいている……
#ナレーション
ひかりの なかから なにかが あらわれた！
@battle 115 50
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
ひかりは まだ さいだんの うえで ゆらめいている……
@jump fin
*caught
@on natsubi_done
#ナレーション
たいようの けもの ナツビを つかまえた！
@jump fin
*beat
@on natsubi_done
#ナレーション
ナツビは ひかりの つぶに なって そらへ のぼっていった……
@jump fin
*lost
#ナレーション
……めを さますと からだの いたみが きえていた。\\nナツビの ひかりが まもって くれたようだ。
@heal
*fin
""",
}
def chest_script(item, count, name):
    return """// たからばこ（1回だけ）
@item %d %d
#ナレーション
たからばこを あけた！\\n%sを %dこ てにいれた！
""" % (item, count, name, count)

# ---------- しくみ ----------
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
    """MARK から あとを 作りなおす（MARK より 前は さわらない）"""
    lines = read_lines(path)
    if MARK in lines:
        lines = lines[:lines.index(MARK)]
    while lines and lines[-1] == '':
        lines.pop()
    write_lines(path, lines + [MARK] + new_lines)

def build_map(sid):
    plan, outdoor, key, name = STAGES[sid]
    h, w = len(plan), len(plan[0])
    assert all(len(r) == w for r in plan), (sid, [len(r) for r in plan])
    base = DUNE if outdoor else FLOOR
    g = [[base] * w for _ in range(h)]
    o = [[-1] * w for _ in range(h)]
    marks = {}
    for y, row in enumerate(plan):
        for x, ch in enumerate(row):
            marks.setdefault(ch, []).append((x, y))
            if ch == '#': g[y][x] = WALL
            elif ch == 'G': g[y][x] = WALL; o[y][x] = GLYPH
            elif ch == ',': g[y][x] = DRY
            elif ch == '=': g[y][x] = DUNE_ROAD
            elif ch.isdigit(): g[y][x] = QUICKSAND
            elif ch == 'D': g[y][x] = STAIRS_DOWN
            elif ch == 'U': g[y][x] = STAIRS_UP
            elif ch in '*A': g[y][x] = ALTAR_FLOOR
            elif ch == 'c': o[y][x] = CACTUS
            elif ch == 'B': o[y][x] = BRAZIER
            elif ch == 'I': o[y][x] = PILLAR
            elif ch == 'S': o[y][x] = SIGN
            elif ch == 'p':
                o[y][x] = PALM[1][0]
                if y > 0: o[y - 1][x] = PALM[0][0]
    for (x, y) in marks.get('Y', []):
        for r in range(5):
            for c in range(7):
                o[y + r][x + c] = PYRAMID[r][c]
    return g, o, marks

def write_csv(path, rows):
    with open(path, 'wb') as f:
        f.write('\r\n'.join(','.join(str(v) for v in r) for r in rows).encode('cp932') + b'\r\n')

def main():
    built = {sid: build_map(sid) for sid in STAGES}
    for sid, (g, o, _) in built.items():
        key = STAGES[sid][2]
        write_csv(MAPDIR + '%02d_%s.csv' % (sid, key), g)
        write_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, key), o)

    # ---- ステージ ----
    replace_section(MAPDIR + 'StageList.csv', [
        '%d,%s%02d_%s.csv,%s%02d_%s_obj.csv,Data/Image/Map/mapchip1.png,64,64,10,%d,%s'
        % (sid, MAPDIR, sid, STAGES[sid][2], MAPDIR, sid, STAGES[sid][2], ROWS, STAGES[sid][3])
        for sid in (46, 47, 48)])

    # ---- ワープ ----
    warps = []
    m = built
    py = m[33][2]['Y'][0]
    door = (py[0] + 3, py[1] + 4)
    for x in (11, 12):                                    # ピラミッドの 入り口 ⇔ 1F の 下
        warps.append((46, x, 19, 33, door[0], door[1] + 1))
    warps.append((33, door[0], door[1], 46, 11, 18))
    da, ua = m[46][2]['D'][0], m[47][2]['U'][0]
    warps.append((46, da[0], da[1], 47, ua[0] + 1, ua[1]))      # 1F の くだり → B1F の のぼりの 右
    warps.append((47, ua[0], ua[1], 46, da[0], da[1] + 1))      # B1F の のぼり → 1F の くだりの 下
    db, ub = m[47][2]['D'][0], m[48][2]['U'][0]
    warps.append((47, db[0], db[1], 48, ub[0], ub[1] - 1))
    warps.append((48, ub[0], ub[1], 47, db[0], db[1] + 1))
    for (sid, num), dst in SAND.items():
        for (x, y) in m[sid][2][num]:
            warps.append((sid, x, y) + dst)
    replace_section(MAPDIR + 'WarpList.csv', [','.join(str(v) for v in w) for w in warps])

    # ---- イベント ----
    for name, text in SCRIPTS.items():
        with open(STORY + name, 'wb') as f:
            f.write(text.replace('\n', '\r\n').encode('cp932'))
    ev, eid = [], 2000
    def add(sid, x, y, trig, cond, script, once, image='', off=''):
        nonlocal eid
        ev.append('%d,%d,%d,%d,%s,%s,%s,%d,%s%s' % (eid, sid, x, y, trig, cond, script, once, image, (',' + off) if off else ''))
        eid += 1
    for (x, y) in m[32][2]['S']:
        add(32, x, y, 'ACTION', '', STORY + 'desert_sign.txt', 0)
    add(46, 0, 0, 'AUTO', '', STORY + 'pyramid_enter.txt', 1)
    for sid, items in CHESTS.items():
        for n, ((x, y), (item, count, iname)) in enumerate(zip(m[sid][2]['i'], items)):
            path = STORY + 'desert_chest_%d_%d.txt' % (sid, n + 1)
            with open(path, 'wb') as f:
                f.write(chest_script(item, count, iname).replace('\n', '\r\n').encode('cp932'))
            add(sid, x, y, 'ACTION', '', path, 1, 'Data/Image/Event/chest.png')
    for (x, y) in m[47][2]['X']:
        add(47, x, y, 'ACTION', '!desert_door_open', STORY + 'pyramid_door.txt', 0, 'Data/Image/Event/stone_door.png')
    for (x, y) in m[48][2]['A']:
        add(48, x, y, 'ACTION', '!natsubi_done', STORY + 'pyramid_altar.txt', 0, 'Data/Image/Event/sun_altar.png')
    replace_section('Data/CSVData/Event.csv', ev)

    # ---- トレーナー ----
    spawn = []
    for sid, lst in TRAINERS.items():
        for (x, y), (tid, d, sight) in zip(m[sid][2]['T'], lst):
            move = {201: 'LOOK', 204: 'LOOK', 205: 'WANDER:2', 202: 'WANDER:2', 207: 'LOOK'}.get(tid, '')   # うごきかた
            spawn.append('%d,%d,%d,%d,%s,%d,%s' % (sid, x, y, tid, d, sight, move))
    replace_section('Data/CSVData/TrainerSpawn.csv', spawn)
    replace_section('Data/CSVData/Trainer.csv', [
        '%d,%s,Data/Image/Character/Npc/%s.png@3x4,%d,%s,%s,%s,%s,%s' % t for t in TRAINER_DATA])
    import trainer_parties; trainer_parties.apply(quiet=True)   # 手持ちは Tools/trainer_parties.py の 表に そろえる
    try:
        import make_npc_sprites as npc
        for key, style in NPC_STYLES.items():
            npc.sheet(style).save('Data/Image/Character/Npc/%s.png' % key)
    except Exception as e:                                # 絵が 作れなくても データは 作る
        print('NPC の 絵を 作れませんでした:', e)

    # ---- エンカウント・バトルの 背景・通れない チップ・動く チップ ----
    enc = []
    for sid, (rate, mons) in ENCOUNTERS.items():
        for mon, wgt, lo, hi in mons:
            enc.append('%d,%d,%d,%d,%d,%d,%d' % (sid, FLOOR, rate, mon, lo, hi, wgt))
    replace_section('Data/CSVData/EncounterList.csv', enc)
    replace_section('Data/CSVData/BattleBackground.csv',
                    ['%d,Data/Image/Battle/bg_ruins.png,%s,SAND' % (sid, STAGES[sid][3]) for sid in (46, 47, 48)])   # 遺跡の 背景・すなあらしの 演出
    blocked = [WALL + i for i in range(47)] + [BRAZIER, PILLAR] + \
              [PYRAMID[r][c] for r in range(5) for c in range(7) if PYRAMID[r][c] != PYRAMID_DOOR]
    replace_section(MAPDIR + 'BlockList.csv', ['-1,%d' % n for n in blocked])
    replace_section(MAPDIR + 'TileAnim.csv', ['LOOP,%d,10,120,121,122,123,124,125,126,127' % QUICKSAND])
    return built, warps

if __name__ == '__main__':
    main()
    print('ok')
