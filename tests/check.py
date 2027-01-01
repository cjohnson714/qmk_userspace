#!/usr/bin/env python3
"""Checks that need no keyboard and no QMK. Run: python3 tests/check.py   (needs gcc)"""
import pathlib, re, sys, subprocess, tempfile

K = pathlib.Path(__file__).resolve().parent.parent / 'keyboards/lily58/rev1/keymaps/cjohnson714'


def entries(path, pattern):
    return sorted(re.findall(pattern, path.read_text(), re.M))


def dictionaries():
    lists, ordered = {}, {}
    for board, txt in (('promicro', 'autocorrect_dictionary.txt'), ('rp2040', 'autocorrect_dictionary_rp2040.txt')):
        ordered[board] = re.findall(r'^([^#\s]\S*)\s*->\s*(.*?)\s*$', (K / txt).read_text(), re.M)
        lists[board] = sorted(ordered[board])
        built = entries(K / f'autocorrect_data_{board}.h', r'^//\s+(\S+)\s*->\s*(.*?)\s*$')
        assert lists[board] == built, f'{txt} changed: regenerate autocorrect_data_{board}.h'
    typable = [e for e in ordered['rp2040'] if re.fullmatch(r"[a-zI' ]+", e[1])]
    top = typable[:len(ordered['promicro'])]
    assert ordered['promicro'] == top, 'the Pro Micro list must be the top of the RP2040 list, in the same order'
    tool = (K.parents[4] / 'tools/make_dictionary.py').read_text()
    on_purpose = set(re.search(r'ON_PURPOSE = set\("""(.*?)"""', tool, re.S)[1].split())
    back = sorted(on_purpose & {t.strip(':') for t, _ in lists['rp2040']})
    assert not back, f'words people type on purpose are being autocorrected: {back}'
    longest = max(len(t.strip(':')) for t, _ in lists['promicro'])
    assert longest <= 14, 'cap_history on the Pro Micro holds 16 keys: see manna-harbour_miryoku.c'
    # keymap.c's small Send String can type only these
    bad = [c for _, c in lists['promicro'] if not re.fullmatch(r"[a-zI' ]+", c)]
    assert not bad, f'the Pro Micro cannot type: {bad}'


def decodes():
    """Looks up every typo in the packed bytes the way QMK does, so bad or stale data can't pass."""
    sys.path.insert(0, str(K.parents[4] / 'tools'))
    import squeeze
    for board, txt in (('promicro', 'autocorrect_dictionary.txt'), ('rp2040', 'autocorrect_dictionary_rp2040.txt')):
        data = squeeze.unpack((K / f'autocorrect_data_{board}.h').read_text())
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
    screens()
    keys()
    print('OK')
