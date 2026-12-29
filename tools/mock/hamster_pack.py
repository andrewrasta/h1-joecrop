"""The skating hamster's four poses and its two notes as outlines: core/hamster_data.h. Every line of the drawing is kept
as the shape of its ink, so a pose is filled in one go at any size and turn. hamster_pack.py [FINE]   (sheet pixels a
line may be off by, 0.35)"""
import sys
from pathlib import Path
import numpy as np
from scipy import ndimage as nd
sys.path.insert(0, str(Path(__file__).parent))
import one
from sheet10 import U
from skate import FEET, art
FINE = float(sys.argv[1]) if len(sys.argv) > 1 and __name__ == "__main__" else 0.35
Q = 4                                             # quarters of a sheet pixel
PAPER, BLUSH, INK, EYE = range(4)


def loops(f, lev):
    """The closed lines where f crosses lev (marching squares), what is higher on one and the same side."""
    f = np.pad(np.asarray(f, float), 1) - lev
    f[f == 0] = 1e-9
    on, nxt = f > 0, {}
    H = lambda y, x: (y, x + f[y, x] / (f[y, x] - f[y, x + 1]))
    V = lambda y, x: (y + f[y, x] / (f[y, x] - f[y + 1, x]), x)
    code = on[:-1, :-1] * 1 + on[:-1, 1:] * 2 + on[1:, 1:] * 4 + on[1:, :-1] * 8
    #  the cell's sides: 0 top, 1 right, 2 bottom, 3 left; from where to where, the high side on the right
    T = {1: [(0, 3)], 2: [(1, 0)], 3: [(1, 3)], 4: [(2, 1)], 5: [(0, 3), (2, 1)], 6: [(2, 0)], 7: [(2, 3)], 8: [(3, 2)], 9: [(0, 2)], 10: [(1, 0), (3, 2)], 11: [(1, 2)], 12: [(3, 1)], 13: [(0, 1)], 14: [(3, 0)]}
    key = lambda y, x, s: (("h", y, x), ("v", y, x + 1), ("h", y + 1, x), ("v", y, x))[s]
    for y, x in zip(*np.nonzero((code > 0) & (code < 15))):
        for a, b in T[int(code[y, x])]: nxt[key(y, x, a)] = key(y, x, b)
    out = []
    while nxt:
        k0, k = next(iter(nxt)), None
        k, q = k0, []
        while k in nxt:
            q.append(H(k[1], k[2]) if k[0] == "h" else V(k[1], k[2])); k = nxt.pop(k)
        out.append(np.array(q)[:, ::-1] - 1)
    return out


area = lambda q: 0.5 * np.sum(q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1])


def thin(q, e):
    """Fewest points, none of what is left out further than e (Douglas-Peucker, from the two furthest apart)."""
    def go(a, b):
        if b - a < 2: return []
        p, d = q[a:b + 1], q[b] - q[a]
        n = np.hypot(*d)
        off = np.abs(d[0] * (p[:, 1] - q[a][1]) - d[1] * (p[:, 0] - q[a][0])) / n if n > 1e-6 else np.hypot(*(p - q[a]).T)
        i = int(off.argmax())
        return go(a, a + i) + [a + i] + go(a + i, b) if off[i] > e else []
    i = int(np.hypot(*(q - q[0]).T).argmax())
    j = int(np.hypot(*(q - q[i]).T).argmax())
    q = np.roll(q, -j, 0); i = (i - j) % len(q)
    q = np.vstack([q, q[:1]])
    return q[[0] + go(0, i) + [i] + go(i, len(q) - 1)]


