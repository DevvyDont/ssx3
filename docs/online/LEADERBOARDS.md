<!-- Published copy of the working note online/LEADERBOARDS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Global leaderboards: design v1 (fork issue #20; 2026-12-08)

Status (2026-12-11, round L4): the user's decisions are in (section 8). **L1 (the records) and L2 (the results'
badges) are built**, with the read API v1 a website builds against (section 9; the build and its checks: section
10). **L3, the hub's Records tab, is built** (round LB3: section 11; HUB.md section 41). The website's internal API
is built too (round LB2: section 9.8; HUB.md section 40). **L4, the kept input logs of top-10 runs and their
re-simulation check, is built** (round L4: section 12; HUB.md section 42; OPS.md (private notes) section 17). Next: L5.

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
| Slopestyle, Big Air, Super Pipe | the event's score | higher | Jam (and a solo run, which is a Jam of one: a private lobby starts one since round SJ) |
| Free Ride | none | | no board (no objective) |

- **Each account's best run** is its row. The board shows the top N, plus the rows around the viewer's own.
- **The rider character is shown on the row** (a column), not split into separate boards. A per-character filter can
  come later without new data.
- **Showoff is left out of the score boards.** Showoff shares the pickups between its two riders (a rival can take
  your multiplier), so its scores aren't comparable with Jam's (per-rider pickups since round JP). Showoff wins feed
  ranked later (DESIGN.md 7.1, N5).
- **Heats:** each finished heat is a run of its own, so a 3-heat Jam can put three entries in. Only the best counts on
  the board.
- **Imported tracks (Track Packs):** keyed by the track's content hash, when Track Packs go online (alpha A7). A
  changed track is a new board.
- **Board ids (round LB1):** `<event>-<location code>`, lower case: `race-ara1` (Snow Jam's race), `bigair-cba2`,
  `bcjam-abc1` (Happiness's Backcountry Jam), `peakrace-ebc3` (the All Peak Race). The event is the hub's key
  (race, slopestyle, bigair, superpipe, bcjam, peakrace, peakjam), the code SSX 3's eBELocationID name (ARA1 .. EBC3).
  Stable, URL-safe. Track Packs (A7) will add ids of their own form (`<event>-pack-<content hash>`), with `game` and
  `pack` set. The full list: section 9.6.

## 2. Which runs count

A run is recorded when all of these hold:
1. It's the race server's own result (section 3). The client never reports a time or a score.
2. The rider finished, and was present at the finish. Not DNF, not AUTO (round VF's rule: the bot at the finish).
3. A human rode it. AI riders never enter a board.
4. The race used the event's **default rules** (Q-LB1 below): the contact setting, no house rules. Runs under other
   rules are kept in the run log but shown on no board.
5. The build is a live alpha build (the hub already refuses others at sign-in).

**As built (round LB1):**
- *Default rules:* the rules a run feels are the event's defaults: the contact rule (a race's: on; a Jam's riders
  are always ghosts) and, in a race, the open slots filled with AI riders (Quick Match's way; a lobby with the AI
  riders off is a different race). The heats and the match's scoring (points / time, best / total) change no run: each
  heat is a run of its own.
- *Solo runs (the user's decision, 2026-12-11, round SJ; paraphrased):* a private lobby's solo Jam and solo Race both
  count, the Race with the AI riders on or off: a Jam's riders are ghosts, so a Jam is a solo run anyway, and race
  records usually come from one human against five AI. So one human with no AI riders is the default rules' equal
  (hub_stub.py `board_of`); a Race of 2-6 humans with the AI riders off still counts on no board (not part of the
  decision). Free Ride alone has no board, as Free Ride never has. HUB.md 43.5; MODES_ONLINE.md 21.
- *AUTO:* the bot drove the rider's finish crossing (round VF's rule: the server's "slot S crossed the finish line at
  race tick T (the bot driving | the player driving ...)" line, in that heat's ticks). A finish with no crossing seen
  counts as AUTO.
- *A trick run of 0 points* enters no board.
- *Not on a board* (their races and riders are still kept, section 10.2): Showoff, Free Ride, Track Packs tracks (A7),
  the test races (`--test-force-event`).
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
| Q-LB1 | Which rules count? Only the default rules, or a board per rule set (contact on / off)? | **Default rules only** (2026-12-10, the suggested answer; as built: section 2) |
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
Query: `epoch` (optional). Every board of the catalogue, with or without entries, in the hub's track order.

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
| `game`, `pack` | `"ssx3"` and -1 today; Track Packs (A7) will add `"ssx"` (SSX (2000)), `"tricky"`, `"custom"` with the pack |
| `location`, `code`, `type`, `peak` | the track: SSX 3's location (0-16) and its code, the hub's track type (race, slopestyle, bigair, superpipe, backcountry, marathon: with `location`, the key of the hub's track table, HUB.md section 37), its peak (1-3) |
| `event`, `event_name`, `format` | the event (race, slopestyle, bigair, superpipe, bcjam, peakrace, peakjam), its name, and `"jam"` for a trick event's board (`""` for a race) |
| `title`, `name` | the track's name ("Snow Jam", "Peak 2"), and the board's ("Snow Jam - Race", "Peak 2 Race") |
| `kind`, `better` | `time_ms` / `lower`, or `score` / `higher` |
| `entries` | the rows on it in that epoch (accounts with a best) |
| `updated_at` | its last change (a run in, or moderation), or null |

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
     "epoch": "alpha", "run_key": "race7_37401_20261210-151812", "heat": 1, "you": false},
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
riders with no run on the board (AI, DNF, AUTO, not the default rules) have none of the three.

### 9.8 The internal API's records calls (round LB2; HUB.md section 40)
The website's server reads and moderates the records through the hub's internal API (a Unix socket and a bearer
secret; never public). Its records calls:
- `GET /i/v1/records`, `/i/v1/records/{board}`, `/i/v1/accounts/{id}/records`: 9.2-9.4's replies from the same
  functions and checks, with an ETag (`Cache-Control: no-cache`; 304). Instead of `around=me` and the access token:
  `around={account id}` (the rows around that account's) and `viewer={account id}` (its rows `you`, `viewer_row`);
  the account's bests take the account id in the path.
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
