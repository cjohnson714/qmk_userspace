#!/usr/bin/env python3
"""Packs autocorrect_dictionary.txt into autocorrect_promicro.inc, about 2.3 bytes a word (QMK's format takes 10).

    python3 tools/pack_autocorrect.py            packs, reads it all back, and says how big it is

Nothing is stored twice. Right words are sorted, so each only says how many letters it keeps from the one before. A
typo is its right word plus the slip that makes it: a letter dropped, doubled, swapped, added or replaced by one
nearby on the keyboard. All of that goes through rans.py, where a likely thing costs a fraction of a bit.

The words sit in 54 drawers by the letter a typo starts with, so a lookup opens one: 0 for typos that count inside a
word too ("typo"), 2-27 for the start of a word (":typo"), 28-53 for whole words only (":typo:").

A drawer is a run of: how many letters to keep + 1 (0 ends the drawer), the next letters, 0, then the word's slips.
A slip is its kind (0 ends the list), how far it is from the slip before, and a letter if it needs one."""
import collections, math, pathlib, random, re, sys
import rans

ROOT = pathlib.Path(__file__).resolve().parent.parent
K = ROOT / 'keyboards/lily58/rev1/keymaps/cjohnson714'
LIST, PACKED = K / 'autocorrect_dictionary.txt', K / 'autocorrect_promicro.inc'

LETTERS = "\0 qwertyuiopasdfghjklzxcvbnm'I"  # letter numbers, as in tiny.h: 0 ends a word; neighbours are close
NUMBER = {c: i for i, c in enumerate(LETTERS)}
KEYCODE = [0, 0x2C] + [4 + ord(c) - ord('a') for c in LETTERS[2:28]] + [0x34, 4 + 8]
SLIPS = ['end', 'drop', 'replace', 'add', 'double', 'swap', 'join']  # join: this slip and the next make one typo
JOIN, NEARBY = SLIPS.index('join'), 10  # how far along the row a replacement may be
GROUPS = 3  # letters are guessed from the one before, which falls in one of this many groups
TABLES = ['KEEP', 'SLIP1', 'SLIP', 'AT1', 'AT', 'NEAR'] + [f'LETTER{g}' for g in range(GROUPS)]


def drawer(typo):
    start, end = typo[0] == ':', typo[-1] == ':'
    assert start or not end, f'{typo}: a typo can count at the start of a word, or alone, or anywhere'
    return NUMBER[typo.strip(':')[0]] + 26 * end if start else 0


def slips(typo, word, cost):
    """The cheapest chain of slips that turns word into typo, as (kind, place, letter)."""
    w, n, m = word.replace('I', '\1'), len(word), len(typo)  # a capital I is never typed by accident

    def steps(i, j):
        if i < n and j < m and w[i] == typo[j]:
            yield 0, i + 1, j + 1, None
        if i < n:
            yield cost('drop', i, 0), i + 1, j, ('drop', i, '')
        if i < n and j < m and w[i] != typo[j] and w[i].isalpha():
            near = NUMBER[typo[j]] - NUMBER[w[i]]
            if abs(near) <= NEARBY:
                yield cost('replace', i, near), i + 1, j + 1, ('replace', i, typo[j])
        if j < m:
            yield cost('add', i, NUMBER[typo[j]]), i, j + 1, ('add', i, typo[j])
        if i < n and j < m and typo[j] == w[i]:
            yield cost('double', i, 0), i, j + 1, ('double', i, '')
        if i + 1 < n and j + 1 < m and w[i] != w[i + 1] and typo[j:j + 2] == w[i + 1] + w[i]:
            yield cost('swap', i, 0), i + 2, j + 2, ('swap', i, '')

    best = {(n, m): (0, [])}
    for i in range(n, -1, -1):
        for j in range(m, -1, -1):
            if (i, j) != (n, m):
                best[i, j] = min(((c + 4 * bool(s and best[a, b][1]) + best[a, b][0], ([s] if s else []) + best[a, b][1])
                                  for c, a, b, s in steps(i, j) if (a, b) in best), default=(math.inf, []))
    return best[0, 0][1]


