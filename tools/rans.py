"""The coder behind the Pro Micro's packed data. users/cjohnson714/tiny.S has the other half: `sym`.

Range asymmetric numeral system (Jarek Duda, 2009), cut to fit: a 16-bit state, tables that share out 256 values
among the symbols by how common they are, and one bit read at a time. A likely symbol costs a fraction of a bit."""
import math


def table(count):
    """{symbol: how often} -> what share of 256 each symbol 0, 1, 2... gets; at least 1 if it is used at all."""
    total = sum(count.values())
    f = {s: max(1, round(c * 256 / total)) for s, c in sorted(count.items())}
    while sum(f.values()) != 256:
        d = 1 if sum(f.values()) < 256 else -1
        s = min((s for s in f if f[s] + d >= 1), key=lambda s: -count[s] * math.log2((f[s] + d) / f[s]))
        f[s] += d
    return [f.get(s, 0) for s in range(max(f) + 1)]


def encode(symbols, after=b'\0'):
    """[(table, symbol), ...] -> bytes, for a place in flash where `after` comes next. The coder may start from any
    state, and the last bits it writes depend on which, so pick one whose last bits are already there."""
    ahead = ''.join(f'{b:08b}' for b in after[:3])

    def bits(seed, symbols):
        x, out = 0x8000 | seed, []
        for f, s in reversed(symbols):
            k = 0
            while x >> k >= 256 * f[s]:
                k += 1
            if k:
                out.append(f'{x & (1 << k) - 1:0{k}b}')
            x >>= k
            x = (x // f[s] << 8) + x % f[s] + sum(f[:s])
        return f'{x & 0x7FFF:015b}' + ''.join(reversed(out))

    def spare(t, step=1):  # how many of the last bits `after` already holds
        return next((n for n in range(min(len(t), len(ahead)), -1, -1) if (len(t) - n) % step == 0 and t.endswith(ahead[:n])), -1)

    tail = symbols[-10:]
    seeds = sorted(range(0, 0x8000, 8 if len(symbols) > 10 else 1), key=lambda s: -spare(bits(s, tail)))[:80]

    def cut(seed):
        t = bits(seed, symbols)
        n = spare(t, 8)
        return t[:len(t) - n] if n >= 0 else t.ljust(-(-len(t) // 8) * 8, '0')

    t = min((cut(s) for s in seeds), key=len)
    return bytes(int(t[i:i + 8], 2) for i in range(0, len(t), 8))


class Decoder:
    """What tiny.S does, step for step."""

    def __init__(self, data, at=0):
        self.data, self.bit, self.x = data, at * 8, 1
        self.fill()

    def fill(self):
        while self.x < 0x8000:
            self.x = self.x << 1 | self.data[self.bit >> 3] >> 7 - (self.bit & 7) & 1
            self.bit += 1

    def symbol(self, f):
        r, s = self.x & 255, 0
        while r >= f[s]:
            r -= f[s]
            s += 1
        self.x = f[s] * (self.x >> 8) + r
        self.fill()
        return s


def macro(name, values, op='.byte'):
    """An assembler macro holding the values: tiny.S decides where they go."""
    rows = [values[i:i + 20] for i in range(0, len(values), 20)]
    return f'.macro {name}\n' + ''.join(f'        {op} {", ".join(map(str, r))}\n' for r in rows) + '.endm\n'


def macros(text):
    """The reverse: {name: [value, ...]}"""
    out, name = {}, None
    for line in text.splitlines():
        word, _, rest = line.strip().partition(' ')
        if word == '.macro':
            name = out[rest] = []
        elif word in ('.byte', '.word') and name is not None:
            name.extend(int(v.replace('DATA + ', '')) for v in rest.split(','))
    return out
