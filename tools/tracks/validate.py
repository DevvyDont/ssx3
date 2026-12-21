#!/usr/bin/env python3
"""Track import T1: the validator for the Track IR, schema 1 (docs/tracks/IR.md 9; PLAN.md 3.4).

    python3 -I tools/tracks/validate.py IR_DIR [--course SECTION] [--sky SECTION]

Checks, in order: the manifest and its chunk table (sha256, sizes, no unlisted file, the canonical form); every
float finite; references, roles, enums and flags; bounds; the identifiers; the markers; the provenance; then the
budgets with the D14 limits, from the compiled layout (the compiler's own numbers: tools/tracks/compile.py). Prints
the errors (exit 1), then the summary lines (`reset` patches, the `unsupported` list) and the budget report.
Custom tracks get the same checks.
"""
import argparse
import copy
import math
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))    # -I leaves the script's folder out of sys.path
import ir as I  # noqa: E402
import paths as P  # noqa: E402
import validate_obj  # noqa: E402

MAX_COORD = float(1 << 24)      # cm: a patch's points stay within +-167 km
MAX_EXTENT = 50000.0            # cm: a patch spans at most 500 m (a sanity bound: each record carries its own sphere
                                # and box; Tricky's largest span 254 m, Elysium: COMPILER.md 10)
MAX_UV = 64.0
LM_EPS = 1e-6
START_ABOVE = 5000.0            # cm: a start may sit 50 m above the course's box
DENY = {"BAM", "DBG", "TRANSP", "A", "B", "C", "D", "E"}       # retail worlds and BE section names (below) are taken


def retail_names():
    import compile as C
    return DENY | set(C.COURSE_BE) | set(C.SKIES)


def check_manifest(m, errs):
    def need(cond, text):
        if not cond:
            errs.append("manifest: " + text)
    need(re.fullmatch(r"[a-z0-9-]{1,40}", str(m.get("slug", ""))), "slug must be 1-40 of [a-z0-9-]")
    eng = str(m.get("engine", ""))
    need(re.fullmatch(r"[A-Za-z0-9_]{1,15}", eng), "engine must be 1-15 of [A-Za-z0-9_]")
    need(eng.upper() not in retail_names() and not eng.upper().endswith("SKY"),
         "engine %r is a retail world or section name" % eng)
    title = m.get("title", "")
    need(isinstance(title, str) and 1 <= len(title) <= 31 and all(32 <= ord(c) < 127 for c in title),
         "title must be 1-31 printable ASCII characters")
    o = m.get("origin", {})
    need(o.get("game") in ("ssx3", "tricky", "og", "custom"), "origin.game")
    need(isinstance(o.get("serial"), str) and isinstance(o.get("ver"), str), "origin.serial / origin.ver")
    mem = o.get("members", [])
    need(isinstance(mem, list) and all(re.fullmatch(r"[0-9a-f]{64}", str(x.get("sha256", ""))) for x in mem) and
         mem == sorted(mem, key=lambda x: x.get("path", "")), "origin.members: {path, sha256} sorted by path")
    imp = m.get("importer", {})
    need(isinstance(imp.get("name"), str) and isinstance(imp.get("version"), int), "importer {name, version}")
    need(isinstance(m.get("license"), str) and m.get("license"), "license")
    ev = m.get("event", {})
    need(ev.get("kind") in I.EVENT_KINDS, "event.kind must be one of %s" % ", ".join(I.EVENT_KINDS))
    modes = ev.get("modes", [])
    need(isinstance(modes, list) and modes and all(x in I.MODES for x in modes) and len(set(modes)) == len(modes),
         "event.modes")
    need(m.get("event_scripts") in I.SCRIPTS, "event_scripts")
    need(isinstance(m.get("peak"), int) and 0 <= m.get("peak", -1) <= 2, "peak 0-2")
    un = m.get("unsupported", [])
    need(all(isinstance(u.get("source"), str) and isinstance(u.get("what"), str) for u in un), "unsupported")
    if "rider_rules" in m:
        rr = m["rider_rules"]
        need(isinstance(rr, dict) and all(k in I.RIDER_RULES and isinstance(v, bool) for k, v in rr.items()),
             "rider_rules: booleans among %s" % ", ".join(I.RIDER_RULES))
    if "catch_up" in m:
        cu = m["catch_up"]
        ok = isinstance(cu, dict) and set(cu) == {"rule", "early", "offset"} and cu.get("rule") in I.CATCHUP_RULES
        try:
            ok = ok and I.hexf(cu["early"]) >= 0.0 and isinstance(I.hexf(cu["offset"]), float)
        except (I.IRError, KeyError, TypeError):
            ok = False
        need(ok, "catch_up: {rule: %s, early: f32 hex >= 0, offset: f32 hex}" % " / ".join(I.CATCHUP_RULES))


def check_textures(ir, errs):
    nt = ir.native.get("textures")
    if nt is not None and len(nt) != len(ir.textures):
        errs.append("native/textures.json: %d entries for %d textures" % (len(nt), len(ir.textures)))
    for i, t in enumerate(ir.textures):
        w, h, fmt = t["width"], t["height"], t["format"]
        e = "texture %d" % i
        if t["role"] not in I.ROLES or fmt not in I.FORMATS:
            errs.append("%s: role / format" % e)
            continue
        if t["role"] == "lightmap" and fmt != "rgba32":
            errs.append("%s: a lightmap must be rgba32" % e)
        if not all(isinstance(x, int) and 8 <= x <= 1024 and x & (x - 1) == 0 for x in (w, h)):
            errs.append("%s: %rx%r is not a power of two in 8-1024" % (e, w, h))
            continue
        if not 1 <= len(t["levels"]) <= 7 or (w >> (len(t["levels"]) - 1)) < 1 or (h >> (len(t["levels"]) - 1)) < 1:
            errs.append("%s: %d mip levels" % (e, len(t["levels"])))
            continue
        bpt = 4 if fmt == "rgba32" else 1
        top = 0
        for lv, px in enumerate(t["levels"]):
            if len(px) != (w >> lv) * (h >> lv) * bpt:
                errs.append("%s: level %d has %d bytes" % (e, lv, len(px)))
            elif bpt == 1:
                top = max(top, max(px))
        if fmt == "rgba32":
            if t["palette"] is not None:
                errs.append("%s: an rgba32 texture with a palette" % e)
        else:
            n = len(t["palette"] or b"") // 4
            cap = 16 if fmt == "indexed4" else 256
            if not 1 <= n <= cap:
                errs.append("%s: %d palette entries (1-%d)" % (e, n, cap))
            elif top >= n:
                errs.append("%s: texel index %d beyond the palette (%d)" % (e, top, n))
        if t.get("name") is not None and not (isinstance(t["name"], str) and len(t["name"]) <= 31 and
                                              all(32 <= ord(c) < 127 for c in t["name"])):
            errs.append("%s: name" % e)


def tex_ref(ir, i, role, allow_none, errs, what):
    if i == -1 and allow_none:
        return
    if not isinstance(i, int) or not 0 <= i < len(ir.textures):
        errs.append("%s: texture %r does not resolve" % (what, i))
    elif ir.textures[i]["role"] != role:
        errs.append("%s: texture %d is a %s, not a %s" % (what, i, ir.textures[i]["role"], role))


def eval4(c):
    pts = []
    for i in range(4):
        for j in range(4):
            s, t = i / 3.0, j / 3.0
            ts, ss = (t * t * t, t * t, t, 1.0), (s * s * s, s * s, s, 1.0)
            p = [0.0, 0.0, 0.0]
            for a in range(4):
                for k in range(4):
                    wgt = ts[a] * ss[k]
                    for x in range(3):
                        p[x] += c[(a * 4 + k) * 3 + x] * wgt
            pts.append(p)
    return pts


def _schema(ir):
    """The manifest's schema as a tuple of ints ((1, 0) when it has none)."""
    try:
        return tuple(int(x) for x in str(getattr(ir, "manifest_raw", {}).get("schema", "1.0")).split("."))
    except ValueError:
        return (1, 0)


