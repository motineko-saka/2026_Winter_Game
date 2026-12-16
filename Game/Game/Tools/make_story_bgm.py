# -*- coding: utf-8 -*-
"""ストーリーの 台本（Data/Story/*.txt）に 曲の 命令「@bgm 名前」を 入れる

  python Tools/make_story_bgm.py         … 入れる（なんど 動かしても おなじ。make_story_se.py の あとに 動かす）

  ・SCENE … 台本ごとに、どこから どの 曲か。上から じゅんに さがして、その 行の まえに 入れる
      TOP          … 台本の はじめ
      '*won'       … ラベルの すぐ あと
      '@actor …'   … その 命令の まえ（人が 出てくる しゅんかん）
      それ以外     … その ことばが ある ページの まえ
  ・曲は Data/Sound/BGM/<名前>.ogg（Tools/make_bgm.py で 作る）。'back' は その 場所の 曲、'stop' は 無音
  ・台本が おわると しぜんに 場所の 曲に もどる。バトルの あとは、バトルの まえの 曲に もどる
  ・この 道具が 入れた 台本の @bgm は、動かす たびに 作りなおす（曲を かえる ときは 下の 表を なおす）
"""
import glob
import os

TOP = 'TOP'
MUSAHO, GASATSU, ZUBORA, VANDAL, SEBAS = 'ev_musaho', 'ev_gasatsu', 'ev_zubora', 'ev_vandal', 'ev_sebas'
CRISIS, MYSTERY, TENDER, DREAM, COMICAL = 'ev_crisis', 'ev_mystery', 'ev_tender', 'ev_dream', 'ev_comical'
HAKASE, RASETSU, TRIUMPH, STREAM = 'ev_hakase', 'ev_rasetsu', 'ev_triumph', 'ev_stream'
BACK, STOP = 'back', 'stop'

LEGEND = [(TOP, MYSTERY), ('*caught', TENDER)]          # 伝説の モンスター：まえぶれ → （戦闘）→ なかまに なった

SCENE = {
    # はじまり
    'opening_2f': [(TOP, STREAM), ('配信を おえた', DREAM), ('おきなさーい', STOP), ('いまの こえ、おかあさん', BACK)],
    'opening_mom': [(TOP, COMICAL), ('（たびだち……モンスター', DREAM), ('けんきゅうじょは いえを', BACK)],
    'lab_arrive': [(TOP, HAKASE)],
    'orb_fire': [('パートナーに した', TRIUMPH)],
    'orb_water': [('パートナーに した', TRIUMPH)],
    'orb_wind': [('パートナーに した', TRIUMPH)],
    'lab_battle': [(TOP, HAKASE)],
    # ライバル セバス
    'st_rival1': [('@actor sebas', SEBAS), ('ちかごろ「ムサホー団」', MUSAHO), ('では、またいずれ', SEBAS)],
    'st_rival2': [('@actor sebas', SEBAS)],
    'st_rival3': [('@actor sebas', SEBAS), ('さまに おつかえ したい', TENDER), ('これを。しつじの', SEBAS)],
    # ムサホー団
    'st_b1_grand': [(TOP, MUSAHO), ('ゆめの なかでも マナーを', BACK)],
    'st_b3_call': [(TOP, CRISIS)],
    'st_b3_kamishiro': [(TOP, CRISIS), ('そこの あなた！　なにを', GASATSU), ('ああ……黒宝が……', MYSTERY), ('シスター、ごあんしんを', BACK)],
    'st_branch_gate': [(TOP, MUSAHO)],
    'st_branch_boss': [(TOP, GASATSU), ('はるの けもの ハルカゼよ', MYSTERY), ('……マナーは あなたを しばる', GASATSU),
                       ('なみのりのまきもの を てにいれた', TRIUMPH), ('本部……。ムサホー団の アジトは', BACK)],
    'st_harukaze': [(TOP, TENDER), ('ハルカゼが とびだしてきた', CRISIS), ('*caught', TENDER), ('*beat', TENDER)],
    'st_akitsuki': [(TOP, TENDER), ('アキツキが とびだしてきた', CRISIS), ('*caught', TENDER), ('*beat', TENDER)],
    'ramen_smell': [(TOP, COMICAL)],
    'st_b7_setoka': [(TOP, COMICAL), ('@actor zubora', ZUBORA), ('カードキーを てにいれた', TRIUMPH),
                     ('おじょうさん、ありがとう', COMICAL), ('いよいよ ムサホー団の 本部', BACK)],
    'st_hq_gate': [(TOP, MUSAHO)],
    'st_hq_zubora': [(TOP, ZUBORA)],
    'st_hq_gasatsu': [(TOP, GASATSU), ('……いただきます、か', TENDER)],
    'st_hq_boss': [('……よく きたな', VANDAL), ('たくわえた 四季の ちから', CRISIS), ('グルルルル', RASETSU), ('*rasetsu_again', RASETSU),
                   ('*caught', TENDER), ('*beat', TENDER), ('黒宝を とりもどした', TRIUMPH), ('わたしを くらおうと した', VANDAL),
                   ('まちがえたなら やりなおせば', TENDER), ('@actor gasatsu', COMICAL), ('かいさん した！', TRIUMPH)],
    'st_b9_return': [(TOP, TENDER)],
    'st_b9_altar': [(TOP, TENDER)],
    'surf_scroll_late': [('なみのりのまきもの を てにいれた', TRIUMPH)],
    # ふしぎな できごと・伝説の モンスター
    'forest_boss': [(TOP, CRISIS)],
    'ghost_girl': [(TOP, MYSTERY), ('ふりかえると', STOP)],
    'mansion_mirror': [(TOP, MYSTERY), ('かがみから ぬけだして', CRISIS)],
    'pyramid_altar': LEGEND, 'ice_beast': LEGEND,
    'post_nanairodori': LEGEND, 'post_orochimaru': LEGEND, 'post_wadatsumina': LEGEND, 'post_mikazuchio': LEGEND,
    'post_hinokagura': LEGEND, 'post_amaterios': LEGEND, 'post_zucchi': LEGEND,
    'post_furasupa': [(TOP, COMICAL), ('まぼろしの かみが すがたを', MYSTERY), ('*caught', COMICAL)],
    'again_114': LEGEND, 'again_115': LEGEND, 'again_116': LEGEND, 'again_117': LEGEND,
    'again_120': [(TOP, RASETSU), ('*caught', TENDER)],
    # エンディング
    'ending': [(TOP, TRIUMPH), ('みんな、ここまで いっしょに', TENDER), ('そのとき……どこからか', STOP),
               ('せかいが しろく そまって', DREAM), ('その よる――', STREAM)],
}
for _i in range(1, 9):
    SCENE['palace%d_win' % _i] = [(TOP, TRIUMPH)]       # 宮殿の 主に かった：ロザリオ
