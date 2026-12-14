"""The compiled world's particle member (round R2F; docs/tracks/COMPILER.md 23): data/worlds/<world>.ptc.

Little-endian: "PCTP", u32 version 3 (1: round R2F; 2: round R2H, the boost rows' boxes; 3: round R5, no boxes: a
boost's rows are `pickup` rows, fired by pc/tracks/race.cpp's one test), u32 the image count, u32 the emitter count,
u32 the fire count, u32 the row count, u32 the script carrier's mark (PlayAudio SoundId bit: IR.md 26), u32 0 (version
2's box count); then
- per image (20 bytes): char[8] the name, u16 width, u16 height, u32 the offset into the pixels, u32 the size;
- per emitter (0xD8 bytes): an SSX 3 tParticleData (include/render/particle.h): the IR's 0xCC parameter bytes, then
  SizeFinal = Size, NumFlipTextures 0, FlipTextureRate 0; its TextureId is the member's image index and its
  BlendMode the host's GS alpha mode (host/gfx AlphaRegister: the draw state's word 1 bits 2-6), from BLEND;
- per fire (76 bytes): u16 the emitter, u16 the delay (60 Hz frames), u32 the target's compiled handle (0xFFFFFFFF:
  the instance that fires it), u32 1 when a matrix follows the place (0: none), f32[16] the matrix (row vectors);
- per row (8 bytes, sorted by handle): u32 a compiled handle (every handle of the IR instance), u16 the event (0
  start, 1 pickup, 2 hit), u16 the fire;
- the images' pixels: RGBA8 row-major, PS2 alpha (0x80 opaque).
Version 4 (round T7P, IR 1.38: SSX 2000's triggers and snowfall; written only when the IR has `boxes` or a `snowfall`,
so Tricky's members stay version 3): the header's last word is the box count, and after the rows come
- per box (56 bytes): f32 the centre[3], f32 the axes[3][3] (a point is inside when |d . a| <= a . a per axis), u16
  the first box fire, u16 the box fire count, u32 bit 0: once;
- per box fire (4 bytes, the boxes' in box order): u16 the fire, u16 its test (0xFFFF: none);
- u32 the test count, then per test (8 bytes; SSX 2000's record 4, one draw per hit): u8 the kind (0: the rider's
  speed, 1: a random draw in 0..1), u8 the flags (0: it fails when the value < the draw; 1: when the draw < the value,
  a speed's value in km/h), u16 0, f32 the value;
- u32 the world fire count, then per world fire (4 bytes): u16 the fire, u16 0 (an undrawn object's start emitter,
  fired once at the world's start at its own matrix);
- u32 1 when a snowfall follows (0: none), then SNOW (72 bytes): u32 the image, u32 the GS alpha mode (BLEND), f32
  the chance, f32 the density base and range, f32 the flakes per cm^3, f32 the cell (cm), u32 the cells each way,
  f32 the fade's start and end (cells), f32 the fall (cm/s, z), f32 size a's base and range, f32 size b's base and
  range, f32 the alpha (1.0 = 0x80), u8[4] the colour (RGB, 0), u32 the rider count at which OG has none;
then the pixels.
Version 5 (round T7T, IR 1.43: SSX 2000's TrickTrigger boxes and box sounds; written only when the IR has `sounds` or
a box with a `trick`, so the other members stay version 3 / 4): a box is 68 bytes, version 4's 56 with bit 1 of its
flags a TrickTrigger, then u16 the first box sound, u16 the box sound count, u32 the points to gain, u32 the frames
held after the fireworks; after the box fires come
- per box sound (4 bytes, the boxes' in box order): u16 the sound, u16 its test (0xFFFF: none);
- u32 the sound count, then per sound (16 bytes): u16 the course bank's patch, u16 the delay (60 Hz frames), f32 the
  place[3] (cm);
then version 4's tests, world fires and snowfall.
pc/tracks/particles.cpp reads it (the snowfall: pc/tracks/snowfall.cpp); it is render only (no part of the sim id).
"""
import struct

