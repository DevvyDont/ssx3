<!-- Published copy of the working note tracks/WSCRIPT.md (privacy-scrubbed and regenerated): do not edit it here. -->

# World scripts: the type-16 container, Luno bytecode, the bindings (round R2A1)

*Round R2A1, 2026-12-05: phase 1 of R2a (RECON_MEGAPLEX.md (private notes) §4-5). Fork f2ab0c75, workspace 301a76a.
**[verified]** = read in the fork's matched C (file given) and checked on the user's SSX 3 (NTSC-U) disc by
`tools/tracks/wscript.py check`; **[I]** = inference. Retail scripts and their disassemblies stay in scratch: this note
describes the formats, with a few short opcode examples.*

## 0. Summary

- **Where the scripts live.** In each world section's type-16 (ColdSpell) block, the same file as the collide records
  and the spline data (FORMAT.md §15): one file per section, loaded by `cWScriptCache` and fixed up by
  `cWScriptCacheEntry::resolve` (src/world/wscriptcache.cpp). BAM.BIG has 44 such files with scripts (5 skies: none),
  4,000 scripts, 138,407 instructions [verified].
- **The code is Luno bytecode**: EA's small register VM (`cLunoVM::execute`, src/luno/lunovm.cpp, matched). A script
  is one compiled chunk (`"LUN\0"` header, instruction words, a function table); the world-script manager runs its
  function 0. 31 of the VM's 42 op codes occur on the disc.
- **The nodes come from C functions.** `callc` calls `gLunoCFunctions[i]` (111 entries, D_00441F38; the script functions
  of src/seg/seg_1FBE38.cpp): `MakeObject`, `MakeAnimObject`, `AddUVScroll`, `AddTexFlip`, `MakeDebounce`, `Signal`,
  `PlayAudio`, ... Arguments are **keyword pushes**: each push names the index of a field of the function's parameter
  block (On Tour's `t<Name>Data`); fields not pushed keep the function's defaults.
- **The binding is in the collide record.** An instance's handle names its collide record; the record's
  `InstanceScriptId` (+8) names a row of six script ids (init, focus, collide, lose focus, expire, frame update);
  the manager runs the row's script on that event with the instance as the *current instance* (an `InstId` of -1).
- **`tools/tracks/wscript.py`** disassembles a file to text and assembles text back: every retail file round trips
  byte-identical (dis -> asm onto the script-less file), and its register / stack-depth inference equals retail's on
  all 4,000 scripts. `inject` rebuilds a compiled world's file from a text; the proof used it on Megaplex (§6).

## 1. The file

`tScriptFileHeader` (0x5C; include/wscript/wscriptcache.h): cookie halfword 0x1000, coldfusion, scriptcookie, the
world checksum (FORMAT.md §6.5), then count + offset pairs. Retail order, each table right after the previous
[verified, check]:

| Part | Size | Content |
|---|---|---|
| globals | 4 x n | script ids run once per section by `cWScriptMan::runGlobalScripts` (world load, restarts) |
| instance rows | 0x18 x n | `tWScriptInstanceData`: six script ids, `eWScriptInstanceScript` 0-5 |
| tasks | 0x38 x n | `tWScriptTaskData`: id, 3 task script ids, 10 event script ids |
| missions | 0x54 x n | `tWScriptMissionData`: a process (id, tasks, task offset, 3 + 10 ids), 4 mission ids, scope |
| processes | 0x40 x n | `tWScriptProcessData` (none on the disc) |
| script table | 4 x n | the file offset of each script |
| (zeros to 16) | | |
| scripts | | the Luno chunks, back to back, in table order |
| (zeros to 16) | | |
| collide tables | | records, handles, entries, splines (FORMAT.md §15) |

- A **script id** is a tResourceID: section | index << 8, the index into the script table. `-1` = none.
- A mission's task offset points into the task table (all 88 on the disc); the tool writes it as a task index.
- The script-less form the compiler writes (every count 0, every offset 0x5C, the collide tables at 0x5C, no padding)
  is what `wscript.py strip` makes of a retail file.
- On the disc: 165 globals, 623 tasks, 88 missions, 0 processes; instance rows use focus (767), collide (1,127),
  expire (629), frame update (276) and lose focus (145); **no row uses init**.

## 2. A chunk and its bytecode

`tChunkHeader` (include/luno/lunofunc.h): `"LUN\0"`, FunctionOffset, LiteralOffset, ChunkSize. On the disc
LiteralOffset = ChunkSize: no literals. The instruction words run from +0x10 to FunctionOffset; then 16 bytes per
function: `-(the entry's own offset)` (a self-relative pointer to the chunk start), the first instruction, the
**register count**, the **argument-stack depth** [verified: both inferred from the code equal retail's on every
script]. `luno_cLunoVM_run` sizes the registers from **function 0's** count, so function 0 carries the largest. Register
0 holds the section's global table, register 1 the argument (nil for the manager's runs).

