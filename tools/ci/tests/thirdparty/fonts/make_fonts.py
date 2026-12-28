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

"""Makes the eight fonts beside this file. They are OXT-Beyond's own: a
few boxes drawn by the lines below. The first three are there so that
the tests of thirdparty/libcairo have CFF fonts and a Type 1 font to
embed (the repository's other fonts are all TrueType), the next three
so that tests/lcs/core/field/emoji-drawn.livecodescript has emoji that
are the same on every computer, and the last two so that
tests/lcs/core/field/right-to-left-places.livecodescript has Hebrew
letters in a browser, where a standalone's font has none, and
tests/lcs/core/field/joined-letters.livecodescript Arabic ones.

  oxt-tiny-cff.otf.fixture     OpenType with CFF outlines; needs fontTools
  oxt-tiny-cid.otf.fixture     the same, with its CFF outlines "CID-keyed",
                               as fonts for Chinese, Japanese and Korean
                               are; made from the one above by this file
  oxt-tiny.pfb.fixture         Type 1, binary; made by this file alone
  oxt-tiny-colour.ttf.fixture  pictures in their own colours; made by this
                               file alone
  oxt-tiny-layered.ttf.fixture the same pictures as shapes, each of one
                               colour (version 0 of the table COLR); made
                               by this file alone
  oxt-tiny-painted.ttf.fixture the same as shapes and what to paint each
                               with (its version 1); made by this file
                               alone
  oxt-tiny-letters.ttf.fixture the letters of the last test's texts, the
                               first five of Hebrew among them, each a box;
                               made by this file alone
  oxt-tiny-joined.ttf.fixture  three letters of Arabic, with another box for
                               each form that they have where they are
                               joined, and one for two of them together;
                               made by this file alone

(".fixture" keeps them out of the lists of the repository's fonts that
other tests hold answers for.) The tests read the files and never run
this; it is kept so that the fonts can be made again. They do make
damaged fonts with its functions, type1 and cff, and others of pictures
in their own colours, as emoji are, with colour.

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

# The pictures of the last font, for text of 40 pixels: one is as large as its
# letter's place, the other around it. (Their characters are of those that are
# for everybody's own use: Pango looks for emoji in one font only, the
# computer's, whatever font the text is in.)
PICTURES = {'\ue000': (40, 0, 32, 40, 40), '\ue001': (40, -4, 36, 48, 48)}

# The letters of the last font, and how wide each is, in thousandths of its size: no
# two are the same, so that a place that is a letter off is seen
LETTERS = {letter: 400 + 30 * i for i, letter in enumerate(' *.12abcdefnosw\u05d0\u05d1\u05d2\u05d3\u05d4')}

# Letters of Arabic, and how wide each is alone, at the end of joined letters (fina), at
# their beginning (init) and between two (medi). No two widths are the same here either
JOINED = {' ': {'isol': 320}, '.': {'isol': 160}, 'a': {'isol': 420},
          '\u0627': {'isol': 200, 'fina': 260},
          '\u0628': {'isol': 740, 'fina': 660, 'init': 300, 'medi': 360},
          '\u0644': {'isol': 580, 'fina': 540, 'init': 240, 'medi': 280}}
# Two that have one box together: lam and alef
LIGATURES = {'\u0644\u0627': {'isol': 520, 'fina': 480}}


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


def type1(charstrings=None, subrs=None, private_entries=b'', names=None, encrypted=encrypt):
    """The Type 1 font's bytes. charstrings: {glyph name: charstring}, in
    place of the boxes of those glyphs; subrs: the subroutines'
    charstrings, in place of the one that returns; private_entries: more
    of the private dictionary, as text; names: {glyph name: another name
    for it}; encrypted: what makes a charstring's bytes in the font (the
    cipher). The tests of tools/ci/tests/test_cairo_pdf.py make damaged
    fonts with these."""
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
               + private_entries +
               b'/Subrs %d array\n' % len(subrs))
    for number, subr in enumerate(subrs):
        code = encrypted(subr, 4330)
        private += b'dup %d %d RD ' % (number, len(code)) + code + b' NP\n'
    private += b'ND\n'
    private += b'2 index /CharStrings %d dict dup begin\n' % len(GLYPHS)
    for name, advance, box in GLYPHS:
        code = encrypted((charstrings or {}).get(name) or charstring(advance, box), 4330)
        private += b'/%s %d RD ' % ((names or {}).get(name, name).encode('ascii'), len(code)) + code + b' ND\n'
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


def type2_number(value):
    """The number of a CFF font's charstring."""
    return number(value) if -1131 <= value <= 1131 else b'\x1c' + struct.pack('>h', value)


