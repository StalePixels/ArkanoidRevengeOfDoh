"""The original's memory as the game starts, with the file offset of every byte.

MEM is the 64K with bank 0 at 0xC000, and SRC has the offset in the file for each
address, or -1. MUSIC and MUSIC_SRC are bank 1 at 0xC000, the music.

The disk has track 0 with 9 sectors of 512 bytes, then tracks with 5 of 1024.
The loader reads whole sectors in order: the screen to 0x4000, the music to
0x5DC0, the game to 0x7C00 and on to 0xFFFF in bank 0. A small routine then
copies the music to bank 1. The game starts at 0x8101, and copies 0xB14C to
0xD527 down to 0x5B80. Nothing is packed or scrambled.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
FILE = os.path.join(ROOT, 'original', 'Arkanoid 2 - Revenge Of Doh.dsk')
MUSIC_SIZE = 0x1305
MOVED_FROM, MOVED_TO, MOVED_SIZE = 0xB14C, 0x5B80, 0x23DC


def offset(n):
    """The offset in the file of byte n of the data of tracks 1 and up."""
    return 0x1400 + n // 5120 * 5376 + 256 + n % 5120


with open(FILE, 'rb') as f:
    DATA = f.read()
MEM = bytearray(65536)
SRC = [-1] * 65536
LOADED = [-1] * 65536           # SRC before the start-up moves anything
MUSIC = bytearray(65536)
MUSIC_SRC = [-1] * 65536


def load(mem, src, start, first, size):
    for n in range(size):
        src[start + n] = offset(first + n)
        mem[start + n] = DATA[src[start + n]]


load(MEM, SRC, 0x4000, 0, 6912)
load(MUSIC, MUSIC_SRC, 0xC000, 0x1C00, MUSIC_SIZE)
load(MEM, SRC, 0x7C00, 0x3000, 0x8400)
LOADED = list(SRC)
for n in range(MOVED_SIZE):
    MEM[MOVED_TO + n] = DATA[LOADED[MOVED_FROM + n]]
    SRC[MOVED_TO + n] = LOADED[MOVED_FROM + n]
os.makedirs(OUT, exist_ok=True)


def pieces(address, length, src=None):
    """The pieces in the file of a run of memory."""
    src = src or SRC
    out = []
    for a in range(address, address + length):
        if out and out[-1]['offset'] + out[-1]['length'] == src[a]:
            out[-1]['length'] += 1
        else:
            out.append({'file': 1, 'offset': src[a], 'length': 1})
    return out
