#!/usr/bin/env python3
"""Track import T7 (first slice): SSX (2000) -> the Track IR: terrain, images, light pages, sky images, the starts.

    python3 -I tools/tracks/importers/og/importer.py (--image BIN_OR_ISO | --disc DIR) [--track SNOW] COMMAND
        info              the track's members, the .wdx tables, the chunks, the lanes
        survey            every track: the round trips, the counts and the surface values in use
        check             every round trip and claim docs/tracks/OG.md tags "check", on the disc; exits 1 on a failure
        import -o DIR     write the IR (schema 1): patches, textures, light pages, sky images, starts

The disc is the user's own SSX (2000) (NTSC-U, SLUS_200.95, VER 1.00), read only: the raw MODE2/2352 image, a 2048
ISO, or a folder it was extracted to. Each track archive is checked against the hashes this importer knows
(`--any-revision` lets an unknown one through, named in the manifest). The output is game-derived data: write it to
a gitignored folder, never to git. No reference code was copied (PLAN D7): GlitcherOG's SSX-Library (credited in
docs/notes/README.md) was read only as a pointer; the formats are OG.md's, read on the disc and in SLUS_200.95.
Standard library only; two runs give byte-identical output.
"""
import argparse
import hashlib
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))                       # -I leaves the script's folder out of sys.path
sys.path.insert(1, str(HERE.parents[1]))            # tools/tracks: ir.py
sys.path.append(str(HERE.parent / 'tricky'))        # the shared readers: refpack, ssh (Tricky's names stay last)
import bigf  # noqa: E402
import disc as discmod  # noqa: E402
import ogaip  # noqa: E402
import ogbehaviours  # noqa: E402
import ogcrowds  # noqa: E402
import ogmachines  # noqa: E402
import ogscripts  # noqa: E402
import ogsounds  # noqa: E402
import ograce  # noqa: E402
import ogobjects  # noqa: E402
import ogparticles  # noqa: E402
import ogsurfaces  # noqa: E402
import ogworldconf  # noqa: E402
import shps  # noqa: E402
import wdf  # noqa: E402
import wdr  # noqa: E402
import wdx  # noqa: E402
import wfx  # noqa: E402
import refpack  # noqa: E402
import ssh  # noqa: E402

IMPORTER_VERSION = 27           # 1: the first slice (round T7A): terrain, light pages, sky images, the starts
                                # 2: the objects (round T7B): materials, models, instances, collision, rails, sky
                                # 3: the race (round T7C): the AI paths, race lines, checkpoints, reset volumes,
                                # Megaplex's lap gate (ograce.py; OG.md 14)
                                # 4: the behaviours (round T7D): forces, pickups, dead toggles (ogbehaviours.py),
                                # the rider rules reset_nearest_path and powerup_keeps_top_speed (IR 1.33; OG.md 15)
                                # 5: the animated meshes (round T7E): a node per mesh with its rest matrix and its
                                # animation (oganim.py), the start chains' animation nodes as scripts (ogscripts.py)
                                # 6: delayed dead toggles (round T7F): a State 2 behind waits (IR 1.35 `delay`)
                                # 7: Showoff's race chunk (round T7G): race_freestyle.json with OG's own clock on
                                # the courses OG offers Showoff on (OFFERS, SHOWOFF_CLOCK; OG.md 18.1)
                                # 8: the debris (round T7G): the junk twins hidden, MakeMeshAnim in the breakable's
                                # start script (ogbehaviours.twins, ogscripts; OG.md 18.2)
                                # 9: the sounds (round T7H): the course bank (BNKl version 4) converted to a version-5
                                # subset, the hit chains' sounds as box hits (ogsounds.py, IR 1.36; OG.md 19)
                                # 10: the rider speed tests (record 4) on the toggles' trigger boxes (IR 1.37;
                                # OG.md 19.4)
                                # 11: the particles (round T7P): the emitters (record 1) of the start and hit
                                # chains, the triggers' fires as box rows, Snow Dream's snowfall (ogparticles.py,
                                # IR 1.38; OG.md 22)
                                # 12: the user's items (round T7I; OG.md 21): the Showoff tail freestyle only, the
                                # glass a rider passes through, Rollers as collide scripts (AddRoller), UVScroll
                                # start chains on every instance of their model
                                # 13: the undrawn objects' start emitters as `world` rows (round T7P 2; OG.md 22.4;
                                # 12: T7I's)
                                # 14: the camera's draw distance (round T7N): the course record's far plane, never
                                # under the race's 300 m, and the world pass's patch pool (DRAW_DISTANCE,
                                # PATCH_POOL; IR 1.41 sky.json; OG.md 20.9)
                                # 15: ride surfaces from OG's tag (round T7R; OG.md 23): an
                                # instance's +0xFE, not an up-facing guess; surfaces 12 / 13 / 14 = wood / metal /
                                # glass (the sound switch)
                                # 16: a Roller behind a speed test runs from its toggle's start script (Mesa
                                # Blanca's pipes), the SplinePaths as MakeObject + AddMultiSpline on their IR rail
                                # (IR 1.42; Snow Dream's chair lift), the rider rule response_before_hit_script
                                # false (round T7Q; OG.md 24.1-24.3)
                                # 17: the solid objects that crack and break (round T7S; OG.md 25: Elysium's
                                # dividerglass): OG's Cracked as pc/tracks' (IR 1.9), the break as the expire script
                                # 18: Megaplex's 88 hit-only GlassPane as Cracked panes under their GlassSurface
                                # covers; the TrickTrigger boxes (slot 4: the fireworks) and the box rows' sounds
                                # after waits and tests (IR 1.43, round T7T; OG.md 26)
                                # 19: round TF (OG.md 27): an undrawn solid of an animated model keeps its model,
                                # hidden (Mesa's bridge deck); rider rule ground_motion false (IR 1.44); surface 0
                                # resets (PF_RESET: the ground states' test, 0x1388e8)
                                # 20: round TF2 (OG.md 28): a solid Cracked pane's parts are walls (IR 1.45: OG's
                                # solid response answers every contact, 0x10fe48), the SplinePath owners' models
                                # turned y up to z up as OG draws the copies (0x1e7c18: Snow Dream's chairs)
                                # 21: round OM (OG.md 30): the UVScroll phases on the PS2's frame count
                                # (Megaplex's billboards), the flipbooks as materials' `flip` and the TexFlip
                                # chains, the buttons (toggles of no actions, `rearm`) and the start lights
                                # (`countdown`; IR 1.48)
                                # 22: round RG (fork issue #59): the sky's materials clamp u and v, as SSX 3's own
                                # skies' do: each dome piece maps one whole image over 0..1 (no seam lines)
                                # 23: round OM2 (OG.md 31): the start lights off 4.5 s after the go (a countdown
                                # step after the gate, IR 1.50) and Merqury's four lights; the own-hit animations
                                # (the barrier pads' AnimCombo signal 3, the flippers', tiki pointers', signs' and
                                # gargoyles' AnimObject) as collide scripts
                                # 24: round OM3 (OG.md 32): the CrowdBox stands (ogcrowds.py, IR 1.52's
                                # crowdboxes chunk); the placers' own models no longer drawn
                                # 25: round OM4 (OG.md 33): Megaplex's crowd ferris wheel (`octocar_00`) as IR 1.53's
                                # crowdboxes `cars`: its instances hidden, drawn by pc/tracks along its spline
                                # 26: round OM5 (OG.md 34): Megaplex's conveyors and fan switch as IR 1.54's `nodes`
                                # behaviour (ogmachines.py): Counters, Boosts on other objects, the buttons' ends
                                # 27: round OGS (OG.md 36): the frame's clear colour above the open sky band, each
                                # course's own from SLUS_200.95's course records (ogworldconf.py; IR 1.5
                                # `clear_colour`), written where it is not black (black is the IR's absent value)
