#!/usr/bin/env python3
"""Track import T1: the `bam` importer, a test tool. One retail SSX 3 course section and a sky section -> the Track IR
(notes/tracks/IR.md), for T1's kinds: patches, materials, images and light pages, the sky, the start markers.

    python3 -I tools/tracks/importers/bam/bam.py (--iso ISO | --big BAM.BIG) --out DIR
            [--course ARA1] [--sky ASKY] [--engine T1SJ] [--slug ssx3-snow-jam-terrain] [--title "Snow Jam terrain"]
            [--kind race|slopestyle|bigair|halfpipe] [--neutral]
    python3 -I tools/tracks/importers/bam/bam.py gate (--iso ISO | --big BAM.BIG) --ir DIR --world WORLD.BIG
            [--course ARA1] [--sky ASKY]

The first form writes the IR. It also writes native/ hints (IR.md 8) so that the compiler gives back the retail
blocks. `gate` is T1's round-trip gate: the compiled world's blocks of the emitted kinds (types 0, 1, 9, 10, and the
sky's 2, 3, 6) must equal the retail blocks once the ids the compiler re-targets are mapped. Those ids are the RIDs,
a patch's m_SMap (section, hull), its texture ids, and a material's texture ids. Every other byte is compared.

Reads /DATA/WORLDS/BAM.BIG of the user's own SSX 3 (NTSC-U) image, read only. The IR is game data from the user's
disc: it goes to a gitignored folder (builds/x/...) or scratch, never into git, and it is never shared.
"""
import argparse
import hashlib
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent))     # tools/tracks (-I leaves the script's folder out of sys.path)
import ir as I  # noqa: E402
import objects as O  # noqa: E402
import objmap as OM  # noqa: E402
import paths as P  # noqa: E402
import sdb as S  # noqa: E402
import shape  # noqa: E402

VERSION = 3                     # bumped when the importer's output changes (2: T2's objects, IR 1.1; 3: the race
                                # chunk, IR 1.2: paths, checkpoints, radar and camera hints; the reset patch flag)
KIND_OF = {"RA": "race", "SS": "slopestyle", "BA": "bigair", "HP": "halfpipe"}
T_MAT, T_PATCH, T_MODEL, T_INST, T_LIGHT, T_IMAGE, T_LPAGE, T_PATH = 0, 1, 2, 3, 6, 9, 10, 14
T_CAMERA, T_RADAR = 17, 21
T_SPLINE, T_COLLIDE, T_WSCRIPT = 8, 12, 16
OBJECT_TYPES = (T_MODEL, T_INST, T_SPLINE, T_COLLIDE, T_WSCRIPT)
SKY_TYPES = (T_MODEL, T_INST, T_LIGHT)


class ImportError_(Exception):
    pass


def read_bam(args):
    """(the big's bytes, sdb.World, the SYSTEM.CNF VER or "")."""
    ver = ""
    if args.iso:
        off, size = S.iso_extent(args.iso, S.SOURCE)
        with open(args.iso, "rb") as f:
            f.seek(off)
            big = f.read(size)
            coff, csize = S.iso_extent(args.iso, "/SYSTEM.CNF")
            f.seek(coff)
            for line in f.read(csize).decode("latin-1").splitlines():
                if line.replace(" ", "").upper().startswith("VER="):
                    ver = line.split("=", 1)[1].strip()
    else:
        big = Path(args.big).read_bytes()
    m = S.big_members(big)
    sdb = [v for k, v in m.items() if k.endswith(".sdb")]
    ssb = [v for k, v in m.items() if k.endswith(".ssb")]
    if len(sdb) != 1 or len(ssb) != 1:
        sys.exit("bam: the big has no single .sdb / .ssb pair")
    return big, S.World(sdb[0], ssb[0]), ver


def section_blocks(w, name):
    """{type: [(rid index, data)] in RID order} of a section's global page."""
    s = w.section_index(name)
    gh = w.sdb.sections[s]["global_hull"]
    pg = w.hull_page(gh)
    out = {}
    for b in w.blocks(pg):
        t, rid = b[0], b[1]
        if rid & 0xFF == S.SHARED:
            continue
        if rid & 0xFF != s:
            raise ImportError_("%s: a block of section %d in its page" % (name, rid & 0xFF))
        out.setdefault(t, []).append((rid >> 8, w.block_data(pg, b)))
    for t in out:
        out[t].sort(key=lambda x: x[0])
        if [i for i, _ in out[t]] != list(range(len(out[t]))):
            raise ImportError_("%s: type %d's RIDs are not dense from 0" % (name, t))
    return s, out


