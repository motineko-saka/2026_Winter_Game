# -*- coding: utf-8 -*-
"""あるく 音・マップ移動の 音・ストーリーの 効果音を 作る（音の 材料は make_se.py）

  python Tools/make_field_se.py            … まだ ない 音だけ 作る（さしかえた 音は 上書きしない）
  python Tools/make_field_se.py grass      … 名前を えらんで 作りなおす（あるく 音は grass で 6つとも）
  python Tools/make_field_se.py all        … ぜんぶ 作りなおす

  Data/Sound/SE/Step/<地面>_1〜6.wav   … あるく 音。どの チップが どの 音かは Data/Map/Mapcsv/FootStep.csv
  Data/Sound/SE/Field/<名前>.wav       … 扉・道・洞窟など。鳴らす ところは Scr/GameSystem/Object/Stage/FieldSound.cpp
  Data/Sound/SE/Event/<名前>.wav       … 台本の @se 名前 で 鳴る。どこに 入れるかは Tools/make_story_se.py
"""
import os
import sys

import numpy as np

import make_se as S
from make_se import SR, T, band, boom, bubbles, chimes, choir, crackle, dark, dream, echo, env, flame, ghost, gong, hi, hump, ice, leaf, metal, mix, note, one_pole, R, rise, roar, rocks, rumble, sand, semi, shine, splash, stare, sweep, thud, thunder, tune, water, whoosh, wind, zap

TAU = 2 * np.pi


def noise(r, d, lo, hicut, a=0.002, dec=0.03):
    """みじかい ざらざら（lo〜hicut の 高さ）"""
    t = T(d)
    x = hi(one_pole(r.standard_normal(len(t)), hicut), lo)
    return x / (x.std() + 1e-9) * 0.4 * env(t, a, dec)


def knock(f, d=0.1, dec=0.018, f2=None):
    """こつっ"""
    t = T(d)
    return np.sin(TAU * sweep(t, f * 1.3, f2 or f, 0.3)) * env(t, 0.001, dec)


def room(x, k=0.35):
    """ひろい へやの ひびき"""
    n = len(x) + int(0.35 * SR)
    out = np.zeros(n)
    out[:len(x)] = x
    for d, g in ((0.023, 0.5), (0.041, 0.42), (0.067, 0.34), (0.101, 0.26), (0.149, 0.2), (0.211, 0.13)):
        i = int(d * SR)
        out[i:i + len(x)] += one_pole(x, 2600) * g * k * 2
    return out


# ------------------------------------------------------------ あるく 音
# 本物の 足音と おなじ つくり：かかとが つく → 足の うらが ころがる → つま先で ける（重さの かかりかた）。
#   床が 鳴る 音は たくさんの ひびき（modes）、砂や 草は こまかい つぶ（grains）を かさねて 作る
HEEL, TOE = 0.004, 0.105        # かかと・つま先が つく 時間（秒）


def lowpass(x, cut, times=2):
    for _ in range(times):
        x = one_pole(x, cut)
    return x


def bandnoise(r, n, lo, hicut):
    """lo〜hicut の ざらざら（大きさ 1 に そろえる）"""
    x = hi(lowpass(r.standard_normal(n), hicut), lo)
    return x / (x.std() + 1e-9)


def weight(t, heel=1.0, roll=0.35, toe=0.5, soft=1.0):
    """足の 重さの かかりかた（soft が 大きいほど やわらかい 地面）"""
    def hit(at, a, d):
        u = t - at
        return np.where(u < 0, 0, np.minimum(1, np.maximum(u, 0) / a) * np.exp(-np.maximum(u - a, 0) / d))
    return heel * hit(HEEL, 0.002 * soft, 0.012 * soft) + roll * np.exp(-((t - 0.055) / 0.035) ** 2) + toe * hit(TOE, 0.004 * soft, 0.018 * soft)


def modes(r, d, freqs, decays, gains, dark=1.0, spread=0.03):
    """床や 板が たたかれて 鳴る ひびき。かかとと つま先で 2かい たたく"""
    n = int(d * SR)
    out = np.zeros(n)
    for at, g, hard in ((HEEL, 1.0, 1.0), (TOE, r.uniform(0.3, 0.5), 0.7)):
        k = int(at * SR)
        t = np.arange(n - k) / SR
        x = np.zeros(n - k)
        for f, dec, a in zip(freqs, decays, gains):
            f = f * r.uniform(1 - spread, 1 + spread)
            x += a * r.uniform(0.6, 1.2) * np.sin(TAU * f * t + r.uniform(0, TAU)) * np.exp(-t / (dec * r.uniform(0.8, 1.2)))
        # たたく 力は 一瞬では なく 2〜4ミリ秒 かかる（これが ないと 電子音に なる）
        w = int((0.0022 if hard == 1 else 0.004) * dark * SR)
        x = np.convolve(x, np.hanning(w + 2)[1:-1] / (w / 2))[:n - k]
        out[k:] += x * g
    return out


