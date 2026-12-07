# Writes ../oled_art.h: all type and cheat sheets for both screens.                     python export.py
# Hero type: Inter Display SemiBold (SIL OFL, rsms.me/inter) with its single-story a (cv11) and simplified
# u (cv06), rasterised 1-bit at the biggest size that fits, spaced and kerned by the font itself.
# Cheat-sheet symbols: QMK's own 5x7 font (drivers/oled/glcdfont.c), drawn for exactly these panels.
# Words on cheat sheets and labels: a hand-drawn 3x5 caps set.
# Needs Pillow (with raqm, for the Inter features) and numpy; INTER and QMK_HOME override the paths below.
import os, re, numpy as np
from PIL import Image, ImageDraw, ImageFont

INTER = os.environ.get('INTER', '/usr/share/fonts/opentype/inter/InterDisplay-SemiBold.otf')
GLCD = os.path.join(os.environ.get('QMK_HOME', os.path.expanduser('~/qmk_firmware')), 'drivers/oled/glcdfont.c')
FEATURES = ['cv11', 'cv06']  # single-story a, simplified u
WORDS = ['Qwerty', 'Game', 'Button', 'Navigate', 'Window', 'Number', 'Symbol', 'Function', 'WoW']  # layer order

# Cheat sheets: the keys under the hand that isn't holding the layer, 5 columns x 3 rows in key order.
# Labels that micro caps can set (2+ of A-Z 0-9 < >) are set in micro caps; others in the 5x7 font.
# '' leaves a key blank; ← ↓ ↑ → are arrows.
GRIDS = {
    'Navigate': ['REDO', 'PASTE', 'COPY', 'CUT', 'UNDO', '←', '↓', '↑', '→', 'CAPS', 'HOME', 'PGDN', 'PGUP', 'END', 'INS'],
    'Window':   ['VIEW', 'DESK<', 'DESK>', 'SNIP', 'CLIP', '←', '↓', '↑', '→', 'DESK', 'APP>', 'APP<', 'LOCK', 'TASKS', 'EMAIL'],
    'Number':   ['[', '7', '8', '9', ']', ';', '4', '5', '6', '=', '`', '1', '2', '3', '\\'],
    'Symbol':   ['{', '&', '*', '(', '}', ':', '$', '%', '^', '+', '~', '!', '@', '#', '|'],
    'Function': ['F12', 'F7', 'F8', 'F9', 'PRSC', 'F11', 'F4', 'F5', 'F6', 'SCRL', 'F10', 'F1', 'F2', 'F3', 'PAUS'],
}
ARROWS = {'←': (1, 0x1B), '↓': (2, 0x19), '↑': (3, 0x18), '→': (4, 0x1A)}  # code in GRIDS, glyph in glcdfont

def text(font, s, x, top, h):  # 1-bit raster of s, pen at x, the row `top` of the font at row 0
    im = Image.new('1', (128, h)); d = ImageDraw.Draw(im); d.fontmode = '1'
    d.text((x, -top), s, font=font, fill=1, features=FEATURES); return np.array(im)
def length(font, s): return font.getlength(s, features=FEATURES)

def fit():  # biggest size: caps <= 16 px (two byte-rows), descenders inside 22 rows, every name <= 104 px
    for size in range(34, 12, -1):
        f = ImageFont.truetype(INTER, size); top = f.getbbox('H')[1]
        if f.getbbox('Hgy')[3] - top <= 22 and f.getbbox('H')[3] - top <= 16 and max(length(f, w) for w in WORDS) <= 104: return f, top
HERO, TOP = fit()

def cut(a, pages):  # a raster as columns of `pages` bytes each (LSB on top), trimmed to its ink
    cols = np.nonzero(a.any(0))[0]; x0, x1 = cols[0], cols[-1] + 1
    return x0, x1, [int(sum(int(a[p * 8 + r, x]) << r for r in range(8))) for x in range(x0, x1) for p in range(pages)]

hchars = sorted(set(''.join(WORDS) + '0123456789'))
hbits, htab = [], []
for c in hchars:  # glyphs with nothing below row 15 (no descender) store two byte-rows, not three
    a = text(HERO, c, 8, TOP, 24); pages = 3 if a[16:].any() else 2
    x0, x1, b = cut(a, pages); htab.append((len(hbits), x1 - x0, (x0 - 8) * 4 + pages - 2, round(length(HERO, c)))); hbits += b
pairs = [(hchars.index(c), round(length(HERO, w[:i]))) for w in WORDS for i, c in enumerate(w)]

