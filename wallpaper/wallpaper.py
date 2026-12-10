"""Lily58 / Miryoku keymap wallpaper, generated from custom_config.h.

    python wallpaper.py [path/to/custom_config.h] [output_dir]

Needs: pip install playwright && playwright install chromium   (or a Chrome at /usr/bin/google-chrome)
Writes lily58-miryoku-wallpaper.png (1920x1080) and 2560x1440, 3840x2160 and 2560x1600 versions.
"""
import pathlib, sys
from html import escape
import keymap as K

HERE = pathlib.Path(__file__).parent
args = sys.argv[1:]
cfg = next((pathlib.Path(a) for a in args if a.endswith('.h')), None)
if cfg is None:
    found = sorted((HERE.parent / 'users').glob('*/custom_config.h'))
    cfg = found[0] if found else None
if cfg is None or not cfg.exists(): sys.exit('custom_config.h not found: pass its path as the first argument')
out_dir = pathlib.Path(next((a for a in args if not a.endswith('.h')), HERE))

L = K.read_layers(cfg)
H = K.holds(L['BASE'])                       # which thumb holds which layer
MODS = {'Win', 'Alt', 'Ctrl', 'Shift', 'AltGr'}
ARROWS = {'←', '↓', '↑', '→'}
LAYERS = ['NAV', 'MOUSE', 'NUM', 'SYM', 'FUN']   # in page order

# ---------------------------------------------------------------- keys
def key(lab, pos=None):
    at = f'grid-column:{pos[0]};grid-row:{pos[1]};' if pos else ''
    if lab is None: return f'<div class="key none" style="{at}"></div>'
    if lab == 'EMPTY': return f'<div class="key empty" style="{at}"></div>'
    t, s, style = lab
    c, color = ['key'], ''
    if len(t) > 1 and t not in ARROWS: c.append('w')
    if not style and not s and t in MODS: c.append('dim')
    if style.startswith('hold:'): c.append('hold'); color = style[5:]
    elif style in ('dt', 'boot', 'feat', 'lock', 'ghost'): c.append(style)
    elif style: c.append('tint'); color = style
    st = at + (f'--c: var(--{color})' if color else '')
    sub = f'<small>{escape(s)}</small>' if s else ''
    return f'<div class="{" ".join(c)}"' + (f' style="{st}"' if st else '') + f'><span>{escape(t)}</span>{sub}</div>'

def is_key(x): return x not in (None, 'EMPTY')
def sig(x): return x if not is_key(x) else (x[0], x[1])

# ---------------------------------------------------------------- what each layer is made of
SPL = {n: K.split_layer(L[n]) for n in LAYERS}
def mod_score(half):   # how much of a half is "mods and switches" (the half you are not using)
    return sum(1 for r in half for x in r if is_key(x) and (x[2] == 'dt' or x[0] in MODS or x[0] in ('Sent.', 'Auto')))
ACT = {n: ('left' if mod_score(s['left']) < mod_score(s['right']) else 'right') for n, s in SPL.items()}
OTHER = {n: ('right' if a == 'left' else 'left') for n, a in ACT.items()}
COMMON = {'left': {}, 'right': {}}           # position -> key shared by every layer that uses that half for mods, or 'VARIES'
for side in ('left', 'right'):
    names = [n for n in SPL if OTHER[n] == side]
    for r in range(3):
        for c in range(5):
            vals = {sig(SPL[n][side][r][c]) for n in names}
            COMMON[side][(r, c)] = SPL[names[0]][side][r][c] if len(vals) == 1 else 'VARIES'

def held_key(layer):
    hand, idx, name = H[layer]
    return hand, idx, (name, 'hold', 'hold:' + K.LAYER_COLOR[layer])

# ---------------------------------------------------------------- panels
# Panel headings match the keyboard's screens; key legends keep the short names (Nav, Num, Sym, Fun).
TITLE = {'NAV': 'Navigate', 'NUM': 'Number', 'SYM': 'Symbol', 'FUN': 'Function'}

