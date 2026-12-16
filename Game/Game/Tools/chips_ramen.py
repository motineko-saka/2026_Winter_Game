# -*- coding: utf-8 -*-
# セトカシティの ラーメン屋の チップ（make_ramen.py から 呼ばれる）
#   Data/Image/Map/mapchip_ramen.png ＝ mapchip1.png の うしろ（1940〜）に 足した もの。セトカシティ（外）と 店の 中で つかう
#   32×32 の ドットで かいて 2ばいに する。ゆげの コマは mapanim.png の 274 から あと
import random

from PIL import Image, ImageDraw, ImageFont

S = 32
BASE = 1940
ANIM_BASE = 274
EXT = BASE                      # 5×4：外の 建物
WALL = BASE + 20                # 12×2：中の かべ（おしながき）
COUNTER = BASE + 44             # 8×1：カウンター
STOOL, FLOOR, FLOOR2, KITCHEN = range(BASE + 52, BASE + 56)
POT_T, POT_B, FRIDGE_T, FRIDGE_B, SINK_T, SINK_B = range(BASE + 56, BASE + 62)
TABLE_L, TABLE_R = BASE + 62, BASE + 63
ROWS = (BASE + 70) // 10
OUT = (40, 24, 24)
RED, RED2 = (206, 48, 40), (150, 28, 30)
WOOD, WOOD2 = (150, 96, 56), (110, 66, 40)
CREAM = (250, 238, 208)
FONT = 'Data/Font/PixelMplus12-Regular.ttf'


def sh(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c[:3])


def text(img, x, y, s, c, size=12):
    d = ImageDraw.Draw(img)
    d.fontmode = '1'
    d.text((x, y), s, font=ImageFont.truetype(FONT, size), fill=c)


def bowl(d, x, y):
    """どんぶり（はば 14）"""
    d.ellipse([x, y, x + 14, y + 6], fill=CREAM, outline=OUT)
    d.ellipse([x + 2, y + 1, x + 12, y + 5], fill=(214, 140, 62))
    d.line([(x + 3, y + 3), (x + 8, y + 3)], fill=(250, 220, 120))
    d.rectangle([x + 8, y + 2, x + 10, y + 3], fill=(150, 80, 60))
    d.point([(x + 5, y + 2), (x + 6, y + 4)], fill=(90, 170, 80))
    d.polygon([(x, y + 4), (x + 14, y + 4), (x + 11, y + 10), (x + 3, y + 10)], fill=RED, outline=OUT)
    d.line([(x + 2, y + 6), (x + 12, y + 6)], fill=CREAM)


def ext_pic():
    W, H = 5 * S, 4 * S
    img = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rectangle([118, 4, 130, 30], fill=(150, 150, 158), outline=OUT)           # えんとつ
    d.rectangle([115, 2, 133, 7], fill=(120, 120, 130), outline=OUT)
    d.polygon([(2, 50), (16, 18), (143, 18), (157, 50)], fill=(70, 66, 80), outline=OUT)   # かわら屋根
    for i, y in enumerate(range(22, 50, 7)):
        k = (y - 18) / 32
        x0, x1 = int(16 - 14 * k), int(143 + 14 * k)
        d.line([(x0, y), (x1, y)], fill=(46, 42, 56))
        for x in range(x0 + 4 + (i % 2) * 5, x1 - 2, 10):
            d.line([(x, y + 1), (x, y + 5)], fill=(50, 46, 60))
            d.point((x + 3, y + 2), fill=(112, 106, 124))
    d.rectangle([14, 15, 145, 19], fill=(96, 90, 108), outline=OUT)
    d.rectangle([0, 48, 159, 53], fill=WOOD2, outline=OUT)
    d.rectangle([6, 53, 153, 124], fill=CREAM, outline=OUT)                      # かべ
    for x in (6, 46, 108, 149):
        d.rectangle([x, 53, x + 4, 124], fill=WOOD, outline=OUT)
    d.rectangle([6, 108, 153, 124], fill=WOOD2, outline=OUT)
    for x in range(10, 152, 8):
        d.line([(x, 109), (x, 123)], fill=sh(WOOD2, 0.8))
    for x in (15, 118):                                                         # まど
        d.rectangle([x, 76, x + 26, 100], fill=WOOD2, outline=OUT)
        d.rectangle([x + 2, 78, x + 24, 98], fill=(255, 226, 150))
        d.line([(x + 13, 78), (x + 13, 98)], fill=WOOD2)
        d.line([(x + 2, 88), (x + 24, 88)], fill=WOOD2)
        d.line([(x + 4, 85), (x + 9, 80)], fill=(255, 250, 220))
    d.rectangle([50, 72, 109, 125], fill=OUT)                                    # 引き戸
    for x in (51, 80):
        d.rectangle([x, 73, x + 28, 124], fill=WOOD, outline=WOOD2)
        d.rectangle([x + 4, 88, x + 24, 108], fill=(255, 226, 150), outline=WOOD2)
        d.line([(x + 14, 88), (x + 14, 108)], fill=WOOD2)
        d.line([(x + 4, 98), (x + 24, 98)], fill=WOOD2)
    d.rectangle([46, 70, 113, 73], fill=WOOD2, outline=OUT)                      # のれん
    for i, ch in enumerate('らーめん'):
        x = 48 + i * 16
        d.polygon([(x, 73), (x + 15, 73), (x + 15, 92), (x + 8, 94), (x, 92)], fill=RED, outline=RED2)
        text(img, x + 2, 76, ch, CREAM)
    d = ImageDraw.Draw(img)
    d.rectangle([26, 40, 133, 66], fill=OUT)                                     # かんばん
    d.rectangle([27, 41, 132, 65], fill=CREAM)
    d.rectangle([29, 43, 130, 63], fill=RED)
    text(img, 57, 47, 'ラーメン', (255, 244, 190))
    d = ImageDraw.Draw(img)
    bowl(d, 35, 49)
    bowl(d, 111, 49)
    for x in (33, 120):                                                         # あかちょうちん
        d.line([(x + 3, 53), (x + 3, 57)], fill=OUT)
    for x in (2, 147):
        d.line([(x + 5, 53), (x + 5, 58)], fill=OUT)
        d.rectangle([x + 2, 57, x + 8, 59], fill=OUT)
        d.ellipse([x, 59, x + 10, 77], fill=(236, 70, 48), outline=OUT)
        for y in (63, 67, 71):
            d.line([(x + 1, y), (x + 9, y)], fill=RED2)
        d.line([(x + 3, 62), (x + 3, 73)], fill=(255, 150, 110))
        d.rectangle([x + 2, 76, x + 8, 78], fill=OUT)
    d.rectangle([44, 124, 115, 127], fill=(150, 150, 158), outline=OUT)
    return img