SERIAL, VER = 'SLUS_200.95', '1.00'
LM_PAGE, LM_INSET = 128, 0.5    # light pages are 128 x 128; the rectangle is inset by half a texel (OG.md 5.3)
LANES_USED = 6                  # SSX 3 races 6 riders: lanes 0-5 of the start list's 8 (OG.md 6)

# BIG name: (member base, slug, engine name, title). Titles are SLUS_200.95's track table (0x2af6c0..); Warmup's is
# the course table's entry 10, "Warm Up" (0x2c4648; OG.md 14.1).
TRACKS = {
    'ALOHA': ('aloha_ice_jam', 'og-aloha-ice-jam', 'OG_ALOHA', 'Aloha Ice Jam'),
    'ELYSIUM': ('elysium_alps', 'og-elysium-alps', 'OG_ELYSIUM', 'Elysium Alps'),
    'MEGAPLEX': ('tokyo_megaplex', 'og-tokyo-megaplex', 'OG_MEGAPLEX', 'Tokyo Megaplex'),
    'MERQUERY': ('merquery_city', 'og-merquery-city', 'OG_MERQUERY', 'Merquery City'),
    'MESA': ('mesablanca', 'og-mesablanca', 'OG_MESA', 'Mesa Blanca'),
    'PIPE': ('pipedream', 'og-pipedream', 'OG_PIPE', 'Pipe Dream'),
    'SNOW': ('snowdream', 'og-snowdream', 'OG_SNOW', 'Snow Dream'),
    'UNTRACK': ('untracked', 'og-untracked', 'OG_UNTRACK', 'Untracked'),
    'WARMUP': ('warmup', 'og-warmup', 'OG_WARMUP', 'Warm Up'),
}
# The course table's index (SLUS_200.95 0x27e140, 24 bytes an entry: the index, the title, ...): the lap rule tests
# it (ograce.py). Warmup is entry 10, "Warm Up" (0x2c4648).
COURSE = {'SNOW': 0, 'MESA': 1, 'PIPE': 3, 'MEGAPLEX': 4, 'ELYSIUM': 5, 'ALOHA': 6, 'MERQUERY': 8, 'UNTRACK': 9,
          'WARMUP': 10}
# The game modes the track select screen offers each course in (round T7G; OG.md 18.1): SLUS_200.95 0x2aed90 holds,
# per game mode (9 words), a mask of the courses it leaves out (bit = the course index); 0x154598 tests the current
# mode's word (0x27ba88) for each course the screen lists (0x178190, its list 0x283860). OG's modes: 1 Freeride,
# 2 / 4 Race (Single Event / World Circuit), 3 / 5 Showoff, 6 Warm Up (the jump table 0x2b1200 of 0x1798b8; 3 / 5
# run the clock, 0x1024d0). The port's names: race, freestyle (SSX 3's Slopestyle) and freeride; OG's Warm Up mode,
# which runs only the Warm Up course with no clock and no opponents, is the port's free ride. The left-out masks:
LEFT_OUT = {1: 0x400, 2: 0x608, 3: 0x640, 4: 0x608, 5: 0x640, 6: 0x37b}
LEFT_OUT_SITE = 'elf:0x2aed90'
PORT_MODES = (('race', (2, 4)), ('freestyle', (3, 5)), ('freeride', (1, 6)))
# Showoff's clock (1/100 s): the course table's word at +12 (0x27e140 + 24 x course + 12), which 0x1024d0 divides by
# 100.0 into the rider's clock in modes 3 / 5 (a time gate, race-line code 12, adds its argument in seconds: OG.md 14.2)
SHOWOFF_CLOCK = {'SNOW': 8845, 'MESA': 8345, 'PIPE': 15456, 'MEGAPLEX': 6000, 'ELYSIUM': 8345, 'ALOHA': 8345,
                 'MERQUERY': 14000, 'UNTRACK': 66000, 'WARMUP': 30000}
CLOCK_SITE = 'elf:0x1024d0'
# The camera's far plane (round T7N; OG.md 20.9). Each frame 0x1bf350 sets the views' far from the course's record
# (the 11 records of 0x7C bytes that 0x21be10 fills, game +0x24 = record [course 0x27ba84]): while a race runs (the
# race object's state 1..9, 0x1bf498-0x1bf4a8) the record's +0x60 but never under the frame's default (gp-23204,
# loaded at 0x1bf484); outside a race the record's +0x60 (one view) or +0x64 (two). Nothing fades or fogs near it:
# cells, sub-cells and patches are culled by the view frustum alone (0x223058, 0x1d5d98 through 0x1c5b08). Per
# course: (the record's +0x60 store in 0x21be10, its instruction word, the .sdata word it stores, that word's va).
DRAW_DISTANCE = {'SNOW': (0x21c0d4, 0xe7cd0060, 0x46e29245, 0x2c3de8),
                 'MESA': (0x21c188, 0xe7c600dc, 0x46cb5d26, 0x2c3e0c),
                 'PIPE': (0x21c26c, 0xe7ce01d4, 0x471c4000, 0x2c3e2c),
                 'MEGAPLEX': (0x21c320, 0xe7d80250, 0x46ea6000, 0x2c3da8),
                 'ELYSIUM': (0x21c3c8, 0xe7d802cc, 0x46ea6000, 0x2c3da8),
                 'ALOHA': (0x21c438, 0xe7c30348, 0x46883b86, 0x2c3e8c),
                 'MERQUERY': (0x21c4c4, 0xe7c10440, 0x46deb4d0, 0x2c3eb4),
                 'UNTRACK': (0x21c5e0, 0xe7ce04bc, 0x471c4000, 0x2c3e2c),
                 'WARMUP': (0x21c5b0, 0xe7ce0538, 0x471c4000, 0x2c3e2c)}