def symbols(entries, group, cost):
    """{drawer: [(table, symbol), ...]}"""
    drawers = collections.defaultdict(lambda: collections.defaultdict(list))
    for typo, word in entries:
        drawers[drawer(typo)][word].append(slips(typo.strip(':'), word, cost))
    out = {}
    for d, words in drawers.items():
        run = out[d] = []
        letter = lambda word, i, c: run.append((f'LETTER{group[NUMBER[word[i - 1]] if i else 0]}', c))
        before = LETTERS[(d - 2) % 26 + 2] if d else ''  # the drawer's letter is a good first guess
        for word in sorted(words):
            keep = 0
            while keep < min(len(word), len(before)) and word[keep] == before[keep]:
                keep += 1
            run.append(('KEEP', keep + 1))
            for i in range(keep, len(word) + 1):
                letter(word, i, NUMBER[word[i]] if i < len(word) else 0)
            first, at = True, 0
            for chain in sorted(words[word], key=lambda c: [(i, kind, x) for kind, i, x in c]):
                for n, (kind, i, x) in enumerate(chain):
                    if n < len(chain) - 1:
                        run += [('SLIP1' if first else 'SLIP', JOIN), ('SLIP', SLIPS.index(kind))]
                    else:
                        run.append(('SLIP1' if first and not n else 'SLIP', SLIPS.index(kind)))
                    run.append(('AT' if at else 'AT1', i - at & 15))
                    at, first = i, False
                    if kind == 'replace':
                        run.append(('NEAR', NUMBER[x] - NUMBER[word[i]] + NEARBY))
                    if kind == 'add':
                        letter(word, i, NUMBER[x])
            run.append(('SLIP', 0))
            before = word
        run.append(('KEEP', 0))
    return out


def tally(drawers):
    count = collections.defaultdict(collections.Counter)
    for run in drawers.values():
        for t, s in run:
            count[t][s] += 1
    return count


def grouped(rows):
    """Which letters make good guesses alike: {letter: group}, by k-means from 40 random starts."""
    best = None
    for seed in range(40):
        pick = random.Random(seed)
        of = {a: pick.randrange(GROUPS) for a in sorted(rows)}
        for _ in range(60):
            sums = [collections.Counter() for _ in range(GROUPS)]
            for a in of:
                sums[of[a]].update(rows[a])
            total = [sum(s.values()) + 2.7 for s in sums]
            new = {a: min(range(GROUPS), key=lambda g: -sum(v * math.log2((sums[g][z] + .1) / total[g]) for z, v in rows[a].items())) for a in of}
            if new == of:
                break
            of = new
        size = -sum(v * math.log2(v / sum(s.values())) for s in sums for v in s.values())
        if best is None or size < best[0]:
            best = size, of
    return [best[1].get(a, 0) for a in range(len(LETTERS))]


def fit(entries):
    """The groups and the cheapest slips depend on each other: a few rounds settle it."""
    cost = lambda kind, i, x: {'drop': 3.5, 'replace': 4, 'add': 8, 'double': 5, 'swap': 4.5}[kind] + .1 * i
    for _ in range(6):
        rows = collections.defaultdict(collections.Counter)
        for run in symbols(entries, range(len(LETTERS)), cost).values():
            for t, s in run:
                if t.startswith('LETTER'):
                    rows[int(t[6:])][s] += 1
        group = grouped(rows)
        count = tally(symbols(entries, group, cost))
        total = {t: sum(c.values()) for t, c in count.items()}

        def cost(kind, i, x, count=count, total=total):
            bits = lambda t, s: -math.log2((count[t][s] + .05) / total[t])
            return bits('SLIP', SLIPS.index(kind)) + bits('AT1', i) + (bits('NEAR', x + NEARBY) if kind == 'replace' else bits('LETTER0', x) if kind == 'add' else 0)
    return group, symbols(entries, group, cost)


