#!/usr/bin/env python3
"""Makes boxes.ttf, the font of the tests of text: letters, digits, some marks and a space as plain boxes, and no sharp s.

Its family is "HackCAD Test Boxes" and it is made here from nothing, so it needs no licence of another font. A capital is 700 units
high of 1000, a small letter 500. Run it again after a change: python3 make_boxes.py
"""
import pathlib
import struct

UNITS, CAPITAL, SMALL = 1000, 700, 500
CHARACTERS = [" "] + [chr(c) for c in range(0x21, 0x7F)]
FAMILY = "HackCAD Test Boxes"


def box(left, bottom, right, top):
    """One contour of four corners, clockwise as TrueType wants it."""
    corners = [(left, bottom), (left, top), (right, top), (right, bottom)]
    data = struct.pack(">hhhhh", 1, left, bottom, right, top) + struct.pack(">HH", 3, 0) + b"\x01" * 4
    for axis in (0, 1):
        before = 0
        for corner in corners:
            data += struct.pack(">h", corner[axis] - before)
            before = corner[axis]
    return data + b"\0" * (-len(data) % 4)


def tables():
    glyphs = [box(50, 0, 450, CAPITAL)]  # .notdef
    for character in CHARACTERS:
        glyphs.append(b"" if character == " " else box(50, 0, 550, SMALL if character.islower() else CAPITAL))
    places, glyf = [0], b""
    for glyph in glyphs:
        glyf += glyph
        places.append(len(glyf))
    count, first, last = len(glyphs), ord(CHARACTERS[0]), ord(CHARACTERS[-1])

    segments = struct.pack(">HHHHHHH", 4, 32, 0, 4, 4, 1, 0)
    segments += struct.pack(">HHHHHhhHH", last, 0xFFFF, 0, first, 0xFFFF, 1 - first, 1, 0, 0)
    cmap = struct.pack(">HH", 0, 2) + struct.pack(">HHI", 0, 3, 20) + struct.pack(">HHI", 3, 1, 20) + segments

    texts = {1: FAMILY, 2: "Regular", 3: FAMILY + " 1", 4: FAMILY, 5: "Version 1.0", 6: "HackCADTestBoxes"}
    records, strings = b"", b""
    for number, text in texts.items():
        encoded = text.encode("utf-16-be")
        records += struct.pack(">HHHHHH", 3, 1, 0x409, number, len(encoded), len(strings))
        strings += encoded
    name = struct.pack(">HHH", 0, len(texts), 6 + len(records)) + records + strings

    os2 = struct.pack(">HhHHH", 4, 600, 400, 5, 0) + struct.pack(">10h", *[100] * 10) + struct.pack(">h", 0) + b"\0" * 10
    os2 += struct.pack(">IIII", 1, 0, 0, 0) + b"HCAD" + struct.pack(">HHH", 0x40, first, last)
    os2 += struct.pack(">hhhHH", 800, -200, 0, 800, 200) + struct.pack(">II", 1, 0) + struct.pack(">hhHHH", SMALL, CAPITAL, 0, 32, 1)
    return {
        b"OS/2": os2,
        b"cmap": cmap,
        b"glyf": glyf,
        b"head": struct.pack(">IIIIHHqqhhhhHHhhh", 0x10000, 0x10000, 0, 0x5F0F3CF5, 3, UNITS, 0, 0, 50, 0, 550, CAPITAL, 0, 8, 2, 1, 0),
        b"hhea": struct.pack(">IhhhHhhhhhh4hhH", 0x10000, 800, -200, 0, 600, 50, 50, 550, 1, 0, 0, 0, 0, 0, 0, 0, count),
        b"hmtx": struct.pack(">Hh", 600, 50) * count,
        b"loca": struct.pack(f">{len(places)}I", *places),
        b"maxp": struct.pack(">IHHHHHHHHHHHHHH", 0x10000, count, 4, 1, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0),
        b"name": name,
        b"post": struct.pack(">IIhhIIIII", 0x30000, 0, -100, 50, 0, 0, 0, 0, 0),
    }


def checksum(data):
    data += b"\0" * (-len(data) % 4)
    return sum(struct.unpack(f">{len(data) // 4}I", data)) & 0xFFFFFFFF


def font():
    parts = tables()
    start = 12 + 16 * len(parts)
    index, body = b"", b""
    for tag, data in sorted(parts.items()):
        index += tag + struct.pack(">III", checksum(data), start + len(body), len(data))
        body += data + b"\0" * (-len(data) % 4)
    made = struct.pack(">IHHHH", 0x10000, len(parts), 128, 3, 16 * len(parts) - 128) + index + body
    at = start + sum(len(parts[tag]) + -len(parts[tag]) % 4 for tag in sorted(parts) if tag < b"head") + 8
    return made[:at] + struct.pack(">I", (0xB1B0AFBA - checksum(made)) & 0xFFFFFFFF) + made[at + 4 :]


if __name__ == "__main__":
    pathlib.Path(__file__).with_name("boxes.ttf").write_bytes(font())
