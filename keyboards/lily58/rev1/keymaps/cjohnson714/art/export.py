# Writes ../oled_art.h: all type for both screens, and the Pro Micro's packed copy.    python export.py
# One typeface in two sizes: Inter Display SemiBold (SIL OFL, rsms.me/inter) with its single-story a
# (cv11) and simplified u (cv06), rasterised 1-bit, spaced and kerned by the font itself. BIG sets the
# layer names and the speed, at the biggest size that fits; SMALL sets the notes.
# Needs Pillow (with raqm, for the Inter features) and numpy; INTER overrides the path below.
import os, numpy as np
from PIL import Image, ImageDraw, ImageFont

INTER = os.environ.get('INTER', '/usr/share/fonts/opentype/inter/InterDisplay-SemiBold.otf')
FEATURES = ['cv11', 'cv06']  # single-story a, simplified u
WORDS = ['Qwerty', 'Game', 'WoW', 'Navigate', 'Window', 'Number', 'Symbol', 'Function']  # layer order
# Notes for states out of the ordinary; oled_art.h names them NOTE_*. keymap.c picks an AC/SC note by
# adding 0, 1 or 2 to NOTE_AC_OFF or NOTE_AC_ON, so those come in threes, in this order.
NOTES = ['Caps word', 'Caps lock', 'SOCD off', 'AC off', 'SC off', 'AC SC off', 'AC on', 'SC on', 'AC SC on']
for st in ('off', 'on'): assert NOTES[NOTES.index('AC ' + st):][:3] == ['AC ' + st, 'SC ' + st, 'AC SC ' + st], 'AC/SC notes out of order'
SMALL_SIZE = 15  # about half of BIG: a clear second level, still drawn cleanly at 1 bit

def text(font, s, x, top, h):  # 1-bit raster of s, pen at x, the row `top` of the font at row 0
    im = Image.new('1', (128, h)); d = ImageDraw.Draw(im); d.fontmode = '1'
    d.text((x, -top), s, font=font, fill=1, features=FEATURES); return np.array(im)
def length(font, s): return font.getlength(s, features=FEATURES)
def cap_rows(f): return f.getbbox('H')[3] - f.getbbox('H')[1]

# BIG: capitals centred on the 32 rows with descenders still inside them, and every name plus its full
# stop (a locked layer) inside 126 px.
def fit():
    for size in range(34, 12, -1):
        f = ImageFont.truetype(INTER, size); top = f.getbbox('H')[1]
        if (32 - cap_rows(f)) // 2 + f.getbbox('Hgy')[3] - top <= 32 and max(length(f, w + '.') for w in WORDS) <= 126:
            return f, top
BIG, BIG_TOP = fit()
SMALL = ImageFont.truetype(INTER, SMALL_SIZE); SMALL_TOP = SMALL.getbbox('H')[1]

def cut(a, pages):  # a raster as columns of `pages` bytes each (LSB on top), trimmed to its ink
    cols = np.nonzero(a.any(0))[0]; x0, x1 = cols[0], cols[-1] + 1
    return x0, x1, [int(sum(int(a[p * 8 + r, x]) << r for r in range(8))) for x in range(x0, x1) for p in range(pages)]

