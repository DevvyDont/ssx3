"""Track import T2 (round T2A): the validator's checks for IR 1.1's object kinds (notes/tracks/IR.md 11.7): models,
vertices, instances, colours, collision, rails (E1), the sky's 1.1 geometry, and their provenance."""
import math

import ir as I
import objmap as OM

MAX_COORD = float(1 << 24)      # cm (IR.md 9)
MAX_SCALE = 100.0
E1_U0, E1_UL, E1_LOOSE = 0.05, 0.3, 0.01
LEN_TOL, GAP_TOL = 0.02, 1.0    # the arc length within 2 % + 1 cm; consecutive segments within 1 cm


def fl(x, what, errs):
    """A JSON float -> its value, or None (with an error) when it is not a finite float32."""
    try:
        return I.hexf(x)
    except (I.IRError, TypeError, ValueError):
        errs.append("%s: not a finite float32 (%r)" % (what, x))
        return None


def fls(v, n, what, errs):
    if not isinstance(v, list) or len(v) != n:
        errs.append("%s: expected %d floats" % (what, n))
        return None
    out = [fl(x, what, errs) for x in v]
    return None if None in out else out


def check_models(ir, errs):
    """Models and vertices. Returns [vertex count per model]."""
    nv = len(ir.vertices)
    for k, v in enumerate(ir.vertices):
        if not all(math.isfinite(x) for x in v):
            errs.append("vertex %d: not finite" % k)
            return []
        if max(abs(v[3]), abs(v[4])) > 8.0:
            errs.append("vertex %d: |uv| > 8 (IR.md 11.1)" % k)
            return []
        n2 = v[5] * v[5] + v[6] * v[6] + v[7] * v[7]
        if n2 and abs(n2 - 1.0) > 0.02:
            errs.append("vertex %d: the normal is not unit length" % k)
            return []
    used = []
    counts = []
    for mi, m in enumerate(ir.models):
        e = "model %d" % mi
        mats = m.get("materials")
        if not isinstance(mats, list) or len(mats) > 255 or \
                not all(isinstance(x, int) and 0 <= x < len(ir.materials) for x in mats):
            errs.append("%s: materials must be 0-255 material indices" % e)
            mats = []
        if fl(m.get("anim_time"), e + " anim_time", errs) is not None and I.hexf(m["anim_time"]) < 0:
            errs.append("%s: anim_time < 0" % e)
        nodes = m.get("nodes")
        if not isinstance(nodes, list) or not nodes:
            errs.append("%s: no nodes" % e)
            counts.append(0)
            continue
        total = 0
        for ni, node in enumerate(nodes):
            en = "%s node %d" % (e, ni)
            if not isinstance(node.get("parent"), int) or not -1 <= node["parent"] < ni:
                errs.append("%s: parent must be -1 or an earlier node" % en)
            if node.get("matrix") is not None:
                fls(node["matrix"], 16, en + " matrix", errs)
            a = node.get("anim")
            if a is not None:
                fls(a.get("translation"), 3, en + " anim translation", errs)
                fls(a.get("rotation"), 3, en + " anim rotation", errs)
                ch = a.get("channels")
                if not isinstance(ch, list) or len(ch) > 32:
                    errs.append("%s: anim channels" % en)
                else:
                    for c in ch:
                        for sg in c or []:
                            fls(sg.get("coef"), 4, en + " anim coef", errs)
                            s0, s1 = fl(sg.get("start"), en, errs), fl(sg.get("end"), en, errs)
                            if s0 is not None and s1 is not None and s1 < s0:
                                errs.append("%s: an anim segment ends before it starts" % en)
            for pi, p in enumerate(node.get("parts", [])):
                ep = "%s part %d" % (en, pi)
                st = p.get("strips")
                if not isinstance(p.get("material"), int) or not 0 <= p["material"] < len(mats):
                    errs.append("%s: material is not an index into the model's materials" % ep)
                if not isinstance(st, list) or not st or not all(isinstance(x, int) and x >= 3 for x in st):
                    errs.append("%s: strips must be lengths >= 3" % ep)
                    continue
                f, n = p.get("first"), sum(st)
                if not isinstance(f, int) or f < 0 or f + n > nv:
                    errs.append("%s: vertices %r + %d outside vertices.bin (%d)" % (ep, f, n, nv))
                    continue
                used.append((f, f + n, ep))
                total += n
        counts.append(total)
    used.sort()
    for (a0, a1, ea), (b0, b1, eb) in zip(used, used[1:]):
        if b0 < a1:
            errs.append("%s and %s share vertices" % (ea, eb))
            break
    if sum(b - a for a, b, _ in used) != nv:
        errs.append("vertices.bin: %d vertices, %d used by parts (each exactly once)" % (
            nv, sum(b - a for a, b, _ in used)))
    return counts


