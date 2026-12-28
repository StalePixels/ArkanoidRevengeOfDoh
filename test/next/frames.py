#!/usr/bin/env python3
"""Counts the frames with no new picture, in a quiet game and in the busiest scene, at
50 and at 60 Hz, and the passes, which are to be one in 2 frames, or in 256/107 at 60 Hz.

usage: frames.py [-r]    -r: the release build
"""
import concurrent.futures
import os
import re
import sys

import next as run_next
from next import HERE, OUT

os.makedirs(OUT, exist_ok=True)
symbols = run_next.symbols()
with open(os.path.join(OUT, 'frames-symbols.txt'), 'w') as f:
    for n in '''view_make view_pass view_draw tick_wait pass ticks sprite_n hz60 hold lives aliens_n movers_n speed bat_has door balls aliens shots pills movers'''.split():
        f.write('%s %d\n' % (n, symbols[n][1]))


def scene(which):
    busy, sixty = which
    name = 'frames-%d-%d' % (busy, 60 if sixty else 50)
    folder = run_next.run(name, 50, probe=os.path.join(HERE, 'frames.lua'),
                          env={'A2_SYMBOLS': os.path.join(OUT, 'frames-symbols.txt'), 'A2_BUSY': str(busy), 'A2_60': str(sixty)})
    log = open(os.path.join(folder, 'mame.log')).read()
    m = re.search(r'frames (\d+) pictures (\d+) passes (\d+) seconds ([\d.]+) sprites (\d+) over (\d) hz60 (\d)', log)
    if not m:
        return False, name + ': no result'
    frames, pictures, passes, sprites, over, hz = (int(m[i]) for i in (1, 2, 3, 5, 6, 7))
    want = frames * (107 / 256 if sixty else .5)
    good = pictures >= frames - 2 and abs(passes - want) < 3 and not over and hz == sixty
    return good, '%s: %d of %d frames have a new picture, %d passes of %d, %d sprites at most%s. %s' % (
        name, pictures, frames, passes, want, sprites, ', TOO MANY IN A LINE' if over else '',
        ', '.join(' '.join(p) for p in re.findall(r'part (\w+) ([\d.]+)', log)))


with concurrent.futures.ThreadPoolExecutor(2) as pool:
    results = list(pool.map(scene, [(b, h) for b in (0, 1) for h in (0, 1)]))
print('\n'.join(t for _, t in results))
sys.exit(not all(g for g, _ in results))
