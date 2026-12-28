#!/usr/bin/env python3
"""Paints the loading screen, with 256 colours of its own.

A pixel gets its material from the colour that the original gives it and from
where it is, and black is what the original shows as black. Areas of dots become steps between light and dark.
"""
import palette
from paint import INK, MEM, PAPER, Canvas, of, rows_of

USED = {'000': 0}


def ix(colour):
    """The index of a colour. A new colour takes the next index."""
    assert colour not in ('706', '707')         # Layer 2 hides these
    if colour not in USED:
        n = len(USED)
        USED[colour] = n if n < palette.CLEAR else n + 1
    return USED[colour]


def ramp(text):
    return [ix(c) for c in text.split()]


BITS = rows_of('loading/screen')


def hue(x, y):
    """The colour that the original shows, 0 to 7. Some cells hide what is in them:
    black on black."""
    a = MEM[0x5800 + (y // 8) * 32 + x // 8]
    return a & 7 if BITS[y][x] else a >> 3 & 7


SHIP = '001 002 013 024 035 146 257 367 477 677'
GOLD = '100 210 310 420 530 640 750 762 774 776'
WEB = '010 010 020 030 041 151 262 373 575 676'
FIRE = '200 300 500 700 720 740 760 773 776 777'
IMAGINE = '012 023 034 045 056 167 267 377 577 777'
LOGO = '777 777 677 667 577 467 357 256 156 056 145 134 233 333 444 555 666 777 777 777'
DOH = '777 777 777 677 577 477 367 267 157 057 047 046 036 026 025 015 014 013 012 012'
TITLE = '777 776 775 774 773 762 752 742 731 721'
SKY = '000 000 000 001 001 001 002 002 102 102 103 203'


def main():
    c = Canvas('loading/screen', ['loading'])
    c.o = [[INK if hue(x, y) else PAPER for x in range(256)] for y in range(192)]
    c.outer = c.flood([(0, 100), (255, 100)])
    sky, white = ramp(SKY), ramp('333 444 555 666 777')
    ship, gold, web, fire, imagine = (ramp(t) for t in (SHIP, GOLD, WEB, FIRE, IMAGINE))
    logo, doh, title = ramp(LOGO), ramp(DOH), ramp(TITLE)
    glass = ramp('001 002 003 013 024 034 023 012 001')
    text = {7: ramp('777 777 677 667 556 556 445 445'), 6: ramp('776 775 773 762 752 741 730 630'),
            5: ramp('677 577 477 377 267 156 145 134'), 4: ramp('676 575 474 373 262 151 141 040')}
    frame = [x for x in range(256)]
    for y in range(192):
        for x in frame:
            c.p[y][x] = of(sky, y / 192) if 58 <= x <= 198 and 2 <= y < 190 else 0
    for part in c.inside():                     # inside the letters of the logo
        ys = [y for _, y in part]
        if max(ys) < 42 and len(part) < 900 and min(x for x, _ in part) > 38 and max(x for x, _ in part) < 216:
            for x, y in part:
                c.p[y][x] = of(glass, y / 42)
    for x, y in c.points(INK):
        h, d = hue(x, y), c.dots(x, y)
        up = c.at(x, y - 1, PAPER) == PAPER or c.at(x - 1, y, PAPER) == PAPER
        down = c.at(x, y + 1, PAPER) == PAPER or c.at(x + 1, y, PAPER) == PAPER
        tone = .35 + .35 * d if d is not None else .8 if up else .5 if down else .65
        if y < 42 and 38 < x < 216:
            v = of(logo, y / 42)
        elif x >= 200 and y >= 150:
            v = text.get(h, text[7])[y % 8]
        elif x >= 222 and y < 26:
            v = text[6][y * 8 // 26]
        elif x < 40 and y < 8:
            v = text[5][y]
        elif h == 1 and x > 76 and 76 < y < 122 or h in (7, 5) and 76 < x < 178 and 78 < y < 122:
            v = of(doh, (y - 79) / 42)
        elif h == 6 and 86 < x < 170 and 54 < y < 90:
            v = of(title, ((y - 56) % 17) / 16)
        elif h == 1:
            v = of(ship, tone - (y - 50) / 60 * .25 + .1)
        elif h == 4:
            v = of(web, tone + .12 - abs(y - 92) / 60 * .3)
        elif h == 2:
            v = of(fire, tone + .1)
        elif h == 5 and x < 58:
            v = of(imagine, tone + .15 - (y - 155) / 40 * .2)
        elif h == 6 and 57 <= x <= 200:
            bright = MEM[0x5800 + (y // 8) * 32 + x // 8] & 64
            v = of(fire, 1 - max(0, (abs(x - 147) + abs(y - 163)) / 40)) if bright else of(gold, tone * .9 - (y - 120) / 72 * .1 + .05)
            if x in (57, 58) or x in (197, 198, 199) or y > 188:
                v = gold[6 - (y * 4 // 192)]
        else:
            v = white[4] if y > 140 else of(white, 1 - abs(y - 60) / 200)
        c.p[y][x] = v
    # Dots of shade on the things are darker steps of them, not holes.
    for x, y in c.points(PAPER):
        d = c.dots(x, y)
        if d is None or d < .3 or y < 42 or x > 200 and y > 150:
            continue
        near = [(x + dx, y + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)) if c.at(x + dx, y + dy) == INK]
        h = hue(*near[0])
        steps = {1: ship, 4: web, 6: gold, 5: imagine, 2: fire}.get(h)
        if steps and not (76 < x < 178 and 78 < y < 122 and h != 4):
            c.p[y][x] = of(steps, .12 + .25 * d)
    palette.SETS['loading'] = {i: '000' for i in range(256)}
    palette.SETS['loading'].update({i: colour for colour, i in USED.items()})
    c.save()


main()
