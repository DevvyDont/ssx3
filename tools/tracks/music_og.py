#!/usr/bin/env python3
"""music_og.py: SSX (2000)'s interactive songs (Pathfinder maps, PFDx version 1) as SSX 3 songs (version 4).

Round MO (docs: the round's DESIGN.md). Reads the player's own SSX (2000) files, read only, and writes, per song, an
SSX 3 map (<NAME>.MPF), the stream (<NAME>.MUS: the same EA-XA patches, each moved to a 128-byte boundary and its
render tag rewritten; no re-encoding) and music.inf rows for the pack (pc/packmusic.cpp reads them). Everything
written is the player's game data: write it to scratch or the player's pack folder, never to git.

    python3 -I tools/tracks/music_og.py --big <SSX DATA/AUDIO/MUSIC.BIG> --inf <SSX DATA/CONFIG/MUSIC.INF>
        --out <dir> [--song Slaybreak ...] [--gate intro|main]
    python3 -I tools/tracks/music_og.py --check <an SSX (2000) .mpf or a converted .MPF> ...
    python3 -I tools/tracks/music_og.py --selftest

The version 1 map (SSX (2000)'s player in SLUS_200.95: open 0x227b10, advance 0x227878, jump 0x227da8, queue 0x228138;
big-endian):
    0x00 'PFDx', u8 1 (0: every node's repeat count is 1), u8 start node, u8 node count, u8 events per group (128),
    3 unused bytes, u8 group count; nodes of 28 bytes: u8 group, u8 branch count (0-8; 0: the song ends after the
    node), u8 repeat count (the node plays that many times before a branch is taken), u8 0xFF, 8 branches (s8 lo,
    s8 hi, u8 node; only the first <count> are read); the event table u8[group][event] (the node event <event> goes
    to from a node of <group>); u32 per node: the byte offset of its SCHl patch in the stream.
    The player picks the first branch whose range holds the selector (0-99; no nearest fallback: none -> the node
    again). An event (queued: taken at the node's end; jumped: at once) goes to the event table's node.
SSX 3's version 4 map: music_convert.py's docstring (the writer below lays it out the same way).

The conversion: SSX (2000)'s nodes keep their numbers as sample nodes; a node played N times becomes N chained
copies; each branch list is rebuilt over SSX 3's selector byte 0-127 in SSX (2000)'s own units: the driver
(pc/packmusic.cpp music_ramp) writes SSX (2000)'s own level, 0-99 (80 at a song's start, then the race place: the
leader 99), as SSX (2000) passes it to its player (0x2280e8); a value above 99 (never the driver's: SSX 3's own
one-update writes at a song's start) plays as 99. Every selector so reaches the branch SSX (2000) would take, the node
itself where none matches. (Round MO rebuilt them for SSX 3's time ramp, 127 = SSX (2000)'s 99; the driver writes
0-99 since round MI2, so the leader's 99 played as SSX (2000)'s 77 and the top variants never played: round MI4.) A
last node (no branch) goes to an exit node (no branch: the voice ends). One part entry (type 0) that every sample node names, one exit.
The events (ssx2000_events): 36 (the opening) the song's start (SSX (2000)'s event 0, as its race start plays it);
0, 37, 12 the same start (--gate intro: SSX (2000) restarts it there on Mesa Blanca's start line) or its event 1
(--gate main: the authored main-part entry); 9 (the last zone before the finish) its event 8 (its final-stretch
markers); 10, 11, 18 its event 9 (its results: the ending); 19 SSX 3's fade.
"""
import argparse
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from music_convert import Source, big_dir, big_read, disc_source, read_inf, parse_v4  # noqa: E402

V4_MAGIC = b"xDFP\x04\x00\xb0\x08"
NEVENTS = 44                    # SSX 3's maps: events 0..43 (cSongInstance::SendMusicEvent posts the state's number)
VOICE0 = 0xF1000001             # an item's voice mask, as SSX 3's maps write it: every class, group 1, voice 0
A_WAIT, A_BRANCH, A_RAMP = 2, 4, 6
DIRECT = 0xFF << 16             # a branch item's data: the node number itself (not a group's n-th part)
MAX_MAP = 25600                 # cMusicSys's map buffer (src/sound/bankmonitor.cpp)
OG_TOP = 99                     # SSX (2000)'s selector: 99 - (place - 1) * 99 / (riders - 1) (0x1f85a0), 80 at start
V4_TOP = 127                    # SSX 3's selector byte (PATH_setVolume: 0-127)

