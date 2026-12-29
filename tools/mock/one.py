"""One big character at a time: the eight of the fourth reference sheet, both of its poses traced, and only the parts that
move. Places are in the sheet's own pixels. one.py [NUMBER...]"""
import math
import random
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from PIL import Image, ImageDraw
sys.path.insert(0, str(Path(__file__).parent))
import sheet10 as old
from calm import FPS, SECS
from park import Music, clamp, mix, smooth, up
from sheet10 import DT, PINK, Page, Spring, palette

OUT, NEW = Path("build/mock/one-work"), Path("build/mock/one-big")
SHEET = Path.home() / "Downloads/Gemini_Generated_Image_a1e3b25a3937088b.jpeg"
TAU, sin, cos, pi = 2 * math.pi, math.sin, math.cos, math.pi


def box(x0, y0, x1, y1): return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


class Art:
    """A traced piece; eyes: where to shut them for a blink, as (x, y, how big)."""
    def __init__(self, outline, erase=(), eyes=(), leak=0.24, all_=False, holes=()):
        z = lambda q: [(3 * x, 3 * y) for x, y in q]
        keep = getattr(old, "SHEET", None), old.XS, old.YS
        old.SHEET, old.XS, old.YS = Image.open(SHEET).convert("L"), [0] * 5, [0] * 2
        xs, ys = [x for x, _ in outline], [y for _, y in outline]
        b = (3 * int(min(xs) - 3), 3 * int(min(ys) - 3), 3 * int(max(xs) + 4), 3 * int(max(ys) + 4))
        self.c = old.Cut(0, b, only=z(outline), erase=[z(e) for e in erase], leak=leak, all_=all_, holes=z(holes))
        old.SHEET, old.XS, old.YS = keep
        self.shut = None
        if eyes:
            import copy
            self.shut, U = copy.copy(self.c), old.U
            im = self.c.ink.copy(); d = ImageDraw.Draw(im)
            for x, y, r in eyes:
                X, Y, R = (x - self.c.x0 / 3) * U, (y - self.c.y0 / 3) * U, r * U
                d.ellipse((X - R, Y - R * 1.15, X + R, Y + R * 1.15), fill=im.getpixel((int(X), int(Y - R * 1.5))))
                d.arc((X - R, Y - R * 0.9, X + R, Y + R * 0.7), 15, 165, fill=255, width=int(2.0 * U))
            self.shut.ink = im


class Pose:
    """Where the sheet is just now: its point a at the screen's X, Y; S: screen pixels to one of its own."""
    def __init__(self, a, X, Y, S, rot=0.0, sx=1.0, sy=1.0): self.a, self.X, self.Y, self.S, self.rot, self.sx, self.sy = a, X, Y, S, rot, sx, sy
    def pt(self, x, y):
        u, v = (x - self.a[0]) * self.S * self.sx, (y - self.a[1]) * self.S * self.sy
        return self.X + u * cos(self.rot) - v * sin(self.rot), self.Y + u * sin(self.rot) + v * cos(self.rot)
    def put(self, p, art, blink=False, dim=1.0): p.put(art.shut if blink and art.shut else art.c, (3 * self.a[0], 3 * self.a[1]), self.X, self.Y, self.S / 3, self.rot, self.sx, self.sy, dim)
    def oval(self, x, y, a, b, a0=0.0, a1=TAU, n=48): return [self.pt(x + a * cos(a0 + (a1 - a0) * k / n), y + b * sin(a0 + (a1 - a0) * k / n)) for k in range(n + 1)]


LAZY = {
    "note": lambda: Art(box(257, 206, 273, 227)), "notes": lambda: Art(box(287, 246, 309, 268)), "heart": lambda: Art(box(278, 224, 300, 245)),
    "star": lambda: Art([(1140, 336), (1155, 346), (1152, 364), (1128, 364), (1126, 346)]),
    "mac1": lambda: Art([(856, 530), (885, 519), (895, 540), (870, 556), (858, 550)]), "mac2": lambda: Art([(918, 528), (930, 510), (958, 520), (956, 544), (936, 545)]), "cake": lambda: Art(box(941, 550, 968, 575)),
}
_made = {}


def piece(n):
    if n not in _made: _made[n] = LAZY[n]()
    return _made[n]


MID = dict(note=(265, 216), notes=(298, 257), heart=(288, 234), star=(1140, 351), mac1=(875, 537), mac2=(939, 528), cake=(955, 563))


