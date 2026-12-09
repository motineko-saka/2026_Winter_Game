# -*- coding: utf-8 -*-
"""
まりもん UI スキン生成スクリプト（ドット絵版：黒・赤・金 / HGSS 時代の 携帯機 RPG ふう）

  python Tools/make_ui_skin.py        （Game/Game フォルダで実行）

Data/Image/UI/Skin/ に UI 画像を書き出す（タイトル画像は 作らない）。
絵は 1ドット＝1ピクセルで 描いてから、とびとびに（ニアレストで）2倍・3倍に している。
9スライス画像の「角の大きさ」は Scr/GameSystem/UI/UiSkin.cpp の表と そろえること
（表の 値は 拡大した あとの ピクセル数）。
"""
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "Data", "Image", "UI", "Skin")
FONT_LOGO = os.path.join(ROOT, "Data", "Font", "PixelMplus12-Bold.ttf")

SCALE = 2  # 1ドットを 2x2 ピクセルに

# ------------------------------------------------------------------
# パレット（色数を しぼる）
# ------------------------------------------------------------------
PAL = {
    ".": None,          # とうめい
    "K": "#0c0608",     # りんかく
    "D": "#1c0a10",     # まどの 中
    "d": "#2a0f18",     # まどの 中（明るめ）
    "r": "#4a0c1a",     # こい 深紅
    "R": "#8a1830",     # 深紅
    "E": "#c8304a",     # 明るい 赤
    "e": "#f06a80",     # 赤の ハイライト
    "o": "#6a4410",     # こい 金
    "G": "#c8902a",     # 金
    "g": "#f0c858",     # 明るい 金
    "W": "#fff0b0",     # 金の ハイライト
    "w": "#f8f0d8",     # クリーム
    "s": "#3a2a2e",     # くらい 灰
    "S": "#6a5a56",     # 灰
}


def rgba(c, a=255):
    if c is None:
        return (0, 0, 0, 0)
    c = PAL.get(c, c)
    if c is None:
        return (0, 0, 0, 0)
    c = c.lstrip("#")
    return (int(c[0:2], 16), int(c[2:4], 16), int(c[4:6], 16), a)


class Pix:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        self.px = self.im.load()

    def set(self, x, y, c, a=255):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[x, y] = rgba(c, a)

    def get(self, x, y):
        return self.px[x, y]

    def rect(self, x1, y1, x2, y2, c, a=255):  # x2,y2 を ふくむ
        for y in range(y1, y2 + 1):
            for x in range(x1, x2 + 1):
                self.set(x, y, c, a)

    def art(self, rows, ox=0, oy=0):
        for y, row in enumerate(rows):
            for x, ch in enumerate(row):
                if ch != ".":
                    self.set(ox + x, oy + y, ch)

    def out(self, scale=SCALE):
        return self.im.resize((self.w * scale, self.h * scale), Image.NEAREST)


def save(img, name):
    os.makedirs(OUT, exist_ok=True)
    img.save(os.path.join(OUT, name), optimize=True)
    print("  ", name, img.size)


# ------------------------------------------------------------------
# 角の まるい わく（ドットの 層で 描く）
# ------------------------------------------------------------------
def depth(x, y, w, h, r):
    """ふちからの 深さ（角は ドットで まるく）"""
    dx = min(x, w - 1 - x)
    dy = min(y, h - 1 - y)
    if dx < r and dy < r:
        cx = r - 0.5 - dx
        cy = r - 0.5 - dy
        return int(math.floor(r - math.sqrt(cx * cx + cy * cy) + 0.35))
    return min(dx, dy)


