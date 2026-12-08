<!-- Published copy of the working note subsystems/streaming.md (privacy-scrubbed and regenerated): do not edit it here. -->

# World streaming system

*M7 reconnaissance, 2026-10-02. Read-only survey of `src/world/*`, `src/main/{sectionman,streampause,gameload,game}.cpp`, their `asm/nonmatchings`, rodata strings, and the July 2003 preview names. Addresses are VRAM. "Verified" = read in matched C or disassembly; "inferred" = my reading.*

## Summary

The mountain is one `cWorld` holding a **`cWorldCache`** (section table + per-section memory arenas + a `cWorldView` spatial tree), a **`cWScriptCache`** (per-section world scripts), and a third per-section cache (`func_002BB130`, probably sound/world triggers; inferred). A **`cStreamMan`** inside the cache owns a CD read buffer and decompressor and feeds a per-section **page** state machine. The driver loop is `cGame`'s `func_0022D8D8` (`main/game`), which each frame asks the world view which sections are near the riders, requests/releases them, and keeps a `cSectionMan` list (50 nodes) of active sections. All disc I/O goes through the bx layer in the unsplit catch-all `asm/2B4578.s` (`FILE_load`, `ASYNCFILE_*`, `FILESYS_*`, `BIG_*`, `queueadd`, threads, mutexes, `SYNCTASK`); no `sce*` call is named anywhere in the split, so the raw CD/IOP boundary is still inside unnamed code.

World data lives in `data/worlds/<track>.big` (+ a `_`-prefixed variant), with the section table `.sdb`, per-section streams `|<name>.ssb`, sky `ASKY`..`ESKY`, `.ssf`, cameras `.cam`. A PC port replaces the bottom (bx file/async/CD + decompressor + memory arenas) and keeps the section state machine.

## Findings

### Objects and layout — verified

**`cWorld`** (`world/world`, ctor `cWorld_cWorld` 0x3A6688, 0xB4 bytes): allocates three members and stores them at `self[0..2]`:
- `[0]` = `cWorldCache`, 0x1C00 bytes (tag `D_00494D58`), built by `func_003A7DD0`;
- `[1]` = `cWScriptCache`, 0x10 bytes, built by `func_003AC7C8`;
- `[2]` = an 8-byte object built by `func_002BB130` and sized with `func_002BB1D0(n)` per section (inferred: world sound/trigger cache; `cWorldSound` is allocated separately in `cGame_loadTrack`).
Then `func_0032DC10(10, 4, 2, 5)` (inferred: a nash spatial-hash setup; `getNash__5cGame` exists).
- `func_003A6AE0(self, name, a2)`: `cWorldCache_init(cache, name, a2)`, then sizes the script cache and the third cache by `cWorldView_getNumSections(cache + 0x10)`.
- `cWorld_resetMap` (0x3A6800): walks all sections (0x58-byte entries) checking `cWorldView_isSectionLoaded`.
- `func_003A6928(self)` = per-frame update: `func_003A8290(cache)`.
- `func_003A6B78..func_003A6D18`: dispatch on a type table at `cache+0x4` (`entries[type]`, 0x10 bytes each) through `func_003AD120`/`func_003ADC50..func_003ADD70` (`world/worldview` tail; inferred: typed section-content resolvers, e.g. terrain, instances, rails).
- Handles are **`(section << 0) | (index << 8)`** packed ints: `func_003A6D18` and `worldview`'s `func_003AA700`/`func_003AA780` decode `h & 0xFF` as section and `h >> 8` as an index into that section's table, then shift the stored offset `<< 2` to get a pointer.

**`cWorldCache`** (`world/worldcache`, 0x1C00 bytes):
| Offset | Field | Evidence |
|---|---|---|
| `+0x00` | section table pointer (`+0x14` of it = section records, 0x58 bytes each, record data at +0x20) | `cWorldCache_activateSectionMem` |
| `+0x08` | `cWorldCacheTable*[]` per section | same; freed by `func_003A8230` |
| `+0x0C` | `cWorldMemoryMan*` (0x13C bytes, tag `WORLD MEMMAN`) | `cWorldCache_init` |
| `+0x10` | `cWorldView` (embedded; `func_003A8F80` ctor, `func_003A9258` update) | `func_003A7DD0`, `func_003A8290` |
| `+0x300` | `cStreamMan` (embedded) | `func_003A7DD0` |
| `+0x3E8/+0x3EC` | flags / page count | `func_003A82C8` sets count = `func_003A9AB0(view)` = number of sections |
| `+0x3F0` | `sWCSlot slot[256]` (0x18 each: `state, f4, f8, float, time, f14`) | `func_003A8448`, `func_003A84C8`, `func_003A8618/8638/8650` |
| `+0x1BF0` | time base (10 % of app field +0x10; inferred: a frame budget) | `func_003A7DD0` |

