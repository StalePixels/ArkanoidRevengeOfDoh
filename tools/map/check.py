#!/usr/bin/env python3
"""Decodes every item of map.json and writes it to build/map/.

Stops when an item is outside the file or shares bytes with another, when a
pointer of a table leads to no item, when a layout, text or tune does not end
where the next thing starts. Then it lists the bytes that no item has. Needs
Pillow.
"""
import json
import os
import sys

from PIL import Image

import orig
from decode import DATA as TUNE_DATA, layouts, stream, word, zigzag, plain
from orig import DATA, MEM, MUSIC, MUSIC_SRC, OUT, SRC

HERE = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(HERE, 'map.json')) as f:
    items = json.load(f)
errors, owner, texts, tunes = [], [None] * len(DATA), [], []
at = {(i.get('bank', 0), int(i['address'], 16)): i for i in items if 'address' in i}


def save(id_, rows, colours=((0, 0, 0), (255, 255, 255), (90, 90, 160))):
    image = Image.new('RGB', (len(rows[0]), len(rows)))
    image.putdata([colours[v] for row in rows for v in row])
    path = os.path.join(OUT, id_ + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    image.save(path)


def code_at(a):
    return any(i['kind'] == 'code' and not i.get('bank') and s <= a < s + sum(p['length'] for p in i['pieces'])
               for (b, s), i in at.items() if not b)


ids = set()
for i in items:
    raw = b''.join(DATA[p['offset']:p['offset'] + p['length']] for p in i['pieces'])
    size = sum(p['length'] for p in i['pieces'])
    if i['id'] in ids:
        errors.append(i['id'] + ': twice')
    ids.add(i['id'])
    if len(raw) != size:
        errors.append(i['id'] + ': outside the file')
    for p in i['pieces']:
        for o in range(p['offset'], p['offset'] + p['length']):
            if owner[o]:
                errors.append('%s: shares bytes with %s' % (i['id'], owner[o]))
                break
            owner[o] = i['id']
    kind, bank = i['kind'], i.get('bank', 0)
    a = int(i['address'], 16) if 'address' in i else None
    if a is not None:
        src = MUSIC_SRC if bank else SRC
        if [src[a + n] for n in range(size)] != [o for p in i['pieces'] for o in range(p['offset'], p['offset'] + p['length'])]:
            errors.append(i['id'] + ': the address and the pieces differ')
    if kind == 'zigzag':
        save(i['id'], zigzag(a, i['width_bytes'], i['height']))
    elif kind in ('bitmap', 'font'):
        save(i['id'], plain(a, i['width_bytes'], i['height'] * i.get('count', 1)))
    elif kind == 'screen':
        save(i['id'], [[raw[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1
                        for x in range(256)] for y in range(192)])
    elif kind == 'pointers':
        for n in range(0, size, 8 if i['id'] == 'music/tunes' else 2):
            for k in range(0, 6 if i['id'] == 'music/tunes' else 2, 2):
                p = raw[n + k] | raw[n + k + 1] << 8
                if i['id'] == 'table/aliens':
                    good = 0xB14C <= p < 0xEFA4 and not (p - 0xB14C) % 114
                elif i['id'] == 'table/pills':
                    good = code_at(p)
                else:
                    good = (bank, p) in at
                if not good:
                    errors.append('%s: %04X is no item' % (i['id'], p))
    elif kind == 'texts':
        # A column, a text, 0, and how far to scroll; 0xFF ends the list
        n = 0
        while raw[n] != 255:
            end = raw.index(0, n)
            texts.append('%s: column %d, then %d lines up: %s' % (i['id'], raw[n] & 31, raw[end + 1], raw[n + 1:end].decode()))
            n = end + 2
        if n != size - 1:
            errors.append(i['id'] + ': does not end with the last text')
    elif kind == 'text':
        texts.append('%s: %r' % (i['id'], raw))
    elif kind == 'tune':
        parts, end, calls, tables = stream(a)
        if not all((1, c) in at or any(b and s < c < s + sum(p['length'] for p in j['pieces']) and j['kind'] == 'tune'
                                      for (b, s), j in at.items()) for c in calls):
            errors.append(i['id'] + ': a call leads to no item')
        for t, n in tables.items():
            if (1, t) not in at or sum(p['length'] for p in at[1, t]['pieces']) != n:
                errors.append('%s: %04X is no table of %d' % (i['id'], t, n))
        if end - a not in (size, size + 2) or (end - a != size and i['id'] != 'music/t4v2'):
            errors.append(i['id'] + ': does not end with its last code')
        tunes.append(i['id'] + ': ' + ', '.join(t for _, t in parts))

found, end = layouts()
if end != 0x77AD:
    errors.append('the layouts do not end at 77AD')
with open(os.path.join(OUT, 'levels.txt'), 'w') as f:
    for n, (a, count, alien, bricks) in enumerate(found):
        if (0, a) not in at:
            errors.append('layout %d is no item' % n)
        if n not in (0, 32, 33, 66, 67) and not any(bricks):
            errors.append('layout %d is empty' % n)
        f.write('round %d %s, %04X: %d aliens of kind %d\n' % (n // 2 + 1, 'left right'.split()[n & 1], a, count, alien))
        for r in range(16):
            f.write(' '.join('%02x' % v if v else '..' for v in bricks[r * 11:r * 11 + 11]) + '\n')
with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
    f.write('\n'.join(texts) + '\n')
with open(os.path.join(OUT, 'tunes.txt'), 'w') as f:
    f.write('\n'.join(tunes) + '\n')
missing = n = 0
while n < len(DATA):
    if owner[n] is None:
        start = n
        while n < len(DATA) and owner[n] is None:
            n += 1
        missing += n - start
        print('no item: offset %d to %d' % (start, n - 1))
    n += 1
print('%d items, %d errors, %d bytes in no item' % (len(items), len(errors), missing))
if errors:
    sys.exit('\n'.join(errors))
