#!/usr/bin/env python3
"""Writes gfx/pictures.json from map.json. Change the tables here, not there.

The region has the game as the disk has it, from 0x7C00 in the original's memory.
What the original moves down to 0x5B80 is still at its first place there.
"""
import json
import os
import sys

import orig
from orig import LOADED, MOVED_FROM, MOVED_TO, ROOT, SRC

HERE = os.path.dirname(os.path.abspath(__file__))
FIRST, SIZE = 0x7C00, 0x8400
with open(os.path.join(HERE, 'map.json')) as f:
    ITEMS = {i['id']: i for i in json.load(f)}
pictures = []


def region_pieces(first, size):
    out = []
    for n in range(first, first + size):
        o = orig.offset(n)
        if out and out[-1]['offset'] + out[-1]['length'] == o:
            out[-1]['length'] += 1
        else:
            out.append({'file': 1, 'offset': o, 'length': 1})
    return out


def picture(id_, palette, item=None, **more):
    i = ITEMS[item or id_]
    a = int(i['address'], 16)
    if a < 0x7F5C:
        a += MOVED_FROM - MOVED_TO
    if LOADED[a] != i['pieces'][0]['offset'] or SRC[int(i['address'], 16)] != LOADED[a]:
        sys.exit(id_ + ': the map and the region differ')
    p = {'id': id_, 'region': 'game', 'address': '0x%04X' % a, 'kind': 'font' if i.get('count') else 'bitmap',
         'width_bytes': more.get('width', i.get('width_bytes')), 'height': more.get('height', i.get('height'))}
    if i.get('count'):
        p['count'] = i['count']
    if i.get('masked'):
        p['masked'] = True
    pictures.append(dict(p, sets=[palette]))


# Every second row of a sprite is from right to left. Its picture has a mask file,
# and that puts the right pixel in each place.
for i in ITEMS.values():
    if i['kind'] == 'zigzag' and i['id'] != 'panel/life':
        picture(i['id'], 'sprites')
for id_ in ('panel/logo', 'panel/score', 'panel/hi', 'panel/round', 'panel/life', 'font/letters'):
    picture(id_, 'common')
picture('brick/lines', 'bricks', 'ground/lines', width=6, height=8)
for id_ in ('boss/first', 'boss/doh', 'boss/mouth0', 'boss/mouth1', 'boss/mouth2', 'boss/mouth3'):
    picture(id_, 'boss')
for n in range(5):
    picture('ground/g%d' % n, 'ground%d' % n)

table = {
    'regions': [
        {'name': 'game', 'page': 48, 'first': '0x%04X' % FIRST, 'pieces': region_pieces(0x3000, SIZE)},
        {'name': 'music', 'page': 53, 'first': '0xC000', 'pieces': region_pieces(0x1C00, orig.MUSIC_SIZE)},
    ],
    'groups': [
        {'name': 'game', 'region': 'game', 'page': 54, 'pages': 7, 'pictures': sorted({p['id'].split('/')[0] for p in pictures})},
        {'name': 'music', 'region': 'music', 'page': 61, 'pages': 0, 'pictures': []},
    ],
    'sets': [{'name': 'bricks', 'first': 0, 'count': 176}, {'name': 'boss', 'first': 0, 'count': 128},
             {'name': 'common', 'first': 176, 'count': 80}, {'name': 'sprites', 'first': 0, 'count': 256}]
    + [{'name': 'ground%d' % n, 'first': 0, 'count': 32} for n in range(5)],
    'pictures': pictures,
    'data': [],
}


def dump(o):
    return json.dumps(o)


with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
    f.write('{\n')
    f.write(',\n'.join(' "%s": [\n%s\n ]' % (k, ',\n'.join('  ' + dump(o) for o in v)) if v else ' "%s": []' % k for k, v in table.items()))
    f.write('\n}\n')
print(len(pictures), 'pictures')
