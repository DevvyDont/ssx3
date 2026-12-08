<!-- Published copy of the working note online/UX1.md (privacy-scrubbed and regenerated): do not edit it here. -->

# UX1: the online menus redesigned, and the pc/ui layer to build them (round UX1, 2026-12-05)

The user (2026-12-05): H1's hub the hub felt dated and hard to navigate: reusing the earlier widgets held back a clean, uncluttered UI. Scope (the user's clarification): **the online menus only**:
the hub home, Riders, Quick Match -> searching -> match found -> loading, the private lobby (create or join by code,
host controls, ready, start; the track and mode pick as it appears inside the lobby), results -> rematch or back,
sign-in, errors and reconnect. The offline Track Packs browser and the PC options menus are out of scope.

- **The prototype (the design):** https://claude.ai/artifact/3vnhr3ZtXZ5Jdyq8eXA4u6 (private to the user until
  shared). A clickable 16:9 screen with a 4:3 / 21:9 toggle and PlayStation / Xbox / keyboard prompts, driven by
  the keyboard (arrows, Enter, Esc, Space, F, Q / E) or the mouse, with a "Try" row for the error and reconnect
  cases, then a short design-system section. Everything in it is drawn in CSS / SVG; the names are placeholders.
  Source: scratch only ($S/ux1/online_hub.html), never in a repo.
- **This note:** the UX decisions (§1-2), the visual system (§3), how the port builds it (§4: a `pc/ui` layer drawn
  by the host renderer instead of the game's cUI widgets), the phases and gates (§5), questions (§7).

## 1. What holds H1's screens back

H1 (HUB.md §12) builds every page from `cPCStateTabbedMenu` on the game's "11my_rules" screen (frames
review/h1/, hub1/). That shape causes most of the friction:

| Problem | Where it shows |
|---|---|
| A settings list for everything: label column, value column (about 11 characters), dashed divider | the hub's Quick Match row shows "5 searching" in a value cell; the lobby is a list of names with an empty value column |
| One decision split across tabs | Lobby: Riders / Race Settings; the track is three hops away (tab, row, picker) |
| Every action is a page, and pages block | Quick Match -> its own page -> Searching page; you cannot look at your riders while searching |
| Two-step menus for direct actions | Riders: Cross on a rank opens an action list (Change, Move Up, Move Down, Customize) to move one rider one place |
| The scene is a guest | §4.2's overlay hides the page's rows to fit riders around the old layout; the info panel and the help strip repeat what the list says |
| Fixed chrome on every page | the title swoosh, L1 / R1, the help strip and the legend take about 40% of the screen even where there is one choice |
| State is hard to read | who is ready, your assigned rider, the search time and the AI fill sit in small text in the info panel |

## 2. The UX

### 2.1 Principles
1. **The stage is the screen.** The rider scene is always there (except Loading); menus are groups pinned to the
   screen's edges over it. You see who you ride with before you read anything.
2. **One primary action per screen**, focused on arrival: the hub's Quick Match, the lobby's Ready / Start, the
   results' Race again.
3. **Fast paths:** Quick Match is one press from the hub (Select, or Square from anywhere on the Play tab); New match
   from results goes straight into a search; Ready is Square anywhere in the lobby.
4. **Nothing modal that does not need to be.** The search runs docked while you browse Riders or Profile; options,
   the code pad and the track picker are sheets over the screen they belong to.
5. **Back never loses state.** A sheet closes with its edits kept (the half-typed code stays); Back from the hub or
   the lobby asks first (Stay is the default) and says what is lost; leaving a race says AUTO rides on.
6. **Readable state, in words:** "3 of 6 found, AI riders fill the rest in 0:37", "Ready, Zoe, pick 2", "Waiting for
   jmac", "You ride Zoe, your pick 2: snowcat queued first and took Mac".
7. **Controller first, mouse equal.** Spatial navigation (no per-screen tables), named actions on the prompt bar
   (clickable), hover focuses, click selects; disabled items stay focusable and the help line says why.
8. **Identity everywhere:** name tags (name, rider, level / progress slot, Ready / Host / AUTO) on the stage, the same
   hexagon slot in the roster and results (HUB.md §11: empty until online progression).

### 2.2 The screens (what the prototype shows)

