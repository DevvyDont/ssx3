#!/usr/bin/env python3
"""Track import T1: the native compiler. A Track IR (docs/tracks/IR.md) -> an SSX 3 world, <NAME>.BIG with
data/worlds/<name>.sdb and .ssb in retail layout (docs/tracks/FORMAT.md, COMPILER.md).

    python3 -I tools/tracks/compile.py IR_DIR --out MOUNT [--name ENGINE] [--modes MODES] [--course SECTION]
            [--sky SECTION] [--report FILE.json] [--no-validate]

It writes MOUNT/DATA/WORLDS/<NAME>.BIG (two members, as tools/tracks/repack.py's worlds) and prints the budget report,
the sha256 of the outputs, the sim id and the full id. The world has two sections and the shared table:
  - section 0, the course, named after a retail event section of the event's kind (T0.md 8.3: race ARA1, slopestyle
    ASS1, big air ABA1, half pipe BHP1), so location 22's row binds its BE id (0, 5, 8, 11: below 22, so
    cAI::swaploadInjectedPathFile accepts its path file); its global page holds the materials, the patches, the path
    file (type 14: a synthetic AI and track path, the start points) and an empty world-script block (type 16,
    the skies' 92 zero bytes);
  - section 1, the sky (ASKY by default; the 16 KB pool), with the sky's materials and its native model / instance /
    lights when the IR carries them;
  - the shared textures (RID section 0xFF): images and light pages numbered from 0 in IR order (bound texture ids:
    images 0..N-1, light pages N..N+M-1), stored in the global page of every section that uses them, so they stay
    resident while the sections live (no tree page, nothing streams).
Each section is one BSP node and one hull (its global page). RIDs are dense from 0 per section and type. Pages are
cut into 0x8000-byte CBXS / CEND chunks of one literal-only RefPack stream each (repack.py's encoder). The same IR
gives the same bytes on every machine: standard library, no clock, no host maths beyond + - * / sqrt.
The world serves the event modes MODES (a comma list of freeride, race, freestyle; default the manifest's
`event.modes`): an instance, a rail or a patch (IR 1.8) is left out unless its `modes` share a bit with them. SSX
3's own way to hide an object per event is a world script (HideInstanceFunc, include/object/hidenode.h), which
cannot hide a patch (notes/tracks/RECON_MODES.md 8), so a track whose objects differ by mode compiles one world
per mode under its own name (COMPILER.md 7.6: <ENGINE>_F free ride, <ENGINE>_R race, <ENGINE>_S freestyle, which
pc/tracks/devtrack.cpp picks by the event's game mode).
The output is game data when the IR came from a disc: it goes to a gitignored folder or scratch, never into git.
"""
import argparse
import copy
import hashlib
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))    # -I leaves the script's folder out of sys.path
import ir as I  # noqa: E402
import objects as O  # noqa: E402
import objmap as OM  # noqa: E402
import paths as P  # noqa: E402
import ptcmember as PTC  # noqa: E402
import repack as R  # noqa: E402
import sdb as S  # noqa: E402
import shape  # noqa: E402
import sndmember as SND  # noqa: E402
import wscript as W  # noqa: E402

COMPILER_VERSION = 68   # bumped when the output for the same IR changes (2: T2's objects, IR 1.1; 3: instances
                        # left out by mode; 4: IR 1.2's race chunk: paths, radar, camera, reset volumes; the reset
                        # patch flag 0x02; 5: an AI path of weight 0 takes no difficulty bit, T4A; 6: a
                        # collision carrier per collide model for imported instances, T6A; 7: IR 1.3's behaviours
                        # in the behaviour member, version 2: forces, toggles, the lap gate, T5A (listed, the value
                        # stayed 6); 8: IR 1.4's rider rules: patch flag 0x20, the behaviour member's version 3
                        # rules word, T5B; 9: IR 1.5's sky clear colour in the sky member, R4; 10: IR 1.6: the
                        # behaviour member's version 4 (mesh reset volumes, LapBoost / TubeEndBoost data, the lap
                        # marker), T5C; 11: a hint-free box record under a drawn instance is drawn (InitFlags
                        # 0x210000), R2A2A; 12: IR 1.7's world scripts in the type-16 file, hidden triggers, material
                        # flip tables, animated instances carry their own collision, R2A2B; 13: IR 1.8's patch
                        # modes: a patch outside the world's modes is left out, the rest renumbered, R3; 14: IR 1.9:
                        # hit meshes (flag 2 / 0 surfaces), expire bindings, MakeDead on the drawn instance and its
                        # carrier, the behaviour member's version 5 (Cracked panes), R2B; 15: IR 1.10: a freestyle
                        # world takes race_freestyle (Showoff's paths, lanes, checkpoints, the lap marker), the
                        # behaviour member's version 6 (pickups, Showoff's clock), T5F)
                        # 16: IR 1.11's sounds: the .snd and .bnk members, script PlayAudio, R2C / R2C2
                        # 17: IR 1.12: the .snd's ambient emitters (version 2), the .cbk crowd bank, the .swp
                        # swap banks, the .crw crowds (R2D)
                        # 18: IR 1.13: the behaviour member's version 7, Showoff's medal thresholds (T5F4)
                        # 19: IR 1.14: a force's Tricky test, world box and triangles (.beh version 8, R2E)
                        # 20: IR 1.15: the .ptc particle member, the scripts' PlayAudio fires (R2F)
                        # 22: IR 1.17: a pickup's Tricky test and world box (.beh version 11, R2G)
                        # 24: IR 1.19: the .scn member (flags, the jumbotron), the .ptc's version 2 (boost rows'
                        # boxes, R2H)
                        # 25: IR 1.20: the rules word's BEH_RULE_RESET_AHEAD and BEH_RULE_PATH_WEIGHTS (rider_rules
                        # reset_in_place / path_scoring false), the AI paths' weights in their attributes, R4
                        # 26: IR 1.21: the speed and trick boosts as pickups (.beh version 12: BEH_PICKUP_SPEED /
                        # _TRICK, the rules word's BEH_RULE_POWERUP_TOP_SPEED), the .ptc's version 3 (no boxes), R5
                        # 27: IR 1.22: the manifest's catch_up: the rules word's BEH_RULE_CATCHUP and the behaviour
                        # member's version 13 (the course's early distance and offset), R4C
                        # 28: IR 1.23: rider_rules rail_body_spheres false: the rules word's
                        # BEH_RULE_RAIL_BOARD_SPHERES, the behaviour member's version 14, R4D
                        # 31 (29 / 30 left unused): IR 1.24: a pickup's box on its animated part (the
                        # behaviour member's version 15: part, part box, spin box; T5F6); a box trigger's
                        # surfaces one per model node (COMPILER.md 31)
                        # 32: a hidden instance is never drawn: its record (or the none record it takes) has no
                        # InitFlags bit 16 (the shatter twins drew over their panes: T5F6B, COMPILER.md 32)
                        # 37: IR 1.29's lens chunk as the .lfx member (Tricky's per-light LensFX: R2K, COMPILER.md 34)
                        # 38: a record's `report` adds surface flag 2 to its walls and ride surfaces (IR 1.30;
                        # T5F9, COMPILER.md 35); an expire script after a collide MakeDebounce on the hit carrier;
                        # a carrier's nodes at its drawn model's mesh nodes (Tricky's placement: T5F10, COMPILER.md 35)
                        # 39: a box record's one surface on each model node (the balloons' hits: T5F11,
                        # COMPILER.md 36)
                        # 40: an animated instance's own record in its model's node order, its box over its
                        # poses (the kickers you rode through: T5F12, COMPILER.md 37)
                        # 42: the behaviour member 16, a reset volume's test, sides and object box (IR 1.32:
                        # Tricky's sphere tests of its reset objects; T5F15, COMPILER.md 38)
                        # 43: the behaviour member 17: a force's BEH_RANDOM (IR 1.33: SSX 2000's RandomBoost, its
                        # second direction in the extra words), the rules word's BEH_RULE_RESET_OWN_PATH (rider_rules
                        # reset_nearest_path false; T7D, COMPILER.md 39)
                        # 44: the rules word's BEH_RULE_RESET_MOVING (IR 1.34 rider_rules reset_from_rest false: SSX
                        # 2000's 30 km/h reset start; T7E, COMPILER.md 40); the per-mesh nodes of SSX 2000's animated
                        # models come from the IR (importer 5), no compiler change for them
                        # 45: the behaviour member 18, a toggle target's f32 delay and start script (IR 1.35: SSX
                        # 2000's waits before a State 2, the applied effect's animation; T7F, COMPILER.md 41)
                        # 46: the .snd member's version 3 (IR 1.36: SSX 2000's box hits and world vanish; T7H,
                        # COMPILER.md 42); other worlds' members unchanged
                        # 47: the behaviour member 19, a toggle trigger's f32 speed_min / speed_max (IR 1.37: SSX
                        # 2000's rider speed test; T7H, COMPILER.md 43); other worlds' members unchanged
                        # 48: the .ptc member's version 4 (IR 1.38: SSX 2000's trigger boxes and snowfall; T7P,
                        # COMPILER.md 44); other worlds' members unchanged
                        # 49: an AddRoller target keeps its own collision (ROLL_CALLS; T7I, COMPILER.md 45); worlds
                        # with no AddRoller unchanged
                        # 50: the .ptc version 4's world fires (IR 1.38 `world` rows: SSX 2000's undrawn objects'
                        # start emitters; T7P 2, COMPILER.md 44; 49: T7I's)
                        # 51: the sky member's version 2, the camera's draw distance and the patch pool (IR 1.41:
                        # SSX 2000's course far, its world pass; T7N, COMPILER.md 46); worlds without them keep
                        # version 1 or no member
                        # 52: a script argument naming an IR rail becomes its compiled spline (IR 1.42: SSX 2000's
                        # SplinePath as AddMultiSpline; T7Q, COMPILER.md 47); worlds without one unchanged
                        # 53: the behaviour member 21, the rules word's BEH_RULE_PASS_CHECKPOINTS (a Slopestyle lap
                        # world's gates past cPathSys' 6: one pass in the path file; T7T, COMPILER.md 48); the .ptc
                        # member's version 5 (SSX 2000's TrickTrigger boxes and box sounds; T7T); other worlds unchanged
                        # 54: a hidden instance with its own collision keeps it without InitFlags' drawn bit (SSX 2000's
                        # posed undrawn solids: Mesa's bridge deck); the behaviour member 22, the rules word's
                        # BEH_RULE_STILL_GROUND (rider rule ground_motion, IR 1.44; TF, COMPILER.md 49); Tricky's
                        # worlds unchanged
                        # 55: a hit record's wall parts (IR 1.45: SSX 2000's solid Cracked panes) as walls with
                        # their bounce and grip (CONTACT_SURFACE | 1); TF2, COMPILER.md 50; Tricky's worlds unchanged
                        # 56: the behaviour member 23, the rules word's BEH_RULE_START_CENTRED and
                        # BEH_RULE_MOVING_GROUND_NO_FX (rider rules start_lane_by_index, moving_ground_board_fx, IR
                        # 1.46; TS, COMPILER.md 51); SSX 2000's worlds unchanged
                        # 57: a lap course's radar counts every pass (its length and the laps' nodes; MX,
                        # COMPILER.md 52): Tokyo Megaplex's worlds, SSX 2000's Megaplex
                        # 58: the sound member's version 4: IR 1.47's force hits (Tricky's boost volumes' hit
                        # sounds; MX2, COMPILER.md 53): Tokyo Megaplex's and Merqury City's worlds
                        # 59: the behaviour member's version 24: IR 1.48's toggle rearm and countdown steps (SSX
                        # 2000's buttons and start lights; round OM, COMPILER.md 54)
                        # 60: IR 1.49's global functions (the countdown's StartlightBegin / StartgateOpen) as a
                        # global script of section 0 (TK, COMPILER.md 55): the Tricky worlds with start lights
                        # 61: the behaviour member's version 26: IR 1.50's countdown steps after the gate (SSX 2000's
                        # start lights off; round OM2, COMPILER.md 56)
                        # 62: the behaviour member's version 25: the rules word's BEH_RULE_ROLLER_PASSES (IR 1.51's
                        # roller_solid_to_rider false; TK, COMPILER.md 57): the Tricky worlds
                        # 63: IR 1.52's crowdboxes as the .ogc member (SSX 2000's CrowdBox stands: pc/tracks/
                        # ogcrowds.cpp; round OM3, COMPILER.md 58)
                        # 64: the .ogc member's version 2: IR 1.53's cars (SSX 2000's leader-following car, Megaplex's
                        # crowd ferris wheel: pc/tracks/ogcrowds.cpp; round OM4, COMPILER.md 59)
                        # 65: the behaviour member's version 27: IR 1.54's effect nodes and ops (SSX 2000's conveyors:
                        # pc/tracks/machines.cpp; round OM5, COMPILER.md 60)
                        # 66: an animated instance with one mesh node and a split collision part keeps its own
                        # collision on a model with a node per part (own_split, split_model: SSX 2000's Megaplex
                        # pillars, Merqury's gargoyles; round MB, COMPILER.md 61); other worlds unchanged
                        # 67: a script call of a function with no InstId field (Rail) names no instance: emitted
                        # once, on the bound one (round AK2, COMPILER.md 62); no world before had one
                        # 68: a sounds emitter with IR 1.55's `at` (no instance) is written with handle 0xFFFFFFFF
                        # and its world position as the offset, in every mode (round PF1, COMPILER.md 63); IRs
                        # without one compile as before
PTC_MARK = 0x40000000   # a script PlayAudio's SoundId bit naming a particle fire (IR.md 26)
HOST_INSTANCES = 256    # the instance records the host's pool holds on an imported track (pc/tracks/pools.cpp
                        # kHostInstances; SSX 3's 64): an AddSpline takes 1, an AddMultiSpline NumModels
                        # (COMPILER.md 47)
SIM_ABI = 1             # the runtime sim-ABI version the ids are made for (PLAN 6); the exe's constant comes with the
                        # track registry (T8); until then this number stands for the fork's engine + pc/tracks
COURSE_OF = {"race": "ARA1", "slopestyle": "ASS1", "bigair": "ABA1", "halfpipe": "BHP1"}
COURSE_BE = {"ARA1": 0, "BRA2": 1, "CRA3": 2, "DRA4": 3, "ERA5": 4, "ASS1": 5, "DSS2": 6, "ESS3": 7, "ABA1": 8,
             "CBA2": 9, "EBA3": 10, "BHP1": 11, "CHP2": 12, "EHP3": 13}
