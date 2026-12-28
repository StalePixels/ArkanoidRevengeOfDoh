"""The original's own formats: levels, pictures with their rows in turn, tunes."""
from orig import MEM, MUSIC

BRICKS, LEVELS = 176, 68
O_LEVELS = 0x5B90


def word(a, mem=MEM):
    return mem[a] | mem[a + 1] << 8


def layouts():
    """(address, aliens, kind of alien, 176 bricks) for each layout. A counter runs
    on from one to the next: below 0x42 so many bytes as they are, else a byte
    256 - n times. The place of a layout is the first byte that it reads."""
    at, left, out = O_LEVELS, 0, []

    def take():
        nonlocal at, left
        while not left:
            left, at = MEM[at], at + 1
        value = MEM[at]
        if left < 0x42:
            left, at = left - 1, at + 1
        else:
            left = left + 1 & 255
            at += not left
        return value

    for _ in range(LEVELS):
        start = at
        out.append((start, take(), take(), [take() for _ in range(BRICKS)]))
    return out, at


def zigzag(address, columns, rows):
    """A picture with a mask byte before each byte, and every second row from
    right to left. 0 black, 1 white, 2 what is behind."""
    out = []
    for r in range(rows):
        row = []
        for c in range(columns):
            at = address + (r * columns + (columns - 1 - c if r & 1 else c)) * 2
            mask, bits = MEM[at], MEM[at + 1]
            row += [1 if bits >> b & 1 else 2 if mask >> b & 1 else 0 for b in range(7, -1, -1)]
        out.append(row)
    return out


def plain(address, columns, rows):
    return [[MEM[address + r * columns + c] >> b & 1 for c in range(columns) for b in range(7, -1, -1)] for r in range(rows)]


# The code of a tune: what follows each command, in bytes.
O_TUNES, TUNES, O_PATCHES, O_NOTES, O_EFFECTS, EFFECTS = 0xCD11, 5, 0xCF97, 0xC987, 0xCF97, 14
SIZES = {0x80: 0, 0x82: 0, 0x84: 2, 0x86: 2, 0x88: 2, 0x8A: 2, 0x8C: 2, 0x8E: 2, 0x90: 1, 0x92: 1, 0x94: 0}
DATA = {0x88: 15, 0x8A: 9, 0x8C: 28, 0x8E: 32}


def stream(address):
    """[(address, text)], the address after it, the streams that it calls, and {address: length} of its tables."""
    m, at, out, calls, tables = MUSIC, address, [], [], {}
    while True:
        op, start = m[at], at
        at += 1
        if op < 0x80:
            out.append((start, '%s %d' % ('note %d' % op if op < 0x68 else 'rest' if op == 0x68 else 'tie', m[at])))
            at += 1
            continue
        size = SIZES[op]
        arg = m[at] if size == 1 else word(at, m) if size == 2 else 0
        at += size
        out.append((start, '%02x %04x' % (op, arg)))
        if op in DATA:
            tables[arg] = DATA[op]
        if op == 0x84:
            calls.append(arg)
        if op == 0x86:
            calls.append(arg)
        if op in (0x80, 0x82, 0x86):
            return out, at, calls, tables
