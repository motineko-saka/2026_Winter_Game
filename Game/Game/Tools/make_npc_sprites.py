# 町の 人・パレスの 人の 歩きの 絵（32×32 が 横3・たて4）を 作る
#   python Tools/make_npc_sprites.py   （Game フォルダで 実行）
#   たて：上・下・左・右の 向き　横：立ち・歩き1・歩き2（オタクの 絵と 同じ ならび）
#
# オタクの 絵（Data/Image/Trainer/Otaku/otaku.png）に あわせて 作っている
#   ・頭の 形、かおの まど、体・うで・足の 大きさは オタクと 同じ
#   ・部位ごとに 4つの 色（明るい・ふつう・かげ・ふち）。ふちは その部位の こい色（黒一色に しない）
#   ・はだの 色は オタクと 同じ
#   ・はかせだけは ノベルの 立ち絵（Data/Image/Character/hakase.png）の 見た目に あわせる
#
# 作る 人（ファイル名）
#   町・パレス … hakase boy girl lady teacher moribito kazane maid guard
#   建物の 中  … mom（おかあさん） nun（シスター） clerk（ショップ） elder（おじいさん） oneesan（おねえさん）
#                shounen（しょうねん） cook（りょうりにん） grand_guard（大宮殿の門番）
#   トレーナー … ken mina gorou homura minamo hayate yumeno grandmaster
import colorsys
import os
from PIL import Image

S = 32

# ---------------------------------------------------------------------
# 色
# ---------------------------------------------------------------------
SKIN = [(255, 236, 205), (255, 225, 175), (238, 190, 147), (215, 144, 110), (83, 71, 33)]   # 明るい・ふつう・かげ・こいかげ・ふち


def ramp(base):
    """ふつうの 色から 明るい・ふつう・かげ・ふち を 作る（かげは すこし 青む、明るいのは すこし 黄色む）"""
    r, g, b = [v / 255.0 for v in base[:3]]
    h, s, v = colorsys.rgb_to_hsv(r, g, b)

    def mk(dh, ks, kv, addv=0.0):
        hh = (h + dh) % 1.0
        ss = max(0.0, min(1.0, s * ks))
        vv = max(0.0, min(1.0, v * kv + addv))
        rr, gg, bb = colorsys.hsv_to_rgb(hh, ss, vv)
        return (int(rr * 255), int(gg * 255), int(bb * 255))
    warm = -0.02 if 0.1 < h < 0.6 else 0.02
    return [mk(warm, 0.75, 1.12, 0.06), tuple(base[:3]), mk(-warm, 1.12, 0.76), mk(-warm, 1.05, 0.58), mk(-warm, 1.0, 0.34)]


# ---------------------------------------------------------------------
# オタクから とった 頭の 形（行 → 左はし, 右はし）
# ---------------------------------------------------------------------
HEAD_FRONT = {1: (13, 19), 2: (11, 21), 3: (9, 23), 4: (8, 24), 5: (7, 25), 6: (6, 26), 7: (6, 26), 8: (5, 27), 9: (5, 27),
              10: (6, 26), 11: (6, 26), 12: (6, 26), 13: (6, 26), 14: (7, 25), 15: (8, 24), 16: (9, 23), 17: (10, 22),
              18: (11, 21), 19: (12, 20)}
FACE_FRONT = {11: (12, 20), 12: (10, 22), 13: (10, 22), 14: (10, 22), 15: (8, 24), 16: (9, 23), 17: (10, 22), 18: (11, 21),
              19: (12, 20)}
CHEEK_FRONT = {12: [(6, 7), (25, 26)], 13: [(6, 7), (25, 26)], 14: [(7, 7), (25, 25)]}       # 横がみの 外の ほお
HEAD_SIDE = {1: (13, 19), 2: (11, 21), 3: (9, 23), 4: (8, 24), 5: (7, 25), 6: (6, 26), 7: (6, 26), 8: (5, 27), 9: (5, 27),
             10: (5, 27), 11: (6, 27), 12: (7, 27), 13: (8, 27), 14: (8, 27), 15: (8, 27), 16: (8, 26), 17: (9, 25),
             18: (10, 23), 19: (11, 20)}
FACE_SIDE = {11: (8, 13), 12: (8, 17), 13: (8, 21), 14: (8, 21), 15: (8, 21), 16: (8, 21), 17: (9, 19), 18: (10, 19),
             19: (11, 19)}
HEAD_BACK = {k: v for k, v in HEAD_FRONT.items() if k <= 17}

# ---------------------------------------------------------------------
# 体（オタクに あわせた 手がき）。1文字 = 1ピクセル
#   T U V t … 上の 服（ふつう・かげ・明るい・ふち）   P Q p … 下の 服（ふつう・かげ・ふち）
#   F f … くつ（ふつう・ふち）   1 2 3 o … はだ（ふつう・かげ・こいかげ・ふち）
# ---------------------------------------------------------------------
BODY_FRONT = [
    ".......tVTTTTTTTTTTTTTTTUt......",   # 19
    ".......tVTTTTTTTTTTTTTTTUt......",   # 20
    "......tVTtVTTTTTTTTTTTUtTUt.....",   # 21
    "......tVTtVTTTTTTTTTTTUtTUt.....",   # 22
    ".....tVTTtVTTTTTTTTTTTUtTTUt....",   # 23
    ".....o12otVTTTTTTTTTTTUto23o....",   # 24
    ".....oo2otVTTTTTTTTTTTUto2oo....",   # 25
    "......oo..pPPPPPPPPPPPp..oo.....",   # 26
    "..........pPPPPPpPPPPQp.........",   # 27
    "...........pPPPp.pPPQp..........",   # 28
    "...........fFFFf.fFFFf..........",   # 29
    "...........fFFFf.fFFFf..........",   # 30
    "............fff...fff...........",   # 31
]
BODY_SIDE = [
    "..........tVTTTTTTTTTUt.........",   # 19
    "..........tVTTTTTTTTTUt.........",   # 20
    "..........tVTTtVTUtTTUt.........",   # 21
    "..........tVTTtVTUtTTUt.........",   # 22
    "..........tVTTtVTUtTTUt.........",   # 23
    "..........tVTTtVTUtTTUt.........",   # 24
    "...........tTTo12otTUt..........",   # 25
    "...........pPPoo2oPPp...........",   # 26
    "...........pPPPooPPPp...........",   # 27
    "...........pPPPPpPPQp...........",   # 28
    "...........fFFFf.fFFf...........",   # 29
    "...........fFFFf.fFFFf..........",   # 30
    "...........ffff..ffff...........",   # 31
]
BODY_SIDE_WALK = [                      # 歩き：前の 足を ふみだす
    "..........tVTTTTTTTTTUt.........",
    "..........tVTTTTTTTTTUt.........",
    "..........tVTtVTUtTTTUt.........",
    "..........tVTtVTUtTTTUt.........",
    "..........tVTtVTUtTTTUt.........",
    "..........tVTtVTUtTTTUt.........",
    "...........tTo12otTTUt..........",
    "..........pPPoo2oPPPPp..........",
    ".........pPPPPooPPpPPQp.........",
    "........pPPPPp...pPPPQp.........",
    "........fFFFf.....fFFFf.........",
    "........fFFFf.....ffFFf.........",
    "........ffff........ff..........",
]


def body_rows(view, frame):
    if view == 'side':
        return BODY_SIDE if frame == 0 else BODY_SIDE_WALK
    return BODY_FRONT


