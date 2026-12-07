#!/usr/bin/env python3
"""Round FE2: a converted course's description for the front end's Track Packs menu (notes/tracks/FE.md).

    python3 -I tools/pc/track_fe.py DIR CODE ORDER [--iso TRICKY_ISO]
    python3 -I tools/pc/track_fe.py DIR CODE ORDER --og OG_IMAGE         # an SSX (2000) course (round T7G)

Writes DIR/mount/DATA/WORLDS/TRK_<CODE>.JSON (DIR = builds/x/tracks/<code>, gitignored: the JSON can hold the
disc's own text), the file pc/tracks/packs.cpp reads through the mounts:
  - "title": the IR manifest's title; "engine": TRK_<CODE>; "pack": "tricky"; "order": ORDER (SSX Tricky's menu
    order, play.sh's TRICKY_ORDER);
  - "modes": the modes the course offers (COURSE_MODES: the user's list; the browser enables the ones whose world is
    mounted and which the port runs);
  - "row": the map row the compiler reported (report_F.json, as SSX3_DEV_TRACK_ROW);
  - "description": SSX Tricky's own course description from the user's disc (its DATA/LANG/AMERICAN.LOC, read with
    tools/tracks' disc reader) when --iso is given; else the one a previous run wrote; else a neutral line;
  - "picture": /DATA/WORLDS/TRK_<CODE>.SSH, SSX Tricky's own loading picture of the course (DATA/TEXTURES/PS2LOAD.BIG's
    ldtrack<name>.ssh, unpacked: a 256x256 8-bit SSH of 66,768 bytes, the size of SSX 3's own map pictures, which the
    front end's picture loader takes once its palette is in the order SSX 3's pictures keep (gs_clut below)), copied
    into the mount with --iso; kept from a previous run otherwise.

With --og (round T7G; notes/tracks/OG.md 18), CODE is an SSX (2000) course (the OG importer's names: SNOW, MESA, ...)
and the file is DIR/mount/DATA/WORLDS/OG_<CODE>.JSON, "pack": "ssx", "engine": OG_<CODE>, from the user's SSX (2000)
image (tools/tracks/importers/og: its disc reader, read only):
  - "modes": the modes SSX (2000)'s own track select screen offers the course in (importers/og importer.offers: its
    executable's left-out masks, read by the importer's check);
  - "description": the course's own text in DATA/LANG/AMERICAN.LOC (og_descriptions);
  - "picture": the course's loading picture, DATA/TEXTURES/<name>.SSH (og_picture: a 512x512 8-bit SSH, halved to the
    256x256 the front end's picture buffer holds).
"""
import argparse
import json
import os
import re
import struct
import sys

NEUTRAL = "A course from SSX Tricky, converted from your disc."
# SSX Tricky's course descriptions are consecutive strings of its text file, in this order; the anchor is the first
# one's opening words (the American text). Trick Tutorial's stands alone.
DESC_ORDER = ["GARI", "SNOW", "ELYSIUM", "MESA", "MERQUER", "ALOHA", "PIPE", "MEGAPLE", "ALASKA", "UNTRACK"]
DESC_ANCHOR = "Garibaldi is "
# The modes each course offers in SSX 3 (the user, 2026-12-05). SSX Tricky's ELF has no per-course mode table (FE.md
# section 4), so the pack's data is the user's: every Tricky course offers race, freestyle and free ride, except
# Untracked (Tricky: free ride only) and Pipedream (Tricky: freestyle and free ride only), which offer free ride,
# freestyle and the 1v1 race (SSX 3's Rival Challenge), and Trick Tutorial (Tricky's tutorial), which offers free ride
# and big air. Listed in the browser's order (packs.h PcPackMode).
STANDARD_MODES = ("race", "freestyle", "freeride")
COURSE_MODES = {
    "UNTRACK": ("freestyle", "rival", "freeride"),
    "PIPE": ("freestyle", "rival", "freeride"),
    "TRICK": ("bigair", "freeride"),
}
DESC_TRICK = "Practice all the tricks"


TRACKS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tracks")