KIND_BE = {"race": range(0, 5), "slopestyle": range(5, 8), "bigair": range(8, 11), "halfpipe": range(11, 14)}
SKIES = ("ASKY", "BSKY", "CSKY", "DSKY", "ESKY")
T_MAT, T_PATCH, T_MODEL, T_INST, T_LIGHT, T_IMAGE, T_LPAGE, T_PATH, T_WSCRIPT = 0, 1, 2, 3, 6, 9, 10, 14, 16
T_SPLINE, T_COLLIDE = 8, 12
T_CAMERA, T_RADAR = 17, 21
WS_HEAD12 = "001000000038000000000000"     # the world-script file's first 12 bytes on the disc (cookie 0x1000, ...)
MODE_BITS = {"freeride": 1, "race": 2, "freestyle": 4}
PAGE_ORDER = (9, 10, 0, 6, 7, 2, 3, 4, 5, 1, 8, 12, 11, 13, 15, 17, 20, 14, 16, 18, 21, 22)   # retail's page order
RENDER_TYPES = (4, 5, 6, 7, 9, 10, 13, 17, 20, 21)  # left out of the sim id (PLAN 6): particles, lights, textures,
                                                    # audio, the camera file and the HUD's radar
COOKIE = b"\x00\x38\x00\x01"                     # tStreamDataHeader::m_cCookie as on the disc
BIG_TRAILER = b"L231\0\0\0\0"                   # the directory trailer of the disc's bigs
WSCRIPT_EMPTY = bytes(92)                       # the skies' type-16 block: dropped by its cookie (no world scripts)
PATH_HEADER = b"iiii"                           # the path file's header word, as ARA1's
POOL_BLOCK = {"course": 0x20000, "sky": 0x4000}     # cWorldMemoryMan block sizes (FORMAT.md 8)
POOL_COUNT = {"course": 96, "sky": 8}               # the host's pools (pc/tracks/pools.cpp, D14)
POOL_WARN = 64
BIND_IDS = 1500                                     # bound texture ids 0..1499 (FORMAT.md 5, 8)
HEAP = 48 << 20
ALIGN = 16                                          # [I] the stream allocation's alignment


class CompileError(Exception):
    pass


# ---- the patch record ---------------------------------------------------------------------------------------------

def eval_patch(c, s, t):
    """P(s, t) in float64 from the IR coefficients (IR.md 2)."""
    out = [0.0, 0.0, 0.0]
    ts = (t * t * t, t * t, t, 1.0)
    ss = (s * s * s, s * s, s, 1.0)
    for a in range(4):
        for k in range(4):
            w = ts[a] * ss[k]
            base = (a * 4 + k) * 3
            out[0] += c[base] * w
            out[1] += c[base + 1] * w
            out[2] += c[base + 2] * w
    return out


BEZIER = ((0.0, 0.0, 0.0, 1.0), (0.0, 0.0, 1.0 / 3.0, 1.0), (0.0, 1.0 / 3.0, 2.0 / 3.0, 1.0), (1.0, 1.0, 1.0, 1.0))


def control_points(c):
    """The 16 Bezier control points of a patch (float64): a cubic c3 u^3 + c2 u^2 + c1 u + c0 has the control values
    c0, c0 + c1/3, c0 + 2 c1/3 + c2/3, c0 + c1 + c2 + c3 (BEZIER's rows over (c3, c2, c1, c0)), on t and on s."""
    out = []
    for i in range(4):
        for j in range(4):
            p = [0.0, 0.0, 0.0]
            for a in range(4):
                wa = BEZIER[i][a]
                if not wa:
                    continue
                for k in range(4):
                    w = wa * BEZIER[j][k]
                    if w:
                        base = (a * 4 + k) * 3
                        p[0] += c[base] * w
                        p[1] += c[base + 1] * w
                        p[2] += c[base + 2] * w
            out.append(p)
    return out


def derived_bounds(c):
    """(sphere (cx, cy, cz, r), box (min3 + max3), corners (12)) of a patch, as EA's tool made them (checked on ARA1,
    COMPILER.md): the box of the Bezier control points (it holds the surface: the convex hull property), the sphere
    about the box's centre through the farthest control point; the corners P(0,0), P(0,1), P(1,0), P(1,1). float64,
    rounded to float32 once."""
    pts = control_points(c)
    lo = [min(p[k] for p in pts) for k in range(3)]
    hi = [max(p[k] for p in pts) for k in range(3)]
    f = I.f32
    box = [f(x) for x in lo + hi]
    ctr = [(box[k] + box[3 + k]) * 0.5 for k in range(3)]
    r = math.sqrt(max(sum((p[k] - ctr[k]) ** 2 for k in range(3)) for p in pts))
    corners = []
    for s, t in ((0, 0), (0, 1), (1, 0), (1, 1)):
        corners += eval_patch(c, float(s), float(t))
    return [f(x) for x in ctr] + [f(r)], box, [f(x) for x in corners]


def patch_iflags(p):
    """m_iFlags from the neutral flags: layers base (1) and lightmap (5), shine (6) with its 0x600000 passes."""
    shine = p[62] >= 0
    pf = p[64]
    v = 0x29 | (0x180 | 0x600000 if shine else 0)
    v |= (0x80000 if pf & I.PF_CLAMP_U else 0) | (0x100000 if pf & I.PF_CLAMP_V else 0)
    v |= 0x800000 if pf & I.PF_SPARKLE else 0
    return v


PATCH_NO_VERTICAL_LOSS = 0x20   # m_sSurfaceFlags: a vertical take-off keeps its speed (cRider::applyJumpPop; SSX 3's
                                # superpipes carry it, RECON_U.md 1.4.1)


def no_vertical_loss(ir):
    """Whether the source game has no vertical take-off loss (manifest rider_rules.vertical_takeoff_loss false): every
    patch then carries PATCH_NO_VERTICAL_LOSS, SSX 3's own flag (COMPILER.md 12.1)."""
    return ir.manifest.get("rider_rules", {}).get("vertical_takeoff_loss", True) is False


def encode_patch(p, nat, rid, section, hull, img_id, lpg_id, stats, extra_sflags=0):
    """One patch record; @p extra_sflags is or-ed into m_sSurfaceFlags (PATCH_NO_VERTICAL_LOSS)."""
    coef, uv, lm = p[0:48], p[48:56], p[56:60]
    tex, lmap, shine, surf, pf = p[60], p[61], p[62], p[63], p[64]
    sph, box, corners = derived_bounds(coef)
    if nat is not None:
        head, sflags, _, *rest = nat
        nsph, nbox, ncorn, tail = list(rest[0:4]), list(rest[4:10]), list(rest[10:22]), rest[22]
        stats["sphere"] += _bits(nsph) == _bits(sph)
        stats["box"] += _bits(nbox) == _bits(box)
        stats["corners"] += _bits(ncorn) == _bits(corners)
        stats["near"] += max(abs(x - y) for x, y in zip(nsph + nbox + ncorn, sph + box + corners)) < 1.0
        sph, box, corners = nsph, nbox, ncorn
        sflags = (sflags & ~3) | (1 if pf & I.PF_COLLIDE else 0) | (2 if pf & I.PF_RESET else 0)
    else:
        head, tail = bytes(8), b"\xff" * 6 + bytes(4)
        sflags = (0x9 if pf & I.PF_COLLIDE else 0x8) | (2 if pf & I.PF_RESET else 0)    # 0x02: contact resets
    sflags |= extra_sflags
    out = bytearray(0x1B0)
    out[0:8] = head
    struct.pack_into("<hHi", out, 8, surf, sflags, patch_iflags(p))
    struct.pack_into("<4f", out, 0x10, *lm)
    struct.pack_into("<8f", out, 0x20, *uv)
    struct.pack_into("<64f", out, 0x40, *[x for i in range(16) for x in coef[3 * i:3 * i + 3] + (1.0,)])
    struct.pack_into("<4f", out, 0x140, *sph)
    struct.pack_into("<IBBh", out, 0x150, rid, 0, section, hull)
    struct.pack_into("<6f", out, 0x158, *box)
    struct.pack_into("<12f", out, 0x170, *corners)
    struct.pack_into("<3h", out, 0x1A0, img_id[tex], lpg_id[lmap] if lmap >= 0 else -1,
                     img_id[shine] if shine >= 0 else -1)
    out[0x1A6:0x1B0] = tail
    return bytes(out)


def _bits(v):
    return struct.pack("<%df" % len(v), *v)


def material_flags(m):
    blend = {"opaque": 0, "cutout": 0x20000, "translucent": 0x40000}[m["blend"]]
    return 0x10001 | blend | (0x80000 if m["clamp_u"] else 0) | (0x100000 if m["clamp_v"] else 0) | \
        (0x200030 if m["reflect"] else 0)


def encode_material(m, nat, img_id):
    tex0 = img_id[m["texture"]] if m["texture"] >= 0 else -1
    tex1 = img_id[m["texture2"]] if m["texture2"] >= 0 else -1
    if nat:
        return struct.pack("<hhIII", tex0, tex1, nat["word4"], nat["word8"], nat["flags"]) + bytes.fromhex(nat["tail"])
    if m.get("flip"):
        # IR 1.7: a texture-flip table follows the record (cChunkResolve::resolveMaterial points +0x10 at it when the
        # word is not -1): the count, then one int per frame whose low half is the texture id (cTexFlipModifier's
        # setupTexFlip / setupMaterialRecords)
        fl = m["flip"]
        return struct.pack("<hhIIIi", tex0, tex1, 0xFFFF, 0, material_flags(m), 0) + \
            struct.pack("<i%di" % len(fl), len(fl), *[img_id[x] for x in fl])
    return struct.pack("<hhIIIi", tex0, tex1, 0xFFFF, 0, material_flags(m), -1)


PATH_LEN = 10000.0      # cm: the synthetic paths' length


def one_path(extras, pos, d):
    """A serialized cPath (cPath::initPath, asm; the layout read on ARA1's file, COMPILER.md): a count of tagged extras
    (code, size, data), the node and event counts, three vectors (as ARA1's: the start, the end, the start again),
    the nodes (a direction and a distance along the path, 16 bytes each), no events."""
    out = struct.pack("<i", len(extras)) + b"".join(struct.pack("<ii", c, len(x)) + x for c, x in extras)
    end = [pos[k] + d[k] * PATH_LEN for k in range(3)]
    out += struct.pack("<ii", 2, 0) + struct.pack("<9f", *pos, *end, *pos)
    return out + struct.pack("<4f", *d, 10.0) + struct.pack("<4f", *d, PATH_LEN)


def encode_paths(starts, nat):
    """A path file (type 14, cPathSys::resolvePaths): the header word; one AI path and one track path, 100 m straight
    from the free-ride start along its direction (the engine faults while loading with no AI path or no track path:
    T1A's bisection, COMPILER.md; T3 replaces them with the track's own paths); no checkpoints; the start points
    (FORMAT.md 7): lane -> type 1 (the file's UID 0), arg = the lane; freeride -> type 2 (UID 1), arg 1; spawn ->
    type 2, arg = its index; every start on path 0."""
    fr = [s for s in starts if s["kind"] == "freeride"]
    if len(fr) != 1:
        raise CompileError("the path file needs exactly one freeride start")
    pos, d = list(fr[0]["pos"]), list(fr[0]["dir"])
    n = math.sqrt(sum(x * x for x in d))
    if not n:
        raise CompileError("the freeride start has no direction")
    d = [I.f32(x / n) for x in d]
    recs = []
    for i, s in enumerate(starts):
        if s["kind"] == "lane":
            uid, arg = 0, s["index"]
        elif s["kind"] == "freeride":
            uid, arg = 1, 1
        else:
            if s["index"] == 1:
                raise CompileError("start %d: a spawn may not take index 1 (free ride's start point on SSX 3)" % i)
            uid, arg = 1, s["index"]
        recs.append(struct.pack("<ii6fii", arg, uid, *s["pos"], *s["dir"], 0, 0))
    ai = one_path([(100, struct.pack("<i", 0)), (101, struct.pack("<i", 1))], pos, d)
    track = one_path([(0, struct.pack("<f", PATH_LEN))], pos, d)
    return PATH_HEADER + struct.pack("<i", 1) + ai + struct.pack("<i", 1) + track + struct.pack("<i", 0) + \
        struct.pack("<i", len(recs)) + b"".join(recs)


def race_blocks(ir):
    """The course's race blocks (COMPILER.md 8): the path file (type 14) from the race chunk (IR 1.2; else T1's
    synthetic one), the radar (type 21: the native one, else built along the track paths from lane 0's to the
    finish) and the camera file (type 17: native only)."""
    if ir.race is None:
        return [(T_PATH, 0, encode_paths(ir.starts, ir.native.get("markers")))]
    nat = ir.native.get("race") or {}
    weights = ir.manifest.get("rider_rules", {}).get("path_scoring", True) is False
    out = [(T_PATH, 0, P.encode_paths(P.path_file(ir.race, ir.starts, nat, weights)))]
    if "radar" in nat:
        out.append((T_RADAR, 0, bytes.fromhex(nat["radar"])))
    elif ir.race["track_paths"]:
        lane0 = [s for s in ir.starts if s["kind"] == "lane" and s["index"] == 0] or ir.starts
        chain = P.main_chain(ir.race, lane0[0].get("track_path", 0))
        gate = [b for b in (ir.behaviours or {}).get("behaviours", []) if b["kind"] == "lap_gate"]
        passes = gate[0]["passes"] if gate else 1
        if passes > 1:      # a lap course: the radar counts every pass from the start (round MX, COMPILER.md 52)
            tps = ir.race["track_paths"]
            top = max(range(len(tps)), key=lambda k: I.hexf(tps[k]["distance_left"]))
            first, left = P.start_left(ir.race, [I.hexf(x) if isinstance(x, str) else x for x in lane0[0]["pos"]],
                                       lane0[0].get("track_path", 0))
            radar = P.build_radar(ir.race, P.main_chain(ir.race, first), passes, lap_length(ir.race),
                                  P.main_chain(ir.race, top), left)
        else:
            radar = P.build_radar(ir.race, chain)
        out.append((T_RADAR, 0, P.encode_radar(radar)))
    if "camera" in nat:
        out.append((T_CAMERA, 0, bytes.fromhex(nat["camera"])))
    return out


