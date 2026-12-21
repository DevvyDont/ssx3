#!/usr/bin/env python3
"""Track import T1-T2: SSX Tricky -> the Track IR: terrain (T1), objects (T2) (docs/tracks/TRICKY.md, IR.md 10-11).

    python3 -I tools/tracks/importers/tricky/importer.py (--iso ISO | --disc DIR) [--world GARI] COMMAND
        info              the world's members, the PBD tables (offsets, counts, spans), the AIP lanes
        survey            every world's PBD: the round trips and the surface values in use
        check             every round trip and claim TRICKY.md makes, on the disc; exits 1 on a failure
        import -o DIR     write the IR: patches, textures, light pages, the starts; materials, models, instances,
                          collision, rails and the sky's geometry (schema 1.1, world_objects.py)

The disc is the user's own SSX Tricky (NTSC-U, SLUS_203.26, VER 1.00), read only; members are checked against the
hashes this importer knows (`--any-revision` lets an unknown one through, named in the manifest). The output is
game-derived data: write it to the user's cache or a gitignored scratch folder, never to git. Standard library only;
two runs give byte-identical output.
"""
import argparse
import hashlib
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))                 # -I leaves the script's folder out of sys.path
sys.path.insert(1, str(HERE.parents[1]))      # tools/tracks: ir.py
import aip  # noqa: E402
import cofb  # noqa: E402
import disc as discmod  # noqa: E402
import ltg  # noqa: E402
import pbd  # noqa: E402
import mesh  # noqa: E402
import refpack  # noqa: E402
import ssf  # noqa: E402
import ssh  # noqa: E402
import race  # noqa: E402
import behaviours  # noqa: E402
import crowds  # noqa: E402
import lensfx  # noqa: E402
import particles  # noqa: E402
import sounds  # noqa: E402
import surfaces  # noqa: E402
import scripts  # noqa: E402
import screens  # noqa: E402
import world_objects  # noqa: E402
import worldconf  # noqa: E402

IMPORTER_VERSION = 51           # 4: the race chunk (IR 1.2: AI paths, race lines, reset volumes; T3A); 5: jump
                                # speeds converted, gaps as reset_zone_end (T4A); 6: every course world, untextured
                                # materials, instance scales, faces oriented by their stored normals, ridden pieces'
                                # surfaces, the event modes from the data (T6A); 7: the behaviours chunk (IR 1.3:
                                # forces, doors, the lap gate; T5A); 8: the rider rules (IR 1.4: Tricky's take-off,
                                # no early damping and no vertical loss), dead-end AI paths extended past the finish
                                # (T5B); 9: the sky's clear colour (IR 1.5) and light (255) from SLUS_203.26 (R4);
                                # 10: mesh reset volumes, LapBoost / TubeEndBoost data, the lap marker (IR 1.6, T5C)
                                # 11: the PBD's model animations as node anims (anim.py; R2A2A); 12: the effect
                                # chains as world scripts, hidden triggers, material flipbooks (IR 1.7, R2A2B)
                                # 13: Tricky's per-mode objects (IR 1.8, R3): the LTG's gem tail Showoff only,
                                # patch flag bit 31 as the patch's modes (Showoff only), rails in those boxes too
                                # 14: hit effects (IR 1.9, R2B): MeshAnim, Counter, slot 4 as the expire script,
                                # hit-only meshes and drawn boxes, the shatter twins hidden, Cracked for pc/tracks
                                # 15: Showoff (IR 1.10, T5F): the .sop's paths, lanes and time gates (checkpoints)
                                # and the clock as race_freestyle; the gems' pickups (behaviour `pickup`)
                                # 16: the sounds chunk (IR 1.11, R2C): the course bank's subset, script sounds as
                                # PlayAudio, the ADL's hit sounds
                                # 17: the ADL's ambient emitters, the crowd and swap banks, the crowds (IR 1.12,
                                # R2D)
                                # 18: Showoff's medal thresholds as race_freestyle's rules.medals (IR 1.13, T5F4)
                                # 19: the forces as Tricky tests them (IR 1.14, R2E): the object's own box or mesh,
                                # its world box, the test (sphere vs box / mesh, or the world boxes alone)
                                # 20: Tricky's particle emitters (IR 1.15, R2F): the particles chunk, the scripts'
                                # emitters as PlayAudio fires
                                # 22: the pickups as Tricky tests them (IR 1.17, R2G): the gem's own box, its world
                                # box, the test (sphere vs box)
                                # 24: Tricky's flags and jumbotron screens (IR 1.19, R2H): the screens chunk
                                # (screens.py), the boosts' particle rows with their boxes (`boost`)
                                # 25: Tricky's jump word decoded (km/h from bit 2, two trick flags); its reset
                                # placement and path switch ported as rider_rules reset_in_place / path_scoring
                                # (IR 1.20, R4), held at SSX 3's rules (true) for now (R4B)
                                # 26: the speed and trick boosts as pickups (IR 1.21, R5): `effect` speed_boost /
                                # trick_boost, their particle rows `pickup` rows (no box); rider rule
                                # powerup_keeps_top_speed false (Tricky's 0x1179a4)
                                # 27: Tricky's AI catch-up as the manifest's catch_up (IR 1.22, R4C): the course's
                                # early distance and threshold offset
                                # 28: rider_rules rail_body_spheres false (IR 1.23, R4D: Tricky's rail spheres); a
                                # MeshAnim's start velocity (Merqury's sewer wall breaks: its trigger is emitted)
                                # 29: the crowd bank keeps CROWD.INF's cheer patches (the .eam programs; R2I)
                                # 30: a grind rail takes handplants by its SSX 3 surface, as SSX 3's own rails
                                # (metal, wood, ice; T5F5b)
                                # 31: a box pickup on an animated part (a gem's spin) carries the part, its box
                                # and Tricky's pairing cube (IR 1.24; T5F6)
                                # 32: a material with flag 0x40000 is translucent (Tricky's depth-sorted list), 0x20000
                                # cut-out (T5F6B: the glass's flicker)
                                # 35: a UVScroll's mode 2 as AddUVScroll Type 2 (the jumbotrons' slats turn back; R2J)
                                # 37: the lens chunk (IR 1.29, R2K): Tricky's per-light LensFX (lensfx.py)
                                # 38: a hit chain's steps after a wait on the owner's Debounce and its expire script;
                                # solid records whose hits run a chain `report` (IR 1.30; T5F9, TRICKY.md 37)
                                # 39: a chain's event record (21) runs the SSF event's records: the shortcut
                                # gates' BreakLogo, Pipedream's BreakWall_ (T5F11, TRICKY.md 39)
                                # 42: reset objects as Tricky tests them (IR 1.32, T5F15): a mesh's triangles in
                                # its node frames, front-wound, one- or two-sided; a box object's LOD boxes; the
                                # world box (TRICKY.md 42)
                                # 43: rider_rules start_lane_by_index and moving_ground_board_fx false (IR 1.46,
                                # round TS: Tricky's centred start lanes, no board effects on a moving object;
                                # TRICKY.md 44)
                                # 44: round MX2 (TRICKY.md 46): a boost volume's hit sound (IR 1.47's sounds
                                # `force_hits`: Megaplex's conveyor and tube boosts); a TexFlip with a duration is
                                # MakeDebounce + AddTexFlip (Megaplex's buttons show their press)
                                # 45: round RG (fork issue #59): the sky's materials clamp u and v, as SSX 3's own
                                # skies' do: each dome piece maps one whole image over 0..1 (no seam lines)
                                # 46: round TK (TRICKY.md 47.2): the start lights on SSX 3's countdown (IR 1.49's
                                # functions StartlightBegin / StartgateOpen from the CountDownStart event)
                                # 47: round TK (TRICKY.md 47.1): Tricky's own Rollers as AddRoller collide scripts
                                # (the crash bags, cones, cans: scripts' `roller`, Tricky's init 0x13d6c0) and rider
                                # rule response_before_hit_script false (0x125088: the hit chain before the response);
                                # rider rule roller_solid_to_rider false (0x13d6c0, 0x125290: a rolling Roller leaves
                                # the riders' collision, IR 1.51)
                                # 48: round TRK (TRICKY.md 48.1, fork issue #90): a ridden object drawn only with
                                # cut-out materials whose record names StandardSnow (1) is a grating: metal (Tokyo
                                # Megaplex's end grate, metal in SSX (2000)'s Megaplex)
                                # 49: round AK (TRICKY.md 49): the mode events' record 25 switches a spline (a rail),
                                # not an instance: the drawn-only instances it hid show (the bars and helicopter of
                                # Alaska's gate for lanes 0-2, the start areas' stands, flags, crowds); those a rider
                                # can touch stay held (world_objects.HOLD_SPLINE_MISREAD)
                                # 50: round AK2 (TRICKY.md 50): the held instances show (their collision, triggers
                                # and scripts as Tricky's data has them); every rail takes Tricky's modes from the
                                # type-25 lists, not the boxes around it; a chain's record 25 is SSX 3's Rail
                                # (Mesa's fallen trees: off from the countdown, on 3.56 s after the trigger's hit)
                                # 51: round PF1 (TRICKY.md 51): an object the IR leaves out keeps its ambient
                                # emitters (placed at its PBD position: IR 1.55's sounds `at`; 0x22b370 tests no
                                # object flag) and its start chain's particle emitters (`world` rows at its PBD
                                # matrix): Alaska's fan-ramp clouds and wind, Megaplex's air shafts' gusts and fans
