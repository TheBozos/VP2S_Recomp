#!/usr/bin/env python3
"""Software render of one frame of a PCSX2 GS dump, with GS rules, for parity checks (no game data in the repo).

Replays the dump's GIF stream into a GS memory image (the dump's saved memory, then every IMAGE upload: host -> local
for PSMCT32 / CT24 / PSMT8 / PSMT4), and rasterizes the triangles and sprites of one vsync-numbered frame (or a range) into
that memory, every buffer (so post passes read what earlier passes drew), then writes one buffer out: textures (T8 / T4 / CT32 / CT24 with CT32 palettes, CSM1, CSA), TEX1 bilinear,
ST/Q or UV coordinates, Gouraud colour, TFX modulate / decal, fog, alpha test, depth test (GEQUAL / GREATER /
ALWAYS), DATE, ALPHA blending with FBA. Output: the frame buffer as PNG (RGB), and the primitive count drawn.

  tools/pcsx2_gsrender.py DUMP.gs.zst --frame N --fbp C6 --stop-fbmsk 00ffffff --out frame.png

Also: PSMCT16 frames and textures, Z32 / Z24 depth kept in GS memory with the GS's Z swizzle (so a depth copy can be
sampled as PSMZ24), and T8 views of CT32 data (the odd-column byte lanes). Lines are not drawn. Known limit: VP2's
event depth of field (a depth copy read as T8 through a palette, CT16 halfword shuffles) still comes out blurred where
PCSX2 is sharp: compare event scenes against PCSX2's own screenshot instead.

Event frames end in the 512-wide scene buffer (C6); the copy to the display buffer runs at the start of the next frame.

--stop-fbmsk ends the render at the first primitive with that FBMSK (e.g. VP2's shadow resolve, before post effects);
--stop-fbp at the first primitive drawn into that frame buffer (e.g. the post chain's first copy).
"""
import argparse, struct, sys, os
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pcsx2_gsdump as g

MEM = 4 * 1024 * 1024
BLOCK32 = [0, 1, 4, 5, 16, 17, 20, 21, 2, 3, 6, 7, 18, 19, 22, 23, 8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31]
COLUMN32 = [0, 1, 4, 5, 8, 9, 12, 13, 2, 3, 6, 7, 10, 11, 14, 15]
BLOCK8 = BLOCK32
COLUMN8 = [[0, 4, 16, 20, 32, 36, 48, 52, 2, 6, 18, 22, 34, 38, 50, 54],
           [8, 12, 24, 28, 40, 44, 56, 60, 10, 14, 26, 30, 42, 46, 58, 62],
           [33, 37, 49, 53, 1, 5, 17, 21, 35, 39, 51, 55, 3, 7, 19, 23],
           [41, 45, 57, 61, 9, 13, 25, 29, 43, 47, 59, 63, 11, 15, 27, 31]]
BLOCK4 = [0, 2, 8, 10, 16, 18, 24, 26, 1, 3, 9, 11, 17, 19, 25, 27, 4, 6, 12, 14, 20, 22, 28, 30, 5, 7, 13, 15, 21, 23, 29, 31]
COLUMN4 = [[0, 8, 32, 40, 64, 72, 96, 104, 2, 10, 34, 42, 66, 74, 98, 106, 4, 12, 36, 44, 68, 76, 100, 108, 6, 14, 38, 46, 70, 78, 102, 110],
           [16, 24, 48, 56, 80, 88, 112, 120, 18, 26, 50, 58, 82, 90, 114, 122, 20, 28, 52, 60, 84, 92, 116, 124, 22, 30, 54, 62, 86, 94, 118, 126],
           [65, 73, 97, 105, 1, 9, 33, 41, 67, 75, 99, 107, 3, 11, 35, 43, 69, 77, 101, 109, 5, 13, 37, 45, 71, 79, 103, 111, 7, 15, 39, 47],
           [81, 89, 113, 121, 17, 25, 49, 57, 83, 91, 115, 123, 19, 27, 51, 59, 85, 93, 117, 125, 21, 29, 53, 61, 87, 95, 119, 127, 23, 31, 55, 63]]


B32 = np.array(BLOCK32); C32 = np.array(COLUMN32); C8 = np.array(COLUMN8); C4 = np.array(COLUMN4)
B4 = np.array([0, 2, 8, 10, 1, 3, 9, 11, 4, 6, 12, 14, 5, 7, 13, 15, 16, 18, 24, 26, 17, 19, 25, 27, 20, 22, 28, 30, 21, 23, 29, 31])