| Screen | Stage | Groups over it | Actions |
|---|---|---|---|
| **Sign-in** (first run) | your #1 rider, no tag | one panel, 3 steps: Account (Discord / email / Play offline) -> Link (the device code, a short address, expiry, "Open the browser again") -> Rider name (typed on the game's on-screen keyboard since round UX2, HUB.md 28.2; live availability, three suggestions) | Select; Back steps back |
| **Hub: Play** | you (and, while searching, the riders found so far arriving beside you) | left: Rejoin (only while a race runs), Quick Match (pool, region; when searching: time, pips, AI fill), Match options, Create lobby, Join lobby; right: online now / news; maintenance as a banner | Select, Square = Quick Match / Cancel, Circle = Match options, L1 / R1 tabs |
| **Hub: Riders** | your six riders in rank order, the focused one steps forward | the rule in one line; six cards (rank, rider, look) | Select picks a card up, left / right moves it, Select drops (Back cancels); Square changes the rider (a 10-rider sheet; a listed rider swaps); Circle customizes (hands off to the game's Setup Character) |
| **Hub: Profile** | you | rider name, account, online level slot, region (left / right), sign out | |
| **Match options** (sheet) | | mode (Race; others later), track pool, region | left / right |
| **Join with a code** (sheet) | | six cells, a 31-key pad (no 0 O 1 I L), Del, Join | typing and paste on a keyboard |
| **Lobby** | the lobby's riders in an arc, open slots as outlines ("AI rider") | top: Lobby + the code chip (copy); left: the next-race card (track art, mode, pack, slot rule, last result; Change track for the host); right: the roster (level slot, name, crown, live assignment "Ready, Zoe, pick 2", ping, Ready) and the Ready / Start button; at 4:3 the riders stand under the card (round UX2, HUB.md 28.4) | Square = Ready / Unready; Select on a rider: profile, make host, kick; Select on an open slot: AI rider / empty; Circle = Change track |
| **Track sheet** (in the lobby) | | step 1: pack tabs on L1 / R1 (SSX 3, each Track Pack), track tiles with "Everyone has it" / "1 missing: name"; step 2: the mode | Back steps back |
| **Match found** | the line-up on their assigned riders; AI slots as outlines | the track, server and ping, the line-up with "rides X, pick n", why you did not get pick 1, the countdown ring | none (5 s, no accept step: HUB.md §2.2) |
| **Loading** | none | the track in big outlined type, the progress bar, each rider's load bar; when rejoining, the catch-up line | none |
| **Race over** | the podium: 1-3 on blocks, 4-6 beside | your place and time, the standings (gaps, AUTO, AI), Race again (vote pips, needed, time left), New match, Hub; a lobby race: Back to lobby (auto in 15 s) | Select on a rider: profile, report |
| **Dialog** | | icon, title, one line, two buttons (the safe one first) | used for: unreachable, lobby full, kicked, update needed, data differs, leave lobby / online / race, sign out |
| **Toast** | | one line, 2-3 s; the in-race "Reconnecting... AUTO is riding for you" in the same style | |

### 2.3 What was cut or merged (HUB.md §3's S0-S17)
| H1 / HUB.md | UX1 |
|---|---|
| S0 main menu row | unchanged (out of scope) |
| S1 Sign In, S2 waiting, S3 Rider Name | one sign-in screen with three steps |
| S4 Online, S5 Quick Match, S6 Searching | the hub's Play tab: Quick Match in one press, options in a sheet, the search docked |
| S7 Match Found + the game's loading screen | Match found, then Loading with every rider's progress |
| S8 Lobby Riders, S9 Race Settings | one lobby screen, no tabs; settings that are not the track (open slots, visibility, region) live on the roster's open slots and the race card |
| S10 track picker, S11 missing | the track sheet inside the lobby |
| S12 Join Lobby | the code sheet over the hub |
| S13 Rejoin | the hub's first tile while a race runs; Leave the race beside it |
| S14 Results | Race over on the podium |
| S15 Friends / Records | cut for now; they come back as hub tabs (the tab row has room) |
| S16 Update, S17 Data differs, the error popups | one dialog component; maintenance as a banner |
| H1's Riders (rank list + action list) | the Riders tab: pick up and move, Square changes, Circle customizes |

Visibility and region for a private lobby are not in the prototype: with no public lobbies in the first release
(HUB.md §11) visibility is fixed (code only) and the region is the host's. They return as two rows on the race card's
Change sheet when they matter.

### 2.4 Input map (the prototype)
Confirm = Cross / A / Enter; Back = Triangle / Y / Esc (the game's own convention: the retail FE backs out with
Triangle); Alt = Square / X / Space; Option = Circle / B / F; tabs = L1 R1 / LB RB / Q E. The prompt bar shows only
what works on the current screen, by name. (Question 2.)

## 3. The visual system (details in the artifact's design-system section)
- **Colour:** ice-blue sky to horizon, snow; dark-teal glass panels (an inner ice line, chamfered corners) after the
  pause / results panels; signal orange for focus, the title plate and primary actions; lime for ready / ping /
  votes, amber for waits and Rejoin, red for errors and missing tracks, violet for AUTO.
- **Player colours (round N3H, RACE.md §13.1):** P1 blue (70, 160, 255), P2 green (80, 224, 16), P3 orange
  (255, 150, 0), P4 pink (235, 110, 200), P5 yellow (245, 230, 60), P6 cyan (0, 215, 215); no red. These are the
  online UI's player colours too (`PcNetSlotColour`): a player's name, card edge and marks, never a state. Next to
  the signal orange and the lime above, a player's colour is always paired with the name or the slot number.
- **Type:** a rounded techno display face for titles and tile names, a squared sans for text, an 800 italic outlined
  numeral style for places, times, codes and countdowns (after the race HUD's numerals). The prototype uses Audiowide
  and Saira (Google Fonts, SIL OFL 1.1); the game's own FE font is the alternative (Question 3).
- **Components:** title plate, tab row, status chip, tile (rest / focused / disabled), button, row, flip row, card,
  name tag, roster row, results row, race card, track tile, code pad, sheet, dialog, toast, prompt bar.
- **Focus:** one treatment everywhere: orange fill, white inner edge, a 6 px nudge, one shine on arrival.
- **Motion:** focus 120 ms; sheets enter from their anchored edge in 220 ms; the stage is one camera (riders keep
  their identity and walk to new marks in 600 ms); one orange wipe at Match found; idle breathing and snow only;
  reduced motion = fades.
- **Layout:** 1080-high logical units, a 64 px safe margin, groups anchored to their edge, nothing stretched
  (memory native-ui-no-stretch); the stage takes the remaining width and the rider arc spreads into it; below 1,400
  logical px of stage, alternate name tags lift so none overlap (checked at 4:3, 16:9, 21:9).

## 4. Building it: a `pc/ui` layer drawn by the host renderer

### 4.1 Where it sits
```
cRealFE::render: the FE 3D pass (backdrop, snow) -> cFERiderManager_render (the stage's riders)
               -> the game's 2D UI (empty for a pc/ui screen, except fades)
host present:  pc/ui draw list -> perf overlay -> dev console -> present
```
- A **pc/ui screen is one thin `cUIState`** pushed on the game's `cUIEngine`, as H1's pages are, so the FE state
  machine still owns transitions, the backdrop, the riders, sounds and the hand-offs to retail screens (Setup
  Character, the main menu, the race load). Its game-side screen has no widgets (or a blank screen resource): the
  game draws the 3D pass, pc/ui draws everything 2D.
- **pc/ui is back-end neutral:** a screen builds a draw list (shapes, glyph runs, images) in logical units; host/gfx
  draws it: the D3D11 back end as one batched pass after the game's frame (like gfx/perfoverlay, but GPU quads
  instead of a CPU panel), the software back end rasterizes the same list into frame dumps (the checks keep working).
- **Shapes** are signed-distance quads in the pixel shader (chamfered and rounded rects, outlines, hexagons,
  pips, the tag's pointer): crisp at any window size, no 9-slice textures to make. Images: the track art (from the
  Track Packs thumbnails pc/tracks already converts), rider portraits later.
- **Text:** the port's own SDF glyph atlas built at build time from the chosen fonts (or the game's FE font as a
  texture, Question 3), drawn as glyph quads with the outline numeral style done in the shader. English only, as the
  disc.
- **Prompts:** the existing per-family atlases (pc/assets/prompts, round K1) give the glyphs; pc/ui asks plat/input
  for the active family, so the bar switches when the player picks up a pad.

