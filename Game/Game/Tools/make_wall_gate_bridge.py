# 街の外壁（47まい）・門の柱・橋 の チップを 作る（mapchip1.png の 300〜357 番）
#   python make_wall_gate_bridge.py Data/Image/Map/mapchip1.png Data/Image/Map/mapchip1.png
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
try:
    from make_road_autotile import MASKS, N, E, S, W, NE, SE, SW, NW
except ImportError:
    from autotile import MASKS, N, E, S, W, NE, SE, SW, NW

CS = 64
ROWS = 36

# ---------- 色 ----------
OUTLINE = (78, 70, 64)
CAP = (200, 190, 172)
CAP_MORTAR = (164, 152, 136)
CAP_LIGHT = (226, 218, 202)
FACE = (152, 140, 126)
FACE_MORTAR = (112, 102, 92)
FACE_DARK = (88, 80, 72)
FACE_H = 24            # 壁の 正面（町がわ）の 高さ

def cap_color(x, y):
    # 上の面：たいらな 石だたみ（16×32、段ごとに 半分ずらす）
    row = y // 16
    if y % 16 == 15:
        return CAP_MORTAR
    if (x + (16 if row % 2 else 0)) % 32 == 31:
        return CAP_MORTAR
    if y % 16 == 0 or (x + (16 if row % 2 else 0)) % 32 == 0:
        return CAP_LIGHT
    # すこし ざらつき
    if (x * 7 + y * 13) % 29 == 0:
        return (186, 176, 158)
    return CAP

def face_color(x, v):
    # 正面：レンガ（12×32）。v は 下はしからの 高さ
    if v < 2:
        return FACE_DARK                    # 地面との さかい
    if v >= FACE_H - 2:
        return CAP_LIGHT if v == FACE_H - 1 else OUTLINE   # 上の 面との かど
    vv = v - 2
    row = vv // 11
    if vv % 11 == 10:
        return FACE_MORTAR
    if (x + (16 if row % 2 else 0)) % 32 == 31:
        return FACE_MORTAR
    if vv % 11 == 9:
        return (170, 158, 144)
    return FACE

def wall_tile(mask):
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            left, top = x < 32, y < 32
            hbit = W if left else E
            vbit = N if top else S
            dbit = (NW if left else NE) if top else (SW if left else SE)
            u = x if left else CS - 1 - x
            v = y if top else CS - 1 - y
            hs, vs, ds = bool(mask & hbit), bool(mask & vbit), bool(mask & dbit)
            south_open = (not top) and not vs
            if south_open and v < FACE_H:
                col = face_color(x, v)
            else:
                col = cap_color(x, y)
                if top and not vs and v == 3:
                    col = CAP_LIGHT
            # 町がわ（つながっていない がわ）の ふち
            if not hs and u < 3:
                col = OUTLINE
            elif not hs and u == 3 and not (south_open and v < FACE_H):
                col = CAP_LIGHT
            if top and not vs and v < 3:
                col = OUTLINE
            if hs and vs and not ds and u < 3 and v < 3:
                col = OUTLINE                # へこんだ 角の 点
            p[x, y] = col + (255,)
    return img

# ---------- 門の 柱（2マスの 高さ。上の マスと 下の マス） ----------
MARBLE = (238, 234, 226)
MARBLE_SHADE = (206, 200, 190)
MARBLE_DARK = (170, 162, 152)
GOLD = (232, 188, 60)
GOLD_DARK = (176, 128, 36)
GOLD_LIGHT = (252, 232, 140)
RED = (196, 36, 48)
RED_LIGHT = (240, 110, 110)

def pillar_column():
    """128×64 の 柱（上が 0）。下の 64 が 壁の マス、上の 64 が その上の マス"""
    img = Image.new('RGBA', (CS, CS * 2), (0, 0, 0, 0))
    p = img.load()
    x0, x1 = 10, 53            # 柱の はば
    top_face = 44              # 正面が はじまる 高さ
    cap_top = 30               # 上の面
    for y in range(cap_top, CS * 2):
        for x in range(x0 - 3, x1 + 4):
            pass
    # 台座（下の マスの 下 16 ピクセル。少し 太い）
    for y in range(CS * 2 - 16, CS * 2):
        for x in range(x0 - 4, x1 + 5):
            edge = x in (x0 - 4, x1 + 4) or y == CS * 2 - 1 or y == CS * 2 - 16
            p[x, y] = (OUTLINE if edge else (MARBLE_SHADE if x > x1 - 6 else MARBLE)) + (255,)
    # 正面
    for y in range(top_face, CS * 2 - 16):
        for x in range(x0, x1 + 1):
            if x in (x0, x1):
                col = OUTLINE
            elif x > x1 - 8:
                col = MARBLE_SHADE
            elif x < x0 + 4:
                col = MARBLE_SHADE
            else:
                col = MARBLE
            # みぞ（たての 線）
            if x in (x0 + 12, x0 + 22, x0 + 32) and y > top_face + 14:
                col = MARBLE_DARK
            p[x, y] = col + (255,)
    # 金の おび（上と 下）
    for band in (top_face, top_face + 8, CS * 2 - 26):
        for y in range(band, band + 6):
            for x in range(x0, x1 + 1):
                col = GOLD_LIGHT if y == band else (GOLD_DARK if y == band + 5 or x in (x0, x1) else GOLD)
                p[x, y] = col + (255,)
    # 赤い 宝石（ひし形）
    cx, cy = (x0 + x1) // 2, top_face + 40
    for y in range(cy - 9, cy + 10):
        for x in range(cx - 9, cx + 10):
            d = abs(x - cx) + abs(y - cy)
            if d <= 9:
                col = GOLD_DARK if d >= 8 else (RED_LIGHT if (x < cx and y < cy and d < 5) else RED)
                p[x, y] = col + (255,)
    # 上の面（上から 見える 四角）
    for y in range(cap_top, top_face):
        for x in range(x0 - 3, x1 + 4):
            edge = x in (x0 - 3, x1 + 3) or y == cap_top
            col = OUTLINE if edge else (MARBLE if y < top_face - 3 else MARBLE_SHADE)
            p[x, y] = col + (255,)
    # 金の 玉（てっぺんの かざり）
    gx, gy, r = (x0 + x1) // 2, cap_top - 4, 11
    for y in range(gy - r - 6, gy + r + 1):
        for x in range(gx - r - 1, gx + r + 2):
            d = ((x - gx) ** 2 + (y - gy) ** 2) ** 0.5
            if d <= r:
                if d > r - 1.2:
                    col = GOLD_DARK
                elif (x - gx + 4) ** 2 + (y - gy + 4) ** 2 < 12:
                    col = GOLD_LIGHT
                else:
                    col = GOLD if x <= gx + 3 else (214, 164, 48)
                p[x, y] = col + (255,)
    # とがった 先
    for y in range(gy - r - 8, gy - r + 1):
        w = (y - (gy - r - 8)) // 3
        for x in range(gx - w, gx + w + 1):
            p[x, y] = (GOLD_DARK if abs(x - gx) == w else GOLD) + (255,)
    # 足もとの かげ（右下）
    for y in range(CS * 2 - 6, CS * 2):
        for x in range(x1 + 5, min(CS, x1 + 11)):
            if p[x, y][3] == 0:
                p[x, y] = (0, 0, 0, 70)
    return img

