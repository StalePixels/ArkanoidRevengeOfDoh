#!/usr/bin/env python3
"""Compares the rules on the Next with those on this computer, and measures the passes.

usage: rules.py [-r] [-t] [NAME ...]    games of test/rules/lists.txt. -r: the release
build. -t: how long the parts of a pass take
Run test/rules/run.py first: this uses its logs of the original. See next.py for
what else it needs. Each pass is to take 2 frames.
"""
import concurrent.futures
import os
import subprocess
import sys

import next as run_next
from next import HERE, OUT, TOP

RULES = os.path.join(TOP, 'build', 'test', 'rules')
FIELDS = [('balls', 96), ('movers', 24), ('shots', 36), ('pills', 6), ('cells', 768), ('bricks', 176), ('looks', 176)] + [
    (n, 1) for n in 'aliens_n movers_n bat_x bat_w bat_pic bat_gap bat_has ghost_x game_has boss hits_left speed hold lives'.split()] + [
    ('score', 3)] + [(n, 1) for n in 'door mouth boss_colour shines_n backs_n combo'.split()]
NAMES = [n for n in sys.argv[1:] if n[0] != '-'] or ['r1r', 'r4l', 'r9r', 'r21l', 'pill1', 'pill6', 'mystery3', 'boss1', 'doh3', 'r30r']


def field_at(n):
    for name, size in FIELDS + [('aliens', 56)]:
        if n < size:
            return '%s+%d' % (name, n)
        n -= size


def game(name):
    work = os.path.join(OUT, 'rules-' + name)
    os.makedirs(work, exist_ok=True)
    raw, got = os.path.join(work, 'host.txt'), os.path.join(work, 'next.txt')
    subprocess.run([HOST, os.path.join(RULES, 'memory.bin')] + [os.path.join(RULES, name + e) for e in ('.list', '.original')] + [os.path.join(work, 'x'), raw], check=True)
    want = open(raw).read().split()
    if os.path.exists(got):
        os.remove(got)
    env = {'A2_OUT': got, 'A2_LIST': os.path.join(RULES, name + '.list'), 'A2_LOG': os.path.join(RULES, name + '.original'),
           'A2_SYMBOLS': os.path.join(OUT, 'symbols.txt'), 'A2_FIELDS': os.path.join(OUT, 'fields.txt')}
    if '-t' in sys.argv:
        env['A2_TIMES'] = '1'
    folder = run_next.run('rules-' + name, 40 + len(want) // 24, probe=os.path.join(HERE, 'rules.lua'), env=env)
    if '-t' in sys.argv:
        print(''.join(name + l[8:] for l in open(os.path.join(folder, 'mame.log')) if l.startswith('harness: time')))
    lines = [l.split() for l in open(got)]
    end = lines.pop()[0] if len(lines[-1]) == 1 else 'CUT'
    for n, (w, (_, g)) in enumerate(zip(want, lines)):
        if w != g:
            a, b = bytes.fromhex(w), bytes.fromhex(g)
            return False, '%s: pass %d differs: %s' % (name, n, ', '.join('%s %02x, Next %02x' % (field_at(i), x, y) for i, (x, y) in enumerate(zip(a, b)) if x != y)[:300])
    times = [float(l[0]) for l in lines]
    frames = [(b - a) * 50 for a, b in zip(times, times[1:])]
    late = sum(f > 2.5 for f in frames)
    good = len(lines) >= len(want) - 1 and end != 'CUT'
    return good, '%s: %d passes of %d the same, end %s. A pass takes %.2f frames, longest %.1f, %d late' % (
        name, len(lines), len(want), end, sum(frames) / len(frames), max(frames), late)


os.makedirs(OUT, exist_ok=True)
S = run_next.symbols()
with open(os.path.join(OUT, 'symbols.txt'), 'w') as f:
    for n in [x for x, _ in FIELDS] + 'aliens round_ next_at next_left round_next pass keys_read chance leave_points view_pass view_make view_draw tick_wait'.split():
        f.write('%s %d\n' % (n, S[n][1]))
with open(os.path.join(OUT, 'fields.txt'), 'w') as f:
    f.write('\n'.join('%s %d' % x for x in FIELDS) + '\n')
HOST = os.path.join(OUT, 'host')
subprocess.run(['cc', '-g', '-I' + os.path.join(TOP, 'src'), '-o', HOST, os.path.join(TOP, 'test', 'rules', 'host.c')]
               + [os.path.join(TOP, 'src', 'rules', n) for n in ('rules.c', 'state.c')], check=True)
with concurrent.futures.ThreadPoolExecutor(2) as pool:
    results = list(pool.map(game, NAMES))
print('\n'.join(t for _, t in results))
sys.exit(not all(g for g, _ in results))
