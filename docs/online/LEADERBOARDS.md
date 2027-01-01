<!-- Published copy of the working note online/LEADERBOARDS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Global leaderboards: design v1 (fork issue #20; 2026-12-08)

Status (2026-12-11, round L4): the user's decisions are in (section 8). **L1 (the records) and L2 (the results'
badges) are built**, with the read API v1 a website builds against (section 9; the build and its checks: section
10). **L3, the hub's Records tab, is built** (round LB3: section 11; HUB.md section 41). The website's internal API
is built too (round LB2: section 9.8; HUB.md section 40). **L4, the kept input logs of top-10 runs and their
re-simulation check, is built** (round L4: section 12; HUB.md section 42; OPS.md (private notes) section 17). **Round LE
(2026-12-11): every online run counts**, whatever the lobby's rules, and Showoff shares its event's Jam board with a
"1v1" tag on its rows (the user's decision: section 8; the build: section 13). Next: L5.

## 0. The ask

The play-test report on the in-game records screen (fork issue #11, fixed by round RS: online races skip it) went on to
ask for a replacement:
- global, all-time leaderboards for the tracks and events;
- shown in the online hub, and later on a website.

Today nothing is recorded. The hub stub keeps each race's results in memory only, until the lobby's next race.

## 1. What a board is

One board per **track x event x board kind**:

| Event | Value | Better | Board kinds |
|---|---|---|---|
| Race (locations 0-4; more with fork issue #19) | the finish time | lower | Race |
| Slopestyle, Big Air, Super Pipe | the event's score | higher | Jam (and a solo run, which is a Jam of one: a private lobby starts one since round SJ; round LE: a Showoff's runs too, tagged "1v1") |
| Free Ride | none | | no board (no objective) |

- **Each account's best run** is its row. The board shows the top N, plus the rows around the viewer's own.
- **The rider character is shown on the row** (a column), not split into separate boards. A per-character filter can
  come later without new data.
- **Showoff shares its event's Jam board** (round LE, the user's decision of 2026-12-11: section 8). Its row carries a
  small "1v1" tag (the API's `format`: 9.3), so a score set in a Showoff stays recognisable. Before LE, Showoff was
  left out: it shares the pickups between its two riders (a rival can take your multiplier), so its scores were held
  not comparable with Jam's (per-rider pickups since round JP); the user ruled a 1v1's high score at least as
  impressive. Showoff wins still feed ranked later (DESIGN.md 7.1, N5).
- **Heats:** each finished heat is a run of its own, so a 3-heat Jam can put three entries in. Only the best counts on
  the board.
- **Imported tracks (Track Packs):** keyed by the track's content hash (round TO, alpha A7: section 14). A changed
  track is a new board.
- **Board ids (round LB1):** `<event>-<location code>`, lower case: `race-ara1` (Snow Jam's race), `bigair-cba2`,
  `bcjam-abc1` (Happiness's Backcountry Jam), `peakrace-ebc3` (the All Peak Race). The event is the hub's key
  (race, slopestyle, bigair, superpipe, bcjam, peakrace, peakjam), the code SSX 3's eBELocationID name (ARA1 .. EBC3).
  Stable, URL-safe. Track Packs (round TO) add ids of their own form, `<event>-<game>-<the content hash's first 12
  hex>` (`race-tricky-4d4d0dcf6222`), with `game` and `pack` set (section 14). The full list: section 9.6.

## 2. Which runs count

A run is recorded when all of these hold:
1. It's the race server's own result (section 3). The client never reports a time or a score.
2. The rider finished, and was present at the finish. Not DNF, not AUTO (round VF's rule: the bot at the finish).
3. A human rode it. AI riders never enter a board.
4. ~~The race used the event's **default rules** (Q-LB1 below)~~. **Round LE (2026-12-11): any rules.** The lobby's
   options (contact on or off, the AI riders on or off, any humans / AI split, the heats and their scoring) change
   no run's validity: online, every rider has maxed stats and the hub writes `cheat 0` for every slot.
5. The build is a live alpha build (the hub already refuses others at sign-in).

**As built (round LB1; round LE's changes marked):**
- *Default rules (superseded by round LE: any rules count):* the rules a run feels are the event's defaults: the
  contact rule (a race's: on; a Jam's riders are always ghosts) and, in a race, the open slots filled with AI riders
  (Quick Match's way; a lobby with the AI riders off is a different race). The heats and the match's scoring (points
  / time, best / total) change no run: each heat is a run of its own.
- *Solo runs (the user's decision, 2026-12-11, round SJ; paraphrased):* a private lobby's solo Jam and solo Race both
  count, the Race with the AI riders on or off: a Jam's riders are ghosts, so a Jam is a solo run anyway, and race
  records usually come from one human against five AI. So one human with no AI riders is the default rules' equal
  (ssx3hub/records.py `board_of`); a Race of 2-6 humans with the AI riders off still counts on no board (not part of the
  decision; it counts since round LE). Free Ride alone has no board, as Free Ride never has. HUB.md 43.5;
  MODES_ONLINE.md 21.
- *Every online run (the user's decision, 2026-12-11, round LE; paraphrased):* any online race counts on its board,
  whatever the humans / AI split, contact on or off, a private lobby or Quick Match: today's lobby options don't
  change whether a run is valid. Jam and Showoff both count, on one board per course and event (still 26): a high
  score in a 1v1 is at least as impressive as in a Jam, and a Showoff's row shows a small "1v1" tag, in the game's
  Records tab and in the API (for the website later). Unchanged: AUTO (a run counts unless the bot was riding at the
  finish: round VF, fork issue #8), each heat its own run (the board keeps the best single heat; never a match's
  total), Free Ride off the boards, and a did-not-finish, a 0-point run and a test race left out. Track Packs'
  boards come with alpha A7. Section 13.
- *AUTO:* the bot drove the rider's finish crossing (round VF's rule: the server's "slot S crossed the finish line at
  race tick T (the bot driving | the player driving ...)" line, in that heat's ticks). A finish with no crossing seen
  counts as AUTO.
- *A trick run of 0 points* enters no board.
- *Not on a board* (their races and riders are still kept, section 10.2): Free Ride, the test races
  (`--test-force-event`). (Showoff until round LE; Track Packs tracks until round TO, section 14.)
- *Which heats:* a match's heats each count once their heat ends (the server's "heat H of N over" line), whatever
  ends the match later (the host's End match, a crash). A single-heat race counts only when it finished (not ended by
  the host).

## 3. Why the results can be trusted

- **The race server runs the race itself.** It simulates every rider from their inputs, on its own copy of the game
  data, and the clients' state is corrected to it. A modified client or modified data can't change a time or a score;
  it can only send pad inputs.
- **What it can't catch:** inputs made by a program (a macro, or a tool-assisted run). No server can tell those from a
  skilled human.
- **Answer for later:** keep the input log of every run that enters a board's top 10. The server already has the
  inputs. A run is a few minutes of 60 Hz pad states, which compresses to tens of KB.
  - Anyone can re-simulate a kept log on the server and get the same result (the determinism gates guarantee it).
  - A replay viewer can show it.
  - A moderator can remove a run that looks inhuman.
- **The time is exact:** the finish tick x the field period (the server logs "crossed the finish line at race tick
  T"), shown as the game's own clock would show it. As built: `time_ms` = the game's finish time in 1/60 s x 1000 /
  60, rounded down (the hub's `time_ms`, the clock at 60 ticks a second).

## 4. Storage and service

- **SQLite on the alpha VPS:** one file next to the hub's state. Python's own sqlite3, so nothing to install. It
  outgrows nothing at alpha scale. As built: `state/results.db` (WEB.md's name); the tables in section 10.2.
- **Tables:**
  - `runs`: id, board, account, display name at the time, character, value, race id, heat, build, epoch, time, and a
    kept input log reference (or null).
  - The board view: each account's best per board and epoch.
- **Epochs:** a change to the simulation (a physics fix that moves times) would make old runs unfair. Each board
  carries an epoch: a new simulation hash starts a new epoch, and the old boards stay readable as archives.
  - The alpha's boards are their own epoch: Q-LB5.
- **The calls (HUB.md 5.1's Records row, already planned):**
  - `GET /v1/records/{board}?around=me`
  - `GET /v1/me/records`
  - The results' `race.results` event gains each human's `best` / `rank` / `new_best`.

## 5. Where it shows

| Where | What | Step |
|---|---|---|
| The lobby's results (after a race) | per human: "New best", "#N on the board" | L2 |
| The online hub: the Records tab (HUB.md S15; built, section 41) | the track and event pickers; the top 10 and the rows around you; your bests; the lobby's "#N" opens its board | L3 |
| The in-game records screen | stays skipped online (round RS) | |
| A website (later) | the same boards, read-only, from the same calls, on the alpha's https domain; rider names only, never Discord ids | L5 |

## 6. Steps and sizes

| Step | What | Size | Needs |
|---|---|---|---|
| L1 | Record: the hub writes each eligible run to SQLite at the race's end (section 2); the epoch; a test that runs a race and reads the board back. **Built (round LB1, section 10)** | M | Q-LB1..4 |
| L2 | Results badges: new best and rank in the lobby's results. **Built (round LB1)** | S | L1 |
| L3 | The Records page in the online hub (pc/ui): pickers, the top 10, around me, your bests. **Built (round LB3, section 11)** | M-L | L1 |
| L4 | Kept input logs for top-10 runs, and a re-simulation check tool. **Built (round L4, section 12)** | M | L1 |
| L5 | The website's read-only pages | M | L1, Q-LB6 |

Suggested order: L1 + L2 together (small, and every race from then on feeds the boards), then L3, then L4 / L5 when
the user wants them.

## 7. Not in this design

- Ranked ratings (OpenSkill, DESIGN.md 7.1 / N5): a separate system. It shares only the result source.
- Per-character boards, filters by region or by date ("this week"): later, from the same `runs` table.
- Friends' boards: with the friends feature (HUB.md H7).

## 8. The user's decisions

| # | Question | Decided |
|---|---|---|
| Q-LB1 | Which rules count? Only the default rules, or a board per rule set (contact on / off)? | **Default rules only** (2026-12-10, the suggested answer; as built: section 2). **Superseded 2026-12-11 (round LE): every rule set counts, on the one board** |
| Q-LB2 | One board per track and event, with the character shown; or a board per character too? | **One board, the character shown** (2026-12-10) |
| Q-LB3 | Do runs in private lobbies count, or only Quick Match? | **Both** (2026-12-10): the server checks them the same way |
| Q-LB4 | Does a run with no other human count (1 human + AI)? | **Yes**, a time trial (2026-12-10) |
| Q-LB5 | Reset the boards when the alpha ends (archived, not deleted)? | **Yes**: the alpha is its own epoch (2026-12-10; `--records-epoch alpha`) |
| Q-LB6 | A public website showing rider names: OK when it comes? | **Yes, for the alpha** (2026-12-10): public reads need no sign-in, rows show the rider names; account and Discord ids are never exposed |

**More of the user's decisions (2026-12-10):**
- **Deleted accounts** (WEB.md Q-WEB8): their runs stay, shown as "Deleted rider".
- **An account's deletion and the removal of records are separate.** Deleting an account removes none of its runs.
  An admin (the website's panel later, through the internal API) can moderate the records: remove or restore one
  run, or all of an account's runs on a board or on every board, each with the actor and a reason; an admin read
  shows the removed runs with when, by whom and why. Every moderation action is logged (who, what, why, when) in a
  table the panel can list. Until the internal API, an ops command does it (section 10.4).
- **No editing of a run's value** (its time or score). Nothing edits one.

**The user's decisions of 2026-12-11 (round LE; paraphrased):**
- **Every online run counts**, whatever its humans / AI split, contact on or off, a private lobby or Quick Match.
  Today's lobby options don't change whether a run is valid (online every rider has maxed stats, and the hub writes
  `cheat 0` for every slot, so no option can skew a run). This replaces Q-LB1's "default rules only".
- **Jam and Showoff both count**: a high score in a 1v1 is at least as impressive as in a Jam. **Showoff shares the
  course's board with Jam** (one board per course and event, still 26), and a Showoff's row carries a small "1v1"
  tag in the game's Records tab and in the API (so the website can show it later).
- **Bot-ridden runs:** today's rule stays: a run counts unless the bot was riding at the finish (round VF, fork issue
  #8).
- **Free Ride** stays off the boards. **Heats:** each heat is its own run; the board keeps the best single heat (as
  before), never a match's total.
- **Unchanged:** a did-not-finish, a 0-point run and a test race are left out. Track Packs' boards: round TO
  (section 14).


## 9. API v1: the records (for the website and the game; round LB1)

The hub serves these on its HTTP API, beside the game's calls: on the alpha `https://<the alpha's domain>/v1/...`
(Caddy routes `/v1/*` to the hub). The website's server calls the same reads over the hub's internal API (round
LB2: `/i/v1/records*`, HUB.md section 40): the hub builds every reply below in one function per read, which takes the
viewer and the account explicitly (`boards_json`, `board_json`, `bests_json` in tools/online/hub_stub.py, with the
shared epoch and paging checks `records_epoch`, `records_paging`), so both APIs give the same JSON (and ETags). The
race reads (a rider's race history, one race's result) are the internal API's only (9.8). This section is the
contract: a change to a shape is a change here first.

### 9.1 Conventions
- **JSON**, UTF-8, `Content-Type: application/json`. Times are ISO 8601 in UTC to the second (`"2026-12-10T15:20:31Z"`).
- **No sign-in** for the public reads (Q-LB6). `around=me` and `/v1/me/records` need the game's access token:
  `Authorization: Bearer <access>` (HUB.md section 7). A public read with a valid token marks the viewer's rows
  (`"you": true`) and is then private (below); an expired or unknown token on a public read is ignored.
- **Never an id that leads to a person:** no account id, no Discord id or name, in any reply. Rows carry the rider
  name the account has **now** (a rename shows on every board at once), and a deleted account's rows read
  `"Deleted rider"`. `run_id` (a run's number) and `run_key` (its race) identify runs, not accounts.
- **`deleted`** (round LB2): every row (boards, bests, and the internal API's race riders, runs and crash reports)
  says whether its account was deleted (`true`: the name reads "Deleted rider"; the website links a rider's name only
  when it is `false`). One function decides the name and the flag for every read (`rider_shown`).
- **Values are raw:** `kind` says which: `time_ms`, the finish time in milliseconds on the game's clock (60 ticks a
  second: the finish tick x 1000 / 60, rounded down), shown `m:ss.cc`; or `score`, the event's points. `better` says
  the order: `lower` (times) or `higher` (scores).
- **Ranks and ties:** a board's row is each account's best run in the epoch (removed runs left out). `rank` = 1 + the
  number of rows strictly better: one value shares a rank (two at 1:56.66 are both #1, the next #3), and rows of one
  value are listed earlier run first (then the lower `run_id`).
- **Epochs:** every read takes `epoch=` (default: the current one, the epoch new runs go in). The alpha's is `alpha`
  (Q-LB5); a new epoch starts empty and the old ones stay readable.
- **Rate limit:** the hub's per-address limit (on the alpha: 10 calls a second, a burst of 20): over it `429` with
  `Retry-After` (seconds).
- **Caching:** a public `200` has `Cache-Control: public, max-age=60` and an `ETag` (strong, quoted); send it back as
  `If-None-Match` and an unchanged reply is `304 Not Modified` with no body. A reply for a signed-in viewer has
  `Cache-Control: private, no-store`; errors `no-store`. Each board's `updated_at` changes when a run goes on it or a
  run of it is removed or restored.

### 9.2 `GET /v1/records`: the boards
Query: `epoch` (optional), `top` (optional, round WLB: 1-3). Every board of the catalogue, with or without entries, in the hub's track order.

```json
{
  "epoch": "alpha",
  "epochs": [
    {"id": "alpha", "label": "Alpha", "started_at": "2026-12-10T15:00:00Z", "ended_at": null, "current": true}
  ],
  "boards": [
    {"id": "race-ara1", "game": "ssx3", "pack": -1, "location": 0, "code": "ARA1", "type": "race", "peak": 1,
     "event": "race", "event_name": "Race", "format": "", "title": "Snow Jam", "name": "Snow Jam - Race",
     "kind": "time_ms", "better": "lower", "entries": 12, "updated_at": "2026-12-10T15:20:31Z"},
    {"id": "bigair-cba2", "game": "ssx3", "pack": -1, "location": 9, "code": "CBA2", "type": "bigair", "peak": 2,
     "event": "bigair", "event_name": "Big Air", "format": "jam", "title": "Launch Time",
     "name": "Launch Time - Big Air", "kind": "score", "better": "higher", "entries": 0, "updated_at": null}
  ]
}
```

A board's fields:

| Field | Meaning |
|---|---|
| `id` | the board id (section 1): stable, URL-safe, the path of `/v1/records/{board}` |
| `game`, `pack` | `"ssx3"` and -1; Track Packs' boards (round TO, section 14): `"ssx"` (SSX (2000)) 0, `"tricky"` 1 |
| `location`, `code`, `type`, `peak` | the track: SSX 3's location (0-16) and its code, the hub's track type (race, slopestyle, bigair, superpipe, backcountry, marathon: with `location`, the key of the hub's track table, HUB.md section 37), its peak (1-3) |
| `event`, `event_name`, `format` | the event (race, slopestyle, bigair, superpipe, bcjam, peakrace, peakjam), its name, and `"jam"` for a trick event's board (`""` for a race) |
| `title`, `name` | the track's name ("Snow Jam", "Peak 2"), and the board's ("Snow Jam - Race", "Peak 2 Race") |
| `kind`, `better` | `time_ms` / `lower`, or `score` / `higher` |
| `entries` | the rows on it in that epoch (accounts with a best) |
| `updated_at` | its last change (a run in, or moderation), or null |
| `top` | only with `?top=N` (round WLB, N 1-3; 0 or none: no `top`): the board's first N rows, as its own page's (9.3, ties shared), `[]` for an empty board. The website's leaderboards read it (WEB.md 6.9); `top` past 3 or not a number is `400` |

An epoch: `id` (1-32 of `a-z 0-9 -`), `label`, `started_at`, `ended_at` (null while current), `current`.

### 9.3 `GET /v1/records/{board}`: one board
Query (all optional):

| Parameter | Meaning |
|---|---|
| `epoch` | the epoch (default: the current) |
| `limit` | rows a page, 1-50 (default 25) |
| `offset` | the first row (0-based; default 0), or |
| `page` | a 1-based page of `limit` rows (wins over `offset`) |
| `around` | `me`: also the rows around the signed-in viewer's (two above, two below); needs the access token |

```json
{
  "board": {"id": "race-ara1", "game": "ssx3", "pack": -1, "location": 0, "code": "ARA1", "type": "race", "peak": 1,
            "event": "race", "event_name": "Race", "format": "", "title": "Snow Jam", "name": "Snow Jam - Race",
            "kind": "time_ms", "better": "lower", "entries": 3, "updated_at": "2026-12-10T15:20:31Z"},
  "epoch": "alpha",
  "total": 3,
  "offset": 0,
  "limit": 25,
  "rows": [
    {"rank": 1, "run_id": 41, "name": "Zephyr", "deleted": false, "character": 4, "character_name": "Zoe",
     "value": 113333,
     "at": "2026-12-10T15:20:31Z", "build": "0.5.0-alpha+b5f7075d", "build_label": "ALPHA 0.5.0 (b5f7075d)",
     "epoch": "alpha", "run_key": "race7_37401_20261210-151812", "heat": 1, "format": "race", "you": false},
    {"rank": 2, "run_id": 17, "name": "Kestrel", "deleted": false, "character": 8, "character_name": "Psymon",
     "value": 115000,
     "at": "2026-12-10T14:02:10Z", "build": "0.5.0-alpha+b5f7075d", "build_label": "ALPHA 0.5.0 (b5f7075d)",
     "epoch": "alpha", "run_key": "race3_37400_20261210-135955", "heat": 2, "you": false},
    {"rank": 3, "run_id": 9, "name": "Deleted rider", "deleted": true, "character": 0, "character_name": "Moby",
     "value": 126666,
     "at": "2026-12-10T13:41:02Z", "build": "0.5.0-alpha+b5f7075d", "build_label": "ALPHA 0.5.0 (b5f7075d)",
     "epoch": "alpha", "run_key": "race1_37400_20261210-133844", "heat": 1, "you": false}
  ],
  "around": null,
  "viewer_row": null
}
```

- `total`: the rows on the board (for paging); `rows`: `offset` .. `offset + limit - 1` of them.
- `around`: null without `around=me`; with it, up to five rows around the viewer's (`[]`: the viewer has no row).
- `viewer_row`: the signed-in viewer's own row (null: signed out, or no row), whatever the page.

A row's fields:

| Field | Meaning |
|---|---|
| `rank` | the rank (9.1's tie rule) |
| `run_id` | the run's number (the moderation's handle) |
| `name` | the account's rider name now; `"Deleted rider"` |
| `deleted` | the account was deleted (round LB2): `name` is `"Deleted rider"`; link a name only when false |
| `character`, `character_name` | the rider ridden: 0-9 (Moby, Kaori, Allegra, Mac, Zoe, Griff, Elise, Nate, Psymon, Viggo) |
| `value` | ms (`time_ms`) or points (`score`) |
| `at` | when the run went in (its heat's end) |
| `build`, `build_label` | the race server's build id, and as the game shows it |
| `epoch` | the epoch |
| `run_key`, `heat` | the race (its run folder's name, `race<N>_<port>_<start YYYYmmdd-HHMMSS>` on the hub's clock, UTC on the alpha VPS; unique) and the heat (1-3) |
| `format` | (round LE) the run's own format: `race` (a race's board), `jam` or `showoff` (a trick event's board: a Showoff's run, shown with the "1v1" tag). Every row of a hub since LE carries it; an older hub's rows have none (read a missing one as the board's) |
| `you` | the signed-in viewer's row |

### 9.4 `GET /v1/me/records`: the viewer's bests (access token)
Query: `epoch` (optional). The viewer's best on each board it has a row on, with its rank and the board's entries.

```json
{
  "epoch": "alpha",
  "bests": [
    {"board": "race-ara1", "board_name": "Snow Jam - Race", "kind": "time_ms", "entries": 3,
     "rank": 1, "run_id": 41, "name": "Zephyr", "deleted": false, "character": 4, "character_name": "Zoe",
     "value": 113333,
     "at": "2026-12-10T15:20:31Z", "build": "0.5.0-alpha+b5f7075d", "build_label": "ALPHA 0.5.0 (b5f7075d)",
     "epoch": "alpha", "run_key": "race7_37401_20261210-151812", "heat": 1, "you": true}
  ]
}
```

The website's per-account bests (a rider's profile) are the same function for an account given by id
(`bests_json(account_id, epoch)`), over the internal API; `/v1` has no call that takes an account id.

### 9.5 Errors
Every error is JSON `{"error": WORD, "message": TEXT}` (the hub's shape everywhere; TEXT is for people):

| Status | `error` | When |
|---|---|---|
| 400 | `bad_request` | `limit` not 1-50, `offset` / `page` not a whole number in range, `around` other than `me` |
| 401 | `signed_out` | `/v1/me/records` or `around=me` without a valid access token |
| 404 | `not_found` | no such board (`"No such board."`), no such epoch (`"No such epoch."`), no such call |
| 405 | `not_allowed` | a method other than GET |
| 429 | `rate_limited` | over the rate limit (`Retry-After`, and `retry_ms` in the body) |
| 503 | `records_off` | the hub runs without records |

```json
{"error": "not_found", "message": "No such board."}
```

### 9.6 The boards (26 today)

| Board | Name | Type | Peak | Kind |
|---|---|---|---|---|
| `race-ara1` | Snow Jam - Race | race | 1 | time_ms |
| `race-bra2` | Metro-City - Race | race | 1 | time_ms |
| `race-cra3` | Ruthless Ridge - Race | race | 2 | time_ms |
| `race-dra4` | Intimidator - Race | race | 2 | time_ms |
| `race-era5` | Gravitude - Race | race | 3 | time_ms |
| `slopestyle-ass1` | R&B - Slopestyle | slopestyle | 1 | score |
| `slopestyle-dss2` | Style Mile - Slopestyle | slopestyle | 2 | score |
| `slopestyle-ess3` | Kick Doubt - Slopestyle | slopestyle | 3 | score |
| `bigair-aba1` | Crow's Nest - Big Air | bigair | 1 | score |
| `bigair-cba2` | Launch Time - Big Air | bigair | 2 | score |
| `bigair-eba3` | Much-2-Much - Big Air | bigair | 3 | score |
| `superpipe-bhp1` | The Junction - Super Pipe | superpipe | 1 | score |
| `superpipe-chp2` | Schizophrenia - Super Pipe | superpipe | 2 | score |
| `superpipe-ehp3` | Perpendiculous - Super Pipe | superpipe | 3 | score |
| `race-abc1` | Happiness - Race | backcountry | 1 | time_ms |
| `bcjam-abc1` | Happiness - Backcountry | backcountry | 1 | score |
| `race-dbc2` | Ruthless - Race | backcountry | 2 | time_ms |
| `bcjam-dbc2` | Ruthless - Backcountry | backcountry | 2 | score |
| `race-ebc3` | The Throne - Race | backcountry | 3 | time_ms |
| `bcjam-ebc3` | The Throne - Backcountry | backcountry | 3 | score |
| `peakrace-abc1` | Peak 1 Race | marathon | 1 | time_ms |
| `peakjam-abc1` | Peak 1 Jam | marathon | 1 | score |
| `peakrace-dbc2` | Peak 2 Race | marathon | 2 | time_ms |
| `peakjam-dbc2` | Peak 2 Jam | marathon | 2 | score |
| `peakrace-ebc3` | All Peak Race | marathon | 3 | time_ms |
| `peakjam-ebc3` | All Peak Jam | marathon | 3 | score |

### 9.7 The results' badges (L2: race.results)
The game's `race.results` event (HUB.md section 2.6) gains, on the row of each human whose run of this race went on a
board: `best` (the account's best there now: ms or points), `rank` (its rank) and `new_best` (true when this race
set that best); and the results gain `"board": {"id": "race-ara1", "kind": "time_ms", "epoch": "alpha"}`. Rows of
riders with no run on the board (AI, DNF, AUTO, 0 points) have none of the three. (Round LE: a Showoff's results get
them too, on its event's Jam board.)

### 9.8 The internal API's records calls (round LB2; HUB.md section 40)
The website's server reads and moderates the records through the hub's internal API (a Unix socket and a bearer
secret; never public). Its records calls:
- `GET /i/v1/records`, `/i/v1/records/{board}`, `/i/v1/accounts/{id}/records`: 9.2-9.4's replies from the same
  functions and checks, with an ETag (`Cache-Control: no-cache`; 304). Instead of `around=me` and the access token:
  `around={account id}` (the rows around that account's) and `viewer={account id}` (its rows `you`, `viewer_row`);
  the account's bests take the account id in the path. Round LE: their rows carry 9.3's `format` too, and so do the
  moderation's runs (web/contracts/internal-api.json: RecordRow, BestRow, Run).
- **The race reads** (H1): `GET /i/v1/races?account=&track=&event=&outcome=&after=&limit=` (a rider's or any race
  history, newest first, keyset pages) and `GET /i/v1/races/{run_key}` (one race's result: every rider, AI and DNF
  too, their heats and their runs on the board; ETag). Each rider's `name` and `deleted` come from `rider_shown`
  (the name now, as on the boards), and `name_at_time` is the name it raced under ("Deleted rider" for a deleted
  account): a renamed rider's old races show both.
- **Moderation:** `GET /i/v1/runs` (any run, removed ones too, by account, board, epoch), `/i/v1/runs/{id}`,
  `/i/v1/runs/log` (the moderation log), and `POST /i/v1/runs/{id}/remove|restore`, `POST
  /i/v1/accounts/{id}/runs/remove|restore {"board": ID|"all"}`: `Records.moderate` with the website's actor
  (`X-Actor`, an account id) and reason (`X-Reason`), in the same `mod_log` as the admin socket's (actor `ops`).
- **Tests:** `hub_stub.py --fixture DIR` writes a deterministic results.db and state for the website's tests (HUB.md
  40.7).

## 10. The build: round LB1 (2026-12-10; L1 + L2)

### 10.1 Where
- **tools/online/hub_stub.py** (the alpha hub; Python's standard library only): the section "round LB1" (class
  `Records`, the catalogue `BOARDS`, `board_of`, the reads, `adm_records`), the race's hooks (`Race.records_start`,
  `record_heats`, `record_results`), the API (`Handler.records_call`) and the options:
  - `--records FILE`: the SQLite file. Default `results.db` beside `--state` (the alpha: `/state/results.db`, so
    `/srv/ssx3/state/results.db` on the box); without `--state` (tests, the dev hub) in memory; `:memory:` too.
  - `--records-epoch ID` (default `alpha`), `--records-epoch-label TEXT`: the epoch new runs go in. Starting the hub
    with a new id closes the open epoch (`ended_at`) and opens the new one, empty; an old id reopens it.
  - `--records-dump [BOARD]`: offline and read-only, the file's boards (entries) and each one's top 10 (BOARD: its
    top 50); with `--state` the current names.
- **pc/hub** (the game): race.results' `rank` / `best` / `new_best` (hub.h `PcHubStanding`, hubhttp.cpp), the
  client's log line (`(board #N, best V, NEW BEST)`), and the lobby's Last match card (hublobby.cpp): on the row of
  each rider with a run on the board, a "#N" badge (gold for the top 3) where the AUTO badge sits (a run the bot rode
  in never counts) and a lime "New best" before it. hubfake.cpp's made-up results show both on your row.

### 10.2 The tables (schema_version 1)

| Table | One row per | Columns |
|---|---|---|
| `meta` | setting | `schema_version` |
| `epochs` | epoch | id, label, started_at, ended_at |
| `boards` | board (section 9.6; rewritten from the hub's table at each start) | id, game, pack, location, code, type, peak, event, kind, better, title, json, updated_at |
| `races` | race (its run folder's name, `run_key`) | race_id, started_at, ended_at, outcome (racing, finished, ended, crashed, called_off, failed; lost: the hub stopped during it), the track (pack, location, engine, title, mode, type), format, event, rules_json, from_lobby (no code), humans, ai, heats, build, data_hash, epoch, board, board_why (why it has none) |
| `race_riders` | rider of a race, AI and DNF too | run_key, slot, account_id (null: AI), name_at_time, character, place, finished, dnf, auto, time_ms, score, match_total |
| `race_heats` | heat x rider (a single-heat race: heat 1) | run_key, heat, slot, place, value (ms or points), dnf, auto (-1: no finish seen) |
| `runs` | eligible run (a human's, on a board) | id, board, epoch, account_id, name_at_time, character, value, sv (the sort value: the time, or minus the score), run_key, heat, slot, build, at, removed_at, removed_by, removed_reason |
| `mod_log` | moderation action | id, at, actor, action (remove, restore), target ("run 41", "account N, board B", "account N, every board"), reason, runs (changed) |
| view `bests` | account x board x epoch | the account's best run there (removed runs left out; ties: the earlier run) |

Schema 5 (round ACHUB, HUB.md 96) adds the achievements' tables and changes none:

| Table | One row per | Columns |
|---|---|---|
| `ach_steps` | earned step | account_id, id, step, at, xp, history (earned by the events from before the list), seen (the game has shown it) |
| `ach_state` | account | agg (its events summed up, JSON), sig (which events that holds), rules, updated_at |
| `ach_feats` | event x heat x account | the server's `[feat]` counters as JSON; heat 0: where it rode; ride: a career ride outside an event |
| `ach_friends` | event x account | rode it with a friend |
| `ach_legacy` | account x title | a title from before the list that its holder keeps |

An achievement's XP is a row of `xp_events` (reason and source `achievement`, run_key `ach:ID:STEP`). Its banner is a row of
`unlocks` of kind `ach-banner`: a hub of 0.10.6 reads `banner` as a number.

- **Times are Unix seconds** (REAL) in the file; the API gives ISO 8601.
- **The display name** is stored with each run (`name_at_time`); the board shows the account's current one
  (`shown_name`: the one place that decides, so Q-WEB8's answer can change it).
- **Writes:** a heat's runs at its end (the run loop reads the server's log each second), the race's row at its start,
  its riders and heats at its end (before race.results goes out, so the badges are in it). One connection under the
  records' own lock (never inside the hub's `LOCK` the other way round); WAL; a failed write is logged and never
  stops a race or its results.

### 10.3 Per-heat results: the server's lines (no new line needed)
The stub learns a heat's results from the race server's log: "[match] heat H of N over at race tick T: R: place P,
time|score V, dnf D; ..." (pc/net/match.cpp `LogHeat`, every heat of a match of 2-3 heats) and AUTO from "[net]
server: slot S crossed the finish line at race tick T (the bot driving | the player driving; ...)" (netgame.cpp: each
heat's crossings, round HT1), matched to the heat by its ticks (the crossing lines come before the heat's line,
about 34 ticks earlier: the results gate). A single heat: the standings, the characters, the format's line (Jam) and
the crossings. So no server change was needed.

### 10.4 Moderation and ops (the admin socket; the website's: 9.8)
The admin's `records` command (the admin socket: `sudo ssx3-ops admin records ...`; the actor is `ops`):

| Command | What |
|---|---|
| `records boards [EPOCH]` | the boards with entries |
| `records board BOARD [EPOCH]` | the admin read: the ranked rows and the removed runs (unranked, with when, by whom, why), with account ids |
| `records remove RUN_ID REASON` / `records restore RUN_ID REASON` | one run |
| `records remove-account WHO BOARD\|all REASON` / `records restore-account ...` | an account's runs on a board, or every board (WHO: an account id, or a rider name; a deleted account: its id) |
| `records log [N]` | the moderation log, newest first |
| `records backup` | the consistent copy `state/results.backup.db` (OPS.md (private notes) section 6) |

The functions behind them take the actor and the reason (`Records.moderate`, `board_json(..., admin=True)`,
`Records.mod_log`): the internal API calls them with the website's actor (round LB2: `X-Actor`, `X-Reason`; 9.8).
Account deletion (`delete WHO`) leaves the runs; they read "Deleted rider".

### 10.5 Checks (round LB1)
- `hub_stub.py --self-test`: `records_self_test` runs races from made-up server logs through the real code paths:
  recording; eligibility (a DNF, AUTO, AI riders, contact off, no AI fill, Showoff, Free Ride, a test race, a 0-point
  run all left out; 1 human + AI counted); the best per account (a slower run keeps the best, a faster one is "new");
  a 2-heat Jam's heats (each a run; heat 2's AUTO, DNF and 0 points out); the badges in race.results; the API (the
  index, a board, paging, the ETag's 304, around=me, /v1/me/records, every error, no account id in a reply, the
  current name, "Deleted rider"); moderation (a run, an account's runs on every board, restore, the log, a reason
  required, the admin command); epochs (a new one empty, the old one readable); the consistent copy and the dump.
- hub_check.sh's `check_records` (every run, Windows) and the Linux hub race: HUB.md section 39.4.

## 11. The build: round LB3 (2026-12-10; L3)

The Records tab in the online hub (pc/ui), reading the API v1 as a client: HUB.md section 41 (what it shows, the
data, the lobby's "#N", the tests). For the API, in short:
- **The index** goes without the sign-in so its ETag holds (If-None-Match; 304 keeps it); a board (`around=me`) and
  `/v1/me/records` go signed in (private, no-store). Each read at most once a minute per board (the API's max-age),
  on entering the tab and on a new board; never two at once.
- **The client reads** `boards[]` (`id`, `name`, `title`, `event_name`, `location`, `type`, `peak`, `kind`,
  `entries`; `game` ssx3 and `pack` -1 only), `epoch` and `epochs[].label`; a board's `total`, `rows`, `around`,
  `viewer_row`; `bests[]` (`board`, `entries`, `rank`, `name`, `character`, `value`); race.results' `board.id`. No
  change to the API was needed.
- **The check:** hub_check.sh `--after` (the host's steps after race 1) and `check_records_ui` (the client's views
  against the board read back).

## 12. The build: round L4 (2026-12-11; L4)

The input log of every run that enters a board's top 10 is kept, and a tool re-runs a kept log offline on the
release's own race server and compares what comes out with the records. Section 3's "answer for later", built; no
replay viewer.

### 12.1 The log (pc/net/inputlog.h, inputlog.cpp; pc/net/netgame.cpp)

Every race server writes its race's input log, `runs/<race>/inputs.ssx3il` (the hub's `SSX3_NET_INPUT_LOG`), at
each heat's end and again at its exit (each write replaces the last, through a `.tmp`):
`[net] server: the input log (exit): 14295 ticks of 1 human slot(s), 1 heat(s), 1 crossing(s), 5177 bytes (the
frames raw 357375) in ...`.

- **The frames:** every frame the server closed, from race tick 0 to the last: each human slot's flags (late,
  carried, absent, AUTO) and its 24 pad values as the server simulated them. An absent rider's frames hold the bot's
  commands with its AUTO flag, and the frames between heats are the neutral ones the server recorded, so the re-run
  needs nothing else. The AI riders need no input: the race's seed and the simulation make them.
- **What a re-run needs besides:** the descriptor (the race server's `race.txt`, with every player name blanked), the
  build (`SSX3_BUILD_REV` and its id), the disc's data hash and the race tables' hash, the epoch (`SSX3_NET_EPOCH`:
  the hub's records epoch), each heat's first tick, the host's End match (the closed tick it came at and the tick it
  ended the match), each finish crossing (heat, slot, race tick, the bot's or the player's) and the server's state
  hash every 30 ticks.
- **Never in it:** names, account ids, Discord ids, addresses. Slots only.
- **The format** (version 1; a reader refuses any other): a text header of `key value` lines ending in `.`, then the
  payload: the descriptor, the frames, the hashes (8 bytes each, little-endian, 0 for a tick not hashed). The frames
  are stored slot by slot and column by column (a slot's flags over every tick, then each pad value over every tick),
  run-length coded (a LEB128 token: odd = a run of one byte, even = literal bytes): a pad value held for seconds is
  a few bytes. The header's `sum` (FNV-1a 64 of the payload) catches a damaged or edited file; it is no signature
  (the format is public), so the hub records each kept file's sha256 too.

| Header line | Example |
|---|---|
| `ssx3inputlog 1` | the format and its version |
| `build`, `build_id` | `0.5.1-alpha.dev+8cd350d3.local`, `b7f5d599` |
| `data`, `tables` | `2cec1430` (the disc's data hash, as the hub's `--data`), `6cc49802` |
| `epoch` | `alpha` (`-` with no records) |
| `slots`, `ticks` | `1`, `14295` (race ticks 0 .. 14294) |
| `heats N first...` | `heats 2 0 2145` |
| `end CLOSED TICK` | `-1 -1` (no host's end) |
| `finish H S T B` | `finish 1 0 13853 0` (one line per crossing, in order) |
| `hash_every`, `hashes` | `30`, `477` |
| `test NAME=value ...` | only a log ridden with test switches that change the race (round K14b, 12.3) |
| `desc`, `frames`, `sum` | the payload's parts in bytes; the sum in 16 hex |

**Sizes (measured, round L4):**

| Race | Ticks | Human slots | Frames raw | The file |
|---|---|---|---|---|
| Snow Jam race, 1 human + 5 AI (scripted ride) | 14,295 (3:58) | 1 | 357 KB | 5.2 KB |
| Crow's Nest Big Air Jam, 2 heats, 1 player + 2 on AUTO | 4,593 | 3 | 161 KB (heat 1) | 3.8 KB |
| Snow Jam race, 6 human slots: 1 player, 5 on AUTO (the bots' commands in the frames) | 14,107 (3:55) | 6 | 2.1 MB | 15.3 KB |
| net_selftest's log (a stick moving every 3-6 ticks in each slot, one slot's stick noise every tick) | 3,000 | 4 | 300 KB | 10.9 KB |

The state hashes are 8 bytes per 30 ticks (2.9 KB for 3 minutes), the descriptor about 1 KB. So a 3-minute race of
6 is about 12 KB as the bots ride it; the unit test's pads would make it about 60 KB. The ceiling: both sticks of
every slot changing every tick are 2 literal bytes a tick a slot, about 130 KB for 3 minutes of 6 humans.

### 12.2 Keeping (tools/online/hub_stub.py)

- **When:** as each heat's runs are recorded (section 10.1), the runs that are in their board's top 10 at that
  moment are marked: the account's best there (the view `bests`) with fewer than 10 better bests (ties are in).
  When the race server exits, the hub reads its log's header (its version, its sum), copies it to
  `state/inputlogs/<run_key>.ssx3il` (0600; `--input-logs DIR` for another folder; the default sits beside
  `--state`, so the backup's tar of state/ takes the logs with it), sets those runs' `input_log` and adds a row to
  `input_logs`. The hub's log: `records: heat 1: run(s) 41 in the top 10 of race-ara1: the race's input log will
  be kept`, then `records: input log kept for run(s) 41: <run_key>.ssx3il, 5,177 bytes, ...`.
- **Not kept:** a run outside the top 10, an account's run slower than its best, a log whose header or sum fails, a
  race server that wrote none (each logged). Those races' logs stay only in their runs/ folder and go with it
  (`ssx3-ops cleanup`: 14 days).
- **A run that drops out of the top 10 keeps its log** until the cap needs the room.
- **The cap:** `--input-logs-cap MB` (default 512). Before a new log is kept, if the folder would pass the cap, the
  logs that no run needs any more go first, oldest first: none of their runs is in its board's top 10 now, and none
  is removed. Logged: `records: input logs over the cap (512 MB): 3 log(s) of runs no longer in a top 10 dropped
  (...)`. If that frees too little, the new log is not kept: `records: input logs at the cap (...), every one a
  top-10 or a removed run's: this log is not kept (raise --input-logs-cap)`. At 5-60 KB a log, 512 MB holds about
  ten thousand; 26 boards x 10 places need 260 at a time.
- **Moderation:** removing a run leaves its log (the evidence), and the cap never drops a removed run's log; restoring
  changes nothing. A deleted account's runs stay (section 8), and so do their logs (they hold no name).
- **The records' schema 2:** `runs.input_log` (the file's name or null) and the table `input_logs` (file, run_key,
  bytes, sha256, kept_at, build, data_hash, epoch, ticks, heats). A schema-1 file gains the column when the hub
  opens it (logged).
- **The API:** no field is added to /v1 or to the internal API (their objects name their fields; the new column
  is in none). The admin socket (HUB.md 42): `records board` marks a run with a kept log `LOG`; `records inputlogs
  [N]` lists the kept logs; `records inputlog RUN_ID` shows a run's.

### 12.3 The re-simulation (SSX3_NET_REPLAY; tools/online/inputlog_check.py)

**The race server's replay mode.** `SSX3_NET_REPLAY=FILE` with `SSX3_RACE` = the log's descriptor runs the race
server with no socket: it refuses a log of another version, build id, data hash or tables hash (exit 6, `[replay]
REFUSED: the log is from build ... ; this server is build ...`), starts the race at once, closes each tick with the
log's frames (the bots' AUTO frames included), starts each next heat at its barrier as the race server did (after
the heat card's shortest showing: about 10 s a heat; its first tick printed beside the log's), ends the match where
the log's host did, and compares its state hash every 30 ticks with the log's (`[replay] MISMATCH: the
state hash of race tick T is ..., the log's ...`, the first only). It runs at 32 vblanks a tick (4 minutes of racing
in about 18 s), prints its crossings and standings as a race does, and ends `[replay] done (exit): race ticks 0 ..
N re-run of the log's M; state hashes compared C, differ D: MATCH`.

**The tool.** `tools/online/inputlog_check.py` (offline, no network, Python's standard library):

    python3 -I inputlog_check.py --server ssx3_server --iso DISC (--run ID --records results.db | --log FILE)
        [--sandbox race_sandbox.py] [--epoch ID] [--out DIR --keep]
    python3 -I inputlog_check.py --info FILE        # the header and the frames' summary

- **It compares:** the state hashes (the server's), each crossing (heat, slot, tick, bot or player) with the log's,
  each rider-heat's place, value and DNF with `race_heats`, and each run's value with `runs` (a time as the board
  has it: ms on the game's clock; a score in points).
- **It prints** `MATCH` (exit 0), or `MISMATCH: <the first difference>` (exit 1), or `REFUSED: <why>` (exit 3).
- **It refuses:** no such run, or no kept log for it; a log whose sum fails; a log of another epoch than the race's
  in the records, or than the epoch checked (default: the records' open epoch; an older epoch's log is checked with
  that epoch's release: `--epoch`); a build other than the race's in the records; and, through the server, another
  build id, data hash or tables hash.
- **Test switches (round K14b):** the re-run starts without the caller's `SSX3_*` settings, so a race ridden with a
  test switch that changes the simulation (`SSX3_CTM_TEST_SCORES`, `SSX3_CTM_TEST_MAXSTATS`, ...: `kTestKnobs`,
  pc/net/netgame.cpp) re-runs as another race. The race server names the ones set in the log's `test` line; the tool
  refuses that log (no run for the boards) unless `--test-knobs` sets them for the re-run, and its result then says
  so. A log older than round K14b names none: it re-runs to a MISMATCH.
- **It proves** that the records are what these inputs give on this build. It can't tell a human's inputs from a
  program's (section 3); a moderator reads the log for that (`--info`, or a viewer later).
- **Where:** on the alpha VPS, `sudo ssx3-ops inputlog-check RUN_ID` (OPS.md (private notes) section 17: the running release, in the
  hub's image and sandbox, no network, a copy of the records); on a dev PC, the command above with a build's
  `ssx3_server` (a Linux server build: `host_build.py --target server`) and the user's disc.

### 12.4 Checks (round L4)

Linux hub races through the sandbox (round P12's launcher), the clean -O2 race server and the -O2 Linux client, the
disc on the Linux file system:
- **Snow Jam race, 1 player + 5 AI:** the server wrote the log under the sandbox; run 1 (#1) kept it, its reference
  set; 476 hashes, 0 bad. `inputlog_check.py --run 1 --sandbox`: re-run in 18 s under the sandbox, 476 state hashes
  equal, the crossing equal, 6 rider-heats equal, the run's 3:47.90 equal: **MATCH**.
- **Tampered:** Cross pressed at one tick (race tick 3000) with the sum redone: **MISMATCH** (the state hash of race
  tick 3000 first; the run 3:40.13 against 3:47.90). Pad value 16 (a stick) set to 100 at that tick instead left
  every state hash and the result as they were (MATCH): that one value at that tick did not reach the simulation.
  A changed value with the old sum kept: **REFUSED** (the sum).
- **Another build** (the header's build and id changed, the sum redone): **REFUSED** by the tool against the records
  (the race's build), and by the race server itself without records (`the log is from build ... (id 0badc0de); this
  server is build ... (id b7f5d599)`). Another data hash: REFUSED by the server. `--epoch beta`: REFUSED. A run
  with no log: REFUSED.
- **A 2-heat Big Air Jam on Crow's Nest** (1 player, 2 HTTP-only humans on AUTO; heat 1 at 0 points, heat 2 2,000):
  heat 2's run (#1) kept the log (3.8 KB, 4,593 ticks); re-run in 24 s, 153 hashes, 6 crossings, 6 rider-heats and
  the run's 2,000 points equal: **MATCH**. Cross pressed at tick 3000 (heat 2): **MISMATCH**.
- **Snow Jam with 6 human slots** (1 player, 5 HTTP-only humans on AUTO): 15.3 KB; **MATCH** (470 hashes, 6
  crossings).
- **A Windows client against the Linux race server:** the win32 client (hidden, D3D11) on Windows, the clean Linux
  race server on WSL's address, r1's descriptor (no hub): 451 hashes checked, 0 bad, both exits 0; the server's log
  (6.3 KB, 13,568 ticks) re-run offline on Linux: **MATCH** (452 hashes, the crossing).
- **The hub:** `--self-test`: every suite OK, the new `inputlog_self_test` included; the presence suite failed once
  in the full chain ("JoinB's stream closed"; "after the race: the absent rider removed, the lobby closed") and
  passed alone right after (the flakiness the brief describes; not chased). hub_vps_test.py OK with and without
  `--env` (its new check: the race server's `SSX3_NET_INPUT_LOG` and `SSX3_NET_EPOCH`).
- **The gates:** the classic race identical at -O0 and -O2 (3,000 ticks); the sync test (8 ticks, 2 wrong guesses)
  0 failures over 13,879 rollbacks on r1's descriptor, identical to the plain run but for rand.bx; net_selftest
  PASSED on Linux and win32 (its new input log test: the format round trip, a refused version, size and sum);
  elf_check: the retail checksum and the hybrid build byte-identical; fmt_check 0 SHORT; override_check 0 findings;
  trap_check 0 (-O0, -O2); odr_check 4 (-O0, the baseline's 4) and 5 (-O2, within its 9); pun_check 91 283 55 0 1;
  the win32 build links.
- **Not checked here:** `ssx3-ops inputlog-check` on the alpha VPS (no Docker on this PC; the brief keeps the box out
  of the round): its container is sandbox_check.sh's with `--network none` and the records read-only; run it once
  after the next release's deploy (OPS.md (private notes) 17).

## 13. The build: round LE (2026-12-11): every online run counts; Showoff on the Jam board, tagged "1v1"

The user's decisions: section 8 (2026-12-11). What changed:

### 13.1 Eligibility (tools/online/ssx3hub/records.py `board_of`)
- **Gone:** the Showoff exclusion and the default-rules checks (the contact rule, the AI riders' count). A race's
  board is its event's at its course whatever the lobby set: contact on or off, the AI riders on or off, any number
  of humans (a Race of 2-6 humans with the AI riders off counts now: TODO.md (private notes)'s item).
- **Still no board** (`board_why`): a test race (`--test-force-event`), a Track Packs track (until round TO: section
  14), Free Ride.
- **Still left out run by run** (`Race.add_heat_runs`, unchanged): an AI rider, a did-not-finish, AUTO at the finish
  (round VF), a value of 0 or less (a trick run of no points). Each heat is its own run; the board's row is the
  account's best single run.
- **A Showoff's runs** are read as a Jam's: one heat from the standings and the server's per-slot line ("race N
  format showoff: ...; S: score X, dnf D, auto A, ..."), its `auto` (away at the end) counting as AUTO; a match over
  heats from each "heat H of N over" line. Its board is its event's Jam board (`slopestyle-dss2`, `bigair-eba3`,
  `bcjam-abc1`, `peakjam-abc1` ...): still 26 boards, the catalogue unchanged (a board's own `format` stays `jam`).
  Its results get the badges (9.7) and the board, as a Jam's.

### 13.2 A run's format: derived, not stored
Each run's format is **derived from its race's row**: `races.format` (the race's rules' format: `""`, `jam`,
`showoff`), which the records have kept for every race since LB1 (schema 1). A run's `run_key` is its race's, and the
hub writes the race's row (`race_start`) before any of its runs. The reads that build rows (`board_rows`,
`removed_runs`, `account_bests`, `run_one`, `run_page`) add the race's format by a subquery on the races table's
primary key (`RUN_FORMAT_SQL`); `run_format` maps it to the API's value.
- **Why not a schema 3 column:** the value already exists once, in the race's row; a copy in `runs` would need a
  migration and a backfill, and a rollback to an older hub, which writes runs without it, would leave new runs
  without a format that the newer hub would then have to derive anyway. Derived, **the file stays schema 2 with L4's
  columns**: an older hub opens it, reads it (its own SQL) and shows the Showoff runs, untagged; nothing to migrate
  either way. A run whose race row is missing (none should be) reads as its board's format.

### 13.3 The API: `format` on every row
Every board row (9.3: `rows`, `around`, `viewer_row`), every best (9.4, and the internal API's account records) and
every moderation run (HUB.md 40.4's Run) carries `format`: `race`, `jam` or `showoff`. Present on every row (not only
a Showoff's), so a client needs no knowledge of the board to read it; an older hub sends none (read it as the board's
format). Example row of a Showoff's run on Style Mile's board:

```json
{"rank": 1, "run_id": 7, "name": "Zephyr", "deleted": false, "character": 4, "character_name": "Zoe", "value": 9683,
 "at": "2026-12-11T15:20:31Z", "build": "0.6.1-alpha+aaa25bd6", "build_label": "ALPHA 0.6.1 (aaa25bd6)",
 "epoch": "alpha", "run_key": "race3_37403_20261211-151812", "heat": 1, "format": "showoff", "you": false}
```

- `/i/v1` mirrors `/v1` (the same functions). web/contracts/internal-api.json lists `format` (optional, the enum race
  / jam / showoff) in RecordRow, BestRow and Run: the one web/ edit, agreed with the website session for this kind of
  land. The website's fixture (`--fixture`, HUB.md 40.7) is unchanged (no Showoff run in it: its rows carry `race`
  and `jam`, which the contract tests check); a Showoff run for WB5's pages can be added with the website's tests.
- The admin's `records board` and `--records-dump` mark a Showoff's run `1v1`.

### 13.4 The game's Records tab (pc/hub)
- `PcHubRecordRow::showoff` (hubhttp.cpp reads `format`); the view (hubrecords.cpp) draws a small "1v1" tag after a
  Showoff run's text: on a board after the rider's character name, in Your bests after the board's name. The epoch
  badge's discreet look (a translucent white badge, the ink text); the rank, rider and value columns don't move.
- The view's log line adds the top's tagged rows: `ui: records: board B: N of T rows, K around, you #R, M 1v1`, and
  `bests: N board(s), M 1v1` (hub_check's check_records_ui reads the line as before).
- `PcHubBoardIdOf` (an older hub's results with no `board`: the client's own guess) puts a Showoff on its event's Jam
  board.
- The Fake (`online_fake` records:full): every third row of a trick event's board is a Showoff's (your #9 on The
  Junction too), for the view's pictures.

### 13.5 Backfill
None needed and none built. The hub has no re-evaluation path (nothing re-reads a finished race's rows into runs).
The live box's records hold one race, with no standings; any earlier Showoff or other-rules race stays off the
boards (its race, riders and heats are kept: section 10.2, so a later tool could re-evaluate them from
`race_heats`).

### 13.6 Checks (round LE)
Scratch builds of the round's commit (Linux -O2 client and race server; the hub stub with `--state`, its internal
API on), one headless client per human (null graphics and audio, the autopilot's ride), a private lobby:
- **A 2-human Showoff** (Style Mile, the lobby's rules `format showoff`, contact 0 as the host's rules left it) to its
  results: the host wins (10,496 to 660), both medals; **both runs on `slopestyle-dss2`**, #1 and #2, each `"format":
  "showoff"` in `/v1/records/slopestyle-dss2`; `/i/v1`'s rows the same; badges "#1 NEW BEST", "#2 NEW BEST" in the
  results; 446 hashes, 0 bad, 0 desyncs.
- **A race with contact off** (Snow Jam, 2 humans, contact off, the AI riders off): both runs on `race-ara1` (3:25.88,
  3:32.50), `"format": "race"`, `/i/v1` the same; 445 hashes, 0 bad.
- **An older hub on the new file:** the pre-LE hub (fork c39d3cb9) `--records-dump` reads the Showoff's file
  (schema 2): both rows, untagged; this hub's dump marks them `1v1`.
- **The hub:** `--self-test` 10 runs of 10, every suite OK; the records suite's cases: Showoff (one heat on Much-2-Much
  and two heats on The Junction, each heat its own run, the board the best heat), contact off, two humans with the AI
  off and three with empty slots counted; a DNF, AUTO (also a third human's in that race), Free Ride, a test race and
  0 points left out; `format` in /v1's boards and bests and the admin's rows and runs; the file still schema 2 with
  L4's columns and L4's own reads on it; a run with no race row. hub_vps_test.py OK with and without `--env`.
  `web/build.sh contract`: 10 of 10 (the fixture's rows carry `format` race / jam, checked by the strict validator).
- **Windows** (`hub_check.sh --profile pc --lobby --rules loc=6/format=showoff --after ...`: the stub, a 2-human
  Showoff on Style Mile, the win32 client at 2560 x 1369): **PASS**. The Last match card shows "New best" and "#1" /
  "#2" on the Showoff's rows; the lobby's board sheet and the hub's Records tab show `slopestyle-dss2` with both
  rows tagged "1v1"; Your bests shows the tag after the board's name; check_records and check_records_ui agree with
  the API (2 rows, you #2, 2 1v1). Pictures: ~/ssx/review/le/ (01 the board, 02 your bests, 03 the tags close up,
  04 the Last match card).
- **The fit** (the Fake's records:full, the win32 client hidden at 1280 x 720 and 1920 x 1080, one canvas 1080 units
  high): the tags sit after the character's name on rows 3, 6 and 9 of R&B's board and after "The Junction - Super
  Pipe" in Your bests; the rank, rider and score columns as before; readable at both sizes (smallest at 720, still
  clear). Pictures: ~/ssx/review/le/ 05-07 (1080), 09-10 (720), 08 the lobby's board sheet on Windows.
- **The gates:** classic -O2 and -O0 identical (3,000 race ticks); net_selftest Linux and win32 PASSED (win32 first
  failed: STATUS_HEAP_CORRUPTION in the input log test, a test bug since round NL that the round fixed in its own
  commit: the test's decode buffer one frame short); elf_check: checksum OK and the hybrid byte-identical; fmt 0
  short, override 0, trap 0 (-O0, win32), ODR 4 (-O0, the baseline's 4) and 5 (win32, within 9), pun_check 91 283
  55 0 1; the win32 exe links.

## 14. The build: round TO (2026-12-12): Track Packs' boards (alpha A7)

Every online run on a Track Packs course counts as an SSX 3 course's does (section 13.1: Free Ride, a test race, a
DNF, AUTO and a 0-point run stay out), on boards of its own, one per event and conversion.

### 14.1 The boards
- **Id:** `<event>-<game>-<the content hash's first 12 hex>`: `race-tricky-4d4d0dcf6222`, `slopestyle-ssx-043ea2075163`
  (the website's `^[a-z0-9-]{1,40}$`; at most 30 characters). The event is `race` or `slopestyle` (Jam and Showoff
  share it, a Showoff's rows tagged as in 13.3); Free Ride none. The hash is the track's content hash (TN's: its
  world files), so a new conversion that changes the track is a new board, and an unchanged track keeps its board
  across converter versions.
- **Fields:** `game` (`ssx` or `tricky`), `pack` (0 or 1, the client's PcPack), `location` 22, `code` "", `type` ""
  (no SSX 3 track type), `peak` null, `title` the course's Track Packs title (stable and unique within its game),
  `name` "Garibaldi (SSX Tricky) - Race" / "Snow Dream (SSX (2000)) - Slopestyle", `event_name` Race / Slopestyle.
  Every board (SSX 3's too) gains `engine` (the course's engine name, "" for SSX 3), `hash` (the 12 hex, "" for SSX
  3) and `current`: false for a board of a conversion the hub no longer offers (kept readable, its runs kept).
- **Order:** SSX 3's boards first (section 9.6), then the current pack boards in the Track Packs menu's order (SSX
  (2000), then SSX Tricky; each pack's `order`; race before slopestyle), then the old ones.
- **Where they come from:** the hub's catalogue (HUB.md 47.3) at its start and at `packs reload`; the boards table
  keeps every pack board it has seen (`json` holds the new fields), so an old board survives a restart on a new
  conversion.

### 14.2 The API (additive)
- `/v1/records` and `/i/v1/records`: the boards above; a board's own page as any other. A recorded race's `track`
  and a live race's gain `game` and `engine`; best rows (`/v1/me/records`, `/i/v1/accounts/{id}/records`) and the
  moderation's runs (`/i/v1/runs`) gain `game`. `GET /i/v1/races?board=<id>`: the races with a run on that board
  (404 `not_found` for no such board).
- web/contracts/internal-api.json: Track and LiveTrack `game` (enum ssx3, tricky, ssx, custom) and `engine`; Board
  `engine`, `hash`, `current`; BestRow and Run `game`; the races' `board` parameter. None required: a client reads a
  missing `game` as "ssx3", a missing `current` as true. The website session got these notes with the diff.

### 14.3 The game's Records tab
Past Peak 3 the peak picker goes on to "SSX (2000)" and "SSX Tricky" (`kPcHubRecordsPackPeak` + the pack; skipped
when that game has no board); the track list is its boards' courses (by engine), the event label the board's event
name. Boards with `current` false are not listed in the game.

### 14.4 Checks (round TO)
- The hub's packs self-test (HUB.md 47.7): two Race runs and two Jam runs on their pack boards, Free Ride none; the
  board ids, names, `engine` / `hash` / `current` and the order; `board=`; a second conversion's boards (`current`
  false, after the current ones) and an old board's runs kept.
- `--fixture DIR --fixture-packs` and a hub on it with `--packs`: /i/v1/records lists 33 boards (SSX 3's 26, then
  Snow Dream (SSX (2000)) Race and Slopestyle, Garibaldi (SSX Tricky) Race and Slopestyle, Snowdream (SSX Tricky)
  Race, then Garibaldi's first conversion's two, `current` false); `races?board=race-tricky-...` one race whose
  track is {pack 1, game tricky, engine TRK_GARI, location 22, code "", type "", peak null}; `board=nope` 404; the
  Slopestyle board's rows a Showoff (`format` showoff) and two Jam runs.
- `web/build.sh contract` 10 of 10 (the new contract's optional fields, the strict validator).
- Windows hub_check: the Garibaldi and Snow Dream races' runs read back through the API v1 on race-tricky-
  4d4d0dcf6222 and race-ssx-043ea2075163 (#1, new best).

### 14.5 A conversion that keeps its boards (round AK, 2026-12-17)
- **Why:** a converter change that alters only what a course draws (round AK: Tricky's start gates, TRICKY.md 49)
  changes its content hash, so 14.1 would open new, empty boards and move the records to boards with `current`
  false. The user: such a fix keeps the records.
- **How:** tools/tracks/convert_pack.py `BOARDS_KEPT` lists, per pack and course, {a conversion's content hash: the
  content hash whose boards it keeps}; the manifest's track entry carries it as `board` (64 hex; none when the
  boards are its own; check_pack refuses one the converter does not list). The hub reads it (packs_load), and
  `pack_board_id` and the board's `hash` use it: the boards keep their id, name and runs, stay `current`, and no
  second board appears. Only that exact conversion matches: a later change to the course's files has boards of its
  own unless its round adds a line, after checking the races are unchanged (compare_runs; TRICKY.md 49.5) or on
  the user's word (round AK2 below).
- **What stays on the content hash:** the descriptor's track line, a member's "needs an update" and the lobby's
  same-conversion rule: two conversions never race together (their worlds' bytes differ; snapshots and desync
  recovery assume one world).
- **Round AK's lines:** the 7 Tricky courses of importer 49 (Alaska, Aloha, Elysium, Garibaldi, Merqury, Mesa,
  Snowdream) keep the 0.9.1 conversions' boards (converter 5852dbb1). If the box's 0.9.1 hashes were not these
  (another disc image), no line matches and the courses get new boards as before (the old ones `current` false):
  the admin's `packs` shows "(boards of ...)" for each course that keeps its boards, and the converter's log says
  "keeps the online boards of".
- **Round AK2's lines** (importer 50, TRICKY.md 50): the same 7 courses' new conversions keep the same 0.9.1 boards
  ("the user, 2026-12-17: kept though the ride changes": the held solid objects are shown and the rails take
  Tricky's modes, so these races differ; the records are casual). AK's lines stay (a box still on 0.9.2's packs
  keeps the boards too). The hub on the real manifests (0.9.2's packs and AK2's): the same 29 pack board ids, all
  `current`, no second board.
- **Round PF1's lines** (importer 51, TRICKY.md 51): the fans' particles and ambient sounds on Alaska, Megaplex,
  Mesa and Untracked; the races are unchanged (compare_runs identical, TRICKY.md 51.4). Each new conversion keeps
  the board its 0.9.9 conversion keeps: Alaska's and Mesa's 0.9.1 boards (their AK / AK2 lines stay), Megaplex's and
  Untracked's 0.9.9 hashes (their first lines). The hub on the real manifests (0.9.9's packs and PF1's): the same
  29 pack board ids, all `current`. Saved replays: TRICKY.md 51.5.
- **Replays across a conversion (round RH1, REPLAYS.md 18):** a kept board is no proof that the race is the same
  (AK2's are kept though the ride changed), so it opens no replay. Beside BOARDS_KEPT, convert_pack.py's
  `REPLAYS_KEPT` lists, per pack and course, {a conversion's content hash: [the hashes whose races it re-runs
  identically]}, the manifest's `replays`; a line only with the proof (compare_runs identical on the course, and a
  saved log of the old conversion MATCH on the new one). The game's viewer, its Replays tab and the race server's
  re-run (inputlog_check, the replays' check) take a log of a listed hash on that conversion; any other hash of the
  course needs its own conversion. PF1's lines (its re-run the proof, TRICKY.md 51.4): Alaska and Mesa 0.9.9's
  conversions (importer 50, 0.9.3 on), Megaplex and Untracked their 0.9.9 hashes. A converter change to a listed
  course states its own list after its own check (the earlier line's hashes too when the race is the same).
- **Checks:** the converter selftest 9 / 9b; the hub's packs self-test `keep:` (a third conversion keeps the
  second's boards; no board of its own; a new race on the kept board; the member still needs the conversion).

## 15. The build: round R1 (2026-12-16): results.db schema 3 (RANKED.md 7.1, as built in its section 12)

### 15.1 The migration
`Records` opens any schema (1, 2 or 3) and brings it to 3 in place: L4's column if missing, then the ALTERs (races:
`ranked`, `season`, `rated`; race_riders: `ride_ms`, `bot_ms`, `idle_ms`, `left_match`, `no_show`; race_heats:
`ride_ms`, `bot_ms`, `idle_ms` (an addition to 7.1: the riding line is per heat); epochs: `season`), then the new
tables (`seasons`, `ratings`, `rating_events`, `voids`, `xp_events`, `levels`, `penalties`, `unlocks`), the index
`race_riders_account` and the view `course_stats` (7.1's one definition of minutes). meta: `schema_version` 3,
`schema3_at` (when the file became schema 3), `xp_backfill` (the backfill done: its time and counts). Inserts into
race_riders and race_heats name their columns now.

### 15.2 What the board code reads
Nothing in the boards, bests, ranks or the API v1's records replies changed: runs keep L4's columns, and race_json /
the export list their fields. An 0.8.x hub can't record races on a schema-3 file (positional inserts; logged): a
rollback restores the pre-0.9.0 copy.

### 15.3 Checks
The records and input-log self-tests now expect schema 3 (an old file migrates; its runs kept); RANKED.md 12.5.

## 16. The build: round R2 (2026-12-16): ranked's writes (RANKED.md 7.1, as built in its section 13)
No schema change (schema 3 has R2's tables since R1). A ranked match writes `races.ranked` / `season` at its start
and `rated` (ok, failed) at its end, `race_riders.no_show` from the server's no-show lines and `left_match` widened
by the bot's share (over 30 s or 15 % of the rider's race); then, in one transaction after the race's rows and XP,
`ratings` and `rating_events` (each rated rider's numbers before and after, the place and catch-up), `penalties`
(cooldowns, a placed no-show's -20 RP). `voids` hold voids and their undo; a replay rewrites only the ratings and the
rating events' numbers (a voided match's numbers NULL) and never writes a deleted account. `seasons.params` gained
R2's keys (the clamps, placement after a reset, the soft reset's re-centred mapping `mu_at_0_ladder`); a season
stored by R1 reads them from the defaults. A ranked match's runs count on the boards and its XP as any race's (XP
x1.25). Checks: RANKED.md 13.3.
