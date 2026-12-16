<!-- Published copy of the working note online/RANKED_REVIEW.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Round RR: an independent review of RANKED.md v1 and ranked_sim.py (2026-12-15)

Scope: docs/online/RANKED.md v1 (sections 3, 4, 5 and 7 read hard; 6 checked against the data) and
tools/online/ranked_sim.py from ~/ssx-scratch-backup/r0/final/fork/0001-*.patch, applied in a scratch repo. Read for
context: LEADERBOARDS.md 2, 9.1, 10; HUB.md 2.2; MODES_ONLINE.md 9; DESIGN.md 4.6.1; WEB.md (profile_prefs).
This is a review only: RANKED.md and the simulation are unchanged.

**What I ran** (all in ~/ssx-scratch-backup/rr/work/; my scripts are in `scen/`, their output in `scen/*.out`):
- `ranked_sim.py self-test`: every check passes. `all --reps 40`: output byte-identical to R0's sim_tables.md. It
  takes 72 s here, not the "about 20 s" in 11 and in the docstring.
- `scen/verify_bt.py`: an independent Bradley-Terry full-pair update, written from the paper's Algorithm 1, run
  against `rate()` on 20,000 random lobbies (2-6 riders, with ties). The largest difference is 7.1e-15.
- The paper itself (JMLR 12, 2011, the public PDF; its text pulled out in `paper/`): I checked the algorithm
  numbering, gamma_q, kappa, ties, and the paper's own model comparison.
- `scen/pl_vs_bt.py`, `scen/exploits.py`, `scen/dominant.py`, `scen/guard.py`, `scen/xp_rate.py`, plus
  `tracking --reps 40 --seed 2|3` (`track_seed*.txt`). Their numbers are quoted below.

**Verdict.** The maths is right, and Bradley-Terry full pair is a defensible pick. Most of the spec is buildable as
written. Problems:
- **1 blocker**, on privacy: R1's public profile would show what the website hides today.
- **12 should-fixes.** The most important:
  - the reason given for Bradley-Terry over Plackett-Luce is mostly a measurement artefact;
  - in a 3-rider closed ladder, collusion or one dominant rider reaches Champion within an evening;
  - the no-show / dodge rules contradict each other and HUB.md;
  - the XP table pays short trick heats about 1.75x what races pay;
  - two of the spec's numbers don't match its own simulation.
- **Nits.**

---

## Blocker

### B1. Shipping R1 alone shows the races of riders who hid them on the website (6.2, 6.5, 8)
- **Problem.** Today a rider's recent races are only readable through the website. The website hides them when the
  rider ticked "keep my races private" (web.db `profile_prefs`; WEB.md, Q-WEB9). The hub's `/v1` has no race history:
  race reads are internal only (LEADERBOARDS.md 9). R1 adds a public `GET /v1/riders/{name}/profile` with `recent`,
  `courses` and minutes, gated by a `hidden` flag that lives in the hub. That flag is only copied from web.db in R4
  (6.5). Section 8 says R1 "could ship alone as a 0.8.x".
- **Scenario.** A tester ticked "keep my races private" in 0.6.x. R1 ships. Anyone with the rider's name can call
  `/v1/riders/{name}/profile` and get their last 10 matches, per-course minutes and totals. That is a promise already
  made on the website, broken by an API nobody has to sign in to.
- **Fix.** Make honouring the existing choice part of R1. Either R1 copies web.db's `profile_prefs` (the one-off
  `PUT /i/v1/accounts/{id}/profile-prefs` moves from R4 to R1), or the hub treats every account as hidden until that
  copy has run. Add a self-test: a private rider from a fixture web.db is hidden from the first start.

---

## Should-fix

### S1. The accuracy argument for Bradley-Terry over Plackett-Luce is an artefact of the shared mapping (3.2, 11.2, Q-R9)
- **Problem.** "Division error" is measured on one mapping (40 RP per point of mu) for both models. Plackett-Luce's
  converged scale k is wider (2.94 against 1.91 for 3-6-human lobbies). So the same rider spread covers more
  divisions under Plackett-Luce, and its errors in divisions come out larger at equal accuracy. The rank
  correlations in 11.2 already show this: Plackett-Luce orders riders as well or better.
