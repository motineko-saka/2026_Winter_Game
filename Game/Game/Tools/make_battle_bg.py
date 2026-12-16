# バトル背景（草むら／屋内／砂漠／海）を ドット絵ふうに作る
# 320x180 で描いて 4倍（1280x720）に拡大する
import math
import os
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



# ============================================================ ダンジョンの 背景
def avoid(x, y, pad=4):
    """モンスターの 足場の 上には かざりを 描かない"""
    return in_ellipse(x, y, ENEMY[0], ENEMY[1], ENEMY[2] + pad, ENEMY[3] + pad) or in_ellipse(x, y, PLAYER[0], PLAYER[1], PLAYER[2] + pad, PLAYER[3] + pad)


def rock_wall(img, rnd, y0, y1, cols, crack, light):
    """ごつごつした 岩の かべ：かげの ついた 岩の かたまりを 奥から 手前へ 積む"""
    d = ImageDraw.Draw(img)
    dither_vgrad(img, y0, y1, cols)
    dark, mid, hi = cols[0], cols[1], cols[2]
    rows = [(y0 + (y1 - y0) * k // 5) for k in range(6)]
    for ri, ry in enumerate(rows):
        x = rnd.randint(-20, 0)
        t = ri / 5
        base = tuple(int(dark[i] + (mid[i] - dark[i]) * t) for i in range(3))
        top = tuple(int(mid[i] + (hi[i] - mid[i]) * t) for i in range(3))
        while x < W + 20:
            rx, rh = rnd.randint(12, 24), rnd.randint(8, 14)
            cy = ry + rnd.randint(-3, 3)
            d.ellipse([x - rx, cy - rh, x + rx, cy + rh], fill=crack)                       # りんかく・かげ
            d.ellipse([x - rx + 1, cy - rh + 1, x + rx - 2, cy + rh - 3], fill=base)
            d.ellipse([x - rx + 3, cy - rh + 2, x + rx // 3, cy - 1], fill=top)              # 左上の 光
            d.line([(x - rx + 5, cy - rh + 3), (x - 2, cy - rh + 2)], fill=light)
            x += rx + rnd.randint(6, 14)


def stalactites(d, rnd, color, tip, n, maxlen):
    for _ in range(n):
        x = rnd.randrange(W)
        L = rnd.randint(4, maxlen)
        w = rnd.randint(2, 5)
        d.polygon([(x - w, 0), (x + w, 0), (x, L)], fill=color)
        d.line([(x - w + 1, 0), (x, L - 1)], fill=tip)


# ------------------------------------------------------------ 洞窟
def make_cave():
    rnd = random.Random(11)
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    rock_wall(img, rnd, 0, GROUND_Y + 4, [(40, 30, 26), (66, 50, 40), (92, 72, 56)], (34, 24, 20), (118, 94, 72))
    stalactites(d, rnd, (104, 82, 64), (150, 124, 98), 24, 16)
    # 奥の くらい 穴
    ellipse(d, 150, GROUND_Y - 10, 26, 15, (24, 18, 16))
    ellipse(d, 150, GROUND_Y - 8, 20, 11, (12, 9, 8))
    # 石じゅん（地面から のびる 岩）
    for x, h in ((24, 26), (60, 16), (205, 20), (300, 30)):
        d.polygon([(x - 7, GROUND_Y + 2), (x + 7, GROUND_Y + 2), (x + 1, GROUND_Y - h)], fill=(84, 64, 50))
        d.line([(x - 5, GROUND_Y + 1), (x, GROUND_Y - h + 3)], fill=(120, 96, 74))
    dither_vgrad(img, GROUND_Y, H, [(110, 86, 64), (96, 74, 54), (78, 60, 44)])
    for _ in range(90):
        x, y = rnd.randrange(W), rnd.randrange(GROUND_Y + 3, H)
        if avoid(x, y):
            continue
        r = rnd.randint(1, 2)
        d.ellipse([x - r, y - r // 2, x + r, y + r // 2 + 1], fill=(70, 54, 40))
        d.point((x - r + 1, y - 1), fill=(150, 122, 94))

    def cracks(d, cx, cy, rx, ry):
        for k in (-1, 1):
            d.line([(cx + k * rx // 3, cy - ry // 2), (cx + k * rx // 4 + 3, cy), (cx + k * rx // 2, cy + ry // 3)], fill=(110, 88, 70))
        for k in range(5):
            x = cx - rx + 8 + k * (2 * rx - 16) // 4
            d.point((x, cy + ry // 2), fill=(200, 175, 140))

    platform(img, ENEMY, (164, 136, 108), (142, 116, 90), (96, 76, 58), (60, 46, 36), cracks)
    platform(img, PLAYER, (164, 136, 108), (142, 116, 90), (96, 76, 58), (60, 46, 36), cracks)
    save(img, "bg_cave")


# ------------------------------------------------------------ チャンピオンロード（たいまつの ある 岩の 道）
def make_victory():
    rnd = random.Random(12)
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    rock_wall(img, rnd, 0, GROUND_Y + 4, [(30, 28, 38), (52, 48, 62), (78, 72, 88)], (24, 22, 30), (110, 104, 124))
    stalactites(d, rnd, (86, 80, 100), (130, 124, 146), 18, 12)
    # たいまつ
    for tx in (46, 160, 274):
        for yy in range(-24, 25):                       # まるく にじむ 火の 光
            for xx in range(-24, 25):
                k = 1 - math.hypot(xx, yy) / 24
                x, y = tx + xx, 30 + yy
                if k <= 0 or not (0 <= x < W and 0 <= y < H):
                    continue
                if k * k * 16 > BAYER[y % 4][x % 4] * 0.6:
                    r, g, b = img.getpixel((x, y))
                    img.putpixel((x, y), (min(255, r + int(90 * k) + 20), min(255, g + int(50 * k) + 8), b))
        d.rectangle([tx - 1, 32, tx + 1, 44], fill=(90, 60, 36))
        d.polygon([(tx - 4, 32), (tx + 4, 32), (tx, 20)], fill=(250, 150, 40))
        d.polygon([(tx - 2, 32), (tx + 2, 32), (tx, 25)], fill=(255, 235, 140))
    dither_vgrad(img, GROUND_Y, H, [(96, 90, 104), (82, 76, 90), (64, 60, 72)])
    # 石だたみの 道
    for i, y in enumerate(range(GROUND_Y + 6, H, 10)):
        off = (i * 9) % 18
        for x in range(-off, W, 18):
            if not avoid(x + 6, y + 3):
                d.rectangle([x, y, x + 15, y + 7], outline=(60, 56, 70))
                d.line([(x + 1, y + 1), (x + 13, y + 1)], fill=(120, 114, 132))

    def rim(d, cx, cy, rx, ry):
        d.ellipse([cx - rx + 6, cy - ry + 2, cx + rx - 6, cy + ry - 2], outline=(230, 190, 90))
        d.ellipse([cx - rx + 10, cy - ry + 4, cx + rx - 10, cy + ry - 4], outline=(160, 130, 70))

    platform(img, ENEMY, (150, 144, 160), (128, 122, 140), (84, 78, 96), (50, 46, 58), rim)
    platform(img, PLAYER, (150, 144, 160), (128, 122, 140), (84, 78, 96), (50, 46, 58), rim)
    save(img, "bg_victory")


# ------------------------------------------------------------ 森（木もれ日）
def make_forest():
    rnd = random.Random(13)
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    dither_vgrad(img, 0, GROUND_Y, [(28, 64, 40), (46, 96, 56), (80, 132, 72)])
    # 奥の 木（うすい）→ 手前の 木（こい）
    for layer, (col, hi, wmin, wmax) in enumerate((((54, 92, 52), (70, 112, 62), 5, 8), ((40, 70, 40), (58, 92, 52), 7, 11))):
        x = rnd.randint(-8, 4)
        while x < W + 10:
            w = rnd.randint(wmin, wmax)
            d.rectangle([x, 0, x + w, GROUND_Y + 2], fill=(col[0] + 20, col[1] - 10, col[2] - 10))
            d.line([(x + 1, 0), (x + 1, GROUND_Y + 1)], fill=(col[0] + 44, col[1] + 6, col[2]))
            x += w + rnd.randint(14, 30) - layer * 4
    # 上の しげみ
    for _ in range(46):
        cx, cy = rnd.randrange(-10, W + 10), rnd.randrange(-6, 22)
        r = rnd.randint(9, 16)
        ellipse(d, cx, cy, r, r * 0.7, (30, 74, 38))
        ellipse(d, cx - 2, cy - 2, r - 4, (r - 4) * 0.6, (52, 108, 52))
    # 木もれ日の すじ
    for sx in (70, 150, 250):
        for k in range(0, 70):
            for w in range(10):
                x, y = sx + k // 2 + w, 14 + k
                if y < GROUND_Y and (x + 2 * y) % 4 == 0:
                    r, g, b = img.getpixel((x, y))
                    img.putpixel((x, y), (min(255, r + 70), min(255, g + 70), min(255, b + 40)))
    dither_vgrad(img, GROUND_Y, H, [(76, 120, 56), (62, 104, 48), (48, 86, 40)])
    # おち葉と 草
    for _ in range(220):
        x, y = rnd.randrange(W), rnd.randrange(GROUND_Y + 3, H)
        if avoid(x, y):
            continue
        if rnd.random() < 0.4:
            d.point((x, y), fill=rnd.choice([(170, 120, 50), (190, 150, 60), (150, 90, 40)]))
            d.point((x + 1, y), fill=(120, 80, 36))
        else:
            h = 1 + (y - GROUND_Y) // 30
            d.line([(x, y), (x, y - h)], fill=(40, 80, 34))
            d.point((x + 1, y - h + 1), fill=(110, 170, 80))
    # 手前の 木の ねっこ
    for x in (6, 312):
        d.rectangle([x - 8, 0, x + 8, H], fill=(58, 40, 28))
        d.line([(x - 6, 0), (x - 6, H)], fill=(90, 64, 42))

    def moss(d, cx, cy, rx, ry):
        for i in range(-rx + 6, rx - 5, 7):
            yy = cy + int(ry * math.sqrt(max(0, 1 - (i / rx) ** 2))) - 1
            d.line([(cx + i, yy), (cx + i - 1, yy - 4)], fill=(40, 96, 40))
            d.point((cx + i + 3, yy - 1), fill=(220, 210, 120))

    platform(img, ENEMY, (110, 160, 80), (88, 140, 66), (56, 96, 44), (64, 46, 30), moss)
    platform(img, PLAYER, (110, 160, 80), (88, 140, 66), (56, 96, 44), (64, 46, 30), moss)
    save(img, "bg_forest")


# ------------------------------------------------------------ 雪原
def make_snow():
    rnd = random.Random(14)
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    dither_vgrad(img, 0, GROUND_Y, [(150, 172, 200), (190, 206, 226), (226, 234, 244)])
    # 雪山
    for (mx, mh, mw) in ((60, 40, 70), (170, 52, 90), (280, 36, 64)):
        d.polygon([(mx - mw, GROUND_Y), (mx, GROUND_Y - mh), (mx + mw, GROUND_Y)], fill=(150, 170, 196))
        d.polygon([(mx, GROUND_Y - mh), (mx + mw, GROUND_Y), (mx + 6, GROUND_Y)], fill=(128, 148, 178))
        d.polygon([(mx - mw * 0.3, GROUND_Y - mh * 0.7), (mx, GROUND_Y - mh), (mx + mw * 0.3, GROUND_Y - mh * 0.7), (mx + 4, GROUND_Y - mh * 0.62), (mx - 6, GROUND_Y - mh * 0.74)], fill=(248, 250, 255))
    # 雪を かぶった もみの木
    for x in (20, 100, 236, 304):
        for k in range(3):
            w = 6 + k * 3
            y = GROUND_Y - 20 + k * 6
            d.polygon([(x - w, y + 7), (x + w, y + 7), (x, y - 2)], fill=(52, 92, 82))
            d.line([(x - w + 2, y + 5), (x, y - 1)], fill=(245, 248, 255))
    dither_vgrad(img, GROUND_Y, H, [(236, 242, 250), (220, 230, 244), (200, 214, 236)])
    for _ in range(70):
        x, y = rnd.randrange(W), rnd.randrange(GROUND_Y + 4, H)
        if avoid(x, y):
            continue
        L = 3 + (y - GROUND_Y) // 16
        d.line([(x, y), (x + L, y)], fill=(184, 200, 226))
        d.line([(x + 1, y - 1), (x + L - 1, y - 1)], fill=(255, 255, 255))
    # ふる 雪
    for _ in range(140):
        x, y = rnd.randrange(W), rnd.randrange(H)
        d.point((x, y), fill=(255, 255, 255))
        if rnd.random() < 0.3:
            d.point((x + 1, y), fill=(255, 255, 255))

    def drift(d, cx, cy, rx, ry):
        for k in range(4):
            x = cx - rx + 10 + k * (2 * rx - 20) // 3
            d.arc([x - 6, cy - 2, x + 6, cy + 4], 200, 340, fill=(170, 190, 220))

    platform(img, ENEMY, (252, 253, 255), (232, 240, 250), (176, 194, 222), (130, 150, 186), drift)
    platform(img, PLAYER, (252, 253, 255), (232, 240, 250), (176, 194, 222), (130, 150, 186), drift)
    save(img, "bg_snow")


# ------------------------------------------------------------ 氷の 洞窟
def make_icecave():
    rnd = random.Random(15)
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    rock_wall(img, rnd, 0, GROUND_Y + 4, [(26, 46, 86), (50, 90, 140), (96, 150, 200)], (22, 40, 80), (170, 215, 245))
    stalactites(d, rnd, (150, 200, 240), (235, 250, 255), 30, 18)
    # 氷の 結晶
    for cx, cy, s in ((30, 50, 1.0), (118, 44, 0.7), (214, 52, 0.9), (296, 46, 1.2)):
        for dx, h in ((-5, 14), (0, 22), (5, 12)):
            x = cx + dx * s
            d.polygon([(x - 3 * s, cy + 12), (x + 3 * s, cy + 12), (x + 3 * s, cy + 12 - h * s), (x, cy + 12 - h * s - 4 * s), (x - 3 * s, cy + 12 - h * s)], fill=(120, 190, 240), outline=(40, 90, 150))
            d.line([(x - 1, cy + 10), (x - 1, cy + 14 - h * s)], fill=(230, 248, 255))
    dither_vgrad(img, GROUND_Y, H, [(170, 210, 240), (140, 186, 228), (110, 160, 212)])
    # つるつるの 床の 光
    for _ in range(40):
        x, y = rnd.randrange(W), rnd.randrange(GROUND_Y + 4, H)
        if avoid(x, y):
            continue
        L = 4 + (y - GROUND_Y) // 10
        d.line([(x, y), (x + L, y - L // 3)], fill=(236, 248, 255))

    def shine(d, cx, cy, rx, ry):
        d.line([(cx - rx // 2, cy - ry // 3), (cx - rx // 4, cy - ry // 2)], fill=(255, 255, 255))
        d.line([(cx + rx // 5, cy + ry // 4), (cx + rx // 2, cy)], fill=(255, 255, 255))

    platform(img, ENEMY, (210, 238, 255), (176, 220, 250), (110, 168, 220), (60, 110, 170), shine)
    platform(img, PLAYER, (210, 238, 255), (176, 220, 250), (110, 168, 220), (60, 110, 170), shine)
    save(img, "bg_icecave")


# ------------------------------------------------------------ 遺跡（ピラミッドの 中）
def make_ruins():
    rnd = random.Random(16)
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    wall_bottom = 66
    dither_vgrad(img, 0, wall_bottom, [(120, 86, 50), (166, 124, 74), (190, 146, 90)])
    # レンガ
    for i, y in enumerate(range(0, wall_bottom, 8)):
        d.line([(0, y), (W, y)], fill=(110, 78, 44))
        for x in range((i % 2) * 12, W, 24):
            d.line([(x, y), (x, y + 8)], fill=(110, 78, 44))
            d.line([(x + 1, y + 1), (x + 10, y + 1)], fill=(206, 166, 110))
    # 壁画（目と 太陽の しるし）
    for cx in (100, 220):
        d.rectangle([cx - 22, 12, cx + 22, 40], fill=(150, 108, 62), outline=(90, 62, 34))
        ellipse(d, cx, 26, 12, 6, (230, 200, 120))
        ellipse(d, cx, 26, 4, 4, (40, 90, 120))
        d.line([(cx - 12, 33), (cx - 16, 38)], fill=(40, 90, 120))
    # 柱
    for px in (20, 160, 300):
        d.rectangle([px - 9, 0, px + 9, wall_bottom], fill=(200, 160, 104))
        d.line([(px - 6, 0), (px - 6, wall_bottom)], fill=(226, 190, 132))
        d.line([(px + 7, 0), (px + 7, wall_bottom)], fill=(150, 112, 66))
        d.rectangle([px - 12, wall_bottom - 6, px + 12, wall_bottom], fill=(170, 130, 80))
    # たいまつの 火
    for tx in (60, 260):
        d.rectangle([tx - 1, 40, tx + 1, 50], fill=(90, 60, 30))
        d.polygon([(tx - 4, 40), (tx + 4, 40), (tx, 28)], fill=(250, 140, 40))
        d.polygon([(tx - 2, 40), (tx + 2, 40), (tx, 33)], fill=(255, 230, 130))
    dither_vgrad(img, wall_bottom, H, [(200, 160, 104), (182, 142, 90), (156, 118, 72)])
    # 石だたみ
    y, step = wall_bottom, 6
    while y < H:
        d.line([(0, y), (W, y)], fill=(140, 104, 62))
        y += step
        step += 2
    for x in range(-200, W + 200, 30):
        d.line([(160 + (x - 160) * 0.3, wall_bottom), (x, H)], fill=(146, 110, 66))
    for _ in range(40):
        x, y = rnd.randrange(W), rnd.randrange(wall_bottom + 3, H)
        if not avoid(x, y):
            d.point((x, y), fill=(232, 200, 140))

    def sun(d, cx, cy, rx, ry):
        d.ellipse([cx - rx // 3, cy - ry // 3, cx + rx // 3, cy + ry // 3], outline=(150, 100, 40))
        for k in range(8):
            a = k * math.pi / 4
            d.line([(cx + math.cos(a) * rx * 0.38, cy + math.sin(a) * ry * 0.38), (cx + math.cos(a) * rx * 0.6, cy + math.sin(a) * ry * 0.6)], fill=(150, 100, 40))

    platform(img, ENEMY, (226, 196, 140), (206, 172, 118), (150, 116, 72), (110, 82, 50), sun)
    platform(img, PLAYER, (226, 196, 140), (206, 172, 118), (150, 116, 72), (110, 82, 50), sun)
    save(img, "bg_ruins")


# ------------------------------------------------------------ おばけやしき
def make_mansion():
    rnd = random.Random(17)
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    wall_bottom = 70
    dither_vgrad(img, 0, wall_bottom, [(30, 20, 40), (52, 34, 64), (70, 46, 82)])
    for x in range(0, W, 14):
        for y in range(4, wall_bottom - 18, 10):
            d.point((x + 7, y), fill=(96, 66, 110))
            d.point((x + 6, y + 1), fill=(86, 58, 100))
        d.line([(x, 0), (x, wall_bottom - 18)], fill=(44, 28, 54))
    # まど（月）
    for wx in (60, 220):
        d.rectangle([wx - 1, 8, wx + 41, 44], fill=(60, 40, 34))
        dither_box(img, wx + 2, 11, wx + 38, 41, (20, 24, 60), (50, 60, 110))
        ellipse(d, wx + 26, 20, 6, 6, (250, 246, 210))
        ellipse(d, wx + 28, 19, 5, 5, (34, 40, 86))
        d.line([(wx + 20, 11), (wx + 20, 41)], fill=(60, 40, 34))
        d.line([(wx + 2, 26), (wx + 38, 26)], fill=(60, 40, 34))
        # やぶれた カーテン
        d.polygon([(wx - 3, 6), (wx + 10, 6), (wx + 4, 30), (wx + 1, 26), (wx - 3, 40)], fill=(110, 30, 50))
    # くもの す
    for k in range(5):
        d.line([(W, 0), (W - 30 + k * 6, 26 - k * 5)], fill=(150, 140, 160))
    for r in (8, 15, 22):
        d.arc([W - r, -r, W + r, r], 90, 180, fill=(150, 140, 160))
    # 腰板
    d.rectangle([0, wall_bottom - 18, W, wall_bottom], fill=(56, 36, 30))
    d.line([(0, wall_bottom - 18), (W, wall_bottom - 18)], fill=(90, 60, 46))
    # ろうそく
    for cx in (150, 20, 300):
        d.rectangle([cx - 2, wall_bottom - 30, cx + 2, wall_bottom - 20], fill=(236, 230, 210))
        d.polygon([(cx - 2, wall_bottom - 30), (cx + 2, wall_bottom - 30), (cx, wall_bottom - 37)], fill=(150, 220, 255))
    dither_vgrad(img, wall_bottom, H, [(70, 48, 40), (58, 40, 34), (44, 30, 26)])
    y, step = wall_bottom, 5
    while y < H:
        d.line([(0, y), (W, y)], fill=(40, 26, 22))
        y += step
        step += 1
    # ほこり
    for _ in range(50):
        x, y = rnd.randrange(W), rnd.randrange(wall_bottom + 3, H)
        if not avoid(x, y):
            d.point((x, y), fill=(110, 90, 80))

    def rug(d, cx, cy, rx, ry):
        ellipse(d, cx, cy, rx - 6, ry - 3, (90, 40, 90))
        ellipse(d, cx, cy, rx - 12, max(1, ry - 6), (120, 60, 120))
        d.line([(cx - rx // 3, cy + ry // 3), (cx - rx // 4, cy + ry // 2 + 1)], fill=(44, 30, 26))

    platform(img, ENEMY, (130, 70, 120), (110, 56, 104), (70, 36, 70), (40, 26, 30), rug)
    platform(img, PLAYER, (130, 70, 120), (110, 56, 104), (70, 36, 70), (40, 26, 30), rug)
    save(img, "bg_mansion")



# ------------------------------------------------------------ パレス（8つ。いろと かざりが ちがう）
PALACE_BG = {
    # なまえ: (かべ, かべの こい色, ふち（金）, じゅうたん, 床の しゅるい, かざり)
    'grand':   ((214, 222, 236), (150, 170, 206), (236, 196, 80), (40, 76, 170), 'marble', 'wind'),
    'sound':   ((214, 176, 120), (170, 128, 74), (240, 204, 110), (196, 110, 50), 'sandstone', 'sand'),
    'sunny':   ((250, 236, 196), (236, 196, 110), (250, 214, 90), (226, 164, 40), 'mosaic', 'sun'),
    'tomono':  ((176, 222, 228), (100, 170, 190), (230, 240, 246), (30, 150, 166), 'aqua', 'sea'),
    'iyokaze': ((176, 128, 84), (120, 84, 54), (240, 214, 140), (60, 150, 90), 'deck', 'onsen'),
    'blade':   ((240, 232, 210), (150, 104, 64), (220, 186, 90), (106, 60, 156), 'tatami', 'blade'),
    'waltz':   ((120, 56, 104), (80, 34, 70), (244, 206, 100), (200, 48, 106), 'checker', 'dance'),
    'setoka':  ((246, 236, 220), (200, 70, 64), (244, 206, 100), (200, 58, 52), 'kitchen', 'feast'),
    # 大宮殿の 四柱・統率者の 間（Tools/make_grand_palace.py の へやと おなじ いろ）
    'homura':  ((126, 44, 44), (92, 28, 34), (240, 196, 92), (200, 50, 40), 'basalt', 'flame'),
    'minamo':  ((60, 122, 170), (38, 86, 132), (236, 240, 246), (40, 156, 184), 'aqua', 'fountain'),
    'hayate':  ((140, 198, 172), (96, 158, 134), (246, 222, 130), (66, 166, 108), 'marble', 'sky'),
    'yumeno':  ((96, 64, 146), (68, 42, 110), (236, 196, 240), (190, 96, 186), 'night', 'moon'),
    'master':  ((236, 230, 218), (200, 190, 174), (242, 200, 84), (170, 30, 52), 'onyx', 'crown'),
    # カミシロタウンの 黒宝の聖堂（Tools/make_kokuhou.py）
    'kokuhou': ((84, 72, 106), (58, 48, 76), (236, 196, 96), (112, 44, 140), 'onyx', 'rose'),
}


def make_palace(name):
    wall, wall2, gold, carpet, floor, deco = PALACE_BG[name]
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    wall_bottom = 70
    dither_vgrad(img, 0, wall_bottom, [shade3(wall, 1.05), wall, shade3(wall, 0.9)])
    # かべの もよう
    if deco in ('wind', 'sun', 'dance', 'feast'):
        for x in range(8, W, 24):
            for y in range(6, wall_bottom - 22, 14):
                d.polygon([(x, y), (x + 3, y + 3), (x, y + 6), (x - 3, y + 3)], fill=wall2)
    elif deco == 'sand':
        for i, y in enumerate(range(0, wall_bottom - 18, 8)):
            d.line([(0, y), (W, y)], fill=wall2)
            for x in range((i % 2) * 12, W, 24):
                d.line([(x, y), (x, y + 8)], fill=wall2)
    elif deco == 'sea':
        for y in range(6, wall_bottom - 22, 12):
            for x in range(-8, W, 16):
                d.arc([x, y, x + 16, y + 10], 180, 360, fill=wall2)
    elif deco in ('onsen',):
        for x in range(0, W, 12):
            d.line([(x, 0), (x, wall_bottom)], fill=wall2)
    elif deco == 'blade':
        for x in range(0, W, 16):
            d.line([(x, 0), (x, wall_bottom - 18)], fill=wall2)
        for y in range(0, wall_bottom - 18, 13):
            d.line([(0, y), (W, y)], fill=wall2)
    # はしら（金の ふち）
    for px in (24, 120, 200, 296):
        d.rectangle([px - 7, 0, px + 7, wall_bottom], fill=shade3(wall, 1.1))
        d.line([(px - 7, 0), (px - 7, wall_bottom)], fill=gold)
        d.line([(px + 7, 0), (px + 7, wall_bottom)], fill=shade3(gold, 0.7))
        d.rectangle([px - 9, wall_bottom - 6, px + 9, wall_bottom], fill=gold)
        d.rectangle([px - 9, 0, px + 9, 4], fill=gold)
    # はた（パレスの いろ）
    for bx in (72, 248):
        d.rectangle([bx - 10, 6, bx + 10, 40], fill=carpet)
        d.polygon([(bx - 10, 40), (bx + 10, 40), (bx, 48)], fill=carpet)
        d.rectangle([bx - 12, 4, bx + 12, 7], fill=gold)
        ellipse(d, bx, 22, 6, 6, gold)
        ellipse(d, bx, 22, 3, 3, carpet)
    # テーマの かざり
    if deco == 'sun':
        for k, c in enumerate([(240, 120, 80), (250, 210, 90), (120, 190, 240), (150, 220, 130)]):
            d.rectangle([140 + (k % 2) * 20, 10 + (k // 2) * 18, 158 + (k % 2) * 20, 26 + (k // 2) * 18], fill=c, outline=(120, 90, 40))
    elif deco == 'sea':
        d.rectangle([140, 8, 180, 44], fill=(40, 110, 170), outline=gold)
        for k in range(5):
            d.point((146 + k * 7, 40 - k * 6), fill=(220, 240, 255))
        d.polygon([(150, 26), (160, 22), (160, 30)], fill=(250, 150, 70))
        d.polygon([(166, 18), (174, 15), (174, 21)], fill=(250, 220, 80))
    elif deco == 'onsen':
        for k in range(3):
            x = 150 + k * 10
            d.line([(x, 40), (x - 3, 30), (x + 2, 22), (x - 2, 12)], fill=(250, 250, 250), width=2)
    elif deco == 'blade':
        d.rectangle([148, 6, 172, 46], fill=(236, 226, 200), outline=(60, 50, 40))
        d.line([(160, 14), (157, 28), (162, 38)], fill=(30, 30, 30), width=2)
        d.line([(136, 50), (184, 50)], fill=(80, 60, 40), width=2)
        d.line([(140, 52), (180, 46)], fill=(200, 200, 210), width=2)
    elif deco == 'dance':
        ellipse(d, 160, 12, 18, 7, gold)
        for k in range(-2, 3):
            d.line([(160 + k * 7, 16), (160 + k * 8, 26)], fill=(250, 240, 200))
            ellipse(d, 160 + k * 8, 27, 2, 2, (255, 255, 220))
    elif deco == 'feast':
        d.rectangle([132, 34, 188, 50], fill=(250, 250, 246), outline=(200, 190, 180))
        ellipse(d, 146, 36, 9, 4, (220, 120, 60))
        ellipse(d, 174, 36, 9, 4, (110, 180, 90))
        ellipse(d, 160, 32, 7, 6, (240, 200, 120))
    elif deco == 'sand':
        d.rectangle([146, 10, 174, 44], fill=shade3(wall, 0.85), outline=wall2)
        ellipse(d, 160, 22, 10, 6, (236, 206, 140))
        ellipse(d, 160, 22, 3, 3, (40, 90, 120))
    elif deco == 'wind':
        for k in range(3):
            d.arc([140 + k * 6, 10 + k * 8, 180 - k * 6, 30 + k * 8], 200, 340, fill=(70, 130, 210), width=2)
    elif deco == 'rose':                                            # 四季の ばら窓と しょく台
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import chips_kokuhou
        chips_kokuhou.rose(img, 160, 30, 28)
        for x in (100, 220):
            d.line([(x, 36), (x, 66)], fill=gold, width=2)
            d.arc([x - 9, 24, x + 9, 42], 0, 180, fill=gold, width=2)
            for k in (-8, 0, 8):
                y = 32 if k else 28
                d.rectangle([x + k - 1, y - 6, x + k + 1, y], fill=(240, 232, 246))
                d.polygon([(x + k - 2, y - 7), (x + k, y - 14), (x + k + 2, y - 7)], fill=(200, 140, 255))
    elif deco in ('flame', 'fountain', 'sky', 'moon', 'crown'):
        # まんなかの 大きな 窓と、左右の かざり
        view = {'flame': [(70, 20, 30), (240, 110, 50)], 'fountain': [(20, 70, 120), (110, 210, 226)], 'sky': [(96, 176, 232), (226, 244, 250)],
                'moon': [(26, 20, 60), (170, 90, 170)], 'crown': [(120, 20, 44), (250, 190, 90)]}[deco]
        d.rectangle([137, 20, 183, 54], fill=gold)
        ellipse(d, 160, 20, 23, 15, gold)
        for y in range(8, 53):
            w = 20 if y > 20 else int(20 * math.sqrt(max(0, 1 - ((20 - y) / 12.0) ** 2)))
            k = (y - 8) / 45
            if w:
                d.line([(160 - w, y), (160 + w, y)], fill=tuple(int(view[0][i] + (view[1][i] - view[0][i]) * k) for i in range(3)))
        if deco == 'flame':
            d.polygon([(142, 52), (156, 28), (164, 28), (178, 52)], fill=(52, 22, 30))
            d.polygon([(156, 28), (164, 28), (162, 36), (158, 34)], fill=(255, 180, 70))
            d.line([(160, 34), (158, 44), (161, 52)], fill=(255, 130, 50))
        elif deco == 'fountain':
            for x, y, c in ((150, 34, (250, 170, 80)), (168, 26, (250, 220, 90)), (166, 43, (250, 130, 130))):
                ellipse(d, x, y, 4, 2, c)
                d.polygon([(x + 4, y), (x + 8, y - 3), (x + 8, y + 3)], fill=c)
            for x, y in ((156, 18), (172, 36), (146, 46)):
                d.ellipse([x - 1, y - 1, x + 1, y + 1], outline=(220, 246, 255))
        elif deco == 'sky':
            for x, y, w in ((150, 26, 8), (168, 36, 9)):
                ellipse(d, x, y, w, 3, (255, 255, 255))
                ellipse(d, x + 2, y - 3, w - 4, 3, (255, 255, 255))
            d.polygon([(141, 52), (156, 42), (179, 52)], fill=(110, 178, 120))
        elif deco == 'moon':
            ellipse(d, 160, 26, 9, 9, (255, 240, 200))
            ellipse(d, 164, 23, 8, 8, (50, 36, 90))
            for x, y in ((146, 30), (175, 34), (150, 44), (168, 46), (148, 18)):
                d.point((x, y), fill=(255, 250, 255))
        else:
            ellipse(d, 160, 36, 8, 8, (255, 240, 180))
            d.polygon([(141, 52), (141, 46), (147, 46), (147, 40), (151, 40), (151, 48), (168, 48), (168, 42), (171, 38), (174, 42), (174, 47), (179, 47), (179, 52)], fill=(70, 18, 40))
        d.line([(160, 6), (160, 52)], fill=gold)
        d.line([(140, 30), (180, 30)], fill=gold)
        for x in (100, 220):                                        # かがり火・水ばん・風車・水晶・しょく台
            d.polygon([(x - 3, 66), (x + 3, 66), (x + 1, 48), (x - 1, 48)], fill=shade3(gold, 0.8))
            if deco in ('flame', 'crown'):
                d.polygon([(x - 8, 40), (x + 8, 40), (x + 4, 48), (x - 4, 48)], fill=gold)
                d.polygon([(x - 6, 40), (x - 5, 32), (x - 2, 34), (x, 22), (x + 3, 33), (x + 6, 30), (x + 6, 40)], fill=(232, 80, 40) if deco == 'flame' else (244, 176, 70))
                d.polygon([(x - 3, 40), (x, 31), (x + 3, 40)], fill=(255, 226, 130))
            elif deco == 'fountain':
                ellipse(d, x, 45, 9, 4, (236, 242, 248))
                ellipse(d, x, 44, 7, 2, (80, 180, 226))
                d.line([(x, 28), (x, 44)], fill=(210, 240, 255))
                d.arc([x - 10, 28, x, 50], 270, 360, fill=(170, 226, 250))
                d.arc([x, 28, x + 10, 50], 180, 270, fill=(170, 226, 250))
            elif deco == 'sky':
                for a in range(4):
                    u = a * math.pi / 2 + 0.4
                    d.polygon([(x, 38), (x + math.cos(u) * 11, 38 + math.sin(u) * 11), (x + math.cos(u + 0.6) * 8, 38 + math.sin(u + 0.6) * 8)], fill=(84, 190, 128) if a % 2 else (250, 222, 120))
            else:
                d.polygon([(x, 22), (x + 7, 34), (x, 48), (x - 7, 34)], fill=(226, 150, 232))
                d.polygon([(x, 22), (x, 48), (x - 7, 34)], fill=(250, 206, 250))
    # 腰板
    d.rectangle([0, wall_bottom - 8, W, wall_bottom], fill=wall2)
    d.line([(0, wall_bottom - 8), (W, wall_bottom - 8)], fill=gold)
    # 床
    if floor == 'checker':
        for y in range(wall_bottom, H, 8):
            for x in range(0, W, 8):
                img.paste((236, 228, 236) if ((x + y) // 8) % 2 == 0 else (60, 40, 70), (x, y, x + 8, y + 8))
    elif floor == 'kitchen':
        for y in range(wall_bottom, H, 8):
            for x in range(0, W, 8):
                img.paste((236, 222, 196) if ((x + y) // 8) % 2 == 0 else (224, 204, 172), (x, y, x + 8, y + 8))   # ひかえめな クリーム色
    else:
        base = {'marble': (236, 236, 240), 'sandstone': (214, 180, 126), 'mosaic': (250, 240, 214), 'aqua': (176, 222, 228),
                'deck': (176, 128, 84), 'tatami': (196, 200, 132),
                'basalt': (84, 58, 60), 'night': (84, 68, 124), 'onyx': (62, 56, 70)}[floor]
        dither_vgrad(img, wall_bottom, H, [shade3(base, 1.04), base, shade3(base, 0.88)])
        y, step = wall_bottom, 6
        while y < H:
            d.line([(0, y), (W, y)], fill=shade3(base, 0.8))
            y += step
            step += 2
        for x in range(-200, W + 200, 32):
            d.line([(160 + (x - 160) * 0.3, wall_bottom), (x, H)], fill=shade3(base, 0.82))
    # じゅうたん（おくから てまえへ ひろがる）
    d.polygon([(148, wall_bottom), (172, wall_bottom), (230, H), (90, H)], fill=carpet)
    d.line([(148, wall_bottom), (90, H)], fill=gold, width=2)
    d.line([(172, wall_bottom), (230, H)], fill=gold, width=2)

    def rim(d, cx, cy, rx, ry):
        d.ellipse([cx - rx + 4, cy - ry + 2, cx + rx - 4, cy + ry - 2], outline=gold)
        d.ellipse([cx - rx + 10, cy - ry + 4, cx + rx - 10, cy + ry - 4], outline=shade3(gold, 0.75))
        for k in range(8):
            a = k * math.pi / 4
            d.point((cx + math.cos(a) * (rx - 7), cy + math.sin(a) * (ry - 3)), fill=(255, 250, 220))

    top = shade3(carpet, 1.25)
    platform(img, ENEMY, top, carpet, shade3(carpet, 0.7), shade3(gold, 0.6), rim)
    platform(img, PLAYER, top, carpet, shade3(carpet, 0.7), shade3(gold, 0.6), rim)
    save(img, "bg_palace_" + name)


def shade3(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c[:3])

if len(sys.argv) > 2:                   # python Tools/make_battle_bg.py Data/Image/Battle homura … その 宮殿の 背景だけ 作る
    for _name in sys.argv[2:]:
        make_palace(_name)
    sys.exit()

make_grass()
make_indoor()
make_desert()
make_sea()
make_cave()
make_victory()
make_forest()
make_snow()
make_icecave()
make_ruins()
make_mansion()
for _name in PALACE_BG:
    make_palace(_name)
print("done")