BEH_MAGIC, BEH_VERSION = b"PCTB", 27
BEH_NODE_KINDS = {"counter": 1, "boost": 2, "delta": 3, "anim": 4, "timer": 5}    # v27: a node's kind
BEH_NODE_ALIVE, BEH_NODE_ONCE = 1, 2    # v27: a node's flags: there at the start (a Boost its own hit makes), once
BEH_OPS = {"make": 1, "signal": 2, "stop": 3, "arm": 4, "script": 5, "wait": 6}  # v27: an op's type
BEH_HEADER = struct.Struct("<4s18I")    # magic, version, resets, forces, triggers, targets, lap passes, lap length,
                                        # rider rules, lap marker (distance left, cm), triangles, Cracked panes (v5),
                                        # pickups, Showoff's clock (1/100 s, 0 none) (v6), Showoff's medals' least
                                        # scores: gold, silver, bronze (points; 0 0 0 none) (v7), the catch-up's
                                        # early distance and offset (f32 cm; 0 0 none) (v13)
BEH_PICKUP_DEAD = 1                     # a pickup's flags: its hit makes it dead (hidden, no collision)
BEH_PICKUP_SPEED, BEH_PICKUP_TRICK = 2, 4   # a pickup's flags (v12): its effect, Tricky's speed boost (record 17) or
                                        # trick boost (18), the value its time in s; neither: the trick multiplier
BEH_PICKUP_EFFECT = {"trick_multiplier": 0, "speed_boost": BEH_PICKUP_SPEED, "trick_boost": BEH_PICKUP_TRICK}
BEH_RULE_NO_TAKEOFF_DAMPING = 1         # the rules word: no early take-off damping (hook takeoff_damping)
BEH_RULE_RESET_AHEAD = 2                # the rules word: Tricky's reset placement (hooks track_reset_begin / _path)
BEH_RULE_PATH_WEIGHTS = 4               # the rules word: Tricky's path switch by distance, weight (track_path_switch)
BEH_RULE_POWERUP_TOP_SPEED = 8          # the rules word: a speed power-up's top speed is a full boost's (v12;
                                        # track_powerup_speed)
BEH_RULE_CATCHUP = 16                   # the rules word: Tricky's catch-up (hook track_warp; manifest catch_up; v13)
BEH_RULE_RAIL_BOARD_SPHERES = 1 << 17   # the rules word: a railslide meets objects with the board spheres (mask 3;
                                        # hook track_rail_spheres; rider_rules rail_body_spheres false; v14)
BEH_RULE_RESET_MOVING = 1 << 19         # the rules word: a reset rider resumes at 833.33 cm/s along its AI path (SSX
                                        # 2000's 0x1071f0, gp-32432; hook track_reset_end; reset_from_rest false; v17)
BEH_RULE_RESET_OWN_PATH = 1 << 18       # the rules word: a reset keeps the rider's own AI path at its own position (SSX
                                        # 2000's 0x1071f0; hook track_reset_path; reset_nearest_path false; v17)
BEH_RULE_HIT_SCRIPT_FIRST = 1 << 20     # the rules word: a rider's object contact runs the collide script before the
                                        # response, a soft contact reacts to its rebound (SSX 2000's 0x10f6cc,
                                        # 0x110cb0; hook object_hit; response_before_hit_script false; v20)
BEH_RULE_PASS_CHECKPOINTS = 1 << 21     # the rules word: the path file holds the last pass's checkpoints and each
                                        # counts on every pass of the lap gate (a Slopestyle lap world over
                                        # cPathSys' 6: mode_view; pc/tracks/race.cpp PassCheckpoints; v21)
BEH_RULE_STILL_GROUND = 1 << 22         # the rules word: a ground contact with an animated mesh carries none of its
                                        # motion (SSX 2000's contact record 0x21f528; hook anim_ground_still;
                                        # ground_motion false; v22)
BEH_RULE_START_CENTRED = 1 << 23        # the rules word: rider i of n starts on the type-1 start point i + (6 - n)
                                        # / 2 (Tricky's 0x1112f4; start_lane_by_index false; pc/tracks
                                        # PcTracksStartLane; v23)
BEH_RULE_MOVING_GROUND_NO_FX = 1 << 24  # the rules word: a ground contact with a ride surface on an animated mesh
                                        # lays no board trail, wake or spray (Tricky's contact type 2, 0x25c5a0;
                                        # moving_ground_board_fx false; hook board_fx_off; v23)
BEH_RULE_ROLLER_PASSES = 1 << 25        # the rules word: a rolling object (a collide script's AddRoller) leaves the
                                        # riders' collision once rolling (Tricky's 0x13d6c0, 0x125290; hook object_hit;
                                        # roller_solid_to_rider false; v25, 24's layout)
BEH_RANDOM = 16                         # a force's flag (v17): SSX 2000's RandomBoost, its second direction in
                                        # extra[0..2]
BEH_FLAT, BEH_SNAP, BEH_LAP, BEH_TUBE_END = 1, 2, 4, 8  # a force's flags: no horizontal motion; a target height;
                                        # Tricky's LapBoost; Tricky's TubeEndBoost
BEH_HIDE, BEH_NO_COLLISION, BEH_ANIM = 1, 2, 4    # a toggle target's actions (anim: IR 1.7, a scripted door)
BEH_NONE = 0xFFFFFFFF                   # a reset volume no toggle turns off
BEH_TESTS = {None: 0, "sphere_box": 1, "sphere_mesh": 2, "bounds": 3}  # a force's test (v8): 0 the rider's position in
                                        # the box (an IR before 1.14); Tricky's: sphere vs box, sphere vs mesh, the
                                        # world boxes alone (COMPILER.md 22)


def _box_words(v):
    return [int(x, 16) for x in v["centre"] + v["axes"][0] + v["axes"][1] + v["axes"][2]]


def lap_length(race):
    """The distance one lap adds (cm): the jump in distance left where the course wraps, from the end of the track
    path with the least distance left at its end to the start of the one with the most at its start (Megaplex: the
    end of line 1, in the tube, to the start of line 0, at the top)."""
    paths = race["track_paths"]
    ln = lambda p: sum(I.hexf(n[3]) for n in p["nodes"])
    top = max(I.hexf(p["distance_left"]) for p in paths)
    end = min(I.hexf(p["distance_left"]) - ln(p) for p in paths)
    return top - end


SKY_MAGIC, SKY_VERSION, SKY_VERSION_FAR = b"PCTS", 1, 2
SKY_MEMBER = struct.Struct("<4sII4B")   # magic, version, flags, the clear colour's r, g, b, 0 (pc/tracks/sky.cpp)
SKY_V2 = struct.Struct("<fI")          # version 2: + the draw distance (cm; 0 none), the patch pool (0 none)
SKY_CLEAR = 1                           # flags: the frame clears to the colour, not SSX 3's black (IR 1.5)
SKY_DRAW = 2                            # flags (version 2): the camera's far plane is the draw distance (IR 1.41)
SKY_POOL = 4                            # flags (version 2): a view draws up to the pool's patches, any LOD (IR 1.41)


def sky_member(ir):
    """The world's sky member, data/worlds/<name>.sky (pc/tracks/sky.cpp; COMPILER.md 14, 45), or None when the IR's sky
    has no clear colour (SSX 3's black stays), no draw distance (SSX 3's far plane stays) and no patch pool (SSX 3's
    caps stay). Little-endian SKY_MEMBER: "PCTS", the version, flags (SKY_CLEAR, SKY_DRAW, SKY_POOL), the colour's r, g,
    b (0-255; zeros without one) and a zero byte; version 2 (a draw distance or a pool) then SKY_V2: f32 the distance in
    cm and u32 the pool (0 for one not set). With neither the member is version 1, byte for byte as before."""
    sky = ir.sky or {}
    c, far, pool = sky.get("clear_colour"), sky.get("draw_distance"), sky.get("patch_pool")
    if c is None and far is None and pool is None:
        return None
    v2 = far is not None or pool is not None
    flags = (SKY_CLEAR if c is not None else 0) | (SKY_DRAW if far is not None else 0) | \
        (SKY_POOL if pool is not None else 0)
    r, g, b = c if c is not None else (0, 0, 0)
    head = SKY_MEMBER.pack(SKY_MAGIC, SKY_VERSION_FAR if v2 else SKY_VERSION, flags, r, g, b, 0)
    return head + SKY_V2.pack(I.hexf(far) if far is not None else 0.0, pool or 0) if v2 else head


