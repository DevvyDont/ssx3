<!-- Published copy of the working note port/LIMITS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# PS2-era limits on the PC host: raised and bounded (started by round GB1, 2026-12-07)

One index of the fixed-size tables, pools and lists the host has raised or bounded. Each limit's notes and
measurements stay in the note named in its row. The user's rule (2026-12-05, memory pc-raise-hardware-limits): the host
may raise any PS2-era limit a feature needs. The PS2 build stays byte-identical (tools/elf_check.sh), the classic run
stays identical (tools/port/classic_check.sh), and nothing may silently corrupt memory. Add a row whenever a round
raises or bounds a limit.

The conventions used:
- **Dual form:** a host-only constant, retail's in the `#else` (for example `cAI::kMaxPlayers`, `kFrustumMax*`). A
  plain struct whose host layout changes gets `HOST_OWN_LAYOUT(T)` (include/layout.h) when it is runtime-only. A
  literal-offset view of it gets a host form, or the host code uses the members.
- **Bound:** a pure `#ifdef HOST` insertion before each append. It logs once, stops at the capacity, and never writes
  past it.

| Limit | PS2 | Host | Bounded | Why | Where (notes) |
|---|---|---|---|---|---|
| `FrustumIntersector` cells inside / crossing | 512 / 512 | 2,048 / 2,048 | yes, logged once per list | 21:9 and 32:9 pictures at fov 101: 484 crossing cells on SSX 3's own tracks | include/main/gamerender.h; RENDERER3D.md "GB1 results" |
| `FrustumIntersector` instances inside / crossing | 2,048 / 1,024 | 8,192 / 4,096 | yes | as above (worst 1,082 / 350: Megaplex) | as above |
| `FrustumIntersector` patches inside / crossing | 2,048 / 512 | 8,192 / 2,048 | yes | imported tracks: OG's Pipe Dream overran 512 crossing patches (T7B, tracks/OG.md §13.1) | as above |
| `FrustumIntersector` fog volumes, light halos | 128 / 64, 256 / 128 | 512 / 256, 1,024 / 512 | yes | 4 times retail's, like the other lists (worst 14 / 19, 137 / 0) | as above |
| `cAI::Players` (`cAI::kMaxPlayers`) | 2 | 6 | n/a | one entry per human rider online | include/ai/ai.h; online/RACE.md §11.1 |
| `cFocusMan::Boxes` (`cFocusMan::kMaxBoxes`) | 6 | 12 | n/a | a box per rider and per script camera | include/ai/focusbox.h; online/RACE.md §11.1 |
| SPU2 RAM (sample data) | 2 MB | 4 MB | allocator's 16-bit units | imported tracks' sound banks | host audio.c `SPU_RAM_SIZE`; AUDIO.md "SPU2 RAM" |
| Collision hit arrays (the four writers) | the callers' capacities | the same | yes, `HostHitArrayFull` logs once per writer | a write past the caller's array (round C2) | host/plat/hostlog.c; MODES.md (C2) |
| The game arena (host/plat/mem.c `ARENA_SIZE`) | the PS2's 32 MB (about 26 for the game) | 108 MB, 0x01400000-0x08000000 (was 44 MB below 64 MB) | the layout checks (below) | a free ride's section pool for six riders on six locations; 128 MB is MEMSYS_validaddress's main memory | below; online/RESIDENCY.md H1 |
| World cache tag addresses (`tWorldCacheDataTag`'s 24-bit (address >> 2)) | 64 MB | the arena's 128 MB: an address at or above 64 MB is a "far" tag | a decoder that missed it faults (address 4) | stream data above 64 MB | below; include/world/wctag.h |
| Free ride section pool (pc/net/freeride.cpp `kPoolBlocks`) | 53 blocks of 128 KB (the host's race: 96) | 384 (48 MB) while a free ride is loaded (OF1-OF2: 120) | the cap: a location past it is left out, logged | the largest six-location union, 287 estimated blocks | online/MODES_ONLINE.md 12.6 |

## World cache tags and the arena past 64 MB (round MEM1, 2026-12-07)

**The limit.** The world cache keeps each streamed resource's address as (address >> 2) in the high 24 bits of a tag
word, its refcount in the low byte (`tWorldCacheDataTag`). 24 bits of 4-byte words reach 64 MB, so the arena, the
presentation pool and the image had to lie below 64 MB (RACE.md crash 3), and the arena was 44 MB: with rollback on,
its top 16 MB are the presentation pool and the game heap held 28 MB, of which a free ride's section pool could take
about 15 (online/MODES_ONLINE.md 12.2).

**Why not a shift.** Stream data are only 4-byte aligned: `cSectionBlockAllocator::allocate` aligns to
4 << ((flags >> 24) & 0xF), and most types pass flags 0. So (address >> 3) or (address >> 4) in the same 24 bits would
lose bits, and forcing a wider alignment would change the section pool's packing. A wider tag (8 bytes) would change
the tables' size, the game heap's layout and every view that indexes the tables as words (a view missed there reads
the wrong tag, silently). So the tag stays 4 bytes and the PS2's word whenever the address fits.

**The form (host only; include/world/wctag.h, host/plat/mem.c).** Below 64 MB the word is the PS2's. At or above,
the tag is "far": its field holds `kWcTagFar` (1) and the whole address sits in the tag word's shadow, a host mapping
with one word per arena word (`PlatWcTagSet`, `PlatWcTagFar`; tag tables are game-heap allocations, so every tag word
lies in the arena). Decoders read through `WcTagLoc`:
- the struct's pointer field (`m_bfuiMemLoc`, about 95 uses in src/, host/drafts, pc/) is a host view of the whole
  word, `tWorldCacheMemLoc`, whose reads and assignments go through the shadow: no use changes;
- the views that read the raw word (tables read as `unsigned int` arrays: 24 sites in 17 files, 3 of them host
  drafts) use `WC_TAG_LOC(word)`, retail's `(word) >> 8` on the PS2;
- the helpers that take the word by value (4) take it as `WC_TAG_ARG` (a reference on the host, so its address
  travels with it);
- `release_8E20` (worldcache.cpp) and `cWorld_resetMap`'s view (world.cpp) have `#ifdef HOST` forms.
A decoder that still computes (word >> 8) << 2 gets address 4 (+ a record offset) for a far tag and faults at once:
it never reads the wrong data. A far tag read from a copy of the word outside the arena (a stack or host copy) is
fatal with its address; a copy inside the arena would read the shadow of the copy's own address (0: "not loaded"),
so the decoders take the word where the cache keeps it (no copy of a tag word or table was found in src/, pc/ or
host/). **The oracle:** `SSX3_WC_TAG_FAR=1` stores every tag far, so every decoder a run reaches reads the shadow.
The PS2 build is byte-identical (tools/elf_check.sh): the macros are retail's spelling there.

**Rollback.** The shadow is outside the rollback set: a far tag is written only while sections load (a commit's or the
game's own section change, during which no rollback point is taken: online/DETERMINISM.md) or is one of the streamed
image and light page tags the rollback keeps live (pc/net/rollback.cpp, "streamed tags"). A restore never puts back
a tag word whose shadow changed.

**The layout.** The arena is 0x01400000-0x08000000 (108 MB) on both hosts: 128 MB is MEMSYS_validaddress's main
memory (memstd's free-list check) and stays below the EE mirrors' 256 MB. With rollback on, the presentation pool is
its top 16 MB (0x07000000-0x08000000) and the game heap has 92 MB. Windows: the image's `.arena` section is 127 MB;
the image now ends past 128 MB and the loader's later allocations (the main stack first) follow it, below the
hardware windows at 0x10000000. Measured (`SSX3_MEM_MAP=1`, -O0, a six-location free ride): the image
0x00100000-0x0943E000, the main stack 0x09800000-0x0A000000, the loader's highest allocation ending at 0x0DBC0000.
tools/port/layout_check.py checks the arena's end against GAME_LIMIT (at most 0x08000000) and a Windows image's end
plus its main stack against 0x10000000. The arena's size costs address space:
nothing above the heap's high-water mark is touched.
