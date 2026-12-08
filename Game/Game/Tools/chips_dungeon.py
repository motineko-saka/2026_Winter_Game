# 洞窟・雪山・おばけやしき・チャンピオンロードの チップ（make_edge_chips.py から 呼ばれる）
#   1180 どうくつの ゆか   1181 くだり はしご   1182 のぼり はしご   1183 いわ   1184 すいしょう   1185 せきじゅん
#   1186 つらら   1187 ゆきの 松   1188 ゆきの くさむら（そよぐ）   1189 ゆきの じめん   1190 こおりの ゆか
#   1191 ふるい いたの ま   1192 やぶれた たたみ   1193 やしきの かべ（とおれない）   1194 ろうそく
#   1195 くもの す   1196 やぶれた ふすま   1197 ひとだま   1198 こおりの あな（くだり）  1199 こおりの はしご（のぼり）
#   1200〜1246 どうくつの いわかべ   1250〜1296 がけ（草地）   1300〜1346 ゆきの がけ   1350〜1396 こおりの かべ
#   1400〜1412 どうくつの 入り口（よこ3・たて2。1411 が 入り口）  1403〜1415 こおりの どうくつの 入り口（1414）
#   1420〜1454 おばけやしき（よこ5・たて4。1452 が 入り口）
import math
from PIL import Image

CS = 64
N, E, S, W, NE, SE, SW, NW = 1, 2, 4, 8, 16, 32, 64, 128

def noise(x, y, seed=0):
    h = (x * 374761393 + y * 668265263 + seed * 2147483647) & 0xffffffff
    h = (h ^ (h >> 13)) * 1274126177 & 0xffffffff
    return ((h ^ (h >> 16)) & 255) / 255.0

def shade(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c[:3])