def check_patches(ir, errs, info):
    lo, hi = [math.inf] * 3, [-math.inf] * 3
    resets = masked = 0
    v18 = _schema(ir) >= (1, 8)
    np_ = ir.native.get("patches")
    if np_ is not None and len(np_) != len(ir.patches):
        errs.append("native/patches.bin: %d records for %d patches" % (len(np_), len(ir.patches)))
    if not ir.patches:
        errs.append("patches: none")
    for n, p in enumerate(ir.patches):
        e = "patch %d (%s)" % (n, _src(ir, "patches", n))
        floats = p[0:60]
        if not all(math.isfinite(x) for x in floats):
            errs.append("%s: a float is not finite" % e)
            continue
        pts = eval4(p[0:48])
        if any(abs(x) >= MAX_COORD for q in pts for x in q):
            errs.append("%s: outside the world bounds (+-2^24 cm)" % e)
        plo = [min(q[k] for q in pts) for k in range(3)]
        phi = [max(q[k] for q in pts) for k in range(3)]
        if max(phi[k] - plo[k] for k in range(3)) > MAX_EXTENT:
            errs.append("%s: spans more than %d m" % (e, MAX_EXTENT / 100))
        for k in range(3):
            lo[k], hi[k] = min(lo[k], plo[k]), max(hi[k], phi[k])
        if any(abs(x) > MAX_UV for x in p[48:56]):
            errs.append("%s: a corner uv beyond +-64" % e)
        u0, v0, du, dv = p[56:60]
        if not all(-LM_EPS <= x <= 1 + LM_EPS for x in (u0, v0, u0 + du, v0 + dv)):
            errs.append("%s: the lightmap rectangle leaves its page" % e)
        tex_ref(ir, p[60], "image", False, errs, e)
        tex_ref(ir, p[61], "lightmap", True, errs, e)
        tex_ref(ir, p[62], "image", True, errs, e)
        if not 0 <= p[63] < len(I.SURFACES):
            errs.append("%s: surface %d not in the IR enum" % (e, p[63]))
        pf = p[64]
        if pf & ~I.PATCH_FLAGS:
            errs.append("%s: unknown flag bits 0x%X" % (e, pf & ~I.PATCH_FLAGS))
        if p[65] > I.MODES_ALL or (p[65] == 0) == v18:      # schema 1.8 (IR.md 19): 1-7; before: 0, every mode
            errs.append("%s: modes %d (1-7 from schema 1.8, 0 before it)" % (e, p[65]))
        masked += I.patch_modes(p) != I.MODES_ALL
        if bool(pf & I.PF_COLLIDE) == bool(pf & I.PF_NO_COLLISION):
            errs.append("%s: exactly one of collide / no_collision" % e)
        resets += bool(pf & I.PF_RESET)
    if resets:
        info.append("reset on %d patches (m_sSurfaceFlags 0x02: contact resets the rider)" % resets)
    if masked:
        info.append("mode-masked patches: %d (a world leaves out those outside its modes: compile.py --modes)"
                    % masked)
    return lo, hi


def _hexes(v, n):
    if not isinstance(v, list) or len(v) != n or not all(isinstance(x, str) and len(x) == 8 for x in v):
        return None
    try:
        out = [I.hexf(x) for x in v]
    except (ValueError, I.IRError):
        return None
    return out if all(math.isfinite(x) for x in out) else None


def check_race(ir, errs, info):
    """IR 1.2's race chunk (IR.md 12): paths, events, checkpoints, reset volumes, the starts' paths, and what a race
    needs (6 lanes, a finish, a reset path)."""
    modes = ir.manifest.get("event", {}).get("modes", [])
    r = ir.race
    if r is None:
        if "race" in modes and _schema(ir) >= (1, 2):
            errs.append("race.json: the event offers race but the IR has no race chunk")
        return
    for key in ("ai_paths", "track_paths", "checkpoints", "reset_volumes", "rules"):
        if key not in r:
            errs.append("race.json: no %s" % key)
            return
    finishes, resettable, backwards = 0, 0, 0
    for kind in ("ai_paths", "track_paths"):
        for k, p in enumerate(r[kind]):
            e = "race.json %s %d" % (kind, k)
            if _hexes(p.get("start"), 3) is None:
                errs.append("%s: start" % e)
            for n in p.get("nodes", []):
                v = _hexes(n, 4)
                if v is None or v[3] < 0 or abs(math.sqrt(v[0] ** 2 + v[1] ** 2) - 1.0) > 1e-3:
                    errs.append("%s: a node is not (a unit x / y direction, the rise per cm, length >= 0)" % e)
                    break
            for ev in p.get("events", []):
                if not (isinstance(ev, list) and len(ev) == 4 and ev[0] in P.EVENT_NAMES and isinstance(ev[1], int)
                        and _hexes(ev[2:], 2) is not None):
                    errs.append("%s: event %r" % (e, ev))
                    break
                a, b = _hexes(ev[2:], 2)
                backwards += a > b
                finishes += ev[0] == "finish" and kind == "track_paths"
            if kind == "ai_paths":
                if p.get("reset") not in (0, 1) or not isinstance(p.get("weight"), int) or \
                        not -1 <= p["weight"] <= 100:
                    errs.append("%s: reset (0 / 1) or weight (-1, 0-100)" % e)
                resettable += p.get("reset") == 1
            elif _hexes([p.get("distance_left")], 1) is None or _hexes([p["distance_left"]], 1)[0] < 0:
                errs.append("%s: distance_left" % e)
    if len(r["checkpoints"]) > P.MAX_CHECKPOINTS:
        errs.append("race.json: %d checkpoints (at most %d: cPathSys::CheckpointList)" % (len(r["checkpoints"]),
                                                                                         P.MAX_CHECKPOINTS))
    for k, c in enumerate(r["checkpoints"]):
        d = _hexes([c.get("distance_left")], 1)
        if d is None or d[0] <= 0 or not isinstance(c.get("time_bonus"), int):
            errs.append("race.json checkpoint %d: distance_left > 0 (a zero ends the game's list), time_bonus" % k)
    for k, v in enumerate(r["reset_volumes"]):
        axes = v.get("axes")
        if _hexes(v.get("centre"), 3) is None or not isinstance(axes, list) or len(axes) != 3 or \
                any(_hexes(a, 3) is None for a in axes) or _hexes([v.get("delay")], 1) is None or \
                not isinstance(v.get("source"), str):
            errs.append("race.json reset volume %d: centre, axes (3 x 3), delay, source" % k)
        elif I.hexf(v["delay"]) != 0.0:
            errs.append("race.json reset volume %d: delay %s (only 0: an immediate reset)" % (k, v["delay"]))
        elif v.get("test", "position") not in ("position", "sphere_mesh", "sphere_box"):
            errs.append("race.json reset volume %d: test %r (position, sphere_mesh or sphere_box; IR 1.32)" %
                        (k, v.get("test")))
        elif v.get("test") == "sphere_mesh" and (
                not isinstance(v.get("tris"), list) or not v["tris"] or any(_hexes(t, 9) is None for t in v["tris"])
                or v.get("sided") not in (1, 2) or "reach" in v):
            errs.append("race.json reset volume %d: sphere_mesh: tris (9 floats each), sided 1 or 2, no reach (IR 1.32)"
                        % k)
        elif v.get("test") == "sphere_box" and (
                not isinstance(v.get("obox"), dict) or _hexes(v["obox"].get("centre"), 3) is None or
                not isinstance(v["obox"].get("axes"), list) or len(v["obox"]["axes"]) != 3 or
                any(_hexes(a, 3) is None for a in v["obox"]["axes"]) or _hexes(v["obox"].get("half"), 3) is None or
                any(x < 0.0 for x in _hexes(v["obox"]["half"], 3)) or "tris" in v or
                any(abs(sum(x * x for x in _hexes(a, 3)) - 1.0) > 1e-3 for a in v["obox"]["axes"])):
            errs.append("race.json reset volume %d: sphere_box: obox (centre, 3 unit axes, half >= 0), no tris "
                        "(IR 1.32)" % k)
        elif v.get("test", "position") == "position" and "tris" in v and (
                not isinstance(v["tris"], list) or not v["tris"] or any(_hexes(t, 9) is None for t in v["tris"]) or
                _hexes([v.get("reach")], 1) is None or not I.hexf(v["reach"]) > 0.0):
            errs.append("race.json reset volume %d: tris (a list of 9 floats each), reach > 0 (IR 1.6)" % k)
    for i, s in enumerate(ir.starts):
        for key, lst in (("ai_path", r["ai_paths"]), ("track_path", r["track_paths"])):
            if key in s and not (isinstance(s[key], int) and 0 <= s[key] < len(lst)):
                errs.append("markers.json start %d: %s %r does not resolve" % (i, key, s.get(key)))
    if "race" in modes:
        lanes = sorted(s["index"] for s in ir.starts if s["kind"] == "lane")
        if lanes != list(range(6)):
            errs.append("race: lanes %s (a race needs lanes 0-5)" % lanes)
        if not finishes:
            errs.append("race: no track path has a finish event")
        if not resettable:
            errs.append("race: no AI path a rider can be reset onto (reset 1)")
        if not r["ai_paths"] or not r["track_paths"]:
            errs.append("race: no AI path or no track path (the load faults without them)")
    if backwards:
        info.append("race: %d events end before they start (kept as the source has them)" % backwards)
    info.append("race: %d AI paths (%d resettable), %d track paths, %d finish events, %d checkpoints, %d reset "
                "volumes" % (len(r["ai_paths"]), resettable, len(r["track_paths"]), finishes, len(r["checkpoints"]),
                             len(r["reset_volumes"])))


def _on_lane0(st, lanes):
    """IR start @p st (not a lane) with its paths on @p lanes' first (a freestyle world's paths are the SOP's)."""
    keys = [k for k in ("ai_path", "track_path") if k in st and lanes and k in lanes[0]]
    return dict(st, **{k: lanes[0][k] for k in keys})


def check_race_freestyle(ir, errs, info):
    """IR 1.10's Showoff race chunk (IR.md 21): race.json's checks (check_race) on its paths with its own six lanes
    (`starts`), a clock (`rules.time_limit`, 1/100 s, >= 0), a lap marker and the medals' thresholds (IR 1.13)."""
    rf = ir.race_freestyle
    if rf is None:
        return
    starts, rules = rf.get("starts"), rf.get("rules", {})
    if not isinstance(starts, list) or any(not isinstance(st, dict) or _hexes(st.get("pos"), 3) is None or
                                           _hexes(st.get("dir"), 3) is None for st in starts):
        errs.append("race_freestyle.json: starts (the IR starts' form, hex floats)")
        return
    if not isinstance(rules.get("time_limit"), int) or rules["time_limit"] < 0:
        errs.append("race_freestyle.json: rules.time_limit (1/100 s, an int >= 0)")
    if "lap_marker" in rules and _hexes([rules["lap_marker"]], 1) is None:
        errs.append("race_freestyle.json: rules.lap_marker")
    md = rules.get("medals")
    if md is not None and (not isinstance(md, list) or len(md) != 3 or any(not isinstance(x, int) for x in md) or
                           not 0 < md[2] <= md[1] <= md[0]):
        errs.append("race_freestyle.json: rules.medals ([gold, silver, bronze] points, ints, gold >= silver >= "
                    "bronze > 0)")
    v = copy.copy(ir)
    v.race = {k: val for k, val in rf.items() if k != "starts"}
    v.starts = [_on_lane0(st, starts) for st in ir.starts if st["kind"] != "lane"] + starts
    sub, sinfo = [], []
    check_race(v, sub, sinfo)
    errs.extend("race_freestyle: " + e.replace("race.json", "race_freestyle.json") for e in sub)
    info.extend("freestyle " + i for i in sinfo)


