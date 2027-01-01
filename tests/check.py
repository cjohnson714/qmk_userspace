#!/usr/bin/env python3
"""Checks that need no keyboard and no QMK. Run: python3 tests/check.py   (needs gcc)"""
import pathlib, re, sys, subprocess, tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
K = ROOT / 'keyboards/lily58/rev1/keymaps/cjohnson714'
sys.path[:0] = [str(ROOT / 'tools'), str(K / 'art')]
import outlines, pack_autocorrect, squeeze

# The RP2040 list fixes these two words typed as one by dropping the second: "thisis" becomes "this". The Pro Micro
# leaves them alone.
LOSES_A_WORD = {'liketo', 'thisis', 'forit', 'dealin', 'wasit', 'buthe'}


def dictionaries():
    promicro = pack_autocorrect.read_list()
    rp2040 = pack_autocorrect.read_list(K / 'autocorrect_dictionary_rp2040.txt')
    built = sorted(re.findall(r'^//\s+(\S+)\s*->\s*(.*?)\s*$', (K / 'autocorrect_data_rp2040.h').read_text(), re.M))
    assert sorted(rp2040) == built, 'autocorrect_dictionary_rp2040.txt changed: regenerate autocorrect_data_rp2040.h'
    packed = pack_autocorrect.unpack(pack_autocorrect.PACKED.read_text())
    assert sorted(promicro) == sorted(packed), 'autocorrect_dictionary.txt changed: run tools/pack_autocorrect.py'
    top = [(t, w) for t, w in rp2040 if re.fullmatch(r"[a-zI' ]+", w) and t.strip(':') not in LOSES_A_WORD]
    assert promicro == top[:len(promicro)], 'the Pro Micro list must be the top of the RP2040 list, in the same order'
    tool = (ROOT / 'tools/make_dictionary.py').read_text()
    on_purpose = set(re.search(r'ON_PURPOSE = set\("""(.*?)"""', tool, re.S)[1].split())
    back = sorted(on_purpose & {t.strip(':') for t, _ in rp2040})
    assert not back, f'words people type on purpose are being autocorrected: {back}'


def decodes():
    """Looks up every typo in the RP2040's packed bytes the way QMK does, so bad or stale data can't pass."""
    txt = 'autocorrect_dictionary_rp2040.txt'
    data = squeeze.unpack((K / 'autocorrect_data_rp2040.h').read_text())
    for typo, fix in re.findall(r'^([^#\s]\S*)\s*->\s*(.*?)\s*$', (K / txt).read_text(), re.M):
        typed = typo.replace(':', ' ')
        keys = [44 if c == ' ' else 52 if c == "'" else ord(c) - 93 for c in typed]
        at = 0
        while keys and not data[at] & 0x80:
            key = keys.pop()
            if data[at] & 0x40:  # fork: find this key's link
                code = data[at] & 63
                while code and code != key:
                    at += 3
                    code = data[at]
                assert code, f'{txt}: the data does not know {typo}'
                at = data[at + 1] | data[at + 2] << 8
            else:  # chain of keys, then straight on
                assert data[at] == key, f'{txt}: the data does not know {typo}'
                at += 1 if data[at + 1] else 2
        assert data[at] & 0x80, f'{txt}: {typo} never fires'
        # the last key is still unsent when the fix is typed, unless it is the space, which follows it
        screen = typed[:-1]
        back = data[at] & 63
        out = screen[:len(screen) - back] + data[at + 1:data.index(0, at + 1)].decode() + ' ' * (typed[-1] == ' ')
        assert out.strip() == fix, f'{txt}: {typo} types {out.strip()!r}, not {fix!r}'


def autocorrects():
    """Types every typo on the Pro Micro's list through its real tiny_autocorrect.c on this PC (tiny.S needs the chip)."""
    U = ROOT / 'users/cjohnson714'
    words = '\n'.join(f'{pack_autocorrect.drawer(t)} {t.strip(":")} {w}' for t, w in pack_autocorrect.read_list())
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run(['gcc', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=undefined', '-w',
                        f'-I{U}', f'{ROOT}/tests/test_autocorrect.c', '-o', f'{tmp}/autocorrect'], check=True)
        subprocess.run([f'{tmp}/autocorrect'], input=words, text=True, check=True)


def letters():
    """The Pro Micro's outlines draw the same letters, dot for dot, as the RP2040's font."""
    art = outlines.ART.read_text()
    assert outlines.unpack(outlines.PACKED.read_text()) == outlines.letters('BIG', art) + outlines.letters('SMALL', art), \
        'oled_art.h changed: run art/outlines.py'


def screens():
    """Runs the real keymap.c on this PC, with sanitizers, and checks when the left screen is lit."""
    with tempfile.TemporaryDirectory() as tmp:
        tmp = pathlib.Path(tmp)
        subprocess.run(['gcc', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=undefined', '-w',
                        '-DQMK_KEYBOARD_H="sim_qmk.h"', f'-I{K}/art/sim', f'-I{K}', f'{K}/art/sim/sim.c',
                        '-o', f'{tmp}/sim'], check=True)
        script = (f'out {tmp}\nside left\ndefault 0\nac 1\nsc 1\nsocd 1\n'
                  'type 10 100\nsnap start\ntype 400 200\nsnap long_typing\n'
                  'run 40000\ntype 8 100\nsnap after_pause\n'
                  'run 320000\nsnap off\ntype 8 100\nsnap back\n')
        subprocess.run([f'{tmp}/sim'], input=script, text=True, check=True)
        got = {n: (int(b), int(off)) for n, b, off in map(str.split, (tmp / 'manifest.txt').read_text().splitlines())}
    want = {'start': (128, 0), 'long_typing': (0, 0), 'after_pause': (128, 0), 'off': (0, 1), 'back': (128, 0)}
    assert got == want, f'left screen (brightness, off): got {got}, want {want}'


def keys():
    """Runs the real key handling on this PC: capitals in corrections, unlocking a layer, Alt-Tab."""
    source = (K.parents[4] / 'users/cjohnson714/manna-harbour_miryoku.c').read_text()
    with tempfile.TemporaryDirectory() as tmp:
        start, end = source.index('static bool alt_tab_held'), source.index('// Flow Tap:')
        pathlib.Path(tmp, 'keys_under_test.h').write_text(source[start:end])
        subprocess.run(['gcc', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=undefined', '-w',
                        f'-I{tmp}', f'-I{K.parents[4]}/users/cjohnson714', f'{K.parents[4]}/tests/test_keys.c',
                        '-o', f'{tmp}/keys'], check=True)
        subprocess.run([f'{tmp}/keys'], check=True)


if __name__ == '__main__':
    dictionaries()
    decodes()
    autocorrects()
    letters()
    screens()
    keys()
    print('OK')
