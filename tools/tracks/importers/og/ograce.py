"""SSX (2000)'s race data -> the Track IR's race chunk and lap gate (round T7C; docs/tracks/OG.md 14, IR.md 12).

Sources, all on the user's disc, read only:
- the .aip (ogaip.py): the race lines, the AI paths, the 8 start lanes and the start race line. Its path points are
  SSX 3's own node form (a unit horizontal direction, the rise per cm, the horizontal length: checked on all 9 tracks),
  so the nodes pass through as they are. The events are OG's codes, read in SLUS_200.95:
  - the path loader 0x19c230: the third header word is the race line every rider starts on (+16 of the path system:
    the lines + 60 x the word; Untracked: 4), then the 8 lanes' AI paths;
  - AI paths: 14 a jump (0x120cf0: 300 cm ahead, km/h = argument >> 2, x 27.78 cm/s, bits 1-0 two trick flags: Tricky's
    code 100, the same reader), 16 a speed zone (0x120e48: 600 cm ahead, the argument in km/h x 27.78: Tricky's 101),
    19 a fork (0x19be68: a code-19 event between the last and the new path position makes the computer re-pick its
    path, 0x106640-0x1066e4: SSX 3's PE_Fork in cRider::updateAIPath), 15 a reset zone: in the placement 0x19c0b0 a
    reset inside it lands at its end (argument 0) or its start (any other argument), and the reset request 0x107070
    refuses a reset inside one whose argument is 69 (0x19c170): SSX 3's reset zone end / start / disable reset;
  - the path word: on an AI path the weight the path switch 0x106ca0 scores (100 - |weight - target|, target 50 or
    100: Tricky's 0x118830, the same rule); on a race line the distance left at its start;
  - race lines, the rider's event handler 0x107798: 10 the finish (0x10781c: counts when the rider's laps left,
    +160, is 0), 13 the lap marker (0x107840: lowers the laps left, HUD message 13, "%d LAPS TO GO"), 12 a checkpoint
    (0x10788c -> 0x10aca8: the argument in seconds is added to the clock in the timed modes, the place shown in the
    races), 19 a fork as on the AI paths (the race line's test 0x19bf68 calls 0x19be68), 1-9 music cues (0x107920:
    0x207088 -> 0x228138, an 8-channel table's section) and 11 a speech cue (0x1079e4 -> 0x1f30f0): presentation,
    not mapped; 22 (Warmup only) read only in the warm-up's branch (0x1077d0 -> 0x130e40); 14 and 17 on race lines:
    no reader found;
  - the laps: at the race's start (0x1054d8-0x10553c) a rider's laps left is 4 on course 4 (Tokyo Megaplex) when a
    race line holds a code-13 event, else 0. So the finish counts on the 4th pass: Tricky's rule (TRICKY.md 13.4).
- the reset objects: an instance that reports hits (flag bit 5) with a collision method, whose slot set's entry 1 (the
  one a rider's hit runs: 0x10f6cc -> 0x122e10 -> 0x222970) is an effect holding a record of type 12. The effect
  reader 0x123098 runs type 12 at 0x12340c: the reset request 0x107070 for the rider that hit it (+0xE8), with the
  argument the stuck resets pass too (0x1060a4, 0x1060dc). The request refuses a finished rider and a rider in a
  code-15 zone of argument 69; the placement 0x1071f0 puts the rider on its own AI path at its position, moved by
  0x19c0b0's zones, at 833 cm/s along the path. The port keeps SSX 3's placement (OG.md 14.3).
- surface 0: the ground states' handlers (motion state 3, 0x1388e8; 14, 0x139dd8) request the reset while the rider's
  ground surface (+528, the contact's) is 0: patches of surface 0 carry the IR's reset flag (importer.py, ogsurfaces;
  OG.md 27.3); the request's other callers are the input word's bit 0x100 in control states [I: the reset button].
"""
import math
import struct
from collections import Counter

import ir as I
import ogaip
import race as tricky_race          # importers/tricky: the jump word, dead-end extension, the start filter