class Few:
    """The few big things that fly off: never more than six."""
    def __init__(self, most=6): self.b, self.most = [], most
    def add(self, kind, x, y, vx=0.0, vy=0.0, s=1.5, life=1.2, g=0.0, spin=0.0): self.b = self.b[-(self.most - 1):] + [[kind, x, y, vx, vy, s, life, life, g, spin]]
    def splash(self, x, y, v, wide=34):
        for e in (-1.15, -0.8, 0.8, 1.15): self.add("drop", x + wide * e, y, 105 * e * (0.6 + 0.6 * v), -(150 + 110 * v) * (1.35 - 0.5 * abs(e)), 9 + 3 * v, 0.95, 460)
    def draw(self, p):
        for o in self.b:
            kind, x, y, vx, vy, s, life, full, g, spin = o
            o[6] -= DT; o[4] += g * DT; o[1] += vx * DT; o[2] += vy * DT
            if life <= 0: continue
            age, d = full - life, min(1, 3.5 * life / full)
            if kind == "drop":
                q = math.hypot(vx, vy) + 1e-6; a, b = vx / q, vy / q
                pt = lambda u, w: (x + s * (u * a - w * b), y + s * (u * b + w * a))
                p.poly([pt(-1.2, 0), pt(-0.3, 0.42), pt(0.35, 0.5), pt(0.8, 0.27), pt(0.9, 0), pt(0.8, -0.27), pt(0.35, -0.5), pt(-0.3, -0.42)], 0.14, 1.9)
            else:
                pop = min(1, age / 0.12) * (1 + 0.25 * math.exp(-age * 8) * sin(age * 30))
                p_ = Pose(MID[kind], x + 3 * sin(age * 4), y, s * max(0.05, pop), 0.16 * sin(age * 5) + spin * age)
                p_.put(p, piece(kind), dim=d)
        self.b = [o for o in self.b if o[6] > 0 and o[2] < 270]


class Mood:
    """Pleased from a tune's note to a little after it; soft chords only nudge."""
    def __init__(self): self.end, self.pop, self.on, self.n = -9.0, Spring(), False, 0
    def hear(self, m, tail=0.45):
        big = small = 0.0; key = 60
        for k, v, mel, off in m.hits:
            if mel: big, key = max(big, v), k; self.end = max(self.end, min(off, m.t + 1.2) + tail); self.n += 1
            else: small = max(small, v)
        was, self.on = self.on, m.t < self.end
        if was != self.on: self.pop.v += 2.6 if self.on else -1.6
        return big, small, key
    def squash(self, f=3.2, z=0.22): return clamp(self.pop.to(0, f, z), -0.22, 0.22)


def blink(t): return (t % 3.1) < 0.13 or 0.30 < (t % 6.2) < 0.41
def tag(m, few, key, x, y, big):
    few.b = [o for o in few.b if o[0] not in ("note", "notes")]       # one at a time
    few.add("notes" if big > 0.75 else "note", x, y - 26 * up(key), 0, -26, 1.45, 1.1)


# 1 -----------------------------------------------------------------------------------------------------------------
def cocoa():
    """The cat goes round in the cocoa as it is stirred by what is played, and leaps for the tune."""
    cup = Art([(52, 285), (60, 272), (84, 264), (105, 262), (128, 264), (152, 274), (160, 292), (180, 292), (182, 318), (165, 335), (168, 356), (140, 373), (105, 376), (66, 372), (46, 354), (50, 342), (62, 335), (57, 326), (51, 306)], erase=[box(82, 255, 122, 266)], all_=700)
    cats = Art([(83, 266), (98, 266), (110, 259), (118, 262), (121, 280), (130, 288), (124, 293), (100, 296), (83, 293), (84, 280)], leak=0.34), Art([(242, 262), (247, 247), (258, 247), (278, 253), (279, 270), (275.5, 281), (271, 290), (259, 295), (243, 295), (231, 290), (227.5, 281), (231, 272), (238, 266)], leak=0.3)
    st, few, mood = dict(a=1.2, w=0.7, h=0.0, v=0.0, rock=Spring(), sw=0.0), Few(), Mood()
    def draw(p, m):
        t = m.t
        big, small, key = mood.hear(m)
        st["w"] += (0.8 + 3.0 * m.lv - st["w"]) * DT * 2.2; st["a"] += st["w"] * DT; st["sw"] += st["w"] * 1.5 * DT
        if small: st["rock"].v += 0.5 * small * (1 if mood.n % 2 else -1); mood.pop.v -= 0.7 * small
        if big:
            st["v"] = math.sqrt(2 * 460 * max(4, 8 + 16 * big - st["h"])); mood.pop.v -= 1.6 * big; st["rock"].v += 0.8 * big * (1 if mood.n % 2 else -1)
            few.b = [o for o in few.b if o[0] == "drop"]; few.add("heart" if mood.n % 2 else "notes", 206 if mood.n % 2 else 30, 84 - 26 * up(key), 0, -24, 1.5, 1.2)
        st["v"] -= 460 * DT; st["h"] = max(0, st["h"] + st["v"] * DT)
        if st["h"] <= 0 and st["v"] < -80: mood.pop.v -= 1.1; few.splash(120, 92, 0.2, 30)
        if st["h"] <= 0: st["v"] = 0
        z = mood.squash()
        q = Pose((112, 373), 120, 234, 1.52, st["rock"].to(0, 1.6, 0.13) + 0.012 * sin(t * 1.7), 1 - z * 0.7, 1 + z + 0.008 * sin(t * 2.4))
        for i, x in enumerate((92, 107, 120)):                 # steam, behind it all
            s = [q.pt(x + 3.2 * sin(k * 0.8 - t * 2.6 + i * 2), 262 - (4.2 if i == 1 else 3.2) * k - 2) for k in range(9)]
            p.line(s, 2.4, 0.34)
        q.put(p, cup)
        p.poly(q.oval(105, 286, 50, 19, pi, TAU) + q.oval(105, 286, 48, 18.5, 0, pi), 0); p.line(q.oval(105, 286, 50, 19, pi - 0.1, TAU + 0.1), 3)
        p.line(q.oval(105, 288, 46, 18.5, pi, TAU), 1.8, 0.8)
        c = q.oval(105, 291, 45, 13)
        p.poly(c, 0.40, 2.8)
        for i in range(3):                                      # it is stirred into a spiral
            s = []
            for k in range(26):
                u = k / 25
                r, a = 0.30 + 0.60 * u, st["sw"] + i * TAU / 3 - 2.4 * u
                s.append(q.pt(105 + 45 * r * cos(a), 291 + 12.4 * r * sin(a)))
            p.line(s, 2.2, 0.85)
        x, y = 105 + 19 * cos(st["a"]), 288.5 + 4.2 * sin(st["a"])
        X, Y = q.pt(x, y)
        n = 1 if mood.on or st["h"] > 0 else 0
        size = 1.52 * (1.14 + 0.08 * sin(st["a"]))
        Pose(((102, 291), (251, 292))[n], X, Y - st["h"] + 1.5 * sin(t * 3) + 2, size, 0.10 * cos(st["a"]) + (0.0 if st["h"] <= 0 else 0.10 * sin(t * 16))).put(p, cats[n])
        few.draw(p)
    return draw


