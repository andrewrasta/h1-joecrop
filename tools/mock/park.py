"""The waterpark: the seven rides of the third reference sheet, its own riders traced (pool.py), on water that never
stops. A rider is a held note: it stays up, round or rocking while the note is held, and goes when it is let go.
park.py [NUMBER...]"""
import math
import random
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from PIL import Image
sys.path.insert(0, str(Path(__file__).parent))
from calm import EV, FPS, SECS
from cast import get
from pool import rider
from sheet10 import DT, PINK, Page, Spring, palette

OUT, NEW = Path("build/mock/park-work"), Path("build/mock/waterpark")
TAU, sin, cos, pi = 2 * math.pi, math.sin, math.cos, math.pi
MASK = 0.45                                       # notes nearer than this to the last rider's send no other
WET = 0.13                                        # the grey of water


def clamp(x, a, b): return max(a, min(b, x))
def up(k): return clamp((k - 36) / 42, 0, 1)
def mix(a, b, u): return a + (b - a) * u


class Music:
    def __init__(self): self.t, self.hits, self.lv = 0, [], 0
    def at(self, f):
        """hits: (key, velocity 0-1, of the melody, when it is let go)."""
        self.t = f * DT
        self.hits = [(k, v / 127, m, t + l) for t, k, v, l, m in EV if self.t - DT < t <= self.t]
        self.lv = 0
        for t, k, v, l, m in EV:
            u = self.t - t
            if 0 <= u < l + 0.6: self.lv = max(self.lv, v / 127 * math.exp(-u / 3) * (1 if u < l else 1 - (u - l) / 0.6))


class Fx:
    """Drops the shape of the sheet's, rings on the water, four-pointed sparkles and notes."""
    def __init__(self): self.b = []
    def add(self, kind, x, y, vx=0.0, vy=0.0, r=6.0, life=0.8, flat=0.5): self.b = self.b[-90:] + [[kind, x, y, vx, vy, r, life, life, flat]]
    def splash(self, x, y, n, v, r=6.0, life=0.6):
        for i in range(n):
            a = -pi / 2 + (i + 0.5 - n / 2) * 2.3 / n + random.uniform(-0.15, 0.15)
            q = v * random.uniform(0.75, 1.15)
            self.add("drop", x + 12 * cos(a), y + 5 * sin(a), q * cos(a), q * sin(a), r * random.uniform(0.75, 1.15), life * random.uniform(0.8, 1.15))
    def ring(self, x, y, r, flat=0.5, life=0.8): self.add("ring", x, y, 0, 0, r, life, flat)
    def draw(self, p):
        for o in self.b:
            kind, x, y, vx, vy, r, life, full, flat = o
            o[6] -= DT; o[1] += vx * DT; o[2] += vy * DT
            if kind == "drop": o[4] += 330 * DT
            if life <= 0: continue
            d = min(1, 3 * life / full)
            if kind == "drop":
                q = math.hypot(vx, vy) + 1e-6
                a, b = vx / q, vy / q
                pt = lambda u, w: (x + r * (u * a - w * b), y + r * (u * b + w * a))
                p.poly([pt(-1.1, 0), pt(-0.3, 0.36), pt(0.4, 0.42), pt(0.8, 0.2), pt(0.8, -0.2), pt(0.4, -0.42), pt(-0.3, -0.36)], 0, 1.3 * d)
            elif kind == "ring":
                q = r * (1 - life / full) ** 0.7 + 4
                p.d.ellipse((2 * (x - q), 2 * (y - q * flat), 2 * (x + q), 2 * (y + q * flat)), outline=int(mix(255 * WET, 230, d)), width=3)
            elif kind == "spark": sparkle(p, x, y, r * sin(pi * life / full), 1)
            else: get(kind)(p, x + 3 * sin(6 * life), y, 2 * r, 0.15 * sin(6 * life), dim=d)
        self.b = [o for o in self.b if o[6] > 0]


def sparkle(p, x, y, r, l):
    if r < 1.5: return
    p.poly([(x + (r if i % 2 == 0 else r * 0.26) * cos(i * pi / 4), y + (r if i % 2 == 0 else r * 0.26) * sin(i * pi / 4)) for i in range(8)], 0, 1.1)


def twinkle(p, t, at):
    for i, (x, y) in enumerate(at): sparkle(p, x, y, 5.5 + 2.5 * sin(t * 2.1 + i * 1.9), 1)


def oval(p, x, y, a, b, l, w=0.0, edge=1.0): p.d.ellipse((2 * (x - a), 2 * (y - b), 2 * (x + a), 2 * (y + b)), fill=int(255 * l) if l is not None else None, outline=int(255 * edge) if w else None, width=max(1, round(2 * w)))


def smooth(P, n=24, step=2.0, closed=False):
    """An even line through the points."""
    Q = [P[-1]] + P + P[:2] if closed else [P[0]] + P + [P[-1]]
    raw = []
    for i in range(1, len(Q) - 2):
        a, b, c, d = Q[i - 1:i + 3]
        for k in range(n):
            t = k / n
            raw.append(tuple(0.5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t ** 3) for j in (0, 1)))
    out, far = [raw[0]], 0
    for a, b in zip(raw, raw[1:]):
        far += math.hypot(b[0] - a[0], b[1] - a[1])
        if far >= step: out.append(b); far = 0
    return out


def along(path, u, closed=False):
    n = len(path)
    i = int(u) % n if closed else clamp(int(u), 0, n - 1)
    a, b = (path[(i - 2) % n], path[(i + 2) % n]) if closed else (path[max(i - 2, 0)], path[min(i + 2, n - 1)])
    return path[i], math.atan2(b[1] - a[1], b[0] - a[0])


def chute(p, path, w, wall=9, parts=("wall", "in")):
    """An open flume seen from above: its outer wall below, a rim, and water in it."""
    fat = lambda dy, r, l, q=path: [p.d.ellipse((2 * (x - r), 2 * (y + dy - r), 2 * (x + r), 2 * (y + dy + r)), fill=int(255 * l)) for x, y in q[::1]]
    if "wall" in parts:
        fat(wall, w + 1.2, 1); fat(wall, w - 0.8, 0)
        for k in range(1, wall): fat(k, w - 0.8, 0) if k % 3 == 0 else None
        e = lambda r, s: [(x, y) for x, y in s]
    if "in" in parts:
        fat(0, w + 1.2, 1); fat(0, w - 0.7, 0); fat(0, w - 2.6, 1); fat(0, w - 4.0, WET)


def streaks(p, path, flow, w, off, closed=False):
    for u, side, n in flow:
        q = (u + off) % len(path)
        s = []
        for j in range(6):
            if not closed and q + j * n / 5 >= len(path): break
            (x, y), a = along(path, q + j * n / 5, closed)
            r = side * w + 1.2 * sin(j * 1.3 + u)
            s.append((x - r * sin(a), y + r * cos(a)))
        if len(s) > 1: p.line(s, 1.1, 0.6)


def foam(p, blobs):
    for x, y, q in blobs: p.disc(x, y, q + 1.2, 1)
    for x, y, q in blobs: p.disc(x, y, q - 0.3, 0)


def fall(p, x0, y0, x1, y1, w0, w1, t, v=1.0):
    """Falling water, arching from one place to the next, with the foam where it lands."""
    n = 14
    mid = [(mix(x0, x1, (k / n) ** 0.6), mix(y0, y1, (k / n))) for k in range(n + 1)]
    wide = [mix(w0, w1, k / n) for k in range(n + 1)]
    p.poly([(x - w, y) for (x, y), w in zip(mid, wide)] + [(x + w, y) for (x, y), w in zip(mid[::-1], wide[::-1])], WET)
    p.line([(x - w, y) for (x, y), w in zip(mid, wide)], 1.8); p.line([(x + w, y) for (x, y), w in zip(mid, wide)], 1.8)
    for i, s in enumerate((-0.55, -0.1, 0.4)):
        u = (t * 1.9 * v + i * 0.37) % 1.3 - 0.3
        q = [(x + s * w, y) for k, ((x, y), w) in enumerate(zip(mid, wide)) if u <= k / n <= u + 0.3]
        if len(q) > 1: p.line(q, 1.2, 0.8)
    foam(p, [(x1 + ((i + 0.5) / 7 - 0.5) * 2.5 * w1, y1 + 1.5 * sin(i * 2.2), (3.4 + 1.6 * abs(sin(t * 9 + i * 2.1))) * (0.7 + 0.4 * v)) for i in range(7)])