# ---------------------------------------------------------------------
# 絵を ためる 入れもの（部位・明るさ を ピクセルごとに もつ）
# ---------------------------------------------------------------------
class Cv:
    def __init__(self, ramps):
        self.c = {}          # (x, y) -> (部位, 明るさ 0〜4)
        self.ramps = ramps
        self.order = {}
        self.n = 0

    def put(self, x, y, part, tone):
        x, y = int(x), int(y)
        if 0 <= x < S and 0 <= y < S:
            self.n += 1
            self.c[(x, y)] = (part, tone)
            self.order[(x, y)] = self.n

    def erase(self, x, y):
        self.c.pop((int(x), int(y)), None)

    def part(self, x, y):
        v = self.c.get((int(x), int(y)))
        return v[0] if v else None

    def fill_rows(self, rows, part, tone=1, shade_right=True):
        for y, (x0, x1) in rows.items():
            for x in range(x0, x1 + 1):
                t = tone
                if shade_right and x >= x1 - 1:
                    t = max(tone, 2)
                elif shade_right and x == x0:
                    t = 0 if tone == 1 else tone
                self.put(x, y, part, t)

    def ellipse(self, cx, cy, rx, ry, part, tone=1, cond=None):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2 <= 1.0 and (cond is None or cond(x, y)):
                    t = tone
                    if tone == 1:
                        if (x + 0.5 - cx) > rx * 0.45 or (y + 0.5 - cy) > ry * 0.55:
                            t = 2
                        elif (x + 0.5 - cx) < -rx * 0.35 and (y + 0.5 - cy) < -ry * 0.2:
                            t = 0
                    self.put(x, y, part, t)

    def render(self, outline_priority):
        img = Image.new('RGBA', (S, S), (0, 0, 0, 0))
        p = img.load()
        for (x, y), (part, tone) in self.c.items():
            p[x, y] = tuple(self.ramps[part][tone]) + (255,)
        # まわりの ふち：となりの 部位の ふちの 色（優先の じゅんに）
        for y in range(S):
            for x in range(S):
                if (x, y) in self.c:
                    continue
                best = None
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    v = self.c.get((x + dx, y + dy))
                    if v and v[1] != 4:
                        rank = outline_priority.index(v[0]) if v[0] in outline_priority else 99
                        if best is None or rank < best[0]:
                            best = (rank, v[0])
                if best:
                    p[x, y] = tuple(self.ramps[best[1]][4]) + (255,)
        return img