def tex(base, seed, grain=2, amp=0.12, specks=None):
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            k = 1.0 - amp / 2 + amp * noise(x // grain, y // grain, seed)
            c = shade(base, k)
            if specks and noise(x, y, seed + 7) > 0.985:
                c = specks
            p[x, y] = c + (255,)
    return img

def rock_tex(base, seed):
    img = tex(base, seed, 3, 0.18)
    p = img.load()
    for i in range(5):                                       # ひび
        x, y = int(noise(i, 1, seed) * 60), int(noise(i, 2, seed) * 60)
        for k in range(10):
            if 0 <= x < CS and 0 <= y < CS:
                p[x, y] = shade(base, 0.62) + (255,)
            x += 1 if noise(i, k, seed) > 0.5 else 0
            y += 1
    return img

def rock_autotile(depth, mask, top, outside, face, outline, face_h=24):
    out = Image.new('RGBA', (CS, CS))
    tp, xp, op = top.load(), outside.load(), out.load()
    south_open = not (mask & S)
    for y in range(CS):
        for x in range(CS):
            d = depth(mask, x, y, 6.0, 12.0, 4.0, 1.6)
            if d < 0:
                op[x, y] = xp[x, y]
            elif d < 2:
                op[x, y] = outline + (255,)
            elif south_open and y >= CS - face_h - int(2 * math.sin(x * 0.4)):
                k = 0.85 + 0.15 * noise(x // 2, y // 6, 9) - (0.1 if x % 9 == 0 else 0)
                op[x, y] = shade(face, k) + (255,)
            else:
                op[x, y] = tp[x, y]
    return out

def ladder(floor, down, hole=(30, 26, 24)):
    img = floor.copy()
    p = img.load()
    if down:
        for y in range(10, 58):
            for x in range(10, 54):
                d = ((x - 31.5) / 22.0) ** 2 + ((y - 33.5) / 24.0) ** 2
                if d < 1.0:
                    p[x, y] = (hole if d < 0.82 else shade(hole, 2.2)) + (255,)
    for y in range(6 if not down else 14, 60 if not down else 52):
        for x in (22, 23, 40, 41):
            p[x, y] = (150, 106, 60, 255)
        if y % 8 == 0:
            for x in range(22, 42):
                p[x, y] = (178, 128, 74, 255)
    return img

def blob(color, dark, light, shape='boulder'):
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            if shape == 'boulder':
                d = ((x - 31.5) / 26.0) ** 2 + ((y - 38) / 22.0) ** 2
                if d <= 1.0:
                    c = color if d < 0.8 else dark
                    if (x - 24) ** 2 + (y - 28) ** 2 < 50: c = light
                    p[x, y] = c + (255,)
            elif shape in ('crystal', 'ice'):
                for cx, h, w in ((22, 40, 7), (34, 52, 9), (46, 34, 6)):
                    top = 60 - h
                    if top <= y < 60:
                        half = w * min(1.0, (y - top) / 10.0)
                        if abs(x - cx) <= half:
                            c = light if x < cx else color
                            if abs(abs(x - cx) - half) < 1: c = dark
                            p[x, y] = c + (255,)
            elif shape == 'stalagmite':
                if 8 <= y < 62:
                    half = 3 + (y - 8) * 0.26
                    if abs(x - 31.5) <= half:
                        c = light if x < 30 else color
                        if abs(abs(x - 31.5) - half) < 1 or y == 61: c = dark
                        p[x, y] = c + (255,)
    return img

def snowy(img):
    """木などの 上の がわに ゆきを のせる"""
    out = img.copy()
    p = out.load()
    for x in range(CS):
        seen = 0
        for y in range(CS):
            a = p[x, y][3]
            if a and seen < 6 + int(3 * math.sin(x * 0.5)):
                p[x, y] = (248, 252, 255, 255) if seen > 0 else (180, 200, 220, 255)
                seen += 1
            elif a:
                seen = 99
    for y in range(CS):                       # 横の だんの 上にも すこし
        for x in range(CS):
            if p[x, y][3] and y > 0 and p[x, y - 1][3] == 0 and y > 20:
                p[x, y] = (240, 246, 252, 255)
    return out

def snow_grass(snow, sway):
    img = snow.copy()
    p = img.load()
    cols = [(70, 110, 120), (110, 150, 160), (170, 200, 210), (230, 244, 250)]
    for bx, by, h in ((8, 20, 15), (24, 18, 13), (40, 21, 16), (56, 19, 14), (16, 41, 16), (32, 39, 14),
                      (48, 42, 15), (6, 62, 15), (24, 61, 14), (40, 63, 16), (56, 60, 13)):
        for dx, lean, hh, w in ((-4, -4, 0.8, 3), (4, 4, 0.8, 3), (-1, -1, 1.0, 4), (2, 2, 0.9, 4)):
            hgt = int(h * hh)
            for i in range(hgt):
                y = by - i
                t = i / float(hgt)
                half = max(0.5, w * (1 - t) / 2)
                cx = bx + dx + lean * t + sway * t * t
                for x in range(int(cx - half - 1), int(cx + half + 2)):
                    if 0 <= x < CS and 0 <= y < CS and abs(x + 0.5 - cx) <= half + 0.6:
                        edge = abs(x + 0.5 - cx) > half - 0.4
                        c = cols[0] if edge else (cols[3] if t > 0.75 else (cols[2] if x + 0.5 < cx else cols[1]))
                        p[x, y] = c + (255,)
    return img

def snow_front():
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
                if 0 <= x < 36 and abs(x + 0.5 - cx) <= half + 0.6:
                    edge = abs(x + 0.5 - cx) > half - 0.4
                    p[x, y] = ((70, 110, 120) if edge else ((230, 244, 250) if t > 0.6 else (130, 170, 180))) + (255,)
    return img

def boards(base, seed):
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            row = y // 16
            k = 0.9 + 0.12 * noise((x + row * 23) // 8, row, seed) + 0.05 * math.sin(x * 0.7 + row)
            c = shade(base, k)
            if y % 16 == 0: c = shade(base, 0.55)
            if (x + row * 21) % 48 == 0: c = shade(base, 0.6)
            if noise(x, y, seed) > 0.992: c = shade(base, 0.45)       # ふし・きず
            p[x, y] = c + (255,)
    return img

def tatami(seed):
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    base = (176, 168, 112)
    for y in range(CS):
        for x in range(CS):
            c = shade(base, 0.92 + 0.08 * ((y // 2) % 2))
            if x in (0, 63) or y in (0, 63): c = (70, 70, 50)
            if 3 <= x <= 6 or 57 <= x <= 60: c = (60, 74, 60)
            if noise(x // 5, y // 5, seed) > 0.95: c = shade(base, 0.6)          # やぶれ
            p[x, y] = c + (255,)
    return img

def mansion_wall():
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            if y < 10 or y > 54 or x % 32 < 3:
                c = (64, 44, 34)                                   # はしら・なげし
            else:
                c = (206, 196, 168) if ((x % 32) // 10 + (y // 15)) % 2 == 0 else (196, 186, 158)
                if (x % 32) % 10 == 3 or (y - 10) % 15 == 0: c = (120, 96, 70)   # しょうじの さん
                if noise(x // 6, y // 6, 5) > 0.95: c = (40, 30, 30)            # やぶれ（すこし）
            p[x, y] = c + (255,)
    return img

def candle():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    p = img.load()
    for y in range(40, 60):
        for x in range(28, 36):
            p[x, y] = ((60, 40, 30) if x in (28, 35) else (90, 62, 40)) + (255,)
    for y in range(56, 62):
        for x in range(20, 44):
            p[x, y] = (60, 40, 30, 255)
    for y in range(26, 41):
        for x in range(29, 35):
            p[x, y] = ((200, 190, 170) if x in (29, 34) else (240, 236, 226)) + (255,)
    for y in range(12, 26):
        w = int(4 * math.sin(math.pi * (y - 12) / 14.0))
        for x in range(32 - w, 32 + w + 1):
            p[x, y] = ((180, 220, 255) if abs(x - 32) < 2 and y > 18 else (120, 170, 250)) + (255,)   # あおい ほのお
    return img

def cobweb():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    p = img.load()
    for a in range(0, 91, 15):
        for r in range(0, 60):
            x, y = int(r * math.cos(math.radians(a))), int(r * math.sin(math.radians(a)))
            if x < CS and y < CS: p[x, y] = (230, 230, 236, 200)
    for r in range(10, 60, 10):
        for a in range(0, 91):
            x, y = int(r * math.cos(math.radians(a))), int(r * math.sin(math.radians(a)))
            if x < CS and y < CS: p[x, y] = (220, 220, 230, 170)
    return img

def screen():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    p = img.load()
    for y in range(8, 62):
        for x in range(6, 58):
            c = (200, 180, 120) if ((x - 6) // 13) % 2 == 0 else (186, 166, 108)
            if (x - 6) % 13 == 0 or y in (8, 61): c = (70, 46, 30)
            if noise(x // 6, y // 6, 11) > 0.93: c = (40, 30, 30)
            p[x, y] = c + (255,)
    return img

def hitodama():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            d = math.hypot(x - 32, y - 36)
            tail = (y < 36 and abs(x - 32 - (36 - y) * 0.3) < (y - 14) * 0.35)
            if d < 11 or tail:
                c = (200, 236, 255) if d < 6 else (110, 180, 250)
                p[x, y] = c + (220,)
    return img

def mouth(rock, face, outline, dark=(18, 14, 12), snow=False):
    """よこ3・たて2 の どうくつの 入り口（いわの かべに あいた あな）"""
    Wd, Hd = 3 * CS, 2 * CS
    img = Image.new('RGBA', (Wd, Hd), (0, 0, 0, 0))
    p = img.load()
    for y in range(Hd):
        for x in range(Wd):
            top = 18 - 10 * math.sin(math.pi * x / Wd)
            if y < top: continue
            k = 0.88 + 0.14 * noise(x // 3, y // 3, 3)
            c = shade(face if y > 40 else rock, k)
            if y < top + 2: c = outline
            p[x, y] = c + (255,)
    for y in range(48, Hd):                                  # あな
        for x in range(Wd):
            half = 46 * math.sqrt(max(0.0, 1 - ((y - Hd) / 80.0) ** 2))
            if abs(x - Wd / 2) < half:
                p[x, y] = (dark if abs(x - Wd / 2) < half - 3 else outline) + (255,)
    if snow:
        for x in range(Wd):
            top = int(18 - 10 * math.sin(math.pi * x / Wd))
            for y in range(top, min(Hd, top + 7 + int(2 * math.sin(x * 0.3)))):
                p[x, y] = (246, 250, 255, 255)
    tiles = []
    for r in range(2):
        for c in range(3):
            tiles.append(img.crop((c * CS, r * CS, c * CS + CS, r * CS + CS)))
    return tiles

def mansion():
    """よこ5・たて4 の ふるい やしき（かわらやね・やぶれた しょうじ・まんなか下が 入り口）"""
    Wd, Hd = 5 * CS, 4 * CS
    img = Image.new('RGBA', (Wd, Hd), (0, 0, 0, 0))
    p = img.load()
    OUT = (26, 22, 28)
    def rect(x0, y0, x1, y1, c):
        for y in range(max(0, y0), min(Hd, y1)):
            for x in range(max(0, x0), min(Wd, x1)):
                p[x, y] = c + (255,)
    # やね（くろい かわら・かたむいている）
    for y in range(6, 112):
        t = (y - 6) / 106.0
        inset = int(40 * (1 - t))
        for x in range(inset, Wd - inset):
            c = (66, 62, 78) if (y // 9) % 2 == 0 else (56, 52, 68)
            if y % 9 == 8: c = (36, 32, 46)
            if noise(x // 10, y // 9, 4) > 0.9: c = (90, 74, 60)           # はがれた かわら
            p[x, y] = c + (255,)
        p[inset, y] = OUT + (255,); p[Wd - inset - 1, y] = OUT + (255,)
    rect(36, 4, Wd - 36, 9, (40, 36, 52))
    rect(0, 108, Wd, 116, (40, 36, 52)); rect(0, 116, Wd, 118, OUT)
    # かべ（いたばり・しょうじ）
    for y in range(118, 236):
        for x in range(10, Wd - 10):
            c = (96, 76, 60) if (x // 14) % 2 == 0 else (86, 68, 54)
            if x % 14 == 0: c = (54, 40, 32)
            p[x, y] = c + (255,)
    for wx in (26, Wd - 26 - 70):
        rect(wx - 3, 140, wx + 73, 200, (54, 40, 32))
        for y in range(143, 197):
            for x in range(wx, wx + 70):
                c = (214, 204, 176) if ((x - wx) % 14) > 1 and ((y - 143) % 13) > 1 else (110, 86, 62)
                if noise(x // 7, y // 7, 7) > 0.9: c = (24, 18, 20)
                p[x, y] = c + (255,)
    # 入り口（くらい・ななめの とびら）
    cx = Wd // 2
    rect(cx - 30, 150, cx + 30, 236, (54, 40, 32))
    rect(cx - 26, 154, cx + 26, 236, (16, 12, 16))
    for y in range(154, 236):
        x = cx + 10 + int((y - 154) * 0.12)
        for xx in range(x, min(cx + 26, x + 14)):
            p[xx, y] = (74, 56, 44, 255)
    # ちょうちん（やぶれ）と 土台
    for lx in (cx - 52, cx + 40):
        for y in range(150, 176):
            for x in range(lx, lx + 12):
                if ((x - lx - 6) / 6.0) ** 2 + ((y - 163) / 13.0) ** 2 <= 1:
                    p[x, y] = ((214, 70, 60) if noise(x, y, 2) < 0.8 else (40, 20, 20)) + (255,)
    for y in range(236, Hd):
        for x in range(4, Wd - 4):
            c = (110, 108, 116) if ((x // 16 + y // 8) % 2) else (96, 94, 104)
            p[x, y] = c + (255,)
    # かれた つた
    for i in range(14):
        x = int(noise(i, 3, 8) * Wd); y = 118 + int(noise(i, 4, 8) * 60)
        for k in range(30):
            if 0 <= x < Wd and y < Hd: p[x, y] = (70, 82, 52, 255)
            y += 1; x += 1 if noise(i, k, 9) > 0.6 else (-1 if noise(i, k, 9) < 0.3 else 0)
    tiles = []
    for r in range(4):
        for c in range(5):
            tiles.append(img.crop((c * CS, r * CS, c * CS + CS, r * CS + CS)))
    return tiles

def build(put, chip, ts, depth, masks, pine):
    cave_floor = tex((146, 124, 98), 21, 2, 0.12, specks=(116, 98, 78))
    snow = tex((236, 242, 250), 22, 3, 0.05, specks=(255, 255, 255))
    ice = tex((184, 224, 246), 23, 4, 0.08)
    ip = ice.load()
    for i in range(-64, 64, 22):                              # こおりの ひかり
        for t in range(0, 20):
            x, y = i + t, t * 2
            if 0 <= x < CS and 0 <= y < CS: ip[x, y] = (236, 248, 255, 255)
    grass = chip(ts, 40)
    put(cave_floor, 1180)
    put(ladder(cave_floor, True), 1181)
    put(ladder(cave_floor, False), 1182)
    put(blob((120, 114, 110), (50, 46, 44), (168, 162, 156)), 1183)
    put(blob((150, 110, 210), (70, 40, 110), (220, 190, 255), 'crystal'), 1184)
    put(blob((120, 108, 96), (60, 52, 46), (156, 146, 134), 'stalagmite'), 1185)
    put(blob((170, 220, 245), (70, 130, 180), (236, 250, 255), 'ice'), 1186)
    put(snowy(pine), 1187)
    put(snow_grass(snow, 0), 1188)
    put(snow, 1189)
    put(ice, 1190)
    put(boards((96, 70, 52), 24), 1191)
    put(tatami(25), 1192)
    put(mansion_wall(), 1193)
    put(candle(), 1194)
    put(cobweb(), 1195)
    put(screen(), 1196)
    put(hitodama(), 1197)
    put(ladder(ice, True, hole=(40, 70, 100)), 1198)
    put(ladder(ice, False), 1199)
    sets = [
        (1200, rock_tex((100, 94, 92), 31), cave_floor, (70, 64, 62), (34, 30, 30)),
        (1250, rock_tex((164, 146, 118), 32), grass, (118, 98, 76), (70, 56, 42)),
        (1300, tex((160, 174, 196), 33, 3, 0.16, specks=(250, 252, 255)), snow, (104, 120, 146), (62, 76, 98)),   # ゆきの がけ（あおい いわ）
        (1350, tex((92, 146, 198), 34, 3, 0.14, specks=(200, 232, 252)), ice, (58, 100, 148), (32, 62, 100)),   # こおりの かべ（こい あお）
    ]
    for base, top, outside, face, outline in sets:
        for i, m in enumerate(masks):
            put(rock_autotile(depth, m, top, outside, face, outline), base + i)
    for i, t in enumerate(mouth((164, 146, 118), (118, 98, 76), (70, 56, 42))):   # 外の がけと 同じ 色
        put(t, 1400 + (i // 3) * 10 + i % 3)
    for i, t in enumerate(mouth((160, 174, 196), (104, 120, 146), (62, 76, 98), dark=(20, 34, 50), snow=True)):
        put(t, 1403 + (i // 3) * 10 + i % 3)
    for i, t in enumerate(mansion()):
        put(t, 1420 + (i // 5) * 10 + i % 5)
    return snow

def anim_frames(snow):
    return [snow_grass(snow, 1.5 * math.sin(2 * math.pi * k / 8)) for k in range(8)], \
           [snow_grass(snow, a) for a in (4.0, -3.0, 2.0, -1.0)]