SERIAL, VER = "SLUS_203.26", "1.00"
# sha256 of each disc member this importer reads, for the one revision it knows (SSX Tricky NTSC-U 1.00)
KNOWN = {
    "DATA/MODELS/ALASKA.BIG": "cd0efbae1050980227b316471002960994bb2cd3b4892b1a2630bc590bb5916b",
    "DATA/MODELS/ALOHA.BIG": "7fe1ab081f72c76af831ad7cd319162c1163a1cf0f2a700e1a7be75d78298f9c",
    "DATA/MODELS/ELYSIUM.BIG": "58d409a183da52c03eae98c4a4997d9931e254a3588ec1b4f173888b5a5b9d40",
    "DATA/MODELS/GARI.BIG": "676276e83e145192e72d432d656ef219dc0a8f3539ff8e5345607fbeedb8f990",
    "DATA/MODELS/MEGAPLE.BIG": "3cd86ccfe1c6206f71525cc9b97aac6fed6eb1c1b3cb974f66a62f48bc08d35c",
    "DATA/MODELS/MERQUER.BIG": "030dac60276e0a23b8c6568725f4456591378a7b5ccb534416b7fcbb6389b87f",
    "DATA/MODELS/MESA.BIG": "d9079f318c48a8686035715d0795daf441bc71fd155ff50c5b3b3ef435aa9186",
    "DATA/MODELS/PIPE.BIG": "54159365c854ee74140c009200b83b166a237055450399d7cfb4c242d3407d1d",
    "DATA/MODELS/SNOW.BIG": "6fdc21c54a2a504c1ffb38de415b54828a68441dcaa3e1e2fb61f12ac8e06fc1",
    "DATA/MODELS/TRICK.BIG": "d500991dfff124f8d87feabbe8ffbb648dfa4016b6582b72d3090e798ec11a11",
    "DATA/MODELS/UNTRACK.BIG": "83eee144d3d9127fc91a93f911e935774986e19e939aa831b4e2c9af44e7cde1",
}
# The 11 course worlds (SSXFE, the front end, is not a course). The code is the members' prefix and the engine name
# TRK_<CODE> (1-15 characters with a _F / _R / _S suffix: pc/tracks/devtrack.cpp); the titles are the executable's
# course names (TRICKY.md 12). Which event modes a world has comes from its data (event_modes), not from this table.
WORLDS = {
    "ALASKA": {"code": "alaska", "slug": "tricky-alaska", "engine": "TRK_ALASKA", "title": "Alaska", "peak": 0},
    "ALOHA": {"code": "aloha", "slug": "tricky-aloha-ice-jam", "engine": "TRK_ALOHA", "title": "Aloha Ice Jam",
              "peak": 0},
    "ELYSIUM": {"code": "elysium", "slug": "tricky-elysium-alps", "engine": "TRK_ELYSIUM", "title": "Elysium Alps",
                "peak": 0},
    "GARI": {"code": "gari", "slug": "tricky-garibaldi", "engine": "TRK_GARI", "title": "Garibaldi", "peak": 0},
    "MEGAPLE": {"code": "megaple", "slug": "tricky-tokyo-megaplex", "engine": "TRK_MEGAPLE", "title": "Tokyo Megaplex",
                "peak": 0},
    "MERQUER": {"code": "merquer", "slug": "tricky-merqury-city", "engine": "TRK_MERQUER", "title": "Merqury City",
                "peak": 0},
    "MESA": {"code": "mesa", "slug": "tricky-mesablanca", "engine": "TRK_MESA", "title": "Mesablanca", "peak": 0},
    "PIPE": {"code": "pipe", "slug": "tricky-pipedream", "engine": "TRK_PIPE", "title": "Pipedream", "peak": 0},
    "SNOW": {"code": "snow", "slug": "tricky-snowdream", "engine": "TRK_SNOW", "title": "Snowdream", "peak": 0},
    "TRICK": {"code": "trick", "slug": "tricky-trick-tutorial", "engine": "TRK_TRICK", "title": "Trick Tutorial",
              "peak": 0},
    "UNTRACK": {"code": "untrack", "slug": "tricky-untracked", "engine": "TRK_UNTRACK", "title": "Untracked",
                "peak": 0},
}
# Tricky's AI catch-up (TRICKY.md 29, round R4C): its race manager's rivals and thresholds (0x115100) add a course
# value to the thresholds and change them while the human's best progress is under a course distance, both picked by
# the course index (the course table 0x332f28: 0 Garibaldi .. 11 Alaska; COURSE below) through the jump table
# 0x3650e0 (the cases 0x115624-0x115710): (early distance, offset) as f32 bits. Indices 6, 7, 9, 10 and any other: 0, 0.
CATCHUP = {0: (0x4808b96e, 0x44bf8baf), 1: (0x47f44e8c, 0x4462eb01), 2: (0x481b5ae0, 0x43d2970c),
           3: (0x4806ce23, 0xc3fc1dbc), 4: (0x480ab338, 0x43fbbc71), 5: (0x47fffad0, 0x423ac82b), 8: (0x471c4b72, 0),
           11: (0x481c4922, 0)}