DRAW_FLOOR = (0x1bf484, 0xc795a55c, 0x46ea6000, 0x2c354c)   # the frame's default far: lwc1 $f21,-23204(gp); 300 m
DRAW_SITE = 'elf:0x1bf350'
# The world pass's patch records (OG.md 20.9): 0x1d6918 allocates one pool of 0xC000 bytes, 0x1d5d98 files each visible
# patch in it as a 24-byte record (its index's `< 2048` test is dead code), whatever its LOD, and 0x1d6998 empties it
# for each view. So OG draws up to 2048 patches a view, with no per-LOD lists' caps (SSX 3's 900 / 220 / 50 / 75).
PATCH_POOL = 0xC000 // 24
POOL_WORDS = ((0x1d691c, 0x3405c000, 'li a1,0xc000'), (0x1d6068, 0x24030018, 'li v1,24'),
              (0x1d6060, 0x2c820800, 'sltiu v0,a0,2048'))
ELF_SHA256 = '899a586a'         # the executable these addresses belong to (its sha256's first digits, OG.md 1)


# Round BC1 (the user, 2026-12-22; OG.md 37): Untracked, which OG itself offers in Freeride only (LEFT_OUT), is a
# backcountry course in the port, as SSX Tricky's: SSX 3's backcountry Jam (its freestyle world), the backcountry's 1v1
# race ("rival", its race world) and free ride (tools/pc/track_fe.py COURSE_MODES gives Tricky's the same)
PORT_COURSES = {'UNTRACK': ('freestyle', 'rival', 'freeride')}
# the world (compile.py --modes) each menu mode rides
WORLD_OF = {'race': 'race', 'rival': 'race', 'freestyle': 'freestyle', 'freeride': 'freeride'}


def offers(name):
    """The port's modes on track @p name, in the browser's order: OG's own (LEFT_OUT; OG.md 18.1), or PORT_COURSES'."""
    if name in PORT_COURSES:
        return list(PORT_COURSES[name])
    return [m for m, og in PORT_MODES if any(not LEFT_OUT[k] >> COURSE[name] & 1 for k in og)]


def worlds(name):
    """The worlds track @p name's modes ride (compile.py --modes): free ride's always, then its other modes'."""
    return ['freeride'] + [w for w in ('race', 'freestyle') if w in {WORLD_OF[m] for m in offers(name)}]


# sha256 of each track archive on the user's disc (SLUS_200.95 VER 1.00)
KNOWN = {
    'DATA/MODELS/ALOHA.BIG':
        '5e5dea106fcc0f9a88dad3fbcb003e11381419bdfb420e83be96eddecedafbb7',
    'DATA/MODELS/ELYSIUM.BIG':
        'f818c78b1cf9fcd60978bba9d8c17950f6e63e10ba14c09577b8659110ee6830',
    'DATA/MODELS/MEGAPLEX.BIG':
        'a9884e39ab7eb4c8234f03c7f8579befb2d3fe313d0b30c47204bde078d71a68',
    'DATA/MODELS/MERQUERY.BIG':
        '59d451437ae585d3f3e9b721540a3ec9dee019169c0a8170caf2275e5f8a145b',
    'DATA/MODELS/MESA.BIG':
        'a6ea47293bb5df2a2a0077dec39ea00ebd782ca007bc064c509a82b19ad8eb16',
    'DATA/MODELS/PIPE.BIG':
        '30c31598be73ad9fc2793f4e85662465767c8d49a22e7654cd815ca9a9e6ac4b',
    'DATA/MODELS/SNOW.BIG':
        '8bbe67120634f98d2093ce222518d4b9354c42e781dec949310d678117a86f1b',
    'DATA/MODELS/UNTRACK.BIG':
        '5050c8411557f264b87576272dae33ecac734db46a5199f38e9b43f8938d9c36',
    'DATA/MODELS/WARMUP.BIG':
        'd56e2902bfc082316457b5f4e18f4757c572fc31512c082aa3e7ce42555828ec',
}


# The rider rules (IR.md 14, 30, 42), each from SLUS_200.95's own code: only the rules where OG's code was read and
# differs from SSX 3's are written false; the others stay SSX 3's (absent)
RIDER_RULES = {'reset_nearest_path': False, 'powerup_keeps_top_speed': False, 'reset_from_rest': False,
               'response_before_hit_script': False, 'ground_motion': False}
RULE_SITE = {'reset_nearest_path': 'elf:0x1071f0', 'powerup_keeps_top_speed': 'elf:0x105ebc',
             'reset_from_rest': 'elf:0x1072d8', 'response_before_hit_script': 'elf:0x10f6cc',
             'ground_motion': 'elf:0x21f528'}
RULE_EVIDENCE = {
    'reset_nearest_path': "OG's reset placement (0x1071f0) keeps the rider's own AI path at its own path position "
                          "(+692; no lead, no path search, no 50 cm), and 0x19c0b0 moves it to the end of a jump zone "
                          "or to a code-15 zone's end / start over it (OG.md 14.3, 15.4); SSX 3 takes the nearest "
                          "reset path, 50 cm on",
    'powerup_keeps_top_speed': "OG's top speed (0x105ebc): while the speed power-up timer (+172, set by effect record "
                               "16) runs, the top speed is 3,347.2 cm/s (gp-32536), the full boost's tier (+28 over "
                               "0.666); else 2,930.6 or the boost tiers (OG.md 15.2)",
    'reset_from_rest': "OG's reset placement (0x1071f0) gives the rider a velocity of 833.33 cm/s (30 km/h, "
                       "gp-32432) along its AI path's horizontal direction (0x19ba80; z 0) as it puts it down "
                       "(0x109448); SSX 3's reset starts it from rest (OG.md 16.3)",
    'response_before_hit_script': "OG's rider-object test (0x10f6cc) runs the hit chain (0x122e10) before the solid "
                                  "response (0x10fe48), so a Roller's first contact already meets its node: the soft "
                                  "branch (0x10ffc4: no push-out, a rebound of about 0), and the reaction (0x110cb0) "
                                  "is that rebound's (a wipeout past 833.33 x facing + 1,944.4 cm/s, gp-31916 / "
                                  "gp-31908): a Roller never wipes the rider out; SSX 3 answers the first contact "
                                  "before the collide script and reacts to the closing speed (OG.md 24.3)",
    'ground_motion': "OG's ground query (0x21e000) writes an instance's contact as a patch's (0x21f528..0x21f5d0: "
                     "+0 the type, +16 the normal, +32 the point, +48 the instance, +52 the surface, +56 its id): no "
                     "velocity, so an animated mesh's motion (Mesa's swinging bridge deck) never reaches the rider; "
                     "SSX 3 adds the mesh's velocity and spin to the hit (cAnimNode::updateIntersectInfo) and the "
                     "rider rides relative to it (OG.md 27.1)",
}