# 2 -----------------------------------------------------------------------------------------------------------------
def duck():
    """The duck floats, and jumps out of the bath for the tune."""
    tub = Art([(366, 315), (374, 300), (395, 292), (435, 288), (475, 292), (497, 302), (504, 318), (494, 330), (486, 358), (470, 364), (437, 370), (400, 366), (386, 356), (378, 328), (368, 326)], erase=[box(398, 280, 470, 294)], all_=700)
    sit = Art([(397, 288), (402, 281), (412, 285), (422, 286), (418, 270), (420, 256), (424, 244), (428, 237), (436, 242), (446, 242), (457, 247), (468, 260), (470, 274), (475, 280), (468, 290), (465, 292), (469, 304), (464, 318), (452, 321), (425, 323), (408, 318), (400, 306)], eyes=[(443, 277.5, 4.0), (462.5, 272.5, 3.4)], leak=0.3)
    leap = Art([(553, 256), (547, 248), (541, 254), (542, 272), (551, 285), (545, 287), (545, 294), (553, 308), (566, 306), (578, 306), (588, 313), (596, 306), (608, 304), (619, 290), (619, 282), (627, 270), (627, 255), (614, 260), (614, 238), (610, 222), (604, 211), (592, 211), (580, 216), (569, 222), (555, 234), (552, 248)], leak=0.24)
    st, few, mood = dict(h=0.0, v=0.0, rot=0.0, wave=0.0), Few(), Mood()
    def draw(p, m):
        t = m.t
        big, small, key = mood.hear(m, 0.2)
        if small and st["h"] <= 0: st["v"] = 50 + 40 * small; st["wave"] = max(st["wave"], small)
        if big:
            st["v"] = math.sqrt(2 * 520 * max(6, 12 + 20 * big - st["h"])); mood.pop.v -= 1.4 * big; st["wave"] = 1; few.splash(120, 128, big, 56)
            tag(m, few, key, 26 if mood.n % 2 else 214, 70, big)
        st["wave"] *= 1 - 1.3 * DT
        st["v"] -= 520 * DT; st["h"] = max(0, st["h"] + st["v"] * DT)
        if st["h"] <= 0:
            if st["v"] < -120: mood.pop.v -= 1.8; st["wave"] = 1; few.splash(120, 130, 0.35, 60)
            st["v"] = 0
        z = mood.squash()
        q = Pose((435, 367), 120, 236, 1.48, 0.010 * sin(t * 1.6), 1 - 0.5 * z, 1 + 0.6 * z)
        q.put(p, tub)
        p.poly(q.oval(435, 312, 62, 21, pi, TAU), 0); p.line(q.oval(435, 312, 62, 21, pi - 0.05, TAU + 0.05), 3.2)
        p.poly(q.oval(436, 311, 56, 15), 0, 3)
        up_ = mood.on and st["h"] > 0 or st["h"] > 14
        W = lambda x: 312.5 + (0.9 + 3.6 * st["wave"]) * sin(x * 0.13 + t * 7) * (1 - ((x - 436) / 54) ** 2)
        back = [(x, 311 - 9 * math.sqrt(max(0, 1 - ((x - 436) / 54) ** 2))) for x in range(382, 491, 4)]
        front = [(x, 312 + 13 * math.sqrt(max(0, 1 - ((x - 436) / 54) ** 2))) for x in range(490, 381, -4)]
        p.poly([q.pt(*a) for a in back + front], 0.20); p.line([q.pt(*a) for a in back], 2)
        bob = 2.0 * sin(t * 2.2) + 3 * st["wave"] * sin(t * 9)
        X, Y = q.pt(436, 319)
        for i in (0, 1): r = (t * 0.55 + i / 2) % 1; p.line(q.oval(436, 315, 30 + 22 * r, 5 + 5.5 * r, 0.25, pi - 0.25), 2, 0.8 * (1 - r))
        if up_: Pose((580, 306), X, Y - 4 - st["h"], 1.42, 0.07 * sin(t * 18), 1 - 0.5 * z, 1 + 0.5 * z).put(p, leap)
        else: Pose((434, 319), X, Y + bob - st["h"] * 0.6, 1.48, 0.045 * sin(t * 1.7), 1 - 0.8 * z, 1 + z).put(p, sit, blink(t))
        # the water before it, to its waist
        s = [(x, W(x) + 3.5) for x in range(396, 477, 4)]
        if not up_: p.poly([q.pt(*a) for a in s] + [q.pt(476, 319), q.pt(436, 325.5), q.pt(396, 319)], 0.20); p.line([q.pt(*a) for a in s], 2.2)
        p.line(q.oval(436, 311, 56, 15, 0.05, pi - 0.05), 3)
        few.draw(p)
    return draw


