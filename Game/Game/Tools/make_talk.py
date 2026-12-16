# -*- coding: utf-8 -*-
"""話の すすみ具合で かわる せりふ（はかせ）と、町の 人の 口調の しあげ

  python Tools/make_talk.py      … なんど 動かしても おなじ（make_region_maps.py の さいごでも よばれる）
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import town_voice  # noqa: E402

DOCTOR = '''// はかせ（ACTIONイベント。話しかけるたびに動く。すすみ具合で せりふが かわる）
@if $trainer_105_won master
@if $rosario >= 8 all
@if $rosario >= 1 travel
@if $lab_battle_done start
#はかせ
つくえの うえの オーブを しらべて、\\nパートナーに したい モンスターを えらんでくれ。
@jump fin
*start
#はかせ
まずは 1ばんどうろを とおって\\nつぎの まちを めざすと いい。
#はかせ
{player}の たびが すばらしい ものに なるよう\\nいのっているぞ。
@jump fin
*travel
#はかせ
おお {player}！　ロザリオを てにいれたそうだな。\\nたびは じゅんちょうの ようで なによりだ。
#はかせ
みちに まよったら メニューの「つぎの もくてき」を\\nみると いい。むりは するんじゃないぞ。
@jump fin
*all
#はかせ
ロザリオを 8つ ぜんぶ あつめたのか！\\nさいしょの しょうぶが ついこのあいだの ようだ……。
#はかせ
せきしょの町の 大宮殿で、守護者の四柱と\\nグランドマスターが まっている。いってきなさい！
@jump fin
*master
#はかせ
おお、グランドマスターの おかえりだ！\\nわたしも はなが たかいぞ、{player}。
#{player}
はかせが パートナーを くださった おかげ ですわ！
#はかせ
さいきん、かくちで ふしぎな できごとが おきているらしい。\\nでんせつの モンスターの しわざ かもしれんな。
*fin
'''


def main():
    with open('Data/Story/doctor.txt', 'wb') as f:
        f.write(DOCTOR.replace('\n', '\r\n').encode('cp932'))
    town_voice.fix_files()


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
