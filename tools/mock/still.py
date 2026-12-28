"""still.c's frames, inked by river.py's palette."""
from pathlib import Path
from PIL import Image
from river_ink import palette

OUT, FPS = Path("build/mock"), 25
SCENES = [("lanes", (128, 212, 255)), ("fountain", (104, 238, 150)), ("choir", (196, 164, 255))]


def frame(s, i):
    im = Image.open(OUT / f"still{s}" / f"f{i:04d}.pgm").convert("L")
    p = Image.frombytes("P", im.size, im.tobytes())
    p.putpalette(palette(SCENES[s][1]))
    return p


def row(i, size):
    im = Image.new("RGB", (3 * (size + 16) + 16, size + 32), (40, 40, 44))
    for s in range(3):
        im.paste(frame(s, i).convert("RGB").resize((size, size), Image.NEAREST), (16 + s * (size + 16), 16))
    return im


n = len(list((OUT / "still0").glob("*.pgm")))
for s, (name, _) in enumerate(SCENES):
    seq = [frame(s, i).resize((480, 480), Image.NEAREST) for i in range(n)]
    seq[0].save(OUT / f"{name}.gif", save_all=True, append_images=seq[1:], duration=1000 // FPS, loop=0)
seq = [row(i, 480).quantize(255, dither=Image.Dither.NONE) for i in range(n)]
seq[0].save(OUT / "still.gif", save_all=True, append_images=seq[1:], duration=1000 // FPS, loop=0)
sheet = Image.new("RGB", (1504, 3 * 512), (40, 40, 44))
for k, t in enumerate((4.4, 5.05, 9.0)):
    sheet.paste(row(int(t * FPS), 480), (0, k * 512))
sheet.save(OUT / "still.png")
