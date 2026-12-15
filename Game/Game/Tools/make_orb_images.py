# 宝珠（オーブ）の バトル演出の 画像と BallEffect.csv を 作る
#   python Tools/make_orb_images.py      （Game フォルダで 実行。make_region_maps.py の さいごにも 自動で 呼ばれる）
#
#   宝珠ごとに 4まい（Data/Image/Battle/Orb/<アイテムID>_*.png）
#     _ball.png      … とじた 宝珠（なげる・ゆれる・のこる とき）。金の おびが あるので まわると わかる
#     _open.png      … ひらいた 宝珠（モンスターを だす・すいこむ とき）
#     _open_fx.png   … ひらいた ときの ひかり（128×128 を 4れつ×2だん の 8コマ。加算合成）
#     _catch_fx.png  … つかまえた ときの きらめき（おなじ 8コマ）
#   BallEffect.csv の id は 宝珠の アイテムID（Item.csv）。モンスターを だす ときは こはくの宝珠（12）を つかう
import math, os, sys
import cairocffi as cairo
from PIL import Image

OUT = 'Data/Image/Battle/Orb/'
CSV = 'Data/CSVData/BallEffect.csv'

# アイテムID: (名前, 宝珠の いろ, ひかりの いろ)
ORBS = {
    12: ('こはくの宝珠', (236, 150, 50), (255, 200, 110)),
    13: ('るりの宝珠', (50, 90, 215), (120, 180, 255)),
    30: ('つきあかりの宝珠', (205, 210, 240), (230, 235, 255)),
    14: ('こうぎょくの宝珠', (215, 35, 65), (255, 120, 140)),
    29: ('こくようの宝珠', (42, 30, 58), (190, 120, 255)),
    47: ('さんごの宝珠', (245, 120, 110), (255, 180, 170)),
    48: ('あさつゆの宝珠', (150, 220, 235), (210, 250, 255)),
    49: ('ときわの宝珠', (60, 145, 80), (150, 240, 170)),
    50: ('よいやみの宝珠', (74, 54, 126), (170, 140, 255)),
    51: ('ゆめみの宝珠', (225, 140, 215), (255, 190, 245)),
    52: ('なじみの宝珠', (185, 112, 62), (255, 200, 140)),
    53: ('ひなたの宝珠', (245, 212, 90), (255, 245, 170)),
    54: ('なかよしの宝珠', (240, 130, 160), (255, 190, 210)),
    55: ('いやしの宝珠', (140, 225, 175), (200, 255, 220)),
    56: ('いげんの宝珠', (150, 32, 52), (255, 120, 110)),
    57: ('しおさいの宝珠', (34, 120, 180), (130, 210, 255)),
}
GOLD = (0.86, 0.71, 0.30)
FRAME, COLS, FRAMES = 128, 4, 8


def rgb(c, k=1.0):
    return tuple(max(0.0, min(1.0, v / 255.0 * k)) for v in c)


def surface(w, h):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
    return s, cairo.Context(s)


