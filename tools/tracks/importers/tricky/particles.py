"""SSX Tricky's particle emitters (effect record 2) -> the Track IR's particles chunk (IR schema 1.15;
docs/tracks/IR.md 26, TRICKY.md 24).

Sources, all on the user's disc, read only, at convert time: the SSF's effect records (each emitter's parameters),
the PBD's instance matrices (an emitter placed on an instance the IR leaves out), DATA/TEXTURES/PARTICLE.SSH (the
particle images) and SLUS_203.26 (the image table and the blend table below). Nothing of them is in the source.

What Tricky does (SLUS_203.26, read only; described, not transcribed; TRICKY.md 24):
- **Record 2** (the effect dispatcher 0x13bfe0's case 2, 0x13d130; nothing while the object's node is a dead State):
  +8 the kind. 0: an **Emitter** node (0x147cf8, 400 bytes, node type 1003) whose emitter takes the record's
  parameters from +12 and the instance's matrix (0x1d8490); 2: a **CollideEmitter** (0x148560), the same at the hit's
  contact, made only for a rider 0x148900 accepts; 1: a **SplinePath** (0x1fa108: an object moved along a spline, not a
  particle effect; Merqury's train, Snowdream's gondola chairs).
- **The parameters** at +12 are SSX 3's tParticleData (include/render/particle.h) without its last three words
  (SizeFinal, the flipbook): 0xCC bytes. 0x1d8490 sets the emitter up as SSX 3's tParticleEmitter::setupEmitter does
  (the size as Size -/+ SizeR / 2: SSX 3's with SizeFinal = Size; the life, the offsets and spreads through the matrix,
  the velocities / Damp, the colours x 128, the duration: below 0 endless).
- **Its life** (the node's update 0x147e60): an endless emitter steps on (0x1d5a30), a timed one counts its duration
  down by 1/60 a frame (0x1d59f0) and the node goes at 0; the node goes too once its instance leaves the world
  (flags & 0x900 != 0x100).
- **Its draw** (0x1d8bc8): no depth write, alpha test 0.08, the texture `particle.ssh`'s image named by the table at
  0x33edf0 (38 x 12 bytes, the name at +0; loaded by 0x1caef8) at index TextureId, and the blend preset
  0x392cf8[BlendMode] (BlendMode clamped to 0 .. 10), which 0x1c03e8 (jump table 0x390860) writes as the GS ALPHA
  register (PRESET_ALPHA below).

The port (TRICKY.md 24.3): each emitter becomes an SSX 3 tParticleData (SizeFinal = Size, no flipbook) drawn by SSX
3's own static-emitter code and renderer (pc/tracks/particles.cpp). A fire is (an emitter, a delay, a place):
- in a chain emitted as a world script (scripts.py), a PlayAudio call whose SoundId is MARK | the fire's index (the
  host's world-sound hook hands it to pc/tracks; SSX 3's scripts have no wait, so the delay is the fire's);
- in a chain that is not a script, an `instances` row: `start` (fired when the world is entered), `pickup` (a gem or
  a speed or trick boost, records 14 / 17 / 18: pc/tracks/race.cpp's pickup fires it when Tricky's static-object test
  takes it in the tick; round R5, TRICKY.md 28) or `hit` (a rider's object hit on the instance). Round R2H's `boost`
  rows (IR 1.19 / 1.20: the boost's box, tested again on presented ticks) are no longer written.
- in the start chain (slot 0) of an object the IR leaves out (undrawn and not solid: Alaska's `WindDebrisEmitter`,
  Megaplex's `twinAirShaft_BOOST` volumes, Untracked's `Emitter_HeliSpray`), a `world` row (IR 1.38, SSX 2000's form):
  fired once at the world's start at the object's PBD matrix (round PF1, TRICKY.md 51). Tricky runs that chain when
  the world starts, as any start chain; the node lives while its object is in the world (0x147e60's 0x900 test), and
  nothing in the data takes such an object out of it. An object one of the mode events hides keeps its emitters out
  (counted), as the port has no per-mode world rows.
"""

import struct

import ssh
import worldconf