Page/slot states (verified from `func_003A8448`, `func_003A8618`, `func_003A8638`, `func_003A8650`): `0` = empty, `1` = requested (set by `func_003A8448` with a priority float and timestamp), `2`, `3` = loaded/resident (`func_003A8618` tests `== 3`; `func_003A8650` forces 3), `4` -> `3` on re-request (i.e. 4 = pending eviction, re-touching it cancels the evict). `cWorldCache_updatePages` (0x3A8668, unmatched) walks slots with `slti …, 3` and `slti …, 5` tests, picks one to load, allocates a `cHullPage` (0x10 bytes; `cHullPage_cHullPage` wraps a `u16` count + `n*4` entry table) and calls `cStreamMan`'s `func_003A6F88` to start the read. `func_003A8330`/`func_003A88A8` drive the 2/3/4 transitions and call `func_003A8528` (release: `func_003A8E20` frees, `func_003A7C30` destroys the hull page).

**`cWorldMemoryMan`** (`+0x0C`): three `cWorldBlockAllocator`s (sizes/counts from `D_0044C1E0[3]`) and a 64-entry array at `+0x3C` of per-section 0x14-byte "Section Allocator" objects (`cWorldMemoryMan_activateSectionMem(self, index, section)`; `func_003A7B98` frees). `func_003A7768`/`func_003A7790` are a free-list pop/push (count at +0x8, head at +0x10). So **section memory is pooled: at most 64 active section arenas**, and three fixed block classes (inferred from the table; values not read).

**`cWorldCacheTable`** (0xE8 bytes per active section, tag `SectionTable`; ctor 0x3A7C88): calls `func_00416210` twice with 0x1C/0x1B/0xE0 constants (inferred: hashed lookup tables, "WorldCacheTableMem").

**`cWorldView`** (`world/worldview`, embedded at cache+0x10): `+0x4` = section list (`+0x8` = count), `+0x8` = section records (0x58 bytes each), `+0x14 + i*8` = per-section `{state, x}`. States: `func_003A98C8` ("request", sets 1 or 5 when state < 7), `func_003A9958` ("release", sets 3), `func_003A99D8` (5 -> 6 then calls `func_003A8F10(world, i)` = activate; 6 = active), `cWorldView_isSectionLoaded` = state in {5, 6}, `func_003A9890` = state 0. `func_003A9000` (matched) relocates a loaded section map: header (`numSects` at +0x8, `numNodes` at +0xC, 0x50 bytes), 0x58-byte section records, 0x60-byte **BVH nodes** (`min`, `max` quads, `left/right/leaf` indices fixed up to pointers), 0x44-byte leaves, and 65 `pairs`. `func_003A9558`/`func_003A95C0` recurse the tree touching slots via `node->section[1]` (the section id lives in the leaf record). `func_003A9188` resets a 64-pair list plus two 0x50-byte "viewer" slots (`func_003A9658(self, i, pos, radius)`) — **two viewers**, i.e. two local riders' positions drive streaming. `func_003A96E0`/`func_003A9770` read a viewer's position and a 0..1 factor (`+0x284`/`+0x288`) back. The rest of the unit (`func_003AA3F0..func_003AAE40`, matched) are **in-place pointer fix-ups of loaded section data** via virtual "resolve" callbacks (vtable slots 6, 7, 8, 11, 12, 15, 16), plus an object culler (`func_003AABD8`: radius from `func_003AD230(flags & 0x70)`; `func_003AAC50`: clamps a distance to 5000).

