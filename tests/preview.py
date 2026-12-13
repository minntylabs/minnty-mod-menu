#!/usr/bin/env python3
"""Draws the screens saved by the tests, in similar fonts, as tests/build/*.png.

Needs Pillow. The game's fonts differ a little, so widths are approximate.
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT = 1280, 720
FONTS = {"0": "LiberationSans-Regular.ttf", "4": "LiberationSansNarrow-Bold.ttf"}


def draw(source: Path) -> None:
    image = Image.new("RGB", (WIDTH, HEIGHT), (95, 120, 100))
    for line in source.read_text().splitlines():
        if line.startswith("rect"):
            x, y, w, h = (float(n) for n in line.split()[1:5])
            r, g, b, alpha = (int(n) for n in line.split()[5:9])
            box = [round(v) for v in ((x - w / 2) * WIDTH, (y - h / 2) * HEIGHT, (x + w / 2) * WIDTH, (y + h / 2) * HEIGHT)]
            size = (max(box[2] - box[0], 1), max(box[3] - box[1], 1))
            image.paste(Image.new("RGB", size, (r, g, b)), box[:2], Image.new("L", size, alpha))
        else:
            _, font, scale, r, g, b, centre, right, x, y, text = line.split(" ", 10)
            size = round(float(scale) * 0.0555 * HEIGHT * 1.15)
            try:
                face = ImageFont.truetype(FONTS.get(font, FONTS["0"]), size)
            except OSError:
                face = ImageFont.truetype("DejaVuSans.ttf", size)
            anchor = "ma" if centre == "1" else "ra" if right == "1" else "la"
            ImageDraw.Draw(image).text((float(x) * WIDTH, float(y) * HEIGHT), text, (int(r), int(g), int(b)), face, anchor)
    image.save(source.with_suffix(".png"))


for name in sys.argv[1:] or [p.stem for p in (Path(__file__).parent / "build").glob("*.txt")]:
    draw(Path(__file__).parent / "build" / f"{name}.txt")