# Title and performer per song, from SSX (2000)'s own credits (the player's disc: DATA/LANG/AMERICAN.LOC, the same
# text in SLUS_200.95's credits block); the key is the map's name. Slaybreak and Pipedream have no credit of their own
# (DESIGN.md 5): their title is music.inf's section name and the artist is left empty. The menu song (zLHB, LHB's
# "If You Pass Me On The Dancefloor...") is not an event song and is not converted.
CREDITS = {
    "zdowntim": ("Downtime", "John Morgan"),
    "zshake": ("Shake What Yo' Mama Gave Ya", "Skank"),
    "zsuperwoman": ("Superwoman", "Rasmus"),
    "zvengance": ("Vengeance of the 4/4 Beat", "Rasmus"),
    "zchartrp": ("Chartertrip", "Rasmus"),
    "zpeaktime": ("Peaktime", "Rasmus"),
    "zginsin": ("Gin and Sin", "John Morgan"),
    "zpunkshock": ("Punk Shock", "Rasmus"),
    "ztopbomb": ("Top Bomb", "John Morgan"),
    "zsurprize": ("Suprize Packidge (Remix)", "Mix Master Mike"),
    "zsymphony": ("Finished Symphony", "Hybrid"),
    "zdroptop": ("Drop Top Caddy", "Aphrodite and Mickey Finn"),
    "zslayboarder": ("Slayboarder", "Mix Master Mike and Rahzel"),
    "zdreamers": ("Dreamers of the Dreams (Chesty Cough Mix)", "Politika"),
    "zsongfordot": ("Song for Dot", "Space Raiders"),
}
MENU_MAPS = {"zlhb"}


def parse_v1(d):
    """A version 1 map: header fields, nodes (group, repeat, branches), the event table and the patch offsets."""
    if d[:4] != b"PFDx":
        raise ValueError("not a version 1 map")
    nn, width, ng = d[6], d[7], d[11]
    m = dict(version=d[4], start=d[5], nn=nn, width=width, ng=ng)
    nodes = []
    for i in range(nn):
        r = d[12 + 28 * i:12 + 28 * i + 28]
        if len(r) < 28:
            raise ValueError("node %d past the end" % i)
        if r[1] > 8:
            raise ValueError("node %d: %d branches (8 at most)" % (i, r[1]))
        br = [struct.unpack_from(">bbB", r, 4 + 3 * k) for k in range(r[1])]
        nodes.append(dict(group=r[0], repeat=(r[2] if m["version"] else 1), br=br))
    et = 12 + 28 * nn
    m["etab"] = [list(d[et + g * width:et + (g + 1) * width]) for g in range(ng)]
    st = et + ng * width
    m["offsets"] = list(struct.unpack_from(">%dI" % nn, d, st))
    m["end"] = st + 4 * nn
    m["nodes"] = nodes
    for i, n in enumerate(nodes):
        if n["group"] >= ng:
            raise ValueError("node %d: group %d of %d" % (i, n["group"], ng))
        for lo, hi, t in n["br"]:
            if t >= nn:
                raise ValueError("node %d: branch to node %d of %d" % (i, t, nn))
    return m


def reachable(m, roots):
    seen, todo = set(), list(roots)
    while todo:
        n = todo.pop()
        if n in seen:
            continue
        seen.add(n)
        todo += [t for _, _, t in m["nodes"][n]["br"]]
    return seen


def og_events(m, events=10):
    """SSX (2000)'s events 0..events-1 as nodes. The table is per group; on every node the events can reach the
    targets must not depend on the group (checked: then one direct branch per event serves)."""
    first = [m["etab"][0][e] for e in range(events)]
    live = reachable(m, set(first) | {m["start"]})
    for g in sorted({m["nodes"][n]["group"] for n in live}):
        for e in range(events):
            if m["etab"][g][e] != first[e]:
                raise ValueError("event %d: group %d goes to node %d, group 0 to %d" % (e, g, m["etab"][g][e],
                                                                                      first[e]))
    return first, live