def behaviour_member(ir, handles_of=None, scripts_of=None):
    """The world's behaviour member, data/worlds/<name>.beh (pc/tracks/race.cpp; COMPILER.md 8, 11-13), or None when
    the IR has no reset volumes and no behaviours. Little-endian, version 4: BEH_HEADER (the rider rules: BEH_RULE_*,
    COMPILER.md 12; the lap marker's distance left, 0 with no lap gate; the triangle count), then the reset volumes
    (12 f32: centre, three half-extent axes, cm; u32 the toggle group whose opening turns it off, or BEH_NONE; f32 the
    reach of a mesh volume, 0 for a box; u32 its triangle count), the forces (a box, f32 dir[3], target cm/s, rate
    1/s, u32 flags, f32 target height, snap cm; then 12 f32: LapBoost's bottom, centre x / y and side x / y, or
    TubeEndBoost's three exit directions and three speeds, else zeros), the toggle triggers (a box, u32 group), the
    toggle targets (u32 instance handle (index << 8 | section), u32 group, u32 actions), the triangles (9 f32 each,
    world cm, in volume order), version 5: the Cracked panes (u32 the drawn instance's handle, u32 the handle of the
    instance that takes its hits (its collision carrier), u32 the handle of its cover's collision (the solid instance
    its break removes, whose landings reach it; 0xFFFFFFFF none), f32 the strength, km/h of impact; COMPILER.md 17),
    version 6: the pickups (a box, u32 the drawn instance's handle, f32 the multiplier, u32 flags BEH_PICKUP_DEAD)
    and the header's Showoff clock (the world view's `clock`: mode_view; COMPILER.md 18), version 7: the header's
    Showoff medals, the least score of gold, silver and bronze (the world view's `medals`; COMPILER.md 21), version 8:
    a force adds f32 its world box (min, max), u32 its test (BEH_TESTS) and u32 its triangle count; a mesh force's
    triangles follow the volumes' in the triangle block (COMPILER.md 22), version 11 (9 and 10 are round R4's): a
    pickup adds f32 its world box (min, max) and u32 its test (BEH_TESTS: 0 the rider's position in its box, an IR
    before 1.17; 1 Tricky's sphere against its box; COMPILER.md 25), version 12: a pickup's flags carry its effect
    (BEH_PICKUP_SPEED, BEH_PICKUP_TRICK: Tricky's speed and trick boosts, the value their time in s) and the rules
    word BEH_RULE_POWERUP_TOP_SPEED (rider_rules powerup_keeps_top_speed false; COMPILER.md 27), version 13: the
    header's catch-up values, f32 the course's early distance and threshold offset (the manifest's catch_up, with the
    rules word's BEH_RULE_CATCHUP; COMPILER.md 28), version 14: the rules word's BEH_RULE_RAIL_BOARD_SPHERES
    (rider_rules rail_body_spheres false; COMPILER.md 29), version 15: a pickup adds i32 its animated part (the
    model node whose live matrix carries its box, -1 none), f32 that part's box (min, max; the node's own frame) and
    f32 the cube Tricky pairs riders with while the part turns (min, max; world; IR 1.24, COMPILER.md 31), version
    16: a reset volume adds u32 its test (BEH_TESTS: 0 the rider's position, 1 Tricky's sphere against `obox`, 2
    Tricky's spheres against its triangles; the box is then the world box Tricky pairs riders by), u32 its sides (1
    or 2; 0 for a box) and f32 `obox` (centre, three unit axes, three half extents; zeros for a mesh; IR 1.32,
    COMPILER.md 38), version 17: a force's flag BEH_RANDOM (extra[0..2] its second direction: SSX 2000's
    RandomBoost) and the rules word's BEH_RULE_RESET_OWN_PATH (rider_rules reset_nearest_path false; IR 1.33,
    COMPILER.md 39) and BEH_RULE_RESET_MOVING (rider_rules reset_from_rest false; IR 1.34, COMPILER.md 40), version
    18: a toggle target adds f32 its delay (s from its group's first hit to its actions; 0 at once) and u32 its
    group's start script (the compiled script id, index << 8 | section 0, or BEH_NONE; IR 1.35, COMPILER.md 41),
    version 19: a toggle trigger adds f32 the hitting rider's least and greatest speed (cm/s; 0: none; SSX 2000's speed
    test, IR 1.37, COMPILER.md 43), version 20: version 19's layout with rule BEH_RULE_HIT_SCRIPT_FIRST (IR 1.42,
    COMPILER.md 47), version 21: version 19's layout with rule BEH_RULE_PASS_CHECKPOINTS (the world view's
    `pass_checkpoints`: mode_view; COMPILER.md 48), version 22: version 19's layout with rule BEH_RULE_STILL_GROUND
    (IR 1.44, COMPILER.md 49), version 23: version 19's layout with rules BEH_RULE_START_CENTRED and
    BEH_RULE_MOVING_GROUND_NO_FX (IR 1.46, COMPILER.md 51), version 24: a toggle target adds f32 its group's rearm
    (s after a start before a hit starts it again; 0 once; IR 1.48, round OM) and the member ends with u32 the
    countdown's step count and its steps (i32 the AI's countdown ticks left, u32 the compiled script id, u32 the
    handle of the instance it runs on), version 25: version 24's layout with rule BEH_RULE_ROLLER_PASSES (IR 1.51,
    round TK), version 26: version 24's layout, a step's ticks left below 0 (-600..-1: race ticks after the gate; IR
    1.50, round OM2), version 27: version 24's layout, a target's rearm -1 (armed again only by an op), and the member
    ends with the effect nodes' trailer (_machines; IR 1.54, round OM5).
    @p scripts_of: a toggle script's IR index -> its compiled index (world_scripts' stats["toggle_scripts"]).
    @p handles_of: IR instance index -> its compiled handles (the drawn instance and its collision carrier)."""
    vols = (ir.race or {}).get("reset_volumes", [])
    beh = (ir.behaviours or {}).get("behaviours", [])
    rr = ir.manifest.get("rider_rules", {})
    rules = (BEH_RULE_NO_TAKEOFF_DAMPING if rr.get("early_takeoff_damping", True) is False else 0) | \
        (BEH_RULE_RESET_AHEAD if rr.get("reset_in_place", True) is False else 0) | \
        (BEH_RULE_PATH_WEIGHTS if rr.get("path_scoring", True) is False else 0) | \
        (BEH_RULE_POWERUP_TOP_SPEED if rr.get("powerup_keeps_top_speed", True) is False else 0) | \
        (BEH_RULE_CATCHUP if ir.manifest.get("catch_up") else 0) | \
        (BEH_RULE_RAIL_BOARD_SPHERES if rr.get("rail_body_spheres", True) is False else 0) | \
        (BEH_RULE_RESET_OWN_PATH if rr.get("reset_nearest_path", True) is False else 0) | \
        (BEH_RULE_RESET_MOVING if rr.get("reset_from_rest", True) is False else 0) | \
        (BEH_RULE_HIT_SCRIPT_FIRST if rr.get("response_before_hit_script", True) is False else 0) | \
        (BEH_RULE_PASS_CHECKPOINTS if getattr(ir, "pass_checkpoints", False) else 0) | \
        (BEH_RULE_STILL_GROUND if rr.get("ground_motion", True) is False else 0) | \
        (BEH_RULE_START_CENTRED if rr.get("start_lane_by_index", True) is False else 0) | \
        (BEH_RULE_MOVING_GROUND_NO_FX if rr.get("moving_ground_board_fx", True) is False else 0) | \
        (BEH_RULE_ROLLER_PASSES if rr.get("roller_solid_to_rider", True) is False else 0)
    cu = ir.manifest.get("catch_up") or {"early": "00000000", "offset": "00000000"}
    clock = getattr(ir, "clock", 0)
    medals = getattr(ir, "medals", None) or [0, 0, 0]
    if not vols and not beh and not rules and not clock and not medals[0]:
        return None
    forces, triggers, cracked, pickups, force_tris = b"", [], b"", b"", b""
    targets = []                        # (handle, group, actions, delay bits, script, rearm bits): packed once the
    countdown = []                      # version is known; (ticks left, script id, the handle it runs on): the
                                        # countdown's steps (v24)
    nf = nt = ng = nc = npk = nftri = 0
    passes, lap, marker = 0, 0.0, 0.0
    ids = {e["id"]: k for k, e in enumerate(ir.provenance.get("instances", []))}
    group, group_of = 0, {}
    trigger_group, group_ops, force_of = {}, [], {}     # v27: a trigger instance's group, (group, ops), node -> force
    for b in beh:
        if b["kind"] == "force":
            if "node" in b:
                force_of[b["node"]] = nf
            flags = (BEH_FLAT if b["flat"] else 0) | (BEH_SNAP if b["z_target"] is not None else 0) | \
                (BEH_LAP if b.get("lap") else 0) | (BEH_TUBE_END if b.get("exits") else 0) | \
                (BEH_RANDOM if b.get("random") else 0)
            extra = [0] * 12
            if b.get("lap"):
                lp = b["lap"]
                extra[:5] = [int(x, 16) for x in [lp["bottom"]] + lp["centre"] + lp["side"]]
            elif b.get("exits"):
                extra = [int(x, 16) for e in b["exits"] for x in e["dir"]] + [int(e["speed"], 16) for e in b["exits"]]
            elif b.get("random"):
                extra[:3] = [int(x, 16) for x in b["random"]]
            ft = b.get("tris", [])
            wb = [int(x, 16) for x in b["world_box"]] if "world_box" in b else [0] * 6
            forces += struct.pack("<12I3I2II2I12I6I2I", *(_box_words(b) + [int(x, 16) for x in b["dir"]] +
                                                        [int(b["target"], 16), int(b["rate"], 16), flags,
                                                         int(b["z_target"] or "0", 16), int(b["snap"], 16)] + extra +
                                                        wb + [BEH_TESTS[b.get("test")], len(ft)]))
            force_tris += b"".join(struct.pack("<9I", *[int(x, 16) for x in t]) for t in ft)
            nftri += len(ft)
            nf += 1
        elif b["kind"] == "toggle":
            acts = (BEH_HIDE if "hide" in b["actions"] else 0) | (BEH_NO_COLLISION if "no_collision" in b["actions"]
                                                                  else 0) | (BEH_ANIM if "anim" in b["actions"] else 0)
            hs = [h for i in b["instances"] for h in (handles_of or {}).get(ids[i], [])]
            if acts == BEH_ANIM:
                hs = hs[:1]     # the drawn instance plays the animation (its collision carrier, if any, does not)
            if not hs:
                continue        # the door is not in this mode's world
            for t in b["triggers"]:
                triggers.append(_box_words(t) + [group, int(t.get("speed_min", "00000000"), 16),
                                                 int(t.get("speed_max", "00000000"), 16)])
                nt += 1
            k = (scripts_of or {}).get(b["script"]) if "script" in b else None
            for h in hs:
                targets.append((h, group, acts, int(b.get("delay", "00000000"), 16), BEH_NONE if k is None else k << 8,
                                int(b.get("rearm", "00000000"), 16)))
                ng += 1
            for i in b["instances"]:
                group_of[i] = group
            if "ops" in b:
                trigger_group[b["triggers"][0]["instance"]] = group
                group_ops.append((group, b["ops"]))
            group += 1
        elif b["kind"] == "cracked":
            hs = (handles_of or {}).get(ids[b["instance"]], [])
            if not hs:
                continue        # not in this mode's world
            if len(b.get("covers", [])) > 1:
                raise CompileError("a Cracked pane with %d covers (the runtime keeps one)" % len(b["covers"]))
            cs = [(handles_of or {}).get(ids[c], []) for c in b.get("covers", [])]
            cover = cs[0][-1] if cs and cs[0] else 0xFFFFFFFF
            cracked += struct.pack("<3II", hs[0], hs[-1], cover, int(b["strength"], 16))
            nc += 1
        elif b["kind"] == "pickup":
            hs = (handles_of or {}).get(ids[b["instance"]], [])
            if not hs:
                continue        # not in this mode's world (the gems: Showoff only)
            wb = [int(x, 16) for x in b["world_box"]] if "world_box" in b else [0] * 6
            pickups += struct.pack("<12I3I6II", *(_box_words(b) + [hs[0], int(b["value"], 16),
                                                                   (BEH_PICKUP_DEAD if b["dead"] else 0) |
                                                                   BEH_PICKUP_EFFECT[b.get("effect",
                                                                                           "trick_multiplier")]] + wb +
                                                  [BEH_TESTS[b.get("test")]]))
            part = [b["part"]] + [int(x, 16) for x in b["part_box"] + b["spin_box"]] if "part" in b else [-1] + [0] * 12
            pickups += struct.pack("<i12I", *part)
            npk += 1
        elif b["kind"] == "countdown":
            hs = (handles_of or {}).get(ids[b["instance"]], [])
            for x in b["steps"] if hs else []:      # the lights in this mode's world
                k = (scripts_of or {}).get(x["script"])
                if k is not None:
                    countdown.append((x["left"], k << 8, hs[0]))
        elif b["kind"] == "lap_gate":
            passes, lap = b["passes"], lap_length(ir.race)
            marker = I.hexf(b.get("marker_left", "00000000"))
    resets, tris = b"", b""
    ntri = 0
    for v in vols:
        if I.hexf(v["delay"]) != 0.0:
            raise CompileError("reset volume %s: a delay is not implemented (pc/tracks)" % v["source"])
        vt = v.get("tris", [])
        ob = v.get("obox")
        obox = [int(x, 16) for x in ob["centre"] + ob["axes"][0] + ob["axes"][1] + ob["axes"][2] + ob["half"]] \
            if ob else [0] * 15
        resets += struct.pack("<32I", *(_box_words(v) + [group_of.get(v["source"], BEH_NONE),
                                                        int(v.get("reach", "00000000"), 16), len(vt),
                                                        BEH_TESTS[v.get("test") if v.get("test") != "position" else
                                                                  None], v.get("sided", 0)] + obox))
        tris += b"".join(struct.pack("<9I", *[int(x, 16) for x in t]) for t in vt)
        ntri += len(vt)
    # version 17's, 18's and 19's features only where used: the other worlds' members stay version 16 / 17 / 18, byte
    # for byte
    rolling = bool(rules & BEH_RULE_ROLLER_PASSES)                    # version 25 (24's layout, the rule)
    rearm = rolling or bool(countdown) or any(t[5] for t in targets)  # version 24 (23's, a target's rearm, steps)
    centred = rearm or bool(rules & (BEH_RULE_START_CENTRED | BEH_RULE_MOVING_GROUND_NO_FX))  # version 23 (19's)
    still = centred or bool(rules & BEH_RULE_STILL_GROUND)          # version 22 (19's layout)
    passes_cp = still or bool(rules & BEH_RULE_PASS_CHECKPOINTS)     # version 21 (19's layout)
    first = passes_cp or bool(rules & BEH_RULE_HIT_SCRIPT_FIRST)     # version 20 (19's layout)
    speeds = first or any(t[13] or t[14] for t in triggers)
    delays = speeds or any(t[3] or t[4] != BEH_NONE for t in targets)
    machines = _machines(beh, ids, handles_of, scripts_of, trigger_group, group_ops, force_of)
    rearm = rearm or bool(machines)
    centred = centred or rearm
    still = still or centred
    passes_cp = passes_cp or still
    first = first or passes_cp
    speeds = speeds or first
    delays = delays or speeds
    ver = BEH_VERSION if machines else 26 if any(c[0] < 0 for c in countdown) else 25 if rolling else 24 if rearm else \
        23 if centred else \
        22 if still else 21 if passes_cp else 20 if first else \
        19 if speeds else \
        18 if delays else \
        17 if rules & (BEH_RULE_RESET_OWN_PATH | BEH_RULE_RESET_MOVING) or \
        any(b["kind"] == "force" and b.get("random") for b in beh) else 16
    triggers = b"".join(struct.pack("<12I3I" if speeds else "<12II", *(t if speeds else t[:13])) for t in triggers)
    targets = b"".join(struct.pack("<6I" if rearm else "<5I" if delays else "<3I",
                                   *(t if rearm else t[:5] if delays else t[:3])) for t in targets)
    steps = struct.pack("<I", len(countdown)) + b"".join(struct.pack("<iII", *c) for c in countdown) if rearm else b""
    out = BEH_HEADER.pack(BEH_MAGIC, ver, len(vols), nf, nt, ng, passes, int(I.fhex(lap), 16) if passes else 0,
                          rules, int(I.fhex(marker), 16) if passes else 0, ntri + nftri, nc, npk, clock, *medals,
                          int(cu["early"], 16), int(cu["offset"], 16))
    return out + resets + forces + triggers + targets + tris + force_tris + cracked + pickups + steps + machines


def _machines(beh, ids, handles_of, scripts_of, trigger_group, group_ops, force_of):
    """Version 27's trailer (IR 1.54; round OM5, COMPILER.md 60): SSX 2000's effect nodes and their ops, or b"" (no
    `nodes` behaviour). u32 the node, op and group-op counts; the nodes (u32 kind BEH_NODE_KINDS, u32 the handle the
    looks run on (BEH_NONE: none), i32 a Counter's count or a Boost's mode, i32 the life (frames; 0 or below none),
    f32 an animation's from, to and step (frames), u32 flags BEH_NODE_*, i32 a Boost's force (-1 none), u32 the first
    op and op count of its slot 3 and of its slot 4); the ops (u32 type BEH_OPS, i32 the node (-1 none), i32 a, i32 b,
    f32 c, u32 the look's compiled script id (index << 8, or BEH_NONE): make; signal (a the signal, c its argument);
    stop (a 0 or 1: SSX 2000's startstop); arm (a the toggle group); script (a the handle it runs on); wait (a, b the
    ops after it, c the seconds)); the group ops (u32 the toggle group, its first op and op count)."""
    nb = next((b for b in beh if b["kind"] == "nodes"), None)
    if nb is None:
        return b""
    ops = []

    def flat(lst):
        """@p lst as a range of the op table: (first, count); a wait's ops after it, after it."""
        rows = []
        for op in lst:
            t = op[0]
            row = [BEH_OPS[t], -1, 0, 0, 0, BEH_NONE]
            if t in ("make", "signal", "stop"):
                row[1] = op[1]
            if t == "make" and op[2] is not None:
                row[5] = _script_id(scripts_of, op[2])
            elif t == "signal":
                row[2], row[4] = op[2], int(op[3], 16)
                row[5] = BEH_NONE if op[4] is None else _script_id(scripts_of, op[4])
            elif t == "stop":
                row[2] = op[2]
            elif t == "arm":
                if op[1] not in trigger_group:
                    continue    # the trigger's toggle is not in this mode's world
                row[2] = trigger_group[op[1]]
            elif t == "script":
                hs = (handles_of or {}).get(ids.get(op[2]), [])
                if not hs:
                    continue    # its instance is not in this mode's world
                row[2], row[5] = hs[0], _script_id(scripts_of, op[1])
            elif t == "wait":
                row[4] = int(op[1], 16)
                row.append(op[2])
            rows.append(row)
        first = len(ops)
        ops.extend(rows)
        for row in rows:
            if len(row) == 7:
                row[2], row[3] = flat(row.pop())
        return first, len(rows)
    nodes = b""
    for n, nd in enumerate(nb["nodes"]):
        hs = (handles_of or {}).get(ids.get(nd["instance"]), [])
        k = nd["node"]
        s3, s4 = flat(nd.get("slot3", [])), flat(nd.get("slot4", []))
        anim = [int(nd[x], 16) for x in ("from", "to", "step")] if k in ("delta", "anim") else [0, 0, 0]
        flags = (BEH_NODE_ALIVE if nd.get("alive") else 0) | (BEH_NODE_ONCE if nd.get("once") else 0)
        nodes += struct.pack("<2I2i3IIi4I", BEH_NODE_KINDS[k], hs[0] if hs else BEH_NONE,
                             nd.get("count", nd.get("mode", 0)), nd.get("life", 0), *anim, flags,
                             force_of.get(n, -1), *s3, *s4)
    groups = b"".join(struct.pack("<3I", g, *flat(o)) for g, o in group_ops)
    for row in ops:
        if row[0] in (BEH_OPS["make"], BEH_OPS["signal"]) and row[5] != BEH_NONE:
            nd = nb["nodes"][row[1]]
            if not (handles_of or {}).get(ids.get(nd["instance"])):
                raise CompileError("node %d (%s): a look on an instance with no handle" % (row[1], nd["instance"]))
    table = b"".join(struct.pack("<I3iII", *r) for r in ops)
    return struct.pack("<3I", len(nb["nodes"]), len(ops), len(group_ops)) + nodes + table + groups