A word is `op | A << 8 | B << 16 | C << 24`; jumps hold a 16-bit instruction index in B-C; some ops take the next word.
Unused bytes are 0, except `retnil`'s A (0xFF) [verified]. The tool's mnemonics (`eLunoOpCode`):

| Op | Mnemonic | Operands | Op | Mnemonic | Operands |
|---|---|---|---|---|---|
| 0 | jmp | L | 21 | loadid | rA, id (next word: a resource id) |
| 1 / 2 | jt / jf | rA, L | 22 | loadi | rA, int |
| 3-10 | eq ne ge gt le lt or and | rA, rB, rC | 23 | loadf | rA, float |
| 11 / 19 | move / move2 | rA, rB | 24 / 18 / 28 | tget / tset / tappend | rA, rB, rC |
| 12-17 | add sub mul div pow mod | rA, rB, rC | 25 / 30 / 31 | newtable / loadnil / ret | rA |
| 20 | loadx | rA, hash (next word) | 27 | call | rA, rB (function), rC (argument) |
| 29 | loadfn | rA, fnN (this chunk) | 32 | push | key, rB |
| 33 | callc | rA, C function, count | 34 / 35 | not / neg | rA, rB |
| 36 | forstep | rA, rB, rC, L | 37 / 39 | pushi / pushid | key, int / resource id |
| 38 | pushf | key, float | 40 / 41 | pushsi / pushsf | key, byte (as int / float) |
| 42 | retnil | | | | |

- The pairs the VM runs alike are the compiler's types: **`pushid` / `loadid` carry resource ids** (10,870 + 477 on
  the disc, all ids), `pushi` / `loadi` plain ints. Negative floats are `loadf` + `neg`.
- `callc rA, F, n` takes the last n pushes as its arguments: each push's key is the index of a field of F's parameter
  block (the C function copies its defaults, then writes each argument at `buf[key]`, an int turned into a float where
  the field is a float: seg_1FBE38.cpp `setArgField`). The tool's `CFUNCS` lists all 111 with their fields.
- Example (a retail focus script, the pattern the rings use):
  `callc r2, MakeObject, 0` / `pushsi 4, 0 ; UScroll` / `loadf r2, 0.004` / `neg r2, r2` / `push 5, r2 ; VScroll` /
  `pushsi 6, 1 ; TimeOn` / `pushsi 7, 0 ; TimeOff` / `callc r2, AddUVScroll, 4` / `retnil`.
- Globals use the tables: `loadfn r2, fn1` / `loadx r3, 0x<hash>` / `tset r0, r3, r2` stores function 1 of the
  chunk in the section's global table under a hash; the script engine's world events and `cGameState` call such
  functions by hash (`cWScriptMan::runFunc`).

## 3. The bindings and when scripts run [verified: src/wscript/wscriptman.cpp, src/seg/seg_1218.cpp, src/ai/rider.cpp]

