#!/usr/bin/env python3
"""Write the colour-managed JPEGs that tests/lcs/core/graphics/jpeg-colour.livecodescript
reads, and print the sRGB value every patch should come out as.

Each JPEG is 64 x 16 pixels: four flat 16 x 16 patches (one per OXTU, quality
100, no chroma subsampling, so the decoded value of a patch's middle pixel is
the value written, give or take one). The patches are the same in every file;
only the embedded ICC profile differs:

  romm-v4.jpg    ROMM RGB (ProPhoto), an ICC v4 profile whose curves are
                 'para' curves, as macOS's sips writes (the forum report of
                 2026-11-30: a JPEG sips made from a DNG showed a colour cast)
  p3.jpg         Display P3 primaries, gamma 2.2, ICC v2
  srgb.jpg       lcms's own sRGB profile
  untagged.jpg   no profile at all: the twin srgb.jpg must look like

The expected values come from LittleCMS (Pillow's ImageCms), relative
colorimetric, into sRGB. Run it with Pillow installed:

    python3 tests/lcs-input-files/colour/make-jpegs.py [folder]

(the folder defaults to this one; tools/ci/tests/test_jpeg_colour_check.py
writes them to a scratch folder and holds tools/ci/jpeg_colour_check.py's
table of expected values to what this prints)

The profiles are written here byte by byte, from published primaries, so no
vendor's profile is copied into the repository.
"""

import io
import os
import struct
import sys

from PIL import Image, ImageCms

HERE = os.path.dirname(os.path.abspath(__file__))

# Muted colours: ROMM's gamut is far wider than sRGB's, and a colour outside
# sRGB's is clipped, where two colour engines may round differently.
PATCHES = [(150, 100, 80), (100, 130, 85), (95, 105, 150), (128, 128, 128)]

D50 = (0.9642, 1.0, 0.8249)


def s15(v):
    return struct.pack('>i', int(round(v * 65536)))


def xyz_tag(xyz):
    return b'XYZ ' + b'\0' * 4 + b''.join(s15(c) for c in xyz)


def text_tag(s):
    return b'text' + b'\0' * 4 + s.encode('ascii') + b'\0'


def desc_v2(s):
    a = s.encode('ascii') + b'\0'
    return (b'desc' + b'\0' * 4 + struct.pack('>I', len(a)) + a
            + b'\0' * 8 + b'\0' * 3 + b'\0' * 67)


def mluc(s):
    u = s.encode('utf-16-be')
    return (b'mluc' + b'\0' * 4 + struct.pack('>II', 1, 12)
            + b'enUS' + struct.pack('>II', len(u), 28) + u)


def curv_gamma(g):
    return b'curv' + b'\0' * 4 + struct.pack('>IH', 1, int(round(g * 256))) + b'\0\0'


def para_romm():
    # function type 3: Y = (aX + b)^g for X >= d, Y = cX below; ROMM's
    # gamma 1.8 with its linear toe (1/16 below 1/512), as sips writes it.
    return (b'para' + b'\0' * 4 + struct.pack('>HH', 3, 0)
            + s15(1.8) + s15(1.0) + s15(0.0) + s15(1 / 16) + s15(1 / 512))


def pad4(b):
    return b + b'\0' * (-len(b) % 4)


