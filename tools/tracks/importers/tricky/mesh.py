"""SSX Tricky's model packets in a PBD's mesh data (notes/tracks/TRICKY.md section 9.2). Standard library only.

A packet is a DMA chain for VU1: per batch a CNT (the GIF tag, (strips, 0, n, 0) and the strip lengths as V2-8 (3 x
length, 0)), a REF to a shared quadword (STMOD 1 and the start of a STROW that the next tag's upper half finishes), a
CNT with three masked UNPACKs written every third quadword (CL 3, WL 1): the texture coordinates (V2-16, 4.12), the
normals (V3-16, 1.15) and the positions (V3-16, int16 / 32768 x the model's scale), then a REF to one of two shared
tail quadwords (a 0xDEADBEEF placeholder the game patches with an MSCAL); a RET ends the chain. The three shared
quadwords sit at the end of the packet.
"""
import struct

VN_VL_SIZE = {0x0: 4, 0x1: 2, 0x2: 1, 0x4: 8, 0x5: 4, 0x6: 2, 0x8: 12, 0x9: 6, 0xA: 3, 0xC: 16, 0xD: 8, 0xE: 4,
              0xF: 2}
GIF_HI = 0x302E4000         # PRE, PRIM 0x5C (triangle strip, Gouraud, textured, alpha blend), NREG 3
GIF_REGS = 0x412            # ST, RGBAQ, XYZF2
# after the RET: a leftover quadword, then the three shared quadwords (STMOD 1 + STROW's start; two MSCAL placeholders)
AFTER_RET = struct.pack("<4I", 0, 0, 0, 0x01000101)
SHARED = (struct.pack("<4I", 0x05000001, 0x30000000, 0, 0), struct.pack("<4I", 0, 0, 0, 0xDEADBEEF),
          struct.pack("<4I", 0, 0, 0, 0xDEADBEEF))


class MeshError(ValueError):
    pass


def _stream(data, base, off, length):
    """The chain's VIF stream in DMA order: ([(tag offset, id, qwc, addr)], [(file offset, bytes)])."""
    tags, segs, o, end = [], [], base + off, base + off + length
    while True:
        if o + 16 > end:
            raise MeshError("packet at 0x%x: no RET" % off)
        t0, addr = struct.unpack_from("<II", data, o)
        qwc, tid = t0 & 0xFFFF, (t0 >> 28) & 7
        tags.append((o - base - off, t0, addr))
        segs.append((o + 8, data[o + 8:o + 16]))
        if tid == 1:                                    # CNT: the payload follows
            segs.append((o + 16, data[o + 16:o + 16 + 16 * qwc]))
            o += 16 + 16 * qwc
        elif tid == 3:                                  # REF: the payload is elsewhere in the packet
            if not addr + 16 * qwc <= length:              # REF addresses count from the packet's start
                raise MeshError("packet at 0x%x: REF outside the packet" % off)
            segs.append((base + off + addr, data[base + off + addr:base + off + addr + 16 * qwc]))
            o += 16
        elif tid == 6:                                  # RET
            return tags, segs, o + 16 - base - off
        else:
            raise MeshError("packet at 0x%x: DMA tag id %d" % (off, tid))