CATCHUP_SITE = "elf:0x115100"
COURSE = {"gari": 0, "snow": 1, "elysium": 2, "mesa": 3, "merquer": 4, "aloha": 5, "pipe": 6, "untrack": 7,
          "megaple": 8, "trick": 10, "alaska": 11}     # the course table 0x332f28's indices by code
LM_PAGE = 128           # light page size in texels (TRICKY.md 3.4)
PATCH_FLAGS = 0x29      # the patch flag word's low bits: 0x29 on every patch of the 11 courses, meaning unknown
PATCH_SHOWOFF = 1 << 31  # the patch flag word's bit 31: drawn and solid in Showoff only (TRICKY.md 19; SLUS_203.26's
                         # patch draw 0x2008f8 and terrain query 0x25aff8 skip it outside game modes 3 / 5)
LM_INSET = 0.5          # texels: Tricky bakes a tile's edge texels on the patch's edges (TRICKY.md 3.4)

# Tricky's take-off rules where they differ from SSX 3's (IR.md 14; RECON_U.md 1.4, read in SLUS_203.26, the NTSC-U
# ELF this importer knows): its form of cRider::applyJumpPop returns after the take-off event, so neither of SSX 3's
# later penalties exists in Tricky, on any course.
RULE_SITE = {"early_takeoff_damping": "elf:0x1284e0", "vertical_takeoff_loss": "elf:0x1284e0",
             "reset_in_place": "elf:0x118f10", "path_scoring": "elf:0x118830",
             "powerup_keeps_top_speed": "elf:0x1179a4", "rail_body_spheres": "elf:0x10c000",
             "start_lane_by_index": "elf:0x1112f4", "moving_ground_board_fx": "elf:0x25c5a0",
             "response_before_hit_script": "elf:0x125088", "roller_solid_to_rider": "elf:0x125290"}
# reset_in_place / path_scoring: Tricky's rules are ported (pc/tracks/aipath.cpp) but held at SSX 3's (true): R4B's
# passive Merqury (TRICKY.md 27.6), R4C's racing-human gate (29.5: Elysium's rail) and R4D's (30.5: Tricky's rail
# spheres free Elysium, but with both on the human is slower on 6 courses, Elysium among them)
RIDER_RULES = {"early_takeoff_damping": False, "vertical_takeoff_loss": False, "reset_in_place": True,
               "path_scoring": True, "powerup_keeps_top_speed": False, "rail_body_spheres": False,
               "start_lane_by_index": False, "moving_ground_board_fx": False, "response_before_hit_script": False,
               "roller_solid_to_rider": False}
RULE_EVIDENCE = {
    "early_takeoff_damping": "Tricky's take-off (0x1284e0) has no early take-off damping: SSX 3 scales the velocity "
                             "by 0.694 within 0.54 s of a landing off its superpipes (RECON_U.md 1.4.1)",
    "vertical_takeoff_loss": "Tricky's take-off (0x1284e0) has no vertical-wall step: SSX 3 scales a take-off from a "
                             "vertical wall by 0.8 unless the patch carries flag 0x20, as its superpipes do "
                             "(RECON_U.md 1.4.1)",
    "reset_in_place": "Tricky's reset request (0x118f10) keeps a lead of the rider's speed x 0.8003 s; its "
                      "switchToResetPath (0x118c08) picks the reset path at the point that far along the rider's AI "
                      "path, and its getResetPos (0x196758) lands there with no offset, past a jump zone's end when "
                      "inside one: SSX 3 resets at the rider's own path position + 50 cm (TRICKY.md 27)",
    "path_scoring": "Tricky's path switch (0x118830) picks the AI path by distance (the probe 800 cm ahead along the "
                    "velocity, the path's point 800 cm on) less a bonus for a computer by the path's weight (extra "
                    "100), with no occupancy, difficulty or random term: SSX 3's cComputer::scorePath (TRICKY.md 27)",
    "powerup_keeps_top_speed": "Tricky's rider update (0x1179a4) caps the ground speed at 3347.22 while the speed "
                               "boost's timer (rider +308, record 17) runs, the cap of a boost with the meter above "
                               "2/3: SSX 3's terminal velocity (cRider::updateTerminalVelocity) ignores its power-up "
                               "timer (TRICKY.md 28)",
    "rail_body_spheres": "Tricky's rail step (0x10b0d0, its tail at 0x10c000) sets the rider's sphere mask (rider "
                         "+1172: the sphere tree +1136, its mask +36) to 3 for both its object test (0x125088) and "
                         "its terrain test (0x126250): SSX 3's cRailslideMotion::resolve tests objects with mask 22, "
                         "the body spheres, and the terrain with 3 (TRICKY.md 30)",
    "start_lane_by_index": "Tricky's race start (0x1112f4) gives rider i of n (humans, then computers: the race "
                           "manager +136) the start lane i + (6 - n) / 2 (0x197ef8: the lane list of the .aip / .sop "
                           "start list, 0x198518), with that lane's paths (0x118068) and its start point (0x116ab8): "
                           "a 1v1 rides lanes 2 and 3; SSX 3's cRider::initPath gives rider i start point i "
                           "(TRICKY.md 44)",
    "moving_ground_board_fx": "Tricky's object contact (0x25c5a0) is type 2 when the object's record has a surface "
                              "and the model object hit is animated (+16 of its object entry), else 0 (type 1, "
                              "surface 10, with no surface); its board spray (0x132704) and its two board effect "
                              "steps (0x12e040, 0x12e138) are off in contact type 2: a moving object lays no trail "
                              "or spray, while its surface keeps the physics and the sound; SSX 3's board effects "
                              "follow the surface alone (TRICKY.md 44)",
    "response_before_hit_script": "Tricky's rider-object test (0x125088) runs the object's hit chain (0x13bd40) "
                                  "before its solid response (0x125a00), and only if the object is still solid then; "
                                  "a contact with an object whose node does not rebound (vtable +84) takes the soft "
                                  "branch (0x125b70): the rebound sqrt(max(0, (vn k)^2 - (1 - grip) k)) - vn k, k = "
                                  "1 / (rider mass / bounce + 1), as SSX 2000's 0x10ffc4; SSX 3 responds first "
                                  "(TRICKY.md 47)",
    "roller_solid_to_rider": "Tricky's Roller init (0x13d6c0) moves its instance from the static collision (flags "
                             "&= ~0x22, |= 0x45) and the rider-object test (0x125290) meets a node of kind 0 (a "
                             "Roller) through its own path: an impulse on the object (0x154338), its hit sound "
                             "(0x13f448), never a write to the rider; the first hit's response (0x125a00) still runs "
                             "(the soft branch: shouldRebound 0x17dda0 is the node kind, 0 for a Roller). SSX 3 keeps "
                             "a rolling body solid to the riders (TRICKY.md 47)"}


