<!-- Published copy of the working note online/SOCIAL_REVIEW.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Round SR: an independent review of SOCIAL.md v1 (friends, blocks, presence, parties) for 0.9.0

Reviewed: docs/online/SOCIAL.md v1 at workspace cd43732, which includes the user's answers of 2026-12-16 (Q-S1 duos
in ranked Race, Q-S2 blocks cover social features only, Q-S3 / Q-S4 friends join without an invite). The review
holds the design to those answers, not to the v1 defaults they replaced. Checked against: ssx3/tools/online/hub_stub.py
(accounts, names, sessions, the event stream, lobbies, Quick Match, Race Again, presence, the state file, export,
deletion, rate limits, the internal API's writes), pc/hub (hubhttp.cpp's ring and dispatch, hub.cpp's model and page
event queue, hubplay.cpp's Play tab, hublobby.cpp's lobby, hubpages.cpp), pc/ui (toasts, the prompt bar, the canvas),
HUB.md (2.2-2.4, 11, 14.4, 36.1), RANKED.md v2 (3.6, 4, 6.2, 6.4, 7, 8, 9, 10, 12), WEB.md (status page, export),
OPS.md (private notes) (two builds accepted during a move), tools/online/vps (release_race.sh, start-hub). No code was run and no
process was started.

**Totals: 1 blocker, 14 should-fix, 18 nits.** Ranked within each group by how much they matter.

## Blockers

### B1. The user's answers aren't in the body, and ranked duos (being built in R2 now) have no spec
**Sections:** 10 (answers) against 2.3, 4.3, 4.4, 4.6, 6.2, 7.2, 9, 10's Open list, 11; RANKED.md 3.6, 4.1, 9.

**Problem.** The answers were added at the top of section 10, but everything else still describes the replaced
defaults, and section 10 still lists Q-S1 and Q-S2 under "Open" with the old defaults. A builder following the body
would build the wrong thing:
- 2.3: "Quick Match: never matched together" and "Ranked (R2): never in one group". Q-S2 removes both rows.
- 4.4: first-fit adds a unit only if it "has no blocked pair with anyone already picked". Q-S2 drops the check.
- 4.3: "Ranked (R2): 1 only"; 4.6 and 6.2: "Ranked is solo: leave your party to search"; 7.2: "a ranked search by
  any party member 409 `party`". Q-S1 allows a party of 2 in ranked Race.
- 9's tests: S1 "never matched in Quick Match" and "the block in Quick Match's matching and R2's ranked groups"; S2
  "a blocked pair split" and "a member's ranked search 409 `party`"; S3's hub_check "a block keeps a bot ... out of
  your Quick Match (two matches with AI)". With Q-S2 these tests would assert the opposite of the decision.
- 11 lists "parties in ranked (Q-S1)" as not in 0.9.0.
- RANKED.md 3.6 still says "Solo queue only (parties come with step 8, Social)" and 9 "Parties in ranked". Its duo
  answer sits under the "Open" heading, though it is answered.

**The duo itself has no spec, and R2 is building its queue entry now** ("round R2 builds the group entry; S2's party
of 2 calls it"). Neither document says:
1. **What the duo's rank-closeness limit means.** Is it visible RP and divisions, or mu? Does it widen with search time, as
   RANKED 4.1's windows do? If it did, any duo would qualify after 60 s ("unlimited from 60 s"). Can an unplaced
   rider, with no rank, join a duo? Suggested: a fixed limit checked at the leader's call (for example the queue's
   starting window, 6 mu, between the two), never widening. Unplaced riders: decide (by mu, or both placed).
2. **The checks at the leader's call:** both at the gate's level, neither in a cooldown. The refusal names the
   partner but must not show the cooldown's reason or end, since cooldowns are "own only" (RANKED 6.2, 7.4).
3. **Where the 4-human minimum applies.** It has to cover the descriptor's minimum humans (RANKED 3.6), the early
   start ("3 or more in the queue and no other eligible rider online and idle", RANKED 4.1), the "fewer than 3 after
   3 min: Race unranked with them?" offer, the no-show rule, and the split of 7-11 humans (a duo is never split).
