# -*- coding: utf-8 -*-
# 「黒宝の聖堂」の チップ（make_kokuhou.py から 呼ばれる）
#   Data/Image/Map/mapchip_kokuhou.png ＝ mapchip1.png の うしろ（1810〜）に 足した もの。カミシロタウン（外の 建物）と 聖堂の 中で つかう
#   32×32 の ドットで かいて 2ばいに する。しょく台の 火の コマは mapanim.png の 270 から あと
import math
import random

from PIL import Image, ImageDraw

S = 32
BASE = 1810
ANIM_BASE = 270
WALL = BASE                     # 15×3：おくの かべ（四季の ステンドグラスと まんなかの ばら窓）
EXT = BASE + 50                 # 6×6：外の 建物
ALTAR = BASE + 90               # 3×2：さいだん
FLOOR, FLOOR2 = BASE + 100, BASE + 101
CARPET_L, CARPET_M, CARPET_R, CARPET_BL, CARPET_BM, CARPET_BR = range(BASE + 102, BASE + 108)
PEW_L, PEW_M, PEW_R = BASE + 108, BASE + 109, BASE + 110
CAND_T, CAND_B = BASE + 111, BASE + 112
LIGHT = BASE + 113              # 4つ：床に うつる 四季の ひかり（とおれる）
STEP_L, STEP_M, STEP_R = BASE + 117, BASE + 118, BASE + 119
MEDAL = BASE + 120              # 3×3：床の もんしょう
ROWS = (BASE + 130) // 10

OUT = (22, 16, 28)
STONE, STONE2 = (74, 64, 92), (54, 46, 70)
GOLD, GOLD2 = (236, 196, 96), (168, 124, 52)
CLOTH, CLOTH2 = (112, 44, 140), (74, 26, 100)
GEM, GEM_L, GEM_H = (30, 20, 46), (118, 78, 176), (214, 190, 255)
SEASON = [((250, 186, 210), (226, 110, 156)), ((120, 206, 240), (250, 214, 90)), ((246, 160, 70), (206, 70, 44)), ((214, 236, 252), (120, 160, 224))]


def sh(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c[:3])


