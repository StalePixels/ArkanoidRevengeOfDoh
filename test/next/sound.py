#!/usr/bin/env python3
"""Compares the AY's registers on the Next, while the high scores show, with those of
src/tune/ compiled for this computer. test/tune/run.py compares that with the original.

usage: sound.py [-r]    -r: the release build
"""
import os
import subprocess
import sys

import next as run_next
from next import HERE, OUT, TOP

sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import orig                                                     # noqa: E402

os.makedirs(OUT, exist_ok=True)
MAIN = '''#include <stdio.h>
#include "tune/tune.h"
uint8_t music[65536];
void ay(uint8_t r, uint8_t v) { printf("%d %d\\n", r, v); }
int main(void)
{
    int n;
    if (fread(music, 1, 65536, stdin) != 65536) return 1;
    tune_silence();
    tune_play(TUNE_SCORES);
    for (n = 0; n < 800; ++n) tune_step();
    return 0;
}
'''
host = os.path.join(OUT, 'sound-host')
subprocess.run(['cc', '-DTUNE_TEST', '-I' + os.path.join(TOP, 'src'), '-x', 'c', '-', os.path.join(TOP, 'src', 'tune', 'tune.c'), '-o', host], input=MAIN, text=True, check=True)
want = subprocess.run([host], input=bytes(orig.MUSIC), capture_output=True, check=True).stdout.decode().split('\n')
got = os.path.join(OUT, 'sound.txt')
run_next.run('sound', 28, probe=os.path.join(HERE, 'sound.lua'), env={'A2_OUT': got})


def steps(lines):
    """The registers after each step, from the first one with sound. A step starts with register 8."""
    out, now = [], [0] * 16
    for l in lines:
        if ' ' not in l:
            continue
        r, v = map(int, l.split())
        if r == 8:
            out.append(tuple(now[:11]))
        now[r] = v
    first = next(i for i, s in enumerate(out) if s[8] or s[9] or s[10])
    return out[first:]


a, b = steps(want), steps(open(got))
n = min(len(a), len(b))
same = next((i for i in range(n) if a[i] != b[i]), n)
print('%d steps of the tune the same%s' % (same, '' if same == n else ', then %s, Next %s' % (a[same], b[same])))
sys.exit(same != n or n < 400)