### 4.2 The model: per-frame build, stable ids
- Each screen is a function of the client model (`PcHub` state) that rebuilds its node list every frame (immediate
  style, as the prototype's render functions). Nodes carry **stable ids**; a small id -> state table keeps focus,
  hover, animation progress and scroll. No retained widget tree to keep in sync with PcHub's events.
- **Layout** is anchors and stacks: a group has an edge (left / right / top / bottom / centre), a size in logical
  units and children laid out in a column, row or grid. Scale = back-buffer height / 1080; the 4:3 / 21:9 behaviour
  comes from anchoring alone (§3).
- **Focus and input:** one focus scope per layer (screen, sheet, dialog: only the top one takes input). Spatial
  navigation as in the prototype (the gap to the next edge in the direction, zero cost when the two overlap across
  it, else the centre distance x2). Named actions (Confirm, Back, Alt, Option, TabPrev, TabNext) come from
  cPCPadDevice (pad + keyboard); the mouse comes from SDL (hover = focus, click = Confirm on the item, wheel =
  scroll). Text fields use plat/textinput (SDL text input) on a keyboard and the code pad / an on-screen keyboard on
  a pad. While a pc/ui screen owns the screen, the game's widgets get no input.
- **The stage controller:** the screen names a shot (hub, riders, lobby, found, podium); the controller places the FE
  riders on marks in world space under character select's camera (HUB.md §4.1), plays the idle, and returns each
  rider's projected head point so pc/ui places the name tags (constant size, the lift rule). It needs H4's six FE
  riders and remote looks (HUB.md §4.5); until then the stage shows the riders that load, and the tags still work
  (an outline stands in for a rider that has not loaded).

### 4.3 What H1 keeps and what goes
| Keep (logic) | Replace (presentation) |
|---|---|
| `PcHub` (hub.h): the client, its model, requests and events; the Fake back end and its scripts (`online_fake`) | `cPCHubPage` and the pages in hubpage.cpp / hubpages.cpp / hubriders.cpp (cPCStateTabbedMenu, rows, tabs, the info panel) |
| `PcHubAssign` (the priority rule; the lobby shows it live) | the keyboard popup for the code (the code pad) and for the name (text input / on-screen keyboard) |
| the Riders list and its save (pc/hub.txt), the Customize hand-off to Setup Character | the §4.2 scratch overlay of HUB.md (it becomes the stage controller) |
| pc/tracks' pack and track data, per-member track lists ("1 missing") | |
| the hub's page logic (what each action calls) moves into the screens' controllers | |

### 4.4 Rules that hold
Host only: the PS2 build stays byte-identical (tools/elf_check.sh). Behind `online = 1`; classic = 1 keeps the
Online row greyed (memory pc-features-layering). No simulation effect: pc/ui never touches race state. During the
switch-over a setting `online_ui = new | h1` keeps H1's pages for one round so playtests can compare.

## 5. Phases and gates
| Round | Work | Gate |
|---|---|---|
| **UX2** | pc/ui core: draw list, D3D11 pass + software rasterizer, SDF shapes, the glyph atlas and text, anchors / stacks, ids and focus, spatial nav, named actions from pad / keyboard / mouse, the prompt bar; one screen: the hub's Play tab on the Fake (Quick Match, docked search, options sheet) | frame dumps at 4:3 / 16:9 / 21:9 against the artifact, by eye; pad, keyboard and mouse each reach every item; CPU cost under 0.3 ms per frame at 1080p, one or two draw calls; elf_check PASS; both hosts build |
| **UX3** | the rest of the hub: Riders (pick up / move, change sheet, Customize hand-off and return), Profile, the code sheet, dialogs, toasts; `online_ui` switch | PLAYTEST.md (private notes) §12's H1 checklist passes on the new UI; the play-test |
| **UX4** | lobby (roster, live assignment, race card, host actions), the track sheet, Match found, the Loading overlay, Race over and the vote; with H3's race hand-off and N3D's results | a Fake lobby and a Fake quick match run end to end to a race and back; the 21:9 and 4:3 dumps; the play-test |
| **UX5** | sign-in (device code, rider name), every HUB.md §2.7 error through the dialog, Rejoin / Leave race, the reconnect toast in the race | each `online_fake` error script shows its dialog; Rejoin after a kill; the play-test |
| **UX6** | the stage: H4's six FE riders on the shots' marks, projected tags, camera moves between shots, the podium | memory of six riders in full gear measured (HUB.md §4.5 item 3); no crash on fast screen changes (§4.2's crash 2); the play-test |
| UX7 | polish: motion timing, FE sounds on focus / confirm / back (the game's own sound calls), text scale option, the H1 pages removed | the user's sign-off |

The same pc/ui layer could later serve the Track Packs browser and the PC options menus; that is a separate decision.

## 6. Risks and open items
- **Riders on the stage depend on H4** (textures for riders outside the rider manager, six FE riders, remote looks).
  The UI does not wait for them: outlines and tags work without models.
- **Loading** belongs to the game's load path (`startGameLoad`); the overlay draws over the game's loading screen.
  If its own 2D fights the overlay, Loading stays the game's screen with only the line-up strip added.
- **Two results screens:** the race module's results (N3D) come first, then Race over in the hub. Whether the
  in-race one can be shortened to a few seconds is for UX4.
- **Fonts:** Audiowide and Saira are SIL OFL 1.1 (redistributable with their licence); confirm at UX2 before an atlas
  is committed. The game's FE font is the other option.
- **Back convention** (Triangle) is the game's; modern PC players expect Circle / B / Esc. Question 2.

## 7. Questions for the user
1. **The direction:** does the prototype's structure (the stage always on screen, hub tabs Play / Riders / Profile,
   one lobby screen without tabs, sheets for options, codes and tracks) match what you want? Anything to move,
   rename or bring back (Friends / Records tabs, lobby visibility and region rows)?
2. **Back button:** keep the game's convention (Triangle / Y backs out, Circle / B is a secondary action) for
   consistency with the offline menus, or use Circle / B for back in the online menus?
3. **Type:** the prototype's look-alike fonts (Audiowide + Saira, open licence, shipped with the port), or the
   game's own FE font read from the disc at run time (exactly the game's look, fewer glyphs and weights)?
4. **Quick Match in one press:** start the search straight from the hub with the saved options (prototype), or
   always show the options first?
5. **Riders tab:** is "pick up and move" with left / right the reordering you want, or a different gesture (for
   example holding Square and moving)?
6. **Results:** keep both the race module's results and the hub's Race over, or skip straight to Race over after
   the finish?
7. **Order of work:** UX2 first (the layer + the hub's Play tab) while H3 / H4 continue, as §5 proposes?

## The user's review (2026-12-05)

approved. The one change: the loading screen, built on the game's
own 2-player Multi Play loading screen (the rider portrait cards) expanded to 3-6 players, a stacked layout per player (portrait, player name, loading progress), like a modern shooter's loading screen. Round UX1B makes that concept. The prototype's other choices stand as the defaults
(§7's questions answered by the rest approved: one-press Quick Match, pick-up-and-move for Riders, the
look-alike open fonts, both results screens, Back as the prototype has it), open to the user's change.

**The user's answers to §7 (2026-12-05, superseding the defaults above):**
1. Direction: approved, with the game's own assets throughout (its acknowledgement UI texture, its fonts) The build draws with the game's own
   assets (its menu font, its button / acknowledgement prompt textures, panel textures where they exist); the
   prototype's look-alikes are stand-ins only (the artifact can't carry game data).
2. Back stays on Triangle / Y, as in the game (to revisit later).
3. The game's menu font.
4. Quick Match starts in one press.
5. Riders: pick-up-and-move is fine; "change rider" is great, and the user wonders whether the classic character
   select UI state can be worked in nicely (a concept wanted: round UX1B).
6. Results: the game's own results screen is "perfectly fine"; a Race Over screen only if it is something after
   leaving the race (to clarify with the user: see below).
7. Build once everything is ready and decided: UX2 starts after UX1B (the loading
   screen, the character-select concept) and the results question are settled.

**Results, settled (the user, 2026-12-05):** the game's own results screen is the only results screen. Leaving it
returns to the lobby, which shows the last race's standings in a small panel and the Race Again vote (Quick Match) or
the host's next pick (a private lobby). No separate Race Over screen; the prototype's podium is dropped.

## 8. UX1B: the loading screen, Change rider, the lobby after a race (round UX1B, 2026-12-05)

The prototype (same artifact, version 2): the Loading screen rebuilt on the game's Multi Play loading screen, Change
rider as the game's character select layout, and the results flow as settled above (no Race Over screen). A preview
row under the screen opens each state. [F] = checked in the fork's code or on the user's disc; [G] = inferred.
Version 3 (round UX1C, 2026-12-05) redid only the Loading screen after the user's review of version 2: a horizontal layout: landscape player cards stacked vertically (the character, then the details beside it), the map icon and the server info on the right. §8.1 describes version 3.

### 8.1 The loading screen concept (UX1C: landscape cards down the left, the event on the right)
- **The game's screen as a line-up.** SSX 3's own Multi Play loading screen (GL.LUI's "103MPStat") has the orange
  title tab, the track line, two portrait cards with the seven attribute rows between them, and "41% Loading..." at
  the bottom right. Online keeps its parts (the title tab "Online · Race", the rider portraits at the game's 2:1
  shape, the course picture, the percentage and "Loading...") and lays them out like Valorant's loading line-up:
  the riders stack down the left in start order, the event sits on the right. The bottom bar carries no prompts.
- **One landscape card per rider, top to bottom in start order.** Left to right: a narrow strip with the start number
  (orange for the local player, whose card also has an orange edge); the rider's portrait, CHARPIC's
  `<rider>_small_flat` (256x128, §8.2) drawn at 2:1 at the card's full height with its baked name strip and frame;
  then the player's info: the level / progress slot, the player's name and a badge (YOU, AI, AUTO, LIVE); the rider,
  the pick and the ping (small; 8.8 Q1 is still open); that player's own load bar along the card with the percentage,
  or READY. The rider's name is also in the info line: at six riders the baked strip's lettering is about 16 px at
  1080 (11 px at 720p), under the 19 px floor for small text (§3).
- **The panel on the right, top to bottom:** the course picture (COURSPIC.BIG's, or the Track Packs thumbnail for an
  imported track, tagged "Track Packs · <pack>"); the track and mode (pack, "stats maxed"); three facts: riders (with
  the AI count), laps and the server (region and ping); the local load as the game prints it ("41% Loading...", from
  `LoadTimer.loadpercent`), which turns into "READY · Waiting for <name> · AUTO in 0:14" and then "All riders ready ·
  starting"; one bar segment per rider in start order (the local one outlined) and "N of 6 ready"; the tip. [G]
  Laps: SSX 3's race events are single runs, so the prototype shows 1; whether the descriptor carries a lap count is
  checked at UX4, and the fact is dropped if it does not.
- **States:** loading (the portrait greyed, the bar filling); ready (colour returns with one shine, a lime READY);
  slow (amber edge, "AUTO in 0:14"; the panel names who everyone waits for); AUTO (purple: past the 20 s deadline the
  race starts and AUTO rides until they load and catch up); AI (a filled slot, ready at once); live (rejoining: the
  others' cards show their current places, the player's card loads, then catches up).
- **Aspect (memory native-ui-no-stretch):** the column anchors left (940 px wide at 16:9 and 21:9, 760 at 4:3), the
  panel right (760 / 512) from the title tab's top to the bottom bar; 21:9's extra width stays backdrop between them.
  Cards are 121 px tall for six riders (portrait 242x121), 148 for five, 160 for four or fewer with the column
  centred vertically. Portraits stay 2:1 and nothing stretches.
- **Motion:** the cards slide in from the left 70 ms apart and the panel from the right; each bar moves on its own;
  a card's portrait turns from grey to colour with one shine when that rider is ready; when the last one is, the
  cards flash once and the orange wipe opens the race.

### 8.2 Where the game's portraits live [F]
- **DATA/UI/CHARPIC.BIG** (BIGF, 20 members, 1.0 MB): `<rider>_flat.ssh` (SHPS, one PAL8 256x256 shape) and
  `<rider>_small_flat.ssh` (PAL8 256x128) for the ten riders: moby, kaori, allegra, mac, zoe, griff, elise, nate,
  psymon, viggo. Both are head-and-shoulders pictures over an ice-blue panel with the rider's name strip and a white
  frame baked in. No guest riders. The online loading cards use `_small_flat`, the shape the game's own Multi Play
  load screen uses; `_flat` stays the single-player FE picture.
- **The Multi Play / online load screen** (`cGameLoadScreen::loadTexture`, main/loadscreens_prestart.cpp): on game
  path 2 (`kGAMEPATH_MULTIPLAYER`, which Multi Play and the original online both set) it opens CHARPIC.BIG, loads
  `<name>_small_flat.ssh` for players 0 and 1 (`cFELoadScreen_riderNameTable[getPlayerCharID]`, the ten names)
  and adds each as "CharaPics" through `GrMan->AddTexture` into `mTexID[0..1]`; other paths load the course picture
  from COURSPIC.BIG. The screen is "103MPStat" in GL.LUI (+ GL_1.SSH) on path 2, "100QPStat" otherwise
  (`cGameLoadState::onCreateScreen`). `cGameLoadState::showPlayerStats(p)` fills the picture widget "<p>", the
  level "ranking0<p>", the seven rows "<p+1>0<i>" and bars "<p><i>pb" (range 55); a ranked game shows level 8 and
  every stat 40. The percentage is `cAppMan::LoadTimer.loadpercent` printed "%3d%%" (`cLoadTimer`, bx/loadtimer.h).
- `cFELoadScreen::loadTexture` (fe/festateloadscreen.cpp) uses `<name>_flat.ssh` for the single-player FE load.
- **Faces for every character, guests included:** FE_1.SSH shapes `CharsOnline01` (512x512, 20 faces of about
  102x128) to `CharsOnline05`, from the original online character select "245online_char_select"
  (`cFEStateOnlineCharacterSelect`, whose name table has 24 entries: the ten riders, then bessy, bunny, churchill,
  hiro, jurgen, skeleton, snowman, stretch, yeti, brodi, eddie, jp, luther, nakedluther), and the `<name>face`
  textures of the cheat-character select "131cheat_char" (`cFEStateCheatCharSelect_facePicTable`).

### 8.3 The port: six portraits in the loading overlay
- **Loading the pictures:** when the online hub opens, pc/ui reads CHARPIC.BIG through the game's own file layer
  (`cBigFile` + `FILE_loadpackz`, as the load screen does), converts each PAL8 shape to RGBA on the P4 path
  (TEXTURES.md, tools/port/tex_convert.py's rules) and keeps all twenty as pc/ui images: 10 x (256 KB + 128 KB) =
  3.75 MB of GPU memory, nothing in the PS2-sized heaps and no GrMan texture slots. They serve the lobby roster,
  Match found, the loading cards and Change rider, so the race load never waits for them. The card samples the
  picture inside its 3-px white frame and keeps the baked name strip (the game's look). The loading cards draw the
  `_small_flat` picture at 2:1 at the card's height (242x121 to 320x160 at 1080) with linear filtering.
- **Guest riders (later), pending the user (8.8 Q2):** CHARPIC has no guest portraits, so the proposed fallback frames
  the guest's CharsOnline face (FE_1.SSH, about 102x128) at 2:1: the face at the left of an ice-blue panel in the
  portraits' style, with a drawn name strip and white frame, so a guest's card keeps the same shape as the ten
  riders'. A portrait rendered from the rider model stays the alternative.
- **Replace, not draw over:** online keeps `cGameLoadScreen` as the state (its gainFocus starts the load through
  `cSSXApp_startGameLoad`, it drives the load timer, the loading music loop and the fade into the race) and
  replaces only its 2D: a guarded PC_HOOK in `cGameLoadScreen::render` skips `cUIEngine_render2D(mpUI)` while the
  online overlay is up, and pc/ui draws the overlay in the same frame (`drawFade` and `DrawFrame` stay). The same
  hook skips the CharaPics upload on that path. The two-player 103MPStat screen cannot show six riders, so drawing
  over it would mean hiding most of it anyway. Offline Multi Play is unchanged; classic = 1 has no online.
- [G] Which game path and load screen a descriptor race takes today (PcRaceLoad) is checked at UX4.

### 8.4 Per-player load progress online (pc/net, for N4 / H3)
- **The value:** each client's `LoadTimer.loadpercent` (0-100, already smoothed by the game), read every frame of the
  load, and the barrier (`PcRaceAtBarrier`). The race connection is open before the load (the Accept carries the
  descriptor), so progress rides on it; PcHub only supplies the line-up (names, picks, level slots).
- **Messages (kNetProtocolVersion 4 -> 5):** `kNetMsgLoading` (11, client -> server): the percentage as one byte,
  every 250 ms while loading, latest wins; `kNetMsgReady` keeps its meaning (at the barrier). `kNetMsgLoadState`
  (12, server -> clients): one byte per slot (0-100 loading, 101 ready, 0xFE AUTO, 0xFF AI / empty) and the time
  left before the AUTO deadline, every 250 ms until Start. No simulation effect, not in the state hash.
- **The rule:** the server sends Start when every human slot is Ready or 20 s after the load began; a late slot
  starts on AUTO (`kNetSlotAuto`) and takes over after its catch-up (SESSION.md §14). Rejoining: the player's card
  shows the load, then the catch-up (`kNetMsgCaughtUp`); the other cards show live places from the frames.

### 8.5 Change rider: the classic character select
- **The game's state [F]:** "08sel_char" in FE.LUI, `cFEStateCharSelect` (fe/festatecharselect.cpp): the "names
  menu" with texts "0"-"9" (the ten riders), the FE camera at (0, 200, 0) with a 25-degree FOV, the user's FE rider
  (`cFERiderManager_getHuman1`) posed at (136, -250, -82), turned with the right stick (input 35 held, axis 38) and
  playing animation 434 on a change, a stats panel (NumAttr0-6, bars "<i>pb", NumAttrOver, "overall") from career
  stats, and `cFERiderManager_setHumanCharacter` to put the highlighted character on the rider.
- **The design (prototype):** Riders, Change rider (Square / X) opens that layout in the online frame: the "Select
  Rider" tab, the names menu on the left with each rider's face and "Pick n", the rider on the stage in the middle
  (the right stick turns it), and on the right the pick being changed, the six picks previewed as faces (the new
  rider orange, a swap amber) and the seven attribute bars at MAX. Choose saves and returns to Riders; Back cancels.
- **Port, recommended: the game's own state** (it brings the game's font, widget art, stats panel and rider
  handling, as the user's asset answer asks): pushed from Riders with guarded hooks: (1) Pick and Back return to the
  Riders screen instead of the game's next state; (2) online, the stats fill writes the maxed values; (3) the stage
  controller shows only the user's rider while it is up; pc/ui adds the pick panel and the online prompt bar. The
  fallback, if the hooks pile up: rebuild the 2D in pc/ui with the same assets and drive only the FE rider
  (setHumanCharacter, setPose, animation 434, the turn) through the stage controller.

### 8.6 The lobby after a race (mirrors the settled results flow)
- The game's results screen, then the lobby: a "Last race" panel where the race card sits (place, name, rider, AI /
  AUTO badges, the winner's time and the gaps), the riders on the stage with their places on the name tags.
- Quick Match gets a lobby too (the same riders, no code, no host): the roster shows who votes to race again; Race
  again needs a majority within 20 s, then Match found on a new track from the pool; otherwise back to the hub.
- A private lobby shows the host's next pick under the standings, and Ready / Start as before.
- Port: when the game's results state exits, the hub resumes on the lobby with the standings from the race server's
  result (N3D). This replaces the Race Over screen in §2's table and in UX4's scope (§5).

### 8.7 The game's assets the online screens use
| Asset | Where in the game's data | Used for |
|---|---|---|
| Menu font | DATA/FONTS/FEFONT.SFN (FNTS, PAL4 glyph sheet, `cFont`; TEXTURES.md §7) [F] | all menu text; outlined numerals in the font's style [G: or HUDFONT.SFN's digits] |
| Button prompts | shape `helpbutton_ps2` in UI/FE_1.SSH and UI/GL_1.SSH (256x256: the face buttons, Select / Start, sticks, d-pad, L1 / R1 / L2 / R2 tiles, the pad) [F] | the PS2-family prompts; the CC0 atlases in pc/assets/prompts for the other families, as in game (INPUT.md) |
| Panels, title tab, highlight | shape `Widget art` in UI/FE_1.SSH and UI/GL_1.SSH, as the FE.LUI / GL.LUI screens place it [F: the pages; G: the sub-rects, at UX2] | panels, the orange tab, the focus bar |
| Backdrops | the FE scene and `mountains1` (FE_1.SSH); `load art1`-`3` (GL_1.SSH) [F: names] | the stage; the loading screen's background |
| Rider portraits | UI/CHARPIC.BIG (§8.2) [F] | loading cards, Match found, the lobby |
| Faces | `CharsOnline01`-`05` in UI/FE_1.SSH [F] | Change rider, roster rows, guests later |
| Track pictures | UI/COURSPIC.BIG (`coursePics`, one per location); pc/tracks' Track Packs thumbnails [F] | the loading banner, the track sheet, the race card |

The open fonts (Audiowide, Saira) are dropped (§6's font risk is gone); the artifact's look-alikes are marked as
stand-ins.

### 8.8 Questions for the user
1. Loading cards: keep each player's ping on the card (it shows who is slow), or only the name and the load bar?
2. Guests online later (Brodi, JP, Hiro, ...): their faces exist (CharsOnline) but no CHARPIC portraits. Proposed
   (§8.3): the face framed at 2:1 in the portraits' style; or render a card portrait from the rider model?

**The user (2026-12-05) on UX1C's loading screen:** approved. §8.8's two questions, settled by main's recommendation (memory decisions-best-judgment), open to the user's
change: (1) keep each player's ping on the card, small, as the prototype shows (it tells who is slow); (2) guests use
their CharsOnline face framed at 2:1 in the portraits' style for now; a rendered card portrait is a later option.
Everything is decided: round UX2 starts (the pc/ui core and the hub's Play tab, §5).

### 8.9 The loading sequence (round LS, 2026-12-08; HUB.md section 35)
- **The loading screen** names the event as the lobby does ("Online  -  Super Pipe Jam"), and after everyone has
  loaded holds about 2.5 s on SYNCING (every card READY with its ping, a sweep along the cards and the panel), so it
  is never just a flash.
- **Into the race:** no fade to black and back. The loading screen stays on top of the race's first frames and
  dissolves over 0.7 s once the world is drawn.
- **Back to the hub:** after the game's results, a results screen built like the loading screen (the riders' cards
  in finishing order with their results; the course, the event, "Back to the lobby" and the menus' load) replaces
  the game's Multi Play load screen; it stays at least 2.5 s, then dissolves into the lobby's page.

## 9. UX2 done: the pc/ui layer and the hub's Play tab (round UX2, 2026-12-06)

The hub now opens on pc/ui (`online_ui = new`, the default; `h1` keeps H1's pages for comparison, §4.4). On H1's
Fake: the frame (the Online plate, tabs Play / Riders / Profile on L1 / R1, the ping and name chips), Quick Match in
one press, the search docked at the top right while the other tabs are up, the Match options sheet, Create lobby and
Join lobby (they open H1's lobby page until UX4; the code goes through the game's keyboard until UX3's code sheet),
Online now, the service-error banner with Try again, Back to the main menu. Riders and Profile are placeholders
(Riders' Change riders opens H1's Riders list). Match found still hands over to H1's page (UX4).

### 9.1 Files
| File | What |
|---|---|
| host/gfx/uipass.{h,cpp} | the draw pass: the quad list, `GfxUiShade` (the shape evaluation in C), the software rasterizer, the D3D11 pass |
| host/gfx/{d3d11backend,swbackend}.cpp | one call each: the pass after the picture (D3D11: after its final pass, before the perf overlay; software: into the 640 x 448 frame) |
| host/gfx/prompts.{h,cpp} | `GfxPromptLoadAtlas`: the port's prompt atlas of a family (Xbox / Switch cells for pc/ui) |
| host/plat/pointer.{h,c}, window.c | the mouse: SDL3 motion / buttons / wheel in picture pixels; the test hook `SSX3_POINTER_SCRIPT` |
| host/plat/cdvd.c, overlay.h | `PlatCdReadPath`: a disc file by ISO 9660 path, outside the game's FILE_ layer and heaps |
| host/plat/settings.c | `online_ui` (new / h1) |
| pc/ui/ui.{h,cpp} | the layer: frame, canvas and safe area, ids / focus / layers / spatial navigation, actions, drawing helpers, text, glyphs, the prompt bar, the cost log |
| pc/ui/uiassets.cpp | the atlas: the game's button page, the port's pad cells, the portraits and course pictures (round H8: the font's distance field is gone; text is pc/ui/uitext.cpp, the game's own path: HUB.md section 29) |
| pc/hub/hubplay.cpp | the hub on pc/ui (one cFEState); hubpages.cpp's `PcHubNewHub` picks it by `online_ui` |

### 9.2 Writing a screen on pc/ui (the API, for UX3 / UX4)
- **The state.** A thin cFEState as H1's pages (its own screen, "11my_rules", is loaded for the FE's focus and
  transition plumbing). `onInputBegin` turns the game's input into actions (`PcUiPushAction`: Cross Confirm, Triangle
  Back, Square Alt, Circle Option (`isMisc`, checked), L1 / R1 TabPrev / TabNext, the d-pad) and returns true, so the
  screen's widgets never see it; the keyboard reaches it the same way (cPCPadDevice). `onRender2D` shows only the
  screen's backdrop widgets ("bg", "art", the ice art: the femenu stretch rules still apply) and builds the frame.
- **The frame.** `PcUiBegin` ... `PcUiEnd`, every frame, from the model (PcHub getters): no retained widgets.
  Canvas units: 1080 high, as wide as the picture (1440 / 1920 / 2520); `PcUiSafe()` is 64 in, capped by `ui_width`.
  Anchor groups to its edges; nothing stretches.
- **Items.** `PcUiItem(id, rect, flags, help)` registers a focusable box and returns this frame's state (focused,
  activated, refused, flip, the focus blend, the shine). Flags: Disabled (focusable, Confirm refuses, the help line
  says why), Default (takes the focus when its layer opens), Flip (left / right and the wheel change its value).
  Spatial navigation as the prototype's. `PcUiFocusMoved()` for the navigation sound.
- **Layers.** `PcUiPushLayer(name)` ... `PcUiPopLayer()`: a sheet's items take the input; the focus returns to the
  item it left. `PcUiTake(action)` claims an action no item took (Back closes a sheet, Alt / Option shortcuts, tabs).
  `PcUiClicked(rect)` is a non-focusable hit area (tabs, the docked search).
- **Drawing.** `PcUiPanel`, `PcUiFocusBox`, `PcUiBox` (gradient, rounded or chamfered, outline), `PcUiSlantBox`,
  `PcUiShadow`, `PcUiCircle`, `PcUiHexagon`, `PcUiSpinner`, `PcUiText` / `PcUiTextWrap` / `PcUiTextHeight`
  (bold, shadow, alignment), `PcUiGlyph(action)` (the device's glyph), `PcUiAppear(id, ms)` (slide / fade in),
  `PcUiSetOpacity` (fade out), `PcUiPromptBar(help, actions, labels, n)` (clickable entries; at 4:3 the help line sits
  above the prompts).

### 9.3 The pass
One list of quads a frame (box, circle, hexagon, image; gradient, outline, softness, slant; round H8: and runs of the
game's own glyph draws, HUB.md section 29), in canvas units. D3D11: one draw call (the quads in a dynamic `Buffer<uint4>` the vertex shader reads by SV_VertexID,
six vertices a quad, no input layout; the pixel shader evaluates the shape; premultiplied blending; the state it
changes is saved and put back; d3dcompiler at run time, as the other passes). Software: the same evaluation in C
(`GfxUiShade`), so the Linux dumps show the same frame at 640 x 448. Drawn over the picture (the FE's backdrop
included) and under the perf overlay and the console.

### 9.4 Assets (from the user's disc at run time; nothing in git, nothing in the game's heaps or texture slots)
- FEFONT.SFN (the menu font, 132 Latin-1 glyphs) made a distance field (4x coverage, 8SSEDT, a 6-pixel spread) in a
  1024 x 1024 RGBA atlas: it scales to any height, and bold / shadow come from the field. *Round H8 (HUB.md section
  29): gone. pc/ui draws its text with the game's cFont (FEFONT.SFN as the game loaded it) and the game's glyph
  sprites, drawn by each back end's own 2D path; bold is the regular weight, the shadow cUIText's drop shadow.*
- helpbutton_ps2 from DATA/UI/FE_1.SSH (the game's Cross / Circle / Square / Triangle / L1 / R1 pictures, whole):
  PlayStation prompts. Xbox / Switch: the port's atlases (OUT/prompts, as the D3D11 prompts; Windows). Keyboard: key
  caps with the bound key's name in the game font.
- Widget art from the FE pages (the prototype's chamfers are SDF shapes today) is left for UX7's polish.

### 9.5 Checks (fork 10006fd7 + the patch)
| Check | Result |
|---|---|
| Frames by eye (review/ux2/, next to the prototype's shot) | 16:9 (mouse), 4:3 (keyboard), 21:9 (Xbox pad): the prototype's layout, anchored, no stretch |
| Every item by pad, keyboard and mouse | pad: Square, L1 / R1, Circle sheet and flips, Triangle; keys (`kb:` script): down / up through the tiles, the sheet, the tabs; mouse (`SSX3_POINTER_SCRIPT`): hover, click on tiles / tabs / Done / the docked search / the prompt bar, the wheel on a flip row; Create lobby and Join lobby (code typed with `SSX3_TEXT_SCRIPT`) open H1's lobby |
| CPU at 1920 x 1080 (D3D11, `[ui] cost` log) | build 35 us mean (max 103), pass 6 us mean (max 23), 383 quads, 1 draw call. First open only: about 33 ms building the font field and 21 ms compiling the shader (one frame, inside the FE's transition) |
| Both hosts | Linux (-O0, -O2) and Windows (-O0, -O2) build; runs on both |
| `online` off | classic_check identical at -O0 and -O2 (3000 race ticks) |
| tools/elf_check.sh (scratch copy) | plain checksum OK, hybrid byte-identical (no src change) |
| trap / odr / cc / override / pun / determinism | 0 traps; odr 0 outside the baselines; cc 0 fatal (EXTERN-MEMBER 0); override 0 findings; pun 430 sites as HEAD; determinism audit OK (linux, win32) |

### 9.6 Open (UX3 and later)
- Watch the Linux -O0 host's size: its .bss ends just under the game arena at 16 MB (host/plat/mem.c; the brk heap
  starts right after .bss). pc/ui's 768 KB of quad lists as static arrays pushed it over ("cannot map the game
  arena" in classic_check at -O0 once R2C2 landed); they are allocated at first use now. Large host buffers belong
  on the heap. *Round B1 (docs/port/BOOT.md, "Memory layout"):* the brk heap can no longer reach the arena (its
  range is reserved before any constructor), the arena starts at 0x01400000 (4 MB more room), and full_check fails
  a build whose image ends less than 2 MB below it (tools/port/layout_check.py).
- The first-open hitch: precompile the shader (or compile at the main menu) and cache the font field. *(Round H8: no
  font field to build.)*
- Back during a search leaves and cancels it; UX3's dialog asks first (§2).
- Riders / Profile on pc/ui, the code sheet, dialogs and toasts: UX3. Lobby, Match found, Loading: UX4.
- Scratch test runs need OUT/prompts: host_build copies pc/assets/prompts (gitignored, made by round K1's tool)
  from the pc tree it builds, so a `--pc-dir` clone without it shows PlayStation glyphs for Xbox / Switch.

## 10. UX3 done: Riders, Profile, the code sheet, dialogs and toasts (round UX3, 2026-12-06)

The rest of the hub's tabs on pc/ui (`online_ui = new`). Behaviour changes for the hub: HUB.md 12.6. The user's
checklist: PLAYTEST.md (private notes) section 14.
- **Riders:** the six picks as cards along the bottom (rank, name, Default gear / Custom gear) under the rule in one
  panel. Cross picks a card up (lifted, white edge, `< >`); left / right or the wheel moves it; Cross drops it
  (`PcHubSetRiders`, pc/hub.txt, toast "Order saved"); Back puts it back. Mouse: click a card, click where it goes.
  Square: Change rider; Circle: Customize (both refused with a toast while a search runs).
- **Change rider:** the game's Select Character (08sel_char, `cFEStateCharSelect`) in the online frame, through three
  host-only hooks in src/fe/festatecharselect.cpp:
  - `char_select_event` (HANDLED, onWidgetEvent): Cross leaves with the highlighted rider, Back cancels; Options and
    Load game are swallowed; the highlight is noted on each focus change.
  - `char_select_stats` (updateWidget): the seven bars show the online values (tBEStatDefault cMax* x 5, 11.0).
  - `char_select_render` (onRender2D): pc/ui's pick panel at the bottom right (Pick n; what the choice does: "X is
    your pick n" / "X swaps with your pick m" / no change; the six picks previewed, the new one orange, a swap amber;
    a `< >` selector for the mouse and the wheel), the prompt bar (Choose / Back, clickable). The game's bio line and
    button help ("help text", "btext", 0x092566F3) are hidden while it is up.
  - Player 1's character, controller and cheat ids are saved before and restored (with `submit`) after. The pick
    goes through `PcHubRidersPut` (a rider already in the list swaps); the hub reopens on Riders with the card
    focused and a toast. A leave from pc/ui's frame (a click on Choose / Back) starts the FE's wipe (`PcHubGo`) as the
    menu's own accept does; without it the push from onRender2D never shows.
- **Customize:** H1's hand-off (Setup Character as player 1), now back to the Riders tab on that card. It still
  writes the career profile's gear: open (HUB.md 12.4).
- **Profile:** rider name, Account (Not signed in: sign-in is UX5), Online level (the empty slot), Region (Auto; one
  region for now), Sign out (disabled).
- **Code sheet (Join lobby):** six cells, 31 keys + Del (no 0 O 1 I L), Join lobby (live at six). The PC keyboard
  types into it (`PlatTextEntryReport`: letters, digits, Backspace, Enter); Square deletes; Back closes and keeps the
  code.
- **Dialogs** (`PcUiDialog`): a sheet over the dimmed screen, always the top layer (focus and Back go to it, not to a
  sheet under it); Back chooses button 0. Back on Play asks "Leave Online?" (Stay first; "This cancels your search."
  while searching). Create / join / queue errors show as a dialog with OK.
- **Toasts** (`PcUiToast`, `PcUiToastBottom`): one line above the prompt bar (above the cards on Riders), 2.4 s (3.2 s
  for network ones), fading in and out.
- **The first-open hitch is gone:** the main menu (online on, new UI) starts `PcUiWarm`, a thread that builds the
  atlas (30 ms) and compiles the D3D11 pass's shaders (`GfxUiPrecompile`); the hub's first frame joins it (0.0 ms
  wait) and creates the shaders from the blobs (0.1 ms). Nothing is cached on disk.
- **The wheel** flips the Flip item under the pointer, else the one focused before the pointer moved (a grabbed card
  the pointer slid off), else it scrolls.
- **Scratch builds' prompts:** tools/port/host_build.py takes the fork's pc/assets/prompts when the `--pc-dir` tree
  has none.

### 10.1 Files
- src/fe/festatecharselect.cpp, include/pc_hook.h, pc/hooks.tsv, pc/hooks.cpp: the three hooks (host-only lines).
- pc/ui/ui.h, ui.cpp: toasts, dialogs, the wheel rule; uiassets.cpp: `PcUiWarm` (pthread).
- pc/hub/hubplay.cpp: the Riders and Profile tabs, the code sheet, the dialogs.
- pc/hub/hubriders.cpp: `PcHubChangeRider`, `PcHubCustomize` (with where to return), `PcHubRidersReturn`,
  `PcHubRidersPut`, the character select hooks and overlay. hubpage.h / hubpages.cpp: the API, `PcHubGo`, the main
  menu's warm-up.
- host/gfx/uipass.cpp / .h: `GfxUiPrecompile`.
- tools/port/host_build.py (workspace): the prompts fallback.

### 10.2 Checks (fork b246547d + the patch; frames in review/ux3/)
| Check | Result |
|---|---|
| Frames (review/ux3/, 20 PNGs) | 16:9 by mouse, 4:3 by keyboard, 21:9 by Xbox pad: Riders (grabbed, saved, swap toast), Change rider, Setup Character and back, Profile, the code sheet, the Leave / error dialogs, the search refusal and cancel toasts. The prototype's 16:9 hub shot is beside them (00_); its other screens are only in the artifact |
| Every item by pad, keyboard and mouse | pad: L1 / R1, Cross / Square / Circle / Triangle on every tab, the selector in Change rider; keyboard (`kb:` script, `SSX3_TEXT_SCRIPT`): the same path, the code typed; mouse (`SSX3_POINTER_SCRIPT`): tabs, cards (click to pick up, click to drop elsewhere), the wheel on a grabbed card, the prompt bar (Change rider, Choose, Close, Main menu), the selector's arrows and wheel, the code keys and Del, the dialog's buttons |
| The Riders order across a restart | saved by one run, read back by the next on the same save folder (pc/hub.txt) |
| Customize there and back | Setup Character for the card's rider, Back to the Riders tab on that card |
| `online` off | classic_check identical at -O0 and -O2 (3000 race ticks) |
| tools/elf_check.sh (scratch copy) | plain checksum OK, hybrid byte-identical |
| trap / odr / cc / override / pun / determinism | 0 traps; odr 0 outside the baselines; cc 0 fatal (EXTERN-MEMBER 0); override 0 findings (76 hooks); pun 91 286 55 0 1, as fork b246547d without the patch (pun.txt still has 283 self-views: N3H's 3 are not in it); determinism audit OK (linux, win32) |
| Both hosts | Linux (-O0, -O2) and Windows (-O0, -O2) build; Windows runs at both levels (the review runs), Linux -O2 runs the hub path (Change rider, Customize, Leave) |
| The game arena | Linux -O0 .bss ends at 0xf3f90c on b246547d (under 16 MB); UX3 adds under 1 KB of statics |

### 10.3 Open
- Customize writes the career profile's gear (HUB.md 12.4): online looks need their own store.
- The prototype's Change rider shows each rider's face with "Pick n" in the names row; the port keeps the game's
  silhouettes and puts the picks in the pc/ui panel.
- No paste (Ctrl+V) into the code sheet.
- The game's arrows on Select Character are not clickable; the pc/ui selector's are.
- Xbox face-button glyphs read small next to the shoulder ones in the prompt bar (as in UX2's 21:9 frames).

## 11. UX4 done: the lobby, Match found, the track sheet and the loading screen (round UX4, 2026-12-06)

The lobby flow on pc/ui (`online_ui = new`), on the Fake back end; round H2 builds the real stub and the hand-off
alongside. Behaviour changes for the hub: HUB.md 12.7. The user's checklist: PLAYTEST.md (private notes) section 15.
- **Lobby** (Create lobby / Join lobby; `cPCHubLobbyUi` on "11my_rules", as UX3's screens): the plate ("Lobby", or
  "Quick Match" for a matched lobby), the code chip, the race card (the course picture, NEXT RACE, the track, mode and
  pack, the slot rule; the host's **Change track** button), and the roster: six rows, live from `PcHubAssign` ("Ready
  - Zoe, pick 2" / "Not ready - Kaori for now"), the slot colour bar (P1-P6, pc/net/colours), HOST badge, ping, open
  slots ("AI rider at the start" or "Stays empty"). One call-to-action button, one focus id in all its states:
  Ready / Unready (waiting for X) / Start race (waiting for X) / Start race / Race again (the vote, below). The host's
  Cross on a member asks "Remove X?" (Stay first). Back asks "Leave the lobby?" (a matched lobby goes back to the
  hub). Square = Ready / vote, Circle = Change track (host), Triangle = Leave; the prompt bar is clickable.
  LobbyClosed / Kicked show a dialog that returns to the hub; reply errors show a toast.
- **Track sheet** (Change track): a layer over the lobby; L1 / R1 tabs SSX 3, then each Track Pack (pc/packs). SSX 3
  lists the five race tracks with their COURSPIC pictures (pack tracks: a gradient tile for now); "Everyone has it"
  (track checks come later); then the mode step (Race only: "Online races only for now"). The choice goes through
  `PcHubLobbySetSettings` + `PcHubSetLobbyChoices`, with a toast.
- **Match found** (`cPCHubFoundUi`; a quick match, or a lobby's start): the orange wipe, the track (picture, mode,
  pack), the server and its ping, the line-up (portraits, "rides Moby - pick 2", AI "picked at load"), the line that
  says why you did not get pick 1, the "Loading in N" ring; on `kPcHubRaceReady`, "Race ready - slot n" and the
  server. Back cancels the queue (quick match) and returns to the lobby or the hub. No accept step (HUB.md 3).
- **Loading screen** (UX1C; pc/hub/hubload.cpp): an online descriptor race's load (pc/net/race.h `PcRaceActive`, a
  local slot; online_ui new; not classic) draws pc/ui's screen instead of the game's load 2D: landscape 2:1 cards
  down the left (start number, slot colour, the rider's CHARPIC `_small_flat` portrait in grey until loaded, the name,
  YOU / AI / AUTO, rider and ping, a bar: the local load %, "loading" for the others, READY / AUTO), and the event
  panel on the right (course picture, pack chip, the track, "Race - stats maxed", RIDERS and SERVER, "N of 6 ready",
  six segments, the big % or READY "Waiting for X", a tip). It covers today's .bat online race too.
  - Hooks (host-only PC_HOOK lines, src/main/loadscreens_prestart.cpp): `game_load_2d` (HANDLED, `cGameLoadScreen::
    render`: the fade still draws; pc/ui replaces `cUIEngine_render2D`) and `game_load_pictures` (HANDLED,
    `::loadTexture`: the game's character pictures are not loaded; pc/ui warms its atlas instead).
  - The other riders' progress: the seam `PcHubLoadSetSlot(slot, state, ping)` / `PcHubLoadSetDeadline(ms)` (hubui.h;
    UX1.md 8.4's kNetMsgLoadState). Nothing feeds it yet (the protocol does not carry it): the cards say "loading"
    until the race starts. AI slots show an "AI" panel: their characters are picked by the game at load.
  - Its animations are short (0.2 s): a fast PC loads Snow Jam in about half a second.
- **Post-race lobby** (the last race's standings, the Race Again vote): written against the PcHub API asked of H2
  (`PcHubGetLastRace`, `PcHubGetVote`, `PcHubRaceAgain`, `kPcHubResultsChanged`, `kPcHubVoteChanged`,
  `PcHubMember::again`), under `#ifdef PC_HUB_HAS_RESULTS` until H2's API lands (main removes the guard). Syntax-checked
  against a mock of those names; not run.
- **Pictures:** pc/ui's atlas is 1024 x 2048 now (`kGfxUiAtlasHeight`): the ten portraits from row 1024, eight course
  picture slots (LRU) from row 1408, read from CHARPIC.BIG / COURSPIC.BIG on first use. `kGfxUiGrey` draws an image in
  grey (both back ends).

### 11.1 Files
- pc/hub/hublobby.cpp (new): the lobby, the track sheet, Match found, the post-race panel, the shared drawing.
- pc/hub/hubload.cpp (new): the loading screen, its hooks and seam, `PcHubLocationName` (the game's location table).
- pc/hub/hubui.h (new); hubpages.cpp (`PcHubNewLobby` / `PcHubNewMatchFound` pick the new screens); hubplay.cpp
  (comments, the log line).
- pc/ui/ui.h, ui.cpp: `PcUiImage`; uiassets.cpp: `PcUiPortrait`, `PcUiCoursePicture`, the taller atlas.
- host/gfx/uipass.cpp / .h: the 1024 x 2048 atlas, `kGfxUiGrey` (HLSL and the software path).
- pc/net/race.h / race.cpp: `PcRaceGetDesc` (read-only).
- src/main/loadscreens_prestart.cpp, include/pc_hook.h, pc/hooks.tsv, pc/hooks.cpp: the two hooks.

### 11.2 Checks (fork f4bcd813 + the patch; frames in review/ux4/)
| Check | Result |
|---|---|
| Frames (review/ux4/, 13 PNGs) | the prototype's lobby and loading (4:3, 16:9, 21:9, 2 humans) next to the port's: lobby (16:9 pad), Match found (16:9), the track sheet (21:9 mouse), the mode step (4:3 keyboard), loading with 6 humans (16:9; 4:3 as slot 3), 3 humans (21:9), and a real loopback race with 2 humans (READY, waiting for kaori_s) |
| The Fake reaches Race ready | lobby: create, Change track (Metro-City), Ready, the fakes ready, Start, Match found, Race ready, back to the lobby, by pad (16:9), keyboard (4:3) and mouse (21:9); Quick Match: Match found, Race ready by mouse (16:9), Back to the hub by keyboard (4:3) |
| Loading over a real loopback race | tools/online/loopback_race.sh --humans 2 --rendered user (Windows -O2): the pc/ui loading screen (2 humans, 4 AI), then the race to the finish; 268 hashes checked, 0 bad on both clients (an earlier run: 283, 0 bad) |
| 6 humans' cards | a local descriptor race (SSX3_RACE, 6 humans; slots 0 and 2), 16:9 and 4:3 (the 3-process cap rules out a 6-client loopback) |
| `online` off | classic_check identical at -O0 and -O2 (3000 race ticks) |
| tools/elf_check.sh (scratch copy) | plain checksum OK, hybrid byte-identical |
| trap / odr / cc / override / pun / determinism | 0 traps (l0, l2, w0, w2); odr 0 outside the baselines; cc 0 fatal (EXTERN-MEMBER 0); override 0 findings (80 hooks); pun 91 283 55 0 1, as fork f4bcd813 without the patch; determinism 0 findings (linux, win32) |
| Both hosts | Linux (-O0, -O2) and Windows (-O0, -O2) build; Windows -O2 runs every review path; Linux -O2 runs the lobby to Race ready |

### 11.3 Open
- The other riders' load progress and the AUTO deadline need the race server to send them (round H3: the seam is
  ready).
- Track Packs' pictures are not loaded (a gradient tile); the backdrop is drawn, not GL_1.SSH's load art.
- No copy of the lobby code to the clipboard.
- SSX 3's five race tracks are offered; the server side may support only some (H2 / H6).
- The post-race panel waits for H2's API (the guard above).

## 12. H7: the screens against the game's front end (round H7, 2026-12-07; HUB.md section 22)
- The code sheet (section 10) is gone: Join lobby opens the game's keyboard with the code's keys (HUB.md 22.5).
- `PcUiGlyph` draws the game's prompt pictures for every family (22.4); `PcUiGlyphWidth` measures them.
- Glyph edges ramp over at least a source texel, the field follows the coverage at the edge (22.3). *Superseded by
  round H8 (HUB.md section 29): no distance field; the game's own text path.*
- The lobby's code chip has Copy (L1) and Show / Hide (R1) (22.6); Match found's countdown is a line and a bar (22.8);
  no pick numbers anywhere (22.7).

## 13. OL1b: the lobby's rules (round OL1b, 2026-12-07; HUB.md section 25)
- The race card gains the event with its format, the rules in two lines and a slots line; its foot holds two buttons,
  Change track and Rules (the host's End match while the match runs).
- The track sheet's SSX 3 tab gets a row of event chips (Race, Slopestyle, Big Air, Super Pipe, Free Ride) above
  smaller tiles (200 units); an SSX 3 tile applies at once (no mode step).
- The rules sheet: a layer from the right with the Match options' option rows (25.2); Quick Match's Match options gain
  the event in Mode and a Format row for trick events.

## 14. H8: the game's own text (round H8, 2026-12-07; HUB.md section 29)
- pc/ui has no font of its own: `PcUiText`, `PcUiTextWidth`, `PcUiTextWrap` and `PcUiTextHeight` (pc/ui/uitext.cpp)
  draw and measure with the game's cFont (SSXApp's font 0, FEFONT.SFN as `cSSXApp::initload` loaded it): the glyph
  sprites come from `cFont::text` through cPCGraphicsMan's DrawString3D, widths from `cFont::textExtent`.
- The draws leave the frame's list for pc/ui's (a `kGfxUiText` run in pc/ui's order); D3D11 draws a run with its 2D
  `drawRun` (the front end's text shader, the font's texture, sampler and blend) between pc/ui's shape runs, the
  software back end with its `drawTriangle`.
- Styles: `kPcUiShadow` is cUIText's drop shadow; `kPcUiBold` draws the regular weight (the font has one).