def to_pil(s, premultiplied=False):
    """cairo（BGRA・乗算ずみ）→ PIL RGBA。premultiplied=True なら 色を アルファで かけた まま のこす（加算合成むけ）"""
    w, h = s.get_width(), s.get_height()
    buf = bytes(s.get_data())
    im = Image.frombuffer('RGBA', (w, h), buf, 'raw', 'BGRA', s.get_stride(), 1).copy()
    if not premultiplied:
        px = im.load()
        for y in range(h):
            for x in range(w):
                r, g, b, a = px[x, y]
                if 0 < a < 255:
                    px[x, y] = (min(255, r * 255 // a), min(255, g * 255 // a), min(255, b * 255 // a), a)
    return im


def sphere(cr, cx, cy, r, col, top_only=None):
    """光る 玉。top_only=True なら 上はんぶん、False なら 下はんぶん"""
    cr.save()
    if top_only is not None:
        cr.rectangle(cx - r - 2, cy - r - 2 if top_only else cy, 2 * r + 4, r + 2)
        cr.clip()
    g = cairo.RadialGradient(cx - r * 0.35, cy - r * 0.4, r * 0.1, cx, cy, r)
    g.add_color_stop_rgb(0.0, *rgb(col, 1.45))
    g.add_color_stop_rgb(0.55, *rgb(col, 1.0))
    g.add_color_stop_rgb(1.0, *rgb(col, 0.55))
    cr.arc(cx, cy, r, 0, 2 * math.pi)
    cr.set_source(g)
    cr.fill_preserve()
    cr.set_source_rgb(*rgb(col, 0.32))
    cr.set_line_width(max(1.5, r * 0.07))
    cr.stroke()
    # なかの ひかり（宝石っぽく）
    g2 = cairo.RadialGradient(cx + r * 0.2, cy + r * 0.25, 0, cx + r * 0.2, cy + r * 0.25, r * 0.6)
    g2.add_color_stop_rgba(0, 1, 1, 1, 0.35)
    g2.add_color_stop_rgba(1, 1, 1, 1, 0)
    cr.arc(cx, cy, r * 0.95, 0, 2 * math.pi)
    cr.set_source(g2)
    cr.fill()
    cr.restore()


def gold_band(cr, cx, cy, r):
    """まんなかの 金の おびと とめがね（まわると わかる しるし）"""
    cr.save()
    cr.arc(cx, cy, r, 0, 2 * math.pi)
    cr.clip()
    cr.rectangle(cx - r, cy - r * 0.13, 2 * r, r * 0.26)
    g = cairo.LinearGradient(0, cy - r * 0.13, 0, cy + r * 0.13)
    g.add_color_stop_rgb(0, 1.0, 0.92, 0.6)
    g.add_color_stop_rgb(1, *GOLD)
    cr.set_source(g)
    cr.fill()
    cr.restore()
    cr.arc(cx, cy, r * 0.22, 0, 2 * math.pi)
    cr.set_source_rgb(*GOLD)
    cr.fill_preserve()
    cr.set_source_rgb(0.45, 0.32, 0.1)
    cr.set_line_width(max(1, r * 0.05))
    cr.stroke()
    cr.arc(cx, cy, r * 0.11, 0, 2 * math.pi)
    cr.set_source_rgb(1, 1, 0.95)
    cr.fill()


def highlight(cr, cx, cy, r):
    cr.save()
    cr.translate(cx - r * 0.38, cy - r * 0.42)
    cr.scale(r * 0.28, r * 0.18)
    cr.arc(0, 0, 1, 0, 2 * math.pi)
    cr.restore()
    cr.set_source_rgba(1, 1, 1, 0.85)
    cr.fill()


def draw_ball(col):
    s, cr = surface(64, 64)
    sphere(cr, 32, 32, 27, col)
    gold_band(cr, 32, 32, 27)
    highlight(cr, 32, 32, 27)
    return to_pil(s)


def draw_open(col, glow):
    s, cr = surface(64, 64)
    # なかから あふれる ひかり
    g = cairo.RadialGradient(32, 34, 0, 32, 34, 31)
    g.add_color_stop_rgba(0, 1, 1, 1, 1.0)
    g.add_color_stop_rgba(0.3, *rgb(glow, 1.2), 0.85)
    g.add_color_stop_rgba(1, *rgb(glow), 0)
    cr.arc(32, 34, 31, 0, 2 * math.pi)
    cr.set_source(g)
    cr.fill()
    # したの はんきゅう
    sphere(cr, 30, 42, 20, col, top_only=False)
    cr.save()
    cr.translate(30, 42)
    cr.scale(20, 5)
    cr.arc(0, 0, 1, 0, 2 * math.pi)
    cr.restore()
    cr.set_source_rgba(1, 1, 0.92, 0.95)                         # ひかる きりくち
    cr.fill()
    # うえの はんきゅう（うしろの ちょうつがいで ぱかっと ひらく）
    cr.save()
    cr.translate(50, 34)
    cr.rotate(-1.05)
    cr.scale(0.85, 0.85)
    cr.translate(-53, -40)
    sphere(cr, 32, 40, 21, col, top_only=True)
    cr.rectangle(11, 37, 42, 3)
    cr.set_source_rgb(*GOLD)
    cr.fill()
    cr.restore()
    return to_pil(s)


def star(cr, x, y, r, rot=0.0):
    cr.move_to(x + r * math.cos(rot), y + r * math.sin(rot))
    for k in range(1, 8):
        a = rot + k * math.pi / 4
        rr = r if k % 2 == 0 else r * 0.28
        cr.line_to(x + rr * math.cos(a), y + rr * math.sin(a))
    cr.close_path()


def draw_sheet(fn):
    rows = (FRAMES + COLS - 1) // COLS
    sheet = Image.new('RGBA', (FRAME * COLS, FRAME * rows), (0, 0, 0, 0))
    for f in range(FRAMES):
        s, cr = surface(FRAME, FRAME)
        fn(cr, f / (FRAMES - 1))
        sheet.paste(to_pil(s, premultiplied=True), ((f % COLS) * FRAME, (f // COLS) * FRAME))
    return sheet


def open_fx(glow):
    def fn(cr, t):
        c = FRAME / 2
        fade = 1.0 - t
        # まんなかの ひかり
        fade = 1.0 - t * t                       # さいごの ほうで いっきに きえる
        g = cairo.RadialGradient(c, c, 0, c, c, 20 + 40 * t)
        g.add_color_stop_rgba(0, 1, 1, 1, 1.0 * fade)
        g.add_color_stop_rgba(0.5, *rgb(glow, 1.2), 0.85 * fade)
        g.add_color_stop_rgba(1, *rgb(glow), 0)
        cr.arc(c, c, 20 + 40 * t, 0, 2 * math.pi)
        cr.set_source(g)
        cr.fill()
        # ひろがる わ
        cr.arc(c, c, 10 + 50 * t, 0, 2 * math.pi)
        cr.set_source_rgba(*rgb(glow, 1.2), 0.9 * fade)
        cr.set_line_width(6 * fade + 1)
        cr.stroke()
        # ひかりの すじ
        for k in range(10):
            a = k * 2 * math.pi / 10 + 0.2
            r0, r1 = 14 + 30 * t, 26 + 36 * t
            cr.move_to(c + r0 * math.cos(a), c + r0 * math.sin(a))
            cr.line_to(c + r1 * math.cos(a), c + r1 * math.sin(a))
        cr.set_source_rgba(1, 1, 1, 0.8 * fade)
        cr.set_line_width(3)
        cr.set_line_cap(cairo.LINE_CAP_ROUND)
        cr.stroke()
        # きらきら
        for k in range(6):
            a = k * 2 * math.pi / 6 + t * 1.5
            star(cr, c + (20 + 38 * t) * math.cos(a), c + (20 + 38 * t) * math.sin(a), 7 * fade + 2, t)
            cr.set_source_rgba(*rgb(glow, 1.3), fade)
            cr.fill()
    return draw_sheet(fn)


def catch_fx(glow):
    def fn(cr, t):
        c = FRAME / 2
        pop = math.sin(min(1.0, t * 1.6) * math.pi / 2)
        fade = 1.0 if t < 0.5 else 1.0 - (t - 0.5) / 0.5
        cr.arc(c, c, 16 + 44 * pop, 0, 2 * math.pi)
        cr.set_source_rgba(1.0, 0.88, 0.45, 0.85 * fade)
        cr.set_line_width(4)
        cr.stroke()
        for k in range(8):
            a = k * math.pi / 4 + 0.4
            d = 12 + 46 * pop
            star(cr, c + d * math.cos(a), c + d * math.sin(a), (14 if k % 2 == 0 else 10) * fade + 2, t * 2)
            cr.set_source_rgba(*(rgb(glow, 1.3) if k % 2 else (1.0, 0.92, 0.55)), fade)
            cr.fill()
        star(cr, c, c, 22 * (1 - t) + 2, 0.0)
        cr.set_source_rgba(1, 1, 1, 0.9 * (1 - t))
        cr.fill()
    return draw_sheet(fn)


def main():
    os.makedirs(OUT, exist_ok=True)
    rows = ['#id,name,ballimage,openimage,ballsize,bounces,effectimage,columns,framecount,framew,frameh,frametime,scalepercent,'
            'additive,glowr,glowg,glowb,catchimage,catchcolumns,catchframecount,catchframew,catchframeh,catchframetime,catchscalepercent',
            '# 宝珠の 演出（Tools/make_orb_images.py が 作る）。id は 宝珠の アイテムID（Item.csv）',
            '# モンスターを だす ときは こはくの宝珠（12）。画像を かえる ときは Data/Image/Battle/Orb/ の PNG を さしかえても よい']
    for iid, (name, col, glow) in ORBS.items():
        base = OUT + '%d' % iid
        draw_ball(col).save(base + '_ball.png')
        draw_open(col, glow).save(base + '_open.png')
        open_fx(glow).save(base + '_open_fx.png')
        catch_fx(glow).save(base + '_catch_fx.png')
        rows.append('%d,%s,%s_ball.png,%s_open.png,28,2,%s_open_fx.png,%d,%d,%d,%d,3,100,1,%d,%d,%d,%s_catch_fx.png,%d,%d,%d,%d,3,100'
                    % (iid, name, base, base, base, COLS, FRAMES, FRAME, FRAME, glow[0], glow[1], glow[2],
                       base, COLS, FRAMES, FRAME, FRAME))
    with open(CSV, 'wb') as f:
        f.write(('\r\n'.join(rows) + '\r\n').encode('cp932'))
    return rows


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    print(len(main()) - 3, 'orbs')