def _src(ir, kind, n):
    lst = ir.provenance.get(kind, [])
    return lst[n]["id"] if n < len(lst) and isinstance(lst[n], dict) else "?"


def check_materials(ir, errs):
    nm = ir.native.get("materials")
    if nm is not None and len(nm) != len(ir.materials):
        errs.append("native/materials.json: %d entries for %d materials" % (len(nm), len(ir.materials)))
    for i, m in enumerate(ir.materials):
        e = "material %d" % i
        tex_ref(ir, m.get("texture"), "image", True, errs, e)
        tex_ref(ir, m.get("texture2"), "image", True, errs, e)
        if m.get("blend") not in I.BLENDS or not all(isinstance(m.get(k), bool) for k in ("clamp_u", "clamp_v",
                                                                                       "reflect")):
            errs.append("%s: blend / clamp / reflect" % e)
        if m.get("reflect") and m.get("texture2", -1) < 0:
            errs.append("%s: reflect without texture2" % e)
        if "flip" in m:         # schema 1.7 (IR.md 18.3): a texture-flip sequence, frame 0 first
            fl = m["flip"]
            if not isinstance(fl, list) or not 1 <= len(fl) <= FLIP_MAX or not all(isinstance(x, int) for x in fl):
                errs.append("%s: flip: 1 to %d texture indices" % (e, FLIP_MAX))
            else:
                for x in fl:
                    tex_ref(ir, x, "image", False, errs, e + " flip")


FLIP_MAX = 64                   # a flip sequence's frames (Tricky's longest: 16)


def check_sky(ir, errs):
    sky = ir.sky
    tx, mats = sky.get("textures", []), sky.get("materials", [])
    if tx != sorted(set(tx)):
        errs.append("sky: textures must be ascending and unique")
    for t in tx:
        tex_ref(ir, t, "image", False, errs, "sky")
    for m in mats:
        if not isinstance(m, int) or not 0 <= m < len(ir.materials):
            errs.append("sky: material %r does not resolve" % (m,))
    if len(set(mats)) != len(mats):
        errs.append("sky: a material listed twice")
    if sky.get("geometry") not in ("none", "native", "instances", "dome"):
        errs.append("sky: geometry must be none, native, instances or dome (IR.md 5, 11.5)")
    elif sky.get("geometry") == "native" and "sky" not in ir.native:
        errs.append("sky: geometry native without native/sky.json")
    # schema 1.5 (IR.md 15): the frame's clear colour behind the sky, 3 ints 0-255, with its evidence in provenance
    if "clear_colour" in sky:
        c = sky["clear_colour"]
        if not (isinstance(c, list) and len(c) == 3 and
                all(isinstance(v, int) and not isinstance(v, bool) and 0 <= v <= 255 for v in c)):
            errs.append("sky: clear_colour must be [r, g, b], ints 0-255 (IR.md 15)")
        ent = ir.provenance.get("sky_clear")
        if not (isinstance(ent, list) and len(ent) == 1 and isinstance(ent[0], dict) and
                isinstance(ent[0].get("id"), str) and isinstance(ent[0].get("src"), dict) and
                isinstance(ent[0]["src"].get("evidence"), str) and ent[0]["src"]["evidence"]):
            errs.append("provenance: sky_clear needs one {id, src: {evidence}} for sky.clear_colour (IR.md 15)")
    # schema 1.41 (IR.md 48): the camera's far plane, a float32 hex in cm (100 m to 10 km), with its evidence
    if "draw_distance" in sky:
        try:
            far = I.hexf(sky["draw_distance"]) if isinstance(sky["draw_distance"], str) else None
        except I.IRError:
            far = None
        if far is None or not 10000.0 <= far <= 1000000.0:
            errs.append("sky: draw_distance must be a float32 hex, cm, 10,000 to 1,000,000 (IR.md 48)")
        ent = ir.provenance.get("sky_draw")
        if not (isinstance(ent, list) and len(ent) == 1 and isinstance(ent[0], dict) and
                isinstance(ent[0].get("id"), str) and isinstance(ent[0].get("src"), dict) and
                isinstance(ent[0]["src"].get("evidence"), str) and ent[0]["src"]["evidence"]):
            errs.append("provenance: sky_draw needs one {id, src: {evidence}} for sky.draw_distance (IR.md 48)")
    # schema 1.41 (IR.md 48): the patches drawn a view at most, whatever their LOD, with its evidence
    if "patch_pool" in sky:
        n = sky["patch_pool"]
        if not (isinstance(n, int) and not isinstance(n, bool) and 1 <= n <= 65535):
            errs.append("sky: patch_pool must be an int, 1 to 65,535 (IR.md 48)")
        ent = ir.provenance.get("sky_pool")
        if not (isinstance(ent, list) and len(ent) == 1 and isinstance(ent[0], dict) and
                isinstance(ent[0].get("id"), str) and isinstance(ent[0].get("src"), dict) and
                isinstance(ent[0]["src"].get("evidence"), str) and ent[0]["src"]["evidence"]):
            errs.append("provenance: sky_pool needs one {id, src: {evidence}} for sky.patch_pool (IR.md 48)")


def check_markers(ir, errs, lo, hi):
    kinds = [s["kind"] for s in ir.starts]
    if kinds.count("freeride") != 1:
        errs.append("markers: %d freeride starts (exactly one)" % kinds.count("freeride"))
    seen = set()
    for n, s in enumerate(ir.starts):
        e = "start %d" % n
        if s["kind"] not in I.START_KINDS or not isinstance(s["index"], int) or s["index"] < 0:
            errs.append("%s: kind / index" % e)
            continue
        if s["kind"] == "lane" and s["index"] > 5:
            errs.append("%s: lane %d (0-5)" % (e, s["index"]))
        if s["kind"] == "spawn" and s["index"] == 1:
            errs.append("%s: spawn 1 (SSX 3's session point 1 is free ride's; IR.md 6)" % e)
        if (s["kind"], s["index"]) in seen:
            errs.append("%s: %s %d twice" % (e, s["kind"], s["index"]))
        seen.add((s["kind"], s["index"]))
        if not any(s["dir"]):
            errs.append("%s: a zero direction" % e)
        if math.isfinite(lo[0]) and not all(lo[k] <= s["pos"][k] <= hi[k] + (START_ABOVE if k == 2 else 0)
                                            for k in range(3)):
            errs.append("%s: outside the course's box" % e)


def check_provenance(ir, errs):
    need = {"patches": ("surface", "texture", "lightmap", "shine"), "textures": ("id", "format"),
            "materials": ("id", "flags"), "starts": ("id",)}
    count = {"patches": len(ir.patches), "textures": len(ir.textures), "materials": len(ir.materials),
             "starts": len(ir.starts)}
    for kind, keys in need.items():
        lst = ir.provenance.get(kind)
        if not isinstance(lst, list) or len(lst) != count[kind]:
            errs.append("provenance: %s has %s entries for %d elements" % (kind, len(lst or []), count[kind]))
            continue
        for n, ent in enumerate(lst):
            ok = isinstance(ent, dict) and isinstance(ent.get("id"), str) and isinstance(ent.get("src"), dict) and \
                all(k in ent["src"] for k in keys) and \
                all(isinstance(v, (int, str)) and not isinstance(v, bool) for v in ent["src"].values())
            if not ok:
                errs.append("provenance: %s %d needs {id, src: {%s}} with ints or strings" % (kind, n, ", ".join(keys)))
                break
    # schema 1.4: each rider rule carries its evidence (IR.md 14): {id, src: {rule, evidence}}, one per manifest key
    rules = ir.manifest.get("rider_rules", {})
    ent = ir.provenance.get("rider_rules", [])
    have = sorted(e.get("src", {}).get("rule", "") for e in ent if isinstance(e, dict)) if isinstance(ent, list) else []
    if rules and (have != sorted(rules) or not all(isinstance(e.get("id"), str) and
                                                    isinstance(e["src"].get("evidence"), str) and e["src"]["evidence"]
                                                    for e in ent)):
        errs.append("provenance: rider_rules needs {id, src: {rule, evidence}} for each of %s" %
                    ", ".join(sorted(rules)))


def check_budgets(ir, errs, info, course, sky):
    import compile as C
    try:
        cname, sname = C.section_names(ir, course, sky)
        _, _, lay, pages, _ = C.build(ir, cname, sname)
    except (C.CompileError, I.IRError, Exception) as e:     # noqa: BLE001  (a layout that fails is an error)
        errs.append("budget: the layout fails: %s" % e)
        return None
    rep = C.budget(lay, pages)
    for lvl, text in C.budget_problems(rep):
        (errs if lvl == "error" else info).append("budget: " + text)
    return rep


