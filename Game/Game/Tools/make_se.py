# -*- coding: utf-8 -*-
"""効果音を 作る（技ごとの 音・能力の 変化・状態異常・タイトル）

  python Tools/make_se.py             … まだ ない 音だけ 作る（さしかえた 音は 上書きしない。新しい 技を 足したら これ）
  python Tools/make_se.py 4 39        … その 技IDの 音だけ 作りなおす
  python Tools/make_se.py stat_up     … その 名前の 音だけ 作りなおす
  python Tools/make_se.py all         … ぜんぶ 作りなおす

  Data/Sound/SE/Move/<技ID>.ogg（0.ogg は わるあがき） ／ Data/Sound/SE/<名前>.wav。ogg を 作るには ffmpeg が いる
  技の 音は「技の 名前の ことば（キバ・パンチ・ビーム…）」＋「タイプの 音」＋「いりょく」で きまる（下の ACTION と TYPE_LAYER）
  音を 鳴らす ところ：技 … BattleScene::StartMoveAnim ／ ほか … Scr/AppSystem/Audio/SoundTable.cpp
"""
import os
import subprocess
import sys
import wave
from concurrent.futures import ThreadPoolExecutor

import numpy as np

SR = 32000
OUT = 'Data/Sound/SE/'
TAU = 2 * np.pi


# ------------------------------------------------------------ 道具
def T(d):
    return np.arange(max(8, int(d * SR))) / SR


def env(t, a, d, curve=1.0):
    """立ち上がり a 秒、そのあと d 秒くらいで 消える"""
    return np.minimum(1, t / max(a, 1e-4)) * np.exp(-np.maximum(0, t - a) / max(d, 1e-4) * curve)


def hump(t, peak=0.4):
    """ふくらんで しぼむ"""
    u = t / t[-1]
    return np.where(u < peak, np.sin(u / peak * np.pi / 2), np.cos((u - peak) / (1 - peak) * np.pi / 2)) ** 1.4


def sweep(t, f0, f1, k=1.0):
    """f0→f1 へ うごく 位相（k 小さいほど はやく うごく）"""
    u = (t / t[-1]) ** k
    return np.cumsum(f0 * (f1 / f0) ** u) / SR


def band(rng, t, f0, f1, q=2.0, k=1.0):
    """まんなかの 高さが f0→f1 に うごく ざらざらした 音（ざつ音を ひくい 高さで 作って もちあげる）"""
    n = len(t)
    f = f0 * (f1 / f0) ** ((t / t[-1]) ** k)
    out = np.zeros(n)
    width = np.clip(f / q, 30, 5000)
    for part in range(2):
        x = rng.standard_normal(n)
        y = one_pole(x, width.mean())
        y = one_pole(y, width.mean())
        out += y * np.cos(TAU * np.cumsum(f) / SR + part * np.pi / 2)
    return out / (np.sqrt((out ** 2).mean()) + 1e-9) * 0.35


def one_pole(x, cut):
    """ひくい 音だけ のこす"""
    X = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1 / SR)
    return np.fft.irfft(X / np.sqrt(1 + (f / cut) ** 2), len(x))


def hi(x, cut):
    X = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1 / SR)
    return np.fft.irfft(X * (f / cut) / np.sqrt(1 + (f / cut) ** 2), len(x))


def saw(ph, n=12):
    return sum(np.sin(TAU * ph * k) / k for k in range(1, n + 1)) * 0.6


def mix(*parts):
    """(はじまりの 秒, 音の 大きさ, 音) を かさねる"""
    parts = [(int(s * SR), g, x) for s, g, x in parts]
    out = np.zeros(max(s + len(x) for s, g, x in parts))
    for s, g, x in parts:
        out[s:s + len(x)] += x * g
    return out


def echo(x, d, g, n=3):
    k = int(d * SR)
    out = np.zeros(len(x) + k * n)
    for i in range(n + 1):
        out[i * k:i * k + len(x)] += x * g ** i
    return out


def note(f, d, kind='bell'):
    t = T(d)
    if kind == 'bell':
        return (np.sin(TAU * f * t) + 0.35 * np.exp(-t * 9) * np.sin(TAU * f * 2.76 * t) + 0.2 * np.sin(TAU * f * 2 * t)) * env(t, 0.002, d / 4)
    if kind == 'soft':
        return (np.sin(TAU * f * t) + 0.25 * np.sin(TAU * f * 2 * t)) * hump(t, 0.2)
    if kind == 'chip':
        return np.tanh(3 * np.sin(TAU * f * t)) * 0.5 * env(t, 0.003, d / 3)
    return saw(f * t, max(1, min(10, int(13000 / f)))) * env(t, 0.004, d / 2.5)       # brass


def semi(f, n):
    return f * 2 ** (n / 12)


# ------------------------------------------------------------ 材料（r=らんすう、p=高さの かたより、w=つよさ 0〜1）
def thud(r, p, w):
    t = T(0.22 + 0.2 * w)
    body = np.sin(TAU * sweep(t, 210 * p, 48 * p, 0.35)) * env(t, 0.002, 0.07 + 0.07 * w)
    return body + 0.7 * one_pole(r.standard_normal(len(t)), 2200) * 2.2 * env(t, 0.001, 0.025)


def punch(r, p, w):
    return mix((0, 0.5, whoosh(r, p * 1.2, 0.12)), (0.09, 1.0, thud(r, p, w)), (0.09, 0.5, crackle(r, p, 0.1, 0.5)))


def whoosh(r, p, d=0.3, up=False):
    t = T(d)
    a, b = (500, 2600) if up else (2400, 500)
    return band(r, t, a * p, b * p, 1.6) * hump(t, 0.45) * 1.6


def kick(r, p, w):
    return mix((0, 0.9, whoosh(r, p, 0.2, True)), (0.16, 1.0, thud(r, p * 1.15, w)))


def slash(r, p, w):
    t = T(0.26 + 0.1 * w)
    x = band(r, t, 3200 * p, 8200 * p, 1.4, 0.6) * env(t, 0.012, 0.06) * 2.2
    ring = sum(np.sin(TAU * f * p * t) for f in (3140, 4270, 5630)) * 0.12 * env(t, 0.004, 0.09)
    return x + ring


def bite(r, p, w):
    def snap(q):
        t = T(0.11)
        return hi(r.standard_normal(len(t)), 900) * env(t, 0.001, 0.018) * 0.9 + np.sin(TAU * sweep(t, 620 * q, 130 * q, 0.5)) * env(t, 0.001, 0.035)
    return mix((0, 0.45, whoosh(r, p, 0.13, True)), (0.12, 1.0, snap(p)), (0.145, 0.8, snap(p * 0.8)), (0.16, 0.6 * w + 0.3, crackle(r, p, 0.16, 0.8)))


