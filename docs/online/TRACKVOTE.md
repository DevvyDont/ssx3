<!-- Published copy of the working note online/TRACKVOTE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Track vote and the match lobby: design v2 (2026-12-17; implementation approved: rounds TV1 hub, TV2 game)

The user's idea: matchmaking's riders vote on the course, between **2 courses and Random**. The vote's time also
gives other searchers a little longer to join. **v2** carries the user's answers to v1's Q-TV1..5 and adds the second
half: after a match, the riders go back to a **match lobby** to go again together instead of the group breaking up.
The hub's half is built (round TV1, section 11; its API: HUB.md 63); the game's screens are round TV2's. Everything
ships together in one release (no hub-only phase first). The questions are answered (section 10).

## 1. Today

- **The course:** Quick Match never picks one. `queue_track` (tools/online/hub_stub.py) takes each event's first
  location every time: every Race is Snow Jam, every Big Air is Crow's Nest, every Super Pipe The Junction, every
  Slopestyle R&B. It was round OL1b's placeholder, and the Matchmaking sheet (HUB.md 57) has no Courses row because
  the hub has no casual course pool. Private lobbies are unaffected: the host picks.
- **The event:** each event a rider ticks is its own queue. A match forms in one of them, and a tie between them is a
  fair draw (round MM). The box's week: 4 Big Air, 2 Super Pipe, 1 Slopestyle, all Showoff. A Jam waits `--ai-fill`
  (60 s) for a third rider, so two searchers always get a Showoff first.
- **The timing:** Searching, then Match found (5 s: the line-up, the course, no accept step), then Loading. A Race
  forms at 6 humans, or after 60 s with whoever is searching plus AI; a Jam after 60 s with 2+; a Showoff at 2.
  *(Round MF: every format forms at 2 humans, the format a fair draw: section 13.)*
- **After a match:** Quick Match's Race Again, a yes / no vote (`--vote`, 20 s). The yes voters get a new match, and
  everyone else is out. A private lobby already goes back to its lobby, with the results on its card (HUB.md 2.3).

## 2. The flow

Searching -> **Match found: the vote** (15 s) -> the winner (2 s) -> Loading -> the race -> the results ->
**the match lobby** (Go again or Leave) -> the next vote, with the same riders plus anyone matchmaking adds -> ...

The vote replaces Match found's 5 s countdown on the same screen. A match takes about 12 s longer to start than
today.

