"""SSX (2000)'s objects -> the Track IR's schema 1.1 chunks: materials, models, instances, collision, rails and the sky
model (docs/tracks/OG.md 13; IR.md 11). Standard library only.

The instance record (0x110, in the .wdf chunks; OG.md 13.3), read on the disc and in SLUS_200.95:

    0x00 f32[16] the world matrix (row vectors, translation in row 3; rows unit length on every instance)
    0x40 f32[16] the light directions (columns 0-2, model space), 0x80 f32[16] the light colours (rows 0-2) and the
         ambient (row 3, alpha 128): Tricky's layout (TRICKY.md 9.1), baked per vertex as Tricky's are
    0xC0 u16 cell, u16 index (the instance's own place: the .map's TGId / TGIndex), i32 next, i32 previous (a linked
         chain, -1 = none), i32 the model (.wdx / .wdr)
    0xD0 f32[3] min, f32[3] max (the box of the placed model)
    0xE8 u16 the live flags (0 on the disc: 0x122230 copies the data flags here and sets bit 1), u16 the flags: bit 0
         drawn, bit 5 reports hits, bit 7 solid (0x10f6d8 tests bit 7 of the live word)
    0xEC f32 bounce (0x10fe9c: 0 = bump, else a rebound), 0xF0 u16 method (0 none, 1 mesh, 2 box, 3 sphere body),
         u16 the collision model (.wfx), u16 the sphere body (.wfx), u16, 0xF8 f32 grip (0x10feb4), u16 the slot
         set (.wfx), u16
    0x100 i32 0, -1, -1, -1
"""
import math
import struct
from collections import Counter

import oganim
import ogsurfaces
import ssh
import wdf
import wdr
import wdx
import wfx
import world_objects as wo     # Tricky's: the vertex colour bake, face orientation, mesh split, ride surfaces

INSTANCE = struct.Struct('<16f16f16f2H3i6f2HfHHHHfHH4i')
F_DRAWN, F_HITS, F_SOLID = 0x1, 0x20, 0x80
MODE_FREESTYLE = 4      # an instance's `modes` bit 2: freestyle (Slopestyle) only (IR.md 11.2)
SERIAL_ELF = 'SLUS_200.95'
MESHANIM_PIECES = 24    # SSX 3's cMeshAnimNode: Qrot / Axis / Angle[24], the constructor's local matrices[24]
M_NONE, M_MESH, M_BOX, M_BODY = 0, 1, 2, 3
# An instance's u16 +0xFE, its ride surface (OG.md 23.1): an OG surface value (the patches' enum, ogsurfaces) makes the
# instance ground, walked with the patches by the ground query 0x21e000 (0x21e5e0) and its contacts carrying the
# value as a patch's (0x21f590 / 0x21e578: contact +52); NO_SURFACE makes it a solid object, walked only by the solid
# query 0x21e828 (0x21eba0) and answered by the solid response 0x10fe48 (0x10f79c). SSX 3 splits a record's parts
# the same way: typed parts are the ground (cOverlapList::terrainIntersect, mode 2), untyped ones the objects
# (cRider::objectIntersect, mode 1).
NO_SURFACE = 0xFFFF
# A Cracked object's record (round T7S, OG.md 25): its hits go to pc/tracks' Cracked (IR 1.9 hits "behaviour": no wall,
# no ride surface, Tricky's hit part) until its break makes it dead; a solid one's parts are walls (IR 1.45, round TF2)
HIT_PART = {'surface': -1, 'bounce': wo._h(0.0), 'grip': wo._h(0.0), 'wall': False}
MAT_ALPHA, MAT_CUTOUT, MAT_TRANSLUCENT = 0x1, 0x10, 0x20      # .wdx material flags (OG.md 13.5)
RAIL_SURFACE = {13: 10, 12: 9, 1: 0}      # OG's rail surface words (13 metal, 12 wood, 1 snow: not grindable)
SEGMENT = struct.Struct('<16f4f6H6fffi')   # rows r0..r3, inverse cubic (cm), links, box, length, start, -1
assert INSTANCE.size == 0x110 and SEGMENT.size == 0x80
SKY_GREY = 0x80                            # the sky model's colour: OG's sky node (render 0x1bfb38) draws it with
                                           # 0x1bd9c0's light, no direction and an ambient of 128.0 (x 1.0), so
                                           # the band's top row meets the course's clear colour (OG.md 36.2)
MODEL_VERTS = 4096   # an IR model's vertices at most: SSX 3's model resource must fit a 128 KB pool block (about
                     # 23 bytes a vertex compiled; Megaplex's model 217 has 6,346): bigger models are split by mesh


class ObjectsError(ValueError):
    pass