def addr32(bp, bw, x, y):   # word addresses (numpy arrays or ints)
    x = np.asarray(x, np.int64); y = np.asarray(y, np.int64)
    page = (y >> 5) * bw + (x >> 6); blk = B32[((y >> 3) & 3) * 8 + ((x >> 3) & 7)]
    return (bp * 64 + page * 2048 + blk * 64 + ((y >> 1) & 3) * 16 + C32[(y & 1) * 8 + (x & 7)]) & (MEM // 4 - 1)


def addr32z(bp, bw, x, y):  # PSMZ32 / PSMZ24 words: the CT32 page with the block order XOR 24 (GS Z swizzle)
    x = np.asarray(x, np.int64); y = np.asarray(y, np.int64)
    page = (y >> 5) * bw + (x >> 6); blk = B32[((y >> 3) & 3) * 8 + ((x >> 3) & 7)] ^ 24
    return (bp * 64 + page * 2048 + blk * 64 + ((y >> 1) & 3) * 16 + C32[(y & 1) * 8 + (x & 7)]) & (MEM // 4 - 1)


B16 = np.array([0, 2, 8, 10, 1, 3, 9, 11, 4, 6, 12, 14, 5, 7, 13, 15, 16, 18, 24, 26, 17, 19, 25, 27, 20, 22, 28, 30, 21, 23, 29, 31])
C16 = np.array([[0, 2, 8, 10, 16, 18, 24, 26, 1, 3, 9, 11, 17, 19, 25, 27],
                [4, 6, 12, 14, 20, 22, 28, 30, 5, 7, 13, 15, 21, 23, 29, 31]])


def addr16(bp, bw, x, y):   # PSMCT16 halfword addresses: pages 64 x 64, blocks 16 x 8, columns 16 x 2
    x = np.asarray(x, np.int64); y = np.asarray(y, np.int64)
    page = (y >> 6) * bw + (x >> 6); blk = B16[((y >> 3) & 7) * 4 + ((x >> 4) & 3)]
    return (bp * 128 + page * 4096 + blk * 128 + ((y >> 1) & 3) * 32 + C16[y & 1, x & 15]) & (MEM // 2 - 1)


def ct16_to_32(v, texa):    # RGBA5551 -> CT32: alpha TA1 where bit 15 is set, else TA0 (AEM: 0 where RGB is 0)
    v = v.astype(np.uint32); rgb = ((v & 31) << 3) | (((v >> 5) & 31) << 11) | (((v >> 10) & 31) << 19)
    a = np.where(v & 0x8000, (texa >> 32) & 0xff, texa & 0xff).astype(np.uint32)
    if (texa >> 15) & 1: a = np.where((v & 0x7fff) == 0, 0, a).astype(np.uint32)
    return rgb | (a << 24)


def addr8(bp, bw, x, y):    # byte addresses: T8 pages are 128 x 64 (bw // 2 per row), blocks 16 x 16, columns 16 x 4
    x = np.asarray(x, np.int64); y = np.asarray(y, np.int64)
    page = (y >> 6) * max(bw >> 1, 1) + (x >> 7); blk = B32[((y >> 4) & 3) * 8 + ((x >> 4) & 7)]
    # Odd columns use the even table two rows on with the byte lane flipped (GS columnTable8 rows 4..7 / 12..15):
    # only visible when a T8 view aliases CT32 data (e.g. a depth copy read as palette indices).
    col = (y >> 2) & 3; row = (y & 3) ^ ((col & 1) * 2)
    return (bp * 256 + page * 8192 + blk * 256 + col * 64 + (C8[row, x & 15] ^ (col & 1))) & (MEM - 1)


def addr4(bp, bw, x, y):    # nibble addresses: T4 pages are 128 x 128, blocks 32 x 16 (4 x 8), columns 32 x 4
    x = np.asarray(x, np.int64); y = np.asarray(y, np.int64)
    page = (y >> 7) * max(bw >> 1, 1) + (x >> 7); blk = B4[((y >> 4) & 7) * 4 + ((x >> 5) & 3)]
    col = (y >> 2) & 3; row = (y & 3) ^ ((col & 1) * 2)
    return (bp * 512 + page * 16384 + blk * 512 + col * 128 + C4[row, x & 31]) & (2 * MEM - 1)


class Render:
    def __init__(self, state, fbp, width=512, height=512):
        self.mem = np.frombuffer(state[0x1a9:0x1a9 + MEM], dtype=np.uint8).copy()
        self.fbp = fbp
        self.depths = {}        # ZBP -> depth image (the dump's own Z buffers are not decoded: each starts cleared)
        self.fbw = {}           # FBP -> FBW last drawn with
        self.fpsm = {}          # FBP -> PSM last drawn with (the output reads CT16 buffers as such)
        self.W, self.H = 1024, 1024
        self.trx = None
        self.trunc = np.floor   # GS truncation of colour arithmetic; --exact swaps in the identity (a float renderer)

    # ---- uploads ------------------------------------------------------------------------------------------------
    def image(self, gs, data):
        bb, pos, reg = gs.r.get(0x50, 0), gs.r.get(0x51, 0), gs.r.get(0x52, 0)
        dbp, dbw, dpsm = (bb >> 32) & 0x3fff, (bb >> 48) & 0x3f, (bb >> 56) & 0x3f
        dx, dy = (pos >> 32) & 0x7ff, (pos >> 48) & 0x7ff
        w, h = reg & 0xfff, (reg >> 32) & 0xfff
        # A transfer continues over IMAGE packets until the next TRXDIR: two uploads with the same registers (VP2 streams
        # same-size model textures through one block, e.g. 35327076:8a5 then 39317076:1217 at 3180) are two transfers.
        if self.trx is None or self.trx[0] != (bb, pos, reg, gs.transfers):
            self.trx = [(bb, pos, reg, gs.transfers), 0]; self.carry = b''
        k = self.trx[1]
        mem32 = self.mem.view(np.uint32)
        if dpsm == 0:
            words = np.frombuffer(data, dtype=np.uint32); n = min(len(words), max(w * h - k, 0))
            p = k + np.arange(n); mem32[addr32(dbp, dbw, dx + p % w, dy + p // w)] = words[:n]; self.trx[1] = k + len(words)
        elif dpsm == 1:   # CT24: 3 bytes a pixel into a CT32 word's low 24 bits (alpha kept)
            if not hasattr(self, 'carry'): self.carry = b''
            raw = self.carry + bytes(data); usable = len(raw) // 3 * 3; self.carry = raw[usable:]
            b = np.frombuffer(raw[:usable], dtype=np.uint8).reshape(-1, 3).astype(np.uint32); px = b[:, 0] | (b[:, 1] << 8) | (b[:, 2] << 16)
            n = min(len(px), max(w * h - k, 0)); pp = k + np.arange(n); a32 = addr32(dbp, dbw, dx + pp % w, dy + pp // w)
            mem32[a32] = (mem32[a32] & np.uint32(0xff000000)) | px[:n]; self.trx[1] = k + len(px)
        elif dpsm == 0x13:
            b = np.frombuffer(data, dtype=np.uint8); n = min(len(b), max(w * h - k, 0))
            p = k + np.arange(n); self.mem[addr8(dbp, dbw, dx + p % w, dy + p // w)] = b[:n]; self.trx[1] = k + len(b)
        elif dpsm == 0x14:
            b = np.frombuffer(data, dtype=np.uint8); nib = np.stack([b & 15, b >> 4], -1).ravel(); n = min(len(nib), max(w * h - k, 0))
            p = k + np.arange(n); a4 = addr4(dbp, dbw, dx + p % w, dy + p // w); by = a4 >> 1; hi = (a4 & 1).astype(bool)
            v = self.mem[by]; v = np.where(hi, (v & 0x0f) | (nib[:n] << 4), (v & 0xf0) | nib[:n]).astype(np.uint8)
            self.mem[by] = v; self.trx[1] = k + len(nib)
        elif dpsm in (0x1b, 0x24, 0x2c):   # 8H / 4HL / 4HH: indices in a CT32 word's bits 24..31 / 24..27 / 28..31
            raw = np.frombuffer(data, dtype=np.uint8)
            vals = raw if dpsm == 0x1b else np.stack([raw & 15, raw >> 4], -1).ravel()
            n = min(len(vals), max(w * h - k, 0)); p = k + np.arange(n); a32 = addr32(dbp, dbw, dx + p % w, dy + p // w)
            shift, bits = {0x1b: (24, 0xff), 0x24: (24, 0x0f), 0x2c: (28, 0x0f)}[dpsm]
            mem32[a32] = (mem32[a32] & ~np.uint32(bits << shift)) | (vals[:n].astype(np.uint32) << shift); self.trx[1] = k + len(vals)
        else:
            print(f'unhandled upload psm {dpsm:x}', file=sys.stderr)

    # ---- textures -----------------------------------------------------------------------------------------------
    def texel_rgba(self, tex0, x, y, texa=0x80):
        tbp, tbw, psm = tex0 & 0x3fff, (tex0 >> 14) & 0x3f, (tex0 >> 20) & 0x3f
        cbp, csa = (tex0 >> 37) & 0x3fff, (tex0 >> 56) & 0x1f
        mem32 = self.mem.view(np.uint32)
        if psm == 0: return mem32[addr32(tbp, tbw, x, y)]
        if psm == 1:   # CT24: alpha from TEXA (TA0; AEM: 0 where RGB is 0)
            w = mem32[addr32(tbp, tbw, x, y)] & np.uint32(0xffffff); a = np.uint32((texa & 0xff) << 24)
            return np.where((texa >> 15) & 1 and True, np.where(w == 0, w, w | a), w | a) if (texa >> 15) & 1 else w | a
        if psm == 0x13: return self.palette(cbp, 0, 256)[self.mem[addr8(tbp, tbw, x, y)]]
        if psm == 0x14:
            a4 = addr4(tbp, tbw, x, y); return self.palette(cbp, csa, 16)[(self.mem[a4 >> 1] >> (4 * (a4 & 1))) & 15]
        if psm == 0x1b: return self.palette(cbp, 0, 256)[mem32[addr32(tbp, tbw, x, y)] >> 24]
        if psm == 0x2c: return self.palette(cbp, csa, 16)[(mem32[addr32(tbp, tbw, x, y)] >> 28) & 15]
        if psm == 0x24: return self.palette(cbp, csa, 16)[(mem32[addr32(tbp, tbw, x, y)] >> 24) & 15]
        if psm == 2: return ct16_to_32(self.mem.view(np.uint16)[addr16(tbp, tbw, x, y)], texa)
        if psm == 0x30: return mem32[addr32z(tbp, tbw, x, y)]
        if psm == 0x31:   # Z24 read as a texture: like CT24 (alpha from TEXA)
            w = mem32[addr32z(tbp, tbw, x, y)] & np.uint32(0xffffff); a = np.uint32((texa & 0xff) << 24)
            return np.where(w == 0, w, w | a) if (texa >> 15) & 1 else w | a
        raise ValueError(f'texture psm {psm:x}')

    def load_clut(self, tex0):
        # TEX0 with CLD 1 (or 2 / 3, or 4 / 5 when CBP changed): the CLUT buffer takes the palette now (CSM1, CT32).
        cld, cbp, csa, psm = (tex0 >> 61) & 7, (tex0 >> 37) & 0x3fff, (tex0 >> 56) & 0x1f, (tex0 >> 20) & 0x3f
        if psm not in (0x13, 0x14, 0x1b, 0x24, 0x2c) or cld == 0: return
        if not hasattr(self, 'cbp_regs'): self.cbp_regs = [None, None]   # CBP0 / CBP1
        if cld in (4, 5) and self.cbp_regs[cld - 4] == cbp: return
        if cld in (2, 4): self.cbp_regs[0] = cbp
        if cld in (3, 5): self.cbp_regs[1] = cbp
        if not hasattr(self, 'clut'): self.clut = np.zeros(512, np.uint32)
        mem32 = self.mem.view(np.uint32)
        n = 256 if psm in (0x13, 0x1b) else 16
        e = np.arange(n); base = 0 if n == 256 else 16 * csa
        x, y = (e & 7) | ((e & 0x10) >> 1), ((e >> 5) << 1) | ((e >> 3) & 1)
        self.clut[base:base + n] = mem32[addr32(cbp, 1, x, y)]

    def palette(self, cbp, csa, n):
        if hasattr(self, 'clut'):
            out = np.zeros(256, np.uint32); out[:n] = self.clut[(0 if n == 256 else 16 * csa):(0 if n == 256 else 16 * csa) + n]; return out
        mem32 = self.mem.view(np.uint32)
        e = np.arange(256) if n == 256 else np.arange(16) + 16 * csa
        x, y = (e & 7) | ((e & 0x10) >> 1), ((e >> 5) << 1) | ((e >> 3) & 1)
        out = np.zeros(256, np.uint32); out[:len(e)] = mem32[addr32(cbp, 1, x, y)]
        return out

    def sample(self, p, u, v):
        tex0, tex1, clamp = p['tex0'], p['tex1'], p['clamp']
        tw, th = 1 << ((tex0 >> 26) & 15), 1 << ((tex0 >> 30) & 15)
        bil = (tex1 >> 5) & 1
        wms, wmt = clamp & 3, (clamp >> 2) & 3

        # CLAMP: 0 REPEAT, 1 CLAMP, 2 REGION_CLAMP to [MIN, MAX], 3 REGION_REPEAT (c & MIN) | MAX.
        minu, maxu, minv, maxv = (clamp >> 4) & 0x3ff, (clamp >> 14) & 0x3ff, (clamp >> 24) & 0x3ff, (clamp >> 34) & 0x3ff

        def wrap(c, size, mode, lo, hi):
            c = c.astype(np.int64)
            if mode == 0: return c % size
            if mode == 1: return np.clip(c, 0, size - 1)
            if mode == 2: return np.clip(c, lo, hi)
            return (c & lo) | hi

        def fetch(x, y):
            t = self.texel_rgba(tex0, wrap(x, tw, wms, minu, maxu), wrap(y, th, wmt, minv, maxv), p.get('texa', 0x80))
            return np.stack([(t >> (8 * k)) & 255 for k in range(4)], -1).astype(np.float64)
        if not bil:
            return fetch(np.floor(u), np.floor(v))
        u = u - 0.5; v = v - 0.5; x0 = np.floor(u); y0 = np.floor(v); fx = (u - x0)[..., None]; fy = (v - y0)[..., None]
        c00, c10, c01, c11 = fetch(x0, y0), fetch(x0 + 1, y0), fetch(x0, y0 + 1), fetch(x0 + 1, y0 + 1)
        return self.trunc((c00 * (1 - fx) + c10 * fx) * (1 - fy) + (c01 * (1 - fx) + c11 * fx) * fy)

    # ---- rasterization ------------------------------------------------------------------------------------------
    def draw(self, p):
        self.nprim = getattr(self, 'nprim', -1) + 1   # primitives drawn so far (every buffer): --stop-prim's index when one frame is drawn
        t = p['type']
        if t not in (3, 4, 5, 6): return
        # SKIPRANGE=a-b[,c-d]: leave out those primitives (frame indices), e.g. one object's later layers, to compare with a
        # native capture that draws everything else.
        if os.environ.get('SKIPRANGE') and any(int(a) <= self.nprim < int(b) for a, b in (r.split('-') for r in os.environ['SKIPRANGE'].split(','))): return
        ofx, ofy = (p['xyoff'] & 0xffff) / 16, ((p['xyoff'] >> 32) & 0xffff) / 16
        V = p['verts']
        xs = np.array([q['x'] - ofx for q in V]); ys = np.array([q['y'] - ofy for q in V])
        zs = np.array([float(q['z']) for q in V])
        cols = np.array([[(q['rgba'] >> (8 * k)) & 255 for k in range(4)] for q in V], float)
        fogs = np.array([q['f'] if q['f'] is not None else 255 for q in V], float)
        tme, fst, iip, fge, abe = p['prim'] & 0x10, p['prim'] & 0x100, p['prim'] & 8, p['prim'] & 0x20, p['prim'] & 0x40
        tex0 = p['tex0']; tw, th = 1 << ((tex0 >> 26) & 15), 1 << ((tex0 >> 30) & 15)
        if fst:
            us = np.array([(q['uv'] & 0x3fff) / 16 for q in V]); vs = np.array([((q['uv'] >> 16) & 0x3fff) / 16 for q in V]); qs = np.ones(len(V))
        else:
            f = lambda w: struct.unpack('<f', struct.pack('<I', w & 0xffffffff))[0]
            qs = np.array([q['q'] or 1.0 for q in V]); us = np.array([f(q['st']) * tw for q in V]); vs = np.array([f(q['st'] >> 32) * th for q in V])
        sc = p['scissor']; sx0, sx1, sy0, sy1 = sc & 0x7ff, (sc >> 16) & 0x7ff, (sc >> 32) & 0x7ff, (sc >> 48) & 0x7ff
        if t == 6:
            x0, x1 = sorted(xs[:2]); y0, y1 = sorted(ys[:2])
            X = np.arange(max(int(np.ceil(x0)), sx0, 0), min(int(np.ceil(x1)) - 1, sx1, self.W - 1) + 1)
            Y = np.arange(max(int(np.ceil(y0)), sy0, 0), min(int(np.ceil(y1)) - 1, sy1, self.H - 1) + 1)
            if not len(X) or not len(Y): return
            gx, gy = np.meshgrid(X.astype(float), Y.astype(float))
            ax = (gx - xs[0]) / (xs[1] - xs[0]) if xs[1] != xs[0] else 0 * gx
            ay = (gy - ys[0]) / (ys[1] - ys[0]) if ys[1] != ys[0] else 0 * gy
            U = us[0] + ax * (us[1] - us[0]); Vv = vs[0] + ay * (vs[1] - vs[0])
            Z = np.full(gx.shape, zs[1]); C = np.broadcast_to(cols[1], gx.shape + (4,)); F = np.full(gx.shape, fogs[1])
            yy, xx = np.meshgrid(Y, X, indexing='ij')
        else:
            (ax_, bx_, cx_), (ay_, by_, cy_) = xs[:3], ys[:3]
            den = (by_ - cy_) * (ax_ - cx_) + (cx_ - bx_) * (ay_ - cy_)
            if den == 0: return
            X = np.arange(max(int(np.ceil(xs.min())), sx0, 0), min(int(np.ceil(xs.max())) - 1, sx1, self.W - 1) + 1)
            Y = np.arange(max(int(np.ceil(ys.min())), sy0, 0), min(int(np.ceil(ys.max())) - 1, sy1, self.H - 1) + 1)
            if not len(X) or not len(Y): return
            gx, gy = np.meshgrid(X.astype(float), Y.astype(float))
            l1 = ((by_ - cy_) * (gx - cx_) + (cx_ - bx_) * (gy - cy_)) / den
            l2 = ((cy_ - ay_) * (gx - cx_) + (ax_ - cx_) * (gy - cy_)) / den
            l3 = 1 - l1 - l2
            inside = (l1 >= -1e-9) & (l2 >= -1e-9) & (l3 >= -1e-9)
            if not inside.any(): return
            L = np.stack([l1, l2, l3], -1)[inside]
            yy, xx = np.meshgrid(Y, X, indexing='ij'); yy = yy[inside]; xx = xx[inside]
            Z = L @ zs[:3]; F = L @ fogs[:3]
            C = L @ cols[:3] if iip else np.broadcast_to(cols[2], L.shape[:1] + (4,))
            Qi = L @ qs[:3]; U = (L @ (us[:3] * (1 if fst else qs[:3] * 0 + 1))); Vv = L @ vs[:3]
            if not fst: U = U / Qi; Vv = Vv / Qi
        if t == 6 and not fst:
            U = U / qs[1]; Vv = Vv / qs[1]
        # depth test
        test = p['test']; zte, ztst = (test >> 16) & 1, (test >> 17) & 3
        zb = p['zbuf']; zmsk = (zb >> 32) & 1; zpsm = (zb >> 24) & 15
        # Z32 / Z24 live in GS memory at ZBP (frame width), so later passes can sample them; Z16 keeps a private image.
        zmem = zpsm in (0, 1)
        if zmem:
            zat = addr32z((zb & 0x1ff) * 32, (p['framereg'] >> 16) & 0x3f, xx, yy); zold = self.mem.view(np.uint32)[zat]
            d = (zold & np.uint32(0xffffff) if zpsm == 1 else zold).astype(np.float64)
            Z = np.minimum(np.floor(Z), 0xffffff if zpsm == 1 else 0xffffffff)
        else:
            depth = self.depths.setdefault(zb & 0x1ff, np.zeros((self.H, self.W), np.float64))
            d = depth[yy, xx]
        if zte:
            ok = np.ones(Z.shape, bool) if ztst == 1 else (Z >= d) if ztst == 2 else (Z > d) if ztst == 3 else np.zeros(Z.shape, bool)
        else:
            ok = np.ones(Z.shape, bool)
        # colour
        if tme:
            T = self.sample(p, U, Vv)
            tfx, tcc = (tex0 >> 35) & 3, (tex0 >> 34) & 1
            if tfx == 0: rgb = np.minimum(self.trunc(T[..., :3] * C[..., :3] / 128), 255); a = np.minimum(self.trunc(T[..., 3] * C[..., 3] / 128), 255) if tcc else C[..., 3]
            elif tfx == 1: rgb = T[..., :3]; a = T[..., 3] if tcc else C[..., 3]
            else: rgb = np.minimum(self.trunc(T[..., :3] * C[..., :3] / 128) + C[..., 3:4], 255); a = T[..., 3] if tcc else C[..., 3]
        else:
            rgb = self.trunc(C[..., :3]); a = self.trunc(C[..., 3])
        if fge:
            fog = np.array([(p['fogcol'] >> (8 * k)) & 255 for k in range(3)], float)
            rgb = self.trunc((F[..., None] * rgb + (255 - F[..., None]) * fog) / 256) if self.trunc is np.floor else (F[..., None] * rgb + (255 - F[..., None]) * fog) / 255
        # alpha test
        ate, atst, aref, afail = test & 1, (test >> 1) & 7, (test >> 4) & 0xff, (test >> 12) & 3
        write_rgb = ok.copy(); write_z = ok & (not zmsk)
        if ate:
            pas = [a < 0, a >= 0, a < aref, a <= aref, a == aref, a >= aref, a > aref, a != aref][atst]
            if afail == 0: write_rgb &= pas; write_z &= pas
            elif afail == 1: write_z &= pas   # FB only
            elif afail == 2: write_rgb &= pas  # ZB only
            else: write_rgb &= pas; write_z &= pas
        fr = p['framereg']; fbp, fbw, fpsm = fr & 0x1ff, (fr >> 16) & 0x3f, (fr >> 24) & 0x3f
        if fpsm not in (0, 1, 2): print(f'unhandled frame psm {fpsm:x}', file=sys.stderr); return
        self.fbw[fbp] = fbw; self.fpsm[fbp] = fpsm
        if fpsm == 2:   # CT16: work in CT32 terms (alpha bit 15 reads as 0x80), pack back on store
            mem16 = self.mem.view(np.uint16); at16 = addr16(fbp * 32, fbw, xx, yy); old16 = mem16[at16].astype(np.uint32)
            old = ct16_to_32(old16, 0x80 << 32); mem32 = None
        else:
            mem32 = self.mem.view(np.uint32); at = addr32(fbp * 32, fbw, xx, yy); old = mem32[at]
        dst = np.stack([(old >> (8 * k)) & 255 for k in range(4)], -1).astype(np.float64)
        if fpsm == 1: dst[..., 3] = 128   # CT24: no alpha stored; reads as 0x80 (TEXA AEM 0)
        if (test >> 14) & 1 and fpsm == 0:   # DATE: the pixel passes only where the frame alpha's bit 7 equals DATM
            date = ((old >> 31) & 1) == ((test >> 15) & 1); write_rgb &= date; write_z &= date
        if abe:
            al = p['alpha']; A, B, Cc, D = al & 3, (al >> 2) & 3, (al >> 4) & 3, (al >> 6) & 3; fix = (al >> 32) & 0xff
            pick = lambda k: rgb if k == 0 else dst[..., :3] if k == 1 else np.zeros_like(rgb)
            cf = a[..., None] if Cc == 0 else dst[..., 3:4] if Cc == 1 else np.full(rgb.shape[:-1] + (1,), float(fix))
            out = self.trunc((pick(A) - pick(B)) * cf / 128) + pick(D)
        else:
            out = rgb
        out = np.clip(out, 0, 255)
        fba = p['fba'] & 1
        newa = np.clip(np.floor(a + 0.5), 0, 255).astype(np.int64) | (0x80 if fba else 0)   # FBA sets bit 7
        mask = p['framereg'] >> 32
        res = dst.copy()
        for ch in range(3):
            if not (mask >> (8 * ch)) & 0xff: res[write_rgb, ch] = out[write_rgb, ch]
        if not (mask >> 24) & 0xff and fpsm in (0, 2): res[write_rgb, 3] = newa[write_rgb]
        if fpsm == 2:
            b = np.clip(np.floor(res + 0.5), 0, 255).astype(np.uint32)
            new16 = (b[..., 0] >> 3) | ((b[..., 1] >> 3) << 5) | ((b[..., 2] >> 3) << 10) | ((b[..., 3] >> 7) << 15)
            m = mask & 0xffffffff
            m16 = ((m >> 3) & 31) | (((m >> 11) & 31) << 5) | (((m >> 19) & 31) << 10) | (((m >> 31) & 1) << 15)
            new16 = (old16 & m16) | (new16 & ~np.uint32(m16) & 0xffff)
            mem16[at16] = np.where(write_rgb, new16, old16).astype(np.uint16)
            self.store_z(zmem, zat if zmem else None, zold if zmem else None, zpsm, Z, write_z, None if zmem else depth, yy, xx)
            return
        # Stored as bytes, as the GS does (and as a float renderer's 8-bit target rounds); FBMSK per bit.
        b = np.clip(np.floor(res + 0.5), 0, 255).astype(np.uint32)
        new = b[..., 0] | (b[..., 1] << 8) | (b[..., 2] << 16) | (b[..., 3] << 24)
        new = (old & np.uint32(mask & 0xffffffff)) | (new & ~np.uint32(mask & 0xffffffff))
        if fpsm == 1: new = (old & np.uint32(0xff000000)) | (new & np.uint32(0xffffff))
        mem32[at] = np.where(write_rgb, new, old)
        self.store_z(zmem, zat if zmem else None, zold if zmem else None, zpsm, Z, write_z, None if zmem else depth, yy, xx)

    def store_z(self, zmem, zat, zold, zpsm, Z, write_z, depth, yy, xx):
        if zmem:
            zn = Z.astype(np.uint32)
            if zpsm == 1: zn = (zold & np.uint32(0xff000000)) | zn
            self.mem.view(np.uint32)[zat] = np.where(write_z, zn, zold)
        else:
            dz = depth[yy, xx]; dz[write_z] = Z[write_z]; depth[yy, xx] = dz


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('dump'); ap.add_argument('--frame', type=int, required=True); ap.add_argument('--fbp', type=lambda s: int(s, 16), required=True)
    ap.add_argument('--stop-fbmsk', type=lambda s: int(s, 16), default=None); ap.add_argument('--out', required=True)
    ap.add_argument('--stop-fbp', type=lambda s: int(s, 16), default=None, help='end at the first draw into this frame buffer (the post chain)')
    ap.add_argument('--stop-prim', type=int, default=None, help='end before this primitive (its index among the frame primitives, every buffer)')
    ap.add_argument('--from-frame', type=int, default=None, help='also draw the frames from this one (buffers kept across frames)')
    ap.add_argument('--height', type=int, default=512, help='rows of the --fbp buffer written to --out')
    ap.add_argument('--alpha', action='store_true', help='write the buffer alpha (as grey) instead of its colour')
    ap.add_argument('--exact', action='store_true', help='unrounded colour arithmetic (what a float renderer computes), for comparison')
    a = ap.parse_args()
    d = g.load(a.dump); state, regs, pk = g.packets(d)
    r = Render(state, a.fbp)
    if a.exact: r.trunc = lambda v: v
    gs = g.Gs(); drawn = [0]; stop = [False]; counted = [0]
    orig_append = gs.prims.append

    def on_prim(p):
        orig_append(p)
        if gs.frame == a.frame and a.stop_prim is not None:
            counted[0] += 1
            if counted[0] > a.stop_prim: stop[0] = True
        if gs.frame == a.frame and a.stop_fbp is not None and (p['framereg'] & 0x1ff) == a.stop_fbp: stop[0] = True
        if gs.frame == a.frame and a.stop_fbmsk is not None and (p['framereg'] >> 32) == a.stop_fbmsk: stop[0] = True
        if stop[0] or not (a.from_frame if a.from_frame is not None else a.frame) <= gs.frame <= a.frame: return
        r.draw(p); drawn[0] += 1
    gs.prims = type('L', (list,), {'append': lambda self, p: on_prim(p)})()
    gs.on_tex0 = r.load_clut
    for p in pk:
        if p[0] == 'vsync':
            gs.frame += 1
            if gs.frame > a.frame: break
        elif p[0] == 'transfer':
            data = p[2]; at = 0
            while at + 16 <= len(data):
                lo, hi = struct.unpack_from('<QQ', data, at)
                nloop = lo & 0x7fff; flg = (lo >> 58) & 3; nreg = (lo >> 60) & 15 or 16
                if flg == 2:
                    r.image(gs, data[at + 16: at + 16 + nloop * 16]); at += 16 + nloop * 16
                else:
                    size = 16 + (nloop * nreg * 16 if flg == 0 else ((nloop * nreg + 1) // 2) * 16)
                    g.gif(gs, data[at: at + size]); at += size
    from PIL import Image
    fbw = r.fbw.get(a.fbp, 8); y, x = np.mgrid[0:a.height, 0:64 * fbw]
    if r.fpsm.get(a.fbp) == 2: w = ct16_to_32(r.mem.view(np.uint16)[addr16(a.fbp * 32, fbw, x, y)], 0x80 << 32)
    else: w = r.mem.view(np.uint32)[addr32(a.fbp * 32, fbw, x, y)]
    Image.fromarray(np.stack([(w >> (24 if a.alpha else 8 * k)) & 255 for k in range(3)], -1).astype(np.uint8)).save(a.out)
    print('drawn', drawn[0], 'saved', a.out)


if __name__ == '__main__':
    main()