def model_parts(cm):
    return len(cm.get("meshes") or cm.get("bodies") or cm.get("trees") or [])


def check_collision(ir, errs):
    nv, nf = len(ir.cvertices), len(ir.cfaces)
    for k, v in enumerate(ir.cvertices):
        if not all(math.isfinite(x) and abs(x) < MAX_COORD for x in v):
            errs.append("collision vertex %d: not finite / outside the world" % k)
            break
    for ci, cm in enumerate(ir.collision.get("models", [])):
        e = "collision model %d" % ci
        kind = cm.get("kind")
        if kind == "mesh":
            for mi, me in enumerate(cm.get("meshes", [])):
                f, n, ff, m = me.get("first"), me.get("count"), me.get("faces"), me.get("nfaces")
                if not all(isinstance(x, int) and x >= 0 for x in (f, n, ff, m)) or f + n > nv or ff + m > nf:
                    errs.append("%s mesh %d: ranges" % (e, mi))
                    continue
                if n > 256 or m > 65535:
                    errs.append("%s mesh %d: %d vertices / %d faces (SSX 3: <= 256 / 65,535)" % (e, mi, n, m))
                if any(i >= n for fc in ir.cfaces[ff:ff + m] for i in fc):
                    errs.append("%s mesh %d: a face index past its %d vertices" % (e, mi, n))
            if not cm.get("meshes"):
                errs.append("%s: no meshes" % e)
        elif kind == "spheres":
            for bi, b in enumerate(cm.get("bodies", [])):
                sp = b.get("spheres")
                if not isinstance(sp, list) or not 1 <= len(sp) <= 256:
                    errs.append("%s body %d: 1-256 spheres" % (e, bi))
                    continue
                for s in sp:
                    v = fls(s, 4, "%s body %d sphere" % (e, bi), errs)
                    if v and not v[3] > 0:
                        errs.append("%s body %d: a radius <= 0" % (e, bi))
            if not cm.get("bodies"):
                errs.append("%s: no bodies" % e)
        elif kind == "octree":
            for ti, t in enumerate(cm.get("trees", [])):
                et = "%s tree %d" % (e, ti)
                d = t.get("depth")
                lv = t.get("levels")
                if not isinstance(d, int) or not 0 <= d <= 7 or not isinstance(lv, list) or len(lv) != d + 1:
                    errs.append("%s: depth / levels" % et)
                    continue
                if t.get("compressed") not in (0, 1):     # 0: the bits are read in place (bxSphereTree::Load)
                    errs.append("%s: compressed must be 0 or 1" % et)
                for key, n in (("center", 3), ("mass_center", 3), ("inertia", 9), ("inv_inertia", 9)):
                    fls(t.get(key), n, "%s %s" % (et, key), errs)
                radii = [fl(x[0], et, errs) for x in lv]
                if None in radii or not radii[0] > 0 or any(radii[i + 1] >= radii[i] for i in range(d)):
                    errs.append("%s: radii must be > 0 and decreasing" % et)
                if lv[0][1:] != ["00000000", 1]:
                    errs.append("%s: level 0 must be [r, 0, 1]" % et)
                try:
                    nb = len(bytes.fromhex(t.get("bits", "")))
                except ValueError:
                    nb = -1
                if nb != t.get("head", -1) + t.get("size", -1):
                    errs.append("%s: bits are not head + size bytes" % et)
            if not cm.get("trees"):
                errs.append("%s: no trees" % e)
        else:
            errs.append("%s: kind %r" % (e, kind))
    models = ir.collision.get("models", [])
    extra = 0
    for ri, r in enumerate(ir.collision.get("records", [])):
        e = "collision record %d" % ri
        meth, mi = r.get("method"), r.get("model")
        if meth not in I.COLLIDE_METHODS:
            errs.append("%s: method %r" % (e, meth))
            continue
        if meth in ("mesh", "spheres"):
            if not isinstance(mi, int) or not 0 <= mi < len(models):
                errs.append("%s: model does not resolve" % e)
                continue
            want = ("mesh",) if meth == "mesh" else ("spheres", "octree")
            if models[mi].get("kind") not in want:
                errs.append("%s: method %s on a %s model" % (e, meth, models[mi].get("kind")))
            n = model_parts(models[mi])
        else:
            if mi != -1:
                errs.append("%s: method %s takes model -1" % (e, meth))
            n = 1
        if "trigger" in r and (r["trigger"] is not True or meth != "box"):
            errs.append("%s: trigger (IR 1.7) is true on a box record only" % e)
        if "hits" in r and (r["hits"] not in I.RECORD_HITS or meth != "mesh"):
            errs.append("%s: hits (IR 1.9) is %s on a mesh record only" % (e, " / ".join(I.RECORD_HITS)))
        if "report" in r and (r["report"] is not True or meth not in ("mesh", "box", "spheres") or "hits" in r
                              or "trigger" in r):
            errs.append("%s: report (IR 1.30) is true on a mesh, box or spheres record without hits / trigger" % e)
        parts = r.get("parts")
        if isinstance(parts, list) and len(parts) > n:
            extra += 1              # retail keeps leftover surfaces (FORMAT.md 15.2); the game reads the first n
            n = len(parts)
        if not isinstance(parts, list) or len(parts) != n:
            errs.append("%s: %s parts for %d" % (e, len(parts) if isinstance(parts, list) else "no", n))
            continue
        for p in parts:
            s = p.get("surface")
            if not isinstance(s, int) or not -1 <= s < len(I.SURFACES):
                errs.append("%s: surface %r" % (e, s))
            fl(p.get("bounce"), e + " bounce", errs)
            fl(p.get("grip"), e + " grip", errs)
            if not isinstance(p.get("wall"), bool):
                errs.append("%s: wall must be a bool" % e)
    return extra