- **Sim.** `scen/pl_vs_bt.py`, 40 reps: Plackett-Luce with its mapping narrowed so its k equals Bradley-Terry's.
  Error and "within 1" are at 80 matches.

  | Riders | Humans | BT, v1 mapping | PL, v1 mapping | PL, same k |
  |---|---|---|---|---|
  | 3 | 3 | 0.63 (92 %) | 0.69 (86 %) | 0.68 (88 %) |
  | 6 | 3-6 | 0.72 (91 %) | 0.79 (84 %) | 0.62 (90 %) |
  | 12 | 3-6 | 0.66 (92 %) | 0.83 (82 %) | 0.60 (93 %) |
  | 30 | 3-6 | 1.07 (71 %) | 0.87 (79 %) | 0.72 (89 %) |

  Rank correlations: Bradley-Terry 0.88 / 0.91 / 0.94 / 0.97; Plackett-Luce 0.90 / 0.93 / 0.95 / 0.97.
- **What still holds.** Plackett-Luce's scale really does grow with the lobby. Algorithm 4's c sums over every team,
  so k rises roughly as sqrt(n): 2.46 at 3 humans, 3.41 at 6. With mixed lobby sizes and a shared 1v1 ladder, that
  is a real reason to prefer Bradley-Terry. The paper's own experiments support Bradley-Terry full pair too (Halo 2
  free-for-all, hard pairs: BT-full 35.44 %, PL 36.31 %, TrueSkill 35.58 %; "BT-full and PL may be the first
  choice").
- **Fix.**
  - Rewrite 3.2 and Q-R9 to rest on scale stability and the paper's results, and drop "tracks as well or better".
  - Correct the 30-rider weakness: 1.07 against 0.72 at equal scale, not "1.0 against 0.8".
  - If a large ladder ever learns too slowly, the paper names a lever before switching models: a smaller gamma_q,
    for example 1/k, slows sigma's shrink (section 6, Table 3).

### S2. In a small closed ladder, collusion or a dominant rider reaches Champion in about 16-26 matches, with no ceiling (3.1, 3.3, 6.5)
- **Problem.**
  - With deterministic results (the same rider always first), Bradley-Terry's mean has no ceiling: each win still
    adds sigma^2 / c x (1 - p), and tau keeps sigma from settling.
  - With only three riders, two of them can lift the third to "Champion #1" on the public website ladder within an
    evening.
  - The same thing happens without any collusion when one rider is much better. That is plausible in the alpha,
    where a developer who has played for years races new testers. 11.6 only modelled gaps of one skill spread.
- **Sim** (`scen/exploits.py` B, `scen/dominant.py`):
  - **Collusion, Race:** B and C let A win every Race. A reaches Diamond III at match 6 and Champion at match 16.
    After 300 matches A has mu 57.6 and 2,539 RP.
  - **Collusion, Showoff:** A always wins. Champion at match 26.
  - **No collusion, A two skill spreads above the others:** A wins 86 % of Races and reaches Champion in 40 % of runs
    (about match 21).
  - **No collusion, three spreads above:** A wins 94 % and reaches Champion in 84 % of runs.
- **Fix** (pick any):
  - Champion, and the numbered places, need a minimum of distinct rated opponents in the season (for example 8) and
    a minimum ladder size. Below that, show Diamond at most, or label the ladder "Alpha: relative to N riders".
  - An admin check that flags repeated identical finishing orders within the same group.
  - Say in 3.1 that tiers in a 3-12-rider ladder only order those riders.

### S3. The no-show and dodge rules contradict each other and the hub's Match Found flow (3.2, 3.6, 4.1; HUB.md 2.2)
- **The contradictions:**
  - 3.6 says a rider who doesn't connect in time "counts as leaving". Leaving (3.6, first bullet) means rated last
    plus a cooldown. When the match is then called off, 3.2 says a called-off race is "not rated, no cooldown". Does
    the no-show get a cooldown or not?
  - HUB.md 2.2: a no-show is ridden by the input bot as AUTO, and "the allocation fixes the race descriptor's human
    count". Calling off a Showoff at loading time is a new mechanism. Neither document says who detects the no-show
    or how the race server is torn down.
  - 3.6 also lets a 3-human ranked Race run with 2 humans present and the no-show rated last. 4.1 says a ranked Race
    needs 3 humans, and option (c) in section 2 is exactly "Race from 2 humans", which is not chosen.
