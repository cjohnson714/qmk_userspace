"""Read a Miryoku custom_config.h and turn each layer into labelled keys for the wallpaper."""
import re, pathlib

PUNCT = {'GRV': '`', 'MINS': '-', 'EQL': '=', 'LBRC': '[', 'RBRC': ']', 'BSLS': '\\', 'SCLN': ';', 'QUOT': "'", 'COMM': ',', 'DOT': '.',
         'SLSH': '/', 'LCBR': '{', 'RCBR': '}', 'AMPR': '&', 'ASTR': '*', 'LPRN': '(', 'RPRN': ')', 'COLN': ':', 'DLR': '$', 'PERC': '%',
         'CIRC': '^', 'PLUS': '+', 'TILD': '~', 'EXLM': '!', 'AT': '@', 'HASH': '#', 'PIPE': '|', 'UNDS': '_'}
NAMED = {'LGUI': 'Win', 'LALT': 'Alt', 'LCTL': 'Ctrl', 'LSFT': 'Shift', 'ALGR': 'AltGr', 'RALT': 'AltGr', 'ESC': 'Esc', 'SPC': 'Space',
         'TAB': 'Tab', 'ENT': 'Enter', 'BSPC': 'Bksp', 'DEL': 'Del', 'APP': 'Menu', 'HOME': 'Home', 'END': 'End', 'PGUP': 'PgUp',
         'PGDN': 'PgDn', 'INS': 'Ins', 'PSCR': 'PrtSc', 'SCRL': 'ScrLk', 'PAUS': 'Pause', 'LEFT': '←', 'DOWN': '↓', 'UP': '↑', 'RGHT': '→'}
MOD_T = {'LGUI_T': 'Win', 'LALT_T': 'Alt', 'LCTL_T': 'Ctrl', 'LSFT_T': 'Shift', 'ALGR_T': 'AltGr'}
LAYER_NAME = {'NAV': 'Nav', 'MOUSE': 'Window', 'NUM': 'Num', 'SYM': 'Sym', 'FUN': 'Fun'}
LAYER_COLOR = {'NAV': 'blue', 'MOUSE': 'teal', 'NUM': 'peach', 'SYM': 'yellow', 'FUN': 'pink'}
# Keys that are not plain letters: label (or (label, small label[, style])).
SPECIAL = {
    'U_NA': 'EMPTY', 'KC_NO': 'EMPTY', 'U_NP': None,
    'SENTENCE_CASE_TOGGLE': ('Sent.', 'Case', 'feat'), 'AC_TOGG': ('Auto', 'correct', 'feat'), 'CW_TOGG': ('Caps', 'Word', 'feat'),
    'SELWORD': ('Select', 'word', 'mauve'), 'SELWBAK': ('Select', 'back', 'mauve'),
    'U_RDO': 'Redo', 'U_PST': 'Paste', 'U_CPY': 'Copy', 'U_CUT': 'Cut', 'U_UND': 'Undo',
    'G(KC_TAB)': 'Tasks', 'C(G(KC_LEFT))': ('Desk', '←'), 'C(G(KC_RGHT))': ('Desk', '→'), 'S(G(KC_S))': 'Snip', 'G(KC_V)': 'Clip',
    'G(KC_LEFT)': ('←', 'snap'), 'G(KC_DOWN)': ('↓', 'min'), 'G(KC_UP)': ('↑', 'max'), 'G(KC_RGHT)': ('→', 'snap'), 'G(KC_D)': ('Show', 'desk'),
    'U_ALT_TAB': ('Alt', 'Tab'), 'U_ALT_STAB': ('Alt', '⇧Tab'), 'G(KC_L)': ('Lock', 'PC'), 'C(S(KC_ESC))': ('Task', 'Mgr'),
    'S(G(KC_LEFT))': ('←', 'monitor'), 'S(G(KC_RGHT))': ('→', 'monitor'), 'G(KC_DOT)': 'Emoji',
    'U_EMAIL': ('Email', 'types', 'teal'), 'U_SOCD': ('SOCD', 'on/off', 'feat'),
    'SELLINE': ('Select', 'line', 'mauve'),
    'C(KC_A)': ('Select', 'all', 'mauve'),       # was the flash key: each half's reset switch flashes it now
    'U_DT_TAP': ('Game', '2× tap', 'dt'), 'U_DT_LOCK': ('Lock', '2× tap', 'dt'), 'U_DT_WOW': ('WoW', '2× tap', 'dt'),
    'U_GAME_FN': ('Base', 'Fun', 'dt'),      # game layers' right outer thumb: double-tap = Base, hold = Fun
}


