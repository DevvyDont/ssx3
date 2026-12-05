"""EA RefPack (the `10FB` LZ77 variant): a decoder and a literal-only encoder.

Header: byte 0 flags (0x10 base; 0x80 = 4-byte size fields; 0x01 = a compressed-size field follows), byte 1 0xFB,
then the optional compressed size and the decompressed size, big-endian. Commands (b0 = first byte):

  b0 < 0x80   2 bytes  literal b0 & 3, copy ((b0 >> 2) & 7) + 3 from distance ((b0 & 0x60) << 3) + b1 + 1
  b0 < 0xC0   3 bytes  literal b1 >> 6, copy (b0 & 0x3F) + 4 from distance ((b1 & 0x3F) << 8) + b2 + 1
  b0 < 0xE0   4 bytes  literal b0 & 3, copy ((b0 & 0x0C) << 6) + b3 + 5 from ((b0 & 0x10) << 12) + (b1 << 8) + b2 + 1
  b0 < 0xFC   1 byte   literal ((b0 & 0x1F) << 2) + 4, no copy
  b0 >= 0xFC  1 byte   literal b0 & 3, end of stream

Literals follow the command bytes. Standard library only.
"""

MAGIC = 0xFB


class RefPackError(ValueError):
    pass


def is_refpack(data):
    return len(data) >= 5 and data[1] == MAGIC and (data[0] & 0x3E) == 0x10


def header(data):
    """(decompressed size, offset of the first command)."""
    if not is_refpack(data):
        raise RefPackError("not a RefPack stream (%s)" % data[:2].hex())
    flags = data[0]
    width = 4 if flags & 0x80 else 3
    pos = 2
    if flags & 0x01:
        pos += width
    size = int.from_bytes(data[pos:pos + width], "big")
    return size, pos + width


def decode(data):
    """Decompress one RefPack stream. Raises RefPackError on any inconsistency."""
    size, pos = header(data)
    out = bytearray()
    n = len(data)
    while True:
        if pos >= n:
            raise RefPackError("stream ends without a stop command at %d" % pos)
        b0 = data[pos]
        if b0 < 0x80:
            b1 = data[pos + 1]
            lit, cnt, dist = b0 & 3, ((b0 >> 2) & 7) + 3, ((b0 & 0x60) << 3) + b1 + 1
            pos += 2
        elif b0 < 0xC0:
            b1, b2 = data[pos + 1], data[pos + 2]
            lit, cnt, dist = b1 >> 6, (b0 & 0x3F) + 4, ((b1 & 0x3F) << 8) + b2 + 1
            pos += 3
        elif b0 < 0xE0:
            b1, b2, b3 = data[pos + 1], data[pos + 2], data[pos + 3]
            lit = b0 & 3
            cnt = ((b0 & 0x0C) << 6) + b3 + 5
            dist = ((b0 & 0x10) << 12) + (b1 << 8) + b2 + 1
            pos += 4
        elif b0 < 0xFC:
            lit, cnt, dist = ((b0 & 0x1F) << 2) + 4, 0, 0
            pos += 1
        else:
            lit = b0 & 3
            out += data[pos + 1:pos + 1 + lit]
            pos += 1 + lit
            break
        out += data[pos:pos + lit]
        pos += lit
        if cnt:
            start = len(out) - dist
            if start < 0:
                raise RefPackError("copy distance %d before the start at output %d" % (dist, len(out)))
            if dist >= cnt:
                out += out[start:start + cnt]
            else:
                for i in range(cnt):
                    out.append(out[start + i])
    if len(out) != size:
        raise RefPackError("decoded %d bytes, header says %d" % (len(out), size))
    return bytes(out), pos


def unpack(data):
    """Decompress a member that is a whole RefPack stream; returns the bytes."""
    return decode(data)[0]


def encode_literal(raw):
    """A deterministic literal-only RefPack stream (flags 0x10, 3-byte size; 0x90 with 4 bytes above 16 MB)."""
    n = len(raw)
    if n < 1 << 24:
        out = bytearray(b"\x10\xfb") + n.to_bytes(3, "big")
    else:
        out = bytearray(b"\x90\xfb") + n.to_bytes(4, "big")
    pos = 0
    while n - pos >= 4:
        run = min(112, (n - pos) & ~3)
        out.append(0xE0 | ((run - 4) >> 2))
        out += raw[pos:pos + run]
        pos += run
    out.append(0xFC | (n - pos))
    out += raw[pos:]
    return bytes(out)
