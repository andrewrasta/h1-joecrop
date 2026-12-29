"""The pictures of calm.c: runs them to a slow progression, and colours the frames. calm.py [NAME...]"""
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from PIL import Image

OUT, FPS = Path("build/mock/calm"), 30
Q, T0 = 0.60, 1.2
EV = []
def note(q, k, v, l, mel=0): EV.append((T0 + q * Q, k, v, l * Q, mel))
CH = [(38, (53, 57, 60, 64), 46), (43, (53, 57, 59, 64), 54), (36, (52, 55, 59, 62), 60), (45, (55, 60, 64, 67), 72),
      (41, (57, 60, 64, 67), 88), (40, (55, 59, 62, 67), 100), (45, (55, 58, 61, 64), 118), (38, (53, 57, 60, 64), 50)]
for b, (lo, ch, v) in enumerate(CH):
    o, last = b * 4, b == 7
    note(o, lo, v, 6 if last else 3.8)
    for i, k in enumerate(ch): note(o + 0.06 * i, k, v - 6 + 2 * i, 6 if last else 3.6)
for q, k, l, v in [(1.5, 69, .9, 58), (2.5, 72, 1.4, 66), (5, 71, .9, 66), (6, 69, .4, 60), (6.5, 64, 1.4, 62), (9, 67, .9, 70), (10, 71, 1.8, 80), (13, 72, .4, 82), (13.5, 74, .4, 88), (14, 76, 1.8, 98),
                   (17, 77, .9, 104), (18, 76, .4, 98), (18.5, 72, 1.3, 100), (21, 74, .9, 110), (22, 71, .4, 104), (22.5, 67, 1.3, 106), (25, 76, .9, 122), (26, 73, .4, 116), (26.5, 70, 1.3, 112), (29, 69, 4, 56)]:
    note(q, k, v, l, 1)
EV.sort()
SECS = T0 + 34 * Q + 4.4
RAMPS = {
    "tine": [(0, 5, 3, 6), (40, 52, 20, 18), (110, 170, 70, 30), (175, 244, 148, 60), (225, 255, 214, 140), (255, 255, 250, 232)],
    "cat": [(0, 8, 8, 28), (26, 18, 18, 52), (70, 52, 52, 118), (120, 118, 104, 184), (175, 214, 174, 204), (215, 255, 222, 176), (255, 255, 250, 226)],
    "puffs": [(0, 6, 14, 24), (30, 12, 36, 52), (85, 28, 92, 108), (130, 92, 166, 146), (170, 196, 206, 150), (210, 255, 214, 150), (255, 255, 250, 230)],
    "fluff": [(0, 24, 10, 44), (40, 60, 28, 96), (90, 122, 62, 160), (135, 196, 104, 190), (180, 250, 160, 190), (220, 255, 212, 196), (255, 255, 250, 238)],
    "jellies": [(0, 4, 10, 40), (40, 10, 34, 92), (90, 30, 86, 158), (135, 110, 116, 214), (180, 240, 140, 206), (220, 255, 204, 210), (255, 255, 252, 236)],
    "hills": [(0, 20, 26, 60), (45, 34, 66, 96), (90, 62, 118, 118), (130, 140, 158, 120), (170, 236, 168, 132), (212, 255, 206, 158), (255, 255, 250, 232)],
    "bedtime": [(0, 12, 12, 44), (30, 28, 30, 84), (75, 72, 70, 150), (115, 146, 98, 176), (155, 238, 138, 128), (195, 255, 190, 150), (228, 255, 232, 204), (255, 255, 252, 242)],
    "house": [(0, 10, 10, 34), (35, 34, 26, 68), (75, 84, 48, 96), (115, 158, 82, 98), (155, 234, 134, 88), (195, 255, 192, 112), (228, 255, 230, 170), (255, 255, 252, 230)],
    "otters": [(0, 6, 8, 36), (30, 16, 34, 82), (60, 22, 78, 124), (90, 38, 146, 152), (117, 116, 236, 176), (134, 112, 74, 80), (172, 184, 130, 104), (214, 250, 218, 178), (255, 255, 253, 242)],
    "bath": [(0, 26, 24, 62), (60, 48, 96, 142), (90, 78, 146, 180), (118, 122, 192, 204), (150, 208, 146, 142), (182, 246, 178, 160), (218, 255, 220, 190), (255, 255, 253, 246)],
}


def palette(ramp):
    pal = []
    for i in range(256):
        a, b = next((a, b) for a, b in zip(ramp, ramp[1:]) if i <= b[0])
        u = (i - a[0]) / (b[0] - a[0])
        for c, top in zip((1, 2, 3), (31, 63, 31)):
            pal.append(round(round((a[c] + (b[c] - a[c]) * u) * top / 255) * 255 / top))
    return pal


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    text = "\n".join(f"{t:.4f} {k} {v} {l:.3f} {m}" for t, k, v, l, m in EV)
    subprocess.run("clang -std=c99 -O2 -Wall -Wextra -Wdouble-promotion -Wshadow -Wcast-align -Werror=cast-align -ffp-contract=off "
                   "tools/mock/calm.c core/gfx.c -o build/mock/calm/calm".split(), check=True)

    def go(s):
        name, ramp = list(RAMPS.items())[s]
        d = OUT / name
        d.mkdir(parents=True, exist_ok=True)
        for f in d.glob("f*.p*"):
            f.unlink()
        subprocess.run([str(OUT / "calm"), str(s), str(d), str(FPS), str(SECS)], input=text.encode(), check=True)
        pal = palette(ramp)
        for i in range(int(FPS * SECS)):
            im = Image.open(d / f"f{i:04d}.pgm")
            p = Image.frombytes("P", im.size, im.tobytes())
            p.putpalette(pal)
            p.resize((480, 480), Image.NEAREST).convert("RGB").save(d / f"f{i:04d}.png", compress_level=1)
        sheet = Image.new("RGB", (4 * 490 + 10, 2 * 490 + 10), (50, 50, 54))
        for k, t in enumerate((0.8, 2.9, 5.3, 9.9, 13.1, 16.6, 19.0, 25.0)):
            sheet.paste(Image.open(d / f"f{int(t * FPS):04d}.png"), (10 + k % 4 * 490, 10 + k // 4 * 490))
        sheet.save(OUT / f"{name}-sheet.png")

    with ThreadPoolExecutor(3) as ex:
        list(ex.map(go, [i for i, n in enumerate(RAMPS) if n in (sys.argv[1:] or RAMPS)]))
