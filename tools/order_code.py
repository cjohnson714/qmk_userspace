#!/usr/bin/env python3
"""Puts the Pro Micro's functions in the order that needs the fewest long calls, and writes it into tiny.ld.

    build the Pro Micro firmware, then: python3 tools/order_code.py path/to/qmk_firmware/.build/lily58_rev1_cjohnson714
    build again; a second round finds a little more, since everything has moved closer together

A call within 4 KB takes 2 bytes and any other 4. So: start from the order in the firmware, move a few functions at a
time, keep what helps, and less and less often what doesn't (simulated annealing, in C because it takes a million
tries). Needs avr-objdump and gcc. Nothing depends on the order but the size."""
import pathlib, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

SCRIPT = pathlib.Path(__file__).resolve().parent.parent / 'users/cjohnson714/tiny.ld'
ANNEAL = r'''
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int n, m, size[999], order[999], at[999], best[999], from[9999], off[9999], to[9999], in[9999];
static double cost(void) {
    double c = 0;
    for (int i = 0, p = 0; i < n; i++) at[order[i]] = p, p += size[order[i]];
    for (int i = 0; i < m; i++) {
        int d = abs(at[to[i]] + in[i] - at[from[i]] - off[i] - 2);
        if (d > 4060) c += 2 + (d - 4060) * 1e-5;
    }
    return c;
}
int main(int argc, char **argv) {
    srand(atoi(argv[1]));
    scanf("%d%d", &n, &m);
    for (int i = 0; i < n; i++) scanf("%d", size + i), order[i] = i;
    for (int i = 0; i < m; i++) scanf("%d%d%d%d", from + i, off + i, to + i, in + i);
    double c = cost(), least = 1e9;
    for (int k = 0, tries = atoi(argv[2]); k < tries; k++) {
        int was[999], some[4], rest[999], r = 0, count = 1 + rand() % 4, i = rand() % (n - count), j = rand() % (n - count + 1);
        memcpy(was, order, sizeof was);
        memcpy(some, order + i, count * sizeof(int));
        for (int q = 0; q < n; q++) if (q < i || q >= i + count) rest[r++] = order[q];
        memcpy(order, rest, j * sizeof(int));
        memcpy(order + j, some, count * sizeof(int));
        memcpy(order + j + count, rest + j, (r - j) * sizeof(int));
        double d = cost();
        if (d <= c || exp((c - d) / (6 * pow(0.01, (double)k / tries))) > rand() / (double)RAND_MAX) c = d;
        else memcpy(order, was, sizeof was);
        if (c < least) least = c, memcpy(best, order, sizeof best);
    }
    printf("%f", least);
    for (int i = 0; i < n; i++) printf(" %d", best[i]);
}
'''


def functions(map_text):
    """[(section, address, size, file), ...]"""
    text = map_text[map_text.index('Linker script and memory map'):]
    text = re.sub(r'\n (\S+)\n\s+0x', r'\n \1 0x', text[text.index('\n.text '):text.index('\n.data ')])
    found = re.findall(r'^ (\.text\S*)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) (\S+)', text, re.M)
    return [(s, int(a, 16), int(z, 16), f) for s, a, z, f in found if int(z, 16)]


def main(build):
    parts = functions(pathlib.Path(build + '.map').read_text())
    which = {a + i: n for n, (_, a, z, _) in enumerate(parts) for i in range(z)}
    calls = []
    for line in subprocess.check_output(['avr-objdump', '-d', '--no-show-raw-insn', build + '.elf'], text=True).splitlines():
        if m := re.match(r'\s*([0-9a-f]+):\s+(?:call|jmp|rcall|rjmp)\s.*?0x([0-9a-f]+)\s*(?:<|$)', line):
            a, b = int(m[1], 16), int(m[2], 16)
            if a in which and b in which and which[a] != which[b]:
                calls.append((which[a], a - parts[which[a]][1], which[b], b - parts[which[b]][1]))
    numbers = '\n'.join(' '.join(map(str, row)) for row in [(len(parts), len(calls)), [p[2] for p in parts], *calls])
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run(['gcc', '-O2', '-w', '-x', 'c', '-', '-lm', '-o', tmp + '/anneal'], input=ANNEAL, text=True, check=True)
        run = lambda seed: subprocess.run([tmp + '/anneal', str(seed), '600000'], input=numbers, capture_output=True, text=True, check=True).stdout.split()
        with ThreadPoolExecutor() as pool:
            least, *order = min(pool.map(run, range(8)), key=lambda r: float(r[0]))
    lines = []
    for section, _, _, file in (parts[int(i)] for i in order):
        section = re.sub(r'\.\d+(?=\.|$)', '.*', section)  # GCC numbers its copies of a function afresh each time
        archive = re.search(r'\((\w+\.o)\)$', file)
        lines.append(f"    *{archive[1] if archive and re.search('libgcc|avr-libc', section) else ''}({section})\n")
    text = SCRIPT.read_text()
    text = re.sub(r'(/\* order: start \*/\n).*?(/\* order: end \*/)', lambda m: m[1] + ''.join(lines) + m[2], text, flags=re.S)
    SCRIPT.write_text(text, encoding='utf-8', newline='\n')
    print(f'{len(parts)} functions, {len(calls)} calls between them, about {float(least) // 2:.0f} of them long')


if __name__ == '__main__':
    main(sys.argv[1])