class ImportError_(Exception):
    pass


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


class Track:
    """The decoded members of one track's BIGF archive."""

    def __init__(self, disc, name, any_revision=False):
        if name not in TRACKS:
            raise ImportError_('track %s: not an SSX (2000) track (%s)' % (name, ', '.join(TRACKS)))
        self.name = name
        self.base, self.slug, self.engine, self.title = TRACKS[name]
        serial, ver = disc.system_cnf()
        if (serial, ver) != (SERIAL, VER):
            raise ImportError_('disc %s VER %s: this importer knows %s VER %s' % (serial, ver, SERIAL, VER))
        self.serial, self.ver = serial, ver
        self.disc = disc
        self.path = 'DATA/MODELS/%s.BIG' % name
        self.big = disc.read(self.path)
        digest = hashlib.sha256(self.big).hexdigest()
        self.revision_known = KNOWN.get(self.path) == digest
        if not self.revision_known and not any_revision:
            raise ImportError_('%s: sha256 %s is an unsupported revision' % (self.path, digest))
        self.files = {n.split('/')[-1]: refpack.unpack(raw) for n, raw in bigf.members(self.big).items()}
        self.origin_members = [{'path': self.path, 'sha256': digest}]

    def names(self):
        """{(cell, index): name} of the instances, from the .map's MODELS section (its TGId / TGIndex)."""
        import re
        text = self.member('.map').decode('latin-1')
        return {(int(c), int(i)): n for n, c, i in
                re.findall(r'^(\S+)\s*\r?\nTGId:\s*(\d+)\s+TGIndex:\s*(\d+)', text, re.M)}

    def member(self, suffix):
        name = self.base + suffix
        if name not in self.files:
            raise ImportError_('%s: no member %s' % (self.path, name))
        return self.files[name]


def _texture_entry(shape, role):
    img = ssh.image(shape)
    if img['type'] == 2:
        return {'role': role, 'format': 'indexed8', 'width': img['w'], 'height': img['h'], 'levels': [img['data']],
                'palette': b''.join(bytes(c) for c in ssh.palette(shape))}
    if img['type'] == 5:
        return {'role': role, 'format': 'rgba32', 'width': img['w'], 'height': img['h'], 'levels': [img['data']],
                'palette': None}
    raise ImportError_('a shape of type %d has no IR format' % img['type'])


