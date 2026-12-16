# -*- coding: utf-8 -*-
"""タイトルの BGM を 作る（アニメの オープニングふう：チェンバロ ＋ ストリングス ＋ ロック）

  python Tools/make_title_bgm.py   … Data/Sound/BGM/title.ogg を 作りなおす（自分の 曲に さしかえた あとは うごかさない こと）

  タイトルの 演出（TitleScene.cpp）に あわせて ある
    0.00秒 まっくら … もりあがる 音だけ
    1.75秒 ぱっと 光る（T_FLASH）… ここで ジャーン！（INTRO 秒）
    4.75秒 PUSH SPACE（T_INTRO_END）… ここから リフ（1小節 1.5秒 × 2 の あと）
  長さを かえたら TitleScene.cpp の BGM_FRAMES も かえる（さいごに 表示される）
"""
import os
import subprocess

import numpy as np

import make_bgm as B

SR = B.SR
BPM = 160
STEP = 60.0 / BPM / 2           # 8ぶ音符
BAR = STEP * 8
INTRO = 1.75

# (コード, メロディ, くぎり)。かきかたは make_bgm.py と おなじ（長さは 8ぶ音符が 1、0.5 も つかえる）
SONG = [
    # ---- ジャーン！（登場） ----
    ('Bb', 'D5:1 F5:1 Bb5:2 A5:1 Bb5:1 C6:2', 'fan'), ('C', 'C6:1 G5:1 C6:1 E6:1 G6:4', 'fan'),
    # ---- リフ ----
    ('Dm', 'D6:1 A5:.5 D6:.5 E6:1 F6:1 E6:1 D6:1 A5:2', 'riff'), ('Bb', 'D6:1 Bb5:.5 D6:.5 E6:1 F6:1 G6:1 F6:1 D6:2', 'riff'),
    ('C', 'E6:1 C6:.5 E6:.5 F6:1 G6:1 A6:1 G6:1 E6:2', 'riff'), ('A', 'C#6:1 E6:1 A6:2 G6:1 E6:1 C#6:2', 'riff'),
    # ---- A：はしる ----
    ('Dm', 'D5:1.5 E5:.5 F5:2 A5:3 G5:1', 'a'), ('Bb', 'F5:2 D5:2 F5:3 -:1', 'a'), ('C', 'E5:1.5 F5:.5 G5:2 C6:3 Bb5:1', 'a'), ('Am', 'A5:4 E5:2 C5:2', 'a'),
    ('Dm', 'D5:1.5 E5:.5 F5:2 A5:2 D6:2', 'a'), ('Bb', 'D6:3 C6:1 Bb5:2 F5:2', 'a'), ('Gm', 'G5:1 A5:1 Bb5:2 D6:2 Bb5:2', 'a'), ('A', 'C#6:3 D6:1 E6:4', 'a'),
    # ---- A'：かさなる ----
    ('Dm', 'F6:1.5 E6:.5 D6:2 A5:3 C6:1', 'a2'), ('Bb', 'D6:2 Bb5:2 F5:3 -:1', 'a2'), ('C', 'E6:1.5 D6:.5 C6:2 G5:3 Bb5:1', 'a2'), ('Am', 'A5:4 C6:2 E6:2', 'a2'),
    ('Dm', 'F6:1.5 E6:.5 D6:2 F6:2 A6:2', 'a2'), ('Bb', 'F6:3 D6:1 Bb5:2 D6:2', 'a2'), ('Gm', 'G5:1 Bb5:1 D6:2 G6:2 D6:2', 'a2'), ('A', 'E6:3 C#6:1 A5:4', 'a2'),
    # ---- B：ひろがって、もりあがる ----
    ('Bb', 'D6:3 C6:1 Bb5:2 F5:2', 'b'), ('C', 'G5:3 C6:1 E6:4', 'b'), ('Am', 'E6:2 C6:2 A5:3 G5:1', 'b'), ('Dm', 'F5:2 A5:2 D6:4', 'b'),
    ('Gm', 'Bb5:2 D6:2 G6:3 F6:1', 'b2'), ('Am', 'E6:2 C6:2 A5:4', 'b2'), ('Bb', 'Bb5:1 C6:1 D6:2 F6:2 D6:2', 'b2'), ('C', 'E6:2 G6:2 C6:1 D6:1 E6:1 G6:1', 'roll'),
    # ---- サビ ----
    ('Bb', 'F6:1.5 F6:1.5 G6:1 F6:2 D6:2', 'c'), ('C', 'E6:1.5 E6:1.5 F6:1 E6:2 C6:2', 'c'), ('Am', 'C6:1 D6:1 E6:2 A5:2 C6:2', 'c'), ('Dm', 'D6:3 E6:1 F6:4', 'c'),
    ('Gm', 'G6:1.5 G6:1.5 A6:1 G6:2 D6:2', 'c'), ('C', 'E6:1.5 E6:1.5 F6:1 G6:2 E6:2', 'c'), ('F', 'F6:2 C6:1 F6:1 A6:3 G6:1', 'c'), ('F', 'F6:4 -:2 C6:1 D6:1', 'fill'),
    ('Bb', 'F6:1.5 F6:1.5 G6:1 F6:2 D6:2', 'c'), ('C', 'E6:1.5 G6:1.5 F6:1 E6:2 C6:2', 'c'), ('Am', 'C6:1 D6:1 E6:2 A6:2 E6:2', 'c'), ('Dm', 'F6:3 G6:1 A6:4', 'c'),
    ('Gm', 'Bb5:1 D6:1 G6:2 A6:1 G6:1 D6:2', 'c'), ('C', 'E6:1 G6:1 C7:2 Bb6:1 G6:1 E6:2', 'c'), ('Db', 'F6:2 Ab6:3 F6:1 Ab6:2', 'c'), ('Eb', 'G6:2 Bb6:3 G6:1 Bb6:2', 'roll'),
    # ---- おわり（はじめの 暗やみへ もどる） ----
    ('F', 'A6:4 F6:1 G6:1 A6:1 C7:1', 'c'), ('Eb', 'Bb6:4 G6:1 F6:1 Eb6:1 G6:1', 'c'), ('Db', 'F6:1.5 F6:1.5 Ab6:1 F6:2 Db6:2', 'c'), ('C', 'C6:1 -:1 C6:1 -:1 C6:1 -:3', 'stop'),
]