def grains(r, d, count, lo, hicut, when, size=(0.0006, 0.003), loud=1.6):
    """砂・小石・葉の つぶが こすれる 音。when(t) … つぶの おおさ（重さの かかりかた）"""
    n = int(d * SR)
    t = np.arange(n) / SR
    p = np.maximum(when(t), 0)
    p = p / p.sum()
    out = np.zeros(n + 2000)
    for at in r.choice(n, int(count), p=p):
        f = np.exp(r.uniform(np.log(lo), np.log(hicut)))
        dec = r.uniform(*size)
        m = max(16, int(dec * 6 * SR))
        u = np.arange(m) / SR
        # 1つぶ＝その 高さの みじかい ざらざら。大きい つぶは まれ
        g = (np.sin(TAU * f * u + r.uniform(0, TAU)) + 0.5 * r.standard_normal(m)) * np.exp(-u / dec) * np.minimum(1, u / 0.0002)
        out[at:at + m] += g * min(4.0, r.pareto(loud) + 0.15)
    return out[:n]


def unit(x):
    return x / (np.abs(x).max() + 1e-9)


def body(r, f=70, d=0.16, g=1.0, soft=1.0):
    """体の 重さの どすっ（とても ひくく、すぐ 消える）"""
    t = T(d)
    x = bandnoise(r, len(t), 30, f * 2.2) * 0.45 * weight(t, 1, 0.3, 0.35, 1.5 * soft)
    u = np.maximum(0, t - HEEL)
    return g * (x + 0.7 * np.sin(TAU * (f * u + 0.35 * (1 - np.exp(-u * 60)))) * np.exp(-u / (0.022 * soft)) * np.minimum(1, u / 0.004))


def scuff(r, d, lo, hicut, heel, roll, toe, soft=1.0):
    """くつぞこが こすれる 音"""
    t = T(d)
    flutter = 1 + 0.5 * lowpass(r.standard_normal(len(t)), 45, 1) / 0.04
    return bandnoise(r, len(t), lo, hicut) * 0.4 * weight(t, heel, roll, toe, soft) * np.clip(flutter, 0.2, 2.2)


def space(r, x, size, wet, dull=2600):
    """まわりの ひびき（へや・洞窟）。ざらざらの のこりを かさねる"""
    n = int(size * SR)
    t = np.arange(n) / SR
    ir = lowpass(r.standard_normal(n), dull, 1) * np.exp(-t * 6.9 / size) * np.minimum(1, t / 0.006)
    for at in (0.011, 0.019, 0.031, 0.047):
        ir[int(at * SR)] += r.uniform(1.2, 2.2) * np.exp(-at * 12)
    m = len(x) + n
    y = np.fft.irfft(np.fft.rfft(x, m) * np.fft.rfft(ir, m), m)
    out = np.zeros(m)
    out[:len(x)] = x
    return out + y * wet * np.sqrt((x ** 2).sum() / ((y ** 2).sum() + 1e-12))


def step_grass(r, p):
    t = T(0.24)
    swish = bandnoise(r, len(t), 1300 * p, 4800) * 0.32 * (0.9 * np.exp(-((t - 0.035) / 0.026) ** 2) + 0.55 * np.exp(-((t - 0.125) / 0.034) ** 2))
    blades = grains(r, 0.24, 130, 1400 * p, 6000, lambda t: weight(t, 1, 0.9, 0.8, 3), (0.0005, 0.002))
    return mix((0, 0.9, swish), (0, 0.45, unit(blades)), (0, 0.55, body(r, 62, g=1, soft=1.4)), (0, 0.25, scuff(r, 0.2, 250, 900, 0.6, 0.5, 0.4, 2)))


def step_tall(r, p):
    d = 0.42
    t = T(d)
    x = np.zeros(len(t))
    for _ in range(6):                                  # 葉の たばが 足に あたって しなる
        c, w = r.uniform(0.03, 0.27), r.uniform(0.018, 0.05)
        f = r.uniform(900, 2600) * p
        x += bandnoise(r, len(t), f, f * r.uniform(1.8, 3.0)) * np.exp(-((t - c) / w) ** 2) * r.uniform(0.15, 0.4)
    snaps = grains(r, d, 190, 1200 * p, 6500, lambda t: hump(t, 0.35) + 0.05, (0.0006, 0.003), 1.4)
    return mix((0, 1.0, x), (0, 0.6, unit(snaps)), (0.02, 0.4, body(r, 60, soft=1.5)))


def step_dirt(r, p):
    grit = grains(r, 0.22, 85, 500 * p, 3800, lambda t: weight(t, 1, 0.5, 0.8, 1.6), (0.0008, 0.0035), 1.5)
    return mix((0, 0.6, body(r, 84 * p, soft=1.1)), (0, 0.7, unit(grit)), (0, 0.65, scuff(r, 0.22, 220 * p, 1900, 1.0, 0.45, 0.55, 1.6)))