def bricks(d, x0, y0, x1, y1, c, w=12, h=7):
    d.rectangle([x0, y0, x1, y1], fill=c)
    for i, y in enumerate(range(y0, y1 + 1, h)):
        d.line([(x0, y), (x1, y)], fill=sh(c, 0.8))
        for x in range(x0 + (w // 2 if i % 2 else 0), x1 + 1, w):
            d.line([(x, y), (x, min(y1, y + h - 1))], fill=sh(c, 0.8))
            if x + 3 <= x1 and y + 1 <= y1:
                d.line([(x + 1, y + 1), (x + 3, y + 1)], fill=sh(c, 1.16))


def gem(d, cx, cy, w, h):
    """黒宝：くろい ひし形に むらさきの ひかり"""
    P = lambda *p: [(cx + x * w, cy + y * h) for x, y in p]
    d.polygon(P((0, -1), (1, -0.25), (0, 1), (-1, -0.25)), fill=GEM, outline=GEM_L)
    d.polygon(P((0, -0.85), (-0.82, -0.25), (-0.25, -0.2)), fill=GEM_L)
    d.polygon(P((0.1, -0.72), (0.4, -0.22), (-0.05, -0.18)), fill=(74, 50, 112))
    d.polygon(P((-0.2, -0.05), (0.25, -0.05), (0, 0.7)), fill=(58, 38, 88))
    d.line(P((-0.55, -0.32), (-0.15, -0.68)), fill=GEM_H)


def season(d, k, cx, cy, s=1.0):
    """四季の しるし：さくら・ひまわり（夏の 日）・もみじ・ゆき"""
    R = lambda a, r: (cx + math.cos(a) * r * s, cy + math.sin(a) * r * s)
    if k == 0:
        for i in range(5):
            x, y = R(-math.pi / 2 + i * math.tau / 5, 4.2)
            d.ellipse([x - 2.6 * s, y - 2.6 * s, x + 2.6 * s, y + 2.6 * s], fill=(255, 240, 246))
        d.ellipse([cx - 1.5 * s, cy - 1.5 * s, cx + 1.5 * s, cy + 1.5 * s], fill=(236, 90, 140))
    elif k == 1:
        for i in range(8):
            a = i * math.tau / 8
            d.polygon([R(a - 0.25, 4), R(a, 8), R(a + 0.25, 4)], fill=(255, 190, 60))
        d.ellipse([cx - 4 * s, cy - 4 * s, cx + 4 * s, cy + 4 * s], fill=(255, 236, 130))
    elif k == 2:
        pts = []
        for i, r in enumerate((8, 3.4, 7, 3.2, 5.6, 2.6, 5.6, 3.2, 7, 3.4)):
            pts.append(R(-math.pi / 2 + i * math.tau / 10, r))
        d.polygon(pts, fill=(255, 226, 120))
        d.line([(cx, cy), (cx, cy + 8 * s)], fill=(255, 226, 120))
    else:
        for i in range(3):
            a = math.pi / 2 + i * math.pi / 3
            d.line([R(a, 7), R(a + math.pi, 7)], fill=(255, 255, 255))
            for q in (a, a + math.pi):
                d.line([R(q - 0.4, 6.2), R(q, 4), R(q + 0.4, 6.2)], fill=(255, 255, 255))


def lancet(img, x, y, w, h, k):
    """たて長の ステンドグラス（まど わくは 金）"""
    d = ImageDraw.Draw(img)
    r = w // 2

    def shape(g, c, target):
        target.ellipse([x + g, y + g, x + w - g, y + g + (r - g) * 2], fill=c)
        target.rectangle([x + g, y + r, x + w - g, y + h - g], fill=c)
    shape(0, OUT, d)
    shape(1, GOLD, d)
    shape(3, OUT, d)
    mask = Image.new('L', img.size, 0)
    shape(4, 255, ImageDraw.Draw(mask))
    pic = Image.new('RGBA', img.size)
    p = ImageDraw.Draw(pic)
    a, b = SEASON[k]
    rr = random.Random(50 + k)
    for yy in range(y, y + h + 1, 6):                               # 色ガラスの かけら
        for xx in range(x, x + w + 1, 6):
            f = min(1, max(0, (yy - y) / h + rr.uniform(-0.18, 0.18)))
            c = tuple(int(a[i] * (1 - f) + b[i] * f) for i in range(3))
            p.rectangle([xx, yy, xx + 5, yy + 5], fill=c)
            if rr.random() < 0.25:
                p.polygon([(xx, yy), (xx + 5, yy), (xx, yy + 5)], fill=sh(c, 1.15))
    img.paste(pic, (0, 0), mask)
    d.line([(x + r, y + 4), (x + r, y + h - 4)], fill=sh(b, 0.45))
    for q in (0.42, 0.74):
        d.line([(x + 4, y + int(h * q)), (x + w - 4, y + int(h * q))], fill=sh(b, 0.45))
    cy = y + int(h * 0.57)
    d.ellipse([x + r - 9, cy - 9, x + r + 9, cy + 9], fill=sh(b, 0.62), outline=GOLD)
    season(d, k, x + r, cy, 0.95)


def rose(img, cx, cy, R):
    """まんなかの ばら窓：四季の ひかりが 黒宝を かこむ"""
    d = ImageDraw.Draw(img)
    d.ellipse([cx - R, cy - R, cx + R, cy + R], fill=OUT)
    d.ellipse([cx - R + 1, cy - R + 1, cx + R - 1, cy + R - 1], fill=GOLD)
    d.ellipse([cx - R + 3, cy - R + 3, cx + R - 3, cy + R - 3], fill=OUT)
    r = R - 4
    n = 16
    for i in range(n):
        a0 = -math.pi * 3 / 4 + i * math.tau / n
        k = i // 4                                                  # 左上から 春・夏・秋・冬
        c = SEASON[k][i % 2]
        pts = [(cx + math.cos(a0 + j * math.tau / n / 6) * r, cy + math.sin(a0 + j * math.tau / n / 6) * r) for j in range(7)]
        d.polygon([(cx, cy)] + pts, fill=c, outline=OUT)
    m = r * 0.6
    d.ellipse([cx - m, cy - m, cx + m, cy + m], fill=OUT)
    d.ellipse([cx - m + 1, cy - m + 1, cx + m - 1, cy + m - 1], fill=(150, 112, 206))
    d.ellipse([cx - m * 0.72, cy - m * 0.72, cx + m * 0.72, cy + m * 0.72], fill=(206, 182, 246))
    gem(d, cx, cy, m * 0.5, m * 0.72)
    for i in range(8):
        a = i * math.tau / 8 + math.pi / 8
        x, y = cx + math.cos(a) * (R - 2), cy + math.sin(a) * (R - 2)
        d.ellipse([x - 1.5, y - 1.5, x + 1.5, y + 1.5], fill=(255, 236, 170))


def wall_pic():
    W, H = 15 * S, 3 * S
    img = Image.new('RGBA', (W, H), STONE + (255,))
    d = ImageDraw.Draw(img)
    bricks(d, 0, 0, W - 1, H - 1, STONE, 16, 8)
    d.rectangle([0, 0, W, 2], fill=OUT)
    d.rectangle([0, 3, W, 7], fill=GOLD)
    d.line([(0, 3), (W, 3)], fill=sh(GOLD, 1.2))
    d.line([(0, 7), (W, 7)], fill=GOLD2)
    d.rectangle([0, 8, W, 10], fill=STONE2)
    d.rectangle([0, H - 17, W, H], fill=STONE2)                     # 腰板
    d.rectangle([0, H - 19, W, H - 17], fill=GOLD)
    d.line([(0, H - 17), (W, H - 17)], fill=GOLD2)
    for x in range(4, W, 16):
        d.rectangle([x, H - 13, x + 9, H - 5], outline=sh(STONE2, 1.35))
    d.rectangle([0, H - 2, W, H], fill=OUT)
    for k, x in enumerate((33, 97, W - 97 - 30, W - 33 - 30)):    # 春・夏 ／ 秋・冬
        lancet(img, x, 13, 30, 62, k)
    cx = W // 2                                                     # おくの くぼみ
    d.rectangle([cx - 52, 8, cx + 51, H - 3], fill=sh(STONE2, 0.72))
    for x in range(cx - 48, cx + 50, 12):
        d.line([(x, 10), (x, H - 4)], fill=sh(STONE2, 0.62))
    for s in (-1, 1):                                               # まくと 金の ひも
        pts = [(cx + s * 51, 8), (cx + s * 33, 8), (cx + s * 41, 40), (cx + s * 37, H - 4), (cx + s * 51, H - 4)]
        d.polygon(pts, fill=CLOTH, outline=OUT)
        d.line([(cx + s * 45, 10), (cx + s * 46, H - 6)], fill=CLOTH2)
        d.line([(cx + s * 35, 10), (cx + s * 42, 40), (cx + s * 38, H - 5)], fill=GOLD)
        d.rectangle(sorted([cx + s * 40, cx + s * 51]) [:1] + [44] + sorted([cx + s * 40, cx + s * 51])[1:] + [47], fill=GOLD)
    rose(img, cx, 46, 35)
    for x in (8, 80, 144, W - 145, W - 81, W - 9):                  # はしら
        d.rectangle([x - 8, 5, x + 8, H - 3], fill=OUT)
        c = (104, 90, 130)
        d.rectangle([x - 7, 6, x + 7, H - 4], fill=c)
        d.rectangle([x - 7, 6, x - 4, H - 4], fill=sh(c, 1.22))
        d.rectangle([x + 4, 6, x + 7, H - 4], fill=sh(c, 0.74))
        d.line([(x, 14), (x, H - 14)], fill=sh(c, 0.86))
        for y in (2, H - 11):
            d.rectangle([x - 10, y, x + 10, y + 8], fill=GOLD, outline=OUT)
            d.line([(x - 9, y + 1), (x + 9, y + 1)], fill=sh(GOLD, 1.2))
            d.line([(x - 9, y + 6), (x + 9, y + 6)], fill=GOLD2)
        gem(d, x, 6, 4, 5)
    return img


def ext_pic():
    """外の 建物（6×6 マス）。くろい 石と 金の ふち、やねの うえに おおきな 黒宝"""
    n = 6 * S
    img = Image.new('RGBA', (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    cx = n // 2
    W1, W2 = (112, 100, 134), (86, 74, 108)
    ROOF, ROOF2 = (52, 40, 72), (36, 26, 54)

    def roof(pts, x0, x1, y0, y1):
        mask = Image.new('L', img.size, 0)
        ImageDraw.Draw(mask).polygon(pts, fill=255)
        r = Image.new('RGBA', img.size, ROOF + (255,))
        rd = ImageDraw.Draw(r)
        for i, y in enumerate(range(y0, y1 + 1, 6)):
            rd.line([(x0, y), (x1, y)], fill=ROOF2)
            for x in range(x0 + (i % 2) * 5, x1 + 1, 10):
                rd.line([(x, y), (x, y + 5)], fill=ROOF2)
                rd.line([(x + 2, y + 1), (x + 6, y + 1)], fill=sh(ROOF, 1.3))
        img.paste(r, (0, 0), mask)
        d.line(pts + [pts[0]], fill=OUT)

    # 左右の そで
    for s in (-1, 1):
        a, b = sorted([cx + s * 30, cx + s * 84])
        bricks(d, a, 118, b, 184, W1)
        d.rectangle([a, 118, b, 184], outline=OUT)
        roof([(a - 4, 120), (a + 6, 90), (b - 6, 90), (b + 4, 120)], a - 6, b + 6, 90, 120)
        d.line([(a + 5, 90), (b - 5, 90)], fill=GOLD, width=2)
        d.rectangle([a - 4, 119, b + 4, 122], fill=GOLD, outline=OUT)
        d.rectangle([a, 176, b, 184], fill=W2, outline=OUT)
    for k, x in enumerate((cx - 73, cx - 54, cx + 39, cx + 58)):    # 四季の まど
        lancet_small(img, x, 130, 15, 38, k)
    # 左右の 塔
    for s in (-1, 1):
        x = cx + s * 84
        bricks(d, x - 9, 78, x + 9, 184, W1, 10, 7)
        d.rectangle([x - 9, 78, x + 9, 184], outline=OUT)
        roof([(x - 12, 80), (x, 42), (x + 12, 80)], x - 14, x + 14, 42, 80)
        d.rectangle([x - 11, 79, x + 11, 82], fill=GOLD, outline=OUT)
        d.rectangle([x - 9, 176, x + 9, 184], fill=W2, outline=OUT)
        gem(d, x, 38, 5, 8)
        d.ellipse([x - 4, 90, x + 4, 98], fill=GOLD, outline=OUT)
        d.ellipse([x - 2, 92, x + 2, 96], fill=GEM_L)
        d.rectangle([x - 2, 108, x + 2, 124], fill=OUT)
        d.rectangle([x - 1, 109, x + 1, 123], fill=(250, 214, 130))
    # まんなか
    bricks(d, cx - 36, 74, cx + 36, 186, W1, 14, 8)
    d.rectangle([cx - 36, 74, cx + 36, 186], outline=OUT)
    roof([(cx - 43, 78), (cx, 24), (cx + 43, 78)], cx - 46, cx + 46, 24, 78)
    d.line([(cx - 43, 78), (cx, 24), (cx + 43, 78)], fill=GOLD, width=3)
    d.line([(cx - 45, 80), (cx, 22), (cx + 45, 80)], fill=OUT)
    d.polygon([(cx - 8, 30), (cx, 22), (cx + 8, 30), (cx + 5, 35), (cx - 5, 35)], fill=GOLD, outline=OUT)
    gem(d, cx, 13, 8.5, 12.5)
    for x, y in ((cx - 13, 8), (cx + 13, 6), (cx + 11, 20)):
        d.line([(x - 1, y), (x + 1, y)], fill=GEM_H)
        d.line([(x, y - 1), (x, y + 1)], fill=GEM_H)
    d.rectangle([cx - 38, 124, cx + 38, 128], fill=GOLD, outline=OUT)
    d.line([(cx - 37, 125), (cx + 37, 125)], fill=sh(GOLD, 1.2))
    rose(img, cx, 93, 24)
    for s in (-1, 1):                                               # つけ柱
        a, b = sorted([cx + s * 29, cx + s * 36])
        d.rectangle([a, 129, b, 186], fill=sh(W1, 1.18), outline=OUT)
        d.rectangle([a - 1, 180, b + 1, 186], fill=GOLD, outline=OUT)
        d.rectangle([a - 1, 129, b + 1, 133], fill=GOLD, outline=OUT)
    # とびら（2マスの はば）
    d.ellipse([cx - 25, 132, cx + 24, 176], fill=OUT)
    d.rectangle([cx - 25, 154, cx + 24, 188], fill=OUT)
    d.ellipse([cx - 24, 133, cx + 23, 175], fill=GOLD)
    d.rectangle([cx - 24, 154, cx + 23, 188], fill=GOLD)
    d.ellipse([cx - 20, 137, cx + 19, 171], fill=CLOTH2)
    d.rectangle([cx - 20, 154, cx + 19, 188], fill=CLOTH2)
    for s in (0, 1):
        x = cx - 19 + s * 20
        for y0, y1 in ((154, 168), (171, 185)):
            d.rectangle([x + 2, y0, x + 15, y1], outline=sh(CLOTH, 1.1))
    d.line([(cx - 1, 137), (cx - 1, 188)], fill=OUT)
    d.line([(cx, 137), (cx, 188)], fill=sh(CLOTH, 1.25))
    d.ellipse([cx - 9, 141, cx + 8, 158], fill=GOLD, outline=OUT)
    gem(d, cx - 0.5, 149.5, 4.5, 6.5)
    for x in (cx - 5, cx + 4):
        d.rectangle([x - 1, 168, x, 171], fill=GOLD)
    # 石だん
    d.rectangle([cx - 34, 185, cx + 33, 188], fill=(176, 168, 190), outline=OUT)
    d.rectangle([cx - 38, 188, cx + 37, 191], fill=(146, 138, 162), outline=OUT)
    return img


def lancet_small(img, x, y, w, h, k):
    d = ImageDraw.Draw(img)
    r = w // 2
    a, b = SEASON[k]
    for g, c in ((0, OUT), (1, GOLD), (2, OUT), (3, a)):
        d.ellipse([x + g, y + g, x + w - g, y + g + (r - g) * 2 + 1], fill=c)
        d.rectangle([x + g, y + r, x + w - g, y + h - g], fill=c)
    d.rectangle([x + 3, y + 17, x + w - 3, y + h - 3], fill=b)
    d.polygon([(x + 3, y + 17), (x + w - 3, y + 11), (x + w - 3, y + 17)], fill=b)
    d.rectangle([x + 3, y + 26, x + w - 3, y + 28], fill=sh(a, 1.05))
    d.line([(x + r, y + 3), (x + r, y + h - 3)], fill=OUT)
    d.line([(x + 3, y + 17), (x + w - 3, y + 17)], fill=OUT)


def altar_pic():
    """さいだん（3×2 マス）。うえは からっぽ ＝ 黒宝は イベントの 絵で のせる"""
    img = Image.new('RGBA', (96, 64), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.ellipse([2, 50, 93, 63], fill=(0, 0, 0, 90))
    d.rectangle([4, 50, 91, 60], fill=(124, 112, 146), outline=OUT)   # 石だん
    d.line([(5, 51), (90, 51)], fill=(166, 154, 188))
    d.rectangle([10, 22, 85, 52], fill=(92, 80, 116), outline=OUT)
    d.rectangle([10, 46, 85, 52], fill=STONE2, outline=OUT)
    for x in (14, 74):
        d.rectangle([x, 27, x + 7, 44], fill=GOLD, outline=OUT)
        gem(d, x + 3.5, 35, 3, 6)
    d.rectangle([6, 15, 89, 24], fill=(150, 138, 172), outline=OUT)   # 天板
    d.line([(7, 16), (88, 16)], fill=(196, 186, 216))
    d.rectangle([6, 22, 89, 24], fill=GOLD, outline=OUT)
    d.polygon([(28, 15), (67, 15), (67, 46), (47.5, 54), (28, 46)], fill=CLOTH, outline=OUT)   # かけ布
    d.line([(31, 16), (31, 45), (47, 52), (64, 45), (64, 16)], fill=GOLD)
    d.line([(29, 23), (66, 23)], fill=CLOTH2)
    for k, (x, y) in enumerate(((40, 30), (55, 30), (55, 42), (40, 42))):
        season(d, k, x, y, 0.5)
    gem(d, 47.5, 36, 3.5, 5.5)
    d.ellipse([36, 9, 59, 18], fill=GOLD2, outline=OUT)               # 黒宝の 台座
    d.ellipse([37, 8, 58, 16], fill=GOLD, outline=OUT)
    d.ellipse([42, 10, 53, 14], fill=CLOTH2)
    return img


def gem_event():
    """さいだんの うえの 黒宝（イベントの 絵 32×32）"""
    img = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    glow = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    g = ImageDraw.Draw(glow)
    for r, a in ((15, 36), (12, 56), (9, 80)):
        g.ellipse([15.5 - r, 15.5 - r, 15.5 + r, 15.5 + r], fill=(190, 150, 255, a))
    img.alpha_composite(glow)
    d = ImageDraw.Draw(img)
    gem(d, 15.5, 16, 8, 12)
    for x, y in ((4, 9), (27, 7), (25, 25), (6, 24)):
        d.line([(x - 1, y), (x + 1, y)], fill=GEM_H)
        d.line([(x, y - 1), (x, y + 1)], fill=GEM_H)
    return img


def floor(alt, seed):
    r = random.Random(seed)
    c = (66, 56, 84) if alt else (54, 46, 70)
    img = Image.new('RGBA', (S, S), c + (255,))
    d = ImageDraw.Draw(img)
    p = img.load()
    for _ in range(26):
        p[r.randrange(S), r.randrange(S)] = sh(c, r.choice((0.92, 1.1))) + (255,)
    x = r.randrange(6, 16)                                          # 大理石の すじ
    d.line([(x, 2), (x + 4, 11), (x + 2, 18), (x + 9, 29)], fill=sh(c, 1.22))
    d.line([(0, 31), (31, 31)], fill=sh(c, 0.7))
    d.line([(31, 0), (31, 31)], fill=sh(c, 0.7))
    d.line([(0, 0), (30, 0)], fill=sh(c, 1.16))
    if alt:
        d.polygon([(16, 12), (20, 16), (16, 20), (12, 16)], fill=GOLD2)
        d.point((16, 16), fill=GOLD)
    return img


def carpet(part, end):
    img = Image.new('RGBA', (S, S), CLOTH + (255,))
    d = ImageDraw.Draw(img)
    if part == 'm':
        for y in (-16, 0, 16):
            d.polygon([(15.5, y + 8 + 1), (22, y + 16), (15.5, y + 23), (9, y + 16)], fill=CLOTH2)
            d.point([(15, y + 16), (16, y + 16)], fill=GOLD)
    else:
        a = 1 if part == 'l' else -1
        X = lambda v: v if a == 1 else 31 - v
        d.rectangle(sorted([X(0), X(3)])[:1] + [0] + sorted([X(0), X(3)])[1:] + [31], fill=CLOTH2)
        d.line([(X(4), 0), (X(4), 31)], fill=GOLD)
        d.line([(X(6), 0), (X(6), 31)], fill=GOLD2)
        for y in (0, 16):
            d.polygon([(X(16), y + 4), (X(20), y + 8), (X(16), y + 12), (X(12), y + 8)], fill=CLOTH2)
    if end:
        base = floor(False, 3)
        d.rectangle([0, 26, 31, 31], fill=(0, 0, 0, 0))
        d.line([(0, 22), (31, 22)], fill=GOLD)
        for x in range(0, 32, 2):
            d.line([(x, 26), (x, 29)], fill=GOLD)
        base.alpha_composite(img)
        return base
    return img


def pew(part):
    """ながいす（3マスで 1つ。せなかは 手前）"""
    big = Image.new('RGBA', (96, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    a, b = (96, 62, 70), (70, 42, 54)
    d.ellipse([2, 24, 93, 31], fill=(0, 0, 0, 80))
    d.rectangle([4, 4, 91, 10], fill=CLOTH, outline=OUT)              # すわる ところの ぬの
    d.line([(5, 5), (90, 5)], fill=sh(CLOTH, 1.25))
    d.rectangle([4, 11, 91, 25], fill=a, outline=OUT)
    d.line([(5, 12), (90, 12)], fill=sh(a, 1.3))
    for x in range(10, 88, 13):
        d.rectangle([x, 15, x + 9, 22], outline=b)
    for x in (1, 87):
        d.rectangle([x, 2, x + 7, 28], fill=b, outline=OUT)
        d.rectangle([x, 1, x + 7, 3], fill=GOLD, outline=OUT)
    k = 'lmr'.index(part)
    return big.crop((k * 32, 0, k * 32 + 32, 32))


def candle(f, up):
    """三またの しょく台（2だん）"""
    big = Image.new('RGBA', (32, 64), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    d.ellipse([7, 56, 24, 63], fill=(0, 0, 0, 90))
    d.ellipse([9, 53, 22, 60], fill=GOLD2, outline=OUT)
    d.rectangle([14, 23, 17, 56], fill=GOLD, outline=OUT)
    d.ellipse([12, 38, 19, 44], fill=GOLD, outline=OUT)
    d.arc([5, 16, 26, 38], 0, 180, fill=OUT, width=4)
    d.arc([6, 17, 25, 37], 0, 180, fill=GOLD, width=2)
    r = random.Random(f * 7 + 1)
    for i, x in enumerate((6, 15.5, 25)):
        y = 25 if i != 1 else 21
        d.rectangle([x - 2, y - 8, x + 2, y], fill=(240, 232, 246), outline=OUT)
        d.rectangle([x - 3, y, x + 3, y + 2], fill=GOLD, outline=OUT)
        h = 7 + (f + i) % 3
        sx = r.choice((-1, 0, 1))
        d.polygon([(x - 2.5, y - 10), (x + sx, y - 9 - h), (x + 2.5, y - 10), (x, y - 7)], fill=(190, 120, 255))
        d.polygon([(x - 1, y - 10), (x + sx * 0.5, y - 8 - h * 0.6), (x + 1, y - 10)], fill=(255, 240, 255))
    return big.crop((0, 0, 32, 32) if up else (0, 32, 32, 64))


def light(k):
    """ステンドグラスから さしこむ ひかり（床の うえに すける）"""
    img = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    a, b = SEASON[k]
    d.polygon([(6, 0), (25, 0), (29, 31), (2, 31)], fill=a + (54,))
    for pts, c in (([(9, 3), (15, 3), (14, 14), (7, 14)], b), ([(17, 3), (23, 3), (24, 14), (17, 14)], a),
                   ([(7, 16), (14, 16), (13, 28), (5, 28)], a), ([(17, 16), (25, 16), (27, 28), (17, 28)], b)):
        d.polygon(pts, fill=c + (104,))
    return img


def medal():
    """さいだんの まえの 床の もんしょう（3×3）：四季の しるしが 黒宝を かこむ"""
    n = 96
    img = Image.new('RGBA', (n, n))
    for y in range(3):
        for x in range(3):
            img.paste(floor((x + y) % 2 == 1, 30 + x + y * 3), (x * S, y * S))
    d = ImageDraw.Draw(img)
    c = 47.5
    for r, col in ((46, GOLD2), (45, GOLD), (42, CLOTH2), (39, GOLD), (38, (44, 34, 62))):
        d.ellipse([c - r, c - r, c + r, c + r], fill=col)
    for i in range(16):
        a = i * math.tau / 16
        d.ellipse([c + math.cos(a) * 40.5 - 1, c + math.sin(a) * 40.5 - 1, c + math.cos(a) * 40.5 + 1, c + math.sin(a) * 40.5 + 1], fill=(255, 240, 190))
    for k in range(4):
        a = -math.pi * 3 / 4 + k * math.pi / 2
        x, y = c + math.cos(a) * 25, c + math.sin(a) * 25
        d.ellipse([x - 10, y - 10, x + 10, y + 10], fill=sh(SEASON[k][1], 0.72), outline=GOLD)
        season(d, k, x, y, 0.95)
    d.polygon([(c, c - 34), (c + 12, c), (c, c + 34), (c - 12, c)], outline=GOLD2)
    gem(d, c, c, 10, 15)
    return img


def build(src='Data/Image/Map/mapchip1.png', out='Data/Image/Map/mapchip_kokuhou.png', anim='Data/Image/Map/mapanim.png'):
    """シートを 作る。かえりち：(とおれない チップ, TileAnim.csv の 行)"""
    old = Image.open(src).convert('RGBA')
    img = Image.new('RGBA', (640, ROWS * 64), (0, 0, 0, 0))
    img.paste(old.crop((0, 0, 640, min(old.height, BASE // 10 * 64))), (0, 0))

    def put(sheet, n, pic):
        sheet.paste(pic.resize((64, 64), Image.NEAREST), (n % 10 * 64, n // 10 * 64))

    def grid(pic, first, w, h):
        for y in range(h):
            for x in range(w):
                put(img, first + y * w + x, pic.crop((x * S, y * S, x * S + S, y * S + S)))
    grid(wall_pic(), WALL, 15, 3)
    grid(ext_pic(), EXT, 6, 6)
    grid(altar_pic(), ALTAR, 3, 2)
    grid(medal(), MEDAL, 3, 3)
    put(img, FLOOR, floor(False, 3))
    put(img, FLOOR2, floor(True, 4))
    for k, p in enumerate('lmr'):
        put(img, CARPET_L + k, carpet(p, False))
        put(img, CARPET_BL + k, carpet(p, True))
        put(img, PEW_L + k, pew(p))
    for k in range(4):
        put(img, LIGHT + k, light(k))
    frames, loops = [], []
    for n, up in ((CAND_T, True), (CAND_B, False)):
        pics = [candle(f, up) for f in range(4)]
        put(img, n, pics[0])
        if up:
            loops.append('LOOP,%d,8,%s' % (n, ','.join(str(ANIM_BASE + len(frames) + i) for i in range(4))))
            frames += pics
    img.save(out)
    a = Image.open(anim).convert('RGBA')
    b = Image.new('RGBA', (640, max(a.height, (ANIM_BASE + len(frames) + 9) // 10 * 64)), (0, 0, 0, 0))
    b.paste(a, (0, 0))
    for i, pic in enumerate(frames):
        put(b, ANIM_BASE + i, pic)
    b.save(anim)
    gem_event().save('Data/Image/Event/kokuhou_gem.png')
    door = {EXT + 5 * 6 + 2, EXT + 5 * 6 + 3}                       # 外の とびらの 2マスは とおれる
    blocked = [WALL + i for i in range(45)] + [EXT + i for i in range(36) if EXT + i not in door]
    blocked += [ALTAR + i for i in range(6)] + [PEW_L, PEW_M, PEW_R, CAND_B]
    return blocked, loops
