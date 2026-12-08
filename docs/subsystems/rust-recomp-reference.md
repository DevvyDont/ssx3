<!-- Published copy of the working note subsystems/rust-recomp-reference.md (privacy-scrubbed and regenerated): do not edit it here. -->

# andersfischernielsen/ssx3-decomp: Rust static recompilation (reference)

*Investigated 2026-10-22 at their main 469ee26. Clone: `refs/ssx3-rust` (gitignored; cloned with `--filter=blob:limit=2m`, so the 74 MB demo video and large screenshots were not downloaded). Treat it as reference data: don't run its scripts (they expect the ISO in their tree).*

**Origin:** our fork's issue #4 (2026-10-20), by andersfischernielsen. That's a different account from candidtheartist and peak3project. They offered the repo as a resource, and the user replied that we'd use it as a reference with credit. **License MIT.** Single author, working with Claude and OpenCode: 578 commits between 2026-10-13 and 2026-10-22.

## What it is

It's **not a decomp**. It's a **static recompilation**, the N64Recomp / ps2-web-recomp approach:
- `recomp-ee` translates all 13,306 EE functions of `SLUS_207.72` to Rust ahead of time (`generated/ee`, built locally from the user's ISO, not committed). The game still runs on emulated guest RAM: a 32 MiB `Cpu` register file and PS2 float semantics.
- **5,092 of 11,844 functions** are hand-written typed Rust (`crates/ssx3-game/src/game/<dir>/<unit>.rs`, laid out like **our** `src/` tree). Each one is checked against its generated body by differential tests and RAM-identical race replays. They still reproduce registers and cycles, so they're PS2-shaped Rust, not idiomatic source.
- Everything around the game is native: wgpu rendering (**DX12** on Windows, Vulkan, Metal), a native MPEG-2 player behind Sony libmpeg's API, a native EA SNDDRV sound driver, `std::fs` file access, native libpad/libmc, and the EE kernel as coroutines. The IOP doesn't run.
- **It uses our fork as its readable reference.** Its `tools/refindex.py`, `refbody.py` and `refdossier2.py` read a local clone of DevvyDont/ssx3, and `overlap-functions.tsv` maps 9,515 addresses to our unit and name alongside theirs.
- **State (their README, 2026-10-22):** playable start to finish (races, freestyle, Conquer the Mountain, saves, 2-player split screen). Any resolution or aspect ratio, ultrawide, an FOV slider, high-refresh interpolation, texture dump/replace packs. A browser (WebAssembly/WebGPU) build exists on a branch. Known issue: light flares draw through geometry (`docs/investigation/flare-occlusion.md`).

## What it gives us, by roadmap step

### Step 1 (matching), small help now
- **Struct maps with live evidence**, in `docs/investigation/structs/` (rider.md 72 KB, render.md, world.md, camera.md, input.md, app.md). They were built from Ghidra, PCSX2 reads over PINE, and RAM dumps one frame apart. Each field has an offset, type, name, evidence and a confidence rating. **Their `Rider` (0xb40, the virtual base; vptr +0x6c0) uses the same offsets as our `cRider`.** Examples: our `unk_0DC`/`unk_0E0` are their `rubberBandBehind`/`rubberBandAhead` (live −50,000/+50,000 cm), and 0x8C0/0x8C8/0x8D0 are u64 bone masks (upper body, spine, head). Feed these to agents as CLASSHINT sources, and use them for `include/ai/rider.h` names (names don't change codegen).
- **Their render seam functions mostly aren't matched yet.** Of the 24 functions their boundary map names, 10 are 100% here (DrawModelSimple, the rider shadow/124 draws, TexMan_LoadTexture/BindTextures, SprStream_BeginBlock, RenderDepthFog, RenderColorFilter, SetDisplayMode, cAppMan_mainLoop). Still asm: PS2GraphicsMan_EndFrame 0x377A10, RenderFrame 0x363490, Renderer_DmaKickThread 0x382760, SetDisplayRegs 0x382AF0, Renderer_Init 0x375A40, DrawModel 0x37E238, rider skinned 0x37A610/0x37B548, tri-strip 0x379860, PS2BezierMan vt18 0x38B370, EmitMaterialSetup 0x364CD0, RenderBloom 0x36C790, EAFile_PlatformOpen 0x3E3208 and GameModule_Render 0x22B008. **These are the ones a PC port cuts at, so they're a good themed batch.**

### Step 2 (readability)
- **Names for every function**, in `generated/functions.tsv` (11,844 rows) and `generated/discovered-names.tsv` (1,465 more entry points). **They're guesses, not symbols.** Pass 1 (`docs/investigation/naming.md`) was evidence-based: allocation-name strings → ctors, vtable slots → `Class_vNN`, newlib/libgcc/SDK by structure, RPC numbers and error strings. Later passes named everything. Where we have real names (1,042 overlaps) they agree in only 4, though many are synonyms (`_ctor` for our ctor name, `Init` for `onCreateScreen`). Good candidates for our ~8,500 `func_XXXXXXXX`; library names (libc, libkernl, libpad, libmc, libcdvd, libmpeg) are the most reliable. Importing them is a config change (symbol names), so that's a later user decision.
- Their typed Rust bodies are a second readable view of hot functions, mostly ones with no C in our tree.

### Step 3 (PC port), the big one
- **`docs/investigation/phase3-boundaries.md`** maps where the game hands work to the hardware, with addresses and confidence ratings:
  - **Files:** `EAFile_Platform{Open,Read,Close,GetSize,GetLsn,Write}` (0x3E3208..0x3E3538). One caller each; completion goes through `EAFile_CompleteRequest`. EA also left a `host0:` device path.
  - **Sound, two levels:** (A) below the EE SND library: the per-tick tag-buffer DMA at 0x50C800, `SND_IopUpload`, the init/effect RPC and the IOP tick. Voice commands travel through a shared command block, not RPC. (B) optionally, the SND C API.
  - **Frame loop:** `App_VSyncTick` driven by a host 60 Hz timer, plus `PS2ExecMan_WaitFrame` and the EATimer counter 0x450DD0. Logic is fixed-step and pad-queue-driven: up to 12 Updates per Render.
  - **Rendering:** the PS2GraphicsMan vtable (0x493260, 125 slots), the draw slots by family (95/96 models, 99–101/124 riders, 71 strips, 72–81 2D, 82–86 particles and trails, 89 shadow volume, 90 board wake, Bézier vt 18, grid meshes, the post passes), `DeferMan` (0x80-byte records), and RenderFrame/EndFrame.
- **`docs/plans/native-rendering.md`** shows how they reached "native draws, no packets", step by step:
  - N1: the 7 VU1 microprograms rewritten as GPU shaders.
  - N2: capture each draw function's inputs, then rebuild the frame from DeferMan's buckets, then make the draw functions and RenderFrame native with no VIF/GIF packets.
  - N3: no guest-RAM snapshot.
  - N4: GS detached.
  - N5: movies.
  - Each step lists its gate and its pitfalls (streaming reuse of model memory, VifBuff double buffering, bones on the scratchpad, lens-flare depth queries).
- **The VU1 programs as readable, bit-exact Rust:** `crates/ssx3-render/src/mat1.rs`..`mat6.rs`, plus `bezier.rs`. They cover transform, lighting, skinning, Bézier terrain, particles and snow, and they're the spec any shader port needs. WGSL versions are in `crates/ssx3-gfx/src/gpuvu/*.wgsl`.
- **Native draw functions:** `crates/ssx3-game/src/packetless/` (model, rider, bezier, fog, post, sprites, glyphs, lines, ribbon, target, frame).
- Also: `crates/ssx3-snd` (EA SNDDRV in Rust), `ssx3-mc` (PS2 memory card FS; saves byte-identical), `ssx3-mpeg`, `docs/investigation/phase3-sound.md` (40 KB), `phase3-files.md`, `phase3-frame-loop.md`, `boot-path.md`.
- **Caveat:** their native code works on guest addresses (`gm+0xe84`, offsets into emulated RAM) and the PS2 ABI. A source port of our C++ would run natively with real pointers, so this is a **spec and design reference**, not a drop-in. Possible routes: port the renderer design to C++, or link their Rust renderer (`ssx3-gfx`) over a C ABI (MIT allows it). That's a decision for step 3.

### Step 4 (online)
Nothing yet: their network and USB modules are stubbed. Their 2-player split-screen (`SSX3_PAD2=1`) confirms the 2-human path runs.

## Credit
If we take anything from it (names, struct field names, design), credit andersfischernielsen/ssx3-decomp (MIT) in the commit, as with peak3project and candidtheartist. Use a plain URL or the name, with no `@` mentions.

## Follow-ups done (2026-10-22)
- `include/ai/rider.h`: 66 cRider and 4 sRiderPair names from their rider.md (tagged `[X]`, fork cc05476).
- Seam batch `ps` (5 Opus agents) on the 14 unmatched boundary functions plus func_00362DE8, with their docs and ports as reference. Results are in PROGRESS and stuck.md (private notes).
- CHEATSHEET points agents at their `structs/` maps for classes without a header.