def tricky_descriptions(iso, tracks=TRACKS):
    """{course code: description} from SSX Tricky's DATA/LANG/AMERICAN.LOC on the user's disc; {} when not found."""
    sys.path.insert(0, os.path.normpath(tracks))
    from importers.tricky import disc as tricky_disc     # tools/tracks' reader (read only)
    text = tricky_disc.Disc(iso=iso).read("DATA/LANG/AMERICAN.LOC").decode("utf-16le", "replace")
    strings = [s.strip() for s in re.split(r"\x00+", text) if s.strip()]
    out = {}
    at = next((k for k, s in enumerate(strings) if s.startswith(DESC_ANCHOR)), None)
    if at is not None and at + len(DESC_ORDER) <= len(strings):
        out.update(zip(DESC_ORDER, strings[at:at + len(DESC_ORDER)]))
    trick = next((s for s in strings if s.startswith(DESC_TRICK)), None)
    if trick:
        out["TRICK"] = trick
    return {k: v.replace("\u2019", "'")[:199].encode("ascii", "replace").decode("ascii") for k, v in out.items()}


# SSX Tricky's loading pictures by course (PS2LOAD.BIG's ldtrack<name>.ssh); Trick Tutorial has none
PICTURES = {"GARI": "gari", "SNOW": "snow", "ELYSIUM": "elys", "MESA": "mesa", "MERQUER": "merq", "ALOHA": "aloh",
            "PIPE": "pipe", "UNTRACK": "untr", "MEGAPLE": "toky", "ALASKA": "alas"}
PICTURE_MAX = 0x109A0       # the front end's picture buffer (cFEAsyncManager::LoadDataFile)


def gs_clut(ssh):
    """The SSH with its 256-colour palette in the GS's CSM1 order (entries 8-15 and 16-23 of every 32 swapped).

    SSX Tricky's loading pictures keep their palette in plain index order; SSX 3's front end pictures keep it as the GS
    reads it, and the port's texture converter undoes that order, so Tricky's colours come out scrambled without this.
    """
    data = bytearray(ssh)
    image = struct.unpack_from("<I", data, 20)[0]          # the first shape's image block
    if data[image] != 0x02:                                 # 8-bit indexed only
        return bytes(data)
    pal = image + int.from_bytes(data[image + 1:image + 4], "little")
    w, h = struct.unpack_from("<HH", data, pal + 4)
    if data[pal] != 0x21 or w * h != 256:                   # a 256-entry 32-bit palette
        return bytes(data)
    colours = [bytes(data[pal + 16 + 4 * i:pal + 20 + 4 * i]) for i in range(256)]
    for i in range(256):
        j = (i & 0xE7) | ((i & 8) << 1) | ((i & 16) >> 1)
        data[pal + 16 + 4 * i:pal + 20 + 4 * i] = colours[j]
    return bytes(data)


def tricky_picture(iso, code, tracks=TRACKS):
    """The course's loading picture (an SSH) from SSX Tricky's DATA/TEXTURES/PS2LOAD.BIG, or None."""
    if code not in PICTURES:
        return None
    sys.path.insert(0, os.path.normpath(tracks))
    from importers.tricky import disc as tricky_disc, refpack
    big = tricky_disc.Disc(iso=iso).read("DATA/TEXTURES/PS2LOAD.BIG")
    if big[:2] != b"\xc0\xfb":
        return None
    count, o = struct.unpack_from(">H", big, 4)[0], 6       # a C0FB archive: 24-bit offsets and sizes, names
    for _ in range(count):
        off, size = int.from_bytes(big[o:o + 3], "big"), int.from_bytes(big[o + 3:o + 6], "big")
        end = big.index(b"\0", o + 6)
        name, o = big[o + 6:end].decode("latin-1"), end + 1
        if name == "ldtrack%s.ssh" % PICTURES[code]:
            data = refpack.decode(big[off:off + size])[0]
            return gs_clut(data) if data[:4] == b"SHPS" and len(data) <= PICTURE_MAX else None
    return None


# SSX (2000)'s course text (DATA/LANG/AMERICAN.LOC, UTF-16 strings): eight blocks of six strings (location,
# difficulty, vertical drop, length, description, the unlock line) in this order, the first starting with "Japan"
# (Snow Dream); each later block's unlock line names its own course ("... to unlock Elysium Alps."), which
# og_descriptions checks. Warm Up has no block: its line is the loading tip about it ("The Warm Up course is ...").
OG_DESC_ORDER = [("SNOW", ""), ("ELYSIUM", "Elysium Alps"), ("MESA", "Mesablanca"), ("MERQUERY", "Merqury City"),
                 ("MEGAPLEX", "Tokyo Megaplex"), ("ALOHA", "Aloha Ice Jam"), ("PIPE", "PipeDream"),
                 ("UNTRACK", "Untracked")]
