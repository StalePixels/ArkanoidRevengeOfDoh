#!/usr/bin/env python3
"""Compares the screen with one that this program makes from the state of the rules,
the finished pictures of art/ and the texts of the original. Every pixel counts.

usage: view.py [-r] [NAME ...]    games of test/rules/lists.txt. -r: the release build
Run test/rules/run.py first, and tools/masks.py png when art/ is empty. Needs
Pillow, and what next.py says.
"""
import concurrent.futures
import os
import subprocess
import sys

from PIL import Image

import next as run_next
from next import HERE, OUT, TOP

sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
from orig import MEM                                            # noqa: E402

RULES = os.path.join(TOP, 'build', 'test', 'rules')
CLEAR = 227
SIZES = dict(balls=96, movers=12, shots=36, pills=6, aliens=70, cells=768, bricks=176, looks=176, score=3, best=6)
ONES = '''aliens_n movers_n bat_x bat_w bat_pic bat_gap bat_has ghost_x game_has boss lives round_ round_shown door_pic door_pic_x exit_light mouth
 boss_colour scrolls'''.split()
FIELDS = list(SIZES.items()) + [(n, 1) for n in ONES]
BATS = 'w0 w1 w2 w3 w4 laser in1 in2 in3 in4'.split()
PILLS = 'twin ghost catch laser disrupt five slow grow exit shrink scroll life mystery'.split()
# The pass of each picture, by game
GAMES = {'r1r': (30, 85, 150), 'r4l': (100, 400, 900), 'r9r': (60, 300), 'pill1': (60, 260), 'pill2': (60, 120), 'pill4': (60, 235), 'mystery3': (200, 500, 900),
         'boss1': (40, 150), 'doh3': (30, 60, 90, 120, 150), 'r30r': (80, 700), 'r29r': (50, 100), 'r14r': (40, 120), 'pill11': (90, 91, 120)}
_cache = {}


def art(id_):
    if id_ not in _cache:
        im = Image.open(os.path.join(TOP, 'art', id_ + '.png'))
        p = im.getpalette()
        w, h = im.size
        px = im.tobytes()
        _cache[id_] = w, h, px, [tuple(round(v * 7 / 255) for v in p[3 * i:3 * i + 3]) for i in range(256)]
    return _cache[id_]


