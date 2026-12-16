# -*- coding: utf-8 -*-
"""セトカシティの ラーメン屋（外の 建物と 中の へや＝ステージ 92）を 作る

  python Tools/make_ramen.py      … なんど 動かしても おなじ（make_region_maps.py の さいごでも よばれる）

  ストーリー6（ズボラの わりこみ：st_b7_setoka.txt）は、店の まえの 道に くると 始まる（TOUCH）
  チップの 絵は chips_ramen.py（本部の ソファの 絵も）、話の 台本は story_scripts.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chips_ramen as C  # noqa: E402
import make_kokuhou as K  # noqa: E402

MARK = '# ---- セトカシティの ラーメン屋（Tools/make_ramen.py） ----'
MAPDIR, STORY, NPC = K.MAPDIR, K.STORY, K.NPC
SHEET = 'Data/Image/Map/mapchip_ramen.png'
TOWN, SID, KEY = 23, 92, 'setoka_ramen'
VOID, MAT, GRASS, ROAD = 50, 59, 40, 11
W, H = 14, 12
EX, EY = 16, 22                 # 町の 建物の 左上（5×4 マス）
DOOR = (EX + 2, EY + 3)
ENTRY = (6, 9)
COND = 'st_b4&rosario>=5&!st_b7'

SCRIPTS = {
    'ramen_owner.txt': '''// ラーメン屋の てんしゅ（ズボラの さわぎの あとは いっぱい ごちそうして くれる：回復）
@if $st_b7 friend
#ラーメンやの てんしゅ
へい いらっしゃい！　……と いいたい ところだが、\\nいま スープを しこんでる さいちゅうでね。
#ラーメンやの てんしゅ
うちの あいことばは「ロットを まもる」。\\nみんなが きもちよく たべる ための マナーさ。
#{player}
すばらしい こころがけ ですわ！\\nかならず また まいりますわね。
@end
*friend
#ラーメンやの てんしゅ
おっ、おじょうさん！　このあいだは ありがとうな。\\nいっぱい たべていくかい？　おだいは いらねえよ！
@choice "いただきますわ！" yes "また こんど" no
*yes
#{player}
ニンニク ヤサイ アブラ カラメ マシマシで！
@se eat
#ナレーション
{player}は ラーメンを ペロリと たいらげた！\\nモンスターたちも げんきに なった！
@heal
#{player}
ごちそうさまでした！\\nどんぶりは カウンターに あげて おきますわ。
@end
*no
#ラーメンやの てんしゅ
おう、いつでも まってるぜ！
@end
''',
    'ramen_guest1.txt': '''// ラーメン屋の おきゃくさん
#しんし
ならんで まつ 時間も、ラーメンの あじの うち……。\\nそう おもいませんか？
#{player}
わかりますわ～！　くうふくは さいこうの スパイス ですもの。
@end
''',
    'ramen_guest2.txt': '''// ラーメン屋の おきゃくさん
#おねえさん
ここの ラーメン、やまもり なのに ペロリと いけちゃうの。\\nふしぎよねえ。
@end
''',
    'sign_ramen.txt': '''// ラーメン屋の かんばん
#かんばん
ラーメン\\nならぶ ときは まえの 人に つづいて おまち ください
@end
''',
    'ramen_smell.txt': '''// セトカシティに はいった とき、ラーメン屋の ほうから いい においが する（1回）
#{player}
くんくん……。この においは……ラーメン！\\n十字路の すぐ みなみの お店 から ですわ！
#{player}
（セバスの いっていた ラーメンや……。\\nたしかめに いかなくては！　……しらべる ため ですわよ？）
@end
''',
    'zubora_sleep.txt': '''// 本部 B2F：ソファで ねている ズボラ
#ムサホー団 幹部 ズボラ
すぅ……すぅ……。もう たべられない～……。
#{player}
……ぐっすり ですわね。\\nそっと しておいて さしあげましょう。
@end
''',
}


def section(path, new):
    old, K.MARK = K.MARK, MARK
    try:
        K.replace_section(path, new)
    finally:
        K.MARK = old


def room():
    g = [[VOID] * W for _ in range(H)]
    o = [[-1] * W for _ in range(H)]
    for y in range(2):
        for x in range(12):
            g[1 + y][1 + x] = C.WALL + y * 12 + x
    for y in range(3, 10):
        for x in range(1, 13):
            g[y][x] = C.KITCHEN if y < 5 and x < 11 else C.FLOOR2 if (x + y) % 2 else C.FLOOR
    for x in (3, 5, 8):
        o[2][x], o[3][x] = C.POT_T, C.POT_B
    for k in range(8):
        o[5][2 + k] = C.COUNTER + k
    o[4][1], o[5][1] = C.SINK_T, C.SINK_B
    o[4][10], o[5][10] = C.FRIDGE_T, C.FRIDGE_B
    o[2][10], o[3][10] = C.SINK_T, C.SINK_B
    for x in range(3, 9):
        o[6][x] = C.STOOL
    for x in (2, 10):
        o[8][x], o[8][x + 1] = C.TABLE_L, C.TABLE_R
    g[10][6] = MAT
    return g, o


def town():
    pg, po = [MAPDIR + '23_setoka_city%s.csv' % s for s in ('', '_obj')]
    g, o = K.grid(pg), K.grid(po)
    for y in range(EY, EY + 4):
        for x in range(EX - 1, EX + 6):
            g[y][x], o[y][x] = GRASS, -1
    for y in range(4):
        for x in range(5):
            o[EY + y][EX + x] = C.EXT + y * 5 + x
    for x in range(EX, 22):
        g[EY + 4][x], o[EY + 4][x] = ROAD, -1
    o[EY + 3][EX + 5] = 152                                         # かんばん
    K.write_csv(pg, g)
    K.write_csv(po, o)


def main():
    blocked, loops = C.build()
    g, o = room()
    K.write_csv(MAPDIR + '%d_%s.csv' % (SID, KEY), g)
    K.write_csv(MAPDIR + '%d_%s_obj.csv' % (SID, KEY), o)
    town()
    path = MAPDIR + 'StageList.csv'
    lines = K.read_lines(path)
    for i, l in enumerate(lines):
        cell = l.split(',')
        if cell[0] == str(TOWN):
            cell[3], cell[7] = SHEET, str(C.ROWS)
            lines[i] = ','.join(cell)
    K.write_lines(path, lines)
    section(path, ['%d,%s%d_%s.csv,%s%d_%s_obj.csv,%s,64,64,10,%d,' % (SID, MAPDIR, SID, KEY, MAPDIR, SID, KEY, SHEET, C.ROWS)])
    section(MAPDIR + 'WarpList.csv', ['%d,%d,%d,%d,%d,%d' % ((TOWN,) + DOOR + (SID,) + ENTRY), '%d,6,10,%d,%d,%d' % (SID, TOWN, DOOR[0], DOOR[1] + 1)])
    section(MAPDIR + 'BlockList.csv', ['-1,%d' % n for n in blocked])
    section(MAPDIR + 'TileAnim.csv', loops)
    section(MAPDIR + 'FootStep.csv', ['GROUND,tile,%d,%d,%d' % (C.FLOOR, C.FLOOR2, C.KITCHEN)])
    section('Data/CSVData/BattleBackground.csv', ['%d,Data/Image/Battle/bg_indoor.png,ラーメン屋' % SID])
    section('Data/CSVData/FlyMap.csv', ['INNER,%d,%d' % (SID, TOWN)])
    img = lambda n: 'Data/Image/Event/%s.png' % n
    ev = ['9971,%d,15,26,TOUCH,%s,%sst_b7_setoka.txt,0,' % (TOWN, COND, STORY),
          '9972,%d,%d,%d,TOUCH,%s,%sst_b7_setoka.txt,0,' % (TOWN, DOOR[0], DOOR[1] + 1, COND, STORY),
          '9973,%d,0,0,AUTO,%s,%sramen_smell.txt,1,' % (TOWN, COND, STORY),
          '9974,%d,%d,%d,ACTION,,%ssign_ramen.txt,0,' % (TOWN, EX + 5, EY + 3, STORY),
          '9975,%d,6,4,ACTION,,%sramen_owner.txt,0,%scook.png@3x4' % (SID, STORY, NPC),
          '9976,%d,6,5,ACTION,,%sramen_owner.txt,0,' % (SID, STORY),
          '9977,%d,3,7,ACTION,,%sramen_guest1.txt,0,%sgentleman.png@3x4' % (SID, STORY, NPC),
          '9978,%d,10,9,ACTION,,%sramen_guest2.txt,0,%soneesan.png@3x4' % (SID, STORY, NPC)]
    # 本部 B2F の ソファ：ズボラに 勝つと、解散まで ここで ねている
    for k, (x, s) in enumerate(((15, 'l'), (16, 'r'))):
        ev.append('%d,84,%d,2,ACTION,st_hq_zubora&!st_hq_clear,%szubora_sleep.txt,0,%s' % (9979 + k, x, STORY, img('sofa_zubora_' + s)))
        ev.append('%d,84,%d,2,ACTION,!st_hq_zubora,%shq_sofa.txt,0,%s' % (9981 + k, x, STORY, img('sofa_' + s)))
        ev.append('%d,84,%d,2,ACTION,st_hq_clear,%shq_sofa.txt,0,%s' % (9983 + k, x, STORY, img('sofa_' + s)))
    section('Data/CSVData/Event.csv', ev)
    SCRIPTS['hq_sofa.txt'] = '// 本部 B2Fの ソファ\n#ナレーション\nふかふかの ソファだ。\\nまくらと ブランケットが おいてある。\n@end\n'
    for name, text in SCRIPTS.items():
        with open(STORY + name, 'wb') as f:
            f.write(text.replace('\n', '\r\n').encode('cp932'))
    print('ラーメン屋（ステージ %d・チップ %d だん）' % (SID, C.ROWS))


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
