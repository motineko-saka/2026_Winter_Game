# ストーリー（ムサホー団・ライバル セバス・まりあの せりふ）と アジト 2か所を 作る
#   python Tools/make_story.py      （Game フォルダで 実行。make_region_maps.py の さいごにも 自動で 呼ばれる）
#
#   支部（トモノタウンの あきや）… 81 支部 1F → 82 支部 B1F（ガサツ・とらわれの ハルカゼ）
#   本部（グランドシティの ビル）… 83 B1F やじるしの めいろ → 84 B2F シャッター・ズボラ・アキツキ → 85 B3F 総帥 ヴァンダル・ラセツ
#   台本は Tools/story_scripts.py、間取りは Tools/story_maps.py、チップは Tools/chips_hideout.py
#   ストーリーの すすみかた（フラグ）は ストーリー設定.md（Game フォルダの 1つ上）に まとめてある
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import story_maps as SM
import story_scripts as SS
import chips_hideout

MAPDIR = 'Data/Map/Mapcsv/'
STORY = 'Data/Story/'
NPC = 'Data/Image/Character/Npc/'
EVENT_IMG = 'Data/Image/Event/'
MARK = '# ---- ストーリー・ムサホー団の アジト（Tools/make_story.py） ----'
SHEET = 'Data/Image/Map/mapchip_musaho.png'
SHEET_ROWS = 156

# ---------- チップ ----------
VOID, MAT = 50, 59
STAIR_UP_TOP, STAIR_UP, STAIR_DN_TOP, STAIR_DN = 9, 19, 169, 179
FLOOR, HAZARD, WALL, BANNER, GRAFFITI, CRATE, DRUM, TRASH, EMBLEM, CONSOLE, CARPET, THRONE, SHUTTER, MONITOR, LOCKER, CAGE = range(1540, 1556)
ARROW = {'^': 1460, 'v': 1461, '<': 1462, '>': 1463, 'o': 1464}     # パレスの 風の 矢印（FloorGimmick.csv に もう ある）
LEGEND = {'#': (VOID, -1), 'W': (WALL, -1), 'B': (BANNER, -1), 'G': (GRAFFITI, -1), 'V': (MONITOR, -1),
          '.': (FLOOR, -1), 'h': (HAZARD, -1), 'E': (EMBLEM, -1), 'p': (CARPET, -1),
          'c': (FLOOR, CRATE), 'd': (FLOOR, DRUM), 't': (FLOOR, TRASH), 'L': (FLOOR, LOCKER), 'k': (FLOOR, CONSOLE),
          'X': (CARPET, THRONE), 'S': (SHUTTER, -1), 'M': (MAT, -1), 'U': (FLOOR, STAIR_UP), 'D': (FLOOR, STAIR_DN),
          'T': (FLOOR, -1), 'i': (FLOOR, -1), 'Q': (FLOOR, CAGE), 'P': (FLOOR, -1), 'K': (FLOOR, -1), 'n': (FLOOR, -1)}
LEGEND.update({ch: (n, -1) for ch, n in ARROW.items()})

# ステージ: (間取り, ファイル名, 地名)
STAGES = {
    81: (SM.BRANCH_1F, 'musaho_branch_1f', 'ムサホー団 トモノ支部'),
    82: (SM.BRANCH_B1, 'musaho_branch_b1f', 'ムサホー団 トモノ支部 B1F'),
    83: (SM.HQ_B1, 'musaho_hq_b1f', 'ムサホー団 本部 B1F'),
    84: (SM.HQ_B2, 'musaho_hq_b2f', 'ムサホー団 本部 B2F'),
    85: (SM.HQ_B3, 'musaho_hq_b3f', 'ムサホー団 本部 B3F'),
}

# ---------- 入り口（いまの 町の 入れない 家・ビルの 扉を つかう） ----------
TOMONO, TOMONO_DOOR = 19, (42, 18)                 # トモノタウンの いちばん ひがしの 家
GRAND, GRAND_DOORS = 16, [(33, 36), (34, 36)]      # グランドシティ みなみの ビル


def build(plan):
    h, w = len(plan), len(plan[0])
    assert all(len(r) == w for r in plan), [len(r) for r in plan]
    g = [[VOID] * w for _ in range(h)]
    o = [[-1] * w for _ in range(h)]
    marks = {}
    for y, row in enumerate(plan):
        for x, ch in enumerate(row):
            g[y][x], o[y][x] = LEGEND[ch]
            marks.setdefault(ch, []).append((x, y))
            if ch == 'U':
                o[y - 1][x] = STAIR_UP_TOP
            if ch == 'D':
                o[y - 1][x] = STAIR_DN_TOP
    return g, o, marks


