<!-- Published copy of the working note tracks/FE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Track import FE: the Track Packs menu (round FE2)

The player's way into imported tracks, after the user's design (FE_PROPOSAL.md (private notes) §7, D6 in PLAN.md). Host build only:
the PS2 build gains three `PC_HOOK` lines that compile to nothing there. Base: fork 15d08d58 (2026-12-05).

## 1. The screens

- **Select Peak** (`cUITemplate_MAP`, style 0, single player and Multi Play; not the online challenge path,
  `cFEStateNet_fePath == 1`). A 4th row, "Track Packs", under Peak 1. It is the map's spare "Mountain" row (item 3 of
  `SP_PeakList`, hidden by retail at style 0), shown and named by hook `track_packs_row`. With it focused the help line
  reads "Imported tracks: SSX (2000), SSX Tricky and custom." (it fits at 4:3 and 16:9); the right panel keeps the
  map's mountain picture (open item 5).
- **Since round FE3 (section 7) the two screens below are one pc/ui card grid;** this list is their history (rounds
  FE2-TP), and the route (section 2), the registry, the modes and the hooks stay as written.
- **Screen 1, track select** (`cPCStateTrackPacks`, pc/fe/trackpacks.cpp, a `cPCStateTabbedMenu` page on the game's
  "11my_rules" screen, state id 20 as My Rules):
  - L1 / R1 tabs "SSX 2000", "Tricky", "Custom" (wrapping), the current one highlighted; it opens on the first pack
    with tracks.
  - The tab's tracks on the left, in the pack's order; the focus bar ends at the dashed divider.
  - Right of the divider, the focused track's modes, greyed: a peek, never focusable.
  - The info panel: the picture in an orange frame, the name in the bar's orange, the description (word-wrapped to
    4 lines, "..." after) and the mode list ("- Race") in the help line's dark text.
  - **Round TH (THUMBNAILS.md):** the picture is the course's thumbnail when it has one (a square as high as the
    disc's picture, centred, its frame and name baked in, made on the player's PC from their disc); else the disc's
    loading picture as before. The menu started
    the thumbnails' run when a mounted course had none (THUMBNAILS.md section 4) and showed each as it came; since
    round AV2 the SSX3+ launcher alone runs it, before the game starts.
  - An empty tab shows "No tracks yet" and a help line: "SSX (2000) tracks appear here once imported from your
    disc.", "SSX Tricky tracks appear here once imported from your disc.", "Custom tracks appear here once compiled
    and mounted." (round T7G: one per pack).
  - **Round TPC (2026-12-15, fork issue #87; PACKAGING.md 8): selection only.** The rows below went with round TP's
    management; the SSX3+ launcher adds, updates and removes the packs. An empty pack tab says "Open the SSX3+
    launcher to add or update Track Packs."; an installed pack that needs the launcher (another converter version,
    or courses missing) gets a note at the sheet's foot (section 7). Round TP's rows, for the record:
  - **Round TP (PACKAGING.md):** when the converter ships beside the game (the release; not with `SSX3_MOUNTS`), the
    SSX 2000 and Tricky tabs end with the pack's action rows: "Add from disc" (an image remembered, or found beside
    the SSX 3 image), "Choose disc..." (the file dialog), "Adding 3/11" while it converts (Cross cancels), "Update
    courses" (another converter version), "Add the rest" (some courses missing), "Remove courses" (Cross twice:
    "Really remove?"), and "Looking..." / "Waiting..." (not selectable). Labels stay within about 14 characters (the
    focus bar). The info panel shows the pack's last outcome or problem, else what the focused row does; the help line
    says it in short, or the converter log's path after a failure. The page polls the manager each frame and fills
    the rows again when anything changed, so converted courses appear at once.