def _tokens(segs):
    """VIF commands over the concatenated stream: [(cmd word, [(file offset, length)] of its data)]."""
    flat = b"".join(s for _, s in segs)
    where = []
    for at, s in segs:
        where += [(at + i) for i in range(0, len(s), 4)]

    def span(p, n):                                     # file offsets of n bytes at stream position p (word steps)
        return [(where[(p + i) // 4], min(4, n - i)) for i in range(0, n, 4)]
    out, p = [], 0
    while p < len(flat):
        w = struct.unpack_from("<I", flat, p)[0]
        cmd, num = (w >> 24) & 0x7F, (w >> 16) & 0xFF
        p += 4
        if cmd >= 0x60:
            vt = cmd & 0xF
            if vt not in VN_VL_SIZE:
                raise MeshError("UNPACK format 0x%x" % vt)
            n = (VN_VL_SIZE[vt] * (num or 256) + 3) & ~3
        else:
            n = {0x20: 4, 0x30: 16, 0x31: 16}.get(cmd, 0)
            if cmd not in (0x00, 0x01, 0x05, 0x20, 0x30, 0x31, 0x14, 0x5E):
                raise MeshError("VIF command 0x%02x" % cmd)
        out.append((w, flat[p:p + n], span(p, n) if n else []))
        p += n
    return out


def decode(data, base, rec):
    """One mesh record's packet -> {"batches": [{"strips", "uv", "normal", "pos"}], ...} (raw ints)."""
    tags, segs, chain_len = _stream(data, base, rec["offset"], rec["length"])
    toks = _tokens(segs)
    batches, cur = [], None
    for w, payload, _ in toks:
        cmd = (w >> 24) & 0x7F
        if cmd < 0x60:
            continue
        vt, num, addr = cmd & 0xF, (w >> 16) & 0xFF or 256, w & 0x3FF
        if vt == 0xC:                                   # V4-32: the GIF tag and the batch header
            g0, g1, g2, g3, ns, z0, n, z1 = struct.unpack("<8I", payload)
            if (g0 & 0x7FFF, g0 >> 15, g1, g2, g3, z0, z1) != (n, 1, GIF_HI, GIF_REGS, 0, 0, 0):
                raise MeshError("packet 0x%x: unexpected GIF tag or header" % rec["offset"])
            cur = {"addr": addr, "n": n, "strips": None, "uv": None, "normal": None, "pos": None}
            batches.append(cur)
        elif vt == 0x6:                                 # V2-8: the strip lengths (3 x length, 0)
            raw = struct.unpack_from("<%dB" % (2 * num), payload)
            if any(raw[1::2]) or any(x % 3 for x in raw[0::2]):
                raise MeshError("packet 0x%x: strip table" % rec["offset"])
            cur["strips"] = [x // 3 for x in raw[0::2]]
        elif vt == 0x5:
            cur["uv"] = [struct.unpack_from("<2h", payload, 4 * i) for i in range(num)]
        elif vt == 0x9:
            key = "normal" if cur["normal"] is None else "pos"
            cur[key] = [struct.unpack_from("<3h", payload, 6 * i) for i in range(num)]
        else:
            raise MeshError("packet 0x%x: UNPACK 0x%x" % (rec["offset"], vt))
    for b in batches:
        if None in (b["strips"], b["uv"], b["normal"], b["pos"]) or sum(b["strips"]) != b["n"] or \
                not len(b["uv"]) == len(b["normal"]) == len(b["pos"]) == b["n"]:
            raise MeshError("packet 0x%x: incomplete batch" % rec["offset"])
    return {"batches": batches, "tags": tags, "tokens": toks, "chain": chain_len}


def encode(dec, rec, data, base):
    """Rebuild the packet's bytes from the decoded values (the round trip): the DMA tags, the VIF words and every
    UNPACK's data re-packed from the decoded ints; bytes nothing writes must be zero in the source."""
    buf = bytearray(rec["length"])
    off = rec["offset"]
    if list(rec["shared"]) != [rec["length"] - 48, rec["length"] - 32, rec["length"] - 16] or \
            dec["chain"] != rec["length"] - 64:
        raise MeshError("packet 0x%x: layout" % off)
    buf[dec["chain"]:] = AFTER_RET + b"".join(SHARED)
    for at, t0, addr in dec["tags"]:
        struct.pack_into("<II", buf, at, t0, addr)
    it = iter(dec["batches"])
    cur, seen_n = None, 0
    for w, payload, span in dec["tokens"]:
        cmd = (w >> 24) & 0x7F
        if cmd >= 0x60:
            vt = cmd & 0xF
            if vt == 0xC:
                cur, seen_n = next(it), 0
                payload = struct.pack("<8I", 0x8000 | cur["n"], GIF_HI, GIF_REGS, 0, len(cur["strips"]), 0,
                                      cur["n"], 0)
            elif vt == 0x6:
                payload = b"".join(struct.pack("<BB", 3 * x, 0) for x in cur["strips"])
            elif vt == 0x5:
                payload = b"".join(struct.pack("<2h", *v) for v in cur["uv"])
            elif vt == 0x9:
                payload = b"".join(struct.pack("<3h", *v) for v in (cur["normal"] if not seen_n else cur["pos"]))
                seen_n += 1
            payload += bytes(-len(payload) % 4)
        # the command word sits just before its data in the stream; recover its file offset from the data's span
        # (or, with no data, leave it: the words are re-read below through the token list's own order)
        for (fo, n), i in zip(span, range(0, len(payload), 4)):
            buf[fo - base - off:fo - base - off + n] = payload[i:i + n]
    # command words: walk the same segments again in order and lay the words where the tokens put them
    _lay_words(buf, data, base, off, dec)
    return bytes(buf)


def _lay_words(buf, data, base, off, dec):
    tags, segs, _ = _stream(data, base, off, len(buf))
    flat_at = []
    for at, s in segs:
        flat_at += [(at + i) for i in range(0, len(s), 4)]
    p = 0
    for w, payload, _ in dec["tokens"]:
        fo = flat_at[p // 4] - base - off
        struct.pack_into("<I", buf, fo, w)
        p += 4 + len(payload)


def vertices(dec, scale):
    """[(batch strips, [(pos cm xyz, uv, normal)])] in strip order: pos = int16 / 32768 x scale; uv / 4096;
    normal / 32768."""
    out = []
    for b in dec["batches"]:
        vs = [(tuple(p[a] / 32768.0 * scale[a] for a in range(3)), (uv[0] / 4096.0, uv[1] / 4096.0),
               tuple(c / 32768.0 for c in nm)) for p, uv, nm in zip(b["pos"], b["uv"], b["normal"])]
        out.append((b["strips"], vs))
    return out