def crackle(r, p, d, dens=1.0):
    """ぱちぱち・ばりばり"""
    n = int(d * SR)
    x = np.zeros(n)
    k = max(3, int(d * 130 * dens))
    x[r.integers(0, n, k)] = r.uniform(-1, 1, k)
    ker = np.exp(-np.arange(90) / 14) * np.sin(TAU * np.arange(90) * 2600 * p / SR)
    return np.convolve(x, ker)[:n] * 1.4


def boom(r, p, w):
    t = T(0.55 + 0.45 * w)
    x = one_pole(r.standard_normal(len(t)), 700 * p) * 3.4 * env(t, 0.004, 0.13 + 0.14 * w)
    sub = np.sin(TAU * sweep(t, 120 * p, 34 * p, 0.4)) * env(t, 0.004, 0.2 + 0.15 * w)
    return np.tanh(1.5 * (x + sub)) * 0.9


def flame(r, p, d):
    t = T(d)
    x = band(r, t, 420 * p, 900 * p, 1.1) * hump(t, 0.3)
    flick = 0.65 + 0.35 * one_pole(r.standard_normal(len(t)), 14) / 0.02 * 0.6
    return x * np.clip(flick, 0.15, 1.6) * 1.5 + np.pad(crackle(r, p * 0.8, d, 0.6), (0, 0))[:len(t)] * 0.6 * hump(t, 0.4)


def water(r, p, d):
    t = T(d)
    x = band(r, t, 900 * p, 1900 * p, 0.9, 0.7) * hump(t, 0.35) * 1.2
    return mix((0, 1, x), (0.03, 0.55, bubbles(r, p, d * 0.9, 1.2)))


def bubbles(r, p, d, dens=1.0, low=False):
    parts = [(0, 0, np.zeros(int(d * SR)))]
    for _ in range(max(3, int(d * 22 * dens))):
        t = T(r.uniform(0.03, 0.07))
        f = r.uniform(180, 520) * p if low else r.uniform(500, 1500) * p
        parts.append((r.uniform(0, d * 0.85), r.uniform(0.3, 0.8), np.sin(TAU * sweep(t, f, f * 1.9)) * hump(t, 0.2)))
    return mix(*parts)


def splash(r, p, w):
    t = T(0.45 + 0.2 * w)
    return band(r, t, 2600 * p, 900 * p, 0.8) * env(t, 0.006, 0.12 + 0.08 * w) * 1.6 + one_pole(r.standard_normal(len(t)), 500) * env(t, 0.01, 0.12) * w * 2


def wind(r, p, d, gust=1.0):
    t = T(d)
    c = 900 * p * (1 + 0.45 * np.sin(TAU * gust * 2.2 * t + r.uniform(0, 6)))
    x = r.standard_normal(len(t))
    lo = one_pole(one_pole(x, 260), 260)
    y = lo * np.cos(TAU * np.cumsum(c) / SR) / (lo.std() + 1e-9) * 0.4
    return (y + band(r, t, 600 * p, 1500 * p, 1.2) * 0.6) * hump(t, 0.45) * 1.3


def zap(r, p, d):
    """びりびり"""
    t = T(d)
    f = 95 * p
    gate = (np.sin(TAU * 23 * t + r.uniform(0, 6)) + np.sin(TAU * 37 * t) > -0.3).astype(float)
    x = np.sign(np.sin(TAU * f * t + 3 * one_pole(r.standard_normal(len(t)), 300) / 0.1)) * 0.4 + hi(r.standard_normal(len(t)), 2500) * 0.35
    return x * one_pole(gate, 900) * env(t, 0.002, d * 0.5)


def thunder(r, p, w):
    return mix((0, 0.9, zap(r, p * 1.5, 0.22)), (0.10, 1.0, boom(r, p * 0.9, w)), (0.2, 0.5, zap(r, p, 0.3)))


def beam(r, p, d, w):
    t = T(d)
    f = 330 * p
    vib = 1 + 0.012 * np.sin(TAU * 19 * t)
    ph = np.cumsum(f * vib) / SR
    x = saw(ph, 9) + saw(ph * 1.503, 7) * 0.6 + np.sin(TAU * ph * 4.02) * 0.35
    rise = min(0.22, d * 0.3)
    e = np.where(t < rise, (t / rise) ** 2 * 0.5, 1.0) * np.minimum(1, (d - t) / 0.16)
    glide = np.sin(TAU * sweep(t, f * 2, f * 7, 0.3)) * np.exp(-t * 9) * 0.5
    return (x * 0.42 + band(r, t, 1800 * p, 3400 * p, 1.2) * (0.35 + 0.3 * w)) * e + glide


def shot(r, p, w):
    """とんでいく たま"""
    t = T(0.24)
    return np.sin(TAU * sweep(t, 1300 * p, 260 * p, 0.6)) * env(t, 0.003, 0.09) * 0.8 + band(r, t, 2200 * p, 700 * p, 1.3) * env(t, 0.003, 0.06)


def ice(r, p, d):
    parts = [(0, 0.55, crackle(r, p * 1.9, d, 0.8))]
    for i in range(int(4 + d * 9)):
        f = 1900 * p * 2 ** (r.integers(0, 9) / 6)
        parts.append((r.uniform(0, d * 0.75), r.uniform(0.15, 0.4), note(f, 0.28)))
    return mix(*parts)


