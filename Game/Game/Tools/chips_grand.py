# -*- coding: utf-8 -*-
# 大宮殿の「間」の チップ（make_grand_palace.py から 呼ばれる）
#   Data/Image/Map/mapchip_grand.png ＝ mapchip_musaho.png の うしろに 足した もの。1560 から あと（1つの 間に 50こ ずつ）
#   32×32 の ドットで かいて 2ばいに する（もとからの 宮殿の チップと おなじ ドットの 大きさ）
#   うごく もの（火・水・雲・星）の コマは mapanim.png の 190 から あと
import math
import random

from PIL import Image, ImageDraw

S = 32
BASE = 1560
STEP = 50
ANIM_BASE = 190
OUT = (34, 24, 34)

# 間の 番号 → 名前。1つの 間の 中の ならび
(FLOOR, FLOOR2, WALL_U, WALL_L, WIN_U, WIN_L, DRAPE_U, DRAPE_L, PIL_U, PIL_L, DOOR_U, DOOR_L, OPEN_U, OPEN_L, PROP_T, PROP_B, CHAN, CHAN_T, SMALL,
 CARPET, CARPET_T, CARPET_B, SEAL_U, SEAL_L) = range(24)
MEDAL = 30              # 30〜38：床の もんしょう（3×3）
THRONE = 40             # 40 上・41 下
GATE = 42               # 42・43 上、44・45 下：大広間の ひらいた 大とびら（2マスの はば。master だけ）
CLOTH = 46              # 46 上・47 下：まくだけ（大広間の かべに かさねる）
THEMES = ['homura', 'minamo', 'hayate', 'yumeno', 'master']

T = {
    'homura': dict(floor=(66, 46, 50), floor2=(82, 54, 54), line=(44, 30, 36), wall=(122, 40, 42), wall2=(94, 28, 34), trim=(240, 196, 92), cloth=(206, 52, 40), cloth2=(150, 28, 34), glow=(255, 150, 60), medal=(48, 30, 36), door=(120, 34, 34)),
    'minamo': dict(floor=(196, 226, 236), floor2=(176, 212, 228), line=(142, 186, 208), wall=(52, 112, 160), wall2=(36, 84, 130), trim=(236, 240, 246), cloth=(40, 160, 186), cloth2=(24, 112, 146), glow=(120, 220, 250), medal=(30, 78, 126), door=(38, 92, 140)),
    'hayate': dict(floor=(236, 240, 232), floor2=(220, 232, 220), line=(190, 208, 194), wall=(126, 186, 160), wall2=(92, 154, 130), trim=(246, 222, 130), cloth=(70, 172, 110), cloth2=(44, 128, 84), glow=(200, 250, 214), medal=(52, 132, 98), door=(66, 134, 108)),
    'yumeno': dict(floor=(70, 56, 104), floor2=(84, 68, 122), line=(52, 40, 82), wall=(92, 60, 140), wall2=(68, 42, 110), trim=(236, 196, 240), cloth=(196, 100, 190), cloth2=(140, 64, 148), glow=(255, 214, 250), medal=(44, 32, 76), door=(82, 48, 126)),
    'master': dict(floor=(48, 44, 56), floor2=(62, 56, 70), line=(34, 30, 40), wall=(232, 226, 214), wall2=(204, 194, 178), trim=(242, 200, 84), cloth=(172, 30, 52), cloth2=(122, 18, 40), glow=(255, 236, 170), medal=(92, 18, 36), door=(138, 24, 44)),
}


def sh(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c[:3])


def new(c=None):
    return Image.new('RGBA', (S, S), (c + (255,)) if c else (0, 0, 0, 0))


def speck(img, c, n, r, k=1.0):
    p = img.load()
    for _ in range(n):
        x, y = r.randrange(S), r.randrange(S)
        p[x, y] = sh(c, k) + (255,)


