#!/usr/bin/env python3
"""Compares src/rules/ with the original, pass by pass.

usage: run.py [-k] [-p N/M] [NAME ...]    the games of lists.txt, all without a name
-k uses the logs of the original that are there. -p plays part N of M, for runs
side by side.
A2_ROMS is a folder with MAME's ROM set specpls3. PINESY is the emulator, when
it is not in its usual place. The original must be in original/.
"""
import concurrent.futures
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import orig                                                     # noqa: E402
from decode import layouts                                      # noqa: E402

OUT = os.path.join(TOP, 'build', 'test', 'rules')
HOST = os.path.join(OUT, 'host%d' % os.getpid())
PINESY = os.environ.get('PINESY', '/Applications/Pinesy.app/Contents/MacOS/Pinesy')
RANGES = ((0x5800, 0x5AFF), (0x7C3A, 0x7C3C), (0x7FA9, 0x7FA9), (0x9B74, 0x9C23), (0x9C24, 0x9CD5), (0x9D17, 0x9E6A),
          (0xA000, 0xA0BF), (0xA0D0, 0xA0D9), (0xA100, 0xA145), (0x7808, 0x7809), (0x8471, 0x8471), (0x8B57, 0x8B59), (0x8E14, 0x8E14))
ADDRESSES = [a for low, high in RANGES for a in range(low, high + 1)]
# What only the drawing of the original uses, and what it stores but never reads
SKIP = {0x9E4C, 0x9E4D, 0x9E52, 0x9E53, 0x9E5F, 0x9E61, 0x9E62, 0x9E63, 0x9E64, 0x9E55, 0x9E51} | {a for a in range(0x5800, 0x5B00) if a & 31 < 8}
SKIP |= {0xA078 + 6 * n + k for n in range(12) for k in (3, 4, 5)} | {0xA0D0 + 5 * n + k for n in range(2) for k in (3, 4)}


def starts():
    """(address, counter) of the first layout of each round."""
    m, at, left, out = orig.MEM, 0x5B90, 0, []
    for n in range(68):
        if not n & 1:
            out.append((at, left))
        for _ in range(178):
            while not left:
                left, at = m[at], at + 1
            if left < 0x42:
                left, at = left - 1, at + 1
            else:
                left = left + 1 & 255
                at += not left
    return out


def skip(address, flat):
    """Places that hold nothing: the rest of a thing that is not there."""
    if 0xA0D0 <= address < 0xA0DA:
        return address not in (0xA0D0, 0xA0D5) and not flat[address - (address - 0xA0D0) % 5]
    if 0xA100 <= address < 0xA146:
        first = address - (address - 0xA100) % 10
        return address != first and not flat[first]
    if 0xA078 <= address < 0xA0C0:
        first = address - (address - 0xA078) % 6
        return address != first and not flat[first]
    if 0xA060 <= address < 0xA078:
        return address >= 0xA060 + 3 * flat[0x9E5A]
    if 0x9D17 <= address < 0x9DDF:      # after the end of the list
        return address > (flat[0x9DDF] | flat[0x9DE0] << 8)
    if 0x9DE1 <= address < 0x9E45:
        return address > (flat[0x9E45] | flat[0x9E46] << 8)
    return False


def game(name, lines):
    base = os.path.join(OUT, name)
    keys = {l.split()[0]: l.split()[1] for l in lines}
    at, left = starts()[int(keys['round']) - 1]
    with open(base + '.list', 'w') as f:
        f.write('\n'.join(lines + ['at %d %d' % (at, left)]) + '\n')
    env = dict(os.environ, A2_LIST=base + '.list', A2_LOG=base + '.original', SDL_VIDEODRIVER='dummy')
    os.makedirs(base + '.mame', exist_ok=True)
    if '-k' not in sys.argv or not os.path.exists(base + '.original'):
        subprocess.run(['timeout', '-k', '5', '100', PINESY, '--', 'specpls3', '-rompath', os.environ['A2_ROMS'], '-flop1', orig.FILE,
                        '-video', 'none', '-sound', 'none', '-nothrottle', '-skip_gameinfo', '-noplugins', '-autoboot_delay', '0',
                        '-autoboot_script', os.path.join(HERE, 'original.lua'), '-cfg_directory', base + '.mame',
                        '-nvram_directory', base + '.mame', '-snapshot_directory', base + '.mame'],
                       env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    subprocess.run([HOST, os.path.join(OUT, 'memory.bin'), base + '.list', base + '.original', base + '.ours'], check=True)
    a = [l.split() for l in open(base + '.original') if l[0] == 'P' or l[0] in 'DLWS']
    b = [l.split() for l in open(base + '.ours')]
    note = [' '.join(l) for l in b if l[0] == 'R']
    b = [l for l in b if l[0] != 'R']
    ended = (a[-1][0], b[-1][0])
    a, b = [l for l in a if l[0] == 'P'], [l for l in b if l[0] == 'P']
    for n, (x, y) in enumerate(zip(a, b)):
        x, y = bytes.fromhex(''.join(x[3:])), bytes.fromhex(''.join(y[2:]))
        if x == y:
            continue
        flat = dict(zip(ADDRESSES, x))
        bad = ['%04x: %02x, ours %02x' % (p, v, w) for p, v, w in zip(ADDRESSES, x, y)
               if v != w and p not in SKIP and not skip(p, flat)]
        if bad:
            return '%s: pass %d of %d differs: %s %s' % (name, n, len(a), '; '.join(bad[:12]), note[:1])
    if len(a) != len(b) or (ended[0] != ended[1] and ended != ('DONE', 'ON')):
        return '%s: %d passes to %s, ours %d to %s %s' % (name, len(a), ended[0], len(b), ended[1], note[:1])
    return '%s: %d passes the same, end %s' % (name, len(a), ended[0])


def main():
    if 'A2_ROMS' not in os.environ:
        sys.exit('A2_ROMS is not set: a folder with the ROM set specpls3 of MAME')
    os.makedirs(OUT, exist_ok=True)
    memory = os.path.join(OUT, 'memory.bin')
    with open(memory + str(os.getpid()), 'wb') as f:
        f.write(orig.MEM)
    os.replace(memory + str(os.getpid()), memory)
    subprocess.run(['cc', '-Wall', '-Wextra', '-fsanitize=undefined,address', '-g', '-I' + os.path.join(TOP, 'src'), '-o', HOST,
                    os.path.join(HERE, 'host.c')] + [os.path.join(TOP, 'src', 'rules', n) for n in ('rules.c', 'state.c')], check=True)
    games = {}
    for l in open(os.path.join(HERE, 'lists.txt')):
        if ':' in l and l[0] != '#':
            name, rest = l.split(':')
            games[name] = [x.strip() for x in rest.split(',')]
    args = [a for a in sys.argv[1:] if a != '-k']
    part, parts = 1, 1
    if args[:1] == ['-p']:
        part, parts = map(int, args[1].split('/'))
        args = args[2:]
    names = (args or list(games))[part - 1::parts]
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        for r in pool.map(lambda n: game(n, games[n]), names):
            print(r)
            bad += 'the same' not in r
    os.remove(HOST)
    sys.exit(bad and '%d games differ' % bad)


main()