def _script_id(scripts_of, k):
    """The compiled id (index << 8) of IR script @p k (an unbound toggle script: world_scripts' toggle_scripts)."""
    c = (scripts_of or {}).get(k)
    if c is None:
        raise CompileError("script %d: not among the compiled toggle scripts" % k)
    return c << 8


def mode_view(ir, modes):
    """The IR as a world of event modes @p modes sees it (round T5F; COMPILER.md 18): a freestyle-only world of an IR
    with Showoff's race chunk (IR 1.10, race_freestyle) takes its paths, checkpoints and lanes (the IR's other starts
    kept), its lap marker as the lap gate's, its clock (`clock`, 1/100 s) and its medals (`medals`, IR 1.13), the
    behaviour member's. On a lap
    course each checkpoint repeats once a pass, a lap length apart (the distance left the runtime measures counts the
    laps still to ride: pc/tracks track_path_dist; Tricky's gate is an event on a line, met on every pass). Any other
    world: @p ir itself, with no clock."""
    rf = ir.race_freestyle
    if rf is None or list(modes) != ["freestyle"]:
        return ir
    v = copy.copy(ir)
    v.race = {k: val for k, val in rf.items() if k != "starts"}
    lanes = [dict(st, pos=[I.hexf(x) for x in st["pos"]], dir=[I.hexf(x) for x in st["dir"]]) for st in rf["starts"]]
    import validate     # the other starts (free ride's) take the SOP's paths: lane 0's
    v.starts = [validate._on_lane0(st, lanes) for st in ir.starts if st["kind"] != "lane"] + lanes
    v.clock = int(rf.get("rules", {}).get("time_limit", 0))
    v.medals = rf.get("rules", {}).get("medals")
    beh = (ir.behaviours or {}).get("behaviours", [])
    gate = [b for b in beh if b["kind"] == "lap_gate"]
    if gate:
        marker = rf.get("rules", {}).get("lap_marker")
        if marker:
            v.behaviours = dict(ir.behaviours, behaviours=[dict(b, marker_left=marker) if b["kind"] == "lap_gate"
                                                            else b for b in beh])
        passes, lap = gate[0]["passes"], lap_length(v.race)
        cps = [{"distance_left": I.fhex(I.hexf(c["distance_left"]) + k * lap), "time_bonus": c["time_bonus"]}
               for k in range(passes - 1, -1, -1) for c in rf["checkpoints"]]
        if len(cps) > P.MAX_CHECKPOINTS:
            # more than cPathSys::CheckpointList holds (Megaplex: 2 gates x 4 passes): the path file keeps the last
            # pass's and the behaviour member's rule counts them on the other passes (pc/tracks PassCheckpoints)
            if len(rf["checkpoints"]) > P.MAX_CHECKPOINTS:
                raise CompileError("%d checkpoints on a pass (at most %d)" % (len(rf["checkpoints"]),
                                                                              P.MAX_CHECKPOINTS))
            cps = cps[-len(rf["checkpoints"]):]
            v.pass_checkpoints = True
        v.race["checkpoints"] = sorted(cps, key=lambda c: -I.hexf(c["distance_left"]))
    return v


# ---- layout -------------------------------------------------------------------------------------------------------

def plan(ir, course_name, sky_name, modes=None):
    """The compiled world as data: {sections: [(name, kind, [blocks])], shared: {(type, id): data}, ...} where a
    block is (type, rid index, data). No bytes of the sdb / ssb yet. @p modes: the event modes the world serves (names;
    default the manifest's `event.modes`)."""
    images = [i for i, t in enumerate(ir.textures) if t["role"] == "image"]
    lpages = [i for i, t in enumerate(ir.textures) if t["role"] == "lightmap"]
    img_id = {ti: k for k, ti in enumerate(images)}
    lpg_id = {ti: k for k, ti in enumerate(lpages)}
    nt = ir.native.get("textures")
    shared = {}
    for k, ti in enumerate(images):
        shared[(T_IMAGE, k)] = shape.encode(ir.textures[ti], nt[ti] if nt else None)
    for k, ti in enumerate(lpages):
        shared[(T_LPAGE, k)] = shape.encode(ir.textures[ti], nt[ti] if nt else None)
    stats = {"sphere": 0, "box": 0, "corners": 0, "near": 0}
    np_ = ir.native.get("patches")
    sky_mats = list(ir.sky.get("materials", []))
    course_mats = [i for i in range(len(ir.materials)) if i not in set(sky_mats)]
    nm = ir.native.get("materials")
    course, sky = [], []
    for k, mi in enumerate(course_mats):
        course.append((T_MAT, k, encode_material(ir.materials[mi], nm[mi] if nm else None, img_id)))
    extra = PATCH_NO_VERTICAL_LOSS if no_vertical_loss(ir) else 0
    # IR 1.8 (IR.md 19): a patch outside the world's modes is left out and the others keep their order; each patch
    # owns its light-page tile and the textures keep their ids, so nothing else moves
    want = mode_mask(ir, modes)
    pkeep = [k for k, p in enumerate(ir.patches) if I.patch_modes(p) & want]
    for k, pi in enumerate(pkeep):
        course.append((T_PATCH, k, encode_patch(ir.patches[pi], np_[pi] if np_ else None, k << 8 | 0, 0, 0, img_id,
                                                lpg_id, stats, extra)))
    if len(pkeep) != len(ir.patches):
        stats["patches_out"] = len(ir.patches) - len(pkeep)
        stats["patches_ir"] = pkeep         # compiled patch k = IR patch pkeep[k]
    course += race_blocks(ir)
    sky_objs = []
    if ir.has_objects() or ir.sky.get("geometry") == "dome":
        course_objs, sky_objs = emit_objects(ir, course_mats, sky_mats, stats, want)
        course += course_objs
    else:
        course.append((T_WSCRIPT, 0, WSCRIPT_EMPTY))
    for k, mi in enumerate(sky_mats):
        sky.append((T_MAT, k, encode_material(ir.materials[mi], nm[mi] if nm else None, img_id)))
    ns = ir.native.get("sky")
    if ir.sky.get("geometry") == "native" and ns:
        for b in ns["blocks"]:
            d = bytearray(ns["blob"][b["offset"]:b["offset"] + b["size"]])
            if b["type"] == T_MODEL:
                struct.pack_into("<I", d, 0, b["index"] << 8 | 1)
                at = struct.unpack_from("<I", d, 0x0C)[0]
                for j in range(struct.unpack_from("<i", d, at)[0]):
                    r = struct.unpack_from("<I", d, at + 4 + 4 * j)[0]
                    struct.pack_into("<I", d, at + 4 + 4 * j, r | 1)
            elif b["type"] == T_INST:
                rid, lock, _, _, model = struct.unpack_from("<IBBhI", d, 0x78)
                struct.pack_into("<IBBhI", d, 0x78, rid | 1, lock, 1, 1, model | 1)
            sky.append((b["type"], b["index"], bytes(d)))
    elif ir.sky.get("geometry") in ("instances", "dome"):
        sky += sky_objs
        for b in (ns or {}).get("blocks", []):       # the sky's lights stay native (IR.md 8.4)
            if b["type"] == T_LIGHT:
                sky.append((T_LIGHT, b["index"], bytes(ns["blob"][b["offset"]:b["offset"] + b["size"]])))
    sky.append((T_WSCRIPT, 0, WSCRIPT_EMPTY))
    # which shared textures each page carries: the ones its section draws (unreferenced ones go with the course)
    sky_tex = set()
    for mi in sky_mats:
        for key in ("texture", "texture2"):
            if ir.materials[mi][key] >= 0:
                sky_tex.add(ir.materials[mi][key])
    sky_tex |= set(ir.sky.get("textures", []))
    course_tex = set(range(len(ir.textures))) - sky_tex
    for mi in course_mats:
        for key in ("texture", "texture2"):
            if ir.materials[mi][key] >= 0:
                course_tex.add(ir.materials[mi][key])
    for p in ir.patches:
        course_tex |= {x for x in (p[60], p[61], p[62]) if x >= 0}

    def shared_of(tset):
        out = []
        for ti in sorted(tset):
            key = (T_IMAGE, img_id[ti]) if ti in img_id else (T_LPAGE, lpg_id[ti])
            out.append((key[0], key[1], shared[key]))
        return out
    return {"sections": [(course_name, "course", course + shared_of(course_tex)),
                         (sky_name, "sky", sky + shared_of(sky_tex))],
            "shared": shared, "images": len(images), "lpages": len(lpages), "stats": stats}


def dome_model(ir):
    """IR.md 11.5: a camera-centred dome for `geometry: dome`, as an IR model (one node, one part: a strip per ring) and
    its vertices: rings from the zenith down to 10 degrees below the horizon, u = azimuth / 2 pi, v = 0 at the zenith
    and 1 at the horizon, normals inward."""
    dm = ir.sky["dome"]
    r = I.hexf(dm["radius"]) if isinstance(dm["radius"], str) else I.f32(dm["radius"])
    rings, segs = dm["rings"], dm["segments"]
    elev = [math.pi / 2 * (1 - k / rings) for k in range(rings + 1)] + [-math.pi / 18]
    verts, strips = [], []
    for k in range(len(elev) - 1):
        n = 0
        for j in range(segs + 1):
            az = 2 * math.pi * j / segs
            for e in (elev[k], elev[k + 1]):
                p = (r * math.cos(e) * math.cos(az), r * math.cos(e) * math.sin(az), r * math.sin(e))
                v = 1 - e / (math.pi / 2)
                verts.append(tuple(I.f32(x) for x in p) + (I.f32(j / segs), I.f32(v)) +
                             tuple(I.f32(-x / r) for x in p))
                n += 1
        strips.append(n)
    mat = ir.sky["materials"].index(dm["material"])
    model = {"materials": [dm["material"]], "anim_time": "00000000",
             "nodes": [{"parent": -1, "matrix": None, "anim": None,
                        "parts": [{"material": 0, "first": 0, "strips": strips}]}]}
    del mat
    return model, verts


def mode_mask(ir, modes=None):
    """The event modes a world serves as IR mode bits: @p modes (names), else the manifest's `event.modes`."""
    want = 0
    for md in modes if modes is not None else ir.manifest.get("event", {}).get("modes", []):
        want |= MODE_BITS[md]
    return want