def step_sand(r, p):
    d = 0.34
    fine = grains(r, d, 900, 1500 * p, 6500, lambda t: np.exp(-((t - 0.05) / 0.04) ** 2) + 0.75 * np.exp(-((t - 0.165) / 0.055) ** 2), (0.0003, 0.0011), 2.4)
    t = T(d)
    slide = bandnoise(r, len(t), 500 * p, 3000) * 0.3 * (0.8 * np.exp(-((t - 0.055) / 0.04) ** 2) + 0.6 * np.exp(-((t - 0.17) / 0.055) ** 2))
    return mix((0, 0.6, unit(fine)), (0, 0.95, slide), (0, 0.5, body(r, 58, soft=1.9)))


def step_stone(r, p):
    click = modes(r, 0.16, [x * p for x in (310, 640, 1080, 1730, 2650, 3900)], (0.010, 0.008, 0.006, 0.0045, 0.003, 0.002), (0.8, 1, 0.9, 0.7, 0.45, 0.25), spread=0.08)
    grit = grains(r, 0.2, 22, 1500, 6000, lambda t: weight(t, 0.6, 1, 1), (0.0004, 0.0016), 1.6)
    return space(r, mix((0, 0.8, unit(click)), (0, 0.5, body(r, 100 * p, soft=0.7)), (0, 0.4, scuff(r, 0.2, 700, 4200, 1.0, 0.22, 0.5)), (0, 0.16, unit(grit))), 0.16, 0.22)


def step_wood(r, p):
    board = modes(r, 0.3, [x * p for x in (118, 187, 263, 371, 498, 690, 940, 1370)], (0.042, 0.036, 0.030, 0.022, 0.017, 0.012, 0.008, 0.005), (0.45, 0.7, 0.85, 0.95, 0.85, 0.65, 0.45, 0.3), dark=1.0, spread=0.06)
    x = mix((0, 1.0, unit(board)), (0, 0.36, body(r, 80 * p, soft=1.0)), (0, 0.42, scuff(r, 0.2, 500, 3400, 1.0, 0.2, 0.45)))
    if r.random() < 0.34:                               # ときどき 板が きしむ
        t = T(0.13)
        f = np.cumsum((190 + 130 * t / t[-1]) * p * (1 + 0.05 * r.standard_normal())) / SR
        pulse = np.maximum(0, np.sin(TAU * f)) ** 8
        x = mix((0, 1, x), (0.06, 0.16, unit(hi(lowpass(pulse, 1500, 1), 350)) * hump(t, 0.4)))
    return space(r, x, 0.2, 0.2, 1800)


def step_tile(r, p):
    heel = modes(r, 0.14, [x * p for x in (420, 980, 1650, 2480, 3560, 4900)], (0.008, 0.007, 0.0055, 0.004, 0.003, 0.002), (0.6, 1, 1, 0.8, 0.5, 0.3), dark=0.8, spread=0.07)
    return space(r, mix((0, 0.9, unit(heel)), (0, 0.5, body(r, 96 * p, soft=0.6)), (0, 0.28, scuff(r, 0.18, 1200, 5500, 1, 0.15, 0.5))), 0.5, 0.34, 3000)


def step_carpet(r, p):
    return mix((0, 1.0, body(r, 66 * p, soft=1.6)), (0, 0.6, lowpass(scuff(r, 0.24, 120, 900, 1, 0.6, 0.6, 2.6), 800, 1)), (0, 0.10, scuff(r, 0.24, 1500, 4000, 0.5, 0.8, 0.8, 3)))


def step_snow(r, p):
    """ぎゅっ：雪の つぶが つぶれながら つまって いく"""
    d = 0.36
    t = T(d)
    press = 0.9 * np.exp(-((t - 0.06) / 0.042) ** 2) + 0.7 * np.exp(-((t - 0.185) / 0.05) ** 2)
    pack = grains(r, d, 420, 500 * p, 3200, lambda t: 0.9 * np.exp(-((t - 0.06) / 0.042) ** 2) + 0.7 * np.exp(-((t - 0.185) / 0.05) ** 2), (0.0008, 0.003), 1.7)
    rate = np.cumsum(150 + 260 * t / d + 30 * lowpass(r.standard_normal(len(t)), 60, 1) / 0.04) / SR
    squeak = np.maximum(0, np.sin(TAU * rate)) ** 5 * bandnoise(r, len(t), 600 * p, 1900)
    return mix((0, 0.75, unit(pack)), (0, 0.45, unit(squeak * press)), (0, 0.35, bandnoise(r, len(t), 350, 2400) * 0.35 * press), (0, 0.45, body(r, 56, soft=1.9)))


def step_ice(r, p):
    hard = modes(r, 0.24, [x * p for x in (520, 1240, 2100, 3180, 4420, 5900)], (0.016, 0.016, 0.013, 0.010, 0.007, 0.004), (0.7, 0.9, 0.8, 0.55, 0.35, 0.2), dark=0.9, spread=0.08)
    cracks = grains(r, 0.24, 16, 1800, 7000, lambda t: weight(t, 0.5, 1, 1.2), (0.0005, 0.003), 1.2)
    return space(r, mix((0, 0.75, unit(hard)), (0, 0.6, body(r, 88, soft=0.7)), (0, 0.3, unit(cracks)), (0, 0.22, scuff(r, 0.2, 2200, 6500, 0.5, 0.7, 0.8))), 0.4, 0.25, 3600)