def shared_blocks(w, want):
    """{(type, id): data} of the shared images / light pages in @p want (first copy; every copy is identical)."""
    out = {}
    for pg in range(len(w.ssb.pages)):
        for b in w.blocks(pg):
            key = (b[0], b[1] >> 8)
            if b[1] & 0xFF == S.SHARED and key in want and key not in out:
                out[key] = w.block_data(pg, b)
    missing = sorted(set(want) - set(out))
    if missing:
        raise ImportError_("shared textures not in the stream: %s" % missing[:8])
    return out


def material_neutral(d, tex_index, src):
    tex0, tex1 = struct.unpack_from("<hh", d, 0)
    word4, word8, flags = struct.unpack_from("<III", d, 4)
    blend = "translucent" if flags & 0x40000 else "cutout" if flags & 0x20000 else "opaque"
    m = {"texture": tex_index[(T_IMAGE, tex0)] if tex0 >= 0 else -1,
         "texture2": tex_index[(T_IMAGE, tex1)] if tex1 >= 0 else -1,
         "clamp_u": bool(flags & 0x80000), "clamp_v": bool(flags & 0x100000), "blend": blend,
         "reflect": bool(flags & 0x200000)}
    nat = {"flags": flags, "word4": word4, "word8": word8, "tail": d[0x10:].hex()}
    prov = {"id": src, "src": {"id": src.rsplit(":", 1)[1], "flags": flags}}
    return m, nat, prov


def patch_neutral(d, tex_index, src):
    """(IR patch tuple, native tuple, provenance) of one tPatchRecord (0x1B0 bytes)."""
    if len(d) != 0x1B0:
        raise ImportError_("%s: a patch of %d bytes" % (src, len(d)))
    surf, sflags, flags = struct.unpack_from("<hHi", d, 8)
    vecs = struct.unpack_from("<64f", d, 0x40)
    if any(vecs[4 * i + 3] != 1.0 for i in range(16)):
        raise ImportError_("%s: a coefficient's w is not 1.0" % src)
    coef = [vecs[4 * i + j] for i in range(16) for j in range(3)]
    uv = struct.unpack_from("<8f", d, 0x20)
    lm = struct.unpack_from("<4f", d, 0x10)
    tex = struct.unpack_from("<3h", d, 0x1A0)
    shine = tex[2] >= 0
    if flags & ~0xF801FF or (flags & 0x1FF) != (0x1A9 if shine else 0x29) or \
            bool(flags & 0x600000) != shine or (flags & 0x600000) not in (0, 0x600000):
        raise ImportError_("%s: m_iFlags 0x%X is not base + lightmap (+ shine) with known bits" % (src, flags))
    if not 0 <= surf < len(I.SURFACES):
        raise ImportError_("%s: surface %d outside the IR enum" % (src, surf))
    if tex[1] < 0:
        raise ImportError_("%s: no light page" % src)
    pf = (I.PF_COLLIDE if sflags & 1 else I.PF_NO_COLLISION) | (I.PF_CLAMP_U if flags & 0x80000 else 0) | \
        (I.PF_CLAMP_V if flags & 0x100000 else 0) | (I.PF_SPARKLE if flags & 0x800000 else 0) | \
        (I.PF_RESET if sflags & 2 else 0)
    rec = tuple(coef) + tuple(uv) + tuple(lm) + (
        tex_index[(T_IMAGE, tex[0])], tex_index[(T_LPAGE, tex[1])],
        tex_index[(T_IMAGE, tex[2])] if shine else -1, surf, pf, 0)
    sph = struct.unpack_from("<4f", d, 0x140)
    box = struct.unpack_from("<6f", d, 0x158)
    corners = struct.unpack_from("<12f", d, 0x170)
    nat = (bytes(d[0:8]), sflags, 0) + sph + box + corners + (bytes(d[0x1A6:0x1B0]), 0)
    prov = {"id": src, "src": {"surface": surf, "texture": tex[0], "lightmap": tex[1], "shine": tex[2],
                               "flags": flags, "surface_flags": sflags}}
    return rec, nat, prov


