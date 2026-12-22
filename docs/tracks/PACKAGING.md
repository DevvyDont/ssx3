<!-- Published copy of the working note tracks/PACKAGING.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Track Packs for players (round TP, 2026-12-11; PLAN.md T8's delivery part, decision D3b)

Status: current. SSX (2000) and SSX Tricky courses in a tester's game, converted on the player's PC from the player's
own discs, with nothing to type or install. It ships with release 0.7.0 ("Track Packs"). Base: fork ed5b751c (after
round TF).

**Since round TPC (2026-12-15, fork issue #87; section 8): the game only reads the packs.** The SSX3+ launcher finds
the discs, converts, updates and removes the packs (round L1b, notes/launcher/DESIGN.md 1.2); the game's Track Packs
menu lists the installed courses for selection and says when a pack needs the launcher. Sections 1, 4 and 5 describe
round TP's game-side management, removed in TPC (history); the converter (section 3) and the packs' folder, manifest
and mounts at boot are unchanged.

## 1. What a player did in the game (round TP; removed in round TPC: the launcher does it, section 8)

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

- **The kept boards** ("board", round AK): on a track that BOARDS_KEPT lists (round AK: a conversion that changes
  only what is drawn; round AK2, importer 50: the user, 2026-12-17: kept though the ride changes, the second line of
  each of the 7 courses; round PF1, importer 51: the fans' effects, drawn and heard only, the ride unchanged: a line
  on Alaska, Megaplex, Mesa and Untracked, TRICKY.md 51.5), the content hash whose online boards it keeps
  (LEADERBOARDS.md 14.5); absent otherwise.
  Several conversions may name the same board (Alaska's importer 49 and 50 both keep 0.9.1's). The game reads only
  "hash".
- **The kept replays** ("replays", round RH1): on a track that REPLAYS_KEPT lists, the sorted content hashes of
  earlier conversions whose races this one re-runs identically (proven: compare_runs on the course and an old log's
  MATCH; LEADERBOARDS.md 14.5, REPLAYS.md 18); absent otherwise. The game (the replay viewer, the Replays tab's
  course check: pc/net/track.cpp `PcNetTrackReplayKept`, `PcNetTrackReplaysListed`) and the race server's re-run
  read it, and trust it only when the track's files hash to its "hash"; check_pack refuses a list the converter does
  not make. Round PF1's 4 courses carry one (Alaska, Megaplex, Mesa, Untracked: their 0.9.9 conversions).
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

## 4. Mounting while the game runs (round TP; removed in round TPC: the packs change only between runs)

The game's CD file table is built once (CDVD_buildFileTable), sorted by name hash, and an open file is its entry
number: every read looks the entry up by number (FILEDEV_readreq). It can't be rebuilt or grown while files are open.
So, when the converter is present (the menu can convert) and SSX3_MOUNTS is unset, the overlay reserves at boot an
entry for every file a pack can hold (20 courses x 5 files = 100 paths; the table holds 263 of 500): a mount's file,
or a placeholder of size 0. After a conversion, PlatOverlayFill(dir) gives the new files extents past the last sector
and rewrites the reserved entries in place (CDVD_findFileEntry: {hash, sector, size}); entry numbers never change.
PlatOverlayUnfill empties them before a conversion or a removal. PcPacksRescan then lists the JSONs again (refused
while a pick is in play). Without the converter (the race server, Linux tests) nothing is reserved, and SSX3_MOUNTS
(the dev flow, play.sh) turns the whole manager off, so tests that set it behave as before.

## 5. The manager (pc/tracks/packman.cpp; round TP's, its conversion side removed in round TPC: section 8)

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

- **The songs** ("music", round MI2; tracks/MUSIC.md 2): --pack tricky and --pack ssx convert their event songs after
  the courses into DATA/AUDIO/TRICKY and DATA/AUDIO/SSX2000 (`{"songs", "hash", "files", "converter"}`, the songs' own
  version: their converters are outside the courses' one); `--no-music` leaves them out (the race server's packs).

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

## 8. Round TPC: the game reads, the launcher writes (2026-12-15, fork issue #87)

Fork issue #87, from the user's 0.8.0 play test: the launcher converts and updates the packs, so the game's Track
Packs menu no longer needs its import, update or removal management. Found at the round's start: the 0.8.0 launcher
(1.0.0) did none of it yet (L1b was planned as its first update); the user then had L1b built alongside (round L1B),
and 0.8.1 ships both. The user's decision supersedes DESIGN.md's Q-L7 (the menu keeping its actions): the game never
converts, updates or removes a pack; it is only a reader (DESIGN.md 1.3).

**Removed from the game** (fork, base ebbaa689):
- pc/fe/trackpacks.cpp: the pack bar (Add from disc, Choose disc..., Adding n/m and its cancel, Update courses, Add the
  rest, Remove courses and its second press, Looking... / Waiting...), its texts, help lines and the converter log's
  path. In its place, on the SSX Tricky and SSX (2000) tabs: a note at the sheet's foot when the installed pack needs
  the launcher ("These SSX Tricky courses need updating. Open the SSX3+ launcher to add or update Track Packs.", or
  "10 of 11 SSX Tricky courses are here. ..."; amber, one or two lines, not focusable), and on an empty tab "No SSX
  Tricky courses yet." with "Open the SSX3+ launcher to add or update Track Packs." (the help line too). A ready pack
  shows no note: the grid takes the sheet's whole height.
- pc/tracks/packman.cpp / .h: the disc search (remembered images, the walk beside the SSX 3 image), the disc checks
  and their sentences, the file dialog's answer (SSX3_PACK_PICK), the converter's discovery (SSX3_CONVERTER,
  SSX3_PYTHON, `--version` at the menu's first open), the conversion runner and its reader thread, cancel, remove,
  the log scrub of the images' paths, the reserved file-table entries (PcPackmanReservations), and round TL's stop of
  the thumbnails' run before a conversion or a removal (StopThumbRun: nothing in the game replaces the packs' files
  now). PcPackmanAvailable / Start / Poll / Add / Pick / Cancel / Remove / ConverterVersion / LogShown are gone.
- host/plat/discid.c / .h (only the search used them; the launcher identifies discs with the converter's
  `--identify`), host/plat/window.c's file dialog (PlatWindowPickFile / PlatWindowPickResult), host/plat/overlay.c's
  placeholders and mid-run fills (PlatOverlayFill / PlatOverlayUnfill; section 4), pc/tracks/packs.cpp's
  PcPacksRescan. A release install's file table no longer holds the 100 placeholder entries: it is the dev flow's and
  the race server's (the mounted files' sectors are unchanged: placeholders never had extents).
- pc/hub/hubtracks.cpp (round HUI's area, two strings): "Your SSX Tricky pack needs updating: open the SSX3+ launcher
  to update it." and "You need SSX Tricky for Garibaldi: add it in the SSX3+ launcher." (were "... in Track Packs
  (main menu)").
- tools/pc/release_README.txt section 9 and release_README_launcher.txt section 2: the launcher adds, updates and
  removes the packs; the menu lists them.

**Kept, as L1b relies on them** (the game's side of the contract):

| Entry point | Where | What L1b does with it |
|---|---|---|
| The packs' folder: `%LOCALAPPDATA%\SSX3\TrackPacks\<pack>` (`ssx`, `tricky`); `SSX3_PACKS_DIR`, else `SSX3_SAVE_DIR\TrackPacks` | packman.cpp FindRoot / PackDir | the launcher converts into it (in place, under the writer lock, never while a game of its install runs) |
| `PcPackmanBootMounts(mount)`: every `<pack>` folder holding `manifest.json` mounted at boot (not with `SSX3_MOUNTS`) | packman.cpp, called by host/plat/overlay.c ReadMounts | L1b adds the reader lock here (`<pack>.lock`, share-read; 2 s of retries; a pack the writer holds is skipped and logged) |
| `manifest.json` read by the game: the courses in "tracks", "missing", the top-level "converter" | packman.cpp ReadManifest; pc/hub/hubtracks.cpp ManifestHash (the content hashes for `PUT /v1/me/tracks`) | the converter writes it (#88's resume fix keeps the top-level "converter" old until every course carries the new one) |
| `release.txt` beside ssx3.exe, its `converter=` line: this version's converter | packman.cpp ReadRelease (new in TPC) | the same line the launcher reads (LauncherFiles.cs ReleaseInfo); a pack whose manifest names another reads "needs updating" in the menu |
| `PcPackmanGet(pack, &info)`: none / ready / partial / outdated | packman.h | the menu's note; L1b may show the same states |
| `PcPackmanThumbs()` and StartThumbRun's 15 environment variables (SSX3_THUMBS=stale ...), ChildStart's inherit list and job | packman.cpp | L1B: `--thumbs-run` sets that list inside the game (pc/tracks/packlock.cpp); StartThumbRun starts `ssx3.exe --thumbs-run`, ChildStart lost its environment block |
| `PcPackmanGeneration()` | packman.h, read by pc/hub/hubtracks.cpp PcHubInstalledTracks | constant for a run now (the packs never change mid-run) |
| disc.ini's `tricky_path` / `ssx_path` (and `iso_path`) | host/plat/discini.c (L1B removed PlatDiscIniGet: no caller); host/clean/discdata.c keeps the other lines when it writes iso_path | the launcher reads and writes them (DiscIni.cs, discini.c's rules, its tests); the game no longer reads them |
| The converter in the release: `converter\python\python.exe -I converter\tools\tracks\convert_pack.py`, `--progress`, `--cancel-on-eof`, `--identify`, `--version` | tools/pc/release.sh (unchanged), tools/tracks/convert_pack.py (#88's fix: round MB's, in 0.8.0; L1B's test: selftest.py) | the launcher runs it; the game never does |
| The hub's packs check: `kPcHubNeedsPack` / `kPcHubNeedsUpdate` and their sentences | pc/hub/hub.h, hubtracks.cpp PcHubNeedsFix | the sentences now point at the launcher |

**Not in the game any more, for L1b to own:** the disc search and its refusals, the conversion (progress, cancel,
resume, its log), removal, the writer lock. Nothing of the game's own writer path (DESIGN.md 1.3's "Its own
conversion or removal ...") is needed.

**Proof** (Windows D3D11, 1920 x 1080 and 1440 x 1080, hidden; a scratch packs folder with SSX Tricky converted on
Linux from the user's disc, converter f4a3ee28; the base exe laid out as the release with converter\ beside it, the
new one with a release.txt; frames in ~/ssx-scratch-backup/tpc/final/shots/, never in git): before / after for an
installed pack (Remove courses -> no bar), no packs (Choose disc... -> the launcher line), out of date (Update courses
-> the note), and after only a partial pack (10 of 11) and the note at 4:3 (two lines). A race on Garibaldi from the
menu with the packs mounted at boot (no SSX3_MOUNTS), autopilot, to the finish (P2). Online: track_check.sh on TRK_GARI
(loopback race, -O2: PASS, 617 hashes checked, 0 bad) and a sync test on it through the boot mounts (SSX3_PACKS_DIR: 0
failures over 4,171 rollbacks). The launcher's tests (launcher/build.sh test: 156 + 2 passed); elf_check
byte-identical; fmt, pun (at the baseline), override, trap, ODR, ctor; the determinism audit at -O0 and -O2 on both
targets (0 findings); the classic race identical at -O0 and -O2; net_selftest; win32, Linux and server builds link.

**Round L1B on this contract** (2026-12-15, fork issue #89, on TPC's commit; launcher 1.1.0):
- PcPackmanBootMounts takes each pack's reader lock first (pc/tracks/packlock.cpp PcPackReadLock: Windows
  GENERIC_READ + FILE_SHARE_READ, Linux flock LOCK_SH; every 100 ms for 2 s); a pack the launcher's writer holds is
  not mounted and its log line names the launcher; `PcPackHeld(pack)` says so for the menu (TPC's menu
  does not show it yet: the launcher converts only while no game of its install runs, so a game started by hand
  during a conversion is the one case).
- The packs' folder rule is one function, PcPackRoot (packlock.cpp), for FindRoot and the thumbnails' run.
- The thumbnails' run: `ssx3.exe --thumbs-run` (StartThumbRun's or the launcher's) sets StartThumbRun's list itself
  at its start, names its save folder `TrackPacks\thumbrun` and copies the player's disc.ini into it, so a run the
  launcher starts finds SSX 3's image as a game-started one does (that one passes SSX3_ISO). **Round AV2
  (2026-12-21; port/ANTIVIRUS.md 7):** the game no longer starts it (StartThumbRun, ChildStart and PcPackmanThumbs
  gone): the launcher runs it after its conversions and at any start where a picture may be stale or missing
  (THUMBNAILS.md 4).
- The game's mutex `Local\SSX3.Game` (pc/launcher.cpp; not in the thumbnails' run): the launcher's GameGuard sees a
  game started by hand. `SSX3_LAUNCHER` set: the hub's "old build" popup (HTTP 426) offers "Close SSX 3 and update?"
  and exits 20 (the launcher's update); started by hand it opens the website's /get page.
- convert_pack.py's docstring still says "The game runs this" (its lines 28 and 49): the converter version hashes its
  sources, so rewording it would make every player convert again for nothing; it waits for the next converter change
  (TODO.md (private notes)).
- The launcher's side (DESIGN.md 1.2's "As built"): Settings > Games (Discs and Track Packs until 1.4.0), Home's Track Packs panel,
  the first start's offer, conversions before Play with "Play now: finish next time", the thumbnails' run.
