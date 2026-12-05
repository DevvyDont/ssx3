"""SSX Tricky's world archive: EA's `C0FB` small BIG variant (DATA/MODELS/<CODE>.BIG).

Layout (all big-endian), checked on GARI.BIG:
  +0  u16 0xC0FB
  +2  u16 header length, counted from +4 (so the table ends at 4 + length)
  +4  u16 member count
  +6  count x { u24 offset, u24 size, NUL-terminated name }
Members start at offsets aligned to 0x80, in table order, zero padded; the header is zero padded to the first one.
"""

ALIGN = 0x80


class CofbError(ValueError):
    pass


def read(data):
    """[(name, offset, size)] in table order."""
    if data[:2] != b"\xc0\xfb":
        raise CofbError("not a COFB archive (%s)" % data[:2].hex())
    hlen = int.from_bytes(data[2:4], "big")
    count = int.from_bytes(data[4:6], "big")
    pos = 6
    out = []
    for _ in range(count):
        off = int.from_bytes(data[pos:pos + 3], "big")
        size = int.from_bytes(data[pos + 3:pos + 6], "big")
        end = data.index(b"\0", pos + 6)
        name = data[pos + 6:end].decode("ascii")
        pos = end + 1
        if off + size > len(data):
            raise CofbError("member %s runs past the archive end" % name)
        out.append((name, off, size))
    if pos != 4 + hlen:
        raise CofbError("table ends at 0x%x, header says 0x%x" % (pos, 4 + hlen))
    return out


def members(data):
    """{name: bytes} (still compressed as stored)."""
    return {name: data[off:off + size] for name, off, size in read(data)}


def write(entries):
    """Rebuild an archive from [(name, bytes)] in order (the layout read() describes)."""
    table = bytearray()
    for name, _ in entries:
        table += b"\0" * 6 + name.encode("ascii") + b"\0"
    head = 6 + len(table)
    pos = (head + ALIGN - 1) // ALIGN * ALIGN
    out = bytearray(b"\xc0\xfb" + (head - 4).to_bytes(2, "big") + len(entries).to_bytes(2, "big"))
    body = bytearray()
    tpos = 0
    for i, (name, blob) in enumerate(entries):
        table[tpos:tpos + 3] = pos.to_bytes(3, "big")
        table[tpos + 3:tpos + 6] = len(blob).to_bytes(3, "big")
        tpos += 7 + len(name)
        body += blob
        pos += len(blob)
        if i + 1 < len(entries):
            pad = (-pos) % ALIGN
            body += b"\0" * pad
            pos += pad
    out += table
    out += b"\0" * ((-len(out)) % ALIGN)
    return bytes(out + body)
