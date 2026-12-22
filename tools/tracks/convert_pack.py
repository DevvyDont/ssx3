#!/usr/bin/env python3
"""Round TP: converts a whole Track Pack from the player's own disc (docs/tracks/PACKAGING.md).

    python3 -I tools/tracks/convert_pack.py --pack tricky --image IMG --out DIR [--progress] [--force]
    python3 -I tools/tracks/convert_pack.py --pack ssx --image IMG --out DIR
    python3 -I tools/tracks/convert_pack.py --identify IMG          # the image's serial and pack, as JSON
    python3 -I tools/tracks/convert_pack.py --version               # the converter version (manifest "converter")
    python3 -I tools/tracks/convert_pack.py --sources               # the files it hashes (tools/pc/release.sh's)

--pack tricky reads SSX Tricky (USA) (SLUS_203.26: an .iso); --pack ssx reads SSX (2000) (USA) (SLUS_200.95: its
raw MODE2/2352 .bin, its .cue, or a 2048-byte .iso). Each course runs as tools/pc/play.sh's track block does (the
importer, the compiler once per event mode, tools/pc/track_fe.py), so a pack holds the same bytes as the dev flow's
builds/x/tracks. DIR is the pack's folder, a mount of the game's file overlay (host/plat/overlay.c):

    DIR/DATA/WORLDS/<ENGINE>_F.BIG, _R.BIG, _S.BIG, <ENGINE>.JSON, <ENGINE>.SSH   (per course)
    DIR/DATA/AUDIO/TRICKY/<SONG>.MPF, .MUS, MUSIC.INF, MARKERS.INF                 (--pack tricky: its songs)
    DIR/manifest.json                                                              (written after each course)

Converted courses are game data from the player's disc (hard rule 1): never in git, a zip or a download.

- Each course is built in DIR.work/<code>/ (--work), then moved into DIR/DATA/WORLDS: its worlds and picture first,
  its JSON last (the game's Track Packs registry lists a course by its JSON), then the manifest is rewritten
  (atomically) with the courses in place. A crash, a cancel or a failed course never leaves a half-written course
  listed; a failure keeps the courses already done.
- A course already in DIR that the same converter version built (its manifest entry's "converter") with the files the
  manifest lists (their hashes checked) is skipped, unless --force: running the command again after a failure or a
  cancel converts only what is missing or was built by another converter (fork issue #72: an update cancelled or partly
  failed leaves the old converter's courses, and only they are converted again).
- The SSX3+ launcher runs this with --progress --cancel-on-eof (launcher/src/SSX3Plus.Core/Converter.cs): one line
  per event on stdout,
      pack <pack> <courses>            course <i> <n> <ENGINE> <title>     done <i> <n> <ENGINE>
      skip <i> <n> <ENGINE>            failed <i> <n> <ENGINE> <reason>    error <reason>
      finished <done> <failed> <n>
  and it cancels by closing stdin (the course being built is dropped). Exit 0: every course is in place; 1: some
  failed; 2: nothing converted (the image is wrong or unreadable); 3: cancelled.

The manifest (rounds TN and TO depend on its fields):
    {"format": 1, "pack": "tricky" | "ssx", "converter": "<converter version>", "serial": "SLUS_...",
     "tracks": {"<ENGINE>": {"title": "...", "modes": [...], "hash": "<hex>", "files": {"<name>": "<hex>", ...},
                             "order": <n>, "clock": <1/100 s>, "converter": "<converter version>"}},
     "missing": ["<ENGINE>", ...]}
- Round TO (the online hub reads the box's manifests: its lobbies' Track Packs tracks): "order", the course's place
  in its pack's menu (1-based: PACKS' order, its JSON's "order"); "clock", its freestyle world's Showoff clock in
  1/100 s (compile.py mode_view: the IR's race_freestyle rules.time_limit; 0 none, as Tricky's Untracked: no Showoff
  online there).
- "converter": the BLAKE2b-256 (hex) of the converter's sources (converter_files: every .py of tools/tracks but the
  self-tests and dev tools, and tools/pc/track_fe.py), in the content hash's layout over their relative paths. A
  track's "converter" is the one that built it (round MB, fork issue #72; an entry without one, from an older
  converter, counts as another converter's). The pack's is this run's when every course in place is its own, else
  the first other course's in the pack's order ("" when that course's is unknown): a pack an update left half done
  never reads as current (the launcher then offers its update again: launcher/src/SSX3Plus.Core/TrackPacks.cs).
- "hash": the track's content hash: BLAKE2b-256 over its files on the mount (content_hash: the names in sorted order,
  each as its name in UTF-8, a 0 byte, its size as 8 bytes little-endian, then its bytes). "files": each file's
  BLAKE2b-256. A track's files: <ENGINE>.JSON, <ENGINE>.SSH, <ENGINE>_F.BIG, _R.BIG, _S.BIG (those there).
- "missing": the pack's courses not in place (failed, cancelled, not yet converted); [] when the pack is whole.
- Round MI2 (docs/tracks/MUSIC.md): "music", --pack tricky only: SSX Tricky's event songs (music_convert.py
  convert_disc, after the courses; the game lists them in its custom playlist): {"songs": <n>, "hash": <the content
  hash of DATA/AUDIO/TRICKY's files>, "files": {"<name>": "<hex>", ...}, "converter": "<converter version>"}. Built in
  DIR.work/music, then moved into place whole (its MUSIC.INF last); kept when this converter built it and its files
  are intact. A failure is logged and leaves no "music" (the courses' exit code is unchanged). --no-music skips it
  (the race server's packs: songs are presentation only). No progress line of its own. Round MI5: the folder also
  holds MARKERS.INF, the courses' music markers (music_markers.py: the race lines' music codes, presentation beside
  the songs: the courses' files are unchanged).
- Round AK: "board", on a track only: the content hash whose online boards this conversion keeps (BOARDS_KEPT: one
  that changed only what is drawn); none when the track's boards are its own (LEADERBOARDS.md 14.5).
- Round RH1: "replays", on a track only: the content hashes of the earlier conversions whose races this one re-runs
  identically (REPLAYS_KEPT, sorted): a replay or kept input log made on one of them plays and checks on this one (the
  game's viewer, the race server's re-run); none when only its own hash's do (REPLAYS.md 18).
Standard library only; no timestamps or absolute paths in the output.
"""
import argparse
import hashlib
import importlib.util
import json
import os
import shutil
import struct
import subprocess
import sys
import threading