SERIAL = 'SLUS_200.95'
MEGAPLEX = 4                # the course table's index (0x27e140 + 24 x 4: "Tokyo Megaplex") the lap rule tests
LAPS = 4                    # 0x105534: the laps left a Megaplex rider starts with when a line holds the lap marker
LAP_MARKER = 13
CHECKPOINT = 12
FINISH = 10
RESET_EFFECT = 12           # the effect record type that requests a reset (0x12340c -> 0x107070)
HIT_SLOT = 1                # the slot set entry a rider's hit runs (0x122e64: 0x222970 reads +0xFC's set, entry 1)
F_HITS = 0x20
M_NONE, M_MESH, M_BOX, M_BODY = 0, 1, 2, 3
THIN = tricky_race.THIN     # cm: a trigger's least half extent / reach (Tricky's position test, IR 1.6)
SOLID_MARGIN = tricky_race.SOLID_MARGIN


def _reset_zone(arg):
    """OG's code 15 by its argument (0x19c0b0, 0x19c170)."""
    if arg == 69:
        return 'disable_reset'
    return 'reset_zone_end' if arg == 0 else 'reset_zone_start'


# OG AI path event code -> (IR event name or a function of the argument, the argument's conversion or None)
MAP_AI = {14: ('jump', tricky_race._jump_arg),
          15: (_reset_zone, lambda a: 0),
          16: ('speed_zone', None),
          19: ('fork', lambda a: 0)}
MAP_LINE = {FINISH: ('finish', lambda a: 0),
            19: ('fork', lambda a: 0)}
# What is known of the codes left out (OG.md 14.2); a code not here is listed as unread
KNOWN_LINE = {1: 'a music cue', 2: 'a music cue', 3: 'a music cue', 4: 'a music cue', 5: 'a music cue',
              6: 'a music cue', 7: 'a music cue', 8: 'a music cue', 9: 'a music cue (0x107920 -> 0x228138)',
              11: 'a speech cue (0x1079e4 -> 0x1f30f0)', 22: 'read only in the warm-up\'s branch (0x1077d0)',
              LAP_MARKER: 'a lap marker off Megaplex: OG counts no laps there (0x1054d8)'}
GATE_SPAN = tricky_race.GATE_SPAN


def _bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def _h(x):
    return '%08x' % _bits(x)


def _events(evs, table, where, dropped):
    out = []
    for code, arg, a, b in evs:
        if code not in table:
            dropped[(where, code)] += 1
            continue
        name, conv = table[code]
        out.append([name(arg) if callable(name) else name, conv(arg) if conv else arg, _h(a), _h(b)])
    return out


def _path(p):
    return {'start': [_h(x) for x in p['pos']], 'nodes': [[_h(x) for x in n] for n in p['points']]}


def checkpoints(lines):
    """OG's code-12 events as SSX 3's checkpoints, in the game's order (the distance left falling): [{distance_left,
    time_bonus}] and the gates whose parallel lines' arguments differ. A gate on parallel lines within GATE_SPAN is one
    checkpoint (Tricky's rule, race.time_gates): the greatest distance left, the largest argument."""
    gates = []
    for k, p in enumerate(lines):
        base = ogaip.line_distance(p)
        for code, arg, a, _ in p['events']:
            if code == CHECKPOINT:
                gates.append((base - a, arg, k))
    gates.sort(key=lambda g: -g[0])
    groups = []
    for g in gates:
        if groups and groups[-1][-1][0] - g[0] <= GATE_SPAN:
            groups[-1].append(g)
        else:
            groups.append([g])
    out, mixed = [], []
    for grp in groups:
        top = max(g[0] for g in grp)
        out.append({'distance_left': _h(top), 'time_bonus': max(g[1] for g in grp)})
        if len(set(g[1] for g in grp)) > 1:
            mixed.append((top, sorted(set(g[1] for g in grp), reverse=True)))
    return out, mixed