4. **Today's alpha.** There are only three riders, so a duo plus the third rider is 3 humans, and a duo can never
   start a ranked Race until a fourth tester queues. The tile has to say so ("A duo needs 4 riders in the queue")
   rather than search forever.
5. **The duo's lifecycle in the queue.** What happens when a member leaves the party, is removed, is promoted, times
   out, restarts (`boot`), goes busy or is banned mid-search? Suggested: the search is cancelled for both, never
   quietly turned into a solo search for the one left. After a call-off, the duo goes back to the front of the queue
   together.
6. **The interface between R2 and S2.** R2's group entry should be the one unit type in `S.queue` for both Quick
   Match and ranked (accounts, key, joined time, leader), so S2 doesn't have to rework R2's ranked queue. R2 tests it
   with a two-account entry made directly, without parties.
7. **The tiles per party size.** Solo: as today. Leader of 2: ranked Race on, Showoff locked ("Ranked Showoff is
   solo"). Members: "Your party leader starts the search". 3 or more: locked ("Ranked Race takes duos").
8. **Shipping late.** If social slips to 0.9.1 (7.7), ranked duos slip with it, because no 0.9.0 client can form a
   party.

**Scenario.** R2 lands a duo entry that widens its pair window over time. S2 later calls it for a party of 2. After a
minute, a Gold and a Bronze rider queue ranked together, and in the 3-rider alpha that search never starts.

**Fix.** Fold the answers into the body (rewrite or delete the rows above, and drop the two stale Open entries). Add
a "Ranked duos" subsection (4.6) with points 1-8. Mirror it in RANKED.md 3.6 / 4.1 / 9 now, while R2 is building.

## Should-fix

### S1. A party's membership changing mid-search, and every path that moves a member, are undefined
**Sections:** 4.1's invariant, 4.2, 4.4, 4.8; ssx3hub/presence.py `drop_stale`, `leave_everything`, `Lobby.remove`,
`presence_sweep`, `revoke_account`.

**Problem.** 4.4 makes the party one queue unit, but never says what the unit does when its members change during the
search: a member leaves or is removed, the leader promotes someone, the leader times out (4.8 only covers members), a
member restarts, a member accepts another party's invite ("you leave yours first"), or an admin kicks, bans or deletes
a member. Each of these reaches the hub through an existing function that knows nothing of parties:
- `drop_stale`: on `boot`, and on a call made "from the hub" while the account is listed elsewhere.
- `leave_everything`, through `revoke_account`: kick, revoke, ban and delete, from both the admin socket and the
  internal API.
- `Lobby.remove`: leave, kick, time-out, and `after_race`'s stale leave.
- `presence_sweep`: the lobby and queue time-outs.
- `queue_tick`'s group pick, `Race.vote` / `close_vote`, and `start_race`'s failure paths.

**Scenario.** A party of 3 sits in lobby L. The leader's client (an old screen, a test step, or a 0.8.x launcher
that still lets it) calls `POST /v1/queue`. Today the route runs
`drop_stale(acc, "Quick Match from the hub", keep_race=False)` (hub_stub.py:7342). The leader leaves L and starts a
solo search, while the two members stay in L. The invariant breaks and no rule in 4.5 covers it.
A second case: the leader's PC loses power mid-search. 30 s later `presence_sweep` drops "the leader's ticket". Is
that the party's ticket? Does the search go on under a new leader, or stop?

**Fix.**
- One rule for searching parties: any change to the membership or the leader cancels the party's search, and every
  member is told ("The search stopped: ExampleRider left the party"). It is simple and has no races.
- Name the choke points above in 7.1 / S2 and make each one party-aware.
- A leader's queue or lobby call made while the party is in a lobby either takes the party along or is refused. It
  must not run today's solo `drop_stale`.
- Define joining or accepting into a party while the joiner is in a lobby or a solo search. Suggested: refused with
  words ("Leave your lobby first"); the client can offer "Leave and join".

### S2. Joining a party that is in a lobby gets around the lobby's own rules
**Sections:** 4.2 ("Join from presence ... in the hub or an open lobby with room"), 4.5 (visibility, "Code only"),
3.1.

