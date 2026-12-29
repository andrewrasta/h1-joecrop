"""The skating hamster: ready before a loop; a note sends it off; round and round while the note is held; and it coasts,
pleased, to the next loop when it is let go. The four poses traced from the fifth reference sheet. skate.py"""
import math
import random
import subprocess
import sys
from pathlib import Path
from PIL import Image
sys.path.insert(0, str(Path(__file__).parent))
import one
from calm import EV, FPS, SECS
from one import Few, Pose, blink
from park import clamp, mix, up
from sheet10 import DT, PINK, Page, Spring, palette

OUT, NEW = Path("build/mock/skate-work"), Path("build/mock/skate")
one_sheet, SHEET = one.SHEET, Path.home() / "Downloads/Gemini_Generated_Image_513a831c74f2e5f6.jpeg"
sin, cos, pi, TAU = math.sin, math.cos, math.pi, 2 * math.pi

R, GAP, READY, STEP = 79, 430, 152, 3.0          # the loop; from one to the next; where it waits before one; the track's grain
WIDE = (19.0, -18.0)                             # from the track's near edge to its far one, as seen
S = 0.73


def art():
    one.SHEET = SHEET
    a = dict(
        idle=one.Art([(149, 314), (160, 313), (167, 302), (158, 293), (157, 280), (166, 270), (180, 268), (187, 275), (185, 266), (190, 262), (202, 267), (210, 270), (222, 262), (232, 260), (237, 270), (245, 265), (255, 272), (256, 285), (252, 293), (258, 310), (273, 311), (273, 331), (262, 330), (258, 340), (253, 346), (262, 357), (266, 366), (258, 372), (253, 372), (252, 388), (246, 396), (246, 404), (256, 412), (257, 428), (250, 432), (243, 437), (232, 434), (222, 434), (213, 428), (212, 420), (215, 414), (216, 405), (199, 406), (204, 414), (206, 428), (200, 435), (190, 438), (178, 434), (170, 433), (162, 428), (162, 420), (165, 414), (167, 402), (155, 394), (147, 388), (147, 378), (152, 374), (153, 362), (163, 342), (158, 334), (149, 335)], eyes=[(200, 314.5, 6.6), (240, 312.5, 6.2)]),
        zoom=one.Art([(670, 312), (681, 312), (692, 304), (686, 294), (687, 282), (697, 274), (710, 275), (716, 282), (716, 274), (723, 269), (734, 274), (742, 281), (752, 274), (762, 273), (766, 282), (774, 281), (783, 291), (783, 302), (776, 310), (780, 328), (794, 332), (795, 352), (784, 350), (776, 360), (782, 368), (780, 378), (766, 386), (758, 388), (748, 402), (738, 410), (740, 416), (746, 424), (746, 430), (748, 436), (742, 444), (730, 448), (718, 444), (706, 442), (700, 434), (704, 424), (704, 412), (690, 410), (678, 406), (672, 408), (677, 420), (672, 428), (666, 436), (656, 435), (648, 428), (643, 420), (644, 414), (634, 408), (634, 396), (645, 390), (655, 386), (650, 382), (643, 374), (642, 362), (650, 358), (656, 346), (676, 331), (664, 333), (663, 327), (676, 325)]),
        loop=one.Art([(214, 720), (207, 714), (207, 704), (218, 696), (232, 696), (240, 690), (252, 694), (256, 708), (258, 718), (270, 716), (282, 717), (283, 706), (287, 692), (296, 690), (306, 694), (316, 696), (327, 704), (329, 713), (323, 718), (323, 726), (312, 732), (322, 738), (322, 750), (314, 754), (314, 758), (324, 766), (330, 776), (326, 784), (317, 785), (318, 788), (328, 787), (328, 806), (318, 806), (314, 814), (320, 822), (321, 834), (312, 843), (300, 843), (294, 838), (294, 850), (285, 853), (272, 846), (260, 849), (250, 853), (244, 848), (240, 846), (230, 842), (226, 832), (229, 820), (232, 816), (225, 806), (212, 808), (211, 790), (221, 792), (224, 785), (214, 787), (210, 780), (212, 770), (224, 760), (226, 748), (224, 742), (228, 730), (222, 728), (212, 728)]),
        coast=one.Art([(766, 782), (778, 782), (784, 772), (775, 764), (773, 752), (780, 742), (792, 739), (800, 744), (800, 735), (806, 731), (820, 736), (828, 738), (838, 728), (846, 728), (850, 736), (860, 732), (868, 740), (870, 752), (866, 760), (872, 774), (888, 774), (889, 793), (879, 792), (876, 798), (884, 795), (890, 804), (886, 816), (872, 828), (868, 834), (867, 848), (860, 858), (862, 866), (872, 872), (876, 882), (878, 890), (872, 895), (860, 899), (850, 897), (838, 895), (828, 890), (830, 880), (828, 872), (808, 870), (803, 872), (806, 882), (802, 890), (800, 900), (790, 902), (782, 898), (772, 893), (770, 884), (763, 882), (760, 872), (768, 864), (775, 858), (778, 854), (768, 852), (766, 842), (774, 836), (776, 832), (766, 830), (760, 820), (766, 813), (784, 806), (776, 802), (766, 804)]))
    one.SHEET = one_sheet
    return a