class ImportError_(Exception):
    pass


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


class World:
    """The decoded members of one world's COFB archive."""

    def __init__(self, disc, name, any_revision=False):
        if name not in WORLDS:
            raise ImportError_("world %s: not a Tricky course world (%s)" % (name, ", ".join(WORLDS)))
        self.name, self.info = name, WORLDS[name]
        serial, ver = disc.system_cnf()
        if (serial, ver) != (SERIAL, VER):
            raise ImportError_("disc %s VER %s: this importer knows %s VER %s" % (serial, ver, SERIAL, VER))
        self.serial, self.ver = serial, ver
        self.disc = disc                    # the executable's world table (the sky's clear colour, worldconf.py)
        self.path = "DATA/MODELS/%s.BIG" % name
        self.big = disc.read(self.path)
        digest = hashlib.sha256(self.big).hexdigest()
        self.revision_known = KNOWN.get(self.path) == digest
        if not self.revision_known and not any_revision:
            raise ImportError_("%s: sha256 %s is an unsupported revision" % (self.path, digest))
        self.members = [(n.split("/")[-1], refpack.unpack(raw)) for n, raw in cofb.members(self.big).items()]
        self.files = dict(self.members)
        self.origin_members = [{"path": self.path, "sha256": digest}]

    def member(self, suffix):
        """The member <code><suffix>. The light pages' name keeps at most 6 letters of a longer code (elysiu_L.ssh,
        megapl_L.ssh, merque_L.ssh, untrac_L.ssh: TRICKY.md 12), so "_L.ssh" also takes <code[:6]>_L.ssh."""
        name = self.info["code"] + suffix
        if name not in self.files and suffix == "_L.ssh":
            name = self.info["code"][:6] + suffix
        if name not in self.files:
            raise ImportError_("%s: no member %s" % (self.path, name))
        return self.files[name]


# ---- the IR -------------------------------------------------------------------------------------------------------

def _texture_entry(shape, role):
    img = ssh.image(shape)
    if img["type"] == 2:
        pal = ssh.palette(shape)
        return {"role": role, "format": "indexed8", "width": img["w"], "height": img["h"], "levels": [img["data"]],
                "palette": b"".join(bytes(c) for c in pal)}
    if img["type"] == 5:
        return {"role": role, "format": "rgba32", "width": img["w"], "height": img["h"], "levels": [img["data"]],
                "palette": None}
    raise ImportError_("shape %s: type %d has no IR format" % (shape["name"], img["type"]))


