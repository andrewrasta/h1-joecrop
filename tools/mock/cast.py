"""The cast: every character and thing cut out of the two reference sheets, by name.
Places on the new sheet are in quarters of its pixels from each panel's corner; on the older one, in thirds."""
import math
import sys
from pathlib import Path
from PIL import Image
sys.path.insert(0, str(Path(__file__).parent))
import sheet10 as old

NEW_YS, OLD_YS = (138, 456), (168, 478)
A = Path.home() / "Downloads/Gemini_Generated_Image_3de7873236b368c8.jpeg"
B = Path.home() / "Downloads/Gemini_Generated_Image_7edf7143d4e63feb.jpeg"


def ring(x, y, r):
    return [(x + r * math.cos(k * math.pi / 12), y + r * math.sin(k * math.pi / 12)) for k in range(24)]


class Spr:
    """A cut, held by its middle ('c') or by its feet ('b'); drawn by how tall its box is to be on the screen."""
    def __init__(self, n, box, hold="c", only=None, erase=(), sheet="B", **kw):
        q = 0.75 if sheet == "B" else 1.0
        old.SHEET = Image.open(A if sheet == "A" else B).convert("L")
        old.YS = OLD_YS if sheet == "A" else NEW_YS
        box = tuple(int(v * q) for v in box)
        z = lambda p: [(x * q, y * q) for x, y in p]
        self.c = old.Cut(n, box, only=z(only) if only else None, erase=[z(e) for e in erase], **{k: (z(v) if k == "only_dark" else v) for k, v in kw.items()})
        self.at, self.h = ((box[0] + box[2]) / 2, box[3] if hold == "b" else (box[1] + box[3]) / 2), box[3] - box[1]
        self.w = box[2] - box[0]

    def __call__(self, p, x, y, h, rot=0.0, sx=1.0, sy=1.0, dim=1.0):
        p.put(self.c, self.at, x, y, h / self.h, rot, sx, sy, dim)


CAST = {
    "hamster": (0, (290, 125, 474, 324), "c", [(330, 126), (462, 126), (472, 210), (462, 262), (440, 312), (400, 322), (330, 318), (294, 290), (294, 220), (328, 172)]),
    "skate": (0, (296, 566, 452, 708), "c", [(290, 560), (450, 560), (450, 684), (400, 698), (320, 708), (290, 690)]),
    "star": (1, (308, 590, 392, 682)),
    "gear1": (1, (64, 64, 224, 226), "c", ring(144, 146, 77)), "gear2": (1, (218, 66, 334, 180), "c", ring(276, 122, 56)), "gear3": (1, (164, 170, 336, 340), "c", ring(250, 255, 84)),
    "bell": (1, (604, 558, 714, 682)), "flipl": (1, (334, 316, 484, 414)), "flipr": (1, (532, 316, 682, 414)), "plunger": (1, (832, 170, 918, 420)),
    "cat": (2, (384, 128, 614, 300)), "cat2": (2, (366, 540, 566, 695)), "cloud": (2, (350, 300, 612, 418)), "cloud2": (2, (636, 222, 780, 306)), "cloud3": (2, (46, 655, 242, 772)), "balloon": (2, (102, 82, 214, 290)),
    "jar": (4, (78, 108, 220, 304), "b", [(80, 110), (216, 110), (216, 302), (80, 302)]), "claw": (4, (444, 66, 552, 164)),
    "kitten": (4, (60, 616, 190, 764), "c", [(60, 632), (112, 632), (112, 640), (138, 640), (138, 616), (190, 616), (190, 764), (60, 764)]),
    "duck": (5, (48, 172, 210, 376), "b"), "bear": (5, (228, 140, 400, 380), "b"), "frog": (5, (412, 168, 568, 380), "b"), "toad": (5, (578, 148, 746, 380), "b"), "party": (5, (766, 44, 924, 380), "b"),
    "duck_": (5, (58, 612, 184, 776), "b"), "bear_": (5, (204, 580, 346, 778), "b"), "frog_": (5, (360, 608, 520, 778), "b"), "toad_": (5, (528, 586, 668, 778), "b"), "party_": (5, (696, 598, 836, 778), "b"),
    "penguin": (6, (744, 622, 876, 744), "b", [(744, 622), (876, 622), (876, 710), (840, 738), (760, 738), (744, 700)]), "floater": (6, (76, 628, 226, 760)),
    "sitter": (7, (768, 634, 892, 756), "b"), "swimmer": (7, (608, 184, 772, 324), "b", [(608, 215), (640, 184), (700, 188), (712, 240), (772, 246), (764, 300), (700, 324), (640, 314), (628, 262), (608, 242)], (), "B", dict(leak=0.32)),
    "pad": (7, (54, 698, 220, 772)), "pad2": (7, (226, 642, 342, 694)), "lotus": (7, (58, 300, 216, 410), "c", [(58, 300), (200, 300), (216, 372), (210, 410), (58, 410)]),
    "bun": (8, (408, 620, 548, 722), "b", [(408, 700), (414, 650), (440, 624), (510, 624), (540, 650), (548, 700), (520, 718), (440, 718)]), "dough": (8, (110, 648, 242, 740), "b", [(110, 720), (112, 680), (140, 650), (215, 650), (240, 680), (242, 720), (210, 738), (140, 738)]),
    "sheep": (9, (416, 676, 546, 776)), "sheep2": (9, (278, 640, 366, 754)), "sheep3": (9, (602, 664, 692, 754)), "moon": (9, (374, 618, 442, 694)), "tent": (9, (296, 24, 672, 214), "c", [(296, 24), (672, 24), (672, 170), (560, 205), (485, 214), (410, 205), (296, 170)]),
    "bunny": (0, (425, 110, 672, 488), "c", None, (), "A"), "seated": (3, (448, 385, 624, 622), "b", [(448, 385), (624, 385), (624, 556), (448, 598)], (), "A", dict(only_dark=[(515, 540), (590, 540), (562, 600), (540, 618), (515, 610)], all_=True)),
    "kitty": (6, (26, 135, 352, 524), "c", None, [[(262, 398), (372, 398), (372, 510), (262, 510)], [(313, 346), (326, 346), (326, 410), (313, 410)]], "A"),
    "tyre": (3, (538, 596, 654, 706), "c", ring(596, 650, 54)),
    "star2": (0, (372, 180, 442, 250), "c", None, (), "A"), "note": (0, (640, 235, 706, 315), "c", None, (), "A"), "notes": (0, (616, 435, 700, 515), "c", None, (), "A"),
}
_made = {}


def get(name):
    if name not in _made:
        a = list(CAST[name]) + ["c", None, (), "B", {}][len(CAST[name]) - 2:]
        _made[name] = Spr(a[0], a[1], a[2], a[3], a[4], a[5], **a[6])
    return _made[name]


if __name__ == "__main__":                       # a sheet of them all
    out = Image.new("L", (9 * 160, 160 * ((len(CAST) + 8) // 9)))
    for i, k in enumerate(CAST):
        p, s = old.Page(), get(k)
        s(p, 40, 40 if CAST[k][2:3] != ("b",) else 74, min(68, 72 * s.h / s.w))
        out.paste(p.im.crop((0, 0, 160, 160)), (i % 9 * 160, i // 9 * 160))
    out.save(sys.argv[1])