def pack(entries):
    group, drawers = fit(entries)
    tables = {t: rans.table(c) for t, c in tally(drawers).items()}
    for g in range(GROUPS):  # letter tables all the same length, so the group finds its table by shifting
        tables[f'LETTER{g}'] += [0] * (32 - len(tables[f'LETTER{g}']))
    data, at = b'', {}
    for d in sorted(drawers, reverse=True):  # last first: each may share bits with the start of the one after it
        run = rans.encode([(tables[t], s) for t, s in drawers[d]], data or b'\0')
        at = {e: p + len(run) for e, p in at.items()}
        data, at[d] = run + data, 0
    for d in range(54):  # an empty drawer points at any spot that happens to read as "end of the drawer"
        if d not in at:
            at[d] = next(p for p in range(len(data)) if not rans.Decoder(data + bytes(4), p).symbol(tables['KEEP']))
    assert len(data) < 1 << 16
    macros = {'KEYS': [k | g << 6 for k, g in zip(KEYCODE, group)], **{t: tables[t] for t in TABLES[:-GROUPS]},
              'LETTERS': sum((tables[t] for t in TABLES[-GROUPS:]), [])[:64 + len(LETTERS)], 'DATA': list(data)}
    return ('; Written by tools/pack_autocorrect.py from autocorrect_dictionary.txt. Do not edit.\n'
            + ''.join(rans.macro('WORDS_' + t, v) for t, v in macros.items())
            + rans.macro('WORDS_DRAWERS', [f'DATA + {at[d]}' for d in range(54)], '.word'))


def unpack(text):
    """Every (typo, word) in the packed file, read the way tiny.S reads it."""
    m = {name[6:]: v for name, v in rans.macros(text).items()}
    data, found = bytes(m['DATA']) + bytes(4), []
    for d, at in enumerate(m['DRAWERS']):
        read = rans.Decoder(data, at)
        letter = lambda word, i: read.symbol(m['LETTERS'][(m['KEYS'][NUMBER[word[i - 1]] if i else 0] >> 6) * 32:])
        word = LETTERS[(d - 2) % 26 + 2] if d else ''
        while keep := read.symbol(m['KEEP']):
            word = word[:keep - 1]
            while c := letter(word, len(word)):
                word += LETTERS[c]
            at = 0
            slip = read.symbol(m['SLIP1'])
            while slip:
                typo, done = '', 0
                while True:
                    if join := slip == JOIN:
                        slip = read.symbol(m['SLIP'])
                    at = at + read.symbol(m['AT' if at else 'AT1']) & 15
                    typo += word[done:at]
                    kind = SLIPS[slip]
                    if kind == 'replace':
                        typo += LETTERS[NUMBER[word[at]] + read.symbol(m['NEAR']) - NEARBY]
                    elif kind == 'add':
                        typo += LETTERS[letter(word, at)]
                    elif kind == 'double':
                        typo += word[at]
                    elif kind == 'swap':
                        typo += word[at + 1] + word[at]
                    done = at + {'add': 0, 'double': 0, 'swap': 2}.get(kind, 1)
                    slip = read.symbol(m['SLIP'])
                    if not join:
                        break
                found.append((':' * (d > 0) + typo + word[done:] + ':' * (d > 27), word))
    return found


def read_list(path=LIST):
    return re.findall(r'^([^#\s]\S*)\s*->\s*(.*?)\s*$', path.read_text(encoding='utf-8'), re.M)


if __name__ == '__main__':
    entries = read_list()
    limits = dict(re.findall(r'#define (\w+) (\d+)', (ROOT / 'users/cjohnson714/tiny.h').read_text()))
    length = lambda e: len(e[0].strip(':'))
    assert all(re.fullmatch(r"[a-z][a-z']+", t.strip(':')) and re.fullmatch(r"[a-zI' ]+", w) for t, w in entries), 'typos: a-z and \', starting with a letter; right words: those, I and space'
    assert max(map(length, entries)) <= 14, 'cap_history holds 16 keys: see manna-harbour_miryoku.c'
    assert max(len(w) for _, w in entries) <= 15, 'a right word is at most 15 letters: see `fix` in tiny.S'
    assert min(map(length, (e for e in entries if e[0][0] != ':')), default=99) >= int(limits['SHORTEST_INSIDE']), 'lower SHORTEST_INSIDE in tiny.h'
    text = pack(entries)
    assert sorted(unpack(text)) == sorted(entries), 'it does not read back the same'
    PACKED.write_text(text, encoding='utf-8', newline='\n')
    size = sum(len(v) * (1 + (n == 'WORDS_DRAWERS')) for n, v in rans.macros(text).items())
    print(f'{len(entries):,} words in {size:,} bytes, {size / len(entries):.2f} each')