SSH_PATH = "DATA/TEXTURES/PARTICLE.SSH"
PARTICLE_RECORD, R_WAIT, R_APPLY, R_PICKUP = 2, 4, 7, 14
R_BOOSTS = (17, 18)         # the speed boost (0x11E910) and the trick boost (0x11E930): RECON_MODES.md 4
EMITTER, SPLINE_PATH, COLLIDE_EMITTER = 0, 1, 2
DATA_AT, DATA_SIZE = 12, 0xCC           # the record's parameters: SSX 3's tParticleData's first 0xCC bytes
RECORD_SIZE = DATA_AT + DATA_SIZE       # 216
TEX_AT, BLEND_AT = 0xC4, 0xC8           # TextureId, BlendMode in the parameters
NAMES_VA, NAMES_COUNT, NAMES_STRIDE = 0x33EDF0, 38, 12      # 0x1caef8's image table
BLEND_VA, BLEND_COUNT = 0x392CF8, 8     # 0x1d8bc8's BlendMode -> preset table (8 valid entries)
# 0x1c03e8: the blend preset -> the GS ALPHA register's low byte (A | B << 2 | C << 4 | D << 6)
PRESET_ALPHA = {0: 0x2A, 1: 0x6A, 2: 0x89, 3: 0x44, 4: 0x46, 5: 0x48, 6: 0x81, 7: 0x42, 8: 0x49}
# the ALPHA register -> the IR's blend name (IR.md 26)
ALPHA_BLEND = {0x48: "add", 0x44: "alpha", 0x46: "darken", 0x89: "modulate", 0x42: "subtract", 0x2A: "opaque",
               0x6A: "none", 0x81: "inverse", 0x49: "brighten"}
MARK = 0x40000000                       # a PlayAudio SoundId with this bit is a particle fire (pc/tracks)
EVENTS = ("start", "pickup", "hit")
SITES = {"dispatch": "elf:0x13d130", "emitter": "elf:0x147cf8", "setup": "elf:0x1d8490", "update": "elf:0x147e60",
         "draw": "elf:0x1d8bc8", "images": "elf:0x1caef8", "blend": "elf:0x1c03e8"}


class ParticlesError(Exception):
    pass


def _f32(x):
    return "%08x" % struct.unpack("<I", struct.pack("<f", x))[0]


def is_emitter(rec):
    """An emitter record (Emitter or CollideEmitter) with its full parameters."""
    return len(rec) >= RECORD_SIZE and struct.unpack_from("<i", rec, 0)[0] == PARTICLE_RECORD and \
        struct.unpack_from("<i", rec, 8)[0] in (EMITTER, COLLIDE_EMITTER)


class Fires:
    """The emitters and fires of one world, shared by scripts.py (the script carriers) and build (the rest)."""

    def __init__(self, up, pinst):
        self.up, self.pinst = up, pinst
        self.emitters, self.ekey, self.fires, self.fkey = [], {}, [], {}
        self.emitted = set()        # (Tricky instance, slot) of the chains emitted as scripts
        self.collide = 0            # CollideEmitters placed at their instance (the contact point not kept)

    def emitter(self, rec, e):
        data = bytes(rec[DATA_AT:RECORD_SIZE])
        if data not in self.ekey:
            self.ekey[data] = len(self.emitters)
            self.emitters.append({"data": data.hex(), "source": "tricky:%s.SSF:effect:%d" % (self.up, e)})
        return self.ekey[data]

    def fire(self, rec, e, t, at=None, target=None):
        """The index of the fire of emitter record @p rec (effect @p e) after @p t s; @p at: Tricky instance whose
        PBD matrix places it (an instance the IR leaves out), @p target: the IR instance id it is placed on."""
        f = {"emitter": self.emitter(rec, e), "delay": int(round(t * 60))}
        if at is not None:
            f["at"] = [_f32(x) for x in self.pinst[at]["matrix"]]
        if target is not None:
            f["target"] = target
        key = repr(sorted(f.items()))
        if key not in self.fkey:
            self.collide += struct.unpack_from("<i", rec, 8)[0] == COLLIDE_EMITTER
            self.fkey[key] = len(self.fires)
            self.fires.append(f)
        return self.fkey[key]


def walk(s, e, obj, t=0.0, depth=0, out=None):
    """Effect @p e run on Tricky instance @p obj -> [(target, effect, emitter record, t)] and whether it holds a
    pickup (record 14, the gem; 17 / 18, the speed and trick boosts: round R5): the waits add to t, an apply (7) runs
    its effect on its instance."""
    out = [] if out is None else out
    pickup = False
    if not 0 <= e < len(s["effects"]) or depth > 8:
        return out, pickup
    for r in s["effects"][e]:
        typ = struct.unpack_from("<i", r, 0)[0]
        if typ == R_WAIT and len(r) >= 12:
            t += struct.unpack_from("<f", r, 8)[0]
        elif typ == R_APPLY and len(r) >= 16:
            tgt, te = struct.unpack_from("<2i", r, 8)
            if 0 <= tgt < len(s["instances"]):
                pickup |= walk(s, te, tgt, t, depth + 1, out)[1]
        elif typ == R_PICKUP or typ in R_BOOSTS:
            pickup = True
        elif is_emitter(r):
            out.append((obj, e, r, t))
    return out, pickup


