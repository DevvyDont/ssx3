<!-- Published copy of the working note online/SOCIAL.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Friends, parties and presence: design v2 for 0.9.0 (rounds FP0 and FP0b, 2026-12-16)

Status: **design v2; S1 (the hub's friends and presence) built by round S1, 2026-12-16 (section 12); S2 (the hub's
parties, invites and ranked duos) built by round S2, 2026-12-16 (section 13); S4 (the website's privacy paragraph
and the export's `social` in the contract) built with round R4, 2026-12-16 (WEB.md 6.12); S3 (the game's
friends, parties and invites) built by round S3, 2026-12-16 (section 14).** Roadmap step 8
("social"), pulled into the alpha's 0.9.0 by the user on 2026-12-16
beside RANKED.md (ranked, rider levels, profiles); the user finds the system straightforward and welcomes questions.
It covers friends, blocking, presence, parties that enter Quick Match, lobbies
and (as a duo) ranked Race together, invites and notifications, the hub's Friends tab and party card, the hub's data,
API and transport, the website's share, the steps S1-S4 with their tests and how they interleave with RANKED.md's
R2-R5, and the questions for the user (section 10). Nothing here touches the race simulation: a party's race is a
race. v1 (round FP0) was reviewed by round SR (SOCIAL_REVIEW.md: 1 blocker, 14 should-fix, 18 nits); v2 carries the
user's answers of 2026-12-16 through every section and takes the review's findings (the table below). Round R2 has
since built the ranked queue's side of duos (RANKED.md 13.2); 4.6 is written against it.

**What the design decides on its own (the user may overrule; each with its section):** friends, blocks and their
prefs live in their own file beside the hub's state file, so a rollback can't erase them (7.1); the live updates ride
the existing event stream (server-sent events), not a new WebSocket (7.3); the client keeps the social data as one
latest-wins snapshot, never as ring items (6.6, 7.3); invites go to friends only (5.1); a declined or blocked request
stays pending on its sender's side and is never delivered, so neither can be told from a request not yet answered
(2.1); every reason a place won't admit you that comes from someone else's choice (a block, a removal, invite or code
only) reads the same (2.3, 3.1); a block inside a shared party is resolved by an ordinary action of the blocker (2.3);
any change to a searching party stops its search (4.4); the party follows its leader, and a member leaving the lobby
leaves the party (4.1, 4.5); a restarted game leaves its party, as it leaves its lobby (4.8); appear-offline riders are
left out of the "riders online" count (3.3); a released rider name is held for 30 days (7.2, Q-S11); no "last seen"
(3.1); limits sized for 10 riders with room for 100 (2.4). **What the user must decide:** section 10 (each question
has the default the build uses).