**`cStreamMan`** (`world/streamman`, embedded at cache+0x300; ctor 0x3A6D50): allocates a CD buffer of `min(0x80000, func_003E06B0(2,1,1) + 0x68000)` (tag `cStreamMan CDBUFFER`) registered with `func_003E06D8(2, 1, 1, buf, size)` (handle at +0x88), and a 0x14000-byte `cStreamMan DECOMPRESS` buffer (+0x8C). `func_003A7058` sets the bandwidth model: rate = max(0x8000, rate) bytes/tick with a float at +0xDC derived from app field +0x10 / (rate / 32768). `func_003A6F88(self, a1, a2, a3)` starts one read (`func_003E0C88(handle, self+0x4, a3, 'CEND')`), one in flight at a time (+0x90 busy flag, +0x94 current page, +0x9C request id); `func_003A7010` cancels (`func_003E0E90`). `func_003A6E98(self, name, id)` formats the stream name as `"|%s.ssb"`. `func_003A7098` (update) polls `func_003E12E0`/`func_003E13E8`/`func_003E1530` (bx async status) and on completion calls `func_003A7238` (0x35C bytes), which hands the decompressed blocks to `cWorldCache_addBxStreamDataTest` (0x3A8A90) for up to 8 block kinds (`slti …, 8`; tags `BxStream SHAREDMEM`, `BxStream AIPATH`), then `func_003A8650` marks the slot resident (3).

**`cWScriptCache`** (`world/wscriptcache`, 116 functions): `cWScriptCache_init(self, count)` allocates `count` 0xC-byte `sWScriptCacheEntry`s (tag `tWScriptCache`, flag 0x20000000) with an array cookie; each entry holds global/mission/process script lists (`getGlobalScripts/getMissionScripts/getProcessScripts/getWScriptScript(u32)` in preview names). Pools: `sWSPool`/`sWSItem`/`sWSNode` intrusive lists, timers (`func_003AE888`), an allocator (`func_003AED40`). `cWScriptMan` (`wscript/`) consumes these; `getSectionId` exists on `cWScriptProcess`, `cObjNode`, `cInstanceNode`, `cRailManNode`, so **every world object knows its section** and is created/destroyed with it.

**`cSectionMan`** (`main/sectionman`, 0x1D4 bytes, tag `SectionMan`): 50-node intrusive free list (`func_0022E228` init), `func_0022E298(id)` adds a section id (dedup), `func_0022E360` removes, count at +0x1A0; `cSectionMan_setSky` (0x22E180) picks the sky (`ASKY`..`ESKY` strings nearby; inferred). This is the "which sections are active" list the game-side consumers iterate.

**`cStreamPause`** (`main/streampause`): a tiny vtable object (`cStreamPause_construct`, 0x242D10) — inferred: the "please wait, streaming" overlay when the rider outruns the disc; `isStreamReady__7cCamera` and `updateStreaming__5cGame` exist in the preview names.

### Load flow — verified calls, inferred ordering

