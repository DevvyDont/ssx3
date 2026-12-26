#!/usr/bin/env python3
"""music_convert.py: SSX Tricky's interactive songs (Pathfinder maps, xDFP version 3) as SSX 3 songs (version 4).

Rounds MI and MI2 (docs/tracks/MUSIC.md). Reads the player's own Tricky files, read only, and writes, per song, an
SSX 3 map (<NAME>.MPF) and the stream (<NAME>.MUS, copied: SSX 3's mixer plays Tricky's EA-XA patches as they are),
plus the pack's MUSIC.INF (pc/packmusic.cpp reads it at boot from the pack's mount). The titles and artists are the
jukebox's own (a table in Tricky's ELF: jukebox_table). Everything written is the player's game data: write it to
scratch or the player's pack folder, never to git. convert_pack.py --pack tricky runs convert_disc into the pack.

    python3 -I tools/tracks/music_convert.py --image <SSX Tricky .iso or folder> --out <dir>    (the pack's songs)
    python3 -I tools/tracks/music_convert.py --big <Tricky DATA/AUDIO/MUSIC.BIG> --inf <Tricky DATA/CONFIG/MUSIC.INF>
        [--elf <SLUS_203.26> --jukebox <JUKEBOX.INF>] --out <dir> [--song SlayBreak ...] [--variants tricky|random]
    python3 -I tools/tracks/music_convert.py --check <a converted or SSX 3 .mpf> ...   (parse and summarise)

The version 3 map (Tricky's PATHI_ library, read from its code; offsets from the file start):
    0x00 'xDFP', u16 0x0103, 0x0C id, ntracks, nsections, nevents, nactions, nrouters, u16 nnodes, 0x24 u16 node
    offsets (words); a node: s16 type (> 0: the sample, 1-based; 0 part entry; -1 part exit), u8 track, u8 section
    (| 0x80), u8 beat unit, u8 beats, u8 subdivision, u8 0, u8 0, u8 repeat count (exit nodes), u8 remap list, u8
    branch count, then branches (s8 lo, s8 hi, s16 node); after the last node the event table u8[track][event][section]
    (an action index, 0xFF none), the actions (s8, u8 flags, s16 node), the remap lists' word offsets (nrouters + 1),
    the lists, the track table (u32 words per track) and the sample tables (u32 offset / 4, u32 length in ms).
The version 4 map (SSX 3: PATH_create, PATHI_followPath, PATHI_pickBranch, the event executor PATHI_executeEvent):
    0x00 'xDFP', 04 00 b0 08, 0x0C id, ntracks, nsections, nevents, nrouters, nvars, u16 nnodes, 0x20 u16 node
    offsets; a node: s16 type, u16 track | group << 5 | repeat << 12, u32 remap | branches << 12 | random << 17 |
    beat unit << 20 | beats << 24, u32 subdivision << 4 | cue << 10 | part entry (or control ordinal) << 20, u32 flags,
    branches; event offsets (u16 words); events (16-byte header: u16 event at 0xC, u16 item count at 0xE; 16-byte
    items: voice mask, time, action at byte 9, data at 0xC); remap list offsets (nrouters + 1) and lists; the track
    table (ntracks + 1 words) and one sample table (u32 offset / 128, u32 length in ms).
"""
import argparse
import os
import struct
import sys

V4_MAGIC = b"xDFP\x04\x00\xb0\x08"
NEVENTS = 44                    # SSX 3's maps: events 0..43 (cSongInstance::SendMusicEvent posts the state's number)
VOICE0 = 0xF1000001             # an item's voice mask, as SSX 3's maps write it: every class, group 1, voice 0
A_WAIT, A_BRANCH, A_RAMP = 2, 4, 6


