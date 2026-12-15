# -*- coding: utf-8 -*-
"""モンスターの 鳴き声を 作る（プログラムで 合成した 音）

  python Tools/make_cries.py          … まだ ない 鳴き声だけ 作る（手で さしかえた 音は 上書きしない）
  python Tools/make_cries.py 150      … 150番だけ 作りなおす
  python Tools/make_cries.py all      … ぜんぶ 作りなおす

  Data/Sound/Cry/001.wav（22050Hz・モノラル）と、MonsterMaster.csv の 鳴き声パス（15列め）を 書く
  ・タイプで 音色、しゅぞくちの 合計と 進化の だんかいで 高さと 長さが きまる
  ・進化の なかまは おなじ ふしまわし（進化すると ひくく ながく なる）
  ・じぶんの 音に したい ときは 同じ 名前の wav に さしかえる だけ（周波数も 22050Hz に する）
"""
import os
import random
import sys
import wave

import numpy as np

SR = 22050
OUT = 'Data/Sound/Cry/'
MASTER = 'Data/CSVData/MonsterMaster.csv'

# タイプ → (音色, ざらつき, ビブラート, ふるえ, 高さの ばいりつ)
#   音色：pulse 電子音／saw うなり／sine ふえ／bell すず／fm 金属・あわ／choir うた
VOICE = {
    'FIRE': ('saw', 0.22, 0.02, 24, 0.95), 'WATER': ('fm', 0.06, 0.07, 9, 1.05), 'WIND': ('sine', 0.16, 0.05, 7, 1.5),
    'NORMAL': ('pulse', 0.04, 0.03, 8, 1.1), 'JEWELRY': ('bell', 0.00, 0.01, 6, 1.5), 'MACHINE': ('fm', 0.10, 0.00, 34, 0.8),
    'SPIRIT': ('sine', 0.12, 0.10, 5, 0.8), 'LIGHT': ('bell', 0.02, 0.03, 8, 1.4), 'DARK': ('saw', 0.16, 0.05, 15, 0.7),
    'DRAGON': ('saw', 0.20, 0.03, 28, 0.6), 'SOUND': ('choir', 0.00, 0.06, 6, 1.3), 'ILLUSION': ('choir', 0.04, 0.12, 4, 1.1),
    'KARMA': ('saw', 0.12, 0.08, 11, 0.65), 'ICE': ('bell', 0.10, 0.02, 12, 1.2), 'POISON': ('fm', 0.14, 0.09, 13, 0.8),
    'SOIL': ('pulse', 0.20, 0.02, 19, 0.6), 'MARTIAL_COMBAT': ('pulse', 0.14, 0.01, 14, 0.75), 'GOD': ('choir', 0.03, 0.04, 5, 0.8),
}