- **Scenario.** `scen/exploits.py` E: in a 3-human Race where one rider never connects, the two who race get +20 and
  +0 and the no-show gets -20. In a 3-rider alpha, a willing third rider gifts 20 RP each time.
- **Dodging.** The Ranked tile shows the "riders found" (6.4), and Quick Match's Searching screen lists them by name.
  A rider can cancel for free during the 60 s wait when they see who is in the group.
- **Fix.** Decide one rule:
  - For Race, call off if fewer than 3 remain.
  - The no-show always gets the leave cooldown. Recommended for Showoff: also a rated loss, or a fixed RP penalty
    with no change to mu.
  - The others go back to the front of the queue.
  - Show counts, not names, in a ranked search.
  - Add the mechanism (the race server's "slot S never connected" line, the hub tearing the race down) to HUB.md /
    R2's scope.

### S4. Short trick heats pay about 1.75x race XP an hour, and new bests can be farmed (5.1, 5.3)
- **Problem.** The per-heat lines (finish 50, beat 15, win 25) are paid per heat whatever the heat's length. Big
  Air's clock is 60 s (MODES_ONLINE.md 9.2), and private lobbies allow 3 heats.
- **Sim** (`scen/xp_rate.py`; overheads assumed: 60 s per match, 20 s between heats):

  | Match | XP an hour |
  |---|---|
  | Race, 5 min, 2 humans | 2,145 |
  | Big Air, 2 heats, 2 humans (Quick Match / Showoff) | 3,762 |
  | Big Air, 3 heats, 2 humans (private lobby) | 4,031 |
  | Solo Race with AI | 875 |
  | Solo Big Air Jam, 3 heats | 1,446 |

  Level 10 is about 2 h of Big Air with a friend, not 3.5 h. Everyone grinding Big Air bends the level curve and the
  "hours played" meaning of a level.
- **Other farms:**
  - **New bests:** `new_best` (+50, not halved when solo) rewards sandbagging. Ride the first run slowly or for a low
    score, then improve a little each run: +50 every run.
  - **Free Ride:** the cap is "30 min a session", but "session" is never defined. Restarting Free Ride every
    30 minutes doubles it.
- **Fix.**
  - Pay "finish" per match, or scale it with the heat's length (for example 10 XP per minute ridden, at least 25).
    Do the same for beat and win, or cap per-heat lines per match.
  - `new_best` at most once per board per UTC day, or only when the rider's board rank improves.
  - Free Ride's cap per day, not per session.
  - Add an XP-an-hour-by-event table to 5.1 so the balance is visible.

### S5. "Hide my stats" still shows activity (6.2, 7.4)
- **Problem.** Hidden nulls only `ride_minutes`, `free_ride_minutes`, `courses` and `recent`. These stay public:
  - `totals.last_race_at`, `first_race_at`, `races`, `heats`, `finished`, `wins`, `podiums`;
  - `totals.favourite` (a per-course stat, which 7.4 says is hidden);
  - `level.xp` and `into_level`;
  - each ladder's `matches` (also in `/v1/ranked`).
- **Scenario.** Poll `/v1/riders/{name}/profile` every few minutes (ETags make it cheap). `last_race_at`, `races`
  and the exact `xp` reveal when a hidden rider plays and for how long, which is what "time played" hiding was
  meant to stop.
- **Fix.**
  - When hidden: null `first_race_at`, `last_race_at`, `favourite` and the counts beyond the ranks' own.
  - Show `level` only, never `xp` / `into_level`, to anyone but the rider (whether hidden or not).
  - Say in 7.4 that the level is a rough public proxy for hours played.

### S6. Two of the spec's numbers don't match its own simulation (3.3, 11.3)
- 3.3's worked example "even, your RP 150 above where your rating points" reads **+5 / -15 / -35**. The simulation
  (R0's sim_tables.md, and my run) gives **+3 / -22 / -42**: the pull is -22.5, and the first place is lifted to the
  +3 floor. The real row also shows a first place earning only the floor.
- 11.3's learners sentence says "0.94 / 0.88 / 0.79 (79 / 81 / 84 % within one)". The simulation prints 0.88 / 0.82 /
  0.79 (82 / 84 / 83 %). 11.3's 30-rider 1v1 row also differs from sim_tables.md (1.80 / 1.18 / 0.94 / 0.86 / 68 % /
  82 % against 1.72 / 1.14 / 0.98 / 0.87 / 70 % / 81 %).
- **Fix.** Regenerate 3.3 and 11 from `all --reps 40`. Consider a `--markdown` mode that writes the doc's tables, so
  they can't drift.

### S7. Many choices rest on differences smaller than the simulation's seed noise (3.2, 3.3, 11.3-11.5)
- **Sim.** `tracking --reps 40` with seeds 1 / 2 / 3, error at 80 matches:

  | Ladder | seed 1 | seed 2 | seed 3 |
  |---|---|---|---|
  | 6 riders | 0.55 | 0.62 | 0.60 |
  | 12 riders | 0.58 | 0.67 | 0.63 |
  | 2-rider 1v1 | 0.85 | 0.97 | 0.65 |
  | learners, tau 0.2 | 0.82 | 0.81 | 0.77 |

  The tau choice (0.66 / 0.69), lam and alpha (0.64-0.70) and the placement factor rest on gaps of 0.02-0.1.
- **Fix.**
  - Report a standard error, or the spread over 3 seeds, in each table.
  - State the choices that are within noise as judgment calls (11.5 does this once; extend it).
  - Correct the run time (72 s here).

### S8. lam 0.5 lifts favourites' points half a division above their rating, and lam 0.75 measures better (3.3)
- **Problem.** E[s] equals e exactly under the pairwise model (I checked the algebra), so the W term drifts by
  W x 0.5 x e per match. The pull settles that drift at +W x 0.5 x e / 0.15 RP: about +30 to +60 for a favourite,
  and the same below for an underdog.
- **Sim.** `scen/exploits.py` A, three riders in Showoff, the strongest one's RP minus target:
  - +45 with random pairs;
  - +62 if it only plays the weakest (its absolute RP doesn't rise: the ladder is closed, so this isn't an exploit);
  - +33 against the middle rider.
- **Sim.** `scen/guard.py` (12 riders, 3-6 humans, 3 seeds x 40 reps):

  | Variant | Error at 20 | Error at 80 | Top quarter, RP - target |
  |---|---|---|---|
  | v1 | 1.24 | 0.65 | +33 |
  | lam 0.75 | 1.18 | 0.61 | +20 |

  lam 0.75 is better on error and on offset. Its only cost is 8 % rather than 6 % of sole wins under +8.
- **Fix.** lam 0.75. Or keep 0.5 and say in 3.3 that RP overstates gaps by about half a division at the top and the
  bottom.

### S9. A deliberate drop lets the input bot ride the hard part of a ranked Race (3.2, 5.2)
- **Problem.** "A rider who dropped and came back before the finish rides their own result". The server's input bot
  rides the racing line and tucks on straights (DESIGN.md 4.6.1). A weak rider can pull the cable on a backcountry
  section where they get lost, then rejoin before the line, and keep the bot's progress. XP already leaves bot
  minutes out (5.2). The rating doesn't.
- **Fix.** R1 already logs `bot_ms`. In ranked, a finish with bot time over a threshold counts as leaving (for
  example over 15 % of the race or 30 s). Or rate the rider no better than their place among the humans when the bot
  took over.

### S10. Replays and voids: what is the source of truth? (3.5, 7.1, 7.3, 7.4, 7.5)
- **Voids.** 7.3 replays matches "not voided", but a void lives only on `rating_events.voided_at`, and a replay
  "rewrites the season's rating_events". A rewrite that recreates rows loses the void.
  - Add a match-level void (`races.ranked_voided_at`, or a `voids` table) as the replay's input.
  - Rewrite only the numeric columns of `rating_events`.
- **Deleted accounts.** 7.4 says deletion removes the rider's ratings and "nobody else's rating changes".
  `race_riders` keeps the deleted account's id (LEADERBOARDS.md 10.4), so a replay can rebuild that rider in memory.
  - Say that a replay must do so for the opponents' sake, and must never write the deleted rider's rows back.
  - If ids are ever nulled on deletion, the next void would quietly change everyone else's rating.
- **`carry`.** "A season is an epoch" (3.5) contradicts `--ranked-season carry`, which keeps a season across epochs.
  The profile's `?epoch=` "picks the season", while `ratings` and `rating_events` key on `season`.
  - Define seasons as their own ids (an epoch points to its season) and rename the parameter `?season=`.
  - Say what `carried_from` means for the replay chain.
- **Failed writes.** A failed rating write leaves a ranked race with no `rating_events`. The next replay rates it,
  and live numbers change.
  - Mark such races, so a replay can include or skip them on purpose.
- **Ordering.** The live order is the order matches end, which is fine: races that overlap share no rated rider.
  - Still add a tiebreak (`ended_at`, then `run_key`) for determinism.
  - Run replays on the box: libm can differ in the last bit between machines.

### S11. Moderation leaves levels, unlocks and titles undefined (5.5, 7.2, 7.5)
- **Voids.** A void removes XP, so a level can drop. Do earned unlocks and titles stay? A season replay after a void
  can lower peaks, which changes "<tier> Racer", "Champion", Champion numbering and "Promoted" toasts already shown.
  When is a rank title awarded: at the peak, or at the season's end?
- **Removing a board run** "changes no XP". The run's `discovery` / `new_best` XP and a "Record Holder" title from it
  stay, even when the removal was for cheating.
- **Fix.**
  - State the rule. Suggested: levels follow XP (they can drop after a void); titles and frames are re-derived after
    a void or replay; rank titles are given at the season's end.
  - Give `records remove` an optional `--with-xp` for cheating.

### S12. The backfill's inputs differ from the live rules (5.2, 5.4, 7.1, 7.2)
- **Test races.** 5.2 gives nothing for a test race, but 7.2's backfill takes "every race ... finished or ended".
  Exclude the `--test-force-event` races (recorded with no board: `board_why`).
- **Coverage.** Discovery and new bests come from `runs`, but Showoff only has runs since round LE and Track Packs
  since round TO. Riders who played those events earlier get uneven discovery XP.
  - Say whether discovery is once per board for ever or per epoch. Per epoch, every new epoch re-pays every board.
- **Minutes.** The backfill subtracts 30 s of loading, but `course_stats` falls back to the full race length and
  counts riders on AUTO at the end. Both sum "minutes", and they disagree.
  - Treat `race_heats.auto = -1` (no crossing seen) as AUTO, as the boards do.
- **The idle rule** ("no pad change for 20 s") wrongly catches keyboard riders. A held digital key is no change, and
  holding Up + tuck for 20 s on a long straight (Peak courses, the backcountry) is normal riding.
  - Use "no input change and almost no movement", or a 45-60 s window.

---

## Nits

1. **Top 3 among humans** (6.1, 6.2, 7.1) is every match in a 3-human Race and in every 1v1 (the example JSON shows
   Showoff top 3 3 of 3). Use "top half", or leave it off for these lobbies. The profile also has three "wins":
   among all six riders, ranked among humans, and XP's.
2. **Sign flips** (3.3): in 4-6-human lobbies, 4.9 % of placed results gain for a below-the-middle place (8.4 % in
   the 10 matches after placement, up to +60), and 3.7 % lose for an above-the-middle place (`scen/exploits.py` C).
   It never happens with 3 humans or in 1v1, thanks to the clamps. If it bothers players, a sign guard costs about
   0.02 of error (`scen/guard.py`). Or show the pull as a separate "catch-up" part of the change.
3. **Mean mu isn't conserved** with unequal sigmas. A new rider finishing last against two settled riders: the sum of
   mu falls by 6.4 (`scen/verify_bt.py`). Reset toward the ladder's mean mu, not the constant 25 (3.5), and let the
   mapping follow the mean.
4. **tau is per match, not per day** (3.2). A rider back after a month moves as slowly as one who never left.
   Consider a tau per idle week. Note also that tau is openskill's / TrueSkill's dynamics term: Weng-Lin's algorithms
   have none.
5. **The floor** (3.1, 3.3): at 0 RP a loss costs nothing, so a very weak rider's matches mint RP for the others.
   Below mu 6.25 the target is 0, a dead zone where improvement doesn't show. Rare with the default spread.
6. **Leaving costs no more rating than finishing last** (3.6). It's harmless to others (the bot rides on), but a
   rider sure of last place loses only 5 minutes of cooldown on that ladder. They can queue the other ladder at once:
   intended?
7. **The queue (4.1).**
   - With 7-11 humans searching, the split isn't specified: the sim splits evenly, the spec starts 6 at once and can
     strand 1-2.
   - "Within w(t) for each of them": is that pairwise for the whole group, or each rider against the anchor?
   - The simulation doesn't model the queue (windows, the 60 s fill, the early start, the rematch cap). Say so in 11.
8. **One Showoff ladder over three events** (4.2): the sim gives every rider one trick skill. Per-event skill gaps
   add noise it doesn't measure.
9. **The day bonuses use the UTC day**, which turns over at 19:00 US Eastern. A typical North American evening gets
   two day-first and two day-win bonuses (+250 over one of each). Use a fixed reset at 10:00 UTC.
10. **Titles** (5.5): "Collector" is vacuously true for a rider with no Track Packs (require at least one).
    "Record Holder" is near-automatic with three riders.
11. **The self-test** pins Plackett-Luce against openskill's README, but Bradley-Terry only on 1v1 and symmetry.
    Add one 4-rider-with-a-tie vector for Bradley-Terry (from `scen/verify_bt.py`, or openskill's BradleyTerryFull).
12. **`levels` is "the sum of the account's live xp_events"** (7.1), but `source` has the value `live`. Say
    "non-voided".
13. **`course_stats`** has no `board` column, but the profile's `courses[]` needs `board` and `code`. `r.title` is
    selected but not grouped.
14. **5.2's "Nothing for a match the rider left"** versus "a heat finished on AUTO gives its minutes before the
    drop": say the first applies to AUTO at the match's end, and the second to a heat of a match the rider came back
    to.
15. **Section 2's 59 / 53 races** versus the sim's lineups: the failed race is added as an extra A-and-B race, so the
    counts aren't exactly 59 / 53. The effect is immaterial (failed races give no XP).
16. **`queue_tick`** should read mu and cooldowns from memory, not from SQLite every tick. Profiles (with the
    `course_stats` GROUP BY) can be cached per ETag.

---

## What is sound

- **The update maths.** `rate()` is Weng and Lin's Algorithm 1 (Bradley-Terry full pair) exactly:
  - c_iq, p_iq, s with 1/2 for a tie, delta, eta with gamma_q = sigma_i / c_iq (the paper's own choice for BT-full),
    kappa 1e-4, and the per-player shares. My independent version agrees to 7e-15 on 20,000 random lobbies.
  - The Plackett-Luce branch is Algorithm 4, including the paper's A_q tie term and gamma = sigma_i / c.
  - RANKED.md's numbering (1 = BT full pair, 4 = PL) is correct.
- **The case for Bradley-Terry on scale stability**: k is 2.08 / 2.00 / 1.90 / 1.98 at 2 / 3 / 4 / 6 humans,
  against Plackett-Luce's sqrt(n)-like growth. The paper's experiments support BT-full too.
- **e is E[s] exactly** under the pairwise model: s's expectation is the mean of 2 P_ij - 1. s and e each sum to 0,
  so the W term is zero-sum before clamps.
- **The pull is a contraction** (0 < alpha < 1): no oscillation.
  - Streaks don't run away: ten straight wins step +23 down to +16 and end 21 RP above target; ten last places
    mirror it (`scen/exploits.py` D).
  - No inflation over a season (11.4 reproduced).
- **The metric is not biased by matchmaking**: k from matched groups equals k from random groups (1.96 / 1.98 at 3;
  1.93 / 1.90 at 3-6; `scen/exploits.py` G).
- **Placement low on purpose plus the pull** is a sensible pair. In today's alpha, the middle rider places at about
  Silver I and climbs in about 7 matches (`scen/exploits.py` F).
- **Hidden ratings** may swing several divisions in one 6-human match: one first place takes a new rider to mu 38.2.
  Placement hides those swings, as intended.
- **The XP table, the curve and the hours.** Every typical-match XP value, the level totals (7,200 / 14,700 / 24,700
  / 49,400 / 99,400 / 224,400) and the backfill medians reproduce exactly. A new XP table applying forward only is
  the right call.
- **Server authority throughout.** No account or Discord id in `/v1`; riders addressed by their current name; XP
  lines on the rider's own row only. Ranked only through the queue, solo queue only.
- **Ratings stored per season with their parameters, and replayable in principle.** S10 is about making the inputs
  explicit, not about the idea.