# 1 -----------------------------------------------------------------------------------------------------------------
def vortex():
    """The great bowl. A note sets the next one off at the rim; it goes round while it is held, and into the drain after."""
    CX, CY, RX, RY, HX, HY = 120, 110, 112, 79, 120, 133
    who = ["cat", "bunny", "cat", "dog1", "cat", "tbear", "cat", "duckr"]
    ride, fx, st = [], Fx(), dict(last=-9.0, n=0, rush=0.0, gulp=0.0)

    def at(a, r):
        q = 1 - (1 - r) ** 1.35                  # the middle of a turn slides from the bowl's to the drain
        return mix(HX, CX, q) + RX * r * cos(a), mix(HY, CY, q) + RY * r * sin(a)
    flow = [[random.random() * TAU, (i + 0.5) / 40 * 0.86 + 0.10, random.uniform(0.35, 0.9)] for i in range(40)]
    rate = lambda r: min(8.0, 1.45 / max(r, 0.12) ** 1.15)

    def draw(p, m):
        t = m.t
        st["rush"] *= 1 - 1.4 * DT; st["gulp"] *= 1 - 5 * DT
        for k, v, mel, off in m.hits:
            st["rush"] = max(st["rush"], v)
            if t - st["last"] > MASK:
                a = mix(-2.75, -0.7, up(k)) if not mel else mix(-2.6, -0.9, up(k))
                ride.append(dict(who=who[st["n"] % len(who)], a=a, r=0.80, b=1.6 * v, off=off, t0=t, drop=1.0, sink=0.0, face=1.0, v=v, was=None, pop=0.0))
                st["last"] = t; st["n"] += 1
                x, y = at(a, 0.80)
                fx.add("notes" if mel else "note", clamp(x + 20, 14, 226), clamp(y - 34, 14, 200), 0, -16, 8, 1.2)
        # the bowl: its side below, the rim, and the water in it
        side = [(CX + (RX + 5) * cos(a), CY + (RY + 5) * sin(a)) for a in [pi * k / 40 for k in range(41)]]
        low = [(CX + (RX - 4) * cos(a), CY + 25 + (RY + 3) * sin(a)) for a in [pi * k / 40 for k in range(41)]]
        p.poly(side + low[::-1], 0); p.line([side[0]] + low + [side[-1]], 2.4)
        for a in (0.62, 0.68, 2.46, 2.52): p.line([(CX + (RX + 4) * cos(a), CY + 4 + (RY + 5) * sin(a)), (CX + (RX - 3) * cos(a), CY + 23 + (RY + 3) * sin(a))], 1.1, 0.5)
        oval(p, CX, CY, RX + 6.5, RY + 6.5, 0, 2.4); oval(p, CX, CY, RX + 1, RY + 1, 0, 2.2)
        # the turning lines get closer and brighter to the drain
        for i, r in enumerate((0.70, 0.50, 0.34, 0.22)):
            for j in range(2):
                a0 = t * rate(r) * 0.55 + j * pi + i
                p.line([at(a0 + 2.1 * q / 24, r - 0.035 * q / 24) for q in range(25)], 1.3, 0.40 + 0.09 * i)
        for o in flow:
            o[0] += rate(o[1]) * (0.8 + 0.7 * st["rush"]) * DT
            o[1] -= (0.05 + 0.10 * (1 - o[1])) * (1 + st["rush"]) * DT
            if o[1] < 0.10: o[0], o[1] = random.random() * TAU, 0.96
            L = o[2] * (0.6 + 0.5 * st["rush"])
            p.line([at(o[0] - L * j / 8, min(0.97, o[1] + 0.03 * j / 8)) for j in range(9)], 1.2, 0.30 + 0.30 * (1 - o[1]))
        g = 1 + 0.35 * st["gulp"]
        for a, b, y, l in ((25, 14, -5, 0.10), (17, 9, -2, 0.16)): oval(p, HX, HY + y, a * g, b * g, l, 1.5, 0.75)
        oval(p, HX, HY + 1, 10 * g, 5 * g, 0, 2.2)
        # they nudge each other round
        live = [o for o in ride if not o["sink"]]
        for i, a in enumerate(live):
            for b in live[:i]:
                (x0, y0), (x1, y1) = at(a["a"], a["r"]), at(b["a"], b["r"])
                d = math.hypot(x1 - x0, 1.4 * (y1 - y0))
                if d < 38:
                    s = 1 if sin(a["a"] - b["a"]) > 0 else -1
                    f = (38 - d) / 38
                    a["b"] += 9 * s * f * DT; b["b"] -= 9 * s * f * DT
                    if d < 27 and max(a["pop"], b["pop"]) <= 0:
                        a["pop"] = b["pop"] = 0.7
                        fx.splash((x0 + x1) / 2, (y0 + y1) / 2 - 8, 3, 90, 5, 0.45)
        for o in ride:
            o["b"] *= 1 - 1.1 * DT; o["pop"] -= DT
            held = t < o["off"] or t - o["t0"] < 1.7      # everyone gets one good turn
            o["r"] -= (0.045 if held else 0.20 + 0.16 * (1 - o["r"])) * DT
            o["a"] += max(0.5, rate(o["r"]) * (1.0 if held else 1.12) + o["b"]) * DT
            if o["drop"] > 0:
                o["drop"] -= DT / 0.26
                if o["drop"] <= 0:
                    x, y = at(o["a"], o["r"])
                    fx.splash(x, y, 4 + int(4 * o["v"]), 100 + 80 * o["v"], 6, 0.55); fx.ring(x, y, 27, 0.6, 0.5)
            if o["r"] < 0.13 and not o["sink"]:
                o["sink"] = 0.001; st["gulp"] = 1; fx.splash(HX, HY - 4, 5, 130, 6, 0.55)
            if o["sink"]: o["sink"] += DT
        for o in sorted(ride, key=lambda q: at(q["a"], q["r"])[1] - (40 if q["sink"] else 0)):
            x, y = at(o["a"], max(o["r"], 0.05))
            a = o["a"] % TAU
            if o["who"] == "cat":                        # as on the sheet: by where in the turn it is
                n = "cat1" if 3.55 < a < 4.5 else "cat3" if 4.5 <= a < 5.7 else "cat4" if a >= 5.7 or a < 0.45 else "back" if a < 1.35 else "cat5" if a < 2.7 else "cat2"
                f = 1.0
            else: n = o["who"]; f = (1.0 if sin(a) < 0 else -1.0) * (-1 if n == "duckr" else 1)
            if o["was"] is not None and o["was"] != (n, f): o["turn"] = 1.0
            o["was"] = (n, f); o["turn"] = max(0, o.get("turn", 0) - DT * 9)
            w = mix(26, 42, clamp((o["r"] - 0.12) / 0.6, 0, 1)) * (1 + 0.10 * sin(a) * o["r"]) * (0.86 if n in ("duckr", "tbear") else 1)
            if n == "bunny": w *= 0.94
            if o["sink"]:
                u = o["sink"] / 0.38
                if u < 1: rider(n)(p, HX, HY + 4 * u, 25 * (1 - u), 6 * u, f, mid=0.4)
                continue
            lean = 0.16 * cos(a) + (0.25 * sin(a * 1) if o["r"] < 0.4 else 0) * (0.5 - o["r"]) + 0.05 * sin(t * 5 + o["t0"])
            h = 60 * max(0, o["drop"]) ** 1.4 + (6 * sin(pi * clamp((0.7 - o["pop"]) / 0.3, 0, 1)) if o["pop"] > 0 else 0)
            oval(p, x, y + 1.5, w * 0.54, w * 0.24, None, 1.1, 0.35)
            if o["drop"] <= 0:
                for j in (1, 2):                          # the wake behind the ring
                    a0, r0 = o["a"] - 0.62 * w / (RX * max(o["r"], 0.2)), o["r"] + (0.06 if j == 1 else -0.05)
                    q = [at(a0 - 0.30 * k / 5 / max(o["r"], 0.3) ** 0.5, r0 + 0.012 * k / 5) for k in range(6)]
                    p.line(q, 1.3, 0.8 - 0.25 * j)
            rider(n)(p, x, y + 0.23 * w - h, w, lean, f * (1 - 0.45 * o["turn"]))
        ride[:] = [o for o in ride if o["sink"] < 0.38]
        twinkle(p, t, ((12, 30), (226, 36), (14, 200), (229, 196), (36, 222)))
        fx.draw(p)
    return draw


