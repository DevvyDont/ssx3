<!-- Published copy of the working note port/PORT_LAYER.md (privacy-scrubbed and regenerated): do not edit it here. -->

# PC port layer: decisions and plan (M9, started 2026-12-03)

The user started the port layer on 2026-12-03. PLATFORM.md is
the module design; this file records the decisions that fix its open choices and the milestone order.

## Decisions (user, 2026-12-03)

1. **Native renderer**, not GS / VU1 emulation. A `cD3D11GraphicsMan` replaces `cPS2GraphicsMan` at EA's factory
   seam (`cGraphicsMan_construct` and the other factories in INVENTORY §8). Textures and models are converted at
   load; the six VU1 programs are rewritten as HLSL shaders once they are reverse-engineered. 2D (title, menus,
   HUD) comes first. Why: a real port (native resolution, widescreen, AA) and a mesh format that track imports
   (roadmap 5) can target; an emulator would tie both to PS2 packet formats.
2. **Toolchain: llvm-mingw, cross-compiled in WSL.** The open-source llvm-mingw release (clang, the mingw-w64
   headers including D3D11 / DXGI, libc++), downloaded into the gitignored `refs/` area at a pinned version with
   its sha256; no sudo, nothing installed on Windows. Target `i686-w64-mingw32` (32-bit first, PLATFORM principle
   4). The `.exe` runs on the Windows desktop through WSL interop. Shaders compile at run time with
   `d3dcompiler_47.dll` (present in `SysWOW64`).
3. **SDL3** for the window, keyboard and controllers (Xbox / PlayStation / Switch, rumble), and later audio output.
   D3D11 renders into SDL's window (its HWND). Pinned release, the `mingw` devel package, gitignored like the
   toolchain.

The Linux i386 host build stays as the headless test build (fast loop, the soak, the gates); the Windows build is
the one that renders.

## Milestones

