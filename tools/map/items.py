#!/usr/bin/env python3
"""Writes map.json: every part of the original, from the tables that lead to it.

Code is an item for each run that dis.py reaches from the start, the tables and
the patched jumps. An address with "bank": 1 is in the music's bank.
"""
import json
import os

import dis
import orig
from decode import (EFFECTS, O_EFFECTS, O_TUNES, TUNES, layouts, stream, word)
from orig import MEM, MUSIC, MUSIC_SRC, SRC, pieces

HERE = os.path.dirname(os.path.abspath(__file__))
items = []


def add(id_, kind, address, length, bank=0, **more):
    i = {'id': id_, 'kind': kind, 'pieces': pieces(address, length, MUSIC_SRC if bank else SRC), 'address': '0x%04X' % address}
    if bank:
        i['bank'] = 1
    items.append(dict(i, **more))


def part(id_, offset, length, kind='disk'):
    items.append({'id': id_, 'kind': kind, 'pieces': [{'file': 1, 'offset': offset, 'length': length}]})


def sprite(id_, address, columns, rows, used_by):
    add(id_, 'zigzag', address, columns * rows * 2, width_bytes=columns, height=rows, masked=True, used_by=used_by)


# The disk around the data
part('disk/info', 0, 256)
part('disk/track0', 256, 256)
part('disk/boot', 512, 512)
part('disk/speedlock', 1024, 4096)
for t in range(1, 40):
    part('disk/track%d' % t, 0x1400 + (t - 1) * 5376, 256)
    if t > 9:
        part('disk/empty%d' % t, 0x1500 + (t - 1) * 5376, 5120)
add('loading/screen', 'screen', 0x4000, 6912, used_by='the loader')
items.append({'id': 'disk/after_screen', 'kind': 'disk', 'pieces': [{'file': 1, 'offset': orig.offset(6912), 'length': 256}]})
items.append({'id': 'disk/after_music', 'kind': 'disk', 'pieces': [{'file': 1, 'offset': orig.offset(0x1C00 + orig.MUSIC_SIZE), 'length': 5120 - orig.MUSIC_SIZE}]})

