<!-- Published copy of the working note tracks/FORMAT.md (privacy-scrubbed and regenerated): do not edit it here. -->

# World files: the section database (.sdb) and the stream (.ssb) (round F1)

*Round F1, 2026-12-05: step F1 of PLAN.md v2 (§9), questions Q9 and Q10. Recon plus a decoder; no fork src / host /
pc change. Fork HEAD 10e52a13, workspace 46b5bce. **[verified]** = read in the fork's code (file:line given) or checked
on the user's SSX 3 (NTSC-U) disc by the decoder this round; **[I]** = inference. The world data, its dumps and every
log from it stay in scratch: this file describes the formats in prose, with short field examples only.*

The decoder is `tools/tracks/sdb.py` in the fork (standard library only):

```
python3 -I tools/tracks/sdb.py --iso "SSX 3 (USA).iso" COMMAND     # or --big BAM.BIG, or --sdb F --ssb F
    info | sections | pages [--section S] | blocks --section S [--type T] | types --section S | check
```

`check` runs every claim of this file tagged "check" on the disc and exits 1 on a failure (45 checks, ~20 s; all
pass on the user's disc). Its round trips: the sdb decoded and re-encoded byte-identical; the sdb rebuilt with its hull
table and all its per-type counts **regenerated from the ssb**, byte-identical; the ssb's envelope and every page's
block list re-encoded byte-identical; types 13, 15, 18 and 22 decoded and re-encoded byte-identical.

## 0. Summary

- **The 28 KB of "further tables" are the BSP and the hull table.** `bam.sdb` = a 0x50-byte header, 49 0x58-byte
  section records, 8 zero bytes (16-byte alignment), **183 0x60-byte BSP nodes** and **159 0x44-byte hull records**:
  32,780 bytes exactly [verified, check].
- **Hull = page.** Hull *i* is the *i*-th page of `bam.ssb`, and its offset is the page's byte offset. Every hull
  field except the BSP itself is derivable from the stream: `m_uiNumChunk` is the page's **block** count (not its
  chunk count); `m_uiTotalDataSize` and `m_usNumData[]` count **types 0-12 only** [verified, check].
- **Each section owns one global page and 0-8 tree pages.** The global page holds every block of the section
  (geometry, collision, rails, scripts, paths, audio, the per-section tables). Tree pages hang off the section's BSP
  and hold **only shared images and light pages**: Q9's answer [verified, check]. The section loads with its global
  page; the stream foci pull the tree pages in and out.
- **The shared section (RID section byte 0xFF) holds only images (788 ids) and light pages (623 ids).** Their texture
  ids are the engine's **bound** TexMan ids: images 0-787, light pages 788-1,410. Bound ids end at 1,499 on the PS2;
  every other texture in the game takes a non-bound id (1,500-1,999) [verified]. Per D14 this is a PS2-era limit the
  host raises when a track needs it; §8 lists it with the other limits, where each lives and how to raise it.
- **The header checksum (0x3F63F136, a 2003-09-14 timestamp [I]) is a key.** Each world-script block (type 16)
  carries it at +0xC, and the engine drops a world-script file whose copy differs (wscriptcache.cpp:359). `.phm` and
  `.psm` carry it at +4 too [verified].
- **Q10: the free-ride start comes from type 14**, the section's AI path file: its start-point table, type 2
  (Session), arg 1, read in place from the type-14 block. Not type 18 and not the location record [verified: code
  path and a host trace, §7].

## 1. Files

`DATA/WORLDS/BAM.BIG` (BIGF) holds `bam.sdb` (32,780 bytes), `bam.ssb` (109,051,904), `bam.phm`, `bam.psm` and
`serial.txt` (PLAN §2.1). `cWorldCache::init` loads `|<track>.sdb` whole (FILE_load, worldcache.cpp:588) and
`cStreamMan::init` names `|<track>.ssb` for the page reads (streamman.h, m_filename). `isValidMap` (world.cpp:209)
reads only the cookie and the section names, for the location scan.

## 2. The .sdb [verified, check]

| Offset | Count x size | Struct (include/world/worldview.h) | Read by |
|---|---|---|---|
| 0x0000 | 1 x 0x50 | `tStreamDataHeader` | cWorldCache::init (worldcache.cpp:585) |
| 0x0050 | 49 x 0x58 | `tBxSection` | cWorldView::init (worldcache.cpp:1330), cWorldCache::activateSectionMem (:628) |
| 0x1128 | 8 bytes, zero | padding: the nodes start 16-aligned (`(data + 0xF) & ~0xF`, worldcache.cpp:1341) | |
| 0x1130 | 183 x 0x60 | `tBxBSPNode` | cWorldView::init fixes the indices up to pointers (:1348-1366) |
| 0x55D0 | 159 x 0x44 | `tBxBSPHull` | cWorldView::getHull; cWorldCache::updatePages (:924) |
| 0x800C | | end of file | |

### 2.1 tStreamDataHeader (0x50)

| Off | Field | BAM | Meaning |
|---|---|---|---|
| 0x00 | `m_cCookie[4]` | `00 38 00 01` | the first halfword must be 0x3800 (`isValidMap`, world.cpp:214); byte 3 = 1 [I: a version] |
| 0x04 | `m_uiCheckSum` | 0x3F63F136 | the world's key: type 16's +0xC must equal it (§6.5); `.phm` / `.psm` +4 hold it too [I: a build timestamp, 2003-09-14 04:40:22 UTC] |
| 0x08 | `m_uiNumSections` | 49 | at most 64 (cWorldMemoryMan::m_pSectionAllocator[64], cWorldView::mp_SectionState[64]) |
| 0x0C | `m_uiNumBSPNodes` | 183 | |
| 0x10 | `m_uiNumBSPHulls` | 159 | at most 256 (cWorldCache::m_HullPages[256]; the preview asserts `< kBxBSPMaxHulls`) |
| 0x14 | `m_pSection` | 0 | fixed up to header + 0x50 at load |
| 0x18 | `m_iTable[28]` (short) | 9: 788, 10: 623, others 0 | slot counts of the **shared** cache table (`cWorldCacheTable(&m_iTable[0])`, worldcache.cpp:592): the number of distinct shared RIDs per type [check] |

### 2.2 tBxSection (0x58)