def saws(ph, top, det=(1, 1.005, 0.995)):
    return sum(B.harm(ph * d + i * 0.37, [1 / k for k in range(1, top + 1)]) for i, d in enumerate(det)) / len(det)


def voice(kind, m, dur, rng):
    """make_bgm に ない 楽器だけ。あとは make_bgm の もの"""
    f = B.hz(m)
    n = max(64, int(dur * SR))
    top = max(1, min(22, int(SR * 0.42 / f)))
    if kind == 'guitar':                                    # ひずんだ ギター（根音＋5度＋8度）
        e = B.adsr(n, 0.004, 0.5, 0.75, 0.05)
        t = np.arange(len(e)) / SR
        x = sum(saws(f * r * t, max(1, min(14, int(SR * 0.3 / (f * r)))), (1, 1.004)) for r in (1, 1.4983, 2))
        return B.lp(np.tanh(2.6 * x), 4200) * 0.42 * e
    if kind == 'mute':                                      # ブリッジミュート
        e = B.adsr(n, 0.002, 0.055, 0.0, 0.03)
        t = np.arange(len(e)) / SR
        x = saws(f * t, min(top, 12), (1, 1.004)) + saws(f * 1.4983 * t, min(top, 8), (1,))
        return B.lp(np.tanh(2.6 * x), 2000) * 0.75 * e
    if kind == 'violin':                                    # 主役の バイオリン
        e = B.adsr(n, 0.028, 0.4, 0.85, 0.10)
        t = np.arange(len(e)) / SR
        ph = np.cumsum(f * (1 + 0.008 * np.clip((t - 0.12) / 0.2, 0, 1) * np.sin(2 * np.pi * 6.1 * t))) / SR
        return saws(ph, min(top, 13), (1, 1.003)) * 0.72 * e
    if kind == 'stab':                                      # みじかい ストリングス
        e = B.adsr(n, 0.008, 0.12, 0.3, 0.06)
        return saws(f * np.arange(len(e)) / SR, min(top, 10)) * 0.7 * e
    if kind == 'ebass':
        e = B.adsr(n, 0.003, 0.22, 0.6, 0.03)
        t = np.arange(len(e)) / SR
        return np.tanh(1.8 * B.harm(f * t, [1, 0.6, 0.4, 0.3, 0.2, 0.12, 0.08])) * 0.75 * e
    return B.voice(kind, m, dur, rng)