# 3 -----------------------------------------------------------------------------------------------------------------
def swing():
    """The cloud swing never stops; what is played pushes it."""
    sit = Art([(717, 300), (724, 294), (735, 298), (731, 288), (736, 272), (743, 264), (734, 244), (734, 233), (742, 231), (752, 238), (759, 252), (763, 252), (762, 236), (768, 229), (777, 229), (784, 240), (783, 254), (788, 258), (788, 268), (796, 284), (795, 296), (800, 294), (806, 302), (802, 312), (806, 324), (818, 332), (822, 346), (814, 356), (803, 360), (784, 367), (765, 373), (738, 370), (720, 361), (706, 352), (704, 338), (714, 328), (722, 318)], eyes=[(753.3, 290, 4.4), (780.3, 288, 4.0)])
    glad = Art([(873, 300), (880, 295), (888, 297), (883, 290), (879, 276), (886, 262), (872, 248), (866, 236), (872, 228), (886, 232), (898, 246), (893, 226), (898, 218), (906, 220), (916, 232), (920, 238), (928, 242), (928, 252), (940, 264), (945, 276), (952, 276), (957, 284), (953, 292), (960, 300), (974, 304), (981, 318), (974, 328), (968, 340), (954, 346), (934, 354), (910, 361), (890, 356), (874, 350), (872, 334), (882, 326), (878, 310)])
    stars = Art(box(716, 262, 734, 280)), Art(box(789, 255, 808, 274))
    st, few, mood = dict(a=0.10, w=0.0), Few(), Mood()
    def draw(p, m):
        t = m.t
        big, small, key = mood.hear(m)
        g = 13.0
        for f, v in ((0.16, small), (0.42, big)):
            if v: st["w"] += f * v * (1 if st["w"] >= 0 else -1)
        if small: mood.pop.v -= 0.6 * small
        if big: tag(m, few, key, 28 if st["a"] > 0 else 212, 78, big); mood.pop.v -= 0.8 * big
        e = 0.5 * st["w"] ** 2 + g * (1 - cos(st["a"]))
        goal = g * (1 - cos(0.06 + 0.09 * m.lv))
        st["w"] += (-g * sin(st["a"]) + (0.45 * st["w"] if e < goal else -0.9 * st["w"] if e > 2.2 * goal else -0.1 * st["w"])) * DT
        st["a"] = clamp(st["a"] + st["w"] * DT, -0.17, 0.17)
        z = mood.squash()
        S = 1.52
        PX, PY, L = 120, -140, 278                               # hung from high above the screen
        a = -st["a"]
        q = Pose((762, 305), PX - L * sin(a), PY + L * cos(a), S, a, 1, 1)
        for x in (725.5, 798.7):
            for e in (-1.5, 1.5): p.line([q.pt(x + e, 303), q.pt(x + e, 60)], 2.0)
        lag = -0.35 * st["w"] * 0.12
        if mood.on: Pose((915.5, 292.5), *q.pt(762, 305), S * 1.04, a + 0.28 + lag, 1 - 0.4 * z, 1 + 0.4 * z).put(p, glad)
        else: Pose((762, 305), q.X, q.Y, S, a + lag, 1 - 0.5 * z, 1 + 0.5 * z + 0.008 * sin(t * 2.4)).put(p, sit, blink(t))
        for k, s in enumerate(stars): X, Y = q.pt((725, 798.5)[k], (270, 264)[k]); Pose(((725, 270), (798.5, 264))[k], X, Y, S, a + 0.25 * sin(t * 3 + k * 2)).put(p, s)
        few.draw(p)
    return draw


