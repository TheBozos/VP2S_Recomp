#!/usr/bin/env python3
"""The extracted asset files (build/extract/assets) as one store file, for the player's build.

tools/extract.py, vp2_archives.py and vp2_encrypted_assets.py wrote ~30,600 loose files (3.5 GB) and the conversions
read them all back. Windows' real-time protection scans each new file on its first open: writing them took 139 s here
and the first read of them 91 s, against 3 s and 1.4 s for the same bytes in one file. With VP2S_PACKED_ASSETS=1
(tools/vp2s_build.py sets it) the writers append to <assets>.vas instead; every reader goes through Assets, which
sees the store and any loose files alike (a development tree keeps its loose files and its run-time captures).

Format (little endian): "VPAS", u32 version 1; then records: u32 name length, the name (UTF-8, relative to the
assets folder, '/' separated), u64 size, the bytes. A name written again replaces the earlier record (the last one
counts), as a rewritten loose file did. Names are listed as os.walk listed the folder: a folder's files sorted, root
files first, then its folders in sorted order.
"""
import os
import struct

MAGIC = b'VPAS'
VERSION = 1


def packed_mode():
    return os.environ.get('VP2S_PACKED_ASSETS') == '1'


def store_path(assets):
    return os.path.normpath(str(assets)) + '.vas'


def order_key(name):
    parts = name.split('/')
    return tuple((1, p) for p in parts[:-1]) + ((0, parts[-1]),)


class Assets:
    """The assets under one folder: its store (if any) and its loose files (a loose file wins over a stored one)."""

    def __init__(self, assets, write=False):
        self.root = os.path.normpath(str(assets))
        self.path = store_path(self.root)
        self.index = {}  # name -> (offset of the bytes, size)
        self.loose = {}  # name -> path
        self._reader = None
        self._writer = None
        if os.path.isfile(self.path):
            self._load()
        if os.path.isdir(self.root):
            for folder, _, names in os.walk(self.root):
                rel = os.path.relpath(folder, self.root).replace(os.sep, '/')
                for name in names:
                    key = name if rel == '.' else rel + '/' + name
                    self.loose[key] = os.path.join(folder, name)
        if write and packed_mode():
            new = not os.path.isfile(self.path)
            self._writer = open(self.path, 'ab')
            if new:
                self._writer.write(MAGIC + struct.pack('<I', VERSION))

    def _load(self):
        with open(self.path, 'rb') as f:
            head = f.read(8)
            if head[:4] != MAGIC or struct.unpack_from('<I', head, 4)[0] != VERSION:
                raise SystemExit('%s: not an asset store' % self.path)
            at = 8
            while True:
                raw = f.read(4)
                if len(raw) < 4:
                    break
                length, = struct.unpack('<I', raw)
                name = f.read(length).decode('utf-8')
                size, = struct.unpack('<Q', f.read(8))
                at += 4 + length + 8
                self.index[name] = (at, size)
                at += size
                f.seek(at)

    # -- reading

    def names(self):
        """Every asset name, in the order the tools walked the folder."""
        return sorted(set(self.index) | set(self.loose), key=order_key)

    def __contains__(self, name):
        return name in self.loose or name in self.index

    def read(self, name):
        path = self.loose.get(name)
        if path is not None:
            with open(path, 'rb') as f:
                return f.read()
        at, size = self.index[name]
        if self._writer is not None:
            self._writer.flush()
        if self._reader is None:
            self._reader = open(self.path, 'rb')
        self._reader.seek(at)
        return self._reader.read(size)

    def size(self, name):
        path = self.loose.get(name)
        return os.path.getsize(path) if path is not None else self.index[name][1]

    def read_head(self, name, n):
        """The first n bytes (fewer if the asset is shorter)."""
        path = self.loose.get(name)
        if path is not None:
            with open(path, 'rb') as f:
                return f.read(n)
        at, size = self.index[name]
        if self._writer is not None:
            self._writer.flush()
        if self._reader is None:
            self._reader = open(self.path, 'rb')
        self._reader.seek(at)
        return self._reader.read(min(n, size))

    def items(self):
        for name in self.names():
            yield name, self.read(name)

    def stamp(self, name):
        """(size, a change stamp) for incremental tools: the loose file's mtime, or the store's."""
        path = self.loose.get(name)
        if path is not None:
            st = os.stat(path)
            return st.st_size, st.st_mtime_ns
        return self.index[name][1], os.stat(self.path).st_mtime_ns

    def display(self, name):
        """A path to show in messages."""
        return self.loose.get(name) or '%s:%s' % (self.path, name)

    # -- writing

    def write(self, name, data):
        """Writes (or replaces) an asset: into the store in packed mode, else as a loose file."""
        if self._writer is None:
            path = os.path.join(self.root, *name.split('/'))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'wb') as f:
                f.write(data)
            self.loose[name] = path
            return
        raw = name.encode('utf-8')
        self._writer.write(struct.pack('<I', len(raw)) + raw + struct.pack('<Q', len(data)))
        at = self._writer.tell()
        self._writer.write(data)
        self.index[name] = (at, len(data))

    def close(self):
        for f in (self._reader, self._writer):
            if f is not None:
                f.close()
        self._reader = self._writer = None

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()
