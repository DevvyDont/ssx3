#!/usr/bin/env python3
"""Track import round T0a: a development copy of SSX 3's mountain under a new name (notes/tracks/T0.md).

    python3 -I tools/tracks/t0_devcopy.py --iso ISO --name NAME --out MOUNT

Reads /DATA/WORLDS/BAM.BIG from the user's own SSX 3 (NTSC-U) image (read only) and writes MOUNT/DATA/WORLDS/NAME.BIG:
the same bytes, except that the big's directory names its members after NAME ("data/worlds/bam.sdb" becomes
"data/worlds/<name>.sdb", and so on; serial.txt keeps its name). cGame::loadTrack opens data/worlds/<bigfileName>.big
and cWorld_load reads the members data/worlds/<bigfileName>.sdb / .ssb, so a big under a new name needs its members
renamed too. The directory is rewritten in place: every member keeps its offset and its data (the directory must
still end before the first member's data). MOUNT is a file overlay mount (SSX3_MOUNTS, host/plat/overlay.h); the
selector is SSX3_DEV_TRACK=NAME (pc/tracks/devtrack.cpp).

The output is game data from the user's disc: it goes to a gitignored folder (builds/x/...) or scratch, never into
git, and it is never shared.
"""
import argparse
import re
import struct
import sys
from pathlib import Path

SECTOR = 2048
SOURCE = "/DATA/WORLDS/BAM.BIG"
OLD = "bam"


def iso_find(iso, want):
    """The (sector, size) of file WANT ("/DIR/NAME.EXT") in the ISO 9660 image ISO, or None."""
    def read(lsn, n):
        iso.seek(lsn * SECTOR)
        return iso.read(n)
    pvd = read(16, SECTOR)
    if pvd[1:6] != b"CD001":
        sys.exit("t0_devcopy: not an ISO 9660 image")
    lsn, size = struct.unpack_from("<I", pvd, 158)[0], struct.unpack_from("<I", pvd, 166)[0]
    parts = want.strip("/").split("/")
    for depth, part in enumerate(parts):
        buf, at, found = read(lsn, size), 0, None
        while at < size:
            n = buf[at]
            if n == 0:
                at = (at // SECTOR + 1) * SECTOR
                continue
            name = buf[at + 33:at + 33 + buf[at + 32]].decode("latin-1").split(";")[0].rstrip(".")
            if name.upper() == part.upper():
                found = struct.unpack_from("<I", buf, at + 2)[0], struct.unpack_from("<I", buf, at + 10)[0]
                break
            at += n
        if not found:
            return None
        lsn, size = found
    return lsn, size


def rename_directory(head, name):
    """The big directory HEAD (bytes up to the first member's data) with OLD members renamed to NAME."""
    if head[:4] != b"BIGF":
        sys.exit("t0_devcopy: not a BIGF big file")
    count, hsize = struct.unpack_from(">II", head, 8)
    at, entries = 16, []
    for _ in range(count):
        off, size = struct.unpack_from(">II", head, at)
        end = head.index(b"\0", at + 8)
        entries.append((off, size, head[at + 8:end].decode("latin-1")))
        at = end + 1
    tail = head[at:hsize]                       # BIG_debuginfo's trailer ("L231" ...), kept as is
    first = min(off for off, _, _ in entries)
    if any(head[hsize:first]):
        sys.exit("t0_devcopy: unexpected bytes between the directory and the first member")
    out = bytearray(head[:16])
    renamed = 0
    for off, size, member in entries:
        new = re.sub(rf"^(data/worlds/){OLD}(\.[a-z]+)$", rf"\g<1>{name.lower()}\g<2>", member)
        renamed += new != member
        out += struct.pack(">II", off, size) + new.encode("latin-1") + b"\0"
    out += tail
    if len(out) > first:
        sys.exit(f"t0_devcopy: the renamed directory ({len(out)} bytes) passes the first member's data ({first})")
    struct.pack_into(">I", out, 12, len(out))
    print(f"t0_devcopy: {renamed} of {count} members renamed to data/worlds/{name.lower()}.*")
    return bytes(out) + bytes(first - len(out))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--iso", type=Path, required=True, help="the user's SSX 3 (USA) image (read only)")
    ap.add_argument("--name", required=True, help="engine name: 1-15 of [A-Za-z0-9_], not BAM")
    ap.add_argument("--out", type=Path, required=True, help="the mount folder (gitignored or scratch)")
    a = ap.parse_args()
    if not re.fullmatch(r"[A-Za-z0-9_]{1,15}", a.name) or a.name.lower() == OLD:
        sys.exit("t0_devcopy: --name must be 1-15 of [A-Za-z0-9_] and not BAM")
    with open(a.iso, "rb") as iso:
        where = iso_find(iso, SOURCE)
        if not where:
            sys.exit(f"t0_devcopy: {SOURCE} not on the image")
        lsn, size = where
        iso.seek(lsn * SECTOR)
        head = iso.read(SECTOR)
        first = min(struct.unpack_from(">I", head, 16 + 0)[0], SECTOR)
        dst = a.out / "DATA" / "WORLDS" / f"{a.name.upper()}.BIG"
        dst.parent.mkdir(parents=True, exist_ok=True)
        with open(dst, "wb") as out:
            out.write(rename_directory(head[:first], a.name))
            iso.seek(lsn * SECTOR + first)
            left = size - first
            while left > 0:
                chunk = iso.read(min(left, 1 << 22))
                if not chunk:
                    sys.exit("t0_devcopy: the image ended early")
                out.write(chunk)
                left -= len(chunk)
    print(f"t0_devcopy: {dst} ({size:,} bytes, from {SOURCE} at sector {lsn})")


if __name__ == "__main__":
    main()
