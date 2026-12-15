# -*- coding: utf-8 -*-
"""性別・タマゴ・石／なつき／こうかんの 進化・あずかりや と こうかんやさん を 作る

  python Tools/make_breed.py      （Game フォルダで 実行。なんど 実行しても おなじに なる）

つくる／書きかえる もの
  Data/CSVData/MonsterBreed.csv      … 図鑑番号,オスの割合,タマゴグループ,かえるまでの歩数,タマゴわざ
  Data/CSVData/MonsterEvolution.csv  … 下の EVOLVE に ある 進化だけ、石・なつき・こうかんに かえる
  Data/CSVData/Event.csv             … あずかりや・こうかんやさん・なつきを みてくれる 人（区切りの 中だけ）
  Data/Image/Monster/egg.png         … タマゴの 絵（なければ 作る）
  Data/Image/Battle/substitute_*.png … みがわりの 絵（なければ 作る）
"""
import math
import os
import random

CSV = 'Data/CSVData/'
EVENT = CSV + 'Event.csv'
MARK = '# ---- あずかりや・こうかんやさん（Tools/make_breed.py） ----'
NPC = 'Data/Image/Character/Npc/'

# 石・なつき・こうかんの 進化：進化まえ → (進化さき, レベル, 石のアイテムID, 条件)
#   もとの レベル進化に もどしたい ときは、ここから けして MonsterEvolution.csv の その行を 「番号,進化さき,レベル,0」に する
EVOLVE = {
    24: (25, 0, 42, ''),             # キラメクス → クリスタロス … たいようのいし
    77: (78, 0, 42, ''),             # ハナサク → サクラヒメ … たいようのいし
    44: (45, 0, 43, ''),             # ユメクイ → バクムーン … つきのいし
    46: (47, 0, 43, ''),             # ミラコン → キュウビーナ … つきのいし
    125: (126, 0, 17, ''),           # マガタマン → ヤサカニオン … めざめのいし
    11: (12, 0, 0, 'FRIEND:160'),    # マシュモフ → マシュネラ … なつき
    37: (38, 0, 0, 'FRIEND:160'),    # シャドネコ → ノワールキャット … なつき（「なかなか なつかない」）
    138: (139, 0, 0, 'FRIEND:160'),  # コマイヌン → シシコマ … なつき
    27: (28, 0, 0, 'TRADE'),         # ギアボルト → メガギアス … こうかん
    31: (32, 0, 0, 'TRADE'),         # ユウレイン → レイスロード … こうかん
    96: (97, 0, 0, 'TRADE'),         # カガミン → ミラージュ … こうかん
}