# ------------------------------------------------------------ 床
def floor(t, name, alt, seed):
    r = random.Random(seed)
    c = t['floor2'] if alt else t['floor']
    img = new(c)
    d = ImageDraw.Draw(img)
    speck(img, c, 22, r, 0.94)
    speck(img, c, 14, r, 1.07)
    d.line([(0, 31), (31, 31)], fill=t['line'])
    d.line([(31, 0), (31, 31)], fill=t['line'])
    d.line([(0, 0), (30, 0)], fill=sh(c, 1.12))
    d.line([(0, 0), (0, 30)], fill=sh(c, 1.08))
    if alt:                                                         # 間ごとの もよう
        a, b = t['trim'], sh(c, 0.8)
        if name == 'homura':                                        # われめから 火が のぞく
            d.line([(6, 25), (11, 18), (10, 13), (17, 7)], fill=(176, 62, 36))
            d.line([(11, 18), (18, 21)], fill=(176, 62, 36))
            d.point([(11, 18), (10, 14), (16, 8)], fill=(255, 170, 70))
        elif name == 'minamo':                                      # なみ
            for y in (11, 19):
                d.arc([5, y - 4, 15, y + 4], 200, 340, fill=(116, 176, 208))
                d.arc([15, y - 4, 25, y + 4], 200, 340, fill=(116, 176, 208))
        elif name == 'hayate':                                      # 葉
            d.polygon([(10, 21), (13, 12), (21, 9), (19, 18)], fill=(168, 208, 170))
            d.line([(11, 20), (20, 10)], fill=(128, 176, 138))
        elif name == 'yumeno':                                      # 星
            d.line([(16, 10), (16, 22)], fill=(150, 124, 196))
            d.line([(10, 16), (22, 16)], fill=(150, 124, 196))
            d.point((16, 16), fill=(255, 236, 255))
        else:                                                       # 金の ひし形
            d.polygon([(16, 8), (24, 16), (16, 24), (8, 16)], outline=sh(a, 0.8))
            d.point((16, 16), fill=a)
    return img


# ------------------------------------------------------------ かべ（2だん）
def wall(t, up):
    img = new(t['wall'])
    d = ImageDraw.Draw(img)
    if up:
        d.rectangle([0, 0, 31, 2], fill=OUT)
        d.rectangle([0, 3, 31, 6], fill=t['trim'])
        d.line([(0, 3), (31, 3)], fill=sh(t['trim'], 1.2))
        d.line([(0, 7), (31, 7)], fill=sh(t['trim'], 0.6))
        for x in range(2, 32, 8):                                   # 金の 歯
            d.rectangle([x, 8, x + 3, 9], fill=sh(t['trim'], 0.8))
        d.rectangle([0, 10, 31, 12], fill=t['wall2'])
    else:
        d.rectangle([0, 18, 31, 31], fill=t['wall2'])               # 腰板
        d.rectangle([0, 17, 31, 18], fill=t['trim'])
        d.line([(0, 19), (31, 19)], fill=sh(t['trim'], 0.6))
        for x in (2, 18):
            d.rectangle([x, 21, x + 11, 27], outline=sh(t['wall2'], 1.3))
        d.rectangle([0, 29, 31, 31], fill=OUT)
        d.rectangle([0, 29, 31, 29], fill=sh(t['trim'], 0.7))
    # うすい もよう
    for y in range(14 if up else 2, 31 if up else 16, 8):
        for x in range(4, 32, 12):
            d.point([(x, y), (x - 1, y + 1), (x + 1, y + 1), (x, y + 2)], fill=sh(t['wall'], 1.14))
    return img


def window(t, name, up):
    """間ごとの けしきが 見える 大きな 窓（2だんで 1つ）"""
    big = Image.new('RGBA', (32, 64))
    big.paste(wall(t, True), (0, 0))
    big.paste(wall(t, False), (0, 32))
    d = ImageDraw.Draw(big)
    d.ellipse([4, 12, 27, 36], fill=OUT)
    d.rectangle([4, 24, 27, 48], fill=OUT)
    d.ellipse([5, 13, 26, 35], fill=t['trim'])
    d.rectangle([5, 24, 26, 47], fill=t['trim'])
    view = {'homura': [(70, 20, 30), (150, 40, 34), (240, 110, 50)], 'minamo': [(20, 70, 120), (40, 130, 180), (110, 210, 226)],
            'hayate': [(96, 176, 232), (150, 212, 244), (226, 244, 250)], 'yumeno': [(26, 20, 60), (66, 40, 110), (170, 90, 170)],
            'master': [(120, 20, 44), (200, 70, 60), (250, 190, 90)]}[name]
    mask = Image.new('L', (32, 64), 0)
    m = ImageDraw.Draw(mask)
    m.ellipse([7, 15, 24, 33], fill=255)
    m.rectangle([7, 24, 24, 45], fill=255)
    pic = Image.new('RGBA', (32, 64))
    p = ImageDraw.Draw(pic)
    for y in range(15, 46):
        k = (y - 15) / 30 * 2
        a, b = view[int(min(1, k))], view[int(min(1, k)) + 1]
        f = k - int(min(1, k))
        p.line([(0, y), (31, y)], fill=tuple(int(a[i] + (b[i] - a[i]) * f) for i in range(3)))
    if name == 'homura':                                            # 火の山
        p.polygon([(5, 46), (14, 30), (18, 30), (27, 46)], fill=(52, 22, 30))
        p.polygon([(14, 30), (18, 30), (17, 36), (15, 35)], fill=(255, 180, 70))
        p.line([(16, 35), (15, 45)], fill=(255, 130, 50))
        p.point([(12, 24), (20, 21), (17, 26)], fill=(255, 190, 90))
    elif name == 'minamo':                                          # 海の なか
        p.polygon([(10, 34), (15, 31), (19, 34), (15, 37)], fill=(250, 170, 80))
        p.polygon([(19, 34), (22, 31), (22, 37)], fill=(250, 170, 80))
        p.point([(12, 33)], fill=OUT)
        p.ellipse([19, 22, 21, 24], outline=(220, 246, 255))
        p.point([(17, 19), (11, 27)], fill=(220, 246, 255))
        p.line([(9, 45), (10, 41), (9, 38)], fill=(40, 150, 110))
    elif name == 'hayate':                                          # 空と 雲
        p.ellipse([9, 27, 17, 32], fill=(255, 255, 255))
        p.ellipse([13, 25, 22, 32], fill=(255, 255, 255))
        p.polygon([(5, 46), (14, 38), (26, 46)], fill=(110, 178, 120))
        p.line([(17, 20), (19, 22), (21, 20)], fill=(60, 80, 110))
    elif name == 'yumeno':                                          # 月と 星
        p.ellipse([11, 19, 21, 29], fill=(255, 240, 200))
        p.ellipse([14, 17, 23, 27], fill=(40, 28, 78))
        p.point([(9, 33), (21, 36), (15, 40), (11, 23), (22, 31)], fill=(255, 250, 255))
    else:                                                           # 夕やけの 街
        p.ellipse([12, 26, 20, 34], fill=(255, 236, 170))
        p.polygon([(5, 46), (5, 39), (9, 39), (9, 35), (12, 35), (12, 41), (17, 41), (17, 36), (19, 33), (21, 36), (21, 40), (27, 40), (27, 46)], fill=(70, 18, 40))
    big.paste(pic, (0, 0), mask)
    d.line([(15, 15), (15, 45)], fill=t['trim'])
    d.line([(7, 30), (24, 30)], fill=t['trim'])
    d.rectangle([3, 46, 28, 48], fill=sh(t['trim'], 0.85), outline=OUT)
    return big.crop((0, 0, 32, 32) if up else (0, 32, 32, 64))


