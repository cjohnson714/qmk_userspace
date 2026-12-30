#!/usr/bin/env python3
"""Rebuilds the RP2040 autocorrect list, ordered by catches per byte.

    pip install wordfreq codespell; npm i an-array-of-english-words @stdlib/datasets-female-first-names-en @stdlib/datasets-male-first-names-en
    python3 tools/make_dictionary.py path/to/node_modules

Existing entries are kept, unless ON_PURPOSE or -in slang rules them out. New ones are whole-word (":typo:") and must pass the 4-to-1 rule: you mean the
correction at least 4 times as often as anything else you could have meant by that typing. The mistype
rates are a model (WEIGHT below), not measurements. Afterwards, regenerate the data files with
qmk generate-autocorrect-data, and copy the top of the list to the Pro Micro's (tests/check.py checks it)."""
import json, os, pathlib, re, sys
import codespell_lib
from wordfreq import top_n_list, word_frequency

K = pathlib.Path(__file__).resolve().parent.parent / 'keyboards/lily58/rev1/keymaps/cjohnson714'
LIST = K / 'autocorrect_dictionary_rp2040.txt'
SIZE, RATIO, OTHER_LANGUAGES = 3500, 4, 0.01  # entries; the rule; how much of another language you type
ROWS = ('qwertyuiop', 'asdfghjkl', 'zxcvbnm')
POS = {c: (x + (0, 0.25, 0.75)[y], y) for y, row in enumerate(ROWS) for x, c in enumerate(row)}
NEAR = {a: [b for b in POS if a != b and abs(POS[a][0] - POS[b][0]) <= 1 and abs(POS[a][1] - POS[b][1]) <= 1]
        for a in POS}
UNIT = 0.004  # chance of one particular slip in one typing of a word, times:
# A finger usually misses sideways (same row), much less often up or down.
WEIGHT = {'swap': 1.0, 'double': 0.6, 'drop': 0.5, 'wrong': 0.15, 'extra': 0.08}
OTHER_ROW = 0.2
PUBLISHED, MISSPELLING = 5, 10  # mistakes typed per one that survives into published text

modules = pathlib.Path(sys.argv[1])
english = set(json.load(open(modules / 'an-array-of-english-words/index.json')))
names = {n.strip().lower() for f in modules.glob('@stdlib/datasets-*first-names-en/data/*.txt') for n in open(f)}
assert names, 'first-name lists not found'
# Names, brands, places, abbreviations, slang and real words: people type these on purpose.
ON_PURPOSE = set("""
simeone antti numan choos goos jame ofo tello xcode liker hurr infp sirte motherf nolte blac
moore boyd hans hugh wong kohn abby noone suh caf dota cleary socal sadi gud ded ambien basf flagg yeats intl
cna nwo lazer gir abl haa godo alo edn chanel dum herr shen apologism adventus boren boyes boye brite brower
carew creedence cruze daro dayz daya earnt coty bering beren brest hoth biol doot fiore fite forde folx gord
hax holme hime jove jost jeet mert lile linz lene linde lats lsat maco markey medan parm paye parana pitty
humber hashi inyo kidz getz goole ehr optin persson peron grom mayu mian misa chie asser preds publix ratner
rael reda reay riek rocko seema seve showa soong sumer slac tigger tims timex thani thanh woh wew zaid sajid
saif saud sats yume thq hite ight tork trai weill wilk yori bren kore
""".split())
NEVER = {'wth', 'pres', 'kung', 'mored', 'thei', 'welp', 'sith', 'stoll', 'mire'}  # typed on purpose, though the lists don't say so
freq = lambda w, lang='en': word_frequency(w, lang)
words = [w for w in top_n_list('en', 6000) if re.fullmatch('[a-z]{4,}', w) and w in english]


def slips(w):
    """Every single slip on the way to typing w -> its weight."""
    out = {}
    def add(t, kind, scale=1):
        if t != w:
            out[t] = out.get(t, 0) + WEIGHT[kind] * scale
    for i, c in enumerate(w):
        add(w[:i] + w[i + 1:], 'double' if c in w[i - 1:i] + w[i + 1:i + 2] else 'drop')
        add(w[:i] + c + w[i:], 'double')
        add(w[:i] + w[i + 1:i + 2] + c + w[i + 2:], 'swap')
        for n in NEAR.get(c, ()):
            row = 1 if POS[n][1] == POS[c][1] else OTHER_ROW
            add(w[:i] + n + w[i + 1:], 'wrong', row)
            add(w[:i] + n + w[i:], 'extra', row)
            add(w[:i + 1] + n + w[i + 1:], 'extra', row)
    return out