# 2 -----------------------------------------------------------------------------------------------------------------
def halfpipe():
    """The bowl they rock in: dropped in on a note, rocking while it sounds; the next one sends the last out over the lip."""
    CX, CY, R, DX, DY, T = 100, 124, 87, 40, -28, 11
    who, ride, fx, st = ["bunny", "tcat", "dog1", "bunny", "duckr", "tbear"], [], Fx(), dict(last=-9.0, n=0)
    A = 1.50
    at = lambda th, d, r=R: (CX + r * sin(th) + DX * d, CY + r * cos(th) + DY * d)
    arc = lambda d, r, a=-A, b=A: [at(a + (b - a) * k / 36, d, r) for k in range(37)]
    drops = [[random.uniform(-1, 1), random.random(), random.random() * TAU] for _ in range(16)]

    def add(v, off, side):
        lane = min((0.22, 0.62), key=lambda q: sum(abs(q - o["d"]) < 0.2 for o in ride if o["out"] is None))
        ride.append(dict(who=who[st["n"] % len(who)], th=side * 1.30, w=-side * 0.6, d=lane, off=off, h=44.0, v=0.0, spin=0.0, turn=0.0, out=None, push=v))
        st["n"] += 1

    def draw(p, m):
        t = m.t
        for k, v, mel, off in m.hits:
            for o in ride:
                if o["out"] is None: o["w"] += (1 if o["w"] >= 0 else -1) * (0.25 + 0.9 * v) * (1 if mel else 0.35)
            if t - st["last"] > MASK and (mel or not ride):
                st["last"] = t
                here = [o for o in ride if o["out"] is None]
                if len(here) >= 2: here[0]["go"] = True
                add(v, off, -1 if up(k) < 0.76 else 1)
                x, y = at(ride[-1]["th"], ride[-1]["d"])
                fx.add("notes" if mel else "note", clamp(x + 26, 14, 226), 26, 0, -10, 8, 1.2)
        if not ride: add(0.4, 0, -1)
        p.poly(arc(0, R) + arc(1, R)[::-1], 0.05)
        for d in (0.10, 0.92): p.line(arc(d, R), 1.2, 0.5)
        p.line(arc(1, R), 2.4)
        # the water lying in it slops about with them
        lead = next((o["th"] for o in ride if o["out"] is None), 0) * 0.35
        slop = lead + 0.12 * sin(t * 2.4)
        W = 0.62 + 0.10 * m.lv
        p.poly([at(slop - W + 2 * W * k / 20, 0.02) for k in range(21)] + [at(slop + W - 2 * W * k / 20, 0.98) for k in range(21)], WET)
        for s, d, ph in drops:
            a = slop + s * W * 0.9 + 0.06 * sin(t * 2 + ph)
            p.line([at(a + 0.13 * j / 5, d) for j in range(6)], 1.1, 0.5)
        for e in (-1, 1): p.line([at(slop + e * (W + 0.03 * sin(t * 6 + 5 * j / 8)), j / 8) for j in range(9)], 1.6, 0.8)
        rear, over = [], []
        for o in ride:
            if o["out"] is None:
                amp = abs(o["th"])
                g = 12.5
                o["w"] += -g * sin(o["th"]) * DT
                hold = t < o["off"] or m.lv > 0.05
                goal = g * (1 - cos(0.75 + 0.55 * m.lv))   # as high as it is loud: always a little rocking
                e = 0.5 * o["w"] ** 2 + g * (1 - cos(o["th"]))
                o["w"] *= 1 + clamp((goal - e) / g, -0.6, 0.6) * DT * 1.6
                o["th"] += o["w"] * DT
                o["v"] -= 420 * DT; o["h"] = max(0, o["h"] + o["v"] * DT)
                if o["h"] <= 0 and o["v"] < -60:
                    x, y = at(o["th"], o["d"]); fx.splash(x, y, 5 + int(4 * o["push"]), 110 + 70 * o["push"], 6, 0.6)
                if o["h"] <= 0: o["v"] = 0
                if o.get("go"): o["w"] *= 1 + 2.2 * DT if abs(o["w"]) < 7.2 else 1
                if abs(o["th"]) > 1.42:
                    if o.get("go"):                       # over the lip, turning
                        x, y = at(o["th"], o["d"])
                        s = 1 if o["th"] > 0 else -1
                        o["out"] = [x - s * 14, y, s * 62.0, -max(150, abs(o["w"]) * 34)]; o["turn"] = s * TAU / 0.8
                        fx.splash(x, y, 7, 140, 6, 0.6)
                    else: o["th"] = math.copysign(1.42, o["th"]); o["w"] *= -0.2
                if abs(o["w"]) > 3.2 and abs(o["th"]) < 0.7 and random.random() < 0.35:
                    x, y = at(o["th"], o["d"]); s = 1 if o["w"] > 0 else -1
                    fx.add("drop", x - s * 18, y - 6, -s * random.uniform(30, 80), -random.uniform(50, 110), 5, 0.45)
            else:
                q = o["out"]; q[3] += 420 * DT; q[0] += q[2] * DT; q[1] += q[3] * DT; o["spin"] += o["turn"] * DT
            (over if o["out"] else rear).append(o)
        for o in sorted(rear, key=lambda q: -q["d"]):
            n, th = o["who"], o["th"]
            x, y = at(th, o["d"], R - o["h"])
            w = 52 - 7 * o["d"]
            f = (1 if o["w"] > 0 else -1) * (-1 if n == "duckr" else 1)
            o["face"] = clamp(o.get("face", f) + f * DT * 15, -1, 1)
            fc = math.copysign(max(0.62, abs(o["face"])), o["face"] or 1)
            base = 0.30 * (1 if fc > 0 else -1) if n == "bunny" else 0     # the bunny's ring is drawn tilted already
            rider(n)(p, x, y + 3, w, -0.80 * th - base * 0.6, fc)
            if abs(o["w"]) > 2.2 and o["h"] <= 0:
                s = 1 if o["w"] > 0 else -1
                for j in (0, 1): p.line([at(th - s * (0.40 + 0.09 * j), o["d"], R - 6 - 6 * q) for q in range(4)], 1.6, 0.9 - 0.3 * j)
        # its near edge, the lips, and the outside of the far wall
        far = arc(0, R + T, 0.61, A) + arc(1, R + T, 0.61, A)[::-1]
        p.poly(far, 0); p.line(arc(1, R + T, 0.61, A), 2.4)
        p.poly(arc(0, R) + arc(0, R + T)[::-1], 0.10, 2.4)
        for e in (-A, A): p.poly([at(e, 0), at(e, 0, R + T), at(e, 1, R + T), at(e, 1)], 0.10, 2.2)
        a, b = at(0.61, 0, R + T), at(0.61, 1, R + T); p.line([a, b], 2.2)
        for o in over:
            q = o["out"]
            rider(o["who"])(p, q[0], q[1], 48, o["spin"], mid=0.45)
        for o in over:
            if o["out"][1] > 232 and not o.get("wet"): o["wet"] = True; fx.splash(clamp(o["out"][0], 20, 220), 236, 8, 170, 7, 0.8)
        ride[:] = [o for o in ride if o["out"] is None or o["out"][1] < 280]
        twinkle(p, t, ((20, 34), (118, 44), (222, 214), (18, 218)))
        fx.draw(p)
    return draw