def crest(d, name, cx, cy, s, c, c2):
    """もんしょう：火・しずく・風・月・かんむり（s=1 で だいたい 14 ドット）"""
    P = lambda pts: [(cx + x * s, cy + y * s) for x, y in pts]
    if name == 'homura':
        d.polygon(P([(0, -8), (2, -4), (5, -5), (6, 1), (4, 6), (0, 8), (-4, 6), (-6, 1), (-4, -2), (-2, 0), (-2, -5)]), fill=c)
        d.polygon(P([(0, -1), (3, 3), (1, 6), (-2, 6), (-3, 3)]), fill=c2)
    elif name == 'minamo':
        d.polygon(P([(0, -8), (4, -2), (5, 2), (4, 6), (0, 8), (-4, 6), (-5, 2), (-4, -2)]), fill=c)
        d.polygon(P([(-2, 0), (-1, 4), (1, 5), (-2, 5), (-3, 3)]), fill=c2)
    elif name == 'hayate':
        w = max(1, int(2 * s))
        for k in range(3):                                          # 3まいの 羽の うず
            a = k * 2 * math.pi / 3 - 0.5
            pts = []
            for i in range(9):
                u = i / 8
                pts.append((cx + math.cos(a + u * 1.9) * (1 + 7 * u) * s, cy + math.sin(a + u * 1.9) * (1 + 7 * u) * s))
            d.line(pts, fill=c, width=w + 1)
            d.line(pts[:5], fill=c2, width=w)
    elif name == 'yumeno':
        pts = [(math.cos(a) * 8, math.sin(a) * 8) for a in [0.6 + i * 0.25 for i in range(21)]]
        pts += [(math.cos(a) * 6 + 3, math.sin(a) * 6 - 1) for a in [5.4 - i * 0.25 for i in range(19)]]
        d.polygon(P(pts), fill=c)
        d.polygon(P([(4, -4), (5, -1), (8, 0), (5, 1), (4, 4), (3, 1), (0, 0), (3, -1)]), fill=c2)
    else:
        d.polygon(P([(-8, 6), (-9, -4), (-4, 0), (0, -8), (4, 0), (9, -4), (8, 6)]), fill=c)
        d.rectangle([cx - 8 * s, cy + 5 * s, cx + 8 * s, cy + 7 * s], fill=c)
        for x, y in ((-9, -5), (0, -8), (9, -5)):
            d.ellipse([cx + (x - 1.2) * s, cy + (y - 1.2) * s, cx + (x + 1.2) * s, cy + (y + 1.2) * s], fill=c2)
        d.polygon(P([(0, 0), (2, 3), (0, 5), (-2, 3)]), fill=c2)


