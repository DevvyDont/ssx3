<!-- Published copy of the working note online/SPECTATORS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Spectators in lobbies: investigation and design (round SV, 2026-12-18)

Status: **design decided (section 8, the user's answers, 2026-12-18); implementation in rounds SV1 (game and
session) and SV2 (hub, hub client, lobby UI) for 0.9.6; SV2's part built (section 9), SV1's (section 10).** Round SV
wrote no fork patch. Bases: the fork's main at 0.9.5 (40dd6572, its code read in place), the workspace's 373bb64; the
experiments ran on a scratch clone at fork 88638429 (pc/net is the same as 0.9.5's for everything below). File:line
references are 0.9.5's.

**The ask** (the user, 2026-12-18): a lobby member sets themselves as a spectator, or the host sets others. A
spectator watches the riders without riding, gets no rating change and no match history entry. Uses: friends watch a
Showoff 1v1 and take turns; sitting out an event or two without leaving; tournaments with a production spectator or
two. If possible, a spectator doesn't take one of the 6 places: 6 riders plus a few spectators.

## 1. The verdict

**Feasible, and cheaper than it sounds: the netcode already has spectators, outside the 6 slots.** The race server
has taken spectator connections since round N1C (2 per race, tested with 2 and 6 humans, 0 bad hashes), and the replay
viewer (RP1) already shows a race this machine doesn't ride in. What is missing is the glue: the game showing a live
spectator as the replay viewer does, and the hub's lobby model, tokens and screens. A scratch prototype of the game
side (about 30 lines) watched a loopback race with the viewer's camera, HUD and controls, 684 hashes checked, 0 bad.

| Part | Verdict | Why (details in section 3) |
|---|---|---|
| Game side: watching with no rider of your own | **feasible; prototyped** | Today a spectator shows slot 0 as if it were its own rider (experiment E1). Loaded the replay viewer's way, it watches every rider with L1 / R1 (E2). Left: a watched computer's HUD panel, the results screen's own-row highlight, rumble, the pause menu |
| Netcode: the spectator's feed | **exists** | Confirmed frames only (no prediction, no rollback ring), joins at any time by the fast-forward, reloads itself on a hash mismatch, never votes or reports for the race. 3 s behind today; near-live tried too (E3) |
| Slots: spectators beyond the 6 | **feasible at every layer but the hub** | The descriptor lists riders only; the session's spectator entries come after the 6 slots; a spectator's token has slot 0xFF. Only the hub's lobby counts members against 6 (and Showoff against 2) |
| Hub: lobby model, tokens, start rules | **new work, medium** | No spectator concept yet; every race path uses `Race.humans`, which keeps spectators out of results by construction |
| Results, ratings, records, history, replays | **free by construction** | Spectators are never in `Race.humans`, the descriptor or the input log |
| UI | **new work, medium** | The rider scene keeps its 6 riders; spectators need a list, a toggle and the host's action |
| Compatibility | **fine with a feature flag** | The hub knows each client's features (X-SSX3-Features): only 0.9.6 clients can be made spectators; old clients never see them |

**Effort:** about 3 rounds for the first release (game, hub, lobby UI), 1-2 more for watching a running event and
tournament tools (section 5). **Questions for the user:** 8 (section 6).

## 2. What exists today

### 2.1 The race server's spectators (round N1C / N1F; SESSION.md 8, 10)
- **Outside the slots.** `kNetMaxSpectators = 2` connections besides the 6 human slots (pc/net/session.h:34-35); the
  server's table holds the slots, then the spectators (session.h:139). A spectator's entry is any free index past
  `kNetMaxSlots` (session.cpp:266-271, 323).
- **Tokens.** A connect token's slot byte is 0xFF for a spectator, with the flag `kSecTokenSpectate`
  (pc/net/secure.h:75, 82; secure.cpp:303-304); a secure server takes the place from the token, never from the message
  (session.cpp:239-246). The hub's `issue_token` writes the slot byte and a 0 flags byte (hub_stub.py:197-203): a
  spectator's token needs `slot=0xFF, flags=1` there (tools/online/token_check.py already issues them).
- **What a spectator does and doesn't do.** No inputs; it never holds the load, the go or the start
  (session.cpp:898, 917, 939, 989); its End match request is ignored (963); the bot never "takes" it (153); its frames
  say `ctrlFrom = -2`, watch (164). On the client, an accept as spectator sets control Watch (session.cpp:1747-1750):
  confirmed frames only, never predicted, no rollback ring (netgame.cpp:2563-2568 runs the results gate without a
  ring, ROLLBACK.md 13.1), 180 ticks (3 s) behind the server's estimated tick at +/-5% (session.cpp:2386-2398,
  `kNetSpectateLag`, session.h:36).
- **Late join and desyncs.** A spectator connects at any time: it loads and fast-forwards the server's frame log at up
  to 32x (a 3-minute race in about 2 s, DESIGN.md 4.6.2), sent by the bulk sender (1,600 frames in flight). A hash
  mismatch reloads it and fast-forwards again, up to 3 times, then it only logs (session.cpp:2041-2051,
  `kNetSpectatorResyncs`); it reports nothing that changes the race.
- **Tested:** SESSION.md 8.7 (a spectator from tick 5,365 under latency and loss: 484 hashes, 0 bad), 10 (3 and 6
  humans with a spectator: 0 bad), 12.6 (LX3: 6 humans, a spectator from 30 s with its own token: 575, 0 bad), 36.1
  (a goodbye between heats: `heat_start_check.sh --spectate`).