# ---------- トレーナー ----------
#   (ID, なまえ, 絵, 賞金の 倍率, はじめ, まけ, 再戦, ことわり)   手持ちは Tools/trainer_parties.py
GRUNT_M, GRUNT_F = 'musaho_m', 'musaho_f'
G_AGAIN, G_NO = 'もう いっかい やるか？　ルールなんて ないからな！', 'ちっ　つまんねえの'
TRAINERS = [
    (801, 'ムサホー団の したっぱ', GRUNT_M, 40, 'マナーなんか くそくらえだ！', 'ぐぬぬ……　おぼえてろよ！', G_AGAIN, G_NO),
    (811, 'しつじみならい セバス', 'sebas', 60, 'しつれい いたします！', 'お、おみごと です……！', 'もう いちど てあわせ ねがえますか？', 'かしこまりました'),
    (812, 'しつじみならい セバス', 'sebas', 60, 'しつれい いたします！', 'お、おみごと です……！', 'もう いちど てあわせ ねがえますか？', 'かしこまりました'),
    (813, 'しつじみならい セバス', 'sebas', 60, 'しつれい いたします！', 'お、おみごと です……！', 'もう いちど てあわせ ねがえますか？', 'かしこまりました'),
    (814, 'しつじみならい セバス', 'sebas', 60, 'しゅぎょうの せいか おみせします！', 'まいりました……', 'もう いちど てあわせ ねがえますか？', 'かしこまりました'),
    (815, 'しつじみならい セバス', 'sebas', 60, 'しゅぎょうの せいか おみせします！', 'まいりました……', 'もう いちど てあわせ ねがえますか？', 'かしこまりました'),
    (816, 'しつじみならい セバス', 'sebas', 60, 'しゅぎょうの せいか おみせします！', 'まいりました……', 'もう いちど てあわせ ねがえますか？', 'かしこまりました'),
    (817, 'しつじみならい セバス', 'sebas', 60, 'ぜんりょくで まいります！', 'おみごと です……！', 'もう いちど てあわせ ねがえますか？', 'かしこまりました'),
    (818, 'しつじみならい セバス', 'sebas', 60, 'ぜんりょくで まいります！', 'おみごと です……！', 'もう いちど てあわせ ねがえますか？', 'かしこまりました'),
    (819, 'しつじみならい セバス', 'sebas', 60, 'ぜんりょくで まいります！', 'おみごと です……！', 'もう いちど てあわせ ねがえますか？', 'かしこまりました'),
    (821, 'ムサホー団 幹部 ガサツ', 'gasatsu', 80, 'ガハハ！　ひねりつぶして やる！', 'ぐおお……！', 'ガハハ！　もう いっちょ やるか！', 'ちっ'),
    (831, 'ムサホー団の したっぱ', GRUNT_M, 40, 'ここは とおさねえ！', 'ひいい……！', G_AGAIN, G_NO),
    (832, 'ムサホー団の したっぱ', GRUNT_F, 40, 'あきやに ようこそ～！　なんちゃって！', 'ガムが のびちゃった……', G_AGAIN, G_NO),
    (833, 'ムサホー団の したっぱ', GRUNT_M, 40, 'ろうかは はしるもん だぜ！', 'ころんだ……', G_AGAIN, G_NO),
    (834, 'ムサホー団の したっぱ', GRUNT_F, 40, 'くつの まま あがって なにが わるいの！', 'くつ ぬげば よかった……', G_AGAIN, G_NO),
    (835, 'ムサホー団の したっぱ', GRUNT_M, 40, 'ドアは けって あけるもんだ！', 'あしが いたい……', G_AGAIN, G_NO),
    (837, 'ムサホー団の したっぱ', GRUNT_F, 40, 'よるでも おおごえで うたうわよ～！', 'のどが かれた……', G_AGAIN, G_NO),
    (838, 'ムサホー団の したっぱ', GRUNT_M, 40, 'おやつは しょくじの まえに たべる！', 'ごはんが はいらねえ……', G_AGAIN, G_NO),
    (839, 'ムサホー団の したっぱ', GRUNT_M, 40, 'ガサツさまの ところへは いかせねえ！', 'ガサツさま すんません……', G_AGAIN, G_NO),
    (836, 'ムサホー団 幹部 ガサツ', 'gasatsu', 80, 'ガハハ！　ここが おまえの はかばだ！', 'ぐおおお……！', 'ガハハ！　もう いっちょ やるか！', 'ちっ'),
    (841, 'ムサホー団 幹部 ズボラ', 'zubora', 80, 'ふぁ～……めんどいけど やる～……', 'ん～……まけちゃった～', 'また やるの～？　めんどい～……けど いいよ～', 'よかった～　ねる～'),
    (851, 'ムサホー団の したっぱ', GRUNT_M, 40, 'なつの けものは あつすぎて ちかよれねえ！　かわりに おまえで うさばらしだ！', 'あついし まけるし……', G_AGAIN, G_NO),
    (852, 'ムサホー団の したっぱ', GRUNT_F, 40, 'ふゆの けもの つかまえる まえに こごえそう……！', 'はっくしょん！', G_AGAIN, G_NO),
    (861, 'ムサホー団の したっぱ', GRUNT_M, 40, 'やじるしで まよったか？　おれもだ！', 'でぐち どこだっけ……', G_AGAIN, G_NO),
    (862, 'ムサホー団の したっぱ', GRUNT_F, 40, 'エレベーターは かけこみ じょうしゃ よ！', 'ドアに はさまった……', G_AGAIN, G_NO),
    (863, 'ムサホー団の したっぱ', GRUNT_M, 40, 'でんしゃでは おおごえで でんわ するぜ！', 'まわりの めが いたい……', G_AGAIN, G_NO),
    (864, 'ムサホー団の したっぱ', GRUNT_F, 40, 'としょかんでは おかしを たべるの！', 'ページが べたべたに……', G_AGAIN, G_NO),
    (865, 'ムサホー団の したっぱ', GRUNT_M, 40, 'かりた ものは かえさない しゅぎ だ！', 'かえします……', G_AGAIN, G_NO),
    (866, 'ムサホー団の したっぱ', GRUNT_F, 40, 'へんじは いつも「べつに」よ！', 'ご、ごめんなさい……', G_AGAIN, G_NO),
    (871, 'ムサホー団の したっぱ', GRUNT_M, 40, 'ズボラさまは おひるね ちゅうだ！　しずかに しろ！……って おれが うるさいか', 'しーっ……', G_AGAIN, G_NO),
    (867, 'ムサホー団 幹部 ズボラ', 'zubora', 80, 'ちょっとだけ ほんき～', 'まけた～……', 'また やるの～？', 'おやすみ～'),
    (868, 'ムサホー団 幹部 ガサツ', 'gasatsu', 80, 'こぶしで かたって やるぜ！', 'まけた……', 'もう いっぽん だ！', 'おう'),
    (869, 'ムサホー団 総帥 ヴァンダル', 'vandal', 120, 'しめしてみよ　きみの 品格を！', '……ばかな', 'もういちど てあわせ ねがえるか', 'そうか'),
]

