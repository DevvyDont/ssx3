"""The compiled world's sound members (round R2C; docs/tracks/COMPILER.md 19): data/worlds/<world>.snd and .bnk.

- `.bnk`: the IR's sounds.bin as it is: an EA BNKl version 5 bank, the format SSX 3's SND library reads
  (SNDbankadd, include/ealib/sballoc.h). pc/tracks/sounds.cpp attaches it to bank slot 8 (SSX 3's first track bank
  slot) while the world is played. It is not a type-20 world resource: one resource must fit a 128 KB pool block
  (FORMAT.md 8), and a Tricky course's sounds are 100-350 KB.
- `.snd` (little-endian): "PCTS", u32 version 1, u32 the hit count; f32 the world sounds' 3D radius (m), u32 their
  play-history frames, f32 the hit sounds' camera range (m), u32 their history frames; s32 speeds[4] (cm/s) and s32
  volumes[4] (0-127) of the hit volume curve; then per hit u32 the compiled instance handle (section | RID << 8),
  u32 the bank patch, sorted by handle. Every handle of an IR instance (its drawn instance and its collision carrier)
  is listed: the rider's object test names the one that carries the record.
- Version 2 (round R2D; COMPILER.md 20) adds, after the version-1 header: u32 the emitter count, f32 a stopping
  emitter's fade (s), f32 the gain -> volume scale, u32 the ambient slots; after the hits, per emitter (TRICKY.md
  22.8): u32 the drawn instance's handle, u8 the type (0 a sphere, 1 an ellipsoid), u8 the bank (0 the course bank,
  1 the crowd bank, 2 a swap bank), u8 the swap bank's index, u8 the falloff class (0-5), u32 the patch, u32 Tricky's
  sound id (0x22dc38 compares it), f32[3] the offset (cm), f32[3] the radii (cm), f32[3] the ellipsoid's axis.
- Version 3 (round T7H; COMPILER.md 42), written only for a sounds chunk with `box_hits` or a world `vanish` (SSX
  2000's: IR 1.36; other worlds keep version 2 byte for byte): the version-2 header, then u32 the box-hit count and
  f32 the world sounds' second distance (SSX 3's mVanish, m; 0: as version 2, both = the radius); after the emitters,
  per box hit (OG.md 19): f32[3] the position it plays at (cm), f32[3] the trigger box's centre, f32[9] its three
  half-axis vectors (a point is inside when |d . a| <= a . a for each), u32 the patch, u32 1 when it plays once, u32
  the frames a Debounce holds it back after it plays (0: every hit, the play history alone).
- Version 4 (round MX2; COMPILER.md 53), written only for a sounds chunk with `force_hits` (Tricky's boost volumes'
  hit sounds: IR 1.47; other worlds keep version 2 or 3 byte for byte): version 3's layout, then after the box hits
  u32 the force-hit count and per force hit u32 the force's index in the behaviour member (its place among the IR's
  force behaviours, the order the member lists them in), u32 the patch, sorted by index.
- Round PF1 (COMPILER.md 63; IR 1.55), any version from 2: an emitter whose handle is 0xFFFFFFFF has no instance (an
  object the IR leaves out: sounds.json's `at`); its offset is its world position (cm), the object's position plus the
  emitter's offset, and it is in every mode's world. The layouts are unchanged.
- `.cbk`: the crowd bank (sounds_banks.bin's crowd entry: a BNKl version 5 subset, Tricky's numbering kept).
- `.swp` (little-endian): "PCSW", u32 version 1, u32 the bank count, then per bank u32 the offset from the member's
  start, u32 the size, char[32] the name; then the banks (whole one-patch BNKl version 5 banks).
"""
import struct

SND_VERSION = 2
SND_VERSION_BOX = 3             # with SSX 2000's box hits (IR 1.36)
SND_VERSION_FORCE = 4           # with Tricky's boost volumes' hit sounds (IR 1.47)
BANK_CODE = {"course": 0, "crowd": 1, "swap": 2}
NO_HANDLE = 0xFFFFFFFF          # an emitter placed in the world (round PF1: an object the IR leaves out)


