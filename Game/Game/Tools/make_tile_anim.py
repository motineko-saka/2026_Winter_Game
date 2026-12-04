# 草むらの ゆれ・海の ゆらめき の コマと、草むらの 手前に 重ねる 葉っぱを 作る
#   python make_tile_anim.py Data/Image/Map/mapchip1.png Data/Image/Map
#   → mapanim.png（アニメのコマ）と grass_front.png（草むらの 手前の 葉っぱ）を 書き出す
import math, os, sys
from PIL import Image

CS = 64

def chip(ts, n):
    return ts.crop(((n % 10) * CS, (n // 10) * CS, (n % 10) * CS + CS, (n // 10) * CS + CS))

# ---------- 草むら ----------
GRASS_ROWS = [(0, 21), (22, 42), (43, 63)]   # 株の 段（上はし, 根もと）

def grass_frame(src, amp):
    """株の 先っぽほど 大きく 横に ずらす（根もとは 動かない）"""
    out = Image.new('RGBA', (CS, CS))
    sp, op = src.load(), out.load()
    for y in range(CS):
        w = 0.0
        for top, base in GRASS_ROWS:
            if top <= y <= base:
                w = (base - y) / float(base - top)
        dx = int(round(amp * w))
        for x in range(CS):
            op[x, y] = sp[(x - dx) % CS, y]
    return out

GRASS_IDLE = [1.5 * math.sin(2 * math.pi * k / 8) for k in range(8)]   # ふだんの そよぎ
GRASS_RUSTLE = [4.0, -3.0, 2.0, -1.0]                                    # ふみこんだ ときの ゆれ

# ---------- 海 ----------
WATER_CHIPS = [6, 7, 8, 16, 17, 18, 27, 28]
WATER_FRAMES = 8

def is_water(p):
    r, g, b = p[:3]
    return b > 150 and b > r + 60 and b > g + 10

def water_frame(src, k):
    sp = src.load()
    # 岸の 近く（水でない ところから 3マス以内）は 動かさない（砂浜の 線が くずれないように）
    water = [[is_water(sp[x, y]) for x in range(CS)] for y in range(CS)]
    inner = [[water[y][x] and all(
        water[yy][xx] for yy in range(max(0, y - 3), min(CS, y + 4)) for xx in range(max(0, x - 3), min(CS, x + 4)))
        for x in range(CS)] for y in range(CS)]
    out = src.copy()
    op = out.load()
    ph = 2 * math.pi * k / WATER_FRAMES
    for y in range(CS):
        for x in range(CS):
            if not inner[y][x]:
                continue
            # 64 で くりかえす なみ（となりの マスと つながる）
            dx = int(round(1.6 * math.sin(2 * math.pi * 2 * y / CS + ph)))
            dy = int(round(1.2 * math.sin(2 * math.pi * 2 * x / CS + ph + 1.3)))
            sx, sy = (x + dx) % CS, (y + dy) % CS
            p = sp[sx, sy]
            if water[sy][sx]:
                op[x, y] = p
    return out

# ---------- 草むらの 手前の 葉っぱ（キャラに 重ねる） ----------
OUTLINE = (9, 95, 59)
DARK = (18, 121, 62)
MID = (25, 156, 71)
LIGHT = (57, 196, 76)
HIGH = (119, 235, 76)
FRONT_W, FRONT_H = 36, 9

def front_tips():
    img = Image.new('RGBA', (FRONT_W, FRONT_H), (0, 0, 0, 0))
    p = img.load()
    # (根もとの x, 高さ, かたむき, はば)
    blades = [(2, 5, -2, 3), (6, 7, 1, 4), (11, 4, 2, 3), (15, 7, -1, 4), (20, 7, 1, 4),
              (24, 5, -2, 3), (28, 7, 1, 4), (33, 5, 2, 3)]
    for bx, h, lean, w in blades:
        for i in range(h):          # i = 根もとからの 高さ
            y = FRONT_H - 1 - i
            t = i / float(h)
            half = max(0.5, w * (1 - t) / 2)
            cx = bx + lean * t
            for x in range(int(cx - half - 1), int(cx + half + 2)):
                if not (0 <= x < FRONT_W):
                    continue
                d = abs(x + 0.5 - cx)
                if d > half + 0.6:
                    continue
                if d > half - 0.4:
                    col = OUTLINE
                elif x + 0.5 < cx:
                    col = HIGH if t > 0.5 else LIGHT
                else:
                    col = MID if t > 0.3 else DARK
                p[x, y] = col + (255,)
    return img

def build(src_png, out_dir):
    ts = Image.open(src_png).convert('RGBA')
    sheet = Image.new('RGBA', (640, 640), (0, 0, 0, 0))
    g = chip(ts, 41)
    for i, a in enumerate(GRASS_IDLE):
        sheet.paste(grass_frame(g, a), (i * CS, 0))
    for i, a in enumerate(GRASS_RUSTLE):
        sheet.paste(grass_frame(g, a), (i * CS, CS))
    for r, n in enumerate(WATER_CHIPS):
        w = chip(ts, n)
        for k in range(WATER_FRAMES):
            sheet.paste(water_frame(w, k), (k * CS, (2 + r) * CS))
    sheet.save(os.path.join(out_dir, 'mapanim.png'))
    front_tips().save(os.path.join(out_dir, 'grass_front.png'))

# つかいかた: python Tools/make_tile_anim.py Data/Image/Map/mapchip1.png Data/Image/Map
if __name__ == "__main__":
    build(sys.argv[1], sys.argv[2])