HERE = os.path.dirname(os.path.abspath(__file__))           # tools/tracks
TRACK_FE = os.path.join(HERE, "..", "pc", "track_fe.py")
FORMAT = 1
# Files of tools/tracks that never feed a pack's output (self-tests on synthetic fixtures, development tools)
NOT_CONVERTER = {"selftest.py", "contact_sheet.py", "t0_devcopy.py"}
# Round MI2: the songs' converters, shipped (--sources) but outside the converter version: the songs are presentation
# only, so a change to them never makes the courses "need updating". The songs carry their own version (music_version:
# these and the discs' readers), in the manifest's "music" entry.
MUSIC_SOURCES = {"music_convert.py", "music_og.py", "music_markers.py"}
# Round MI5: the archives' readers the songs' courses' music markers use (music_markers.py), in the songs' version too.
MUSIC_READERS = {"importers/tricky/cofb.py", "importers/tricky/refpack.py", "importers/og/bigf.py"}

# The packs: the disc's serial, the importer, the courses (the importer's names) in the menu's order (track_fe.py's
# ORDER argument: tools/pc/play.sh's TRICKY_ORDER / OG_ORDER), and each course's event modes.
PACKS = {
    "tricky": {
        "serial": "SLUS_203.26", "name": "SSX Tricky", "importer": "importers/tricky/importer.py", "prefix": "TRK_",
        # SSX Tricky's own menu order (play.sh TRICKY_ORDER, without Big Air Dome, which is not converted)
        "courses": ["GARI", "SNOW", "ELYSIUM", "MESA", "MERQUER", "MEGAPLE", "ALOHA", "ALASKA", "UNTRACK", "PIPE",
                    "TRICK"],
        # round MI2: its event songs in DATA/AUDIO/TRICKY (music_convert.py convert_disc)
        "music": {"folder": "TRICKY", "module": "music_convert.py", "disc": "importers/tricky/disc.py",
                  "open": lambda mod, image: mod.Disc(iso=image)},
    },
    "ssx": {
        "serial": "SLUS_200.95", "name": "SSX (2000)", "importer": "importers/og/importer.py", "prefix": "OG_",
        # SSX (2000)'s order (play.sh OG_ORDER): Warm Up, then its track select screen's list
        "courses": ["WARMUP", "SNOW", "ELYSIUM", "MESA", "MERQUERY", "MEGAPLEX", "PIPE", "ALOHA", "UNTRACK"],
        # rounds MO / MI2: its event songs in DATA/AUDIO/SSX2000 (music_og.py convert_disc)
        "music": {"folder": "SSX2000", "module": "music_og.py", "disc": "importers/og/disc.py",
                  "open": lambda mod, image: mod.Disc(image=image)},
    },
}
SERIALS = {"SLUS_203.26": "tricky", "SLUS_200.95": "ssx", "SLUS_207.72": "ssx3"}
# Round AK (the user, 2026-12-17: a fix that changes only what is drawn keeps the records; LEADERBOARDS.md 14.5): a
# conversion listed here keeps the online boards of an earlier one. Per pack and course, {this conversion's content
# hash: the content hash whose boards it keeps} (the manifest's "board"; the hub names its boards by it). Only that
# exact conversion matches: any later change to the course's files makes boards of its own, unless its round adds
# its own line here (to the same kept hash) after checking that the races are unchanged.
BOARDS_KEPT = {
    "tricky": {
        # importer 49 (TRICKY.md 49): drawn-only instances the spline records' old reading hid; from the 0.9.1
        # conversions (converter 5852dbb1). Importer 50 (round AK2, TRICKY.md 50): the solid and hit-taking ones
        # too, the rails in Tricky's modes, Mesa's fallen trees switched on by their trigger; the user, 2026-12-17:
        # kept though the ride changes (the second line of each course). Importer 51 (round PF1, TRICKY.md 51): the
        # ambient emitters and start particles of objects the IR leaves out, drawn and heard only (the sim chunks and
        # the behaviour member identical); kept (the third line; Megaplex's and Untracked's first)
        "TRK_ALASKA": {"e9141f53004511d91e18e2ef56689bbe2d149a32d6e3d73cc7f7d9f7b4929877":
            "4998085f849badc518b45989c741027f53bc6d2e6d83af4826b7a7efbce347b0",
            "ac777dcea6f47c742bceff519eee55ba7f00f8cbc1955a0f12fdea298eaab1a9":
            "4998085f849badc518b45989c741027f53bc6d2e6d83af4826b7a7efbce347b0",
            "25953114063d7ac674083253e2ea3ebfc488779a67a9963c525c2c1035ca2dd6":
            "4998085f849badc518b45989c741027f53bc6d2e6d83af4826b7a7efbce347b0"},
        "TRK_ALOHA": {"d91f3f390535d2beee646e0ab9feea7b860e4cb613e6013a527c2e04db6d2382":
            "54715a162edabc4bf02668ef3ac77e44088fd4dfb56e94c30ac9b71a598a1c16",
            "7ddca6bf054dc49776d4a6ce2c7b0346eb59ce1f5646041056b6faadef2a4e20":
            "54715a162edabc4bf02668ef3ac77e44088fd4dfb56e94c30ac9b71a598a1c16"},
        "TRK_ELYSIUM": {"0a791741c3ef036fae727b4bd82503e70627c32ef3c0738181642bfd79828bed":
            "c0ba00875436d52d2a83859c3b242682c0baa6b457f63f6bd219259722d79c3e",
            "dae437913150923f869806eee9c07c58a8e0cf99eea6c7626b0a111ce3d7eac8":
            "c0ba00875436d52d2a83859c3b242682c0baa6b457f63f6bd219259722d79c3e"},
        "TRK_GARI": {"fcac10ecbba07fa9799b05b24892f4bbe9d8fb11da04a02a5988f62b28da025f":
            "8aaa40d4de50d04bf2d57db2ee356a2c121bc31152a8026f765e0e07efe638f3",
            "696fbc9781547b8217d0aa778e98a518a1cb528635222645bc8bb0e6a079c77a":
            "8aaa40d4de50d04bf2d57db2ee356a2c121bc31152a8026f765e0e07efe638f3"},
        "TRK_MEGAPLE": {"3640d188695cb4ecfbdd0720262dcd2ae90a8c975680e08020749c7db53d46c1":
            "95c3ebb6c52a674743358261fb0e09ca5ef9b448561ed6adbe492b9926253e58"},
        "TRK_MERQUER": {"73d787e29c2c1b9eec1144f6ac7487a7ff6756ab3cf018bf3f9cb0117fa04e6b":
            "e8b4413fc78411a2adf6370e0f8f56d2617458f3dc8d8d517146b616bdbc8045",
            "468f8793041e84d424d016eeb672610bee61eac87ab1f9e0dfbc21d24ba497ad":
            "e8b4413fc78411a2adf6370e0f8f56d2617458f3dc8d8d517146b616bdbc8045"},
        "TRK_MESA": {"dd66c61b279637ee8862aeaa8c19582614ddc1416d5191d9910c4d1b783b1b5d":
            "5c3c125116ee3db04974040588b6959e8fc6b9001f0c61559e259bec46b367e3",
            "c9fb8e24c71ba178d6650ad13746bb55aae58e81379d30dc00a5190048e56eb8":
            "5c3c125116ee3db04974040588b6959e8fc6b9001f0c61559e259bec46b367e3",
            "16ad138d22cdd8a2f2fb2d279dc6d89f29239068ee4a4bafd4fa9583338dd7c7":
            "5c3c125116ee3db04974040588b6959e8fc6b9001f0c61559e259bec46b367e3"},
        "TRK_SNOW": {"191b5d2ea3bb1c814fde16450c6f04f3596c2f6c9d018d7f740138c0361cf3a5":
            "c3b3407556e67f78013a1ddec278e72e124098d6e13ca122fae7334cb9a63c5d",
            "ab4634475e9cba899f6925f05bc557d3ec6592b9318039266b59a86d7711c3f6":
            "c3b3407556e67f78013a1ddec278e72e124098d6e13ca122fae7334cb9a63c5d"},
        "TRK_UNTRACK": {"38e970996148219afee8743bcb72662bd10e7a2aa7f0edbc9342bc9bb019099a":
            "62d32c80a8fbff3fbed020c7757158b2d16f529f1d9c2c8a6d168a14b50345cc"},
    },
}
# Round RH1 (REPLAYS.md 18; LEADERBOARDS.md 14.5): a conversion listed here re-runs the races of earlier ones
# identically, so their replays and kept input logs play and check on it. Per pack and course, {this conversion's
# content hash: [the content hashes whose races it re-runs identically]} (the manifest's "replays"). Unlike a kept
# board, which the user may grant though the ride changes (round AK2), a line here needs the proof that the simulation
# is the same: compare_runs identical on the course (tools/online/compare_runs.py, every field group at every tick of a
# race and of its results' replay, the old conversion's against the new) and a saved log of the old conversion playing
# MATCH on the new one. A round whose conversion changes a listed course adds its own line after its own proof, and
# lists the earlier line's hashes too when its race is the same as theirs (the relation is transitive); else the
# course's older replays end with that conversion (REPLAYS.md 3.1). Never a course's every hash.
REPLAYS_KEPT = {
    "tricky": {
        # importer 51 (round PF1, TRICKY.md 51.4: compare_runs identical on the 4 courses, a saved Megaplex log MATCH):
        # the 0.9.9 conversions (Alaska's and Mesa's importer 50, from 0.9.3 on; Megaplex's and Untracked's the hashes
        # their boards carry). Not Alaska's and Mesa's 0.9.1 / 0.9.2 conversions: importer 50 changed their ride (AK2).
        "TRK_ALASKA": {"25953114063d7ac674083253e2ea3ebfc488779a67a9963c525c2c1035ca2dd6":
            ["ac777dcea6f47c742bceff519eee55ba7f00f8cbc1955a0f12fdea298eaab1a9"]},
        "TRK_MEGAPLE": {"3640d188695cb4ecfbdd0720262dcd2ae90a8c975680e08020749c7db53d46c1":
            ["95c3ebb6c52a674743358261fb0e09ca5ef9b448561ed6adbe492b9926253e58"]},
        "TRK_MESA": {"16ad138d22cdd8a2f2fb2d279dc6d89f29239068ee4a4bafd4fa9583338dd7c7":
            ["c9fb8e24c71ba178d6650ad13746bb55aae58e81379d30dc00a5190048e56eb8"]},
        "TRK_UNTRACK": {"38e970996148219afee8743bcb72662bd10e7a2aa7f0edbc9342bc9bb019099a":
            ["62d32c80a8fbff3fbed020c7757158b2d16f529f1d9c2c8a6d168a14b50345cc"]},
    },
    "ssx": {
        # round BC1 (OG.md 37): Untracked's race and freestyle worlds are new; its Free Ride world, the only one the
        # earlier conversion had (so the only races on it), is byte-identical, and a 0.9.9 Free Ride's log MATCHes
        "OG_UNTRACK": {"0bf1275cef647eff0d03c06fbb85e471c8f4a03ccaad86dc062b100a057a3bd5":
            ["68a5cb490e38cb2e1a998b63e141b95fcfbb6d8e9e977cf5e049e897d344ff03"]},
    },
}
KINDS = (("F", "freeride"), ("R", "race"), ("S", "freestyle"))


