<!-- Published copy of the working note port/SAVE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# PC port saves (plat/save, round P9)

Round P9 (2026-12-03). The port keeps what the game writes to its memory card: libmc, the PS2 SDK's memory-card
library, is served from a folder on the host (a "folder memory card", as PCSX2 has). The game's own card code runs
unchanged on top of it: `cPS2MemCard`, the save / load overlays (`cMCOverlayManager`) and DirtySock's `sharedlogin`
records. Read with PLATFORM.md (`plat/save`), BOOT.md (crashes 28 and 31) and INPUT.md (scripted input).

Code: `host/plat/memcard.c` (libmc) and `host/plat/savefs.c` / `savefs.h` (host files: UTF-16 paths on Windows,
crash-safe writes). The PS2 build compiles neither.

## Decision: libmc over a folder, not a cPCMemCard

The brief's recommendation, kept:

- A `cPCMemCard` at `cMemCard_CreateInstance` would replace about 60 `cPS2MemCard` methods. It would also have to
  redirect the 17 direct `cPS2MemCard` calls in `sharedlogin`.
- Serving libmc instead leaves all of that as the game's code. The replacement is 13 C functions with documented
  semantics: the EE half of libmc is matched C in `src/seg/seg_2FE810.c`.
- The files keep the PS2's bytes. A save can move between the port, PCSX2 and a real card with a tool (below).

## Where saves live

| Host | Folder |
|---|---|
| any | `SSX3_SAVE_DIR`, when set |
| Windows | `%APPDATA%\SSX3` (UTF-16 path, so a non-ASCII user name works) |
| Linux | `$XDG_DATA_HOME/ssx3`, else `~/.local/share/ssx3` |

Inside it, `mc0/` is the card in port 0. It is always inserted and formatted, and it is created when missing. `mc1/`
is port 1, inserted only with `SSX3_MC1=1`; otherwise port 1 is empty, as on most consoles. Card directories are host
directories, and card files are host files with the PS2's bytes.

The game's saves:

| Card directory | Files | What |
|---|---|---|
| `BASLUS-20772-SET0001` | `icon.sys` 964, `ssx1.ico` 73,144, `BASLUS-20772-SET0001` 3,276 bytes | options and the track records ("Options" in the card list), 81 KB |
| `BASLUS-20772-GAMnnnn` | `icon.sys`, `ssx1.ico`, the profile | a career profile (`cBESaveInterface_getSaveProfileSize`), up to 6 |
| `BASLUS-20772-REPnnnn` | `icon.sys`, `ssx1.ico`, 0x80000 bytes | a replay, up to 4 |

## Environment

| Variable | Effect |
|---|---|
| `SSX3_SAVE_DIR=path` | the save folder (above). **Every test run sets it to a scratch folder.** |
| `SSX3_MC1=1` | inserts the port 1 card (`<save dir>/mc1`) |
| `SSX3_MC_LOG=1` | logs every card call and its result. It also lists the card's contents (names, sizes, whether each save directory has `icon.sys`) at boot and after each change. |
| `SSX3_MC_DELAY_MS=n` | a slow card for tests: each command stays "running" in `sceMcSync` for n ms of EE time |

## libmc calls