def drape(t, name, up, only=False):
    """たれまく（間の もんしょうつき）。only なら まくだけ"""
    big = Image.new('RGBA', (32, 64))
    if not only:
        big.paste(wall(t, True), (0, 0))
        big.paste(wall(t, False), (0, 32))
    d = ImageDraw.Draw(big)
    d.polygon([(5, 10), (26, 10), (26, 44), (15.5, 52), (5, 44)], fill=OUT)
    d.polygon([(6, 11), (25, 11), (25, 43), (15.5, 50), (6, 43)], fill=t['cloth'])
    d.rectangle([6, 11, 8, 43], fill=t['cloth2'])
    d.rectangle([23, 11, 25, 43], fill=t['cloth2'])
    d.line([(9, 12), (9, 44)], fill=t['trim'])
    d.line([(22, 12), (22, 44)], fill=t['trim'])
    d.line([(6, 43), (15, 50), (25, 43)], fill=t['trim'])
    d.rectangle([3, 8, 28, 10], fill=t['trim'], outline=OUT)
    crest(d, name, 15.5, 27, 0.72, t['trim'], t['cloth2'])
    return big.crop((0, 0, 32, 32) if up else (0, 32, 32, 64))


def pillar(t, name, up):
    """かべの はしら"""
    big = Image.new('RGBA', (32, 64))
    big.paste(wall(t, True), (0, 0))
    big.paste(wall(t, False), (0, 32))
    d = ImageDraw.Draw(big)
    c = {'homura': (74, 44, 50), 'minamo': (226, 238, 246), 'hayate': (246, 248, 240), 'yumeno': (122, 92, 172), 'master': (70, 60, 78)}[name]
    d.rectangle([6, 6, 25, 60], fill=OUT)
    d.rectangle([7, 7, 24, 59], fill=c)
    d.rectangle([7, 7, 10, 59], fill=sh(c, 1.16))
    d.rectangle([20, 7, 24, 59], fill=sh(c, 0.76))
    for x in (13, 17):
        d.line([(x, 12), (x, 54)], fill=sh(c, 0.86))
    for y in (2, 54):
        d.rectangle([3, y, 28, y + 7], fill=t['trim'], outline=OUT)
        d.line([(4, y + 1), (27, y + 1)], fill=sh(t['trim'], 1.2))
        d.line([(4, y + 5), (27, y + 5)], fill=sh(t['trim'], 0.7))
    return big.crop((0, 0, 32, 32) if up else (0, 32, 32, 64))


def door(t, name, kind, up):
    """おくの とびら（closed … もんしょうで ふうじられて いる／ open … ひらいた）"""
    big = Image.new('RGBA', (32, 64))
    big.paste(wall(t, True), (0, 0))
    big.paste(wall(t, False), (0, 32))
    d = ImageDraw.Draw(big)
    d.ellipse([0, 6, 31, 36], fill=OUT)
    d.rectangle([0, 20, 31, 63], fill=OUT)
    d.ellipse([1, 7, 30, 35], fill=t['trim'])
    d.rectangle([1, 21, 30, 63], fill=t['trim'])
    d.arc([1, 7, 30, 35], 180, 290, fill=sh(t['trim'], 1.25))
    d.rectangle([29, 21, 30, 63], fill=sh(t['trim'], 0.7))
    d.ellipse([4, 10, 27, 34], fill=OUT)
    d.rectangle([4, 22, 27, 63], fill=OUT)
    if kind == 'open':
        for y in range(12, 64):                                     # おくから 光が もれる
            w = 11 if y > 22 else int(math.sqrt(max(0, 121 - (22 - y) ** 2 * 1.0)))
            k = min(1.0, max(0, (y - 22) / 42))
            c = tuple(int((26, 18, 30)[i] * (1 - k) + t['glow'][i] * k * 0.85 + (26, 18, 30)[i] * k * 0.15) for i in range(3))
            if w > 0:
                d.line([(16 - w, y), (15 + w, y)], fill=c)
        d.rectangle([4, 24, 6, 63], fill=t['door'])                 # ひらいた とびらの はし
        d.rectangle([25, 24, 27, 63], fill=sh(t['door'], 0.7))
        d.line([(6, 24), (6, 63)], fill=sh(t['trim'], 0.8))
        d.line([(25, 24), (25, 63)], fill=sh(t['trim'], 0.6))
    else:
        c = t['door']
        d.ellipse([5, 11, 26, 33], fill=c)
        d.rectangle([5, 22, 26, 63], fill=c)
        d.line([(15, 11), (15, 63)], fill=OUT)
        d.line([(16, 12), (16, 63)], fill=sh(c, 1.35))
        for x in (7, 18):
            d.rectangle([x, 42, x + 6, 58], outline=sh(t['trim'], 0.85))
            d.rectangle([x, 20, x + 6, 22], fill=sh(c, 1.25))
        d.ellipse([7, 24, 24, 41], fill=OUT)                        # まんなかの もんしょう
        d.ellipse([8, 25, 23, 40], fill=t['trim'])
        d.ellipse([10, 27, 21, 38], fill=t['medal'])
        crest(d, name, 15.5, 32.5, 0.5, t['trim'], t['glow'])
    d.rectangle([4, 61, 27, 63], fill=sh(t['trim'], 0.6))
    return big.crop((0, 0, 32, 32) if up else (0, 32, 32, 64))