misspelt = {}  # codespell: typo -> the one word it can mean
for line in open(os.path.dirname(codespell_lib.__file__) + '/data/dictionary.txt'):
    typo, fix = line.strip().split('->')
    if ',' not in fix:
        misspelt[typo] = fix

cand = {}  # typo -> {word: how often it is typed by mistake}
for w in words:
    for t, weight in slips(w).items():
        cand.setdefault(t, {})[w] = freq(w) * UNIT * weight
for t, w in misspelt.items():
    if re.fullmatch('[a-z]{3,}', t) and w in english:
        cand.setdefault(t, {}).setdefault(w, 0)

lines = [l for l in LIST.read_text().split('\n')]
head = [l for l in lines if l.startswith('#')]
old = [tuple(x.strip() for x in l.split('->')) for l in lines if '->' in l and not l.startswith('#')]


def entry(typo, fix, score):  # QMK stores the typo and only the part of the fix that differs
    same = len(os.path.commonprefix([typo.strip(':'), fix]))
    return (score / (len(typo.strip(':')) + len(fix) - same + 3), typo, fix)


def on_purpose(typo, fix):  # names, brands, abbreviations, and "goin" for "going"
    t = typo.strip(':')
    return t in ON_PURPOSE or typo == f':{t}:' and fix == t + 'g' and t.endswith('in')


print('removed:', *[t for t, f in old if on_purpose(t, f)])
old = [(t, f) for t, f in old if not on_purpose(t, f)]
ranked = []
for typo, fix in old:  # score what each existing entry catches
    core, target = typo.strip(':'), fix.lower()
    start, end = typo[0] == ':', typo[-1] == ':'
    hits = [w for w in words if (w == target if start and end else w.startswith(target) if start
                                 else w.endswith(target) if end else target in w)] or [target]
    score = sum(freq(w) * UNIT * slips(w).get(w.replace(target, core), 0) for w in hits)
    if core not in english or core == target.replace("'", ''):  # "cant" in print is mostly a missing apostrophe
        score += (MISSPELLING if core in misspelt else PUBLISHED) * freq(core)
    ranked.append(entry(typo, fix, score))

fragments = [t.replace(':', ' ') for t, _ in old]
new = []
for t, meant in cand.items():
    if t in NEVER or (t in names and t not in english) or len(t) < 3 or (len(t) < 4 and t not in misspelt):
        continue
    best = sorted(meant, key=meant.get, reverse=True)
    w = misspelt.get(t) if misspelt.get(t) in english else best[0]
    if on_purpose(f':{t}:', w):
        continue
    seen = freq(t)
    catches = max(meant.get(w, 0), 0 if t in english else (MISSPELLING if t in misspelt else PUBLISHED) * seen)
    meant_else = max([v for k, v in meant.items() if k != w], default=0)
    deliberate = (seen if t in english else 0) + OTHER_LANGUAGES * max(freq(t, l) for l in ('es', 'fr', 'de', 'it', 'pt', 'nl'))
    if t not in english and t not in misspelt and seen > 0.002 * freq(w):
        continue  # too common to be a mistake: slang, a name, an abbreviation
    if catches < RATIO * max(meant_else, deliberate) or not catches:
        continue
    new.append(entry(f':{t}:', w, catches))

for score, typo, fix in sorted(new, reverse=True):
    if len(ranked) >= SIZE:
        break
    padded = typo.replace(':', ' ')
    if not any(f in padded or padded in f for f in fragments):  # QMK refuses typos inside one another
        ranked.append((score, typo, fix))
        fragments.append(padded)

ranked.sort(key=lambda e: -e[0])
LIST.write_text('\n'.join(head) + '\n' + ''.join(f'{t:<20} -> {f}\n' for _, t, f in ranked))
assert len(ranked) == SIZE
print(len(old), 'kept,', len(ranked) - len(old), 'added')
