<!-- Published copy of the working note online/RANKED.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Ranked, rider levels and rider profiles: design v2 for 0.9.0 (2026-12-15), v3 rules (section 19)

Status: **design v2, after round RR's independent review** (RANKED_REVIEW.md: 1 blocker, 12 should-fix, 16 nits;
each finding's resolution is in the next section). v0 (the same day) was ideas; v1 (round R0) turned it and the
user's answers (section 10) into a spec rounds R1-R5 can build (section 8), its numbers chosen with a tuning
simulation, `ssx3/tools/online/ranked_sim.py` (section 11); v2 (round R0b) fixes what the review found and reruns
every number over three seeds. Roadmap step 7, widened by the user on 2026-12-15 to three parts that ship together
as the alpha's 0.9.0: ranked play, a rider level (progression), and rider profiles in the game and on the website.
Nothing here changes the race simulation: a ranked race is a race.

**v3 (user, 2026-12-16): one rating for every match; the separate ranked queue is switched off.** Few players
are expected, so a separate ranked queue would split them. Every match with 2 or more humans is rated, private
lobbies included. There are two ratings: Race, and Trick (Jam and Showoff share one). A setting hides ranks for
players who don't care about them. A separate ranked mode can come back if the alpha grows, so the queue's code
stays, behind a hub option. Section 19 has the rules; they replace the sections they name.

**Round RP (2026-12-20): a win never loses points again.** v3's gap rule (19.2) dropped the +3 minimum for a
heavy favourite with no floor left, so the pull could turn a lopsided first place into a loss (the box's 1v1 Jams:
the winner -10 .. -3 five times running). A capped sole first now gains +1 to +5; nothing else changes. Section 22.

**Round RP2 (2026-12-20): RP follows the half you finished in** (the user's answer to Q-RP2). Any place above the
middle gains at least +1 and any below it loses at least 1, whatever the pull and the lobby's strength; only the exact
middle swings; the hidden rating's update is unchanged. No inflation, a wider spread (the best quarter 6-19 RP further
above its target), the accuracy unchanged; no counterweight recommended (Q-RP3). Section 23.

**What the design decides on its own, and the user may overrule** (each with its section): the rating model,
Weng-Lin's Bradley-Terry instead of v0's Plackett-Luce (3.2; Q-R9); the visible points' formula and constants, lam
0.75 since v2 (3.3); Champion's gate and "ranks among N riders" for a small ladder (3.1); five placement matches
and a soft reset per season (3.4, 3.5); the no-show rule (3.6); the queue's windows and the early start (4.1); the
XP table, rebalanced in v2 so every event pays about the same an hour, and the level curve (5); the profile's API
and what "Hide my stats" hides (6.2). **What the user must still decide:** section 10's open list (each has a
default the build uses).

**R1 built (round R1, 2026-12-16):** the hub's levels, XP, backfill, unlocks and profiles, and pc/net's riding line;
as built, with what differs from this spec and what the measurements found: section 12. New open question: Q-R16
(an untouched rider rides on and finishes: the idle rule catches only a stuck rider).
**R2 built (round R2, 2026-12-16):** ranked in the hub (the rating, both ladders, placement, Champion's gate,
seasons, the queue with the user's duos, the no-show rule with the race server's minimum humans and call-off, voids,
the replay, the reads) and Q-R16's idle rule in pc/net; as built: section 13.

**R3 built (round R3, 2026-12-16):** the game's side (pc/hub): the Profile tab and other riders' profile sheets, the
Ranked tile and its search, the results' XP and rank lines, the level and rank toasts through the hub's one toast
queue (SOCIAL.md 6: S3 adds its toasts to it), the roster's action sheet and the line-up's rank chips, hubfake's
data and hub_check.sh's `--ranked`; as built, with what differs from 6.3 / 6.4: section 14.

**R4 built (round R4 with SOCIAL.md's S4, 2026-12-16):** the website's side: `/riders/{name}`'s new parts (the
level in its frame, title, main rider, featured record, both ranks; Ranked with every state, the small ladder's note
and the seasons; Records; Totals; Courses by `?sort=`; Recent races' rank points; hidden stats from the hub),
`/ranked` and `/ranked/showoff`, Hide my stats through the hub, the import as a deployment step (not run), the
privacy page, the contract; the hub's ladder `seasons`, the season's `ranked_level` and the fixture's ranked
matches; as built: section 15 and WEB.md 6.12. Round R3b (the same
day): every screen's frames at 4:3 on the software back end, and the fixes they called for (14.4).

## What changed in v2 (round RR's review)

| Finding | v2 |
|---|---|
| **B1** R1's public profile ignored the website's "keep my races private" | Until web.db's `profile_prefs` are imported (R4's deployment; any hide wins), the hub treats every rider as hidden to everyone but themselves; R1's self-test covers it (6.2, 6.5, 8) |
| S1 the case for Bradley-Terry rested on a mapping artefact | Rewritten on scale stability and the paper's results (BT-full 35.44 % wrong on hard Halo 2 pairs, PL 36.31 %); the corrected comparison, which Plackett-Luce wins at an equal scale, and the paper's gamma lever, measured and rejected (3.2, 11.2) |
| S2 collusion or one dominant rider reaches Champion in a 3-rider ladder | Champion needs 8 distinct rated opponents and 20 matches in the season (it never blocks a real ladder in the simulation); a small ladder says "ranks among N riders"; `ranked repeats` for a look (3.1, 3.6, 11.4, 11.6) |
| S3 no-show and dodging rules contradicted each other and HUB.md | One rule: a no-show is never rated, gets the leave cooldown and -20 RP; a Race runs if 3 humans remain, else it and every Showoff are called off; the server's call-off mechanism in R2; a ranked search shows counts, not names (3.6, 4.1) |
| S4 short trick heats paid 1.75x race XP an hour; new bests farmable; Free Ride's "session" | Every line in proportion to the minutes ridden plus 50 a finished match: 1,980-2,510 XP an hour for 2-human matches of every event (v1: 2,145-4,031); "new best" replaced by a board rank-up, once per board a day; Free Ride capped per day (5.1) |
| S5 "Hide my stats" left activity public | Hidden riders show no totals, dates, favourite, courses or recent matches; nobody but the rider sees XP numbers, only the level; the level named as a rough proxy for hours (6.2, 7.4) |
| S6 two numbers didn't match the simulation | Every number in 3-5 and 11 regenerated from `all --reps 40 --seeds 3`; section 11's tables are the simulation's output, pasted |
| S7 choices within seed noise | Every table prints the mean over 3 seeds and +- half their range, rows that compare variants see the same simulated riders; the choices inside the noise are called judgment calls (11.5) |
| S8 lam 0.5 lifted favourites half a division above their rating | lam 0.75: the best quarter's offset +34 -> +20 RP (beyond the seeds' +-2), error equal; costs 1 point of small wins and 1.3 of sign flips (3.3, 11.5) |
| S9 a deliberate drop let the bot ride the hard part | In ranked, a rider the bot rode for more than 30 s or 15 % of their race counts as leaving (3.2) |
| S10 replays and voids had no single source of truth | Seasons have their own ids (`?season=`); a `voids` table is the replay's input; replays rewrite numbers only, rebuild deleted riders in memory, mark failed writes, order by `ended_at` then `run_key`, run on the box (3.5, 7.1, 7.3) |
| S11 moderation left levels, unlocks and titles undefined | Levels follow XP; titles and frames are derived again after a void or replay; rank titles at the season's close; `records remove --with-xp` (5.5, 7.5) |
| S12 the backfill's inputs differed from the live rules | Test races out; discovery from the races (every event since 0.6.0), once per board for ever; one definition of minutes (AUTO -1 counts as AUTO); the idle rule needs barely moving, so a held tuck isn't idle (5.2, 7.1, 7.2) |
| Nits | 1 ranked "top 3" dropped, the three wins named (6.1); 2 the change shown as place + catch-up (3.3, 6.3); 3 the soft reset centres on the ladder's mean (3.5); 4 tau's origin noted, an idle-week term (3.2); 5 the floor noted (3.3); 6 the cooldown covers both ladders (3.6); 7 the queue's split and pairwise windows; the simulation doesn't model the queue (4.1, 11); 8 one Showoff skill per rider noted (4.2); 9 the day turns at 10:00 UTC (5.1); 10 Collector and Record Holder fixed (5.5); 11 a 4-rider Bradley-Terry vector with a tie in the self-test; 12 "non-voided" (7.1); 13 `course_stats` has the board, title grouped (7.1); 14 5.2's two AUTO cases told apart; 15 the synthetic lineups noted (11.7); 16 the queue and profiles from memory and caches (4.3) |

## 0. The ask (the user's blueprint, paraphrased)

- **Two ranks**, one for Race (the 6-rider format) and one for Showoff (the 1v1 format).
- **A rank theme that fits:** the usual bronze / silver / gold, or the ski run grades (green circle, blue square,
  black diamond, double black).
- **A level of its own**, as in Overwatch or Valorant: something to gate cosmetics or the ranked unlock with, and a
  way to see how much someone has played.
- **A profile:** top course records, time played on each course, and the like.

## 1. What exists to build on

- **The hub's records database** (LEADERBOARDS.md 10.2) already keeps every online race since 0.6.0: `races`
  (start, end, track, event, outcome, humans, AI, heats, Quick Match or lobby), `race_riders` (each rider's place,
  finished / DNF, AUTO, time, score, the character), `race_heats` (each heat's place, value, DNF, AUTO), and `runs`
  (each eligible run on a board, with the epoch). Most profile stats and a level's history can be computed from it,
  back to the first recorded race (section 7.2).
  - `race_riders.auto` is round VF's rule: the server's bot drove the rider's finish crossing (away at the end), not
    "the bot rode at some point". How long the bot rode is only in the server's log ("the bot drove N ...", each
    crossing line); it isn't stored. Section 7.1 adds it.
- **Epochs** (the leaderboards' seasons; `--records-epoch`, started by the operator, never automatically): a ranked
  season has its own id, and each epoch names the season it counts toward (3.5).
- **Quick Match** (HUB.md 2.2; ssx3hub/matchmaking.py `queue_tick`, `LINEUPS`): fill to 6, AI after `--ai-fill` (60 s); a
  Showoff pairs two; Quick Match's rules (`rules_default`: a race 1 heat, contact on; Big Air and Super Pipe 2 heats,
  the best counting). The ranked queue is its sibling (section 4).
- **The game's online hub** (pc/hub): the tabs Play / Riders / Records / Profile (hubplay.cpp; the Profile tab has
  the rider name, the account, an "Online level: Later" row with an empty hexagon, the region, Sign out), the
  Records tab (hubrecords.cpp: a picker on the left, a board on the right), the lobby's Last match card with its
  badges (hublobby.cpp: "#N", "New best", AUTO). The profile and the results' new lines fit there (6.3, 6.4).
- **The website**: `/riders/{name}` exists (name, member since, an empty level hexagon "until progression", the
  riders list, bests per board, recent races, a "keep my races private" choice in web.db) and `/races/{run_key}`.
  The profile grows from it (6.5).
- **The server decides results** (dedicated servers, input logs re-simulated: LEADERBOARDS.md 12), so ratings and XP
  come only from the server's own results, never from a client.
- **The player base is small**: today three riders (section 2). Every rule below has to work with 2-4 humans online.

## 2. The alpha today, and what ranked means for it

**The box's records (2026-12-15; aggregates, no names):** 60 recorded races since 0.6.0: 46 finished, 13 ended early,
1 failed. Events: Race 25, Slopestyle 18, Free Ride 6, Super Pipe 4, Big Air 4, a Peak race, a Peak jam, a
Backcountry jam. **Three humans** have raced: 59, 53 and 14 races (riders A, B, C below). Humans per race: 1 in 6
races, 2 in 39, 3 in 14. Finished races: median 4.9 min, p90 10.8 min, 5.8 h in all.

What the user's answers mean on those numbers:
- **"Ranked Race from 3 humans" (Q-R2) means all of today's riders, online and queued at once.** 14 of the 60 races
  (23 %) had all three. A ranked Race is then always the same three riders plus three AI riders (not rated); the
  ladder can only say who is best among them, and says so ("ranks among 3 riders": 3.1). Its mean sits at Gold II
  by construction (the rating is relative: 3.2); in the simulation, riders one skill spread apart settle at about
  Platinum I-II, Gold II and Silver III-II over 20-80 matches (11.6). Nobody in it can be Champion (the gate: 3.1).
- **Ranked Showoff needs two**: any two of the three, so it can run from day one.
- **The ranked unlock is level 5 in the alpha season** (Q-R2b, answered: option b below). Backfilled from the history
  (5.4), A and B reach about level 14 and C about level 7: everyone is in at launch. The first public season goes
  back to level 10.

**Q-R2b's options, for the record (the user chose b, 2026-12-15):**

| Option | What happens in the alpha | Cost |
|---|---|---|
| a. Race from 3 humans, ranked at level 10 | Showoff ranked from day one (A, B); Race ranked once C reaches level 10 and all three queue | few ranked Races until the alpha grows |
| **b. As (a), but the alpha season's gate at level 5** | everyone is in at launch (C is level 7 by backfill); the first public season goes back to 10 | little in an invite-only alpha (the gate is against throwaway accounts, which invites already stop) |
| c. Race from 2 humans for the alpha season | ranked Race whenever two queue | a 2-human race rates like a 1v1; going back to 3 later changes what a match is mid-way |
| d. Showoff ranked in 0.9.0; Race ranked switched on later | the Race ladder opens when 3+ queue often | the Race ladder waits |

With (b) comes 4.1's early start: when every eligible rider who is online is already in the queue, the match starts
after 15 s instead of waiting the full minute.

## 3. Ranks

### 3.1 The ladders and the metals (Q-R1)

Two ladders, each with its own hidden rating, visible rank, placement and season peak: **Race** (the 6-rider race,
3-6 humans, the rest AI) and **Showoff** (the 1v1 trick format: Slopestyle, Big Air, Super Pipe). A rider can be
Platinum in Race and Silver in Showoff.

The visible rank is a number of **rank points (RP)** from 0, 100 a division:

