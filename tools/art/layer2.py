#!/usr/bin/env python3
"""Paints what stands still: bricks, panel, frame, letters, bosses and grounds."""
import palette
from paint import INK, PAPER, Canvas, of
from palette import CLEAR, METAL, RAMPS, SMALL

BLACK = SMALL[0]


def bricks():
    """Steps 0 to 7. The program adds 8 for each kind of brick."""
    c = Canvas('brick/lines')
    for x, y in c.points():
        kind, bx = x >> 4, x & 15
        if kind == 0 or bx == 15 or y == 7:
            v = 0
        elif y == 0 or bx == 0:
            v = 7 if (bx + y) < 3 else 6
        elif y == 6 or bx == 14:
            v = 1 if y == 6 and bx == 14 else 2
        elif kind == 1:
            v = (5, 5, 4, 4, 3)[y - 1]
        else:                               # hard: a polished face, with two lights across it
            d = bx + y
            v = 7 if d in (6, 7) else 6 if d in (8, 13) else 4 if y < 4 else 3
        c.p[y][x] = v
    c.save()


def font():
    c = Canvas('font/letters')
    metal = [METAL[0] + n for n in range(8)]
    beam = [SMALL[0] + n for n in (0, 6, 7, 8, 9)]
    for n in range(104):
        for y in range(8):
            for x in range(8):
                ink = c.o[n * 8 + y][x] == INK
                if n < 0x19:                # the frame and its doors
                    side = n in (0, 1, 2, 0x15, 0x16)
                    along = x if side else y
                    v = metal[(5, 6, 7, 6, 5, 4, 4, 3)[along]] if ink else metal[(1, 1, 2, 2, 2, 1, 1, 0)[along]]
                elif n < 0x22 or n >= 0x60: # the light of an exit
                    v = (beam[4] if 2 <= x <= 5 else beam[3]) if ink else beam[1] if x in (0, 7) else beam[2] if 2 < x < 5 else beam[0]
                else:
                    v = RAMPS['WHITE'][0] + y if ink else CLEAR
                c.p[n * 8 + y][x] = v
    c.save()


def closed(c, colour, edge):
    for part in c.inside():
        c.put(part, colour)
    c.put(c.outer, edge)


def panel():
    c = Canvas('panel/logo')
    top, low = RAMPS['CYAN'][0], RAMPS['RED'][0]
    closed(c, lambda x, y: top + 6 if y < 8 else low + 6, BLACK)
    c.put(c.points(INK), lambda x, y: top + max(0, y - 2) // 2 if y < 8 else low + (y - 8) // 2 + 1)
    c.save()
    for id_ in ('panel/score', 'panel/hi', 'panel/round'):
        c = Canvas(id_)
        first, second = RAMPS['CYAN'][0], RAMPS['GREEN'][0]
        closed(c, BLACK, BLACK)
        for x, y in c.points(INK):
            step = y * 11 // c.h
            v = first + step if step < 5 else second + step - 5 + 1
            if c.at(x, y - 1) != INK and step > 1:
                v -= 1
            c.p[y][x] = v
        c.save()
    c = Canvas('panel/life')
    red, grey = [RAMPS['RED'][0] + 1, RAMPS['RED'][0] + 4], [METAL[0] + n for n in (7, 6, 5, 4)]
    c.put(c.points(PAPER), BLACK)
    for x, y in c.points(INK):
        c.p[y][x] = red[y > 2] if x < 4 or x > 11 else grey[min(3, y - 1)]
    c.save()


def doh():
    """A face of stone. The original shades it with dots."""
    c = Canvas('boss/doh')
    for x, y in c.points():
        d = c.dots(x, y)
        side = (abs(x - 23.5) / 24) ** 2 * 1.1 + ((y % 40) / 40 - .4) * .25
        side = max(0, min(.99, side))
        if d is not None:
            v = 3 + int(d * 4)
        elif c.o[y][x] == INK:
            v = 8 - int(side * 3) - (y > 60)
            if c.at(x, y - 1, INK) == PAPER or c.at(x - 1, y, INK) == PAPER:
                v = min(9, v + 1)
        else:
            v = 1 if not c.near(x, y, INK) else 2
        c.p[y][x] = max(0, min(9, v)) if (x, y) not in c.outer or c.near(x, y, INK) else 11
    corners = [q for q in c.outer if q[1] < 3 or (q[0] in (0, 1, 46, 47))]
    c.put([q for q in corners if not c.near(q[0], q[1], INK)], CLEAR)
    c.save()
    for n in range(4):
        c = Canvas('boss/mouth%d' % n)
        inside = [q for q in c.points(PAPER) if c.dots(*q) is None]
        c.put(c.points(), lambda x, y: 7 - (1 if y > 12 else 0) if c.o[y][x] == INK else 4)
        if inside:
            top = min(y for _, y in inside)
            c.put(inside, lambda x, y: 20 if y - top < 2 else 21 if y - top < 5 else 22 if y < top + 9 else 23)
        for x, y in c.points(INK):
            if c.at(x, y - 1, INK) == PAPER:
                c.p[y][x] = 9               # the lower lip
        c.save()


def first():
    c = Canvas('boss/first')
    skin, bubble, eye = list(range(28, 38)), list(range(38, 48)), list(range(48, 56))
    parts = c.inside()
    for n, part in enumerate(sorted(parts, key=len, reverse=True)):
        ys, xs = [y for _, y in part], [x for x, _ in part]
        steps = eye[1:6] if n % 3 == 1 and len(part) > 12 else bubble[:6]
        for x, y in part:
            t = 1 - ((y - min(ys)) / (max(ys) - min(ys) + 1) * .6 + (x - min(xs)) / (max(xs) - min(xs) + 1) * .4)
            c.p[y][x] = of(steps, t)
    c.put(c.outer, CLEAR)
    for x, y in c.outer:
        if c.near(x, y, INK):
            c.p[y][x] = skin[0]
    for x, y in c.points(INK):
        d = c.dots(x, y)
        c.p[y][x] = skin[4 + int(d * 4)] if d is not None else skin[max(4, 9 - y // 10)]
    for x, y in c.points(PAPER):
        d = c.dots(x, y)
        if d is not None and d > .3:
            c.p[y][x] = skin[2 + int(d * 3)]
    c.save()


def grounds():
    for n in range(5):
        c = Canvas('ground/g%d' % n)
        for x, y in c.points():
            d = c.dots(x, y, True)
            up = c.o[(y - 1) % 16][x], c.o[y][(x - 1) % 16]
            if d is not None:
                v = 5 + (d > .4)
            elif c.o[y][x] == INK:
                v = 10 if PAPER in up else 8
            else:
                v = 1 if INK in up else 2
                if INK in (c.o[(y + 1) % 16][x], c.o[y][(x + 1) % 16]):
                    v = 4
            c.p[y][x] = v
        c.save()


if __name__ == '__main__':
    bricks()
    font()
    panel()
    doh()
    first()
    grounds()
