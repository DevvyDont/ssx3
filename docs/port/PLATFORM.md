<!-- Published copy of the working note port/PLATFORM.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Platform layer: draft design (phase 3 groundwork)

*Status (2026-12-07): the module design. PORT_LAYER.md (the user's decisions of 2026-12-03) fixed its open choices
and wins where the two differ; HOST_BUILD.md tracks what was built.*

*Draft, 2026-11-30. The facts behind it are in `INVENTORY.md`. A proposal, not a decision. Nothing here is built.*

## Principles

1. **The matching build stays byte-identical.**
   - Every host change sits behind `#ifndef __R5900__` (the convention `include/fakematch.h` already uses) or in new files.
   - `tools/elf_check.sh` must still pass.
   - The opt-in rule (CLAUDE.md (private notes) M8) applies.
2. **Cut where EA cut.** On Tour's PSP build shows EA's own platform line (INVENTORY §8):
   - RealCore `system/` and `file/` (`THREAD_`, `TIMER_`, `FILEDEV_`, `CDVD_`)
   - snd `library/<plat>` (`SNDDRV_`, `SNDPLATFORM_`)
   - rcmp `av/` and `decoder/<plat>`
   - realmemcard
   - the `c<Plat>*` subclasses behind factory functions

   SSX 3 has the same names, so we replace that set and leave the "cmn" code alone.
3. **Select per function, not per unit.**
   - Splat units mix classes. For example, `render/particle.cpp` holds both `cPS2GraphicsMan` and the generic emitters.
   - The host build therefore uses a manifest listing which retail functions `plat/` replaces. It is the same idea as M8's per-function list.
4. **Start with a 32-bit host** (`clang -m32` / i686), so the 32-bit layout, in-place pointer fixups and the 9,740 `CHECK_OFFSET`s stay valid. A 64-bit host is later work.
5. **Generated game data never enters git** (hard rule 1). The host build regenerates `.data` / `.rodata` / `.bss` from the user's own splat output at build time, as the PS2 build already does.

## Modules

Each entry gives what the module replaces, the seam it hooks, its stub, and the real implementation that comes later.

### `plat/core`: build glue and the EE ISA shims
- **Replaces:**
  - EE types: `ulong` → `uint64_t`; `long long` and `mode(TI)` → `struct q128 { uint32_t w[4]; } __attribute__((aligned(16)))`.
  - Inline asm, through C helper headers:
    - `ee_vu0.h`: about 40 idioms cover 1,720 of 1,748 VU0 statements.
    - `ee_fpu.h`: `sqrtf` / `fabsf` / truncating cvt / min / max.
    - `ee_mmi.h`: 16-byte copies, `plzcw`.
  - g++ 2.95 dialect: `va_start` through `<stdarg.h>` in place of `__builtin_args_info` / `__builtin_next_arg`; `<?` / `>?` → `ee_min` / `ee_max`; a `__builtin_type_info` shim.
  - The Sony runtime: crt0, newlib, libgcc, libstdc++ EH / tinfo → the host CRT.
- **Seams:**
  - Each `__asm__` statement gets `#ifdef __R5900__ … #else <helper> #endif`. It is mechanical: `inline_asm.tsv (private notes)` lists every site with its kind.
  - Asm *labels* (16,193) stay: clang honours `__asm__("name")` on declarations, so they keep the retail symbol names.
- **Generated:**
  - `tools/port/gen_hostdata.py` turns `asm/data/*.s` into a host `.S`: `.word sym` → `.long sym`, keeping labels and alignment; `.lit4` and jump tables dropped.
  - A `.bss` / `.sbss` blob with labels at the retail offsets (2,674 symbols), and a host `__CTOR_LIST__` walker (39 entries).
  - `.vutext` is kept as bytes, for reference only.

### `plat/mem`
- **Replaces:**
  - `EndOfHeap`: a host arena (start with 64 MB, one allocation). *Boot (BOOT.md): 64 MB fixed at 0x08000000;
    dlmalloc's int math breaks above 0x80000000.*
  - Scratchpad `0x70000000`: ~~a 16 KB static buffer behind `SPR_BASE`~~ *(round boot: host/plat/hwmap.c maps
    the scratchpad, the EE register, VU memory and GS privileged windows at their PS2 addresses; the register pages
    are trapped, see BOOT.md "MMIO trap layer")*.
  - The `0x30000000` / `0x20000000` mirrors and `FlushCache`: identity / no-op. *Boot: the mirrors are real
    mappings: the arena and .data / .bss are memfd mappings also shown at +0x20000000 / +0x30000000 (the renderer
    writes through `p | 0x30000000`).*
  - IOP heap (`sceSifAllocIopHeap`): host `malloc`.
- **Keeps:** `cMemMan`, `cMemBlockMan`, RealCore `MEM_*` and `dlmalloc.c`. Keeping the game's own allocator preserves fragmentation behaviour and the fixed-address assumptions.

### `plat/thread`: an EE kernel shim plus time
- **Replaces** the 34 kernel calls used outside the SDK (160 sites):
  - threads, semaphores, `SleepThread` / `WakeupThread`, `RotateThreadReadyQueue`
  - alarms (`SetAlarm` / `iSetAlarm`)
  - `AddIntcHandler(2)` / `AddDmacHandler` and `EnableIntc` / `DisableIntc`
  - `GetThreadId` / `ReferThreadStatus`
- **Model:**
  - **Emulate the EE scheduler, not the host one.** Each EE thread is a host fiber (Windows Fibers / `ucontext`), or an OS thread holding a single "EE baton".
  - Strict priority, no preemption at equal priority, one runnable at a time.
  - Interrupts become "virtual INTC" events delivered at scheduling points: INTC 2/3 vblank at 59.94 Hz from a host clock, and the timer used by `tmrint`.
  - This keeps `cPS2ExecutionMan` (timer thread priority main − 1, loader thread main + 1), `CDVD_readerThread`, `SNDDRV_thread`, `NetLib_queueThread` and RealCore `THREAD_` / `MUTEX_` / `SYNCTASK_` / `TIMER_` running **unchanged**.
- **Alternative (later).** Replace at EA's line instead: `cPCExecutionMan` plus RealCore `THREAD_` / `TIMER_` / `SIGNAL_`, as On Tour did. Only after the shim boots.
- **Frame clock.** `cAppMan_mainLoop` already decouples updates (fixed 60 Hz ticks, MaxUpdateSteps) from rendering. The host feeds ticks from `QueryPerformanceCounter`. A later option is uncapped render with interpolation (behaviour change, so opt-in).

### `plat/iop`
- **Replaces:**
  - `bxIop_*` (10 functions): module loads succeed and the power-off handler is a no-op.
  - `bxIop_rebootWithDnasImage` / DNAS: report success.
  - `sceSif*`: stubs that fail loudly if reached.
  - `LoadExecPS2` (network-setup GUI, exit): host exit.
  - IOP-side behaviour lives in the modules that consume it (`plat/audio`, `plat/net`, `plat/fs`), not here.

### `plat/fs`: files and streaming
- **Replaces** RealCore's device layer, as On Tour's `realcore/file/psp` did:
  - `FILEDEV_*` (9 functions)
  - `CDVD_*` (15)
  - `cd_recoverReadError`
  - `sceCd*`: `sceCdInit` / `DiskReady` OK; `sceCdReadClock` → host clock.
- **Backend.** An ISO9660 reader over the user's `SSX 3 (USA).iso` (read-only), or a directory the user extracted. The `host:` device maps to a dev folder.
- **Keeps** `FILESYS_` / `ASYNCFILE_` / `STREAM_` / `BIG_` / `cBigFile` and the world streamer (`cStreamMan`), with the same request / complete / cancel semantics.
- **[G]** The bandwidth model (`cStreamPause`) can stay as is. Host reads finish early, which is harmless.

### `plat/input`
- **Replaces:**
  - `cPadDevice_construct` → `cPCPadDevice : cPadDevice`: XInput plus a keyboard mapping into the same `sampleButtons(float* values, n)` array, with vibration through `setActuator`.
  - `kbReader_*` (USB keyboard, used for chat and name entry) → host text input.
- **Keeps** `cPadCache`, `cInputPad` and the data-driven `cInputMapParser`. PC bindings can become new identifiers in the input map file.

### `plat/save`: memory card
- **Done (round P9, SAVE.md):** libmc over a folder, not a `cPCMemCard`. `host/plat/memcard.c` serves the 13 libmc
  calls the game links from `<save dir>/mc0` (port 0; port 1 only with `SSX3_MC1=1`). Card directories are host
  directories and card files keep the PS2's bytes, so PS2 / PCSX2 saves can be imported with a tool (SAVE.md).
  - The save dir is `SSX3_SAVE_DIR`, else `%APPDATA%\SSX3` (Windows) or `$XDG_DATA_HOME/ssx3` (Linux).
  - Writes are crash-safe: a temporary file is renamed over the old one. A save the game overwrites (it deletes the
    old save first) is kept until the new one is complete; the boot rolls an unfinished one back.
- **Keeps** the game's `cPS2MemCard`, the save / load overlays, and DirtySock's `slogin_` / `saveRec_` (encrypted
  account records) on top of it, unchanged.
- *Boot (BOOT.md crash 28): an empty card is still what lets the FE's boot check go on by itself: the autoload finds no
  save, where "no card" would wait for a button.*

### `plat/audio`
- **Replaces** the snd platform layer: `SNDPLATFORM_*` (27 functions), `SNDDRV_*` (35) and `cPS2SoundManager` (sound RAM).
  - **Stub:** a null driver. It accepts bank downloads into host memory, reports voices ended at once, and consumes the mixed buffer each tick.
    *Boot: host/plat/audio.c replaces `SNDPLATFORM_init` / `_restore` (host/replaced_functions.txt). Its init does
    the EE half of the real one, the IOP command buffer (`SNDDRV_buildIopCommandBuffer`, written by the voice bodies,
    never sent) and the EE software mixer (`MIX_create`) that packet streams (movies, music, speech) play on, so the
    game's `SNDPLATFORM_packetplay` runs (BOOT.md crashes 33, 37). No `SNDDRV_thread`: the mixer never runs and no
    voice ends; the driver tick (`SNDDRV_thread`'s work at the output rate) is the real module's first piece.*
  - **Real:**
    1. An output sink (XAudio2 / WASAPI) for `MIX_audio`'s PCM, which the EE already mixes in software.
    2. A software voice engine for "render kind 8", the SPU2 hardware voices: VAG ADPCM decode, pitch, volume / pan, end flags.
    3. A reverb that stands in for SPU2's.
- **Drops** `DTSENC_*` (DTS encoding over S/PDIF).
- **Keeps** `MIX_`, `SFILTER_` (EA-XA / MT decoders), `PATH_`, `SPCH_` and `SNDI_` as C. This needs C for the 4 hand-written decoders (`decodexac*`, `lpcSynthesisFilter`, `MIXI_convert16ToFloatUnaligned`) and the VU0 asm helpers.

### `plat/movie`
- **Replaces** `PS2_SONY_CODEC_*` and libmpeg / IPU under `RCMP_AV_PLAYER_*`. Stub: "movie finished". Real: an MPEG-2 decoder (pl_mpeg or FFmpeg) producing frames as a texture.
- **Keeps** the RCMP player state machine above it.
- *Boot (BOOT.md crash 34): host/plat/movie.cpp replaces one level higher, at EA's PS2 AV player
  (`RCMP_AV_PLAYER_Init` / `_GetFirstFrame` / `_GetFrame` / `_IsTimeForDecode` / `_SetSpeed` / `__AV_PLAYER`) and
  the video driver factory `SSX_VD_create`, so neither the Sony codec nor SNDSTRM is created. `cMoviePlayer` and the
  player's remaining bodies are the game's; `IsAudioFinished` says 1 with no audio object, so each movie finishes on
  its first update. A real decoder can sit behind this player (On Tour's twin is PspAvPlayer) or behind a host codec
  under the game's player.*
- *Round M1 (MOVIES.md): the real module. The game's AV player, SNDSTRM audio and pacing run again; the host replaces
  `RCMP_createSonyCodec` (an RCMP::CODEC over libmpeg2 0.5.1, GPL-2+, fetched by fetch_deps.sh) and `SSX_VD_create`
  (one texture, one quad). `movies = 0` in settings.ini (SSX3_MOVIES=0) keeps the null movie.*

### `plat/gfx`
- **Replaces** every factory in INVENTORY §8: `cGraphicsMan_construct`, `cBezierMan_`, `cLightMan_`, `cChunkResolve_`, `cLensFxMan_`, `cVisualEffectsMan_` and `cAIVisualEffectsMan_construct`, plus the `CreateGridMesh` virtual.
- **Stub (`cNullGraphicsMan`):**
  - Implements about 120 virtual slots as no-ops with sane returns: `IsRenderReady` true, screen 640×448, texture ids allocated, `GetTexel` returns white.
  - `cNullChunkResolve` still performs the pointer fixups that gameplay or collision reads, but skips mesh packets.
  - The 82 `ps2GraphicsMan->` direct calls (mostly `getCurrentFrameCount`, `GetView`) go through a host accessor.
- **Real (`cD3D11GraphicsMan`), in this order:**
  1. 2D (fonts, HUD quads, screen tint).
  2. Textures: SHAPE / GS swizzle and PSMT4/8 + CLUT → RGBA, converted at load.
  3. Models: parse the VIF unpack streams in the streamed packets (`cPS2ChunkResolve_fixupModelMeshes` shows where) into vertex / index buffers.
  4. Shaders re-implementing the six VU1 programs, after a VU microcode disassembly.
  5. Bezier terrain (`cBezierCache`).
  6. Particles and trails.
  7. Render-target FX: lens, glow, `sampleZBuffer`.
  8. A CPU texel copy for `GetTexel`.

### `plat/net`
- **Replaces** DRTYSCKF.IRX's side of `NetLib_callService` with host sockets. The services are the 19 fourCC pairs:
  - `netw`: the config list returns one "host network" entry.
  - `name`: `getaddrinfo`.
  - `sess`: TCP.
  - `gmlk`: UDP game link.
  - `ping`.
- **Also replaces** `voipRpc_*` (stub: no headset) and DNAS (stub: OK).
- **Keeps** all EE-side DirtySock (`NetConn*`, `NetSession_*`, `NetGameLink*`, `LobbyApi_`, `BuddyApi_`) and `LobbyMan` / `cGameComm`. The lobby protocol is unchanged, so a revival server stays reachable (see `docs/subsystems/online-network.md`).

### `plat/misc`
- `cConsoleConfig_construct` → `cPCConsoleConfig` (language, date format, time zone from the OS; replaces `sceScf*`); `scePrintf` / deci2 → the host log.

## Stub order: a 32-bit clang host build that boots to the main loop with no rendering

0. **It compiles.**
   - Use `clang -m32 -DSKIP_ASM -DHOST` (`INCLUDE_ASM` empty) with `plat/core` headers.
   - Triage the errors by INVENTORY §2 / §6 kind: types, `va_start`, `<?`, `__builtin_type_info`, then the inline-asm fallbacks.
   - Fix the 1,035 abi-binding mismatches only where a float or return-type mismatch matters on x86. The rest link as is: x86 cdecl tolerates extra args.
1. **It links.**
   - Drop the Sony SDK and runtime units: `seg_2FE810`, `seg_325220`, `seg_3249A0`, `seg_312310`, `seg_313F58`, `seg_3113A0_eh`, `seg_313800_exception`, `seg_315B68_tinfo`, `seg_316FB8`, `crt0`, and `seg/ctor_1218` (crt EH-frame teardown; HOST_LINK.md).
   - Add the `gen_hostdata` output (dropping the 2.95 typeinfo, `crt_ehFrameTable`, `.lit4` and jump tables).
   - Weak "abort with name" stubs **only** for the SDK / hardware callees and Plat* (HOST_LINK.md categories c and f). Never for the binding mismatches (category g, 433 names): that code exists on the host under another name, and a stub would turn it into an abort.
   - The 81 no-C functions: their harness drafts (play-tested in the all-C PS2 build), not stubs; 52 are referenced, and the 48 in game code all have drafts. (Updated 2026-12-01 from the link probe; this replaces the stub plan.)
2. **`main` → `systemInit`:** `plat/iop` (modules OK), `plat/mem` arena → `cMemMan_initialize`, `plat/fs` (FILESYS_init and `cd:` → ISO), pad / memcard init stubs.
3. **`cAppMan_run`:** `plat/thread` (execman threads and semaphores, virtual INTC 3 at 60 Hz) and the TIMER / tick.
4. **`cSSXApp_init`:**
   - null gfx and its sibling factories
   - null audio (`SNDPLATFORM_init` succeeds)
   - input-map file load (real file I/O)
   - "no memory card"
   - console config and locale
   - net offline (`netw/stat` = disconnected)
   - movies report "finished"
5. **Done when:**
   - `cAppMan_mainLoop` runs thousands of ticks.
   - The FE module loads its files from the ISO.
   - The FE state machine reaches its title / press-start state (log only).
6. **Then:** input → save → audio sink → gfx (2D first) → movies → net.

## Risks and open questions

1. **Vtable ABI and vptr placement** (highest risk).
   - The game is g++ 2.95 C++:
     - vptr after the first polymorphic class's own data (379 non-zero notes)
     - 8-byte `{delta, index, fn}` slots
     - 690 vtables in asm data
     - about 1,000 hand-made dispatches (`vthis` / `sVEntry` / `VPTR_OF`) in 101 files
     - real virtual calls in the `#pragma interface` classes (291 headers)
   - Clang (Itanium or MSVC ABI) puts the vptr at 0 and lays slots out differently. Mixing the two crashes.
   - **Options:**
     - (a) Finish the readability phase's "true C++" so every call is a real virtual, then drop the asm vtables and the hand dispatch.
     - (b) Make every polymorphic class a POD with an explicit `vptr` member at the retail offset and dispatch through generated g++-layout tables. This is mechanical but heavy, and C++ virtual syntax must not be used.
   - **Decide before step 0's error triage.**
2. **Renderer.** No C exists for the VU microcode (8 chains, 59 KB). Streamed models carry VU1-program-specific VIF packets. Textures are GS-swizzled and paletted. The work is microcode disassembly plus asset converters. EA itself forked the asset records per platform (`*_PSP`), which confirms there is no format-neutral path.
3. **EE threading semantics.** The code assumes strict priority and no preemption between the main, timer, loader, CD, sound, net and DMA-kick threads, plus interrupt handlers. Real host threads would expose races. Hence the baton or fiber scheduler. Open question: fibers (simple, single-core) or OS threads with a baton (debuggable)?
4. **Floating-point determinism.**
   - The EE FPU and VU0 are not IEEE: they round toward zero, flush denormals and have no Inf / NaN.
   - VU0 microprograms decide gameplay: `cAIFwdDiffCache_TesselatePatch`, `gIsPointInsideTri`.
   - Effects: PS2 replays and ghosts will diverge; PC↔PS2 lockstep online (the `SEED` / `DESYNC` lockstep, `online-network.md`) is impossible; PC↔PC lockstep needs one binary, SSE only, `-ffp-contract=off`.
   - Open question: emulate EE rounding in the vector helpers, or accept divergence?
5. **Data and code that exist only as asm.**
   - 476 KB of data labels and a 626 KB `.bss` resolved by absolute address.
   - 81 functions (186 KB) with no C, including the FE static initialiser (40 KB) and the 1P HUD (26 KB).
   - The generated host data must be rebuilt from the user's disc on every build (rule 1).
6. **Audio.** SPU2 hardware voices and reverb run on the IOP, inside EA's SNDDRV.IRX, which is not in the ELF. Its behaviour must be inferred from the EE side (command buffer, 576-byte reply) or from PCSX2 traces.
7. **Smaller items:**
   - **No `__int128` on i386 clang** (203 + 55 uses).
   - **Struct alignment.** On Linux i386, `double` / `int64` are 4-aligned; build with `-malign-double`. MSVC-ABI x86 already 8-aligns them.
   - **Target triple.** `i686-pc-windows-msvc` (the D3D target) vs `i686-w64-mingw32` vs Linux-i386-in-WSL first. Proposal: Linux i386 for the boot milestone (the existing toolchain), Windows before gfx.
     - **Calling convention (link probe, 2026-12-01):** 142 bindings pair a free function with a member function (an
       `extern "C" f(cX* self, ...)` declaration bound to a member's symbol, or the reverse). Linux i386 passes
       `this` on the stack like any argument, so these work there; Windows x86 (MSVC and MinGW alike) passes it in
       ecx for members (`__thiscall`). Before the Windows move, every such pair becomes a real member call (the
       readability phase's criterion 3 asks for that anyway) or the member is declared cdecl.
   - **The 1,035 label-bound signature mismatches** should be unified into shared headers. That is also readability work.
