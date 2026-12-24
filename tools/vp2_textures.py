#!/usr/bin/env python3
"""VP2's textures converted offline to RGBA, for the native renderer to load by the game's own texture key.

VP2 keeps its textures only as prebuilt GS transfer blocks inside its files: a texture header (width, height,
pixel size, +0x8 the pixel block, +0xC the format, +0xE / +0xF log2 width / height, +0x10 the palette block), each
block a transfer header (BITBLTBUF, TRXPOS, TRXREG, TRXDIR, IMAGE) then the data. Those blocks are read here, once,
from the user's own disc (tools/extract.py --assets); while the game runs nothing reads them: the renderer takes the
RGBA files this writes, by the key the game passes its texture cache (file tag, index; mod001 FUN_0029d8f0).

  tools/vp2_textures.py [--assets build/extract/assets] [--index build/vp2_texture_index.json] [--out build/vp2_textures]

Output (game data: build tree only, never committed): <out>/<tag>_<index>.tex (hexadecimal) = u32 width, u32 height,
u32 psm, then width * height texels (one palette index each for T4 / T8, RGBA8 for CT32), then 256 RGBA8 palette
entries in index order (CSM1 resolved; a 4-bit texture uses entry 16 * CSA + index; zero when the palette is sent
elsewhere). Alpha: the GS's own (0x80 = opaque, up to 0xFF): the renderer doubles it after its product with the
vertex colour (TextureCache::Texture::rawAlpha), as the GS does.
"""
import argparse
import hashlib
import array
import functools
import itertools
import json
import operator
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vp2_asset_store  # noqa: E402
from collections import Counter
from multiprocessing import Pool

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BPP = {0x00: 32, 0x01: 24, 0x02: 16, 0x13: 8, 0x14: 4}

