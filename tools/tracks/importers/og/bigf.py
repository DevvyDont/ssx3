"""EA's BIGF archive as SSX (2000) stores each track (DATA/MODELS/<TRACK>.BIG): a reader and a writer.

Layout (notes/tracks/OG.md section 1): `BIGF`; a u32 size field; u32 BE member count; u32 BE header length; then per
member a u32 BE offset, a u32 BE size and a NUL-terminated name. Standard library only.
"""
import struct


class BigfError(ValueError):
    pass


def read(data):
    """Return (size field, header length, [(name, offset, size)])."""
    if data[:4] != b'BIGF':
        raise BigfError('not a BIGF archive (%r)' % data[:4])
    size_field, = struct.unpack_from('<I', data, 4)
    count, hlen = struct.unpack_from('>II', data, 8)
    p = 16
    out = []
    for _ in range(count):
        off, size = struct.unpack_from('>II', data, p)
        end = data.index(b'\0', p + 8)
        out.append((data[p + 8:end].decode('ascii'), off, size))
        p = end + 1
    return size_field, hlen, out


def members(data):
    """{name: bytes} in table order."""
    return {n: data[o:o + s] for n, o, s in read(data)[2]}
