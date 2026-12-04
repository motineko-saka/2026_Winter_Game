# リュウシ地方の 町・パレス用の チップを 作る（mapchip1.png の 360 番から あと）
#   python make_region_chips.py Data/Image/Map/mapchip1.png Data/Image/Map/mapchip1.png
#   いっしょに Tools/region_chips.json（なまえ → チップ番号）も 書き出す
import colorsys, json, math, os, sys
from PIL import Image

CS = 64          # チップの 大きさ
LP = 32          # 絵を 描く 大きさ（1マス 32 で 描いて 2倍に する）
START_ROW = 36   # 360 番から

OUT = (40, 30, 30, 255)

def rgba(c, a=255):
    return tuple(c[:3]) + (a,)

class Canvas:
    def __init__(self, tw, th):
        self.w, self.h = tw * LP, th * LP
        self.img = Image.new('RGBA', (self.w, self.h), (0, 0, 0, 0))
        self.p = self.img.load()
    def px(self, x, y, c):
        x, y = int(x), int(y)
        if 0 <= x < self.w and 0 <= y < self.h:
            self.p[x, y] = rgba(c)
    def rect(self, x0, y0, x1, y1, c):           # x1,y1 を ふくむ
        for y in range(int(y0), int(y1) + 1):
            for x in range(int(x0), int(x1) + 1):
                self.px(x, y, c)
    def ellipse(self, cx, cy, rx, ry, c):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2 <= 1.0:
                    self.px(x, y, c)
    def outline(self, c=OUT):
        # 絵の まわり（外がわ）に 1ピクセルの ふちを つける
        src = self.img.copy().load()
        for y in range(self.h):
            for x in range(self.w):
                if src[x, y][3] != 0:
                    continue
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    xx, yy = x + dx, y + dy
                    if 0 <= xx < self.w and 0 <= yy < self.h and src[xx, yy][3] != 0 and src[xx, yy][:3] != c[:3]:
                        self.p[x, y] = rgba(c)
                        break
    def tiles(self):
        big = self.img.resize((self.w * 2, self.h * 2), Image.NEAREST)
        out = []
        for ty in range(self.h // LP):
            row = []
            for tx in range(self.w // LP):
                row.append(big.crop((tx * CS, ty * CS, tx * CS + CS, ty * CS + CS)))
            out.append(row)
        return out

def shade(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c[:3])

# ---------------- 1マスの かざり ----------------
def cactus():
    cv = Canvas(1, 1)
    G, GL, GD = (70, 160, 70), (120, 200, 100), (40, 110, 50)
    cv.ellipse(16, 30, 9, 2.5, (0, 0, 0, 60))
    cv.rect(13, 5, 18, 29, G); cv.rect(13, 5, 14, 29, GL); cv.rect(18, 5, 18, 29, GD)
    cv.ellipse(15.5, 6, 3, 3, G)
    cv.rect(6, 12, 9, 20, G); cv.rect(6, 19, 13, 22, G); cv.ellipse(7.5, 12, 2, 2, G)
    cv.rect(22, 9, 25, 17, G); cv.rect(18, 16, 25, 19, G); cv.ellipse(23.5, 9, 2, 2, G)
    for y in range(8, 28, 4):
        cv.px(16, y, (230, 230, 200))
    cv.px(15, 3, (240, 90, 120)); cv.px(16, 3, (240, 90, 120)); cv.px(15, 2, (250, 150, 170))
    cv.outline()
    return cv

def palm():
    cv = Canvas(1, 2)
    T, TD = (170, 120, 70), (120, 80, 45)
    for i, y in enumerate(range(20, 61)):
        x = 15 + int(2 * math.sin(y / 9.0))
        cv.rect(x, y, x + 3, y, T if (y // 3) % 2 else TD)
    L, LL, LD = (60, 160, 70), (110, 200, 90), (35, 110, 50)
    for ang in range(0, 360, 45):
        a = math.radians(ang)
        for t in range(0, 15):
            x = 16 + math.cos(a) * t
            y = 18 + math.sin(a) * t * 0.6 + (t * t) * 0.04
            cv.ellipse(x, y, 2.2 - t * 0.08, 1.6, LD if t > 11 else (LL if ang in (225, 270, 315) else L))
    cv.ellipse(14, 21, 2, 2, (140, 90, 40)); cv.ellipse(18, 22, 2, 2, (120, 75, 35))
    cv.ellipse(16, 62, 8, 1.5, (0, 0, 0, 60))
    cv.outline()
    return cv

def bamboo():
    cv = Canvas(1, 1)
    for x0, top in ((5, 1), (12, 0), (19, 3), (25, 1)):
        for y in range(top, 31):
            c = (110, 180, 80) if y % 8 else (70, 130, 60)
            cv.rect(x0, y, x0 + 2, y, c)
            cv.px(x0, y, (160, 215, 120))
        for y in range(top + 4, 28, 8):
            cv.rect(x0 + 3, y, x0 + 6, y, (90, 170, 80)); cv.rect(x0 + 4, y - 1, x0 + 7, y - 1, (90, 170, 80))
    cv.outline()
    return cv

def tree_recolor(src, canopy, dots=None, seed=3):
    """もとの 丸い木（158）の 葉の 色を かえて、実を つける"""
    out = src.copy()
    p = out.load()
    for y in range(CS):
        for x in range(CS):
            r, g, b, a = p[x, y]
            if a == 0:
                continue
            h, l, s = colorsys.rgb_to_hls(r / 255, g / 255, b / 255)
            if 0.2 < h < 0.45 and s > 0.25:            # 葉の みどり
                nr, ng, nb = colorsys.hls_to_rgb(canopy[0], l * canopy[2], min(1, s * canopy[1]))
                p[x, y] = (int(nr * 255), int(ng * 255), int(nb * 255), a)
    if dots:
        k = seed
        pts = [(18, 16), (36, 12), (44, 24), (24, 30), (40, 34), (14, 26), (30, 20)]
        for (x, y) in pts:
            if p[x, y][3] and p[x + 3, y + 3][3]:
                for dy in range(4):
                    for dx in range(4):
                        if (dx, dy) not in ((0, 0), (3, 0), (0, 3), (3, 3)):
                            p[x + dx, y + dy] = dots + (255,)
                p[x + 1, y + 1] = (255, 255, 230, 255)
    return out

def sunflower():
    cv = Canvas(1, 1)
    for cx, cy, s in ((9, 10, 1.0), (22, 7, 1.1), (16, 18, 0.9)):
        cv.rect(cx, cy + 3, cx, 31, (70, 140, 60))
        cv.ellipse(cx + 3, cy + 10, 3, 1.5, (80, 160, 70))
        for a in range(0, 360, 30):
            r = math.radians(a)
            cv.ellipse(cx + math.cos(r) * 4 * s, cy + math.sin(r) * 4 * s, 2, 2, (250, 205, 40))
        cv.ellipse(cx, cy, 2.6 * s, 2.6 * s, (120, 70, 30))
        cv.px(cx - 1, cy - 1, (160, 100, 40))
    cv.outline()
    return cv

def lantern_post():
    cv = Canvas(1, 1)
    cv.rect(15, 2, 16, 30, (120, 80, 45)); cv.rect(15, 2, 15, 30, (160, 110, 60))
    cv.rect(6, 3, 25, 3, (90, 60, 35))
    for cx in (9, 22):
        cv.rect(cx, 4, cx, 5, (60, 40, 30))
        cv.ellipse(cx + 0.5, 10, 4, 5, (220, 50, 40))
        cv.rect(cx - 3, 6, cx + 4, 6, (40, 30, 30)); cv.rect(cx - 3, 14, cx + 4, 14, (40, 30, 30))
        for y in (8, 11):
            cv.rect(cx - 3, y, cx + 4, y, (180, 30, 30))
        cv.px(cx - 1, 9, (255, 170, 120))
    cv.ellipse(16, 30, 5, 1.5, (0, 0, 0, 60))
    cv.outline()
    return cv

def dragon_statue():
    cv = Canvas(1, 2)
    S, SL, SD = (150, 160, 150), (190, 200, 190), (100, 110, 105)
    cv.rect(4, 48, 27, 61, S); cv.rect(4, 48, 27, 49, SL); cv.rect(4, 60, 27, 61, SD)
    cv.rect(7, 44, 24, 47, SD)
    D, DL, DD = (90, 150, 120), (140, 200, 160), (50, 100, 80)
    # とぐろを まいた 竜
    cv.ellipse(16, 40, 10, 5, D); cv.ellipse(16, 39, 7, 3, DL)
    cv.ellipse(18, 31, 7, 4, D); cv.ellipse(17, 30, 4, 2, DL)
    for y in range(12, 30):
        x = 13 + int(3 * math.sin(y / 4.0))
        cv.rect(x, y, x + 5, y, D); cv.px(x, y, DL)
    cv.ellipse(15, 10, 6, 4, D)          # 頭
    cv.rect(9, 9, 12, 11, D)             # 口
    cv.px(14, 9, (240, 200, 60)); cv.px(13, 9, (250, 230, 120))
    cv.rect(17, 4, 18, 7, (220, 200, 120)); cv.rect(20, 5, 21, 8, (220, 200, 120))   # 角
    for y in range(14, 30, 3):
        cv.px(19 + int(3 * math.sin(y / 4.0)), y, (230, 190, 70))   # たてがみ
    cv.outline()
    return cv

def lighthouse():
    cv = Canvas(1, 3)
    for y in range(20, 92):
        w = 6 + (y - 20) * 4 // 72
        c = (230, 60, 60) if ((y - 20) // 12) % 2 else (245, 245, 240)
        cv.rect(16 - w, y, 15 + w, y, c)
        cv.px(16 - w, y, shade(c, 1.1)); cv.px(15 + w, y, shade(c, 0.75))
    cv.rect(8, 16, 23, 19, (60, 60, 70))
    cv.rect(10, 6, 21, 15, (255, 230, 120)); cv.rect(10, 6, 21, 6, (60, 60, 70))
    for x in (10, 15, 21):
        cv.rect(x, 6, x, 15, (60, 60, 70))
    cv.ellipse(16, 4, 7, 3, (200, 50, 50))
    cv.rect(15, 0, 16, 1, (60, 60, 70))
    cv.rect(13, 80, 18, 91, (90, 70, 60))
    cv.rect(4, 92, 27, 95, (150, 150, 150))
    cv.outline()
    return cv

def boat():
    cv = Canvas(2, 1)
    W, WD, WL = (170, 110, 60), (110, 70, 40), (210, 150, 90)
    for y in range(14, 27):
        inset = (y - 14) // 2
        cv.rect(6 + inset, y, 57 - inset, y, W if y > 16 else WL)
    cv.rect(10, 17, 53, 18, WD)
    cv.rect(30, 2, 31, 16, (100, 70, 40))
    for y in range(3, 14):
        cv.rect(32, y, 32 + (y - 2) * 15 // 11, y, (245, 245, 235))
    cv.ellipse(32, 28, 26, 2, (20, 80, 160, 120))
    cv.outline()
    return cv

def skyscraper(glass, frame):
    cv = Canvas(2, 3)
    x0, x1, y0 = 5, 58, 6
    cv.rect(x0, y0, x1, 92, frame)
    cv.rect(x0, y0, x1, y0 + 2, shade(frame, 1.2))
    for wy in range(y0 + 6, 82, 7):
        for wx in range(x0 + 4, x1 - 3, 7):
            c = glass if (wx * 3 + wy) % 23 else shade(glass, 1.35)
            cv.rect(wx, wy, wx + 4, wy + 4, c)
            cv.px(wx, wy, shade(glass, 1.5))
    cv.rect(x1 - 6, y0, x1, 92, shade(frame, 0.8))
    cv.rect(24, 82, 39, 92, (60, 70, 80)); cv.rect(31, 82, 32, 92, (150, 170, 190))
    cv.rect(22, 80, 41, 81, shade(frame, 0.7))
    cv.rect(30, 0, 31, y0, (120, 120, 130)); cv.px(30, 0, (240, 60, 60))
    cv.rect(x0 - 2, 93, x1 + 2, 95, (150, 150, 155))
    cv.outline()
    return cv

def market_stall(awning):
    cv = Canvas(2, 2)
    A2 = (245, 245, 240)
    for y in range(6, 20):
        for x in range(4, 60):
            cv.px(x, y, awning if ((x - 4) // 7) % 2 == 0 else A2)
    for x in range(4, 60, 7):                  # ひさしの ギザギザ
        cv.ellipse(x + 3, 20, 3.5, 2, awning if ((x - 4) // 7) % 2 == 0 else A2)
    cv.rect(4, 4, 59, 6, shade(awning, 0.7))
    cv.rect(7, 22, 8, 58, (120, 80, 45)); cv.rect(55, 22, 56, 58, (120, 80, 45))
    cv.rect(5, 40, 58, 58, (170, 115, 65)); cv.rect(5, 40, 58, 42, (205, 150, 90))
    for y in (47, 53):
        cv.rect(6, y, 57, y, (140, 90, 50))
    # しなもの（パン・くだもの・うどん）
    goods = [(12, 37, (220, 170, 90)), (19, 37, (240, 80, 60)), (26, 37, (250, 170, 40)),
             (35, 37, (245, 240, 230)), (43, 37, (120, 190, 80)), (51, 37, (220, 170, 90))]
    for gx, gy, gc in goods:
        cv.ellipse(gx, gy, 3.5, 2.8, gc)
        cv.px(gx - 1, gy - 1, shade(gc, 1.25))
    cv.rect(30, 26, 33, 33, (250, 220, 180)); cv.ellipse(31.5, 24, 3, 3, (250, 220, 180))   # 店の 人
    cv.rect(29, 21, 34, 23, (60, 40, 30))
    cv.outline()
    return cv

def japanese_house():
    cv = Canvas(3, 3)
    R, RL, RD = (80, 85, 100), (120, 125, 140), (50, 52, 65)
    # 屋根（かわら）
    for y in range(8, 46):
        inset = max(0, 18 - (y - 8))
        cv.rect(2 + inset // 2, y, 93 - inset // 2, y, R if (y - 8) % 5 else RD)
    for x in range(4, 92, 6):
        cv.rect(x, 12, x, 45, RL)
    cv.rect(10, 4, 85, 9, RD); cv.rect(10, 4, 85, 4, RL)
    cv.rect(6, 2, 12, 6, RD); cv.rect(83, 2, 89, 6, RD)          # 鬼がわら
    # かべ（しっくいと 柱）
    cv.rect(8, 46, 87, 88, (245, 240, 225))
    for x in (8, 30, 48, 66, 87):
        cv.rect(x, 46, x + 1, 88, (110, 70, 40))
    cv.rect(8, 46, 87, 47, (110, 70, 40)); cv.rect(8, 66, 87, 67, (110, 70, 40))
    # しょうじの 入り口
    cv.rect(38, 62, 57, 88, (235, 225, 195))
    for x in (38, 47, 57):
        cv.rect(x, 62, x, 88, (110, 70, 40))
    for y in (62, 70, 79, 88):
        cv.rect(38, y, 57, y, (110, 70, 40))
    cv.rect(13, 52, 25, 60, (190, 170, 130)); cv.rect(70, 52, 82, 60, (190, 170, 130))
    for x0 in (13, 70):
        cv.rect(x0 + 6, 52, x0 + 6, 60, (110, 70, 40))
    cv.rect(6, 89, 89, 93, (150, 150, 150)); cv.rect(40, 89, 55, 95, (170, 170, 165))
    cv.outline()
    return cv

def yagura():
    cv = Canvas(3, 3)
    Wd, WdL = (150, 100, 55), (190, 140, 80)
    cv.rect(8, 6, 87, 14, (180, 50, 50)); cv.rect(4, 4, 91, 7, (120, 40, 40))
    cv.rect(12, 15, 83, 18, Wd)
    for x in (14, 47, 80):
        cv.rect(x, 15, x + 2, 92, Wd); cv.px(x, 40, WdL)
    # 紅白の まく
    for x in range(12, 84):
        c = (230, 50, 50) if (x // 6) % 2 == 0 else (250, 250, 245)
        cv.rect(x, 52, x, 66, c)
    cv.rect(10, 48, 85, 51, Wd); cv.rect(10, 48, 85, 48, WdL)
    cv.rect(10, 67, 85, 69, Wd)
    # ちょうちん
    for i, x in enumerate(range(16, 84, 9)):
        cv.ellipse(x, 24, 3, 4, (230, 60, 40) if i % 2 == 0 else (250, 200, 60))
        cv.px(x - 1, 23, (255, 230, 170))
    cv.rect(12, 20, 84, 20, (60, 40, 30))
    # 太鼓
    cv.ellipse(48, 38, 8, 6, (170, 60, 40)); cv.ellipse(48, 37, 6, 4, (230, 210, 170))
    # はしご
    cv.rect(58, 70, 59, 94, Wd); cv.rect(66, 70, 67, 94, Wd)
    for y in range(72, 94, 5):
        cv.rect(58, y, 67, y, WdL)
    cv.outline()
    return cv

def torii():
    cv = Canvas(4, 2)
    R, RL, RD = (210, 50, 40), (240, 100, 80), (150, 30, 30)
    # 笠木（いちばん 上の 黒い 横木。両はしが そり上がる）
    for x in range(2, 126):
        lift = int(max(0, abs(x - 64) - 48) / 5)
        cv.rect(x, 4 - lift, x, 9 - lift, (40, 35, 35))
        cv.px(x, 4 - lift, (90, 85, 85))
    cv.rect(6, 10, 121, 14, R); cv.rect(6, 10, 121, 10, RL)
    cv.rect(10, 22, 117, 26, R); cv.rect(10, 22, 117, 22, RL)        # 貫
    cv.rect(57, 14, 70, 22, (40, 35, 35)); cv.rect(59, 16, 68, 20, (230, 200, 90))   # 額
    for x0 in (16, 104):
        cv.rect(x0, 10, x0 + 7, 60, R)
        cv.rect(x0, 10, x0 + 1, 60, RL); cv.rect(x0 + 6, 10, x0 + 7, 60, RD)
        cv.rect(x0 - 1, 58, x0 + 8, 63, (40, 35, 35))
    cv.outline()
    return cv

def shrine():
    """神話の土地の 大きな 社（6×3）。屋根の 千木・かつお木、大しめなわ"""
    cv = Canvas(6, 3)
    Wd, WdL, WdD = (160, 105, 60), (200, 145, 90), (110, 70, 40)
    Rf, RfL, RfD = (95, 80, 70), (135, 118, 100), (60, 50, 45)
    # 石だん
    cv.rect(20, 84, 171, 95, (170, 165, 155)); cv.rect(20, 84, 171, 85, (205, 200, 190))
    for y in (88, 92):
        cv.rect(20, y, 171, y, (140, 135, 125))
    # 本殿の かべ
    cv.rect(30, 50, 161, 83, Wd); cv.rect(30, 50, 161, 51, WdL)
    for x in range(30, 162, 16):
        cv.rect(x, 50, x + 2, 83, WdD)
    cv.rect(80, 58, 111, 83, (70, 45, 30))                       # 入り口
    cv.rect(82, 60, 109, 83, (40, 28, 22))
    # 屋根（ひわだ）
    for y in range(14, 50):
        inset = max(0, 28 - (y - 14)) * 2 // 3
        cv.rect(8 + inset, y, 183 - inset, y, Rf if (y - 14) % 6 else RfD)
    for x in range(12, 180, 10):
        cv.rect(x, 24, x, 49, RfL)
    cv.rect(26, 10, 165, 15, RfD); cv.rect(26, 10, 165, 10, RfL)
    # かつお木（屋根の 上の 丸太）
    for x in range(44, 150, 16):
        cv.rect(x, 5, x + 8, 9, (200, 160, 70)); cv.rect(x, 5, x + 8, 5, (240, 210, 120))
    # 千木（両はしの ×）
    for side in (0, 1):
        bx = 26 if side == 0 else 165
        for t in range(14):
            d = t if side == 0 else -t
            cv.rect(bx + d, 10 - t, bx + d + 1, 10 - t, (200, 160, 70))
            cv.rect(bx - d, 10 - t, bx - d + 1, 10 - t, (200, 160, 70))
    # 大しめなわ
    for x in range(56, 137):
        y = 54 + int(5 * math.sin((x - 56) / 80.0 * math.pi))
        cv.rect(x, y - 3, x, y + 3, (225, 200, 130) if (x // 3) % 2 else (190, 160, 90))
    for x in range(66, 130, 14):                                   # しで（白い 紙）
        y = 60 + int(4 * math.sin((x - 56) / 80.0 * math.pi))
        for k in range(4):
            cv.rect(x + (k % 2) * 2, y + k * 3, x + 3 + (k % 2) * 2, y + k * 3 + 2, (250, 250, 250))
    cv.outline()
    return cv

def onsen():
    """温泉（3×3。まわりは 岩、まんなかは にごり湯）"""
    cv = Canvas(3, 3)
    Wt, WtL = (150, 215, 210), (200, 240, 235)
    cv.ellipse(48, 48, 46, 44, (120, 120, 115))
    cv.ellipse(48, 48, 38, 36, Wt)
    for k in range(40):
        a = k / 40.0 * 2 * math.pi
        x = 48 + math.cos(a) * 41
        y = 48 + math.sin(a) * 39
        cv.ellipse(x, y, 4.5, 3.5, (150 + (k * 37) % 40, 150 + (k * 37) % 40, 140 + (k * 37) % 35))
        cv.px(x - 1, y - 1, (210, 210, 200))
    for (x, y) in ((40, 40), (58, 52), (46, 60), (62, 36), (32, 54)):
        cv.ellipse(x, y, 4, 1.5, WtL)
    cv.outline()
    return cv

def ground_from(base_tile, kind):
    """地面チップ（64×64を そのまま 作る）"""
    out = base_tile.copy()
    p = out.load()
    if kind == 'dune':
        for y in range(CS):
            for x in range(CS):
                w = math.sin((x + 2 * math.sin(y / 9.0) * 6) / 64 * 2 * math.pi * 2 + y / 64 * 2 * math.pi * 3)
                if w > 0.93:
                    r, g, b, a = p[x, y]
                    p[x, y] = (max(0, r - 35), max(0, g - 35), max(0, b - 25), a)
                elif w > 0.82:
                    r, g, b, a = p[x, y]
                    p[x, y] = (min(255, r + 15), min(255, g + 15), min(255, b + 10), a)
    elif kind == 'wheat':
        for y in range(CS):
            for x in range(CS):
                p[x, y] = (214, 178, 80, 255)
        for x0 in range(2, CS, 6):
            for y0 in range(4, CS, 16):
                xx = x0 + (3 if (y0 // 16) % 2 else 0)
                for k in range(10):
                    yy = y0 + k
                    if 0 <= xx < CS and 0 <= yy < CS:
                        p[xx, yy] = (240, 205, 110, 255) if k < 4 else (180, 140, 60, 255)
                        if xx + 1 < CS and k < 4:
                            p[xx + 1, yy] = (250, 225, 140, 255)
    return out

# ---------------- パレスの 色 ----------------
PALACE_COLORS = [
    # (名前, 屋根の 色相 0〜1, 彩度の 倍率, 明るさの 倍率, じゅうたんの 色相)
    ('grand',   0.60, 0.9, 0.95, 0.62),   # グランドシティ：あお（都会）
    ('sound',   0.08, 1.0, 1.0, 0.07),    # サラウンドタウン：オレンジ（すな）
    ('tomono',  0.50, 0.75, 0.82, 0.52),    # トモノタウン：みずいろ（うみ）
    ('setoka',  0.00, 1.0, 0.95, 0.00),   # セトカシティ：あか（しょく）
    ('blade',   0.76, 0.8, 0.85, 0.77),   # ブレイドタウン：むらさき（ぶし）
    ('iyokaze', 0.33, 0.9, 0.95, 0.35),   # イヨカゼシティ：みどり（いやし）
    ('waltz',   0.91, 0.9, 1.0, 0.93),    # ワルツタウン：ピンク（まい）
    ('sunny',   0.13, 1.0, 1.0, 0.13),    # サニーシティ：きいろ（はれ）
]

def recolor(tile, hue, sat_k=1.0, light_k=1.0, from_h=(0.08, 0.17), min_s=0.35):
    out = tile.copy()
    p = out.load()
    for y in range(CS):
        for x in range(CS):
            r, g, b, a = p[x, y]
            if a == 0:
                continue
            h, l, s = colorsys.rgb_to_hls(r / 255, g / 255, b / 255)
            lo, hi = from_h
            inside = (lo <= h <= hi) if lo <= hi else (h >= lo or h <= hi)
            if inside and s >= min_s:
                nr, ng, nb = colorsys.hls_to_rgb(hue, min(1, l * light_k), min(1, s * sat_k))
                p[x, y] = (int(nr * 255), int(ng * 255), int(nb * 255), a)
    return out

def chip(ts, n):
    return ts.crop(((n % 10) * CS, (n // 10) * CS, (n % 10) * CS + CS, (n // 10) * CS + CS))

# ---------------- 組み立て ----------------
# おき場所（左上の チップ番号）。360 番から あと
LAYOUT_1x1 = ['cactus', 'bamboo', 'sakura', 'mikan', 'peach', 'sunflower', 'lantern', 'dune', 'wheat', 'autumn']   # 360〜369
LAYOUT = {
    'palm': 370, 'dragon': 371, 'boat': 372, 'lighthouse': 374, 'stall_red': 375, 'stall_green': 377,
    'tower_blue': 400, 'tower_beige': 402, 'jhouse': 404, 'yagura': 407,
    'onsen': 430, 'torii': 433,
    'shrine': 460,
}
PALACE_START = 490      # パレスは 1つ 3行（左6列が 外がわ、右4列が 中の 色ちがい）

def build(src_png, dst_png, json_path):
    ts = Image.open(src_png).convert('RGBA')
    tiles, names = {}, {}
    tree = chip(ts, 158)
    singles = {
        'cactus': cactus(), 'bamboo': bamboo(), 'sunflower': sunflower(), 'lantern': lantern_post(),
        'sakura': tree_recolor(tree, (0.96, 1.3, 1.45), dots=(255, 235, 245)),
        'mikan': tree_recolor(tree, (0.30, 1.0, 0.95), dots=(245, 150, 30)),
        'peach': tree_recolor(tree, (0.28, 1.0, 1.0), dots=(250, 160, 170)),
        'autumn': tree_recolor(tree, (0.06, 1.0, 1.0), dots=(240, 200, 60)),
        'dune': ground_from(chip(ts, 11), 'dune'),
        'wheat': ground_from(chip(ts, 11), 'wheat'),
    }
    for i, name in enumerate(LAYOUT_1x1):
        v = singles[name]
        tiles[360 + i] = v.tiles()[0][0] if isinstance(v, Canvas) else v
        names[name] = 360 + i
    makers = {
        'palm': palm, 'dragon': dragon_statue, 'boat': boat, 'lighthouse': lighthouse,
        'stall_red': lambda: market_stall((220, 60, 50)), 'stall_green': lambda: market_stall((60, 150, 80)),
        'tower_blue': lambda: skyscraper((110, 170, 220), (170, 180, 195)),
        'tower_beige': lambda: skyscraper((120, 150, 190), (210, 195, 170)),
        'jhouse': japanese_house, 'yagura': yagura, 'onsen': onsen, 'torii': torii, 'shrine': shrine,
    }
    for name, n0 in LAYOUT.items():
        grid_img = makers[name]().tiles()
        grid = []
        for ty, row in enumerate(grid_img):
            g = []
            for tx, im in enumerate(row):
                n = n0 + ty * 10 + tx
                assert n not in tiles, (name, n)
                tiles[n] = im
                g.append(n)
            grid.append(g)
        names[name] = grid

    palace_src = [[160 + r * 10 + c for c in range(6)] for r in range(3)]
    inner_src = [58, 43, 36, 37, 46, 47]
    for k, (name, hue, sk, lk, chue) in enumerate(PALACE_COLORS):
        row0 = PALACE_START + k * 30
        grid = []
        for r in range(3):
            grid.append([row0 + r * 10 + c for c in range(6)])
            for c in range(6):
                tiles[row0 + r * 10 + c] = recolor(chip(ts, palace_src[r][c]), hue, sk, lk, from_h=(0.08, 0.17))
        inner = {}
        for i, src_n in enumerate(inner_src):
            n = row0 + (i // 4) * 10 + 6 + (i % 4)
            t = recolor(chip(ts, src_n), chue, 1.0, 1.0, from_h=(0.94, 0.04), min_s=0.3)      # あか → テーマ
            t = recolor(t, chue, 0.9, 0.9, from_h=(0.25, 0.45), min_s=0.2)                    # みどり（はた・王座の クッション）→ テーマ
            tiles[n] = t
            inner[str(src_n)] = n
        names['palace_' + name] = grid
        names['palace_inner_' + name] = inner

    rows = max(n // 10 for n in tiles) + 1
    out = Image.new('RGBA', (640, rows * CS), (0, 0, 0, 0))
    out.paste(ts.crop((0, 0, 640, min(ts.height, START_ROW * CS))), (0, 0))
    for n, im in tiles.items():
        out.paste(im, ((n % 10) * CS, (n // 10) * CS))
    out.save(dst_png)
    with open(json_path, 'w', encoding='utf-8') as f:
        json.dump({'rows': rows, 'chips': names}, f, ensure_ascii=False, indent=1)
    return rows, names

if __name__ == '__main__':
    rows, names = build(sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else 'region_chips.json')
    print('rows', rows)
