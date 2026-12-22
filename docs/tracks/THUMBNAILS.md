<!-- Published copy of the working note tracks/THUMBNAILS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Track thumbnails: the standard and how the game makes them (round TH, 2026-12-14)

Status: current. Base: fork ac32bab6. The pictures of the Track Packs courses in the online track browser and the
Track Packs menu: what SSX 3's own course pictures are, what a pack (the imported courses, a custom track) gives the
game, and how the game turns that into the menus' thumbnails, on the player's PC, from the player's own disc. Hard
rule 1 and its 2026-12-14 exception: only a camera's numbers ship; no picture is in git or in the client download.

## 1. SSX 3's own course pictures (the reference)

- **Where:** `DATA/UI/COURSPIC.BIG`, one member per location (`ARA1.ssh` .. `EBC3.ssh`, 17): a 256 x 256, 8-bit
  palettized SSH (the palette in the GS's CSM1 order), about 66 KB each. The online track browser halves them to
  128 x 128 into the pc/ui atlas (`PcUiCourseThumb`, HUB.md 37.2) and shows them 120 x 120 on 140 x 184 cards.
- **Framing:** a shot from well above the course, behind a stretch of it and looking down it, three-quarters: the
  course and its features (a jump, the pipe, a gap, the grandstands) in the lower half, the course's mountains, city
  or sky in the upper third. No riders, no HUD, no effects in front. Each course's own time of day and colours.
- **The name:** top right, the front end's font (FEFONT.SFN, the menus' typeface), white with a thin dark outline and
  shadow, capitals about 18 / 256 of the side high, their tops 11 down, right-aligned near 241 / 256. A white
  streak (2 px core, a soft glow) runs through the capitals' middle: 40 to 75 long, fading in from the left, ending
  7 before the name, with a stub after the name up to the frame.
- **The frame:** black, baked in, with stepped corners: the picture is the outline (3,10) (110,10) (113,7) (251,7)
  (251,178) (246,188) (246,245) (211,245) (205,251) (3,251) in 256ths (measured: the pixels black in all 17).

## 2. What a pack gives the game

A track's thumbnail comes from one of two sources, named in the track's JSON (`DATA/WORLDS/<ENGINE>.JSON`, FORMAT.md)
as `"thumbnail"`. The camera is preferred: it follows the course's look on every player's machine and costs nothing
to ship.

### 2.1 A thumbnail camera (numbers)

```json
"thumbnail": {"eye": [12345, -6789, 4321], "at": [9876, -5432, 1234], "fov": 55, "world": "race", "snow": 0}
```

| Field | Meaning |
|---|---|
| `eye` | the camera's position, world units (cm), z up |
| `at` | the point at the picture's centre |
| `fov` | the vertical angle in degrees (10-120; every picture shape keeps it, Hor+); default 50 |
| `world` | where it is shot: `race` (`_R`), `freeride` (`_F`), `freestyle` (`_S`); default race, else the first |
| `snow` | 1: the course's snowfall stays in the shot (default 0: hidden, as the riders are) |

- **The safe area:** the thumbnail is the centred square of the camera's view: at 16:9 a square as high as the
  picture. Keep the course's point of interest in the square's lower two thirds and the top right (from 110 / 256
  across, the top 40 / 256) free of anything important: the name goes there. The frame takes 3 to 11 / 256 at the
  edges.
- **Hidden in the shot:** the riders, their shadows, trails and wakes, the riders' effects, the HUD (the game's own
  render toggles, for that frame only), and the snowfall unless `snow` is 1. The course's own effects and its time
  of day stay.
- **Getting the numbers:** ride the course (Track Packs, Free Ride is easiest), open the console and use `thumbcam`
  (section 5): `thumbcam from` takes the game camera, `move`, `turn`, `fov` place it, `thumbcam shot` renders the
  thumbnail and shows it for six seconds, `thumbcam save` keeps it (the save folder's `thumbcams.txt`) and prints the
  line for the JSON (and for the built-in table).
- **The content hash:** the JSON is part of a track's content hash (pc/net/track.h: the JSON, the picture and the
  worlds), so a changed `thumbnail` is another version of the track online (its boards). Set it before publishing.

### 2.2 The author's own picture

```json
"thumbnail": {"image": "MYTRACK_THUMB.PNG"}
```

- **The file:** beside the JSON in `DATA/WORLDS/`; PNG, 8 bits a channel, not interlaced (grey, RGB, RGBA; alpha is
  ignored), at least 256 x 256, at most 8192 on a side. Square is best; another shape gives its centred square.