def build(world):
    import ir as irmod
    code, up = world.info["code"], world.name
    out = irmod.IR()
    unsupported = []

    # textures: the world's images, then its light pages, then the sky's images (index order = IR element order)
    tex_base = {}
    for member, role, src in (("%s.ssh" % code, "image", "SSH"), ("%s_L.ssh" % code, "lightmap", "L.SSH"),
                              ("%s_sky.ssh" % code, "image", "SKY.SSH")):
        shapes = ssh.read(world.member(member[len(code):]))["shapes"]
        tex_base[member] = len(out.textures)
        for i, shape in enumerate(shapes):
            e = _texture_entry(shape, role)
            if role == "lightmap" and (e["format"] != "rgba32" or e["width"] != LM_PAGE or e["height"] != LM_PAGE):
                raise ImportError_("tricky:%s_%s:shape:%d: a light page is not %d x %d rgba32"
                                   % (up, src, i, LM_PAGE, LM_PAGE))
            e["name"] = "%s:%s" % (member, shape["name"])
            out.textures.append(e)
            out.provenance["textures"].append({"id": "tricky:%s_%s:shape:%d" % (up, src, i) if src != "SSH"
                                               else "tricky:%s.SSH:shape:%d" % (up, i),
                                               "src": {"id": shape["name"], "format": ssh.image(shape)["type"]}})
    n_img = len(ssh.read(world.member(".ssh"))["shapes"])
    n_lm = len(ssh.read(world.member("_L.ssh"))["shapes"])

    # patches
    data = world.member(".pbd")
    h = pbd.header(data)
    for name in ("PF_COLLIDE", "PF_RESET", "PF_NO_COLLISION"):
        if not hasattr(irmod, name):
            raise ImportError_("tools/tracks/ir.py has no %s: the IR schema predates the reset flags" % name)
    inset = LM_INSET / LM_PAGE
    showoff = world_objects.MODE_BITS["ShowoffMode"]
    odd_flags = 0
    for i, p in enumerate(pbd.patches(data, h)):
        sid = "tricky:%s.PBD:patch:%d" % (up, i)
        surf, collide, reset = surfaces.lookup(p["surface"], sid)
        if not 0 <= p["texture"] < n_img:
            raise ImportError_("%s: texture %d of %d" % (sid, p["texture"], n_img))
        if not 0 <= p["lightmap"] < n_lm:
            raise ImportError_("%s: light page %d of %d" % (sid, p["lightmap"], n_lm))
        if any(c[3] != 1.0 for c in p["coef"]) or any(c[2:] != (1.0, 1.0) for c in p["uv"]):
            raise ImportError_("%s: a coefficient w or a uv z / w is not 1.0" % sid)
        coef = [v for c in p["coef"] for v in c[:3]]
        uv = [v for c in p["uv"] for v in c[:2]]
        u0, v0, du, dv = p["lm"]
        lm = [f32(u0 + inset), f32(v0 + inset), f32(du - 2 * inset), f32(dv - 2 * inset)]
        flags = (irmod.PF_COLLIDE if collide else irmod.PF_NO_COLLISION) | (irmod.PF_RESET if reset else 0)
        odd_flags += p["flags"] & ~PATCH_SHOWOFF != PATCH_FLAGS
        out.patches.append(tuple(coef + uv + lm + [tex_base["%s.ssh" % code] + p["texture"],
                                                   tex_base["%s_L.ssh" % code] + p["lightmap"], -1,
                                                   surf, flags, showoff if p["flags"] & PATCH_SHOWOFF
                                                   else irmod.MODES_ALL]))
        out.provenance["patches"].append({"id": sid, "src": {
            "surface": p["surface"], "texture": p["texture"], "lightmap": p["lightmap"], "shine": -1,
            "flags": p["flags"]}})
    if odd_flags:
        unsupported.append({"source": "tricky:%s.PBD:patch:flags" % up,
                            "what": "%d patch flag words other than 0x%x (bit 31 aside): meaning unknown, kept in "
                                    "provenance only" % (odd_flags, PATCH_FLAGS)})
    for k, o, c, span, rs in pbd.table_spans(data, h):
        if k != "patches":
            size = "%d bytes" % span if c is None else "%d entries, %d bytes" % (c, span)
            unsupported.append({"source": "tricky:%s.PBD:table:%s" % (up, k),
                                "what": "not imported in T1 (%s): T2 (objects) or later" % size})

    # the sky: textures only (geometry: gari_sky.pbd's model, not converted in schema 1)
    n_sky = len(ssh.read(world.member("_sky.ssh"))["shapes"])
    base = tex_base["%s_sky.ssh" % code]
    out.sky = {"textures": list(range(base, base + n_sky)), "materials": [], "geometry": "none"}
    sky = pbd.header(world.member("_sky.pbd"))
    unsupported.append({"source": "tricky:%s_SKY.PBD:models" % up,
                        "what": "the sky dome (%d model, %d materials): geometry arrives with meshes (IR 1.x)"
                                % (sky["counts"]["models"], sky["counts"]["materials"])})
    # the frame's clear colour behind the sky (IR 1.5; TRICKY.md 15): the executable's world table, not the world's
    # files; Tricky's sky model is an open band, and the player sees this colour above it
    try:
        clears, elf_sha = worldconf.read(world.disc)
    except (worldconf.WorldConfError, discmod.DiscError) as e:
        unsupported.append({"source": "tricky:%s" % worldconf.ELF_PATH,
                            "what": "the sky's clear colour: %s (the frame clears to black)" % e})
    else:
        out.sky["clear_colour"] = list(clears[code])
        if all(m["path"] != worldconf.ELF_PATH for m in world.origin_members):
            world.origin_members.append({"path": worldconf.ELF_PATH, "sha256": elf_sha})
        out.provenance["sky_clear"] = [{"id": "tricky:%s:%s" % (SERIAL, worldconf.SITES["table"]),
                                        "src": {"world": code, "evidence": worldconf.EVIDENCE}}]

    # starts: the AIP's six lanes; free ride starts on lane 0
    a = aip.decode(world.member(".aip"))
    lanes = aip.lanes(a)
    if len(lanes) != 6:
        raise ImportError_("tricky:%s.AIP: %d start lanes, expected 6" % (up, len(lanes)))
    for kind, lane, path, pos, d in [("freeride", 0) + lanes[0][1:]] + [("lane",) + ln for ln in lanes]:
        out.starts.append({"kind": kind, "index": lane, "pos": list(pos), "dir": list(d)})
        out.provenance["starts"].append({"id": "tricky:%s.AIP:path:%d:start" % (up, path), "src": {"id": path}})

    out.manifest = {
        "slug": world.info["slug"], "engine": world.info["engine"], "title": world.info["title"],
        "origin": {"game": "tricky", "serial": world.serial, "ver": world.ver,
                   "members": sorted(world.origin_members, key=lambda m: m["path"])},
        "importer": {"name": "tricky", "version": IMPORTER_VERSION},
        "license": "user-disc-derived",
        "event": {"kind": "race", "modes": []},             # modes: after the race chunk, below
        "event_scripts": "none",
        "peak": world.info["peak"],
        "unsupported": unsupported,
        "rider_rules": dict(RIDER_RULES),
        "catch_up": {"rule": "tricky", "early": "%08x" % CATCHUP.get(COURSE[world.info["code"]], (0, 0))[0],
                     "offset": "%08x" % CATCHUP.get(COURSE[world.info["code"]], (0, 0))[1]},
    }
    out.provenance["rider_rules"] = [{"id": "tricky:%s:%s" % (SERIAL, RULE_SITE[k]),
                                      "src": {"rule": k, "evidence": RULE_EVIDENCE[k]}} for k in sorted(RIDER_RULES)]
    out.provenance["catch_up"] = [{"id": "tricky:%s:%s" % (SERIAL, CATCHUP_SITE),
                                   "src": {"course": COURSE[world.info["code"]], "jump_table": "elf:0x3650e0"}}]
    if not world.revision_known:
        unsupported.append({"source": "tricky:%s" % world.path, "what": "an unknown disc revision (--any-revision)"})
    names = _map_names(world, "INTERNAL INSTANCES")
    sd = ssf.decode(world.member(".ssf"))
    sd["roller"] = True     # Tricky's own Rollers (scripts.translate; TRICKY.md 47)
    out.v11, out.v11_stats = world_objects.build(world, out, tex_base, unsupported, names, scripts.triggers(sd),
                                                 scripts.twins(sd), scripts.reporters(sd))
    # the race chunk (IR 1.2; TRICKY.md 10): the AI paths, the race lines, the reset objects; the starts' paths
    data = world.member(".pbd")
    pinst = pbd.table(data, "instances", pbd.decode_instance, pbd.INSTANCE.size, pbd.header(data))
    out.race = race.build(up, a, sd, pinst, names, out.starts, unsupported, out.provenance,
                          models=pbd.models(data)[0])
    # Showoff's race chunk (IR 1.10; round T5F, FREESTYLE.md): Tricky loads <world>.sop in place of the AIP in Showoff
    out.race_freestyle = showoff_race(world, up, sd, pinst, names, unsupported, out.provenance)
    # the scripts chunk (IR 1.7; TRICKY.md 18): the slot effects as SSX 3 world scripts
    ir_of = {}
    for k, p in enumerate(out.provenance["instances"]):
        if p["id"].startswith("tricky:%s.PBD:instance:" % up):
            ir_of[int(p["id"].rsplit(":", 1)[1])] = k
    inst, models = out.v11["instances"], out.v11["models"]

    def model_info(n):
        mi = inst[ir_of[n]][17] if n in ir_of else -1
        if mi < 0:
            return False, False, 0, 0
        m = models[mi]
        flips = [len(out.materials[x]["flip"]) for x in m["materials"] if "flip" in out.materials[x]]
        return any(nd.get("anim") for nd in m["nodes"]), bool(flips), len(m["materials"]), flips[0] if flips else 0
    cracked = []
    fires = particles.Fires(up, pinst)      # the emitters' fires (IR 1.15; TRICKY.md 24): script carriers first
    out.scripts, scripted = scripts.build(up, sd, ir_of.get, model_info, unsupported, out.provenance, cracked, fires,
                                          [i["matrix"] for i in pinst])
    # the behaviours chunk (IR 1.3; TRICKY.md 13): the boost volumes, the doors and their triggers, the lap gate
    out.behaviours = behaviours.build(up, sd, pinst, pbd.models(data)[0], names, race.decode_lines(a["group_b"]),
                                      unsupported, out.provenance, scripted, cracked)
    rail_start(up, out)     # round AK2 (TRICKY.md 50): the rails a chain switches on start off
    # the sounds chunk (IR 1.11; TRICKY.md 22): the course bank's patches the scripts and the objects' hits play
    forces = {b["instance"] for b in (out.behaviours or {}).get("behaviours", []) if b["kind"] == "force"}
    out.sounds, out.sound_bank, out.sound_banks = sounds.build(world, up, sd, data, pbd, unsupported, out.provenance,
                                                               forces)
    # the crowds chunk (IR 1.12; TRICKY.md 22.6): CROWD.SSH's images, the crowd models' materials, the CrowdBoxes
    out.crowds = crowds.build(world, up, out, sd, data, pbd, scripts, unsupported)
    # the particles chunk (IR 1.15; TRICKY.md 24): the emitters, their fires, PARTICLE.SSH's images they draw
    iid_of = lambda n: "tricky:%s.PBD:instance:%d" % (up, n) if n in ir_of else None
    out.particles, out.particle_images = particles.build(
        world, up, sd, fires, iid_of, scripts.slot_effect, unsupported, out.provenance, ssf.mode_hidden(sd))
    # the screens chunk (IR 1.19; TRICKY.md 26): Tricky's waving flags and the jumbotron's video
    out.screens, out.screen_frames = screens.build(world, up, sd, data, pinst, iid_of, names, world_objects._bake,
                                                   unsupported, out.provenance)
    # the lens chunk (IR 1.29; TRICKY.md 38): the ring, glow and star Tricky draws at its flagged lights
    out.lens, out.lens_image = lensfx.build(world, up, code, data, pbd, unsupported, out.provenance)
    # the event modes (round T6A): free ride and freestyle on every course (Showoff's objects where the SSF hides any
    # per mode; its events wait for T5), race where a race line reaches a finish (all 11 courses on the disc)
    fin = any(e[0] == "finish" for p in out.race["track_paths"] for e in p["events"])
    out.manifest["event"]["modes"] = ["freeride"] + (["race"] if fin else []) + ["freestyle"]
    return out


