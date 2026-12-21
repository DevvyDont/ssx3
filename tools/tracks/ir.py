#!/usr/bin/env python3
"""Track import T1: the Track IR, schema 1 (docs/tracks/IR.md): read, write, canonicalise, hash.

    python3 -I tools/tracks/ir.py info DIR      the manifest and the element counts
    python3 -I tools/tracks/ir.py hash DIR      the IR hash (the cache key: sha256 of the canonical manifest)
    python3 -I tools/tracks/ir.py canon DIR     rewrite DIR in canonical form (JSON numbers -> float32 bits, sorted
                                                keys, the chunk table recomputed)

An IR directory is a manifest.json and the chunks it lists. Units: centimetres, seconds, radians, Z up; colours with
the PS2 alpha scale (0x80 = 1.0). Floats are float32: little endian in binary chunks, 8 hex digits of the raw bits in
JSON. Canonical JSON: sorted keys, separators (",", ":"), ASCII, one trailing newline. Binary chunks: a 32-byte header
(TIR1, the kind, the record version, the record size, the count) and fixed little-endian records. Standard library
only; nothing here reads a clock, a path outside the directory, or depends on dict order.
"""
import hashlib
import json
import math
import re
import struct
import sys
from pathlib import Path

SCHEMA = "1.0.0"
SCHEMA_11 = "1.1.0"         # written when any 1.1 chunk (IR.md 11) is present
SCHEMA_12 = "1.2.0"         # written when the race chunk (IR.md 12) is present
SCHEMA_13 = "1.3.0"         # written when the behaviours chunk (IR.md 13) is present
SCHEMA_14 = "1.4.0"         # written when the manifest has rider_rules (IR.md 14)
SCHEMA_15 = "1.5.0"         # written when sky.json has a clear_colour (IR.md 15)
SCHEMA_16 = "1.6.0"         # written when a reset volume has triangles or a force LapBoost / TubeEndBoost data
                            # (IR.md 16)
SCHEMA_17 = "1.7.0"         # written when the scripts chunk, a hidden instance, a trigger record or a material flip
                            # is present (IR.md 18)
SCHEMA_18 = "1.8.0"         # written when a patch has `modes` (IR.md 19); before 1.8 the word is 0 (= every mode)
SCHEMA_19 = "1.9.0"         # written when a mesh record has `hits`, a hidden instance has no trigger record, a binding
                            # has an `expire` script or a behaviour is `cracked` (IR.md 20)
SCHEMA_110 = "1.10.0"        # written when race_freestyle.json (Showoff's paths and clock) or a pickup behaviour is
                            # present (IR.md 21, round T5F)
SCHEMA_111 = "1.11.0"        # written when the sounds chunk is present (IR.md 22, rounds R2C / R2C2)
SCHEMA_112 = "1.12.0"        # written when the crowds chunk or the sounds chunk's extra banks are present (IR.md 23,
                             # round R2D)
SCHEMA_115 = "1.15.0"        # written when the particles chunk is present (IR.md 26, round R2F; 1.14 is R2E's)
SCHEMA_113 = "1.13.0"        # written when race_freestyle's rules have `medals` (Showoff's medal thresholds; IR.md 24,
                             # round T5F4)
SCHEMA_114 = "1.14.0"        # written when a force carries Tricky's test (`test`, `world_box`; IR.md 25, round R2E)
SCHEMA_119 = "1.19.0"        # written when the screens chunk is present or a particle row is a `boost` with its box
                             # (IR.md 29, round R2H)
SCHEMA_117 = "1.17.0"        # written when a pickup carries Tricky's test (`test`, `world_box`; IR.md 28, round R2G)
SCHEMA_120 = "1.20.0"        # written when the manifest's rider_rules has reset_in_place or path_scoring (IR.md 27,
                             # round R4; 1.16 and 1.18 left unused)
SCHEMA_121 = "1.21.0"        # written when a pickup has an `effect` (a speed or trick boost) or the manifest's
                             # rider_rules has powerup_keeps_top_speed (IR.md 30, round R5)
SCHEMA_122 = "1.22.0"        # written when the manifest has catch_up (IR.md 31, round R4C)
SCHEMA_123 = "1.23.0"        # written when the manifest's rider_rules has rail_body_spheres (IR.md 32, round R4D)
SCHEMA_124 = "1.24.0"        # written when a pickup's box is on an animated part (`part`, `part_box`, `spin_box`;
                             # IR.md 34, round T5F6)
SCHEMA_129 = "1.29.0"        # written when the lens chunk is present (IR.md 37, round R2K)
SCHEMA_130 = "1.30.0"        # written when a collide record has `report` (a solid object whose hits run its collide
                             # script; IR.md 38, rounds T5F9 / T5F10)
SCHEMA_132 = "1.32.0"        # written when a reset volume has a `test` (Tricky's sphere test of a mesh or box reset
                             # object; IR.md 41, round T5F15)
SCHEMA_133 = "1.33.0"        # written when a force has `random` (SSX 2000's RandomBoost) or the manifest's rider_rules
                             # has reset_nearest_path (IR.md 42, round T7D)
SCHEMA_134 = "1.34.0"        # written when the manifest's rider_rules has reset_from_rest (IR.md 43, round T7E)
SCHEMA_135 = "1.35.0"        # written when a toggle has a `delay` or a `script` (SSX 2000's waits before a State 2,
                             # the applied effect's animation; IR.md 44, round T7F)
SCHEMA_136 = "1.36.0"        # written when the sounds chunk has `box_hits` or a world `vanish` (SSX 2000's hit chains'
                             # sounds; IR.md 45, round T7H)
SCHEMA_137 = "1.37.0"        # written when a toggle trigger has `speed_min` or `speed_max` (SSX 2000's rider speed
                             # test, record 4; IR.md 46, round T7H)
SCHEMA_138 = "1.38.0"        # written when the particles chunk has `boxes` or a `snowfall` (SSX 2000's triggers'
                             # fires and snowfall; IR.md 47, round T7P)
SCHEMA_141 = "1.41.0"        # written when sky.json has a `draw_distance` or a `patch_pool` (SSX 2000's course far
                             # plane and its world pass's patch records; IR.md 48, round T7N)
SCHEMA_142 = "1.42.0"        # written when a script call names an IR rail (`{"rail": k}`: SSX 2000's SplinePath as
                             # AddMultiSpline) or the manifest's rider_rules has response_before_hit_script (IR.md
                             # 49, round T7Q)