- **Screen 2, mode select** (the same page, step 2): the left column holds the chosen track only; the modes are active,
  the focus bar on them from the divider. Modes the port cannot start yet stay focusable but greyed, with the reason
  as the help line and no Select prompt (as the map's locked peaks); Cross on one plays the error sound.
- **Back:** step 2 -> step 1 (the same track focused); step 1 -> Select Peak (the map's own `getPrevState(20)`, focus on
  Peak 1); My Rules / Bragging Rights -> step 2 of the same track and mode (hook `track_packs_back`; the pick is
  dropped, location 22 left).
- **Sounds and prompts** are the game's: kMenuSelect, kMenuCancel, kMenuError, kMenuNavHorizontal; the Select /
  Previous legend; pad and keyboard through the game's input.

## 2. The route

| Step | What runs |
|---|---|
| Select Peak row | `track_packs_row` in `cUITemplate_MAP::setupPeakInfo` (after it hides the row) and `setupLayout`'s Select Peak case: un-static, show, name the row; its help while focused |
| Cross on the row | `track_packs_select` first in `cFEStateEventSelect::onWidgetEvent`: on kONNEXT for the row (map state 0, style 0, not online) it runs the map's own exit (the transition's `handleEvent(1, 0)`, "TransitionOut", push) to the browser and returns handled |
| Cross on a mode | `PcPacksStart` (pc/tracks/packs.cpp): location index 0 (Snow Jam, the host) and BAM as the map's accept, `setGameMode` / `setGameEvent` / `submit`, the world's reset volumes (`PcTracksRaceLoad`), then `PcTracksEnter` repoints the race to location 22 with the mode's world `<engine>_R` / `_F` / `_S` |
| Next state | Race: the map's next state (`cFECustom::getNextState` as state 19): My Rules (game paths 0 / 1) or Bragging Rights (2), then the retail flow to loading. Free Ride: My Rules has no free-ride rule list (`cFEStateRuleSelect::onCreateScreen`: race, slopestyle, big air, superpipe, rival only; event 12 left it null and it faulted), so the page takes My Rules' own accept, `getNextState` as state 20, which sets the loading module |
| Back from My Rules | `track_packs_back` in `cFEStateRuleSelect` / `cFEStateBraggingRights` kONPREV: while a pick is active, the browser at step 2 replaces the map state retail built |
| Next front end | `fe_start` leaves location 22 (location.cpp); `PcPacksPicked` forgets the pick (`PcPacksEnded` keeps it once). After a free ride's or a Freestyle's Quit, `track_packs_return` (`cRealFE::loadStartState`'s title case) opens the browser on that track's modes, that mode focused (rounds FR1, T5F; FREERIDE.md, FREESTYLE.md), and first sets player 1's controller mask as the lodge does after a game (T5F3: the title's Press Start is skipped, and a retail state built with mask 0, My Rules, takes no pads; FREESTYLE.md 7.1); after a race, the title as before |

The dev selector (`SSX3_DEV_TRACK`, T0.md §3) is untouched: it acts only when the race is still at location 0 at
`game_start`, and a pick has moved it to 22, so a menu pick wins and a retail Snow Jam event still gets the dev track.

## 3. The registry and the files of a track

`PcPacksScan` (once, on the first browser) lists every `/DATA/WORLDS/*.JSON` the mounts serve
(`PlatOverlayPathAt`, new in host/plat/overlay) and reads each with `PlatOverlayReadPath`:

```
{"pack": "tricky", "order": 7, "engine": "TRK_PIPE", "title": "Pipedream", "description": "...",
 "modes": ["race", "freestyle", "freeride"], "row": "0/44/-1", "picture": "/DATA/WORLDS/TRK_PIPE.SSH"}
```

- `pack`: "ssx", "tricky", else Custom. `order`: the place in the pack (then the title). `engine`: the worlds' stem
  (default: the file's name). `row`: the map row, as `SSX3_DEV_TRACK_ROW` (default: the host event's).
- `modes`: "race", "freestyle", "bigair", "rival", "freeride". A mode is listed when the JSON names it; it can start
  when its world is mounted (`<engine>_R.BIG` race / rival, `_F` free ride, `_S` freestyle / big air) and the port
  runs it.
- `picture`: an SSH in the mount (the front end's picture loader: 8-bit, at most 68,000 bytes, as SSX 3's map
  pictures). `description`: ASCII, at most 199 bytes.
