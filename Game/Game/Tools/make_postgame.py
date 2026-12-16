# -*- coding: utf-8 -*-
"""クリア後に あらわれる 伝説の モンスター（ナナイロドリ・オロチマル・ヒノカグラ・ワダツミナ・ミカヅチオー・フラスパー・ズッチ・アマテリオス）を 作る

つくる もの
  Data/CSVData/Event.csv（区切りの 中だけ）
  Data/Story/post_nanairodori.txt、post_orochimaru.txt、post_amaterios.txt
  Data/Image/Event/rainbow.png、swamp.png、iwato.png

・出る 場所、レベル、条件を かえたい ときは 下の LEGENDS を なおして 実行する
・クリア前から 出したい ときは 条件の「trainer_105_won&」を けす
・つぎの もくてき は Tools/make_story.py の OBJECTIVES に ある
"""
import os

MARK = '# ---- クリア後の 伝説（Tools/make_postgame.py） ----'
EVENT = 'Data/CSVData/Event.csv'
STORY = 'Data/Story/'
IMAGE = 'Data/Image/Event/'

# イベントID, ステージID, X, Y, 条件, 台本, 画像
LEGENDS = [
    (9900, 44, 23, 5, 'trainer_105_won&!nanairodori_done', 'post_nanairodori.txt', 'rainbow.png'),
    (9901, 29, 17, 11, 'trainer_105_won&!orochimaru_done', 'post_orochimaru.txt', 'swamp.png'),
    (9902, 80, 38, 5, 'trainer_105_won&!amaterios_done', 'post_amaterios.txt', 'iwato.png'),
    (9903, 42, 4, 7, 'trainer_105_won&!hinokagura_done', 'post_hinokagura.txt', 'matsuri_fire.png'),
    (9904, 45, 12, 8, 'trainer_105_won&!wadatsumina_done', 'post_wadatsumina.txt', 'shinju_bell.png'),
    (9905, 39, 5, 12, 'trainer_105_won&!mikazuchio_done', 'post_mikazuchio.txt', 'thunder_sword.png'),
    (9906, 31, 4, 10, 'trainer_105_won&!furasupa_done', 'post_furasupa.txt', 'pasta_plate.png'),
    (9907, 41, 7, 18, 'trainer_105_won&!zucchi_done', 'post_zucchi.txt', 'old_machine.png'),
]

# クリア前の イベントで たおして しまった 伝説に、クリア後 また 会える（つかまえるまで なんどでも）
#   もとの イベントと おなじ 場所（ラセツだけは 黒宝の ある 聖堂＝ステージ 91）。条件：もとの イベントが おわっていて（done）、まだ つかまえて いない（!caught_番号）
#   caught_番号 は GameScene::SyncLegendFlags が 図鑑から きめる
# イベントID, ステージID, X, Y, おわりの フラグ, 図鑑番号, レベル, 画像, ばしょの ようす, モンスターの よびな
REMATCH = [
    (9910, 82, 23, 2, 'harukaze_done', 114, 60, 'aura_spring.png', 'こわれた おりの まわりに、はるの かぜが ふいている……', 'はるの けもの ハルカゼ'),
    (9911, 48, 7, 4, 'natsubi_done', 115, 60, 'sun_altar.png', 'さいだんの うえで、また まばゆい ひかりが うずを まいている……', 'たいようの けもの ナツビ'),
    (9912, 84, 21, 2, 'akitsuki_done', 116, 60, 'aura_autumn.png', 'こわれた おりに、まんげつの ひかりが さしている……', 'あきの けもの アキツキ'),
    (9913, 58, 10, 5, 'fuyugomori_done', 117, 60, 'ice_block.png', 'おおきな こおりが、また できている……', 'ふゆの けもの フユゴモリ'),
    (9914, 91, 8, 9, 'rasetsu_done&st_b9', 120, 60, 'oni_mark.png', 'もんしょうの うえに おにの しるしが あかく うかんでいる……', 'つみを くらう おにがみ ラセツ'),
]
REMATCH_SCRIPT = """// クリア後：また あえる %(name)s（Lv%(lv)d）。つかまえるまで きえない
#ナレーション
%(place)s
#{player}
この けはい……。\\nまた おあい できますのね。
@choice "ちかづく" go "やめておく" fin
*go
@cry %(id)d
#ナレーション
%(name)sが すがたを あらわした！
@battle %(id)d %(lv)d
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
@jump fin
*caught
#ナレーション
%(name)sを つかまえた！
#{player}
こんどこそ、いっしょに まいりましょう！
@jump fin
*beat
#ナレーション
%(name)sは しずかに さっていった……。\\nまた しらべれば あえそうだ。
@jump fin
*lost
#ナレーション
……めを さますと、きずは すっかり なおっていた。
@heal
*fin
"""