def type2_charstring(advance, box):
    """A glyph of a CFF font: its width, and its box."""
    RMOVETO, RLINETO, ENDCHAR = b'\x15', b'\x05', b'\x0e'
    n = type2_number
    if box is None:
        return n(advance) + ENDCHAR
    left, bottom, right, top = box
    return (n(advance) + n(left) + n(bottom) + RMOVETO
            + n(right - left) + n(0) + n(0) + n(top - bottom) + n(left - right) + n(0) + RLINETO + ENDCHAR)


def cff_index(items):
    """CFF's array of pieces of data."""
    if not items:
        return b'\x00\x00'
    ends = [1]
    for item in items:
        ends.append(ends[-1] + len(item))
    return struct.pack('>HB', len(items), 4) + b''.join(struct.pack('>I', end) for end in ends) + b''.join(items)


def cff_entry(operator, *operands):
    """An entry of a CFF dictionary; each number takes five bytes, so that
    where things are does not change how long the dictionary is."""
    return b''.join(b'\x1d' + struct.pack('>i', operand) for operand in operands) + bytes(operator)


# The operators of a CFF font's dictionaries, for the damaged ones too
CFF_CHARSET, CFF_CHARSTRINGS, CFF_PRIVATE, CFF_SUBRS = b'\x0f', b'\x11', b'\x12', b'\x13'
CFF_ROS, CFF_CID_COUNT, CFF_FDARRAY, CFF_FDSELECT = b'\x0c\x1e', b'\x0c\x22', b'\x0c\x24', b'\x0c\x25'


def cff(cid=False, charstrings=None, subrs=None, global_subrs=(), names=(b'OxtTiny',), top_entries=b'',
        private_entries=b'', fontdict_entries=b'', without=(), fdselect=None, fontdicts=2):
    """The CFF data of the font: a bare CFF font, or an OpenType font's
    table (opentype). cid: "CID-keyed", with two font dictionaries (or
    fontdicts of them), every other glyph from the second. charstrings:
    {glyph name: charstring}, in place of the boxes of those glyphs;
    subrs, global_subrs: the subroutines' charstrings; names: the font's
    names; top_entries, private_entries, fontdict_entries: more of those
    dictionaries; without: operators that the top dictionary is to lack;
    fdselect: that table's bytes. The rest is as it should be, damaged or
    not."""
    STANDARD_STRINGS = {'space': 1, 'one': 18, 'A': 34, 'B': 35, 'C': 36, 'a': 66, 'b': 67}
    subrs = [b'\x0b'] if subrs is None else subrs
    glyphs = cff_index([(charstrings or {}).get(name) or type2_charstring(advance, box)
                        for name, advance, box in GLYPHS])
    order = [name for name, _, _ in GLYPHS][1:]
    charset = b'\x00' + b''.join(struct.pack('>H', at + 1 if cid else STANDARD_STRINGS[name])
                                 for at, name in enumerate(order))
    if fdselect is None:
        fdselect = b'\x00' + bytes(at % 2 for at in range(len(GLYPHS)))
    private = private_entries + cff_entry(CFF_SUBRS, 0)
    private = private_entries + cff_entry(CFF_SUBRS, len(private))
    privates = [private + cff_index(subrs)] * (fontdicts if cid else 1)

    def fontdict_index(at):
        return cff_index([fontdict_entries + cff_entry(CFF_PRIVATE, len(private), at + sum(len(p) for p in privates[:number]))
                          for number in range(len(privates))])

    # (the places are not known until the dictionary's length is)
    places = {}
    for _ in range(2):
        entries = []
        if cid:
            entries.append((CFF_ROS, (391, 392, 0)))
            entries.append((CFF_CID_COUNT, (len(GLYPHS),)))
        entries.append((CFF_CHARSET, (places.get('charset', 0),)))
        entries.append((CFF_CHARSTRINGS, (places.get('glyphs', 0),)))
        if cid:
            entries.append((CFF_FDARRAY, (places.get('fontdicts', 0),)))
            entries.append((CFF_FDSELECT, (places.get('fdselect', 0),)))
        else:
            entries.append((CFF_PRIVATE, (len(private), places.get('privates', 0))))
        top = b''.join(cff_entry(operator, *operands) for operator, operands in entries if operator not in without)
        font = (b'\x01\x00\x04\x04' + cff_index(list(names)) + cff_index([top + top_entries])
                + cff_index([b'Adobe', b'Identity']) + cff_index(list(global_subrs)))
        for name, data in (('charset', charset), ('fdselect', fdselect if cid else b''), ('glyphs', glyphs)):
            places[name] = len(font)
            font += data
        places['fontdicts'] = len(font)
        places['privates'] = len(font) + (len(fontdict_index(0)) if cid else 0)
        font += (fontdict_index(places['privates']) if cid else b'') + b''.join(privates)
    return font