- **What it shows:** the course as section 1 frames it, raw: **no frame, name or line**: the game adds them, so
  every course's card matches. The same safe area as 2.1.
- **Not hashed:** the picture file is not one of the content hash's files; the JSON naming it is.
- **Rule 1:** a picture an author makes of their own track is theirs; a picture of a retail course (a screenshot,
  an extracted texture) never goes in a pack: the imported courses use cameras.

### 2.3 The 20 imported courses

Their cameras are built into the game (`pc/tracks/thumbs.cpp`, `kCameras`; section 6), not written into their
converted JSON: the converted files, their content hashes, the boards and the converter's version stay as they are,
and an existing install gets its thumbnails without converting again. Order of precedence for a course: the
developer's own (`thumbcams.txt`), the track's JSON, the built-in table.

## 3. How the game makes a thumbnail (one path for both sources)

1. **The source picture:** the camera's view rendered by the game (the D3D11 back end's frame target after the
   display multiplier, before pc/ui, the console and the overlays: `GfxCaptureRequest` / `GfxCaptureTake`,
   host/gfx/framedump.h; the software back end's 640 x 448 frame on Linux), or the author's PNG decoded.
2. **The square:** its centred square, area-averaged down to 256 x 256 (a 1080-high capture: about 4 x 4 pixels a
   texel, so the edges are smooth with no extra anti-aliasing).
3. **The frame:** black outside section 1's outline (2 x 2 samples a pixel on the slants).
4. **The name and the line:** the track's title (its JSON's `title`) in the front end's font, rasterized from the
   font's atlas as the renderer decoded it, at section 1's size and place; a long name shrinks to 222 / 256 wide.