def _effects(fx):
    """Each effect's record types (u16 type, u16 size: OG.md 13.6)."""
    out = []
    for n, off in fx['effect_index']:
        types, p = [], off
        for _ in range(n):
            t, size = struct.unpack_from('<HH', fx['stream'], p)
            types.append(t)
            p += size
        out.append(types)
    return out


def reset_volumes(up, fx, models, instances, names, prov):
    """The reset objects (see the module's note) as IR reset volumes, Tricky's position test (IR 1.2 / 1.6): a mesh
    object's triangles through its instance matrix with a reach (THIN for a trigger, SOLID_MARGIN for a solid one), a
    box object's .wdr mesh boxes (@p models: wdr.read) through the matrix, a sphere-body object's world box (0xD0);
    boxes grow by SOLID_MARGIN when solid and are at least THIN when a trigger.
    @p instances: [(cell, index, decoded instance)]. @return (volumes, Counter of the reset objects' names)"""
    fxs = _effects(fx)
    reset_fx = {k for k, types in enumerate(fxs) if RESET_EFFECT in types}
    out, names_c = [], Counter()
    for cell, k, ins in instances:
        if not ins['flags'] & F_HITS or ins['method'] == M_NONE:
            continue
        slots = fx['slots'][ins['slots']] if 0 <= ins['slots'] < len(fx['slots']) else ()
        if len(slots) <= HIT_SLOT or slots[HIT_SLOT] not in reset_fx:
            continue                # the hit runs slot 1 only (0x10f6cc -> 0x122e10 -> 0x222970(.., 1))
        solid = bool(ins['flags'] & 0x80)
        src = 'og:%s.WDF:cell:%d:instance:%d' % (up, cell, k)
        nm = names.get((cell, k)) or ''
        names_c[nm.rstrip('0123456789').rstrip('_') or 'instance'] += 1
        m = list(ins['matrix'])
        if ins['method'] == M_MESH and 0 <= ins['cmodel'] < len(fx['cmodels']) and fx['cmodels'][ins['cmodel']]:
            v = tricky_race._mesh_volume(up, k, fx['cmodels'][ins['cmodel']], m, SOLID_MARGIN if solid else THIN)
            v['source'] = src
            out.append(v)
            prov.setdefault('race_reset_volumes', []).append({'id': src, 'src': {
                'name': nm, 'solid': solid, 'method': ins['method'], 'tris': len(v['tris'])}})
            continue
        if ins['method'] == M_BOX and 0 <= ins['model'] < len(models) and models[ins['model']]['meshes']:
            rows = [m[0:3], m[4:7], m[8:11]]
            for r in models[ins['model']]['meshes']:       # 0x21f3f4: each mesh record's box, model space
                lo, hi = r['box'][0:3], r['box'][3:6]
                mid = [(lo[i] + hi[i]) / 2 for i in range(3)]
                half = [(hi[i] - lo[i]) / 2 + (SOLID_MARGIN if solid else 0.0) for i in range(3)]
                if not solid:
                    half = [max(x, THIN) for x in half]
                out.append({'centre': [_h(m[12 + j] + sum(mid[i] * rows[i][j] for i in range(3))) for j in range(3)],
                            'axes': [[_h(rows[i][j] * half[i]) for j in range(3)] for i in range(3)],
                            'delay': '00000000', 'source': src})
                prov.setdefault('race_reset_volumes', []).append({'id': src, 'src': {
                    'name': nm, 'solid': solid, 'method': ins['method']}})
            continue
        lo, hi = ins['min'], ins['max']
        half = [(hi[i] - lo[i]) / 2 + (SOLID_MARGIN if solid else 0.0) for i in range(3)]
        if not solid:
            half = [max(x, THIN) for x in half]
        out.append({'centre': [_h((lo[i] + hi[i]) / 2) for i in range(3)],
                    'axes': [[_h(half[i] if j == i else 0.0) for j in range(3)] for i in range(3)],
                    'delay': '00000000', 'source': src})
        prov.setdefault('race_reset_volumes', []).append({'id': src, 'src': {
            'name': nm, 'solid': solid, 'method': ins['method']}})
    return out, names_c


