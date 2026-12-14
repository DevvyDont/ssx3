"""SSX (2000)'s crowd stands (the CrowdBox node) -> the Track IR's crowdboxes chunk (IR 1.52; docs/tracks/OG.md 32,
IR.md 59). Standard library only.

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
"""
import struct

import ogbehaviours as ob

CROWDBOX = 17
R_PARTICLE, SCRIPT = 1, 2           # record 1 of kind 2: a Script (a CrowdBox call)
SCRIPT_SIZE = 48                    # its payload after the 4-byte record header (52 bytes)
LEVEL_LIST = {2: 0, 1: 1}           # the record's level -> the node's list (0x12bc60: any other level -> list 2)
PER_LIST = 4                        # a list's slots (+752 / +768 / +784: 16 bytes each)
ROW_UNIT = 100.0                    # cm: the node's +76 = its f32 +8 x 100 (0x12b8d4)


def _hex(x):
    return '%08x' % struct.unpack('<I', struct.pack('<f', x))[0]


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


def build(up, fx, instances, names, ir_ids, unsupported, prov):
    """The crowdboxes chunk of course @p up (or None): @p fx: wfx.read; @p instances: [(cell, index, decoded)];
    @p names: {(cell, index): name}; @p ir_ids: the IR's instance ids (a frame must be one). A placer whose records
    name no IR instance, or that has none, is left out (counted in @p unsupported); @p prov gets one entry a placer."""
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
    return {'placers': out} if out else None