# アジトの なかの トレーナー（間取りの T の じゅん）：(ID, 向き, 視線, うごき)
FIELD_TRAINERS = {
    81: [(832, 'RIGHT', 3, 'LOOK'), (833, 'LEFT', 3, ''), (834, 'LEFT', 3, '')],
    82: [(835, 'LEFT', 4, 'LOOK'), (837, 'RIGHT', 3, ''), (838, 'LEFT', 3, 'LOOK'), (839, 'UP', 3, '')],
    83: [(861, 'RIGHT', 3, 'LOOK'), (862, 'LEFT', 3, ''), (863, 'RIGHT', 3, ''), (864, 'LEFT', 3, 'LOOK')],
    84: [(865, 'DOWN', 3, ''), (866, 'RIGHT', 3, 'LOOK'), (871, 'LEFT', 3, '')],
}
# アジトの そとの したっぱ（ピラミッドの おく・こおりの どうくつの おく）
OUTER_TRAINERS = [(48, 9, 9, 851, 'LEFT', 2, ''), (58, 12, 10, 852, 'LEFT', 2, '')]

NPC_STYLES = {
    'musaho_m': dict(hair='spiky', hair_c=(60, 50, 70), cap=True, accent2=(210, 40, 56), top_c=(36, 34, 44), outfit='jacket',
                     lower='pants', lower_c=(50, 48, 60), shoe=(200, 44, 56), blush=False),
    'musaho_f': dict(female=True, hair='pony', hair_c=(150, 70, 170), cap=True, accent2=(210, 40, 56), top_c=(36, 34, 44),
                     outfit='jacket', lower='shorts', lower_c=(50, 48, 60), shoe=(200, 44, 56)),
    'gasatsu': dict(hair='spiky', hair_c=(200, 90, 40), headband=True, accent2=(210, 40, 56), mustache=True, top_c=(36, 34, 44),
                    outfit='vest', vest_c=(190, 40, 52), lower='pants', lower_c=(50, 48, 60), shoe=(30, 30, 36), blush=False),
    'zubora': dict(female=True, hair='long', hair_c=(196, 170, 226), glasses=True, top_c=(70, 56, 90), outfit='cardigan',
                   inner=(210, 40, 56), lower='long', lower_c=(70, 56, 90), shoe=(240, 160, 190), smile=True),
    'vandal': dict(hair='tousled', hair_c=(214, 214, 224), eye=(190, 30, 40), top_c=(30, 26, 38), outfit='noble',
                   accent=(230, 190, 70), accent2=(210, 40, 56), cape=(130, 20, 36), lower='long', lower_c=(30, 26, 38),
                   shoe=(20, 20, 26), cane=True, blush=False),
    'sebas': dict(child=True, hair='short', hair_c=(44, 40, 52), top_c=(36, 36, 48), outfit='suit', accent2=(250, 250, 250),
                  lower='pants', lower_c=(36, 36, 48), shoe=(24, 24, 30), smile=True),
}


