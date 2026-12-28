#!/usr/bin/env python3
"""Plays a whole game by script on a fresh card, and checks the order of its scenes.

usage: scenes.py [-r]    -r: the release build
It also starts the program with no original on the card and no network.
"""
import concurrent.futures
import os
import re
import sys

import next as run_next
from next import HERE, OUT, TOP

sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
from orig import MEM                                            # noqa: E402

os.makedirs(OUT, exist_ok=True)
symbols = run_next.symbols()
names = 'scores_run text_run view_round view_fade pass round_ bat_x hits_left boss boss_fades lives balls aliens game_has score'.split()
with open(os.path.join(OUT, 'scenes-symbols.txt'), 'w') as f:
    for n in names:
        f.write('%s %d\n' % (n, symbols[n][1]))
    f.write('table %d\n' % symbols['screens_c__table_room'][1])


def whole():
    folder = run_next.run('scenes', 400, ['snap 14.5'], probe=os.path.join(HERE, 'scenes.lua'), env={'A2_SYMBOLS': os.path.join(OUT, 'scenes-symbols.txt'),
                                                                                             'A2_NAME': MEM[0xFA84:0xFA8A].decode()})
    got = re.findall(r'harness: scene (.*)', open(os.path.join(folder, 'mame.log')).read())
    rounds = [int(m[1]) for m in (re.match(r'round (\d+)', g) for g in got) if m]
    sides = [int(m[1]) for m in (re.match(r'round \d+ side (\d)', g) for g in got) if m]
    bad = []
    if rounds[:34] != list(range(1, 35)):
        bad.append('the rounds are %s' % rounds)
    if sides[1:34] != [0 if n % 2 else 1 for n in range(1, 34)]:
        bad.append('the sides are %s' % sides)
    if [g for g in got if g[:4] == 'fade'] != ['fade 1', 'fade 3']:
        bad.append('the bosses do not go')
    if [g for g in got if g[:4] == 'text'] != ['text f4ee', 'text f60c']:
        bad.append('the texts are not those of the start and the end')
    if not any(g.startswith('again round 34') for g in got):
        bad.append('the cheat does not start round 34 again')
    return not bad, 'a whole game: ' + ('; '.join(bad) + ': ' + ' | '.join(got[-6:]) if bad else '34 rounds, two bosses, the end, a name, the cheat')


def missing():
    folder = run_next.run('missing', 60, ['mame -rs232_esp ""', 'snap 24 58'], original=False)
    return True, 'with no original: see ' + os.path.join(folder, 'snap')


with concurrent.futures.ThreadPoolExecutor(1) as pool:
    results = [f.result() for f in [pool.submit(whole), pool.submit(missing)]]
print('\n'.join(t for _, t in results))
sys.exit(not all(g for g, _ in results))
