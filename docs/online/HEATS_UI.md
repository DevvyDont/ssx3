<!-- Published copy of the working note online/HEATS_UI.md (privacy-scrubbed and regenerated): do not edit it here. -->

# HEATS_UI: the heat standings between an online match's heats (round HR, 2026-12-10; fork issue #43)

**Status: implemented (round HR, 2026-12-10).** The user reviewed the design and the prototype and approved it with
the decisions in section 7. It runs on the online heats path only; `SSX3_HEAT_STANDINGS_MS=0` (a test switch) gives
round HT1's card back.

The ask (fork issue #43, the user's direction paraphrased): the screen between an online event's heats should fit
the game. The career already shows heat results, so take that screen as the model, reuse its UI and game state if
possible, and otherwise build something closely modelled on it.

Review frames (1280 x 720, the D3D11 back end, the host build): `~/ssx/review/hr/` (gitignored; numbered as below).

## 1. The career's heat results (the game's own screens)

The career (game path 0, the World Circuit) runs each event as heats. What decides the screen after a heat is
`cOVStateManager_getResultsOverlay(event, heat)` (src/fe/ovtemplatedialog.cpp): a trick event's heats before its
final give overlay 10 (`kOVSTATE_HEAT_STANDINGS`); a race, or a trick event's final heat, give overlay 11
(`kOVSTATE_FINAL_STANDINGS`). A finish overlay comes first (`cOVStateManager_triggerFinishOverlay`): overlay 12
(`RACE_FINISHOV`, races; also the multiplayer path's) or 13 (`BASSSP_QUAL_FINISHOV`, trick events).

### 1.1 Trick events (Slopestyle, Big Air, Super Pipe): `cOVState_HEAT_STANDINGS`

The handler (`cGMBigAirHandler`, src/main/gamemode.cpp) runs heat 1, heat 2 (or straight to the final for a top-3
rider) and the final (heat 3). The five computer riders are not ridden: their heat scores come from a table.

- **The sequence** (frames 01-03, a career Big Air at Launch Time): the run ends, the finish panel ("1st run",
  "6th place", "2000 pts") holds about two seconds; then the standings slide in over about a second, over the
  replay that the game starts behind them.
- **The screen** (src/fe/fepopupmisc.cpp `cOVState_HEAT_STANDINGS::onCreateScreen`): the layout
  "42freestyle_standings" over the "OV_darkblue" backdrop, both from data/ui/OV.LUI:
  - `track_event`: "<location> - <event>" ("Launch Time - Big Air": the location name and kT_cmnSlopeCaps,
    kT_cmnBigAirCaps or kT_cmnPipeCaps);
  - `title`: "Qualifier Heat 1 Standings" / "Qualifier Heat 2 Standings" (kT_OVRCMNQFHeat1Stand / 2Stand);
  - the heads Rank, Riders, Heat 1, Heat 2 and `total` (hidden in heat 1; off the career "Heat 1" reads "Score");
  - six rows in the game mode manager's rank order: `rank_N`, `rider_N` (the character's short name), `run_1.N`,
    `run_2.N` ("- - -" for a heat not ridden), `total_N` (heat 1 + heat 2); DNF for a human who gave up;
  - the help line: `help_current0N` "You are currently in Nth place." in heat 1, `help_advance` or `help_sorry` in
    heat 2 (kT_CMNHELPEarnedEnoughPoints for a final qualifier);
  - the menu `overlayMenu` with five rows `overlayOpt0-4`: Next heat, Restart, Replay, Records, Quit (option ids 1,
    5, 6, 7, 8; "Final Round" for the last).
- **The motion and sound** (`onGainFocus`): the human's row (`rider_N`) and its latest heat (`run_h.N`) pulse white
  to orange (the TextPulseWhiteOrange animation); menu sound 0xE as it opens.
- **What drives it:** `onWidgetEvent` stores the choice (`cOVStateManager_mStatus` = 1, `mMiscData`); the overlay
  manager's update acts on it: Next heat is `cGame::setState(kGFSM_NextHeat)`.

### 1.2 Races: `cOVState_FINAL_STANDINGS` with a heat's title

A career race (Snow Jam, frames 04-06) has the qualifier, the semi final and the final. After the line: "FINISH!"
with the time, the finish panel ("1st place 03:10 New Record!"), the podium shot, then "43final_standings": "Snow
Jam - Race" / "Qualifier Results", the columns Rank, Riders, Time, one row a rider, "Congratulations! You've
qualified for the semi final round." and the same five-row menu. One value column only: a race heat in the career
is a knockout (the place qualifies), so there is no total to show.
(Round PO, 2026-12-14: online, the podium plays after the last heat of a race or trick event on SSX 3's own courses,
the champion's whoever won, before the results: MODES_ONLINE.md section 25.)

### 1.3 What the online match shows today (round HT1)

`PcNetMatchHold` (pc/net/match.cpp) holds the game from the heat's confirmed end (E + 1) to the next heat's
countdown: `cGame::update` is skipped whole, the UI included. Its card (`PcNetMatchRenderTop`, pc/net/notice.cpp's
quads and text) fades in over 0.6 s, the event restarts under it, and it stays through the load and the barrier:
"HEAT h OF N", STANDINGS, a row per rider (place, name, the heat, the total), "NEXT: HEAT h + 1 OF N" and LOADING...,
GET READY or WAITING FOR PLAYERS. It is clear, but it is our own panel in the HUD's font, not the game's.

## 2. The design

**Reuse the career's own overlay**, `cOVState_HEAT_STANDINGS`, for every online event with heats (races too:
section 2.5), filled with the match's results through two host hooks. Its layout, backdrop, entrance, pulse and
sound are the game's; only its content and its menu differ.

### 2.1 What it shows

- `track_event`: "<location> - <event>", as the career's ("Launch Time - Big Air"; "Snow Jam - Race" for a race;
  a Marathon names its peak run).