SCRIPTS = {
    'post_nanairodori.txt': """// 1すいどうの しま：にじの とり ナナイロドリ（Lv60。クリア後）
//   つかまえるまで きえない（たおしても また たたかえる）
#ナレーション
しまの うえに ちいさな にじが かかっている……
#{player}
まあ……きれい。\\nあめも ふっていないのに、ふしぎ ですわね。
#ナレーション
にじの なかから なないろの つばさが まいおりた！
@battle 118 60
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
にじは まだ しずかに かがやいている……
@jump fin
*caught
@on nanairodori_done
#ナレーション
にじの とり ナナイロドリを つかまえた！
#{player}
みた ひとには いいことが おこる……。\\nふふ、もう おこって しまいましたわ。
@jump fin
*beat
#ナレーション
ナナイロドリは にじの なかへ かえっていった……
#ナレーション
にじは まだ きえていない。\\nしらべれば また あえそうだ。
@jump fin
*lost
#ナレーション
……めを さますと なないろの ひかりが\\nからだを あたたかく つつんで いた。
@heal
*fin
""",
    'post_orochimaru.txt': """// イワネの どうくつ B1F：ぬまの りゅう オロチマル（Lv60。クリア後）
//   つかまえるまで きえない（たおしても また たたかえる）
#ナレーション
どくの ぬまが ぶくぶくと あわだっている……
#{player}
まえに きた ときは、こんな ぬま\\nありませんでした わよね……？
#ナレーション
ぬまの そこから いくつもの くびが もちあがった！
@battle 119 60
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
おおきな かげは ぬまの そこで こちらを みている……
@jump fin
*caught
@on orochimaru_done
#ナレーション
ぬまの りゅう オロチマルを つかまえた！
#{player}
くびが たくさん……。\\nなでる ては ふたつしか ありませんのに、こまりましたわ。
@jump fin
*beat
#ナレーション
オロチマルは ぬまの そこへ しずんでいった……
#ナレーション
ぬまは まだ あわだっている。\\nしらべれば また あえそうだ。
@jump fin
*lost
#ナレーション
……きが つくと ぬまの そとに ねかされていた。\\nきずは すっかり なおっている。
@heal
*fin
""",
    'post_amaterios.txt': """// チャンピオンロード 2F：たいようの りゅうじん アマテリオス（Lv70。クリア後）
//   つかまえるまで きえない（たおしても また たたかえる）
#ナレーション
おおきな いわの とびらが たっている。\\nすきまから まぶしい ひかりが もれている……
#{player}
どうくつの なかなのに、\\nおひさまの においが しますわ……。
#ナレーション
ゴゴゴゴゴ……\\nいわの とびらが ゆっくりと ひらいていく！
#ナレーション
くらやみが きえて、\\nたいようを せおった りゅうが めを さました！
@battle 150 70
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
いわの とびらは しずかに とじた。\\nひかりは まだ もれている……
@jump fin
*caught
@on amaterios_done
#ナレーション
たいようの りゅうじん アマテリオスを つかまえた！
#{player}
あたたかい……。\\nこれからは いっしょに あさを むかえましょうね。
@jump fin
*beat
#ナレーション
アマテリオスは いわの とびらの おくへ もどっていった……
#ナレーション
ひかりは まだ きえていない。\\nしらべれば また あえそうだ。
@jump fin
*lost
#ナレーション
……めを さますと、あさひの ような ひかりが\\nからだを つつんで いた。
@heal
*fin
""",
    'post_hinokagura.txt': """// 15ばんどうろ：まつりの ひの かみ ヒノカグラ（Lv60。クリア後）
//   つかまえるまで きえない（たおしても また たたかえる）
#ナレーション
だれも いないのに、かがりびが もえている……
#{player}
どこからか たいこの おとが……。\\nこんな ところで おまつり かしら？
#ナレーション
ドン！　ドドン！\\nほのおの なかから おおきな かげが とびだした！
@cry 147
@battle 147 60
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
かがりびは まだ パチパチと もえている……
@jump fin
*caught
@on hinokagura_done
#ナレーション
まつりの ひの かみ ヒノカグラを つかまえた！
#{player}
あなたが いれば、ふゆの よるも ぽかぽか ですわね。\\nこんど いっしょに おまつりへ まいりましょう！
@jump fin
*beat
#ナレーション
ヒノカグラは かがりびの なかへ かえっていった……
#ナレーション
しらべれば また あえそうだ。
@jump fin
*lost
#ナレーション
……めを さますと、あたたかい ひの そばに\\nねかされて いた。
@heal
*fin
""",
    'post_wadatsumina.txt': """// 2すいどうの しま：うみの かみ ワダツミナ（Lv60。クリア後）
//   つかまえるまで きえない（たおしても また たたかえる）
#ナレーション
しまの まんなかに おおきな かいがらが おちている。
#{player}
みみを あてると、うみの おとが……。\\nあら？　だれかが うたって いますわ。
#ナレーション
ザバァァァン！\\nたかい なみの むこうから うみの かみが あらわれた！
@cry 148
@battle 148 60
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
かいがらから しずかな なみの おとが きこえる……
@jump fin
*caught
@on wadatsumina_done
#ナレーション
うみの かみ ワダツミナを つかまえた！
#{player}
なんて おおらかな おかた……。\\nこれからは ひろい うみを いっしょに わたりましょう。
@jump fin
*beat
#ナレーション
ワダツミナは ふかい うみへ かえっていった……
#ナレーション
しらべれば また あえそうだ。
@jump fin
*lost
#ナレーション
……めを さますと、すなはまに ねかされていた。\\nなみの おとが やさしく きこえる。
@heal
*fin
""",
    'post_mikazuchio.txt': """// 12ばんどうろ：かみなりの とらの かみ ミカヅチオー（Lv60。クリア後）
//   つかまえるまで きえない（たおしても また たたかえる）
#ナレーション
じめんに ふるい つるぎが ささっている。\\nバチバチと ひばなが ちっている……
#{player}
そらは はれて いますのに、\\nかみなりの においが しますわ……。
#ナレーション
ピシャァァァン！\\nいなずまと ともに とらの かみが まいおりた！
@cry 149
@battle 149 60
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
つるぎは まだ バチバチと ひかっている……
@jump fin
*caught
@on mikazuchio_done
#ナレーション
かみなりの とらの かみ ミカヅチオーを つかまえた！
#{player}
おみごとな けんさばき でしたわ！\\nわたくしにも おけいこを つけて くださいな。
@jump fin
*beat
#ナレーション
ミカヅチオーは いなずまに のって さっていった……
#ナレーション
しらべれば また あえそうだ。
@jump fin
*lost
#ナレーション
……めを さますと、かみなりは やんでいた。\\nきずも すっかり なおっている。
@heal
*fin
""",
    'post_furasupa.txt': """// 4ばんどうろ：めんの うずの かみ フラスパー（Lv65。クリア後）
//   つかまえるまで きえない（たおしても また たたかえる）
#ナレーション
のはらの まんなかに、ゆげの たつ おさらが おいてある……
#{player}
まあ、できたての スパゲッティ！\\nこんな ところに どなたの おひるごはん かしら？
#ナレーション
くるくる……　くるくるくる……！\\nめんが ひとりでに うずを まきはじめた！
#ナレーション
うずの なかから まぼろしの かみが すがたを あらわした！
@cry 121
@battle 121 65
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
おさらからは まだ おいしそうな ゆげが たっている……
@jump fin
*caught
@on furasupa_done
#ナレーション
めんの うずの かみ フラスパーを つかまえた！
#{player}
ふしぎな うででしたわ……。\\nこんやは スパゲッティに いたしましょう。
@jump fin
*beat
#ナレーション
フラスパーは めんの うずに まかれて きえていった……
#ナレーション
しらべれば また あえそうだ。
@jump fin
*lost
#ナレーション
……しあわせな ゆめを みていた きがする。\\nめを さますと、おなかも げんきも いっぱいだ。
@heal
*fin
""",
    'post_zucchi.txt': """// 14ばんどうろ：きかいの かみ ズッチ（Lv65。クリア後）
//   つかまえるまで きえない（たおしても また たたかえる）
#ナレーション
こわれた きかいと ふるい かなづちが おいてある。
#{player}
だれかが なおしかけて いるのかしら？
#ナレーション
カン！　カン！　カン！\\nかなづちが ひとりでに うごいて、きかいを なおしていく！
#ナレーション
ものづくりを みまもる かみが めを さました！
@cry 122
@battle 122 65
@if battle_result == 3 caught
@if battle_result == 1 beat
@if battle_result == 0 lost
#ナレーション
カン……　カン……　と ちいさな おとが きこえる……
@jump fin
*caught
@on zucchi_done
#ナレーション
きかいの かみ ズッチを つかまえた！
#{player}
なんでも なおせるなんて すてき！\\nこんど わたくしの ティーポットも みて くださいな。
@jump fin
*beat
#ナレーション
ズッチは トンテンカンと おとを たてて さっていった……
#ナレーション
しらべれば また あえそうだ。
@jump fin
*lost
#ナレーション
……めを さますと、きずが きれいに なおされていた。\\nとおくで かなづちの おとが きこえる。
@heal
*fin
""",
}


