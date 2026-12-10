# ムサホー団の アジトの チップ（make_story.py から 呼ばれる）
#   アジトの ステージだけ Data/Image/Map/mapchip_musaho.png を つかう（mapchip1.png の うしろに 2行 たした もの）
#   1540 てつの ゆか          1541 きいろと くろの しましま ゆか   1542 てつの かべ（とおれない）
#   1543 かべ＋だんの はた    1544 らくがきの かべ                  1545 きばこ          1546 ドラムかん
#   1547 ゴミの やま          1548 だんの もんしょうの ゆか         1549 そうさばん      1550 むらさきの じゅうたん
#   1551 ぎょくざ            1552 シャッター（しまっている。とおれない） 1553 モニターの かべ  1554 ロッカー
#   1555 からっぽの おり
import math
from PIL import Image, ImageDraw
from chips_dungeon import noise, shade, tex

CS = 64
RED = (206, 40, 56)
STEEL = (78, 80, 96)


def floor_plate(seed=1):
    img = tex((70, 72, 86), seed, 2, 0.10)
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            if x % 32 == 0 or y % 32 == 0:
                p[x, y] = (44, 46, 56, 255)
            elif x % 32 == 1 or y % 32 == 1:
                p[x, y] = (100, 102, 118, 255)
    for cx in (5, 27, 37, 59):
        for cy in (5, 27, 37, 59):
            p[cx, cy] = (130, 132, 150, 255)
            p[cx + 1, cy + 1] = (40, 40, 50, 255)
    return img