def _tables(world):
    elf_data = world.disc.read(worldconf.ELF_PATH)
    import hashlib
    if hashlib.sha256(elf_data).hexdigest() != worldconf.ELF_SHA256:
        return None
    elf = worldconf.Elf(elf_data)
    names = [elf.cstr(NAMES_VA + NAMES_STRIDE * k)[:4] for k in range(NAMES_COUNT)]
    blend = [elf.word(BLEND_VA + 4 * k) for k in range(BLEND_COUNT)]
    if any(b not in PRESET_ALPHA for b in blend) or not all(names):
        raise ParticlesError("%s: the particle tables at 0x%x / 0x%x do not decode" % (worldconf.ELF_PATH, NAMES_VA,
                                                                                      BLEND_VA))
    return names, blend


def build(world, up, s, fires, ir_id, slot_effect, unsupported, prov, hidden=None):
    """The particles chunk (particles.json's object, particles.bin's bytes) or (None, None): @p fires holds the script
    carriers' fires (scripts.build ran), @p ir_id: Tricky instance -> its IR instance id or None, @p slot_effect: (s,
    n, slot) -> effect. A hit chain holding a pickup (a gem or a boost) makes `pickup` rows: the pickup behaviour's
    hit fires them (pc/tracks/race.cpp; round R5: a boost's too, so one test takes it). @p hidden: ssf.mode_hidden's
    {mode event: (instances, other)}: a left-out object a mode hides makes no `world` rows (round PF1)."""
    rows, lost = [], {}
    moded = {n for hid, _ in (hidden or {}).values() for n in hid}
    for n in range(len(s["instances"])):
        iid = ir_id(n)
        for slot, event in ((0, "start"), (1, "hit"), (4, "output")):
            if (n, slot) in fires.emitted:
                continue
            e = slot_effect(s, n, slot)
            if e < 0:
                continue
            found, pickup = walk(s, e, n)
            if not found:
                continue
            if iid is None and event == "start" and n not in moded:
                for obj, eff, rec, t in found:      # round PF1: a left-out object's start chain, at its matrix
                    if obj != n and ir_id(obj) is not None:
                        why = "applied to an IR instance from a left-out object's start chain"
                        lost[why] = lost.get(why, 0) + 1
                        continue
                    rows.append({"event": "world", "fire": fires.fire(rec, eff, t, at=obj)})
                continue
            if iid is None or event == "output":
                why = "on an instance the IR leaves out" if iid is None else "in an output chain not emitted"
                lost[why] = lost.get(why, 0) + len(found)
                continue
            ev = "pickup" if pickup and event == "hit" else event
            for obj, eff, rec, t in found:
                tgt = ir_id(obj)
                k = fires.fire(rec, eff, t, at=None if obj == n or tgt is not None else obj,
                               target=tgt if obj != n and tgt is not None else None)
                rows.append({"instance": iid, "event": ev, "fire": k})
    for why, c in sorted(lost.items()):
        unsupported.append({"source": "tricky:%s.SSF:effects" % up,
                            "what": "particles: %d emitter record(s) %s (TRICKY.md 24)" % (c, why)})
    if fires.collide:
        unsupported.append({"source": "tricky:%s.SSF:effects" % up, "what": "particles: %d CollideEmitter fire(s) "
                            "placed at their instance (Tricky's: at the hit's contact; TRICKY.md 24)" % fires.collide})
    if not fires.emitters:
        return None, None
    tables = _tables(world)
    if tables is None:
        unsupported.append({"source": "tricky:%s" % worldconf.ELF_PATH,
                            "what": "particles: an unknown executable revision (the image and blend tables unread)"})
        return None, None
    names, blend = tables
    shapes = {sh["name"]: sh for sh in ssh.read(world.disc.read(SSH_PATH))["shapes"]}
    images, image_of, blob = [], {}, bytearray()
    for em in fires.emitters:
        data = bytes.fromhex(em["data"])
        tex, mode = struct.unpack_from("<2i", data, TEX_AT)
        name = names[tex] if 0 <= tex < NAMES_COUNT else None
        if name not in shapes:
            raise ParticlesError("%s: emitter %s's texture %d (%r) is not in %s" % (up, em["source"], tex, name,
                                                                                  SSH_PATH))
        if name not in image_of:
            w, h, px = ssh.rgba(shapes[name], ps2_alpha=False)
            image_of[name] = len(images)
            images.append({"name": name, "width": w, "height": h, "offset": len(blob), "size": len(px)})
            blob += px
        em["image"] = image_of[name]
        em["blend"] = ALPHA_BLEND[PRESET_ALPHA[blend[min(max(mode, 0), BLEND_COUNT - 1)]]]
    prov.setdefault("particles", []).append({"id": "tricky:%s" % SSH_PATH,
                                             "src": {"emitters": len(fires.emitters), "sites": SITES}})
    return {"images": images, "emitters": fires.emitters, "fires": fires.fires, "instances": rows}, bytes(blob)