def _lap_ok(lap):
    """LapBoost's data (IR 1.6): None, or the box's bottom, its centre's x / y and a unit side axis's x / y."""
    if lap is None:
        return True
    side = _hexes(lap.get("side"), 2) if isinstance(lap, dict) else None
    return side is not None and _hexes([lap.get("bottom")], 1) is not None and \
        _hexes(lap.get("centre"), 2) is not None and abs(math.hypot(side[0], side[1]) - 1.0) <= 1e-3


def _exits_ok(exits):
    """TubeEndBoost's exits (IR 1.6): None, or three (a unit dir, a speed >= 0 in cm/s)."""
    if exits is None:
        return True
    if not isinstance(exits, list) or len(exits) != 3:
        return False
    for x in exits:
        d = _hexes(x.get("dir"), 3) if isinstance(x, dict) else None
        sp = _hexes([x.get("speed")], 1) if isinstance(x, dict) else None
        if d is None or abs(math.sqrt(sum(c * c for c in d)) - 1.0) > 1e-3 or sp is None or sp[0] < 0:
            return False
    return True


def _box_ok(v):
    axes = v.get("axes")
    return _hexes(v.get("centre"), 3) is not None and isinstance(axes, list) and len(axes) == 3 and \
        all(_hexes(a, 3) is not None for a in axes)


FORCE_TESTS = ("sphere_box", "sphere_mesh", "bounds")     # IR 1.14 (IR.md 25)


def _force_test_ok(v, lap):
    """A force's Tricky test (IR 1.14): `test` one of FORCE_TESTS (`bounds` exactly for LapBoost), `world_box` 6
    floats with min <= max, and `tris` (9 floats each, at least one) exactly for `sphere_mesh`."""
    wb = _hexes(v.get("world_box"), 6)
    tris = v.get("tris")
    mesh = v.get("test") == "sphere_mesh"
    return v.get("test") in FORCE_TESTS and (v["test"] == "bounds") == lap and wb is not None and \
        all(wb[i] <= wb[i + 3] for i in range(3)) and (tris is not None) == mesh and \
        (not mesh or (isinstance(tris, list) and tris and all(_hexes(t, 9) is not None for t in tris)))


NODES_MAX, OPS_MAX = 48, 256     # IR 1.54: the runtime's limits (pc/tracks/machines.cpp)
NODE_KINDS = ("counter", "boost", "delta", "anim", "timer")
NODE_FIELDS = {"counter": {"count", "life"}, "boost": {"mode", "life", "alive"}, "timer": {"life"},
               "delta": {"from", "to", "step", "once"}, "anim": {"from", "to", "step", "once"}}
NODE_SIGNALS = {"counter": (1, 2, 3), "boost": (1,), "delta": (2,)}


def _check_nodes(nodes, ids, ir, e, errs):
    """IR 1.54's nodes (IR.md 61): a kind of NODE_KINDS, an instance id, its kind's fields (a count 0..32767, a life
    in frames -1..36000 (0 or below: none), a Boost's mode 0 or 1 and whether it is there at the start, an animation's
    from, to and step (from < to, 0 < step) and play-once), slot3 / slot4 ops (a Counter's slot4 alone)."""
    for n, nd in enumerate(nodes):
        k = nd.get("node") if isinstance(nd, dict) else None
        if k not in NODE_KINDS or not isinstance(nd.get("instance"), str) or \
                set(nd) - {"node", "instance", "slot3", "slot4"} != NODE_FIELDS[k] or \
                ("slot4" in nd and k != "counter"):
            errs.append("%s: node %d: a kind (%s), an instance and the kind's fields (%s)" % (
                e, n, ", ".join(NODE_KINDS), "; ".join("%s: %s" % (x, ", ".join(sorted(f)))
                                                     for x, f in NODE_FIELDS.items())))
            continue
        if k in ("counter", "boost", "timer") and (type(nd["life"]) is not int or not -1 <= nd["life"] <= 36000):
            errs.append("%s: node %d: life, frames -1..36000" % (e, n))
        if k == "counter" and (type(nd["count"]) is not int or not 0 <= nd["count"] <= 32767):
            errs.append("%s: node %d: count 0..32767" % (e, n))
        if k == "boost" and (nd["mode"] not in (0, 1) or type(nd["mode"]) is not int or
                             not isinstance(nd["alive"], bool)):
            errs.append("%s: node %d: mode 0 or 1, alive" % (e, n))
        if k in ("delta", "anim"):
            f = _hexes([nd["from"], nd["to"], nd["step"]], 3)
            if f is None or not f[0] < f[1] or not 0 < f[2] < 1000 or nd["once"] is not True:
                errs.append("%s: node %d: from < to, 0 < step (frames), once" % (e, n))


def _check_ops(ops, nodes, ids, trig, ir, e, errs, depth=0):
    """IR 1.54's ops (IR.md 61): make [node, script], signal [node, signal, arg, script] (a signal its kind takes),
    stop [node, 0 | 1], arm [a toggle's trigger instance], script [script, instance], wait [s, ops]; a script an index
    into scripts.json's scripts (or null) on a node whose instance resolves."""
    nsc = len((ir.scripts or {}).get("scripts", []))
    if not isinstance(ops, list) or len(ops) > OPS_MAX or depth > 8:
        errs.append("%s: ops: a list of at most %d" % (e, OPS_MAX))
        return
    for op in ops:
        t = op[0] if isinstance(op, list) and op else None
        node = nodes[op[1]] if t in ("make", "signal", "stop") and len(op) > 1 and type(op[1]) is int and \
            0 <= op[1] < len(nodes) and isinstance(nodes[op[1]], dict) else None
        sc = op[2] if t == "make" and len(op) == 3 else op[4] if t == "signal" and len(op) == 5 else \
            op[1] if t == "script" and len(op) == 3 else None
        sc_ok = sc is None or (type(sc) is int and 0 <= sc < nsc)
        on = op[2] if t == "script" and len(op) == 3 else node.get("instance") if node else None
        ok = {"make": node is not None and len(op) == 3,
              "signal": node is not None and len(op) == 5 and type(op[2]) is int and
              op[2] in NODE_SIGNALS.get(node.get("node"), ()) and _hexes([op[3]], 1) is not None,
              "stop": node is not None and len(op) == 3 and op[2] in (0, 1) and type(op[2]) is int,
              "arm": len(op) == 2 and op[1] in trig,
              "script": len(op) == 3 and type(op[1]) is int,
              "wait": len(op) == 3 and _hexes([op[1]], 1) is not None and 0 < _hexes([op[1]], 1)[0] <= 600 and
              isinstance(op[2], list) and bool(op[2])}.get(t)
        if not ok or not sc_ok or (sc is not None and on not in ids):
            errs.append("%s: op %r: make, signal, stop, arm, script or wait as IR.md 61 has them (a script on an "
                        "instance that resolves)" % (e, op[:3] if isinstance(op, list) else op))
        elif t == "wait":
            _check_ops(op[2], nodes, ids, trig, ir, e, errs, depth + 1)