def decode_instance(raw):
    v = INSTANCE.unpack(raw)
    return {'matrix': v[0:16], 'light_dirs': v[16:32], 'light_colours': v[32:48], 'cell': v[48], 'index': v[49],
            'next': v[50], 'prev': v[51], 'model': v[52], 'min': v[53:56], 'max': v[56:59], 'live': v[59],
            'flags': v[60], 'bounce': v[61], 'method': v[62], 'cmodel': v[63], 'body': v[64], 'w_f6': v[65],
            'grip': v[66], 'slots': v[67], 'w_fe': v[68], 'tail': v[69:73]}


def encode_instance(i):
    return INSTANCE.pack(*i['matrix'], *i['light_dirs'], *i['light_colours'], i['cell'], i['index'], i['next'],
                         i['prev'], i['model'], *i['min'], *i['max'], i['live'], i['flags'], i['bounce'],
                         i['method'], i['cmodel'], i['body'], i['w_f6'], i['grip'], i['slots'], i['w_fe'], *i['tail'])


def collision_part(ins, through, sid):
    """The IR part of a solid instance's record (round T7R, OG.md 23.1): with OG's ride surface (+0xFE) it is ground,
    every part riding with that surface (ogsurfaces) and none a wall (0x10f79c leaves it to the ground query);
    without (NO_SURFACE) it is a solid object, riding nowhere, a wall where it bounces unless a rider passes through
    it (@p through: ogbehaviours.passes). @p sid names the instance in an error."""
    ground = ins['w_fe'] != NO_SURFACE
    return {'surface': ogsurfaces.lookup(ins['w_fe'], sid + ':ride_surface')[0] if ground else -1,
            'bounce': wo._h(ins['bounce']), 'grip': wo._h(ins['grip']),
            'wall': ins['bounce'] > 0 and not through and not ground}


def instances(data, w):
    """[(cell, index in the chunk, decoded instance)] in file order."""
    out = []
    for cell, c in wdf.chunks(data, w):
        for k in range(c['n_inst']):
            o = c['inst'] + wdf.INSTANCE * k
            out.append((cell, k, decode_instance(data[o:o + wdf.INSTANCE])))
    return out


def showoff_tail(data, w):
    """{(cell, index)} of the instances OG places in Showoff only (round T7I; OG.md 21.1). Each sub-cell (48 bytes;
    wdf.py) lists its instances from list entry i16 +16 on: i16 +2 of them in every game mode, i16 +4 in Showoff
    (modes 3 / 5). The world's start (0x222c40) sets the live word's bit 0x100 on the entries its mode counts, and the
    collision walks (0x21e5b4, 0x21eb40) visit only those, so the rest (the trick multipliers, `jumboflake*` and
    Aloha's `trickmult`) are neither drawn nor hit outside Showoff: Tricky's LTG gem tail (TRICKY.md 19.1). An
    instance listed by both counts in some sub-cell is in every mode."""
    every, tail = set(), set()
    for cell, c in wdf.chunks(data, w):
        for sub in range(w['sub'] * w['sub']):
            o = c['sub'] + wdf.SUB * sub
            n_all, n_showoff = struct.unpack_from('<2h', data, o + 2)
            first = struct.unpack_from('<h', data, o + 16)[0]
            for j in range(max(n_all, n_showoff)):
                k = struct.unpack_from('<H', data, c['list'] + 4 * (first + j) + 2)[0]
                (every if j < n_all else tail).add((cell, k))
    return tail - every


def segments(data, w):
    """{(cell, index): decoded segment} of every chunk."""
    out = {}
    for cell, c in wdf.chunks(data, w):
        for k in range(c['n_seg']):
            v = SEGMENT.unpack_from(data, c['seg'] + wdf.SEGMENT * k)
            out[(cell, k)] = {'rows': [v[4 * r:4 * r + 4] for r in range(4)], 'inv': v[16:20], 'prev': v[20:22],
                              'next': v[22:24], 'spline': v[24], 'w5a': v[25], 'box': v[26:32],
                              'length': v[32], 'start': v[33], 'tail': v[34]}
    return out


def splines(w):
    """The .wdx splines (52 bytes): box, three zeros, (i16, i16) (1, 1) = grindable, i32 segments, (u16 cell, u16
    first index in its chunk), i16 surface, u16 0xFFFF."""
    out = []
    for b in w['splines']:
        v = struct.unpack('<6f3i2hi2HhH', b)
        out.append({'box': v[0:6], 'zeros': v[6:9], 'words': v[9:11], 'count': v[11], 'first': v[12:14],
                    'surface': v[14], 'tail': v[15]})
    return out


def spline_segments(sp, segs, k):
    """Spline @p k's segments in order, through the segments' next links from (cell, first)."""
    out, key = [], tuple(sp['first'])
    for j in range(sp['count']):
        if key not in segs or segs[key]['spline'] != k:
            raise ObjectsError('spline %d: segment %d at %r' % (k, j, key))
        out.append(segs[key])
        key = tuple(segs[key]['next'])
    return out