def render(s):
    """256 x 192 colours, 3 levels of 0 to 7 each."""
    g = 4 if s['boss'] else s['round_'] & 3
    ground, bricks, letters = art('ground/g%d' % g), art('brick/lines'), art('font/letters')
    common = letters[3]
    screen = [[common[236]] * 256 for _ in range(192)]
    dark = MEM[0xF414 + 34 * g]

    def put(x, y, colour):
        if 0 <= x < 256 and 0 <= y < 192:
            screen[y][x] = colour

    def pic(id_, x, y, more=0):
        w, h, px, pal = art(id_)
        for i, v in enumerate(px):
            if v != CLEAR:
                put(x + i % w, y + i // w, tuple(min(7, c + more) for c in pal[v]))

    def letter(n, x, y):
        for i in range(64):
            v = letters[2][n * 64 + i]
            if v != CLEAR:
                put(x + i % 8, y + i // 8, common[v])

    def digit(n, x, y):
        for r in range(16):
            for c in range(8):
                if letters[2][(48 + n) * 64 + r // 2 * 8 + c] != CLEAR:
                    put(x + c, y + r, common[209 + r // 2 if r < 8 else 213 + r // 2])

    for row in range(1, 24):
        for col in range(9, 31):
            c = s['cells'][row * 32 + col]
            for y in range(8):
                for x in range(8):
                    v = ground[2][((row * 8 + y - s['scrolls']) & 15) * 16 + (col - 1) % 2 * 8 + x]
                    put(col * 8 + x, row * 8 + y, ground[3][v + (16 if c == dark else 0)])
    for n in range(176):
        look = s['looks'][n]
        if not look:
            continue
        row, col, kind = n // 11, 29 - n % 11 * 2, s['bricks'][n] & 15
        ramp, level = kind * 8, s['cells'][(row + 1) * 32 + col + 1] >> 3 & 7
        if kind == 14:
            level = max(0, level - 2)
        if kind >= 12 and level:
            ramp = (152 if kind == 14 else 128) + (0 if level > 4 else 8 if level > 2 else 16)
        for y in range(8):
            for x in range(16):
                put(col * 8 + x, 8 + row * 8 + y, bricks[3][bricks[2][y * 48 + 16 * look + x] + ramp])
    if s['boss'] == 1:
        pic('boss/first', 120, 40, max(0, s['boss_colour'] - 0x43))
    elif s['boss']:
        pic('boss/doh', 136, 40)
        m = s['mouth']
        f = m // 16 if m < 0x40 else 3 if m < 0x80 else (255 - (m + 0x5D) % 256) // 16 % 4 if m < 0xA2 else 0
        if f or m >= 16:
            pic('boss/mouth%d' % f, 152, 83)
    for id_, x, y in (('logo', 0, 9), ('score', 8, 31), ('hi', 16, 78), ('round', 8, 135)):
        pic('panel/' + id_, x, y)
    for n in range(6):
        digit(s['score'][n // 2] >> (0 if n & 1 else 4) & 15, 8 + n * 8, 56)
        digit(s['best'][n] - 48, 8 + n * 8, 104)
    digit(s['round_shown'] >> 4, 24, 160)
    digit(s['round_shown'] & 15, 32, 160)
    for n in range(24):
        letter(MEM[0x9A8F + n], 64 + n * 8, 0)
    door = s['door_pic'], s['door_pic'] + 1, s['door_pic'] + 1, s['door_pic'] + 2
    for n in range(4 if s['door_pic_x'] else 0):
        letter(door[n], s['door_pic_x'] - 8 + 8 * n, 0)
    for n in range(23):
        k = MEM[0x9AD0 + n]
        if s['game_has'] & 1 and n >= 20:
            k = s['exit_light'] + n - 20
            k += 0x46 if k >= 0x20 else 0
        letter(k, 64, 8 + n * 8)
        letter(k, 248, 8 + n * 8)
    for n in range(min(s['lives'], 12) - 1):
        pic('panel/life', 72 + 16 * n, 186)

    # What moves: the lowest first
    for n in range(s['movers_n']):
        f, x, y = s['movers'][n * 3:n * 3 + 3]
        if f & 0x80:
            pic('mover/on' if f & 8 else 'mover/solid', x, y)
    for n in range(11, -1, -1):
        f, x, y = s['shots'][n * 3:n * 3 + 3]
        if f:
            pic('shot/laser', x, y)
    for n in range(s['aliens_n'] - 1, -1, -1):
        f, x, y, frame, _, first = s['aliens'][n * 10:n * 10 + 6]
        if f:
            k = (frame + first & 255) >> 2
            a = (MEM[0x9E6D + k * 8] | MEM[0x9E6E + k * 8] << 8) - 0xB14C
            pic('alien/a%02d' % (a // 456), x, y - 256 if y > 220 else y)
    for n in range(15, -1, -1):
        f, x, _, y, _, _ = s['balls'][n * 6:n * 6 + 6]
        if f & 0x40:
            pic('ball/mega' if s['game_has'] & 0x40 else 'ball/normal', x, y)
    for n in (1, 0):
        k, x, y = s['pills'][n * 3:n * 3 + 3]
        if k:
            pic('pill/' + PILLS[(k >> 4) - 1], x, y)
    xs = [s['bat_x']]
    if s['bat_has'] & 1:
        xs.append(s['bat_x'] + s['bat_gap'])
    elif s['bat_has'] & 2:
        d = (s['bat_x'] - s['ghost_x'] + 128) % 256 - 128
        xs += [s['ghost_x'] + ((d >> 1) * k >> 1) for k in (1, 2, 3)]
    for x in reversed(xs):
        pic('bat/' + BATS[s['bat_pic']], x, 176)
    return screen


def game(name):
    work = os.path.join(OUT, 'view-' + name)
    os.makedirs(work, exist_ok=True)
    got = os.path.join(work, 'state.txt')
    if os.path.exists(got):
        os.remove(got)
    env = {'A2_OUT': got, 'A2_LIST': os.path.join(RULES, name + '.list'), 'A2_LOG': os.path.join(RULES, name + '.original'),
           'A2_SYMBOLS': os.path.join(OUT, 'view-symbols.txt'), 'A2_FIELDS': os.path.join(OUT, 'view-fields.txt'), 'A2_SNAPS': ' '.join(map(str, GAMES[name]))}
    folder = run_next.run('view-' + name, 40 + max(GAMES[name]) // 24, probe=os.path.join(HERE, 'rules.lua'), env=env)
    lines = [l.split()[1] for l in open(got) if ' ' in l]
    snaps = os.path.join(folder, 'snap', 'tbblue')
    if not os.path.isdir(snaps):
        snaps = os.path.join(folder, 'snap')
    files = sorted(f for f in os.listdir(snaps) if f[:4].isdigit())
    out = []
    for k, p in enumerate(GAMES[name]):
        if p >= len(lines):
            out.append((False, '%s: no pass %d' % (name, p)))
            continue
        raw, s, at = bytes.fromhex(lines[p]), {}, 0
        for n, size in FIELDS:
            s[n] = raw[at] if size == 1 else raw[at:at + size]
            at += size
        want = render(s)
        im = Image.open(os.path.join(snaps, files[k])).convert('RGB')
        bad = []
        for y in range(192):
            for x in range(256):
                c = tuple(round(v * 7 / 255) for v in im.getpixel((104 - 8 + 2 * x, 48 + y)))
                if c != want[y][x]:
                    bad.append((x, y))
        if bad:
            pair = Image.new('RGB', (512, 192))
            for y in range(192):
                for x in range(256):
                    pair.putpixel((x, y), im.getpixel((96 + 2 * x, 48 + y)))
                    pair.putpixel((256 + x, y), tuple(v * 255 // 7 for v in want[y][x]))
            pair.resize((1536, 576), 0).save(os.path.join(work, 'pass%d.png' % p))
        out.append((not bad, '%s pass %d: %s' % (name, p, '%d pixels differ, from %s' % (len(bad), bad[:3]) if bad else 'every pixel is right')))
    return out


def main():
    os.makedirs(OUT, exist_ok=True)
    names = [n for n in sys.argv[1:] if n[0] != '-'] or list(GAMES)
    symbols = run_next.symbols()
    with open(os.path.join(OUT, 'view-symbols.txt'), 'w') as f:
        for n in [x for x, _ in FIELDS] + 'aliens next_at next_left round_next pass keys_read chance leave_points hits_left'.split():
            f.write('%s %d\n' % (n, symbols[n][1]))
    with open(os.path.join(OUT, 'view-fields.txt'), 'w') as f:
        f.write('\n'.join('%s %d' % x for x in FIELDS) + '\n')
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        results = [r for rs in pool.map(game, names) for r in rs]
    print('\n'.join(t for _, t in results))
    sys.exit(not all(g for g, _ in results))


main()
