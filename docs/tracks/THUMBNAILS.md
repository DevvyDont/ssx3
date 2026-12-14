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
   and the browser's empty box.

## 4. When the game makes them: the thumbnails' run

- **Who starts it:** the Track Packs menu and the online track browser, each frame (`PcPackmanThumbs`): once after
  the packs change (start, a conversion's end), when a mounted course with a camera or a picture has no current
  thumbnail, the game starts itself again, hidden: `SSX3_THUMBS=stale`, the debug front end (no title or menus), no
  sound or movies, its own save folder (`<TrackPacks>/thumbrun`: the player's settings, memory cards and sign-in are
  never touched), the same disc and packs (`SSX3_PACKS_DIR`); a developer's frame dumps, pad script and web
  pictures are not passed on.
- **What it does:** for each stale course a one-rider race of the camera's world (the descriptor as
  tools/online/track_check.sh writes it; the course's content hash), the camera held from the race's tick 30, 50 frames
  for the stream and the levels of detail, one capture, the files (section 3), the race left; then it exits (0: all
  made). Its lines go to the game's log (`[thumbs] the thumbnails' run: done 3 20 TRK_MESA`); the menus read each
  thumbnail as it comes. About 3 seconds a course on Windows (the 20: about a minute); ended after 15 minutes.
  `SSX3_THUMBS_RUN=0` never starts it.
- **A conversion or a removal** (round TL, a 0.7.3 hotfix): Update courses, Add from disc, Add the rest and Remove
  courses end the run first and wait for its end (`StopThumbRun`; at most 5 s, 10 ms on Linux; Windows not measured yet): its process has the
  packs' files open, and Windows refuses to delete them (0.7.3: the converter's `place_course` failed with WinError
  32, the pack's old courses kept). No run starts while a conversion runs; the next one, after it (or at once after a
  removal), makes the rest.
- **A fresh install:** the converter's end mounts the courses, the menu starts the run, the cards fill in. **An
  existing install** (0.7.x packs): the first visit to either menu makes all 20; nothing is converted again.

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
  **`SSX3_THUMBS_SPAWN=1`** (tests) starts the menus' background run (section 4) without opening either menu.
- **The website's pictures** (rule 1's 2026-12-14 exception): the same cameras, raw (no frame or name), made on the
  developer's machine from their discs; served from the box, never in git, never in the client download.

## 6. The cameras of the imported courses

Picked from candidate shots along each course (`SSX3_THUMBS_SURVEY`, round TH), shot at 1920 x 1080 on the
D3D11 back end. World: R race (`_R`), F Free Ride (`_F`). All: far plane the course's own, snow hidden.

| Course | Eye | At | FOV | World | The shot |
|---|---|---|---|---|---|
| TRK_GARI | 1006, -11723, 8022 | -391, -800, 1976 | 55 | R | the start: the grandstand and the gate, the peak behind |
| TRK_SNOW | -968, -68309, 10156 | -101, -64415, 7918 | 60 | R | down the start chute between the floodlights, night |
| TRK_ELYSIUM | -425, -10349, 20724 | -143, -3415, 14823 | 55 | R | down the start between the stands, the evening sky |
| TRK_MESA | -293, 6534, 1835 | 281, 13856, -1981 | 65 | R | the two JUMP boards, the mesa behind |
| TRK_MERQUER | 180, -23324, 21143 | 180, -19334, 18925 | 60 | R | down the start into the towers |
| TRK_MEGAPLE | -23300, -12036, -31229 | -12550, -18793, -39334 | 55 | R | the arena's tiers over the course |
| TRK_ALOHA | 1153, 10520, 62528 | -7424, 2338, 54625 | 55 | R | the ice wave and the sea |
| TRK_ALASKA | -19459, 3212, 10359 | -18108, 5305, 9053 | 65 | R | the ice gorge under the boards |
| TRK_UNTRACK | 5676, -16430, 36719 | 5314, -9450, 31101 | 55 | R | the helicopter over the peaks |
| TRK_PIPE | 1132, 6964, 5809 | -4145, 11219, -2514 | 60 | R | the pipe's bends from above |
| TRK_TRICK | 1170, 11243, -5831 | 1645, 20438, -9372 | 60 | R | the JUMP boards and the lights, night |
| OG_WARMUP | -14, -242217, 5246 | -25, -234693, 1658 | 60 | F | the hall's start |
| OG_SNOW | 313, 5575, -24241 | 2, 13642, -28723 | 60 | R | down the lit course, night |
| OG_ELYSIUM | -563, 4098, -907 | -172, 12246, -3803 | 65 | R | the start between the banners |
| OG_MESA | -472, 7388, 1656 | -110, 14987, -1272 | 65 | R | the start ramp in the canyon |
| OG_MERQUERY | 5804, -14850, 23136 | -1177, -15200, 17517 | 55 | R | down into the streets |
| OG_MEGAPLEX | -12270, -20593, -32842 | -6617, -16486, -38503 | 55 | R | the start and the pink ramp |
| OG_PIPE | -58, -5600, 8813 | -276, 434, 6054 | 65 | F | the pipe's lit tower |
| OG_ALOHA | -553, -4583, 61278 | -553, -2093, 59965 | 65 | R | the stands over the ice course |
| OG_UNTRACK | -30531, -107662, 90641 | -31620, -102745, 81169 | 65 | F | the helicopter on the snow, looking down |

## 7. Open

- The Track Packs event menu from the browser's card grid: mockups only (round TH; the user's approval first).
- Linux players' runs use the software back end (640 x 448: the square is 448, softer than Windows').