def chimes(r, p, n, up=True, scale=(0, 4, 7, 11, 12, 16, 19, 23, 24), f=1046, gap=0.05, d=0.5):
    seq = [scale[i % len(scale)] + 12 * (i // len(scale)) for i in range(n)]
    if not up:
        seq = seq[::-1]
    return mix(*[(i * gap, 0.45, note(semi(f * p, s), d)) for i, s in enumerate(seq)])


def shine(r, p, d):
    t = T(d)
    x = sum(np.sin(TAU * semi(1318 * p, s) * t * (1 + 0.0012 * k)) for k, s in enumerate((0, 4, 7, 12, 16))) / 5
    return x * hump(t, 0.45) * (0.8 + 0.2 * np.sin(TAU * 11 * t)) + hi(r.standard_normal(len(t)), 6000) * 0.10 * hump(t, 0.5)


def ghost(r, p, d):
    t = T(d)
    f = 520 * p * 2 ** (0.35 * np.sin(TAU * 1.3 * t / d + r.uniform(0, 2)) + 0.04 * np.sin(TAU * 6.5 * t) - 0.5 * t / d)
    ph = np.cumsum(f) / SR
    x = (np.sin(TAU * ph) + 0.3 * np.sin(TAU * ph * 2.01) + 0.25 * np.sin(TAU * ph * 1.06)) * hump(t, 0.4)
    return echo(x * 0.7 + band(r, t, 500 * p, 900 * p, 2) * hump(t, 0.5) * 0.35, 0.09, 0.45, 2)


def dark(r, p, d):
    t = T(d)
    ph = sweep(t, 75 * p, 55 * p)
    x = saw(ph, 14) + saw(ph * 1.06, 12) + saw(ph * 1.49, 8) * 0.5
    x = one_pole(x, 900) * hump(t, 0.6)
    return x * 0.9 + band(r, t, 300 * p, 140 * p, 1.2) * hump(t, 0.65) * 0.9


def dream(r, p, d):
    t = T(d)
    x = sum(np.sin(TAU * semi(392 * p, s) * t + 2.2 * np.sin(TAU * (3.1 + k) * t)) for k, s in enumerate((0, 6, 11, 14))) / 4
    return echo(x * hump(t, 0.4) * 1.2, 0.11, 0.4, 2)


def roar(r, p, d):
    t = T(d)
    f = 88 * p * (1 + 0.35 * np.sin(np.pi * t / d)) * (1 + 0.03 * one_pole(r.standard_normal(len(t)), 25) / 0.03)
    ph = np.cumsum(f) / SR
    x = np.tanh(2.2 * saw(ph, 22)) * (0.65 + 0.35 * np.sin(TAU * 29 * t))
    x = one_pole(x, 1500) + band(r, t, 500 * p, 800 * p, 1.0) * 0.8
    return x * hump(t, 0.3)


def rocks(r, p, d, w):
    n = int(4 + 6 * w)
    parts = [(0, 0.5, rumble(r, p, d))]
    for i in range(n):
        parts.append((i * d / n * r.uniform(0.7, 1.1), r.uniform(0.5, 1.0), thud(r, p * r.uniform(0.8, 1.9), 0.2)))
    return mix(*parts)


def rumble(r, p, d):
    t = T(d)
    x = one_pole(one_pole(r.standard_normal(len(t)), 130 * p), 200)
    return x / (x.std() + 1e-9) * 0.4 * (0.7 + 0.3 * np.sin(TAU * 13 * t)) * hump(t, 0.35)


def sand(r, p, d):
    t = T(d)
    return hi(r.standard_normal(len(t)), 3000 * p) * hump(t, 0.35) * (0.6 + 0.4 * np.sin(TAU * 17 * t)) * 0.6


def leaf(r, p, d):
    parts = [(0, 0.3, whoosh(r, p * 1.3, d))]
    for i in range(int(d * 26)):
        t = T(0.05)
        parts.append((r.uniform(0, d * 0.85), r.uniform(0.3, 0.8), band(r, t, 5200 * p, 3000 * p, 1.5) * env(t, 0.004, 0.014) * 1.6))
    return mix(*parts)


def metal(r, p, w):
    t = T(0.5 + 0.3 * w)
    x = sum(np.sin(TAU * f * p * t + r.uniform(0, 6)) * np.exp(-t * (6 + i * 2.5)) for i, f in enumerate((417, 734, 1153, 1720, 2491, 3377))) / 3.2
    return x * np.minimum(1, t / 0.001) + np.pad(crackle(r, p * 1.5, 0.05, 2), (0, len(t) - int(0.05 * SR))) * 0.5


def motor(r, p, d):
    t = T(d)
    ph = sweep(t, 60 * p, 190 * p, 0.8)
    return np.tanh(2 * saw(ph, 14)) * 0.5 * hump(t, 0.6) * (0.75 + 0.25 * np.sign(np.sin(TAU * 31 * t)))


def wave_sound(r, p, d, loud):
    t = T(d)
    ph = np.cumsum(440 * p * (1 + 0.06 * np.sin(TAU * 9 * t))) / SR
    x = np.tanh((1 + 4 * loud) * saw(ph, 8)) * 0.5 * (0.55 + 0.45 * np.sin(TAU * 14 * t))
    return echo(x * hump(t, 0.25), 0.07, 0.4, 2)


def tune(r, p, notes, kind='soft', f=523, gap=0.12, d=0.28):
    return mix(*[(i * gap, 0.6, note(semi(f * p, s), d, kind)) for i, s in enumerate(notes) if s is not None])


def gong(r, p, w):
    t = T(0.9 + 0.3 * w)
    x = sum(np.sin(TAU * f * p * t * (1 + 0.002 * np.sin(TAU * 4 * t))) * np.exp(-t * (2.2 + i)) for i, f in enumerate((98, 147, 231, 342, 517, 731))) / 2.6
    return x * np.minimum(1, t / 0.004)


def chain(r, p, d):
    parts = []
    for i in range(int(d * 16)):
        parts.append((i / 16 + r.uniform(0, 0.02), r.uniform(0.4, 0.8), metal(r, p * r.uniform(2.6, 3.8), 0)[:int(0.09 * SR)] * np.linspace(1, 0, int(0.09 * SR))))
    return mix(*parts)


def choir(r, p, d, chord=(0, 4, 7, 12)):
    t = T(d)
    x = 0
    for k, s in enumerate(chord):
        ph = np.cumsum(semi(392 * p, s) * (1 + 0.006 * np.sin(TAU * 5.3 * t + k))) / SR
        x = x + np.sin(TAU * ph) + 0.5 * np.sin(TAU * 2 * ph) + 0.3 * np.sin(TAU * 3 * ph) + 0.12 * np.sin(TAU * 5 * ph)
    return x / len(chord) * hump(t, 0.35) * 0.8


def shield(r, p, d=0.6):
    t = T(d)
    ph = sweep(t, 190 * p, 420 * p, 0.35)
    return (saw(ph, 6) * 0.5 + np.sin(TAU * ph * 3.01) * 0.4) * env(t, 0.015, d * 0.33) + 0.6 * np.pad(metal(r, p * 1.7, 0), (0, max(0, len(t) - int(0.5 * SR))))[:len(t)] * 0.6


def rise(r, p, d, up=True):
    """ぐんぐん あがる／さがる"""
    t = T(d)
    a, b = (260, 900) if up else (760, 170)
    ph = sweep(t, a * p, b * p)
    return (np.sin(TAU * ph) + 0.3 * saw(ph * 2, 4)) * hump(t, 0.6 if up else 0.25) * (0.7 + 0.3 * np.sin(TAU * 15 * t)) * 0.8


def stare(r, p):
    """きっ と にらむ"""
    t = T(0.55)
    x = (saw(T(0.55) * 311 * p, 10) + saw(t * 330 * p, 10) + saw(t * 466 * p, 8)) * 0.3
    return x * env(t, 0.004, 0.16) + np.sin(TAU * sweep(t, 90 * p, 50 * p)) * env(t, 0.003, 0.12) * 0.7


# ------------------------------------------------------------ 技の 音
# タイプの 音（e=ながさ、w=つよさ）
TYPE_LAYER = {
    'NORMAL': lambda r, p, e, w: whoosh(r, p, e * 0.5, True),
    'FIRE': lambda r, p, e, w: flame(r, p, e),
    'WATER': lambda r, p, e, w: water(r, p, e),
    'WIND': lambda r, p, e, w: wind(r, p, e),
    'JEWELRY': lambda r, p, e, w: chimes(r, p * r.choice([1.0, 1.12, 1.26, 0.9]), int(5 + 5 * w), bool(r.integers(0, 2)), gap=e / 14),
    'MACHINE': lambda r, p, e, w: mix((0, 0.8, motor(r, p, e * 0.7)), (e * 0.45, 0.7, metal(r, p, w))),
    'SPIRIT': lambda r, p, e, w: ghost(r, p, e),
    'LIGHT': lambda r, p, e, w: shine(r, p, e),
    'DARK': lambda r, p, e, w: dark(r, p, e),
    'DRAGON': lambda r, p, e, w: roar(r, p, e),
    'SOUND': lambda r, p, e, w: wave_sound(r, p, e, w),
    'ILLUSION': lambda r, p, e, w: dream(r, p, e),
    'KARMA': lambda r, p, e, w: mix((0, 1, gong(r, p, w)), (0.05, 0.5, flame(r, p * 0.7, e * 0.8))),
    'ICE': lambda r, p, e, w: ice(r, p, e),
    'POISON': lambda r, p, e, w: bubbles(r, p, e, 1.4, True),
    'SOIL': lambda r, p, e, w: rocks(r, p, e * 0.8, w),
    'MARTIAL_COMBAT': lambda r, p, e, w: whoosh(r, p * 1.1, e * 0.4, True),
    'GOD': lambda r, p, e, w: mix((0, 0.8, choir(r, p, e)), (0.04, 0.5, chimes(r, p, 5, gap=0.06))),
    'NONE': lambda r, p, e, w: whoosh(r, p, e * 0.5),
}


def multi(f, n, gap):
    return lambda r, p, e, w: mix(*[(i * gap, 0.9, f(r, p * r.uniform(0.88, 1.14), w * 0.6)) for i in range(n)])


# 名前の ことば → うごきの 音。上から さがして さいしょに あった もの（うごき, うごきの 大きさ, タイプの 音の 大きさ）
ACTION = [
    (('らっぱ', 'ファンファーレ'), lambda r, p, e, w: tune(r, p, (0, 0, 0, 5, None, 9, 12), 'brass', 392, 0.09, 0.3), 1.0, 0.25),
    (('ドラムロール',), lambda r, p, e, w: mix(*[(i * 0.045, 0.5 + i * 0.03, thud(r, p * 1.7, 0.1)) for i in range(16)]), 1.0, 0.1),
    (('ドラム', 'ベース', 'リズム'), lambda r, p, e, w: mix((0, 1, thud(r, p, 1)), (0.16, 0.7, thud(r, p * 1.6, 0.3)), (0.24, 0.7, thud(r, p * 1.6, 0.3)), (0.38, 1, boom(r, p, w * 0.6))), 1.0, 0.25),
    (('シンバル', 'フィナーレ'), lambda r, p, e, w: mix((0, 1, sand(r, p * 1.2, 0.9) * np.exp(-T(0.9) * 3)), (0, 0.7, metal(r, p * 1.6, 1)), (0, 0.6, boom(r, p, w))), 1.0, 0.35),
    (('スタッカート', 'ステップ'), lambda r, p, e, w: tune(r, p, (0, 4, 7, 4, 12), 'chip', 587, 0.08, 0.1), 0.9, 0.2),
    (('こもりうた', 'まどろみ', 'ねむりのしらべ', 'せいれいのうた', 'ゆきおんなのうた', 'ちんこんか', 'ハーモニー', 'あまごいのうた', 'げんげんのうた', 'メロディー', 'ハミング', 'ソプラノ', 'おんぷ', 'アンコール', 'エコー', 'こだま', 'ひびきわたる', 'ビブラート'), None, 0.9, 0.3),       # うた：下の song()
    (('いびき', 'おたけび', 'ほえごえ', 'さけび', 'がなり', 'ハウリング', 'ばくおん', 'フォルテ', 'なきごえ'), lambda r, p, e, w: echo(roar(r, p * 1.7, e * 0.8), 0.1, 0.4, 2), 1.0, 0.45),
    (('ディスコード', 'ふきょうわおん'), lambda r, p, e, w: mix(*[(i * 0.11, 0.6, note(semi(370 * p, s), 0.4, 'brass')) for i, s in enumerate((0, 1, 6, 7, 13))]), 1.0, 0.2),
    (('いちげきひっさつ', 'さばきのいちげき', 'きずなのいちげき', 'まばゆいいちげき'), lambda r, p, e, w: mix((0, 0.5, rise(r, p, 0.3)), (0.28, 0.9, slash(r, p, 1)), (0.32, 1.0, boom(r, p, 0.9)), (0.32, 0.5, metal(r, p * 1.3, 1))), 1.0, 0.45),
    (('てまねき', 'ならく'), lambda r, p, e, w: mix((0, 0.9, rise(r, p * 0.7, 0.6, False)), (0.45, 1.0, gong(r, p * 0.8, 1)), (0.5, 0.8, boom(r, p * 0.8, 0.9))), 1.0, 0.5),
    (('ブラックホール', 'しんえん', 'とびら'), lambda r, p, e, w: mix((0, 0.9, dark(r, p, 0.9)), (0.1, 0.8, rise(r, p * 0.6, 0.6, False)), (0.65, 0.8, boom(r, p * 0.7, 0.8))), 1.0, 0.45),
    (('ねこパンチ',), lambda r, p, e, w: mix((0, 0.8, punch(r, 1.7, 0)), (0.16, 0.8, punch(r, 1.9, 0)), (0.1, 0.4, tune(r, 1.0, (9, 12), 'soft', 880, 0.06, 0.12))), 1.0, 0.1),
    (('ハグ', 'ほほえみ', 'ゆうわく'), lambda r, p, e, w: tune(r, p, (0, 4, 9, 7, 12), 'soft', 659, 0.09, 0.3), 0.9, 0.2),
    (('れんだ', 'ラッシュ', 'れんしゃ', 'れんぞく', 'れんだん', 'ばくれつけん', 'ミニミサイル', 'ひょうのあめ', 'つみかさね'), multi(punch, 4, 0.11), 0.9, 0.5),
    (('チェーンソー', 'ドリル', 'スピン', 'ギア', 'ジャイロ'), lambda r, p, e, w: mix((0, 1, motor(r, p * 1.9, e)), (0.12, 0.5, chain(r, p * 1.2, e * 0.7))), 1.0, 0.35),
    (('ミサイル', 'ロケット', 'ドライブ', 'ブラスト'), lambda r, p, e, w: mix((0, 0.8, whoosh(r, p * 0.8, 0.4, True)), (0.34, 1, boom(r, p, w))), 1.0, 0.4),
    (('いかずち', 'かみなり', 'てんらい', 'スパーク', 'パルス', 'プラズマ', 'しびれ', 'てんばつ'), lambda r, p, e, w: thunder(r, p * 1.1, w), 1.0, 0.4),
    (('ビーム', 'レーザー', 'レイ', 'ほう', 'こうせん', 'こうりゅうは', 'らせん', 'ひかりのはしら', 'そうせい'), lambda r, p, e, w: beam(r, p, e, w), 0.9, 0.4),
    (('はどう', 'ウェーブ', 'きこう', 'はおう'), lambda r, p, e, w: mix((0, 0.8, beam(r, p * 0.6, e * 0.8, w)), (0.2, 0.8, boom(r, p * 1.2, w * 0.6))), 0.9, 0.5),
    (('ばくだん', 'ボム', 'バースト', 'ばくえん', 'ばくれつ', 'はなび', 'かざん', 'オーバーロード', 'かいびゃく', 'いかり'), lambda r, p, e, w: mix((0, 0.4, shot(r, p, w)), (0.14, 1.1, boom(r, p, w)), (0.22, 0.5, crackle(r, p, 0.5, 1))), 1.0, 0.5),
    (('りゅうせい', 'ほしくず', 'ほしふる', 'ほしの', 'メテオ'), lambda r, p, e, w: mix(*[(i * 0.1, 0.7, shot(r, p * (1.5 - i * 0.12), w)) for i in range(5)], (0.45, 0.7 * w + 0.2, boom(r, p, w))), 1.0, 0.4),
    (('キバ', 'かみつく'), lambda r, p, e, w: bite(r, p, w), 1.1, 0.4),
    (('つめ', 'クロー', 'ひっかく'), lambda r, p, e, w: mix(*[(i * 0.055, 0.8, slash(r, p * (1 + i * 0.1), w)) for i in range(3)]), 1.0, 0.4),
    (('つるぎ', 'けんの', 'しんけん', 'ごうまのけん', 'やいば', 'カッター', 'ぎり', 'かま', 'しんくう', 'かげぬい'), lambda r, p, e, w: mix((0, 1, slash(r, p * 0.9, w)), (0.06, 0.4, metal(r, p * 2, 0))), 1.0, 0.45),
    (('ムチ', 'しっぽ', 'テール', 'いと', 'おび'), lambda r, p, e, w: mix((0, 0.8, whoosh(r, p * 1.2, 0.2, True)), (0.17, 1.0, hi(thud(r, p * 2.2, 0), 500)), (0.17, 0.6, crackle(r, p * 1.2, 0.06, 3))), 1.0, 0.45),
    (('くさり', 'かせ', 'しばり', 'しめつけ'), lambda r, p, e, w: mix((0, 1, chain(r, p, 0.6)), (0.4, 0.5, thud(r, p, w))), 0.9, 0.4),
    (('なげ', 'ぶちかまし', 'のしかかり', 'ふみつけ', 'プレス', 'たきつぼ', 'かかと'), lambda r, p, e, w: mix((0, 0.7, whoosh(r, p * 0.8, 0.3)), (0.26, 1.2, boom(r, p * 1.1, w * 0.5)), (0.26, 0.8, thud(r, p * 0.8, 1))), 1.0, 0.35),
    (('けり', 'げり', 'キック', 'ソバット', 'きゃく', 'あしばらい'), lambda r, p, e, w: kick(r, p, w), 1.1, 0.35),
    (('パンチ', 'こぶし', 'ナックル', 'づき', 'チョップ', 'ジャブ', 'はっけい', 'アーム', 'ハンマー'), lambda r, p, e, w: punch(r, p, w), 1.1, 0.4),
    (('タックル', 'たいあたり', 'ぶつかる', 'ずつき', 'とっしん', 'アタック', 'ダッシュ', 'すてみ', 'はやわざ', 'しんげき', 'ラリアット'), lambda r, p, e, w: mix((0, 0.8, whoosh(r, p * 0.9, 0.22, True)), (0.2, 1.2, thud(r, p * 0.9, 0.4 + w * 0.6)), (0.2, 0.4 * w, boom(r, p, w * 0.4))), 1.1, 0.4),
    (('ダイブ', 'きゅうこうか', 'おとし', 'くずれ', 'なだれ'), lambda r, p, e, w: mix((0, 0.8, rise(r, p * 1.2, 0.34, False)), (0.3, 1.0, boom(r, p * 1.2, w * 0.7)), (0.3, 0.6, rocks(r, p, 0.4, w))), 1.0, 0.45),
    (('つばさ', 'はね', 'まいあがり'), lambda r, p, e, w: mix((0, 0.9, whoosh(r, p, 0.2)), (0.17, 0.9, whoosh(r, p * 1.15, 0.2)), (0.34, 1, slash(r, p * 0.7, w))), 0.9, 0.5),
    (('じしん', 'じわれ', 'じならし', 'じひびき', 'だいち'), lambda r, p, e, w: mix((0, 1.4, rumble(r, p * 0.9, 1.0)), (0.1, 0.9, boom(r, p * 0.8, w)), (0.4, 0.6, boom(r, p * 0.7, w * 0.7))), 1.0, 0.5),
    (('おおなみ', 'つなみ', 'なみのり', 'タイダル', 'だくりゅう', 'おおしお', 'うねり', 'なみ'), lambda r, p, e, w: mix((0, 0.9, water(r, p * 0.7, 0.8)), (0.45, 1.1, splash(r, p * 0.8, 1))), 1.0, 0.4),
    (('うず', 'たつまき', 'あらし', 'ストーム', 'ぼうふう', 'ふぶき', 'つむじ', 'かざぐるま', 'ぐるま', 'ダウンバースト'), lambda r, p, e, w: wind(r, p * 1.1, 0.9, 2.6), 1.0, 0.6),
    (('みずでっぽう', 'ショット', 'ポンプ', 'しおふき', 'みずしぶき', 'しぶき'), lambda r, p, e, w: mix((0, 0.8, shot(r, p, w)), (0.1, 0.9, splash(r, p * 1.1, w))), 0.9, 0.5),
    (('あわ', 'ヘドロ', 'ぬま', 'えき', 'オイル'), lambda r, p, e, w: bubbles(r, p, 0.7, 1.5, True), 0.9, 0.5),
    (('だま', 'だん', 'ボール', 'つぶて', 'アロー', 'のや', 'やり', 'ばり', 'しずく', 'つぶ', 'ボルト', 'はり', 'くさび', 'つえ'), lambda r, p, e, w: mix((0, 0.9, shot(r, p, w)), (0.2, 0.9, thud(r, p * 1.3, w))), 0.9, 0.55),
    (('あめ',), lambda r, p, e, w: mix(*[(i * 0.075, 0.55, shot(r, p * r.uniform(1.0, 1.6), 0)) for i in range(8)]), 0.8, 0.6),
    (('にらみ', 'まなざし', 'こわいかお', 'さいみんのめ'), lambda r, p, e, w: stare(r, p), 1.0, 0.25),
    (('きり', 'ガス', 'いき', 'かぜ', 'こな', 'ごな', 'すな', 'ほこり', 'ほうし', 'こなゆき'), lambda r, p, e, w: wind(r, p * 1.4, 0.8, 1.2), 0.7, 0.7),
    (('フラッシュ', 'めくらまし', 'かがやき', 'サーチライト', 'オーラ', 'ひかり'), lambda r, p, e, w: mix((0, 0.9, shine(r, p * 1.2, 0.6)), (0, 0.5, chimes(r, p * 1.5, 6, gap=0.035))), 0.9, 0.4),
    (('はなふぶき', 'はなびら', 'このは', 'つる', 'もり', 'はな', 'ねっこ', 'たいじゅ'), lambda r, p, e, w: leaf(r, p, 0.7), 1.0, 0.4),
    (('タッチ', 'のて', 'しのびよる', 'どろぼう', 'すきをつく', 'やみうち', 'おどろかす', 'うしろ'), lambda r, p, e, w: mix((0, 0.5, whoosh(r, p * 1.4, 0.18)), (0.16, 0.9, stare(r, p * 1.2)[:int(0.3 * SR)] * np.linspace(1, 0, int(0.3 * SR))), (0.16, 0.6, thud(r, p, w))), 0.9, 0.5),
]

# うたの ふし（名前で えらぶ）
SONG = {
    'こもりうた': (4, 2, 0, None, 4, 2, 0), 'まどろみ': (7, 4, 5, 2, 4, 0), 'ねむりのしらべ': (12, 11, 7, 4, 7, 4, 0), 'せいれいのうた': (0, 7, 11, 14, 11, 7),
    'ゆきおんなのうた': (0, 3, 2, 7, 3, 0), 'ちんこんか': (0, 3, 7, 5, 3, 0), 'ハーモニー': (0, 4, 7, 12, 7, 12), 'あまごいのうた': (0, 2, 5, 7, 5, 9), 'げんげんのうた': (0, 6, 4, 10, 8, 14),
    'メロディー': (0, 2, 4, 7, 9, 12), 'ハミング': (4, 5, 7, 5, 4), 'ソプラノ': (12, 16, 19, 24), 'おんぷ': (12, 7, 16, 12, 19, 16), 'アンコール': (0, 0, 7, 0, 0, 12), 'エコー': (7, 7, 7), 'こだま': (12, 7, 12, 7),
    'ひびきわたる': (0, 7, 12), 'ビブラート': (9, 10, 9, 10, 9, 10),
}

# 変化技：効果 → 音（PAT … きらきらの ふし。技ごとに ちがう ものを えらぶ）
PAT = ((0, 4, 7, 12, 16, 19, 24), (0, 2, 4, 7, 9, 12, 14), (0, 5, 7, 12, 17, 19, 24), (0, 3, 7, 10, 12, 15, 19), (0, 7, 12, 14, 19, 24, 26), (0, 4, 6, 11, 12, 16, 18))
EFFECT = {
    'UP': lambda r, p, e, w: mix((0, 0.8, rise(r, p, 0.55)), (0.18, 0.45, chimes(r, p * 0.8, int(r.integers(3, 8)), scale=PAT[int(r.integers(0, len(PAT)))], gap=float(r.uniform(0.04, 0.09))))),
    'DOWN': lambda r, p, e, w: mix((0, 0.9, rise(r, p, float(r.uniform(0.45, 0.7)), False)), (0.06, 0.35, chimes(r, p * 0.45, int(r.integers(2, 6)), False, scale=PAT[int(r.integers(0, len(PAT)))], gap=float(r.uniform(0.06, 0.12))))),
    'HEAL': lambda r, p, e, w: mix((0, 0.9, chimes(r, p, 8, scale=PAT[int(r.integers(0, len(PAT)))], f=784, gap=float(r.uniform(0.055, 0.085)))), (0.1, 0.5, shine(r, p * 0.75, 0.8))),
    'WALL': lambda r, p, e, w: shield(r, p, 0.7),
    'SLEEP': lambda r, p, e, w: tune(r, p, (7, 4, 5, 2, 0), 'soft', 523, 0.13, 0.35),
    'OTHER': lambda r, p, e, w: mix((0, 0.8, rise(r, p, 0.3)), (0.22, 0.8, stare(r, p))),
}


# ほかの ことばに まぎれて しまう ところを 先に いいかえる（ほうせき の「ほう」など）
REWRITE = [('ほうせき', 'ジュエル'), ('ほうし', 'かふん'), ('ほうだん', 'ばくだん'), ('スラッシュ', 'ぎり'), ('フラッシュ', 'かがやき'), ('プリズムレイ', 'ビーム'), ('フレイム', 'ほのお'), ('フリーズレイ', 'ビーム'),
           ('ぶちかまし', 'ぶちあて'), ('はなし', 'かいだん'), ('はなび', '花火バースト'), ('まもり', '守'), ('ぬくもり', 'ぬくみ'), ('もぐり', 'おとし'), ('げきこう', 'げきどう'),
           ('ひやりタッチ', 'タッチ'), ('つめたい', 'ひえた'), ('かざきり', 'かざぎり'), ('ぶちあて', 'たいあたり'), ('ひとだまおどり', 'ひのたまおどり'), ('とびげり', 'とびゲリキック')]


def rewrite(name):
    for a, b in REWRITE:
        name = name.replace(a, b)
    return name


def signature(r, x, p):
    """技ごとの くせ：おなじ なかまの 技でも 聞きわけられる ように、番号で きまる ひと手間を たす"""
    k = int(r.integers(0, 9))
    t = np.arange(len(x)) / SR
    if k == 0:
        return echo(x, float(r.uniform(0.08, 0.14)), 0.42, 2)
    if k == 1:                                          # まえに ひゅっと ためる
        return mix((0, 0.45, whoosh(r, p, 0.16, True)), (0.12, 1, x))
    if k == 2:                                          # 小さく もう いちど
        n = int(len(x) * 0.6)
        return mix((0, 1, x), (float(r.uniform(0.16, 0.26)), 0.55, np.interp(np.arange(0, n, 1.25), np.arange(len(x)), x)))
    if k == 3:                                          # ふるえる
        return x * (0.62 + 0.38 * np.sin(TAU * r.uniform(9, 24) * t))
    if k == 4:                                          # ひくい 音を たす
        return mix((0, 1, x), (0.02, 0.55, thud(r, p * 0.75, 1)))
    if k == 5:                                          # きらっと たす
        return mix((0, 1, x), (float(r.uniform(0.05, 0.3)), 0.3, chimes(r, p * 1.5, int(r.integers(2, 5)), bool(r.integers(0, 2)), gap=0.05)))
    if k == 6:                                          # だんだん はやく なる
        u = np.linspace(0, 1, int(len(x) * 0.88)) ** 1.22
        return np.interp(u * (len(x) - 1), np.arange(len(x)), x)
    if k == 7:                                          # だんだん おそく なる
        u = np.linspace(0, 1, int(len(x) * 1.05)) ** 0.82
        return np.interp(u * (len(x) - 1), np.arange(len(x)), x)
    return mix((0, 1, x), (0.03, 0.4, np.interp(np.arange(0, len(x), 1.498), np.arange(len(x)), x)))        # 5度 上を かさねる


def effect_kind(name, effect):
    if any(k in name for k in ('かべ', 'よろい', 'まく', 'たて', 'ガード', 'ヴェール', 'ドーム', 'ウォール', 'とばり', 'カーテン', 'まもり', 'かためる', 'そうこう', 'ころも', 'うろこ', 'へき', 'かまえ', 'まもりの')):
        return 'WALL'
    if effect in ('REFLECT', 'LIGHT_SCREEN', 'PROTECT', 'SUBSTITUTE'):
        return 'WALL'
    return 'UP' if effect.endswith('_UP') else 'DOWN' if effect.endswith('_DOWN') else effect if effect in EFFECT else 'OTHER'


def move_sound(mid, name, typ, power, effect):
    r = np.random.default_rng(mid * 7919 + 11)
    p = float(2 ** r.uniform(-0.34, 0.34))              # 技ごとに すこしずつ 高さが ちがう
    w = min(1.0, max(0, power - 30) / 90) if power > 1 else (1.0 if power == 1 else 0.3)
    if power:
        p *= 1.12 - 0.22 * w                            # つよい 技ほど ひくく
    e = (0.5 + 0.35 * w) * float(r.uniform(0.88, 1.15))
    raw, name = name, rewrite(name)
    layer = TYPE_LAYER.get(typ, TYPE_LAYER['NONE'])
    act = next((a for a in ACTION if any(k in name for k in a[0])), None)
    parts = []
    if act is not None and act[1] is None:
        key = next(k for k in act[0] if k in name)
        kind = 'soft' if typ != 'SOUND' or not power else ('brass' if power >= 70 else 'bell')
        parts.append((0, 0.9, echo(tune(r, p, SONG[key], kind, 523, 0.11, 0.32), 0.13, 0.35, 2)))
        parts.append((0, 0.3 if power else 0.12, layer(r, p, e, w)))
    elif not power:
        # 変化技：効果の 音が 主役、タイプの 音は うしろで うすく
        kind = effect_kind(raw, effect)
        if kind == 'OTHER' and act is not None:
            parts.append((0, 0.9, act[1](r, p, e, w)))
        else:
            parts.append((0, 0.9, EFFECT[kind](r, p, e, w)))
            if act is not None:
                parts.append((0, 0.4, act[1](r, p, e, 0.2)))
        parts.append((0, 0.35, layer(r, p, 0.75, 0.2)))
    elif act is not None:
        delay = 0.12 if typ in ('FIRE', 'WATER', 'ICE', 'POISON', 'JEWELRY', 'LIGHT') else 0.03
        parts.append((0, act[2], act[1](r, p, e, w)))
        parts.append((delay, act[3], layer(r, p, e, w)))
    else:
        parts.append((0, 0.9, layer(r, p, e + 0.1, w)))
        parts.append((0.14, 0.5 + 0.4 * w, thud(r, p, w) if power < 90 else boom(r, p, w)))
    x = signature(r, mix(*parts), p)
    return x[:int((1.0 + 0.45 * w) * SR)], (0.72 + 0.28 * w if power else 0.7)


# ------------------------------------------------------------ 能力・状態異常・タイトル
def up_sound(n, step):
    r = np.random.default_rng(1)
    scale = (0, 4, 7, 12, 16, 19, 24)
    return mix(*[(i * step, 0.6, note(semi(440, s), 0.16, 'chip')) for i, s in enumerate(scale[:n])],
               *[(i * step, 0.35, note(semi(880, s), 0.3)) for i, s in enumerate(scale[:n])], (0, 0.35, rise(r, 1.1, n * step + 0.1)))


def down_sound(n, step):
    r = np.random.default_rng(2)
    scale = (12, 8, 5, 1, -3, -7, -12)
    return mix(*[(i * step, 0.6, note(semi(392, s), 0.18, 'chip')) for i, s in enumerate(scale[:n])], (0, 0.5, rise(r, 0.8, n * step + 0.14, False)))


def R(n):
    return np.random.default_rng(n)


def title_start():
    """PUSH SPACE を おした とき：キラーン ＋ ジャーン"""
    r = R(21)
    chord = mix(*[(0.02 * i, 0.5, note(semi(349.2, s), 1.3, 'brass')) for i, s in enumerate((0, 7, 12, 16, 19))])
    return mix((0, 0.5, chord), (0, 0.6, chimes(r, 1.335, 10, scale=(0, 4, 7, 12, 16, 19, 24), f=1046, gap=0.035, d=0.7)), (0, 0.7, boom(r, 1.1, 0.3)), (0.05, 0.35, shine(r, 1.06, 1.0)))


NAMED = {
    # 能力の 変化
    'stat_up': (lambda: up_sound(5, 0.065), 0.75), 'stat_up2': (lambda: up_sound(7, 0.055), 0.9),
    'stat_down': (lambda: down_sound(5, 0.07), 0.75), 'stat_down2': (lambda: down_sound(7, 0.065), 0.9),
    # 状態異常（なった とき・ダメージ・うごけない とき）
    'st_poison': (lambda: mix((0, 1, bubbles(R(3), 0.9, 0.65, 2.0, True)), (0, 0.4, rise(R(3), 0.55, 0.5, False))), 0.8),
    'st_sleep': (lambda: mix((0, 0.9, tune(R(4), 1, (7, 4, 0), 'soft', 440, 0.2, 0.42)), (0.1, 0.25, whoosh(R(4), 0.5, 0.7))), 0.75),
    'st_burn': (lambda: mix((0, 1, flame(R(5), 1.3, 0.6)), (0, 0.8, sand(R(5), 1.0, 0.45) * np.exp(-T(0.45) * 6))), 0.8),
    'st_dream': (lambda: mix((0, 0.9, dream(R(6), 1.2, 0.8)), (0.05, 0.35, chimes(R(6), 0.9, 6, scale=(0, 6, 8, 14, 18, 20), gap=0.09))), 0.75),
    'st_cold': (lambda: mix((0, 1, ice(R(7), 0.9, 0.5)), (0.1, 0.6, wind(R(7), 1.6, 0.6, 3)), (0.15, 0.35, rise(R(7), 1.5, 0.35, False))), 0.8),
    'st_paralysis': (lambda: mix((0, 1, zap(R(8), 1.3, 0.28)), (0.22, 0.8, zap(R(8), 1.6, 0.2)), (0.4, 0.6, zap(R(8), 1.1, 0.25))), 0.75),
    'st_cure': (lambda: mix((0, 0.9, chimes(R(9), 1.12, 6, scale=(0, 4, 7, 12, 16, 19), f=880, gap=0.06)), (0, 0.3, whoosh(R(9), 1.3, 0.35, True))), 0.75),
    # タイトル
    'title_glint': (lambda: mix((0, 0.8, chimes(R(11), 2.0, 5, scale=(0, 7, 12, 19, 24), gap=0.03, d=1.1)), (0, 0.5, shine(R(11), 1.6, 0.9))), 0.6),
    'title_flash': (lambda: mix((0, 1.1, boom(R(12), 0.9, 1)), (0, 0.8, flame(R(12), 1.0, 1.1)), (0.02, 0.5, chimes(R(12), 1.5, 8, gap=0.03, d=0.8))), 0.95),
    'title_logo': (lambda: mix((0, 0.5, whoosh(R(13), 1.2, 0.45, True)), (0.38, 0.7, slash(R(13), 0.9, 1)), (0.4, 0.5, metal(R(13), 1.9, 1)), (0.42, 0.6, chimes(R(13), 1.6, 7, gap=0.04, d=0.9))), 0.8),
    'title_slide': (lambda: mix((0, 1, whoosh(R(14), 0.7, 0.32)), (0.3, 0.9, whoosh(R(14), 0.9, 0.36, True)), (0.6, 0.25, shine(R(14), 1.3, 0.5))), 0.5),
    'title_start': (title_start, 0.95),
}


def finish(x, level):
    x = np.asarray(x, float)
    x = x - x.mean()
    k = min(len(x), int(0.06 * SR))
    x[-k:] *= np.linspace(1, 0, k) ** 2
    k = int(0.002 * SR)
    x[:k] *= np.linspace(0, 1, k)
    # 聞こえる 大きさを そろえる（いちばん 大きい 0.1秒の ちから）
    n = int(0.1 * SR)
    if len(x) < n:
        x = np.pad(x, (0, n - len(x)))
    loud = np.sqrt(np.convolve(x ** 2, np.ones(n) / n, 'valid').max())
    x = x * (0.42 * level / (loud + 1e-9))
    return np.clip(np.tanh(x * 1.1) / 1.1, -0.95, 0.95)


def save(path, x):
    pcm = (x * 32767).astype('<i2').tobytes()
    if path.endswith('.wav'):
        with wave.open(path, 'wb') as f:
            f.setnchannels(1)
            f.setsampwidth(2)
            f.setframerate(SR)
            f.writeframes(pcm)
    else:
        subprocess.run(['ffmpeg', '-y', '-v', 'error', '-f', 's16le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'libvorbis', '-q:a', '3', path], input=pcm, check=True)


def moves():
    yield 0, 'たいあたり', 'NONE', 50, 'RECOIL'            # わるあがき
    extra = {}
    for l in open('Data/CSVData/MoveExtra.csv', 'rb').read().decode('cp932').splitlines():
        c = l.split(',')
        if c[0].isdigit() and len(c) > 1 and c[1]:
            extra[int(c[0])] = c[1]
    for l in open('Data/CSVData/Move.csv', 'rb').read().decode('cp932').splitlines():
        c = l.split(',')
        if c[0].isdigit():
            yield int(c[0]), c[1], c[2], int(c[3] or 0), extra.get(int(c[0]), c[7]) if int(c[3] or 0) == 0 else c[7]


def main(args):
    os.makedirs(OUT + 'Move', exist_ok=True)
    jobs = []
    for m in moves():
        path = OUT + 'Move/%d.ogg' % m[0]
        if (args and (args[0] == 'all' or str(m[0]) in args)) or (not args and not os.path.exists(path)):
            jobs.append((path, lambda m=m: finish(*move_sound(*m))))
    for name, (f, level) in NAMED.items():
        path = OUT + name + '.wav'
        if (args and (args[0] == 'all' or name in args)) or (not args and not os.path.exists(path)):
            jobs.append((path, lambda f=f, level=level: finish(f(), level)))
    with ThreadPoolExecutor(2) as ex:
        list(ex.map(lambda j: save(j[0], j[1]()), jobs))
    print('作った 効果音', len(jobs))


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main(sys.argv[1:])