def model_material_list(d):
    """(offset of the model's material block, its RIDs) (tModelRecord +0x0C: a count, then material RIDs)."""
    at = struct.unpack_from("<I", d, 0x0C)[0]
    n = struct.unpack_from("<i", d, at)[0]
    return at, list(struct.unpack_from("<%dI" % n, d, at + 4))


def sky_native(sky, sec, mat_pos):
    """The sky's model / instance / light blocks, section-relative (IR.md 8.4): every RID site holds index << 8 | 0
    (a material RID: its position in sky.materials << 8); the instance's hull word 0. Returns (blocks, blob)."""
    blocks, blob = [], bytearray()
    for t in SKY_TYPES:
        for idx, d in sky.get(t, []):
            d = bytearray(d)
            if t == T_MODEL:
                if struct.unpack_from("<I", d, 0)[0] != (idx << 8 | sec):
                    raise ImportError_("sky model %d: m_RID" % idx)
                struct.pack_into("<I", d, 0, idx << 8)
                at, rids = model_material_list(d)
                for k, r in enumerate(rids):
                    if r & 0xFF != sec:
                        raise ImportError_("sky model %d: a material of section %d" % (idx, r & 0xFF))
                    struct.pack_into("<I", d, at + 4 + 4 * k, mat_pos[r >> 8] << 8)
            elif t == T_INST:
                rid, lock, s, hull, model = struct.unpack_from("<IBBhI", d, 0x78)
                if rid != (idx << 8 | sec) or s != sec or model & 0xFF != sec:
                    raise ImportError_("sky instance %d: ids" % idx)
                struct.pack_into("<IBBhI", d, 0x78, idx << 8, lock, 0, 0, model & ~0xFF)
            blocks.append({"type": t, "index": idx, "offset": len(blob), "size": len(d)})
            blob += d
    return blocks, bytes(blob)


