# バトル背景（草むら／屋内／砂漠／海）を ドット絵ふうに作る
# 320x180 で描いて 4倍（1280x720）に拡大する
import math
import random
import sys
from PIL import Image, ImageDraw

W, H = 320, 180
SCALE = 4
OUT = sys.argv[1]

# 敵（右上）・味方（左下）の 足もと（BattleScene::GetMonsterLayout を 1280x720 → 1/4 にした位置）
ENEMY = (240, 77, 54, 10)     # 中心x, 中心y, 横半径, 縦半径
PLAYER = (85, 128, 72, 14)
GROUND_Y = 62                 # 地平線


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def dither_vgrad(img, y0, y1, colors):
    """上から下へ、何段かの色を ディザで つなぐ"""
    px = img.load()
    n = len(colors) - 1
    for y in range(y0, y1):
        t = (y - y0) / max(1, (y1 - y0 - 1)) * n
        i = min(int(t), n - 1)
        f = t - i
        for x in range(W):
            c = colors[i + 1] if f * 16 > BAYER[y % 4][x % 4] + 0.5 else colors[i]
            px[x, y] = c


def ellipse(d, cx, cy, rx, ry, fill):
    d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=fill)


def platform(img, spec, top, mid, dark, rim, deco=None):
    """モンスターの 足場（だ円）。下がわを 暗くして 厚みを出す"""
    d = ImageDraw.Draw(img)
    cx, cy, rx, ry = spec
    ellipse(d, cx, cy + 3, rx + 1, ry + 1, rim)
    ellipse(d, cx, cy + 2, rx, ry, dark)
    ellipse(d, cx, cy, rx, ry, mid)
    ellipse(d, cx - rx // 8, cy - ry // 5, int(rx * 0.78), int(ry * 0.62), top)
    if deco:
        deco(d, cx, cy, rx, ry)


def save(img, name):
    img.resize((W * SCALE, H * SCALE), Image.NEAREST).save(f"{OUT}/{name}.png")


def in_ellipse(x, y, cx, cy, rx, ry):
    return ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0


# ------------------------------------------------------------ 草むら
def make_grass():
    rnd = random.Random(1)
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    dither_vgrad(img, 0, GROUND_Y, [(120, 190, 240), (165, 215, 245), (210, 236, 248)])
    # 雲
    for cx, cy, s in [(40, 14, 1.0), (150, 22, 0.8), (275, 10, 1.2)]:
        for dx, dy, r in [(-9, 2, 6), (0, 0, 8), (9, 2, 6), (4, -4, 5)]:
            ellipse(d, cx + dx * s, cy + dy * s, r * s, r * s * 0.7, (250, 252, 255))
    # 遠くの山と 木の列
    for x in range(W):
        h1 = 14 + 6 * math.sin(x / 23.0) + 4 * math.sin(x / 9.0 + 1)
        d.line([(x, GROUND_Y - h1), (x, GROUND_Y)], fill=(130, 175, 150))
    for x in range(-6, W + 6, 7):
        r = 5 + rnd.randint(0, 3)
        ellipse(d, x, GROUND_Y - 4, r, r, (60, 130, 75))
        ellipse(d, x - 1, GROUND_Y - 6, r - 2, r - 2, (80, 155, 85))
    # 地面
    dither_vgrad(img, GROUND_Y, H, [(120, 200, 95), (95, 185, 80), (80, 165, 70)])
    # 草の すじ
    for _ in range(260):
        x, y = rnd.randrange(W), rnd.randrange(GROUND_Y + 3, H)
        if in_ellipse(x, y, *PLAYER[:2], PLAYER[2] + 4, PLAYER[3] + 4) or in_ellipse(x, y, *ENEMY[:2], ENEMY[2] + 4, ENEMY[3] + 4):
            continue
        h = 1 + (y - GROUND_Y) // 30
        d.line([(x, y), (x, y - h)], fill=(70, 150, 60))
        d.point((x + 1, y - h + 1), fill=(150, 215, 110))

    def tufts(d, cx, cy, rx, ry):
        for i in range(-rx + 4, rx - 3, 6):
            yy = cy + int(ry * math.sqrt(max(0, 1 - (i / rx) ** 2))) - 1
            for k, hh in ((0, 4), (2, 6), (4, 3)):
                d.line([(cx + i + k, yy), (cx + i + k - 1, yy - hh)], fill=(55, 135, 55))
                d.point((cx + i + k - 1, yy - hh), fill=(140, 210, 100))

    platform(img, ENEMY, (165, 220, 120), (135, 205, 100), (85, 150, 65), (60, 115, 50), tufts)
    platform(img, PLAYER, (165, 220, 120), (135, 205, 100), (85, 150, 65), (60, 115, 50), tufts)
    save(img, "bg_grass")


# ------------------------------------------------------------ 屋内
def make_indoor():
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    wall_bottom = 70
    dither_vgrad(img, 0, wall_bottom, [(236, 222, 196), (226, 208, 178)])
    # かべの もよう（たてじま）
    for x in range(0, W, 16):
        d.line([(x, 0), (x, wall_bottom - 18)], fill=(222, 204, 172))
    # 腰板
    d.rectangle([0, wall_bottom - 18, W, wall_bottom], fill=(150, 98, 62))
    d.line([(0, wall_bottom - 18), (W, wall_bottom - 18)], fill=(190, 135, 90))
    d.line([(0, wall_bottom - 17), (W, wall_bottom - 17)], fill=(120, 75, 45))
    for x in range(6, W, 24):
        d.rectangle([x, wall_bottom - 14, x + 18, wall_bottom - 4], outline=(125, 80, 50))
    # まど
    for wx in (40, 140, 240):
        d.rectangle([wx - 1, 9, wx + 41, 41], fill=(120, 80, 50))
        dither_box(img, wx + 2, 12, wx + 38, 38, (150, 205, 245), (205, 235, 250))
        d.line([(wx + 20, 12), (wx + 20, 38)], fill=(120, 80, 50))
        d.line([(wx + 2, 25), (wx + 38, 25)], fill=(120, 80, 50))
        d.rectangle([wx - 3, 41, wx + 43, 43], fill=(170, 120, 80))
        # 光のすじ
        d.line([(wx + 6, 14), (wx + 12, 22)], fill=(240, 250, 255))
    # 床（板）
    dither_vgrad(img, wall_bottom, H, [(196, 146, 98), (180, 128, 82), (160, 110, 70)])
    y = wall_bottom
    step = 5
    row = 0
    while y < H:
        d.line([(0, y), (W, y)], fill=(140, 95, 60))
        off = (row * 37) % 60
        for x in range(off, W, 60):
            d.line([(x, y), (x, y + step)], fill=(150, 102, 65))
        y += step
        step += 1
        row += 1

    def rug(d, cx, cy, rx, ry):
        ellipse(d, cx, cy, rx - 4, ry - 2, (175, 60, 70))
        ellipse(d, cx, cy, rx - 8, ry - 4, (205, 85, 90))
        ellipse(d, cx, cy, rx - 14, ry - 6, (230, 195, 120))
        ellipse(d, cx, cy, rx - 18, max(1, ry - 8), (205, 85, 90))

    platform(img, ENEMY, (200, 70, 80), (190, 65, 75), (130, 45, 55), (110, 75, 50), rug)
    platform(img, PLAYER, (200, 70, 80), (190, 65, 75), (130, 45, 55), (110, 75, 50), rug)
    save(img, "bg_indoor")


def dither_box(img, x0, y0, x1, y1, c0, c1):
    px = img.load()
    for y in range(y0, y1 + 1):
        t = (y - y0) / max(1, y1 - y0)
        for x in range(x0, x1 + 1):
            px[x, y] = c1 if t * 16 > BAYER[y % 4][x % 4] + 0.5 else c0


# ------------------------------------------------------------ 砂漠
def make_desert():
    rnd = random.Random(3)
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    dither_vgrad(img, 0, GROUND_Y, [(110, 175, 235), (180, 215, 240), (250, 232, 190)])
    # たいよう
    ellipse(d, 60, 18, 11, 11, (255, 245, 200))
    ellipse(d, 60, 18, 8, 8, (255, 255, 235))
    # 遠くの 砂丘
    for x in range(W):
        h = 10 + 7 * math.sin(x / 31.0 + 0.5) + 3 * math.sin(x / 11.0)
        d.line([(x, GROUND_Y - h), (x, GROUND_Y)], fill=(222, 180, 120))
        h2 = 5 + 4 * math.sin(x / 19.0 + 2)
        d.line([(x, GROUND_Y - h2), (x, GROUND_Y)], fill=(232, 195, 135))
    # サボテン（遠く）
    for cx in (120, 185, 300):
        cactus(d, cx, GROUND_Y - 2, 0.6)
    dither_vgrad(img, GROUND_Y, H, [(242, 210, 150), (232, 195, 132), (215, 172, 110)])
    # 風紋
    for i in range(14):
        y0 = GROUND_Y + 6 + i * 9 + rnd.randint(-2, 2)
        ph = rnd.random() * 6
        for x in range(W):
            y = y0 + int(2 * math.sin(x / 14.0 + ph))
            if (x // 3 + i) % 5 == 0:
                continue
            if in_ellipse(x, y, ENEMY[0], ENEMY[1], ENEMY[2] + 3, ENEMY[3] + 3) or in_ellipse(x, y, PLAYER[0], PLAYER[1], PLAYER[2] + 3, PLAYER[3] + 3):
                continue
            if 0 <= y < H:
                img.putpixel((x, y), (205, 162, 102))
    # 小石
    for _ in range(40):
        x, y = rnd.randrange(W), rnd.randrange(GROUND_Y + 4, H)
        d.point((x, y), fill=(170, 130, 85))
        d.point((x + 1, y), fill=(250, 225, 175))
    cactus(d, 314, 134, 1.3)
    cactus(d, 175, 60, 0.9)

    def ripples(d, cx, cy, rx, ry):
        for k in range(3):
            d.arc([cx - rx + 8 + k * 6, cy - ry + 4 + k * 2, cx + rx - 8 - k * 6, cy + ry - 2 - k], 200, 340, fill=(220, 180, 120))

    platform(img, ENEMY, (250, 225, 170), (238, 205, 145), (200, 155, 95), (170, 125, 75), ripples)
    platform(img, PLAYER, (250, 225, 170), (238, 205, 145), (200, 155, 95), (170, 125, 75), ripples)
    save(img, "bg_desert")


def cactus(d, x, base, s):
    g, dg, lg = (70, 150, 80), (45, 110, 60), (120, 195, 110)
    h = int(22 * s)
    w = max(2, int(4 * s))
    d.rectangle([x - w // 2, base - h, x + w // 2, base], fill=g)
    d.line([(x + w // 2, base - h), (x + w // 2, base)], fill=dg)
    d.line([(x - w // 2, base - h + 1), (x - w // 2, base - 1)], fill=lg)
    aw = max(1, int(3 * s))
    # うで
    ay = base - int(h * 0.55)
    d.rectangle([x - w // 2 - int(6 * s), ay, x - w // 2, ay + aw], fill=g)
    d.rectangle([x - w // 2 - int(6 * s), ay - int(7 * s), x - w // 2 - int(6 * s) + aw, ay + aw], fill=g)
    ay2 = base - int(h * 0.75)
    d.rectangle([x + w // 2, ay2, x + w // 2 + int(5 * s), ay2 + aw], fill=g)
    d.rectangle([x + w // 2 + int(5 * s) - aw, ay2 - int(6 * s), x + w // 2 + int(5 * s), ay2 + aw], fill=dg)


# ------------------------------------------------------------ 海
def make_sea():
    rnd = random.Random(4)
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    horizon = 54
    dither_vgrad(img, 0, horizon, [(95, 170, 235), (150, 205, 245), (220, 240, 250)])
    for cx, cy, s in [(70, 16, 1.1), (210, 12, 0.9), (290, 26, 0.7)]:
        for dx, dy, r in [(-9, 2, 6), (0, 0, 8), (9, 2, 6), (4, -4, 5)]:
            ellipse(d, cx + dx * s, cy + dy * s, r * s, r * s * 0.7, (252, 253, 255))
    # 遠くの 島
    for x in range(150, 205):
        h = 6 * math.sin((x - 150) / 55.0 * math.pi)
        d.line([(x, horizon - h), (x, horizon)], fill=(95, 150, 120))
    dither_vgrad(img, horizon, H, [(70, 160, 215), (45, 130, 200), (30, 105, 180)])
    d.line([(0, horizon), (W, horizon)], fill=(200, 235, 250))
    # 波
    for _ in range(170):
        y = rnd.randrange(horizon + 3, H)
        x = rnd.randrange(W)
        L = 2 + (y - horizon) // 14
        if in_ellipse(x, y, ENEMY[0], ENEMY[1], ENEMY[2] + 6, ENEMY[3] + 5) or in_ellipse(x, y, PLAYER[0], PLAYER[1], PLAYER[2] + 6, PLAYER[3] + 5):
            continue
        d.line([(x, y), (x + L, y)], fill=(150, 215, 240))
        d.line([(x + 1, y + 1), (x + L - 1, y + 1)], fill=(35, 110, 185))
    # 光の きらめき
    for _ in range(25):
        x, y = rnd.randrange(W), rnd.randrange(horizon + 2, horizon + 40)
        d.point((x, y), fill=(255, 255, 255))

    def ring(d, cx, cy, rx, ry):
        # 水面に うかぶ 波紋
        for k in range(3):
            d.ellipse([cx - rx + k * 7, cy - ry + k * 2, cx + rx - k * 7, cy + ry - k * 2], outline=(220, 245, 255) if k == 0 else (160, 220, 245))

    platform(img, ENEMY, (110, 195, 235), (90, 180, 228), (50, 135, 200), (40, 115, 190), ring)
    platform(img, PLAYER, (110, 195, 235), (90, 180, 228), (50, 135, 200), (40, 115, 190), ring)
    save(img, "bg_sea")


make_grass()
make_indoor()
make_desert()
make_sea()
print("done")