PTC_VERSION = 3
PTC_VERSION_BOXES = 4     # IR 1.38's boxes / snowfall (round T7P)
PTC_VERSION_TRICKS = 5    # IR 1.43's TrickTrigger boxes / box sounds (round T7T)
BOX_ONCE, BOX_TRICK = 1, 2
BOX5 = struct.Struct("<12fHHIHHII")
SOUND = struct.Struct("<HH3f")
HEAD = struct.Struct("<4s7I")
IMAGE = struct.Struct("<8sHHII")
FIRE = struct.Struct("<HHII16f")
ROW = struct.Struct("<IHH")
BOX = struct.Struct("<12fHHI")
SNOW = struct.Struct("<2I3f2fI4f2f2f4BI")
# the IR's blend names -> the host's GS alpha modes (SSX 3's draw-state enum; gBlendTable gives 7 / 5 / 9 / 0 for
# SSX 3's own BlendModes 0-3)
BLEND = {"opaque": 1, "add": 7, "alpha": 5, "none": 3, "modulate": 4, "darken": 6, "inverse": 8, "subtract": 9,
         "brighten": 10}
EVENT = {"start": 0, "pickup": 1, "hit": 2}
TEST_KIND = {"speed": 0, "random": 1}
SIZE_AT, TEX_AT, BLEND_AT = 0x10, 0xC4, 0xC8
NO_HANDLE = 0xFFFFFFFF


class PtcError(ValueError):
    pass


def member(ir, low, handles_of, mark):
    """("data/worlds/<low>.ptc", bytes) for IR @p ir's particles chunk, or None; @p handles_of: IR instance index ->
    its compiled handles; @p mark: the PlayAudio carrier bit."""
    p = ir.particles
    if not p or not (p.get("emitters") or p.get("snowfall")):
        return None
    ids = {e["id"]: k for k, e in enumerate(ir.provenance.get("instances", []))}
    hs = lambda iid: (handles_of or {}).get(ids.get(iid), [])
    f32 = lambda h: struct.unpack("<f", struct.pack("<I", int(h, 16)))[0]
    out = [b""]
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
    if any(r["event"] not in EVENT and r["event"] not in ("box", "world") for r in p.get("instances", [])):
        raise PtcError("particles: a `boost` row (IR 1.19 / 1.20, tested on presented ticks): reimport the track "
                       "(IR 1.21: the boost is a pickup and its rows `pickup` rows)")
    inst = [r for r in p.get("instances", []) if r["event"] not in ("box", "world")]
    rows = sorted((hd, EVENT[r["event"]], r["fire"]) for r in inst for hd in hs(r["instance"]))
    out.extend(ROW.pack(*r) for r in rows)
    world = sorted(r["fire"] for r in p.get("instances", []) if r["event"] == "world")
    v4 = "boxes" in p or "snowfall" in p or bool(world)
    v5 = "sounds" in p or any("trick" in b for b in p.get("boxes", []))
    boxes = p.get("boxes", [])
    if v4:
        by_box = [sorted((r["fire"], r.get("test", 0xFFFF)) for r in p["instances"]
                         if r["event"] == "box" and r["box"] == k and "fire" in r) for k in range(len(boxes))]
        snd_box = [sorted((r["sound"], r.get("test", 0xFFFF)) for r in p["instances"]
                          if r["event"] == "box" and r["box"] == k and "sound" in r) for k in range(len(boxes))]
        first = first_s = 0
        for b, fs, ss in zip(boxes, by_box, snd_box):
            words = [*[f32(h) for h in b["centre"]], *[f32(h) for a in b["axes"] for h in a], first, len(fs),
                     (BOX_ONCE if b["once"] else 0) | (BOX_TRICK if "trick" in b else 0)]
            if v5:
                tr = b.get("trick", {"points": 0, "hold": 0})
                out.append(BOX5.pack(*words, first_s, len(ss), tr["points"], tr["hold"]))
            else:
                out.append(BOX.pack(*words))
            first += len(fs)
            first_s += len(ss)
        out.extend(struct.pack("<HH", *ft) for fs in by_box for ft in fs)
        if v5:
            out.extend(struct.pack("<HH", *st) for ss in snd_box for st in ss)
            sounds = p.get("sounds", [])
            out.append(struct.pack("<I", len(sounds)))
            out.extend(SOUND.pack(sd["patch"], sd["delay"], *[f32(h) for h in sd["at"]]) for sd in sounds)
        tests = p.get("tests", [])
        out.append(struct.pack("<I", len(tests)))
        out.extend(struct.pack("<BBHf", TEST_KIND[t["kind"]], t["flags"], 0, f32(t["value"])) for t in tests)
        out.append(struct.pack("<I", len(world)))
        out.extend(struct.pack("<HH", f, 0) for f in world)
        sf = p.get("snowfall")
        out.append(struct.pack("<I", 1 if sf else 0))
        if sf:
            if sf["blend"] not in BLEND:
                raise PtcError("particles: the snowfall's blend %r" % sf["blend"])
            out.append(SNOW.pack(sf["image"], BLEND[sf["blend"]], f32(sf["chance"]), *[f32(h) for h in sf["density"]],
                                 f32(sf["per_cm3"]), f32(sf["cell"]), sf["cells"], *[f32(h) for h in sf["fade"]],
                                 f32(sf["fall"]), *[f32(h) for h in sf["size_a"]], *[f32(h) for h in sf["size_b"]],
                                 f32(sf["alpha"]), *sf["colour"], 0, sf.get("min_riders_off", 0)))
    version = PTC_VERSION_TRICKS if v5 else PTC_VERSION_BOXES if v4 else PTC_VERSION
    out[0] = HEAD.pack(b"PCTP", version, len(p["images"]), len(p["emitters"]),
                       len(p["fires"]), len(rows), mark, len(boxes) if v4 else 0)
    return ("data/worlds/%s.ptc" % low, b"".join(out) + bytes(ir.particle_images or b""))