**Problem.** 4.2 lets a friend of the party's leader join the party, and so its lobby, without checking the lobby's
visibility or who hosts it. 4.5 says a "Code only" lobby can't be joined from the Friends list.

**Scenario.** A stranger S hosts a Code-only lobby. Leader A brought their party in with the code. A's friend F, whom
S doesn't know, presses Join on A's row ("In a lobby ... party 2, joinable") and lands in S's Code-only lobby.

**Fix.** One rule of precedence: "a party enters where its leader may enter; a rider joining a party that is in a
lobby must also be admitted by that lobby". That means the leader hosts it, or it is open to friends and its host is
the joiner's friend, and it passes the removed list and blocks. Otherwise the row reads "Their party is in a lobby:
ask for an invite."

### S3. A decline is not silent: the request vanishes from the sender's Sent list
**Sections:** 2.1 (the table's "declined" row), 2.3 ("drops any request either way"), 6.1 (Sent).

**Problem.** The design promises "nothing: it drops from the sender's 'Sent' list with no notice". But the drop is
itself the notice: the sender watches a pending request disappear without the "accepted" toast, and so learns it
was declined (or blocked). The 7-day cooldown's generic refusal then confirms it.

**Scenario.** Rider A sends a request to rider C. Two minutes later A's Sent list is empty and no toast came, so A
knows C said no. With three riders, nothing else could explain it.

**Fix.** On the sender's side a declined request, or one dropped by a block, stays in Sent as pending until its
30-day expiry. "Already sent." answers a repeat. The receiver no longer sees it. This replaces the visible part of
the 7-day cooldown. The sender's 10 pending still count it, and the sender can cancel it.

### S4. What a social-only block (Q-S2) must still guarantee isn't written down
**Sections:** 2.3, 3.1, 5.1, 5.2, 4.5.

**Problem.** Matchmaking may now pair blocked riders, but joins and invites remain, and three paths still give the
block away:
- **`joinable` and `why` per viewer.** B's friend C is in a lobby with rider A, who blocked B. C's row must not
  read "Join" to B only to fail with "You can't join that lobby." The only `why` words today are "Their lobby is
  full.", "Their event is under way." and "Invite only." The block case needs words that don't reveal it.
- **Invites by a third party.** C invites B into C's party or lobby, and A (who blocked B) is in it. 5.1's "invites
  go to friends only" doesn't cover this: C and B are friends.
- **A party's lobby join.** Leader L's party includes B. L joins a lobby where A is. Is the whole party refused?
  With what words? A refusal that appears only when B is along tells L about the block.

**Fix.**
- `joinable` is computed per viewer and includes blocks either way with anyone in the place. The reason reads like a
  code-only place ("Not open to join").
- An invite into a place where the invitee has a block either way with any member is not delivered: the inviter
  sees "Invited" until it expires. If the block appears after delivery, the accept answers the expired invite's 410
  words.
- One set of words, "You can't join that lobby.", covers a block, a removed rider (4.5) and a Code-only lobby
  reached from Friends, so none of them can be told apart.
- Say plainly that matchmaking (Quick Match, Race Again, ranked) does not look at blocks. Recent riders shows a
  rider you blocked as "Blocked" with Unblock.

### S5. Appear offline is defeated by the public counts at alpha size
**Sections:** 3.3 ("The hub's anonymous 'riders online' count still counts you"), 2.5; ssx3hub/api.py `status_json`;
WEB.md's `/status` ("N riders online", public).

**Problem.** With 3-10 riders the anonymous counts identify people:
- The game's "Online now" panel, and the website's public `/status` page (refreshed every 15 s), count every open
  stream.
- The Quick Match "searching" count counts every search.
- RANKED 4.1's early start counts "eligible riders online and idle", appear-offline ones included, so the
  searchers' 15 s countdown never appears.

**Scenario.** Three riders. Rider A appears offline. B and C are in the hub and see "3 riders - 0 events". A is
plainly on.

There is also a direct leak. 5.1 greys invites to offline friends, but nothing says the hub refuses an invite or a
`POST /v1/friends/{name}/join` to an appear-offline friend with the same answer it gives for offline. If the
answers differ, a script can tell.

**Fix.**
- Leave appear-offline riders out of `online.riders` and the early start's count (they can still search and race).
  If that is unwanted, say in the setting's help and on the privacy page that in a small alpha the counts can give
  you away.
- The hub answers every social call about an appear-offline friend exactly as for an offline one, with an identical
  body (a self-test case).

### S6. A rename frees the old name at once, so a stale name can hit another rider
**Sections:** 7.2 ("riders are named by their current rider name"); ssx3hub/accounts.py `name_take` (the old name is free
at once), `name_owner`.

**Problem.** Every social call names its target, but a client's names can be minutes old. Social pushes are held
during a race, and race.results and the Last match card carry the names at race time. There is no hold on released
names.

**Scenario.** Rider A renames "Foo" to "Bar" while B races. Rider C takes "Foo" at once. After the race, B opens the
Last match card, picks "Foo" and chooses Block, a profile, or Add friend. The call resolves to C. B blocks C. R3's
profile sheet shows the same problem.

**Fix.** Either hold a released name for a while (7-30 days; this also keeps RANKED 6.2's "a renamed rider's old
name 404" true for profiles and website URLs), or let destructive calls (block, remove, request, invite) carry a
per-viewer handle from the snapshot or results, which the hub checks against the current owner.

### S7. Race Again with a party pulls in members who left or are away
**Sections:** 4.7, 4.8; ssx3hub/races.py `Race.vote` ("again = yes voters in the race"), `close_vote`.

**Problem.** "When it carries, the party goes into the new match whole." That includes 4.7's member who left
mid-race and is in the hub (or browsing, or customizing), and a member whose game closed, who isn't timed out during
a race. The member's own vote isn't defined either (refused, or ignored?). 4.8's `boot` rule ("leaves at the race's
end") also has to run before the vote's move.

**Scenario.** In a party of 3 in Quick Match, member M quits mid-race and opens Customize. The leader votes yes, the
vote carries, and M is pulled out of the Riders tab by Match found (or, with the game closed, rides AUTO from tick 0
as a Quick Match no-show).

**Fix.** The leader's yes takes only the members who are present (stream open), not busy, and didn't leave the race.
The others leave the party at the vote with a toast. A member's own `POST .../vote` answers 409 "Your party leader
decides". Say in which order the race's end and the vote run.

### S8. Harassment paths not closed: a removed member rejoins, and repeat invites and requests
**Sections:** 4.2 (Remove), 4.5 (removed riders stay out of lobbies only), 2.4, 5.1.

**Problem.** Parties are open to the leader's friends (Q-S4), so a member the leader removed can press Join again at
once: the removed list exists only for lobbies. An invite has no cooldown after a decline, so a friend can re-invite
every 60 s, each with a toast. A request can be sent, cancelled and sent again up to 20 times a day, each with a
toast.

**Fix.**
- A party keeps the riders its leader removed, for its life, as lobbies do (Join refused; an invite still works).
- After a decline, the same inviter can't invite the same friend again for 10 minutes. The inviter sees "Invited",
  and the receiver gets no toast.
- Re-sending a request to the same rider within 24 h of a cancel raises no toast.

### S9. The controller plan collides with existing screen-wide buttons
**Sections:** 6.3, 6.4, 6.5; RANKED.md 6.4; hublobby.cpp (Alt = Ready, or "Ride again" after a Quick Match, anywhere
on the screen); hubplay.cpp:661 (Square anywhere on the Play tab: Quick Match or its cancel).

**Problem.** SOCIAL 6.4 relies on R3's "Square ('Profile') on a rider in the lobby's roster" to reach the profile
sheet's Add friend, Invite and Block. But on the lobby screen Square is Ready (or Ride again) wherever the focus is.
On the Play tab, the invite tile's Decline on Alt (6.5: Alt = "the second ... Decline") would sit on top of "Square
anywhere: Quick Match".

**Scenario.** A player focuses the invite tile and presses Square to decline. Either the tile takes it and the
documented Quick Match shortcut silently stops working there, or both fire and a search starts. In a lobby, Square
on a rider toggles Ready instead of opening the profile.

**Fix.**
- In the lobby, Confirm on a rider row opens a small action sheet: Profile, plus Remove for the host (Confirm on a
  member is today the host's Remove dialog only, hublobby.cpp:915).
- The invite tile uses Confirm (Accept / Decline as two focusable buttons) and keeps off Alt.
- Settle this with R3, which builds the profile sheet first.

### S10. The Play column runs out of room
**Sections:** 6.2, 6.3; RANKED.md 4.1 ("a Ranked tile beside Quick Match"); hubplay.cpp `tile()` and `play()`.

**Problem.** The Play column starts at y 186. Today's tiles measure 172.8 (Quick Match), 127.2 (Rejoin, Create, Join)
and 52 (Match options), with 14 between, so the column ends at about 707, or 848 with Rejoin. Adding 6.3's invite
tile (at least 127.2 with its countdown and two buttons) puts the bottom of Join lobby at about 990 when Rejoin
shows, past the prompt bar's top at 972 (pc/ui: 1080 - 108) and the toasts' foot at 948. Stacking R3's Ranked tile
as well adds another 141-187 even without Rejoin.

**Fix.** Decide the layout with R3:
- Ranked beside Quick Match as one row of two tiles, or Create and Join as one row.
- The invite as a slim banner (about 70) or a sheet, rather than a full tile.
- Frame dumps (6.7) with Rejoin, an invite and the Ranked tile all showing.

### S11. Missing UI pieces and costs: the visibility row, Q-S3's default, party moves arriving as "Lobby closed"
**Sections:** 4.5, 6.1-6.4, 9's S3 size; hublobby.cpp, hubpages.cpp:65, hub.cpp:822, hubplay.cpp:309.

**Problem.**
- **No visibility row in the game's lobby.** Q-S3 says "the lobby's existing visibility row switches it to Code
  only". The only visibility row is on round H1's old lobby page (hubpages.cpp: "Invite only" / "Friends"). The pc/ui
  lobby (hublobby.cpp) has none, so S3 has to add one, and it isn't in S3's list.
- **Q-S3's default won't reach today's testers.** Every client already saved `lobby 0 0 0` (visibility 0) in
  pc/hub.txt, so "new lobbies default to Friends can join" never takes effect unless the saved value is migrated.
- **Party moves become popups.** They "ride today's events", and a member taken out of a lobby with the leader gets
  `lobby.closed`. Both the Play tab and the lobby screen show that as a dialog titled "Lobby closed" (hubplay.cpp:311,
  hublobby.cpp:480), not 4.5's toast "Your party left the lobby with ExampleRider". `Lobby.remove` without a reason
  sends the removed member nothing at all.
- **Small pieces not counted.** The open slot's "Invite a friend" needs open slots to become focusable items (today
  they are only drawn). "Never over an error toast" needs pc/ui to report whether a toast is showing and its tone
  (PcUiToast only replaces).

**Fix.**
- List these in S3.
- Add a gone kind for party moves (for example `lobby.left {reason}`, shown as a toast; old clients can't be in
  parties).
- Treat a saved visibility 0 from before 0.9.0 as unset, or bump the line's version.
- Expect S3 nearer 2,200-2,500 lines than 1,800.

### S12. A rollback erases social data, and blocks vanish
**Sections:** 7.1 ("A version 2 file loads with no social data; a version 3 file round-trips"); ssx3hub/accounts.py
`save_state` / `load_state`; OPS.md (private notes)'s rollback; RANKED.md 12.3 (which covers results.db only).

**Problem.** A pre-0.9.0 hub loads a version 3 file, ignores the `social` key, and at its first save writes version
2 without it. Every friendship, request, block and social pref is gone, and after rolling forward again they don't
come back. A vanished block is a safety problem, not just lost data. The same applies to R1's profile prefs ("Hide
my stats") on a hub from before R1.

**Fix.** Either keep social in its own file (for example `social.json` beside the state, which an old hub never
touches), or add an OPS rollback step: copy hub_state.json before the rollback and restore it on the way forward,
with what is lost in between noted. Mention it beside RANKED 12.3's rollback note.

### S13. The tests miss the bugs above
**Sections:** 9 (S1-S3 tests), 7.4 (`hub_fuzz.py`).

**Problem.** The suites test each rule one at a time. Most of the risks found here come from sequences: a member
leaving mid-search, the leader timing out, a leader's queue call from a lobby, Race Again with an absent member, a
ban during a party's search, a block appearing after an invite was delivered.

**Fix.**
- Add a randomized sequence test, using the hub's functions directly with a fake clock: random party, lobby, queue,
  invite, block, time-out, `boot`, ban and delete operations. After each step a checker asserts the invariant: every
  party member is where the leader is, except the written exceptions; no account in two parties or two units; no
  blocked pair in a party; no unit with a non-member.
- Add the cases from S2-S8 and B1 as named tests: a duo's lifecycle and the 4-human minimum, appear-offline answers
  identical to offline, a stale name after a rename, Race Again taking only present members, a removed member's
  Join refused.
- Turn the Q-S2 assertions around (B1).

### S14. Toasts: R3 and S3 would each build their own queue
**Sections:** 5.3 ("the game queues social toasts (at most 3 ...)"); RANKED.md 6.3 ("Level 15", "Promoted", "one at
a time, most important first").

**Problem.** Both arrive in the same second after a race: R3's result toasts when the card opens, and S3's sign-in
style summary from the snapshot that follows race.results. PcUiToast replaces the toast showing.

**Fix.** R3 builds one toast queue in pc/hub with priorities (error, then results and rank, then social), and S3 uses
it. Say this in both plans.

## Nits

1. **7.2: `invites[].expires_in_ms` changes every second**, so the per-viewer hash (3.2) changes every second and a
   viewer holding an invite gets a push every second. Send `expires_at` (ISO), or leave the countdown out of the
   hash.
2. **6.6: "One small marker in the ring (never two pending)".** The ring drops its oldest item when full (hubhttp.cpp
   `push`). If the marker itself is dropped while the "pending" flag stays set, social updates stop until a restart.
   Clear the flag on the drop path, or check whether the ring still holds a marker.
3. **3.2 / 7.3: the first snapshot.** The client refetches only after a drop (hubhttp.cpp `EventsMain`: `if (drops)`),
   and an account's own snapshot doesn't change when its stream opens. Fetch friends and party on every stream open,
   or reset the per-viewer hash for each new stream.
4. **4.8 / 5.1: clocks.** Name the clocks, after HUB.md 36.1 (round PT): monotonic for in-memory expiries (invites
   60 / 120 s, busy 10 min, party time-outs), wall clock for persisted times (30-day expiry, cooldowns).
5. **7.6 export.** Include the decliner's cooldowns ("you declined X, until ..."), but never the sender's (that would
   reveal the decline; S3 changes this anyway).
6. **2.1: Recent riders reads `race_riders`, which keeps deleted riders' account ids** (RANKED 7.3). Skip ids not in
   `S.accounts`, and banned ones. Put a deleted and a banned rider in the fixture results.db.
7. **S1: "its records read outside `LOCK`".** `route()` runs entirely under `LOCK` (Handler.handle_call2). Recent
   riders needs a pre-route dispatch like `profile_call`: the SQLite read outside, then `LOCK` to map ids to names.
8. **4.2 / 5.1: a party of one made by an invite.** It exists while its invite is pending. Say that it ends when the
   invite is declined or expires, and that it isn't shown in presence.
9. **4.1: "The party ended: the service restarted".** After a restart the hub remembers no parties, so it can't send
   this. Either the client infers it (a party it had, then `GET /v1/party` null after a reconnect), or status gains an
   instance id.
10. **7.2: undefined fields.** List the party's `state` values; say that members' Match options are read-only (the
    leader's choice sets the key) and that promote is refused while searching (or covered by S1's rule).
11. **9: "no account id in any social reply (a walk of every key)".** Make the check concrete: fixture accounts with
    distinctive ids, and a scan of every value, not just the key names.
12. **7.7: a 0.9.0 client on an older hub (a rollback).** Gate `GET /v1/friends` / `/v1/party` on
    `status.features`, and hide the profile sheet's social buttons and the lobby's "Invite a friend" too. Old clients
    on a new hub are fine: hubhttp.cpp's `apply()` reads only known root keys, so `friends.updated` and
    `party.updated` are ignored.
13. **3.2: the hold while racing also covers a member who quit the race** (`acc.race` is still set). They are in
    the hub but read "Racing", and their Friends tab is stale until the race ends. Say so, or define "racing" for
    the hold.
14. **7.1: writes.** `save_state` has no fsync before `os.replace`, and a failed save raises, so the handler answers
    500 while the change, say a block, stands in memory and is lost at the next restart. This was already so;
    social makes it matter more. Log it and answer 200, or fsync and retry.
15. **6.1 / RANKED 6.4: privacy settings live in two places.** "Hide my stats" is in Profile > Account, "Friend
    requests from" and "Appear offline" in Friends > Settings. Cross-link them, or group them.
16. **6.1: at 4:3 a fifth tab with a count ("Friends 2")** may reach the ping chip (the name chip already hides at
    4:3). 6.7's 4:3 dumps should include the count.
17. **3.1 / Q-S6: "never who is with you" holds only in a crowd.** "In a lobby ... 3 of 6" or "in a party of 3",
    out of three riders, says exactly who. Word the privacy page accordingly.
18. **Small gaps.**
    - 2.1: the words when a blocker sends a request to the rider they blocked ("Unblock ExampleRider first").
    - 7.6: deleting an account and coming back with a new invite escapes the blocks of it (invites gate it in the
      alpha; note it for the public release).
    - 7.2: an existing rider already named "Recent" or "Requests" when they join RESERVED (none today; say what
      happens).

## What is sound

- **Server-sent events, not a WebSocket, and the latest-wins slots.** The client facts are right. The ring is 64
  items, the oldest dropped, and nothing pumps it during a race (hubhttp.cpp `push`, HUB.md 14.4). The union cost
  argument holds. `dispatch`/`apply` ignore unknown event kinds and keys, so old 0.8.x clients (still accepted
  during a build move, OPS.md (private notes)) ignore the new events. The pages read the latest model after a full pump, so a slot
  that is newer than the ring's other items doesn't reorder what the pages see.
- **Holding social pushes for racers, plus the slot on the client.** Either alone protects `race.results` at alpha
  size; together they hold at any size.
- **Relations in the state file, in memory under the one `LOCK`, never depending on the records.** It is consistent
  with how accounts, names and R1's prefs already live. The single global `LOCK` makes every hub-side social
  operation atomic. The remaining races are client staleness, which the design answers with refusals in words
  (except the gaps in S1 and S6).
- **Names, not ids, in replies; one generic refusal for the receiver's choices; invites to friends only; no last
  seen; no public lists; block log lines without the target.** All right for the threat model, and the plan is
  honest about the ids that lobby and queue rows still carry (section 11).
- **Limits and rate limits.** They build on the existing per-address and per-account buckets (`rate_check` keyed
  `("acc", id)` in `handle_call2`), and the social limits bound a script.
- **The removed-rider list for lobbies, the busy flag for the retail screens, and the profile sheet as the one place
  for social actions.** Each is a good, small idea.
- **Export, deletion and bans.** They go through the shared `account_delete` / `account_ban` / `revoke_account`,
  which both the admin socket and the internal API call, so one change reaches every path.
- **Two hubs never share a state file.** The release test hub runs on its own `--state` (vps/release_race.sh), so
  the single-writer assumption holds.
- **The `--social` switch and `status.features`.** These let 0.9.0 ship ranked without social. With B1's note,
  ranked duos go with it.
- **The order of the steps** (R2, then R3 beside S1, S2, S3, R4 with S4, R5): one writer per file. The sizes are
  roughly right for the hub; S3's is low (S11).