def framed(w, h, layers, fill, r=3, fill_top=None):
    """layers：外がわから じゅんに 色。fill：中の 色。fill_top：中の 上の すじ [(色,行数)…]"""
    p = Pix(w, h)
    n = len(layers)
    for y in range(h):
        for x in range(w):
            d = depth(x, y, w, h, r)
            if d < 0:
                continue
            if d < n:
                p.set(x, y, layers[d])
            else:
                p.set(x, y, fill)
    if fill_top:
        y = n
        for c, rows in fill_top:
            for _ in range(rows):
                for x in range(w):
                    if depth(x, y, w, h, r) >= n:
                        p.set(x, y, c)
                y += 1
    return p


STUD = ["..K..",
        ".KEK.",
        "KEeEK",
        ".KRK.",
        "..K.."]


def studs(p, art=STUD, inset=0):
    n = len(art)
    for (ox, oy) in ((inset, inset), (p.w - n - inset, inset), (inset, p.h - n - inset), (p.w - n - inset, p.h - n - inset)):
        p.art(art, ox, oy)


# ---- まど ----
def make_window():
    # 金の 3だん ふち＋深紅の 内線、四すみに ルビーの びょう
    p = framed(20, 20, ["K", "g", "G", "o", "K", "r"], "D", r=4)
    studs(p)
    return p.out()            # 40x40 / 角 12


def make_window_sub():
    p = framed(14, 14, ["K", "g", "o", "K", "r"], "D", r=3)
    return p.out()            # 28x28 / 角 10


def make_status():
    # バトルの HP 板
    p = framed(24, 20, ["K", "g", "G", "o", "K", "r"], "D", r=3)
    studs(p)
    return p.out()            # 48x40 / 角 14


def make_plate():
    p = framed(14, 12, ["K", "g", "o"], "R", r=2, fill_top=[("E", 1)])
    return p.out()            # 28x24 / 角 8


def make_card(sel):
    if sel:
        p = framed(16, 16, ["K", "g", "G", "K"], "r", r=3, fill_top=[("R", 1)])
        studs(p, [".K.", "KeK", ".K."])
    else:
        p = framed(16, 16, ["K", "o", "K"], "D", r=3)
    return p.out()            # 32x32 / 角 10


def make_cell(sel):
    if sel:
        p = framed(10, 10, ["K", "g", "G"], "R", r=2, fill_top=[("E", 1)])
    else:
        p = framed(10, 10, ["K", "s"], "D", r=2)
    return p.out()            # 20x20 / 角 6


def make_select():
    # えらんでいる 行：深紅の おび＋金の すじ、左に 金の ふた
    p = Pix(12, 8)
    p.rect(0, 0, 11, 7, "R")
    p.rect(0, 0, 11, 0, "g")
    p.rect(0, 1, 11, 1, "E")
    p.rect(0, 7, 11, 7, "o")
    p.rect(0, 0, 1, 7, "g")
    p.set(1, 7, "G")
    return p.out()            # 24x16 / 角 よこ6 たて4


def make_mark():
    p = Pix(8, 8)
    p.rect(0, 0, 7, 7, "G", 90)
    for i in range(8):
        for (x, y) in ((i, 0), (i, 7), (0, i), (7, i)):
            p.set(x, y, "g")
    return p.out()            # 16x16 / 角 4


def make_topbar():
    p = Pix(4, 24)
    p.rect(0, 0, 3, 20, "D")
    for x in range(4):        # 少し 模様（市松）
        for y in range(0, 20):
            if (x + y) % 4 == 0:
                p.set(x, y, "d")
    p.rect(0, 21, 3, 21, "R")
    p.rect(0, 22, 3, 22, "g")
    p.rect(0, 23, 3, 23, "o")
    return p.out()            # 8x48


# ---- 小物 ----
def make_cursor():
    rows = ["KK......",
            "KgK.....",
            "KWgK....",
            "KggGK...",
            "KgGGoK..",
            "KgGEGoK.",
            "KgGGoK..",
            "KgGoK...",
            "KGoK....",
            "KoK.....",
            "KK......"]
    p = Pix(8, 11)
    p.art(rows)
    return p.out()            # 16x22


