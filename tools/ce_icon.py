"""Pack the Windows CE icons and Windows Mobile display setting."""
import struct
import sys
from pathlib import Path

from PIL import Image


def bitmap(size, width):
    with Image.open(f"res/art/icon-{width}.png") as icon:
        assert icon.mode == "P" and icon.width <= size and icon.height <= size
        colours = icon.getpalette()
        indices = sorted(icon.getcolors(), key=lambda entry: entry[1])
        assert len(indices) <= 16 and indices[0][1] == 0
        palette = bytearray(64)
        lookup = {}
        for i, (_, k) in enumerate(indices):
            lookup[k] = i
            if k:
                palette[4*i:4*i+3] = bytes(colours[k*3:k*3+3][::-1])
        rows = Image.new("P", (size, size), 0)
        rows.paste(icon, ((size-icon.width)//2, (size-icon.height)//2))

    # CE uses bottom-up 4-bit colour and a DWORD-aligned AND mask.
    pixels = bytearray()
    mask = bytearray()
    for y in reversed(range(size)):
        bits = 0
        for x in range(size):
            index = lookup[rows.getpixel((x, y))]
            if x % 2 == 0:
                pixels.append(0)
            pixels[-1] |= index << (0 if x % 2 else 4)
            if not index:
                bits |= 1 << (31-x)
        mask += bits.to_bytes(4, "big")
    header = struct.pack("<IiiHHIIiiII", 40, size, 2*size, 1, 4, 0,
                         len(pixels)+len(mask), 0, 0, 0, 0)
    return header + palette + pixels + mask


def identifier(value):
    if isinstance(value, int):
        return struct.pack("<HH", 0xffff, value)
    return (value + "\0").encode("utf-16le")


def resource(kind, name, data, flags=0):
    ids = identifier(kind) + identifier(name)
    ids += bytes(-len(ids) % 4)
    header = struct.pack("<II", len(data), 24 + len(ids)) + ids
    header += struct.pack("<IHHII", 0, flags, 0, 0, 0)
    return header + data + bytes(-len(data) % 4)


def icon():
    result = resource(0, 0, b"")
    group = struct.pack("<HHH", 0, 1, 2)
    for number, (size, width) in enumerate(((32, 30), (16, 15)), 1):
        data = bitmap(size, width)
        result += resource(3, number, data, 0x1010)  # RT_ICON
        group += struct.pack("<BBBBHHIH", size, size, 16, 0, 1, 4, len(data), number)
    return result + resource(14, 1, group, 0x1030)  # RT_GROUP_ICON


if __name__ == "__main__":
    resources = icon()
    if "--mobile" in sys.argv[2:]:
        # Ask Windows Mobile for native pixels on high-resolution displays.
        resources += resource("CEUX", "HI_RES_AWARE", b"\x01\x00", 0x1030)
    Path(sys.argv[1]).write_bytes(resources)
