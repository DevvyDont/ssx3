"""Read-only access to the user's SSX Tricky disc: an ISO 9660 image (2048-byte sectors) or an extracted folder.

Only the files the importer needs are read; nothing is written. Paths are '/'-separated and matched without case.
"""
import re
import struct
from pathlib import Path

SECTOR = 2048


class DiscError(ValueError):
    pass


class Disc:
    def __init__(self, iso=None, root=None):
        if (iso is None) == (root is None):
            raise DiscError("give exactly one of an ISO image or an extracted folder")
        self.iso, self.root = iso, root
        if iso is not None:
            with open(iso, "rb") as f:
                f.seek(16 * SECTOR)
                pvd = f.read(SECTOR)
            if pvd[0] != 1 or pvd[1:6] != b"CD001":
                raise DiscError("%s: no ISO 9660 primary volume descriptor" % iso)
            self._root_rec = pvd[156:156 + 34]

    def _iso_dir(self, f, rec):
        lba, size = struct.unpack_from("<I", rec, 2)[0], struct.unpack_from("<I", rec, 10)[0]
        f.seek(lba * SECTOR)
        data = f.read(size)
        out, o = {}, 0
        while o < len(data):
            n = data[o]
            if n == 0:                       # records do not cross sectors: skip to the next one
                o = (o // SECTOR + 1) * SECTOR
                continue
            r = data[o:o + n]
            name = r[33:33 + r[32]].decode("ascii", "replace")
            if name not in ("\0", "\1"):
                out[name.split(";")[0].upper()] = r
            o += n
        return out

    def read(self, path):
        parts = [p for p in path.strip("/").split("/") if p]
        if self.root is not None:
            cur = Path(self.root)
            for part in parts:
                hits = [c for c in cur.iterdir() if c.name.upper() == part.upper()] if cur.is_dir() else []
                if not hits:
                    raise DiscError("%s: not on the disc" % path)
                cur = hits[0]
            return cur.read_bytes()
        with open(self.iso, "rb") as f:
            rec = self._root_rec
            for k, part in enumerate(parts):
                entries = self._iso_dir(f, rec)
                rec = entries.get(part.upper())
                if rec is None:
                    raise DiscError("%s: not on the disc" % path)
                is_dir = rec[25] & 2
                if is_dir != (2 if k + 1 < len(parts) else 0):
                    raise DiscError("%s: wrong entry type at %s" % (path, part))
            lba, size = struct.unpack_from("<I", rec, 2)[0], struct.unpack_from("<I", rec, 10)[0]
            f.seek(lba * SECTOR)
            return f.read(size)

    def system_cnf(self):
        """(serial, VER) from SYSTEM.CNF, e.g. ('SLUS_203.26', '1.00')."""
        text = self.read("SYSTEM.CNF").decode("ascii", "replace")
        boot = re.search(r"BOOT2\s*=\s*cdrom0:\\?([A-Z0-9_.]+)", text)
        ver = re.search(r"VER\s*=\s*([0-9.]+)", text)
        if not boot:
            raise DiscError("SYSTEM.CNF has no BOOT2 line")
        return boot.group(1), ver.group(1) if ver else ""
