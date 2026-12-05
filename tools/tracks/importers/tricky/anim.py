"""SSX Tricky's model animations (the PBD model objects' animation blocks) -> the Track IR's node `anim` (IR.md 11.1;
the format and the playback rule: TRICKY.md 17). Little-endian; standard library only.

A model object (pbd.OBJECT) whose word +0x10 is non-zero has an animation block at that offset, counted from the
object's entry:

- +0x00 f32[3] the rest translation (cm), +0x0C f32[3] the rest rotation (degrees);
- +0x18 u32 the channel mask (bit i = channel i: 0-2 translation x, y, z, 3-5 rotation x, y, z), +0x1C i32 the
  channel count (the mask's bit count), +0x20 u32 the channel table's offset (0x24: it follows the header);
- the table: one u32 per channel, the channel record's offset; each record: i32 the segment count, u32 the segments'
  offset (8: they follow it), then the segments, 0x18 bytes each: f32 c0, c1, c2, c3, start, end (seconds).
  All offsets count from the block's start; the records follow each other, and zeros pad the block to 16 bytes.

Tricky's playback (SLUS_203.26, read only; TRICKY.md 17.2):

- The frame (0x1cb300) evaluates a channel's segment holding the time (start <= t < end, else the next one or a search
  from the first, 0x1cb770) as ((c0 t + c1) t + c2) t + c3 with t the animation time itself (not counted from the
  segment's start), and clamps t to that segment's [start, end]: before the first segment and after the last one a
  channel holds its end value. Channels whose bit is clear keep the rest value.
- The mesh frame (0x1cb498) builds the node's matrix from the values as SSX 3's cMeshAnimFrame::update does
  (translation 0-2; the X-Y-Z rotation of minus channels 3-5, degrees to radians), and that matrix replaces the
  object's local matrix (0x199440): the format is SSX 3's tAnimRecord.
- The frame's set-up (0x1cb0d8) copies the rest rotation multiplied by pi / 180 before the update converts it again:
  a rotation channel without a curve turns by rest x pi / 180 degrees, not by rest degrees.
- The model header's word +0x14 is the animation's length in 30 fps frames: an AnimObject (256; 0x198810) whose end is
  -1 plays to it, and divides its start and end by 30 (seconds); its rate (frames per second, 30 = real time) advances
  the time by rate / 30 / 60 each 60 Hz frame (0x199058).

The IR (IR.md 11.1) holds SSX 3's form: the same segments and units (SSX 3's cAnimFrame::update evaluates the absolute
time; cMeshAnimFrame::update converts degrees), `anim_time` in seconds (SSX 3's m_fAnimTime). Two Tricky rules SSX 3
does not have are written into the data: the rest rotation of a channel without a curve is stored as Tricky's
effective one (x pi / 180), and a channel that does not cover 0 .. the model's length gets constant segments holding
its end values there (SSX 3 extrapolates the nearest segment; Tricky clamps).
"""
import argparse
import struct
import sys

HEAD = struct.Struct("<6fIiI")          # rest f32[6], mask, count, table offset
SEGMENT = struct.Struct("<6I")          # c0, c1, c2, c3, start, end (raw f32 bits)
TABLE_AT = HEAD.size                    # 0x24 on every block on the disc
SEGMENTS_AT = 8                         # a channel record's segments follow its 8-byte head
FRAMES_PER_SECOND = 30.0                # the model header's +0x14 and the AnimObject's start / end are 30 fps frames
F32_DEG = struct.unpack("<f", struct.pack("<I", 0x3C8EFA35))[0]     # Tricky's pi / 180 constant (0x1cb0e8)
MESH_CHANNELS = 6                       # the mesh frame reads channels 0-5 (0x1cb498)


class AnimError(ValueError):
    pass


def f32(x):
    """@p x rounded to float32."""
    return struct.unpack("<f", struct.pack("<f", x))[0]


def bits(x):
    return struct.unpack("<I", struct.pack("<f", f32(x)))[0]


def fbits(w):
    return struct.unpack("<f", struct.pack("<I", w))[0]


def hexw(w):
    """A raw f32 word as the IR's canonical 8 hex digits (ir.fhex)."""
    return "%08x" % w


