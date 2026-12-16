# -*- coding: utf-8 -*-
"""カミシロタウンの「黒宝の聖堂」：町の 建物（いけの みなみ）と、中の 専用の へや（ステージ 91）を 作る

  python Tools/make_kokuhou.py      … なんど 動かしても おなじ（make_region_maps.py の さいごでも よばれる）

  ・回復の チャペル（ステージ 8）とは べつの 建物。黒宝に かかわる 話は ぜんぶ こちらで おこる
      st_b3 が 立つまで … さいだんに 黒宝が ある（ストーリー3で ガサツが うばう：st_b3_kamishiro.txt）
      st_b3〜st_b9       … さいだんは からっぽ
      st_b9 の あと       … 黒宝が もどっている（ストーリー8：st_b9_return.txt → さいだんを しらべて st_b9_altar.txt）
  ・チップの 絵は chips_kokuhou.py、話の 台本は story_scripts.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chips_kokuhou as C  # noqa: E402

MAPDIR = 'Data/Map/Mapcsv/'
STORY = 'Data/Story/'
NPC = 'Data/Image/Character/Npc/'
EVENT_IMG = 'Data/Image/Event/'
SHEET = 'Data/Image/Map/mapchip_kokuhou.png'
MARK = '# ---- 黒宝の聖堂（Tools/make_kokuhou.py） ----'
TOWN, CHAPEL, SID, KEY = 3, 8, 91, 'kokuhou_sanctuary'
VOID, MAT, GRASS, ROAD = 50, 59, 40, 11
W, H = 17, 17
EX, EY = 18, 15                 # 町の 建物の 左上（6×6 マス）
DOORS = [(EX + 2, EY + 5), (EX + 3, EY + 5)]
ENTRY = (8, 14)                 # 入って きた ときに 立つ マス
NUN = (6, 6)
ALTAR = (8, 6)                  # さいだんを しらべる マス（てまえの まんなか）


def room():
    g = [[VOID] * W for _ in range(H)]
    o = [[-1] * W for _ in range(H)]
    for y in range(3):
        for x in range(15):
            g[1 + y][1 + x] = C.WALL + y * 15 + x
    for y in range(4, 15):
        for x in range(1, 16):
            g[y][x] = C.FLOOR2 if (x + y) % 2 else C.FLOOR
        for k in range(3):
            g[y][7 + k] = (C.CARPET_BL if y == 14 else C.CARPET_L) + k
    for y in range(3):
        for x in range(3):
            g[8 + y][7 + x] = C.MEDAL + y * 3 + x
    for y in range(2):
        for x in range(3):
            o[5 + y][7 + x] = C.ALTAR + y * 3 + x
    for x in (5, 11):
        o[5][x], o[6][x] = C.CAND_T, C.CAND_B
    for x in (1, 15):
        o[13][x], o[14][x] = C.CAND_T, C.CAND_B
    for y in (9, 11, 13):
        for x0 in (3, 11):
            for k in range(3):
                o[y][x0 + k] = C.PEW_L + k
    for k, x in enumerate((2, 4, 12, 14)):
        o[4][x] = C.LIGHT + k
    for x in (7, 8, 9):
        g[15][x] = MAT
    return g, o


# ------------------------------------------------------------ 話
SCRIPTS = {
    'kokuhou_nun.txt': '''// 黒宝の聖堂の シスター
@if $st_b9 after
@if $st_hq_clear back
@if $st_b3 stolen
#シスター
ようこそ、黒宝の聖堂へ。\\nここは 900ねんの むかしから 黒宝を まもる ばしょです。
#シスター
まどの ひかりは 四季の けものたちの しるし。\\nどうぞ ゆっくり おいのり ください。
#シスター
モンスターたちの きずを いやすなら、\\n町の にしの チャペルへ どうぞ。
@end
*stolen
#シスター
黒宝が うばわれて しまいました……。\\nさいだんが こんなに さびしく みえるなんて。
#シスター
どうか おきを つけて。\\nあなたの ごぶじを ここで いのって います。
@end
*back
#シスター
さあ、さいだんの まえへ。\\nあなたの てで 黒宝を おさめて あげて ください。
@end
*after
@if $caught_120 friend
#シスター
あなたの おかげで 黒宝は もとの ばしょに。\\nラセツも やすらかに ねむっている ことでしょう。
@if !$trainer_105_won thanks
#シスター
ただ……ちかごろ もんしょうの うえに\\nあやしい しるしが うかぶのです。
#{player}
しるし……？　わたくしが しらべて みますわ。
@end
*friend
#シスター
黒宝は もとの ばしょに、そして ラセツは あなたの そばに。\\nもう ひとりで ねむらずに すむのですね。
*thanks
#{player}
ふふ。おなじ 900さい なかま として、\\nまた かおを みに まいりますわ。
@end
''',
    'kokuhou_altar.txt': '''// さいだんの うえの 黒宝（うばわれる まえ・もどった あと）
@if $st_b9 after
#ナレーション
さいだんの うえで 黒宝が\\nふかい むらさきの ひかりを たたえている……。
#{player}
これが 黒宝……。\\nなんだか はじめて あった きが しませんわ。
@end
*after
#ナレーション
黒宝が やさしく ひかった。\\nよろこんで いる みたいだ。
@end
''',
    'kokuhou_altar_empty.txt': '''// からっぽの さいだん（黒宝が うばわれて いる あいだ）
#ナレーション
さいだんの うえには なにも ない。\\n台座の くぼみだけが のこされている……。
#{player}
かならず とりもどして みせますわ。
@end
''',
    'kokuhou_window_1.txt': '''// 春の ステンドグラス
#ナレーション
さくらの もんしょうの ステンドグラス。\\n「はるの けもの、はなの かぜで いかりを しずめ」
@end
''',
    'kokuhou_window_2.txt': '''// 夏の ステンドグラス
#ナレーション
おひさまの もんしょうの ステンドグラス。\\n「なつの けもの、ひの ひかりで やみを てらし」
@end
''',
    'kokuhou_window_3.txt': '''// 秋の ステンドグラス
#ナレーション
もみじの もんしょうの ステンドグラス。\\n「あきの けもの、つきの よるに こもりうたを うたい」
@end
''',
    'kokuhou_window_4.txt': '''// 冬の ステンドグラス
#ナレーション
ゆきの もんしょうの ステンドグラス。\\n「ふゆの けもの、しろき ゆきで ねむりを まもる」
@end
''',
    'sign_kokuhou.txt': '''// 黒宝の聖堂の かんばん
#かんばん
黒宝の聖堂\\n四季の けものと 黒宝を まつる ばしょ
@end
''',
    'sign_kamishiro.txt': '''// カミシロタウンの かんばん
#かんばん
ここは カミシロタウン\\n竜の しんわが のこる 神話の土地
#かんばん
この となり……チャペル（モンスターの かいふく）\\nいけの みなみ……黒宝の聖堂
''',
    'nurse.txt': '''// チャペルの シスター（話しかけると 手持ちが 全回復する）
#シスター
ようこそ チャペルへ。\\nモンスターたちを いやして さしあげますね。
@heal
#シスター
おまちどおさま。\\nみなさん すっかり げんきに なりましたよ。
''',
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


def grid(path):
    return [[int(v) for v in l.split(',')] for l in open(path, encoding='cp932').read().split()]


def town():
    """町：いけの みなみの くさちに 建物・参道・かんばん・街灯"""
    pg, po = MAPDIR + '03_kamishiro_town.csv', MAPDIR + '03_kamishiro_town_obj.csv'
    g, o = grid(pg), grid(po)
    for y in range(EY, 23):
        for x in range(17, 25):
            g[y][x] = GRASS
            if x < 24:
                o[y][x] = -1
    for y in range(6):
        for x in range(6):
            o[EY + y][EX + x] = C.EXT + y * 6 + x
    for y in (EY + 6, EY + 7):
        for x in range(17, DOORS[1][0] + 1):
            g[y][x] = ROAD
    o[EY + 5][17] = 152                                             # かんばん
    o[EY + 5][24] = 153                                             # 街灯
    write_csv(pg, g)
    write_csv(po, o)


def main():
    blocked, loops = C.build()
    g, o = room()
    write_csv(MAPDIR + '%d_%s.csv' % (SID, KEY), g)
    write_csv(MAPDIR + '%d_%s_obj.csv' % (SID, KEY), o)
    town()

    path = MAPDIR + 'StageList.csv'
    lines = read_lines(path)
    for i, l in enumerate(lines):
        cell = l.split(',')
        if cell[0] == str(TOWN):                                    # 町も おなじ チップ画像（外の 建物が ある）
            cell[3], cell[7] = SHEET, str(C.ROWS)
            lines[i] = ','.join(cell)
        elif cell[0] == str(CHAPEL):                                # 回復の チャペルは 名前なし（ほかの 町と おなじ）
            lines[i] = ','.join(cell[:8] + [''])
    write_lines(path, lines)
    replace_section(path, ['%d,%s%d_%s.csv,%s%d_%s_obj.csv,%s,64,64,10,%d,黒宝の聖堂' % (SID, MAPDIR, SID, KEY, MAPDIR, SID, KEY, SHEET, C.ROWS)])

    warps = [(TOWN, x, y, SID) + ENTRY for x, y in DOORS] + [(SID, x, 15, TOWN, DOORS[0][0], DOORS[0][1] + 1) for x in (7, 8, 9)]
    replace_section(MAPDIR + 'WarpList.csv', [','.join(str(v) for v in w) for w in warps])
    replace_section(MAPDIR + 'BlockList.csv', ['-1,%d' % n for n in blocked])
    replace_section(MAPDIR + 'TileAnim.csv', loops)
    replace_section(MAPDIR + 'FootStep.csv', ['GROUND,tile,' + ','.join(str(v) for v in [C.FLOOR, C.FLOOR2] + [C.MEDAL + i for i in range(9)]),
                                              'GROUND,carpet,' + ','.join(str(C.CARPET_L + i) for i in range(6))])
    path = 'Data/CSVData/BattleBackground.csv'
    write_lines(path, [l.replace('黒宝の聖堂', 'カミシロの チャペル') if l.startswith('%d,' % CHAPEL) else l for l in read_lines(path)])
    replace_section(path, ['%d,Data/Image/Battle/bg_palace_kokuhou.png,黒宝の聖堂,' % SID])
    replace_section('Data/CSVData/FlyMap.csv', ['INNER,%d,%d' % (SID, TOWN)])

    S = STORY
    ev = ['9960,%d,0,0,AUTO,st_b1&rosario>=1&!st_b3,%sst_b3_kamishiro.txt,0,' % (SID, S),
          '9961,%d,%d,%d,ACTION,,%skokuhou_nun.txt,0,%snun.png@3x4' % ((SID,) + NUN + (S, NPC)),
          '9962,%d,%d,%d,ACTION,!st_b3,%skokuhou_altar.txt,0,%skokuhou_gem.png,-100' % ((SID,) + ALTAR + (S, EVENT_IMG)),
          '9963,%d,%d,%d,ACTION,st_b3&!st_hq_clear,%skokuhou_altar_empty.txt,0,' % ((SID,) + ALTAR + (S,)),
          '9964,%d,%d,%d,ACTION,st_hq_clear&!st_b9,%sst_b9_altar.txt,0,' % ((SID,) + ALTAR + (S,)),
          '9965,%d,%d,%d,ACTION,st_b3&st_b9,%skokuhou_altar.txt,0,%skokuhou_gem.png,-100' % ((SID,) + ALTAR + (S, EVENT_IMG)),
          '9970,%d,17,%d,ACTION,,%ssign_kokuhou.txt,0,' % (TOWN, EY + 5, S)]
    ev += ['%d,%d,%d,3,ACTION,,%skokuhou_window_%d.txt,0,' % (9966 + k, SID, x, S, k + 1) for k, x in enumerate((2, 4, 12, 14))]
    replace_section('Data/CSVData/Event.csv', ev)
    for name, text in SCRIPTS.items():
        with open(STORY + name, 'wb') as f:
            f.write(text.replace('\n', '\r\n').encode('cp932'))
    print('黒宝の聖堂（ステージ %d・チップ %d だん）' % (SID, C.ROWS))


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