# ---- the screens member (round R2H; COMPILER.md 26): data/worlds/<world>.scn -----------------------------------------
# Little-endian: "PCTV", u32 version 1, u32 the flag count, u32 the movie count, u32 the video's frame count, u32 the
# game frames a video frame shows (60 / the rate), u32 1 when the video loops; then
# - per flag (412 bytes, sorted by handle; one per compiled handle): u32 the handle, i32 the still end (0: column 0,
#   1: column 7), i32 the lifetime in 60 Hz frames (0: none), u32 bit 0: the rate is Tricky's random pick, bit 1: the
#   amplitude is, f32 the rate (cycles a frame), f32 the amplitude (node space), f32 the draw scale's x, u8[4] the
#   colour (RGBA, 0x80 = 1.0), f32[16] the draw matrix (row vectors, the instance's rows x the draw scale), f32
#   rows[2][8][3] (node space), f32 uvs[2][8][2];
# - per movie: u32 a compiled handle (sorted);
# - the frames: 128 x 64 u16 each (the PS2's RGBA5551 as Tricky's decoder leaves them).
# pc/tracks/screens.cpp reads it; it is render only (no part of the sim id).
SCN_VERSION = 1
SCN_HEAD = struct.Struct("<4s6I")
SCN_FLAG = struct.Struct("<IiiIfff4s16f48f32f")


