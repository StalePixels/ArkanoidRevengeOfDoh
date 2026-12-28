#!/usr/bin/env python3
"""Paints what moves. Each picture has one block of 16 colours, 3 is transparent."""
from palette import SPRITES
from paint import INK, OPEN, PAPER, TABLE, Canvas, of


def block(name, steps):
    first = SPRITES[name][0] * 16
    return [first + n for n in steps]


def light(c, x, y):
    """0 at the lower right of the body to 1 at the upper left."""
    x0, y0, x1, y1 = c.body()
    return 1 - ((x - x0) / max(1, x1 - x0) * .4 + (y - y0) / max(1, y1 - y0) * .6)


def edge(c, x, y):
    """1 for ink with the light on it, -1 for ink that turns away from it."""
    if c.at(x, y - 1) != INK or c.at(x - 1, y) != INK:
        return 1
    return -1 if c.at(x, y + 1) != INK or c.at(x + 1, y) != INK else 0


def outline(c, name):
    """The rim of the thing, and its shadow on the ground."""
    dark, rim = block(name, (0, 1))
    c.put(c.outer, lambda x, y: rim if c.near(x, y, INK) and (c.at(x + 1, y) == INK or c.at(x, y + 1) == INK) else dark)


def bat(id_):
    c = Canvas(id_)
    outline(c, 'bat')
    x0, y0, x1, y1 = c.body()
    red, grey, deep = block('bat', (8, 9, 10, 11, 12)), block('bat', (4, 5, 6, 7)), block('bat', (1, 2))
    blue = block('bat', (13, 14, 15))
    tip = 9
    for x, y in c.points():
        if c.o[y][x] == OPEN or c.p[y][x] is not None:
            continue
        t = 1 - (y - y0) / max(1, y1 - y0)
        end = x < x0 + tip or x > x1 - tip
        if c.o[y][x] == INK:
            c.p[y][x] = of(red, .15 + .8 * t) if end else of(grey, .2 + .8 * t)
            if 'laser' in id_ and not end and edge(c, x, y) > 0 and t > .5:
                c.p[y][x] = blue[2]
        else:
            c.p[y][x] = red[0] if end else blue[0] if 'laser' in id_ else deep[1 if t > .4 else 0]
    # A bright line along the top of the tips
    for x in range(x0, x1 + 1):
        if x < x0 + tip or x > x1 - tip:
            for y in range(y0, y1):
                if c.o[y][x] == INK:
                    c.p[y][x] = red[4]
                    break
    # Paper of the body that joins with the rim is a line on the bat, not its shadow.
    for x, y in c.outer:
        if x0 < x < x1 and y0 < y < y1 - 1 and c.near(x, y, INK) and c.at(x, y) == PAPER:
            row = [i for i in range(c.w) if c.o[y][i] == INK]
            if row and min(row) < x < max(row):
                c.p[y][x] = red[0] if x < x0 + tip or x > x1 - tip else deep[0]
    c.save()


def solid(id_, name, dark, steps, hot=()):
    """A thing with a white line drawing on black: the lines catch the light, the
    closed pieces have the colour of the thing."""
    c = Canvas(id_)
    outline(c, name)
    dark, steps, hot = block(name, dark), block(name, steps), block(name, hot)
    for x, y in c.points(INK):
        t = light(c, x, y) * .75 + .15 * edge(c, x, y) + .15
        c.p[y][x] = of(steps, t)
        if hot and t > .85 and edge(c, x, y) > 0:
            c.p[y][x] = hot[-1]
    for part in c.inside():
        ys = [y for _, y in part]
        for x, y in part:
            c.p[y][x] = of(dark, 1 - (y - min(ys)) / (max(ys) - min(ys) + 1) * .9 if len(part) > 3 else .3)
    c.save()


def pill(id_, name, steps):
    c = Canvas(id_)
    dark, white = block(name, (0, 2))
    steps = block(name, steps)
    c.put(c.outer, dark)
    x0, y0, x1, y1 = c.body()
    for x, y in c.points(INK):
        t = 1 - (y - y0) / max(1, y1 - y0)
        c.p[y][x] = of(steps, .1 + .85 * t)
        if y == y0 + 1 and x0 + 1 <= x <= x0 + 3:
            c.p[y][x] = steps[-1]
    for part in c.inside():
        c.put(part, white)
    for x, y in list(c.outer):              # a letter that touches the rim
        row = [i for i in range(c.w) if c.o[y][i] == INK]
        if row and min(row) < x < max(row) and y0 < y < y1:
            c.p[y][x] = white
    c.save()