OG_DESC_WARMUP = "The Warm Up course is"
OG_NEUTRAL = "A course from SSX (2000), converted from your disc."
# The help line of a mode SSX (2000) offers whose world the compiler could not build (play.sh prints why: Tokyo
# Megaplex's Showoff passes 8 time gates, 2 a lap over 4 laps, and SSX 3's race holds 6 checkpoints)
OG_UNBUILT = "Not available on this track yet: its world could not be built."
# SSX (2000)'s loading picture of each course: SLUS_200.95 0x2171f0 maps the course index to a picture (its jump
# table 0x2bd840) and 0x217270 to its file (the table 0x2bdb10: snow, elys, mega, mesa, icej, merq, pipe, untr, circ)
OG_PICTURES = {"SNOW": "SNOW", "ELYSIUM": "ELYS", "MEGAPLEX": "MEGA", "MESA": "MESA", "ALOHA": "ICEJ",
               "MERQUERY": "MERQ", "PIPE": "PIPE", "UNTRACK": "UNTR", "WARMUP": "CIRC"}


def og_disc(image, tracks=TRACKS):
    """SSX (2000)'s disc reader on @p image (tools/tracks/importers/og/disc.py) and the OG importer module."""
    sys.path.insert(0, os.path.join(os.path.normpath(tracks), "importers", "og"))
    import disc as og_disc_mod      # noqa: E402 (importers/og)
    import importer as og_importer  # noqa: E402
    return og_disc_mod.Disc(image=image), og_importer


def og_descriptions(disc):
    """{course code: description} from SSX (2000)'s DATA/LANG/AMERICAN.LOC; {} when its layout is not the expected."""
    d = disc.read("DATA/LANG/AMERICAN.LOC")
    if d[:4] != b"LOCH" or d[20:24] != b"LOCL":
        return {}
    n = struct.unpack_from("<I", d, 32)[0]
    strings = []
    for o in struct.unpack_from("<%dI" % n, d, 36):
        p = e = 20 + o
        while d[e:e + 2] != b"\0\0":
            e += 2
        strings.append(d[p:e].decode("utf-16le").strip())
    out = {}
    at = next((k for k, x in enumerate(strings) if x == "Japan"), None)
    if at is not None and at + 6 * len(OG_DESC_ORDER) <= len(strings):
        blocks = [strings[at + 6 * k:at + 6 * k + 6] for k in range(len(OG_DESC_ORDER))]
        if all(not name or name in b[5] for (_, name), b in zip(OG_DESC_ORDER, blocks)):
            out.update((code, b[4]) for (code, _), b in zip(OG_DESC_ORDER, blocks))
    warm = next((x for x in strings if x.startswith(OG_DESC_WARMUP)), None)
    if warm:
        out["WARMUP"] = warm
    return {k: re.sub(r" +", " ", v)[:199].encode("ascii", "replace").decode("ascii") for k, v in out.items()}


