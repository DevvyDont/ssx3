<!-- Published copy of the working note tracks/SUN.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The sun and its lens flares on imported courses (round SUN, 2026-12-14)

Status: current. Base: fork 982a710e. Whether SSX 3's sun and lens flares draw on each Track Packs course, and where:
no sun on the night and indoor courses (the user's list, approved 2026-12-14), and on the day courses a sun where
their own sun is. Presentation only. Code: `pc/tracks/sun.cpp`, hook `track_sun` (pc/hooks.tsv).

## 1. How SSX 3 draws its sun [verified: src/seg/seg_1F1548.cpp, src/visualfx/lensfx.cpp, runs]

- **One sun per view** (`cSunHalo`, the lens manager's `mSunHalo`). `cSunHalo_Process` (each frame, per view, in the
  render: `cLensFxMan::render` -> `ProcessLens`) returns with no sun, no depth sample and no flares when
  `cRenderStateMan_SunType(6) == -1`. Else it puts the sun at the view's far clip less 500 cm from the camera, in the
  direction (cos yaw cos pitch, sin yaw cos pitch, sin pitch) (world space, z up) of `SunYawOffset` /
  `SunPitchOffset` of render state 6 (7: the second view); both 0 mean SSX 3's default, 107 and 16 degrees.
- `cSunHalo::Render`: a sprite in the colour `SunColorR/G/B`, alpha `SunIntensity` x the depth-sampled visibility,
  `SunRadius` pixels across (1 means 320), texture `_EffectTexMap[51 + SunType]`; then `cSunHalo_RenderLens`: the
  flares along the line from the screen's centre through the sun, alpha x `LensIntensity`.
- **The values** are the world painter's sun record (`tWPInGameData_Sun`, render-state query 5), blended between
  painter regions as the view moves. Nothing else reads them: the sun's three functions are the getters' only callers.
- **Location 22 has no painter data** (LOCATION22.md, OG.md 20.1): its queries end in `setDefaults` every update
  (type 0; colour, intensity, lens and radius 1; yaw and pitch 0). So before this round every imported course had a
  full white sun of 320 pixels and full flares at 107 / 16 degrees: Snowdream's night and Megaplex's hall too.

### 1.1 SSX 3's own courses [verified: runs, `SSX3_TRACK_SUN_LOG`]

Render state 6 in one-rider runs (Linux host, descriptor races; the values the painter gives near the start):

| Course | yaw / pitch | colour | intensity / lens / radius | type |
|---|---|---|---|---|
| Snow Jam (location 0, peak 1) | 160 / 9.1 | white | 0.95 / 0.85 / 280 | 0 |
| location 5 (peak 1) | 103 / 10.4 | white | 0.91 / 0.96 / 270 | 0 |
| Big Air (location 8) | 35.2 / 8.1 | 0.9 grey | 0.85 / 1.0 / 320 | 0 |
| location 2 (peak 2) | | orange (1, 0.6, 0.2) | 1 / 1 / 420 | 0 |
| location 3 (peak 2) | | purple (0.8, 0.5, 1) | 0.7 / 0.6 / 280 | 0 |
| peak 3 (locations 4, 7, 13) | | (0.7, 0.8, 1) | lens 0.5, radius 88-100 | 1 (the moon) |
| **Metro City (location 1), The Junction (location 11)** | | | | **-1: no sun** |

- **How SSX 3's night courses turn the sun off:** their painter data sets `SunType` -1, and `cSunHalo_Process`
  returns at once (no sprite, no flares, no depth sample). This round does the same: a course with no sun gets
  `SunType` -1 in both views' records.

## 2. What a course gives the game

The sun of an imported course comes from the first of:
1. **the course's JSON** (`DATA/WORLDS/<ENGINE>.JSON`, FE.md 3): a `"sun"` field (2.1), for custom tracks;
2. **the built-in table** of the 20 imported courses (`kSuns`, pc/tracks/sun.cpp; section 3);
3. **SSX 3's defaults** (the record as location 22 leaves it: 107 / 16, white, full): any other course.

`PcTracksSunLoad` picks it when a course loads (from `PcTracksSkyLoad`: the Track Packs menu, the dev selector,
online races) and logs `[tracks] <ENGINE>: the sun from <source>: ...`. The hook `track_sun` at the top of
`cSunHalo_Process` writes it into render states 6 and 7 each frame (after the painter's update, which resets them),
only while an imported course is loaded. SSX 3's own courses are untouched.

### 2.1 A custom track's JSON

```json
"sun": "none"
"sun": {"yaw": 100, "pitch": 10, "colour": [1, 0.9, 0.8], "intensity": 0.95, "lens": 0.85, "radius": 280, "type": 0}
```

| Field | Meaning |
|---|---|
| `"none"` | no sun and no lens flares (a night or indoor course) |
| `yaw` | degrees, the direction towards the sun around z (world +x = 0, +y = 90) |
| `pitch` | degrees above the horizon; yaw and pitch both 0 mean SSX 3's default, 107 / 16 |
| `colour` | the sprite's colour, 0-1 each (default white) |
| `intensity` | the sprite's alpha (default 1; SSX 3's day courses 0.85-0.95) |
| `lens` | the flares' alpha (default 1; 0: a sun without flares) |
| `radius` | the sprite's size in pixels at 640 x 448 (default 1, which means 320; SSX 3's day suns 270-320) |
| `type` | the sprite's image: 0 the sun, 1 the moon (peak 3's), 2 and 3 SSX 3's other two (default 0) |

