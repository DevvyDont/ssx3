"""SSX Tricky's per-light lens effect (LensFX; round R2K, TRICKY.md 38): the ring, glow and star Tricky draws at the
world's flagged lights (Snowdream's flares, lamps on 6 other courses).

What the game does (SLUS_203.26, read only; addresses in that executable; no code is transcribed):

- cLensFXObjNode (0x1cbbc8; PS2 subclass 0x1ea4d0) runs its update 0x1cbe20 once per view and frame. The gather
  0x2006e8 walks the lights inside the camera's visible LTG sub-cells; a light whose flag word (+4) has 0x10, 0x20 or
  0x40 passes when it is inside the view (the graphics manager's clip test) and its view depth is below the world
  record's +92 (the 13 x 148-byte table, worldconf.py). The add 0x1cc088 keeps up to 10 per view (`slti 10`),
  replacing the farthest when a nearer one comes.
- The per-entry work 0x1cc190: by the light's type, a world radius r and a pull p (0x10: 100.74 / 300, 0x20: 200.08 /
  500, 0x40: 500 / 800; lui / ori constants). The depth sample: the 16 x 8 pixels around the light's screen point
  (clamped inside the view) against the projected depth of the light moved p towards the camera. Three
  camera-facing sprites at the light, from the image table's entry 28 (`lens` of PARTICLE.SSH, the node's texture,
  +112 of the table 0x1caef8 fills): the top-left quarter (a ring) at half size r; the top-right quarter (a glow) at
  r (record +52 + 1.0096 k^4); the bottom-left quarter (a star) at r (record +56 + 1.2522 k^4), turned by the light's
  screen x (-1..1) x pi/2. k = (sqrt 2 - the screen point's distance from the view's centre in -1..1 units) / sqrt 2.
- The colour is the light's colour (+16, x its +8) normalised; the alpha is 1, falling linearly from half the record's
  +92 to 0 at +92 (view depth).
- The draw (0x1cdc80, the frame callback; PS2: depth test 0x1ea520, sprites 0x1eab90): the depth test counts the
  sample's pixels whose depth is behind the moved light (all inside: visible / 128, else max((visible - 64) / 64, 0)),
  then draws each sprite with alpha x the visibility x the record's +60 / +64 / +68 (ring, glow, star), additive
  (ALPHA 0x48), no depth test or write, texture modulated by the colour (the node's +0x2FD8 scale is 1: nothing
  sets it).

The importer writes the IR's lens chunk (IR 1.29): these parameters, the flagged lights, the image. The port draws it
in pc/tracks/lens.cpp. Standard library only.
"""
import struct

import ssh
import worldconf

SSH_PATH = "DATA/TEXTURES/PARTICLE.SSH"
IMAGE_INDEX = 28            # the node's texture: the particle texture table's +112 (4 x 28): `lens`
NAMES_VA, NAMES_COUNT, NAMES_STRIDE = 0x33EDF0, 38, 12      # 0x1caef8's image table (particles.py)
FLAGS = 0x70                # a light's flag word bits the gather takes
# 0x1cc190's type switch: flag -> (radius: lui[, ori], pull: lui) instruction addresses
TYPE_CODE = {0x10: ((0x1cc420, 0x1cc424), (0x1cc42c, None)),
             0x20: ((0x1cc43c, 0x1cc440), (0x1cc448, None)),
             0x40: ((0x1cc458, None), (0x1cc460, None))}
GAIN_CODE = ((0x1cc7c8, 0x1cc7cc), (0x1ccbc8, 0x1ccbcc))    # the glow's and the star's k^4 gains (lui / ori)
LIMIT_CODE = 0x1cc0ac       # the add's `slti v0, a2, 10`: entries per view
SAMPLE_CODE = (0x1cc2d8, 0x1cc2e4)      # `li a0, 8` / `li v1, 16`: the sample's height and width
REC_BASE = (52, 56)         # the world record's glow / star size bases
REC_ALPHA = (60, 64, 68)    # the world record's ring / glow / star alphas
REC_DEPTH = 92              # the world record's view depth limit
SITES = {"node": "elf:0x1cbbc8", "update": "elf:0x1cbe20", "gather": "elf:0x2006e8", "add": "elf:0x1cc088",
         "entry": "elf:0x1cc190", "callback": "elf:0x1cdc80", "depth": "elf:0x1ea520", "sprites": "elf:0x1eab90",
         "table": "elf:0x257dc0"}
EVIDENCE = ("SLUS_203.26: 0x2006e8 gathers the lights with flag bits 0x70 in view and nearer than the world record's "
            "+92; 0x1cc088 keeps 10 per view; 0x1cc190 sizes three sprites of `lens` (the ring r, the glow r (+52 + "
            "1.0096 k^4), the star r (+56 + 1.2522 k^4), turned by screen x * pi/2), the colour normalised, the alpha "
            "fading from +92 / 2; 0x1ea520 tests 16 x 8 depth pixels against the light moved towards the camera; "
            "0x1eab90 draws them additive with the record's +60 / +64 / +68 (TRICKY.md 38)")


class LensError(Exception):
    pass


def _f(word):
    return struct.unpack("<f", struct.pack("<I", word))[0]


def _hex(x):
    return struct.pack(">f", x).hex()


def _const(elf, lui, ori):
    """The float a `lui at, hi` at @p lui and (when @p ori) an `ori at, at, lo` build (LensError otherwise)."""
    a = elf.word(lui)
    if a >> 26 != 0x0F or (a >> 16) & 31 != 1:
        raise LensError("%s: 0x%x is not a lui at (%08x)" % (worldconf.ELF_PATH, lui, a))
    lo = 0
    if ori is not None:
        b = elf.word(ori)
        if b >> 26 != 0x0D or (b >> 21) & 31 != 1 or (b >> 16) & 31 != 1:
            raise LensError("%s: 0x%x is not an ori at, at (%08x)" % (worldconf.ELF_PATH, ori, b))
        lo = b & 0xFFFF
    return _f((a & 0xFFFF) << 16 | lo)