# タマゴグループ（はじめの すがたの 番号 → グループ）。進化しても おなじ。書いていない もの（伝説）は タマゴが できない
#   MIRROR（カガミン）は だれとでも タマゴが できる
GROUPS = {
    1: 'FAIRY', 4: 'BEAST', 7: 'WATER|DRAGON', 10: 'BEAST|FAIRY', 13: 'BIRD', 16: 'BEAST', 18: 'BEAST', 21: 'PLANT',
    23: 'BUG', 26: 'OBJECT', 29: 'GHOST', 31: 'GHOST', 33: 'BUG', 35: 'BEAST|BIRD', 37: 'BEAST', 39: 'BIRD|FAIRY',
    42: 'BEAST|HUMAN', 44: 'BEAST', 46: 'BEAST', 48: 'GHOST|OBJECT', 50: 'HUMAN', 52: 'FAIRY|OBJECT', 54: 'WATER|BIRD',
    57: 'HUMAN', 60: 'HUMAN', 62: 'BEAST|DRAGON', 64: 'DRAGON|BEAST', 67: 'OBJECT', 69: 'WATER|DRAGON', 71: 'WATER',
    73: 'WATER|BUG', 74: 'WATER|BEAST', 76: 'PLANT|FAIRY', 79: 'BEAST', 81: 'BEAST', 83: 'BIRD', 85: 'BEAST|DRAGON',
    87: 'BUG', 89: 'OBJECT|GHOST', 91: 'FAIRY|OBJECT', 93: 'OBJECT', 94: 'FAIRY', 96: 'MIRROR', 98: 'DRAGON', 99: 'BIRD',
    101: 'WATER|HUMAN', 103: 'HUMAN|BIRD', 104: 'BEAST', 106: 'BEAST', 107: 'OBJECT|HUMAN', 108: 'GHOST|OBJECT',
    109: 'FAIRY|GHOST', 111: 'OBJECT|GHOST', 113: 'DRAGON|OBJECT', 123: 'WATER', 125: 'OBJECT', 127: 'BUG', 129: 'OBJECT',
    130: 'WATER|OBJECT', 132: 'WATER', 133: 'BEAST|PLANT', 135: 'BUG', 138: 'BEAST', 140: 'HUMAN', 141: 'GHOST|HUMAN',
    143: 'WATER', 145: 'DRAGON|OBJECT', 146: 'WATER|GHOST',
}
# オスの わりあい（%。-1 は 性別なし）。書いていない ものは 50
MALE = {1: 50, 4: 87, 7: 87, 26: -1, 48: -1, 50: 75, 57: 75, 67: -1, 71: 25, 76: 0, 89: -1, 91: 25, 93: -1, 96: -1, 98: 75,
        103: 100, 107: 0, 109: 0, 111: -1, 113: -1, 123: 0, 125: -1, 127: 75, 129: -1, 140: 100, 145: -1}

# (イベントID, ステージID, X, Y, 台本欄, 画像)
EVENTS = [
    (9920, 112, 8, 5, '@daycare', 'elder.png@3x4'),         # カミシロタウンの 家：あずかりや
    (9921, 170, 10, 5, '@tradeevo', 'oneesan.png@3x4'),     # トモノタウンの 家：こうかんやさん
    (9922, 162, 10, 5, '@friendship', 'beauty.png@3x4'),    # サニーシティの 家：なつきを みてくれる おねえさん
]


def read_lines(path):
    return open(path, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n')


def write_lines(path, lines):
    while lines and lines[-1] == '':
        lines.pop()
    with open(path, 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))


def rows(name):
    return [l.split(',') for l in read_lines(CSV + name) if l and l[0].isdigit()]


def write_evolution():
    lines = read_lines(CSV + 'MonsterEvolution.csv')
    for i, l in enumerate(lines):
        c = l.split(',')
        if l.startswith('#図鑑番号'):
            lines[i] = '#図鑑番号,進化先図鑑番号,必要レベル,必要アイテムID,条件(FRIEND:なつき度 / TRADE=こうかん。なければ 空)'
        elif c[0].isdigit() and int(c[0]) in EVOLVE and int(c[1]) == EVOLVE[int(c[0])][0]:
            to, lv, item, cond = EVOLVE[int(c[0])]
            lines[i] = '%d,%d,%d,%d%s' % (int(c[0]), to, lv, item, ',' + cond if cond else '')
    write_lines(CSV + 'MonsterEvolution.csv', lines)