# The GS's memory layout for the 4- and 8-bit textures stored as CT32 pictures (laid out as written, read back as the
# texture's TEX0 reads it). Tables and addressing as PS2Recomp's ps2xRuntime/src/lib/gs/ps2_gs_memory.cpp (formerly
# run here through build/port/vp2s_texconv, which a player's build does not have).
GS_BLOCKS = {
    32: (
        (0, 1, 4, 5, 16, 17, 20, 21),
        (2, 3, 6, 7, 18, 19, 22, 23),
        (8, 9, 12, 13, 24, 25, 28, 29),
        (10, 11, 14, 15, 26, 27, 30, 31),
),
    8: (
        (0, 1, 4, 5, 16, 17, 20, 21),
        (2, 3, 6, 7, 18, 19, 22, 23),
        (8, 9, 12, 13, 24, 25, 28, 29),
        (10, 11, 14, 15, 26, 27, 30, 31),
),
    4: (
        (0, 2, 8, 10),
        (1, 3, 9, 11),
        (4, 6, 12, 14),
        (5, 7, 13, 15),
        (16, 18, 24, 26),
        (17, 19, 25, 27),
        (20, 22, 28, 30),
        (21, 23, 29, 31),
),
}
GS_COLUMNS = {
    32: (
        (0, 1, 4, 5, 8, 9, 12, 13),
        (2, 3, 6, 7, 10, 11, 14, 15),
        (16, 17, 20, 21, 24, 25, 28, 29),
        (18, 19, 22, 23, 26, 27, 30, 31),
        (32, 33, 36, 37, 40, 41, 44, 45),
        (34, 35, 38, 39, 42, 43, 46, 47),
        (48, 49, 52, 53, 56, 57, 60, 61),
        (50, 51, 54, 55, 58, 59, 62, 63),
),
    8: (
        (0, 4, 16, 20, 32, 36, 48, 52, 2, 6, 18, 22, 34, 38, 50, 54),
        (8, 12, 24, 28, 40, 44, 56, 60, 10, 14, 26, 30, 42, 46, 58, 62),
        (33, 37, 49, 53, 1, 5, 17, 21, 35, 39, 51, 55, 3, 7, 19, 23),
        (41, 45, 57, 61, 9, 13, 25, 29, 43, 47, 59, 63, 11, 15, 27, 31),
        (96, 100, 112, 116, 64, 68, 80, 84, 98, 102, 114, 118, 66, 70, 82, 86),
        (104, 108, 120, 124, 72, 76, 88, 92, 106, 110, 122, 126, 74, 78, 90, 94),
        (65, 69, 81, 85, 97, 101, 113, 117, 67, 71, 83, 87, 99, 103, 115, 119),
        (73, 77, 89, 93, 105, 109, 121, 125, 75, 79, 91, 95, 107, 111, 123, 127),
        (128, 132, 144, 148, 160, 164, 176, 180, 130, 134, 146, 150, 162, 166, 178, 182),
        (136, 140, 152, 156, 168, 172, 184, 188, 138, 142, 154, 158, 170, 174, 186, 190),
        (161, 165, 177, 181, 129, 133, 145, 149, 163, 167, 179, 183, 131, 135, 147, 151),
        (169, 173, 185, 189, 137, 141, 153, 157, 171, 175, 187, 191, 139, 143, 155, 159),
        (224, 228, 240, 244, 192, 196, 208, 212, 226, 230, 242, 246, 194, 198, 210, 214),
        (232, 236, 248, 252, 200, 204, 216, 220, 234, 238, 250, 254, 202, 206, 218, 222),
        (193, 197, 209, 213, 225, 229, 241, 245, 195, 199, 211, 215, 227, 231, 243, 247),
        (201, 205, 217, 221, 233, 237, 249, 253, 203, 207, 219, 223, 235, 239, 251, 255),
),
    4: (
        (0, 8, 32, 40, 64, 72, 96, 104, 2, 10, 34, 42, 66, 74, 98, 106, 4, 12, 36, 44, 68, 76, 100, 108, 6, 14, 38, 46, 70, 78, 102, 110),
        (16, 24, 48, 56, 80, 88, 112, 120, 18, 26, 50, 58, 82, 90, 114, 122, 20, 28, 52, 60, 84, 92, 116, 124, 22, 30, 54, 62, 86, 94, 118, 126),
        (65, 73, 97, 105, 1, 9, 33, 41, 67, 75, 99, 107, 3, 11, 35, 43, 69, 77, 101, 109, 5, 13, 37, 45, 71, 79, 103, 111, 7, 15, 39, 47),
        (81, 89, 113, 121, 17, 25, 49, 57, 83, 91, 115, 123, 19, 27, 51, 59, 85, 93, 117, 125, 21, 29, 53, 61, 87, 95, 119, 127, 23, 31, 55, 63),
        (192, 200, 224, 232, 128, 136, 160, 168, 194, 202, 226, 234, 130, 138, 162, 170, 196, 204, 228, 236, 132, 140, 164, 172, 198, 206, 230, 238, 134, 142, 166, 174),
        (208, 216, 240, 248, 144, 152, 176, 184, 210, 218, 242, 250, 146, 154, 178, 186, 212, 220, 244, 252, 148, 156, 180, 188, 214, 222, 246, 254, 150, 158, 182, 190),
        (129, 137, 161, 169, 193, 201, 225, 233, 131, 139, 163, 171, 195, 203, 227, 235, 133, 141, 165, 173, 197, 205, 229, 237, 135, 143, 167, 175, 199, 207, 231, 239),
        (145, 153, 177, 185, 209, 217, 241, 249, 147, 155, 179, 187, 211, 219, 243, 251, 149, 157, 181, 189, 213, 221, 245, 253, 151, 159, 183, 191, 215, 223, 247, 255),
        (256, 264, 288, 296, 320, 328, 352, 360, 258, 266, 290, 298, 322, 330, 354, 362, 260, 268, 292, 300, 324, 332, 356, 364, 262, 270, 294, 302, 326, 334, 358, 366),
        (272, 280, 304, 312, 336, 344, 368, 376, 274, 282, 306, 314, 338, 346, 370, 378, 276, 284, 308, 316, 340, 348, 372, 380, 278, 286, 310, 318, 342, 350, 374, 382),
        (321, 329, 353, 361, 257, 265, 289, 297, 323, 331, 355, 363, 259, 267, 291, 299, 325, 333, 357, 365, 261, 269, 293, 301, 327, 335, 359, 367, 263, 271, 295, 303),
        (337, 345, 369, 377, 273, 281, 305, 313, 339, 347, 371, 379, 275, 283, 307, 315, 341, 349, 373, 381, 277, 285, 309, 317, 343, 351, 375, 383, 279, 287, 311, 319),
        (448, 456, 480, 488, 384, 392, 416, 424, 450, 458, 482, 490, 386, 394, 418, 426, 452, 460, 484, 492, 388, 396, 420, 428, 454, 462, 486, 494, 390, 398, 422, 430),
        (464, 472, 496, 504, 400, 408, 432, 440, 466, 474, 498, 506, 402, 410, 434, 442, 468, 476, 500, 508, 404, 412, 436, 444, 470, 478, 502, 510, 406, 414, 438, 446),
        (385, 393, 417, 425, 449, 457, 481, 489, 387, 395, 419, 427, 451, 459, 483, 491, 389, 397, 421, 429, 453, 461, 485, 493, 391, 399, 423, 431, 455, 463, 487, 495),
        (401, 409, 433, 441, 465, 473, 497, 505, 403, 411, 435, 443, 467, 475, 499, 507, 405, 413, 437, 445, 469, 477, 501, 509, 407, 415, 439, 447, 471, 479, 503, 511),
),
}
GS_PAGE = {32: (64, 32), 8: (128, 64), 4: (128, 128)}
GS_COLUMN = {32: (8, 8), 8: (16, 16), 4: (32, 16)}
GS_MEMORY = 4 << 20