def opentype(font, table):
    """An OpenType font's bytes with another CFF table."""
    count = struct.unpack('>H', font[4:6])[0]
    tables = []
    for at in range(12, 12 + 16 * count, 16):
        tag, _, offset, length = struct.unpack('>4sIII', font[at:at + 16])
        tables.append((tag, table if tag == b'CFF ' else font[offset:offset + length]))
    return sfnt(font[:12], tables)


def sfnt(header, tables):
    """The bytes of a TrueType or an OpenType font: its first twelve, and the
    tables, as (tag, content)."""
    directory, data = header, b''
    for tag, content in tables:
        padded = content + b'\x00' * (-len(content) % 4)
        total = sum(struct.unpack('>%dI' % (len(padded) // 4), padded)) & 0xFFFFFFFF
        directory += struct.pack('>4sIII', tag, total, 12 + 16 * len(tables) + len(data), len(content))
        data += padded
    return directory + data


def truetype(tables):
    """The bytes of a font with these tables: {tag: content}."""
    return sfnt(struct.pack('>IHHHH', 0x10000, len(tables), 0, 0, 0), sorted(tables.items()))


def naming(family, macintosh=False):
    """A font's table of names; no table if it has none. macintosh: with the
    names of an old Mac too, which the web and the Android engine look for."""
    if not family:
        return {}
    texts = [(1, family), (2, 'Regular'), (4, family), (6, family.replace(' ', ''))]
    entries, letters = b'', b''
    for system, encoding in ([((1, 0, 0), 'mac-roman')] if macintosh else []) + [((3, 1, 0x409), 'utf-16-be')]:
        for number, text in texts:
            encoded = text.encode(encoding)
            entries += struct.pack('>HHHHHH', *system, number, len(encoded), len(letters))
            letters += encoded
    return {b'name': struct.pack('>HHH', 0, len(entries) // 12, 6 + len(entries)) + entries + letters}


def header(places):
    """A font's table head, for letters of 1000 units; places: how its table
    loca is written."""
    return struct.pack('>IIIIHH16x4hHHhhh', 0x10000, 0, 0, 0x5F0F3CF5, 0, 1000, 0, 0, 1000, 1000, 0, 8, 2, places, 0)


def lines(pixels, below, glyphs, room=0):
    """A font's table hhea: how high its lines are, and how many glyphs it has.
    room: what a line has above that, as the fonts of most texts do."""
    return struct.pack('>IhhhH6h8xhH', 0x10000, 1000 - below * 1000 // pixels + room, -below * 1000 // pixels, 0, 2000,
                       0, 0, 1000, 1, 0, 0, 0, glyphs)


def characters(order):
    """A font's table cmap: glyph 1 and those after it are for these characters."""
    groups = b''.join(struct.pack('>III', ord(character), ord(character), i + 1) for i, character in enumerate(order))
    return struct.pack('>HHHHI', 0, 1, 3, 10, 12) + struct.pack('>HHIII', 12, 0, 16 + len(groups), 0, len(order)) + groups


def colour(pictures, pixels, family=None, below=0):
    """A font of pictures in their own colours and with no outlines, as fonts
    of emoji are on Linux and Android. pictures: {character: (advance, left,
    top, width, height)}, in the pixels of a letter that is so many pixels
    high, left and top from the letter's place on. Each is red, and blue in
    its upper left quarter. family: the name to ask for the font by; below:
    how many of a line's pixels are below its letters' places."""
    order = sorted(pictures)
    data, places = struct.pack('>HH', 3, 0), []
    for character in order:
        advance, left, top, width, height = pictures[character]
        places.append(len(data))
        data += struct.pack('>BBbbB', height, width, left, top, advance)
        for y in range(height):
            for x in range(width):
                # (blue, green, red, and how much of it shows)
                data += b'\xff\0\0\xff' if 2 * x < width and 2 * y < height else b'\0\0\xff\xff'
    index = struct.pack('>HHI', 1, len(order), 8) + struct.pack('>HHI', 1, 1, 0)
    index += struct.pack('>%dI' % (len(order) + 1), *places, len(data))
    line = struct.pack('>bbB9x', pixels - below, -below, pixels)
    strike = struct.pack('>IIII', 8 + 48, len(index), 1, 0) + line + line
    strike += struct.pack('>HHBBBb', 1, len(order), pixels, pixels, 32, 1)
    return truetype({
        **naming(family),
        b'head': header(0),
        b'hhea': lines(pixels, below, len(order) + 1),
        b'hmtx': struct.pack('>Hh', 1000, 0) + b''.join(
            struct.pack('>Hh', pictures[x][0] * 1000 // pixels, pictures[x][1] * 1000 // pixels) for x in order),
        b'maxp': struct.pack('>IH', 0x5000, len(order) + 1),
        b'cmap': characters(order),
        b'CBLC': struct.pack('>HHI', 3, 0, 1) + strike + index,
        b'CBDT': data})


def outline(points):
    """A glyph of a TrueType font: these points and the lines between them."""
    xs, ys = [x for x, _ in points], [y for _, y in points]
    deltas = [[b - a for a, b in zip([0] + of, of)] for of in (xs, ys)]
    data = struct.pack('>5hHH', 1, min(xs), min(ys), max(xs), max(ys), len(points) - 1, 0) + b'\1' * len(points)
    data += b''.join(struct.pack('>%dh' % len(points), *of) for of in deltas)
    return data + b'\0' * (-len(data) % 4)


def box(left, top, right, bottom):
    return outline([(left, bottom), (left, top), (right, top), (right, bottom)])


def outlines(glyphs, metrics):
    """The tables of a font with these outlines, and with the advance and the
    left side of each."""
    places = [sum(map(len, glyphs[:i])) for i in range(len(glyphs) + 1)]
    return {
        b'head': header(1),
        b'hmtx': b''.join(struct.pack('>Hh', *of) for of in metrics),
        b'maxp': struct.pack('>I14H', 0x10000, len(glyphs), 4, 1, 0, 0, 2, *[0] * 8),
        b'glyf': b''.join(glyphs),
        b'loca': struct.pack('>%dI' % len(places), *places)}


def letters(widths, family):
    """A font of letters that are boxes, half as high as its size. widths:
    {character: advance}, in thousandths of the size."""
    order = sorted(widths)
    return truetype({
        **naming(family, macintosh=True),
        **outlines([b''] + [b'' if character == ' ' else box(50, 500, widths[character] - 50, 0) for character in order],
                   [(500, 0)] + [(widths[character], 50) for character in order]),
        b'hhea': lines(1000, 200, len(order) + 1, room=200),
        b'cmap': characters(order)})


def tables(entries, start=b'', shared=b''):
    """Some tables of an OpenType font's layout, after the count of them and
    where each is: from start on, which is what comes before the count. shared:
    what goes before the first of them."""
    at = len(start) + 2 + 2 * len(entries) + len(shared)
    places = [at + sum(map(len, entries[:i])) for i in range(len(entries))]
    return start + struct.pack('>H%dH' % len(places), len(places), *places) + shared + b''.join(entries)


def coverage(glyphs):
    return struct.pack('>HH%dH' % len(glyphs), 1, len(glyphs), *glyphs)


def substitution(forms, ligatures):
    """A font's table GSUB, with which letters are joined. forms: {fina, init or
    medi: {glyph: its glyph in that form}}; ligatures: {(glyph, glyph): the
    glyph for both}."""
    lookups = []
    for form in sorted(forms):
        glyphs = sorted(forms[form])
        subtable = struct.pack('>HHH%dH' % len(glyphs), 2, 6 + 2 * len(glyphs), len(glyphs),
                               *[forms[form][glyph] for glyph in glyphs]) + coverage(glyphs)
        lookups.append(tables([subtable], struct.pack('>HH', 1, 0)))
    firsts = sorted({first for first, _ in ligatures})
    sets = [tables([struct.pack('>HHH', ligatures[pair], 2, pair[1]) for pair in sorted(ligatures) if pair[0] == first])
            for first in firsts]
    # (what glyphs it is about comes before the sets: where that is, is in front of their count)
    subtable = tables(sets, struct.pack('>HH', 1, 6 + 2 * len(sets)), coverage(firsts))
    lookups.append(tables([subtable], struct.pack('>HH', 4, 0)))
    names = sorted(forms) + ['rlig']
    features = [struct.pack('>HHH', 0, 1, i) for i in range(len(names))]
    # (for each script: what it does in every language, and the features of that)
    script = struct.pack('>HH', 4, 0) + struct.pack('>HHH%dH' % len(names), 0, 0xFFFF, len(names), *range(len(names)))

    def tagged(entries):
        at = 2 + 6 * len(entries)
        head = struct.pack('>H', len(entries))
        for i, (tag, entry) in enumerate(entries):
            head += struct.pack('>4sH', tag.encode('ascii'), at + sum(len(e) for _, e in entries[:i]))
        return head + b''.join(entry for _, entry in entries)

    parts = [tagged([('DFLT', script), ('arab', script)]), tagged(list(zip(names, features))), tables(lookups)]
    return struct.pack('>IHHH', 0x10000, 10, 10 + len(parts[0]), 10 + len(parts[0]) + len(parts[1])) + b''.join(parts)


def joined(letters, ligatures, family):
    """A font of letters that are boxes, with others where they are joined.
    letters: {character: {form: advance}}; ligatures: {two characters: {isol
    or fina: advance}}, in thousandths of the size."""
    order = sorted(letters)
    numbers, widths = {}, []
    for form in ('isol', 'fina', 'init', 'medi'):
        for character in order + sorted(ligatures):
            forms = letters.get(character) or ligatures[character]
            if form in forms and (len(character) == 1 or form != 'isol'):
                numbers[character, form] = len(widths) + 1
                widths.append(forms[form])
    for pair in sorted(ligatures):
        numbers[pair, 'isol'] = len(widths) + 1
        widths.append(ligatures[pair]['isol'])
    space = numbers.get((' ', 'isol'))
    forms = {form: {numbers[character, 'isol']: numbers[character, form] for character in order if form in letters[character]}
             for form in ('fina', 'init', 'medi')}
    # the first letter's form says where the two are: at the beginning, or after another
    pairs = {}
    for pair in ligatures:
        for first, both in (('init', 'isol'), ('medi', 'fina')):
            pairs[numbers[pair[0], first], numbers[pair[1], 'fina']] = numbers[pair, both]
    return truetype({
        **naming(family, macintosh=True),
        **outlines([b''] + [b'' if i + 1 == space else box(40, 500, width - 40, 0) for i, width in enumerate(widths)],
                   [(500, 0)] + [(width, 40) for width in widths]),
        b'hhea': lines(1000, 200, len(widths) + 1, room=200),
        b'cmap': characters(order),
        b'GSUB': substitution(forms, pairs)})


def painted(pictures, pixels, family, below=0, version=1):
    """The same pictures in a font that has them as outlines and what to fill
    each with, as Fedora's font of emoji does. version: of the table COLR,
    which says it; in version 0, of older fonts, each has one colour."""
    order = sorted(pictures)
    count = 1 + 3 * len(order)
    # each picture's own outline says how large it is and draws nothing: it is a
    # line. The two that are filled come after all of those.
    glyphs, filled, metrics, layers, records = [b''], [], [(1000, 0)] + [None] * len(order), [], b''
    for i, character in enumerate(order):
        advance, left, top, width, height = [n * 1000 // pixels for n in pictures[character]]
        glyphs.append(outline([(left, top - height), (left + width, top)]))
        filled.append(box(left, top, left + width, top - height))
        filled.append(box(left, top, left + width // 2, top - height // 2))
        metrics[i + 1] = (advance, left)
        metrics += [(advance, left)] * 2
        # PaintColrLayers, of the two paints from this one on
        records += struct.pack('>BBI', 1, 2, 2 * i)
        for colour_of_it in (0, 1):
            # PaintGlyph, and what it is filled with: PaintSolid
            layers.append(struct.pack('>B3sH', 10, b'\0\0\6', 1 + len(order) + 2 * i + colour_of_it)
                          + struct.pack('>BHh', 2, colour_of_it, 0x4000))
    glyphs += filled
    if version == 0:
        colr = struct.pack('>HHIIH', 0, len(order), 14, 14 + 6 * len(order), 2 * len(order))
        colr += b''.join(struct.pack('>HHH', i + 1, 2 * i, 2) for i in range(len(order)))
        colr += b''.join(struct.pack('>HH', 1 + len(order) + i, i % 2) for i in range(2 * len(order)))
    else:
        bases = struct.pack('>I', len(order)) + b''.join(
            struct.pack('>HI', i + 1, 4 + 6 * len(order) + 6 * i) for i in range(len(order))) + records
        at = 4 + 4 * len(layers)
        colr = struct.pack('>HHIIHIIIII', 1, 0, 0, 0, 0, 34, 34 + len(bases), 0, 0, 0) + bases
        colr += struct.pack('>I', len(layers)) + b''.join(
            struct.pack('>I', at + sum(map(len, layers[:i]))) for i in range(len(layers))) + b''.join(layers)
    return truetype({
        **naming(family),
        **outlines(glyphs, metrics),
        b'hhea': lines(pixels, below, count),
        b'cmap': characters(order),
        # (blue, green, red, and how much of it shows)
        b'CPAL': struct.pack('>HHHHIH', 0, 2, 1, 2, 14, 0) + b'\0\0\xff\xff' + b'\xff\0\0\xff',
        b'COLR': colr})


def make_type1(path):
    with open(path, 'wb') as f:
        f.write(type1())


def make_colour(path):
    with open(path, 'wb') as f:
        f.write(colour(PICTURES, 40, 'Oxt Tiny Colour', below=8))


def make_layered(path):
    with open(path, 'wb') as f:
        f.write(painted(PICTURES, 40, 'Oxt Tiny Layered', below=8, version=0))


def make_painted(path):
    with open(path, 'wb') as f:
        f.write(painted(PICTURES, 40, 'Oxt Tiny Painted', below=8))


def make_letters(path):
    with open(path, 'wb') as f:
        f.write(letters(LETTERS, 'Oxt Tiny Letters'))


def make_joined(path):
    with open(path, 'wb') as f:
        f.write(joined(JOINED, LIGATURES, 'Oxt Tiny Joined'))


def make_cid(path, base):
    with open(base, 'rb') as f:
        font = f.read()
    with open(path, 'wb') as f:
        f.write(opentype(font, cff(cid=True)))


if __name__ == '__main__':
    make_type1(os.path.join(HERE, 'oxt-tiny.pfb.fixture'))
    make_colour(os.path.join(HERE, 'oxt-tiny-colour.ttf.fixture'))
    make_layered(os.path.join(HERE, 'oxt-tiny-layered.ttf.fixture'))
    make_painted(os.path.join(HERE, 'oxt-tiny-painted.ttf.fixture'))
    make_letters(os.path.join(HERE, 'oxt-tiny-letters.ttf.fixture'))
    make_joined(os.path.join(HERE, 'oxt-tiny-joined.ttf.fixture'))
    make_cff(os.path.join(HERE, 'oxt-tiny-cff.otf.fixture'))
    make_cid(os.path.join(HERE, 'oxt-tiny-cid.otf.fixture'), os.path.join(HERE, 'oxt-tiny-cff.otf.fixture'))