def shape(c, at, eyes=(), least=1.2, cheeks=()):
    """[(kind, points in sheet pixels from at)] of a traced piece."""
    ink, al = np.asarray(c.ink, float) / 255, np.asarray(c.alpha, float) / 255
    put = lambda q: q / U + [(c.x0 / 3 - at[0]) + 0.5 / U, (c.y0 / 3 - at[1]) + 0.5 / U]
    out = [(PAPER, q) for q in loops(al, 0.5) if abs(area(q)) > 60 * U * U]
    for x, y, r in cheeks:                         # a soft oval, wider than it is high
        t = np.arange(12) * 2 * np.pi / 12
        out.append((BLUSH, (np.stack([x + r * np.cos(t), y + r * 0.74 * np.sin(t)], 1) - [c.x0 / 3, c.y0 / 3]) * U))
    out += [(INK, q) for q in loops(nd.gaussian_filter(ink * al, 0.6), 0.5) if abs(area(q)) > least * U * U]
    res = []
    for k, q in out:
        q = put(q)
        if k == INK and any(np.hypot(*(q.mean(0) + at - (x, y))) < r * 0.75 and np.ptp(q[:, 1]) < 3 * r for x, y, r in eyes): k = EYE
        q = np.round(thin(q, FINE * (2 if k == BLUSH else 1)) * Q).astype(int)
        r = [q[0]]
        for b in q[1:]:                          # no step longer than a byte holds
            a = r[-1]; n = int(np.ceil(np.abs(b - a).max() / 127)) or 1
            r += [np.round(a + (b - a) * j / n).astype(int) for j in range(1, n + 1)] if (b != a).any() else []
        if (r[-1] == r[0]).all(): r.pop()
        if len(r) > 2: res.append((k, np.array(r)))
    return sorted(res, key=lambda a: a[0])


EYES = dict(idle=[(200, 314.5, 6.6), (240, 312.5, 6.2)], zoom=[(727, 326, 6.6), (764.5, 328.5, 6.2)], loop=[], coast=[])


CHEEKS = dict(idle=[(190, 325.5, 8), (251, 322.5, 6)], zoom=[(714, 337, 8), (773, 342, 6)], coast=[(805, 795, 8), (861, 789.5, 6.5)], loop=[(235, 795, 7), (292, 793, 8)])


def made():
    A = art()
    s = {n.upper(): shape(A[n].c, FEET[n][0], EYES[n], cheeks=CHEEKS[n]) for n in ("idle", "zoom", "coast", "loop")}
    for n in ("note", "notes"): s[n.upper()] = shape(one.piece(n).c, one.MID[n], least=0.6)
    return s


if __name__ == "__main__":
    S = made()
    t, total = [], 0
    for n, s in S.items():
        b = []
        for k, q in s:
            b += [k, len(q) & 255, len(q) >> 8, *(int(v) & 255 if j % 2 == 0 else int(v) >> 8 & 255 for v in q[0] for j in (0, 1))]
            d = np.diff(q, axis=0)
            assert np.abs(d).max() <= 127
            b += [int(v) & 255 for v in d.ravel()]
        b.append(255)
        total += len(b)
        print(n, "bytes", len(b), "points", sum(len(q) for _, q in s), {k: sum(1 for a, _ in s if a == k) for k in range(4)}, "most at once", max(sum(len(q) for a, q in s if (a >= INK) == (k >= INK) and (a == k or a >= INK)) for k in range(3)))
        t.append(f"static const uint8_t HAM_{n}[{len(b)}] = {{\n" + "".join("    " + ", ".join(map(str, b[i:i + 32])) + ",\n" for i in range(0, len(b), 32)) + "};\n")
    print("total", total)
    Path("core/hamster_data.h").write_text(
        "/* h1 - MOCHI's hamster, made by tools/mock/hamster_pack.py: do not edit. Four poses and two notes as outlines.\n"
        " * Each outline: its kind (HO_*), how many points (16 bits), the first (two of 16 bits, quarters of a unit from\n"
        " * what it stands on), then the steps to the others (signed bytes). 255 ends it. */\n#pragma once\n#include <stdint.h>\n"
        "enum { HO_PAPER, HO_BLUSH, HO_INK, HO_EYE };\n" + "".join(t))