def check_behaviours(ir, errs, info):
    """IR 1.3's behaviours chunk (IR.md 13): force boxes (a unit direction, target >= 0, rate > 0, a ZBoost's target
    height and snap), toggles (actions, instances that resolve to IR instances, trigger boxes) and the lap gate (one,
    passes >= 2, on a race world)."""
    b = ir.behaviours
    if b is None:
        return
    if not isinstance(b, dict) or not isinstance(b.get("behaviours"), list):
        errs.append("behaviours.json: no behaviours list")
        return
    ids = {e.get("id"): k for k, e in enumerate(ir.provenance.get("instances", [])) if isinstance(e, dict)}
    count = {}
    for k, v in enumerate(b["behaviours"]):
        kind = v.get("kind") if isinstance(v, dict) else None
        e = "behaviours.json %d (%s)" % (k, kind)
        count[kind] = count.get(kind, 0) + 1
        if kind == "force":
            d = _hexes(v.get("dir"), 3)
            t, r, sn = (_hexes([v.get(x)], 1) for x in ("target", "rate", "snap"))
            zt = v.get("z_target")
            if not _box_ok(v) or d is None or abs(math.sqrt(sum(x * x for x in d)) - 1.0) > 1e-3 or t is None or \
                    t[0] < 0 or r is None or r[0] <= 0 or sn is None or sn[0] < 0 or \
                    not isinstance(v.get("flat"), bool) or not _lap_ok(v.get("lap")) or \
                    not _exits_ok(v.get("exits")) or (v.get("lap") and v.get("exits")) or \
                    (zt is not None and _hexes([zt], 1) is None) or not isinstance(v.get("source"), str):
                errs.append("%s: centre, axes, a unit dir, target >= 0, rate > 0, flat, lap (bottom, centre, a unit "
                            "side) or exits (3 unit dirs, speeds >= 0) or neither, z_target, snap >= 0, source" % e)
            rd = v.get("random")
            if rd is not None and (_hexes(rd, 3) is None or abs(math.sqrt(sum(x * x for x in _hexes(rd, 3))) - 1.0) >
                                   1e-3 or v.get("lap") or v.get("exits") or v.get("z_target") is not None):
                errs.append("%s: random (IR 1.33): a second unit direction, on a force with no lap, exits or "
                            "z_target" % e)
            if "node" in v and (_schema(ir) < (1, 54) or type(v["node"]) is not int or v.get("lap") or
                                v.get("exits") or v.get("random") or v.get("z_target") is not None):
                errs.append("%s: node (IR 1.54): an index into the nodes behaviour's nodes (a Boost), on a plain force"
                            % e)
            if "test" in v and not _force_test_ok(v, bool(v.get("lap"))):
                errs.append("%s: test (sphere_box, sphere_mesh with tris, or bounds for LapBoost) and world_box (min "
                            "<= max; IR 1.14)" % e)
        elif kind == "toggle":
            acts = v.get("actions")
            anim = acts == ["anim"]         # IR 1.7: a scripted door; its world script is the trigger
            ops = "ops" in v and _schema(ir) >= (1, 54)     # IR 1.54: SSX 2000's effect nodes' ops (round OM5)
            if not isinstance(acts, list) or (not acts and (("script" not in v and not ops) or
                                                            _schema(ir) < (1, 48))) or \
                    not anim and any(a not in ("hide", "no_collision") for a in acts):
                errs.append("%s: actions (hide, no_collision; anim alone; none with a script, IR 1.48, or ops, IR "
                            "1.54)" % e)
            if "rearm" in v:            # IR 1.48: a hit starts the group again once this many s have passed
                d = _hexes([v["rearm"]], 1)
                if anim or d is None or not (0 < d[0] <= 600 or (ops and d[0] == -1.0)) or "delay" in v or \
                        _schema(ir) < (1, 48):
                    errs.append("%s: rearm (IR 1.48): seconds, 0 < rearm <= 600 (IR 1.54: -1, armed again by an "
                                "op, with ops), not on an anim or delayed toggle" % e)
            if "ops" in v and (not ops or acts or "script" in v or "delay" in v or len(v.get("triggers") or []) != 1):
                errs.append("%s: ops (IR 1.54): on a toggle of one trigger, no actions, script or delay" % e)
            if not isinstance(v.get("instances"), list) or not v["instances"] or \
                    any(i not in ids for i in v["instances"]):
                errs.append("%s: instances that resolve to IR instances (provenance ids)" % e)
            if not isinstance(v.get("triggers"), list) or bool(v["triggers"]) == anim or \
                    any(not isinstance(t, dict) or not _box_ok(t) for t in v["triggers"]):
                errs.append("%s: trigger boxes (none for anim)" % e)
            for t in v.get("triggers") or []:   # IR 1.37: the hitting rider's speed test (cm/s)
                sp = [t[k] for k in ("speed_min", "speed_max") if isinstance(t, dict) and k in t]
                if sp and (anim or _hexes(sp, len(sp)) is None or any(not 0 < x < 1e5 for x in _hexes(sp, len(sp)))
                           or _schema(ir) < (1, 37)):
                    errs.append("%s: a trigger's speed_min / speed_max (IR 1.37): cm/s, 0 < speed < 100000" % e)
            if "delay" in v:            # IR 1.35: seconds from the group's first hit to its actions
                d = _hexes([v["delay"]], 1)
                if anim or d is None or not 0 < d[0] <= 600 or _schema(ir) < (1, 35):
                    errs.append("%s: delay (IR 1.35): seconds, 0 < delay <= 600, not on an anim toggle" % e)
            if "script" in v:           # IR 1.35: the script run once when the group starts
                k = v["script"]
                if anim or type(k) is not int or not 0 <= k < len((ir.scripts or {}).get("scripts", [])) or \
                        _schema(ir) < (1, 35):
                    errs.append("%s: script (IR 1.35): an index into scripts.json's scripts, not on an anim toggle"
                                % e)
        elif kind == "cracked":
            st = _hexes([v.get("strength")], 1)
            i = ids.get(v.get("instance"))
            cov = v.get("covers")
            if st is None or st[0] <= 0 or i is None or not isinstance(v.get("source"), str) or \
                    not isinstance(cov, list) or len(cov) > 1 or any(c not in ids for c in cov):
                errs.append("%s: strength > 0, an instance and covers (at most 1) that resolve (provenance ids), "
                            "source" % e)
            elif ir.instances[i][19] < 0 or ir.collision["records"][ir.instances[i][19]].get("hits") != "behaviour":
                errs.append("%s: its instance needs a mesh record with hits 'behaviour' (IR 1.9)" % e)
        elif kind == "pickup":
            val = _hexes([v.get("value")], 1)
            axes = v.get("axes")
            if val is None or not val[0] > 0 or not isinstance(v.get("dead"), bool) or \
                    _hexes(v.get("centre"), 3) is None or not isinstance(axes, list) or len(axes) != 3 or \
                    any(_hexes(a, 3) is None for a in axes) or v.get("instance") not in ids or \
                    not isinstance(v.get("source"), str):
                errs.append("%s: value > 0, dead, centre, axes (3 x 3), an instance that resolves, source (IR 1.10)"
                            % e)
            if v.get("effect", I.PICKUP_EFFECTS[0]) not in I.PICKUP_EFFECTS:
                errs.append("%s: effect among %s (IR 1.21)" % (e, ", ".join(I.PICKUP_EFFECTS)))
            wb = _hexes(v.get("world_box"), 6) if "test" in v else None
            if "test" in v and (v["test"] != "sphere_box" or wb is None or any(wb[i] > wb[i + 3] for i in range(3))):
                errs.append("%s: test sphere_box and world_box (min <= max; IR 1.17)" % e)
            if "part" in v:     # IR 1.24: the box on an animated part (a gem's spin)
                i = ids.get(v.get("instance"))
                model = ir.instances[i][17] if i is not None and i < len(ir.instances) else -1
                nodes = ir.models[model]["nodes"] if 0 <= model < len(ir.models) else []
                pb, sb = _hexes(v.get("part_box"), 6), _hexes(v.get("spin_box"), 6)
                if "test" not in v or not isinstance(v["part"], int) or isinstance(v["part"], bool) or \
                        not 0 <= v["part"] < len(nodes) or not nodes[v["part"]].get("anim") or pb is None or \
                        sb is None or any(pb[k] > pb[k + 3] or sb[k] > sb[k + 3] for k in range(3)):
                    errs.append("%s: part (an animated node of its instance's model), part_box and spin_box "
                                "(min <= max) with a test (IR 1.24)" % e)
        elif kind == "countdown":       # IR 1.48: scripts run at the countdown's ticks left (180, 120, 60, 0)
            st = v.get("steps")
            if _schema(ir) < (1, 48) or not isinstance(st, list) or not st or any(
                    not isinstance(x, dict) or set(x) != {"left", "script"} or type(x["left"]) is not int or
                    not (-600 if _schema(ir) >= (1, 50) else 0) <= x["left"] <= 180 or type(x["script"]) is not int or
                    not 0 <= x["script"] < len((ir.scripts or {}).get("scripts", [])) for x in st) or \
                    v.get("instance") not in ids:
                errs.append("%s: steps (IR 1.48): {left: 0..180 AI ticks (IR 1.50: -600..180, below 0 the ticks after "
                            "the gate), script: an index into scripts.json}; instance: the one they run on" % e)
        elif kind == "nodes":           # IR 1.54: SSX 2000's effect nodes the simulation runs (round OM5)
            if _schema(ir) < (1, 54) or not isinstance(v.get("nodes"), list) or not v["nodes"] or \
                    len(v["nodes"]) > NODES_MAX or not isinstance(v.get("source"), str):
                errs.append("%s: nodes (IR 1.54): 1 to %d nodes, source" % (e, NODES_MAX))
            else:
                _check_nodes(v["nodes"], ids, ir, e, errs)
        elif kind == "lap_gate":
            if not isinstance(v.get("passes"), int) or isinstance(v.get("passes"), bool) or v["passes"] < 2:
                errs.append("%s: passes >= 2" % e)
            if "marker_left" in v and _hexes([v["marker_left"]], 1) is None:
                errs.append("%s: marker_left, a float (IR 1.6)" % e)
            if ir.race is None or not ir.race.get("track_paths"):
                errs.append("%s: a lap gate needs the race chunk's track paths" % e)
        else:
            errs.append("%s: unknown kind" % e)
    if count.get("nodes", 0) > 1:
        errs.append("behaviours.json: %d nodes behaviours (at most 1)" % count["nodes"])
    nodes = next((v["nodes"] for v in b["behaviours"] if isinstance(v, dict) and v.get("kind") == "nodes" and
                  isinstance(v.get("nodes"), list)), [])
    trig = {t.get("instance") for v in b["behaviours"] if isinstance(v, dict) and v.get("kind") == "toggle"
            for t in v.get("triggers") or [] if isinstance(t, dict)}
    boosted = {}
    for k, v in enumerate(b["behaviours"]):
        if not isinstance(v, dict):
            continue
        e = "behaviours.json %d (%s)" % (k, v.get("kind"))
        if v.get("kind") == "force" and type(v.get("node")) is int:
            n = v["node"]
            if not 0 <= n < len(nodes) or not isinstance(nodes[n], dict) or nodes[n].get("node") != "boost" or \
                    n in boosted:
                errs.append("%s: node %d: not a Boost of the nodes behaviour, or one another force has" % (e, n))
            boosted[n] = k
        if v.get("kind") == "toggle" and "ops" in v:
            _check_ops(v["ops"], nodes, ids, trig, ir, e, errs)
    for n, nd in enumerate(nodes):
        if isinstance(nd, dict) and nd.get("node") == "boost" and n not in boosted:
            errs.append("behaviours.json: node %d: a Boost no force has" % n)
        for sl in ("slot3", "slot4"):
            if isinstance(nd, dict) and sl in nd:
                _check_ops(nd[sl], nodes, ids, trig, ir, "behaviours.json: node %d's %s" % (n, sl), errs)
    if count.get("countdown", 0) > 1:
        errs.append("behaviours.json: %d countdowns (at most 1)" % count["countdown"])
    if count.get("lap_gate", 0) > 1:
        errs.append("behaviours.json: %d lap gates (at most 1)" % count["lap_gate"])
    info.append("behaviours: %s" % ", ".join("%d %s" % (n, k) for k, n in sorted(count.items(), key=str)))