# 3 -----------------------------------------------------------------------------------------------------------------
def bucket():
    """The laughing bucket tips as hard as the note was hit, and its water carries the next one down."""
    path = smooth([(136, 120), (164, 110), (196, 112), (214, 130), (200, 150), (160, 162), (112, 172), (84, 186), (88, 204), (122, 212), (160, 214), (188, 216)])
    N, W = len(path), 19
    who, ride, surge, fx = ["bear1", "bear2", "hcat"], [], [], Fx()
    flow = [(random.random() * N, random.uniform(-0.6, 0.6), random.uniform(6, 13)) for _ in range(34)]
    st = dict(tip=Spring(0.0), pour=0.0, off=0.0, last=-9.0, n=0, idle=0.6, laugh=0.0)
    def send(v): ride.append(dict(who=who[st["n"] % 3], u=4.0, v=34 + 60 * v, h=26.0, vy=0.0, spin=0.0, turn=0.0, age=0.0, out=None)); st["n"] += 1
    def draw(p, m):
        t = m.t
        st["idle"] -= DT
        for k, v, mel, off in m.hits:
            st["pour"] = min(1.2, max(st["pour"], 0.25 + v)); st["tip"].v += 3.2 * v; st["laugh"] = 0.8
            if t - st["last"] > MASK:
                st["last"] = t; st["idle"] = 3.0
                surge.append([0.0, v]); send(v)
                fx.splash(136, 114, 5 + int(6 * v), 110 + 90 * v, 6, 0.6)
                fx.add("notes" if mel else "note", 24 + 26 * (st["n"] % 2), 158, 0, -16, 8, 1.4)
            for o in ride:
                if mel and o["out"] is None and o["h"] <= 0 and o["age"] > 0.7: o["vy"], o["turn"] = 120 + 60 * v, 0
        if st["idle"] < 0: st["idle"] = 3.0; send(0.2); st["pour"] = max(st["pour"], 0.4)
        st["pour"] *= 1 - 0.9 * DT; st["laugh"] -= DT
        tip = st["tip"].to(0.55 * st["pour"], 1.5, 0.22) + 0.04 * sin(t * 2.2)
        flowing = 0.35 + 0.8 * st["pour"]
        st["off"] += DT * (24 + 50 * flowing)
        # the stand
        p.poly([(4, 98), (44, 84), (92, 92), (50, 108)], 0, 2); p.poly([(4, 98), (50, 108), (50, 116), (4, 106)], 0.1, 2); p.poly([(50, 108), (92, 92), (92, 100), (50, 116)], 0, 2)
        p.poly([(60, 92), (64, 60), (74, 60), (78, 95)], 0.1, 2)
        chute(p, path, W, 13)
        streaks(p, path, flow, W * 0.8, st["off"])
        for s in surge:
            s[0] += DT * (85 + 60 * s[1])
            for j in range(4):
                q = s[0] - 7 * j
                if 2 < q < N - 2:
                    (x, y), a = along(path, q)
                    r = (W - 4) * (1 - 0.05 * j)
                    p.line([(x - r * e * sin(a) - (7 * e * e) * cos(a), y + r * e * cos(a) - 7 * e * e * sin(a)) for e in [k / 5 - 1 for k in range(11)]], 1.9 - 0.3 * j, 0.95 - 0.2 * j)
        surge[:] = [s for s in surge if s[0] < N + 24]
        # the bucket, tipping about its pin
        px, py = 38, 54
        ax = 0.10 + 0.62 * clamp(tip, -0.2, 0.9)
        ca, sa = cos(ax), sin(ax)
        tr = lambda u, v: (px + u * ca - v * sa, py + u * sa + v * ca)
        el = lambda cx, cy, a, b, r0=0, r1=TAU, n=30: [tr(cx + a * cos(r0 + (r1 - r0) * k / n), cy + b * sin(r0 + (r1 - r0) * k / n)) for k in range(n + 1)]
        fallw = 8 + 12 * flowing
        mx, my = tr(42, 19)
        body = el(-20, 2, 15, 26, pi / 2, 1.5 * pi) + [tr(36, -34), tr(36, 34)]
        p.poly(body, 0.12, 2.4)
        p.poly(el(36, 0, 25, 34), 0, 2.4); p.poly(el(37, 0, 20.5, 29), 0, 1.9)
        for s in (-1, 1): p.line(el(35 + 9.5 * s, -7 if st["laugh"] > 0 else -5, 4.2, 4.2 if st["laugh"] > 0 else 2.6, pi, TAU, 8), 2)
        mo = 5.5 + 3 * clamp(st["laugh"], 0, 1)
        p.poly(el(35, -1, 6, mo, 0, pi, 10), 1); p.poly(el(35, mo * 0.42, 3, mo * 0.32, 0, TAU, 10), 0.3)
        p.poly([(px - 12, 100), (px - 9, 52), (px - 4, 45), (px + 4, 45), (px + 9, 52), (px + 12, 104)], 0.1, 2.2); p.disc(px, 55, 3, 0, 1.6)
        # what pours out of it
        x0, y0 = mx, my
        x1, y1 = 136 + 3 * sin(t * 3), 120
        n = 14
        mid = [(mix(x0, x1, sin(pi / 2 * k / n)), mix(y0, y1, (k / n) ** 1.7)) for k in range(n + 1)]
        p.poly(el(37, 0, 19.5, 28, 0.55, pi - 0.35), WET)
        up_, lo = [(x + fallw * 0.5, y - fallw * 0.62) for x, y in mid], [(x - fallw * 0.62, y + fallw * 0.30) for x, y in mid]
        p.poly(up_ + lo[::-1], WET); p.line(up_, 2); p.line(lo, 2)
        for i in range(4):
            u, s = (t * 1.7 + i * 0.29) % 1.2 - 0.2, (i + 0.6) / 4.4
            q = [(mix(a[0], b[0], s), mix(a[1], b[1], s)) for k, (a, b) in enumerate(zip(up_, lo)) if u <= k / n <= u + 0.25]
            if len(q) > 1: p.line(q, 1.2, 0.8)
        foam(p, [(x1 + fallw * 0.85 * cos(TAU * i / 9), y1 + 2 + fallw * 0.34 * sin(TAU * i / 9), 4.5 + 2.2 * abs(sin(t * 8 + i * 1.7)) * flowing) for i in range(9)] + [(x1, y1 + 2, fallw * 0.36)])
        if random.random() < 0.10 + 0.5 * st["pour"]: fx.splash(x1, y1 - 3, 1, 90 + 60 * st["pour"], 5, 0.5)
        # the end of the slide, into the air
        ex, ey = path[-1]
        spill = [(ex + 2, ey - 14)]
        for k in range(25):
            u = k / 24
            q = 20 + 7 * st["pour"] + 3.2 * sin(u * 11 + t * 8) + 5 * u
            spill.append((ex + 6 + q * sin(pi * (0.12 + 0.76 * u)) ** 0.5, ey - 14 + 32 * u))
        spill.append((ex + 2, ey + 15))
        p.poly(spill, WET); p.line(spill, 2)
        for k in range(3): u = (t * 2 + k / 3) % 1; p.line([(ex - 8 + 20 * u, ey - 8 + 8 * k), (ex + 2 + 20 * u, ey - 8 + 8 * k)], 1.2, 0.7)
        for o in ride:
            o["age"] += DT; o["vy"] -= 420 * DT; o["h"] = max(0, o["h"] + o["vy"] * DT)
            if o["h"] <= 0: o["vy"] = 0
            if o["out"] is None:
                o["v"] += (30 + 62 * flowing - o["v"]) * DT * 1.2
                for s in surge:
                    if 0 < s[0] - o["u"] < 16: o["v"] += 260 * s[1] * DT
                o["u"] += o["v"] * DT
                if o["u"] >= N - 3: o["out"] = [ex + 4, ey - 4, 95.0, -150.0]; fx.splash(ex + 10, ey, 7, 150, 7, 0.7)
        ride_ = [o for o in ride if o["out"] is None]
        for i, a in enumerate(ride_):
            for b in ride_[i + 1:]:
                g = a["u"] - b["u"]
                if 0 <= g < 19: a["v"] += 160 * DT; b["v"] = max(12, b["v"] - 160 * DT)
        for o in sorted(ride_, key=lambda q: q["u"]):
            (x, y), a = along(path, o["u"])
            f = 1 if cos(a) > 0 else -1
            o["face"] = clamp(o.get("face", f) + f * DT * 15, -1, 1)
            fc = math.copysign(max(0.62, abs(o["face"])), o["face"] or 1)
            fc *= -1 if o["who"] == "bear2" else 1
            rider(o["who"])(p, x, y + 9 - o["h"], 47, 0.16 * sin(t * 6 + o["age"]) + 0.2 * sin(a) * f, fc)
            if o["h"] <= 0: p.line([(x - 20 + 4 * k, y + 8 + 3 * sin(k * 1.4 + t * 9)) for k in range(11)], 1.7)
        for o in ride:
            if o["out"]:
                q = o["out"]; q[3] += 420 * DT; q[0] += q[2] * DT; q[1] += q[3] * DT; o["spin"] += 8 * DT
                rider(o["who"])(p, q[0], q[1], 44, o["spin"], mid=0.5)
        ride[:] = [o for o in ride if o["out"] is None or (o["out"][0] < 280 and o["out"][1] < 280)]
        for i in (0, 1): p.line([(8 + 7 * i, 34 + 9 * i - 16 * tip), (18 + 7 * i, 22 + 9 * i - 16 * tip)], 1.6, clamp(abs(st["tip"].v) / 2, 0, 1)) if abs(st["tip"].v) > 0.5 else None
        fx.draw(p)
    return draw


