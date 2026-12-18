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
  (the hub knows: `pack_need`). There is no setting: the pool is everything the match can ride.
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
- A Race with at least 1 human carries on, and AI riders fill the gaps.

## 7. After the match: the match lobby

The matchmade group stays together. Each match ends in a **match lobby**: the private lobby's screen and its
results card, with no host and nothing to set. The Race Again vote goes away.

- **Each rider picks Go again or Leave.** Leave takes them to the Play tab; there's no penalty, since the match is
  over.
- **The roster shows where each rider is:**
  - **Results:** still on the game's results, or loading back. The client tells the hub when its lobby screen opens.
  - **Back:** in the lobby, not picked yet.
  - **Go again** or **Left.**
- **The next vote starts** when every rider has picked, or 45 s after the first rider got back, whichever comes first.
  The timer means one rider who stays on the results can't hold the room.
- **Riders still on Results when it starts** are left out of the next match. When they get back they land on the
  Play tab: "Your group started the next event." They can search again.
- **Free slots:** the next vote is an open match (section 5). Matchmaking fills the slots of riders who left, and in a
  Race the AI riders fill the rest.
- **Too few riders:** a Showoff or a Jam left with one rider who wants to go again puts that rider back in the queue
  for the same format, without waiting for the lobby.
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
- **The reveal:** after `match.decided` the race's own `match.found` (`starts_in_ms` 2000) and `race.ready` 2 s later.
- **The match lobby** is made at the first voted match's end; its later races count as a lobby's (`from_lobby` 1) for
  the pair guard, the first match as Quick Match. The vote starts with its Go again riders; riders back without a
  pick when the timer ends are left out like those on the results ("Your group started the next event."). The lobby
  state during the next vote and race is `starting`.
- **A mixed match** now gets a random track from the pool (never a Marathon) instead of each event's first course,
  so the checks that ride Quick Match pin `--track` (as they did) for a fixed course.
- **Not built (TV2 or later):** the game's screens; the client sending the header; the Fake's scripts.
- **Checks:** hub_stub.py's `trackvote_self_test` (37 checks: 9's list) and tools/online/trackvote_check.sh (a real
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
  "Your group started the next event." [OK] [Search again] (no toast). Too few riders to go again: the toast "Too few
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
