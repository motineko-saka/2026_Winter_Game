# -*- coding: utf-8 -*-
"""
技エフェクト（Data/Image/Effect/fx_*.png）を まとめて 作る。

  python Tools/make_move_effects.py          （Game/Game フォルダで 実行）

・1コマ 240x240、横に ならべた シート（MoveAnim.csv の 1コマ幅・高さ・コマ数 と おなじ）
・向きの ある エフェクト（とんでくる たま・ビーム など）は 2まい 作る
    *_a.png … 自分が つかう とき（左下から 右上の 相手へ）
    *_b.png … 相手が つかう とき（右上から 左下の 自分へ。_a を 180度 まわしたもの）
・作った エフェクトの 一覧は EFFECTS（下の ほう）。ID と CSV の 行は MoveAnim.csv に 書く
  （--csv を つけると、MoveAnim.csv に 足す 行を 画面に 出す）

ひつようなもの：Pillow と numpy（pip install pillow numpy）
"""
import math
import os
import random
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageChops

OUT_DIR = os.path.join('Data', 'Image', 'Effect')
FRAME = 240          # 1コマの 大きさ（ゲームで 使う 大きさ）
SS = 2               # なめらかに するため 2倍で 描いて ちぢめる
S = FRAME * SS       # 描く ときの 大きさ
C = S // 2           # まんなか

# ---------------------------------------------------------------------------
# いろ
# ---------------------------------------------------------------------------
PAL = {
    'normal':  [(255, 255, 255), (255, 240, 170), (255, 200, 90)],
    'fire':    [(255, 250, 200), (255, 170, 40), (230, 60, 20)],
    'blue':    [(240, 255, 255), (120, 210, 255), (40, 110, 230)],
    'wind':    [(250, 255, 250), (170, 255, 200), (70, 200, 140)],
    'jewel':   [(255, 255, 255), (255, 150, 230), (120, 230, 255)],
    'machine': [(240, 255, 255), (140, 220, 255), (120, 130, 150)],
    'spirit':  [(230, 255, 255), (130, 230, 255), (150, 90, 230)],
    'light':   [(255, 255, 255), (255, 245, 170), (255, 210, 80)],
    'dark':    [(220, 160, 255), (120, 40, 170), (30, 0, 50)],
    'dragon':  [(255, 220, 255), (190, 100, 255), (90, 30, 200)],
    'sound':   [(255, 255, 255), (255, 200, 120), (255, 120, 170)],
    'illusion':[(255, 240, 255), (255, 150, 220), (160, 120, 255)],
    'karma':   [(255, 220, 200), (230, 40, 60), (90, 0, 20)],
    'ice':     [(255, 255, 255), (190, 245, 255), (110, 190, 255)],
    'poison':  [(240, 200, 255), (180, 80, 220), (90, 200, 60)],
    'earth':   [(240, 220, 170), (180, 130, 70), (110, 70, 35)],
    'fight':   [(255, 255, 230), (255, 180, 80), (220, 80, 40)],
    'god':     [(255, 255, 255), (255, 235, 150), (180, 220, 255)],
    'heal':    [(255, 255, 255), (170, 255, 170), (80, 220, 120)],
    'atk':     [(255, 230, 210), (255, 110, 80), (220, 40, 40)],
    'def':     [(230, 240, 255), (110, 160, 255), (50, 80, 220)],
    'spd':     [(230, 255, 230), (120, 240, 140), (40, 180, 80)],
    'spatk':   [(250, 230, 255), (210, 120, 255), (140, 50, 220)],
    'spdef':   [(220, 255, 250), (100, 230, 220), (30, 160, 170)],
    'grass':   [(240, 255, 200), (130, 220, 80), (50, 140, 40)],
    'para':    [(255, 255, 230), (255, 240, 80), (240, 190, 20)],
    'hyper':   [(255, 255, 255), (255, 150, 60), (255, 60, 150)],
    'laser':   [(255, 255, 255), (120, 255, 255), (40, 140, 255)],
    'muddy':   [(235, 230, 200), (150, 140, 100), (90, 80, 60)],
}


def rgba(c, a):
    return (c[0], c[1], c[2], max(0, min(255, int(a))))


def mix(c1, c2, t):
    return tuple(int(c1[i] + (c2[i] - c1[i]) * t) for i in range(3))


def ease_out(t):
    return 1 - (1 - t) ** 2


def ease_in(t):
    return t * t


def fade(t, start=0.7):
    """t が start を こえたら だんだん 消える（1→0）"""
    if t <= start:
        return 1.0
    return max(0.0, 1.0 - (t - start) / (1.0 - start))


def appear(t, end=0.15):
    return min(1.0, t / end) if end > 0 else 1.0


# ---------------------------------------------------------------------------
# 描く 道具
# ---------------------------------------------------------------------------
def new():
    return Image.new('RGBA', (S, S), (0, 0, 0, 0))


class Pen:
    """半透明の 図形を きれいに かさねる ペン
    （ImageDraw の 'RGBA' は とうめいな 下地に かくと 色が 黒っぽく にごるので、
      図形ごとに べつの まくに かいてから alpha_composite で かさねる）"""

    def __init__(self, img):
        self.img = img

    def _do(self, name, *args, **kw):
        layer = Image.new('RGBA', self.img.size, (0, 0, 0, 0))
        getattr(ImageDraw.Draw(layer), name)(*args, **kw)
        self.img.alpha_composite(layer)

    def ellipse(self, *a, **k): self._do('ellipse', *a, **k)
    def polygon(self, *a, **k): self._do('polygon', *a, **k)
    def line(self, *a, **k): self._do('line', *a, **k)
    def rectangle(self, *a, **k): self._do('rectangle', *a, **k)
    def rounded_rectangle(self, *a, **k): self._do('rounded_rectangle', *a, **k)
    def arc(self, *a, **k): self._do('arc', *a, **k)