| Step | Goal | Done when |
|---|---|---|
| P1 Windows host | llvm-mingw + SDL3 fetched and pinned (`tools/port/fetch_deps.sh`); `host_build.py --target win32`; Windows back ends for `plat/` (threads, the fixed-address arena and its mirrors, the trap layer via a vectored exception handler); the `__thiscall` pairs (PLATFORM risk 7) fixed at the source | `ssx3_host.exe` launched from WSL logs the same boot as BOOT.md's expected stderr and idles at the title |
| P2 Graphics seam | `cNullGraphicsMan` (and the null twins of the other gfx factories) replaces the PS2 renderer on the host; the direct `ps2GraphicsMan->` calls get a host path | Both hosts reach the title; the gfx MMIO traps are gone (BOOT.md's ~1,300 per frame) |
| P3 Window | SDL3 window, D3D11 device and swap chain, a frame presented per game frame, 60 Hz pacing; a frame-dump switch (PNG into scratch) so frames can be checked without a screen | A window opens and clears each frame; dumps written |
| P4 2D | Textures (GS formats, CLUTs, the game's swizzle) converted at load; sprites, fonts, screen tint | The title screen and the FE menus render like PCSX2's |
| P5 Input | `cPCPadDevice` (SDL3 gamepad + a keyboard map) behind `cPadDevice_construct`; text input for `kbReader_*` | Press start, navigate the FE |
| P6 3D recon | VU1 microcode disassembled and the six programs specified (inputs, outputs, lighting, fog, skinning); model packet and Bezier formats | Specs in notes/port/; nothing from the microcode in git |
| P7 3D | Models, terrain, particles, render-target FX | A race renders |
| P8 Audio | SDL3 audio out behind EA's `SNDPLATFORM_` / `SNDDRV_` seam (PLATFORM.md `plat/audio`) | Menus and races have sound |

P1, P2 and P6's texture half run in parallel; P3 needs P1, P4 needs P2 and P3.

**Visual target (user, 2026-12-03):** the reference PCSX2 setup (an HD texture replacement pack, upscaled rendering, a
widescreen patch) is the look the port should eventually reach: the port should eventually look that good, so the setup is a valid reference. Their emulator screenshots are references for geometry, pose,
effects, lighting and HUD layout; texture detail and sharpness differences are expected until the PC-features stage
(RENDERER3D S8), which should add window-size rendering, widescreen, AA and HD texture replacements (ideally loading
the user's existing PCSX2 pack format, so the same pack works).

## Rules

- The default PS2 build stays byte-identical (`full_check`, `tools/elf_check.sh`). Source changes the port needs
  (`#ifdef HOST` branches, real member calls for the `__thiscall` pairs) land through `full_check` like the
  cleanup rounds.
- Third-party code (llvm-mingw, SDL3) is downloaded, never committed; the fetch script pins versions and sha256s.
- Frame dumps, converted textures and the binaries are derived from the user's disc: scratch only, never in git.

## PC features: layers and rules (decided 2026-12-04; scaffolding: round X1)

The user agreed on how the PC port's own changes live on the fork's one main branch: online mode, more in-depth
features, anything the PS2 game never did. The fork's `pc/README.md` holds the rules for whoever writes pc/ code.

**Layers.**
- `src/` + `include/`: the matching decomp. The PS2 build stays byte-identical forever. PC concessions are
  portability only (layout dual forms, `#ifdef HOST` fixes), never behaviour.
- `host/`: the platform layer (renderer, input, audio, saves, settings, pacer), as before. It now also holds
  `host/drafts/`, the C the host build splices in for the functions src/ keeps as asm (HOST_BUILD.md, "Landing a
  host / pc round").
- `pc/` (new): PC-only features and behaviour changes. Each is reachable only behind a setting or a game mode.
  "Classic", the PS2's behaviour, is always available.

**How pc/ changes behaviour,** in order of preference:
1. New code on the game's own seams (factories, state tables, script hooks), with no src change.
2. Named hook points in src: `PC_HOOK(name, args...);` (include/pc_hook.h). It is `((void)0)` on the PS2 and
   byte-identical there: ee-gcc 2.95.3 -O2 gives the same objects with and without hooks, in C and C++, with 0 to 3
   arguments. On the PC it calls `PcHook_<name>` in pc/hooks.cpp, the dispatcher. The arguments must have no side
   effects, since the PS2 drops them. Every hook is registered in pc/hooks.tsv (name, src site, purpose, setting),
   with a `PC_HOOK_DECL` in include/pc_hook.h and a definition in pc/hooks.cpp. No hook is placed yet.
3. Whole-function overrides through host/replaced_functions.txt (MODULE `pc/...` for a pc/ one). They are guarded
   by `host/overrides.sha`, a hash of each decomp original (tools/port/override_check.py). The gate fails when an
   original changes, so the override is re-reviewed, then `--update`.

**Settings and saves.** Feature settings go in settings.ini, one key prefix per feature (SETTINGS.md), default off
unless the user decides otherwise (round M2's `ps2_30fps_lock = off`). PC-only save data goes in its own file,
`<save dir>/pc/<feature>.*`, never in the memory card folder.

**Classic, the master switch** (round M2): `classic = 1` (`SSX3_CLASSIC=1`) puts every pc/ feature at its classic
value, whatever its own key says. Every pc/ feature that changes the game must honour it: it reads its setting
through `PcSettingOr(key, classicValue)` (pc/classic.h). The classic gate sets it, so a new feature needs no change
there. Display-only features with no effect on the game (the performance overlay) are exempt and stay as set.

**Gates** (tools/full_check.sh): the host build with host/drafts and pc/, trap_check, `classic_check.sh` (classic
determinism with `SSX3_CLASSIC=1`: a scripted race's rider positions at every tick against a reference),
`vendor_drafts.py --audit` and `override_check.py`. The PS2 checks (objdiff, elf_check) prove that a hook placed in
src changes no PS2 object.
