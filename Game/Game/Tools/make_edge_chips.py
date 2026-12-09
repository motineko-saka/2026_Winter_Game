# 見た目を なおす ための 追加チップ（730番から あと）を 作る
#   python Tools/make_edge_chips.py      （Game フォルダで 実行）
#   → Data/Image/Map/mapchip1.png の 730〜989番 と mapanim.png の 100〜113番、dry_front.png を 書きこむ
#   ※ make_region_chips.py で チップ画像を 作りなおしたら、この あとに もう一度 これを 実行する
#
#   730 石だたみの 道（町の 道。まわりに 縁石が つく → 740〜786 に 置きかわる）
#   731 砂の 上の 道（さばく。ふちが やわらかい → 790〜836 に 置きかわる）
#   732 さばくの 草むら（かれ草。そよぐ・手前に 葉っぱ）
#   733〜736 宮殿の しきりの かべの はしの 柱（733/734 白 735/736 赤。733・735 は 右はしに 柱）
#   737 松（1マスで 先まで ある）
#   368 はたけ → 840〜886（まわりに 土の ふち）
#   水（6・7・8）の 上に 重ねる 岸：890〜936（草の 岸）/ 940〜986（砂の 岸）
#   ---- 砂漠の 遺跡・ピラミッド ----
#   990 いしの ゆか（遺跡の 中。エンカウント）  991 さいだんの ゆか（さいごの へや）
#   992 りゅうさ（うごく。ふむと ワープ）  993 くだり かいだん  994 のぼり かいだん
#   995 かがりび  996 いしの はしら  997 へきが（かべに かざる）
#   ---- こもれびの もり ----
#   998・999 もりの 木（こい みどり）  1000 きりかぶ  1001 ちいさな キノコ（とおれる）  1003 うらぐちの マット
#   1050〜1096 さがんの かべ（どれを ぬっても まわりに あわせた 形。300番の 町の かべと 同じ しくみ）
#   1100〜1146 ピラミッド（よこ7・たて5。まんなかの 下 1143 が 入り口）
#   1150〜1174 もりの ゲート（よこ5・たて3。まんなかの 下 1172 が 入り口。うらぐちは 屋根の 上の マット）
import json, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image

CS = 64
ROOT = os.getcwd()
CHIP_PNG = os.path.join(ROOT, 'Data/Image/Map/mapchip1.png')
ANIM_PNG = os.path.join(ROOT, 'Data/Image/Map/mapanim.png')
FRONT_PNG = os.path.join(ROOT, 'Data/Image/Map/dry_front.png')
JSON = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'region_chips.json')
LAST_ROW = 153                    # 1539番まで（1180番から あとは chips_dungeon.py、1460番から あとは chips_palace.py）

N, E, S, W, NE, SE, SW, NW = 1, 2, 4, 8, 16, 32, 64, 128

def reduce_mask(m):
    if not (m & N and m & E): m &= ~NE
    if not (m & S and m & E): m &= ~SE
    if not (m & S and m & W): m &= ~SW
    if not (m & N and m & W): m &= ~NW
    return m
MASKS = sorted({reduce_mask(m) for m in range(256)})   # ゲームと 同じ ならび（47まい）

def wave(t, amp):
    return amp * (1.1 * math.sin(2 * math.pi * 3 * t / 64) + 0.7 * math.sin(2 * math.pi * 7 * t / 64 + 1.3))

def depth(mask, x, y, e0, r_out, r_in, amp):
    """つながった がわへの 深さ（マイナスなら 外がわ）。make_road_autotile.py と 同じ 考え方"""
    px, py = x + 0.5, y + 0.5
    left, top = px < 32, py < 32
    hbit, vbit = (W if left else E), (N if top else S)
    dbit = (NW if left else NE) if top else (SW if left else SE)
    u = px if left else CS - px
    v = py if top else CS - py
    hs, vs, ds = bool(mask & hbit), bool(mask & vbit), bool(mask & dbit)
    Du, Dv = u - e0 + wave(py, amp), v - e0 + wave(px, amp)
    if hs and vs:
        if ds:
            return 99.0
        X, Y = Du + r_in, Dv + r_in
        if X > 0 and Y > 0: s = math.hypot(X, Y)
        elif X > 0: s = X
        elif Y > 0: s = Y
        else: s = max(X, Y)
        return s - r_in
    if hs:
        return Dv
    if vs:
        return Du
    X, Y = Du - r_out, Dv - r_out
    if X < 0 and Y < 0: sd = -math.hypot(X, Y)
    elif X < 0: sd = X
    elif Y < 0: sd = Y
    else: sd = min(X, Y)
    return sd + r_out