def _script_value(v, typ, nin, nrail=0):
    """Whether @p v is a valid argument of field type @p typ ("i" int, "f" float, "id" an instance, "rail" one of the
    @p nrail IR rails: IR 1.42's SplineId) (IR.md 18.1, 49)."""
    if typ == "rail":
        return set(v) == {"rail"} and isinstance(v["rail"], int) and 0 <= v["rail"] < nrail
    if typ == "id":
        return v == "self" or v == -1 or (isinstance(v, dict) and set(v) == {"instance"} and
                                          isinstance(v["instance"], int) and 0 <= v["instance"] < nin)
    if typ == "f":
        return _hexes([v], 1) is not None
    return isinstance(v, int) and not isinstance(v, bool)


def check_sounds(ir, errs, info):
    """IR 1.11's sounds chunk (IR.md 22): the bank is an EA BNKl version 5 bank holding every patch the chunk lists,
    and every hit names an IR instance and a listed patch."""
    so = ir.sounds
    if so is None:
        return
    b = ir.sound_bank or b""
    if b[:4] != b"BNKl" or len(b) < 0x14 or b[4] != 5:
        errs.append("sounds.bin: not an EA BNKl version 5 bank")
        return
    n, hdr, spu, iop = struct.unpack_from("<HIII", b, 6)
    if hdr + spu + iop != len(b) or len(b) < 0x14 + 4 * n:
        errs.append("sounds.bin: the sizes do not add up to the bank (%d + %d + %d != %d)" % (hdr, spu, iop, len(b)))
        return
    have = {i for i in range(n) if struct.unpack_from("<I", b, 0x14 + 4 * i)[0]}
    if sorted(have) != so.get("patches"):
        errs.append("sounds.json: patches %s, the bank has %s" % (so.get("patches"), sorted(have)))
    ids = {e["id"] for e in ir.provenance.get("instances", [])}
    for h in so.get("hits", []):
        if h.get("instance") not in ids or h.get("patch") not in have:
            errs.append("sounds.json: hit %r names no instance or no patch of the bank" % (h,))
            break
    info.append("sounds: bank %s, %d patches, %d bytes, %d hit instances" % (so.get("bank"), len(have), len(b),
                                                                            len(so.get("hits", []))))
    # IR 1.12 (round R2D): the extra banks (crowd, swap) in sounds_banks.bin and the ambient emitters
    extra, roles = ir.sound_banks or b"", {}
    for k, bk in enumerate(so.get("banks", [])):
        o, sz = bk.get("offset", -1), bk.get("size", -1)
        d = extra[o:o + sz] if 0 <= o and 0 < sz and o + sz <= len(extra) else b""
        if d[:4] != b"BNKl" or len(d) < 0x14 or d[4] != 5 or sum(struct.unpack_from("<III", d, 8)) != sz:
            errs.append("sounds.json: bank %d (%s) is not a BNKl version 5 bank in sounds_banks.bin"
                        % (k, bk.get("name")))
            return
        nb = struct.unpack_from("<H", d, 6)[0]
        pts = sorted(i for i in range(nb) if struct.unpack_from("<I", d, 0x14 + 4 * i)[0])
        if pts != bk.get("patches"):
            errs.append("sounds.json: bank %s lists patches %s, has %s" % (bk.get("name"), bk.get("patches"), pts))
        roles.setdefault(bk.get("role"), []).append(set(pts))
    if len(roles.get("crowd", [])) > 1:
        errs.append("sounds.json: more than one crowd bank")
    ems = so.get("emitters", [])
    for e in ems:
        s = e.get("sound", {})
        bank = s.get("bank")
        hx3 = lambda v: isinstance(v, list) and len(v) == 3 and \
            all(isinstance(x, str) and len(x) == 8 and all(c in "0123456789abcdef" for c in x) for x in v)
        where = e.get("instance") in ids if "at" not in e else "instance" not in e and hx3(e["at"])  # IR 1.55: `at`
        ok = where and e.get("type") in (0, 1) and 0 <= e.get("class", -1) < 6 and \
            len(e.get("offset", [])) == 3 and len(e.get("radii", [])) == 3 and len(e.get("axis", [])) == 3
        if bank == "course":
            ok = ok and s.get("patch") in have
        elif bank == "crowd":
            ok = ok and roles.get("crowd") and s.get("patch") in roles["crowd"][0]
        elif bank == "swap":
            sw = roles.get("swap", [])
            ok = ok and 0 <= s.get("swap", -1) < len(sw) and s.get("patch") in sw[s["swap"]]
        else:
            ok = False
        if not ok:
            errs.append("sounds.json: emitter %r names no instance, bank or patch" % (e,))
            break
    if ems or so.get("banks"):
        info.append("sounds: %d ambient emitters, %d extra banks (%s)" % (
            len(ems), len(so.get("banks", [])), ", ".join(bk["name"] for bk in so.get("banks", []))))
    # IR 1.36 (round T7H): SSX 2000's hit chains' sounds: a trigger box, the position played at, a course patch, a gate
    hx = lambda v: isinstance(v, str) and len(v) == 8 and all(c in "0123456789abcdef" for c in v)
    for h in so.get("box_hits", []):
        ok = h.get("patch") in have and isinstance(h.get("once"), bool) and \
            isinstance(h.get("frames"), int) and 0 <= h["frames"] <= 36000 and not (h["once"] and h["frames"]) and \
            all(len(h.get(k, [])) == 3 for k in ("pos", "centre", "axes")) and \
            all(hx(v) for v in h["pos"] + h["centre"] + [x for a in h["axes"] for x in a]) and \
            all(isinstance(a, list) and len(a) == 3 for a in h["axes"])
        if not ok:
            errs.append("sounds.json: box hit %r is malformed or names no patch of the bank" % (h,))
            break
    if "vanish" in so.get("world", {}) and not hx(so["world"]["vanish"]):
        errs.append("sounds.json: world vanish is not a hex f32")
    if so.get("box_hits"):
        info.append("sounds: %d box hits (SSX 2000's hit chains)" % len(so["box_hits"]))
    # IR 1.47 (round MX2): a boost volume's hit sound: a force behaviour's instance and a patch of the bank
    forces = [bh.get("instance") for bh in (ir.behaviours or {}).get("behaviours", []) if bh.get("kind") == "force"]
    for h in so.get("force_hits", []):
        if h.get("instance") not in forces or h.get("patch") not in have:
            errs.append("sounds.json: force hit %r names no force behaviour or no patch of the bank" % (h,))
            break
    if len({h.get("instance") for h in so.get("force_hits", [])}) != len(so.get("force_hits", [])):
        errs.append("sounds.json: two force hits name one force behaviour")
    if so.get("force_hits"):
        info.append("sounds: %d force hits (boost volumes' hit sounds)" % len(so["force_hits"]))


PARTICLE_BLENDS = ("add", "alpha", "darken", "modulate", "subtract", "opaque", "none", "inverse", "brighten")
PARTICLE_MARK = 0x40000000      # a PlayAudio SoundId with this bit names a fire (IR.md 26)


