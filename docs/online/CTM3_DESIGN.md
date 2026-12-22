<!-- Published copy of the working note online/CTM3_DESIGN.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Online Conquer the Mountain: the game design (round CTM-D, 2026-12-20)

Solo and 2-player co-op Conquer the Mountain (CTM) online: how each part plays, how it maps onto the game's own
systems, the economy (money, stats, cosmetics) and the leaderboards. The technical side (authority, sync, the
one-rider sites, saves on the hub) is round CTM-T's; this document names a cost where a choice has one and leaves its
depth there. It supersedes nothing: docs/online/CTM.md v2 (2026-12-07) stays the site audit; its Q-CTM1..10 were
never answered and the questions at the end (section 13) replace them for design.

Marks: **[M]** measured (numbers read from the retail ELF's tables or the disc's BE files, this round), **[C]** read in
the decomp's code (file named), **[U]** unconfirmed (an inference). Recommendations are marked **Rec.**

Mockups: `mockups.html` beside this file (the two-player loading screen and the co-op results screen; our own
drawing, no game art, no network calls; open it in a browser).

---

## 0. The recommendations in one table

| Topic | Recommendation | Section |
|---|---|---|
| The online career | Fresh, held by the hub, never imported from an offline save. One career per account (progress and wallet), stats and gear per rider | 2, 10 |
| Co-op progress | The host's mountain; both players earn into their own careers; a medal won together counts for both | 2.3 |
| Co-op Freestyle | Duo score (both scores added) against the game's own podium scores doubled | 3 |
| Backcountry rivals | 2v2 against the peak's rival pair (Mac and Griff, Nate and Zoe, Psymon and Elise); when the duo is that pair, a grudge match | 4 |
| Races | 2v2v2: the duo and two AI duos, place points 10/8/6/4/2/1; heats 1-2 not last; medal by the duo's place | 5 |
| Collectibles, Big Challenges | Per rider (each player's own icons, pick-ups and money); split up freely on a peak | 6 |
| Transport | A proposal the partner accepts (events, another peak, the lodge); per-rider teleports on the same peak | 7 |
| Peak races | Both riders must beat the time; the duo's medal is the slower rider's tier | 8 |
| Loading screens | Two rider cards (attributes, money, medals) and the event's targets or standings | 9 |
| Co-op rewards | Each player gets the full reward, as if solo | 10.3 |
| Cosmetics | Online looks only from what the online career owns; today's looks reset to the free items at launch | 10.5 |
| Leaderboards | CTM boards apart from the 26 open boards: per career event, solo and duo; a career board on medals | 11 |

---

## 1. The facts: what the game does today

### 1.1 The career's shape [C src/be/beintnewrace.cpp, beintreward.cpp, include/be/beintnewrace.h; M]

- **22 locations** on 3 peaks: races 0-4 (Snow Jam, Metro-City, Ruthless Ridge, Intimidator, Gravitude), Slopestyle
  5-7 (R&B, Style Mile, Kick Doubt), Big Air 8-10 (Crow's Nest, Launch Time, Much-2-Much), Super Pipe 11-13 (The
  Junction, Schizophrenia, Perpendiculous), backcountries 14-16 (Happiness, Ruthless, The Throne), stations 17-21.
- **14 event kinds** (the `events` enum): 0 Race, 1 Slopestyle, 2 Super Pipe, 3 Big Air, 4 rival time, 5 rival points,
  6-8 the peak time runs (Peak 1, Peak 2, All Peaks), 9-11 the peak points runs, 12 Free Ride, 13 a Big Challenge.
- **Per peak**, the medal events and their trophy [M gMedalsInfo]:

| Peak | Race trophy needs | Freestyle trophy needs |
|---|---|---|
| 1 | Snow Jam, Metro-City, rival time Happiness, Peak 1 time run | R&B, Crow's Nest, The Junction, rival points Happiness, Peak 1 points run |
| 2 | Ruthless Ridge, Intimidator, rival time Ruthless, Peak 2 time run | Style Mile, Launch Time, Schizophrenia, rival points Ruthless, Peak 2 points run |
| 3 | Gravitude, rival time The Throne, All Peaks time run | Kick Doubt, Much-2-Much, Perpendiculous, rival points The Throne, All Peaks points run |

- **Four trophies per peak**: race, freestyle, explore (a collectibles medal and a Big Challenges medal), earnings
  (money earned: 100,000 / 250,000 / 1,000,000) [M]. Any Peak 1 trophy awards the Peak 2 pass, any Peak 2 trophy the
  Peak 3 pass; Peak 3's trophies award cheat characters [C beintreward.cpp `awardUser`].
- **Unlocks walk the medals**: a medal opens the next rival challenges (time, then points) and then the peak runs
  [C `calculateUserTrackMedalRewards`, the peak flag bits in include/be/bedbprofile.h].
- **A peak is conquered** with gold or platinum in its front-country events, any medal in its rival and peak events,
  and the best collectibles and Big Challenges medals; the mountain is conquered with the 3 peaks and a highlight total
  of 24 or more [C `isPeakConquered`, `isMountainConquered`].
- **The career record is per character**: `cBECharProfileDB` (0xF88 bytes) per (profile 0/1, character 0-9) holds the
  medals, the peak flags, the collectibles, the Big Challenges, the money, the 7 attributes, the owned and worn gear,
  the relations, the rewards [C include/be/bedbprofile.h]. A save is a profile: the ten records [CTM.md 1.7].

### 1.2 The event handlers [C src/main/gamemode.cpp]

| Event | Handler | Riders offline | Heats and medal |
|---|---|---|---|
| Race (0) | `cGMRaceHandler` | the human + 5 AI | 3 heats; top 3 goes on, else the heat repeats; the final's place 1/2/3 is gold/silver/bronze; a medal with a time under the target becomes platinum |
| Slopestyle, Pipe, Big Air (1-3) | `cGMBigAirHandler` | the human + 5 simulated scores (no AI riders) | heats 1-2 qualify on the combined score (top 3 to the final; a strong heat 1 can go straight there); the final alone decides; top 3 medals, else the final repeats; a medal with a score over the target becomes platinum |
| Rival time / points (4, 5) | `cGMRivalTimeHandler` / `cGMRivalPointHandler` | the human + 1 AI rival | gold only for a win; platinum under a time / over a score |
| Peak runs (6-11) | `cGMTimeHandler` / `cGMPointHandler` | the human alone | a goal per tier; medal by tier; over the time, retry |
| Free Ride (12) | `cGMFreerideHandler` | the human alone | none |

- **The race lineups** [C `cGMRaceHandler`]: heat 1 = the human, 2 random cheat characters (10-16) and 3 others; heat 2
  = the human, heat 1's top 2 AI and 3 new; the final = the human, the peak's rival, heat 2's top 2 AI and 2 new. The
  difficulty steps up after two wins by a margin of 600 / 300 / 180 ticks (10 / 5 / 3 s) and down after losses,
  profile 0's record only [C `recordDifficultyWin`, src/ai/computer.cpp `updateRiderDifficulty`].
- **The simulated scores** [M simDB, C `getSimThreshold`]: per trick location and heat, five scores (x100) and a time
  limit. Difficulty 0 scales them by 0.9, difficulty 2 by 1.2 (not the top score), plus a jitter of up to 5 %,
  rounded to 20. Examples (heat 1; final in brackets):

| Location | Simulated scores, 1st to 5th | Time limit |
|---|---|---|
| R&B (Slopestyle 1) | 250,000 / 120,000 / 50,000 / 35,000 / 20,000 (final 300,000 / 130,000 / 55,000 / 40,000 / 25,000) | 90 s |
| Style Mile | 350,000 / 200,000 / 90,000 / 70,000 / 50,000 | 75 s |
| Kick Doubt | 650,000 / 390,000 / 225,000 / 140,000 / 95,000 | 60 s |
| Crow's Nest (Big Air 1) | 60,000 / 42,000 / 20,000 / 12,000 / 5,000 | 60 s |
| The Junction (Pipe 1) | 160,000 / 95,000 / 45,000 / 30,000 / 20,000 | 120 s |

- **Platinum** [M platinumDB]: races 150 / 150 / 160 / 165 / 160 s; Slopestyle 1.0M / 1.0M / 1.2M; Big Air 200,000
  each; Pipe 700,000 / 800,000 / 900,000; rival time 165 / 195 / 155 s; rival points 400,000 / 500,000 / 600,000.
- **The peak runs** [M peakDB; C `cGMTimeHandler`, `cGMPointHandler`]: the target is the next tier above the best medal
  (none: bronze's; bronze: silver's; silver or gold: gold's); a finish under a tier's time earns that tier's medal.

| Run | Bronze / silver / gold | Prize (bronze / silver / gold) |
|---|---|---|
| Peak 1 time | 13:20 / 12:40 / 11:10 | 5,000 / 10,000 / 25,000 |
| Peak 2 time | 19:00 / 17:55 / 16:10 | 20,000 / 40,000 / 75,000 |
| All Peaks time | 30:00 / 27:17 / 25:00 | 25,000 / 50,000 / 100,000 |
| Peak 1 points | 130,000 / 350,000 / 700,000 in 12:00 | 5,000 / 10,000 / 25,000 |
| Peak 2 points | 350,000 / 600,000 / 850,000 in 12:00 | 20,000 / 40,000 / 75,000 |
| All Peaks points | 1.0M / 1.4M / 1.75M in 35:00 | 25,000 / 50,000 / 100,000 |

### 1.3 Rivals [C src/be/beintnewrace.cpp `getRival`, src/fe/fepopupmisc.cpp; M relationRiderTable]

- **The rival per peak**: Peak 1 Mac (Griff when the player is Mac), Peak 2 Nate (Zoe when the player is Nate), Peak 3
  Psymon (Elise when the player is Psymon). So each peak has a **rival pair**: Mac / Griff, Nate / Zoe, Psymon / Elise.
- The rival challenge messages after races have alternate texts when the player is the rival
  (`queueRivalChallengeMessages`).
- The rival AI rides an easy path in rival time and a hard one in rival points [C computer.cpp].
- **Two humans**: on the Multi Play path (2) the same rival handlers run head-to-head with no AI: the faster (or the
  higher score) wins [C]. Not on the career path.
- Each character also has a friend and an enemy (`cBECharProfileDB_relationRiderTable`) [M], e.g. Moby: friend Mac,
  enemy Psymon. Mac's row names Mac as its own enemy [M], so the table is not a safe source for stand-ins.

### 1.4 Free ride, collectibles, Big Challenges [C; CTM.md 1.4, 1.5]

- **Collectibles**: 425 on the mountain (155 / 148 / 122 per peak) [M secCollectibles], each paying 500 / 1,000 /
  2,000 by peak [C `getCollectableCash`]: 469,500 in all. The explore medal per peak needs (bronze / silver / gold /
  platinum) 40 / 70 / 100 / 155 on Peak 1, 60 / 80 / 100 / 148 on Peak 2, 70 / 80 / 90 / 122 on Peak 3 [M].
- **Big Challenges**: 88 (40 / 27 / 21 per peak), paying 2,000 / 4,000 / 6,000 by difficulty, once [C
  `cWScriptMission::missionPass`, `getMissionCash`; M missionInfo]: 314,000 in all. 40 start locked in chains. Medal
  levels 12 / 22 / 32 / 40 (Peak 1), 12 / 18 / 24 / 27, 12 / 16 / 18 / 21 [M].
- **Today with two humans**: no Big Challenges at all (S23), the icons are global (S24), the collect pool and its bits
  are rider 0's (S2, S3), Transport and Session reset everyone (B2) [CTM.md].
- **Riding money**: tricks, combos and bonuses pay min(points / 500, 20) per event [C]; online Free Ride blocks it
  (hook `freeroam_cash`) [C pc/net/freeride.cpp].

### 1.5 The economy [M econ tables; C src/be/beintecon.cpp, beintreward.cpp, beintstat.cpp]

**Income** (the once-only maximum per career):

| Source | Rule | Maximum |
|---|---|---|
| Event medals | cash by medal (table below); a repeat that does not improve the medal pays half | 1,525,000 (every best medal once) |
| Peak runs | the tier's prize (1.2) | within the line above (400,000) |
| Collectibles | 500 / 1,000 / 2,000 each | 469,500 |
| Big Challenges | 2,000 / 4,000 / 6,000 each, once | 314,000 |
| Riding | up to 20 per trick event | small |
| **Total** | | **about 2.3M** |

Medal cash (platinum / gold / silver / bronze) [M cashPrizeTable]: Snow Jam 25k / 10k / 5k / 2.5k; Metro-City
25k / 15k / 10k / 5k; Ruthless Ridge 50k / 25k / 15k / 5k; Intimidator 50k / 40k / 20k / 10k; Gravitude 100k / 80k /
40k / 20k; the trick courses 25k / 7.5k-10k / 5k / 2.5k on Peak 1, 50k / 20k-25k / 10k-15k / 5k on Peak 2, 100k /
40k-50k / 20k-25k / 10k on Peak 3; the rivals (gold only) 25k / 10k, 50k / 25k, 100k / 50k.

**Sinks**:
- **Attributes**: 7 (speed, acceleration, trick, edging, spin, toughness, stability), bought a point at a time, 5 to 55
  points (levels 1-11). Price per point by level: 250, 500, 750, 1,000, 1,250, 1,500, 1,750, 2,000, 2,500, 5,000 [M
  attribCost]: **82,500 per attribute, 577,500 for all seven**. Every rider starts at level 1 in every attribute [C
  `cBELibrary_loadData`: `IPCharacterStats` + 5, all zero; max 11 everywhere]. The disc's STATDB.DBL (per-character
  values) is not read by the retail code [U: unused].
- **Gear**: 910 bolts per the bolt file, 4,829 definitions [M BOLTPS2.DAT]; 262-320 buyable items per character, in 27
  categories (boards, tops, bottoms, hats, goggles, special, effects...), $100 to $150,000 each. Three lodge stores
  by peak: store 1 about 173,000-248,000, store 2 364,000-833,000, store 3 1.06M-1.42M per character; **all of one
  character's gear: 1.6M (Elise) to 2.35M (Moby)**. Store 0 items are free. Reward-only items: 5 / 5 / 4 peak bolts
  (the first gold or platinum in a front-country event draws one) and 12 award bolts (rival and peak medals) [M, C
  `calculateUserTrackMedalRewards`].
- Gear adds no attribute: its `equipPoints` is a polygon budget [C pc/net/race.cpp notes; HUB.md 13].
- `reduceMoney` does no balance check; the store does [C].

**So**: one career's once-only income (about 2.3M) buys all seven attributes (577,500) and most of one character's
gear; the rest takes repeats at half cash. Money is scarce in the game's own balance.

### 1.6 Loading screens [C src/fe/festateloadscreen.cpp, festateloadhint.cpp; pc/hub/hubload.cpp]

- **Career**: a cycling hint (title and body, 15 hints), the player's character portrait, the load percentage. The lodge
  has its own load state.
- **Multi Play** (path 2): both players' small portraits.
- **Online today**: an overlay of per-slot cards (load %, READY, AUTO, ping), a tip per event, the mode line (stats
  maxed); the loading waits for everyone (HUB.md 15.2, 30).

### 1.7 Online today [HUB.md 11, 13, 17.2; RANKED.md 5; LEADERBOARDS.md; MODES_ONLINE.md]

- **Stats**: every online rider is maxed (each attribute 55; the descriptor's `stats_max`) [C pc/net/race.cpp]. The
  user (2026-12-05): stat progression comes later, with the online career; standard play keeps every rider's stats
  the same.
- **Looks**: the hub's Customize opens the game's Setup Character on the **offline** career profile; the looks sent are
  that record's worn bolt ids; ownership is not checked [C pc/hub/hub.cpp `PcHubLooksFill`]. The user (2026-12-05):
  online progression is to be separate, and comes with online Conquer the Mountain.
- **Riders**: the 10 characters; cheat characters are not online (the hub writes cheat 0) [C pc/hub].
- **The rider level**: XP per match (RANKED.md 5), levels 400 + 100 x (L - 1) XP up to 2,500 per level.
- **Boards**: 26 (event x location, the Marathons included); every online run counts; the race server's result only;
  Free Ride off (LEADERBOARDS.md 2, 9.6).
- **Heats points**: 10 / 8 / 6 / 4 / 2 / 1 for places 1-6 [C pc/net/match.cpp `kPlacePoints`].
- **The Marathon** already races the peak runs online with up to 6 humans (Race mode 5, Jam mode 6; gold and silver to
  the first two) [MODES_ONLINE.md].

### 1.8 What breaks with two humans today [CTM.md]

B1: 2 humans + 5 AI overflow the 6 rider slots (a co-op race needs 4 AI). S25: the medal locks at the last human's
finish, so the first never gets one. S23 / S24: Big Challenges off with two players, icons global. B2: Transport and
Session reset everyone. S12: random rewards draw the presentation's random stream. S18: the mountain award checks rider
0 only. These are CTM-T's; the design below assumes each is solved the way its section says.

---

## 2. The online career, solo and co-op

### 2.1 Solo online CTM

The game's career as it is, with three differences: it runs on our servers (so its results are trusted), it is saved
on the hub (not on the memory card), and it starts fresh.

| Option | What the player sees | Maps to | Cost |
|---|---|---|---|
| **A. Server-run** (Rec.) | the same career; online required; boards and cosmetics trusted | every event on a race server (as online races today, one human); free ride on a session server; the hub stores the record | high (CTM-T: a solo session on a server; the record's sync) |
| B. Client-run, hub-saved | the same career, works on a bad connection | the client runs everything and uploads the record | low, but nothing in it can be trusted: no boards, cosmetics forgeable |
| C. Client-run, server-run events only | free ride local, events on a server | mixed | medium; collectibles and Big Challenges untrusted |

**Rec. A.** The user's requirements (online-only cosmetics, career boards) need results the client cannot forge; only
A gives that for the whole career. C is the fallback if a server-run free ride is too costly for solo.

### 2.2 Whose career: per account or per rider

The game keeps a career per character. Online, the hub's Riders menu ranks 6 riders and a match assigns one of them
(HUB.md 11), so the looks of riders 2-6 matter too.

| Option | What it means | Maps to | Cost |
|---|---|---|---|
| A. Per rider (as offline) | 10 separate careers; each rider earns its own money, stats, gear and medals | the game's record unchanged | low; but dressing 6 riders means 6 careers |
| **B. Per account, stats and gear per rider** (Rec.) | one mountain to conquer; medals, unlocks, collectibles, Big Challenges, trophies and the wallet are the account's; each rider has its own attributes and gear, bought from the one wallet; switch rider at the lodge | the hub keeps the account part and a part per rider, and builds the game's record for the rider in play | medium (CTM-T: assemble and split the record) |
| C. Per account, everything shared | one rider build for all | as B, attributes shared | medium; switching rider costs nothing, so attributes mean less |

**Rec. B.** One career per account is one row on the boards and one point of progress to match co-op partners on, and
the wallet can dress any of the 6 riders. Per-rider attributes keep the riders' unmaxed stats meaningful: a second rider
starts at level 1. A medal won with one rider pays once (the game's half-cash rule then applies to repeats with any
rider). **Built as B by round K18** (every field, the account's or the rider's: CTM3_TECH.md 6.1). What that means for
two things this table doesn't name: the cheat characters are unlocked for the whole account (online each comes from an
award: a trophy, a peak, the mountain, a full set; nothing sells them), each rider choosing its own; the gear that can
only be won (5 / 5 / 4 for event medals, 12 for rival and peak medals) is each rider's to win: its own gold in the event
gives it the item, though the account has the medal already (the user, 2026-12-22; round K18b).

### 2.3 Co-op: two careers in one session

Two players rarely stand at the same point of the career.

| Option | What it means | Maps to |
|---|---|---|
| **A. The host's mountain** (Rec.) | the session uses the host's unlocks (passes, rival and peak events); both earn into their own careers; a medal won together counts in both careers, and its unlocks follow in each career by the game's own medal walk | the host's flags decide what is open; each career gets its own rewards pass |
| B. The common ground | only what both have unlocked is open | the intersection of the flags |
| C. A shared duo career | a third career that only advances when both play | a record per pair |

**Rec. A** (the Borderlands model): the guest can be carried ahead (a Peak 2 medal before their own Peak 2 pass), which
is the point of playing with a friend; the medal walk keeps each career consistent. B stalls a newer player's friend;
C strands progress when one partner is away.

**Joining**: a friend joins through the party (SOCIAL.md 4) at the lodge or between events, not inside an event; either
leaves at any time, and the one left keeps riding solo. Rec.

---

## 3. Co-op Freestyle scoring (the user's question 1)

Today a trick event is the player against 5 simulated scores; there are no AI riders on the course (1.2).

| Option | How it plays | Maps to | Cost |
|---|---|---|---|
| **A. Duo score against the game's podium, doubled** (Rec.) | both ride the course at once; the HUD shows one duo score (both added); the medals are the solo podium's scores x 2: gold beats 2 x the 1st, silver 2 x the 2nd, bronze 2 x the 3rd; heats 1-2 qualify at 2 x the 3rd | `getSimThreshold`'s own scores; the handler ranks one duo score against three bars | low-medium |
| B. Duo score against two AI duos | as A, but the standings list two AI duos (their scores: the simulated 1st + 4th and 2nd + 3rd); medal by the duo's place of 3 | the same scores, paired | low-medium |
| C. Each for themselves | both ride; each player is placed among the simulated scores as solo; each gets their own medal | the handler run per human | low |
| D. Best of two | the better rider's score is the duo's | as A with max() | low |

What the bars mean per head (R&B final, normal difficulty):

| | Solo bar | A: duo bar (per head) | B: duo bar (per head) |
|---|---|---|---|
| Gold | 300,000 | 600,000 (300,000) | beat 340,000 (170,000) |
| Silver | 130,000 | 260,000 (130,000) | beat 185,000 (92,500) |
| Bronze / qualify | 55,000 | 110,000 (55,000) | last of 3 |

**Rec. A.** It is both of the user's ideas at once (a duo score and game-set targets), it keeps the game's balance per
head exactly, and the targets are honest: the game never had riders behind those scores. A strong player can carry a
weaker one (the duo score adds), which suits co-op. B's pairing makes gold half as hard per head and qualifying harder;
C is two solo events side by side; D removes the weaker player's reason to try.

- **Platinum**: duo score of 2 x the platinum score (R&B: 2.0M). Rec.
- **Contact**: off between partners on trick courses (the Jam's ghosts), so a partner never ruins a line. Rec.
- **Solo**: unchanged (the 5 simulated scores).

---

## 4. Backcountry rivalries (the user's question 2)

Today: rival time and rival points at Happiness, Ruthless and The Throne; one AI rival (1.3); gold for a win.

### 4.1 With a partner

| Option | How it plays | Maps to | Cost |
|---|---|---|---|
| **A. 2v2 against the rival pair** (Rec.) | the duo against the peak's pair (Mac and Griff; Nate and Zoe; Psymon and Elise); rival time: place points 3 / 2 / 1 / 0 among the 4, the duo wins on more points (a tie: who crossed first); rival points: the duo's added score against the pair's | the rival handler with 2 AI rivals and team scoring | medium (2 rivals' paths) |
| B. Two 1v1s at once | each player races their own rival (`getRival` per player), 4 riders on the course; each wins or loses alone | 2 rival handlers' rankings | medium |
| C. One rival for two | the duo against the single rival: the better human counts | the handler as is, best of two | low |

**Rec. A.** The pair already exists in the game's data (the rival and its stand-in), the 2v2 matches the races' 2v2v2,
and a win is the duo's. Gold for the win as today (the event stays gold-only); platinum when the duo wins and its
faster rider beats the platinum time (rival points: the duo score beats 2 x the platinum score).

### 4.2 When the partners are the rivals

`getRival` is per player: on Peak 1, a player on Mac faces Griff, everyone else faces Mac. With two humans:

| The duo | Rival pair left for the AI | Rec. |
|---|---|---|
| Neither is in the pair (e.g. Zoe and Moby on Peak 1) | Mac and Griff | 2v2 (4.1 A) |
| One is in the pair (e.g. Mac and Zoe) | Griff and a stand-in | 2v2 against Griff and a stand-in |
| Both are the pair (Mac and Griff on Peak 1) | none | **a grudge match** |

**The stand-in**: options: (a) a cheat character, as the game's race lineups already use (10-16) [C]; (b) the next
peak's rival; (c) a fixed rider per peak. Rec. (a), drawn from the deterministic race stream (CTM-T).

**The grudge match** (both partners are the pair):

| Option | How it plays | Maps to |
|---|---|---|
| **A. The duel** (Rec.) | the two race each other; the winner takes gold, the loser silver; the rival story's alternate messages fit | the Multi Play head-to-head handler on the career path [C, path 2 today] |
| B. Stand-ins | both slots go to stand-ins and it is a normal 2v2 | 4.1 A with two stand-ins |
| C. Skip | the event counts as won together | none |

**Rec. A**, with silver for the loser: the conquer rule needs only "any medal" in a rival event (1.1), so the duel
never blocks either career, and it is the one moment co-op turns into a fight, which the rival story is about. Repeat
to improve: the loser can ask for a rematch.

---

## 5. Races as 2v2v2 (the user's question 3)

Today: 3 heats; the human and 5 AI; top 3 goes on; the final's place is the medal (1.2). Co-op needs 4 AI (B1).

| Option | How it plays | Maps to | Cost |
|---|---|---|---|
| **A. 2v2v2 by place points** (Rec.; the user's) | 3 duos; each rider's place gives 10 / 8 / 6 / 4 / 2 / 1 (online's table), the duo's points are its two riders'; heats 1-2: not last of 3 goes on; the final: 1st gold, 2nd silver, 3rd bronze when one of its riders placed top 3 (else the final repeats) | `cGMRaceHandler` with 4 AI and team ranking; online's `kPlacePoints` | medium |
| B. Each for themselves | 6 riders; each human placed as solo; each qualifies and medals alone | per-human ranking | medium; one qualifies, the other repeats: the duo splits |
| C. The better rider counts | team place = the better rider's place | per-human ranking, best of two | low |

**The AI duos** follow the game's own lineups: heat 1 the 2 cheat characters as one duo and 2 others; heat 2 heat 1's
best 2 AI as one duo and 2 new; **the final the peak's rival pair** (Mac and Griff on Peak 1) and heat 2's best 2.
Rec. That puts the rivalry in every final.

**Why A**: the duo goes on or medals together (no split session), the points reward both riders (a winner and a 6th
are 11 points, a 2nd and a 3rd 14), and qualifying (top 2 of 3 duos) is about as strict as solo's top 3 of 6.

- **The final's 3rd place**: the reported "medal by placement" with 3 duos would hand every finishing duo a medal; Rec.
  bronze only when one of its riders placed in the top 3 (solo's bronze bar), else the final repeats.
- **Ties**: the duo with the better single place. Rec.
- **Platinum**: as the game's (any medal plus the target [C `processRiderRanking`]): the duo medals and its faster
  rider beats the platinum time. Rec. (Alternative: both riders under it.)
- **Difficulty**: the AI's level is the higher of the two players' career levels; both careers record the win or loss.
  Rec. (The game moves only profile 0's level today [C]: CTM-T.)
- **Contact**: on, as offline races. Rec.
- **Solo**: unchanged (the human and 5 AI, top 3).

---

## 6. Free ride, Big Challenges, collectibles (the user's question 4)

| Option | How it plays | Maps to | Cost |
|---|---|---|---|
| **A. Per rider** (Rec.) | each player sees their own remaining collectibles and their own Big Challenge icons; each picks up, runs challenges and earns alone; partners ride together or apart | the collect bits, mission state and icons per rider (CTM.md's S1-S5, S23, S24) | high (CTM-T) |
| B. Shared | one set of icons; whoever takes a collectible or passes a challenge credits both | the host's bits, both paid | medium |
| C. Collectibles per rider, challenges shared | each collects alone; a challenge is the duo's: either player passing it passes both | mixed | high |

**Rec. A.** Collectibles and challenges are the explore trophy and about 780,000 of a career's money (1.4); sharing
them halves the explore work and double-pays it, and a guest at another point of the career has different items left.
Per rider also gives the leaderboards one meaning for "collected". Instanced pick-ups (each sees their own) are the
modern co-op norm.

- **A partner in a Big Challenge**: may ride along (ghosted, so they cannot touch the targets) without credit; a
  challenge belongs to the player who started it. Rec.
- **Splitting up**: free anywhere on the current peak (each rider streams their own sections; Free Ride online already
  does per-rider locations). Another peak only by a proposal both accept (7), since the two peaks at once are a
  residency cost (MODES_ONLINE.md 8). Rec.
- **Riding money** in free ride: on, per rider (the online Free Ride's block lifted for CTM). Rec.
- **Solo**: unchanged.

---

## 7. Transport (the user's question 5)

Today the pause menu's Transport picks a peak, a goal and an event and moves the one player there; the lodge and the
stations are destinations too (CAREER.md). With two humans the travel states reset everyone (B2).

| Option | How it plays | Maps to |
|---|---|---|
| **A. Propose and accept** (Rec.) | a player picks a destination (an event, another peak, the lodge); the partner gets a prompt (Accept / Decline, 15 s); both go on Accept | the hub's ready-up flow; one travel for both |
| B. The host decides | the host's Transport moves both | the game's routine for the host |
| C. Each alone | everyone teleports alone | per-rider travel |

**Rec. A for anything that changes the session** (an event, a peak, the lodge for both), **C for moves on the same
peak**: a teleport to a station or to the partner, per rider, no prompt. A declined event stays on the proposer's list.

- **The lodge**: shopping is personal, so Rec. a per-player lodge: one player opens it from a station while the other
  keeps riding; the shopper's rider is parked as a ghost. Cost: CTM-T (the lodge is a load state of its own today).
- **Events from a start gate** (riding into one): offers the event to the partner like A. Rec.
- **Solo**: unchanged.

---

## 8. The peak races as time targets (the user's question 6)

The game already runs the peak runs as the user suggests: no AI, the player against a time per tier (1.2). Online,
the Marathon races them between humans; that stays an open event.

| Option | How it plays | Maps to |
|---|---|---|
| **A. Both under the time** (Rec.; the user's) | both ride; the duo's medal is the tier the slower rider beat; a rider over the time means a retry for both | `cGMTimeHandler`'s tiers on the slower time |
| B. Each alone | each player gets the medal of their own time | the handler per human |
| C. The faster counts | the duo's medal is the faster rider's tier | best of two |
| D. A race | the first across wins (the Marathon) | the Marathon's results |

**Rec. A**: nobody is carried through the mountain's hardest runs, and partners help each other (a shared line, waiting
at a fork). The target shown is the tier above the duo's best medal in the host's career (the game's rule), with all
three times on the loading screen.

- **The points runs**: the duo score against 2 x each tier's score (Peak 1: 260,000 / 700,000 / 1.4M), as Freestyle
  (3 A). Rec.
- **Contact**: off (ghosts) on the peak runs. Rec.
- **The prizes**: each player the tier's prize (10.3).

---

## 9. Two-player loading screens (the user's question 7)

Today the career shows a hint and one portrait; online shows per-slot cards over it (1.6).

| Option | What it shows | Cost |
|---|---|---|
| A. Today's | the hint screen and the online slot cards | none |
| **B. Two rider cards and the event** (Rec.) | per player: the name, rider, level, the 7 attributes as levels of 11, money, this peak's medals, the load and READY; between them the event: name, peak, kind, heat, the targets (Freestyle, peak runs) or the standings after a heat (races); a hint line at the bottom | medium (pc/hub draws it; the game's numbers) |
| C. The event only | a briefing card (targets, standings), the riders as small rows | low-medium |

**Rec. B** (mockup 1). It makes the stats and money visible at the moment they matter, and between heats it is the
standings screen too. Solo online uses the same screen with one card. The text stays labels only.

---

## 10. The economy

### 10.1 Separation

- **A fresh online career**, held by the hub, separate from the offline save, which it never reads or writes. Rec. An
  import would let an edited memory card buy online cosmetics and board places.
- **Normal online matches keep maxed stats** (the user's 2026-12-05 rule) and never read the online career's
  attributes; only CTM events use them. Rec.

### 10.2 Money and attributes

- The game's balance as is: the cash tables, half cash for repeats, the attribute prices (1.5). Every rider starts at
  level 1. Rec.
- A rider with all 7 attributes at 11 costs 577,500, about a quarter of a career's once-only income; dressing that rider
  fully is about as much again as the career pays once. The rest is repeats. Whether that is too slow is a playtest
  question; the knobs are a multiplier on medal cash or on the half-cash rule, kept on the hub.
- **Co-op with uneven stats**: each rider has their own (as offline two-player). No catch-up. Rec.

### 10.3 Co-op rewards

| Option | Meaning |
|---|---|
| **A. Each gets the full reward** (Rec.) | each player's career is paid as if solo: the duo's medal's cash, each by their own rule (a better medal pays in full, a repeat half); collectibles and challenges are per rider anyway (6) |
| B. Split | the medal's cash halved between them: co-op pays less than solo |
| C. Doubled | each gets twice: co-op pays more than solo |

**Rec. A.** Co-op should be neither a penalty (B) nor the only sensible way to play (C). The random reward bolts are
drawn per career (each their own; CTM-T: S12).

### 10.4 Cosmetics

- **Owned online** = the store items the online career bought, the reward items it won, the free (store 0) items. Rec.
- **The online looks** (lobby, hub scene, races, profile) come only from the online career's worn items. The hub's
  Customize lists only owned items, and the hub checks every look it forwards against the account's owned list. Rec.
  (Today Customize edits the offline record and nothing is checked: CTM-T. Round K7 built it behind the hub's
  `--ctm`: HUB.md 76.)
- **Per rider**: gear belongs to a character (the bolt file's), so each of the 6 riders has its own owned set, bought
  from the account's wallet (2.2 B).
- **Cheat characters**: playable online (in normal matches too) once the online career unlocks them. Rec. Today none is
  online [C].
- **Today's players** (their looks come from offline saves):

| Option | Meaning |
|---|---|
| **A. Reset to the free items** (Rec.) | at the online career's launch every rider wears its default look until bought online; the user's rule read strictly |
| B. Keep until changed | today's looks stay until the player changes them; offline items can never be picked again |
| C. Grant what they wear | the items worn at launch become owned online |

**Rec. A**, with a notice; the alpha testers get a mark of their own that is not gear (a title or frame from the
rider level's set, RANKED.md 5). B and C let offline saves seed online cosmetics.

### 10.5 The rider level

- CTM events (solo and co-op) give rider-level XP by RANKED.md 5's table (a co-op event counts as a 2-human match).
  Rec.
- CTM is not rated (no rank change). Rec.

---

## 11. Leaderboards for career events

Today's 26 boards take any online run with maxed stats (1.7). CTM runs use career attributes, so they are not
comparable with those.

| Option | Boards | Meaning |
|---|---|---|
| A. On the open boards | the 26 | mixes maxed and career stats: unfair either way |
| **B. CTM event boards** (Rec.) | one per career event (26: 5 races, 9 trick courses, 6 rival events, 6 peak runs), solo and duo apart (52) | a career run ranks with career runs; a duo row shows both names |
| **C. A career board** (Rec., with B) | the account's medal points (platinum 4, gold 3, silver 2, bronze 1 over the 26 events; 104 at most), then collectibles and Big Challenges; the date the mountain was conquered on the profile | progress: the user asked that medals and completed events count |

**Rec. B and C.**
- **Values**: solo boards take each rider's own result in any CTM run, solo or co-op (a race's final time, a trick
  event's best heat, a peak run's time or score). Duo boards take the duo's value: the trick and points events' duo
  score, a race's or time run's slower time. Rec.
- **Eligibility**: the open boards' rules (the race server's result, finished, not AUTO, not a test race).
- **A row** shows the rider's attribute total (e.g. "38 / 77"), so a low-stat run reads as the feat it is. Rec.
- **Medals and completion** go on the profile (the website's too): medals per peak, trophies (12), collectibles (of
  425), Big Challenges (of 88), mountain conquered. Rec.

---

## 12. What it costs (for CTM-T)

Choices above with a technical cost, depth left to CTM-T:
1. A career run on servers, solo included, and the record held by the hub (2.1 A, 2.2 B, 2.3 A).
2. The race handlers: 4 AI with two humans (B1), the medal for both humans (S25), team ranking (3, 4, 5), the duel on
   the career path (4.2), two AI rivals (4.1), the AI difficulty from two careers (5).
3. Per-rider collectibles, Big Challenges and icons (S1-S5, S23, S24); a ride-along ghost in a challenge (6).
4. Per-rider travel on a peak, a proposal flow, a per-player lodge with a parked rider (7).
5. Rewards per career, the random bolts on a deterministic stream (S12), the mountain award per rider (S18).
6. The loading screen's two cards and the between-heats standings (9).
7. The hub: the online career's API, owned items, the looks check, CTM boards and the career board (10, 11).

---

## 13. Questions for the user

Each with the recommendation; answering "as recommended" takes them all.

1. **The online career**: fresh, server-run (solo too), saved on the hub, offline saves never imported? Rec. yes (2.1,
   10.1).
2. **Per account or per rider**: one career per account, attributes and gear per rider, one wallet? Or a career per
   rider as offline? Rec. per account (2.2 B).
3. **Co-op progress**: the host's mountain, both earn, a medal won together counts for both? Rec. yes (2.3 A).
4. **Drop-in**: a friend joins at the lodge or between events, through the party? Rec. yes (2.3).
5. **Co-op Freestyle**: one duo score against the game's podium scores doubled (or against two AI duos, or each
   alone)? Rec. the doubled podium (3 A).
6. **Rival events with a partner**: 2v2 against the peak's rival pair? Rec. yes (4.1 A).
7. **Partners who are the rival pair** (Mac and Griff on Peak 1): a duel, winner gold, loser silver? Rec. yes (4.2 A);
   one partner in the pair: a cheat-character stand-in (4.2).
8. **Races**: 2v2v2 with 10/8/6/4/2/1, not last to go on, the final's rival pair as an AI duo? Rec. yes (5 A).
9. **The race final's 3rd place**: bronze only when one of the duo placed top 3, else repeat (or always bronze)? Rec.
   the top-3 rule (5).
10. **Platinum in co-op**: the faster rider's time (races, rivals), the duo score at 2 x (trick and points events)? Rec.
    yes (3, 4, 5).
11. **Collectibles and Big Challenges**: per rider, each sees their own; a partner may ride along without credit? Rec.
    yes (6 A).
12. **Transport**: propose and accept for events, peaks and the lodge; free teleports on the same peak; a per-player
    lodge? Rec. yes (7).
13. **Peak runs**: both under the time, the duo's medal the slower rider's? Rec. yes (8 A).
14. **Loading screen**: two rider cards with attributes, money and medals, and the event's targets or standings? Rec.
    yes (9 B, mockup 1).
15. **Co-op rewards**: each player gets the full reward? Rec. yes (10.3 A).
16. **Today's online looks**: reset to the free items at launch, testers marked with a title or frame? Rec. yes (10.4 A).
17. **Cheat characters online**: once unlocked in the online career, in every online event? Rec. yes (10.4).
18. **XP and rating**: CTM gives rider-level XP, never a rank change? Rec. yes (10.5).
19. **Leaderboards**: CTM boards per career event, solo and duo apart, plus a career board on medal points; never on
    the 26 open boards? Rec. yes (11).
20. **Balance**: the game's prices and cash as they are for the first test, tuned from playtests? Rec. yes (10.2).