- **Who uses it today:** only tests (`SSX3_NET_SPECTATE=1`, read once from the environment: netgame.cpp:2887; the
  loopback scripts' `spect=` / `--spectate`). ROLLBACK.md 13.1's "spectator" is this connection: with no ring it runs
  the results gate alone (`PcRollbackGateOnly`), so it enters the results at the players' tick. The hub never issues a
  spectator token; a player's client after a second desync uses control Watch in place (DESIGN.md 4.6.3).

### 2.2 The game's spectator today: slot 0's view (experiment E1)
A spectator loads the race with no local slot: `PcRaceLoad(&d, -1)` (netgame.cpp:2572). Then `s.view = 0`
(race.cpp:1645): slot 0's rider keeps its view, its HUD and its local sounds (race.cpp:3064), and the camera follows
it. Every spectating feature asks for a local slot (`PcRaceLocalSlot() >= 0`: spectate.cpp:739, 760, 801, 871), so
none runs: no L1 / R1, no label, no nametags. E1's frames show exactly that: slot 0's camera, place and speed, then
"FINISH! 00:05:35" at slot 0's finish, as if the spectator had ridden it.

### 2.3 The replay viewer: the presentation a spectator needs (RP1, REPLAYS.md 12; RACE.md 13-17)
The viewer loads the race with a **real human slot as its local one** (netgame.cpp:1055), feeds every slot from the
log (that slot too: `PcRaceTickInput` reads the device only for a tick whose input isn't there yet, race.cpp:3528)
and keeps the game's pads neutral (race.cpp:389). Its presentation is spectating's, switched on by `PcReplayViewOn`
(replayview.cpp:466): from the first tick (spectate.cpp:811), L1 / R1 round every rider still racing, its own slot
among them (393), the watched human's HUD panel, nametags, the PA silent (RACE.md 16), the watched rider's own sounds
(RACE.md 17). The local-or-remote choice changes no simulation group (RACE.md 1, the swap test), so a machine may
present any slot.

### 2.4 The hub
- **The lobby:** `members` rows `[account, joined, ready, ready order]` (hub_stub.py:3403); at most `--lobby-max` (6)
  members and 2 in a Showoff (`lobby_cap`, 11644; the join, 12244-12249; the settings, 17885); a join while the event
  runs is refused (12249); the start needs everyone ready (17903-17905), the host counting as ready (3417), and the
  format's line-up (`LINEUPS`, 1872: Race and Jam 1-6, Showoff exactly 2).
- **The race:** `Race.humans` are the lobby's ready members in order (`start_race`, 4393). Everything follows them:
  the descriptor's slots, the AI fill (`6 - len(humans)`, 3518), the tokens (3827), race.ready / race.results (4079),
  rating (`len(humans) >= 2`, 3569), records, XP, history, replays' riders.
- **Clients' features:** each call carries X-SSX3-Features (the game sends `trackvote`: hubhttp.cpp:345; the hub keeps
  `acc.features`, 16727); the hub announces its own in /v1/status's `features` (17434; the client reads them,
  hubhttp.cpp:955).
- **The game's lobby screen:** 6 roster rows (hublobby.cpp:1242); a Showoff's rows 3-6 read "Showoff is a 1v1"
  (1339); the client keeps at most `kPcHubSlots` = 6 members (hub.h:31, hubhttp.cpp:922-927).

## 3. The questions, answered