def _blend(flags):
    if flags & MAT_ALPHA and flags & MAT_TRANSLUCENT:
        return 'translucent'
    return 'cutout' if flags & MAT_ALPHA else 'opaque'


def _f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def _inv_ok(inv, length):
    """OG's inverse arc-length cubic is in cm already; None when it misses the validator's E1 (the compiler fits)."""
    inv = [_f32(x) for x in inv]
    pts = [((inv[0] * d + inv[1]) * d + inv[2]) * d + inv[3] for d in (length * k / 16 for k in range(17))]
    if abs(pts[0]) > 0.05 or abs(pts[-1] - 1) > 0.3 or any(b <= a for a, b in zip(pts, pts[1:])):
        return None
    return inv


def _chunks(m, data=None):
    """The model's meshes in groups of at most MODEL_VERTS vertices (one group unless the model is bigger). An animated
    mesh's key segments count as vertices too (round T7E: about the same compiled bytes, 24 a segment), so an animated
    model's group still fits SSX 3's 128 KB block; @p data: the .wdr (None: vertices only)."""
    out, cur, n = [], [], 0
    for r in m['meshes']:
        k = sum(b['n'] for b in r['dec']['batches'])
        blk = oganim.decode(data, r) if data is not None else None
        if blk is not None:
            k += sum(len(keys) for keys in blk['channels'].values())
        if cur and n + k > MODEL_VERTS:
            out.append(cur)
            cur, n = [], 0
        cur.append(r)
        n += k
    return out + [cur]


def _model_ir(m, meshes, mat_of, sid, data=None, pieces=0):
    """Meshes @p meshes of one OG model -> (IR model, [(pos, uv, normal)], [model-space normal]): one root node, one
    part per mesh. A model with an animation block (round T7E, oganim.py; @p data: the .wdr) gets one node per mesh in
    mesh order instead, as SLUS_200.95 places each mesh (and its collision part k: OG.md 16.1) in its own frame: an
    animated mesh's node holds its rest matrix and its `anim`, the others the identity; `anim_time` is the model's
    length (+0x0C, frames) / 30. @p pieces (a debris twin's model, round T7G): one identity node per mesh, as OG's
    cMeshAnim throws each mesh on its own (0x12d870), mesh k in node k % @p pieces (SSX 3's cMeshAnimNode holds 24)."""
    blocks = [oganim.decode(data, r) for r in meshes] if data is not None else [None] * len(meshes)
    animated = any(b is not None for b in blocks)
    mats, parts, verts, normals, nodes = [], [], [], [], []
    for r, blk in zip(meshes, blocks):
        g = mat_of(r['material'])
        if g not in mats:
            mats.append(g)
        strips, first = [], len(verts)
        for st, vs in wdr.vertices(m, r):
            if min(st) < 3:
                raise ObjectsError('%s: a strip of %d vertices' % (sid, min(st)))
            strips += st
            for pos, uv, nm in vs:
                ln = math.sqrt(sum(x * x for x in nm))
                nm = tuple(x / ln for x in nm) if ln > 1e-6 else (0.0, 0.0, 0.0)
                verts.append((pos, uv, nm))
                normals.append(nm)
        part = {'material': mats.index(g), 'first': first, 'strips': strips}
        if pieces and not animated:
            if len(nodes) < pieces:
                nodes.append({'parent': -1, 'matrix': None, 'anim': None, 'parts': []})
            nodes[len(parts) % pieces]['parts'].append(part)
        elif animated:
            nodes.append({'parent': -1, 'matrix': None if blk is None else [oganim.fhex(x) for x in blk['rest']],
                          'anim': None if blk is None else oganim.to_ir(blk), 'parts': [part]})
        parts.append(part)
    if not animated and not pieces:
        nodes = [{'parent': -1, 'matrix': None, 'anim': None, 'parts': parts}]
    atime = wo._h(m['anim_time'] / oganim.FPS) if animated else wo._h(0.0)
    return {'materials': mats, 'nodes': nodes, 'anim_time': atime}, verts, normals


def turn_y_up(v):
    """A SplinePath copy's model vector @p v (position or normal) as OG draws it (round TF2, OG.md 28.3): 0x1e7c18's S
    turns the model's y (OG's up) onto the copy frame's third row and its z onto minus its second, so (x, y, z) ->
    (x, -z, y) in SSX 3's z-up frame."""
    return (v[0], -v[2], v[1])


def turn_matrix(m):
    """Instance matrix @p m (16 floats, rows) for its model turned by turn_y_up: rows (r0, -r2, r1, r3), so each
    vertex lands where @p m put it before the turn."""
    return tuple(m[0:4]) + tuple(-x for x in m[8:12]) + tuple(m[4:8]) + tuple(m[12:16])


