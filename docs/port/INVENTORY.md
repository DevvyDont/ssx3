<!-- Published copy of the working note port/INVENTORY.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Port inventory: what a host (PC) build must replace

*Read-only survey, 2026-11-30, fork `ssx3` @ 3a157876. Phase 3 groundwork (CLAUDE.md (private notes) M8). Nothing was built.*

**Tags.** **[F]** = fact: counted by script or read in the C/asm. **[G]** = guess or inference.
Paths are relative to `ssx3/src` unless they start with `include/` or `asm/`.

**Unit names lie.** Splat units are address ranges named after one early function. For example,
`render/particle.cpp` holds most of `cPS2GraphicsMan`, `object/railmodifier.cpp` holds `cPS2DeferManager` and
`vramHeap_*`, `worldpainter/quadtree.cpp` holds `cPS2MemCard`, and `bx/memblockman.cpp` holds `cPS2ExecutionMan`.
This file therefore groups by class or function prefix and gives the unit only as a location.

**Method.** The scripts were throwaway and ran from the scratchpad. Their per-site output is in this folder:

| File | Rows | Contents |
|---|---|---|
| `sdk_calls.tsv` | 2,747 | Every call site of a Sony SDK, EE kernel or EA platform-layer function. Column 6 marks `boundary` (a caller outside the Sony library units) or `sdk-internal`. |
| `port_markers.tsv (private notes)` | 5,287 | Every `PORT:` comment, classified. |
| `inline_asm.tsv (private notes)` | 2,039 | Every inline-asm statement that contains instructions, classified by its mnemonics. |
| `no_c_functions.tsv` | 81 | Every built function that has no C body. |

Scope: the 250 units in `config/ssx3_us.yaml`. Stale files that the yaml does not list (for example
`fe/fepopup3.cpp`, `dirtysock/tags2.cpp`) were excluded.

## 0. Headline numbers

- **Code [F].**
  - The built units hold 15,015 `INCLUDE_ASM` functions (3,307,324 bytes of retail code).
  - 14,934 have C. **81 have none (185,920 bytes)**; see section 9.
  - The brief's 15,025 / 15,107 comes from the project's own report. The small difference is in what each count includes.
- **Linked Sony SDK and runtime [F].** About 197 KB, all of which a host build drops:
  - `seg/seg_2FE810` (76 KB, 364 functions): libgraph, libdma, libdev, libipu, libmpeg, libcdvd, libmc, libpad, libscf, usbkb, sif.
  - `seg/seg_325220` (40 KB): libkernl, the newlib syscalls and deci2.
  - `seg/seg_3249A0` (136 syscall stubs, 2 KB).
  - newlib (`seg/seg_316FB8`, 56 KB), libgcc / fp-bit (12 KB) and libstdc++ EH / tinfo (11 KB).
- **SDK boundary [F].**
  - The game and EA middleware make **341 calls into the Sony SDK or EE kernel, from 110 functions, to 146 distinct callees**.
  - `sdk_calls.tsv` also holds 633 SDK-internal calls and 1,773 calls into EA's own platform layer (`THREAD_`, `FILESYS_`, `SND*`, `MEM_` …).
  - Almost all the hardware poking is direct register / DMA access in two places: the render backend and the sound driver (section 3).
- **`PORT:` markers [F]:** 5,287 (section 2).
- **Inline asm [F].**
  - 19,021 `__asm__` occurrences.
  - 16,193 of them are **asm labels** (binding a declaration to a retail symbol name).
  - 789 are top-level assembler directives: 695 are `_vt$… = X_vtbl` vtable equates, 31 are `.globl`.
  - **2,039 are real instruction statements, in 718 functions.**
  - The brief's figure of about 515 counted something narrower.

## 1. Sony SDK and IOP use

### 1.1 Boundary calls by library [F] (callers outside the SDK units; per site in `sdk_calls.tsv`)

| Library | Sites | Callees | Who calls (class / prefix) | Example |
|---|---|---|---|---|
| EE kernel | 160 | 34 | `cPS2ExecutionMan` 45, `NetLib_` 28, `cPS2GraphicsMan` 23, `THREAD_` 16, `tIntcHandlerTable` 10, `MUTEX_` 8, `CDVD_` 6, `SNDI_` 5 | `bx/memblockman.cpp:1008` CreateThread |
| libcdvd | 47 | 14 | `CDVD_` 34 (EA RealCore), `bxIop_` 6, `shutdownAndLoadExec` 3, `cd_recoverReadError` 2, `cPS2ConsoleConfig`, `systemInit` | `ealib/seg_2DCAE8.c:7047` sceCdRead |
| libmc | 42 | 14 | `cPS2MemCard` 41, `systemInit` | `worldpainter/quadtree.cpp:2156` sceMcOpen |
| sif (sifcmd / sifrpc / iopheap / loadfile) | 42 | 20 | `NetLib_` 12, `SNDPLATFORM_` 10, `SNDDRV_` 8, `bxIop_` 8, `kbReader_` 2, `voipRpc_bind` | `seg/seg_2F41F8.c:2971` sceSifBindRpc |
| libpad | 15 | 12 | `cPS2PadDevice` 14, `systemInit` | `input/inputparse.cpp:3165` scePadRead |
| libusbkb | 12 | 11 | `kbReader_` 10, `usbkeyboard_` 2 | `seg/seg_2F41F8.c:2393` |
| fileio (`sceOpen` …) | 8 | 6 | `FILEDEV_` 6 (`host:` device), `bxIop_` 2 | `ealib/seg_2DCAE8.c` |
| libscf (console settings) | 7 | 6 | `cPS2ConsoleConfig` 5, `LobbyUtil_` 2 | `util/statemachine.cpp:339` sceScfGetLanguage |
| libmpeg | 6 | 6 | `PS2_SONY_CODEC_INTERNAL_*` (the movie decoder) | `ealib/seg_2AEDC0.cpp:2440` |
| libgraph | 2 | 2 | `cPS2GraphicsMan_applyDisplayMode` (sceGsResetGraph), `SNDPLATFORM_` (sceGsGetGParam: PAL/NTSC) | `render/particle.cpp:5915` |