def halve(ssh):
    """A 512x512 8-bit SSH as a 256x256 one with the same palette: each 2x2 block's mean colour, as the palette
    colour nearest it (the front end's picture buffer holds 256x256). Other shapes: None."""
    data = bytes(ssh)
    image = struct.unpack_from("<I", data, 20)[0]
    size = int.from_bytes(data[image + 1:image + 4], "little")
    w, h = struct.unpack_from("<HH", data, image + 4)
    if struct.unpack_from("<I", data, 8)[0] != 1 or data[image] != 0x02 or (w, h) != (512, 512) or size != 16 + w * h:
        return None
    pal = image + size
    if data[pal] != 0x21 or struct.unpack_from("<HH", data, pal + 4) != (256, 1):
        return None
    colours = [data[pal + 16 + 4 * i:pal + 20 + 4 * i] for i in range(256)]
    px = data[image + 16:image + 16 + w * h]
    out, memo = bytearray(), {}
    for y in range(0, h, 2):
        for x in range(0, w, 2):
            q = (px[y * w + x], px[y * w + x + 1], px[(y + 1) * w + x], px[(y + 1) * w + x + 1])
            k = memo.get(q)
            if k is None:
                mean = [sum(colours[i][c] for i in q) / 4.0 for c in range(4)]
                k = memo[q] = min(range(256), key=lambda j: sum((colours[j][c] - mean[c]) ** 2 for c in range(4)))
            out.append(k)
    head = bytearray(data[:image + 16])
    head[image + 1:image + 4] = (16 + len(out)).to_bytes(3, "little")
    struct.pack_into("<HH", head, image + 4, w // 2, h // 2)
    body = bytes(head) + bytes(out) + data[pal:]
    return body[:4] + struct.pack("<I", len(body)) + body[8:]


def og_picture(disc, code):
    """The course's loading picture as the front end takes it (halve, gs_clut), or None."""
    name = OG_PICTURES.get(code)
    if not name:
        return None
    small = halve(disc.read("DATA/TEXTURES/%s.SSH" % name))
    return gs_clut(small) if small and len(small) <= PICTURE_MAX else None


def og_main(a):
    """--og: an SSX (2000) course's JSON (and picture) beside its worlds."""
    worlds = os.path.join(a.dir, "mount", "DATA", "WORLDS")
    path = os.path.join(worlds, "OG_%s.JSON" % a.code)
    man = json.load(open(os.path.join(a.dir, "ir", "manifest.json")))
    disc, imp = og_disc(a.og, a.tracks)
    picture = og_picture(disc, a.code)
    if picture:
        with open(os.path.join(worlds, "OG_%s.SSH" % a.code), "wb") as f:
            f.write(picture)
    out = {"pack": "ssx", "order": a.order, "engine": "OG_" + a.code, "title": man["title"],
           "description": og_descriptions(disc).get(a.code, OG_NEUTRAL), "modes": imp.offers(a.code),
           "row": json.load(open(os.path.join(a.dir, "report_F.json")))["row"]}
    if os.path.exists(os.path.join(worlds, "OG_%s.SSH" % a.code)):
        out["picture"] = "/DATA/WORLDS/OG_%s.SSH" % a.code
    suffix = {"race": "R", "freestyle": "S", "bigair": "S", "rival": "R", "freeride": "F"}
    if any(not os.path.exists(os.path.join(worlds, "OG_%s_%s.BIG" % (a.code, suffix[m]))) for m in out["modes"]):
        out["unbuilt"] = OG_UNBUILT
    with open(path, "w") as f:
        json.dump(out, f)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("dir")
    ap.add_argument("code")
    ap.add_argument("order", type=int)
    ap.add_argument("--iso", help="the SSX Tricky (USA) image (SSX3_TRICKY_ISO)")
    ap.add_argument("--tracks", default=TRACKS, help="the fork's tools/tracks (default: beside this workspace)")
    ap.add_argument("--og", help="CODE is an SSX (2000) course: the SSX (USA) image (SSX3_OG_ISO)")
    a = ap.parse_args()
    if a.og:
        return og_main(a)
    worlds = os.path.join(a.dir, "mount", "DATA", "WORLDS")
    path = os.path.join(worlds, "TRK_%s.JSON" % a.code)
    man = json.load(open(os.path.join(a.dir, "ir", "manifest.json")))
    old = json.load(open(path)) if os.path.exists(path) else {}
    desc = old.get("description", NEUTRAL)
    if a.iso:
        desc = tricky_descriptions(a.iso, a.tracks).get(a.code, desc)
        picture = tricky_picture(a.iso, a.code, a.tracks)
        if picture:
            with open(os.path.join(worlds, "TRK_%s.SSH" % a.code), "wb") as f:
                f.write(picture)
    out = {"pack": "tricky", "order": a.order, "engine": "TRK_" + a.code, "title": man["title"], "description": desc,
           "modes": list(COURSE_MODES.get(a.code, STANDARD_MODES)),
           "row": json.load(open(os.path.join(a.dir, "report_F.json")))["row"]}
    if os.path.exists(os.path.join(worlds, "TRK_%s.SSH" % a.code)):
        out["picture"] = "/DATA/WORLDS/TRK_%s.SSH" % a.code
    with open(path, "w") as f:
        json.dump(out, f)


if __name__ == "__main__":
    main()