def write_breed():
    mons = {int(c[0]): c for c in rows('MonsterMaster.csv') if len(c) > 10 and c[1] and c[4] and c[8]}
    parent = {}
    for c in rows('MonsterEvolution.csv'):
        parent.setdefault(int(c[1]), int(c[0]))
    root = {}
    for m in mons:
        r = m
        while r in parent:
            r = parent[r]
        root[m] = r
    moves = {int(c[0]): c for c in rows('Move.csv') if c[1]}
    learn = {}
    for c in rows('MonsterLearnset.csv'):
        learn.setdefault(int(c[0]), set()).add(int(c[2]))
    family = {}
    for m in mons:
        family.setdefault(root[m], set()).update(learn.get(m, ()))

    out = ['#図鑑番号,オスの割合(% -1=性別なし),タマゴグループ(|でつなぐ。空=タマゴが できない),かえるまでの歩数,タマゴわざ(技IDを |でつなぐ)',
           '#  おなじ グループの オスと メスを あずかりやに あずけると タマゴが 見つかる。MIRROR は だれとでも できる',
           '#  タマゴわざ：親が おぼえていると、うまれた 子が さいしょから おぼえている。この ファイルは Tools/make_breed.py が 作る']
    for m in sorted(mons):
        r = root[m]
        groups = GROUPS.get(r, '')
        catch = int(mons[r][10] or 0)
        steps = 1280 if catch >= 190 else 2560 if catch >= 150 else 3840
        if 'DRAGON' in groups.split('|') and catch < 100:
            steps = 5120
        egg = []
        if groups and groups != 'MIRROR':
            # おなじ グループの ほかの モンスターが おぼえる、自分では おぼえない 技から えらぶ（むずかしすぎない いりょく）
            pool = set()
            for o in family:
                if o != r and set(GROUPS.get(o, '').split('|')) & set(groups.split('|')):
                    pool |= family[o]
            pool = [k for k in sorted(pool - family[r]) if k in moves and (int(moves[k][3]) == 0 or 60 <= int(moves[k][3]) <= 95)
                    and moves[k][7] != 'HEAL']
            random.Random(r * 3571).shuffle(pool)
            attack = [k for k in pool if int(moves[k][3]) > 0][:4]
            status = [k for k in pool if int(moves[k][3]) == 0][:2]
            egg = sorted(attack + status)
        male = MALE.get(r, 50) if groups else -1
        out.append('%d,%d,%s,%d,%s' % (m, male, groups, steps, '|'.join(str(k) for k in egg)))
    write_lines(CSV + 'MonsterBreed.csv', out)
    return len(mons)


def write_events():
    lines = read_lines(EVENT)
    if MARK in lines:
        cut = lines.index(MARK)
        rest = lines[cut + 1:]
        nxt = next((i for i, l in enumerate(rest) if l.startswith('# ---- ')), len(rest))
        lines = lines[:cut] + rest[nxt:]
    while lines and lines[-1] == '':
        lines.pop()
    lines.append(MARK)
    for eid, stage, x, y, script, image in EVENTS:
        lines.append('%d,%d,%d,%d,ACTION,,%s,0,%s' % (eid, stage, x, y, script, NPC + image))
    write_lines(EVENT, lines)


LINE = (16, 12, 20, 255)


