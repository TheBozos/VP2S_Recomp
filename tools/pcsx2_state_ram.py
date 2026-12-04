#!/usr/bin/env python3
"""EE RAM out of a PCSX2 .p2s (zip, zstd entries = method 93).  python tools/pcsx2_state_ram.py STATE.p2s OUT.bin"""
import struct, sys, zipfile, zstandard
z = zipfile.ZipFile(sys.argv[1]); i = z.getinfo('eeMemory.bin')
f = open(sys.argv[1], 'rb'); f.seek(i.header_offset); h = f.read(30)
n, m = struct.unpack_from('<HH', h, 26); f.seek(i.header_offset + 30 + n + m)
raw = f.read(i.compress_size)
data = raw if i.compress_type == 0 else zstandard.ZstdDecompressor().decompress(raw, max_output_size=i.file_size)
open(sys.argv[2], 'wb').write(data); print(len(data))