def decode(raw):
    """One animation block -> {"rest": [6 words], "mask", "channels": {bit: [[6 words], ...]}, "size": bytes used}.
    Raises AnimError when the block is not the layout above (every block on the disc is: check())."""
    if len(raw) < HEAD.size:
        raise AnimError("a block of %d bytes" % len(raw))
    v = HEAD.unpack_from(raw, 0)
    rest = list(struct.unpack_from("<6I", raw, 0))
    mask, count, tab = v[6], v[7], v[8]
    if tab != TABLE_AT or count != bin(mask).count("1") or not 0 < count <= 32:
        raise AnimError("mask 0x%x, %d channels, table at 0x%x" % (mask, count, tab))
    offs = struct.unpack_from("<%dI" % count, raw, tab)
    chans, p = {}, tab + 4 * count
    for bit, o in zip([b for b in range(32) if mask >> b & 1], offs):
        if o != p:
            raise AnimError("channel %d at 0x%x, expected 0x%x" % (bit, o, p))
        n, so = struct.unpack_from("<iI", raw, o)
        if so != SEGMENTS_AT or n < 1:
            raise AnimError("channel %d: %d segments at +0x%x" % (bit, n, so))
        segs = [list(SEGMENT.unpack_from(raw, o + so + SEGMENT.size * k)) for k in range(n)]
        for a, b in zip(segs, segs[1:]):
            if a[5] != b[4]:
                raise AnimError("channel %d: a gap between segments (%r .. %r)" % (bit, fbits(a[5]), fbits(b[4])))
        chans[bit] = segs
        p = o + so + SEGMENT.size * n
    if any(raw[p:]):
        raise AnimError("non-zero bytes after the block's records (0x%x of 0x%x)" % (p, len(raw)))
    return {"rest": rest, "mask": mask, "channels": chans, "size": p}


def encode(a):
    """The block's bytes up to its last segment (decode()'s "size"; the padding is the model's)."""
    bitsl = sorted(a["channels"])
    out = bytearray(struct.pack("<6I", *a["rest"]) + struct.pack("<IiI", a["mask"], len(bitsl), TABLE_AT))
    tab = len(out)
    out += bytes(4 * len(bitsl))
    for k, b in enumerate(bitsl):
        struct.pack_into("<I", out, tab + 4 * k, len(out))
        out += struct.pack("<iI", len(a["channels"][b]), SEGMENTS_AT)
        for s in a["channels"][b]:
            out += SEGMENT.pack(*s)
    return bytes(out)


def evaluate(seg, t):
    """A segment's cubic at time @p t (absolute seconds), in float32 steps as the PS2's FPU."""
    c0, c1, c2, c3 = [fbits(w) for w in seg[0:4]]
    t = f32(t)
    return f32(f32(f32(f32(f32(f32(c0 * t) + c1) * t) + c2) * t) + c3)


def value(a, bit, t):
    """Tricky's value of channel @p bit at time @p t: the rest value without a curve (rotation: Tricky's effective
    one), else the holding segment's cubic at t clamped to that segment."""
    segs = a["channels"].get(bit)
    if segs is None:
        r = fbits(a["rest"][bit]) if bit < 6 else 0.0
        return f32(r * F32_DEG) if 3 <= bit < 6 else r
    for s in segs:
        if fbits(s[4]) <= t < fbits(s[5]):
            return evaluate(s, t)
    s = segs[0] if t < fbits(segs[0][4]) else segs[-1]
    return evaluate(s, min(max(t, fbits(s[4])), fbits(s[5])))


def anim_seconds(model):
    """The model's animation length in seconds: header +0x14 (pbd's "w_14", 30 fps frames) / 30."""
    return f32(fbits(model["w_14"]) / FRAMES_PER_SECOND)


def to_ir(a, length):
    """A decoded block -> the IR node's `anim` (IR.md 11.1), for a model whose animation lasts @p length seconds."""
    rot = []
    for b in (3, 4, 5):
        r = fbits(a["rest"][b])
        rot.append(hexw(a["rest"][b]) if b in a["channels"] else hexw(bits(r * F32_DEG)))
    chans = [None] * (max(a["channels"]) + 1)
    for b, segs in a["channels"].items():
        out = []
        t0, t1 = fbits(segs[0][4]), fbits(segs[-1][5])
        if t0 > 0.0:            # Tricky clamps before the first segment: hold its start value from 0
            out.append(_hold(0.0, t0, evaluate(segs[0], t0)))
        out += [{"coef": [hexw(w) for w in s[0:4]], "start": hexw(s[4]), "end": hexw(s[5])} for s in segs]
        if t1 < length:         # ... and after the last one: hold its end value to the model's length
            out.append(_hold(t1, length, evaluate(segs[-1], t1)))
        chans[b] = out
    return {"translation": [hexw(w) for w in a["rest"][0:3]], "rotation": rot, "channels": chans}


def _hold(start, end, v):
    return {"coef": [hexw(0), hexw(0), hexw(0), hexw(bits(v))], "start": hexw(bits(start)), "end": hexw(bits(end))}


def model_anims(model):
    """{object index: decoded block} of one pbd.decode_model() model."""
    out = {}
    for k, ob in enumerate(model["objects"]):
        if ob["w_10"]:
            at = model["table"] + 0x18 * k + ob["w_10"]
            out[k] = decode(model["anims"][at])
    return out