def blur_rgba(img, radius):
    """ふちが 黒く ならない ぼかし（色に とうめい度を かけてから ぼかす）"""
    arr = np.asarray(img).astype(np.float32)
    alpha = arr[:, :, 3:4] / 255.0
    pre = np.concatenate([arr[:, :, :3] * alpha, alpha * 255.0], axis=2)
    chans = [Image.fromarray(np.clip(pre[:, :, i], 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(radius)) for i in range(4)]
    out = np.stack([np.asarray(c).astype(np.float32) for c in chans], axis=2)
    a = out[:, :, 3:4] / 255.0
    rgb = np.where(a > 0.001, out[:, :, :3] / np.maximum(a, 0.001), 0)
    return np.concatenate([np.clip(rgb, 0, 255), out[:, :, 3:4]], axis=2)


def glow(img, radius=14, power=1.6):
    """ぼかした ひかりを うしろに かさねる"""
    arr = blur_rgba(img, radius * SS / 2)
    arr[:, :, 3] = np.clip(arr[:, :, 3] * power, 0, 255)
    blur = Image.fromarray(arr.astype(np.uint8), 'RGBA')
    out = Image.new('RGBA', img.size, (0, 0, 0, 0))
    out.alpha_composite(blur)
    out.alpha_composite(img)
    return out


def disc(d, x, y, r, col):
    if r <= 0:
        return
    d.ellipse((x - r, y - r, x + r, y + r), fill=col)


def soft_disc(img, x, y, r, c, a):
    """まんなかが あかるい ぼんやりした 円"""
    if r <= 0 or a <= 0:
        return
    # ぼかした 円を 1まい かさねる
    size = int(r * 2 + 8)
    layer = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    ImageDraw.Draw(layer).ellipse((size / 2 - r * 0.55, size / 2 - r * 0.55, size / 2 + r * 0.55, size / 2 + r * 0.55), fill=rgba(c, a))
    layer = Image.fromarray(blur_rgba(layer, r * 0.3).astype(np.uint8), 'RGBA')
    img.alpha_composite(layer, (int(x - size / 2), int(y - size / 2)))


def star(d, x, y, r, col, points=4, inner=0.25, rot=0.0):
    if r <= 0:
        return
    pts = []
    for i in range(points * 2):
        ang = rot + math.pi * i / points
        rr = r if i % 2 == 0 else r * inner
        pts.append((x + math.cos(ang) * rr, y + math.sin(ang) * rr))
    d.polygon(pts, fill=col)


def ring(d, x, y, r, col, w):
    if r <= 0:
        return
    d.ellipse((x - r, y - r, x + r, y + r), outline=col, width=max(1, int(w)))


def line(d, p1, p2, col, w):
    d.line([p1, p2], fill=col, width=max(1, int(w)))
    # まるい 先っぽ
    disc(d, p1[0], p1[1], w / 2, col)
    disc(d, p2[0], p2[1], w / 2, col)


def taper(d, p1, p2, col, w):
    """まんなかが ふとく、はしが ほそい 線（きりきず・ひかりの すじ）"""
    n = 10
    for i in range(n):
        t0 = i / n
        t1 = (i + 1) / n
        tm = (t0 + t1) / 2
        ww = w * math.sin(math.pi * tm)
        a = (p1[0] + (p2[0] - p1[0]) * t0, p1[1] + (p2[1] - p1[1]) * t0)
        b = (p1[0] + (p2[0] - p1[0]) * t1, p1[1] + (p2[1] - p1[1]) * t1)
        line(d, a, b, col, max(1, ww))


def sparkles(img, rnd, n, t, pal, spread=200, size=10):
    d = Pen(img)
    for _ in range(n):
        ang = rnd.uniform(0, math.pi * 2)
        dist = rnd.uniform(0.2, 1.0) * spread * ease_out(t)
        x = C + math.cos(ang) * dist
        y = C + math.sin(ang) * dist
        s = size * rnd.uniform(0.5, 1.2) * (1 - t * 0.6)
        star(d, x, y, s * SS, rgba(pal[0], 255 * fade(t, 0.5)), 4, 0.3, rnd.uniform(0, 1))


def frames_of(func, frame_count, seed=1, **kw):
    out = []
    for i in range(frame_count):
        t = i / (frame_count - 1) if frame_count > 1 else 1.0
        rnd = random.Random(seed)       # 毎コマ おなじ 乱数（つぶが ちらつかない）
        out.append(func(t, rnd, **kw))
    return out


# ---------------------------------------------------------------------------
# エフェクトの 形（t … 0→1 の すすみぐあい）
# ---------------------------------------------------------------------------
def fx_impact(t, rnd, pal='normal', rays=8, big=1.0):
    """あたった しゅんかんの はじける ひかり"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    k = ease_out(min(1, t * 1.6))
    a = 255 * fade(t, 0.45)
    # わっか
    ring(d, C, C, (40 + 150 * ease_out(t)) * big * SS, rgba(p[1], a * 0.8), (14 * (1 - t) + 2) * SS)
    # とげとげの 星
    star(d, C, C, (30 + 90 * k) * big * SS * (1 - 0.5 * t), rgba(p[0], a), rays, 0.28, 0.3)
    star(d, C, C, (20 + 60 * k) * big * SS * (1 - 0.5 * t), rgba(p[1], a), rays, 0.35, 0.3 + math.pi / rays)
    # とびちる つぶ
    for _ in range(14):
        ang = rnd.uniform(0, 2 * math.pi)
        dist = (30 + rnd.uniform(60, 170) * ease_out(t)) * big * SS
        x, y = C + math.cos(ang) * dist, C + math.sin(ang) * dist
        disc(d, x, y, rnd.uniform(3, 7) * SS * (1 - t), rgba(p[2], a))
    return glow(img, 12)


def fx_slash(t, rnd, pal='normal', count=3, claw=True, angle=-0.8):
    """つめ・やいばの きりきず（1本ずつ じゅんばんに）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    gap = 46 * SS
    for i in range(count):
        t0 = i * 0.12
        u = (t - t0) / 0.35
        if u <= 0:
            continue
        cut = ease_out(min(1, u))
        a = 255 * fade(t, 0.6)
        off = (i - (count - 1) / 2) * gap if claw else 0
        ca, sa = math.cos(angle), math.sin(angle)
        nx, ny = -sa, ca
        length = 330 * SS if claw else 400 * SS
        sx = C - ca * length / 2 + nx * off
        sy = C - sa * length / 2 + ny * off
        ex = sx + ca * length * cut
        ey = sy + sa * length * cut
        taper(d, (sx, sy), (ex, ey), rgba(p[1], a), (26 if claw else 40) * SS)
        taper(d, (sx, sy), (ex, ey), rgba(p[0], a), (10 if claw else 16) * SS)
    sparkles(img, rnd, 10, t, p, 170, 9)
    return glow(img, 10)


def fx_bite(t, rnd, pal='normal'):
    """上と 下の キバが かみあわさる"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    close = ease_in(min(1, t / 0.45))
    a = 255 * fade(t, 0.6)
    gap = (150 * (1 - close) + 8) * SS
    for side in (-1, 1):
        y0 = C + side * gap
        for i in range(5):
            x = C + (i - 2) * 52 * SS
            tip = y0 - side * 70 * SS
            d.polygon([(x - 24 * SS, y0), (x + 24 * SS, y0), (x, tip)], fill=rgba(p[0], a))
            d.polygon([(x - 24 * SS, y0), (x + 24 * SS, y0), (x, tip)], outline=rgba(p[2], a), width=3 * SS)
        d.line([(C - 150 * SS, y0 + side * 20 * SS), (C - 75 * SS, y0 + side * 4 * SS), (C, y0), (C + 75 * SS, y0 + side * 4 * SS), (C + 150 * SS, y0 + side * 20 * SS)],
               fill=rgba(p[2], a), width=8 * SS)
    if t > 0.42:
        img.alpha_composite(fx_impact((t - 0.42) / 0.58, rnd, pal, 8, 0.8))
    return glow(img, 8)


def fx_rush(t, rnd, pal='fight', hits=5, fist=True):
    """なんども なぐる・けりの ヒット"""
    p = PAL[pal]
    img = new()
    spots = [(rnd.uniform(-90, 90) * SS, rnd.uniform(-90, 90) * SS) for _ in range(hits)]
    for i, (ox, oy) in enumerate(spots):
        t0 = i / (hits + 1)
        u = (t - t0) / 0.4
        if 0 < u <= 1:
            sub = fx_impact(u, random.Random(i), pal, 8, 0.6)
            sub = ImageChops.offset(sub, int(ox), int(oy))
            img.alpha_composite(sub)
            if fist:
                d = Pen(img)
                a = 220 * (1 - u)
                for k in range(3):
                    off = (k - 1) * 16 * SS
                    line(d, (C + ox - 110 * SS * (1 - u) - 40 * SS, C + oy + off + 40 * SS), (C + ox - 20 * SS, C + oy + off + 8 * SS), rgba(p[0], a), 5 * SS)
    return img


def fx_projectile(t, rnd, pal='normal', size=1.0, tail=True, count=1, shape='orb'):
    """左下から とんできて まんなかで はじける（向きあり）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    fly = 0.5
    for k in range(count):
        t0 = k * 0.08
        u = (t - t0) / fly
        if u < 0:
            continue
        if u <= 1:
            uu = ease_in(u)
            jitter = (k - (count - 1) / 2) * 30 * SS
            sx, sy = 20 * SS + jitter, S - 20 * SS
            x = sx + (C - sx) * uu
            y = sy + (C + jitter * 0.3 - sy) * uu
            if tail:
                for j in range(8):
                    tt = max(0, uu - j * 0.05)
                    tx = sx + (C - sx) * tt
                    ty = sy + (C + jitter * 0.3 - sy) * tt
                    disc(d, tx, ty, (20 - j * 2) * size * SS, rgba(p[2], 160 - j * 18))
            if shape == 'shard':
                ang = math.atan2(C - sy, C - sx)
                L = 46 * size * SS
                Wd = 12 * size * SS
                ca, sa = math.cos(ang), math.sin(ang)
                pts = [(x + ca * L, y + sa * L), (x - sa * Wd, y + ca * Wd), (x - ca * L * 0.6, y - sa * L * 0.6), (x + sa * Wd, y - ca * Wd)]
                d.polygon(pts, fill=rgba(p[0], 255), outline=rgba(p[2], 255))
            else:
                soft_disc(img, x, y, 36 * size * SS, p[1], 255)
                disc(d, x, y, 14 * size * SS, rgba(p[0], 255))
    if t > fly:
        img.alpha_composite(fx_impact((t - fly) / (1 - fly), rnd, pal, 10, size))
    return glow(img, 12)


def fx_beam(t, rnd, pal='light', width=1.0):
    """左下から まっすぐ のびる ビーム（向きあり）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    grow = ease_out(min(1, t / 0.3))
    a = 255 * fade(t, 0.7)
    w = (60 * width) * SS * (0.6 + 0.4 * math.sin(t * 40)) * (1 if t < 0.7 else fade(t, 0.7))
    sx, sy = -20 * SS, S + 20 * SS
    ex = sx + (C + 40 * SS - sx) * grow
    ey = sy + (C - 40 * SS - sy) * grow
    line(d, (sx, sy), (ex, ey), rgba(p[2], a * 0.7), w * 1.6)
    line(d, (sx, sy), (ex, ey), rgba(p[1], a), w)
    line(d, (sx, sy), (ex, ey), rgba(p[0], a), w * 0.4)
    if grow >= 1:
        soft_disc(img, C + 40 * SS, C - 40 * SS, 80 * width * SS, p[1], a * 0.9)
        sparkles(img, rnd, 12, t, p, 160, 10)
    return glow(img, 16)


def fx_flame(t, rnd, pal='fire', height=1.0, n=26):
    """下から もえあがる ほのお"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    # もとの ほのお（下の ほうに おおきな かたまり）
    base_a = 200 * appear(t, 0.2) * fade(t, 0.75)
    soft_disc(img, C, C + 100 * SS, 150 * SS, p[2], base_a * 0.6)
    for i in range(n):
        ph = rnd.uniform(0, 1)
        life = (t * 1.4 + ph) % 1.0
        x = C + rnd.uniform(-110, 110) * SS * (1 - life * 0.5) + math.sin(life * 6 + i) * 10 * SS
        y = C + 120 * SS - life * 260 * SS * height
        w = (30 - 18 * life) * SS * rnd.uniform(0.7, 1.2)
        h = w * 2.2
        a = 255 * (1 - life * 0.8) * appear(t, 0.2) * fade(t, 0.75)
        # ほのおの した（したが まるく、うえが とがる）
        d.polygon([(x - w, y), (x - w * 0.6, y - h * 0.6), (x, y - h * 1.2), (x + w * 0.6, y - h * 0.6), (x + w, y), (x + w * 0.5, y + w * 0.7), (x - w * 0.5, y + w * 0.7)],
                  fill=rgba(mix(p[1], p[2], life), a))
        d.polygon([(x - w * 0.45, y), (x, y - h * 0.7), (x + w * 0.45, y), (x, y + w * 0.4)], fill=rgba(mix(p[0], p[1], life), a))
    return glow(img, 12)


def fx_bubbles(t, rnd, pal='blue', n=18, pop=True):
    """あわが あがって はじける"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    for i in range(n):
        t0 = rnd.uniform(0, 0.4)
        u = (t - t0) / 0.6
        x = C + rnd.uniform(-120, 120) * SS
        y0 = C + rnd.uniform(40, 130) * SS
        r = rnd.uniform(12, 30) * SS
        if u <= 0:
            continue
        if u < 0.85 or not pop:
            y = y0 - u * 160 * SS
            ring(d, x, y, r, rgba(p[1], 230), 4 * SS)
            disc(d, x - r * 0.35, y - r * 0.35, r * 0.25, rgba(p[0], 230))
        else:
            v = (u - 0.85) / 0.15
            y = y0 - 0.85 * 160 * SS
            for k in range(6):
                ang = k * math.pi / 3
                disc(d, x + math.cos(ang) * r * (1 + v), y + math.sin(ang) * r * (1 + v), 4 * SS, rgba(p[0], 255 * (1 - v)))
    return glow(img, 8)


def fx_splash(t, rnd, pal='blue'):
    """みずが はじけて しぶきが とぶ"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 255 * fade(t, 0.55)
    for i in range(30):
        ang = rnd.uniform(-math.pi, 0)        # 上むきに とぶ
        sp = rnd.uniform(120, 230) * SS
        x = C + math.cos(ang) * sp * t
        y = C + 40 * SS + math.sin(ang) * sp * t + 260 * SS * t * t
        r = rnd.uniform(6, 14) * SS * (1 - t * 0.5)
        d.ellipse((x - r * 0.7, y - r, x + r * 0.7, y + r), fill=rgba(p[rnd.randint(0, 1)], a))
    ring(d, C, C + 60 * SS, (40 + 150 * ease_out(t)) * SS, rgba(p[1], a * 0.8), 8 * SS)
    return glow(img, 8)


def fx_wave(t, rnd, pal='blue', height=1.0):
    """よこから おしよせる なみ（なみの 帯が まがりながら 通りすぎる）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 240 * appear(t, 0.1) * fade(t, 0.7)
    front = -S * 0.4 + S * 1.7 * ease_out(t)
    thick = 70 * SS * height
    for layer in range(3):
        top = []
        bottom = []
        base = C + 60 * SS - layer * 34 * SS * height
        for x in range(-20, S + 40, 12):
            dx = x - front
            hump = math.exp(-(dx / (120 * SS)) ** 2) * 150 * SS * height
            y = base - hump + math.sin(x / 28 + t * 12 + layer) * 8 * SS
            top.append((x, y))
            bottom.append((x, y + thick * (0.6 + 0.6 * math.exp(-(dx / (160 * SS)) ** 2))))
        d.polygon(top + bottom[::-1], fill=rgba(p[2 - layer], a * (0.55 + 0.15 * layer)))
        d.line(top, fill=rgba(p[0], a), width=6 * SS)
    # しぶき（なみの てっぺん）
    for i in range(18):
        x = front + rnd.uniform(-70, 70) * SS
        y = C - 100 * SS * height + rnd.uniform(-30, 50) * SS
        disc(d, x, y, rnd.uniform(5, 11) * SS, rgba(p[0], a))
    return glow(img, 8)


def fx_spiral(t, rnd, pal='wind', arms=4, tight=1.0, tornado=False):
    """うず（うずしお・たつまき・つむじかぜ）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 240 * appear(t, 0.15) * fade(t, 0.7)
    rot = t * 10
    for arm in range(arms):
        prev = None
        for k in range(60):
            u = k / 59
            ang = rot + arm * 2 * math.pi / arms + u * 4 * tight
            r = (20 + 190 * u) * SS
            if tornado:
                x = C + math.cos(ang) * r * 0.9 * (0.3 + 0.7 * u)
                y = C + 150 * SS - u * 300 * SS + math.sin(ang) * 18 * SS
            else:
                x = C + math.cos(ang) * r
                y = C + math.sin(ang) * r * 0.85
            if prev:
                line(d, prev, (x, y), rgba(mix(p[0], p[2], u), a * (1 - u * 0.6)), (14 - 9 * u) * SS)
            prev = (x, y)
    return glow(img, 10)


def fx_shards(t, rnd, pal='ice', n=7, size=1.0):
    """とがった かけらが いくつも とんでくる（向きあり）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    for i in range(n):
        t0 = i * 0.06
        u = (t - t0) / 0.45
        if u <= 0:
            continue
        ox = rnd.uniform(-70, 70) * SS
        oy = rnd.uniform(-70, 70) * SS
        tx, ty = C + ox, C + oy
        sx, sy = tx - 300 * SS, ty + 300 * SS
        uu = min(1, ease_in(u))
        x = sx + (tx - sx) * uu
        y = sy + (ty - sy) * uu
        ang = -math.pi / 4
        L = 40 * size * SS
        Wd = 11 * size * SS
        ca, sa = math.cos(ang), math.sin(ang)
        a = 255 * (1 if u < 1 else fade(t, 0.75))
        pts = [(x + ca * L, y + sa * L), (x - sa * Wd, y + ca * Wd), (x - ca * L, y - sa * L), (x + sa * Wd, y - ca * Wd)]
        d.polygon(pts, fill=rgba(p[1], a))
        d.line([pts[0], pts[2]], fill=rgba(p[0], a), width=3 * SS)
        if u >= 1:
            v = min(1, (u - 1) * 2)
            star(d, tx, ty, (24 * (1 - v) + 4) * SS, rgba(p[0], 255 * (1 - v)), 4, 0.3)
    return glow(img, 9)


def fx_fall(t, rnd, pal='earth', n=9, kind='rock', size=1.0):
    """上から ふってくる（いわ・いんせき・つらら・ゆき・はなびら）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    for i in range(n):
        t0 = rnd.uniform(0, 0.45)
        u = (t - t0) / 0.45
        x = C + rnd.uniform(-130, 130) * SS
        ty = C + rnd.uniform(-20, 90) * SS
        if u <= 0:
            continue
        a = 255 * fade(t, 0.8)
        if kind in ('snow', 'petal'):
            y = -40 * SS + (S + 80 * SS) * ((t * 1.2 + rnd.uniform(0, 1)) % 1.0)
            x += math.sin(t * 8 + i) * 30 * SS
            r = rnd.uniform(6, 12) * SS * size
            if kind == 'snow':
                for k in range(3):
                    ang = k * math.pi / 3 + t * 3
                    line(d, (x - math.cos(ang) * r, y - math.sin(ang) * r), (x + math.cos(ang) * r, y + math.sin(ang) * r), rgba(p[0], a * appear(t)), 3 * SS)
            else:
                d.ellipse((x - r, y - r * 0.5, x + r, y + r * 0.5), fill=rgba(p[rnd.randint(0, 1)], a * appear(t)))
            continue
        uu = min(1, ease_in(u))
        y = -80 * SS + (ty + 80 * SS) * uu
        r = rnd.uniform(20, 34) * SS * size
        if kind == 'rock':
            pts = [(x + math.cos(k * 1.1 + i) * r * rnd.uniform(0.7, 1.1), y + math.sin(k * 1.1 + i) * r * rnd.uniform(0.7, 1.1)) for k in range(6)]
            d.polygon(pts, fill=rgba(p[1], a), outline=rgba(p[2], a))
            d.polygon([(px - r * 0.2, py - r * 0.2) for px, py in pts[:3]] + [(x, y)], fill=rgba(p[0], a * 0.6))
        elif kind == 'icicle':
            d.polygon([(x - r * 0.4, y - r * 1.6), (x + r * 0.4, y - r * 1.6), (x, y + r)], fill=rgba(p[1], a), outline=rgba(p[0], a))
        else:  # meteor
            for j in range(6):
                disc(d, x - j * 6 * SS, y - j * 14 * SS, r * (1 - j * 0.14), rgba(mix(p[0], p[2], j / 6), a * (1 - j * 0.15)))
        if u >= 1:
            v = min(1, (u - 1) * 3)
            ring(d, x, ty, (r + 50 * SS * v), rgba(p[0], 200 * (1 - v)), 5 * SS)
    return glow(img, 8)


def fx_quake(t, rnd, pal='earth'):
    """じめんが われて つちけむりが あがる"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 255 * fade(t, 0.7)
    shake = math.sin(t * 60) * 12 * SS * (1 - t)
    grow = ease_out(min(1, t / 0.4))
    for k in range(5):
        ang = math.pi * (0.1 + 0.8 * k / 4)
        x, y = C + shake, C + 80 * SS
        pts = [(x, y)]
        for j in range(5):
            ang2 = ang + rnd.uniform(-0.5, 0.5)
            step = 40 * SS * grow
            x += math.cos(ang2) * step * 1.6
            y += math.sin(ang2) * step * 0.35
            pts.append((x, y))
        d.line(pts, fill=rgba(p[2], a), width=7 * SS)
        d.line(pts, fill=rgba((40, 20, 10), a), width=3 * SS)
    for i in range(14):
        u = (t + rnd.uniform(0, 0.4)) % 1
        x = C + rnd.uniform(-150, 150) * SS
        y = C + 90 * SS - u * 110 * SS
        soft_disc(img, x, y, (24 + 40 * u) * SS, p[0], 160 * (1 - u) * fade(t, 0.6))
    for i in range(8):
        x = C + rnd.uniform(-140, 140) * SS
        h = rnd.uniform(40, 120) * SS * math.sin(min(1, t * 2) * math.pi)
        disc(d, x, C + 80 * SS - h, rnd.uniform(6, 12) * SS, rgba(p[1], a))
    return img


def fx_waves_sound(t, rnd, pal='sound', loud=1.0, notes=False):
    """おとの わ（左下から ひろがる。向きあり）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    ox, oy = -20 * SS, S + 20 * SS
    for k in range(5):
        u = (t * 1.6 - k * 0.18)
        if u <= 0 or u > 1:
            continue
        r = (80 + 520 * u) * SS
        a = 255 * (1 - u) * loud
        bbox = (ox - r, oy - r, ox + r, oy + r)
        d.arc(bbox, start=-80, end=-10, fill=rgba(p[k % 2], a), width=int((12 * loud + 4) * SS))
    if notes:
        draw_notes(d, t, rnd, p, 7)
    if t > 0.35:
        sparkles(img, rnd, 8, (t - 0.35) / 0.65, p, 140, 9)
    return glow(img, 9)


def draw_notes(d, t, rnd, p, n):
    for i in range(n):
        u = (t * 1.2 + rnd.uniform(0, 1)) % 1.0
        x = C + rnd.uniform(-130, 130) * SS + math.sin(u * 8 + i) * 20 * SS
        y = C + 120 * SS - u * 260 * SS
        a = 255 * math.sin(u * math.pi) * fade(t, 0.8)
        r = 12 * SS
        col = rgba(p[i % 3], a)
        d.ellipse((x - r * 1.3, y - r, x + r * 1.3, y + r), fill=col)
        d.line([(x + r * 1.1, y), (x + r * 1.1, y - r * 4)], fill=col, width=4 * SS)
        d.polygon([(x + r * 1.1, y - r * 4), (x + r * 2.6, y - r * 3), (x + r * 1.1, y - r * 2.8)], fill=col)


def fx_gas(t, rnd, pal='poison', n=16):
    """もくもく ひろがる けむり（どく・すな・ゆめ）"""
    p = PAL[pal]
    img = new()
    for i in range(n):
        ang = rnd.uniform(0, 2 * math.pi)
        dist = rnd.uniform(10, 120) * SS * ease_out(t)
        x = C + math.cos(ang) * dist
        y = C + math.sin(ang) * dist * 0.7
        r = rnd.uniform(40, 70) * SS * (0.4 + 0.8 * ease_out(t))
        soft_disc(img, x, y, r, p[i % 3], 200 * appear(t, 0.2) * fade(t, 0.65))
    return img


def fx_bolt(t, rnd, pal='para', count=3):
    """かみなりが おちる"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    flash = 1 if int(t * 12) % 2 == 0 else 0.55
    a = 255 * fade(t, 0.65) * flash
    for k in range(count):
        x = C + (k - (count - 1) / 2) * 70 * SS
        y = -20 * SS
        pts = [(x, y)]
        while y < C + 60 * SS:
            x += rnd.uniform(-40, 40) * SS
            y += rnd.uniform(30, 60) * SS
            pts.append((x, y))
        d.line(pts, fill=rgba(p[2], a), width=18 * SS)
        d.line(pts, fill=rgba(p[0], a), width=6 * SS)
    soft_disc(img, C, C + 60 * SS, 100 * SS, p[1], a * 0.8)
    return glow(img, 14)


def fx_sparks(t, rnd, pal='para'):
    """ばちばち（まひ）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 255 * fade(t, 0.7)
    for k in range(6):
        if (int(t * 14) + k) % 3 == 0:
            continue
        ang = k * math.pi / 3 + rnd.uniform(-0.3, 0.3)
        x, y = C + math.cos(ang) * 40 * SS, C + math.sin(ang) * 40 * SS
        pts = [(x, y)]
        for j in range(4):
            x += math.cos(ang) * 30 * SS + rnd.uniform(-20, 20) * SS
            y += math.sin(ang) * 30 * SS + rnd.uniform(-20, 20) * SS
            pts.append((x, y))
        d.line(pts, fill=rgba(p[1], a), width=8 * SS)
        d.line(pts, fill=rgba(p[0], a), width=3 * SS)
    return glow(img, 10)


def fx_pillar(t, rnd, pal='light', width=1.0):
    """空から ひかりの はしら"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    grow = ease_out(min(1, t / 0.3))
    a = 255 * fade(t, 0.7)
    w = 120 * width * SS * (0.3 + 0.7 * grow)
    bottom = -10 + (C + 100 * SS) * grow
    d.rectangle((C - w / 2, -10, C + w / 2, bottom), fill=rgba(p[2], a * 0.5))
    d.rectangle((C - w / 4, -10, C + w / 4, bottom), fill=rgba(p[1], a * 0.8))
    d.rectangle((C - w / 10, -10, C + w / 10, bottom), fill=rgba(p[0], a))
    if grow >= 1:
        ring(d, C, C + 100 * SS, (60 + 140 * ease_out(t)) * SS, rgba(p[1], a), 6 * SS)
        sparkles(img, rnd, 16, t, p, 180, 11)
    return glow(img, 16)


def fx_void(t, rnd, pal='dark', size=1.0):
    """まっくろな たまが ふくらんで まわりを すいこむ"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    grow = ease_out(min(1, t / 0.5))
    a = 255 * fade(t, 0.75)
    r = (20 + 55 * grow) * SS * size
    for i in range(20):
        ang = rnd.uniform(0, 2 * math.pi) + t * 3
        dist = r + (1 - (t * 1.5 + rnd.uniform(0, 1)) % 1) * 120 * SS
        disc(d, C + math.cos(ang) * dist, C + math.sin(ang) * dist, 6 * SS, rgba(p[0], a))
    soft_disc(img, C, C, r * 1.4, p[1], a)
    disc(d, C, C, r, rgba(p[2], a))
    ring(d, C, C, r, rgba(p[0], a), 5 * SS)
    return glow(img, 12)


def fx_wisps(t, rnd, pal='spirit', n=5):
    """ひとだまが まわりを まわる"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 255 * appear(t, 0.2) * fade(t, 0.7)
    for i in range(n):
        ang = t * 7 + i * 2 * math.pi / n
        rad = (140 - 80 * ease_in(t)) * SS
        x = C + math.cos(ang) * rad
        y = C + math.sin(ang) * rad * 0.6
        for j in range(6):
            aa = ang - j * 0.12
            tx = C + math.cos(aa) * rad
            ty = C + math.sin(aa) * rad * 0.6 - j * 4 * SS
            disc(d, tx, ty, (22 - j * 3) * SS, rgba(p[1], a * (1 - j / 6) * 0.6))
        soft_disc(img, x, y, 34 * SS, p[0], a)
    if t > 0.7:
        img.alpha_composite(fx_impact((t - 0.7) / 0.3, rnd, pal, 6, 0.7))
    return glow(img, 12)


def fx_chains(t, rnd, pal='karma'):
    """くさりが まきつく"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 255 * fade(t, 0.75)
    for ci, ang0 in enumerate((0.5, -0.5)):
        grow = ease_out(min(1, max(0, t - ci * 0.1) / 0.5))
        links = int(14 * grow)
        for k in range(links):
            u = k / 13
            x = C + (u - 0.5) * 380 * SS
            y = C + math.tan(ang0) * (u - 0.5) * 380 * SS
            ang = math.atan(math.tan(ang0))
            w, h = 30 * SS, 16 * SS
            box = Image.new('RGBA', (int(w * 2.4), int(w * 2.4)), (0, 0, 0, 0))
            bd = ImageDraw.Draw(box)
            cx = box.width / 2
            if k % 2 == 0:
                bd.ellipse((cx - w, cx - h, cx + w, cx + h), outline=rgba(p[1], a), width=7 * SS)
            else:
                bd.line([(cx - w, cx), (cx + w, cx)], fill=rgba(p[0], a), width=7 * SS)
            box = box.rotate(-math.degrees(ang), resample=Image.BICUBIC)
            img.alpha_composite(box, (int(x - box.width / 2), int(y - box.height / 2)))
    return glow(img, 8)


def fx_hearts(t, rnd, pal='illusion', n=9):
    """ハートが ふわふわ"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    for i in range(n):
        u = (t * 1.1 + rnd.uniform(0, 1)) % 1.0
        x = C + rnd.uniform(-130, 130) * SS + math.sin(u * 6 + i) * 20 * SS
        y = C + 120 * SS - u * 240 * SS
        r = rnd.uniform(14, 24) * SS
        a = 255 * math.sin(u * math.pi) * fade(t, 0.8)
        col = rgba(p[i % 2], a)
        disc(d, x - r * 0.5, y, r * 0.6, col)
        disc(d, x + r * 0.5, y, r * 0.6, col)
        d.polygon([(x - r * 1.05, y + r * 0.15), (x + r * 1.05, y + r * 0.15), (x, y + r * 1.3)], fill=col)
    return glow(img, 8)


def fx_rainbow(t, rnd, pal='illusion'):
    """にじいろの ゆらめき（まぼろし）"""
    img = new()
    d = Pen(img)
    cols = [(255, 120, 150), (255, 200, 120), (255, 255, 150), (150, 255, 170), (140, 200, 255), (200, 150, 255)]
    a = 220 * appear(t, 0.2) * fade(t, 0.7)
    for k, col in enumerate(cols):
        r = (40 + 30 * k + 120 * ease_out(t)) * SS
        wob = math.sin(t * 14 + k) * 14 * SS
        d.ellipse((C - r - wob, C - r * 0.7, C + r + wob, C + r * 0.7), outline=rgba(col, a), width=9 * SS)
    sparkles(img, rnd, 14, t, PAL[pal], 200, 10)
    return glow(img, 12)


def fx_gear(t, rnd, pal='machine', drill=False):
    """はぐるま・ドリルが まわって ぶつかる"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 255 * fade(t, 0.7)
    rot = t * 14
    if drill:
        L = 200 * SS * ease_out(min(1, t / 0.4))
        x0 = C - L
        for k in range(8):
            u = k / 8
            y_off = math.sin(rot + k) * 6 * SS
            w = (60 * (1 - u)) * SS
            x = x0 + u * L
            d.polygon([(x, C - w + y_off), (x + L / 8, C - w * 0.85), (x + L / 8, C + w * 0.85), (x, C + w + y_off)],
                      fill=rgba(p[1] if k % 2 else p[2], a))
    else:
        R, r = 100 * SS, 70 * SS
        pts = []
        teeth = 10
        for k in range(teeth * 4):
            ang = rot + k * math.pi * 2 / (teeth * 4)
            rr = R if (k // 2) % 2 == 0 else r
            pts.append((C + math.cos(ang) * rr, C + math.sin(ang) * rr))
        d.polygon(pts, fill=rgba(p[2], a), outline=rgba(p[0], a))
        disc(d, C, C, 30 * SS, rgba(p[1], a))
        disc(d, C, C, 14 * SS, rgba((40, 40, 50), a))
    sparkles(img, rnd, 12, t, p, 160, 10)
    return glow(img, 8)


def fx_vines(t, rnd, pal='grass', n=3):
    """つるが むちのように しなる"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 255 * fade(t, 0.7)
    for k in range(n):
        grow = ease_out(min(1, max(0, t - k * 0.1) / 0.45))
        prev = None
        for j in range(40):
            u = j / 39 * grow
            x = -20 * SS + u * (C + 160 * SS)
            y = S - 40 * SS - u * (S - 40 * SS - C) + math.sin(u * 9 + k * 2 + t * 6) * 40 * SS
            if prev:
                line(d, prev, (x, y), rgba(p[2], a), (14 - 8 * u) * SS)
            if j % 8 == 4:
                d.ellipse((x - 14 * SS, y - 7 * SS, x + 14 * SS, y + 7 * SS), fill=rgba(p[1], a))
            prev = (x, y)
    if t > 0.45:
        img.alpha_composite(fx_impact((t - 0.45) / 0.55, rnd, 'grass', 8, 0.7))
    return glow(img, 6)


# ---- 能力・状態 ----
def fx_stat(t, rnd, pal='atk', up=True):
    """やじるしが のぼる（あがる）／おちる（さがる）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 255 * appear(t, 0.1) * fade(t, 0.75)
    # オーラ
    soft_disc(img, C, C + 20 * SS, 95 * SS, p[1] if up else p[2], 120 * a / 255)
    for i in range(7):
        u = (t * 1.5 + rnd.uniform(0, 1)) % 1.0
        x = C + (i - 3) * 30 * SS + rnd.uniform(-8, 8) * SS
        y = (C + 130 * SS - u * 260 * SS) if up else (C - 130 * SS + u * 260 * SS)
        s = 26 * SS
        aa = a * math.sin(u * math.pi)
        if up:
            d.polygon([(x, y - s), (x - s, y), (x - s * 0.4, y), (x - s * 0.4, y + s), (x + s * 0.4, y + s), (x + s * 0.4, y), (x + s, y)], fill=rgba(p[i % 2], aa))
        else:
            d.polygon([(x, y + s), (x - s, y), (x - s * 0.4, y), (x - s * 0.4, y - s), (x + s * 0.4, y - s), (x + s * 0.4, y), (x + s, y)], fill=rgba(p[i % 2 + 1], aa))
    return glow(img, 10)


def fx_shield(t, rnd, pal='def'):
    """六角形の バリア"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    grow = ease_out(min(1, t / 0.35))
    a = 230 * fade(t, 0.75)
    R = 105 * SS * grow
    hexr = 34 * SS
    for qx in range(-5, 6):
        for qy in range(-5, 6):
            x = C + qx * hexr * 1.5
            y = C + qy * hexr * math.sqrt(3) + (qx % 2) * hexr * math.sqrt(3) / 2
            if (x - C) ** 2 + (y - C) ** 2 > R * R:
                continue
            pts = [(x + math.cos(k * math.pi / 3) * hexr * 0.92, y + math.sin(k * math.pi / 3) * hexr * 0.92) for k in range(6)]
            shine = 0.5 + 0.5 * math.sin(t * 10 - (x + y) / (60 * SS))
            d.polygon(pts, fill=rgba(p[1], a * 0.35 * shine), outline=rgba(p[0], a), width=3 * SS)
    ring(d, C, C, R, rgba(p[0], a), 6 * SS)
    return glow(img, 10)


def fx_heal(t, rnd, pal='heal'):
    """みどりの ひかりと プラスが のぼる"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    a = 255 * appear(t, 0.15) * fade(t, 0.75)
    soft_disc(img, C, C + 20 * SS, 95 * SS, p[1], 130 * a / 255)
    for i in range(12):
        u = (t * 1.3 + rnd.uniform(0, 1)) % 1.0
        x = C + rnd.uniform(-130, 130) * SS
        y = C + 130 * SS - u * 260 * SS
        s = rnd.uniform(10, 18) * SS
        aa = a * math.sin(u * math.pi)
        if i % 3 == 0:
            d.rectangle((x - s, y - s * 0.3, x + s, y + s * 0.3), fill=rgba(p[0], aa))
            d.rectangle((x - s * 0.3, y - s, x + s * 0.3, y + s), fill=rgba(p[0], aa))
        else:
            star(d, x, y, s, rgba(p[i % 2], aa), 4, 0.3)
    return glow(img, 12)


def fx_zzz(t, rnd, pal='illusion'):
    """Zzz と おんぷ（ねむり）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    soft_disc(img, C, C, 90 * SS, p[2], 110 * appear(t) * fade(t, 0.75))
    for i in range(4):
        u = (t * 1.1 + i / 4) % 1.0
        x = C - 60 * SS + u * 140 * SS
        y = C + 60 * SS - u * 200 * SS
        s = (18 + 20 * u) * SS
        a = 255 * math.sin(u * math.pi) * fade(t, 0.8)
        d.line([(x - s, y - s), (x + s, y - s), (x - s, y + s), (x + s, y + s)], fill=rgba(p[0], a), width=int(6 * SS))
    draw_notes(d, t, rnd, p, 3)
    return glow(img, 8)


def fx_flare(t, rnd, pal='light'):
    """まぶしい フラッシュ"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    k = math.sin(min(1, t / 0.6) * math.pi)
    for i in range(12):
        ang = i * math.pi / 6 + t
        L = (60 + 120 * k) * SS
        taper(d, (C, C), (C + math.cos(ang) * L, C + math.sin(ang) * L), rgba(p[1], 255 * k), 26 * SS)
    soft_disc(img, C, C, 90 * SS * k + 10, p[0], 255 * k)
    return glow(img, 18)


def fx_eyes(t, rnd, pal='karma'):
    """ぎろり と ひかる 目（にらむ・こわがらせる）"""
    p = PAL[pal]
    img = new()
    d = Pen(img)
    open_ = math.sin(min(1, t / 0.8) * math.pi)
    a = 255 * min(1, open_ * 1.5)
    for side in (-1, 1):
        x = C + side * 70 * SS
        h = 40 * SS * open_
        d.polygon([(x - 60 * SS, C), (x, C - h), (x + 60 * SS, C), (x, C + h)], fill=rgba(p[0], a), outline=rgba(p[2], a))
        disc(d, x, C, 16 * SS * open_, rgba(p[1], a))
    return glow(img, 14)


# ---------------------------------------------------------------------------
# エフェクトの 一覧
#   (ID, ファイル名, 関数, コマ数, 1コマの フレーム数, 位置, 向きあり, 引数)
#   位置 … TARGET（技を うける 側）/ USER（技を つかった 側）
#   向きあり … True なら _a（自分用）と _b（相手用）の 2まいを 作る。ID は _a、_b は ID+1
# ---------------------------------------------------------------------------
EFFECTS = [
    # ---- ノーマル・かくとう ----
    (101, 'fx_hit_normal',   fx_impact,  10, 4, 'TARGET', False, dict(pal='normal')),
    (102, 'fx_bite',         fx_bite,    12, 4, 'TARGET', False, dict(pal='normal')),
    (103, 'fx_bite_dark',    fx_bite,    12, 4, 'TARGET', False, dict(pal='dark')),
    (104, 'fx_bite_poison',  fx_bite,    12, 4, 'TARGET', False, dict(pal='poison')),
    (105, 'fx_bite_dragon',  fx_bite,    12, 4, 'TARGET', False, dict(pal='dragon')),
    (106, 'fx_rush_fight',   fx_rush,    14, 4, 'TARGET', False, dict(pal='fight', hits=5)),
    (107, 'fx_punch_big',    fx_impact,  12, 4, 'TARGET', False, dict(pal='fight', rays=12, big=1.3)),
    (108, 'fx_slam_heavy',   fx_quake,   14, 4, 'TARGET', False, dict(pal='normal')),
    (109, 'fx_kick',         fx_rush,    12, 4, 'TARGET', False, dict(pal='fight', hits=2, fist=False)),
    (110, 'fx_beam_normal',  fx_beam,    14, 4, 'TARGET', True,  dict(pal='normal', width=1.2)),
    (112, 'fx_stars',        fx_projectile, 12, 4, 'TARGET', True, dict(pal='light', size=0.6, count=5, shape='orb')),
    (114, 'fx_chi_ball',     fx_projectile, 12, 4, 'TARGET', True, dict(pal='blue', size=1.3)),
    # ---- ほのお ----
    (120, 'fx_fire_small',   fx_projectile, 12, 4, 'TARGET', True, dict(pal='fire', size=0.8)),
    (122, 'fx_fire_pillar',  fx_flame,   14, 4, 'TARGET', False, dict(pal='fire', height=1.0, n=18)),
    (123, 'fx_fire_storm',   fx_flame,   16, 4, 'TARGET', False, dict(pal='fire', height=1.3, n=44)),
    (124, 'fx_fire_wheel',   fx_spiral,  14, 4, 'TARGET', False, dict(pal='fire', arms=5, tight=0.6)),
    (125, 'fx_fire_blue',    fx_flame,   14, 4, 'TARGET', False, dict(pal='spirit', height=0.9, n=20)),
    (126, 'fx_fire_beam',    fx_beam,    14, 4, 'TARGET', True,  dict(pal='fire', width=1.4)),
    (128, 'fx_fire_punch',   fx_impact,  12, 4, 'TARGET', False, dict(pal='fire', rays=10, big=1.2)),
    # ---- みず ----
    (130, 'fx_water_shot',   fx_projectile, 12, 4, 'TARGET', True, dict(pal='blue', size=0.9)),
    (132, 'fx_water_splash', fx_splash,  12, 4, 'TARGET', False, dict(pal='blue')),
    (133, 'fx_water_wave',   fx_wave,    16, 4, 'TARGET', False, dict(pal='blue', height=1.0)),
    (134, 'fx_water_tidal',  fx_wave,    16, 4, 'TARGET', False, dict(pal='blue', height=1.5)),
    (135, 'fx_whirlpool',    fx_spiral,  16, 4, 'TARGET', False, dict(pal='blue', arms=4, tight=1.2)),
    (136, 'fx_bubbles',      fx_bubbles, 14, 4, 'TARGET', False, dict(pal='blue')),
    (137, 'fx_water_beam',   fx_beam,    14, 4, 'TARGET', True,  dict(pal='blue', width=1.0)),
    # ---- かぜ ----
    (140, 'fx_gust',         fx_spiral,  14, 4, 'TARGET', False, dict(pal='wind', arms=3, tight=0.8)),
    (141, 'fx_tornado',      fx_spiral,  16, 4, 'TARGET', False, dict(pal='wind', arms=4, tight=1.5, tornado=True)),
    (142, 'fx_wind_blades',  fx_slash,   12, 4, 'TARGET', False, dict(pal='wind', count=3, claw=False)),
    (143, 'fx_wing',         fx_slash,   12, 4, 'TARGET', False, dict(pal='wind', count=2, claw=True, angle=-0.2)),
    (144, 'fx_cold_wind',    fx_spiral,  14, 4, 'TARGET', False, dict(pal='ice', arms=3, tight=0.8)),
    # ---- ほうせき・きかい ----
    (150, 'fx_jewel_shards', fx_shards,  12, 4, 'TARGET', True,  dict(pal='jewel', n=8)),
    (152, 'fx_jewel_storm',  fx_spiral,  16, 4, 'TARGET', False, dict(pal='jewel', arms=6, tight=1.0)),
    (153, 'fx_jewel_sword',  fx_slash,   12, 4, 'TARGET', False, dict(pal='jewel', count=1, claw=False, angle=-1.0)),
    (154, 'fx_pearl',        fx_projectile, 12, 4, 'TARGET', True, dict(pal='jewel', size=1.0)),
    (156, 'fx_gear',         fx_gear,    12, 4, 'TARGET', False, dict(pal='machine')),
    (157, 'fx_drill',        fx_gear,    12, 4, 'TARGET', False, dict(pal='machine', drill=True)),
    (158, 'fx_laser',        fx_beam,    14, 4, 'TARGET', True,  dict(pal='machine', width=0.7)),
    (160, 'fx_metal_claw',   fx_slash,   12, 4, 'TARGET', False, dict(pal='machine', count=3)),
    (161, 'fx_rocket',       fx_projectile, 12, 4, 'TARGET', True, dict(pal='fire', size=1.5)),
    # ---- れい・ひかり・やみ ----
    (170, 'fx_wisps',        fx_wisps,   16, 4, 'TARGET', False, dict(pal='spirit')),
    (171, 'fx_spirit_ball',  fx_projectile, 12, 4, 'TARGET', True, dict(pal='spirit', size=1.1)),
    (173, 'fx_spirit_gate',  fx_void,    16, 4, 'TARGET', False, dict(pal='spirit', size=1.3)),
    (174, 'fx_ghost_rush',   fx_rush,    14, 4, 'TARGET', False, dict(pal='spirit', hits=4, fist=False)),
    (175, 'fx_light_arrow',  fx_shards,  12, 4, 'TARGET', True,  dict(pal='light', n=5, size=1.3)),
    (177, 'fx_light_sword',  fx_slash,   12, 4, 'TARGET', False, dict(pal='light', count=1, claw=False, angle=-1.0)),
    (178, 'fx_solar_ray',    fx_beam,    16, 4, 'TARGET', True,  dict(pal='light', width=1.6)),
    (180, 'fx_holy_pillar',  fx_pillar,  16, 4, 'TARGET', False, dict(pal='light')),
    (181, 'fx_flash',        fx_flare,   12, 4, 'TARGET', False, dict(pal='light')),
    (182, 'fx_dark_ball',    fx_projectile, 12, 4, 'TARGET', True, dict(pal='dark', size=1.2)),
    (184, 'fx_dark_void',    fx_void,    16, 4, 'TARGET', False, dict(pal='dark', size=1.3)),
    (185, 'fx_dark_claw',    fx_slash,   12, 4, 'TARGET', False, dict(pal='dark', count=3)),
    (186, 'fx_dark_wing',    fx_slash,   12, 4, 'TARGET', False, dict(pal='dark', count=2, claw=True, angle=-0.2)),
    # ---- りゅう・おと・まぼろし・ごう ----
    (190, 'fx_dragon_breath', fx_beam,   14, 4, 'TARGET', True,  dict(pal='dragon', width=1.3)),
    (192, 'fx_dragon_claw',  fx_slash,   12, 4, 'TARGET', False, dict(pal='dragon', count=3)),
    (193, 'fx_dragon_wave',  fx_spiral,  16, 4, 'TARGET', False, dict(pal='dragon', arms=5, tight=1.2)),
    (194, 'fx_meteor',       fx_fall,    16, 4, 'TARGET', False, dict(pal='dragon', n=8, kind='meteor')),
    (195, 'fx_dragon_rage',  fx_rush,    14, 4, 'TARGET', False, dict(pal='dragon', hits=5, fist=False)),
    (200, 'fx_sound',        fx_waves_sound, 14, 4, 'TARGET', True, dict(pal='sound', loud=0.7, notes=True)),
    (202, 'fx_sound_loud',   fx_waves_sound, 14, 4, 'TARGET', True, dict(pal='sound', loud=1.3)),
    (204, 'fx_drum',         fx_impact,  12, 4, 'TARGET', False, dict(pal='sound', rays=6, big=1.1)),
    (205, 'fx_lullaby',      fx_zzz,     16, 4, 'TARGET', False, dict(pal='illusion')),
    (210, 'fx_mirage',       fx_rainbow, 14, 4, 'TARGET', False, dict(pal='illusion')),
    (211, 'fx_hearts',       fx_hearts,  14, 4, 'TARGET', False, dict(pal='illusion')),
    (212, 'fx_dream_gas',    fx_gas,     14, 4, 'TARGET', False, dict(pal='illusion')),
    (213, 'fx_illusion_burst', fx_void,  16, 4, 'TARGET', False, dict(pal='illusion', size=1.3)),
    (214, 'fx_fox_fire',     fx_wisps,   14, 4, 'TARGET', False, dict(pal='fire', n=4)),
    (220, 'fx_chains',       fx_chains,  14, 4, 'TARGET', False, dict(pal='karma')),
    (221, 'fx_karma_orb',    fx_projectile, 12, 4, 'TARGET', True, dict(pal='karma', size=1.0)),
    (223, 'fx_karma_fire',   fx_flame,   16, 4, 'TARGET', False, dict(pal='karma', height=1.2, n=36)),
    (224, 'fx_judgement',    fx_pillar,  14, 4, 'TARGET', False, dict(pal='karma', width=0.8)),
    (225, 'fx_karma_claw',   fx_slash,   12, 4, 'TARGET', False, dict(pal='karma', count=3)),
    (226, 'fx_glare',        fx_eyes,    12, 4, 'TARGET', False, dict(pal='karma')),
    # ---- こおり・どく・つち・かみ ----
    (230, 'fx_ice_shards',   fx_shards,  12, 4, 'TARGET', True,  dict(pal='ice', n=7)),
    (232, 'fx_snow',         fx_fall,    16, 4, 'TARGET', False, dict(pal='ice', n=18, kind='snow')),
    (233, 'fx_icicles',      fx_fall,    14, 4, 'TARGET', False, dict(pal='ice', n=7, kind='icicle')),
    (234, 'fx_freeze_ray',   fx_beam,    14, 4, 'TARGET', True,  dict(pal='ice', width=1.0)),
    (236, 'fx_blizzard',     fx_spiral,  16, 4, 'TARGET', False, dict(pal='ice', arms=6, tight=1.4)),
    (237, 'fx_ice_punch',    fx_impact,  12, 4, 'TARGET', False, dict(pal='ice', rays=6, big=1.2)),
    (238, 'fx_absolute_zero', fx_flare,  14, 4, 'TARGET', False, dict(pal='ice')),
    (240, 'fx_poison_sting', fx_shards,  12, 4, 'TARGET', True,  dict(pal='poison', n=4, size=0.8)),
    (242, 'fx_sludge',       fx_projectile, 12, 4, 'TARGET', True, dict(pal='poison', size=1.1)),
    (244, 'fx_poison_gas',   fx_gas,     14, 4, 'TARGET', False, dict(pal='poison')),
    (245, 'fx_poison_bubbles', fx_bubbles, 14, 4, 'TARGET', False, dict(pal='poison')),
    (250, 'fx_rocks',        fx_fall,    14, 4, 'TARGET', False, dict(pal='earth', n=6, kind='rock')),
    (251, 'fx_rockslide',    fx_fall,    16, 4, 'TARGET', False, dict(pal='earth', n=12, kind='rock', size=1.2)),
    (252, 'fx_quake',        fx_quake,   16, 4, 'TARGET', False, dict(pal='earth')),
    (253, 'fx_sand',         fx_gas,     14, 4, 'TARGET', False, dict(pal='earth')),
    (254, 'fx_petals',       fx_fall,    16, 4, 'TARGET', False, dict(pal='illusion', n=24, kind='petal')),
    (255, 'fx_vines',        fx_vines,   12, 4, 'TARGET', False, dict(pal='grass')),
    (256, 'fx_spores',       fx_gas,     14, 4, 'TARGET', False, dict(pal='grass')),
    (257, 'fx_mud',          fx_splash,  12, 4, 'TARGET', False, dict(pal='earth')),
    (260, 'fx_thunder',      fx_bolt,    14, 4, 'TARGET', False, dict(pal='para', count=3)),
    (261, 'fx_creation',     fx_pillar,  16, 4, 'TARGET', False, dict(pal='god', width=1.2)),
    # ---- 能力・状態（変化技） ----
    (300, 'fx_up_atk',       fx_stat,    14, 4, 'USER',   False, dict(pal='atk', up=True)),
    (301, 'fx_up_def',       fx_shield,  14, 4, 'USER',   False, dict(pal='def')),
    (302, 'fx_up_spd',       fx_stat,    14, 4, 'USER',   False, dict(pal='spd', up=True)),
    (303, 'fx_up_spatk',     fx_stat,    14, 4, 'USER',   False, dict(pal='spatk', up=True)),
    (304, 'fx_up_spdef',     fx_shield,  14, 4, 'USER',   False, dict(pal='spdef')),
    (305, 'fx_heal',         fx_heal,    16, 4, 'USER',   False, dict(pal='heal')),
    (306, 'fx_heal_light',   fx_heal,    16, 4, 'USER',   False, dict(pal='light')),
    (310, 'fx_down_atk',     fx_stat,    14, 4, 'TARGET', False, dict(pal='atk', up=False)),
    (311, 'fx_down_def',     fx_stat,    14, 4, 'TARGET', False, dict(pal='def', up=False)),
    (312, 'fx_down_spd',     fx_stat,    14, 4, 'TARGET', False, dict(pal='spd', up=False)),
    (313, 'fx_down_spatk',   fx_stat,    14, 4, 'TARGET', False, dict(pal='spatk', up=False)),
    (314, 'fx_down_spdef',   fx_stat,    14, 4, 'TARGET', False, dict(pal='spdef', up=False)),
    (320, 'fx_paralyze',     fx_sparks,  14, 4, 'TARGET', False, dict(pal='para')),
    (321, 'fx_burn_status',  fx_flame,   14, 4, 'TARGET', False, dict(pal='fire', height=0.6, n=14)),
    (322, 'fx_sleep',        fx_zzz,     16, 4, 'TARGET', False, dict(pal='spatk')),
    (323, 'fx_cold_status',  fx_fall,    14, 4, 'TARGET', False, dict(pal='ice', n=14, kind='snow')),
]


# ---------------------------------------------------------------------------
# 状態異常の あいだ モンスターに ついている エフェクト（くりかえし 再生。t は 0 → 1 で ちょうど 1しゅう）
# ---------------------------------------------------------------------------
def loop_u(t, phase, speed=1.0):
    return (t * speed + phase) % 1.0


def aura_poison(t, rnd):
    p = PAL['poison']
    img = new()
    d = Pen(img)
    for i in range(7):
        u = loop_u(t, i / 7, 1)
        x = C + (rnd.uniform(-90, 90)) * SS + math.sin(u * 6 + i) * 8 * SS
        y = C + 80 * SS - u * 170 * SS
        r = (8 + 10 * rnd.uniform(0.5, 1)) * SS * (0.6 + 0.6 * u)
        a = 255 * math.sin(u * math.pi)
        ring(d, x, y, r, rgba(p[1], a), 4 * SS)
        disc(d, x - r * 0.35, y - r * 0.35, r * 0.25, rgba(p[0], a))
        if u > 0.9:
            for k in range(5):
                ang = k * 1.256
                disc(d, x + math.cos(ang) * r * 1.4, y + math.sin(ang) * r * 1.4, 3 * SS, rgba(p[2], a))
    return glow(img, 6, 1.2)


def aura_burn(t, rnd):
    p = PAL['fire']
    img = new()
    d = Pen(img)
    for i in range(8):
        u = loop_u(t, i / 8, 2)
        x = C + (-80 + 160 * (i / 7)) * SS + rnd.uniform(-10, 10) * SS
        y = C + 90 * SS - u * 90 * SS
        w = (16 - 10 * u) * SS
        h = w * 2.2
        a = 240 * math.sin(u * math.pi)
        d.polygon([(x - w, y), (x - w * 0.6, y - h * 0.6), (x, y - h * 1.2), (x + w * 0.6, y - h * 0.6), (x + w, y), (x, y + w * 0.6)], fill=rgba(mix(p[1], p[2], u), a))
        d.polygon([(x - w * 0.4, y), (x, y - h * 0.7), (x + w * 0.4, y), (x, y + w * 0.3)], fill=rgba(p[0], a))
    return glow(img, 8, 1.3)


def aura_para(t, rnd):
    p = PAL['para']
    img = new()
    d = Pen(img)
    # 3回 ばちっと 光る（それ以外は 何も ない）
    for k, (t0, ang) in enumerate(((0.02, -0.6), (0.2, 2.3), (0.42, 0.9), (0.6, 3.8), (0.8, -2.0))):
        u = (t - t0) / 0.12
        if not 0 <= u <= 1:
            continue
        a = 255 * (1 - u)
        x, y = C + math.cos(ang) * 60 * SS, C + math.sin(ang) * 50 * SS
        r2 = random.Random(k * 7 + 1)
        pts = [(x, y)]
        for j in range(4):
            x += math.cos(ang) * 22 * SS + r2.uniform(-16, 16) * SS
            y += math.sin(ang) * 22 * SS + r2.uniform(-16, 16) * SS
            pts.append((x, y))
        d.line(pts, fill=rgba((120, 80, 0), a), width=11 * SS)
        d.line(pts, fill=rgba(p[1], a), width=7 * SS)
        d.line(pts, fill=rgba(p[0], a), width=3 * SS)
    return glow(img, 9, 1.4)


def aura_sleep(t, rnd):
    p = PAL['spatk']
    img = new()
    d = Pen(img)
    for i in range(3):
        u = loop_u(t, i / 3)
        x = C + (25 + 40 * u) * SS + math.sin(u * 6) * 4 * SS
        y = C - (30 + 60 * u) * SS
        s_ = (7 + 8 * u) * SS
        a = 255 * min(1, math.sin(u * math.pi) * 1.6)
        zz = [(x - s_, y - s_), (x + s_, y - s_), (x - s_, y + s_), (x + s_, y + s_)]
        d.line(zz, fill=rgba((40, 20, 70), a), width=int(11 * SS), joint='curve')
        d.line(zz, fill=rgba(p[0], a), width=int(6 * SS), joint='curve')
    return glow(img, 6, 1.2)


def aura_dream(t, rnd):
    p = PAL['illusion']
    img = new()
    d = Pen(img)
    for i in range(6):
        ang = t * 2 * math.pi + i * math.pi / 3
        x = C + math.cos(ang) * 95 * SS
        y = C - 10 * SS + math.sin(ang) * 40 * SS
        tw = 0.5 + 0.5 * math.sin(t * 4 * math.pi * 2 + i)
        star(d, x, y, (8 + 8 * tw) * SS, rgba(p[i % 2], 200 + 55 * tw), 4, 0.3, t * 6)
    for i in range(4):
        u = loop_u(t, i / 4)
        x = C + (i - 1.5) * 40 * SS
        y = C + 40 * SS - u * 140 * SS
        ring(d, x, y, (10 + 8 * u) * SS, rgba(p[1], 220 * math.sin(u * math.pi)), 3 * SS)
    return glow(img, 8, 1.3)


def aura_cold(t, rnd):
    p = PAL['ice']
    img = new()
    d = Pen(img)
    for i in range(9):
        u = loop_u(t, i / 9)
        x = C + (rnd.uniform(-110, 110)) * SS + math.sin(u * 6 + i) * 18 * SS
        y = C - 120 * SS + u * 230 * SS
        r = rnd.uniform(6, 11) * SS
        a = 240 * math.sin(u * math.pi)
        for col, w in ((p[2], 6), (p[0], 3)):
            for k in range(3):
                ang = k * math.pi / 3 + u * 4
                line(d, (x - math.cos(ang) * r, y - math.sin(ang) * r), (x + math.cos(ang) * r, y + math.sin(ang) * r), rgba(col, a), w * SS)
    # ぶるっと ふるえる しるし（ときどき）
    for k, t0 in enumerate((0.2, 0.7)):
        u = (t - t0) / 0.12
        if 0 <= u <= 1:
            for side in (-1, 1):
                x = C + side * 100 * SS
                for j in range(3):
                    yy = C - 20 * SS + j * 18 * SS
                    line(d, (x, yy), (x + side * 18 * SS, yy - 4 * SS), rgba(p[1], 255 * (1 - u)), 4 * SS)
    return glow(img, 7, 1.2)


# ID, ファイル名, 関数, コマ数, 1コマの フレーム数, 拡大率(%)
LOOP_EFFECTS = [
    (500, 'fx_aura_poison', aura_poison, 24, 4, 80),
    (501, 'fx_aura_sleep',  aura_sleep,  24, 4, 80),
    (502, 'fx_aura_burn',   aura_burn,   24, 3, 80),
    (503, 'fx_aura_dream',  aura_dream,  24, 4, 80),
    (504, 'fx_aura_cold',   aura_cold,   24, 4, 80),
    (505, 'fx_aura_para',   aura_para,   24, 4, 80),
]
LOOP_COLS = 8                                  # 8列 × 3行


def build_loop(entry):
    eid, name, func, n, ftime, scale = entry
    frames = []
    for i in range(n):
        f = func(i / n, random.Random(eid)).resize((FRAME, FRAME), Image.LANCZOS)
        arr = np.asarray(f).astype(np.float32)
        arr[:, :, 3] *= AURA_MASK          # ふちの ぎりぎりだけ ぼかす
        frames.append(Image.fromarray(arr.astype(np.uint8), 'RGBA'))
    rows = (n + LOOP_COLS - 1) // LOOP_COLS
    sheet = Image.new('RGBA', (FRAME * LOOP_COLS, FRAME * rows), (0, 0, 0, 0))
    for i, f in enumerate(frames):
        sheet.paste(f, ((i % LOOP_COLS) * FRAME, (i // LOOP_COLS) * FRAME))
    path = os.path.join(OUT_DIR, name + '.png')
    quantize(sheet).save(path, optimize=True)
    return '%d,%s,%d,%d,%d,%d,%d,%d,1,NORMAL,TARGET' % (eid, path.replace(os.sep, '/'), FRAME, FRAME, n, LOOP_COLS, ftime, scale)


def edge_mask():
    """コマの ふちに むかって だんだん 透明に する マスク（四角い はしが 見えない ように）"""
    yy, xx = np.mgrid[0:FRAME, 0:FRAME].astype(np.float32)
    r = np.sqrt((xx - FRAME / 2 + 0.5) ** 2 + (yy - FRAME / 2 + 0.5) ** 2) / (FRAME / 2)
    return np.clip((1.0 - r) / 0.3, 0.0, 1.0) ** 1.5        # 半径 70% までは そのまま、100% で 0


EDGE_MASK = edge_mask()
_yy, _xx = np.mgrid[0:FRAME, 0:FRAME].astype(np.float32)
AURA_MASK = np.clip((1.0 - np.sqrt((_xx - FRAME / 2 + 0.5) ** 2 + (_yy - FRAME / 2 + 0.5) ** 2) / (FRAME / 2)) / 0.12, 0.0, 1.0)


def soften_edges(frame):
    arr = np.asarray(frame).astype(np.float32)
    arr[:, :, 3] *= EDGE_MASK
    return Image.fromarray(arr.astype(np.uint8), 'RGBA')


# ---------------------------------------------------------------------------
# 画面を またぐ ビーム（じぶんの モンスター → あいての モンスター）
#   MoveAnim.csv の 位置を CENTER に して、画面ぜんたいの 大きさの コマで 描く。
#   ゲームの 画面（1280x720）での 位置から 計算している（BattleScene の GetMonsterLayout / DrawMoveAnim）
#     CENTER の 描く 位置 … SX(320), SY(180) = (640, 270)。拡大率 = 画面の 高さ / 480 = 1.5
#     味方の まんなか … SX(170), SY(250) = (340, 375)　　敵の まんなか … SX(480), SY(120) = (960, 180)
# ---------------------------------------------------------------------------
GAME_W, GAME_H = 1280, 720
GAME_SCALE = GAME_H / 480.0
CENTER_POS = (640, 270)
FULL_W = int(round(GAME_W / GAME_SCALE))      # 854
FULL_H = 480
FULL_COLS = 4                                 # シートは 4列 × n行（横に ながく なりすぎない ように）


def to_frame(x, y):
    """ゲーム画面の 座標 → コマの 中の 座標"""
    return ((x - CENTER_POS[0]) / GAME_SCALE + FULL_W / 2, (y - CENTER_POS[1]) / GAME_SCALE + FULL_H / 2)


PLAYER_AT = to_frame(340, 375)
ENEMY_AT = to_frame(960, 180)


def fx_fullbeam(t, rnd, pal='hyper', width=1.0, laser=False, start=PLAYER_AT, end=ENEMY_AT, band=False):
    """ためる → ビームが のびる → 相手で 爆発 → ほそく なって きえる。うしろの 画面は 帯の ように 暗く なる"""
    p = PAL[pal]
    W, H = FULL_W * SS, FULL_H * SS
    img = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    d = Pen(img)
    sx, sy = start[0] * SS, start[1] * SS
    ex, ey = end[0] * SS, end[1] * SS
    L = math.hypot(ex - sx, ey - sy)
    ux, uy = (ex - sx) / L, (ey - sy) / L       # すすむ 向き
    nx, ny = -uy, ux                            # よこ 向き
    # 口もと（モンスターの まんなかより 少し 相手より）から 出す
    mx, my = sx + ux * 40 * SS, sy + uy * 40 * SS
    L2 = math.hypot(ex - mx, ey - my)

    # ---- 背景の 暗い 帯（カットイン。band=True の ときだけ）----
    band_a = 0 if not band else 170 * min(1, t / 0.12) * fade(t, 0.8)
    bw = 150 * SS * (0.6 if laser else 1.0)
    far = 2000 * SS
    p1 = (sx - ux * far, sy - uy * far)
    p2 = (ex + ux * far, ey + uy * far)
    def quad(w):
        return [(p1[0] + nx * w, p1[1] + ny * w), (p2[0] + nx * w, p2[1] + ny * w),
                (p2[0] - nx * w, p2[1] - ny * w), (p1[0] - nx * w, p1[1] - ny * w)]
    if not band:
        band_a = 0
    band_img = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    bd = Pen(band_img)
    bd.polygon(quad(bw), fill=rgba((18, 8, 24), band_a))
    for side in (-1, 1):
        for k, off in enumerate((0.0, 14 * SS, 30 * SS)):
            w = bw - off
            a1 = (p1[0] + nx * w * side, p1[1] + ny * w * side)
            a2 = (p2[0] + nx * w * side, p2[1] + ny * w * side)
            bd.line([a1, a2], fill=rgba(p[2], band_a * (0.9 - 0.25 * k)), width=int((8 - 2 * k) * SS))
    # モンスターの まわりは 帯を うすく する（うつ 側・うける 側が 見える ように）
    arr = np.asarray(band_img).astype(np.float32)
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    keep = np.ones((H, W), np.float32)
    for cx, cy in ((sx, sy), (ex, ey)):
        dist = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2)
        keep = np.minimum(keep, 0.3 + 0.7 * np.clip((dist - 75 * SS) / (40 * SS), 0, 1))
    arr[:, :, 3] *= keep
    if band:
        img.alpha_composite(Image.fromarray(arr.astype(np.uint8), 'RGBA'))

    # ---- ためる ----
    if t < 0.3:
        c = min(1, t / 0.2)
        soft_disc(img, mx, my, (30 + 60 * c) * SS * width, p[1], 255 * (1 - max(0, t - 0.2) / 0.1))
        for i in range(10):
            ang = rnd.uniform(0, 2 * math.pi)
            dist = (1 - c) * 120 * SS + 10 * SS
            disc(d, mx + math.cos(ang) * dist, my + math.sin(ang) * dist, 5 * SS, rgba(p[0], 255 * c))

    # ---- ビーム本体 ----
    grow = ease_out(min(1, max(0, t - 0.12) / 0.16))
    thin = 1.0 if t < 0.75 else max(0.0, 1 - (t - 0.75) / 0.25)
    if grow > 0 and thin > 0:
        tipx, tipy = mx + (ex - mx) * grow, my + (ey - my) * grow
        steps = 40
        flick = 1 + 0.12 * math.sin(t * 60)
        layers = [(p[2], 1.0, 230), (p[1], 0.62, 255), (p[0], 0.28, 255)] if not laser else \
                 [(p[2], 1.0, 200), (p[1], 0.55, 255), (p[0], 0.25, 255)]
        base = (70 if not laser else 24) * SS * width * flick * thin
        for col, k, a in layers:
            top, bot = [], []
            for i in range(steps + 1):
                u = i / steps
                x = mx + (tipx - mx) * u
                y = my + (tipy - my) * u
                # 口もとは ほそく、すぐ ふとく なる。ふちは ぎざぎざ（レーザーは まっすぐ）
                wv = base * k * (0.55 + 0.45 * min(1, u * 6))
                if not laser:
                    wv *= 1 + 0.18 * math.sin(u * 40 - t * 70 + k * 3) + rnd.uniform(-0.06, 0.06)
                top.append((x + nx * wv, y + ny * wv))
                bot.append((x - nx * wv, y - ny * wv))
            d.polygon(top + bot[::-1], fill=rgba(col, a))
        # ながれる すじ
        for i in range(14):
            u = (rnd.uniform(0, 1) + t * 3) % 1.0
            if u > grow:
                continue
            off = rnd.uniform(-0.5, 0.5) * base
            x = mx + (ex - mx) * u + nx * off
            y = my + (ey - my) * u + ny * off
            line(d, (x, y), (x + ux * 60 * SS, y + uy * 60 * SS), rgba(p[0], 220 * thin), 4 * SS)
        # 口もとの ひかり
        soft_disc(img, mx, my, 60 * SS * width * thin, p[0], 230 * thin)

    # ---- 相手で 爆発 ----
    hit_t = 0.28
    if t > hit_t:
        v = (t - hit_t) / (1 - hit_t)
        a = 255 * fade(v, 0.55)
        soft_disc(img, ex, ey, (90 + 50 * math.sin(t * 30)) * SS * width * (1 - v * 0.4), p[1], a)
        soft_disc(img, ex, ey, 55 * SS * width * (1 - v * 0.5), p[0], a)
        ring(d, ex, ey, (40 + 220 * ease_out(v)) * SS, rgba(p[1], a * 0.8), (12 * (1 - v) + 2) * SS)
        star(d, ex, ey, (70 + 40 * math.sin(t * 40)) * SS * width * (1 - v * 0.6), rgba(p[0], a), 8, 0.25, t * 3)
        for i in range(18):
            ang = rnd.uniform(0, 2 * math.pi)
            dist = (20 + rnd.uniform(80, 200) * ease_out(v)) * SS
            disc(d, ex + math.cos(ang) * dist, ey + math.sin(ang) * dist, rnd.uniform(4, 9) * SS * (1 - v), rgba(p[rnd.randint(0, 2)], a))

    return glow(img, 10, 1.4)


def full_impact(img, d, rnd, ex, ey, v, p, size=1.0, t=0.0):
    """相手の 位置での 爆発（v … 0→1）"""
    a = 255 * fade(v, 0.55)
    soft_disc(img, ex, ey, (80 + 40 * math.sin(t * 30)) * SS * size * (1 - v * 0.4), p[1], a)
    soft_disc(img, ex, ey, 48 * SS * size * (1 - v * 0.5), p[0], a)
    ring(d, ex, ey, (30 + 190 * ease_out(v)) * SS * size, rgba(p[1], a * 0.8), (10 * (1 - v) + 2) * SS)
    star(d, ex, ey, (60 + 30 * math.sin(t * 40)) * SS * size * (1 - v * 0.6), rgba(p[0], a), 8, 0.25, t * 3)
    for i in range(14):
        ang = rnd.uniform(0, 2 * math.pi)
        dist = (20 + rnd.uniform(60, 170) * ease_out(v)) * SS * size
        disc(d, ex + math.cos(ang) * dist, ey + math.sin(ang) * dist, rnd.uniform(4, 8) * SS * (1 - v), rgba(p[rnd.randint(0, 2)], a))


def fx_fullwave(t, rnd, pal='blue', height=1.0, start=PLAYER_AT, end=ENEMY_AT):
    """じぶんの 足もとから なみが もりあがり、あいてまで おしよせて くだける"""
    p = PAL[pal]
    W, H = FULL_W * SS, FULL_H * SS
    img = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    d = Pen(img)
    sx, sy = start[0] * SS, start[1] * SS
    ex, ey = end[0] * SS, end[1] * SS
    L = math.hypot(ex - sx, ey - sy)
    ux, uy = (ex - sx) / L, (ey - sy) / L
    bx0, by0 = sx - ux * 60 * SS, sy - uy * 60 * SS + 40 * SS      # なみの うしろ（足もと）
    Lw = L + 60 * SS
    front = Lw * ease_in(min(1, max(0, t - 0.04) / 0.5)) + 10 * SS
    body_a = 235 * appear(t, 0.08) * fade(t, 0.62)
    Hmax = 150 * SS * height
    crest = 140 * SS

    def h_at(sv):
        tail = min(1, sv / (70 * SS))
        if sv > front:
            q = max(0.0, 1 - (sv - front) / (70 * SS))
            return Hmax * q * q * (3 - 2 * q)
        return Hmax * (0.45 + 0.55 * math.exp(-((sv - front) / crest) ** 2)) * tail

    deep = tuple(int(c * 0.6) for c in p[2])
    cols = (p[1], p[2], deep)
    for layer, k in enumerate((1.0, 0.8, 0.55)):
        top, bot = [], []
        n = 60
        for i in range(n + 1):
            sv = (front + 70 * SS) * i / n
            x = bx0 + ux * sv
            y = by0 + uy * sv
            h = h_at(sv) * k
            rip = math.sin(sv / (22 * SS) - t * 14 + layer) * 6 * SS * (h > 4)
            top.append((x, y - h + rip))
            bot.append((x, y + max(h * 0.35, 6 * SS) if h > 2 else y))
        d.polygon(top + bot[::-1], fill=rgba(cols[layer], body_a * (0.85 + 0.05 * layer)))
        if layer == 0:
            # なみの てっぺんの 白い あわ
            d.line(top, fill=rgba(p[0], body_a), width=int(9 * SS))
    # 先が まきこむ（白い 弧）
    if front < Lw + 20 * SS:
        cxw, cyw = bx0 + ux * front, by0 + uy * front - h_at(front) * 0.82
        rr = 40 * SS * height
        d.arc((cxw - rr, cyw - rr, cxw + rr, cyw + rr), start=180, end=360, fill=rgba(p[0], body_a), width=int(10 * SS))
        d.arc((cxw - rr * 0.6, cyw - rr * 0.6, cxw + rr * 0.6, cyw + rr * 0.6), start=200, end=380, fill=rgba(p[1], body_a), width=int(7 * SS))
    # しぶき（なみの 先）
    if front < Lw:
        fx_, fy_ = bx0 + ux * front, by0 + uy * front - Hmax
        for i in range(16):
            disc(d, fx_ + rnd.uniform(-50, 30) * SS, fy_ + rnd.uniform(-40, 50) * SS, rnd.uniform(5, 11) * SS, rgba(p[0], body_a))
    # あいてで くだける
    if t > 0.5:
        v = (t - 0.5) / 0.5
        full_impact(img, d, rnd, ex, ey, v, p, 1.1 * height, t)
        a = 255 * fade(v, 0.5)
        for i in range(26):
            ang = rnd.uniform(-math.pi, 0)
            sp = rnd.uniform(120, 260) * SS
            x = ex + math.cos(ang) * sp * v
            y = ey + math.sin(ang) * sp * v + 300 * SS * v * v
            r = rnd.uniform(6, 13) * SS * (1 - v * 0.5)
            d.ellipse((x - r * 0.7, y - r, x + r * 0.7, y + r), fill=rgba(p[rnd.randint(0, 1)], a))
    return glow(img, 8, 1.3)


def fx_fulltravel(t, rnd, kind='orb', pal='fire', size=1.0, count=1, start=PLAYER_AT, end=ENEMY_AT, notes=False):
    """じぶんの モンスターから あいてへ とんでいく（orb … たま／shard … とがった かけら／ring … おとの わ／wave … なみ）"""
    if kind == 'wave':
        return fx_fullwave(t, rnd, pal=pal, height=size, start=start, end=end)
    p = PAL[pal]
    W, H = FULL_W * SS, FULL_H * SS
    img = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    d = Pen(img)
    sx, sy = start[0] * SS, start[1] * SS
    ex, ey = end[0] * SS, end[1] * SS
    L = math.hypot(ex - sx, ey - sy)
    ux, uy = (ex - sx) / L, (ey - sy) / L
    nx, ny = -uy, ux
    mx, my = sx + ux * 40 * SS, sy + uy * 40 * SS     # 口もと
    ang = math.atan2(ey - my, ex - mx)
    FLY0, FLY1 = 0.08, 0.5                           # とんでいる あいだ
    hits = []

    if kind == 'ring':
        # おとの わ：口もとから 相手に むかって ひろがる 弧
        for j in range(5):
            u = (t - (0.04 + 0.08 * j)) / 0.42
            if u <= 0 or u > 1:
                continue
            r = 40 * SS + (L - 40 * SS) * u
            a = 255 * (1 - u * 0.6) * min(1, u * 5)
            span = math.degrees(0.42) * (1.2 - 0.4 * u)
            box = (mx - r, my - r, mx + r, my + r)
            deg = math.degrees(ang)
            d.arc(box, start=deg - span, end=deg + span, fill=rgba(p[j % 2], a), width=int((10 * size + 4) * SS))
        if notes:
            for i in range(6):
                u = (t * 1.3 + i / 6) % 1.0
                x = mx + (ex - mx) * u + nx * math.sin(u * 9 + i) * 40 * SS
                y = my + (ey - my) * u + ny * math.sin(u * 9 + i) * 40 * SS
                a = 255 * math.sin(u * math.pi) * fade(t, 0.8)
                r = 11 * SS
                col = rgba(p[i % 3], a)
                d.ellipse((x - r * 1.3, y - r, x + r * 1.3, y + r), fill=col)
                d.line([(x + r * 1.1, y), (x + r * 1.1, y - r * 4)], fill=col, width=4 * SS)
        if t > 0.4:
            hits.append((ex, ey, (t - 0.4) / 0.6, size * 0.8))
    else:
        for k in range(count):
            t0 = FLY0 + k * (0.06 if kind == 'orb' else 0.045)
            u = (t - t0) / (FLY1 - FLY0)
            spread = (k - (count - 1) / 2) * 34 * SS if count > 1 else 0
            tx, ty = ex + nx * spread * 0.8 + rnd.uniform(-10, 10) * SS * (count > 1), ey + ny * spread * 0.8
            if u <= 0:
                # でる まえ：口もとが ひかる
                if k == 0 and t < FLY0 + 0.02:
                    soft_disc(img, mx, my, (20 + 40 * t / FLY0) * SS * size, p[1], 220)
                continue
            if u < 1:
                uu = u ** 1.2
                if kind == 'orb':
                    # 少し 山なりに とぶ
                    cx, cy = (mx + tx) / 2, (my + ty) / 2 - 70 * SS
                    def at(q):
                        return ((1 - q) ** 2 * mx + 2 * (1 - q) * q * cx + q * q * tx,
                                (1 - q) ** 2 * my + 2 * (1 - q) * q * cy + q * q * ty)
                    for j in range(9, 0, -1):
                        q = max(0.0, uu - j * 0.035)
                        x2, y2 = at(q)
                        disc(d, x2, y2, (22 - j * 1.8) * size * SS, rgba(p[2], 170 - j * 16))
                    x, y = at(uu)
                    soft_disc(img, x, y, 44 * size * SS, p[1], 255)
                    disc(d, x, y, 18 * size * SS, rgba(p[0], 255))
                else:
                    x = mx + (tx - mx) * uu
                    y = my + (ty - my) * uu
                    Ls = 46 * size * SS
                    Wd = 12 * size * SS
                    pts = [(x + ux * Ls, y + uy * Ls), (x - nx * Wd, y - ny * Wd), (x - ux * Ls * 0.8, y - uy * Ls * 0.8), (x + nx * Wd, y + ny * Wd)]
                    line(d, (x - ux * Ls * 3, y - uy * Ls * 3), (x - ux * Ls * 0.6, y - uy * Ls * 0.6), rgba(p[2], 140), 5 * SS)
                    d.polygon(pts, fill=rgba(p[1], 255))
                    d.line([pts[0], pts[2]], fill=rgba(p[0], 255), width=4 * SS)
            else:
                hits.append((tx, ty, min(1, (u - 1) * (FLY1 - FLY0) / (1 - FLY1) * 1.0), size * (0.55 if count > 1 else 1.0)))

    for hx, hy, v, sz in hits:
        if 0 <= v <= 1:
            full_impact(img, d, random.Random(int(hx + hy)), hx, hy, v, p, sz, t)
    return glow(img, 9, 1.4)


# 画面を またいで とぶ 技（ID, ファイル名, 形, パレット, 大きさ, 数, おんぷ）
FULL_TRAVELS = [
    (420, 'fx_full_fireball',   'orb',   'fire',    0.8, 1, False),
    (422, 'fx_full_watershot',  'orb',   'blue',    0.9, 1, False),
    (426, 'fx_full_sludge',     'orb',   'poison',  1.0, 1, False),
    (428, 'fx_full_stars',      'orb',   'light',   0.5, 5, False),
    (430, 'fx_full_jewels',     'shard', 'jewel',   0.9, 6, False),
    (432, 'fx_full_pearl',      'orb',   'jewel',   1.0, 1, False),
    (434, 'fx_full_spiritball', 'orb',   'spirit',  1.1, 1, False),
    (436, 'fx_full_lightarrow', 'shard', 'light',   1.3, 4, False),
    (438, 'fx_full_darkball',   'orb',   'dark',    1.2, 1, False),
    (440, 'fx_full_sound',      'ring',  'sound',   0.7, 1, True),
    (442, 'fx_full_soundloud',  'ring',  'sound',   1.4, 1, False),
    (444, 'fx_full_karmaorb',   'orb',   'karma',   1.0, 1, False),
    (446, 'fx_full_iceshards',  'shard', 'ice',     1.0, 5, False),
    (448, 'fx_full_poisonsting', 'shard', 'poison', 0.8, 3, False),
    (450, 'fx_full_chiball',    'orb',   'blue',    1.3, 1, False),
    (452, 'fx_full_snowball',   'orb',   'ice',     1.0, 1, False),
    (454, 'fx_full_bluefire',   'orb',   'spirit',  0.9, 1, False),
    (456, 'fx_full_mud',        'orb',   'earth',   0.9, 1, False),
    (460, 'fx_full_wave',       'wave',  'blue',    1.0, 1, False),     # おおなみ
    (462, 'fx_full_tidal',      'wave',  'blue',    1.45, 1, False),    # タイダルウェイブ
    (464, 'fx_full_muddywave',  'wave',  'muddy',   0.9, 1, False),     # だくりゅう
    (466, 'fx_full_dragonwave', 'wave',  'dragon',  1.1, 1, False),     # ドラゴンウェーブ
    (468, 'fx_full_dreamwave',  'wave',  'illusion', 0.9, 1, False),    # ゆめのなみ
]


# ID, ファイル名, パレット, ふとさ, レーザーか（ほそく まっすぐ）
FULL_BEAMS = [
    (400, 'fx_fullbeam_normal', 'hyper',  1.0, False),
    (402, 'fx_fullbeam_fire',   'fire',   1.0, False),
    (404, 'fx_fullbeam_solar',  'light',  1.2, False),
    (406, 'fx_fullbeam_laser',  'laser',  1.0, True),
    (408, 'fx_fullbeam_jewel',  'jewel',  0.75, False),
    (410, 'fx_fullbeam_dragon', 'dragon', 0.9, False),
    (412, 'fx_fullbeam_ice',    'ice',    0.8, False),
    (414, 'fx_fullbeam_water',  'blue',   0.85, False),
    (424, 'fx_fullbeam_stream', 'blue',   0.45, False),     # みずでっぽう（ほそい 水の いきおい）
]
FULL_FRAMES = 16
FULL_FTIME = 4


def rect_fade(frame, px=24):
    """画面ぜんたいの コマは、ふちだけ すこし 透明に（はしの 切れめが 目だたない ように）"""
    arr = np.asarray(frame).astype(np.float32)
    h, w = arr.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    m = np.minimum(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy)) / px
    arr[:, :, 3] *= np.clip(m, 0, 1)
    return Image.fromarray(arr.astype(np.uint8), 'RGBA')


def build_full(entry):
    if len(entry) == 7:     # FULL_TRAVELS
        eid, name, kind, pal, size, count, notes = entry
        make = lambda t, a, b: fx_fulltravel(t, random.Random(eid), kind=kind, pal=pal, size=size, count=count, start=a, end=b, notes=notes)
    else:                   # FULL_BEAMS
        eid, name, pal, width, laser = entry
        make = lambda t, a, b: fx_fullbeam(t, random.Random(eid), pal=pal, width=width, laser=laser, start=a, end=b)
    outs = []
    for k, (suffix, a, b) in enumerate((('_a', PLAYER_AT, ENEMY_AT), ('_b', ENEMY_AT, PLAYER_AT))):
        rows = (FULL_FRAMES + FULL_COLS - 1) // FULL_COLS
        sheet = Image.new('RGBA', (FULL_W * FULL_COLS, FULL_H * rows), (0, 0, 0, 0))
        for i in range(FULL_FRAMES):
            t = i / (FULL_FRAMES - 1)
            f = make(t, a, b)
            f = rect_fade(f.resize((FULL_W, FULL_H), Image.LANCZOS))
            sheet.paste(f, ((i % FULL_COLS) * FULL_W, (i // FULL_COLS) * FULL_H))
        path = os.path.join(OUT_DIR, name + suffix + '.png')
        quantize(sheet).save(path, optimize=True)
        outs.append('%d,%s,%d,%d,%d,%d,%d,100,1,NORMAL,CENTER' % (eid + k, path.replace(os.sep, '/'), FULL_W, FULL_H, FULL_FRAMES, FULL_COLS, FULL_FTIME))
    return outs


def quantize(sheet):
    """ファイルを 小さく するため 256色に へらす（とうめい度は のこす）"""
    try:
        return sheet.quantize(colors=256, method=Image.Quantize.FASTOCTREE)
    except Exception:
        return sheet


def build(entry):
    eid, name, func, n, ftime, pos, directional, kw = entry
    frames = frames_of(func, n, seed=eid, **kw)
    frames = [soften_edges(f.resize((FRAME, FRAME), Image.LANCZOS)) for f in frames]
    outs = []
    variants = [('_a', 0), ('_b', 180)] if directional else [('', 0)]
    for k, (suffix, rot) in enumerate(variants):
        sheet = Image.new('RGBA', (FRAME * n, FRAME), (0, 0, 0, 0))
        for i, f in enumerate(frames):
            sheet.paste(f.rotate(rot) if rot else f, (i * FRAME, 0))
        path = os.path.join(OUT_DIR, name + suffix + '.png')
        quantize(sheet).save(path, optimize=True)
        outs.append((eid + k, path.replace(os.sep, '/'), n, ftime, pos))
    return outs


def csv_lines(results):
    lines = []
    for eid, path, n, ftime, pos in results:
        lines.append('%d,%s,%d,%d,%d,%d,%d,100,1,NORMAL,%s' % (eid, path, FRAME, FRAME, n, n, ftime, pos))
    return lines


if __name__ == '__main__':
    os.makedirs(OUT_DIR, exist_ok=True)
    only = [a for a in sys.argv[1:] if not a.startswith('--')]
    results = []
    for e in EFFECTS:
        if only and e[1] not in only:
            continue
        results += build(e)
        print('made', e[1])
    full_lines = []
    for e in LOOP_EFFECTS:
        if only and e[1] not in only:
            continue
        full_lines.append(build_loop(e))
        print('made', e[1])
    for e in FULL_BEAMS + FULL_TRAVELS:
        if only and e[1] not in only:
            continue
        full_lines += build_full(e)
        print('made', e[1])
    if '--csv' in sys.argv:
        print('\n'.join(csv_lines(results) + full_lines))