# Hand fixes, pixel by pixel, where the 1-bit raster lets the typeface down: a stem that steps in or out
# a pixel partway, a bowl that bulges on one side, a diagonal that thins for a row, a round letter that
# isn't. Each is {row: pixels} over the glyph's own ink columns (row 0 is the top of a capital); 'sym'
# mirrors the glyph's right half onto its left, and ('sym', {...}) mirrors, then fixes rows. A fix never
# widens a glyph, so it costs no flash.
FIX = {'BIG': {
    '0': 'sym',
    '3': {5: '.###.......###.'},
    '8': {4: '.###.......###.', 8: '..####...####..', 17: '#####.....#####'},
    'N': {9: '###..####....###', 14: '###.....####.###', 19: '###........#####'},
    'a': {6: '....####..####', 12: '###.......####', 13: '###.......####', 14: '###.......####'},
    'd': {12: '###.......####', 13: '###.......####', 14: '###.......####'},
    'g': {12: '###.......####', 13: '###.......####', 14: '###.......####'},
    'b': {11: '###.......####', 12: '###.......####', 13: '###.......####', 14: '###.......####', 15: '###.......####'},
    'e': {10: '####......####', 11: '###.......####'},
    'n': {10: '###......####', 11: '###......####'},
    'u': {15: '###......####', 16: '###......####'},
    'o': {7: '..##########..'},
    'v': {12: '...###...###...'},
    'y': {9: '.####.....####.'},
    'i': {0: '.##.', 3: '.##.'},
    'W': 'sym', 'w': ('sym', {12: '..###..###..###..###..', 16: '...###.###..###.###...'}),
    '.': {16: '.##.', 19: '.##.'}},
  'SMALL': {
    'A': {0: '....##....', 1: '...####...', 2: '...####...', 3: '..##..##..', 4: '..##..##..', 5: '.##....##.',
          6: '.##....##.', 7: '.########.', 8: '.########.', 9: '##......##', 10: '##......##'},
    'C': {5: '##.......'},
    'O': {0: '..######..', 1: '.########.', 2: '###....###', 3: '##......##', 4: '##......##', 5: '##......##',
          6: '##......##', 7: '##......##', 8: '###....###', 9: '.########.', 10: '..######..'},
    'a': {3: '..###.##'},
    's': {3: '..####.', 4: '.######', 5: '.##..##', 6: '.####..', 7: '...####', 8: '##...##', 9: '.######', 10: '..####.'},
    'w': {3: '##...##...##', 4: '##...##...##', 5: '.##.####.##.', 6: '.##.#..#.##.', 7: '.####..####.', 8: '..###..###..',
          9: '..###..###..', 10: '..###..###..'},
    'f': {1: '.####', 2: '.##..', 5: '.##..', 6: '.##..', 7: '.##..', 8: '.##..', 9: '.##..', 10: '.##..'}}}