RAIL_START_LEFT = 180     # the countdown's first tick (AI ticks left: cCountdownHandler's 180, 120, 60, 0)


def rail_start(up, out):
    """Round AK2 (TRICKY.md 50): the rails off in every mode's event that an effect chain switches on later (Mesa's
    fallen trees: effect 221 turns them on 3.56 s after its trigger's hit; world_objects.rail_modes) start off. Tricky's
    mode event switches them off when the mode starts (0x149030); here the IR 1.48 countdown's one step runs SSX 3's
    Rail (Cmd 0: cRailManNode_addRail takes the rail out of the rail space) on every tick of the countdown, on the
    instance whose expire or collide script switches them on (it is in every mode's world). Switching off a rail that
    is off does nothing, so the step's repeats (and a restart's countdown) leave it off until the chain's Rail on. A
    free ride has no countdown: its rails start on."""
    off = out.v11_stats.get("rails_start_off", [])
    if not off:
        return
    sc = out.scripts
    on_by = {}
    for k, x in enumerate(sc["scripts"]):
        for f, a in x["calls"]:
            if f == "Rail" and a.get("Cmd") == 1:
                on_by.setdefault(a["SplineId"]["rail"], set()).add(k)
    owners = sorted({bd["instance"] for r in off for bd in sc["bindings"]
                     for ev in ("collide", "expire") if bd.get(ev) in on_by.get(r, ())})
    if len(owners) != 1 or any(r not in on_by for r in off):
        raise ImportError_("tricky:%s.SSF: rails %s start off; the scripts that switch them on are bound to %s"
                           % (up, off, owners or "nothing"))
    inst = out.v11["instances"][owners[0]]
    if inst[22] != 7:
        raise ImportError_("tricky:%s.SSF: rails %s start off on instance %d of modes %d (not every mode's)"
                           % (up, off, owners[0], inst[22]))
    src = "tricky:%s.SSF:modes:type25" % up
    sc["scripts"].append({"calls": [["Rail", {"SplineId": {"rail": r}, "Cmd": 0}] for r in off], "source": src})
    beh = out.behaviours if out.behaviours else {"behaviours": []}
    if any(b["kind"] == "countdown" for b in beh["behaviours"]):
        raise ImportError_("tricky:%s: a countdown already" % up)
    beh["behaviours"].append({"kind": "countdown", "steps": [{"left": RAIL_START_LEFT,
                                                              "script": len(sc["scripts"]) - 1}],
                              "source": src, "instance": out.provenance["instances"][owners[0]]["id"]})
    out.behaviours = beh


def showoff_race(world, up, sd, pinst, names, unsupported, prov):
    """Showoff's race chunk (IR 1.10, race_freestyle.json; round T5F, docs/tracks/FREESTYLE.md 1): Tricky's world
    loader reads <world>.sop in place of the AIP in game modes 3 / 5 (0x25F0B4, RECON_MODES.md 2), so the freestyle
    world takes its AI paths, race lines and six lanes (`starts`: the IR starts' form, hex floats, with their paths).
    Its time gates become checkpoints (race.time_gates), the clock is the executable's (`rules.time_limit`, 1/100 s, 0
    none: worldconf.showoff_clocks), its medals' least scores `rules.medals` ([gold, silver, bronze] points, when the
    course has them: worldconf.showoff_medals; IR 1.13, round T5F4) and a lap marker on its lines is
    `rules.lap_marker` (its distance left, as the lap gate's `marker_left`). Provenance under freestyle_*; the .sop's
    unmapped event codes join @p unsupported."""
    so = aip.decode(world.member(".sop"))
    lanes = aip.lanes(so)
    if len(lanes) != 6:
        raise ImportError_("tricky:%s.SOP: %d start lanes, expected 6" % (up, len(lanes)))
    starts = [{"kind": "lane", "index": lane, "pos": list(pos), "dir": list(d)} for lane, _, pos, d in lanes]
    sprov, extra = {}, []
    r = race.build(up, so, sd, pinst, names, starts, extra, sprov, member="SOP",
                   models=pbd.models(world.member(".pbd"))[0])
    lines = race.decode_lines(so["group_b"])
    r["checkpoints"], mixed = race.time_gates(lines)
    for left, bonus in mixed:
        unsupported.append({"source": "tricky:%s.SOP:track-event:%d" % (up, race.TIME_GATE), "what": "the time gate "
                            "at %.0f cm left gives %s s by line; the checkpoint gives %d s (one per distance)" % (
                                left, " / ".join("%d" % x for x in bonus), bonus[0])})
    hx = lambda v: ["%08x" % struct.unpack("<I", struct.pack("<f", x))[0] for x in v]
    r["starts"] = [dict(st, pos=hx(st["pos"]), dir=hx(st["dir"])) for st in starts]
    try:
        clocks, _ = worldconf.showoff_clocks(world.disc)
        r["rules"]["time_limit"] = clocks.get(world.info["code"], 0)
    except (worldconf.WorldConfError, discmod.DiscError) as e:
        r["rules"]["time_limit"] = 0
        unsupported.append({"source": "tricky:%s" % worldconf.ELF_PATH, "what": "Showoff's clock: %s (none)" % e})
    try:
        medals, _ = worldconf.showoff_medals(world.disc)
        if world.info["code"] in medals:
            r["rules"]["medals"] = list(medals[world.info["code"]])
    except (worldconf.WorldConfError, discmod.DiscError) as e:
        unsupported.append({"source": "tricky:%s" % worldconf.ELF_PATH, "what": "Showoff's medals: %s (none)" % e})
    marks = [race._line_left(p) - struct.unpack("<f", struct.pack("<I", e[2]))[0] for p in lines
             for e in p["events"] if e[0] == behaviours.LAP_CODE]
    if marks:
        r["rules"]["lap_marker"] = "%08x" % struct.unpack("<I", struct.pack("<f", min(marks)))[0]
    mapped = {"tricky:%s.SOP:track-event:%d" % (up, race.TIME_GATE)}     # the checkpoints
    if marks:
        mapped.add("tricky:%s.SOP:track-event:%d" % (up, behaviours.LAP_CODE))
    unsupported.extend([u for u in extra if u not in unsupported and u["source"] not in mapped])
    for k, v in sprov.items():
        prov["freestyle_" + k] = v
    prov["freestyle_starts"] = [{"id": "tricky:%s.SOP:path:%d:start" % (up, path), "src": {"id": path}}
                                for _, path, _, _ in lanes]
    prov["freestyle_clock"] = [{"id": "tricky:%s:%s" % (SERIAL, worldconf.CLOCK_SITES["setup"]),
                                "src": {"world": world.info["code"], "evidence": worldconf.CLOCK_EVIDENCE}}]
    if "medals" in r["rules"]:
        site = worldconf.MEDAL_SITES["routine" if world.info["code"] == "pipe" else "table"]
        prov["freestyle_medals"] = [{"id": "tricky:%s:%s" % (SERIAL, site),
                                     "src": {"world": world.info["code"], "evidence": worldconf.MEDAL_EVIDENCE}}]
    return r


