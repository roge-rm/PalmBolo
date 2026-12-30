"""Pack PalmBolo's two sizes of art into Windows CE tiles, one cell per row."""
import os
from art2palm import ART, COLS, Image, load_palette


def sheet(name, size, grey):
    with Image.open(os.path.join(ART, f"{name}{size}.png")) as im:
        assert im.mode == "P" and im.width == size * COLS
        mats = load_palette()
        pixels = {}
        for index, (material, (r, g, b), _, g4, _) in mats.items():
            colour = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
            value = g4 if grey else colour
            if material == "clear":
                value = 4 if grey else 0xf81f
            pixels[index] = str(value)
        print(f"static const Pixel {name}{size}[][{size * size}] = {{")
        for y in range(0, im.height, size):
            for x in range(0, im.width, size):
                print("{")
                for row in range(y, y + size):
                    print(",".join(pixels[im.getpixel((col, row))] for col in range(x, x + size)) + ",")
                print("},")
        print("};")


def title(grey):
    # The first 222 lines of the Palm title sit above the menu.
    with Image.open(os.path.join(ART, "title-320.png")) as im:
        assert im.mode == "P" and im.size == (320, 320)
        mats = load_palette()
        cells = {}
        print("static const uint16_t titleMap[56][80] = {")
        for y in range(0, 222, 4):
            row = []
            for x in range(0, 320, 4):
                tile = im.crop((x, y, x + 4, y + 4)).tobytes()
                row.append(str(cells.setdefault(tile, len(cells))))
            print("{" + ",".join(row) + "},")
        print("};")
        print("static const Pixel titleCells[][16] = {")
        for tile in cells:
            pixels = []
            for index in tile:
                _, (r, g, b), _, g4, _ = mats[index]
                pixels.append(str(g4 if grey else (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)))
            print("{" + ",".join(pixels) + "},")
        print("};")


if __name__ == "__main__":
    print("#ifdef SH3")
    for grey in (True, False):
        title(grey)
        for size in (8, 16):
            for name in ("terrain", "sprites"):
                sheet(name, size, grey)
        print("#else" if grey else "#endif")