# ---------- 橋 ----------
PLANK = (178, 124, 72)
PLANK_LIGHT = (206, 152, 94)
PLANK_GAP = (104, 66, 36)
RAIL = (132, 86, 46)
RAIL_LIGHT = (176, 120, 66)
RAIL_DARK = (74, 46, 24)

def bridge_h(rail_n, rail_s):
    """東西に わたる 橋（板は たて向き）。rail_n / rail_s：北・南に てすり"""
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            k = x % 16
            if k == 15:
                col = PLANK_GAP
            elif k == 0:
                col = PLANK_LIGHT
            else:
                col = PLANK
                if (x // 16 * 11 + y * 3) % 23 == 0 and 2 < k < 13:
                    col = (160, 108, 60)     # 木目
                if (y + x // 16 * 17) % 40 == 0:
                    col = PLANK_GAP          # 板の つぎめ
            p[x, y] = col + (255,)
    def rail(y0, north):
        # てすり（横木 と 32ピクセルごとの 柱）
        for y in range(y0, y0 + 10):
            for x in range(CS):
                if y in (y0, y0 + 9):
                    col = RAIL_DARK
                elif y in (y0 + 1, y0 + 2):
                    col = RAIL_LIGHT
                else:
                    col = RAIL
                p[x, y] = col + (255,)
        for px in (14, 46):
            ya, yb = (y0 - 4, y0 + 13) if north else (y0 - 4, y0 + 12)
            for y in range(max(0, ya), min(CS, yb)):
                for x in range(px - 5, px + 6):
                    edge = x in (px - 5, px + 5) or y in (max(0, ya), min(CS, yb) - 1)
                    p[x, y] = (RAIL_DARK if edge else RAIL_LIGHT if x < px - 1 else RAIL) + (255,)
        # 板の上の かげ（てすりの 内がわ 2ピクセル）
        for sy in ([y0 + 10, y0 + 11] if north else [y0 - 1, y0 - 2]):
            if 0 <= sy < CS:
                for x in range(CS):
                    c = p[x, sy]
                    if c[:3] in (PLANK, PLANK_LIGHT, PLANK_GAP, (160, 108, 60)):
                        p[x, sy] = (c[0] * 3 // 4, c[1] * 3 // 4, c[2] * 3 // 4, 255)
    if rail_n:
        rail(2, True)
    if rail_s:
        rail(CS - 12, False)
    return img

def build(src, dst):
    ts = Image.open(src).convert('RGBA')
    # 360 番より あと（町・パレスの チップ）が あれば そのまま のこす
    out = Image.new('RGBA', (640, max(ts.height, ROWS * CS)), (0, 0, 0, 0))
    out.paste(ts, (0, 0))
    def put(n, im):
        out.paste(im, ((n % 10) * CS, (n // 10) * CS))
    for i, m in enumerate(MASKS):
        put(300 + i, wall_tile(m))
    col = pillar_column()
    put(347, col.crop((0, 0, CS, CS)))       # 柱の 上（壁の 1つ上の マスに おく）
    put(348, col.crop((0, CS, CS, CS * 2)))  # 柱の 下（壁の マスに おく）
    # 東西の 橋：350 てすり両方 / 351 北だけ / 352 南だけ / 353 なし
    # 南北の 橋：354 てすり両方 / 355 西だけ / 356 東だけ / 357 なし（東西の 橋を 回したもの）
    for i, (n_, s_) in enumerate([(1, 1), (1, 0), (0, 1), (0, 0)]):
        h = bridge_h(n_, s_)
        put(350 + i, h)
        # 回す：北 → 西、南 → 東
        put(354 + i, h.transpose(Image.ROTATE_90))
    out.save(dst)

if __name__ == '__main__':
    build(sys.argv[1], sys.argv[2])