class Source:
    """A file members are read from: a path on disk, or a file on a disc image (disc_source): the image, the file's
    first sector, its size, and the image's sector layout (2048-byte ISO, or a raw 2352-byte track's user data at
    +24)."""

    def __init__(self, path, offset=0, size=None, sector_size=2048, user_offset=0):
        self.path, self.offset = path, offset
        self.size = os.path.getsize(path) - offset if size is None else size
        self.sector_size, self.user_offset = sector_size, user_offset

    def read(self, at, n):
        if at < 0 or at + n > self.size:
            raise ValueError("read past the file's end")
        with open(self.path, "rb") as f:
            if self.sector_size == 2048 and self.user_offset == 0:
                f.seek(self.offset + at)
                return f.read(n)
            out = bytearray()           # a raw track: 2048 user bytes per sector
            while n > 0:
                lba, inner = divmod(at, 2048)
                f.seek((self.offset // 2048 + lba) * self.sector_size + self.user_offset + inner)
                part = f.read(min(n, 2048 - inner))
                if not part:
                    raise ValueError("read past the image's end")
                out += part
                at, n = at + len(part), n - len(part)
            return bytes(out)


def disc_source(disc, path):
    """A Source over file @p path of @p disc (importers/tricky/disc.py's or importers/og/disc.py's Disc, read only):
    its extent in the image, read in parts (a MUSIC.BIG of 250-450 MB), or the extracted file."""
    parts = [p for p in path.strip("/").split("/") if p]
    root = getattr(disc, "root", None)
    if root is not None:
        cur = root
        for part in parts:
            hits = [n for n in os.listdir(cur) if n.upper() == part.upper()] if os.path.isdir(cur) else []
            if not hits:
                raise ValueError("%s: not on the disc" % path)
            cur = os.path.join(cur, hits[0])
        return Source(cur)
    if hasattr(disc, "_lookup"):        # SSX (2000)'s: a .bin (2352) or .iso (2048)
        rec = disc._lookup(path)
        return Source(disc.image, struct.unpack_from("<I", rec, 2)[0] * 2048, struct.unpack_from("<I", rec, 10)[0],
                      disc.sector_size, disc.user_offset)
    with open(disc.iso, "rb") as f:     # SSX Tricky's: an .iso
        rec = disc._root_rec
        for k, part in enumerate(parts):
            rec = disc._iso_dir(f, rec).get(part.upper())
            if rec is None or (rec[25] & 2) != (2 if k + 1 < len(parts) else 0):
                raise ValueError("%s: not on the disc" % path)
    return Source(disc.iso, struct.unpack_from("<I", rec, 2)[0] * 2048, struct.unpack_from("<I", rec, 10)[0])


def big_dir(src):
    """BIGF directory of @p src (a Source or a path): {lower-case member base name: (offset, size)}; members are
    read on demand."""
    src = src if isinstance(src, Source) else Source(src)
    head = src.read(0, 16)
    if head[:4] != b"BIGF":
        raise ValueError("not a BIGF big file")
    count, hsize = struct.unpack_from(">II", head, 8)
    d = head + src.read(16, min(hsize, src.size - 16))
    out, o = {}, 16
    for _ in range(count):
        off, size = struct.unpack_from(">II", d, o)
        end = d.index(b"\0", o + 8)
        out[d[o + 8:end].decode("latin-1").replace("\\", "/").split("/")[-1].lower()] = (off, size)
        o = end + 1
    return out


def big_read(src, entry):
    src = src if isinstance(src, Source) else Source(src)
    return src.read(entry[0], entry[1])


def parse_v3(d):
    if d[:4] != b"xDFP" or struct.unpack_from("<H", d, 4)[0] != 0x0103:
        raise ValueError("not a version 3 map")
    m = dict(id=d[0xC], nt=d[0xD], ns=d[0xE], ne=d[0xF], na=d[0x10], nr=d[0x11])
    nn = struct.unpack_from("<H", d, 0x12)[0]
    offs = struct.unpack_from("<%dH" % nn, d, 0x24)
    nodes = []
    for o in (x * 4 for x in offs):
        h0, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11 = struct.unpack_from("<hBBBBBBBBBB", d, o)
        br = [struct.unpack_from("<bbh", d, o + 12 + 4 * k) for k in range(b11)]
        nodes.append(dict(type=h0, track=b2, section=b3, unit=b4, beats=b5, sub=b6, b7=b7, b8=b8, repeat=b9,
                          remap=b10, br=br))
    m["nodes"] = nodes
    c = offs[-1] * 4 + 12 + 4 * len(nodes[-1]["br"])
    size = m["nt"] * m["ne"] * m["ns"]
    tab = d[c:c + size]
    m["etab"] = [[list(tab[(t * m["ne"] + e) * m["ns"]:(t * m["ne"] + e + 1) * m["ns"]]) for e in range(m["ne"])]
                 for t in range(m["nt"])]
    a = (c + size + 3) & ~3
    m["actions"] = [struct.unpack_from("<bBh", d, a + 4 * k) for k in range(m["na"])]
    r = a + 4 * m["na"]
    m["router_offs"] = list(struct.unpack_from("<%dI" % (m["nr"] + 1), d, r))
    m["routers"] = [d[m["router_offs"][k] * 4:m["router_offs"][k + 1] * 4] for k in range(m["nr"])]
    t = m["router_offs"][-1] * 4
    toffs = struct.unpack_from("<%dI" % m["nt"], d, t)
    m["samples"] = []
    for k in range(m["nt"]):
        lo, hi = toffs[k] * 4, (toffs[k + 1] * 4 if k + 1 < m["nt"] else len(d))
        m["samples"].append([struct.unpack_from("<II", d, o) for o in range(lo, hi, 8)])
    return m


def parse_v4(d):
    """Enough of a version 4 map to check one: counts, nodes, events, samples (as PATH_create lays it out)."""
    if d[:4] != b"xDFP" or d[4] != 4:
        raise ValueError("not a version 4 map")
    nt, ns, ne, nr = d[0xD], d[0xE], d[0xF], d[0x10]
    nn = struct.unpack_from("<H", d, 0x12)[0]
    offs = struct.unpack_from("<%dH" % nn, d, 0x20)
    nodes = []
    for o in (x * 4 for x in offs):
        h0, h2, w4, w8, wc = struct.unpack_from("<hHIII", d, o)
        nb = (w4 >> 12) & 0x1F
        nodes.append(dict(type=h0, h2=h2, w4=w4, w8=w8, wc=wc,
                          br=[struct.unpack_from("<bbh", d, o + 16 + 4 * k) for k in range(nb)]))
    last = offs[-1] * 4
    c40 = (last + ((struct.unpack_from("<I", d, last + 4)[0] >> 10) & 0x7C) + 0x13) & ~3
    eoffs = struct.unpack_from("<%dH" % ne, d, c40)
    events = []
    for o in (x * 4 for x in eoffs):
        n = struct.unpack_from("<H", d, o + 0xE)[0] & 0x3F
        events.append((struct.unpack_from("<H", d, o + 0xC)[0],
                       [struct.unpack_from("<IIBBHI", d, o + 16 + 16 * k) for k in range(n)]))
    t = eoffs[-1] * 4
    t += (struct.unpack_from("<H", d, t + 0xE)[0] & 0x3F) * 16 + 16
    e48 = (t + 3) & ~3
    rt = struct.unpack_from("<%dI" % (nr + 1), d, e48)
    f4c = rt[nr] * 4
    tt = struct.unpack_from("<%dI" % (nt + 1), d, f4c)
    samples = [struct.unpack_from("<II", d, o) for o in range(tt[0] * 4, tt[nt] * 4, 8)]
    return dict(id=d[0xC], nt=nt, ns=ns, ne=ne, nr=nr, nodes=nodes, events=events, samples=samples, size=len(d),
                end=tt[nt] * 4)


def part_successor(nodes, entry):
    """The part the part at node @p entry flows into by itself: its exit node's first branch's target (or -1)."""
    for i in range(entry + 1, len(nodes)):
        n = nodes[i]
        if n["type"] == 0:
            break
        if n["type"] < 0:
            return n["br"][0][2] if n["br"] else -1
    return -1


def tricky_events(m):
    """Tricky's game events 0..ne-1 as (flags, node): its event table's action for each (track 0; the event songs'
    actions do not depend on the section: checked here)."""
    out = []
    for e in range(m["ne"]):
        acts = {a for a in m["etab"][0][e] if a != 0xFF}
        if len(acts) > 1:
            raise ValueError("event %d: actions depend on the section (%s)" % (e, sorted(acts)))
        if not acts:
            out.append((0, -1))
            continue
        _, flags, node = m["actions"][acts.pop()]
        out.append((flags, node))
    return out


def ssx3_events(m):
    """SSX 3's music events (the states cMusicSys::SetMusicState sends, the world painter's rider events) as item
    lists for the converted map. The map:
      36 (the opening, before the gate drop): Tricky's event 0 (the song's start, its intro);
      0, 37 (the gate drop, the event after a held opening) and 12 (a station's theme): the part the intro flows into,
            at the current segment's end (from silence it starts there: a challenge's or free ride's start);
      1..6, 9 (the world painter's rider events and their ends): Tricky's events 1..6 and 9 (its breaks and returns);
      10, 11, 18 (the finish, a station change, a song change): Tricky's event 10 (the ending);
      19 (the fade out): SSX 3's own (a 3000 ms ramp to 0, a 3100 ms wait, the voice stopped);
      the rest (the overlay's 7, 8, 33, 34, 38; 13..17, 40..42): nothing."""
    tev = tricky_events(m)
    start = tev[0][1] if tev and tev[0][1] >= 0 else 0
    main = part_successor(m["nodes"], start)
    if main < 0:
        main = start

    def branch(node):
        return [(A_BRANCH, (node & 0xFFFF) | 0xFF << 16)] if node >= 0 else []

    ev = {k: [] for k in range(NEVENTS)}
    ev[36] = branch(start)
    for k in (0, 37, 12):
        ev[k] = branch(main)
    for k in (1, 2, 3, 4, 5, 6, 9):
        if k < len(tev):
            ev[k] = branch(tev[k][1])
    if len(tev) > 10:
        for k in (10, 11, 18):
            ev[k] = branch(tev[10][1])
    ev[19] = [(A_RAMP, 3000 << 16 | 1 << 8 | 0), (A_WAIT, 3100), (A_BRANCH, 1 << 24)]
    return ev, dict(start=start, main=main, tricky=tev)


def convert_map(d, variants="tricky"):
    """A version 3 map's bytes -> (version 4 map bytes, info)."""
    m = parse_v3(d)
    if m["nt"] != 1:
        raise ValueError("%d tracks (the event songs have 1)" % m["nt"])
    nodes = m["nodes"]
    out_nodes = []
    entry = -1
    ctl = 0
    for i, n in enumerate(nodes):
        t = n["type"]
        if t == 0:
            entry = i
        if t > 0:
            group = n["section"] & 0x7F
            w8 = (n["sub"] & 0xF) << 4 | entry << 20
        else:
            group = nodes[entry]["section"] & 0x7F if entry >= 0 else 0
            w8 = (n["sub"] & 0xF) << 4 | ctl << 20
            ctl += 1
        if n["unit"] > 15 or n["beats"] > 15:
            raise ValueError("node %d: beat unit %d / beats %d do not fit version 4's 4 bits" % (i, n["unit"],
                                                                                                n["beats"]))
        repeat = min(n["repeat"], 15) if t < 0 else 0
        rnd = 1 if (variants == "random" and t == 0 and len(n["br"]) > 1) else 0
        w0 = (t & 0xFFFF) | (n["track"] & 0x1F) << 16 | (group & 0x3F) << 21 | repeat << 28
        w4 = n["remap"] | len(n["br"]) << 12 | rnd << 17 | n["unit"] << 20 | n["beats"] << 24
        rec = struct.pack("<III I", w0, w4, w8, 0) + b"".join(struct.pack("<bbh", *b) for b in n["br"])
        out_nodes.append(rec)
    nn = len(out_nodes)
    ev, info = ssx3_events(m)
    # layout: header, node offsets, nodes, event offsets, events, remap list offsets + lists, track table, samples
    o = 0x20 + 2 * nn
    o = (o + 3) & ~3
    node_offs = []
    body = b""
    for rec in out_nodes:
        node_offs.append((o + len(body)) // 4)
        body += rec
    if max(node_offs) > 0xFFFF:
        raise ValueError("map too large for 16-bit node offsets")
    hdr = bytearray(0x20)
    hdr[0:8] = V4_MAGIC
    hdr[0xC], hdr[0xD], hdr[0xE], hdr[0xF], hdr[0x10], hdr[0x11] = m["id"], 1, m["ns"], NEVENTS, m["nr"], 0
    struct.pack_into("<H", hdr, 0x12, nn)
    out = bytearray(hdr) + struct.pack("<%dH" % nn, *node_offs)
    out += b"\0" * (((len(out) + 3) & ~3) - len(out))
    out += body
    c40 = len(out)
    evtab_size = (NEVENTS * 2 + 3) & ~3
    evo = c40 + evtab_size
    ev_bytes, ev_offs = b"", []
    for k in range(NEVENTS):
        ev_offs.append((evo + len(ev_bytes)) // 4)
        items = ev[k]
        eh = bytearray(16)
        struct.pack_into("<HH", eh, 0xC, k, len(items))
        ev_bytes += bytes(eh)
        for action, data in items:
            ev_bytes += struct.pack("<IIBBHI", VOICE0, 0, 0, action, 0, data & 0xFFFFFFFF)
    out += struct.pack("<%dH" % NEVENTS, *ev_offs)
    out += b"\0" * (evo - len(out))
    out += ev_bytes
    # remap lists: the same words; their offsets move
    rbase = len(out) + 4 * (m["nr"] + 1)
    rt, rbytes = [], b""
    for r in m["routers"]:
        rt.append((rbase + len(rbytes)) // 4)
        rbytes += r
    rt.append((rbase + len(rbytes)) // 4)
    out += struct.pack("<%dI" % len(rt), *rt) + rbytes
    # track table (ntracks + 1 words), then the sample table (offset / 128, length in ms)
    samp = b""
    for off4, ms in m["samples"][0]:
        if (off4 * 4) % 128:
            raise ValueError("sample at byte %d is not 128-aligned" % (off4 * 4))
        samp += struct.pack("<II", off4 * 4 // 128, ms)
    tstart = len(out) + 8
    out += struct.pack("<II", tstart // 4, (tstart + len(samp)) // 4) + samp
    info.update(nodes=nn, samples=len(m["samples"][0]), sections=m["ns"], size=len(out))
    return bytes(out), info


def check_stream(mus, samples):
    """Every sample table entry must start a SCHl patch of the stream (offset * 128)."""
    bad = [k for k, (o, _) in enumerate(samples) if mus[o * 128:o * 128 + 4] != b"SCHl"]
    return bad


def read_inf(path_or_bytes):
    """Tricky's / SSX (2000)'s music.inf (a path or its bytes): [section] -> {KEY: value} (strings unquoted), in the
    file's order."""
    data = path_or_bytes if isinstance(path_or_bytes, (bytes, bytearray)) else open(path_or_bytes, "rb").read()
    songs, cur = {}, None
    for line in data.decode("latin-1").splitlines():
        s = line.split("#", 1)[0].strip()
        if not s:
            continue
        if s.startswith("[") and s.endswith("]"):
            cur = songs.setdefault(s[1:-1], {})
        elif cur is not None and "=" in s:
            k, v = s.split("=", 1)
            cur[k.strip().upper()] = v.strip().strip('"')
    return songs


# ---- the songs' titles and artists: the jukebox's own table in Tricky's ELF ----

def elf_segments(elf):
    """[(vaddr, file offset, file size)] of an ELF32 little-endian executable's PT_LOAD segments."""
    if elf[:4] != b"\x7fELF" or elf[4] != 1 or elf[5] != 1:
        raise ValueError("not a 32-bit little-endian ELF")
    phoff, = struct.unpack_from("<I", elf, 0x1C)
    phentsize, phnum = struct.unpack_from("<HH", elf, 0x2A)
    segs = []
    for k in range(phnum):
        t, off, va, _, fs = struct.unpack_from("<5I", elf, phoff + phentsize * k)
        if t == 1:
            segs.append((va, off, fs))
    return segs


def jukebox_table(elf, jukebox_inf):
    """Tricky's jukebox (DVD extras > Jukebox) lists its songs from a table in the game's ELF: one record per song of
    data/config/jukebox.inf's [GLOBAL] SONG lines, in that order, each three pointers to C strings (the title, the
    artist, the length "m:ss"). Found as the only run of that many records whose third strings all read m:ss.
    @return [(jukebox.inf's song path, title, artist)], or [] when the table is not found."""
    paths = []
    for line in jukebox_inf.decode("latin-1").splitlines():
        t = line.split("#", 1)[0].strip()
        if "=" in t and t.split("=", 1)[0].strip().upper() == "SONG":
            paths.append(t.split("=", 1)[1].strip().strip('"'))
    n = len(paths)
    if not n:
        return []
    segs = elf_segments(elf)

    def off_of(va):
        for sva, soff, sfs in segs:
            if sva <= va < sva + sfs:
                return soff + va - sva
        return None

    def cstr(va):
        o = off_of(va)
        if o is None:
            return None
        e = elf.find(b"\0", o, o + 120)
        if e < 0:
            return None
        try:
            return elf[o:e].decode("ascii")
        except UnicodeDecodeError:
            return None

    def is_length(t):
        return t is not None and len(t) in (4, 5) and t[-3] == ":" and t.replace(":", "").isdigit()
    found = []
    for _, soff, sfs in segs:
        words = struct.unpack_from("<%dI" % (sfs // 4), elf, soff)
        k = 0
        while k + 3 * n <= len(words):
            if not is_length(cstr(words[k + 2])):
                k += 1
                continue
            recs = [words[k + 3 * j:k + 3 * j + 3] for j in range(n)]
            if all(is_length(cstr(r[2])) and cstr(r[0]) and cstr(r[1]) is not None for r in recs):
                found.append([(paths[j], cstr(r[0]), cstr(r[1])) for j, r in enumerate(recs)])
                k += 3 * n
            else:
                k += 1
    return found[0] if len(found) == 1 else []


def norm(text):
    return "".join(c for c in text.lower() if c.isalnum())


def match_jukebox(section, stem, table):
    """The jukebox record of the event song @p section (music.inf's section name; @p stem its map's file name without
    extension): the record whose song path's name is the map's, else the one whose title starts with the section's
    name (or the other way round). Only a single match counts. @return (title, artist) or None."""
    by_path = [r for r in table if norm(r[0].replace("\\", "/").split("/")[-1]) == norm(stem)]
    if len(by_path) == 1:
        return by_path[0][1], by_path[0][2]
    a = norm(section)
    by_title = [r for r in table if norm(r[1]).startswith(a) or a.startswith(norm(r[1]))]
    if len(by_title) == 1:
        return by_title[0][1], by_title[0][2]
    return None


def song_name(prefix, section):
    """SSX 3's song name (music.inf section, mSongName[11]: 10 characters): stable across conversions, so the PC's
    saved ticks (settings.ini music_pack_songs) keep their songs."""
    return (prefix + section.upper().replace(" ", ""))[:10]


def convert_songs(big, songs, out, table=(), variants="tricky", prefix="T", folder="data/audio/tricky/", only=None,
                  album="SSX Tricky", log=print):
    """Converts the event songs of @p songs (read_inf) from @p big (a Source) into @p out: <STEM>.MPF, <STEM>.MUS per
    song, then MUSIC.INF (the game's list: pc/packmusic.cpp). @return [file names written], MUSIC.INF last."""
    members = big_dir(big)
    os.makedirs(out, exist_ok=True)
    rows, files = [], []
    for name, kv in songs.items():
        if only and name not in only:
            continue
        mpf, mus = kv.get("PATHDATA", "").lower(), kv.get("MUSDATA", "").lower()
        if mpf not in members or mus not in members:
            log("skip %s: no map or stream" % name)
            continue
        try:
            v4, info = convert_map(big_read(big, members[mpf]), variants)
        except ValueError as e:
            log("skip %s: %s" % (name, e))
            continue
        if info["size"] > 25600:
            log("skip %s: map of %d bytes > cMusicSys's 25600-byte buffer" % (name, info["size"]))
            continue
        stream = big_read(big, members[mus])
        bad = check_stream(stream, parse_v4(v4)["samples"])
        if bad:
            log("skip %s: %d samples do not start a patch" % (name, len(bad)))
            continue
        base = os.path.splitext(mpf)[0].upper()
        for ext, data in ((".MPF", v4), (".MUS", stream)):
            with open(os.path.join(out, base + ext), "wb") as f:
                f.write(data)
            files.append(base + ext)
        meta = match_jukebox(name, base, table) if table else None
        title, artist = meta if meta else (name, "")
        rows.append((song_name(prefix, name), title, artist, base, kv))
        log("%s: %d nodes, %d sections, %d samples, map %d bytes; start node %d, main %d; \"%s\" by %s" % (
            name, info["nodes"], info["sections"], info["samples"], info["size"], info["start"], info["main"],
            title, artist or "(no artist on the disc)"))
    with open(os.path.join(out, "MUSIC.INF"), "w", encoding="ascii", newline="\n") as f:
        f.write("# The pack's songs (tools/tracks/music_convert.py; pc/packmusic.cpp reads it at boot)\n")
        f.write("[GLOBAL]\n    FOLDER = \"%s\"\n\n" % folder)
        for sec, title, artist, base, kv in rows:
            f.write("[%s]\n    TITLE = \"%s\"\n    ARTIST = \"%s\"\n    ALBUM = \"%s\"\n" % (sec, title, artist, album))
            f.write("    PATHDATA = \"%s.mpf\"\n    MUSDATA = \"%s.mus\"\n" % (base.lower(), base.lower()))
            for key in ("BPM", "PATHLEVEL"):
                if key in kv:
                    f.write("    %s = %s\n" % (key, kv[key]))
            f.write("".join("    CATEGORY = %d\n" % c for c in range(5)) + "\n")     # every event type, as in Tricky
    files.append("MUSIC.INF")
    return files


def convert_disc(disc, out, log=print, variants="tricky"):
    """SSX Tricky's event songs from the player's disc (importers/tricky/disc.py Disc: an image or a folder) into
    @p out (the pack's DATA/AUDIO/TRICKY, convert_pack.py's): the maps converted, the streams as they are, the titles
    and artists from the jukebox's table in the game's ELF; the courses' music markers (music_markers.py, round MI5:
    MARKERS.INF). @return [file names written], MUSIC.INF last."""
    serial = disc.system_cnf()[0]
    big = disc_source(disc, "DATA/AUDIO/MUSIC.BIG")
    songs = read_inf(disc.read("DATA/CONFIG/MUSIC.INF"))
    try:
        table = jukebox_table(disc.read(serial), disc.read("DATA/CONFIG/JUKEBOX.INF"))
    except Exception as e:          # the metadata is optional: the songs convert without it
        log("the jukebox's table: %s" % e)
        table = []
    if not table:
        log("the jukebox's table was not found: the songs have no artists")
    names = convert_songs(big, songs, out, table, variants, log=log)
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))     # round MI5: the courses' music markers
    import music_markers
    return music_markers.add_to(names, disc, out, "tricky", log)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--image", help="the player's SSX Tricky image (.iso) or extracted folder: everything from it")
    ap.add_argument("--big", help="Tricky's DATA/AUDIO/MUSIC.BIG (read only)")
    ap.add_argument("--inf", help="Tricky's DATA/CONFIG/MUSIC.INF (read only)")
    ap.add_argument("--elf", help="Tricky's SLUS_203.26 (read only; with --jukebox: the titles and artists)")
    ap.add_argument("--jukebox", help="Tricky's DATA/CONFIG/JUKEBOX.INF (read only)")
    ap.add_argument("--out", help="output folder (scratch or the player's pack folder; never git)")
    ap.add_argument("--song", action="append", help="a music.inf section (default: every song with a map and stream)")
    ap.add_argument("--variants", choices=("tricky", "random"), default="tricky",
                    help="a part's intensity variants: chosen by the game's level, as Tricky does (the default; "
                    "pc/packmusic.cpp drives it), or drawn at random by Pathfinder (a test)")
    ap.add_argument("--prefix", default="T", help="SSX 3 song name prefix (default T: TSLAYBREAK)")
    ap.add_argument("--folder", default="data/audio/tricky/",
                    help="the folder the game reads the songs from (the pack's mount: <mount>/DATA/AUDIO/TRICKY/)")
    ap.add_argument("--check", nargs="*", help="parse version 4 maps and summarise them")
    a = ap.parse_args()
    if a.check:
        for fn in a.check:
            m = parse_v4(open(fn, "rb").read())
            used = [k for k, (_, items) in enumerate(m["events"]) if items]
            rnd = sum(1 for n in m["nodes"] if (n["w4"] >> 17) & 7 == 1)
            print("%s: id %d, %d tracks, %d sections, %d events (%d with items), %d nodes (%d random selectors), "
                  "%d samples, %d bytes%s" % (
                      os.path.basename(fn), m["id"], m["nt"], m["ns"], m["ne"], len(used), len(m["nodes"]), rnd,
                      len(m["samples"]), m["size"], "" if m["end"] == m["size"] else " (end %d)" % m["end"]))
        return
    if a.image and a.out:
        sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "importers", "tricky"))
        import disc as discmod  # noqa: E402
        d = discmod.Disc(iso=a.image) if os.path.isfile(a.image) else discmod.Disc(root=a.image)
        files = convert_disc(d, a.out, variants=a.variants)
        print("%d songs -> %s" % ((len(files) - 1) // 2, a.out))
        return
    if not (a.big and a.inf and a.out):
        ap.error("--image and --out, or --big, --inf and --out, are needed (or --check)")
    table = []
    if a.elf and a.jukebox:
        table = jukebox_table(open(a.elf, "rb").read(), open(a.jukebox, "rb").read())
    files = convert_songs(Source(a.big), read_inf(a.inf), a.out, table, a.variants, a.prefix, a.folder, a.song)
    print("%d songs -> %s" % ((len(files) - 1) // 2, a.out))


if __name__ == "__main__":
    main()