def apply(mir, model):
    """Sets the IR model @p mir's node anims and `anim_time` from the PBD model @p model (nodes = objects, in order);
    returns the number of animated nodes. A model without animation blocks keeps anim_time 0."""
    anims = model_anims(model)
    if not anims:
        return 0
    length = anim_seconds(model)
    for k, a in anims.items():
        mir["nodes"][k]["anim"] = to_ir(a, length)
    mir["anim_time"] = hexw(bits(length))
    return len(anims)


def describe(a):
    """Text lines: each channel's segment count and Tricky's values at its keys (time:value; TRICKY.md 17.3)."""
    names = ("tx", "ty", "tz", "rx", "ry", "rz")
    lines = []
    for b, segs in sorted(a["channels"].items()):
        keys = [fbits(segs[0][4])] + [fbits(s[5]) for s in segs]
        vals = " ".join("%.3g:%.4g" % (t, value(a, b, t)) for t in keys)
        lines.append("%s (%d segments): %s" % (names[b] if b < 6 else "ch%d" % b, len(segs), vals))
    return lines


def check(models_of):
    """The claims of TRICKY.md 17 on every PBD: @p models_of is [(label, [pbd models])]. Returns (failures, stats)."""
    fails, st = [], {"blocks": 0, "models": 0, "segments": 0, "masks": {}, "rest_rot_unanimated": 0,
                     "not_from_0": 0, "short_of_length": 0, "past_length": 0, "high_channels": 0}
    for label, ms in models_of:
        for i, m in enumerate(ms):
            anims = {}
            for at, raw in m["anims"].items():
                try:
                    a = decode(raw)
                except AnimError as e:
                    fails.append("%s model %d block 0x%x: %s" % (label, i, at, e))
                    continue
                if len(raw) - a["size"] >= 16 or encode(a) != raw[:a["size"]]:
                    fails.append("%s model %d block 0x%x: %d bytes, %d used" % (label, i, at, len(raw), a["size"]))
                anims[at] = a
            if not anims:
                continue
            st["models"] += 1
            length = anim_seconds(m)
            for a in anims.values():
                st["blocks"] += 1
                st["masks"][a["mask"]] = st["masks"].get(a["mask"], 0) + 1
                st["high_channels"] += sum(1 for b in a["channels"] if b >= MESH_CHANNELS)
                st["rest_rot_unanimated"] += sum(1 for b in (3, 4, 5) if b not in a["channels"]
                                                 and fbits(a["rest"][b]) not in (0.0, -0.0))
                for b, segs in a["channels"].items():
                    st["segments"] += len(segs)
                    st["not_from_0"] += fbits(segs[0][4]) != 0.0
                    st["short_of_length"] += fbits(segs[-1][5]) < length
                    st["past_length"] += fbits(segs[-1][5]) > length * 1.0001
    st["masks"] = {"0x%x" % k: v for k, v in sorted(st["masks"].items())}
    return fails, st


def main(argv=None):
    """check: every PBD animation on the disc decodes, re-encodes and keeps the claims of TRICKY.md 17; show WORLD
    MODEL: one model's channels at their keys."""
    from pathlib import Path
    sys.path.insert(0, str(Path(__file__).resolve().parent))     # -I leaves the script's folder out
    sys.path.insert(1, str(Path(__file__).resolve().parents[2]))  # tools/tracks: ir.py
    import disc as discmod
    import importer
    import pbd
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    src = ap.add_mutually_exclusive_group(required=True)
    src.add_argument("--iso")
    src.add_argument("--disc")
    ap.add_argument("cmd", choices=("check", "show"))
    ap.add_argument("args", nargs="*")
    args = ap.parse_args(argv)
    dsc = discmod.Disc(iso=args.iso) if args.iso else discmod.Disc(root=args.disc)
    if args.cmd == "show":
        w = importer.World(dsc, args.args[0].upper())
        m = pbd.models(w.member(".pbd"))[0][int(args.args[1])]
        print("length %g s (header +0x14: %g frames)" % (anim_seconds(m), fbits(m["w_14"])))
        for k, a in sorted(model_anims(m).items()):
            print("object %d: rest %s, mask 0x%x" % (k, " ".join("%.4g" % fbits(x) for x in a["rest"]), a["mask"]))
            for line in describe(a):
                print("  " + line)
        return 0
    sets = []
    for name in sorted(importer.WORLDS):
        w = importer.World(dsc, name)
        for suffix in (".pbd", "_sky.pbd"):
            sets.append(("%s%s" % (w.info["code"], suffix), pbd.models(w.member(suffix))[0]))
    fails, st = check(sets)
    for f in fails:
        print("FAIL " + f)
    print("%d failures; %s" % (len(fails), " ".join("%s %s" % kv for kv in st.items())))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