def build(up, course, a, fx, models, instances, names, starts, unsupported, prov):
    """The race chunk for track @p up (course index @p course) from the decoded .aip @p a (ogaip.read), the .wfx @p fx
    (wfx.read), the .wdr models @p models (wdr.read) and the instances (cell, index, decoded); sets each start's
    ai_path / track_path. @return (the race chunk, the lap gate behaviour or None, the reset objects' names)"""
    dropped = Counter()
    ai = []
    for k, p in enumerate(a['ai']):
        if p['word'] > 100:
            raise ValueError('og:%s.AIP:ai:%d: weight %d over 100' % (up, k, p['word']))
        ai.append(dict(_path(p), events=_events(p['events'], MAP_AI, 'ai', dropped), reset=1, weight=p['word']))
        prov.setdefault('race_ai_paths', []).append({'id': 'og:%s.AIP:ai:%d' % (up, k)})
    track = []
    for k, p in enumerate(a['lines']):
        track.append(dict(_path(p), events=_events(p['events'], MAP_LINE, 'line', dropped),
                          distance_left=_h(ogaip.line_distance(p))))
        prov.setdefault('race_track_paths', []).append({'id': 'og:%s.AIP:line:%d' % (up, k)})
    marks = [ogaip.line_distance(p) - e[2] for p in a['lines'] for e in p['events'] if e[0] == LAP_MARKER]
    lapped = bool(marks) and course == MEGAPLEX
    for (where, code), n in sorted(dropped.items()):
        if where == 'line' and (code == CHECKPOINT or code == LAP_MARKER and lapped):
            continue                # mapped below: the checkpoints, the lap gate
        what = KNOWN_LINE.get(code, 'not read') if where == 'line' else 'not read'
        unsupported.append({'source': 'og:%s.AIP:%s-event:%d' % (up, where, code),
                            'what': '%d %s event(s) of OG code %d: %s (OG.md 14.2)' % (
                                n, 'AI path' if where == 'ai' else 'race-line', code, what)})
    if not 0 <= a['extra'] < len(track):
        raise ValueError('og:%s.AIP: the start race line %d of %d' % (up, a['extra'], len(track)))
    for st in starts:
        lane = st['index'] if st['kind'] == 'lane' else 0
        st['ai_path'] = a['starts'][lane]
        st['track_path'] = a['extra']           # 0x19c374: every rider starts on the header's race line
    tricky_race.extend_dead_ends(up, ai, track, prov, unsupported, source='og:%s.AIP:ai:%d')
    volumes, kinds = reset_volumes(up, fx, models, instances, names, prov)
    held = [k for k, v in enumerate(volumes) if any(tricky_race._inside(v, st['pos']) for st in starts)]
    for k in held:
        unsupported.append({'source': volumes[k]['source'], 'what': 'a reset object around the start positions: '
                            'left out (a rider starts in it)'})
    keep = [k for k in range(len(volumes)) if k not in held]
    if held:
        prov['race_reset_volumes'] = [prov['race_reset_volumes'][k] for k in keep]
    volumes = [volumes[k] for k in keep]
    cps, mixed = checkpoints(a['lines'])
    for left, args in mixed:
        unsupported.append({'source': 'og:%s.AIP:line-event:%d' % (up, CHECKPOINT), 'what': 'the checkpoint %.0f cm '
                            'from the finish has arguments %s on parallel lines: the largest kept' % (left, args)})
    if len(cps) > 6:
        raise ValueError('og:%s.AIP: %d checkpoints, SSX 3 keeps 6' % (up, len(cps)))
    lap = None
    if lapped:
        lap = {'kind': 'lap_gate', 'passes': LAPS, 'marker_left': _h(min(marks)),
               'source': 'og:%s:elf:0x1054d8' % SERIAL}
    return {'ai_paths': ai, 'track_paths': track, 'checkpoints': cps, 'reset_volumes': volumes,
            'rules': {'laps': 1}}, lap, kinds
