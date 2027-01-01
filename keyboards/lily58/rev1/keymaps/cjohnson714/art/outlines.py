#!/usr/bin/env python3
"""Packs the two typefaces in ../oled_art.h for the Pro Micro: ../oled_art_promicro.inc. Needs numpy.

    python3 art/outlines.py            export.py runs it too

A letter is kept as its outline, not its dots. Going left to right, each column says how far its top and bottom edges
have moved since the last one; users/cjohnson714/tiny.S fills in the ink between them. Most edges don't move, so most
cost about half a bit (tools/rans.py). Tables and all, 945 bytes hold what took 1,539 as dots.

A letter has 2, 4 or 6 edges, as many as its busiest column needs. Spare ones lie on top of each other in pairs, where
they draw nothing, and the packer parks them wherever the next stroke will start."""
import collections, itertools, math, pathlib, re, sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[5] / 'tools'))
import rans

ART, PACKED = HERE.parent / 'oled_art.h', HERE.parent / 'oled_art_promicro.inc'
FAR = 8  # the longest move in one go; 8 or -8 means there is more to come
FONTS = {'BIG': (21, 27), 'SMALL': (11, 15)}  # where the lower half of the edges starts (the baseline), the lowest row


def letters(name, art):
    """[(columns as numbers, top row lowest bit; blank columns to the left; to the right), ...]"""
    def numbers(name):
        return [int(n) for n in re.findall(r'-?\d+', re.search(rf'\b{name}\[\] PROGMEM = {{(.*?)}};', art, re.S)[1])]
    dots, starts, index, out = numbers('COLS'), numbers('COLS_AT'), iter(numbers(name + '_IDX')), []
    shape = iter(numbers(name))
    for width, left, advance in zip(shape, shape, shape):
        rows = 2 + (left & 3)
        at = [starts[rows - 2] + next(index) * rows for _ in range(width)]
        out.append(([int.from_bytes(bytes(dots[a:a + rows]), 'little') for a in at], left >> 2, advance - width - (left >> 2)))
    return out


def edges(column):
    changes = column ^ column << 1
    return [r for r in range(33) if changes >> r & 1]


def moves(d):
    out = []
    while abs(d) >= FAR:
        out.append(FAR if d > 0 else -FAR)
        d -= out[-1]
    return out + [d]


def route(columns, n, cost, start, lowest):
    """The cheapest path for n edges through a letter: (cost, [edges of each column])."""
    import numpy as np
    at, total, back = np.array([start]), np.zeros(1), []
    for column in columns:
        drawn = edges(column)
        if len(drawn) > n:
            return None
        spare = itertools.combinations_with_replacement(range(lowest + 1), (n - len(drawn)) // 2)
        here = np.array([sorted(drawn + [r for r in s for _ in (0, 1)]) for s in spare])
        step = cost[here[None] - at[:, None] + 40].sum(2) + total[:, None]
        back.append((here, step.argmin(0)))
        at, total = here, step.min(0)
    i, path = int(total.argmin()), []
    for here, came in reversed(back):
        path.append([int(r) for r in here[i]])
        i = int(came[i])
    return float(total.min()), path[::-1]


def outlines(font, base, lowest):
    """[(half the edges, [edges of each column]), ...], cheapest as a whole: a few rounds, each priced by the last."""
    import numpy as np
    cost = np.array([1 + 2.2 * abs(d) ** .6 if d else .7 for d in range(-40, 41)])
    for _ in range(5):
        found, count = [], collections.Counter()
        for columns, _, _ in font:
            tries = [(r, n) for n in (1, 2, 3) if (r := route(columns, 2 * n, cost, [0] * n + [base] * n, lowest))]
            (_, path), n = min(tries, key=lambda t: t[0][0])
            found.append((n, path))
            for a, b in zip([[0] * n + [base] * n] + path, path):
                count.update(m for x, y in zip(a, b) for m in moves(y - x))
        bits = {m: -math.log2((count[m] + .05) / sum(count.values())) for m in range(-FAR, FAR + 1)}
        cost = np.array([sum(bits[m] for m in moves(d)) for d in range(-40, 41)])
    return found


def code(n):  # 0, -1, 1, -2, 2... -> 0, 1, 2, 3, 4...
    return 2 * n if n >= 0 else -2 * n - 1


def pack(art):
    heads, runs = [], []
    for name, (base, lowest) in FONTS.items():
        font = letters(name, art)
        for (columns, left, right), (n, path) in zip(font, outlines(font, base, lowest)):
            heads.append(len(columns) | n << 5)
            steps = [m for a, b in zip([[0] * n + [base] * n] + path, path) for x, y in zip(a, b) for m in moves(y - x)]
            runs.append([code(m) for m in [left - 1, *steps, right - 1]])
    table = rans.table(collections.Counter(s for run in runs for s in run))
    data, lengths = b'', []
    for head, run in zip(heads[::-1], runs[::-1]):  # last first: each may share bits with the start of the next
        new = bytes([head]) + rans.encode([(table, s) for s in run], data or b'\0')
        data, lengths = new + data, [len(new)] + lengths
    return (f'; Written by art/outlines.py from oled_art.h. Do not edit.\n.equ EDGE_STILL, {table[0]}  ; the share of moves that are 0\n.equ SMALL, {len(letters("BIG", art))}  ; the first letter of the small type\n'
            + rans.macro('OUTLINES_EDGE', table) + rans.macro('OUTLINES_LENGTHS', lengths) + rans.macro('OUTLINES_DATA', list(data)))


def unpack(text):
    """The letters in the packed file, drawn the way tiny.S draws them, as letters() gives them."""
    m, at, out = rans.macros(text), 0, []
    data = bytes(m['OUTLINES_DATA']) + bytes(4)
    big = int(re.search(r'\.equ SMALL, (\d+)', text)[1])
    for g, length in enumerate(m['OUTLINES_LENGTHS']):
        read = rans.Decoder(data, at + 1)
        def move():
            s = read.symbol(m['OUTLINES_EDGE'])
            return -(s + 1) // 2 if s & 1 else s // 2
        width, n, at = data[at] & 31, data[at] >> 5, at + length
        left = move() + 1
        edge, columns = [0] * n + [FONTS['BIG' if g < big else 'SMALL'][0]] * n, []
        for _ in range(width):
            for i in range(2 * n):
                while True:
                    d = move()
                    edge[i] += d
                    if abs(d) < FAR:
                        break
            ink = 0
            for e in edge:
                ink ^= (1 << e) - 1  # the rows above this edge
            columns.append(ink)
        out.append((columns, left, move() + 1))
    return out


def write():
    art = ART.read_text()
    text = pack(art)
    assert unpack(text) == letters('BIG', art) + letters('SMALL', art), 'it does not read back the same'
    PACKED.write_text(text, encoding='utf-8', newline='\n')
    print('outlines:', sum(map(len, rans.macros(text).values())), 'bytes')


if __name__ == '__main__':
    write()
