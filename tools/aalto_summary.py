#!/usr/bin/env python3
"""Boils the Aalto 136M Keystrokes zip down to a small file of typing mistakes. Python 3.8+, nothing to install.

    python aalto_summary.py Keystrokes.zip --limit 500     quick try first
    python aalto_summary.py Keystrokes.zip                 everything

Don't unzip the download. Writes aalto_summary.json.gz next to where you run it."""
import argparse, collections, difflib, gzip, io, json, re, sys, zipfile

NEEDED = ('TEST_SECTION_ID', 'SENTENCE', 'USER_INPUT', 'LETTER', 'PRESS_TIME')


def rows(z, name):
    """A tab-separated file inside the zip, as dicts."""
    with z.open(name) as f:
        lines = io.TextIOWrapper(f, encoding='utf-8', errors='replace', newline='')
        head = lines.readline().rstrip('\r\n').split('\t')
        for line in lines:
            values = line.rstrip('\r\n').split('\t')
            if len(values) == len(head):
                yield dict(zip(head, values))


def number(text):
    try:
        return float(text)  # the data writes some numbers as 5.2e+07
    except ValueError:
        return 0.0


def words(text):
    return re.findall(r"[a-z']+", text.lower())


def replay(keys):
    """Yields (text, corrected) each time a run of Backspaces starts, then once for the final text."""
    text, deleting = [], False
    for key in keys:
        if key == 'BKSP':
            if not deleting:
                yield ''.join(text), True
            deleting = True
            if text:
                text.pop()
        elif len(key) == 1:
            text.append(key)
            deleting = False
    yield ''.join(text), False


def kind_of_slip(typed, want):
    """The first place they differ, as (kind, the letters meant, the letters typed)."""
    i = next((i for i, (a, b) in enumerate(zip(typed, want)) if a != b), min(len(typed), len(want)))
    t, w, nt, nw = typed[i:i + 1], want[i:i + 1], typed[i + 1:i + 2], want[i + 1:i + 2]
    if not t:
        return None  # only unfinished so far
    if not w:
        return ('extra', want[-1:], t)
    if t == nw and nt == w:
        return ('swap', w + nw, t + nt)
    if nt == w and t != nw:
        return ('extra', w, t)
    if t == nw:
        double = w in (want[i - 1:i] if i else '') or w == nw
        return ('undouble' if double else 'drop', w, '')
    if t == want[i - 1:i]:
        return ('double', t, t)
    return ('wrong', w, t)


def add_sentence(out, sentence, keys):
    want = words(sentence)
    seen = set()  # (word number, what was typed): count each once
    for text, corrected in replay(keys):
        got = words(text)
        if not got:
            continue
        # which words to look at: the one under the cursor when correcting, every word at the end
        indexes = [len(got) - 1] if corrected else range(len(got))
        finished = not corrected or text[-1:] in ' .,;:!?'
        for i in indexes:
            if i >= len(want) or got[i] == want[i]:
                continue
            typed, meant = got[i], want[i]
            if difflib.SequenceMatcher(None, typed, meant).ratio() < 0.6:
                continue  # a different word (skipped or lost place), not a slip
            whole = finished or i < len(got) - 1
            if not whole and meant.startswith(typed):
                continue
            if (i, typed) in seen:
                continue
            seen.add((i, typed))
            out['whole' if whole else 'partial'][f"{typed} {meant} {'fixed' if corrected else 'left'}"] += 1
            slip = kind_of_slip(typed, meant)
            if slip:
                out['slips']['|'.join(slip)] += 1
    for w in want:
        out['words'][w] += 1
        padded = f'^{w}$'
        out['letters'].update(w)
        out['pairs'].update(padded[i:i + 2] for i in range(len(padded) - 1))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('zip')
    ap.add_argument('--limit', type=int, help='stop after this many people')
    ap.add_argument('--out', default='aalto_summary.json.gz')
    args = ap.parse_args()

    z = zipfile.ZipFile(args.zip)
    files = [n for n in z.namelist() if n.endswith('_keystrokes.txt')]
    if not files:
        sys.exit('No *_keystrokes.txt files in that zip. First names inside: ' + ', '.join(z.namelist()[:5]))
    layout = {}
    for n in z.namelist():
        if n.endswith('metadata_participants.txt'):
            layout = {r.get('PARTICIPANT_ID'): r.get('LAYOUT', '').lower() for r in rows(z, n)}
    if not layout:
        print('No participant list found, so keyboard layouts are not filtered.')

    # "test" people are held back so the new lists can be scored on typing they weren't built from
    sets = {s: collections.defaultdict(collections.Counter) for s in ('train', 'test')}
    people = collections.Counter()
    for count, name in enumerate(files, 1):
        if args.limit and people['used'] >= args.limit:
            break
        person = name.rsplit('/', 1)[-1].split('_')[0]
        if count % 2000 == 0:
            print(f'{count:,} of {len(files):,} files', flush=True)
        if layout and layout.get(person) != 'qwerty':
            people['not qwerty'] += 1
            continue
        sections = collections.defaultdict(list)
        for r in rows(z, name):
            if any(k not in r for k in NEEDED):
                sys.exit(f'Unexpected columns in {name}: {list(r)}')
            sections[r['TEST_SECTION_ID'], r['SENTENCE'], r['USER_INPUT']].append(r)  # IDs can be rounded
        out = sets['test' if int(person) % 5 == 0 else 'train']
        for keystrokes in sections.values():
            keystrokes.sort(key=lambda r: number(r['PRESS_TIME']))  # ties keep the file's order
            keys = [r['LETTER'] for r in keystrokes]
            for text, corrected in replay(keys):
                pass
            # arrows or mouse clicks move the cursor, which this can't follow: skip those sentences
            if text.strip() != keystrokes[0]['USER_INPUT'].strip():
                people['sentences skipped'] += 1
                continue
            add_sentence(out, keystrokes[0]['SENTENCE'], keys)
            people['sentences used'] += 1
        people['used'] += 1

    for tables in sets.values():  # one-off mistakes are noise, and most of the file size
        for table in ('whole', 'partial'):
            tables[table] = {k: v for k, v in tables[table].items() if v > 1 or args.limit}
    with gzip.open(args.out, 'wt', encoding='utf-8') as f:
        json.dump({'people': people, **sets}, f, separators=(',', ':'))
    print(dict(people))
    if people['sentences skipped'] > people['sentences used']:
        print('WARNING: most sentences were skipped, so something is wrong. Send me the numbers above.')
    print('Wrote', args.out, '- upload that file.')


if __name__ == '__main__':
    main()
