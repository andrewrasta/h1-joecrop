"""An instrument's ink as the firmware shows it (core/ui.c build_palette, RGB565), for Pillow."""


def palette(ink):
    pal = []
    for i in range(256):
        x = i / 255
        v = x + ((x ** 0.5) - x) * 0.3
        for c, top in zip(ink, (31, 63, 31)):
            pal.append(round(int(c * v * top / 255 + 0.5) * 255 / top))
    return pal
