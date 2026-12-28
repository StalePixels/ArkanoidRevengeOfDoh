"""Starts a build on a copy of an SD card image, with pinesy-harness.

A2_HARNESS is the folder of pinesy-harness. A2_LIMIT is how many seconds a run may
take, for a computer that is busy. The original must be in original/.
"""
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
NAME = 'ArkanoidRevengeOfDoh'
DISK = 'Arkanoid 2 - Revenge Of Doh.dsk'
BUILD = 'release' if '-r' in sys.argv else 'debug'
OUT = os.path.join(TOP, 'build', 'test', 'next')


def symbols():
    """{name: (page or None, address)} of the build's link map. No page: main memory."""
    out = {}
    with open(os.path.join(TOP, 'build', BUILD, 'tmp', NAME + '.map')) as f:
        for l in f:
            m = re.match(r'(\w+)\s+= \$([0-9A-F]+) ; addr, \w+, [^,]*, [^,]*, ([^,]*),', l)
            if m:
                bank = re.match(r'(?:code_|rodata_|data_|bss_)?BANK_(\d+)', m[3])
                a = int(m[2], 16)
                out[m[1].lstrip('_')] = (int(bank[1]) * 2 + (a >> 13 & 1) if bank else None, a & 0xFFFF)
    return out


def run(name, seconds, lines=(), probe=None, env=None, original=True, live=False):
    """Runs a scenario and returns its folder. lines are the harness's own. live: with the
    network, and then at real speed."""
    if 'A2_HARNESS' not in os.environ:
        sys.exit('A2_HARNESS is not set: the folder of pinesy-harness')
    work = os.path.join(OUT, name)
    os.makedirs(work, exist_ok=True)
    disk = os.path.join(work, 'orig.dsk')       # the harness takes no name with a space
    shutil.copy(os.path.join(TOP, 'original', DISK), disk)
    s = (['live cdn.nextbestnetwork.com'] if live else ['no-network', 'mame -nothrottle']) + ['seconds %s' % seconds, 'timeout %s' % os.environ.get('A2_LIMIT', '50'),
         'put %s /a2/a2.nex' % os.path.join(TOP, 'build', BUILD, NAME + '.nex'), 'autostart .cd "/a2"']
    if original:
        s += ['put %s /a2/orig.dsk' % disk, 'autostart MOVE "orig.dsk" TO "%s"' % DISK]
    scenario = os.path.join(work, NAME + '-' + name + '.scn')
    with open(scenario, 'w') as f:
        f.write('\n'.join(s + ['autostart .nexload a2.nex'] + list(lines)) + '\n')
    e = dict(os.environ, PINESY_HARNESS_RUNS=OUT, **(env or {}))
    if probe:
        e['PINESY_HARNESS_PROBE'] = probe
    r = subprocess.run([os.path.join(os.environ['A2_HARNESS'], 'run.py'), scenario], env=e, capture_output=True, text=True)
    folder = os.path.join(OUT, NAME + '-' + name, 'latest')
    if r.returncode:
        print(r.stdout[-1500:] + r.stderr[-1500:])
    return folder