def check_winding(ir, info):
    """IR.md 11.3's winding rule on the closed collision meshes (every edge, by vertex position, in exactly two faces):
    the outward normal is (c - a) x (b - a), so a mesh's signed volume, the sum of a . (c x b) / 6 over its faces, is
    positive. A negative one is inside out (round T2C: Tricky's faces copied unwound; the rider passed into a rock and
    stayed there). Open meshes have no inside and are only counted. A warning, not an error: a mesh may be meant so."""
    prov = ir.provenance.get("collision") or []
    closed, bad, opened = 0, [], 0
    for ci, cm in enumerate(ir.collision.get("models", [])):
        if cm.get("kind") != "mesh":
            continue
        for mi, me in enumerate(cm.get("meshes", [])):
            pos = [tuple(ir.cvertices[me["first"] + i]) for i in range(me["count"])]
            ids = {}
            at = [ids.setdefault(p, len(ids)) for p in pos]
            faces = [tuple(at[i] for i in f) for f in ir.cfaces[me["faces"]:me["faces"] + me["nfaces"]]]
            faces = [f for f in faces if len(set(f)) == 3]
            edges = {}
            for a, b, c in faces:
                for x, y in ((a, b), (b, c), (c, a)):
                    key = (min(x, y), max(x, y))
                    edges[key] = edges.get(key, 0) + 1
            if not faces or any(n != 2 for n in edges.values()):
                opened += 1
                continue
            closed += 1
            p = [None] * len(ids)
            for v, i in zip(pos, at):
                p[i] = v
            vol = 0.0
            for a, b, c in faces:
                (ax, ay, az), (bx, by, bz), (cx, cy, cz) = p[a], p[b], p[c]
                vol += ax * (cy * bz - cz * by) + ay * (cz * bx - cx * bz) + az * (cx * by - cy * bx)
            if vol < 0:
                bad.append("model %d mesh %d (%s)" % (ci, mi, prov[ci]["id"] if ci < len(prov) else "?"))
    if closed or opened:
        info.append("collision winding: %d closed meshes, %d inside out; %d open meshes not checked" % (
            closed, len(bad), opened))
    for b in bad[:10]:
        info.append("warning: collision mesh inside out (negative volume: faces wound against IR.md 11.3): " + b)
    if len(bad) > 10:
        info.append("warning: ... and %d more inside-out collision meshes" % (len(bad) - 10))


