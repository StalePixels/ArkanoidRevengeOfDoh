"""The colours of every set, as three digits 0 to 7: red, green, blue."""

CLEAR = 227                             # transparent everywhere, 3 in a tile of 16 colours


def ramp(text):
    return text.split()


# Eight steps for each kind of brick, dark to light. The hues are the original's.
BRICKS = {
    1: '200 301 411 522 623 734 755 777',       # rose
    2: '102 203 304 405 516 627 737 757',       # magenta
    3: '010 020 031 142 153 264 475 676',       # green
    4: '012 022 033 044 155 266 377 677',       # cyan
    5: '012 123 134 145 256 367 477 777',       # sky
    6: '210 320 430 540 650 762 774 777',       # yellow
    7: '100 200 300 400 500 611 722 744',       # red
    8: '222 333 444 555 666 666 777 777',       # white
    9: '200 310 420 520 630 741 752 774',       # orange
    10: '002 003 114 125 236 347 457 677',      # blue
    12: '112 122 233 344 455 566 677 777',      # steel, comes back
    13: '111 222 333 344 455 566 667 777',      # silver
    14: '210 310 420 531 641 751 763 776',      # gold
}
# A hard brick that was hit goes from white back to its own colour.
SHINE = {128: '455 566 667 677 777 777 777 777', 136: '233 344 455 566 677 777 777 777', 144: '222 233 344 455 566 677 777 777',
         152: '653 764 775 776 777 777 777 777', 160: '431 542 653 764 775 776 777 777', 168: '320 431 541 652 762 773 776 777'}

# Panel, frame and letters
RAMPS = {
    'WHITE': (176, '777 777 677 667 566 455 344 233'),
    'YELLOW': (184, '776 775 763 752 741 630 520 410'),
    'CYAN': (192, '677 477 367 256 145 134 023 012'),
    'GREEN': (200, '676 474 363 252 141 131 020 010'),
    'MAGENTA': (208, '757 747 636 525 414 304 203 102'),
    'RED': (216, '766 744 722 611 500 400 300 200'),
}
METAL = (228, '111 112 223 334 445 556 667 777')   # the frame
SMALL = (236, '000 001 112 520 740 762 013 135 257 377 300 510')

# Each block of 16 is for sprites that load together. 3 is transparent.
CLEAR3 = '000'
SPRITES = {
    'bat': (0, '000 111 223 000 445 556 667 777 200 400 600 722 766 025 157 477'),
    'ball': (1, '000 111 123 000 145 267 477 777 200 410 620 740 762 776 000 000'),
    'alien_cone': (2, '000 012 023 000 034 145 256 367 477 777 100 310 520 740 763 776'),
    'alien_atoms': (3, '000 100 200 000 300 500 610 732 755 777 020 030 141 262 474 676'),
    'alien_small': (4, '000 001 102 000 203 304 415 526 647 777 012 023 045 167 377 677'),
    'alien_ring': (5, '000 010 020 000 030 141 252 363 575 777 200 310 520 740 763 777'),
    'alien_hop': (6, '000 200 300 000 410 520 630 740 752 763 775 777 000 000 000 000'),
    'burst': (7, '000 100 300 000 500 610 720 740 750 762 774 777 000 000 000 000'),
    'shot': (8, '000 002 013 000 025 147 367 577 777 200 500 700 740 762 776 000'),
    'mover': (9, '000 111 222 000 333 444 555 666 777 210 320 430 540 651 763 776'),
    'pill_a': (10, '000 111 777 000 200 400 600 722 755 002 004 026 147 477 000 000'),
    'pill_b': (11, '000 111 777 000 210 420 640 751 774 010 030 050 262 575 000 000'),
    'pill_c': (12, '000 111 777 000 202 303 505 626 757 012 033 055 266 577 000 000'),
    'pill_d': (13, '000 111 777 000 210 320 540 660 773 222 333 445 566 777 000 000'),
    'pill_e': (14, '000 111 777 000 001 102 214 336 557 310 510 620 731 754 000 000'),
    'pill_f': (15, '000 111 777 000 100 300 510 631 763 011 122 244 455 677 000 000'),
}

# The ground in light: 12 steps. In shadow each is darker.
GROUNDS = {
    0: '112 112 000 000 123 123 134 134 145 146 157 267',
    1: '100 200 200 000 300 301 311 411 412 512 522 633',
    2: '010 010 020 000 021 121 131 132 142 143 153 264',
    3: '001 002 002 000 003 013 014 024 025 126 136 247',
    4: '001 112 112 000 112 113 223 123 134 234 245 356',
}


def darker(c):
    return ''.join(str(int(v) // 2) for v in c)


def rgb(c):
    return tuple(int(v) * 255 // 7 for v in c)


def build():
    sets = {'bricks': {}, 'boss': {}, 'common': {}, 'sprites': {}}
    for k, text in BRICKS.items():
        for n, c in enumerate(ramp(text)):
            sets['bricks'][k * 8 + n] = c
    for first, text in SHINE.items():
        for n, c in enumerate(ramp(text)):
            sets['bricks'][first + n] = c
    for first, text in list(RAMPS.values()) + [METAL, SMALL]:
        for n, c in enumerate(ramp(text)):
            sets['common'][first + n] = c
    for block, text in SPRITES.values():
        for n, c in enumerate(ramp(text)):
            sets['sprites'][block * 16 + n] = c
    for g, text in GROUNDS.items():
        s = sets['ground%d' % g] = {}
        for n, c in enumerate(ramp(text)):
            s[n], s[16 + n] = c, darker(c)
    from boss_colours import BOSS
    for n, c in enumerate(BOSS):
        sets['boss'][n] = c
    return sets


SETS = build()


def full(*names):
    """256 colours: those of the sets, and black. Transparent looks like nothing else."""
    out = [(0, 0, 0)] * 256
    for name in names:
        for n, c in SETS[name].items():
            assert c not in ('706', '707') or name in ('sprites',), 'Layer 2 hides ' + c
            out[n] = rgb(c)
    out[CLEAR] = (255, 0, 255)
    return out