def build(args):
    big, w, ver = read_bam(args)
    course = args.course.upper()
    sky_name = args.sky.upper()
    cs, cb = section_blocks(w, course)
    ss, sb = section_blocks(w, sky_name)
    patches = cb.get(T_PATCH, [])
    if not patches:
        raise ImportError_("%s has no patches" % course)
    cmats, smats = cb.get(T_MAT, []), sb.get(T_MAT, [])
    # the textures: images (patch base / shine, material textures), then light pages; each by retail id
    want = set()
    for _, d in patches:
        t0, t1, t2 = struct.unpack_from("<3h", d, 0x1A0)
        want.add((T_IMAGE, t0))
        want.add((T_LPAGE, t1))
        if t2 >= 0:
            want.add((T_IMAGE, t2))
    for _, d in cmats + smats:
        for x in struct.unpack_from("<hh", d, 0):
            if x >= 0:
                want.add((T_IMAGE, x))
    order = sorted(want, key=lambda k: (k[0] != T_IMAGE, k[1]))
    tex_index = {k: i for i, k in enumerate(order)}
    data = shared_blocks(w, want)
    ir = I.IR()
    nat_tex = []
    for k in order:
        tex, nat = shape.decode(data[k], "lightmap" if k[0] == T_LPAGE else "image")
        ir.textures.append(tex)
        nat_tex.append(nat)
        ir.provenance["textures"].append({"id": "bam:shared:%s:%d" % ("image" if k[0] == T_IMAGE else "lightpage",
                                                                       k[1]),
                                          "src": {"id": k[1], "format": FORMAT_CODE[tex["format"]]}})
    nat_patch = []
    for idx, d in patches:
        rec, nat, prov = patch_neutral(d, tex_index, "bam:%s:patch:%d" % (course, idx))
        ir.patches.append(rec)
        nat_patch.append(nat)
        ir.provenance["patches"].append(prov)
    nat_mat = []
    for sec_name, mats in ((course, cmats), (sky_name, smats)):
        for idx, d in mats:
            m, nat, prov = material_neutral(d, tex_index, "bam:%s:material:%d" % (sec_name, idx))
            ir.materials.append(m)
            nat_mat.append(nat)
            ir.provenance["materials"].append(prov)
    sky_mats = list(range(len(cmats), len(cmats) + len(smats)))
    sky_tex = sorted(set(m["texture"] for m in ir.materials[len(cmats):] if m["texture"] >= 0) |
                     set(m["texture2"] for m in ir.materials[len(cmats):] if m["texture2"] >= 0))
    blocks, blob = sky_native(sb, ss, {i: i for i in range(len(smats))})
    ir.sky = {"textures": sky_tex, "materials": sky_mats, "geometry": "native" if blocks else "none"}
    # the course's path file (type 14, RID index 0; FORMAT.md 7, 16): the race chunk (IR.md 12) and the start markers:
    # type 1 = race lanes, type 2 = session points; type 2 arg 1 is where free ride puts the rider. Each start keeps
    # its AI and track path. The radar (type 21) and the camera file (type 17) go to native/race.json as they are.
    paths = dict(cb.get(T_PATH, []))
    done = (T_MAT, T_PATCH, T_PATH)
    nat_race = None
    if paths.get(0):
        pf = P.decode_paths(paths[0])
        ir.race, nat_race, start_paths = P.race_from_file(pf)
        for t, key in ((T_RADAR, "radar"), (T_CAMERA, "camera")):
            blk = dict(cb.get(t, []))
            if 0 in blk:
                nat_race[key] = blk[0].hex()
                done += (t,)
        starts = pf["starts"]
    else:
        starts, start_paths = [], []
    for (arg, uid, *pos_dir_bits), (ai, tp) in zip(starts, start_paths):
        px, py, pz, dx, dy, dz = (P.f32(x) for x in pos_dir_bits[:6])
        typ = S.START_TYPE[uid]
        kind = "lane" if typ == 1 else "freeride" if arg == 1 else "spawn"
        ir.starts.append({"kind": kind, "index": 0 if kind == "freeride" else arg, "pos": [px, py, pz],
                          "dir": [dx, dy, dz], "ai_path": ai, "track_path": tp})
        ir.provenance["starts"].append({"id": "bam:%s:path0:start:%d:%d" % (course, typ, arg),
                                        "src": {"id": "%d:%d" % (typ, arg)}})
    ir.native = {"patches": nat_patch, "textures": nat_tex, "materials": nat_mat}
    if nat_race is not None:
        ir.native["race"] = nat_race
    if args.terrain_only:
        if blocks:
            ir.native["sky"] = {"blocks": blocks, "blob": blob}
    else:
        import_objects(ir, course, cs, cb, sky_name, ss, sb, len(cmats))
        done += OBJECT_TYPES
    if args.neutral:        # the shape another game's importer gives: no SSX 3 hints, no native sky geometry
        ir.native = {}
        if ir.sky["geometry"] == "native":
            ir.sky["geometry"] = "none"
    counts = {}
    for t, lst in cb.items():
        if t not in done:
            counts[t] = len(lst)
    unsupported = [{"source": "bam:%s:type:%d" % (course, t),
                    "what": "%d %s block(s) not in schema 1" % (n, S.TYPE_NAMES[t])} for t, n in sorted(counts.items())]
    unsupported += getattr(ir, "manifest_unsupported", [])
    kind = args.kind or KIND_OF.get(course[1:3])
    if kind not in I.EVENT_KINDS:
        raise ImportError_("--kind: %s is not a race / slopestyle / big air / half pipe section" % course)
    ir.manifest = {
        "slug": args.slug, "engine": args.engine, "title": args.title,
        "origin": {"game": "ssx3", "serial": "SLUS_207.72", "ver": ver,
                   "members": [{"path": S.SOURCE, "sha256": hashlib.sha256(big).hexdigest()}]},
        "importer": {"name": "bam", "version": VERSION}, "license": "user-disc-derived",
        "event": {"kind": kind, "modes": ["freeride", "race"] if ir.race is not None and kind == "race" else
                  ["freeride"]}, "event_scripts": "none", "peak": 0,
        "unsupported": unsupported}
    return ir


