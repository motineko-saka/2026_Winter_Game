# -*- coding: utf-8 -*-
"""
追加の 技（Tools/move_pack_data.py）を ゲームに 入れる。

  python Tools/move_pack.py            … エフェクトを 作り、Move.csv・MoveAnim.csv・MonsterLearnset.csv を 書きかえる
  python Tools/move_pack.py --dry      … 何が 作られるかを 出すだけ（ファイルは かえない）
  python Tools/move_pack.py --no-fx    … エフェクトの 画像は 作らない（CSV だけ 書きかえる）

なんど 実行しても おなじに なる（前に 足した ぶんを 消してから 足しなおす）：
  Move.csv            … 技ID 200 から（PACK_FIRST_ID〜999 の 行を 作りなおす。1000 から あとは Tools/make_battle_ext.py）
  MoveAnim.csv        … エフェクトID 600 から（PACK_FX_FIRST 以上の 行を 作りなおす）
  MonsterLearnset.csv … 技ID 200 以上を おぼえる 行を 作りなおす

ひつようなもの：Pillow と numpy。CSV は Shift-JIS（cp932）で 読み書きする。
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_move_effects as fx          # noqa: E402
from move_pack_data import MOVES        # noqa: E402

CSV_DIR = os.path.join('Data', 'CSVData')
ENC = 'cp932'
PACK_FIRST_ID = 200         # 足す 技の 最初の ID
PACK_FX_FIRST = 600         # 足す エフェクトの 最初の ID（相手の 位置に 出る もの）
PACK_FULL_FIRST = 800       # 画面を またぐ エフェクトの 最初の ID（2つ ずつ つかう）

TYPE_PAL = {
    'NORMAL': 'normal', 'FIRE': 'fire', 'WATER': 'blue', 'WIND': 'wind', 'JEWELRY': 'jewel', 'MACHINE': 'machine',
    'SPIRIT': 'spirit', 'LIGHT': 'light', 'DARK': 'dark', 'DRAGON': 'dragon', 'SOUND': 'sound', 'ILLUSION': 'illusion',
    'KARMA': 'karma', 'ICE': 'ice', 'POISON': 'poison', 'SOIL': 'earth', 'MARTIAL_COMBAT': 'fight', 'GOD': 'god',
}

# 相手（または 自分）の 位置に 出る 形 → (関数, 引数, コマ数, 位置)
SQUARE = {
    'hit':     (fx.fx_impact,  {}, 10, 'TARGET'),
    'big':     (fx.fx_impact,  {'rays': 12, 'big': 1.3}, 12, 'TARGET'),
    'slash':   (fx.fx_slash,   {'count': 3}, 12, 'TARGET'),
    'blade':   (fx.fx_slash,   {'count': 1, 'claw': False, 'angle': -1.0}, 12, 'TARGET'),
    'bite':    (fx.fx_bite,    {}, 12, 'TARGET'),
    'rush':    (fx.fx_rush,    {'hits': 5}, 14, 'TARGET'),
    'kick':    (fx.fx_rush,    {'hits': 2, 'fist': False}, 12, 'TARGET'),
    'slam':    (fx.fx_quake,   {}, 14, 'TARGET'),
    'quake':   (fx.fx_quake,   {}, 16, 'TARGET'),
    'flame':   (fx.fx_flame,   {'n': 18}, 14, 'TARGET'),
    'storm':   (fx.fx_flame,   {'height': 1.3, 'n': 44}, 16, 'TARGET'),
    'spiral':  (fx.fx_spiral,  {'arms': 5, 'tight': 1.2}, 16, 'TARGET'),
    'tornado': (fx.fx_spiral,  {'arms': 4, 'tight': 1.5, 'tornado': True}, 16, 'TARGET'),
    'splash':  (fx.fx_splash,  {}, 12, 'TARGET'),
    'bubbles': (fx.fx_bubbles, {}, 14, 'TARGET'),
    'rocks':   (fx.fx_fall,    {'n': 8, 'kind': 'rock'}, 14, 'TARGET'),
    'meteor':  (fx.fx_fall,    {'n': 8, 'kind': 'meteor'}, 16, 'TARGET'),
    'snow':    (fx.fx_fall,    {'n': 18, 'kind': 'snow'}, 16, 'TARGET'),
    'petal':   (fx.fx_fall,    {'n': 24, 'kind': 'petal'}, 16, 'TARGET'),
    'icicle':  (fx.fx_fall,    {'n': 7, 'kind': 'icicle'}, 14, 'TARGET'),
    'gas':     (fx.fx_gas,     {}, 14, 'TARGET'),
    'bolt':    (fx.fx_bolt,    {'count': 3}, 14, 'TARGET'),
    'sparks':  (fx.fx_sparks,  {}, 14, 'TARGET'),
    'pillar':  (fx.fx_pillar,  {}, 16, 'TARGET'),
    'void':    (fx.fx_void,    {}, 16, 'TARGET'),
    'wisps':   (fx.fx_wisps,   {}, 16, 'TARGET'),
    'chains':  (fx.fx_chains,  {}, 14, 'TARGET'),
    'hearts':  (fx.fx_hearts,  {}, 14, 'TARGET'),
    'rainbow': (fx.fx_rainbow, {}, 14, 'TARGET'),
    'gear':    (fx.fx_gear,    {}, 12, 'TARGET'),
    'drill':   (fx.fx_gear,    {'drill': True}, 12, 'TARGET'),
    'vines':   (fx.fx_vines,   {}, 12, 'TARGET'),
    'flare':   (fx.fx_flare,   {}, 12, 'TARGET'),
    'eyes':    (fx.fx_eyes,    {}, 12, 'TARGET'),
    'zzz':     (fx.fx_zzz,     {}, 16, 'TARGET'),
    'heal':    (fx.fx_heal,    {}, 16, 'USER'),
}
FULL = ('orb', 'shard', 'ring', 'beam', 'wave')     # 自分 → 相手


def parse_spec(spec, move_type):
    """エフェクトの 書き方を (形, パレット, 大きさ, 数) に する"""
    pal = TYPE_PAL[move_type]
    if '@' in spec:
        spec, pal = spec.split('@', 1)
    size, count = None, 1
    if ':' in spec:
        spec, rest = spec.split(':', 1)
        if 'x' in rest:
            a, b = rest.split('x', 1)
            size, count = float(a), int(b)
        else:
            size = float(rest)
    return spec, pal, size, count


def existing_ids():
    """もう ある エフェクトの 名前 → (自分用ID, 相手用ID)"""
    table = {}
    for e in fx.EFFECTS:
        table[e[1][3:]] = (e[0], e[0] + 1 if e[6] else e[0])
    for e in fx.FULL_BEAMS:
        table['full_beam_' + e[1][len('fx_fullbeam_'):]] = (e[0], e[0] + 1)
    for e in fx.FULL_TRAVELS:
        table[e[1][3:]] = (e[0], e[0] + 1)
    return table


_ENC_OF = {}


def read_csv_lines(path):
    """Shift-JIS（cp932）の CSV を 読む（UTF-8 で 保存されて いれば そのまま 読み、書くときも UTF-8 の まま）"""
    b = open(path, 'rb').read()
    try:
        raw = b.decode('utf-8')
        enc = 'utf-8'
    except UnicodeDecodeError:
        raw = b.decode(ENC)
        enc = ENC
    _ENC_OF[path] = enc
    nl = '\r\n' if '\r\n' in raw else '\n'
    return raw.split(nl), nl


def write_csv_lines(path, lines, nl):
    while lines and lines[-1] == '':
        lines.pop()
    open(path, 'wb').write((nl.join(lines) + nl).encode(_ENC_OF.get(path, ENC)))


def plan():
    """技と エフェクトの 一覧を 作る"""
    have = existing_ids()
    new_square = {}     # key → (id, name, func, frames, pos, kwargs)
    new_full = {}       # key → (id, name, entry)
    moves = []
    next_sq = PACK_FX_FIRST
    next_full = PACK_FULL_FIRST
    mid = PACK_FIRST_ID
    for mtype, block in MOVES.items():
        for row in [r for r in block.strip().split('\n') if r.strip()]:
            name, power, acc, pp, prio, eff, val, chance, cat, spec, desc = row.split('|')
            if spec.startswith('='):
                a, b = have[spec[1:]]
            else:
                kind, pal, size, count = parse_spec(spec, mtype)
                if kind in FULL:
                    sz = size if size is not None else (0.85 if kind == 'beam' else 1.0)
                    key = (kind, pal, sz, count)
                    # もう ある 画面を またぐ エフェクトと おなじなら それを つかう
                    reuse = None
                    for e in fx.FULL_TRAVELS:
                        if (e[2], e[3], e[4], e[5]) == key:
                            reuse = e[0]
                    for e in fx.FULL_BEAMS:
                        if kind == 'beam' and (e[2], e[3]) == (pal, sz) and not e[4]:
                            reuse = e[0]
                    if reuse is None:
                        if key not in new_full:
                            fname = 'fx_p_%s_%s%s%s' % (kind, pal, '' if size is None else '_%d' % round(sz * 10), '' if count == 1 else '_x%d' % count)
                            if kind == 'beam':
                                entry = (next_full, fname, pal, sz, False)
                            else:
                                entry = (next_full, fname, kind, pal, sz, count, kind == 'ring' and pal == 'sound')
                            new_full[key] = (next_full, fname, entry)
                            next_full += 2
                        reuse = new_full[key][0]
                    a, b = reuse, reuse + 1
                else:
                    func, base_kw, frames, pos = SQUARE[kind]
                    kw = dict(base_kw)
                    kw['pal'] = pal
                    if size is not None:
                        if kind in ('void',):
                            kw['size'] = size
                        elif kind in ('big', 'hit'):
                            kw['big'] = size
                    key = (kind, tuple(sorted(kw.items())))
                    if key not in new_square:
                        fname = 'fx_p_%s_%s%s' % (kind, pal, '' if size is None else '_%d' % round(size * 10))
                        new_square[key] = (next_sq, fname, func, frames, pos, kw)
                        next_sq += 1
                    a = b = new_square[key][0]
            moves.append(dict(id=mid, name=name, type=mtype, power=int(power), acc=int(acc), pp=int(pp), prio=int(prio),
                              eff=eff, val=int(val), chance=int(chance), cat=cat, a=a, b=b, desc=desc))
            mid += 1
    return moves, new_square, new_full


def build_effects(new_square, new_full):
    lines = []
    for key, (eid, name, func, frames, pos, kw) in sorted(new_square.items(), key=lambda kv: kv[1][0]):
        lines += fx.csv_lines(fx.build((eid, name, func, frames, 4, pos, False, kw)))
        print('made', name, flush=True)
    for key, (eid, name, entry) in sorted(new_full.items(), key=lambda kv: kv[1][0]):
        lines += fx.build_full(entry)
        print('made', name, flush=True)
    return lines


def fx_csv_lines_only(new_square, new_full):
    """画像を 作らずに CSV の 行だけ（--no-fx）"""
    lines = []
    for key, (eid, name, func, frames, pos, kw) in sorted(new_square.items(), key=lambda kv: kv[1][0]):
        lines.append('%d,Data/Image/Effect/%s.png,%d,%d,%d,%d,4,100,1,NORMAL,%s' % (eid, name, fx.FRAME, fx.FRAME, frames, frames, pos))
    for key, (eid, name, entry) in sorted(new_full.items(), key=lambda kv: kv[1][0]):
        for k, suffix in enumerate(('_a', '_b')):
            lines.append('%d,Data/Image/Effect/%s%s.png,%d,%d,%d,%d,%d,100,1,NORMAL,CENTER' % (eid + k, name, suffix, fx.FULL_W, fx.FULL_H, fx.FULL_FRAMES, fx.FULL_COLS, fx.FULL_FTIME))
    return lines


def write_moves(moves):
    path = os.path.join(CSV_DIR, 'Move.csv')
    lines, nl = read_csv_lines(path)
    keep = [l for l in lines if not (l[:1].isdigit() and PACK_FIRST_ID <= int(l.split(',')[0]) < 1000) and not l.startswith('# ---- 追加の 技')]
    keep = [l for l in keep if l != '']
    keep.append('# ---- 追加の 技（Tools/move_pack.py で 作った。データは Tools/move_pack_data.py）----')
    for m in moves:
        keep.append('%d,%s,%s,%d,%d,%d,%d,%s,%d,%d,%s,%d,%d,%s' % (
            m['id'], m['name'], m['type'], m['power'], m['acc'], m['pp'], m['prio'], m['eff'], m['val'], m['chance'],
            m['desc'], m['a'], m['b'], m['cat']))
    write_csv_lines(path, keep, nl)


def write_anims(lines_new):
    path = os.path.join(CSV_DIR, 'MoveAnim.csv')
    lines, nl = read_csv_lines(path)
    keep = [l for l in lines if not (l[:1].isdigit() and int(l.split(',')[0]) >= PACK_FX_FIRST) and not l.startswith('# ---- 追加の 技の エフェクト')]
    keep = [l for l in keep if l != '']
    keep.append('# ---- 追加の 技の エフェクト（Tools/move_pack.py）。600〜 相手の 位置、800〜 画面を またぐ（自分用・相手用の 2つ ずつ） ----')
    keep += sorted(lines_new, key=lambda l: int(l.split(',')[0]))
    write_csv_lines(path, keep, nl)


def learn_level(m, rnd):
    """おぼえる レベル。いりょくが 高いほど おそい。Lv8 より 前には おぼえない（序盤の バランスを かえない）"""
    if m['power'] == 0:
        lv = rnd.randint(10, 44)
    else:
        lv = int(6 + (m['power'] - 20) * 0.5) + rnd.randint(-3, 3)
        if m['prio'] > 0:
            lv -= 4
    return max(8, min(70, lv))


def write_learnsets(moves):
    master = os.path.join(CSV_DIR, 'MonsterMaster.csv')
    mon_lines, _ = read_csv_lines(master)
    monsters = []
    for l in mon_lines:
        c = l.split(',')
        if c and c[0].isdigit() and len(c) > 3 and c[2]:
            monsters.append((int(c[0]), c[2], c[3] if len(c) > 3 else ''))
    by_type = {}
    for m in moves:
        by_type.setdefault(m['type'], []).append(m)

    path = os.path.join(CSV_DIR, 'MonsterLearnset.csv')
    lines, nl = read_csv_lines(path)
    keep = [l for l in lines if not (l[:1].isdigit() and len(l.split(',')) >= 3 and l.split(',')[2].strip().isdigit()
                                     and PACK_FIRST_ID <= int(l.split(',')[2]) < 1000) and not l.startswith('# ---- 追加の 技を おぼえる')]
    keep = [l for l in keep if l != '']
    added = ['# ---- 追加の 技を おぼえる（Tools/move_pack.py。タイプが あう 技を、いりょくに あわせた レベルで）----']
    learned = {}
    for mon_id, t1, t2 in monsters:
        rnd = random.Random(mon_id * 7919)
        picks = []
        for t, n_attack, n_status in ((t1, 5, 2), (t2, 2, 1)):
            if t not in by_type:
                continue
            pool = by_type[t]
            attacks = [m for m in pool if m['power'] > 0]
            status = [m for m in pool if m['power'] == 0]
            rnd.shuffle(attacks)
            rnd.shuffle(status)
            # こうげき技は よわい もの から つよい もの まで ばらける ように えらぶ
            attacks = sorted(attacks[:n_attack * 2], key=lambda m: m['power'])[::2][:n_attack]
            picks += attacks + status[:n_status]
        for m in picks:
            added.append('%d,%d,%d' % (mon_id, learn_level(m, rnd), m['id']))
        learned[mon_id] = set(m['id'] for m in picks)

    # どの モンスターも おぼえない 技が のこらない ように、その タイプの モンスターに じゅんばんに くばる
    used = set(i for ids in learned.values() for i in ids)
    for m in moves:
        if m['id'] in used:
            continue
        cands = [mid for mid, t1, t2 in monsters if m['type'] in (t1, t2)]
        if not cands:
            continue
        # タイプ1 が あう モンスターを さきに、おぼえる 技が すくない モンスターを えらぶ
        first = [mid for mid, t1, t2 in monsters if t1 == m['type']]
        pool = first if first else cands
        mon_id = min(pool, key=lambda mid: (len(learned[mid]), mid))
        learned[mon_id].add(m['id'])
        used.add(m['id'])
        added.append('%d,%d,%d' % (mon_id, learn_level(m, random.Random(mon_id * 31 + m['id'])), m['id']))
    write_csv_lines(path, keep + added, nl)
    return len(added) - 1, len(monsters)


if __name__ == '__main__':
    moves, new_square, new_full = plan()
    print('技', len(moves), '／新しい エフェクト（相手の 位置）', len(new_square), '／新しい エフェクト（画面を またぐ）', len(new_full))
    if '--dry' in sys.argv:
        for key, v in sorted(new_square.items(), key=lambda kv: kv[1][0]):
            print(v[0], v[1])
        for key, v in sorted(new_full.items(), key=lambda kv: kv[1][0]):
            print(v[0], v[1])
        sys.exit(0)
    fx_lines = fx_csv_lines_only(new_square, new_full) if '--no-fx' in sys.argv else build_effects(new_square, new_full)
    write_anims(fx_lines)
    write_moves(moves)
    n, mons = write_learnsets(moves)
    print('Move.csv に', len(moves), '個', '／MoveAnim.csv に', len(fx_lines), '行', '／MonsterLearnset.csv に', n, '行（', mons, '匹）')
