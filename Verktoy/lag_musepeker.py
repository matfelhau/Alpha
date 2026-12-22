"""Tegner musepekerne i Content/Meny/Peker. Kjoeres paa nytt bare naar utseendet skal endres: python3 Verktoy/lag_musepeker.py"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

INK = (21, 23, 43, 255)
GOLD = (242, 208, 138, 255)
CREAM = (255, 246, 227, 255)
# Pekeren er tegnet i 48 x 48. Spissen, der klikket treffer, er i (4, 4). Se MenyPeker::HotSpot.
SIZE = 48
OVER = 8
BLADE = [(4, 4), (32, 17), (19, 20), (16, 33)]
SCALES = {"": 1.0, "@1.25x": 1.25, "@1.5x": 1.5, "@2x": 2.0}


def draw(scale, clickable):
    unit = scale * OVER
    side = round(SIZE * unit)

    def at(points):
        return [(x * unit, y * unit) for x, y in points]

    def outline(canvas, points, color, width):
        placed = at(points)
        canvas.line(placed + placed[:2], fill=color, width=round(width * unit), joint="curve")

    shadow = Image.new("RGBA", (side, side))
    ImageDraw.Draw(shadow).polygon([(x + 1.5 * unit, y + 2.5 * unit) for x, y in at(BLADE)], fill=(10, 12, 28, 150))
    image = shadow.filter(ImageFilter.GaussianBlur(1.6 * unit))
    canvas = ImageDraw.Draw(image)
    outline(canvas, BLADE, INK, 5.0)
    canvas.polygon(at(BLADE), fill=GOLD if clickable else INK)
    # Lys og skygge paa hver side av midten, som et slipt blad.
    canvas.polygon(at([BLADE[0], BLADE[1], BLADE[2]]), fill=CREAM if clickable else (52, 57, 98, 255))
    outline(canvas, BLADE, GOLD, 1.8)
    # Ruteren fra menyene. Den lyser naar noe kan klikkes.
    x, y, radius = 31, 32, 6 if clickable else 4.5
    gem = [(x, y - radius), (x + radius, y), (x, y + radius), (x - radius, y)]
    outline(canvas, gem, INK, 3.6)
    canvas.polygon(at(gem), fill=CREAM if clickable else INK)
    outline(canvas, gem, GOLD, 1.6)
    return image.resize((round(SIZE * scale), round(SIZE * scale)), Image.LANCZOS)


def main():
    folder = Path(__file__).resolve().parent.parent / "Content" / "Meny" / "Peker"
    folder.mkdir(parents=True, exist_ok=True)
    for name, clickable in (("peker_vanlig", False), ("peker_valg", True)):
        for suffix, scale in SCALES.items():
            draw(scale, clickable).save(folder / f"{name}{suffix}.png")


if __name__ == "__main__":
    main()