# 4 -----------------------------------------------------------------------------------------------------------------
def stack():
    """Three pools, for the high, the middle and the low notes. Let go, and they are washed over into the next one down."""
    B = [(82, 52, 66, 24), (150, 122, 66, 25), (128, 200, 84, 29)]          # x, y, how wide, how deep it looks
    lip = [(118, 73), (184, 143)]
    land = [(133, 114), (182, 192)]
    side = smooth([(96, 134), (62, 142), (44, 158), (56, 174), (82, 184), (88, 194)])
    who, ride, fx = [["rcat", "tcat"], ["tbear", "duckr"], ["dog1", "bunny"]], [], Fx()
    st = dict(n=[0, 0, 0], last=[-9.0] * 3, off=0.0, wash=[0.0, 0.0], turn=0)
    flow = [(random.random() * len(side), random.uniform(-0.6, 0.6), random.uniform(5, 9)) for _ in range(9)]
    def place(o):
        x, y, a, b = B[o["lv"]]
        return x + (a - 24) * 0.80 * cos(o["a"]), y + (b - 6) * 0.62 * sin(o["a"]) + 2
    def basin(p, i, t):
        x, y, a, b = B[i]
        d = 17
        half = [(x + a * cos(q), y + b * sin(q)) for q in [pi * k / 30 for k in range(31)]]
        p.poly([half[0]] + [(u, v + d) for u, v in half] + half[::-1], 0.0); p.line([half[0]] + [(u, v + d) for u, v in half] + [half[-1]], 2.4)
        oval(p, x, y, a, b, 0, 2.3); oval(p, x, y, a - 5.5, b - 4, 0, 1.9)
        oval(p, x, y + 3, a - 8.5, b - 7, WET, 1.2, 0.7)
        for j in range(5):
            q = t * (0.5 + 0.08 * i) + j * TAU / 5
            r = 0.45 + 0.13 * (j % 3)
            p.line([(x + a * r * cos(q + 0.07 * s), y + 3 + b * r * 0.92 * sin(q + 0.07 * s)) for s in range(6)], 1.2, 0.6)
    def draw(p, m):
        t = m.t
        for k, v, mel, off in m.hits:
            i = 0 if k >= 66 else 1 if k >= 52 else 2
            if t - st["last"][i] > MASK:
                st["last"][i] = t
                here = [o for o in ride if o["lv"] == i and o["go"] is None]
                if len(here) >= 2: here[0]["off"] = 0
                a = random.choice((2.6, 3.6)) if i == 0 else random.choice((3.4, 5.6))
                ride.append(dict(who=who[i][st["n"][i] % 2], lv=i, a=a, off=max(off, t + 0.7), h=52.0, vy=0.0, go=None, u=0.0, spin=0.0, end=None, v=v, bob=Spring(), w=1.0))
                st["n"][i] += 1
                fx.add("notes" if mel else "note", (166, 226, 24)[i], (46, 100, 172)[i], 0, -14, 8, 1.3)
            else:
                for o in ride:
                    if o["lv"] == i and o["go"] is None: o["bob"].v -= 60 * v
        st["off"] += DT * (30 + 50 * m.lv)
        for i in (0, 1): st["wash"][i] *= 1 - 1.6 * DT
        for i, a in enumerate(ride):                       # room for two in a pool
            for b in ride[:i]:
                if a["lv"] == b["lv"] and a["go"] is None and b["go"] is None:
                    g = (a["a"] - b["a"] + pi) % TAU - pi
                    if abs(g) < 1.7: s = 1 if g > 0 else -1; a["a"] += s * 1.6 * DT; b["a"] -= s * 1.6 * DT
        for o in ride:
            o["h"] = max(0, o["h"] + o["vy"] * DT); o["vy"] -= 420 * DT
            if o["h"] <= 0:
                if o["vy"] < -60:
                    x, y = place(o); fx.splash(x, y - 3, 4 + int(4 * o["v"]), 90 + 80 * o["v"], 6, 0.55); fx.ring(x, y, 36, 0.4); o["bob"].v += 70
                o["vy"] = 0
            if o["go"] is None:
                o["a"] += (0.75 + 0.9 * m.lv) * DT
                if t > o["off"] and o["h"] <= 0:           # let go: round to the lip, and over
                    want = (0.75, 0.75, 1.57)[o["lv"]]
                    g = (want - o["a"]) % TAU
                    o["a"] += min(g, 3.6 * DT)
                    if g < 0.22 or g > TAU - 0.05:
                        o["go"] = "slide" if o["lv"] == 1 and st["turn"] % 2 else "fall"
                        if o["lv"] == 1: st["turn"] += 1
                        o["u"] = 0.0; o["from"] = place(o)
                        if o["lv"] < 2: st["wash"][o["lv"]] = 1.0
        def show(o, x, y, w=43, rot=0.0):
            n = o["who"]
            f = (1 if sin(o["a"]) < 0 else -1) * (-1 if n == "duckr" else 1)
            o["face"] = clamp(o.get("face", f) + f * DT * 15, -1, 1)
            fc = math.copysign(max(0.62, abs(o["face"])), o["face"] or 1)
            rider(n)(p, x, y + 8 - o["h"], w * (0.88 if n == "bunny" else 1), rot + 0.05 * sin(t * 3 + o["a"]), fc)
        late = []
        for i in (2, 1, 0):                                # from the bottom, as they stand one over the other
            basin(p, i, t)
            for o in sorted([q for q in ride if q["lv"] == i and q["go"] is None], key=lambda q: sin(q["a"])):
                x, y = place(o); show(o, x, y + o["bob"].to(0, 2.0, 0.2) * 0.4)
            if i == 1:
                chute(p, side, 11, 7); streaks(p, side, flow, 8, st["off"])
            if i < 2:
                x0, y0 = lip[i]; x1, y1 = land[i]; q = st["wash"][i]
                late.append((x0, y0, x1, y1, 10 + 5 * q, 12 + 6 * q, 1 + q))
                if i == 1: fall(p, *late[-1][:6], t, late[-1][6])
                else: fall(p, *late[-1][:6], t, late[-1][6])
        for o in ride:
            if o["go"] is None: continue
            i = o["lv"]
            if o["go"] == "slide":
                o["u"] += DT * 62
                (x, y), a = along(side, o["u"])
                show(o, x, y, 34, 0.25 * sin(a))
                if o["u"] >= len(side) - 1: o.update(lv=2, go=None, a=3.5, off=t + 1.4); fx.splash(x, y, 6, 110, 6, 0.6); fx.ring(x, y, 34, 0.4)
            elif i < 2:
                o["u"] += DT * (1.2 + 2.6 * o["u"])
                u = min(1, o["u"]); x0, y0 = o["from"]; x1, y1 = land[i]
                x, y = mix(x0, x1, min(1, u * 1.5)), mix(y0, y1, u * u) - 26 * sin(pi * min(1, u * 1.4)) * (u < 0.72)
                show(o, x, y, 43, 0.5 * sin(pi * u) + 0.0)
                if u >= 1:
                    o.update(lv=i + 1, go=None, a=5.2 if i == 0 else 0.3, off=t + 1.2)
                    fx.splash(x1, y1, 8, 140, 7, 0.7); fx.ring(x1, y1 + 3, 44, 0.4); o["bob"].v += 90
            else:                                          # out of the last one, towards you
                o["u"] += DT * 1.5
                x0, y0 = o["from"]
                show(o, x0 + 8 * o["u"], y0 + 190 * o["u"] ** 2 - 74 * o["u"] * (1 - o["u"]) * 2, 43 + 14 * o["u"], 0.3 * o["u"])
        ride[:] = [o for o in ride if not (o["lv"] == 2 and o["go"] == "fall" and o["u"] > 0.95)]
        twinkle(p, t, ((172, 18), (222, 66), (16, 118)))
        fx.draw(p)
    return draw