def fix(a, size, c):  # a: the glyph's raster; applies FIX for it in place
    f = FIX.get(size, {}).get(c)
    if not f: return
    cols = np.nonzero(a.any(0))[0]; x0, w = cols[0], cols[-1] + 1 - cols[0]
    if f == 'sym' or isinstance(f, tuple):  # mirror the right half onto the left, then any row fixes
        a[:, x0:x0 + w // 2] = a[:, x0 + w - w // 2:x0 + w][:, ::-1]
        if f == 'sym': return
        f = f[1]
    for r, px in f.items():
        assert len(px) == w, f'fix for {c!r} row {r}: {len(px)} pixels, glyph is {w} wide'
        a[r, x0:x0 + w] = [p == '#' for p in px]

def glyphs(f, top, chars, size):  # each glyph keeps only the byte-rows it reaches
    bits, tab = [], []
    for c in chars:
        a = text(f, c, 8, top, 32); fix(a, size, c); pages = max(2, np.nonzero(a.any(1))[0][-1] // 8 + 1)
        x0, x1, b = cut(a, pages); tab.append((len(bits), x1 - x0, (x0 - 8) * 4 + pages - 2, round(length(f, c)))); bits += b
    return tab, bits

def runs(f, chars, strings, shift):  # 1 byte per letter: ((kern_delta + 1) << shift) | glyph
    packed, at = [], []
    for s in strings:
        at.append(len(packed))
        x = 0
        for i, c in enumerate(s):
            if c == ' ': continue
            g = chars.index(c)
            px = round(length(f, s[:i]))
            d = px - x
            assert 0 <= g < (1 << shift), f'glyph {c!r} index {g} does not fit in {shift} bits'
            assert -1 <= d <= (1 << (8 - shift)) - 2, f'kerning delta {d} for {s!r}[{i}] does not fit'
            packed.append(((d + 1) << shift) | g)
            x = px + round(length(f, c))
    at.append(len(packed))
    return packed, at

bchars = list('0123456789') + sorted(set(''.join(WORDS))) + ['.']  # digits first: number() uses 0-9 as glyphs
schars = sorted(set(''.join(NOTES)) - {' '})
btab, bbits = glyphs(BIG, BIG_TOP, bchars, 'BIG')
stab, sbits = glyphs(SMALL, SMALL_TOP, schars, 'SMALL')
wruns, wat = runs(BIG, bchars, WORDS, 6)
nruns, nat = runs(SMALL, schars, NOTES, 5)
wdot = [round(length(BIG, w + '.') - length(BIG, '.')) for w in WORDS]  # the full stop's pen x, kerned

# Glyph columns repeat a lot, so each different column is stored once (grouped by height, 2 to 4
# bytes) and a glyph is just one index per column. keymap.c finds a glyph's first index by adding up
# the widths before it.
def dedup(tables):  # [(tab, bits), ...] -> ([(tab, indices), ...], column pool, where each height starts)
    pool, out = {2: [], 3: [], 4: []}, []
    for tab, bits in tables:
        new, idx = [], []
        for at, w, lp, adv in tab:
            pages = 2 + (lp & 3)
            for i in range(w):
                c = tuple(bits[at + i * pages:at + (i + 1) * pages])
                if c not in pool[pages]: pool[pages].append(c)
                idx.append(pool[pages].index(c))
            new.append((w, lp, adv))
        out.append((new, idx))
    assert all(len(v) <= 256 for v in pool.values()), 'too many different columns for a one-byte index'
    cols, at = [], []
    for pages in (2, 3, 4): at.append(len(cols)); cols += [b for c in pool[pages] for b in c]
    return out, cols, at

((btab, bidx), (stab, sidx)), cols, cols_at = dedup([(btab, bbits), (stab, sbits)])

def arr(name, ctype, vals, per=16):
    body = ',\n'.join('  ' + ', '.join(str(v) for v in vals[i:i + per]) for i in range(0, len(vals), per))
    return f'static const {ctype} {name}[] PROGMEM = {{\n{body}\n}};\n'
def table(name, tab): return f'static const glyph_t {name}[] PROGMEM = {{' + ', '.join(f'{{{w}, {l}, {v}}}' for w, l, v in tab) + '};'

out = ['// Generated by art/export.py. Do not edit; edit export.py and run it.\n#pragma once\n',
       '#ifdef __AVR__  // the Pro Micro has the letters as outlines instead (art/outlines.py): a font is its first letter',
       f'enum {{ BIG = 0, SMALL = {len(btab)} }};\n#define BIG_IDX NULL\n#define SMALL_IDX NULL',
       arr('DIGIT_ADV', 'uint8_t', [v for _, _, v in btab[:10]]) + '#else',
       '// A glyph: ink width, left bearing * 4 + (byte-rows - 2), advance. _IDX holds one index per column into COLS.',
       'typedef struct { uint8_t w; int8_t lsb; uint8_t adv; } glyph_t;\n',
       '// every different column once: 2-byte ones, then 3, then 4 (COLS_AT), LSB on top',
       arr('COLS', 'uint8_t', cols), arr('COLS_AT', 'uint16_t', cols_at),
       f'// BIG: Inter {BIG.size} px. Glyphs 0-9 are the digits; BIG_DOT is the full stop.',
       table('BIG', btab), arr('BIG_IDX', 'uint8_t', bidx),
       '#endif\n',
       f'#define BIG_CAP {cap_rows(BIG)}  // rows of a capital, top to baseline',
       f'#define BIG_DOT {len(bchars) - 1}',
       '// layer names in layer order: 1 byte/letter ((kern+1)<<6)|glyph from WORD_AT[l]; WORD_DOT[l] is the full stop x',
       arr('WORD_RUNS', 'uint8_t', wruns), arr('WORD_AT', 'uint8_t', wat), arr('WORD_DOT', 'uint8_t', wdot),
       '#ifndef __AVR__', f'// SMALL: Inter {SMALL_SIZE} px, for the notes',
       table('SMALL', stab), arr('SMALL_IDX', 'uint8_t', sidx) + '#endif\n',
       f'#define SMALL_CAP {cap_rows(SMALL)}',
       'enum { ' + ', '.join('NOTE_' + n.upper().replace(' ', '_') for n in NOTES) + ' };',
       '// notes in NOTE_* order: 1 byte/letter ((kern+1)<<5)|glyph from NOTE_AT[n]',
       arr('NOTE_RUNS', 'uint8_t', nruns), arr('NOTE_AT', 'uint8_t', nat)]
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'oled_art.h'), 'w').write('\n'.join(out))
print(f'BIG Inter {BIG.size}px {len(bchars)} glyphs {len(bbits)}B, caps {cap_rows(BIG)} rows; SMALL {SMALL_SIZE}px {"".join(schars)} {len(sbits)}B, caps {cap_rows(SMALL)};',
      'names with a full stop:', {w: round(length(BIG, w + '.')) for w in WORDS}, 'notes:', {n: round(length(SMALL, n)) for n in NOTES})
import outlines; outlines.write()
