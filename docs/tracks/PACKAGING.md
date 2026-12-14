<!-- Published copy of the working note tracks/PACKAGING.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Track Packs for players (round TP, 2026-12-11; PLAN.md T8's delivery part, decision D3b)

Status: current. SSX (2000) and SSX Tricky courses in a tester's game, converted on the player's PC from the player's
own discs, with nothing to type or install. It ships with release 0.7.0 ("Track Packs"). Base: fork ed5b751c (after
round TF).

## 1. What a player does

1. Puts the SSX Tricky .iso and / or the SSX (2000) .bin + .cue (or .iso) in the SSX 3 .iso's folder, or in a folder
   inside it. Any file name.
2. Opens Select Peak > Track Packs, tab "Tricky" (or "SSX 2000"): the first row reads "Add from disc" and the panel
   "Found SSX Tricky next to your SSX 3 disc. Press X to add its 11 courses (about 400 MB, a few minutes)."
   No image found: "Choose disc image..." opens the system's file dialog (SDL3, asynchronous; .iso / .bin / .cue).
3. Presses X. The row becomes "Adding 3/11", the panel "Converting Elysium Alps: 3 of 11. Press X to cancel; the
   courses already done stay." The menu keeps working (other tabs, back, the map).
4. When it ends the courses are in the list at once (no restart). Next start they are mounted at boot.
5. Later: "Update courses" when a game update brings a new converter (one press, from the remembered image; if the
   image moved, the panel asks for it again and the row is "Choose disc..."); "Add the rest" after a failure or a
   cancel; "Remove courses" (X twice: "Really remove?") deletes the converted folder, never the image.

The paths: the courses in %LOCALAPPDATA%\SSX3\TrackPacks\<pack>\ (DATA\WORLDS\..., manifest.json), the log beside it
(<pack>.log), the images' paths in %APPDATA%\SSX3\disc.ini (tricky_path, ssx_path, beside the clean exe's iso_path).

## 2. The pieces

| Piece | What it does |
|---|---|
| tools/tracks/convert_pack.py | the converter: one pack, every course, from one image (section 3) |
| tools/pc/fetch_deps.sh | pins python.org's embeddable CPython 3.12.10 amd64 (sha256 4acbed6d...; the .sigstore bundle's digest) |
| tools/pc/release.sh | stages converter/python/ (the embeddable package, unchanged), converter/tools/ (exactly `convert_pack.py --sources`), licenses/Python_PSF.txt |
| tools/pc/clean_check.py | --zip: converter/python/ must equal the pin byte for byte; each converter/tools/ member must be a .py of the commit, byte for byte, with no machine path; .ssh / .json / .loc members refused |
| host/plat/discid.c | identifies an image by SYSTEM.CNF's boot serial (2048, 2352 MODE1 / MODE2 layouts; a .cue's .bin), refuses compressed or truncated images, and checks a game file (another region) |
| host/plat/discini.c | disc.ini's keys, read and written atomically (the other lines kept); host/clean/discdata.c now writes iso_path through it |
| host/plat/overlay.c | boot mounts of the installed packs; reserved entries for every pack file; PlatOverlayFill / Unfill (section 4) |
| host/plat/window.c | PlatWindowPickFile / PlatWindowPickResult: SDL_ShowFileDialogWithProperties on the window's thread |
| pc/tracks/packman.cpp | the manager: the converter's discovery, the image search, the child process, the states, the messages |
| pc/tracks/packs.cpp | PcPacksRescan: the registry read again after a pack changed |
| pc/fe/trackpacks.cpp | the action rows, the panel's text, the help line, a poll each frame |
| tools/pc/release_README.txt | the testers' section 9, "Track Packs" |

## 3. The converter and the manifest