def chip(ts, n):
    return ts.crop(((n % 10) * CS, (n // 10) * CS, (n % 10) * CS + CS, (n // 10) * CS + CS)).convert('RGBA')

def put(sheet, img, n):
    sheet.paste(img, ((n % 10) * CS, (n // 10) * CS))

def autotile(mask, inside, outside, bands, e0=4.0, r_out=9.0, r_in=3.0, amp=1.0):
    """inside: つながった がわの 画像（None なら とうめい）  outside: 外がわの 画像
    bands: [(深さの 上限, 色)] ふちの 線（内がわから 見て 浅い 順）"""
    out = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    op = out.load()
    ip = inside.load() if inside else None
    xp = outside.load()
    for y in range(CS):
        for x in range(CS):
            d = depth(mask, x, y, e0, r_out, r_in, amp)
            if d < 0:
                op[x, y] = xp[x, y]
                continue
            for lim, c in bands:
                if d < lim:
                    op[x, y] = c + (255,) if len(c) == 3 else c
                    break
            else:
                op[x, y] = ip[x, y] if ip else (0, 0, 0, 0)
    return out

# ---------- さばくの 草むら ----------
D_OUT, D_DARK, D_MID, D_LIGHT, D_HIGH = (92, 84, 30), (128, 120, 44), (160, 150, 60), (192, 178, 84), (224, 210, 120)
TUFTS = [  # (根もとの x, 根もとの y, 高さ)  64で くりかえしても つながる ように はしに かからない
    (8, 20, 15), (24, 18, 13), (40, 21, 16), (56, 19, 14),
    (16, 41, 16), (32, 39, 14), (48, 42, 15),
    (6, 62, 15), (24, 61, 14), (40, 63, 16), (56, 60, 13),
]
def draw_blade(p, bx, by, h, lean, w, sway):
    for i in range(h):
        y = by - i
        t = i / float(h)
        half = max(0.5, w * (1 - t) / 2)
        cx = bx + lean * t + sway * t * t
        for x in range(int(cx - half - 1), int(cx + half + 2)):
            if not (0 <= x < CS and 0 <= y < CS):
                continue
            d = abs(x + 0.5 - cx)
            if d > half + 0.6:
                continue
            if d > half - 0.4:
                col = D_OUT
            elif x + 0.5 < cx:
                col = D_HIGH if t > 0.5 else D_LIGHT
            else:
                col = D_MID if t > 0.3 else D_DARK
            p[x, y] = col + (255,)

def dry_grass(dune, sway):
    img = dune.copy()
    p = img.load()
    for bx, by, h in TUFTS:
        for dx, lean, hh, w in ((-4, -4, 0.8, 3), (4, 4, 0.8, 3), (-1, -1, 1.0, 4), (2, 2, 0.9, 4)):
            draw_blade(p, bx + dx, by, int(h * hh), lean, w, sway)
    return img

def dry_front():
    img = Image.new('RGBA', (36, 9), (0, 0, 0, 0))
    p = img.load()
    for bx, h, lean, w in [(2, 5, -2, 3), (6, 7, 1, 4), (11, 4, 2, 3), (15, 7, -1, 4), (20, 7, 1, 4),
                           (24, 5, -2, 3), (28, 7, 1, 4), (33, 5, 2, 3)]:
        for i in range(h):
            y = 8 - i
            t = i / float(h)
            half = max(0.5, w * (1 - t) / 2)
            cx = bx + lean * t
            for x in range(int(cx - half - 1), int(cx + half + 2)):
                if not (0 <= x < 36):
                    continue
                d = abs(x + 0.5 - cx)
                if d > half + 0.6:
                    continue
                col = D_OUT if d > half - 0.4 else ((D_HIGH if t > 0.5 else D_LIGHT) if x + 0.5 < cx else (D_MID if t > 0.3 else D_DARK))
                p[x, y] = col + (255,)
    return img

# ---------- 宮殿の かべの はしの 柱 ----------
def rail_end(rail, post_right, gold, dark, light):
    img = rail.copy()
    p = img.load()
    x0, x1 = (50, 63) if post_right else (0, 13)
    for y in range(CS):
        for x in range(x0, x1 + 1):
            edge = x in (x0, x1) or y in (0, CS - 1)
            p[x, y] = (dark if edge else (light if x == x0 + 2 or x == x0 + 3 else gold)) + (255,)
    for y in (0, 1, 2, 3, CS - 4, CS - 3, CS - 2, CS - 1):      # 柱の 上下の かざり
        for x in range(x0 - 1 if post_right else x0, (x1 + 1) if post_right else x1 + 2):
            if 0 <= x < CS:
                p[x, y] = dark + (255,)
    return img

# ---------- 松（1マス） ----------
def pine(ts):
    """138（上）と 148（下）を つないだ 2マスの 松を、色を へらさず 1マスに おさめる（たて 1/2）"""
    tall = Image.new('RGBA', (CS, CS * 2), (0, 0, 0, 0))
    tall.paste(chip(ts, 138), (0, 0))
    tall.paste(chip(ts, 148), (0, CS))
    tp = tall.load()
    out = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    op = out.load()
    for y in range(CS):
        for x in range(CS):
            # 横は 0.62倍・たては 0.5倍。輪郭が 消えないよう 2つの 行の うち こい ほうを とる
            sx = int(32 + (x - 32) / 0.62)
            if not (0 <= sx < CS):
                continue
            a, b = tp[sx, 2 * y], tp[sx, 2 * y + 1]
            pick = a if a[3] and (not b[3] or sum(a[:3]) <= sum(b[:3])) else b
            op[x, y] = pick
    return out

# ---------- 砂漠の 遺跡 ----------
SAND_STONE = (214, 176, 118)
def shade(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c[:3])

def noise(x, y, seed=0):
    h = (x * 374761393 + y * 668265263 + seed * 2147483647) & 0xffffffff
    h = (h ^ (h >> 13)) * 1274126177 & 0xffffffff
    return ((h ^ (h >> 16)) & 255) / 255.0

def ruin_floor(base, seed, inlay=False):
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            k = 0.94 + 0.10 * noise(x // 2, y // 2, seed)
            c = shade(base, k)
            if x % 32 in (0, 31) or y % 32 in (0, 31):          # 石の つなぎめ
                c = shade(base, 0.72 if (x % 32 == 0 or y % 32 == 0) else 1.08)
            if inlay:
                d = abs(x - 31.5) + abs(y - 31.5)
                if 18 <= d < 21: c = (232, 190, 70)
                elif d < 6: c = (240, 206, 96)
            p[x, y] = c + (255,)
    return img

def quicksand(dune, k):
    img = dune.copy()
    p = img.load()
    ph = 2 * math.pi * k / 8
    for y in range(CS):
        for x in range(CS):
            dx, dy = x - 31.5, y - 31.5
            r = math.hypot(dx, dy)
            if r > 30:
                continue
            a = math.atan2(dy, dx)
            v = math.sin(a * 2 + r * 0.35 - ph)
            depth_k = 0.78 + 0.22 * (r / 30.0)
            c = shade((200, 156, 92), depth_k * (0.92 + 0.08 * v))
            if r > 27: c = shade((176, 132, 76), 1.0)
            p[x, y] = c + (255,)
    return img

def stairs(down):
    img = ruin_floor(SAND_STONE, 3)
    p = img.load()
    for i in range(6):
        y0, y1 = 6 + i * 9, 6 + i * 9 + 8
        k = (1.0 - i * 0.14) if down else (0.55 + i * 0.09)
        for y in range(y0, min(y1, 60)):
            for x in range(6, 58):
                edge = y == y0 or x in (6, 57)
                p[x, y] = (shade((150, 112, 66), 0.7) if edge else shade((206, 166, 108), k)) + (255,)
    return img

def brazier():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    p = img.load()
    for y in range(34, 60):                              # あし
        for x in range(28, 36):
            p[x, y] = ((92, 66, 40) if x in (28, 35) else (140, 100, 56)) + (255,)
    for y in range(52, 60):
        for x in range(20, 44):
            p[x, y] = ((92, 66, 40) if y in (52, 59) or x in (20, 43) else (160, 116, 64)) + (255,)
    for y in range(26, 36):                              # うつわ
        w = 18 - (y - 26)
        for x in range(32 - w, 32 + w):
            p[x, y] = ((96, 70, 40) if y == 35 or x in (32 - w, 32 + w - 1) else (196, 150, 72)) + (255,)
    for y in range(4, 27):                               # ほのお
        t = (y - 4) / 22.0
        w = int(3 + 10 * math.sin(math.pi * min(1.0, t * 0.9 + 0.1)))
        for x in range(32 - w, 32 + w):
            c = (255, 240, 150) if abs(x - 32) < w * 0.35 else ((255, 170, 40) if abs(x - 32) < w * 0.7 else (220, 80, 30))
            p[x, y] = c + (255,)
    return img

def pillar():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    p = img.load()
    for y in range(2, 62):
        for x in range(18, 46):
            if y < 8 or y > 55:
                x0, x1 = 14, 50
                if not (x0 <= x < x1): continue
            k = 1.15 if x < 26 else (0.85 if x > 38 else 1.0)
            c = shade(SAND_STONE, k)
            if x in (18, 45) or y in (2, 61) or y in (8, 55): c = shade(SAND_STONE, 0.6)
            if 22 < x < 42 and y % 10 == 0 and 8 < y < 55: c = shade(SAND_STONE, 0.8)
            p[x, y] = c + (255,)
    for y in range(2, 8):
        for x in range(14, 50):
            p[x, y] = (shade(SAND_STONE, 0.6) if y in (2, 7) or x in (14, 49) else shade(SAND_STONE, 1.1)) + (255,)
    for y in range(56, 62):
        for x in range(14, 50):
            p[x, y] = (shade(SAND_STONE, 0.6) if y in (56, 61) or x in (14, 49) else shade(SAND_STONE, 0.95)) + (255,)
    return img

def glyph():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    p = img.load()
    ink = (120, 70, 40, 255)
    gold = (226, 180, 70, 255)
    def box(x0, y0, x1, y1, c):
        for y in range(y0, y1):
            for x in range(x0, x1):
                p[x, y] = c
    box(10, 8, 54, 10, ink); box(10, 46, 54, 48, ink)
    # 目・たいよう・とりの もよう
    for a in range(0, 360, 6):
        r = 7
        p[int(20 + r * math.cos(math.radians(a))), int(20 + r * 0.6 * math.sin(math.radians(a)))] = ink
    box(19, 19, 22, 22, ink)
    for a in range(0, 360, 4):
        p[int(44 + 6 * math.cos(math.radians(a))), int(21 + 6 * math.sin(math.radians(a)))] = gold
    box(14, 30, 18, 42, ink); box(14, 30, 24, 33, ink)
    box(30, 30, 33, 44, ink); box(26, 34, 37, 36, ink)
    box(42, 32, 50, 35, ink); box(44, 35, 47, 44, ink)
    return img

def ruin_wall(ts, n):
    """300番台の 町の かべを さがんの 色に（形は そのまま）"""
    src = chip(ts, n)
    out = src.copy()
    sp, op = src.load(), out.load()
    for y in range(CS):
        for x in range(CS):
            r, g, b, a = sp[x, y]
            if a == 0:
                continue
            lum = (r * 0.3 + g * 0.59 + b * 0.11) / 200.0
            op[x, y] = shade((232, 186, 116), lum * 0.98) + (a,)
    return out

def pyramid():
    """よこ 7・たて 5 マスの ピラミッド（448×320）。下の まんなかが 入り口"""
    W, H = 7 * CS, 5 * CS
    img = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    p = img.load()
    apex, base_y = W / 2.0, H - 1
    for y in range(8, H):
        half = (y - 8) / float(base_y - 8) * (W / 2.0 - 2)
        for x in range(int(apex - half), int(apex + half) + 1):
            if not (0 <= x < W): continue
            left = x < apex
            step = ((y - 8) // 16) % 2
            k = (1.12 if left else 0.78) * (1.0 if step else 0.95)
            c = shade(SAND_STONE, k)
            if (y - 8) % 16 == 0: c = shade(SAND_STONE, 0.66)
            if abs(x - (apex - half)) < 2 or abs(x - (apex + half)) < 2: c = shade(SAND_STONE, 0.55)
            if abs(x - apex) < 1.5: c = shade(SAND_STONE, 0.9)
            p[x, y] = c + (255,)
    for y in range(8, 34):                               # 金の いただき
        half = (y - 8) / float(base_y - 8) * (W / 2.0 - 2)
        for x in range(int(apex - half), int(apex + half) + 1):
            p[x, y] = ((250, 214, 90) if x < apex else (214, 168, 50)) + (255,)
    dx0, dx1 = 3 * CS + 8, 4 * CS - 8                    # 入り口
    for y in range(H - 50, H):
        for x in range(dx0 - 6, dx1 + 6):
            if y < H - 44 or x < dx0 or x >= dx1:
                p[x, y] = shade(SAND_STONE, 0.5) + (255,)
            else:
                p[x, y] = (34, 22, 16, 255)
    tiles = []
    for r in range(5):
        for c in range(7):
            tiles.append(img.crop((c * CS, r * CS, c * CS + CS, r * CS + CS)))
    return tiles

def forest_tree(ts, variant):
    """158 の 木を こい みどりに（もりの 中で 木が びっしり ならんでも うるさく ないように）"""
    src = chip(ts, 158)
    if variant:
        src = src.transpose(Image.FLIP_LEFT_RIGHT)
    out = src.copy()
    sp, op = src.load(), out.load()
    for y in range(CS):
        for x in range(CS):
            r, g, b, a = sp[x, y]
            if a == 0 or not (g > r + 20 and g > b):          # 葉っぱ だけ 色を かえる（みきは そのまま）
                continue
            k = 0.70 if variant == 0 else 0.78
            op[x, y] = (int(r * k * 0.8), int(g * k), int(b * k * 1.05), a)
    return out

def stump():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    p = img.load()
    for y in range(30, 56):
        for x in range(14, 50):
            top = y < 40
            dx, dy = (x - 31.5) / 18.0, (y - 35) / 5.5
            if top and dx * dx + dy * dy > 1.0: continue
            if not top and not (14 <= x < 50): continue
            if top:
                rr = math.hypot((x - 31.5) / 18.0, (y - 35) / 5.5)
                c = (196, 150, 90) if int(rr * 4) % 2 == 0 else (170, 124, 70)
                if rr > 0.85: c = (96, 64, 36)
            else:
                c = (120, 80, 44) if x % 6 else (90, 58, 30)
                if x in (14, 49) or y == 55: c = (70, 46, 26)
            p[x, y] = c + (255,)
    return img

def mushrooms():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    p = img.load()
    for cx, cy, r in ((16, 44, 6), (40, 40, 7), (28, 54, 5), (50, 56, 4)):
        for y in range(cy - r, cy + 1):
            for x in range(cx - r, cx + r + 1):
                if (x - cx) ** 2 + ((y - cy) * 1.6) ** 2 <= r * r:
                    c = (220, 60, 50) if not ((x * 7 + y * 3) % 9 == 0) else (250, 240, 230)
                    if (x - cx) ** 2 + ((y - cy) * 1.6) ** 2 > (r - 1) ** 2: c = (120, 30, 30)
                    p[x, y] = c + (255,)
        for y in range(cy + 1, cy + r // 2 + 3):
            for x in range(cx - 1, cx + 2):
                p[x, y] = (240, 230, 210, 255)
    return img

def gatehouse():
    """もりの ゲート（よこ5・たて3 = 320×192）"""
    Wd, Hd = 5 * CS, 3 * CS
    img = Image.new('RGBA', (Wd, Hd), (0, 0, 0, 0))
    p = img.load()
    OUT = (40, 34, 28)
    def rect(x0, y0, x1, y1, c):
        for y in range(max(0, y0), min(Hd, y1)):
            for x in range(max(0, x0), min(Wd, x1)):
                p[x, y] = c + (255,)
    # かべ（たての いた）と 石の 土台
    for y in range(66, 180):
        for x in range(8, Wd - 8):
            c = (200, 154, 98) if (x // 12) % 2 == 0 else (186, 142, 88)
            if x % 12 == 0: c = (140, 100, 60)
            p[x, y] = c + (255,)
    rect(8, 66, Wd - 8, 72, (110, 76, 46))                     # のきの かげ
    for y in range(176, 192):
        for x in range(4, Wd - 4):
            c = (150, 150, 156) if ((x // 16 + (y // 8)) % 2) else (134, 134, 142)
            if y in (176, 191) or x % 16 == 0: c = (96, 96, 104)
            p[x, y] = c + (255,)
    for x in range(8, Wd - 8):
        p[x, 66] = OUT + (255,)
    for y in range(66, 180):
        p[8, y] = OUT + (255,); p[Wd - 9, y] = OUT + (255,)
    # 屋根（みどりの かわら）
    for y in range(4, 70):
        t = (y - 4) / 66.0
        inset = int(26 * (1 - t))
        for x in range(inset, Wd - inset):
            c = (74, 138, 84) if (y // 8) % 2 == 0 else (64, 124, 74)
            if y % 8 == 7: c = (44, 92, 56)
            if (x + (y // 8) * 6) % 14 == 0: c = (52, 104, 62)
            p[x, y] = c + (255,)
        for x in (inset, Wd - inset - 1):
            p[x, y] = OUT + (255,)
    rect(0, 66, Wd, 72, (40, 82, 50))                          # のき
    rect(0, 72, Wd, 74, OUT)
    rect(26, 3, Wd - 26, 6, (36, 74, 44))                       # むね
    # まんなかの はふ（葉っぱの もん）
    cx = Wd // 2
    for y in range(6, 58):
        half = int((y - 6) * 0.9)
        for x in range(cx - half, cx + half + 1):
            p[x, y] = ((150, 104, 60) if abs(x - cx) < half - 2 else OUT) + (255,)
    for y in range(26, 48):                                    # 葉っぱ
        w = int(8 * math.sin(math.pi * (y - 26) / 22.0))
        for x in range(cx - w, cx + w + 1):
            p[x, y] = ((126, 196, 96) if x < cx else (92, 160, 74)) + (255,)
        p[cx, y] = (54, 110, 50, 255)
    # まど
    for wx in (40, Wd - 40 - 44):
        rect(wx - 3, 96, wx + 47, 142, (110, 76, 46))
        rect(wx, 99, wx + 44, 139, (150, 200, 236))
        rect(wx + 21, 99, wx + 23, 139, (110, 76, 46))
        rect(wx, 117, wx + 44, 119, (110, 76, 46))
        rect(wx + 3, 102, wx + 10, 110, (220, 240, 252))
    # 入り口（あいた とびら）と かんばん
    rect(cx - 30, 112, cx + 30, 180, (110, 76, 46))
    rect(cx - 26, 116, cx + 26, 180, (40, 28, 22))
    rect(cx - 26, 116, cx - 18, 180, (150, 104, 60)); rect(cx + 18, 116, cx + 26, 180, (150, 104, 60))
    rect(cx - 34, 82, cx + 34, 106, OUT)
    rect(cx - 32, 84, cx + 32, 104, (226, 196, 140))
    for y in range(87, 102):                                   # かんばんの 葉っぱ
        w = int(6 * math.sin(math.pi * (y - 87) / 15.0))
        for x in range(cx - w, cx + w + 1):
            p[x, y] = (84, 150, 70, 255)
    # 入り口の 両わきの はちうえ
    for px_ in (cx - 54, cx + 40):
        rect(px_, 160, px_ + 14, 178, (170, 96, 60)); rect(px_, 160, px_ + 14, 162, (120, 64, 40))
        for y in range(144, 161):
            for x in range(px_ - 3, px_ + 17):
                if (x - px_ - 7) ** 2 + ((y - 152) * 1.3) ** 2 < 90:
                    p[x, y] = ((90, 170, 80) if (x + y) % 5 else (60, 130, 60)) + (255,)
    tiles = []
    for r in range(3):
        for c in range(5):
            tiles.append(img.crop((c * CS, r * CS, c * CS + CS, r * CS + CS)))
    return tiles

def build_forest(sheet, ts):
    for i, t in enumerate(gatehouse()):
        put(sheet, t, 1150 + (i // 5) * 10 + i % 5)
    put(sheet, forest_tree(ts, 0), 998)
    put(sheet, forest_tree(ts, 1), 999)
    put(sheet, stump(), 1000)
    put(sheet, mushrooms(), 1001)
    put(sheet, chip(ts, 59).transpose(Image.FLIP_TOP_BOTTOM), 1003)

def build_ruins(sheet, ts, dune):
    put(sheet, ruin_floor((168, 128, 86), 1), 990)              # かべより こく（かべが 見やすい）
    put(sheet, ruin_floor((150, 112, 78), 2, inlay=True), 991)
    put(sheet, quicksand(dune, 0), 992)
    put(sheet, stairs(True), 993)
    put(sheet, stairs(False), 994)
    put(sheet, brazier(), 995)
    put(sheet, pillar(), 996)
    put(sheet, glyph(), 997)
    for i in range(47):
        put(sheet, ruin_wall(ts, 300 + i), 1050 + i)
    for i, t in enumerate(pyramid()):
        put(sheet, t, 1100 + (i // 7) * 10 + i % 7)

# ---------- イベントの 絵（32×32） ----------
EVENT_DIR = os.path.join(ROOT, 'Data/Image/Event')
def make_event_images():
    os.makedirs(EVENT_DIR, exist_ok=True)
    # たからばこ
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0)); p = im.load()
    for y in range(10, 28):
        for x in range(4, 28):
            edge = x in (4, 27) or y in (10, 27) or y == 17
            c = (88, 52, 26) if edge else ((176, 110, 52) if y < 17 else (150, 92, 44))
            if x in (10, 21) and not edge: c = (226, 184, 72)
            p[x, y] = c + (255,)
    for y in (15, 16, 17, 18, 19):
        for x in (14, 15, 16, 17):
            p[x, y] = (246, 210, 90, 255)
    im.save(os.path.join(EVENT_DIR, 'chest.png'))
    # いしの とびら（たいようの もよう）
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0)); p = im.load()
    for y in range(0, 32):
        for x in range(1, 31):
            c = shade(SAND_STONE, 0.9 if x < 16 else 0.78)
            if x in (1, 30) or y in (0, 31) or x == 16: c = shade(SAND_STONE, 0.5)
            p[x, y] = c + (255,)
    for a in range(0, 360, 5):
        for r in (5, 6):
            p[int(16 + r * math.cos(math.radians(a))), int(14 + r * math.sin(math.radians(a)))] = (232, 186, 70, 255)
    for a in range(0, 360, 45):
        for r in range(8, 11):
            p[int(16 + r * math.cos(math.radians(a))), int(14 + r * math.sin(math.radians(a)))] = (232, 186, 70, 255)
    im.save(os.path.join(EVENT_DIR, 'stone_door.png'))
    # たいようの さいだん（ナツビが ねむる）
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0)); p = im.load()
    for y in range(20, 31):
        for x in range(6, 26):
            p[x, y] = (shade(SAND_STONE, 0.55) if x in (6, 25) or y in (20, 30) else shade(SAND_STONE, 0.95)) + (255,)
    for y in range(0, 21):
        for x in range(0, 32):
            r = math.hypot(x - 15.5, y - 11)
            if r < 7: p[x, y] = (255, 236, 140, 255)
            elif r < 9: p[x, y] = (250, 170, 50, 255)
            elif 10 <= r < 11 and (int(math.degrees(math.atan2(y - 11, x - 15.5))) % 30) < 12: p[x, y] = (250, 140, 40, 255)
    im.save(os.path.join(EVENT_DIR, 'sun_altar.png'))
    # どうぐぶくろ（もりに おちている どうぐ）
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0)); p = im.load()
    for y in range(12, 28):
        for x in range(6, 26):
            d = ((x - 15.5) / 10.0) ** 2 + ((y - 20.5) / 8.0) ** 2
            if d <= 1.0:
                p[x, y] = ((110, 70, 40) if d > 0.8 else ((214, 170, 110) if x < 15 else (186, 140, 84))) + (255,)
    for y in range(8, 13):
        for x in range(12, 20):
            p[x, y] = ((110, 70, 40) if x in (12, 19) or y == 8 else (200, 156, 96)) + (255,)
    for x in range(11, 21):
        p[x, 12] = (200, 50, 50, 255)
    im.save(os.path.join(EVENT_DIR, 'pouch.png'))
    # もりの ぬしが かくれている 大きな キノコ
    im = Image.new('RGBA', (32, 32), (0, 0, 0, 0)); p = im.load()
    for y in range(4, 18):
        for x in range(2, 30):
            d = ((x - 15.5) / 14.0) ** 2 + ((y - 17) / 13.0) ** 2
            if d <= 1.0 and y <= 17:
                c = (150, 60, 170) if not (((x // 4) + (y // 4)) % 3 == 0) else (236, 220, 140)
                if d > 0.85: c = (70, 26, 80)
                p[x, y] = c + (255,)
    for y in range(17, 31):
        for x in range(11, 21):
            p[x, y] = ((120, 100, 80) if x in (11, 20) or y == 30 else (236, 226, 200)) + (255,)
    im.save(os.path.join(EVENT_DIR, 'big_mushroom.png'))

def build():
    ts = Image.open(CHIP_PNG).convert('RGBA')
    sheet = Image.new('RGBA', (640, (LAST_ROW + 1) * CS), (0, 0, 0, 0))
    sheet.paste(ts.crop((0, 0, 640, min(ts.height, 73 * CS))), (0, 0))   # 0〜729 は そのまま（730番から あとは ここで 作る）
    grass, sand, dune, pave, wheat = chip(ts, 40), chip(ts, 11), chip(ts, 367), chip(ts, 33), chip(ts, 368)

    put(sheet, pave, 730)
    put(sheet, sand, 731)
    put(sheet, dry_grass(dune, 0), 732)
    r192, r193 = chip(ts, 192), chip(ts, 193)
    put(sheet, rail_end(r192, True, (240, 198, 72), (150, 112, 30), (255, 236, 150)), 733)
    put(sheet, rail_end(r192, False, (240, 198, 72), (150, 112, 30), (255, 236, 150)), 734)
    put(sheet, rail_end(r193, True, (196, 36, 60), (70, 20, 34), (240, 90, 110)), 735)
    put(sheet, rail_end(r193, False, (196, 36, 60), (70, 20, 34), (240, 90, 110)), 736)
    put(sheet, pine(ts), 737)

    for i, m in enumerate(MASKS):
        # 石だたみ：縁石（こい灰・明るい灰）
        put(sheet, autotile(m, pave, grass, [(2, (88, 88, 94)), (4, (196, 196, 202)), (5, (120, 120, 126))], e0=3.0, r_out=6.0, amp=0.0), 740 + i)
        # 砂の 道：すこし こい 砂で やわらかく
        put(sheet, autotile(m, sand, dune, [(1.5, (184, 136, 76)), (3.5, (204, 158, 94))], e0=3.0, amp=1.0), 790 + i)
        # はたけ：土の ふち
        put(sheet, autotile(m, wheat, grass, [(2, (112, 80, 44)), (4, (156, 112, 62))], e0=3.0, r_out=7.0, amp=0.6), 840 + i)
        # 水の 岸（重ねる。水の ところは とうめい）
        put(sheet, autotile(m, None, grass, [(2, (40, 110, 58)), (3.5, (200, 236, 255)), (5, (150, 210, 250, 200))], e0=14.0, r_out=22.0, r_in=7.0, amp=1.8), 890 + i)
        put(sheet, autotile(m, None, sand, [(2, (176, 132, 76)), (3.5, (214, 240, 255)), (5, (160, 214, 250, 200))], e0=4.0, r_out=10.0, r_in=4.0, amp=1.0), 940 + i)   # 砂の 岸は うすく（道の はしと そろう）
    build_ruins(sheet, ts, dune)
    build_forest(sheet, ts)
    import chips_dungeon                                   # 洞窟・雪山・おばけやしき
    global SNOW
    SNOW = chips_dungeon.build(lambda img, n: put(sheet, img, n), chip, ts, depth, MASKS, pine(ts))
    import chips_palace                                    # パレスの しかけと 内装
    chips_palace.build(lambda img, n: put(sheet, img, n), chip, ts)
    sheet.save(CHIP_PNG)

    # アニメ（100〜107 そよぎ / 110〜113 ふみこみ）
    an = Image.open(ANIM_PNG).convert('RGBA')
    big = Image.new('RGBA', (640, 19 * CS), (0, 0, 0, 0))
    big.paste(an.crop((0, 0, 640, min(an.height, 10 * CS))), (0, 0))
    for k in range(8):
        big.paste(dry_grass(dune, 1.5 * math.sin(2 * math.pi * k / 8)), (k * CS, 10 * CS))
    for k, a in enumerate([4.0, -3.0, 2.0, -1.0]):
        big.paste(dry_grass(dune, a), (k * CS, 11 * CS))
    for k in range(8):                                   # 120〜127 りゅうさの うず
        big.paste(quicksand(dune, k), (k * CS, 12 * CS))
    import chips_dungeon
    idle, rustle = chips_dungeon.anim_frames(SNOW)          # 130〜137 ゆきの くさむらの そよぎ / 140〜143 ふみこみ
    for k, f in enumerate(idle):
        big.paste(f, (k * CS, 13 * CS))
    for k, f in enumerate(rustle):
        big.paste(f, (k * CS, 14 * CS))
    import chips_palace                                    # 150〜189 パレスの 風の 矢印・ワープの 光・水・ゆげ・おんせん
    for n, f in chips_palace.anim_rows(chip, ts).items():
        big.paste(f, ((n % 10) * CS, (n // 10) * CS))
    for name, im in chips_palace.event_images().items():
        im.resize((32, 32), Image.BOX).save(os.path.join(EVENT_DIR, name + '.png'))   # ほかの イベントの 絵と 同じ 32×32
    big.save(ANIM_PNG)
    chips_dungeon.snow_front().save(os.path.join(ROOT, 'Data/Image/Map/snow_front.png'))
    make_event_images()
    dry_front().save(FRONT_PNG)

    j = json.load(open(JSON, encoding='utf-8'))
    j['rows'] = LAST_ROW + 1
    json.dump(j, open(JSON, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('ok rows', LAST_ROW + 1)

if __name__ == '__main__':
    build()