HEART = [".KK.KK.",
         "KeEKERK",
         "KEERRRK",
         "KERRRrK",
         ".KRRrK.",
         "..KrK..",
         "...K..."]

HEART_BIG = [".KKK.KKK.",
             "KeeEKERRK",
             "KeEEERRrK",
             "KEERRRRrK",
             "KERRRRRrK",
             ".KRRRRrK.",
             "..KRRrK..",
             "...KrK...",
             "....K...."]


def make_heart(rows):
    p = Pix(len(rows[0]), len(rows))
    p.art(rows)
    return p.out()


def make_arrow(up):
    rows = ["...K...",
            "..KgK..",
            ".KgGGK.",
            "KKKKKKK"]
    if not up:
        rows = ["KKKKKKK",
                ".KGGoK.",
                "..KGK..",
                "...K..."]
    p = Pix(7, 4)
    p.art(rows)
    return p.out()            # 14x8


def make_bar_frame():
    p = framed(6, 6, ["K", "G"], "#100608", r=1)
    return p.out()            # 12x12 / 角 4


def make_bar_fill(colors):
    p = Pix(1, 4)
    for y, c in enumerate(colors):
        p.set(0, y, c)
    return p.out()            # 2x8


def make_divider():
    p = Pix(16, 2)
    p.rect(0, 0, 15, 0, "g")
    p.rect(0, 1, 15, 1, "o")
    return p.out()            # 32x4


def make_divider_v():
    p = Pix(2, 16)
    p.rect(0, 0, 0, 15, "g")
    p.rect(1, 0, 1, 15, "o")
    return p.out()


def make_gem():
    rows = ["..K..",
            ".KgK.",
            "KgEoK",
            ".KoK.",
            "..K.."]
    p = Pix(5, 5)
    p.art(rows)
    return p.out()            # 10x10


def make_pip(on):
    if on:
        rows = ["KKKKKKK",
                "KeEEERK",
                "KEEERRK",
                "KERRRrK",
                "KERRRrK",
                "KRRrrrK",
                "KKKKKKK"]
    else:
        rows = ["KKKKKKK",
                "KsssssK",
                "KsDDDDK",
                "KsDDDDK",
                "KsDDDDK",
                "KsDDDDK",
                "KKKKKKK"]
    p = Pix(7, 7)
    p.art(rows)
    return p.out()            # 14x14