def write_text(path, text):
    with open(path, 'wb') as f:
        f.write(text.replace('\n', '\r\n').encode('cp932'))


def write_events():
    with open(EVENT, 'rb') as f:
        lines = f.read().decode('cp932').replace('\r\n', '\n').split('\n')
    if MARK in lines:
        cut = lines.index(MARK)
        rest = lines[cut + 1:]
        nxt = next((i for i, l in enumerate(rest) if l.startswith('# ---- ')), len(rest))
        lines = lines[:cut] + rest[nxt:]
    while lines and lines[-1] == '':
        lines.pop()
    lines.append(MARK)
    for eid, stage, x, y, cond, script, image in LEGENDS:
        lines.append('%d,%d,%d,%d,ACTION,%s,%s,0,%s' % (eid, stage, x, y, cond, STORY + script, IMAGE + image))
    for eid, stage, x, y, done, mon, lv, image, place, name in REMATCH:
        path = STORY + 'again_%d.txt' % mon
        write_text(path, REMATCH_SCRIPT % {'name': name, 'lv': lv, 'place': place, 'id': mon})
        lines.append('%d,%d,%d,%d,ACTION,trainer_105_won&%s&!caught_%d,%s,0,%s' % (eid, stage, x, y, done, mon, path, IMAGE + image))
    write_text(EVENT, '\n'.join(lines) + '\n')