def strip_comments(text):
    return re.sub(r'//[^\n]*', '', text)

def split_top(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch == '(':  depth += 1
        if ch == ')':  depth -= 1
        if ch == ',' and depth == 0: out.append(cur.strip()); cur = ''
        else: cur += ch
    if cur.strip(): out.append(cur.strip())
    return out

def read_layers(path):
    """-> {'TAP': [tokens...], 'NAV': [...], ...} from the MIRYOKU_LAYER_* macros."""
    lines = strip_comments(pathlib.Path(path).read_text()).split('\n')
    layers, i = {}, 0
    while i < len(lines):
        m = re.match(r'#define\s+MIRYOKU_LAYER_([A-Z]+)\s*\\\s*$', lines[i])
        if m:
            buf = []
            while True:
                i += 1
                buf.append(lines[i].rstrip().rstrip('\\'))
                if not lines[i].rstrip().endswith('\\'): break
            layers[m.group(1)] = split_top(' '.join(buf))
        i += 1
    return layers

def kc(name):
    n = name[3:] if name.startswith('KC_') else name
    if n in PUNCT: return PUNCT[n]
    if n in NAMED: return NAMED[n]
    return n

def label(tok):
    """token -> None (not a key) | 'EMPTY' | (main, small, style)."""
    t = tok.strip()
    if t in SPECIAL:
        v = SPECIAL[t]
        if v is None or v == 'EMPTY': return v
        return (v, '', '') if isinstance(v, str) else (v + ('',))[:3] if len(v) == 2 else v
    m = re.fullmatch(r'(\w+_T)\((KC_\w+)\)', t)
    if m and m.group(1) in MOD_T: return (kc(m.group(2)), MOD_T[m.group(1)], '')
    m = re.fullmatch(r'LT\(U_(\w+),\s*(KC_\w+)\)', t)
    if m: return (kc(m.group(2)), LAYER_NAME[m.group(1)], LAYER_COLOR[m.group(1)])
    if t.startswith('KC_'): return (kc(t), '', '')
    return (t, '', '')                                          # unknown: show the raw name so nothing is silently dropped

def split_layer(tokens):
    """40-token Miryoku layer -> dict of half rows and thumbs (as labels)."""
    L = [label(x) for x in tokens]
    return {'left': [[L[10 * r + c] for c in range(5)] for r in range(3)],
            'right': [[L[10 * r + 5 + c] for c in range(5)] for r in range(3)],
            'lthumbs': L[32:35], 'rthumbs': L[35:38]}

def split_game(tokens):
    L = [label(x) for x in tokens]
    left = [L[0:6], L[12:18], L[24:30], L[36:43]]
    right = [L[6:12], L[18:24], L[30:36], L[43:50]]
    return {'left': left, 'right': right, 'lthumbs': L[50:54], 'rthumbs': L[54:58]}

def holds(base_tokens):
    """Which thumb holds which layer: {'NAV': ('L', 1, 'Space'), ...} from the Base layer's LT() keys."""
    out = {}
    for i, t in enumerate(base_tokens[32:38]):
        m = re.fullmatch(r'LT\(U_(\w+),\s*(KC_\w+)\)', t.strip())
        if m: out[m.group(1)] = ('L' if i < 3 else 'R', i % 3, kc(m.group(2)))
    return out