def _imm(elf, va, op, rs, rt):
    """The immediate of the I-type instruction at @p va (opcode @p op, registers @p rs / @p rt; LensError else)."""
    w = elf.word(va)
    if w >> 26 != op or (w >> 21) & 31 != rs or (w >> 16) & 31 != rt:
        raise LensError("%s: 0x%x is not the expected instruction (%08x)" % (worldconf.ELF_PATH, va, w))
    return w & 0xFFFF


def rules(elf, table, k):
    """The lens parameters of world record @p k of the world table @p table (worldconf.run_filler) from the code."""
    rec = table[k * worldconf.RECORD:(k + 1) * worldconf.RECORD]
    word = lambda o: struct.unpack_from("<f", rec, o)[0]
    types = [{"flag": fl, "radius": _hex(_const(elf, *r)), "pull": _hex(_const(elf, *p))}
             for fl, (r, p) in sorted(TYPE_CODE.items())]
    gains = [_const(elf, *g) for g in GAIN_CODE]
    per_view = _imm(elf, LIMIT_CODE, 0x0A, 6, 2)            # slti v0, a2, 10
    sample = [_imm(elf, SAMPLE_CODE[1], 0x09, 0, 3), _imm(elf, SAMPLE_CODE[0], 0x09, 0, 4)]    # li v1 / li a0
    depth = word(REC_DEPTH)
    if not 0 < depth < 1e6 or not 0 < per_view <= 32 or sample != [16, 8]:
        raise LensError("%s: world record %d: depth %r, %d per view, sample %r" % (worldconf.ELF_PATH, k, depth,
                                                                                  per_view, sample))
    # the sprites: quarter (u, v, w, h) of the image in halves, the record's alpha, the size base and k^4 gain
    sprites = [{"quarter": [0, 0], "alpha": _hex(word(REC_ALPHA[0])), "base": _hex(1.0), "gain": _hex(0.0),
                "spin": False},
               {"quarter": [1, 0], "alpha": _hex(word(REC_ALPHA[1])), "base": _hex(word(REC_BASE[0])),
                "gain": _hex(gains[0]), "spin": False},
               {"quarter": [0, 1], "alpha": _hex(word(REC_ALPHA[2])), "base": _hex(word(REC_BASE[1])),
                "gain": _hex(gains[1]), "spin": True}]
    return {"types": types, "sprites": sprites, "per_view": per_view, "sample": sample, "max_depth": _hex(depth)}


def build(world, up, code, pbd_data, pbd_mod, unsupported, prov):
    """The lens chunk of a world: -> (lens.json's object or None, the image's RGBA8 (PS2 alpha) or None)."""
    h = pbd_mod.header(pbd_data)
    lights = pbd_mod.table(pbd_data, "lights", pbd_mod.decode_light, pbd_mod.LIGHT.size, h)
    flagged = [(n, l) for n, l in enumerate(lights) if l["w1"] & FLAGS]
    if not flagged:
        return None, None
    import hashlib
    elf_data = world.disc.read(worldconf.ELF_PATH)
    if hashlib.sha256(elf_data).hexdigest() != worldconf.ELF_SHA256:
        what = "lens: an unknown executable revision (%d flagged lights not drawn)" % len(flagged)
        unsupported.append({"source": "tricky:%s" % worldconf.ELF_PATH, "what": what})
        return None, None
    elf = worldconf.Elf(elf_data)
    codes = [elf.cstr(elf.word(worldconf.NAMES + k * worldconf.NAME_STRIDE + worldconf.NAME_CODE))
             for k in range(worldconf.RECORDS)]
    if code not in codes:
        raise LensError("%s: world %s is not in the world table" % (worldconf.ELF_PATH, code))
    out = rules(elf, worldconf.run_filler(elf), codes.index(code))
    name = elf.cstr(NAMES_VA + NAMES_STRIDE * IMAGE_INDEX)[:4]
    shapes = {sh["name"]: sh for sh in ssh.read(world.disc.read(SSH_PATH))["shapes"]}
    if name != "lens" or name not in shapes:
        raise LensError("%s: the image table's entry %d is %r (not lens of %s)" % (worldconf.ELF_PATH, IMAGE_INDEX,
                                                                                   name, SSH_PATH))
    w, hh, px = ssh.rgba(shapes[name], ps2_alpha=False)
    out["image"] = {"name": name, "width": w, "height": hh}
    flags = {t["flag"] for t in out["types"]}
    out["lights"] = []
    for n, l in flagged:
        fl = l["w1"] & FLAGS
        if fl not in flags:
            raise LensError("%s.PBD: light %d has flag bits 0x%x (one type expected)" % (up, n, fl))
        scale = struct.unpack("<f", struct.pack("<i", l["w2"]))[0]      # +8: Tricky scales the colour by it
        out["lights"].append({"source": "tricky:%s.PBD:light:%d" % (up, n), "type": fl,
                              "pos": [_hex(x) for x in l["pos"]], "colour": [_hex(c * scale) for c in l["colour"]]})
    prov.setdefault("lens", []).append({"id": "tricky:%s:%s" % (worldconf.ELF_PATH, SITES["entry"]),
                                        "src": {"lights": len(flagged), "image": "%s:%s" % (SSH_PATH, name),
                                                "evidence": EVIDENCE}})
    return out, bytes(px)