- `title`: "Heat h of N Standings" (the career's "Qualifier Heat 1 Standings"; online heats are not qualifiers).
- One row per rider in the match's places after heat h (`Totals`: the rules the match already uses, the same on
  every machine): the rank, the player's name (a computer rider: its character's short name), each heat ridden so far
  and, from heat 2 on, the total. Rows past the field are hidden (2-6 riders).
  - Trick events: each heat's score; the total is the sum or the best heat ("Total" or "Best" in the head).
  - Races by time: each heat's time (m:ss.cc) and the total time ("Total"); DNF for a heat not finished.
  - Races by points: each heat's points (the place points) and the total ("Points").
  - A heat not ridden yet: "- - -" (the career's dashes); the total hidden after heat 1 (the career's).
- The local rider's row and its latest heat pulse white to orange; its place line "You are currently in Nth
  place." Every machine shows the same table; only the pulsing row and the place line differ.
- Who leads: row 1. The next heat: the menu's one row, "Next heat in 5" (or "Final heat in 5"), counting down, its
  text only (the button picture the game draws beside a selected row is hidden: there is nothing to press).
- No choices: Restart, Replay, Records and Quit are hidden, and the one row is static (no input acts on it). The
  server starts the next heat; leaving is the pause menu's, as during a heat.

### 2.2 The sequence (each machine; times from the heat's confirmed end)

1. 0 s: the finish overlay goes (removed, as the career's own purge does), the standings open over the heat's last
   picture, with the career's entrance (about a second) and sound.
2. 0-7 s (`SSX3_HEAT_STANDINGS_MS`, 7000): the standings; the menu row counts down. The held frames update the UI
   only (its entrance and pulse), never the game.
3. 7-7.6 s: round HT1's card fades in over it to black (0.6 s).
4. Under the black card: the overlay is removed, the event restarts (`PcRaceHeatRestart`), loads and waits at the
   barrier, as in round HT1. The card says "HEAT h + 1 OF N" (or "FINAL HEAT") and LOADING..., GET READY or
   WAITING FOR PLAYERS.
5. The server's START is due at 9.6 s at the earliest (`PcNetMatchCardDueNs`: the standings, the fade in and 2 s of
   the card; `SSX3_HEAT_CARD_MS` still overrides the whole gap); the card fades out as the countdown begins.

The gap is 9.6 s plus whatever the slowest load adds (HT1's was 5 s; the play-test logs show a load of about 0.7 s, so
the card's 2 s cover it on the testers' PCs).

### 2.3 How much of the career's state is reused