def build(track, keep_shown=frozenset()):
    import ir as irmod
    up, out, unsupported = track.name, irmod.IR(), []
    tex_base, counts = {}, {}
    for suffix, role, tag in (('.ssh', 'image', 'SSH'), ('l.ssh', 'lightmap', 'L.SSH'),
                              ('_sky.ssh', 'image', 'SKY.SSH')):
        shapes = ssh.read(track.member(suffix))['shapes']
        tex_base[suffix], counts[suffix] = len(out.textures), len(shapes)
        for i, shape in enumerate(shapes):
            e = _texture_entry(shape, role)
            if role == 'lightmap' and (e['format'] != 'rgba32' or e['width'] != LM_PAGE or e['height'] != LM_PAGE):
                raise ImportError_('og:%s_%s:shape:%d: a light page is not %d x %d rgba32' % (up, tag, i, LM_PAGE,
                                                                                               LM_PAGE))
            e['name'] = '%s%s:%d' % (track.base, suffix, i)
            out.textures.append(e)
            out.provenance['textures'].append({'id': 'og:%s.%s:shape:%d' % (up, tag, i),
                                               'src': {'id': shape['name'], 'format': ssh.image(shape)['type']}})

    w = wdx.read(track.member('.wdx'))
    data = track.member('.wdf')
    inset = LM_INSET / LM_PAGE
    reset_like = 0
    for cell, k, p in wdf.patches(data, w):
        sid = 'og:%s.WDF:cell:%d:patch:%d' % (up, cell, k)
        surf, collide = ogsurfaces.lookup(p['surface'], sid)
        reset_like += ogsurfaces.resets(p['surface'])
        if not 0 <= p['material'] < len(w['materials']):
            raise ImportError_('%s: material %d of %d' % (sid, p['material'], len(w['materials'])))
        tex = w['materials'][p['material']][1]
        if not 0 <= tex < counts['.ssh']:
            raise ImportError_('%s: material %d names texture %d of %d' % (sid, p['material'], tex, counts['.ssh']))
        if not 0 <= p['lightmap'] < counts['l.ssh']:
            raise ImportError_('%s: light page %d of %d' % (sid, p['lightmap'], counts['l.ssh']))
        if any(c[3] != 1.0 for c in p['coef']) or any(c[2:] != (1.0, 1.0) for c in p['uv']):
            raise ImportError_('%s: a coefficient w or a uv z / w is not 1.0' % sid)
        u0, v0, du, dv = p['lm']
        lm = [f32(u0 + inset), f32(v0 + inset), f32(du - 2 * inset), f32(dv - 2 * inset)]
        flags = (irmod.PF_COLLIDE if collide else irmod.PF_NO_COLLISION) | \
            (irmod.PF_RESET if ogsurfaces.resets(p['surface']) else 0)      # OG.md 27.3: the out-of-bounds reset
        out.patches.append(tuple([v for c in p['coef'] for v in c[:3]] + [v for c in p['uv'] for v in c[:2]] + lm
                                 + [tex_base['.ssh'] + tex, tex_base['l.ssh'] + p['lightmap'], -1, surf, flags,
                                    irmod.MODES_ALL]))
        m = w['materials'][p['material']]
        out.provenance['patches'].append({'id': sid, 'src': {
            'surface': p['surface'], 'material': p['material'], 'material_flags': m[0], 'material_u2': m[2],
            'texture': tex, 'lightmap': p['lightmap'], 'shine': -1}})
    if reset_like:          # the reset surface's evidence, once per track (OG.md 27.3)
        out.provenance['patch_reset'] = [{'id': 'og:%s:elf:0x1388e8' % SERIAL, 'src': {
            'patches': reset_like, 'surface': 0, 'also': 'elf:0x139dd8', 'surface_word': 'elf:0x110650',
            'evidence': "the ground states 3 and 14 request a reset (0x107070) while the rider's ground surface "
                        "(+528, the contact's surface) is 0"}}]
    unsupported.append({'source': 'og:%s.WDS' % track.base.upper(),
                        'what': 'not read (%d bytes)' % len(track.member('.wds'))})

    n_sky = counts['_sky.ssh']
    out.sky = {'textures': list(range(tex_base['_sky.ssh'], tex_base['_sky.ssh'] + n_sky)), 'materials': [],
               'geometry': 'none', 'draw_distance': draw_distance(up), 'patch_pool': PATCH_POOL}
    st, iw, fw, va = DRAW_DISTANCE[up]
    out.provenance['sky_draw'] = [{'id': 'og:%s:%s' % (SERIAL, DRAW_SITE), 'src': {
        'course': COURSE[up], 'record': 'elf:0x%x' % st, 'far': 'elf:0x%x' % va, 'floor': 'elf:0x%x' % DRAW_FLOOR[3],
        'evidence': 'the camera far in a race: max(the course record +0x60, the frame default) (OG.md 20.9)'}}]
    out.provenance['sky_pool'] = [{'id': 'og:%s:elf:0x1d6918' % SERIAL, 'src': {
        'pool': 'elf:0x%x' % POOL_WORDS[0][0], 'record': 'elf:0x%x' % POOL_WORDS[1][0],
        'evidence': 'the world pass files every visible patch in one 0xC000-byte pool of 24-byte records '
                    '(OG.md 20.9)'}}]
    sky_clear(track, out, unsupported)
    fx_, inst_ = wfx.read(track.member('.wfx')), list(ogobjects.instances(track.member('.wdf'), w))
    crk = ogbehaviours.cracked(fx_, inst_)
    track.stats = ogobjects.build(track, out, tex_base, counts, unsupported, ogbehaviours.twins(fx_, inst_),
                                  ogbehaviours.passes(fx_, inst_), set(ogbehaviours.rollers(fx_, inst_)) |
                                  set(ogbehaviours.hit_anims(fx_, inst_)), set(crk),
                                  ogscripts.spline_owners(fx_, inst_), set(ogcrowds.placers(fx_, inst_)),
                                  set(ogcrowds.cars(fx_, inst_)))

    a = ogaip.read(track.member('.aip'))
    lanes = ogaip.lanes(a)[:LANES_USED]
    for kind, lane, path, pos, d in [('freeride',) + lanes[0]] + [('lane',) + ln for ln in lanes]:
        out.starts.append({'kind': kind, 'index': lane, 'pos': list(pos), 'dir': list(d)})
        out.provenance['starts'].append({'id': 'og:%s.AIP:ai:%d:start' % (up, path), 'src': {'id': path}})
    unsupported.append({'source': 'og:%s.AIP:lanes' % up, 'what': 'lanes 6-7 of 8: SSX 3 races 6 riders (Q-OG2)'})
    out.race, lap, kinds = ograce.build(up, COURSE[up], a, wfx.read(track.member('.wfx')),
                                        wdr.read(track.member('.wdr'), w['models']),
                                        list(ogobjects.instances(track.member('.wdf'), w)), track.names(), out.starts,
                                        unsupported, out.provenance)
    ir_ids = {e['id'] for e in out.provenance['instances']}
    starts = []                 # (toggle, target, applied effect): the toggles' start scripts (ogscripts.build)
    beh, mapped = ogbehaviours.build(up, wfx.read(track.member('.wfx')), wdr.read(track.member('.wdr'), w['models']),
                                     list(ogobjects.instances(track.member('.wdf'), w)), track.names(), ir_ids,
                                     unsupported, out.provenance, keep_shown, starts)
    # the conveyors and the fan switch (IR 1.54; OG.md 34): the buttons' machine chains as nodes and ops
    mach = ogmachines.build(up, fx_, wdr.read(track.member('.wdr'), w['models']), inst_, track.names(), ir_ids, beh,
                            starts, unsupported, out.provenance, mapped)
    if lap:
        beh.append(lap)
    # the particles (IR 1.15 / 1.38 / 1.43; OG.md 22, 26): the chains' emitters, the triggers' fires and sounds, the
    # snowfall
    handled = set()
    out.particles, out.particle_images = ogparticles.build(up, track.disc, wfx.read(track.member('.wfx')),
                                                           wdr.read(track.member('.wdr'), w['models']),
                                                           list(ogobjects.instances(track.member('.wdf'), w)),
                                                           track.names(), ir_ids, unsupported, out.provenance,
                                                           handled)
    # the crowd stands (IR 1.52; OG.md 32): the CrowdBox placers' rows of library models
    out.crowdboxes = ogcrowds.build(up, fx_, inst_, track.names(), ir_ids, unsupported,
                                    out.provenance.setdefault('crowdboxes', []), len(out.rails))
    # the sounds (IR 1.36; OG.md 19): the course bank's patches the hit chains and the particles' box rows play, and
    # the hit chains' boxes; a Cracked break's sound is its expire script's PlayAudio (ogscripts)
    handled |= {(ck, ogbehaviours.BREAK_SLOT) for ck in crk}
    handled |= mach.handled if mach else set()      # the machines' slot 3 / 4 chains play their sounds (round OM5)
    out.sounds, out.sound_bank = ogsounds.build(up, track.base, track.disc, wfx.read(track.member('.wfx')),
                                                wdr.read(track.member('.wdr'), w['models']),
                                                list(ogobjects.instances(track.member('.wdf'), w)), track.names(),
                                                unsupported, out.provenance,
                                                {x['patch'] for x in (out.particles or {}).get('sounds', [])} |
                                                ogbehaviours.break_sounds(fx_, crk) |
                                                (mach.sounds if mach else set()), handled)
    ogparticles.keep_sounds(up, out.particles, (out.sounds or {}).get('patches', []), unsupported)
    if 'freestyle' in offers(up):
        out.race_freestyle = showoff_race(up, out)
    out.scripts = ogscripts.build(up, wfx.read(track.member('.wfx')),
                                  list(ogobjects.instances(track.member('.wdf'), w)), out, unsupported, starts,
                                  ogbehaviours.rollers(fx_, inst_), crk)
    ogmachines.finalize(beh)    # the machines' looks: their script indices (round OM5)
    ogscripts.hit_scripts(up, fx_, inst_, out, ogbehaviours.hit_anims(fx_, inst_), unsupported)    # round OM2
    lights = ogscripts.countdown(up, fx_, inst_, out, unsupported)     # round OM: the start lights (OG.md 30.4)
    if lights:
        beh.append(lights)
    idle = [b for b in beh if b['kind'] == 'toggle' and not b['actions'] and 'script' not in b and 'ops' not in b]
    for b in idle:
        beh.remove(b)           # a button whose applied effects start nothing SSX 3 runs (OG.md 30.3)
    if idle:
        unsupported.append({'source': 'og:%s.WFX:hit-effects' % up, 'what': '%d button(s) whose applied effects start '
                                                                         'nothing: not run (OG.md 30.3)' % len(idle)})
    if beh:
        out.behaviours = {'behaviours': beh}
    track.stats['behaviours'] = dict(mapped)
    track.stats['reset_objects'] = dict(kinds)
    if not track.revision_known:
        unsupported.append({'source': 'og:%s' % track.path, 'what': 'an unknown disc revision (--any-revision)'})
    out.manifest = {
        'slug': track.slug, 'engine': track.engine, 'title': track.title,
        'origin': {'game': 'og', 'serial': track.serial, 'ver': track.ver,
                   'members': sorted(track.origin_members, key=lambda m: m['path'])},
        'importer': {'name': 'og', 'version': IMPORTER_VERSION},
        'license': 'user-disc-derived',
        'event': {'kind': 'race', 'modes': ['freeride'] + (['race'] if any(
            e[0] == 'finish' for p in out.race['track_paths'] for e in p['events']) else []) + (
            ['freestyle'] if out.race_freestyle is not None else [])},
        'event_scripts': 'none',
        'peak': 0,
        'unsupported': unsupported,
        'rider_rules': dict(RIDER_RULES),
    }
    out.provenance['rider_rules'] = [{'id': 'og:%s:%s' % (SERIAL, RULE_SITE[k]),
                                      'src': {'rule': k, 'evidence': RULE_EVIDENCE[k]}} for k in sorted(RIDER_RULES)]
    return out