5. **The files:** `<pack folder>/THUMBS/<ENGINE>.PNG` (RGB, stored deflate) and `<ENGINE>.TXT`: the format, the
   source (the camera's numbers or `image NAME`) and a key of the course's files (its JSON's bytes, its worlds'
   sizes). A thumbnail is **stale** when its .TXT differs from what the course has now (another camera, another
   conversion, a new format): it is made again. The THUMBS folder is outside `DATA/WORLDS`, so the converter's checks,
   the content hash and the mounts never see it, and "Remove courses" deletes it with the pack.
6. **The menus:** the online track browser's pack cards (`PcUiThumbImage`: halved to 128 into one of 32 atlas slots,
   the least recently used reused), the Track Packs menu's panel (a square picture, `PcThumbTexture`), the console's
   preview (the large slot). A course with no thumbnail yet keeps the disc's loading picture in the Track Packs panel
   and the browser's empty box. **Round LU (fork issue #77; online/HUB.md 48.3):** the online lobby's race card,
   Match found, the loading screen and the results on the way back show a pack course's thumbnail whole (the large
   slot, `PcHubUiCoursePicture`), else their empty box. **Round HUI (fork issue #84; online/HUB.md 49.2):** the
   hub's leaderboards (the Records tab's list of boards) show a Track Packs board's course by its engine
   (`PcUiThumbImage`, halved, as the browser's cards); they asked for location 22's picture, which SSX 3 has not.

## 4. When the game makes them: the thumbnails' run

- **Who starts it (round AV2, 2026-12-21; docs/port/ANTIVIRUS.md 7):** the SSX3+ launcher alone, `ssx3.exe
  --thumbs-run` (below): after its conversions, at a start with nothing to convert whenever a picture may be stale or
  missing (launcher/DESIGN.md 1.2: the key of the game's id, the packs' manifests and the courses with no picture
  files, against launcher.ini's `pictures_for` from the last run that made them all), and from Settings > Games >
  Advanced's Make now. The game no longer starts it (that was the only child process a release started: CreateProcessW, pipes, a
  job object). A course with no current thumbnail shows what it showed before one came (section 3, item 6) until the
  launcher's next start makes it; a game started without the launcher makes none (`ssx3.exe --thumbs-run` by hand, or
  `SSX3_THUMBS=stale` with `SSX3_DEBUGFE=1`, does). *Until AV2* the Track Packs menu, the online track browser and
  (round HUI) the hub's leaderboards started it, each frame (`PcPackmanThumbs`): once at start (the packs change only
  between runs since round TPC), when a mounted course with a camera or a picture had no current thumbnail, the game
  started itself again, hidden: `SSX3_THUMBS=stale`, the debug front end (no title or menus), no sound or movies,
  its own save folder (`<TrackPacks>/thumbrun`: the player's settings, memory cards and sign-in are never touched),
  the same disc and packs (`SSX3_PACKS_DIR`); a developer's frame dumps, pad script and web pictures are not passed
  on (the run's list, now set by `--thumbs-run` itself).
- **What it does:** for each stale course a one-rider race of the camera's world (the descriptor as
  tools/online/track_check.sh writes it; the course's content hash), the camera held from the race's tick 30, 50 frames
  for the stream and the levels of detail, one capture, the files (section 3), the race left; then it exits (0: all
  made). Its lines went to the game's log (`[thumbs] the thumbnails' run: done 3 20 TRK_MESA`); the menus read each
  thumbnail as it came. About 3 seconds a course on Windows (the 20: about a minute); ended after 15 minutes (the
  launcher's limit too). `SSX3_THUMBS_RUN=0` never started it (gone with AV2, as `SSX3_THUMBS_SPAWN`).
- **A conversion or a removal** (round TL, a 0.7.3 hotfix; history since round TPC, below): Update courses, Add from
  disc, Add the rest and Remove courses end the run first and wait for its end (`StopThumbRun`; at most 5 s: 61 ms on
  Windows, 10 ms on Linux): its process has the packs' files open, and Windows refuses to delete them (0.7.3: the
  converter's `place_course` failed with WinError 32, the pack's old courses kept). No run starts while a conversion
  runs; the next one, after it (or at once after a removal), makes the rest.
- **A fresh install:** the converter's end mounts the courses, the menu starts the run, the cards fill in. **An
  existing install** (0.7.x packs): the first visit to either menu makes all 20; nothing is converted again.
- **Round L1B (2026-12-15; since round TPC the launcher converts):** the run is `ssx3.exe --thumbs-run`; the switch
  sets the list above inside the game at its start (pc/tracks/packlock.cpp, before any constructor reads it), names
  `<TrackPacks>/thumbrun` as its save folder and copies the player's disc.ini into it (the disc check reads the save
  folder's; a run the game starts also inherits its SSX3_ISO). The SSX3+ launcher starts it after its conversions,
  hidden, with no window or console, and reads its stdout for the progress: `thumb I N ENGINE` as a course starts,
  `done I N ENGINE`, `failed I N ENGINE WHY`, `finished OK FAILED N`; Play ends it (the menus make the rest later).
  Its pack locks are a reader's (DESIGN.md 1.3), it makes no game mutex, and the launcher never starts it while a
  game of its install runs. Round TL's StopThumbRun went with TPC (the game changes no pack now).

## 5. For developers

- **`thumbcam`** (console; an imported course must be loaded): `thumbcam` prints the game camera (or the held one) and
  the course's thumbnail camera; `from` holds the game camera; `load` the course's own; `set EX EY EZ AX AY AZ [FOV]`;
  `move F R U` (metres: forward along the view, right, up); `turn YAW PITCH` (degrees); `fov DEG`; `far M` (the far
  plane); `snow 0|1`; `world R|F|S` (the world the camera names); `shot [DIR]` (renders the thumbnail into the pack's
  THUMBS folder, previews it; with DIR also the raw picture as DIR/<ENGINE>.png); `save` (thumbcams.txt; prints the
  JSON's and the table's line); `off` (the game's camera again).
- **With the free camera** (round FCAM; `freecam`, CONSOLE.md "The free camera"): ride the imported course offline,
  open the console, `freecam`, close it; fly to the spot (WASD + mouse or the sticks; F / Square freezes the world so
  the riders and crowds hold for the framing; the wheel / d-pad sets the field of view). Enter (pad: Cross / A)
  shoots the thumbnail from that pose and previews it top right (the overlay hides for the shot); Ctrl+S (pad: Triangle
  / Y) saves the camera to thumbcams.txt, as `thumbcam save`. While it is on, `thumbcam` (show, `from`, `save`) takes
  the free camera's pose, so `thumbcam move` / `turn` / `fov` can finish it from there. On SSX 3's own courses the
  preview and save say `Thumbnails need an imported course (Track Packs)`.
- **`SSX3_THUMBS=stale|all|ENGINE[,ENGINE...]`** runs the thumbnails' run in this process (with `SSX3_DEBUGFE=1`);
  **`SSX3_THUMBS_WEB=DIR`** also writes each raw picture, 16:9 at 1280 x 720 from a 16:9 window: the website's.
  **`SSX3_THUMBS_SURVEY="TICK,..;B U P F/.."`** (with `SSX3_TRACK_AUTOPILOT=1`) shoots candidate cameras along each
  course from the riding camera, for picking (thumbs.cpp).
  *`SSX3_THUMBS_SPAWN=1`* (tests) started the menus' background run without opening either menu (gone with round AV2:
  the game starts no run).
- **The website's pictures** (rule 1's 2026-12-14 exception): the same cameras, raw (no frame or name), made on the
  developer's machine from their discs; served from the box, never in git, never in the client download.
  *The website's set (round WLB, 2026-12-15; WEB.md 6.9):* `SSX3_THUMBS_WEB=DIR` gives the packs' 20 as
  `DIR/<ENGINE>.png`; SSX 3's own 20 are named `ssx3-<slug>.png` (the site's slug: "Crow's Nest" is
  `ssx3-crows-nest.png`, "R&B" `ssx3-r-and-b.png`). Then `python -I web/tools/shots.py DIR --out SET` (Pillow with
  WebP: the workspace's `tools/.venv-clang`) writes `<game>-<slug>-<480|960|1280>.webp` and SHA256SUMS into SET,
  outside the fork (it refuses a folder git doesn't ignore); `--root ROOT` also lays it out as the box does, for a
  local run (`Site__ShotsPath=ROOT`). The box takes SET with `sudo ssx3-ops web shots-add` (OPS.md (private notes) 16.2). The 40
  pictures of 2026-12-14 (review/lbd/shared/thumbs): about 7 MB of WebP.

## 6. The cameras of the imported courses

The developer framed all 20 with the free camera (`freecam`, its Ctrl+S: the save folder's `thumbcams.txt`) on
2026-12-14; they replaced round TH's first set (picked from `SSX3_THUMBS_SURVEY`'s candidate shots; in git history).
World: R race (`_R`), F Free Ride (`_F`), S Slopestyle. All: far plane the course's own, snow hidden. A changed
camera makes that course's thumbnail stale, so every install makes it again at its next start (sections 3 and 4).

| Course | Eye | At | FOV | World |
|---|---|---|---|---|
| TRK_GARI | 66899, 140199, -134785 | 66687, 141037, -135289 | 55.3 | R |
| TRK_SNOW | 43295, -596, -52024 | 44194, -912, -52328 | 60.3 | R |
| TRK_ELYSIUM | 102576, 28249, -69718 | 103430, 27887, -70091 | 60.3 | R |
| TRK_MESA | 57682, 60954, -89316 | 56863, 61025, -89886 | 60.3 | R |
| TRK_MERQUER | -30095, 234746, -150835 | -29213, 235042, -151203 | 60.3 | R |
| TRK_MEGAPLE | -13277, -23263, -36306 | -12770, -22494, -36697 | 60.3 | R |
| TRK_ALOHA | 14547, -22794, 30846 | 14765, -21854, 31108 | 60.3 | R |
| TRK_ALASKA | 75657, 161454, -141140 | 76316, 160925, -141675 | 60.3 | R |
| TRK_UNTRACK | 60506, 9503, -49172 | 59797, 10086, -48776 | 60.3 | F |
| TRK_PIPE | 6674, 18532, 1076 | 6075, 19322, 939 | 70.3 | S |
| TRK_TRICK | -1570, 30788, -25332 | -1336, 30045, -24705 | 60.3 | F |
| OG_WARMUP | -2214, -187162, -19132 | -1828, -186379, -19620 | 70.3 | F |
| OG_SNOW | 44367, 5361, -47706 | 44903, 4571, -48001 | 60.3 | R |
| OG_ELYSIUM | 44963, 138312, -177692 | 44606, 139118, -178165 | 60.3 | R |
| OG_MESA | 36540, 13561, -17923 | 37210, 12882, -18223 | 60.3 | R |
| OG_MERQUERY | 2162, 4253, 2599 | 1526, 4835, 2093 | 60.3 | R |
| OG_MEGAPLEX | -7691, -14182, -40855 | -6858, -13865, -41308 | 70.3 | R |
| OG_PIPE | 3902, 96854, -47931 | 3590, 97710, -48343 | 60.3 | S |
| OG_ALOHA | -15876, 5634, -12438 | -15658, 6500, -12888 | 60.3 | R |
| OG_UNTRACK | -32705, -49662, 45652 | -31856, -49331, 45239 | 60.3 | F |

## 7. Open

- The Track Packs event menu from the browser's card grid: mockups only (round TH; the user's approval first).
- Linux players' runs use the software back end (640 x 448: the square is 448, softer than Windows').