# 5 -----------------------------------------------------------------------------------------------------------------
def river():
    """The lazy river goes round for ever. A note bumps whoever is floating where it sounds, and they bump the next."""
    out_ = [(16, 134), (24, 88), (64, 62), (104, 56), (138, 34), (180, 26), (220, 48), (232, 96), (222, 140), (190, 170), (150, 178), (118, 196), (76, 206), (36, 184)]
    mid_ = [(38, 130), (52, 96), (88, 84), (122, 76), (152, 56), (182, 52), (206, 72), (208, 106), (190, 136), (154, 148), (122, 160), (84, 174), (54, 164)]
    cen, edge = smooth(mid_, closed=True), None
    N = len(cen)
    who = ["dog1", "rcat", "ring", "duckr", "rcat2", "dog2", "ring"]
    ride = [dict(who=n, u=N * i / 7, b=0.0, h=0.0, vy=0.0, side=Spring(), sq=Spring(), spin=0.0, turn=0.0, cool=0.0) for i, n in enumerate(who)]
    flow = [(random.random() * N, random.uniform(-1, 1), random.uniform(8, 15)) for _ in range(34)]
    fx, st = Fx(), dict(off=0.0)
    W = 25
    def bump(x, y, l=1.0):
        fx.b.append(["bump", x, y, random.uniform(-0.3, 0.3), 0, 0, 0.28, 0.28, 0])
    def draw(p, m):
        t = m.t
        go = 15 + 20 * m.lv
        st["off"] += DT * (go + 14)
        for k, v, mel, off in m.hits:
            X = 24 + 192 * up(k)
            o = min(ride, key=lambda q: abs(along(cen, q["u"], True)[0][0] - X) + (0 if along(cen, q["u"], True)[0][1] > 90 else 14) + 60 * (q["cool"] > 0) + (18 if q["who"] == "ring" and mel else 0))
            (x, y), a = along(cen, o["u"], True)
            o["b"] += 34 + 70 * v; o["cool"] = 0.25
            o["vy"] = 60 + (105 if mel else 45) * v
            if mel: o["turn"], o["spin"] = TAU / (2 * o["vy"] / 380), 0.0
            o["side"].v += random.choice((-1, 1)) * 60 * v; o["sq"].v -= 5
            fx.ring(x, y + 4, 31 if mel else 24, 0.5, 0.6); fx.splash(x, y, 3 + int(4 * v), 90 + 60 * v, 6, 0.5)
            if mel: fx.add("notes", clamp(x, 16, 224), y - 40, 0, -18, 8, 1.2)
        # the banks: the outer wall, the water, and the island
        for dy, r, l in ((9, W + 5.6, 1), (9, W + 3.4, 0), (4, W + 3.4, 0), (0, W + 5.6, 1), (0, W + 3.4, 0), (0, W + 0.6, 1), (0, W - 1.2, WET)):
            for x, y in cen: p.d.ellipse((2 * (x - r), 2 * (y + dy - r * 0.92), 2 * (x + r), 2 * (y + dy + r * 0.92)), fill=int(255 * l))
        isl = [along(cen, i * N / 90, True) for i in range(90)]
        inner = [(x - (W + 0) * sin(a) * -1 * -1, y + W * 0.92 * cos(a)) for (x, y), a in isl]
        p.poly(inner, 0, 2.2)
        # the island's own side, seen at its far bank
        p.poly([(x, y - 7) for x, y in inner], 0, 2)
        streaks(p, cen, flow, W * 0.72, st["off"], True)
        ride.sort(key=lambda q: q["u"])
        for i, o in enumerate(ride):
            nx = ride[(i + 1) % len(ride)]
            g = (nx["u"] - o["u"]) % N
            if g < 21:
                hit = o["b"] - nx["b"]
                if hit > 12:
                    o["b"], nx["b"] = nx["b"] * 0.8, o["b"] * 0.92
                    nx["sq"].v -= 5; o["sq"].v -= 4
                    nx["vy"] = max(nx["vy"], 50 + 0.5 * hit)
                    (x, y), _ = along(cen, o["u"] + g / 2, True)
                    bump(x, y - 26)
                o["u"] -= (21 - g) * 0.25; nx["u"] += (21 - g) * 0.25
        for o in ride:
            o["cool"] -= DT; o["b"] *= 1 - 1.5 * DT
            o["u"] = (o["u"] + (go + o["b"]) * DT / 2) % N
            o["vy"] -= 380 * DT; o["h"] = max(0, o["h"] + o["vy"] * DT); o["spin"] += o["turn"] * DT
            if o["h"] <= 0:
                if o["vy"] < -70: (x, y), _ = along(cen, o["u"], True); fx.splash(x, y, 4, 80, 5, 0.45); o["sq"].v -= 3
                o["vy"] = o["turn"] = o["spin"] = 0
        for o in sorted(ride, key=lambda q: along(cen, q["u"], True)[0][1]):
            (x, y), a = along(cen, o["u"], True)
            s = clamp(o["side"].to(0, 1.4, 0.2), -7, 7)
            x, y = x - s * sin(a), y + s * cos(a)
            z = 1 + 0.35 * o["sq"].to(0, 4, 0.25)
            n = o["who"]
            f = (1 if cos(a) > 0 else -1) * (-1 if n == "duckr" else 1)
            o["face"] = clamp(o.get("face", f) + f * DT * 15, -1, 1)
            fc = math.copysign(max(0.62, abs(o["face"])), o["face"] or 1)
            for e in (-1, 1): p.line([(x + e * (25 + 2 * sin(t * 4)) * cos(q), y + 3 + 11 * sin(q)) for q in [-0.6 + 0.2 * j for j in range(7)]], 1.1, 0.5)
            wd = 43 if n != "ring" else 37
            yy = y + (12 if n != "ring" else 9) - o["h"] + 1.2 * sin(t * 2.2 + o["u"] * 0.1)
            r = rider(n)
            if o["spin"]: r(p, x, yy - 0.5 * wd * r.h / r.w, wd, o["spin"], fc, mid=0.5)
            else: r(p, x, yy, wd, 0.05 * sin(t * 2.5 + o["u"] * 0.2), fc / max(0.7, z), z)
        for o in [q for q in fx.b if q[0] == "bump"]:
            for j in (-0.7, 0, 0.7): a = -pi / 2 + j + o[3]; q = 1 - o[6] / o[7]; p.line([(o[1] + (6 + 8 * q) * cos(a), o[2] + (6 + 8 * q) * sin(a)), (o[1] + (13 + 9 * q) * cos(a), o[2] + (13 + 9 * q) * sin(a))], 2)
            o[6] -= DT
        keep = [q for q in fx.b if q[0] == "bump" and q[6] > 0]
        fx.b = [q for q in fx.b if q[0] != "bump"]
        fx.draw(p)
        fx.b += keep
        twinkle(p, t, ((24, 30), (70, 26), (218, 210), (180, 218)))
    return draw


