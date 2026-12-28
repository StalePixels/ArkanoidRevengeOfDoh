"""Reads the original's pixels, and what the painters have in common.

A pixel of the original is INK (a set bit), PAPER (a clear bit) or OPEN (its
mask shows what is behind). A Canvas has those in `o` and the finished indexes
in `p`. x goes right and y down.
"""
import json
import os
import sys

from PIL import Image

import palette

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(1, os.path.join(ROOT, 'tools', 'map'))
import decode  # noqa: E402
from orig import MEM  # noqa: E402

PAPER, INK, OPEN = 0, 1, 2
AROUND4 = ((0, -1), (-1, 0), (1, 0), (0, 1))
AROUND8 = AROUND4 + ((-1, -1), (1, -1), (-1, 1), (1, 1))

with open(os.path.join(ROOT, 'gfx', 'pictures.json')) as f:
    TABLE = {p['id']: p for p in json.load(f)['pictures']}
with open(os.path.join(ROOT, 'tools', 'map', 'map.json')) as f:
    MAP = {i['id']: i for i in json.load(f)}


def rows_of(id_):
    """The original's pixels, as they are on the screen."""
    if id_ == 'loading/screen':
        return [[MEM[0x4000 + ((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2) + x // 8] >> (7 - x % 8) & 1
                 for x in range(256)] for y in range(192)]
    if id_ == 'brick/lines':
        return decode.plain(0x9FA0, 6, 8)
    i = MAP[id_]
    a = int(i['address'], 16)
    if i['kind'] == 'zigzag':
        return decode.zigzag(a, i['width_bytes'], i['height'])
    return decode.plain(a, i['width_bytes'], i['height'] * i.get('count', 1))


class Canvas:
    def __init__(self, id_, sets=None):
        self.id, self.sets = id_, sets or TABLE[id_]['sets']
        self.o = rows_of(id_)
        self.h, self.w = len(self.o), len(self.o[0])
        self.p = [[palette.CLEAR if v == OPEN else None for v in row] for row in self.o]
        self.outer = self.flood([(x, y) for x, y in self.points(PAPER) if self.near(x, y, OPEN) or x in (0, self.w - 1) or y in (0, self.h - 1)])

    def at(self, x, y, outside=OPEN):
        return self.o[y][x] if 0 <= x < self.w and 0 <= y < self.h else outside

    def points(self, kind=None):
        return [(x, y) for y in range(self.h) for x in range(self.w) if kind is None or self.o[y][x] == kind]

    def near(self, x, y, kind, around=AROUND8):
        return any(self.at(x + dx, y + dy) == kind for dx, dy in around)

    def flood(self, starts):
        """The points of one kind that join with the starts."""
        todo, seen = list(starts), set(starts)
        while todo:
            x, y = todo.pop()
            for dx, dy in AROUND4:
                q = (x + dx, y + dy)
                if q not in seen and 0 <= q[0] < self.w and 0 <= q[1] < self.h and self.o[q[1]][q[0]] == self.o[y][x]:
                    seen.add(q)
                    todo.append(q)
        return seen

    def inside(self):
        """The closed pieces of paper, each as a list of points."""
        left, out = [q for q in self.points(PAPER) if q not in self.outer], []
        seen = set()
        for q in left:
            if q not in seen:
                part = self.flood([q])
                seen |= part
                out.append(sorted(part))
        return out

    def dots(self, x, y, wrap=False):
        """How light an area of dots is, 0 to 1, or None where the pixel is no dot."""
        def get(i, j):
            return self.o[j % self.h][i % self.w] if wrap else self.at(i, j)
        me = get(x, y)
        four = [get(x + dx, y + dy) for dx, dy in AROUND4]
        if me == OPEN or sum(v == me for v in four) > 1:
            return None
        ring = [get(x + dx, y + dy) for dx, dy in AROUND8 + ((0, 0),)]
        return sum(v == INK for v in ring) / 9

    def put(self, points, index):
        for x, y in points:
            self.p[y][x] = index(x, y) if callable(index) else index

    def body(self):
        ink = self.points(INK)
        return min(x for x, _ in ink), min(y for _, y in ink), max(x for x, _ in ink), max(y for _, y in ink)

    def save(self):
        path = os.path.join(ROOT, 'art', self.id + '.png')
        left = [q for q in self.points() if self.p[q[1]][q[0]] is None]
        if left:
            raise SystemExit('%s: not painted: %s' % (self.id, left[:8]))
        for x, y in self.points(OPEN):
            if self.p[y][x] != palette.CLEAR:
                raise SystemExit('%s: paint outside the outline at %d, %d' % (self.id, x, y))
        im = Image.new('P', (self.w, self.h))
        im.putpalette([v for c in palette.full(*self.sets) for v in c])
        im.putdata([v for row in self.p for v in row])
        os.makedirs(os.path.dirname(path), exist_ok=True)
        im.save(path)


def of(steps, t):
    return steps[max(0, min(len(steps) - 1, int(t * len(steps))))]
