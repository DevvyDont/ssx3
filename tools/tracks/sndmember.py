"""The compiled world's sound members (round R2C; notes/tracks/COMPILER.md 19): data/worlds/<world>.snd and .bnk.

- `.bnk`: the IR's sounds.bin as it is: an EA BNKl version 5 bank, the format SSX 3's SND library reads
  (SNDbankadd, include/ealib/sballoc.h). pc/tracks/sounds.cpp attaches it to bank slot 8 (SSX 3's first track bank
  slot) while the world is played. It is not a type-20 world resource: one resource must fit a 128 KB pool block
  (FORMAT.md 8), and a Tricky course's sounds are 100-350 KB.
- `.snd` (little-endian): "PCTS", u32 version 1, u32 the hit count; f32 the world sounds' 3D radius (m), u32 their
  play-history frames, f32 the hit sounds' camera range (m), u32 their history frames; s32 speeds[4] (cm/s) and s32
  volumes[4] (0-127) of the hit volume curve; then per hit u32 the compiled instance handle (section | RID << 8),
  u32 the bank patch, sorted by handle. Every handle of an IR instance (its drawn instance and its collision carrier)
  is listed: the rider's object test names the one that carries the record.
"""
import struct

SND_VERSION = 1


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
    out = b"PCTS" + struct.pack("<II", SND_VERSION, len(hits))
    out += struct.pack("<fIfI", f(w["radius"]), w["history"], f(t["camera_range"]), t["history"])
    out += struct.pack("<4i4i", *(t["speeds"] + t["volumes"]))
    out += b"".join(struct.pack("<II", hd, p) for hd, p in sorted(hits.items()))
    return [("data/worlds/%s.snd" % low, out), ("data/worlds/%s.bnk" % low, bytes(ir.sound_bank))]