SCHEMA_143 = "1.43.0"        # written when particles.json has `sounds` or a box with a `trick` (SSX 2000's box rows'
                             # sounds and TrickTrigger boxes; IR.md 50, round T7T)
SCHEMA_144 = "1.44.0"        # written when the manifest's rider_rules has ground_motion (SSX 2000's ground contact
                             # carries no motion of an animated mesh; IR.md 51, round TF)
SCHEMA_145 = "1.45.0"        # written when a hits "behaviour" record has a wall part (SSX 2000's solid Cracked panes:
                             # a wall until the break; round TF2, IR.md 52)
SCHEMA_146 = "1.46.0"        # written when the manifest's rider_rules has start_lane_by_index or
                             # moving_ground_board_fx (Tricky's centred start lanes, no board effects on a moving
                             # object; IR.md 53, round TS)
SCHEMA_147 = "1.47.0"        # written when the sounds chunk has `force_hits` (Tricky's boost volumes' hit sounds:
                             # Megaplex's conveyor and tube boosts; round MX2, IR.md 54)
SCHEMA_148 = "1.48.0"        # written when a toggle has `rearm` or no actions, or a behaviour is a `countdown` (SSX
                             # 2000's buttons and start lights; round OM, IR.md 55)
SCHEMA_149 = "1.49.0"        # written when scripts.json has `functions` (global world-script functions SSX 3 runs by
                             # name: the countdown's StartlightBegin / StartgateOpen; round TK, IR.md 56)
SCHEMA_150 = "1.50.0"        # written when a countdown step runs after the gate (`left` below 0: SSX 2000's start
                             # lights off 4.5 s after the go; round OM2, IR.md 57)
SCHEMA_151 = "1.51.0"        # written when the manifest's rider_rules has roller_solid_to_rider (Tricky's rolling
                             # objects pass the riders; round TK, IR.md 58)
SCHEMA_152 = "1.52.0"        # written when the crowdboxes chunk is present (SSX 2000's CrowdBox stands: rows of
                             # library models drawn at their placers; round OM3, IR.md 59)
SCHEMA_153 = "1.53.0"        # written when the crowdboxes chunk has `cars` (SSX 2000's leader-following car: the
                             # crowd ferris wheel drawn along its rail; round OM4, IR.md 60)
SCHEMA_154 = "1.54.0"        # written when a behaviour is `nodes` (SSX 2000's effect nodes run by the simulation: the
                             # conveyors' Counters, Boosts, animations and timers; a toggle's `ops`, rearm -1, a force's
                             # `node`; round OM5, IR.md 61)
SCHEMA_155 = "1.55.0"        # written when a sounds emitter has `at` (an object the IR leaves out, placed at its
                             # position: Tricky's air shafts, wind and waterfall; round PF1, IR.md 62)
MAGIC = b"TIR1"
CHUNK_HDR = struct.Struct("<4s12sHHIII")        # magic, kind, record version, 0, record size, count, 0

# patches.bin: coef C[a][k] xyz (48 f32), corner uvs (8), the lightmap rectangle (4), texture, lightmap, shine (i32),
# surface (u16), flags (u16), modes (u32: the u8 modes of schema 1.8 and 3 zero bytes; 0 before 1.8 = every mode)
PATCH = struct.Struct("<48f8f4f3iHHI")
assert PATCH.size == 0x104
# native/patches.bin: the record's +0x000 bytes, m_sSurfaceFlags, 0, sphere (4), box min / max (6), corners (12),
# +0x1A6..+0x1AF, 0
NATIVE_PATCH = struct.Struct("<8sHH4f6f12f10sH")
assert NATIVE_PATCH.size == 0x70

# schema 1.1 (IR.md 11): vertices.bin (pos 3, uv 2, normal 3), instances.bin (matrix 16, scale, model, colors,
# collision, section, flags, modes, 0, 0), cvertices.bin (pos 3), cfaces.bin (3 vertex indices)
VERTEX = struct.Struct("<8f")
INSTANCE = struct.Struct("<16ff3iBBBBI")
CVERTEX = struct.Struct("<3f")
CFACE = struct.Struct("<3H")
assert VERTEX.size == 32 and INSTANCE.size == 0x58
IF_DEFORM = 1
IF_HIDDEN = 2               # schema 1.7: a trigger, not drawn; its model gives the box test its boxes (IR.md 18);
                            # 1.9: also a hit-only mesh or a shatter twin (its node draws it, IR.md 20)
SCRIPT_EVENTS = ("focus", "collide", "expire")      # a binding's events (IR.md 18; expire: 1.9)
SCRIPT_FUNCTIONS = ("StartlightBegin", "StartgateOpen")     # 1.49: the global functions SSX 3 runs by name
                                                            # (cGFGateState: the countdown's start and its zero)
RECORD_HITS = ("script", "behaviour")   # 1.9: a mesh record's surfaces report hits to the collide script, or to
                                        # pc/tracks (its behaviour reads them; the record reports nothing itself)
MODES_ALL = 7
COLLIDE_METHODS = ("none", "mesh", "box", "spheres")

PF_COLLIDE, PF_CLAMP_U, PF_CLAMP_V, PF_SPARKLE, PF_RESET, PF_NO_COLLISION = 1, 2, 4, 8, 16, 32
PATCH_FLAGS = PF_COLLIDE | PF_CLAMP_U | PF_CLAMP_V | PF_SPARKLE | PF_RESET | PF_NO_COLLISION

SURFACES = ("snow_packed", "snow_loose", "snow_powder", "snow_deep_powder", "ice", "water", "slush", "rock", "gravel",
            "wood", "metal", "glass", "sand", "impassable", "black_ice", "grass", "pavement", "concrete",
            "rock_wipeout")