| Tier | Divisions (RP) | Tier's RP |
|---|---|---|
| Bronze | I 0-99, II 100-199, III 200-299 | 0-299 |
| Silver | I 300-399, II 400-499, III 500-599 | 300-599 |
| Gold | I 600-699, II 700-799, III 800-899 | 600-899 |
| Platinum | I 900-999, II 1000-1099, III 1100-1199 | 900-1199 |
| Diamond | I 1200-1299, II 1300-1399, III 1400-1499 | 1200-1499 |
| **Champion** (Q-R1b: the name) | one tier, ordered by RP ("Champion 137" is 1637 RP); its riders are numbered (#1, #2 ...) | 1500 and up |

- **Round LM (the user, 2026-12-17): the divisions count upward**, I the tier's first 100 RP, III its best (the
  badges' pips: I one, III three). Until then they counted down (III, II, I): the labels in sections 3-20 and in
  their simulation outputs are that numbering (their "Diamond I" is today's Diamond III). The RP don't change.
- Shown as "Gold II" with the points in the division ("42 / 100") and a bar; Champion as "Champion #2".
- RP never goes below 0. There is no demotion shield and no decay (section 9): the pull toward the hidden rating
  (3.3) keeps a rank honest.
- **The hidden rating behind it** maps onto RP as **target = 40 x (mu - 6.25)** (one division per 2.5 points of mu):
  a new rider's mu 25 points at 750, Gold II's middle; Champion at mu 43.75 (25 + 2.25 sigma0). With the chosen
  model (3.2) and riders spread as in the simulation, the tiers fill about 6-13 / 23-27 / 28-37 / 22-24 / 6-10 /
  1-3 % (Bronze to Champion; 11.4). The real spread is unknown until people play: the mapping's two numbers may be
  re-tuned at a season's start (3.5), never mid-season.
- **Ranks are relative to the ladder** (v2; the review's S2). They order the riders who play it; in a ladder of 3-12
  riders a tier says where a rider stands among those few, not against a wider population. While a season's ladder
  has fewer than 10 placed riders, the ladder page and the profile say so: "Alpha: ranks among 3 riders".
- **Champion's gate** (v2): Champion, and its numbered places, show only for a rider who has met **8 distinct rated
  opponents** and played **20 rated matches** on that ladder this season. Below the gate the rank stops at Diamond III
  ("Diamond III: Champion at 8 opponents, 3 so far"), whatever the RP. Without it, two riders letting a third win every
  Race lift the third to Champion at match 18, and one rider three skill spreads above two others gets there in 81 %
  of runs (11.6); with it, a three-rider ladder shows Diamond III at most. In ladders of 12 or 30 riders a rider has
  met 8 opponents by their 2nd-9th match, and the gate never changes who is Champion at the end (11.4).

### 3.2 The hidden rating

**The model: Weng and Lin's Bayesian approximation**, R. C. Weng, C.-J. Lin, "A Bayesian Approximation Method for
Online Ranking", *Journal of Machine Learning Research* 12 (2011) 267-300: each rider has a skill mean mu and an
uncertainty sigma; a match updates every rated rider from the whole order at once, in closed form (no iteration).
It is what the openskill libraries implement (openskill.py is MIT; looked at only for its numbers: ranked_sim.py's
`self-test` reproduces its README's 2v2 example to 12 digits, and a 4-rider Bradley-Terry vector with a tie from
round RR's independent transcription of the paper). The hub is standard library Python, so it carries the formulas
itself (taken from ranked_sim.py, where they are tested).

**The paper's Bradley-Terry full-pair model (its Algorithm 1) for both ladders, not v0's Plackett-Luce (Algorithm
4).** v2's reasons (v1's accuracy argument was mostly an artefact: the review's S1):
- **One scale for every lobby size.** Plackett-Luce's c sums over every rider in the match, so the same skill gap
  reads wider as lobbies grow: k, the converged rating's slope on true skill, is 2.46 at 3 humans and 3.41 at 6
  (1.39x). Bradley-Terry compares each pair on its own c: k = 2.00 / 1.90 / 1.98 at 3 / 4 / 6 humans and 2.08 in a
  1v1 (11.2). With lobbies of 3-6 humans and a 1v1 ladder beside them, Plackett-Luce would stretch everyone's rank as
  the alpha's lobbies grow from 3 humans to 6, and read the same skill differently on the two ladders; the mapping
  (3.1) set now holds under Bradley-Terry.
- **The paper's own results.** On Halo 2's free-for-all games (up to 8 players), Bradley-Terry full pair predicted
  the hard pairs best of the paper's methods (35.44 % wrong, against Plackett-Luce's 36.31 % and TrueSkill's
  35.58 %: Table 4), and the authors conclude "BT-full and PL may be the first choice".
- **Not accuracy.** At an equal scale (Plackett-Luce's mapping narrowed by kBT / kPL), Plackett-Luce tracks as well
  or better (11.2): 0.59 / 0.58 / 0.61 / 0.69 divisions off after 80 matches for 3 / 6 / 12 / 30 riders, against
  Bradley-Terry's 0.55 / 0.59 / 0.65 / 1.00, and clearly better after 20 (0.74-0.89 against 0.88-1.62). Bradley-
  Terry's weakness is a large ladder: 1.00 against 0.69 divisions off at 80 matches with 30 riders. The paper's
  lever for it, a smaller gamma_q (its Table 3 uses 1/k), keeps sigma higher but tracks worse here (11.2), so it is
  not the fix. Ratings are recomputable from their matches (7.3), so a season boundary can switch to Plackett-Luce,
  with a mapping per lobby size, if the ladder outgrows Bradley-Terry (Q-R9). For 1v1 the two models are the same
  formula.

**The formulas** (one match; n rated humans; rider i has mu_i, sigma_i and a place r_i, 1 best, equal places tie):
1. Dynamics: sigma_i^2 <- sigma_i^2 + tau^2 (+ tau_idle^2 per full week since the rider's last rated match on the
   ladder, sigma at most sigma0: below).
2. For each pair (i, q), q != i: c_iq = sqrt(sigma_i^2 + sigma_q^2 + 2 beta^2);
   p_iq = 1 / (1 + exp((mu_q - mu_i) / c_iq)) (the chance i finishes ahead of q);
   s_iq = 1 if i placed ahead of q, 1/2 if tied, 0 if behind;
   gamma_iq = sigma_i / c_iq.
3. Omega_i = sum over q of (sigma_i^2 / c_iq) (s_iq - p_iq);
   Delta_i = sum over q of gamma_iq (sigma_i^2 / c_iq^2) p_iq (1 - p_iq).
4. mu_i <- mu_i + Omega_i; sigma_i^2 <- sigma_i^2 x max(1 - Delta_i, kappa).

(Plackett-Luce, for the record and for Q-R9: c = sqrt(sum_i (sigma_i^2 + beta^2)); for each q, S_q = the sum of
exp(mu_i / c) over the i placed at q or below, and A_q = the number tied at q; for each i, over the q placed ahead of
or tied with i, p_iq = exp(mu_i / c) / S_q, Omega_i = (sigma_i^2 / c) sum (1/A_q)([q = i] - p_iq), Delta_i =
(sigma_i / c)(sigma_i^2 / c^2) sum (1/A_q) p_iq (1 - p_iq); step 4 as above. ranked_sim.py `rate`.)

**Parameters:** mu0 = 25, sigma0 = 25/3, beta = 25/6, kappa = 0.0001 (openskill's), **tau = 0.2** (openskill's
default is 25/300 = 0.083), **tau_idle = 1.0** a week. tau is openskill's and TrueSkill's dynamics term (Weng and
Lin's algorithms have none). Over a season the simulation can't separate 0.083 and 0.2 (11.5: 0.61 divisions off at
80 matches with fixed skills for both, 0.75-0.77 with riders still learning, the seeds' spread +-0.03-0.06); 0.4 is
worse with fixed skills (0.71). 0.2 is a judgment call: it keeps a settled rider's sigma near 1.75 instead of 1.37,
so someone who improves late in a season still moves. tau per match does nothing for a rider back after a month
(the review's nit 4): tau_idle takes a settled sigma of 1.8 to about 2.7 after a month away and 3.9 after a season,
so a returning rider's rating catches up faster (not simulated: the simulated riders never pause).

**Who is rated, and in what order:**
- **The humans who started the match** (the descriptor's humans), less any no-show (3.6). AI riders are never rated
  and never count: with AI in the race, only the humans' order among themselves counts (3 humans finishing 2nd, 4th
  and 5th of 6 are 1st, 2nd and 3rd).
- **Race:** the finishers by finish time; then everyone who did not finish, **tied last**: a DNF (still riding at
  the end) and a rider who **left** (below). Two DNFs among four humans: places 1, 2, 3, 3.
- **Leaving:** a rider the server's bot rode at the finish (`auto`: the rider never came back), or one who sent a
  goodbye or went silent and wasn't back before the end. Rated last (tied with the DNFs), with a queue cooldown
  (3.6). A rider who dropped and came back before the finish rides their own result, as the boards already count it
  (round VF), **unless the bot's share** is too big:
- **The bot's share** (v2; the review's S9): a rider the server's bot rode for more than **30 s, or 15 % of their
  race, whichever is less** (R1's per-slot `bot_ms`) counts as leaving, even back before the finish. The bot rides
  the racing line and tucks on straights (DESIGN.md 4.6.1): without this, a rider could pull the cable on a section
  they get lost in and rejoin before the line with the bot's progress. A few seconds of a Wi-Fi drop stay under it.
- **Showoff:** the format's result (MODES_ONLINE.md 9.1): the winner 1st, the other 2nd; a draw (both did not
  finish, or equal scores) ties. A rider on AUTO at the end (`frozen`: left and never back), or over the bot's share,
  **loses**, whatever the frozen score; both: a draw (Q-R11). The game's own screen keeps the game's winner line;
  the hub's rank line follows this rule. Big Air and Super Pipe run Quick Match's 2 heats with the best counting; the
  format's result already reads the match.
- **Not rated** (no change for anyone, no cooldown): a race that crashed, failed or was lost (the hub stopped during
  it); a match called off (by the load cap, or for a no-show: 3.6, where the no-show alone gets the cooldown); a
  match with fewer than 2 humans at its start (the queue never starts one: 4.1).
- **The mean of mu** moves a little when sigmas differ (a new rider last against two settled ones takes 6.4 off the
  sum: the review's nit 3); the soft reset centres on the ladder's own mean (3.5).

### 3.3 The visible rank points

After each rated match, a placed rider's RP change is

    points = W(n) x (s - lam x e) + alpha x (target - RP)        rounded; then clamped

- **s, the place score:** (n - 2p + 1) / (n - 1) for place p among the n rated humans (tied places share their
  mean): 1st +1, last -1. 3 humans: +1, 0, -1; 4: +1, +1/3, -1/3, -1; 6: +1, +0.6, +0.2, -0.2, -0.6, -1.
- **W(n), the humans' scale:** 14 + 2n: 18 in a 1v1, 20 with 3 humans, 22 with 4, 26 with 6. Beating five humans is
  worth more than beating two.
- **e, the lobby's strength:** the place score the hidden ratings expected of you: the mean over the other humans of
  2 P(you ahead) - 1, P as in 3.2's p_iq. Against a stronger lobby e < 0: wins are worth more and losses cost less.
  **lam = 0.75** (v2; v1 had 0.5): e is exactly the expected s under the model, so with lam below 1 the W term drifts
  by W x (1 - lam) x e a match, which the pull settles at W x (1 - lam) x e / alpha above (or below) the rating:
  half a division for a favourite at lam 0.5 (the review's S8). At 0.75 the best quarter sits +20 RP above its
  rating, not +34 (the seeds' spread +-2), with the same error (11.5); a first place against a weaker lobby is
  worth a little less (8 % of sole wins under +8, not 7 %). (Round RP2's halves: +30, 23.2.)
- **The pull: alpha = 0.15** of the gap between RP and where the hidden rating points (target, 3.1). A rider whose
  RP is below their rating climbs faster, and RP can't drift from the rating for long (no inflation: 11.4).
- **Clamps:** a sole first place gains at least +3, a last place loses at least 3, no step beyond 60, never below 0.
  At 0 RP a loss costs nothing, and below mu 6.25 the target is 0, so a very weak rider's improvement doesn't show
  until they pass it (rare with the simulated spread; the review's nit 5). v3's gap rule (19.2): a heavy favourite's
  sole first gains +1 to +5 instead (round RP, 22). **Round RP2 (23):** any place above the middle (s > 0) gains at
  least +1 and any below it (s < 0) loses at least 1 (at 0 RP nothing); the exact middle (s = 0) is not clamped.
- **Zero-sum before the pull:** s and e each sum to 0 over a match, so a match moves points between its riders; the
  pull follows the hidden ratings (11.4: the mean RP moves by under 10 over 110 matches). Round RP2's halves add to
  the top half's results and take from the bottom half's where they bind; over a population that cancels (no
  inflation) and widens the spread around the targets (23.2).
- **Shown in two parts** (v2; the review's nit 2): the results show the total change, and the match's detail shows
  "place +18, catch-up -6": the first term, rounded (round RP2: held to the place's half, +1 at least above the
  middle and -1 at most below it), and the rest of the change (the pull and any clamp), so the two always add up.
  Before round RP2, in the simulation's 3-6-human lobbies about 10 % of placed results gained for a place below the
  middle or lost for one above it (11.5; never with 3 humans or in a 1v1, thanks to the clamps), always because of
  the pull or the lobby's strength. (Round RP, 22.5: in the alpha's random lobbies early in a season 19-23 % above the
  middle and 33-39 % below, about half of it the pull's.) Since round RP2 none do (23).

**Worked examples** (ranked_sim.py `examples`; settled ratings, sigma 3; you first, then the others):

| Lobby | Humans | your e | 1st / 2nd / ... / last |
|---|---|---|---|
| even (everyone Gold II), your RP on target | 3 | +0.00 | +20 / +0 / -20 |
| even, your RP on target | 4 | +0.00 | +22 / +7 / -7 / -22 |
| even, your RP on target | 6 | +0.00 | +26 / +16 / +5 / -5 / -16 / -26 |
| even, 1v1 (Showoff) | 2 | +0.00 | +18 / -18 |
| you 2 divisions above the others (mu 30 vs 25) | 3 | +0.33 | +15 / -5 / -25 |
| you 2 divisions below the others (mu 20 vs 25) | 3 | -0.33 | +25 / +5 / -15 |
| you 2 divisions above (6 humans) | 6 | +0.33 | +20 / +9 / +1 / -12 / -22 / -32 |
| even, your RP 150 below where your rating points | 3 | +0.00 | +42 / +22 / -3 |
| even, your RP 150 above where your rating points | 3 | +0.00 | +3 / -22 / -42 |
| 1v1, you 2 divisions below your rival | 2 | -0.33 | +22 / -14 |

The "150 above" row shows the floor at work: the pull (-22.5) would make a first place -2, so it gets the +3 floor.
(v1's "2 divisions" rows used mu 31 and 19, 2.4 divisions; v2's use 30 and 20.)

Chosen from 11.5's sweep (every row on the same simulated riders, three seeds): lam 0 (the bare place table) lets
the best quarter sit +61 above its rating; lam 1 (an Elo) +7, but 10 % of first places are worth under +8; at lam
0.75, alpha 0.05 is slower early (1.37 divisions off at 20 matches, against 1.26) and jittery, while 0.1-0.2 are
within the seeds' noise on error (0.63-0.66 at 80) and trade jitter (18 / 15 / 12 RP) against the offset (+30 /
+20 / +15): 0.15 is a judgment call between them.

### 3.4 Placement

- The first **5 rated matches** of a ladder show no rank ("Placement 3 / 5"); the hidden rating updates as usual.
- At the 5th: **RP = target(mu - 0.5 sigma)**, at most 1200 (Diamond III; Champion only by play). Then 3.3 applies.
- Measured (11.3; three seeds, +- at most 0.04 on the error and 2 points on the shares): after 5 matches the shown
  division is within one of the true one for 40-45 % of riders; 15-16 % are placed two or more too high, 27-31 %
  two or more too low. Placing at mu itself has the lower mean error (1.86-1.96 against 2.04-2.28 divisions) but puts
  20-21 % two too high; at mu - sigma 34-44 % land two too low. mu - 0.5 sigma is a judgment call: a climb after
  placement feels better than a drop, and the pull then closes the gap with a time constant of about 7 matches: by
  20 matches 68-75 % of riders are within one division, by 80 matches 92-94 % (3-12 riders; 11.3).
- Ranks aren't backfilled (the user's Q-R4): everyone places, the alpha's testers too.

### 3.5 Seasons

- **A season has its own id** (v2; the review's S10): `seasons.id` ("alpha"), and each epoch names the season it
  counts toward (`epochs.season`). `--records-epoch ID` starts an epoch; with `--ranked-season new` (the default)
  it also closes the open season and opens one under the epoch's id; with `carry` the new epoch points at the open
  season, which goes on as it was (for an epoch started by a simulation change that moves times: the boards start
  empty, ranks don't). The profile and the ladder take `?season=`.
- The alpha runs one season, "Alpha", to 1.0 (Q-R8's default).
- **At a new season** each rider's final rank and peak per ladder are kept (the closed season's `ratings`: the
  profile's season history), then the **soft reset**: mu <- m + 0.75 (mu - m), m the closing season's mean mu over
  its placed riders (v2: a match moves the mean of mu a little when sigmas differ, so the centre is the ladder's own,
  not 25; the review's nit 3); sigma <- max(sigma, 4); **3 placement matches** (not 5). Measured (11.4): see the
  soft reset's table. The mapping (3.1) is re-centred at the same time so the ladder's mean sits at Gold II's middle;
  never mid-season.
- `seasons.carried_from` names the season whose final ratings seeded this one's soft reset: a replay of a season
  starts from that season's ratings as they stood at its close, and never replays it.
- **Rank titles** ("<tier> Racer", "Champion") are given at the season's close, from its peak and final rank after
  its last replay (5.5).
- A season's parameters (the model, tau, the mapping, the points' constants, Champion's gate) are stored with it
  (7.1), so a replay (7.3) uses the season's own.

### 3.6 Fair play

- **Leaving after the go** (3.2's rule, the bot's share included): rated last (tied with the DNFs); no XP for that
  match (5.2); a cooldown on **both** ranked queues (v2: a cooldown on one ladder let a leaver queue the other at
  once): the first leave in 24 h 5 min, the second 15 min, then 60 min. A drop the rider rejoins and finishes is no
  leave unless the bot rode too much of it.
- **A no-show** (v2: one rule, the review's S3): a rider matched into a ranked match who hasn't connected by the go,
  or quits on the loading screen, is **never rated**. They get the leave cooldown and, once placed, a fixed
  **-20 RP** (their hidden rating doesn't change; nobody else gains). Then:
  - **Race:** with 3 or more humans in it at the go (4 or more when a duo is in it: below), the race runs and is
    rated among them (the no-show's slot is ridden by the bot from tick 0, as today, and left out of the rating);
    with fewer, it is **called off**.
  - **Showoff:** called off.
  - After a call-off nobody is rated, and the others go back to the front of the ranked queue, keeping their search
    time.
  - **How (R2):** a ranked descriptor carries its minimum humans (3, or 2). At the go the race server already logs
    each absent slot ("slot S: no player at the go: AUTO from tick 0", pc/net session.cpp); a ranked server with
    fewer than the minimum connected logs "slot S never connected" for each and exits as called off (its load cap's
    `kExitCalledOff`). The hub reads those lines in `record_results`: the cooldown, the RP penalty, the re-queue. A
    slot that joins later (a slow load) is no no-show: it rides, and the bot's share (3.2) decides whether it left.
    HUB.md 2.2's rule (a no-show is ridden as AUTO) stays for Quick Match and lobbies.
- **No dodging:** a ranked search shows how many riders it has found, never who (Quick Match's Searching screen
  lists names; the ranked one doesn't). Names appear at Match Found, after which backing out is a no-show.
  Cancelling a search costs nothing.
- **Solo, or a duo in ranked Race** (the user, 2026-12-16): ranked Showoff is solo; a party of 2 may search ranked
  Race as one entry when the two are close enough in rank (a fixed limit that never widens), a ranked Race with a duo
  needs at least 4 humans (to start and after a no-show), and a duo is never split; parties of 3 or more play Quick
  Match and lobbies. The queue's side as built: 13.2; the party's side: SOCIAL.md 4.6. **Ranked only through the
  ranked queue:** private lobbies and Quick Match stay unranked.
- **The level gate** (level 5 in the alpha season, 10 from the first public season: Q-R2b) and one account per
  Discord (already) keep throwaway accounts out. A banned rider leaves the ladders (7.5).
- **A small ladder** (the review's S2): Champion's gate (3.1) keeps a three-rider ladder out of Champion, and the
  ladder says "ranks among N riders". The admin socket's `ranked repeats` lists groups that finished in the same
  order 8 or more times in a row: honest play does that too when one rider is far better, so it is a list to look
  at, never an automatic action.
- **No client claim counts:** places, times, scores, AUTO, the bot's share, the leave and the no-show all come from
  the race server's log, as the boards' do.

## 4. The ranked queue

### 4.1 Ranked Race
- **Entry:** the Play tab gains a **Ranked** tile beside Quick Match (6.4): the ladder (Race / Showoff) on its
  sheet, the rider's rank on the tile, locked below the gate's level ("Ranked opens at level 5: 640 XP to go"; level
  5 in the alpha season, 10 from the first public season). The hub refuses a ranked search below the gate (403
  `locked`) or in a cooldown (409 `cooldown`, with `until`).
- **Windows:** a group forms around the longest-waiting rider (the anchor). **Every pair in a group** must be within
  the smaller of the two riders' windows (v2: v1's "for each of them" didn't say pairwise or against the anchor):
  w(t) = 6 points of mu (about 2 divisions) at 0 s, +3 every 15 s, unlimited from 60 s, t that rider's time
  searching. Riders already in a forming group are kept when a window grows.
- **Splitting** (v2): 7-11 humans who can all meet form two groups as even as possible (7: 4 + 3; 11: 6 + 5), never
  leaving a rider out when two groups of 3 or more can form; 12 make two of 6.
- **Start:**
  - 6 humans in a group: at once;
  - from **60 s** (the anchor's search time; Quick Match's `--ai-fill`): 3 or more humans in a group start, **AI
    riders filling to 6** (Quick Match's AI, never rated);
  - **early start:** 3 or more in the queue and no other eligible rider online and idle (signed in, unlocked, not
    racing, not in a cooldown): start after 15 s. Waiting for nobody helps nobody (today's alpha: always);
  - fewer than 3 after 3 min: the tile offers "Ride unranked?" (a Quick Match of the same riders; round GE: was
    "Race unranked with them?"). Never by itself.
- **What the searcher sees:** the ladder, the window, how many riders are found (never who: 3.6), the early start's
  countdown.
- **The match:** one run (Q-R7), contact on, Quick Match's rules (`rules_default("race", "")`), `races.ranked =
  "race"`, `from_lobby` 0, the descriptor's minimum humans 3 (3.6).
- **The course:** the season's **Race pool**, SSX 3's 8 race courses: the five race courses (Snow Jam, Metro-City,
  Ruthless Ridge, Intimidator, Gravitude) and the backcountry's three races (Happiness, Ruthless, The Throne: boards
  `race-abc1`, `race-dbc2`, `race-ebc3`). No Track Packs courses in the alpha season (Q-R10); for a later season they
  would come only when every rider in the group has the course converted (the hub knows each client's pack tracks,
  `acc.tracks`). Picked at random, leaving out the last 2 ranked courses of every rider in the group (any course if
  that leaves none). No vote in 0.9.0.
- The simulation doesn't model the queue (its windows, the 60 s fill, the early start, the rematch cap): its groups
  are riders near each other in rating with some mixing (11).

### 4.2 Ranked Showoff
- The same windows; a pair starts as soon as two riders are within each other's window (unlimited from 60 s). No AI.
- **The event:** Slopestyle, Big Air or Super Pipe at random, then one of its three courses (the pool: SSX 3's 9
  trick courses), leaving out the last 2 Showoff courses of either rider. One event (Q-R7); Quick Match's rules
  (Slopestyle 1 heat; Big Air and Super Pipe 2 heats, the best counting); contact on (MODES_ONLINE.md 9, D7); the
  descriptor's minimum humans 2 (3.6).
- **No endless rematch:** with 4 or more eligible riders online, the same two aren't paired more than 3 times in a
  row (with two or three riders it can't be helped).
- **One ladder over three events:** a rider better at Super Pipe than at Big Air rates as their mix. The simulation
  gives every rider one trick skill, so the noise this adds isn't measured (the review's nit 8); per-event ladders
  would split a small player base three ways.

### 4.3 In the hub's code (R2)
- The queue's key gains the ladder: `queue_key = (event, format, ranked)` with `ranked` "" | "race" | "showoff";
  `queue_tick` gives ranked keys their windows and the start rules above, `queue_json` adds `ranked`, `window`,
  `rank` (the searcher's own), `found` (a count) and the early start's countdown. `POST /v1/queue` takes
  `{"ranked": "race"}`.
- `queue_tick` reads each searcher's mu, sigma, cooldown and level from memory (loaded at the start, updated at each
  rated match and XP write), never from SQLite each tick; profiles are cached per ETag, so `course_stats`' GROUP BY
  runs once per change (the review's nit 16).
- `start_race(group, track, None, rules_default(...))` as Quick Match, with the race marked ranked and the
  descriptor's minimum humans; the rating runs in `record_results`, inside the records' write, before race.results
  goes out (as the board badges do).

## 5. The rider level

### 5.1 XP

XP comes only from the server's results of online matches (never offline, never a client's claim). **v2** (the
review's S4): v1 paid finishing, beating and winning per heat whatever the heat's length, so a 60 s Big Air heat
paid what a 5 min race did and short trick matches earned about 1.75x a race's XP an hour. v2 pays every match line
in proportion to the minutes ridden, plus a flat line per finished match that pays for its loading and results:

| Source | XP | Notes |
|---|---|---|
| Riding | **20 a minute** | the minutes the player rode in an event (not the bot, not idle: 5.2), heat by heat |
| A finished heat | **+30 %** of the heat's riding XP | not a DNF, not AUTO at the finish |
| Each human beaten | **+15 %** of the heat's riding XP | finished ahead of them in that heat (places among the humans) |
| A heat win | **+25 %** of the heat's riding XP | first among 2+ humans |
| A finished match | **50** | any event but Free Ride |
| The humans | x **(1 + 0.1 per other human)** | on the five lines above: 2 humans x1.1, 3 x1.2, 6 x1.5 |
| Solo (no other human) | x **0.5** on riding, finishing and the match | no beat, win or day bonuses (Q-R12) |
| A ranked match | x **1.25** | on the five lines above |
| Free Ride with another human | **10 a minute**, at most 30 min a day | alone: nothing (v2: a day, not v1's undefined "session") |
| The day's first finished match with another human | **100** | |
| The day's first win among 2+ humans | **150** | |
| A board's first finished run (discovery) | **100** | once per board for ever (not per epoch); a Track Packs board too |
| A board rank-up | **50** | the run lifts the rider's place on the board; at most once per board a day |

- **The day** turns at **10:00 UTC** (v2; the review's nit 9): UTC midnight falls at 19:00 US Eastern, mid-evening,
  and paid a North American evening two day bonuses of each kind. 10:00 UTC is 05:00 Eastern and 11:00 in Central
  Europe.
- **Rank-up, not new best** (v2): v1's +50 for a new personal best rewarded sandbagging (a slow first run, then a
  little better each time). A rank-up can't be farmed alone: a rider's place on a board rises at most N - 1 times per
  epoch with N riders on it, and the day's cap holds even then. The boards already know a run's rank and the
  rider's previous best.
- 25 riding XP a minute in v1 is 20 in v2 because the finish and the match lines now carry the rest: a 5-minute
  race pays about what it did.

XP an hour by match (ranked_sim.py `levels`; each place equally likely; before the day, discovery and rank-up
bonuses; the heat lengths and overheads are assumptions: a race 5 min, Big Air's 60 s clock, Super Pipe 2 min,
Slopestyle 90 s, 60 s a match for loading and the results, 20 s between heats):

| Match | minutes (with overheads) | XP a match, v1 / v2 | XP an hour, v1 | XP an hour, v2 |
|---|---|---|---|---|
| Race, 2 humans | 6.0 | 215 / 220 | 2,145 | 2,200 |
| Race, 3 humans | 6.0 | 238 / 244 | 2,380 | 2,440 |
| Race, 6 humans | 6.0 | 325 / 332 | 3,250 | 3,325 |
| Race, solo with 5 AI | 6.0 | 88 / 90 | 875 | 900 |
| Big Air, 2 humans, 2 heats (Quick Match, Showoff) | 3.3 | 209 / 121 | 3,762 | 2,178 |
| Big Air, 2 humans, 3 heats (a private lobby) | 4.7 | 314 / 154 | 4,031 | 1,980 |
| Super Pipe, 2 humans, 2 heats | 5.3 | 264 / 187 | 2,970 | 2,104 |
| Slopestyle, 2 humans | 2.5 | 118 / 104 | 2,838 | 2,508 |
| Slopestyle Jam, 4 humans | 2.5 | 151 / 127 | 3,627 | 3,046 |
| Big Air Jam alone, 3 heats | 4.7 | 112 / 64 | 1,446 | 823 |
| Super Pipe Jam alone, 3 heats | 7.7 | 150 / 103 | 1,174 | 806 |
| Free Ride with others, the first 30 min of the day | 31.0 | 300 / 300 | 581 | 581 |
| Ranked Race, 3 humans | 6.0 | 298 / 305 | 2,975 | 3,050 |
| Ranked Showoff, Big Air | 3.3 | 261 / 151 | 4,702 | 2,722 |

Every 2-human event now pays 1,980-2,510 an hour (v1: 2,145-4,031), alone 806-900; more humans pay more, as
intended. Slopestyle's single short heat keeps a little more of the match line (+14 % over a race); a heat length
that differs from the assumption moves its row a little, not by 1.75x.

Typical matches (v2, before the day, discovery and rank-up bonuses):

| Match | XP |
|---|---|
| Race, 5 min, 1 human + 5 AI, finished | 90 |
| Race, 5 min, 3 humans: 1st / 3rd / DNF | 282 / 216 / 120 |
| Race, 5 min, 6 humans: 1st / 6th | 420 / 270 |
| Ranked Race, 5 min, 3 humans, 1st | 352 |
| Showoff Big Air, 2 heats of 60 s: win / loss | 130 / 112 |
| Slopestyle Jam, 3 min, 4 humans, 2nd | 190 |
| Free Ride, 45 min with others (the day's first 30 count) / alone | 300 / 0 |

### 5.2 Anti-AFK
- **Only minutes the player rode count.** The race server logs, per human slot at each heat's end, the ms the player
  drove, the ms the bot drove and the ms idle: a new log line (R1; logging only, no simulation change: the
  determinism audit and net_selftest stay as they are). The hub stores them (7.1).
- **Idle** (v2; the review's S12): 30 s or more with no input change **while the rider barely moves** (under about
  2 m/s on the server's simulation; R1 sets the number from a recorded idle run and a recorded long tuck). v1's "no
  pad change for 20 s" caught a keyboard rider holding Up and tuck down a long straight, which is riding.
- **Nothing for a match the rider left**: AUTO at the match's end, a goodbye or silence not rejoined, or (ranked)
  the bot's share (3.2). Nothing for a test race (`board_why` "a test race"), a crashed, failed or called-off race.
- **A rider who came back and finished the match:** a heat they ended on AUTO gives the minutes they rode before the
  drop, and no finish line.
- **Solo** (AI riders only, or a Jam alone): half riding, finishing and the match line; no beat, win or day bonuses
  (Q-R12). A Free Ride alone gives nothing; with others it is capped at 30 min a day.
- **A match the host ended:** its minutes count, no finish lines.
- Nothing else is needed at alpha scale: an AFK rider in a race finishes nowhere, so earns only the minutes the idle
  rule doesn't take away.

### 5.3 The curve

**XP from level L to L + 1 = 400 + 100 (L - 1), at most 2,500** (level 22 onward); no cap on levels. Hours are an
alpha-like rider's (2 humans per race mostly, the alpha's event mix, an hour a day; medians over three seeds, +- at
most 0.5 h; 11.7):

| Level | XP for the next | total XP | hours to reach it |
|---|---|---|---|
| 2 | 500 | 400 | 0.2 |
| **5** (ranked in the alpha season) | 800 | 2,200 | **1.1** |
| **10** (ranked from the first public season) | 1,300 | 7,200 | **3.7** |
| 15 | 1,800 | 14,700 | 7.9 |
| 20 | 2,300 | 24,700 | 13.5 |
| 30 | 2,500 | 49,400 | 27.8 |
| 50 | 2,500 | 99,400 | 57.2 |
| 100 | 2,500 | 224,400 | 132 |

Early levels take a couple of races each, later ones about 1.5 h (1,700 XP an hour once the first-time bonuses are
spent). Level 10 at about 3.7 h is v0's "a few hours of online play"; v2's table moved it by 0.2 h.

### 5.4 Backfill (Q-R4)

Every human's XP is computed once from the history (7.2) with the same table, so testers start 0.9.0 with what their
alpha play earned. Estimated on synthetic histories that fit the box's aggregates (11.7: places drawn evenly since
they aren't known here; A and B assumed to have played on 6 days, C on 3; three seeds of 200 histories, +- at most
100 XP):

| Rider | races | hours (est.) | XP | level |
|---|---|---|---|---|
| A | 59 | 6.6 | ~14,300 | **14** (14-15) |
| B | 53 | 6.0 | ~13,800 | **14** (13-15) |
| C | 14 | 1.5 | ~4,300 | **7** (6-8): past the alpha season's gate (level 5); ~2,900 XP (about 1.7 h) short of 10 |

The real backfill (R1) runs on the box's own results.db and will differ by a level or so (real places, real days,
the boards' real firsts). Backfilled XP has no idle data (before 0.9.0's line): every recorded minute of a rider not
on AUTO at the end counts, less 30 s of loading (7.1's one definition of minutes).

### 5.5 What the level opens (Q-R3): frames, titles, cosmetics

All our own art and words; nothing from the disc; no course pictures as banners (beyond the 2026-12-14 exception,
only with the user's say).

- **Ranked** at level 5 in the alpha season, 10 from the first public season (Q-R2b, Q-R3b).
- **Hexagon frames every 10 levels** (the website and the game already draw the hexagon; the level's number sits in
  it). Snow and mountain names, kept apart from the ranks' metals: 1-9 plain, 10 Powder (pale blue), 20 Ice (cyan,
  faceted), 30 Glacier (deep blue, double edge), 40 Aurora (green to violet), 50 Summit (SSX3+ orange), 60 Storm, 70
  Avalanche, 80 Cornice, 90 Couloir, 100 Peak (white with a star); past 100 a star pip every 10 levels, Overwatch-
  style. A rider shows any frame they have earned (Titles & frames, 6.4).
- **Titles** (one shown under the name; Q-R13 for the words):
  - by level: Fresh Tracks (1), Rookie (5), Regular (10), Shredder (20), Local (30), Ripper (40), Big Mountain (50),
    Legend (75), Summit (100);
  - by play: Century (100 finished events), Thousand Club (1,000), Podium Regular (50 podiums), Freerider (10 h of
    Free Ride with others), Mountain Guide (a finished run on every SSX 3 board), Collector (a finished run on every
    Track Packs board the rider has, at least one: v2; kept once earned, also when new boards come: round BC1b), Peak to
    Peak (the All Peak Race finished), Record Holder (held
    a #1 on a board with 5 or more riders on it: v2, since with three riders it was nearly automatic), Showoff (25
    Showoff wins), Jam Session (50 Jams), Heat Seeker (every heat of a 3-heat match won);
  - by rank, given at the season's close (3.5): "<tier> Racer" / "<tier> Showoff" for the season's peak tier ("Gold
    Racer"), Champion (the season ended in Champion), Alpha Tester (raced in the alpha season; round K7's looks
    migration also gives it to every account when online CTM ships: HUB.md 76).
- **After a void, a replay or a removal for cheating** (v2; the review's S11): the level follows the XP (it can
  drop); titles and frames are derived again from what remains (one no longer earned goes; Alpha Tester stays);
  Champion numbers follow the replayed ladder. Toasts already shown aren't taken back.
- **Profile cosmetics** (ideas; the art in R5): a banner colour for the profile's header (the hub's six slot colours,
  more at levels 15, 25, 35 ...), a featured record (one of the rider's board runs, on the header), a nameplate
  accent in the hub (the frame's colour around the name on the lobby's roster and the Last match card; hub only,
  never in the race). Rank icons are earned, not chosen: five metal hexagon badges with III / II / I pips and a
  Champion badge.
- Outfits and boards stay the career's (Q-R5).

## 6. The profile

### 6.1 What it shows, and where each part comes from

| Part | Fields | Source |
|---|---|---|
| Header | name, level and frame, title, banner colour, member since, main rider, featured record | hub state (`acc.created`, the prefs: 7.1), `levels`, `race_riders.character` (the most raced character) |
| Ranks | per ladder: tier, division, RP, Champion place, placement, matches, ranked wins, season peak, "ranks among N riders" | `ratings` |
| Seasons | per season and ladder: the final rank and the peak | `ratings` of closed seasons |
| Records | the rider's bests: top 5 by rank, then all (LEADERBOARDS.md 9.4's rows) | `bests` (`bests_json`) |
| Courses | per course and event: races, finished, wins, podiums, best (rank of entries), minutes, last raced | the view `course_stats` (7.1) over `races` / `race_riders`, plus `bests` and `boards` |
| Totals | races, heats, finished, wins, podiums, minutes riding, minutes of Free Ride, courses, the first and last race, the favourite course and event | `race_riders` x `races` x `race_heats`, the new minutes columns (backfilled: 7.1's definition) |
| Recent | the last 10 matches: course, event, format, ranked or not, place of riders, time / score, RP change (place and catch-up), XP (own) | `races`, `race_riders`, `rating_events`, `xp_events` |
| Private (own only) | XP numbers, the last XP lines, cooldowns, owned titles and frames, prefs | `levels`, `xp_events`, `penalties`, `unlocks`, hub state |

**Three kinds of win, named apart** (v2; the review's nit 1): **wins** and **podiums** in the totals and courses are
places 1 and 1-3 among all six riders (AI included), as the results show them; **ranked wins** are first places among
the humans of rated matches; XP's **heat win** is first among 2+ humans in a heat. v1's ranked "top 3" is gone: it was
every match of a 3-human Race and of a 1v1.

### 6.2 The API

Conventions as LEADERBOARDS.md 9.1 (JSON, ISO 8601 UTC, no account or Discord id in any `/v1` reply, the name the
account has now, "Deleted rider", ETags, rate limits). **A rider is addressed by their current rider name** (the
website's `/riders/{name}` rule: case-blind, a deleted account 404, a renamed rider's old name 404): a
`/v1/riders/{id}` would put an account id in a public URL, which 9.1 forbids. The internal API (the website's server)
takes the account id, as today.

**`GET /v1/riders/{name}/profile`** (public; `?season=` picks the season shown; with a token, `you` is set). Another
rider's profile, not hidden:

```json
{
  "rider": {"name": "ExampleRider", "deleted": false, "you": false, "member_since": "2026-12-08T19:02:11Z",
            "title": {"id": "regular", "name": "Regular"}, "frame": "powder", "banner": 2,
            "main_character": 4, "main_character_name": "Zoe", "featured": {"board": "race-ara1", "run_id": 41},
            "hidden": false},
  "level": {"level": 15},
  "ranked": {
    "season": {"id": "alpha", "label": "Alpha", "current": true, "riders": {"race": 3, "showoff": 3}},
    "race": {"state": "ranked", "tier": "diamond", "division": 1, "label": "Diamond I", "rp": 1512,
             "in_division": 100, "champion_place": null, "champion_gate": {"opponents": 2, "of": 8},
             "placement": {"played": 5, "of": 5}, "matches": 31, "wins": 9,
             "peak": {"label": "Diamond I", "rp": 1530, "at": "2026-12-20T21:40:00Z"}},
    "showoff": {"state": "placement", "placement": {"played": 3, "of": 5}, "matches": 3, "wins": 2,
                "tier": null, "division": null, "label": null, "rp": null, "in_division": null,
                "champion_place": null, "champion_gate": null, "peak": null},
    "seasons": [{"id": "alpha", "label": "Alpha", "current": true,
                 "race": {"final": null, "peak": "Diamond I"}, "showoff": {"final": null, "peak": null}}]
  },
  "totals": {"races": 59, "heats": 71, "finished": 52, "wins": 20, "podiums": 41, "ride_minutes": 396,
             "free_ride_minutes": 64, "courses": 14, "first_race_at": "2026-12-10T15:18:12Z",
             "last_race_at": "2026-12-15T22:01:40Z",
             "favourite": {"board": "race-ara1", "title": "Snow Jam", "event": "race"}},
  "records": {"top": [], "total": 11},
  "courses": [{"game": "ssx3", "pack": -1, "location": 0, "code": "ARA1", "title": "Snow Jam", "event": "race",
               "board": "race-ara1", "races": 12, "finished": 11, "wins": 4, "podiums": 9, "minutes": 61.5,
               "best": {"value": 113333, "kind": "time_ms", "rank": 1, "entries": 3, "run_id": 41},
               "last_at": "2026-12-15T21:30:02Z"}],
  "recent": [{"run_key": "race7_37401_20261210-151812", "at": "2026-12-10T15:20:31Z", "title": "Snow Jam",
              "event": "race", "format": "", "ranked": "race", "place": 1, "humans": 3, "riders": 6,
              "value": 113333, "kind": "time_ms", "rp_change": 20, "rp_place": 23, "rp_catch_up": -3}]
}
```

- `records.top`: up to 5 rows of LEADERBOARDS.md 9.4's bests (the same row shape), best rank first.
- `state`: `locked` (below the gate), `placement`, `ranked`, `unranked` (never played this season); the rank's
  fields are null until placed. `champion_gate`: set while the RP is at Champion's but the gate is closed (3.1);
  the label then reads Diamond I. `season.riders`: placed riders per ladder ("ranks among 3 riders" under 10).
- **The level only** (v2; the review's S5): others see `level.level`, never the XP total or the progress in the
  level; exact XP would show, poll by poll, when and how long a rider plays.
- **Hidden** (Q-R6; `rider.hidden`, the rider's choice; v2 widened it): for anyone but the rider, `totals`,
  `courses` and `recent` are null (with them the first and last race, the favourite course, every count and every
  minute). Name, member since, level, frame, title, ranks (with their own matches and wins, which every lobby and
  the ladder show anyway), season history and records stay public: boards are public already.
- **Until the website's choice is imported** (v2; the review's B1): every rider reads as hidden to everyone but
  themselves until the hub has imported web.db's `profile_prefs` (6.5: R4's deployment; the hub's
  `prefs_imported_at`). So R1 can ship before R4 without publishing what "keep my races private" hides today.
- `404 not_found` ("No such rider.") for an unknown or deleted name; a banned rider's profile shows, without ranks.

**`GET /v1/me/profile`** (access token): the same, `you` true, never hidden, plus the level's numbers and the private
part:

```json
  "level": {"level": 15, "xp": 15220, "into_level": 520, "level_xp": 1800,
            "next_unlock": {"level": 20, "kind": "frame", "id": "ice", "name": "Ice"}},
  "private": {"xp_lines": [{"at": "2026-12-15T22:01:40Z", "run_key": "race60_37401_20261215-215502",
                            "reason": "ride", "xp": 110}],
              "cooldowns": {"until": "2026-12-15T22:20:00Z", "why": "left"},
              "owned": {"titles": ["fresh-tracks", "rookie", "regular", "alpha-tester"], "frames": ["powder"],
                        "banners": [0, 1, 2, 3, 4, 5]},
              "prefs": {"hidden": false, "title": "regular", "frame": "powder", "banner": 2, "featured_run": 41}}
```

`recent[].xp` only here. The cooldown covers both ranked queues (3.6).

**`PUT /v1/me/profile/prefs`** `{"hidden": bool, "title": ID, "frame": ID, "banner": N, "featured_run": ID|null}`
(any subset): `200` with the prefs; `400 bad_request` for something not owned or not the rider's run.

**`GET /v1/ranked/{ladder}`** (`race` | `showoff`; public; `?season=`, `limit`, `page`, `around=me`): the ladder,
placed riders by RP (Champion first, numbered; a rider at Champion's RP behind a closed gate is listed as Diamond I):
`{"ladder": "race", "season": {...}, "total": N, "rows": [{"place": 1, "name": "...", "deleted": false, "label":
"Champion", "rp": 1637, "matches": 40, "wins": 21, "you": false}]}`. Banned and deleted accounts are left out.

**race.results** (the game's event, HUB.md 2.6) gains, for every race:
- `"ranked": {"ladder": "race", "season": "alpha", "rated": true}` on a ranked match (`rated` false with `why` when
  3.2 or 3.6 leaves it unrated: "called off", "no-show");
- on each human's row: `"level"` (after the match) and, on a ranked match, `"ladder": {"label": "Gold II", "rp": 742,
  "change": 20, "place": 23, "catch_up": -3, "before": "Gold III", "promoted": true, "demoted": false, "placement":
  {"played": 5, "of": 5}, "placed_now": false}` (`rank`, `best` and `new_best` stay the board's);
- on the receiving rider's own row only: `"xp": {"gained": 382, "lines": [{"why": "ride", "xp": 120}, {"why":
  "finish", "xp": 36}, {"why": "match", "xp": 60}, {"why": "beat", "xp": 36}, {"why": "win", "xp": 30}, {"why":
  "day_first", "xp": 100}], "level": 15, "level_up": true, "into_level": 520, "level_xp": 1800, "unlocked":
  [{"kind": "title", "id": "regular", "name": "Regular"}]}`. The hub sends race.results to each member already, so
  each gets their own.

**The internal API** mirrors them for the website: `GET /i/v1/accounts/{id}/profile?viewer=`, `GET
/i/v1/ranked/{ladder}`, `PUT /i/v1/accounts/{id}/profile-prefs` (the website's `/account` choice, from R4), and the
admin's `POST /i/v1/races/{run_key}/void` (7.5) with `X-Actor` / `X-Reason`. The contract file
(web/contracts/internal-api.json) gains the shapes in R1 / R2.

### 6.3 The results in the game
- **The lobby's Last match card** and Quick Match's Race Over (hublobby.cpp): on your row "+282 XP" (lime) before
  the existing badges; on every human's row of a ranked match a rank chip ("Gold II +20", the change green or red;
  "Placement 3/5"). The card's foot shows your XP bar filling to the new value; the match's detail (Matches, 6.4)
  splits the change into place and catch-up (3.3).
- **Toasts** (PcUiToast) after the card opens: "Level 15", "Title unlocked: Regular", "Promoted: Platinum III",
  "Placed: Gold II". One at a time, most important first.
- The game's own in-race results screen is unchanged (the race module knows nothing of ranks).
- hubfake.cpp gets made-up XP, a level-up and a rank change on your row, as it has the board badges.

### 6.4 The Profile tab in the game (pc/hub, R3)

The tab keeps pc/hub's look (PcUiPanel, PcUiItem rows, the focus box, the prompt bar) and the Records tab's layout:

```
+--------------------------------------------------------------------------------------------------+
| (hex 15)  ExampleRider   Regular                | RACE  [Gold II]  42/100 ====--   Peak Plat III  |
|  Powder   Level 15  ======---  520 / 1,800 XP   | SHOWOFF  Placement 3 / 5                        |
+--------------------------+-----------------------------------------------------------------------+
| > Overview               | the section's content: rows in the Records tab's style                |
|   Courses                |                                                                       |
|   Records                |                                                                       |
|   Matches                |                                                                       |
|   Titles & frames        |  (own profile only)                                                   |
|   Account                |  (own profile only)                                                   |
+--------------------------+-----------------------------------------------------------------------+
```

- **Header:** the hexagon (PcUiHexagon, the frame's colours, the level's number), name, title, the XP bar (on your
  own profile; others see the level only: 6.2); the two rank cards (the badge, the label, the bar in the division, the season peak; "Locked: level 5" or "Placement 3 /
  5"; "Diamond I: Champion at 8 opponents" behind the gate).
- **Overview:** the totals (races, wins, podiums, hours, Free Ride hours, the favourite course and event, the main
  rider), the ranked summary per ladder (matches, ranked wins, the season peak), the featured record.
- **Courses:** a row per course and event with its thumbnail (as the Records picker's), races, wins, best, time;
  Square changes the order (most raced, best rank, most time, name).
- **Records:** the Records tab's "Your bests" view, for this rider.
- **Matches:** the last 10 (place, course, event, the RP change as place and catch-up, your XP); Confirm opens its
  Last match card.
- **Titles & frames:** owned ones selectable (shown at once on the header), locked ones with what earns them.
- **Account:** today's rows (rider name, account, region, Sign out) plus "Hide my stats" (left / right).
- **Anyone's profile:** Square ("Profile") on a rider in the lobby's roster, the Last match card, a Records board's
  row or the Quick Match search's riders (a ranked search shows no names: 3.6) opens the same view as a sheet (no
  Titles & frames, no Account); a hidden rider's Courses and Matches read "ExampleRider keeps their stats private"
  (everyone's do until R4's import: 6.2).
- **The Play tab's Ranked tile** (4.1): the ladder's badge and label, the search's window and how many riders it has
  found (not who), the early start's countdown, the cooldown or the lock.
- **The lobby's roster** shows each rider's level hexagon and, in a ranked match's line-up, their rank badge.

### 6.5 The website (R4)
- **`/riders/{name}`** gains: the header (the level hexagon with its frame, filling today's empty one; the title; the
  main rider; the featured record; the two rank badges with their season peaks), a **Ranked** section (per ladder:
  rank, RP bar, matches / wins, the seasons' table; "ranks among N riders" while the ladder is small), **Records**
  (today's bests: the top 5, then "All"), **Courses** (a table: course with its picture from the shots set, races,
  wins, podiums, best, time; sorted by links, `?sort=`, static SSR as the site is), **Totals**, and **Recent races**
  (today's, plus the ranked change). The hide choice shows as today's "X keeps their races private", widened to
  stats.
- **`/ranked`** (and `/ranked/showoff`): the ladders in the board page's style (WEB.md 6.10): the Champion podium,
  the places, "Around you"; the season chips.
- **`/account`**: today's "keep my races private" becomes "Hide my stats" and moves to the hub (the game needs it).
  **The import** (v2; the review's B1): R4's deployment runs the hub's `--import-profile-prefs PATH` once, reading
  web.db's `profile_prefs` read-only and merging with the hub's own choice so that **any hide wins** (a rider who hid
  on the website, or in the game since R3, stays hidden). From then the website writes the choice through `PUT
  /i/v1/accounts/{id}/profile-prefs` and reads it from the hub. The hub notes `prefs_imported_at`; until it is set,
  every rider reads as hidden to everyone but themselves (6.2), so R1-R3 can ship before R4 without publishing what
  the website hides today.
- The privacy page names the new public facts (level, ranks, records; time played and per-course stats unless
  hidden; the level as a rough measure of hours played: 7.4), and the export gains the XP and rating events.

## 7. Data, backfill, privacy and moderation

### 7.1 The tables (results.db, schema 3; the records' file, lock and transactions)

```sql
ALTER TABLE races ADD COLUMN ranked TEXT;              -- 'race' | 'showoff' | NULL (unranked)
ALTER TABLE races ADD COLUMN season TEXT;              -- the ranked season it counted in (3.5)
ALTER TABLE races ADD COLUMN rated TEXT;               -- 'ok' | 'failed' (the rating's write failed: 7.3) | NULL
ALTER TABLE race_riders ADD COLUMN ride_ms INTEGER;    -- ms the player rode (5.2's line); NULL before 0.9.0
ALTER TABLE race_riders ADD COLUMN bot_ms INTEGER;     -- ms the bot rode (3.2's bot's share)
ALTER TABLE race_riders ADD COLUMN idle_ms INTEGER;    -- ms idle (5.2: no input change, barely moving, 30 s+)
ALTER TABLE race_riders ADD COLUMN left_match INTEGER; -- 1: left (3.2): AUTO at the end, a goodbye or silence not
                                                       --    back, or the bot's share in ranked
ALTER TABLE race_riders ADD COLUMN no_show INTEGER;    -- 1: never connected (3.6): not rated
ALTER TABLE epochs ADD COLUMN season TEXT;             -- the season the epoch counts toward (3.5)
CREATE TABLE seasons (id TEXT PRIMARY KEY, label TEXT NOT NULL, started_at REAL NOT NULL, ended_at REAL,
    carried_from TEXT, params TEXT NOT NULL);           -- params: the model, tau, the mapping, the points, the gate
CREATE TABLE ratings (account_id INTEGER NOT NULL, ladder TEXT NOT NULL, season TEXT NOT NULL,
    mu REAL NOT NULL, sigma REAL NOT NULL, rp INTEGER NOT NULL, placed INTEGER NOT NULL, matches INTEGER NOT NULL,
    wins INTEGER NOT NULL, opponents INTEGER NOT NULL, peak_rp INTEGER, peak_at REAL, last_at REAL,
    PRIMARY KEY (account_id, ladder, season));          -- opponents: distinct rated opponents (Champion's gate)
CREATE TABLE rating_events (id INTEGER PRIMARY KEY AUTOINCREMENT, run_key TEXT NOT NULL, ladder TEXT NOT NULL,
    season TEXT NOT NULL, account_id INTEGER NOT NULL, slot INTEGER NOT NULL, place INTEGER NOT NULL,
    humans INTEGER NOT NULL, outcome TEXT NOT NULL,     -- finished | dnf | left | win | loss | draw
    mu0 REAL, sigma0 REAL, mu1 REAL, sigma1 REAL, rp0 INTEGER, rp1 INTEGER, expected REAL,
    rp_place INTEGER, rp_catch_up INTEGER, at REAL NOT NULL, UNIQUE (run_key, account_id));
CREATE TABLE voids (run_key TEXT NOT NULL, account_id INTEGER NOT NULL DEFAULT 0,   -- 0: the whole match
    kind TEXT NOT NULL,                                 -- 'match' (no rating, no XP) | 'xp' (that rider's XP)
    at REAL NOT NULL, actor TEXT NOT NULL, reason TEXT NOT NULL, undone_at REAL,
    PRIMARY KEY (run_key, account_id, kind));
CREATE TABLE xp_events (id INTEGER PRIMARY KEY AUTOINCREMENT, account_id INTEGER NOT NULL, run_key TEXT,
    heat INTEGER, reason TEXT NOT NULL,                 -- ride, finish, match, beat, win, freeride, day_first,
    xp INTEGER NOT NULL, rules INTEGER NOT NULL,        -- day_win, discovery, rank_up; rules: the table's version
    source TEXT NOT NULL, at REAL NOT NULL,             -- live | backfill
    voided INTEGER NOT NULL DEFAULT 0);                 -- derived from voids (and records removals --with-xp)
CREATE INDEX xp_account ON xp_events (account_id, at);
CREATE TABLE levels (account_id INTEGER PRIMARY KEY, xp INTEGER NOT NULL, level INTEGER NOT NULL,
    updated_at REAL NOT NULL);                          -- a cache: the sum of the account's non-voided xp_events
CREATE TABLE penalties (id INTEGER PRIMARY KEY AUTOINCREMENT, account_id INTEGER NOT NULL, run_key TEXT,
    ladder TEXT NOT NULL, kind TEXT NOT NULL,           -- leave | no_show; the cooldown covers both queues
    rp INTEGER NOT NULL DEFAULT 0, at REAL NOT NULL, until REAL NOT NULL);   -- rp: the no-show's -20 (3.6)
CREATE TABLE unlocks (account_id INTEGER NOT NULL, kind TEXT NOT NULL, id TEXT NOT NULL, at REAL NOT NULL,
    PRIMARY KEY (account_id, kind, id));                -- titles, frames, banners earned (derived: 5.5)
CREATE VIEW course_stats AS SELECT rr.account_id, r.pack, r.location, r.engine, r.event,
    MAX(r.board) AS board, MAX(r.title) AS title, COUNT(*) AS races,
    SUM(rr.finished AND rr.auto = 0) AS finished, SUM(rr.place = 1) AS wins, SUM(rr.place <= 3) AS podiums,
    SUM(COALESCE(rr.ride_ms, CASE WHEN rr.auto = 0 THEN max(0, r.ended_at - r.started_at - 30) * 1000 ELSE 0 END))
        / 60000.0 AS minutes, MAX(r.ended_at) AS last_at
    FROM race_riders rr JOIN races r USING (run_key)
    WHERE rr.account_id IS NOT NULL AND r.outcome IN ('finished', 'ended')
        AND COALESCE(r.board_why, '') NOT LIKE 'a test race%'
    GROUP BY rr.account_id, r.pack, r.location, r.engine, r.event;
```

- **One definition of minutes** (v2; the review's S12), shared by `course_stats`, the totals and the backfill:
  `ride_ms` when the race has it; before 0.9.0's line, the race's length less 30 s of loading for a rider not on
  AUTO at the end, nothing for one on AUTO. Per heat, `race_heats.auto` 1 or -1 (no crossing seen) is AUTO, as the
  boards count it.
- `course_stats` carries the board (v2; the review's nit 13: NULL for Free Ride) and the title; the profile joins
  `boards` for the course's code. Test races are left out (5.2 pays nothing for them either).
- **Derived tables keep no state of their own** (v2; the review's S10): `ratings`, `rating_events`' numbers,
  `xp_events.voided`, `levels` and `unlocks` are recomputed from `races`, `race_riders`, `race_heats`, `runs`,
  `voids` and `penalties`. `voids` and `mod_log` (actor, reason) are the source and the trail.
- The **distinct opponents** for Champion's gate come from the season's `rating_events` (each match's other riders),
  counted in memory at the start; `ratings.opponents` caches the count.
- The **profile's prefs** (hidden, title, frame, banner, featured run) live on the account in the hub's state (they
  are the account's settings, like the riders list), not in results.db; the state also notes `prefs_imported_at`
  (6.5).
- **Writes:** the XP and the rating at a race's end in `record_results`, in the records' transaction, before
  race.results (as the badges); `levels`, `unlocks` and `penalties` in the same transaction. A failed write is logged
  and never stops a race or its results (the records' rule); a failed rating write marks `races.rated` 'failed'
  (7.3).

### 7.2 The backfill (a one-off migration, Q-R4)
- At the first start of a 0.9.0 hub on a schema-2 file: the ALTERs and the new tables, then XP for every race in
  `started_at` order whose outcome is finished or ended, **except test races** (`board_why` "a test race
  (--test-force-event)": v2; the review's S12), with 5.1's table (`rules` 1, `source` backfill):
  - minutes: 7.1's one definition (no idle data before 0.9.0); heats: `race_heats` (finish, places among the humans,
    AUTO 1 or -1);
  - the day bonuses by the 10:00 UTC day;
  - **discovery from the races, not the runs** (v2): an account's first finished heat on a board (`races.board`),
    once per board for ever. `runs` would pay unevenly: Showoff has runs only since round LE and Track Packs since
    TO;
  - **no rank-up XP** in the backfill: the boards' history isn't the same for every event;
  - levels and unlocks from the sums; no ratings (ranks aren't backfilled: everyone places).
- Skipped when backfill events exist (idempotent). The hub logs the counts per account (ids, not names).
- `--xp-rebuild [--dry-run]` (ops) recomputes every event from the tables, each with the rules version it was earned
  under, applies `voids`, and prints each account's change first: for a fix to the backfill or a rule's code, not for
  a new XP table. **A new XP table applies forward only** (old events keep their amounts and their `rules`), so
  nobody's level drops because a rule changed.
- R1 tests it on a private copy of the box's results.db, never in git or a patch (it holds names).

### 7.3 Recomputing ratings
- **The inputs, all stored** (v2; the review's S10): the season's rated matches (`races.ranked`, `races.season`,
  `rated` 'ok'; the 'failed' ones only with `--include-failed`, on purpose), their riders' places and flags
  (`race_riders`: finished, dnf, auto, left_match, no_show, bot_ms; `race_heats` for Showoff), `voids` (kind
  'match'), `penalties` (the no-shows' RP, in their matches' place in the order), the season's `params`, and its start
  (the soft reset of `carried_from`'s ratings as they stood at that season's close).
- **The order:** `ended_at`, then `run_key`. Races that overlap share no rated rider (a rider is in one race at a
  time), so the tiebreak only makes the order total.
- **The output:** `ratings` and the numeric columns of `rating_events` (mu, sigma, rp, expected, rp_place,
  rp_catch_up) are rewritten; nothing else. A replay of unchanged inputs gives the live numbers (R2's test).
- **Deleted accounts:** deletion keeps a rider's races (their rows read "Deleted rider"; LEADERBOARDS.md 8) and
  their account id in `race_riders` (hub_stub's `account_delete` touches no records), so a replay rebuilds a deleted
  rider's rating in memory, for their opponents' sake, and never writes it back. R1's deletion must keep it that way:
  ids nulled on deletion would quietly change everyone else's rating at the next replay.
- `--ranked-replay SEASON [--model bt|pl] [--include-failed] [--dry-run]` prints each rider's before / after, and
  runs **on the box** only: Python's floats repeat run to run on one machine, but libm may differ in the last bit
  between machines.

### 7.4 Privacy (Q-R6)
- Public, as the boards: the rider name, member since, level (the number only), frame, title, ranks (with their
  matches and wins), season history, records. The level is a rough public measure of hours played (5.3); that is
  part of what a level is (Q-R3), and the privacy page says so.
- Public unless the rider hides them ("Hide my stats", in the game and on the website): totals (time played, counts,
  the first and last race, the favourite course), per-course stats, recent matches (6.2). Others in a race still see
  the rider's rank and level in the lobby and on the results.
- Hidden for everyone but the rider until web.db's choice is imported (6.5; the review's B1).
- Never: account or Discord ids; XP numbers, XP lines and cooldowns (own only).
- The account's export gains its XP events, rating events and unlocks. Deleting an account deletes its ratings, XP,
  levels, unlocks and prefs; its races and runs stay as "Deleted rider" (the user's rule of 2026-12-10), and nobody
  else's rating changes (7.3).

### 7.5 Moderation
- **Removing a board run** (today's tool) changes no rating. It changes no XP either, unless the removal is for
  cheating: `records remove ... --with-xp` (v2; the review's S11) also voids that run's discovery and rank-up XP and
  derives the rider's titles again ("Record Holder" goes if no other #1 holds it).
- **Voiding a match** (new; admin socket `ranked void RUN_KEY REASON`, the internal API's `void`; a `voids` row,
  actor and reason in `mod_log`): no rating and no XP for anyone in it (or `--account N` for one rider's XP only),
  then a replay of that ladder's season (7.3) so later changes follow, and the riders' levels and unlocks derived
  again (5.5: a level can drop; toasts already shown stay shown). Undo: `ranked unvoid` (`undone_at`).
- **Banning** an account takes it off the ladders (not shown, not matched); its matches stand for the others unless
  an admin voids them (`ranked void-account WHO SEASON`, a replay). Unbanning brings it back as it was.
- `ranked repeats [N]` lists groups that finished in the same order N times in a row (default 8; 3.6).
- Nothing edits a level, an XP amount or a rating by hand.

## 8. Steps toward 0.9.0

| Step | What | Size | Tests |
|---|---|---|---|
| **R1** the hub: levels and profiles (**built**, round R1: section 12) | pc/net's per-slot ride / bot / idle line (logging only; idle = no input change and barely moving); schema 3; the XP table (v2), anti-AFK, the 10:00 UTC day, backfill, `--xp-rebuild`; unlocks; the profile API (`/v1/riders/{name}/profile`, `/v1/me/profile`, prefs) and the internal mirror; **every rider hidden to others until the prefs import**, and the import itself (`--import-profile-prefs`, run in R4's deployment); race.results' `level` / `xp` | M: ~1,000 lines of hub_stub.py, ~60 of pc/net | `hub_stub.py --self-test`: each XP reason from made-up server logs (rank-up once a day, Free Ride's daily cap), every anti-AFK case (a held tuck is not idle), the backfill on a fixture file (test races out, discovery from races; idempotent), the API's shapes, hidden stats (every hidden field null), no XP numbers in another rider's profile, **a private rider in a fixture web.db hidden from the first start, and everyone hidden before the import**, the import's merge (any hide wins), no account id in any `/v1` reply; the determinism audit and net_selftest for the log line; the backfill on a private copy of the box's file (counts only in the report) |
| **R2** the hub: ranked (**built**, round R2: section 13) | the rating (ranked_sim.py's `rate`, with its self-test values), ladders, placement, Champion's gate, seasons with their own ids (`--ranked-season`, `?season=`), the ranked queue (pairwise windows, the split, start rules, early start, counts not names, cooldowns on both queues, pools), the bot's share, the no-show rule with the race server's minimum humans and call-off (~40 lines of pc/net), race.results' `ranked` / `ladder` with place and catch-up, `/v1/ranked/{ladder}`, `voids`, void / replay, `ranked repeats` | L: ~1,300 lines + ~700 of tests | the self-test's openskill, hand and independent values; queue cases (windows widening, pairwise, 7 humans split 4 + 3, 6 at once, 3 after 60 s, the early start, 2 never, a cooldown on the other ladder, the pool's exclusions, Showoff's rematch cap); the bot's share (29 s and 31 s); a no-show in a 4-human Race (runs, 3 rated, the no-show's cooldown and -20) and in a 3-human Race and a Showoff (called off, the others re-queued); Champion's gate in a 3-rider ladder; a made-up season through hub_bots.py on loopback; a replay equal to the live ratings, a void that survives a replay, a deleted rider's opponents unchanged by a replay |
| **R3** the game (**built**, round R3: section 14) | the Profile tab and others' profile sheet, the Ranked tile (counts, not names), the results' XP / rank lines (place and catch-up) and toasts, the roster's hexagons and badges, hubfake's data | L: ~1,500 lines of pc/hub | hub_check.sh's new checks (the Ranked tile, a ranked match's results, the profile reads, a hidden rider), frame dumps of each screen with the fake and on loopback, the usual gates |
| **R4** the website (**built**, round R4: section 15) | `/riders/{name}`'s new parts, `/ranked`, the hide choice through the hub and the one-off import in the deployment, the privacy text, the contract | M | `web/build.sh ci`: component tests per part (hidden, placement, locked, Champion, the gate, a small ladder's note), e2e for the profile and the ladder, axe clean |
| **R5** polish | rank icons, frames and the title list (our own art: ART.md), the dress rehearsal on the box (the real backfill, a ranked evening with the testers), 0.9.0's notes | M | the rehearsal's checklist (ALPHA.md (private notes) style) |

R1 can ship alone as a 0.8.x (levels and profiles without ranks): with every rider hidden to others until R4's
import, it publishes nothing the website hides today (the review's B1). Round RR reviewed sections 3 and 4 before R2,
as v1 asked.

## 9. Not in 0.9.0 (unless the user wants it)

Parties of 3 or more in ranked, and duos in ranked Showoff (a duo in ranked Race is in: 3.6); achievements beyond
titles; a replay viewer; rank decay; demotion shields; region matchmaking (one box today); season rewards beyond the
profile's season history and the "<tier> Racer" titles; a course vote in the ranked queue; Track Packs in the ranked
pool for the alpha season (Q-R10); per-event Showoff ladders (4.2).

## 10. Questions for the user

**Answered (the user, 2026-12-15):**
- **Q-R1: metals** (v0's option B): Bronze, Silver, Gold, Platinum, Diamond, three divisions each, then a top tier
  (its name still open; Champion as the working name).
- **Q-R2: yes, from 3 humans:** a ranked Race starts once 3 or more humans are matched (after a short search), AI
  fill to 6 and are never rated; rank points scale with the number of humans.
- **Q-R3: the level opens ranked (at a level), profile cosmetics and titles.** Not an online wardrobe.
- **Q-R4: backfill** levels and stats from the alpha's race history; ranks are not backfilled (placements for all).
- **Q-R5** follows from Q-R3: outfits and boards stay the career's.
- **Q-R2b (2026-12-15): option b:** 3 humans kept for ranked Race; the alpha season's ranked gate at **level 5**
  (back to 10 for the first public season); 4.1's early start (15 s once every eligible online rider is queued).
- **Q-R10: no Track Packs courses in the alpha season's ranked pool** (SSX 3's 8 race courses; revisit for the first
  public season).
- **Q-R12: solo online races earn half-rate XP, no place bonuses.**
- **Q-R7: one run per ranked Race, one event per ranked Showoff.**
- **Q-R3b** follows from Q-R2b: ranked opens at level 5 in the alpha season, level 10 from the first public season.
- **Q-R14 (2026-12-15): Champion's gate kept** (8 distinct rated opponents and 20 matches in the season; Diamond I
  the top in today's alpha). The user also said to start building: R1 first.
- **Q-R16 (2026-12-16): yes:** 30 s with no input change and the pad neutral counts as idle at any speed (a held tuck
  is not neutral: still riding); the old rule (the same input and under 200 units/s) stays too. Built in round R2.
- **Duos in ranked Race (2026-12-16, the user's answer to SOCIAL.md Q-S1):** ranked Showoff stays solo; a duo may
  queue for ranked Race when the two are close enough in rank, and a ranked Race with a duo needs at least 4 humans
  (also when counting who is left after a no-show). Built in round R2 as the queue's group entry.

**Open** (the defaults in brackets, used unless the user says otherwise):

- **Q-R1b** The top tier's name [Champion].
- **Q-R6** Time played and per-course stats public, with a "hide my stats" choice [public, with the choice: 7.4;
  v2 widened what the choice hides and keeps XP numbers private for everyone: 6.2].
- **Q-R8** Season length [one alpha season, to 1.0].
- **Q-R9** The rating model [Bradley-Terry full pair, the same paper's: one scale for every lobby size and both
  ladders, and the paper's best on hard pairs. Plackett-Luce tracks as well or better at an equal scale and learns a
  30-rider ladder faster, but its scale grows 1.39x from 3-human to 6-human lobbies, so the mapping would have to
  follow the lobby size (3.2, 11.2)].
- **Q-R11** A Showoff rider on AUTO at the end loses the rating even when the game's frozen score wins [yes].
- **Q-R13** The titles' and frames' words (5.5) [as listed].
- **Q-R15** (new in v2) A no-show in ranked: never rated, the leave cooldown and -20 RP; a Race with 3 humans left
  still runs, otherwise the match is called off [as 3.6].

## 11. The simulation (ranked_sim.py; `all --reps 40 --seeds 3`)

`ssx3/tools/online/ranked_sim.py` (standard library only) carries the rating maths and its self-test (openskill.py's
README 2v2 numbers to 12 digits; the 1v1 by hand; ties; zero sums; a 4-rider Bradley-Terry vector with a tie from
round RR's independent transcription of Algorithm 1; Champion's gate), a world of simulated riders, and these tables.
**Run time:** `all --reps 40` takes about 50 s a seed on the dev PC (Python 3.12), so these tables took about two
and a half minutes; round RR timed v1's single seed at 72 s on its machine (v1 said "about 20 s"), so allow three
times as long on a slower one.

Riders have a true skill (mean 25, spread beta unless said); a match's order is skill plus Normal(0, beta) noise per
rider, with 3 % DNFs and 1 % leavers (tied last); riders are online 60 % of the time and are grouped by hidden rating
with some mixing. **The queue itself isn't modelled** (its windows, the 60 s fill, the early start, the rematch cap:
the review's nit 7), and every rider has one trick skill for the three Showoff events (nit 8). "Division error": the
shown division against the division a rider's true skill converges to (fitted per model and lobby size), so 0 is
exact and 3 is a whole tier.

**Every number is the mean over seeds 1-3** (40 repetitions each), then **+- half their range** when the seeds
differ (v2; the review's S7): a difference between two rows smaller than that is noise. Rows that compare variants
(models, placements, resets, the points' constants, tau) see the same simulated riders. Every table uses v2's
parameters unless its row says otherwise. The tables are the simulation's output, pasted. **Round RP2 (23.4):** with
the halves rule `all` moves 11.5's sweep beyond its noise (the chosen row's top offset +20 -> +30, sign flips 0 %)
and a few cells elsewhere at or within it; 11.1-11.8 keep round RP's rule's tables, and 23.4 has what moved.

### 11.1 The visible points' worked examples
In 3.3 (deterministic: no seeds).

### 11.2 The model: the rating's scale by lobby size, and tracking at an equal scale
k: the converged hidden mean's slope on true skill. One division is 2.5 points of mu, so k sets how far apart the
same riders' ranks sit; a k that moves with the lobby's size moves everyone's rank as lobbies grow.

| Model | k at 2 (1v1) | k at 3 | k at 4 | k at 6 | 6 vs 3 |
|---|---|---|---|---|---|
| Plackett-Luce | 2.08 | 2.46 | 2.72 | 3.41 | 1.39x |
| Bradley-Terry (full pairs) | 2.08 | 2.00 | 1.90 | 1.98 | 0.99x |

Tracking on the shared mapping (v1's comparison) and with Plackett-Luce's mapping narrowed to Bradley-Terry's scale
(the review's S1; 40 x kBT / kPL RP per point of mu, Gold II's middle kept at mu 25), plus Bradley-Terry with the
paper's smaller gamma_q (1/k, its Table 3):

| Riders | Humans | model and mapping | error at 20 | error at 80 | within 1 at 80 | rank corr. at 80 |
|---|---|---|---|---|---|---|
| 3 | 3 | Bradley-Terry | 0.88 +-0.08 | 0.55 +-0.08 | 94% +-1 | 0.85 +-0.04 |
| 3 | 3 | Bradley-Terry, gamma_q = 1/k (the paper's Table 3) | 1.11 +-0.09 | 0.62 +-0.10 | 92% +-2 | 0.86 +-0.06 |
| 3 | 3 | Plackett-Luce, the same mapping | 0.89 +-0.08 | 0.68 +-0.10 | 90% +-5 | 0.87 +-0.04 |
| 3 | 3 | Plackett-Luce, mapping x0.82 (the same k) | 0.74 +-0.08 | 0.59 +-0.04 | 94% +-3 | 0.88 +-0.06 |
| 6 | 3-6 | Bradley-Terry | 1.04 +-0.04 | 0.59 +-0.03 | 94% +-0 | 0.91 +-0.03 |
| 6 | 3-6 | Bradley-Terry, gamma_q = 1/k (the paper's Table 3) | 1.44 +-0.04 | 0.72 +-0.04 | 89% +-1 | 0.91 +-0.04 |
| 6 | 3-6 | Plackett-Luce, the same mapping | 1.18 +-0.05 | 0.77 +-0.04 | 85% +-3 | 0.90 +-0.03 |
| 6 | 3-6 | Plackett-Luce, mapping x0.65 (the same k) | 0.85 | 0.58 +-0.04 | 95% +-0 | 0.90 +-0.03 |
| 12 | 3-6 | Bradley-Terry | 1.24 +-0.06 | 0.65 +-0.05 | 92% +-2 | 0.95 +-0.01 |
| 12 | 3-6 | Bradley-Terry, gamma_q = 1/k (the paper's Table 3) | 1.75 +-0.07 | 0.91 +-0.02 | 79% +-1 | 0.94 +-0.01 |
| 12 | 3-6 | Plackett-Luce, the same mapping | 1.20 +-0.01 | 0.78 +-0.03 | 85% +-1 | 0.95 +-0.00 |
| 12 | 3-6 | Plackett-Luce, mapping x0.65 (the same k) | 0.85 +-0.03 | 0.61 +-0.02 | 93% +-2 | 0.95 +-0.00 |
| 30 | 3-6 | Bradley-Terry | 1.62 +-0.02 | 1.00 +-0.03 | 75% +-1 | 0.97 +-0.00 |
| 30 | 3-6 | Bradley-Terry, gamma_q = 1/k (the paper's Table 3) | 2.35 +-0.05 | 2.08 +-0.08 | 37% +-3 | 0.96 +-0.00 |
| 30 | 3-6 | Plackett-Luce, the same mapping | 1.24 +-0.02 | 0.85 +-0.02 | 79% +-0 | 0.97 +-0.00 |
| 30 | 3-6 | Plackett-Luce, mapping x0.65 (the same k) | 0.89 +-0.02 | 0.69 +-0.01 | 90% +-1 | 0.97 +-0.00 |

- At an equal scale Plackett-Luce tracks as well (3-12 riders) or better (30 riders, and everywhere after 20
  matches); v1's "Bradley-Terry tracks as well or better" was the shared mapping's doing. The case for Bradley-Terry
  is its scale (3.2).
- gamma_q = 1/k keeps sigma higher but tracks worse at every size, so the simulation doesn't support it as the
  fix for a large ladder.

### 11.3 Tracking and placement (Bradley-Terry, v2)

| Riders | Humans per match | after 5 | after 10 | after 20 | after 40 | after 80 | within 1 at 20 | within 1 at 80 | rank corr. at 80 | hidden alone at 20 / 80 |
|---|---|---|---|---|---|---|---|---|---|---|
| 3 | 3 | 1.75 +-0.08 | 1.26 +-0.09 | 0.97 +-0.01 | 0.75 +-0.06 | 0.62 +-0.04 | 75% +-4 | 94% +-2 | 0.91 +-0.03 | 1.07 +-0.02 / 0.63 +-0.04 |
| 6 | 3-6 | 1.99 +-0.08 | 1.55 +-0.09 | 1.05 +-0.00 | 0.75 +-0.01 | 0.58 +-0.09 | 73% +-1 | 94% +-2 | 0.91 +-0.01 | 1.16 +-0.07 / 0.62 +-0.06 |
| 12 | 3-6 | 1.97 +-0.01 | 1.54 +-0.06 | 1.15 +-0.06 | 0.85 +-0.03 | 0.61 +-0.03 | 68% +-6 | 92% +-2 | 0.94 +-0.00 | 1.20 +-0.05 / 0.64 +-0.02 |
| 30 | 3-6 | 2.07 +-0.02 | 1.80 +-0.01 | 1.62 +-0.03 | 1.40 +-0.05 | 1.03 +-0.03 | 50% +-1 | 73% +-3 | 0.97 +-0.00 | 1.71 +-0.01 / 1.02 +-0.04 |
| 30 | 3 | 2.01 +-0.04 | 1.47 +-0.01 | 1.16 +-0.05 | 1.06 +-0.02 | 0.86 +-0.02 | 69% +-1 | 82% +-1 | 0.97 +-0.00 | 1.30 +-0.03 / 0.87 +-0.02 |
| 30 | 4 | 2.00 +-0.01 | 1.57 +-0.02 | 1.38 +-0.05 | 1.24 +-0.04 | 0.96 +-0.03 | 59% +-2 | 77% +-1 | 0.97 +-0.00 | 1.49 +-0.05 / 0.95 +-0.04 |
| 30 | 6 | 2.13 +-0.04 | 1.78 +-0.05 | 1.46 +-0.02 | 1.14 +-0.01 | 0.92 +-0.02 | 56% +-1 | 78% +-0 | 0.97 +-0.00 | 1.51 +-0.02 / 0.90 +-0.02 |
| 2 | 1v1 (Showoff) | 1.65 +-0.04 | 1.09 +-0.12 | 0.83 +-0.16 | 0.75 +-0.16 | 0.70 +-0.15 | 82% +-8 | 86% +-4 | - | 0.98 +-0.16 / 0.65 +-0.15 |
| 6 | 1v1 (Showoff) | 2.04 +-0.07 | 1.50 +-0.04 | 1.11 +-0.04 | 0.97 +-0.06 | 0.79 +-0.05 | 70% +-1 | 85% +-3 | 0.91 +-0.01 | 1.25 +-0.06 / 0.80 +-0.07 |
| 30 | 1v1 (Showoff) | 2.25 +-0.03 | 1.69 +-0.04 | 1.18 +-0.04 | 1.02 +-0.02 | 0.89 +-0.03 | 68% +-2 | 80% +-2 | 0.96 +-0.00 | 1.26 +-0.02 / 0.88 +-0.02 |

- "After 5" is the placement's moment (placed low on purpose, 3.4). "Hidden alone": the hidden rating's own
  division; the visible points add little error of their own after placement.
- **Few humans per match:** 3-human lobbies converge no slower than 6-human ones in this model (0.86 against 0.92 at
  80 matches for 30 riders): the pairs in a bigger lobby carry overlapping information.

Learners (half the riders start two spreads lower and close half the gap every 30 of their matches; 12 riders, 3-6
humans):

| Riders | Humans | tau | after 20 | after 40 | after 80 | within 1 at 80 |
|---|---|---|---|---|---|---|
| 12 | 3-6 | 0.083 | 1.25 +-0.03 | 1.09 +-0.08 | 0.78 +-0.05 | 85% +-1 |
| 12 | 3-6 | 0.200 | 1.20 +-0.05 | 1.04 +-0.09 | 0.77 +-0.02 | 86% +-1 |
| 12 | 3-6 | 0.400 | 1.12 +-0.05 | 0.99 +-0.08 | 0.77 +-0.04 | 86% +-2 |

Placement (12 riders with 3-6 humans, and 30 riders in 1v1):

| Placement matches | Placed at | Riders | Humans | mean error | exact | within 1 | 2+ too high | 2+ too low |
|---|---|---|---|---|---|---|---|---|
| 3 | mu - 1 sigma | 12 | 3-6 | 2.73 +-0.01 | 11% +-2 | 32% +-2 | 12% +-1 | 31% |
| 3 | mu - 1 sigma | 30 | 1v1 | 3.38 +-0.07 | 8% +-1 | 25% +-2 | 10% +-0 | 41% +-1 |
| 5 | mu | 12 | 3-6 | 1.86 +-0.02 | 17% +-1 | 48% +-1 | 20% +-2 | 22% +-0 |
| 5 | mu | 30 | 1v1 | 1.96 +-0.02 | 16% +-1 | 46% +-1 | 21% +-1 | 22% +-1 |
| 5 | mu - 0.5 sigma | 12 | 3-6 | 2.04 +-0.03 | 15% +-1 | 45% +-2 | 16% +-1 | 27% +-1 |
| 5 | mu - 0.5 sigma | 30 | 1v1 | 2.28 +-0.04 | 14% +-2 | 40% +-1 | 15% +-0 | 31% +-1 |
| 5 | mu - 1 sigma | 12 | 3-6 | 2.43 +-0.03 | 12% +-0 | 36% +-2 | 12% +-0 | 34% +-1 |
| 5 | mu - 1 sigma | 30 | 1v1 | 3.14 +-0.03 | 9% +-1 | 25% +-1 | 8% +-0 | 44% +-2 |
| 10 | mu - 1 sigma | 12 | 3-6 | 2.00 +-0.01 | 16% +-0 | 44% +-2 | 9% +-0 | 41% +-1 |
| 10 | mu - 1 sigma | 30 | 1v1 | 2.62 +-0.09 | 11% +-1 | 31% +-2 | 4% +-0 | 55% +-2 |

(The last two columns are measured a couple of matches after placement.)

### 11.4 A season: inflation, deflation, the tiers, Champion's gate, the soft reset

Fixed true skills; the mean RP of the placed riders over the season:

| Riders | Humans | mean RP at 10 | at 40 | at 80 | at 150 | drift 40 -> 150 | mean mu drift | tiers at the end (B / S / G / P / D / C) |
|---|---|---|---|---|---|---|---|---|
| 3 | 3 | 695 +-1 | 750 +-0 | 751 +-1 | 749 +-2 | -1 +-2 | -0.04 +-0.05 | 4% +-1 / 23% +-3 / 45% +-1 / 24% +-0 / 4% +-1 / 0% +-0 |
| 12 | 3-6 | 708 +-2 | 745 +-3 | 741 +-3 | 738 +-2 | -6 +-1 | -0.30 +-0.08 | 6% +-1 / 27% +-1 / 37% +-3 / 23% +-2 / 6% +-1 / 1% +-0 |
| 30 | 3-6 | 718 +-7 | 755 +-7 | 749 +-7 | 745 +-9 | -10 +-3 | -0.17 +-0.17 | 10% +-0 / 26% +-1 / 31% +-1 / 23% +-1 / 9% +-1 / 1% +-0 |
| 30 (+15 at half) | 3-6 | 718 +-2 | 753 +-1 | 746 +-2 | 743 +-4 | -9 +-3 | -0.25 +-0.05 | 13% +-1 / 24% +-1 / 28% +-1 / 22% +-0 / 10% +-1 / 2% +-0 |
| 30 | 1v1 | 695 +-1 | 753 +-1 | 755 +-1 | 754 +-0 | +0 +-1 | +0.00 +-0.01 | 13% +-1 / 23% +-1 / 28% +-0 / 24% +-1 / 9% +-1 / 3% +-0 |
| 30 (spread 0.5 beta) | 3-6 | 709 +-3 | 738 +-1 | 734 +-1 | 731 +-6 | -6 +-5 | -0.48 +-0.04 | 1% +-0 / 25% +-1 / 54% +-1 / 20% +-1 / 0% +-0 / 0% |
| 30 (spread 2 beta) | 3-6 | 725 +-1 | 783 +-1 | 781 +-1 | 778 +-3 | -5 +-3 | +0.01 +-0.03 | 23% +-1 / 17% +-1 / 19% +-1 / 17% +-1 / 13% +-1 / 11% +-0 |

No inflation or deflation worth the name (about a tenth of a division over 110 matches at most, new riders joining
or not). How the tiers fill depends on how far apart the riders really are (the spread rows): the mapping (3.1) may
be re-tuned at a season's start from the season's ratings.

Champion's gate (3.1) in the same seasons:

| Riders | Humans | match at which a rider has met 8 opponents (median) | riders who never do | Champion at the end, no gate | Champion at the end, with the gate |
|---|---|---|---|---|---|
| 3 | 3 | - | 100% | 0.3% +-0.4 | 0.0% |
| 12 | 3-6 | 3 +-0 | 0% | 0.8% +-0.3 | 0.8% +-0.3 |
| 30 | 3-6 | 2 | 0% | 1.4% +-0.2 | 1.4% +-0.2 |
| 30 (+15 at half) | 3-6 | 2 | 0% | 2.4% +-0.2 | 2.4% +-0.2 |
| 30 | 1v1 | 9 | 0% | 2.9% +-0.1 | 2.9% +-0.1 |
| 30 (spread 0.5 beta) | 3-6 | 2 | 0% | 0.0% | 0.0% |
| 30 (spread 2 beta) | 3-6 | 2 | 0% | 10.5% +-0.5 | 10.5% +-0.5 |

The gate never changes who is Champion at the end in a ladder of 12 or 30 riders (they meet 8 opponents within their
first 2-9 matches); in a three-rider ladder it keeps everyone out (0.3 % of riders end there without it, with honest
play).

The soft reset (12 riders, 3-6 humans; 80 matches, the reset toward the ladder's mean mu, 3 placement matches, 12
matches in all):

| Reset | division error at season 2's placement | within 1 | mean RP before -> after placement |
|---|---|---|---|
| none (carry the rank) | 0.60 +-0.05 | 93% +-0 | 741 +-3 -> 741 +-3 |
| keep 75%, sigma >= 4 (v1, v2) | 0.85 +-0.03 | 83% +-2 | 741 +-3 -> 723 +-3 |
| keep 50%, sigma >= 5 | 0.96 +-0.03 | 77% +-2 | 741 +-3 -> 722 +-3 |
| full (a new rider) | 1.49 +-0.03 | 57% +-1 | 741 +-3 -> 711 +-1 |

### 11.5 The points formula and tau

12 riders, 3-6 humans, 90 matches each, the same simulated riders in every row. "Jitter": the sd of RP minus the
rating's target over the last 40 matches; "top offset": the best quarter's mean RP minus target; "small wins": sole
first places worth under +8; "sign flips": placed results that gain for a place below the middle or lose for one
above it.

| lam | alpha | W(3) / W(6) | error at 20 | error at 80 | jitter (RP) | top offset | small wins | sign flips |
|---|---|---|---|---|---|---|---|---|
| 0 | 0.15 | 20 / 26 | 1.40 +-0.01 | 0.74 +-0.04 | 20 +-0 | +61 +-2 | 6% +-0 | 7.0% +-0.2 |
| 0.5 | 0.15 | 20 / 26 | 1.30 +-0.01 | 0.66 +-0.03 | 16 +-0 | +34 +-2 | 7% +-0 | 8.6% +-0.2 |
| 0.75 | 0.05 | 20 / 26 | 1.37 +-0.05 | 0.65 +-0.03 | 24 +-0 | +50 +-2 | 6% +-0 | 8.8% +-0.2 |
| 0.75 | 0.1 | 20 / 26 | 1.27 +-0.01 | 0.63 +-0.02 | 18 +-0 | +30 +-1 | 8% +-0 | 9.5% +-0.2 |
| **0.75** | **0.15** | 20 / 26 | 1.26 +-0.01 | 0.65 +-0.03 | 15 +-0 | +20 +-2 | 8% +-1 | 9.9% +-0.2 |
| 0.75 | 0.2 | 20 / 26 | 1.27 +-0.01 | 0.66 +-0.03 | 12 +-0 | +15 +-2 | 8% +-1 | 10.0% +-0.2 |
| 1 | 0.15 | 20 / 26 | 1.22 +-0.01 | 0.64 +-0.03 | 14 +-0 | +7 +-2 | 10% +-0 | 11.1% +-0.2 |
| 0.75 | 0.15 | 20 / 20 | 1.26 +-0.01 | 0.64 +-0.02 | 18 +-0 | +19 +-2 | 10% +-0 | 10.2% +-0.3 |
| 0.75 | 0.15 | 19 / 28 | 1.26 +-0.01 | 0.66 +-0.03 | 14 +-0 | +20 +-2 | 8% +-1 | 9.8% +-0.2 |

| tau | sigma after 20 | after 80 | after 150 | error at 80 (fixed skills) | error at 80 (learners) |
|---|---|---|---|---|---|
| 0.083 | 3.04 +-0.01 | 1.68 +-0.00 | 1.37 +-0.00 | 0.61 +-0.05 | 0.77 +-0.03 |
| 0.200 | 3.08 +-0.01 | 1.90 +-0.01 | 1.75 +-0.00 | 0.61 +-0.03 | 0.75 +-0.06 |
| 0.400 | 3.21 +-0.01 | 2.39 +-0.01 | 2.36 +-0.00 | 0.71 +-0.03 | 0.76 +-0.05 |

**Beyond the noise:** lam 0.75 against 0.5 (the top offset +20 against +34, +-2; error at 20 matches 1.26 against
1.30, +-0.01); alpha 0.05 is worse early and jittery; tau 0.4 is worse with fixed skills. **Judgment calls inside
the noise** (error at 80 within +-0.03-0.06): alpha 0.1 / 0.15 / 0.2 (chosen for the jitter and offset between
them), tau 0.083 / 0.2 (chosen to keep late improvers moving), W(n)'s slope, the placement's mu - 0.5 sigma (3.4;
chosen for fewer riders placed too high) and the soft reset's 75 % (some reset is a season's point).

### 11.6 Today's alpha: three riders on the ladders

Made-up true skills one spread apart (+1, 0, -1; nothing here knows who is better, and these letters aren't 5.4's
riders); every ranked Race all three (+ 3 AI); a Showoff two of them at random. Medians of 200 runs a seed:

| Ladder | Rider | after 5 (placed) | after 10 | after 20 | after 40 | after 80 |
|---|---|---|---|---|---|---|
| Race | +1 | Platinum III (982) +-13 | Platinum II (1077) +-5 | Platinum I (1158) +-10 | Platinum I (1136) +-9 | Platinum II (1085) +-4 |
| Race | 0 | Gold III (610) +-12 | Gold III (688) +-10 | Gold II (743) +-10 | Gold II (741) +-4 | Gold II (749) +-6 |
| Race | -1 | Bronze I (268) +-25 | Silver III (306) +-14 | Silver III (316) +-3 | Silver III (370) +-12 | Silver II (417) +-2 |
| Showoff | +1 | Gold I (844) +-4 | Platinum III (995) +-8 | Platinum I (1124) +-10 | Platinum I (1166) +-4 | Platinum I (1121) +-16 |
| Showoff | 0 | Silver I (594) +-23 | Gold III (680) +-10 | Gold II (731) +-2 | Gold II (750) +-4 | Gold II (755) +-9 |
| Showoff | -1 | Silver III (370) +-10 | Silver III (367) +-17 | Silver III (351) +-3 | Silver III (337) +-6 | Silver III (384) +-23 |

Small ladders' extremes (the review's S2): A's true skill some spreads above B's, C half a spread below B; or B and C
letting A win every match. The last column is what the rank shows with Champion's gate:

| Ladder | Scenario | A wins | A's RP at 20 / 40 / 80 | runs where A passes 1500 RP by match 80 | at match (median) | A's rank shown at 80 |
|---|---|---|---|---|---|---|
| Race | honest, A 1 spread above | 68% +-0 | 1102 +-6 / 1059 +-7 / 1014 +-6 | 1% +-1 | 22 +-4 | Platinum II (1014) +-6 |
| Race | honest, A 2 spreads above | 87% +-0 | 1336 +-2 / 1345 +-10 / 1279 +-7 | 32% +-3 | 24 +-1 | Diamond III (1279) +-7 |
| Race | honest, A 3 spreads above | 94% +-0 | 1422 +-9 / 1507 +-9 / 1514 +-6 | 81% +-2 | 23 | Diamond I (1499) |
| Race | B and C let A win | 100% | 1545 / 1686 / 1834 | 100% | 18 | Diamond I (1499) |
| Showoff | honest, A 2 spreads above | 90% +-0 | 1242 +-3 / 1352 +-7 / 1345 +-6 | 26% +-6 | 40 +-2 | Diamond II (1345) +-6 |
| Showoff | B and C let A win | 100% | 1394 / 1578 / 1748 | 100% | 29 | Diamond I (1499) |

### 11.7 Levels: the curve and the backfill

The level curve (5.3 shows its main rows):

| Level | XP for the next | total XP to reach it | hours to reach it (alpha-like play, 1 h a day; median of the runs) |
|---|---|---|---|
| 2 | 500 | 400 | 0.2 +-0.0 |
| 3 | 600 | 900 | 0.4 +-0.0 |
| 5 | 800 | 2,200 | 1.1 +-0.1 |
| 10 | 1,300 | 7,200 | 3.7 +-0.2 |
| 15 | 1,800 | 14,700 | 7.9 +-0.1 |
| 20 | 2,300 | 24,700 | 13.5 +-0.2 |
| 25 | 2,500 | 36,900 | 20.6 +-0.3 |
| 30 | 2,500 | 49,400 | 27.8 +-0.3 |
| 40 | 2,500 | 74,400 | 42.7 +-0.3 |
| 50 | 2,500 | 99,400 | 57.2 +-0.2 |
| 75 | 2,500 | 161,900 | 94.3 +-0.5 |
| 100 | 2,500 | 224,400 | 131.7 +-0.2 |

The backfill's estimate (5.4):

| Rider | races | hours (est.) | XP (median) | level (median) | level range (10th-90th) | XP short of level 5 / 10 |
|---|---|---|---|---|---|---|
| A | 59 | 6.6 +-0.0 | 14,272 +-36 | 14 | 14-15 | 0 / 0 |
| B | 53 | 6.0 +-0.0 | 13,752 +-91 | 14 | 13-15 | 0 / 0 |
| C | 14 | 1.5 +-0.0 | 4,281 +-41 | 7 | 6-8 | 0 / 2,919 +-41 |

The synthetic histories: 14 races of all three, 39 of A and B, 6 of A alone, and the failed one as an extra A-and-B
race (so A and B count 60 and 54 in the shuffle, not 59 and 53; it pays nothing: the review's nit 15); the events
shuffled; Free Ride lognormal (median 20 min), the rest lognormal (median 4.6 min), rescaled so the finished races
total 5.8 h; 13 ended early (half their minutes, no finish); 5 % DNFs. The level curve's rider plays like the alpha
(2 humans mostly, its event mix, an hour a day) with board places of 1-3 that rise by one with chance 1/3 on a later
run (rank-ups, once per board a day).

### 11.8 v3 (round UR): the gap rule, the lobby guard, an alpha-sized population

`ranked_sim.py v3` (in `all` too). The earlier tables moved by at most their noise with the gap rule (11.3, 11.4,
11.5 and 11.6's rows above are v3's); `rate`'s self-test values are unchanged (no mask: the same maths), and the
self-test adds the guard's mask (an all-true mask equals none; a masked pair equals the 1v1 without it) and the gap
rule (a 0.973 favourite's win +5, +60 without the cap, the loser's side and the hidden rating unchanged).
Round RP (22) reran `all --reps 40 --seeds 3` with the gap rule's +1 floor: six rows moved and are pasted in
place: below, farming at a 25-point gap and the booster without the guard at day 10; in 11.4, 11.5, 11.6 and the
population table below, four cells by one point or 0.1 (within their seeds' spread).

#### The gap rule (a 1v1 win and a 3-human first place; settled riders, sigma 1.75, RP on target)

P: the model's chance that the winner finishes ahead of every other rated human (the pairs' product). The cap applies from P >= 0.95; the hidden rating moves as before.

| Lobby | winner's gap (mu; divisions) | P | win, v2 | win, v3 | the loser(s), both |
|---|---|---|---|---|---|
| 1v1 | 0; 0 | 0.500 | +19 | +19 | -19 |
| 1v1 | 5; 2 | 0.686 | +14 | +14 | -14 |
| 1v1 | 10; 4 | 0.827 | +10 | +10 | -10 |
| 1v1 | 15; 6 | 0.913 | +7 | +7 | -7 |
| 1v1 | 20; 8 | 0.958 | +6 | +5 | -6 |
| 1v1 | 25; 10 | 0.980 | +5 | +5 | -5 |
| 3 humans | 0; 0 | 0.250 | +23 | +23 | +0 / -23 |
| 3 humans | 5; 2 | 0.471 | +16 | +16 | +3 / -20 |
| 3 humans | 10; 4 | 0.684 | +11 | +11 | +6 / -17 |
| 3 humans | 15; 6 | 0.833 | +8 | +8 | +7 / -16 |
| 3 humans | 20; 8 | 0.918 | +7 | +7 | +8 / -15 |
| 3 humans | 25; 10 | 0.961 | +6 | +5 | +9 / -14 |

#### The lobby guard against boosting (a strong friend loses on purpose, 20 private matches a day)

Two settled, placed riders: S at mu 35 (Platinum II), W at mu 20 (Silver II). Every day S lets W win 20 lobby matches. RP of W at the end of each day; the guard counts a pair's first 5 lobby results a day.

| Rule | W's RP: start | after day 1 | day 2 | day 3 | day 5 | day 10 | W's shown rank at day 10 |
|---|---|---|---|---|---|---|---|
| no guard | 550 | 919 | 1055 | 1134 | 1254 | 1402 | Diamond III |
| the guard (5 a day) | 550 | 687 | 787 | 862 | 963 | 1098 | Platinum II |

#### Farming a weaker rider (50 private wins in a row)

S (settled at mu 35, RP on target) beats W every time. S's RP change per win; 'settles': the last ten wins' mean. The guard spreads the 50 over 10 days (5 a day); the points are the same.

| W's mu (gap) | P (first win) | first win, v2 | first win, v3 | wins 1-10, v3 (mean) | wins 41-50, v3 (mean) | largest, v3 | S's RP after 50, v2 / v3 |
|---|---|---|---|---|---|---|---|
| 25 (10) | 0.827 | +10 | +10 | +6.4 | +3.0 | +10 | +187 / +187 |
| 15 (20) | 0.958 | +6 | +5 | +3.4 | +1.0 | +5 | +157 / +77 |
| 10 (25) | 0.980 | +5 | +5 | +2.9 | +1.0 | +5 | +154 / +69 |

#### An alpha-sized population, every match rated (Quick Match and private lobbies)

Riders with true skills spread beta; friend groups of 2-3. Each of 14 days a rider is online with chance 0.6; each friend group with 2+ online plays 8 lobby matches, then the online riders play 3 rounds of Quick Match (random groups of 2-6; a lone rider waits). v2: no cap, no guard; v3: both. Division error: the shown division against the true one (the calibrated scale), at the end, placed riders only. Rated per rider: the median; the division error: the mean.

| Riders | Rules | rated per rider | lobby results the guard left out | division error | within 1 | tiers B / S / G / P / D / C |
|---|---|---|---|---|---|---|
| 8 | v2 | 71 +-2 | - | 0.85 +-0.03 | 84% +-1 | 7 / 27 / 37 / 21 / 8 / 0 |
| 8 | v3 | 54 +-1 | 38% | 0.89 +-0.02 | 82% +-1 | 8 / 27 / 34 / 22 / 9 / 0 |
| 12 | v2 | 73 +-1 | - | 0.87 +-0.03 | 82% +-2 | 9 / 25 / 32 / 22 / 11 / 1 |
| 12 | v3 | 55 +-1 | 38% | 0.91 +-0.01 | 80% +-1 | 10 / 25 / 32 / 21 / 12 / 1 |

Reading: the cap only bites from about 8 divisions of gap (P >= 0.95); below it 3.3's formula already pays little.
The guard keeps a thrown-match booster to 5 results a day: W still climbs (each upset pays), but in ten days only as
far as in two without it. Farming pays +5 at most and settles near +1 a win (round RP: never less). In the mixed
population the guard leaves out 38 % of the lobby results (friends playing 8 a day) at a cost of about 0.04 divisions
of tracking; the tiers keep 3.1's shape.

## 12. As built: round R1 (2026-12-16)

### 12.1 What R1 built
- **pc/net** (`netgame.cpp` RideLine / RideCount, `netglue.cpp` PcNetGlueRiderSlow; logging only): the race server
  counts, per human slot and race tick (the rollback's closed ticks, once each), the player's, the bot's and idle
  ticks, and at each heat's end (a race's, a heat's, the host's end, a Free Ride's, the session's end) logs once
  `[net] server: heat H riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick T, WHY: 0: R, B, I,
  E; ...` (ms = ticks x 1000 / 60; E 1: the bot drove the slot's last counted tick). Idle: 1,800 ticks (30 s) with
  the same pad and a speed under 200 units/s (2 m/s; `kRideIdleSpeed`), then each tick on; when the run reaches 30 s
  its 1,800 ticks move from ride to idle. A finished slot stops counting (not in Free Ride).
- **The hub** (`tools/online/hub_stub.py`, the section "round R1"): schema 3 (7.1), the XP table v2 (`XP_TABLE`,
  `XP_RULES` 1), one function `xp_race` for the live award (`Race.record_xp` after `race_end`), the backfill
  (`xp_backfill`, at the first start on a file with races and no XP) and `--xp-rebuild [--dry-run]`; levels
  (`level_of`, the cache `levels`), unlocks (`unlocks_derive`: the level's titles, frames and banners, the play
  titles of 5.5); the profile (`profile_json`: `/v1/riders/{name}/profile`, `/v1/me/profile`, `PUT
  /v1/me/profile/prefs`, the internal `GET /i/v1/accounts/{id}/profile?viewer=&season=` and `PUT
  .../profile-prefs`); `--import-profile-prefs WEB_DB`; race.results' `level` on each human's row and `xp` on the
  receiving rider's own row; the export (level, XP events, unlocks, prefs) and the deletion (XP, level, unlocks,
  ratings and penalties go; races stay). HUB.md section 50 and LEADERBOARDS.md section 15 have the details.

### 12.2 The measurements (the idle threshold)
Two loopback races on the Linux server build (-O2, Snow Jam, 2 humans + 4 AI, slot 1 never joined: the bot all race),
with a speed trace every 30 ticks (a temporary patch, not delivered):

| Run | finish (race tick) | lowest speed sampled | riding line, slot 0 |
|---|---|---|---|
| a held tuck (the stick up from the start) | 13,355 (3:42) | 213 units/s, in dips under 3 s | 222,583 ride, 0 bot, 0 idle |
| no input at all | 14,288 (3:58) | 58 units/s near the finish, under a second | 238,133 ride, 0 bot, 0 idle |

Slot 1 (never joined) logged 0 ride and ~179,500 bot ms with the bot at the end. 200 units/s (2 m/s) stays: no held
tuck spends 30 s under it; a stopped rider (0 units/s, as in both runs' first 180 race ticks) counts toward idle. The
finding: SSX 3 rides an untouched rider down the course, so the idle rule catches only a stuck rider (Q-R16).

### 12.3 As built, where it differs from or adds to the spec
- **race_heats gains ride_ms, bot_ms and idle_ms** (beside 7.1's race_riders columns, which are the heats' sums):
  the riding line is per heat, and XP pays heat by heat (5.1). Before 0.9.0's line (the backfill, an older server)
  a rider's minutes are 7.1's one definition, split evenly over the heats.
- **left_match** = AUTO at the end: the race's AUTO, a Showoff's frozen score, or the last heat's line saying the
  bot drove the end. no_show stays NULL (R2).
- **Rank-up** is computed from the runs as they stood at the race's end (runs not removed then), against the rider's
  best before this race; a first run on a board is never a rank-up. `--xp-rebuild` pays rank-ups only for races that
  ended after the schema-3 migration (meta `schema3_at`), so a rebuild reproduces the live events.
- **A new file** (no races) is marked backfilled at once; the backfill is skipped once meta `xp_backfill` or a
  backfill event exists (idempotent).
- **Seasons:** the open season is the epoch's id when none is open (`RANKED_PARAMS` in `seasons.params`); a new
  epoch closes it and opens its own (3.5's default, `new`). R2's `--ranked-season` will choose.
- **The profile's ranks in R1:** each ladder `locked` below level 5 (the alpha season's gate), else `unranked`; the
  numbers null until R2. A banned rider's `ranked` is null.
- **Unlocks:** Collector is earned on the boards of the Track Packs tracks the client reports (PUT /v1/me/tracks), and
  stays once earned (round BC1b: before, new boards took it away at the next event); Record Holder and Alpha Tester
  stay once earned at a live award (a rebuild or a void derives Record Holder again from the boards).
- **Known approximations:** a later heat's countdown (about 3 s) counts as riding (race ticks run through it); the
  rider's own Free Ride minutes before the riding line are the race's length less 30 s.
- **Rollback:** an 0.8.x hub on a schema-3 file can't record races (its inserts into race_riders and race_heats are
  positional; logged, races run): a rollback restores the pre-0.9.0 copy of results.db (OPS.md (private notes)'s backup).

### 12.4 The backfill on the box's history (a private copy; counts only)
The file (schema 2): 60 races (46 finished, 13 ended by the host, 1 failed), no test races. The backfill took 0.01 s
and wrote 615 events; a second start added none.

| Rider | races | days | XP | level | estimate (5.4) |
|---|---|---|---|---|---|
| A | 59 | 5 | 18,524 | **17** | 14 |
| B | 53 | 5 | 13,507 | **14** | 14 |
| C | 14 | 2 | 5,145 | **8** | 7 |

A is three levels over the estimate: the real places (A won most heats against B: 1,584 win and 1,248 beat XP, B 33
beat) and 35 boards discovered (3,500 XP); the estimate drew places evenly. Every profile read as hidden to others
(totals null) until the import, and the riders' own profiles gave their totals (A: 59 races, 43 finished, 290 min
riding and 24 of Free Ride, 24 courses).

### 12.5 Checks (round R1)
`hub_stub.py --self-test`: every suite OK, with the new xp self-test (each XP reason from made-up server logs, rank-up
once per board a day, Free Ride's daily cap, the 10:00 UTC day, the anti-AFK cases as the hub reads the line, a host's
end, solo, a test race, ranked x1.25, race.results' level and own XP, `--xp-rebuild` (dry run, voids), the profile
API's shapes and errors, hidden fields null, no XP numbers or account ids for others, everyone hidden before the
import, a fixture web.db's private rider hidden from the first start, the import's merge, the prefs' writes, the
internal mirror, export, deletion, the backfill on a schema-2 file (test races out, discovery from races, no
rank-up, idempotent)). The fixture: byte-identical over two runs (prefs imported, Nimbus hidden). `web/build.sh
contract`: 10 of 10 (getAccountProfile, putAccountProfilePrefs). pc/net: the win32 target links at -O2 and -O0;
the determinism audit OK on both binaries at both; trap 0, ODR in its baseline, fmt 0 SHORT, override 0 findings;
pun_check and abi_check on the changed files as main's; net_selftest PASSED (0 failed checks); elf_check
byte-identical.

## 13. As built: round R2 (2026-12-16)

### 13.1 What R2 built
- **pc/net** (about 140 lines; nothing the simulation reads). The descriptor's `min_humans N` (`PcRaceDesc.minHumans`,
  1 .. humans, written only when set). When the go falls due (every slot ready, the load deadline, the load cap or a
  stall: `SrvGoCheck`) the server logs each human slot without a player, `[net] server: slot S: no player at the go, a
  no-show (none connected | it left its loading screen)`; with fewer than N present it logs `[net] server: P of H
  players at the go; a ranked match needs N: it is called off` (once), sets `calledOff` and the race exits 5
  (`kExitCalledOff`, the load cap's call-off) before tick 0. **Q-R16** in one place, `PcNetRideStill` and
  `PcNetPadNeutral` (`protocol.cpp`): a tick is quiet when the pad is neutral (every one of the 24 values 0) and was
  neutral the tick before, at any speed, or when the pad is unchanged and the rider under 200 units/s (R1's rule);
  1,800 quiet ticks make idle as before. A held tuck has the stick up: riding. nettest: `TestRankedCallOff`,
  `TestRideStill`.
- **The hub** (`tools/online/hub_stub.py`, the section "round R2", about 1,560 lines and 730 of self-test): the
  rating (`wl_rate_teams`, a copy of ranked_sim.py's `rate`, Bradley-Terry by default, Plackett-Luce for a replay's
  `--model pl`), `rp_points` (the shown change split into place and catch-up), placement, `rank_label`, Champion's
  gate; one function orders a match's rated humans from its race_riders rows (`ranked_order`) and one applies it
  (`ranked_apply`), used by the live rating (`ranked_record` / `ranked_rate`, after the race's rows and XP, before
  race.results) and by the replay (`ranked_run`, `ranked_replay`, `--ranked-replay SEASON [--dry-run] [--model]
  [--include-failed]`); seasons (`--ranked-season new|carry`, `--ranked-level N` stored in the open season's params,
  the soft reset computed by walking the closing season, `?season=`); the queue (`ranked_plan`, pure, run from
  memory each second; `ranked_search`, `ranked_search_group`, `ranked_unranked_yes`); the bot's share, the no-show
  rule and the call-off's re-queue (`ranked_after`); `GET /v1/ranked/{ladder}` and the internal mirror; voids
  (admin `ranked void ...`, `POST /i/v1/races/{run_key}/void`), `ranked repeats`; the profile's ranks, RP lines and
  cooldown; the export and the deletion. HUB.md section 51 lists the API; LEADERBOARDS.md section 16 the writes.

### 13.2 As built, where it differs from or adds to the spec
- **Duos (the user's answer of 2026-12-16; SOCIAL_REVIEW.md B1's points).**
  - **The entry (e):** one function, `ranked_search_group(riders, ladder)`, takes 1 or 2 riders and makes one queue
    entry (one ticket); a party of 1 is `ranked_search`. SOCIAL.md S2's party step calls it with the party's riders
    (the leader first); nothing else forms a duo. Until parties exist, `--test-duos` lets `POST /v1/queue {"ranked":
    "race", "duo": NAME}` form one with a signed-in rider (tests and hub_bots-style tools only). Refused: Showoff
    (400 `solo_only`), a group of 3 or more (400).
  - **Close enough in rank (a):** the two riders' rank points at most `--ranked-duo-rp` apart (default **300**, one
    tier: three divisions), checked once when the entry is made; **it never widens with the search time** (the
    queue's own windows do, between the duo and the others). The sim's division error at 20 matches is under one
    division for most riders (11.3), so one tier keeps a duo in one band of skill while friends a division or two
    apart can play together. **A rider in placement** (or with no match yet this season) counts the RP placement
    would give now, 3.4's `min(1200, target(mu - sigma / 2))` on the rating so far (a new rider 583, Silver II): two
    new friends can duo at once, and a new rider can't ride a Diamond friend's ladder.
  - **The partner's checks (b), when the entry is made:** both past the ranked level gate, neither on a cooldown,
    both on a client build that can play ranked (one `--builds` accepts and, when its id has a version, 0.9.0 or
    later: `ranked_build_ok`), neither searching, racing or in a lobby. The first rider's own refusals are the solo
    search's (403 locked {level}, 409 cooldown {until}, 426 old_build, 409 busy); the partner's name the check and
    nothing of the partner's own: 409 `partner_locked`, `partner_cooldown` (no end time), `partner_build`,
    `partner_busy`. Too far apart: 409 `too_far` {`limit`} (the gap only in the hub's log: a rider in placement's
    rating is private).
  - **The 4-human minimum (c)** holds everywhere a duo is: the normal start (6 at once, or 4+ after the 60 s AI fill),
    the early start (4+), the unranked offer (none for a group with a duo: the offer stays for two solo riders), and
    the no-show count (the descriptor says `min_humans 4`, so the race server calls the match off with fewer than 4
    present at the go). In `ranked_plan` a duo is one unit: every other rider must fit both members' windows (the two
    needn't fit each other's), and a split of 7-12 keeps it whole.
  - **A duo that changes mid-search (d):** when one of its riders leaves the search (cancels, starts another search,
    signs out or drops), the whole entry leaves: the other rider is taken out too and told (`queue.status` idle with
    `reason` duo_left and "Your duo partner left the search. Search again alone, or as a duo when both are ready.");
    it may search again alone at once (`ranked_duo_split`, each queue tick). After a call-off a duo both present is
    re-queued as a duo; one whose partner was the no-show goes back alone.
  - **Today (f):** with three riders on the alpha, **a duo can never start a ranked Race**: it needs a 4th human
    (two more riders searching besides the duo). A duo with one solo waits (TODO.md (private notes)).
- **Placement RP** is rounded to whole points (the sim keeps floats); `ratings.matches` counts the season's own
  matches (after a soft reset it restarts at 0; placement needs 3).
- **A called-off match's** race.results has no rider rows (the server never started): `ranked` {`rated`: false,
  `why`: "called off"}; the no-shows get their cooldown (and -20 RP once placed) all the same, and memory (RM) is
  reloaded for every rider of the match (a first draft returned before that: its no-shows could search again at
  once; found by the loopback run, fixed, and the self-test checks it). A finished match with fewer than 2 rated
  humans is not rated (`why`: "too few riders").
- **When the call-off falls:** at the go's due time, so with nobody connected at the load cap (3 x `--load-wait`:
  180 s after the open by default) and with someone loaded at the load deadline (60 s after the first load).
- **Peak labels** use the rider's gate as it stands now. **An XP void** (or a match void) derives the riders' levels
  and unlocks again, but later races' first-of-the-day bonuses stay where they were (`--xp-rebuild` would move
  them).
- **The backcountry's three courses** in the Race pool get the AI fill like the others (ranked uses Quick Match's
  rules; HUB.md 49.1's backcountry default of no AI is the lobby's).
- **An older race server** (its exe lacks round R2's call-off line) runs no ranked match: the search answers 503
  `no_ranked`.
- **The profile** fills `recent[].rp_change` / `rp_place` / `rp_catch_up` from rating_events (null in placement and
  for a voided match) and `private.cooldowns` {`until`, `reason` left | no_show} (one cooldown, both ladders);
  `placement` is {`played`, `of`} (the contract said an integer; R1 always sent null).
- **The website's fixture** holds no ranked match (only the seasons' params gained R2's keys): the contract reads an
  empty ladder and voids a fixture race; R4 may want a ranked fixture (TODO.md (private notes)).

### 13.3 Checks (round R2)
`hub_stub.py --self-test`: every suite OK, with the ranked suite: the maths (openskill's 2v2 to 12 digits, the 1v1
by hand, the 4-rider Bradley-Terry vector to 1e-12, labels, 3.3's examples, place + catch-up, a 60-match cross-check
against ranked_sim.py's `play`); the queue (windows widening, pairwise, 6 at once, 3 after 60 s, the early start, 2
never and the unranked offer, 7 split 4 + 3, 12 as 6 + 6, a cooldown on the other ladder, the pools' exclusions,
Showoff's rematch cap; a duo kept whole in an 8-rider split, a duo + 1 not starting, with a 4th starting, a duo too
far apart refused, a Showoff duo and a group of 3 refused, the partner's refusals naming only the check, no
unranked offer with a duo, a duo leaving the search as one entry); live matches from made-up server logs (3-human rated,
XP x1.25, the bot's share at 29 s and 31 s, a leave's cooldown on Showoff too, placement at the 5th, a no-show in a
4-human Race (runs, 3 rated, cooldown, -20), a 3-human Race and a Showoff called off with the others re-queued at
the front, a duo's match called off with 3 left (the duo back as one), a duo's match with a solo no-show and 4 left
rated; Showoff win / AUTO loses / draw); a replay equal to the live numbers; a void and its undo surviving a replay,
an XP-only void; the profile, the ladder (paging, around, few), the internal mirror and void, repeats, the admin
verbs, the export; a deleted rider's opponents unchanged; seasons new (the soft reset, placement 3) and carry;
Champion's gate in a 3-rider ladder; a made-up season through hub_bots.py on loopback (6 bots, a stand-in race
server, 5 rated matches each); the xp suite's Q-R16 case (no input to the finish: no minutes; a held tuck paid).
**pc/net:** the win32 target links at -O0 and -O2, the server at -O2; the determinism audit OK on both binaries at
both; trap 0; ODR in its baselines; fmt 0 SHORT; override 0 findings; pun_check at the baseline (91 283 55 0 1);
net_selftest PASSED (0 failed checks, with the two new unit tests). **The website:** `web/build.sh contract` 10 of
10 (getRankedLadder, voidRace); the fixture byte-identical over two runs. **Loopback (the real Linux server):** the
hub with three HTTP-only bots searching ranked Race: the early start made a match of 3 humans + 3 AI on Snow Jam,
the server took `min_humans 3`, nobody connected, and at the go it logged three no-shows and called the match off
once (exit 5); the hub recorded it unrated with three no-shows, and the bots' searches again got 409 cooldown. (A
first run, before the fix in 13.2, let the no-shows search again at once.)

## 14. As built: round R3 (2026-12-16)

### 14.1 What R3 built
- **The client** (`pc/hub/hub.h`, `hub.cpp`, `hubhttp.cpp`): the profile as the game reads it (`PcHubProfile`: the
  rider, the level and XP (yours), both ladders' ranks with placement, Champion's gate and peak, the totals, up to 24
  courses, the top 5 records, the last 10 matches, your owned titles and frames, prefs and cooldown), three profile
  slots (yours and two others, each with a read state; a minute fresh, as the records') read from
  `/v1/me/profile` / `/v1/riders/{name}/profile`; `PcHubProfileSetPrefs` (PUT prefs: Hide my stats, title, frame);
  `PcHubRankedStart(ladder, duo)` (`POST /v1/queue {"ranked"[, "duo"]}`), `PcHubRankedUnranked`; the queue's
  ranked fields (found / needed, window, early start, the unranked offer, duo, duo_left), the match's `ranked` and
  each human's `rank`, race.results' per-row `level` and `ladder` line, your `xp` and the `ranked` block; the
  refusals (locked, cooldown, no_ranked, the partner's) in ranked's words. Your profile is read again after a
  ranked match, a prefs change or a cooldown refusal.
- **One toast queue for the hub** (`PcHubToast(text, kind, tone, ttl, key)`): kinds error > result > social, oldest
  first within a kind; each expires unshown after its time (10 s, 60 s, 30 s); a key replaces a waiting toast (a
  growing count); at most three social toasts wait, more fold into "N more from your friends"; a full queue (12)
  drops the least important; nothing while you race; pc/ui gets the next one only once its toast is gone
  (`PcUiToastShowing`). R3's toasts: "Level 15", "Title unlocked: Regular" (frames, banners), "Promoted: Platinum
  III", "Placed: Gold II", the no-show's cooldown, "The ranked match was called off: back in the search", a duo
  partner leaving. S3 queues its requests and invites as `kPcHubToastSocial`.
- **The Profile view** (`pc/hub/hubprofile.cpp`), the Profile tab's and every sheet's: the header (the level hexagon
  in the chosen frame, the name, the title, "Level N" with the XP bar for your own, the main rider, the next unlock,
  since when), both ladders on the right ("Gold II  -  742 RP", "Placement 3 / 5", "Diamond I: Champion at 8
  opponents, 3 so far", "ranks among N riders" under 10 placed, the peak); the sections Overview (8 stat tiles, the
  favourite, the season's summary), Courses (Square changes the order), Records (the top 5 and the count), Matches
  (the last 10; Confirm opens a match's detail), Titles & frames (yours: pick one, locked ones say how to earn them),
  Account (yours: rider name, account, region, Hide my stats on left / right or Confirm, Sign out). A hidden rider's
  sheet says "NAME keeps their stats private" (ranks and top records still show). The sheet opens from the lobby's
  action sheet, the Last match card's rows and a Records board's rows.
- **The Play tab** (SOCIAL.md 6.3's layout): Quick Match and Ranked share a row (two tiles of 293 in the 600 column,
  their titles shrunk to fit), Match options under them, Create lobby and Join lobby share a row; the last tile
  ends at y 566, 707 with Rejoin, 791 with S3's invite banner (70 + 14): SOCIAL 6.3's worst case, clear of the
  toasts' foot (948; the log's "column ends at y" counts the gap after it: 580 today). **The
  Ranked tile:** the ladder and your rank; locked below the gate ("Opens at level 5: 640 XP to go", the service's
  `locked` state, the alpha's 5 in the words); the cooldown ("Opens again in 4:39", both ladders); a search's ladder,
  time, riders found as pips and "N of M" (counts, never names), the window ("Within 240 RP of you", "Any rank
  now"), "Starts in 0:14" (the early start), "duo"; Confirm opens the ladder choice (Race or Showoff with your rank
  on each), or cancels a ranked search (Square cancels any search, as before). The unranked offer is a dialog (Keep
  searching / Ride unranked; round GE). After a ranked match (no Race Again vote) the after-match screen offers Search
  ranked again (Square too), or Back to the search when a call-off put you back in it.
- **The results:** your row "+282 XP" in lime before the board badges; every human row of a ranked match its chip
  ("Gold II +20" green, "-11" red, "Placement 3/5", "Placed: Gold II", "No-show -20"); your level and XP bar at the
  card's foot, filling from before the match to now ("LEVEL UP" when it rose); Match found says "RANKED RACE" /
  "RANKED SHOWOFF" with each human's rank chip.
- **The roster** (SOCIAL.md 6.4): Confirm on a rider opens a small action sheet (Profile; Remove for the host of a
  private lobby, then its confirm as before); your own row opens your profile; your hexagon wears your frame.
- **hubfake:** `level:N`, `ranked:cooldown|off|partner|offer|duoleft|calledoff|noshow|demote|placed` (the default: a
  rated Race, you promoted to Platinum III), `profiles:hidden|shown` (the default: one made-up rider shows).
- **hub_stub.py:** the members' `level` from the records (0 without them; was always 0), a ranked match's `ranked`
  and each human's `rank` label in match.found.
- **hub_check.sh `--ranked race|showoff`** (with `--bots N --humans N+1`) and the test steps `ranked:LADDER[:DUO]`,
  `unranked`, `profile:NAME|me`, `hide:1|0`, `toasts`, `open:rider:NAME|me`, `open:ranked`, `open:profile`.

### 14.2 What differs from 6.3 / 6.4
- **Matches: Confirm opens the match's detail in the profile** (its place, RP split into place and catch-up, XP),
  not the Last match card: the API has no read of one past match's results (`recent[]` is the summary). A read per
  `run_key` would let it open the card (TODO.md (private notes)).
- **Square is not "Profile"** (SOCIAL.md 6.4 supersedes 6.4 here): Confirm on a roster rider opens the action sheet.
- **A screen's own immediate toasts** (Search cancelled, a refusal's reason) still go straight to pc/ui and replace
  what shows; the queue waits until they have gone.
- **Duos:** no party yet, so no partner picker: the client searches as a duo by name (`PcHubRankedStart`'s `duo`,
  the test step `ranked:race:NAME`) and shows the duo flag, the partner's refusals and duo_left; the picker comes
  with parties (S3).
- **The gate's number:** the profile carries the `locked` state, not the gate's level; the words use the alpha's 5.
- **Frames and titles** draw as plain coloured hexagons and words (the art is R5's).

### 14.3 Checks (round R3)
**The gates:** the win32 and Linux hosts link at -O0 and -O2; the determinism audit OK on both binaries at both;
trap 0; ODR in its baselines (4 / 4, 5 / 9); fmt 0 SHORT; override 0 findings; pun_check at the baseline (91 283 55
0 1); elf_check: the asm-only build's checksum OK, the hybrid build byte-identical to retail; `hub_stub.py
--self-test` every suite OK on fork main with S1. **The fake** (Linux, the software back end, by the logs): a
ranked Race's search (counts, the window widening, the early start), the match, rated results (the rank lines with
place and catch-up, +349 XP, level 10) and the four toasts in order after the race; the lobby's action sheet
(Profile, Remove) and a hidden rider's sheet; the Last match card's rows opening profiles; every Profile section,
the courses' order, a match's detail, Hide my stats (prefs, then your profile again); locked (level 3: "750 XP to
go", the refusal's dialog), cooldown (the dialog, then the tile's cooldown), off, the unranked offer (dialog, Race
unranked), a duo and duo_left, the call-off (toast, back in the search, then a rated match), a no-show (toast,
cooldown, no XP), Showoff's fifth placement ("Placed: Gold II"). **Loopback** (Linux: the real hub_stub.py with
`--ranked-level 1`, two hub_bots.py riders searching ranked Race, the Linux host as client and race server; a test
build with the id 0.9.0-alpha.dev, since the stub refuses a ranked search from 0.8.x): the Ranked tile's search (1,
2, 3 of 6, "Starts in 0:12"), the early start's match of 3 humans + 3 AI on Ruthless Ridge, the hand-off with
`min_humans 3`, the server's call-off at the go (the bots never ride), "race.results: ranked race: called off", the
toast, you back in the search with your time (1:00, "Any rank now"), no "Event over" popup (fixed here), your
profile and Partner1's read (Partner1 hidden, as the API says), Partner1's sheet "keeps their stats private", the
Profile tab; check_ranked's logic run on that run's logs: ok. A rated ranked match needs 3 riding game clients
(TODO.md (private notes)).

### 14.4 Frames and fixes (round R3b, 2026-12-16)
Every R3 screen dumped on the Linux host's software back end (-O2, 640 x 448: the 4:3 canvas, 1440 x 1080, the
narrow case) with the Fake, and looked at frame by frame: the Play column at its worst (Rejoin, a stand-in for S3's
invite banner, the Ranked tile: it ends at y 805 of 948), each Ranked tile state (locked, idle, searching with its
counts and window, the early start, found, cooldown) and its dialogs (locked, cooldown, off), the ladder choice,
Match found with the rank chips, the results (+N XP, the chips, the XP bar; a no-show; Showoff's placement; a
demotion), the toasts, every Profile section (yours, and yours locked at level 3), other riders' sheets (shown with
a small ladder; hidden; Champion's gate), the lobby's roster and action sheet. Fixed (fork commit "R3b"):
- **The Last match row** overran at 4:3 (name, chip, +XP, "New best", the board's badge, the time): the extras drop
  out in turn: "New best" first, then +N XP moves to the XP bar's line, then the chip keeps only its change.
- **The roster after a ranked match** shows each rider's rank as the match left it (it showed the rank before);
  after a quick Showoff the roster is a 1v1's ("2 of 2", the other slots "Showoff is a 1v1").
- **The profile header:** the XP text ran past the divider (the bar is now sized by its text); "SHOWOFF" touched its
  rank (the caption column takes the word's width); Champion's gate's note ran to the panel's edge (it drops the
  matches count, then shrinks to 14).
- **The profile's Records** showed raw board ids until the Records tab had been visited: it reads the boards' index.
- **A ranked call-off** left Match found on "Ready" over a gone match: it returns to the Play tab and its search.
- **The focus:** a ranked search's start (the tests', a party leader's in S3, or back from a call-off) left it on
  the disabled Quick Match tile: it moves to the Ranked tile.
- **The words:** the locked refusal names the level (5) and yours; "Ranked is off" adds that Quick Match and lobbies
  still run.
- **The Fake:** `rejoin` (the Rejoin tile), SSX3_HUB_TEST's `open:banner` (the banner's stand-in, 70 high), a ranked
  Showoff is a Slopestyle 1v1 with points (it was Snow Jam with times), a no-show's row is AUTO with no record.

Seen and left: the toasts (pc/ui's, at 948 for every screen) overlap Match found's lower edge, over no text; at 640 x
448 the 17-unit notes are hard to read (the frame's resolution, not the layout: the D3D11 frames have them); the
prompt bar reads "Quick Match" in the half second between "Found" and Match found (as before R3); the Fake starts a
called-off match's search again from 0:00 (hub_stub.py keeps the time, 14.3). The gates on the fix: determinism OK
(both binaries, -O0 and -O2), trap 0, ODR in its baselines, fmt 0 SHORT, override 0, pun at the baseline; no src
change (no elf_check), no hub_stub.py change. Still for later: the Windows (D3D11) frames at 16:9 and 4:3, and
`hub_check.sh --ranked` (the user's game was open).

## 15. As built: round R4 (2026-12-16)

The website's half of 0.9.0, built as 6.5 says; the details, files and tests are WEB.md 6.12. What differs from or
adds to 6.5:
- **Two hub reads were missing** (the brief allowed the smallest change): the ladder's `seasons` (every season,
  oldest first, for the season chips: the epochs list has no seasons) and the season block's `ranked_level` (for
  "Ranked opens at level 5"; an older hub's reply falls back to the rider's own next unlock, then to "a higher
  level"). Both additive and optional in the contract.
- **The fixture** gains ranked matches (Slope01-Slope03: a placed Race ladder of 3, two Showoff placements; the
  levels 6, 6 and 5), dated between the other races so no earlier fixture fact moved; the fixture's `RM` is swapped
  with its state (it had filled the running hub's).
- **A contract fix:** `ProfileSeasonPast`'s `final` and `peak` were objects in the contract; the hub and 6.2 send
  rank labels. No reply had a past season to catch it before the fixture's ranked matches.
- **Hidden stats fail closed:** when the profile can't be read, others see no totals, courses or races (the records
  still come from the bests read). The recent races stay the site's own list (`/i/v1/races?account=`, which shows
  each race's riders), with the profile's `recent` merged in by run key for a ranked match's ladder and points; a
  placement match shows "Showoff · Ranked" (no points yet).
- **The small ladder's note** shows on a rank or a placement only (on a locked or unranked card it was noise), on
  the profile's ladder cards and the ladder page ("Alpha: ranks among 3 riders. Ranks mean more once more riders
  are placed.").
- **Frames and rank badges** are plain shapes in each frame's and tier's colours (R5's art replaces them); the
  label always says the frame or rank in words.
- **The old web.db choice:** the site no longer reads `profile_prefs` for visibility; it drops a rider's row when
  they save Hide my stats on the account page (their newest choice wins over an import that hasn't run), and the
  export lists the row while it is there. The import's steps are web/deploy/README.md's section for R4.
- **Checks:** `web/build.sh ci` (component, contract, vuln, e2e), the hub's `--self-test` green; the screenshots of
  every new state at 1440 and 390 looked at (not committed).

## 16. As built: round R5A (2026-12-16)

0.9.0's polish before the rehearsal (BRIEF_R5A). What it adds or changes:

- **Our own art for the ranks, frames and banners** (5.5, 3.1; R3's and R4's plain shapes replaced):
  `tools/pc/brand/make_ranks.py` (pure Python, no network; its README) draws every picture once as flat shapes and
  writes both copies: the website's SVGs (`wwwroot/art/ranks/`, `art/frames/`, `art/banners/`: 39 files, each in
  web/ART.md) and the game's `pc/ui/uiart.inc` (the same shapes rasterised by the script, packed into one 1024 x 402
  RGBA page at 30 / 60 / 120 px for frames, 32 / 64 for badges: a 106 KB PNG as base64, decoded into the UI atlas's
  rows 2048-2449; the atlas grew from 2048 to 2560 rows). No game texture and no EA art.
  - **Badges:** a pointy-top hexagon per metal with an emblem per tier (Bronze one peak, Silver two, Gold three,
    Platinum three under a sun, Diamond a gem; Champion a crown of peaks with a star on a gold rim) and three pips
    filled by the division (III one, II two, I three); "unranked" (a hollow hexagon) stands for a placement or no
    rank where a badge is wanted.
  - **Frames:** a flat-top hexagon (the game's shape; the website's had been pointy-top) with a dark middle for the
    white number and a mark per frame: plain, Powder, Ice, Glacier, Aurora, Summit (SSX3+ orange, as 5.5 says; the
    website had drawn it gold), Storm, Avalanche, Cornice, Couloir, Peak (white and gold with a star); a star pip for
    past 100.
  - **Banners:** 0-5 the hub's six slot colours (pc/net kSlotColour = the website's --p1..p6), 6-9 at levels 15, 25,
    35, 45 two-colour gradients (orange to pink, ice to blue, mint to violet, gold to cream). The game draws a banner
    as a gradient from the generated table; the website shows its SVG stripe (any banner 0-9; it had shown 0-5 only).
    No screen picks a banner yet (the hub's prefs hold one).
  - **Where the game uses them:** the profile's header (frame, rank badges, the banner stripe), Titles & frames (each
    frame's own picture), the rank chips (results, Match found, the Ranked tile: the badge in a dark chip edged in
    the tier's colour; a placement or no-show chip is neutral now: R3 had drawn "Placement 3 / 5" and "No-show" in
    Champion's orange), the lobby and riders' levels (plain), the 16:9 Play tab's own chip (your frame). A missing
    sprite falls back to R3's shapes.
  - **Where the website uses them:** LevelHex (the frame's SVG under the number), RankBadge (the badge beside the
    rank in words), the profile header's banner, the header's rider chip (plain frame); the dev gallery shows every
    badge and banner.
- **The Play tab's nameplate at 4:3** (R3b's open item): the solo rider's name tag sat over the tab row in a 4:3
  window; both the solo and the party tags start at y 140 now (the tab row's underline ends at 129).
- **The placement match's row** (R4's leftover): the hub's profile `recent[]` gains `placement {played, of}` for a
  placement match (its number on its ladder in its season, the season's need from `placement_need`, shared with
  the ladder state); the website shows "Showoff · Placement 2 / 5" (the contract, the E2E test).
- **The fake back end:** your own profile owns every frame up to its level (level:100 shows all eleven) and a banner
  by level; the made-up riders get banners 0-5.
- **Checks:** the static checks, the determinism audit, elf_check, the hub's `--self-test`, `web/build.sh ci`; frame
  dumps on the Linux software back end (4:3) of the Play tab before and after, the profile header at levels 47 and
  100, Titles & frames, the sheets of four made-up riders, the ranked results' chips, a placement result, the lobby
  roster (not committed).


## 17. As built: round R5B (2026-12-16)

The Windows checks R3, R3b, S3 and R5A had left for a time the user's game was closed (BRIEF_R5A's rules): D3D11
frame dumps of every changed screen at 1920 x 1080 and 1440 x 1080 with the fake back end (22 runs each: the Play
tab solo, the worst-case column, parties of 2 and 6; every Ranked tile state and dialog; Match found; the results;
the Profile tab and Titles & frames; other riders' sheets, hidden and Champion's gate; the lobby's roster, action
sheet, open slots and visibility; Friends and its sheets; the toasts), every frame looked at, then the fixes' screens
again. Fixed (fork, two commits after 3ee9e29d):
- **Match found's name tags** at 4:3 covered each other and ran under the panel: they are laid out after every
  rider's place, each stage's tags shrink to its width (to 60 % at most) and stay over it, front to back, each one
  row above a tag it would meet.
- **The rank chips:** the change ran into the rank ("Silver I+4" read "Silver HH": the font's 1 is the numeral's I):
  a fixed gap; the chip text and the profile header's rank words lose the drop shadow (a ghost second line at
  16 px); "No-show" is the dark chip too. A level's digits stay inside R5A's frame faces ("100" met the ring).
- **Under sheets and dialogs:** the Play tab's name tags hide under a rider's sheet or a social sheet (one showed
  through the sheet's header); the lobby's prompt bar under a dialog shows the dialog's Back (Close, Stay, Keep
  racing, OK), not the lobby's prompts.
- **Friends:** the list rows' two lines centred (descenders on the focus edge), the presence line readable on the
  orange focus, the settings sheet's arrows white on a focused row.
- **pc/ui's prompt bar at 4:3:** the help line above the prompts sat across the fade's restart with a drop shadow
  and read doubled; it has the band's own fade now, no shadow.
- **The fake back end:** your titles and next unlock follow your level as hub_stub.py's next_unlock does (it showed
  "Next: Local at level 50" at 47, and Shredder to Local greyed).
- **Your own level on the real hub:** the first Windows run of `hub_check.sh --ranked race --bots 2 --humans 3` (the
  0.9.0 test id) drew an empty hexagon in the header's chip and your name tag: the hub's GET /v1/me says level 0
  (HUB.md 11's "none yet"; left so), your profile has it. They take your profile's level once read. The run then
  failed on its own partners check ("0 of 2 HTTP-only riders had the results"): called off, no results come; the
  check takes either outcome now (rated: the results; called off: matched and named no-shows). It passes: the
  counts on the tile, the call-off toast and the re-queue, both profiles as the API, Partner1's private sheet.
- **The social loopback** (`tools/online/social_check.sh`) is Linux only by design (its text: the Windows path is
  hub_check.sh); not run on win32.

Seen and left: the party of 6's hero shot shows your tag only (UX2's rule) with riders behind the panels; the
toasts overlap the panel's lower edge (pc/ui's overlay, as R3 noted); the cooldown dialog says "soon" where the tile
counts down; invite rows' level hexagons are empty (the invite carries no level); a member's "Quick Match" prompt
shows while the tile is disabled (before R5A); the 4:3 header has no you-chip (no room, by design); the fake's
level:100 still shows an XP bar to 2500. Gates on the fixes: determinism OK (-O0 and -O2, both binaries), trap 0, ODR
in its baselines, fmt 0 SHORT, override 0, pun at the baseline, the hub's --self-test, Linux software dumps (4:3) of
the changed screens; no src change (no elf_check), no web/ change.

## 18. The end-to-end ranked check: round R5C (2026-12-16)

0.9.0's ranked mode through real games on this PC's Linux loopback: tools/online/hub_stub.py as the alpha runs it
(accounts and records on file, only the test build's id let in, the alpha's rate limits, a race-port range, the admin
socket, `--ranked-level 1`), the real Linux ssx3_server, up to four headless game clients (null graphics and audio,
SSX3_HUB_TEST steps, every slot's pad forward with a jump every 5 s), the made-up riders RkRider1-5. New in the fork:
`tools/online/ranked_check.sh` runs the cases below in one go (race, showoff, duo, calloff, noshow: about an hour;
`--keep` runs later cases on an earlier run's hub; `--fill` is the hub's `--ai-fill`, 66 there: see the queue note
below), and `tools/online/ranked_audit.py` checks a results.db on its own (every rating replayed with ranked_sim.py,
every XP line against the table, the levels, the rules: rated or not, the no-shows' and leavers' penalties). The test
build's id must end in 8 hex digits (`--build-id 0.9.0-alpha.dev+<fork8>`): see bug 4.

**What ran, and the numbers** (the hand runs first; then ranked_check.sh on a fresh hub: race and showoff in one run,
then duo and calloff with `--keep` after a fix of the script's own (a friend request sent before the friend had a name),
then noshow with `--keep --fill 66`: every check ok, ranked_audit.py OK over its 12 matches, 9 rated and 3 called off; a
first noshow at the fill of 60 made a match of 3, called off at RkRider1's quit, and the script then stopped its clients
as the next match formed: two more no-shows, each rule applied as written):
- **Race, through placement:** 5 matches of RkRider1-3 + 3 AI (4 early starts, 1 at the 60 s fill), each ridden to
  the finish and rated ("Placement k / 5" on the results), placed at the 5th: Gold III 656, Gold III 634, Silver I
  583 (the clients' "Placed" toasts; the script's run: Platinum III 922, Silver II 486, Silver II 465). Every mu and
  sigma is ranked_sim.py's replay to 1e-9, every RP exact (the
  place and catch-up parts sum to the replay's change); each XP line is table v2's, each level the curve's;
  GET /v1/ranked/race and every rider's profile agree with the records (ranks public, totals hidden until R4's
  import).
- **Showoff:** RkRider1 v RkRider2 on a Super Pipe (2 heats, `min_humans 2`), rated (placement 1 / 5 each); the XP
  per heat x1.375 (2 humans, ranked). The script's run drew Much-2-Much, where its ride scores 0 for both: a draw,
  rated as one.
- **A duo:** RkRider4 and RkRider5 made a party in the game (friend, accept, invite, accept) and searched as a duo
  with RkRider1: no start and no unranked offer in 210 s (the tile: "3 of 6 found"); RkRider2 searched too: 4
  humans + 2 AI at the 60 s fill (`min_humans 4`), all 4 rated (RkRider1 +1: place -8, catch-up +9). The script's
  run: 194 s with no start, then the same.
- **The idle rule (Q-R16):** RkRider2's pad was neutral for the race's first 60 s: the server's idle 60.3 s, its
  riding XP from its ride_ms only.
- **No-shows** (with the fixes below): 3 humans, RkRider3 quits on its loading screen's SYNCING: the server logs it a
  no-show at the go and calls the match off (exit 5), the hub re-queues RkRider1 and 2 (the toast "called off: back
  in the search"), RkRider3 -20 RP (556 -> 536) and 900 s (its second penalty in 24 h), its next search refused
  (409 "You left a ranked match"); RkRider1 and 2 then rode a rated match with RkRider4 (fix 2: no crash). 4 humans,
  RkRider1 quits on SYNCING: a no-show at the go, the bot rides its slot from tick 0, the 3 others rated, RkRider1
  -20 RP and 900 s; the others' XP x1.2 (3 humans), not x1.3 (fix 3).

**Bugs found, fixed (fork patches, each with its test):**
1. **A quit on SYNCING was no no-show.** The server checked a ranked match's players only when it decided the go;
   the clients then show SYNCING for 2.5 s before the go's time. A player who quit then was given to the bot at the
   load deadline: the match ran under its `min_humans` (2 of 3) and the hub rated the quitter last as a leaver (a
   leave cooldown, no -20). pc/net/session.cpp checks again at the go's time (SrvRankedAtGo; each slot logged once);
   nettest's TestRankedCallOff covers it (min 2: it runs with the no-show logged; min 3: called off).
2. **The next race crashed after a match that ended at its barrier.** With fix 1 a call-off can come after the GO,
   when the clients have left their loading screens: each abandons the race at its barrier (as when a hub race's
   server is lost in the load, before R5C). Its next race in that process crashed at the go (signal 11 in
   cOVStateManager_gotoNextOverlay): race_hold's intro skip still ran in the abandoned race's last frames, and its
   "next overlay" outlived the race. pc/net/race.cpp skips it after an abort. Test: a new entry of the test fault,
   `SSX3_RACE=d,d SSX3_RACE_ABORT=B` (race 1 abandoned at its barrier): race 2 crashed at its go before, rides after.
3. **A no-show counted as a human in the others' XP** (the x(1 + 0.1 per other human), beat and win): xp_race leaves
   no-shows out, as the rating does; a ranked self-test check (it fails without the fix).
4. **The test build id:** hub_check.sh said to build with `--build-id 0.9.0-alpha.dev+test`; the stub reads a race
   server's ids from its exe in the form `+<8 hex>`, so with `+test` every backcountry race's clients counted as
   another build (the gate's own start, no drop-in). The note says `+<fork8>` now.

**Seen and left:**
- **The queue leaves a fourth out.** The early start (3 or more searching, nobody else eligible and idle) took the
  three inside each other's windows and left a fourth outside them (RkRider4, mu 33.6, about 10 above the others)
  alone in the queue, twice; the 60 s fill did the same to 4 riders who searched a few seconds apart (the last one's
  window is 15 at the first one's 60 s, not yet unlimited). As 4.1 says; with few riders the fourth then waits for
  more searchers (a solo alone never gets the 3 min offer). ranked_check.sh's noshow case uses `--ai-fill 66` so its
  4 make one match. A question for the user: should the early start or the fill take every searcher once the
  windows are wide, or wait a few seconds for the last one's?
- The client's log says a ranked call-off is "nobody joined in time" (the toast is right); a ranked match.found logs
  "from quick match"; a placement match's change logs "+0: place +0, catch-up +0". Log lines only.
- SSX3_HUB_TEST's `profile:NAME` returns the cached profile (the tabs re-read after 60 s): a test step's limit.
- A called-off race keeps no race_riders rows (nobody rode): its no-shows are in the penalties only.
- The non-alpha stub reuses `runs/raceN_PORT` folders after a restart (a race server's log overwritten); the records
  and hub.log keep the facts. The check's script gives each run a fresh folder.

## 19. v3: one rating for every match (user, 2026-12-16)

The user's reasons: few players are expected, so one pool must not be split between casual and ranked. Deadlock
rates every match. Chess.com rates friendly games too. A big rating gap must pay almost nothing: a rider the model
expects to win 95 % of the time gains 5 points at most. Solo matches never count. Separate queues may come back
later. Decided by the user: the merge, two ratings (Race, and Trick for Jam and Showoff), private lobbies rated,
solo unrated, the setting to hide ranks, the gap rule. The rest was decided by me (the user may overrule).

### 19.1 What is rated
- **Rated:** every match with 2 or more humans, wherever it happens: Quick Match, private lobbies, each heat of a
  heats series, a Marathon. **Track Packs courses count** too.
  - A heat counts as its own race. Drop-ins are rated for the heats they ride.
  - A Marathon is one result: its final standings.
- **Not rated:** Free Ride; a match with 1 human (solo, AI riders only: AI riders are never rated); a race "Ended by
  the host"; a called-off or abandoned race.
- **Two ratings:**
  - **Race:** every race.
  - **Trick:** Slopestyle, Big Air and Super Pipe, as Jam (2-6) and Showoff (1v1).
  - The ladder keys are `race` and `trick`. The `showoff` key is renamed: schema 3 isn't deployed, so no live data
    moves.

### 19.2 Points (3.3 kept, plus the gap rule)
- **The formula stays.** 3.3's formula already weighs the result against expectation (s - lam x e). A 1v1 win by a
  95 % favourite paid about +6, and the hidden rating moves very little.
- **The gap rule:** when the model gave the winner P >= 0.95 of finishing ahead of every other rated human, their
  change is capped at **+5** in total (the pull included, the +3 minimum dropped). The losers' side follows 3.3.
  *Round RP (22):* a sole first under the cap still gains at least **+1**, so a win never loses points; a first
  place shared with another rider (a tie) gets no floor. *Round RP2 (23):* any place above the middle gains at least
  +1 and any below it loses at least 1; the exact middle is free.
- **Private lobbies: the boosting guard.** In a private lobby, farming a weaker rider already pays almost nothing.
  The risk is the other way: a strong friend losing on purpose, since upsets pay a lot. So, for each pair of
  riders, only the **first 5 private-lobby results a day** between them count. Bradley-Terry's update is a sum over
  pairs, so a pair past the limit simply drops out of both riders' update, and out of e and s.
  - Quick Match has no such limit: riders don't choose who they meet there.
  - Champion's gate (8 different opponents, 20 matches) stays.
- **Unchanged:** placement (5 rated matches per rating before the rank shows), seasons and the soft reset (3.4, 3.5).

### 19.3 Leaving and no-shows (replaces 3.6's queue penalties)
- **Leaving after the start:** in any rated match, you're rated last. *(Round DR1: also when the match ended without
  the leaver's rider, an estimated time in the standings: MODES_ONLINE.md 30.3.)* *(Round DR2: a rider the finish
  clock timed out is a did-not-finish like any other, tied last. An event stopped with no standings (the hub's limit, a
  crash) is rated among the riders who came home, when two or more did; the others are left out: MODES_ONLINE.md 31.4.)*
- **Cooldown (Quick Match only):** the 5 / 15 / 60 minute cooldown starts at the **second** leave in a day, so a
  first disconnect is forgiven. Private lobbies have no cooldown.
- **No-shows:** backing out after Match Found in Quick Match isn't rated and counts as a leave toward that
  cooldown. There is no RP loss: the -20 was there to stop dodging in ranked.

### 19.4 What goes, what stays
- **Goes:**
  - the level gate (everyone is rated from their first match; level 5 no longer "opens ranked");
  - the ranked +25 % XP (every rated match pays the same; solo stays at half rate, 5.1);
  - the Ranked tile and tab.
  - The Play tab's single Play button and Matchmaking sheet (HUB.md, round MM) list Race, Jam and Showoff, each with
    its rank chip. *Built in round MM (HUB.md 57):* the Trick chip reads the Showoff ladder until the profile has
    `trick`; the chips hide through `PcHubShowRanks()`, a stub until the setting comes. hub_stub's `--ranked-queue`
    is built (without it a ranked search is 503 `no_ranked`).
- **Behind the hub option `--ranked-queue` (off):** the ranked queue (4.1, 4.2: its windows, the early start, the
  unranked offer, duos and their 300 RP rule, SSX 3 courses only, contact on). Its code and self-tests keep working
  for a later separate ranked mode.
- **Quick Match matching is unchanged:** it fills with whoever is searching, and AI riders fill after a minute.
- **Stays:**
  - the rating model;
  - the rank names and badges, Champion;
  - the profiles in the game and on the website, and the website's ladders, named Race and Trick;
  - levels, XP, titles and frames.
- **"Show ranks"** (game settings, on by default; synced with the profile prefs if the client keeps them there):
  - Off hides every rank chip, the results' RP lines, rank toasts and the ladders in the game, for your own rank and
    everyone's.
  - The rating still runs. Levels and XP still show.
  - The website is unchanged: Hide my stats is a separate setting.

### 19.5 Backfill
The alpha's past online matches with 2 or more humans are replayed through the rating, oldest first, under these
rules, as 5.4 does for XP (if the history holds each match's finishing order; the round checks). Riders then start
0.9.0 with ratings, and those who rode 5 such matches are already placed.


## 20. As built: round UR (2026-12-16)

Section 19 built in the hub, ranked_sim.py, ranked_audit.py and ranked_check.sh (fork tools/online/). The game
client (Show ranks, Race / Trick labels, the results' lines) and the website (/ranked, /ranked/trick) are separate
rounds; the names they read are listed in the round's API note (kept with its patches).

### 20.1 What is rated, and how
- **Which matches:** a race with 2 or more humans at its start gets `race.ladder` (`rated_ladder`: Race events,
  Marathon and Track Packs races on `race`; Jam and Showoff on `trick`). Free Ride and test races (board_why "a
  test race": --test-force-event) get none. `race.ranked` now means the ranked queue's match only.
- **Results:** `ranked_results` gives one result per match, or one per heat of a heats series (`rating_events.heat`,
  0 for a whole match). In a heat:
  - a rider whose riding line shows the bot rode all of it (ride + idle 0) wasn't in it (a drop-in's earlier heats);
  - a rider left in that heat (rated last; a Showoff's 1v1 lost) when the bot crossed its finish (`auto`), drove its
    end (`race_heats.bot_end`, new) or rode over the bot's share (3.2); without riding lines, the race's
    `left_match` in its last heat;
  - DNFs last, the rest by the heat's place.
  A Marathon is a single result (its standings). A result with fewer than 2 riders is left out. A rider's
  `matches` (and so placement) count each heat result.
- **Ended by the host, called off, crashed:** not rated; `races.ranked` cleared. A finished match with no rated
  pair: "the day's limit".
- **The gap rule:** `ranked_apply` caps the change at +5 (no +3 minimum) for a rider nobody counted finished ahead of
  (ties for first included) whose pairwise P's product is >= 0.95 (`gap_p`, `gap_cap` in RANKED_PARAMS). Round RP
  (22): a sole first among them gains +1 at least (`gap_min`; `rp_points`).
- **The lobby guard:** for a private lobby's result, each pair's count of rated lobby results on that ladder and
  season in the XP day (10:00 UTC; `guard_day` 5) is read from rating_events (`ranked_guard_load`; voided matches
  out). A pair at 5 drops out of both riders' Bradley-Terry sums, s, e and W(n); a rider with no counted pair is
  left out (no event). Counts only grow among riders rated, so the live counts equal a replay's. Quick Match:
  no guard. Under Plackett-Luce a partial mask is ignored (the hub runs BT).
- **XP:** the ranked x1.25 and the level gate are gone (XP_TABLE; `ranked_gate` only gates the queue, and the
  profile's next unlock offers "Ranked" at level 5 only with `--ranked-queue`). A heats series' late joiner keeps
  the heats it rode (the race-level bot share now applies only to single-heat races).

### 20.2 Leaving and no-shows
- Quick Match: a leave (`left_match`) or a no-show writes a `penalties` row (rp 0). The cooldown is `QM_COOLDOWN_S`
  (0, 300, 900, 3600) by the rider's penalties in the last 24 h (rolling): the first is forgiven.
  `qm_cooldown_check` refuses a Quick Match search with 409 `cooldown` (`until`), or 409 `party_cooldown` for a
  party member's. A no-show is never rated and loses no RP; its results line `{"no_show": true, "change": null}`.
- Private lobbies: no penalty rows, no cooldown.
- The ranked queue's matches (`--ranked-queue`) keep v2's rules (cooldown from the first, -20 RP placed no-show).
- `min_humans` is 1 for a rated non-queue race, so the server logs no-shows; a race nobody joins is called off.

### 20.3 Ladders, data, the queue option
- Keys `race` and `trick`; `showoff` read as `trick` for one release (GET /v1/ranked/showoff, the internal mirror,
  the queue's body). The profile's `ranked.trick`, `ranked.season.riders.trick`; `ranked_level` and the `locked`
  state are gone. `recent[]`'s `ranked` is set for every rated match, its RP fields summed over a series' heats.
- results.db (schema 3, migrated on open by `Records.migrate_ur`): `rating_events.heat` (UNIQUE run_key, heat,
  account_id), `race_heats.bot_end`; `showoff` renamed `trick` in ratings, rating_events, penalties, races.ranked
  and seasons.params' mu_at_0_ladder. The fixture replays its seasons in time order at its end.
- Round MM's `--ranked-queue` (off: a ranked search answers 503 `no_ranked`): its code is untouched but for the
  `showoff` alias in its searches and picks and the cooldown check in the Quick Match paths (solo and party).
- The hub's log line is now `race N: ladder LAD (SEASON): rated: ...` / `not rated (WHY)`.

### 20.4 Backfill (19.5)
`ranked_backfill` (once per file, meta `ranked_backfill`, after the XP backfill) marks every past finished match
with 2+ accounts, not Free Ride, not a test, with its ladder and season (the epoch's, else the open one), then
replays each season. The history holds each match's finishing order (race_riders, race_heats), so nothing is
missing. Counts: the pre-v3 fixture (round R4's file): 15 matches rated (with its 8 queue matches: race alpha 18,
race preview 2, trick 3), 60 riders, 3 placed, 9 rows renamed showoff -> trick. The box's history: no private copy
exists on this PC (round R1's was deleted), so its count comes at the deploy (the hub logs it).

### 20.5 ranked_sim.py, ranked_audit.py, ranked_check.sh
- ranked_sim.py: `rate(..., mask)`, `play(..., mask)` (v3's pairwise s, e, n), `points(..., capped)`,
  `guard_mask` / `guard_count`, Params `gap_p`, `gap_cap` (None: v2), `guard_day`; the `v3` tables (11.8).
- ranked_audit.py: results keyed by (run_key, heat); lobby results through the guard; a season carried from
  another starts from the soft reset; XP without x1.25; rules: Quick Match penalties (none for a first), none in a
  lobby, the queue's v2 rules accepted. On the fixture its ratings part differs only where a deleted rider's events
  are gone (races 3 and 15), and its XP part fails as before UR (the fixture's made-up riding lines).
- ranked_check.sh: the hub with `--ranked-queue --code K7M2QA`; new cases `qm` (a Quick Match race of 3),
  `jam` (a Quick Match Big Air Jam of 3) and `lobby` (a private lobby race of 2); the queue's cases as before
  (Showoff on the `trick` ladder). Ridden with 0.9.0-alpha.dev+d8c58016 builds (a client from before round MM: its
  single-pick searches): every check ok, ranked_audit.py RESULT OK (a QM race of 3, a 2-heat Big Air Jam rated per
  heat on `trick`, a lobby race of 2 through the guard), the public reads agree. A client from before this round
  reads `trick` as Race, so the trick matches' client checks accept any ladder word (the hub's log line names it).

### 20.6 Decisions made here (the user may overrule)
- Every heat of a heats series is rated, Quick Match's 2-heat trick matches too.
- The lobby guard counts per ladder and season, in the XP day.
- Quick Match's cooldown counts penalties in a rolling 24 h; lobbies have none.
- The gap cap applies to riders tied for first too.
- Test races are unrated; a rated race's `min_humans` is 1.
- Show ranks is the client's own setting: the profile prefs carry no display flags.
- The ranked queue's matches keep v2's penalties.

### 20.7 The client (round URC, 2026-12-16)
The game client's side of section 19 (fork pc/hub only; HUB.md 59).
- **Show ranks** (default on): the Profile tab's Account section, beside Hide my stats; kept in pc/hub.txt
  (`show_ranks`), not on the hub (20.6). Off hides, for every rider: the rank chips (the Play tile, Matchmaking's rows,
  Match found's line-up, the results), the results' RP and "Not rated" note, the rank toasts, the profile's rank rows
  and "Ranks this season", the matches' RP chips and the detail's RP line, other riders' sheets' ranks. Levels, XP and
  records still show; the hub still sends everything (the client only draws less). The test step `ranks:0|1`.
- **Trick:** the hub's `trick` read everywhere a ladder is (match.found `ladder` / `ranked`, the profile's
  `ranked.trick` and `season.riders.trick`, recent rows' `ranked`, race.results' `ranked.ladder`), an older hub's
  `showoff` too; requests send `trick`. "Trick" wherever a rating is named (the profile's rows, toasts "Placed: Gold II
  (Trick)", the match detail's "rated: Trick"); the Showoff format keeps its name.
- **Every rated match:** race.results' `ranked` block (Quick Match, private lobbies, each heat) gives the rank lines,
  chips and toasts; match.found's new `ladder` shows the line-up's chips on any rated match. The separate queue's
  after-match path (no vote, Search ranked again, a call-off back to the search) keys on `PcHubLastRace::rankedQueue`
  (match.found's `ranked`) instead. A rated match left unrated says "Not rated" (with the hub's reason where the row
  has room: "Not rated: the day's limit"); Free Ride, solo and a host's end show nothing.
- **Texts:** the profile's level gate ("Locked: level 5") and RANKED badge are gone; a `locked` block reads as
  unranked. Quick Match's 409 `cooldown` / `party_cooldown`: "Matchmaking cooldown". The ranked queue's texts (its
  level gate, "Ranked cooldown", search rows) stay for `--ranked-queue`; with the hub's queue off nothing reaches them.
- **Checks:** the gates; elf_check; Linux 4:3 dumps with Show ranks on and off; the Linux loopback against round UR's
  hub (ranked_check.sh's qm and jam cases with 2 humans: a rated Quick Match race, a Big Air Jam on Trick,
  ranked_audit.py OK): HUB.md 59. The Windows D3D11 dumps wait (WSL interop was down).

## 21. LM: the Last match panel, Freestyle, divisions upward (round LM, 2026-12-17)

The user's notes on the results screen's Last match panel (2026-12-17, with a mockup: Race over 3 heats, a 2-heat Jam,
a Showoff, Show ranks off with a level up) and two renames that reach the hub and the website. HUB.md 60 (the game
and the hub), WEB.md 6.15 (the website).

### 21.1 The names
- **Freestyle** is the second ladder's name and key (was Trick, `trick`; v2's Showoff, `showoff`): the trick events
  in general. Slopestyle is a course type, Showoff and Jam are modes (formats), Freestyle rates them both.
- **The divisions count upward:** I the tier's first 100 RP, III its best (Bronze I is 0-99 RP, Diamond III
  1400-1499, Champion's gate stops at Diamond III). The badges' pips match (I one, III three). The RP and every
  threshold are unchanged: no rider's rank moves, only its numeral (3.1).

### 21.2 The hub (hub_stub.py)
- `LADDERS = ("race", "freestyle")`. On open, `Records.migrate_lm()` turns every `trick` or `showoff` ladder value
  into `freestyle` in one transaction (ratings, rating_events, penalties, races' `ranked`, a season's per-ladder
  parameters), logs "records: round LM: the ladder trick renamed freestyle (N row(s))" when it changed anything, and
  is a no-op after (0.9.0's box has `trick` rows: the next hub release migrates them on its first start).
- For one release the hub reads `trick` and `showoff` wherever a client names a ladder (`LADDER_ALIAS`: the queue,
  /v1/ranked/{ladder}, the internal API's ladder); it writes and sends `freestyle` only.
- `rank_label()` numbers upward; the profile's `division` field is 1 (I) .. 3 (III).
- race.results rows carry `best_heat` (a race's fastest finished heat in ms, a trick event's best heat score; null
  without one); a Showoff's or Jam's `match` block keeps `scoring`, `heats` and `played` beside its result (so the
  client can name the columns).

### 21.3 The Last match panel (the game client)
- **Header:** "TRACK  -  MODE" (Race, Jam, Showoff; a Marathon's "Peak 2 Race"), no outcome words; a short second
  part, after a dot, only where it says something: "3 heats", "Slopestyle, 2 heats", "Big Air". Dropped when a long
  Track Packs title needs the room.
- **Rows:** place, colour bar, then the rank's badge and RP change ("+20" green, "-3" red; a placement rider the
  unranked badge and "1/5"; "Placed", "No-show"), then name, character and the AI / AUTO tag. No rank words. Show
  ranks off (or an unrated match) drops the column, the names move left.
- **Columns:** one match, one column (TIME or SCORE). Over heats, what it was scored by (TOTAL TIME; a trick event's
  TOTAL, or BEST HEAT when it was scored by the best heat) and then each rider's BEST HEAT, unless the first column
  already is it. Show gaps changes the first column only.
- **Record stamp:** a run that set a place on the course's board (`new_best`) gets a small slanted stamp ("#2
  Record", "#2" where the column is narrow) over the top-right of the value that set it (the best heat's when there
  are heats); your stamp opens the board (was the "#N" chip).
- **XP:** the level bar holds the match's XP: the part you had (orange), the gain (lime) growing from it, "+282 XP"
  beside the bar, then your XP into the level; "LEVEL UP" after the level when it rose. No XP chip on the rows.
- The card is 40 px wider at 16:9 (the Riders panel 40 narrower), 64 wider at 4:3, 24 taller.

### 21.4 Decisions made here (the user may overrule)
- A stamp only for a board place this match set (`new_best`); a rider's older board place gets nothing (the old
  "#N" chip), so a busy race shows at most the new places.
- Points keep the game's style without thousands separators ("99400 pts"; the mockup had "96,420 pts").
- "Show ranks off" is not written on the panel (the mockup's sub-line was its annotation).
- The hub sends no `trick` copy of the profile's keys: a 0.9.0 client reads its Freestyle rank as unranked until it
  updates (the build gate makes the release's client the one that plays).

## 22. Round RP: a lopsided win lost points (2026-12-20)

The play-test report: first place in a 1v1 Jam (Pipedream), and both riders lost 3 RP. The box's results.db (read by
the coordinator, read-only; the two riders' `ratings` rows and their last 30 `rating_events`, no names) shows the
last five 1v1 Jams between the same two riders on the Freestyle ladder, the favourite first in each, all the same
shape: the winner 1452 -> 1421 RP while their hidden mu rose 39.82 -> 40.43; the runner-up 151 -> 136.

### 22.1 The numbers, reproduced
hub_stub.py's own `wl_rate`, `rp_target` and `rp_points` on each event's mu0, sigma0 and rp0 give every change, place
part and catch-up part exactly as stored (and walking the five through `ranked_apply` from the first one's ratings
ends at the box's rows: 1421 and 136 RP, mu 40.43 and 11.55, sigma 4.99 and 4.83).

| Match | the winner's P | winner: RP / target | place + pull = raw | winner's change (place, catch-up) | runner-up: RP / target | place + pull = raw | runner-up's change |
|---|---|---|---|---|---|---|---|
| 1 | 0.953 | 1452 / 1348 | +5.76 - 15.60 = -9.84 | -10 (+6, -16) | 151 / 230 | -5.76 + 11.84 = +6.08 | -3 (-6, +3) |
| 2 | 0.955 | 1442 / 1353 | +5.72 - 13.35 = -7.63 | -8 (+6, -14) | 148 / 225 | -5.72 + 11.60 = +5.88 | -3 (-6, +3) |
| 3 | 0.956 | 1434 / 1358 | +5.68 - 11.39 = -5.71 | -6 (+6, -12) | 145 / 221 | -5.68 + 11.35 = +5.67 | -3 (-6, +3) |
| 4 | 0.957 | 1428 / 1363 | +5.65 - 9.79 = -4.14 | -4 (+6, -10) | 142 / 216 | -5.65 + 11.16 = +5.51 | -3 (-6, +3) |
| 5 | 0.959 | 1424 / 1367 | +5.62 - 8.50 = -2.88 | -3 (+6, -9) | 139 / 212 | -5.62 + 10.97 = +5.35 | -3 (-6, +3) |

(The target is from the rating after the match, as 3.3 and ranked_sim.py have it.)

### 22.2 Each term in plain words
- **The place term**, W(n) (s - lam e): W(2) = 18, s = +1 for first of two, and e = 2P - 1 = +0.917 because the model
  was 95.9 % sure of this result; with lam 0.75 that is 18 x (1 - 0.69) = +5.6. A heavy favourite's expected win is
  worth little: 19's "a big gap pays almost nothing", as designed.
- **The catch-up (the pull)**, alpha (target - RP): 15 % of the gap between the RP and where the hidden rating points,
  target = 40 x (mu - 6.25) (3.1). The winner's mu 40.43 points at 1367; their RP 1424 sat 57 above it, so -8.5.
- **Why the winner's RP sat above the target:** earlier that day a 4-human Jam in which both of the pair did not
  finish (tied last) dropped the winner's mu 45.09 -> 39.82: the target fell 211 RP (1554 -> 1343) but the RP only 52
  (place -28, catch-up -24), because the pull closes 15 % of the gap a match. The five 1v1s began 109 RP above the
  target, and each one's +5.6 place term was smaller than the pull (-16 .. -8.5). (Two days before, the same cap held
  this rider about 50 RP below the target: wins at +5, catch-up 0.)
- **The clamp:** 19.2's gap rule (P >= 0.95 of finishing ahead of everyone) caps the change at +5 and drops 3.3's +3
  minimum. Nothing else stopped a negative total, so -3, shown as "place +6, catch-up -9" (the catch-up is the rest of
  the change after the rounded place term).
- **The runner-up:** place -5.6 (an expected loss costs little), the pull +11 (RP 139 sat 73 below its target 212):
  +5 raw, then 3.3's last-place clamp makes it -3 (catch-up shown +3: the pull less the clamp). A loss never gains: as
  designed.
- **Sigma stays near 5** (54 matches; a settled rider's is about 1.75-2.2). Not a bug: results this lopsided carry
  little information (Delta has p (1 - p), about 0.04), and tau (0.2 a match) and tau_idle (1.0 a week) add back as
  much. Played on with the favourite winning every time, this pair's sigmas stay 4.6-5.1 for 400 matches (an even pair
  settles at 2.2). So one upset or DNF moves this rider's mu by about 5 (200 RP of target), and the RP follows over
  several matches. That is the drift's mechanism; the update is Weng and Lin's, doing what it should.
- **Checked and not the cause:** the pull's sign; its scale (40 RP a point of mu from 6.25: the season's mapping,
  the Freestyle ladder not re-centred); the target's quantity (the new mu, k 0); a Jam or 2-human special case (a 1v1
  Jam is rated as any 2-human result, W(2) = 18); the expected term (e = 2P - 1 exactly).

### 22.3 Bug or design
The code does what 19.2 and 20.1 say, so it is no slip in the code; it is a gap in v3's rule. 3.3 promised that a
sole first place gains (at least +3) and a last place loses (at least 3), so that a result's sign never runs the
wrong way "with 3 humans or in a 1v1". Round UR's gap rule dropped the +3 minimum so that a 95 % favourite would gain
"5 points at most" (the user, 19), and left no floor at all: the pull could then turn a win into a loss. The user's
intent, a big gap paying almost nothing, is a small gain, not a loss. RANKED.md's promise, like most displayed-points
systems', is that a win never loses points and a loss never gains, for the sole first and last places; the middle
places of 4-6 humans follow expectation (3.3; 22.5).

### 22.4 The fix (fork tools/online: hub_stub.py, ranked_sim.py)
- **The rule:** under the gap rule a sole first place gains at least **+1** (`gap_min` 1 in RANKED_PARAMS and
  ranked_sim's Params; None gives round UR's rule, for comparisons). The +5 cap stays, and so does the +3 minimum for
  every other sole first; a last place still loses at least 3. A shared first place (a tie, the cap's other case)
  and the middle places are unchanged, and the hidden rating doesn't change at all.
- **The guarantee:** in `rp_points` a sole first's floor (+3, or +1 under the cap) comes after the cap and the
  last-place clamp (-3) after that, then RP never below 0: in every rated result a sole first gains at least +1 and a
  last place never gains (-3, or the rest of an RP under 3).
- **The cost:** a favourite whose RP sits above its target keeps it there longer while it keeps winning capped
  matches (the floor holds the pull back). In the box's pair, 30 straight wins from these ratings end 32 RP above the
  target instead of 21, the RP 11 higher (1482 against 1471; UR's rule paid -10 .. 0 for the first nine wins and +1
  .. +3 after). Farming a far weaker rider settles at +1 a win (11.8: +69 after 50 wins at a 25-point gap, was +55).
  In the census below the best quarter sits 1-5 RP further above its target, the division error unchanged.
- **Seasons:** a season's stored parameters without `gap_min` (the alpha's) take the default: the floor applies to
  the live season's matches from the deploy on, and to any replay of the season (22.6).
- **Self-tests:** the hub's rated self-test (its part 7b): the box's five matches through `rp_points` with UR's rule
  give the box's exact numbers, with the floor +1 each (catch-up -5) and the runner-up's -3 unchanged; walked through
  `ranked_apply` from the first one's ratings, UR 1452 -> 1421 and round RP 1452 -> 1457, the runner-up 151 -> 136
  under both, the hidden ratings equal (and the box's to 0.01); a capped draw gets no floor; a 3-human capped sole
  first +1. ranked_sim.py's self-test: the same walk and the draw.

### 22.5 The simulation (ranked_sim.py `signs`, also in `all`; `--reps 40 --seeds 3`)

Both rules on the same simulated riders (common random numbers); v3 is round UR's rule, with no floor.

**The box's lopsided 1v1** (the pair's ratings before the first of the five: the winner mu 39.82, sigma 5.06, RP
1452, its target 1343; the runner-up mu 12.12, RP 151; the hidden ratings move alike under both rules):

| Rule | the winner's changes | the winner's RP after | the loser's changes | the loser's RP after |
|---|---|---|---|---|
| v3 (round UR: no floor) | -10 / -8 / -6 / -4 / -3 | 1421 | -3 / -3 / -3 / -3 / -3 | 136 |
| round RP (+1 at least) | +1 / +1 / +1 / +1 / +1 | 1457 | -3 / -3 / -3 / -3 / -3 | 136 |

**A lopsided first place with the winner's RP on or above its target** (settled riders, sigma 1.75; each cell the
winner's change, v3 / round RP; the losers' changes are the same under both; P the model's chance of finishing ahead
of every other human):

| Lobby | the winner's gap (mu) | P | RP on target | 25 above | 50 above | 100 above | 150 above |
|---|---|---|---|---|---|---|---|
| 1v1 | 20 | 0.958 | +5 / +5 | +2 / +2 | -2 / +1 | -9 / +1 | -17 / +1 |
| 1v1 | 30 | 0.991 | +5 / +5 | +1 / +1 | -3 / +1 | -10 / +1 | -18 / +1 |
| 3 humans | 25 | 0.961 | +5 / +5 | +2 / +2 | -2 / +1 | -9 / +1 | -17 / +1 |
| 3 humans | 35 | 0.992 | +5 / +5 | +1 / +1 | -2 / +1 | -10 / +1 | -17 / +1 |
| 6 humans | 35 | 0.979 | +5 / +5 | +3 / +3 | -1 / +1 | -8 / +1 | -16 / +1 |
| 6 humans | 45 | 0.996 | +5 / +5 | +3 / +3 | -1 / +1 | -8 / +1 | -16 / +1 |

**The sign of a result's change, alpha-sized populations on both ladders:** 8 or 12 riders, true skills spread 1-3
beta (3 beta: pairs as lopsided as the box's), 14 days online with chance 0.6, 6 rounds a day of random groups (Race:
2-6 humans; Freestyle, "Trick" in the table: half Showoff 1v1, half Jam 2-6), DNFs 3 %, leavers 1 %. Placed results
only. "Lost points": a sole first's change below +1; "gained": a last place's above 0. Above / below the middle (4-6
humans): the results 3.3 lets the pull or the lobby's strength turn, in brackets the part the pull (or a clamp)
turned with the place term alone keeping the place's sign. Best quarter: RP minus the hidden rating's target over
the quarter of riders with the best true skill, at the end; the division error as in 11.8.

| Ladder | riders, spread | rule | sole firsts | ... lost points | ... capped | ... floored to +1 | lasts that gained | above the middle that lost | below that gained | best quarter's RP - target | division error |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Race | 8, 1 beta | v3 (UR) | 105 +-2 | 0.4% +-0.1 | 2.3% +-0.3 | 0.0% | 0.0% | 20.6% +-0.3 (10.1% +-1.1) | 34.1% +-0.6 (18.5% +-1.4) | +27 +-3 | 0.84 +-0.02 |
| Race | 8, 1 beta | round RP | 105 +-2 | 0.0% | 2.3% +-0.3 | 0.5% +-0.1 | 0.0% | 20.6% +-0.3 (10.1% +-1.1) | 34.1% +-0.6 (18.5% +-1.4) | +28 +-3 | 0.84 +-0.02 |
| Race | 8, 3 beta | v3 (UR) | 105 +-1 | 2.1% +-0.4 | 12.9% +-0.4 | 0.0% | 0.0% | 21.9% +-1.6 (11.6% +-1.8) | 39.1% +-1.5 (18.9% +-0.4) | +32 +-7 | 1.28 +-0.09 |
| Race | 8, 3 beta | round RP | 105 +-1 | 0.0% | 12.9% +-0.4 | 2.6% +-0.6 | 0.0% | 22.0% +-1.7 (11.8% +-1.8) | 39.1% +-1.5 (18.9% +-0.4) | +37 +-8 | 1.28 +-0.09 |
| Race | 12, 2 beta | v3 (UR) | 149 +-0 | 2.1% +-0.2 | 10.0% +-0.7 | 0.0% | 0.0% | 23.2% +-0.4 (11.7% +-0.6) | 38.7% +-1.9 (18.1% +-0.7) | +33 +-3 | 0.84 +-0.02 |
| Race | 12, 2 beta | round RP | 149 +-0 | 0.0% | 10.0% +-0.7 | 2.5% +-0.3 | 0.0% | 23.3% +-0.5 (11.8% +-0.6) | 38.7% +-1.9 (18.1% +-0.7) | +36 +-3 | 0.84 +-0.02 |
| Trick | 8, 1 beta | v3 (UR) | 130 +-2 | 0.7% +-0.1 | 4.8% +-0.4 | 0.0% | 0.0% | 18.8% +-0.9 (9.3% +-0.8) | 33.3% +-0.7 (17.4% +-1.3) | +25 +-1 | 0.88 +-0.05 |
| Trick | 8, 1 beta | round RP | 130 +-2 | 0.0% | 4.8% +-0.4 | 0.8% +-0.2 | 0.0% | 18.8% +-0.9 (9.3% +-0.7) | 33.3% +-0.7 (17.4% +-1.3) | +26 +-1 | 0.89 +-0.05 |
| Trick | 8, 3 beta | v3 (UR) | 131 +-0 | 2.1% +-0.1 | 16.6% +-0.8 | 0.0% | 0.0% | 19.9% +-2.0 (9.5% +-1.2) | 38.9% +-2.1 (18.8% +-1.5) | +14 +-5 | 1.22 +-0.08 |
| Trick | 8, 3 beta | round RP | 131 +-0 | 0.0% | 16.6% +-0.8 | 2.6% +-0.1 | 0.0% | 20.1% +-2.1 (9.6% +-1.2) | 38.9% +-2.1 (18.8% +-1.5) | +18 +-7 | 1.22 +-0.08 |
| Trick | 12, 2 beta | v3 (UR) | 189 +-2 | 2.3% +-0.1 | 14.5% +-0.3 | 0.0% | 0.0% | 21.3% +-1.5 (9.9% +-0.5) | 38.1% +-0.7 (18.9% +-1.3) | +20 +-5 | 0.86 +-0.01 |
| Trick | 12, 2 beta | round RP | 189 +-2 | 0.0% | 14.5% +-0.3 | 2.8% +-0.1 | 0.0% | 21.5% +-1.5 (10.0% +-0.5) | 38.1% +-0.7 (18.9% +-1.3) | +24 +-6 | 0.86 +-0.01 |

Reading: under v3 as built 0.4-2.3 % of sole first places lost points (the lopsided populations most), none under
round RP, which holds 0.5-2.8 % of sole firsts at +1; no last place gained under either. The second table shows the
threshold: a capped winner's change turns negative once its RP sits more than 35-40 above its target (a place term of
+5 to +6 against 15 % of the gap). The middle places: 19-23 % of results above the middle lose and 33-39 % below it
gain, about half of each because of the pull and the rest the lobby's strength. That is more than 3.3's 10 %, which
was measured in matched queues of settled riders: the alpha's lobbies mix skills at random, and riders place below
their target (3.4) and climb. It is 3.3's design, and the fix leaves it (Q-RP2). The best quarter's offset and the
division error move within the seeds' spread. `all`'s other tables: six rows moved by the floor (11.8's note).

### 22.6 Existing players' RP: the options (the user decides; nothing is applied)
The fix changes no stored number. Only riders who had a capped sole first that paid less than +1 are affected: on
the box at least the five wins above (31 RP under what the floor gives: 1421 against 1457); events outside the
coordinator's copy are unknown, and a dry run lists them.

1. **Leave as is.** No data change; the floor counts from the deploy, and the past events keep their -10 .. -3. The
   catch: the alpha season's stored parameters have no `gap_min`, so the next replay of the season (a void through
   `ranked void`, `ranked replay`, `--ranked-replay`) recomputes the past with the floor, which turns this into
   option 2 at that moment. Keeping option 1 through replays needs an effective date for the rule (a season
   parameter such as `gap_min_from`, the floor only for matches that ended after it, honoured by the replay and
   ranked_audit.py): a small follow-up, not built.
2. **Recompute from the stored matches with the new rule** (recommended). The tool exists (7.3): after a backup
   (`ssx3-ops backup`), `sudo ssx3-ops admin ranked replay alpha --dry-run` prints each rider ladder's before and after
   and writes nothing; `ranked replay alpha` then rewrites the season's `ratings` and the numbers of its
   `rating_events` (nothing else: the matches, voids and XP stay) and reloads the hub's memory. Expected: only riders
   with a capped first below +1 change, upward (this winner about +36 from these five alone, and later matches' pull
   adjusting), and their history shows +1 for those wins; no hidden rating moves. If the dry run lists other riders,
   or changes beyond RP, stop: something else differs from the live walk.
3. **A one-time catch-up.** Add to each affected rider's RP the difference option 2's dry run shows, without
   rewriting the events. Option 2's final RP, but the events no longer add up to the RP, and the next replay
   recomputes them anyway (landing on option 2's numbers). Making replays honour it needs a stored adjustment (like
   the no-show penalty rows) and its code: not built. Not recommended.

### 22.7 Questions for the user
- **Q-RP1, existing RP:** 22.6's options. **Decided (the user, 2026-12-20): 1, leave as is** (no replay; a later
  season replay recomputes the past with the rules then in force, accepted).
- **Q-RP2, the middle places** (**decided 2026-12-20:** RP rises for any place above the middle and falls for any
  below it; only the exact middle swings with the lobby and the hidden rating, which keeps its own update: round RP2): 3.3 lets the pull or the lobby's strength turn a middle place's sign (19-23 % above
  the middle, 33-39 % below, in the alpha's lobbies: 22.5). Keep (recommended: a rider's 2nd of 6 against a much
  weaker lobby is a result below what the ratings expected), or never let the pull alone turn it (0 at least above
  the middle when the place term is positive, 0 at most below when it is negative)? Not built. **Built as the user
  decided: round RP2, section 23.**

### 22.8 Checks
- `hub_stub.py --self-test`: every suite OK (exit 0), the rated suite's part 7b included. `ranked_sim.py self-test`:
  all passed (3 new checks). `all --reps 40 --seeds 3` before and after: six rows moved (11.8's note) and the `signs`
  tables above.
- `ranked_check.sh --cases qm,jam,lobby` on Linux loopback (this round's hub; host and server built from fork
  0cbc21ca, 0.9.6-alpha.dev): 13 checks ok, ranked_audit.py OK (it replays with ranked_sim's floor), the public reads
  agree. New riders' matches never reach the gap rule (it takes about 8 divisions of gap), so this checks the path
  end to end and the self-tests check the floor. The script's build id: the exe also holds pc/hub/hubfake.cpp's
  replay test id `0.9.1-alpha+0f0f0f0f` (since round RP3) and ranked_check.sh took the first id it found, so the hub
  refused every client; it now takes the id of the checkout's tools/pc/VERSION first.
- The website's fixture (`hub_stub.py --fixture --fixture-packs`): its ratings and rating events are the same before
  and after (no capped win below +1 in it), so web/build.sh's data doesn't move.
- The box: untouched; its numbers are the coordinator's read-only copy of the rows (no names or ids).

## 23. Round RP2: RP follows the half you finished in (the user's rule, 2026-12-20)

The user's answer to Q-RP2 (22.7), paraphrased: the visible rating (RP) only ever rises for a rider in the top half of
the placings and always falls for one in the bottom half; the exact middle can swing either way, with the lobby's
strength and the hidden rating. The hidden rating (mu, sigma) keeps adjusting however is best for skill, since nobody
sees it; RP is nudged toward it, but its direction always matches how the rider placed. Being 2nd of 6 when heavily
favoured and still losing points feels bad. With Q-RP1 (22.6): existing riders' RP stays as it is, with no effective
date (a later replay of the season recomputes the past with the rules then in force).

### 23.1 The rule (fork tools/online: ssx3hub/ranked_rating.py `rp_points`, ranked_sim.py `points`)
With s the place score among the n rated humans (3.3; tied places share their mean):
- **s > 0, above the middle: the change is +1 at least.**
- **s < 0, below the middle: -1 at most**, except that RP never goes below 0 (at 0 a loss still costs nothing).
- **s = 0, the exact middle** (3rd of 5, 2nd of 3, or ties averaging to it, such as two riders tied 2nd of 4): **not
  clamped**, as before: the lobby's strength and the pull decide (a favourite above its target loses, an underdog
  below it gains).
- **The stricter clamps stay:** a sole first gains +3 at least, a heavy favourite's capped one +1 to +5 (19.2: round
  RP's `gap_min` is now implied by the rule; it stays its own parameter), a last place loses 3 at least, no step
  beyond 60, never below 0. A 1v1 and 3 humans change in practice not at all: their places are a first, a last or
  the exact middle (ties happen only for last, or as a 1v1's draw).
- **The order in `rp_points`:** the formula, rounded; the gap rule's +5 cap; the sole first's minimum; the halves (+1,
  -1); the last place's -3; the 60 step; the 0 floor.
- **The hidden rating's update is unchanged** (3.2), and so is the pull: every result still carries alpha (target -
  RP); the rule only holds a result at +1 or -1 where the pull or the lobby's strength would turn it the wrong way.
- **A season parameter:** `half_min` 1 (the hub's RANKED_PARAMS and ranked_sim's Params; None gives round RP's rule,
  for comparisons). The alpha season's stored parameters lack it, so it takes the default: on for the alpha season's
  matches from the deploy on, and in any replay of the season (Q-RP1: no effective date). A season opened later
  stores it. ranked_audit.py replays with ranked_sim's rule, so on a file rated before the deploy it reports the
  matches where a middle place turned.
- **The two parts shown** (3.3's "place +X, catch-up -Y"): the place part is the formula's first term, rounded,
  **held to the place's half** (+1 at least above the middle, -1 at most below it), so the lobby's strength never
  shows a 2nd of 6 as a loss; the catch-up part is the rest (the pull and any clamp), and the two add up as before.
  A favourite's 2nd of 6 with its RP above the target (place term -2, pull -8) shows "+1 (place +1, catch-up +0)",
  not "(place -2, catch-up +3)", whose +3 would read as an RP below the skill. The website (ProfileText's
  RecentChange) and the game's Last match panel show the stored parts and need no change; past rating events keep
  theirs.

What a rider sees (ranked_sim.py `signs`; settled riders, sigma 1.75, against equal others at mu 25; each cell round
RP / round RP2; "50 above": the RP 50 above where the hidden rating points, as an upset or a DNF leaves it):

| Lobby | you (mu) | your RP | your e | 1st | 2nd | 3rd | 4th | 5th | 6th |
|---|---|---|---|---|---|---|---|---|---|
| 6 humans | 35 | on target | +0.65 | +16 / +16 | +2 / +2 | -11 / +1 | -24 / -24 | -37 / -37 | -51 / -51 |
| 6 humans | 35 | 50 above | +0.65 | +8 / +8 | -5 / +1 | -18 / +1 | -32 / -32 | -45 / -45 | -58 / -58 |
| 6 humans | 40 | 50 above | +0.83 | +4 / +4 | -10 / +1 | -23 / +1 | -36 / -36 | -50 / -50 | -60 / -60 |
| 6 humans | 15 | on target | -0.65 | +51 / +51 | +37 / +37 | +24 / +24 | +11 / -1 | -2 / -2 | -16 / -16 |
| 6 humans | 15 | 50 below | -0.65 | +58 / +58 | +45 / +45 | +32 / +32 | +18 / -1 | +5 / -1 | -8 / -8 |
| 6 humans | 10 | 50 below | -0.83 | +60 / +60 | +50 / +50 | +36 / +36 | +23 / -1 | +10 / -1 | -4 / -4 |
| 5 humans | 35 | 50 above | +0.65 | +7 / +7 | -8 / +1 | -23 / -23 | -38 / -38 | -53 / -53 | - |
| 5 humans | 15 | 50 below | -0.65 | +53 / +53 | +38 / +38 | +23 / +23 | +8 / -1 | -7 / -7 | - |
| 4 humans | 35 | 50 above | +0.65 | +5 / +5 | -12 / +1 | -30 / -30 | -48 / -48 | - | - |
| 4 humans | 15 | 50 below | -0.65 | +48 / +48 | +30 / +30 | +12 / -1 | -5 / -5 | - | - |

### 23.2 Zero-sum, inflation and drift
3.3's "zero-sum before the pull" and 11.4's "no inflation" rested on the pull settling every rider's RP at a steady
offset from its target. The halves change that on each side: they lift exactly the results where the pull or the
lobby's strength pointed against the place (a favourite's 2nd or 3rd of 6 with its RP above the target gains +1
instead of losing 5 to 23; an underdog's 4th or 5th of 6 below its target loses 1 instead of gaining 5 to 23). So RP
now comes down only in results below the middle and goes up only in results above it. A strong rider whose hidden
rating drops (a DNF or an upset: sigma stays near 5 in lopsided lobbies, 22.2) and who keeps finishing in the top
half keeps its RP above the target until a result below the middle; the pull no longer settles a top-half favourite at
its target. Across a lobby the lifts (mostly favourites') and the cuts (mostly underdogs') cancel on average: no
inflation, a wider spread.

Measured (`ranked_sim.py signs`, also in `all`; `--reps 40 --seeds 3`; the rules on the same simulated riders):
- **Signs:** under round RP 19-23 % of the results above the middle lost points and 29-39 % of those below it gained;
  under round RP2 none. The rule holds 23-29 % of the results above the middle at +1 and 35-42 % of those below it at
  -1 (round RP: 1-4 %, by chance). The exact middle, the firsts and the lasts: unchanged.
- **Inflation: none.** The mean of RP minus the target over every placed rider moves by under 1.5 RP (the seeds'
  spread 0.5-1.7). A season's mean RP (11.4, fixed skills) is the same at 40, 80 and 150 matches (12 riders: 744 /
  741 / 738 against 745 / 741 / 738) and 4-5 lower at 10: a newly placed rider below its target no longer gains for a
  place below the middle.
- **Drift:** the best quarter sits 6-19 RP further above its target (+25 .. +55 in the alpha-sized populations, was
  +18 .. +37) and the worst quarter 4-15 further below; the mean gap grows by 4-9 RP, and the share of riders shown
  another division than their hidden rating's by 1-6 points. In matched queues of settled riders (11.5's sweep,
  23.4) the best quarter sits +30 above its target (+-3), not +20.
- **It doesn't grow:** over six weeks the offset is smaller than over two (+30 against +42), as under round RP (+21
  against +28): the ratings settle.
- **Accuracy:** the division error against the riders' true skill doesn't move (0.63-1.25 against 0.63-1.28, within
  the seeds' spread; 11.5: 0.65 at 80 matches under both). RP lagging a hidden rating that one DNF dropped is no
  further from the true skill: the drop was mostly noise.

The census (8 or 12 riders, true skills spread 1-3 beta, 14 days (one row 42) online with chance 0.6, 6 rounds a day
of random groups: Race 2-6 humans; Trick half Showoff 1v1, half Jam 2-6; DNFs 3 %, leavers 1 %; placed results only.
"Lost": a change below +1 for a sole first; "gained": above 0 for a last place; above / below the middle: 4-6 humans,
in brackets the part the pull or a clamp turned, the place term alone keeping the place's sign; "held": a change of
exactly +1 above the middle, -1 below it; the middle: 3rd of 5 or a tie at the middle. The counterweight: 23.3):

| Ladder | riders, spread, days | rule | sole firsts that lost | lasts that gained | above the middle: lost | ... held at +1 | below the middle: gained | ... held at -1 | the middle: gained / lost |
|---|---|---|---|---|---|---|---|---|---|
| Race | 8, 1 beta, 14 | round RP | 0.0% | 0.0% | 20.6% +-0.3 (10.1% +-1.1) | 2.1% +-0.2 | 34.1% +-0.6 (18.5% +-1.4) | 2.3% +-0.7 | 57% +-1 / 40% +-1 |
| Race | 8, 1 beta, 14 | round RP2 | 0.0% | 0.0% | 0.0% (0.0%) | 25.5% +-0.5 | 0.0% (0.0%) | 39.3% +-1.2 | 57% +-1 / 40% +-1 |
| Race | 8, 1 beta, 14 | RP2 + counterweight | 0.0% | 0.0% | 0.0% (0.0%) | 24.9% +-0.7 | 0.0% (0.0%) | 37.8% +-1.4 | 57% +-1 / 41% +-1 |
| Race | 8, 3 beta, 14 | round RP | 0.0% | 0.0% | 22.0% +-1.7 (11.8% +-1.8) | 2.3% +-0.1 | 39.1% +-1.5 (18.9% +-0.4) | 3.6% +-0.1 | 58% +-1 / 39% +-2 |
| Race | 8, 3 beta, 14 | round RP2 | 0.0% | 0.0% | 0.0% (0.0%) | 27.8% +-2.3 | 0.0% (0.0%) | 41.8% +-1.5 | 59% +-1 / 38% +-2 |
| Race | 8, 3 beta, 14 | RP2 + counterweight | 0.0% | 0.0% | 0.0% (0.0%) | 27.5% +-2.0 | 0.0% (0.0%) | 40.7% +-1.6 | 58% +-1 / 38% +-1 |
| Race | 12, 2 beta, 14 | round RP | 0.0% | 0.0% | 23.3% +-0.5 (11.8% +-0.6) | 2.5% +-0.3 | 38.7% +-1.9 (18.1% +-0.7) | 2.9% +-0.3 | 59% +-0 / 38% +-1 |
| Race | 12, 2 beta, 14 | round RP2 | 0.0% | 0.0% | 0.0% (0.0%) | 29.4% +-1.3 | 0.0% (0.0%) | 41.0% +-1.8 | 59% +-0 / 38% +-0 |
| Race | 12, 2 beta, 14 | RP2 + counterweight | 0.0% | 0.0% | 0.0% (0.0%) | 28.7% +-1.2 | 0.0% (0.0%) | 39.7% +-1.9 | 59% +-0 / 38% +-0 |
| Race | 8, 1 beta, 42 | round RP | 0.0% | 0.0% | 22.0% +-0.8 (10.2% +-0.2) | 2.7% +-0.1 | 28.9% +-1.8 (13.3% +-0.8) | 2.7% +-0.2 | 52% +-1 / 45% +-1 |
| Race | 8, 1 beta, 42 | round RP2 | 0.0% | 0.0% | 0.0% (0.0%) | 28.4% +-1.4 | 0.0% (0.0%) | 34.9% +-1.7 | 52% +-1 / 45% +-1 |
| Race | 8, 1 beta, 42 | RP2 + counterweight | 0.0% | 0.0% | 0.0% (0.0%) | 26.4% +-1.3 | 0.0% (0.0%) | 32.9% +-1.9 | 52% +-1 / 45% +-1 |
| Trick | 8, 1 beta, 14 | round RP | 0.0% | 0.0% | 18.8% +-0.9 (9.3% +-0.7) | 1.3% +-0.6 | 33.3% +-0.7 (17.4% +-1.3) | 2.7% +-0.5 | 60% +-3 / 38% +-4 |
| Trick | 8, 1 beta, 14 | round RP2 | 0.0% | 0.0% | 0.0% (0.0%) | 22.7% +-1.3 | 0.0% (0.0%) | 38.9% +-1.3 | 60% +-3 / 38% +-4 |
| Trick | 8, 1 beta, 14 | RP2 + counterweight | 0.0% | 0.0% | 0.0% (0.0%) | 22.3% +-1.2 | 0.0% (0.0%) | 37.2% +-0.8 | 59% +-3 / 39% +-3 |
| Trick | 8, 3 beta, 14 | round RP | 0.0% | 0.0% | 20.1% +-2.1 (9.6% +-1.2) | 2.4% +-0.1 | 38.9% +-2.1 (18.8% +-1.5) | 3.0% +-0.5 | 56% +-4 / 40% +-3 |
| Trick | 8, 3 beta, 14 | round RP2 | 0.0% | 0.0% | 0.0% (0.0%) | 25.7% +-2.6 | 0.0% (0.0%) | 39.8% +-1.5 | 57% +-3 / 40% +-3 |
| Trick | 8, 3 beta, 14 | RP2 + counterweight | 0.0% | 0.0% | 0.0% (0.0%) | 25.7% +-2.6 | 0.0% (0.0%) | 38.4% +-1.9 | 56% +-3 / 40% +-3 |
| Trick | 12, 2 beta, 14 | round RP | 0.0% | 0.0% | 21.5% +-1.5 (10.0% +-0.5) | 2.2% +-0.2 | 38.1% +-0.7 (18.9% +-1.3) | 2.8% +-0.5 | 59% +-1 / 38% +-1 |
| Trick | 12, 2 beta, 14 | round RP2 | 0.0% | 0.0% | 0.0% (0.0%) | 26.9% +-1.4 | 0.0% (0.0%) | 40.4% +-0.2 | 59% +-1 / 38% +-1 |
| Trick | 12, 2 beta, 14 | RP2 + counterweight | 0.0% | 0.0% | 0.0% (0.0%) | 26.8% +-1.2 | 0.0% (0.0%) | 39.3% +-0.3 | 59% +-1 / 39% +-1 |

The drift at the end of the same runs (RP minus the hidden rating's target: the quarter of riders with the best true
skill, the worst quarter, every placed rider, and its mean size; "another division": placed riders whose shown
division isn't their hidden rating's; the division error against the true one, as 11.8):

| Ladder | riders, spread, days | rule | best quarter's RP - target | worst quarter's | every rider's (mean) | mean size | another division | division error |
|---|---|---|---|---|---|---|---|---|
| Race | 8, 1 beta, 14 | round RP | +28 +-3 | -20 +-5 | +0.4 +-0.6 | 28 +-1 | 28% +-1 | 0.84 +-0.02 |
| Race | 8, 1 beta, 14 | round RP2 | +42 +-7 | -35 +-7 | -0.0 +-1.5 | 35 +-2 | 32% +-2 | 0.87 +-0.01 |
| Race | 8, 1 beta, 14 | RP2 + counterweight | +35 +-6 | -28 +-6 | +0.3 +-1.6 | 31 +-2 | 27% +-2 | 0.86 +-0.02 |
| Race | 8, 3 beta, 14 | round RP | +37 +-8 | -13 +-2 | +5.6 +-1.1 | 28 +-4 | 30% +-2 | 1.28 +-0.09 |
| Race | 8, 3 beta, 14 | round RP2 | +49 +-9 | -20 +-3 | +6.7 +-1.7 | 35 +-5 | 36% +-2 | 1.25 +-0.07 |
| Race | 8, 3 beta, 14 | RP2 + counterweight | +45 +-9 | -17 +-2 | +6.5 +-1.7 | 32 +-5 | 32% +-2 | 1.26 +-0.07 |
| Race | 12, 2 beta, 14 | round RP | +36 +-3 | -17 +-3 | +4.0 +-0.9 | 29 +-0 | 24% +-2 | 0.84 +-0.02 |
| Race | 12, 2 beta, 14 | round RP2 | +55 +-3 | -29 +-5 | +5.3 +-1.2 | 38 +-1 | 30% +-2 | 0.80 +-0.01 |
| Race | 12, 2 beta, 14 | RP2 + counterweight | +49 +-3 | -24 +-5 | +5.4 +-1.2 | 34 +-1 | 26% +-3 | 0.82 +-0.01 |
| Race | 8, 1 beta, 42 | round RP | +21 +-1 | -17 +-1 | +1.2 +-0.2 | 16 +-0 | 18% +-1 | 0.63 +-0.02 |
| Race | 8, 1 beta, 42 | round RP2 | +30 +-2 | -25 +-2 | +1.4 +-0.8 | 21 +-0 | 23% +-0 | 0.63 +-0.03 |
| Race | 8, 1 beta, 42 | RP2 + counterweight | +20 +-2 | -14 +-3 | +1.3 +-0.9 | 14 +-1 | 13% +-2 | 0.62 +-0.04 |
| Trick | 8, 1 beta, 14 | round RP | +26 +-1 | -21 +-2 | +0.4 +-0.5 | 30 +-2 | 31% +-4 | 0.89 +-0.05 |
| Trick | 8, 1 beta, 14 | round RP2 | +32 +-3 | -28 +-1 | -0.1 +-0.9 | 34 +-2 | 32% +-4 | 0.90 +-0.04 |
| Trick | 8, 1 beta, 14 | RP2 + counterweight | +26 +-2 | -23 +-1 | +0.1 +-0.5 | 29 +-2 | 29% +-4 | 0.88 +-0.04 |
| Trick | 8, 3 beta, 14 | round RP | +18 +-7 | -9 +-3 | +1.6 +-1.2 | 25 +-3 | 30% +-1 | 1.22 +-0.08 |
| Trick | 8, 3 beta, 14 | round RP2 | +25 +-8 | -13 +-4 | +1.9 +-1.3 | 29 +-3 | 33% +-0 | 1.19 +-0.08 |
| Trick | 8, 3 beta, 14 | RP2 + counterweight | +21 +-7 | -12 +-5 | +1.6 +-1.4 | 26 +-3 | 30% +-1 | 1.20 +-0.08 |
| Trick | 12, 2 beta, 14 | round RP | +24 +-6 | -14 +-2 | +2.4 +-0.9 | 27 +-1 | 23% +-1 | 0.86 +-0.01 |
| Trick | 12, 2 beta, 14 | round RP2 | +33 +-6 | -21 +-2 | +2.6 +-0.8 | 32 +-1 | 26% +-2 | 0.84 +-0.02 |
| Trick | 12, 2 beta, 14 | RP2 + counterweight | +29 +-6 | -18 +-3 | +2.6 +-1.2 | 29 +-1 | 23% +-1 | 0.86 +-0.02 |

### 23.3 A counterweight? Not needed (Q-RP3)
Two simple ones measured, both keeping the halves:
1. **`half_cap` 2** (ranked_sim's Params only; not in the hub): with its RP above the target, a place above the
   middle gains +2 at most (a sole first its +3, a capped one +1 or +2); with its RP below, a place below the middle
   loses 2 at most (a last place 3). It brings the best quarter back to about round RP's offset over six weeks (+20
   against +30; over two weeks +35 against +42) and the mean gap near round RP's, the accuracy unchanged (the tables
   above). But it mutes about one result in seven above the middle (12-15 % in a 10-repetition prototype, round RP2's
   scratch), firsts of riders a little above their target included (+3 instead of +8 to +16): a good result paying a
   tiny gain, which the user dislikes, spread to every rider above its target.
2. **A stronger pull, alpha 0.15 -> 0.2** (no new rule): in matched queues it brings the best quarter back near v2's
   choice (+24 +-3 against +30; the sweep's error at 80 and jitter the same or better: 23.4); in the alpha-sized
   lobbies (a prototype, 40 repetitions) the mean gap and "another division" back to round RP's, but not the best
   quarter of lopsided populations, which rarely finish below the middle, the only place their RP can fall. alpha is
   stored in a season's parameters, so it would count from the next season (the alpha season's stored parameters
   have no tool to edit them).

**Recommendation: neither now.** The drift is bounded, doesn't grow, costs no accuracy and adds no inflation; the
extra offset is at most a fifth of a division. If the alpha's own numbers show riders stuck well above their targets
(a copy of results.db: RP against 40 x (mu - 6.25) per rider, or ranked_audit.py's table), alpha 0.2 from the next
season is the simple lever; `half_cap` the stronger one.

### 23.4 What moved in `all`
`ranked_sim.py all --reps 40 --seeds 3`, before (round RP) and after: sections 11.1-11.8 keep round RP's tables (11's
note); these moved beyond their seeds' spread:
- 3.3's worked examples: "you 2 divisions above (6 humans)" +20 / +9 / -1 / -12 / -22 / -32 is now +20 / +9 / +1 /
  ... (edited in place).
- 11.5's sweep, every row: sign flips 0.0 %, the top offset 9-12 RP higher, the error at 20 matches 0.04-0.06 higher,
  small wins 2-4 points more, jitter 1-2 more; the error at 80 within its noise. The choice of lam 0.75 and alpha 0.15
  doesn't move with it (alpha 0.2 now gives the offset 0.15 gave: 23.3):

| lam | alpha | W(3) / W(6) | error at 20 | error at 80 | jitter (RP) | top offset | small wins | sign flips |
|---|---|---|---|---|---|---|---|---|
| 0 | 0.15 | 20 / 26 | 1.44 +-0.01 | 0.76 +-0.04 | 21 +-0 | +70 +-4 | 9% +-0 | 0.0% |
| 0.5 | 0.15 | 20 / 26 | 1.36 +-0.01 | 0.67 +-0.03 | 18 +-0 | +43 +-3 | 9% +-0 | 0.0% |
| 0.75 | 0.05 | 20 / 26 | 1.42 +-0.03 | 0.70 +-0.03 | 25 +-0 | +62 +-3 | 8% +-0 | 0.0% |
| 0.75 | 0.1 | 20 / 26 | 1.33 +-0.02 | 0.65 +-0.01 | 20 +-0 | +41 +-3 | 10% +-1 | 0.0% |
| **0.75** | **0.15** | 20 / 26 | 1.31 +-0.01 | 0.65 +-0.03 | 17 +-0 | +30 +-3 | 11% +-0 | 0.0% |
| 0.75 | 0.2 | 20 / 26 | 1.32 +-0.01 | 0.67 +-0.04 | 14 +-0 | +24 +-3 | 11% +-0 | 0.0% |
| 1 | 0.15 | 20 / 26 | 1.28 +-0.01 | 0.64 +-0.02 | 16 +-0 | +17 +-3 | 14% +-1 | 0.0% |
| 0.75 | 0.15 | 20 / 20 | 1.32 +-0.01 | 0.64 +-0.01 | 20 +-0 | +29 +-3 | 13% +-1 | 0.0% |
| 0.75 | 0.15 | 19 / 28 | 1.31 +-0.01 | 0.66 +-0.03 | 16 +-0 | +30 +-3 | 11% +-0 | 0.0% |

- At or within their noise: 11.2-11.3's tracking after 10-40 matches (0.03-0.07 divisions more; the same at 80),
  the placement table's share placed 2+ divisions too low (1-3 points more: a rider placed below its target climbs a
  little slower), 11.4's mean RP at 10 matches (4 lower) and the full reset's error
  (1.49 -> 1.55), 11.8's population table (the division error 0.01-0.02 more). The rest are equal.

### 23.5 Checks
- `hub_stub.py --self-test`: all 19 suites OK (exit 0). The rated suite's part 7c: the units (a heavy favourite's 2nd
  of 6 with RP 50 above its target +1, round RP -9, shown "place +1, catch-up +0"; an underdog's 5th of 6 with RP 150
  below -1, round RP +24; RP 0 below the middle 0; the 3rd of 5 free, -16 / +32 / 0 as under round RP; a 1v1 the same
  in 400 cases: wins, capped wins, losses, draws; ties averaging to the middle, two tied 2nd of 4 and two tied 3rd of
  6, free) and a live Quick Match race of 5 humans through the hub's records (the favourite 2nd +1, round RP -13; the
  middle 3rd as round RP; the underdog 4th -1, round RP +24; the first +29, the last -28; every split adding up, the
  place part on its half's side). The ranked suite's worked examples: the 3rd of 6 +1. The earlier rules' checks (the
  gap rule, round RP's box walk) compare against `half_min` None as well.
- `ranked_sim.py self-test`: all passed, 5 new checks (the favourite and the underdog through `play`, the hidden
  rating unchanged; the 3rd of 5 and a tie at the middle of 4 free; a 1v1 in 27 cases; the counterweight's unit).
  `all` and `signs` before and after: 23.2-23.4.
- `ranked_check.sh --cases qm,jam,lobby` on Linux loopback (this round's hub; host and server built from fork
  aec2fe4c, 0.9.6-alpha.dev): 13 checks ok, ranked_audit.py OK (it replays with ranked_sim's halves), the public reads
  agree. Its riders are new (placement), so the halves aren't reached there: the path end to end is checked, the rule
  by the self-tests (part 7c's live race through the hub's records).
- The website's fixture (`hub_stub.py --fixture --fixture-packs`): its ratings and rating events are the same before
  and after (no middle place turned in it), so web/ doesn't change and web/build.sh wasn't run.
- Not run: the full check (no game code changed), the ranked queue's cases of ranked_check (its code is untouched).

### 23.6 Decisions made here (the user may overrule)
- The shown split's place part is held to the place's half (23.1): a top-half place never shows a negative place.
- `gap_min` stays a parameter of its own (implied while `half_min` is on).
- The counterweight measured and not built (Q-RP3).

### 23.7 Questions for the user
- **Q-RP3, a counterweight to the drift** (23.3): none (recommended), a stronger pull (alpha 0.2) from the next
  season, or `half_cap` 2 (RP above its target: a top-half place +1 to +2, a sole first +3).