| Off | Field | Meaning |
|---|---|---|
| 0x00 | `m_sSectionName[16]` | upper case, NUL-padded. cSectionMan binds BE section ids to it by name (game.cpp:680-697); the update loop treats names starting `ASKY`..`ESKY` as skies (16 KB pool blocks instead of 128 KB, worldcache.cpp:1454) |
| 0x10 | `m_BSP.m_iNumNodes` | the section's node count |
| 0x14 | `m_BSP.m_iNumHulls` | its tree hulls + 1 (the global hull) [check] |
| 0x18 | `m_BSP.m_iGlobalHull` | the section's own page: touched and locked when the section is queued; the section is Loaded when that page is in (cWorldView::update, worldcache.cpp:1443-1475) |
| 0x1C | `m_BSP.m_uiRoot` | index of the section's root node; fixed up to a pointer |
| 0x20 | `m_iTable[28]` (short) | slot counts of the section's cache table (activateSectionMem, worldcache.cpp:631): the distinct RIDs of each type with this section byte [check]; cWorld_resetMap reads [3]; activateSectionPatches walks [1] |

- **Order** [check]: the sections' node runs are contiguous and in section order (section *s*'s nodes are
  `[root, root + nodes)`), and so are their hulls (TRANSP owns hull 0; A owns 1-2; ...; ARA1 owns 25-33). So the
  records of sections 0..*k* with their nodes and hulls are a **prefix** of each array (§9).
- ARA1 is section 8: 15 nodes from root 28, 9 hulls, global hull 33, tree hulls 25-32. The location map's
  Snow Jam row loads TRANSP (0), A_ARA1 (3), ARA1 (8), ARA1_B (9) and ASKY (10) (RESIDENCY.md §2).

### 2.3 tBxBSPNode (0x60)

| Off | Field | Meaning |
|---|---|---|
| 0x00 | `m_v4BoxMin` | the node's box (w = 1.0 [check]); the walks skip a node whose box misses the focus box |
| 0x10 | `m_v4BoxMax` | |
| 0x20 | `m_v4SplitPlaneIn` | dotted with the box minimum: negative visits the in child |
| 0x30 | `m_v4SplitPlaneOut` | dotted with the box maximum, for the out child |
| 0x40 | `m_v4SplitPlane` | not read in retail (worldview.h); in ARA1 it lies between the in and out planes |
| 0x50 | `m_iInChild` | node index, -1 = none |
| 0x54 | `m_iOutChild` | node index, -1 = none |
| 0x58 | `m_iHull` | the node's tree hull, -1 = none; leaves carry one |
| 0x5C | pad | 0 [check] |

- Axis-aligned splits: ARA1's planes are unit axes with a distance in w (root: z, then y, then x) [verified on ARA1].
- One-node sections (TRANSP, the skies, the A_* links) have no child; TRANSP's node and planes are all zero, and
  cWorldView::init takes the **world bound box from section 0's root node** (worldcache.cpp:1370), so BAM's world box
  is zero [verified].
- The BSP is the one table the stream cannot regenerate; a compiler must build it (a one-node tree per section with
  one tree hull is the minimal form [I]).

### 2.4 tBxBSPHull (0x44)

| Off | Field | Meaning [check: every field regenerates from the ssb] |
|---|---|---|
| 0x00 | `m_uiNumChunk` (u16) | **the page's block count**, all types. updatePages passes it to addStreamRequest, which counts blocks down in processChunk; cHullPage sizes its entry table by it (u16 entries; the preview asserts `<= 0xFFFF`) |
| 0x02 | `m_uiHullIndex` (u16) | its own index (the walks read it as the page id) |
| 0x04 | `m_iStreamOffset` | the page's byte offset in the `.ssb` |
| 0x08 | `m_uiTotalDataSize` | sum of (8 + size) over the page's blocks of **types 0-12** (no reader found [I]) |
| 0x0C | `m_usNumData[28]` | block counts per type, **types 0-12 only**; 13-27 are 0 even where present (no reader found [I]) |

RESIDENCY.md §1 says "the decoded sizes equal each hull's `m_uiTotalDataSize`": true of the 110 tree pages (types 9
and 10 only), not of the 49 global pages, whose types 13-22 are left out (ARA1: 4,734,956 against 5,155,109
decoded).

## 3. The .ssb [verified, check]