FEET = dict(idle=((205, 434), 0.0, 1.0), zoom=((692, 438), -0.17, 1.0), loop=((268, 693), pi, 1.05), coast=((815, 896), -0.02, 1.0))      # stands on, turned by, how big


class Track:
    """The near edge of the track, a point every STEP; .loops: (where it starts, where it ends, its middle)."""
    def __init__(self):
        self.p, self.loops, self.x, self.y = [], [], 0.0, 0.0
        while len(self.loops) < 2: self.more()
    def more(self):
        x0, y0, drop = self.x, self.y, -WIDE[1] * 1.12 if self.loops else 0
        f = lambda u: (x0 + GAP * u, y0 + drop * u * u * (3 - 2 * u) - 15 * sin(pi * u) ** 2 * (1 - u) * 1.6 + 9 * sin(pi * u) ** 2 * u)
        last, far = f(0), 0.0
        for k in range(1, 1001):
            q = f(k / 1000); far += math.hypot(q[0] - last[0], q[1] - last[1]); last = q
            if far >= STEP: self.p.append(q); far -= STEP
        x0, y0 = last
        a = len(self.p)
        n = round(TAU * R / STEP)
        for k in range(1, n + 1):
            t, u = TAU * k / n, k / n
            e = u * u * (3 - 2 * u) * 1.12
            self.p.append((x0 + R * sin(t) + WIDE[0] * e, y0 - R * (1 - cos(t)) + WIDE[1] * e))
        self.loops.append((a, len(self.p) - 1, (x0 + WIDE[0] * 0.5, y0)))
        self.x, self.y = self.p[-1]
    def at(self, u):
        i = clamp(int(u), 1, len(self.p) - 3); f = u - int(u)
        a, b = self.p[i], self.p[i + 1]; c, d = self.p[max(i - 3, 0)], self.p[min(i + 4, len(self.p) - 1)]
        return mix(a[0], b[0], f), mix(a[1], b[1], f), math.atan2(d[1] - c[1], d[0] - c[0])


def ribbon(p, T, i0, i1, cx, cy):
    """The track from i1 back to i0, so what is nearer is drawn later; its underside is the lighter."""
    wx, wy = WIDE
    near = lambda i, e=0.0: (T.p[i][0] - cx + e * wx, T.p[i][1] - cy + e * wy)
    face = lambda i: (T.p[i + 1][0] - T.p[i][0]) * wy - (T.p[i + 1][1] - T.p[i][1]) * wx
    for i in range(i1, i0 - 1, -1):
        x, y = near(i)
        if not (-40 < x < 262 and -40 < y < 282): continue
        a, b, c, d = near(i), near(i + 1), near(i + 1, 1), near(i, 1)
        top = face(i) < 0                               # we see the side that is skated on
        p.d.polygon([(2 * u, 2 * v) for u, v in (a, b, c, d)], fill=0 if top else 44)
        if i % 16 == 0 and top: p.line([near(i, 0.26), near(i, 0.94)], 1.3, 0.38)
        for e, w, l in ((0.17, 3, 200), (0, 5, 255), (1, 5, 255)):          # each a little longer than it is, so they join
            (u0, v0), (u1, v1) = near(i, e), near(i + 1, e)
            du, dv = 0.22 * (u1 - u0), 0.22 * (v1 - v0)
            p.d.line([(2 * (u0 - du), 2 * (v0 - dv)), (2 * (u1 + du), 2 * (v1 + dv))], fill=l, width=w)
        if (face(i + 1) < 0) != top: p.line([b, c], 2.6)