# 4 -----------------------------------------------------------------------------------------------------------------
def fishing():
    """The kitten's line goes down with a note, and comes up with its star."""
    nap = Art([(1024, 290), (1030, 260), (1048, 240), (1070, 232), (1080, 234), (1080, 239), (1066, 250), (1057, 264), (1070, 265), (1072, 254), (1083, 255), (1095, 250), (1100, 262), (1100, 272), (1107, 280), (1110, 284), (1126, 268), (1141, 261), (1144, 266), (1130, 276), (1112, 292), (1111, 304), (1120, 310), (1119, 320), (1133, 310), (1134, 318), (1120, 336), (1102, 349), (1099, 364), (1086, 368), (1080, 360), (1086, 350), (1064, 350), (1040, 336), (1028, 314)], leak=0.2)
    glad = Art([(1163, 275), (1170, 246), (1190, 224), (1212, 215), (1222, 217), (1218, 224), (1202, 238), (1206, 236), (1222, 243), (1232, 235), (1256, 238), (1258, 252), (1256, 274), (1268, 268), (1288, 261), (1292, 266), (1272, 274), (1252, 288), (1250, 298), (1252, 304), (1270, 293), (1274, 300), (1258, 318), (1238, 330), (1220, 334), (1196, 330), (1174, 312), (1165, 290)], leak=0.2)
    st, few, mood = dict(d=Spring(0.0), rock=Spring(), tug=0.0, sx=0.0, sv=0.0, down=0.0), Few(), Mood()
    def draw(p, m):
        t = m.t
        big, small, key = mood.hear(m)
        if small: st["rock"].v += 0.35 * small * (1 if mood.n % 2 else -1); st["sv"] += 60 * small
        if big:
            st["down"] = 0.26; st["rock"].v += 0.7 * big; mood.pop.v -= 0.8 * big; st["hit"] = big
            tag(m, few, key, 204, 60, big)
        st["down"] -= DT
        rock = st["rock"].to(0, 0.9, 0.12) + 0.035 * sin(t * 1.25)
        z = mood.squash()
        S = 1.56
        q = Pose((1088, 300), 102, 122 + 2 * sin(t * 1.25 + 1), S, rock, 1 - 0.4 * z, 1 + 0.4 * z)
        if mood.on: g = Pose((1224, 283), q.X, q.Y, S, rock - 0.02, q.sx, q.sy); g.put(p, glad); tip = g.pt(1287, 265)
        else: q.put(p, nap); tip = q.pt(1140, 266)
        WY = 208
        rest = 92 + 5 * sin(t * 1.6)
        goal = WY + 4 - tip[1] if st["down"] > 0 else (52 if mood.on else rest)
        was = st["d"].x
        st["d"].to(goal, 3.2 if st["down"] > 0 else 1.5, 0.75 if st["down"] > 0 else 0.35)
        if st["d"].x > WY - 14 - tip[1] >= was: few.splash(tip[0] + st["sx"], WY - 4, 0.25 + 0.5 * st.get("hit", 0.5), 24); st["ring"] = t
        st["sv"] += (-30 * st["sx"] - 1.6 * st["sv"] - 260 * st["rock"].v * 0.3) * DT; st["sx"] = clamp(st["sx"] + st["sv"] * DT, -30, 24)
        x, y = clamp(tip[0] + st["sx"], 20, 216), tip[1] + max(20, st["d"].x)
        for i in (0, 1):                                        # the water it is dropped in
            u = clamp((t - st.get("ring", -9)) / 1.1 - 0.22 * i, 0, 1)
            if 0 < u < 1: w = 12 + 46 * u; p.d.ellipse((2 * (x - w), 2 * (WY + 6 - w * 0.24), 2 * (x + w), 2 * (WY + 6 + w * 0.24)), outline=int(255 * (1 - u)), width=5)
        n = [(mix(tip[0], x, (k / 10) ** 1.5), mix(tip[1], y - 16, k / 10)) for k in range(11)]
        p.line(n, 1.7)
        Pose((1140, 340), x, y - 18, 1.75, clamp(-0.02 * st["sv"], -0.5, 0.5) + 0.10 * sin(t * 2.3)).put(p, piece("star"))
        few.draw(p)
    return draw


# 5 -----------------------------------------------------------------------------------------------------------------
def bear():
    """The bear sits and jogs on the trampoline, and the tune sends it up."""
    tr = Art([(189, 640), (196, 630), (201, 622), (220, 617), (250, 615), (280, 617), (299, 622), (302, 630), (312, 638), (312, 648), (307, 654), (308, 668), (294, 670), (292, 658), (270, 662), (259, 666), (260, 680), (242, 680), (242, 664), (212, 660), (208, 670), (194, 670), (194, 652), (189, 648)], all_=700)
    sit = Art([(70, 558), (78, 545), (90, 545), (95, 550), (96, 545), (90, 540), (92, 531), (100, 530), (108, 526), (118, 530), (127, 532), (128, 542), (121, 550), (134, 544), (145, 550), (148, 562), (142, 570), (144, 582), (140, 594), (132, 600), (142, 608), (145, 620), (141, 626), (142, 636), (134, 643), (118, 640), (100, 640), (88, 643), (77, 636), (77, 624), (72, 616), (76, 604), (86, 599), (76, 588), (74, 572)], eyes=[(94.3, 579.5, 4.0), (123.7, 579.5, 4.0)], leak=0.12)
    leap = Art([(229, 520), (234, 509), (246, 506), (253, 516), (256, 512), (252, 502), (260, 496), (274, 495), (282, 504), (291, 510), (287, 520), (298, 522), (303, 536), (298, 546), (293, 546), (290, 562), (296, 564), (294, 576), (277, 584), (276, 594), (280, 600), (273, 606), (262, 606), (250, 612), (240, 604), (228, 598), (214, 594), (208, 584), (210, 574), (222, 571), (228, 572), (230, 566), (218, 560), (216, 550), (226, 544)], leak=0.12)
    st, few, mood = dict(h=0.0, v=0.0, sag=Spring(), rot=0.0, w=0.0), Few(), Mood()
    G = 560
    def draw(p, m):
        t = m.t
        big, small, key = mood.hear(m, 0.15)
        if small and st["h"] <= 1: st["v"] = 60 + 60 * small; st["sag"].v += 60 * small
        if big:
            st["v"] = math.sqrt(2 * G * max(8, 20 + 22 * big - st["h"])); st["w"] = random.choice((-1, 1)) * 0.5 * big; st["sag"].v += 190; mood.pop.v += 1.6
            tag(m, few, key, 28 if mood.n % 2 else 212, 96, big)
        if st["h"] <= 0 and st["v"] <= 0 and not mood.on and t % 1.2 < DT: st["v"] = 46      # jogs along, in time
        st["v"] -= G * DT; st["h"] = max(0, st["h"] + st["v"] * DT)
        if st["h"] <= 0:
            if st["v"] < -40:
                st["sag"].v += -st["v"] * 0.9; mood.pop.v -= min(2.2, -st["v"] / 90)
                st["v"] = -st["v"] * (0.55 if mood.on else 0.22)
            else: st["v"] = 0
        st["rot"] = st["w"] * sin(clamp(st["h"] / 40, 0, 1.5)) * 0.5
        sag = clamp(st["sag"].to(4 if st["h"] <= 0 else 0, 3.4, 0.2), -7, 11)
        z = mood.squash()
        S = 1.34
        q = Pose((250, 680), 120, 236, S)
        q.put(p, tr)
        # its back edge where the sheet's spring stood before it, and a mat that gives
        p.poly([q.pt(x, y) for x, y in ((236, 612), (262, 612), (262, 627), (236, 627))], 0)
        p.line([q.pt(x, y) for x, y in ((230, 622), (235, 621.5), (242, 619), (250, 618.4), (258, 619), (265, 621.5), (270, 622))], 2.8)
        p.poly(q.oval(250, 637, 39, 10.2), 0.24, 2.9)
        s = sag * 0.5
        for k in (0.72, 0.42): p.line(q.oval(250, 637 + s * (1.5 - k), 39 * k, 10.2 * k), 1.7, 0.6)
        up_ = st["h"] > 7
        X, Y = q.pt(250, 641)
        Y += sag * (1 - clamp(st["h"] / 10, 0, 1)) * 0.8
        if up_ or mood.on and st["h"] > 0: Pose((253, 606), X, Y - st["h"] + 2, S * 1.02, st["rot"] + 0.04 * sin(t * 10), 1 - 0.7 * z, 1 + z).put(p, leap)
        else: Pose((108, 642), X, Y - st["h"] + 3, S, 0.02 * sin(t * 2.6), 1 - 0.8 * z, 1 + z).put(p, sit, blink(t))
        few.draw(p)
    return draw