def outline(im):
    """外がわに 1ドットの くろい ふちを つける"""
    w, h = im.size
    src = im.copy().load()
    px = im.load()
    for y in range(h):
        for x in range(w):
            if src[x, y][3] == 0 and any(0 <= x + dx < w and 0 <= y + dy < h and src[x + dx, y + dy][3] > 0
                                         for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                px[x, y] = LINE
    return im


def draw_egg():
    from PIL import Image
    im = Image.new('RGBA', (80, 80), (0, 0, 0, 0))
    px = im.load()
    cx, cy = 39.5, 47.0
    for y in range(80):
        for x in range(80):
            ry = 34.0 if y < cy else 25.0
            e = ((x - cx) / 23.0) ** 2 + ((y - cy) / ry) ** 2
            if e > 1:
                continue
            light = (x - cx) / 23.0 * 0.6 + (y - cy) / 30.0 * 0.8        # 右下ほど くらい
            c = (255, 250, 232) if light < -0.35 else (248, 236, 206) if light < 0.30 else (224, 202, 166) if light < 0.72 else (190, 164, 136)
            wave = 2.6 * math.sin((x - cx) / 23.0 * math.pi * 2.0)       # なみもようの おび
            if 36 <= y + wave < 42 or 56 <= y - wave < 60:
                c = (186, 166, 232) if light < 0.30 else (152, 130, 204) if light < 0.72 else (118, 98, 168)
            elif 46 <= y + wave * 0.5 < 52 and int(x - 16) % 12 < 5:       # おびの あいだの 玉かざり
                c = (246, 176, 190) if light < 0.30 else (220, 144, 164) if light < 0.72 else (180, 112, 136)
            px[x, y] = c + (255,)
    for x, y in ((29, 24), (30, 23), (31, 22), (28, 26), (29, 25), (30, 24), (27, 28), (28, 27)):
        px[x, y] = (255, 255, 255, 255)
    outline(im).save('Data/Image/Monster/egg.png')


def draw_substitute():
    """みがわり：まるい ぬのの にんぎょう（ボタンの 目・つぎはぎ）"""
    from PIL import Image
    im = Image.new('RGBA', (80, 80), (0, 0, 0, 0))
    px = im.load()
    cloth = ((244, 226, 190), (226, 200, 156), (196, 164, 122))

    def blob(cx, cy, rx, ry, cols):
        for y in range(80):
            for x in range(80):
                e = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2
                if e <= 1:
                    k = (x - cx) / rx * 0.55 + (y - cy) / ry * 0.75
                    px[x, y] = (cols[0] if k < -0.05 else cols[1] if k < 0.55 else cols[2]) + (255,)
                elif e <= 1.0 + 2.2 / min(rx, ry) and px[x, y][3]:
                    px[x, y] = (120, 92, 72, 255)          # かさなる ところの うちがわの 線
    blob(27, 72, 8, 6, cloth); blob(53, 72, 8, 6, cloth)               # 足
    blob(40, 59, 18, 14, cloth)                                        # からだ
    blob(19, 57, 6, 8, cloth); blob(61, 57, 6, 8, cloth)               # うで
    blob(24, 13, 6, 8, cloth); blob(56, 13, 6, 8, cloth)               # みみ
    blob(40, 31, 25, 20, cloth)                                        # あたま
    # つぎはぎ
    for y in range(18, 28):
        for x in range(49, 60):
            if px[x, y][3]:
                px[x, y] = ((226, 120, 130) if (x + y) % 5 else (246, 170, 170)) + (255,)
    for x in range(48, 61, 3):
        for y in (17, 28):
            if px[x, y][3]:
                px[x, y] = (110, 60, 70, 255)
    for y in range(17, 29, 3):
        for x in (48, 60):
            if px[x, y][3]:
                px[x, y] = (110, 60, 70, 255)
    # ボタンの 目（糸の ×）
    for ex in (30, 50):
        for y in range(80):
            for x in range(80):
                d = ((x - ex) ** 2 + (y - 34) ** 2) ** 0.5
                if d <= 4.6:
                    px[x, y] = (40, 34, 52, 255) if d > 3.6 else (84, 74, 112, 255)
        for k in (-1, 0, 1):
            px[ex + k, 34 + k] = px[ex + k, 34 - k] = (230, 224, 240, 255)
    # ぬいめの 口 と おなかの ぬいめ
    for x in range(35, 46):
        px[x, 43 + (0 if 37 <= x <= 43 else -1)] = (110, 70, 60, 255)
    for x in (37, 40, 43):
        px[x, 42] = px[x, 44] = (110, 70, 60, 255)
    for y in range(52, 69, 2):
        px[40, y] = (150, 112, 84, 255)
    for x, y in ((24, 43), (25, 43), (26, 43), (24, 44), (25, 44), (54, 43), (55, 43), (56, 43), (55, 44), (56, 44)):
        px[x, y] = (244, 160, 150, 255)
    outline(im)
    im.save('Data/Image/Battle/substitute_front.png')
    im.transpose(Image.FLIP_LEFT_RIGHT).save('Data/Image/Battle/substitute_back.png')


def main():
    write_evolution()
    n = write_breed()
    write_events()
    if not os.path.exists('Data/Image/Monster/egg.png'):
        draw_egg()
    if not os.path.exists('Data/Image/Battle/substitute_front.png'):
        draw_substitute()
    print('性別・タマゴ', n, 'ひき／石・なつき・こうかんの 進化', len(EVOLVE))


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
