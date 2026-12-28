#!/usr/bin/env python3
"""Compares src/tune/ with the original: the AY's registers after each step, for
each tune with all effects over it. A2_ROMS is as for test/rules/run.py."""
import concurrent.futures
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import orig                                                     # noqa: E402

OUT = os.path.join(TOP, 'build', 'test', 'tune')
PINESY = os.environ.get('PINESY', '/Applications/Pinesy.app/Contents/MacOS/Pinesy')
os.makedirs(OUT, exist_ok=True)
if 'A2_ROMS' not in os.environ:
    sys.exit('A2_ROMS is not set: a folder with the ROM set specpls3 of MAME')
with open(os.path.join(OUT, 'music.bin'), 'wb') as f:
    f.write(orig.MUSIC)
subprocess.run(['cc', '-Wall', '-Wextra', '-DTUNE_TEST', '-fsanitize=undefined,address', '-g', '-I' + os.path.join(TOP, 'src'), '-o', os.path.join(OUT, 'host'),
                os.path.join(HERE, 'host.c'), os.path.join(TOP, 'src', 'tune', 'tune.c')], check=True)


def tune(n):
    log, w = os.path.join(OUT, 'tune%d.log' % n), os.path.join(OUT, 'mame%d' % n)
    os.makedirs(w, exist_ok=True)
    subprocess.run(['timeout', '-k', '5', '60', PINESY, '--', 'specpls3', '-rompath', os.environ['A2_ROMS'], '-flop1', orig.FILE, '-video', 'none',
                    '-sound', 'none', '-nothrottle', '-skip_gameinfo', '-noplugins', '-autoboot_delay', '0', '-autoboot_script', os.path.join(HERE, 'original.lua'),
                    '-cfg_directory', w, '-nvram_directory', w, '-snapshot_directory', w],
                   env=dict(os.environ, A2_LOG=log, A2_TUNE=str(n), SDL_VIDEODRIVER='dummy'), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    r = subprocess.run([os.path.join(OUT, 'host'), os.path.join(OUT, 'music.bin'), log], capture_output=True, text=True)
    return r.returncode, 'tune %d: %s' % (n, (r.stdout + r.stderr[:300]).strip())


with concurrent.futures.ThreadPoolExecutor(2) as pool:
    results = list(pool.map(tune, range(5)))
print('\n'.join(t for _, t in results))
sys.exit(any(c for c, _ in results))
