"""MOCHI's cat, traced from its sheet of eight panels, as outlines: core/cat_data.h. cat_pack.py SHEET.jpeg
A place is in a panel's own pixels; a piece is kept in quarters of them from the bottom of the chin (or where it is said to be)."""
import math
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as nd
sys.path.insert(0, str(Path(__file__).parent))
from hamster_pack import area, loops, thin

SHEET, Q, U, FINE = Image.open(sys.argv[1]).convert("RGB"), 4, 4, 0.32
PAPER, SHADE, INK = range(3)
XS, YS = (0, 338, 674, 1010), (0, 380)


def lum(n):
    x, y = XS[n % 4], YS[n // 4]
    g = SHEET.crop((x, y, x + 334, y + 376)).split()[0]
    v = np.asarray(g.resize((334 * U, 376 * U), Image.BICUBIC), float) / 250
    return nd.gaussian_filter(v, U * 0.22)


def mask(shape, polys):
    m = Image.new("L", shape[::-1])
    for p in polys: ImageDraw.Draw(m).polygon([(x * U, y * U) for x, y in p], fill=1)
    return np.asarray(m, bool)


box = lambda x0, y0, x1, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def piece(n, keep, at, rot=0.0, drop=(), lev=0.5, least=2.0, one=None, dull=()):
    """The ink of panel n inside the polygons keep and not in drop, from `at`, turned back by rot. one: only what is joined to there"""
    v = lum(n); m = mask(v.shape, keep) & ~mask(v.shape, drop); v = np.where(m, v, 0) - 0.2 * mask(v.shape, dull)
    if one:
        lab, _ = nd.label(v > lev); ids = {lab[int(y * U) - 6:int(y * U) + 7, int(x * U) - 6:int(x * U) + 7].max() for x, y in one} - {0}
        v = np.where(nd.binary_dilation(np.isin(lab, list(ids)), iterations=5), v, 0)
    out, c, s = [], math.cos(-rot), math.sin(-rot)
    for q in loops(v, lev):
        if abs(area(q)) < least * U * U: continue
        q = (q + 0.5) / U - at
        out.append((INK, q @ np.array([[c, s], [-s, c]])))
    return out


def oval(kind, x, y, a, b, n=16, r=0.0):
    t = np.arange(n) * 2 * np.pi / n; p = np.stack([a * np.cos(t), b * np.sin(t)], 1); c, s = math.cos(r), math.sin(r)
    return kind, p @ np.array([[c, s], [-s, c]]) + (x, y)


def pack(shapes):
    b, most, pts = [], 0, 0
    for k, q in sorted(shapes, key=lambda a: a[0]):
        q = np.round(thin(np.asarray(q, float), FINE) * Q).astype(int); r = [q[0]]
        for e in q[1:]:
            a = r[-1]; n = int(np.ceil(np.abs(e - a).max() / 127)) or 1
            r += [np.round(a + (e - a) * j / n).astype(int) for j in range(1, n + 1)] if (e != a).any() else []
        if (r[-1] == r[0]).all(): r.pop()
        if len(r) < 3: continue
        r = np.array(r); d = np.diff(r, axis=0); assert np.abs(d).max() <= 127
        b += [k, len(r) & 255, len(r) >> 8, *(int(v) >> h & 255 for v in r[0] for h in (0, 8)), *(int(v) & 255 for v in d.ravel())]
        pts += len(r)
    return b + [255], pts


def sheet():
    A = np.array([167.5, 235.0])                  # panel 4 (the level one): the chin
    p4 = lambda *q: [(x / 4 + 40, y / 4 + 30) for x, y in q]
    chin = p4((51, 645), (75, 707), (112, 754), (170, 793), (218, 815), (280, 836), (280, 1100), (-160, 1100), (-160, 690), (40, 690))
    chin2 = [(335 - x, y) for x, y in chin]
    face = [box(92, 145, 143, 166), box(192, 145, 243, 166), box(72, 172, 113, 200), box(222, 172, 262, 200), box(143, 158, 193, 212)]
    head = piece(3, [box(14, 40, 332, 240)], A, drop=[chin, chin2, *face, box(291, 178, 334, 240)], one=[(205, 87), (200, 95), (66, 60), (167, 75), (223, 95), (243, 80), (80, 85), (57, 180), (278, 180), (200, 108), (232, 122), (52, 172), (285, 172), (52, 190), (285, 190), (237, 105), (255, 110), (75, 78), (224, 95)])
    # what the head covers: all inside its line, closed straight across under the chin, without the whiskers
    im = Image.new("L", (334 * U, 376 * U)); d = ImageDraw.Draw(im)
    for _, q in sorted(head, key=lambda a: -abs(area(a[1]))):
        d.polygon([tuple((e + A) * U) for e in q], fill=1)
    d.line([(109 * U, 233 * U), (226 * U, 233 * U)], fill=1, width=U * 3); d.line([(192 * U, 77 * U), (220 * U, 72 * U)], fill=1, width=U * 3)
    full = nd.binary_opening(nd.binary_fill_holes(np.asarray(im, bool)), iterations=5 * U)
    rim = max(loops(nd.gaussian_filter(full.astype(float), 2), 0.5), key=lambda q: abs(area(q))) / U - A
    rim = rim * (1 - 1.6 / 100)
    cheeks = []
    for x in (93.5, 240.5):
        cheeks += [oval(SHADE, x - A[0], 185.7 - A[1], 18, 12.2)] + [oval(INK, x - A[0] + k * 6.6, 185 - A[1], 5.6, 1.25, 8, -1.08) for k in (-1, 0, 1)]
    P = {"HEAD": [(PAPER, rim)] + head, "CHEEKS": cheeks}
    P["HAPPY"] = piece(3, face[:2], A)
    P["OPEN"] = piece(3, [face[4]], A)
    E = np.array([168.3, 239.5])                  # panel 8, for the starry eyes
    star = piece(7, [box(94, 136, 141, 183), box(195, 136, 242, 183)], E, drop=[[(x + 18.6 * math.cos(k / 4), 190 + 12.9 * math.sin(k / 4)) for k in range(25)] for x in (95, 241.3)], lev=0.44, least=1.1, dull=[box(107.5, 162.5, 130.5, 176.5), box(206, 162.5, 229, 176.5)])
    P["STARS"] = [oval(SHADE, x - E[0], 169.5 - E[1], 9.5, 5.2, 12) for x in (119.6, 217.4)] + star
    turned = lambda mid, a: np.array(mid) + 79.5 * np.array([-math.sin(a), math.cos(a)])
    a = math.atan2(-11.8, 98.0)                   # panel 3
    P["HEARTS"] = piece(2, [box(105, 147, 151, 192.3), box(203, 136, 249, 181)], turned((177, 165), a), a, drop=[[(100, 196), (100, 189.5), (112, 189.5), (124, 192), (135, 194), (135, 200)], [(235, 178), (240, 172), (252, 168), (252, 190), (230, 190)]], lev=0.38, least=1.0)
    a = math.atan2(11.1, 101.5)                   # panel 1
    P["SMILE"] = piece(0, [box(140, 170, 187, 197)], turned((166, 165.1), a), a)
    p1 = lambda *q: [(x / 2.976, y / 2.976 + 130) for x, y in q]
    W = np.array([80.6, 287.0])
    arm = piece(0, [p1((30, 184), (150, 184), (172, 215), (205, 258), (250, 300), (300, 330), (300, 465), (30, 465))], W, one=p1((55, 260), (150, 400), (250, 430), (90, 240), (120, 222), (155, 232), (84, 272), (135, 280)))
    P["WAVE"] = [(PAPER, np.array(p1((62, 215), (85, 195), (125, 185), (165, 196), (300, 330), (300, 440), (238, 466), (150, 390), (85, 320), (52, 270))) - W)] + arm
    for n, k, b in (("HEART", 4, box(286, 126, 316, 156)), ("NOTE", 4, box(22, 92, 50, 134)), ("NOTES", 3, box(12, 212, 50, 257)), ("SPARK", 0, box(300, 160, 321, 182))):
        c = np.mean([b[0], b[2]], 0); P[n] = piece(k, [b], c)
    return P


if __name__ == "__main__":
    P, t, total = sheet(), [], 0
    for n, s in P.items():
        b, pts = pack(s); total += len(b)
        print(n, "bytes", len(b), "points", pts, "outlines", len(s))
        t.append(f"static const uint8_t CAT_{n}[{len(b)}] = {{\n" + "".join("    " + ", ".join(map(str, b[i:i + 32])) + ",\n" for i in range(0, len(b), 32)) + "};\n")
    print("total", total)
    Path("core/cat_data.h").write_text(
        "/* h1 - MOCHI's cat, made by tools/mock/cat_pack.py: do not edit. Pieces of it as outlines, each: its kind (CO_*), how\n"
        " * many points (16 bits), the first (two of 16 bits, quarters of a unit), then the steps to the others (signed bytes).\n"
        " * 255 ends a piece. */\n#pragma once\n#include <stdint.h>\nenum { CO_PAPER, CO_SHADE, CO_INK };\n" + "".join(t))
    if len(sys.argv) > 2:                         # a look at them, each on its own
        im = Image.new("L", (1500, 1100)); d = ImageDraw.Draw(im); c, w = Image.new("L", im.size), 0
        def show(n, x, y, z):
            for k in (PAPER, SHADE, INK):
                acc = np.zeros(im.size[::-1], bool)
                for kk, q in P[n]:
                    if kk != k: continue
                    m = Image.new("1", im.size); ImageDraw.Draw(m).polygon([(x + a * z, y + b * z) for a, b in q], fill=1); acc ^= np.asarray(m)
                im.paste({PAPER: 45, SHADE: 130, INK: 255}[k], (0, 0), Image.fromarray((acc * 255).astype(np.uint8)))
        for n in ("HEAD", "CHEEKS", "STARS", "OPEN"): show(n, 400, 520, 2.4)
        for n in ("HEAD", "CHEEKS", "HEARTS", "SMILE"): show(n, 1100, 520, 2.4)
        show("HAPPY", 300, 1000, 2.2); show("WAVE", 760, 1020, 3)
        for i, n in enumerate(("HEART", "NOTE", "NOTES", "SPARK")): show(n, 900 + 130 * i, 900, 3)
        im.save(sys.argv[2])
