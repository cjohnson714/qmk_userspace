#!/usr/bin/env python3
"""Builds the RP2040 autocorrect list, ordered by catches per byte.

    pip install wordfreq codespell; npm i an-array-of-english-words @stdlib/datasets-female-first-names-en @stdlib/datasets-male-first-names-en
    python3 tools/make_dictionary.py path/to/node_modules path/to/aalto_summary.json.gz

tools/hand_picked.txt is always kept. The rest are whole-word (":typo:") and must pass the 4-to-1 rule: you mean
the correction at least 4 times as often as anything else you could have meant by that typing. How often each
slip happens comes from the Aalto 136M Keystrokes study (Dhakal et al., CHI 2018), boiled down by
tools/aalto_summary.py. Only its "train" people are used here; tools/score_dictionary.py scores on the others.
Afterwards, regenerate autocorrect_data_rp2040.h with qmk generate-autocorrect-data and run tools/squeeze.py on it. Then copy the
top of the list to the Pro Micro's and run tools/pack_autocorrect.py (tests/check.py checks both)."""
import gzip, json, os, pathlib, re, sys
import codespell_lib
from wordfreq import top_n_list, word_frequency

K = pathlib.Path(__file__).resolve().parent.parent / 'keyboards/lily58/rev1/keymaps/cjohnson714'
LIST = K / 'autocorrect_dictionary_rp2040.txt'
SIZE, RATIO, OTHER_LANGUAGES = 3500, float(os.environ.get('RATIO', 4)), 0.01  # entries; the rule; how much of another language you type
PUBLISHED, MISSPELLING = 5, 10  # mistakes typed per one that survives into published text
PRIOR = 1000  # how many sightings of a word it takes for its own record to outweigh the general slip rates