def gs_address(bits, bw, x, y):
    """The pixel's address in units of its own size (bp 0)."""
    pw, ph = GS_PAGE[bits]
    cw, ch = GS_COLUMN[bits]
    blocks = GS_BLOCKS[bits]
    page = (y // ph) * ((bw * 64) // pw) + x // pw
    x, y = x % pw, y % ph
    return page * pw * ph + blocks[(y // ch) % len(blocks)][(x // cw) % len(blocks[0])] * cw * ch + \
        GS_COLUMNS[bits][y % ch][x % cw]


@functools.lru_cache(maxsize=None)
def gs_write_order(sw, sh, sbw):
    return [(gs_address(32, sbw, x, y) * 4 & (GS_MEMORY - 4)) >> 2 for y in range(sh) for x in range(sw)]


@functools.lru_cache(maxsize=None)
def gs_read_order(bits, w, h, tbw):
    if bits == 8:
        return [gs_address(8, tbw, x, y) & (GS_MEMORY - 1) for y in range(h) for x in range(w)]
    return [gs_address(4, tbw, x, y) * 4 & (GS_MEMORY * 8 - 1) for y in range(h) for x in range(w)]


@functools.lru_cache(maxsize=64)
def gs_texel_sources(psm, w, h, sw, sh, sbw):
    """For each texel the texture reads, where its value comes from in the stored CT32 words: a byte offset (8-bit) or
    a nibble offset (4-bit: 2 * byte + 1 for the high nibble), the stored words laid into GS memory in write order (a
    later write replaces an earlier one) and read back in the texture's order. Memory nothing wrote reads as zero: the
    offset just past the stored data, where gs_texels puts a zero word."""
    order = gs_write_order(sw, sh, sbw or 1)
    tbw = max(2, (w + 63) // 64)  # as wide as the texture, in 64-pixel units (a 4- or 8-bit page is 128)
    reads = gs_read_order(8 if psm == 0x13 else 4, w, h, tbw)
    source = {}
    for k, word in enumerate(order):
        source[word] = k
    blank = sw * sh
    if psm == 0x13:
        return tuple(4 * source.get(a >> 2, blank) + (a & 3) for a in reads)
    return tuple(2 * (4 * source.get(a >> 5, blank) + ((a >> 3) & 3)) + ((a & 4) >> 2) for a in reads)


_LOW = bytes(i & 15 for i in range(256))
_HIGH = bytes(i >> 4 for i in range(256))


def gs_texels(psm, w, h, sw, sh, sbw, stored):
    """The texture's palette indices (one byte each) from its stored CT32 words, as vp2s_texconv read them."""
    sources = gs_texel_sources(psm, w, h, sw, sh, sbw)
    data = bytes(stored[:4 * sw * sh]) + bytes(4)
    if psm != 0x13:
        nibbles = bytearray(2 * len(data))
        nibbles[0::2] = data.translate(_LOW)
        nibbles[1::2] = data.translate(_HIGH)
        data = nibbles
    if len(sources) == 1:
        return bytes((data[sources[0]],))
    return bytes(operator.itemgetter(*sources)(data))


def block(data, at):
    """A transfer block: (destination format, buffer width, width, height, offset of its data)."""
    regs = {}
    tag, = struct.unpack_from('<Q', data, at)
    nloop = tag & 0x7fff
    for k in range(nloop):
        value, address = struct.unpack_from('<QQ', data, at + 16 + 16 * k)
        regs[address & 0xff] = value
    bitblt, trxreg = regs.get(0x50, 0), regs.get(0x52, 0)
    # The IMAGE tag: right after the registers, or after the VIF codes (FLUSHA, DIRECT) of a PATH2 packet.
    image = at + 16 + 16 * nloop
    for step in range(3):
        lo, = struct.unpack_from('<Q', data, image + 16 * step)
        if (lo >> 58) & 3 == 2 and lo & 0x7fff:
            image += 16 * step
            break
    return (bitblt >> 56) & 0x3f, (bitblt >> 48) & 0x3f, trxreg & 0xfff, (trxreg >> 32) & 0xfff, image + 16


def csm1(i):
    return ((i & 7) | ((i & 0x10) >> 1)) + 16 * (((i >> 5) << 1) | ((i >> 3) & 1))


def transfers(data, at, span):
    """The transfer packets after a texture header: (offset of the A+D tag, format, buffer width, width, height,
    offset of the data), found by their GIF tag (A+D, 4 to 6 registers, BITBLTBUF among them) then IMAGE tag."""
    found = []
    end = min(len(data) - 0x60, at + span)
    p = at + 16
    while p < end:
        lo, hi = struct.unpack_from('<QQ', data, p)
        if (lo >> 58) & 3 == 0 and (lo >> 60) & 15 == 1 and hi & 15 == 0xE and 4 <= (lo & 0x7fff) <= 6:
            fmt, bw, w, h, start = block(data, p)
            ilo, = struct.unpack_from('<Q', data, start - 16)
            if (ilo >> 58) & 3 == 2 and w and h:
                found.append((p, fmt, bw, w, h, start))
                p = start + (ilo & 0x7fff) * 16
                continue
        p += 16
    return found


def palette_table(data, at):
    """The 256 colours a palette picture (a 16 x 16, 16 x 2 or 8 x 2 CT32 upload) gives indices 0..255 in CSM1 order:
    entry k at (x, y) = ((k & 7) | (k & 0x10) >> 1, (k >> 5) * 2 + (k >> 3 & 1)); a 4-bit texture uses
    16 * CSA + its index."""
    fmt, _, cw, ch, colours = block(data, at)
    table = bytearray(1024)
    for k in range(256):
        x, y = (k & 7) | ((k & 0x10) >> 1), ((k >> 5) << 1) | ((k >> 3) & 1)
        if x < cw and y < ch:
            r, g, b, a = data[colours + 4 * (y * cw + x): colours + 4 * (y * cw + x) + 4]
            table[4 * k: 4 * k + 4] = bytes((r, g, b, a))
    return bytes(table)


def convert(data, at):
    """(width, height, psm, texels, palette table): texels one index a texel (T4 / T8) or RGBA8 (CT32)."""
    w, h, size, _, psm, tw, th, _ = struct.unpack_from('<HHIIHBBI', data, at)
    blocks = transfers(data, at, size * 2 + 0x2000)
    pixel_blocks = [b for b in blocks if b[3] * b[4] * BPP.get(b[1], 32) // 8 == size or (b[3], b[4]) == (w, h)]
    # The palette is sent on its own (the CLUT allocator FUN_0023d810 takes the same info block as the texture) and
    # stored before the header, at header + 0x100 - [header + 8]; the ones after the texture's pixels are the next
    # textures' palettes.
    o8, = struct.unpack_from('<I', data, at + 8)
    palette_blocks = [b for b in transfers(data, at + 0x100 - o8 - 16, 32) if b[0] == at + 0x100 - o8 and b[1] == 0x00 and b[3] <= 16]
    if not pixel_blocks:
        return None, 'no pixel block'
    _, pdpsm, pdbw, pw, ph, pixels = pixel_blocks[0]
    table = palette_table(data, palette_blocks[0][0]) if palette_blocks else bytes(1024)
    if psm in (0x13, 0x14) and pdpsm == 0x00:
        # 4- or 8-bit texels kept as a CT32 picture in the GS's memory order (info flag 0x2000): the header's w x h is
        # that picture; the texture is 1 << log2 w by 1 << log2 h (2w x 2h for T8, 2w x 4h for T4). Laid out and read
        # back with the GS's layout (gs_texels).
        w, h = 1 << tw, 1 << th
        if pixels + pw * ph * 4 > len(data):
            return None, 'stored picture outside the file'
        return (w, h, psm, gs_texels(psm, w, h, pw, ph, pdbw, data[pixels: pixels + pw * ph * 4]), table), None
    if pdpsm != psm:
        return None, f'stored as 0x{pdpsm:x}'
    if pixels + (((h - 1) * pw + w) * BPP[psm] + 7) // 8 > len(data):
        raise IndexError('index out of range')
    texels = bytearray()
    for y in range(h):
        k = y * pw
        if psm == 0x13:
            texels += data[pixels + k: pixels + k + w]
        elif psm == 0x14:
            row = data[pixels + k // 2: pixels + (k + w + 1) // 2]
            texels += bytes(v for b in row for v in (b & 15, b >> 4))[k & 1: (k & 1) + w]
        else:
            texels += data[pixels + 4 * k: pixels + 4 * (k + w)]
    return (w, h, psm, bytes(texels), table), None

def scan(assets):
    """The texture headers in the extracted assets and the game's key for each: the info block before a header
    (info + [info + 0xC] == header) holds the key the game passes its texture cache (+4 file tag, +8 index)."""
    index = []
    for folder, _, names in os.walk(assets):
        for name in names:
            path = os.path.join(folder, name)
            d = open(path, 'rb').read()
            for p in range(0, len(d) - 0x20, 16):
                w, h, size, o8, psm, tw, th, o10 = struct.unpack_from('<HHIIHBBI', d, p)
                if psm not in BPP or not (8 <= w <= 1024 and 8 <= h <= 1024) or tw > 10 or th > 10:
                    continue
                if (1 << tw) < w or (1 << th) < h or size != w * h * BPP[psm] // 8 or not (0 < o8 < 0x10000) or not (0 < o10 < 0x10000):
                    continue
                key = None
                for s in range(max(0, p - 0x400), p, 4):
                    if struct.unpack_from('<I', d, s + 0xC)[0] == p - s:
                        key = struct.unpack_from('<II', d, s + 4)
                        break
                index.append({'file': os.path.relpath(path, assets), 'at': p, 'w': w, 'h': h, 'psm': psm,
                              'tag': key[0] if key else None, 'index': key[1] if key else None})
    return index


_store = None


def open_store(assets):
    global _store
    _store = vp2_asset_store.Assets(assets)


def convert_file(job):
    """One asset's textures (run in a worker process): per header offset (file content, None) or (None, why)."""
    path, offsets = job
    data, out = _store.read(path), []
    for at in offsets:
        try:
            image, why = convert(data, at)
        except (struct.error, IndexError) as error:
            image, why = None, f'out of range ({error})'
        if image is not None:
            w, h, psm, texels, table = image
            image = struct.pack('<III', w, h, psm) + texels + table
        out.append((image, why))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--assets', default=os.path.join(ROOT, 'build', 'extract', 'assets'))
    ap.add_argument('--index', default=os.path.join(ROOT, 'build', 'vp2_texture_index.json'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'vp2_textures'))
    ap.add_argument('--jobs', type=int, default=os.cpu_count() or 1, help='processes (default: one per CPU)')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    if not os.path.exists(a.index):
        import vp2_texture_keys
        json.dump(vp2_texture_keys.scan(a.assets), open(a.index, 'w'))
    index = json.load(open(a.index))
    results = Counter()
    jobs = [(path, [e['at'] for e in entries]) for path, entries in
            itertools.groupby(index, lambda e: e['file'].replace(os.sep, '/'))]
    open_store(a.assets)
    # Every copy of a texture also by where it is: variants.txt lines "<chain>_<part> <offset> <file>" (the asset
    # file's name without extension, the header's offset in it, hexadecimal), each distinct copy written once as
    # c_<hash>.tex. The game's loading tells the renderer which copy it took (port/vp2s_textures.cpp).
    variants = open(os.path.join(a.out, 'variants.txt'), 'w')
    written = set()
    named = {}  # name -> the copy its file holds now: most later uses of a name bring the same picture again
    pool = Pool(a.jobs, initializer=open_store, initargs=(a.assets,)) if a.jobs > 1 else None
    done = pool.imap(convert_file, jobs, chunksize=4) if pool else map(convert_file, jobs)
    for entry, (content, why) in zip(index, itertools.chain.from_iterable(done)):
        if content is None:
            results[why.split(' (')[0]] += 1
            continue
        copy = f'c_{hashlib.sha1(content).hexdigest()[:16]}.tex'
        if copy not in written:
            with open(os.path.join(a.out, copy), 'wb') as f:
                f.write(content)
            written.add(copy)
        variants.write(f"{os.path.splitext(os.path.basename(entry['file']))[0]} {entry['at']:x} {copy}\n")
        results['converted'] += 1
        if entry['tag'] is None:
            results['no key'] += 1
            continue
        name = f"{entry['tag']:08x}_{entry['index']:x}.tex"
        if named.get(name) == copy:
            continue
        named[name] = copy
        with open(os.path.join(a.out, name), 'wb') as f:
            f.write(content)
    if pool:
        pool.close()
        pool.join()
    variants.close()
    results['distinct copies'] = len(written)
    for k, v in results.most_common():
        print(f'{k}: {v}')
    # One file for the port to open (tools/vp2_asset_pack.py: a first open of each file stalled map changes).
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import vp2_asset_pack
    print('%s: %d files' % vp2_asset_pack.pack(a.out)[:2])


if __name__ == '__main__':
    sys.exit(main())