| Part | Reused as is | Changed for online |
|---|---|---|
| The overlay class, its screens, backdrop, entrance, layout and fonts | yes (`cOVStateManager_triggerOverlay(10)`) | |
| The heads Rank / Riders / Heat 1 / Heat 2 | their text | Rank and the riders' columns a little left, the heat and total columns right (names get 12 letters); the total's head: Total, Best or Points |
| The rows' content | | from the match (`sSim`), not the game mode manager's table (its AI scores are simulated and its heat count is the career's) |
| The title, the event line | the event line's form | "Heat h of N Standings" |
| The pulse and the sound (`onGainFocus`) | the same animation and sound | the local rider's row, not human 1's |
| The menu | its first row's look | one static row: "Next heat in N", no button picture; the others hidden |
| What drives it (`onWidgetEvent`, `kGFSM_NextHeat`) | | not used: the server's heat restart (round HT1) |
| The replay behind it | | none: the hold freezes the heat's last picture (the replay is not in the rollback set) |

The game mode manager's heat state (`iHeatNum`, `iCharRank`, `getHeatScore`) is not used: online heats are the
match's (pc/net/match.cpp), which already keeps each heat's places, scores, times and DNFs for every rider.

### 2.4 What changes for 2-6 humans

- Names: players by their account names, computer riders by their characters'. The career's names are at most seven
  letters; a player's may be 16. The heat and total columns sit further right than the career's (section 4), so a
  name of about 12 letters shows in full; a longer one is cut with "..".
- The highlight: the local rider's row, found by the local slot's rider (`PcRaceLocalSlot`). A spectator, or the
  dedicated server, has none: no pulse, no place line.
- The rows: the field's size (2-6), the rest hidden.
- Determinism: the UI is not in the simulation's hashes, and the online pause menu already opens overlays on one
  machine only. The overlay opens and closes inside the hold, between the heat's end and the restart's rollback fence,
  so no rollback crosses it. A dedicated server opens nothing (no view) but keeps the same times, so the server's
  START and every client's card agree.
- A rejoin catching up through the gap fast-forwards: the standings show only if it reaches the gap in real time.

### 2.5 Races: one screen for every event (decided: Q-HR2)

The career's race screen (`FINAL_STANDINGS`, one Time column) fits a knockout, not a match with totals. Online
races use the trick events' screen too: its Heat 1 / Heat 2 / Total columns hold each heat's time (or points) and
the total, which is what an online match ranks by. (The alternative was `FINAL_STANDINGS` titled "Heat h of N
Results" with the total only.)

## 3. The mock-up and the prototype frames

Frames in `~/ssx/review/hr/`:

| Frame | What |
|---|---|
| 01_career_bigair_finish | the career Big Air: the finish panel after the run |
| 02_career_bigair_standings_in | the standings sliding in over the replay |
| 03_career_bigair_heat_standings | the career's heat 1 standings (the model) |
| 04_career_race_finish | the career race: the finish panel |
| 05_career_race_podium | the podium shot |
| 06_career_race_qualifier_results | the career race's heat results (FINAL_STANDINGS) |
| 07_online_bigair_standings_in | the prototype, a 2-heat Big Air Jam: the standings slide in over heat 1's last picture |
| 08_online_bigair_heat1_standings | its heat 1 standings: "Launch Time - Big Air", "Heat 1 of 2 Standings", two players |
| 09_online_card_fades_in | 7 s later the card fades in over them |
| 10_online_card_final_heat | the card under which the event restarts: "FINAL HEAT", GET READY |
| 11_online_race_heat1_standings | a 2-heat Snow Jam race, 6 riders (2 players, 4 computer riders): times |

| 12_online_bigair_heat1_standings | the final version, a 3-heat Big Air Jam: heat 1's standings, the columns moved right, no button picture |
| 13_online_race_heat1_standings | the final version, a 2-heat race, 6 riders: "PlayerTwo"-length names in full, times |
| 14_online_bigair_heat2_standings | the final version: heat 2's standings with the Total column |

The mock-up was the prototype itself (frames 07-11): the career's screen with the match's content. Against the
career's (03): the same panel, heads, fonts, entrance and pulse; the title and the menu row differ, the menu's other
rows are gone, and the background is the frozen picture of the heat's end instead of the replay. Frames 12-14 are
the approved version (section 7): the columns further right and the menu row without its button picture.

## 4. The implementation (fork, round HR)

- **src** (host-only `PC_HOOK` lines; the PS2 build is byte-identical): `cOVState_HEAT_STANDINGS::onCreateScreen`
  calls `net_heat_standings` after its screens are added (handled: the career's filling is skipped);
  `onGainFocus` calls `net_heat_standings_focus` after the base's (handled: the career's pulse is skipped).
- **pc/net/match.cpp:** at the confirmed heat end `StandingsOpen` removes the finish overlay ("finishov"), opens
  overlay 10 and runs one UI update (its screen is built and filled by the hook); `StandingsFrame` runs
  `cUIEngine_update` each held frame while the standings show and rewrites the menu row each second;
  `StandingsClose` marks the overlay for deletion before the restart. The card after it draws only "HEAT h OF N" /
  "FINAL HEAT" and the wait (the standings were the career's screen). Settings: `SSX3_HEAT_STANDINGS_MS` (7000; 0:
  HT1's card with its own standings panel, as before), `SSX3_HEAT_CARD_MS` (the whole gap's least length).
- **The layout** (`StLayout`, after every UI update while the standings show: the entrance may move any object):
  the screen's objects (the layout's units, 640 x 480) put the table's group at 110, the Rank column at 93, the
  riders' at 160 and the heat 1, heat 2 and total columns at 254, 359 and 464; each column is a group holding its
  head and its six cells. Online Rank moves 12 left (to 81), the riders' 15 (to 145), and the three others right,
  to 298, 388 and 478 (kept relative to the table's group, so they move with the panel): the name gets about 12
  letters' room, the heat columns are 90 apart (a time, "3:00.03", is 75 wide: 15 between them), and the total
  ("10:31.45" at most, 88 wide) ends by 566, inside the panel's inner edge (about 580). The menu's button picture is an icon just left of its first row; it is hidden
  after every update.
- **Names:** a name wider than its room (about 12 letters: 220 in the font's extent units, about 1.5 to the
  layout's unit) is cut with ".." (`StFitName`; a constant, since the objects' places are not set when the screen
  is filled).
- **Logs** (`[match]`): the standings' length as the heat ends; the table as filled (each row's rider, the local
  one marked, its heats and total); each name cut, with its width and the room; the overlay closed under the card.

## 5. Tests (round HR; Windows D3D11 loopback for frames, Linux for the gates; scratch descriptors)

The final version, on the fork's 51562224 (the prototype's runs on c7df15d5 / ab761d01 passed the same):