MENU = ['ラーメン', 'チャーシュー', 'つけめん', 'ぎょうざ', 'ライス', 'マシマシ']


def wall_pic():
    W, H = 12 * S, 2 * S
    img = Image.new('RGBA', (W, H), (236, 214, 170, 255))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, W, 4], fill=WOOD2)
    d.line([(0, 5), (W, 5)], fill=OUT)
    for x in range(0, W, 24):
        d.line([(x, 6), (x, 44)], fill=(224, 200, 154))
    for i, m in enumerate(MENU):                                                # おしながき（たて書きの 紙）
        x = 18 + i * 30
        d.rectangle([x, 9, x + 15, 45], fill=(255, 252, 236), outline=WOOD2)
        d.rectangle([x, 9, x + 15, 12], fill=RED)
        for k in range(min(6, len(m))):
            d.line([(x + 5, 16 + k * 4), (x + 10, 16 + k * 4)], fill=OUT)
            d.line([(x + 7, 15 + k * 4), (x + 8, 18 + k * 4)], fill=OUT)
    d.rectangle([206, 8, 310, 34], fill=RED2, outline=OUT)                        # 店の おきて
    d.rectangle([208, 10, 308, 32], fill=RED)
    text(img, 216, 15, 'ロットを まもる', CREAM)
    d = ImageDraw.Draw(img)
    d.ellipse([330, 10, 354, 34], fill=CREAM, outline=OUT)                        # 時計
    d.line([(342, 22), (342, 14)], fill=OUT)
    d.line([(342, 22), (348, 25)], fill=OUT)
    d.rectangle([0, 46, W, H], fill=WOOD)
    d.line([(0, 46), (W, 46)], fill=OUT)
    for x in range(0, W, 8):
        d.line([(x, 48), (x, H)], fill=WOOD2)
    d.rectangle([0, H - 2, W, H], fill=OUT)
    return img


def counter_pic():
    W = 8 * S
    img = Image.new('RGBA', (W, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 4, W - 1, 14], fill=(206, 150, 92), outline=OUT)
    d.line([(1, 5), (W - 2, 5)], fill=(236, 188, 130))
    d.rectangle([0, 14, W - 1, 31], fill=RED2, outline=OUT)
    for x in range(8, W - 8, 16):
        d.rectangle([x, 18, x + 9, 27], outline=(206, 84, 64))
    d.rectangle([0, 29, W - 1, 31], fill=OUT)
    for x in (42, 196):
        bowl(d, x, 1)
    for x in (78, 170, 234):                                                    # はし立て・ちょうみりょう
        d.rectangle([x, 4, x + 4, 10], fill=(60, 60, 70), outline=OUT)
        for k in (0, 2, 4):
            d.line([(x + k, 0), (x + k, 4)], fill=(236, 188, 130))
        d.rectangle([x + 8, 3, x + 11, 10], fill=(226, 60, 40), outline=OUT)
    return img


