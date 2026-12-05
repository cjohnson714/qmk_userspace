# OLED art for the Lily58 (two 128x32 screens). `python oled.py` renders mockup PNGs;
# `python export.py` writes ../oled_art.h and ../soft_font.c. Needs numpy and Pillow.
# Everything drawn here is what the firmware will draw: sprites are exported as bytes later.
import os, re, math, numpy as np
from PIL import Image, ImageDraw, ImageFilter

W, H = 128, 32
src = open(os.path.join(os.environ.get('QMK_HOME', os.path.expanduser('~/qmk_firmware')), 'keyboards/lily58/lib/glcdfont_lily.c')).read()
FONT = [int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]{2})', src.split('{', 1)[1])]

def fb(): return np.zeros((H, W), bool)

def text1x(s):
    cols = []
    for ch in s:
        cols += FONT[ord(ch) * 6: ord(ch) * 6 + 6]
    a = np.zeros((8, len(cols)), bool)
    for x, c in enumerate(cols):
        for y in range(8): a[y, x] = (c >> y) & 1
    return a[:, :-1] if len(cols) else a  # drop trailing spacing column

def scale2x(a):
    h, w = a.shape; p = np.pad(a, 1); o = np.zeros((h * 2, w * 2), bool)
    for y in range(h):
        for x in range(w):
            P = p[y+1, x+1]; A = p[y, x+1]; B = p[y+1, x+2]; C = p[y+1, x]; D = p[y+2, x+1]
            o[2*y, 2*x]     = A if (C == A and C != D and A != B) else P
            o[2*y, 2*x+1]   = B if (A == B and A != C and B != D) else P
            o[2*y+1, 2*x]   = C if (D == C and D != B and C != A) else P
            o[2*y+1, 2*x+1] = D if (B == D and B != A and D != C) else P
    return o

def scale3x(a):
    h, w = a.shape; p = np.pad(a, 1); o = np.zeros((h * 3, w * 3), bool)
    for y in range(h):
        for x in range(w):
            A, B, C = p[y, x], p[y, x+1], p[y, x+2]
            D, E, F = p[y+1, x], p[y+1, x+1], p[y+1, x+2]
            G, Hh, I = p[y+2, x], p[y+2, x+1], p[y+2, x+2]
            e = [E] * 9
            if B != Hh and D != F:
                e[0] = D if D == B else E
                e[1] = B if (D == B and E != C) or (B == F and E != A) else E
                e[2] = F if B == F else E
                e[3] = D if (D == B and E != G) or (D == Hh and E != A) else E
                e[5] = F if (B == F and E != I) or (Hh == F and E != C) else E
                e[6] = D if D == Hh else E
                e[7] = Hh if (D == Hh and E != I) or (Hh == F and E != G) else E
                e[8] = F if Hh == F else E
            o[3*y:3*y+3, 3*x:3*x+3] = np.array(e).reshape(3, 3)
    return o

def blit(f, spr, x, y, mode='or'):
    h, w = spr.shape
    for j in range(h):
        for i in range(w):
            X, Y = x + i, y + j
            if 0 <= X < W and 0 <= Y < H and spr[j, i]:
                f[Y, X] = (not f[Y, X]) if mode == 'xor' else (mode != 'clear')

def art(s):
    rows = [r for r in s.strip('\n').split('\n')]
    return np.array([[c == '#' for c in r] for r in rows], bool)

def shape(size, fn):
    a = np.zeros((size, size), bool)
    for y in range(size):
        for x in range(size): a[y, x] = fn(x + .5, y + .5)
    return a

disk = lambda cx, cy, r: (lambda x, y: (x-cx)**2 + (y-cy)**2 <= r*r)

# ---- sprites -------------------------------------------------------------
HEART = art('''
.##.##.
#######
#######
.#####.
..###..
...#...''')
HEART_O = art('''
.##.##.
#..#..#
#.....#
.#...#.
..#.#..
...#...''')
STAR = art('''
...#...
...#...
..###..
#######
..###..
...#...
...#...''')
STAR_O = art('''
...#...
...#...
..#.#..
##...##
..#.#..
...#...
...#...''')
MOON = art('''
..###..
.##....
##.....
##.....
##.....
.##....
..###..''')
MOON_O = art('''
..###..
.#.....
#......
#......
#......
.#.....
..###..''')
PLANET = art('''
...###...
..#####..
#########
..#####..
...###...''')
PLANET_O = art('''
...###...
..#...#..
#########
..#...#..
...###...''')

SPARK = [art('#'), art('.#.\n###\n.#.'), art('..#..\n..#..\n#####\n..#..\n..#..'),
         art('...#...\n...#...\n..###..\n###.###\n..###..\n...#...\n...#...')]

def crescent(size, r, ox, oy, k=0.8):
    c = size / 2
    return shape(size, lambda x, y: disk(c, c, r)(x, y) and not disk(c + ox, c - oy, r * k)(x, y))

def star5(size, R, r=None):
    r = r or R * .45
    img = Image.new('L', (size * 4, size * 4)); d = ImageDraw.Draw(img)
    c = size * 2; pts = []
    for i in range(10):
        a = -math.pi / 2 + i * math.pi / 5; rr = (R if i % 2 == 0 else r) * 4
        pts.append((c + rr * math.cos(a), c + rr * math.sin(a)))
    d.polygon(pts, fill=255)
    return np.array(img.resize((size, size), Image.BOX).point(lambda v: 255 if v > 100 else 0), bool)

def heart_shape(size, s=1.0):
    def f(x, y):
        X = (x - size / 2) / (size / 2.3) / s; Y = -(y - size / 2 + .5) / (size / 2.3) / s
        return (X*X + Y*Y - 1) ** 3 - X*X * Y**3 <= 0
    return shape(size, f)

def saturn(w, h, tilt=-.32):
    a = np.zeros((h, w), bool); cx, cy = w / 2, h / 2; R = h * .34
    c, sn = math.cos(tilt), math.sin(tilt)
    def ring(X, Y, k):
        rx, ry = X * c + Y * sn, -X * sn + Y * c
        return (rx / (w * .48 * k)) ** 2 + (ry / (h * .16 * k)) ** 2
    for y in range(h):
        for x in range(w):
            X, Y = x + .5 - cx, y + .5 - cy
            rx, ry = X * c + Y * sn, -X * sn + Y * c
            body = X*X + Y*Y <= R * R
            v = ring(X, Y, 1)
            on_ring = .62 <= v <= 1.0
            gap = 1.0 < v <= 1.75 and ry > 0          # dark margin where the ring passes in front
            if on_ring and (ry > 0 or not body): a[y, x] = True
            elif body and not gap: a[y, x] = True
    return a

def outline(a):
    p = np.pad(a, 1)
    inner = p[1:-1, 1:-1] & p[:-2, 1:-1] & p[2:, 1:-1] & p[1:-1, :-2] & p[1:-1, 2:]
    return a & ~inner

ICON = {}
m = crescent(16, 7.2, 3.6, 2.4); blit_ = blit
ICON['Qwerty'] = m.copy(); ICON['Qwerty'][2:5, 11:14] |= SPARK[1]
nav = np.zeros((16, 16), bool)
for i in range(16):
    d = abs(i - 7.5)
    w = max(0, int(2.6 - d * .3)) if d < 8 else 0
nav = shape(16, lambda x, y: abs(x-8)**.5 + abs(y-8)**.5 <= 2.75)
ICON['Nav'] = nav
ICON['Window'] = np.pad(saturn(16, 14), ((1, 1), (0, 0)))
num = shape(16, disk(7, 9, 5.2)); num |= shape(16, disk(13, 3.2, 2))
ICON['Num'] = num
ICON['Sym'] = heart_shape(16)
fun = np.zeros((16, 16), bool); blit(fun, SPARK[3], 0, 0); blit(fun, SPARK[2], 10, 4); blit(fun, SPARK[1], 3, 11); ICON['Fun'] = fun
ICON['Button'] = art('''
................
................
.##..........##.
.####......####.
.#####....#####.
.##.###..###.##.
.##..######..##.
.##...####...##.
.##..######..##.
.##.###..###.##.
.#####.##.#####.
.####..##..####.
.##...##.#...##.
......#...#.....
.....#.....#....
................''')
st = star5(16, 7.6); ICON['Game'] = st
wand = np.zeros((16, 16), bool)
for i in range(9): wand[15 - i, i] = wand[15 - i, i + 1] = True
blit(wand, star5(11, 5.6), 5, 0)
blit(wand, SPARK[1], 0, 3); wand[13, 12] = True
ICON['WoW'] = wand

MOONFACE = {}
def moon_face(eyes_open):
    a = crescent(30, 14.2, 9.5, 3.5, .74)
    o = outline(a)
    o |= outline(outline(a) ^ a) & False
    f = o.copy()
    if eyes_open:
        for p in [(7, 13), (8, 13), (7, 14), (8, 14), (8, 12)]: f[p[1], p[0]] = True
    else:
        for p in [(6, 13), (7, 14), (8, 14), (9, 13)]: f[p[1], p[0]] = True
    for p in [(4, 17), (5, 17), (10, 17), (11, 17)]: f[p[1], p[0]] = True     # blush
    for p in [(7, 18), (8, 19), (9, 18)]: f[p[1], p[0]] = True                 # smile
    return f

# ---- screens ---------------------------------------------------------------
def big_name(f, name, x, y):
    blit(f, scale2x(text1x(name))[:14], x, y)

def pill(f, x, y, label, on, w=None):
    t = text1x(label)[:7]; w = w or t.shape[1] + 7; h = 10
    box = np.zeros((h, w), bool)
    box[0, 1:-1] = box[-1, 1:-1] = box[1:-1, 0] = box[1:-1, -1] = True
    if on: box[1:-1, 1:-1] = True
    blit(f, box, x, y)
    blit(f, t, x + (w - t.shape[1]) // 2, y + 2 if not on else y + 2, 'clear' if on else 'or')

def wave(f, y, phase, x0=0, x1=W):
    for x in range(x0, x1):
        yy = y + round(math.sin((x + phase) / 3.2) * .9)
        if (x + phase) % 2 == 0: f[yy, x] = True

def left(layer, mods=(), ac=True, sc=True, cw=False, game=None, phase=0, twinkle=3):
    f = fb()
    blit(f, ICON[layer], 1, 0)
    big_name(f, layer, 22, 1)
    blit(f, SPARK[twinkle], 123 - SPARK[twinkle].shape[1] // 2, 4 - SPARK[twinkle].shape[0] // 2)
    wave(f, 18, phase)
    gems = [('shift', HEART, HEART_O), ('ctrl', STAR, STAR_O), ('alt', MOON, MOON_O), ('win', PLANET, PLANET_O)]
    x = 1
    for k, on_, off in gems:
        s = on_ if k in mods else off
        blit(f, s, x, 24 + (7 - s.shape[0]) // 2); x += s.shape[1] + 3
    if game:
        pill(f, 62, 22, 'SOCD', game == 'WoW', 31); pill(f, 96, 22, 'ESDF' if game == 'WoW' else 'WASD', True, 31)
    else:
        pill(f, 56, 22, 'AC', ac, 21); pill(f, 80, 22, 'SC', sc, 21); pill(f, 104, 22, 'CW', cw, 23)
    return f

def popup(word, caption, t):
    """t: 0..1 through the 1.5 s banner"""
    f = fb()
    big = scale3x(text1x(word))[:21]
    blit(f, big, (W - big.shape[1]) // 2, 0)
    cap = text1x(caption)
    blit(f, cap, (W - cap.shape[1]) // 2, 24)
    x0 = (W - big.shape[1]) // 2; x1 = x0 + big.shape[1]
    grow = min(3, int(t * 9))
    for i, (x, y) in enumerate([(x0 - 7, 4), (x0 - 12, 14), (x1 + 6, 5), (x1 + 11, 15)]):
        lvl = grow if t < .4 else [3, 2, 1, 2][(i + int(t * 12)) % 4]
        s = SPARK[lvl]; blit(f, s, x - s.shape[1] // 2, y - s.shape[0] // 2)
    blit(f, HEART, 12, 24); blit(f, HEART, W - 19, 24)
    return f

STARS = [(36, 3), (48, 14), (61, 5), (74, 16), (86, 2), (94, 12), (112, 17), (120, 4), (56, 21), (104, 7), (68, 10), (40, 19)]

def right(energy, t, sparks=(), shooting=None, awake=True, zz=False):
    f = fb()
    blit(f, moon_face(awake), 0, 1)
    blit(f, saturn(17, 11), 106, 1) if False else None
    for i, (x, y) in enumerate(STARS):
        lvl = [0, 1, 2, 1, 0, 0][(t + i * 7) % 6] if i % 3 else [0, 1, 0, 0][(t + i) % 4]
        s = SPARK[lvl]; blit(f, s, x - s.shape[1] // 2, y - s.shape[0] // 2)
    sat = saturn(19, 12); blit(f, np.zeros_like(sat), 0, 0)
    f[0:13, 100:121] = False; blit(f, sat, 101, 1)
    for (x, y, lvl) in sparks:
        s = SPARK[lvl]; f[y - 3:y + 4, x - 3:x + 4] = False; blit(f, s, x - s.shape[1] // 2, y - s.shape[0] // 2)
    if shooting is not None:
        hx, hy = shooting
        for k in range(14):
            if k % 2 == 0 or k < 6: f[min(H - 1, hy - k // 3), max(0, hx - k)] = True
        s = SPARK[2]; blit(f, s, hx - 2, hy - 2)
    if zz:
        blit(f, text1x('z'), 25, 1); blit(f, text1x('Z')[:7], 30, -2) if False else blit(f, text1x('z'), 31, -3)
    f[23:32, 36:128] = False
    for i in range(8):
        blit(f, HEART if i < energy else HEART_O, 38 + i * 11, 25)
    return f

def render(f, scale=6, dim=1.0):
    h, w = f.shape
    img = Image.new('RGB', (w * scale, h * scale), (6, 7, 12))
    d = ImageDraw.Draw(img)
    on = tuple(int(c * dim) for c in (232, 238, 255))
    for y in range(h):
        for x in range(w):
            if f[y, x]: d.rectangle([x*scale, y*scale, x*scale + scale - 2, y*scale + scale - 2], fill=on)
    glow = img.filter(ImageFilter.GaussianBlur(scale * .9))
    out = Image.blend(img, glow, .35)
    return Image.composite(img, out, img.convert('L').point(lambda v: 255 if v > 40 else 0))

if __name__ == '__main__':
    shots = {
      'l_base':  left('Qwerty', mods=('shift',), ac=True, sc=True, phase=0, twinkle=3),
      'l_nav':   left('Nav', mods=('ctrl', 'shift'), ac=True, sc=False, cw=True, phase=5, twinkle=2),
      'l_window':left('Window', mods=('win',), phase=9, twinkle=1),
      'l_wow':   left('WoW', mods=('shift',), game='WoW', phase=3, twinkle=3),
      'l_pop1':  popup('AC ON', 'autocorrect', .2),
      'l_pop2':  popup('AC ON', 'autocorrect', .7),
      'l_pop3':  popup('SC OFF', 'sentence case', .7),
      'r_type':  right(6, 3, sparks=[(58, 9, 3), (83, 7, 2), (96, 18, 3), (70, 19, 1)]),
      'r_calm':  right(2, 5, sparks=[(88, 15, 1)]),
      'r_star':  right(4, 1, shooting=(76, 8)),
      'r_sleep': right(0, 2, awake=False, zz=True),
    }
    for k, f in shots.items():
        render(f).save(f'{k}.png')
    render(shots['l_base'], dim=.45).save('l_base_dim.png'); render(shots['r_calm'], dim=.45).save('r_calm_dim.png')
    print('ok')