MICRO = dict(l.split(' ', 1) for l in '''A .#. #.# ### #.# #.#
B ##. #.# ##. #.# ##.
C .## #.. #.. #.. .##
D ##. #.# #.# #.# ##.
E ### #.. ##. #.. ###
F ### #.. ##. #.. #..
G .## #.. #.# #.# .##
H #.# #.# ### #.# #.#
I ### .#. .#. .#. ###
J ..# ..# ..# #.# .#.
K #.# #.# ##. #.# #.#
L #.. #.. #.. #.. ###
M #.# ### ### #.# #.#
N ##. #.# #.# #.# #.#
O .#. #.# #.# #.# .#.
P ##. #.# ##. #.. #..
Q .#. #.# #.# ##. .##
R ##. #.# ##. #.# #.#
S .## #.. .#. ..# ##.
T ### .#. .#. .#. .#.
U #.# #.# #.# #.# ###
V #.# #.# #.# .#. .#.
W #.# #.# ### ### #.#
X #.# #.# .#. #.# #.#
Y #.# #.# .#. .#. .#.
Z ### ..# .#. #.. ###
0 ### #.# #.# #.# ###
1 .#. ##. .#. .#. ###
2 ##. ..# .#. #.. ###
3 ##. ..# .#. ..# ##.
4 #.# #.# ### ..# ..#
5 ### #.. ##. ..# ##.
6 .## #.. ### #.# ###
7 ### ..# .#. .#. .#.
8 ### #.# ### #.# ###
9 ### #.# ### ..# ##.
< ..# .#. #.. .#. ..#
> #.. .#. ..# .#. #..'''.split('\n'))
mchars = ''.join(MICRO)
micro = [sum(1 << r for r, row in enumerate(MICRO[c].split()) if row[x] == '#') for c in mchars for x in range(3)]
def is_word(s): return len(s) > 1 and set(s) <= set(mchars)  # the same rule as label() in keymap.c

# 5x7 glyphs from glcdfont.c: 6 bytes a character, LSB on top
src = open(GLCD).read(); i = src.index('{', src.index('font[]'))
body = re.sub(r'/\*.*?\*/', '', re.sub(r'//.*', '', src[i + 1:src.index('};', i)]), flags=re.S)
GL = [int(v, 16) for v in re.findall(r'0x[0-9A-Fa-f]{2}', body)]
labels = [l for g in GRIDS.values() for l in g]
schars = sorted(set(''.join(l for l in labels if l and not is_word(l) and l not in ARROWS)))
sbits, stab = [], []
for code in [ord(c) for c in schars] + [g for _, g in ARROWS.values()]:
    cols = [GL[code * 6 + k] for k in range(6)]  # 5x7: one byte a column
    while cols and not cols[-1]: cols.pop()
    while cols and not cols[0]: cols.pop(0)
    stab.append((len(sbits), len(cols))); sbits += cols
schars_c = ''.join(schars) + ''.join(chr(c) for c, _ in ARROWS.values())

def cstr(s): return '"' + ''.join(c if c.isalnum() or c in ' ;:()<>^_[]{}&*$%+~!@#|=`' else f'\\{ord(c):03o}' for c in s).replace('"', '\\"') + '"'
def arr(name, ctype, vals, per=16):
    body = ',\n'.join('  ' + ', '.join(str(v) for v in vals[i:i + per]) for i in range(0, len(vals), per))
    return f'static const {ctype} {name}[] PROGMEM = {{\n{body}\n}};\n'

grid_of = [list(GRIDS).index(w) if w in GRIDS else 255 for w in WORDS]
gtext = '\t'.join(chr(ARROWS[l][0]) if l in ARROWS else l for g in GRIDS.values() for l in g)
out = ['// Generated by art/export.py. Do not edit; edit export.py and run it.\n#pragma once\n',
       f'static const char HERO_CHARS[] PROGMEM = {cstr("".join(hchars))};',
       '// Inter glyphs: first byte, ink width, left bearing * 4 + (byte-rows - 2), advance. Columns are 2 or 3 bytes, LSB on top.',
       'static const struct { uint16_t at; uint8_t w; int8_t lsb; uint8_t adv; } HERO[] PROGMEM = {' + ', '.join(f'{{{a}, {w}, {l}, {v}}}' for a, w, l, v in htab) + '};',
       arr('HERO_BITS', 'uint8_t', hbits),
       '// layer names in layer order: (glyph, pen x) per letter; WORD_AT[l] is where name l starts; WORD_W its width',
       arr('WORD_PAIRS', 'uint8_t', [v for p in pairs for v in p]),
       arr('WORD_AT', 'uint8_t', [sum(len(w) for w in WORDS[:i]) for i in range(len(WORDS) + 1)]),
       arr('WORD_W', 'uint8_t', [round(length(HERO, w)) for w in WORDS]),
       '// 5x7 glyphs for the cheat sheets: first column and width; one byte a column',
       f'static const char SMALL_CHARS[] PROGMEM = {cstr(schars_c)};',
       'static const struct { uint8_t at, w; } SMALL[] PROGMEM = {' + ', '.join(f'{{{a}, {w}}}' for a, w in stab) + '};',
       arr('SMALL_BITS', 'uint8_t', sbits),
       '#define SMALL_H 7  // rows a 5x7 glyph or a cheat-sheet row takes',
       '// cheat sheets: 15 labels each, tab-separated, in key order; GRID_OF[layer] is its sheet or 255',
       f'static const char GRIDS[] PROGMEM = {cstr(gtext)};',
       arr('GRID_OF', 'uint8_t', grid_of),
       '// micro caps, 3 columns of 5 rows each',
       f'static const char MICRO_CHARS[] PROGMEM = {cstr(mchars)};',
       arr('MICRO', 'uint8_t', micro)]
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'oled_art.h'), 'w').write('\n'.join(out))
print(f'Inter {HERO.size}px {len(hchars)} glyphs {len(hbits)}B; 5x7 {len(stab)} glyphs {len(sbits)}B; grids {len(gtext)}B; micro {len(micro)}B')