# ------------------------------------------------------------ 床の もんしょう（3×3）と じゅうたん
def medallion(t, name):
    n = S * 3
    img = Image.new('RGBA', (n, n))
    for y in range(3):
        for x in range(3):
            img.paste(floor(t, name, (x + y) % 2 == 1, 90 + x + y * 3), (x * S, y * S))
    d = ImageDraw.Draw(img)
    d.ellipse([2, 2, 93, 93], fill=sh(t['trim'], 0.55))
    d.ellipse([3, 3, 92, 92], fill=t['trim'])
    d.ellipse([6, 6, 89, 89], fill=t['medal'])
    d.ellipse([10, 10, 85, 85], outline=t['trim'])
    for k in range(16):
        a = k * math.pi / 8
        x, y = 47.5 + math.cos(a) * 33, 47.5 + math.sin(a) * 33
        if k % 2 == 0:
            d.polygon([(x, y - 3), (x + 3, y), (x, y + 3), (x - 3, y)], fill=t['trim'])
        else:
            d.point((x, y), fill=t['glow'])
    d.ellipse([18, 18, 77, 77], outline=sh(t['trim'], 0.7))
    crest(d, name, 47.5, 48, 2.7, t['trim'], t['glow'])
    return img


def carpet(t, kind):
    img = new(t['cloth'])
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 2, 31], fill=t['cloth2'])
    d.rectangle([29, 0, 31, 31], fill=t['cloth2'])
    d.line([(3, 0), (3, 31)], fill=t['trim'])
    d.line([(28, 0), (28, 31)], fill=t['trim'])
    for y in (-16, 0, 16, 32):
        d.polygon([(15.5, y + 2), (21, y + 8), (15.5, y + 14), (10, y + 8)], fill=t['cloth2'])
        d.point([(15, y + 8), (16, y + 8)], fill=t['trim'])
    if kind == 'b':                                                 # はし（ふさ）
        d.rectangle([0, 26, 31, 31], fill=(0, 0, 0, 0))
        d.line([(3, 23), (28, 23)], fill=t['trim'])
        for x in range(1, 31, 2):
            d.line([(x, 25), (x, 28)], fill=t['trim'])
        base = floor(t, 'x', False, 5)
        base.alpha_composite(img)
        return base
    return img


# ------------------------------------------------------------ みぞ（よう岩・水・雲・星・金の 水）
def channel(t, name, f, top=False):
    r = random.Random(700)
    if name == 'homura':
        img = new((206, 70, 30))
        p = img.load()
        for y in range(S):
            for x in range(S):
                v = math.sin((x + f * 8) * math.pi / 16) + math.sin((y * 2 + x) * math.pi / 16 + f * math.pi / 2) + math.sin(y * math.pi / 8 - f * math.pi / 2) * 0.6
                p[x, y] = ((255, 226, 120) if v > 1.5 else (255, 158, 52) if v > 0.5 else (224, 88, 34) if v > -0.7 else (136, 34, 30)) + (255,)
    elif name == 'minamo':
        img = new((44, 136, 196))
        p = img.load()
        for y in range(S):
            for x in range(S):
                v = math.sin((x + f * 8) * math.pi / 16 + math.sin(y * math.pi / 8) * 1.4) + math.sin((y - f * 8) * math.pi / 16)
                p[x, y] = ((214, 246, 255) if v > 1.72 else (112, 204, 236) if v > 1.1 else (62, 160, 214) if v > 0 else (38, 124, 186)) + (255,)
    elif name == 'hayate':                                          # 足もとに ひろがる 空
        img = new((126, 196, 240))
        d = ImageDraw.Draw(img)
        d.rectangle([0, 16, 31, 31], fill=(138, 204, 243))
        for bx, by, w in ((2, 8, 13), (18, 22, 15)):
            for ox in (-32, 0, 32):
                x = bx + ox + f * 8
                d.ellipse([x, by, x + w, by + 5], fill=(236, 248, 255))
                d.ellipse([x + 3, by - 3, x + w - 4, by + 4], fill=(255, 255, 255))
    elif name == 'yumeno':
        img = new((30, 22, 64))
        d = ImageDraw.Draw(img)
        for k in range(15):
            x, y, ph = r.randrange(1, 31), r.randrange(1, 31), r.randrange(4)
            b = [0.35, 0.7, 1.0, 0.7][(ph + f) % 4]
            c = tuple(int(v * b) for v in ((255, 240, 255), (255, 206, 120), (170, 200, 255))[k % 3])
            d.point((x, y), fill=c)
            if b == 1.0 and k % 3 == 0:
                d.point([(x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)], fill=sh(c, 0.6))
    else:                                                           # 夜の いろの 水に 金の きらめき
        img = new((30, 32, 66))
        p = img.load()
        for y in range(S):
            for x in range(S):
                v = math.sin((x + f * 8) * math.pi / 16 + math.sin(y * math.pi / 8) * 1.4) + math.sin((y - f * 8) * math.pi / 16)
                p[x, y] = ((255, 226, 140) if v > 1.8 else (84, 88, 140) if v > 1.3 else (44, 48, 92) if v > 0.1 else (30, 32, 66)) + (255,)
    d = ImageDraw.Draw(img)
    if top:                                                         # 上の ふち（床の あつみ）
        d.rectangle([0, 0, 31, 5], fill=sh(t['floor'], 0.62))
        d.line([(0, 0), (31, 0)], fill=t['trim'])
        d.line([(0, 6), (31, 6)], fill=sh(t['line'], 0.6))
    return img


