"""The ten characters of a reference sheet, traced from it, pink line on black, and moved by the music.
sheet10.py SHEET.jpeg [NUMBER...]. Places on the sheet are in thirds of its pixels, from each panel's corner."""
import math
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as nd
sys.path.insert(0, str(Path(__file__).parent))
from calm import EV, FPS, SECS

OUT, NEW = Path("build/mock/sheet10-work"), Path("build/mock/sheet-ten")
PINK, DT, U = (255, 150, 190), 1 / FPS, 5
XS, YS = (26, 288, 550, 812, 1074), (168, 478)
SHEET = None


def step(a, b, x):
    x = np.clip((x - a) / (b - a), 0, 1)
    return x * x * (3 - 2 * x)


class Cut:
    """A piece of panel n inside box: its lines and flat greys, turned over, and what it covers."""
    def __init__(self, n, box, erase=(), only=None, holes=(), all_=False, only_dark=None, leak=0.24):
        x0, y0, x1, y1 = box
        ox, oy = XS[n % 5], YS[n // 5]
        g = SHEET.crop((ox + x0 // 3, oy + y0 // 3, ox + x1 // 3, oy + y1 // 3))
        self.x0, self.y0 = x0 // 3 * 3, y0 // 3 * 3
        w, h = g.size
        v = 1 - np.asarray(g.resize((w * U, h * U), Image.BICUBIC), np.float32) / 255
        v = np.clip((nd.gaussian_filter(v, U * 0.28) - 0.02) / 0.90, 0, 1)
        k = int(U * 4.4) | 1
        yy, xx = np.mgrid[:k, :k] - k // 2
        under = nd.grey_opening(v, footprint=yy * yy + xx * xx <= (k / 2) ** 2)
        line = np.maximum(step(0.32, 0.62, (v - under) / np.maximum(1 - under, 0.05)), step(0.68, 0.80, v))
        free = 1.0 - nd.grey_dilation(line > 0.02, size=(U, U))             # the greys, from where no line is near
        grey = nd.gaussian_filter(v * free, U * 0.8) / np.maximum(nd.gaussian_filter(free, U * 0.8), 1e-4)
        ink = np.maximum(line, np.clip(grey - 0.06, 0, 0.6) * 0.85)

        def area(p):
            m = Image.new("L", (w * U, h * U))
            ImageDraw.Draw(m).polygon([((x - self.x0) / 3 * U, (y - self.y0) / 3 * U) for x, y in p], fill=1)
            return np.asarray(m, bool)
        gone = np.zeros(v.shape, bool)
        for p in erase:
            gone |= area(p)
        if only:
            keep = area(only)
            if only_dark:
                keep |= area(only_dark) & (v > 0.6)
            gone |= ~keep
        out = (v < leak) | gone
        lab, _ = nd.label(np.pad(out, 1, constant_values=True))
        bg = lab == lab[0, 0]
        for x, y in holes:
            bg |= lab == lab[int((y - self.y0) / 3 * U) + 1, int((x - self.x0) / 3 * U) + 1]
        on = ~bg[1:-1, 1:-1] & ~gone
        lab, c = nd.label(on)
        size = np.bincount(lab.ravel(), minlength=c + 1)
        size[0] = 0
        on = (size > ((700 if all_ is True else all_) if all_ else max(size.max(), 2) - 1))[lab]
        a = np.clip(nd.gaussian_filter(on.astype(np.float32), 1.0) * 2 - 0.5, 0, 1)
        self.ink = Image.fromarray((ink * 255).astype(np.uint8))
        self.alpha = Image.fromarray((a * 255).astype(np.uint8))


class Page:
    def __init__(self):
        self.im = Image.new("L", (480, 480))
        self.d = ImageDraw.Draw(self.im)

    def put(self, c, at, x, y, s, rot=0.0, sx=1.0, sy=1.0, dim=1.0):
        """The cut's point `at` goes to (x, y) on the screen; s: screen pixels to a third of a sheet pixel."""
        ca, sa = math.cos(rot), math.sin(rot)
        m = np.array([[ca * sx, -sa * sy], [sa * sx, ca * sy]]) * s * 2 * 3 / U
        px, py = (at[0] - c.x0) / 3 * U, (at[1] - c.y0) / 3 * U
        w, h = c.ink.size
        q = np.array([[0, 0], [w, 0], [0, h], [w, h]], float) - (px, py)
        q = q @ m.T + (2 * x, 2 * y)
        x0, y0 = np.floor(np.maximum(q.min(0), 0)).astype(int)
        x1, y1 = np.ceil(np.minimum(q.max(0), 480)).astype(int)
        if x1 <= x0 or y1 <= y0:
            return
        i = np.linalg.inv(m)
        o = i @ np.array([x0 - 2 * x, y0 - 2 * y]) + (px, py)
        aff = (i[0, 0], i[0, 1], o[0], i[1, 0], i[1, 1], o[1])
        size = (int(x1 - x0), int(y1 - y0))
        ink = c.ink.transform(size, Image.AFFINE, aff, Image.BILINEAR)
        al = c.alpha.transform(size, Image.AFFINE, aff, Image.BILINEAR)
        if dim < 1:
            ink = ink.point(lambda p: int(p * max(dim, 0)))
        self.im.paste(ink, (int(x0), int(y0)), al)

    def line(self, p, w, l=1.0):
        q = [(2 * x, 2 * y) for x, y in p]
        self.d.line(q, fill=int(255 * l), width=max(1, round(2 * w)), joint="curve")
        r = w
        for x, y in (q[0], q[-1]):
            self.d.ellipse((x - r, y - r, x + r, y + r), fill=int(255 * l))

    def poly(self, p, l, w=0.0):
        self.d.polygon([(2 * x, 2 * y) for x, y in p], fill=int(255 * l))
        if w:
            self.line(list(p) + [p[0]], w)

    def disc(self, x, y, r, l, w=0.0):
        self.d.ellipse((2 * (x - r), 2 * (y - r), 2 * (x + r), 2 * (y + r)), fill=int(255 * l), outline=255 if w else None, width=round(2 * w))

    def arcs(self, x, y, r, a0, a1, l, n=2):
        for i in range(n):
            q = r + 7 * i
            self.line([(x + q * math.cos(a0 + (a1 - a0) * k / 10), y + q * math.sin(a0 + (a1 - a0) * k / 10)) for k in range(11)], 1.7, l)


class Spring:
    def __init__(self, x=0.0): self.x, self.v = x, 0.0
    def to(self, x, f, z):
        for _ in range(4):
            w = 2 * math.pi * f
            self.v += ((x - self.x) * w * w - 2 * z * w * self.v) * DT / 4
            self.x += self.v * DT / 4
        return self.x


class Music:
    def __init__(self): self.t, self.hits, self.lv, self.key, self.since, self.vel, self.n = 0, [], 0, 60, 9, 0, 0
    def at(self, f):
        self.t = f * DT
        self.hits = [e for e in EV if self.t - DT < e[0] <= self.t]
        self.lv, self.since = 0, self.since + DT
        for t, k, v, l, m in EV:
            u = self.t - t
            if 0 <= u < l + 0.6:
                self.lv = max(self.lv, v / 127 * math.exp(-u / 3) * (1 if u < l else 1 - (u - l) / 0.6))
        for t, k, v, l, m in self.hits:
            if m or self.since > 0.12:
                self.since, self.key, self.vel, self.n = 0, k, v / 127, self.n + 1
        self.hit = self.since == 0
        self.on = self.lv > 0.10
        self.up = min(1, max(0, (self.key - 34) / 44))


class Notes:
    """The sheet's own two notes: one floats up from each thing played."""
    def __init__(self):
        self.a, self.b, self.on = Cut(0, (640, 235, 706, 315)), Cut(0, (616, 435, 700, 515)), []
    def run(self, p, m, x, y):
        if m.hit:
            self.on = self.on[-1:] + [[x + (11 if m.n % 2 else -11), y, 1.0, m.n]]
        for o in self.on:
            o[1] -= 24 * DT
            o[2] -= 0.7 * DT
            if o[2] > 0:
                c, at = ((self.a, (673, 275)), (self.b, (658, 475)))[o[3] % 2]
                p.put(c, at, o[0] + 4 * math.sin(m.t * 3 + o[3]), o[1], 0.42, dim=min(1, 2.5 * o[2]))


def bunny():
    sit = Cut(0, (24, 135, 356, 612))
    fly = Cut(0, (425, 110, 672, 488))
    tramp = Cut(0, (370, 535, 700, 716))
    star, star2 = Cut(0, (372, 180, 442, 250)), Cut(0, (362, 350, 418, 404))
    notes, h, v, s, air, cam = Notes(), 0.0, 0.0, 0.43, False, Spring()
    sq = Spring()
    def draw(p, m):
        nonlocal h, v, air
        if m.hit:
            v, air = math.sqrt(2 * 300 * max(8, 20 + 32 * (0.6 * m.up + 0.4 * m.vel) - h)), True
        if air:
            v -= 300 * DT
            h += v * DT
            if h <= 0:
                h, sq.v = 0, -1.6
                if m.on and v < -60: v *= -0.72
                else: air = False
        c = cam.to(0.62 * h, 5, 1)
        y = 238 + c
        if not air:
            p.put(sit, (190, 602), 120, y, s, sy=1 + sq.to(0, 5, 0.3) * 0.5)
        else:
            sq.to(0, 5, 0.3)
            p.put(tramp, (535, 712), 120, y, s)
            my = y - (712 - 588) * s
            if h > 12:
                for i in (-1, 0, 1):
                    p.line([(120 + 11 * i, my - h + 7), (120 + 11 * i, my - h + 7 + min(h - 8, 26) + (4 if i == 0 else 0))], 1.5)
            p.put(fly, (530, 480), 121, my - h + 2, s, rot=0.05 * math.sin(m.t * 5))
            if m.since < 0.9:
                d = min(1, 2.4 * (0.9 - m.since))
                p.put(star, (407, 215), 36, 74, s, rot=0.2 * math.sin(m.t * 2), dim=d)
                p.put(star2, (390, 377), 28, 142, s, rot=-0.2 * math.sin(m.t * 2), dim=d)
        notes.run(p, m, 206, 96)
    return draw


def puppy():
    dog = Cut(1, (36, 165, 304, 494))
    burst = Cut(1, (442, 260, 704, 535), erase=[[(320, 370), (470, 370), (520, 390), (560, 430), (575, 470), (600, 480), (600, 540), (320, 540)], [(486, 345), (512, 345), (512, 400), (486, 400)]], all_=True)
    s, r, pop, notes, bounce = 0.66, Spring(17), [9.0, 0, 0, 0], Notes(), Spring()
    ax, ay = 10 - 40 * s, 238 - 484 * s
    def draw(p, m):
        mx, my = ax + 222 * s, ay + 318 * s
        if m.hit:
            pop[:] = [0.0, mx + (r.x + 8) * 0.62, my + (r.x + 8) * 0.42, r.x]
            r.x, r.v = 17, 60 * m.vel
            bounce.v = -0.5
        pop[0] += DT
        r.to(27 + 36 * m.lv if m.on else 17, 0.9, 0.9)
        p.put(dog, (160, 484), ax + 160 * s, 238, s, sy=1 + bounce.to(0, 5, 0.3))
        R = r.x + 8
        if R > 26.5:
            x, y = mx + (R - 25) * 0.62 + 10, my + (R - 25) * 0.42 + 6
            x = min(x, 237 - R)
            p.disc(x, y, R, 0.15, 2.6)
            p.line([(x + R * 0.68 * math.cos(a / 10), y + R * 0.68 * math.sin(a / 10)) for a in range(33, 43)], R * 0.09, 0)
            p.arcs(x, y, R * 0.80, 0.4, 1.3, 0.36, 1)
        if pop[0] < 0.55:
            u = pop[0] / 0.55
            p.put(burst, (500, 420), pop[1] + 8, pop[2] - 4, 0.36 + 0.36 * u ** 0.5, dim=min(1, 2.4 * (1 - u)))
            p.arcs(pop[1], pop[2], pop[3] * 0.9 + 14 * u, 0.3, 1.2, 1 - u)
        notes.run(p, m, 212, 60)
    return draw


def hamster():
    idle, ride = Cut(2, (76, 175, 306, 704)), Cut(2, (418, 210, 654, 575), leak=0.20)
    s, h, v, air, notes, sq = 0.41, 0.0, 0.0, False, Notes(), Spring()
    def draw(p, m):
        nonlocal h, v, air
        if m.hit:
            v, air, sq.x = math.sqrt(2 * 340 * max(6, 10 + 32 * (0.6 * m.up + 0.4 * m.vel) - h)), True, -0.5
        if air:
            v -= 340 * DT
            h += v * DT
            if h <= 0:
                h, sq.x, sq.v = 0, -0.5, 0
                if m.on and v < -40: v *= -0.84
                else: air = False
        q = sq.to(0, 6, 0.25)
        g = 236
        if not air:
            p.put(idle, (190, 700), 120, g, s, sy=1 + 0.10 * q)
        else:
            a = 0.05 * math.sin(m.t * 6)
            top = g - h - (47 + 22 * q)                    # the footrest: on the spring, over the ground
            f = g - h
            p.line([(120, f), (120, top)], 4)
            for i in range(5):                             # the coils, as they are drawn on the sheet
                y = f - 6 - (f - 9 - top) * (i + 0.4) / 5
                p.d.ellipse((2 * 109, 2 * (y - 4), 2 * 131, 2 * (y + 4)), outline=255, width=5)
            p.put(ride, (524, 566), 120, top + 2, s, rot=a)
            if m.since < 0.5:
                d = 1 - m.since * 2
                p.arcs(120, top - 58, 66, 0.15, 0.6, d)
                p.arcs(120, top - 58, 66, math.pi - 0.45, math.pi, d)
        notes.run(p, m, 212 if m.n % 2 else 30, 74)
    return draw


def pandas():
    left = Cut(3, (96, 465, 290, 702), only=[(96, 465), (290, 465), (290, 636), (96, 683)], only_dark=[(165, 625), (249, 640), (249, 694), (215, 694), (165, 672)], all_=True)
    glad = Cut(3, (448, 385, 624, 622), only=[(448, 385), (624, 385), (624, 556), (448, 598)], only_dark=[(515, 540), (590, 540), (562, 600), (540, 618), (515, 610)], all_=True)
    calm = Cut(3, (450, 30, 624, 264), only=[(450, 30), (624, 30), (624, 202), (450, 233)], only_dark=[(505, 185), (590, 185), (562, 235), (540, 262), (505, 252)], all_=True)
    stand = Cut(3, (318, 596, 440, 712), only=[(322, 712), (352, 620), (364, 600), (394, 600), (406, 620), (438, 712)])
    star, star2 = Cut(3, (370, 448, 424, 502)), Cut(3, (616, 466, 672, 526))
    s, a, notes, hop = 0.52, Spring(-0.22), Notes(), [0.0, 0.0]
    vy = [0.0, 0.0]
    side = 1
    def draw(p, m):
        nonlocal side
        if m.hit:
            side = -side
            i = 1 if side > 0 else 0
            vy[i] = 60 + 60 * m.vel
        ang = a.to(-0.22 * side if m.on else -0.20, 1.5, 0.45)
        px, py, L = 120, 184, 114
        ca, sa = math.cos(ang), math.sin(ang)
        at = lambda u, w: (px + u * ca - w * sa, py + u * sa + w * ca)
        p.poly([at(-L, -6), at(L, -6), at(L, 6), at(-L, 6)], 0.15, 2.4)
        p.put(stand, (380, 640), px, py + 3, s)
        for i, u in ((0, -78), (1, 78)):
            vy[i] -= 330 * DT
            hop[i] = max(0, hop[i] + vy[i] * DT)
            x, y = at(u, -5)
            if i == 0: p.put(left, (208, 662), x + 2, y + 4 - hop[i], s, rot=(ang + 0.245) * 0.55)
            else: p.put(glad if m.on else calm, (540, 578) if m.on else (535, 222), x, y + 3 - hop[i], s, rot=(ang + 0.245) * 0.55)
        if m.since < 0.8:
            d = min(1, 2.4 * (0.8 - m.since))
            p.put(star, (397, 475), 96, 84, s, rot=0.2 * math.sin(m.t * 2), dim=d)
            p.put(star2, (644, 496), 146, 72, s * 0.8, rot=-0.2 * math.sin(m.t * 2), dim=d)
        notes.run(p, m, 120, 56)
    return draw


def pudding():
    idle, glad = Cut(4, (30, 100, 396, 366)), Cut(4, (292, 416, 696, 706))
    a, q, notes = Spring(), Spring(), Notes()
    def draw(p, m):
        if m.hit:
            a.v += (1 if m.n % 2 else -1) * (170 + 330 * m.vel)
            q.v -= 1.5 + 1.8 * m.vel
        w, z = a.to(0, 2.7, 0.10), q.to(0, 3.4, 0.16)
        s = 0.66 if not m.on else 0.595
        c, at, seat = (glad, (494, 700), 0) if m.on else (idle, (212, 358), 0)
        lay = Page()
        lay.put(c, at, 120, 214, s)
        im, base = np.asarray(lay.im), 2 * 178
        out = np.zeros_like(im)
        for y in range(480):                          # each row leans as far as it is high: a jelly on a plate that stays
            u = max(0, (base - y) / 260)
            src = base - (base - y) / (1 + 0.16 * max(-1, min(1, z))) if y < base else y
            if 0 <= src < 480:
                d = int(2 * w * u ** 1.4 - 1.3 * w * u * u * math.sin(3 * u))
                out[y] = np.roll(im[int(src)], d)
        p.im.paste(Image.fromarray(out))
        if m.on and m.since < 0.9:
            d = min(1, 1.8 * (0.9 - m.since))
            p.arcs(120, 120, 98, -0.35, 0.15, d)
            p.arcs(120, 120, 98, math.pi - 0.15, math.pi + 0.35, d)
        notes.run(p, m, 204, 44)
    return draw


def canopy(p, x, y, s, tilt, spin):
    """Its umbrella, turning: eight panels, white and grey by turns, seen from the side. (x, y): under the knob, at the rim."""
    W, H = 144 * s, 100 * s
    ca, sa = math.cos(tilt), math.sin(tilt)
    at = lambda u, v: (x + u * ca - v * sa, y + u * sa + v * ca)
    rib = lambda f: [(W * math.sin(f) * math.sin(k / 10 * math.pi / 2), -H * math.cos(k / 10 * math.pi / 2) + 9 * s * math.cos(f) * k / 10) for k in range(11)]
    for i in range(8):
        f0, f1 = spin + i * math.pi / 4, spin + (i + 1) * math.pi / 4
        c0 = (f0 + math.pi) % (2 * math.pi) - math.pi
        c1 = c0 + math.pi / 4
        if c1 < -math.pi / 2 or c0 > math.pi / 2:
            continue
        c0, c1 = max(c0, -math.pi / 2), min(c1, math.pi / 2)
        a, b = rib(c0), rib(c1)
        lo = [(a[-1][0] + (b[-1][0] - a[-1][0]) * k / 8, a[-1][1] + (b[-1][1] - a[-1][1]) * k / 8 - 13 * s * math.sin(math.pi * k / 8) * min(1, abs(b[-1][0] - a[-1][0]) / (60 * s))) for k in range(9)]
        p.poly([at(*q) for q in a + lo + b[::-1]], 0.30 if i % 2 else 0, 2.2)
    p.line([at(0, -H - 14 * s), at(0, -H)], 4.4 * s * 2)


def frog():
    idle = Cut(5, (66, 243, 290, 548))
    step_ = Cut(5, (306, 416, 556, 706), erase=[[(520, 410), (560, 410), (560, 520), (529, 520), (520, 500)]])
    s, spin, w, h, v, notes, drops = 0.51, 0.39, 0.0, 0.0, 0.0, Notes(), []
    lean = Spring()
    def draw(p, m):
        nonlocal spin, w, h, v
        if m.hit:
            w += 2.2 + 5 * m.vel
            v = 40 + 25 * m.vel
            for i in range(5):
                f = -math.pi * (i + 0.5) / 5
                drops.append([134 + 84 * math.cos(f), 76 + 30 * math.sin(f), 95 * math.cos(f), 70 * math.sin(f) - 20, 1.0])
        w += ((1.4 * m.lv if m.on else 0) - w) * DT * 1.1
        spin += w * DT
        v -= 300 * DT
        h = max(0, h + v * DT)
        k = lean.to(1 if m.on else 0, 4, 0.6)
        if not m.on:
            fx, fy = 104, 234
            hx, hy = fx + (244 - 165) * s, fy - (540 - 372) * s
            p.line([(hx, hy), (hx, hy - 78)], 5.4); p.line([(hx, hy), (hx, hy - 78)], 1.8, 0)
            canopy(p, hx, hy - 128 * s, s, 0, spin)
            p.put(idle, (165, 540), fx, fy, s)
        else:
            fx, fy = 96, 234 - h
            hx, hy = fx + (516 - 445) * s, fy - (700 - 532) * s
            t = 0.26 * k + 0.03 * math.sin(m.t * 5)
            cx, cy = hx + math.sin(t) * 122 * s, hy - math.cos(t) * 122 * s
            p.line([(hx, hy), (cx + 40 * math.sin(t), cy - 40 * math.cos(t))], 5.4); p.line([(hx, hy), (cx + 40 * math.sin(t), cy - 40 * math.cos(t))], 1.8, 0)
            canopy(p, cx, cy, s, t, spin)
            p.put(step_, (445, 700), fx, fy, s)
            if w > 1.6:
                d = min(1, (w - 1.6) * 0.6)
                p.arcs(cx - 6, cy + 4, 74, 0.55, 1.05, d)
        for o in drops:
            o[3] += 190 * DT; o[0] += o[2] * DT; o[1] += o[3] * DT; o[4] -= 1.1 * DT
            if o[4] > 0:
                x, y, r = o[0], o[1], 3.4
                p.poly([(x, y - 9), (x + r, y - 1), (x + r * 0.7, y + 3), (x, y + 4.4), (x - r * 0.7, y + 3), (x - r, y - 1)], 0.15, 1.5)
        del drops[:-30]
        notes.run(p, m, 22, 92)
    return draw


def kitten():
    cat = Cut(6, (26, 135, 352, 524), erase=[[(262, 398), (372, 398), (372, 510), (262, 510)], [(313, 346), (326, 346), (326, 410), (313, 410)]])
    yo = Cut(6, (490, 552, 640, 690), erase=[[(556, 540), (576, 540), (576, 560), (556, 560)]])
    disc = Cut(6, (528, 564, 634, 676))
    tw = Cut(6, (606, 455, 670, 530))
    s, y, a, notes, b = 0.50, Spring(152.0), 0.0, Notes(), Spring()
    mask = Image.new("L", disc.alpha.size)
    cx, cy, r = (580 - disc.x0) / 3 * U, (620 - disc.y0) / 3 * U, 40 / 3 * U
    ImageDraw.Draw(mask).ellipse((cx - r, cy - r, cx + r, cy + r), fill=255)
    disc.alpha = mask
    def draw(p, m):
        nonlocal a
        ox, oy = 14 - 32 * s, 206 - 515 * s
        if m.hit:
            y.v += 150 + 220 * m.vel
            b.v += 0.35
        z = b.to(0, 5, 0.3)
        hx, hy = ox + 318 * s, oy + 330 * s
        yy = min(y.to(212 - 22 * m.up if m.on else hy + 40, 2.6 if m.on else 1.3, 0.5 if m.on else 0.85), 214)
        a += DT * (13 * m.lv if m.on else 0)
        p.line([(hx, hy + 6), (hx + 12, yy - 20)], 1.7)
        p.put(cat, (170, 515), ox + 170 * s, 206, s, sy=1 - 0.6 * z)
        p.line([(hx, hy + 2), (hx + 1, hy + 14)], 1.7)
        p.put(yo, (565, 620), hx + 12, yy, 0.38)
        p.put(disc, (580, 620), hx + 12 + 15 * 0.38, yy, 0.38, rot=a)
        if m.on and m.since < 0.8:
            d = min(1, 2 * (0.8 - m.since))
            p.arcs(hx + 14, yy, 33, -0.35, 0.35, d)
            p.put(tw, (638, 492), 222, yy - 52, 0.42, dim=d)
            p.put(tw, (638, 492), 128, min(yy + 20, 224), 0.26, dim=d)
        notes.run(p, m, 212, 66)
    return draw


def popcorn():
    idle = Cut(7, (56, 170, 312, 530))
    glad = Cut(7, (394, 392, 634, 716))
    pa, pb = Cut(7, (362, 266, 486, 388)), Cut(7, (556, 210, 680, 332))
    ta, tb = Cut(7, (448, 196, 564, 272), all_=60), Cut(7, (588, 366, 704, 440), all_=60)
    s, notes, up, sq, side = 0.52, Notes(), [], Spring(), 1
    def draw(p, m):
        nonlocal side
        if m.hit:
            side = -side
            up.append([120 + 10 * side, 118.0, side * (34 + 50 * m.vel), -(108 + 50 * m.up + 40 * m.vel), 0.0, m.n])
            sq.v -= 1.6
        z = sq.to(0, 5, 0.25)
        for o in up:
            o[3] += 210 * DT; o[0] += o[2] * DT; o[1] += o[3] * DT; o[4] += DT
            if o[4] < 1.8:
                c, at = ((pa, (424, 326)), (pb, (618, 270)))[o[5] % 2]
                p.put(c, at, min(212, max(28, o[0])), o[1], s * min(1, 0.4 + 5 * o[4]), rot=0.5 * math.sin(o[4] * 3) * (1 if o[2] > 0 else -1))
        del up[:-5]
        if m.on:
            p.put(glad, (514, 708), 120, 236, s * 1.05, sy=1 + 0.35 * z, sx=1 - 0.2 * z)
            if m.since < 0.45:
                c, at, x, y = (ta, (506, 234), 34, 132) if m.n % 2 else (tb, (646, 402), 207, 132)
                p.put(c, at, x, y, s * 1.05, dim=min(1, 3 * (0.45 - m.since) * 2))
        else:
            p.put(idle, (180, 506), 120, 232, s * 1.05, sy=1 + 0.35 * z)
        notes.run(p, m, 210, 204)
    return draw


def mouse():
    wheel_box = [(255, 268), (262, 257), (281, 238), (275, 180), (284, 140), (300, 138), (326, 180), (410, 160), (410, 196), (372, 250), (376, 300), (356, 300), (330, 266), (300, 274), (262, 276)]
    body = Cut(8, (24, 165, 334, 512), erase=[wheel_box, [(262, 257), (290, 236), (410, 130), (410, 262), (262, 268)]])
    wheel = Cut(8, (252, 138, 412, 304), only=wheel_box)
    s, a, w, notes, b = 0.62, 0.0, 0.0, Notes(), Spring()
    def draw(p, m):
        nonlocal a, w
        if m.hit:
            w += 3 + 7 * m.vel
            b.v += 0.3
        w += ((3 * m.lv if m.on else 0) - w) * DT * 1.0
        a += w * DT
        ox, oy = 6 - 30 * s, 236 - 505 * s
        z = b.to(0, 5, 0.3)
        hx, hy = ox + 328 * s, oy + 222 * s
        q = [(ox + 290 * s, oy + 350 * s), (hx, hy)]
        p.line(q, 7); p.line(q, 2.6, 0)
        p.put(body, (180, 505), ox + 180 * s, 236, s, sy=1 - 0.5 * z)
        p.put(wheel, (328, 222), hx, hy, s, rot=a)
        if w > 2.5:
            d = min(1, (w - 2.5) * 0.4)
            for k in (-1.35, -0.35, 0.65):
                p.arcs(hx, hy, 53, k, k + 0.6, d, 1)
        notes.run(p, m, 210, 176)
    return draw


def squirrel():
    tree = Cut(9, (8, 40, 440, 730), only=[(8, 98), (40, 98), (150, 86), (200, 40), (440, 40), (440, 172), (300, 172), (276, 134), (110, 164), (62, 200), (43, 240), (41, 560), (84, 680), (130, 730), (8, 730)], all_=True, leak=0.12)
    sit = Cut(9, (36, 266, 306, 534))
    glad = Cut(9, (318, 396, 660, 682))
    ac, ac2, tw = Cut(9, (606, 290, 680, 380)), Cut(9, (654, 380, 712, 452)), Cut(9, (552, 325, 594, 378))
    s, a, v, notes = 0.52, 0.0, 0.0, Notes()
    ropes = lambda p, q, r: (p.line([q, r], 3.6), [p.line([(q[0] + (r[0] - q[0]) * k / 40 - 1, q[1] + (r[1] - q[1]) * k / 40 - 1), (q[0] + (r[0] - q[0]) * k / 40 + 1, q[1] + (r[1] - q[1]) * k / 40 + 1)], 0.8, 0) for k in range(1, 40)])
    def draw(p, m):
        nonlocal a, v
        if m.hit:
            v += (1 if (v >= 0 if abs(a) < 0.12 else a < 0) else -1) * (0.22 + 0.50 * m.vel)
        v += (-6.5 * a - (0.35 if m.on else 1.4) * v) * DT
        a += v * DT
        if not -0.24 < a < 0.44:
            a, v = max(-0.24, min(0.44, a)), 0.0
        px, py, L = 98, 22, 186
        p.put(tree, (8, 40), 0, -14, s)
        x, y = px + L * math.sin(a), py + L * math.cos(a)
        at = lambda u, w: (x + u * math.cos(a) + w * math.sin(a), y - u * math.sin(a) + w * math.cos(a))
        for u in (-34, 34):
            ropes(p, (px + u, 40), at(u, -52 if not m.on else -40))
        if m.on: p.put(glad, (560, 640), *at(0, 6), s, rot=-a + 0.36)
        else: p.put(sit, (196, 505), *at(0, 6), s, rot=-a)
        if m.since < 0.8 and m.vel > 0.6:
            d, u = min(1, 2 * (0.8 - m.since)), m.since
            p.put(ac, (642, 335), 206, 104 - 40 * u + 90 * u * u, s, rot=u, dim=d)
            p.put(tw, (573, 351), 184, 82, s * 0.9, dim=d)
        notes.run(p, m, 218, 90)
    return draw


SCENES = [("trampoline bunny", bunny, "bath"), ("bubble-gum puppy", puppy, "house"), ("pogo hamster", hamster, "bath"), ("seesaw pandas", pandas, "otters"), ("jiggly pudding", pudding, "house"),
          ("umbrella frog", frog, "otters"), ("yo-yo kitten", kitten, "house"), ("popcorn", popcorn, "bath"), ("pinwheel mouse", mouse, "otters"), ("swing squirrel", squirrel, "otters")]


def palette(k):                                  # build_palette in core/ui.c
    p = []
    for i in range(256):
        v = i / 255 + ((i / 255) ** 0.5 - i / 255) * 0.3
        p += [round(int(c * v * top / 255 + 0.5) * 255 / top) for c, top in zip(k, (31, 63, 31))]
    return p


def go(job):
    global SHEET
    n, sheet = job
    SHEET = Image.open(sheet).convert("L")
    name, make, wav = SCENES[n]
    d = OUT / f"{n}"
    d.mkdir(parents=True, exist_ok=True)
    draw, m, count, pal = make(), Music(), int(FPS * SECS), palette(PINK)
    look, strip = (24, 159, 396, 505), Image.new("RGB", (4 * 244, 240))
    for f in range(count):
        p = Page()
        m.at(f)
        draw(p, m)
        im = p.im.resize((240, 240), Image.BOX)
        q = Image.frombytes("P", im.size, im.tobytes())
        q.putpalette(pal)
        q = q.convert("RGB")
        q.save(d / f"f{f:04d}.png", compress_level=1)
        if f in look:
            strip.paste(q, (look.index(f) * 244, 0))
    strip.save(OUT / f"{n}.png")
    r = subprocess.run(["build/mock/cute/mux", str(d), str(count), str(FPS), f"build/mock/calm/{wav}.wav", str(NEW / f"{n + 1:02d} {name}.mp4")], capture_output=True, text=True)
    return r.stdout.strip() or r.stderr[-300:]


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    NEW.mkdir(parents=True, exist_ok=True)
    with ProcessPoolExecutor(5) as ex:
        print(*ex.map(go, [(int(a) - 1, sys.argv[1]) for a in sys.argv[2:]] or [(n, sys.argv[1]) for n in range(10)]), sep="\n")