def step_cave(r, p):
    rock = modes(r, 0.16, [x * p for x in (240, 520, 890, 1480, 2300)], (0.012, 0.010, 0.007, 0.005, 0.003), (1, 0.9, 0.7, 0.45, 0.25), spread=0.1)
    gravel = grains(r, 0.26, 55, 700 * p, 4200, lambda t: weight(t, 1, 0.6, 1.1, 1.4), (0.0008, 0.004), 1.3)
    return space(r, mix((0, 0.5, unit(rock)), (0, 0.75, unit(gravel)), (0, 0.8, body(r, 80 * p, soft=0.9)), (0, 0.45, scuff(r, 0.24, 350, 2600, 1, 0.4, 0.7, 1.3))), 1.0, 0.5, 1900)


def step_water(r, p):
    d = 0.42
    t = T(d)
    slap = bandnoise(r, len(t), 500 * p, 4200) * 0.4 * (np.exp(-np.maximum(0, t - 0.008) / 0.03) * np.minimum(1, t / 0.006) + 0.5 * np.exp(-((t - 0.17) / 0.05) ** 2))
    drops = np.zeros(len(t) + 4000)
    for _ in range(26):                                 # あわと しずく：小さい ほど 高い 音（ほんものの あわと おなじ しくみ）
        size = r.uniform(0.0011, 0.0055)
        f = 3.26 / size
        u = np.arange(int(r.uniform(0.012, 0.04) * SR)) / SR
        k = int(min(0.36, abs(r.normal(0.07, 0.085))) * SR)
        drops[k:k + len(u)] += np.sin(TAU * f * (u + 2.2 * u * u)) * np.exp(-u * r.uniform(90, 220)) * np.minimum(1, u / 0.001) * size * 220 * r.uniform(0.4, 1)
    slosh = lowpass(r.standard_normal(len(t)), 420, 2)
    slosh = slosh / slosh.std() * 0.35 * np.exp(-((t - 0.09) / 0.07) ** 2)
    return mix((0, 0.8, slap), (0, 0.45, unit(drops)), (0, 0.7, slosh), (0, 0.4, body(r, 60, soft=1.6)))


def step_metal(r, p):
    plate = modes(r, 0.5, [x * p for x in (148, 263, 417, 596, 873, 1190, 1640, 2270, 3080, 4150)], (0.09, 0.085, 0.07, 0.06, 0.05, 0.042, 0.033, 0.024, 0.016, 0.010), (0.3, 0.5, 0.75, 0.85, 0.8, 0.7, 0.55, 0.42, 0.28, 0.16), dark=0.8, spread=0.05)
    return space(r, mix((0, 0.75, unit(plate)), (0, 0.4, body(r, 88 * p, soft=0.8)), (0, 0.4, scuff(r, 0.2, 900, 4500, 1, 0.2, 0.5))), 0.5, 0.25, 2200)


def step_swim(r, p):
    d = 0.75
    t = T(d)
    flow = bandnoise(r, len(t), 250 * p, 1500) * 0.35 * hump(t, 0.35) * (1 + 0.35 * lowpass(r.standard_normal(len(t)), 12, 1) / 0.02 * 0.5).clip(0.3, 1.8)
    foam = grains(r, d, 320, 1500, 5500, lambda t: hump(t, 0.45) + 0.02, (0.0006, 0.002), 2.0)
    return mix((0, 1.0, flow), (0, 0.28, unit(foam)), (0.05, 0.45, step_water(r, p * 0.8)))


VARIANTS = 6            # 1つの 地面に 6しゅるい。ゲームでは つづけて おなじ ものが 出ない ように えらぶ（FieldSound.cpp の STEP_VARIANTS）
STEP = {                # 地面: (大きさ, 作りかた)
    'grass': (0.5, step_grass), 'tall': (0.72, step_tall), 'dirt': (0.52, step_dirt), 'sand': (0.5, step_sand), 'stone': (0.5, step_stone), 'wood': (0.58, step_wood), 'tile': (0.5, step_tile),
    'carpet': (0.4, step_carpet), 'snow': (0.6, step_snow), 'ice': (0.5, step_ice), 'cave': (0.55, step_cave), 'water': (0.6, step_water), 'metal': (0.5, step_metal), 'swim': (0.55, step_swim),
}


def flap(r, p=1.0):
    return mix((0, 1, whoosh(r, p * 0.55, 0.2)), (0.04, 0.5, np.sin(TAU * sweep(T(0.14), 120 * p, 60 * p)) * hump(T(0.14), 0.3)))


def bell(f, d=1.4):
    """カネ"""
    t = T(d)
    return sum(np.sin(TAU * f * k * t) * np.exp(-t * g) * a for k, g, a in ((0.5, 1.6, 0.5), (1, 2.2, 0.8), (1.19, 3.2, 0.4), (1.5, 4, 0.3), (2, 4.5, 0.45), (2.74, 7, 0.25), (4.1, 11, 0.15))) * np.minimum(1, t / 0.003)