def drums(rng):
    def t(d):
        return np.arange(int(d * SR)) / SR
    k = t(0.26)
    kick = np.tanh(1.8 * np.sin(2 * np.pi * (46 * k + 5.5 * (1 - np.exp(-k * 38)))) * np.exp(-k * 13)) + 0.25 * rng.standard_normal(len(k)) * np.exp(-k * 320)
    s = t(0.28)
    nz = rng.standard_normal(len(s))
    snare = 0.75 * (nz - B.lp(nz, 700)) * np.exp(-s * 17) + 0.75 * np.sin(2 * np.pi * (185 * s + 0.6 * (1 - np.exp(-s * 60)))) * np.exp(-s * 24)
    h = t(0.05)
    nz = rng.standard_normal(len(h))
    hat = (nz - B.lp(nz, 7000)) * np.exp(-h * 95) * 0.5
    o = t(0.24)
    nz = rng.standard_normal(len(o))
    ohat = (nz - B.lp(nz, 6500)) * np.exp(-o * 15) * 0.42
    c = t(1.9)
    nz = rng.standard_normal(len(c))
    crash = (nz - B.lp(nz, 3800)) * np.exp(-c * 2.6) * 0.5

    def tom(f):
        x = t(0.3)
        return np.sin(2 * np.pi * (f * x + 1.3 * (1 - np.exp(-x * 28)))) * np.exp(-x * 11)
    return dict(k=kick, s=snare, h=hat, o=ohat, c=crash, a=tom(190), b=tom(140), d=tom(98), t=B.drum('taiko', rng))


# 16ぶ音符 16こで 1小節
BEAT = {
    'fan': dict(k='k.......k.......', s='................', h='................', t='t...t...t...t.tt'),
    'riff': dict(k='k..k..k.k..k..k.', s='....s.......s...', h='h.h.h.h.h.h.h.h.'),
    'a': dict(k='k.....k.k.k.....', s='....s.......s...', h='h.h.h.h.h.h.h.h.'),
    'a2': dict(k='k..k..k.k.k...k.', s='....s.......s..s', h='h.o.h.o.h.o.h.o.'),
    'b': dict(k='k.......k.k.....', s='........s.......', h='h...h...h...h...'),
    'b2': dict(k='k...k...k...k...', s='....s.......s...', h='h.h.h.h.h.h.h.h.'),
    'c': dict(k='k..k..k.k.kk..k.', s='....s..s....s...', h='o.h.o.h.o.h.o.h.'),
    'fill': dict(k='k...k...k...k...', s='....s...s.ss....', h='h.h.h.h.........', a='............a...', b='.............b..', d='..............dd'),
    'roll': dict(k='k...k...k...k...', s='s.s.s.s.ssssssss', h='................', c=''),
    'stop': dict(k='k...k...k.......', s='k...k...k.......'.replace('k', 's'), h='................'),
}