def smooth(points, n):
    """(時間0〜1, 値) の 点を なめらかに つなぐ"""
    t = np.linspace(0, 1, n)
    xs, ys = [p[0] for p in points], [p[1] for p in points]
    y = np.interp(t, xs, ys)
    k = max(3, n // 60)
    pad = np.pad(y, (k, k), mode='edge')
    return np.convolve(pad, np.ones(k) / k, mode='same')[k:-k]


def lowpass(x, cut):
    """1次の ローパスを 2回（cut は 一定）"""
    a = np.exp(-2 * np.pi * cut / SR)
    k = np.arange(400)
    ker = (1 - a) ** 2 * (k + 1) * a ** k
    return np.convolve(x, ker)[:len(x)]


def osc(kind, phase, rng):
    s = np.sin(2 * np.pi * phase)
    if kind == 'pulse':
        duty = 0.30
        h = sum(np.sin(2 * np.pi * phase * k) * np.sin(np.pi * k * duty) / k for k in range(1, 13))
        return h * 0.9
    if kind == 'saw':
        return sum(np.sin(2 * np.pi * phase * k + 0.15 * k) / k for k in range(1, 18)) * 0.62
    if kind == 'sine':
        return s + 0.28 * np.sin(4 * np.pi * phase) + 0.10 * np.sin(6 * np.pi * phase)
    if kind == 'bell':
        return 0.75 * s + 0.40 * np.sin(2 * np.pi * phase * 2.76) + 0.25 * np.sin(2 * np.pi * phase * 4.07) + 0.2 * np.sin(4 * np.pi * phase)
    if kind == 'fm':
        return np.sin(2 * np.pi * phase + 1.9 * np.sin(2 * np.pi * phase * 1.41)) + 0.25 * np.sin(2 * np.pi * phase * 0.5)
    return 0.6 * s + 0.35 * np.sin(2 * np.pi * phase * 1.5) + 0.3 * np.sin(2 * np.pi * phase * 2.0) + 0.18 * np.sin(6 * np.pi * phase)


def cry(root, stage, bst, t1, t2):
    rng = random.Random(root * 9176 + 5)              # ふしまわしは 進化の なかまで おなじ
    nrng = np.random.default_rng(root * 100 + stage)
    v1 = VOICE.get(t1, VOICE['NORMAL'])
    v2 = VOICE.get(t2, v1)
    size = min(1.0, max(0.0, (bst - 220) / 500.0))    # 0＝ちいさい 1＝とても 大きい
    base = 720.0 * (0.30 ** size) * (v1[4] * 0.7 + v2[4] * 0.3) * rng.uniform(0.86, 1.16)
    syllables = rng.choice([1, 2, 2, 2, 3, 3])
    total = 0.34 + 0.62 * size + 0.07 * syllables
    parts = []
    shape = [rng.choice(['up', 'down', 'arch', 'dip', 'wave']) for _ in range(syllables)]
    steps = [rng.choice([1.0, 1.12, 1.26, 0.84, 0.75, 1.5]) for _ in range(syllables)]
    weights = [rng.uniform(0.6, 1.0) for _ in range(syllables)]
    weights[-1] += 0.7                                 # さいごを のばす
    for i in range(syllables):
        dur = total * weights[i] / sum(weights)
        n = max(600, int(SR * dur))
        depth = rng.uniform(1.25, 1.9)
        f = {'up': [(0, 1 / depth), (0.7, 1.0), (1, 1.05)], 'down': [(0, depth), (0.25, 1.1), (1, 0.62)],
             'arch': [(0, 0.8), (0.35, depth), (1, 0.7)], 'dip': [(0, 1.25), (0.4, 0.75), (1, 1.2)],
             'wave': [(0, 1.0), (0.25, 1.3), (0.5, 0.9), (0.75, 1.2), (1, 0.7)]}[shape[i]]
        freq = base * steps[i] * smooth(f, n)
        t = np.arange(n) / SR
        freq = freq * (1 + v1[2] * np.sin(2 * np.pi * (6 + 3 * (1 - size)) * t))
        phase = np.cumsum(freq) / SR
        a = osc(v1[0], phase, rng)
        b = osc(v2[0], phase * 1.006 + 0.2, rng)
        x = 0.68 * a + 0.42 * b
        rough = v1[1] * 0.7 + v2[1] * 0.3 + 0.10 * size
        noise = lowpass(nrng.standard_normal(n), min(7000, base * 6 + 800)) * 1.4
        x = x * (1 - 0.5 * rough) + noise * rough * (0.6 + 0.4 * np.abs(a))
        # のどの ふるえ（大きい モンスターほど ガラガラ）
        x = x * (1 - (0.18 + 0.32 * size) * (0.5 + 0.5 * np.sin(2 * np.pi * v1[3] * t)) * (v1[0] != 'bell'))
        env = smooth([(0, 0), (0.06, 1.0), (0.45, 0.85), (0.8, 0.55), (1, 0)], n)
        if v1[0] == 'bell':
            env = env * np.exp(-2.2 * t / dur)
        parts.append(x * env)
        if i + 1 < syllables:
            parts.append(np.zeros(int(SR * rng.uniform(0.0, 0.035))))
    y = np.concatenate(parts)
    y = lowpass(y, 3200 + 3800 * (1 - size))
    # かるい 反響
    d = int(SR * 0.055)
    y = np.concatenate([y, np.zeros(d * 2)])
    y[d:] += 0.16 * y[:-d]
    y = np.tanh(1.5 * y / (np.abs(y).max() + 1e-9))
    fade = int(SR * 0.012)
    y[-fade:] *= np.linspace(1, 0, fade)
    y[:60] *= np.linspace(0, 1, 60)
    rms = np.sqrt(np.mean(y ** 2))
    y = y * min(0.21 / (rms + 1e-9), 0.92 / np.abs(y).max())      # 大きさを そろえる
    return (y * 32767).astype('<i2')


def main(args):
    os.makedirs(OUT, exist_ok=True)
    raw = open(MASTER, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n')
    parent = {}
    for l in open('Data/CSVData/MonsterEvolution.csv', 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n'):
        c = l.split(',')
        if c[0].isdigit():
            parent.setdefault(int(c[1]), int(c[0]))
    made = 0
    for i, l in enumerate(raw):
        c = l.split(',')
        if not c[0].isdigit() or len(c) < 18 or not c[1] or not c[4]:
            continue
        n = int(c[0])
        path = '%s%03d.wav' % (OUT, n)
        if not c[14]:
            c[14] = path
            raw[i] = ','.join(c)
        if args and args[0] != 'all' and str(n) not in args:
            continue
        if os.path.exists(path) and not args:
            continue
        root, stage = n, 0
        while root in parent:
            root, stage = parent[root], stage + 1
        bst = sum(int(c[k] or 0) for k in (4, 5, 6, 7, 16, 17))
        data = cry(root, stage, bst, c[2], c[3])
        with wave.open(path, 'wb') as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(SR)
            w.writeframes(data.tobytes())
        made += 1
    with open(MASTER, 'wb') as f:
        f.write('\r\n'.join(raw).encode('cp932'))
    print('鳴き声', made, 'こ')


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main(sys.argv[1:])