Read with: HUB.md (sections 2.3-2.4 the planned party, 3's S15 Friends tab, 5 the API, 11 the user's decisions, 14 the
transport, 36.1 presence, 50 R1, 51 R2's API), RANKED.md v2 (3.6 the queue's fair play and duos, 4 the ranked queue,
6 profiles, 7.4 privacy, 9, 13.2 R2's duos as built), WEB.md (3.2 one writer per piece of data, 3.7 web.db, 5's
profile and account pages), LEADERBOARDS.md 9.1 (the API's conventions), UX1.md (the pc/ui layer and its principles),
SOCIAL_REVIEW.md (the findings v2 answers).

## v2: what changed after the review

| Finding | What v2 does (section) |
|---|---|
| B1 the answers not carried through; ranked duos unspecified | Q-S1..S4 carried into 2.3, 3, 4.3-4.6, 6.2, 7.2, 9, 10 and 11; 4.6 is now "Ranked duos", the party's side, written against R2's as-built queue (RANKED.md 13.2); RANKED.md 3.6 and 9 now say duos |
| S1 membership changes mid-search | any change to a searching party's members or leader stops its search (4.4); the hub's paths that move a member, each made party-aware (4.9); a leader's queue call from a lobby refused; joining a party from a lobby or a search refused with words (4.2) |
| S2 a party in a lobby bypasses the lobby | joining such a party also needs the lobby's admission (4.2, 4.5) |
| S3 a decline shows | a declined request stays pending on the sender's side until it expires, never delivered (2.1) |
| S4 what a social-only block still guarantees | joinable per viewer; invites into a place with a block not delivered; one set of words for a block, a removal and code only; matchmaking ignores blocks (2.3, 3.1, 5.1) |
| S5 appear offline and the counts | left out of `online.riders` and R2's early start count; answered exactly as offline (3.3) |
| S6 a stale name hits another rider | a released name is held 30 days (7.2, Q-S11) |
| S7 Race Again pulls in absent members | the leader's yes takes present members only; a member's own vote 409 (4.7) |
| S8 harassment paths | the party's removed list; a 10-minute invite cooldown after a decline; no toast for a request re-sent within 24 h (2.4, 4.2, 5.1) |
| S9 buttons collide | the lobby's Confirm on a rider opens an action sheet; the invite banner takes Confirm, never Alt (6.4, 6.5) |
| S10 the Play column overflows | Ranked beside Quick Match, Create and Join in one row, the invite a 70-high banner: about 791 at worst, measured (6.3) |
| S11 missing UI pieces | the pc/ui lobby's visibility row, the saved line's version, `lobby.left` toasts, focusable open slots, the toast's tone; S3 sized 2,200-2,500 lines (4.5, 6, 9) |
| S12 a rollback erases social data | social in its own file, `hub_state.social.json`, that an older hub never opens (7.1) |
| S13 tests miss sequences | a randomized sequence test with an invariant checker, named cases, the Q-S2 assertions turned around (9) |
| S14 two toast queues | one queue in pc/hub with priorities, built by R3, used by S3 (5.3) |
| Nits 1-18 | all taken, each in its section (the countdown out of the hash, the marker's drop path, a fetch per stream, the clocks, the export, Recent riders, the instance id, the party's fields, the id scan, the features gate, the racing hold, the social file's fsync, the privacy cross-links, the 4:3 tab, the privacy page's words, the small gaps) |
| v2's own | a block inside a shared party: the blocker leaves, or as leader removes the other (2.3); a duo whose partner missed a ranked start: the party ends, as R2 re-queues the other alone (4.6, Q-S12) |

## 0. The ask (the user's, paraphrased)

Start fleshing out a friends and party system for 0.9.0: add friends, see who is online, group up in a party, and go
into Quick Match and lobbies together. Sized for the alpha: three riders have raced today (riders A, B and C below),
up to ten testers. The user's answers of 2026-12-16 (section 10): a duo may queue ranked Race; a block covers the
social features only; friends join lobbies and parties without an invite.

What the alpha gains at that size: today friends race together by pasting a lobby code into Discord. With friends and
parties, the three of them see who is on, join each other's lobby in one press, and go into Quick Match as one group.
What it doesn't need yet: friend suggestions, chat, public friend lists, or anything that only pays off at hundreds of
riders.

## 1. What exists to build on

| Piece | Today | What social uses it for |
|---|---|---|
| **Accounts** | one per Discord id (round AH), invite-only; in memory, saved to `hub_state.json` (version 2, atomic, 0600) on each change; `Account` in hub_stub.py | friends, blocks and their prefs belong to accounts, kept in their own file beside the state (7.1) |
| **Rider names** | 3-12 characters, unique, case-blind (`name_owner`), renamed at most once in 30 days, the old name free at once (`name_take`); the public API addresses riders by their current name (`/v1/riders/{name}/profile`, RANKED.md 6.2) | every social call names a rider by name, never by account id; released names get a hold (7.2) |
| **Lobbies** | a 6-character code, up to 6 members (`--lobby-max`), a host (the longest-present member takes over), ready order, settings; `visibility` already stored and sent in the settings (the client: 0 invite only, 1 friends; HUB.md 2.3) but not acted on, and only round H1's old lobby page has a row for it (hubpages.cpp), not the pc/ui lobby; the user's decision (HUB.md 11): no public lobbies in the first release, only codes and friends | a friend joins from the Friends list when the lobby admits them (3.1, 4.5) |
| **Quick Match** | one FIFO queue per (event, format); a Race fills 6 (AI after `--ai-fill`, 60 s), a Jam takes 2-6 humans, a Showoff pairs 2 (`queue_step`, `LINEUPS`); Race Again: a 20 s majority vote, carried as soon as a majority says yes (`Race.vote`) | a party enters as one entry (4.4) |
| **The ranked queue** (R2, built: RANKED.md 13) | `S.queue` keeps one row per rider; a duo is two riders on one ticket (`ranked_search_group`, `ranked_mate`), Race only, at most `--ranked-duo-rp` (300) apart, 4 humans with a duo, the whole entry out when one leaves (`ranked_duo_split`); counts, never names; no Race Again after a ranked match | a party of 2 enters ranked Race through that entry (4.6); matchmaking ignores blocks (2.3) |
| **Presence the hub already knows** | `acc.events` (the event stream is open: the game is running and signed in), `acc.seen` (monotonic), `acc.ticket` and `queue_key` (searching, which event), `acc.lobby` (and its state), `acc.race` (allocating, loading, racing; its event, course and format); a closed stream seen within about 1 s, a dead link once a keep-alive goes unacknowledged for 20 s (`TCP_USER_TIMEOUT`); `--member-timeout` (30 s) removes an absent member from its lobby or search, never mid-race (HUB.md 36.1); a game's first sign-in says `boot` and drops what it was in before | the presence states (3.1) are a function of these; nothing new to track except the party and a "busy" flag (4.8) |
| **The transport** | REST + JSON over HTTPS for calls (a worker thread, 32 queued requests, run in order); one server-sent event stream per account (`GET /v1/events`: `event:` / `data:`, a keep-alive every 10 s; a second stream closes the first; the stream closes when the access token lapses and the game reconnects, then fetches the status and `me` again, other state only after a drop); WinHTTP's synchronous reads; the client's 64-item event ring, the oldest dropped when full, and **no hub page pumps it during a race** (HUB.md 14.4) | pushes are hub-to-game only, which is all social needs; the ring's limit is the one real constraint (7.3) |
| **The hub's limits** | one process, one global `LOCK` (`route()` runs under it whole), `ThreadingHTTPServer`, 256 connections, 10 calls a second (bursts of 20) per address and per account, bodies 64 KB, strings 512 characters | the social calls inherit them; a few social limits on top (2.4) |
| **The game's hub** (pc/hub, pc/ui) | tabs Play / Riders / Records / Profile; the Play column (600 wide from y 186: Rejoin, Quick Match, Match options, Create lobby, Join lobby) and the Online now card on the right; the Play tab's hero shot (`PcHubSceneHero`, up to 6 front-end riders with their looks; "the party view was built but not seen in a run", HUB.md 17.7); **Square anywhere on the Play tab is Quick Match (or its cancel), and in the lobby it is Ready (Ride again after a Quick Match)**; toasts (`PcUiToast`: one line, about 2.4 s, a new one replaces the one showing); dialogs ("Lobby closed" for `lobby.closed`); the game's keyboard for names and codes; the Play page opens the lobby screen when a `lobby.updated` arrives "from elsewhere" and Match found on any `match.found` (hubplay.cpp `onHubEvent`) | a Friends tab, a party card, the party in the hero shot; party members follow the leader with today's event handling (6) |
| **Profiles** (R1 built; R3 the game's sheet) | `/v1/riders/{name}/profile`; R3's profile sheet opens from the lobby roster, the Last match card, a Records row and the search's riders (RANKED.md 6.4) | the sheet carries Add friend, Invite and Block, so every place that opens a profile gets them (6.4) |
| **The records** (results.db) | `race_riders` keeps every human's account id per race since 0.6.0 (deleted riders' ids too: RANKED.md 7.3) | "Recent riders" (2.1) |
| **The website** | static SSR, reads and writes the hub through the internal API (one writer per piece of data: WEB.md 3.2); `/riders/{name}`, `/account`, the export, the privacy page, `/status` ("N riders online", public) | the privacy page and the export (8) |

## 2. Friends

### 2.1 Adding, requests and their answers

**Ways in** (each sends a friend request):
- **By rider name:** Friends tab, Add friend: the game's keyboard (paste works on a keyboard), case-blind.
- **From Recent riders:** the riders you raced with in the last 30 days (results.db, most recent first, up to 20),
  plus your current lobby's members. Deleted and banned accounts are skipped; a rider you blocked shows "Blocked" with
  Unblock. Riders A, B and C have all raced together, so in the alpha each makes the other two friends in a few
  presses. No friendships are made automatically. (The hub reads results.db outside its `LOCK` with a pre-route
  dispatch, as `profile_call` does, then takes `LOCK` to map ids to names.)
- **From a profile:** R3's profile sheet (6.4), so from the lobby roster, the Last match card, a Records row.
- **Crossing requests:** a request to a rider who has already asked you (and whose request reached you) is an accept.

**A request's life:**

| Event | What happens | The other side sees |
|---|---|---|
| sent | pending; it counts toward your 10 pending | "ExampleRider wants to be friends" in Requests, and a toast if online (5.3), except for a re-send within 24 h of the sender's cancel (2.4) |
| accepted | a friendship (both lists, `since`); the request is gone | the sender: a toast "ExampleRider accepted your friend request" |
| declined | gone from the receiver's Requests; on the sender's side it stays in Sent, pending, until it expires (30 days after it was sent). For 30 days from the decline, a new request from the same sender is kept the same way: shown to its sender only, never delivered | nothing: the sender's Sent doesn't change |
| cancelled (by the sender) | gone from both lists | it drops from Requests (as it would after a block by the sender: the two look alike) |
| expired (30 days) | gone | nothing |
| a block either way | 2.3 | nothing |

"Already sent." answers a repeat while one is pending, delivered or not. The sender's 10 pending count an undelivered
request too, and the sender can cancel it.

The refusals, in the player's words: "No such rider." (an unknown or deleted name, or one held after a rename: 7.2),
"That's you.", "You're already friends.", "Already sent.", "You have 10 requests waiting. Cancel one first.", "You have
100 friends. Remove one first.", "Unblock ExampleRider first." (a request to a rider you blocked), and one generic
"That rider isn't taking friend requests." for the receiver's prefs (requests off, friends of friends only) and their
50 waiting requests. A decline and a block never answer with a refusal: the request is kept undelivered, as above.

### 2.2 Removing
Remove friend (Friends tab or a profile; a dialog, Stay first): gone from both lists, at once and silently (the other
side's list just loses the row). If the two were in one party, both stay in it: the party is not a friendship.

### 2.3 Blocking

A block is one-way (A blocks B) and private: B is never told. It is the alpha's tool against a rider you don't want
contact with; Discord stays the channel for reports (there is no in-game report yet: section 11). **It covers the
social features only (Q-S2, the user):** requests, invites, joining each other's lobbies and parties, presence.
Matchmaking doesn't look at it.

| Where | What A's block of B does |
|---|---|
| Friendship and requests | ends the friendship; A's request to B is dropped; B's request to A stays in B's Sent, undelivered, until it expires (2.1), and B's later requests are kept the same way while the block holds |
| Presence | B no longer sees A at all (they aren't friends); A sees B only in the Blocked list |
| Joinable (3.1) | computed per viewer: a party or lobby with anyone in it that either has blocked reads "Not open to join: ask for an invite." to the other, the words of an invite-only place |
| Invites | none between A and B (invites go to friends only: 5.1); an invite from a third rider into a party or lobby where either has a block with a member is not delivered (5.1) |
| Parties | B can't join a party A is in, and A can't join B's ("You can't join that party."); if they share one when A blocks: as a member A leaves it, as its leader A removes B (an ordinary leave or remove, so nothing points at the block) |
| Lobbies | B's join of a lobby A is in is refused by any path (code, Friends, invite, as part of a party), and A's join of B's likewise, with the words a removal and Code only also get: "You can't join that lobby." A party with B in it is refused whole (4.5). If they already share a lobby, nothing changes until it ends (no one is thrown out mid-lobby) |
| Matchmaking (Quick Match, Race Again, ranked) | **ignores blocks** (Q-S2): A and B can be in the same race, as any two riders |
| Recent riders | B shows "Blocked", with Unblock |
| Results, boards, profiles | unchanged: public facts stay public (a block isn't a privacy setting) |
| Unblock | the Blocked list's Unblock (a dialog); no friendship comes back, and undelivered requests stay undelivered |

### 2.4 Limits and rate limits

| What | Limit | Over it |
|---|---|---|
| friends | 100 | "You have 100 friends. Remove one first." |
| your pending requests | 10 (undelivered ones count) | "You have 10 requests waiting." |
| requests waiting for you | 50 | the sender gets the generic refusal |
| requests sent a day (10:00 UTC, RANKED.md's day) | 20 | 429 `rate_limited`, "Try again tomorrow." |
| after a decline | 30 days per pair | that sender's requests kept undelivered (2.1) |
| a request re-sent within 24 h of a cancel | delivered, no toast | - |
| a request's life | 30 days | expires |
| blocks | 100 | "You have 100 blocks." |
| invites sent | 10 a minute; one pending per rider and kind | 429; "Already invited." |
| invites after a decline | 10 minutes per inviter and friend | kept undelivered: the inviter sees "Invited" until it would have expired, the friend nothing |
| invites held for you | 8 (the oldest dropped) | - |
| every call | the hub's 10 a second, bursts of 20, per address and account | 429 |

At ten riders only the per-call limit can ever be met by a person; the rest bound a script.

### 2.5 Privacy

Two prefs (the hub keeps them in the social file: 7.1), set on the Friends tab's Settings row:
- **Friend requests from:** Anyone (the default, Q-S5) / Friends of friends / No one.
- **Appear offline:** your friends see you as Offline (3.3). Off by default. Its help line: "Friends see you as
  offline. In a small alpha, counts of searches and races can still give you away."

R1's "Hide my stats" lives in Profile > Account (RANKED.md 6.4); each place has a row that opens the other ("Profile
privacy", "Friends privacy").

Never shown to anyone: who your friends are (no public friend lists, in the game or on the website), your requests,
your blocks, when you were last online. Logged by the hub: social actions by account id, not name; a block's log line
has no target ("social: 1001 blocked a rider").

## 3. Presence

### 3.1 States

Computed by the hub from what it already tracks (section 1), for one viewer at a time:

| State | When | What a friend sees | Join |
|---|---|---|---|
| **Offline** | no event stream and not in a race; or appear offline (3.3) | Offline | - |
| **In the hub** | the stream is open; no search, lobby or race | Online, and "in a party of 3" when in one | their party, when it admits you (4.2) |
| **Searching** | a Quick Match or ranked search (their party's, for a member) | "Searching: Race" (a ranked search reads just "Searching": RANKED.md 3.6 shows nobody who is in the ranked queue) | - |
| **In a lobby** | a lobby member, the lobby open | "In a lobby: Snow Jam, Race, 3 of 6" | when the lobby admits you (4.5) |
| **Racing** | a member of a race (allocating, loading, racing), its results included | "Racing: Metro-City", "Showoff: Big Air", "Free Ride: Peak 1", "Ranked Race: Snow Jam" (the line-up is fixed by then) | "Joinable after their event" (greyed) |

**Why not joinable**, per viewer, in this order: "Their event is under way.", "Their lobby is full." (or party),
then one sentence for every reason that comes from someone's choice: "Not open to join: ask for an invite." (the
party is invite only; the lobby is code only, or its host isn't your friend; you were removed; a block either way
with anyone there). None of those can be told apart.

- **Spectating** is not a state: there is no spectating a friend's race from the hub. A rider who finished and
  watches the rest is still Racing. "Watch a friend's race" is in section 11.
- **Free Ride** is a lobby's race (MODES_ONLINE.md 12): Racing, not joinable while the session runs.
- **Customizing** (the retail Setup Character or Change rider screens) shows only to the party (4.8); friends see In
  the hub.
- What presence never carries: who else is in the lobby or race (counts only), the lobby code, how long they have
  been on, a last seen time. In a crowd that hides who is with them; with three riders online, "a party of 3" says
  exactly who, and the privacy page says so (8).

### 3.2 Freshness and cost

- **On change:** every place that changes one of 3.1's inputs (the stream opens or closes, a search starts or ends, a
  lobby join, leave or state change, a race's start and end, a party change, a block, a pref change) marks the
  account dirty. Once a second (beside `presence_sweep`) the hub takes the dirty accounts, finds the viewers whose
  view changes (their online friends, their party), builds each viewer's social snapshot (7.2), and pushes
  `friends.updated` when it differs from the last one sent (a hash per viewer, invites' countdowns left out of it).
  So a friend's change shows within 1-2 s, a closed game within about 2 s, a dead link within about 30 s (a
  keep-alive every 10 s, unacknowledged for 20 s: HUB.md 36.1).
- **Held while racing:** nothing social is pushed to a rider with `acc.race` set; one snapshot goes right after their
  `race.results`. A race is where the client can't drain its ring (7.3), and where nothing social can be answered
  anyway (5.3). The hold also covers a member who quit the race and waits in the hub with Rejoin (`acc.race` is still
  set): friends see them Racing, and their own Friends tab shows the last snapshot until the race ends.
- **Cost:** with ten riders, at most 10 x 9 snapshot builds a second in the worst case, each under 2 KB of JSON: noise
  next to a race server. At 100 friends a snapshot is about 15 KB; deltas are the later optimisation, not needed in
  the alpha.
- **Polling:** none. On **every** event stream open (not only after a drop) the client fetches `GET /v1/friends` and
  `GET /v1/party` with the status and `me`, and the hub resets that viewer's last hash (HUB.md 5's rule: state is
  fetched again, never replayed).

### 3.3 Appear offline
Friends see Offline and can't join from presence. **Every social call about you answers exactly as for an offline
rider** (the same status and body, for invites, joins and the snapshot: a self-test compares them). You are left out
of the hub's `online.riders` (the game's Online now, the website's `/status`) and out of R2's early start count of
"eligible riders online and idle" (RANKED.md 4.1), so the counts don't give you away; you still count in the
searching and racing counts when you search or race (they count searches and races; the setting's help says so: 2.5).
You keep everything else: you can search, make lobbies, invite (an invite tells its receiver you're on, by design),
and your party and lobby members see you as you are (they're with you).

## 4. Parties

### 4.1 The model

A party is a group of 1-6 riders who go places together, in memory only (a hub restart ends every party, as it ends
lobbies; the client tells a restart from `status.instance` changing (7.2) and says "The party ended: the service
restarted"). It has a **leader**, who moves it: the leader starts a search, makes or joins a lobby, and the members
come along. **The invariant:** every member is where the leader is (the hub, one queue entry, one lobby, one race),
with three written exceptions: a member absent for at most `--member-timeout` (4.8); a member who left the race
mid-race and waits in the hub until it ends (4.7); a member whose game restarted while its race runs (4.8). Every rule
below keeps it, and 4.9 names the hub's code paths that move a member.

### 4.2 Invite, join, leave, remove, promote

| Action | Who | Rule |
|---|---|---|
| Invite | any member | to a friend (5.1); with no party, an invite makes a party of one, you leading, while it is pending: it ends when the invite is declined or expires, and is never shown in presence |
| Join from presence | a friend of the leader | the party is open to the leader's friends (the default, Q-S4; the leader's "Invite only" switch on the party card), has room, isn't searching or racing, you aren't on its removed list, and nobody in it has a block with you either way; **if it is in a lobby, that lobby must admit you too** (4.5): its host is the leader, or it is open to friends and its host is your friend. Otherwise: 3.1's words |
| Accept an invite | the invitee | as Join, with no friendship to the leader needed and past the party's removed list (a member's invite still works); a party invite counts as its lobby's code; blocks still apply |
| Join or accept while in another party | - | you leave yours first (a dialog says so; a search it was in stops: 4.4) |
| Join or accept while in a lobby or a search of your own | - | refused, unless you are in the party's own lobby: "Leave your lobby first." / "Cancel your search first."; the client offers "Leave and join" |
| Leave | any member | you leave the party and stay where you are: in the hub, or in the lobby as an ordinary member (leaving the lobby is 4.5's) |
| Remove | the leader | that member leaves the party (and the lobby, if in one: 4.5) and goes on the party's removed list for its life (Join refused; an invite still works); a toast tells them |
| Promote | the leader | another member leads; refused while the party searches or races ("Not during a search.") |
| The leader leaves or times out | - | the longest-present member leads ("You lead the party now") |
| A party of one | - | ends when its last other member leaves (no lonely parties shown) |
| While searching or racing | - | invites and joins are refused ("ExampleRider's party is searching." / "...is in an event. Try again after it.") |

Round SV2 (0.9.6, SPECTATORS.md (private notes) 9): a party joining a private lobby whose rider places are too few comes in whole
across riders and spectators (members whose game can't spectate ride first, then the party's order); it is refused
only when the free rider places and the spectator places its members can use are too few ("That lobby has 2 open
spots: your party is 3."). Match lobbies have no spectators.

### 4.3 Size per mode

| Where | A party of | Rule |
|---|---|---|
| Party | 1-6 | 6 = a race's riders (`kPcHubSlots`) |
| Quick Match, Race | 1-6 | the rest from other searchers, AI after 60 s |
| Quick Match, Jam | 1-6 | Jam's Quick Match fewest is 2: a party of 2+ starts alone after 60 s |
| Quick Match, Showoff | 1 only | a 1v1 pairs strangers; a party of 2 makes a Showoff lobby instead (Q-S8); the tile says so |
| Ranked Race | 1-2 | a duo (Q-S1, 4.6); a ranked Race with a duo needs 4 humans; parties of 3 or more: "Ranked Race takes duos" |
| Ranked Showoff | 1 only | "Ranked Showoff is solo" (R2's 400 `solo_only`) |

*Round SP (HUB.md 68):* a party's search with several picks leaves out those its size can't play (Showoff; the
ladders but a duo's Race) and searches the rest; it is refused only when nothing is left ("A party plays Showoff in a
lobby.", "Ranked Race takes duos.", "Ranked Showoff is solo."). The game sends only the party's picks and keeps the
rider's own (Showoff ticked again once alone).
| Lobby | 1-6 | needs room for the whole party; a party of 3+ can't enter a Showoff lobby (a new lobby's format becomes Jam with a toast) |

### 4.4 Quick Match

- **Who searches:** the leader's Find match takes the party: one queue entry with every member (R2's shape: the
  riders share one ticket in `S.queue`; S2 lets a Quick Match entry hold up to 6, a ranked one stays at 2). A
  member's Quick Match tile reads "Your party leader starts the search" (disabled, focusable, the help line says why).
  Members' Match options are read-only (the leader's choice sets the queue key). **Any member can cancel** the
  party's search (the others get a toast "ExampleRider cancelled the search").
- **Checks at the leader's call:** the party is in the hub (a leader's call from a lobby is refused, "Leave the lobby
  first.", and never runs today's solo `drop_stale`, which would leave the members behind: 4.9); every member's last
  build and data hash (the headers of their newest call, kept on the account) accepted, or 409 naming them
  ("ExampleRider needs the update"); nobody busy (4.8); nobody in a race; the party fits the mode (4.3).
- **Any change stops the search:** a member leaving, being removed, timing out, restarting, going busy, being banned
  or deleted, or accepting another party's invite, and the leader timing out, take the whole entry out of the queue
  (R2's `ranked_duo_split` rule, for every entry), and every member hears why ("The search stopped: ExampleRider left
  the party", "...is customizing", "...lost connection"). The rest are in the hub, the party as it now is; the leader
  searches again. A search is never carried on smaller.
- **Matching** (`queue_step`, per event and format): the queue holds **entries** (a solo searcher, or a party) in
  order of when they started searching. A match starts from the oldest entry (the anchor) and adds later entries
  first-fit: an entry joins if it fits the seats left, and is never split. **Blocks play no part** (Q-S2). A Race
  starts when 6 are picked, or once the anchor has waited 60 s (AI fill the rest); a Jam with 2+ after 60 s. The
  anchor is always picked, so nobody starves: a party of 5 behind four solos waits for at most the anchor's 60 s.
- **What the searchers see:** today's search tile (found, needed, the fill countdown) on every member's Play tab; the
  riders found are listed by name as today (Quick Match isn't ranked).
- **The windows:** Quick Match has none (only ranked has rating windows); the AI fill's 60 s counts from the leader's
  press.
- **Match found and the race:** unchanged. Each member gets `match.found` and `race.ready`; the Play page opens Match
  found from any tab, as for a solo search.

### 4.5 Lobbies

| Action | By the leader | By a member |
|---|---|---|
| Create lobby | the party is in it with the leader as host | refused: "Your party leader makes the lobby." |
| Join by code or from presence | the whole party joins if the lobby admits every member and has room ("That lobby has 2 open spots: your party is 3.") | refused: "Leave your party to join another lobby." |
| Leave the lobby | the party leaves with them, back to the hub (toast for the members: "Your party left the lobby with ExampleRider") | they leave the lobby **and** the party (a dialog: "Leave the lobby and your party?"); the party stays |
| The host removes them | they leave the lobby and the party; the next member leads the rest, who stay | they leave the lobby and the party |
| Time out (4.8) | as a removal: only them; the party stays in the lobby | as a removal |

- **Ready** stays per rider; the host's Start is unchanged.
- **Admission:** a lobby admits a joiner when it has room and isn't starting; they come with its code or an invite,
  or from Friends when it is open to friends and its host is their friend; they aren't on its removed list; and
  nobody in it has a block with them either way. A party is admitted only whole. Every refusal that comes from
  someone's choice (a block, a removal, Code only reached from Friends) reads "You can't join that lobby.", so none
  can be told apart, also when a party's leader meets it.
- **Lobby visibility** (the existing field, sent in the lobby's settings): "Friends can join" / "Code only". New
  lobbies default to Friends can join (Q-S3, the user). The pc/ui lobby gains the row (the host's; today only H1's
  old page has one). Today's testers saved `lobby 0 0 0` (Code only) in pc/hub.txt, so the line gains a version: a
  line saved before 0.9.0 reads as Friends can join. A code or an invite works either way.
- **A removed rider stays out:** the lobby keeps the riders its host removed, for its life, and refuses their joins by
  any path (code, Friends, invite, a party joining). Today a removed rider can rejoin by code; with more ways in, the
  removal needs to stick.
- **Party moves are toasts, not dialogs:** a member taken out of a lobby with the party, or removed, gets a new
  `lobby.left {reason}` event, shown as a toast, instead of today's `lobby.closed` (a "Lobby closed" dialog on the
  Play tab and the lobby screen, hubplay.cpp and hublobby.cpp). `Lobby.remove` sends it for every removal (today a
  removal without a reason sends the member nothing). Old clients ignore the new kind and can't be in parties.

### 4.6 Ranked duos (the party's side)

**The answer (Q-S1, the user):** ranked Showoff stays solo; a party of 2 may queue ranked Race together when the two
are close enough in rank, and a ranked Race with a duo needs at least 4 humans; parties of 3 or more play Quick Match
and lobbies. **The queue's rules are R2's, as built (RANKED.md 13.2):** one entry of 1 or 2 riders
(`ranked_search_group`), closeness a fixed `--ranked-duo-rp` (300 rank points, one tier) checked when the entry is
made and never widening (a rider in placement counts at the RP placement would give now), the partner checks at that
moment, the 4-human minimum at the normal start, the early start and the no-show count (`min_humans 4`), no "Race
unranked with them?" offer for a group with a duo, a duo never split, and the whole entry out when one rider leaves
the search. What S2 adds:

- **The call:** only the leader of a party of exactly 2 searches ranked Race, `POST /v1/queue {"ranked": "race"}`,
  and the hub calls `ranked_search_group([leader, member], "race")`: the one place that forms a duo (R2's
  `--test-duos` stays a test switch). A member's call answers 409 `party` "Your party leader starts the search"; any
  ranked call from a party of 3 or more 409 `party` "Ranked Race takes duos."; a Showoff call from a party 409
  `party` "Ranked Showoff is solo." Before calling R2, S2 checks what 4.4 checks for any party search: the party in
  the hub, nobody busy.
- **The refusals in words**, each naming the partner and only the check that failed (R2's codes; a partner's own
  reasons, such as a cooldown's end, are never shown; the partner sees their own on their tile): `partner_locked`
  "ExampleRider hasn't opened ranked yet.", `partner_cooldown` "ExampleRider can't search ranked right now.",
  `partner_build` "ExampleRider needs the update.", `partner_busy` "ExampleRider is busy.", `too_far` "You're more
  than 300 rank points apart: a duo's limit." (the limit from the reply).
- **A change stops the search** (4.4's rule): any party change takes the entry out, both told. R2's own split (one
  rider cancels, drops or signs out: `duo_left`) does the same from the queue's side; with parties the words become
  4.4's, and the other rider stays in the party, in the hub, never searching alone by itself.
- **After a call-off** (RANKED.md 3.6's no-show rule): a duo both present goes back to the front as a duo (R2). When
  one of the two was the no-show, R2 sends the other back to the front alone; a party can't be in a search and the hub
  at once, so **the party ends** at that moment: the one searching on hears "ExampleRider missed the start: you're
  back in the search alone", the no-show "You missed the start: you left the party" (Q-S12 has the alternative).
- **No Race Again** after a ranked match (HUB.md 51): both are back in the hub, the party whole.
- **Today's alpha:** three riders, so a duo plus the third rider is 3 humans, and **a duo can never start a ranked
  Race** until a fourth tester searches; with no unranked offer for a duo, the search would wait forever. So the
  leader's Ranked sheet says it before the search ("A ranked Race with a duo needs 4 riders in the queue"), the
  search tile reads "3 found: a duo needs 4", and after 3 minutes its help line suggests "Cancel, then Quick Match as
  a party" (two ordinary calls; no new hub rule).
- **The early start's "eligible"** (R2, RANKED.md 4.1): a member of a party of 3 or more can't search ranked, so isn't
  eligible; an appear-offline rider isn't "online" (3.3). R2's count takes both exclusions in S1 and S2.
- **Shipping late:** if social ships off (7.7), no party exists and so no duo: R2's entry still serves solo searches,
  and duos come on with social (0.9.1). Pre-0.9.0 clients can't search ranked at all (R2's `ranked_build_ok`).

### 4.7 Across a race's end

- **A lobby's race:** everyone returns to the lobby (today's flow); the party is still in it.
- **A Quick Match race and Race Again, in this order:** the race ends (results recorded, `race.results` sent), 4.8's
  held leaves run (a member whose game restarted during the race leaves the party now), then the vote opens. The
  leader's vote is the party's (Q-S7): it counts once for each member who is **present** (stream open), not busy and
  didn't leave the race; a member's own vote answers 409 "Your party leader decides". When it carries (at the
  majority, as today), those members go on with the leader into the new match; the others leave the party at that
  moment with a toast ("Your party went on to the next event without you"). When it closes without carrying, everyone
  is back in the hub, the party as it is.
- **A member who left mid-race** (AUTO rides on) is in the hub while the party races: they stay in the party, see "Your
  party is in an event" with Rejoin event, read Racing to friends (3.2), and the party's next move waits for the
  race's end (then the vote's rule above).
- **A ranked match:** no vote; 4.6.

### 4.8 Disconnects, a restart, busy, the clocks

- **A lost connection:** a member (the leader too) with no event stream stays in the party, shown "Reconnecting" to
  the others, for `--member-timeout` (30 s), then leaves it (and its lobby or search: today's rule; a party's search
  stops: 4.4). Never during a race (HUB.md 36.1's rule): a race's members keep their party until its end, then have
  the time-out again.
- **A restarted game** (the first sign-in says `boot`): leaves its party, as it leaves its lobby today (HUB.md 36.1),
  unless the party is in a race it is in (kept for Rejoin event; it leaves at the race's end, before any vote: 4.7).
  A search the party was in stops. The friends' Join brings it back in one press. Keeping a party across a restart
  would need the client to reopen lobbies it didn't make itself; not worth it at this size.
- **Busy:** the retail Setup Character and Change rider screens aren't hub pages, so a member there would miss
  `race.ready` until they come back. The client says so (`PUT /v1/me/busy`, 7.2); the party card shows "Customizing",
  the leader's search, create and join answer "Waiting for ExampleRider (customizing)", and going busy during the
  party's search stops it (4.4). A busy flag lapses after 10 minutes.
- **The clocks** (after HUB.md 36.1, round PT): the monotonic clock for in-memory expiries (invites' 60 / 120 s, the
  invite cooldown's 10 minutes, busy's 10 minutes, the cancel's 24 h, time-outs); the wall clock for stored times (a
  request's 30 days, a decline's 30 days, a name's hold).

### 4.9 In the hub's code: every path that moves a member

S1's rule (review S1) is one function, `party_changed(party, why)`: it stops the party's search with the words,
applies the leader rule, pushes `party.updated` and marks presence dirty. Each path below calls it when the account it
moves is in a party; S2's self-test covers each.

| Path | Today | With parties |
|---|---|---|
| `drop_stale` | a `boot` sign-in; a call "from the hub" while listed elsewhere | `boot`: leaves the party (4.8); a leader's queue or lobby call while the party is in a lobby is refused before it runs (4.4), never a solo drop |
| `leave_everything` (through `revoke_account`) | the admin's kick, revoke, ban and delete, from the admin socket and the internal API | leaves the party first (the leader's role passes; a search stops) |
| `Lobby.remove` | leave, kick, time-out, `after_race`'s stale leave | 4.5's table; sends `lobby.left {reason}` |
| `presence_sweep` | lobby and queue time-outs | a member's time-out leaves the party (4.8) |
| `queue_step`, `ranked_step` | picks groups; R2's `ranked_duo_split` | entries kept whole, first-fit; a split entry is a party change |
| `Race.vote`, `close_vote` | the yes voters go on | 4.7 |
| `start_race`'s failures, a ranked call-off | back to the hub (or the front of the ranked queue) | the party stays together wherever the members go; 4.6 for a duo's no-show |

## 5. Invites and notifications

### 5.1 Invites
- **Party invite:** any party member (or a rider with no party) invites a friend. **Lobby invite:** any lobby member
  invites a friend; an invite is as good as the code, whatever the lobby's visibility.
- **To friends only.** Strangers from Recent riders get a friend request first. That one rule makes "who may invite
  me" settings unnecessary.
- **Not delivered** (the inviter sees "Invited" until it would have expired; the receiver sees nothing): into a party
  or lobby where the invitee has a block either way with a member (2.3), into a lobby that removed them (4.5), or
  from an inviter whose invite the friend declined in the last 10 minutes (2.4). A block that appears after delivery
  makes the accept answer as an expired invite (410, "That invite has expired.").
- **Not to a friend who is racing** (the button is greyed: "Invite after their event") or offline (appear offline
  answers the same: 3.3).
- **Expiry:** a party invite after 60 s, a lobby invite after 120 s; sooner when the party or lobby is gone, full or in
  an event, or the inviter has left it. The inviter sees "Invited" on the friend's row until then.
- **Accepting** a lobby invite in a party: as the leader, your party comes along if the lobby admits it; as a member,
  a dialog first ("Leave your party to join?"). Accepting from a lobby or a search: 4.2's refusal and "Leave and join".
- An invite has an opaque id (8 characters from the lobby codes' alphabet) that only its receiver can use.
- Round SV2 (0.9.6): a lobby invite into full rider places, or into a private lobby's running event, makes the friend
  a spectator while a spectator place is free and their game can spectate (else "Your lobby is full." as before).

### 5.2 Join from presence
The friend's row's Join, when 3.1 says joinable: into their party (and its lobby, if the party is in one), or into
their lobby. `POST /v1/friends/{name}/join` (7.2) picks the place, so the client never holds a lobby code it wasn't
given. Not joinable: the row says why in 3.1's words; a join that fails anyway (the place changed) answers "You can't
join that lobby." / "You can't join that party." for a reason from someone's choice, or the full or event words.
Round SV2: a friend's private lobby with full rider places, or its running event, is joinable as a spectator while it
has a spectator place (their row: "Spectating: COURSE" when they watch).

### 5.3 Notifications

| What | Where | Words |
|---|---|---|
| a friend request | toast; the Friends tab's count | "ExampleRider sent you a friend request" |
| a request accepted | toast | "ExampleRider accepted your friend request" |
| a party invite | toast; the banner on the Play tab (6.3); Friends' Invites | "ExampleRider invites you to their party" |
| a lobby invite | as a party invite | "ExampleRider invites you to Snow Jam (Race, 3 of 6)" |
| a member joins or leaves your party | toast | "ExampleRider joined the party" / "left the party" |
| you lead now; you were removed; the party ended | toast | "You lead the party now", "ExampleRider removed you from the party", "The party ended" |
| the leader moved the party | toast (`lobby.left`) | "Your party left the lobby with ExampleRider" |
| a party's search stopped | toast | "The search stopped: ExampleRider left the party" |
| Race Again went on without you | toast | "Your party went on to the next event without you" |
| signing in with things waiting | one toast | "2 friend requests and 1 invite" |

- **Toasts: one queue, R3's** (review S14). PcUiToast replaces the toast showing, and R3's result toasts ("Level 15",
  "Promoted: Platinum III": RANKED.md 6.3) arrive in the same second as the snapshot after `race.results`. R3 builds
  one toast queue in pc/hub with priorities (an error first, then results and rank, then social), one at a time, with
  pc/ui reporting the toast showing and its tone (today it only replaces); S3 puts the social toasts on it (at most
  3 social waiting; more fold into a summary). If R3 lands without it, S3 builds it and moves R3's toasts onto it.
- **Do not disturb while racing:** automatic. pc/ui draws nothing social in a race, the hub holds social pushes for
  racing riders (3.2), and what is still valid after the race arrives as one snapshot: requests and any invite still
  live show then (few: nobody can invite a rider who is racing, 5.1).
- **Outside the game:** nothing (no push notifications, no Discord messages).

## 6. The game's UI (pc/hub, on pc/ui)

### 6.1 The Friends tab

A fifth tab, between Records and Profile: **Play / Riders / Records / Friends / Profile** (UX1.md 2.3: "they come back
as hub tabs (the tab row has room)"). Its label carries a count when something waits ("Friends 2"; at 4:3, where the
name chip already hides, the frame dumps check it clears the ping chip, else a dot replaces the number). The layout is
the Records tab's (a list on the left, a card on the right), in pc/hub's look:

```
+------------------------------------------------------------------------------------------------+
|  ONLINE   Play   Riders   Records   Friends 2   Profile                       (ping) (hex Name) |
+-------------------------------------------+----------------------------------------------------+
| INVITES                                   |  (hex 15)  ExampleRider   Regular                  |
| > ExampleRider: their party (0:52)        |  In a lobby: Snow Jam, Race, 3 of 6                |
| REQUESTS                                  |                                                    |
|   RiderC wants to be friends              |  [ Join ]  [ Invite to party ]  [ Profile ]        |
| ONLINE (2)                                |  Friends since 12 December                         |
|   (hex) ExampleRider  In a lobby 3/6  Join|                                                    |
|   (hex) RiderD        Racing: Metro-City  |                                                    |
| OFFLINE (1)                               |                                                    |
|   (hex) RiderE        Offline             |                                                    |
| ----------------------------------------- |                                                    |
|   Add friend          Recent riders       |                                                    |
|   Sent (1)   Blocked (0)   Settings       |                                                    |
+-------------------------------------------+----------------------------------------------------+
|  Join ExampleRider's lobby.         (A) Join   (X) Invite   (B) More   (LB/RB) Tabs   (Y) Back  |
+------------------------------------------------------------------------------------------------+
```

- **Order:** Invites, Requests, then Online friends (joinable first, then by state: in the hub, searching, racing),
  Offline friends, then the tools. Empty states say what to do: "No friends yet. Add riders you've ridden with from
  Recent riders, or by name."
- **A row:** the level hexagon (R3's PcUiHexagon), the name, the presence line in words (3.1), the primary action.
- **The card:** the focused rider's header (as R3's profile sheet's), presence, buttons, "Friends since".
- **Add friend:** a sheet with the game's keyboard (the code sheet's and the rider name's, HUB.md 22.5 and 28.2);
  Send; the answer as a toast.
- **Recent riders:** a sheet: name, level, when and where you last raced, Add (or "Friends" / "Sent" / "Blocked" with
  Unblock).
- **Sent, Blocked:** sheets with Cancel and Unblock (Sent lists undelivered requests as pending, like any other).
- **Settings:** two flip rows (Friend requests from; Appear offline), saved at once (`PUT /v1/me/social`), and a
  "Profile privacy" row that opens Profile > Account (2.5).

### 6.2 The party card, the hero shot, the tiles

- **The card:** at the top of the Play tab's right column, above Online now: "Party 3 of 6" and "You lead" (or the
  leader's name), one row per member (the name, their first rider, a crown for the leader, "Customizing" or
  "Reconnecting" when so), then Invite and Leave; the leader's Confirm on a member offers Promote and Remove, and a
  flip row "Friends can join / Invite only". Alone: a compact tile, "Party: just you. Invite a friend" (Invite opens
  the Friends tab's online friends).
- **The hero shot:** the party's riders around you (`PcHubSceneHero` with up to 6 riders, as the lobby does; each
  member's first rider in their look, from the party rows' `riders` and `looks`), name tags with the level slot and
  the crown. H4 measured six front-end riders' memory and load in the lobby; the Play tab reuses that path.
- **The tiles by party size** (the Ranked tile is R3's; S3 adds the party's states):

| You are | Quick Match tile | Ranked tile |
|---|---|---|
| solo | as today | as R3 builds it |
| the leader of 2 | Find match (the party) | Race on, its sheet's help "A ranked Race with a duo needs 4 riders in the queue"; Showoff locked, "Ranked Showoff is solo" |
| a member of 2 | "Your party leader starts the search" | the same words |
| the leader of 3-6 | Find match (the party) | locked: "Ranked Race takes duos: parties of 3 or more play Quick Match and lobbies" |
| a member of 3-6 | "Your party leader starts the search" | locked, the same words |

Members see the party's search docked on every tab, and Cancel works; their Match options are read-only.
*Round MM (HUB.md 57):* both tiles became the Play tile and its Matchmaking sheet (one list since RANKED.md 19's
merge: no ranked duo or lock there): a party's Showoff reads "Solo only"; members see the leader's picks read only
("Party of N", "leader picks").

### 6.3 Invites on the Play tab, and the Play column's room

**The invite** shows as a slim banner, about 70 high, at the top of the Play column: "ExampleRider invites you to
their party  0:52", with Accept and Decline as two focusable, clickable buttons on Confirm, never on Alt (Square
anywhere on the Play tab is Quick Match). One banner, the newest ("+1" when more wait; all of them in Friends >
Invites). On other tabs and in the lobby the toast points to it; in the lobby, accepting needs leaving the lobby
(4.2), so the toast says "Answer in the hub".

**The column's room** (review S10, measured from hubplay.cpp): the column starts at y 186; today's tiles are Rejoin
127.2, Quick Match 172.8, Match options 52, Create lobby 127.2, Join lobby 127.2, with 14 between, so it ends at 707,
or 848 with Rejoin. The toasts' foot is at 948 and the prompt bar's top at 972. A full invite tile and R3's Ranked
tile stacked would end near 1,130. **The layout, to settle with R3** (which lands the Ranked tile first; RANKED.md 4.1
already says "beside Quick Match"): Quick Match and Ranked as one row of two tiles (293 each in the 600 column), the
invite banner, and Create lobby and Join lobby as one row. With everything showing (Rejoin, the banner, the Quick
Match and Ranked row, Match options, the Create and Join row) the column ends at about 791, 157 above the toasts'
foot; without the Create and Join row, at about 932 (16 above: too tight). The half-width tiles' titles (Quick Match's
is 56 today) and small lines need checking in the frame dumps (6.7). *Round MM (HUB.md 57):* Rejoin, the Play tile
(190; 236 with a second row of chips), the banner, Create and Join (112), and alone the party line (64; a party's card
stays on the right): the worst case ends at 865.

### 6.4 Elsewhere in the hub
- **R3's profile sheet** gains Add friend (or Friends / Sent / Accept), Invite to party (friends), and Block /
  Unblock (a dialog). So every place that opens it gets the social actions with no extra code there.
- **The lobby's roster:** **Confirm on a rider opens a small action sheet** (Profile, and Remove for the host). Square
  can't open the profile there: it is Ready (or Ride again) anywhere on the lobby screen, so RANKED.md 6.4's "Square
  ('Profile') on a rider in the lobby's roster" has to change with R3; today Confirm on a member opens the host's
  Remove dialog (hublobby.cpp), which moves into the sheet.
- **The lobby's open slot:** S3 makes open slots focusable items (today they are only drawn); Confirm offers "Invite
  a friend" beside today's AI rider / Empty: a sheet of your online friends with Invite.
- **The lobby's visibility row** (the host's: Friends can join / Code only; 4.5).
- **The results (the lobby's Last match card):** each human's row opens the profile sheet (R3); nothing new to draw.

### 6.5 Controller, keyboard and mouse
The game's named actions (UX1.md 2.4):
- **The Friends tab:** Confirm (Cross / A / Enter) does the row's primary (Join, Accept, Invite, Profile); Alt (Square
  / X / Space) the second (Invite to party, Decline): Alt is free there, since its screen-wide meanings belong to the
  Play tab (Quick Match) and the lobby (Ready); Option (Circle / B / F) a small action sheet (Profile, Invite to the
  lobby, Remove friend, Block); L1 / R1 the tabs; Back (Triangle / Y / Esc) closes a sheet, then Play.
- **The Play tab:** the invite banner's buttons and the party card's rows take Confirm only; Square stays Quick Match
  and Circle Match options. *Round MM:* Square searches the last picks (or cancels the search); Circle does nothing
  there now.
- **The lobby:** Confirm on a rider opens the action sheet (6.4); Square stays Ready / Ride again.
- **The mouse:** hover focuses, click activates, the card's buttons and the prompt bar are clickable. Spatial
  navigation as on every pc/ui screen; disabled items stay focusable and the help line says why. To settle with R3,
  which builds the profile sheet first.

### 6.6 The client: model, requests, the event stream

- **hub.h:** `PcHubSocial` (friends up to 100, requests in and out, invites up to 8, blocked, prefs; each friend: name,
  level, presence state, event, format, course title, riders, joinable and why, in your party) and `PcHubParty`
  (members as `PcHubMember` rows, the leader, open, state, busy, the reason it changed); events
  `kPcHubSocialChanged`, `kPcHubPartyChanged`; about 16 request kinds (7.2's calls). `GET /v1/me` gains `party`;
  the status gains `features` and `instance`.
- **A latest-wins slot, not ring items:** `PcHubSocial` is about 12 KB; in the ring's union every item would grow to
  that size. The Http back end keeps the newest social snapshot and party in two slots under its mutex and puts one
  small marker in the ring (never two pending); `pump()` copies the slot into the model and emits one event. So a
  burst of presence can never push a `race.results` out of the ring (7.3). **The drop path:** when the ring drops its
  oldest item and that item is a marker, it clears the pending flag, so a dropped marker can't stop the updates.
- **On every stream open** the client fetches friends and party (3.2); before any social call it reads
  `status.features` and, without `social`, hides the Friends tab, the party card, the profile sheet's social buttons,
  the lobby's "Invite a friend" and its visibility row (7.7). A party it had, then `instance` changed: "The party
  ended: the service restarted".
- **Toasts from diffs:** the client compares each new snapshot with the last (new request names, new invite ids, new
  friends) to raise 5.3's toasts on R3's queue; the first snapshot after a sign-in raises one summary.
- **hubfake.cpp:** a `social` script: two friends online (one in a joinable lobby, one racing), one offline, a request
  at 3 s, a party invite at 6 s; accepting forms a party with the fake leader, who starts Quick Match at 10 s (Match
  found follows). It drives every screen for the frame dumps with no network.
- **Test steps** (SSX3_HUB_TEST): `friend:NAME`, `accept:NAME`, `invite:NAME`, `acceptinvite`, `joinfriend:NAME`,
  `block:NAME`, `leaveparty`.

### 6.7 Checks
Frame dumps from the Fake and on loopback, at 16:9, 4:3 and 21:9, by eye: the Friends tab empty, with requests and
invites, with every presence state, its sheets (Add friend with the keyboard, Recent riders, Sent, Blocked,
Settings); the tab row with "Friends 2" at 4:3 beside the ping chip; the party card alone and with 2, 3 and 6 members,
with "Customizing" and "Reconnecting"; the hero shot with 6 party riders; **the Play column with Rejoin, an invite
banner and the Quick Match and Ranked row all showing**; the tiles for each party size (6.2); each toast, `lobby.left`
included; the profile sheet's social buttons; the lobby's action sheet, visibility row and "Invite a friend" sheet.
Pad, keyboard and mouse each reach every item. pc/ui's cost on the Friends tab under 0.3 ms a frame at 1080p (UX1's
gate). The usual gates: elf_check byte-identical, classic identical, both hosts build.

## 7. The hub

### 7.1 Data

**Where:** in its own file, beside the state file and named after it: `hub_state.social.json` (from `--state`, so the
release test hub's own state keeps its own; version 1, atomic, 0600; memory only without `--state`). Not inside
`hub_state.json`, which stays version 2: a rollback to a pre-0.9.0 hub would load a v3 state file, ignore the `social`
key and drop it at its first save, erasing every friendship and block, and a vanished block is a safety problem. An
older hub never opens the social file, so a rollback and a roll forward keep it. (R1's profile prefs live on the
account in `hub_state.json` and are exposed the same way: OPS.md (private notes)'s rollback step should copy `hub_state.json` too,
beside RANKED.md 12.3's results.db note; OPS.md (private notes) is not part of this design.)
- Friends, blocks and prefs are read on hot paths under the hub's `LOCK` (presence, every join), so they live in
  memory; results.db's rule is never to take `LOCK` inside its own lock, and its file can be off (`records_off`):
  social must not depend on the records.
- **Writes:** each social call changes memory under `LOCK`, then `save_social()`: a temporary file, fsync, rename. A
  failed save is logged, the change stands in memory, and the file is saved again on the next second's sweep until
  it succeeds; the call answers 200 (not today's 500 from a raising `save_state`, with the change kept in memory
  anyway).
- **Loading:** after the accounts. Rows naming an account that no longer exists (deleted while an older hub ran) are
  dropped and counted in the log. Expired requests and declines are dropped at load and once an hour.
- **Deletion:** the social rows first (the social file), then the account (the state file); a crash between leaves an
  account with no social data, and repeating the deletion finishes it.
- The file is rewritten whole on each change. At ten riders that is a few KB; at a thousand accounts with 50 friends
  each about 400 KB, still fine with requests rate-limited. A real database (DESIGN.md 7) takes the same tables later.

**The logical tables** (as SQL would hold them; stored as lists in the social file):

```sql
CREATE TABLE friendships (a INTEGER NOT NULL, b INTEGER NOT NULL, since REAL NOT NULL,
    PRIMARY KEY (a, b), CHECK (a < b));                      -- one row per pair, the lower account id first
CREATE TABLE friend_requests (from_id INTEGER NOT NULL, to_id INTEGER NOT NULL, at REAL NOT NULL,
    delivered INTEGER NOT NULL,                              -- 0: shown to its sender only (2.1)
    PRIMARY KEY (from_id, to_id));                           -- pending only: an answer deletes the row
CREATE TABLE declines (by_id INTEGER NOT NULL, from_id INTEGER NOT NULL, until REAL NOT NULL,
    PRIMARY KEY (by_id, from_id));                           -- 30 days: from_id's requests kept undelivered
CREATE TABLE blocks (by_id INTEGER NOT NULL, whom_id INTEGER NOT NULL, at REAL NOT NULL,
    PRIMARY KEY (by_id, whom_id));
-- per account: prefs {requests: "anyone" | "friends_of_friends" | "nobody", appear_offline: bool, party_open: bool}
```

```json
{"version": 1,
 "friends": [[1001, 1002, 1765900000.0]], "requests": [[1003, 1001, 1765910000.0, 1]],
 "declines": [], "blocks": [],
 "prefs": {"1001": {"requests": "anyone", "appear_offline": false, "party_open": true}}}
```

In memory, beside it: `S.friends` (account id -> set of ids, both directions), `S.requests`, `S.declines`,
`S.blocks` (sets of pairs). **Memory only:** parties (`Party`: leader, members with their join time, open, state,
its removed list), the lobbies' removed lists (on the Lobby), social invites (`S.social_invites`: id, kind, from, to,
the party or lobby, expiry, delivered; named apart from the alpha's sign-up `S.invites`), the invite cooldowns, the
cancels' times (2.4's 24 h), the busy flags, each viewer's last snapshot hash and the dirty set. **In the state
file:** the released names' holds (`names_held`, beside the names: 7.2; an older hub ignores the key, which costs
nothing).

### 7.2 The API (/v1)

Conventions as LEADERBOARDS.md 9.1: JSON, ISO 8601 UTC, `{error, message}` with the player's words, the hub's rate
limits. **No account id in any social reply, and riders are named by their current rider name** (case-blind in paths,
percent-encoded): the stored relations use ids, so a rename shows everywhere at once, and a deleted account vanishes
from every list. **A released name is held for 30 days** (S1's change to `name_take`; Q-S11): only its old owner can
take it back, and meanwhile every call naming it answers 404 "No such rider.", so a stale name from a results card or
a held snapshot can never reach another rider (it also keeps RANKED.md 6.2's "a renamed rider's old name 404" true
for profiles and the website's URLs). `requests` and `recent` join the reserved rider names (RESERVED); a rider who
already holds one keeps it (none today), since routes are told apart by method and segment count. (Lobby and queue
rows carry members' account ids today, to the lobby's members and the search's riders; the party rows below don't:
section 11 notes them for a later clean-up.)

| Call | What | Errors (409 `not_allowed` unless named) |
|---|---|---|
| `GET /v1/friends` | the social snapshot (below) | |
| `POST /v1/friends/requests {name}` | send a request, or accept theirs | 404 `not_found`; 2.1's words; 429 |
| `POST /v1/friends/requests/{name}/accept` | accept | 404 (no such request) |
| `POST /v1/friends/requests/{name}/decline` | decline (the sender's side unchanged: 2.1) | 404 |
| `DELETE /v1/friends/requests/{name}` | cancel your request | 404 |
| `DELETE /v1/friends/{name}` | remove a friend | 404 |
| `POST /v1/friends/{name}/join` | join their party or lobby (5.2) | 5.2's words; 503 `maintenance` for a lobby |
| `GET /v1/riders/recent` | Recent riders (2.1): `{riders: [{name, level, last_raced, course, friend, sent, wants_you, blocked}]}` | 503 `records_off` gives the lobby's members only |
| `POST /v1/blocks {name}` / `DELETE /v1/blocks/{name}` | block, unblock | 404; "You have 100 blocks." |
| `PUT /v1/me/social {requests, appear_offline, party_open}` | prefs (any subset) | 400 `bad_request` |
| `GET /v1/party` | `{party}`: your party, or null | |
| `POST /v1/party/invite {name}` | invite a friend (makes a party of one while pending: 4.2) | not a friend, full, racing, offline, in an event; 429; an undelivered invite (5.1) answers as a delivered one |
| `POST /v1/lobbies/{id}/invite {name}` | invite a friend to your lobby | as above |
| `POST /v1/invites/{id}/accept` / `.../decline` | answer an invite | 410 `gone` (expired, the place gone or full, a block since); 4.2's refusals from a lobby or a search |
| `POST /v1/party/leave` | leave | |
| `POST /v1/party/kick {name}` / `.../promote {name}` | the leader's (a kick adds to the removed list) | not the leader; no such member; promote while searching or racing |
| `PUT /v1/me/busy {busy}` | "customizing" or "" (4.8) | |

**Changed calls:**
- `POST /v1/queue`: by a member 409 `party` ("Your party leader starts the search"); by the leader the party's entry
  (4.4) after its checks, or 409 "Leave the lobby first." from a lobby; ranked from a party: `{"ranked": "race"}` by
  the leader of 2 calls R2's `ranked_search_group` (4.6; R2's `partner_*` and `too_far` errors pass through), from a
  party of 3 or more 409 `party` "Ranked Race takes duos.", `{"ranked": "showoff"}` from any party 409 `party`
  "Ranked Showoff is solo."
- `DELETE /v1/queue` by any member cancels the party's entry.
- Race Again's vote by a member: 409 "Your party leader decides" (4.7).
- Lobby create, join and leave as 4.5; `POST .../kick` also removes from the party; a lobby join refused for a reason
  from someone's choice answers "You can't join that lobby." (2.3, 4.5).
- `GET /v1/me` gains `party`; `GET /v1/status` gains `features` (`"social"` when on: 7.7) and `instance` (random at
  each start, 4.1).
- New event kinds: `friends.updated`, `party.updated`, `lobby.left` (7.3).

**The social snapshot** (`GET /v1/friends`, and the `friends.updated` event's data):

```json
{"social": {
  "friends": [{"name": "ExampleRider", "level": 15, "since": "2026-12-12T20:01:00Z", "in_party": false,
               "invited": false,
               "presence": {"state": "lobby", "event": "race", "format": "", "course": "Snow Jam", "riders": 3,
                            "of": 6, "ranked": false, "party": 2, "joinable": true, "why": ""}}],
  "requests_in": [{"name": "RiderC", "level": 8, "at": "2026-12-16T18:00:00Z"}],
  "requests_out": [{"name": "RiderD", "at": "2026-12-16T18:05:00Z"}],
  "invites": [{"id": "K7M2QAXB", "kind": "party", "from": "ExampleRider", "expires_in_ms": 52000,
               "party": {"riders": 2}},
              {"id": "P3RT9WZD", "kind": "lobby", "from": "ExampleRider", "expires_in_ms": 101000,
               "lobby": {"event": "race", "format": "", "course": "Snow Jam", "riders": 3}}],
  "blocked": [{"name": "RiderE", "at": "2026-12-14T09:00:00Z"}],
  "prefs": {"requests": "anyone", "appear_offline": false, "party_open": true},
  "limits": {"friends": 100, "requests_out": 10}}}
```

`presence.state`: `offline` | `hub` | `searching` | `lobby` | `racing` (3.1; offline carries nothing else). `joinable`
and `why` are the viewer's own (3.1). `requests_out` lists undelivered requests like the others (no field tells
them apart). `expires_in_ms` is left out of the snapshot's hash (3.2): the client counts down from receipt. `level` is
the number only (RANKED.md 6.2), from the hub's in-memory level cache (R2 keeps one for the queue).

**The party** (`GET /v1/party`, `party.updated`):

```json
{"party": {"leader": "ExampleRider", "open": true, "state": "hub",
           "members": [{"name": "ExampleRider", "level": 15, "riders": [4, 0, 8, 5, 9, 6], "looks": [[], [], [], [],
                        [], []], "leader": true, "you": false, "away": false, "busy": ""}]},
 "reason": ""}
```

`state`: `hub` | `searching` | `lobby` | `racing`. `party` null with a `reason` when you left or were moved out
("ExampleRider removed you from the party", "You were away too long and left the party"); after a hub restart the
hub remembers no party, and the client tells it from `instance` (4.1).

### 7.3 The transport

- **Keep the event stream** (server-sent events, `GET /v1/events`). DESIGN.md 7 planned a WebSocket for presence;
  round H2 chose server-sent events because Python's standard library has no WebSocket server, and every live update
  social needs goes hub to game. Calls stay REST. Nothing new to install, proxy or open.
- **Three new events:** `friends.updated {social}` (the whole snapshot: latest wins, so order and loss don't matter),
  `party.updated {party, reason}`, and `lobby.left {reason}` (a party move or a removal, shown as a toast: 4.5).
  Party moves otherwise ride today's events (`lobby.updated`, `match.found`, `race.ready`). Old clients ignore unknown
  kinds and keys (hubhttp.cpp's `dispatch` and `apply`).
- **The ring:** the client's ring holds 64 items and drops the oldest, and nothing drains it during a race (HUB.md
  14.4). Two rules keep social from pushing a `race.results` out: the hub holds social events for racing riders
  (3.2), and the client keeps social in latest-wins slots with one marker (6.6, with its drop path). Either alone
  would do at ten riders; both make it hold at any size.
- **Cadence:** pushes coalesced to one snapshot a second per viewer, only on change; keep-alives as today. On every
  stream open: the status, `me`, friends and party fetched again.

### 7.4 Anti-abuse
2.4's limits; invites to friends only; one generic refusal for the receiver's prefs (2.1); declined and blocked
requests kept undelivered (2.1); a block's social effects (2.3); a removed rider stays out of that lobby and that party
(4.2, 4.5); the invite cooldown after a decline and no toast for a quick re-send (2.4); request spam bounded by 10
pending, 20 a day and the 30-day decline; every new route in `hub_fuzz.py`'s request mix.

### 7.5 Moderation
- **Bans:** a banned account vanishes from friends' lists while banned (back as it was on unban), its requests and
  invites are dropped, it leaves its party (4.9), and it can't be joined.
- **The admin socket:** `social WHO` prints counts only (friends, requests in and out, blocks made, blocked by) and
  `social clear-requests WHO` drops a rider's outgoing requests (spam). Counts, not names: who blocked whom is private,
  and a high "blocked by" count is the signal staff need. The website's admin account detail shows the same counts.
- **Reports** don't exist yet (HUB.md 5.1's `POST /v1/reports`, "before a public release"); in the alpha, Discord.

### 7.6 Export and deletion
- **The export** (`GET /i/v1/accounts/{id}/export`) gains `social`: friends (name, since), requests in (name, at) and
  out (name, at; undelivered ones look like the others), blocks made (name, at), the declines this rider made ("you
  declined ExampleRider, until ..."), the prefs. Never who blocked or declined this rider.
- **Deletion** removes every row about the account: friendships, requests and declines both ways, blocks made and
  blocks of it; it leaves its party; its invites are dropped. A deleted rider who comes back with a new invite and a
  new account starts with no blocks of it: invites gate it in the alpha; a public release needs an answer (11).

### 7.7 The switch
`--social` (on by default from 0.9.0's hub): off, the social routes answer 503 `social_off`, `status.features` lacks
`social`, and the game hides the Friends tab, the party card, the profile sheet's social buttons, the lobby's "Invite
a friend" and its visibility row. A 0.9.0 client on an older hub (a rollback) sees no `features` and does the same.
0.9.0 can then ship ranked without social if S3 runs late, and a 0.9.1 turns it on (Q-S10); ranked duos go with it
(4.6).

## 8. The website

**In 0.9.0 (S4, Q-S9):**
- **The privacy page** names what social stores (friends, requests, blocks, the two prefs), who sees presence (your
  friends, unless you appear offline), that friend lists are never public, and that the hub keeps no presence history.
  Its words for what friends see: the state, the event and course and how many riders are with you, never their
  names; "in a small alpha, that number can tell a friend who you are with", and appear offline still counts you in
  searches and races (3.1, 3.3).
- **The export** passes the hub's new `social` part through (the contract file and ContractTests gain its schema).

**Not in 0.9.0:** friends or requests on `/account`, friend lists on `/riders/{name}`, presence anywhere on the site.
Friends are made where riders meet: in the game. A later `/account` section (S: the lists with Remove, Cancel and
Unblock through the internal API, the hub staying the one writer: WEB.md 3.2) is the first thing to add if testers
ask.

## 9. Steps toward 0.9.0

| Step | What | Size | Tests |
|---|---|---|---|
| **S1** the hub: friends and presence | the social file (7.1: fsync, the retried save, orphans dropped at load), requests with the delivered flag, friendships, declines, blocks, prefs, limits (2.4), the name hold (7.2), Recent riders (a pre-route dispatch), presence (3.1) with the per-viewer joinable and why, the dirty set, the per-viewer snapshot and hash, held for racers and sent after `race.results`; appear offline's exclusions (3.3: `online.riders`, R2's early start count); `friends.updated`; the lobby join refusals; export, deletion, bans, `social` on the admin socket; `--social`; `features`, `instance` | M: ~750 lines of hub_stub.py + ~500 of tests | `--self-test`'s new social suite: each request path (crossing requests accept; a decline leaves the sender's Sent unchanged and keeps a re-send undelivered for 30 days; cancel; a re-send within 24 h raises no toast; expiry with a fake clock), the generic refusal for each receiver pref (identical body), "Unblock X first.", every limit and 429, remove; a block (friendship gone, the blocked side's request kept undelivered, no presence, joinable "Not open to join" per viewer, the lobby refusal both ways with the removal's and Code only's identical body, **and the two still matched together in Quick Match and in ranked**: Q-S2); the prefs (friends of friends, no one; appear offline: every social reply about the rider identical to an offline one, left out of `online.riders` and the early start count, as is to the party); each presence state (hub, searching with and without ranked, lobby joinable and not, racing, a member who quit the race reading Racing, Free Ride); coalescing (at most one push a second, none when unchanged, none from an invite's countdown); nothing to a racer and one snapshot after `race.results`; a fresh stream resets the hash; a rename shown, the old name held (404, then free after 30 days with a fake clock; its owner takes it back); a deleted account gone, a banned one hidden and back; **no account id in any social reply**: fixture accounts with distinctive ids (987654301 ...) and a scan of every value, numbers and strings, not only the keys; Recent riders on a fixture results.db with a deleted and a banned rider (skipped) and a blocked one (shown "blocked"); export (the decliner's declines, never the sender's) and deletion; the social file round-trips, a failed save retried, a row naming a missing account dropped at load, a pre-0.9.0 state file untouched; `hub_fuzz.py` with the routes |
| **S2** the hub: parties and invites | `Party` (4.1-4.3), the removed list, invites (5.1: delivered or not, the 10-minute cooldown) and their expiry, join from presence (5.2) with the lobby's admission (4.2, 4.5), Quick Match entries and first-fit (4.4) on R2's shared-ticket shape, the members' build and data checks, any member's cancel, **any change stops the search**, `party_changed` from every path in 4.9, lobbies (4.5: create, join, leave, removal, `lobby.left`), Race Again with a party (4.7, its order), time-outs, `boot`, busy (4.8), **ranked duos** (4.6: the leader of 2 calls `ranked_search_group`, the refusals, a duo no-show's party end), R2's early start exclusions, `party.updated` | L: ~1,000 lines + ~800 of tests | party suite: invite, accept, decline, expiry (60 s, 120 s, the place gone or full); a party of one from an invite ends on its decline or expiry and never shows; join open and invite-only; a party in a stranger's Code-only lobby refuses a friend of its leader (the review's S2 scenario); leave, remove (the removed list: Join refused, a member's invite accepted), promote (refused while searching); the leader leaves (the longest-present leads); sizes (6; Showoff Quick Match refused; a lobby without room refused; a party of 3 making a lobby with a saved Showoff gets Jam); Quick Match: a party of 2 + four solos = one race of 6; parties of 4 and 3 never share (the 4 starts with AI at 60 s); the anchor always picked; **two entries matched together though a rider of one blocked a rider of the other** (Q-S2); a member's old build refuses the leader's search naming them; a member's cancel; a leader's `POST /v1/queue` from a lobby refused with the members left in place (the review's S1 scenario); Race Again: the leader's yes takes the present members only, a member who quit or is busy leaves the party, a member's vote 409, a closed vote leaves the party in the hub; the lobby table's every row; a member's time-out never mid-race; a `boot` sign-in leaves (kept while its race runs, gone before the vote); busy refuses the leader's moves, stops a search and lapses; **duos:** the leader of 2's ranked Race search makes one entry, a member's call 409 `party`, a party of 3's 409, Showoff 409, each `partner_*` and `too_far` worded, a duo + 1 never starting and the tile's "a duo needs 4", a fourth searcher starting it, a member leaving mid-search ending the entry for both with 4.4's words, a call-off with both present re-queued as a duo, a call-off with the member a no-show ending the party and re-queuing the leader alone; **a randomized sequence test** (review S13): the hub's functions driven directly with a fake clock through random party, lobby, Quick Match and ranked queue, invite, accept, block, kick, promote, time-out, `boot`, busy, ban and delete steps, seeded and repeatable, with a checker after every step: each member where the leader is but for 4.1's three exceptions, no account in two parties or two queue entries, no entry holding a non-member or only part of a party, no blocked pair within a party, a duo entry only from a party of 2; `hub_bots.py` gains `--social` (accepts requests and invites) and `--lead-party` |
| **S3** the game (**built**: section 14) | `PcHubSocial`, `PcHubParty`, the calls and events (6.6) with the latest-wins slots and the marker's drop path; the Friends tab and its sheets (6.1); the party card, the hero shot's party, the tiles by party size (6.2); the invite banner and the Play column's new rows (6.3); the profile sheet's buttons (R3's), the lobby's action sheet, focusable open slots with "Invite a friend", the visibility row and the saved line's version (6.4, 4.5); `lobby.left` as a toast in place of the "Lobby closed" dialog for party moves; the social toasts on R3's queue (5.3); the features gate (7.7); busy around the retail screens; hubfake's `social` script; the test steps | L: ~2,200-2,500 lines of pc/hub (and a little pc/ui: the toast's tone) | 6.7's frame dumps; `hub_check.sh --social` (you + 2 HTTP bots, `--alpha`): the bots friend you and you them, a bot leads a party you join from Friends, the party's Quick Match puts all three in one race, all three back in the hub with the party intact (`party.updated` after `race.results`), a join of a friend's lobby from Friends, a block keeps a bot out of your lobby (and the same bot can still land in your Quick Match: Q-S2), a party move arriving as a toast; a race with presence churn during it ends with its `race.results` received (the ring check); the usual gates (elf_check, classic, both hosts, the determinism audit unaffected: no pc/net change) |
| **S4** the website (**built** with R4: WEB.md 6.12) | the privacy page's paragraph (8's words); the export's `social` schema in the contract | S (with R4) | `web/build.sh ci` (the contract's export schema), the privacy page's text by eye |
| (R5) | the rehearsal gains a social evening: the testers make friends from Recent riders, party up, Quick Match together, join a lobby from Friends; a scratch account's block; a duo's ranked search with four testers on | - | R5's checklist |

**One 0.9.0, in this order** (hub_stub.py has one writer at a time; the game's pc/hub likewise):

| Order | Round | Files | Waits for |
|---|---|---|---|
| 1 | R2: the hub's ranked, with the duo entry (**built**: RANKED.md 13) | hub_stub.py, pc/net | R1 (built) |
| 2 | R3: the game's profile, Ranked tile and toast queue, **beside** S1: the hub's friends and presence | pc/hub; hub_stub.py | R2 |
| 3 | S2: the hub's parties, invites and ranked duos | hub_stub.py (`queue_step` on R2's entries) | S1, R2 |
| 4 | S3: the game's social | pc/hub | R3 (the profile sheet, the toast queue, the Ranked tile), S2 |
| 5 | R4 + S4: the website | web/ | R2, S1 |
| 6 | R5: polish and the rehearsal, ranked and social together | all | all |

S1 runs beside R3 because they share no file; R3 and S3 settle the Play column (6.3), the lobby's roster buttons (6.4)
and the toast queue (5.3) together, R3 first. If social runs late, 0.9.0 ships with `--social` off and S3 follows as
0.9.1, ranked duos with it (7.7).

## 10. Questions for the user

Each has the default the build uses unless the user says otherwise.

**Answered (the user, 2026-12-16):**
- **Q-S1: ranked Showoff stays solo; ranked Race allows a duo** (a party of 2) to queue together when the two are
  close enough in rank, and a ranked Race with a duo in it needs at least 4 humans (RANKED.md's queue: round R2
  built the group entry, RANKED.md 13.2; S2's party of 2 calls it: 4.6). Parties of 3 or more: Quick Match and
  lobbies only.
- **Q-S2: a block covers the social features only** (requests, invites, joining each other's lobbies and parties,
  presence); Quick Match and ranked can still put the two riders in the same race (2.3).
- **Q-S3 and Q-S4: yes,** new lobbies and parties are open to the host's or leader's friends by default
  (switchable to code / invite only: 4.2, 4.5).

**Open** (defaults as written):

- **Q-S5 Who may send you friend requests, by default?** [Anyone; the choices are Anyone, Friends of friends, No one.]
- **Q-S6 What friends see:** the state, the event and course, a lobby's or party's size; never who is with you, the
  code, or a last seen time? [Yes. Appear offline hides all of it. In a three-rider alpha a size can say who: the
  privacy page says so (8).]
- **Q-S7 Race Again in a party:** the leader's vote counts for the party and takes the members who are present into
  the new match (4.7)? [Yes; members who quit the race or are away leave the party.]
- **Q-S8 A party of two in Showoff Quick Match:** refused, pointing to a Showoff lobby? [Yes; the alternative is to
  pair them with each other at once, which is a lobby by another name.]
- **Q-S9 The website in 0.9.0:** only the privacy page and the export; friends are managed in the game? [Yes; an
  `/account` Friends section is the first addition if testers ask.]
- **Q-S10 Social behind a hub switch,** so 0.9.0 can ship ranked without it if social runs late (then 0.9.1, ranked
  duos with it)? [Yes.]
- **Q-S11 (new in v2) Hold a released rider name for 30 days** after a rename, so a stale name never reaches another
  rider (7.2)? [Yes: 30 days, the rename cooldown's length; only the old owner can take it back. The cost: a tester
  can't take a name another tester just gave up.]
- **Q-S12 (new in v2) A duo whose partner missed a ranked start:** the party ends and the present rider searches on
  alone, as R2 built (4.6)? [Yes. The alternative: both back in the hub with the party, nobody re-queued, which
  means changing R2's re-queue for duos from a party.]
- **Q-S13 (new in v2) Appear offline left out of "riders online"** (the game's Online now and the website's
  `/status`) and R2's early start count (3.3)? [Yes. The alternative: counted, and the setting's help says the counts
  can give you away.]

## 11. Not in 0.9.0 (unless the user wants it)

Text or voice chat (Discord carries it); watching a friend's race from the hub (a spectator slot and token: a race
server feature); joining a race under way (the descriptor fixes its humans); in-game reports (before a public
release); friend suggestions; importing Discord friends (the sign-in asks Discord for the id and username only, and
stays that way); public friend lists; friends on the website; presence on the website; notifications outside the game;
parties of 3 or more in ranked, and duos in ranked Showoff (Q-S1); blocks in matchmaking (Q-S2); keeping blocks across
a deleted and re-made account (7.6: before a public release); lobby and queue rows without account ids (a
lobby-scoped slot number instead: a clean-up for the public release).

## 12. S1 as built (round S1, 2026-12-16)

The hub's friends and presence, in `tools/online/hub_stub.py` (its social section, before Quick Match; standard-library
Python). Parties, invites and ranked duos from parties are S2; the game's side is S3. The hub's API as built: HUB.md
section 52. Where the build chose something the design left open, or differs from it:

**The social file** (7.1): `hub_state.social.json` beside `--state` (the state file's stem + `.social`), version 1:
`friends` [[a, b, since]] (a < b), `requests` [[from, to, at, delivered]], `declines` [[by, from, until]], `blocks`
[[by, whom, at]], `prefs` {id: the non-default prefs}. A temporary file, fsync of the file and the folder, a rename,
0600. A failed save is logged once ("kept in memory"), the call still answers 200, and the next second's sweep saves
again until it works. At load: rows naming a missing account dropped and counted in the log, expired requests and
declines dropped (and once an hour after); an unknown version or a broken file is not loaded and never saved over
(logged; the hub runs with an empty book until the file is fixed). Test (dev) accounts' rows are never saved, like the
accounts. `hub_state.json` stays version 2 with one new key, `names_held` (an older hub ignores it).

**Requests** (2.1, 2.4): the checks in order: 404 "No such rider." (a held name too), "That's you.", "You're already
friends.", "Unblock NAME first.", "Already sent.", 100 friends, crossing requests (an accept), 10 waiting, 20 a day
(429 `rate_limited` "Try again tomorrow."), then the receiver's choice (No one, Friends of friends without a friend in
common, or 50 waiting): one refusal for all three, "That rider isn't taking friend requests." A request is delivered
unless the receiver blocks the sender or declined them in the last 30 days; an undelivered one answers and lists like
any other on the sender's side. Every social call replies with the snapshot and **`result`** (`sent`, `accepted`,
`declined`, `cancelled`, `removed`, `blocked`, `unblocked`). **`requests_in` rows gain `quiet`** (true: a re-send
within 24 h of the sender's cancel; S3 raises no toast for it). The day's count of requests is in memory (a restart
forgets it).

**Blocks** (2.3): ending a friendship, dropping the blocker's own request, keeping the blocked rider's request
undelivered (an unblock doesn't deliver it); the log line names no target. Blocks still keep a rider out of a lobby
with `--social off` (a safety rule should not depend on the switch). Quick Match and ranked ignore blocks (Q-S2;
tested).

**Presence** (3.1, 3.2): a racer is anyone with a race that isn't `done` (Quick Match's results and vote count as
racing; a lobby's finished race doesn't); a member who left a race reads Racing until it ends. A ranked search reads
just Searching (`event` ""). The **dirty set** is fed two ways: every social call marks the riders it touches, and
each second's sweep compares each signed-in rider's presence signature (state, lobby, its riders and settings, the
race) with the last one, so no hub path that moves a rider can be missed. The viewers to refresh are the dirty riders,
their friends, and racers whose hold ended; each gets its snapshot only if its hash changed (`expires_in_ms` left out),
one per second at most; a social reply counts as sent (its hash is stored). A rider with no event stream is skipped;
a racer is held and gets one snapshot right after `race.results` (Race.finish). Opening a stream forgets the hash.

**Join from Friends in S1:** `POST /v1/friends/{name}/join` joins a friend's lobby already (S2 adds the party), so a
lobby's joinable is real and testable now. Its refusals carry no names: "They're offline.", "They're not in a
lobby.", "They're searching.", "Their event is under way."; a refusal from someone's choice (a block either way with
any member, a removal, Code only from Friends) is "You can't join that lobby." for both join paths, logged by id only.
New lobbies default to visibility 1 (friends can join: Q-S3); a kick adds the rider to the lobby's removed list (S2
adds the party's).

**Appear offline** (3.3, Q-S13): answered exactly as offline in every social reply (presence, join), left out of
`/v1/status`'s `online.riders`, the internal status's `signed_in` (the website's "riders online") and R2's ranked
counts; its lobby's members see it as it is (they share the lobby).

**The name hold** (7.2, Q-S11): a rename holds the old name for 30 days (not a change of case only); every call naming
it answers 404, nobody else can take it (409 `name_taken`, the taken name's reply), a dev sign-in can't use it. Its old
owner may take it back, but the rename cooldown (also 30 days, from the same moment) still applies, so within the hold
only an admin's rename (the website's, forced) can give it back. (Round S2 changed this: taking it back is a revert,
with no cooldown: section 13.) A deleted account's name is not held (its rows are gone; the name is free at once).

**Bans and deletion:** a ban drops the rider's requests both ways and hides it from every list; its friendships and
blocks stay and show again on unban. A deletion drops every row naming the account and saves. The export's `social`:
`friends`, delivered `requests_in`, `requests_out`, `blocks`, the `declines` the rider made, `prefs` (no ids).

**R2's counts with `in_race`:** a rider whose lobby race ended (or who didn't take a carried vote) keeps `acc.race`
set; R2's early start count and the duo's busy checks read that as racing. S1 adds `in_race()` (a race that isn't
done) and uses it there; the ranked self-test is unchanged and passes.

**Checks (round S1):** `hub_stub.py --self-test`, every suite OK; the new social suite covers each case of section 9's
S1 row (on fixture accounts 987654301..., temporary files, faked wall and monotonic clocks), the HTTP side with real
clocks (Recent riders on a made-up results.db with a deleted, a banned, a blocked, a 40-day-old and a failed-race
rider; records off; `friends.updated` on a real event stream; the per-call 429), and scans 317 social replies and
events for any account id (every key and value, numbers and strings, with a positive control). Mutation runs (the
delivered flag, online.riders, `in_race`, the racer hold, the ranked count, the lobby block, an id in a reply, the
stream's reset) each fail the suite. `hub_fuzz.py` (seeds 1 and 7) with the social routes and a warm-up that makes
the two riders friends, blocks and unblocks: OK. A loopback check with `hub_bots.py --friends --block` (3 made-up
riders, dev sign-in): requests, accepts and a crossing accept, a lobby joined from Friends, the blocked rider reading
"Not open to join: ask for an invite." and refused with "You can't join that lobby.". The website's contract is
unchanged (S4 adds the export's `social` schema), so its contract test wasn't run.

**Not in S1:** the website's admin account page counts (7.5; the website's round), the export's schema in the
contract (S4), parties, invites and `GET /v1/me`'s `party` (S2).

## 13. S2 as built (round S2, 2026-12-16)

The hub's parties, invites and ranked duos, in `tools/online/hub_stub.py` (a section after S1's, on its friends,
presence and dirty set, and on R2's shared ticket; standard-library Python). The game's side is S3, the website's S4.
The hub's API as built: HUB.md section 54. Where the build chose something the design left open, or differs from it:

**The party** (4.1, 4.2): `Party` in memory (id, leader, members with their join times, the removed list). A party of
one exists only while an invite of its leader's is held; it moves as a solo rider (a search, a lobby: only a party of
2 or more moves as a party), is never shown in presence, and ends with its last invite (the sweep drops a stale invite
within a second). The leader's role passes to the member who joined first ("You lead the party now"). Leave keeps you
where you are (the hub or the lobby); remove (`POST /v1/party/kick`) also takes the member out of the party's lobby
(4.2, `lobby.left`) and is refused while the party races ("Not during an event."); promote is refused while it
searches ("Not during a search.") or races. **Every change goes through `party_changed`:** the party's search stops
(each member told why), the leader rule, `party.updated` to each member, presence marked dirty.

**Invites** (5.1): ids of 8 from the lobby codes' alphabet. A party invite: any member, to a friend; with no party it
makes a party of one. Refused at once: offline (Appear offline the same) "They're offline.", racing "Invite after
their event.", "They're already in your party.", "Your party is searching.", "Not during an event.", "Your lobby is
full." (the party's lobby full or starting: such an invite could never be used), "Your party is full.", "Already
invited.", 10 a minute (429 "Too many invites. Try again in a minute."). **Not delivered, answered alike** (the
inviter's row shows Invited until it would expire): a block either way with anyone in the party, the party's lobby
refusing the friend (a removal or a block), or the friend's decline of this inviter in the last 10 minutes. A lobby
invite: any member of an open lobby with room; undelivered on the lobby's own refusal or the decline cooldown. Life:
60 s (a party's), 120 s (a lobby's), sooner when its inviter left the place, the place is gone, under way or full (the
party at 6, its lobby full). 8 held per rider (the oldest dropped). An accept that can no longer work for any of those
reasons, or a block since, answers one body, 410 `gone` "That invite has expired."; "X's party is searching." and the
own-place refusals ("Try again after your event.", "Leave your lobby first.", "Cancel your search first.") are 409.
Accepting while in another party leaves it first (its search stops); a lobby invite to a party's leader brings the
party if the lobby takes it whole.

**Join from Friends** (5.2): `POST /v1/friends/{name}/join` tries the friend's party first (a party of 2 or more that
you aren't in): `party_admits` in 3.1's order (an event, a search, "Their party is full.", its lobby under way or
full, then one sentence for every choice: invite only, not the leader's friend, the removed list, a block with anyone
in it, its lobby not admitting you: the host is the leader, or the lobby is open to friends and its host is your
friend: the review's S2 scenario) and joins the party, and its lobby with it. A refusal from someone's choice reads
"You can't join that party." (presence: "Not open to join: ask for an invite."). **A friend in a lobby whose party
won't take you but whose lobby would: Join takes you into the lobby (S1's join), not the party.** Presence gains
`party` (the friend's party size, 2 or more) and, for a friend in the hub, `joinable` from the party; in a lobby,
joinable when the lobby or the party admits you. Friends rows gain `in_party` and `invited` (an invite of yours to
them, delivered or not, still good).

**Quick Match** (4.4): only the leader searches (a member's call 409 `party` "Your party leader starts the search.");
the party is one entry, its riders sharing one ticket; `queue_step` takes entries first fit from the oldest (the anchor,
always picked) and never splits one; blocks play no part (Q-S2). `queue.status` shows the searcher's own group (found,
the AI fill counted from its anchor). Before a search, a lobby or a join the leader's party must be in the hub ("Leave
the lobby first.": refused before anything moves, the review's S1 scenario), nobody busy ("Waiting for X
(customizing)."), nobody in an event under way ("X is in an event. Try again after it."), every member's last build
and data accepted ("X needs the update.", "X's game data differs from the service's."). Showoff Quick Match from a
party: 409 "Showoff Quick Match is 1v1: make a Showoff lobby for your party." (Q-S8; *round SP:* "A party plays Showoff
in a lobby.", and only when no other pick is left: HUB.md 68). Any member's cancel ends the
entry ("X cancelled the search"); any change stops it: `queue.status` idle with `reason` "party" and the words.

**Lobbies** (4.5): as its table; a party bigger than `--lobby-max` can't make one; a party of 3 or more making a lobby
with a saved Showoff gets Jam and the reply's `notice` ("Showoff is a 1v1: your party of 3 plays Jam."). The new
`lobby.left {reason}`: a time-out ("You were away too long and left the lobby."), the leave after a restart ("You left
the lobby after its event: your game restarted."), the party's moves ("Your party left the lobby with X"), a party
removal ("X removed you from the party"); the host's kick keeps `lobby.kicked` (old and new clients show it).

**Race Again** (4.7, Q-S7): the leader's yes counts once for each member present (its stream open), not busy, not
AUTO at the race's end and still in the race; its no takes those votes back; a member's own vote 409 `party` "Your
party leader decides.". When the vote carries, the leader's members it didn't take leave the party ("Your party went
on to the next event without you"). A member who leaves the party during the vote loses the vote its leader cast (it
may vote itself); a rider who moves elsewhere during a vote leaves it.

**Time-outs, `boot`, busy** (4.8): a member (the leader too) with no event stream for `--member-timeout` leaves its
party ("X lost connection"), counted from its last stream, its race's end or its lobby race's end, never while its
race or vote runs; in a lobby it is S1's removal (the party stays). A restarted game (`boot`: the refresh's and the dev
sign-in's) leaves its party, unless the party's race it is in runs: kept for Rejoin, it leaves at the race's end,
before any vote ("You left the party: your game restarted"). `PUT /v1/me/busy {busy: "customizing" | ""}` lasts 10
minutes, shows on the party card, refuses the leader's moves and stops the party's search ("X is customizing").

**Ranked duos** (4.6, RANKED.md 13.2): the leader of 2's `{"ranked": "race"}` is R2's `ranked_search_group([leader,
member])`; a member's call 409 `party`; a party of 3 or more 409 "Ranked Race takes duos."; Showoff 409 "Ranked Showoff
is solo.". R2's refusals in 4.6's words, the partner named and nothing of theirs: "X hasn't opened ranked yet.", "X
can't search ranked right now.", "X needs the update.", "X is busy.", too far "You're more than 300 rank points apart: a
duo's limit." (`limit` kept). Any party change stops the duo's entry. A call-off with both back: R2 re-queues the duo,
the party whole; with the member a no-show (Q-S12's default): the party ends and the leader searches on alone ("X
missed the start: you're back in the search alone", "You missed the start: you left the party"). R2's early start no
longer counts members of a party of 3 or more as eligible riders (idle or online).

**`party.updated {party, reason}`** goes to each member on every change, `party` null with the reason when one is out;
held while its rider races and sent right after its `race.results` (S1's hold); the each-second sweep sends one when a
party's view changed otherwise (a busy flag lapsing, the leader's state). `GET /v1/me` gains `party`.

**Blocks inside a party** (2.3): the blocker leading removes the other (onto the removed list; nobody is thrown out of
a lobby); a member blocking another member leaves the party. **Bans, revokes, deletion:** the rider leaves its party
first; its invites (both ways) go.

**The rename revert** (S1's open question, decided as the brief asked): during a renamed name's 30-day hold its old
owner may take it back at once, without the rename cooldown and without starting a new one; anyone else still gets
`name_taken`; the name it gives up is held for it the same way.

**The log:** party actions by account id ("party 4: 1012 joined (2, an invite)"; "queue: party 4 (3 riders)
searches"); lobby lines keep their names but not with a party id.

**Checks (round S2):** `hub_stub.py --self-test`, every suite OK (13). The new party suite covers each case of section
9's S2 row on made-up accounts (987650001...) with faked clocks and a stand-in for the race server's start, plus the
leader's own lobby time-out, a block inside a party and a member's data check; **the randomized sequence test**: 4
seeds x 2,500 steps of invites, accepts, joins, leaves, kicks, promotes, lobbies (create, join, leave, kick, ready,
start), Quick Match and ranked searches (a stand-in for ranked's own checks), cancels, races finished and called off
(no-shows), votes, blocks, busy, dropped streams and sweeps, boots, bans and deletions, with the invariant checker after
each step (each member's race, ticket and lobby the leader's, no account in two parties or queue rows, no entry with a
non-member or part of a party, no blocked pair in a party, a ranked group only a duo, a party of one only with an
invite held, lobbies and their members agreeing); seed 1 run twice gives the same steps and answers. Mutation runs (a
party search missing a member, a party lobby join missing one, a block inside a party left alone, a leave that doesn't
stop the search) each fail the suite. On loopback inside the suite, `hub_bots.py --social --lead-party` against the
hub with R2's stand-in race server: a party of 3 + 3 solos (Race Again carried with the party, a member's vote 409), a
party of 2 + 4 solos, a ranked duo that a third searcher doesn't start and a fourth does (min_humans 4). The same three
runs against a separate hub process (dev sign-in, `--ranked-level 1`, `--ai-fill 2`): as expected, no traceback.
`hub_fuzz.py` seeds 1 and 7 (6,000) with the party routes and a warm-up that puts both riders in a party in a lobby:
OK. The website's contract is unchanged (no internal API change), so its contract test wasn't run. About 4,100 party,
invite and social replies and events of the party suite carry no account id (S1's scan, with its positive control).

**Not in S2:** the game's side (S3: the Friends tab's invites, the party card, `party.updated` and `lobby.left`; today's
client passes both kinds by harmlessly), the website's (S4); parties and invites live in memory only (a hub restart ends
them, as designed).

## 14. S3 as built (round S3, 2026-12-16)

The game's side of S1-S2, in `pc/hub` on pc/ui (a new `hubsocial.cpp`: the Friends tab, its sheets, the party card, the
banner, the action sheets; the rest in the existing pages). The client's API use and the screens: HUB.md section 55.
Where the build chose something the design left open, or differs from it:

**The model** (6.6): `PcHubSocial` (friends with presence, requests in / out, invites, blocked, prefs, limits),
`PcHubParty` and `PcHubRecent` in `pc/hub/hub.h`, kept by the client from `friends.updated`, `party.updated`, the calls'
replies (each carries the snapshot) and `GET /v1/friends` + `GET /v1/party` at every stream open (a fresh stream: a
fresh snapshot). **The latest-wins slots:** the HTTP back end holds one social and one party snapshot under its lock,
with at most one marker each in the event ring of 32; a newer snapshot replaces the slot's and adds no item; the pump
hands the slot over at its marker; a marker the full ring drops clears its flag, and the drain hands over a slot whose
marker went. So no number of social pushes can take a ring place from `race.results`; the client coalesces its own
social, party and recent events likewise (one waiting at most). **The features gate** (7.7): a status without `social`
hides the Friends tab, the profile sheet's buttons and every social row, and clears the model; a changed `instance` ends
the party in the model with "The party ended: the service restarted".

**Toasts** (5.3) on R3's queue as kind Social (three waiting, then folded into one): the first snapshot's summary ("2
friend requests and 1 invite"), a new request (not a quiet re-send), an accepted request, an invite (not while the Play
tab's banner shows it; in a lobby: "Answer in the hub"), a party move (`party.updated`'s reason; "The party ended"),
`lobby.left`'s reason in place of the "Lobby closed" dialog; each call's answer as a Result toast (an error as an Error
toast). A waiting request's or invite's toast goes unshown once that request or invite is gone (answered, expired); a
test step's own call is not toasted (the pages' calls are). None while racing (R3's pump); the pages' own toasts go
through the queue too (`PcHubToastNow`: at the front when the last toast showed under 1.5 s ago).

**The Friends tab** (6.1): the fourth tab (Play, Riders, Records, Friends, Profile; its label counts what waits, a dot
when the tab row is tight: at 4:3 the row's text shrinks to 80 % at most to clear the ping chip). A list (Invites,
Requests, Online (n), Offline (n), then the tools: Add friend, Recent riders, Sent, Blocked, Settings) and the focused
row's detail with its buttons (Join, Invite to party, Profile; Accept / Decline; Unblock). Square invites or declines,
Circle opens the action sheet (Profile, Invite to party, Invite to the lobby, Add friend, Remove friend, Block, Unblock,
Promote, Remove from the party, Close), Remove friend, Block, Remove from the party and Leave ask first. Add friend:
R3's name keyboard. The sheets: Recent riders (Add friend, or the relation's word), Sent (Cancel), Blocked (Unblock),
Friends settings (requests from Anyone / Friends of friends / Nobody, Appear offline, and a pointer to Profile > Account
for profile privacy). Offline friends show Offline only (no last-seen, as 3.1).

**The party** (6.2): the party card above Online now (Party N of 6, You lead; each member with the crown, "Reconnecting"
(away) or "Customizing" (busy); Invite and Leave; the leader's "< Friends can join >" / "< Invite only >"); alone, a
one-line tile ("Party: just you", Invite a friend) that opens the Friends tab. The hero shot shows the party's riders (2
or more), their tags kept off the columns. **The tiles by party size:** a member's Quick Match, Match options, Create
lobby and Join lobby are disabled with their words ("Your party leader starts the search."; R3b's read-only look was not
used: a disabled tile says why on focus); the Ranked tile: a party of 2 is a duo (the leader's "Race with your duo", the
sheet's Showoff row disabled, the duo's 4-rider note), 3 or more "Ranked Race takes duos". In the game a duo is the
party of 2 (R3's by-name call stays a test step).

**The banner** (6.3) replaces R3b's stand-in in its place (after the Quick Match row): two lines ("X invites you to
their party | lobby", then the lobby's course and the time left), Accept / Decline, "+N" for more waiting; the column's
worst case (Rejoin + the banner + the party card) ends at y 805, under the toasts' foot (948): R3's numbers hold.

**Elsewhere** (6.4): the lobby's roster rows open the action sheet (Profile, Remove from the lobby for the host, Invite
to party, Add friend, Block...); open slots are focusable with "Invite a friend" (the online friends not in it; an
invite holds a minute); the host's code chip gains the visibility button ("Friends can join" / "Code only"), saved in
`pc/hub.txt`'s lobby line with its version (a 3-field line from before reads Friends can join). The profile sheet of
another rider gains Add friend (or the relation), Invite to party and Block. Busy (4.8): Customize and Change rider send
`PUT /v1/me/busy` on and off.

**hubfake** `social[:empty|full|lead|member|six|invite]`: made-up friends in each presence state, requests, invites (the
default: a request at 3 s and a party invite at 6 s), a party led or joined, a party of six; the party's Quick Match and
the duo's ranked search as the hub answers them, refusals in the hub's words.

**Checks:** Linux software-back-end frame dumps (640 x 448, and 1280 x 720) of every screen and state above, looked at.
`tools/online/social_check.sh` (new; Linux loopback): the real hub (`--social` on; the dev sign-in: the alpha's Discord
path stays hub_check.sh's), three `hub_bots.py --social --lead-party 2 --you hcyou` riders (`--you` is new), two riders
of the script's own and the Linux client; its 17 milestones pass: requests both ways, two blocks, Partner1's party
joined from Friends, its Quick Match as one entry with the blocked Partner3 in the same race (Q-S2), about 1,000 Appear
offline flips of a friend while you race and your `race.results` received, the party intact after it, a leave, the
leader's invite back accepted (its waiting toast dropped once answered), a member's leave read as a toast, a friend's
lobby joined from Friends and the blocked rider's join of it refused (409). The gates: elf_check (the checksum and the
hybrid build byte-identical), the determinism audit (Linux and win32, -O0 and -O2: 0 findings), traps 0, ODR, fmt,
override and pun at their baselines, the Linux -O2 and win32 -O0 / -O2 builds link. No simulation change (classic and
net_selftest not run); hub_stub.py untouched (its self-test not run; hub_bots.py's new flag is off by default).

**Not in S3:** Windows dumps and a Windows `hub_check.sh --social` (the user's game was running: later, with
social_check.sh's scenario); the hub was not changed.