def og_choice(branches, sel):
    """SSX (2000)'s pick (0x227878): the first branch whose range holds the selector, or None."""
    for lo, hi, t in branches:
        if lo <= sel <= hi:
            return t
    return None


def v4_branches(branches, self_node, remap):
    """SSX (2000)'s branch list over SSX 3's selector byte 0-127 in SSX (2000)'s units (selector s plays as SSX
    (2000)'s min(s, 99): the driver writes SSX (2000)'s own level): contiguous (lo, hi, node) ranges; where no branch
    matches, SSX (2000) plays the node again (self_node)."""
    out = []
    for s in range(V4_TOP + 1):
        og = min(s, OG_TOP)
        t = og_choice(branches, og)
        t = self_node if t is None else remap(t)
        if out and out[-1][2] == t:
            out[-1][1] = s
        else:
            out.append([s, s, t])
    return [tuple(x) for x in out]


def ssx2000_events(ev, gate="intro"):
    """SSX 3's music events as item lists over SSX (2000)'s events @p ev (nodes 0-9). See the module docstring."""
    def branch(node):
        return [(A_BRANCH, DIRECT | (node & 0xFFFF))]

    items = {k: [] for k in range(NEVENTS)}
    items[36] = branch(ev[0])
    for k in (0, 37, 12):
        items[k] = branch(ev[1] if gate == "main" else ev[0])
    items[9] = branch(ev[8])
    for k in (10, 11, 18):
        items[k] = branch(ev[9])
    items[19] = [(A_RAMP, 3000 << 16 | 1 << 8 | 0), (A_WAIT, 3100), (A_BRANCH, 1 << 24)]
    return items