# ---------------------------------------------------------------------
# 1コマ
# ---------------------------------------------------------------------
def draw(ch, view, frame):
    ramps = {
        'skin': SKIN, 'hair': ramp(ch.get('hair_c', (90, 60, 44))), 'top': ramp(ch['top_c']), 'lower': ramp(ch.get('lower_c', (60, 72, 120))),
        'shoe': ramp(ch.get('shoe', (60, 50, 50))), 'white': ramp((240, 240, 244)), 'acc': ramp(ch.get('accent', (240, 196, 64))),
        'acc2': ramp(ch.get('accent2', (200, 60, 70))), 'eye': [(255, 255, 255)] + [ch.get('eye', (70, 45, 45))] * 3 + [(40, 25, 30)],
        'metal': ramp(ch.get('metal', (190, 200, 218))), 'wood': ramp((150, 104, 62)), 'cape': ramp(ch.get('cape', (236, 240, 250))),
        'coat': ramp((244, 244, 248)), 'inner': ramp(ch.get('inner', (120, 160, 210))),
        'hat': ramp(ch.get('hat_c', (240, 240, 240))), 'apron': ramp(ch.get('apron_c', (248, 248, 250))),
        'tab': ramp((74, 80, 96)), 'vest': ramp(ch.get('vest_c', (150, 130, 86))),
    }
    cv = Cv(ramps)
    dy = 1 if frame else 0                                     # 歩くと 1ピクセル しずむ（オタクと 同じ）
    side = view == 'side'
    back = view == 'back'

    # ---- 後ろの もの ----
    if ch.get('cape') and not back:
        for y in range(19 + dy, 30):
            for x in range(9, 24) if not side else range(15, 23):
                cv.put(x, y, 'cape', 2 if (x >= 21 or side) else 1)
    if ch['hair'] == 'long' and not back:
        rows = {y: ((5, 8), (24, 27)) for y in range(10 + dy, 25 + dy)} if not side else {y: ((18, 25 - max(0, y - 20 - dy)),) for y in range(10 + dy, 26 + dy)}
        for y, segs in rows.items():
            for (a, b) in segs:
                for x in range(a, b + 1):
                    cv.put(x, y, 'hair', 2 if x in (b, a) else 1)
    if ch['hair'] == 'pigtails' and not back:
        for cx in ((4.5, 27.5) if not side else (24.5,)):
            cv.ellipse(cx, 13.5 + dy, 2.8, 5.2, 'hair')
    if ch.get('spear') and not back:
        x = 28 if not side else 6
        for y in range(4, 31):
            cv.put(x, y, 'wood', 1 if y % 5 else 2)
        for (sx, sy, t) in ((x, 0, 0), (x - 1, 1, 1), (x, 1, 0), (x + 1, 1, 2), (x - 1, 2, 1), (x, 2, 1), (x + 1, 2, 2), (x, 3, 2)):
            cv.put(sx, sy, 'metal', t)
        cv.put(x - 1, 4, 'acc', 1); cv.put(x, 4, 'acc', 1); cv.put(x + 1, 4, 'acc', 2)
    if ch.get('rod') and not back:                       # つりざお（体の うしろ）
        x = 28 if not side else 5
        for y in range(1, 27):
            cv.put(x, y, 'wood', 2 if y > 20 else 1)
        for y in range(1, 4):
            cv.put(x + (1 if not side else -1), y + 1, 'white', 2)     # いと
        cv.put(x, 21, 'metal', 1); cv.put(x, 22, 'metal', 2)          # リール
    if ch.get('staff') and not back:
        x = 28 if not side else 5
        for y in range(8, 32):
            cv.put(x, y, 'wood', 1 if x != 28 else 2)
        cv.ellipse(x, 7, 1.8, 1.8, 'wood')
        cv.put(x - 1, 10, 'white', 0); cv.put(x + 1, 11, 'white', 0)

    # ---- 体 ----
    rows = body_rows('side' if side else 'front', frame)
    lift_l = frame == 2 and not side      # 立ちの 足を 1ピクセル 上げる（左右 こうたい）
    lift_r = frame == 1 and not side
    lower = ch['lower']
    code = {'T': ('top', 1), 'U': ('top', 2), 'V': ('top', 0), 't': ('top', 3),
            'P': ('lower', 1), 'Q': ('lower', 2), 'p': ('lower', 3),
            'F': ('shoe', 1), 'f': ('shoe', 3), '1': ('skin', 1), '2': ('skin', 2), '3': ('skin', 3), 'o': ('skin', 4)}
    for i, line in enumerate(rows):
        y = 19 + i + dy
        for x, chh in enumerate(line):
            if chh == '.':
                continue
            part, tone = code[chh]
            yy = y
            if not side and y >= 27 + dy and ((lift_l and x <= 15) or (lift_r and x >= 17)):
                yy = y - 1
            if lower in ('shorts', 'skirt', 'dress_short') and part == 'lower' and i >= 9:
                part, tone = 'skin', (1 if chh == 'P' else 2 if chh == 'Q' else 4)    # 足は はだ
            if lower in ('long', 'hakama') and part in ('lower', 'shoe') and i >= 8:
                continue                                                       # 長い すそで かくれる
            if part == 'skin' and tone == 4:
                part, tone = 'skin', 4
            if yy < S:
                cv.put(x, yy, part, tone)

    outfit = ch.get('outfit')
    top0 = 19 + dy
    waist = 26 + dy

    # ---- 下の 服 ----
    if lower == 'shorts':
        for y in range(waist, waist + 2):
            for x in range(10, 23) if not side else range(11, 21):
                cv.put(x, y, 'lower', 3 if x in (10, 22) or y == waist + 1 and x == 16 else (2 if x >= 20 else 1))
    elif lower in ('skirt', 'dress_short'):
        part = 'top' if lower == 'dress_short' else 'lower'
        for i, y in enumerate(range(waist - 1, waist + 3)):
            a, b = (10 - i // 2, 22 + i // 2) if not side else (10 - i // 2, 21 + i // 2)
            for x in range(a, b + 1):
                t = 1
                if x >= b - 1: t = 2
                if x == a: t = 0
                if (x - a) % 4 == 3 and i >= 1: t = 2                         # ひだ
                cv.put(x, y, part, t)
        if lower == 'dress_short' and not back:
            for x in range(8, 25, 2) if not side else range(8, 24, 2):
                cv.put(x, waist + 3, 'white', 0)
    elif lower in ('long', 'hakama'):
        part = 'lower'
        for i, y in enumerate(range(waist - 1, 31)):
            w = min(3, i // 2)
            a, b = (10 - w, 22 + w) if not side else (10 - w, 21 + w)
            sway = (1 if frame == 1 else -1 if frame == 2 else 0) if i > 2 else 0
            for x in range(a + sway, b + 1 + sway):
                t = 1
                if x >= b + sway - 1: t = 2
                if x == a + sway: t = 0
                if lower == 'hakama' and not side and (x - a - sway) in (5, 11): t = 2
                if lower == 'long' and not side and (x - a - sway) in (4, 9): t = 2 if i > 2 else t
                cv.put(x, y, part, t)
        for x in range(12, 16):
            cv.put(x, 31, 'shoe', 1)
        for x in range(17, 21):
            cv.put(x, 31, 'shoe', 1)

    # ---- 上の 服の かざり ----
    if outfit == 'labcoat':
        for y in range(top0, waist + 4):
            for x in range(6, 27) if not side else range(9, 23):
                if cv.part(x, y) in ('top', 'lower') or (y >= waist and (7 <= x <= 25 if not side else 10 <= x <= 22)):
                    edge = x in (6, 7, 25, 26) if not side else x in (9, 22)
                    cv.put(x, y, 'coat', 2 if (x >= 24 or (side and x >= 21)) else (0 if x in (7, 10) else 1))
        if not back and not side:
            for y in range(top0, waist + 1):
                for x in range(14, 19):
                    cv.put(x, y, 'inner', 1 if x < 18 else 2)
            for y in range(top0 + 1, top0 + 6):
                cv.put(16, y, 'acc2', 1); cv.put(15 if y < top0 + 5 else 16, y, 'acc2', 1 if y < top0 + 5 else 2)
            cv.put(13, top0, 'coat', 3); cv.put(19, top0, 'coat', 3)
            for y in (top0 + 3, top0 + 5):
                cv.put(20, y, 'coat', 3)
            for x in range(10, 13):
                cv.put(x, top0 + 4, 'coat', 2)                               # むねポケット
            for y in range(top0, waist + 3):
                cv.put(13, y, 'coat', 3); cv.put(19, y, 'coat', 3)
        if side and not back:
            for y in range(top0, waist + 3):
                cv.put(10, y, 'coat', 3)
    if not back:
        if outfit == 'tshirt' and not side:
            for x in range(13, 20):
                cv.put(x, top0 + 3, 'acc', 1); cv.put(x, top0 + 4, 'acc', 2 if x > 17 else 1)
            for x in (14, 18):
                cv.put(x, top0 + 3, 'acc', 0)
            for x in range(13, 20):
                cv.put(x, top0, 'top', 3)
        if outfit == 'girl' and not side:
            for x in range(12, 21):
                cv.put(x, top0, 'white', 1 if x < 19 else 2)
            for x in range(13, 20):
                cv.put(x, top0 + 1, 'white', 1 if x < 18 else 2)
            for (x, y, t) in ((14, top0 + 2, 1), (15, top0 + 2, 1), (16, top0 + 2, 3), (17, top0 + 2, 1), (18, top0 + 2, 1),
                              (14, top0 + 3, 2), (18, top0 + 3, 2)):
                cv.put(x, y, 'acc2', t)
        if outfit == 'dress':
            if not side:
                for x in range(12, 21):
                    cv.put(x, top0 + (0 if x in (12, 20) else 1 if x in (13, 19) else 2), 'white', 0 if x % 2 else 1)
                cv.put(16, top0 + 3, 'acc', 0)
            for x in range(8, 25) if not side else range(10, 22):
                if cv.part(x, waist - 1) in ('top', 'lower'):
                    cv.put(x, waist - 1, 'top', 3)
        if outfit == 'suit' and not side:
            for y in range(top0, top0 + 4):
                for x in range(15 - (1 if y < top0 + 2 else 0), 18 + (1 if y < top0 + 2 else 0)):
                    cv.put(x, y, 'white', 1 if x < 17 else 2)
            for (x, y) in ((14, top0 + 2), (18, top0 + 2), (15, top0 + 4), (17, top0 + 4)):
                cv.put(x, y, 'top', 3)
            for y in (top0 + 5, top0 + 7):
                cv.put(16, y, 'acc', 0)
            cv.put(20, top0 + 2, 'acc2', 0)
        if outfit == 'kimono':
            if not side:
                for i in range(6):
                    cv.put(12 + i if i < 4 else 15, top0 + i, 'white', 2)
                    cv.put(20 - i if i < 4 else 17, top0 + i, 'white', 2)
                for x in range(10, 23):
                    cv.put(x, waist - 1, 'acc2', 1 if x < 21 else 2); cv.put(x, waist - 2, 'acc2', 0 if x < 21 else 2)
            else:
                for x in range(11, 22):
                    cv.put(x, waist - 1, 'acc2', 1); cv.put(x, waist - 2, 'acc2', 0)
        if outfit == 'maid':
            xs = range(11, 22) if not side else range(9, 14)
            for y in range(top0 + 3, waist + 4):
                for x in xs:
                    if not side and (y > waist and (x in (11, 21))):
                        continue
                    cv.put(x, y, 'white', 2 if x >= max(xs) - 1 else 1)
            if not side:
                for x in range(13, 20):
                    cv.put(x, top0, 'white', 1); cv.put(x, top0 + 1, 'white', 2 if x in (13, 19) else 1)
                cv.put(16, top0 + 1, 'acc2', 1); cv.put(15, top0 + 1, 'acc2', 1); cv.put(17, top0 + 1, 'acc2', 1)
                for x in range(11, 22, 2):
                    cv.put(x, waist + 4, 'white', 3)
        if outfit == 'noble':
            if not side:
                for y in range(top0, waist):
                    for x in range(14, 19):
                        cv.put(x, y, 'white', 1 if x < 18 else 2)
                for y in range(top0 + 1, waist - 1, 2):
                    cv.put(15, y, 'acc', 1); cv.put(17, y, 'acc', 1)
                for x in (8, 9, 23, 24):
                    cv.put(x, top0 + 1, 'acc', 0 if x in (8, 23) else 1)
            for x in range(9, 24) if not side else range(10, 22):
                if cv.part(x, waist - 1):
                    cv.put(x, waist - 1, 'acc2', 1 if x < 21 else 2)
            cv.put(16, waist - 1, 'acc', 0)
        if outfit == 'guard':
            if not side:
                for y in range(top0 + 1, waist - 2, 2):
                    cv.put(14, y, 'acc', 0); cv.put(18, y, 'acc', 0)
                for x in (8, 9, 23, 24):
                    cv.put(x, top0, 'acc', 0 if x in (8, 23) else 1)
                    cv.put(x, top0 + 1, 'acc', 2)
            for x in range(9, 24) if not side else range(10, 22):
                if cv.part(x, waist - 1):
                    cv.put(x, waist - 1, 'white', 1 if x < 21 else 2)
            cv.put(16 if not side else 12, waist - 1, 'acc', 0)
    else:
        if outfit == 'maid':
            for y in range(top0 + 3, waist):
                cv.put(15, y, 'white', 1); cv.put(17, y, 'white', 1)
            for x in range(14, 19):
                cv.put(x, waist - 1, 'white', 1)
        if outfit in ('guard', 'noble', 'kimono', 'dress'):
            for x in range(9, 24):
                if cv.part(x, waist - 1):
                    cv.put(x, waist - 1, 'white' if outfit == 'guard' else 'acc2' if outfit != 'dress' else 'top', 1 if outfit != 'dress' else 3)
        if ch.get('cape'):
            for y in range(top0, 30):
                for x in range(8, 25):
                    cv.put(x, y, 'cape', 0 if x == 8 else 2 if x >= 23 else 1)
            for x in range(8, 25):
                cv.put(x, top0, 'acc', 1)
        if ch['hair'] == 'long':
            for y in range(12 + dy, 25 + dy):
                for x in range(8, 25):
                    cv.put(x, y, 'hair', 2 if (x - 8) % 4 == 3 else 1)
            for x in range(9, 24, 2):
                cv.put(x, 25 + dy, 'hair', 2)

    extra_outfits(cv, ch, view, frame, dy)

    # ---- 頭 ----
    head(cv, ch, view, dy)
    after_head(cv, ch, view, dy)
    prio = ['hair', 'hat', 'metal', 'acc', 'skin', 'coat', 'tab', 'top', 'apron', 'vest', 'white', 'lower', 'cape', 'shoe', 'wood',
            'acc2', 'inner', 'eye']
    return cv.render(prio)


def extra_outfits(cv, ch, view, frame, dy):
    """あとから ふやした 服・もちもの"""
    side, back = view == 'side', view == 'back'
    outfit = ch.get('outfit')
    top0 = 19 + dy
    waist = 26 + dy

    # ---- 長い 白衣（はかせ：ノベルの 立ち絵に あわせる） ----
    if outfit == 'labcoat_long':
        hem = 28 + dy
        if not side and not back:
            for y in range(top0, hem + 1):
                for x in range(6, 27):
                    p = cv.part(x, y)
                    flap = y >= waist and (7 <= x <= 12 or 20 <= x <= 25)
                    if (p in ('top',) or flap) and not (13 <= x <= 19 and y >= top0):
                        t = 2 if x >= 23 else (0 if x in (7, 8) and y < waist else 1)
                        if y == hem:
                            t = 3
                        cv.put(x, y, 'coat', t)
            # 中の タートルネック・ベルト・ズボン
            for y in range(top0, waist - 1):
                for x in range(13, 20):
                    cv.put(x, y, 'inner', 0 if (y == top0 and 14 <= x <= 18) else (2 if x >= 18 else 1))
            for x in range(13, 20):
                cv.put(x, waist - 1, 'shoe', 3)
            cv.put(16, waist - 1, 'metal', 0)
            for y in range(waist, hem + 1):
                for x in range(13, 20):
                    cv.put(x, y, 'lower', 3 if (x == 16 and y >= waist + 1) else (2 if x >= 18 else 1))
            # えり（ラペル）
            for y in range(top0, hem + 1):
                cv.put(12, y, 'coat', 3 if y > top0 + 1 else 2)
                cv.put(20, y, 'coat', 3 if y > top0 + 1 else 2)
            for (x, y) in ((12, top0), (13, top0 + 1), (13, top0 + 2), (20, top0), (19, top0 + 1), (19, top0 + 2)):
                cv.put(x, y, 'coat', 0)
            # ネックストラップと 名札
            for (x, y) in ((14, top0 + 1), (14, top0 + 2), (15, top0 + 3), (18, top0 + 1), (18, top0 + 2), (17, top0 + 3)):
                cv.put(x, y, 'acc', 1)
            for x in (15, 16, 17):
                cv.put(x, top0 + 4, 'white', 0 if x < 17 else 1)
                cv.put(x, top0 + 5, 'white', 1 if x < 17 else 2)
            cv.put(16, top0 + 4, 'acc', 0)
            # むねポケットの ペン・こしの ポケット
            for x in range(21, 24):
                cv.put(x, top0 + 3, 'coat', 2)
            cv.put(22, top0 + 1, 'tab', 3); cv.put(22, top0 + 2, 'tab', 1)
            for x in range(8, 12):
                cv.put(x, waist + 1, 'coat', 2)
            # タブレットを かかえる（ひだりうで）
            for y in range(top0 + 3, top0 + 10):
                for x in range(22, 27):
                    t = 3 if (x in (22, 26) or y in (top0 + 3, top0 + 9)) else (0 if (x == 23 and y < top0 + 6) else 1)
                    cv.put(x, y, 'tab', t)
            for (x, y, t) in ((23, top0 + 8, 1), (24, top0 + 8, 1), (25, top0 + 8, 2), (24, top0 + 9, 2), (23, top0 + 9, 2)):
                cv.put(x, y, 'skin', t)
        elif side:
            for y in range(top0, hem + 1):
                for x in range(9, 24):
                    p = cv.part(x, y)
                    tail = y >= waist and 10 <= x <= 22 + (1 if y >= waist + 1 else 0)
                    if p in ('top', 'lower') or tail:
                        cv.put(x, y, 'coat', 2 if x >= 20 else (0 if x == 10 and y < waist else 1))
            for y in range(top0, waist - 1):                    # 前の すきまから 見える 中の 服
                cv.put(10, y, 'inner', 1)
            for x in range(11, 15):
                cv.put(x, top0, 'inner', 0)
            for y in range(top0 + 1, hem + 1):
                cv.put(11, y, 'coat', 3 if y > top0 + 2 else 2)
            for x in range(12, 17):
                cv.put(x, waist + 1, 'coat', 2)
            # 足（すその 下）
            for y in range(hem + 1, min(S, hem + 2)):
                for x in range(12, 21):
                    if cv.part(x, y) == 'coat':
                        cv.put(x, y, 'lower', 1)
            for x in range(10, 24):
                if cv.part(x, hem) == 'coat':
                    cv.put(x, hem, 'coat', 3)
        else:
            for y in range(top0, hem + 1):
                for x in range(6, 27):
                    p = cv.part(x, y)
                    flap = y >= waist and 7 <= x <= 25
                    if p in ('top', 'lower') or flap:
                        cv.put(x, y, 'coat', 2 if x >= 23 else (0 if x in (7, 8) else 1))
            for y in range(waist + 1, hem + 1):
                cv.put(16, y, 'coat', 3)
            for x in range(11, 22):
                cv.put(x, waist - 1, 'coat', 2)
            for x in range(13, 20):
                cv.put(x, top0, 'inner', 1)

    if back:
        if ch.get('apron_c'):
            for x in range(10, 23):
                if cv.part(x, waist - 1):
                    cv.put(x, waist - 1, 'apron', 1 if x < 21 else 2)
            for (x, y) in ((14, waist - 2), (15, waist - 1), (17, waist - 1), (18, waist - 2), (15, waist), (17, waist), (14, waist + 1), (18, waist + 1)):
                cv.put(x, y, 'apron', 0)
            cv.put(16, waist - 1, 'apron', 2)
        if outfit == 'jacket':
            for x in range(10, 23):
                cv.put(x, top0, 'acc2', 1 if x < 21 else 2)
            for y in range(top0 + 1, top0 + 6):
                cv.put(17, y, 'acc2', 1); cv.put(18, y + 1, 'acc2', 2)
        if outfit == 'nun':
            for x in range(9, 24):
                if cv.part(x, waist - 1):
                    cv.put(x, waist - 1, 'top', 3)
        return

    # ---- エプロン（おかあさん・店員） ----
    if ch.get('apron_c'):
        if not side:
            for y in range(top0 + 1, waist + 4):
                a, b = (13, 19) if y < top0 + 4 else (11, 21)
                for x in range(a, b + 1):
                    if y > waist + 1 and x in (a, b) and y == waist + 3:
                        continue
                    t = 2 if x >= b - 1 else (0 if x == a else 1)
                    cv.put(x, y, 'apron', t)
            for y in (top0, top0 + 1):
                cv.put(13, y, 'apron', 1); cv.put(19, y, 'apron', 2)
            for x in range(11, 22):
                cv.put(x, top0 + 4, 'apron', 0 if x in (11, 12, 20, 21) else 1) if cv.part(x, top0 + 4) else None
            for x in range(14, 19):
                cv.put(x, top0 + 7, 'apron', 2)                        # ポケット
            cv.put(14, top0 + 6, 'apron', 2); cv.put(18, top0 + 6, 'apron', 2)
        else:
            for y in range(top0 + 2, waist + 4):
                for x in range(9, 13):
                    cv.put(x, y, 'apron', 0 if x == 9 else 1)
            for x in range(13, 21):
                if cv.part(x, waist - 1):
                    cv.put(x, waist - 1, 'apron', 2)

    # ---- シスター ----
    if outfit == 'nun':
        if not side:
            for x in range(11, 22):
                cv.put(x, top0, 'white', 1 if x < 20 else 2)
            for x in range(12, 21):
                cv.put(x, top0 + 1, 'white', 1 if x < 19 else 2)
            for x in range(14, 19):
                cv.put(x, top0 + 2, 'white', 2)
            for y in range(top0 + 3, top0 + 8):
                cv.put(16, y, 'acc', 0 if y < top0 + 5 else 1)
            cv.put(15, top0 + 4, 'acc', 1); cv.put(17, top0 + 4, 'acc', 2)
        else:
            for x in range(10, 15):
                cv.put(x, top0, 'white', 1)
            for x in range(10, 13):
                cv.put(x, top0 + 1, 'white', 2)
            cv.put(10, top0 + 3, 'acc', 0); cv.put(10, top0 + 4, 'acc', 1)
        for x in range(8, 25):
            if cv.part(x, waist - 1) in ('top', 'lower'):
                cv.put(x, waist - 1, 'top', 3)

    # ---- コックの 服 ----
    if outfit == 'chef':
        if not side:
            for x in range(13, 20):
                cv.put(x, top0, 'acc2', 1 if x < 18 else 2)
            cv.put(15, top0 + 1, 'acc2', 1); cv.put(16, top0 + 1, 'acc2', 2); cv.put(17, top0 + 1, 'acc2', 1)
            cv.put(16, top0 + 2, 'acc2', 2)
            for y in (top0 + 3, top0 + 5):
                cv.put(13, y, 'metal', 2); cv.put(19, y, 'metal', 2)
            for y in range(top0 + 2, waist - 1):
                cv.put(18, y, 'top', 2)
        else:
            for x in range(10, 15):
                cv.put(x, top0, 'acc2', 1)
            cv.put(10, top0 + 1, 'acc2', 2)
            cv.put(11, top0 + 3, 'metal', 2); cv.put(11, top0 + 5, 'metal', 2)
        for x in range(8, 25):
            if cv.part(x, waist - 1) == 'top':
                cv.put(x, waist - 1, 'top', 2)

    # ---- つりの ベスト ----
    if outfit == 'vest':
        if not side:
            for y in range(top0, waist):
                for x in list(range(8, 14)) + list(range(19, 25)):
                    if cv.part(x, y) == 'top':
                        cv.put(x, y, 'vest', 2 if x >= 23 else (0 if x == 8 else 1))
            for (x0, x1) in ((9, 12), (20, 23)):
                for x in range(x0, x1 + 1):
                    cv.put(x, top0 + 4, 'vest', 3); cv.put(x, top0 + 5, 'vest', 2)
                cv.put(x0, top0 + 2, 'vest', 3); cv.put(x1, top0 + 2, 'vest', 3)
            cv.put(13, top0, 'vest', 3); cv.put(19, top0, 'vest', 3)
        else:
            for y in range(top0, waist):
                for x in range(10, 23):
                    if cv.part(x, y) == 'top':
                        cv.put(x, y, 'vest', 2 if x >= 20 else 1)
            for x in range(12, 16):
                cv.put(x, top0 + 4, 'vest', 3)

    # ---- しまの シャツ ----
    if outfit == 'stripe':
        for y in (top0 + 1, top0 + 3, top0 + 5):
            for x in range(6, 27):
                if cv.part(x, y) == 'top' and cv.c[(x, y)][1] != 3:
                    cv.put(x, y, 'acc', 1 if x < 21 else 2)
        if not side:
            for x in range(13, 20):
                cv.put(x, top0, 'top', 3)

    # ---- カーディガン（おじいさん） ----
    if outfit == 'cardigan':
        if not side:
            for i in range(3):
                cv.put(14 + i, top0 + i, 'white', 1); cv.put(18 - i, top0 + i, 'white', 2)
            for y in range(top0 + 3, waist):
                cv.put(16, y, 'top', 3)
            for y in (top0 + 3, top0 + 5):
                cv.put(17, y, 'acc', 0)
            for (x0, y0) in ((10, top0 + 5), (20, top0 + 5)):
                for x in range(x0, x0 + 3):
                    cv.put(x, y0, 'top', 3)
        else:
            cv.put(10, top0, 'white', 1); cv.put(11, top0, 'white', 1)
            for y in range(top0 + 1, waist):
                cv.put(10, y, 'top', 3)

    # ---- ジャケットと マフラー（ハヤテ） ----
    if outfit == 'jacket':
        if not side:
            for y in range(top0 + 2, waist):
                cv.put(15, y, 'white', 1); cv.put(16, y, 'white', 1); cv.put(17, y, 'white', 2)
            for y in range(top0 + 2, waist):
                cv.put(14, y, 'top', 3); cv.put(18, y, 'top', 3)
            for x in range(10, 23):
                cv.put(x, top0, 'acc2', 0 if x < 14 else 2 if x > 20 else 1)
                cv.put(x, top0 + 1, 'acc2', 1 if x < 21 else 2)
            for y in range(top0 + 2, top0 + 7):
                cv.put(20, y, 'acc2', 1); cv.put(21, y, 'acc2', 2)
            cv.put(20, top0 + 7, 'acc2', 3); cv.put(21, top0 + 7, 'acc2', 3)
        else:
            for x in range(10, 17):
                cv.put(x, top0, 'acc2', 1); cv.put(x, top0 + 1, 'acc2', 2 if x > 14 else 1)
            sway = (0, 1, -1)[frame]
            for i, x in enumerate(range(17, 26)):
                y = top0 + (i // 3) + (sway if i > 4 else 0)
                cv.put(x, y, 'acc2', 1); cv.put(x, y + 1, 'acc2', 2)
            for y in range(top0 + 2, waist):
                cv.put(10, y, 'white', 1)

    # ---- 手に もつ もの ----
    if ch.get('basket'):
        bx = 23 if not side else 6
        for x in range(bx, bx + 5):
            cv.put(x, 25 + dy, 'wood', 0 if x == bx else 1)
            cv.put(x, 26 + dy, 'wood', 2 if (x + dy) % 2 else 1)
            cv.put(x, 27 + dy, 'wood', 2)
        for x in range(bx + 1, bx + 4):
            cv.put(x, 24 + dy, 'acc2', 1)                                   # 中の くだもの
        cv.put(bx, 22 + dy, 'wood', 1); cv.put(bx + 4, 22 + dy, 'wood', 1)
        for x in range(bx + 1, bx + 4):
            cv.put(x, 21 + dy, 'wood', 1)
        cv.put(bx, 23 + dy, 'wood', 1); cv.put(bx + 4, 23 + dy, 'wood', 1)
    if ch.get('cane'):
        x = 25 if not side else 7
        for y in range(25 + dy, 32):
            cv.put(x, y, 'wood', 2 if y > 28 else 1)
        cv.put(x - 1 if not side else x + 1, 25 + dy, 'wood', 1)
        cv.put(x - 2 if not side else x + 2, 25 + dy, 'wood', 2)


def after_head(cv, ch, view, dy):
    """頭の あとに かく もの（ぼうし・ひげ）"""
    side, back = view == 'side', view == 'back'
    hat = ch.get('hat')
    sh = 0 if not side else 1
    if hat == 'chef':
        for (x, y), (p, t) in list(cv.c.items()):
            if p == 'hair' and y - dy <= 8:
                cv.erase(x, y)
        for (cx, cy, rx, ry) in ((10.5, 4.2, 4.0, 2.9), (21.5, 4.2, 4.0, 2.9), (16, 3.6, 5.2, 2.9)):
            cv.ellipse(cx + sh, cy + dy, rx, ry, 'hat')
        for x in (13, 19):
            for y in (3, 4, 5):
                cv.put(x + sh, y + dy, 'hat', 2)
        for y in range(6, 9):
            for x in range(9 + sh, 24 + sh):
                cv.put(x, y + dy, 'hat', 2 if (x >= 22 + sh or y == 8) else (0 if x == 9 + sh else 1))

    if hat == 'bucket':
        for (x, y), (p, t) in list(cv.c.items()):
            if p == 'hair' and y - dy <= 8:
                cv.erase(x, y)
        for y in range(1, 8):
            w = 7 if y == 1 else 8
            for x in range(16 - w + sh, 17 + w + sh):
                cv.put(x, y + dy, 'hat', 2 if x >= 14 + w + sh else (0 if y <= 2 and x < 14 + sh else 1))
        for x in range(8 + sh, 25 + sh):
            cv.put(x, 6 + dy, 'hat', 3 if x % 3 else 2)
        for x in range(4 + sh, 29 + sh):
            cv.put(x, 8 + dy, 'hat', 1 if x < 25 else 2)
        for x in range(3 + sh, 30 + sh):
            cv.put(x, 9 + dy, 'hat', 2)
        if not back:
            cv.put(21 + sh, 4 + dy, 'acc', 0); cv.put(22 + sh, 4 + dy, 'acc', 1)       # つりばり の かざり
    if hat == 'sun':
        for (x, y), (p, t) in list(cv.c.items()):
            if p == 'hair' and y - dy <= 6:
                cv.erase(x, y)
        for y in range(1, 7):
            w = 6 if y == 1 else 7
            for x in range(16 - w + sh, 17 + w + sh):
                cv.put(x, y + dy, 'hat', 2 if x >= 14 + w + sh else (0 if y <= 3 and x < 15 + sh else 1))
        for x in range(9 + sh, 24 + sh):
            cv.put(x, 5 + dy, 'acc2', 1 if x < 22 + sh else 2)
        for x in range(2 + sh, 31 + sh):
            cv.put(x, 7 + dy, 'hat', 1 if x < 26 else 2)
            if 4 + sh <= x <= 28 + sh:
                cv.put(x, 8 + dy, 'hat', 2)
        if not back:
            cv.ellipse(10 + sh, 5 + dy, 1.6, 1.6, 'white')                         # はなの かざり
            cv.put(10 + sh, 5 + dy, 'acc', 0)
    if ch.get('veil'):
        for x in range(6, 28):
            if cv.part(x, 10 + dy) == 'hair':
                cv.put(x, 10 + dy, 'white', 1 if x < 24 else 2)
            if cv.part(x, 9 + dy) == 'hair':
                cv.put(x, 9 + dy, 'white', 0 if x < 24 else 2)
        if back:
            for x in range(6, 28):
                if cv.part(x, 9 + dy) == 'white':
                    cv.put(x, 9 + dy, 'hair', 1)
                if cv.part(x, 10 + dy) == 'white':
                    cv.put(x, 10 + dy, 'hair', 1)
    if back:
        return
    if ch.get('mustache'):
        if not side:
            for x in range(13, 20):
                cv.put(x, 17 + dy, 'hair', 2 if x in (13, 19) else 1)
            cv.put(12, 18 + dy, 'hair', 2); cv.put(20, 18 + dy, 'hair', 2)
            cv.put(16, 16 + dy, 'skin', 3)
        else:
            for x in range(7, 12):
                cv.put(x, 17 + dy, 'hair', 1)
            cv.put(11, 18 + dy, 'hair', 2)
    if ch.get('smile'):
        if not side:
            cv.put(15, 18 + dy, 'acc2', 2); cv.put(16, 18 + dy, 'acc2', 1); cv.put(17, 18 + dy, 'acc2', 2)


def head(cv, ch, view, dy):
    side, back = view == 'side', view == 'back'
    style = ch['hair']
    hmask = HEAD_SIDE if side else HEAD_BACK if back else HEAD_FRONT
    fmask = {} if back else (FACE_SIDE if side else FACE_FRONT)

    # 頭ぜんたいを かみで ぬって、かおの まどを はだに する
    for y, (a, b) in hmask.items():
        for x in range(a, b + 1):
            cv.put(x, y + dy, 'hair', 1)
    for y, (a, b) in fmask.items():
        for x in range(a, b + 1):
            cv.put(x, y + dy, 'skin', 1)
    if not back and not side:
        for y, segs in CHEEK_FRONT.items():
            for (a, b) in segs:
                for x in range(a, b + 1):
                    cv.put(x, y + dy, 'skin', 2)
    if side:
        for y in range(13, 17):                                   # 耳
            for x in range(18, 22):
                cv.put(x, y + dy, 'skin', 2 if x in (18, 21) or y in (13, 16) else 1)
        cv.put(19, 14 + dy, 'skin', 3); cv.put(19, 15 + dy, 'skin', 3)

    # はだの かげ（前がみの 下・あご・右がわ）
    for (x, y), (part, tone) in list(cv.c.items()):
        if part == 'skin' and 11 + dy <= y <= 19 + dy and (x, y - 1) in cv.c and cv.c[(x, y - 1)][0] == 'hair' and y - dy <= 13:
            cv.c[(x, y)] = ('skin', 2)
    if not back:
        lo = (FACE_SIDE if side else FACE_FRONT)
        for y in (17, 18):
            a, b = lo[y]
            for x in range(a, b + 1):
                if (x, y + dy) in cv.c and cv.c[(x, y + dy)][0] == 'skin' and (x >= b - 1 or y == 18):
                    cv.c[(x, y + dy)] = ('skin', 2)
        a, b = lo[19]
        for x in range(a, b + 1):
            cv.put(x, 19 + dy, 'skin', 4)

    # ---- かみがたごとの 形 ----
    hair_cells = lambda: [(x, y) for (x, y), (p, t) in cv.c.items() if p == 'hair' and y <= 19 + dy]
    if style == 'bald_old':
        for (x, y) in hair_cells():
            keep = (y >= 10 + dy) and ((not side and (x <= 9 or x >= 23)) or (side and x >= 20) or back)
            if back:
                keep = y >= 9 + dy
            if not keep:
                cv.put(x, y, 'skin', 1)
        for (x, y), (p, t) in list(cv.c.items()):
            if p == 'skin' and y <= 10 + dy:
                cv.c[(x, y)] = ('skin', 0 if (x - (13 if not side else 12)) ** 2 + (y - 4 - dy) ** 2 < 6 else (2 if x >= (24 if not side else 23) else 1))
        if not back and ch.get('beard', True):
            bx = 16 if not side else 11
            for y in range(15, 22):
                w = 4 if y < 19 else (3 if y < 20 else 2 if y < 21 else 1)
                if side:
                    w = min(w, 3)
                for x in range(bx - w, bx + w + 1):
                    cv.put(x, y + dy, 'hair', 2 if x >= bx + w - 1 else 1 if (x + y) % 3 else 0)
            for x in ((11, 12, 13, 19, 20, 21) if not side else (9, 10, 11)):
                cv.put(x, 12 + dy, 'hair', 1)
            cv.put(bx - 1 if not side else 9, 16 + dy, 'skin', 3); cv.put(bx if not side else 10, 16 + dy, 'skin', 3)
        elif not back:
            for x in ((11, 12, 13, 19, 20, 21) if not side else (9, 10, 11)):
                cv.put(x, 12 + dy, 'hair', 1)                                 # まゆげ（白）
    elif style == 'helmet':
        for (x, y) in hair_cells():
            if y <= 11 + dy or (not side and (x <= 9 or x >= 23)) or (side and x >= 20) or back:
                cv.put(x, y, 'metal', 0 if (y <= 4 + dy and x < 16) else 2 if (x >= (24 if not side else 23) or y == 11 + dy) else 1)
            else:
                cv.put(x, y, 'skin', 2)
        for x in range(5, 28):
            if cv.part(x, 11 + dy) == 'metal':
                cv.put(x, 11 + dy, 'acc', 1 if x < 24 else 2)
        cv.put(16 if not side else 12, 6 + dy, 'acc', 0)
        for (x, y) in ((15, -1), (16, -1), (17, 0), (14, 0), (15, 0), (16, 0)):
            cv.put(x + (2 if side else 0), y + 1 + dy, 'acc2', 1)
        for x in range(12, 21):
            cv.put(x + (3 if side else 0), 0 + dy, 'acc2', 2 if x > 18 else 1) if x % 2 == 0 else None
    else:
        if style in ('bob', 'long', 'bun', 'bun_tight', 'pigtails') and not back:
            # 横の かみを のばす
            reach = {'bob': 17, 'long': 20, 'bun': 15, 'bun_tight': 14, 'pigtails': 15}[style]
            for y in range(12, reach + 1):
                for x in ((6, 7, 8, 9, 23, 24, 25, 26) if not side else (20, 21, 22, 23, 24)):
                    if (x, y + dy) in cv.c or style in ('bob', 'long'):
                        if side and x < 22 and style not in ('bob', 'long'):
                            continue
                        cv.put(x, y + dy, 'hair', 2 if x in (9, 26, 24) else 1)
        # 前がみの ギザギザ（オタクと 同じ くらいの 長さ）
        if not back and not ch.get('veil'):
            tips = [10, 11, 10, 12, 11, 10, 12, 11, 10, 11, 12, 10, 11]
            xs = range(10, 23) if not side else range(8, 16)
            for i, x in enumerate(xs):
                for y in range(10, tips[i % len(tips)] + 1):
                    if (x, y + dy) in cv.c:
                        cv.put(x, y + dy, 'hair', 2 if y == tips[i % len(tips)] else 1)
        if style == 'messy':
            # 耳の 上の ぼさぼさ と、てっぺんの はねた 毛
            for (cx, cy, rx, ry) in ((4.8, 12.5, 1.9, 2.6), (27.2, 12.5, 1.9, 2.6)):
                if side and cx < 12:
                    continue
                cv.ellipse(cx, cy + dy, rx, ry, 'hair')
            for (x, y) in ((12, 0), (13, 1), (16, 0), (17, 0), (20, 1), (21, 0), (8, 3), (24, 3)):
                if side and x < 12:
                    continue
                cv.put(x, y + dy, 'hair', 1)
        if style == 'tousled':
            # はかせ：ふんわり はねた みじかい かみ（立ち絵と おなじ）
            pts = [(11, 0), (12, 0), (15, 0), (16, 0), (20, 0), (21, 1), (8, 2), (7, 3), (25, 3), (24, 2),
                   (27, 7), (28, 8), (4, 8), (5, 7)]
            for (x, y) in pts:
                if side and x < 8:
                    continue
                cv.put(x, y + dy, 'hair', 1)
            if not back:
                # 横の もみあげ
                for y in range(12, 16):
                    for x in ((6, 7, 25, 26) if not side else ()):
                        cv.put(x, y + dy, 'hair', 2 if x in (7, 26, 21) else 1)
                # ながめの 前がみ（ななめに 流す）
                for (x, y) in ((13, 12), (14, 12), (14, 13), (18, 12), (19, 12)) if not side else ((8, 12), (9, 12), (12, 12)):
                    cv.put(x, y + dy, 'hair', 2)
            else:
                for y in range(17, 20):
                    for x in range(12, 21):
                        cv.put(x, y + dy, 'hair', 2 if y == 19 else 1)
                for x in (12, 15, 18):
                    cv.put(x, 20 + dy, 'hair', 2)
        if style == 'spiky':
            for (cx, top) in ((7, 2), (11, -1), (16, -2), (21, -1), (25, 2), (28, 6)) if not side else ((12, -1), (17, -2), (22, 0), (26, 3), (29, 8)):
                for y in range(max(0, top), 6):
                    w = (y - top) // 2
                    for x in range(cx - w, cx + w + 1):
                        cv.put(x, y + dy, 'hair', 0 if (x < cx and y < 4) else 1)
            if not side:
                for (x, y) in ((4, 9), (4, 10), (5, 8), (28, 9), (28, 10), (27, 8)):
                    cv.put(x, y + dy, 'hair', 1)
            if back:
                for y in range(17, 21):
                    for x in range(11 + (y - 17), 22 - (y - 17)):
                        cv.put(x, y + dy, 'hair', 1 if (x + y) % 3 else 2)
        if style == 'pony':
            if back:
                for y in range(6, 24):
                    w = 2 if y < 10 else 3 if y < 19 else 2 if y < 22 else 1
                    for x in range(16 - w, 17 + w):
                        cv.put(x, y + dy, 'hair', 2 if x >= 16 + w - 1 else (0 if x == 16 - w else 1))
                for x in range(14, 19):
                    cv.put(x, 7 + dy, 'acc2', 1 if x < 18 else 2)
            elif side:
                for y in range(5, 21):
                    w = 1 if y < 8 or y > 17 else 2
                    for x in range(27, 28 + w):
                        if (x, y + dy) not in cv.c:
                            cv.put(x, y + dy, 'hair', 2 if x == 27 + w else 1)
                cv.put(26, 6 + dy, 'acc2', 1); cv.put(26, 7 + dy, 'acc2', 2)
                for y in range(6, 20):
                    for x in (27, 28):
                        if cv.part(x, y + dy) is None:
                            cv.put(x, y + dy, 'hair', 1)
            else:
                for y in range(4, 10):
                    for x in (27, 28):
                        if (x, y + dy) not in cv.c:
                            cv.put(x, y + dy, 'hair', 2)
                for y in range(10, 17):
                    if (28, y + dy) not in cv.c:
                        cv.put(28, y + dy, 'hair', 2)
                cv.put(26, 4 + dy, 'acc2', 1); cv.put(27, 3 + dy, 'acc2', 1)
        if style == 'short' and not back:
            for x in (9, 14, 19, 24):
                cv.put(x, 1 + dy, 'hair', 1) if (x, 2 + dy) in cv.c else None
        if style in ('bun', 'bun_tight'):
            bx = 16 if not side else 22
            by = 2 if not side else 4
            r = 3.6 if style == 'bun' else 3.0
            cv.ellipse(bx, by + dy, r, r * 0.9, 'hair')
            if ch.get('hairpin'):
                for i in range(4):
                    cv.put(bx + 1 + i, by - 2 + i + dy, 'acc', 0 if i == 0 else 1)
        if style == 'pigtails':
            for cx in ((6, 26) if not side else (23,)):
                for (x, y) in ((cx - 1, 10), (cx, 10), (cx + 1, 10), (cx, 11)):
                    cv.put(x, y + dy, 'acc2', 0 if x < cx else 1)
        # かみの つや（上の アーチ）と かげ（右がわ）
        for (x, y), (p, t) in list(cv.c.items()):
            if p != 'hair' or y > 19 + dy:
                continue
            yy = y - dy
            if 3 <= yy <= 4 and abs(x - (14 if not side else 13)) <= 4 - (yy - 3) * 2 and t == 1:
                cv.c[(x, y)] = ('hair', 0)
            elif t == 1 and ((not side and x >= 24) or (side and x >= 25) or (back and yy >= 14)):
                cv.c[(x, y)] = ('hair', 2)
            elif t == 1 and yy in (8, 9) and x % 4 == 1:
                cv.c[(x, y)] = ('hair', 2)

    if ch.get('cap'):
        for (x, y), (p, t) in list(cv.c.items()):
            if p == 'hair' and y - dy <= 8:
                cv.c[(x, y)] = ('acc2', 0 if (y - dy <= 4 and x < 15) else 2 if x >= 24 else 1)
        if not back:
            xs = range(8, 25) if not side else range(3, 15)
            for x in xs:
                cv.put(x, 9 + dy, 'acc2', 2); cv.put(x, 10 + dy, 'acc2', 3)
            if not side:
                cv.ellipse(16, 5.5 + dy, 2.2, 2, 'white')
    if ch.get('headband'):
        for x in range(8, 25) if not side else range(10, 21):
            if (x, 7 + dy) in cv.c:
                cv.put(x, 7 + dy, 'white', 1 if x < 22 else 2)
                if x % 2 == 0:
                    cv.put(x, 6 + dy, 'white', 0)
    if ch.get('crown'):
        cx = 16 if not side else 18
        for x in range(cx - 4, cx + 5):
            cv.put(x, 1 + dy, 'acc', 1 if x < cx + 3 else 2)
            cv.put(x, 2 + dy, 'acc', 2)
        for x in (cx - 4, cx, cx + 4):
            cv.put(x, 0 + dy, 'acc', 0)
        cv.put(cx, 1 + dy, 'acc2', 0)

    # ---- かお ----
    if back or style == 'helmet_only':
        return
    eyes = (11, 20) if not side else (10,)
    big = ch.get('female') or ch.get('child')
    for ex in eyes:
        top = 13 + dy
        h = 4 if big else 3
        for y in range(top, top + h):
            for x in (ex, ex + 1):
                cv.put(x, y, 'eye', 1 if y < top + h - 1 else 2)
        cv.put(ex, top, 'eye', 0)                                     # 目の ひかり
        if big:
            cv.put(ex - 1, top, 'eye', 4); cv.put(ex + 2, top, 'eye', 4)   # まつげ
        if ch.get('glasses'):
            g = 'acc2' if ch.get('glasses_red') else 'metal'
            for x in range(ex - 2, ex + 4):
                cv.put(x, top - 1, g, 3); cv.put(x, top + h, g, 3)
            for y in range(top - 1, top + h + 1):
                cv.put(ex - 2, y, g, 3); cv.put(ex + 3, y, g, 3)
            cv.put(ex + 2, top, 'white', 0)
        if ch.get('blush', True):
            bx = ex - 2 if (not side and ex < 16) else ex + 3
            if side:
                bx = ex + 3
            cv.put(bx, top + h, 'acc2', 0) if False else cv.put(bx, top + h, 'skin', 3)
    if ch.get('glasses') and not side:
        for x in range(14, 19):
            cv.put(x, 13 + dy, 'acc2' if ch.get('glasses_red') else 'metal', 3)
    mx = 16 if not side else 9
    if ch['hair'] != 'bald_old':
        cv.put(mx, 17 + dy, 'skin', 3)
        cv.put(mx - 1 if not side else mx + 1, 17 + dy, 'skin', 3)


def sheet(ch):
    out = Image.new('RGBA', (S * 3, S * 4), (0, 0, 0, 0))
    for row, d in enumerate(('back', 'front', 'side', 'right')):
        for f in range(3):
            im = draw(ch, 'side' if d == 'right' else d, f)
            if d == 'right':
                im = im.transpose(Image.FLIP_LEFT_RIGHT)
            out.paste(im, (f * S, row * S))
    return out


CHARS = {
    # はかせ：ノベルの 立ち絵（Data/Image/Character/hakase.png）に あわせる
    #   こげ茶の ふんわりした みじかい かみ・こんの タートルネック・ひざまでの 白衣・ネックストラップと 名札
    #   こい灰色の ズボン・白い スニーカー・ひだりうでに タブレット
    'hakase':   dict(hair='tousled', hair_c=(78, 56, 50), eye=(52, 56, 78), top_c=(244, 244, 248), outfit='labcoat_long',
                     inner=(44, 50, 78), accent=(64, 104, 196), lower='pants', lower_c=(74, 74, 84), shoe=(236, 236, 242), smile=True,
                     blush=False),
    'boy':      dict(child=True, hair='short', hair_c=(122, 78, 44), cap=True, accent2=(222, 58, 50), top_c=(70, 145, 225),
                     outfit='tshirt', accent=(250, 222, 88), lower='shorts', lower_c=(55, 66, 112), shoe=(230, 230, 236)),
    'girl':     dict(child=True, female=True, hair='pigtails', hair_c=(166, 94, 58), accent2=(246, 92, 146),
                     top_c=(250, 162, 200), outfit='girl', lower='dress_short', shoe=(205, 62, 92)),
    'lady':     dict(female=True, hair='bun', hair_c=(132, 76, 50), hairpin=True, top_c=(150, 86, 176), outfit='dress',
                     lower='long', lower_c=(150, 86, 176), shoe=(92, 46, 92), accent=(242, 202, 72)),
    'teacher':  dict(female=True, hair='bun_tight', hair_c=(66, 44, 40), glasses=True, glasses_red=True, accent2=(196, 56, 60),
                     top_c=(56, 66, 122), outfit='suit', lower='skirt', lower_c=(56, 66, 122), shoe=(46, 38, 46)),
    'moribito': dict(hair='bald_old', hair_c=(236, 236, 240), top_c=(244, 244, 238), outfit='kimono', lower='hakama',
                     lower_c=(194, 52, 62), accent2=(194, 52, 62), staff=True, shoe=(170, 130, 86), blush=False),
    'kazane':   dict(female=True, hair='long', hair_c=(66, 184, 146), top_c=(58, 104, 206), outfit='noble',
                     accent2=(92, 222, 166), cape=(236, 240, 252), lower='long', lower_c=(58, 104, 206), crown=True,
                     shoe=(48, 58, 124), eye=(34, 120, 100), accent=(246, 206, 76)),
    'maid':     dict(female=True, hair='bob', hair_c=(82, 52, 46), headband=True, top_c=(46, 46, 62), outfit='maid',
                     lower='long', lower_c=(46, 46, 62), shoe=(32, 32, 42), accent2=(198, 50, 62)),
    'guard':    dict(hair='helmet', top_c=(54, 94, 186), outfit='guard', lower='pants', lower_c=(236, 236, 242),
                     spear=True, shoe=(70, 52, 46), blush=False, accent=(240, 200, 72), accent2=(70, 120, 230)),
    # ---- 建物の 中の 人 ----
    'mom':      dict(female=True, hair='bob', hair_c=(150, 84, 52), top_c=(236, 120, 128), outfit='plain', apron_c=(250, 246, 236),
                     lower='long', lower_c=(120, 140, 196), shoe=(150, 96, 70), smile=True),
    'nun':      dict(female=True, hair='long', hair_c=(52, 50, 66), veil=True, top_c=(52, 50, 66), outfit='nun',
                     lower='long', lower_c=(52, 50, 66), shoe=(40, 36, 44), accent=(244, 204, 80)),
    'clerk':    dict(hair='short', hair_c=(70, 52, 46), cap=True, accent2=(64, 168, 96), top_c=(236, 236, 240), outfit='plain',
                     apron_c=(64, 168, 96), lower='pants', lower_c=(70, 74, 96), shoe=(70, 56, 50)),
    'elder':    dict(hair='bald_old', hair_c=(214, 214, 220), beard=False, mustache=True, top_c=(150, 108, 72), outfit='cardigan',
                     lower='pants', lower_c=(110, 104, 96), shoe=(90, 64, 50), cane=True, blush=False),
    'oneesan':  dict(female=True, hair='pony', hair_c=(176, 110, 60), accent2=(236, 84, 110), top_c=(130, 196, 236),
                     outfit='girl', lower='skirt', lower_c=(250, 250, 252), shoe=(236, 120, 140)),
    'shounen':  dict(child=True, hair='tousled', hair_c=(52, 44, 48), top_c=(232, 92, 70), outfit='stripe',
                     accent=(250, 250, 250), lower='shorts', lower_c=(80, 120, 72), shoe=(70, 100, 200)),
    'cook':     dict(hair='short', hair_c=(110, 70, 46), hat='chef', hat_c=(250, 250, 252), mustache=True, top_c=(248, 248, 250),
                     outfit='chef', accent2=(214, 56, 56), lower='pants', lower_c=(84, 84, 92), shoe=(50, 46, 50), blush=False),
    'grand_guard': dict(hair='helmet', top_c=(84, 52, 124), outfit='guard', lower='pants', lower_c=(48, 44, 60),
                     spear=True, shoe=(48, 40, 46), blush=False, accent=(240, 200, 72), accent2=(212, 56, 64),
                     metal=(150, 150, 168)),
    # ---- トレーナー ----
    'ken':      dict(child=True, hair='short', hair_c=(60, 44, 40), cap=True, accent2=(52, 98, 210), top_c=(250, 196, 60),
                     outfit='tshirt', accent=(250, 250, 250), lower='shorts', lower_c=(60, 120, 200), shoe=(220, 60, 56)),
    'mina':     dict(female=True, hair='long', hair_c=(140, 82, 50), hat='sun', hat_c=(236, 206, 132), accent2=(232, 96, 96),
                     top_c=(120, 196, 120), outfit='girl', lower='dress_short', shoe=(170, 110, 70), basket=True,
                     accent=(250, 220, 90)),
    'gorou':    dict(hair='short', hair_c=(64, 52, 46), hat='bucket', hat_c=(140, 150, 104), mustache=True, top_c=(84, 120, 176),
                     outfit='vest', vest_c=(176, 150, 100), lower='pants', lower_c=(80, 84, 70), shoe=(60, 62, 56), rod=True,
                     accent=(220, 70, 60), blush=False),
    # ---- 大宮殿の 守護者の四柱・統率者 ----
    'homura':   dict(female=True, hair='pony', hair_c=(212, 64, 44), eye=(170, 60, 30), top_c=(176, 40, 52), outfit='noble',
                     accent=(246, 196, 70), accent2=(250, 140, 50), lower='long', lower_c=(110, 30, 44), shoe=(70, 30, 30)),
    'minamo':   dict(female=True, hair='long', hair_c=(70, 136, 214), eye=(40, 90, 170), top_c=(60, 170, 190), outfit='dress',
                     accent=(236, 244, 250), lower='long', lower_c=(46, 120, 160), shoe=(40, 80, 120)),
    'hayate':   dict(hair='spiky', hair_c=(84, 176, 96), eye=(40, 120, 60), top_c=(48, 104, 70), outfit='jacket',
                     accent2=(246, 210, 72), lower='pants', lower_c=(230, 230, 220), shoe=(60, 80, 60), blush=False),
    'yumeno':   dict(female=True, hair='long', hair_c=(176, 138, 220), eye=(120, 70, 170), top_c=(110, 70, 160), outfit='noble',
                     accent=(250, 210, 230), accent2=(240, 120, 190), cape=(64, 46, 110), lower='long', lower_c=(80, 56, 130),
                     shoe=(50, 36, 80), crown=False),
    'grandmaster': dict(hair='short', hair_c=(216, 216, 226), mustache=True, eye=(60, 60, 90), top_c=(40, 50, 96), outfit='noble',
                     accent=(246, 204, 76), accent2=(190, 40, 52), cape=(176, 36, 50), lower='pants', lower_c=(36, 42, 80),
                     shoe=(30, 30, 40), blush=False),
}

# パレスの 主（Tools/make_palaces.py の MASTER_SPRITES）
sys_path = os.path.dirname(os.path.abspath(__file__))
import sys as _sys
if sys_path not in _sys.path:
    _sys.path.insert(0, sys_path)
from make_palaces import MASTER_SPRITES
CHARS.update(MASTER_SPRITES)

if __name__ == '__main__':
    os.makedirs('Data/Image/Character/Npc', exist_ok=True)
    for name, ch in CHARS.items():
        sheet(ch).save('Data/Image/Character/Npc/%s.png' % name)
    print('saved', len(CHARS))
