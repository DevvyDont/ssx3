"""SSX (2000)'s crowd stands (the CrowdBox node) and its leader-following spline cars -> the Track IR's crowdboxes chunk
(IR 1.52 / 1.53; docs/tracks/OG.md 32, 33; IR.md 59, 60). Standard library only.

Sources, all on the user's disc, read only: the .wfx's slot sets and effect records (wfx.py) and the instances (.wdf,
ogobjects.py). What each piece does was read in SLUS_200.95 and is described here, not transcribed:

- **The placer** (`CrowdPlacerHigh*`): an instance whose start chain (slot 0) makes a CrowdBox node (node 17, 852
  bytes; ctor 0x12b858): its f32 +8 x 100 is the row step in cm (+76). The ctor clears the instance's shown bit
  (live word +0xE8: & ~2, | 4, as a dead object's): OG never draws the placer's own model, only the node's rows.
- **Its Script records** (record 1 of kind 2, 52 bytes; the effect reader 0x123fb8 hands them to the node's method
  0x12bc60): +12 the level, +16 the cumulative pick weight (of 1000), +20 nine (u16 cell, u16 index) pairs: the
  base pose and the 8 frames of one sequence, each an instance whose model is drawn (the library: Megaplex's cell
  27, `CrowdHighSeqA1`..). Level 2 goes to the node's first list (+752, count +52; rows of 4 one-person models),
  level 1 to the second (+768, +56; rows of 2 two-person models), any other level to the third (+784, +60; one
  four-person model a row); a list holds 4 records at most (later ones are ignored).
- **Then a signal 1** sets the stands up (0x12bce8); the update, the level of detail and the draw are pc/tracks'
  (pc/tracks/ogcrowds.cpp, which describes them).
The chunk keeps each placer's matrix, box and row step, and its records per level with their frames named by
instance id; the library instances stay drawn where OG draws them (off the course).

- **The leader-following car** (round OM4, OG.md 33; Megaplex's `octocar_00`, the crowd ferris wheel, alone on the
  disc): a start chain holding a SplinePath (record 1 of kind 1, 0x1e6b68) of sequence 3 (0x1e7130) and an
  AnimTexFlip node (259, 0x19ee90). The path moves its copy along the .wdx spline (+10, the IR's rail of that index)
  from its start at its speed (+24, m/s); in each draw while the spline is in view (0x1e7538) the speed becomes
  (the leader's position + 6000 cm (gp-22424) - the copy's, along the spline's unit tangent at the copy) / 10 cm a
  frame, the leader the rider with the least distance left (+156); at the spline's end the update sets it to 0
  (0x1e71f4) until the next draw takes it again (past the end the place wraps). The copy is drawn with S x A
  (0x1e7628: the model's y onto up, A the heading (+16 orientation 1: heading only) plus +28 and pi / 2), never at
  the instance's own place: the instance is hidden (its record carries the model). The AnimTexFlip is an AnimObject
  (Type +8, from +12, to +16, rate +20: SSX 3's cycle) and a TexFlip of the owner's flipbooks (+36 the start frame,
  below 0 ceil(rand x 7); +40 frames a second). Nothing a rider touches: pc/tracks/ogcrowds.cpp draws it.
"""
import struct

import ogbehaviours as ob

CROWDBOX = 17
R_PARTICLE, SCRIPT = 1, 2           # record 1 of kind 2: a Script (a CrowdBox call)
SCRIPT_SIZE = 48                    # its payload after the 4-byte record header (52 bytes)
LEVEL_LIST = {2: 0, 1: 1}           # the record's level -> the node's list (0x12bc60: any other level -> list 2)
PER_LIST = 4                        # a list's slots (+752 / +768 / +784: 16 bytes each)
ROW_UNIT = 100.0                    # cm: the node's +76 = its f32 +8 x 100 (0x12b8d4)
SPLINE_PATH, SEQ_LEADER = 1, 3      # record 1 of kind 1: a SplinePath; sequence 3 follows the leader (0x1e7538)
ANIMTEXFLIP = 259                   # the AnimTexFlip node (0x19ee90): an AnimObject and a TexFlip
LEAD, GAIN = 6000.0, 0.1            # cm ahead of the leader (gp-22424); the share of the gap a frame (/ 10, 0x1e7618)


def _hex(x):
    return '%08x' % struct.unpack('<I', struct.pack('<f', x))[0]


def _spline_rec(b):
    """(spline, sequence, orientation, copies, speed m/s, heading rad) of SplinePath record @p b (header excluded,
    ob.records' form: +0 the kind), or None."""
    if len(b) < 48 or struct.unpack_from('<i', b, 0)[0] != SPLINE_PATH:
        return None
    return struct.unpack_from('<H2ii2f', b, 6)


def cars(fx, instances):
    """{(cell, index): slot-0 effect} of the instances whose start chain holds a SplinePath of sequence 3 (the
    leader-following car) and an AnimTexFlip."""
    out = {}
    for cell, k, ins in instances:
        if not 0 <= ins['slots'] < len(fx['slots']) or fx['slots'][ins['slots']][0] < 0:
            continue
        e = fx['slots'][ins['slots']][0]
        recs = ob.records(fx, e)
        sp = [_spline_rec(b) for t, b in recs if t == R_PARTICLE]
        if any(x and x[1] == SEQ_LEADER for x in sp) and any(kind == ANIMTEXFLIP for kind, _ in ob.nodes(recs)):
            out[(cell, k)] = e
    return out