for _i in range(111, 116):
    SCENE['grand_strong_%d' % _i] = [(TOP, TRIUMPH)]

MARK = '// @bgm は Tools/make_story_bgm.py が 入れた（場面の わりあては その 中の SCENE）'


def command(bgm):
    return '@bgmstop' if bgm == STOP else '@bgm ' + bgm


def is_text(line):
    return bool(line) and line[0] not in '#@*/'


def convert(name, text):
    lines = text.split('\n')
    if MARK in lines:
        lines = [l for l in lines if l != MARK and not l.startswith('@bgm')]
    elif any(l.startswith('@bgm') for l in lines):
        return None                                     # 手で 書いた 台本は さわらない
    if name not in SCENE:
        return '\n'.join(lines)
    at = next(i for i, l in enumerate(lines) if not l.startswith('//'))
    lines.insert(at, MARK)
    pos = at + 1
    for where, bgm in SCENE[name]:
        if where == TOP:
            i = pos
        elif where[0] == '*':
            i = lines.index(where, pos) + 1
        elif where[0] == '@':
            i = next((k for k in range(pos, len(lines)) if lines[k].startswith(where)), None)
        else:
            i = next((k for k in range(pos, len(lines)) if is_text(lines[k]) and where in lines[k]), None)
            while i is not None and i > pos and (lines[i - 1].startswith('#') or lines[i - 1].startswith('@se ')):
                i -= 1                                  # 「#話す人」と「@se」の まえに 入れる
        if i is None:
            raise SystemExit('%s.txt：「%s」が 見つかりません（SCENE の じゅんばんも 台本と おなじに）' % (name, where))
        lines.insert(i, command(bgm))
        pos = i + 1
    return '\n'.join(lines)


def main():
    count = 0
    for path in sorted(glob.glob('Data/Story/*.txt')):
        name = os.path.splitext(os.path.basename(path))[0]
        raw = open(path, 'rb').read()
        if name not in SCENE and b'@bgm' not in raw:
            continue
        text = raw.decode('cp932')
        crlf = '\r\n' in text
        new = convert(name, text.replace('\r\n', '\n'))
        if new is None:
            print('  手で 書いた @bgm が あるので とばす：', name)
            continue
        count += new.count('\n@bgm')
        data = (new.replace('\n', '\r\n') if crlf else new).encode('cp932')
        if data != raw:
            with open(path, 'wb') as f:
                f.write(data)
    for name in SCENE:
        if not os.path.exists('Data/Story/%s.txt' % name):
            print('  台本が ない：', name)
    print('ストーリーの 曲', len(SCENE), 'ファイル', count, 'か所')


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