def img(name):
    return NPC + name + '.png@3x4'


# ---------- 書き出しの 道具 ----------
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


def write_csv(path, rows):
    with open(path, 'wb') as f:
        f.write('\r\n'.join(','.join(str(v) for v in r) for r in rows).encode('cp932') + b'\r\n')


def write_story(name, text):
    with open(STORY + name, 'wb') as f:
        f.write(text.replace('\r\n', '\n').replace('\n', '\r\n').encode('cp932'))


def main():
    import trainer_parties
    built = {sid: build(plan) for sid, (plan, _, _) in STAGES.items()}
    for sid, (g, o, _) in built.items():
        key = STAGES[sid][1]
        write_csv(MAPDIR + '%02d_%s.csv' % (sid, key), g)
        write_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, key), o)
    mk = {sid: m for sid, (_, _, m) in built.items()}

    # ---- StageList（アジトだけ 専用の チップ画像） ----
    replace_section(MAPDIR + 'StageList.csv', [
        '%d,%s%02d_%s.csv,%s%02d_%s_obj.csv,%s,64,64,10,%d,%s' % (sid, MAPDIR, sid, k, MAPDIR, sid, k, SHEET, SHEET_ROWS, name)
        for sid, (_, k, name) in sorted(STAGES.items())])

    # ---- WarpList ----
    W = []
    m81, m82, m83, m84, m85 = (mk[s] for s in (81, 82, 83, 84, 85))
    (mx, my), = m81['M']
    W += [(TOMONO, TOMONO_DOOR[0], TOMONO_DOOR[1], 81, mx, my - 1), (81, mx, my, TOMONO, TOMONO_DOOR[0], TOMONO_DOOR[1] + 1)]
    (dx, dy), (ux, uy) = m81['D'][0], m82['U'][0]
    W += [(81, dx, dy, 82, ux + 1, uy), (82, ux, uy, 81, dx + 1, dy)]
    for (gx, gy), (mx, my) in zip(GRAND_DOORS, sorted(m83['M'])):
        W += [(GRAND, gx, gy, 83, mx, my - 1), (83, mx, my, GRAND, gx, gy + 1)]
    (dx, dy), (ux, uy) = m83['D'][0], m84['U'][0]
    W += [(83, dx, dy, 84, ux + 1, uy), (84, ux, uy, 83, dx + 1, dy)]
    (dx, dy), (ux, uy) = m84['D'][0], m85['U'][0]
    W += [(84, dx, dy, 85, ux + 1, uy), (85, ux, uy, 84, dx - 1, dy)]
    replace_section(MAPDIR + 'WarpList.csv', [','.join(str(v) for v in w) for w in W])

    # ---- BlockList（アジトの チップ。1540 から あとは この シートにしか ない） ----
    replace_section(MAPDIR + 'BlockList.csv', ['-1,%d' % n for n in chips_hideout.BLOCKED])

    # ---- FlagTile（シャッターは フラグが たつと ゆかに なる） ----
    ft = []
    for x, y in m82['S']:
        ft.append('82,%d,%d,musaho_shutter_1,%d,-2' % (x, y, FLOOR))
    for x, y in m84['S']:
        flag = 'hq_shutter_a' if y == 7 else 'hq_shutter_b'      # みなみの シャッター（7行め）／ ひがしの シャッター
        ft.append('84,%d,%d,%s,%d,-2' % (x, y, flag, FLOOR))
    replace_section(MAPDIR + 'FlagTile.csv', ft)

    # ---- BattleBackground ----
    replace_section('Data/CSVData/BattleBackground.csv',
                    ['%d,Data/Image/Battle/bg_hideout.png,%s,' % (sid, name) for sid, (_, _, name) in sorted(STAGES.items())])

    # ---- 台本 ----
    for name, text in SS.SCRIPTS.items():
        write_story(name, text)

    # ---- イベント ----
    ev = []
    eid = [8000]

    def add(sid, x, y, trig, cond, script, once=0, image='', offset=None):
        eid[0] += 1
        row = '%d,%d,%d,%d,%s,%s,%s,%d,%s' % (eid[0], sid, x, y, trig, cond, script, once, image)
        if offset is not None:
            row += ',%d' % offset
        ev.append(row)

    S = STORY
    # 1. グランドシティ（町に 入ったとき）
    add(GRAND, 0, 0, 'AUTO', 'got_starter&!st_b1', S + 'st_b1_grand.txt', 1)
    # 2. 3ばんどうろ：セバス 1
    add(30, 0, 0, 'AUTO', 'rosario>=1&!st_rival1', S + 'st_rival1.txt', 1)
    # 3. カミシロタウン：ひめいが きこえる（黒宝が うばわれる 話は 聖堂の 中＝ステージ 91。Tools/make_kokuhou.py）
    add(3, 0, 0, 'AUTO', 'st_b1&rosario>=1&!st_b3', S + 'st_b3_call.txt', 1)
    # 4. トモノタウンの あきや（支部）
    add(TOMONO, TOMONO_DOOR[0], TOMONO_DOOR[1] + 1, 'ACTION', '!st_branch_open', S + 'st_branch_gate.txt', 0, img(GRUNT_M))
    (nx, ny), = m81['n']
    add(81, nx, ny, 'ACTION', '', S + 'branch_note.txt', 0, EVENT_IMG + 'musaho_note.png')
    (kx, ky), = m82['k']
    add(82, kx, ky, 'ACTION', '', S + 'branch_switch.txt')
    (px, py), = m82['P']
    add(82, px, py, 'ACTION', '!st_b4', S + 'st_branch_boss.txt', 0, img('gasatsu'))
    (qx, qy), = m82['Q']
    add(82, qx, qy, 'ACTION', '!st_b4', S + 'branch_cage_locked.txt', 0, EVENT_IMG + 'cage_spring.png')
    add(82, qx, qy, 'ACTION', 'st_b4&!harukaze_done', S + 'st_harukaze.txt', 0, EVENT_IMG + 'cage_spring.png')
    # 5. 11ばんどうろ：セバス 2
    add(TOMONO, 0, 0, 'AUTO', 'st_b4&!got_surf_scroll', S + 'surf_scroll_late.txt', 1)   # なみのりのまきもの（ふるい セーブ）
    add(38, 0, 0, 'AUTO', 'st_b4&rosario>=4&!st_rival2', S + 'st_rival2.txt', 1)
    # 6. セトカシティ：ズボラ
    add(23, 21, 26, 'TOUCH', 'st_b4&rosario>=5&!st_b7', S + 'st_b7_setoka.txt', 0)
    # 7. グランドシティの ビル（本部）
    for (gx, gy), who in zip(GRAND_DOORS, (GRUNT_M, GRUNT_F)):
        add(GRAND, gx, gy + 1, 'ACTION', '!st_hq_open', S + 'st_hq_gate.txt', 0, img(who))
    (nx, ny), = m83['n']
    add(83, nx, ny, 'ACTION', '', S + 'hq_note1.txt', 0, EVENT_IMG + 'musaho_note.png')
    ka, kb = sorted(m84['k'])                                  # 左上の へや（A）／ した の ろうか（B）
    add(84, ka[0], ka[1], 'ACTION', '', S + 'hq_switch_a.txt')
    add(84, kb[0], kb[1], 'ACTION', '', S + 'hq_switch_b.txt')
    (nx, ny), = m84['n']
    add(84, nx, ny, 'ACTION', '', S + 'hq_note2.txt', 0, EVENT_IMG + 'musaho_note.png')
    (px, py), = m84['P']
    add(84, px, py, 'ACTION', '!st_hq_zubora', S + 'st_hq_zubora.txt', 0, img('zubora'))
    (qx, qy), = m84['Q']
    add(84, qx, qy, 'ACTION', '!st_hq_zubora', S + 'hq_cage_locked.txt', 0, EVENT_IMG + 'cage_autumn.png')
    add(84, qx, qy, 'ACTION', 'st_hq_zubora&!akitsuki_done', S + 'st_akitsuki.txt', 0, EVENT_IMG + 'cage_autumn.png')
    gas, vdl = sorted(m85['P'], key=lambda p: -p[1])           # したの P＝ガサツ ／ 上の P＝ヴァンダル
    add(85, gas[0], gas[1], 'ACTION', '!st_hq_gasatsu', S + 'st_hq_gasatsu.txt', 0, img('gasatsu'))
    add(85, vdl[0], vdl[1], 'ACTION', '!st_hq_clear', S + 'st_hq_boss.txt', 0, img('vandal'))
    (kx, ky), = m85['K']
    add(85, kx, ky, 'ACTION', '!st_hq_clear', S + 'hq_kokuhou.txt', 0, EVENT_IMG + 'kokuhou.png')
    # 8. 黒宝の聖堂（ステージ 91。さいだんに おさめる 話は Tools/make_kokuhou.py）
    add(91, 0, 0, 'AUTO', 'st_hq_clear&!st_b9', S + 'st_b9_return.txt', 1)
    # 9. せきしょの町：大宮殿の 門（ムサホー団を たおすまで しまっている）・セバス 3
    for x in (17, 18, 19):
        add(24, x, 2, 'ACTION', 'grand_palace_open&!st_hq_clear', S + 'grand_gate_lock.txt', 0, img('grand_guard'))
    add(24, 0, 0, 'AUTO', 'st_hq_clear&grand_palace_open&!st_rival3', S + 'st_rival3.txt', 0)
    # どうぐ
    items = {81: [(2, 'せんねんやくそう')], 82: [(2, 'いのちのめぶき')],
             83: [(3, 'こうぎょくの宝珠'), (1, 'よみがえりのはな')], 84: [(1, 'りゅうのしずく'), (3, 'せんねんやくそう')]}
    item_ids = {'せんねんやくそう': 3, 'いのちのめぶき': 9, 'こうぎょくの宝珠': 14, 'よみがえりのはな': 10, 'りゅうのしずく': 4}
    for sid, lst in sorted(items.items()):
        pts = sorted(mk[sid]['i'], key=lambda p: (p[1], p[0]))
        assert len(pts) == len(lst), (sid, pts)
        for n, ((x, y), (cnt, nm)) in enumerate(zip(pts, lst)):
            path = 'story_item_%d_%d.txt' % (sid, n + 1)
            write_story(path, SS.item_script(item_ids[nm], cnt, nm))
            add(sid, x, y, 'ACTION', '', S + path, 1, EVENT_IMG + 'item_ball.png')
    replace_section('Data/CSVData/Event.csv', ev)
    write_objectives()

    # ---- トレーナー ----
    spawn = []
    for sid, lst in sorted(FIELD_TRAINERS.items()):
        pts = sorted(mk[sid]['T'], key=lambda p: (p[1], p[0]))
        assert len(pts) == len(lst), (sid, pts, lst)
        for (x, y), (tid, d, sight, move) in zip(pts, lst):
            spawn.append('%d,%d,%d,%d,%s,%d,%s,!st_hq_clear' % (sid, x, y, tid, d, sight, move))       # 解散したら いなくなる
    for sid, x, y, tid, d, sight, move in OUTER_TRAINERS:
        spawn.append('%d,%d,%d,%d,%s,%d,%s,!st_hq_clear' % (sid, x, y, tid, d, sight, move))
    replace_section('Data/CSVData/TrainerSpawn.csv', spawn)
    rows = []
    for tid, name, pic, mult, intro, lose, again, no in TRAINERS:
        party = trainer_parties.PARTIES[tid]
        rows.append('%d,%s,%s,%d,%s,%s,%s,%s,%s' % (tid, name, img(pic), mult * max(l for _, l in party), intro, lose,
                                                   '|'.join('%d:%d' % p for p in party), again, no))
    replace_section('Data/CSVData/Trainer.csv', rows)
    trainer_parties.apply(quiet=True)

    # ---- 絵 ----
    chips_hideout.build_sheet('Data/Image/Map/mapchip1.png', SHEET, SHEET_ROWS)
    for name, im in chips_hideout.event_images().items():
        im.save(EVENT_IMG + name + '.png')
    try:
        import make_npc_sprites as npc
        for k, style in NPC_STYLES.items():
            npc.sheet(style).save(NPC + '%s.png' % k)
    except Exception as e:
        print('NPC の 絵を 作れませんでした:', e)
    make_battle_bg()
    return built