libmc is asynchronous. A call starts one command and returns 0. It returns a negative code when the command could not
start: -200 while another command is pending (libmc's lock semaphore), -210 for an empty path. `sceMcSync` then
reports the command's number and result.

Here the work is done when the call starts, and `sceMcSync` reports it as finished at the first poll (1), or
returns -1 when nothing is pending. With `SSX3_MC_DELAY_MS`, the poll returns 0 ("running") until the delay has
passed. Result codes follow mcman's: -1 a card not reported before, -3 full, -4 no such entry, -5 denied, -6 directory
not empty, -7 no free descriptor, -10 no card.

| Call | Number | What the folder card does | Result |
|---|---|---|---|
| `sceMcInit` | | finds the save folder, makes `mc0/`, runs the boot recovery (below) | 0 |
| `sceMcGetInfo` | 1 | type 2 (PS2), free clusters counted from the files, formatted | 0, -1 the first time, -10 no card |
| `sceMcOpen` | 2 | reads the whole file into memory. Mode bits: 1 read, 2 write, 0x200 create (the file is created empty at once, as on a card), 0x400 truncate. Without 0x400 an existing file keeps its length, as on a card. | descriptor 0..2, or -4 / -7 |
| `sceMcClose` | 3 | writes the file if it changed (crash-safe), frees the descriptor | 0 |
| `sceMcSeek` | 4 | origin 0 start, 1 current, 2 end | the new position |
| `sceMcRead` | 5 | from memory | bytes read |
| `sceMcWrite` | 6 | to memory, growing the file; -3 when the card would be full | bytes written |
| `sceMcFlush` | 10 | writes the file if it changed (crash-safe) | 0 |
| `sceMcMkdir` | 11 | one directory | 0, or -4 when the entry exists (cPS2MemCard state 36 ignores -4) |
| `sceMcGetDir` | 13 | the entries of the pattern's directory whose names match its last component (`*`, `?`), in name order, "." and ".." first. Each is a 64-byte `sceMcTblGetDir`: times (Japan time, like the PS2's clock), size (a directory: its entry count), attributes 0x8427 (directory) / 0x8497 (file). | the number of entries, or -4 (no such directory) |
| `sceMcDelete` | 15 | a file, or a directory with no entries (see "Replacing a save") | 0, -4, -5 (file open), -6 |
| `sceMcFormat` | 16 | **stub (aborts):** the folder card is always formatted. The game formats only an unformatted card (state 17). | |
| `sceMcGetDir` mode != 0 | | **aborts:** the game never continues a listing | |

The game links none of the other libmc calls (`sceMcChdir`, `sceMcRename`, `sceMcSetFileInfo`, `sceMcUnformat`,
`sceMcGetEntSpace`, `sceMcGetSlotMax`, `sceMcChangeThreadPriority`, `sceMcEnd`, `sceMcUdCheckNewCard`): their EE code
in seg_2FE810.c is unreferenced. The host link probe (`host/stubs/save.c`) lists the 13 calls that are referenced.

**Free space.** An empty card has 8,000 free 1 KB clusters. Usage is counted as mcman counts it: each file's clusters,
plus each directory's entry table (512 bytes an entry, "." and ".." included), plus the root's entries beyond its
first cluster. The options save then takes 81 clusters: 7,919 free. That equals the game's own estimate,
`cPS2MemCard_SpaceRequired` (ceil(3276 / 1024) + 77), so its "does it fit" checks agree with the card.

**Names.** A card name is 1..31 characters. A name the host cannot hold (`\ : " < > |`, control characters, a
trailing dot or space) or one that ends in the host's own suffixes (`.ssx3tmp`, `.ssx3old`) is "no such entry" (-4).
Host files with such names are not shown to the game.

## Crash safety

- **One file.** A file reaches the disk on `sceMcClose` / `sceMcFlush` through `SaveFsWriteAtomic`:
  1. write `<file>.ssx3tmp`;
  2. flush it (`fsync`, or `FlushFileBuffers` on Windows);
  3. rename it over the file (`rename`, or `MoveFileExW` with `REPLACE_EXISTING | WRITE_THROUGH`);
  4. on POSIX, `fsync` the directory.

  So each file holds either its old bytes or the new ones. The next boot deletes any `.ssx3tmp` left behind.
- **Replacing a save.** `cPS2MemCard` overwrites a save by deleting its files and its directory (states 54-59). Then a
  getinfo, then it makes the directory and writes the new files (states 36-51 and 22-24). On a real card, a crash
  between the deletion and the last write loses the old save.

  Here, a deleted file or directory is renamed to a hidden `<name>.ssx3old` until the next card command shows what
  the deletion was for:
  - A mkdir of the same directory starts a **replacement**. It completes when the new directory holds every file the
    old one had, and none is open. Only then is the old copy deleted.
  - Any other command makes the deletion final. A getinfo poll counts only once the deletion is 2 s old.
- **Boot recovery** (`sceMcInit`, `Recover`):
  - An unfinished replacement goes back to the old save: the new directory is deleted and `.ssx3old` is renamed back.
  - A deletion that was cut off is undone.
  - A kept file whose name was written again completely is dropped.

  So a crash while a save is replaced leaves the old save or the new one. A crash while a brand-new save is written
  leaves a partial directory, which the game shows as corrupt (its own path: `SetBrokenFile`, `kT_MEMFileCorruptPS2`).

## Results (2026-12-03)