def skater():
    A, T, few = art(), Track(), Few(6)
    n0 = T.loops[0][0]
    st = dict(u=n0 - READY / STEP, v=0.0, mode="ready", loop=0, off=0.0, last=(0.0, -1.0), pop=Spring(), pose="idle", since=0.0, n=0, puff=[], laps=0, zoom=0.0, side=1)
    x, y, _ = T.at(st["u"]); st["cx"], st["cy"] = x - 74, y - 212

    def draw(p, m):
        t = m
        hits = [(k, v / 127, mel, a + l) for a, k, v, l, mel in EV if t - DT < a <= t]
        L = T.loops[st["loop"]]
        for k, v, mel, off in hits:
            if mel or off >= st["last"][1]: st["last"] = (v, off)
            if mel: st["pop"].v += 1.2 * v
        if hits:
            v = max(h[1] for h in hits)
            if st["mode"] in ("ready", "coast"):
                st["mode"] = "rush"; st["zoom"] = t; st["laps"] = 0
                st["v"] = max(st["v"], 430 + 160 * v); st["pop"].v -= 2.2
                st["puff"] = [[-34.0 - 13 * i, -8.0 - 7 * (i % 2), 7.0 + 3 * i, 0.0] for i in range(3)]
            elif st["mode"] == "loop": st["v"] = max(st["v"], 0) + 60 * v
            st["power"] = max(v, st.get("power", 0) * 0.8)
            best = max(hits, key=lambda h: (h[2], h[0]))
            if best[2] or st["mode"] == "rush":          # a star at the height of the note, to one side and then the other
                st["side"] = -st["side"]; st["n"] += 1
                few.b = [o for o in few.b if (o[1] > 120) != (st["side"] > 0)]      # one to a side
                few.add("star" if st["n"] % 2 else "notes", 120 + 101 * st["side"], 128 - 104 * up(best[0]) ** 1.3, 0, -9, 1.15 + 0.3 * best[1], 1.25)
        power = st.get("power", 0.4)
        held = t < st["last"][1]
        # how fast: as gravity has it in the loop, by itself elsewhere
        if st["mode"] == "ready":
            rest = L[0] - READY / STEP
            st["v"] += (-22 * (st["u"] - rest - 2.2 * sin(t * 2.6)) * STEP - 7 * st["v"]) * DT
        elif st["mode"] == "rush": st["v"] += (430 + 170 * power - st["v"]) * DT * 4
        elif st["mode"] == "loop":
            high = L[2][1] - T.at(st["u"])[1]
            want = math.sqrt(max(240 ** 2, (500 + 170 * power) ** 2 - 2 * 560 * high))
            st["v"] += (want - st["v"]) * DT * 9
        else:
            left = (L[0] - READY / STEP - st["u"]) * STEP
            want = clamp(left * 1.9, 0, 330)
            st["v"] += (want - st["v"]) * DT * 5
            if left < 6 and st["v"] < 30: st["mode"] = "ready"
        was = st["u"]
        st["u"] += st["v"] * DT / STEP
        if st["mode"] == "rush" and st["u"] >= L[0]: st["mode"] = "loop"
        if st["mode"] == "loop" and st["u"] >= L[1]:
            if held: st["u"] -= L[1] - L[0]; st["off"] = 1.12; st["laps"] += 1        # again, back over to the near side
            else:
                st["mode"] = "coast"; st["loop"] += 1; T.more(); st["out"] = t; st["pop"].v += 1.6
        st["off"] *= 1 - min(1, 7 * DT)
        L = T.loops[st["loop"]]
        x, y, th = T.at(st["u"])
        x, y = x + WIDE[0] * st["off"], y + WIDE[1] * st["off"]
        # where we look from: it on the left with the loop to come, the loop in the middle, then the loop behind it
        if st["mode"] == "loop" or st["mode"] == "rush" and L[0] - st["u"] < 26: gx, gy = L[2][0] - 114, L[2][1] - 213
        elif st["mode"] == "coast":
            e = clamp((t - st["out"]) / 1.5, 0, 1); e = e * e * (3 - 2 * e)
            gx, gy = x - mix(138, 74, e), y - 210
        else: gx, gy = x - 74, y - 210
        if st["mode"] == "ready": gx = T.at(L[0] - READY / STEP)[0] - 74
        k = min(1, DT * (7.5 if st["mode"] != "coast" else 8.5))
        st["cx"] += (gx - st["cx"]) * k; st["cy"] += (gy - st["cy"]) * min(1, DT * 6)
        cx, cy = st["cx"], st["cy"]
        X, Y = x - cx + WIDE[0] * 0.42, y - cy + WIDE[1] * 0.42
        lo = max(0, int(was) - 340); hi = min(len(T.p) - 3, int(was) + 420)
        i = int(st["u"])
        ribbon(p, T, i + 2, hi, cx, cy)
        ribbon(p, T, max(lo, i - 34) if st["mode"] == "loop" else lo, i + 2, cx, cy)
        # behind it: puffs and speed
        for o in st["puff"]:
            o[3] += DT; o[0] -= 60 * DT; o[1] -= 14 * DT
        st["puff"] = [o for o in st["puff"] if o[3] < 0.55]
        for dx, dy, r, age in st["puff"]:
            q = r * (0.6 + 1.3 * age) ; l = 1 - age / 0.55
            for ox, oy in ((-0.7, 0.1), (0.7, 0.1), (0, -0.5)): p.disc(X + dx + ox * q, Y + dy + oy * q, q * 0.75 + 1.2, l)
            for ox, oy in ((-0.7, 0.1), (0.7, 0.1), (0, -0.5), (0, 0.1)): p.disc(X + dx + ox * q, Y + dy + oy * q, q * 0.75 - 1.0, 0)
        c, s = cos(th), sin(th)
        if st["mode"] in ("rush", "coast") and st["v"] > 150:
            f = clamp((st["v"] - 150) / 250, 0, 1)
            for j, h in enumerate((36, 60, 84)):
                a0 = 54 - 5 * j + 4 * sin(t * 40 + j * 2); a1 = a0 + (22 + 16 * f) * (1 - 0.2 * j)
                p.line([(X - a * c + h * s, Y - a * s - h * c) for a in (a0, a1)], 2.2, 0.4 + 0.5 * f)
        elif st["mode"] == "loop":                       # in the loop they bend round with it
            f = i - L[0]
            for j, h in enumerate((22, 40)):
                q = []
                for a in range(15 + 3 * j, 27 + 4 * j):
                    if f - a > 0:
                        u, v_, w = T.at(st["u"] - a); q.append((u - cx + WIDE[0] * 0.42 + h * sin(w), v_ - cy + WIDE[1] * 0.42 - h * cos(w)))
                if len(q) > 2: p.line(q, 2.2, 0.75)
        # which of the four it is
        f = st["u"] - L[0]
        if st["mode"] == "loop": pose = "zoom" if f < 26 and st["laps"] == 0 else "loop"
        elif st["mode"] == "rush": pose = "zoom"
        elif st["mode"] == "coast": pose = "coast"
        else: pose = "coast" if t - st.get("out", -9) < 1.9 else "idle"
        if pose != st["pose"]: st["pose"] = pose; st["pop"].v -= 1.0
        z = clamp(st["pop"].to(0, 3.4, 0.24), -0.16, 0.16)
        feet, base, size = FEET[pose]
        tilt = 0.05 * sin(t * 2.6) if pose == "idle" else 0.05 * sin(t * 9) if pose == "coast" else 0.06 * sin(t * 14) if pose == "loop" else 0
        breath = 0.010 * sin(t * 2.4) if pose == "idle" else 0
        Pose(feet, X + 1 * s, Y - 1 * c, S * size, th + base + tilt, 1 - 0.6 * z, 1 + z + breath).put(p, A[pose], pose == "idle" and blink(t))
        # the track that comes before it here is nearer than it is
        if st["mode"] == "loop": ribbon(p, T, lo, i - 34, cx, cy) if i - 34 > lo else None
        few.draw(p)
    return draw


if __name__ == "__main__":
    random.seed(3)
    OUT.mkdir(parents=True, exist_ok=True)
    NEW.mkdir(parents=True, exist_ok=True)
    draw, count, pal = skater(), int(FPS * SECS), palette(PINK)
    for f in range(count):
        p = Page()
        draw(p, f * DT)
        im = p.im.resize((240, 240), Image.BOX)
        q = Image.frombytes("P", im.size, im.tobytes())
        q.putpalette(pal)
        q.convert("RGB").save(OUT / f"f{f:04d}.png", compress_level=1)
    r = subprocess.run(["build/mock/cute/mux", str(OUT), str(count), str(FPS), "build/mock/calm/house.wav", str(NEW / "roller-skate hamster.mp4")], capture_output=True, text=True)
    print(r.stdout.strip() or r.stderr[-300:])