**The rider scene stays** (the user asked to keep the lobby's look, 2026-12-17; UX1 2.1: the stage is the screen):
- **The vote** keeps Match found's staging (HUB.md 17.3, which the user asked to keep): the matched humans stand either
  side of the centre card, with their name tags. The card grows to hold the line-up and the three track cards. A
  joiner's rider appears in its spot when loaded.
- **The match lobby** keeps the lobby's hero shot (HUB.md 19): your rider large in the middle, the others behind the
  panels' glass, the camera following the roster's focus. The Last match card with Go again and Leave takes the race
  card's place on the left, and the roster with each rider's state is on the right.

## 3. The ballot

A ballot is **2 tracks and Random**. A trick event belongs to its track: Crow's Nest is always Big Air and The
Junction always Super Pipe. So for Jam and Showoff the ballot is a track select, and the event comes with the track.

### 3.1 The pools: as many tracks as possible (Q-TV1)

| Format | Tracks |
|---|---|
| Race | SSX 3's 5 race courses (Snow Jam, Metro-City, Ruthless Ridge, Intimidator, Gravitude); the backcountry peaks' races (Happiness, Ruthless, The Throne); the **marathons** Peak 1, Peak 2, All Peak; Track Packs race courses |
| Jam | the trick tracks of every event all its riders ticked: Slopestyle (R&B, Style Mile, Kick Doubt, **and the backcountry peaks**: a backcountry trick event is Slopestyle without multipliers or pickups), Big Air (Crow's Nest, Launch Time, Much-2-Much), Super Pipe (The Junction, Schizophrenia, Perpendiculous); the **marathons**' Jam on Peak 1, Peak 2, All Peak; Track Packs trick courses |
| Showoff | as Jam, without the marathons |

- **Track Packs:** a pack's course is in the pool when every human in the match has that pack in the same conversion
  (the hub knows: `pack_need`). There is no setting: the pool is everything the match can ride. *(Rounds BC1, BC1b: each
  under its kind's event: both Untracked with the backcountry peaks, Trick Tutorial with Big Air; the rest race courses
  and Slopestyle.)*
- **The events a match can draw** are the ones every rider ticked in Matchmaking's Trick events (Slopestyle, Big
  Air, Super Pipe; Slopestyle now includes the backcountry). So Jam and Showoff no longer queue per event. Each format
  is one queue, and two riders match when their ticked events overlap (section 9).

### 3.2 Drawing the two tracks

- The draw leaves out each human's last 2 matchmaking tracks, and the track the match lobby just raced, as long as at
  least 2 tracks are left. Otherwise it draws from the whole pool.
- **Marathons are rarer:** at most one marathon card on a ballot, and about 1 ballot in 6 shows one (a hub setting,
  `--marathon-share`, default 0.15). Riders mostly want the shorter events.
- Everything else is an even draw from the pool.

### 3.3 Random (Q-TV4)

Random is a track **not on the ballot and never a marathon**, drawn when the vote ends and shown in the reveal. A
marathon is ridden only when it's voted for.

## 4. Voting (Q-TV3)

- Each human has one vote and can change it until the end. AI riders don't vote.
- Each card shows its voters live: the riders' name chips, and a count when chips don't fit.
- **The end:** at 15 s (`--track-vote`, a hub setting, so a longer vote is a restart), or earlier once the match is
  full (6 humans; 2 in a Showoff) and everyone has voted. A match that isn't full keeps its seconds for joiners.
- **The winner:** the most votes. A tie is a fair draw among the tied cards; with no votes, a draw among all three.
  If Random wins, the hub draws its track then.
- **The reveal:** the winning card lights up for 2 s. A Random win flips to its track's picture and name, then
  Loading starts.
- A party votes as individuals.

## 5. The grace time: joining during the vote

- While a match votes and has a free human slot, it stays open. A new searcher in that format whose ticked events
  overlap the match's joins it rather than waiting (the first match found wins, as today). Their slot takes an AI
  rider's place.
- The ballot was drawn before they came, so a joiner must be able to ride both tracks on it (the events and the
  packs).
- A joiner sees the vote with the time left and can vote. The line-up shows them arriving.
- A party joins only if all of it fits.
- Joining closes when the vote ends. The hub then builds the descriptor and starts the race server.

## 6. Leaving during the vote

- Back on the vote screen leaves the match. No race has started, so it counts as cancelling a search: no Quick Match
  cooldown.
- If the humans left fall below the format's fewest (a Showoff or a Jam under 2), the match closes. The others go
  back to the queue at their old place: their wait time is kept.
- A Race with at least 1 human carries on, and AI riders fill the gaps. *(Round MF: a Race needs 2 too, as every
  Quick Match: section 13.)*

## 7. After the match: the match lobby

The matchmade group stays together. Each match ends in a **match lobby**: the private lobby's screen and its
results card, with no host and nothing to set. The Race Again vote goes away.

- **Each rider picks Go again or Leave.** Leave takes them to the Play tab; there's no penalty, since the match is
  over.
- **The roster shows where each rider is:**
  - **Results:** still on the game's results, or loading back. The client tells the hub when its lobby screen opens.
  - **Back:** in the lobby, not picked yet.
  - **Watching:** watching the match's replay from the lobby's Last match card. It counts as Results until the watch
    ends. *(Round ML: section 14.)*
  - **Go again** or **Left.**
- **The next vote starts** when every rider has picked, or 45 s after the first rider got back, whichever comes first.
  The timer means one rider who stays on the results can't hold the room.
- **Every rider back in the lobby is in the next vote**, whether they picked Go again or not: the group stays
  together unless someone leaves. Go again only starts it sooner (once everyone has picked). *(Round ML: section 14.)*
- **Riders still on Results when it starts**, or watching the replay, are left out of the next match. When they get back
  they land on the Play tab: "Your group started the next event." They can search again. When no next match starts (too
  few riders back, or nobody), they read "Your match lobby closed." instead.
- **Free slots:** the next vote is an open match (section 5). Matchmaking fills the slots of riders who left, and in a
  Race the AI riders fill the rest.
- **Too few riders:** a Showoff or a Jam left with one rider who wants to go again puts that rider back in the queue
  for the same format, without waiting for the lobby. *(Round MF: a Race too: section 13. Round ML: at the timer,
  one rider back, Go again or not, goes back to the queue the same way.)*
- **The format stays** (a Race lobby stays a Race lobby, a Jam a Jam). The trick events are the overlap of the riders
  still in it.
- **Ratings:** every match is rated as today. The private lobby guard (5 rated results a pair a day: RANKED.md 20)
  counts a match lobby's repeats too, so two friends can't farm a Showoff ladder by going again.
- The lobby lasts until its last rider leaves.

## 8. Builds

- A match holds a vote, and becomes a match lobby, only when every human runs a build with the new screens. The game
  shows a mark, as `dropin 3`'s does.
- A mixed match (a 0.9.2 client in it) gets a random track from the pool, never a marathon, and today's Race Again.
- The release after this one can drop the old path when the hub stops accepting 0.9.2.

## 9. What it needs (an outline for the rounds)

- **The hub (one round):**
  - The queue's keys: one per format; a Jam / Showoff search carries its ticked events, and grouping needs an
    overlap. The Matchmaking sheet's ticks map as today.
  - The pools in section 3, with backcountry under Slopestyle and the marathons.
  - A match's pending state between `queue_step`'s grouping and `start_race`, with joining in section 5. A server slot
    is reserved when the match forms, so a vote never ends in "Waiting for a server".
  - `match.found` gains `vote {options, ends_in, votes, mine}`; `POST /v1/matches/{id}/vote {option}`; events
    `match.vote` and `match.decided`.
  - The match lobby: the private lobby's object with a `matchmade` flag (no host, no settings); per rider `where`
    (results, back, again, left); `POST /v1/lobbies/{id}/again {yes}`; the client's "back" call; the 45 s timer; the
    next vote; the pair guard.
  - `--track-vote`, `--marathon-share`, `--again-wait` (45).
  - The hub log records each vote's options, votes and winner (for track stats later).
  - Self-tests: ties, no votes, Random never a marathon, the marathon share, joiners (events, packs), leavers, a
    party, a mixed-build match, the repeat rule, the match lobby's timer and its late rider, the pair guard.
- **The game (one round, after the hub's API is fixed):**
  - Match found becomes the vote: three cards (the track picture from `PcHubUiCoursePicture`, the name, the event
    line; Random's card a "?" picture), voters' chips, a timer ring, the reveal, a joiner's arrival.
  - The match lobby: the private lobby's screen without the host's controls; the roster's Results / Back / Go again
    / Left; Go again and Leave; the results card.
  - The "back" call when the lobby screen opens after a race.
  - The Fake's scripts (a vote, a joiner, a tie, Random, a match lobby with a late rider) for the dumps.
  - Labels only (memory ui-text-concise).
- **The website:** nothing needed. Race pages already name the course.
- **Unchanged:** private lobbies (the host picks), the race server, replays (the descriptor names the course),
  records and boards.

## 10. Questions for the user

- **Q-TV6, the match lobby's timer:** 45 s (the user approved the concepts and the implementation, 2026-12-17).
- **Q-TV7, mockups first:** answered yes (2026-12-17). The artifact "SSX3+ matchmaking: track vote and match lobby"
  has 5 boards: the Race vote with a joiner, a Jam vote with a marathon card, a Showoff reveal (a tie drawn, Random
  won), the match lobby, and the late rider's note. Local copy and generator: ~/ssx-scratch-backup/tv/mockup/.

### The user's answers to v1 (2026-12-17)

- **Q-TV1:** matchmaking offers as many tracks as possible by default (Track Packs included).
- **Q-TV2:** a trick event belongs to its track, so the ballot is a track select. The backcountry joins the trick
  events (as Slopestyle without multipliers or pickups). The marathons (Peak 1, Peak 2, All Peak) join Race and Jam
  as a track type: never drawn by Random, so they must be voted for, and offered less often.
- **Q-TV3:** 15 s, ending early when everyone has voted. The timer may grow later to let more riders join.
- **Q-TV4:** Random is a track not on the ballot, never a marathon.
- **Q-TV5:** no hub-only phase first: it all ships together.
- **After a match** (the user's addition): back to a lobby where riders choose to leave or go again with the same
  players, instead of the lobby breaking up. Riders who stay on the results for a while need an indicator.

## 11. TV1 as built (the hub, 2026-12-17)

The API for round TV2 is HUB.md 63 (every field, event and call, the timers, worked examples). Where the build chose
something the design left open, or differs:

- **The capability:** the header `X-SSX3-Features: trackvote` on every call (the newest call's set counts; HUB.md
  63.1). `--test-trackvote` lets today's game ride in a vote for the loopback.
- **The queue:** the Matchmaking sheet's picks are unchanged; the hub groups per format with an event overlap.
  Round MM's multi-pick searches, parties and the ranked queue run as before.
- **The pools:** under Slopestyle the backcountry's 3 tracks (bcjam), the Marathons as Marathon Jam (peakjam, Jam
  only) and a Track Packs course's Slopestyle; Race: the backcountry's as races and the Marathons (peakrace). A
  matchmade Race fills with AI on the backcountry's tracks too (a private lobby's default there is none); a Marathon
  has none, as the lobby's rule.
- **One id:** the vote's id is the race's (`match.found` before and after the vote, `race.ready`, the results).
- **The reveal:** after `match.decided` the race's own `match.found` (`starts_in_ms` 2000) and `race.ready` 2 s later
  (round TV2p: the hub's timed server start when longer: section 15).
- **The match lobby** is made at the first voted match's end; its later races count as a lobby's (`from_lobby` 1) for
  the pair guard, the first match as Quick Match. The vote starts with its Go again riders; riders back without a
  pick when the timer ends are left out like those on the results ("Your group started the next event."). *(Round ML
  changed that: the riders back vote too; section 14.)* The lobby state during the next vote and race is `starting`.
- **A mixed match** now gets a random track from the pool (never a Marathon) instead of each event's first course,
  so the checks that ride Quick Match pin `--track` (as they did) for a fixed course.
- **Not built (TV2 or later):** the game's screens; the client sending the header; the Fake's scripts.
- **Checks:** ssx3hub/tests/test_trackvote.py's `trackvote_self_test` (37 checks: 9's list) and tools/online/trackvote_check.sh (a real
  Linux game client and race server: a vote won by Random, the match lobby going again, the game joining that vote
  from the queue, a Marathon Jam voted).

## 12. TV2 as built (the game's screens, 2026-12-17)

The code and its API: HUB.md 65. What the game shows, and where the build chose something the design left open:

- **The capability:** every hub call sends `X-SSX3-Features: trackvote` (hubhttp.cpp), so a match of TV2 clients
  votes on a hub without `--test-trackvote`. A match with an older client in it (no `vote`) keeps today's Match found
  and Race Again.
- **Match found is the vote.** The screen and its staging stay: the riders stand either side of the centre panel
  (with a vote, each side keeps 3 places, a Showoff's 1, so a joiner walks into an empty spot and nobody moves). The
  panel: the format's kicker (RACE / JAM / SHOWOFF), "Match found", a ring with the seconds left, the server and
  "N open"; the line-up in two columns of three (a Showoff's one row: YOU, JOINED, AI rider in a Race, Open slot in
  a Jam or a Showoff); the three cards (the course's picture, its name, its event line in lime, a MARATHON tag;
  Random's "?" picture and the format's name), each with its count and its voters' chips (+N when they don't fit),
  your vote's tick and an orange edge.
- **Voting:** Left / Right and Cross; a new pick replaces the old (the hub's answer is the ballot). Back leaves the
  match (no penalty: the Play tab; from a match lobby's vote it leaves the lobby too). The prompts: Vote, Leave.
- **A joiner:** its rider loads into its place in the scene and its line-up row gets JOINED (the scene's name tag:
  "Character  -  Joined"), with a sound.
- **The reveal:** at `match.decided` the losing cards dim over 0.3 s, the winner gets a lime edge; a Random win flips
  its "?" to the drawn track (0.5 s, its RANDOM tag kept). The ring gives way to "Loading in N" (amber, with a bar:
  the race's `match.found`, 2 s), then "Ready  -  slot N" until the race loads. A tie or no votes shows nothing more:
  the winner's edge is the answer.
- **A cancelled vote** (too few left): a toast with the hub's reason, then the Play tab (the hub searches again).
- **The match lobby** is the private lobby's screen without its host's controls: the plate "Matchmaking" (no code),
  the Last match card with **Go again** (Square) and **Leave** (Triangle / Back) at its foot (Go again turns into a
  disabled "Going again" once picked; Leave goes to the Play tab, no question), then Show gaps. The roster's header is
  "Next vote 0:32" (amber; "Voting" once it starts); each rider's chip: Results (with three dots that move), Back, Go
  again, Left (the row dimmed), AI. A Race's empty rows are AI riders, a Jam's Open slots. The screen tells the hub
  it opened (`back`) once per event.
- **The next vote** opens Match found's vote with the riders who went again (and joiners), as any match.found.
- **The late rider:** riders still on the results when the group's next vote starts land on the Play tab with
  "Your group started the next event." [OK] [Search again] (no toast). *(Round ML: the note shows the hub's words,
  "Your match lobby closed." when no next event started; section 14.)* Too few riders to go again: the toast "Too few
  riders to go again: searching again." and the Play tab searching.
- **Done in round GE** (HUB.md 66): the hub's reason strings say "event" ("Your group started the next event.",
  "Your party went on to the next event without you"); the mixed match's fallback says "Go again" / "Votes to go again".
- **Round VC (the cards' polish, 2026-12-17; HUB.md 67 saw both):** a card's picture is the part inside the frame and
  below the band with the course's name (columns 4-244, rows 44-244 of the 256 square, its middle in the card's box;
  the name row says the name), so the count sits on scenery in the top right corner and no name is cut. Track Packs
  thumbnails have that frame and band too (pc/tracks/thumbs.cpp draws them as SSX 3's pictures have them): cut
  alike. Random's "?" and its count stay put. A vote is shown once: the hub sends the voter its call's answer and
  match.vote with one ballot; the Http back end hands on the first and drops the other when it holds the same ballot
  (the time left aside), and drops an answer that comes after a newer event of that match carrying your vote (no
  roll-back); either path alone still works, and an answer that decided the vote goes on as match.decided.
  trackvote_check.sh checks that no `ui: vote update` line comes twice in a row.
- **Checks:** the Fake's scripts for every state, looked at on Linux (640x448) and Windows (D3D11, 16:9, 21:9, 4:3);
  tools/online/trackvote_check.sh with the game's screens (PASSED: the header alone opens the vote on a real hub,
  the game votes, leaves a vote, says back, goes again into the lobby's next vote and leaves its match lobby).

## 13. MF as built (two humans, a fair format, the mode on the labels; 2026-12-18)

The play-test reports on 0.9.4 (fork issue #104): with Race, Jam and Showoff ticked they never got a Race (the only one
came alone, after 60 s); a backcountry event read "Backcountry" alone; a rider alone got a match (playing alone is a
private lobby's). The code and its checks: HUB.md 69.
- **The cause:** one queue per format, tried in the searchers' pick order. A Showoff formed as soon as two riders
  overlapped; a Race or a Jam waited for six humans or `--ai-fill` (60 s), then started with Quick Match's fewest
  (LINEUPS: Race 1, Jam 2). Two riders ticking everything always got a Showoff, a Race came only alone.
- **Two humans for every Quick Match** (LINEUPS' Quick Match fewest 2 for every format; a lobby's own fewest is
  unchanged: a private lobby's Race or Jam starts alone). A lone searcher keeps searching. A vote left with one human
  closes and that rider goes back to the queue at its place, no penalty (section 6, now a Race's rule too). In the
  match lobby, one rider going again alone goes back to searching (section 7's "too few riders", a Race's too), also
  when the 45 s timer ends with one.
- **When:** a match forms as soon as two humans' searches overlap. The vote's 15 s is the joining window (section 5),
  and a Race's empty slots get AI riders at its start. Quick Match no longer waits 60 s (`--ai-fill` is the ranked
  Race queue's only; the queue's `ai_fill_in_ms` is -1). An older client's match (no vote) starts at once, as before.
- **The format is a fair draw** (`mm_draw`). The oldest searcher is the anchor (a party counts as one, ticking what
  all its members ticked). For each format it ticked, its group is mm_groups' first fit among the later searchers who
  ticked it, their events overlapping (Showoff seats 2, the others 6). With fewer than two humans across those groups
  the next searcher is the anchor. The candidates are the formats whose group seats every one of them, drawn evenly
  (VOTE_RNG). If none does: the formats seating the most, of those the one whose riders searched first, a draw only
  on a tie. The hub logs it: `match N: Race (race; drawn of Race, Jam, Showoff): ...`. So:
  - two riders ticking everything: Race, Jam or Showoff, about a third each;
  - three or more ticking everything: Race or Jam (a Showoff seats 2);
  - a Showoff-only rider with one ticking everything: Showoff;
  - A (all three), B (Race only), C (Showoff only), searching in that order: a Race of A and B (A's Showoff with C
    seats as many; B searched before C), and C searches on.
- **A party of 2** counts as two humans and forms a match at once; its vote is the window for others. A party never
  searches Showoff (round SP, HUB.md 68).
- **The labels.** The game writes "  -  " between the parts (its font has no middle dot); the website writes " · ".
  A race course reads "Race". Every other event shows the course type and the mode: "Backcountry  -  Race" (the
  backcountry's race, SSX 3's locations 14-16), "Backcountry  -  Jam", "Big Air  -  Showoff", "Marathon  -  Race".
  - **In the game** (`PcHubEventLabel` / `PcHubTrackLabel`, pc/hub/hubrules.cpp):
    - the vote's card line, and a Track Packs card's "Slopestyle  -  Jam  -  PACK";
    - Match found's kicker once decided ("BACKCOUNTRY  -  RACE"; the format word while voting), and an older
      match's track line;
    - the match lobby's race card, its "Next:" line, the mode toast and the Rules sheet's line;
    - the Last match card's short line: the backcountry's race says "Backcountry" as a trick event's course type does;
    - the loading screen's event, and through it the return screen and the replay viewer;
    - the profile's matches (rows and detail);
    - a friend's presence in a trick event ("Backcountry Jam: Happiness").
  - **On the website** (AdminText.Event for a race): the race page's title, the home page's lines, the profile's race
    list, the admin's race list and race page, and the live list ("Backcountry · Race", "Marathon · Race").
- **Unchanged:**
  - the boards' names ("Happiness - Backcountry": a board is a course);
  - the profile's rows for a backcountry race read "Race" (the rows carry no location: TODO);
  - Race Again for older clients (a match of one no longer forms);
  - the Play tab's Searching chips (round SP's).

## 14. ML as built (the timer takes the riders back in the lobby; 2026-12-18)

The live 0.9.4 hub's log: after a Showoff both riders came back to the match lobby, neither pressed Go again, and when
the 45 s ran out the hub left both out (its log: `left out (back): the next race started`) and closed the lobby. Both
landed on the Play tab with "Your group started the next event.", though nothing had started, and searched again by
hand. The code and its checks: HUB.md 70.
- **The cause:** the timer's next vote took only the Go again riders and left out everyone else, the riders back in
  the lobby too (TV1's choice, section 11), against section 7 (only the riders still on the results are left out)
  and the user's ask behind the match lobby (the group stays together unless someone backs out).
- **The rule now:** when the timer ends, every rider back in the lobby goes into the next vote, Go again or not. Only
  the riders still on the results are left out. Go again still starts the vote at once when everyone has picked;
  Leave is the way out. With fewer than two riders back (section 13's two humans), the one back goes back to the
  queue for the format ("Too few riders to go again: searching again.") and the lobby closes.
- **The words:** a rider left out reads "Your group started the next event." only when a next vote starts; when none
  does (one rider back or nobody), "Your match lobby closed." The game's late rider's note shows the hub's words
  (it was a fixed string), with OK and Search again as before. The hub log says `left out (results): the next event
  started` or `... the lobby closed`, and the vote's line names the riders back without a pick (`match N: lobby C goes
  again (Jam): A, B (back without a pick: B); the vote: ...`).
- **The game:** a rider back in the match lobby who hasn't pressed Go again takes the vote's `match.found` the same way
  as a Go again rider: the lobby screen opens Match found's vote, then the race (checked on the Linux loopback). That
  needed no change.
- **The Fake** (pc/hub/hubfake.cpp) follows: its match lobby has the timer too (45 s, `trackvote:short` 20 s), the
  riders back vote, and `trackvote:closed` shows the closed note.
- **A replay watch from the lobby** (the coordinator's ask, in the same round): the Last match card's Watch starts a
  replay that runs minutes, so the 45 s timer would often end during it, and the rule above would put a watching rider
  in the next vote and its race on AUTO until Rejoin. Now the game tells the hub when the watch starts, and the hub
  shows the rider as **Watching** and treats it like a rider still on the results: the vote doesn't count it for
  "everyone picked", the timer leaves it out with the same words, and a Go again pressed before the watch is cleared.
  When the watch ends, the game goes back to the lobby screen if the lobby is still there and tells the hub it is
  back (Go again works again). If the lobby went on or closed during the watch, the game opens the Play tab with the
  hub's words. An older game never says it is watching, so its riders are treated as before.

## 15. TV2p as built (the vote's polish: the countdown, the pictures, the empty vote; 2026-12-20)

The user's three reports on the live vote. The code: tools/online/hub_stub.py (search "TV2p"), pc/hub/hublobby.cpp,
pc/hub/hubvote.cpp, pc/ui/uiassets.cpp, the Fake (pc/hub/hubfake.cpp).
- **"Loading in N" reached 0 and sat there 5-7 s.** The hub sends race.ready only once the race server listens, and a
  server first boots the game to its front end (about 4.9 s on a desktop), then loads the course and hashes its data
  (about 1.6 s): it listened 6.5-6.8 s after its launch here (more on the box). But match.found's `starts_in_ms` said
  the reveal's 2 s (a private lobby's or an older client's match: 5 s), so the countdown ended 4-5 s early. Now:
  - the hub times each server's start (launch to its listening line; a relaunch not kept) and estimates the next one
    as the median of the last 5 plus 0.25 s (`--server-up S` until it has timed one; default 0, so a fresh hub's first
    match counts the 2 s or 5 s as before);
  - the countdown is the longer of the old least (the reveal's 2 s, Match found's 5 s) and that estimate: match.decided
    and the race's match.found say the time left to that deadline (a spectator's late match.found and GET
    /v1/matches/{id} too), and race.ready waits for it when the server is up sooner, so the number reaches 0 when the
    load starts. The hub log: `race N: race.ready to ... (the server up in 6.5 s; the countdown 6.5 s, on time)`;
  - a server slower than the estimate: the game keeps "Loading in 1" for half a second, then says **Starting server**
    with a bar that sweeps, until race.ready (no number it can't know). Match found's countdown never shows 0. The
    game logs `ui: race ready: ...; 43 ms after the countdown's end` (and "(Starting server shown)").
- **The cards' pictures looked low quality, Random's "?" worst.** The "?" was the front end's font (its glyphs are a
  28-pixel line) drawn at 140, magnified 5 times at 1080p, 7 at 1440p, 10 at 4K: the bilinear blow-up's smeared
  edges read as AI artefacts (it came with round TV2, ccaa0561; no image file, nothing generated). Now our own "?",
  drawn in code from its outline (two arcs, a stem, a dot) into the atlas at 160 x 256 (`PcUiRandomArt`), shown at
  about half the picture's height with a soft shadow, narrowing with Random's flip. The course pictures:
  - SSX 3's own are COURSPIC.BIG's, 256 x 256 with a 256-colour palette (the PS2's art): a card shows their 197 x 200
    middle, magnified about 1.5 times at 1080p, 2 at 1440p, 3 at 4K, bilinear, one mip level, no compression. That is
    the disc's limit; sharper ones need pictures rendered in the engine (TODO: thumbnail cameras for SSX 3's courses);
  - a Track Packs course's thumbnail (256 x 256, made on the player's PC) was halved to 128 for the cards (round TV2:
    the atlas's one large slot is the thumbnail console's preview), so magnified 3 to 6 times. The atlas grew a band
    (rows 2560-2815, now 2816 high) with three more large slots: the cards show the thumbnail whole.
- **With no votes the first card seemed to win every time.** The hub's draw is fair: no votes is a tie of all three,
  `VOTE_RNG.choice` among them, a Random win draws its track (section 4), and match.decided names the drawn card,
  which the game lights (checked on a real hub: no votes, Random won, the game's reveal said card 2; another, card
  0). The self-test now draws 600 empty votes (seeded: 204, 202, 194). Why a play test showed the first card: either chance
  over a few matches (a third each), or not an empty vote: the first card has the focus when the vote opens, so one
  Cross by any rider votes it, and in a 1v1 one vote wins. The box's hub log tells which (`the vote ended: ... 0, ...
  0, Random 0; the winner: ... (no votes: drawn)` for a true empty vote).
- **The Fake:** a decided vote's countdown is 6 s (the hub's timed start); `trackvote:slow` (race.ready 4 s past it:
  Starting server), `trackvote:pack` (the first card Tricky's Garibaldi, its thumbnail when made).
- **Checks:** hub_stub.py's trackvote self-test (the estimate, the countdown on match.found, match.decided and an older
  client's match, the empty-vote spread); tools/online/trackvote_check.sh (the countdown against race.ready on the
  game's log); a real hub with a rendering client before and after (base: "Loading in 0" for about 5 s; after: on time);
  the Fake's dumps on Linux and Windows (D3D11), kept on this PC.

**After the round (the coordinator, 2026-12-20):** the box's start-hub passes `--server-up "${SSX3_SERVER_UP:-7}"`
(fork ff0af8a6), so the first match after a hub restart counts down 7 s, not 2. The live hub's log since 12-17 had 4
votes with no votes cast: the first card won 3 and the second 1 (match 17's Snowdream, beside SSX (2000)'s Snow
Dream), about an 11 % chance under a fair draw; the self-test's 600 empty votes are even. No fix.