1. `cGame_loadTrack` (`main/gameload`, 0x22F6B0): builds `"data/worlds/" + func_00144BC0()` (the current race row's name from `D_0043D950`) + `".big"`, `cBigFile_open`s it, then `func_003A6AE0(world, name, …)` -> `cWorldCache_init`, allocates `SkyBox`, `cSectionMan`, `SurfPropCache` (0xD10), `cWorldSound` (0x250), loads `"|<name>.cam"` camera data (`func_0016CA10`), `cPS2FogParticleMan` (0x3010), `cLensFxMan`.
2. `cWorldCache_init(cache, name, a2)` (0x3A7FC0): allocates `cWorldMemoryMan`, `FILE_load`s `"<name>" + "|" + ".sdb"` (the section database) synchronously, builds the `SectionTables` array (`operator new`, one `cWorldCacheTable*` per section), calls `func_003AAD98` (worldview setup), names the stream (`func_003A6E98`), relocates the map (`func_003A9000`), and zeroes the page slots (`func_003A82C8`).
3. Per frame: `func_0022D8D8` (`main/game`, 0x580 bytes) reads both riders' positions (`func_00230338`/`func_00230360` in `main/gameload`, which also touch the audio/visual managers), asks the view which sections are needed (`func_003A9890`, `func_003A9958`, `func_003A99D8`, `cWorldView_isSectionLoaded`), updates `cSectionMan` (`func_0022E298`/`func_0022E360`/`func_0022E348`), and triggers per-section activation of game-side systems (`func_0022DE58`, `func_0022DE98` which iterates 44..48 and calls `func_00353D98`/`func_00353CF0`; inferred: object/instance managers). The `D_0047B470` `"data/worlds/_"` variant is also referenced here (inferred: a debug/alternate world prefix).
4. `cWorld` update (`func_003A6928`) -> `func_003A8290`: `cWorldView` update (`func_003A9258`), `cWorldCache_updatePages` (pick next page, start read), `cStreamMan` update (`func_003A7098`: poll, decompress, hand off, mark resident).
5. Activation: `func_003A8F10(world, i)` -> `cWorldCache_activateSectionMem(self, i, section)` creates the section's memory arena and `cWorldCacheTable`; the worldview fix-up callbacks relocate the section payload in place; scripts/objects/instances register with their `sectionId`.
6. Eviction: slot state 4 then `func_003A8528` -> `func_003A8E20` (free blocks) and `func_003A8230` (free table + arena). Section payloads are freed as a unit, which is why everything carries a `sectionId`.

### Disc I/O layer (bx, catch-all `asm/2B4578.s`) — verified names only

`FILESYS_atomic` (0x3DDDF0), `iFILESYS_ExecCommand` (0x3DDFA8), `iFILESYS_CommandCompleteCallback`, `FILESYS_bypassqueuefileinfo`, `queueadd` (0x3DEE70), `releaserequest`, `ASYNCFILE_release` (0x3DF9D8), `FILE_load` (0x3E18C8), `FILE_loadsizez`, `FILE_loadpackat[z]`, `BIG_typeofheader/sizeofheader/debuginfo/locateentryz` (0x3E2768), `THREAD_yieldticks` (0x3E52B0), `MUTEX_lock/unlock`, `SYNCTASK_init/add/del/run` (0x3E5928), `SHAPE_*`, `USTR_*`, `REAL_abortmessage`, `SYSTEM_abortmessage`. The stream API used by `cStreamMan` (`func_003E06B0`, `func_003E06D8`, `func_003E0A28`, `func_003E0C88`, `func_003E0E90`, `func_003E12E0`, `func_003E13E8`, `func_003E1530`) sits just below `FILE_load` and uses `MUTEX_lock`/`unlock` and a worker (`func_003DFBD0` family) — a command queue serviced by a thread. `cBigFile` (`bx/bigfile`, 0x316898..) is the `.big` archive reader; `cDataManager` (`OnAttachDataBigFile`/`OnDetachDataBigFile`) and `cFEAsyncManager` (`fe/feasyncfile`, `LoadDataFile`, `GetFileStatus`) are the other async consumers; audio has its own `cAsyncSys`/`cStreamSys` (`sound/`).

## What a PC port would replace

1. **bx file/async layer**: `FILE_load`, the stream handle API (`func_003E06B0..func_003E1530`), `BIG_*`/`cBigFile` -> a thread-pool reader over the extracted `.big` contents or the ISO. Keep the request/complete/cancel semantics (`'CEND'` tag, one in-flight read per `cStreamMan`).
2. **Decompressor**: the 0x14000-byte decompress buffer and whatever codec `func_003A7238` drives (not identified; EA's RefPack is the usual suspect — inferred). Needs the format reverse-engineered or reused from SSXTools/`makecbxs` (RESOURCES.md (private notes)).
3. **Memory arenas**: `cWorldMemoryMan`'s block allocators and 64 section arenas can become plain heap allocations, but the in-place relocation (`func_003A9000`, the worldview fix-ups) assumes 32-bit pointers stored in the data (`// PORT:` notes throughout) — 64-bit builds need an offset-to-pointer side table.
4. **Bandwidth model**: `func_003A7058`'s bytes-per-tick and the 10 % time budget at +0x1BF0 can be relaxed, but `cStreamPause` and the priority float in `func_003A8448` should stay so behaviour (and replays) match.
5. **Two viewers**: `cWorldView` tracks two positions. 6-player online (the goal; up to 6 humans in the existing 6-rider race) is fine if each client streams around its local human only (1–2 local); a dedicated server that simulates everyone would need a larger `pairs[64]`/viewer set, or no streaming at all.
6. Everything above `cWorldCache` (section ids on objects, `cSectionMan`, `cWScriptCache`) is platform-neutral and stays.

## Open questions

- The `.sdb` / `.ssb` formats and the 8 `addBxStreamDataTest` block kinds (`SHAREDMEM`, `AIPATH`, …): which tool in `refs/` already parses them? (SSXTools / GlitcherOG's multitool handle Tricky/On Tour levels; SSX 3 world support unknown.)
- Which codec `func_003A7238` decompresses; whether `DECOMPRESS` is RefPack.
- Where the actual `sceCdRead`/IOP calls are (unnamed catch-all) and whether `DRTYSCKF.IRX`-style EA IOP modules handle disc streaming too.
- `D_0044C1E0` block-allocator sizes and `D_0044C1E0` counts (data not read).
- Upstream `main`'s `docs/notes` (owattenmaker) has streaming notes; not read this session because the brief forbade git commands in `ssx3/`. Worth a `git show upstream/main:docs/notes/…` by the lead.