# 6 -----------------------------------------------------------------------------------------------------------------
def fairy():
    """The hamster hovers on its wings, and flicks a star off the wand for each note of the tune."""
    a_w = Art([(372, 604), (380, 598), (398, 602), (408, 612), (411, 634), (406, 650), (396, 657), (384, 653), (381, 646), (390, 636), (376, 622)])
    b_w = Art([(512, 588), (520, 580), (536, 583), (549, 590), (551, 616), (552, 628), (546, 635), (534, 634), (528, 626), (534, 614), (520, 606)])
    a = Art([(400, 598), (397, 586), (406, 578), (415, 580), (415, 574), (430, 576), (440, 571), (447, 574), (448, 577), (460, 574), (464, 585), (460, 594), (466, 604), (469, 612), (475, 602), (468, 604), (470, 580), (480, 582), (490, 577), (493, 588), (500, 594), (492, 602), (488, 608), (482, 606), (476, 620), (478, 630), (468, 648), (466, 650), (472, 652), (470, 662), (458, 670), (432, 672), (424, 674), (410, 668), (399, 664), (396, 656), (402, 652), (400, 640), (406, 630), (399, 618), (402, 606)], eyes=[(425.7, 608.7, 4.4), (451.3, 605.7, 4.0)], all_=700)
    b = Art([(535, 570), (540, 559), (550, 557), (551, 552), (564, 554), (577, 544), (585, 546), (597, 545), (603, 556), (604, 566), (613, 563), (612, 550), (610, 536), (622, 535), (633, 527), (641, 540), (650, 548), (638, 556), (635, 569), (627, 564), (616, 586), (620, 594), (616, 602), (613, 616), (610, 622), (611, 634), (606, 646), (601, 656), (590, 656), (584, 648), (566, 650), (562, 658), (550, 656), (552, 644), (544, 638), (546, 620), (536, 614), (534, 605), (540, 599), (540, 592), (544, 580)], eyes=[(566, 584.6, 4.2), (590, 577.6, 4.0)], all_=700)
    st, few, mood = dict(y=Spring(), rot=Spring(), f=0.0, trail=[], glow=0.0), Few(7), Mood()
    def draw(p, m):
        t = m.t
        big, small, key = mood.hear(m)
        st["glow"] = max(0, st["glow"] - 2.2 * DT)
        if small: st["y"].v -= 60 * small
        if big:
            st["y"].v -= 120 + 90 * big; st["rot"].v += (3.0 + 2.5 * big) * (-1 if mood.n % 2 else 1); st["glow"] = 1; st["cast"] = (big, key)
        y, r = clamp(st["y"].to(5 * sin(t * 2.0), 1.3, 0.3), -22, 7), clamp(st["rot"].to(0.04 * sin(t * 1.4), 1.7, 0.18), -0.14, 0.26)
        z = mood.squash()
        st["f"] += DT * (16 + 22 * (mood.on or m.lv > 0.3))
        flap = 0.72 + 0.28 * sin(st["f"])
        n = 1 if mood.on else 0
        S = (1.62, 1.50)[n]
        mid, wing, tipc = ((433, 625), (579, 598))[n], ((408, 632), (549, 606))[n], ((482, 592), (627, 549))[n]
        X, Y = (108, 104)[n], (134, 139)[n] + y
        q = Pose(mid, X, Y, S, r, 1 - 0.7 * z, 1 + 0.7 * z)
        W, H = q.pt(*wing)
        Pose(wing, W, H, S, r + 0.16 * sin(st["f"]), flap, 1.04).put(p, (a_w, b_w)[n])
        q.put(p, (a, b)[n], blink(t))
        tip = q.pt(*tipc)
        if "cast" in st:
            v, k = st.pop("cast")
            few.add("star", tip[0] - 34, tip[1] - 6, -(60 + 60 * v), -(40 + 40 * up(k)), 0.9 + 0.7 * v, 1.9, 120, -3.0)
        if st["glow"] > 0:
            for i in range(5): e = -1.75 + i * 0.62; r0 = 30 + 9 * (1 - st["glow"]); p.line([(tip[0] + r0 * cos(e), tip[1] + r0 * sin(e)), (tip[0] + (r0 + 10 * st["glow"]) * cos(e), tip[1] + (r0 + 10 * st["glow"]) * sin(e))], 2.6)
        few.draw(p)
        w = 44 + 1.0 * y
        p.d.ellipse((2 * (X - w), 2 * 228, 2 * (X + w), 2 * 238), fill=46)
    return draw