# 6 -----------------------------------------------------------------------------------------------------------------
def helix():
    """Two slides round one tower. One note goes left, the next goes right, and they race each other down."""
    CX, TOP, H, RX, END = 120, 50, 65, 74, 2.40 * pi
    fx, st = Fx(), dict(n=0, last=-9.0, off=0.0, idle=0.8)
    def at(s, q):
        """q: how far round (0 at the back, by the tower), s: the slide, -1 or 1."""
        return CX + s * RX * sin(q), TOP + H * q / pi - 7 * (1 - sin(min(q, pi / 2)))
    Q = (0.30, pi / 2, 1.5 * pi, END)
    parts = [(-1, 0, 0), (1, 0, 0), (-1, 1, 0), (1, 2, 0), (1, 1, 1), (-1, 2, 1)]      # slide, which piece, before the tower?
    parts = [(s, Q[j], Q[j + 1], front, (j > 0, j < 2)) for s, j, front in parts]
    who, ride = ["hcat", "bear1", "bear2", "hcat", "bear2", "bear1"], []
    W = 15
    def ribbon(p, s, q0, q1, joint):
        n = int((q1 - q0) * 26)
        pts = [at(s, mix(q0, q1, k / n)) for k in range(n + 1)]
        more = lambda a, b: [at(s, mix(a, b, k / 6)) for k in range(7)]
        ell = lambda q, r, l, dy=0: [p.d.ellipse((2 * (x - r), 2 * (y + dy - r * 0.80), 2 * (x + r), 2 * (y + dy + r * 0.80)), fill=int(255 * l)) for x, y in q]
        ell(pts, W + 1.4, 1, 9); ell(pts, W - 0.8, 0, 9); ell(pts, W - 0.8, 0, 4)
        ell(pts, W + 1.4, 1)
        for e, w, l in ((0.10, W - 0.6, 0), (0.18, W - 2.4, 1), (0.34, W - 3.8, WET)):      # each layer runs on into the next piece
            ell((more(q0 - e, q0) if joint[0] else []) + pts + (more(q1, q1 + e) if joint[1] else []), w, l)
    def draw(p, m):
        t = m.t
        st["idle"] -= DT; st["off"] += DT * (0.9 + 1.4 * m.lv)
        for k, v, mel, off in m.hits:
            for o in ride: o["b"] += 0.35 * v
            if t - st["last"] > 0.22:                      # a race wants them close together
                st["last"] = t; st["idle"] = 2.4
                s = 1 if st["n"] % 2 else -1
                ride.append(dict(who=who[st["n"] % 6], s=s, q=0.35, b=1.6 * v, h=16.0, vy=0.0, out=None, spin=0.0, v=v)); st["n"] += 1
                x, y = at(s, 0.5); fx.splash(x, y, 4, 90, 5, 0.5)
                if mel: fx.add("notes", 120 + 104 * s, 52, 0, -14, 8, 1.2)
        if st["idle"] < 0:
            st["idle"] = 2.4; s = 1 if st["n"] % 2 else -1
            ride.append(dict(who=who[st["n"] % 6], s=s, q=0.35, b=0.0, h=16.0, vy=0.0, out=None, spin=0.0, v=0.3)); st["n"] += 1
        for o in ride:
            o["vy"] -= 420 * DT; o["h"] = max(0, o["h"] + o["vy"] * DT)
            if o["h"] <= 0: o["vy"] = 0
            if o["out"] is None:
                o["b"] *= 1 - 1.0 * DT
                o["q"] += (1.1 + 0.25 * o["q"] + 0.9 * m.lv + 0.7 * o["b"]) * DT
                if o["q"] >= END:
                    x, y = at(o["s"], END); o["out"] = [x, y, o["s"] * 14.0, -100.0]
                    fx.splash(x, y + 4, 8, 140, 7, 0.7)
        def riders(s, q0, q1, last, front):
            for o in sorted([r for r in ride if r["out"] is None and r["s"] == s and q0 <= r["q"] < (q1 if not last else 99)], key=lambda r: r["q"]):
                x, y = at(s, o["q"])
                f = (1 if s * cos(o["q"]) > 0 else -1) * (-1 if o["who"] == "bear2" else 1)
                back = 0.82 if not front else 1.0
                rider(o["who"])(p, x, y + 6 - o["h"], 37 * mix(back, 1, 0.3), 0.32 * (1 if s * cos(o["q"]) > 0 else -1) * abs(cos(o["q"])), f)
                x1, y1 = at(s, o["q"] - 0.34); p.line([(x1 - 4, y1 - 6), (x1 - 4 + 3, y1 + 3)], 1.4, 0.8)
        def lines(s, q0, q1):
            for i in range(5):
                q = q0 + ((st["off"] + i * 0.71) % 1) * (q1 - q0 - 0.2)
                e = (i % 3 - 1) * 6
                p.line([(at(s, q + 0.045 * j)[0], at(s, q + 0.045 * j)[1] + e) for j in range(5)], 1.1, 0.6)
        def tower(p):
            p.poly([(CX - 18, 56), (CX + 18, 56), (CX + 18, 226), (CX - 18, 226)], 0.0); oval(p, CX, 226, 18, 6, 0, 2.2)
            p.poly([(CX - 17, 60), (CX + 17, 60), (CX + 17, 226), (CX - 17, 226)], 0.0)
            for e in (-18, 18): p.line([(CX + e, 56), (CX + e, 226)], 2.2)
            for i in range(9):
                y = 64 + (i * 20 + t * 9) % 176
                if y < 222: p.line([(CX - 17 + 3.4 * k, y + 13 - 13 * (k / 10) ** 1.2 + 2.5 * sin(pi * k / 10)) for k in range(11)], 1.4, 0.7)
        oval(p, CX, 236, 150, 28, WET, 2)
        for i in range(3): q = (t * 0.4 + i / 3) % 1; oval(p, CX, 230, 30 + 90 * q, 5 + 14 * q, None, 1.3, 0.7 * (1 - q))
        done = False
        for s, q0, q1, front, joint in parts:
            if front and not done: tower(p); done = True
            ribbon(p, s, q0, q1, joint); lines(s, q0, q1); riders(s, q0, q1, q1 >= END, front)
        for s in (-1, 1):                                  # the mouths
            x, y = at(s, END)
            for i in range(3): u = (t * 2.3 + i / 3) % 1; p.line([(x - s * (2 - 5 * i) - s * 4 * u, y + 8 + 14 * u), (x - s * (2 - 5 * i) - s * 7 * u, y + 16 + 14 * u)], 1.6, 0.9)
        # the little house on top
        p.poly([(CX - 21, 28), (CX + 21, 28), (CX + 21, 54), (CX - 21, 54)], 0.10, 2.2)
        for e in (-12, 12): p.poly([(CX + e - 5, 54)] + [(CX + e + 5 * cos(a), 41 + 6 * sin(a)) for a in [pi + pi * k / 8 for k in range(9)]] + [(CX + e + 5, 54)], 0, 1.8)
        oval(p, CX, 57, 22, 4, 0, 1.8)
        p.poly([(CX - 27, 29), (CX, 5), (CX + 27, 29), (CX, 33)], 0.22, 2.4)
        for o in ride:
            if o["out"]:
                q = o["out"]; q[3] += 330 * DT; q[0] += q[2] * DT; q[1] += q[3] * DT; o["spin"] += o["s"] * -7 * DT
                rider(o["who"])(p, q[0], q[1], 36, o["spin"], mid=0.5)
                if q[1] > 236 and not o.get("wet"): o["wet"] = True; fx.splash(q[0], 230, 7, 150, 7, 0.7); fx.ring(q[0], 230, 40, 0.22)
        ride[:] = [o for o in ride if not o["out"] or o["out"][1] < 270]
        twinkle(p, t, ((22, 24), (218, 22), (14, 122), (228, 126)))
        fx.draw(p)
    return draw