def check_instances(ir, errs, info, counts):
    nrec = len(ir.collision.get("records", []))
    ncol = len(ir.colors) // 4
    masked = 0
    for k, t in enumerate(ir.instances):
        e = "instance %d" % k
        mat, scale, model, col, coll, sec, flags, modes, p0, p1 = t[0:16], t[16], t[17], t[18], t[19], t[20], t[21], \
            t[22], t[23], t[24]
        if not all(math.isfinite(x) for x in mat + (scale,)):
            errs.append("%s: not finite" % e)
            continue
        if not 0 < scale <= MAX_SCALE:
            errs.append("%s: scale %g outside (0, %g]" % (e, scale, MAX_SCALE))
        for r in range(3):
            n = math.sqrt(sum(mat[4 * r + c] ** 2 for c in range(3)))
            if abs(n - 1.0) > 1e-3:
                errs.append("%s: rotation row %d is not unit length (%g); the scale is separate" % (e, r, n))
                break
        if any(abs(mat[12 + c]) >= MAX_COORD for c in range(3)):
            errs.append("%s: outside the world bounds" % e)
        if model == -1:
            if coll < 0:
                errs.append("%s: a collision-only instance (model -1) needs a collision record" % e)
        elif not 0 <= model < len(ir.models):
            errs.append("%s: model does not resolve" % e)
            continue
        if col != -1 and (model < 0 or col < 0 or col + counts[model] > ncol):
            errs.append("%s: colours %d + %d outside colors.bin (%d)" % (e, col, counts[model] if model >= 0 else 0,
                                                                         ncol))
        if col == -1 and model >= 0:
            nodes = ir.models[model]["nodes"]
            vs = [ir.vertices[p["first"] + j] for n in nodes for p in n["parts"] for j in range(sum(p["strips"]))]
            if vs and not any(v[5] or v[6] or v[7] for v in vs):
                errs.append("%s: lit by normals (colors -1) but its model has none" % e)
        if not -1 <= coll < nrec:
            errs.append("%s: collision record does not resolve" % e)
        if sec not in (0, 1) or flags & ~(I.IF_DEFORM | I.IF_HIDDEN) or not 1 <= modes <= 7 or p0 or p1:
            errs.append("%s: section / flags / modes / padding" % e)
        if flags & I.IF_HIDDEN and (model < 0 or not -1 <= coll < nrec or coll >= 0 and
                                    ir.collision["records"][coll]["method"] not in ("box", "mesh", "none")):
            errs.append("%s: a hidden instance (IR 1.7, 1.9) needs a model and a trigger, hit mesh or no record" % e)
        if sec == 1 and ir.sky.get("geometry") != "instances":
            errs.append("%s: a sky instance (section 1) needs sky geometry 'instances'" % e)
        if sec == 1 and coll >= 0:
            errs.append("%s: a sky instance has no collision" % e)
        masked += modes != I.MODES_ALL
    if masked:
        info.append("mode-masked instances: %d (a world leaves out those outside its modes: compile.py --modes)"
                    % masked)


def seg_eval(c, u):
    return [((c[j] * u + c[3 + j]) * u + c[6 + j]) * u + c[9 + j] for j in range(3)]


