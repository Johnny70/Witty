# MODULE: tools/make_cat_logo
# RESPONSIBILITY: Draw img/witty-cat.png (the welcome screen logo) from a pixel-art cat; run by hand when the cat changes.
# DEPENDS ON: Pillow
# EXPOSES: command line: python tools/make_cat_logo.py
from PIL import Image

CAT = [
    "..##..............##..",
    "..####..........####..",
    "..#dd###......###dd#..",
    "..#dddd########dddd#..",
    "..##dddd######dddd##..",
    "..##################..",
    ".####################.",
    ".####ww########ww####.",
    ".###wwpp######wwpp###.",
    ".###wwpp######wwpp###.",
    ".####ww########ww####.",
    ".####################.",
    "w.########nn########.w",
    ".w########nn########w.",
    "w.###m############m#.w",
    "..####mmmmmmmmmmmm###.",
    "...##################.",
    ".....##############...",
]
CELL = 11
SIZE = 256
STOPS = [(0.0, (0, 220, 255)), (0.5, (160, 100, 255)), (1.0, (255, 150, 70))]


def gradient(position: float) -> tuple:
    position = max(0.0, min(1.0, position))
    for (start, first), (end, second) in zip(STOPS, STOPS[1:]):
        if position <= end:
            blend = (position - start) / (end - start)
            return tuple(round(a + (b - a) * blend) for a, b in zip(first, second))
    return STOPS[-1][1]


def pixel_color(symbol: str, column: int, row: int, width: int, height: int):
    if symbol == ".":
        return None
    if symbol == "#":
        return gradient((column / width + row / height) / 2.0)
    if symbol == "d":
        return (70, 40, 120)
    if symbol == "w":
        return (255, 255, 255)
    if symbol == "p":
        return (20, 20, 40)
    if symbol == "n":
        return (255, 120, 170)
    if symbol == "m":
        return (40, 30, 70)
    raise ValueError("unknown symbol " + symbol)


def main() -> None:
    width = len(CAT[0])
    height = len(CAT)
    for line in CAT:
        assert len(line) == width, line
    image = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    left = (SIZE - width * CELL) // 2
    top = (SIZE - height * CELL) // 2
    for row, line in enumerate(CAT):
        for column, symbol in enumerate(line):
            color = pixel_color(symbol, column, row, width, height)
            if color is None:
                continue
            for y in range(CELL):
                for x in range(CELL):
                    image.putpixel((left + column * CELL + x, top + row * CELL + y), color + (255,))
    image.save("img/witty-cat.png")


main()
