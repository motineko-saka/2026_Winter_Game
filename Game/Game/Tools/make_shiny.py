# -*- coding: utf-8 -*-
"""色違いの 絵を 作る（もとの 絵の 色だけを かえる。かたち・ポーズ・黒い ふちは そのまま）

  python Tools/make_shiny.py            … まだ ない 絵だけ 作る（手で なおした 色違いは 上書きしない）
  python Tools/make_shiny.py 150        … 150番だけ 作りなおす
  python Tools/make_shiny.py all        … ぜんぶ 作りなおす

  Data/Image/Monster/番号/001_flont.png → 001_flont_shiny.png（背面も おなじ）。ゲームは この 名前の 絵が あれば つかう
  色の まわし方は 下の HUE（度）で きめる。書いていない ものは 番号から 自動で きまる
"""
import os
import sys

import numpy as np
from PIL import Image

DIR = 'Data/Image/Monster/'
# 図鑑番号: (色の まわし方（度）, あざやかさ, あかるさ)
HUE = {1: (300, 1.1, 1.0), 4: (40, 1.0, 1.05), 7: (72, 0.85, 1.05), 31: (190, 1.4, 1.0), 44: (300, 1.0, 1.0), 57: (200, 0.9, 1.0), 71: (150, 1.1, 1.0), 76: (205, 1.0, 1.0), 121: (315, 1.0, 1.0)}
AUTO = (150, 60, 210, 285, 110, 180, 320, 35)


def family():
    parent = {}
    for l in open('Data/CSVData/MonsterEvolution.csv', 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n'):
        c = l.split(',')
        if c[0].isdigit():
            parent.setdefault(int(c[1]), int(c[0]))
    return parent


def recolor(im, hue, sat, val):
    a = np.asarray(im.convert('RGBA')).astype(np.float32)
    rgb, alpha = a[..., :3] / 255.0, a[..., 3:]
    mx, mn = rgb.max(-1), rgb.min(-1)
    d = mx - mn
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    with np.errstate(all='ignore'):
        h = np.where(mx == r, (g - b) / d % 6, np.where(mx == g, (b - r) / d + 2, (r - g) / d + 4)) * 60
        s = np.where(mx > 0, d / mx, 0)
    h = np.nan_to_num(h)
    lum = rgb @ np.array([0.299, 0.587, 0.114], np.float32)
    h2 = (h + hue) % 360
    # 白や 灰色の ところには、うすく 金色を つける（白い モンスターでも ちがいが わかる ように）
    gray = np.clip((0.16 - s) / 0.16, 0, 1) * np.clip((mx - 0.30) / 0.3, 0, 1)
    s2 = np.clip(s * sat, 0, 1)
    h2 = np.where(gray > 0.5, 46, h2)
    s2 = np.where(gray > 0.5, 0.26, s2)
    c = mx * s2
    k = h2 / 60.0
    x = c * (1 - np.abs(k % 2 - 1))
    z = np.zeros_like(c)
    i = k.astype(int) % 6
    R = np.choose(i, [c, x, z, z, x, c]); G = np.choose(i, [x, c, c, x, z, z]); B = np.choose(i, [z, z, x, c, c, x])
    out = np.stack([R, G, B], -1) + (mx - c)[..., None]
    # もとの あかるさに 近づける（黄色 → 青で くらく なりすぎるのを ふせぐ）
    lum2 = out @ np.array([0.299, 0.587, 0.114], np.float32)
    gain = np.where(lum2 > 0.02, (lum / np.maximum(lum2, 0.02)) ** 0.6, 1.0) * val
    out = np.clip(out * gain[..., None], 0, 1)
    dark = mx < 0.16                              # 黒い ふち・影は そのまま
    out = np.where(dark[..., None], rgb, out)
    res = np.concatenate([out * 255.0, alpha], -1).round().astype(np.uint8)
    res[a[..., 3] == 0] = 0
    return Image.fromarray(res, 'RGBA')


def main(args):
    parent = family()
    count = 0
    for name in sorted((d for d in os.listdir(DIR) if d.isdigit()), key=int):
        n = int(name)
        if args and args[0] != 'all' and str(n) not in args:
            continue
        root = n
        while root in parent:
            root = parent[root]
        hue, sat, val = HUE.get(n, HUE.get(root, (AUTO[root % len(AUTO)], 1.0, 1.0)))
        for side in ('flont', 'back'):
            src = '%s%d/%03d_%s.png' % (DIR, n, n, side)
            dst = src[:-4] + '_shiny.png'
            if not os.path.exists(src) or (os.path.exists(dst) and not args):
                continue
            recolor(Image.open(src), hue, sat, val).save(dst)
            count += 1
    print('色違いの 絵', count, 'まい')


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main(sys.argv[1:])
