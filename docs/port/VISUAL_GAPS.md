<!-- Published copy of the working note port/VISUAL_GAPS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The PC port's visual gaps against the PS2 (round V1, 2026-12-05)

One current list of what the PC renderer still draws differently from the PS2, replacing the "Open" lists that piled
up in RENDERER3D.md (§7 and the S1-S12 results), MODELS.md §10, TERRAIN.md §10 and VU1.md §8. Each item was checked
against the code (fork 399b6286, host/gfx) and against frame dumps of the -O2 play build.

**Evidence runs** (hidden Windows D3D11 at the PS2 grid with the software back end teed, `SSX3_LOCKSTEP=1`, frames
every 600; round V1 scratch `v1/runs`, before = `c0_*`, after = `c2_*`):
- Snow Jam race (Single Event, the r1 route) to the finish, then the results over the replay (to frame 26,000);
- Conquer the Mountain, a new career's free roam (s0f_ctm_route);
- Multi Play split screen, Snow Jam race (route_mp3);
- Peak 2 race, Ruthless Ridge (route_p2_race, the cheat route);
- Happiness Jam (Peak 1 freestyle, route_se_ev3);
- the FE (round S12's re route: title, Single Event chain, Options).

**Ranking.** By how visible the gap is in normal play: how often it is on screen, times how large. Effort: S (hours),
M (a round), L (several rounds). Status: **open** (a frame or a count shows it), **done** (where), **moot** (not a gap).

## The table

| # | Gap | Seen where (evidence) | Visibility | Status | Effort |
|---|---|---|---|---|---|
| 1 | **Terrain shine pass** (patch flags 0x600000: 3,895 of 30,644 patches): the camera-driven sheen on packed snow and ice | Snow Jam race: 4-15 shine patches per frame; the start slope at 0:07 (frame 3,600) +7 over 37% of the frame; the ice wall at 2:17 (11,400) +7.6 mean, up to +53; Happiness Jam's ice cave at 2:22 (13,800) +8.3 mean over the frame, 52% of pixels above 8; split screen, CTM, Peak 2 likewise; round V2 (the user's white streaks): V1's Ad (the lightmap's alpha) made it 5-15x too strong and it had no Z test; with the PS2's Ad (the base texel's gloss mask) and ZTST GEQUAL the half-pipe wall at 1:07 (7,200) gets +2.5 mean (no pack), +3.9 with the user's pack (+25.6 before) | every race, mostly faint | **done V1, fixed V2**; round RG: the user's Chevron ramp sheen (fork issue #55) not reproduced, the shine under 0.3 levels there (RENDERER3D.md "RG results") (shadows.cpp `shinePass`, pcgraphicsman.cpp `ShineMatrix`, the frame alpha in gfxdraw.cpp / d3d11backend.cpp; RENDERER3D.md "V1 results", "V2 results") | - |
| 2 | Brightness and fog against the PS2 | the reference PCSX2 comparison (pending with the user) | everywhere, small | open (user) | S once the frames are in |
| 3 | **World pass 2** (split contexts of reflection materials 0x200000 / 0x600000 with `tex1`; model flag 2's reflection matrix) | 0-20 records per frame (race, split screen, CTM; Peak 2 3.9 mean); all on unlit instances, whose normal array is their colours (MODELS.md §4), so the UV sits near the environment map's centre: under 8 levels on screen (split screen frame 6,800: mean 0.05) | rare, faint | **done V1** (pcgraphicsman.cpp `addMeshPass2`) | - |
| 4 | Snow box (chain 5) look | drawn since S9 (Snow Jam race 2:20-3:40); never compared with a PCSX2 frame | late race, small | open (needs a reference) | S |
| 5 | S6 effect looks for the user's eye: the airborne puffs, the tan spray, the dark-blue disk round a crashed rider, the groove width | RENDERER3D.md "S6 results" | jumps, crashes | open (user's eye) | S |
| 6 | Light glow pass unverified | built in S7; no track region with non-zero glow strengths found (S9's FX log) | unknown | open (needs a reference) | S |
| 7 | Movies: BT.601 vs the stream's matrix, the 64-pixel bars, the IPU alpha thresholds | MOVIES.md §4 | intro, NIS videos | open (a comparison) | S |
| 8 | Uncapped fps: the snow box, the lens flares and the full-screen passes are drawn at the newer tick (FRAMERATE.md "Interpolated, and not yet") | only with `fps` above native; smooth effects | small | **done F2** (FRAMERATE.md §12: the snow box regenerated per picture, the flares moved with the sun, the passes' settings lerped) | - |
| 9 | **Destination alpha above 0x80 on D3D11.** The UNORM frame clamps Ad at 0x80 (1.0), so Cs x Ad blends (the shine's flag 0x400000, the riders' environment pass, 2D panels) lose what the PS2 adds above it | measured in round V1 with a software-back-end counter: per frame 1,200-10,500 pixels blend with Ad above 0x80, by 1.2-2.9 levels on average; the worst frame (the race results over the replay) 52,383 pixels by 3.6; there D3D11 and the software back end differ by 0.26 mean in all. Round V2: most of those pixels were the terrain's, whose frame alpha was the lightmap's (up to 0xFF); the terrain now leaves the base texel's alpha (FRAME_2 masks the alpha byte), so what remains is the riders' environment pass and the 2D panels (not re-measured) | negligible | open (deferred: the fix touches every alpha write and every Ad blend for under 1 level a frame) | M: frame alpha stored at half scale (the draws that blend with As keep As / 128 and write half through the blend factor's alpha), Cs x Ad drawn twice |
| 10 | Halos and flares under `render_thread = 1` differ by up to 7 levels between runs (the depth answers depend on timing) | RENDERTHREAD.md §13.4 | flares only | accepted (presentation only); round F2 left the depth samples as they are (FRAMERATE.md §12: a deterministic answer per picture needs an unshown depth read at alpha 1 each tick) | - |
| 11 | The riders' light rig: `tLightMats` -> ten-vector packing not traced; riders use `SetIrradiance`'s vectors as given | VU1.md §8; riders match PCSX2 by eye (S4, R1) | riders, if wrong | open (spec) | M |
| 12 | Accepted differences: hardware clipping instead of the guard-band drops, uniform 8 x 8 terrain instead of the 4 / 6 / 8 rings, perspective-correct everything | RENDERER3D.md §7.9 | edges, distance | accepted | - |
| 13 | Shapes padded to a power of two with mipmaps draw level 0 (counted) | RENDERER3D.md "S3 results" | rare textures, distance | open | S |
| 14 | `DrawRotatedSprite`'s pass count and corner order not checked against the PS2 (no C yet; `TODO(plat/gfx)`) | pcgraphicsman.cpp | rotated 2D sprites | open, low | S |
| 15 | The screen grab (`TakeScreenGrab`) has no pixels on the PC (`TODO(plat/gfx)`) | cTransitionMan's; S12's transition strips and this round's FE run show no fault | none seen | moot unless a transition shows one | S |
| 16 | D3D11 render targets snap to the 640 x 448 grid (`GsPosition`, about 0.1 texel at 128) | S7 | invisible | open, cosmetic | S |
| 17 | D3D11 movies re-create their texture per frame | MOVIES.md §4 | none (cost only) | open (performance) | S |
| 18 | The MComm frame (the race's pause menu, its pages, the career MComm) on wide pictures: centred whole (S10), the ice mountain's and the readout's edge columns streaked to the window's edge, the menu's panel cut at the 4:3 edge | the user's 16:9 screenshot (2026-12-06); RENDERER3D.md "S13 results" | every pause, wide pictures | **done S13b** (stretchspots.cpp `pauseFrame`, spot `pause`, on by default: the user's choice of S13's layouts, the page at the left edge) | - |
| 19 | **Thin lines across the riders' faces and clothes at high resolution** (the user's Kaori screenshots: the face, the pants' inner leg) | character select, cut scenes, races: every rider's face centre line (Kaori's: the head texture's u = 0 seam), the eye rims, the suit's island edges; 750-4,000 pixels per rider at 1080p, 7,500-25,100 at 2160p | close-ups, every rider | **done RF1** (d3d11backend.cpp `drawMesh`: characters sample at their pixels, not at S8's shifted GS sample point; RENDERER3D.md "RF1 results") | - |
| 20 | **The front end's bolt-on effects off the riders' hands at widescreen** (the user's 0.7.0 report: Kaori's Hand Flares beside her hands, one of two shown) | Select Character, Setup Character, Rider Details, Ubertrick Setup, Equip Gear, the hub's lobby scene: the riders' attached emitters (layer 18 / 22) placed in the centred 4:3 space with x already Hor+-squeezed: 3/4 of the hand's distance from the centre at 16:9 | the FE's riders with a bolt-on effect, wide pictures | **done AR1** (overlay.cpp `classifyOverlay`: draws projected from the world stay in the 3D space; RENDERER3D.md "AR1 results") | - |
| 21 | The bolt-on flares (Hand Flares, front end and races) show the texture's rays sharply; the reference PCSX2 frames show a soft glow | round AR1's 16:9 / 4:3 / classic frames against the reference PCSX2 Select Character and Ubertrick Setup frames; the old build the same | FE riders with a bolt-on, races | open (user's eye): likely the hardware's LOD at a high resolution (anisotropy 4) against the GS's LOD; not checked with anisotropy off | S |

## What to capture in PCSX2 (the open items that need a reference)

Native resolution, no texture pack, the same moment on the race timer (the port's frames are in round V1's scratch).

| Item | The capture |
|---|---|
| #1 the shine (done, to confirm) | Happiness Jam (Peak 1 freestyle), the ice cave around 2:20; Snow Jam race, the icy half-pipe wall around 2:17 |
| #2 brightness and fog | Snow Jam race, paused at the countdown (0:00), and at 0:07 on the start slope |
| #4 the snow box | Snow Jam race around 2:30, in the falling snow |
| #5 the S6 effects | a crash on Snow Jam (the disk round the rider), a jump's landing (the puffs), the board's groove close up |
| #6 the glow | any spot that blooms or glows (if none does, the item is moot) |
| #7 movies | the intro movie about 5 s in, and the first career cut scene |
| #11 the riders' light | the character select close-up, and a rider in a race's shade (tree line) |

## Closed since the old lists (where)

| Item (old list) | Where it was done |
|---|---|
| Lit instances drawn white (S3 open) | S4: `litColours`, the irradiance quadratic of `getRealTimeLights`' set |
| Pass 2, reflection materials, the sphere map (S3 open, `TODO(S5)`) | V1 (#3 above); texgen 0x40 / 0x80 / 0x200 have no caller (counted: 0) |
| Grid meshes: flags, bridges (S3 open) | S6 / S9: gridmesh.cpp (`cPCGridMesh`), `GetMeshQuad` from the converted mesh |
| Snow box, splines (S6 / S8 open) | S9: particles.cpp `snowBox`, lines.cpp `RenderSpline` / `RenderLineStrip` |
| Rider shadows, lens flares, fog and screen tint (S6 / S7 plan; CLAUDE.md (private notes) P7 note) | S7: shadows.cpp, the full-screen passes (fullscreen.cpp, swpasses.cpp, `runPass`), the lens depth reads |
| Morph deltas, faces and hands | Q1 |
| Snow sparkles (TERRAIN.md §10) | G1 (sparkles.cpp) |
| Fog-volume sprites | S9 (cFogParticleMan) |
| The terrain shine and its base matrix (TERRAIN.md §6 / §10: "who writes `cPS2BezierMan_shineBaseMatrix`") | V1: `__sti__all_in_one_render_cpp` writes it (the bias matrix, rows (0.5, 0, 0, 0), (0, -0.5, 0, 0), 0, (0.5, 0.5, 1, 1)); #1 above |
| Widescreen culling / pop-in at the edges (§7.10) | S8: every FOV-sensitive cull follows the host projection |
| The sky at its eye, uncapped fps | J1 |
| The sky at its eye at native fps too (it jittered by up to 0.6 PS2 pixels a tick in jumps) | FP2 (FRAMERATE.md §13.4) |
| The 2D layout, anchoring, stretch spots, the menus' frame | S9-S12, U1, W1 |
| `PlatformUploadTextures` (`TODO(plat/gfx)`) | P4: textures convert at `AddTexture` |
| Render targets (`AddLockedFrameTexture`, `TODO(plat/gfx)`) | S7: back-end targets |
| The grid mesh's dynamic vertex buffer (nullgraphicsman.h `TODO(plat/gfx)`) | S6 (gridmesh.cpp) |

## Moot

- Model flag bit 0 and context flag bit 0 (MODELS.md §10): no reader that draws.
- Projector shadows on world models: the PS2 projects only onto terrain patches (S9).
- The carved trail drawn over a rider's shadow: the PS2 does the same (S7, the reference PCSX2 frame).
- The VU clippers' interpolation and fan order (VU1.md §8, TERRAIN.md §10): hardware clipping replaces them.
- The VU's float rounding against the extractors' doubles.