def write_v4(nodes, items, nsections, samples):
    """A version 4 map: @p nodes as (type, group, w4 branch-less, w8, branches), @p items {event: [(action, data)]},
    @p samples [(offset / 128, ms)]; one track, no remap lists, no variables."""
    recs = []
    for t, group, unit, beats, w8, br in nodes:
        w0 = (t & 0xFFFF) | (group & 0x3F) << 21
        w4 = len(br) << 12 | unit << 20 | beats << 24
        recs.append(struct.pack("<IIII", w0, w4, w8, 0) + b"".join(struct.pack("<bbh", *b) for b in br))
    nn = len(recs)
    o = (0x20 + 2 * nn + 3) & ~3
    offs, body = [], b""
    for rec in recs:
        offs.append((o + len(body)) // 4)
        body += rec
    if offs[-1] > 0xFFFF:
        raise ValueError("map too large for 16-bit node offsets")
    hdr = bytearray(0x20)
    hdr[0:8] = V4_MAGIC
    hdr[0xC], hdr[0xD], hdr[0xE], hdr[0xF], hdr[0x10], hdr[0x11] = 0, 1, nsections, NEVENTS, 0, 0
    struct.pack_into("<H", hdr, 0x12, nn)
    out = bytearray(hdr) + struct.pack("<%dH" % nn, *offs)
    out += b"\0" * (((len(out) + 3) & ~3) - len(out))
    out += body
    evo = len(out) + ((NEVENTS * 2 + 3) & ~3)
    ev_bytes, ev_offs = b"", []
    for k in range(NEVENTS):
        ev_offs.append((evo + len(ev_bytes)) // 4)
        eh = bytearray(16)
        struct.pack_into("<HH", eh, 0xC, k, len(items[k]))
        ev_bytes += bytes(eh) + b"".join(struct.pack("<IIBBHI", VOICE0, 0, 0, a, 0, d & 0xFFFFFFFF)
                                         for a, d in items[k])
    out += struct.pack("<%dH" % NEVENTS, *ev_offs)
    out += b"\0" * (evo - len(out))
    out += ev_bytes
    out += struct.pack("<I", (len(out) + 4) // 4)                 # the remap table: no lists, its end offset
    tstart = len(out) + 8
    samp = b"".join(struct.pack("<II", o128, ms) for o128, ms in samples)
    out += struct.pack("<II", tstart // 4, (tstart + len(samp)) // 4) + samp
    return bytes(out)


def convert_map(d, patches, gate="intro"):
    """A version 1 map's bytes and its stream's rewritten patches {old offset: (offset / 128, ms)} -> (version 4 map
    bytes, info)."""
    m = parse_v1(d)
    ev, live = og_events(m)
    nodes = m["nodes"]
    nn = len(nodes)
    order = sorted(set(m["offsets"]))
    for o in order:
        if o not in patches:
            raise ValueError("a node's patch at byte %d is not a patch of the stream" % o)
    sample_ix = {o: k for k, o in enumerate(order)}
    # repeat copies after the original nodes, then the part entry and the exit
    copies, nxt = {}, nn
    for i, n in enumerate(nodes):
        if n["repeat"] > 1:
            copies[i] = list(range(nxt, nxt + n["repeat"] - 1))
            nxt += n["repeat"] - 1
    entry, exit_ = nxt, nxt + 1
    out = [None] * (nxt + 2)
    self_loops = 0
    for i, n in enumerate(nodes):
        chain = [i] + copies.get(i, [])
        last = chain[-1]
        if n["br"]:
            br = v4_branches(n["br"], last, lambda t: t)
            self_loops += sum(1 for lo, hi, t in br if t == last and i in live)
        else:
            br = [(0, V4_TOP, exit_)]
        typ = sample_ix[m["offsets"][i]] + 1
        w8 = 4 << 4 | entry << 20                                  # subdivision 4, the part entry
        for a, b in zip(chain, chain[1:]):
            out[a] = (typ, n["group"] + 1, 1, 4, w8, [(0, V4_TOP, b)])
        out[last] = (typ, n["group"] + 1, 1, 4, w8, br)
    out[entry] = (0, 1, 1, 1, 0, [(0, V4_TOP, ev[0])])
    out[exit_] = (-1, 1, 1, 1, 1 << 20, [])
    items = ssx2000_events(ev, gate)
    v4 = write_v4(out, items, m["ng"] + 1, [patches[o] for o in order])
    info = dict(nodes=len(out), og_nodes=nn, live=len(live), copies=sum(len(c) for c in copies.values()),
                samples=len(order), groups=m["ng"], size=len(v4), events=ev, self_loops=self_loops)
    return v4, info


# --- the stream: EA SCHl patches (SCHl, SCCl, SCDl..., SCEl; sizes little-endian)

def pt_tags(d, o, end):
    """The PT header's tags from @p o ('PT\\0\\0'): [(tag, value offset, length)]."""
    if d[o:o + 2] != b"PT":
        raise ValueError("no PT header at byte %d" % o)
    i, out = o + 4, []
    while i < end:
        t = d[i]
        i += 1
        if t in (0xFF, 0xFE):
            break
        if t in (0xFC, 0xFD):
            continue
        n = d[i]
        out.append((t, i + 1, n))
        i += 1 + n
    return out


def walk_patches(d):
    """[(offset, end, header offset, header end)] of every patch of a stream."""
    out, i, cur = [], 0, None
    while i + 8 <= len(d):
        tag = d[i:i + 4]
        size = struct.unpack_from("<I", d, i + 4)[0]
        if tag == b"\0\0\0\0" or size == 0:
            i += 4
            continue
        if tag == b"SCHl":
            cur = [i, None, i + 8, i + size]
        elif tag == b"SCEl":
            if cur is None:
                raise ValueError("SCEl without SCHl at byte %d" % i)
            cur[1] = i + size
            out.append(tuple(cur))
            cur = None
        elif tag not in (b"SCCl", b"SCDl"):
            raise ValueError("unknown chunk %r at byte %d" % (tag, i))
        i += size
    if cur is not None:
        raise ValueError("a patch without SCEl at byte %d" % cur[0])
    return out


def convert_stream(d):
    """SSX (2000)'s stream -> (SSX 3's stream, {old offset: (new offset / 128, ms)}). Each patch is copied whole to
    the next 128-byte boundary (SSX 3's sample table counts 128-byte units); the render tag 0xA1 = 2 (SSX (2000)'s
    0x229c00: render mode 4, the CPU mixer) becomes 0x8C = 4 in place (SSX 3's and Tricky's tag for mode 4; SSX 3
    ignores 0xA1 and would take its default 8). The audio is untouched."""
    out, table = bytearray(), {}
    for start, end, ho, he in walk_patches(d):
        p = bytearray(d[start:end])
        tags = pt_tags(d, ho, he)
        tv = {t: int.from_bytes(d[vo:vo + n], "big") for t, vo, n in tags}
        if tv.get(0xA0) != 10:
            raise ValueError("patch at byte %d: codec %s (EA-XA, 10, expected)" % (start, tv.get(0xA0)))
        if 0x8C not in tv:
            a1 = [(vo, n) for t, vo, n in tags if t == 0xA1]
            if not a1 or a1[0][1] != 1 or tv[0xA1] != 2:
                raise ValueError("patch at byte %d: no render tag 0xA1 = 2 to rewrite" % start)
            vo = a1[0][0] - start
            p[vo - 2:vo + 1] = b"\x8c\x01\x04"
        rate, frames = tv.get(0x84, 22050), tv.get(0x85, 0)
        table[start] = (len(out) // 128, frames * 1000 // rate)
        out += p
        out += b"\0" * (-len(out) % 128)
    return bytes(out), table


def check_converted(v4, stream):
    """A converted song: the map parses as version 4, fits the buffer, every sample starts a patch, every branch
    target exists."""
    m = parse_v4(v4)
    bad = [k for k, (o, _) in enumerate(m["samples"]) if stream[o * 128:o * 128 + 4] != b"SCHl"]
    if bad:
        raise ValueError("%d samples do not start a patch" % len(bad))
    nn = len(m["nodes"])
    for i, n in enumerate(m["nodes"]):
        if n["type"] > len(m["samples"]):
            raise ValueError("node %d: sample %d of %d" % (i, n["type"], len(m["samples"])))
        if any(not 0 <= t < nn for _, _, t in n["br"]):
            raise ValueError("node %d: a branch past the nodes" % i)
    if len(v4) > MAX_MAP:
        raise ValueError("map of %d bytes > %d" % (len(v4), MAX_MAP))
    return m


def song_name(prefix, base):
    """SSX 3's song name: the prefix and the map's name without SSX (2000)'s leading z, 10 characters at most."""
    b = base[1:] if base[:1].lower() == "z" else base
    return (prefix + b.upper())[:10]


def selftest():
    """A two-group map with a repeat, an uncovered range and an ending, over a three-patch stream."""
    def patch(frames, a1=True):
        tags = b"PT\0\0" + b"\x80\x01\x02\x82\x01\x02\x84\x02\x8c\x9f\x85\x04" + frames.to_bytes(4, "big")
        tags += (b"\xa1\x01\x02" if a1 else b"\x8c\x01\x04") + b"\xa0\x01\x0a\xff"
        tags += b"\0" * (-len(tags) % 4)
        h = b"SCHl" + struct.pack("<I", 8 + len(tags)) + tags
        c = b"SCCl" + struct.pack("<II", 12, 1)
        data = b"SCDl" + struct.pack("<II", 40, frames) + b"\x11" * 28
        return h + c + data + b"SCEl" + struct.pack("<I", 8)
    stream = patch(36000) + patch(72000) + b"\0" * 4 + patch(18000)
    offs = [0, len(patch(36000)), len(patch(36000)) + len(patch(72000)) + 4]
    nodes = [(0, [(0, 100, 1)], 1), (0, [(0, 49, 2), (60, 100, 0)], 2), (1, [], 1)]
    d = bytearray(b"PFDx" + bytes([1, 0, 3, 128, 0, 0, 0, 2]))
    for g, br, rep in nodes:
        r = bytearray(28)
        r[0], r[1], r[2], r[3] = g, len(br), rep, 0xFF
        for k, b in enumerate(br):
            struct.pack_into(">bbB", r, 4 + 3 * k, *b)
        d += r
    for g in range(2):
        e = [0] * 128
        e[0], e[1], e[8], e[9] = 0, 1, 1, 2
        d += bytes(e)
    d += struct.pack(">3I", *offs)
    new, table = convert_stream(stream)
    assert [table[o][1] for o in offs] == [1000, 2000, 500], table
    assert all(new[table[o][0] * 128:table[o][0] * 128 + 4] == b"SCHl" for o in offs)
    assert b"\xa1\x01\x02" not in new and new.count(b"\x8c\x01\x04") == 3
    v4, info = convert_map(bytes(d), table)
    m = check_converted(v4, new)
    n = m["nodes"]
    # node 1 plays twice: copy 3, then the branches in SSX (2000)'s units; 50..59 replay the copy; 100..127 play as 99
    assert n[1]["br"] == [(0, 127, 3)], n[1]["br"]
    assert n[3]["br"] == [(0, 49, 2), (50, 59, 3), (60, 127, 0)], n[3]["br"]
    assert n[2]["br"] == [(0, 127, 5)] and n[5]["type"] == -1 and not n[5]["br"] and n[4]["type"] == 0
    assert [x["type"] for x in n[:4]] == [1, 2, 3, 2]
    ev = {k: items for k, items in m["events"]}
    assert ev[36][0][5] == DIRECT and ev[9][0][5] == DIRECT | 1 and ev[10][0][5] == DIRECT | 2
    assert ev[0][0][5] == DIRECT and ssx2000_events([0, 1] + [0] * 8, "main")[0] == [(A_BRANCH, DIRECT | 1)]
    assert song_name("O", "zslaybreak") == "OSLAYBREAK" and song_name("O", "ZSuperwoman") == "OSUPERWOMA"
    print("music_og selftest: ok (%d nodes, %d bytes)" % (info["nodes"], info["size"]))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--image", help="the player's SSX (2000) image (.bin / .cue / .iso) or extracted folder")
    ap.add_argument("--big", help="SSX (2000)'s DATA/AUDIO/MUSIC.BIG (read only)")
    ap.add_argument("--inf", help="SSX (2000)'s DATA/CONFIG/MUSIC.INF (read only)")
    ap.add_argument("--out", help="output folder (scratch or the player's pack folder; never git)")
    ap.add_argument("--song", action="append", help="a music.inf section (default: every event song)")
    ap.add_argument("--gate", choices=("intro", "main"), default="intro",
                    help="SSX 3's gate drop (0, 37) and theme (12): the song's start (default) or its event 1")
    ap.add_argument("--prefix", default="O", help="SSX 3 song name prefix (default O: OSLAYBREAK)")
    ap.add_argument("--folder", default="data/audio/ssx2000/",
                    help="the folder the game reads the songs from (the pack's mount: <mount>/DATA/AUDIO/SSX2000/)")
    ap.add_argument("--check", nargs="*", help="parse version 1 or version 4 maps and summarise them")
    ap.add_argument("--selftest", action="store_true", help="convert a small made-up song and check it")
    a = ap.parse_args()
    if a.selftest:
        selftest()
        return
    if a.check:
        for fn in a.check:
            d = open(fn, "rb").read()
            if d[:4] == b"PFDx":
                m = parse_v1(d)
                ev, live = og_events(m)
                print("%s: version 1, %d nodes (%d reached), %d groups, events 0-9 -> %s, %d bytes%s" % (
                    os.path.basename(fn), m["nn"], len(live), m["ng"], ev, len(d),
                    "" if m["end"] == len(d) else " (end %d)" % m["end"]))
            else:
                m = parse_v4(d)
                used = [k for k, (_, items) in enumerate(m["events"]) if items]
                print("%s: version 4, %d nodes, %d samples, events %s, %d bytes" % (
                    os.path.basename(fn), len(m["nodes"]), len(m["samples"]), used, m["size"]))
        return
    if a.image and a.out:
        sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "importers", "og"))
        import disc as discmod  # noqa: E402
        d = discmod.Disc(root=a.image) if os.path.isdir(a.image) else discmod.Disc(image=cue_image(a.image))
        files = convert_disc(d, a.out, gate=a.gate)
        print("%d songs -> %s" % ((len(files) - 1) // 2, a.out))
        return
    if not (a.big and a.inf and a.out):
        ap.error("--image and --out, or --big, --inf and --out, are needed (or --check, --selftest)")
    files = convert_songs(Source(a.big), read_inf(a.inf), a.out, a.gate, a.prefix, a.folder, a.song)
    print("%d songs -> %s" % ((len(files) - 1) // 2, a.out))


def cue_image(path):
    """A .cue's data track (its first FILE, beside it); any other path as it is."""
    if not path.lower().endswith(".cue"):
        return path
    with open(path, "r", encoding="latin-1") as f:
        for line in f:
            w = line.strip()
            if w.upper().startswith("FILE"):
                rest = w[4:].strip()
                name = rest[1:rest.index('"', 1)] if rest.startswith('"') else rest.split()[0]
                return os.path.join(os.path.dirname(os.path.abspath(path)), name)
    return path


def convert_songs(big, songs, out, gate="intro", prefix="O", folder="data/audio/ssx2000/", only=None, log=print):
    """Converts the event songs of @p songs (read_inf) from @p big (a music_convert Source) into @p out: <MAP>.MPF,
    <MAP>.MUS per song, then MUSIC.INF (pc/packmusic.cpp reads it). @return [file names written], MUSIC.INF last."""
    members = big_dir(big)
    os.makedirs(out, exist_ok=True)
    rows, files = [], []
    for sec, kv in songs.items():
        if only and sec not in only:
            continue
        mpf, mus = kv.get("PATHDATA", "").lower(), kv.get("MUSDATA", "").lower()
        base = os.path.splitext(mpf)[0]
        if base in MENU_MAPS or mpf not in members or mus not in members:
            if sec != "GLOBAL":
                log("skip %s: %s" % (sec, "the menu song" if base in MENU_MAPS else "no map or stream"))
            continue
        try:
            stream, table = convert_stream(big_read(big, members[mus]))
            v4, info = convert_map(big_read(big, members[mpf]), table, gate)
            check_converted(v4, stream)
        except ValueError as e:
            log("skip %s: %s" % (sec, e))
            continue
        name = song_name(prefix, base)
        for ext, data in ((".MPF", v4), (".MUS", stream)):
            with open(os.path.join(out, base.upper() + ext), "wb") as f:
                f.write(data)
            files.append(base.upper() + ext)
        title, artist = CREDITS.get(base, (sec, ""))
        rows.append((name, title, artist, base, kv))
        log("%s -> %s: %d nodes (%d of SSX (2000)'s reached, %d repeat copies), %d groups, %d samples, map %d "
            "bytes, stream %d bytes; events 0-9 -> %s%s; \"%s\" by %s" % (
                sec, name, info["nodes"], info["live"], info["copies"], info["groups"], info["samples"],
                info["size"], len(stream), info["events"],
                "; %d selector ranges replay their node" % info["self_loops"] if info["self_loops"] else "",
                title, artist or "(no artist credited)"))
    with open(os.path.join(out, "MUSIC.INF"), "w", encoding="ascii", newline="\n") as f:
        f.write("# The pack's songs (tools/tracks/music_og.py; pc/packmusic.cpp reads it at boot)\n")
        f.write("[GLOBAL]\n    FOLDER = \"%s\"\n\n" % folder)
        for name, title, artist, base, kv in rows:
            f.write("[%s]\n    TITLE = \"%s\"\n    ARTIST = \"%s\"\n    ALBUM = \"SSX\"\n" % (name, title, artist))
            f.write("    PATHDATA = \"%s.mpf\"\n    MUSDATA = \"%s.mus\"\n" % (base, base))
            for key in ("BPM", "PATHLEVEL"):
                if key in kv:
                    f.write("    %s = %s\n" % (key, kv[key]))
            f.write("".join("    CATEGORY = %d\n" % c for c in range(5)) + "\n")
    files.append("MUSIC.INF")
    return files


def convert_disc(disc, out, log=print, gate="intro"):
    """SSX (2000)'s event songs from the player's disc (importers/og/disc.py Disc: a .bin, an .iso or a folder) into
    @p out (the pack's DATA/AUDIO/SSX2000: convert_pack.py's), and the courses' music markers (music_markers.py,
    round MI5: MARKERS.INF). @return [file names written], MUSIC.INF last."""
    big = disc_source(disc, "DATA/AUDIO/MUSIC.BIG")
    names = convert_songs(big, read_inf(disc.read("DATA/CONFIG/MUSIC.INF")), out, gate, log=log)
    import music_markers                    # round MI5: the courses' music markers (this folder is on sys.path)
    return music_markers.add_to(names, disc, out, "ssx", log)


if __name__ == "__main__":
    main()