def emit_objects(ir, course_mats, sky_mats, stats, want):
    """T2 (IR 1.1, COMPILER.md 7): the course's models, instances, collide models, splines and world-script block
    (the collide tables and the spline data; no scripts), and the sky's models and instances (or its generated dome).
    Instances and rails whose modes share no bit with @p want are left out (COMPILER.md 7.6); every model and
    collide model stays. Returns (course blocks, sky blocks); the type-16 block's checksum is filled in by build()."""
    nat = ir.native
    mat_rid = ({m: k << 8 for k, m in enumerate(course_mats)}, {m: k << 8 | 1 for k, m in enumerate(sky_mats)})
    models, verts = list(ir.models), ir.vertices
    nmodels = list(nat.get("models") or [None] * len(models))
    keep = [k for k, t in enumerate(ir.instances) if t[22] & want]
    stats["mode_masked"] = sum(1 for t in ir.instances if t[22] != I.MODES_ALL)
    stats["instances_out"] = len(ir.instances) - len(keep)
    instances = [ir.instances[k] for k in keep]
    ninst = [nat["instances"][k] for k in keep] if nat.get("instances") else [None] * len(keep)
    vert_src = {}
    if ir.sky.get("geometry") == "dome":
        dm, dv = dome_model(ir)
        vert_src[len(models)] = dv
        models.append(dm)
        nmodels.append(None)
        instances.append(tuple([1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0]) +
                         (1.0, len(models) - 1, -1, -1, 1, 0, I.MODES_ALL, 0, 0))
        ninst.append(None)
    sky_set = {t[17] for t in instances if t[20] == 1 and t[17] >= 0}
    course_set = {t[17] for t in instances if t[20] == 0 and t[17] >= 0}
    course_set |= set(range(len(models))) - sky_set - course_set
    placed = {}                                     # (section, IR model) -> (rid, decoded, vmaps)
    out = ([], [])
    for sec, mset in ((0, course_set), (1, sky_set)):
        for k, mi in enumerate(sorted(mset)):
            irm = models[mi]
            try:
                rids = [mat_rid[sec][x] for x in irm["materials"]]
            except KeyError:
                raise CompileError("model %d: a material outside its section's list (sky: sky.materials)" % mi)
            m, vmaps = OM.model_from_ir(irm, vert_src.get(mi, verts), nmodels[mi], k << 8 | sec, rids, ir.materials)
            placed[(sec, mi)] = (k << 8 | sec, m, vmaps)
            out[sec].append((T_MODEL, k, O.encode_model(m)))
    def carried(k, t):
        """An imported course instance whose collision rides on a carrier (objmap.carrier_model)."""
        return t[20] == 0 and ninst[k] is None and t[19] >= 0 and \
            ir.collision["records"][t[19]]["method"] in ("mesh", "spheres")
    # collision-only instances not carried share an empty model (IR.md 11.3)
    if any(t[17] < 0 and not carried(k, t) for k, t in enumerate(instances)):
        k = len(course_set)
        m = OM.empty_model(k << 8)
        placed[(0, -1)] = (k << 8, m, [])
        out[0].append((T_MODEL, k, O.encode_model(m)))
    # collide models and records
    ncoll = nat.get("collision") or {}
    cm_nat = ncoll.get("models") or [None] * len(ir.collision["models"])
    per, coll_dec = [], []
    for k, cm in enumerate(ir.collision["models"]):
        c, p = OM.collide_from_ir(cm, ir.cvertices, ir.cfaces, cm_nat[k], stats)
        per.append(p)
        coll_dec.append(c)
        out[0].append((T_COLLIDE, k, O.encode_collide(c)))
    rec_nat = ncoll.get("records") or [None] * len(ir.collision["records"])
    scripts = ir.manifest.get("event_scripts") == "native"
    # a box record under a drawn instance is drawn (InitFlags bit 16: the instance's m_iFlags bit 0, without which the
    # world view never lists it; COMPILER.md 7): retail's box records are hidden triggers, an import's are props too
    drawn = {t[19] for t in instances if t[17] >= 0 and t[19] >= 0 and not t[21] & I.IF_HIDDEN}
    # a none record only hidden instances with a model use (a shatter twin's) loses the drawn bit too, which the none
    # default carries (IR.md 18 / 20: hidden is not drawn; Tricky draws a twin by its MeshAnim node alone, as
    # cMeshAnimNode::render does whatever m_iFlags holds); a record with collision keeps its bits (its carrier)
    undrawn = {t[19] for t in instances if t[17] >= 0 and t[19] >= 0} - drawn
    undrawn = {k for k in undrawn if ir.collision["records"][k]["method"] == "none"}
    # a box record's surfaces are read per model node (objmap.record_from_ir): the most nodes of its instances' models
    bones = {}
    for t in instances:
        if t[17] >= 0 and t[19] >= 0:
            bones[t[19]] = max(bones.get(t[19], 1), len(ir.models[t[17]]["nodes"]))
    records = [OM.record_from_ir(r, rec_nat[k], r["model"] << 8 if r["model"] >= 0 else OM.NONE,
                                 per[r["model"]] if r["model"] >= 0 else None, scripts, k in drawn, bones.get(k, 1),
                                 k in undrawn)
               for k, r in enumerate(ir.collision["records"])]
    handles, none_rec, hidden_none_rec = [], None, None
    counts = [0, 0]
    imap = ([], [])
    # collision carriers (round T6A, COMPILER.md 10; objmap.carrier_model): an imported (hint-free) course instance
    # with a mesh / sphere / octree record collides through a carrier instance at its place; a drawn one keeps no record
    carriers, extra = {}, []
    nmod = len(course_set) + (1 if (0, -1) in placed else 0)

    def carrier(ci, mats):
        """The carrier of collide model @p ci with node matrices @p mats (OM.carrier_mats; None: identity nodes)."""
        if (ci, mats) not in carriers:
            rid = (nmod + len(carriers) + len(split_models)) << 8
            m = OM.carrier_model(rid, OM.carrier_boxes(coll_dec[ci], ir.collision["models"][ci]), mats)
            carriers[(ci, mats)] = (rid, m)
            out[0].append((T_MODEL, rid >> 8, O.encode_model(m)))
            if mats is not None:
                stats["carriers_placed"] = stats.get("carriers_placed", 0) + 1
        return carriers[(ci, mats)]

    def none_handle():
        nonlocal none_rec
        if none_rec is None:
            none_rec = len(records)
            records.append({"method": 0, "init": OM.INIT_DEFAULT["none"], "script": OM.NONE, "model": OM.NONE,
                            "surfaces": [[0x7149F2CA, 0, 0xFFFF0000]]})
        return none_rec

    def hidden_none_handle():
        """The none record without the drawn bit: a hidden instance's own (its collision carried elsewhere or none)."""
        nonlocal hidden_none_rec
        if hidden_none_rec is None:
            hidden_none_rec = len(records)
            records.append({"method": 0, "init": OM.INIT_DEFAULT["none"] & ~OM.INIT_DRAWN, "script": OM.NONE,
                            "model": OM.NONE, "surfaces": [[0x7149F2CA, 0, 0xFFFF0000]]})
        return hidden_none_rec

    animated = script_targets(ir)
    rolled = script_targets(ir, ROLL_CALLS)
    drawn_of, hit_of = {}, {}           # IR instance -> its compiled drawn instance, the one with its record

    def own_collision(t):
        """An animated instance (a script's animation target) keeps its record when its model's mesh nodes pair with
        its collide meshes (or trees) one to one and each node's box holds its part's box: the engine then tests each
        part in its animated node's space (intersect::instanceIntersect), so the collision moves with the animation."""
        rec = ir.collision["records"][t[19]]
        mesh_nodes = [n for n in models[t[17]]["nodes"] if n["parts"]]
        boxes = OM.carrier_boxes(coll_dec[rec["model"]], ir.collision["models"][rec["model"]])
        if len(mesh_nodes) != len(boxes):
            return False
        vs = vert_src.get(t[17], verts)
        tree = coll_dec[rec["model"]]["method"] == 3
        for n, b in zip(mesh_nodes, boxes):
            pts = [vs[p["first"] + k] for p in n["parts"] for k in range(sum(p["strips"]))]
            for j in range(3):
                lo, hi = min(v[j] for v in pts) - OWN_MARGIN, max(v[j] for v in pts) + OWN_MARGIN
                if tree and not lo <= (b[j] + b[3 + j]) / 2 <= hi:     # a tree's box is its root sphere's: its centre
                    return False
                if not tree and (b[j] < lo or b[3 + j] > hi):
                    return False
        return True

    def own_split(t):
        """Round MB (fork issue #79, COMPILER.md 61): an animated instance whose model has one mesh node and whose
        record has several collide meshes, every one inside that node's box (OWN_MARGIN), as own_collision. The
        importers split a source part over 256 vertices into consecutive meshes (ogobjects: each .wfx part;
        world_objects._split_cmesh: Tricky's single-node models), so all of them are that node's: SSX 2000's collision
        walk (0x21ed5c) tests .wfx part k in model mesh k's posed frame (OG.md 16.1). @return the part count, else 0."""
        rec = ir.collision["records"][t[19]]
        irm = models[t[17]]
        mesh_nodes = [n for n in irm["nodes"] if n["parts"]]
        boxes = OM.carrier_boxes(coll_dec[rec["model"]], ir.collision["models"][rec["model"]])
        if len(mesh_nodes) != 1 or len(boxes) < 2 or nmodels[t[17]] is not None or \
                len(irm["nodes"]) + len(boxes) - 1 > SPLIT_NODES_MAX:
            return 0
        vs = vert_src.get(t[17], verts)
        n = mesh_nodes[0]
        pts = [vs[p["first"] + k] for p in n["parts"] for k in range(sum(p["strips"]))]
        tree = coll_dec[rec["model"]]["method"] == 3
        for b in boxes:
            for j in range(3):
                lo, hi = min(v[j] for v in pts) - OWN_MARGIN, max(v[j] for v in pts) + OWN_MARGIN
                if tree and not lo <= (b[j] + b[3 + j]) / 2 <= hi:
                    return 0
                if not tree and (b[j] < lo or b[3 + j] > hi):
                    return 0
        return len(boxes)

    split_models = {}

    def split_model(mi, ci, nparts):
        """The model of an own_split instance (round MB, COMPILER.md 61): IR model @p mi with nparts - 1 copies of its
        mesh node right after it, each with the node's parent, matrix and animation and an empty mesh (no contexts:
        nothing drawn) whose box is collide mesh k's (collide model @p ci) + CARRIER_MARGIN, as a carrier node's. The
        engine pairs the k-th mesh node with collide mesh k and tests it in that node's animated frame
        (intersect::instanceIntersect, getInstAnimMats), and cAnimNode::makeAnimMats poses each copy as the node, so
        every part moves with it. @return (rid, decoded model, vmaps, its anim_poses or None, its mesh node indices)."""
        if (mi, ci) not in split_models:
            irm = models[mi]
            j = next(i for i, n in enumerate(irm["nodes"]) if n["parts"])
            nodes = []
            for i, n in enumerate(irm["nodes"]):
                par = n["parent"]
                nodes.append(dict(n, parent=par if par <= j else par + nparts - 1))
                if i == j:
                    nodes += [dict(nodes[-1], parts=[]) for _ in range(nparts - 1)]
            irm2 = dict(irm, nodes=nodes)
            rid = (nmod + len(carriers) + len(split_models)) << 8
            m, vmaps = OM.model_from_ir(irm2, vert_src.get(mi, verts), None, rid,
                                        [mat_rid[0][x] for x in irm["materials"]], ir.materials)
            boxes = OM.carrier_boxes(coll_dec[ci], ir.collision["models"][ci])
            for k in range(1, nparts):
                b = boxes[k]
                box = [b[q] - OM.CARRIER_MARGIN for q in range(3)] + [b[3 + q] + OM.CARRIER_MARGIN for q in range(3)]
                d = m["nodes"][j + k]
                d.pop("mesh_none", None)
                d["mesh"] = {"box": [OM.fw(OM.f32(x)) for x in box], "flags": 0, "ctxs": []}
            out[0].append((T_MODEL, rid >> 8, O.encode_model(m)))
            split_models[(mi, ci)] = (rid, m, vmaps, OM.anim_poses(irm2) or None, list(range(j, j + nparts)))
            stats["split_models"] = stats.get("split_models", 0) + 1
        return split_models[(mi, ci)]

    node_recs = {}

    def node_record(ri, mi, split=None):
        """The record of an instance that keeps its own collision (own_collision), its surfaces in its model's node
        order (round T5F12, COMPILER.md 37). The engine pairs collide mesh k with the k-th model node that has a mesh,
        but reads a part's surface, flags, bounce and grip by the node's own index i (intersect::instanceIntersect's
        GetPart(record, i) and the hit's Mesh = i; cRider::doObjectCollision's Surfaces[Mesh]). Records list theirs
        per collide mesh, so a model whose first node is a bare transform (Aloha's kicker and side-to-side barriers)
        read past them: the next record's header as a surface, no ride surface, a stray wall or report. Returns
        @p ri when the mesh nodes come first, else a copy with one surface per node (a bare node's never read).
        @p split: an own_split instance's split_model (its mesh nodes and node count)."""
        if split is not None:
            mesh, nnodes = split[4], len(split[1]["nodes"])
        else:
            mesh, nnodes = [i for i, n in enumerate(models[mi]["nodes"]) if n["parts"]], len(models[mi]["nodes"])
        if mesh == list(range(len(mesh))):
            return ri
        if (ri, tuple(mesh), nnodes) not in node_recs:
            r = records[ri]
            surfs = [list(BARE_SURFACE) for _ in range(nnodes)]
            for k, i in enumerate(mesh):
                surfs[i] = list(r["surfaces"][k])
            node_recs[(ri, tuple(mesh), nnodes)] = len(records)
            records.append(dict(r, surfaces=surfs))
            stats["node_records"] = stats.get("node_records", 0) + 1
        return node_recs[(ri, tuple(mesh), nnodes)]

    hidden_recs = {}

    def hidden_record(ri):
        """The record of a hidden instance that keeps its own collision (round TF: an OG undrawn solid whose model's
        meshes are animated, OG.md 27.1): a copy without InitFlags' drawn bit, so its model places and moves its
        collision but is never drawn (the collide bits stay: m_iFlags 0x20)."""
        if ri not in hidden_recs:
            hidden_recs[ri] = len(records)
            records.append(dict(records[ri], init=records[ri]["init"] & ~OM.INIT_DRAWN))
            stats["hidden_own_records"] = stats.get("hidden_own_records", 0) + 1
        return hidden_recs[ri]

    poses = {}

    def poses_of(src, mi, m):
        """A script-animated instance's model poses (OM.anim_poses), so its box holds its animation (round T5F12,
        COMPILER.md 37: Tricky's instance box does; the broad phase tests an own-collision kicker against it); None
        for every other instance (the rest box, as before)."""
        if src not in animated or mi < 0 or len(m["nodes"]) != len(models[mi]["nodes"]):
            return None
        if mi not in poses:
            poses[mi] = OM.anim_poses(models[mi])
            stats["anim_boxes"] = stats.get("anim_boxes", 0) + (len(poses[mi]) > 0)
        return poses[mi] or None

    def emit(t, nat_k, src, carried, mats=None, split=None):
        sec = t[20]
        if carried:
            rid, m = carrier(ir.collision["records"][t[19]]["model"], mats)
            vmaps = []
        elif split is not None:
            rid, m, vmaps = split[:3]
        else:
            rid, m, vmaps = placed[(sec, t[17])]
        idx = counts[sec]
        counts[sec] += 1
        imap[sec].append(src)
        if sec == 0 and src >= 0:
            if not carried or t[17] >= 0:
                drawn_of.setdefault(src, idx)
            if t[19] >= 0:
                hit_of[src] = idx
        i = OM.instance_from_ir(t, ir.colors, nat_k, m, vmaps, idx << 8 | sec, sec, sec, rid,
                                None if carried else split[3] if split is not None else poses_of(src, t[17], m))
        out[sec].append((T_INST, idx, O.encode_instance(i, m)))
        if sec == 0:
            if t[19] >= 0:
                handles.append(t[19])
            else:
                handles.append(hidden_none_handle() if t[17] >= 0 and t[21] & I.IF_HIDDEN else none_handle())

    for k, t in enumerate(instances):
        src = keep[k] if k < len(keep) else -1
        carry = carried(k, t)
        split = None
        if carry and t[17] >= 0 and (src in animated or src in rolled):
            own = own_collision(t)
            nparts = 0 if own else own_split(t)
            if nparts:
                split = split_model(t[17], ir.collision["records"][t[19]]["model"], nparts)
                stats["own_split"] = stats.get("own_split", 0) + 1
            if own or nparts:
                carry = False
                stats["own_collision"] = stats.get("own_collision", 0) + 1
                if src in rolled:
                    stats["rollers"] = stats.get("rollers", 0) + 1
                t = t[:19] + (node_record(t[19], t[17], split),) + t[20:]
                if t[21] & I.IF_HIDDEN:
                    t = t[:19] + (hidden_record(t[19]),) + t[20:]
            else:
                # its collision stays where it starts (a carrier twin) while its model moves: listed, none on the discs
                stats["anim_static"] = stats.get("anim_static", 0) + 1
        if carry and t[17] >= 0:
            # the carrier's nodes sit where the drawn model's mesh nodes do (Tricky's placement: COMPILER.md 35.2)
            ci = ir.collision["records"][t[19]]["model"]
            mats = OM.carrier_mats(models[t[17]], len(OM.carrier_boxes(coll_dec[ci], ir.collision["models"][ci])))
            stats["carried_placed"] = stats.get("carried_placed", 0) + (mats is not None)
            extra.append((t[:17] + (-1, -1) + t[19:], src, mats))
            t = t[:19] + (-1,) + t[20:]
        emit(t, ninst[k], src, carry and t[17] < 0, split=split)
    for t, src, mats in extra:
        emit(t, None, src, True, mats)
    stats["instances_ir"] = imap[0] + imap[1]
    stats["handles_ir"] = {}                    # IR instance -> its compiled handles (the behaviour member's toggles)
    for sec in (0, 1):
        for idx, src in enumerate(imap[sec]):
            if src >= 0:
                stats["handles_ir"].setdefault(src, []).append(idx << 8 | sec)
    stats["carriers"] = len(carriers)
    stats["carried"] = len(extra)
    # rails
    rail_nat = nat.get("rails") or [None] * len(ir.rails)
    sdata, base, k = [], 0, 0
    stats["rails_out"] = stats["rails_inactive"] = 0
    stats["rail_of"] = {}                       # IR rail -> its compiled spline index (IR 1.42's script SplineId)
    for ri, (r, nr) in enumerate(zip(ir.rails, rail_nat)):
        if not r.get("modes", I.MODES_ALL) & want:
            stats["rails_out"] += 1
            continue
        stats["rail_of"][ri] = k
        stats["rails_inactive"] += 0 if r.get("active", True) else 1
        sp, sd = OM.rail_from_ir(r, nr, k << 8, k, base)
        out[0].append((T_SPLINE, k, O.encode_spline(sp, k, base)))
        sdata.append(sd)
        base += len(sp["segments"])
        k += 1
    head = {f: 0 for f in O.WS_FIELDS}
    h12 = bytes.fromhex((nat.get("wscript") or {}).get("head12", WS_HEAD12))
    head["cookie"], head["coldfusion"], head["scriptcookie"] = h12[0:4], h12[4:8], h12[8:12]
    for f in ("global", "inst", "mission", "process", "task", "headers"):
        head[f] = O.WS_HEAD
    ws = O.encode_wscript({"head": head, "scripts": b"", "records": records, "handles": handles, "splines": sdata})
    text = world_scripts(ir, drawn_of, hit_of, stats)
    stats["rail_ids"] = stats.pop("rail_of")    # the scripts' own and the .ogc cars' (not a report entry)
    if text is not None:
        ws = W.asm_file(text, W.WFile.decode(ws)).encode()
    out[0].append((T_WSCRIPT, 0, ws))
    return out


