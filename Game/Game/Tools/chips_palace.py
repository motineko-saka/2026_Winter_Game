# パレスの しかけと 内装の チップ（make_edge_chips.py から 呼ばれる）
#   1460〜1469 グランドシティ（風）    1470〜1479 サラウンド（砂）   1480〜1489 サニー（光）
#   1490〜1499 トモノ（海）            1500〜1509 イヨカゼ（いやし） 1510〜1519 ブレイド（武士）
#   1520〜1529 ワルツ（おどり）        1530〜1539 セトカ（食）
#   アニメの コマ（mapanim.png）：150〜162 風の 矢印 / 163〜166 ワープの 光 / 170〜173 パレスの 水
#                                 174〜177 ゆげの かべ / 180〜183 おんせん
#   イベントの 絵：curtain.png（ワルツの まく） kitchen_door.png（セトカの とびら）
import math
from PIL import Image, ImageDraw

CS = 64


def noise(x, y, seed=0):
    h = (x * 374761393 + y * 668265263 + seed * 2147483647) & 0xffffffff
    h = (h ^ (h >> 13)) * 1274126177 & 0xffffffff
    return ((h ^ (h >> 16)) & 255) / 255.0


def shade(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c[:3])


def mix(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def tex(base, seed, grain=2, amp=0.10):
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            p[x, y] = shade(base, 1.0 - amp / 2 + amp * noise(x // grain, y // grain, seed)) + (255,)
    return img


def over(base, top):
    out = base.copy()
    out.alpha_composite(top)
    return out


def layer():
    return Image.new('RGBA', (CS, CS), (0, 0, 0, 0))


def tiles(base, line, size=32, seed=1, amp=0.08):
    """四角い タイルの 床"""
    img = tex(base, seed, 3, amp)
    d = ImageDraw.Draw(img)
    for k in range(0, CS, size):
        d.line([(k, 0), (k, CS)], fill=line)
        d.line([(0, k), (CS, k)], fill=line)
    for k in range(0, CS, size):                                  # ふちの 光
        d.line([(k + 1, 1), (k + size - 2, 1)], fill=shade(base, 1.12))
    return img


def statue_base(d, c=(196, 190, 176)):
    d.rectangle([14, 48, 49, 59], fill=shade(c, 0.8), outline=shade(c, 0.45))
    d.rectangle([17, 44, 46, 49], fill=c, outline=shade(c, 0.5))


def shadow(img, cx=32, cy=58, rx=20, ry=4):
    """足もとの かげ（すける ので べつの まいに 描いて 重ねる）"""
    lay = layer()
    ImageDraw.Draw(lay).ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=(0, 0, 0, 70))
    img.alpha_composite(lay)


# ---------------------------------------------------------------- 風（グランドシティ）
WIND_BG = (226, 232, 240)


def wind_arrow(floor, direction, phase):
    """風の 矢印（青い 光の 矢じるしが 3つ ならんで 流れる）。direction 0上 1下 2左 3右"""
    img = floor.copy()
    lay = layer()
    d = ImageDraw.Draw(lay)
    d.rounded_rectangle([4, 4, 59, 59], 10, fill=(120, 180, 236, 70), outline=(70, 130, 210, 200), width=2)
    for k in range(3):
        t = ((k * 22 + phase * 7) % 66) - 4           # 流れる
        a = 255 if 8 < t < 52 else 120
        pts = [(18, t + 10), (32, t - 4), (46, t + 10), (40, t + 10), (32, t + 2), (24, t + 10)]
        d.polygon(pts, fill=(40, 110, 220, a))
        d.line(pts[:3], fill=(220, 240, 255, a), width=1)
    rot = {0: 0, 1: 180, 2: 90, 3: 270}[direction]
    lay = lay.rotate(rot)
    img.alpha_composite(lay)
    return img


def calm_circle(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    d.ellipse([8, 8, 55, 55], fill=(238, 232, 214), outline=(190, 160, 80), width=3)
    d.ellipse([18, 18, 45, 45], outline=(200, 174, 96), width=2)
    for a in range(0, 360, 45):
        r = math.radians(a)
        d.line([(32 + math.cos(r) * 14, 32 + math.sin(r) * 14), (32 + math.cos(r) * 22, 32 + math.sin(r) * 22)], fill=(200, 170, 90), width=2)
    d.ellipse([28, 28, 36, 36], fill=(230, 196, 90))
    return img


def wind_vane(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    shadow(img)
    statue_base(d)
    d.rectangle([30, 10, 33, 44], fill=(120, 126, 140))
    d.polygon([(33, 12), (56, 18), (33, 24)], fill=(76, 140, 220), outline=(30, 70, 140))
    d.polygon([(30, 14), (12, 18), (30, 22)], fill=(236, 200, 80), outline=(140, 110, 30))
    d.ellipse([27, 6, 36, 15], fill=(240, 210, 90), outline=(140, 110, 30))
    return img


# ---------------------------------------------------------------- 砂（サラウンド）
SAND_STONE = (214, 180, 126)


def sandstone(seed=40):
    img = tex(SAND_STONE, seed, 3, 0.10)
    d = ImageDraw.Draw(img)
    for y in (0, 21, 42):
        d.line([(0, y), (CS, y)], fill=shade(SAND_STONE, 0.72))
        off = 16 if (y // 21) % 2 else 0
        for x in range(off, CS + 32, 32):
            d.line([(x, y), (x, y + 21)], fill=shade(SAND_STONE, 0.72))
        d.line([(0, y + 1), (CS, y + 1)], fill=shade(SAND_STONE, 1.1))
    return img


def drained_pit(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    d.ellipse([6, 10, 57, 54], fill=(196, 160, 104), outline=(160, 120, 70), width=2)
    d.ellipse([16, 20, 47, 44], outline=(176, 140, 86))
    for i in range(14):
        x, y = 12 + int(noise(i, 1, 4) * 40), 16 + int(noise(i, 2, 4) * 32)
        d.point((x, y), fill=(240, 214, 160))
    return img


def hourglass(floor, flipped=False):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    shadow(img)
    d.rectangle([14, 6, 49, 11], fill=(150, 100, 46), outline=(80, 50, 20))
    d.rectangle([14, 52, 49, 57], fill=(150, 100, 46), outline=(80, 50, 20))
    d.rectangle([16, 11, 19, 52], fill=(170, 120, 60))
    d.rectangle([44, 11, 47, 52], fill=(170, 120, 60))
    d.polygon([(21, 12), (42, 12), (32, 31), (42, 51), (21, 51), (31, 31)], fill=(200, 230, 245), outline=(110, 140, 160))
    top, bot = ((22, 14, 41, 22), (24, 40, 39, 50)) if not flipped else ((26, 14, 37, 17), (21, 32, 42, 50))
    d.polygon([(top[0], top[1]), (top[2], top[1]), (32, top[3] + 6)], fill=(230, 190, 110))
    d.polygon([(bot[0], bot[3]), (bot[2], bot[3]), (32, bot[1])], fill=(230, 190, 110))
    d.line([(32, 28), (32, 40)], fill=(230, 190, 110))
    return img


def palm_pot(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    shadow(img)
    d.polygon([(20, 42), (44, 42), (40, 58), (24, 58)], fill=(176, 90, 50), outline=(110, 50, 24))
    d.rectangle([30, 22, 34, 44], fill=(140, 96, 50))
    for a in (200, 240, 290, 330, 20):
        r = math.radians(a)
        x2, y2 = 32 + math.cos(r) * 26, 20 + math.sin(r) * 16 + 10
        d.line([(32, 20), (x2, y2)], fill=(60, 140, 60), width=5)
        d.line([(32, 20), (x2, y2)], fill=(110, 190, 90), width=2)
    return img


def sand_wall(glyph=False):
    img = tex((190, 150, 96), 44, 3, 0.10)
    d = ImageDraw.Draw(img)
    for y in range(0, CS, 16):
        d.line([(0, y), (CS, y)], fill=(140, 104, 60))
        off = 16 if (y // 16) % 2 else 0
        for x in range(off, CS + 32, 32):
            d.line([(x, y), (x, y + 16)], fill=(140, 104, 60))
    d.rectangle([0, 56, 63, 63], fill=(150, 112, 66))
    d.line([(0, 56), (63, 56)], fill=(226, 190, 130))
    if glyph:
        d.rectangle([12, 8, 51, 50], fill=(170, 128, 74), outline=(110, 76, 40))
        d.ellipse([20, 14, 43, 30], fill=(236, 206, 140), outline=(110, 76, 40))
        d.ellipse([28, 18, 35, 26], fill=(40, 90, 120))
        d.line([(24, 34), (24, 46)], fill=(110, 76, 40), width=2)
        d.line([(32, 34), (36, 46)], fill=(110, 76, 40), width=2)
        d.line([(40, 34), (40, 46)], fill=(110, 76, 40), width=2)
    return img


def sun_disk(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    d.ellipse([14, 14, 49, 49], fill=(240, 200, 100), outline=(170, 120, 40), width=2)
    for a in range(0, 360, 30):
        r = math.radians(a)
        d.line([(32 + math.cos(r) * 18, 32 + math.sin(r) * 18), (32 + math.cos(r) * 28, 32 + math.sin(r) * 28)], fill=(200, 150, 60), width=2)
    return img


# ---------------------------------------------------------------- 光（サニー）
def sun_mosaic():
    img = tex((250, 240, 214), 50, 2, 0.06)
    d = ImageDraw.Draw(img)
    for k in range(0, CS, 16):
        d.line([(k, 0), (k, CS)], fill=(226, 206, 160))
        d.line([(0, k), (CS, k)], fill=(226, 206, 160))
    for (x, y) in ((8, 8), (40, 40)):
        d.polygon([(x + 8, y), (x + 16, y + 8), (x + 8, y + 16), (x, y + 8)], fill=(246, 206, 96))
    return img


def warp_pad(floor, glow):
    img = floor.copy()
    lay = layer()
    d = ImageDraw.Draw(lay)
    g = int(90 + 120 * glow)
    d.ellipse([4, 8, 59, 56], fill=(255, 236, 140, 90 + g // 3), outline=(200, 140, 30, 255), width=3)
    d.ellipse([14, 16, 49, 48], outline=(255, 250, 220, g), width=2)
    for a in range(0, 360, 60):
        r = math.radians(a + glow * 60)
        d.polygon([(32 + math.cos(r) * 10, 32 + math.sin(r) * 9), (32 + math.cos(r + 0.25) * 24, 32 + math.sin(r + 0.25) * 21),
                   (32 + math.cos(r - 0.25) * 24, 32 + math.sin(r - 0.25) * 21)], fill=(255, 210, 80, g))
    d.ellipse([26, 26, 38, 38], fill=(255, 255, 230, 200))
    img.alpha_composite(lay)
    return img


def mirror_pillar(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    shadow(img)
    d.rectangle([18, 4, 45, 58], fill=(206, 170, 80), outline=(120, 90, 30))
    d.rectangle([22, 8, 41, 52], fill=(190, 220, 240))
    for k in range(4):
        d.line([(24 + k * 4, 50), (38 + k * 1, 12)], fill=(240, 250, 255))
    d.ellipse([26, 0, 37, 10], fill=(255, 220, 90), outline=(150, 110, 30))
    return img


def glass_wall():
    img = Image.new('RGBA', (CS, CS), (236, 226, 196, 255))
    d = ImageDraw.Draw(img)
    cols = [(240, 120, 80), (250, 210, 90), (120, 190, 240), (150, 220, 130)]
    for i in range(4):
        for j in range(3):
            d.rectangle([4 + i * 14, 6 + j * 15, 16 + i * 14, 19 + j * 15], fill=cols[(i + j) % 4], outline=(110, 84, 40))
    d.rectangle([0, 52, 63, 63], fill=(214, 186, 120))
    d.line([(0, 52), (63, 52)], fill=(250, 230, 170))
    return img


# ---------------------------------------------------------------- 海（トモノ）
AQUA = (176, 222, 228)


def aqua_floor():
    img = tiles(AQUA, (120, 176, 190), 32, 60)
    d = ImageDraw.Draw(img)
    for (x, y) in ((16, 16), (48, 48)):
        d.ellipse([x - 4, y - 3, x + 4, y + 3], outline=(240, 252, 255))
    return img


def wet_floor():
    img = tiles(shade(AQUA, 0.82), (96, 150, 166), 32, 61)
    d = ImageDraw.Draw(img)
    for i in range(5):
        x, y = 6 + int(noise(i, 3, 6) * 46), 6 + int(noise(i, 4, 6) * 46)
        d.ellipse([x, y, x + 10, y + 5], fill=(120, 190, 220))
        d.line([(x + 2, y + 1), (x + 6, y + 1)], fill=(230, 248, 255))
    return img


def palace_water(phase):
    img = Image.new('RGBA', (CS, CS), (40, 126, 196, 255))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            k = 0.9 + 0.12 * math.sin((x + phase * 8) / 7.0 + y / 11.0)
            p[x, y] = shade((40, 126, 196), k) + (255,)
    d = ImageDraw.Draw(img)
    for i in range(6):
        x = (int(noise(i, 1, 7) * 60) + phase * 4) % 60
        y = int(noise(i, 2, 7) * 58)
        d.line([(x, y), (x + 8, y)], fill=(170, 220, 250))
    d.rectangle([0, 0, 63, 63], outline=(30, 90, 150))
    return img


def shell_switch(floor, on=False):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    shadow(img)
    statue_base(d, (220, 230, 232))
    c = (250, 160, 170) if not on else (250, 220, 120)
    d.pieslice([10, 6, 53, 52], 180, 360, fill=c, outline=(150, 70, 90))
    for k in range(5):
        a = math.radians(190 + k * 40)
        d.line([(32, 29), (32 + math.cos(a) * 20, 29 + math.sin(a) * 20)], fill=(200, 100, 120), width=2)
    d.rectangle([24, 28, 39, 36], fill=c, outline=(150, 70, 90))
    d.ellipse([28, 20, 35, 27], fill=(255, 255, 255))
    return img


def coral(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    shadow(img)
    d.ellipse([14, 44, 49, 58], fill=(170, 150, 120), outline=(110, 90, 70))
    for (x, h, c) in ((22, 30, (240, 110, 120)), (32, 38, (250, 140, 90)), (42, 28, (240, 110, 160))):
        d.line([(x, 48), (x, 48 - h)], fill=c, width=5)
        d.line([(x, 48 - h // 2), (x - 6, 48 - h // 2 - 8)], fill=c, width=3)
        d.line([(x, 48 - h // 3), (x + 6, 48 - h // 3 - 7)], fill=c, width=3)
    return img


def wave_wall():
    img = Image.new('RGBA', (CS, CS), (214, 236, 240, 255))
    d = ImageDraw.Draw(img)
    for y in (10, 26, 42):
        for x in range(-8, CS, 16):
            d.arc([x, y, x + 16, y + 12], 180, 360, fill=(70, 150, 200), width=3)
    d.rectangle([0, 54, 63, 63], fill=(120, 176, 196))
    d.line([(0, 54), (63, 54)], fill=(236, 250, 255))
    return img


# ---------------------------------------------------------------- いやし（イヨカゼ）
DECK = (176, 128, 84)


def deck():
    img = tex(DECK, 70, 2, 0.10)
    d = ImageDraw.Draw(img)
    for x in range(0, CS, 16):
        d.line([(x, 0), (x, CS)], fill=shade(DECK, 0.62))
        d.line([(x + 1, 0), (x + 1, CS)], fill=shade(DECK, 1.12))
        off = 20 if (x // 16) % 2 else 44
        d.line([(x + 1, off), (x + 15, off)], fill=shade(DECK, 0.7))
    return img


def steam_wall(floor, phase):
    """ゆげの かべ：床と ほとんど 同じ。うすい ゆげが ゆらゆら"""
    img = floor.copy()
    lay = layer()
    d = ImageDraw.Draw(lay)
    for i in range(3):
        x = 14 + i * 16 + int(4 * math.sin(phase * 1.5 + i))
        y = 44 - ((phase * 6 + i * 13) % 34)
        d.ellipse([x - 6, y - 5, x + 6, y + 5], fill=(255, 255, 255, 78))
        d.ellipse([x - 4, y - 11, x + 4, y - 4], fill=(255, 255, 255, 56))
    img.alpha_composite(lay)
    return img


def hot_spring(phase):
    img = Image.new('RGBA', (CS, CS), (120, 196, 200, 255))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            k = 0.94 + 0.08 * math.sin((x - phase * 6) / 9.0 + y / 6.0)
            p[x, y] = shade((120, 196, 200), k) + (255,)
    lay = layer()
    d = ImageDraw.Draw(lay)
    for i in range(3):
        x = 12 + i * 20
        y = 40 - ((phase * 8 + i * 11) % 36)
        d.ellipse([x - 7, y - 5, x + 7, y + 5], fill=(255, 255, 255, 80))
    img.alpha_composite(lay)
    return img


def stone_lantern(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    shadow(img)
    g, dg = (170, 170, 160), (90, 90, 86)
    d.rectangle([26, 40, 37, 56], fill=g, outline=dg)
    d.rectangle([18, 52, 45, 58], fill=g, outline=dg)
    d.rectangle([20, 24, 43, 40], fill=g, outline=dg)
    d.rectangle([26, 28, 37, 36], fill=(255, 220, 120))
    d.polygon([(14, 24), (32, 10), (49, 24)], fill=g, outline=dg)
    d.ellipse([28, 4, 35, 11], fill=g, outline=dg)
    return img


def bamboo_fence():
    img = Image.new('RGBA', (CS, CS), (150, 196, 120, 255))
    d = ImageDraw.Draw(img)
    for x in range(2, CS, 10):
        d.rectangle([x, 4, x + 7, 60], fill=(120, 170, 80), outline=(70, 110, 50))
        for y in (18, 40):
            d.line([(x, y), (x + 7, y)], fill=(70, 110, 50))
        d.line([(x + 2, 6), (x + 2, 58)], fill=(176, 220, 130))
    d.rectangle([0, 22, 63, 26], fill=(150, 100, 60))
    d.rectangle([0, 44, 63, 48], fill=(150, 100, 60))
    return img


def spring_rock(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    for (x, y, r) in ((20, 40, 16), (42, 44, 14), (32, 26, 12)):
        d.ellipse([x - r, y - r, x + r, y + r], fill=(130, 128, 122), outline=(70, 68, 64))
        d.ellipse([x - r // 2 - 2, y - r + 3, x + r // 4, y - r // 3], fill=(176, 174, 166))
    return img


# ---------------------------------------------------------------- 武士（ブレイド）
def tatami_floor():
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            k = 0.94 + 0.06 * ((y // 2) % 2) + 0.05 * noise(x // 4, y, 81)
            p[x, y] = shade((196, 200, 132), k) + (255,)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 63, 3], fill=(60, 80, 50))
    d.rectangle([0, 60, 63, 63], fill=(60, 80, 50))
    return img


def polished_wood():
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            k = 0.9 + 0.12 * math.sin(x / 3.0 + noise(x // 8, y // 16, 82) * 3) * 0.5 + 0.05 * noise(x, y // 4, 83)
            p[x, y] = shade((168, 104, 58), k) + (255,)
    d = ImageDraw.Draw(img)
    for x in (0, 21, 42):
        d.line([(x, 0), (x, CS)], fill=(110, 64, 32))
    for i in range(-64, 64, 26):                       # つやの 光
        for t in range(0, 18):
            x, y = i + t + 20, t * 3
            if 0 <= x < CS and 0 <= y < CS:
                p[x, y] = (236, 196, 150, 255)
    return img


def armor_stand(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    shadow(img)
    d.rectangle([14, 50, 49, 58], fill=(70, 46, 30), outline=(30, 20, 14))
    d.polygon([(20, 26), (44, 26), (48, 50), (16, 50)], fill=(40, 40, 52), outline=(14, 14, 20))
    for y in (32, 38, 44):
        d.line([(19, y), (45, y)], fill=(200, 60, 50), width=2)
    d.ellipse([22, 8, 41, 27], fill=(40, 40, 52), outline=(14, 14, 20))
    d.polygon([(20, 14), (12, 4), (26, 12)], fill=(230, 190, 80))
    d.polygon([(43, 14), (51, 4), (37, 12)], fill=(230, 190, 80))
    d.rectangle([25, 17, 38, 22], fill=(20, 20, 24))
    return img


def bonsai(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    shadow(img)
    d.rectangle([16, 46, 47, 56], fill=(110, 60, 120), outline=(60, 30, 70))
    d.line([(32, 46), (28, 34), (36, 24)], fill=(110, 76, 46), width=4)
    for (x, y, r) in ((22, 30, 9), (40, 22, 10), (32, 16, 8)):
        d.ellipse([x - r, y - r // 1.4, x + r, y + r // 1.4], fill=(60, 120, 60), outline=(30, 70, 34))
    return img


def shoji_wall():
    img = Image.new('RGBA', (CS, CS), (246, 240, 226, 255))
    d = ImageDraw.Draw(img)
    for x in range(0, CS, 16):
        d.line([(x, 0), (x, 52)], fill=(130, 90, 56), width=2)
    for y in range(0, 52, 13):
        d.line([(0, y), (CS, y)], fill=(130, 90, 56), width=2)
    d.rectangle([0, 52, 63, 63], fill=(110, 70, 40))
    d.line([(0, 52), (63, 52)], fill=(176, 124, 80))
    return img


def kakejiku_wall():
    img = shoji_wall()
    d = ImageDraw.Draw(img)
    d.rectangle([20, 4, 43, 50], fill=(236, 226, 200), outline=(60, 50, 40))
    d.rectangle([18, 2, 45, 5], fill=(80, 60, 40))
    d.line([(32, 12), (30, 24), (34, 32), (31, 42)], fill=(30, 30, 30), width=3)
    d.ellipse([34, 12, 40, 18], fill=(200, 40, 40))
    return img


# ---------------------------------------------------------------- おどり（ワルツ）
def ballroom():
    img = Image.new('RGBA', (CS, CS))
    d = ImageDraw.Draw(img)
    for i in range(2):
        for j in range(2):
            c = (236, 228, 236) if (i + j) % 2 == 0 else (60, 40, 70)
            d.rectangle([i * 32, j * 32, i * 32 + 31, j * 32 + 31], fill=c)
    d.line([(2, 2), (12, 2)], fill=(255, 255, 255))
    d.line([(34, 34), (44, 34)], fill=(110, 90, 120))
    return img


STEP_COLORS = {'red': (230, 70, 80), 'blue': (70, 120, 230), 'yellow': (240, 200, 60), 'green': (70, 180, 100)}


def step_tile(color):
    c = STEP_COLORS[color]
    img = Image.new('RGBA', (CS, CS), (50, 34, 60, 255))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([4, 4, 59, 59], 8, fill=c, outline=shade(c, 0.5), width=3)
    d.rounded_rectangle([10, 10, 53, 53], 6, outline=shade(c, 1.3), width=2)
    # 足あと
    for (x, y) in ((24, 36), (38, 24)):
        d.ellipse([x - 5, y - 8, x + 5, y + 6], fill=shade(c, 0.65))
        d.ellipse([x - 3, y - 14, x + 3, y - 9], fill=shade(c, 0.65))
    return img


def mirror_wall():
    img = Image.new('RGBA', (CS, CS), (120, 60, 110, 255))
    d = ImageDraw.Draw(img)
    d.rectangle([6, 4, 57, 52], fill=(200, 220, 236), outline=(230, 190, 80), width=3)
    for k in range(3):
        d.line([(14 + k * 12, 48), (26 + k * 12, 8)], fill=(250, 252, 255), width=2)
    d.rectangle([0, 54, 63, 63], fill=(90, 40, 80))
    d.line([(0, 54), (63, 54)], fill=(230, 190, 80))
    return img


def piano(floor, right):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    if not right:
        d.rectangle([8, 10, 63, 50], fill=(24, 20, 26), outline=(0, 0, 0))
        d.rectangle([14, 50, 18, 60], fill=(24, 20, 26))
        d.rectangle([12, 14, 63, 22], fill=(250, 250, 250))
        for x in range(14, 64, 6):
            d.rectangle([x, 14, x + 2, 19], fill=(20, 20, 20))
    else:
        d.pieslice([-40, 6, 56, 58], 270, 450, fill=(24, 20, 26), outline=(0, 0, 0))
        d.rectangle([40, 50, 44, 60], fill=(24, 20, 26))
        d.line([(4, 20), (40, 30)], fill=(220, 190, 90), width=2)
    return img


def stage_floor():
    img = tex((150, 90, 60), 91, 2, 0.08)
    d = ImageDraw.Draw(img)
    for y in range(0, CS, 12):
        d.line([(0, y), (CS, y)], fill=(100, 56, 36))
    return img


# ---------------------------------------------------------------- 食（セトカ）
def kitchen_floor():
    """セトカの 床：あたたかい クリーム色の タイル（目に やさしい ひかえめな もよう）"""
    base = (236, 222, 196)
    img = tex(base, 95, 3, 0.05)
    d = ImageDraw.Draw(img)
    for k in range(0, CS, 32):
        d.line([(k, 0), (k, CS)], fill=(214, 194, 162))
        d.line([(0, k), (CS, k)], fill=(214, 194, 162))
    for (x, y) in ((0, 0), (32, 0), (0, 32), (32, 32), (64, 0), (0, 64), (64, 64), (64, 32), (32, 64)):
        d.polygon([(x, y - 4), (x + 4, y), (x, y + 4), (x - 4, y)], fill=(204, 140, 110))   # タイルの すみの 小さな ひしがた
    return img


def counter(floor, item):
    """材料の 台（item：bread fish veg mush spice）"""
    img = floor.copy()
    d = ImageDraw.Draw(img)
    d.rectangle([4, 26, 59, 60], fill=(150, 100, 60), outline=(80, 50, 30))
    d.rectangle([4, 22, 59, 30], fill=(236, 226, 206), outline=(140, 120, 100))
    d.rectangle([10, 38, 53, 54], outline=(110, 70, 40))
    if item == 'bread':
        d.ellipse([16, 6, 47, 26], fill=(220, 160, 80), outline=(140, 90, 40))
        for x in (24, 32, 40):
            d.line([(x - 3, 10), (x + 2, 20)], fill=(250, 210, 140), width=2)
    elif item == 'fish':
        d.ellipse([14, 10, 44, 24], fill=(150, 190, 220), outline=(60, 100, 140))
        d.polygon([(44, 17), (54, 9), (54, 25)], fill=(150, 190, 220), outline=(60, 100, 140))
        d.ellipse([18, 14, 22, 18], fill=(20, 20, 30))
    elif item == 'veg':
        d.polygon([(22, 26), (30, 6), (36, 26)], fill=(240, 130, 40), outline=(160, 70, 20))
        d.line([(30, 6), (26, 0)], fill=(60, 160, 60), width=3)
        d.ellipse([36, 12, 52, 26], fill=(80, 170, 70), outline=(40, 100, 40))
    elif item == 'mush':
        d.pieslice([16, 6, 48, 30], 180, 360, fill=(200, 60, 50), outline=(120, 30, 30))
        d.rectangle([28, 18, 36, 26], fill=(246, 236, 220))
        for (x, y) in ((24, 12), (36, 10), (30, 15)):
            d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=(255, 255, 255))
    elif item == 'spice':
        for k, c in enumerate(((200, 60, 40), (230, 190, 60), (110, 80, 50))):
            x = 16 + k * 12
            d.rectangle([x, 10, x + 9, 26], fill=c, outline=shade(c, 0.5))
            d.rectangle([x + 1, 6, x + 8, 10], fill=(90, 90, 96))
    return img


def cauldron(floor, glow=0):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    shadow(img, rx=24)
    d.polygon([(16, 50), (12, 58), (20, 58)], fill=(50, 46, 46))
    d.polygon([(48, 50), (44, 58), (52, 58)], fill=(50, 46, 46))
    d.ellipse([8, 20, 55, 58], fill=(60, 56, 56), outline=(20, 18, 18))
    d.ellipse([10, 16, 53, 32], fill=(150, 200, 90), outline=(20, 18, 18), width=2)
    for (x, y) in ((22, 22), (36, 20), (44, 26)):
        d.ellipse([x - 3, y - 3, x + 3, y + 3], fill=(200, 240, 140))
    for k in range(3):
        x = 18 + k * 13
        d.arc([x, 0, x + 10, 16], 200, 340, fill=(250, 250, 250), width=2)
    return img


def recipe_board(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    d.rectangle([28, 40, 35, 60], fill=(110, 70, 40))
    d.rectangle([8, 4, 55, 42], fill=(60, 80, 60), outline=(120, 80, 40), width=3)
    for y in (12, 20, 28, 34):
        d.line([(14, y), (48, y)], fill=(236, 236, 220), width=2)
    return img


def banquet(floor):
    img = floor.copy()
    d = ImageDraw.Draw(img)
    d.rectangle([0, 14, 63, 50], fill=(250, 250, 246), outline=(200, 200, 190))
    d.rectangle([0, 46, 63, 56], fill=(176, 60, 60))
    d.ellipse([8, 18, 30, 36], fill=(236, 236, 236), outline=(160, 160, 160))
    d.ellipse([12, 22, 26, 32], fill=(220, 120, 60))
    d.ellipse([34, 18, 56, 36], fill=(236, 236, 236), outline=(160, 160, 160))
    d.ellipse([38, 22, 52, 32], fill=(110, 180, 90))
    return img


# ---------------------------------------------------------------- まとめ
def build(put, chip, ts):
    marble = chip(ts, 190)
    for k in range(4):
        put(wind_arrow(marble, k, 0), 1460 + k)
    put(calm_circle(marble), 1464)
    put(wind_vane(marble), 1465)

    ss = sandstone()
    put(ss, 1470)
    put(drained_pit(ss), 1471)
    put(hourglass(ss), 1472)
    put(palm_pot(ss), 1473)
    put(sand_wall(), 1474)
    put(sand_wall(True), 1475)
    put(sun_disk(ss), 1476)
    put(hourglass(ss, True), 1477)

    sm = sun_mosaic()
    put(sm, 1480)
    put(warp_pad(sm, 0.5), 1481)
    put(mirror_pillar(sm), 1482)
    put(glass_wall(), 1483)

    af = aqua_floor()
    put(af, 1490)
    put(palace_water(0), 1491)
    put(shell_switch(af), 1492)
    put(coral(af), 1493)
    put(wet_floor(), 1494)
    put(wave_wall(), 1495)
    put(shell_switch(af, True), 1496)

    dk = deck()
    put(dk, 1500)
    put(steam_wall(dk, 0), 1501)
    put(hot_spring(0), 1502)
    put(stone_lantern(dk), 1503)
    put(bamboo_fence(), 1504)
    put(spring_rock(dk), 1505)

    tt = tatami_floor()
    put(tt, 1510)
    put(polished_wood(), 1511)
    put(armor_stand(tt), 1512)
    put(bonsai(polished_wood()), 1513)
    put(shoji_wall(), 1514)
    put(kakejiku_wall(), 1515)
    put(armor_stand(polished_wood()), 1516)

    bf = ballroom()
    put(bf, 1520)
    for k, c in enumerate(('red', 'blue', 'yellow', 'green')):
        put(step_tile(c), 1521 + k)
    put(mirror_wall(), 1525)
    sf = stage_floor()
    put(piano(sf, False), 1526)
    put(piano(sf, True), 1527)
    put(sf, 1528)

    kf = kitchen_floor()
    put(kf, 1530)
    put(recipe_board(kf), 1531)
    put(cauldron(kf), 1532)
    for k, it in enumerate(('bread', 'fish', 'veg', 'mush', 'spice')):
        put(counter(kf, it), 1533 + k)
    put(banquet(kf), 1538)


def anim_rows(chip, ts):
    """mapanim.png の 15〜18 行め（150〜189）"""
    marble = chip(ts, 190)
    rows = {}
    for k in range(4):                                   # 150〜152 上 / 153〜155 下 / 156〜158 左 / 160〜162 右
        base = 150 + k * 3 if k < 3 else 160
        for f in range(3):
            rows[base + f] = wind_arrow(marble, k, f * 3)
    sm = sun_mosaic()
    for f in range(4):
        rows[163 + f] = warp_pad(sm, 0.5 + 0.5 * math.sin(f * math.pi / 2))
    for f in range(4):
        rows[170 + f] = palace_water(f)
    dk = deck()
    for f in range(4):
        rows[174 + f] = steam_wall(dk, f)
        rows[180 + f] = hot_spring(f)
    return rows


ANIMS = [   # TileAnim.csv に 書く 行
    'LOOP,1460,8,150,151,152', 'LOOP,1461,8,153,154,155', 'LOOP,1462,8,156,157,158', 'LOOP,1463,8,160,161,162',
    'LOOP,1481,10,163,164,165,166', 'LOOP,1491,14,170,171,172,173', 'LOOP,1501,16,174,175,176,177',
    'LOOP,1502,14,180,181,182,183',
]


def event_images():
    """イベントの 絵（32x32 の 3x4 では なく、1まいの 64x64 で よい：Event.csv の 画像欄に そのまま 書く）"""
    out = {}
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))     # ワルツの まく
    d = ImageDraw.Draw(img)
    for x in range(0, CS, 8):
        c = (176, 30, 60) if (x // 8) % 2 == 0 else (140, 20, 44)
        d.rectangle([x, 0, x + 7, 63], fill=c)
    d.rectangle([0, 0, 63, 7], fill=(230, 190, 80))
    for x in range(4, CS, 16):
        d.ellipse([x - 3, 4, x + 3, 10], fill=(250, 220, 120))
    out['curtain'] = img
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))     # セトカの とびら
    d = ImageDraw.Draw(img)
    d.rectangle([6, 2, 57, 63], fill=(160, 104, 60), outline=(80, 50, 26), width=3)
    d.rectangle([12, 8, 51, 30], outline=(110, 70, 40), width=2)
    d.rectangle([12, 36, 51, 58], outline=(110, 70, 40), width=2)
    d.ellipse([18, 12, 45, 28], fill=(250, 240, 220), outline=(110, 70, 40))
    d.line([(26, 20), (38, 20)], fill=(110, 70, 40), width=2)
    d.ellipse([46, 32, 52, 38], fill=(230, 190, 80))
    out['kitchen_door'] = img
    return out