- **Chunks:** a 4-byte tag (`CBXS`, or `CEND` for a page's last chunk), a u32 size (always 0x8000), then one RefPack
  stream (header byte 0x10 on all 3,328 chunks: no compressed-size field, 3-byte sizes), zero-filled to the chunk's
  end. 159 pages, 3,328 chunks.
- **The reader:** cStreamMan::addStreamRequest queues the file at the hull's offset with the end tag `CEND`
  (STREAM_queuefile, streamman.cpp:172); update decompresses each chunk into the 0x14000-byte "cStreamMan
  DECOMPRESS" buffer (streamman.cpp:40, 260) and feeds processChunk; the page completes at the end-of-stream mark.
  **A chunk may decompress to at most 0x14000 bytes**: BAM's largest is exactly 81,920 = 0x14000.
- **Blocks:** the decompressed chunks of one page concatenate; a block is an 8-byte header (type byte, 24-bit size,
  tResourceID) and its data, and spans chunks freely (processChunk carries a split header in m_sCarryData). The page
  ends exactly at its last block [check].
- **Empty blocks** (size 0) are submitted as `cStreamMan_NULLCHUNK`, so the type's resolve runs with data 0
  (worldcache.cpp:1197). BAM has them for types 14, 22 and others (§6).

## 4. Pages and what streams (Q9) [verified, check]

| Page kind | Count | Holds | Loaded |
|---|---|---|---|
| Global page (`m_iGlobalHull`) | 49, one per section | every block of its section (types 0-8, 11-22), once. TRANSP's and the five skies' also carry shared images (6 pages) | when the section is queued (cSectionMan), locked while the section lives (cWorldView::update) |
| Tree page (a BSP leaf's `m_iHull`) | 110 | only shared images (type 9) and light pages (type 10) | touched by the stream foci within the load radius (recursiveTreeFocus, worldview.cpp:535); expire after the stale age, freed 5 frames later (updatePages) |

- A section-owned resource is stored exactly once, in its global page. A shared image is repeated in up to 107 pages
  (6,203 blocks for 788 ids); each light page is stored once (623 blocks, 623 ids) [check].
- Memory: section blocks go into the section's arena (128 KB pool blocks; 16 KB for skies); shared blocks and the
  type-14 path files into the game heap (addBxStreamDataTest, worldcache.cpp:1117). A shared resource already resident
  is not copied again: only its refcount and the page's entry list grow.
- ARA1's location: 15 pages, 259 chunks (8.5 MB of the 109 MB stream): TRANSP 1 page, A_ARA1 2, ARA1 9 (5.2 MB
  global + 8 tree pages), ARA1_B 2, ASKY 1.

## 5. Resource ids, cache tables, texture ids [verified]

- **tResourceID** = `index << 8 | section` (worldcache.h:53); section 0xFF = the shared table. Indices are dense from 0
  for every (section, type) [check], and the cache tables are sized by m_iTable exactly. The page entries keep the
  index in a u16 and m_iTable is a short, so an index must stay below 0x8000 [check: BAM's largest is 3,051].
- **Texture ids** (cPS2ChunkResolve::resolve, worldview.cpp:1392-1401): an image gets `AddTexture(..., "strm_tex",
  bindId = index)`; a light page `bindId = index + m_iNumImages`, where m_iNumImages = the header's m_iTable[9]
  (worldview.cpp:1288); a patch's light-page reference (+0x1A2) gets the same `+ m_iNumImages`. cTextureMan gives a
  caller-chosen id from 0..1,499 (`kMaxVirtualBindTextures`) and a free-list id from 1,500..1,999 when bindId < 0
  (ps2graphicsman.cpp:387-391, bxps2tex.h:5). Every other AddTexture call in the game passes -1 (crowds, FE, fonts,
  particles, load screens). **The world owns the whole bound range, 0..1,499**: BAM uses 1,411 (89 free). The
  reference's E4 collision (lightmaps from 1,500 on) is the bound range overflowing into the free list. Raising it on
  the host: §8.

## 6. The per-section tables: types 13, 14, 15, 16, 18, 22

Every section, the skies and TRANSP included, has exactly 1 x type 13, 3 x 14, 1 x 15, 1 x 16, 1 x 18, 2 x 20 and
1 x 22 in its global page [check]. Resolve: cPS2ChunkResolve::resolve (worldview.cpp:1385-1491); unresolve :1591.

### 6.1 Type 13, IcePick: the world audio file

- **Reader:** `cWorldSound::InitWorldAudioFile(data, RID)` (worldview.cpp:1446; worldtriggermanager.cpp:1468) ->
  func_002B6B50 (asm) -> `cWorldSound::CreateAudioGrid`; unresolve -> DesolveAudioFile.
- **Layout** [verified: the asm, checked on all 49 blocks]: +0x00 a byte that must be 0 (else the file is ignored);
  +0x0C the record count; +0x10 the records, 0x18 bytes (`tInstanceAudio`): +0x0C an instance RID of its own section
  or -1, which the resolver replaces with the instance pointer (and sets the instance's `m_pInstanceAudio`, +0x8C),
  +0x10 an offset into the file, which becomes a pointer; then the data those offsets point at. Words +0x00-0x0B
  of the records and the header are not read by the resolver (0xCC filler in places: the tool's uninitialised
  memory [I]).
- ARA1: 60,013 bytes, 2,449 records (2,444 tied to ARA1 instances), a 1,221-byte tail. TRANSP and the skies: 16
  bytes, count 0 (the minimal form).
- **Without it** [I]: no world audio emitters for the section's instances (ambience); no simulation reader. The
  16-byte form is the safe empty one.

### 6.2 Type 14, AIPath: the path file (start points: §7)

- **Reader:** cAI::swaploadInjectedPathFile (worldview.cpp:1479; ai.cpp:1046). The three blocks are RID indices 0, 1,
  2: the default file, the Time Challenge / Peak 3 points file and the Points Challenge file. Only sections whose
  BE section id is below 22 are accepted, and BE 17-21 take 1 / 2 by mode; an accepted file replaces gPaths whole
  (purge, then cPathSys::loadInjectedPaths: parsed in place). Empty blocks (ARA1's 1 and 2) are refused and nothing
  happens.
- Layout (cPathSys::resolvePaths, bxstringctor.cpp:2737): a header word (`iiii` in ARA1), the AI paths, the track
  paths, the checkpoints (count + 8 bytes each), the start points (count + 0x28 each), ending the file. F3 decodes the
  paths; the decoder finds the start-point table from the file's end.

### 6.3 Type 15, WorldPainter

- **Reader:** cWorldPainterMan::load1 -> cWorldPainterSection::load1 / resolve (seg_1BA100.cpp:2200, 2335,
  2392): `tWPHeader` {version 16, layer count}, then one offset per layer (-1 = none), then the layers
  (cWorldPainterLayer::resolve). A version other than 16 is dropped (the section still ends Resolved, with no data).
- **Users:** cWorldPainterQuery::queryPosition (2-D regions by x, y in the current section): the music, mix and
  ambience zones (ssxAudio.cpp:3506-3513), cWorldLightMan (worldlightman.cpp:314), cRenderStateMan [verified: grep].
  queryPosition needs a resolved header with a layer count > 0 (worldpainterqueryctor.cpp:150).
- ARA1: 23,608 bytes, version 16, 14 layer slots (9 used). TRANSP and the skies: 8 zero bytes (version 0: dropped,
  the empty form) [check].
- **Without it** [I]: no music / ambience / mix zones and no painted light regions in that section; no simulation
  reader found.

### 6.4 Type 18, NISTable: the anchor table

- **Reader:** cSSXScriptEngine::AttachAnchorDataTable (ssxscriptengine.cpp:341) stores the block in
  `mpAnchorTableDB[BE section]`. cSSXScriptEngine::FillOrientationFromObjectOrientationInfo (:3038) reads
  `tbl[slot]` as an **instance RID**, looks the instance up in the section's cache table (type 3) and returns its
  matrix's translation and heading. GetAnchorOrientation (:1774) maps anchor ids 19-39 to slots 0-17 (podium places
  20-22 = slot 0 plus fixed offsets; several are snapped to the ground).
- **Layout** [check, all 49]: 72 bytes = 18 u32 slots, each -1 or an instance RID of its own section. ARA1's: slots
  0, 1, 8, 10 set (instances 1632, 2234, 177, 2719), the rest -1; the skies' all -1; TRANSP's slots 5 and 6 (its
  instances 0 and 1).
- **Without it** [I]: an empty slot or a missing table leaves the anchor at the origin (the function returns early),
  so NIS / podium cameras and placements fall to (0, 0, 0). T0b's `track_anchor` hook maps location 22 to a section
  for exactly this lookup (LOCATION22.md §3).

### 6.5 Type 16, ColdSpell: the world-script file (F2's; the checksum rule only)

- cWScriptCacheEntry::resolve (wscriptcache.cpp:359) drops the file unless its first halfword is 0x1000 and its +0xC
  word equals the sdb's `m_uiCheckSum`. 44 blocks carry the checksum; the five skies' are 92 zero bytes (dropped)
  [check]. A repack that keeps type-16 blocks must keep the header checksum, or patch every block's +0xC.
- Its full layout (round T2A): §15.

### 6.6 Type 22, Avalanche

- **Reader:** cAvalanche_resolve (avalanche.cpp:2125): resets the avalanche state, takes the block as the
  (non-owned) avalanche file, and checks the cookie 0x2BEEF00 (bad cookie -> no file, `m_badCookie` = 1). Then
  resolveDataPointers walks it with a byte cursor whose layout follows the avalanche list the world scripts build
  (per node: a word, a start position, m_life x 10 bytes of packed frames; per avalanche the collision counts and
  records): **not self-describing**, so the decoder keeps the body raw.
- 42 of the 49 blocks are empty (size 0) and resolve with data 0; 7 carry data (ABC1, DBC2, DRA4, EBA3, EBC3, ERA5,
  ESS3: 6-88 KB), all with the cookie [check].
- **Empty is not absent** [verified: code]: an empty block still runs cAvalanche_resolve with 0,
  which resets the avalanche state and reads the cookie through a null pointer (on the PS2 the word at address 0, not
  the cookie: bad-cookie). Whichever section's type-22 block resolves last wins, so DRA4's avalanche depends on
  DRA4's page resolving after TRANSP's and DSKY's [I]. For an imported track with no avalanche, **omit the block
  or keep it empty** (T0c strip test: with Snow Jam's five empty blocks omitted the race and its tick log are unchanged,
  to the finish's frames; T0.md §8.4). On the host the null read does not stop a race:
  Snow Jam's five sections all carry empty type-22 blocks and the races of T0b and §7 ran with no fault. How the host
  survives it is open: this round's print in cAvalanche_resolve never appeared, because host_build splices
  visualfx/avalanche.cpp from the unpatched source (its drafts), so the call was not observed.

## 7. Q10: the rider's start position in free ride

**Answer: type 14.** In free ride the rider is put at the path file's **start point of type 2 (Session), arg 1**,
read in place from the course section's type-14 block. Not type 18 (anchors serve NIS / podium placements) and not
the location record (`tBELocationDB` has no position).

**The code path** [verified]:
- cRider::initAlways (rider.cpp:678-740): in kGAMEMODE_FREERIDE (and the two challenge modes) the rider goes to a
  start point chosen by location: hubs (17-21) `putAtStartpoint(0, 2)`, the back-country locations (ABC1, DBC2,
  EBC3) `putAtStartpoint(mAIIndex, 1)`, **every other location, 22 included, `putAtStartpoint(1, 2)`**. A first World
  Circuit visit to ABC1 uses putAtDropOffBC instead. In Race mode the rider waits at the gate (MS_Static, CS_Gate)
  and the gate script places it through anchors 1-18 -> FillOrientationFromStartPointInfo -> start point type 1, arg
  = AI index (ssxscriptengine.cpp:2844).
- cRider::putAtStartpoint (rider.cpp:1123) -> cPathSys_getStartpoint(gPaths, type, arg) (the first entry when
  nothing matches) -> cRider_putAt (anim 5, height 0: dropped onto the ground).
- gPaths holds one path file at a time: the type-14 block that cAI::swaploadInjectedPathFile last accepted (§6.2).
  cPathSys::loadStartpoints (pathsys.cpp:345) points `Startpoints` **into the block** and maps the file's UID word
  through kPathStartToUID {-1, 0, 1}: UID 0 = type 1 (Default, the race gates), UID 1 = type 2 (Session).
- ARA1's file (section 8, RID index 0, 63,148 bytes) ends with 14 start points (decoder `types --section ARA1`):
  type 1 args 0-5 (the six gate lanes, at z -228,771) and type 2 args 1-7 and 0 (session points down the course).
  Type 2 arg 1 is at file offset +62,828: pos (-111,389, 13,423, -226,413), dir (-0.95, 0.24, -0.21).

**The trace** [verified, scratch only]: a host build of fork HEAD with a scratch print patch (stderr lines in
putAtStartpoint, swaploadInjectedPathFile, AttachAnchorDataTable, loadTrack) and a scratch switch forcing
kGAMEMODE_FREERIDE at loadTrack; the classic debug-FE route (Quick Play / Race / Snow Jam) on T0b's dev track
through location 22 (`SSX3_MOUNTS=builds/x/tracks/t0b SSX3_DEV_TRACK=T0B`), lockstep, tick log:
- The path files: all 15 type-14 blocks of the five sections reach swaploadInjectedPathFile; only world section 8
  (BE 0) is below BE 22, so its RID-0 file is the one accepted (its empty RID-1 / RID-2 blocks arrive with data 0).
- Free ride: `putAtStartpoint` for riders 0-5 with id 1, type 2, the record at **the type-14 block's address +
  62,828**, pos (-111389.3, 13422.8, -226413.0). Race tick 0 of the tick log: every rider at (-111389.34,
  13422.77, -226412.95), the start point dropped to the ground. The forced-mode run then faulted after race tick 0
  (six riders put on one point by a mode the FE never set up; a scratch device, not a finding).
- Race (no switch): no putAtStartpoint call; race tick 0 has the riders on the type-1 gate points (r1 at
  (-131835.23, 13566.39, -228770.83) = type 1 arg 1), and the race rode on to tick 16,818 with no fault.
- The anchor tables: each of the five sections' type-18 block attaches under its BE id (8 -> 0, 3 -> 37, 9 -> 40, 10
  -> 44, 0 -> 43); none is read for the start.

**For T1** (Garibaldi free ride on location 22): the compiler must emit a type-14 block whose start-point table has
a type-2 (UID 1) entry with arg 1 (or, since getStartpoint falls back to the first entry, at least one start point),
in a section whose BE id is below 22. The pc/ spawn fallback of Q10 is not needed. A minimal path file needs the
AI-path, track-path and checkpoint counts at zero before the start points [I: F3 confirms the empty loaders].

## 8. Limits

Per D14 (PLAN.md), PS2-era limits are raised on the host when a feature needs them. The PS2 build stays
byte-identical, the classic gate identical, the change deterministic. "Writer" = the limit is met by how the
compiler lays the files out, with no engine change. "Heap layout" = the raise changes an allocation the game makes at
boot or load (its size or its count), so every later game-heap address moves. Nothing found so far keys simulation on
addresses [I], but only the classic gate can show it, so a raise that touches the heap should apply only when the
loaded world needs it (classic and retail worlds keep today's sizes).

| Limit | Where | Readers that assume it | How to raise (host) | Classic risk |
|---|---|---|---|---|
| **Bound texture ids 0-1,499** (world images + light pages); non-bound 1,500-1,999; 2,000 ids in all | `cTextureMan::m_pTexInfo[2000]` and the split `kMaxVirtualBindTextures` 1,500 (bxps2tex.h:141, :132, :144: InitTexInfo chains 1,500-1,999); `cPS2GraphicsMan::mTextureAdded[2000]` (ps2graphicsman.h:222); host `kGfxMaxTextures` 2,000 (host/gfx/gfxdraw.h:24), `cNullGraphicsMan` kMaxTextures / kFirstNonBindTexture (host/gfx/nullgraphicsman.h:95-96) | cTextureMan::AddTexture (ps2graphicsman.cpp:387-391: bindId < 0 takes a free-list id), NewBindTexID / NewNonBindTexID, PurgeBindTexIDs; cPS2ChunkResolve::resolve / unresolve (worldview.cpp:1392-1401, 1609: image id = index, light page id = index + m_iNumImages); the patch's light-page id (+0x1A2, :1390); every host back end's texture table | A larger id space in host layout: bound 0..B-1, non-bound after, every table above sized from one constant. Moving the non-bound base renumbers FE / FX texture ids (render only) | **Heap layout** ("TEX MAN" 0x6740 is a boot allocation). Keep B = 1,500 unless the world needs more |
| **Decompressed chunk <= 0x14000** | `new(0x14000, "cStreamMan DECOMPRESS")` (streamman.cpp:40) | cStreamMan::update -> decompressChunk -> unpack (streamman.cpp:260-330): unpack writes the stream's full size with no bound [I: retail unpack] | **Writer:** split chunks so each decompresses to <= 0x14000 (BAM's largest is exactly that). No engine change needed | none if the writer obeys; a larger buffer would be heap layout |
| **Compressed chunk 0x8000** (CBXS / CEND) | the stream's CD buffer: `STREAM_create(2, 1, 1, buf, min(0x80000, overhead + 0x68000))` (streamman.cpp:30-38) | the EA stream library (chunk size from the header) | **Writer:** keep 0x8000 chunks (every retail chunk is) | none |
| **Sections <= 64** per world | `cWorldMemoryMan::m_pSectionAllocator[64]` (worldcache.h, struct 0x13C), `cWorldView::mp_SectionState[64]` (worldview.h; reset loops 64) | activate / deactivateSectionMem, cWorldView::update and the section-state loops | Host layout of both arrays. Not needed for imports: a track compiles to 2-3 sections of its own | heap layout (cWorldCache 0x1C00, WORLD MEMMAN) |
| **Section byte: 0-254**, 0xFF shared | tResourceID's low byte (worldcache.h:53) | every RID decode (`& 0xFF`, ~85 sites per worldcache.h) | Not raisable without a format change; not needed | n/a |
| **BE section ids 0-49** (the anchor tables) | `cSSXScriptEngine::mpAnchorTableDB[50]` (datamanager.cpp:2247 clears 49..0) | AttachAnchorDataTable (ssxscriptengine.cpp:341), FillOrientationFromObjectOrientationInfo (:3038) | Host layout of the array; or keep imports on an existing BE id (T0b's row) | heap layout (the script engine object) |
| **Hull pages <= 256** | `cWorldCache::m_HullPages[256]` (worldcache.h; preview assert `< kBxBSPMaxHulls`) | initPageMap, touchPage, updatePages, flush* (worldcache.cpp) | Host layout of cWorldCache. Not needed: a track is a few pages | heap layout (cWorldCache 0x1C00) |
| **Blocks per page <= 0xFFFF** | `tBxBSPHull::m_uiNumChunk` (u16), cHullPage entries (preview assert `<= 0xFFFF`) | updatePages, processChunk's countdown, purgePage | **Writer:** split a page | none |
| **RID index < 0x8000** per (section, type) | `tBxSection::m_iTable[28]` / header m_iTable (short), `tPageEntry::m_uiGUID` (u16) (worldcache.h, worldview.h) | cWorldCacheTable ctor, addBxStreamDataTest / Submit, purgePage, activateSectionPatches | **Writer:** split a section (BAM's largest is 3,051) | none |
| **A section resource < one pool block**: 0x20000 (128 KB), skies 0x4000 (16 KB) | `cWorldMemoryMan_m_BlockMemType` = {2 x 0x4000}, {0 x 0x8000}, {0x35 x 0x20000} (asm/data/33DE00.data.s:20736) | cSectionBlockAllocator::allocate (worldcache.cpp:195-245: `pos + pad + size < iBaseSize` for a block in use). **Corrected (T0c):** allocate never fails, so `kStreamNoRoom` never comes from a section bank. A resource that fits no block takes a fresh block from the pool and is given its base, so one bigger than the block runs past it into the next block: silent corruption, not a retry. BAM's largest: type 16 126,472 bytes, type 20 122,384 | Not raised: the block sizes stay the PS2's. The host guard (hook `world_alloc`, pc/tracks/pools.cpp) stops the game with the resource's section, type, RID and size. **The validator (T1) keeps every section resource <= its pool's block** | none (the guard never fires on retail data) |
| **The section pool: 53 x 128 KB = 6.9 MB** for all loaded non-sky sections; 32 KB for skies | the same table | activateSectionMem (sky by name, worldcache.cpp:1454) | **Raised in T0c:** 96 x 128 KB (12 MB) and 8 x 16 KB, written into the table at boot (pc/tracks/pools.cpp). Snow Jam's location uses 49 blocks | heap layout, but **classic_check identical** with the raise applied to every world, so it is unconditional (T0.md §8.3) |
| **Resource addresses < 64 MB** | `tWorldCacheDataTag` keeps (address >> 2) in 24 bits (worldcache.h) | every cache-table decode (`(v >> 8) << 2`) | Host arena placement (host/plat/mem.c already enforces it); a wider tag would be host layout of every table | n/a today |
| **One block <= 16 MB** | the 24-bit size in the block header | processChunk | none needed | n/a |
| **The CD file table: 500 entries** | T0.md §1 (Q2: 337 free) | CDVD_findFileNumber | T0.md | T0.md |
| **SPU2 sound RAM: 2 MB**, the allocator below the reverb work area | host/plat/audio.c `SPU_RAM_SIZE`; SNDDRV_state +0x1A9A..+0x1A9E (u16 64-byte units); SNDDRV_setupSpuReverb | SNDPLATFORM_memalloc, SNDDRV_clipFreeGap | **Raised in R2C2:** 4 MB, the allocator to unit 0xFFFF, the work-area start moved to the end (hook spu_reverb_area; the host's reverb has its own buffer; AUDIO.md) | none: first fit from the bottom, classic_check identical |

Further rules a writer must keep (not limits): the nodes 16-aligned after the sections, boxes w = 1.0; hull *i* =
page *i*, its fields as §2.4; RIDs dense from 0 and m_iTable = the distinct RIDs per type; the header checksum in
every type-16 block (§6.5); one global page per section, outside its tree; a page's blocks use only its own section's
byte or 0xFF [I: addBxStreamDataTest charges the page's entries, and a foreign section's table may not exist].

- **Bank slots (round R2D):** an imported track uses cSSXAudio's bank slots 8 (the course bank), 9 (Tricky's crowd
  bank, SSX 3's second track-bank slot) and 27 (Tricky's swap banks, one at a time; the script banks take 17-26).
  Host only; nothing raised. **Round R2I:** while the crowd bank is attached, the crowd system's instances
  (cCrowdInstance::mCrowdBank, 5 from cCrowdSys::Init) play their loops and cheers from slot 9; 5 is put back when
  the world is cleared (TRICKY.md 31.2).
- **Particle textures (round R2F):** an imported track's particle images (1 to 5 a world, 64 x 64) are added at the
  first draw with `AddTexture1(..., bindId -1)`, which takes free-list ids from 1,500 on, outside the world's bound
  range. They are removed when the world is cleared. Host only; nothing raised.
- **Heap tables (round R2G):** pc/tracks' tables over 64 KB are allocated at first use, not static: the behaviour
  member's read buffer (about 230 KB), the triangle table (147 KB) and the pickup table (race.cpp), and the
  live-emitter pool (512 emitters, about 200 KB, aligned to 16 bytes by hand: particles.cpp). This keeps the host
  image small below the game arena (round B1). Host only; nothing raised.
- **The boosts as pickups (round R5):** Tricky's speed and trick boosts (up to 12 a world, Merqury) are rows of the
  pickup table, as the gems are; R2H's boost-box table in particles.cpp is gone. Host only; nothing raised.
- **The video texture (round R2H):** a world with a jumbotron screen adds one 128 x 64 RGBA8 texture
  (`AddTexture1(..., bindId -1)`, a free-list id from 1,500 on, as the particle images) at its first frame and
  changes its texels every fourth presented tick (`SetNewTextureData1`). It is removed when the world is cleared. The
  .scn member is read to the heap (up to 4.4 MB, most of it the frames). Host only; nothing raised.

## 9. What T0c's standalone repack needs

T0c repacks ARA1's location unmodified into `<name>.sdb` / `.ssb`, keeping BAM's section numbers so RIDs need no
rewrite (PLAN §9). From the order in §2.2 [check] and the rules in §8:

- **Sections 0-10 are a prefix.** Keep the first 11 section records, the first `root(ASS1) = 45` nodes and the first 37
  hulls (0-36): truncation, no renumbering. Write `m_uiNumSections` 11, `m_uiNumBSPNodes` 45, `m_uiNumBSPHulls` 37.
  The five sections the row loads (0, 3, 8, 9, 10) keep their records unchanged. cSectionMan::init (game.cpp:680)
  binds the 50 BE ids by name; those whose sections are cut stay -1 (harmless unless a row loads them; BE 49
  defaults to world section 0) [verified: code].
- **Copy:** the header's cookie, checksum (§6.5: the type-16 blocks need it) and shared m_iTable (788 / 623: the
  texture-id layout, and with it the patches' light-page ids, stays identical); the 11 names; the 45 nodes; the 15
  pages of sections 0, 3, 8, 9, 10, **chunk for chunk** (no RefPack re-encode: the envelope is copied).
- **Rewrite:** the hull table, regenerated from the new `.ssb` (`hull_from_blocks`: offset, block count, type 0-12
  totals and counts). The six sections in between that no row loads (1, 2, 4-7: A, A_ABA1, A_ASS1, ABA1, ABC1,
  ABC1_A): either keep their pages (22 pages, 423 chunks, +13.9 MB), the zero-risk first step, or stub them: m_iTable
  zeroed and every hull of theirs pointing at one shared empty page (a single `CEND` chunk whose RefPack stream
  decodes to 0 bytes, block count 0). **T0c:** both forms load and race with T0b's tick log. The stub's empty page
  is never read there (no row loads a stubbed section), so reading it is still [I].
- **Check with the decoder:** `check` on the output: the layout, BSP, envelope, block and hull-regeneration checks
  apply as they are. Two fail by design while the shared m_iTable stays 788 / 623 (the shared counts), and
  `check --subset` (T0c) accepts them. In the keep form the shared ids present are **dense** (images 0-289, light
  pages 0-154): ids follow stream order [I], and the kept pages are a prefix. The stub form's are a subset.
  `repack.py` reads its output back against BAM's 15 kept pages: identical blocks.
- **Strip tests (Q11)** need the page re-encoded: decompress, drop the type's blocks, re-chunk, one literal-only
  RefPack stream per chunk, regenerate the hull. Literal-only output grows by 1 byte per 112, so a chunk can carry
  at most about 32,400 decompressed bytes to fit 0x8000 - 8; the 0x14000 cap is then never reached (repack.py uses
  32,368). **Outcomes (T0.md §8.4):** none of 13, 15, 21, 11, 17, 18, 22 and 20 faults or changes the tick log.
  15 (lighting), 21 (the HUD's progress bar) and 17 (the camera behind the results) are visible. 18's empty slots
  are not reached in Quick Play. 14 and 16 stay.
- **Not in the sdb:** `.phm` / `.psm` (headers carry the checksum at +4). **Not needed** (T0c): the ELF names only
  `.sdb` and `.ssb`, and the standalone big without them races.

## 10. Corrections to earlier notes

- PLAN §2.1: "28,388 bytes of further tables whose layout is unknown": the BSP nodes and the hull table (§2).
- PLAN §2.1: "116 pages of the shared section, 6 holding both": 110 tree pages hold only shared data, and 6 global
  pages (TRANSP, ASKY-ESKY) hold their section's blocks plus shared images; the 159 pages are 49 global + 110 tree.
- RESIDENCY.md §1: `m_uiTotalDataSize` equals the decoded size only for tree pages (§2.4).
- PLAN §3.6: names and plans for types 13, 14, 15, 16, 18 and 22 updated from §6.
- §8 (T0c): a section resource bigger than its pool's block overruns the block (allocate never fails); it is not
  retried as kStreamNoRoom.
- §9 (T0c): the keep form's shared ids are dense, not a gapped subset.

## 11. Open

- `m_cCookie[3]` (1) and the checksum's origin: no reader of either beyond §2.1 / §6.5 found.
- `m_v4SplitPlane` (node +0x40), `m_uiTotalDataSize`, `m_usNumData`: no retail reader found; written as the disc does.
- Type 13's record words +0x0-0xB and its tail; type 22's body (needs the avalanche list's layout from the scripts);
  type 14's paths (F3); type 16's script part (T3; its collide and spline tables: §15).
- The empty page as a page that is actually read (a stubbed section loaded, or T1's tree hull) [I].

## 12. Types 2 and 3: models and instances, byte for byte (round T2A)

*Round T2A, 2026-12-05 (fork a4f85b1d). The codecs are `tools/tracks/objects.py`; `objects.py --iso ISO check`
decodes and re-encodes **every** object block of BAM byte-identical: 10,644 models, 41,113 instances, 2,659 splines,
4,616 collide models, 44 world-script files (~5 s) [verified]. docs/port/MODELS.md describes what the models draw;
this section adds what a writer needs.*

**Model (type 2)** [verified, check]:
- Header 0x28: RID, mesh count, hierarchy offset, material-block offset, flags, anim time, vertex scale[3] (f32: the
  positions' int16 / 32768 times these), DMA offset.
- Then, in order: the material block (count + material RIDs); the hierarchy (16 bytes per node); pad to 16; **all**
  node matrices (64 bytes each); **all** meshes (0x24 bytes + a context pointer table + 8-byte contexts: material s16,
  flags u16, chain offset); **all** anims (a 0x24 record + a channel table + 8 bytes per channel + 0x18 per segment;
  channels = popcount(mask)); pad to 16; the DMA.
- A node without a mesh or an anim holds **0** in that word, never -1. All 11,781 / 29 such words in BAM are 0. The
  game reads a non-zero word as an offset: -1 crashed the load (T2A's derived path, fixed) [verified].
- **DMA**:
  - Per context, a REF-tag chain (qword tags, a closing RET), rounded up to an odd number of qwords. Then all geometry
    blocks, then all normal blocks.
  - A context with flags & 6 (split) sets bit 31 on its geometry REFs and repeats its normal REFs after every 2
    batches.
- **A geometry block** is VIF codes plus data. Every UNPACK sits at word 3 of a qword; its data is padded to the qword.
  In order:
  - first batch only: STCYCL, STMOD, NOP, STROW 1.0 x 4;
  - NOP, ITOP 0;
  - UNPACK V4-32 of 2 qwords at S (S = 0x1B for a context's first batch, else 0): the GIF tag (n | 0x8000,
    0x302E4000, 0x412, 0) and the batch header (strip count, 0, n, 0);
  - V2-8 strip lengths at S + 2, padded to the qword;
  - STMASK 0x50505050, then masked V2-16 uvs at P + n (P = S + 2 + strip count);
  - STMASK 0x40404040, then masked V3-16 positions at P.
- **The normal block**: STMASK 0x40404040, V3-16 normals at P + 2n, then the tail (STMASK 0, 0, 0xDEADBEEF, ITOP 1).
  uv = int16 / 4096; normal = int16 / 32768.
- Flags, measured on ARA1's 964 models and 1,225 contexts:
  - Context bit 0 is set on every cutout (375 / 375) and translucent (428 / 428) material's context, i.e. on the
    material flag 0x20000 (MODELS.md §10).
  - Bit 1 marks a reflection (34 / 34); bit 2 is set once, bit 3 on 38 contexts.
  - The model's bits 1 and 3 are its contexts' OR.
  - The model's bit 0 and the mesh flag (0 or 1) have no derivation yet. The compiler keeps them as native hints
    (COMPILER.md §7).
- A model page's blocks are not in RID order: index models by RID [verified].

**Instance (type 3)** [verified, check]:
- The head is 0xA0 bytes:

  | Offset | Field |
  |---|---|
  | 0x10 | the matrix (rows; scale applied) |
  | 0x50 | the sphere |
  | 0x60 | the box |
  | 0x78 | RID |
  | 0x7C | m_SMap (section, hull) |
  | 0x80 | model RID |
  | 0x84 | scale |
  | 0x90 | the light cache (0xFFFF) |
  | 0x92 | render flags (bit 0: deform) |
  | 0x98 | the DMA offset (0xA0) |

- Its chains follow the model's chain order:
  - a geometry REF points into the model's geometry block;
  - the first "third" REF points into the instance's own colour block;
  - the repeated split REFs point into the model's normal blocks.
- **The colour block**: NOP, STCYCL, then V4-5 (0x6F) colours at P + 2n, then the tail. A colour is 5551 (x 8 per
  channel, alpha bit = 0x80). The colours run in the model's vertex order: nodes, contexts, batches.
- The collision link of an instance is not in type 3: it is type 16's handle table (§15).

## 13. Type 8, Spline: the rails (round T2A)

[verified, check; worldrecords.h; intersect/worldsphtree.cpp:1914-1940]
- **Header 0x30**: RID, the box (6 f32), flags (0), segment count, a leftover head word, surface (-1), pad.
- **Segments, 0x90 bytes each**:

  | Offset | Field |
  |---|---|
  | 0x00 | isect[3] (leftovers) |
  | 0x0C | length (cm) |
  | 0x10 | the basis: 4 rows c0..c3, w column 0, 0, 0, 1 |
  | 0x50 | inv[4] |
  | 0x60 | prev (global segment index) |
  | 0x64 | next (global segment index) |
  | 0x68 | parent (spline index) |
  | 0x6C | box min |
  | 0x78 | box max |
  | 0x84 | distance (the cumulative length) |
  | 0x88 | an 8-byte tail |

- pos(u) = c0 u^3 + c1 u^2 + c2 u + c3 (staticSplineSegmentIntersect reads the rows at +0x10 and the box at
  +0x6C / +0x78).
- The inverse arc length: u(d) = ((i0 d + i1) d + i2) d + i3.
- The segment box is the Bezier control-point box of the cubic (777 / 777 on ARA1).
- The spline's box differs from the union of its segments' boxes on 43 of 171 splines: it is kept as a hint.
- **E1 (units)**: the retail inverse cubics are loose on short segments: |u(0)| <= 0.03 and |u(L) - 1| <= 0.27 on
  ARA1. The validator's limits (0.05 and 0.3) pass retail.
- The rider grinds through cRider_isRailLandSuccess (seg_1218.cpp): splines of type mask 1 within 300 of the board
  root, not behind the motion, within reach of the board (30-50).
- Headless (§4 of COMPILER.md): the compiled Snow Jam's rail 0 holds the rider in MS_Railslide for 126 ticks.

## 14. Type 12, CollideModel (round T2A)

[verified, check; worldrecords.h tCollideModelRecord]
- **Header 0x10**: method u16 (1 poly, 3 sphere tree), count u16, the data offset, the list offset, the geometry
  offset.
- **Method 1**: per mesh:
  - a 0x14 record (faces u16, vertices u16, offsets of faces / boxes / vertices / normals);
  - the faces (u8 triples), then the boxes (one per 10 faces, 4-aligned, 6 f32);
  - the vertices (16-aligned, w = 1.0), then the face normals.
- A face normal is the unit (c - a) x (b - a) with w = 0, except on 97 ARA1 faces (native hints).
- After the meshes:
  - the list (2 x 0xDEADBEEF, at a 4-aligned offset), then pad to 16;
  - the geometry array (0xDEADBEEF): 4 bytes per mesh for method 1, 0x140 per tree for method 3.
- **Method 3, the packed sphere tree** (tSphTreeInfo):
  - words: head, size, compressed (1), depth;
  - rootCenter[3], centerOfMass[3], inertia[9], invInertia[9];
  - (depth + 1) levels of (radius, cenOffset, indexOffset);
  - then head + size bytes of bits.
  - The length is 0x70 + 12 (depth + 1) + head + size [verified on ARA1's 13 trees].
- **SSX Tricky's SSF sphere bodies have the same format**, field for field: 56 Garibaldi bodies [verified]. They
  import as IR `octree` models (IR.md §11.3).

## 15. Type 16, ColdSpell: the world-script file's tables (round T2A)

[verified, check; wscriptcache.h]
- **Header 0x5C**, 23 words:
  - cookie (0x1000 halfword), coldfusion, scriptcookie, the checksum (§6.5);
  - count + offset pairs of the global, instance, mission, process and task data and the script headers;
  - the collide records' offset, the handle count + offset, the record count + entry-table offset, the spline count
    + offset.
- **On the disc, in order**: the script part (0x5C .. the records); the collide records; the handles (u16 per type-3
  instance, in RID order: the instance's record); the entry table (an offset per record); the spline data (per
  type-8 spline: flags s16, surface s16).
- **A collide record**: method (0 none, 1 poly, 2 box, 3 sphere tree), InitFlags, InstanceScriptId (-1 = none), the
  CollideModel RID. Then 12-byte surfaces: Bounce f32, Grip f32, Flags u16 (bit 0: wall), Stype s16.
- **Records and surfaces**:
  - A poly or tree record has one surface per mesh or tree. Some records carry leftovers past the model's count, never
    read: 30 none records with up to 17, one tree record with 11 for 10.
  - Records are stored in first-use order.
  - The InitFlags default per method: none 0x10000, poly 0x210000, box 0x200000, tree 0x210000 (COMPILER.md §7).
- **The game's flag words**:
  - an instance's m_iFlags = high | high >> 16 | 2;
  - a spline's m_iFlags = (f << 16) | (f & 0xFFFF): bit 1 grind (mask 1), bit 2 handplant (mask 2).
  - ARA1's splines: (3, 10) x 106, (3, 9) x 54, (0, 0) x 11.
- **A script-less file** (what T2's compiler writes with `event_scripts: none`): every script count 0 and offset 0x5C,
  the records with InstanceScriptId -1, a handle per instance, the spline data, the checksum. The compiled Snow Jam and
  Garibaldi load it, collide and grind (COMPILER.md §4).

## 16. Type 14, AIPath: the path file, byte for byte (round T3A)

*Round T3A, 2026-12-05 (F3). Fork 25af6b44. Codec: `tools/tracks/paths.py` (`check`: every type-14 / 17 / 21 block
of BAM.BIG re-encodes byte-identical; `show --section ARA1 --events`). Read by `cPathSys::resolvePaths` and
`cPath::initPath` (src/bx/bxstringctor.cpp) [verified].*

Little-endian words. The file: a header word (0x69696969 in all 50 non-empty files), the AI paths (count, then the
paths), the track paths (count, then the paths), the checkpoints (count, then (f32 distance left, i32 time bonus) each;
every disc file has 6, the game keeps at most 6 and a 0 distance ends its list), the start points (count, then 0x28
bytes each: arg, UID, f32 pos[3], f32 dir[3], AI path index, track path index). 97 of BAM's type-14 blocks are empty
(size 0).

**A serialized path** (`initPath`; the same form in SSX Tricky's AIP, TRICKY.md §10):

| Part | Form |
|---|---|
| extras | count, then (id, byte size, data) each |
| counts | node count, event count |
| box | f32 Start[3], MinBound[3], MaxBound[3] |
| nodes | f32 (dx, dy, rise, length) each: (dx, dy) a unit horizontal direction, `rise` the height change per cm of it (so the 3-vector is not unit), `length` the horizontal length (cm) |
| events | (i32 code, i32 arg, f32 from, f32 to) each: the distances along the path (cm), from = to for a point |

- MinBound / MaxBound are derived: exactly the float32 box of the vertices (Start, then pos += f32(dir * length) per
  node, each product and sum rounded to float32) on all 50 files [verified]. The compiler recomputes them.
- Extras: an AI path has 100 PathAttributes (default 46) and 101 IsResetPath (default 1: a reset may put a rider on
  it); a track path has 0 BaseDistanceLeft (f32, the distance left to the finish at the path's start).
- **The event codes** (kEventTypeToUID): -1 null, 0 finish, 1 lap, 10 start, 11 shortcut, 12 shortcut out, 13 nearly
  done, 14 out of gate, 15 tunnel, 16 halfway, 17 end, 18 chapter, 100 reset zone start, 101 disable reset, 102 reset
  zone end, 103 railslide, 110 jump, 111 speed zone, 112 user fork, 113 board press, 300 fork. An unknown code is an
  error in the codec.
- **Start point UIDs** (kPathStartToUID): 0 = type 1, the race lanes (arg = lane), 1 = type 2, the session (free ride
  and spawn points).
- **How the race uses it** [verified in src]: `cRider::updateTrackPath` (src/ai/computer.cpp) tracks the rider along
  its track path; within 200 cm of a path's end (or past a fork event, or 500 cm off it) `checkTrackPathSwitch` moves
  it to the nearest next path. The distance left = BaseDistanceLeft - the distance along the path; the finish event
  sits where that reaches 0 (ARA1: path 7, base 19,362, finish at 19,361.9). `flagEventPathEvent` turns a finish event
  into `cRider_doFinishEvent` in the race modes. A reset (`cRider::checkForReset`: a reset surface, the patch flag
  0x02, stuck, an uber wipeout, a script) picks the nearest IsResetPath AI path (`switchToResetPath`); jump / reset zone
  events move the reset point past the zone (`getResetPos`).

## 17. Type 17, CameraFile (round T3A)

Read by `cCameraTriggerList::loadFromBuffer`. The codec keeps four head words and the rest raw: all 20 files
re-encode. Only the camera behind the results screen depends on it (the T0 strip test, T0.md §8.4); the compiler
emits it from `native/race.json` (bam) and leaves it out otherwise (Tricky has no camera triggers).

## 18. Type 21, Radar: the course-progress bar (round T3A)

`sRadarHeader`: node count, node offset, marker count, marker offset (bytes from the block start), f32 course length;
then the nodes, 0x14 bytes each (f32 axis x, axis y, origin x, origin y, distance), and the markers (i32 type, f32
distance: 0 the start, 2 the finish; 1 on slopestyle courses). All 11 files re-encode, gaps kept.
- ARA1: 325 nodes, one per vertex of the main track path chain; axis = the unit (-dy, dx) of the chain's segment, the
  distance strictly increasing; course length = the chain's length to the finish.
- The compiler builds one when the IR has none (`paths.build_radar`: lane 0's chain, 331 nodes on ARA1 against the
  retail 325, the same form); only the HUD's progress bar reads it (T0.md §8.4).