def layer_panel(layer, area):
    s, side, other = SPL[layer], ACT[layer], OTHER[layer]
    hand, hidx, held = held_key(layer)
    name = TITLE.get(layer, K.LAYER_NAME[layer])  # headings use the name the keyboard's screen shows
    extras = [(r, c, s[other][r][c]) for (r, c), v in COMMON[other].items() if v == 'VARIES' and is_key(s[other][r][c])]
    thumbs = s['lthumbs'] if side == 'left' else s['rthumbs']
    cells, caps = [], []                                     # (key, col, row); (text, col, row, colspan)
    physical = any(r != 2 for r, _, _ in extras)             # extras outside the bottom row: draw the other hand where it really sits
    if physical:
        hc = hidx + 2 if hand == 'L' else hidx               # column (0-based) the held thumb sits under
        cols = [c for _, c, _ in extras] + [hc]
        lo, n = min(cols), max(cols) - min(cols) + 1
        if other == 'left':
            tpl, gut, a0 = f'repeat({n}, 53px) 22px repeat(5, 53px)', n + 1, n + 2
            reg = lambda c: c - lo + 1
        else:
            tpl, gut, a0 = f'repeat(5, 53px) 22px repeat({n}, 53px)', 6, 1
            reg = lambda c: 7 + c - lo
        for r, c, k in extras: cells.append((k, reg(c), r + 1))
        cells.append((held, reg(hc), 4))
        cap_col, cap_span = reg(lo), n
        caps.append((f'{other} hand', cap_col, 2, cap_span))
        a_thumb0 = a0 + (2 if side == 'left' else 0)
    else:
        order = sorted(extras, key=lambda e: abs(e[1] - (4 if other == 'left' else 0)))   # inner first
        scol = 7 if other == 'right' else 1
        for i, (r, c, k) in enumerate(order[:3]): cells.append((k, scol, 3 - i))
        cells.append((held, scol, 4))
        free = 3 - len(order[:3])
        caps.append((f'{other} {"hand" if order else "thumb"}', scol, max(free, 1) if free else 1, 1))
        if other == 'right': tpl, gut, a0 = 'repeat(5, 58px) 22px 58px', 6, 1
        else:                tpl, gut, a0 = '58px 22px repeat(5, 58px)', 2, 3
        a_thumb0 = a0 + (2 if side == 'left' else 0)
    for r in range(3):
        for c in range(5): cells.append((s[side][r][c], a0 + c, r + 1))
    for i, k in enumerate(thumbs): cells.append((k, a_thumb0 + i, 4))
    grid = f'<div class="gut" style="grid-column:{gut};grid-row:1/5"></div>' + ''.join(key(k, (c, r)) for k, c, r in cells)
    grid += ''.join(f'<div class="cap" style="grid-column:{c}/span {cs};grid-row:{r}">{escape(t)}</div>' for t, c, r, cs in caps)
    color = K.LAYER_COLOR[layer]
    return (f'<section class="panel dense {"wide" if physical else ""}" style="grid-area:{area}; --a: var(--{color})"><h2><span class="nm">{name}</span>'
            f'<em>hold <b class="kc" style="--c: var(--{color})">{held[0]}</b> · {side} hand</em></h2>'
            f'<div class="dgrid" style="grid-template-columns:{tpl}">{grid}</div></section>')

def only_in(side, r, c):
    """A slot that varies: the one layer that puts a real key there, as a ghost key named for it, else empty."""
    used = [(n, SPL[n][side][r][c]) for n in SPL if OTHER[n] == side and is_key(SPL[n][side][r][c])]
    if len(used) != 1: return 'EMPTY'
    n, k = used[0]
    return (k[0], K.LAYER_NAME[n] + ' only', 'ghost')