- `cPS2GraphicsMan_Init` has no C. Its asm calls `sceGsResetPath`, `CreateSema` ×2 and `vu0_uploadProgramChainA/B`.
- **libdma, libvu0, libdev and libipu have no boundary callers [F].** The renderer programs the DMAC, VIF, GIF and GS registers itself (section 3).

### 1.2 IRX modules [F] (`bx/ps2main.cpp:63-68`, `main/ssxapp.cpp:1263-1292`)

| When | Modules | Purpose |
|---|---|---|
| Boot (`systemInit`) | SIO2MAN, PADMAN | pads |
| | LIBSD, **SNDDRV** | EA sound driver on the IOP |
| | MCMAN, MCSERV | memory card |
| Online (`initOnline`) | USBD (`hub=…`), USBKB (`keybd=2`) | USB keyboard |
| | DEV9, INET (`mem=96KB`), NETCNF (`icon=…`), INETCTL (`-no_auto`) | Sony network stack |
| | SMAP, or the dial-up path: PPP, SPDUART, PPPOE | network adapter / modem |
| | MSIFRPC, LIBNET, **DRTYSCKF** | EA DirtySock on the IOP |
| | LGAUD (`rpc=0`), **VOIPF** | headset / voice chat |
| DNAS | `bxIop_rebootWithDnasImage` reboots the IOP with `DNAS271.IMG` | online authentication |