- `sun` (round SUN): the course's sun, `"none"` or an object (SUN.md 2.1). `thumbnail`: THUMBNAILS.md 2.
- A malformed file is logged and skipped; at most 64 tracks.

**How a pack is added.** tools/port/play.sh's track block runs tools/port/track_fe.py for each converted Tricky course:
it writes `builds/x/tracks/<code>/mount/DATA/WORLDS/TRK_<CODE>.JSON` (gitignored, beside the worlds) from the IR
manifest (title, modes) and report_F.json (row), in Tricky's course order. With `SSX3_TRICKY_ISO` set it also takes,
from the user's disc (tools/tracks' disc reader and RefPack decoder, read only):

- the description: Tricky's own course text, DATA/LANG/AMERICAN.LOC (the ten course strings from "Garibaldi is ...",
  plus Trick Tutorial's "Practice all the tricks ..."); else a neutral line;
- the picture: the course's loading picture, DATA/TEXTURES/PS2LOAD.BIG (a C0FB archive) `ldtrack<name>.ssh`, RefPack,
  a 256x256 8-bit SSH of 66,768 bytes; its palette is reordered into the GS's CSM1 order SSX 3's pictures keep (plain
  order shows scrambled colours). Trick Tutorial has none (no frame, no picture).

play.sh's launcher list gains `ssx3.bat`, all the converted tracks' mounts at once (the menu needs them together).
Custom packs need only the same JSON beside their worlds.

**SSX (2000)** (round T7G, OG.md 18.1): play.sh converts the nine courses from the user's image (SSX3_OG_ISO, default
`builds/SSX (USA).bin`) into `builds/x/tracks/og_<code>/` and runs `track_fe.py DIR CODE ORDER --og IMAGE`, which
writes `OG_<CODE>.JSON` ("pack": "ssx", "engine": "OG_<CODE>") and `OG_<CODE>.SSH`:

- the modes SSX (2000)'s own track select screen offers (the OG importer's `offers`: the executable's left-out masks);
  Showoff is Slopestyle (its `_S` world takes OG's clock), OG's Warm Up mode is Free Ride;
- the course's own description (AMERICAN.LOC's course blocks; Warm Up: its loading tip);
- its loading picture (DATA/TEXTURES, 512 x 512) halved to the 256 x 256 the picture buffer holds, palette in CSM1;
- `"unbuilt"`: a listed mode's world the compiler refused (Tokyo Megaplex's Slopestyle: 8 checkpoints over 6) gets this
  help line instead of "Its world is not built" (packs.cpp).

The order is OG's: Warm Up (its first mode), then its track select list (Snow Dream, Elysium Alps, Mesa Blanca,
Merquery City, Tokyo Megaplex, Pipe Dream, Aloha Ice Jam, Untracked).

## 4. Modes

