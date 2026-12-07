#!/usr/bin/env python3
"""Track import T7 (first slice): SSX (2000) -> the Track IR: terrain, images, light pages, sky images, the starts.

    python3 -I tools/tracks/importers/og/importer.py (--image BIN_OR_ISO | --disc DIR) [--track SNOW] COMMAND
        info              the track's members, the .wdx tables, the chunks, the lanes
        survey            every track: the round trips, the counts and the surface values in use
        check             every round trip and claim notes/tracks/OG.md tags "check", on the disc; exits 1 on a failure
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
import ogsurfaces  # noqa: E402
import shps  # noqa: E402
import wdf  # noqa: E402
import wdx  # noqa: E402
import refpack  # noqa: E402
import ssh  # noqa: E402

IMPORTER_VERSION = 1            # 1: the first slice (round T7A): terrain, light pages, sky images, the starts
SERIAL, VER = 'SLUS_200.95', '1.00'
LM_PAGE, LM_INSET = 128, 0.5    # light pages are 128 x 128; the rectangle is inset by half a texel (OG.md 5.3)
LANES_USED = 6                  # SSX 3 races 6 riders: lanes 0-5 of the start list's 8 (OG.md 6)

# BIG name: (member base, slug, engine name, title). Titles are SLUS_200.95's track table (0x2af6c0..), but
# Warmup's, which that table lacks (OG.md 2).
TRACKS = {
    'ALOHA': ('aloha_ice_jam', 'og-aloha-ice-jam', 'OG_ALOHA', 'Aloha Ice Jam'),
    'ELYSIUM': ('elysium_alps', 'og-elysium-alps', 'OG_ELYSIUM', 'Elysium Alps'),
    'MEGAPLEX': ('tokyo_megaplex', 'og-tokyo-megaplex', 'OG_MEGAPLEX', 'Tokyo Megaplex'),
    'MERQUERY': ('merquery_city', 'og-merquery-city', 'OG_MERQUERY', 'Merquery City'),
    'MESA': ('mesablanca', 'og-mesablanca', 'OG_MESA', 'Mesa Blanca'),
    'PIPE': ('pipedream', 'og-pipedream', 'OG_PIPE', 'Pipe Dream'),
    'SNOW': ('snowdream', 'og-snowdream', 'OG_SNOW', 'Snow Dream'),
    'UNTRACK': ('untracked', 'og-untracked', 'OG_UNTRACK', 'Untracked'),
    'WARMUP': ('warmup', 'og-warmup', 'OG_WARMUP', 'Warmup'),
}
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
        self.path = 'DATA/MODELS/%s.BIG' % name
        self.big = disc.read(self.path)
        digest = hashlib.sha256(self.big).hexdigest()
        self.revision_known = KNOWN.get(self.path) == digest
        if not self.revision_known and not any_revision:
            raise ImportError_('%s: sha256 %s is an unsupported revision' % (self.path, digest))
        self.files = {n.split('/')[-1]: refpack.unpack(raw) for n, raw in bigf.members(self.big).items()}
        self.origin_members = [{'path': self.path, 'sha256': digest}]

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


def build(track):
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
        reset_like += p['surface'] == 0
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
        flags = irmod.PF_COLLIDE if collide else irmod.PF_NO_COLLISION
        out.patches.append(tuple([v for c in p['coef'] for v in c[:3]] + [v for c in p['uv'] for v in c[:2]] + lm
                                 + [tex_base['.ssh'] + tex, tex_base['l.ssh'] + p['lightmap'], -1, surf, flags,
                                    irmod.MODES_ALL]))
        m = w['materials'][p['material']]
        out.provenance['patches'].append({'id': sid, 'src': {
            'surface': p['surface'], 'material': p['material'], 'material_flags': m[0], 'material_u2': m[2],
            'texture': tex, 'lightmap': p['lightmap'], 'shine': -1}})
    if reset_like:
        unsupported.append({'source': 'og:%s.WDF:surface:0' % up,
                            'what': '%d patches of surface 0 (Tricky: Reset): imported as snow with no reset; OG\'s '
                                    'reset not yet read in SLUS_200.95' % reset_like})
    for what, n in (('instances', 'n_inst'), ('lights', 'n_light'), ('spline segments', 'n_seg')):
        total = sum(c[n] for _, c in wdf.chunks(data, w))
        if total:
            unsupported.append({'source': 'og:%s.WDF:%s' % (up, what.replace(' ', '_')),
                                'what': '%d %s: not imported in the first slice (T7 objects)' % (total, what)})
    for member in ('.wdr', '.wds', '.wfx', '.map', '_sky.mdr'):
        unsupported.append({'source': 'og:%s%s' % (track.base, member.upper()),
                            'what': 'not read in the first slice (%d bytes)' % len(track.member(member))})
    unsupported.append({'source': 'og:%s.WDX:materials' % up,
                        'what': '%d materials: patches use their texture only (flags, u2, colour in provenance)'
                                % len(w['materials'])})

    n_sky = counts['_sky.ssh']
    out.sky = {'textures': list(range(tex_base['_sky.ssh'], tex_base['_sky.ssh'] + n_sky)), 'materials': [],
               'geometry': 'none'}

    a = ogaip.read(track.member('.aip'))
    lanes = ogaip.lanes(a)[:LANES_USED]
    for kind, lane, path, pos, d in [('freeride',) + lanes[0]] + [('lane',) + ln for ln in lanes]:
        out.starts.append({'kind': kind, 'index': lane, 'pos': list(pos), 'dir': list(d)})
        out.provenance['starts'].append({'id': 'og:%s.AIP:ai:%d:start' % (up, path), 'src': {'id': path}})
    unsupported.append({'source': 'og:%s.AIP' % up,
                        'what': '%d race lines, %d AI paths and lanes 6-7: not imported in the first slice (T7 race)'
                                % (len(a['lines']), len(a['ai']))})
    if not track.revision_known:
        unsupported.append({'source': 'og:%s' % track.path, 'what': 'an unknown disc revision (--any-revision)'})
    out.manifest = {
        'slug': track.slug, 'engine': track.engine, 'title': track.title,
        'origin': {'game': 'og', 'serial': track.serial, 'ver': track.ver,
                   'members': sorted(track.origin_members, key=lambda m: m['path'])},
        'importer': {'name': 'og', 'version': IMPORTER_VERSION},
        'license': 'user-disc-derived',
        'event': {'kind': 'race', 'modes': ['freeride']},
        'event_scripts': 'none',
        'peak': 0,
        'unsupported': unsupported,
    }
    return out


def _eval(coef, s, t):
    return [sum(coef[4 * a + k][j] * t ** (3 - a) * s ** (3 - k) for a in range(4) for k in range(4))
            for j in range(3)]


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
    return fails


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
            ir_ = build(track)
            h = irmod.write(ir_, args.out)
            print('IR written to %s, hash %s: %d patches, %d textures, %d starts'
                  % (args.out, h, len(ir_.patches), len(ir_.textures), len(ir_.starts)))
    except (ImportError_, discmod.DiscError, bigf.BigfError, wdx.WdxError, wdf.WdfError, ogaip.AipError,
            shps.ShpsError, ssh.SshError, refpack.RefPackError, ogsurfaces.SurfaceError) as e:
        print('error: %s' % e, file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