- Also `cdrom0:\NETGUI\NTGUI.ELF` (Sony's network-setup ELF, started through `LoadExecPS2` by `shutdownAndLoadExec`, `bx/ps2main.cpp:165`).
- **The EA IRX files (SNDDRV, DRTYSCKF, VOIPF, LGAUD) are separate IOP binaries on the disc, not part of the ELF [F].** Nothing in this decomp describes their behaviour beyond the EE-side protocol.

### 1.3 EE↔IOP interfaces [F names; G for "protocol" details]

- **Sound** (SNDDRV.IRX):
  - `SNDPLATFORM_init` (`ealib/seg_2B4578.c:12107-12165`) loads the modules, `sceSifInitIopHeap` / `AllocIopHeap`, binds an RPC and installs a SIF command handler.
  - `SNDDRV_callIopRpc` (11133) makes the RPC calls.
  - `SNDDRV_copyToIop` (13479, SIF DMA) uploads sample banks to IOP / SPU2 RAM.
  - `SNDDRV_thread` sends one mixed PCM buffer per tick plus a command buffer, and reads back a 576-byte IOP reply.
- **Network** (DRTYSCKF.IRX):
  - `NetLib_*` (`seg/seg_2F41F8.c:1189-1699`) is a **SIF command queue**: `sceSifSetDma` + `sceSifSendCmd`, plus an `AddIntcHandler2` counter interrupt and a `SetAlarm` poll.
  - It is not sifrpc. Services are addressed by fourCC pairs:
    - `netw/{crea,list,star,stat,shut,dest}`
    - `name/{look,addr,done,free}` (DNS)
    - `sess/{crea,conn,send,recv,stat,disc,dest}` (stream sessions)
    - `gmlk/{send,recv,stat,ctrl,dest}` (game link)
    - `ping/resp`
  - In all, 19 (group, call) pairs.
  - Everything above them is EE C: `NetConn*`, `NetSession_*`, `NetGameLink*` / `NetGameUtil*`, `LobbyApi_` (38 functions), `BuddyApi_` (29), `LobbyMan` (122), `cCommSystem` / `cGameComm` / `cDSockChannel`.
- **Voice:** `voipRpc_*` (11 functions) is an sifrpc client of VOIPF.IRX.
- **Files:** the CD goes through libcdvd's built-in RPC. EA RealCore's `CDVD_*` (15 functions) builds its own file table (`CDVD_buildFileTable`, `CDVD_hashname`) and reads sectors on `CDVD_readerThread`. `FILEDEV_*` (9) chooses between the `cd:` and `host:` devices.
- **Memory card:** libmc RPC, only from `cPS2MemCard` (112 functions, 12 KB).
  - The DirtySock save-login code (`slogin_` 53 functions, `mcReq_` 53, `saveRec_` 37, `xorIface_`, `crcIface_`) stores encrypted online-account records on the card.
  - [G] It reaches the card through `mcHook_` hooks and `cPS2MemCard` rather than calling `sceMc*` itself (the scan found no `sceMc` calls in it).
- **Pad / keyboard:** libpad from `cPS2PadDevice` (4 functions, 2.4 KB); libusbkb from `kbReader_` (24 functions).

## 2. `PORT:` markers and inline asm

### 2.1 `PORT:` markers by kind [F] (`port_markers.tsv (private notes)`)

**How the 1,526 generic "PS2-only inline asm" markers were placed:** each was assigned to the kind of the inline asm
actually found in the same function, using `inline_asm.tsv (private notes)`. A function whose only asm is symbol labels went to
`asm-label-binding`.

| Kind | Count | What it is | Top files |
|---|---|---|---|
| vu0-cop2 | 1,709 | VU0 macro-mode vector/matrix math (`lqc2`/`vmul`/`vopmula`/`vsqrt`, `ctc2`/`cfc2`) and 8 VU0 **microprogram** calls (`vcallmsr`) | camera/camera 175, ealib/seg_2B4578 109, seg/seg_1218 108, ai/control/handplantcontrol 102, intersect/riderspheretree 82, ai/rider 80 |
| asm-label-binding | 1,389 | The function needs `__asm__("sym")` declarations to reach retail names (data `D_…`, mangled or duplicate names); no instructions | ealib/seg_2B4578 288, ealib/seg_2DCAE8 211, seg/seg_2F41F8 98, ealib/seg_2D7498 59 |
| abi-binding | 1,035 | Signature mismatches bound by label: "really takes (be, kind)", operator new(size, tag, flags, align), extra float args, wrong return types | fe/feasyncfile 74, sound/soundsys 50, ai/control/handplantcontrol 49, fe/fepopupmisc 30, dirtysock/tagsunk 30 |
| fpu-helper | 241 | `sqrt.s`, `abs.s`, `cvt.w.s` truncation, `rsqrt`, `min.s`/`max.s`, `madd.s` | seg/seg_1218 32, ai/ai 31, ai/control/handplantcontrol 16, camera/camera 13 |
| other | 208 | Mixed: type puns, 64-bit units, VLA, null-before-check notes, plus 150 generic markers whose asm the scan could not tie to a function | — |
| long64 | 174 | 64-bit `long` (`ld`/`sd` bitfields, `ulong` masks, `ds_tmtosecs`) | render/particle 27, fe/fepopupmisc 10, object/railmodifier 10 |
| ptr-int | 124 | Pointers held in `int` (callbacks passed as int, `0x30000000` uncached pointers in int, link fields) | dirtysock/tagsunk 23, world/worldview 13, render/particle 12, animation/animmodel 7 |
| gxx-ext | 105 | g++ `<?` / `>?` min/max operators, builtin block moves | visualfx/boardwakefx 13, ai/ai 10, camera/camera 8 |
| mmi-128 | 99 | 128-bit `lq`/`sq` copies, `pextlw`/`pcpyld`, `plzcw`, MMI string scans | seg/seg_1FBE38 43, seg/seg_2FE810 21, render/lightman 7 |
| memory-alloc | 83 | The tagged `operator new` / `cMemMan_alloc(size, tag, flags, align)` binding | dirtysock/tagsunk 25, bx/bxstringctor 18 |
| syscall-kernel | 58 | `sync`, `ei`/`di`, `mfc0` (cycle count), `cache`, raw `syscall` | ealib/seg_2DCAE8 15, seg/seg_325220 9, ealib/seg_2B4578 7, render/particle 5 |
| asm-routine | 24 | Hand-written routines (see 2.3) | seg/seg_316FB8 11, ealib/seg_2B4578 7 |
| hw-register / spr-uncached / dma-gs-packet | 14 / 6 / 5 | Explicit register, scratchpad and packet notes | render/particle, render/lightman |
| data-in-asm / varargs / other-asm / symbol-alias | 5 / 1 / 5 / 2 | — | — |

**Top files by marker count:** ealib/seg_2B4578 448, ealib/seg_2DCAE8 261, camera/camera 205, seg/seg_1218 179,
ai/control/handplantcontrol 175, render/particle 153, seg/seg_1FBE38 125, sound/soundsys 121, fe/feasyncfile 119.

### 2.2 Instruction-bearing inline asm (2,039 statements in 718 functions) [F] (`inline_asm.tsv (private notes)`)

| Kind | Statements | Notes |
|---|---|---|
| vu0-cop2 | 1,748 (556 functions) | Highly idiomatic: **40 four-mnemonic patterns cover 1,720 of 1,748**. A header of roughly 40 C helpers (add, sub, scale, dot, cross, length, normalise, 4×4 multiply, matrix copy, quaternion product) replaces nearly all of it. |
| fpu | 203 (177 functions) | |
| cache-sync-cop0 | 35 | Mostly SDK, sound and render interrupt handlers |
| mmi-128-64 | 30 | Mostly libmpeg motion compensation |
| syscall / other | 5 + 15 | |

- **The 8 VU0 microprogram calls (`vcallmsr $vi27`) are gameplay, not only rendering [F]:**
  - `cAIFwdDiffCache_TesselatePatch` (`intersect/aifwddiff.cpp:212`, via `vu0_runProgramWithMatrices`)
  - `gIsPointInsideTri` (`intersect/riderspheretree.cpp:1249`)
  - `cObjectInterface_isSphereOccluded` (`util/objectinterface.cpp:170`)
  - `cRider_renderClip`, `cPS2GraphicsMan_ClipBoundBox`, `FrustumCallback_operatorCall` (×8 in `main/ssxapp.cpp`)
- **[G]** The patch tessellation feeds AI and collision. Its C replacement must reproduce the microprogram's math.

### 2.3 Hand-written asm routines (`notes/asm_origin.tsv (private notes)`) [F]

These 47 routines, plus the VU textbin, now build as `// PORT:` asm blocks.

| Group | Count | Host replacement |
|---|---|---|
| libmpeg motion compensation (MMI) | 18 | Dropped with libmpeg |
| newlib MMI string routines (`memcmp`, `memset`, `strlen`, `strcpy` …) | 11 | Host libc |
| `MEM_copy` / `MEM_copy_2` / `Util_MemCpy` / `FILE_loadpackz` (cache loop) | 4 | `memcpy` |
| EA sound decoders (`decodexac`, `decodexac_decodeBlocks`, `lpcSynthesisFilter`, `MIXI_convert16ToFloatUnaligned`) | 4 | Must be **rewritten in C**: they are behaviour, not glue |
| `SHAPE_name` / `SHAPE_count` / `SHAPE_pointer` | 3 | Must be rewritten in C |
| crt0 | 4 | Dropped |
| Cache flush and the exception vector (`libkernl_tlbExceptionEntry`) | 3 | Dropped |

## 3. GS / GIF / VIF / DMA packet building [F unless tagged]

- **Packet building is confined to the PS2 render backend.**
  - Every function with packet idioms (`mVifCursor`, `gifCursor`, `sGifPacket`/`sGifQuad`, `UNPACK*`, `DMA_CALL`, `vif_`/`dma_`/`gsPacket_`) belongs to it: 131 functions, 76 KB.
  - The only exceptions are false positives in AI (`kGS_` names).
  - The backend classes total **about 168 KB in 476 functions** (table below).

| Class / prefix | Bytes | Functions | Role |
|---|---|---|---|
| `cPS2GraphicsMan` | 83,756 | 176 | The renderer. 0x75E0 object; the base `cGraphicsMan` has 0x10D8 of data, then the vptr. Draw calls, display modes, VIF/GIF double buffers, the DMA kick thread (`dma_runKickThread`), vblank and VIF1-end handlers. Units: render/particle, render/ps2graphicsman, render/font, render/graphicsman. |
| `cPS2DeferManager` | 13,620 | 13 | Deferred draw list: buckets by (state, texture, view), radix sort, DMA chain build (`cPS2DeferManager_buildDmaChains`), VU1 program setup. Unit: object/railmodifier. |
| `cPS2BezierMan` | 11,044 | 31 | Terrain Bezier patches through three VIF caches |
| `cTextureMan` + `cTextureElement` + `tex_` + `vramHeap_` | 20,612 | 60 | GS VRAM block heaps and texture upload (`gs_uploadImage`) |
| `cRenderStateMan` | 8,472 | 73 | Lens / render-state FX (visualfx/lensfx) |
| `cPS2ChunkResolve` | 6,300 | 12 | **In-place fixup of streamed model DMA packets** (`cPS2ChunkResolve_fixupModelMeshes`) |
| `cPS2GridMesh` | 3,956 | 13 | Prebuilt VIF/GIF strips for flags and bridges |
| `dma_`, `gsPacket_`, `vif_`, `vifPacket_`, `gs_` | 6,412 | 35 | Low-level packet helpers |
| `cPS2FogParticleMan`, `cPS2LensFxMan`, `cPS2LightMan`, `cPS2VisualEffectsMan`, `cPS2AIVisualEffectsMan` | 7,208 | — | Platform subclasses (On Tour has a PSP twin for each) |
| `cPS2ScratchPad`, `scratchpad_`, `vu0_`, `intc_`, `dmac_`, `tIntcHandlerTable` | 3,984 | — | SPR blocks, VU0 upload, interrupt table |

- **Direct register access:** writes to `0x1000xxxx` (DMAC / VIF / GIF / timers) and `0x1200xxxx` (GS privileged) appear in 102 non-SDK functions.
  - render/particle has 138 + 17 sites, ealib/seg_2B4578 60 (sound DMA and SPR), object/railmodifier 23, render/lightman 17.
  - Example: `render/particle.cpp:629-631` (GIF CHCR busy-wait, then `GIF_MODE = 4`).
- **Scratchpad (`0x70000000`):** 47 non-SDK functions.
  - Render: `cPS2ScratchPad` splits the 16 KB SPR into DMA blocks (`render/lightman.cpp:1045`).
  - Sound: `DTSENC_dmaToScratchpad`, `SNDDRV_saveScratchpad`, `MIX_`.
- **Uncached-accelerated pointers (`0x30000000`):** 84 sites, render only (particle 58, bezierman 18).
- **`0x20000000` (517 sites) is mostly the `cMemMan_alloc` flag, not an uncached mirror [F].** Example: `dirtysock/tagsunk.cpp:41`.
- **Game code reaches the backend through `cGraphicsMan`'s about 120 virtual slots** (`include/render/graphicsman.h`; `cPS2GraphicsMan_vtbl` has 124).
  - Exceptions: 106 direct calls to PS2 classes from non-backend code.
  - 82 are `ps2GraphicsMan->…` (mostly `getCurrentFrameCount` and `GetView`, from `cAI`, `cRider`, `c2DRender`, `cScreenTint`, `cFont`, `cSplashManager`).
  - 17 are `cPS2MemCard` calls from the `sharedlogin` code.

## 4. VU microcode [F]

- **Location.** `.vutext` (ELF 0x42E590, 0xE7E0 = 59,360 bytes) is one splat textbin, `asm/data/vutext.s`, with the symbol `vu1_deferProgramChain1`.
- **Contents.** It is **eight DMA chains**, located by the symbols in `config/symbol_addrs.txt`. The retail ELF's section table still lists **seven `.DVP.overlay..*` groups** (the DVP assembler's overlay records). Their sizes match the first seven chains to within 64–144 bytes each, the DMA tag overhead.

  | Chain | Address | Size | Overlay group | Upload / kick |
  |---|---|---|---|---|
  | `vu1_deferProgramChain1` | 0x42E590 | 9,456 | 0x24A0 | `DMA_CALL` from `cPS2DeferManager::writeVu1ProgramSetup` (`object/railmodifier.cpp:9119`) |
  | `vu1_deferProgramChain2` | 0x430A80 | 16,144 | 0x3EA8 (fills VU1's 16 KB) | same (:9146) |
  | `vu1_deferProgramChain6` | 0x434990 | 4,672 | 0x1200 | same (:9360, :9433) |
  | `vu1_deferProgramChain3` | 0x435BD0 | 15,984 | 0x3E08 | same (:9219) |
  | `vu1_deferProgramChain4` | 0x439A40 | 6,576 | 0x1920 | same (:9258) |
  | `vu1_deferProgramChain5` | 0x43B3F0 | 2,320 | 0x898 | same (:9308) |
  | `vu0_programChainA` | 0x43BD00 | 4,000 | 0xF40 (fits VU0's 4 KB) | `vu0_uploadProgramChainA` (`render/lightman.cpp:2191`, VIF0 DMA on `0x10008000`), called only from `cPS2GraphicsMan_Init` (no C) |
  | `vu0_programChainB` | 0x43CCA0 | 208 | — | `vu0_uploadProgramChainB` (`render/lightman.cpp:2220`) |

- **Constants.** `vu1_deferProgram1Constants` and `vu1_deferProgram3Constants` are uploaded in the same setup (`:9121`, `:9234`).
- **[G] Which chain does what.** The program type is draw-state word 0, bits 6–9: model, skinned model, patch, particle, glow, and so on. Not yet mapped. VU0 chain A holds 7 programs: patch tessellation (0x000; a direct power-basis evaluation on a 10×10 grid, not forward differencing), box clip, point in triangle, and four frustum / occluder sphere and box tests (docs/port/VU0_MICRO.md, 2026-12-01).
- **The three VU-heavy functions with no C [F]:**

  | Function | Size | Instructions | VU0 | MMI | Calls / reads | Location |
  |---|---|---|---|---|---|---|
  | `cPS2GraphicsMan_RenderModel` | 8,520 B | 2,131 | 568 | 85 | `cPS2GraphicsMan_computeMatrices` ×7, `vif_appendObjectConstants`, `tDeferBucket_appendPacket`, `sDrawState_makeSortKey`, `getRealTimeLights`, `cPS2DeferManager_Find1` | `render/particle.cpp:7610` |
  | `cPS2GraphicsMan_GetTexel` | 1,704 B | 427 | 28 | 24 | reads swizzled GS-format texels on the CPU | `render/particle.cpp:11937` |
  | `cPS2GraphicsMan_RenderIndexedTriList` | 1,676 B | 421 | 94 | 46 | — | `render/particle.cpp:4868` |

  [G] GetTexel serves gameplay queries such as snow or terrain colour. A port needs a CPU-side copy of the texels.
- **What the PC renderer must reproduce [G].** The vertex formats each VU1 program unpacks (they are baked into the streamed model packets), plus its skinning, lighting (`tLightMats`, irradiance), fog, clipping and environment / specular passes. That needs a VU microcode disassembly first (a DVP / VCL disassembler); no C exists for it.

## 5. Data that exists only as splat asm [F]

**Method.** A full scan of every `dlabel` in `asm/data/{data,rodata,lit4,sdata}.s`, not a sample. Each symbol was
classified by its first referrer: a token in `src/` or `include/` (asm-label strings included), else the asm of the
81 functions with no C, else a `.word` in other data, else none. "Unreferenced" only means "never named": C also
reaches data as base + offset.

| Kind | Symbols | Bytes | Named by C | Host build needs |
|---|---|---|---|---|
| strings | 6,666 | 127,685 | 4,711 / 88 KB | String data definitions (C names `extern char str_X[]`) |
| other data (tables, structs, defaults) | 1,803 | 178,694 | 1,563 / 154 KB | Typed definitions, or a mechanical .s→C or host-assembler conversion with relocations |
| vtables | 690 | 100,460 | 690 (all, via `_vt$` equates) | See risk R1: g++ 2.95 layout (8-byte `{short delta, short index, fn*}` slots) |
| pointer tables | 207 | 9,264 | 161 | Relocations to host symbols |
| jump tables | 381 | 30,292 | 0 | None: the compiler regenerates them |
| `.lit4` float literals | 5,984 | 23,936 | 1 | None: the compiler regenerates them |
| float data / typeinfo | 334 + 22 | 6,108 | 279 + 22 | Definitions |
| **Total** | **16,087** | **476,439** | **7,427 / 357 KB** | — |

- **`.bss` and `.sbss` have no data file at all.**
  - `.bss` is 0x98EDC = 626 KB.
  - **2,674 bss symbols are resolved by absolute address** (`config/undefined_syms{,_auto}.txt`).
  - 2,368 of them are named in C (2,124 are `D_…`). The largest is `vertlist` (96 KB).
  - A host build must reserve them: one blob with labels at the retail offsets, or real typed definitions.
- **Static initialisers.** `__CTOR_LIST__` (39 entries) is asm data that lists the `__sti__*` functions. 13 static-init functions total 68 KB; 3 of them have no C (section 9). A host build must call this list itself.
- **Only 1,270 symbols (21 KB) are referenced solely by the 81 no-C functions.** Most are `.lit4` floats and their strings, so finishing those functions removes this category.

## 6. 32-bit and EE assumptions [F counts; G impact]

| Item | Count | Host impact |
|---|---|---|
| `long` / `unsigned long` / `ulong` (64-bit on EE) | 2,058 tokens; `include/common.h:8` `typedef unsigned long ulong` | Map to `int64_t` / `uint64_t`. On i386 and Win64 `long` is 32-bit. |
| `long long` (**128-bit** on EE) | 55 (`t4vect_Zero`, `cSSXStatsMan_player*` 16-byte vectors) | Must become a 16-byte struct |
| `mode(TI)` / `cQuad128` / `u_long128` | 203 | **clang has no `__int128` on 32-bit x86.** Needs a 16-byte aligned struct and `memcpy`. |
| `CHECK_OFFSET` / `CHECK_SIZE` (`include/layout.h`) | 9,740 / 1,568 | They encode the 32-bit layout, so they stay valid on a 32-bit host, **except polymorphic classes**: g++ 2.95 puts the vptr after the first polymorphic class's own data (non-zero in 379 of 405 header notes, e.g. `cGraphicsMan` +0x10D8), while clang puts it at 0 (R1). They also fail where i386 SysV 4-aligns `double` / `int64` (MSVC-ABI x86 8-aligns them). |
| Pointers stored as `int` | `ptr-int` 124 markers; 182 `(int)`-casts of pointer-like values; 357 `*(T**)` slot loads; 217 raw `(char*)p + 0x…` derefs (62 files) | Fine on a 32-bit host; a 64-bit host needs every one fixed |
| In-place relocation of loaded data (32-bit offsets → pointers) | world sections (`worldview` fixups), `cPS2ChunkResolve`, `SHAPE_`, `BIG_`, sound banks (`SNDBANKI_resolvePatchSamples`) | 32-bit host only, unless every asset loader is rewritten |
| Alignment | 212 `aligned(16/64/128)`; 16-byte vector types; DMA buffers | Clang honours them. MSVC-ABI x86 stacks are 4-aligned, so they need realignment (clang does it, at a cost). |
| Endianness | Little-endian on both | None [F] |
| g++ 2.95 dialect | `__builtin_args_info` 54, `__builtin_next_arg` 27 (hand-rolled EABI `va_start`); `__builtin_type_info` 30 + `_vtbl` 19; `<?`/`>?` about 105 marked; `#pragma interface` 291 headers; `_$_` destructor and `$` names in asm labels | Clang rejects `__builtin_args_info`, `__builtin_type_info` and `<?`/`>?`, and ignores `#pragma interface`. Needs host macros (`va_start`, `min`/`max`) and a typeinfo shim. |
| Signature mismatches bound by asm label | 1,035 abi-binding markers | Harmless on MIPS EABI (register args). On x86, a mismatched float/int argument or return breaks silently. Headers must be unified. |

## 7. Concurrency and timing [F]

**EE threads seen:**
- the main thread (`cAppMan_mainLoop`)
- the `cPS2ExecutionMan` **timer thread** (priority main − 1) and **loader thread** (main + 1), created in `cPS2ExecutionMan_init` (`bx/memblockman.cpp:990-1028`)
- `CDVD_readerThread` (RealCore)
- `SNDDRV_thread` (mix, encode and send each tick)
- `NetLib_queueThread`
- `dma_runKickThread` (graphics)
- `bxIop_powerOffThread`
- `gameLink_createThread`, and `THREAD_createparam` from `worldpainter/quadtree.cpp:940` (priority 99)

**Interrupts and alarms:**
- `cPS2ExecutionMan` installs `intc_callWithFpuSaved` on **INTC 3** ([G] VBLANK end, by the EE numbering). It runs `cPS2ExecutionMan_signalTimer`, which does `iSignalSema` on the timer thread, which runs `cAppMan_timerFunction`, the tick.
- Graphics: `intc_handleVblankStart`, `dmac_handleVif1End`, `intc_handleVif1`, `intc_handleVu1`, all through `tIntcHandlerTable_installRenderHandlers`.
- Sound: `SNDDRV_vblankHandler`.
- RealCore: `tmrint` (EE timer; `TIMER_setHblankRate`).
- Network: `NetLib_onCountInterrupt`.
- Alarms: `NetLib_onPollAlarm`, `CDVD_signalAlarmSema`, `THREAD_wakeOnAlarm`, and the libcdvd / libmc sleeps.

**Kernel calls from non-SDK code (counts):**

| Group | Calls |
|---|---|
| Semaphores | WaitSema 16, SignalSema 16, CreateSema 7, DeleteSema 11, iSignalSema 6, PollSema 1 |
| Threads | GetThreadId 13, SleepThread 7, WakeupThread 3, iWakeupThread 1, CreateThread 5, StartThread 5, DeleteThread 7, TerminateThread 6, ReferThreadStatus 4 + 3 (`i`), SuspendThread 1, ChangeThreadPriority 1, ExitDeleteThread 1 |
| Interrupts and DMA | DisableIntc 7, EnableIntc 4, AddIntcHandler (1 + 2 of the `2` variant), AddDmacHandler 1, RemoveIntcHandler 6, RemoveDmacHandler 3, DisableDmac 4, EnableDmac 1 |
| Alarms | SetAlarm 1, ReleaseAlarm 2 |
| Cache | FlushCache 14, iFlushCache 1 |

**EA wrappers:** `MUTEX_lock`/`unlock` (about 90 call sites under various alias names), `SYNCTASK_run`/`add`/`del`
(per-frame sync tasks), `THREAD_yield`/`yieldticks` (about 20). Example: `cRider_loadRider` yields one tick per step.

**Frame clock:** `cAppMan_run` sets a 60 Hz timer. `cAppMan_mainLoop` runs at most MaxUpdateSteps fixed updates per
available tick, then renders. It also has `lockThirtyFps`, `setGameRate`, `AIUpdatesPerRender` and `getTimerHz`.

**[G] The scheduling model matters.** EE threads are strictly priority-scheduled and do not preempt at equal priority.
The higher-priority timer thread interleaves with the main thread only at blocking points and interrupts. Shared
state without locks is likely: `mIsWaiting`, the load flags, sound and net queues.

## 8. The engine's own seams, and where EA drew the platform line

**On Tour (PSP) DWARF** (`builds/x/ontour_kor/dwarf`: the KOR build is the PSP build; 2,513 types). The compile-unit
paths name EA's packages with `cmn/` and `psp/` subdirectories [F]:
- `realcore/{file,mem,system}/psp`:
  - `THREAD_*`, `TIMER_init`/`restore`, `tmrint`, `SIGNAL_*`, `CPU_getcycle`, `MEM_copy`
  - `FILEDEV_*`, `CDVD_hashname`, `DvdUmd*`, the file queue
  - volatile memory
- `snd/library/psp`: `SNDDRV_*`, `SNDPLATFORM_*`, `SNDI_mutex*`, `SNDI_clipf`. The other 130 snd units are `cmn/`, `mix/` or `coda/`.
- `rcmp/{av,decoder}/psp`: `PspAvPlayer`, `PspSonyCodec`.
- `realgraph/shape/psp`: the swizzle functions only.
- `realmemcard/lib/psp` (6 units; `lib/cmn` has 5).

**SSX 3 has the same function names in `ealib/seg_2DCAE8` (RealCore) and `ealib/seg_2B4578` (snd) [F].** That set is the PS2 platform layer EA itself would swap.

**Game-side classes.** On Tour's `cPSP*` subclasses and SSX 3's `cPS2*` twins, both over a generic base [F]. Sizes are
On Tour's. The PSP members start at the base size, for example `cPSPGraphicsMan`'s first member is at 0x10D0 = `sizeof(cGraphicsMan)`.

| Generic base (size) | PSP (On Tour) | PS2 (SSX 3) | SSX 3 factory |
|---|---|---|---|
| `cGraphicsMan` (0x10D0) | `cPSPGraphicsMan` | `cPS2GraphicsMan` | `cGraphicsMan_construct` |
| `cBezierMan` | `cPSPBezierMan` | `cPS2BezierMan` | `cBezierMan_construct` |
| `cLightMan` | `cPSPLightMan` | `cPS2LightMan` | `cLightMan_construct` |
| `cGridMesh` | `cPSPGridMesh` | `cPS2GridMesh` | `CreateGridMesh` (virtual) |
| `cFogParticleMan`, `cLensFxMan`, `cVisualEffectsMan`, `cAIVisualEffectsMan` | `cPSP…` | `cPS2…` | `cLensFxMan_construct`, `cVisualEffectsMan_construct`, `cAIVisualEffectsMan_construct` |
| `cChunkResolve` (0xC) | `cPspChunkResolve` | `cPS2ChunkResolve` | `cChunkResolve_construct` |
| `cExecutionMan` (0xC: init/wait/sync/wakeup/timerHz/load/halt) | `cPSPExecutionMan` | `cPS2ExecutionMan` | allocated "PS2ExecutionMan" |
| `cPadDevice` (sampleButtons → float[], actuators) | `cPSPPadDevice` | `cPS2PadDevice` | `cPadDevice_construct` |
| `cSoundManager` (Init / SetMode / AllocSoundMem) | `cPSPSoundManager` | `cPS2SoundManager` | allocated "PS2SoundManager" |
| `cConsoleConfig` (0x38) | `cPSPConsoleConfig` | `cPS2ConsoleConfig` | `cConsoleConfig_construct` |
| `cMemCard` (abstract: Init, Update, GetDir, Format, Read / Write slots …) | `PSPInterface` (realmemcard) | `cPS2MemCard` | `cMemCard_CreateInstance` |
| `cScreenTint`, `cDetailSystem`, `cVisualAssert` | `cPSP…` | (generic only) | — |

**PSP-only platform types:** `PSPFileDescriptor`, `PSPMUTEX`, `PSPSIGNAL`, `_PSPTHREAD`, `_SNDDRVPSP`,
`PspAudioPlayer`, `PspMpegStreamer`, `PspMsTimer`, `PSPLobbyLanMgr` (ad-hoc network), and `*_PSP` asset records
(`tModelRecord_PSP`, `tMeshRecord_PSP`, `tPatchRecord_PSP` …). That means **EA also forked the asset formats per
platform**.

**SSX 3 seams in summary:**
- **gfx:** `cGraphicsMan` virtuals plus the factory functions above.
- **file:** `FILEDEV_*` and `CDVD_*` below an unchanged `FILESYS_` / `ASYNCFILE_` / `STREAM_` / `BIG_` / `cBigFile`.
- **thread / time:** `THREAD_` / `TIMER_` / `MUTEX_` / `SYNCTASK_` plus `cExecutionMan`.
- **IOP:** `bxIop_*` (10 functions, `seg/seg_21A1C0.cpp`).
- **sound:**
  - `cSoundManager` (sound RAM) over EA snd.
  - `SNDPLATFORM_` / `SNDDRV_` are the platform layer. `MIX_` / `SFILTER_` / `PATH_` / `SPCH_` / `SNDI_` are portable C (with VU0 asm).
  - `cSSXAudio` (367 functions, 115 KB) and the bank manager sit above it.
- **input:** `cPadDevice` plus the data-driven `cInputMapParser` (`cSSXApp_loadInputMap`), and `kbReader_` for the USB keyboard.
- **memcard:** `cMemCard`.
- **net:** the `NetLib_callService` fourCC services (section 1.3).
- **movie:** `RCMP_AV_PLAYER_*` over `PS2_SONY_CODEC_*` + libmpeg (IPU).

## 9. Functions with no C (81, 185,920 bytes) [F] (`no_c_functions.tsv`)

| Area | Bytes | Functions |
|---|---|---|
| fe/all_in_one_fe | 42,116 | `__sti__all_in_one_fe_cpp` (40,536: the FE's static initialiser), `func_002204A0` |
| fe/ovstatehud | 26,048 | `cOVStateHUD1P_onRender2D` (19,712), `cOVStateHUD1P_onUpdate` (6,336) |
| render/particle | 19,988 | 9 backend functions: `RenderModel`, `Init`, `GetTexel`, `RenderIndexedTriList`, and 5 more |
| ealib/seg_2B4578 (snd) | 12,820 | 12 |
| seg/seg_316FB8 (newlib) | 9,940 | 5 |
| animation/animmodel | 8,792 | `cAnimModel_compile`, 2 more |
| Other game code | — | `tAvalancheNode_calculate` 5,472; `cRider_loadRider` 4,344; `cUITemplate_MAP_onWidgetEvent` 3,724; `HUFF_analysis` 3,068; `__sti__all_in_one_render_cpp` 3,932; `__sti__all_in_one_be_cpp` 2,772; about 40 smaller |

- **Backend-only functions (render/particle, `cPS2LensFxMan_sampleZBuffer`) get replaced anyway.**
- **The FE / HUD / static-init / animation / rider-load ones (about 110 KB) must get C** before a host build can run them. That is the M8 "all-C" item.