def _eval(coef, s, t):
    return [sum(coef[4 * a + k][j] * t ** (3 - a) * s ** (3 - k) for a in range(4) for k in range(4))
            for j in range(3)]


def showoff_race(up, out):
    """Showoff's race chunk (IR 1.10, race_freestyle.json; round T7G, OG.md 18.1). OG's Showoff rides the race's own
    .aip (its world loader names no other paths file: 0x2be068), so the chunk is the race's (its paths, time gates =
    the checkpoints, reset volumes) with the race's six lanes and OG's clock (SHOWOFF_CLOCK, 1/100 s). Megaplex's laps
    keep the lap gate's marker (no `lap_marker`). OG's Showoff medal thresholds are not read: no `medals`."""
    hx = lambda v: ['%08x' % struct.unpack('<I', struct.pack('<f', x))[0] if isinstance(x, float) else x for x in v]
    r = {k: v for k, v in out.race.items()}
    r['rules'] = dict(out.race['rules'], time_limit=SHOWOFF_CLOCK[up])
    r['starts'] = [dict(st, pos=hx(st['pos']), dir=hx(st['dir'])) for st in out.starts if st['kind'] == 'lane']
    out.provenance['freestyle_clock'] = [{'id': 'og:%s:%s' % (SERIAL, CLOCK_SITE),
                                          'src': {'course': COURSE[up], 'table': 'elf:0x27e140+12'}}]
    out.provenance['freestyle_offer'] = [{'id': 'og:%s:%s' % (SERIAL, LEFT_OUT_SITE), 'src': {'course': COURSE[up]}}]
    return r


def sky_clear(track, out, unsupported):
    """The frame's clear colour behind the sky (IR 1.5; OG.md 36): the course record's +72..+80 in the executable,
    read from the user's own SLUS_200.95 (ogworldconf.py), not the course's files. OG's sky model is an open band
    (to +19.7 degrees on 6 courses) whose top row its artists painted in this colour, drawn at OG's sky light (an
    ambient of 1.0: ogobjects.SKY_GREY), so above the band the player sees it. Black is the IR's absent value (SSX 3's
    clear, IR.md 15.1): a black course keeps no `clear_colour`, so its worlds stay byte for byte as before."""
    try:
        clears, elf_sha = ogworldconf.read(track.disc)
    except (ogworldconf.WorldConfError, discmod.DiscError) as e:
        unsupported.append({'source': 'og:%s' % ogworldconf.ELF_PATH,
                            'what': 'the sky\'s clear colour: %s (the frame clears to black)' % e})
        return
    rgb = clears[COURSE[track.name]]
    if rgb == (0, 0, 0):
        return
    out.sky['clear_colour'] = list(rgb)
    if all(m['path'] != ogworldconf.ELF_PATH for m in track.origin_members):
        track.origin_members.append({'path': ogworldconf.ELF_PATH, 'sha256': elf_sha})
    out.provenance['sky_clear'] = [{'id': 'og:%s:%s' % (SERIAL, ogworldconf.SITES['table']), 'src': {
        'course': COURSE[track.name], 'record': 'elf:0x%x' % ogworldconf.FILLER, 'offset': ogworldconf.CLEAR,
        'evidence': ogworldconf.EVIDENCE}}]


def draw_distance(up):
    """The camera's far plane OG uses on course @p up during a race, cm, as the IR's float32 hex: the course record's
    +0x60, never under the frame's default (DRAW_DISTANCE, DRAW_FLOOR; OG.md 20.9)."""
    as_f = lambda w: struct.unpack('<f', struct.pack('<I', w))[0]
    far = max(as_f(DRAW_DISTANCE[up][2]), as_f(DRAW_FLOOR[2]))
    return '%08x' % struct.unpack('<I', struct.pack('<f', far))[0]


def elf_claims(disc, claim):
    """The executable's words behind LEFT_OUT and SHOWOFF_CLOCK, read on the disc (OG.md 18.1)."""
    try:
        e = disc.read(SERIAL)
    except Exception as ex:     # noqa: BLE001 (a folder without the executable)
        claim(False, '%s: not read (%s)' % (SERIAL, ex))
        return
    claim(hashlib.sha256(e).hexdigest().startswith(ELF_SHA256), '%s: sha256 %s...' % (SERIAL, ELF_SHA256))
    ph, n = struct.unpack_from('<I', e, 0x1c)[0], struct.unpack_from('<H', e, 0x2c)[0]
    segs = [struct.unpack_from('<8I', e, ph + 32 * i) for i in range(n)]

    def word(va):
        o = next(s[1] + va - s[2] for s in segs if s[2] <= va < s[2] + s[4])
        return struct.unpack_from('<I', e, o)[0]
    claim(all(word(0x2aed90 + 4 * k) == m for k, m in LEFT_OUT.items()),
          'the track select screen\'s left-out masks (0x2aed90) are LEFT_OUT')
    claim(all(word(0x27e140 + 24 * COURSE[t] + 12) == c for t, c in SHOWOFF_CLOCK.items()),
          'the course table\'s Showoff clocks (0x27e140 + 12) are SHOWOFF_CLOCK')
    claim(all(word(st) == iw and (iw >> 21 & 0x1f) == 30 and iw & 0xffff == 0x7c * COURSE[t] + 0x60 and word(va) == fw
              for t, (st, iw, fw, va) in DRAW_DISTANCE.items()) and word(DRAW_FLOOR[0]) == DRAW_FLOOR[1] and
          word(DRAW_FLOOR[3]) == DRAW_FLOOR[2],
          'the course records\' far planes (0x21be10: +0x60 of record [course]) and the frame default (0x1bf484) are '
          'DRAW_DISTANCE and DRAW_FLOOR')
    try:
        clears, _ = ogworldconf.read(disc)
        chain = ogworldconf.chain_ok(ogworldconf.Elf(e))
    except ogworldconf.WorldConfError as ex:
        clears, chain = None, ex
    claim(chain is True and clears is not None,
          'the course records\' clear colours (0x21be10: +72..+80) run on a fake table and reach the frame\'s clear '
          'sprite (ogworldconf.CHAIN: 0x187344, 0x1899a4, 0x1c441c): %s' % (
              chain if clears is None else ' '.join('%d:%d,%d,%d' % ((k,) + c) for k, c in sorted(clears.items()))))
    claim(all(word(va) == w for va, w, _ in POOL_WORDS),
          'the world pass\'s patch pool (0x1d691c, 0x1d6060, 0x1d6068) is %d records of 24 bytes' % PATCH_POOL)