class PackError(Exception):
    """The image cannot be converted (wrong disc, unreadable): a sentence for the player."""


# ---- hashes ----

def content_hash(files):
    """BLAKE2b-256 hex over @p files ({name: bytes or path}): sorted names, each UTF-8, a 0, size (u64 LE), bytes."""
    h = hashlib.blake2b(digest_size=32)
    for name in sorted(files, key=lambda n: n.encode("utf-8")):
        data = files[name]
        if not isinstance(data, (bytes, bytearray)):
            with open(data, "rb") as f:
                data = f.read()
        h.update(name.encode("utf-8") + b"\0" + struct.pack("<Q", len(data)))
        h.update(data)
    return h.hexdigest()


def file_hash(path):
    h = hashlib.blake2b(digest_size=32)
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def converter_files():
    """{relative path ('tracks/compile.py', 'pc/track_fe.py'): absolute path} of the converter's sources."""
    out = {}
    for root, dirs, names in os.walk(HERE):
        dirs[:] = sorted(d for d in dirs if d != "__pycache__")
        for n in names:
            if n.endswith(".py") and n not in NOT_CONVERTER and n not in MUSIC_SOURCES:
                full = os.path.join(root, n)
                out["tracks/" + os.path.relpath(full, HERE).replace(os.sep, "/")] = full
    out["pc/track_fe.py"] = os.path.normpath(TRACK_FE)
    return out