Fork c1318d81 plus the P9 host patch. Linux host and Windows host (hidden, `SSX3_AUDIO=null`), `SSX3_SPEED=4`, with
`SSX3_SAVE_DIR` always in scratch. The scripts live in the session scratch (`save/`): `run.sh`, `kill.sh`,
`ekill.sh`, and the routes `sc_o5.txt`, `sc_ow.txt`, `sc_race4.txt` and `sc_gam2.txt`. `trap_check` is 0 on both
images; `cc_check` has 0 fatal.

| Item | Route | Linux | Windows |
|---|---|---|---|
| (a) options | Options, then Sound: Surround, DJ Speech Off. Then Save/Load, Save options, slot 1: "Save complete." Restart. | pass: the autoload reads SET0001, and Sound Options show Surround / Off | pass (same) |
| (b) race top times | The real FE to Snow Jam (race), finishing in about 3:06. TOPTIMES, down, Save Records, slot 1. Restart, race again. | pass: the second boot's TOPTIMES table shows the saved PLAYER 1 3:06 and the new 3:07 | pass: 3:09 loaded, new 3:05 |
| (c) profile | Options, Save/Load, Save game, slot 1, name "PLAYER1", Done. Restart, then Load game. | pass: GAM0001 (39,777-byte profile). The autoload reads it, and Load game lists "1 PLAYER1". | pass (same, 39,777 bytes) |
| (d) listing | `SSX3_MC_LOG=1` | each save directory with "icon.sys present", each file with its size, and free clusters (7,919 after the options save) | same |
| (e) crash mid-overwrite | The (a) route over an existing save, with `SSX3_MC_DELAY_MS=4000` (about 1 s per write). Killed 0.5 / 4.5 / 8 / 12 / 25 s after the first delete. | SIGKILL. At 0.5 (mid-deletes), 4.5 (after the mkdir), 8 (after icon.sys) and 12 (data file open): the next boot restores the old save, byte-identical. At 25: the new save. No `.ssx3*` files are left. | `SSX3_CTL` exit: the same five results |
| (e) crash mid-new-save | Empty card, (a) route, killed after icon.sys | The game's own corrupt-save popup: "Load failed. Save game data ... appears to be corrupt. X Continue". **After Continue, the FE hangs on a black screen with a "!"** (open item). | not run |

Findings:

- **The game overwrites by deleting first.** Before "Replacing a save" existed, a crash between the deletion and the
  last write left no save at all. That is also what a PS2 does.
- **`struct stat` under `-malign-double`.** The host compiles with `-malign-double`, which moves glibc's i386
  `struct stat` fields (st_size read 4 bytes off: every size was 0). savefs.c uses `statx`, whose layout does not
  change. Any other host/ code that calls `stat` on Linux has the same problem.
- ~~**A pattern the game never fills.**~~ **Wrong; fixed in round M1** (below): the garbled
  `BASLUS-20772-<garbage>*` was the replay check's `BASLUS-20772-REP*`, with host-address bytes for "REP".
- **Host bytes in the SET save.** The SET file's last 28 bytes (0xCB0..0xCCB) differ between runs and hosts. They look
  like flag bytes followed by uninitialised padding (Linux shows stack-address bytes `ae ff ff`), with a checksum
  over them. Loading is unaffected. A PS2 save has PS2 garbage there.
- **Timings.** On the host a whole save (13 commands) takes a few frames. The FE waits on its own timers, not on the
  card.

## The card calls' strings (round M1, 2026-12-06)

At the title the FE lists four patterns through `cMCOverlayManager_SetState` (states InitFileCheck / ReadingCard:
card slot 7 `cPS2MemCard_GetDir1` on `mMatch`, then `sceMcGetDir` for 6 entries): `BASLUS-20772-SET*`, `-GAM*` and
twice `-REP*`. `mMatch` is `"%s-%s*"` of `cMCOverlayManager_getProductCode` and `cMCOverlayManager_getFileName`, built
by `cMCOverlayManager_readSetFileType` (FE callers pass 0 replay, 1 profile, 2 settings). The PS2 passes those bytes.