def small():
    """小さな もの：(番号 → 絵)"""
    P = {}

    def new():
        i = Image.new('RGBA', (S, S), (0, 0, 0, 0))
        return i, ImageDraw.Draw(i)
    i, d = new()
    d.ellipse([7, 23, 24, 30], fill=(0, 0, 0, 70))
    for x in (10, 20):
        d.line([(x, 14), (x, 27)], fill=(120, 120, 130), width=2)
    d.ellipse([7, 6, 24, 16], fill=RED2, outline=OUT)
    d.ellipse([7, 4, 24, 13], fill=RED, outline=OUT)
    d.arc([10, 5, 21, 11], 180, 270, fill=(250, 130, 110))
    P[STOOL] = i
    for n, c, a in ((FLOOR, (196, 178, 150), 3), (FLOOR2, (182, 162, 134), 4), (KITCHEN, (176, 186, 190), 5)):
        i, d = new()
        d.rectangle([0, 0, 31, 31], fill=c)
        r = random.Random(a)
        for _ in range(20):
            d.point((r.randrange(32), r.randrange(32)), fill=sh(c, r.choice((0.93, 1.06))))
        if n == KITCHEN:
            for q in (0, 16):
                d.line([(0, q), (31, q)], fill=sh(c, 0.84))
                d.line([(q, 0), (q, 31)], fill=sh(c, 0.84))
        else:
            d.line([(0, 31), (31, 31)], fill=sh(c, 0.84))
            d.line([(31, 0), (31, 31)], fill=sh(c, 0.84))
        P[n] = i
    for k, (t, b) in enumerate(((FRIDGE_T, FRIDGE_B), (SINK_T, SINK_B))):
        big = Image.new('RGBA', (32, 64), (0, 0, 0, 0))
        d = ImageDraw.Draw(big)
        if k == 0:
            d.rectangle([3, 6, 28, 60], fill=(206, 212, 220), outline=OUT)
            d.line([(4, 28), (27, 28)], fill=OUT)
            for y in (14, 34):
                d.rectangle([23, y, 24, y + 8], fill=(120, 126, 136))
            d.line([(5, 8), (5, 58)], fill=(240, 244, 248))
        else:
            d.rectangle([0, 34, 31, 60], fill=(170, 176, 186), outline=OUT)
            d.rectangle([4, 37, 27, 46], fill=(96, 150, 190), outline=OUT)
            d.line([(16, 26), (16, 36)], fill=(120, 126, 136), width=2)
            d.line([(16, 26), (21, 26)], fill=(120, 126, 136), width=2)
            for x in (3, 9, 24):
                d.ellipse([x, 20, x + 8, 34], fill=CREAM, outline=OUT)
        P[t], P[b] = big.crop((0, 0, 32, 32)), big.crop((0, 32, 32, 64))
    big = Image.new('RGBA', (64, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    d.ellipse([3, 23, 60, 31], fill=(0, 0, 0, 70))
    for x in (8, 52):
        d.rectangle([x, 16, x + 3, 28], fill=WOOD2, outline=OUT)
    d.rectangle([3, 5, 60, 18], fill=(206, 150, 92), outline=OUT)
    d.line([(4, 6), (59, 6)], fill=(236, 188, 130))
    bowl(d, 12, 5)
    bowl(d, 38, 6)
    P[TABLE_L], P[TABLE_R] = big.crop((0, 0, 32, 32)), big.crop((32, 0, 64, 32))
    return P


def pot(f, up):
    """ずんどう なべと ゆげ（2だん）"""
    big = Image.new('RGBA', (32, 64), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    d.rectangle([0, 50, 31, 61], fill=(84, 84, 96), outline=OUT)
    for x in (6, 14, 22):
        d.polygon([(x, 54), (x + 2, 49 - (f + x) % 3), (x + 4, 54)], fill=(90, 170, 255))
    d.rectangle([4, 28, 27, 51], fill=(190, 196, 206), outline=OUT)
    d.line([(6, 30), (6, 49)], fill=(236, 240, 246))
    d.rectangle([1, 34, 4, 38], fill=(120, 126, 136), outline=OUT)
    d.rectangle([27, 34, 30, 38], fill=(120, 126, 136), outline=OUT)
    d.ellipse([4, 24, 27, 33], fill=(150, 156, 166), outline=OUT)
    d.ellipse([6, 25, 25, 31], fill=(226, 176, 104))
    d.line([(9, 28), (18, 28)], fill=(250, 226, 160))
    for k, x in enumerate((9, 16, 23)):
        o = (f + k) % 4
        y = 20 - o * 4
        s = (-1, 0, 1, 0)[o]
        d.line([(x + s, y), (x - s, y - 5), (x + s, y - 9)], fill=(255, 255, 255, 200 - o * 35), width=2)
    return big.crop((0, 0, 32, 32) if up else (0, 32, 32, 64))


def sofa(sleep):
    """本部 B2Fの ソファ（64×32）。sleep なら ズボラが ねている"""
    img = Image.new('RGBA', (64, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    c, c2 = (120, 60, 130), (86, 38, 98)
    d.ellipse([2, 25, 61, 31], fill=(0, 0, 0, 80))
    d.rounded_rectangle([3, 5, 60, 22], 4, fill=c2, outline=OUT)
    d.line([(32, 7), (32, 18)], fill=OUT)
    d.line([(7, 7), (29, 7)], fill=c)
    d.line([(35, 7), (57, 7)], fill=c)
    d.rounded_rectangle([6, 16, 57, 27], 3, fill=c, outline=OUT)
    d.line([(8, 17), (55, 17)], fill=sh(c, 1.3))
    for x in (1, 54):
        d.rounded_rectangle([x, 11, x + 8, 28], 3, fill=sh(c, 1.1), outline=OUT)
    if sleep:
        hair, skin = (196, 180, 226), (250, 218, 196)
        d.rounded_rectangle([22, 13, 52, 23], 4, fill=(44, 40, 54), outline=OUT)   # からだ（パーカー）
        d.line([(26, 15), (46, 15)], fill=(86, 80, 104))
        d.rectangle([47, 17, 55, 22], fill=(60, 56, 74), outline=OUT)
        d.ellipse([7, 6, 25, 23], fill=hair, outline=OUT)                          # あたま
        d.ellipse([12, 11, 24, 22], fill=skin)
        d.polygon([(9, 9), (22, 8), (24, 13), (17, 11), (12, 15)], fill=hair)
        d.line([(15, 17), (17, 17)], fill=OUT)
        d.line([(20, 17), (22, 17)], fill=OUT)
        d.point([(18, 20), (19, 20)], fill=(190, 90, 90))
        for x, y, s in ((30, 8, 3), (36, 4, 4), (44, 0, 5)):                         # Zzz
            d.line([(x, y), (x + s, y), (x, y + s), (x + s, y + s)], fill=(220, 236, 255))
    return img


def build(src='Data/Image/Map/mapchip1.png', out='Data/Image/Map/mapchip_ramen.png', anim='Data/Image/Map/mapanim.png'):
    old = Image.open(src).convert('RGBA')
    img = Image.new('RGBA', (640, ROWS * 64), (0, 0, 0, 0))
    img.paste(old.crop((0, 0, 640, min(old.height, BASE // 10 * 64))), (0, 0))

    def put(sheet, n, pic):
        sheet.paste(pic.resize((64, 64), Image.NEAREST), (n % 10 * 64, n // 10 * 64))

    def grid(pic, first, w, h):
        for y in range(h):
            for x in range(w):
                put(img, first + y * w + x, pic.crop((x * S, y * S, x * S + S, y * S + S)))
    grid(ext_pic(), EXT, 5, 4)
    grid(wall_pic(), WALL, 12, 2)
    grid(counter_pic(), COUNTER, 8, 1)
    for n, pic in small().items():
        put(img, n, pic)
    frames, loops = [], []
    for n, up in ((POT_T, True), (POT_B, False)):
        pics = [pot(f, up) for f in range(4)]
        put(img, n, pics[0])
        loops.append('LOOP,%d,10,%s' % (n, ','.join(str(ANIM_BASE + len(frames) + i) for i in range(4))))
        frames += pics
    img.save(out)
    a = Image.open(anim).convert('RGBA')
    b = Image.new('RGBA', (640, max(a.height, (ANIM_BASE + len(frames) + 9) // 10 * 64)), (0, 0, 0, 0))
    b.paste(a, (0, 0))
    for i, pic in enumerate(frames):
        put(b, ANIM_BASE + i, pic)
    b.save(anim)
    for name, pic in (('sofa', sofa(False)), ('sofa_zubora', sofa(True))):
        pic.crop((0, 0, 32, 32)).save('Data/Image/Event/%s_l.png' % name)
        pic.crop((32, 0, 64, 32)).save('Data/Image/Event/%s_r.png' % name)
    door = EXT + 3 * 5 + 2
    blocked = [EXT + i for i in range(20) if EXT + i != door] + [WALL + i for i in range(24)] + [COUNTER + i for i in range(8)]
    blocked += [POT_B, FRIDGE_T, FRIDGE_B, SINK_B, TABLE_L, TABLE_R]
    return blocked, loops