def check_rails(ir, errs, info):
    loose = inactive = 0
    for ri, r in enumerate(ir.rails):
        e = "rail %d" % ri
        if not all(isinstance(r.get(k), bool) for k in ("grind", "handplant", "active")):
            errs.append("%s: grind / handplant / active must be bools" % e)
        s = r.get("surface")
        if not isinstance(s, int) or not -1 <= s < len(I.SURFACES):
            errs.append("%s: surface %r" % (e, s))
        if not isinstance(r.get("modes", 7), int) or not 1 <= r.get("modes", 7) <= 7:
            errs.append("%s: modes" % e)
        inactive += not r.get("active", True)
        segs = r.get("segments")
        if not isinstance(segs, list) or not segs:
            errs.append("%s: no segments" % e)
            continue
        prev = None
        for si, g in enumerate(segs):
            es = "%s segment %d" % (e, si)
            c = fls(g.get("coef"), 12, es + " coef", errs)
            L = fl(g.get("length"), es + " length", errs)
            if c is None or L is None:
                continue
            if not L > 0:
                errs.append("%s: length <= 0" % es)
                continue
            inv = fls(g["inv"], 4, es + " inv", errs) if g.get("inv") is not None else OM.fit_inverse(c, L)
            if inv is None:
                continue
            u = lambda d: ((inv[0] * d + inv[1]) * d + inv[2]) * d + inv[3]
            us = [u(L * k / 16.0) for k in range(17)]
            if abs(us[0]) > E1_U0 or abs(us[-1] - 1.0) > E1_UL or any(b <= a for a, b in zip(us, us[1:])):
                errs.append("%s: E1: the inverse cubic gives u(0) = %.4g, u(length) = %.4g%s (units? IR.md 11.4)" % (
                    es, us[0], us[-1], "" if all(b > a for a, b in zip(us, us[1:])) else ", not increasing"))
            elif abs(us[-1] - 1.0) > E1_LOOSE:
                loose += 1
            pts = [seg_eval(c, k / 64.0) for k in range(65)]
            arc = sum(math.dist(a, b) for a, b in zip(pts, pts[1:]))
            if abs(arc - L) > LEN_TOL * L + 1.0:
                errs.append("%s: length %.1f cm, the curve is %.1f cm" % (es, L, arc))
            if any(abs(x) >= MAX_COORD for p in pts for x in p):
                errs.append("%s: outside the world bounds" % es)
            if prev is not None and math.dist(prev, pts[0]) > GAP_TOL:
                errs.append("%s: %.2f cm from the previous segment's end" % (es, math.dist(prev, pts[0])))
            prev = pts[-1]
    if loose:
        info.append("rails: %d segment(s) with |u(length) - 1| > 0.01 (loose inverse fits)" % loose)
    if inactive:
        info.append("inactive rails: %d (compiled without grind / handplant until T5)" % inactive)


def check_sky11(ir, errs):
    g = ir.sky.get("geometry")
    if g == "instances" and not any(t[20] == 1 for t in ir.instances):
        errs.append("sky: geometry instances without a section-1 instance")
    if g == "dome":
        dm = ir.sky.get("dome") or {}
        if dm.get("material") not in ir.sky.get("materials", []):
            errs.append("sky: the dome's material is not one of sky.materials")
        r = fl(dm.get("radius"), "sky dome radius", errs)
        if r is not None and not 0 < r < MAX_COORD:
            errs.append("sky: dome radius")
        if not (isinstance(dm.get("rings"), int) and 1 <= dm["rings"] <= 64 and
                isinstance(dm.get("segments"), int) and 3 <= dm["segments"] <= 128 and dm.get("uv") == "panorama"):
            errs.append("sky: dome rings 1-64, segments 3-128, uv panorama")


PROV_11 = ("models", "instances", "collision", "collision_records", "rails")


def check_provenance11(ir, errs):
    count = {"models": len(ir.models), "instances": len(ir.instances), "rails": len(ir.rails),
             "collision": len(ir.collision.get("models", [])),
             "collision_records": len(ir.collision.get("records", []))}
    for kind in PROV_11:
        lst = ir.provenance.get(kind, [])
        if kind == "collision_records" and not lst:
            continue                # optional: records are usually derived from the source's models
        if count[kind] and (not isinstance(lst, list) or len(lst) != count[kind]):
            errs.append("provenance: %s has %d entries for %d elements" % (kind, len(lst or []), count[kind]))
            continue
        for n, ent in enumerate(lst or []):
            if not (isinstance(ent, dict) and isinstance(ent.get("id"), str) and isinstance(ent.get("src"), dict)):
                errs.append("provenance: %s %d needs {id, src}" % (kind, n))
                break


def check_objects(ir, errs, info):
    if ir.sky.get("geometry") in ("instances", "dome"):
        check_sky11(ir, errs)
    if not ir.has_objects():
        return
    counts = check_models(ir, errs)
    extra = check_collision(ir, errs)
    if not errs:
        check_winding(ir, info)
    if extra:
        info.append("collision records with leftover parts (past the model's count; not read): %d" % extra)
    if counts or not ir.models:
        check_instances(ir, errs, info, counts)
    check_rails(ir, errs, info)
    check_provenance11(ir, errs)
    spheres = [cm for cm in ir.collision.get("models", []) if cm.get("kind") == "spheres"]
    if spheres:
        info.append("spheres as meshes: %d spheres in %d bodies" % (
            sum(len(b["spheres"]) for cm in spheres for b in cm["bodies"]), sum(len(cm["bodies"]) for cm in spheres)))