def face(id_, name, steps):
    """The pill with a face on it: its lines stay dark."""
    c = Canvas(id_)
    dark, rim = block(name, (0, 1))
    steps = block(name, steps)
    for x, y in c.points():
        if c.o[y][x] == INK:
            c.p[y][x] = of(steps, light(c, x, y) * .8 + .25)
        elif c.o[y][x] == PAPER:
            c.p[y][x] = rim if (x, y) not in c.outer or c.at(x + 1, y) == INK and c.at(x - 1, y) == INK else dark
    c.save()


def ball(id_, steps):
    c = Canvas(id_)
    dark, rim = block('ball', (0, 2))
    steps = block('ball', steps)
    x0, y0, x1, y1 = c.body()
    for x, y in c.outer:
        c.p[y][x] = rim if y <= y0 or x <= x0 else dark
    for x, y in c.points(INK):
        c.p[y][x] = of(steps, light(c, x, y) * .9 + .1)
    for part in c.inside():
        c.put(part, steps[-1])              # where the light is on the ball
    c.save()


def laser():
    c = Canvas('shot/laser')
    glow, core = block('shot', (1, 2, 4, 5)), block('shot', (9, 11, 13, 14, 8))
    for x, y in c.points(PAPER):
        c.p[y][x] = glow[2] if c.at(x + 1, y) == INK or c.at(x - 1, y) == INK else glow[1] if c.near(x, y, INK) else glow[0]
    for x, y in c.points(INK):
        middle = c.at(x - 1, y) == INK and c.at(x + 1, y) == INK
        c.p[y][x] = core[4] if middle else of(core[:4], 1 - y / c.h)
    c.save()


def mover(id_, steps):
    c = Canvas(id_)
    dark = block('mover', (0,))[0]
    steps = block('mover', steps)
    for x, y in c.points():
        if x in (0, 15) or y in (0, 7):
            c.p[y][x] = dark
        else:
            level = 3 - (y - 1) // 2 + (1 if c.o[y][x] == INK and c.dots(x, y) is None else 0)
            c.p[y][x] = steps[5 if y == 1 or x == 1 else 0 if y == 6 or x == 14 else max(1, min(5, level))]
    c.save()


PILLS = {'laser': ('pill_a', 4), 'grow': ('pill_a', 9), 'slow': ('pill_b', 4), 'catch': ('pill_b', 9), 'exit': ('pill_c', 4), 'disrupt': ('pill_c', 9),
         'twin': ('pill_d', 4), 'life': ('pill_d', 9), 'mystery': ('pill_d', 9), 'ghost': ('pill_e', 4), 'five': ('pill_e', 9),
         'shrink': ('pill_f', 4), 'scroll': ('pill_f', 9)}


def main():
    for id_ in TABLE:
        group, name = id_.split('/')
        if group == 'bat':
            bat(id_)
        elif group == 'pill':
            where, first = PILLS[name]
            (face if name == 'mystery' else pill)(id_, where, range(first, first + 5))
        elif group == 'alien':
            n = int(name[1:])
            if n < 4:
                solid(id_, 'alien_cone', (2, 4, 5), (5, 6, 7, 8, 9), (14, 15))
            elif n < 10:
                solid(id_, 'alien_atoms', (2, 4, 5), (6, 7, 8, 9), (15,))
            elif n < 18:
                solid(id_, 'alien_small', (2, 4, 5), (6, 7, 8, 9), (15,))
            elif n < 26:
                solid(id_, 'alien_ring', (2, 4, 5), (5, 6, 7, 8, 9), (14, 15))
            elif n == 26:
                solid(id_, 'alien_hop', (2, 4, 5), (5, 6, 7, 8, 9, 10), (11,))
            else:
                solid(id_, 'burst', (2, 4), (5, 6, 7, 8, 9, 10), (11,))
    ball('ball/normal', (4, 5, 6, 7))
    ball('ball/mega', (8, 9, 10, 11, 12, 13))
    laser()
    mover('mover/on', (1, 2, 4, 5, 6, 8))
    mover('mover/solid', (9, 10, 11, 12, 13, 15))


if __name__ == '__main__':
    main()