def hazard():
    img = floor_plate(2)
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            if 20 <= y <= 43:
                yellow = ((x + y) // 8) % 2 == 0
                c = (236, 196, 40) if yellow else (34, 32, 36)
                if y in (20, 43):
                    c = (30, 28, 30)
                p[x, y] = c + (255,)
    return img


def wall(seed=3):
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            k = 0.92 + 0.1 * noise(x // 4, y // 4, seed)
            c = shade((92, 94, 112), k)
            if y < 6:
                c = (40, 40, 52)                         # 上の ふち
            elif y > 54:
                c = (54, 56, 68) if y > 57 else (120, 30, 44)   # はばき（赤い すじ）
            elif x % 32 in (0, 31):
                c = (60, 62, 76)
            elif (y - 6) % 16 == 0:
                c = (70, 72, 88)
            if 6 <= y <= 54 and x % 32 in (4, 27) and (y - 6) % 16 in (3, 12):
                c = (150, 152, 170)                      # びょう
            p[x, y] = c + (255,)
    return img


def emblem(d, cx, cy, r, ring=RED, bg=(24, 22, 30), cup=(240, 236, 228)):
    """だんの もんしょう：あかい わの なかに ひびの はいった ティーカップ"""
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=ring)
    d.ellipse([cx - r + max(2, r // 6), cy - r + max(2, r // 6), cx + r - max(2, r // 6), cy + r - max(2, r // 6)], fill=bg)
    s = r / 16.0
    d.rectangle([cx - 8 * s, cy - 5 * s, cx + 5 * s, cy + 6 * s], fill=cup)          # カップ
    d.ellipse([cx + 3 * s, cy - 3 * s, cx + 10 * s, cy + 4 * s], outline=cup, width=max(1, int(2 * s)))   # とって
    d.rectangle([cx - 11 * s, cy + 7 * s, cx + 8 * s, cy + 9 * s], fill=cup)         # おさら
    pts = [(cx - 2 * s, cy - 6 * s), (cx + 1 * s, cy - 1 * s), (cx - 3 * s, cy + 2 * s), (cx, cy + 7 * s)]
    d.line(pts, fill=ring, width=max(1, int(2 * s)))                                 # ひび


def wall_banner():
    img = wall(4)
    d = ImageDraw.Draw(img)
    d.rectangle([16, 6, 47, 50], fill=(30, 26, 36))
    d.polygon([(16, 50), (32, 58), (47, 50)], fill=(30, 26, 36))
    d.rectangle([16, 6, 47, 9], fill=(214, 180, 70))
    emblem(d, 32, 30, 13)
    return img


def wall_graffiti():
    img = wall(5)
    d = ImageDraw.Draw(img)
    # らくがき：ばつ・なみせん・「ム」っぽい もじ
    d.line([(8, 14), (24, 30)], fill=(236, 60, 150), width=3)
    d.line([(24, 14), (8, 30)], fill=(236, 60, 150), width=3)
    for x in range(30, 58, 2):
        d.point((x, 20 + int(4 * math.sin(x * 0.5))), fill=(80, 220, 120))
        d.point((x, 21 + int(4 * math.sin(x * 0.5))), fill=(80, 220, 120))
    d.line([(36, 34), (30, 48), (52, 48)], fill=(250, 220, 60), width=3)
    d.line([(46, 40), (54, 50)], fill=(250, 220, 60), width=3)
    d.line([(10, 40), (22, 50)], fill=(90, 170, 250), width=2)
    return img


def crate():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rectangle([6, 10, 57, 60], fill=(150, 104, 58), outline=(70, 46, 26), width=2)
    for y in (24, 38, 52):
        d.line([(8, y), (55, y)], fill=(112, 76, 40))
    d.line([(8, 12), (55, 58)], fill=(112, 76, 40), width=4)
    d.rectangle([6, 10, 57, 14], fill=(176, 128, 76))
    d.text((20, 28), '!', fill=(206, 40, 56))
    return img


def drum():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rectangle([14, 14, 49, 58], fill=(170, 40, 50), outline=(80, 20, 26), width=2)
    d.ellipse([14, 8, 49, 20], fill=(200, 70, 80), outline=(80, 20, 26), width=2)
    for y in (28, 44):
        d.line([(15, y), (48, y)], fill=(110, 26, 34), width=2)
    d.line([(20, 22), (20, 56)], fill=(226, 110, 120))
    return img


def trash():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.ellipse([6, 30, 58, 62], fill=(64, 64, 70))
    d.ellipse([12, 22, 40, 52], fill=(44, 44, 52))                     # ゴミぶくろ
    d.ellipse([30, 30, 56, 58], fill=(56, 60, 66))
    d.line([(24, 22), (28, 16)], fill=(30, 30, 36), width=3)
    d.rectangle([40, 18, 50, 30], fill=(240, 200, 60))                 # カップめん の から
    d.rectangle([8, 50, 18, 58], fill=(220, 60, 60))                   # あきかん
    d.ellipse([46, 50, 58, 58], fill=(230, 230, 236))                  # かみくず
    return img


def emblem_floor():
    img = floor_plate(6)
    d = ImageDraw.Draw(img)
    emblem(d, 32, 32, 28, bg=(40, 36, 48))
    return img


def console():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rectangle([4, 26, 59, 60], fill=(60, 62, 76), outline=(30, 30, 40), width=2)
    d.rectangle([10, 4, 53, 28], fill=(30, 30, 40))
    d.rectangle([13, 7, 50, 25], fill=(40, 140, 110))
    for y in range(9, 24, 4):
        d.line([(16, y), (16 + (y * 7) % 30, y)], fill=(150, 250, 200))
    for i, c in enumerate([(230, 60, 60), (240, 200, 60), (60, 200, 90), (60, 140, 240)]):
        d.ellipse([10 + i * 12, 36, 18 + i * 12, 44], fill=c)
    d.rectangle([10, 48, 53, 54], fill=(40, 40, 50))
    return img


def carpet():
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            k = 0.94 + 0.08 * noise(x // 2, y // 2, 8)
            c = shade((96, 42, 110), k)
            if x < 4 or x > 59:
                c = (214, 180, 70)
            elif x in (6, 57):
                c = (60, 24, 70)
            p[x, y] = c + (255,)
    return img


def throne():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rectangle([12, 2, 51, 40], fill=(40, 30, 46), outline=(214, 180, 70), width=3)
    d.polygon([(12, 2), (22, -6), (32, 2), (42, -6), (51, 2)], fill=(214, 180, 70))
    emblem(d, 32, 20, 10)
    d.rectangle([8, 36, 55, 50], fill=(130, 20, 36), outline=(214, 180, 70), width=2)
    d.rectangle([10, 50, 16, 62], fill=(214, 180, 70))
    d.rectangle([47, 50, 53, 62], fill=(214, 180, 70))
    return img


def shutter():
    img = Image.new('RGBA', (CS, CS))
    p = img.load()
    for y in range(CS):
        for x in range(CS):
            c = (150, 152, 166) if (y // 6) % 2 == 0 else (120, 122, 136)
            if y % 6 == 5:
                c = (80, 82, 96)
            if x < 4 or x > 59:
                c = (60, 62, 74)
            if y > 54:
                yellow = ((x + y) // 6) % 2 == 0
                c = (236, 196, 40) if yellow else (34, 32, 36)
            p[x, y] = c + (255,)
    d = ImageDraw.Draw(img)
    d.ellipse([26, 20, 38, 32], fill=(206, 40, 56))                    # ロック ランプ
    return img


def monitor_wall():
    img = wall(7)
    d = ImageDraw.Draw(img)
    for i, (x0, y0) in enumerate([(6, 10), (34, 10), (6, 32), (34, 32)]):
        d.rectangle([x0, y0, x0 + 24, y0 + 18], fill=(20, 20, 28))
        d.rectangle([x0 + 2, y0 + 2, x0 + 22, y0 + 16], fill=[(40, 120, 160), (160, 40, 60), (40, 150, 90), (120, 90, 160)][i])
        d.line([(x0 + 4, y0 + 12), (x0 + 10, y0 + 6), (x0 + 15, y0 + 10), (x0 + 20, y0 + 4)], fill=(220, 240, 250))
    return img


def locker():
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    for i in range(2):
        x0 = 6 + i * 26
        d.rectangle([x0, 2, x0 + 25, 62], fill=(84, 96, 120), outline=(40, 44, 58), width=2)
        for y in (8, 12, 16):
            d.line([(x0 + 6, y), (x0 + 19, y)], fill=(50, 56, 72))
        d.rectangle([x0 + 18, 30, x0 + 21, 38], fill=(200, 200, 210))
    return img


def cage(inside=None):
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rectangle([4, 52, 59, 62], fill=(50, 50, 60))
    if inside:
        inside(d)
    for x in range(6, 60, 8):
        d.line([(x, 6), (x, 54)], fill=(170, 172, 190), width=2)
    d.rectangle([4, 2, 59, 8], fill=(120, 122, 140), outline=(50, 50, 60))
    d.rectangle([4, 50, 59, 54], fill=(120, 122, 140))
    return img


def captive_spring(d):
    d.ellipse([16, 22, 48, 50], fill=(120, 200, 110))           # みどりの けもの
    d.ellipse([22, 14, 42, 32], fill=(150, 220, 130))
    for x, y in ((18, 16), (40, 14), (30, 10)):
        d.ellipse([x, y, x + 8, y + 8], fill=(250, 170, 200))   # はなびら
    d.point((28, 22), fill=(30, 30, 30)); d.point((36, 22), fill=(30, 30, 30))


def captive_autumn(d):
    d.ellipse([16, 24, 48, 50], fill=(70, 50, 110))             # むらさきの けもの
    d.ellipse([22, 14, 42, 32], fill=(90, 66, 140))
    d.ellipse([34, 8, 46, 20], fill=(250, 230, 120))            # つき
    d.ellipse([38, 6, 50, 18], fill=(0, 0, 0, 0))
    d.point((28, 22), fill=(250, 220, 80)); d.point((36, 22), fill=(250, 220, 80))


CHIPS = {
    1540: floor_plate, 1541: hazard, 1542: wall, 1543: wall_banner, 1544: wall_graffiti, 1545: crate, 1546: drum,
    1547: trash, 1548: emblem_floor, 1549: console, 1550: carpet, 1551: throne, 1552: shutter, 1553: monitor_wall,
    1554: locker, 1555: cage,
}
# とおれない チップ（BlockList.csv）
BLOCKED = [1542, 1543, 1544, 1545, 1546, 1547, 1549, 1551, 1552, 1553, 1554, 1555]


def build_sheet(src_png, dst_png, rows=156):
    """mapchip1.png の うしろに 2行 たした シートを 作る"""
    base = Image.open(src_png).convert('RGBA')
    sheet = Image.new('RGBA', (base.width, rows * CS), (0, 0, 0, 0))
    sheet.paste(base, (0, 0))
    for n, fn in CHIPS.items():
        sheet.paste(fn(), ((n % 10) * CS, (n // 10) * CS))
    sheet.save(dst_png)
    return rows


def event_images():
    """32×32 の イベントの 絵（おりの なかの けもの・黒宝・はり紙）"""
    out = {}
    out['cage_spring'] = cage(captive_spring)
    out['cage_autumn'] = cage(captive_autumn)
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))             # 黒宝の だい
    d = ImageDraw.Draw(img)
    d.rectangle([16, 40, 47, 62], fill=(200, 190, 170), outline=(110, 100, 80), width=2)
    d.rectangle([12, 36, 51, 42], fill=(226, 216, 196), outline=(110, 100, 80), width=2)
    d.polygon([(32, 6), (46, 20), (32, 36), (18, 20)], fill=(30, 20, 40), outline=(160, 120, 220))
    d.polygon([(32, 10), (40, 20), (32, 18)], fill=(120, 90, 170))
    out['kokuhou'] = img
    img = Image.new('RGBA', (CS, CS), (0, 0, 0, 0))             # だんの はり紙
    d = ImageDraw.Draw(img)
    d.rectangle([12, 8, 52, 58], fill=(240, 236, 220), outline=(120, 110, 90), width=2)
    emblem(d, 32, 26, 12)
    for y in (44, 50):
        d.line([(18, y), (46, y)], fill=(80, 80, 90), width=2)
    out['musaho_note'] = img
    return {k: v.resize((32, 32), Image.BOX) for k, v in out.items()}