def import_objects(ir, course, cs, cb, sky_name, ss, sb, n_cmats):
    """T2: the course's models, instances, collision (type 12 + type 16's collide tables) and splines, and the sky's
    models and instances (section 1), into IR 1.1 (IR.md 11), with native hints; the sky's lights stay native."""
    def dec(src, t, sec):
        return {idx << 8 | sec: d for idx, d in src.get(t, [])}
    course_objs = {t: dec(cb, t, cs) for t in OBJECT_TYPES}
    sky_objs = {t: dec(sb, t, ss) for t in OBJECT_TYPES}
    try:
        cdec = O.decode_section(course_objs)
        sdec = O.decode_section(sky_objs)
    except O.CodecError as e:
        raise ImportError_("%s / %s objects: %s" % (course, sky_name, e))
    ws = next(iter(cdec[T_WSCRIPT].values()), None)
    if ws is None:
        raise ImportError_("%s has no world-script file (type 16)" % course)
    nat = {"models": [], "instances": [], "collision": {"models": [], "records": []}, "rails": [],
           "wscript": {"head12": b"".join(ws["head"][k] for k in ("cookie", "coldfusion", "scriptcookie")).hex()}}
    prov = {"models": [], "instances": [], "collision": [], "collision_records": [], "rails": []}
    model_index = {}
    for sec_name, sec, objs, mat_base in ((course, cs, cdec, 0), (sky_name, ss, sdec, n_cmats)):
        for rid in sorted(objs[T_MODEL]):
            model_index[(sec, rid >> 8)] = len(ir.models)
            irm, verts, nm = OM.model_to_ir(objs[T_MODEL][rid], lambda r, b=mat_base: b + (r >> 8), len(ir.vertices))
            ir.models.append(irm)
            ir.vertices += verts
            nat["models"].append(nm)
            prov["models"].append({"id": "bam:%s:model:%d" % (sec_name, rid >> 8), "src": {"id": rid >> 8}})
    for rid in sorted(cdec[T_COLLIDE]):
        cm, cv, cf, nc = OM.collide_to_ir(cdec[T_COLLIDE][rid], len(ir.cvertices), len(ir.cfaces))
        ir.collision["models"].append(cm)
        ir.cvertices += cv
        ir.cfaces += cf
        nat["collision"]["models"].append(nc)
        prov["collision"].append({"id": "bam:%s:collide:%d" % (course, rid >> 8),
                                         "src": {"id": rid >> 8, "method": cdec[T_COLLIDE][rid]["method"]}})
    for k, r in enumerate(ws["records"]):
        rec, nr = OM.record_to_ir(r, lambda rid: rid >> 8)
        ir.collision["records"].append(rec)
        nat["collision"]["records"].append(nr)
        prov["collision_records"].append({"id": "bam:%s:wscript:collide:%d" % (course, k),
                                          "src": {"method": r["method"],     # per surface, as text (IR.md 7)
                                                  "flags": ",".join("%d" % (x[2] & 0xFFFF) for x in r["surfaces"]),
                                                  "surface": ",".join("%d" % OM.s16(x[2] >> 16)
                                                                      for x in r["surfaces"])}})
    if len(ws["handles"]) != len(cdec[T_INST]):
        raise ImportError_("%s: %d collide handles for %d instances" % (course, len(ws["handles"]), len(cdec[T_INST])))
    for sec_name, sec, objs, section in ((course, cs, cdec, 0), (sky_name, ss, sdec, 1)):
        for k, rid in enumerate(sorted(objs[T_INST])):
            i = objs[T_INST][rid]
            mrid = i["head"][OM.H_MODEL]
            coll = ws["handles"][k] if section == 0 else -1
            t, rgba, ni = OM.instance_to_ir(i, model_index[(sec, mrid >> 8)], coll, section, len(ir.colors) // 4)
            ir.instances.append(t)
            ir.colors += rgba
            nat["instances"].append(ni)
            prov["instances"].append({"id": "bam:%s:instance:%d" % (sec_name, rid >> 8),
                                      "src": {"id": rid >> 8, "model": mrid >> 8, "render_flags": i["head"][36] >> 16}})
    if len(ws["splines"]) != len(cdec[T_SPLINE]):
        raise ImportError_("%s: %d spline records for %d splines" % (course, len(ws["splines"]), len(cdec[T_SPLINE])))
    for k, rid in enumerate(sorted(cdec[T_SPLINE])):
        rail, nr = OM.rail_to_ir(cdec[T_SPLINE][rid], ws["splines"][k])
        ir.rails.append(rail)
        nat["rails"].append(nr)
        prov["rails"].append({"id": "bam:%s:spline:%d" % (course, rid >> 8),
                              "src": {"flags": ws["splines"][k][0], "surface": ws["splines"][k][1]}})
    ir.provenance.update(prov)
    ir.native.update(nat)
    # the sky: its models and instances are neutral now; its lights (type 6) stay native (IR.md 8.4)
    lights = [(idx, d) for idx, d in sb.get(T_LIGHT, [])]
    if lights:
        blob, blocks = bytearray(), []
        for idx, d in lights:
            blocks.append({"type": T_LIGHT, "index": idx, "offset": len(blob), "size": len(d)})
            blob += d
        ir.native["sky"] = {"blocks": blocks, "blob": bytes(blob)}
    ir.sky["geometry"] = "instances" if sdec[T_INST] else "none"
    if ws["scripts"] or any(ws["head"][k] for k in ("n_global", "n_inst", "n_mission", "n_process", "n_task",
                                                      "n_headers")):
        ir.manifest_unsupported = [{"source": "bam:%s:type:16" % course,
                                    "what": "the world scripts (%d bytes, %d instance rows, %d missions): "
                                            "event_scripts none (T3)" % (len(ws["scripts"]), ws["head"]["n_inst"],
                                                                         ws["head"]["n_mission"])}]


FORMAT_CODE = {"indexed4": shape.T_PAL4, "indexed8": shape.T_PAL8, "rgba32": shape.T_RGB32}


# ---- the gate -----------------------------------------------------------------------------------------------------

def gate(args):
    """Compares the compiled world's blocks with the retail ones (module doc). Returns the number of differences."""
    sys.path.insert(0, str(HERE.parent.parent))
    _, w, _ = read_bam(args)
    ir = I.read(args.ir)
    cw = S.World(*world_members(Path(args.world)))
    course, sky_name = args.course.upper(), args.sky.upper()
    cs, cb = section_blocks(w, course)
    ss, sb = section_blocks(w, sky_name)
    ncs = cw.section_index(course)
    nss = cw.section_index(sky_name)
    nb = {}
    shared = {}
    for name, s in ((course, ncs), (sky_name, nss)):
        pg = cw.hull_page(cw.sdb.sections[s]["global_hull"])
        for b in cw.blocks(pg):
            if b[1] & 0xFF == S.SHARED:
                shared[(b[0], b[1] >> 8)] = cw.block_data(pg, b)
            else:
                nb.setdefault((s, b[0]), []).append((b[1] >> 8, cw.block_data(pg, b)))
    # retail id -> compiled id, from the provenance (the compiler numbers images and light pages in IR order)
    img, lpg = {}, {}
    for i, p in enumerate(ir.provenance["textures"]):
        role = ir.textures[i]["role"]
        (img if role == "image" else lpg)[p["src"]["id"]] = len(img) if role == "image" else len(lpg)
    nimg = len(img)
    bad, checked = [], {}

    def same(what, a, b):
        checked[what] = checked.get(what, 0) + 1
        if a != b:
            bad.append(what)

    # shared textures: the compiled image id k holds retail image k's block, byte for byte
    for rid, k in sorted(img.items()):
        same("image", w_shared(w, T_IMAGE, rid), shared.get((T_IMAGE, k)))
    for rid, k in sorted(lpg.items()):
        same("lightpage", w_shared(w, T_LPAGE, rid), shared.get((T_LPAGE, k)))
    # patches: RID, m_SMap and the texture ids re-targeted
    hull = cw.sdb.sections[ncs]["global_hull"]
    comp = dict(nb.get((ncs, T_PATCH), []))
    for idx, d in cb.get(T_PATCH, []):
        e = bytearray(d)
        struct.pack_into("<I", e, 0x150, idx << 8 | ncs)
        struct.pack_into("<BBh", e, 0x154, 0, ncs, hull)
        t0, t1, t2 = struct.unpack_from("<3h", d, 0x1A0)
        struct.pack_into("<3h", e, 0x1A0, img[t0], lpg[t1], img[t2] if t2 >= 0 else t2)
        same("patch", bytes(e), comp.get(idx))
    # materials (course, then sky): the texture ids re-targeted
    for s, ns, src in ((cs, ncs, cb), (ss, nss, sb)):
        comp = dict(nb.get((ns, T_MAT), []))
        for idx, d in src.get(T_MAT, []):
            e = bytearray(d)
            t0, t1 = struct.unpack_from("<hh", d, 0)
            struct.pack_into("<hh", e, 0, img[t0] if t0 >= 0 else t0, img[t1] if t1 >= 0 else t1)
            same("material", bytes(e), comp.get(idx))
    if ir.has_objects():
        objects_gate(same, (cb, cs, ncs, cw.sdb.sections[ncs]["global_hull"]),
                     (sb, ss, nss, cw.sdb.sections[nss]["global_hull"]), nb)
    else:
        # the sky's model, instance, lights: the section byte (and the instance's hull) re-targeted
        shull = cw.sdb.sections[nss]["global_hull"]
        for t in SKY_TYPES:
            comp = dict(nb.get((nss, t), []))
            for idx, d in sb.get(t, []):
                e = bytearray(d)
                if t == T_MODEL:
                    struct.pack_into("<I", e, 0, idx << 8 | nss)
                    at, rids = model_material_list(d)
                    for k, r in enumerate(rids):
                        struct.pack_into("<I", e, at + 4 + 4 * k, (r & ~0xFF) | nss)
                elif t == T_INST:
                    rid, lock, _, _, model = struct.unpack_from("<IBBhI", d, 0x78)
                    struct.pack_into("<IBBhI", e, 0x78, idx << 8 | nss, lock, nss, shull, (model & ~0xFF) | nss)
                same("sky type %d" % t, bytes(e), comp.get(idx))

    # the race blocks (IR 1.2): the path file (RID index 0), the radar and the camera file, byte for byte; an IR
    # without the race chunk compares the start points only (positions and directions)
    if ir.race is not None:
        for t, what in ((T_PATH, "path file"), (T_RADAR, "radar"), (T_CAMERA, "camera file")):
            want = dict(cb.get(t, [])).get(0)
            if want is not None:
                same(what, want, dict(nb.get((ncs, t), [])).get(0))
    else:
        rs = (S.t14_decode(dict(cb.get(T_PATH, [])).get(0, b"")) or {"starts": []})["starts"]
        ns_ = (S.t14_decode(dict(nb.get((ncs, T_PATH), [])).get(0, b"")) or {"starts": []})["starts"]
        same("start points", [r[:8] for r in rs], [r[:8] for r in ns_])
    for what, n in sorted(checked.items()):
        print("gate: %-14s %5d compared, %d differ" % (what, n, bad.count(what)))
    kinds = (T_MAT, T_PATCH) + SKY_TYPES + ((T_SPLINE, T_COLLIDE) if ir.has_objects() else ())
    extra = {k: len(v) for k, v in nb.items() if k[1] in kinds}
    print("gate: compiled blocks of the emitted kinds: %s; shared %d (images %d, light pages %d)" % (
        ", ".join("s%d t%d: %d" % (s, t, n) for (s, t), n in sorted(extra.items())), len(shared), nimg, len(lpg)))
    total = sum(len(v) for k, v in nb.items() if k[1] in kinds) + len(shared)
    want_total = sum(checked.get(k, 0) for k in checked if k not in ("start points", "wscript tables", "path file",
                                                                      "radar", "camera file"))
    if total != want_total:
        print("gate: %d compiled blocks of these kinds, %d retail ones" % (total, want_total))
        bad.append("count")
    print("gate: %s" % ("PASS: every emitted block equals retail's (ids re-targeted)" if not bad
                        else "FAIL: %d difference(s)" % len(bad)))
    return len(bad)


def objects_gate(same, course, sky, nb):
    """T2's part of the gate: the course's models, instances, splines, collide models and type-16 collide tables /
    spline data, and the sky's models, instances and lights, equal retail's once the ids are re-targeted (RIDs'
    section bytes, an instance's section and hull; type 16's script ids are -1 with event_scripts none)."""
    def objs(src, sec):
        return {t: {idx << 8 | sec: d for idx, d in src.get(t, [])} for t in OBJECT_TYPES}

    def comp(sec):
        return {t: {idx << 8 | sec: d for idx, d in nb.get((sec, t), [])} for t in OBJECT_TYPES}
    for (src, s, ns, hull), with_tables in ((course, True), (sky, False)):
        r = O.decode_section(objs(src, s))
        craw = comp(ns)
        for rid, m in r[T_MODEL].items():
            m = dict(m, rid=(rid & ~0xFF) | ns, materials=[(x & ~0xFF) | ns for x in m["materials"]])
            same("model", O.encode_model(m), craw[T_MODEL].get((rid & ~0xFF) | ns))
        for rid, i in r[T_INST].items():
            h = list(i["head"])
            m = r[T_MODEL][h[OM.H_MODEL]]
            h[OM.H_RID] = (rid & ~0xFF) | ns
            h[OM.H_SMAP] = (hull & 0xFFFF) << 16 | ns << 8 | (h[OM.H_SMAP] & 0xFF)
            h[OM.H_MODEL] = (h[OM.H_MODEL] & ~0xFF) | ns
            same("instance", O.encode_instance({"head": h, "colors": i["colors"]}, m),
                 craw[T_INST].get((rid & ~0xFF) | ns))
        if not with_tables:
            comp_l = dict(nb.get((ns, T_LIGHT), []))
            for idx, d in src.get(T_LIGHT, []):
                same("sky light", d, comp_l.get(idx))
            continue
        base = 0
        for rid in sorted(r[T_SPLINE]):
            sp = dict(r[T_SPLINE][rid], rid=(rid & ~0xFF) | ns)
            same("spline", O.encode_spline(sp, rid >> 8, base), craw[T_SPLINE].get((rid & ~0xFF) | ns))
            base += len(sp["segments"])
        for rid, c in r[T_COLLIDE].items():
            same("collide", O.encode_collide(c), craw[T_COLLIDE].get((rid & ~0xFF) | ns))
        ws = next(iter(r[T_WSCRIPT].values()))
        cws = O.decode_wscript(next(iter(craw[T_WSCRIPT].values())))
        recs = [dict(x, script=OM.NONE, model=(x["model"] & ~0xFF) | ns if x["method"] in (1, 3) else x["model"])
                for x in ws["records"]]
        same("wscript tables", (recs, ws["handles"], ws["splines"]), (cws["records"], cws["handles"], cws["splines"]))


_SHARED_CACHE = {}


def w_shared(w, t, idx):
    if not _SHARED_CACHE:
        for pg in range(len(w.ssb.pages)):
            for b in w.blocks(pg):
                if b[1] & 0xFF == S.SHARED and (b[0], b[1] >> 8) not in _SHARED_CACHE:
                    _SHARED_CACHE[(b[0], b[1] >> 8)] = w.block_data(pg, b)
    return _SHARED_CACHE.get((t, idx))


def world_members(big_path):
    m = S.big_members(big_path.read_bytes())
    sdb = [v for k, v in m.items() if k.endswith(".sdb")]
    ssb = [v for k, v in m.items() if k.endswith(".ssb")]
    return sdb[0], ssb[0]


def main():
    argv = sys.argv[1:]
    is_gate = bool(argv) and argv[0] == "gate"
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--iso", help="the user's SSX 3 (USA) image (read only)")
    ap.add_argument("--big", help="a BAM.BIG copy")
    ap.add_argument("--course", default="ARA1", help="the course section (default ARA1)")
    ap.add_argument("--sky", default="ASKY", help="the sky section (default ASKY)")
    if is_gate:
        ap.add_argument("--ir", required=True, help="the IR the world was compiled from")
        ap.add_argument("--world", required=True, help="the compiled <NAME>.BIG")
        argv = argv[1:]
    else:
        ap.add_argument("--out", required=True, help="the IR directory to write (gitignored or scratch)")
        ap.add_argument("--engine", default="T1SJ", help="the engine name (1-15 of [A-Za-z0-9_])")
        ap.add_argument("--slug", default="ssx3-snow-jam-terrain")
        ap.add_argument("--title", default="Snow Jam terrain")
        ap.add_argument("--kind", choices=I.EVENT_KINDS, help="the event kind (default: from the section's name)")
        ap.add_argument("--neutral", action="store_true",
                        help="write no native/ hints (the compiler derives every SSX 3 field)")
        ap.add_argument("--terrain-only", action="store_true",
                        help="T1's kinds only (IR 1.0, the sky as native blocks): no objects")
    a = ap.parse_args(argv)
    if bool(a.iso) == bool(a.big):
        ap.error("need one of --iso, --big")
    try:
        if is_gate:
            return 1 if gate(a) else 0
        ir = build(a)
        h = I.write(ir, a.out)
    except (ImportError_, shape.ShapeError, I.IRError) as e:
        print("bam: %s" % e, file=sys.stderr)
        return 1
    print("bam: %s: %d patches, %d textures (%d light pages), %d materials, %d starts, sky %s; IR hash %s" % (
        a.out, len(ir.patches), len(ir.textures), sum(t["role"] == "lightmap" for t in ir.textures),
        len(ir.materials), len(ir.starts), ir.sky["geometry"], h))
    if ir.has_objects():
        print("bam: %d models (%d vertices), %d instances, %d collision models, %d records, %d rails" % (
            len(ir.models), len(ir.vertices), len(ir.instances), len(ir.collision["models"]),
            len(ir.collision["records"]), len(ir.rails)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