OWN_MARGIN = 5.0        # cm: a collide part's box may pass its node's box by this much (own_collision)
SPLIT_NODES_MAX = 24    # a split_model's nodes at most: intersect::instanceIntersect poses a model's nodes in a
                        # 24-matrix stack array (src/intersect/intersect.cpp, mats[24])
BARE_SURFACE = (0, 0, OM.CONTACT_SURFACE)    # a bare node's entry in node_record (no flags, no ride surface)
ANIM_CALLS = ("MakeAnimObject", "MakeAnimDelta", "MakeAnimCombo")
# compiler 49 (round T7I): a roller (SSX 3's cRollerModifier moves the instance as a rigid body from its sphere tree's
# mass centre and inertia) keeps its own collision as an animated instance does (own_collision; COMPILER.md 45)
ROLL_CALLS = ("AddRoller",)


def _target(v, owner):
    return owner if v == "self" else v["instance"] if isinstance(v, dict) else None


def _op_scripts(ops):
    """The scripts IR 1.54's ops @p ops run (their looks), a wait's included."""
    out = set()
    for op in ops:
        k = op[2] if op[0] == "make" else op[4] if op[0] == "signal" else op[1] if op[0] == "script" else None
        if k is not None:
            out.add(k)
        if op[0] == "wait":
            out |= _op_scripts(op[2])
    return out


def toggle_scripts(ir):
    """The unbound scripts the IR's behaviours run: its toggles' when their groups start (IR 1.35 `script`), its
    countdown's steps (IR 1.48) and the looks of its effect nodes' ops (IR 1.54), in order."""
    beh = (ir.behaviours or {}).get("behaviours", [])
    return sorted({b["script"] for b in beh if b.get("kind") == "toggle" and "script" in b} |
                  {x["script"] for b in beh if b.get("kind") == "countdown" for x in b["steps"]} |
                  {k for b in beh if b.get("kind") == "toggle" for k in _op_scripts(b.get("ops", []))} |
                  {k for b in beh if b.get("kind") == "nodes" for nd in b["nodes"] for sl in ("slot3", "slot4")
                   for k in _op_scripts(nd.get(sl, []))})


def script_targets(ir, calls=ANIM_CALLS):
    """The IR instances a call in @p calls (default: an animation call) of a bound script, or of a toggle's start
    script, names (IR 1.7, 1.35)."""
    sc = ir.scripts or {}
    out = set()
    for k in toggle_scripts(ir):
        for func, args in sc["scripts"][k]["calls"]:
            if func in calls and "InstId" in args:
                out.add(_target(args["InstId"], None))
    for b in sc.get("bindings", []):
        for ev in I.SCRIPT_EVENTS:
            if ev in b:
                for func, args in sc["scripts"][b[ev]]["calls"]:
                    if func in calls and "InstId" in args:
                        out.add(_target(args["InstId"], b["instance"]))
    return out


def name_hash(name):
    """SSX 3's GetHashValue32 (src/bx/hashname.cpp): the key a global world-script function is stored under and looked
    up by (cWScriptMan::isFunc / runFunc)."""
    h = 0
    for c in name.encode("ascii"):
        h = ((h << 4) + c) & 0xFFFFFFFF
        top = h & 0xF0000000
        if top:
            h = (h ^ (top >> 23)) ^ top
    return h


def world_scripts(ir, drawn_of, hit_of, stats):
    """IR 1.7's scripts (IR.md 18) as tools/tracks/wscript.py text for section 0's type-16 file, or None: a focus
    script is bound to an instance's drawn compiled instance, a collide script to the one with its record (its
    collision carrier, COMPILER.md 10.1, when it has one). A call's InstId names the drawn instance of its target, or
    for a MakeDebounce on a collide script's own instance the one that takes the hits; it is left out (the current
    instance, -1) when that is the bound instance. An expire script is bound where the node that expires lives: the
    drawn instance, or the one that takes the hits when the collide script makes a MakeDebounce on its own instance (a
    hit chain's steps after a wait: TRICKY.md 37, COMPILER.md 35). Calls on an instance this world does not hold
    (another mode's) are dropped with the Signals that follow them. Equal scripts and rows are shared. A toggle's start
    script (IR 1.35) is emitted unbound, each call naming its instance; stats["toggle_scripts"] maps its IR index to
    its compiled one (the behaviour member's targets carry it: COMPILER.md 41). IR 1.49's functions are one global
    script of section 0 (COMPILER.md 54): its function 0, which cWScriptMan::runGlobalScripts runs at the location's
    start, stores each in the section's global table under its name's hash; SSX 3 runs them by name (cGFGateState:
    StartlightBegin at the countdown's start, StartgateOpen at its zero), each call naming its instance."""
    sc = ir.scripts
    if not sc:
        return None
    texts, rows, per = {}, {}, {}
    dropped = copies = 0

    def script_text(k, owner, event, bound):
        nonlocal dropped, copies
        lines = []
        for func, args in sc["scripts"][k]["calls"]:
            fields = {name: isf for name, isf in W.FIELDS[W.CFUNC_INDEX[func]].values()}
            if "InstId" not in fields:
                hs = [bound]                # a function of no instance (Rail: round AK2, COMPILER.md 62)
            else:
                tgt = _target(args.get("InstId", "self"), owner)
                role = hit_of if func == "MakeDebounce" and event == "collide" and tgt == owner else drawn_of
                h = role.get(tgt)
                if h is None and func == "MakeDead":
                    h = hit_of.get(tgt)     # an undrawn solid (Megaplex's glass surface): its carrier alone
                if h is None:
                    dropped += 1
                    continue
                hs = [h]
                if func == "MakeDead" and hit_of.get(tgt, h) != h:
                    hs.append(hit_of[tgt])
            rail = args.get("SplineId")
            if isinstance(rail, dict) and rail["rail"] not in stats.get("rail_of", {}):
                dropped += 1                # a rail this world leaves out (another mode's)
                continue
            for h in hs:
                toks = [] if h == bound else ["InstId=0:%d" % h]
                for f, v in sorted(args.items()):
                    if f == "InstId":
                        continue
                    if isinstance(v, dict):     # IR 1.42: an IR rail -> its compiled spline (section 0)
                        toks.append("%s=0:%d" % (f, stats["rail_of"][v["rail"]]))
                        continue
                    toks.append("%s=%s" % (f, W.fmt_f32(int(v, 16)) if fields[f] else "%d" % v))
                lines.append("    call %s %s" % (func, " ".join(toks)))
                copies += 1 if func == "AddSpline" else args.get("NumModels", 2) if func == "AddMultiSpline" else 0
        if not lines:
            return None
        return "\n".join(["func 0"] + lines + ["    retnil"])

    def debounced(b):
        """Whether binding @p b's collide script makes a MakeDebounce on its own instance (its hit carrier's)."""
        calls = sc["scripts"][b["collide"]]["calls"] if "collide" in b else []
        return any(f == "MakeDebounce" and _target(a.get("InstId", "self"), b["instance"]) == b["instance"]
                   for f, a in calls)

    for b in sc["bindings"]:
        n = b["instance"]
        expire_of = hit_of if debounced(b) else drawn_of
        for event, role in (("focus", drawn_of), ("collide", hit_of), ("expire", expire_of)):
            if event not in b or n not in role:
                continue
            h = role[n]
            body = script_text(b[event], n, event, h)
            if body is not None:
                per.setdefault(h, {})[event] = texts.setdefault(body, len(texts))
    for k in toggle_scripts(ir):
        body = script_text(k, None, "toggle", None)
        if body is not None:
            stats.setdefault("toggle_scripts", {})[k] = texts.setdefault(body, len(texts))
    named = []                              # IR 1.49: (name, body lines after their `func 0`)
    for f in sc.get("functions", []):
        body = script_text(f["script"], None, "function", None)
        if body is not None:
            named.append((f["name"], body.split("\n")[1:]))
    if named:
        glob = ["func 0"]
        for i, (name, _) in enumerate(named):
            glob += ["    loadfn   r2, fn%d" % (i + 1), "    loadx    r3, 0x%08X" % name_hash(name),
                     "    tset     r0, r3, r2"]
        glob.append("    retnil")
        for i, (_, lines) in enumerate(named):
            glob += ["func %d" % (i + 1)] + lines
        gk = texts.setdefault("\n".join(glob), len(texts))
        stats["functions"] = [name for name, _ in named]
    if not texts:
        return None
    out = ["wscript 1  ; IR 1.7 scripts (compile.py world_scripts)"]
    if named:
        out.append("global 0:%d" % gk)
    binds = []
    for h, ev in sorted(per.items()):
        key = tuple(ev.get(e) for e in I.SCRIPT_EVENTS)
        if key not in rows:
            rows[key] = len(rows)
            out.append(("instance %d " % rows[key] + " ".join("%s=0:%d" % (e, ev[e]) for e in I.SCRIPT_EVENTS
                                                              if e in ev)).rstrip())
        binds.append("bind-instance %d 0:%d" % (h, rows[key]))
    out += binds
    for body, k in sorted(texts.items(), key=lambda kv: kv[1]):
        out += ["script %d" % k, body, "end"]
    stats["scripts"] = {"scripts": len(texts), "rows": len(rows), "bound": len(per), "dropped_calls": dropped}
    if copies:
        if copies > HOST_INSTANCES:
            raise CompileError("the scripts' spline modifiers take %d instance records; the host's pool holds %d"
                               % (copies, HOST_INSTANCES))
        stats["scripts"]["spline_copies"] = copies
    return "\n".join(out) + "\n"


def page_bytes(section_index, blocks):
    """A section's decompressed global page: its blocks in retail's type order, RID order within a type."""
    rank = {t: i for i, t in enumerate(PAGE_ORDER)}
    out = []
    for t, idx, data in sorted(blocks, key=lambda b: (rank.get(b[0], 99), b[1])):
        sec = S.SHARED if t in (T_IMAGE, T_LPAGE) else section_index
        out.append(S.BLOCK.pack(t | len(data) << 8, idx << 8 | sec) + data)
    return b"".join(out)


def pools(blocks, kind):
    """cSectionBlockAllocator's blocks for a section's own resources (worldcache.cpp: the MRU block, then the others,
    first fit with offset + pad + size < the block's size; else a new block). (blocks used, largest resource)."""
    size = POOL_BLOCK[kind]
    used, mru, largest = [], None, 0
    for t, idx, data in blocks:
        if t in (T_IMAGE, T_LPAGE, T_PATH):         # the shared table and the path files go to the game heap
            continue
        n = len(data)
        largest = max(largest, n)
        if n == 0:
            continue
        order = ([mru] if mru is not None else []) + [b for b in range(len(used)) if b != mru]
        for b in order:
            pad = -used[b] % ALIGN
            if used[b] + pad + n < size:
                used[b] += pad + n
                mru = b
                break
        else:
            used.append(n)
            mru = len(used) - 1
    return len(used), largest


