"""SSX (2000)'s race and AI paths `<track>.aip`: a reader and a byte-identical writer (notes/tracks/OG.md section 6).

Little-endian; closes exactly on all 9 tracks:

    u32 race lines, u32 AI paths, u32 (0; 4 on Untracked)
    u32[8] the start list: an AI path index per start lane (8 lanes on every track)
    paths: the race lines, then the AI paths, each
        u32 / f32 word: on a race line the f32 distance (cm) from its start to the finish along the line
                       (line k's word = line k-1's word - line k-1's length on the main line); on an AI path a u32
                       (50, 100, ...), Tricky's AI path parameter [I]
        u32 points, u32 events, f32[3] start, f32[6] box (min, max)
        points x f32[4]: a unit direction and a length (cm), Tricky's form
        events x (i32 type, i32 value, f32 from, f32 to): distances along the path (cm)
Unlike Tricky's .aip (a 0x0A0A0A0A header, two groups, 7 parameters per path) the two kinds share one record.
Standard library only.
"""
import struct

LANES = 8


class AipError(ValueError):
    pass


def read(data):
    n_line, n_ai, extra = struct.unpack_from('<3I', data, 0)
    starts = list(struct.unpack_from('<%dI' % LANES, data, 12))
    p, paths = 12 + 4 * LANES, []
    for k in range(n_line + n_ai):
        if p + 48 > len(data):
            raise AipError('path %d starts past the file' % k)
        word, npt, nev = struct.unpack_from('<III', data, p)
        pos = struct.unpack_from('<3f', data, p + 12)
        box = struct.unpack_from('<6f', data, p + 24)
        q = p + 48
        if q + 16 * (npt + nev) > len(data):
            raise AipError('path %d runs past the file' % k)
        pts = [struct.unpack_from('<4f', data, q + 16 * i) for i in range(npt)]
        q += 16 * npt
        evs = [struct.unpack_from('<iiff', data, q + 16 * i) for i in range(nev)]
        paths.append({'word': word, 'pos': pos, 'box': box, 'points': pts, 'events': evs})
        p = q + 16 * nev
    if p != len(data):
        raise AipError('the paths end at %d, the file at %d' % (p, len(data)))
    if any(s >= n_ai for s in starts):
        raise AipError('a start lane names AI path %d of %d' % (max(starts), n_ai))
    return {'n_line': n_line, 'n_ai': n_ai, 'extra': extra, 'starts': starts,
            'lines': paths[:n_line], 'ai': paths[n_line:]}


def write(a):
    out = bytearray(struct.pack('<3I', len(a['lines']), len(a['ai']), a['extra']))
    out += struct.pack('<%dI' % LANES, *a['starts'])
    for p in a['lines'] + a['ai']:
        out += struct.pack('<III', p['word'], len(p['points']), len(p['events']))
        out += struct.pack('<3f6f', *p['pos'], *p['box'])
        for v in p['points']:
            out += struct.pack('<4f', *v)
        for e in p['events']:
            out += struct.pack('<iiff', *e)
    return bytes(out)


def line_distance(path):
    return struct.unpack('<f', struct.pack('<I', path['word']))[0]


def lanes(a):
    """[(lane, AI path index, start position, first direction)] for the 8 lanes."""
    out = []
    for lane, k in enumerate(a['starts']):
        p = a['ai'][k]
        d = p['points'][0][:3] if p['points'] else (1.0, 0.0, 0.0)
        out.append((lane, k, p['pos'], d))
    return out
