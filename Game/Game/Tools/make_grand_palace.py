# -*- coding: utf-8 -*-
"""大宮殿（グランド・パレス）：大広間（ステージ5）と、四柱・統率者の 部屋（86〜90）を 作る

  python Tools/make_grand_palace.py      … なんど 動かしても おなじ（make_region_maps.py の さいごでも よばれる）

  大広間 → ほのおの間（ホムラ）→ みずの間（ミナモ）→ かぜの間（ハヤテ）→ ゆめの間（ユメノ）→ 統率者の間
    ・へやの まんなかに たっている 人に 話しかけると 戦闘（見つかって 始まる ことは ない）
    ・かつと おくの とびらが ひらいて（FlagTile.csv）、つぎの 間へ すすめる。まけると ぜんぶ しまる
  チップの 絵は chips_grand.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chips_grand as C  # noqa: E402

MAPDIR = 'Data/Map/Mapcsv/'
STORY = 'Data/Story/'
NPC = 'Data/Image/Character/Npc/'
SHEET = 'Data/Image/Map/mapchip_grand.png'
MARK = '# ---- 大宮殿の 間（Tools/make_grand_palace.py） ----'
HALL = 5
VOID, MAT = 50, 59

# ステージ, ファイル名, 地名, チップの いろ（C.THEMES の 番号）, トレーナー, 名前, 戦闘の 背景
ROOMS = [
    (86, 'grand_room_homura', 'ほのおの間', 0, 101, 'ホムラ', 'bg_palace_homura'),
    (87, 'grand_room_minamo', 'みずの間', 1, 102, 'ミナモ', 'bg_palace_minamo'),
    (88, 'grand_room_hayate', 'かぜの間', 2, 103, 'ハヤテ', 'bg_palace_hayate'),
    (89, 'grand_room_yumeno', 'ゆめの間', 3, 104, 'ユメノ', 'bg_palace_yumeno'),
    (90, 'grand_room_master', '統率者の間', 4, 105, 'グランドマスター', 'bg_palace_master'),
]
W, H, CX = 17, 16, 8            # へやの 大きさと まんなかの 列
MASTER_POS = (CX, 6)            # 四柱・統率者の 立つ マス（床の もんしょうの まんなか）
ENTRY = (CX, 13)                # 入って きた ときに 立つ マス
DOOR = (CX, 2)                  # おくの とびら


def room(theme, last):
    c = lambda k: C.chip(theme, k)
    g = [[VOID] * W for _ in range(H)]
    o = [[-1] * W for _ in range(H)]
    wall = {1: 'P', 2: 'W', 3: 'N', 4: 'W', 5: 'D', 6: 'W', 7: 'P', 9: 'P', 10: 'W', 11: 'D', 12: 'W', 13: 'N', 14: 'W', 15: 'P'}
    part = {'P': (C.PIL_U, C.PIL_L), 'W': (C.WALL_U, C.WALL_L), 'N': (C.WIN_U, C.WIN_L), 'D': (C.DRAPE_U, C.DRAPE_L)}
    for x, k in wall.items():
        g[1][x], g[2][x] = c(part[k][0]), c(part[k][1])
    if last:                                        # いちばん おくは とびらの かわりに 窓と 玉座
        g[1][CX], g[2][CX] = c(C.WIN_U), c(C.WIN_L)
    else:
        g[1][CX], g[2][CX] = c(C.DOOR_U), c(C.DOOR_L)
    for y in range(3, 14):
        for x in range(1, 16):
            g[y][x] = c(C.FLOOR2 if (x + y) % 2 else C.FLOOR)
    for x in (2, 3, 13, 14):                        # 左右の みぞ（よう岩・水・空・星）
        for y in range(5, 12):
            g[y][x] = c(C.CHAN_T if y == 5 else C.CHAN)
    for y in range(3, 14):
        g[y][CX] = c(C.CARPET)
    g[13][CX] = c(C.CARPET_B)
    for dy in range(3):                             # もんしょう
        for dx in range(3):
            g[MASTER_POS[1] - 1 + dy][CX - 1 + dx] = c(C.MEDAL + dy * 3 + dx)
    for x in (5, 11):                               # かがり火・ふん水・風車・水晶・しょく台
        for y in (4, 9, 13) if last else (4, 10):
            o[y - 1][x], o[y][x] = c(C.PROP_T), c(C.PROP_B)
    for x, y in ((1, 3), (15, 3), (1, 13), (15, 13)):
        o[y][x] = c(C.SMALL)
    if last:
        o[3][CX], o[4][CX] = c(C.THRONE), c(C.THRONE + 1)
    g[14][CX] = MAT
    return g, o


def hall():
    """大広間：うしろの かべに 四柱の もんしょうの まく。ワープの マス（10・11列め）は まえと おなじ"""
    c = lambda k, t=4: C.chip(t, k)
    g = [[VOID] * 22 for _ in range(26)]
    o = [[-1] * 22 for _ in range(26)]
    for x in range(3, 19):
        g[12][x], g[13][x] = c(C.WALL_U), c(C.WALL_L)
    for x in (3, 9, 12, 18):
        g[12][x], g[13][x] = c(C.PIL_U), c(C.PIL_L)
    for x, t in ((5, 0), (7, 1), (14, 2), (16, 3)):
        o[12][x], o[13][x] = C.chip(t, C.CLOTH), C.chip(t, C.CLOTH + 1)     # 四柱の まく（かべは 大広間の いろの まま）
    g[12][10], g[12][11], g[13][10], g[13][11] = (c(C.GATE + i) for i in range(4))
    for y in range(14, 25):
        for x in range(3, 19):
            g[y][x] = c(C.FLOOR2 if (x + y) % 2 else C.FLOOR)
        g[y][10] = g[y][11] = c(C.CARPET)
    g[24][10] = g[24][11] = c(C.CARPET_B)
    for x in (8, 13):
        for y in (16, 20, 24):
            o[y - 1][x], o[y][x] = c(C.PROP_T), c(C.PROP_B)
    for y in range(16, 24):
        for x in (4, 17):
            g[y][x] = c(C.CHAN_T if y == 16 else C.CHAN)
    for x in (3, 18):
        o[14][x] = o[24][x] = c(C.SMALL)
    g[25][10] = g[25][11] = MAT
    return g, o


# ------------------------------------------------------------ クリア後の「ほんきの しょうぶ」
# もとの ID → (ほんきの ID, 賞金, 戦闘の はじめ, 負けたとき, えらんだとき, まだ いどめないとき（統率者だけ）, ごほうび [(アイテム, 数)], わたすときの ことば)
#   手持ち・技・持ち物は trainer_parties.py（111〜115）
STRONG = {
    101: (111, 13000, 'もう えんりょは しません。わたしの ぜんぶの ほのおで もやしつくします！', 'もえつきました……。あなたの こころの ひが わたしより あつかった', 'ほんきの わたしを のぞむのですね。……よろしい。やけどでは すみませんよ？', '', [(79, 1), (4, 2)], 'この ゆびわは いのちの ほのおを ちからに かえる もの。\\nいまの あなたなら つかいこなせるでしょう。'),
    102: (112, 13500, 'しずかな みずほど ふかく つよい……。おぼれないでね？', 'あらあら……。わたしの うみを およぎきって しまったのね', 'うふふ。じゃあ きょうは あらしの うみを みせてあげる。', '', [(80, 1), (4, 2)], 'この おびは どんな あらしでも いちどだけ たえてくれるの。\\nおまもりに してね。'),
    103: (113, 14000, 'まばたき するなよ！　おわっちまうぜ！', 'はえぇ……！　おれより さきを はしる やつが いるなんてな！', 'おっ いったな！　ほんきの おれは だれにも とめられないぜ！', '', [(78, 1), (4, 2)], 'もってけ！　おれの とっておきの ブーツだ。\\nつぎは おれが おいぬく ばん だからな！'),
    104: (114, 14500, 'おやすみなさい……。ここからは さめない ゆめの なかよ', 'ふしぎね……。まけたのに こんなに きもちの いい めざめは はじめて', 'ふかい ゆめほど めざめるのは むずかしいの。……それでも くる？', '', [(83, 1), (4, 2)], 'この めがねは ゆめと うつつの すきまを みぬくの。\\nあなたに あげるわ。'),
    105: (115, 30000, 'わが しょうがいの すべてを この いっせんに かける！　まいるぞ グランドマスター！', 'みごと！　もはや おしえる ことは なにも ない。きみこそ しんの グランドマスターだ！', '四柱の ほんきを こえてきたか……！　ならば わしも すべてを だそう。', 'わしの ほんきが みたいか。ならば まずは 四柱 ぜんいんの ほんきを うちやぶって きなさい。', [(56, 5), (10, 5), (4, 5)], 'リュウシ地方の すべてを たくせる あいてに であえた。\\nこれほど うれしい ことは ない……！'),
}


# ------------------------------------------------------------ ファイル
def read_lines(path):
    return open(path, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n')


def write_lines(path, lines):
    while lines and lines[-1] == '':
        lines.pop()
    with open(path, 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))


def replace_section(path, new):
    lines = read_lines(path)
    if MARK in lines:
        cut = lines.index(MARK)
        rest = lines[cut + 1:]
        nxt = next((i for i, l in enumerate(rest) if l.startswith('# ---- ')), len(rest))
        lines = lines[:cut] + rest[nxt:]
    while lines and lines[-1] == '':
        lines.pop()
    write_lines(path, lines + [MARK] + new)


def write_csv(path, rows):
    with open(path, 'wb') as f:
        f.write('\r\n'.join(','.join(str(v) for v in r) for r in rows).encode('cp932') + b'\r\n')


def write_story(name, text):
    with open(STORY + name, 'wb') as f:
        f.write(text.replace('\n', '\r\n').encode('cp932'))


def main():
    rows, blocked, loops = C.build()
    maps = {HALL: ('grand_palace', *hall())}
    for sid, key, _, theme, _, _, _ in ROOMS:
        maps[sid] = (key, *room(theme, sid == ROOMS[-1][0]))
    for sid, (key, g, o) in maps.items():
        write_csv(MAPDIR + '%02d_%s.csv' % (sid, key), g)
        write_csv(MAPDIR + '%02d_%s_obj.csv' % (sid, key), o)

    # ---- StageList（大広間の 行は チップ画像だけ かえる） ----
    lines = read_lines(MAPDIR + 'StageList.csv')
    for i, l in enumerate(lines):
        if l.startswith('%d,' % HALL):
            cell = l.split(',')
            cell[3], cell[7] = SHEET, str(rows)
            lines[i] = ','.join(cell)
    write_lines(MAPDIR + 'StageList.csv', lines)
    replace_section(MAPDIR + 'StageList.csv', ['%d,%s%02d_%s.csv,%s%02d_%s_obj.csv,%s,64,64,10,%d,%s' % (s, MAPDIR, s, k, MAPDIR, s, k, SHEET, rows, n) for s, k, n, *_ in ROOMS])

    # ---- WarpList ----
    warps = [(HALL, 10, 13, 86) + ENTRY, (HALL, 11, 13, 86) + ENTRY]
    prev = None
    for sid, *_ in ROOMS:
        back = (HALL, 10, 14) if prev is None else (prev, DOOR[0], DOOR[1] + 1)
        warps.append((sid, CX, 14) + back)
        if prev is not None:
            warps.append((prev,) + DOOR + (sid,) + ENTRY)
        prev = sid
    replace_section(MAPDIR + 'WarpList.csv', [','.join(str(v) for v in w) for w in warps])

    # ---- とおれない チップ・アニメ・足音・しまっている とびら ----
    replace_section(MAPDIR + 'BlockList.csv', ['-1,%d' % n for n in blocked])
    replace_section(MAPDIR + 'TileAnim.csv', loops)
    stone = [C.chip(t, k) for t in (0, 4) for k in (C.FLOOR, C.FLOOR2)]
    tile = [C.chip(t, k) for t in (1, 2, 3) for k in (C.FLOOR, C.FLOOR2)] + [C.chip(t, C.MEDAL + k) for t in range(5) for k in range(9)]
    tile += [C.chip(t, C.OPEN_L) for t in range(5)] + [C.chip(4, C.GATE + 2), C.chip(4, C.GATE + 3)]
    rug = [C.chip(t, k) for t in range(5) for k in (C.CARPET, C.CARPET_B)]
    replace_section(MAPDIR + 'FootStep.csv', ['GROUND,%s,%s' % (n, ','.join(str(v) for v in ids)) for n, ids in (('stone', stone), ('tile', tile), ('carpet', rug))])
    flag = []
    for sid, _, _, theme, tid, _, _ in ROOMS[:-1]:
        cond = 'trainer_%d_won' % tid
        flag.append('%d,%d,%d,%s,%d,-1' % (sid, DOOR[0], DOOR[1] - 1, cond, C.chip(theme, C.OPEN_U)))
        flag.append('%d,%d,%d,%s,%d,-1' % (sid, DOOR[0], DOOR[1], cond, C.chip(theme, C.OPEN_L)))
    replace_section(MAPDIR + 'FlagTile.csv', flag)

    # ---- トレーナー（へやの まんなか。視線 0 ＝ 話しかけた ときだけ） ----
    path = 'Data/CSVData/TrainerSpawn.csv'
    ids = {str(r[4]) for r in ROOMS}
    write_lines(path, [l for l in read_lines(path) if l.startswith('#') or len(l.split(',')) < 4 or l.split(',')[3] not in ids])
    replace_section(path, ['%d,%d,%d,%d,DOWN,0' % (r[0], MASTER_POS[0], MASTER_POS[1], r[4]) for r in ROOMS])

    # ---- 戦闘の 背景 ----
    replace_section('Data/CSVData/BattleBackground.csv', ['%d,Data/Image/Battle/%s.png,%s,' % (r[0], r[6], r[2]) for r in ROOMS])

    # ---- マップ画面（大宮殿に いる ことに する） ----
    replace_section('Data/CSVData/FlyMap.csv', ['INNER,%d,%d' % (r[0], HALL) for r in ROOMS])

    # ---- 話 ----
    ev = ['9950,%d,7,15,ACTION,,%sgrand_hall_guide.txt,0,%sgrand_guard.png@3x4' % (HALL, STORY, NPC)]
    for i, (sid, _, _, _, tid, name, _) in enumerate(ROOMS[:-1]):
        ev.append('%d,%d,%d,%d,ACTION,!trainer_%d_won,%sgrand_door_%d.txt,0,' % (9951 + i, sid, DOOR[0], DOOR[1], tid, STORY, sid))
        write_story('grand_door_%d.txt' % sid, '''// 大宮殿：%s に かつまで ひらかない とびら（Tools/make_grand_palace.py）
@se locked
#ナレーション
おおきな とびらは かたく とざされている。\\n%s に かてば ひらくようだ。
@end
''' % (name, name))
    replace_section('Data/CSVData/Event.csv', ev)
    write_story('grand_hall_guide.txt', '''// 大宮殿の 大広間：あんないの 騎士（Tools/make_grand_palace.py）
@if $trainer_105_won cleared
#大宮殿の 騎士
ようこそ、大宮殿（グランド・パレス）へ。\\nこの おくには 5つの 間が ならんでいます。
#大宮殿の 騎士
ほのお・みず・かぜ・ゆめ……\\nそれぞれの 間で 守護者の四柱が おまちです。
#大宮殿の 騎士
まえに たって 話しかければ、しょうぶの はじまり。\\nかてば おくの とびらが ひらきます。
#大宮殿の 騎士
ただし とちゅうで やぶれると、とびらは すべて とじ、\\nはじめの 間から やりなおしです。
#大宮殿の 騎士
くすりの じゅんびは よろしいですか？\\nそれでは、ごぶうんを。
#{player}
ええ。お嬢様の ほんき、おみせしますわ！
@end
*cleared
#大宮殿の 騎士
おかえりなさいませ、あらたな グランドマスター。\\n四柱も 統率者さまも、さいせんを おまちかねです。
#大宮殿の 騎士
いまの あなたになら、みなさま「ほんき」の\\nチームで おあいてして くださるでしょう。
#大宮殿の 騎士
ただし レベルは 60を こえる つわもの ぞろい。\\nどうか ごゆだん なきよう。
@end
''')
    # ---- ほんきの しょうぶ ----
    import trainer_parties
    lines = read_lines('Data/CSVData/GrandPalace.csv')
    for i, l in enumerate(lines):
        cell = l.split(',')
        if l.startswith('#順番'):
            lines[i] = '#順番,トレーナーID,肩書き,統率者(1=勝つとゲームクリア),クリア後の「ほんきの しょうぶ」の トレーナーID（手持ちは Tools/trainer_parties.py）'
        elif cell[0].isdigit() and int(cell[1]) in STRONG:
            lines[i] = ','.join(cell[:4] + [str(STRONG[int(cell[1])][0])])
    write_lines('Data/CSVData/GrandPalace.csv', lines)
    base = {l.split(',')[0]: l.split(',') for l in read_lines('Data/CSVData/Trainer.csv') if l[:1].isdigit()}
    rows_t = []
    for tid, (sid, prize, intro, lose, accept, notyet, gifts, word) in STRONG.items():
        b = base[str(tid)]
        assert not any(',' in t for t in (intro, lose, accept, notyet)), tid
        rows_t.append(','.join([str(sid), b[1], b[2], str(prize), intro, lose, trainer_parties.party_text(sid), accept, notyet]))
        text = '// 大宮殿：%s の「ほんき」に はじめて かった（Tools/make_grand_palace.py）\n#%s\n%s\n' % (b[1], b[1], word)
        names = {l.split(',')[0]: l.split(',')[1] for l in read_lines('Data/CSVData/Item.csv') if l[:1].isdigit()}
        for item, n in gifts:
            text += '@item %d %d\n' % (item, n)
        text += '#ナレーション\n%s を もらった！\n' % '、'.join(names[str(i)] + (' %dこ' % n if n > 1 else '') for i, n in gifts)
        if tid == 105:
            text += '''@se victory
#ナレーション
{player}は しょうごう「しんの グランドマスター」を てにいれた！
#{player}
みなさまの おかげ ですわ。\\nわたくしの たび、まだまだ つづきますわよ！
'''
        else:
            text += '''@if $trainer_111_won a
@jump fin
*a
@if $trainer_112_won b
@jump fin
*b
@if $trainer_113_won c
@jump fin
*c
@if $trainer_114_won d
@jump fin
*d
@se light
#ナレーション
四柱 ぜんいんの ほんきに かった！\\n統率者の ほんきに いどめるように なった！
*fin
'''
        write_story('grand_strong_%d.txt' % sid, text + '@end\n')
    replace_section('Data/CSVData/Trainer.csv', rows_t)
    trainer_parties.apply(quiet=True)

    print('大宮殿 大広間と %d 部屋（チップ %d だん）' % (len(ROOMS), rows))


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
