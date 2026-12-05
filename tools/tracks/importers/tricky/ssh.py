"""SSX Tricky's texture files: EA SHPS shape files, creator "G278" (gari.ssh, gari_L.ssh, gari_sky.ssh).

File (little-endian): "SHPS", u32 file length, u32 shape count, 4-char creator; count x (4-char name, u32 offset);
then the pad string "Buy ERTS" and zeros. Every shape is a chain of blocks, each with a 16-byte header
(u8 type, u24 offset of the next block or 0, u16 width, u16 height, u16 centre x, u16 centre y, u32 flags):

  type 2  PAL8 image, width x height bytes, row-major (flags 0: not swizzled, no mips on Garibaldi)
  type 5  RGB32 image, width x height x 4 bytes (R, G, B, A), row-major
  type 0x21  the 32-bit palette, width entries (256), in index order (not SSX 3's GS CLUT order: TRICKY.md)
  type 0x70  the long name: a NUL-terminated string in a 16-byte block (empty on Garibaldi)

After the table and after each shape but the last come "Buy ERTS" and zeros up to the next position p with
(p + 16) % 0x80 == 0, so every image's pixels start 0x80-aligned; the file ends where the last shape's chain ends.
PS2 alpha 0x80 means opaque; rgba() scales it to 0..255.
write() rebuilds a file from read()'s result; it must equal the source byte for byte (the round trip).
"""
import struct
import zlib

PAD = b"Buy ERTS"
IMAGE_BPP = {1: 4, 2: 8, 5: 32}


class SshError(ValueError):
    pass


def read(data):
    tag, length, count, creator = struct.unpack_from("<4sII4s", data, 0)
    if tag != b"SHPS":
        raise SshError("not a SHPS file")
    if length != len(data):
        raise SshError("length field %d, file %d" % (length, len(data)))
    table = [(data[16 + 8 * i:20 + 8 * i].decode("ascii"), struct.unpack_from("<I", data, 20 + 8 * i)[0])
             for i in range(count)]
    shapes = []
    for name, off in table:
        shape = {"name": name, "blocks": []}
        pos = off
        while True:
            w0, w, h, cx, cy, flags = struct.unpack_from("<IHHHHI", data, pos)
            btype, nxt = w0 & 0xFF, w0 >> 8
            blk = {"type": btype, "w": w, "h": h, "cx": cx, "cy": cy, "flags": flags}
            if btype in IMAGE_BPP:
                if flags & 0xF0002000:
                    raise SshError("%s: flags 0x%x (mips or swizzle) not handled" % (name, flags))
                size = w * h * IMAGE_BPP[btype] // 8
                blk["data"] = data[pos + 16:pos + 16 + size]
                end = pos + 16 + size
            elif btype == 0x21:
                blk["data"] = data[pos + 16:pos + 16 + 4 * w * h]
                end = pos + 16 + 4 * w * h
            elif btype == 0x70:
                raw = data[pos + 4:pos + 16]
                blk = {"type": btype, "text": raw.split(b"\0")[0].decode("latin-1")}
                end = pos + 16
            else:
                raise SshError("%s: block type 0x%x not handled" % (name, btype))
            if nxt and pos + nxt != end:
                raise SshError("%s: block 0x%x is followed by a gap" % (name, btype))
            shape["blocks"].append(blk)
            if not nxt:
                break
            pos += nxt
        shapes.append(shape)
    return {"creator": creator.decode("ascii"), "shapes": shapes}


def _pad_to_shape(out):
    """The gap before a shape: none when the shape's 16-byte header would already end on a 0x80 boundary (Aloha's
    light pages, Elysium's and the Trick Tutorial's textures, round T6A), else PAD and zeros up to it."""
    if (len(out) + 16) % 0x80:
        out += PAD
        while (len(out) + 16) % 0x80:
            out.append(0)


def write(ssh):
    shapes = ssh["shapes"]
    out = bytearray(16 + 8 * len(shapes))
    _pad_to_shape(out)
    offsets = []
    for shape in shapes:
        offsets.append(len(out))
        blocks = shape["blocks"]
        for k, blk in enumerate(blocks):
            if blk["type"] == 0x70:
                body = blk["text"].encode("latin-1")
                if len(body) > 11:
                    raise SshError("long name too long for the 16-byte block")
                payload = body + b"\0" * (12 - len(body))
                hdr = b""
            else:
                payload = blk["data"]
                hdr = struct.pack("<HHHHI", blk["w"], blk["h"], blk["cx"], blk["cy"], blk["flags"])
            size = 4 + len(hdr) + len(payload)
            nxt = size if k + 1 < len(blocks) else 0
            out += struct.pack("<I", blk["type"] | nxt << 8) + hdr + payload
        if shape is not shapes[-1]:
            _pad_to_shape(out)
    struct.pack_into("<4sII4s", out, 0, b"SHPS", len(out), len(shapes), ssh["creator"].encode("ascii"))
    for i, (shape, off) in enumerate(zip(shapes, offsets)):
        struct.pack_into("<4sI", out, 16 + 8 * i, shape["name"].encode("ascii"), off)
    return bytes(out)


def image(shape):
    return next(b for b in shape["blocks"] if b["type"] in IMAGE_BPP)


def palette(shape):
    """The palette in index order as [(r, g, b, a)] with PS2 alpha (0x80 = opaque), or None."""
    blk = next((b for b in shape["blocks"] if b["type"] == 0x21), None)
    if blk is None:
        return None
    raw = blk["data"]
    n = len(raw) // 4
    phys = [tuple(raw[4 * i:4 * i + 4]) for i in range(n)]
    return phys


def _a255(a):
    return 255 if a >= 0x80 else (a * 255 + 64) // 128


def rgba(shape, ps2_alpha=True):
    """(width, height, bytes RGBA8 row-major); ps2_alpha scales alpha 0..0x80 to 0..255 (False: raw bytes)."""
    img = image(shape)
    w, h = img["w"], img["h"]
    if img["type"] == 5:
        raw = img["data"]
        out = bytearray(raw)
        for i in range(3, len(out) if ps2_alpha else 0, 4):
            out[i] = _a255(out[i])
        return w, h, bytes(out)
    pal = palette(shape)
    lut = [bytes((r, g, b, _a255(a) if ps2_alpha else a)) for r, g, b, a in pal] + [b"\0\0\0\0"] * (256 - len(pal))
    return w, h, b"".join(lut[p] for p in img["data"])


def png(w, h, rgba_bytes):
    """A minimal RGBA PNG (for checking by eye; output goes to scratch only)."""
    rows = b"".join(b"\0" + rgba_bytes[y * w * 4:(y + 1) * w * 4] for y in range(h))

    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def roundtrip(data):
    """True when write(read(data)) reproduces data exactly."""
    return write(read(data)) == data