def build_cars(up, fx, instances, names, ir_ids, n_rails, prov):
    """The cars (cars()) of course @p up for the chunk's `cars`: each its instance id, rail, speed, heading, the
    AnimObject's and the TexFlip's fields. A car whose instance or rail the IR leaves out is not emitted."""
    sid = lambda ck: 'og:%s.WDF:cell:%d:instance:%d' % (up, ck[0], ck[1])
    out = []
    for ck, e in sorted(cars(fx, instances).items()):
        recs = ob.records(fx, e)
        sp = next(x for x in (_spline_rec(b) for t, b in recs if t == R_PARTICLE) if x and x[1] == SEQ_LEADER)
        spline, _, orient, copies, speed, heading = sp
        node = next(b for kind, b in ob.nodes(recs) if kind == ANIMTEXFLIP)
        if sid(ck) not in ir_ids or not 0 <= spline < n_rails or len(node) < 40:
            continue
        typ = struct.unpack_from('<H', node, 4)[0]
        frm, to, rate = struct.unpack_from('<3f', node, 8)
        start, fps = struct.unpack_from('<if', node, 32)
        out.append({'car': sid(ck), 'rail': spline, 'orient': orient, 'copies': copies, 'speed': _hex(speed),
                    'heading': _hex(heading), 'lead': _hex(LEAD), 'gain': _hex(GAIN),
                    'anim': {'type': typ, 'from': _hex(frm), 'to': _hex(to), 'rate': _hex(rate)},
                    'flip': {'start': start, 'fps': _hex(fps)}})
        prov.append({'id': sid(ck), 'src': {'name': names.get(ck), 'effect': e, 'path': 'og:SLUS_200.95:elf:0x1e7130 '
                                            '(sequence 3), 0x1e7538 (the leader), 0x1e7628 (the draw)'}})
    return out


def placers(fx, instances):
    """{(cell, index): slot-0 effect} of the instances whose start chain makes a CrowdBox node."""
    out = {}
    for cell, k, ins in instances:
        if not 0 <= ins['slots'] < len(fx['slots']):
            continue
        e = fx['slots'][ins['slots']][0]
        if e >= 0 and any(kind == CROWDBOX for kind, _ in ob.nodes(ob.records(fx, e))):
            out[(cell, k)] = e
    return out


def build(up, fx, instances, names, ir_ids, unsupported, prov, n_rails=0):
    """The crowdboxes chunk of course @p up (or None): @p fx: wfx.read; @p instances: [(cell, index, decoded)];
    @p names: {(cell, index): name}; @p ir_ids: the IR's instance ids (a frame must be one). A placer whose records
    name no IR instance, or that has none, is left out (counted in @p unsupported); @p prov gets one entry a placer
    and one a car (IR 1.53 `cars`, build_cars; @p n_rails: the IR's rails)."""
    sid = lambda ck: 'og:%s.WDF:cell:%d:instance:%d' % (up, ck[0], ck[1])
    by_ck = {(cell, k): ins for cell, k, ins in instances}
    out, lost, extra = [], 0, 0
    for ck, e in sorted(placers(fx, instances).items()):
        recs = ob.records(fx, e)
        node = next(b for t, b in recs if t == ob.NODE and len(b) >= 8 and struct.unpack_from('<i', b, 0)[0] ==
                    CROWDBOX)
        levels, ok = [[], [], []], True
        for t, b in recs:
            if t != R_PARTICLE or len(b) < SCRIPT_SIZE or struct.unpack_from('<i', b, 0)[0] != SCRIPT:
                continue
            lv, weight = struct.unpack_from('<if', b, 8)
            pairs = struct.unpack_from('<18H', b, 16)
            frames = [sid((pairs[2 * j], pairs[2 * j + 1])) for j in range(9)]
            if any(f not in ir_ids for f in frames):
                ok = False
                break
            lst = levels[LEVEL_LIST.get(lv, 2)]
            if len(lst) >= PER_LIST:
                extra += 1
                continue
            lst.append({'weight': _hex(weight), 'frames': frames})
        if not ok or not any(levels):
            lost += 1
            continue
        ins = by_ck[ck]
        out.append({'placer': sid(ck), 'matrix': [_hex(x) for x in ins['matrix']],
                    'min': [_hex(x) for x in ins['min']], 'max': [_hex(x) for x in ins['max']],
                    'row': _hex(struct.unpack_from('<f', node, 4)[0] * ROW_UNIT), 'levels': levels})
        prov.append({'id': sid(ck), 'src': {'name': names.get(ck), 'effect': e,
                                            'records': sum(len(x) for x in levels)}})
    if lost:
        unsupported.append({'source': 'og:%s.WFX:effects' % up,
                            'what': '%d CrowdBox placer(s) whose records name an instance the IR leaves out, or none: '
                                    'no stands (OG.md 32)' % lost})
    if extra:
        unsupported.append({'source': 'og:%s.WFX:effects' % up,
                            'what': '%d CrowdBox Script record(s) past a list\'s 4: ignored, as OG does (0x12bc60)'
                                    % extra})
    car = build_cars(up, fx, instances, names, ir_ids, n_rails, prov)
    if not out and not car:
        return None
    return dict({'placers': out}, **({'cars': car} if car else {}))