**The cause.** splat wrote `str_REP`'s four bytes `52 45 50 00` ("REP", the word 0x00504552) as
`.word cSimpleTube_m_vertices + 0x3112`, since that value lies inside a .bss label. The PS2 link puts the same bytes
back, but the host data (`tools/port/gen_hostdata.py`) relocated the word to the host's `cSimpleTube_m_vertices`, so
`getFileName(kMCFileType_Replay)` copied three bytes of a host address. The card matched nothing either way (no
replays saved), but a replay save (`kMCOverlay_CreateFile`, `"%s-%s%04d"`) would have named its directory with them,
a PS2 card's replays stayed invisible, and the bytes changed between builds. Not the libmc layer: `Split` lets any
last component of a pattern through because wildcards are not names.

**The fix** (workspace `gen_hostdata.py`, `TEXT_WORDS`): such words stay retail bytes. A scan of every `.word` in
splat's data whose bytes read as text found five; three are in labels the host uses:

| Label | Text | splat's word | Used by | On the host before M1 |
|---|---|---|---|---|
| `str_REP` | REP | `cSimpleTube_m_vertices + 0x3112` | the replay file type (card patterns, save names) | host-address bytes |
| `str_TOS` | TOS | `cBENetworkInterface_networkOpt + 0x424` | `LobbyMan_authenticate`'s TOS tag (the original online login) | a garbage tag name |
| `str_BPM` | BPM | `D_004D5040 + 0x2` | the music.inf key (`bankmonitor.cpp`) | never matched: every song at the constructor's 120 BPM (the disc sets 85 to 207) |
| `D_004983C8` | 16-bit "IJ" | `D_004A0048 + 0x1` | the USB keyboard map (not in the host data) | |
| `D_00455A18` | MIPS code | `cSimpleTube_m_vertices + 0x1BE3` | not in the host data | |

The report (`hostdata_report.txt`) counts them and lists any other `label + offset` word into another data label
(0 today). The only change to the host data is those three words. splat's other words with text-like bytes name a
label's start, as pointers do (the `str_` labels among them are pointer tables, `char* str_HuF[]` and the like), or
are `__malloc_av_`'s bins pointing into their own label.

**Every card string now** (`SSX3_MC_LOG=1`, Linux and Windows, `-O0`): the title's four patterns above; the options
save: `mkdir /BASLUS-20772-SET0001`, `icon.sys`, `ssx1.ico`, `BASLUS-20772-SET0001`; the career profile save: the
same under `BASLUS-20772-GAM0001` (39,777 bytes); the autoload: `/BASLUS-20772-<type>0001/<file>` one-entry listings
and reads. No call passes a byte outside printable ASCII.

## Importing PS2 saves (a later tool)

The folder holds the card's files byte for byte, so an import is a copy into `mc0/<directory>/`:

- **PCSX2 folder cards** (`Mcd001.ps2/` directories): copy the save directories. Leave out PCSX2's own
  `_pcsx2_superblock`, `_pcsx2_meta` and `_pcsx2_meta_directory` files.
- **PCSX2 / raw card images** (`.ps2`, `.mcd`: 8 MB of 512-byte pages, each with 16 bytes of ECC): the tool must parse
  the superblock, the indirect FAT and the directory entries, then follow cluster chains. mymc and ps2sdk's mcman are
  references (not fetched here).
- **Save exports** (`.psu`, `.max`, `.cbs`, `.xps`): unpack, keeping the names.
- The card's timestamps would need the host file times set (Japan time to UTC). The game reads only the
  modification time, and only to show it.
- Export is the reverse. A `SET` save from the port differs from a PS2 one only in its padding bytes (results).

## Risks and open items

- **Format and unformatted cards** are never reached: the folder card is always formatted, and `sceMcFormat` aborts.
- **A card listing is read from the disk on every call.** The usage walk runs on each getinfo and write. That is
  fine for a few saves, and would need a cache for a card with hundreds of files.
- **Port 1** is empty by default. Two-player profile saves to port 1 need `SSX3_MC1=1` (not tested).
- **Two processes on one save folder** are not locked against each other.
- **Case.** The PS2 card is case-sensitive, NTFS is not. The game uses fixed upper-case names, so it does not matter
  here, but an import tool should check.
- ~~**The FE hangs after the corrupt-save popup**~~ **Fixed** (fork d7c5c7f9, round S0f, CAREER.md): Continue's ack
  was written at cMCOverlayManager's retail offset 0x440 (host 0x444: the vptr comes first), so the manager waited in
  state 37. Continue now goes on to the title and main menu.
- **`.ssx3old` heuristics** follow the game's delete-then-write sequence. A deletion the game means to keep is final
  at the next card command. A crash within that one command's time brings it back.
