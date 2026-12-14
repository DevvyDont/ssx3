#!/usr/bin/env python3
"""The version resource and the application manifest of a PE file's own resource section (round L1a; launcher/build.sh
check), read from the section itself: a single-file .NET exe also carries other files' version strings in its bundle,
which a plain string search would find first.

    python3 -I launcher/tools/peinfo.py EXE      prints "Key: value" lines of the version's StringFileInfo, the
                                                 fixed file version, the icons' sizes and the manifest's text
Only the standard library.
"""
import struct
import sys

RT_ICON, RT_GROUP_ICON, RT_VERSION, RT_MANIFEST = 3, 14, 16, 24


def main(path):
    data = open(path, "rb").read()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        sys.exit("peinfo: not a PE file")
    nsec, = struct.unpack_from("<H", data, pe + 6)
    optsz, = struct.unpack_from("<H", data, pe + 20)
    opt = pe + 24
    magic, = struct.unpack_from("<H", data, opt)
    dirs = opt + (112 if magic == 0x20B else 96)
    rsrc_rva, _ = struct.unpack_from("<II", data, dirs + 2 * 8)
    secs = []
    for i in range(nsec):
        s = opt + optsz + 40 * i
        vsize, va, rawsz, raw = struct.unpack_from("<IIII", data, s + 8)
        secs.append((va, max(vsize, rawsz), raw))

    def off(rva):
        for va, size, raw in secs:
            if va <= rva < va + size:
                return raw + rva - va
        sys.exit("peinfo: an RVA outside the sections")

    base = off(rsrc_rva)

    def entries(d):
        named, ids = struct.unpack_from("<HH", data, base + d + 12)
        for i in range(named + ids):
            name, target = struct.unpack_from("<II", data, base + d + 16 + 8 * i)
            yield name, target

    def leaves(type_id):
        for name, target in entries(0):
            if name != type_id or not target & 0x80000000:
                continue
            for _, t2 in entries(target & 0x7FFFFFFF):
                for _, t3 in entries(t2 & 0x7FFFFFFF):
                    rva, size = struct.unpack_from("<II", data, base + t3)
                    yield data[off(rva):off(rva) + size]

    def wstr(b, at):
        end = at
        while b[end:end + 2] != b"\0\0":
            end += 2
        return b[at:end].decode("utf-16-le"), end + 2

    def align(x):
        return (x + 3) & ~3

    for blob in leaves(RT_VERSION):
        # VS_VERSIONINFO: the fixed file info, then StringFileInfo / StringTable / String children
        _, vlen, _ = struct.unpack_from("<HHH", blob, 0)
        _, at = wstr(blob, 6)
        at = align(at)
        ms, ls = struct.unpack_from("<II", blob, at + 8)
        print(f"FixedFileVersion: {ms >> 16}.{ms & 0xFFFF}.{ls >> 16}.{ls & 0xFFFF}")
        at = align(at + vlen)
        while at < len(blob):
            clen, _, _ = struct.unpack_from("<HHH", blob, at)
            key, p = wstr(blob, at + 6)
            if key == "StringFileInfo":
                t = align(p)
                tlen, = struct.unpack_from("<H", blob, t)
                _, q = wstr(blob, t + 6)
                q = align(q)
                while q < t + tlen:
                    slen, svlen, _ = struct.unpack_from("<HHH", blob, q)
                    k, v = wstr(blob, q + 6)
                    val, _ = wstr(blob, align(v)) if svlen else ("", 0)
                    print(f"{k}: {val}")
                    q = align(q + slen)
            at = align(at + clen)
    sizes = []
    for blob in leaves(RT_GROUP_ICON):
        n, = struct.unpack_from("<H", blob, 4)
        for i in range(n):
            w, = struct.unpack_from("<B", blob, 6 + 14 * i)
            sizes.append(w or 256)
    print("Icons: " + " ".join(str(s) for s in sorted(sizes)))
    for blob in leaves(RT_MANIFEST):
        print("Manifest: " + " ".join(blob.decode("utf-8", "replace").split()))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
