# Mockups of both screens, drawn by the real keymap.c (compiled for a PC, see sim/), so they
# can't drift from what the keyboard shows.   python mockups.py [outdir]     Needs gcc, numpy, Pillow.
import os, subprocess, sys, tempfile
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__)); KEYMAP = os.path.dirname(HERE); SIM = os.path.join(HERE, 'sim')
W, H = 128, 32

def build(tmp):
    exe = os.path.join(tmp, 'sim')
    subprocess.run(['gcc', '-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=undefined', '-w',
                    '-DQMK_KEYBOARD_H="sim_qmk.h"', '-I' + SIM, '-I' + KEYMAP, os.path.join(SIM, 'sim.c'), '-o', exe], check=True)
    return exe

def run(script, tmp, exe):
    """Runs a scenario; returns [(name, frame as a bool array, brightness, off)] in order."""
    out = tempfile.mkdtemp(dir=tmp)
    subprocess.run([exe], input=f'out {out}\n' + script, text=True, check=True)
    frames = []
    for line in open(os.path.join(out, 'manifest.txt')):
        name, bright, off = line.split()
        raw = np.fromfile(os.path.join(out, name + '.bin'), np.uint8)
        f = np.array([(raw[(y // 8) * W:(y // 8) * W + W] >> (y % 8)) & 1 for y in range(H)], bool)
        frames.append((name, f, int(bright), bool(int(off))))
    return frames

def panel(f, scale=5, level=1.0):  # one screen as it looks lit: square pixels with a hair of gap and glow
    img = Image.new('RGB', (W * scale, H * scale), (6, 7, 9)); d = ImageDraw.Draw(img); c = tuple(int(v * level) for v in (236, 242, 255))
    for y, x in zip(*np.nonzero(f)): d.rectangle([x * scale, y * scale, x * scale + scale - 2, y * scale + scale - 2], fill=c)
    return Image.blend(img, img.filter(ImageFilter.GaussianBlur(scale * .6)), .3).point(lambda v: min(255, int(v * 1.2)))

def pair(l, r, scale=5, level=1.0):  # both screens as they sit on the board, left and right
    a, b = panel(l, scale, level), panel(r, scale, level); gap = 18 * scale
    img = Image.new('RGB', (a.width * 2 + gap + 40, a.height + 40), (20, 20, 24))
    for x, p in ((20, a), (20 + a.width + gap, b)): img.paste(p, (x, 20))
    return img

def stack(imgs, labels):
    from PIL import ImageFont
    fnt = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 18)
    w = max(i.width for i in imgs); out = Image.new('RGB', (w, sum(i.height + 34 for i in imgs) + 10), (20, 20, 24)); d = ImageDraw.Draw(out); y = 10
    for i, lab in zip(imgs, labels): d.text((20, y), lab, font=fnt, fill=(160, 160, 175)); out.paste(i, (0, y + 24)); y += i.height + 34
    return out

def state(layer, ac=1, sc=1, cw=0, caps=0, socd=1, lock=0, typing='type 40 110\n'):
    held = layer > 2  # Qwerty, Game and WoW are base layers; the rest are held
    s = f'default {0 if held else layer}\nhold {layer if held else 0}\ncaps {caps}\nac {ac}\nsc {sc}\ncw {cw}\nsocd {socd}\nlock {lock}\n'
    return f'side left\n{s}run 1500\nsnap L\nside right\n{s}{typing}run 300\nsnap R\n'

if __name__ == '__main__':
    outdir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'mockups'); os.makedirs(outdir, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        exe = build(tmp)
        cases = [('Qwerty, typing as usual: nothing unusual, so only the name and your speed', state(0)),
                 ('Caps Word on', state(0, cw=1)),
                 ('SOCD switched off', state(0, socd=0)),
                 ('Two at once', state(0, caps=1, socd=0)),
                 ('Hold Nav (after a moment)', state(3, typing='')),
                 ('Nav locked: the name ends in a full stop', state(3, lock=3, typing='')),
                 ('Number locked', state(5, lock=5, typing='')),
                 ('Function, Autocorrect just switched off', state(7, ac=0, typing='')),
                 ('Game: AC and SC pause there as usual, so nothing is said', state(1, ac=0, sc=0, typing='type 60 120\n')),
                 ('Game, Autocorrect switched on for chat', state(1, ac=1, sc=0, typing='type 60 120\n')),
                 ('WoW', state(2, ac=0, sc=0, typing='type 20 250\n'))]
        imgs = []
        for lab, sc in cases:
            fr = {n: f for n, f, *_ in run(sc, tmp, exe)}; imgs.append(pair(fr['L'], fr['R']))
        stack(imgs, [c[0] for c in cases]).save(os.path.join(outdir, 'screens.png'))
        def gif(frames, path):
            ims = [panel(f, 4).convert('P', palette=Image.ADAPTIVE, colors=16) for _, f, *_ in frames]
            ims[0].save(path, save_all=True, append_images=ims[1:], duration=40, loop=0, optimize=True)
        gif(run('side left\ndefault 0\nac 1\nsc 1\nsocd 1\nrun 600\nrec a 12 40\nhold 3\nrec b 20 40\nlock 3\nrec c 14 40\nlock 0\nhold 0\nrec d 16 40\nhold 6\nrec e 20 40\nhold 0\nrec f 20 40\n', tmp, exe),
            os.path.join(outdir, 'left.gif'))
        gif(run('side right\ndefault 0\nac 1\nsc 1\nsocd 1\nrun 400\nrec a 10 40\ntype 60 90\nrec b 20 40\ncw 1\nrec c 16 40\ncw 0\nrec d 14 40\nsocd 0\nrec e 16 40\ncaps 1\nrec f 16 40\ncaps 0\nsocd 1\nrec g 18 40\n', tmp, exe),
            os.path.join(outdir, 'right.gif'))
    print('ok', outdir)