# 7 -----------------------------------------------------------------------------------------------------------------
def jets():
    """Five jets, low to high. A note's own goes up under whoever plays there, holds them up, and lets them down with a splash."""
    J = [dict(x=28, y=196, who="hat1"), dict(x=74, y=214, who="bear1"), dict(x=120, y=186, who="hcat"), dict(x=167, y=214, who="hat2"), dict(x=212, y=194, who="hat3")]
    for i, o in enumerate(J): o.update(h=0.0, v=0.0, off=-1.0, goal=0.0, jet=Spring(), wob=Spring(), i=i, dance=i * 1.3, air=False, spin=0.0, turn=0.0)
    fx, st = Fx(), dict(idle=1.0)
    shore = smooth([(2, 196), (20, 172), (62, 160), (120, 154), (178, 160), (222, 172), (240, 196), (228, 222), (190, 230), (150, 233), (120, 236), (86, 233), (48, 230), (12, 222)], closed=True)
    small = [(52, 176), (96, 170), (146, 172), (192, 178)]
    pops = [Spring() for _ in small]
    def crown(p, x, y, w, t, i):
        n = 8
        pts = []
        for k in range(n * 6 + 1):
            a = TAU * k / (n * 6)
            r = 0.80 + 0.30 * abs(cos((n * a + t * 3) / 2 + i)) ** 0.6 + 0.04 * sin(3 * a - t * 7)
            droop = 0.55 if sin(a) > 0 else 0.36
            pts.append((x + w * r * cos(a), y + w * droop * r * sin(a)))
        p.poly(pts, WET, 2)
    def column(p, x, y0, y1, w, t):
        h = y0 - y1
        L, R = [], []
        for k in range(13):
            u = k / 12
            q = w * (0.55 + 0.75 * u ** 2.4) * (1 + 0.06 * sin(u * 14 - t * 22))
            L.append((x - q, y0 - h * u)); R.append((x + q, y0 - h * u))
        p.poly(L + R[::-1], WET); p.line(L, 1.9); p.line(R, 1.9)
        for i in range(3):
            u = (t * 2.4 + i / 3) % 1
            if h > 12: p.line([(x + (i - 1) * w * 0.4, y0 - h * u), (x + (i - 1) * w * 0.4, y0 - h * min(1, u + 0.2))], 1.2, 0.8)
    def draw(p, m):
        t = m.t
        st["idle"] -= DT
        for k, v, mel, off in m.hits:
            i = clamp(int(up(k) * 5), 0, 4)
            o = J[i]
            o["off"] = max(o["off"], off, t + 0.35); o["goal"] = min(o["y"] - 64, 44 + (74 if mel else 46) * v + (14 if mel else 0))
            if not o["air"]: o["air"] = True; o["jet"].v = 240 + 160 * v; fx.splash(o["x"], o["y"], 5 + int(4 * v), 120 + 60 * v, 6, 0.6); fx.ring(o["x"], o["y"], 40, 0.36)
            else: o["jet"].v += 180 * v; fx.splash(o["x"], o["y"] - o["h"], 3, 90, 5, 0.5)
            o["wob"].v += random.choice((-1, 1)) * (2 + 2 * v); st["idle"] = 2.0
            pops[min(3, i)].v += 200 * v
            if mel: o["turn"] = TAU / 0.55 if o["h"] < 30 else 0; fx.add("notes", clamp(o["x"] + 24, 14, 226), 60, 0, -14, 8, 1.2)
        if st["idle"] < 0:
            st["idle"] = 1.5; o = random.choice(J)
            if not o["air"]: o.update(air=True, off=t + 0.7, goal=34); o["jet"].v = 200; fx.splash(o["x"], o["y"], 4, 100, 6, 0.5)
        p.poly(shore, WET * 0.8, 2.4)
        for i in range(8):
            u = (t * 0.25 + i * 0.37) % 1; x, y = 30 + (i * 53) % 184, 172 + (i * 23) % 50
            p.line([(x + 10 * u, y), (x + 12 + 10 * u, y)], 1.4, 0.6 * sin(pi * u))
        for i, ((x, y), s) in enumerate(zip(small, pops)):  # the little ones in between never stop
            h = 15 + 6 * sin(t * 2.3 + i * 1.7) + clamp(s.to(0, 1.6, 0.25), -8, 34)
            oval(p, x, y, 11, 3.6, None, 1.3, 0.8); column(p, x, y, y - h, 2.6, t + i); crown(p, x, y - h, 9, t, i)
        for o in sorted(J, key=lambda q: q["y"]):
            x, y = o["x"], o["y"]
            up_now = o["air"] and t < o["off"]
            j = max(0, o["jet"].to(o["goal"] + 4 * sin(t * 7 + o["i"]) if up_now else 0, 1.9 if up_now else 1.5, 0.34 if up_now else 0.9))
            j = min(j, y - 60)                              # nobody off the top
            o["spin"] += o["turn"] * DT
            if abs(o["spin"]) >= TAU: o["spin"], o["turn"] = 0.0, 0.0
            if up_now: o["h"], o["v"] = j, o["jet"].v
            elif o["air"]:
                o["v"] = min(o["v"], 60) - 420 * DT; o["h"] += o["v"] * DT
                if o["h"] <= 0:
                    o.update(h=0.0, v=0.0, air=False, spin=0.0, turn=0.0)
                    fx.splash(x, y, 9, 170, 7, 0.75); fx.ring(x, y + 1, 50, 0.36, 1.0); fx.ring(x, y + 1, 30, 0.36, 0.7)
            w = o["wob"].to(0, 1.3, 0.12)
            r = rider(o["who"])
            wd = dict(hcat=52, bear1=50).get(o["who"], 40)
            if j > 5:
                oval(p, x, y + 1, 17, 5.5, None, 1.6); column(p, x, y, y - j, 5.5, t); crown(p, x, y - j, 25 if o["air"] else 17, t, o["i"])
            if o["air"]:
                a = 0.10 * w + 0.12 * sin(t * 4 + o["i"]) + o["spin"]
                xx, yy = x + 3 * sin(t * 3 + o["i"]), y - o["h"] + 2
                if o["spin"]: r(p, xx, yy - 0.5 * wd * r.h / r.w, wd, a, mid=0.5)
                else: r(p, xx, yy, wd, a)
                if up_now and random.random() < 0.22: s = random.choice((-1, 1)); fx.add("drop", x + 22 * s, y - j, 50 * s, -30, 5, 0.6)
            else:                                           # paddling about, to the beat
                b = abs(sin(t * pi / 0.6 + o["dance"]))
                oval(p, x, y + 1, 21 + 2 * b, 6, None, 1.5, 0.9)
                r(p, x, y + 2 - 5 * b, wd, 0.09 * sin(t * pi / 0.6 + o["dance"]), sy=0.96 + 0.06 * b)
        twinkle(p, t, ((16, 22), (222, 26), (70, 14), (176, 12)))
        fx.draw(p)
    return draw


SCENES = [("vortex funnel", vortex, "bath"), ("half-pipe bowl", halfpipe, "otters"), ("tipping bucket", bucket, "house"), ("tube-stack waterfall", stack, "otters"), ("lazy river", river, "bath"), ("double helix", helix, "house"), ("splash-pad jets", jets, "otters")]


def go(n):
    random.seed(11)
    name, make, wav = SCENES[n]
    d = OUT / f"{n}"
    d.mkdir(parents=True, exist_ok=True)
    draw, m, count, pal = make(), Music(), int(FPS * SECS), palette(PINK)
    for f in range(count):
        p = Page()
        m.at(f)
        draw(p, m)
        im = p.im.resize((240, 240), Image.BOX)
        q = Image.frombytes("P", im.size, im.tobytes())
        q.putpalette(pal)
        q.convert("RGB").save(d / f"f{f:04d}.png", compress_level=1)
    r = subprocess.run(["build/mock/cute/mux", str(d), str(count), str(FPS), f"build/mock/calm/{wav}.wav", str(NEW / f"{n + 1} {name}.mp4")], capture_output=True, text=True)
    return r.stdout.strip() or r.stderr[-300:]


def safe(n):
    try: return go(n)
    except Exception:
        import traceback
        return f"{n + 1}: " + "".join(traceback.format_exc().splitlines(True)[-5:])


if __name__ == "__main__":
    NEW.mkdir(parents=True, exist_ok=True)
    with ProcessPoolExecutor(5) as ex:
        print(*ex.map(safe, [int(a) - 1 for a in sys.argv[1:]] or range(len(SCENES))), sep="\n")