FORMATS = ("indexed4", "indexed8", "rgba32")
ROLES = ("image", "lightmap")
BLENDS = ("opaque", "cutout", "translucent")
EVENT_KINDS = ("race", "slopestyle", "bigair", "halfpipe")
MODES = ("freeride", "race", "freestyle")
START_KINDS = ("freeride", "lane", "spawn")
START_PATHS = ("ai_path", "track_path")     # schema 1.2: a start's paths (race.json indices), optional
SCRIPTS = ("none", "native", "behaviours")
# schema 1.4 (IR.md 14): the manifest's rider_rules, the source game's take-off rules where they differ from SSX 3's;
# each is a bool, SSX 3's rule when absent (true); schema 1.20 (IR.md 27, round R4) adds reset_in_place (false: a reset
# lands ahead along the rider's AI path) and path_scoring (false: the AI path switch scores by distance and the path's
# weight instead of cComputer::scorePath), both by Tricky's rules; schema 1.21 (IR.md 30, round R5) adds
# powerup_keeps_top_speed (false: while a speed power-up runs the top speed is a full boost's, Tricky's 0x1179a4);
# schema 1.23 (IR.md 32, round R4D) adds rail_body_spheres (false: a railsliding rider meets world objects with the
# board spheres of its terrain test, sphere mask 3, Tricky's 0x10c000, not SSX 3's body spheres, mask 22)
# schema 1.33 (IR.md 42, round T7D) adds reset_nearest_path (false: a reset keeps the rider's own AI path at its own
# path position, past a jump zone or to a reset zone's end / start, SSX 2000's 0x1071f0, not SSX 3's nearest reset path)
# schema 1.34 (IR.md 43, round T7E) adds reset_from_rest (false: a reset rider resumes at SSX 2000's 833.33 cm/s, 30
# km/h, along its AI path's horizontal direction, 0x1071f0 / gp-32432, not from SSX 3's rest)
# schema 1.44 (IR.md 51, round TF) adds ground_motion (false: a rider's ground contact with an animated mesh carries
# none of the mesh's motion, SSX 2000's contact record 0x21f528..0x21f5d0 (type, normal, point, instance, surface, id:
# no velocity); not SSX 3's hit velocity, relative to which the rider rides, cGroundMotion::setupGroundVectors)
# schema 1.46 (IR.md 53, round TS) adds start_lane_by_index (false: rider i of n riders starts on the start list's
# entry i + (6 - n) / 2 with its paths, Tricky's 0x1112f4, not SSX 3's start point i) and moving_ground_board_fx
# (false: a ground contact with a ride surface on an animated object lays no board trail, wake or spray, Tricky's
# contact type 2 (0x25c5a0, 0x132704); the surface keeps its physics and sound)
# schema 1.51 (IR.md 58, round TK) adds roller_solid_to_rider (false: once an object rolls (a collide script's
# AddRoller), a rider's contact no longer meets it, Tricky's 0x13d6c0 / 0x125290: the first hit takes the response,
# then the rolling object leaves the riders' collision; not SSX 3's solid rolling body)
# schema 1.42 (IR.md 49, round T7Q) adds response_before_hit_script (false: a rider's contact with a solid object runs
# the object's collide script before the response, and a soft contact's reaction is its rebound's, SSX 2000's 0x10f6cc
# / 0x110cb0: a Roller never wipes the rider out; not SSX 3's response first and a reaction to the closing speed)
RIDER_RULES = ("early_takeoff_damping", "vertical_takeoff_loss", "reset_in_place", "path_scoring",
               "powerup_keeps_top_speed", "rail_body_spheres", "reset_nearest_path", "reset_from_rest",
               "response_before_hit_script", "ground_motion", "start_lane_by_index", "moving_ground_board_fx",
               "roller_solid_to_rider")
PICKUP_EFFECTS = ("trick_multiplier", "speed_boost", "trick_boost")     # a pickup's `effect` (1.21; absent: the first)
# schema 1.22 (IR.md 31, round R4C): the manifest's catch_up, the source game's own AI catch-up in place of SSX 3's
# rubber band: {"rule": one of CATCHUP_RULES, "early": f32 hex, "offset": f32 hex} (the course's early distance and
# threshold offset, cm); absent: SSX 3's rubber band
CATCHUP_RULES = ("tricky",)

# file -> (kind, class); "native/..." files take the class of the kind they annotate
CHUNKS = {
    "patches.bin": ("patches", "sim"),
    "textures.json": ("textures", "render"),
    "textures.bin": ("blob", "render"),
    "materials.json": ("materials", "render"),
    "sky.json": ("sky", "render"),
    "markers.json": ("markers", "sim"),
    "provenance.json": ("provenance", "meta"),
    "native/patches.bin": ("native_patch", "sim"),
    "native/textures.json": ("native_texture", "render"),
    "native/materials.json": ("native_material", "render"),
    "native/sky.json": ("native_sky", "render"),
    "native/sky.bin": ("blob", "render"),
    "native/markers.json": ("native_marker", "sim"),
    # schema 1.1
    "models.json": ("models", "render"),
    "vertices.bin": ("vertices", "render"),
    "instances.bin": ("instances", "sim"),
    "colors.bin": ("colors", "render"),
    "collision.json": ("collision", "sim"),
    "cvertices.bin": ("cvertices", "sim"),
    "cfaces.bin": ("cfaces", "sim"),
    "rails.json": ("rails", "sim"),
    "native/models.json": ("native_model", "render"),
    "native/instances.json": ("native_inst", "sim"),
    "native/collision.json": ("native_coll", "sim"),
    "native/rails.json": ("native_rail", "sim"),
    "native/wscript.json": ("native_wscr", "sim"),
    # schema 1.2
    "race.json": ("race", "sim"),
    "native/race.json": ("native_race", "sim"),
    # schema 1.10
    "race_freestyle.json": ("race_freestyle", "sim"),
    # schema 1.3
    "behaviours.json": ("behaviours", "sim"),
    # schema 1.7
    "scripts.json": ("scripts", "sim"),
    # schema 1.11
    "sounds.json": ("sounds", "audio"),
    "sounds.bin": ("blob", "audio"),
    # schema 1.12
    "sounds_banks.bin": ("blob", "audio"),
    "crowds.json": ("crowds", "render"),
    # schema 1.15
    "particles.json": ("particles", "render"),
    "particles.bin": ("blob", "render"),
    # schema 1.19
    "screens.json": ("screens", "render"),
    "screens.bin": ("blob", "render"),
    # schema 1.29
    "lens.json": ("lens", "render"),
    "lens.bin": ("blob", "render"),
    # schema 1.52
    "crowdboxes.json": ("crowdboxes", "render"),
}
CHUNKS_11 = ("models.json", "vertices.bin", "instances.bin", "colors.bin", "collision.json", "cvertices.bin",
             "cfaces.bin", "rails.json")
REQUIRED = ("patches.bin", "textures.json", "textures.bin", "materials.json", "sky.json", "markers.json",
            "provenance.json")


class IRError(Exception):
    pass


# ---- floats -----------------------------------------------------------------------------------------------------

def f32(x):
    """@p x rounded to float32 (once), as a Python float; finite only."""
    v = struct.unpack("<f", struct.pack("<f", x))[0]
    if not math.isfinite(v):
        raise IRError("a float is not finite: %r" % (x,))
    return v


def fhex(x):
    """A float32 as 8 hex digits of its raw bits (the canonical JSON form)."""
    return "%08x" % struct.unpack("<I", struct.pack("<f", f32(x)))[0]