### 3.1 The game side
**Can a client watch with no rider of its own?** Yes: load the race the replay viewer's way. The prototype (scratch,
~/ssx-scratch-backup/sv/proto_p1.diff): a spectator connection loads with a human slot as its presented one (its
inputs still come from the server's frames: the device is never read for it), and spectate.cpp treats a live
spectator as it treats the viewer (`PcReplayViewOn() || PcNetLiveSpectator()`, 7 sites; the PA's 1). Nothing in the
simulation changes.

**E2** (Linux loopback: the race server, a player in slot 0 on a pad script, slot 1 on the server's bot, a spectator
from the start; the software back end's frames): the spectator watched from race tick 0, switched by test picks and
L1 / R1 among humans and computers (BRAVO on AUTO, GRIFF, VIGGO, PSYMON, ELISE), faded on far switches (round SP),
took the watched human's HUD (1st/6, 68 mph) and label, passed on as riders finished, and ended with the race:
684 hashes checked, 0 bad; its standings equal the server's.

**What the engine needs, and what still breaks:**
| Need | Today | To do |
|---|---|---|
| A local view, a focus rider for audio and music, the HUD | the presented slot gives all three (the viewer's way) | which slot to present first (the leader, the host's pick: section 4.4) |
| Loading the course | as a rider's; a spectator never holds the go, so a slow PC catches up behind the loading screen (round RJ) | none |
| A watched computer's HUD | the panel stays the presented slot's (a computer has no `cRiderMetrix`, RACE.md 13.4): E2's frame watching GRIFF shows slot 0's place, points, speed and RECOVER prompt. A finished rider has the same today, but for a spectator it is a stranger's panel | hide the panel's rider parts while a computer is watched, or TODO.md (private notes)'s stand-in metrix |
| The presented rider's own finish | its FINISH message and end camera when watched (round CF's rules) | none |
| Rumble | routed to the local slot (race.cpp:1653): the spectator's pad buzzes for the presented rider (E3 / E4: 13,277 motor sets) | no rumble for a spectator |
| The podium and results screen | not checked in E2 (its spectator exited at the race's end): the game's own results treat the local slot as the player | check with frames; no own row for a spectator |
| The pause menu | the online one (Return, Options, Quit) | Quit reads "Stop watching" (back to the lobby); a spectator host's End match goes through the hub (`/end`), as the race server ignores a spectator's request (session.cpp:963) |
| A hub-started spectator | `g.spectate` comes only from the environment (netgame.cpp:2887): with the hub's token it would start a rollback ring and present slot -1 | take it from the accept (`acc.slot == kNetSpectator`) |

### 3.2 The netcode
- **The feed:** the server's confirmed frames, never predicted (no ring, no rollback, no corrections drawn). The delay
  is a choice (Q2):
  - **3 s** (today's `kNetSpectateLag`): a jitter buffer; the view never holds on a late frame.
  - **Near-live:** what a rider who has finished gets since round SR (a round trip + 3 ticks: session.cpp:2405-2410),
    which a play test showed as the smoothest view (PLAYTEST.md (private notes) 43). **E3 / E4** compared the two for a spectator joining
    60 s late under the server's conditioner (lat 65, jitter 10, loss 2%): near-live (12 ticks, 0.2 s) held 0 times,
    3 s held once for 16 ms; both 0 bad hashes (section 3.8). On that link near-live costs nothing; a worse link
    would show it as short holds (the picture waits for a frame), which the 3 s buffer hides.
- **Joining mid-event:** load + fast-forward, then the lag (E3: joined at server tick 2,450, watching 9.5 s after its
  connect, the load included). Between heats no frame closes, so a spectator connecting there waits for the next heat
  and gives up after 10 s of silence (SESSION.md 36.1, open).
- **Desyncs:** a mismatch reloads the spectator only (3 times, then it watches on unchecked). Spectators never vote or
  report on the race: the server's simulation is the race.
- **The server's cost per spectator:** no simulation; the frames it already builds, sealed and sent once more:
  about 8 kB/s at 2 riders (SESSION.md 9.7: 16.8 kB/s sealed for two clients), an estimated 15 kB/s at 6 riders,
  plus a burst at a late join. Four spectators: about 0.5 Mbit/s. The box's race cap (`--max-races`) is unchanged:
  spectators join races that run anyway.
- **What changes in the session:** the cap (`kNetMaxSpectators` 2 -> 4) and the transport's peers
  (`kNetMaxPeers` = 8: 6 humans + 2 spares, transport.h:31 -> 12, so handshakes still find a free peer); and **a
  spectator's entry is freed only by 30 s of silence before the start** (session.cpp:994-998): one who stops
  watching and comes back mid-race takes a second entry. It should be freed on its goodbye or silence, or reclaimed
  by its token id, as a slot's is.

### 3.3 Slots
Spectators sit outside the 6 rider slots everywhere below the hub: the descriptor (riders only; humans + AI <= 6), the
session (entries after the 6 slots), the token (slot 0xFF), the input log (spectators send nothing), the AI fill
(spectators aren't humans, so a Race with AI fills the empty places as today). **Only the hub counts members against
the 6.** Recommended cap: **6 riders + 4 spectators = 10 in a lobby** (Q1); Showoff 2 riders + 4.

### 3.4 The hub
- **Model:** a `spectator` flag per member row. Self: a toggle any time the lobby is open. The host: "Make
  spectator" / "Make rider" in the member's action sheet (Q3). Changing either way clears that member's ready. A
  spectator needs no ready; the host can be a spectator (a tournament's production host) and still starts and ends
  the event.
- **Start:** the riders ready, and the format's fewest riders (Race 1, Jam 1, Showoff exactly 2), spectators not
  counted. A Showoff lobby holds 2 riders + spectators, so the 1v1 "take turns" case is: the match ends, back in the
  lobby, a rider and a spectator swap (themselves, or the host does), Start.
- **Heats and turns:** a heats match runs in one race server with fixed slots, so nobody swaps between heats; turns
  happen between matches. An automatic rotation (winner stays on, or a queue) is a later tournament tool (Q5).
- **Free Ride:** spectators allowed (any rider, the far-switch fade).
- **Matchmaking:** private lobbies only (Q4). A match lobby (TRACKVOTE.md) is formed for its riders, rated, with no
  host; sitting out there would leave holes. Quick Match and ranked never make spectators.
- **Parties:** a party still joins whole; its members take free rider places first, the rest come in as spectators
  (Q7). A party's leader making the lobby is unchanged.
- **Invites and joins:** a join into a lobby whose 6 rider places are full but whose spectator places aren't comes
  in as a spectator (a toast: "Joined as a spectator."). Joining while the event runs: today refused;
  with spectators it can join and watch live (the server takes spectators at any time), in the second step (Q6).
- **Presence:** a lobby's `riders` keeps counting riders, plus `spectators`; a spectator in an event reads
  "Spectating" with the course (presence_json, 11698).
- **The race:** `Race.spectators` beside `Race.humans`: a spectator token each (`slot=0xFF, flags=1`, the account's
  id), race.ready with `"spectate": true`, race.results at the end (no XP, no rank change), Watch again (the token
  again, as Rejoin Race does), and the lobby after the race as today.

### 3.5 Results, ratings, records, history, replays
- **Left out by construction:** spectators are never in `Race.humans`, so never in the descriptor, the standings, the
  records (`race_riders`, runs, boards), the rating (`len(humans) >= 2` counts riders only), XP, levels or the match
  history. A lobby of one rider and three spectators is one human: unrated, as a solo run is today.
- **At the finish:** the game's podium and results screen as a finished rider sees them (no own row), then the lobby
  and its Last match band, the same as everyone's.
- **Replays:** the match's replay code shows on their Last match band like everyone's, with Save; the match is not
  added to their own recent replays (theirs are matches they rode).

### 3.6 The UI
- **The lobby:** the rider scene keeps its 6 riders (spectators have no 3D figure). The roster keeps its 6 rider rows;
  below them a **Spectators** strip lists up to 4 names (each opens the action sheet). In a Showoff the 4 unused rows
  (today "Showoff is a 1v1", hublobby.cpp:1339) can hold them instead.
- **Who is watching:** the Spectators strip in the lobby; a count on the loading screen ("2 spectating") (Q8).
- **The toggle:** a button beside Ready: "Spectate" for a rider, "Ride" for a spectator. The host's action sheet adds
  "Make spectator" / "Make rider".
- **During the event:** the replay viewer's spectating without its replay controls: "SPECTATING <NAME>" in the slot's
  colour, L1 / R1, the nametags; the pause menu's Stop watching (and End match for the host).
- **Words:** "Spectate", "Spectator", "Spectating", "Ride". Not "Watching": since round ML that word means a rider
  watching the last match's replay from a match lobby (hublobby.cpp:209).

### 3.7 Compatibility
- **0.9.5 clients:** the hub's build gate accepts the previous build while testers move (OPS.md (private notes) 12.1 step 9). The hub
  lists spectators in a separate `spectators` array, so an old client's roster (at most 6 `members`, hubhttp.cpp:922)
  stays exactly the riders; it doesn't see the spectators. Only a client whose X-SSX3-Features says `spectate` can be
  made a spectator ("Update the game to spectate"); a 0.9.6 client shows the toggle only when /v1/status's features
  say the hub has spectators.
- **The race server:** protocol unchanged (spectators exist since protocol 2); the hub runs the current release's
  server anyway.
- **Replays:** unchanged. Spectators are not in the input log; old codes play as before.

### 3.8 The experiments (what was run)
All Linux, scratch clone, -O2 (`host_build.py --opt 2`), plain UDP on loopback, the race server + a player (slot 0,
a pad script: forward, jumps, grabs, boosts) + a spectator; slot 1 never connects (the server's bot, AUTO); Snow Jam,
2 humans + 4 AI. Scripts in ~/ssx-scratch-backup/sv/scripts (svlb.sh, e34.sh). Frames stay on this PC.

| Run | Build | Spectator | Result |
|---|---|---|---|
| E1 | fork 88638429 | from the start, today's code, software frames | slot 0's view as its own (camera, HUD, slot 0's FINISH); no spectating; 684 hashes, 0 bad |
| E2 | + the prototype | from the start, `SSX3_NET_SPECTATE_VIEW=1`, picks and L1 / R1 | watches every rider (humans' HUD, computers' camera and strip), fades, passes on at finishes; 684 hashes, 0 bad; standings = the server's; 3 holds (502 ms, at the start) |
| E3 | + the prototype | joins 60 s late (server tick 2,450), near-live (12 ticks), the server's conditioner lat 65 / jit 10 / loss 2% | watching 9.5 s after its connect (the load + 2,983 ticks fast-forwarded); 0 holds; 690 hashes, 0 bad; switches as E2 |
| E4 | + the prototype | the same, 3 s (180 ticks) | watching after 9.4 s; 1 hold (16 ms); 684 hashes, 0 bad |

Null graphics for E3 / E4 (no frames). Both spectators logged "the game set a motor above 0 13,277 times": the
presented slot's rumble, which a real pad would feel (E1, with no presented slot, has none). Kept frames (this PC
only): ~/ssx-scratch-backup/sv/final/shots/ (E1: slot 0's view and its FINISH; E2: a watched human, a watched
computer with slot 0's panel).

## 4. The proposed design

### 4.1 The model
A **spectator** is a lobby member with `spectator: true`. It is outside the 6 rider places: a lobby holds up to 6
riders (Showoff 2) and up to 4 spectators (Q1). It rides nothing, readies nothing, and appears in no result. Private
lobbies only (Q4).

### 4.2 The hub (tools/online/hub_stub.py)
- Lobby rows gain the flag; `lobby_cap` becomes two caps (riders, spectators); `lobby.json` sends `members` (riders,
  as today) and `spectators` (new), so old clients see the riders exactly.
- `POST /v1/lobbies/{id}/spectate {on}` (self) and `{member, on}` (the host); a client without the `spectate`
  feature can't be made one. A rider turning spectator, or the reverse, loses its ready; a rider place must be free
  to ride.
- Start: riders ready, the line-up counted on riders; spectators get race.ready with a spectator token; joins fall
  back to spectator when the rider places are full; a party joins whole across both.
- `Race.spectators`: tokens, race.ready (`spectate: true`), race.results (no XP), Watch again; presence's
  `spectators` and "Spectating".
- Self-test: the caps, the toggles, the host's action, the start rules (Showoff 2 + spectators), an old client's
  view, party and invite joins, the results' rows (no spectator anywhere in records, ratings, XP), a loopback race
  with a spectator through the stub (hub_check).

### 4.3 The race server and session (pc/net)
- `kNetMaxSpectators` 4 and `kNetMaxPeers` 12 (the tables are small: rings of 256 ticks per entry).
- A spectator's entry freed on its goodbye or silence mid-race, or reclaimed by its token id (Watch again).
- The lag (Q2): near-live by SR's rule, or 3 s.
- Between heats: a spectator connecting in the gap is told the next heat's start (SESSION.md 36.1's open item;
  needed only for watching a running event, step 2).

### 4.4 The game (pc/net, pc/hub)
- The live spectator: the prototype's load (a presented slot, inputs from the frames) and spectate.cpp's viewer
  rules, taken from the accept, not the environment; the first rider shown: the leader once the race starts (the
  presented slot is the first rider until then).
- A watched computer: the panel's rider parts hidden (or the stand-in metrix); no rumble; the results screen with no
  own row; the pause menu's Stop watching and the host's End match through the hub.
- The hub client: the `spectators` array, the toggle, the action sheet entries, race.ready's `spectate`, Watch again
  in place of Rejoin Race, the `spectate` feature header.
- Checks: a loopback race with spectators at 2 and 6 riders (hashes, standings, frames), a Showoff, a 2-heat Jam, a
  Free Ride, a late join, a spectator host's End match, the classic gate untouched (all of it host-only, inert
  offline), net_selftest with 4 spectators.

### 4.5 The UI (pc/hub/hublobby.cpp)
Section 3.6: the roster's 6 rows unchanged, the Spectators strip (a Showoff's spare rows), the toggle beside Ready,
the host's actions, the spectating HUD without replay controls, the words.

## 5. The effort and the order

| Round | What | Size |
|---|---|---|
| SV1 (game + session) | the live spectator from a hub token (the viewer's presentation, the computer panel, rumble, results row, pause menu), the cap 4, the peers 12, a spectator's entry freed, the lag; loopbacks with 1-4 spectators | M (1 round) |
| SV2 (hub) | the lobby model, caps, toggles, the host's action, start rules, tokens, race.ready / results, joins, parties, presence, the feature gate; the self-test and hub_check | M (1 round) |
| SV3 (lobby UI) | the Spectators strip, the toggle, the action sheet, the in-event words; the Fake hub's cases | M (1 round; may share with SV2's client half) |
| Later: SV4 | join a running event and watch live (the between-heats gap), Spectate from Friends / presence | S-M |
| Later: SV5 | tournament tools: an automatic Showoff rotation, a clean feed (HUD and nametags off) for a production spectator, the game's replay cameras for spectators (REPLAYS.md 5.3), a spectator count for riders | M |

**Ship first (0.9.6):** SV1-SV3: private lobbies, spectators beyond the 6 (cap 4), self and host toggles, watching
from the event's start. Sitting out and the beyond-6 places come together: below the hub the extra places are free,
so a "sit out inside the 6" step would cost nearly the same and be thrown away. **Later:** SV4, SV5.

## 6. Questions for the user (each with a recommendation)

1. **How many spectators can a lobby hold, besides its riders?** (a) 2 (8 in all) (b) **4 (10 in all), recommended:**
   a 1v1 with friends taking turns, or 6 riders plus a production spectator or two (c) 6 (12 in all).
2. **How far behind the riders does a spectator watch?** (a) **Near-live (about a fifth of a second, what a finished
   rider sees today), recommended** (b) 3 s behind: smoother on a poor connection, the netcode's current spectator
   default (c) a setting, near-live by default.
3. **Who can move whom?** (a) **Anyone themselves; the host anyone, both ways, recommended:** the host runs the
   turns (b) anyone themselves; the host may only make others spectators (riding is the member's own choice) (c) only
   the host.
4. **Where can you spectate?** (a) **Private lobbies only, recommended** (b) also a match lobby's next match (sit out
   one; its matches are rated and formed for its riders) (c) also as a spectator from matchmaking.
5. **Showoff turns:** (a) **swapped by hand between matches (a rider and a spectator, or the host), recommended for
   0.9.6** (b) automatic: winner stays on, the next spectator rides (c) automatic: a queue, both riders rotate out.
6. **Joining a lobby while its event runs:** (a) join and wait in the lobby for the next event (b) **join as a
   spectator and watch the running event live, recommended (the second step, SV4)** (c) refused, as today.
7. **A party, or an invite, into a lobby whose rider places are full:** (a) **the rest come in as spectators,
   recommended** (b) refused unless every member can ride.
8. **Can riders see who is watching?** (a) **a spectator list in the lobby and a count on the loading screen,
   recommended** (b) also on the race HUD (c) only in the lobby.

## 7. Risks and open items
- **The presented slot.** A spectator shows one rider's slot as its own (the viewer's way). The simulation never
  reads it (RACE.md 1's swap test; E2's 0 bad hashes), but every "local player" presentation path then shows that
  rider: section 3.1's table lists the ones found (panel, finish, rumble, results row); the round should look for more
  with frames at each phase (intro, countdown, finish, podium, results, heats' card).
- **A watched computer's panel** is the larger of those (TODO.md (private notes)'s stand-in metrix item); hiding the rider parts is
  the small fix.
- **Bandwidth at a late join:** the bulk sender's burst (1,600 frames in flight) for each joiner.
- **The between-heats gap** (SESSION.md 36.1) only for joins during a heats match.

## 8. The user's decisions (2026-12-18)

1. **The cap:** 4 spectators beyond the rider places (a lobby of 10 at most: 6 riders, Showoff 2, plus 4).
2. **The delay:** near-live (about a fifth of a second, as a finished rider watches today).
3. **Who moves whom:** anyone themselves; the host anyone, both ways.
4. **Where:** private lobbies only.
5. **Showoff turns:** swapped by hand between matches for 0.9.6 (automatic rotation with the tournament tools later).
6. **Joining a running event:** join as a spectator and watch it live (SV4, after the first version).
7. **A party or an invite into full rider places:** the rest come in as spectators while spectator places are free.
8. **Who is watching:** a spectator list in the lobby, a count on the loading screen, **and on the race HUD a small
   eye icon with the number of spectators watching that rider** (each rider sees how many watch them, as some
   shooters show it), hidden when it is 0. So the server needs each spectator's watched rider: a presentation-only
   message, never hashed.

## 9. Round SV2: the hub, the hub client and the lobby UI (2026-12-18)

Built on fork 0.9.5 (40dd6572) beside round SV1 (the game and session side, its own clone). HUB.md 71 has the code
map; this section is what a spectator now gets.

**The lobby.** A private lobby holds its riders (6, Showoff 2) and up to 4 spectators (`--lobby-spectators`, 0 off).
`lobby.updated` keeps `members` as the riders only and adds `spectators` (the same member rows with `spectator: true`,
no slot, never ready) and `spectator_places`; an older client reads the riders exactly as before and never sees a
spectator. A match lobby has no spectator places (`spectator_places` 0; spectate refused "Spectating is for private
lobbies."). A client spectates only if it sends the `spectate` feature (X-SSX3-Features; 0.9.6 sends `trackvote,
spectate`): a 0.9.5 client can't be made one and is never placed as one.

**Moving.** `POST /v1/lobbies/{id}/spectate {on}` moves you; `{on, member}` is the host's move of anyone, both ways
(decision 3). A move loses the ready, needs a free place on the other side, and is refused during an event. The words
(each a toast in the game): "Only the host can do that.", "The event is under way.", "The spectator places are full
(4).", "The rider places are full." (Showoff: "Showoff is a 1v1: it has its two riders."), "Update the game to
spectate." / "NAME needs the newest game to spectate.", "You are spectating." (a spectator's ready).

**Joining.** A join, a lobby invite or Join from Friends takes a rider place while one is free and the lobby is open;
otherwise a spectator place (decisions 6 and 7), for a client that spectates; otherwise the old words ("That lobby is
full.", "That lobby's event is under way. Try again after it."). A party comes in whole across both: members whose
client can't spectate take the rider places first, then the party's order, the rest spectate; it is refused when the
riders' and the usable spectator places together are too few ("That lobby has 2 open spots: your party is 3.").
Presence: a lobby's count is its riders, `spectators` beside it when there are some; a friend spectating shows
"Spectating: COURSE"; a friend's running private event is joinable (as a spectator) while it has a spectator place
and admits you.

**The start.** Start needs every rider ready (spectators ready nothing) and counts riders only: a Showoff starts with
its 2 riders plus any spectators, a Race with up to 6 plus 4. A spectator lacking the lobby's Track Packs track holds
the start as a rider does (its game loads the course). Each spectator gets `match.found` (`spectate: true`,
`spectators` N) and `race.ready` with a spectator token (slot byte 0xFF, flag 1 in both token parts:
pc/net/secure.h's kSecTokenSpectate), `slot: 255`, `spectate: true` and the spectator count. A member joining during
the event is a spectator at once: `match.found` and, once racing, `race.ready`. A spectator who leaves the lobby
leaves the race's spectators. `me.active_spectate` gives Watch again (the same token again).

**The results.** A spectator is in no result row, rating, record, XP or match history; it gets `race.results` with
`spectate: true` and no `xp`.

**The game (pc/hub).** The roster's 6 rows are the riders; the rider scene shows only riders. Under the button, the
Spectators strip ("Spectators", "N of 4", two columns of names; Select opens the action sheet); a Showoff lists its
spectators in its 4 spare rows instead. Spectate (or Ride) sits beside Ready or Start; a spectator who doesn't host
has Ride as its one button ("Spectating", greyed, while the rider places are full). The host's action sheet on a
member adds Make spectator or Make rider (the sheet also when social is off). Toasts: "Joined as a spectator.", "The
host made you a spectator." / "...a rider." (your own switch says nothing). Watch again replaces Rejoin event (the
lobby's button and the Play tab's tile). The loading screen's riders box says "N SPECTATING"; a spectator's own
loading screen marks no slot as this PC's. race.ready's `spectate` hands slot 0xFF to `PcNetHubConnect`: SV1's
session accepts it as a spectator (before SV1, pc/net refuses it: "pc/net refused the session", a popup without
AUTO's words).

**Checks.** hub_stub.py --self-test: every suite OK (19; the new spectators suite: caps 6 + 4, the old client's view
and refusals, the toggles and the host's moves, a 6 + 4 start with the tokens opened, race.ready and the descriptor's
humans 6, Watch again, a spectator leaving mid-event, a join while racing and while loading, presence and Join from
Friends, the results with no spectator in rows, records, ratings, XP or history, Showoff 2 + 3, a party of 3 into 2
free places, invites, the match lobby untouched). A Linux loopback (the stub with a stand-in race server, two
HTTP-only riders, one game client hosting): the host spectates, starts with the two riders, the hub logs the start
with one spectating and race.ready, the client gets slot 255 with a token and, without SV1's pc/net, the refused
session. Fake hub frames (`online_fake=spectators[:full|moved|showoff|watch]`; this PC only).

**Open (SV1 / later).** The live watching itself, the HUD eye and the in-event words are SV1's. Not done: a
spectator count for riders outside the loading screen and the HUD (SV5); Spectate from a matchmaking match (decision
4: never).


## 10. Round SV1: the game and the session (2026-12-18)

Fork patch on round SV2's (fork 19967c4e), host build only (the PS2 build is byte-identical). The hub side (tokens,
race.ready's `spectate`, the lobby; section 9) is round SV2's; the contract between them is `PcNetHubConnect`'s slot
(10.1), checked end to end through the hub stub (10.6).

### 10.1 A live spectator, from the accept
- **The role comes from the race server's accept** (its slot `kNetSpectator`, 0xFF), never from the environment
  alone: on a secure server the connect token decides (a spectator token: slot 0xFF and `kSecTokenSpectate`), so a
  client given a spectator token watches whatever it asked for (`[net] client: the accept says spectator`).
  `SSX3_NET_SPECTATE=1` stays as the plain test mode's way to ask.
- **The hub's hand-off:** `PcNetHubConnect(server, token, bytes, slot)` takes slot 0xFF (or -1) as a spectator: no
  slot asked for, the session marked to watch (pc/net/netgame.cpp). Round SV2's hubrace.cpp passes race.ready's slot.
- **The load** (netgame.cpp `ClientFrame`): the race loads with a human slot *presented* (slot 0; the test knob
  `SSX3_NET_SPECTATE_SLOT=N`), as the replay viewer loads a replay: its camera, HUD panel and sounds start on that
  rider, and every slot's inputs come from the server's confirmed frames (the device is never read for it; a
  spectator runs no rollback ring). Then `PcRaceSetSpectator(1)` (pc/net/race.cpp): the race knows it is a
  spectator's until the next load, so the flag outlives the session into the podium and the results.
- **The presentation** is spectate.cpp's replay viewer's (`Viewer()`: the replay viewer or a live spectator): L1 / R1
  from the first tick through every rider by place, the test picks, the fades between far riders, passing on when the
  watched rider finishes. The label reads `SPECTATING <NAME>` in the rider's colour, with the L1 / R1 buttons.
- **The first rider:** the presented slot until the race's start (AI state Race), then the leader, unless the
  spectator pressed first (`[spectate] race tick 180: the race's start: the leader is rider N (shown | the presented
  one | the spectator chose)`). Free Ride and a Showoff have the same rule.
- **Near-live** (pc/net/session.cpp `CliRate`, control Watch): a round trip plus `kNetFinishLag` (3) ticks behind the
  server's estimated tick, as a finished rider has watched since round SR (was `kNetSpectateLag`, 180 ticks). On
  loopback: `watching 4 ticks behind the server`. `SSX3_NET_SPECTATE_LAG=N` (tests) holds N ticks.
- **A hub race's spectator that desyncs** watches on unchecked (`PcNetClientWatchOn`) instead of leaving the race:
  no reload in place exists for a hub race, and a spectator reports nothing that counts.

### 10.2 What the presented slot leaked, and the fixes
A presented slot is "the local player" to every presentation path. Each one found, with frames at each phase
(10.6):

| Path | Before (the prototype) | Now |
|---|---|---|
| A watched computer's HUD panel | the presented rider's place, speed, points, boost meter and uber over a computer (a computer has no `cRiderMetrix`: the panel stays on the presented rider) | hidden: hook `net_panel_flags` (the HUD draft's `currRenderFlags`, pc/net/spectate.cpp) clears the panel's flags while a spectator watches a computer; the race clock and the course strip (the watched rider's, round SU) stay. A watched human (AUTO too) shows its own full panel |
| Rumble | the presented rider's | none: the pad routed nowhere (`PlatInputRouteRumble(-1)`) |
| The results screen's own row | the presented slot's row marked | no row marked (`net_results_highlight`) |
| The heat card's yellow row, the standings' own row and pulse (pc/net/match.cpp) | the presented slot's | none (`PcRaceOwnSlot()`: -1 for a spectator) |
| Free Ride's "Press L1 to reset" | offered to the presented rider | never (frprompt.cpp) |
| The PA | spoke | silent, as in a replay (announcer.cpp: "a spectator") |
| The loading screen's "you" row | the presented slot | none (round SV2's hubload.cpp: `PcHubSpectating()`) |
| The watched rider's sounds | | already the watched rider's (round SS) |

Looked at and right as they are: the finish message (round CF's: never the presented rider's over another), the
podium (the course's), the music, the render smoothing (a spectator's riders are never predicted), the Jam / Showoff
score panel (the watched rider's: format.cpp `ViewSlot`), the intro's "press X to skip" (a local fast-forward to the
barrier, as for a rider).

### 10.3 Leaving
- **Stop Watching:** a spectator's pause menu (Return, Options, Quit) labels its Quit row `Stop Watching`. It sends
  the goodbye at once (the server frees the place: 10.4) and leaves the race as a rider's Quit does (`PcRaceLeave`;
  in a hub race the hub's return to the lobby).
- **A spectator host's End Match:** the row shows when the hub's lobby says this member is the host (`PcHubLobbyYou()
  ->host`; the descriptor's host slot names a rider). Its Yes asks the hub (`PcHubLobbyEnd`, POST
  `/v1/lobbies/{id}/end`), since the race server takes no END request from a spectator (session.cpp). The hub's side
  of that end is round SV2's.

### 10.4 The session
- `kNetMaxSpectators` 4 (was 2), `kNetMaxPeers` 12 (6 riders + 4 spectators + 2 spares; was 8). The fifth spectator
  is refused (`kNetRejectFull`, "the event is full").
- **A spectator's place is freed** on its goodbye (`[net] server: spectator N left (its goodbye): its place is free`)
  or after 10 s of silence mid-race (`kNetSpectatorGoneMs`; before the start the 30 s rule as for every client), and
  **reclaimed** by its token id, or its player id, when it comes back without a goodbye (a crash, a new process:
  `watches again (spectator N: its place kept)`): one person never holds two places.
- **A late join** loads and fast-forwards the server's frame log, then watches near-live (10.6, run b7).
- **Between heats (today, SV4's):** a spectator that connects while a heats match is between heats gets no frames
  until the next heat starts (no tick closes there; SESSION.md 36.1). The usual 5 s card is shorter than the 10 s
  silence rule, so it watches heat 2; a longer gap (a slow player's barrier) makes it give up.

### 10.5 The eye count (section 8, Q8)
- **Protocol 14** (pc/net/protocol.h): `kNetMsgWatch` (15, spectator to server: the rider it shows, one byte, 0xFF
  none) and `kNetMsgWatchers` (16, server to every client: each rider's spectator count, 6 bytes). WATCH is sent at
  once on a change and every 500 ms from the accept to the race's end; WATCHERS at once on a change and every 1 s.
  Both are resent rather than acknowledged, and presentation only: never in a hash, the input log, the frames or the
  results.
- **The spectator** (spectate.cpp) reports the rider it shows (its choice, else the presented one) through
  `PcNetWatchReport`; **the server** counts each spectator's rider (`[net] server: spectators watching each rider: a b
  c d e f`); **a rider's client** keeps the counts (`PcNetWatchers()`: its own rider's).
- **The HUD:** an eye chip right of the race clock, on its line (pc/ui: a dark pill that reads over snow, a ringed
  eye and its iris, the number). The corners hold the place, the points and the uber meter, and under the clock the
  game shows its combo ("2X COMBO"): the first tries, under the points and under the clock, sat on the uber meter's
  label and on the combo. Shown while the race HUD draws, up to the results; hidden at 0, for a spectator or a replay
  and with the HUD off (`[spectate] race tick T: the HUD's eye count: N watching`).
- **Old clients:** the race server refuses another build or protocol version (`kNetRejectBuild`, `kNetRejectVersion`),
  so a 0.9.5 client never meets these messages; an unknown type would be dropped anyway (`PcNetReadHead` reads types
  past its last known as 0).

### 10.6 Proof
Linux loopbacks (scratch scripts, not in the fork): a secure race server, rider clients and spectators with their
own connect tokens (a spectator token never with `SSX3_NET_SPECTATE`), software frames. Every client 0 bad hashes,
every standings line equal to the server's, every spectator 4 ticks behind the server.

| Run | Set-up | Result |
|---|---|---|
| a1 | Race, 2 humans (1 rider client), 1 spectator | the accept's role (`the accept says spectator`); 451 hashes, 0 bad |
| b1 | Race, 2 humans + 4 computers, 1 spectator kept to the results; it watches computer 3, R1, rider 1 | 501 hashes, 0 bad; a computer's panel hidden (clock and strip kept), P2 AUTO's full panel; finish, podium, the results with no row marked |
| b2 | 6 humans (2 rider clients, 4 AUTO), 4 spectators | 495 hashes, 0 bad on all 6 clients; 7 standings equal; spectator 4 on P5 AUTO, its full panel |
| b3, b3b | the eye count: 3 spectators moving between riders | 501 / 436 hashes, 0 bad; the rider's count 3, 2, 1, 0 (hidden), 3 (`spectators watching each rider` on server and client alike) |
| b4 | Showoff (Big Air), 2 riders, 1 spectator | swapped to P2 by hand (R1), back to P1 at P2's finish; 83 hashes, 0 bad |
| b5 | Jam (Super Pipe), 2 heats, 2 spectators | the heat card with no row of its own, heat 2 watched; 201 hashes, 0 bad |
| b6 | Free Ride, 6 humans (2 connected), 1 spectator, a 150 s session | no reset prompt; 299 hashes, 0 bad; the session's end points equal on all 4 |
| b7 | a late join (70 s in), a spectator's Stop Watching and a new process with its token | joined at server tick 2,816, watching from 3,363 after 9.7 s; Stop Watching at 7,000 (the server: `spectator 1 left (its goodbye): its place is free`), back at 7,965, watching after 12.7 s; 501 / 240 / 501 hashes, 0 bad |
| e1, e3 | through the hub (10.6.1) | race.ready's slot 255 accepted as a spectator; 485 / 180 (e1) and 467 / 467 (e3) hashes, 0 bad; the standings of the race server, the rider and the spectator equal |

net_selftest (Linux and win32): every scenario passed, the two new ones included (4 spectators with a crash, a
reclaim and a goodbye; a fifth refused). Frames: the shots of this round (this PC only). Gates (RULES_R081) on the
final tree: elf_check (the asm-only build's checksum, the hybrid build byte-identical), the determinism audit 0 at -O0
and -O2 on both hosts, traps 0, ODR in its baseline, fmt 0 short, override 0 findings, pun at baseline; the win32,
Linux and server builds link.

#### 10.6.1 Through the hub
`tools/online/hub_stub.py` running real race servers (the dedicated server build), one HTTP-only rider
(`hub_bots.py`), a game client A that hosts lobby K7M2QA and rides, and a game client B that joins and spectates
(SSX3_HUB_TEST steps; both hidden Linux clients, software frames).
- **e3 (the final tree):** B joins as a rider, spectates (2 riding, 1 spectating), A starts; both get race.ready, B's
  with slot 255 and the spectator token. Match found reads "Ready - spectating" for B (HUB.md 72), the loading screen
  "1 SPECTATING" for both, no row marked as B's. B watches near-live (4 ticks behind) from the presented slot (A),
  then rider 1; A's eye count logs 1 watching, hidden, and so on as B moves. B's Stop Watching at race tick 5,200:
  the server frees its place (its goodbye), A's count hides, B is back in the lobby with Watch again; Watch again (the
  hub's rejoin, the same token) loads and fast-forwards, watching from tick 6,766 after 16 s, to the end.
- **e1:** B signed in later and joined while the event loaded: a spectator at once ("spectates from the loading"),
  race.ready, watching; Stop Watching back to the lobby (Watch again shown). It found the eye chip's first place
  under the clock on the game's combo (10.5).

### 10.7 Left
- **A join between heats** (SV4's, 10.4).
- **A watched computer's panel** shows only the clock and the strip (a computer has no `cRiderMetrix`; a stand-in
  would show its place and speed).
- ~~The pause menu's help line~~ **done (round SVH):** online, `pause_menu_help` (cOVTemplate_PauseMenu::onWidgetEvent,
  a row's focus) sets Quit's line to "Back to the lobby." (a rider's Quit and a spectator's Stop Watching) and End
  match's to "End the match for everyone."; it was the game's "Quit out to title screen.".
- **The eye chip's place** wants the user's eye (right of the race clock, 10.5).
