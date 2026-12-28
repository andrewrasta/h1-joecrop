"""The river's frames, each in its chord's ink, through the firmware's palette."""
from pathlib import Path
from PIL import Image
from river_ink import palette

OUT, FPS = Path("build/mock"), 25
INKS = [tuple(map(int, line.split())) for line in (OUT / "frames" / "inks.txt").read_text().splitlines()]


def frame(i):
    im = Image.open(OUT / "frames" / f"f{i:04d}.pgm").convert("L")
    p = Image.frombytes("P", im.size, im.tobytes())
    p.putpalette(palette(INKS[i]))
    return p.resize((480, 480), Image.NEAREST)


seq = [frame(i) for i in range(len(INKS))]
seq[0].save(OUT / "river.gif", save_all=True, append_images=seq[1:], duration=1000 // FPS, loop=0)
sheet = Image.new("RGB", (4 * 500 + 20, 2 * 500 + 20), (40, 40, 44))
for k, t in enumerate((6.5, 8.6, 15.0, 15.6, 16.4, 17.0, 18.6, 21.0)):
    sheet.paste(seq[int(t * FPS)].convert("RGB"), (20 + k % 4 * 500, 20 + k // 4 * 500))
sheet.save(OUT / "sheet.png")
