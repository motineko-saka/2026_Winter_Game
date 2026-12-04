# 道（砂）の オートタイル（47まい）を 作る
import math
from PIL import Image

CS = 64
N, E, S, W, NE, SE, SW, NW = 1, 2, 4, 8, 16, 32, 64, 128

def reduce_mask(m):
    # ななめは、となりの2つが どちらも 道のときだけ 意味がある
    if not (m & N and m & E): m &= ~NE
    if not (m & S and m & E): m &= ~SE
    if not (m & S and m & W): m &= ~SW
    if not (m & N and m & W): m &= ~NW
    return m

MASKS = sorted({reduce_mask(m) for m in range(256)})
assert len(MASKS) == 47

E0 = 4.0     # 道の マスの はしに のこる 草の はば
R_OUT = 9.0  # 道の 出っぱった 角の まるみ
R_IN = 3.0   # 道の へこんだ 角（草が つき出る角）の まるみ

def wave(t):
    # ふちの ギザギザ（64で くりかえすので となりの マスと つながる）
    return 1.1 * math.sin(2 * math.pi * 3 * t / 64) + 0.7 * math.sin(2 * math.pi * 7 * t / 64 + 1.3)

def depth(mask, x, y):
    """道の内側への深さ（マイナスなら道の外＝草）"""
    px, py = x + 0.5, y + 0.5
    left, top = px < 32, py < 32
    hbit = W if left else E
    vbit = N if top else S
    dbit = (NW if left else NE) if top else (SW if left else SE)
    u = px if left else CS - px     # 横どなりの がわの はしまでの きょり
    v = py if top else CS - py      # 縦どなりの がわの はしまでの きょり
    hs, vs, ds = bool(mask & hbit), bool(mask & vbit), bool(mask & dbit)
    Du = u - E0 + wave(py)
    Dv = v - E0 + wave(px)
    if hs and vs:
        if ds:
            return 99.0
        # へこんだ角：角に 草が すこし 出る
        X, Y = Du + R_IN, Dv + R_IN
        if X > 0 and Y > 0: s = math.hypot(X, Y)
        elif X > 0: s = X
        elif Y > 0: s = Y
        else: s = max(X, Y)
        return s - R_IN
    if hs and not vs:
        return Dv
    if vs and not hs:
        return Du
    # 出っぱった角：まるくする
    X, Y = Du - R_OUT, Dv - R_OUT
    if X < 0 and Y < 0: sd = -math.hypot(X, Y)
    elif X < 0: sd = X
    elif Y < 0: sd = Y
    else: sd = min(X, Y)
    return sd + R_OUT

STYLES = {
    # (外がわ, [(深さの上限, 色) ...])  外がわが None なら 草チップの もようを そのまま使う
    'grass': (None, [(5, (54, 141, 74)), (7, (191, 155, 92))]),
    'concrete': ((146, 146, 146), [(3, (76, 75, 75)), (5, (93, 88, 79)), (7, (180, 170, 152))]),
}

def chip(ts, n):
    return ts.crop(((n % 10) * CS, (n // 10) * CS, (n % 10) * CS + CS, (n // 10) * CS + CS))

def make_tile(mask, sand, grass, style):
    outside, bands = STYLES[style]
    out = Image.new('RGBA', (CS, CS))
    sp, gp, op = sand.load(), grass.load(), out.load()
    for y in range(CS):
        for x in range(CS):
            d = depth(mask, x, y)
            if d < 0:
                op[x, y] = gp[x, y] if outside is None else outside + (255,)
                continue
            col = None
            for lim, c in bands:
                if d < lim:
                    col = c + (255,)
                    break
            op[x, y] = col if col else sp[x, y]
    return out

def build(src_png, dst_png, rows_before=20):
    ts = Image.open(src_png).convert('RGBA')
    base = ts.crop((0, 0, 640, rows_before * CS))
    sand, grass = chip(base, 11), chip(base, 40)
    # 300 番より あと（壁・橋など）が あれば そのまま のこす
    new = Image.new('RGBA', (640, max(ts.height, (rows_before + 10) * CS)), (0, 0, 0, 0))
    new.paste(ts, (0, 0))
    for si, style in enumerate(['grass', 'concrete']):
        start = 200 + si * 50
        for i, m in enumerate(MASKS):
            n = start + i
            new.paste(make_tile(m, sand, grass, style), ((n % 10) * CS, (n // 10) * CS))
    new.save(dst_png)

# つかいかた: python make_road_autotile.py Data/Image/Map/mapchip1.png Data/Image/Map/mapchip1.png
#   （チップ画像の 0〜199 番は そのままで、200〜299 番を 作りなおす）
if __name__ == "__main__":
    import sys
    build(sys.argv[1], sys.argv[2])
    print(MASKS)