def check(track):
    """OG.md's "check" claims on one track; returns the failures."""
    fails = []

    def claim(ok, what):
        print('%s %s' % ('ok  ' if ok else 'FAIL', what))
        if not ok:
            fails.append(what)
    big = bigf.read(track.big)
    rebuilt = bytearray(track.big[:big[1] + 16])
    for n, o, s in big[2]:
        rebuilt += bytes(o - len(rebuilt)) + track.big[o:o + s]
    claim(bytes(rebuilt) == track.big, 'BIGF: the archive rebuilt from its table and members is byte-identical')
    claim(all(refpack.is_refpack(track.big[o:o + s]) and refpack.decode(track.big[o:o + s])[1] == s
              for _, o, s in big[2]), 'every member is one whole RefPack stream')
    for suffix in ('.ssh', 'l.ssh', '_sky.ssh'):
        d = track.member(suffix)
        claim(shps.write(ssh.read(d)) == d, '%s%s: SHPS GIMX re-encodes byte-identical' % (track.base, suffix))
    xd = track.member('.wdx')
    w = wdx.read(xd)
    claim(wdx.write(w) == xd, '.wdx: re-encodes byte-identical (version 9.71, the tables close)')
    data = track.member('.wdf')
    claim(wdf.roundtrip(data, w), '.wdf: the chunks tile the file; patches re-encode byte-identical')
    ad = track.member('.aip')
    a = ogaip.read(ad)
    claim(ogaip.write(a) == ad, '.aip: re-encodes byte-identical (%d race lines, %d AI paths)'
          % (len(a['lines']), len(a['ai'])))
    pats = [p for _, _, p in wdf.patches(data, w)]
    worst = 0.0
    for p in pats:
        ev = [_eval(p['coef'], s, t) for s, t in ((0, 0), (0, 1), (1, 0), (1, 1))]
        worst = max(worst, max(abs(x - y) for e, c in zip(ev, p['corners']) for x, y in zip(e, c)))
    claim(worst < 0.05, 'patches: the power basis reproduces the stored corners (worst %.3f cm)' % worst)
    claim(all(p['lm'][2:] == (0.0625, 0.0625) for p in pats), 'patches: every light rectangle is 1/16 of a page')
    claim(all(p['tail'] == 0xFFFFFFFF for p in pats), 'patches: the last word is 0xFFFFFFFF')
    nmat = len(w['materials'])
    nimg = len(ssh.read(track.member('.ssh'))['shapes'])
    claim(all(p['material'] < nmat for p in pats) and all(m[1] < nimg for m in w['materials']),
          'patches name materials (< %d) and materials name .ssh shapes (< %d)' % (nmat, nimg))
    lanes = ogaip.lanes(a)
    near = []
    for lane, k, pos, d in lanes:
        best = None
        for p in pats:
            if p['min'][0] - 1 <= pos[0] <= p['max'][0] + 1 and p['min'][1] - 1 <= pos[1] <= p['max'][1] + 1:
                z = _height(p, pos)
                if z is not None and (best is None or abs(pos[2] - z) < abs(pos[2] - best)):
                    best = z
        near.append(None if best is None else pos[2] - best)
    claim(all(h is not None and h >= -60.0 for h in near),
          'no lane is under the terrain; heights above it (cm; some lanes stand on objects): %s'
          % ', '.join('-' if h is None else '%.0f' % h for h in near))
    _check_objects(track, w, data, claim)
    elf_claims(track.disc, claim)
    return fails


def _check_objects(track, w, data, claim):
    """OG.md 13's "check" claims: the models, the sky model, the .wfx, the instances, the splines, the effects."""
    import math
    wr = track.member('.wdr')
    models = wdr.read(wr, w['models'])
    claim(all(wdr.reencoded(wr, m) == wr[m['at']:m['at'] + m['size']] for m in models),
          '.wdr: %d models tile the file; every packet (%d) re-encodes byte-identical'
          % (len(models), sum(len(m['meshes']) for m in models)))
    claim(all(r['material'] < len(w['materials']) for m in models for r in m['meshes']),
          '.wdr: every mesh names a .wdx material')
    sd = track.member('_sky.mdr')
    sky = wdr.read_sky(sd)
    claim(wdr.reencoded(sd, sky) == sd[:sky['size']] and all(r['material'] < len(sky['materials'])
                                                             for r in sky['meshes']),
          '_sky.mdr: one model and its material table close the file; packets re-encode byte-identical')
    fd = track.member('.wfx')
    fx = wfx.read(fd)
    claim(wfx.write(fx, len(fd)) == fd, '.wfx: re-encodes byte-identical (%d collision models, %d sphere bodies)'
          % (len(fx['cmodels']), len(fx['bodies'])))
    ins = ogobjects.instances(data, w)
    ok = all(ogobjects.encode_instance(i) == data[c['inst'] + wdf.INSTANCE * k:c['inst'] + wdf.INSTANCE * (k + 1)]
             for (cell, c), (k_cell, k, i) in _inst_chunks(data, w, ins))
    claim(ok, 'instances: every 0x110 record re-encodes byte-identical (%d)' % len(ins))
    claim(all(0 <= i['model'] < len(models) and (cell, k) == (i['cell'], i['index']) for cell, k, i in ins),
          'instances: +0xC0 is the instance\'s own (cell, index); +0xCC names a model')
    claim(all(abs(math.sqrt(sum(i['matrix'][4 * r + c] ** 2 for c in range(3))) - 1) < 1e-3 for _, _, i in ins
              for r in range(3)), 'instances: the matrix rows are unit length (no scale)')
    claim(all((i['method'] != ogobjects.M_MESH or i['cmodel'] < len(fx['cmodels'])) and
              (i['method'] != ogobjects.M_BODY or i['body'] < len(fx['bodies'])) and
              (i['slots'] == 0xFFFF or i['slots'] < len(fx['slots'])) for _, _, i in ins),
          'instances: method 1 names a .wfx collision model, method 3 a sphere body, +0xFC a slot set')
    segs = ogobjects.segments(data, w)
    seen, gap, dist = set(), 0.0, 0.0
    for k, sp in enumerate(ogobjects.splines(w)):
        prev, acc = None, 0.0
        for sg in ogobjects.spline_segments(sp, segs, k):
            r = sg['rows']
            p1 = [sum(r[q][c] for q in range(4)) for c in range(3)]
            if prev:
                gap = max(gap, max(abs(prev[c] - r[3][c]) for c in range(3)))
            dist = max(dist, abs(sg['start'] - acc) / max(1.0, acc))
            prev, acc = p1, acc + sg['length']
            seen.add(id(sg))
    claim(len(seen) == len(segs) and gap < 1.0 and dist < 1e-4,
          'splines: their segments (%d) are reached through the links; consecutive ones meet within %.3f cm; '
          'each start distance is the sum of the lengths before it' % (len(segs), gap))
    s, ok = fx['stream'], True
    for n, o in fx['effect_index']:
        for _ in range(n):
            t, sz = struct.unpack_from('<HH', s, o)
            ok = ok and sz >= 4 and sz % 4 == 0 and o + sz <= len(s) and t < 18
            o += sz
    claim(ok, '.wfx effects: (u16 type < 18, u16 size) records tile each effect\'s span')


