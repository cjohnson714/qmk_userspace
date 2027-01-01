#!/usr/bin/env python3
"""Shrinks QMK's autocorrect data: the same endings are stored once and pointed at. The keyboard code is unchanged.

For the RP2040's list. Run it on the header that `qmk generate-autocorrect-data` writes:
    python3 tools/squeeze.py path/to/autocorrect_data_rp2040.h

QMK's format is a tree with 2-byte absolute links, so any link may point at bytes another word already uses:
  leaf    0x80+backspaces, text, 0
  branch  (key, link low, link high) ..., 0    the first key has 0x40 added
  chain   key, key, ..., 0, then the next node
Running it twice is harmless."""
import re, sys

ARRAY = re.compile(r'(autocorrect_data\[DICTIONARY_SIZE\] PROGMEM = \{)(.*?)(\};)', re.S)


def chain(keys, child):
    return ('C', keys + child[1], child[2]) if child[0] == 'C' else ('C', keys, child)


def read(data, at=0, memo=None):
    """The tree at `at`, as nested tuples, so equal subtrees compare equal."""
    memo = {} if memo is None else memo
    if at not in memo:
        b = data[at]
        if b & 0x80:
            memo[at] = ('L', bytes(data[at:data.index(0, at + 1) + 1]))
        elif b & 0x40:
            links = []
            while data[at + 3 * len(links)]:
                i = at + 3 * len(links)
                links.append((data[i] & 63, read(data, data[i + 1] | data[i + 2] << 8, memo)))
            # a one-way branch is only a jump: the same thing as a one-key chain
            memo[at] = chain(bytes([links[0][0]]), links[0][1]) if len(links) == 1 else ('B', tuple(links))
        else:
            end = data.index(0, at)
            memo[at] = chain(bytes(data[at:end]), read(data, end + 1, memo))
    return memo[at]


def write(root):
    out, at = bytearray(), {}

    def depth(node):  # longest chains first, so shorter ones can reuse their tails
        return len(node[1]) if node[0] == 'C' else 0

    def place(node):
        if node in at:
            return at[node]
        start = len(out)
        if node[0] == 'L':
            out.extend(node[1])
        elif node[0] == 'B':
            out.extend(bytes(3 * len(node[1]) + 1))
            for n, (key, child) in sorted(enumerate(node[1]), key=lambda c: -depth(c[1][1])):
                to = place(child)
                out[start + 3 * n:start + 3 * n + 3] = bytes([key | (0 if n else 0x40), to & 255, to >> 8])  # 0x40 on the first only
        else:
            _, keys, child = node
            tail = next((i for i in range(1, len(keys)) if ('C', keys[i:], child) in at), None)
            if tail is not None:  # this chain ends like one already written
                jump(keys[:tail], at['C', keys[tail:], child])
            elif child in at and len(child[1]) > 2:
                jump(keys, at[child])
            else:
                out.extend(keys + b'\0')
                for i in range(len(keys)):
                    at['C', keys[i:], child] = start + i
                if child in at:  # a tiny leaf: a copy is smaller than a jump
                    out.extend(child[1])
                else:
                    place(child)
        at[node] = start
        return start

    def jump(keys, to):  # the keys, the last one as a one-way branch to `to`
        if len(keys) > 1:
            out.extend(keys[:-1] + b'\0')
        out.extend([0x40 | keys[-1], to & 255, to >> 8, 0])

    place(root)
    assert len(out) <= 0xFFFF
    return bytes(out)


def unpack(header_text):
    return bytes(int(x, 0) for x in re.findall(r'0x[0-9A-Fa-f]+|\d+', ARRAY.search(header_text)[2]))


def squeeze(path):
    text = open(path, encoding='utf-8').read()
    old = unpack(text)
    new = write(read(old))
    if len(new) >= len(old):
        return print(f'{path}: already squeezed ({len(old):,} bytes)')
    assert read(new) == read(old), 'the words changed'
    rows = ',\n    '.join(', '.join(f'0x{b:02X}' for b in new[i:i + 10]) for i in range(0, len(new), 10))
    text = ARRAY.sub(lambda m: f'{m[1]}\n    {rows}\n{m[3]}', text)
    text = re.sub(r'(#define DICTIONARY_SIZE )\d+', rf'\g<1>{len(new)}', text)
    open(path, 'w', encoding='utf-8', newline='\n').write(text)
    print(f'{path}: {len(old):,} -> {len(new):,} bytes ({1 - len(new) / len(old):.0%} smaller)')


if __name__ == '__main__':
    for path in sys.argv[1:]:
        squeeze(path)