def draw_images():
    from PIL import Image

    # にじ（7色の アーチと 雲）
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    px = im.load()
    colors = [(232, 72, 72), (245, 146, 60), (250, 220, 80), (96, 196, 96), (80, 160, 235), (80, 96, 200), (150, 90, 200)]
    for y in range(27):
        for x in range(32):
            r = ((x - 15.5) ** 2 + (y - 23) ** 2) ** 0.5
            i = int((15.6 - r) // 1.25)
            if 0 <= i < 7 and r <= 15.6:
                px[x, y] = colors[i] + (255,)
    for cx in (4.5, 26.5):
        for y in range(20, 32):
            for x in range(32):
                d = min(((x - cx - dx) ** 2 + (y - cy) ** 2) ** 0.5 - r
                        for dx, cy, r in ((-2, 27, 2.6), (2, 27, 2.6), (0, 25, 3.2)))
                if d <= 0:
                    px[x, y] = (255, 255, 255, 255) if y < 27 else (214, 226, 242, 255)
                elif d <= 1:
                    px[x, y] = (130, 156, 196, 255)
    im.save(IMAGE + 'rainbow.png')

    # はる・あきの けはい（ひかりの 玉の まわりを 花びら／もみじが まわる）
    for name, glow, leaf in (('aura_spring.png', (255, 214, 232), (250, 130, 170)), ('aura_autumn.png', (255, 236, 180), (226, 96, 40))):
        im = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
        px = im.load()
        for y in range(32):
            for x in range(32):
                d = ((x - 15.5) ** 2 + (y - 16) ** 2) ** 0.5
                if d < 8:
                    px[x, y] = ((255, 255, 255) if d < 3.5 else glow) + (255 if d < 5.5 else 190,)
        for cx, cy in ((15, 3), (26, 8), (28, 20), (19, 28), (7, 26), (3, 15), (6, 6)):
            for dx, dy in ((0, 0), (1, 0), (0, 1), (1, 1), (2, 1), (1, 2)):
                if 0 <= cx + dx < 32 and 0 <= cy + dy < 32:
                    px[cx + dx, cy + dy] = (leaf if dx + dy < 2 else tuple(int(v * 0.72) for v in leaf)) + (255,)
        im.save(IMAGE + name)

    def polygon_icon(name, draw):
        # 4ばいで かいて ちいさく する のではなく、そのまま ドットで かいて くろい ふちを つける
        from PIL import ImageDraw
        im = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
        draw(ImageDraw.Draw(im))
        src, px = im.copy().load(), im.load()
        for y in range(32):
            for x in range(32):
                if src[x, y][3] == 0 and any(0 <= x + a < 32 and 0 <= y + b < 32 and src[x + a, y + b][3] == 255
                                             for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    px[x, y] = (16, 12, 20, 255)
        im.save(IMAGE + name)

    # まつりの かがりび
    def fire(d):
        for x0, x1 in ((6, 20), (25, 11), (15, 15)):
            d.line([(x0, 30), (x1, 19)], fill=(120, 78, 48), width=2)
        d.polygon([(6, 16), (25, 16), (22, 22), (9, 22)], fill=(86, 80, 92)); d.line([(7, 17), (24, 17)], fill=(140, 134, 150))
        d.polygon([(8, 15), (6, 9), (10, 11), (12, 3), (16, 8), (19, 1), (21, 9), (25, 7), (23, 15)], fill=(228, 62, 40))
        d.polygon([(11, 15), (10, 11), (13, 12), (15, 6), (18, 11), (20, 8), (21, 15)], fill=(250, 150, 50))
        d.polygon([(13, 15), (15, 11), (17, 13), (18, 12), (19, 15)], fill=(255, 236, 140))
    polygon_icon('matsuri_fire.png', fire)

    # うみの うたが きこえる かいがら
    def shell(d):
        d.polygon([(3, 17), (5, 9), (11, 4), (20, 4), (27, 9), (29, 17), (19, 27), (13, 27)], fill=(246, 206, 214))
        d.polygon([(22, 6), (27, 9), (29, 17), (19, 27), (17, 27)], fill=(222, 160, 182))
        for x, y in ((6, 9), (11, 5), (16, 4), (21, 5), (26, 9)):
            d.line([(16, 26), (x, y)], fill=(190, 116, 148))
        d.rectangle([12, 26, 20, 29], fill=(232, 182, 198)); d.line([(8, 10), (6, 15)], fill=(255, 246, 248))
        d.ellipse([13, 15, 19, 21], fill=(236, 246, 255)); d.point([(15, 17), (14, 17)], fill=(255, 255, 255)); d.arc([13, 15, 19, 21], 0, 120, fill=(150, 190, 226))
    polygon_icon('shinju_bell.png', shell)

    # じめんに ささった かみなりの つるぎ
    def sword(d):
        d.ellipse([6, 25, 25, 31], fill=(126, 94, 66)); d.ellipse([9, 25, 20, 28], fill=(160, 124, 88))
        d.polygon([(13, 11), (18, 11), (18, 27), (13, 27)], fill=(206, 222, 240)); d.line([(17, 11), (17, 27)], fill=(136, 158, 196)); d.line([(14, 11), (14, 26)], fill=(255, 255, 255))
        d.rectangle([8, 9, 23, 11], fill=(226, 184, 70)); d.rectangle([14, 2, 17, 9], fill=(70, 60, 120)); d.line([(14, 4), (17, 4)], fill=(150, 140, 210)); d.line([(14, 7), (17, 7)], fill=(150, 140, 210))
        d.line([(5, 13), (9, 17), (6, 19), (10, 23)], fill=(255, 230, 90)); d.line([(27, 12), (22, 16), (26, 19), (21, 23)], fill=(255, 230, 90))
    polygon_icon('thunder_sword.png', sword)

    # ゆげの たつ スパゲッティ
    def pasta(d):
        d.ellipse([2, 17, 29, 30], fill=(206, 214, 232)); d.ellipse([2, 16, 29, 28], fill=(246, 248, 255)); d.ellipse([5, 18, 26, 26], fill=(222, 228, 242))
        d.ellipse([6, 12, 25, 25], fill=(226, 170, 70)); d.ellipse([7, 12, 24, 23], fill=(250, 208, 106))
        for k in range(4):
            d.arc([8 + k * 2, 13 + k, 23 - k * 2, 23 - k], 20 + k * 50, 250 + k * 50, fill=(206, 146, 54))
        d.ellipse([11, 9, 20, 16], fill=(208, 60, 44)); d.ellipse([12, 9, 17, 13], fill=(236, 104, 76))
        d.point([(17, 10), (18, 10), (18, 11)], fill=(90, 170, 80))
        for x in (9, 16, 22):
            d.line([(x, 7), (x + 1, 5), (x, 3), (x + 1, 1)], fill=(255, 255, 255))
    polygon_icon('pasta_plate.png', pasta)

    # こわれた きかいと かなづち
    def machine(d):
        d.rectangle([4, 15, 24, 29], fill=(132, 146, 162)); d.rectangle([4, 15, 24, 17], fill=(184, 198, 212)); d.rectangle([21, 18, 24, 29], fill=(96, 108, 126))
        for a, b in ((11, 20), (7, 24), (15, 24), (11, 28), (8, 21), (14, 21), (8, 27), (14, 27)):
            d.rectangle([a, b - 1, a + 1, b], fill=(226, 176, 72))
        d.ellipse([7, 20, 16, 28], fill=(226, 176, 72)); d.ellipse([10, 23, 13, 25], fill=(70, 70, 84))
        d.rectangle([19, 20, 20, 21], fill=(230, 70, 60)); d.rectangle([19, 24, 20, 25], fill=(110, 210, 130))
        d.line([(7, 15), (8, 11), (5, 9), (8, 6)], fill=(214, 140, 70))
        d.line([(19, 13), (27, 5)], fill=(164, 108, 62), width=3)
        d.polygon([(12, 8), (18, 3), (24, 12), (18, 16)], fill=(98, 106, 126)); d.line([(13, 8), (18, 4)], fill=(170, 180, 200))
    polygon_icon('old_machine.png', machine)

    # おにの しるし（あかい 円と つの）
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    px = im.load()
    for y in range(32):
        for x in range(32):
            d = ((x - 15.5) ** 2 + ((y - 18) * 1.35) ** 2) ** 0.5
            if 11.5 <= d <= 14.5:
                px[x, y] = (200, 30, 40, 255) if d < 13.4 else (110, 12, 24, 255)
            elif d < 11.5:
                px[x, y] = (60, 10, 22, 170)
    for x0, s in ((9, 1), (22, -1)):
        for k in range(9):
            for w in range(max(1, 4 - k // 2)):
                px[x0 - s * (k // 3) + s * w, 16 - k] = (236, 84, 60, 255)
    for x, y in ((11, 18), (12, 19), (13, 19), (20, 18), (19, 19), (18, 19)):
        px[x, y] = (255, 210, 90, 255)
    im.save(IMAGE + 'oni_mark.png')

    # どくの ぬま（あわと、のぞく 目）
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    px = im.load()
    for y in range(32):
        for x in range(32):
            e = ((x - 15.5) / 15.5) ** 2 + ((y - 19) / 11.0) ** 2
            if e <= 1:
                px[x, y] = (58, 30, 74, 255) if e > 0.80 else (112, 60, 140, 255) if e > 0.45 else (84, 42, 110, 255)
    for cx, cy, r in ((7, 17, 2.3), (25, 21, 2.3), (10, 24, 1.5), (22, 13, 1.5)):
        for y in range(32):
            for x in range(32):
                d = ((x - cx) ** 2 + (y - cy) ** 2) ** 0.5
                if d <= r:
                    px[x, y] = (186, 130, 210, 255)
        px[int(cx - 1), int(cy - 1)] = (240, 220, 250, 255)
    for x0 in (12, 18):
        for x in range(x0, x0 + 3):
            px[x, 18] = px[x, 19] = (250, 214, 70, 255)
        px[x0 + 1, 18] = px[x0 + 1, 19] = (40, 16, 30, 255)
    im.save(IMAGE + 'swamp.png')

    # いわの とびら（すきまから ひかりが もれている）
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    px = im.load()
    for y in range(1, 32):
        for x in range(32):
            # うえが まるい いわ
            e = ((x - 15.5) / 15.5) ** 2 + ((y - 15) / 14.0) ** 2 if y < 15 else ((x - 15.5) / 15.5) ** 4
            if e > 1:
                continue
            d = abs(x - 15.5 - (0, 1, 1, 0, -1, -1)[y // 3 % 6])        # すきまからの きょり
            if e > 0.80 or y == 31:
                c = (40, 34, 44)
            elif d < 1.5:
                c = (255, 255, 232)
            elif d < 2.5:
                c = (255, 222, 96)
            elif d < 3.5:
                c = (232, 150, 52)
            elif x < 15:
                c = (164, 154, 150) if y < 12 and x > 5 else (138, 128, 128) if x > 3 else (112, 102, 106)
            else:
                c = (126, 116, 118) if x < 25 else (98, 88, 96)
            if d >= 3.5 and e <= 0.80 and (x * 7 + y * 13) % 41 == 0:
                c = (92, 82, 90)
            px[x, y] = c + (255,)
    # しめなわ と かみの かざり
    for x in range(2, 30):
        y0 = 11 + int(2.4 * (1 - ((x - 15.5) / 14.0) ** 2) + 0.5)
        for k in range(3):
            px[x, y0 + k] = (236, 212, 150, 255) if (x + k) % 4 else (170, 128, 70, 255)
        px[x, y0 + 3] = (84, 58, 40, 255)
    for x0 in (7, 22):
        for x, y in ((0, 0), (1, 0), (2, 0), (1, 1), (2, 1), (0, 2), (1, 2), (0, 3), (1, 3), (1, 4), (2, 4)):
            px[x0 + x, 17 + y] = (250, 250, 255, 255)
    im.save(IMAGE + 'iwato.png')


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    for name, text in SCRIPTS.items():
        write_text(STORY + name, text)
    write_events()
    draw_images()
    print('ok')