`python3 -I tools/tracks/convert_pack.py --pack tricky|ssx --image IMG --out DIR [--progress] [--force]` (the docstring
has the rest; `--identify IMG`, `--version`, `--sources`). Each course runs as play.sh's track block (the importer, the
compiler once per event mode, track_fe.py) in DIR.work/<code>/, then moves into DIR/DATA/WORLDS with its JSON last; the
manifest is rewritten atomically after each course. A course already in place that the same converter version built
(its entry's "converter", round MB) with the listed hashes is skipped (a failed or cancelled run resumes, and an update
cancelled or partly failed converts the old converter's courses again: fork issue #72); `--force` converts all.
Progress lines on stdout (`pack`, `course i n ENGINE title`, `done`, `skip`, `failed i n ENGINE reason`, `error
reason`, `finished ok failed n`); the game cancels by closing stdin. Exit 0 all, 1 some failed, 2 nothing (wrong /
unreadable image), 3 cancelled. The log (DIR.log) names no path of the player's: the image is `<disc>`, the folders
`<pack>` / `<packs>`, the home `~`.

The manifest, `DIR/manifest.json` (indent 1, sorted keys):

    {"format": 1, "pack": "tricky", "converter": "<hex>", "serial": "SLUS_203.26", "missing": [...],
     "tracks": {"TRK_GARI": {"title": "Garibaldi", "modes": ["race", ...], "hash": "<hex>",
                             "files": {"TRK_GARI.JSON": "<hex>", ...}, "order": 1, "clock": 0,
                             "converter": "<hex>"}, ...}}

- **The content hash** ("hash"; BRIEF_TN's definition): BLAKE2b-256 over the track's files in sorted name order, each
  as its name in UTF-8 (the bare file name, e.g. `TRK_GARI_R.BIG`), a 0 byte, its size as u64 little-endian, then its
  bytes. The files: `<ENGINE>.JSON`, `<ENGINE>.SSH`, `<ENGINE>_F/_R/_S.BIG` that exist. "files" holds each file's
  BLAKE2b-256.
- **The converter version** ("converter"): the same hash over the converter's sources (`--sources`: every .py of
  tools/tracks but selftest / contact_sheet / t0_devcopy / validate_obj, named `tracks/<path>`, plus `pc/track_fe.py`).
  The release ships exactly those files, so the version a tester's game computes equals the build machine's. A pack
  whose manifest names another version is "needs updating".
- **Each course's converter** (a track's "converter", round MB, fork issue #72): the version that built it; an entry
  without one (a converter before round MB) counts as another version's. The pack's "converter" is the current
  version only when every course in place was built by it, else the first other course's (in the pack's order; ""
  when unknown), so a pack an update left half done stays "needs updating" and Update courses converts only its old
  courses. Before, the manifest took the new version after the first course of an update: a cancel at the 4th of 11
  left 8 old courses that every later run skipped (a stand-in converter test: 0 converted on the next run; now 8).

## 4. Mounting while the game runs

The game's CD file table is built once (CDVD_buildFileTable), sorted by name hash, and an open file is its entry
number: every read looks the entry up by number (FILEDEV_readreq). It can't be rebuilt or grown while files are open.
So, when the converter is present (the menu can convert) and SSX3_MOUNTS is unset, the overlay reserves at boot an
entry for every file a pack can hold (20 courses x 5 files = 100 paths; the table holds 263 of 500): a mount's file,
or a placeholder of size 0. After a conversion, PlatOverlayFill(dir) gives the new files extents past the last sector
and rewrites the reserved entries in place (CDVD_findFileEntry: {hash, sector, size}); entry numbers never change.
PlatOverlayUnfill empties them before a conversion or a removal. PcPacksRescan then lists the JSONs again (refused
while a pick is in play). Without the converter (the race server, Linux tests) nothing is reserved, and SSX3_MOUNTS
(the dev flow, play.sh) turns the whole manager off, so tests that set it behave as before.

## 5. The manager (pc/tracks/packman.cpp)

- **Discovery** (a thread at the first Track Packs screen): `--version` once; the images disc.ini remembers; else every
  file >= 128 KB with an image extension (.iso .bin .cue .img, any case) in the SSX 3 image's folder and its direct
  subfolders, identified by serial (never by name). Tricky must be a 2048-byte image (its importer reads only those).