def _inst_chunks(data, w, ins):
    """[((cell, chunk layout), decoded instance tuple)] pairing each instance with its chunk."""
    lay = dict(wdf.chunks(data, w))
    return [((cell, lay[cell]), (cell, k, i)) for cell, k, i in ins]


def _height(p, pos):
    """The patch's z at (x, y): a 17 x 17 search over (s, t), refined twice, or None when (x, y) is off the patch."""
    best, arg, st = None, None, (0.5, 0.5)
    for step, n in ((1 / 16, 8), (1 / 128, 8), (1 / 1024, 8)):
        cs, ct = st
        for i in range(-n, n + 1):
            for j in range(-n, n + 1):
                s_, t_ = min(max(cs + i * step, 0.0), 1.0), min(max(ct + j * step, 0.0), 1.0)
                q = _eval(p['coef'], s_, t_)
                dd = (q[0] - pos[0]) ** 2 + (q[1] - pos[1]) ** 2
                if best is None or dd < best:
                    best, arg, st = dd, q, (s_, t_)
    return arg[2] if best < 10.0 ** 2 else None


def survey(disc):
    for name in TRACKS:
        try:
            tr = Track(disc, name, any_revision=True)
            w = wdx.read(tr.member('.wdx'))
            ch = wdf.chunks(tr.member('.wdf'), w)
            surf = {}
            for _, _, p in wdf.patches(tr.member('.wdf'), w):
                surf[p['surface']] = surf.get(p['surface'], 0) + 1
            a = ogaip.read(tr.member('.aip'))
            print('%-9s sha256 %s chunks %d patches %d instances %d lights %d segments %d materials %d lines %d '
                  'ai %d surfaces %s' % (name, hashlib.sha256(tr.big).hexdigest()[:16], len(ch),
                                         sum(c['n_patch'] for _, c in ch), sum(c['n_inst'] for _, c in ch),
                                         sum(c['n_light'] for _, c in ch), sum(c['n_seg'] for _, c in ch),
                                         len(w['materials']), len(a['lines']), len(a['ai']),
                                         ','.join('%d:%d' % kv for kv in sorted(surf.items()))))
        except (ImportError_, discmod.DiscError, wdx.WdxError, wdf.WdfError, ogaip.AipError) as e:
            print('%-9s error: %s' % (name, e))


def info(track):
    w = wdx.read(track.member('.wdx'))
    print('%s (%s): members %s' % (track.name, track.title, ', '.join('%s %d' % (n, len(d))
                                                                       for n, d in track.files.items())))
    print('wdx: min %s max %s cell %d grid %d x %d models %d materials %d slots %d splines %d'
          % (tuple(round(v) for v in w['min']), tuple(round(v) for v in w['max']), w['cell'], w['rows'], w['cols'],
             w['n_models'], w['n_materials'], w['n_slots'], w['n_splines']))
    for lane, k, pos, d in ogaip.lanes(ogaip.read(track.member('.aip'))):
        print('lane %d: AI path %d at (%.0f, %.0f, %.0f) dir (%.3f, %.3f, %.3f)' % ((lane, k) + tuple(pos) + tuple(d)))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    src = ap.add_mutually_exclusive_group(required=True)
    src.add_argument('--image')
    src.add_argument('--disc')
    ap.add_argument('--track', default='SNOW')
    ap.add_argument('--any-revision', action='store_true')
    ap.add_argument('cmd', choices=('info', 'check', 'import', 'survey'))
    ap.add_argument('-o', '--out')
    ap.add_argument('--keep-shown', default='', help='comma-separated trigger instance names whose dead toggles are '
                    'not imported (Aloha: triggertopdissapear_00 keeps the start area on PC; OG.md 16.4)')
    args = ap.parse_args(argv)
    try:
        disc = discmod.Disc(image=args.image) if args.image else discmod.Disc(root=args.disc)
        if args.cmd == 'survey':
            survey(disc)
            return 0
        track = Track(disc, args.track.upper(), args.any_revision)
        if args.cmd == 'info':
            info(track)
        elif args.cmd == 'check':
            fails = check(track)
            print('%d failures' % len(fails))
            return 1 if fails else 0
        else:
            if not args.out:
                ap.error('import needs -o DIR')
            import ir as irmod
            ir_ = build(track, frozenset(x for x in args.keep_shown.split(',') if x))
            h = irmod.write(ir_, args.out)
            print('IR written to %s, hash %s: %d patches, %d textures, %d starts; objects %s'
                  % (args.out, h, len(ir_.patches), len(ir_.textures), len(ir_.starts),
                     ', '.join('%s %s' % kv for kv in sorted(track.stats.items()))))
    except (ImportError_, discmod.DiscError, bigf.BigfError, wdx.WdxError, wdf.WdfError, ogaip.AipError,
            shps.ShpsError, ssh.SshError, refpack.RefPackError, ogsurfaces.SurfaceError, wdr.WdrError,
            wfx.WfxError, ogobjects.ObjectsError, ogsounds.SoundsError) as e:
        print('error: %s' % e, file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