def build(ir, course_name, sky_name, modes=None):
    lay = plan(ir, course_name, sky_name, modes)
    sections = lay["sections"]
    # the world-script blocks carry the header's checksum (+0xC), computed over every other block
    checksum = world_checksum(sections)
    for i, (name, kind, blocks) in enumerate(sections):
        for j, (t, idx, data) in enumerate(blocks):
            if t == T_WSCRIPT and data != bytes(len(data)):
                d = bytearray(data)
                struct.pack_into("<I", d, 0xC, checksum)
                blocks[j] = (t, idx, bytes(d))
    pages, hulls, ssb = [], [], bytearray()
    for i, (name, kind, blocks) in enumerate(sections):
        page = page_bytes(i, blocks)
        data = R.encode_page(page)
        hulls.append(S.hull_from_blocks(i, len(ssb), S.parse_blocks(page)))
        ssb += data
        pages.append((page, len(data) // S.CHUNK))
    # the sdb
    tables = []
    for i, (name, kind, blocks) in enumerate(sections):
        t = [0] * S.NUM_TYPES
        for typ, idx, _ in blocks:
            if typ not in (T_IMAGE, T_LPAGE):
                t[typ] = max(t[typ], idx + 1)
        tables.append(t)
    shared_t = [0] * S.NUM_TYPES
    shared_t[T_IMAGE], shared_t[T_LPAGE] = lay["images"], lay["lpages"]
    out = bytearray(S.HDR.pack(COOKIE, checksum, len(sections), len(sections), len(hulls), 0, *shared_t))
    for i, (name, kind, blocks) in enumerate(sections):
        out += S.SEC.pack(name.encode("ascii").ljust(16, b"\0"), 1, 1, i, i, *tables[i])
    out += bytes(-len(out) % 16)
    for i, (name, kind, blocks) in enumerate(sections):
        lo, hi = course_box(ir) if kind == "course" else ([0.0] * 3, [0.0] * 3)
        out += S.NODE.pack(*[struct.unpack("<I", struct.pack("<f", x))[0] for x in lo + [1.0] + hi + [1.0]],
                           *([0] * 12), -1, -1, -1, 0)
    for h in hulls:
        out += S.HULL.pack(h["blocks"], h["index"], h["offset"], h["total"], *h["counts"])
    return bytes(out), bytes(ssb), lay, pages, checksum


def course_box(ir):
    lo, hi = [math.inf] * 3, [-math.inf] * 3
    np_ = ir.native.get("patches")
    for k, p in enumerate(ir.patches):
        box = list(np_[k][7:13]) if np_ else derived_bounds(p[0:48])[1]
        for j in range(3):
            lo[j] = min(lo[j], box[j])
            hi[j] = max(hi[j], box[3 + j])
    return lo, hi


def world_checksum(sections):
    """The header's m_uiCheckSum (the key type-16 blocks must carry): the first word of the sha256 of the sections'
    non-script blocks. Deterministic, specific to the world."""
    h = hashlib.sha256(b"SSX3TRACKKEY\0")
    for i, (name, kind, blocks) in enumerate(sections):
        for t, idx, data in blocks:
            if t != T_WSCRIPT:
                h.update(struct.pack("<BIII", i, t, idx, len(data)) + data)
    return struct.unpack("<I", h.digest()[:4])[0]


def ids(sections, unsupported, beh=None, sky=None):
    """(sim id, full id) of the compiled world (PLAN 6): sha256 over the decompressed blocks, keyed by section name,
    type and RID, in that order; the sidecar's sim sections (none in schema 1); the manifest's unsupported list; the
    runtime sim-ABI version. The full id adds the render blocks (textures, lights, audio) and the sky member (@p sky,
    render only; absent, the id is unchanged)."""
    def one(render):
        h = hashlib.sha256(b"SSX3TRACKID\0" + struct.pack("<II", SIM_ABI, 1 if render else 0))
        rows = []
        for i, (name, kind, blocks) in enumerate(sections):
            for t, idx, data in blocks:
                if t in RENDER_TYPES and not render:
                    continue
                sec = name if t not in (T_IMAGE, T_LPAGE) else "\xff"
                rows.append((sec, t, idx, data))
        seen = set()
        for sec, t, idx, data in sorted(rows, key=lambda r: (r[0], r[1], r[2])):
            if (sec, t, idx) in seen:       # a shared texture stored in two pages counts once
                continue
            seen.add((sec, t, idx))
            h.update(sec.encode("latin-1").ljust(16, b"\0") + struct.pack("<III", t, idx, len(data)) + data)
        if beh:                             # the behaviour member (IR 1.2's reset volumes), when there is one
            h.update(struct.pack("<II", 1, len(beh)) + beh)
        else:
            h.update(struct.pack("<I", 0))  # no sidecar sim sections: the schema 1 / 1.1 form
        h.update(I.canonical_json(unsupported))
        if render and sky:                  # the sky member (IR 1.5's clear colour): render only
            h.update(struct.pack("<II", 2, len(sky)) + sky)
        return h.hexdigest()
    return one(False), one(True)


def budget(lay, pages):
    """The budget report (PLAN 3.5, T0.md 8.6): per section the page and the pool blocks, the textures, the heap."""
    rep = {"sections": [], "texture_ids": lay["images"] + lay["lpages"], "texture_ids_max": BIND_IDS}
    heap = sum(len(d) for d in lay["shared"].values())
    for (name, kind, blocks), (page, chunks) in zip(lay["sections"], pages):
        nblk, largest = pools(blocks, kind)
        heap += sum(len(d) for t, _, d in blocks if t == T_PATH)
        rep["sections"].append({"name": name, "kind": kind, "page_bytes": len(page), "chunks": chunks,
                                "blocks": len(blocks), "pool": "%d KB" % (POOL_BLOCK[kind] >> 10),
                                "pool_blocks": nblk, "pool_blocks_max": POOL_COUNT[kind], "largest": largest,
                                "largest_max": POOL_BLOCK[kind]})
    rep["heap_bytes"] = heap
    rep["heap_max"] = HEAP
    return rep


def budget_problems(rep):
    """[(level, text)]: level "error" breaks a host limit, "warn" is near one."""
    out = []
    for s in rep["sections"]:
        if s["largest"] >= s["largest_max"]:
            out.append(("error", "%s: a resource of %d bytes does not fit a %s pool block" % (
                s["name"], s["largest"], s["pool"])))
        if s["pool_blocks"] > s["pool_blocks_max"]:
            out.append(("error", "%s: %d pool blocks of %s, the host has %d" % (
                s["name"], s["pool_blocks"], s["pool"], s["pool_blocks_max"])))
        elif s["kind"] == "course" and s["pool_blocks"] > POOL_WARN:
            out.append(("warn", "%s: %d pool blocks (above %d of the host's 96)" % (
                s["name"], s["pool_blocks"], POOL_WARN)))
        if s["blocks"] > 0xFFFF:
            out.append(("error", "%s: %d blocks in one page (max 65535)" % (s["name"], s["blocks"])))
    if rep["texture_ids"] > rep["texture_ids_max"]:
        out.append(("error", "%d bound texture ids (images + light pages), the engine binds %d (D14: raise on the "
                    "host)" % (rep["texture_ids"], rep["texture_ids_max"])))
    if rep["heap_bytes"] > rep["heap_max"] // 2:
        out.append(("warn", "shared textures and path file: %d bytes of the 48 MB heap" % rep["heap_bytes"]))
    return out


def section_names(ir, course, sky):
    kind = ir.manifest.get("event", {}).get("kind")
    course = (course or COURSE_OF.get(kind, "")).upper()
    sky = (sky or SKIES[0]).upper()
    if course not in COURSE_BE or COURSE_BE[course] not in KIND_BE.get(kind, ()):
        raise CompileError("the course section %r is not a retail %s section (T0.md 8.3)" % (course, kind))
    if sky not in SKIES:
        raise CompileError("the sky section %r is not ASKY .. ESKY" % sky)
    return course, sky


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("ir", help="the IR directory")
    ap.add_argument("--out", required=True, help="the mount folder (gitignored or scratch)")
    ap.add_argument("--name", help="the engine name (default: the manifest's)")
    ap.add_argument("--modes", help="the event modes the world serves, a comma list of freeride, race, freestyle "
                    "(default: the manifest's event.modes); other instances and rails are left out")
    ap.add_argument("--course", help="the course section's name (default by the event kind: ARA1 / ASS1 / ABA1 / BHP1)")
    ap.add_argument("--sky", help="the sky section's name (default ASKY)")
    ap.add_argument("--report", help="write the budget report and ids here (JSON)")
    ap.add_argument("--no-validate", action="store_true", help="skip the validator (tests only)")
    a = ap.parse_args()
    try:
        ir = I.read(a.ir, check_canonical=True)
        if not a.no_validate:
            import validate
            errs = validate.validate_ir(ir, Path(a.ir), quiet=True)
            if errs:
                for e in errs[:20]:
                    print("compile: invalid: %s" % e, file=sys.stderr)
                return 1
        name = a.name or ir.manifest["engine"]
        modes = a.modes.split(",") if a.modes else ir.manifest.get("event", {}).get("modes", [])
        if not modes or any(m not in MODE_BITS for m in modes):
            raise CompileError("--modes %s: a comma list of %s" % (a.modes, ", ".join(MODE_BITS)))
        course, sky = section_names(ir, a.course, a.sky)
        ir = mode_view(ir, modes)
        sdb, ssb, lay, pages, checksum = build(ir, course, sky, modes)
    except (I.IRError, CompileError, shape.ShapeError, OSError) as e:
        print("compile: %s" % e, file=sys.stderr)
        return 1
    rep = budget(lay, pages)
    probs = budget_problems(rep)
    low = name.lower()
    members = [("data/worlds/%s.sdb" % low, sdb), ("data/worlds/%s.ssb" % low, ssb)]
    members += SND.members(ir, low, lay["stats"].get("handles_ir"))     # the sounds (round R2C)
    crw = SND.crowd_member(ir, low, lay["stats"].get("handles_ir"))     # the crowds (round R2D)
    if crw:
        members.append(crw)
    try:
        ptc = PTC.member(ir, low, lay["stats"].get("handles_ir"), PTC_MARK)     # the particles (round R2F)
    except PTC.PtcError as e:
        print("compile: %s" % e, file=sys.stderr)
        return 1
    if ptc:
        members.append(ptc)
    try:
        scn = PTC.screens_member(ir, low, lay["stats"].get("handles_ir"))     # the flags and screens (round R2H)
    except PTC.PtcError as e:
        print("compile: %s" % e, file=sys.stderr)
        return 1
    if scn:
        members.append(scn)
    ogc = PTC.crowdbox_member(ir, low, lay["stats"].get("handles_ir"),     # SSX 2000's crowd stands (round OM3)
                              lay["stats"].pop("rail_ids", {}))          # and its leader-following car (OM4)
    if ogc:
        members.append(ogc)
    try:
        lfx = PTC.lens_member(ir, low)      # the lights' lens effect (round R2K)
    except PTC.PtcError as e:
        print("compile: %s" % e, file=sys.stderr)
        return 1
    if lfx:
        members.append(lfx)
    try:
        beh = behaviour_member(ir, lay["stats"].pop("handles_ir", None), lay["stats"].get("toggle_scripts"))
    except CompileError as e:
        print("compile: %s" % e, file=sys.stderr)
        return 1
    if beh:
        members.append(("data/worlds/%s.beh" % low, beh))
    sky_m = sky_member(ir)
    if sky_m:
        members.append(("data/worlds/%s.sky" % low, sky_m))
    big = R.write_big(BIG_TRAILER, members)
    sim, full = ids(lay["sections"], ir.manifest.get("unsupported", []), beh, sky_m)
    sha = lambda b: hashlib.sha256(b).hexdigest()
    rep.update({"compiler": COMPILER_VERSION, "sim_abi": SIM_ABI, "ir_hash": I.ir_hash(a.ir), "sim_id": sim,
                "full_id": full, "big_sha256": sha(big), "sdb_sha256": sha(sdb), "ssb_sha256": sha(ssb),
                "checksum": "%08x" % checksum, "engine": name, "row": "%d/%d/-1" % (COURSE_BE[course],
                                                                                 44 + SKIES.index(sky)),
                "modes": sorted(set(modes), key=list(MODE_BITS).index),
                "patches": len(ir.patches) - lay["stats"].get("patches_out", 0),
                "reset_volumes": len((ir.race or {}).get("reset_volumes", [])),
                "behaviours": len((ir.behaviours or {}).get("behaviours", [])),
                "beh_sha256": sha(beh) if beh else None,
                "sky_clear": (ir.sky or {}).get("clear_colour")})
    imap = lay["stats"].pop("instances_ir", None)
    pmap = lay["stats"].pop("patches_ir", None)
    rep["derived_match"] = lay["stats"]
    if pmap is not None:
        rep["patches_ir"] = pmap        # compiled patch k = IR patch pmap[k] (IR 1.8: some left out by mode)
    if imap is not None and len(imap) != len(ir.instances):
        rep["instances_ir"] = imap      # compiled instance k (course and sky, in order) = IR instance imap[k]
    for s in rep["sections"]:
        print("compile: %-5s %-5s page %9d bytes, %4d chunks, %5d blocks; pool %s: %d of %d blocks, largest %d" % (
            s["name"], s["kind"], s["page_bytes"], s["chunks"], s["blocks"], s["pool"], s["pool_blocks"],
            s["pool_blocks_max"], s["largest"]))
    print("compile: texture ids %d of %d (images %d, light pages %d); heap %d bytes" % (
        rep["texture_ids"], BIND_IDS, lay["images"], lay["lpages"], rep["heap_bytes"]))
    if ir.has_objects():
        st = lay["stats"]
        nb = {t: sum(1 for _, _, bl in lay["sections"] for b in bl if b[0] == t) for t in (T_MODEL, T_INST, T_SPLINE,
                                                                                          T_COLLIDE)}
        print("compile: objects (modes %s): %d models, %d instances (%d left out by mode of %d mode-masked), "
              "%d collide models, %d splines (%d rails left out by mode, %d inactive)" % (
                  ",".join(rep["modes"]), nb[T_MODEL], nb[T_INST], st.get("instances_out", 0),
                  st.get("mode_masked", 0), nb[T_COLLIDE], nb[T_SPLINE], st.get("rails_out", 0),
                  st.get("rails_inactive", 0)))
        if st.get("spheres"):
            print("compile: spheres as meshes: %d spheres in %d bodies" % (st["spheres"], st["bodies"]))
        if st.get("own_collision"):
            # round T5F12: animated instances that keep their own record, and the copies made in node order
            print("compile: own collision: %d animated instances, %d records in node order; %d animated models' "
                  "boxes hold their poses" % (st["own_collision"], st.get("node_records", 0), st.get("anim_boxes", 0)))
    masked = sum(1 for p in ir.patches if I.patch_modes(p) != I.MODES_ALL)
    if masked:
        print("compile: patches left out by mode: %d (of %d mode-masked)" % (lay["stats"].get("patches_out", 0),
                                                                             masked))
    if ir.native.get("patches"):
        st = lay["stats"]
        print("compile: native hints used; derived = retail on %d / %d / %d of %d patches (sphere / box / corners), "
              "all within 1 cm on %d" % (st["sphere"], st["box"], st["corners"], len(ir.patches), st["near"]))
    for lvl, text in probs:
        print("compile: %s: %s" % (lvl, text), file=sys.stderr if lvl == "error" else sys.stdout)
    if any(lvl == "error" for lvl, _ in probs):
        return 1
    dst = Path(a.out) / "DATA" / "WORLDS" / ("%s.BIG" % name.upper())
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(big)
    print("compile: %s: %d bytes, sha256 %s (sdb %s, ssb %s); location 22 row %s" % (
        dst, len(big), sha(big)[:16], sha(sdb)[:16], sha(ssb)[:16], rep["row"]))
    print("compile: sim id %s" % sim)
    print("compile: full id %s" % full)
    if a.report:
        Path(a.report).write_bytes(I.canonical_json(rep))
    return 0


if __name__ == "__main__":
    sys.exit(main())
