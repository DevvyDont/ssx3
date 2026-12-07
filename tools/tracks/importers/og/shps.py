"""SSX (2000)'s texture files: SHPS with the creator `GIMX` (notes/tracks/OG.md section 3).

The blocks are Tricky's (importers/tricky/ssh.py reads them: PAL8 / RGB32 images, 0x21 palettes, linear texels, no
mips); OG differs only in the layout around them, which `write` reproduces byte for byte:
- an odd-length table (16 + 8n bytes, n odd) is followed by `Buy ERTS`, so shapes start 16-aligned;
- shapes follow one another with no padding, and the file ends where the last chain ends;
- shape names are not unique (`obj `, `plr `, ...), so shapes are addressed by their index.
Standard library only.
"""
import struct

PAD = b'Buy ERTS'


class ShpsError(ValueError):
    pass


def write(ssh):
    """The SHPS bytes of `ssh` (the dict importers/tricky/ssh.read returns) in OG's layout."""
    shapes = ssh['shapes']
    out = bytearray(16 + 8 * len(shapes))
    if len(out) % 16:                      # 16 + 8n bytes: the gap is 0 or 8
        out += PAD
    offsets = []
    for shape in shapes:
        offsets.append(len(out))
        blocks = shape['blocks']
        for k, blk in enumerate(blocks):
            if blk['type'] == 0x70:
                raise ShpsError('OG files carry no long-name block')
            hdr = struct.pack('<HHHHI', blk['w'], blk['h'], blk['cx'], blk['cy'], blk['flags'])
            size = 4 + len(hdr) + len(blk['data'])
            nxt = size if k + 1 < len(blocks) else 0
            out += struct.pack('<I', blk['type'] | nxt << 8) + hdr + blk['data']
    struct.pack_into('<4sII4s', out, 0, b'SHPS', len(out), len(shapes), ssh['creator'].encode('ascii'))
    for i, (shape, off) in enumerate(zip(shapes, offsets)):
        struct.pack_into('<4sI', out, 16 + 8 * i, shape['name'].encode('ascii'), off)
    return bytes(out)