def _map_names(world, section):
    """{index: editor name} of one section of the map member (the editor's text, on the disc). Instance names only
    label the unsupported lists by kind; spline names are the rails' mode fallback (TRICKY.md 9.5), marked as
    name-derived in provenance."""
    text = world.member(".map").decode("latin-1").replace("\r", "")
    lines = text.split("\n")
    out = {}
    for i, line in enumerate(lines):
        if section + " BEGIN" in line:
            for ln in lines[i + 3:]:
                if ln.startswith("###"):
                    break
                p = ln.split()
                if len(p) >= 2 and p[1].isdigit():
                    out[int(p[1])] = p[0]
    return out


# ---- check: the claims of TRICKY.md, on the disc ------------------------------------------------------------------

def _eval(coef, s, t):
    r = [0.0, 0.0, 0.0]
    for a in range(4):
        for k in range(4):
            c = t ** (3 - a) * s ** (3 - k)
            for j in range(3):
                r[j] += coef[4 * a + k][j] * c
    return r


def check(world):
    fails = []

    def claim(ok, what, note=False):
        """@p note: a Garibaldi observation that is not an import precondition: on another world it prints "note"
        (round T6A, TRICKY.md 12), not a failure."""
        print("%-4s %s" % ("ok" if ok else "note" if note else "FAIL", what))
        if not ok and not note:
            fails.append(what)

    big = world.big
    claim(cofb.write([(n, big[o:o + s]) for n, o, s in cofb.read(big)]) == big, "COFB archive rebuilds byte-identical")
    for name, raw in cofb.members(big).items():
        u = refpack.unpack(raw)
        claim(refpack.unpack(refpack.encode_literal(u)) == u, "RefPack %s: literal encoder round trip" % name)
    for suf in (".ssh", "_L.ssh", "_sky.ssh"):
        claim(ssh.roundtrip(world.member(suf)), "SSH %s%s: byte-identical round trip" % (world.info["code"], suf))
    for suf in (".pbd", "_sky.pbd"):
        rt = pbd.roundtrip(world.member(suf))
        claim(all(rt.values()), "PBD %s%s: header, patches, materials round trip %s" % (world.info["code"], suf, rt))
        d = world.member(suf)
        spans = pbd.table_spans(d)
        claim(all(rs is None or c is None or c * rs <= span < c * rs + 16 for _, _, c, span, rs in spans),
              "PBD %s%s: fixed-size tables fill their spans" % (world.info["code"], suf))
    for suf in (".aip", ".sop"):
        d = world.member(suf)
        claim(aip.encode(aip.decode(d)) == d, "AIP %s%s: byte-identical round trip" % (world.info["code"], suf))
    data = world.member(".pbd")
    pats = pbd.patches(data)
    worst = 0.0
    for p in pats:
        for c, (s, t) in enumerate(((0, 0), (0, 1), (1, 0), (1, 1))):
            e = _eval(p["coef"], s, t)
            worst = max(worst, max(abs(e[j] - p["corners"][c][j]) for j in range(3)))
    claim(worst < 0.05, "patch corners = P(0,0), P(0,1), P(1,0), P(1,1) of the power basis (worst %.4f cm)" % worst)
    b31 = [p["surface"] for p in pats if p["flags"] & PATCH_SHOWOFF]
    claim(all(p["flags"] & ~PATCH_SHOWOFF == PATCH_FLAGS for p in pats),
          "patch flag words: 0x%x, with bit 31 (Showoff only) on %d patches of surfaces %s"
          % (PATCH_FLAGS, len(b31), sorted(set(b31))))
    claim(all(p["lm"][2:] == (0.0625, 0.0625) for p in pats), "every lightmap rectangle is 1/16 of its page")
    # the start lanes lie just above the terrain (shared frame and units)
    a = aip.decode(world.member(".aip"))
    for lane, path, st, _ in aip.lanes(a):
        best = None
        for p in pats:
            b = p["box"]
            if b[0] - 1 <= st[0] <= b[3] + 1 and b[1] - 1 <= st[1] <= b[4] + 1:
                for u in range(17):
                    for v in range(17):
                        q = _eval(p["coef"], u / 16, v / 16)
                        dxy = (q[0] - st[0]) ** 2 + (q[1] - st[1]) ** 2
                        if best is None or dxy < best[0]:
                            best = (dxy, st[2] - q[2])
        claim(best is not None and best[0] < 150 ** 2 and -20 < best[1] < 100,
              "lane %d (path %d) starts %.0f cm above the terrain" % (lane, path, best[1] if best else -1), True)
    # textures: palettes in index order (TRICKY.md 2); light-page axes and the half-texel inset (3.4)
    for suf in (".ssh", "_sky.ssh"):
        shapes = ssh.read(world.member(suf))["shapes"]
        better = sum(_roughness(sh, False) < _roughness(sh, True) for sh in shapes)
        claim(better >= 0.9 * len(shapes), "%s%s: index-order palettes smoother on %d of %d images"
              % (world.info["code"], suf, better, len(shapes)))
    seams = _lightmap_seams(world, pats)
    claim(min(seams, key=seams.get) == "s,t inset", "light pages: mean shared-edge difference %s"
          % ", ".join("%s %.1f" % kv for kv in sorted(seams.items())))
    world_objects.check(world, claim)
    _check_ltg(world, claim)
    return fails


def _check_ltg(world, claim):
    """The LTG's claims (TRICKY.md 19): the round trip, the lists' ranges, the gem tail."""
    code, raw = world.info["code"], world.member(".ltg")
    try:
        g = ltg.decode(raw)
    except ltg.LtgError as e:
        claim(False, "LTG %s.ltg: decodes (%s)" % (code, e))
        return
    full = [c for c in g["cells"] if c]
    claim(ltg.encode(g) == raw, "LTG %s.ltg: byte-identical round trip (%d of %d cells hold lists)"
          % (code, len(full), len(g["cells"])))
    n = pbd.header(world.member(".pbd"))["counts"]
    size = {"patches": n["patches"], "models": n["instances"], "splines": n["segments"], "lights_inside": n["lights"],
            "lights_crossing": n["lights"], "particle_models": n["particle_instances"]}
    claim(all(0 <= x < size[k] for c in full for sb in c["subs"] for k in ltg.KINDS for x in sb["lists"][k]),
          "LTG: list entries index the PBD's patches, instances, segments, lights, particle instances")
    head, tail = ltg.split(g)
    claim(not head & tail and head | tail == set(range(n["instances"])),
          "LTG: the models parts and the gem tails are disjoint and list every PBD instance (%d in the tails)"
          % len(tail))
    names = _map_names(world, "INTERNAL INSTANCES")
    gems = {i for i in range(n["instances"]) if names.get(i, "").startswith("Gem_")}
    claim(tail == gems, "LTG: the gem tails are the instances named Gem_* (%d)" % len(gems), True)