def converter_version():
    return content_hash(converter_files())


def music_files_src():
    """{relative path: absolute path} of the songs' converters and the discs' readers they use (round MI2)."""
    names = sorted(MUSIC_SOURCES) + sorted({p["music"]["disc"] for p in PACKS.values() if p.get("music")} |
                                           MUSIC_READERS)
    return {"tracks/" + n: os.path.join(HERE, *n.split("/")) for n in names}


def music_version():
    return content_hash(music_files_src())


# ---- the image ----

def cue_image(path):
    """A .cue's first FILE (the data track's .bin, beside the .cue); any other path as it is."""
    if not path.lower().endswith(".cue"):
        return path
    try:
        with open(path, "r", encoding="latin-1") as f:
            for line in f:
                words = line.strip()
                if words.upper().startswith("FILE"):
                    rest = words[4:].strip()
                    name = rest[1:rest.index('"', 1)] if rest.startswith('"') else rest.split()[0]
                    return os.path.join(os.path.dirname(os.path.abspath(path)), name)
    except (OSError, ValueError):
        pass
    raise PackError("The .cue file names no disc image.")


def read_system_cnf(image):
    """(serial, sector size) from the image's SYSTEM.CNF: an ISO 9660 image of 2048-byte sectors, or a raw 2352-byte
    one (Mode 1 at +16, Mode 2 at +24). Raises PackError with the reason."""
    try:
        size = os.path.getsize(image)
        f = open(image, "rb")
    except OSError as e:
        raise PackError("The disc image cannot be read (%s)." % (e.strerror or e))
    with f:
        layout = None
        for sector, offset in ((2048, 0), (2352, 24), (2352, 16)):
            f.seek(16 * sector + offset)
            pvd = f.read(2048)
            if len(pvd) == 2048 and pvd[0] == 1 and pvd[1:6] == b"CD001":
                layout = (sector, offset)
                break
        if not layout:
            raise PackError("This file is not a PS2 disc image (no ISO 9660 volume).")
        sector, offset = layout
        blocks = struct.unpack_from("<I", pvd, 80)[0]
        if size < blocks * sector:
            raise PackError("The disc image is incomplete: %d of its %d bytes are there." % (size, blocks * sector))

        def extent(lba, length):
            out = bytearray()
            for i in range((length + 2047) // 2048):
                f.seek((lba + i) * sector + offset)
                out += f.read(2048)
            return bytes(out[:length])
        rec = pvd[156:156 + 34]
        root = extent(struct.unpack_from("<I", rec, 2)[0], struct.unpack_from("<I", rec, 10)[0])
        p, cnf = 0, None
        while p < len(root):
            n = root[p]
            if n == 0:
                p = (p // 2048 + 1) * 2048
                continue
            name = root[p + 33:p + 33 + root[p + 32]].split(b";")[0].upper()
            if name == b"SYSTEM.CNF":
                cnf = extent(struct.unpack_from("<I", root, p + 2)[0], struct.unpack_from("<I", root, p + 10)[0])
                break
            p += n
    if cnf is None:
        raise PackError("This disc image has no SYSTEM.CNF: not a PS2 game disc.")
    for line in cnf.decode("latin-1").splitlines():
        k, _, v = line.partition("=")
        if k.strip().upper() == "BOOT2":
            return v.strip().split("\\")[-1].split(";")[0].upper(), sector
    raise PackError("This disc image's SYSTEM.CNF names no boot file.")


def identify(image):
    """{"serial", "pack" ("tricky", "ssx", "ssx3" or ""), "sector"} of @p image (a .cue: its .bin)."""
    image = cue_image(image)
    serial, sector = read_system_cnf(image)
    return {"serial": serial, "pack": SERIALS.get(serial, ""), "sector": sector}


def check_image(pack, image):
    """Raises PackError unless @p image is the pack's disc, in a form its importer reads."""
    info = identify(image)
    want = PACKS[pack]
    if info["serial"] == want["serial"]:
        if pack == "tricky" and info["sector"] != 2048:
            raise PackError("This SSX Tricky image is a raw .bin: save the disc as an .iso instead.")
        return info
    if info["pack"] == "ssx3":
        raise PackError("This is SSX 3's own disc, not %s." % want["name"])
    if info["pack"]:
        raise PackError("This is %s, not %s." % (PACKS[info["pack"]]["name"], want["name"]))
    raise PackError("This disc (%s) is not %s for North America (%s)." % (info["serial"], want["name"],
                                                                          want["serial"]))


# ---- one course ----

class Cancelled(Exception):
    pass


class Runner:
    """Runs the converter's steps as child processes (one interpreter: sys.executable), logs their output."""

    def __init__(self, log):
        self.log = log
        self.cancelled = threading.Event()
        self.child = None
        self.lock = threading.Lock()

    def run(self, args, cwd=None):
        if self.cancelled.is_set():
            raise Cancelled()
        self.log.write("$ %s\n" % " ".join(os.path.basename(a) if os.path.isabs(a) else a for a in args))
        self.log.flush()
        flags = getattr(subprocess, "CREATE_NO_WINDOW", 0)      # Windows: no console window per step
        with self.lock:
            self.child = subprocess.Popen([sys.executable, "-I"] + args, cwd=cwd, stdin=subprocess.DEVNULL,
                                          stdout=self.log, stderr=subprocess.STDOUT, creationflags=flags)
        rc = self.child.wait()
        self.log.flush()
        with self.lock:
            self.child = None
        if self.cancelled.is_set():
            raise Cancelled()
        return rc

    def cancel(self):
        self.cancelled.set()
        with self.lock:
            if self.child:
                self.child.kill()


def tail(log_path, n=1):
    """The last @p n non-empty lines of the log (a failing step's reason)."""
    try:
        with open(log_path, "rb") as f:
            f.seek(0, 2)
            f.seek(max(0, f.tell() - 8192))
            lines = [x.strip() for x in f.read().decode("utf-8", "replace").splitlines() if x.strip()]
    except OSError:
        return ""
    return " / ".join(lines[-n:])


class Scrub:
    """The player's paths out of the log and the progress lines (the image, the pack's folders, the home folder):
    testers post logs."""

    def __init__(self, pairs):
        self.pairs = sorted(((a, b) for a, b in pairs if a), key=lambda ab: -len(ab[0]))

    def __call__(self, text):
        for a, b in self.pairs:
            text = text.replace(a, b)
            if os.sep == "\\":
                text = text.replace(a.replace("\\", "/"), b)
        return text

    def file(self, path):
        try:
            with open(path, "r", encoding="utf-8", errors="replace", newline="") as f:
                text = f.read()
            with open(path, "w", encoding="utf-8", newline="") as f:
                f.write(self(text))
        except OSError:
            pass


def track_files(worlds, engine):
    """{name: path} of track @p engine's files in @p worlds."""
    names = ["%s.JSON" % engine, "%s.SSH" % engine] + ["%s_%s.BIG" % (engine, k) for k, _ in KINDS]
    return {n: os.path.join(worlds, n) for n in names if os.path.isfile(os.path.join(worlds, n))}


def build_course(r, pack, code, order, image, work):
    """Builds course @p code into @p work (ir/, mount/, reports). @return None, or the reason it failed."""
    p = PACKS[pack]
    engine = p["prefix"] + code
    importer = os.path.join(HERE, p["importer"])
    compile_py = os.path.join(HERE, "compile.py")
    if os.path.isdir(work):
        shutil.rmtree(work)
    os.makedirs(work)
    src = ["--iso", image] if pack == "tricky" else ["--image", image]
    which = ["--world", code] if pack == "tricky" else ["--track", code]
    if r.run([importer] + src + which + ["import", "-o", os.path.join(work, "ir")]):
        return "the importer failed: %s" % tail(r.log.name)
    if pack == "tricky":
        modes = [m for _, m in KINDS]
    else:
        modes = load_importer(pack).worlds(code)
    for k, m in KINDS:
        if m not in modes:
            continue
        rc = r.run([compile_py, os.path.join(work, "ir"), "--out", os.path.join(work, "mount"),
                    "--name", "%s_%s" % (engine, k), "--modes", m,
                    "--report", os.path.join(work, "report_%s.json" % k)])
        if rc and (pack == "tricky" or k == "F"):
            return "the compiler failed on its %s world: %s" % (m, tail(r.log.name))
        if rc:          # SSX (2000): a mode's world the compiler refuses is left out (track_fe.py's "unbuilt")
            r.log.write("(%s: no %s world; the course goes on without it)\n" % (engine, m))
    fe = [os.path.normpath(TRACK_FE), work, code, str(order)] + (["--iso", image] if pack == "tricky"
                                                                 else ["--og", image])
    if r.run(fe):
        return "its menu entry failed: %s" % tail(r.log.name)
    if not os.path.isfile(os.path.join(work, "mount", "DATA", "WORLDS", "%s.JSON" % engine)):
        return "its menu entry was not written"
    return None


def place_course(work, worlds, engine):
    """Moves the built course from @p work into @p worlds: the old files out (the JSON first), the new in (the JSON
    last)."""
    old = track_files(worlds, engine)
    json_name = "%s.JSON" % engine
    if json_name in old:
        os.remove(old.pop(json_name))
    for path in old.values():
        os.remove(path)
    built = track_files(os.path.join(work, "mount", "DATA", "WORLDS"), engine)
    os.makedirs(worlds, exist_ok=True)
    for name in sorted(built, key=lambda n: n == json_name):
        os.replace(built[name], os.path.join(worlds, name))


def course_clock(work, engine):
    """Round TO: the course built in @p work's Showoff clock (1/100 s; 0 none): its freestyle world's (compile.py
    mode_view: the IR's race_freestyle rules.time_limit), when that world was built."""
    if not os.path.isfile(os.path.join(work, "mount", "DATA", "WORLDS", "%s_S.BIG" % engine)):
        return 0
    try:
        with open(os.path.join(work, "ir", "race_freestyle.json"), "rb") as f:
            rf = json.loads(f.read().decode("utf-8"))
        return max(0, int(rf.get("rules", {}).get("time_limit", 0)))
    except (OSError, ValueError, TypeError, AttributeError):
        return 0


def track_entry(worlds, engine, order=0, clock=0, version="", pack=""):
    """Track @p engine's manifest entry; @p version: the converter that built it (fork issue #72); "board" when
    BOARDS_KEPT lists this conversion of @p pack's course (round AK); "replays" when REPLAYS_KEPT does (round RH1)."""
    files = track_files(worlds, engine)
    with open(files["%s.JSON" % engine], "rb") as f:
        desc = json.loads(f.read().decode("utf-8"))
    e = {"title": desc.get("title", engine), "modes": list(desc.get("modes", [])), "hash": content_hash(files),
         "files": {n: file_hash(files[n]) for n in sorted(files)}, "order": order, "clock": clock,
         "converter": version}
    board = BOARDS_KEPT.get(pack, {}).get(engine, {}).get(e["hash"])
    if board:
        e["board"] = board
    replays = kept_replays(pack, engine, e["hash"])
    if replays:
        e["replays"] = replays
    return e


def kept_replays(pack, engine, h):
    """REPLAYS_KEPT's hashes for conversion @p h of @p pack's course @p engine, sorted ([]: none listed)."""
    return sorted(set(REPLAYS_KEPT.get(pack, {}).get(engine, {}).get(h, [])) - {h})


def entry_intact(worlds, engine, entry):
    """1 when every file @p entry lists is in @p worlds with that hash (and no other file of the track)."""
    files = track_files(worlds, engine)
    if not entry or sorted(files) != sorted(entry.get("files", {})):
        return False
    return all(file_hash(files[n]) == entry["files"][n] for n in files)


def check_pack(out, version=None):
    """Round TO (the alpha VPS's packs, `ssx3-ops packs-build`): pack folder @p out as convert() leaves it: its
    manifest's format and pack, its converter (@p version when given), no course missing, every track's files there
    with their hashes and no other, the content hash and the fields the hub reads. @return [problems] ([]: intact)"""
    try:
        with open(os.path.join(out, "manifest.json"), "rb") as f:
            m = json.loads(f.read().decode("ascii"))
    except (OSError, ValueError) as e:
        return ["no manifest (%s)" % e.__class__.__name__]
    bad = []
    if m.get("format") != FORMAT or m.get("pack") not in PACKS:
        return ["not a manifest of format %d" % FORMAT]
    if version and m.get("converter") != version:
        bad.append("converter %s, not %s" % (str(m.get("converter"))[:8], version[:8]))
    if version:
        bad += ["%s: built by converter %s" % (e, str(t.get("converter"))[:8])
                for e, t in sorted(m.get("tracks", {}).items()) if t.get("converter") != version]
    if m.get("missing"):
        bad.append("courses missing: %s" % " ".join(m["missing"]))
    worlds = os.path.join(out, "DATA", "WORLDS")
    for engine, entry in sorted(m.get("tracks", {}).items()):
        if not entry_intact(worlds, engine, entry):
            bad.append("%s: its files differ from the manifest" % engine)
        elif entry.get("hash") != content_hash(track_files(worlds, engine)):
            bad.append("%s: its content hash differs" % engine)
        elif not isinstance(entry.get("order"), int) or not isinstance(entry.get("clock"), int):
            bad.append("%s: no order or clock (a converter before round TO)" % engine)
        elif "board" in entry and entry["board"] != BOARDS_KEPT.get(m["pack"], {}).get(engine, {}).get(entry["hash"]):
            bad.append("%s: its kept boards (\"board\") are not this converter's" % engine)
        elif entry.get("replays", []) != kept_replays(m["pack"], engine, entry["hash"]):
            bad.append("%s: its kept replays (\"replays\") are not this converter's" % engine)
    if not m.get("tracks"):
        bad.append("no tracks")
    if m.get("music"):
        if version and m["music"].get("converter") != music_version():
            bad.append("music: built by music converter %s" % str(m["music"].get("converter"))[:8])
        if not PACKS[m["pack"]].get("music") or \
                not music_intact(out, PACKS[m["pack"]]["music"]["folder"], m["music"]):
            bad.append("music: its files differ from the manifest")
    return bad


def write_manifest(out, manifest):
    path = os.path.join(out, "manifest.json")
    data = json.dumps(manifest, indent=1, sort_keys=True).encode("ascii") + b"\n"
    with open(path + ".tmp", "wb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    os.replace(path + ".tmp", path)


def read_manifest(out):
    try:
        with open(os.path.join(out, "manifest.json"), "rb") as f:
            m = json.loads(f.read().decode("utf-8"))
        return m if isinstance(m, dict) and m.get("format") == FORMAT else {}
    except (OSError, ValueError):
        return {}


_importers = {}


def music_files(out, folder):
    """{name: path} of the pack's songs on the mount (DATA/AUDIO/<folder>), as the manifest's "music" lists them."""
    d = os.path.join(out, "DATA", "AUDIO", folder)
    return {n: os.path.join(d, n) for n in sorted(os.listdir(d))} if os.path.isdir(d) else {}


def music_intact(out, folder, entry):
    files = music_files(out, folder)
    return bool(entry) and bool(files) and set(files) == set(entry.get("files", {})) and \
        all(file_hash(files[n]) == entry["files"][n] for n in files)


def load_module(name, rel):
    """tools/tracks/@p rel loaded under its own module name @p name (both packs' readers are disc.py)."""
    if name not in sys.modules:
        spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, *rel.split("/")))
        mod = importlib.util.module_from_spec(spec)
        sys.modules[name] = mod
        spec.loader.exec_module(mod)
    return sys.modules[name]


def convert_music(pack, image, out, work, version, log):
    """Round MI2: the pack's songs (PACKS' "music": its module's convert_disc on the player's disc) built in @p work,
    then moved into DATA/AUDIO/<folder> whole, MUSIC.INF last. @return the manifest's "music" entry (@p version: the
    songs' own, music_version), or None (logged) when they did not convert: the courses never depend on them."""
    m = PACKS[pack]["music"]
    tmp = os.path.join(work, "music")
    try:
        sys.path.insert(0, HERE)                    # music_og.py imports music_convert
        conv = load_module("convert_pack_music_" + pack, m["module"])
        disc = m["open"](load_module("convert_pack_disc_" + pack, m["disc"]), image)
        shutil.rmtree(tmp, ignore_errors=True)
        names = conv.convert_disc(disc, tmp, log=lambda line: log.write("music: %s\n" % line))
    except Exception as e:                          # a song problem never costs the courses
        log.write("music: not converted (%s: %s)\n" % (e.__class__.__name__, e))
        shutil.rmtree(tmp, ignore_errors=True)
        return None
    finally:
        if HERE in sys.path:
            sys.path.remove(HERE)
    dst = os.path.join(out, "DATA", "AUDIO", m["folder"])
    shutil.rmtree(dst, ignore_errors=True)
    os.makedirs(dst)
    for n in names:
        os.replace(os.path.join(tmp, n), os.path.join(dst, n))
    shutil.rmtree(tmp, ignore_errors=True)
    files = music_files(out, m["folder"])
    songs = sum(1 for n in files if n.upper().endswith(".MPF"))     # a map, a stream each; MUSIC.INF, MARKERS.INF
    log.write("music: %d songs in place\n" % songs)
    return {"songs": songs, "hash": content_hash(files),
            "files": {n: file_hash(f) for n, f in files.items()}, "converter": version}


def load_importer(pack):
    """The pack's importer module (its tables: offers), loaded once under its own name."""
    if pack not in _importers:
        path = os.path.join(HERE, PACKS[pack]["importer"])
        spec = importlib.util.spec_from_file_location("convert_pack_importer_" + pack, path)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        _importers[pack] = mod
    return _importers[pack]


# ---- the pack ----

def convert(pack, image, out, work, log_path, force=False, emit=print, runner=None, music=True):
    """Converts every course of @p pack from @p image into @p out. @return the exit code (see the file comment)."""
    p = PACKS[pack]
    try:
        image = cue_image(image)
        info = check_image(pack, image)
    except PackError as e:
        emit("error %s" % e)
        return 2
    version = converter_version()
    scrub = Scrub([(os.path.abspath(image), "<disc>"), (work, "<pack>.work"), (out, "<pack>"),
                   (os.path.dirname(os.path.abspath(log_path)), "<packs>"), (os.path.expanduser("~"), "~")])
    say = emit
    emit = lambda line: say(scrub(line))      # noqa: E731
    worlds = os.path.join(out, "DATA", "WORLDS")
    os.makedirs(worlds, exist_ok=True)
    os.makedirs(os.path.dirname(os.path.abspath(log_path)), exist_ok=True)
    old = read_manifest(out)
    tracks = dict(old.get("tracks", {})) if old.get("pack") == pack else {}
    courses = p["courses"]
    songs = old.get("music") if old.get("pack") == pack and p.get("music") else None
    with open(log_path, "w", encoding="utf-8", newline="\n") as log:
        r = runner or Runner(log)
        r.log = log
        log.write("converter %s, pack %s (%s), %d courses\n" % (version, pack, info["serial"], len(courses)))
        emit("pack %s %d" % (pack, len(courses)))

        def manifest():
            have = {e: t for e, t in tracks.items() if os.path.isfile(os.path.join(worlds, "%s.JSON" % e))}
            missing = [p["prefix"] + c for c in courses if p["prefix"] + c not in have]
            # fork issue #72: the pack is this converter's only when every course in place is
            other = [have[e].get("converter") or "" for e in [p["prefix"] + c for c in courses] + sorted(have)
                     if e in have and have[e].get("converter") != version]
            m = {"format": FORMAT, "pack": pack, "converter": other[0] if other else version,
                 "serial": info["serial"], "tracks": have, "missing": missing}
            if songs:
                m["music"] = songs
            return m
        ok = failed = 0
        try:
            for i, code in enumerate(courses, 1):
                engine = p["prefix"] + code
                entry = tracks.get(engine)
                if not force and entry and entry.get("converter") == version and \
                        entry_intact(worlds, engine, entry):
                    emit("skip %d %d %s" % (i, len(courses), engine))
                    ok += 1
                    continue
                title = (load_importer(pack).WORLDS[code]["title"] if pack == "tricky"
                         else load_importer(pack).TRACKS[code][3])
                emit("course %d %d %s %s" % (i, len(courses), engine, title))
                cwork = os.path.join(work, code.lower())
                why = build_course(r, pack, code, i, image, cwork)
                if why:
                    failed += 1
                    log.write("FAILED %s: %s\n" % (engine, why))
                    emit("failed %d %d %s %s" % (i, len(courses), engine, why))
                else:
                    tracks.pop(engine, None)
                    clock = course_clock(cwork, engine)     # (round TO: before the move empties cwork's mount)
                    place_course(cwork, worlds, engine)
                    tracks[engine] = track_entry(worlds, engine, i, clock, version, pack)
                    if tracks[engine].get("board"):
                        log.write("%s keeps the online boards of %s (BOARDS_KEPT)\n"
                                  % (engine, tracks[engine]["board"][:12]))
                    if tracks[engine].get("replays"):
                        log.write("%s plays the replays of %s (REPLAYS_KEPT)\n"
                                  % (engine, " ".join(x[:12] for x in tracks[engine]["replays"])))
                    write_manifest(out, manifest())
                    ok += 1
                    emit("done %d %d %s" % (i, len(courses), engine))
                shutil.rmtree(cwork, ignore_errors=True)
            if p.get("music") and music:       # round MI2: the songs, after the courses
                mversion = music_version()
                if not force and songs and songs.get("converter") == mversion and \
                        music_intact(out, p["music"]["folder"], songs):
                    log.write("music: %d songs kept\n" % songs["songs"])
                else:
                    songs = convert_music(pack, image, out, work, mversion, log)
                    write_manifest(out, manifest())
        except Cancelled:
            log.write("cancelled\n")
            shutil.rmtree(work, ignore_errors=True)
            write_manifest(out, manifest())
            rc = 3
        else:
            write_manifest(out, manifest())
            shutil.rmtree(work, ignore_errors=True)
            log.write("finished: %d of %d courses in place, %d failed\n" % (ok, len(courses), failed))
            rc = 1 if failed else 0
    scrub.file(log_path)
    emit("finished %d %d %d" % (ok, failed, len(courses)))
    return rc


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--pack", choices=sorted(PACKS))
    ap.add_argument("--image", help="the pack's disc image (.iso, .bin or .cue)")
    ap.add_argument("--out", help="the pack's folder (a mount of the game's overlay)")
    ap.add_argument("--work", help="the courses' build folder (default: OUT.work; deleted at the end)")
    ap.add_argument("--log", help="the log (default: OUT.log)")
    ap.add_argument("--force", action="store_true", help="convert every course, even those already in place")
    ap.add_argument("--no-music", action="store_true", help="leave the pack's songs out (the race server's packs)")
    ap.add_argument("--progress", action="store_true", help="progress lines on stdout (the game's)")
    ap.add_argument("--cancel-on-eof", action="store_true", help="cancel when stdin closes (the game's)")
    ap.add_argument("--identify", metavar="IMG", help="print the image's serial and pack as JSON")
    ap.add_argument("--version", action="store_true", help="print the converter version")
    ap.add_argument("--sources", action="store_true",
                    help="print the converter's sources and the songs' (round MI2), relative to tools/ (the "
                    "release ships exactly these)")
    ap.add_argument("--check", metavar="DIR", help="check pack folder DIR against its manifest (round TO): its "
                    "files, hashes and converter (this one's); prints 'check ok' or the problems")
    a = ap.parse_args(argv)
    if a.check:
        bad = check_pack(a.check, converter_version())
        for b in bad:
            print("check: %s" % b)
        if not bad:
            with open(os.path.join(a.check, "manifest.json"), "rb") as f:
                m = json.loads(f.read().decode("ascii"))
            print("check ok: %s, %d tracks, converter %s" % (m["pack"], len(m["tracks"]), m["converter"][:16]))
        return 1 if bad else 0
    if a.sources:
        for rel in sorted(set(converter_files()) | set(music_files_src())):
            print(rel)
        return 0
    if a.version:
        print(converter_version())
        return 0
    if a.identify:
        try:
            print(json.dumps(identify(a.identify), sort_keys=True))
            return 0
        except PackError as e:
            print("error %s" % e)
            return 2
    if not (a.pack and a.image and a.out):
        ap.error("--pack, --image and --out are needed")
    out = os.path.abspath(a.out)
    work = os.path.abspath(a.work or out + ".work")
    log = os.path.abspath(a.log or out + ".log")

    def emit(line):
        if a.progress:
            sys.stdout.write(line + "\n")
            sys.stdout.flush()
        elif not line.startswith(("course ", "skip ", "done ", "pack ")):
            print(line)
    runner = None
    if a.cancel_on_eof:
        logf = open(os.devnull, "w")
        runner = Runner(logf)

        def watch():        # the raw descriptor: a buffered read would hold sys.stdin's lock at the interpreter's exit
            fd = sys.stdin.fileno()
            try:
                while os.read(fd, 256):
                    pass
            except OSError:
                pass
            runner.cancel()
        threading.Thread(target=watch, daemon=True).start()
    rc = convert(a.pack, a.image, out, work, log, a.force, emit, runner, not a.no_music)
    if not a.progress:
        print("%s: %s (log %s)" % (a.pack, {0: "done", 1: "some courses failed", 2: "not converted",
                                            3: "cancelled"}[rc], log))
    return rc


if __name__ == "__main__":
    sys.exit(main())