modules = pathlib.Path(sys.argv[1])
english = set(json.load(open(modules / 'an-array-of-english-words/index.json')))
names = {n.strip().lower() for f in modules.glob('@stdlib/datasets-*first-names-en/data/*.txt') for n in open(f)}
assert names, 'first-name lists not found'
# Names, brands, places, abbreviations, slang and real words: people type these on purpose.
ON_PURPOSE = set("""
shure helo wya bussy
amd ack hsa bak mapp mau noy ihs onr ang abd daa segway serie frm
foe goof nit jut cassim masia manal japa econo loui thereis therei thelist thinkwe knowif knowi youin willbe willb areyou
wanto morenow fromit fromaps whatis wheni thatis thatb
ect mus fule newyork canyou iknow yknow atleast forthe peasy oled gpt togo toto ibooks lotr sensex ilkley pabst somme amway
opel oden hideo lede trex matchy lyfe botw beeb aust mst myst freq basle aew aer arr aare atr anu aso ando ashe toth kompany
cbse cowes intp tinto minto hmas hdpe hpe hibs farc fajr kfar carne caen cluj elbe macy nre neos dne acn sge iata bata acth actu
breen belen theon thad thao nhat zhan yass revd maint aman iman waal saar atar stix vore naver nevers enver tafe sce
kaep gonna andceo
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
words = [w for w in top_n_list('en', 6000) if re.fullmatch('[a-z]{3,}', w) and w in english]


data = json.load(gzip.open(sys.argv[2]))['train']
slip_count = {tuple(k.split('|')): v for k, v in data['slips'].items()}
letters, pairs, typed_words = data['letters'], data['pairs'], data['words']
seen_typed = {}  # (typo, word) -> times a finished word came out that way, fixed or not
for key, n in data['whole'].items():
    t, w, _ = key.split(' ')
    seen_typed[t, w] = seen_typed.get((t, w), 0) + n
ABC = "abcdefghijklmnopqrstuvwxyz'"


def slips(w):
    """Every single slip on the way to typing w -> its measured chance per typing of w."""
    out = {}
    def add(t, kind, meant, typed, of):
        n = slip_count.get((kind, meant, typed))
        if n and t != w:
            out[t] = out.get(t, 0) + n / of[meant]
    for i, c in enumerate(w):
        short = w[:i] + w[i + 1:]
        if c in w[i - 1:i] + w[i + 1:i + 2]:
            n = slip_count.get(('undouble', c, ''))
            if n:
                out[short] = n / pairs[c + c]
        else:
            add(short, 'drop', c, '', letters)
        add(w[:i] + c + w[i:], 'double', c, c, letters)
        ab = w[i:i + 2]
        if len(ab) == 2 and ab[0] != ab[1]:
            add(w[:i] + ab[::-1] + w[i + 2:], 'swap', ab, ab[::-1], pairs)
        for n in ABC:
            add(w[:i] + n + w[i + 1:], 'wrong', c, n, letters)
            add(w[:i] + n + w[i:], 'extra', c, n, letters)
    for n in ABC:
        add(w + n, 'extra', w[-1], n, letters)
    return out


model = {w: slips(w) for w in words}
# Not every slip survives to the end of the word. Fit that share to the finished words people typed.
known = [w for w in words if w in typed_words]
FINISHED = (sum(seen_typed.get((t, w), 0) for w in known for t in model[w])
            / sum(typed_words[w] * sum(model[w].values()) for w in known))


def rate(t, w):
    """Chance that typing w comes out as t: its own record, leaning on the general rates when that is thin."""
    if w not in model:
        model[w] = slips(w)
    general = FINISHED * model[w].get(t, 0)
    n = typed_words.get(w)
    return (seen_typed.get((t, w), 0) + PRIOR * general) / (n + PRIOR) if n else general


misspelt = {}  # codespell: typo -> the one word it can mean
for line in open(os.path.dirname(codespell_lib.__file__) + '/data/dictionary.txt'):
    typo, fix = line.strip().split('->')
    if ',' not in fix:
        misspelt[typo] = fix

cand = {}  # typo -> {word: how often it is typed by mistake}
for w in words:
    for t in model[w]:
        cand.setdefault(t, {})[w] = freq(w) * rate(t, w)
for (t, w), n in seen_typed.items():  # what people really typed, two slips or a habit included
    if n >= 3 and w in model:
        cand.setdefault(t, {})[w] = freq(w) * rate(t, w)
for t, w in misspelt.items():
    if re.fullmatch('[a-z]{3,}', t) and w in english:
        cand.setdefault(t, {}).setdefault(w, 0)

header = [l for l in LIST.read_text().split('\n') if l.startswith('#')]
old = [tuple(x.strip() for x in l.split('->')) for l in (LIST.parents[5] / 'tools/hand_picked.txt').read_text().split('\n')
       if '->' in l and not l.startswith('#')]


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
    score = sum(freq(w) * rate(w.replace(target, core), w) for w in hits)
    if core not in english or core == target.replace("'", ''):  # "cant" in print is mostly a missing apostrophe
        score += (MISSPELLING if core in misspelt else PUBLISHED) * freq(core)
    ranked.append(entry(typo, fix, score))

fragments = [t.replace(':', ' ') for t, _ in old]
new = []
for t, meant in cand.items():
    often = max(seen_typed.get((t, w), 0) for w in meant) >= 5
    if t in NEVER or (t in names and t not in english) or len(t) < 3 or (len(t) < 4 and t not in misspelt and not often):
        continue
    best = sorted(meant, key=meant.get, reverse=True)
    w = misspelt.get(t) if misspelt.get(t) in english else best[0]
    if on_purpose(f':{t}:', w):
        continue
    seen = freq(t)
    if t not in misspelt and seen_typed.get((t, w), 0) < 3:  # only mistakes somebody really made
        continue
    if "'" in t and "'" not in w and seen_typed.get((t, w), 0) < 10:
        continue
    # A string people publish is usually a name or abbreviation, unless many typists really slipped into it.
    if t not in misspelt and t not in english and seen > 2e-7 and seen_typed.get((t, w), 0) < 20:
        continue
    if t.endswith("'s"):  # possessives are typed on purpose
        continue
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
LIST.write_text('\n'.join(header) + '\n' + ''.join(f'{t:<20} -> {f}\n' for _, t, f in ranked))
print(len(old), 'kept,', len(ranked) - len(old), 'added')