def profile(version, desc, primaries, trc):
    """A display (mntr) RGB matrix/TRC profile; primaries are the D50
    colorants (rXYZ, gXYZ, bXYZ)."""
    tags = [(b'desc', desc_v2(desc) if version < 4 else mluc(desc)),
            (b'cprt', text_tag('No copyright, use freely') if version < 4 else mluc('No copyright, use freely')),
            (b'wtpt', xyz_tag(D50)),
            (b'rXYZ', xyz_tag(primaries[0])),
            (b'gXYZ', xyz_tag(primaries[1])),
            (b'bXYZ', xyz_tag(primaries[2])),
            (b'rTRC', trc)]
    if version >= 4:
        tags.append((b'chad', b'sf32' + b'\0' * 4 + b''.join(
            s15(v) for v in (1, 0, 0, 0, 1, 0, 0, 0, 1))))
    count = len(tags) + 2  # gTRC and bTRC share rTRC's data
    offset = 128 + 4 + 12 * count
    table = b''
    data = b''
    trc_at = None
    for sig, body in tags:
        at = offset + len(data)
        table += struct.pack('>4sII', sig, at, len(body))
        if sig == b'rTRC':
            trc_at = (at, len(body))
        data += pad4(body)
    for sig in (b'gTRC', b'bTRC'):
        table += struct.pack('>4sII', sig, *trc_at)
    body = struct.pack('>I', count) + table + data
    size = 128 + len(body)
    ver = b'\x04\x30\0\0' if version >= 4 else b'\x02\x10\0\0'
    header = (struct.pack('>I', size) + b'none' + ver + b'mntr' + b'RGB '
              + b'XYZ ' + b'\0' * 12 + b'acsp' + b'\0' * 4 + b'\0' * 4
              + b'\0' * 4 + b'\0' * 4 + b'\0' * 8 + b'\0' * 4
              + b''.join(s15(c) for c in D50) + b'\0' * 4 + b'\0' * 16
              + b'\0' * 28)
    assert len(header) == 128, len(header)
    return header + body


ROMM = [(0.7977, 0.2880, 0.0), (0.1352, 0.7119, 0.0), (0.0313, 0.0001, 0.8249)]
P3 = [(0.5151, 0.2412, -0.0011), (0.2920, 0.6922, 0.0419), (0.1571, 0.0666, 0.7841)]


def patches():
    im = Image.new('RGB', (64, 16))
    for i, c in enumerate(PATCHES):
        im.paste(c, (16 * i, 0, 16 * i + 16, 16))
    return im


def write(folder, name, icc):
    path = os.path.join(folder, name)
    kw = dict(quality=100, subsampling=0)
    if icc is not None:
        kw['icc_profile'] = icc
    patches().save(path, 'JPEG', **kw)
    back = Image.open(path).convert('RGB')
    decoded = [back.getpixel((16 * i + 8, 8)) for i in range(4)]
    if icc is None:
        return decoded, decoded
    src = ImageCms.ImageCmsProfile(io.BytesIO(icc))
    dst = ImageCms.createProfile('sRGB')
    xf = ImageCms.buildTransform(src, dst, 'RGB', 'RGB',
                                 renderingIntent=ImageCms.Intent.RELATIVE_COLORIMETRIC)
    out = ImageCms.applyTransform(back, xf)
    # What the engine showed before 2026-11-30 on macOS and Linux: the
    # transform fed blue as red and red as blue, then swapped them back.
    r, g, b = back.split()
    swapped = ImageCms.applyTransform(Image.merge('RGB', (b, g, r)), xf)
    r, g, b = swapped.split()
    swapped = Image.merge('RGB', (b, g, r))
    write.swapped = [swapped.getpixel((16 * i + 8, 8)) for i in range(4)]
    return decoded, [out.getpixel((16 * i + 8, 8)) for i in range(4)]


def main():
    folder = sys.argv[1] if len(sys.argv) > 1 else HERE
    srgb = ImageCms.ImageCmsProfile(ImageCms.createProfile('sRGB')).tobytes()
    files = [('romm-v4.jpg', profile(4, 'ROMM RGB test profile', ROMM, para_romm())),
             ('p3.jpg', profile(2, 'P3 gamma 2.2 test profile', P3, curv_gamma(2.2))),
             ('srgb.jpg', srgb),
             ('untagged.jpg', None)]
    for name, icc in files:
        decoded, expected = write(folder, name, icc)
        print(name)
        print('  decoded  ', ' '.join(','.join(map(str, p)) for p in decoded))
        print('  in sRGB  ', ' '.join(','.join(map(str, p)) for p in expected))
        if icc is not None:
            print('  swapped  ', ' '.join(','.join(map(str, p)) for p in write.swapped))
    return 0


if __name__ == '__main__':
    sys.exit(main())
