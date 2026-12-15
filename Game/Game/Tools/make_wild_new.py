# -*- coding: utf-8 -*-
"""123〜146番の モンスターを 野生に 出す

  python Tools/make_wild_new.py      （Game フォルダで 実行。なんど 実行しても おなじに なる）

  Data/CSVData/EncounterList.csv の 区切りの 中だけを 書く。出る 場所・レベル・出やすさは 下の WILD を なおして 実行する
  （147〜149番は クリア後の イベント：Tools/make_postgame.py）
"""
import os

PATH = 'Data/CSVData/EncounterList.csv'
MARK = '# ---- 123-146番の 野生（Tools/make_wild_new.py） ----'
GRASS, WATER = 'grass', 'water'          # GRASS＝その マップの 草むら・どうくつの ゆか、WATER＝なみのりで 行く 水の 上
WATER_CHIP = 7

# 図鑑番号: [(ステージID, 場所, 最低レベル, 最高レベル, 出やすさ)]   出やすさは ほかの モンスターとの 合計（だいたい 100）の うちの わりあい
WILD = {
    123: [(35, GRASS, 14, 18, 8), (35, WATER, 14, 18, 8), (36, WATER, 16, 20, 8)],        # シジミン：8・9ばんどうろ
    124: [(45, WATER, 30, 32, 5), (43, GRASS, 35, 45, 4)],                                # シジミコト：2すいどう
    125: [(46, GRASS, 18, 22, 6), (47, GRASS, 22, 26, 8)],                                # マガタマン：ピラミッド
    126: [(43, GRASS, 38, 45, 2)],                                                        # ヤサカニオン：グランドロード
    127: [(26, GRASS, 4, 7, 8), (34, GRASS, 12, 16, 10)],                                 # ハチマル：こもれびの もり・7ばんどうろ
    128: [(41, GRASS, 28, 30, 5), (43, GRASS, 35, 45, 4)],                                # ハチブシドー：14ばんどうろ
    129: [(38, GRASS, 18, 23, 5), (41, GRASS, 24, 30, 5)],                                # ジハンゾウ：11・14ばんどうろ
    130: [(36, GRASS, 16, 20, 8), (37, WATER, 16, 24, 8), (44, WATER, 26, 29, 8)],        # ヤドオン：9・10ばんどうろ・1すいどう
    131: [(45, WATER, 30, 32, 5), (43, GRASS, 35, 45, 4)],                                # チクオンガニ：2すいどう
    132: [(37, WATER, 18, 24, 5), (40, GRASS, 22, 27, 6)],                                # タコヤキン：10・13ばんどうろ
    133: [(39, GRASS, 20, 25, 8), (40, GRASS, 22, 27, 10)],                               # イガマロ：12・13ばんどうろ
    134: [(41, GRASS, 30, 30, 4), (43, GRASS, 35, 45, 4)],                                # イガオウ：14ばんどうろ
    135: [(26, GRASS, 3, 7, 10), (30, GRASS, 8, 12, 10)],                                 # カイコロ：こもれびの もり・3ばんどうろ
    136: [(34, GRASS, 14, 16, 4), (39, GRASS, 20, 25, 8), (42, GRASS, 20, 25, 8)],        # マユネム：7・12・15ばんどうろ
    137: [(43, GRASS, 35, 45, 3)],                                                        # ハゴロモス：グランドロード
    138: [(31, GRASS, 10, 14, 6), (39, GRASS, 20, 25, 5)],                                # コマイヌン：4・12ばんどうろ
    139: [(43, GRASS, 36, 45, 3)],                                                        # シシコマ：グランドロード
    140: [(49, GRASS, 23, 26, 5), (57, GRASS, 25, 30, 8)],                                # カキゴーリキ：しろがね雪原・こおりの どうくつ
    141: [(47, GRASS, 22, 26, 8), (59, GRASS, 24, 28, 12)],                               # ホネッコ：ピラミッド・まよいやしき
    142: [(43, GRASS, 36, 45, 3), (80, GRASS, 40, 45, 8)],                                # ガシャドクロ：チャンピオンロード 2F
    143: [(35, GRASS, 14, 18, 8), (37, GRASS, 16, 20, 10)],                               # ナマコロ：8・10ばんどうろ
    144: [(43, GRASS, 35, 45, 4), (79, GRASS, 38, 42, 10)],                               # ジシンナマズ：チャンピオンロード
    145: [(43, GRASS, 36, 45, 2), (79, GRASS, 38, 42, 4), (80, GRASS, 40, 45, 4)],        # カラクリュウ：チャンピオンロード
    146: [(59, GRASS, 25, 28, 5), (69, GRASS, 26, 30, 12)],                               # ヨミガエル：まよいやしき
}


def main():
    lines = open(PATH, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n')
    if MARK in lines:
        cut = lines.index(MARK)
        rest = lines[cut + 1:]
        nxt = next((i for i, l in enumerate(rest) if l.startswith('# ---- ')), len(rest))
        lines = lines[:cut] + rest[nxt:]
    while lines and lines[-1] == '':
        lines.pop()
    # その マップの チップ番号と 出現率は、もとから ある 行に あわせる
    table = {}
    for l in lines:
        c = l.split(',')
        if c[0].isdigit():
            table.setdefault((int(c[0]), WATER if int(c[1]) == WATER_CHIP else GRASS), (int(c[1]), int(c[2])))
    lines.append(MARK)
    n = 0
    for mon, places in sorted(WILD.items()):
        for stage, kind, lo, hi, weight in places:
            chip, rate = table[(stage, kind)]
            lines.append('%d,%d,%d,%d,%d,%d,%d' % (stage, chip, rate, mon, lo, hi, weight))
            n += 1
    with open(PATH, 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))
    print('123〜146番の 野生', len(WILD), 'しゅるい', n, '行')


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