# Levels
add('level/kinds', 'bytes', 0x5B80, 16, used_by='an alien that comes in: its first picture and how many, by the kind in the layout')
found, end = layouts()
for n, l in enumerate(found):
    after = found[n + 1][0] if n + 1 < len(found) else end
    add('level/r%02d%s' % (n // 2 + 1, 'lr'[n & 1]), 'level', l[0], after - l[0])

# Pictures
part_of_7c00 = 895
items.append({'id': 'unused/before_loader', 'kind': 'unused', 'pieces': [{'file': 1, 'offset': orig.LOADED[0x7C00], 'length': part_of_7c00}],
              'used_by': 'loaded to 0x7C00 and written over by the start-up: bytes of an older build'})
sprite('shot/laser', 0x780A, 3, 10, 'shots')
add('font/letters', 'font', 0x78FA, 104 * 8, width_bytes=1, height=8, count=104, used_by='print 0x9AFC')
add('panel/logo', 'bitmap', 0x7CB9, 128, width_bytes=8, height=16, used_by='the panel, the high scores')
add('panel/score', 'bitmap', 0x7D39, 108, width_bytes=6, height=18, used_by='the panel')
add('panel/round', 'bitmap', 0x7DA5, 108, width_bytes=6, height=18, used_by='the panel')
add('panel/hi', 'bitmap', 0x7E11, 72, width_bytes=4, height=18, used_by='the panel')
sprite('mover/on', 0xA9A4, 2, 8, 'a brick that moves and breaks')
add('mover/on_copies', 'copies', 0xA9C4, 144, used_by='the same, moved by 2, 4 and 6')
sprite('mover/solid', 0xAA54, 2, 8, 'a brick that moves when hit')
add('mover/solid_copies', 'copies', 0xAA74, 144, used_by='the same, moved by 2, 4 and 6')
sprite('ball/mega', 0xAB04, 2, 9, 'the ball that breaks everything')
sprite('ball/normal', 0xAB28, 2, 9, 'the ball')
PILLS = ('twin', 'ghost', 'catch', 'laser', 'disrupt', 'five', 'slow', 'grow', 'exit', 'shrink', 'scroll', 'life', 'mystery')
for n, name in enumerate(PILLS):
    sprite('pill/' + name, 0xA146 + 44 * n, 2, 11, 'a pill of type %d' % (n + 1))
add('pill/no_type', 'unused', 0xA382, 32)
BATS = ('w0', 'w1', 'w2', 'w3', 'w4', 'laser', 'in1', 'in2', 'in3', 'in4')
for n, name in enumerate(BATS):
    a = word(0xA986 + 2 * n)
    after = word(0xA988 + 2 * n) if n < 9 else 0xA986
    sprite('bat/' + name, a, (after - a) // 26, 13, 'the table at 0xA986, picture %d' % n)
for n in range(35):
    sprite('alien/a%02d' % n, 0xE00E + 114 * n, 3, 19, 'the table at 0x9E6D')
add('boss/first', 'bitmap', 0xEFA4, 480, width_bytes=10, height=48, used_by='round 17')
add('boss/doh', 'bitmap', 0xF184, 480, width_bytes=6, height=80, used_by='round 34')
for n in range(4):
    add('boss/mouth%d' % n, 'bitmap', 0xF364 + 36 * n, 36, width_bytes=2, height=18, used_by='round 34, over boss/doh')
for n in range(5):
    add('ground/g%d' % n, 'bitmap', 0xF3F4 + 34 * n, 32, width_bytes=2, height=16, used_by='rounds, by the low 2 bits. 4: the bosses')
    add('ground/colours%d' % n, 'bytes', 0xF414 + 34 * n, 2, used_by='in shadow, in light')
add('boss/fade', 'bytes', 0xF49E, 56, used_by='a boss that dies, the last 8 bytes first')
sprite('panel/life', 0xF4D6, 2, 6, 'lives')

# Texts and tables
add('text/intro', 'texts', 0xF4EE, 0xF60C - 0xF4EE)
add('text/end', 'texts', 0xF60C, 0xF7A9 - 0xF60C)
add('text/heads', 'text', 0xF91B, 20)
add('text/cheat', 'text', 0xFA3F, 15)
add('text/scores', 'text', 0xFA96, 120)
add('text/cheat_name', 'text', 0xFA84, 6)
add('text/top', 'text', 0x9A8F, 25)
add('text/sides', 'bytes', 0x9AD0, 30)
add('table/letter', 'bytes', 0xFA83, 1, used_by='the colour of a text')
add('table/names', 'bytes', 0xFA80, 3)
add('table/names2', 'bytes', 0xFA8A, 12)
add('table/names_room', 'bytes', 0xFB0E, 18)
add('table/hi', 'bytes', 0x7C3A, 11, used_by='the score, the high score, the number of the round')
add('table/panel_colours', 'bytes', 0x7FC3, 23)
add('table/angles', 'bytes', 0x9B34, 64, used_by='a ball: the step of y, then of x, in 256ths')
add('table/print_at', 'bytes', 0x9B31, 3)
add('table/bricks_now', 'bytes', 0x9B74, 178)
add('table/bricks_room', 'bytes', 0x9C26, 176)
add('table/room2', 'bytes', 0x9CD6, 0x9CF7 - 0x9CD6)
add('table/brick_colours', 'bytes', 0x9CF7, 16)
add('table/points', 'bytes', 0x9D07, 16)
add('table/state', 'bytes', 0x9D17, 0x9E6D - 0x9D17, used_by='work space')
add('table/aliens', 'pointers', 0x9E6D, 304, used_by='the draw of an alien: 4 copies of each picture')
add('table/state2', 'bytes', 0x9F9D, 3)
add('ground/lines', 'bytes', 0x9FA0, 96, used_by='16 lines: the ground, a brick, a hard brick')
add('table/things', 'bytes', 0xA000, 0xA0C0 - 0xA000, used_by='work space: 16 balls, 8 moving bricks, 12 shots')
add('table/ways', 'bytes', 0xA0C0, 16, used_by='an alien that walks: x and y for each of 8 ways')
add('table/pills_now', 'bytes', 0xA0D0, 10)
add('table/pills', 'pointers', 0xA0DA, 26, used_by='the routine of each pill')
add('table/things2', 'bytes', 0xA0F6, 0xA146 - 0xA0F6, used_by='work space: 7 aliens')
add('table/bats', 'pointers', 0xA986, 20)
add('table/bat_widths', 'bytes', 0xA99A, 10)
add('table/bat_ways', 'bytes', 0x8B41, 25, used_by='a bat that grows or shrinks: its pictures')
add('table/boss', 'bytes', 0x7808, 2)
add('table/copies', 'copies', 0xAB4C, 0xB14C - 0xAB4C, used_by='work space: the ball and the bat, moved by 1 to 7')

# What no code uses, and work space that is not zero in the file
add('unused/key_wait', 'unused', 0x853B, 32, used_by='waits for no key and then for a key. Nothing calls it')
add('unused/call_cb02', 'unused', 0x7EDC, 19, used_by='a call of 0xCB02 in bank 1. Nothing calls it')
add('unused/source1', 'unused', 0x7F15, 32, used_by='source text of the assembler')
add('unused/source2', 'unused', 0xD501, 767, used_by='source text of the assembler')
add('unused/source3', 'unused', 0xD800, 2062, used_by='source text of the assembler')
add('table/w8001', 'bytes', 0x8001, 256, used_by='zero, then the interrupt vectors')
add('unused/before_code', 'unused', 0x77AD, 19)
add('unused/end', 'unused', 0xFB20, 0x4E0)
add('unused/no_type_routine', 'unused', 0xA0F4, 2)
for a, n in ((0x8471, 1), (0x8892, 5), (0x7FA9, 1), (0x914E, 2), (0x97A6, 9)):
    add('table/w%04x' % a, 'bytes', a, n, used_by='work space, or code that is written over')
add('table/copies2', 'copies', 0x7846, 180, used_by='work space: the laser moved by 2, 4 and 6')
add('table/vectors', 'bytes', 0x7FDA, 39, used_by='zero, then the interrupt vectors')

# Music
add('music/tunes', 'pointers', O_TUNES, 8 * TUNES, 1)
add('music/notes', 'bytes', 0xC987, 192, 1, used_by='the period of each of 96 notes')
starts, tables, seen = [], {}, {}
for n in range(TUNES):
    starts += [(word(O_TUNES + 8 * n + 2 * v, MUSIC), 'music/t%dv%d' % (n, v)) for v in range(3)]
while starts:
    a, name = starts.pop(0)
    if a in seen:
        continue
    seen[a] = name
    _, after, calls, more = stream(a)
    tables.update(more)
    if not any(s < a < t for s, t, _ in seen.get('runs', [])):
        seen.setdefault('runs', []).append((a, after, name))
    starts += [(c, 'music/s%04x' % c) for c in calls]
for a, after, name in seen.pop('runs'):
    add(name, 'tune', a, min(after, 0xCF97) - a, 1)
for a, n in sorted(tables.items()):
    add('music/%s_%04x' % ({15: 'pitch', 9: 'volume', 32: 'times'}[n], a), 'bytes', a, n, 1)
add('music/effects', 'pointers', O_EFFECTS + 2, 2 * EFFECTS, 1)
add('music/order', 'bytes', 0xCFB5, 14, 1, used_by='the voice of each effect, always 0')
for n in range(1, EFFECTS + 1):
    a = word(O_EFFECTS + 2 * n, MUSIC)
    add('effect/e%02d' % n, 'effect', a, 9, 1)
    v = word(a + 6, MUSIC)
    if not any(i.get('address') == '0x%04X' % v and i.get('bank') for i in items):
        add('music/volume_%04x' % v, 'bytes', v, 9, 1)
    p = word(a + 2, MUSIC)
    if not any(i.get('address') == '0x%04X' % p and i.get('bank') for i in items):
        add('music/pitch_%04x' % p, 'bytes', p, 15, 1)

add('music/voices', 'bytes', 0xC279, 0xC4A4 - 0xC279, 1, used_by='work space of voice A, from 0xC400')
add('music/voice_b', 'bytes', 0xC587, 0xC6A8 - 0xC587, 1, used_by='work space of voice B, from 0xC600')
add('music/mixer', 'bytes', 0xC7DA, 1, 1)
add('music/voice_c', 'bytes', 0xC7EF, 0xC8A8 - 0xC7EF, 1, used_by='work space of voice C, from 0xC800')
add('music/effect_now', 'bytes', 0xC0A8, 1, 1)
add('unused/music_start', 'unused', 0xC0A9, 32, 1, used_by='routines of the player that nothing calls')
add('unused/music_calls', 'unused', 0xC0D9, 39, 1, used_by='is a tune on, and a call for each effect')
add('unused/times_ca67', 'unused', 0xCA67, 64, 1)
add('unused/times_cac7', 'unused', 0xCAC7, 64, 1)
add('unused/pitch_cb43', 'unused', 0xCB43, 15, 1)
add('unused/pitch_cb61', 'unused', 0xCB61, 15, 1)
add('unused/volume_cc81', 'unused', 0xCC81, 9, 1)
add('unused/effect0', 'unused', 0xCF97, 2, 1)
add('unused/player_copy', 'unused', 0xD041, 0xD305 - 0xD041, 1, used_by='a second copy of the player')

# Code, and what is left in between
def code_items(bank):
    taken = [False] * 65536
    for i in items:
        if 'address' in i and i.get('bank', 0) == bank:
            a = int(i['address'], 16)
            for p in range(a, a + sum(x['length'] for x in i['pieces'])):
                taken[p] = True
    if bank:
        dis.use_music()
    code, _, _ = dis.trace(dis.MUSIC_ENTRIES if bank else dis.ENTRIES)
    reach = [False] * 65536
    for pc, (n, _) in code.items():
        for p in range(pc, pc + n):
            reach[p] = not taken[p]
    a = 0x5B80
    while a < 65536:
        if reach[a]:
            b = a
            while b < 65536 and reach[b]:
                b += 1
            add('code/%s%04x' % ('m' if bank else '', a), 'code', a, b - a, bank)
            a = b
        else:
            a += 1


code_items(0)
code_items(1)
for i in items:
    if i['kind'] == 'code':
        i['kind'] = 'code'
items.sort(key=lambda i: (i['pieces'][0]['offset'], i['id']))
with open(os.path.join(HERE, 'map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
print(len(items), 'items')