def shared_panel():
    def half(side):
        return [[only_in(side, r, c) if COMMON[side][(r, c)] == 'VARIES' else COMMON[side][(r, c)] for c in range(5)] for r in range(3)]
    bt = [K.label(t) for t in L['BASE'][32:38]]
    def hand(rows, thumbs, right):
        th = (thumbs + [None, None]) if right else ([None, None] + thumbs)
        return f'<div class="hand">{"".join(key(k) for r in rows for k in r)}{"".join(key(k) for k in th)}</div>'
    return ('<section class="panel shared" style="grid-area:shared; --a: var(--lavender)"><h2><span class="nm">Base</span>'
            '<em>mods, switches and select repeat on every layer</em></h2>'
            f'<div class="hands">{hand(half("left"), bt[:3], False)}{hand(half("right"), bt[3:], True)}</div></section>')

def game_panel():
    g = K.split_game(L['TAP'])
    def side(rows, thumbs, right):
        cells = []
        for r, row in enumerate(rows):
            row = list(row)
            if len(row) < 7: row = (row + [None]) if not right else ([None] + row)
            cells += row
        th = ([None] * 3 + thumbs) if not right else (thumbs + [None] * 3)
        return '<div class="g58">' + ''.join(key(k) for k in cells + th) + '</div>'
    return ('<section class="panel game" style="grid-area:game; --a: var(--green)"><h2><span class="nm">Game · WoW</span><em>same keys · SOCD: Game W/S A/D · '
            f'WoW E/D S/F</em></h2><div class="hands g">{side(g["left"], g["lthumbs"], False)}{side(g["right"], g["rthumbs"], True)}</div></section>')

def title_panel():
    legend = [('hold', 'held thumb', 'hold', 'blue'), ('Nav', 'hold for a layer', 'tint', 'blue'), ('2×', 'base layer or lock', 'dt', ''),
              ('on', 'feature on/off', 'feat', ''), ('', 'does nothing', 'empty', ''),
              ('Symbol.', 'locked, on the screen', 'screen', '')]  # the keyboard's screens end a locked layer's name in a full stop
    items = ''.join(f'<div class="lg"><i class="key mini {c}"{f" style=\"--c: var(--{v})\"" if v else ""}>{escape(t)}</i>{escape(d)}</div>' for t, d, c, v in legend)
    return ('<section class="panel title" style="grid-area:title; --a: var(--lavender)"><h1>Lily58 · Miryoku</h1>'
            f'<p class="tag">tap: the key · hold: its small label</p><div class="legend">{items}</div></section>')

# ---------------------------------------------------------------- the text panels
KEYWORDS = {'Space', 'Tab', 'Bksp', 'Del', "'", 'G', 'H', 'Z', '/', 'B', 'D', 'N', 'E', 'V', 'M', 'Q', 'P'}
THUMB = {'Space': 'blue', 'Bksp': 'peach', 'Del': 'pink', 'Tab': 'teal', 'Enter': 'yellow'}
def chip(t):
    if t == '\n': return '<i class="br"></i>'
    if isinstance(t, tuple): return f'<b class="chip{" mk" if t[1] == "mauve" else ""}" style="--c: var(--{t[1]})">{escape(t[0])}</b>'
    if t in THUMB: return f'<b class="chip" style="--c: var(--{THUMB[t]})">{escape(t)}</b>'
    if t in KEYWORDS or (len(t) == 1 and t.isalnum()): return f'<b class="chip">{escape(t)}</b>'
    return f'<span>{escape(t)}</span>'

TYPING = [('Caps Word', ['Space', '+', ("'", 'mauve'), '· add Shift for Caps Lock']),
          ('Sentence Case', ['Space', '+', ('C', 'mauve'), '· or', 'Bksp', '+', (',', 'mauve')]),
          ('Autocorrect', ['Space', '+', ('X', 'mauve'), '· or', 'Bksp', '+', ('.', 'mauve')]),
          ('Select (L)', ['Space', '+', ('Q', 'mauve'), 'all', ('W', 'mauve'), 'back', ('E', 'mauve'), 'word', ('R', 'mauve'), 'line']),
          ('Select (R)', ['Bksp', '+', ('P', 'mauve'), 'all', ('O', 'mauve'), 'back', ('I', 'mauve'), 'word', ('U', 'mauve'), 'line']),
          ('Delete word', ['hold', 'D', '+', 'Bksp', 'back ·', 'Del', 'forward']),
          ('Alt-Tab', ['hold', 'Tab', '+', 'N', '· tap again to keep cycling'])]
