"""SSX (2000)'s disc, read only (notes/tracks/OG.md section 1).

The user's image is one raw MODE2/2352 track (`SSX (USA).bin`): each 2352-byte sector holds 2048 user bytes at +24
(Mode 2 Form 1). A plain 2048-byte ISO of the same disc, or a folder the disc was extracted to, read the same. ISO
9660 only (no Joliet); paths are upper case and `/`-separated (`DATA/MODELS/SNOW.BIG`). Standard library only.
"""
import os
import struct


class DiscError(ValueError):
    pass


class Disc:
    """`Disc(image=PATH)` for a .bin (2352) or .iso (2048), `Disc(root=DIR)` for an extracted copy."""

    def __init__(self, image=None, root=None):
        self.image, self.root = image, root
        self._dir = None
        if image is not None:
            size = os.path.getsize(image)
            with open(image, 'rb') as f:
                f.seek(16 * 2352 + 24)
                raw = f.read(6)[1:6] == b'CD001'
            if raw:
                self.sector_size, self.user_offset = 2352, 24
            elif size % 2048 == 0:
                self.sector_size, self.user_offset = 2048, 0
            else:
                raise DiscError('%s: neither a 2352-byte raw image nor a 2048-byte ISO' % image)
            pvd = self._sectors(16, 1)
            if pvd[1:6] != b'CD001':
                raise DiscError('%s: no ISO 9660 volume descriptor' % image)
            self._root_rec = pvd[156:156 + 34]

    def _sectors(self, lba, n):
        out = bytearray()
        with open(self.image, 'rb') as f:
            for i in range(n):
                f.seek((lba + i) * self.sector_size + self.user_offset)
                out += f.read(2048)
        return bytes(out)

    def _extent(self, rec):
        lba, length = struct.unpack_from('<I', rec, 2)[0], struct.unpack_from('<I', rec, 10)[0]
        return self._sectors(lba, (length + 2047) // 2048)[:length]

    def _lookup(self, path):
        rec = self._root_rec
        for part in path.upper().split('/'):
            data, p, found = self._extent(rec), 0, None
            while p < len(data):
                n = data[p]
                if n == 0:
                    p = (p // 2048 + 1) * 2048
                    continue
                name = data[p + 33:p + 33 + data[p + 32]].split(b';')[0].decode('ascii', 'replace').upper()
                if name == part:
                    found = data[p:p + n]
                    break
                p += n
            if found is None:
                raise DiscError('%s: not on the disc' % path)
            rec = found
        return rec

    def read(self, path):
        """The bytes of the file at `path` (e.g. DATA/MODELS/SNOW.BIG)."""
        if self.root is not None:
            full = os.path.join(self.root, *path.split('/'))
            if not os.path.isfile(full):
                raise DiscError('%s: not in %s' % (path, self.root))
            with open(full, 'rb') as f:
                return f.read()
        rec = self._lookup(path)
        if rec[25] & 2:
            raise DiscError('%s: a directory' % path)
        return self._extent(rec)

    def system_cnf(self):
        """(serial, VER) from SYSTEM.CNF: ('SLUS_200.95', '1.00') on the user's disc."""
        text = self.read('SYSTEM.CNF').decode('latin-1')
        boot = ver = None
        for line in text.splitlines():
            k, _, v = line.partition('=')
            if k.strip() == 'BOOT2':
                boot = v.strip().split('\\')[-1].split(';')[0]
            elif k.strip() == 'VER':
                ver = v.strip()
        return boot, ver