def make_rosario(on):
    rows = ["....KKK....",
            "...KgWgK...",
            "...KgGoK...",
            "...KgGoK...",
            ".KKKgGoKKK.",
            "KgggGEGGGoK",
            "KgGGEeEGooK",
            "KoooGEGoooK",
            ".KKKgGoKKK.",
            "...KgGoK...",
            "...KgGoK...",
            "...KgGoK...",
            "...KgGoK...",
            "...KgGoK...",
            "...KGooK...",
            "....KKK...."]
    p = Pix(11, 16)
    p.art(rows)
    if not on:
        for y in range(p.h):
            for x in range(p.w):
                c = p.get(x, y)
                if c[3] and c[:3] != rgba("K")[:3]:
                    v = (c[0] + c[1] + c[2]) // 3
                    p.px[x, y] = (40 + v // 5, 32 + v // 6, 36 + v // 6, 255)
    return p.out(3)           # 33x48


def make_exclaim():
    rows = ["..KKKKKKKK..",
            ".KwwwwwwwwK.",
            "KwwwwKKwwwwK",
            "KwwwKEEKwwwK",
            "KwwwKEEKwwwK",
            "KwwwKEEKwwwK",
            "KwwwKERKwwwK",
            "KwwwwKKwwwwK",
            "KwwwwKKwwwwK",
            "KwwwKRRKwwwK",
            ".KwwwKKwwwK.",
            "..KKKwwKKK..",
            ".....KwK....",
            "......K....."]
    p = Pix(12, 14)
    p.art(rows)
    return p.out()            # 24x28


ROSE = ["...KKKKKK....",
        "..KEeeEERK...",
        ".KEKKKKKKRK..",
        "KERKeEERKRrK.",
        "KRKERKKRKRrK.",
        "KRKRKERKKRrK.",
        "KRKRRKKRRRrK.",
        "KERKRRRRRrK..",
        ".KERKKKKrrK..",
        "..KKRRRrrKKK.",
        ".KgGKKKKKgGoK",
        "KgGoK.KGK.KoK",
        ".KK...KoK..K.",
        ".......K....."]


def make_rose():
    p = Pix(13, 14)
    p.art(ROSE)
    return p.out()            # 26x28


def make_ornament():
    w = 61
    p = Pix(w, 14)
    c = w // 2
    p.art(ROSE, c - 6, 0)
    for side in (-1, 1):
        for i in range(6, 29):
            x = c + side * i
            p.set(x, 5, "g")
            p.set(x, 6, "o")
        # 金の 玉
        for i in (12, 20):
            x = c + side * i
            p.set(x, 4, "K"); p.set(x, 7, "K")
            p.set(x - 1, 5, "K"); p.set(x + 1, 5, "K")
            p.set(x - 1, 6, "K"); p.set(x + 1, 6, "K")
            p.set(x, 5, "W"); p.set(x, 6, "G")
        x = c + side * 29
        p.set(x, 5, "K"); p.set(x, 6, "K")
    return p.out()            # 122x24


def make_sparkle():
    rows = ["...K...",
            "..KWK..",
            "..KgK..",
            "KKgWgKK",
            "KWgWgWK",   # まん中 ちかく
            "KKgWgKK",
            "..KgK..",
            "..KgK..",
            "...K..."]
    rows = ["....K....",
            "...KWK...",
            "...KgK...",
            "..KggGK..",
            "KKgggWgKK",
            "KWgWWWgoK",
            "KKGgggoKK",
            "..KGGoK..",
            "...KoK...",
            "...KoK...",
            "....K...."]
    p = Pix(9, 11)
    p.art(rows)
    return p.out()            # 18x22


# ------------------------------------------------------------------
# 背景（セーブ画面など）：くらい 深紅の 菱形もようを タイル状に
# ------------------------------------------------------------------
def make_bg():
    W, H = 640, 360
    p = Pix(W, H)
    for y in range(H):
        for x in range(W):
            u = (x + y) % 16
            v = (x - y) % 16
            c = "#140810"
            if u == 0 or v == 0:
                c = "#22101a"
            if u == 0 and v == 0:
                c = "#3a1a24"
            if (x % 16 == 8) and (y % 16 == 0):
                c = "#5a3a20"   # 金の 点
            p.px[x, y] = rgba(c)
    # 上下に おび
    for y in list(range(0, 6)) + list(range(H - 6, H)):
        for x in range(W):
            p.px[x, y] = rgba("#0c0608")
    return p.out()


def make_bg_frame():
    W, H = 640, 360
    p = Pix(W, H)
    layers = ["K", "g", "G", "o", "K", "r"]
    inset = 4
    for i, c in enumerate(layers):
        a = inset + i
        for x in range(a, W - a):
            p.set(x, a, c); p.set(x, H - 1 - a, c)
        for y in range(a, H - a):
            p.set(a, y, c); p.set(W - 1 - a, y, c)
    for (ox, oy) in ((inset - 1, inset - 1), (W - inset - 4, inset - 1), (inset - 1, H - inset - 4), (W - inset - 4, H - inset - 4)):
        p.art(STUD, ox, oy)
    return p.out()


# ------------------------------------------------------------------
# GAME CLEAR の ロゴ（ドット文字を 6倍）
# ------------------------------------------------------------------
def make_gameclear():
    text = "GAME CLEAR"
    f = ImageFont.truetype(FONT_LOGO, 12)
    m = Image.new("L", (120, 20), 0)
    d = ImageDraw.Draw(m)
    d.fontmode = "1"
    d.text((3, 3), text, font=f, fill=255)
    bb = m.getbbox()
    m = m.crop((bb[0] - 2, bb[1] - 2, bb[2] + 3, bb[3] + 3))
    w, h = m.size
    mp = m.load()
    p = Pix(w, h)
    top, bot = 2, h - 3
    band = ["W", "g", "g", "G", "G", "G", "o", "o"]
    for y in range(h):
        for x in range(w):
            if mp[x, y]:
                t = (y - top) / max(1, bot - top)
                p.set(x, y, band[min(len(band) - 1, int(t * len(band)))])
    # かげ（深紅）と りんかく
    out = Pix(w, h)
    for y in range(h):
        for x in range(w):
            if mp[x, y]:
                for dx in (-1, 0, 1, 2):
                    for dy in (-1, 0, 1, 2):
                        if 0 <= x + dx < w and 0 <= y + dy < h and not mp[x + dx, y + dy]:
                            out.set(x + dx, y + dy, "R" if (dx == 2 or dy == 2) else "K")
    for y in range(h):
        for x in range(w):
            c = p.get(x, y)
            if c[3]:
                out.px[x, y] = c
    logo = out.out(6)
    orn = make_ornament()
    orn = orn.resize((orn.width * 2, orn.height * 2), Image.NEAREST)
    W = max(logo.width, orn.width)
    img = Image.new("RGBA", (W, logo.height + orn.height + 12), (0, 0, 0, 0))
    img.alpha_composite(logo, ((W - logo.width) // 2, 0))
    img.alpha_composite(orn, ((W - orn.width) // 2, logo.height + 12))
    return img


def main():
    print("UI skin (pixel) ->", OUT)
    save(make_window(), "window.png")
    save(make_window_sub(), "window_sub.png")
    save(make_status(), "status.png")
    save(make_plate(), "plate.png")
    save(make_card(False), "card.png")
    save(make_card(True), "card_sel.png")
    save(make_cell(False), "cell.png")
    save(make_cell(True), "cell_sel.png")
    save(make_select(), "select.png")
    save(make_mark(), "mark.png")
    save(make_topbar(), "topbar.png")

    save(make_cursor(), "cursor.png")
    save(make_heart(HEART_BIG), "next.png")
    save(make_heart(HEART), "caught.png")
    save(make_arrow(True), "arrow_up.png")
    save(make_arrow(False), "arrow_down.png")
    save(make_bar_frame(), "bar_frame.png")
    save(make_bar_fill(["#98f8a0", "#38c048", "#38c048", "#207828"]), "bar_green.png")
    save(make_bar_fill(["#f8f080", "#e8b820", "#e8b820", "#986808"]), "bar_yellow.png")
    save(make_bar_fill(["#f8a090", "#e83838", "#e83838", "#902018"]), "bar_red.png")
    save(make_bar_fill(["#fff0b0", "#f0c858", "#f0c858", "#a87018"]), "bar_gold.png")
    save(make_bar_fill(["#f8b0c8", "#d84078", "#d84078", "#882050"]), "bar_rose.png")
    save(make_divider(), "divider.png")
    save(make_divider_v(), "divider_v.png")
    save(make_gem(), "gem.png")
    save(make_pip(True), "pip_on.png")
    save(make_pip(False), "pip_off.png")
    save(make_rosario(True), "rosario_on.png")
    save(make_rosario(False), "rosario_off.png")
    save(make_exclaim(), "exclaim.png")
    save(make_ornament(), "ornament.png")
    save(make_rose(), "rose.png")
    save(make_sparkle(), "sparkle.png")
    save(make_bg().convert("RGB"), "bg_menu.png")
    save(make_bg_frame(), "bg_frame.png")
    save(make_gameclear(), "gameclear.png")


if __name__ == "__main__":
    sys.exit(main())