MACROS = [('Left thumbs', ['hold', 'Space', 'or', 'Tab', '+ 2×', ('T', 'green'), 'Game ·', ('G', 'green'), 'Lock ·', ('B', 'green'), 'WoW']),
          ('Right thumbs', ['hold', 'Enter', '/', 'Bksp', '/', 'Del', '+ 2×', ('Y', 'green'), 'Game ·', ('H', 'green'), 'Lock ·', ('N', 'green'), 'WoW']),
          ('Flash', ['press the reset switch on the half you are flashing']),
          ('Email', ['hold', 'Tab', '+', ('/', 'teal'), 'types your email']),
          ('Game exit', ['2× the right outer thumb', ('Base', 'green'), '· or hold it for Function:', '\n',
                         ('M', 'mauve'), 'SOCD', (',', 'mauve'), 'Sent. Case', ('.', 'mauve'), 'Autocorrect']),
          ('Automatic', ['Games pause Autocorrect and Sentence Case, then restore them.', '\n',
                         'SOCD: last key wins (Game W/S A/D · WoW E/D S/F).'])]

def rows_panel(area, name, sub, rows):
    out = ''
    for n, parts in rows:
        two = '\n' in parts
        out += (f'<div class="trow{" two" if two else ""}"><span class="tl">{escape(n)}</span>'
                f'<span class="tr{" wrap" if two else ""}">{"".join(chip(t) for t in parts)}</span></div>')
    return (f'<section class="panel {area}" style="grid-area:{area}; --a: var(--mauve)"><h2><span class="nm">{name}</span><em>{sub}</em></h2>{out}</section>')

CSS = (HERE / 'wallpaper.css').read_text()
html = f'''<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><title>Lily58 · Miryoku</title><style>{CSS}</style></head>
<body><main>
{game_panel()}{shared_panel()}{title_panel()}
{''.join(layer_panel(n, {'MOUSE': 'window'}.get(n, n.lower())) for n in LAYERS)}
{rows_panel('typing', 'Typing', 'tap the key, or hold a layer first', TYPING)}{rows_panel('macros', 'Macros', 'game and utility chords', MACROS)}
</main></body></html>'''
(HERE / 'wallpaper.html').write_text(html)

if __name__ == '__main__':
    from playwright.sync_api import sync_playwright
    with sync_playwright() as p:
        b = p.chromium.launch(executable_path='/usr/bin/google-chrome') if pathlib.Path('/usr/bin/google-chrome').exists() else p.chromium.launch()
        # The composition is laid out at 1920x1080 CSS px and rendered sharp at each size. A taller screen
        # (16:10) gets the extra height as margin, split evenly, so the panels keep their proportions.
        for name, w, h, scale in (('lily58-miryoku-wallpaper.png', 1920, 1080, 1), ('lily58-miryoku-wallpaper-2560x1440.png', 1920, 1080, 4 / 3),
                                  ('lily58-miryoku-wallpaper-3840x2160.png', 1920, 1080, 2), ('lily58-miryoku-wallpaper-2560x1600.png', 1920, 1200, 4 / 3)):
            pg = b.new_page(viewport={'width': w, 'height': h}, device_scale_factor=scale)
            pg.goto((HERE / 'wallpaper.html').as_uri()); pg.wait_for_timeout(300)
            pg.evaluate(f"document.body.style.height = '{h}px'; document.querySelector('main').style.top = '{(h - 1080) // 2}px'")
            pg.screenshot(path=str(out_dir / name)); pg.close()
        b.close()
