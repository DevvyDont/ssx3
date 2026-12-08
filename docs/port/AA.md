<!-- Published copy of the working note port/AA.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Anti-aliasing: FXAA, TAA / TAAU, and the inputs DLSS / DLAA will need (round A1, 2026-12-04)

Round A1 added two post-resolve anti-aliasing modes to the D3D11 back end (host/gfx/d3d11backend.cpp) beside MSAA,
and the inputs a temporal upscaler reads: motion vectors, a jittered camera, a reactive mask, the depth as a texture,
and a camera-cut flag. Our own TAA consumes them now; DLSS / DLAA (a later round) is meant to take the same inputs.
The PS2 build is untouched, and the default picture is byte-identical to the build before A1 (every MSAA choice
takes the same classic path). Patches: A1_01 (the setting, the split pipeline, FXAA), A1_02 (motion vectors,
jitter, the debug views, the temporal inputs), A1_03 (the TAA resolve, TAAU, the reactive mask's narrowing).

## The setting

`antialiasing` (SETTINGS.md; Graphics Options' "Anti-aliasing" row, OPTIONS.md): off, fxaa, msaa2, msaa4, msaa8,
taa. Empty (every older file) means "as `msaa`", so nothing changes for an existing install; the menu writes `msaa`
too for off and MSAA, so an older build reads the same choice. FXAA and TAA render the frame without MSAA. A GPU or
driver that cannot make their shaders or targets falls back: taa to fxaa, fxaa to the classic path (anti-aliasing
off). The software back end ignores the key (as it does `msaa`).

Developer switches (environment only): `SSX3_AA_DEBUG=mv|reactive|depth` shows a temporal input instead of the
picture (taa only; mv: red / green = 0.5 + x / y over 16 render pixels, blue = the vector came from the depth;
reactive: the mask; depth: x 8). `SSX3_TAA_JITTER=0` turns the jitter off (for vector tests: two pictures then warp
onto each other). `SSX3_TAA_ALPHA` (0..1, default 0.1) is the current picture's base weight, `SSX3_TAA_REACTIVE`
(default 1) scales the mask. With `SSX3_AA_DEBUG` set, camera cuts are logged (`[gfx] TAA cut at frame ...`).

## The split pipeline

The classic path draws everything (3D, the full-screen passes, the 2D) into one frame target and scales it to the
window. With fxaa or taa the frame is split at the first draw that is screen-space (`SplitPoint`): the light glow
and screen tint passes, the overlays, and draw-list layers 9 and up (the 2D, the HUD, the menus). Before it: the 3D
(sky, shadow targets, terrain, strips, models, riders, fog, the effects layers 6..8) and the passes that read the 3D's
depth (the ZSamples occlusion queries of the lens flares). At the split the 3D is resolved (FXAA, or TAA) into an
output target at the picture's size, the frame target's members are swapped with the output's (`sFrameSet mOut`), and
the rest is drawn there unjittered and at full resolution. So with `render_resolution` under 100 only the 3D is
scaled (the HUD stays sharp), and the glow / tint passes see the anti-aliased picture.

## FXAA

FXAA 3.11 "quality" written for this back end (no NVIDIA source): luma from the colour (the frame has no luma in
alpha), the local contrast test (edge threshold 0.166, minimum 0.0833), the edge direction from the 3 x 3 neighbourhood,
then the search along the edge in 12 steps (1, 1.5, 2 x 8, 4, 8: preset 29's spacing), the sub-pixel blend (0.75).
At render_resolution under 100 FXAA runs at the render size and the result is scaled up (bilinear).

## Motion vectors (A1_02)

Each 3D draw writes, beside its colour, a vector into RT1 (RG16F) and the reactive mask into RT2 (R8): one extra
pixel shader per draw kind (`DrawTaaPs`, `TerrainTaaPs`; their vertex shaders also output the previous picture's
clip position) and blend states with independent blending (RT1 replaced where the draw owns the pixel, RT2 raised
with MAX). The vector is the frame's UV now minus in the previous picture, without the jitter.

- **Mesh records** (models, world models, terrain): matched with the previous picture's record of the same key (the
  pacer's `RecordHash` fields: kind, owner, source, mesh indices, id, character pass; the k-th of a key with the
  k-th), which gives the previous object-to-clip matrix (`mDrawPrev`). An unmatched record uses its own object in the
  previous view (a new object moves with the camera only).
- **Riders** are skinned on the CPU (charcache) into world space, so the matrix is the same both pictures. Their
  previous vertices (the previous bone palette's result, kept per record) go to the GPU as a second vertex stream
  (`mModelPrevBuffer`, TEXCOORD5) that `ModelVs` reads. Limbs therefore get their own motion.
- **The sky** (records drawn at the eye, `mAtEye`): `GfxAtEyeClip` of the previous view.
- **Everything else** (immediate draws: board trails, spray, particles; and anything without a record) writes
  `kNoVector` (32768). A full-screen pass (`MotionPs`) then fills those pixels from the depth: the main view's clip
  now to clip before (`gReproj`, inverted on the CPU in doubles), i.e. the camera's motion at that depth.
- **Cuts**: the history restarts (`mTemporal.mReset`, and no vectors) when there was no previous picture, the views'
  count, the main view, `wide`, the overlay state or the frame / output size changed, or the main view's eye moved
  more than 600 units or turned more than acos 0.9 (the pacer's own limits, framepace.cpp). The s0c route shows cuts
  at the intro's camera changes and at the start of the race (frames 1725, 1739, 1895, 2047, 2048).

Checked with a warp test: two consecutive pictures without jitter (`SSX3_TAA_JITTER=0`), the earlier one warped by
the later one's vectors onto it. Mean colour error over 36,595 sampled pixels of s0c frame 4201 (1280 x 720): 14.2
without vectors, 5.9 with them as given, 21.3 with them flipped, 11.0 at half length, 15.3 at double length. Records
alone 12.3 -> 5.0; depth-filled pixels 20.7 -> 8.6.

The reactive mask marks blended effects that move on their own: draws in layers 6..8 that are blended, test Z and
do not write it (particles, sparkles, speed lines). The terrain's own blended passes, strips and decals (they move
with what is under them) and screen overlays without a Z test do not raise it, and a pixel an opaque or Z-writing
draw owns clears it. The mask's value is the draw's coverage (its alpha, or the fixed alpha, or its brightness for
additive blends).

## Jitter

Halton (2, 3), 8 phases (16 when the 3D is upscaled), in render pixels -0.5..0.5, added in `GsPosition` after the
GS's 1/16-pixel snap through the scene space only (`gSpaceD`): the same as a projection offset, and the field of view
and Hor+ are untouched. Shadow targets, the 2D and the screen-space passes are not jittered. With TAAU the textures'
LOD bias is log2(render / output) so the 3D keeps the output's texture detail.

## The TAA resolve (A1_03)

One pass per output pixel (`TaaPs`), writing the output and the next history together (two targets):

1. Where the output pixel lands in the jittered frame; its 3 x 3 frame texels give the current colour (a Gaussian
   of their distance to it: this is the upscaling filter for TAAU), the YCoCg box (mean +- 1.25 sigma, inside the
   min / max) and the nearest-depth texel's vector (closest-depth dilation: an edge moves with the front object).
2. The history (RGBA16F at the output's size, ping-pong) read there with a 5-tap Catmull-Rom, clipped to the box
   towards its centre.
3. The blend: the current weight is the base (0.1), scaled down when the nearest texel is far from the pixel
   (upscaling: the history carries more), raised by speed (0.01 per render pixel of motion), pulled towards 1 by the
   reactive mask (x 0.8), weighted by inverse luma (less flicker of bright sparkles). After a cut, off screen, or the
   first picture: the current colour only.

## The temporal inputs and DLSS

`cGfxD3D11Backend::TemporalInputs()` returns `sTemporalInputs`, valid from the resolve to the next frame:

| Ours | Format | DLSS (NGX `NVSDK_NGX_D3D11_DLSS_Eval_Params` / create flags) |
|---|---|---|
| `mColour` | RGBA16_UNORM, render size, jittered, LDR | `Feature.pInColor`; IsHDR off |
| `mDepth` | R32F view of D32S8, 1 near / 0 far | `pInDepth`; `NVSDK_NGX_DLSS_Feature_Flags_DepthInverted` |
| `mMotion` | RG16F, render size, UV now - before, no jitter | `pInMotionVectors`; `MVLowRes` (render size), `MVJittered` off; `InMVScaleX = -mRenderW`, `InMVScaleY = -mRenderH` (DLSS wants pixels pointing to the previous position) |
| `mReactive` | R8, 0..1 | `pInBiasCurrentColorMask` (DLSS's nearest equivalent; optional) |
| `mJitterX`, `mJitterY` | render pixels, -0.5..0.5 | `InJitterOffsetX / Y` (the sign to confirm with NGX's debug overlay: ours moves the geometry by +jitter) |
| `mRenderW/H`, `mOutW/H` | | `InRenderSubrectDimensions`; the feature's render / output sizes |
| `mReset` | 0 / 1 | `InReset` |

Exposure: the picture is display-referred, so `InPreExposure` 1 and no auto exposure. The output target is the same
place TAA writes (`mOut.mFrameView` at the output's size), so DLSS can replace `resolveTaa` and leave the split
untouched.

## Results

GPU time per picture (the perf overlay's GPU timer, `SSX3_PERF_LOG=2`, the median of the race's log lines; s0c,
lockstep, vsync off; the user's GPU; small numbers, so +-0.1 ms is noise and the 1440p MSAA 8x figure varied between
1.8 and 3.5 ms over two runs):

| Mode | 2560 x 1440 uncapped | 2560 x 1440 fps 60 | 3840 x 2160 uncapped |
|---|---|---|---|
| off | 0.53 | 0.53 | 1.13 |
| MSAA 4x (default) | 0.93 | 0.96 | 2.13 |
| MSAA 8x | 3.54 | 1.78 | 4.87 |
| FXAA | 0.62 | 0.59 | 1.35 |
| TAA 100% | 0.78 | 0.85 | 1.86 |
| TAA 67% (TAAU) | 0.63 | 0.71 | 1.38 |
| TAA 50% (TAAU) | | | 1.08 |

Pictures (2560 x 1440, lockstep, frames dumped in scratch only):

- **Default (MSAA 4x)**: byte-identical to the build before A1 (2,402 consecutive frames on s0c after A1_01; frames
  3000 / 3600 / 4200 after A1_02 and A1_03). The classic gate passes (3,000 race ticks identical).
- **Edges** (the Merqury billboard on s0c, frame 4200): at 1440p, 1:1, MSAA 4x, MSAA 8x, FXAA and TAA look alike.
  At 1280 x 720 zoomed 4x, MSAA 4x and TAA both remove the stair steps on the billboard's top edge (the frame without
  AA keeps them); TAA is a little softer. TAA 67% is close to TAA 100%, a bit softer on texture detail.
- **Riders and trails while moving** (s0c frames 4200..4204, the rider turning with the board trail behind): no
  ghost of the rider or its limbs, the trail stays one line.
- **Cuts**: the intro's "Snow Jam - Race" panel to the start line (frames 2047 -> 2048): the first race picture with
  TAA shows no trace of the panel (the overlay change is a cut; the history restarts). m2 (Metro City, night) frames
  3000..4204: TAA within 1.0 mean of MSAA 4x; at quarter scale the two look alike.
- **Not looked at closely**: snow sparkles (the reactive mask marks them; they come out softer, no trails seen at
  4200..4204), and the crash / respawn cut (the s0c and m2 scripts do not crash in the dumped ranges; a respawn moves
  the camera more than 600 units, which is a cut by the pacer's rule).

## Known limits

- Split screen: each view's records get correct vectors, but the depth fill uses the main view's camera only, so the
  second view's immediate draws (trails, spray) get the main view's motion.
- `kMotionViews` = 16 views per picture are tracked; more fall back to "no motion" for their records.
- Ghosting is bounded by the clip; very thin bright effects (snow sparkles) shimmer less but are softer than MSAA.
- FXAA and TAA are D3D11 only; the software back end draws classic.

# DLSS / DLAA and FSR 1 (round D2, 2026-12-04)

Round D2 feeds A1's temporal inputs to NVIDIA DLSS Super Resolution / DLAA, adds AMD FSR 1 (EASU) as a spatial
upscaler and RCAS as a sharpener, and the Quality tab's rows for them (OPTIONS.md, SETTINGS.md). Patches: D2_01 (the
DLSS helper and the bridge), D2_02 (FSR 1, sharpening), D2_03 (the settings and the menu rows), D2_ws (fetch_deps.sh,
host_build.py, host_win32.py, cc_check.py, play.sh, these notes).

## The SDKs (tools/port/fetch_deps.sh; refs/toolchains only, never in git)

- **DLSS**: NVIDIA/DLSS v310.9.16 (2026-10-16; the newest release at least a month old, DLSS 4.5 with presets J, K,
  L, M), commit 9981c635. The repository is 882 MB, so 11 single files are fetched at that commit (each checked
  against GitHub's git blob sha1 when pinned, then by sha256): the NGX headers, `nvsdk_ngx_s.lib` (x64),
  `nvngx_dlss.dll` (rel, shipped; dev, the on-screen debug overlay, never shipped), `LICENSE.txt`, the programming
  guide and the RTX UI guidelines.
- **FSR 1**: GPUOpen-Effects/FidelityFX-FSR v1.0.2 (2021, MIT), commit a21ffb8f: `ffx_a.h`, `ffx_fsr1.h`,
  `license.txt`.

## Why a helper process

`ssx3_host.exe` is i686 (PLATFORM.md decision 4: a 32-bit host first), and NGX ships only x64 / arm64 libraries and
DLLs. Its licence also rules out linking it into the game's .exe: that .exe contains GPL code (libmpeg2, GPL-2+; the
EA GPL-3 derived functions), and the RTX SDK licence (§4 e) forbids using the SDK so that it becomes subject to an
open-source licence. So DLSS runs in `ssx3_dlss.exe`, a separate 64-bit program (host/dlss/, built by host_build.py
with llvm-mingw's x86_64 compiler). It links NVIDIA's static `nvsdk_ngx_s.lib` (built with MSVC) through
`msvcshim.c`: the dozen MSVC runtime entries the library refers to (operator new / delete, the /GS cookie, the
thread-safe-static guards, the C++ exception frame handlers as "continue the search") and empty LIBCMT / OLDNAMES /
libcpmt archives for its /DEFAULTLIB directives.

The protocol (host/dlss/dlssipc.h, host/gfx/dlssbridge.cpp):

- **Start, on demand**: when DLSS or DLAA is chosen, or the menu asks whether DLSS is available. The game makes an
  unnamed file mapping (sDlssIpc) and two auto-reset events, duplicates its own process handle, and starts the
  helper suspended, with `CREATE_NO_WINDOW`, inheriting only those handles (PROC_THREAD_ATTRIBUTE_HANDLE_LIST) and the
  game's stderr (the helper's `[dlss]` log lines). It goes into a job object with KILL_ON_JOB_CLOSE before it runs,
  so it never outlives the game: a crash, SSX3_CTL's exit and closing the window all end it. It also exits on its own
  when the game's process handle is signalled.
- **The helper**: a D3D11 device on the game's adapter (its LUID), `NVSDK_NGX_D3D11_Init_with_ProjectID` (a fixed
  project UUID, engine "custom": NVIDIA assigned no application id), then the capability parameters: available, or
  why not (no RTX GPU, a driver older than NGX's minimum, nvngx_dlss.dll missing). The game also refuses at once on a
  non-NVIDIA adapter or a missing ssx3_dlss.exe.
- **A feature**: the game makes five shared textures (keyed mutex, NT handle, duplicated into the helper:
  colour RGBA16_UNORM, depth R32F, vectors RG16F, the reactive mask R8 at the render size; the output RGBA16_UNORM
  with UAV at the output's size) and asks for the feature (sizes, quality mode, preset). Until the helper answers, and
  whenever DLSS is not available, our TAA resolves the picture (with DLSS's jitter): there is no wait at a settings
  change. A new window size, render size, quality or preset makes a new feature.
- **Each picture** (`resolveDlss`, from A1's resolveTaa after the motion pass): the depth is drawn into the shared
  R32F texture (DepthCopyPs), colour / vectors / mask are copied (CopyResource), the game releases every texture with
  key 1 and signals the helper, which takes them with key 1, evaluates and releases them with key 0. The game waits
  for key 0 (1 s; 3 s for a feature's first picture) and draws DLSS's picture with the frame's alpha (DlssOutPs: the
  2D after the resolve blends with it) into the output. A timeout or an abandoned mutex ends the helper: DLSS is
  unavailable for the rest of the run (logged `[gfx] DLSS unavailable: ...`), TAA resolves the next picture, and
  nothing hangs.

The DLSS parameters: `MVLowRes | DepthInverted` (LDR colour, no auto exposure, pre-exposure 1), vectors x
(-render width, -render height) (DLSS's point from now to before, in render pixels), the jitter as A1 applies it
(render pixels; see the results for how its sign was settled), `InReset` from A1's cut flag (and a feature's first
picture), the reactive mask as `pInBiasCurrentColorMask` (SSX3_DLSS_REACTIVE=0 leaves it out). With DLSS the jitter
has 8 x (output / render)^2 Halton phases and the textures' LOD bias is log2(render / output) - 1 when upscaling
(the programming guide's recommendations). The preset hint (`dlss_preset`) is set for every mode.

Developer switches: `SSX3_DLSS_JITTER=-1` negates the jitter given to DLSS (the sign test), `SSX3_DLSS_LOG=1|2`
turns on NGX's own log (in %TEMP%), `SSX3_PERF_LOG` also logs the helper's round trip every 600 pictures,
`SSX3_DLSS_TEST_EXIT=N` makes the helper end itself at its Nth evaluation (the fallback's test), and a
build with `SSX3_DLSS_DEV=1` copies NVIDIA's development DLL (its on-screen overlay: Ctrl+Alt+F12).

## FSR 1 and sharpening

`upscaling = fsr1`: the 3D at the quality's size, FXAA on it (or none with `antialiasing = off`), then FSR 1's EASU
to the output's size. RCAS (`sharpening`) runs after TAA, DLAA, DLSS or FSR 1: the resolve writes the output's copy,
RCAS the output. The shaders are AMD's headers compiled in at build time (`#embed` in host/gfx/fsr1.cpp, HOST_FSR1)
with our entry points (EasuPs, RcasPs, ps_5_0); both keep the frame's alpha. Without the headers (no fetch) FSR 1 is
bilinear and sharpening does nothing (logged once).

## Licences: which files fall under which

| Files | Licence | Notes |
|---|---|---|
| host/dlss/dlsshelper.cpp, dlssipc.h, msvcshim.c | ours (the fork's CC0); dlsshelper.cpp compiles NVIDIA's NGX helper functions in and carries NVIDIA's required notice ("This software contains source code provided by NVIDIA Corporation.") | the only files that include NGX headers; built into ssx3_dlss.exe only |
| ssx3_dlss.exe (built) | ours + NVIDIA's `nvsdk_ngx_s.lib` (NVIDIA RTX SDK licence) | never in git; shipped beside the game |
| nvngx_dlss.dll (rel) | NVIDIA RTX SDK licence | redistributable only inside an application (§1 c, §2); never in git |
| host/gfx/dlssbridge.*, the D2 parts of d3d11backend.cpp, plat/gfxsettings.c, pc/graphicsoptions.cpp | ours (CC0) | no NVIDIA or AMD code |
| host/gfx/fsr1.cpp | ours (CC0), with AMD's MIT notice: its constants follow FsrEasuCon / FsrRcasCon | the headers are compiled in from refs/toolchains |
| ffx_a.h, ffx_fsr1.h (compiled into ssx3_host.exe) | MIT (AMD) | the MIT text ships as licenses/AMD_FidelityFX_FSR1_MIT.txt |

host_build.py writes OUT/licenses/ (the NVIDIA RTX SDK licence and AMD's MIT text) and play.sh copies it into play/.

The NVIDIA licence's other obligations, for whoever releases a build (not needed for the user's own builds; a
decision for the user before any public release):

- notify NVIDIA before a commercial release (supplement §4: https://developer.nvidia.com/sw-notification);
- attribute DLSS and show the NVIDIA marks on splash screens, an about box and the credits (supplement §7.1 b); using
  the marks needs NVIDIA's prior written approval of each use (§7.2 c), so no logo is added now;
- never suggest NVIDIA sponsors or endorses the port (§4 c); DLSS only on NVIDIA GPUs (supplement §1: the game
  offers it only on an NVIDIA adapter);
- distribute the DLL only with the application and under terms at least as protective (§2 c: the licence text ships
  in licenses/).

The RTX UI guidelines shaped the menu: the mode names (Quality, Balanced, Performance, Ultra Performance; Auto first,
by NVIDIA's table of output sizes; DLAA), the anti-aliasing and render-resolution rows greyed while DLSS upscales, and
a sharpening control (ours is RCAS; DLSS's own sharpening is deprecated). Our Auto picks Quality below 1080p too,
where NVIDIA's table turns DLSS off.

## Results (round D2)

The user's RTX 5080, DLSS 310.9.16 (rel DLL), hidden lockstep runs of the classic gate's routes, frames in scratch only.

- **Jitter sign**: DLAA with the jitter as A1 applies it, and negated (`SSX3_DLSS_JITTER=-1`), against a 200% MSAA 8x
  reference (s0c frames 4200 / 4204, 1280 x 720): mean error 2.57 / 2.56 as given, 2.82 / 2.82 negated (TAA 3.36,
  MSAA 4x 1.66); the negated picture is visibly softer on the Merqury billboard. So DLSS takes A1's jitter unchanged.
  The vectors as AA.md's table says (x -render size): no ghosting below.
- **Edges** (s0c, the billboard and the rider at 2560 x 1440, 1:1): DLAA is the sharpest temporal mode (the board's
  graphic and the glove detail as MSAA 4x; TAA softer); DLSS Quality looks like DLAA, Performance a little softer.
  Mean difference to DLAA at frame 4200: DLSS Quality 1.09, TAA 1.21, MSAA 4x 1.30, DLSS Performance 1.79, TAA 67%
  2.04, FSR 1 Quality 2.14. m2 (Metro City at night), frame 4200: DLSS Quality 0.48 from DLAA, TAA 0.83, MSAA 4x 1.07.
- **FSR 1** (Quality, FXAA, RCAS high): sharp, but thin lines (snow creases, wires) keep stair steps, as a spatial
  upscaler does; TAA 67% is smoother and softer. Worth it on GPUs without DLSS and where TAA's softness bothers.
- **Ghosting**: the rider turning with the board trail (s0c 4200..4204) in DLAA, DLSS Quality / Performance, FSR 1 and
  TAA 67%: no ghost of the rider or the limbs. The intro panel -> start line cut (2047 -> 2048): no trace of the panel
  with DLSS Performance (A1's cut flag reaches `InReset`).
- **Default**: no settings: s0c at 1440p, 17 frames (2044..2052, 3000, 3600, 4200..4204) byte-identical to the build
  before D2; the classic gate identical (3,000 race ticks).
- **Robustness**: ssx3_dlss.exe missing: logged, TAA, the menu's reason "ssx3_dlss.exe is missing". A helper crash
  (`SSX3_DLSS_TEST_EXIT=900`, a test switch: the helper ends itself at its 900th evaluation): "ssx3_dlss.exe stopped
  (TAA from now on)", the race goes on (the wait checks the helper every 50 ms). Live changes from the console (quality
  -> performance, the window 1280 x 720 -> 1600 x 900, preset L, DLSS -> DLAA -> MSAA 4x): a new feature each time,
  the 2D drawn after the resolve as before. After every run (SSX3_CTL exit, the crash, the missing helper) no
  ssx3_dlss.exe was left running (the job object).

GPU time per picture and latency (the perf overlay's numbers, `SSX3_PERF_LOG=2`, the median of the race's lines;
s0c, lockstep, vsync off, uncapped; the game is CPU-bound near 145..175 fps here, so fps says little). The GPU timer
brackets the game's frame; DLSS runs on the helper's device in between, and the keyed mutex makes the game's GPU wait
for it, so DLSS's own cost is inside the game's GPU time:

| Mode | 2560 x 1440 GPU ms | latency ms | 3840 x 2160 GPU ms | latency ms |
|---|---|---|---|---|
| MSAA 4x (default) | 0.97 | 5.2 | 1.89 | 4.3 |
| TAA 100% | 0.83 | 4.5 | 1.55 | 4.3 |
| TAA 67% (TAAU) | 0.61 | 4.1 | 1.17 | 4.9 |
| DLAA | 1.99 | 5.4 | 3.82 | 5.5 |
| DLSS Quality | 1.74 | 5.3 | 3.10 | 5.5 |
| DLSS Performance | 1.81 | 5.3 | 3.30 | 5.7 |
| FSR 1 Quality (+ FXAA, RCAS) | 0.55 | 4.2 | 1.16 | 4.4 |

DLSS's model costs about 1.2 ms at 1440p and 2.3 ms at 4K on this GPU (DLAA against TAA), and DLSS Quality /
Performance save little because the game's own 3D is cheap (0.5 ms at 1440p): here DLSS is for the picture, not the
frame rate. The cross-process path adds per picture: three copies and the depth pass into the shared textures and
the output draw (all small next to DLSS), and the CPU round trip to the helper, 0.26..0.30 ms on average (at most
0.6..1.1 ms; the first 600 pictures include the feature's creation, 5..9 ms once). It does not add a frame of
latency: the game waits for the helper within the frame and presents that frame's DLSS picture; the overlay's
latency is 0.9 ms above TAA at 1440p (5.4 vs 4.5), the round trip plus DLSS's GPU time.

## FSR 2 / 3: assessed, not built

AMD's current SDK (GPUOpen-LibrariesAndSDKs/FidelityFX-SDK v2.4.0, the FSR 3.1 upscaler and FSR 4) has DirectX 12 and
Vulkan back ends only, and ships its effects as signed x64 DLLs; the older FSR 2 repository (FidelityFX-FSR2) had DX12
and Vulkan back ends as well, no D3D11 one. Two ways for this D3D11, 32-bit game:

- **In process**: port FSR 2.2's compute passes and their resource handling to D3D11 (cs_5_0) ourselves. An estimate
  of 2,000+ lines, and AMD's shaders to maintain: not a modest change.
- **Through the helper** (chosen for a follow-up round): ssx3_dlss.exe already receives the same inputs as shared
  D3D11 textures. It would open them on a D3D12 device (D3D11 NT handles open with ID3D12Device::OpenSharedHandle; a
  shared fence replaces the keyed mutex) and run the SDK's FSR 3.1 upscaler (ffxCreateContext /
  ffxDispatch). About 500 lines in host/dlss/ (renamed for both), the MIT licence, the signed DLL beside the exe;
  it works on any DX12 GPU, so the helper would run on AMD / Intel adapters too.

Frame generation (DLSS FG, FSR 3 FG) is out of scope (an end-of-project stretch goal: CLAUDE.md (private notes)).