def screens_member(ir, low, handles_of):
    """("data/worlds/<low>.scn", bytes) for IR @p ir's screens chunk, or None; @p handles_of: IR instance index -> its
    compiled handles."""
    c = ir.screens
    if not c or not (c.get("flags") or c.get("movies")):
        return None
    # an instance outside the world's modes has no handle (as the particle rows): its flag or screen is left out
    ids = {e["id"]: k for k, e in enumerate(ir.provenance.get("instances", []))}
    hs = lambda iid: (handles_of or {}).get(ids.get(iid), [])
    f32 = lambda h: struct.unpack("<f", struct.pack("<I", int(h, 16)))[0]
    flags = []
    for f in c.get("flags", []):
        rnd = (1 if f["rate"] is None else 0) | (2 if f["amp"] is None else 0)
        vals = [f32(x) for x in f["matrix"] + f["rows"][0] + f["rows"][1] + f["uvs"][0] + f["uvs"][1]]
        for hd in hs(f["instance"]):
            flags.append((hd, SCN_FLAG.pack(hd, f["end"], f["life"], rnd, f32(f["rate"] or "00000000"),
                                       f32(f["amp"] or "00000000"), f32(f["draw_x"]), bytes.fromhex(f["rgba"]), *vals)))
    movies = sorted(hd for m in c.get("movies", []) for hd in hs(m["instance"]))
    if not flags and not movies:
        return None
    v = c.get("video") or {}
    frames = bytes(ir.screen_frames or b"") if movies else b""
    n = len(frames) // (2 * 128 * 64)
    if movies and (not n or not 0 < v.get("rate", 0) <= 60):
        raise PtcError("screens: movies without a video")
    head = SCN_HEAD.pack(b"PCTV", SCN_VERSION, len(flags), len(movies), n, 60 // v["rate"] if movies else 0,
                         1 if v.get("loop") else 0)
    body = b"".join(b for _, b in sorted(flags)) + b"".join(struct.pack("<I", h) for h in movies)
    return ("data/worlds/%s.scn" % low, head + body + frames)


# ---- the lens member (round R2K; COMPILER.md 34): data/worlds/<world>.lfx ----------------------------------------
# Little-endian: "PCTL", u32 version 1, u32 the type count, u32 the sprite count, u32 the light count, u32 the
# image's width, u32 its height, u32 the entries kept per view, u32 the depth sample's width, u32 its height, f32 the
# view depth limit; then
# - per type (12 bytes): u32 the flag (0x10, 0x20, 0x40), f32 the world radius, f32 the pull towards the camera;
# - per sprite (24 bytes): u16 u, v, w, h (texels: the image's quarter), f32 the alpha scale, f32 the size base,
#   f32 the size's k^4 gain, u32 1 when it turns with the screen x;
# - per light (28 bytes): u32 its type's flag, f32[3] the position, f32[3] the colour normalised (zero stays zero);
# - the image's pixels: RGBA8 row-major, PS2 alpha (0x80 opaque).
# pc/tracks/lens.cpp reads it; it is render only (no part of the sim id).
LFX_VERSION = 1
LFX_HEAD = struct.Struct("<4s9If")
LFX_TYPE = struct.Struct("<Iff")
LFX_SPRITE = struct.Struct("<4HfffI")
LFX_LIGHT = struct.Struct("<I6f")


def lens_member(ir, low):
    """("data/worlds/<low>.lfx", bytes) for IR @p ir's lens chunk, or None (no chunk or no lights)."""
    c = ir.lens
    if not c or not c.get("lights"):
        return None
    f32 = lambda h: struct.unpack("<f", struct.pack("<I", int(h, 16)))[0]
    im = c["image"]
    w, h = im["width"], im["height"]
    px = bytes(ir.lens_image or b"")
    if len(px) != 4 * w * h:
        raise PtcError("lens: the image is %d bytes, not %d x %d x 4" % (len(px), w, h))
    body = b"".join(LFX_TYPE.pack(t["flag"], f32(t["radius"]), f32(t["pull"])) for t in c["types"])
    for sp in c["sprites"]:
        qx, qy = sp["quarter"]
        body += LFX_SPRITE.pack(qx * w // 2, qy * h // 2, w // 2, h // 2, f32(sp["alpha"]), f32(sp["base"]),
                                f32(sp["gain"]), 1 if sp["spin"] else 0)
    for lt in c["lights"]:
        col = [f32(x) for x in lt["colour"]]
        n = sum(x * x for x in col) ** 0.5
        col = [x / n for x in col] if n else col
        body += LFX_LIGHT.pack(lt["type"], *[f32(x) for x in lt["pos"]], *col)
    head = LFX_HEAD.pack(b"PCTL", LFX_VERSION, len(c["types"]), len(c["sprites"]), len(c["lights"]), w, h,
                         c["per_view"], c["sample"][0], c["sample"][1], f32(c["max_depth"]))
    return ("data/worlds/%s.lfx" % low, head + body + px)