def main():
    rng = np.random.default_rng(2026)
    total = int(round((INTRO + BAR * len(SONG)) * SR))
    L, R = np.zeros(total), np.zeros(total)
    kit = drums(rng)

    def put(x, at, vol, pan=0.0):
        i = int(round(at * SR)) % total
        while len(x):
            k = min(len(x), total - i)
            L[i:i + k] += x[:k] * vol * (1 - max(0, pan))
            R[i:i + k] += x[:k] * vol * (1 + min(0, pan))
            x, i = x[k:], 0

    def hit(key, at, vol, pan=0.0):
        put(kit[key], at, vol, pan)

    cache = {}

    def play(kind, m, at, dur, vol, pan=0.0):
        key = (kind, m, round(dur, 4))
        if key not in cache:
            cache[key] = voice(kind, m, dur, rng)
        put(cache[key], at, vol, pan)

    # ---- 0〜1.75秒：暗やみから せりあがる ----
    n = int(INTRO * SR)
    t = np.arange(n) / SR
    u = t / INTRO
    nz = rng.standard_normal(n)
    riser = (nz - B.lp(nz, 1500)) * u ** 3 * 0.17
    ph = np.cumsum(110 * 2 ** (2.0 * u ** 1.6)) / SR
    riser += saws(ph, 10) * u ** 2.4 * 0.13
    low = np.sin(2 * np.pi * 58.27 * t) * np.minimum(1, t / 0.5) * 0.10
    put((riser + low) * np.minimum(1, (INTRO - 0.07 - t).clip(0) / 0.02), 0, 1.0)
    x = 0.0
    while x < INTRO - 0.1:                                 # だんだん はやく なる 太鼓
        hit('t', x, 0.06 + 0.17 * (x / INTRO) ** 2)
        x += max(0.07, 0.34 * (1 - x / INTRO) ** 0.8)
    scale = [0, 2, 4, 5, 7, 9, 10, 12, 14, 16, 17, 19, 21, 22, 24]
    for i, s in enumerate(scale):                           # チェンバロが かけあがる
        play('harpsi', 70 + s, INTRO - (len(scale) - i) * 0.052, 0.09, 0.05 + 0.10 * i / len(scale), -0.4 + 0.8 * i / len(scale))

    # ---- 曲 ----
    prev = ''
    for b, (ch, mel, part) in enumerate(SONG):
        t0 = INTRO + b * BAR
        root, q = B.chord(ch)
        base = 36 + root if root < 5 else 24 + root         # ベース（C2〜）
        tones = sorted(60 + (root + v) % 12 for v in q[:3])
        big = part in ('c', 'fan', 'riff', 'fill', 'roll', 'stop')
        chorus = part in ('c', 'fill', 'roll', 'stop', 'fan')

        # メロディ
        s = 0.0
        for tok in mel.split():
            nm, ln = tok.split(':')
            ln = float(ln)
            if nm != '-':
                m = B.midi(nm)
                at, d = t0 + s * STEP, ln * STEP * 0.95
                if part in ('a', 'b'):
                    play('violin', m, at, d, 0.31)
                    play('flute', m + (12 if m < 77 else 0), at, d, 0.07, 0.2)
                else:
                    play('violin', m, at, d, 0.30, -0.12)
                    play('lead', m, at, d, 0.14, 0.12)
                    if chorus:
                        play('brass', m - 12, at, d, 0.16)
                # ハモり（コードの 音で すぐ 下）
                if part != 'a':
                    h = max(k for k in range(m - 10, m - 2) if (k - root) % 12 in [v % 12 for v in q])
                    play('violin' if part != 'b' else 'choir', h, at, d, 0.11, 0.45)
            s += ln
        assert abs(s - 8) < 1e-6, (b + 1, s)

        # チェンバロ：16ぶ音符の アルペジオ（この 曲の 顔）
        if part != 'stop':
            up = [x + 12 for x in tones] + [tones[0] + 24]
            order = {'riff': (0, 1, 2, 3, 2, 1, 2, 3), 'c': (3, 2, 1, 2, 0, 1, 2, 1)}.get(part, (0, 1, 2, 1, 3, 1, 2, 1))
            for i in range(16):
                play('harpsi', up[order[i % 8]], t0 + i * STEP / 2, STEP * 0.5, 0.085 if part in ('a', 'b') else 0.07, 0.5 if i % 2 else 0.3)

        # ストリングス・合唱の ひびき
        for k, m in enumerate(tones):
            if part != 'stop':
                play('strings', m, t0, BAR, 0.055 if not big else 0.07, (-0.6, 0, 0.6)[k])
            if part in ('b', 'b2', 'c', 'fan', 'roll'):
                play('choir', m + (12 if chorus else 0), t0, BAR, 0.05, (0.5, 0, -0.5)[k])
        # かけあがる ストリングス（2小節ごと）
        if part in ('c', 'a2') and b % 2 == 1:
            sc = [0, 2, 4, 5, 7, 9, 10, 12]
            for i in range(8):
                play('stab', 72 + sc[i], t0 + (4 + i * 0.5) * STEP, STEP * 0.5, 0.07, -0.55)

        # ギター
        g = base + 12 if base < 36 else base
        if part in ('a', 'b2'):
            for i in range(8):
                for pan in (-0.8, 0.8):
                    play('mute', g, t0 + i * STEP, STEP * 0.5, 0.15 if i % 4 else 0.20, pan)
        elif part in ('riff', 'a2', 'c', 'fill'):
            for at, d in ((0, 3), (3, 3), (6, 2)):
                for pan in (-0.85, 0.85):
                    play('guitar', g, t0 + at * STEP, d * STEP * 0.93, 0.105, pan)
        elif part in ('fan', 'roll'):
            for pan in (-0.85, 0.85):
                play('guitar', g, t0, BAR * 0.98, 0.11, pan)
        elif part == 'stop':
            for at in (0, 2, 4):
                for pan in (-0.85, 0.85):
                    play('guitar', g, t0 + at * STEP, STEP * 0.8, 0.13, pan)
                for m in tones:
                    play('brass', m, t0 + at * STEP, STEP * 0.8, 0.09)

        # ベース
        if part == 'b':
            for i, o in ((0, 0), (3, 0), (4, 7), (6, 12)):
                play('ebass', base + o, t0 + i * STEP, STEP * 1.6, 0.26)
        elif part == 'stop':
            for at in (0, 2, 4):
                play('ebass', base, t0 + at * STEP, STEP * 0.8, 0.34)
        elif part == 'fan':
            play('ebass', base, t0, BAR * 0.95, 0.34)
        else:
            for i in range(8):
                o = 12 if part in ('c', 'a2', 'riff') and i % 2 else 0
                play('ebass', base + o, t0 + i * STEP, STEP * 0.85, 0.27)

        # ドラム
        vol = dict(k=0.40, s=0.30, h=0.10, o=0.12, a=0.3, b=0.3, d=0.33, t=0.34)
        pan = dict(h=0.3, o=0.3, a=0.4, b=0.0, d=-0.4)
        for key, pat in BEAT[part].items():
            for i, c in enumerate(pat):
                if c != '.':
                    v = vol[key]
                    if part == 'roll' and key == 's':
                        v *= 0.45 + 0.55 * i / 15
                    hit(key, t0 + i * STEP / 2, v, pan.get(key, 0))
        if part != prev or (b % 4 == 2 and part == 'c') or part == 'fan':
            hit('c', t0, 0.26 if big else 0.17, 0.25 if b % 2 else -0.25)
        prev = part

    # ---- もりあがりの 差（A は おさえて、登場と サビは 大きく） ----
    level = dict(fan=1.22, riff=1.05, a=0.84, a2=0.94, b=0.80, b2=0.90, roll=1.05, c=1.16, fill=1.10, stop=1.16)
    curve = np.interp(np.arange(total) / SR, *zip(*([(0, 1.0), (INTRO - 0.02, 1.0)] + [
        (INTRO + b * BAR + dt, level[part]) for b, (_, _, part) in enumerate(SONG) for dt in (0, BAR - 0.02)])))
    L, R = L * curve, R * curve

    # ---- しあげ ----
    wl, wr = np.zeros(total), np.zeros(total)
    for i, (d, g) in enumerate(((STEP * 3, 0.35), (STEP * 2, 0.25), (0.031, 0.5), (0.053, 0.45), (0.089, 0.4), (0.137, 0.33), (0.197, 0.25), (0.271, 0.18))):
        k = int(d * SR)
        wl += np.roll(L if i % 2 else R, k) * g
        wr += np.roll(R if i % 2 else L, k) * g
    X = np.stack([L + 0.13 * wl, R + 0.13 * wr], 1)
    X -= X.mean(0)
    X *= 0.215 / np.sqrt((X ** 2).mean())
    X = np.tanh(X * 1.25) / 1.25
    X *= 0.95 / max(0.95, np.abs(X).max())
    path = 'Data/Sound/BGM/title.ogg'
    subprocess.run(['ffmpeg', '-y', '-v', 'error', '-f', 's16le', '-ar', str(SR), '-ac', '2', '-i', '-', '-c:a', 'libvorbis', '-q:a', '5', path],
                   input=(X * 32767).astype('<i2').tobytes(), check=True)
    print('title.ogg %.2f秒 → TitleScene.cpp の BGM_FRAMES = %d' % (total / SR, round(total / SR * 60)))


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()