def members(ir, low, handles_of):
    """[(member name, bytes)] for IR @p ir's sounds, or []. @p handles_of: IR instance index -> compiled handles."""
    so = ir.sounds
    if so is None or not ir.sound_bank:
        return []
    ids = {e["id"]: k for k, e in enumerate(ir.provenance.get("instances", []))}
    hits = {}
    for h in so.get("hits", []):
        for hd in (handles_of or {}).get(ids.get(h["instance"]), []):
            hits[hd] = h["patch"]
    f = lambda x: struct.unpack("<f", struct.pack("<I", int(x, 16)))[0]
    w, t = so["world"], so["hit"]
    ems = []
    for e in so.get("emitters", []):
        if "at" in e:           # round PF1: no instance: the object's position plus the offset, in f32 as Tricky adds
            hs = [NO_HANDLE]
            off = [struct.unpack("<f", struct.pack("<f", f(a) + f(o)))[0] for a, o in zip(e["at"], e["offset"])]
        else:
            hs = (handles_of or {}).get(ids.get(e["instance"]), [])
            off = [f(x) for x in e["offset"]]
        if not hs:
            continue            # an instance this mode's world leaves out
        s = e["sound"]
        ems.append(struct.pack("<I4BII9f", hs[0], e["type"], BANK_CODE[s["bank"]], s.get("swap", 0), e["class"],
                               s["patch"], s["id"], *off, *[f(x) for x in e["radii"] + e["axis"]]))
    amb = so.get("ambient", {"slots": 40, "fade": "3e800000", "scale": "42fe0000"})
    boxes = so.get("box_hits", [])
    order = [b["instance"] for b in (ir.behaviours or {}).get("behaviours", []) if b["kind"] == "force"]
    fhits = sorted((order.index(h["instance"]), h["patch"]) for h in so.get("force_hits", []) if h["instance"] in order)
    v3 = bool(boxes) or "vanish" in w or bool(fhits)
    ver = SND_VERSION_FORCE if fhits else SND_VERSION_BOX if v3 else SND_VERSION
    out = b"PCTS" + struct.pack("<II", ver, len(hits))
    out += struct.pack("<fIfI", f(w["radius"]), w["history"], f(t["camera_range"]), t["history"])
    out += struct.pack("<4i4i", *(t["speeds"] + t["volumes"]))
    out += struct.pack("<IffI", len(ems), f(amb["fade"]), f(amb["scale"]), amb["slots"])
    if v3:
        out += struct.pack("<If", len(boxes), f(w.get("vanish", "00000000")))
    out += b"".join(struct.pack("<II", hd, p) for hd, p in sorted(hits.items()))
    out += b"".join(ems)
    for b in boxes:
        out += struct.pack("<15f3I", *[f(x) for x in b["pos"] + b["centre"] + [y for a in b["axes"] for y in a]],
                           b["patch"], 1 if b["once"] else 0, b["frames"])
    if fhits:
        out += struct.pack("<I", len(fhits)) + b"".join(struct.pack("<II", k, p) for k, p in fhits)
    res = [("data/worlds/%s.snd" % low, out), ("data/worlds/%s.bnk" % low, bytes(ir.sound_bank))]
    extra = bytes(ir.sound_banks or b"")
    banks = so.get("banks", [])
    crowd = [b for b in banks if b["role"] == "crowd"]
    if crowd:
        res.append(("data/worlds/%s.cbk" % low, extra[crowd[0]["offset"]:crowd[0]["offset"] + crowd[0]["size"]]))
    swaps = [b for b in banks if b["role"] == "swap"]
    if swaps:
        head = b"PCSW" + struct.pack("<II", 1, len(swaps))
        at, body = len(head) + 40 * len(swaps), b""
        for b in swaps:
            head += struct.pack("<II32s", at + len(body), b["size"], b["name"].encode("ascii")[:31])
            body += extra[b["offset"]:b["offset"] + b["size"]] + bytes(-b["size"] % 16)
        res.append(("data/worlds/%s.swp" % low, head + body))
    return res


CRW_VERSION = 1


def crowd_member(ir, low, handles_of):
    """data/worlds/<world>.crw for IR @p ir's crowds chunk (IR.md 23), or None (round R2D; COMPILER.md 20).
    Little-endian: "PCTC", u32 version 1, u32 the instance count, u32 the update period (frames), f32 the
    excitement range (cm), u32 the reaction offset, u32 the excitement mask, s32 pause[7], s16 the 16 crowd images'
    texture ids (the compiled image index: cPS2ChunkResolve's bindId), u8 frames[4][16]; then per instance u32 a
    compiled handle (every handle of the IR instance), u16 rows, u16 columns."""
    c = ir.crowds
    if not c or not c.get("instances"):
        return None
    images = [i for i, t in enumerate(ir.textures) if t["role"] == "image"]
    img_id = {ti: k for k, ti in enumerate(images)}
    ids = {e["id"]: k for k, e in enumerate(ir.provenance.get("instances", []))}
    rows = []
    for i in c["instances"]:
        for hd in (handles_of or {}).get(ids.get(i["instance"]), []):
            rows.append(struct.pack("<IHH", hd, i["rows"], i["cols"]))
    f = lambda x: struct.unpack("<f", struct.pack("<I", int(x, 16)))[0]
    out = b"PCTC" + struct.pack("<IIIfII", CRW_VERSION, len(rows), c["period"], f(c["range"]), c["offset"], c["mask"])
    out += struct.pack("<7i", *c["pause"]) + struct.pack("<16h", *[img_id[t] for t in c["textures"]])
    out += bytes(x for r in c["frames"] for x in r)
    return ("data/worlds/%s.crw" % low, out + b"".join(rows))