- Fields left out take the defaults above. A `sun` that is neither `"none"` nor an object is logged and ignored (the
  table, then SSX 3's defaults); a `type` outside 0-3 is logged and read as 0.
- **The content hash:** the JSON is part of a track's content hash (THUMBNAILS.md 2.1), so a changed `sun` is
  another version of the track online. The imported courses' JSON have no `sun` (their values are built in): their
  converted files, content hashes and boards are unchanged, and the converter's version too.
- **Getting the numbers:** ride the course and open the console: `sun look` turns the view towards the sun,
  `freecam` (round FCAM) flies to where the sky's sun shows, `sun here` puts the sun where the view looks, `sun
  colour`, `intensity`, `lens`, `radius` tune it live, and `sun line` prints the JSON (and the table's line). See 4.

## 3. The 20 courses

### 3.1 No sun (the user's list, 2026-12-14)

SSX Tricky's Merqury City, Tokyo Megaplex, Snowdream, Trick Tutorial (`TRK_MERQUER`, `TRK_MEGAPLE`, `TRK_SNOW`,
`TRK_TRICK`); SSX (2000)'s Snow Dream, Merqury City, Tokyo Megaplex, Pipe Dream, Warm Up (`OG_SNOW`, `OG_MERQUERY`,
`OG_MEGAPLEX`, `OG_PIPE`, `OG_WARMUP`).

### 3.2 The day courses

**The source game's own sun.** Each world has one directional light, its sun: SSX Tricky's `.pbd` light records (0x5C
bytes; type 0 directional, its direction the way the light travels), SSX (2000)'s `.wdf` light records (0x58; type 0,
colour at floats 3-5, direction at 6-8). The sun is the opposite of the direction. Read with scratch scripts from the
user's discs (round SUN; not in the fork).

**The sky's sun.** Panoramas of each sky with no sun drawn (`sun none`), 8 yaws at pitch 25 from the thumbnail camera
raised 200 m, and 18 yaws at pitch 10 on four Tricky courses; for SSX (2000), the sky model's textures sampled over
its triangles too (the brightest texels above the horizon, by direction from the model's origin: the camera).

| Course | the source light: yaw / pitch, colour | the sky | the table: yaw / pitch, colour |
|---|---|---|---|
| TRK_GARI | -0.6 / 56.2, (2.47, 2.24, 2.04) | blue gradient, no sun painted | the light, (1, 0.91, 0.83) |
| TRK_ELYSIUM | -128.2 / 16.6, (2.2, 0.99, 0.33) | dusk; a warm glow low from yaw 140 to 230 | the light, (1, 0.45, 0.15) |
| TRK_MESA | 48.8 / 34.6, (2.23, 0.91, 0.26) | dusk; a warm horizon from 0 to 240, no disc | the light, (1, 0.41, 0.12) |
| TRK_ALOHA | 126.0 / 12.7, (1.99, 2.32, 2.4) | blue, no sun painted | the light, (0.83, 0.97, 1) |
| TRK_ALASKA | 92.6 / 52.5, (2.3, 2.3, 2.3) | pale blue, no sun painted | the light, white |
| TRK_UNTRACK | -128.7 / 51.6, (1.78, 1.8, 1.66) | blue, no sun painted | the light, (0.99, 1, 0.92) |
| TRK_PIPE | 128.8 / 17.5, (2.1, 1.55, 0.16) | black above a band of windows | the light, (1, 0.74, 0.08) |
| OG_ELYSIUM | -128.2 / 16.6, (1.2, 0.455, 0.18) | **a sun's glow at 100 / 10**, (200, 198, 200) | **the sky's: 100 / 10**, white |
| OG_MESA | -132.5 / 28.6, (1.0, 0.505, 0.1) | **its brightest at 24 / 15**, (225, 201, 93) | **the sky's: 24 / 15**, (1, 0.89, 0.41) |
| OG_ALOHA | -123.3 / 25.8, (1.4, 0.787, 0.56) | **the sun's glare on the sea at yaw 82** | **the glare's: 82 / 14**, white |
| OG_UNTRACK | -113.9 / 62.9, white | its brightest haze at yaw -118 | the light, white |

- **The rule** (the brief): the source light where it agrees with the sky, else the sky's. Tricky's skies paint no
  sun disc (their warm glows are broad bands), so all seven keep the light. Three SSX (2000) skies paint the sun far
  from the light (130 to 160 degrees round): the sky wins there; the terrain's baked shading still follows the light.
- **The colour:** the light's, scaled so the largest channel is 1; on the three courses placed by the sky, the sky's
  colour at the sun. Intensity 0.95, lens 0.85, radius 280, type 0 on all eleven: Snow Jam's (1.1).
- The three placed by the sky have their pitch inside the painted band of SSX (2000)'s skies (black above about 20-30
  degrees in the port), so the sun sits in the sky.

## 4. For developers

- **The console** (host/plat/cheats.cpp; CONSOLE.md): `sun show` prints the course, the source, the values, render
  states 6 and 7 and the view's direction (any course). On an imported course: `sun none`, `sun on`, `sun yaw D`,
  `sun pitch D`, `sun dir Y P`, `sun here` (the view's direction: freecam's, else the game camera's), `sun colour R G
  B`, `sun intensity X`, `sun lens X`, `sun radius X`, `sun type N`, `sun reset` (back to the course's setting),
  `sun line` (the table row and the JSON). `sun look [Y P [FOV]]` (any course) holds the thumbnail camera at the game
  camera's eye towards the sun (or Y / P); `sun look off` lets go.
- **The log:** `SSX3_TRACK_SUN_LOG=N` logs render state 6's record every N frames when it changes, with the camera
  (`sun: <course> render state 6: ...`), on any course, SSX 3's own included (how 1.1 was read).
- **Replays and rollback:** untouched. The record is presentation: the state hash covers the riders, the clock and
  the generators (ROLLBACK.md 12.3), a re-simulated frame draws nothing, and the render thread's frames carry no sun
  (RENDERTHREAD.md 5). The hook runs in the render, on the main thread, before the sun is placed.

## 5. Checks (fork 982a710e + the round's commit; Linux host runs, lockstep, the user's discs)

- **The PS2 build:** `elf_check` byte-identical (the plain build's checksum; the hybrid build with our C linked in).
  The hook is a `PC_HOOK` line: nothing on the PS2.
- **Static:** fmt_check 0 SHORT; override_check 0 findings (198 hooks); pun_check 91 283 55 0 1.
- **Host builds:** Linux and win32 link at -O0 and -O2, the server too; the determinism audit OK on both binaries at
  both levels (0 findings); traps 0; ODR within the baselines; ctor_order OK.
- **The classic race:** identical to the accepted reference at -O0 and at -O2 (3,000 race ticks).
- **SSX 3's own courses unchanged:** Snow Jam (day) and Metro City (night), the base binary (b6224162) against the
  round's, the RTC fixed, a frame every 20 to pad frame 1,600: every frame and draw record identical but four intro
  frames (320, 340, 720, 740), which differ between two runs of the base binary as well. `sun look` on Snow Jam
  shows its own sun (160 / 9.1, 0.95 / 0.85 / 280: the painter's).
- **The 20 courses, before and after** (the base binary against the round's; the thumbnail camera's eye raised 200 m,
  towards 107 / 16 and towards the table's sun): before, every course drew the white default sun (on Tricky's
  Merqury City and Trick Tutorial right over the sky's painted moon); after, the nine night and indoor courses draw
  none and the eleven day courses their own sun. The contact sheets are in the round's scratch backup, not in git
  (hard rule 1).
- **The JSON:** a scratch copy of the Tricky pack with `"sun": "none"` on Garibaldi and an object on Aloha: the log
  says `the sun from the track's JSON` for both, Garibaldi draws none, Aloha its pink sun at 30 / 20 (radius 200, lens
  0.5). That copy's content hash differs (2.1), so its races need its own hash.
- **Not run:** net_selftest and track_check (the simulation reads nothing new).

## 6. Open

- The user's look at the eleven day suns, chiefly the three placed by their skies and TRK_PIPE's orange sun above
  black.
- SSX (2000)'s skies are black above their painted band in the port (Untracked's from the riding camera too): the
  sky's top is OG.md's, not this round's.