# 7 -----------------------------------------------------------------------------------------------------------------
def teapot():
    """The teapot simmers; the tune blows its lid up and macarons out."""
    calm = Art([(694, 604), (700, 598), (712, 599), (724, 614), (734, 602), (731, 598), (736, 592), (744, 590), (757, 584), (756, 576), (764, 572), (772, 577), (772, 584), (786, 592), (795, 594), (796, 602), (799, 606), (810, 599), (824, 604), (830, 620), (824, 634), (814, 642), (812, 650), (802, 654), (794, 660), (790, 670), (766, 676), (740, 671), (735, 662), (724, 653), (708, 644), (703, 620)], holes=[(810, 622)])
    pot = Art([(844, 622), (850, 616), (862, 613), (874, 624), (880, 610), (879, 602), (890, 595), (912, 593), (926, 596), (940, 588), (945, 590), (950, 583), (960, 580), (973, 586), (980, 604), (974, 622), (965, 632), (966, 642), (958, 650), (952, 656), (948, 664), (920, 674), (900, 671), (896, 662), (884, 658), (868, 654), (858, 638)], erase=[[(876, 582), (912, 566), (940, 588), (931, 595.5), (900, 596), (884, 590)]], holes=[(958, 604)])
    lid = Art([(877, 586), (884, 582), (900, 575), (900, 566), (909, 562), (918, 566), (917, 575), (930, 583), (938, 588), (935, 595), (912, 597), (890, 595), (880, 591)])
    st, few, mood = dict(h=0.0, v=0.0, rock=Spring(), lr=0.0, n=0), Few(5), Mood()
    G = 520
    def draw(p, m):
        t = m.t
        big, small, key = mood.hear(m, 0.35)
        if small: mood.pop.v -= 0.9 * small; st["rock"].v += 0.4 * small * (1 if mood.n % 2 else -1)
        if big: mood.pop.v += 2.2 * big; st["v"] = math.sqrt(2 * G * max(6, 16 + 30 * big - st["h"])); st["rock"].v += 0.7 * big * (1 if mood.n % 2 else -1); st["shoot"] = (big, key)
        z = mood.squash(2.8, 0.18)
        rock = st["rock"].to(0, 1.7, 0.14)
        st["v"] -= G * DT; st["h"] = st["h"] + st["v"] * DT
        if st["h"] <= 0: st["h"], st["v"] = 0, (-st["v"] * 0.35 if st["v"] < -60 else 0)
        S = 1.52
        p.d.ellipse((2 * 60, 2 * 225, 2 * 182, 2 * 239), fill=46)
        if mood.on or st["h"] > 1:
            q = Pose((912, 671), 122, 232, S, rock, 1 - 0.7 * z, 1 + 0.8 * z)
            q.put(p, pot)
            rim = [q.pt(*a) for a in smooth([(880.5, 604), (884, 600), (896, 595.5), (912, 592.5), (930, 590), (941, 590)])]     # the far side of its mouth
            p.poly(rim + [q.pt(*a) for a in ((930, 594), (911, 597), (893, 603), (884, 606))], 0.16); p.line(rim, 3)
            if "shoot" in st:
                v, k = st.pop("shoot"); x, y = q.pt(908, 596); s = -1 if st["n"] % 2 else 1; st["n"] += 1
                few.add(("mac1", "heart", "mac2", "cake")[st["n"] % 4], x + 34 * s, y - 20, s * (26 + 16 * v), -(90 + 40 * v), 1.35 if st["n"] % 4 != 2 else 1.6, 1.9, 170, s * 1.6)
            few.draw(p)
            X, Y = q.pt(908, 593)
            Pose((908, 593), X, Y - st["h"] - 3 * abs(sin(t * 14)) * (st["h"] < 2), S, rock + 0.012 * st["h"] * sin(t * 9), q.sx, q.sy).put(p, lid)
        else:
            few.draw(p)
            Pose((766, 673), 122, 232, S, rock + 0.012 * sin(t * 1.9), 1 - 0.7 * z, 1 + 0.8 * z + 0.012 * sin(t * 3.1)).put(p, calm)
        X, Y = 24 + 160 * rock, 122                               # a curl of steam at the spout
        p.line([(X + (3 + 0.6 * k) * sin(k * 0.7 - t * 3), Y - 6 * k) for k in range(9)], 2.4, 0.42)
    return draw