def hexf(s):
    """8 hex digits -> the float32's value; a JSON number is accepted and rounded to float32."""
    if isinstance(s, str):
        if not re.fullmatch(r"[0-9a-f]{8}", s):
            raise IRError("not a float32 hex string: %r" % (s,))
        v = struct.unpack("<f", struct.pack("<I", int(s, 16)))[0]
        if not math.isfinite(v):
            raise IRError("a float is not finite: %s" % s)
        return v
    if isinstance(s, (int, float)) and not isinstance(s, bool):
        return f32(s)
    raise IRError("not a float: %r" % (s,))


def fvec(v):
    return [fhex(x) for x in v]


def vecf(v, n):
    if not isinstance(v, list) or len(v) != n:
        raise IRError("expected %d floats: %r" % (n, v))
    return [hexf(x) for x in v]


# ---- canonical encodings ------------------------------------------------------------------------------------------

def canonical_json(obj):
    if _has_float(obj):
        raise IRError("a JSON float must be canonicalised to hex bits first")
    return (json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=True) + "\n").encode("ascii")


def _has_float(o):
    if isinstance(o, float):
        return True
    if isinstance(o, dict):
        return any(_has_float(v) for v in o.values())
    if isinstance(o, list):
        return any(_has_float(v) for v in o)
    return False