| Test | Result |
|---|---|
| Windows loopback, 3-heat Big Air Jam at Launch Time (server + one client; slot 1 the server's bot) | the standings after heats 1 and 2 (Total from heat 2), the card, the final heat, the results; 288 hashes, 0 bad |
| Windows loopback, 2-heat Snow Jam race by time, 6 riders (4 computer riders) | heat 1's times in place order, "PlayerOne" / "PlayerTwo" in full, no column meeting another; 500 hashes, 0 bad |
| `tools/online/heat_start_check.sh` (Linux -O2: 2-heat Super Pipe Jam, best heat, forced rollbacks) | PASS: 283 hashes, 0 bad; the standings opened on the client (null graphics) |
| `tools/pc/classic_check.sh` -O2 and -O0 | identical (3,000 race ticks) |
| `tools/pc/net_selftest.sh` | PASSED |
| `tools/elf_check.sh` (a clone's copy, -j2) | checksum OK; hybrid byte-identical |
| fmt / override / trap / ODR (-O2) | 0 SHORT; 184 hooks, 0 findings; 0 traps; 0 outside the baselines |
| `pun_check.py --count` | 91 283 55 0 1 (the baseline) |
| win32 and Linux link (-O2; Linux -O0) | OK |

Not tested: two real players on two PCs (the pulse and the place line differ per machine; the table is the same),
a spectator through the gap, a rejoin landing in it, Showoff (one gap between its two heats, the same path).

## 6. Not done

- The career's replay behind the standings: the hold freezes the picture; a replay would need its own state outside
  the rollback set.
- Restart, Replay, Records and Quit in the menu: none applies to a match the server runs.
- Later (decided: Q-HR3): a Ready press to skip the rest of the wait once every player has pressed it. It needs
  the server to count the presses and start the heat early; not for the alpha.
- The match's final results stay round OL1a's `FINAL_STANDINGS` with its multiplayer title ("Multi Play
  Results"); this round does not change them.

## 7. The user's decisions (2026-12-10; paraphrased)

- **Q-HR1, the length:** 7 s, as built; `SSX3_HEAT_STANDINGS_MS` stays as the test switch.
- **Q-HR2, races:** the same multi-column screen as the trick events (each heat's time and the total).
- **Q-HR3, a Ready press:** not now; a later item (section 6).
- **Q-HR4, the title:** "Heat 1 of 2 Standings", as built.
- **Q-HR5, long names:** the heat and total columns move right so that a name of about 12 letters shows in full;
  only longer names are cut with "..". No column may overlap another or the panel's edge.
- **Also:** the countdown row shows its text only, without the button picture (pressing does nothing).

## 8. The lobby's results after a match (round LU, 2026-12-14; fork issue #73)

Back in the lobby, the Last match card of a race over heats ranked by points read DNF for every rider (the hub's rows
of a points match have no time, and the card did not read their `match_total`). It now shows each rider's total over
the heats ("18 pts"; Show gaps "-6 pts"), in the match's places: the same order and points as these standings after
the last heat. A trick format over heats shows its best or total score the same way. Details: HUB.md 48.1.