def creak(r, p, d):
    """ぎぃ"""
    t = T(d)
    f = (90 + 70 * np.sin(np.pi * t / d)) * p
    x = np.sign(np.sin(TAU * np.cumsum(f) / SR)) * (0.6 + 0.4 * np.sin(TAU * 13 * t))
    return (hi(one_pole(x, 1500 * p), 500) * 1.3) * hump(t, 0.5)


def door():
    r = R(41)
    return mix((0, 0.8, knock(1700, 0.04, 0.006)), (0.03, 0.6, knock(900, 0.05, 0.01)), (0.05, 0.35, creak(r, 1.6, 0.2)), (0.05, 0.4, whoosh(r, 0.7, 0.26)))


def door_close():
    r = R(42)
    return mix((0, 0.3, whoosh(r, 0.7, 0.16)), (0.12, 1.0, knock(150, 0.18, 0.04)), (0.12, 0.5, noise(r, 0.06, 500, 2600, 0.001, 0.015)), (0.17, 0.5, knock(1500, 0.04, 0.006)))


def stairs():
    r = R(43)
    return mix(*[(i * 0.105, 0.9 - i * 0.1, STEP['wood'][1](r, 1.0 + i * 0.09)) for i in range(5)])


def notes(seq, kind='bell', f=523.25, vol=0.5):
    """(はじまり, 音の高さ(半音), ながさ) の ならび"""
    return mix(*[(s, vol, note(semi(f, n), d, kind)) for s, n, d in seq])


def fanfare(seq, last, f=523.25):
    """みじかい ファンファーレ：seq ＝ かけあがる 音、last ＝ さいごの 和音"""
    parts = [(s, 0.55, note(semi(f, n), d, 'brass')) for s, n, d in seq] + [(s, 0.25, note(semi(f, n + 12), d)) for s, n, d in seq]
    s = last[0]
    parts += [(s, 0.38, note(semi(f, n), 1.0, 'brass')) for n in last[1]] + [(s, 0.25, chimes(R(5), 1.0, 8, scale=(0, 4, 7, 12, 16, 19, 24), f=f * 2, gap=0.045, d=0.8))]
    return mix(*parts)


FIELD = {
    # マップ移動
    'door': (0.7, door), 'door_close': (0.6, door_close), 'stairs': (0.7, stairs),
    'road': (0.6, lambda: mix((0, 0.9, wind(R(44), 1.2, 0.75, 0.8)), (0.05, 0.35, whoosh(R(44), 0.8, 0.5, True)))),                                                  # となりの 道・町へ：さわやかな 風
    'cave': (0.8, lambda: mix((0, 0.8, wind(R(45), 0.42, 0.95, 0.7)), (0.05, 0.6, rumble(R(45), 0.8, 0.8)), (0.62, 0.35, echo(note(1480, 0.2), 0.13, 0.5, 3)))),       # 洞窟：ごおお…… ぴちょん
    'palace': (0.95, lambda: mix((0, 0.8, knock(95, 0.3, 0.07)), (0.05, 0.6, creak(R(46), 0.7, 0.55)), (0.1, 0.5, rumble(R(46), 1.0, 0.6)), (0.5, 0.5, choir(R(46), 0.75, 0.8)))),      # 宮殿の 大きな 扉
    'chapel': (0.7, lambda: mix((0, 0.5, door()), (0.2, 0.9, bell(392, 1.5)))),                                                                                        # 聖堂の カネ
    'shop': (0.65, lambda: mix((0, 0.5, door()), (0.14, 0.5, note(2093, 0.4)), (0.22, 0.5, note(1661, 0.4)), (0.31, 0.45, note(2093, 0.5)))),                        # お店：からんころん
    'quicksand': (0.8, lambda: mix((0, 1, sand(R(47), 0.7, 0.7)), (0.05, 0.6, rise(R(47), 0.8, 0.55, False)))),                                                        # 流砂に のまれる
    'warp': (0.75, lambda: mix((0, 0.7, rise(R(48), 1.4, 0.4)), (0.02, 0.5, chimes(R(48), 1.3, 9, gap=0.035)), (0.1, 0.5, shine(R(48), 1.1, 0.6)))),                   # 転移陣
    'fly': (0.9, lambda: mix(*[(i * 0.23, 0.95 - i * 0.07, flap(R(49 + i), 1 + i * 0.05)) for i in range(4)], (0.55, 0.6, wind(R(49), 1.3, 0.9, 0.8)))),              # そらをとぶ
    'town': (0.55, lambda: notes(((0, 7, 0.5), (0.11, 12, 0.5), (0.22, 16, 0.9)), f=523.25)),                                                                          # 町に ついた：ぽろろん
    'town_first': (0.9, lambda: fanfare(((0, 0, 0.14), (0.13, 4, 0.14), (0.26, 7, 0.14), (0.39, 12, 0.3), (0.62, 9, 0.16), (0.76, 14, 0.2)), (0.93, (4, 7, 12, 16)), 392)),  # はじめての 町
    'locked': (0.7, lambda: mix(*[(i * 0.09, 0.8, mix((0, 0.8, knock(420, 0.06, 0.012)), (0.01, 0.6, knock(1300, 0.04, 0.008)), (0, 0.4, noise(R(i), 0.05, 1500, 5000, 0.001, 0.01)))) for i in (0, 1, 3)])),
    # うごき
    'jump': (0.5, lambda: np.sin(TAU * sweep(T(0.2), 260, 620, 0.7)) * hump(T(0.2), 0.3)),
    'land': (0.6, lambda: mix((0, 1, knock(110, 0.14, 0.035)), (0, 0.6, noise(R(50), 0.1, 500, 2800, 0.002, 0.025)))),
    'slide': (0.5, lambda: mix((0, 0.8, hi(whoosh(R(51), 1.5, 0.5), 900)), (0, 0.25, shine(R(51), 1.8, 0.45)))),
    'surf_on': (0.85, lambda: mix((0, 0.7, splash(R(52), 0.9, 1)), (0.1, 0.5, bubbles(R(52), 1, 0.5, 1.4)))),
    'surf_off': (0.6, lambda: mix((0, 0.8, splash(R(53), 1.2, 0)), (0.12, 0.4, STEP['sand'][1](R(53), 1)))),
    # 頭の 上の ふきだし（@emote）
    'emote_surprise': (0.7, lambda: mix((0, 0.8, note(1175, 0.1, 'chip')), (0.07, 0.9, note(1760, 0.22, 'chip')))),
    'emote_question': (0.6, lambda: mix((0, 0.8, note(740, 0.12, 'chip')), (0.11, 0.8, note(1109, 0.22, 'chip')))),
    'emote_happy': (0.6, lambda: notes(((0, 7, 0.2), (0.09, 11, 0.2), (0.18, 14, 0.35)), 'soft', 659, 0.7)),
    'emote_dots': (0.5, lambda: mix(*[(i * 0.16, 0.8, knock(520, 0.08, 0.02)) for i in range(3)])),
}