def pack_chunk(kind, record_size, records):
    """A binary chunk: the header, then @p records (bytes, a multiple of @p record_size)."""
    if record_size <= 0 or len(records) % record_size:
        raise IRError("%s: %d bytes is not a multiple of %d" % (kind, len(records), record_size))
    return CHUNK_HDR.pack(MAGIC, kind.encode("ascii"), 1, 0, record_size, len(records) // record_size, 0) + records


def unpack_chunk(data, kind, record_size):
    if len(data) < CHUNK_HDR.size:
        raise IRError("%s: a chunk shorter than its header" % kind)
    magic, k, ver, zero, rs, count, z2 = CHUNK_HDR.unpack_from(data, 0)
    if magic != MAGIC or k.rstrip(b"\0").decode("ascii", "replace") != kind or ver != 1 or zero or z2:
        raise IRError("%s: bad chunk header" % kind)
    if rs != record_size or len(data) != CHUNK_HDR.size + rs * count:
        raise IRError("%s: record size %d / count %d do not match the file (%d bytes)" % (kind, rs, count, len(data)))
    return data[CHUNK_HDR.size:]


def sha256(b):
    return hashlib.sha256(b).hexdigest()


# ---- the in-memory IR ---------------------------------------------------------------------------------------------

class IR:
    """One track. Lists are in element order (an element's index is its id):
    patches: tuples in PATCH's field order (coef 48, uv 8, lm 4, texture, lightmap, shine, surface, flags, modes);
    textures: dicts {role, format, width, height, levels: [bytes], palette: bytes | None, name?};
    materials: dicts (IR.md 4); sky: dict (5); starts: dicts {kind, index, pos: [3 floats], dir: [3 floats]};
    provenance: {kind: [source ids]}; native: {file: value} (IR.md 8), raw tuples / dicts / bytes."""

    def __init__(self):
        self.manifest = {}
        self.patches = []
        self.textures = []
        self.materials = []
        self.sky = {"textures": [], "materials": [], "geometry": "none"}
        self.starts = []
        self.provenance = {"patches": [], "textures": [], "materials": [], "starts": []}
        self.native = {}
        # schema 1.1 (IR.md 11); the JSON kinds as their JSON (floats as hex strings), the binary ones as tuples
        self.models = []            # models.json's list
        self.vertices = []          # VERTEX tuples
        self.instances = []         # INSTANCE tuples
        self.colors = b""           # RGBA bytes
        self.collision = {"models": [], "records": []}
        self.cvertices = []         # CVERTEX tuples
        self.cfaces = []            # CFACE tuples
        self.rails = []             # rails.json's list
        self.race = None            # schema 1.2 (IR.md 12): race.json's object, or None (no race data)
        self.race_freestyle = None  # schema 1.10 (IR.md 21): the freestyle world's race chunk (race.json's form plus
                                    # its lane `starts`), or None (the freestyle world takes race.json)
        self.behaviours = None      # schema 1.3 (IR.md 13): behaviours.json's object, or None (no behaviours)
        self.scripts = None         # schema 1.7 (IR.md 18): scripts.json's object, or None (no world scripts)
        self.sounds = None          # schema 1.11 (IR.md 22): sounds.json's object, or None (no sounds)
        self.sound_bank = None      # schema 1.11: sounds.bin's bank (bytes: an EA BNKl version 5 bank)
        self.sound_banks = None     # schema 1.12: sounds_banks.bin (bytes: the crowd and swap banks, sounds.json's
                                    # `banks` gives their offsets), or None
        self.crowds = None          # schema 1.12 (IR.md 23): crowds.json's object, or None
        self.particles = None       # schema 1.15 (IR.md 26): particles.json's object, or None
        self.particle_images = None     # schema 1.15: particles.bin's bytes (the images' RGBA8, PS2 alpha)
        self.screens = None         # schema 1.19 (IR.md 29): screens.json's object (flags, movies, video), or None
        self.screen_frames = None   # schema 1.19: screens.bin's bytes (the video's frames, RGBA5551)
        self.lens = None            # schema 1.29 (IR.md 37): lens.json's object (lights, sprites, image), or None
        self.lens_image = None      # schema 1.29: lens.bin's bytes (the image's RGBA8, PS2 alpha)
        self.crowdboxes = None      # schema 1.52 (IR.md 59): crowdboxes.json's object (the CrowdBox placers), or None

    def has_objects(self):
        return bool(self.models or self.instances or self.collision["models"] or self.collision["records"] or
                    self.rails)


def encode_files(ir):
    """{file name: bytes} of every chunk, canonical."""
    files = {}
    files["patches.bin"] = pack_chunk("patches", PATCH.size, b"".join(PATCH.pack(*p) for p in ir.patches))
    blob, texs = bytearray(), []
    for t in ir.textures:
        e = {"role": t["role"], "format": t["format"], "width": t["width"], "height": t["height"]}
        if t.get("palette") is not None:
            e["palette"] = {"offset": len(blob), "count": len(t["palette"]) // 4}
            blob += t["palette"]
        else:
            e["palette"] = None
        e["levels"] = []
        for lv in t["levels"]:
            e["levels"].append({"offset": len(blob), "size": len(lv)})
            blob += lv
        if t.get("name"):
            e["name"] = t["name"]
        texs.append(e)
    files["textures.json"] = canonical_json({"textures": texs})
    files["textures.bin"] = pack_chunk("blob", 1, bytes(blob))
    files["materials.json"] = canonical_json({"materials": ir.materials})
    files["sky.json"] = canonical_json(ir.sky)
    files["markers.json"] = canonical_json({"starts": [dict(
        {"kind": s["kind"], "index": s["index"], "pos": fvec(s["pos"]), "dir": fvec(s["dir"])},
        **{k: s[k] for k in START_PATHS if k in s}) for s in ir.starts]})
    files["provenance.json"] = canonical_json(ir.provenance)
    nat = ir.native
    if "patches" in nat:
        files["native/patches.bin"] = pack_chunk("native_patch", NATIVE_PATCH.size,
                                                 b"".join(NATIVE_PATCH.pack(*p) for p in nat["patches"]))
    if "textures" in nat:
        files["native/textures.json"] = canonical_json({"textures": nat["textures"]})
    if "materials" in nat:
        files["native/materials.json"] = canonical_json({"materials": nat["materials"]})
    if "sky" in nat:
        files["native/sky.json"] = canonical_json({"blocks": nat["sky"]["blocks"]})
        files["native/sky.bin"] = pack_chunk("blob", 1, nat["sky"]["blob"])
    if "markers" in nat:
        files["native/markers.json"] = canonical_json({"starts": nat["markers"]})
    if ir.has_objects():
        files["models.json"] = canonical_json({"models": ir.models})
        files["vertices.bin"] = pack_chunk("vertices", VERTEX.size, b"".join(VERTEX.pack(*v) for v in ir.vertices))
        files["instances.bin"] = pack_chunk("instances", INSTANCE.size,
                                            b"".join(INSTANCE.pack(*v) for v in ir.instances))
        files["colors.bin"] = pack_chunk("colors", 4, bytes(ir.colors))
        files["collision.json"] = canonical_json(ir.collision)
        files["cvertices.bin"] = pack_chunk("cvertices", CVERTEX.size, b"".join(CVERTEX.pack(*v) for v in ir.cvertices))
        files["cfaces.bin"] = pack_chunk("cfaces", CFACE.size, b"".join(CFACE.pack(*v) for v in ir.cfaces))
        files["rails.json"] = canonical_json({"rails": ir.rails})
    if ir.race is not None:
        files["race.json"] = canonical_json(ir.race)
    if "race" in nat:
        files["native/race.json"] = canonical_json(nat["race"])
    if ir.race_freestyle is not None:
        files["race_freestyle.json"] = canonical_json(ir.race_freestyle)
    if ir.behaviours is not None:
        files["behaviours.json"] = canonical_json(ir.behaviours)
    if ir.scripts is not None:
        files["scripts.json"] = canonical_json(ir.scripts)
    if ir.sounds is not None:
        files["sounds.json"] = canonical_json(ir.sounds)
        files["sounds.bin"] = pack_chunk("blob", 1, bytes(ir.sound_bank or b""))
        if ir.sound_banks:
            files["sounds_banks.bin"] = pack_chunk("blob", 1, bytes(ir.sound_banks))
    if ir.crowds is not None:
        files["crowds.json"] = canonical_json(ir.crowds)
    if ir.particles is not None:
        files["particles.json"] = canonical_json(ir.particles)
        files["particles.bin"] = pack_chunk("blob", 1, bytes(ir.particle_images or b""))
    if ir.screens is not None:
        files["screens.json"] = canonical_json(ir.screens)
        files["screens.bin"] = pack_chunk("blob", 1, bytes(ir.screen_frames or b""))
    if ir.lens is not None:
        files["lens.json"] = canonical_json(ir.lens)
        files["lens.bin"] = pack_chunk("blob", 1, bytes(ir.lens_image or b""))
    if ir.crowdboxes is not None:
        files["crowdboxes.json"] = canonical_json(ir.crowdboxes)
    for key, name in (("models", "models"), ("instances", "instances"), ("collision", "collision"),
                      ("rails", "rails"), ("wscript", "wscript")):
        if key in nat and name in NATIVE_11:
            files["native/%s.json" % name] = canonical_json(nat[key])
    return files


NATIVE_11 = ("models", "instances", "collision", "rails", "wscript")


def _has_16(ir):
    """Whether the IR uses schema 1.6 (IR.md 16): mesh reset volumes (`tris`, `reach`), LapBoost's `lap`,
    TubeEndBoost's `exits` or the lap gate's `marker_left`."""
    vols = (ir.race or {}).get("reset_volumes", [])
    beh = (ir.behaviours or {}).get("behaviours", [])
    return any("tris" in v for v in vols) or any(b.get("lap") or b.get("exits") or "marker_left" in b for b in beh)


def _has_17(ir):
    """Whether the IR uses schema 1.7 (IR.md 18): scripts, a hidden instance, a trigger record or a material flip."""
    return ir.scripts is not None or any(t[21] & IF_HIDDEN for t in ir.instances) or \
        any(r.get("trigger") for r in ir.collision["records"]) or any("flip" in m for m in ir.materials)


def _has_18(ir):
    """Whether the IR uses schema 1.8 (IR.md 19): a patch with `modes` (non-zero)."""
    return any(p[65] for p in ir.patches)


def _has_19(ir):
    """Whether the IR uses schema 1.9 (IR.md 20): hit-only meshes, shatter twins, expire scripts, Cracked."""
    recs = ir.collision["records"]
    beh = (ir.behaviours or {}).get("behaviours", [])
    return any("hits" in r for r in recs) or any(b.get("kind") == "cracked" for b in beh) or \
        any("expire" in b for b in (ir.scripts or {}).get("bindings", [])) or \
        any(t[21] & IF_HIDDEN and (t[19] < 0 or not recs[t[19]].get("trigger")) for t in ir.instances)


def _has_110(ir):
    """Whether the IR uses schema 1.10 (IR.md 21): Showoff's race chunk or a pickup behaviour."""
    return ir.race_freestyle is not None or \
        any(b.get("kind") == "pickup" for b in (ir.behaviours or {}).get("behaviours", []))


def _has_113(ir):
    """Whether the IR uses schema 1.13 (IR.md 24): Showoff's medal thresholds in race_freestyle's rules."""
    return ir.race_freestyle is not None and "medals" in ir.race_freestyle.get("rules", {})


def _has_114(ir):
    """Whether the IR uses schema 1.14 (IR.md 25): a force with Tricky's test (`test`, `world_box`, a mesh's `tris`)."""
    return any(b.get("kind") == "force" and "test" in b for b in (ir.behaviours or {}).get("behaviours", []))


def _has_119(ir):
    """Whether the IR uses schema 1.19 (IR.md 29): the screens chunk, or a `boost` particle row (with its box)."""
    return ir.screens is not None or any(r.get("event") == "boost" for r in (ir.particles or {}).get("instances", []))


def _has_121(ir, m):
    """Whether the IR uses schema 1.21 (IR.md 30): a pickup with an `effect`, or rider rule powerup_keeps_top_speed."""
    return "powerup_keeps_top_speed" in m.get("rider_rules", {}) or \
        any(b.get("kind") == "pickup" and "effect" in b for b in (ir.behaviours or {}).get("behaviours", []))


def _has_117(ir):
    """Whether the IR uses schema 1.17 (IR.md 28): a pickup with Tricky's test (`test`, `world_box`)."""
    return any(b.get("kind") == "pickup" and "test" in b for b in (ir.behaviours or {}).get("behaviours", []))


def _has_124(ir):
    """Whether the IR uses schema 1.24 (IR.md 34): a pickup whose box is on an animated part (`part`)."""
    return any(b.get("kind") == "pickup" and "part" in b for b in (ir.behaviours or {}).get("behaviours", []))


def _has_133(ir):
    """Whether the IR uses schema 1.33 (IR.md 42): a force with `random` or rider rule reset_nearest_path."""
    return "reset_nearest_path" in ir.manifest.get("rider_rules", {}) or any(
        b.get("kind") == "force" and "random" in b for b in (ir.behaviours or {}).get("behaviours", []))


def _has_134(ir):
    """Whether the IR uses schema 1.34 (IR.md 43): rider rule reset_from_rest."""
    return "reset_from_rest" in ir.manifest.get("rider_rules", {})


def _has_142(ir):
    """Whether the IR uses schema 1.42 (IR.md 49): a script call argument that names an IR rail, or rider rule
    response_before_hit_script."""
    return "response_before_hit_script" in ir.manifest.get("rider_rules", {}) or \
        any(isinstance(v, dict) and "rail" in v for sc in (ir.scripts or {}).get("scripts", [])
            for _, args in sc["calls"] for v in args.values())


def _has_143(ir):
    """Whether the IR uses schema 1.43 (IR.md 50): particles.json with box `sounds` or a box with a `trick`."""
    p = ir.particles or {}
    return "sounds" in p or any("trick" in b for b in p.get("boxes", []))


def _has_145(ir):
    """Whether the IR uses schema 1.45 (IR.md 52): a hits "behaviour" record with a wall part."""
    return any(r.get("hits") == "behaviour" and any(p.get("wall") for p in r.get("parts", []))
               for r in ir.collision["records"])


def _has_148(ir):
    """Whether the IR uses schema 1.48 (IR.md 55): a toggle with `rearm` or no actions, or a `countdown`."""
    return any(b.get("kind") == "countdown" or (b.get("kind") == "toggle" and ("rearm" in b or not b.get("actions")))
               for b in (ir.behaviours or {}).get("behaviours", []))


def _has_151(ir):
    """Whether the IR uses schema 1.51 (IR.md 58): rider rule roller_solid_to_rider."""
    return "roller_solid_to_rider" in ir.manifest.get("rider_rules", {})


def _has_149(ir):
    """Whether the IR uses schema 1.49 (IR.md 56): scripts.json with `functions`."""
    return bool((ir.scripts or {}).get("functions"))


def _has_155(ir):
    """Whether the IR uses schema 1.55 (IR.md 62): a sounds emitter placed with `at` (no instance)."""
    return any("at" in e for e in (ir.sounds or {}).get("emitters", []))


def _has_154(ir):
    """Whether the IR uses schema 1.54 (IR.md 61): a `nodes` behaviour."""
    return any(b.get("kind") == "nodes" for b in (ir.behaviours or {}).get("behaviours", []))


def _has_150(ir):
    """Whether the IR uses schema 1.50 (IR.md 57): a countdown step after the gate (`left` < 0)."""
    return any(b.get("kind") == "countdown" and any(x.get("left", 0) < 0 for x in b.get("steps", []))
               for b in (ir.behaviours or {}).get("behaviours", []))


def _has_147(ir):
    """Whether the IR uses schema 1.47 (IR.md 54): sounds.json with `force_hits`."""
    return bool((ir.sounds or {}).get("force_hits"))


def _has_146(ir):
    """Whether the IR uses schema 1.46 (IR.md 53): rider rule start_lane_by_index or moving_ground_board_fx."""
    return bool({"start_lane_by_index", "moving_ground_board_fx"} & set(ir.manifest.get("rider_rules", {})))


def _has_144(ir):
    """Whether the IR uses schema 1.44 (IR.md 51): rider rule ground_motion."""
    return "ground_motion" in ir.manifest.get("rider_rules", {})


def _has_141(ir):
    """Whether the IR uses schema 1.41 (IR.md 48): sky.json with a `draw_distance` or a `patch_pool`."""
    return bool({"draw_distance", "patch_pool"} & set(ir.sky or {}))


def _has_138(ir):
    """Whether the IR uses schema 1.38 (IR.md 47): particles.json with `boxes`, a `snowfall` or `world` rows."""
    p = ir.particles or {}
    return "boxes" in p or "snowfall" in p or any(r.get("event") == "world" for r in p.get("instances", []))


def _has_137(ir):
    """Whether the IR uses schema 1.37 (IR.md 46): a toggle trigger with `speed_min` or `speed_max`."""
    return any(b.get("kind") == "toggle" and any("speed_min" in t or "speed_max" in t for t in b.get("triggers", []))
               for b in (ir.behaviours or {}).get("behaviours", []))


def _has_136(ir):
    """Whether the IR uses schema 1.36 (IR.md 45): sounds.json with `box_hits` or a world `vanish`."""
    so = ir.sounds or {}
    return bool(so.get("box_hits")) or "vanish" in so.get("world", {})


def _has_135(ir):
    """Whether the IR uses schema 1.35 (IR.md 44): a toggle with a `delay` or a `script`."""
    return any(b.get("kind") == "toggle" and ("delay" in b or "script" in b)
               for b in (ir.behaviours or {}).get("behaviours", []))


def _has_132(ir):
    """Whether the IR uses schema 1.32 (IR.md 41): a reset volume with Tricky's sphere test (`test`)."""
    return any("test" in v for v in (ir.race or {}).get("reset_volumes", []))


def patch_modes(p):
    """A patch's event modes (IR.md 19): its `modes`, or every mode for 0 (an IR before 1.8)."""
    return p[65] or MODES_ALL


def write(ir, out):
    """Writes @p ir into directory @p out (created; files the IR does not have are not touched); returns the IR hash."""
    out = Path(out)
    files = encode_files(ir)
    m = dict(ir.manifest)
    m["schema"] = SCHEMA_155 if _has_155(ir) else SCHEMA_154 if _has_154(ir) else \
        SCHEMA_153 if (ir.crowdboxes or {}).get("cars") else SCHEMA_152 if ir.crowdboxes is not None else \
        SCHEMA_151 if _has_151(ir) else SCHEMA_150 if _has_150(ir) else SCHEMA_149 if _has_149(ir) else \
        SCHEMA_148 if _has_148(ir) else SCHEMA_147 if _has_147(ir) else \
        SCHEMA_146 if _has_146(ir) else SCHEMA_145 if _has_145(ir) else SCHEMA_144 if _has_144(ir) else \
        SCHEMA_143 if _has_143(ir) else \
        SCHEMA_142 if _has_142(ir) else SCHEMA_141 if _has_141(ir) else \
        SCHEMA_138 if _has_138(ir) else SCHEMA_137 if _has_137(ir) else SCHEMA_136 if _has_136(ir) else \
        SCHEMA_135 if _has_135(ir) else SCHEMA_134 if _has_134(ir) else \
        SCHEMA_133 if _has_133(ir) else \
        SCHEMA_132 if _has_132(ir) else \
        SCHEMA_130 if any(r.get("report") for r in ir.collision["records"]) else \
        SCHEMA_129 if ir.lens is not None else \
        SCHEMA_124 if _has_124(ir) else \
        SCHEMA_123 if "rail_body_spheres" in m.get("rider_rules", {}) else \
        SCHEMA_122 if "catch_up" in m else \
        SCHEMA_121 if _has_121(ir, m) else \
        SCHEMA_120 if {"reset_in_place", "path_scoring"} & set(m.get("rider_rules", {})) else \
        SCHEMA_119 if _has_119(ir) else SCHEMA_117 if _has_117(ir) else \
        SCHEMA_115 if ir.particles is not None else \
        SCHEMA_114 if _has_114(ir) else \
        SCHEMA_113 if _has_113(ir) else SCHEMA_112 if ir.crowds is not None or ir.sound_banks else \
        SCHEMA_111 if ir.sounds is not None else SCHEMA_110 if _has_110(ir) else \
        SCHEMA_19 if _has_19(ir) else SCHEMA_18 if _has_18(ir) else \
        SCHEMA_17 if _has_17(ir) else SCHEMA_16 if _has_16(ir) else \
        SCHEMA_15 if "clear_colour" in (ir.sky or {}) else SCHEMA_14 if "rider_rules" in m else \
        SCHEMA_13 if "behaviours.json" in files else \
        SCHEMA_12 if "race.json" in files else SCHEMA_11 if any(n in files for n in CHUNKS_11) else SCHEMA
    m["chunks"] = [{"name": n, "kind": CHUNKS[n][0], "class": CHUNKS[n][1], "sha256": sha256(b), "size": len(b)}
                   for n, b in sorted(files.items())]
    m.setdefault("unsupported", [])
    m["unsupported"] = sorted(m["unsupported"], key=lambda u: (u["source"], u["what"]))
    man = canonical_json(m)
    for n, b in files.items():
        p = out / n
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(b)
    (out / "manifest.json").write_bytes(man)
    return sha256(man)


def _load_json(b, what):
    try:
        return json.loads(b.decode("ascii"))
    except (UnicodeDecodeError, ValueError) as e:
        raise IRError("%s: not ASCII JSON (%s)" % (what, e))


def read(d, check_canonical=False):
    """The IR in directory @p d. Checks the chunk table against the files (sha256, size, no unlisted file). With
    @p check_canonical, every file must already be in canonical form."""
    d = Path(d)
    mb = (d / "manifest.json").read_bytes()
    m = _load_json(mb, "manifest.json")
    if not isinstance(m, dict) or not str(m.get("schema", "")).startswith("1."):
        raise IRError("manifest.json: schema is not 1.x")
    listed = {}
    for c in m.get("chunks", []):
        n = c.get("name")
        if n not in CHUNKS:
            raise IRError("manifest.json: unknown chunk %r" % (n,))
        b = (d / n).read_bytes()
        if sha256(b) != c.get("sha256") or len(b) != c.get("size"):
            raise IRError("%s: sha256 or size differs from the manifest" % n)
        if c.get("kind") != CHUNKS[n][0] or c.get("class") != CHUNKS[n][1]:
            raise IRError("%s: kind / class differ from schema 1's" % n)
        listed[n] = b
    present = sorted(str(p.relative_to(d)).replace("\\", "/") for p in d.rglob("*") if p.is_file())
    extra = [p for p in present if p != "manifest.json" and p not in listed]
    if extra:
        raise IRError("files the manifest does not list: %s" % ", ".join(extra))
    for n in REQUIRED:
        if n not in listed:
            raise IRError("missing chunk %s" % n)
    ir = IR()
    ir.manifest = {k: v for k, v in m.items() if k not in ("chunks", "schema")}
    ir.manifest_raw = m
    pd = unpack_chunk(listed["patches.bin"], "patches", PATCH.size)
    ir.patches = [PATCH.unpack_from(pd, i) for i in range(0, len(pd), PATCH.size)]
    blob = unpack_chunk(listed["textures.bin"], "blob", 1)
    for e in _load_json(listed["textures.json"], "textures.json")["textures"]:
        t = {k: e[k] for k in ("role", "format", "width", "height")}
        pal = e.get("palette")
        t["palette"] = None if pal is None else _slice(blob, pal["offset"], pal["count"] * 4, "palette")
        t["levels"] = [_slice(blob, lv["offset"], lv["size"], "level") for lv in e["levels"]]
        if "name" in e:
            t["name"] = e["name"]
        ir.textures.append(t)
    ir.materials = _load_json(listed["materials.json"], "materials.json")["materials"]
    ir.sky = _load_json(listed["sky.json"], "sky.json")
    for s in _load_json(listed["markers.json"], "markers.json")["starts"]:
        st = {"kind": s["kind"], "index": s["index"], "pos": vecf(s["pos"], 3), "dir": vecf(s["dir"], 3)}
        st.update({k: s[k] for k in START_PATHS if k in s})
        ir.starts.append(st)
    ir.provenance = _load_json(listed["provenance.json"], "provenance.json")
    if "native/patches.bin" in listed:
        nd = unpack_chunk(listed["native/patches.bin"], "native_patch", NATIVE_PATCH.size)
        ir.native["patches"] = [NATIVE_PATCH.unpack_from(nd, i) for i in range(0, len(nd), NATIVE_PATCH.size)]
    if "native/textures.json" in listed:
        ir.native["textures"] = _load_json(listed["native/textures.json"], "native/textures.json")["textures"]
    if "native/materials.json" in listed:
        ir.native["materials"] = _load_json(listed["native/materials.json"], "native/materials.json")["materials"]
    if "native/sky.json" in listed:
        ir.native["sky"] = {"blocks": _load_json(listed["native/sky.json"], "native/sky.json")["blocks"],
                            "blob": unpack_chunk(listed.get("native/sky.bin", b""), "blob", 1)}
    if "native/markers.json" in listed:
        ir.native["markers"] = _load_json(listed["native/markers.json"], "native/markers.json")["starts"]
    if "models.json" in listed:
        ir.models = _load_json(listed["models.json"], "models.json")["models"]
        ir.collision = _load_json(listed["collision.json"], "collision.json")
        ir.rails = _load_json(listed["rails.json"], "rails.json")["rails"]
        ir.vertices = _records(listed["vertices.bin"], "vertices", VERTEX)
        ir.instances = _records(listed["instances.bin"], "instances", INSTANCE)
        ir.colors = unpack_chunk(listed["colors.bin"], "colors", 4)
        ir.cvertices = _records(listed["cvertices.bin"], "cvertices", CVERTEX)
        ir.cfaces = _records(listed["cfaces.bin"], "cfaces", CFACE)
    if "race.json" in listed:
        ir.race = _load_json(listed["race.json"], "race.json")
    if "race_freestyle.json" in listed:
        ir.race_freestyle = _load_json(listed["race_freestyle.json"], "race_freestyle.json")
    if "native/race.json" in listed:
        ir.native["race"] = _load_json(listed["native/race.json"], "native/race.json")
    if "behaviours.json" in listed:
        ir.behaviours = _load_json(listed["behaviours.json"], "behaviours.json")
    if "scripts.json" in listed:
        ir.scripts = _load_json(listed["scripts.json"], "scripts.json")
    if "sounds.json" in listed:
        if "sounds.bin" not in listed:
            raise IRError("sounds.json without sounds.bin")
        ir.sounds = _load_json(listed["sounds.json"], "sounds.json")
        ir.sound_bank = unpack_chunk(listed["sounds.bin"], "blob", 1)
        if "sounds_banks.bin" in listed:
            ir.sound_banks = unpack_chunk(listed["sounds_banks.bin"], "blob", 1)
    if "crowds.json" in listed:
        ir.crowds = _load_json(listed["crowds.json"], "crowds.json")
    if "particles.json" in listed:
        if "particles.bin" not in listed:
            raise IRError("particles.json without particles.bin")
        ir.particles = _load_json(listed["particles.json"], "particles.json")
        ir.particle_images = unpack_chunk(listed["particles.bin"], "blob", 1)
    if "screens.json" in listed:
        if "screens.bin" not in listed:
            raise IRError("screens.json without screens.bin")
        ir.screens = _load_json(listed["screens.json"], "screens.json")
        ir.screen_frames = unpack_chunk(listed["screens.bin"], "blob", 1)
    if "lens.json" in listed:
        if "lens.bin" not in listed:
            raise IRError("lens.json without lens.bin")
        ir.lens = _load_json(listed["lens.json"], "lens.json")
        ir.lens_image = unpack_chunk(listed["lens.bin"], "blob", 1)
    if "crowdboxes.json" in listed:
        ir.crowdboxes = _load_json(listed["crowdboxes.json"], "crowdboxes.json")
    for name in NATIVE_11:
        n = "native/%s.json" % name
        if n in listed:
            ir.native[name] = _load_json(listed[n], n)
    if check_canonical:
        files = encode_files(ir)
        for n, b in listed.items():
            if files.get(n) != b:
                raise IRError("%s is not in canonical form" % n)
        m2 = dict(m)
        if canonical_json(m2) != mb:
            raise IRError("manifest.json is not in canonical form")
    return ir


def _records(b, kind, st):
    d = unpack_chunk(b, kind, st.size)
    return [st.unpack_from(d, i) for i in range(0, len(d), st.size)]


def _slice(blob, off, size, what):
    if off < 0 or size < 0 or off + size > len(blob):
        raise IRError("textures.json: a %s outside textures.bin" % what)
    return bytes(blob[off:off + size])


def ir_hash(d):
    return sha256((Path(d) / "manifest.json").read_bytes())


def canon(d):
    """Rewrites directory @p d canonically: JSON floats (numbers) become float32 bits; the chunk table is recomputed."""
    d = Path(d)
    m = _load_json((d / "manifest.json").read_bytes(), "manifest.json")
    for c in m.get("chunks", []):        # an author's edits: refresh the table before reading
        if c.get("name") in CHUNKS and (d / c["name"]).is_file():
            b = (d / c["name"]).read_bytes()
            c["sha256"], c["size"] = sha256(b), len(b)
    (d / "manifest.json").write_bytes((json.dumps(m) + "\n").encode("ascii"))
    ir = read(d)
    return write(ir, d)


def main(argv):
    if len(argv) != 3 or argv[1] not in ("info", "hash", "canon"):
        print(__doc__.split("\n\n")[1])
        return 2
    cmd, d = argv[1], argv[2]
    try:
        if cmd == "hash":
            print(ir_hash(d))
        elif cmd == "canon":
            print(canon(d))
        else:
            ir = read(d)
            m = ir.manifest
            print("%s (%s, %s): schema %s, importer %s %s" % (m.get("slug"), m.get("engine"), m.get("title"),
                  ir.manifest_raw.get("schema"), m.get("importer", {}).get("name"),
                  m.get("importer", {}).get("version")))
            print("patches %d, textures %d (%d light pages), materials %d, starts %d, sky %s, native %s" % (
                len(ir.patches), len(ir.textures), sum(t["role"] == "lightmap" for t in ir.textures),
                len(ir.materials), len(ir.starts), ir.sky.get("geometry"), ",".join(sorted(ir.native)) or "none"))
            print("unsupported %d; IR hash %s" % (len(m.get("unsupported", [])), ir_hash(d)))
    except (IRError, OSError, KeyError, TypeError) as e:
        print("ir: %s" % e, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