def check_particles(ir, errs, info):
    """IR 1.15's particles chunk (IR.md 26): images inside particles.bin, emitters of 0xCC parameter bytes with an
    image and a blend, fires naming an emitter (a target the IR has, or a 16-float matrix), rows on instances the IR
    has, and every script carrier's fire present."""
    p = ir.particles
    if p is None:
        return
    blob = ir.particle_images or b""
    for im in p.get("images", []):
        if im.get("width", 0) < 1 or im.get("height", 0) < 1 or im.get("size") != 4 * im["width"] * im["height"] or \
                im.get("offset", -1) < 0 or im["offset"] + im["size"] > len(blob):
            errs.append("particles.json: image %r" % (im.get("name"),))
            break
    ems = p.get("emitters", [])
    for e in ems:
        if len(e.get("data", "")) != 2 * 0xCC or not 0 <= e.get("image", -1) < len(p.get("images", [])) or \
                e.get("blend") not in PARTICLE_BLENDS:
            errs.append("particles.json: emitter %r" % (e.get("source"),))
            break
    ids = {e["id"] for e in ir.provenance.get("instances", [])}
    fires = p.get("fires", [])
    for f in fires:
        if not 0 <= f.get("emitter", -1) < len(ems) or not 0 <= f.get("delay", -1) < 1 << 16 or \
                ("at" in f and len(f["at"]) != 16) or ("target" in f and f["target"] not in ids):
            errs.append("particles.json: fire %r" % (f,))
            break
    hexf = lambda h: isinstance(h, str) and len(h) == 8 and math.isfinite(struct.unpack(">f", bytes.fromhex(h))[0])
    boxes, tests = p.get("boxes", []), p.get("tests", [])
    for t in tests:         # IR 1.38: SSX 2000's record 4 (one draw per hit)
        if t.get("kind") not in ("speed", "random") or t.get("flags") not in (0, 1) or not hexf(t.get("value")):
            errs.append("particles.json: test %r" % (t,))
            break
    for b in boxes:         # IR 1.38 (IR.md 47): a trigger's box, a point inside when |d . a| <= a . a per axis
        tr = b.get("trick")     # IR 1.43 (IR.md 50): a TrickTrigger's points to gain and frames held after
        if not isinstance(b.get("owner"), str) or not isinstance(b.get("once"), bool) or \
                len(b.get("centre", [])) != 3 or not all(hexf(h) for h in b["centre"]) or \
                len(b.get("axes", [])) != 3 or not all(len(a) == 3 and all(hexf(h) for h in a) for a in b["axes"]) or \
                (tr is not None and (set(tr) != {"points", "hold"} or b["once"] or
                                     not all(isinstance(tr[k], int) and 0 <= tr[k] < 1 << 31 for k in tr))):
            errs.append("particles.json: box %r" % (b.get("owner"),))
            break
    sounds = p.get("sounds", [])
    for sd in sounds:       # IR 1.43: a box row's sound, the course bank's patch at a place after a delay
        if set(sd) != {"patch", "delay", "at"} or not isinstance(sd["patch"], int) or \
                not 0 <= sd["patch"] < 256 or not isinstance(sd["delay"], int) or not 0 <= sd["delay"] < 1 << 16 or \
                len(sd["at"]) != 3 or not all(hexf(h) for h in sd["at"]) or \
                sd["patch"] not in (ir.sounds or {}).get("patches", []):
            errs.append("particles.json: sound %r" % (sd,))
            break
    for r in p.get("instances", []):
        if r.get("event") == "world":   # IR 1.38: an undrawn object's start emitter, at its own matrix
            if set(r) != {"event", "fire"} or not isinstance(r["fire"], int) or not 0 <= r["fire"] < len(fires) or \
                    "at" not in fires[r["fire"]]:
                errs.append("particles.json: world row %r" % (r,))
                break
            continue
        if r.get("event") == "box":     # IR 1.38: a box row fires at a target or a matrix, never at the box
            f = fires[r["fire"]] if isinstance(r.get("fire"), int) and 0 <= r["fire"] < len(fires) else {}
            snd = isinstance(r.get("sound"), int) and 0 <= r["sound"] < len(sounds) and "fire" not in r  # IR 1.43
            if not isinstance(r.get("box"), int) or not 0 <= r["box"] < len(boxes) or "instance" in r or \
                    ("target" not in f and "at" not in f and not snd) or \
                    ("test" in r and not (isinstance(r["test"], int) and 0 <= r["test"] < len(tests))):
                errs.append("particles.json: box row %r" % (r,))
                break
            continue
        box = r.get("box")
        if r.get("instance") not in ids or r.get("event") not in ("start", "pickup", "hit", "boost") or \
                not 0 <= r.get("fire", -1) < len(fires) or (r["event"] == "boost") != (box is not None) or \
                (box is not None and (len(box.get("centre", [])) != 3 or len(box.get("axes", [])) != 3 or
                                      len(box.get("world_box", [])) != 6 or box.get("test") != "sphere_box")):
            errs.append("particles.json: instance row %r" % (r,))
            break
    sf = p.get("snowfall")
    if sf is not None:      # IR 1.38 (IR.md 47): SSX 2000's snowfall
        keys = ("chance", "per_cm3", "cell", "fall", "alpha")
        pairs = ("density", "fade", "size_a", "size_b")
        if not 0 <= sf.get("image", -1) < len(p.get("images", [])) or sf.get("blend") not in PARTICLE_BLENDS or \
                not all(hexf(sf.get(k)) for k in keys) or \
                not all(len(sf.get(k, [])) == 2 and all(hexf(h) for h in sf[k]) for k in pairs) or \
                not isinstance(sf.get("cells"), int) or not 1 <= sf["cells"] <= 16 or \
                not (struct.unpack(">f", bytes.fromhex(sf["cell"]))[0] > 0.0) or \
                len(sf.get("colour", [])) != 3 or not all(isinstance(c, int) and 0 <= c <= 255 for c in sf["colour"]):
            errs.append("particles.json: the snowfall")
    carriers = [c[1]["SoundId"] for s in (ir.scripts or {}).get("scripts", []) for c in s["calls"]
                if c[0] == "PlayAudio" and isinstance(c[1].get("SoundId"), int) and c[1]["SoundId"] & PARTICLE_MARK]
    if any(not 0 <= (sid & ~PARTICLE_MARK) < len(fires) for sid in carriers):
        errs.append("scripts.json: a PlayAudio fire beyond particles.json's fires")
    info.append("particles: %d emitters, %d fires (%d from scripts), %d instance rows, %d images%s%s" %
                (len(ems), len(fires), len(carriers), len(p.get("instances", [])), len(p.get("images", [])),
                 ", %d boxes" % len(boxes) if boxes else "", ", a snowfall" if sf is not None else "") +
                (", %d box sounds" % len(sounds) if sounds else ""))


def check_lens(ir, errs, info):
    """IR 1.29's lens chunk (IR.md 37): the image's RGBA8 in lens.bin, one entry per light type (0x10, 0x20, 0x40)
    with a radius and a pull, sprites on a quarter of the image, a depth limit and per-view count, lights of those
    types with finite positions and colours."""
    c = ir.lens
    if c is None:
        return
    fin = lambda h: isinstance(h, str) and len(h) == 8 and math.isfinite(struct.unpack(">f", bytes.fromhex(h))[0])
    val = lambda h: struct.unpack(">f", bytes.fromhex(h))[0]
    im = c.get("image", {})
    w, h = im.get("width", 0), im.get("height", 0)
    if w < 2 or h < 2 or len(ir.lens_image or b"") != 4 * w * h:
        errs.append("lens.json: the image (%r x %r) and lens.bin (%d bytes)" % (w, h, len(ir.lens_image or b"")))
    types = c.get("types", [])
    flags = [t.get("flag") for t in types]
    if sorted(flags) != sorted(set(flags)) or not set(flags) <= {0x10, 0x20, 0x40} or \
            not all(fin(t.get("radius")) and fin(t.get("pull")) and val(t["radius"]) > 0 for t in types):
        errs.append("lens.json: the types %r" % (flags,))
    for sp in c.get("sprites", []):
        if sp.get("quarter") not in ([0, 0], [1, 0], [0, 1], [1, 1]) or not all(fin(sp.get(k)) for k in
                                                                                 ("alpha", "base", "gain")) or \
                not isinstance(sp.get("spin"), bool):
            errs.append("lens.json: sprite %r" % (sp,))
            break
    if not 1 <= len(c.get("sprites", [])) <= 4 or not fin(c.get("max_depth")) or val(c["max_depth"]) <= 0 or \
            not 1 <= c.get("per_view", 0) <= 32 or len(c.get("sample", [])) != 2 or \
            not all(isinstance(x, int) and 1 <= x <= 64 for x in c["sample"]):
        errs.append("lens.json: the sprites' count, max_depth, per_view or sample")
    for lt in c.get("lights", []):
        if lt.get("type") not in flags or len(lt.get("pos", [])) != 3 or len(lt.get("colour", [])) != 3 or \
                not all(fin(x) for x in lt["pos"] + lt["colour"]):
            errs.append("lens.json: light %r" % (lt.get("source"),))
            break
    info.append("lens: %d lights, %d sprites, %d per view" % (len(c.get("lights", [])), len(c.get("sprites", [])),
                                                               c.get("per_view", 0)))


def check_screens(ir, errs, info):
    """IR 1.19's screens chunk (IR.md 29): flags with an 8 x 2 grid (rows, texture coordinates), a draw matrix and a
    colour on instances the IR has; movies on instances the IR has, with the video's frames in screens.bin."""
    c = ir.screens
    if c is None:
        return
    ids = {e["id"] for e in ir.provenance.get("instances", [])}
    for f in c.get("flags", []):
        if f.get("instance") not in ids or len(f.get("rows", [])) != 2 or any(len(r) != 24 for r in f["rows"]) or \
                len(f.get("uvs", [])) != 2 or any(len(r) != 16 for r in f["uvs"]) or len(f.get("matrix", [])) != 16 \
                or len(f.get("rgba", "")) != 8 or f.get("end") not in (0, 1) or f.get("life", -1) < 0:
            errs.append("screens.json: flag %r" % (f.get("source"),))
            break
    v = c.get("video")
    if c.get("movies"):
        if not v or v.get("frames", 0) < 1 or (v.get("width"), v.get("height")) != (128, 64) or \
                len(ir.screen_frames or b"") != 2 * 128 * 64 * v["frames"] or not 0 < v.get("rate", 0) <= 60:
            errs.append("screens.json: the video")
        if any(m.get("instance") not in ids for m in c["movies"]):
            errs.append("screens.json: a movie on an instance the IR does not have")
    info.append("screens: %d flags, %d movies, %d video frames" % (len(c.get("flags", [])), len(c.get("movies", [])),
                                                                    v["frames"] if v else 0))


def check_crowds(ir, errs, info):
    """IR 1.12's crowds chunk (IR.md 23): 16 image textures, the 4 x 16 frame table's images, the crowd materials,
    and instances with rows x columns = 16 that the IR has."""
    c = ir.crowds
    if c is None:
        return
    tex = c.get("textures", [])
    if len(tex) != 16 or not all(isinstance(i, int) and 0 <= i < len(ir.textures) and
                                 ir.textures[i]["role"] == "image" for i in tex):
        errs.append("crowds.json: textures must be 16 image textures")
    if len(c.get("frames", [])) != 4 or not all(len(r) == 16 and all(0 <= x < 16 for x in r) for r in c["frames"]):
        errs.append("crowds.json: frames must be 4 x 16 image indices")
    if len(c.get("pause", [])) != 7 or c.get("period", 0) < 1:
        errs.append("crowds.json: pause must have 7 entries and period be positive")
    if not all(isinstance(m, int) and 0 <= m < len(ir.materials) for m in c.get("materials", [])):
        errs.append("crowds.json: a material out of range")
    ids = {e["id"] for e in ir.provenance.get("instances", [])}
    for i in c.get("instances", []):
        if i.get("instance") not in ids or i.get("rows", 0) * i.get("cols", 0) != 16:
            errs.append("crowds.json: instance %r" % (i,))
            break
    info.append("crowds: %d instances, %d materials" % (len(c.get("instances", [])), len(c.get("materials", []))))