def color(n):
    return lambda: mix((0, 0.6, note(semi(523.25, n), 0.5)), (0, 0.4, note(semi(261.6, n), 0.35, 'soft')), (0, 0.4, STEP['tile'][1](R(60), 1)))


EVENT = {
    'shutter': (0.95, lambda: mix((0, 0.6, S.motor(R(61), 0.8, 0.35)), (0.28, 1.0, metal(R(61), 0.45, 1)), (0.28, 0.8, boom(R(61), 1.1, 0.3)), (0.36, 0.5, metal(R(62), 0.7, 0.5)))),
    'switch': (0.7, lambda: mix((0, 0.9, knock(950, 0.05, 0.008)), (0.06, 0.7, knock(620, 0.06, 0.012)), (0.11, 0.35, note(1319, 0.18, 'chip')))),
    'unlock': (0.7, lambda: mix((0, 0.7, knock(1500, 0.05, 0.008)), (0.08, 0.5, metal(R(63), 3.2, 0)[:int(0.1 * SR)]), (0.17, 1.0, knock(780, 0.08, 0.014)), (0.18, 0.4, knock(240, 0.1, 0.02)))),
    'locked': FIELD['locked'],
    'stone_door': (0.95, lambda: mix((0, 1.1, rumble(R(64), 1.0, 1.6)), (0, 0.5, rocks(R(64), 0.6, 1.3, 1)), (1.3, 0.9, boom(R(64), 0.9, 0.5)))),
    'quake': (1.0, lambda: mix((0, 1.3, rumble(R(65), 0.8, 1.7)), (0.1, 0.7, boom(R(65), 0.7, 1)), (0.7, 0.6, boom(R(66), 0.6, 1)))),
    'sandglass': (0.8, lambda: mix((0, 0.5, knock(330, 0.1, 0.02)), (0.06, 1, sand(R(67), 0.9, 0.9)), (0.5, 0.35, rumble(R(67), 1, 0.6)))),
    'quicksand': FIELD['quicksand'],
    'water_level': (0.9, lambda: mix((0, 0.9, rumble(R(68), 0.9, 1.3)), (0.2, 0.8, water(R(68), 0.7, 1.0)), (0.3, 0.4, bubbles(R(68), 0.8, 0.8, 1.2, True)))),
    'pot_boom': (0.95, lambda: mix((0, 0.5, bubbles(R(69), 1.0, 0.3, 2)), (0.28, 1, boom(R(69), 1.3, 0.5)), (0.34, 0.5, metal(R(69), 1.2, 0.5)))),
    'cook': (0.65, lambda: mix((0, 0.6, splash(R(70), 1.4, 0)), (0.06, 0.8, hi(flame(R(70), 1.8, 0.7), 1500)), (0.1, 0.5, bubbles(R(70), 0.9, 0.6, 1.2)))),
    'wrong': (0.75, lambda: mix((0, 0.8, note(233, 0.22, 'chip')), (0.17, 0.9, note(175, 0.45, 'chip')))),
    'curtain': (0.75, lambda: mix((0, 0.8, whoosh(R(71), 0.9, 0.7, True)), (0.1, 0.4, S.chain(R(71), 1.6, 0.5)), (0.35, 0.5, notes(((0, 0, 0.3), (0.08, 4, 0.3), (0.16, 7, 0.3), (0.24, 12, 0.7)), f=784)))),
    'dance_yellow': (0.65, color(0)), 'dance_green': (0.65, color(4)), 'dance_red': (0.65, color(7)), 'dance_blue': (0.65, color(12)),
    'lightning': (1.0, lambda: mix((0, 1.0, thunder(R(72), 1.3, 1)), (0, 0.6, hi(noise(R(72), 0.5, 1500, 9000, 0.001, 0.12), 900)))),
    'spark': (0.6, lambda: mix((0, 0.8, zap(R(73), 1.6, 0.2)), (0.25, 0.6, zap(R(74), 1.9, 0.14)), (0.45, 0.4, zap(R(75), 1.4, 0.2)))),
    'big_wave': (1.0, lambda: mix((0, 0.8, water(R(76), 0.6, 0.9)), (0.35, 1.1, splash(R(76), 0.7, 1)), (0.35, 0.6, boom(R(76), 0.9, 0.4)))),
    'calm_wave': (0.55, lambda: mix((0, 0.9, band(R(77), T(1.4), 500, 1500, 0.8) * hump(T(1.4), 0.4)), (0.5, 0.3, shine(R(77), 0.8, 0.8)))),
    'hammer': (0.85, lambda: mix(*[(i * 0.2, 0.9, metal(R(78 + i), 1.7 + i * 0.06, 0)) for i in range(3)])),
    'hammer_far': (0.45, lambda: room(one_pole(mix(*[(i * 0.42, 0.9, metal(R(81 + i), 1.7, 0)) for i in range(2)]), 1800), 0.7)),
    'taiko': (1.0, lambda: mix((0, 1, thud(R(83), 0.8, 1)), (0.32, 0.8, thud(R(83), 0.95, 0.8)), (0.47, 1.1, thud(R(83), 0.75, 1)), (0.47, 0.5, boom(R(83), 0.9, 0.3)))),
    'swirl': (0.75, lambda: mix((0, 0.9, wind(R(84), 1.3, 1.1, 3.5)), (0.1, 0.5, rise(R(84), 1.2, 0.9)))),
    'swamp': (0.75, lambda: mix((0, 1, bubbles(R(85), 0.6, 1.1, 1.4, True)), (0.1, 0.4, rumble(R(85), 0.9, 0.9)))),
    'ice_crack': (0.9, lambda: mix((0, 0.9, crackle(R(86), 1.6, 0.25, 2)), (0.22, 1.0, ice(R(86), 0.9, 0.6)), (0.22, 0.5, metal(R(86), 3.0, 0)), (0.25, 0.5, rocks(R(86), 1.6, 0.35, 0.3)))),
    'cold_wind': (0.65, lambda: mix((0, 0.9, wind(R(87), 1.5, 1.2, 1.6)), (0.2, 0.3, ice(R(87), 1.2, 0.7)))),
    'spring_wind': (0.6, lambda: mix((0, 0.8, wind(R(88), 1.1, 1.2, 0.9)), (0.2, 0.35, chimes(R(88), 1.0, 7, scale=(0, 2, 4, 7, 9, 12, 14), gap=0.11)))),
    'fire': (0.7, lambda: mix((0, 1, flame(R(89), 1.0, 1.1)), (0, 0.4, crackle(R(89), 0.9, 1.0, 1)))),
    'dark_fire': (1.0, lambda: mix((0, 0.9, dark(R(90), 0.9, 1.4)), (0.05, 0.9, flame(R(90), 0.6, 1.3)), (0.1, 0.5, boom(R(90), 0.7, 0.8)))),
    'light': (0.75, lambda: mix((0, 0.8, shine(R(91), 1.0, 1.3)), (0.05, 0.5, chimes(R(91), 1.0, 10, gap=0.07, d=0.8)), (0, 0.4, choir(R(91), 1.0, 1.2)))),
    'glint': (0.6, lambda: chimes(R(92), 2.0, 5, scale=(0, 7, 12, 19, 24), gap=0.03, d=0.9)),
    'appear': (0.95, lambda: mix((0, 0.8, rise(R(93), 0.9, 0.35)), (0.3, 1.0, boom(R(93), 0.9, 0.6)), (0.3, 0.5, stare(R(93), 0.9)), (0.34, 0.4, shine(R(93), 0.9, 0.7)))),
    'ghost': (0.75, lambda: mix((0, 0.9, ghost(R(94), 1.0, 1.1)), (0.1, 0.3, dream(R(94), 0.8, 0.9)))),
    'roar': (1.0, lambda: mix((0, 1.0, echo(roar(R(95), 0.75, 1.0), 0.14, 0.4, 2)), (0, 0.6, rumble(R(95), 0.9, 1.0)))),
    'vanish': (0.65, lambda: mix((0, 0.7, rise(R(96), 1.1, 0.8, False)), (0, 0.5, chimes(R(96), 1.2, 10, False, gap=0.07)), (0.1, 0.4, whoosh(R(96), 0.8, 0.7)))),
    'run_away': (0.7, lambda: mix(*[(i * 0.085, 0.95 - i * 0.085, STEP['dirt'][1](R(97 + i), 1.2 + 0.1 * (i % 2))) for i in range(10)], (0, 0.35, whoosh(R(97), 1.1, 0.45)))),
    'sleep': (0.65, lambda: mix((0, 0.8, tune(R(98), 1, (12, 9, 7, 4, 0), 'soft', 440, 0.24, 0.55)), (0.2, 0.3, dream(R(98), 0.7, 1.2)))),
    'scream': (0.8, lambda: mix((0, 0.9, stare(R(99), 1.5)), (0.12, 0.6, stare(R(99), 1.6)), (0, 0.5, thud(R(99), 0.9, 1)))),
    'treasure': (0.9, lambda: fanfare(((0, 0, 0.12), (0.11, 0, 0.12), (0.22, 5, 0.12), (0.33, 9, 0.22)), (0.5, (5, 9, 12, 17)), 440)),
    'partner': (0.85, lambda: fanfare(((0, 4, 0.14), (0.13, 7, 0.14), (0.26, 12, 0.2), (0.43, 11, 0.12), (0.54, 14, 0.14)), (0.68, (7, 12, 16, 19)), 392)),
    'victory': (0.95, lambda: fanfare(((0, 7, 0.16), (0.16, 7, 0.1), (0.26, 7, 0.1), (0.36, 12, 0.3), (0.62, 10, 0.16), (0.78, 12, 0.2)), (0.98, (4, 7, 12, 16, 19)), 349)),
    'eat': (0.6, lambda: mix(*[(i * 0.13, 0.8, mix((0, 0.8, knock(300 + 60 * (i % 2), 0.08, 0.018)), (0, 0.5, noise(R(i), 0.07, 800, 3500, 0.004, 0.02)))) for i in range(4)], (0.56, 0.5, note(1319, 0.3)))),
    'hot_spring': (0.65, lambda: mix((0, 0.8, splash(R(100), 1.0, 0.4)), (0.1, 0.7, bubbles(R(100), 0.9, 0.9, 1.2)), (0.3, 0.3, chimes(R(100), 0.8, 5, gap=0.12)))),
    'berry': (0.65, lambda: mix((0, 0.9, leaf(R(101), 1.1, 0.35)), (0.28, 0.6, np.sin(TAU * sweep(T(0.1), 900, 1500)) * hump(T(0.1), 0.2)))),
    'mirror': (0.7, lambda: mix((0, 0.6, ice(R(102), 1.3, 0.4)), (0.1, 0.7, ghost(R(102), 0.8, 1.1)))),
    'evil': (0.8, lambda: mix((0, 0.9, dark(R(103), 1.0, 1.1)), (0.1, 0.5, gong(R(103), 0.9, 0.5)))),
    'hatch': (0.85, lambda: mix((0, 0.8, crackle(R(104), 1.2, 0.12, 3)), (0.25, 0.9, crackle(R(105), 1.3, 0.16, 3)), (0.5, 0.6, chimes(R(104), 1.2, 9, gap=0.04)), (0.5, 0.5, shine(R(104), 1.2, 0.8)))),
    'morning': (0.55, lambda: mix(*[(s, 0.6, np.sin(TAU * sweep(T(d), a, b)) * hump(T(d), 0.3)) for s, a, b, d in ((0, 3200, 4200, 0.07), (0.1, 3300, 4400, 0.07), (0.2, 4300, 3000, 0.12), (0.55, 3000, 4000, 0.07), (0.65, 4200, 2900, 0.13), (0.95, 3400, 4500, 0.06), (1.04, 3400, 4500, 0.06), (1.13, 4400, 3100, 0.12))])),
}


def main(args):
    n = 0
    for d in ('Step', 'Field', 'Event'):
        os.makedirs(S.OUT + d, exist_ok=True)

    def want(name, path):
        return (args and (args[0] == 'all' or name in args)) or (not args and not os.path.exists(path))
    for i, (name, (level, f)) in enumerate(STEP.items()):
        for k, p in enumerate((1.0, 0.94, 1.05, 0.97, 1.08, 0.91)[:VARIANTS]):
            path = S.OUT + 'Step/%s_%d.wav' % (name, k + 1)
            if want(name, path):
                S.save(path, S.finish(hi(lowpass(f(R(i * 10 + k + 500), p), 7500, 1), 70), level))
                n += 1
    for d, table in (('Field', FIELD), ('Event', EVENT)):
        for name, (level, f) in table.items():
            path = S.OUT + d + '/%s.wav' % name
            if want(name, path):
                S.save(path, S.finish(f(), level))
                n += 1
    print('作った 音', n)


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main(sys.argv[1:])