# 8 -----------------------------------------------------------------------------------------------------------------
def froggy():
    """The frog sits on its leaf; the tune sends it up, and the umbrella lets it down slowly, splash."""
    sit = Art([(1052, 600), (1058, 590), (1062, 584), (1058, 574), (1064, 566), (1078, 566), (1084, 572), (1098, 572), (1104, 565), (1116, 567), (1122, 576), (1119, 586), (1126, 598), (1130, 610), (1124, 620), (1120, 621), (1130, 636), (1128, 641), (1123, 645), (1125, 656), (1110, 658), (1108, 660), (1092, 662), (1088, 657), (1086, 661), (1070, 659), (1068, 658), (1054, 657), (1055, 644), (1051, 638), (1060, 621), (1052, 612)], eyes=[(1071.8, 579.8, 4.8), (1107.5, 579.8, 4.8)], leak=0.36)
    leap = Art([(1182, 592), (1188, 584), (1196, 588), (1194, 578), (1196, 568), (1192, 558), (1198, 550), (1208, 550), (1216, 555), (1228, 554), (1236, 546), (1246, 550), (1250, 562), (1254, 574), (1262, 545), (1244, 546), (1226, 534), (1238, 520), (1258, 512), (1271, 514), (1274, 509), (1279, 513), (1292, 526), (1302, 544), (1300, 562), (1286, 558), (1276, 560), (1266, 552), (1258, 578), (1265, 588), (1262, 594), (1252, 597), (1244, 604), (1249, 618), (1250, 626), (1244, 640), (1232, 638), (1232, 626), (1223, 628), (1224, 642), (1212, 644), (1206, 636), (1202, 622), (1200, 606), (1188, 600)], leak=0.12)
    leaf = smooth([(1036, 655), (1038, 648), (1054, 642), (1090, 639), (1124, 641), (1141, 649), (1145, 657), (1138, 666), (1120, 671), (1094, 673)]) + [(1088, 663)] + smooth([(1080, 672), (1062, 670), (1046, 665), (1042, 661)]) + [(1054, 656)]
    st, few, mood = dict(h=0.0, v=0.0, leaf=Spring(), sw=Spring(), ring=-9.0, up=False), Few(), Mood()
    G = 620
    def draw(p, m):
        t = m.t
        big, small, key = mood.hear(m, 0.1)
        if small and st["h"] <= 0: mood.pop.v -= 1.2 * small; st["leaf"].v += 40 * small; st["ring"] = t
        if big:
            if st["h"] < 4: few.splash(120, 212, big, 88); st["ring"] = t
            st["v"] = math.sqrt(2 * G * max(5, 10 + 16 * big - st["h"])); st["up"] = True; st["sw"].v += random.choice((-1, 1)) * 1.6 * big; st["leaf"].v += 70
            tag(m, few, key, 26, 74, big)
        st["v"] = max(st["v"] - G * DT, -34 if st["up"] and mood.on else -170)  # held up by the umbrella
        st["h"] = max(0, st["h"] + st["v"] * DT)
        if st["h"] <= 0:
            if st["up"]: mood.pop.v -= 2.0; st["leaf"].v += 90; few.splash(120, 212, 0.4, 88); st["ring"] = t
            st["v"], st["up"] = 0, False
        z = mood.squash()
        d = clamp(st["leaf"].to(0, 1.8, 0.22), -4, 7) + 1.2 * sin(t * 1.7)
        S = 1.52
        q = Pose((1090, 655), 120, 205 + d, S, 0.012 * sin(t * 1.3))
        for i in (0, 1):
            u = (t - st["ring"]) / 1.2 - 0.2 * i
            if 0 < u < 1: w = 84 + 40 * u; p.d.ellipse((2 * (120 - w), 2 * (210 - w * 0.2), 2 * (120 + w), 2 * (210 + w * 0.2)), outline=int(255 * (1 - u)), width=5)
        p.poly([q.pt(*a) for a in leaf], 0.24, 3)
        for x0, x1, y0, y1 in ((1062, 1046, 651, 649), (1116, 1134, 650, 648), (1118, 1132, 656, 661), (1072, 1064, 661, 667)): p.line([q.pt(x0, y0), q.pt(x1, y1)], 1.8, 0.7)
        X, Y = q.pt(1090, 659)
        if st["up"]: Pose((1226, 641), X - 14, Y - st["h"], 1.42, st["sw"].to(0, 0.9, 0.12) + 0.05 * sin(t * 3), 1 - 0.6 * z, 1 + 0.6 * z).put(p, leap)
        else: st["sw"].to(0, 0.9, 0.12); Pose((1090, 659), X, Y, S, 0.012 * sin(t * 2.2), 1 - 0.8 * z, 1 + z + 0.010 * sin(t * 2.6)).put(p, sit, blink(t))
        few.draw(p)
    return draw


SCENES = [("cocoa cat", cocoa, "bath"), ("strawberry duck", duck, "house"), ("bunny cloud swing", swing, "bath"), ("kitten star-fishing", fishing, "bath"),
          ("bear trampoline", bear, "otters"), ("fairy hamster", fairy, "house"), ("teapot", teapot, "otters"), ("raincoat frog", froggy, "house")]


def go(n):
    random.seed(5)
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