- **Checks before converting** (each a panel message): SSX 3's own disc; the other pack's disc ("Add it in the ...
  tab"); another region (the serial or the game-file check); an unknown serial; a compressed or incomplete image; a
  raw .bin of Tricky.
- **The child:** Windows, CreateProcessW suspended, CREATE_NO_WINDOW, in a job object with KILL_ON_JOB_CLOSE (a game
  crash ends it), only its own pipe handles inherited; Linux, posix_spawnp. A thread reads the progress lines. Cancel
  closes stdin; after 5 s the job is ended. The end is handled on the game's thread: the manifest read, the pack
  filled, the registry rescanned, the message set ("11 SSX Tricky courses added.", or the failing course and the log).
- **States:** none, ready, partial (some courses), outdated (another converter version), converting.
- **Test switches:** SSX3_CONVERTER (the script; Linux needs it), SSX3_PYTHON (the interpreter), SSX3_PACKS_DIR (the
  packs' folder; else SSX3_SAVE_DIR/TrackPacks when that is set, else %LOCALAPPDATA%\SSX3\TrackPacks), SSX3_PACK_PICK
  (answers the file dialog once; "cancel" cancels).

## 6. Gates (2026-12-11; fork ed5b751c + this round, a dry-run release zip from it)

Windows runs: the release zip unzipped into a scratch folder of %TEMP%, hidden, with APPDATA and LOCALAPPDATA pointed at
empty scratch folders (a new user; the clean exe's disc.ini holding only iso_path, as 0.6's first start leaves it),
the discs copied into scratch folders (SSX 3 and Tricky side by side, SSX (2000) elsewhere). Frames in
play/review/tp/.

1. **Walk-through:** Track Packs > Tricky: "Found SSX Tricky next to your SSX 3 disc", X, 11 courses, the list filled
   with no restart, Garibaldi raced to the finish (autopilot, P1); then SSX 2000 > "Choose disc..." (SSX3_PACK_PICK
   answers the dialog with the .cue), 9 courses, Snow Dream raced to the finish (P1). disc.ini then holds iso_path,
   tricky_path and ssx_path. Repeated with the final zip after round TF: Tricky added in 105 s (a build ran beside
   it), Garibaldi raced to the finish (P2); SSX (2000) added in 140 s, Snow Dream raced to the finish (P1).
2. **Failure paths, none crashed:** SSX 3 picked as Tricky: "That is SSX 3's own disc, not SSX Tricky. Choose your SSX
   Tricky disc image."; a truncated Tricky .iso: "The disc image is incomplete: only 700 of its 2767 MB are there.";
   a cancel 25 s in: exit 3, 1 course kept, "Cancelled: 1 of 11 courses are here. Add the rest any time.", rows
   "Add the rest" / "Remove courses"; the image moved: the row "Choose disc...", the panel "Your SSX Tricky disc image
   is not where it was. Choose it again..."; a converter update (a line added to the shipped convert_pack.py):
   "Update courses", one press, 11 courses converted again, their entries identical to Linux's (only "converter"
   differs); Remove (X twice): the folder and its log deleted, the tab back to "Add from disc".
3. **Windows (embeddable CPython 3.12.10) and Linux (3.12.3) give byte-identical manifests for all 20 courses**:
   converter 9e593591 (fork ce51fc38) and again 6a02f331 (after round TF, which changes SSX (2000)'s output):
   identical for both packs both times. Nothing needed fixing (the converter sorts every listing and writes no paths
   or times).
4. **Time:** Windows, Tricky 92 s and SSX (2000) 125 s on an idle PC (105 s for Tricky with a build running); Linux 82
   s and 99 s. 396 MB and 209 MB. A progress line per course (`course`, then `done`); the row and the panel follow it.
5. **clean_check --zip: OK (0 problems).** New members: converter/python/ (35 files, 22,501,299 bytes unpacked, the pin
   byte for byte), converter/tools/ (57 .py, 1,068,463 bytes, the commit's, no machine paths), licenses/Python_PSF.txt.
   The zip: 16,392,121 bytes (0.6.2's: 4,898,450; +11.5 MB, nearly all CPython).
6. **Checks:** fmt 0 SHORT; pun 91 283 55 0 1 (the baseline); override 0 findings; the -O0 host links on Linux and
   win32, the determinism audit 0 findings, traps 0, ODR 4 (the baseline), ctor_order OK; the classic race identical
   (3000 ticks), layout OK; the -O2 win32 client and Linux server (the release) link; elf_check: the plain build's
   checksum OK, the hybrid byte-identical. The dev flow (play.sh's SSX3_MOUNTS) is unchanged: no manager, no
   reservations, the tracks listed as before.

## 7. Open items

- The real file dialog was answered by SSX3_PACK_PICK in the hidden runs; a person should press the "Choose disc..." row
  once in a visible window (in exclusive fullscreen the game leaves it for the dialog).
- An update empties the pack's list while it converts again (the old files are unfilled first); keeping the old
  courses until the new ones are in would need per-course swaps.
- Refused for now: SSX Tricky as a raw .bin / .cue (its importer reads 2048-byte sectors only) and other regions' discs
  (their serials, once tested).
- Linux has no packaged converter (SSX3_CONVERTER only): fine for the race server.
- Online (A7, rounds TN / TO): the manifest's content hash names each file by its bare name; TN's C++ hash must use the
  same names, or this definition changes in both.
- A pack folder given to SSX3_MOUNTS mounts its manifest.json too (a harmless conflict line in the log).