| Mode | World | Game mode / event | In the port | Why |
|---|---|---|---|---|
| Race | `_R` | 0 / 0 | starts | the race path the T0-T5 rounds run |
| Freestyle | `_S` | 1 / 1 (Untracked: 6 / 5) | starts | since round T5F (FREESTYLE.md): solo slopestyle through My Rules' slopestyle page, Showoff's clock, time gates as checkpoints, the gems, Megaplex's laps; results with the rider alone. Round T5F4 (FREESTYLE.md 8): the medal by points from Tricky's thresholds, the bests in pc/freestyle.txt, the pre-event's goal and clock; a course with no Showoff clock (Untracked) runs SSX 3's Happiness Jam (game mode 6, event 5: 1v1 against Mac, 300 s, retail's screens) |
| Big Air | `_S` | 2 / 3 | starts | since round BC1 (online/MODES_ONLINE.md 29.4): alone, SSX 3's 60 s Big Air clock, the best score kept; no opponent, goal or medal (no data for them) |
| Rival Challenge (`kT_TITLERivalChallenge`) | `_R` | 5 / 4 | starts | since round BC1: SSX 3's rival race (`cGMRivalTimeHandler`) against Mac (Griff when the player rides Mac), retail's rules page, pre-event, results and gold for a win; on both Untracked it reads "Backcountry Race" |
| Free Ride | `_F` | 4 / 12 | starts | free ride through 22 (T0C); the menu skips My Rules (§2). A standalone event since FR1 (FREERIDE.md): the points challenge's HUD, finish overlay and results (time, points, Restart, Quit), the single events' pause menu, the race music past its intro, Quit back to Track Packs |

**Tricky's per-course mode list.** The tracks list the manifest's modes (race, freestyle, freeride for every course).
No per-course table of modes was found in Tricky's ELF (SLUS_203.26, read only):

- the course table (0x332F28, 13 records of 28 bytes: id, name, upper-case name, a time in 1/100 s, file code twice,
  5) has no mode field; the time is 0 for Untracked and Trick Tutorial;
- the mode names (PRACTICE_KNOCKDOWN, PRACTICE_FREERIDE, PRACTICE_RACE, PRACTICE_SHOWOFF, CIRCUIT_RACE,
  CIRCUIT_SHOWOFF, LESSON, PRACTICE_TIMEDRACE at 0x3AE5E8) are an enum's strings;
- the front end's one course list (0x3AF8D0, beside "f3drraceMnu" and "f3drShowoffMnu"): 0 1 2 3 4 8 5 11 7 6, all
  but Big Air Dome and Trick Tutorial, the same for the race and showoff menus;
- no DATA/CONFIG file lists courses.

So the availability is code, not data. **The user's list (2026-12-05)** is the pack's data instead
(tools/port/track_fe.py COURSE_MODES). In Tricky every course offers race, freestyle (Showoff) and free ride, except
Untracked (free ride only), Pipedream (freestyle and free ride) and Trick Tutorial (a tutorial). In SSX 3:

| Course | Modes |
|---|---|
| every other course | Race, Freestyle, Free Ride |
| Untracked | Freestyle, Rival Challenge (the 1v1 race; the user calls it "showdown"), Free Ride |
| Pipedream | Freestyle, Rival Challenge, Free Ride |
| Trick Tutorial | Big Air, Free Ride |

The 1v1 race keeps SSX 3's own text, "Rival Challenge" (`kT_TITLERivalChallenge`).

**Round BC1 (the user, 2026-12-22):** both games' Untracked are backcountry courses and Trick Tutorial a Big Air course
(pc/tracks/packs.cpp `kCourseKinds`, `PcPacksCourseKind`; online/MODES_ONLINE.md 29). In the menu both Untracked stand
under a **Backcountry** heading, their modes named "Backcountry Jam", "Backcountry Race" and "Free Ride"
(`PcPacksTrackModeLabel`), Trick Tutorial under Big Air; the Mode filter keeps the modes' own names (Slopestyle finds
Untracked's Jam, Rival Challenge its Race). SSX (2000)'s Untracked has the three modes too (OG.md 37). A quit Big Air
comes back to this menu as a Slopestyle does; a rival race leaves to the title, as a race.

## 5. Checks (round FE2, win32 -O2, hidden, lockstep, 2026-12-05)

Builds at fork 622339d4 + FE2 (win32 and Linux, -O2). Mounts: the 11 converted Tricky courses plus their JSON /
SSH (Tricky's text and pictures from the user's disc). Frames for the user: review/fe2/ (gitignored).

| Check | Result |
|---|---|
| Race from the menu, 3 worlds (Garibaldi, Snowdream, Elysium Alps) | picked, My Rules, loading, the race rides (6 riders); no fault |
| Free Ride from the menu, the same 3 worlds | picked, loading (My Rules skipped), free ride on `_F`; no fault. Before the skip, My Rules faulted on event 12 (null rule list) |
| Multi Play (pad 2 connected) | the row on Select Peak, the menu, Garibaldi Race, Bragging Rights (both players' Continue), the split-screen race |
| Back from each screen | step 2 -> step 1; step 1 -> Select Peak (Peak 1 focused, retail's Select Mode follows); My Rules -> step 2 (the pick dropped) |
| Tabs | L1 / R1 wrap over SSX 2000 / Tricky / Custom; the empty tabs show "No tracks yet" and their help |
| 4:3 and 16:9 | Select Peak's help line and both screens fit (frames 01, 03, 03b) |
| FE soak (17 cycles: open, tabs, step 2, a disabled mode, Race, My Rules, back x3; 61,200 pad frames, 17 min) | no fault, no race started, 18 opens, 17 picks dropped |
| Retail route, no mounts (Peak 1 > Race > Snow Jam) | the race loads and runs as before |
| Dev selector (`SSX3_DEV_TRACK=TRK_GARI`, `_ROW=0/44/-1`, retail Snow Jam race) | the race loads TRK_GARI_R and rides; no pick involved. Without `_ROW` it stopped at 43% loading (Snow Jam's own row, 3 sections, on a one-section world): T0 / T5B's area, not checked further |
| classic_check (Linux) | identical: 3,000 race ticks, up to 6 riders each |
| trap_check (both), odr_check (both), cc_check, override_check, determinism audit (both) | 0 / 0 new / 0 fatal / 0 findings (43 hooks) / 0 findings |
| elf_check (fork 622339d4 + the patch, scratch copy) | asm-only build checksum OK; hybrid build byte-identical |

## 6. Open items

1. **Tricky's per-course modes** (§4): no table; every course lists race, freestyle and free ride. The user's checks
   (Trick Tutorial: its lesson only; Pipedream: Freestyle and the 1v1 race) need either a rule from the user, written
   into track_fe.py's modes, or more reverse engineering of Tricky's front end code.
2. ~~**Freestyle, Big Air, Rival Challenge** are listed and disabled until their events run on imported worlds.~~
   Freestyle since round T5F, Big Air and the Rival Challenge since round BC1.
3. **Free Ride skips My Rules**, and Bragging Rights in Multi Play (no rules exist for it). Its end, HUD and music:
   FREERIDE.md (round FR1); its open items there.
4. **Select Peak's picture** stays the mountain while Track Packs is focused. A course picture there needs a picture
   loader slot held for the map's lifetime (5 slots, shared by every screen) and the map's `onUpdate` shows the peak
   outlines over its picture every frame: a hook in `onUpdate` and slot ownership, not a cheap change.
5. **Text** is English only, as on every PC page; the game's other languages are not covered.
6. **Packs**: Custom is empty until its importer writes the JSON (SSX (2000) since round T7G). An empty tab's help
   line names its own pack (round T7G: an empty Tricky tab showed the SSX (2000) line). Trick Tutorial has no picture
   (Tricky has none). Descriptions longer than 4 panel lines end in "...".
7. **Back to Select Peak** focuses Peak 1 (retail's default), not the Track Packs row.
8. **A Track Packs event menu from the online browser's card grid** (HUB.md 37.2): built in round FE3 (section 7)
   from round TH's mockups, which the user approved.

## 7. The card grid (round FE3, 2026-12-14)

The menu of sections 1-2 rebuilt as the mockups of round TH (THUMBNAILS.md 7, the user's pick) with the online track
browser's pieces. Same state (`cPCStateTrackPacks`, a `cFEState` now: the "11my_rules" screen as the backdrop, its
objects hidden but the art, as the hub's pc/ui screens do), the same route, hooks, event setup, riders and rules.

- **The shared pieces** moved out of pc/hub/hublobby.cpp into **pc/ui/uibrowser.h / .cpp** (HUB.md 37): the grid's
  layout (`PcUiGridLayout`: groups side by side while a whole group fits, a wide group wraps), its scroll window,
  headings, "more above / below" hints and focus follow; the card (`PcUiCardDraw`), the `< value >` filter
  (`PcUiFilter`), the L1 / R1 tab strip (`PcUiTabs`) and the mode pop-out (`PcUiPopOutBegin` / `PcUiPopOutRow`).
  The online browser draws the same frames as before (section 7.3).
- **Layout** (the 1080-high canvas): the sheet 112-948, 1180 wide under 1600 (4:3), 1400 under 2200 (16:9), 1860 at
  21:9 (the approved mockup; the online browser stays 1400); centred, the backdrop dimmed. Title "Track Packs", tabs
  L1 SSX Tricky / SSX (2000) / Custom R1 (the shoulder buttons or a click), the Mode and Riders filters, the cards
  under their headings, the pack bar at the foot when the pack has actions, the help line and the prompts below.
- **Cards** (140 x 184): the course's thumbnail (THUMBNAILS.md), else the disc's loading picture (new
  `PcUiPackPicture`, pc/ui/uiassets.cpp: the course's SHPS picture halved into a free atlas slot, once), else an
  empty box; the name shrunk to fit; "N modes", or the filtered mode's name. The online browser keeps its empty box
  for a course without a thumbnail (`PcUiThumbImage` answers thumbnails only).
- **Groups:** a card sits under its first mode that the filters show (Race, Slopestyle, Big Air, Rival Challenge,
  Free Ride, in that order). So Trick Tutorial is under Big Air and SSX (2000)'s Warm Up and Untracked under Free
  Ride (the mockup simplified them), and under "With AI" Tricky's Untracked and Pipedream move to Rival Challenge.
- **Filters** (left / right; both All as the menu opens; hidden on a tab with no courses): **Mode** All / Race /
  Slopestyle / Big Air / Rival Challenge / Free Ride lists only the courses with that mode, and a pick plays it at
  once. **Riders** All / With AI (Race, Rival Challenge) / Alone (Slopestyle, Big Air, Free Ride) lists only those
  modes. The Riders split is the port's mode table, not a reading of each course: Tricky's Untracked Slopestyle runs
  the Happiness Jam against Mac (one AI rider) and counts as Alone.
- **Pick:** Cross on a card opens the pop-out of its modes (those the Riders filter shows; the ones the port cannot
  start greyed with the reason, the error sound on Cross), its title the course and "Group - Pack"; or, with a Mode
  filter, starts that mode at once. Starting is round FE2's code: My Rules (Race), Bragging Rights (Multi Play), the
  loading screen for Free Ride. Back from My Rules reopens the menu on that course's pop-out, the mode focused.
- **The help line** names the focused course, its game and its modes ("Garibaldi, SSX Tricky: Race, Slopestyle,
  Free Ride."), a pop-out button's mode ("Start Slopestyle on Garibaldi."), a filter's use, or the pack bar's text.
  Prompts: Pick / Back on the grid, Select / Back on the pack bar, Start / Tracks in the pop-out, Back alone on an
  empty tab.
- **The pack's note (round TPC, replacing the pack bar below; PACKAGING.md 8):** on the SSX Tricky and SSX (2000) tabs,
  when the installed pack needs the launcher, one or two amber lines in a box at the sheet's foot, not focusable:
  "These SSX Tricky courses need updating. Open the SSX3+ launcher to add or update Track Packs." (its manifest's
  converter is not release.txt's) or "10 of 11 SSX Tricky courses are here. ..." (courses missing). None for a ready
  pack, nor without release.txt (a development build: only "missing" counts) or with `SSX3_MOUNTS`. An empty pack tab:
  "No SSX Tricky courses yet." and "Open the SSX3+ launcher to add or update Track Packs." (also the help line);
  prompts Back alone. Prompts elsewhere: Pick / Back on the grid, Start / Tracks in the pop-out.
- **The pack bar** (round TP's rows, removed in round TPC; same actions and texts): "Your SSX Tricky courses", the
  pack's outcome or what the focused button does (amber on an error; 3 lines at most, a smaller size down to 15 when
  the 4:3 bar needs it), the buttons on the right: Add from disc, Choose disc..., Adding n/m (Cross cancels; an orange
  progress line along the bar), Update courses, Add the rest, Remove courses (Cross twice: "Really remove?"; moving
  off resets it), Looking... / Waiting... (disabled). The grid refills when the manager's generation changes
  (converted courses appear at the end of a run; a rescan replaces the track pointers, so the menu keeps engine names,
  never pointers).
- **The empty Custom tab** (round TH's bug: it showed the previous course's text): "No custom courses yet." and
  "Custom tracks appear here once compiled and mounted." in the sheet and the help line; no filters, Back only.
  Switching tabs puts the focus on the new tab's first card (else its first pack button).
- **Thumbnails' run:** started from this menu as before (`PcPackmanThumbs` when a course has none); the cards show
  each as it lands (`PcUiThumbReload`). *Round AV2:* no longer: the SSX3+ launcher runs it (THUMBNAILS.md 4).
- **Input:** pad (d-pad / stick, Cross, Triangle, L1 / R1, left / right on a filter), keyboard (the game's mapping)
  and mouse (hover focuses, click picks; the tabs, the filters' arrows, the more-above / below hints scroll).

### 7.1 Checks (round FE3, fork edd5113a + FE3, rebased on 5b8e2731; win32 -O2 D3D11 windowed, hidden)

Packs converted from the user's discs into scratch (both packs, 20 courses), thumbnails made by one
`SSX3_THUMBS=all` run. Frames (window back buffer) in the round's scratch shots, beside the mockups.

| Check | Result |
|---|---|
| 16:9 (1920 x 1080), 21:9 (2560 x 1080), 4:3 (1440 x 1080) | each tab, both filters, the pop-out, the empty Custom tab: aspect kept, nothing clipped |
| Pack bar, the manager on (`SSX3_PACKS_DIR`, the release's converter layout) | Ready (Remove, "Really remove?"), Outdated with its disc (Update courses), None (Add from disc / Choose disc...), Adding 2/11 with the progress line, Cancel -> "Add the rest" (2 courses in place) |
| A course without a thumbnail (Mesa Blanca's removed) | the disc's loading picture |
| Scripted Windows runs, Garibaldi (autopilot) | Free Ride from the pop-out, pause > Quit > the menu back on its pop-out; Slopestyle (My Rules, the event), Quit > the pop-out again; Race: My Rules, Back > the pop-out (Race focused), Race again > the race runs (AI tick 0); Back from the menu > Select Peak > Setup Character > Select Character > Main Menu, and in again |
| Mouse and keyboard (`SSX3_POINTER_SCRIPT`, `kb:` entries) | hover focuses a card; clicks on a tab, a card (the pop-out) and the Mode filter's arrow; the keyboard's prompts |
| Online track browser (fake hub, `SSX3_HUB_TEST=create,open:tracks`), base exe vs FE3 at 1920 x 1080 | the SSX 3 cards, the tab strip and an empty Track Packs tab, the filters and the pop-out: the same pixels; only the rider scene and the snow behind the sheet differ |
| Gates | elf_check byte-identical; fmt / override / trap / pun (91 283 55 0 1) unchanged; determinism audit 0 findings (-O0, -O2, both targets); ODR: see 7.2 |

### 7.2 Open items

1. The Riders filter's split is per mode, not per course (above: Tricky's Untracked Slopestyle has Mac).
2. Converted courses appear when a conversion ends (or is cancelled), not one by one (the manager rescans once).
3. Custom stays empty until custom tracks exist (PLAN.md section 9).
4. On the first frame after a tab switch the help line is empty (the new tab's focus lands on the next frame).
5. ODR at -O2 (win32 target build) lists 2 weak symbols outside odr_baseline_o2.txt, `~cARGBMenuItem` and
   `~cExpandMenuItem` (src/main/debugmenu.cpp, src/util/menu.cpp): from objects FE3 does not build differently (it
   changes pc/ only; the same two in the base build's objects); -O0 is clean (4 of 4 baselined).
6. **Round LU (fork issue #78; online/HUB.md 48.4):** the cards' line under the name ("3 modes", "Race") crossed
   the panel's cut bottom-left corner; the name and the line now sit 6 and 10 units higher (pc/ui/uibrowser.cpp),
   in this menu and the online browser alike.
