#!/usr/bin/env python3
"""The extraction tools' inner loops compiled from tools/vp2_native.c, when there is a compiled copy: VP2S_NATIVE_LIB
names it (tools/vp2s_build.py makes it at the extract step). LIB is None otherwise, and the tools use their Python
code: the results are the same, minutes slower over a whole disc.

  tools/vp2_native.py <out library> [--cc gcc]     compiles it
"""
import argparse
import ctypes
import os
import subprocess
import sys

SOURCE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'vp2_native.c')
VERSION = 1


def compile_library(out, cc='gcc', env=None):
    """Compiles SOURCE to the library `out`; the compiler's CompletedProcess."""
    flags = ['-O2', '-shared', '-static-libgcc'] + ([] if os.name == 'nt' else ['-fPIC'])
    return subprocess.run([cc, *flags, '-o', out, SOURCE], env=env, stdin=subprocess.DEVNULL, capture_output=True,
                          text=True, encoding='utf-8', errors='replace')


def load(path):
    """The library at path, or None when it cannot be used."""
    try:
        lib = ctypes.CDLL(os.path.abspath(path))
        if lib.vp2_native_version() != VERSION:
            return None
        size, data = ctypes.c_size_t, ctypes.c_char_p
        lib.vp2_slz.argtypes = [ctypes.c_int, data, size, size, ctypes.c_void_p, size]
        lib.vp2_slz.restype = ctypes.c_ssize_t
        lib.vp2_sle.argtypes = [data, size, data, ctypes.c_void_p]
        lib.vp2_sle.restype = None
        lib.vp2_stream.argtypes = [ctypes.POINTER(ctypes.c_uint32), data, size, ctypes.c_void_p]
        lib.vp2_stream.restype = None
        return lib
    except (OSError, AttributeError):
        return None


LIB = load(os.environ['VP2S_NATIVE_LIB']) if os.environ.get('VP2S_NATIVE_LIB') else None


def slz(lib, typ, payload, limit):
    """slz._type1 / _type2 / _type3 up to limit bytes; IndexError on a stream they fail on."""
    out = ctypes.create_string_buffer(limit + 0x200)  # a copy or a run can pass the limit by 0x112 bytes
    n = lib.vp2_slz(typ, payload, len(payload), limit, out, len(out))
    if n < 0:
        raise IndexError('compressed data ends early or copies from before its start')
    return ctypes.string_at(out, n)


def sle(lib, payload, key):
    out = ctypes.create_string_buffer(len(payload) or 1)
    lib.vp2_sle(payload, len(payload), key, out)
    return ctypes.string_at(out, len(payload))


def stream(lib, state, data):
    """(A, V, P) and the bytes of vp2_archives.Stream.decrypt."""
    words = len(data) // 4
    st = (ctypes.c_uint32 * 3)(*state)
    out = ctypes.create_string_buffer(4 * words or 1)
    lib.vp2_stream(st, data, words, out)
    return tuple(st), ctypes.string_at(out, 4 * words) + data[4 * words:]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('out')
    ap.add_argument('--cc', default='gcc')
    a = ap.parse_args()
    r = compile_library(a.out, a.cc)
    sys.stderr.write(r.stderr)
    if r.returncode or load(a.out) is None:
        print('%s: not usable' % a.out)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
