#!/usr/bin/env python3
# Copyright (C) 2026 OXT-Beyond contributors.
#
# This file is part of OXT-Beyond.
#
# OXT-Beyond is free software; you can redistribute it and/or modify it under
# the terms of the GNU General Public License v3 as published by the Free
# Software Foundation.
#
# OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
# WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
# FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
# details.
#
# You should have received a copy of the GNU General Public License
# along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

"""Makes the two fonts beside this file. They are OXT-Beyond's own: a
few boxes drawn by the lines below, there so that the tests of
thirdparty/libcairo have a CFF font and a Type 1 font to embed (the
repository's other fonts are all TrueType).

  oxt-tiny-cff.otf.fixture  OpenType with CFF outlines; needs fontTools
  oxt-tiny.pfb.fixture      Type 1, binary; made by this file alone

(".fixture" keeps them out of the lists of the repository's fonts that
other tests hold answers for.) The tests read the two files and never
run this; it is kept so that the fonts can be made again.

  python3 make_fonts.py
"""

import os
import struct

HERE = os.path.dirname(os.path.abspath(__file__))

# name: (advance, the box's left, bottom, right, top; none for no outline)
GLYPHS = (
    ('.notdef', 500, (50, 0, 450, 700)),
    ('space', 300, None),
    ('A', 600, (100, 0, 500, 600)),
    ('B', 620, (80, 0, 540, 650)),
    ('C', 640, (60, 0, 580, 300)),
    ('a', 520, (70, 0, 450, 420)),
    ('b', 540, (70, 0, 470, 640)),
    ('one', 560, (200, 0, 360, 660)),
)
CHARACTERS = {' ': 'space', 'A': 'A', 'B': 'B', 'C': 'C', 'a': 'a', 'b': 'b', '1': 'one'}


def make_cff(path):
    from fontTools.fontBuilder import FontBuilder
    from fontTools.pens.t2CharStringPen import T2CharStringPen

    builder = FontBuilder(1000, isTTF=False)
    builder.setupGlyphOrder([name for name, _, _ in GLYPHS])
    builder.setupCharacterMap({ord(c): name for c, name in CHARACTERS.items()})
    charstrings = {}
    for name, advance, box in GLYPHS:
        pen = T2CharStringPen(advance, None)
        if box:
            left, bottom, right, top = box
            pen.moveTo((left, bottom))
            pen.lineTo((right, bottom))
            pen.lineTo((right, top))
            pen.lineTo((left, top))
            pen.closePath()
        charstrings[name] = pen.getCharString()
    builder.setupCFF('OxtTiny', {'FullName': 'Oxt Tiny', 'FamilyName': 'Oxt Tiny', 'Weight': 'Regular'},
                     charstrings, {})
    builder.setupHorizontalMetrics({name: (advance, box[0] if box else 0) for name, advance, box in GLYPHS})
    builder.setupHorizontalHeader(ascent=800, descent=-200)
    builder.setupNameTable({'familyName': 'Oxt Tiny', 'styleName': 'Regular', 'psName': 'OxtTiny'})
    builder.setupOS2(sTypoAscender=800, sTypoDescender=-200, usWinAscent=800, usWinDescent=200)
    builder.setupPost()
    builder.font['head'].created = builder.font['head'].modified = 0
    builder.save(path)


def number(value):
    """A Type 1 charstring's number."""
    if -107 <= value <= 107:
        return bytes([value + 139])
    if 108 <= value <= 1131:
        value -= 108
        return bytes([(value >> 8) + 247, value & 255])
    if -1131 <= value <= -108:
        value = -value - 108
        return bytes([(value >> 8) + 251, value & 255])
    return b'\xff' + struct.pack('>i', value)


def encrypt(data, key):
    """Type 1's cipher; four bytes go before the data, as the format asks."""
    out = bytearray()
    for byte in b'\x00\x00\x00\x00' + data:
        cipher = byte ^ (key >> 8)
        key = ((cipher + key) * 52845 + 22719) & 0xFFFF
        out.append(cipher)
    return bytes(out)


def charstring(advance, box):
    HSBW, RMOVETO, RLINETO, CLOSEPATH, ENDCHAR = b'\x0d', b'\x15', b'\x05', b'\x09', b'\x0e'
    if box is None:
        return number(0) + number(advance) + HSBW + ENDCHAR
    left, bottom, right, top = box
    return (number(left) + number(advance) + HSBW
            + number(0) + number(bottom) + RMOVETO
            + number(right - left) + number(0) + RLINETO
            + number(0) + number(top - bottom) + RLINETO
            + number(left - right) + number(0) + RLINETO
            + CLOSEPATH + ENDCHAR)


def type1(charstrings=None, subrs=None):
    """The Type 1 font's bytes. charstrings: {glyph name: charstring}, in
    place of the boxes of those glyphs; subrs: the subroutines'
    charstrings, in place of the one that returns. The tests of
    tools/ci/tests/test_cairo_pdf.py make damaged fonts with these."""
    header = (b'%!PS-AdobeFont-1.0: OxtTiny 001.000\n'
              b'11 dict begin\n'
              b'/FontInfo 3 dict dup begin\n'
              b'/FullName (Oxt Tiny) readonly def\n'
              b'/FamilyName (Oxt Tiny) readonly def\n'
              b'/Weight (Regular) readonly def\n'
              b'end readonly def\n'
              b'/FontName /OxtTiny def\n'
              b'/PaintType 0 def\n'
              b'/FontType 1 def\n'
              b'/FontMatrix [0.001 0 0 0.001 0 0] readonly def\n'
              b'/Encoding StandardEncoding def\n'
              b'/FontBBox {0 0 640 700} readonly def\n'
              b'currentdict end\n'
              b'currentfile eexec\n')
    RETURN = b'\x0b'
    subrs = [RETURN] if subrs is None else subrs
    private = (b'dup /Private 8 dict dup begin\n'
               b'/RD {string currentfile exch readstring pop} executeonly def\n'
               b'/ND {noaccess def} executeonly def\n'
               b'/NP {noaccess put} executeonly def\n'
               b'/BlueValues [] def\n'
               b'/password 5839 def\n'
               b'/MinFeature {16 16} def\n'
               b'/Subrs %d array\n' % len(subrs))
    for number, subr in enumerate(subrs):
        code = encrypt(subr, 4330)
        private += b'dup %d %d RD ' % (number, len(code)) + code + b' NP\n'
    private += b'ND\n'
    private += b'2 index /CharStrings %d dict dup begin\n' % len(GLYPHS)
    for name, advance, box in GLYPHS:
        code = encrypt((charstrings or {}).get(name) or charstring(advance, box), 4330)
        private += b'/%s %d RD ' % (name.encode('ascii'), len(code)) + code + b' ND\n'
    private += (b'end\n'
                b'end\n'
                b'readonly put\n'
                b'noaccess put\n'
                b'dup /FontName get exch definefont pop\n'
                b'mark currentfile closefile\n')
    binary = encrypt(private, 55665)
    trailer = (b'0' * 64 + b'\n') * 8 + b'cleartomark\n'
    font = b''
    for kind, data in ((1, header), (2, binary), (1, trailer)):
        font += b'\x80' + bytes([kind]) + struct.pack('<I', len(data)) + data
    return font + b'\x80\x03'


def make_type1(path):
    with open(path, 'wb') as f:
        f.write(type1())


if __name__ == '__main__':
    make_type1(os.path.join(HERE, 'oxt-tiny.pfb.fixture'))
    make_cff(os.path.join(HERE, 'oxt-tiny-cff.otf.fixture'))