def make_battle_bg():
    """アジトの バトル背景（ほかの 背景と おなじ 320×180 を 4ばいに）"""
    from PIL import Image, ImageDraw
    W, H = 320, 180
    im = Image.new('RGB', (W, H))
    d = ImageDraw.Draw(im)
    wall_bottom = 66
    for y in range(wall_bottom):
        for x in range(W):
            k = 0.9 + 0.1 * (((x // 4) + (y // 4)) % 2)
            im.putpixel((x, y), tuple(int(c * k) for c in (64, 66, 82)))
    for x in range(0, W, 40):
        d.rectangle([x, 0, x + 1, wall_bottom], fill=(44, 46, 58))
        for y in (8, 50):
            d.point((x + 6, y), fill=(140, 142, 160)); d.point((x + 33, y), fill=(140, 142, 160))
    d.rectangle([0, wall_bottom - 8, W, wall_bottom], fill=(120, 30, 44))
    for bx in (60, 160, 260):                                    # だんの はた
        d.rectangle([bx - 14, 4, bx + 14, 46], fill=(28, 24, 34))
        d.polygon([(bx - 14, 46), (bx, 54), (bx + 14, 46)], fill=(28, 24, 34))
        d.rectangle([bx - 14, 4, bx + 14, 6], fill=(214, 180, 70))
        chips_hideout.emblem(d, bx, 24, 10)
    for y in range(wall_bottom, H):                              # ゆか
        t = (y - wall_bottom) / (H - wall_bottom)
        for x in range(W):
            c = tuple(int(a + (b - a) * t) for a, b in zip((70, 72, 86), (52, 54, 66)))
            if (x + (y // 6) * 7) % 48 == 0 or (y - wall_bottom) % 14 == 0:
                c = (40, 42, 52)
            im.putpixel((x, y), c)
    for x in range(0, W, 12):                                    # しましま
        d.polygon([(x, wall_bottom + 2), (x + 6, wall_bottom + 2), (x + 2, wall_bottom + 8), (x - 4, wall_bottom + 8)], fill=(236, 196, 40))

    def plat(cx, cy, rx, ry):
        d.ellipse([cx - rx - 1, cy - ry + 2, cx + rx + 1, cy + ry + 4], fill=(30, 26, 34))
        d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=(80, 30, 44))
        d.ellipse([cx - rx + 4, cy - ry + 2, cx + rx - 4, cy + ry - 2], outline=(206, 40, 56))
        d.ellipse([cx - rx + 10, cy - ry + 4, cx + rx - 10, cy + ry - 4], fill=(96, 40, 56))
    plat(240, 77, 54, 10)
    plat(85, 128, 72, 14)
    im.resize((W * 4, H * 4), Image.NEAREST).save('Data/Image/Battle/bg_hideout.png')


# ---- つぎの もくてき（メニューに 出す。上から しらべて、さいしょに 条件が あう 行を 出す） ----
#   {rosario} は ロザリオの 数に、{player} は プレイヤーの 名前に かわる
OBJECTIVES = [
    ('trainer_105_won&!nanairodori_done', '1すいどうの きたひがしの しまに ふしぎな にじが でている らしい。なみのりで いってみよう'),
    ('trainer_105_won&!orochimaru_done', 'イワネの どうくつ B1Fに あやしい ぬまが あらわれた らしい。しらべてみよう'),
    ('trainer_105_won&!hinokagura_done', '15ばんどうろの ひろばで だれも いないのに かがりびが もえている らしい。みにいこう'),
    ('trainer_105_won&!wadatsumina_done', '2すいどうの しまに うたう かいがらが ながれついた らしい。なみのりで いってみよう'),
    ('trainer_105_won&!mikazuchio_done', '12ばんどうろの いけの そばに かみなりの つるぎが ささっている らしい。しらべてみよう'),
    ('trainer_105_won&!furasupa_done', '4ばんどうろの のはらに ゆげの たつ おさらが おいてある らしい。みにいこう'),
    ('trainer_105_won&!zucchi_done', '14ばんどうろの ひろばで ひとりでに うごく かなづちを みた ひとが いる らしい。しらべてみよう'),
    ('trainer_105_won&!amaterios_done', 'チャンピオンロード 2Fの きたひがしの おくに ひかりの もれる いわの とびらが あらわれた らしい'),
    ('trainer_105_won&!trainer_115_won', '大宮殿の 四柱と 統率者が「ほんき」の チームで まっている。はなしかけて いどんでみよう'),
    ('trainer_105_won', 'リュウシ地方を じゆうに たびしよう！　ずかんを うめるのも おすすめ ですわ'),
    ('st_rival3', 'せきしょの町の おくの 大宮殿で、守護者の四柱と グランドマスターに いどもう'),
    ('st_hq_clear&st_b9&grand_palace_open', 'せきしょの町へ むかおう。大宮殿の 門が ひらいている'),
    ('st_hq_clear&!st_b9', '黒宝を カミシロタウンの 黒宝の聖堂へ かえしに いこう'),
    ('st_hq_clear', '宮殿を めぐって ロザリオを 8つ あつめよう（いま {rosario}こ）'),
    ('st_hq_vandal', '本部 B3Fの 黒宝を しらべて、めざめた ラセツと むきあおう'),
    ('st_hq_gasatsu', '本部 B3Fの おく、玉座の ヴァンダルを たおそう'),
    ('st_hq_zubora', '本部 B2Fの 下りかいだんから B3Fへ すすもう'),
    ('hq_shutter_a&hq_shutter_b', '本部 B2Fの おくで ズボラを たおそう'),
    ('st_hq_open', 'ムサホー団 本部の おくへ すすもう（B2Fは そうさばんで シャッターを あける）'),
    ('st_b7&rosario>=7', 'グランドシティ みなみの ビル（ムサホー団 本部）に カードキーで のりこもう'),
    ('st_b7', '宮殿を めぐって ロザリオを 7つ にしよう。そろったら 本部へ（いま {rosario}こ）'),
    ('st_b4&rosario>=5', 'セトカシティの ラーメン屋で 幹部ズボラを さがそう'),
    ('st_b4', '宮殿を めぐって ロザリオを 5つ にしよう。そろったら セトカシティへ（いま {rosario}こ）'),
    ('st_branch_open&musaho_shutter_1', 'トモノ支部 B1Fの おくで ガサツを たおそう'),
    ('st_branch_open', 'トモノ支部の B1Fへ。そうさばんで シャッターを あけよう'),
    ('st_b3&rosario>=2', 'トモノタウンの いちばん ひがしの 家（ムサホー団の 支部）に のりこもう'),
    ('st_b3', 'ガサツは トモノタウンへ にげた。ロザリオを 2つ にして おいかけよう（いま {rosario}こ）'),
    ('st_b1&rosario>=1', 'カミシロタウンの 黒宝の聖堂が あぶない！ カミシロタウンへ いそごう'),
    ('st_b1', '宮殿の しれんに いどんで、さいしょの ロザリオを てにいれよう'),
    ('lab_battle_done', 'たびに でよう！　まずは 宮殿の ある グランドシティを めざそう'),
    ('got_starter', 'けんきゅうじょで はかせと はなそう'),
    ('talked_mom', 'けんきゅうじょで はかせから モンスターを もらおう'),
    ('', '1かいに おりて、おかあさんに あいさつしよう'),
]


def write_objectives():
    lines = ['#条件,つぎの もくてき（上から しらべて、さいしょに 条件が あう 行を メニューに 出す）',
             '#  条件は Event.csv と おなじ（& で つなぐ・!で ぎゃく・rosario>=N）。空なら いつでも',
             '#  {rosario} は ロザリオの 数、{player} は プレイヤーの 名前に かわる',
             '#  Tools/make_story.py の OBJECTIVES から 作っています']
    lines += ['%s,%s' % (c, s) for c, s in OBJECTIVES]
    with open('Data/CSVData/Objective.csv', 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
    print('ok')