OGC_VERSION = 2
OGC_HEAD = struct.Struct("<4sIIII")
OGC_PLACER = struct.Struct("<16f6ff6H")
OGC_RECORD = struct.Struct("<f9I")
OGC_CAR = struct.Struct("<4II4f3If2fif")
OGC_CAR_HANDLES = 4             # the IR instances of one car (a split model's groups: Megaplex's octocar has 3)
OGC_NONE = 0xFFFFFFFF


def crowdbox_member(ir, low, handles_of, rail_ids=None):
    """data/worlds/<world>.ogc for IR @p ir's crowdboxes chunk (IR.md 59, 60), or None (round OM3; COMPILER.md 58, 59).
    Little-endian: "PCTO", u32 version 2, u32 the placer count, u32 the record count, u32 the car count; per placer
    (104 bytes): f32[16] its matrix (row vectors), f32 its box min[3] and max[3], f32 the row step (cm), u16 the first
    record and u16 the record count of each of its three lists (OG's level 2, 1, then any other: rows of 4, 2 and 1
    models); per record (40 bytes): f32 the cumulative pick weight, u32[9] the compiled handles of its frames'
    instances (the base, then 8; 0xFFFFFFFF: an instance not in this world, drawn as nothing); per car (68 bytes, IR
    1.53, round OM4): u32[4] the compiled handles of its instance's groups (0xFFFFFFFF none), u32 its spline's id
    (@p rail_ids: IR rail -> compiled spline index; index << 8, section 0), f32 the start speed (m/s), heading (rad),
    lead (cm) and gain, u32 the orientation, the copies and the AnimObject's type, f32 its from / to frames and rate,
    i32 the TexFlip's start frame, f32 its frames a second. A world with no drawn placer and no car gets no member."""
    c = ir.crowdboxes
    if not c or not (c.get("placers") or c.get("cars")):
        return None
    f = lambda x: struct.unpack("<f", struct.pack("<I", int(x, 16)))[0]
    ids = {e["id"]: k for k, e in enumerate(ir.provenance.get("instances", []))}
    hnd = lambda i: ((handles_of or {}).get(ids.get(i)) or [OGC_NONE])[0]
    places, recs, drawn = [], [], 0
    for p in c.get("placers", []):
        heads = []
        for lst in p["levels"]:
            heads += [len(recs), len(lst)]
            for r in lst:
                hs = [hnd(i) for i in r["frames"]]
                drawn += sum(h != OGC_NONE for h in hs)
                recs.append(OGC_RECORD.pack(f(r["weight"]), *hs))
        places.append(OGC_PLACER.pack(*[f(x) for x in p["matrix"] + p["min"] + p["max"]], f(p["row"]), *heads))
    cars = []
    for car in c.get("cars", []):
        rows = [k for k, e in enumerate(ir.provenance.get("instances", [])) if e["id"] == car["car"]]
        hs = [((handles_of or {}).get(k) or [OGC_NONE])[0] for k in rows][:OGC_CAR_HANDLES]
        if car["rail"] not in (rail_ids or {}) or all(h == OGC_NONE for h in hs):
            continue                    # its rail or its instance not in this world
        a, fl = car["anim"], car["flip"]
        cars.append(OGC_CAR.pack(*(hs + [OGC_NONE] * (OGC_CAR_HANDLES - len(hs))), rail_ids[car["rail"]] << 8,
                                 f(car["speed"]), f(car["heading"]), f(car["lead"]), f(car["gain"]), car["orient"],
                                 car["copies"], a["type"], f(a["from"]), f(a["to"]), f(a["rate"]), fl["start"],
                                 f(fl["fps"])))
    if not drawn and not cars:
        return None
    return ("data/worlds/%s.ogc" % low, OGC_HEAD.pack(b"PCTO", OGC_VERSION, len(places), len(recs), len(cars)) +
            b"".join(places) + b"".join(recs) + b"".join(cars))
