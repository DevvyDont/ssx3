"""The compiled world's particle member (round R2F; notes/tracks/COMPILER.md 23): data/worlds/<world>.ptc.

Little-endian: "PCTP", u32 version 1, u32 the image count, u32 the emitter count, u32 the fire count, u32 the row
count, u32 the script carrier's mark (PlayAudio SoundId bit: IR.md 26); then
- per image (20 bytes): char[8] the name, u16 width, u16 height, u32 the offset into the pixels, u32 the size;
- per emitter (0xD8 bytes): an SSX 3 tParticleData (include/render/particle.h): the IR's 0xCC parameter bytes, then
  SizeFinal = Size, NumFlipTextures 0, FlipTextureRate 0; its TextureId is the member's image index and its
  BlendMode the host's GS alpha mode (host/gfx AlphaRegister: the draw state's word 1 bits 2-6), from BLEND;
- per fire (76 bytes): u16 the emitter, u16 the delay (60 Hz frames), u32 the target's compiled handle (0xFFFFFFFF:
  the instance that fires it), u32 1 when a matrix follows the place (0: none), f32[16] the matrix (row vectors);
- per row (8 bytes, sorted by handle): u32 a compiled handle (every handle of the IR instance), u16 the event (0
  start, 1 pickup, 2 hit), u16 the fire;
- the images' pixels: RGBA8 row-major, PS2 alpha (0x80 opaque).
pc/tracks/particles.cpp reads it; it is render only (no part of the sim id).
"""
import struct

PTC_VERSION = 1
HEAD = struct.Struct("<4s6I")
IMAGE = struct.Struct("<8sHHII")
FIRE = struct.Struct("<HHII16f")
ROW = struct.Struct("<IHH")
# the IR's blend names -> the host's GS alpha modes (SSX 3's draw-state enum; gBlendTable gives 7 / 5 / 9 / 0 for
# SSX 3's own BlendModes 0-3)
BLEND = {"opaque": 1, "add": 7, "alpha": 5, "none": 3, "modulate": 4, "darken": 6, "inverse": 8, "subtract": 9,
         "brighten": 10}
EVENT = {"start": 0, "pickup": 1, "hit": 2}
SIZE_AT, TEX_AT, BLEND_AT = 0x10, 0xC4, 0xC8
NO_HANDLE = 0xFFFFFFFF


class PtcError(ValueError):
    pass


def member(ir, low, handles_of, mark):
    """("data/worlds/<low>.ptc", bytes) for IR @p ir's particles chunk, or None; @p handles_of: IR instance index ->
    its compiled handles; @p mark: the PlayAudio carrier bit."""
    p = ir.particles
    if not p or not p.get("emitters"):
        return None
    ids = {e["id"]: k for k, e in enumerate(ir.provenance.get("instances", []))}
    hs = lambda iid: (handles_of or {}).get(ids.get(iid), [])
    f32 = lambda h: struct.unpack("<f", struct.pack("<I", int(h, 16)))[0]
    out = [HEAD.pack(b"PCTP", PTC_VERSION, len(p["images"]), len(p["emitters"]), len(p["fires"]), 0, mark)]
    for im in p["images"]:
        out.append(IMAGE.pack(im["name"].encode("ascii")[:8], im["width"], im["height"], im["offset"], im["size"]))
    for e in p["emitters"]:
        d = bytearray(bytes.fromhex(e["data"]))
        if len(d) != 0xCC or e["blend"] not in BLEND:
            raise PtcError("particles: emitter %s" % e.get("source"))
        struct.pack_into("<2i", d, TEX_AT, e["image"], BLEND[e["blend"]])
        out.append(bytes(d) + d[SIZE_AT:SIZE_AT + 4] + struct.pack("<if", 0, 0.0))
    for f in p["fires"]:
        tgt = hs(f["target"]) if "target" in f else []
        if "target" in f and not tgt:
            raise PtcError("particles: fire target %s has no compiled handle" % f["target"])
        at = [f32(x) for x in f["at"]] if "at" in f else [0.0] * 16
        out.append(FIRE.pack(f["emitter"], f["delay"], tgt[0] if tgt else NO_HANDLE, 1 if "at" in f else 0, *at))
    rows = sorted((hd, EVENT[r["event"]], r["fire"]) for r in p.get("instances", []) for hd in hs(r["instance"]))
    out.extend(ROW.pack(*r) for r in rows)
    out[0] = HEAD.pack(b"PCTP", PTC_VERSION, len(p["images"]), len(p["emitters"]), len(p["fires"]), len(rows), mark)
    return ("data/worlds/%s.ptc" % low, b"".join(out) + bytes(ir.particle_images or b""))
