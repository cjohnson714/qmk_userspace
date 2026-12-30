#!/usr/bin/env python3
"""How many real mistakes would each word list fix? Scored on Aalto typists make_dictionary.py never reads.

    python3 tools/score_dictionary.py path/to/aalto_summary.json.gz"""
import gzip, json, pathlib, sys

K = pathlib.Path(__file__).resolve().parent.parent / 'keyboards/lily58/rev1/keymaps/cjohnson714'
data = json.load(gzip.open(sys.argv[1]))['test']


def fixer(path):
    pats = {}
    for line in path.read_text().split('\n'):
        if '->' in line and not line.startswith('#'):
            typo, fix = (x.strip() for x in line.split('->'))
            pats[typo.replace(':', ' ')] = fix.lower()
    lengths = sorted({len(p) for p in pats})

    def fix(typed):  # like the keyboard: the first typo to be completed wins
        s = f' {typed} '
        for end in range(1, len(s) + 1):
            for n in lengths:
                p = s[end - n:end] if n <= end else None
                if p in pats:
                    new = ' ' * (p[0] == ' ') + pats[p] + ' ' * (p[-1] == ' ')
                    return (s[:end - n] + new + s[end:]).strip()
        return typed
    return fix


total = sum(data['whole'].values())
words = sum(data['words'].values())
for name in ('autocorrect_dictionary.txt', 'autocorrect_dictionary_rp2040.txt'):
    fix = fixer(K / name)
    good = bad = 0
    for key, n in data['whole'].items():
        typed, meant, _ = key.split(' ')
        out = fix(typed)
        if out != typed:
            good, bad = good + n * (out == meant), bad + n * (out != meant)
    broke = sum(n for w, n in data['words'].items() if fix(w) != w)
    print(f'{name}: fixes {good / total:.1%} of {total:,} mistakes, mis-fixes {bad / total:.1%}, '
          f'changes {1e4 * broke / words:.1f} of 10,000 correct words')