def check_crowdboxes(ir, errs, info):
    """IR 1.52's crowdboxes chunk (IR.md 59): each placer a 16-float matrix, a box, a row step, three levels of at
    most 4 records each (a weight, 9 frames that are IR instances with a model), one record at least; the frames'
    models have one material a part, in part order (a frame's materials are its meshes': the flips the draw picks).
    1.53's cars (IR.md 60): the owner's instances with a model, the rail, the orientation, copies and anim type."""
    c = ir.crowdboxes
    if c is None:
        return
    hexf = lambda v: isinstance(v, str) and len(v) == 8 and all(ch in "0123456789abcdef" for ch in v)
    ids = {e["id"]: k for k, e in enumerate(ir.provenance.get("instances", []))}
    bad, n = None, 0
    for p in c.get("placers", []):
        lv = p.get("levels", [])
        if len(p.get("matrix", [])) != 16 or len(p.get("min", [])) != 3 or len(p.get("max", [])) != 3 or \
                not all(hexf(v) for v in p["matrix"] + p["min"] + p["max"] + [p.get("row")]) or \
                len(lv) != 3 or not any(lv) or any(len(x) > 4 for x in lv):
            bad = p.get("placer")
            break
        for r in (r for x in lv for r in x):
            n += 1
            fr = r.get("frames", [])
            if not hexf(r.get("weight")) or len(fr) != 9 or any(f not in ids for f in fr):
                bad = p.get("placer")
                break
            for f in fr:
                mi = ir.instances[ids[f]][17] if ids[f] < len(ir.instances) else -1
                parts = [q["material"] for nd in ir.models[mi]["nodes"] for q in nd["parts"]] if mi >= 0 else None
                if parts is None or parts != list(range(len(ir.models[mi]["materials"]))):
                    bad = "%s (frame %s)" % (p.get("placer"), f)
                    break
        if bad:
            break
    if bad:
        errs.append("crowdboxes.json: placer %s" % bad)
    # IR 1.53 (IR.md 60): each car an IR instance with a model, a rail of the IR, orientation 0-3, 1-8 copies, a speed,
    # heading, lead and gain, the AnimObject's type 0-2 / from / to / rate and the TexFlip's start / fps
    for car in c.get("cars", []):
        a, fl = car.get("anim") or {}, car.get("flip") or {}
        rows = [k for k, e in enumerate(ir.provenance.get("instances", [])) if e["id"] == car.get("car")]
        if not rows or any(k >= len(ir.instances) or ir.instances[k][17] < 0 for k in rows) or \
                not isinstance(car.get("rail"), int) or not 0 <= car["rail"] < len(ir.rails) or \
                car.get("orient") not in (0, 1, 2, 3) or not 1 <= car.get("copies", 0) <= 8 or \
                not all(hexf(car.get(f)) for f in ("speed", "heading", "lead", "gain")) or \
                a.get("type") not in (0, 1, 2) or not all(hexf(a.get(f)) for f in ("from", "to", "rate")) or \
                not isinstance(fl.get("start"), int) or not hexf(fl.get("fps")):
            errs.append("crowdboxes.json: car %s" % car.get("car"))
    info.append("crowdboxes: %d placers, %d records, %d cars" % (len(c.get("placers", [])), n,
                                                                  len(c.get("cars", []))))


def check_scripts(ir, errs, info):
    """IR 1.7's scripts chunk (IR.md 18): every call names a world-script function and its fields (wscript.CFUNCS)
    with values of their types; instance references resolve; bindings name an IR instance once, with script indices
    in range; a bound instance's events: focus, collide and (IR 1.9) expire."""
    sc = ir.scripts
    if sc is None:
        return
    import wscript as W
    if not isinstance(sc, dict) or not isinstance(sc.get("scripts"), list) or not isinstance(sc.get("bindings"), list):
        errs.append("scripts.json: scripts and bindings lists")
        return
    nin, calls = len(ir.instances), 0
    for k, s in enumerate(sc["scripts"]):
        e = "scripts.json script %d" % k
        if not isinstance(s, dict) or not isinstance(s.get("calls"), list) or not s["calls"] or \
                not isinstance(s.get("source"), str):
            errs.append("%s: calls (non-empty), source" % e)
            continue
        for c in s["calls"]:
            calls += 1
            if not (isinstance(c, list) and len(c) == 2 and c[0] in W.CFUNC_INDEX and isinstance(c[1], dict)):
                errs.append("%s: a call is [function, {field: value}]: %r" % (e, c))
                continue
            fields = {name: "f" if isf else "i" for name, isf in W.FIELDS[W.CFUNC_INDEX[c[0]]].values()}
            for f, v in c[1].items():
                typ = "id" if f == "InstId" and f in fields else "rail" if f == "SplineId" and f in fields and \
                    isinstance(v, dict) else fields.get(f)
                if typ is None or not _script_value(v, typ, nin, len(ir.rails or [])):
                    errs.append("%s: %s %s=%r" % (e, c[0], f, v))
    seen = set()
    for b in sc["bindings"]:
        i = b.get("instance") if isinstance(b, dict) else None
        if not isinstance(i, int) or not 0 <= i < nin or i in seen or set(b) - {"instance"} - set(I.SCRIPT_EVENTS) or \
                not all(isinstance(b[x], int) and 0 <= b[x] < len(sc["scripts"]) for x in b if x != "instance"):
            errs.append("scripts.json binding %r: an IR instance (once), focus / collide / expire script indices"
                        % (b,))
            continue
        seen.add(i)
    names = set()
    for f in sc.get("functions", []):     # IR 1.49: global functions, each call naming its instance (unbound)
        k = f.get("script") if isinstance(f, dict) else None
        if _schema(ir) < (1, 49) or set(f) != {"name", "script"} or f["name"] not in I.SCRIPT_FUNCTIONS or \
                f["name"] in names or not isinstance(k, int) or not 0 <= k < len(sc["scripts"]) or \
                not all(isinstance(c[1].get("InstId"), dict) for c in sc["scripts"][k]["calls"]):
            errs.append("scripts.json function %r (IR 1.49): a name of %s (once), a script whose calls name their "
                        "instances" % (f, "/".join(I.SCRIPT_FUNCTIONS)))
            continue
        names.add(f["name"])
    hidden = sum(1 for t in ir.instances if t[21] & I.IF_HIDDEN)
    info.append("scripts: %d scripts, %d calls, %d bound instances, %d hidden triggers%s"
                % (len(sc["scripts"]), calls, len(seen), hidden,
                   ", functions " + " ".join(sorted(names)) if names else ""))


def validate_ir(ir, d, quiet=False, course=None, sky=None):
    """[errors] of the IR @p ir (read from directory @p d); prints the summary unless @p quiet."""
    errs, info = [], []
    check_manifest(ir.manifest, errs)
    check_textures(ir, errs)
    lo, hi = check_patches(ir, errs, info)
    check_materials(ir, errs)
    check_sky(ir, errs)
    check_markers(ir, errs, lo, hi)
    check_provenance(ir, errs)
    validate_obj.check_objects(ir, errs, info)
    check_race(ir, errs, info)
    check_race_freestyle(ir, errs, info)
    check_behaviours(ir, errs, info)
    check_scripts(ir, errs, info)
    check_sounds(ir, errs, info)
    check_crowds(ir, errs, info)
    check_crowdboxes(ir, errs, info)
    check_particles(ir, errs, info)
    check_screens(ir, errs, info)
    check_lens(ir, errs, info)
    rep = check_budgets(ir, errs, info, course, sky) if not errs else None
    if not quiet:
        for u in ir.manifest.get("unsupported", []):
            info.append("unsupported: %s: %s" % (u["source"], u["what"]))
        if rep:
            for s in rep["sections"]:
                info.append("budget: %s (%s): page %d bytes, pool %s %d of %d blocks, largest %d" % (
                    s["name"], s["kind"], s["page_bytes"], s["pool"], s["pool_blocks"], s["pool_blocks_max"],
                    s["largest"]))
            info.append("budget: texture ids %d of %d; heap %d bytes" % (rep["texture_ids"], rep["texture_ids_max"],
                                                                         rep["heap_bytes"]))
        for line in info:
            print("validate: " + line)
    return errs


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("ir", help="the IR directory")
    ap.add_argument("--course", help="the course section's name (default by the event kind)")
    ap.add_argument("--sky", help="the sky section's name (default ASKY)")
    a = ap.parse_args()
    try:
        ir = I.read(a.ir, check_canonical=True)
    except (I.IRError, OSError, KeyError, TypeError, ValueError) as e:
        print("validate: error: %s" % e)
        return 1
    errs = validate_ir(ir, Path(a.ir), course=a.course, sky=a.sky)
    for e in errs:
        print("validate: error: %s" % e)
    print("validate: %s: %s" % (a.ir, "clean" if not errs else "%d error(s)" % len(errs)))
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