# ------------------------------------------------------------ かざり（2だん）
def prop(t, name, f, up):
    big = Image.new('RGBA', (32, 64))
    d = ImageDraw.Draw(big)
    d.ellipse([4, 54, 27, 62], fill=(0, 0, 0, 70))
    if name in ('homura', 'master'):                                # かがり火／金の しょく台
        g = t['trim']
        d.polygon([(11, 58), (20, 58), (18, 42), (13, 42)], fill=OUT)
        d.polygon([(12, 57), (19, 57), (17, 42), (14, 42)], fill=sh(g, 0.75))
        d.line([(14, 43), (13, 56)], fill=g)
        d.rectangle([8, 56, 23, 60], fill=g, outline=OUT)
        d.polygon([(4, 32), (27, 32), (22, 43), (9, 43)], fill=g, outline=OUT)
        d.line([(6, 34), (25, 34)], fill=sh(g, 1.25))
        d.line([(9, 41), (22, 41)], fill=sh(g, 0.6))
        sway = (0, 1, 0, -1)[f]
        tall = (0, 2, 3, 1)[f]
        outer, mid, core = ((226, 66, 34), (255, 150, 48), (255, 236, 140)) if name == 'homura' else ((240, 170, 60), (255, 214, 110), (255, 250, 220))
        d.polygon([(6, 32), (7, 22), (10, 25), (12 + sway, 12 - tall), (17, 20), (20 + sway, 8 + tall), (23, 22), (25, 20), (25, 32)], fill=outer)
        d.polygon([(9, 32), (10, 25), (13 + sway, 18 - tall), (17, 24), (19 + sway, 15 + tall), (22, 32)], fill=mid)
        d.polygon([(12, 32), (14 + sway, 25 - tall // 2), (17, 28), (19, 32)], fill=core)
    elif name == 'minamo':                                          # ふき上がる 水の 水ばん
        w = (236, 242, 248)
        d.rectangle([13, 44, 18, 57], fill=sh(w, 0.82), outline=OUT)
        d.rectangle([8, 55, 23, 60], fill=w, outline=OUT)
        d.ellipse([3, 32, 28, 46], fill=w, outline=OUT)
        d.ellipse([5, 32, 26, 41], fill=(70, 170, 220))
        d.arc([8, 34, 23, 40], 0, 360, fill=(170, 230, 250))
        h = (14, 12, 10, 12)[f]
        d.rectangle([14, h, 17, 36], fill=(150, 222, 250))
        d.line([(15, h), (15, 36)], fill=(240, 252, 255))
        for s in (-1, 1):
            d.arc([15.5 + (0 if s > 0 else -14), h, 15.5 + (14 if s > 0 else 0), h + 34], 180 if s > 0 else 270, 360 if s < 0 and False else (290 if s > 0 else 360), fill=(150, 222, 250))
            for k in range(3):
                y = h + 4 + ((k * 7 + f * 3) % 18)
                d.point([(15 + s * (5 + k), y), (15 + s * (6 + k), y + 1)], fill=(230, 250, 255))
    elif name == 'hayate':                                          # まわる 風車
        w = (246, 248, 240)
        d.rectangle([14, 24, 17, 57], fill=w, outline=OUT)
        d.rectangle([9, 55, 22, 60], fill=t['trim'], outline=OUT)
        for k in range(4):
            a = k * math.pi / 2 + f * math.pi / 8
            c, s = math.cos(a), math.sin(a)
            pts = [(0, 0), (6, -5), (13, -4), (12, 1)]
            col = (84, 190, 128) if k % 2 == 0 else (250, 222, 120)
            q = [(15.5 + x * c - y * s, 20 + x * s + y * c) for x, y in pts]
            d.polygon(q, fill=col, outline=OUT)
        d.ellipse([13, 17, 18, 22], fill=t['trim'], outline=OUT)
    else:                                                           # ゆめの 水晶（うかんで いる）
        off = (0, -1, -2, -1)[f]
        d.polygon([(9, 60), (22, 60), (19, 48), (12, 48)], fill=(104, 74, 152), outline=OUT)
        d.rectangle([7, 57, 24, 61], fill=t['trim'], outline=OUT)
        d.polygon([(15.5, 10 + off), (23, 24 + off), (15.5, 44 + off), (8, 24 + off)], fill=(226, 150, 232), outline=OUT)
        d.polygon([(15.5, 12 + off), (15.5, 42 + off), (10, 24 + off)], fill=(250, 206, 250))
        d.polygon([(15.5, 12 + off), (21, 24 + off), (15.5, 26 + off)], fill=(240, 178, 244))
        d.line([(13, 18 + off), (11, 23 + off)], fill=(255, 250, 255))
        for k, (x, y) in enumerate(((4, 18), (27, 14), (26, 36), (5, 38))):
            if (k + f) % 4 < 2:
                d.point([(x, y), (x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)], fill=(255, 240, 255))
    return big.crop((0, 0, 32, 32) if up else (0, 32, 32, 64))


def gate(t):
    """大広間の おくの 大とびら（2マスの はば・ひらいている）"""
    big = Image.new('RGBA', (64, 64))
    for x in (0, 32):
        big.paste(wall(t, True), (x, 0))
        big.paste(wall(t, False), (x, 32))
    d = ImageDraw.Draw(big)
    d.ellipse([0, 4, 63, 60], fill=OUT)
    d.rectangle([0, 32, 63, 63], fill=OUT)
    d.ellipse([1, 5, 62, 59], fill=t['trim'])
    d.rectangle([1, 32, 62, 63], fill=t['trim'])
    d.ellipse([6, 10, 57, 56], fill=OUT)
    d.rectangle([6, 33, 57, 63], fill=OUT)
    for y in range(12, 64):
        w = 24 if y > 33 else int(24 * math.sqrt(max(0, 1 - ((33 - y) / 22) ** 2)))
        k = max(0, (y - 26) / 38)
        c = tuple(int((26, 18, 30)[i] * (1 - k * 0.8) + t['glow'][i] * k * 0.8) for i in range(3))
        if w > 0:
            d.line([(32 - w, y), (31 + w, y)], fill=c)
    for x0, x1, k in ((7, 14, 1.0), (49, 56, 0.72)):
        d.rectangle([x0, 30, x1, 63], fill=sh(t['door'], k))
        d.rectangle([x0 + 2, 34, x1 - 2, 46], outline=sh(t['trim'], 0.8 * k))
        d.rectangle([x0 + 2, 49, x1 - 2, 60], outline=sh(t['trim'], 0.8 * k))
    d.ellipse([24, 0, 39, 15], fill=t['trim'], outline=OUT)
    d.polygon([(31.5, 2), (37, 7.5), (31.5, 13), (26, 7.5)], fill=(214, 40, 64), outline=OUT)
    d.line([(31, 4), (28, 7)], fill=(255, 180, 190))
    return big


def small(t, name):
    """すみの 小さな かざり（花びん）"""
    img = new()
    d = ImageDraw.Draw(img)
    d.ellipse([7, 25, 24, 31], fill=(0, 0, 0, 70))
    d.polygon([(11, 16), (20, 16), (23, 22), (20, 29), (11, 29), (8, 22)], fill=t['wall'], outline=OUT)
    d.line([(11, 18), (10, 24)], fill=sh(t['wall'], 1.3))
    d.line([(9, 22), (22, 22)], fill=t['trim'])
    d.rectangle([10, 14, 21, 16], fill=t['trim'], outline=OUT)
    fl = {'homura': (236, 80, 50), 'minamo': (110, 200, 240), 'hayate': (250, 236, 130), 'yumeno': (240, 160, 236), 'master': (214, 40, 64)}[name]
    for x, y in ((10, 8), (16, 5), (22, 9)):
        d.line([(15, 14), (x, y)], fill=(60, 130, 80))
        d.ellipse([x - 3, y - 3, x + 3, y + 3], fill=fl, outline=OUT)
        d.point((x, y), fill=(255, 250, 220))
    return img


def throne(t, up):
    big = Image.new('RGBA', (32, 64))
    d = ImageDraw.Draw(big)
    g = t['trim']
    d.ellipse([3, 54, 28, 63], fill=(0, 0, 0, 80))
    d.polygon([(6, 18), (10, 8), (15.5, 3), (21, 8), (25, 18), (25, 50), (6, 50)], fill=g, outline=OUT)
    d.polygon([(9, 19), (12, 12), (15.5, 9), (19, 12), (22, 19), (22, 42), (9, 42)], fill=t['cloth'])
    for y in (20, 27, 34):
        for x in (12, 19):
            d.point((x, y), fill=g)
        d.point((15, y + 3), fill=g)
    d.ellipse([13, 4, 18, 9], fill=(230, 50, 70), outline=OUT)
    d.rectangle([8, 40, 23, 48], fill=sh(t['cloth'], 1.2), outline=OUT)
    for x in (2, 24):
        d.rectangle([x, 33, x + 5, 56], fill=g, outline=OUT)
        d.ellipse([x - 1, 30, x + 6, 36], fill=sh(g, 1.15), outline=OUT)
    d.rectangle([5, 49, 26, 57], fill=sh(g, 0.8), outline=OUT)
    return big.crop((0, 0, 32, 32) if up else (0, 32, 32, 64))


def chip(theme, k):
    return BASE + STEP * theme + k


def build(src='Data/Image/Map/mapchip_musaho.png', out='Data/Image/Map/mapchip_grand.png', anim='Data/Image/Map/mapanim.png'):
    """シートを 作る。かえりち：(行の 数, とおれない チップ, TileAnim.csv の 行)"""
    old = Image.open(src).convert('RGBA')
    rows = (BASE + STEP * len(THEMES)) // 10
    img = Image.new('RGBA', (640, rows * 64), (0, 0, 0, 0))
    img.paste(old.crop((0, 0, 640, min(old.height, BASE // 10 * 64))), (0, 0))
    blocked, loops = [], []

    def put(sheet, n, pic):
        sheet.paste(pic.resize((64, 64), Image.NEAREST), (n % 10 * 64, n // 10 * 64))

    frames = []
    for ti, name in enumerate(THEMES):
        t = T[name]
        c = lambda k: chip(ti, k)
        P = {FLOOR: floor(t, name, False, 10 + ti), FLOOR2: floor(t, name, True, 20 + ti), WALL_U: wall(t, True), WALL_L: wall(t, False),
             WIN_U: window(t, name, True), WIN_L: window(t, name, False), DRAPE_U: drape(t, name, True), DRAPE_L: drape(t, name, False),
             PIL_U: pillar(t, name, True), PIL_L: pillar(t, name, False), DOOR_U: door(t, name, 'closed', True), DOOR_L: door(t, name, 'closed', False),
             OPEN_U: door(t, name, 'open', True), OPEN_L: door(t, name, 'open', False), SMALL: small(t, name),
             CARPET: carpet(t, 'v'), CARPET_B: carpet(t, 'b'), THRONE: throne(t, True), CLOTH: drape(t, name, True, True), CLOTH + 1: drape(t, name, False, True), THRONE + 1: throne(t, False)}
        if name == 'master':
            g = gate(t)
            for i, (x, y) in enumerate(((0, 0), (32, 0), (0, 32), (32, 32))):
                P[GATE + i] = g.crop((x, y, x + 32, y + 32))
            blocked += [c(GATE), c(GATE + 1)]
        med = medallion(t, name)
        for y in range(3):
            for x in range(3):
                P[MEDAL + y * 3 + x] = med.crop((x * S, y * S, x * S + S, y * S + S))
        for k, pic in P.items():
            put(img, c(k), pic)
        for k, wait, f in ((PROP_T, 8, lambda i: prop(t, name, i, True)), (PROP_B, 8, lambda i: prop(t, name, i, False)),
                           (CHAN, 16, lambda i: channel(t, name, i)), (CHAN_T, 16, lambda i: channel(t, name, i, True))):
            pics = [f(i) for i in range(4)]
            put(img, c(k), pics[0])
            loops.append('LOOP,%d,%d,%s' % (c(k), wait, ','.join(str(ANIM_BASE + len(frames) + i) for i in range(4))))
            frames += pics
        blocked += [c(k) for k in (WALL_U, WALL_L, WIN_U, WIN_L, DRAPE_U, DRAPE_L, PIL_U, PIL_L, DOOR_U, DOOR_L, OPEN_U, PROP_T, PROP_B, CHAN, CHAN_T, SMALL, THRONE, THRONE + 1)]
    img.save(out)
    a = Image.open(anim).convert('RGBA')
    need = (ANIM_BASE + len(frames) + 9) // 10 * 64
    b = Image.new('RGBA', (640, max(a.height, need)), (0, 0, 0, 0))
    b.paste(a, (0, 0))
    for i, pic in enumerate(frames):
        put(b, ANIM_BASE + i, pic)
    b.save(anim)
    return rows, blocked, loops