- **Lookup**: `cWorld::getWScriptHeaderId(inst, event)` reads the instance's collide record (`m_pCollideRecord`, set by
  resolve from the handle table), its `InstanceScriptId` (section | row << 8), then the row's script id for the event.
  Every instance with the same record shares the row (retail: 579 rows serve several records' instances alike).
- **Focus / lose focus**: `cFocusMan::update` (cAI's update) collects the instances in a box around each focus position
  every 20 AI ticks or after a 20 m move; an instance counts only with a node or a focus / lose-focus script. An
  instance entering focus without a node runs its **focus** script; one leaving runs lose focus, or its node's
  `loseFocus`. Retail props build their nodes here (a focus script with `InstId` -1).
- **Collide**: a rider (any being, AI too) that hits an instance without a node runs its **collide** script
  (`cRider::updateSplit10` -> `doOnCollideScript`); a human also raises the collide event for process / task scripts.
  With a node, the node's `onCollide` takes the hit instead. Retail triggers are box records (method 2, InitFlags
  0x200000): their collide script starts nodes on other instances, then `MakeDebounce` on itself (the re-trigger
  lockout: the node takes the next hits).
- **Expire / frame update**: a node's expiry runs the instance's expire script; nodes run the frame-update script,
  where `FrameUpdateEvent(InstId, Frame)` asks whether an animation passed a frame. These are SSX 3's timed steps.
- **Init** exists (`cObjectInterface_runInitScript`, from a node's init) but no retail row uses it.
- Scripts run to completion (no wait op). Time comes from nodes: an AnimObject's start delay (`Signal` 100, seconds),
  a Debounce's lifetime and its expire script, animation frames and frame-update scripts, or process tasks.

## 4. The C functions the props need (fields by index; the tool's `funcs` prints all)

- 0 `MakeObject`: InstId (-1), Solid, ForceVisible. A plain move node, the base for modifiers.
- 1 `MakeDebounce`: InstId, Time (s), Type, Visible. 2 `MakeDead`: InstId, Type. 32 `Expire`: InstId, Type.
- 3 `MakeAnimObject`: InstId, Type (1 cycle, 2 oscillate, else once; default 1), Dir (1 = backwards), FromTime,
  ToTime (frames; -1 = the model's), Speed (30 = normal), SpeedRange, StartTime (-1), RandomStart, ForceVisible.
- 21 `AddUVScroll`: InstId, Type (5), UStart, VStart, UScroll, VScroll (**per tick**: `UV += UVScroll` each update;
  default 1/60), TimeOn (1), TimeOff, AngVel, Axis. 22 `AddTexFlip`: InstId, Type, StartId, Dir, Speed.
- 28 `Signal`: InstId, Signal, Arg, to the instance's node: AnimObject 100 start delay (s), 101 time, 102 speed,
  103 / 104 to / from; UVScroll 200-205.
- 29 / 58 `HideInstance` / `ShowInstance`: InstId. 30 / 31 `PlayAudio` / `AttachAudio`: InstId, SoundId (, Mesh).
- 55 `FrameUpdateEvent`: InstId, Frame (asks the node's animation; frame-update scripts).

`InstId` -1 is the current instance; otherwise section | instance RID << 8. Modifier functions (21, 22, 24, ...) need
the instance's node to be a move node (`MakeObject` first, as retail does).

## 5. The tool

```
python3 -I tools/tracks/wscript.py --iso ISO check                     # every retail file round trips
python3 -I tools/tracks/wscript.py --iso ISO dis --section ARA1 -o F   # a section's file as text (keep in scratch)
python3 -I tools/tracks/wscript.py --file F.ws strip -o OUT.ws          # the script-less form
python3 -I tools/tracks/wscript.py asm TEXT --base BASE.ws -o OUT.ws   # text onto a file's header and collide tables
python3 -I tools/tracks/wscript.py --big W.BIG inject --section 0 TEXT -o OUT.BIG   # a compiled world, rebuilt
python3 -I tools/tracks/wscript.py funcs                               # the C functions and their fields
```

The text: `wscript 1`, then `global ID`, `instance ROW focus=ID collide=ID ...`, `task` / `mission` / `process`
lines, `bind RECORD ROWID` (a record's InstanceScriptId), `bind-instance RID ROWID [method=M] [init=F]` (one
instance: its record, or a copy when other instances share it; method / init make a drawn instance a box trigger),
then `script N` ... `end` blocks of `func N [regs=R] [args=A]`, labels `NAME:` and instructions. `call NAME field=value
... [-> rN]` expands to the shortest pushes and the `callc` (`0:12` is a resource id, `1.5` a float, `7` an int).
Without `regs=` / `args=` the counts are inferred (retail's rule). `check` also re-infers every retail script's counts.

## 6. The proof: Megaplex (scratch, Linux lockstep, autopilot race, 6 riders)

- **Data.** The T-series `TRK_MEGAPLE_R.BIG` (recompiled from the user's IR with the fork's compile.py:
  byte-identical to the mount's), plus `wscript.py inject` of a 49-script text written by a scratch generator from the
  IR's object names and Tricky's node graph (RECON_MEGAPLEX.md (private notes)). Section 0's file: 17,848 -> 29,324 bytes, 485
  records.
  - Script 0 (focus): `MakeObject`, `AddUVScroll UScroll=0 VScroll=0.0016666667 TimeOn=1 TimeOff=0` (Tricky's
    0.1 / s), row 0, one `bind 183 0:0`: the 113 `Chute_Ring` instances share record 183 and no other does.
  - Scripts 1-48 (collide), one per bumper chain: `MakeAnimObject InstId=PILLAR Type=0 Speed=30` per pillar,
    `Signal Signal=100 Arg=0.2 k` (the k-th pillar's start delay), `MakeDebounce Time=3` (Tricky's Debounce).
    171 pillar references, 25 distinct instances (`Mdl_DynAnim_PillarMiddle`, IR model 292). The triggers: each
    button's face, made a box trigger by `bind-instance FACE 0:k method=2 init=0x210000 surface=0,0,2,-1` (a copy of
    its record with retail's trigger fields; the importer drops Tricky's hit-only boxes, §7).
- **A probe build** (scratch only: `[wscript]` lines from cLunoVM CallC, cWScriptMan::runScript, the UVScroll update
  and cAnimObjectNode::updateNode, `SSX3_WSCRIPT_LOG=1`).
- **Rings.** The focus script ran 203 times in 6,000 ticks (rings entering focus); the modifier's v grows 0.1 a
  second (0.001667 a tick). `play/review/r2a1/rings_uvscroll_diff_f1160.png`: the scripted frame, and the pixels that
  differ from the unscripted run's same frame (the same camera: the tick logs are identical): the rings only.
- **Bumpers.** 20 trigger runs in 6,000 ticks, by all 6 riders (human and AI). The first: race tick 1176, rider 0
  through button RID 668: 4 `MakeAnimObject`, 3 `Signal` 100, `MakeDebounce`; the nodes wait out their delays.
  - As imported, the pillars have **no SSX 3 animation** (IR `anim` null: the Tricky importer keeps the PBD animation
    raw), so each AnimObject completes at once (time 0, complete) and nothing moves. No fault.
  - With a synthetic animation in a scratch IR copy (model 292's root node: tz from rest - 400 cm to rest over 1 s,
    `anim_time` 1 s; canonical JSON, the manifest updated, recompiled), the nodes' time runs 0 -> 1 s and **the
    pillars rise**: `pillars_scripted_f1668-1740.png` against `pillars_plain_f1668-1740.png`, and
    `pillars_diff_f1716.png`. The chain works end to end; only the animation data is missing.
- **Gates.** `classic_check.sh` on the probe build: identical (3,000 race ticks). Scripted vs unscripted Megaplex: the
  tick logs are identical (6,147 race ticks; triggers and modifiers do not touch the simulation). `SSX3_SYNCTEST=8` on
  the scripted Megaplex: 4 x 600 frames, 600 rollbacks each (4,800 ticks re-simulated), **0 failures**; trigger
  scripts ran inside re-simulated windows (162 runs counting re-simulations), the nodes live in the snapshotted arena.
  `determinism_audit.py` on the probe build: 3 findings, all the probe's logging (getenv / stderr / fputc in the 4
  probed functions); the delivery changes no binary.

## 7. Phase 2: what the importer, the IR and the compiler need

- **IR**: a scripts chunk (rows, script texts in this tool's syntax or a structured form, bindings by IR instance),
  and the compiler writes the type-16 file in retail order (§1) with per-instance records where instances share a
  record but not a binding (as `bind_instance` does). The ids: section | script index << 8; `InstId` arguments are
  section | instance RID << 8, known only after the compiler's instance order: the compiler must resolve IR instance
  references in scripts.
- **Triggers**: Tricky's hit-only boxes must survive import as instances with a box record (method 2, InitFlags
  0x200000 hidden / 0x210000 drawn, one surface (0, 0, 2, -1)). The box test runs against the instance's render model
  mesh-node boxes (`IsBoxInt`), so a hidden trigger still needs a model with a box.
- **Animations**: decode Tricky's PBD animations into IR `anim` channels (the pillars first). Without them every
  AnimObject is a no-op. **Done (R2A2A, importer 11, TRICKY.md §17):** every block is in the IR. The pillars
  **sink** 9 m in 0.68 s and come back at 9.4-10 s (the data's keys; §6's synthetic rise was a stand-in); with R2A1's
  scripts on the new IR they do so in the port, and the sync test holds. Tricky's record maps onto `MakeAnimObject`
  field for field: +12 Type (0 once, 1 cycle, 2 oscillate), +16 / +20 FromTime / ToTime (frames), +24 Speed, +28
  SpeedRange, +36 RandomStart, +40 = 4 Dir reverse; a once node with a slot-3 effect holds its last frame.
- **Per Tricky node type** (the script calls; [I] where not yet tried):
  - AnimObject (256) -> `MakeAnimObject` (Type, Dir, FromTime / ToTime, Speed); its start delay -> `Signal` 100.
  - AnimDelta (257), AnimCombo (258) [I] -> `MakeAnimObject` ranges, `Signal` 101-104.
  - UVScroll -> a focus script: `MakeObject` + `AddUVScroll` (per-second rates / 60).
  - TexFlip (11) -> `MakeObject` + `AddTexFlip`.
  - Debounce (2) -> `MakeDebounce` on the trigger (Time).
  - Dead / restore (5) -> `MakeDead`, `HideInstance` / `ShowInstance`; Hide (25) -> `HideInstance`.
  - Sound (8) -> `PlayAudio` / `AttachAudio` (needs SSX 3 sound ids).
  - Signal (3) -> `Signal`; waits (4) -> `Signal` 100 delays, a Debounce's expire script or `FrameUpdateEvent`.
  - Cracked, LapBoost, ZBoost: no SSX 3 script equivalent; they stay in pc/tracks.
- Events: Tricky's trigger chains -> collide scripts; always-on props (UV scroll, texture flips, idle animations) ->
  focus scripts (built when the rider nears them, as retail does).

## 8. Phase 2 done (round R2A2B, 2026-12-05)

Tricky's effect chains are now SSX 3 world scripts end to end: importer 12 (`scripts.py`, TRICKY.md §18) writes
IR 1.7's scripts chunk (IR.md §18), and compiler 12 (COMPILER.md §15) writes the type-16 file through this tool's
assembler (`asm_file` on the compiled file's tables), ids resolved after the instance order. §7's list, as done:

- IR chunk, bindings by IR instance, `InstId` resolved by the compiler: done. Rows and texts are deduplicated.
- Triggers: kept as hidden instances with a box trigger record (method 2, 0x200000, one surface (0, 0, 2, -1)): done.
- AnimObject / AnimDelta / AnimCombo, UVScroll, TexFlip, Debounce, State, Signal, waits (`Signal` 100), Hide: done.
  UVScroll's rates are per 60 Hz frame on both games (no / 60: §7's guess was wrong). AnimObject's +32 is not a
  delay (TRICKY.md §18.2).
- Sounds and particles: left out, counted (R2c). Cracked, LapBoost, ZBoost, TubeEndBoost: pc/tracks.
- Proof: every compiled world's type-16 file round trips through `check` (Megaplex 86 scripts, 2,836 instructions);
  retail's 44 files still round trip. In the port Megaplex's button hits sink their pillars and the rings scroll
  (COMPILER.md §15.6, frames in play/review/r2a2b/).

## 9. Hit effects: expire scripts, MakeMeshAnim, MakeCounter (round R2B, 2026-12-05)

*No change to `wscript.py`: its tables already carry the expire event and the two functions. Counts over the 45
retail files from `dis` (scratch).*

- **Retail's use.** `MakeDead` 1,399 calls, `MakeMeshAnim` 593, `MakeCounter` 0. The usual breakable (ARA1's script
  15): `MakeDead` Type 3 (restore) on itself, then `MakeMeshAnim InstId=8:2086 Type=1 VelZ=700` on its debris twin.
  Retail binds no expire script that importer 14 imitates; SSX 3 runs one when an instance's node expires
  (cCounterNode at 0, cMeshAnimNode at the end of its life), and pc/tracks runs a Cracked pane's at its break.
- **Importer 14's scripts** (TRICKY.md §20): MeshAnim -> `MakeMeshAnim` (Type, Drag, Life, Disperse, VelScale, AngVel
  458.37); Counter -> `MakeCounter` StartCount, its signals 1 / 2 / 3 -> `Signal` 500 / 501 / 502; Cracked -> its
  look (`MakeObject` + `AddTexFlip` StartId 1, Speed 0) in the collide script and the strength in pc/tracks; slot 4
  -> the expire script of an instance whose own chains make a Cracked node or a Counter.
- **Proof:** every compiled world's type-16 file decodes and re-encodes byte for byte (`check`), retail's 44 too
  (COMPILER.md §17.3).

## 10. Sounds and collide scripts on imported tracks (rounds R2C / R2C2, 2026-12-05)

- `PlayAudio` (30): its field types (`PlayAudioFunc_types`, sdata 0x3A4C28) are InstId 1 (Int) and SoundId 3
  (Index); `setArgField` stores both as given. InstId -1 is the running script's instance (`cWScriptMan::Inst`), else
  a handle resolved through the section's instance table; the call is `cSSXAudio::WorldSound(instance, SoundId)`.
- On an imported track (hook track_world_sound, pc/tracks/sounds.cpp) SoundId is Tricky's: the course bank's patch
  in bits 0-7 and the frames to wait in bits 8 and up (SSX 3's scripts have no wait), played from bank slot 8.
- A collide script runs on the instance `doOnCollideScript` is given (`Inst` = the intersect info's instance, whose
  header row names the script). The compiler binds a pane's or a target's collide script to the instance with its
  collision record (its carrier); pc/tracks passes that instance, whatever the rider touched (R2C2: a hit that named a
  Megaplex pane's cover, which has no script, ran nothing; R2C's race played no 65).
- A Counter's output: `MakeCounter` in the focus script, `Signal` 502 from each source, the expire script at 0
  (Pipedream: PlayAudio 82). A Signal before the focus script ran finds no Counter and is lost (TRICKY.md 22.5).