def build(track, out, tex_base, n_tex, unsupported, twins=frozenset(), passes=frozenset(), reports=frozenset(),
          cracked=frozenset(), spline_owners=frozenset(), crowd_placers=frozenset(), crowd_cars=frozenset()):
    """Fills @p out's 1.1 chunks from @p track's .wdx / .wdf / .wdr / .wfx / _sky.mdr. @p tex_base: the IR index of
    each texture file's first shape; @p n_tex: their shape counts. @p twins: the (cell, index) of undrawn junk twins
    kept as hidden instances with their models (the debris: ogbehaviours.twins, round T7G). @p passes: the solid
    objects a rider passes through (ogbehaviours.passes: no walls); @p reports: those whose hits run a collide script
    (ogbehaviours.rollers: IR 1.30 `report`; round T7I); @p cracked: the solid objects that crack and break
    (ogbehaviours.cracked: a hit record, HIT_PART; round T7S). @p spline_owners: the SplinePath owners (ogscripts.
    spline_owners: their models turned as OG draws the copies; round TF2). @p crowd_placers: the CrowdBox placers
    (ogcrowds.placers), never drawn: their node clears the shown bit (0x12b8e0), its rows are crowdboxes.json (round
    OM3). @p crowd_cars: the leader-following cars (ogcrowds.cars), hidden: pc/tracks draws a copy along the spline
    (round OM4). The Showoff tail (showoff_tail) is freestyle only. Returns the stats."""
    import ir as irmod
    up = track.name
    w = wdx.read(track.member('.wdx'))
    data = track.member('.wdf')
    wr = track.member('.wdr')
    models = wdr.read(wr, w['models'])
    sky = wdr.read_sky(track.member('_sky.mdr'))
    fx = wfx.read(track.member('.wfx'))
    prov = out.provenance
    for k in ('models', 'instances', 'collision', 'rails'):
        prov.setdefault(k, [])

    # materials: the course's (.wdx), then the sky's (.mdr)
    mat_base = {}
    for tag, mats, tb, nt in (('WDX', w['materials'], tex_base['.ssh'], n_tex['.ssh']),
                              ('SKY.MDR', sky['materials'], tex_base['_sky.ssh'], n_tex['_sky.ssh'])):
        mat_base[tag] = len(out.materials)
        for i, (fl, tex, u2, col) in enumerate(mats):
            if not 0 <= tex < nt:
                raise ObjectsError('og:%s.%s:material:%d: texture %d of %d' % (up, tag, i, tex, nt))
            # the sky's clamp u and v (round RG, fork issue #59): as the Tricky importer's (world_objects.py)
            sky_clamp = tag == 'SKY.MDR'
            out.materials.append({'texture': tb + tex, 'texture2': -1, 'clamp_u': sky_clamp, 'clamp_v': sky_clamp,
                                  'blend': _blend(fl), 'reflect': False})
            # a flipbook (IR 1.7 `flip`; round OM): the .wdx's 20-byte table its u16 names (0x223350: u16 the
            # count, u16 0, u16 textures[8]), the images a TexFlip node steps through, frame 0 first
            if tag == 'WDX' and u2 < len(w['slots']):
                n, _ = struct.unpack_from('<HH', w['slots'][u2], 0)
                fb = struct.unpack_from('<8H', w['slots'][u2], 4)[:n]
                if 0 < n <= 8 and all(0 <= x < nt for x in fb):
                    out.materials[-1]['flip'] = [tb + x for x in fb]
            prov['materials'].append({'id': 'og:%s.%s:material:%d' % (up, tag, i),
                                      'src': {'id': i, 'flags': fl, 'u2': u2, 'colour': col}})

    # models: the course's, then the sky's
    verts, model_normals, anim_meshes, ir_models, split = [], [], 0, [], 0
    debris = {ins['model'] for cell, k, ins in instances(data, w) if (cell, k) in twins}
    for tag, ms, mb in (('WDR', models, mat_base['WDX']), ('SKY.MDR', [sky], mat_base['SKY.MDR'])):
        for i, m in enumerate(ms):
            sid = 'og:%s.%s:model:%d' % (up, tag, i)
            nmat = len(w['materials']) if tag == 'WDR' else len(sky['materials'])

            def mat_of(k, sid=sid, nmat=nmat, mb=mb):
                if not 0 <= k < nmat:
                    raise ObjectsError('%s: material %d of %d' % (sid, k, nmat))
                return mb + k
            groups = _chunks(m, wr if tag == 'WDR' else None)
            split += len(groups) > 1
            ir_models.append([])
            for g, meshes in enumerate(groups):
                mir, vs, ns = _model_ir(m, meshes, mat_of, sid, wr if tag == 'WDR' else None,
                                        MESHANIM_PIECES if tag == 'WDR' and i in debris else 0)
                base = len(verts)
                for p in (p for nd in mir['nodes'] for p in nd['parts']):
                    p['first'] += base
                ir_models[-1].append(len(out.models))
                out.models.append(mir)
                verts += vs
                model_normals.append(ns)
                anim = sum(1 for r in meshes if r['anim'] != wdr.NONE)
                anim_meshes += anim
                src = {'meshes': len(meshes), 'anim_meshes': anim, 'anim_time': wo._h(m['anim_time']),
                       'w1c': m['w1c'], 'w20': m['w20']}
                if len(groups) > 1:
                    src['group'] = g
                prov['models'].append({'id': sid, 'src': src})
    sky_model = ir_models[-1][0]
    # the SplinePath owners' models (round TF2, OG.md 28.3): OG draws each copy with S x A (0x1e7628), S turning the
    # model's y (OG's up) onto A's third row and its z onto minus A's second; SSX 3's cMultiSplineModifier draws the
    # instance's model with its own heading / pitch matrix alone, so a lift's chairs lay on their side, 1.2 m above
    # the cable instead of 4.8 m under it. The owner takes a copy of its model turned by S (turn_y_up) and its matrix
    # the inverse turn (turn_matrix), so it draws as before where it stands; the bake keeps the model-space normals
    # its light directions are in. A model with nodes of its own or an owner with a collision record keeps its model
    # (none on the disc).
    turned, kept = {}, []
    for cell, k, ins in instances(data, w) if spline_owners else ():
        mi = ins['model']
        if (cell, k) not in spline_owners or mi in turned or not 0 <= mi < len(models):
            continue
        if ins['method'] != M_NONE or any(nd['matrix'] is not None or nd['anim'] is not None
                                          for im in ir_models[mi] for nd in out.models[im]['nodes']):
            kept.append('og:%s.WDF:cell:%d:instance:%d' % (up, cell, k))
            continue
        turned[mi] = []
        for im in ir_models[mi]:
            m2 = {'materials': list(out.models[im]['materials']), 'anim_time': out.models[im]['anim_time'],
                  'nodes': [dict(nd, parts=[dict(p) for p in nd['parts']]) for nd in out.models[im]['nodes']]}
            for p in (p for nd in m2['nodes'] for p in nd['parts']):
                first, p['first'] = p['first'], len(verts)
                for pos, uv, nm in verts[first:first + sum(p['strips'])]:
                    verts.append((turn_y_up(pos), uv, turn_y_up(nm)))
            turned[mi].append(len(out.models))
            out.models.append(m2)
            model_normals.append(model_normals[im])
            prov['models'].append({'id': 'og:%s.WDR:model:%d:splinepath' % (up, mi) + (':%d' % im if len(ir_models[
                mi]) > 1 else ''), 'src': {'model': mi, 'turn': 'og:%s:elf:0x1e7c18' % SERIAL_ELF}})
    if kept:
        unsupported.append({'source': 'og:%s.WDF:instances:splinepath' % up,
                            'what': '%d SplinePath owners keep their model (nodes of its own or a collision record): '
                                    '%s' % (len(kept), ', '.join(kept))})
    out.vertices = [(*p, *uv, *nm) for p, uv, nm in verts]
    if split:
        unsupported.append({'source': 'og:%s.WDR:models' % up,
                            'what': '%d models over %d vertices: split by mesh into several IR models (one '
                                    'instance each, the same matrix), to fit SSX 3\'s 128 KB model block'
                                    % (split, MODEL_VERTS)})

    # collision models: the .wfx meshes (index = the .wfx's), each split to <= 256 vertices; then the sphere bodies
    cmodels, cverts, cfaces, kept_winding = [], [], [], 0
    for k, cm in enumerate(fx['cmodels']):
        meshes = []
        for part in cm:
            pos = [v[:3] for v in part['verts']]
            faces = [wo.oriented_face(f, pos, n) for f, n in zip(part['faces'], part['normals'])]
            kept_winding += sum(1 for f, g in zip(part['faces'], faces) if tuple(f) == g)
            for pv, pf in wo._split_cmesh(faces, pos):
                meshes.append({'first': len(cverts), 'count': len(pv), 'faces': len(cfaces), 'nfaces': len(pf)})
                cverts += [tuple(v) for v in pv]
                cfaces += [tuple(f) for f in pf]
        cmodels.append({'kind': 'mesh', 'meshes': meshes})
        prov['collision'].append({'id': 'og:%s.WFX:collision:%d' % (up, k), 'src': {'parts': len(cm)}})
    body_base = len(cmodels)
    for k, trees in enumerate(fx['bodies']):
        cmodels.append({'kind': 'octree', 'trees': [{
            'depth': t['depth'], 'compressed': t['compressed'], 'center': [wo._h(x) for x in t['center']],
            'mass_center': [wo._h(x) for x in t['mass_center']], 'inertia': [wo._h(x) for x in t['inertia']],
            'inv_inertia': [wo._h(x) for x in t['inv_inertia']],
            'levels': [[wo._h(r), wo._h(o), i] for r, o, i in t['levels']], 'head': t['head'], 'size': t['size'],
            'bits': t['bits'].hex()} for t in trees]})
        prov['collision'].append({'id': 'og:%s.WFX:body:%d' % (up, k), 'src': {'trees': len(trees)}})

    # method 2's collision (round T7C): the collision walk 0x21ed5c tests, per mesh record of the instance's .wdr model
    # (0x21ef98: the model's mesh pointers), that record's box (0x21f3f4: min +0, max +0xC, model space), so a gantry's
    # posts and bar collide and the road under it is open. Each model's boxes become one closed collision mesh, a part
    # per mesh record, appended after the sphere bodies.
    box_of = {}

    def box_model(mi):
        if mi in box_of:
            return box_of[mi]
        meshes = []
        for r in models[mi]['meshes']:
            lo, hi = r['box'][0:3], r['box'][3:6]
            pv = [(hi[0] if i & 1 else lo[0], hi[1] if i & 2 else lo[1], hi[2] if i & 4 else lo[2]) for i in range(8)]
            pf = []
            for axis in range(3):
                for side in (0, 1):
                    a, b, c, d = [i for i in range(8) if (i >> axis & 1) == side]
                    n = [0.0, 0.0, 0.0]
                    n[axis] = 1.0 if side else -1.0
                    for tri in ((a, b, d), (a, d, c)):
                        u = [pv[tri[1]][j] - pv[tri[0]][j] for j in range(3)]
                        v = [pv[tri[2]][j] - pv[tri[0]][j] for j in range(3)]
                        if any(abs(u[(j + 1) % 3] * v[(j + 2) % 3] - u[(j + 2) % 3] * v[(j + 1) % 3]) > 1e-6
                               for j in range(3)):
                            pf.append(wo.oriented_face(tri, pv, n))
            if not pf:
                continue
            meshes.append({'first': len(cverts), 'count': len(pv), 'faces': len(cfaces), 'nfaces': len(pf)})
            cverts.extend(tuple(x) for x in pv)
            cfaces.extend(tuple(f) for f in pf)
        box_of[mi] = len(cmodels) if meshes else -1
        if meshes:
            cmodels.append({'kind': 'mesh', 'meshes': meshes})
            prov['collision'].append({'id': 'og:%s.WDR:model:%d:boxes' % (up, mi), 'src': {'parts': len(meshes)}})
        return box_of[mi]

    # instances and their collision records (one record per distinct (method, model, bounce, grip))
    names = track.names()
    records, rec_of = [], {}
    colors = bytearray()
    dropped, triggers, chains, empty_body, unlit, ride = Counter(), Counter(), 0, 0, 0, Counter()
    posed_n = 0

    def kind(cell, k):
        return (names.get((cell, k)) or 'instance').rstrip('0123456789').rstrip('_') or 'instance'
    tail = showoff_tail(data, w)
    for cell, k, ins in instances(data, w):
        through = False
        sid = 'og:%s.WDF:cell:%d:instance:%d' % (up, cell, k)
        if not 0 <= ins['model'] < len(models):
            raise ObjectsError('%s: model %d of %d' % (sid, ins['model'], len(models)))
        drawn, solid = bool(ins['flags'] & F_DRAWN) and (cell, k) not in crowd_placers, bool(ins['flags'] & F_SOLID)
        chains += ins['next'] != -1 or ins['prev'] != -1
        rec = -1
        if solid and ins['method'] in (M_MESH, M_BOX, M_BODY):
            if ins['method'] == M_MESH and not 0 <= ins['cmodel'] < len(fx['cmodels']):
                raise ObjectsError('%s: collision model %d of %d' % (sid, ins['cmodel'], len(fx['cmodels'])))
            if ins['method'] == M_BODY and not 0 <= ins['body'] < len(fx['bodies']):
                raise ObjectsError('%s: sphere body %d of %d' % (sid, ins['body'], len(fx['bodies'])))
            through, report = (cell, k) in passes, (cell, k) in reports
            part = collision_part(ins, through, sid)
        if (cell, k) in cracked:      # a solid one, or a hit-only pane with a cover (round T7T)
            # round TF2: a solid one is also a wall until its break (OG.md 28.2): the rider-object test answers its
            # every contact with the solid response (0x10f6d4: the live word's solid bit, still set; 0x10fe48 takes
            # the hard branch, the Cracked node's +84 being the default 0x186cc8), the breaking one too: the node's
            # update (0x12b520) breaks it after. A hit-only pane (no solid bit) stays a hit part.
            wall = solid and ins['method'] in (M_MESH, M_BOX, M_BODY) and part['wall']
            key = ('hits', ins['method'], ins['cmodel'] if ins['method'] == M_MESH else ins['model']) + \
                ((_f32(ins['bounce']), _f32(ins['grip'])) if wall else ())
            if key not in rec_of:
                cm = ins['cmodel'] if ins['method'] == M_MESH else box_model(ins['model'])
                if cm >= 0 and cmodels[cm]['meshes']:
                    ride['cracked'] += 1
                    rec_of[key] = len(records)
                    hp = dict(HIT_PART, bounce=part['bounce'], grip=part['grip'], wall=True) if wall else HIT_PART
                    records.append({'method': 'mesh', 'model': cm, 'hits': 'behaviour',
                                    'parts': [dict(hp) for _ in cmodels[cm]['meshes']]})
            rec = rec_of.get(key, -1)
        elif solid and ins['method'] in (M_MESH, M_BOX, M_BODY):
            key = (ins['method'], {M_MESH: ins['cmodel'], M_BOX: ins['model']}.get(ins['method'], ins['body']),
                   _f32(ins['bounce']),
                   _f32(ins['grip'])) + ((through, report) if through or report else ()) + \
                ((part['surface'],) if part['surface'] >= 0 else ())
            if key not in rec_of:
                ride['ground' if part['surface'] >= 0 else 'solid'] += 1
                if ins['method'] == M_MESH:
                    ms = cmodels[ins['cmodel']]['meshes']
                    if not ms:
                        empty_body += 1
                        key = None
                    else:
                        rec_of[key] = len(records)
                        records.append({'method': 'mesh', 'model': ins['cmodel'], 'parts': [dict(part) for _ in ms]})
                elif ins['method'] == M_BODY:
                    n = len(cmodels[body_base + ins['body']]['trees'])
                    rec_of[key] = len(records)
                    records.append({'method': 'spheres', 'model': body_base + ins['body'],
                                    'parts': [dict(part) for _ in range(max(1, n))]})
                elif box_model(ins['model']) >= 0:
                    rec_of[key] = len(records)
                    records.append({'method': 'mesh', 'model': box_of[ins['model']],
                                    'parts': [dict(part) for _ in cmodels[box_of[ins['model']]]['meshes']]})
                else:
                    key = None
                if key and report:
                    records[rec_of[key]]['report'] = True    # its hits run its collide script (IR 1.30)
            rec = rec_of.get(key, -1) if key else -1
        twin = not drawn and (cell, k) in twins
        # an undrawn solid whose model's meshes are animated (round TF, OG.md 27.1: Mesa's bridge deck, Megaplex's arch
        # door walls): the collision walk 0x21ed5c tests each mesh in its own frame (the rest matrix 0x21a900, or its
        # animation node's pose), so the instance keeps its model, hidden, for the compiler's node frames and its
        # start chain's animation; without it the collision lay unposed (Mesa's deck 10-27 m under the bridge)
        posed = not drawn and rec >= 0 and not twin and ins['method'] in (M_MESH, M_BOX) and \
            len(ir_models[ins['model']]) == 1 and any(r['anim'] != wdr.NONE for r in models[ins['model']]['meshes'])
        posed_n += posed
        if not drawn and rec < 0 and not twin:
            (triggers if ins['flags'] & F_HITS else dropped)[kind(cell, k)] += 1
            continue
        lit = all(math.isfinite(x) for x in ins['light_dirs'] + ins['light_colours'])
        unlit += drawn and not lit
        mat, mis = ins['matrix'], ir_models[ins['model']]
        spin = (cell, k) in spline_owners and ins['model'] in turned
        if spin:        # a SplinePath owner: its model turned by S, its matrix by S's inverse (above)
            mat, mis = turn_matrix(mat), turned[ins['model']]
        for g, mi in enumerate(mis if drawn or twin or posed else [-1]):
            col = -1
            if mi >= 0:
                col = len(colors) // 4
                colors += wo._bake(ins, model_normals[mi]) if lit else \
                    bytes([SKY_GREY, SKY_GREY, SKY_GREY, 0x80] * len(model_normals[mi]))
            showoff = (cell, k) in tail
            out.instances.append((*mat, 1.0, mi, col, rec if g == 0 else -1, 0,
                                  irmod.IF_HIDDEN if twin or posed or (cell, k) in crowd_cars else 0,
                                  MODE_FREESTYLE if showoff else irmod.MODES_ALL, 0, 0))
            src = {'model': ins['model'], 'flags': ins['flags'], 'method': ins['method'], 'slots': ins['slots'],
                   'name': names.get((cell, k))}
            if showoff:
                src['modes_from'] = 'wdf'      # the sub-cell's Showoff-only entries (showoff_tail)
            if through:
                src['passes'] = 'og:%s:elf:0x10f6d4' % SERIAL_ELF   # its hit chain clears the solid bit first
            if (cell, k) in cracked:
                src['cracked'] = 'og:%s:elf:0x12b3d0' % SERIAL_ELF  # Cracked: solid until its break (OG.md 25)
            if spin:
                src['splinepath'] = 'og:%s:elf:0x1e7c18' % SERIAL_ELF   # its model turned as OG draws the copies
            if g:
                src['group'] = g
            if twin:
                src['twin'] = 'debris'
            if posed:
                src['posed'] = 'og:%s:elf:0x21ed5c' % SERIAL_ELF    # hidden: its model places its collision
            prov['instances'].append({'id': sid, 'src': src})
    # the sky: one section-1 instance of the sky model
    ident = [1.0 if r == c else 0.0 for r in range(4) for c in range(4)]
    out.instances.append((*ident, 1.0, sky_model, len(colors) // 4, -1, 1, 0, irmod.MODES_ALL, 0, 0))  # section 1
    colors += bytes([SKY_GREY, SKY_GREY, SKY_GREY, 0x80] * len(model_normals[sky_model]))
    prov['instances'].append({'id': 'og:%s_SKY.MDR:model:0' % up, 'src': {'sky': 1}})
    out.colors = bytes(colors)

    # rails: every spline, its segments through the links
    segs = segments(data, w)
    rails, null_inv = [], 0
    for k, sp in enumerate(splines(w)):
        sid = 'og:%s.WDX:spline:%d' % (up, k)
        grind = tuple(sp['words']) == (1, 1)
        if grind and sp['surface'] not in RAIL_SURFACE:
            raise ObjectsError('%s: rail surface %d not in the table' % (sid, sp['surface']))
        surf = RAIL_SURFACE.get(sp['surface'], -1) if grind else -1
        out_segs = []
        for sg in spline_segments(sp, segs, k):
            coef = [x for r in sg['rows'] for x in r[:3]]
            inv = _inv_ok(sg['inv'], sg['length'])
            null_inv += inv is None
            out_segs.append({'coef': [wo._h(x) for x in coef], 'length': wo._h(sg['length']),
                             'inv': None if inv is None else [wo._h(x) for x in inv]})
        rails.append({'grind': grind, 'handplant': grind and surf in wo.HANDPLANT_SURFACES, 'surface': surf,
                      'active': True, 'modes': irmod.MODES_ALL, 'segments': out_segs})
        prov['rails'].append({'id': sid, 'src': {'words': list(sp['words']), 'surface': sp['surface']}})
    out.collision = {'models': cmodels, 'records': records}
    out.cvertices, out.cfaces, out.rails = cverts, cfaces, rails
    out.sky['geometry'] = 'instances'
    out.sky['materials'] = sorted(set(out.models[sky_model]['materials']))

    if anim_meshes:
        unsupported.append({'source': 'og:%s.WDR:animations' % up,
                            'what': '%d animated meshes: a node each with its rest matrix and its animation (OG.md '
                                    '16.1); played only where a start chain makes an animation node (scripts)'
                                    % anim_meshes})
    for what, c in (('triggers', triggers), ('dropped', dropped)):
        if c:
            unsupported.append({'source': 'og:%s.WDF:instances:%s' % (up, what), 'what': (
                '%d hit-only instances, not drawn, not solid (reset zones, triggers: T7C / T7D): %s' if what ==
                'triggers' else '%d instances neither drawn nor solid nor reporting hits: %s')
                % (sum(c.values()), ', '.join('%s x%d' % kv for kv in sorted(c.items())))})
    if unlit:
        unsupported.append({'source': 'og:%s.WDF:instances:unlit' % up,
                            'what': '%d drawn instances whose light words are not light matrices (non-finite): '
                                    'drawn unlit (grey)' % unlit})
    if chains:
        unsupported.append({'source': 'og:%s.WDF:instances:chains' % up,
                            'what': '%d instances in linked chains (+0xC4 / +0xC8): links not read' % chains})
    lights = sum(c['n_light'] for _, c in wdf.chunks(data, w))
    if lights:
        unsupported.append({'source': 'og:%s.WDF:lights' % up,
                            'what': '%d lights: used through each instance\'s baked light matrices' % lights})
    unsupported.append({'source': 'og:%s.WFX:effects' % up,
                        'what': '%d effects (%d bytes of records) and %d slot sets: the hit chains in '
                                'ogbehaviours.py; the start (entry 0) and other entries not run (OG.md 15)'
                                % (len(fx['effect_index']), len(fx['stream']), len(fx['slots']))})
    return {'models': len(out.models), 'vertices': len(verts), 'instances': len(out.instances),
            'cmodels': len(cmodels), 'records': len(records), 'rails': len(rails), 'null_inv': null_inv,
            'kept_winding_faces': kept_winding, 'anim_meshes': anim_meshes, 'triggers': sum(triggers.values()),
            'dropped': sum(dropped.values()), 'records_by_ride': dict(ride), 'empty_mesh_records': empty_body,
            'showoff_only': len(tail), 'passed_through': len(passes), 'collide_reports': len(reports),
            'posed_hidden': posed_n}