def _roughness(shape, swapped):
    """Summed RGB difference between horizontal neighbours, palette read in index order or with bits 3 / 4 swapped."""
    img, raw = ssh.image(shape), next(b for b in shape["blocks"] if b["type"] == 0x21)["data"]
    pal = [raw[4 * ((i & ~0x18) | (i & 8) << 1 | (i & 0x10) >> 1 if swapped else i):][:3] for i in range(256)]
    w, px, total = img["w"], img["data"], 0
    for y in range(0, img["h"], 2):
        for x in range(0, w - 1, 2):
            a, b = pal[px[y * w + x]], pal[px[y * w + x + 1]]
            total += abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2])
    return total


def _lightmap_seams(world, pats):
    """Mean RGBA difference of the two patches' bilinear light-page samples along every shared edge, for the axis
    mappings (s -> u, t -> v; transposed) with and without the half-texel inset."""
    pages = [ssh.image(sh)["data"] for sh in ssh.read(world.member("_L.ssh"))["shapes"]]
    key = lambda p: (round(p[0]), round(p[1]), round(p[2]))  # noqa: E731
    edges = {}
    for i, p in enumerate(pats):
        for a, b in ((0, 1), (2, 3), (0, 2), (1, 3)):
            edges.setdefault(frozenset((key(p["corners"][a]), key(p["corners"][b]))), []).append((i, a, b))
    st = ((0, 0), (0, 1), (1, 0), (1, 1))

    def sample(p, s, t, swap, inset):
        u0, v0, du, dv = (x * LM_PAGE for x in p["lm"])
        fu, fv = (t, s) if swap else (s, t)
        x = u0 + (0.5 + fu * (du - 1) if inset else fu * du) - 0.5
        y = v0 + (0.5 + fv * (dv - 1) if inset else fv * dv) - 0.5
        x0, y0, out = int(x // 1), int(y // 1), [0.0] * 4
        for dx, dy, wt in ((0, 0, (1 - x % 1) * (1 - y % 1)), (1, 0, x % 1 * (1 - y % 1)),
                           (0, 1, (1 - x % 1) * (y % 1)), (1, 1, x % 1 * (y % 1))):
            o = (min(max(y0 + dy, 0), LM_PAGE - 1) * LM_PAGE + min(max(x0 + dx, 0), LM_PAGE - 1)) * 4
            for q in range(4):
                out[q] += wt * pages[p["lightmap"]][o + q]
        return out
    res = {}
    for name, swap, inset in (("s,t inset", False, True), ("s,t", False, False), ("t,s inset", True, True)):
        tot = n = 0
        for v in edges.values():
            if len(v) != 2:
                continue
            (i, a, b), (j, c, d) = v
            if key(pats[i]["corners"][a]) != key(pats[j]["corners"][c]):
                c, d = d, c
            for k in range(8):
                f = k / 7
                si = [st[a][q] * (1 - f) + st[b][q] * f for q in (0, 1)]
                sj = [st[c][q] * (1 - f) + st[d][q] * f for q in (0, 1)]
                x, y = sample(pats[i], *si, swap, inset), sample(pats[j], *sj, swap, inset)
                tot += sum(abs(x[q] - y[q]) for q in range(4))
                n += 1
        res[name] = tot / max(n, 1)
    return res


def survey(disc):
    """Every world on the disc: the PBD round trips and the surface values in use (TRICKY.md 4)."""
    seen = {}
    for name in ("ALASKA", "ALOHA", "ELYSIUM", "GARI", "MEGAPLE", "MERQUER", "MESA", "PIPE", "SNOW", "TRICK",
                 "UNTRACK", "SSXFE"):
        for member, raw in cofb.members(disc.read("DATA/MODELS/%s.BIG" % name)).items():
            if member.endswith(".pbd"):
                d = refpack.unpack(raw)
                rt = pbd.roundtrip(d)
                pats = pbd.patches(d)
                for p in pats:
                    seen.setdefault(p["surface"], {}).setdefault(name, 0)
                    seen[p["surface"]][name] += 1
                print("%-8s %-18s %5d patches  round trip %s" % (name, member.split("/")[-1], len(pats),
                                                                 "ok" if all(rt.values()) else "FAIL %s" % rt))
    for s in sorted(seen):
        where = " ".join("%s %d" % kv for kv in sorted(seen[s].items()))
        print("surface %2d: %5d  %s" % (s, sum(seen[s].values()), where))
    world_objects.survey(disc)


def info(world):
    for name, d in world.members:
        print("%-16s %8d bytes" % (name, len(d)))
    data = world.member(".pbd")
    print("pbd counts:", pbd.header(data)["counts"])
    for k, o, c, span, rs in pbd.table_spans(data):
        print("  %-24s 0x%06x n=%-6s %8d bytes  record %s" % (k, o, c, span, hex(rs) if rs else "-"))
    a = aip.decode(world.member(".aip"))
    for lane, path, st, d in aip.lanes(a):
        print("lane %d: path %d at (%.0f, %.0f, %.0f) dir (%.3f, %.3f, %.3f)" % ((lane, path) + st + d))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    src = ap.add_mutually_exclusive_group(required=True)
    src.add_argument("--iso")
    src.add_argument("--disc")
    ap.add_argument("--world", default="GARI")
    ap.add_argument("--any-revision", action="store_true")
    ap.add_argument("cmd", choices=("info", "check", "import", "survey"))
    ap.add_argument("-o", "--out")
    args = ap.parse_args(argv)
    disc = discmod.Disc(iso=args.iso) if args.iso else discmod.Disc(root=args.disc)
    try:
        if args.cmd == "survey":
            survey(disc)
            return 0
        world = World(disc, args.world.upper(), args.any_revision)
        if args.cmd == "info":
            info(world)
        elif args.cmd == "check":
            fails = check(world)
            print("%d failures" % len(fails))
            return 1 if fails else 0
        else:
            if not args.out:
                ap.error("import needs -o DIR")
            import ir as irmod
            ir_ = build(world)
            h = world_objects.write(ir_, args.out)
            print("IR written to %s, hash %s" % (args.out, h))
            print(" ".join("%s %s" % kv for kv in ir_.v11_stats.items()))
    except (ImportError_, discmod.DiscError, pbd.PbdError, aip.AipError, ssh.SshError, refpack.RefPackError,
            cofb.CofbError, surfaces.SurfaceError, world_objects.ObjectsError, mesh.MeshError,
            particles.ParticlesError,
            ssf.SsfError, sounds.SoundsError) as e:
        print("error: %s" % e, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
