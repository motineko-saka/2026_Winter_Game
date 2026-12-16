# -*- coding: utf-8 -*-
"""ストーリーの 台本（Data/Story/*.txt）に 効果音の 命令「@se 名前」を 入れる

  python Tools/make_story_se.py          … 入れる（なんど 動かしても おなじ。台本を 作りなおした あとにも 動かす）

  ・RULE … 文章に この ことばが あったら、その ページの まえに @se を 入れる（上から さがして さいしょの 1つ）
  ・手で @se を 書いた ページ（すぐ まえに @se が ある ところ）には なにも しない
  ・音は Data/Sound/SE/Event/<名前>.wav（Tools/make_field_se.py で 作る。さしかえても よい）
"""
import glob
import os
import re

ANY = '*'               # だれの せりふでも
N = 'ナレーション'

# (話す人, ことば（正規表現）, 音)
RULE = [
    # しかけ・とびら
    (ANY, r'ポチっ', 'switch'),
    (N, r'ガシャーン', 'shutter'),
    (N, r'ゴゴゴ.*すいい', 'water_level'),
    (N, r'とびらが ゆっくりと ひらいて|とびらは しずかに とじた', 'stone_door'),
    (N, r'カチャリ|かぎで おりを あけた', 'unlock'),
    (N, r'かぎが かかっている', 'locked'),
    (N, r'すなどけいを', 'sandglass'),
    (N, r'りゅうさに のみこまれた', 'quicksand'),
    (N, r'ボンッ', 'pot_boom'),
    (N, r'なべに いれた！', 'cook'),
    (N, r'ステップを まちがえた', 'wrong'),
    (N, r'まくが するすると', 'curtain'),
    (N, r'♪ きいろ', 'dance_yellow'), (N, r'♪ みどり', 'dance_green'), (N, r'♪ あか', 'dance_red'), (N, r'♪ あお', 'dance_blue'),
    # 伝説の モンスター・ふしぎな できごと
    (N, r'ピシャァ', 'lightning'),
    (N, r'バチバチと', 'spark'),
    (N, r'ザバァ', 'big_wave'),
    (N, r'なみの おとが', 'calm_wave'),
    (N, r'カン！', 'hammer'),
    (N, r'カン……|トンテンカン|かなづちの おと', 'hammer_far'),
    (N, r'ドン！　ドドン', 'taiko'),
    (N, r'くるくる|めんの うずに まかれて', 'swirl'),
    (N, r'ぶくぶく|ぬまの そこ|ぬまは まだ', 'swamp'),
    (N, r'ひびが はいった', 'ice_crack'),
    (N, r'おおきな こおりが|ふぶきと ともに|ぶあつい こおり', 'cold_wind'),
    (N, r'くろい ほのおが ふきだす|まだ くろい ほのおを', 'dark_fire'),
    (N, r'うなりごえ|にらみつけた', 'roar'),
    (r'？？？', r'グルル', 'roar'),
    (N, r'^ゴゴゴゴゴ……！$', 'quake'),
    (N, r'おにの しるしが|くろく あやしく', 'evil'),
    (N, r'かがみから ぬけだして|かげが うつって|かがみの なかで わらって', 'mirror'),
    (N, r'女の子の すがたは なかった', 'ghost'),
    (N, r'すがたを あらわした|とびだしてきた|とびだした|飛び出してきた|めを さました！|あらわれた！|まいおりた|くびが もちあがった|ゆらりと うごいた', 'appear'),
    (N, r'ほのおが、また|かがりび', 'fire'),
    (N, r'はるの かぜが|あたたかい かぜと ともに', 'spring_wind'),
    (N, r'キラリ', 'glint'),
    (N, r'さっていった|きえていった|きえた……|もどっていった|かえっていった|のぼっていった|しずんでいった|すがたを けした', 'vanish'),
    (N, r'ひかりが あふれ|ひかりが うずを|まぶしい ひかり|ひかりだした|やさしく ひかり|しずかに ひかった|まんげつの ひかり|にじが かかって|ひかりは まだ さいだん', 'light'),
    # 人の うごき・きもち
    (N, r'ひめいが', 'scream'),
    (N, r'にげていった|にげこんで|にげこんだ|さわがしい ふたりぐみ', 'run_away'),
    (N, r'ねむりに おちて|ねむって しまった', 'sleep'),
    (r'？？？', r'おきなさ', 'morning'),
    (N, r'たいらげた', 'eat'),
    (N, r'おんせんだ|おんせんに つかった', 'hot_spring'),
    (N, r'実が なっている！', 'berry'),
    # だいじな もの
    (N, r'ロザリオを てにいれた|カードキーを てにいれた|とりもどした！', 'treasure'),
    (N, r'パートナーに した', 'partner'),
    (N, r'かいさん した！', 'victory'),
]
SKIP = {'Story.txt', 'prologue.txt'}
MARK = '// @se は Tools/make_story_se.py が 入れた（音の わりあては その 中の RULE）'


def pick(speaker, text):
    for who, word, se in RULE:
        if (who == ANY or re.fullmatch(who, speaker)) and re.search(word, text):
            return se
    return None


def convert(text):
    lines = text.split('\n')
    out = []
    speaker = ''
    n = 0
    for line in lines:
        if line.startswith('#'):
            speaker = line[1:].strip()
        elif line and line[0] not in '@*/':
            se = pick(speaker, line)
            if se:
                at = len(out) - 1 if out and out[-1].startswith('#') else len(out)      # 「#話す人」の まえに 入れる
                if not (at > 0 and out[at - 1].startswith('@se ')):
                    out.insert(at, '@se ' + se)
                elif out[at - 1].endswith(' ' + se) is False and MARK in lines:
                    out[at - 1] = '@se ' + se                                           # RULE を かえた とき
                n += 1
        out.append(line)
    if n and MARK not in out:
        at = next((i for i, l in enumerate(out) if not l.startswith('//')), 0)
        out.insert(at, MARK)
    return '\n'.join(out), n


def main(show=False):
    count = files = 0
    for path in sorted(glob.glob('Data/Story/*.txt')):
        if os.path.basename(path) in SKIP:
            continue
        raw = open(path, 'rb').read()
        text = raw.decode('cp932')
        crlf = '\r\n' in text
        new, n = convert(text.replace('\r\n', '\n'))
        count += n
        files += n > 0
        data = (new.replace('\n', '\r\n') if crlf else new).encode('cp932')
        if data != raw:
            with open(path, 'wb') as f:
                f.write(data)
    print('ストーリーの 効果音', files, 'ファイル', count, 'か所')


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
