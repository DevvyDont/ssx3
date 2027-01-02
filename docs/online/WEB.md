<!-- Published copy of the working note online/WEB.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The website: design v1 (WEB.md)

*Status: design v1; round WB0 done (2026-12-10, fork ce3eef2d): the toolchain, the solution skeleton, CI, the
tokens, the fonts and the component gallery are in the fork's `web/` (section 10). The look: direction A, Hub
(Q-WEB13, section 6.0); the user approved the gallery (2026-12-10). Answered: every Q-WEB (section 12; Q-WEB3, 6,
7, 9, 10, 11 on 2026-12-11); Q-WEB8's deletion mode as suggested (admin-executed during the alpha; WB7a). The internal API's writes: yes (the user, 2026-12-11),
on with WB2. The hub's internal API (H2) is built: the game session's round LB2, HUB.md
section 40 (section 3.5). Round WB1 done (2026-12-11, fork b1d92ac0, 91053257, b4d46e2a; deploy fixes e913792a,
3a4e5a58): the contract and its tests, the client, the shell, `/`, `/status`, the legal pages, the deploy files
(section 10); live on the alpha VPS with 0.6.0 since 2026-12-11 (OPS.md (private notes) 16). Round WB2 built (2026-12-11, fork
ce3201b4): web sign-in, the session, `/account` (section 10); live on the box since 2026-12-11 with the hub's
writes on (OPS.md (private notes) 16); the user signed in (a hub fix for pre-LB2 devices first: fork 0c3b7c27). Round WB3a built
(2026-12-11, fork 1848c6a5): web.db, staff and permissions, the audit log, step-up, the circuits' guard, `/admin`,
`/admin/staff`, `/admin/audit` (section 3.7, 10); live on the box since 2026-12-11 18:32 UTC (release
web-20261211-1848c6a5; `ssx3-ops web backup` fixed at the deploy: fork b02df822; OPS.md (private notes) 16). Round WB3b built
(2026-12-11, fork 02ded625, race251): `/admin/accounts`, `/admin/accounts/{id}`, `/admin/invites`, the staff guard
(section 3.7, 5); live since 19:47 UTC (release web-20261211-02ded625; OPS.md (private notes) 16). Round WB3c built (2026-12-11,
race252): "End" on live races (one, or all), `/admin/races`, `/admin/races/{run_key}`, `/admin/crashes`,
`/admin/crashes/{id}` (section 5); live since 20:05 UTC (release web-20261211-11a97927, fork 11a97927). Rounds WB4,
WB5a and WB5c built (2026-12-11, fork 20bc05b6, 30ce8388, 5d8853f4, race254): `/races/{run_key}`, `/riders/{name}`,
the profile setting in `/account`, home's "Your last race"; `/leaderboards`, `/leaderboards/{board}`, the profile's
bests, home's board highlights; `/admin/boards` (section 5); live since 20:51 UTC (release web-20261211-5d8853f4).
Round WB5b built (2026-12-11, fork e9572347, race256): `/tracks`, `/tracks/{track}` (removed in WT, 6.18) and their
20 original illustrations; the profile's Riders list (the game session's round RD); live since 21:14 UTC (release
web-20261211-e9572347). WB5 is complete. Round WB6a built (2026-12-11, fork 1e0b6e9c, race257): news and patch notes
(web.db `news_posts`, migration 0003; `/admin/news`, `/news`, `/news/{slug}`, home's latest posts); live since 21:29
UTC (release web-20261211-1e0b6e9c). Round WB6b built (2026-12-11, fork 86516186, race258): `/get` and its download
for signed-in riders, the box's `ssx3-ops web downloads-add` (which the game session's release flow calls); live since
21:42 UTC (release web-20261211-86516186); the game session added 0.6.2 at 21:43. WB6 is complete. Round WB7a built
(2026-12-11, fork 3605215a, race260): account deletion requests (`/account`, `/admin/deletions`, web.db migration
0005; Q-WEB8's open half: admin-executed during the alpha), the export's website part, the privacy page brought up to
date; live since 22:09 UTC (release web-20261211-3605215a). Round WB7b built (fork a1ab0276, race261): the public site's
switches (`WEB_PUBLIC`, `WEB_INDEXING` in web.env, both false) and the output cache for strangers; live since 22:18 UTC
(release web-20261211-a1ab0276), the switches off. Round WB7c built (fork 83a759de, race262): sign-out ends the
session on the server (web.db migration 0006), a per-caller page limit (an IPv6 caller by its /64), HSTS with
subdomains, the ASVS level 1 walk-through (`web/ASVS.md`), the security review's fixes, a load test; live since 22:49
UTC (release web-20261211-83a759de). Round WB8 (fork 265d69c4, race269): Track Packs on the site with the hub's
0.7.0; live since 2026-12-12 16:50 UTC. Round WB9 (fork a2cdf7e3, race274): the legal pages name the operator and a
contact (Q-WEB14, from web.env), staff need Discord two-factor (Q-WEB15), and **the site is public** (`WEB_PUBLIC=true`,
the user, 2026-12-12); live since 21:10 UTC (release web-20261212-a2cdf7e3). Search indexing stays off until the user
says (`WEB_INDEXING`, after the game session's RH2). Round R4 (with S4) built (2026-12-16, not deployed: with
0.9.0): rider profiles with levels, titles, ranks, stats, records and courses; `/ranked` and `/ranked/showoff`; Hide
my stats through the hub; the privacy page's levels, ranks, stats and friends; the contract's `social` (section
6.12). Round URW built (2026-12-16, not deployed: with 0.9.0): RANKED.md 19's ladders, Race and Trick (`/ranked/trick`;
`/ranked/showoff` a 301 to it), every rated match's points on the profile, no level gate (section 6.13). Round WR
built (2026-12-17, not deployed: it needs the hub release with the redeem call): accounts and invites on the website,
`/redeem` and an invite link, `/get` public with its download still signed in (section 6.14). Round LM
built (2026-12-17, not deployed): the second ladder is Freestyle (`/ranked/freestyle`; `/ranked/trick` and
`/ranked/showoff` 301s to it), the divisions count upward (section 6.15). Round RP4 built (2026-12-17, not deployed:
with or after RP2's hub): replay codes with Copy on board rows, race pages and profiles' recent races, the
moderator's Remove / Restore replay on a race's admin page (section 6.16).*

The site has three parts, all built on the online services that already exist:
- a public site: status, news, leaderboards, track pages, rider profiles, race results;
- a signed-in area for players;
- an admin panel.

It should look like the online hub (UX1.md). It runs on ASP.NET Core + Blazor (.NET 11) next to the hub on the alpha VPS. The
markers below follow the notes' convention: [R] was read in code or notes, [I] is inferred, D-WEBn is a decision
this doc makes, and Q-WEBn is a question for the user.

---

## 0. For the agent picking this up

**Read first:**
- CLAUDE.md (private notes): hard rules 1-3, and the privacy rule for git and notes.
- notes/online/ALPHA.md (private notes): the alpha's constraints, D1-D11, and P12.
- OPS.md (private notes): the VPS, Caddy, ssx3-ops and the kill switch.
- HUB.md section 5 (the API) and section 34 (the alpha hub).
- LEADERBOARDS.md: Q-LB1..6 are still open.
- UX1.md: the hub's look.
- This doc, sections 2-3, before writing code.

**Rules that apply here:**
1. **No game data on the site, ever** (hard rule 1).
   - That includes:
     - the game font (FEFONT.SFN);
     - the button glyphs;
     - rider portraits (CHARPIC) and course pictures (COURSPIC);
     - the front-end backdrop, the logos, sounds and models;
     - any screenshot from review/: every in-game frame there contains disc data.
   - The site uses its own fonts (OFL) and its own SVG art (section 6.2).
2. **The fork is public.** Code under `ssx3/web/` is public. Never commit:
   - the VPS hostname or IP, or the domain;
   - Discord ids, the user's name or email;
   - secrets or invite codes.
   
   Configuration comes from `/etc/ssx3/web.env` and, for secrets, the site's standard input on the box (section 3.8).
3. **Don't invent APIs** (hard rule 5). The .NET 11 features named in section 3.4 come from the .NET Conf 2026
   ASP.NET Core / Blazor sessions. Check every type, attribute and package name against the .NET 11 docs or the
   templates before using it, and record what you verified in PROGRESS.md (private notes).
4. **The hub is the only authority** for accounts, bans, sessions, invites, lobbies, races and results. The
   website **never** reads or writes the hub's files. It goes through the hub's internal API (section 3.5).
5. **Work in rounds, like the rest of the project** (RUNBOOK.md (private notes)):
   - Name the rounds WB0, WB1, ...
   - Each fork change follows RUNBOOK section 2.
   - Commit messages are prefixed `web WBn: ...` in the fork, and `web WBn notes: ... (fork <sha>)` in the workspace.
   - Keep this doc, notes/README.md's index, PROGRESS.md (private notes)'s Now block and OPS.md (private notes) up to date.

---

## 1. Goal and scope

**Goal:** a site the testers, and later the public, use around the game:
- Is it up? What's new?
- Who holds the record on Snow Jam? What did I ride last night?
- Account settings.

The admins also get a panel, so that daily moderation doesn't need SSH and `sudo ssx3-ops admin`.

**In scope (v1, milestones WB0-WB7):**
- Public:
  - home: status and news;
  - server status;
  - leaderboards (index, board, track pages);
  - rider profiles;
  - race results;
  - patch notes;
  - legal pages.
- Signed in (Discord):
  - my account: rider name, sign-ins and devices, data export, deletion request;
  - my records and races.
- Admin (by role):
  - dashboard;
  - accounts: view, kick, ban and unban, revoke sign-ins, delete;
  - invites;
  - maintenance (kill switch level 1);
  - live races (end a race);
  - race history;
  - leaderboard moderation;
  - crash reports;
  - news;
  - roles;
  - the audit log.

**Not in v1 (later rows in section 10):**
- creating accounts on the web: invites are still redeemed in the game's sign-in, ALPHA.md (private notes) D1 *(built in round WR,
  2026-12-17: on the website too, section 6.14)*;
- email sign-in;
- ranked, friends and parties;
- replays: they need LEADERBOARDS L4's kept input logs;
- the wiki and the mod registry (roadmap step 11);
- the launcher's update API (TODO.md (private notes), parked);
- an agent-driven admin assistant (section 10, "later").

---

## 2. What exists today (the facts the design rests on)

Research on 2026-12-10, against fork HEAD. 0.4.1-alpha is live (OPS.md (private notes) 12).

| Area | Today | Consequence for the site |
|---|---|---|
| Hub | `ssx3/tools/online/hub_stub.py --alpha`: one Python 3 standard-library process. `ThreadingHTTPServer`, one global `LOCK`, SSE on `/v1/events`. It runs in the `ssx3-hub` Docker container (host network, read-only, `--user ssx3`), listening on 127.0.0.1:47800 [R] | The site is a separate process. Web code must not go into hub_stub.py: one lock, a 2.5 GB container cap, and P12 |
| Edge | Caddy 2.6 with automatic HTTPS on the box's existing domain (D10). `hub.caddy` proxies `/v1/* /device* /auth/*` to the hub, `/alpha/*` goes to `alpha.caddy`, and **everything else is 404**. The header `X-Robots-Tag: noindex` is set site-wide; there is no access log [R] | A new site mode routes everything else to the web app (section 3.9) |
| Store | One JSON file, `state/hub_state.json` (version 2). It holds accounts, identities (`sha256("discord:"+id)`), refresh families, invites (hashed), bans and maintenance. Lobbies, races, results and access tokens are **in memory only**, so a hub restart loses them; race ids restart at 1 [R] | Profiles, history and leaderboards need a persistent results store first (H1 = LEADERBOARDS L1) |
| Results | The hub regex-parses each race server's `server.log` into `race.results`: track, mode, format, rules, and per-rider place, account id, name, character, `time_ms`, score, dnf, auto, heats. The stable key is the run folder `race{N}_{port}_{YYYYmmdd-HHMMSS}`. Runs are deleted after 14 days. No ghosts or replays are kept [R] | H1 writes each finished race into SQLite as it ends |
| Auth | Discord OAuth2 runs as a device flow for the game (`/device`, `/auth/discord/callback`, scope `identify`, no PKCE). The Discord token is used once and never stored. Game sessions use opaque access tokens (900 s, memory only) and rotating refresh families (30 days). There are no cookies, no web sessions and no JWT. `alpha_config` accepts only the redirect path `/auth/discord/callback` [R] | The site runs its own Discord sign-in on its own callback path (a second redirect URI in the same Discord app) and its own cookie session (section 3.6) |
| API gate | Every `/v1` call, `/v1/status` included, must carry the current `X-SSX3-Build`, or it gets 426 in alpha mode. Rate limits are 10/s, burst 20, per address and per account; the address comes from the last X-Forwarded-For entry when the peer is loopback [R] | The browser never calls the hub. The web server calls the internal API, which has its own gate and limits |
| Admin | A Unix socket `state/admin.sock` (0600) with text commands: status, invite, invites, uninvite, accounts, kick, ban, unban, delete, revoke, expire, maintenance, max-races, races, end. Run as `sudo ssx3-ops admin ...`. "Admin" means root on the box [R] | H2 adds a structured JSON twin of these commands with an `actor` and a `reason` |
| Ops | `ssx3-ops`: start, stop, restart, cut, uncut, site MODE, backup, restore, release-add, release-use, image, pauses. The kill switch: 1 maintenance, 2 stop, 3 cut. Daily backup of state/ at 09:30 UTC, 14 kept [R] | The web gets level 1 only. Levels 2-3 and releases stay with root over SSH (D-WEB7) |
| Web precedent | hub_stub.py serves 3 inline pages (`ALPHA_PAGE`, `DEVICE_FORM`, `INVITE_FORM`): no script, a strict CSP, the hub's colours (`#0d2a3a` / `#eaf7ff` / `#a9d6ea` / `#ffc23d`) [R] | Keep those pages in the hub. The site links to them and matches their look |
| Leaderboards | LEADERBOARDS.md v1 is a draft: one board per track × event × kind, a best run per account, SQLite, epochs. Section L5 says: "the website's read-only pages … rider names only, never Discord ids". **Q-LB1..6 are unanswered**; Q-LB6 asks whether a public website may show rider names [R] | WB5 waits on Q-LB1..6. Public pages wait on Q-LB6 |
| Privacy | Stored: Discord id and username, rider name, riders and looks, token hashes, invites; IPs in logs for 14 days; crash texts for 30 days. Never stored: email, real names, passwords, payment. Deletion on request. DESIGN.md 8: a 13+ age gate in the terms, GDPR-style export and delete, a privacy policy before public sign-up [R] | The site adds export and deletion, and the legal pages, before going public |
| Known holes | **P12**: race servers run as the hub's uid and can read state/ (ALPHA.md (private notes)). TODO.md (private notes): the Discord secret is visible in the hub container's `/proc/1/environ` [R] | The admin write API must not be reachable from race servers. *2026-12-10: P12 built (round P12, fork cabc3934..dace4496: a Landlock sandbox per race server; section 7's threat notes)* |

---

## 3. Architecture

### 3.1 The picture

```
 Browser ──HTTPS──> Caddy (existing domain, D10)
                      ├── /v1/*  /device*  /auth/*   ──> hub_stub.py      127.0.0.1:47800   (unchanged)
                      ├── /alpha/*                   ──> alpha.caddy (unchanged)
                      └── everything else            ──> ssx3-web (ASP.NET Core)  127.0.0.1:47810

 ssx3-web ──HTTP over a Unix socket──> hub internal API  /srv/ssx3/web/sock/internal.sock  (new, H2)
     │                                     └── hub: hub_state.json, results.db (new, H1), runs/, crash/
     └── web.db (SQLite, its own: roles, audit, news, deletion requests)  /srv/ssx3/web/data/
```

### 3.2 One writer per piece of data (D-WEB1)

| Data | Writer | The web's access |
|---|---|---|
| Accounts, identities, bans, invites, refresh families, maintenance | hub (hub_state.json) | through internal API calls only |
| Lobbies, live races, the queue | hub (memory) | read through internal API calls |
| Race results, runs, boards | hub (results.db, H1) | read through internal API calls |
| Crash texts | hub (crash/) | read through internal API calls (admin) |
| Web roles, audit log, news posts, deletion requests | web (web.db) | direct (Microsoft.Data.Sqlite; 3.7) |
| ASP.NET Data Protection keys | web | a directory, 0700 |

**Why the API and not the hub's files:**
- It keeps the Python and C# sides from depending on each other's schemas.
- It avoids two processes sharing SQLite files across containers: a WAL database on a read-only mount needs care.
- It means the web never sees token hashes.
- If the "real backend" (ALPHA.md (private notes) 9.2) replaces hub_stub.py, only the internal API's contract has to survive.

The web caches what it reads (section 3.4), so the hub's load stays tiny.

### 3.3 Why a separate process (D-WEB2)

- **The hub is one process with one global lock and a 2.5 GB cap.** Page rendering, Discord round-trips for web sign-in and
  admin grids don't belong under that lock.
- **The web can be released, restarted and rolled back without touching live races.**
- **The web runs as its own uid in its own container.** Race servers (P12) and the hub can't read the web's
  secrets, cookies' keys or web.db, and the web can't read the hub's.

### 3.4 Stack (D-WEB3): ASP.NET Core + Blazor on .NET 11

**The stack:**
- **.NET 11** [R, verified 2026-12-10 against Microsoft's release metadata]: GA; 11.0.1 / SDK 11.0.101 (2026-12-08,
  a security release) is the pin. STS, end of support 2028-11-14, the same day as .NET 10 LTS. Plan the move to
  .NET 12 (LTS) when it ships.
- ASP.NET Core, Blazor Web App, C#.
- SQLite for web.db (WB3: Microsoft.Data.Sqlite and SQL migrations, not EF Core: 3.7).
- No Blazor WebAssembly in v1: nothing on the site needs offline use or client-side computation.

**Render mode by area (D-WEB4):**

| Area | Render mode | Why |
|---|---|---|
| Public pages (home, status, boards, tracks, profiles, results, news, legal) | **Static server-side rendering** + enhanced navigation, no circuit | Fast first paint, cacheable, indexable later, almost no JavaScript, no per-visitor server state |
| Signed-in account pages | Static SSR with enhanced forms | Forms post normally; no circuit needed |
| Admin panel | **Interactive Server** | Live dashboard, grids, dialogs; its users are few, so the circuits' cost doesn't matter |

**.NET 11 features this design relies on.** Verify each name against the docs before use (section 0, rule 3).

| Feature (as presented at .NET Conf 2026) | Where it's used |
|---|---|
| Automatic CSRF protection from the browser's fetch-metadata headers, on by default | Every form and admin action. Don't hand-roll anti-forgery tokens; keep Blazor's form antiforgery as it ships |
| QuickGrid in static SSR (sorting and paging through URL query strings) | Leaderboard boards, race history, public lists |
| The new `CacheView` component (vary by query values, expiry, HybridCache) and `[OutputCache]` | A board's rows (vary by board, page, sort), track pages, the status block (short expiry) |
| Client-side validation in static SSR; TempData and session values as component parameters | Account forms (rider name). Post-redirect-get confirmations ("Name changed") |
| Async validation (`AsyncValidationAttribute`, `IAsyncValidatableObject`) with a pending state in `EditForm` | The rider-name check: it asks the hub whether the name is free, taken, reserved or on cooldown, and the field shows a spinner (the hub's own rules: 3-12 characters, `[A-Za-z0-9_-]`, 30-day cooldown) |
| Label and DisplayName components | Every form label, read from the model's `[Display]` |
| Persistent component state (`[PersistentState]`, .NET 10) | Admin pages load once while prerendering, not twice |
| Circuit persistence on disconnect, `RequestCircuitPauseAsync` on graceful shutdown, and the auto-pause package | Admin sessions survive a web release (ssx3-ops web restart pauses circuits first) and idle tabs free memory |
| SignalR / Blazor Server authentication refresh on the open connection | A revoked admin role or a ban takes effect in an open admin panel without a reload (it refreshes on the auth refresh interval) |
| C# unions, serialized by System.Text.Json and described in OpenAPI 3.2 | Internal API result types (e.g. a race result that is either a Race, a Jam or a Showoff). Use them only if the hub side can produce the same JSON shapes; contract tests decide |
| Virtualize: variable-height items, `ScrollToItemAsync`, anchor modes | Admin audit log and account list; the live log tail on the dashboard |
| Aspire (with the Python app integration), Razor tooling | Local dev: one AppHost runs `hub_stub.py`, `fake_discord.py` and the web together |

**Not used in v1:** the Blazor AI components and AG-UI. They are experimental or in preview (section 10, "later").

### 3.5 Hub-side changes (Python, `ssx3/tools/online/hub_stub.py`), H1-H6

These land in the hub first, each with self-tests, and `hub_check.sh` must still pass. The web depends on them.

**H1. The results store** (this is LEADERBOARDS L1; it doesn't need Q-LB answers to *record* results, only to
*rank* them).
- **2026-12-10: built by the game session's round LB1** (fork issue #20, the 0.6.0 update; fork d92168c4). The
  contract is LEADERBOARDS.md section 9 (API v1: `/v1/records`, `/v1/records/{board}`, `/v1/me/records`, errors, the
  26 boards) and its tables are section 10.2; they replace the proposal below. Moderation is an ops command until H2
  (section 10.4). Live on the alpha since 0.5.1 (epoch `alpha`). Agreed next (2026-12-10): a `deleted` field on every
  row (the site links a name to its profile only when it is false), race reads through the same `shown_name`, and
  `bests_json` / `board_json` with an explicit account over H2. What the web asked for, and LB1 agreed to: one
  query function per read, taking the account explicitly, with one JSON row shape served on the game's
  `/v1/records*` and later on this internal API as `/i/v1/records*`; URL-safe board ids with metadata (game or
  pack, peak, event, COURSES key and title, value kind, better, entry count, current epoch, updated_at / ETag); raw
  values (ms, points); paging with a total and a stated tie rule; `run_key` on rows; the current rider name; an
  epoch list; moderation columns and functions; race-level records with every rider, AI and DNFs; "Deleted rider"
  behind one function. The internal socket itself (H2) is scheduled with WB5 or earlier.
- Python `sqlite3`, `state/results.db`, WAL. The hub is its only writer.
- Each finished race is written in one transaction when `finish` runs.
- Tables (a proposal; the agent refines it with LEADERBOARDS.md):
  - `schema_version`.
  - `races`:
    - `run_key` (the run folder name; unique);
    - `started_at`, `ended_at`;
    - `outcome`;
    - track `pack`, `location`, `engine`, `title`, `mode`, `type`, `format`, `event`;
    - `rules_json`, `from_lobby` (bool, not the code);
    - `build`, `data_hash`, `epoch`.
  - `race_riders`:
    - `run_key`, `slot`, `account_id` (NULL for AI);
    - `name_at_time`, `character`;
    - `place`, `finished`, `dnf`, `auto`, `time_ms`, `score`, `match_total`.
  - `race_heats`: `run_key`, `slot`, `heat`, `place`, `score`, `dnf`.
  - `runs`: LEADERBOARDS.md's eligible rows (board, account, value, `run_key`, heat, epoch, `removed_at`, `removed_by`, `removed_reason`).
  - `boards`: the catalogue from `COURSES`.
- **Keep results after an account is deleted?** Q-WEB8. Suggested: the rows stay, but the account id is nulled and the name
  becomes "Deleted rider".
- Backups: `ssx3-ops backup` already tars state/, so results.db rides along. Use `sqlite3 .backup` or the
  `VACUUM INTO` API for a consistent copy instead of tarring a live WAL file.

**H2. The internal API.** JSON over HTTP on a **Unix socket**, not TCP. *2026-12-10: built by the game session's round
LB2 (the 0.6.0 update; fork 77804cfa..ace9ba79, pushed at 5c0047b3) to the web's constraints ("Agreed for LB2" below).
**HUB.md section 40 is the built contract** and wins where this section differs; the web's
`web/contracts/internal-api.json` is written from it. Not on the box yet: it goes on with the hub's next release (the
socket only when hub.env sets `SSX3_INTERNAL_SOCK`; writes off, start-hub never passes `--internal-writes`).
LB2's differences from the agreed text, all accepted by the web:*
- *a run's moderation reason comes only from `X-Reason` (a `{reason}` body field is a 400, like any unknown field);*
- *`/i/v1/records*` send `Cache-Control: no-cache` (the web revalidates with the ETag), where `/v1` sends `public,
  max-age=60`; bodies and ETags are equal;*
- *the 401 body carries a `message` as well;*
- *Linux only: Windows' Python has no AF_UNIX (the web's CI is ubuntu-24.04);*
- *http.server's own replies to malformed HTTP (400) and unknown methods (501) are HTML, not JSON; the web's client
  treats any reply that isn't JSON as a hub error;*
- *H4 wasn't built (below).*
- the socket is `/srv/ssx3/web/sock/internal.sock`, mode 0660, group `ssx3web`;
  - `sock/` is a dedicated directory, setgid, group `ssx3web`, so the socket the hub creates (running as `ssx3`)
    inherits the group;
  - the directory, not the file, is mounted into both containers (read-write for the hub). A bind-mounted socket
    file goes stale when the hub restarts and recreates it;
  - `ssx3-hub.service` needs that one new mount;
- the hub serves it on its own thread (`socketserver.UnixStreamServer` with the hub's existing handler pattern);
- Caddy never routes it.

Requests carry:
- `Authorization: Bearer <secret>`, from a file the hub reads **on stdin at start**, like `discord.env`, so it is in
  no environment and on no disk the ssx3 uid can read (D-WEB9);
- `X-Actor: <web account id>` and `X-Reason: <text>` on every write. The hub logs them next to the action.

The contract lives in the fork as an OpenAPI 3.1 document in JSON (`ssx3/web/contracts/internal-api.json`; JSON, not
YAML, so a stdlib Python test can load it), checked by tests on both sides. LB2 writes the API's reference as a
HUB.md section; the web writes the contract from it, and its contract tests start the real hub on LB2's fixture.

**Agreed for LB2 (sent to the game session, 2026-12-10).** The web's constraints, so the two sides meet:
- **Socket and box.**
  - `sock/` is owner ssx3, group ssx3web, mode 2750 (setgid). The web only searches it, so it can't drop files there.
  - The socket is chmod 0660 after bind. At start the hub unlinks a stale file only if it is a socket.
  - LB2's install.sh makes the `ssx3web` group and the folder. The `ssx3web` user, its container and its unit come
    with the web's deploy.
- **Its own server:** a threading `UnixStreamServer`, separate from the public connection cap and the per-address
  rate limits.
  - `client_address` is `''` on AF_UNIX, so the public handler's `addr()` and `BaseHTTPRequestHandler`'s
    `address_string()` / `log_request` would raise there.
  - A handler timeout of about 10 s; request bodies up to 64 KiB.
  - The request is read before the hub's lock is taken, and the reply is written after it is released.
  - The hub ignores Host. Keep-alive or close: the web handles both.
- **The secret:** one new key, `SSX3_INTERNAL_SECRET` (64 hex chars, `openssl rand -hex 32`), in the stdin stream the
  unit already gives the hub (`/etc/ssx3/discord.env`).
  - Missing or shorter than 32 chars: the socket stays off and the hub logs a line. There is never a default.
  - `hmac.compare_digest`; a missing bearer and a wrong one both get 401 `unauthorized`.
  - The web reads the same file on its own stdin (section 3.6): one secret, one rotation point.
- **Tests:** a documented command starts the hub with only that key in the stream: no Discord values, no disc, no
  race exe, no public port; stdlib only, Python 3.11 (the image) and 3.12 (GitHub's ubuntu-24.04). The web's CI runs
  it (and then watches hub_stub.py's path).
- **Writes (D-WEB9):** write verbs dispatch only with an explicit flag, which start-hub leaves off until P12's
  Landlock launcher lands.
  - With the flag off, every write gets 403 `writes_off`, and `/i/v1/status` says `"internal_writes": false`, so the
    site hides admin actions honestly.
  - **The hub checks the caller (the bearer) only.** Owner, moderator and admin are the web's decision (roles live
    in web.db).
  - `X-Actor`: a hub account id, digits only.
  - `X-Reason`: percent-encoded UTF-8; 1-200 characters once decoded; no control characters.
  - Either header missing on a write: 400 `actor_required`.
  - An optional `X-Request-Id` (`[A-Za-z0-9-]`, at most 64) is logged with them; web.db's audit_log stores the same id.
  - Writes are idempotent where that fits (banning a banned account: 200, `"changed": false`) and return the object's
    new state.
- **Shapes:** LEADERBOARDS.md section 9's conventions everywhere (UTF-8 JSON, ISO 8601 UTC to the second,
  `{"error": WORD, "message": TEXT}`).
  - `/i/v1/records*` return exactly what `/v1/records*` return, from the same functions, plus `around={account id}`.
  - ETag / If-None-Match (304) on the records reads and on `/i/v1/races/{run_key}`.
  - Keyset lists (accounts, races, crashes): `{"items": [...], "next": "<opaque>" | null}`, then `after=next`;
    `limit` defaults to 50 and is at most 100.
  - by-name matches with the name-taken check's normalisation and returns
    `{"status": "ok"|"banned"|"none", "id", "name"}` (the canonical spelling, so `/riders/zephyr` redirects to
    `/riders/Zephyr`). by-discord returns `{"status", "id"}` only. Both return 200, with `none` instead of a 404.
  - Rename errors use `/i/v1/names`' words (taken, reserved, cooldown with `until`: 409; invalid: 400).
  - An unknown field in a request body gets 400. The web ignores unknown response fields, so an added field needs no
    version bump.
- **The fixture** is deterministic (a fixed clock, ids and order, so ETags are stable), stdlib only, with no game
  data. It holds:
  - riders: normal ones, a banned one, a deleted one, a renamed one, and a name at the maximum length;
  - two epochs, one of them ended;
  - boards: one with more than 50 rows, a tie, an empty board;
  - a removed run and a restored one;
  - races with AI and DNF riders, and a heats event;
  - two devices on one account; an invite; a made-up crash text.

Endpoints (v1):

| Call | What | Notes |
|---|---|---|
| `GET /i/v1/status` | The `/v1/status` payload + accepted builds + maintenance + max races + uptime | No build-header gate |
| `GET /i/v1/accounts?query=&after=&limit=` | The account list (admin) | Keyset paging. Discord id and name only in this admin view |
| `GET /i/v1/accounts/{id}` | One account: name, created, invite note, banned, lobby, racing, signed in, build, families (id, created, last used, expires; never hashes) | Admin, and the account owner (the web checks which) |
| `GET /i/v1/accounts/by-discord/{discord_id}` | Account id + status (ok, banned, none) | Web sign-in. Returns nothing else |
| `GET /i/v1/accounts/by-name/{name}` | Account id + status, for `/riders/{name}` (agreed with the game session, 2026-12-10) | Internal only. Returns nothing else |
| `GET /i/v1/names/{name}` | free, taken, reserved, invalid, cooldown (with until) | Feeds async validation |
| `PUT /i/v1/accounts/{id}/name` | Rename with the hub's rules | Owner (cooldown applies) or admin (`force`, audited) |
| `POST /i/v1/accounts/{id}/kick`, `/ban`, `/unban`, `/revoke`, `/delete` | The admin socket's verbs, structured | `ban` also accepts `discord:ID` before an account exists (as today) |
| `DELETE /i/v1/accounts/{id}/families/{fid}` | Sign a device out | Owner or admin |
| `GET /i/v1/invites`, `POST /i/v1/invites {note}`, `DELETE /i/v1/invites/{note}` | Invites | The new code comes back **once**, in the POST reply only |
| `POST /i/v1/accounts/redeem {discord_id, discord_username, invite, name, addr?}` | *Round WR (6.14):* an account from an invite, by the device flow's invite rules and the game's name rules (HUB.md 40.5) | The website's `/redeem`; X-Actor 0 |
| `PUT /i/v1/maintenance {message}` / `DELETE` | Kill switch level 1 | Admin |
| `GET /i/v1/races/live`, `POST /i/v1/races/{id}/end` | Live races | Admin |
| `GET /i/v1/races?account=&track=&after=&limit=`, `GET /i/v1/races/{run_key}` | Race history and one result (H1) | The public view drops AI slot details it doesn't need, and never shows Discord data |
| `GET /i/v1/records`, `GET /i/v1/records/{board}?epoch=&page=&around={account}`, `GET /i/v1/accounts/{id}/records` | Boards (WB5), mirroring LEADERBOARDS.md API v1 | Public fields only |
| `POST /i/v1/runs/{id}/remove`, `/restore` (the reason in `X-Reason`); the same for all of an account's runs, on one board or all | Leaderboard moderation (Q-WEB8), with an action log the panel lists | Moderator |
| `GET /i/v1/crashes?after=`, `GET /i/v1/crashes/{id}` | Crash texts (30 days) | Admin |
| `GET /i/v1/accounts/{id}/export` | Everything the hub holds about the account, as JSON | Owner (data export) |

**H3. The rider-name check** is the same code path `PUT /v1/me/name` uses today. Refactor it so both callers share it.

**H4. Hide the hub's `/auth/*` page details from the web.** Nothing changes for the game: its device flow stays as it is.
*Not built in LB2. WB2 didn't need it: the web's sign-in has its own callback (`/signin-discord`) and never shows
the hub's `/auth/*` pages; they stay the game's.*

**H5. Live data for the admin dashboard.** The web polls `GET /i/v1/status` and `/races/live` every 3 s while a
dashboard circuit is open, and the polling stops when the circuit auto-pauses. There is no new event stream in v1.

**H6. Tests:** *built in LB2 (HUB.md 40.7 the fixture and the CI command, 40.9 the checks).*
- `hub_stub.py --self-test` gains internal-API cases: auth refused without the secret; a write without `X-Actor` refused.
- `hub_fuzz.py` gains the socket.
- A results.db fixture builder makes web tests deterministic.

### 3.6 Signing in to the website (D-WEB5)

- **Flow:** ASP.NET Core's OAuth handler for Discord (the `AspNet.Security.OAuth.Discord` package; verify its .NET
  11 version).
  - Scope `identify` only. PKCE if Discord accepts it; verify.
  - Callback path `/signin-discord`, **registered as a second redirect URI in the existing Discord application**
    (a user action: Q-WEB3).
  - The Discord secret (the same application as the hub's) and the internal API's secret come to the web on its
    **standard input at start**, from the hub's own `/etc/ssx3/discord.env` (root 0600: `StandardInput=file:` and
    `docker run -i`, as the hub does since DP2). They never go in environment variables, a credentials folder
    mounted into the container, or the image. (2026-12-10: this replaces a `LoadCredential=` from a separate
    `web-discord.env`; a credentials folder is root-only, and stdin keeps one copy of each secret.)
- **A sign-in Discord's desktop app authorized (round DA, 2026-12-13, fork ae5886e0):** with no Discord session in the
  browser, Discord hands the authorization to its desktop app, which then opens the application's **first registered
  redirect** (`/signin-discord`) whatever `redirect_uri` the request named. A tester's game sign-ins all landed here
  and failed (`/signin/denied/failed`), and their website sign-in worked only because this address is first.
  - Before authentication, a GET of `/signin-discord` whose `state` the OAuth handler can't unprotect (exactly the
    returns it refuses, as a missing or invalid state) goes on, 302, to the hub's
    `/auth/discord/callback` with the query unchanged and `relay=web` added (`SiteAuth.GameReturn`). The site's own
    sign-ins, a return with no state, and a return already passed on (`relay=` present) stay.
  - The hub takes the code as if Discord had sent it there: its token exchange names its own `redirect_uri`, as its
    authorize request did (checked live with the tester's account). The hub does the reverse (HUB.md 34.1).
  - Reordering the redirects would not fix it: whichever is first, the other flow breaks for app users.
- **After Discord** (`GET /i/v1/accounts/by-discord/{id}`):
  - `ok`: sign in.
  - `banned`: a "This account can't sign in" page.
  - `none`: the "SSX 3 Online is invite-only: redeem your invite in the game's sign-in" page. The web creates no accounts (D1).
    *Round WR (2026-12-17, section 6.14): `/redeem`, where the invite and the rider name make the account.*
- **Session:**
  - A cookie named `__Host-ssx3web`: Secure, HttpOnly, SameSite=Lax, Path=/.
  - Players: 8 hours sliding, 7 days maximum.
  - Admins: 1 hour idle.
  - The claims hold only the hub account id, the rider name and the web roles. The Discord id is never in the
    cookie and never in a page.
  - **The root admin (Q-WEB6, 2026-12-11):** the account whose Discord id matches the box's configured one
    (`/etc/ssx3/web.env`, never in git) gets the `admin` role at every sign-in, plus `root`. The id is compared at
    sign-in only and never stored in web.db.
- **Revalidation:** `OnValidatePrincipal` re-checks the account's status (ok or banned) and roles at most every 5
  minutes, with a cache. Admin circuits use the .NET 11 authentication refresh, so a ban or role removal ends access
  in an open panel too.
- **Step-up for destructive admin actions** (ban, delete, end all races, maintenance, roles): the sign-in must be
  fresher than 15 minutes, or the admin goes back through Discord. The action also needs a typed reason and a
  confirm dialog.
- **Sign-out** clears the cookie. Game sessions are separate and untouched; signing out devices is a separate,
  explicit action.
  - *As built (WB7c, ASVS V3.3.1):* it also ends the session on the server. Each website sign-in gets a random
    128-bit id in web.db (`web_sessions`, migration 0006), carried in the cookie's ticket; every signed-in request
    and the admin panel's circuit (each minute) check it is still live, so a copy of the cookie stops working at
    sign-out. Deleting an account deletes its rows; rows go after 8 days. web.db unreadable: nobody is signed in
    (fail closed). Deploying WB7c signs every website session out once (no id yet).

### 3.7 web.db (SQLite, migrations in the repo)

*WB3 (2026-12-11): `Microsoft.Data.Sqlite` with numbered SQL migrations (`PRAGMA user_version`), not EF Core: four
small tables don't need an ORM, it adds one package family instead of a dozen, and the audit log's append-only rule
is a pair of triggers the database enforces. The tables below are WB3's; news and deletion requests come with WB6
and WB7.*

- `roles`: `account_id`, `role` (`moderator` | `admin`), `granted_by`, `granted_at`.
  - Bootstrap (Q-WEB6, 2026-12-11): the root admin, from the box's configuration (3.6), not a CLI. Only the root
    admin grants or removes `admin`; no one can change the root admin's roles. WB3 decides how fine the permissions
    are (roles as presets, with per-user permissions the root admin can tune).
  - **WB3's decision (2026-12-11): permissions, with roles as presets.** `staff` (`account_id`, `preset`
    moderator | admin | custom, `granted_by`, `granted_at`, `updated_at`) and `staff_permissions` (`account_id`,
    `permission`). The permissions: `accounts.view`, `accounts.discord` (Discord ids and names), `accounts.kick`,
    `accounts.ban` (and unban), `accounts.revoke`, `accounts.rename`, `accounts.delete`, `invites`, `maintenance`,
    `races.view`, `races.end`, `crashes`, `runs.moderate` (WB5), `news` (WB6), `audit.view`. The moderator preset is
    4's list (view, kick, ban, revoke, races.view, runs.moderate); admin is every permission. Choosing a preset fills
    the set; the root admin can then tick or untick any permission (the preset becomes "custom").
  - **Managing staff is the root admin's alone** (`/admin/staff`): it isn't a permission anyone can be given, so no
    admin can make another admin or raise themselves. The root admin isn't in `staff` and can't be edited.
  - **Checked at every action, from web.db:** the cookie's roles only shape the menus. Every page load and every
    write reads the actor's permissions from web.db (a removed moderator loses access at once, even in an open
    panel); a circuit also re-checks the account (banned, deleted) and its staff entry every minute.
  - **One path for every admin write** (`AdminActions`): permission, then step-up when destructive, then the
    reason (1-200 characters, required), then the hub write with `X-Actor`, `X-Reason` and a fresh `X-Request-Id`,
    then the audit row with the hub's result and the same request id (so both logs line up).
  - **Step-up** (3.6): ban, delete, ending races, maintenance and staff changes need a sign-in under 15 minutes old;
    otherwise the panel offers "Confirm with Discord" (a fresh sign-in that comes back to the same page).
  - **The staff guard (WB3b):** an action on an account names it (`account`, or a Discord id's), and only the root
    admin acts on a staff member's account or the root admin's own (found by the hub's by-Discord lookup of the
    configured id; when the hub can't answer, only the root admin acts). Nobody bans or deletes their own account
    from the web. Refusals are audited (`denied: staff account`, `root account`, `own account`).
  - **`accounts.discord` (WB3b)** also filters the account search: without it, a row the hub matched by Discord
    name or id only is dropped, so the search can't map a Discord id to an account.
  - **The admin panel's circuits** accept a WebSocket only from the site's own origin (a check on `/_blazor`), on
    top of the SameSite=Lax cookie.
- `audit_log`, append-only (no UPDATE or DELETE in code or migrations): `at`, `actor_account_id`, `action`, `target`,
  `reason`, `result`, `request_id`. Every write the web sends to the hub is logged here **and** by the hub (H2).
  - **As built (WB3a):** also `actor_name` (the rider name then) and `detail` (what was set: a staff member's new
    permissions, the maintenance message). Triggers refuse UPDATE and DELETE. A refused action (no permission) is a
    row too (`denied`); a hub refusal keeps its status and error word (`403 writes_off`), an unanswered write
    `unreachable`.
  - **Staff sessions (WB3a):** staff get the `admin` role at sign-in, which gives them the admin session (1 hour idle,
    3.6); the role does nothing else. Access is still read from web.db at every page and action.
- `news_posts`: `slug`, `title`, `body_md`, `published_at`, `author_account_id`, `kind` (news, patch).
- `deletion_requests`: `account_id`, `requested_at`, `state`, `handled_by`.
- Backups: `ssx3-ops backup` adds `/srv/ssx3/web/data` (a `VACUUM INTO` copy) and the Data Protection keys.
  - **As built (WB3a):** `ssx3-ops web backup` copies web.db with SQLite's backup API, as root (the site's user
    can't reach `/srv/ssx3/web/data` from the host: the hub's `/srv/ssx3` is root:ssx3 0750, and SQLite resolves a
    `/proc/self/fd` path back to it); any `-wal` or `-shm` root's open creates goes back to the site's user at once.
    It checks the copy (`integrity_check`) and gzips it into `/srv/ssx3/web/backup/` (root 0700, 30 kept); `ssx3-ops web backups` lists them; the restore steps are in the
    fork's `web/deploy/README.md`. The keys aren't copied: losing them only signs everyone out. The nightly
    `ssx3-backup.timer` calling it is the game session's file (asked).

### 3.8 Deployment on the alpha VPS (D-WEB6)

**Container**
- An `ssx3-web` container: a pinned `mcr.microsoft.com/dotnet/aspnet:11.0` digest, built from
  `ssx3/web/deploy/Dockerfile`.
  - **As built (WB1):** no Dockerfile. The unit runs Microsoft's chiseled image as it is
    (`aspnet:11.0.1-resolute-chiseled`, Ubuntu 26.04, no shell or package manager), pinned by digest, with the
    published release mounted read-only at `/app`. The site runs in invariant globalization (the image has no ICU)
    with the workstation GC. Files and runbook: the fork's `web/deploy/` (README.md); OPS.md (private notes) section 16.
- `--user ssx3web`: a new system user. It is not `ssx3`, and the race servers can't become it.
- Run options: `--read-only --tmpfs /tmp --cap-drop ALL --security-opt no-new-privileges --memory 400m
  --pids-limit 256 --network host`.
- It listens on `127.0.0.1:47810` (Kestrel, loopback only).
- Mounts:
  - `/srv/ssx3/web/data` (rw: web.db and the keys);
  - `/srv/ssx3/web/sock/` (the internal socket's directory, section 3.5 H2). It holds nothing else.
  - **No** state/, runs/, discs/ or crash/.
- The unit is `ssx3-web.service`, shaped like `ssx3-hub.service`.

**Releases**
- `/srv/ssx3/web/releases/<id>/` holding the published app and SHA256SUMS, plus a `current` symlink.
- New `ssx3-ops` verbs: `web-release-add`, `web-release-use`, `web start|stop|restart|status`, `web role ...`.
  - **As built (WB1):** `ssx3-ops web ...` runs the website's own script, `ssx3-web-ops`: `status`, `health`,
    `memory`, `start|stop|restart`, `release-add DIR ID`, `release-use ID`, `releases`; WB3a adds `backup` and
    `backups`. No `web role`: staff are managed in `/admin/staff` only, by the root admin (Q-WEB6).
    `web/build.sh release` makes a release from a committed `web/`.
- A web release never needs a hub release, and the other way round.

**Configuration**
- `/etc/ssx3/web.env` holds the public origin, the Discord client id, the feature flags (section 4) and the cache
  times. It is never in git.
  - **As built (WB1):** install-web.sh writes it from the box: the uid, the gid, and the host names the site answers
    (every name on Caddy's site line, and loopback for `/healthz`). The origin, the Discord client id and the flags
    join it with WB2 onwards. Secrets never: the internal API's secret comes on standard input (section 7).
- The site's own hostname is read from config, never compiled in.

**Graceful restart**
- On SIGTERM the app pauses live admin circuits (`RequestCircuitPauseAsync`, then a short delay) before stopping.

**Memory budget** [I]
- The box has 3.7 GB, and the hub is capped at 2.5 GB.
- The web should idle under 150 MB, with a cap of 400 MB. Measure it in WB1 and record it in OPS.md (private notes).
  - **Measured (WB1, on the box, 2026-12-11):** 55 MiB idle, 70 MiB after 300 page loads (OPS.md (private notes) 16).

### 3.9 Caddy (ALPHA.md (private notes) D10: same domain, no DNS change)

- A new site mode `web` (`vps/caddy/web.caddy`) = today's `hub.caddy` routes, plus a final `reverse_proxy 127.0.0.1:47810`
  for everything else.
  - `ssx3-ops site web` switches to it; `site hub` stays as the rollback.
  - Blazor's paths (`/_blazor`, `/_framework`, `/_content`) don't collide with `/v1`, `/device*`, `/auth/*` or `/alpha/*`.
- Keep the site-wide `X-Robots-Tag: noindex` until the user makes the site public (Q-WEB2). The web adds a
  `robots.txt` to match.
  - *As built (WB7b):* the app sends its own `X-Robots-Tag` and `noindex` meta unless `Site:Indexing` is on (only
    while `Site:Public` is too); its `robots.txt` then disallows only `/admin`, `/account`, `/get`, `/signin`,
    `/_blazor`. *(Round WR: `/get/` and `/redeem` in place of `/get`: `/get`'s page is
    public.)* The box's Caddy must not add its own site-wide header to the site's pages: the game session narrows
    it to the hub's paths (RH2) before the indexing switch.
- Security headers are the app's job (section 7), so they're tested with the app. HSTS too (as built, WB1: the
  Caddyfile has none; the app sends it, 180 days, over HTTPS from Caddy's forwarded scheme).
- Caddy still writes no access log. The web logs no IPs (section 7).
- **As built (WB1, 2026-12-11): the site's own name.** The alpha moved to a new domain on 2026-12-11 (the old one
  retired the same day; the hub's and the site's Discord redirects are on the new one). A move lists both names on
  Caddy's site line, the new one first. The site's own name is the first: install-web.sh puts it into `web.caddy`
  in place of `WEB_CANONICAL` and allows every name as a host; a browser on another name gets a 308 to it, while
  the hub's routes, `/alpha/*` and `/healthz` answer on every name. One origin is what WB2's Discord sign-in needs.
  No name is ever in git or the notes.
- The hub's own pages (`/device`, the invite form) stay in the hub. The web links to them and copies their colours.

### 3.10 Environments and tooling

**Local dev** [verify the Aspire API names; **deferred** (WB1): the tests start the hub on its fixture themselves
(`web/tests/Shared`), and `build.sh run` gives Development without a hub. An AppHost waits until WB2's Discord sign-in
makes the stack worth one F5.]
- An Aspire AppHost (`ssx3/web/src/Ssx3Web.AppHost`) runs:
  - `hub_stub.py` (non-alpha mode, or `--alpha` with `fake_discord.py`);
  - `fake_discord.py`;
  - the web, with the internal socket and secret wired in.
- One F5 gives the whole stack, with the Aspire dashboard for logs and traces.
- The Discord handler is pointed at `fake_discord.py`'s endpoints in Development only.

**Toolchain** (Q-WEB1; built in WB0)
- The workspace rule is that nothing gets installed on the main PC.
- The suggestion was the pinned SDK container. The `ssx` distro has no Docker and no passwordless sudo, so WB0 does
  the same thing without a container: `web/build.sh` pins the SDK tarball by version and sha512 (from Microsoft's
  release metadata) and unpacks it into DEPS (`tools/pc/env.sh`, like `tools/pc/fetch_deps.sh`). Nothing is
  installed system-wide; telemetry is off. The deploy image (WB1) still uses the pinned container images.
- Playwright's Chromium goes into DEPS too (`build.sh browsers`). The three system libraries it lacked on the
  distro (libnss3, libnssutil3, libnspr4) are unpacked from `apt-get download` into DEPS, without sudo.
- Visual Studio on Windows is optional, and the user's choice.

**CI** (Q-WEB4; `.github/workflows/web.yml` since WB0: `build.sh` itself, so CI and the PC run the same SDK; the
contract tests, the hub_stub / fake_discord end-to-end tests and `tools/online/**` join with WB1; the SBOM later)
- A GitHub Actions workflow in the fork, limited to `web/**` and `tools/online/**` paths:
  - restore with lock files;
  - build with warnings as errors;
  - unit, bUnit and contract tests;
  - Playwright end-to-end tests against `hub_stub.py` + `fake_discord.py`;
  - `dotnet list package --vulnerable`;
  - an SBOM.
- No secrets in CI.

---

## 4. Information architecture

**Feature flags** (web.env):
- `Site__Public`: false until Q-WEB2/Q-LB6. When false, every page except home, status, legal and sign-in needs sign-in.
  *As built (WB7b):* web.env's `WEB_PUBLIC`, and `WEB_INDEXING` for `Site__Indexing` (search engines; only while
  public); `install-web.sh` adds both as false and keeps a true. Flipping them is the user's call (steps: the deploy
  README's section on the public site).
- `Site__Leaderboards`: off until WB5.
- `Site__Downloads`: off until WB6 (Q-WEB7: yes).

| Route | Page | Render | Who | Cache | Round |
|---|---|---|---|---|---|
| `/` | Home: status block, the latest news, the board highlights | static SSR | public* | CacheView 30 s (status) / 5 min (rest) | WB1 |
| `/status` | Server status: up or maintenance message, riders online, races, queue, accepted build | static SSR | public | 15 s | WB1 |
| `/news`, `/news/{slug}` | News and patch notes | static SSR | public* | OutputCache 10 min, evicted on publish | WB6 |
| `/leaderboards` | Board index: game tabs (SSX 3 / SSX (2000) / SSX Tricky / Custom) and Peak / Event filters, like the track browser | static SSR | public* | 5 min | WB5 |
| `/leaderboards/{board}` | One board: QuickGrid (place, rider, character, value, date, build), paging and sort by URL, "Jump to me" when signed in | static SSR | public* | CacheView by board, page and sort, 60 s | WB5 |
| `/tracks/{track}` | Track page: an original SVG illustration, facts, its boards' top 5s, recent races. *Removed in WT (6.18):* a 301 to the course's tile on `/leaderboards` (a pack's `/tracks/{game}/{track}` too) | 301 | anyone | none | WB5 / WT |
| `/tracks` | *Added in WB5b:* the courses as track cards (6.5), grouped by type; so the track pages can be found. *Removed in WT (6.18):* a 301 to `/leaderboards` | 301 | anyone | none | WB5 / WT |
| `/riders/{name}` | Rider profile: name, member since, level hexagon (empty until progression), riders list (character names), bests per board, recent races. *R4:* the hub's profile: level in its frame, title, main rider, featured record, both ranks; Ranked (`?season=`), Records, Totals, Courses (`?sort=`), Recent races with rank points; Hide my stats (6.12) | static SSR | public* | 2 min, by season and sort | WB4 / WB5 / R4 |
| `/ranked`, `/ranked/freestyle` | *Added in R4:* the Race and Showoff ladders by season (`?season=`, `?page=`): podium, places, Around you, the small ladder's note (6.12). *URW:* Race and Trick; `/ranked/showoff` is a 301 to `/ranked/trick` (6.13). *LM:* Freestyle at `/ranked/freestyle`; `/ranked/trick` and `/ranked/showoff` 301s to it (6.15) | static SSR | public* | 60 s, by season and page | R4 |
| `/races/{run_key}` | Race result: the "Last match" card (places, slot colours, times, gaps / times / scores toggles, heats). *Moved in WE (6.19):* the event's page is `/events/{run_key}`; `/races/{run_key}` is a 301 to it | static SSR | public* | immutable once finished | WB4 / WE |
| `/account` | My account: rider name (async check), devices (sign out one or all), my races, export my data, request deletion | static SSR + enhanced forms | signed in | none | WB2 |
| `/signin`, `/signout`, `/signin-discord` | Web sign-in (section 3.6) | static SSR | anyone | none | WB2 |
| `/legal/privacy`, `/legal/terms`, `/legal/notices` | Privacy, terms (13+), font licences, and "not affiliated with Electronic Arts" | static SSR | public | 1 day | WB1 / WB7 |
| `/get` | Get the game: what you need (your own disc), the clean exe for signed-in testers (if Q-WEB7), patch notes | static SSR | signed in (*WR:* the page public, the download signed in) | none | WB6 |
| `/redeem` | *Round WR (6.14):* a new tester's account: the invite code and the rider name, after Discord's sign-in; `?code=` fills the code | static SSR | anyone | none | WR |
| `/admin` | Dashboard: status, live races, queue, signed-in riders, maintenance toggle, recent audit | Interactive Server | moderator+ | none | WB3 |
| `/admin/accounts`, `/admin/accounts/{id}` | Accounts: search, detail, kick, ban, unban, revoke, rename (force), delete | Interactive Server | moderator+ (delete: admin) | none | WB3 |
| `/admin/invites` | Invites: create (shown once, copy button), list, uninvite | Interactive Server | admin | none | WB3 |
| `/admin/races`, `/admin/races/{run_key}` | Live and past races, end a race, result detail with AUTO / bot ticks. *Moved in WE (6.19):* `/admin/events`, `/admin/events/{run_key}` ("Events" in the menu); the old addresses 301 to them | Interactive Server | moderator+ (end: admin) | none | WB3 / WB4 / WE |
| `/admin/boards` | Moderation: remove or restore a run with a reason | Interactive Server | moderator+ | none | WB5 |
| `/admin/crashes` | Crash texts (30 days) | Interactive Server | admin | none | WB3 |
| `/admin/news` | Write, preview and publish news / patch notes (Markdown) | Interactive Server | admin | none | WB6 |
| `/admin/roles`, `/admin/audit` | Roles; the audit log (Virtualize, filters) | Interactive Server | admin | none | WB3 |

\* "public" means signed-in-only while `Site__Public` is false.

**Admin capabilities by role** (D-WEB7):
- Moderators: view accounts (without Discord ids), kick, ban, unban, revoke, remove or restore runs.
- Admins: everything a moderator can do, plus:
  - Discord ids;
  - invites;
  - maintenance;
  - max-races;
  - ending races;
  - deleting accounts;
  - crash texts;
  - news;
  - roles.
- **Never on the web:** stopping or cutting the service (kill switch levels 2-3), releases, restore, image builds,
  the site mode. They stay root-only through `ssx3-ops` over SSH. The web can't be the off switch for the thing it
  runs behind, and the web never holds root.

---

## 5. Pages: what each one must get right

- **Home.** *Superseded by section 6.11 (round WHB, 2026-12-15: the user's pick of the home drafts, draft B3,
  and the SSX3+ name): no plate, a full-width hero with the course pictures, the counts on the Online section's
  heading line. The design below is round WB1's.*
  - Layout: the hub's frame.
    - A top-left orange plate reading "Online".
    - Top-right chips: "Alpha server" + ping bars (decorative, from status), and the signed-in rider's name + hexagon.
    - On the left, a hero tile: "Get the game" for guests, or "Your last race" when signed in.
    - On the right, the "Online now" panel: riders, races, searching, the maintenance message in amber.
  - Below: the latest news, then three board highlights.
  - No 3D riders: use original illustrated SVG riders, if any (section 6.8).
- **Status.**
  - One glass panel: a state chip ("Online" lime / "Maintenance" amber / "Unreachable" red), the counts, the
    accepted build ("ALPHA 0.4.1"), and the last update time.
  - "Unreachable" means the web couldn't reach the internal socket. Say so honestly; never fake it.
- **Leaderboards.**
  - Boards follow LEADERBOARDS.md exactly: one per track × event × kind; lower is better for Race, higher for Jam scores.
  - Rows show the rider name, never a Discord name.
  - Times are shown as `m:ss.cc` from `time_ms`, which runs on the game clock: 60 ticks a second since fork f2dab81b.
    HUB.md 14.4's "59.94" is stale.
  - Your row uses the hub's "your row" wash. Places 1-3 use gold `#F5C83C`, silver `#C8D0D8` and bronze `#C8803C`
    numerals.
  - Removed runs are invisible to the public and shown struck through in admin.
  - *As built (WB5a):* `/leaderboards` lists every board by peak, with Peak and Event filters as tab links, game tabs
    once a second game has boards (A7), and the seasons (epochs) newest first when there is more than one.
    `/leaderboards/{board}`: 25 rows a page (`?page=`, `?epoch=`) as hub rows, not a QuickGrid table (rows read on a
    phone; the hub orders by rank, so there is no sort): rank (ties shared), rider (their profile), the "1v1" tag of a
    Showoff's run (round LE's `format`), character and day, the value opening the run's race; your row's wash and,
    when it isn't on the page, "Around you" (the hub's `around`). Home shows the three boards changed last, their top
    3. The header's "Leaderboards" and home's highlights show for whoever may see the boards.
  - *As built (WLB, 2026-12-15; the user's pick: variant C, Track Select, review/lbd/C):* `/leaderboards` is the
    game's track browser: the newest record as the hero, the latest records, the games as picture tiles, the Peak,
    Event and Season chips (links), then every course as a tile with its picture and its boards' records, 2nd and 3rd
    on hover, focus or the tile's "Top 3". Section 6.9.
  - *As built (WRP, 2026-12-15; the user asked for the board page in the same style, with the track's picture):*
    `/leaderboards/{board}` has the course's picture and the record as its header, a switch between a course's two
    boards, the podium for places 1-3, the places as a table, numbered pages, and a way back that keeps the index's
    filters. Section 6.10.
- **Race result.**
  - Mirrors the lobby's Last match card: place, slot colour bar, name, character, badges (YOU / AI / AUTO),
    value, and the "Show gaps / Show times / Show scores" toggles (links with `?view=`).
  - Matches show their heats. Showoff shows the winner.
  - AI rows say "AI rider" and carry no profile link.
- **Rider profile.**
  - Shows only public fields: rider name, member since, riders list order, bests per board, recent races (Q-WEB9:
    public by default; the rider can hide them in `/account`).
  - Deleted accounts return 404.
  - Name history is not shown.
  - *As built (WB4, WB5a):* `/riders/{name}` looks the name up with by-name (another case redirects to its spelling;
    deleted is 404; a banned rider keeps their profile) and shows the name, member since, the empty level hexagon,
    their bests (every board they have a row on: rank of entries, value, the "1v1" tag; public like the boards), and
    their 10 latest races as hub rows (place, their slot's colour, track, event and day, their time or points; each
    opens the race), unless they hid them in `/account` (web.db `profile_prefs`, migration 0002; public by default),
    when others read "X keeps their races private" and the rider still sees them, marked "Only you see these".
    *WB5b:* "Riders: Kaori · Mac · ..." under the name, the hub's optional `riders` on its account reply (round RD,
    fork a239dd28), in rank order; a hub without it shows none (the box's, until the game's next hub release).
- *Race result as built (WB4):* `/races/{run_key}` is the lobby's Last match card: places (DNFs last), slot colours,
  names linked to profiles (AI and deleted riders not), characters, the You / AI / Auto badges, a race's gaps or
  times (`?view=gaps|times`, tabs), a trick event's points (a match's totals), a match's heats in a table, Showoff's
  winner, a notice when the race didn't finish normally, and the build. A race under way isn't recorded yet: 404.
  Home's hero tile for a signed-in rider is "Your last race" (their row, "See the result", "Your profile"). *Since
  WHB (6.11): a card in home's Online section; "Your profile" is the hero's button.*
- *Caches (WB4):* none yet. While `Site:Public` is off, every reader of these pages is signed in and gets `no-store`;
  the cache times in section 4's table start with the public site (WB7), for anonymous answers only.
  - *As built (WB7b):* ASP.NET Core's output cache, in memory (64 MiB, 2 MiB a page), only for anonymous GET and HEAD
    (no session cookie, no Authorization) and only a 200 without Set-Cookie. Home 30 s, status 15 s, news 10 min,
    leaderboards 5 min, a board 60 s, tracks 5 min, a rider 2 min, a race 24 h, the legal pages 24 h; each varies by
    its own query keys only (a junk key shares the entry). An admin write evicts the hub tag (moderation shows at
    once), a news write the news tag, a rider's privacy change the hub tag. `Site:OutputCache=false` turns it off.
    *Since WN (6.17):* a cached answer gets back the `blazor-enhanced-nav: allow` the cache returned as "Allow".
    *Since WT (6.18):* no tracks policy (the pages are gone).
- *Removed in WT (6.18):* the track pages below; their addresses are 301s to the course's tile on `/leaderboards`, a
  board page links its course's earlier versions' boards, a profile's course opens its tile, a race links its board.
- *Tracks as built (WB5b):* `/tracks` shows SSX 3's courses as track cards grouped by type, in the board catalogue's
  order (Track Packs' tracks, keyed by content hash, get pages with A7). `/tracks/{slug}` (the title in lower case,
  "&" as "and", apostrophes dropped: `crows-nest`, `r-and-b`): the illustration, the type, the peak (none for a
  Marathon: its title names its stretch), its boards, when a run last reached them; each board's top 5 ("You" on
  yours) and "The whole board"; its 10 latest races, each with its winner (the races of each board's event on the
  course's code). A board links "The track: X"; a race result links "More on X" and "Its board" (the race's season).
  - *Track Packs online (A7, 2026-12-11):* the game session's round TO puts the Tricky and SSX (2000) courses
    in the hub. The site asked for additive fields only: `pack` stays an integer, the source game in `game`
    ("ssx3", "tricky", "ssx"; added to Track and LiveTrack), a people-facing `title` stable across content hashes,
    board ids within `^[a-z0-9-]{1,40}$` (`<event>-<game>-<12 hex>`), `current` and `hash` when old versions stay
    listed, a `board=` filter on `/i/v1/races`, and the catalogue in the Track Packs menu's order. The site's round
    after TO: `/tracks/{game}/{slug}`, grouping by game, the leaderboards' game tabs, race links, defaults for an
    older hub. Pack boards' `name` carries the game ("Snowdream (SSX Tricky) - Race"); BestRow and Run gain `game`.
  - *Track Packs as built (WB8, fork 265d69c4, race269; with the hub's 0.7.0, round TO 5d2a58c9):* pack courses at
    `/tracks/{game}/{slug}` (`tricky`, `ssx-2000`; titles are unique within a game, "Snow Dream" is SSX (2000)'s,
    "Snowdream" Tricky's). `/tracks` lists SSX 3's by type, then a panel per pack game in the catalogue's order (SSX
    (2000), then SSX Tricky), the generic card art until originals are drawn. A pack track's page: its game, its
    types (a pack board's `type` is "": its event, race or slopestyle), its boards' top 5s, its earlier
    conversions' boards (`current` false, "Version <hash>"), its races by board (`board=`; SSX 3's pages keep
    `track=&event=` until every hub has it). `/leaderboards`: the games' tabs in the catalogue's order, current
    boards only, the Event filter by event for packs, no Peak filter without peaks. An earlier conversion's board
    says so. A race names a pack track with its game ("Snowdream (SSX Tricky)"). Every new field is optional, so the
    site reads a 0.6.x hub as before. CI 223 + 10 (two `board=` cases added) + 125.
- **Account.**
  - **Rider name:** the hub's rules, with an async availability check and a spinner, and the "Name changed" message
    via TempData.
  - **Devices:** a list of sign-in families (created, last used, expires) with "Sign out" and "Sign out everywhere".
  - **Export:** a JSON download of what the hub and web.db hold about the account.
  - **Delete:** a request with a typed confirmation. An admin executes it (Q-WEB8 says whether that becomes self-serve).
  - *As built (WB7a):* "Delete your account" asks for the rider name typed (case ignored); an open request shows its
    day and "Withdraw the request" (web.db `deletion_requests`, one open per account). `/admin/deletions`
    (`accounts.delete`): the open requests with whether the account is still on the game server; "Open the account"
    (its page shows the request; its Delete carries it out, then erases the site's data: the request's name, the
    profile setting, download counts, any staff role); "Close" (a reason; the account stays); "Finish" (the hub
    already deleted it: checked by a 404); the latest 20 handled. The dashboard says when riders are waiting. The
    export: `{game_server, website}` (web.db's part: the profile setting, downloads, deletion requests, and for staff
    their role and own admin actions). The privacy page lists what web.db keeps (it said the website stored nothing).
- **Admin dashboard.**
  - The same panels, live: status, live races (track, mode, riders, elapsed; "End" behind a confirm dialog),
    signed-in riders with their builds (amber when off the current build), and the maintenance switch with its message.
  - It uses the hub's dialog ("End the race?") and toast ("Race ended") patterns.
  - *As built (WB3c):* the live races are one component (`LiveRaces`) on the dashboard and `/admin/races`: "End" on
    each race the host hasn't ended, "End all races" when more than one can end; both need `races.end`, a reason and
    a fresh sign-in.
- *`/get` as built (WB6b):* signed in only (page and download). *(Round WR: the page is public; section
  6.14.)* What you need (as the tester guide says), the build
  in use (id, release day from the fork's tools/pc/RELEASES, file, size, sha256), its download and patch notes (a
  published patch note for that version), and the tester guide shown as text. The box's `downloads/` (root:ssx3web,
  mounted read-only) is filled only by `sudo ssx3-ops web downloads-add DIR` (a zip `ssx3-<id>.zip`, its `.sha256`
  and `README.txt`): the name, the checksum, one top folder, nothing disc-like, size and member limits, a short UTF-8
  guide; `downloads/current` names the build in use, read per request; three kept; `downloads-use ID` rolls back.
  *(Round CU2: downloads-add takes only a launcher release, the envelope and its three zips (LW); a one-zip folder
  is refused.)*
  `GET /get/download/{id}` serves only the build in use (ranges honoured), counted per account and build in web.db
  (`downloads`, migration 0004; a Range request isn't counted again), shown on the admin account page.
  `WEB_DOWNLOADS=false` in web.env turns it off. `/alpha/` stays until the user retires it.
- *News as built (WB6a):* web.db `news_posts` (a draft until published; a patch note names its version from the
  fork's tools/pc/RELEASES, built into the site; the address is fixed once published, and such a post is taken down,
  never deleted). *(Round PNV, 2026-12-16: the list of releases, everywhere the site uses it (the editor's Version
  picker, /news?kind=patch's "Every release", /get's release day), is `GameReleases`: the built-in RELEASES merged
  at each request with the box's `downloads/` folders named `{id}` or `{id}@{seq}` (ClientDownloads' shape; links,
  `current` and `*.tmp` left out); a folder's day is its signed manifest's `issued` when manifest.txt reads with the
  launcher's reader and names that build, else the folder's time, kept until the folder or its manifest changes. One
  line per version (the built-in line wins, then a version's earliest folder: a re-issue counts once), newest first
  by version (numbers, then semver's pre-release order). Unset, missing, unreadable or malformed means the built-in
  list alone. Not gated on `WEB_DOWNLOADS`. A game release no longer needs a website rebuild; strangers' cached
  /news?kind=patch catches up within its 10 minutes or at the next news change. Limit: the box keeps the newest few
  folders, so a release that is neither built in nor kept drops off the list until the next website build (a post's
  own version stays offered in its editor).)*
  `/admin/news` (the `news` permission): the posts; the editor (title, kind, version, address from
  the title until edited, Markdown with a preview by the same renderer); save, publish, take down and delete (a post
  never published) through AdminActions, audited; taking down and deleting ask a reason. `/news` (everything, news,
  patch notes, which lists every release with its notes), `/news/{slug}` (drafts 404), home's three latest posts
  (above the boards). Markdown: Markdig with raw HTML off, headings one level down, then an allow-list HtmlSanitizer
  (section 7). No header link: home's panel and its "All news" lead there (the header holds four on a phone).
- **Admin races (WB3c, as built).** `/admin/races`: the live races, then the recorded ones newest first, 50 at a time,
  filtered by rider (account number; an account's page links "Their races"), track code, event, and whether to
  include crashed, failed and called-off races. `/admin/races/{run_key}`: started, how long, the track, lobby or
  Quick Match, humans and AI, heats, the build, the board and epoch (or why none), every rider in place order with
  their character and time or points, a match's total and heats, notes (DNF, AUTO: the bot rode the finish, deleted
  riders, runs on the board), and the race server's rules. A race's riders carry no account ids in the contract, so
  rider names don't link.
- **Admin boards (WB5c, as built).** `/admin/boards` (`runs.moderate`): every run newest first, 50 at a time, removed
  ones struck through with when, by whom and why; filters by board, rider (an account's page links "Their runs"),
  state and season. Remove or Restore one run, or all of a rider's runs on the chosen board or every board, each with
  a reason through `AdminActions` (audited; never on one's own runs; a staff member's or the root admin's only by the
  root admin; reversible, so no fresh sign-in). Then the hub's moderation log, 20 at a time.
- **Admin crash reports (WB3c, as built).** `/admin/crashes`: the last 30 days (the hub keeps no more), newest first;
  `/admin/crashes/{id}`: the facts, the rider (linked with `accounts.view`), and the text as text, in a scrolling
  box.
- **Admin accounts.**
  - A table with search (rider name, number; Discord name with `accounts.discord`), 25 at a time with "More".
  - *As built (WB3b):* the detail is its own page, `/admin/accounts/{id}`, not a sheet, so the audit log and the
    invites page can link to it. It shows where the account is now (racing, in a lobby, in the hub, signed out), its
    facts (Discord with `accounts.discord`), its devices with "Sign out" each, and its history (its audit rows, with
    `audit.view`, linked to the full log filtered on `account:N`).
  - Each action needs a reason, and step-up for destructive ones (ban, delete); delete also asks for the rider name,
    typed exactly. **Kick and "sign out everywhere" are one button:** on the hub both end every sign-in (only the
    player's message differs), so the page shows Kick to whoever may kick, and "Sign out everywhere" only to staff
    with `accounts.revoke` but not `accounts.kick`.
  - Rename uses the hub's name rules with `force` (no cooldown); a Discord id with no account can be banned from the
    list page (`accounts.ban` and `accounts.discord`).
- **Admin invites.**
  - The new code is shown once in the hub's cells, with a Copy button (the Clipboard API) and a warning that it
    won't be shown again. *As built:* the hub's codes are two groups of five (`ABCDE-FGHJK`); the cells keep each
    group whole and wrap between groups on a phone.
  - The note is required (printable ASCII, 60 characters).
  - Never log the code (privacy rule): it is in no audit row (the note is) and no later page.
  - *As built:* the unused invites first, with "Withdraw" (every unused invite with that note: the hub's verb), then
    the used ones, the newest 20 with "Show all".

---

## 6. Design system: the hub, on the web

### 6.0 The design variants (WB0's look, 2026-12-10)

Before WB0's gallery, four directions were drawn as a claude.ai design canvas, "Website design variants" (private to
the user): https://claude.ai/artifact/RPNDUawKRdWgxi7knH2wBd. Each row is one direction with the same four screens and
the same sample data: Home, the Snow Jam race board, the admin dashboard, and a race result on a phone (390 px). The
pages are fluid. Riders, times and counts are made up; the course names are the game's (ssx3hub/courses.py COURSES). No game
art: OFL fonts and SVG drawn for the canvas (D-WEB8). The canvas loads its fonts from Google Fonts; the site self-hosts.

| | Direction | Fonts | In short |
|---|---|---|---|
| A | **Hub**: this section as written | Audiowide, Saira | Glass chamfered panels on the navy-to-teal backdrop, the orange plate, outlined italic numerals, the hub's badges and slot colours. The closest to the game; heavy on long reading pages |
| B | **Whiteout**: daylight editorial | Saira Extra Condensed, Saira | Snow-white ground, navy ink, one orange accent, huge condensed headlines, hairline rules, flat poster art. Best for long pages and going public; the furthest from the hub |
| C | **Timing**: data first | Barlow Condensed, Barlow, JetBrains Mono | A near-black race-timing screen: monospaced times, the six slot colours as the colour system, a live strip, dense tables. Best for boards and admin, cheapest to build; cold for newcomers |
| D | **Trail Map**: the mountain as a resort map | Overpass, Overpass Mono | Navy signboards, a drawn map of the three peaks, colour = peak (green, blue, black), shape = event (circle Race, square Slopestyle, diamond Big Air, double diamond Super Pipe, triangle Backcountry), the status as a lift board. The most original; the most art to keep up |

**The pick (Q-WEB13; the user's choice, 2026-12-10): A, Hub.** Sections 6.1-6.8 stand as written,
with the canvas's row A as the gallery's reference beside the UX1 prototype. One correction came from drawing it: the
hub's plate gradient `#FF8638 → #E9530F` gives white text 2.4:1 at its light end (large text needs 3:1), so the site's
plate is `#EE5A14 → #D4470C` (3.4:1 at its lightest) and primary buttons `#CC450C → #B23A09` (4.75:1 at their
lightest) [computed]; on dark panels, a gap behind the leader reads in `#FF9A9A`. Sections 6.5 and 6.6 carry these.

**Fonts with a Reserved Font Name.** Audiowide (A) and Saira Extra Condensed (B) have one (the RFN list in
github.com/google/fonts, checked 2026-12-10); Saira, Barlow, JetBrains Mono and Overpass do not. Under the OFL a
modified font may not keep a reserved name, and the OFL FAQ counts subsetting as a modification. So section 6.4's
"subset to Latin" needs a check in WB0 for those two: serve the unmodified font files, or rename the subsets.

### 6.1 Sources (in order)

1. **The UX1 prototype**, the user's private prototype page:
   https://claude.ai/artifact/3vnhr3ZtXZ5Jdyq8eXA4u6. It is private to the user; read it with `read_artifact`.
   - **If this session has no claude-artifacts connector,** the HTML is not on disk: `~/ssx-scratch-backup/ux1/` has
     only `UX1.patch`. Ask the user to export it to `~/ssx-scratch-backup/ux1/online_hub.html` (outside git)
     before WB0 (Q-WEB12).
   - It's all CSS and SVG with Audiowide and Saira (OFL). It already has the chamfer `--cut` clip-path, the
     panels, plates, badges, rows, the prompt bar and a design-system section.
   - Start from its CSS. Replace its Google Fonts `<link>` with self-hosted files: no third-party requests.
   - Its frames are `review/ux2/00_prototype_hub_16x9.png`, `review/ux4/00_prototype_lobby_16x9.png` and
     `review/ux4/00_prototype_loading_16x9.png`. They predate H7: the prototype still has "pick" text and a crown
     where the build now shows a HOST badge. Follow the build's current wording (UX1.md, HUB.md).
2. **The build's numbers:**
   - `ssx3/pc/ui/ui.h:82-90` and `ui.cpp`: palette, panel, focus box, toast, dialog, prompt bar;
   - `ssx3/pc/hub/hublobby.cpp`: plate, buttons, badges, rows, track browser;
   - `hubload.cpp` and `hubreturn.cpp`: cards and the backdrop;
   - `ssx3/pc/net/colours.cpp:36-43`: the slot colours.
   
   Colours in code are `0xAABBGGRR`. Swap the bytes, e.g. `0xFF226AFF` is `#FF6A22`.
3. **The current frames, for reference only, never on the site:**
   - `review/ls/ls_8_results_jam.png` (results);
   - `review/hl/hl18_gaps_card.png` (Last match);
   - `review/tb/1080/02_popout_happiness.png` (track browser);
   - `review/h5/1_account.png` (sign-in).

### 6.2 What may be on the site (D-WEB8)

| Allowed (original or freely licensed) | Never (disc data or EA's) |
|---|---|
| Every colour, gradient, geometry, metric and timing below; all UI copy the project wrote | FEFONT.SFN and the HUD font, even as a web font or a traced copy |
| Audiowide and Saira (SIL OFL 1.1), self-hosted woff2, with the licence texts at `/legal/notices` | Rider portraits (CHARPIC), course pictures (COURSPIC), the FE ice backdrop and snowflake art, logos, models, sounds |
| Original SVG: mountains and course silhouettes in the prototype's flat style, the hexagon, ping bars, pips, spinner, badges | Screenshots or video frames of the game, except the next row's |
| Our own raw in-engine track pictures (CLAUDE.md (private notes) rule 1's 2026-12-14 exception; section 6.9): served from the box only | Those pictures in git, a test fixture, CI, an artifact or the client download; extracted textures or other disc files |
| Track, event and rider *names* as text (they describe the game) | The SSX / EA logos or their lettering; anything that looks official |
| CC0 icons, if any are needed (re-fetch them from their source; the fork's `assets/` rule ignores the local copies) | PlayStation button glyphs from the disc. The web is mouse- and touch-first and needs none |

A footer on every page: "SSX3+ is a fan project. Not affiliated with or endorsed by Electronic Arts. SSX is a
trademark of Electronic Arts. You need your own copy of the game." (round WHB; before it: "A fan project. ..."). The
site's name: SSX3+ since WHB (6.11; Q-WEB5's "SSX 3 Online" before it).

### 6.3 Tokens (`ssx3/web/src/Ssx3Web/wwwroot/css/tokens.css`)

```css
:root {
  /* ink */
  --ink: #EAF7FF; --muted: #A9D6EA; --soft: #BFE3F2; --caption: #9FD3EA; --white: #FFFFFF;
  /* signals */
  --orange: #FF6A22; --orange-hi: #FF8638; --orange-lo: #E9530F; --orange-text: #C2410C;
  --lime: #B8F03C; --amber: #FFC23D; --red: #FF4E4E; --violet: #B18CFF;
  /* surfaces */
  --bg-top: #0C2E5A; --bg-bottom: #04141E; --glow: rgb(120 214 245 / .19);
  --panel-top: rgb(16 70 96 / .90); --panel-bottom: rgb(14 32 48 / .94);
  --panel-line: rgb(120 214 245 / .32); --panel-toplight: rgb(200 240 255 / .22);
  --dim: rgb(2 6 10 / .55);
  /* places and slots */
  --gold: #F5C83C; --silver: #C8D0D8; --bronze: #C8803C;
  --p1: #46A0FF; --p2: #50E010; --p3: #FF9600; --p4: #EB6EC8; --p5: #F5E63C; --p6: #00D7D7;
  /* geometry: chamfer cuts the top-right and bottom-left corners only */
  --cut-l: 20px; --cut-m: 16px; --cut-s: 14px;
  /* motion */
  --t-focus: 120ms; --t-sheet: 220ms; --t-screen: 300ms; --t-shine: 500ms; --ease-out: cubic-bezier(.22,1,.36,1);
}
```

What WB0 changed (the file is the reference now):
- **Added:** the web plate and button gradients (`--plate-hi/lo` #EE5A14 -> #D4470C, `--btn-hi/lo` #CC450C ->
  #B23A09; 6.0), `--gap` #FF9A9A for gap text (5.29:1 on the glass; `--red` is 3.30), `--bronze-text` #E0A066 for
  bronze numerals (4.80:1; `--bronze` is 3.38), `--card-top/bottom`, the badge inks, `--hex-fill/line`, the fonts,
  `--text-shadow`, `--gutter`, `--page-max`.
- **Dropped `--chamfer`:** a custom property that uses `var(--c)` resolves where it is declared (`:root`), not where
  it is used. Each chamfered class writes the polygon itself, from its own `--c`.

### 6.4 Typography

| Role | Font | Size, desktop → mobile | Hub equivalent |
|---|---|---|---|
| Plate / page title | Audiowide 400 | clamp(32px, 4vw, 48px) | 54 |
| Section title, dialog title | Audiowide 400 | 28 → 24px | 40 |
| Tabs | Saira 600 | 20px | 34 |
| Body, rows | Saira 400 / 600 (names) | 16-17px | 22-27 |
| ALL-CAPS captions ("NEXT RACE", "YOUR PLACE", "RIDERS") | Saira 600, letter-spacing .06em | 12-13px | 15-20 |
| Numerals (places, times, codes, big status) | Saira 800 italic, tabular figures; places outlined as in the prototype | 18-56px | 72 status |

- Line height is 1.15 for display text and 1.5 for body text.
- Text on the backdrop gets the hub's drop shadow: `0 2px 0 rgb(0 14 30 / .55)`.
- Self-host the fonts: subset to Latin (except a font with a Reserved Font Name: section 6.0), `font-display: swap`, and preload the two that render above the fold.

### 6.5 Components: hub element → Razor component (`Components/Hub/`)

| Hub element (source) | Web component | Notes |
|---|---|---|
| Glass panel, `PcUiPanel` (ui.cpp:709) | `<HubPanel Cut="L">` | Gradient, 2px inner line, the 3px top light, chamfer 20 |
| Title plate, `PcHubUiPlate` (hublobby.cpp:50) | `<HubPlate>` | Bleeds off the left edge, `#EE5A14 → #D4470C` (the hub's `#FF8638 → #E9530F` is too light for white text: 6.0), a "/" end at ~27.5° (skewX or clip-path), slides in from -120px |
| Focus box, `PcUiFocusBox` (ui.cpp:717) | `:focus-visible` + `:hover` on `.hub-focusable` | Orange gradient, 3px inner white edge, nudge 6px right (rows, buttons) or up (cards), **one** shine sweep (a skewed white 50% band, 500 ms) when focus arrives. Keyboard focus must always be visible |
| Buttons, `PcHubUiButton` | `<HubButton Kind="Primary/Secondary">` | Primary = plate gradient, chamfer 14; secondary = glass. At least 44×44 px tap target |
| Badges YOU / HOST / AI / AUTO / NOW | `<HubBadge>` | 4px radius, the hub's fills: YOU white with `#C2410C`, HOST amber with `#4A3314`, AI `#CFE6F2` with `#0B3550`, AUTO violet with `#1A0F33`, NOW lime with `#082A1A` |
| Level hexagon | `<LevelHex Value=?>` | Fill `#124A7A`, 2.5px `#78D6F5` line. Empty until progression exists |
| Slot colour bar | `<SlotBar Slot="n">` | 5px bar, always next to a name or number, never colour alone |
| Roster row / your row / open slot | `<HubRow>` | Your row: orange wash 19% → 3% and a 2px orange outline |
| Results / loading card | `<RiderCard>` | Gradient `#0E4660 → #052030`, chamfer 16, start-number strip (orange for you). An original avatar takes the portrait's place (6.8) |
| Track browser card | `<TrackCard>` | 140×184 ratio, an SVG illustration in place of COURSPIC, lime type label, NOW badge → "Record" or "New". *Removed in WT (6.18)* with `/tracks`, its only page |
| Tabs (L1 / R1) | `<HubTabs>` | 5px orange underline on the active tab; inactive at 72%. Built in WB0 as a `nav` of links with `aria-current="page"`, not `role=tablist`: on the site each tab is its own URL (static SSR), and a tablist needs script for its arrow keys |
| Sheet from the right | `<HubSheet>` | Admin detail panes, 220 ms enter, dims the page `--dim` |
| Dialog, `PcUiDialog` | `<HubDialog Tone="Normal/Network/Error">` | Native `<dialog>`, a 6px violet or red top strip for the tones, the safe choice first and the primary last |
| Toast | `<HubToast>` | Bottom-centre glass, slides up 16px, 2.4 s, violet or red edge tones. `role=status` |
| Spinner, ping bars, search pips | `<HubSpinner>`, `<PingBars>`, `<Pips>` | SVG |
| Prompt bar | Desktop admin only: a keyboard-shortcut bar (`/` search, `Esc` close sheet) | Optional; no controller glyphs on the web |
| 8-cell code | `<CodeCells>` | Invite codes in admin |

### 6.6 Making it a website

- **Layout:**
  - The hub's 1080-high canvas becomes a fluid page.
  - The 64-unit safe margin becomes `padding-inline: max(24px, 4vw)`, with content capped at 1440px. The hub caps
    ultrawide widths too.
  - Breakpoints at 640, 960 and 1280. Panels stack on mobile.
- **Backdrop:**
  - The hub's own loading-screen gradient (`--bg-top → --bg-bottom`) with the low `--glow`, plus an original SVG
    mountain line.
  - Optional CSS snow, off when `prefers-reduced-motion` is set, and paused when the tab is hidden.
  - The FE ice backdrop is disc art: don't use it.
- **Accessibility (WCAG 2.2 AA)** [computed]:
  - White on `#FF6A22` is about 2.9:1, so it **fails**, even for large text.
  - Text on orange needs the darker end:
    - white on `#E9530F` is about 3.7:1: plate titles at 24px+ bold only;
    - the plate is `#EE5A14 → #D4470C` (3.4:1 at its lightest: titles 24px+ bold only), primary buttons
      `#CC450C → #B23A09` (4.75:1 at their lightest: any text size);
    - small text on or as orange uses `--orange-text #C2410C` (about 5.2:1 with white).
  - Keep `#FF6A22` for edges, bars and focus rings.
  - Ink, muted and lime on the panel colours pass.
  - Slot colours are always paired with text.
  - Every interactive control works by keyboard, with a visible focus.
  - Dialogs trap focus.
  - Motion respects `prefers-reduced-motion`: fades only, as UX1.md's rule says.
- **Copy:**
  - The hub's words: "Rider name", "Riders", "Last match", "YOUR PLACE", "Back to the lobby", "Online now", "AI rider", "AUTO".
  - Sentence case, short.
  - Times as `m:ss.cc`, scores as "1,234 pts", gaps as `+0:09.55` in `--red`.

### 6.7 Motion map

| Hub | Web |
|---|---|
| Screen enter: 300 ms, left panels from -60, right panels from +60 | Page enter (enhanced navigation): 300 ms, plate from -120px, panels ±24px |
| Focus blend 120 ms + one 500 ms shine | `:hover` / `:focus-visible` transition 120 ms. The shine runs once per focus (animation on `:focus-visible`), never looping |
| Sheet 220 ms; dialog 220 ms from 30 lower, cubic ease-out | The same |
| Toast up 16, in 200 / out 300 ms | The same |
| Match found orange wipe (0.7 s) | Used once: when a new personal best shows on a profile, or for the "New record" banner. Not on every load |

### 6.8 Illustrations instead of disc art

- **Tracks:** one SVG per course, a flat silhouette in the prototype's style (sky gradient, snow, a dashed orange
  line for the route). They are original, kept in `wwwroot/art/tracks/`, and named by the hub's `COURSES` key.
  *As built (WB5b):* named by the site's track slug, drawn by the fork's `web/tools/track_art.py` from shapes alone:
  the time of day by peak (midday, afternoon, dusk), the route by event (a race's gates, Slopestyle's kickers and
  rail, Big Air's kicker and arc, a pipe's walls, Backcountry's trees, a Marathon's summit flag and checkpoints), the
  ridge from the slug; Metro-City has a skyline. Deterministic; each is listed in the fork's `web/ART.md`.
- **Riders:** no character art at all. Show a slot-coloured hexagon with the character's name as text ("Psymon").
  Generic flat riders like the prototype's are allowed if made original.
- **Don't name a folder `assets/`:** the fork's `.gitignore` rule `assets/` (line 17) matches it at any depth. Use
  `wwwroot/art/` and `wwwroot/fonts/`.

### 6.9 The leaderboards as built and the track pictures (round WLB, 2026-12-15)

The user picked variant C, Track Select (review/lbd/C, a static mockup on made-up data). Round WLB built it the
site's way: static SSR, links, no script, its own stylesheet (`wwwroot/css/leaderboards.css`, from the mockup's).

- **The page** (`Components/Pages/Leaderboards/LeaderboardsPage.razor`; the parts in `Components/Site/Index*.razor`,
  the data in `BoardIndex.cs`):
  - *The hero:* the newest record across every game's current boards (never filtered): the course's picture fading
    in on the right, the course, the event and what it keeps ("Best time" / "High score"), the value in the page's
    largest numerals, the holder, their lead over second, "Open the board". "New record" (lime) under 24 h, else
    "Latest record".
  - *Latest records:* the next four, each a link to its board.
  - *The filters:* the games as picture tiles (from two games), the Peak, Event and Season chips, all links with the
    query strings as before (`game`, `peak`, `type`, `epoch`), the one in use with `aria-current="page"`; an unknown
    value reads as none. The earlier-version note and "All tracks" stay (WT, 6.18: "All tracks" went with the pages).
  - *The tiles:* SSX 3's courses by peak (Midday, Afternoon, Dusk), a pack game's in one section. The picture whole at
    16:9, a blurred copy filling the tile below it, the records over the blur; two boards side by side (Happiness'
    Race and Backcountry, a pack course's Race and Slopestyle); a lime "New record" flag under 24 h; an empty board is
    "Unclaimed" with a line inviting the first run. Each record links its board; the link's words name the course and
    event for a screen reader.
  - *The top 3:* 2nd and 3rd slide in on hover or keyboard focus (`:hover`, `:focus-within`); on a touch screen
    (`hover: none`) each tile with a record has a "Top 3" control, a `<details>`, so it works without script (CSS
    reads it with `:has()`). One rider: a note that second place is open.
  - *Left out on purpose:* the mockup's once-per-record "New record" wipe. It needs to remember what a browser has
    seen (localStorage), and the privacy page promises that reading without signing in leaves nothing behind.
- **The data:** one read, `GET /i/v1/records?top=3`: the boards list with each board's first rows (round WLB's hub
  change: `top=1..3`, on `/v1/records` too; the rows are the board page's, with ties; `[]` for an empty board; no
  `top` without the flag; HUB.md 40, the contract). A hub before WLB ignores `top`; then each current board with runs
  is read for its first 3 (`/i/v1/records/{board}?limit=3`, 4 at a time), and the page's 5-minute output cache keeps
  that to once per filter set. A board that doesn't answer shows no rows.
- **The pictures:** our own raw in-game shots (the game's thumbnail cameras, THUMBNAILS.md 5), never in git.
  - *Made* on the developer's machine: `python -I web/tools/shots.py IN --out DIR` (the workspace's
    `tools/.venv-clang` Python: Pillow with WebP) turns IN's raw 16:9 PNGs (a pack course as `<ENGINE>.png`, an SSX 3
    course as `ssx3-<slug>.png`; 1280 x 720 from `SSX3_THUMBS_WEB`) into `<game>-<slug>-<480|960|1280>.webp` and
    SHA256SUMS. The engines' games and titles come from the importers' tables; any other file is refused, and DIR
    must be outside the fork and ignored by git. 40 courses: about 7 MB.
  - *On the box:* `sudo ssx3-ops web shots-add DIR` (OPS.md (private notes) 16.2) checks the set (names, every width, WebP at the
    width its name says and 16:9, sizes, SHA256SUMS), copies it to `/srv/ssx3/web/shots/<UTC time>-<8 hex>/`
    (root:ssx3web 0750 / 0640), checks the copy and points `shots/current` at it; 3 sets kept; `shots-use ID` goes
    back to one. The unit mounts the folder read-only at `/shots` (`Site__ShotsPath`).
  - *Served* at `/shots/<set>/<file>` (`Shots/TrackShots.cs`) with `Cache-Control: public, max-age=31536000,
    immutable` (the set id is in the address, so a new set is a new address), to whoever may see the boards, not
    rate-limited. Any kept set is served, so a page cached before a switch keeps its pictures. The site reads
    `current` every 30 s; no restart.
  - *Shown* by `TrackShot.razor`: the box's picture when the set in use has the course at all three widths (`srcset`,
    lazy below the hero), else the course's SVG art (6.8). The server decides, so a page never shows a broken image.
    A course is keyed by the hub's game (ssx3, tricky, ssx) and the site's slug of its title.
  - *Tests* never see a real screenshot: the component tests write three bytes per file in a temp folder; the e2e
    fixture writes flat colour placeholder WebPs (Snow Jam and Crow's Nest) and checks that no image is broken.
- **Accessibility (6.6):** labelled navs for the filters, a skip link to the boards, headings per section and tile,
  hidden words on the record links and the "Top 3" control, decorative pictures (`alt=""`, the name is text beside
  them), reduced motion respected; axe clean at 1440 and 390 and on a touch phone (e2e BoardsTests).

### 6.10 The board page as built (round WRP, 2026-12-15)

The user liked the new index (6.9) and asked for a board's page (`/leaderboards/{board}`) in the same style, with the
track's in-game picture. Round WRP rebuilt it in the index's language: its stylesheet (`leaderboards.css`, a section
of its own), static SSR, links, no script, no new client code. Every address and feature the page had still works.

- **The page** (`Components/Pages/Leaderboards/BoardPage.razor`; the parts `Components/Site/BoardHero.razor`,
  `BoardPodium.razor`, `BoardTable.razor`, `BoardPager.razor`; the data and words in `BoardView.cs`):
  - *The way back:* "All leaderboards" (a chip with a chevron) goes to the index with the filters the board was
    opened from and lands on the course's tile (`#tile-<game>-<slug>`); "The track: X" as before.
  - *The header:* the index's hero made the board's own. The course's picture (`TrackShot`: the box's shot, else the
    site's art; loaded at once, not lazy) fades in on the right (on top on a phone). Then the game and where ("SSX 3 ·
    Peak 1", "SSX Tricky · Track Packs"; the season after it when it isn't the current one), the course, the event
    and what it keeps ("Race · Best time"), and the record: the value in the page's largest numerals, the holder
    (their profile; a deleted rider unlinked) with the "1v1" tag of a Showoff's run, their character, the lead over
    second, how long ago, "The record's race", the riders and the board's order. "New record" (lime) under 24 h.
    A board with no runs is "Unclaimed" with the index's invitation, and nothing follows it but the seasons.
  - *The switch:* a course with two boards (Happiness' Race and Backcountry, a Marathon's race and jam, a pack
    course's Race and Slopestyle) shows both as chips in the header, the one shown with `aria-current="page"`. A
    course's boards are the catalogue's of the same game, title and version, both current or both earlier
    (`BoardView.Siblings`).
  - *The seasons:* the index's Season chips under the header when there is more than one epoch, newest first; each
    keeps the board.
  - *The podium:* places 1-3 on the first page as cards in the places' colours (a 5 px bar and a ring along the
    chamfer), the record raised in the middle on a wide screen while the list stays 1, 2, 3 for screen readers and
    the keyboard; stacked on a phone. A card: the place, the rider (their profile), the character, the value (the
    run's race), the distance from the record ("+0:01.66", "3,830 pts behind", "Tied") or "Record", and when. A
    place no one holds yet is open. The signed-in rider's card has the hub's You wash and badge.
  - *The places:* a table (Place, Rider, Character, Time or Score, Date; a visually hidden caption names the board
    and the places) in the hub's row look: the first page from 4th (the podium holds 1-3), later pages all 25. Ties
    share a rank, deleted riders are unlinked, the "1v1" tag, the value opens the run's race; your row has the wash
    and the You badge. On a phone the character and day go under the name. When your row isn't on the page,
    "Around you" shows the hub's `around` rows and your place.
  - *The pages:* links: Previous, the first and last pages and the ones beside the current one (1 … 4 5 6 … 12),
    Next, and "Page 2 of 12". A page past the last says so and offers the pages.
  - The earlier-version note stays (a changed pack track's old board).
- **The data:** three reads at once: the page's rows (`/i/v1/records/{board}?page=&limit=25`, the viewer and
  `around` as before), the catalogue (`/i/v1/records?epoch=`: the epochs and the course's other boards; the page
  shows without them when that read fails), and on a later page the first three rows (`?page=1&limit=3`) for the
  header's record and lead. An unknown board or epoch is a 404, as before.
- **The filters on the links:** the index's record links (the hero, the latest records, the tiles) carry its filters
  (`BoardFrom`): `game` only when it isn't the board's own game, then `peak` and `type`
  (`leaderboards/slopestyle-tricky-3f9a1c2b7d10?type=slopestyle`). The board page keeps them on its switch, seasons
  and pages, and goes back to them; a value the index wouldn't take reads as none. The page's output cache (60 s)
  varies by `page`, `epoch`, `game`, `peak` and `type`. Links from elsewhere (profiles, races, tracks, home) carry
  none and go back to the board's own game. *WT (6.18):* no "The track: X" link; a current board's "Earlier versions".
- **The picture** is the course's, keyed as on the index (6.9): an earlier version of a pack track shows the current
  one's picture.
- **Accessibility (6.6):** one `h2` per part (the course, Podium, the places, Around you), a table with column
  headers and the rider as each row's header, the switch and the pages as labelled navs with `aria-current`, hidden
  words on the value links ("1:55.83: the race"), decorative pictures (`alt=""`), no italic outside the numerals
  (Saira's italic is the 800 weight only). axe clean at 1440 and 390 (e2e BoardsTests).
- **Tests:** the component tests' BoardPageTests (the header with the box's picture and with the art, two boards and
  the filters, the podium and the table from 4th, one rider, the empty board, a later page and its pager, a page past
  the last, the words), BoardsTests and PackTracksTests updated; the e2e BoardsTests (the placeholder picture in the
  header, the podium and the table, the way back to the tile, a filtered index's board and its switch). The fake
  hub answers a path with its query first (`UseHubPath("/i/v1/records/race-ara1?page=1&limit=3", ...)`).

### 6.11 The home page as built and the SSX3+ brand (round WHB, 2026-12-15)

The user picked draft B3 of round WHD's home drafts (the PC port first, under its name SSX3+;
online second) and the SSX3+ name across the site (the user, 2026-12-14; logo option B, a rising 3 and plus). Round WHB
built it in the site: static SSR, links, no script, motion in CSS only. It supersedes section 5's Home and Q-WEB5's
name; the hub reads are the ones home already made (no hub change).

- **The page** (`Components/Pages/Home.razor`; the parts `Components/Site/HomeHero.razor`, `HomeTile.razor`,
  `HomeLastRace.razor`; the words and the pieces built from the hub's replies in `HomeText.cs`; `css/home.css`,
  loaded by the page only). Top to bottom:
  - *The hero:* the course pictures full width, in turn: Snow Jam, Garibaldi (SSX Tricky), Metro-City, Elysium Alps
    (SSX (2000)) and Peak 1, those the box's picture set has (6.9's `TrackShots`), each about 6 s with a 1 s
    cross-fade and a slow push (keyframes per count, 2 to 5, and `nth-child` delays: the CSP allows no inline
    style). One picture stands still; none, or a reader the shots aren't served to (a guest while the site is
    private: `/shots/` follows the boards' rule), shows Snow Jam's art (`TrackShot`'s new `Photo` switch). The
    course's name is a small caption (decorative, as the pictures). On it: the badge and "SSX3+" (the page's `h1`),
    "SSX 3 as a native PC game, rebuilt from the original game's code.", "An invite-only alpha for Windows. You need
    your own SSX 3 disc (PS2, North America); nothing from it is shared.", "Get SSX3+" (`/get`) and "Sign in", or
    "Your profile" when signed in. Signed in, the hero stays.
  - *On PC:* a quiet row of five (B3's): Any resolution, High frame rates, Controller or keyboard, Track Packs,
    Online races, with a line each but the third; what testers have today, nothing planned.
  - *Online:* the heading with the state chip, `N riders online` (when the hub answered) and the check time with a
    Server status link on its line. Maintenance: the hub's message (amber edge); unreachable: the honest
    line (red edge) and no boards (no records are read). Signed in: the "Your last race" card (the existing
    `races?limit=1&account=` read): the course's picture, when, the course, the event, heats and riders, the gap to
    the winner ("+0:00.33 behind X", "N pts behind X") or what they won by, the place and the time or points, "See
    the result". No races yet: an invitation; the races unreadable: says so.
  - *Leaderboards* (for whoever may see the boards, as before): the three current boards with runs changed last
    (the catalogue by `updated_at`, then each board's first 3 with the viewer: the reads home made before), as the
    index's tiles (6.9) on the course's picture or art: course, event (a pack's game after it), the record (it opens
    the board; hidden words name it), the holder, when, then 2nd and 3rd ("Second place is open."). The signed-in
    rider's rows have the You badge and wash. No runs at all: one line. "All leaderboards".
  - *News:* the three latest posts as chamfered cards: the date, "Patch notes" and the version's numerals large and
    faint (`aria-hidden`) on a patch post, the title linking the post. "All news".
- **The header and the brand** (`Layout/SiteLayout.razor`, `site.css`): the badge (`wwwroot/art/brand/`, the fork's
  `tools/pc/brand/` PNGs byte for byte; ART.md) and "SSX3+" in Saira's black italic, the "+" in orange. Signed in,
  the rider's chip (the hexagon and their name, to their profile) sits before the server chip; on a phone (640 px
  and less) only the server chip shows (B3 hid it there; the brief keeps it). The favicon and the Apple touch icon
  are the brand PNGs (16, 32, 48, 256; `favicon.svg` is gone). There were no Open Graph or site-name meta tags, so
  none were added.
- **The name:** every page title "... - SSX3+" (home: "SSX3+"); the footer "SSX3+ is a fan project. Not affiliated
  with or endorsed by Electronic Arts. SSX is a trademark of Electronic Arts. You need your own copy of the game.";
  the product's name in the legal pages (Privacy's and Terms' "Who runs this", Notices' "A fan project", and
  Notices' art paragraph now naming the SSX3+ logo among the site's own drawings), the invite-only page (`SSX3+ is
  invite-only`, `no SSX3+ account yet`), web/README.md. Later the same day (fork bf18ef1a, 87f939d5): Notices names the course pictures as our own in-game screenshots and
  reads `serves no files from it`; Privacy's opening reads `SSX3+ (the game, this website and the alpha's game
  servers)`; Privacy's and Terms' last-changed dates moved to 15 December 2026. Unchanged: the unit and paths (`ssx3-web`), the game's own texts, the test builds' guides.
- **Motion and accessibility (6.6, 6.7):** under `prefers-reduced-motion` the first picture stands still and nothing
  moves (the page's rise as a fade). The `h1` Blazor focuses after a navigation has no ring (not a control). One
  `h1`, an `h2` per section (On PC's visually hidden), the last race and the boards under Online as `h3`, the tiles'
  courses `h4`; the place on the card reads "Place 2nd, 1:58.12". axe clean at 1440 and 390, guest, signed in and
  unreachable (e2e SiteTests, PublicPagesTests).
- **Caches:** as before (`SiteCache.Home`, 30 s, anonymous answers only).
- **Tests:** the component tests' HomeTests (the guest hero on a private site, all five pictures in turn, a partial
  set and a set of one, the PC row, online / maintenance / unreachable, the tiles with a pack board, the You marks
  and an open second place, no runs, the last race card for a place, a win, points, alone, a DNF and a renamed
  rider, no races and unreadable races, the news with the patch numerals, the header and footer and the rider's
  chip); SitePageTests, BoardsTests, PublicPagesTests and AccountTests updated. The e2e: the fixture's flat colour
  placeholder pictures gain Peak 1 (made here, never a real shot), so the signed-in hero turns two pictures;
  PublicPagesTests (the card, the hero's two pictures, the profile button, the rider's chip and the phone's),
  HubPageTests (home's maintenance message), BoardsTests (three tiles).
- **Deploy:** a web release only. The hero uses the pictures WLB's set already has (`ssx3-snow-jam`,
  `tricky-garibaldi`, `ssx3-metro-city`, `ssx-elysium-alps`, `ssx3-peak-1`); without a set it shows the art.
  The local look: `FORK=~/ssx/ssx3 ~/ssx-scratch-backup/whb/run_local.sh` (the fixture hub, the real pictures in a
  temporary folder, a local stand-in for Discord that signs in as a fixture rider, three made-up posts; `HUB=none`
  for unreachable).

### 6.12 Profiles, the ladders and Hide my stats as built (round R4 with S4, 2026-12-16)

*Round URW (6.13) renamed the Showoff ladder Trick (`/ranked/trick`), rates every match of 2 or more humans and drops
the level gate: the ladder words and states below are R4's.*

RANKED.md 6.5 and SOCIAL.md 8, the website's half of 0.9.0. Static SSR, links, no script, classes only (the CSP);
the boards' look (6.9, 6.10). Made-up riders only in the tests and the fixture.

- **`/riders/{name}`** (`Components/Pages/Riders/RiderPage.razor`; the parts `Components/Site/ProfileHeader.razor`,
  `ProfileLadder.razor`, `ProfileTotals.razor`, `ProfileCourses.razor`, `BestRow.razor`, `RecentRaces.razor`; the
  words in `ProfileText.cs`; the hub's `GET /i/v1/accounts/{id}/profile?viewer=` with the signed-in rider as viewer,
  beside the account, its bests and its races, read at once):
  - *The header:* the level hexagon (`LevelHex`, empty until now) in the rider's frame, plain shapes in the frame's
    colours until R5's art (plain below level 10, then Powder, Ice ... Peak; the label "Level 23, Ice frame"); the
    name, title, "Level N · Member since", on the rider's own profile the XP bar with "336 / 900 XP to level 7 ·
    next: Carver at level 7" (others never see XP numbers), the main rider, the Riders list, the featured record
    (board and run links, its place); the banner colour as a stripe along the top; both ladders' ranks
    (`RankBadge`: a hexagon in the tier's metal and the label in words) with their season peaks.
  - *Ranked:* a card per ladder: the rank badge, the points, a bar through the division ("79 / 100 in Gold I"),
    Champion's number ("137 RP into Champion") or its gate ("Diamond I: Champion at 8 opponents, 3 so far and 20
    matches, 9 so far."), placement ("Placement 2 / 5", "3 more ranked matches place this rider."), locked ("Ranked
    opens at level 5.", from the season's gate) or no match this season; matches, ranked wins, season peak; "Alpha:
    ranks among 3 riders" while 1-9 are placed. Past seasons as a table (final and peak) whose rows open
    `?season=`; links to both ladders. A banned rider shows no Ranked section (the hub sends none).
  - *Records:* the hub's top 5, then "All N records" in a `<details>` (the rest from the bests read).
  - *Hidden stats:* the hub decides (`rider.hidden`, the game's and the account page's choice; everyone hidden to
    others until the prefs import). Others read "X keeps their stats private" in place of Totals, Courses and Recent
    races, and the page doesn't read the races; the rider sees theirs with "Only you see your totals, courses and
    recent races ... (change it)". When the profile can't be read, others see no stats either (it fails closed);
    the records still come from the bests read.
  - *Totals:* 8 tiles (races, finished, wins, podiums, riding time, Free Ride, courses, heats), the favourite, the
    first and last race. *Courses:* a table (the course's picture through `TrackShot`, its page, the event and game,
    races, wins, podiums, the best with its place of entries and its board, time on it), ordered by chips
    (`?sort=best|time|name`; none: the hub's, most raced) that keep the season; on a phone each row is a card with
    labelled numbers. *Recent races:* the races list as before, a ranked match's row with its ladder and points
    ("Race · Ranked +20 (place +23, catch-up -3)"; a placement match "Showoff · Ranked").
  - An unknown `?season=` is 404 (the hub's); the output cache varies by `season` and `sort`.
- **`/ranked`, `/ranked/showoff`** (`Components/Pages/Ranked/RankedPage.razor`, `RankedPodium.razor`,
  `RankedTable.razor`; `GET /i/v1/ranked/{ladder}?season=&page=&limit=25&viewer=&around=me`): the ladder chips
  (Race "6 riders", Showoff "1v1"), the season and how many are placed, the small ladder's note, one line on the
  tiers and Champion's gate, the Season chips (newest first; the hub's new `seasons`), the podium (places 1-3 on the
  first page, the boards' podium with the rank badge, points, matches and ranked wins), the places table from 4th,
  the pager, "Around you" (the signed-in rider's place and two each side, when not on the page), and the empty
  ladder's words. `/ranked/race` goes to `/ranked`; another ladder or an unknown season is 404; the hub's 503 reads
  "Ranked is off on the game server right now." The leaderboards index links it ("The ranked ladders", above the
  filters); the header doesn't (room on a phone).
- **`/account`'s Hide my stats** (`AccountPage.razor`): read from the rider's own profile (`private.prefs.hidden`),
  saved with `PUT /i/v1/accounts/{id}/profile-prefs {"hidden"}` as the rider (X-Actor, the reason "hide my stats
  on the website"), the hub cache evicted, the old web.db row dropped (`ProfileStore.ForgetAsync`). A 403
  `writes_off` reads "The game server isn't taking changes right now. Try again later."; an unread setting offers no
  form. web.db's `profile_prefs` is no longer read for visibility; the export lists a rider's old row while it is
  there (`profile: null` after). **The import** (`hub_stub.py --import-profile-prefs`, once, the hub stopped, on a
  copy of web.db): web/deploy/README.md's section for R4; not run here.
- **The privacy page** (Last changed 16 December 2026): what the game server keeps gains the level, XP and why,
  unlocks, ranks and rank points, the profile settings, and the friends records (friends, requests, blocks,
  declines, the friend settings, the 30 days); Who sees it gains the profile's public facts, the level as "a rough
  public measure of how many hours you have played", XP being yours alone, Hide my stats, and SOCIAL.md 8's
  paragraph (presence for friends unless Appear offline, the state, event, course and how many riders, never their
  names; "In a small alpha, that number can tell a friend who you are with"; Appear offline still counts you in
  searches and races; friend lists never public; no history of who was online when); the export and the deletion
  name the new records.
- **The contract** (`web/contracts/internal-api.json`): `Export.social` (`ExportSocial`, `ExportSocialPrefs`:
  names and times only, never an id), `PublicStatus.features` and `instance` (S1 sent them before the contract
  listed them: the baseline's one contract failure), `RankedLadder.seasons` and `ProfileSeason.ranked_level`
  (optional: older hubs omit them), and a fix: `ProfileSeasonPast`'s `final` and `peak` are rank labels (strings),
  as RANKED.md 6.2 and the hub have them (the contract said objects; no reply had a past season to catch it until
  the fixture's ranked matches).
- **The hub** (the site needed two reads; `hub_stub.py`, its self-test green): the ladder's `seasons` (every season,
  oldest first) and the season block's `ranked_level`; and the fixture (HUB.md 40.7) gains R4's ranked matches:
  six ranked Races and two ranked Showoffs among Slope01-Slope03 (1008-1010) on 2 Dec 2026 12:15-12:59, between
  the other races, so every earlier fixture fact holds: Slope01 Gold I 879 RP (peak Platinum III), Slope03 and
  Slope02 Silver I, all placed (a ladder of 3: the small ladder's note); Slope01 and Slope02 in Showoff placement
  (2 / 5); levels 6, 6 and 5; everyone else locked or unranked; the fixture's RM swapped so its matches fill their
  own ratings.
- **Tests:** ProfileTests (bUnit: the header, own XP, a ranked ladder, placement, locked with and without the
  season's gate, Champion and its gate, the small ladder's note, banned, past seasons, an unknown season, records'
  All, the courses and their order, totals and recent rank points, the ladder page's podium, places, around you,
  seasons, empty ladder and addresses, the account's read, save, 403 and unread, the privacy words);
  PublicPagesTests (hidden stats to others and to the rider, the profile unread), DeletionTests (old rows), the
  contract (the reads of a ranked profile and ladder; the site's client reads profiles and ladders; the export's
  social with a block in the hub's shape and a leaking id refused). E2E: ProfileRankedTests (Slope01's profile and
  its sort and ladder link, Zephyr locked, Nimbus hidden to others and to themselves, the Race ladder from the
  leaderboards' link, the empty Showoff ladder and its Preview season, 404s, the sign-in; axe at 1440 and 390 with
  snapshots), PublicPagesTests (Hide my stats on and off through the hub), AccountTests (the export's `social`).

### 6.13 v3 ladders as built (round URW, 2026-12-16)

RANKED.md 19 on the website, with round UR's hub (its names: UR's API notes, as RANKED.md 20 records them). Every
match of 2 or more humans is rated (Quick Match, private lobbies, heats, Marathon, Track Packs); the ladders are Race
and Trick (Jam and Showoff); no level gate. Words only where the page needs them.

- **`/ranked`** is the Race ladder, **`/ranked/trick`** the Trick ladder; **`/ranked/showoff`** answers a 301 to
  `/ranked/trick` with its query (`SiteEndpoints.cs`, before the page's route; no sign-in needed for the move itself);
  `/ranked/race` still goes to `/ranked`. The plate and title read "Ladders" / "Race ladder"; the chips "Race · Every
  race" and "Trick · Jam and Showoff"; one line says what the ladder rates ("Rated: every race with 2 or more human
  riders, in Quick Match or a private lobby."); the empty ladder: "A rider shows here after 5 rated matches."; the
  podium's and table's wins are the ladder's ("6 matches · 2 wins", no "ranked wins"); the hub's 503: "The ladders are
  off on the game server right now." The leaderboards' link: "The ladders · Race and Trick ranks, by season".
- **Profiles:** the panel is "Ranks"; the header, the cards, the seasons table and the ladder links read Race and
  Trick. Placement: "3 more rated matches place this rider."; no match: "No rated Trick matches this season." The
  locked card and "Ranked opens at level 5" are gone (an old hub's `locked` draws as Unranked), and a `ranked` next
  unlock from a hub that still sends one is left out of the XP line. **Recent races:** every rated match (the
  profile's `recent[].ranked` set) shows its ladder and points with no "Ranked" tag: "Race · +20 RP (place +23,
  catch-up -3)", "Trick · Placement 2 / 5"; a heats series shows its heats summed (the hub's); an unrated match
  (solo, Free Ride) shows none.
- **Privacy:** the ranks line says every online match with 2 or more human riders is rated; a new line: Show ranks,
  in the game's settings, hides ranks on your own screen in the game only (others still see them, there and here).
  The website has no Show ranks: Hide my stats is separate (19.4).
- **The contract:** `RankedLadder.ladder` race / trick; `ProfileSeason.riders`, `ProfileSeasonPast` and
  `ProfileRanked` take `trick` for `showoff`; `ProfileSeason.ranked_level` removed (UR's hub sends none); the ladder
  path's words and `ProfileLadder.state`'s `locked` described as `--ranked-queue` only.
- **Tests:** ProfileTests (Race and Trick everywhere, an old hub's `locked` as Unranked, the `ranked` unlock left out,
  recent rows: a rated race, a private lobby's Trick placement, an unrated solo race; the ladder page's chips, rule
  line, empty Trick ladder, `showoff` not read by the page; the privacy words); ContractTests (Slope01 Platinum I
  1,187 RP, Trick placement 2 / 5, Zephyr's lobby matches in placement, the Trick ladder empty, the ladder's order
  Slope01, Slope02, Slope03 from UR's fixture); E2E ProfileRankedTests (the same facts on the real hub, Zephyr's
  private lobby Jam as "Trick · Placement 2 / 5", the Trick ladder and its Preview season, the 301 with its query,
  sign-in on `/ranked` and `/ranked/trick`; axe at 1440 and 390 with snapshots).

### 6.14 WR: accounts and invites on the website (round WR, 2026-12-17)

The user (2026-12-17): let people make their account and type their invite code on the website, so a new tester can
download the launcher there (the download needs an account). Decided by the coordinator (the user may overrule):
Discord stays the only sign-in (D1); the hub does the work (D-WEB1).

- **Discord's sign-in with no account** (`by-discord` says `none`: a new or deleted account) goes to **`/redeem`**
  (`RedeemPage`), no longer to "redeem in the game". The Discord id, its display name and the two-factor answer wait
  **on the server** for 10 minutes (`RedeemStore`, in memory, at most 2,000), found by a random ticket in the cookie
  `__Host-ssx3web-redeem` (HttpOnly, Secure, Lax, 10 min); never in a cookie's value or a page (the page shows the
  Discord display name, to its own rider). A new sign-in starts a new ticket; the old one goes.
- **The page** (plate "Your invite": "Redeem your invite" is too wide for the plate on a phone; the tab's title
  keeps it): "Create your account": the Discord name, then **Invite code** (any case, the dash optional:
  `XXXXX-XXXXX`) and **Rider name** (the game's rules: 3-12 of letters, digits, `-`, `_`), "Create account" and
  "Check name" (the hub's `/names/{name}`: free, or why not with 3 free names). Create checks the name first (a
  refused name tries no code), then `POST /i/v1/accounts/redeem`. Made: signed in (the same claims as a sign-in:
  `SiteAuth.PrincipalAsync`), both cookies gone, on to **`/get?welcome=1`** ("Welcome, NAME: your account is ready.
  Sign in to the game with the same Discord account."). The Discord id had an account meanwhile: signed in, on to
  `/get`. The hub's words for a wrong or used code, too many tries, a name refused; "Too many tries from your
  network" (the site's or the hub's per-address limit); "Accounts can't be made right now" (writes off); "Accounts
  can't be made on the website yet. Redeem your invite in the game's sign-in." (a hub from before WR: 404); a ban:
  `/signin/denied/banned`. No ticket: "Sign in with Discord first" (the three steps); an old one: "Your sign-in
  expired". Static SSR with a plain form (antiforgery), `Cache-Control: no-store`.
- **The invite link** `/redeem?code=XXXXX-XXXXX` (for the admin to hand out): the code goes into the cookie
  `__Host-ssx3web-invite` (DataProtection-encrypted, 30 min) and the answer is a 302 to `/redeem` at once, so the
  code is in no address, history or referrer; the form fills it after the sign-in. A query that isn't a code keeps
  nothing. Signed in: the link does nothing. The code is in no log (the site's or the hub's; checked by the e2e).
- **Limits:** the hub's (a Discord id: 5 wrong codes, then 10 minutes locked: `429 too_many_tries` with `until`; the
  device flow's per-address invite bucket, `--device-rate` a minute, alpha mode: `429 rate_limited`); the site's: 10
  submits per ticket (then a new sign-in), `Site:RedeemPerMinute` (10) per caller (an IPv6 caller by its /64), on top
  of the sign-in and page limits.
- **The hub** (HUB.md 34.1, 40.5): `POST /i/v1/accounts/redeem {discord_id, discord_username, invite, name, addr?}`,
  behind the secret and `--internal-writes`, X-Actor 0 (no account yet). The device flow's invite lookup and account
  creation are shared functions now (`invite_find`, `invite_refusal`, `account_invited`), the name the game's first
  `PUT /v1/me/name` (`name_verdict`, `name_take`): no second copy. Its reply: `{account, changed}`.
- **`/get` is public:** what you need (now: "An account: redeem your invite (a link to `/redeem`). The game signs
  in with the same Discord account."), then, signed out, "The download": "For testers with an account: sign in to
  download.", "Sign in with Discord" (back to `/get`) and "Have an invite? Sign in to redeem it" (`/redeem`). The
  build, its facts, the download and the guide stay signed-in only; `GET /get/download/{id}` still redirects to
  `/signin`. Not cached (the page reads the session). `robots.txt` (indexed): `Disallow: /get/` (not the page)
  and `/redeem`.
- **Elsewhere:** the header's links gain **Get SSX3+** (`/get`; on a phone the list wraps to a second line). The
  sign-in page: "New, with an invite? Sign in with Discord, then redeem it."; `/signin/denied/invite` (still
  reachable from an old link) points at `/redeem`. **Privacy** (17 December 2026): the invite is redeemed in the game
  or on this website, the same data either way; the two new cookies; an invite link's cookie is the one cookie set
  without signing in; the website holds the Discord id and name in memory for 10 minutes at most and passes the
  address to the game server, which counts it in memory only. No new stored data; web.db unchanged.
- **The contract:** `redeemAccount` (`RedeemBody`, `additionalProperties: false`; 200 `AccountChanged`, 400, 401,
  403, 409, 429); `Error.retry_ms`. Cases: a made-up code (400), an unknown field (400), the banned Discord id with no
  account (403), an id with an account (200, `changed` false); `Redeem_makes_an_account_by_the_hubs_rules` (a new
  invite in lower case with no dash: made, `name_set`, its note; used 409; a taken name 409 with the invite unspent;
  the site's client).
- **Tests:** the hub's self-test (internal: made, an existing account, used and unknown codes, the name rules, banned
  ids, 5 wrong tries and the lock's end, the per-address limit in alpha mode, malformed bodies, writes off, no code in
  the log; the device flow still redeems); components (`RedeemTests`: the code as typed, the store's time, tries and
  caller limit, the encrypted code, the client's body and actor 0, the page's states, each refusal's words and
  place, the link leaving the address,
  `/get` public and its welcome; the header's links); E2E (`RedeemTests` at 1440 and 390 with axe and snapshots: the
  link, Discord's sign-in back to the form with the code, a taken name, Check name, a made-up code, the code by hand,
  `/get?welcome=1` with the download, `/account`, no code in the logs; `/get` signed out; `AccountTests`' no-account
  and deleted rows now land on `/redeem`; `GetTests`: the page 200 signed out, the zip still a redirect).
- **Deploy (web/deploy/README.md, "Accounts on the website"):** **the hub release with the redeem call first** (or
  with it), writes on (`SSX3_INTERNAL_WRITES=1`, as since WB2); then the web release. A web release on an older hub:
  `/redeem`'s Create says "Accounts can't be made on the website yet" (the hub's 404) and a new tester must redeem in
  the game. No web.db or web.env change.

### 6.15 Freestyle and the divisions upward (round LM, 2026-12-17; RANKED.md 21)

- **Freestyle:** the second ladder is Freestyle (key `freestyle`, was `trick`): `ProfileText.Ladders`, its name,
  kind ("Jam and Showoff") and rule; the header, the cards, the seasons table, the ladder links, Recent races
  ("Freestyle · Placement 2 / 5"), the leaderboards' link ("Race and Freestyle ranks"). **`/ranked/freestyle`** is its
  page; **`/ranked/trick`** (0.9.0's) and **`/ranked/showoff`** (v2's) are 301s to it with their query
  (`SiteEndpoints.cs`). `HubSeasonRiders`, `HubSeasonPast` and `HubProfileRanked` read `freestyle`.
- **Divisions upward:** I the tier's first, III its best. `ProfileText.BadgeArt()` maps III to `-3.svg` as before; the
  art's files keep their names, their pictures swapped (`gold-3.svg` is Gold III, three pips; ART.md says so); a tier
  without a division is I. The gallery shows I, II, III in that order.
- **The contract:** `freestyle` in place of `trick` (RankedLadder's enum, ProfileSeason.riders, ProfileSeasonPast,
  ProfileRanked), the labels "Bronze I .. Diamond III", Champion's gate on Diamond III, the ladder path's words.
- **Tests:** ProfileTests, ProfileJson, ContractTests and ProfileRankedTests in the new names and numerals (the
  fixture's labels follow its RP: Slope01's 1,187 RP read Platinum III); the e2e checks both 301s.
- **Deploy:** web/deploy/README.md's round LM section (the hub's migration on its first open, then the web release).

### 6.16 Replay codes as built (round RP4, 2026-12-17; REPLAYS.md 7, 13, 15)

REPLAYS.md 9's RP4 on the website, with round RP2's hub (HUB.md 61). Labels only (memory ui-text-concise): a code
and Copy, nothing more. No download link (the game fetches the log itself), no "open in game" link yet.

- **The chip** (`Components/Site/ReplayCode.razor`, the words in `ReplayText.cs`): the hub's bare code (8 of A-Z and
  2-9 without I, L, O, 0, 1) shown in two groups, `4CN7-SPTU`, in a dark well of one width (so a column's buttons line
  up; one tap selects it all), then a small glass button "Copy" (the hub's secondary button, 32 px high; its name
  "Copy replay code 4CN7-SPTU"). A value that isn't a code, or none, draws nothing. **Copy** is `wwwroot/js/copy.js`:
  one click handler on the document (loaded once in App.razor, same origin: the CSP is unchanged; it serves static and
  interactive pages and Blazor's enhanced navigation alike), `navigator.clipboard.writeText`, then "Copied" (lime)
  for 2 s and the chip's hidden `aria-live="polite"` line says it for screen readers (not `role="status"`: a page's
  own notice stays its one status, as the e2e's status checks expect); where the clipboard is refused (a
  page that isn't secure) the code is selected for the browser's copy and the button says "Selected". The code is
  copied as shown (the game takes it in any case, with or without the dash).
- **Where:**
  - *The race page* (`/races/{run_key}`): "REPLAY 4CN7-SPTU Copy" under the result rows, above the build line;
    "Changed in 0.9.3" (a tag) when `replay_info` says the current release no longer plays it (the release check's
    verdict). None when the hub's `replay` is null: removed, expired, still saving, Free Ride (never recorded), or a
    hub before RP2. A race whose replay is still saving (`replay_info.state`) leaves its page out of the output cache
    (`SiteCache.DontStore`, beside WB7c's fault marker), so a stranger's copy doesn't miss the code for the policy's 24
    h; an expired code can stay on a stranger's cached page up to 24 h (the game answers "No replay with that code").
  - *The board page:* the podium cards (at the card's foot; on a phone its own row) and the table: a last column
    "Replay" (only when a row on the page has a code; an empty cell for a row without), under the name and the
    character line on a phone (the existing pattern: the column hidden, a second sub line shown). "Around you" too.
    A track page's few top rows and home's highlights show none (they link to the board).
  - *Profiles' recent races* (and the account page's "Your recent races", the same component): the chip after the
    row, outside its whole-row link (a button can't sit inside a link): `HubRow`'s new `After` part, on the row's glass
    beside the value, and under the row, aligned with the name, on a narrow list (the container below 640 px). A rider
    who hides their stats shows others no codes: the page reads no races for them (Q-RY4, the hub's `recent` is null
    too); the rider sees theirs. Records rows (bests) show none (the brief: recent matches).
- **The moderator** (`/admin/races/{run_key}`, a "Replay" panel under the race's facts, for anyone with races.view):
  the state chip (Ready, Saving, Removed), the code (with Copy when ready), size, the build it was made on, "Plays
  now" (Yes / "No: changed in 0.9.3 at race tick 1234" / Not checked), its expiry ("(a save keeps it)"), how many
  riders saved it, and a removal's day, actor (an account number or ops) and reason; "None." when the hub has none.
  With **runs.moderate** (the boards' moderators; its staff-page line now "... runs on the boards, and replays."):
  "Remove replay" or "Restore replay", the reason dialog, then `POST /i/v1/replays/{code}/remove|restore` through
  `AdminActions` (new `replays.remove` / `replays.restore`: not destructive, so no fresh sign-in; X-Actor, X-Reason
  and the request id as every write; the audit row's target `replay:CODE`, its detail the course, event and run key;
  the hub's mod_log keeps it as `replay CODE`), the toast ("Replay removed", "Replay restored"), the race read again,
  and the hub's cached pages evicted (the code leaves the public pages at once). There is no own-match guard: a replay
  is a whole match's and the race read names no accounts (TODO). `/admin/boards`' moderation log names a replay's
  entry "Removed replay J2SN-SGUB", with "-" for runs.
- **The client and models** (`Ssx3Web.Hub`): `Replay` on HubRace, HubRaceDetail (with `ReplayInfo`), HubRecordRow,
  HubBestRow, HubProfileRecent and HubModEntry (all optional: an older hub omits them); `HubReplayAdmin`,
  `HubReplayCheck`, `HubReplayReply`, `HubReplayChanged`; `GetReplayAsync(code)`, `ModerateReplayAsync(code, remove,
  write)`. The contract (RP2's) needed no change.
- **The gallery:** "Replay codes": the race page's line, with "Changed in", the chip and its Copied state, a recent
  race's row with the chip after it.
- **Tests:** components `ReplayTests` (40: the code's form and every refused value, the chip and its button and
  live line, the race page's code, "Changed in", none for removed / saving / no replay / not a code / an older hub,
  the cache flag while saving; the board's podium, column and phone line, no column without codes; profiles' recent
  races and the hidden rider to others and to themselves; the admin's panel in each state, Remove and Restore through
  the hub and the audit log and the cache, a refused write, no buttons without runs.moderate; the moderation log's
  replay entry; the client's read and write); the contract's `Client_reads_and_moderates_replays` (the fixture's
  codes on a race and its `replay_info`, the board's rows, a rider's races and bests, the profile's recent and none
  for a hidden rider; a remove and restore through the write hub, the mod log, a 404); e2e `ReplayTests` (the board's
  codes at 1440 and 390, Copy onto the clipboard with "Copied" and back, the record's race with the same code, the
  removed replay's race with none; Slope01's recent races, Nimbus hidden to others and shown to themselves; the root
  admin restores the fixture's removed replay (the public page shows J2SN-SGUB), removes it again (gone), the
  moderation log names both; axe at 1440 and 390 with snapshots).
- **Deploy:** web/deploy/README.md's RP4 section: the hub with RP2 first, or with it; no web.db or web.env change.

### 6.17 Enhanced navigation and the output cache: the "All leaderboards" loop (round WN, 2026-12-17)

**The report (2026-12-17):** on the live site, sometimes, a board page's link back to the leaderboards froze the
page; the address bar flipped very fast between the URL with and without a "?" at the end, and after a refresh the
site sometimes answered with its rate limit's page.

**The cause:** two of the framework's behaviours (.NET 11.0.1) meeting on our cached pages.
- *The output cache changes a header's case.* A cached page comes back with `blazor-enhanced-nav: Allow`; the page
  sent `allow`. The cache's entry formatter stores common header strings through a case-blind table, and the header
  name `Allow` is one of them. Only strangers' answers are cached (section 5's caches), so only a signed-out browser
  ever saw it.
- *blazor.web.js takes only "allow".* Any other value makes an enhanced navigation's answer read as a page that isn't
  Blazor's, and it falls back to a full load (`retryEnhancedNavAsFullPageLoad`): `history.replaceState(url + "?")`,
  then `location.replace(url)`. So every signed-out click to a cached page cost two requests (a fetch, then the full
  load of the same page) and lost enhanced navigation's smooth swap.
- *With a fragment, that fallback loops.* A board's "All leaderboards" goes to `leaderboards[?filters]#tile-<track>`
  (round WRP: the course's tile). The "?" is appended to the fragment (`#tile-x?`), so `location.replace(url)` is
  only a jump within the page, not a load; the jump's `popstate` finds the page's content still the board's and starts
  the enhanced navigation again: another cached answer, another fallback. The e2e fixture's public site made 755-853
  requests in 1.5 s (1,509 navigations: `#tile-x` and `#tile-x?`). On the box each turn costs a round trip, until the
  page limit (Site:RequestBurst 120, then 3 a second) answers 429; blazor.web.js shows an error answer instead of
  retrying, so the 429 page ends the loop. A cold cache never looped: the first, fresh answer says `allow`.

**The fix (ours, in `SiteCache.cs`):** the pages' policy restores `allow` on a cache hit (`PagePolicy.
ServeFromCacheAsync` registers an OnStarting callback; any other header is untouched). Every cached page is one fetch
again by enhanced navigation, the back link keeps it, and its fragment lands on the tile (blazor.web.js scrolls to it
after the swap).

**The same shape, checked:** the board's "All leaderboards" is the site's only link to another page with a fragment
(the profile's `account#profile` is for the signed-in owner, and the account page is never cached). Home's and the
menu's "Leaderboards", a race's "Its board" and "More on", the pager, chips and tiles have no fragment: they took the
double load, never a loop; now one fetch. The canonical redirects (a rider's name in another case, `/ranked/race`)
answer 302 with `allow` as the framework's; the fetch follows it and lands on a cached page, the same double load
before and one fetch now.

**Left latent (the framework's):** blazor.web.js's fallback still loops on any link with a fragment if something
else trips it: a redirect to another origin, a 200 without the header, an answer that isn't HTML. None of the site's
pages do after the fix, and the e2e tests below keep the header's exact words on eight cached pages and the back
link at one request. If one ever must, `data-enhance-nav="false"` on fragment links is the switch (a full load and the
browser's own jump). A storm is bounded by the page limit, not cut short in the browser: that would mean patching
blazor.web.js (TODO: drop the restore when a .NET patch keeps the case; the test stays).

**Tests:** e2e `NavigationTests` (12, the public site): the back link with no filters, with Peak and Event (both
with the fragment) and from another game (none), three rounds each (the first may fill the index's entry, the later
ones hit it), each one fetch, no fallback warning, the URL right and the tile in view; the site menu to a cached
`/leaderboards` by one fetch; the exact `allow` on the plain and the enhanced (cached) answers of home,
`/leaderboards`, `/leaderboards?peak=2`, a board, `/tracks`, `/ranked`, `/news` and a legal page. Every one failed
before the fix (the loop's rounds 2: 755 and 853 requests; the others a fetch and a document, or `Allow`).

**Deploy:** a web release; no web.env, web.db or hub change.

---

### 6.18 The track pages removed; Race and Freestyle on two-board courses (round WT, 2026-12-17)

**The asks (the user, 2026-12-17):** remove `/tracks`: a leftover of the proof of concept, with the placeholder art
and a weaker copy of the records that `/leaderboards` covers. Then, from a screenshot of
`/leaderboards?type=backcountry`: a backcountry course's trick board is captioned "Backcountry" on its tile, and
should read Freestyle, as the game's two main modes are Race and Freestyle.

**What went (fork, web/ only):** `/tracks` and `/tracks/{track}` / `/tracks/{game}/{track}` (TracksPage, TrackPage),
the track card (`Components/Hub/TrackCard.razor`, its gallery section and CSS: only `/tracks` used it), the pages'
CSS, the output cache's tracks policy, `TrackText.Page` (four overloads), `TypeNames` and `SiteTrack.Earlier`, the
leaderboards' "All tracks", the board page's "The track: X", the race page's "More on X". Kept: the slugs, the art in
`wwwroot/art/tracks/` (TrackShot's picture when the box has no shot, so the leaderboards, the board page, home and
profiles still use it; ART.md's generic.svg line says so now) and `TrackText.Tracks` (the leaderboards' courses).

**Where things lead now:**
- *Old addresses, for good:* `/tracks` is a 301 to `/leaderboards`; `/tracks/{track}` and `/tracks/{game}/{track}`
  301 to the course's tile (`leaderboards#tile-ssx3-snow-jam`, `leaderboards?game=tricky#tile-tricky-garibaldi`);
  an address that isn't a course (not a slug, an SSX 3 slug outside its 20 courses, a segment that isn't `tricky` /
  `ssx-2000` / `custom`) goes to `/leaderboards` (SiteEndpoints, `TrackText.OldAddress`). Static: no hub call and no
  sign-in, so it answers the same to anyone and costs nothing to keep; a pack slug that names no course lands on its
  game's view (no hub call to tell).
- *A profile's course* opens its tile on the leaderboards (its game's view); its best still opens the board.
- *A race* links "Its board" (any race on the boards; a pack race from an older hub too).
- *Earlier versions' boards* (a changed pack track starts new boards; the leaderboards list current ones only): a
  current board's page has an "Earlier versions" line under the Season chips, the same chips' look, one link per
  earlier board of the course (same game and title), the newest version first, labelled by mode ("Race",
  "Freestyle"; "Race · v2" when there are several versions, numbered oldest 1). The links keep the page's filters
  and epoch. An earlier board's own page keeps its notice and its switch. The leaderboards' note: "A changed track
  starts new boards; its board's page links the earlier ones."

**Race and Freestyle:** where a course's boards stand side by side, the site names them by mode, not the hub's
event name (`BoardText.Mode`: the timed board "Race", the scored one "Freestyle"): a two-board tile's captions
(backcountry, marathon, a Track Packs course's Race and Slopestyle), the board page's switch, the Earlier versions
chips. Beside its course elsewhere, a backcountry or marathon course's trick board (`bcjam`, `peakjam`, which the
hub's EVENT_NAMES call "Backcountry" and "Marathon": the game's titles use them, unchanged) reads "Freestyle"
(`BoardText.EventName`): the index's hero and latest records, home's board tiles, the board page's heading, the
profile's courses and favourite (`ProfileText.EventName`), and a backcountry trick board's name ("Happiness -
Freestyle": the board page's title and table caption, a profile's records and featured record; `BoardText.Name`).
The course's type stays its own label (the tile's type line, the Event chips: Backcountry, Marathon, Big Air ...).
Other boards keep the hub's names (Big Air, Slopestyle, Marathon Race; "Peak 1 Jam"). The admin panel keeps the
hub's words.

**Tests:** the component tests drop the pages' (TracksTests and PackTracksTests keep slugs, the catalogue, the
leaderboards) and add the old addresses (a theory over SSX 3, pack, unknown and malformed addresses), the profile's
tile links, the race's board link, the Earlier versions line (a current pack board, none on an earlier board or a
course without earlier versions; newest first, numbered with several) and the captions (a backcountry and a
marathon tile, the hero, latest records, a pack tile, the switch, `Name` / `EventName`). The e2e: the 301s on the
private and public sites signed out; `/tracks/snow-jam` lands on its tile; a profile's course opens its tile; a
race's board link; axe at 1440 and 390 on `/leaderboards?type=backcountry` and a race page (snapshots
`lb-backcountry-*`, `race-*`); the cache and load tests use other pages. No hub change.

### 6.19 "Event", not "race": the site's words and the event pages' address (round WE, 2026-12-17)

**The rule (the user, 2026-12-17):** the game's two modes are Race and Freestyle; Jam and Showoff are formats;
Slopestyle, Big Air, Super Pipe, Backcountry and Marathon are course types. The general word for a match of any kind
is "event", never "race": a race is only the Race mode (a Jam is never a race).

**The words (fork, web/ only):** every player-visible string where "race" meant an event of any kind now says
"event": the event page's plate and title ("Event"), its notices ("This event was ended early", "The server stopped
during this event", "called off", "couldn't start"), "couldn't be read"; home's "Your last event", "No events yet.
Ride online from the game's Online menu", the server-down note (events may still be running), the PC features'
"Online events"; a profile's "Recent events" (and "Zephyr's events, newest first" for screen readers), the totals'
"Events", "First event", "Last event", the courses' "Events" column and its "Most events" order, "Only you see your
totals, courses and recent events"; the account's "Your events", "Your recent events" and the Hide my stats help
(event results still list every rider who took part); the board rows', podium's, best's and featured record's value
links ("1:53.33: the event"), the board hero's "The record's event"; the status page's "Events" count, "sign in and
ride" and its server-down note; the privacy page (event results, each event's XP, first and last event, recent
events, riders in an event with you, what friends see: in a lobby, in an event or in Free Ride; searches and events);
the admin panel
(the menu's "Events", "Events under way", "Recorded events", "Older events", "No events match.", "End all events",
"End every event?", "End event 212?", "Event 7 ended", "1 event ended", "No events right now.", the live table's
"Id" column, a live event's state "Riding", an account's "In an event", the permissions "View events" / "End
events", the audit filter's "Events", "Their events", "(rode as X)", "at tick N" for a replay's change); the dev
gallery's samples. **Kept:** "Race" where it names the mode (the Race ladder and its "Every race" / "Rated: every
race with 2 or more human riders", the Race board, an event named "Race", "Race · 3 riders", "Marathon Race", the
two-board captions), and every identifier, CSS class, `data-test`, JSON field, permission key (`races.view`,
`races.end`), audit target (`race:7`), the hub's API (`/i/v1/races`) and log lines: no contract change.

**The addresses:** an event's page is `/events/{run_key}` (`RaceResult.Page`, so every link moved with it: profiles'
recent events and featured records, boards' rows, podium and bests, home's last event, the admin's "The public result
page"); the admin's are `/admin/events` and `/admin/events/{run_key}` (the menu, an account's "Their events", the
boards' moderation rows, "All events"). The old addresses are 301s, their query kept (`?view=times`,
`?account=1001`): `/races/{run_key}` to `/events/{run_key}`, `/admin/races` to `/admin/events`,
`/admin/races/{run_key}` to `/admin/events/{run_key}` (SiteEndpoints; static, no hub call and no sign-in first: the
event page asks for a sign-in itself on the private site, the admin pages check staff access). Nothing outside the
website links to `/races/` (the game, the hub and the launcher: only the hub's own API paths, `/v1/races/...` and
`/i/v1/races/...`, which stay).

**Tests:** the component and e2e tests' expected words and addresses; a component test of the event page (its plate,
an ended event's notice, no notice says "race", the Gaps / Times tabs under `events/`); an e2e test of the 301s
(signed out on the private and public sites, query and escaping kept, the admin's too) and of an old link landing a
signed-in rider on the event's Times view. The game's own words (the hub's menus, the hub's messages) are listed in
notes/TODO.md (private notes) for a later sweep.

### 6.20 The achievements (round ACWEB, 2027-01-01; HUB.md 96, 97)

- **The list** is generated: `tools/online/gen_achievements.py` writes the game's table and the site's
  (`Components/Site/AchievementList.g.cs`) from the hub's `achievements.json`; `--check` is in the contract tests and
  the hub's self-test. `AchievementText.cs` has the rules: order, groups, numbers, pictures.
- **Pages:** `/achievements` (everyone, signed out too; each step's sign, goal, rewards and XP; "Coming later" on what
  can't be earned yet); `/riders/{name}/achievements` (`?group=`; cached 2 min by group). The profile has the 100 %
  bar, a Track Packs game's bar only with a step done in it (the hub doesn't say who has a pack), the chosen ones,
  Last Chair's crest, and on the rider's own the three nearest and the last ten XP gains.
- **Worn:** nameplate (the profile's head panel), banner, frame, title and mark on the profile; the mark after the name
  on boards, podiums, ladders, career boards, the index and event results (`RiderMark`), from a row's `look`.
- **Hidden stats:** the hub sends the done ones only, without dates; the page says "Done".
- **An older hub** sends no `achievements` or `look`: the parts are absent and the rider's page is a 404.
- **From the hub** (landed with it; optional in the contract, an older hub omits them): `look` in the rows of boards, ladders, career
  boards and races (empty for a deleted rider), and `achievements` (the list's `set`) in `/i/v1/status`, which shows the menu's
  "Achievements". Not in an export, the admin's run reads or a profile's best runs: the contract tests caught it there.
- **Cache-Control:** a request that renewed the session got the cookie handler's "no-cache,no-store" in place of the
  site's `no-store`: nothing was ever cacheable, but the two disagreed. `UsePrivateNoStore` now stands before the
  authentication, so it has the last word, and every signed-in page is `no-store`.
- **Tests:** AchievementPageTests (components), AchievementTests (contract), AchievementsTests (e2e, on a hub of its
  own with `tests/Shared/seed_achievements.py`).

## 7. Security, privacy and operations

**Target:** OWASP ASVS 4.0 level 2. Keep a checklist in `ssx3/web/SECURITY.md` and walk it before WB7.

**Auth and sessions:**
- The settings in section 3.6.
- No JWTs in the browser.
- Data Protection keys are persisted to `/srv/ssx3/web/data/keys` (0700), not encrypted at rest (Q-WEB10: file
  permissions for the alpha).
- Sign-in attempts are rate-limited per IP: ASP.NET Core's rate limiter, fixed window.
  - *As built (WB7c, ASVS V11.1.4):* pages, the account endpoints and the download are limited too: a token bucket
    per address (120 at once, then 3 a second; `Site:RequestBurst`, `Site:RequestsPerSecond`), in memory only, the
    address from Caddy's `X-Forwarded-For`; static files aren't counted. A refused request gets 429 and the status
    page ("Too many requests"). HSTS gained `includeSubDomains` (V14.4.5). The ASVS level 1 walk-through is the
    fork's `web/ASVS.md` (88 met, 37 not applicable, 1 partly, 2 gaps: staff 2FA, the user's call; consent at the
    game's first sign-in, the game side). WEB.md 10's `/security-review` ran on WB7's changes (a separate reviewer,
    2026-12-11): no high or medium findings. Fixed in WB7c: an IPv6 caller counts by its /64 (both limits); a page
    that says the hub didn't answer is never cached (every page's header shows the hub's status, so during a hub
    outage nothing is stored); the deletion Close dialog says the rider sees the reason in their data download.
  - *The load test (WB7c, 2026-12-11):* `LoadTests` (explicit only, `-explicit only`; writes
    `TestResults/load-report.txt`) on the dev PC (32 threads), the published site with the hub stub, 15 s a phase, 0
    errors in each: strangers on the public site from the output cache, 32 at once: about 128,000 requests a second,
    p99 1.1 ms; strangers with nothing cached (every page asks the hub stub), 16 at once: about 920 a second, p99 22
    ms; a signed-in rider on the public site (no cache, the session checked in web.db each request), 8 at once: about
    280 a second, p99 79 ms. Not run on the box: it shares the hub and races, and its page limit (3 a second per
    address) would refuse one machine's load. The alpha's few dozen riders are far below any of these.

**CSRF:**
- The .NET 11 default (fetch metadata) stays on, with Blazor's form antiforgery.
- No state-changing GETs.

**Headers (from the app):**
- CSP: `default-src 'self'; script-src 'self'` (plus Blazor's nonce or hash if .NET 11 still needs one; .NET 11
  improved strict-CSP support, so verify), `style-src 'self'`, `img-src 'self' data:`, `font-src 'self'`,
  `connect-src 'self'`, `form-action 'self' https://discord.com`, `frame-ancestors 'none'`, `base-uri 'none'`.
  - **As built (WB0):** no nonce or hash is needed. Blazor's `<ImportMap />` is left out (it renders an inline
    script). `base-uri 'self'`, because `<BasePath />` renders `<base href="/">`. `object-src 'none'` added. Blazor
    sends its own `frame-ancestors` header with compressed WebSockets: `Program.cs` sets it to `'none'` too
    (`ContentSecurityFrameAncestorsPolicy`), so the two policies agree. `style-src 'self'` blocks `style`
    attributes, so components style through classes only.
- `Referrer-Policy: no-referrer`.
- `X-Content-Type-Options: nosniff`.
- `Permissions-Policy` locked down.
- `Cross-Origin-Opener-Policy: same-origin`.
- **No third-party requests**: no CDNs, analytics or fonts.

**Input:**
- Typed models with validation.
- Markdown (news) is rendered with Markdig and then an allow-list HTML sanitizer.
- Rider names are rendered as text only.

**Authorization:**
- Policies per action (`Moderator`, `Admin`, `AccountOwner`), checked on the server for every call. Hiding a button
  is not a check.
- The hub checks the bearer secret and logs `X-Actor`.

**Secrets:**
- Discord's client secret and the internal-API bearer come through systemd credentials. They are never in env vars,
  never in the image, never in logs.
  - **As built (WB1, section 3.6):** not systemd credentials: like the hub, the site reads them once from its
    standard input (`StandardInput=file:/etc/ssx3/discord.env`, `docker run -i`; `Hub:SecretSource=stdin`). Only
    `SSX3_INTERNAL_SECRET` is kept in WB1. Checked on a development machine: in no log, not in the environment.
- `/proc/1/environ` holds nothing secret (the lesson from TODO.md (private notes)'s AH item).

**Privacy:**
- Public pages show rider names only.
- The Discord id and name are shown only to admins.
- No IPs in the web's logs; Caddy has no access log.
- Logs are kept 14 days (journald cap).
- Data export and deletion (section 5).
- A privacy policy listing exactly what ALPHA.md (private notes) 6.9 lists, plus web.db's tables.
- The 13+ age line in the terms.
- No cookies besides the session cookie and the antiforgery cookie, so no consent banner is needed. Say so in the policy.

**Supply chain:**
- Central package management (`Directory.Packages.props`) and lock files.
- Pinned image digests.
- A Dependabot / `dotnet list package --vulnerable` check in CI.
- `<TreatWarningsAsErrors>`, nullable enabled, the .NET analyzers plus the new Blazor analyzers.

**Observability:**
- OpenTelemetry (traces, metrics, logs) to the Aspire dashboard in development.
- On the box: journald (structured), and a `/healthz` on loopback that checks web.db and the internal socket.
  `ssx3-ops status` shows it.
- No third-party telemetry.

**Ops runbook:**
- Add OPS.md (private notes) section "web": install, release, rollback, roles, backup and restore, the site mode switch, and what to
  do when the hub is down. The site shows "Unreachable" and its static pages still work.
- The kill switch is unchanged. `cut` also switches Caddy to the placeholder, which takes the site down too. That's
  intended.

**Threat notes:**
- **Race servers (P12)** must not reach `internal.sock`: separate uids plus the bearer read from stdin (D-WEB9).
  The internal API ships **read-only**. LB2: every write is `403 writes_off` without `--internal-writes`. Since P12,
  start-hub passes it only when hub.env sets `SSX3_INTERNAL_WRITES=1`, and that stays off until the user and the web
  turn it on (WB2). *The user said yes on 2026-12-11; it comes on with WB2's deploy.*
  - **P12 landed (2026-12-10, fork cabc3934..dace4496; OPS.md (private notes) 15, ALPHA.md (private notes) P12):** each race server runs under a
    Landlock ruleset, from the hub's next release on. The box's `sandbox_check` passed: kernel 6.1, Landlock ABI 2,
    Docker 29's seccomp allows it. The race servers can no longer read state/ or crash/, trace the hub, or make or
    remove files in the socket's folder.
  - **Socket replacement (OPS.md (private notes) 14), closed by P12:** while race servers shared the hub's uid, one could remove
    `internal.sock` (its folder is the hub's) and bind its own. It would then **capture the bearer** and **answer the
    web as if it were the hub**, for example a false `by-discord` at sign-in. That is why P12 gates the web's sign-in
    (WB2) as well as the writes. P12 handles MAKE_SOCK and REMOVE_FILE and grants neither on `/web/sock`.
  - **Still open on 6.1, connect():** Landlock can't stop a connect() to a pathname socket before ABI 9
    (RESOLVE_UNIX). A race server can still reach `internal.sock`. The bearer stops it reading or writing, but it
    could hold the API's 16 connections, so the web's reads would wait: a denial of service only.
    **Agreed fix, before WB1 is on the box:** the hub's `--internal-uid UID` (hub.env `SSX3_WEB_UID`) checks the
    peer's uid with SO_PEERCRED right after accept, before a thread starts or the connection counts toward the 16.
    Any other uid is closed at once, with a rate-limited log line. The bearer stays as the second check, and with
    the option absent the check is off, so CI's fixture command is unchanged. (P12 already does this for the
    admin socket: `--admin-uid 0`.)
  - Until P12 is live on the box, a taken-over race server could make the public read-only pages show forged data.
    That is accepted for the friends-only alpha.
- **A stolen admin cookie** is limited by the 1-hour idle timeout, step-up for destructive actions, the audit log, and
  root being able to `ssx3-ops web role revoke`.
- **Enumeration:** `/riders/{name}` reveals only what is public anyway. `by-discord` is internal only.

---

## 8. Quality bar

**Tests:**
- xUnit for services.
- bUnit for components: each Hub component renders its states.
- Contract tests: the web's internal-API client against `hub_stub.py` running for real (Python is already in the dev
  container), and the hub's self-test against the same OpenAPI file.
- Playwright end-to-end tests:
  - web sign-in through `fake_discord.py`;
  - rename with the async check;
  - an admin ban that a second browser sees take effect;
  - invite create;
  - maintenance on and off;
  - a board page's paging by URL.
- axe-core accessibility checks inside Playwright on every page.
- Visual snapshots of the component gallery (below).
- **As built (WB0):** xUnit v3 on Microsoft.Testing.Platform (the .NET 10+ SDK no longer runs VSTest through
  `dotnet test`; global.json names the runner). bUnit 2.x needs a `RendererInfo` set in tests. The browser tests run
  axe (WCAG 2.2 AA tags plus best practice) at 1440 and 390 px, fail on any console error (a CSP violation is one),
  on sideways scrolling, and on any text on the orange focus box that isn't white (axe can't measure text on a
  gradient). The analyzer BL0016 (JS interop inside try/catch) is on.

**A component gallery:** `/dev/gallery`, Development only, renders every Hub component in every state. It is this
doc's section 6 made live, the first thing built in WB0, and the user's review surface for the look.

**Performance budgets** (public pages, mid-range phone over 4G):
- LCP under 2.0 s.
- Under 60 KB of JavaScript: just blazor.web.js for enhanced navigation and forms. No WebAssembly download.
- Under 150 KB of fonts.
- A board page's server time under 50 ms when cached and under 300 ms when not.

**Load:** a quick k6 or bombardier run against a board page and the status page on the box, and
`ssx3-ops pauses` during it. The web must not starve race servers: give the web container fewer CPU shares than the
hub (`--cpu-shares 256`).

**Code conventions:**
- Lines up to 120 characters, ASCII.
- XML doc comments on public types.
- Comments cite the round and this doc's section ("round WB3: ... (WEB.md 3.6)"), like the rest of the fork.

---

## 9. Repository layout (in the fork, public)

```
ssx3/web/
  README.md                      how to build, run, test (no hostnames)
  SECURITY.md                    the ASVS L2 checklist and threat notes
  build.sh                       the pinned SDK (version + sha512, into DEPS; Q-WEB1, 3.10)
  ART.md                         every served asset and its origin (a test enforces it: section 13)
  tools/fonts.sh                 the fonts, rebuilt from pinned google/fonts files
  Directory.Packages.props, global.json, .editorconfig, NuGet lock files
  contracts/internal-api.json    the hub <-> web contract (OpenAPI 3.1, JSON)
  src/
    Ssx3Web/                     the Blazor Web App (pages, Components/Hub/, wwwroot/css|fonts|art)
    Ssx3Web.Hub/                 the internal-API client (Unix socket HttpClient, typed models, caching)
    Ssx3Web/Data/                web.db (staff, audit; later news, deletion requests) + SQL migrations
    Ssx3Web.Cli/                 `role grant/revoke`, `migrate`, used by ssx3-ops
    Ssx3Web.AppHost/             Aspire, dev only (hub_stub.py + fake_discord.py + web)
    Ssx3Web.ServiceDefaults/
  tests/  Ssx3Web.Tests/  Ssx3Web.Components.Tests/  Ssx3Web.E2E/ (Playwright)
  deploy/ Dockerfile, ssx3-web.service, web.caddy, web.env.example (placeholders only)
ssx3/tools/online/               hub-side changes H1-H6 (hub_stub.py, hub_admin.py, vps/ssx3-ops)
docs/online/WEB.md              this doc (workspace); published to the fork as docs/online/WEB.md
```

`web.env.example` uses `example.invalid` as the domain and placeholder ids, never real values.

---

## 10. Milestones

Each round lands with its tests green, the notes updated, and (from WB1 on) a release on the box the user can look at.

| Round | What | Done when |
|---|---|---|
| **WB0** (landed 2026-12-10) | The user's Q-WEB answers. The toolchain (Q-WEB1). The solution skeleton, CI, tokens.css and the fonts; the component gallery with every Hub component | The gallery renders and passes axe (done). The user approves the look (done: approved 2026-12-10) |
| **WB1** (done 2026-12-11: fork b1d92ac0 WB1a, 91053257 WB1b, b4d46e2a WB1c; live on the box with 0.6.0) | The web's client for H2 (built by LB2: HUB.md 40), read-only, and `web/contracts/internal-api.json` with contract tests against the real hub on LB2's fixture. The web shell (frame, plate, footer, legal stubs), `/` and `/status`. The deploy: container, unit, `ssx3-ops web ...`, the `web` site mode | `/status` on the box shows live counts. `site hub` rolls back. The memory use is measured |
| **WB2** (built and live 2026-12-11: fork ce3201b4 + fix 0c3b7c27 (a pre-LB2 device's null `created_at`), release web-20261211-0c3b7c27, the hub's writes on; OPS.md (private notes) 16) | P12 live on the box first (live: 0.6.0 includes it) (built 2026-12-10; a replaced socket could answer sign-in falsely: section 7's threat notes). Built: Discord sign-in with PKCE, the `__Host-` session re-checked with the hub every 5 minutes, `/account` with rename (the hub's check first), one device at a time, the export, sign out; the root admin from the box's web.env; a signed-in user's responses `no-store`; sign-in rate-limited. Signing out every device at once, my races (WB4) and deletion (Q-WEB8, WB7) wait. Its rename and device sign-out are writes, so hub.env's `SSX3_INTERNAL_WRITES=1` comes on with it (the user's decision). Web sign-in (the second redirect URI registered by the user), the session, `/account` (rename with the async check, devices, export) | A tester signs in on the web. Rename and sign-out-device work. A ban on the hub ends the web session within 5 minutes |
| **WB3** (WB3a: web.db, staff and permissions, the audit log, step-up, `/admin` dashboard, `/admin/staff`, `/admin/audit`; WB3b: accounts and invites; WB3c: races and crashes. WB3a built 2026-12-11: fork 1848c6a5, race248; maintenance on and off from the dashboard, through `AdminActions`, audited on both sides; live on the box 18:32 UTC, release web-20261211-1848c6a5, backup fix b02df822, race250. WB3b built 2026-12-11, fork 02ded625, race251: accounts, an account's page, invites, the staff guard; live 19:47 UTC, release web-20261211-02ded625. WB3c built 2026-12-11, fork 11a97927, race252: End on live races, races and a race's result, crash reports; live 20:05 UTC, release web-20261211-11a97927) | H2's admin write verbs (built by LB2; P12 fixed in WB2). web.db roles and audit. Admin: dashboard, accounts, invites, maintenance, live races, crashes, roles, audit. Step-up | Every `ssx3-ops admin` verb the user uses day to day works from the web, audited on both sides. Levels 2-3 stay SSH-only |
| **WB4** (built 2026-12-11: fork 20bc05b6, race254) | H1 results.db (built by LB1, live since 0.5.1). `/races/{run_key}`, recent races on profiles and in admin | A race on the box appears on the web after it ends and survives a hub restart |
| **WB5** (built 2026-12-11: WB5a boards and WB5c moderation, fork 30ce8388, 5d8853f4, race254; WB5b tracks, fork e9572347, race256) | After Q-LB1..6: boards and runs (LEADERBOARDS L1 ranking), `/leaderboards`, boards, track pages, moderation | Boards match the server's results. A removed run disappears publicly and is audited |
| **WB6** (built 2026-12-11: WB6a news, fork 1e0b6e9c, race257; WB6b `/get`, fork 86516186, race258) | News and patch notes (admin editor). `/get` for testers (if Q-WEB7) | A post published in admin appears on `/news`, with its cache evicted |
| **WB7** (WB7a deletion requests built 2026-12-11: fork 3605215a, race260; WB7b public switches and cache: a1ab0276, race261; WB7c sign-out on the server, page limit, ASVS walk-through, security review, load test: 83a759de, race262; left: Q-WEB14, Q-WEB15, the switches) | Going public (Q-WEB2, Q-LB6): legal pages final, deletion flow, ASVS walk-through, `/security-review`, load test, drop `noindex` | The user flips `Site__Public` |
| **WB8** (built 2026-12-12: fork 265d69c4, race269; live 16:50 UTC, release web-20261212-265d69c4) | Track Packs on the site, with the hub's 0.7.0 (round TO): `/tracks/{game}/{slug}`, the games' tabs, earlier conversions' boards, races by board | The pack courses show on `/tracks` and `/leaderboards` once the box's hub is 0.7.0 |
| **WB9** (built and live 2026-12-12: fork a2cdf7e3, race274; release web-20261212-a2cdf7e3) | Q-WEB14 (the legal pages name the operator and a contact, from web.env, never in git), Q-WEB15 (staff need Discord two-factor), `WEB_PUBLIC=true` | Anyone reads the tracks, boards, races and profiles; search engines stay out until the user says |
| **LW** (built 2026-12-14, not deployed: with 0.8.0; section 14) | The website's part of the SSX3+ launcher (launcher/DESIGN.md 2.4, 2.8): `/link`, the launcher's endpoints, keyed update downloads, Linked PCs, downloads-add / downloads-use with the signed envelope | The link flow, the keys' checks and the envelope's switch pass their tests; deployed with the release that ships the launcher |
| **PNV** (built 2026-12-16, not deployed) | The patch-notes Version picker and every other use of the release list: the built-in tools/pc/RELEASES merged at request time with the box's downloads folder (section 5, "News as built") | A game release added with `downloads-add` shows in `/admin/news`'s picker and on `/news?kind=patch` without a website rebuild (component and e2e tests) |
| **R4** (with S4; built 2026-12-16, not deployed: with 0.9.0; section 6.12) | RANKED.md 6.5 and SOCIAL.md 8: the profile's new parts, `/ranked`, Hide my stats through the hub, the one-off prefs import as a deployment step, the privacy page, the export's `social` in the contract | Component and e2e tests for every state, axe clean at 1440 and 390; the deploy README's import step |
| **URW** (built 2026-12-16, not deployed: with 0.9.0 and round UR's hub; section 6.13) | RANKED.md 19 (v3): the Race and Trick ladders (`/ranked/trick`, `/ranked/showoff` a 301), every rated match's points on the profile, no level gate, the privacy page's rating and Show ranks | Component, contract and e2e tests on UR's hub, axe clean at 1440 and 390 |
| **LM** (built 2026-12-17, not deployed; section 6.15) | RANKED.md 21: the Freestyle ladder (`/ranked/freestyle`, `/ranked/trick` and `/ranked/showoff` 301s), the divisions upward (the badges' pictures 1 and 3 swapped) | Component, contract and e2e tests on the hub; `web/build.sh ci` |
| Later | Wiki / modding docs and a mod registry (roadmap 11). Replays (LEADERBOARDS L4 input logs). Friends on the site (SOCIAL.md 8: not in 0.9.0). An **admin assistant** with the Blazor AI components + AG-UI: approval-required tools over the internal API ("ban X?" needs a click), only once those packages are stable | Each needs its own design round |

---

## 11. Decisions this doc makes (D-WEB)

| # | Decision |
|---|---|
| D-WEB1 | One writer per piece of data. The hub owns all game and account data; the web reaches it only through the internal API |
| D-WEB2 | The site is a separate process and container, not part of hub_stub.py |
| D-WEB3 | ASP.NET Core + Blazor on .NET 11, SQLite for web.db (Microsoft.Data.Sqlite since WB3, 3.7), no WebAssembly in v1 |
| D-WEB4 | Public pages are static SSR (cached); the admin panel is Interactive Server |
| D-WEB5 | The web's own Discord sign-in and cookie session. It creates no accounts and issues no game tokens |
| D-WEB6 | Same VPS, same domain (ALPHA.md (private notes) D10), its own uid, container and release line, loopback only behind Caddy |
| D-WEB7 | The web gets kill switch level 1 only. Stop, cut, releases and restore stay root-only over SSH |
| D-WEB8 | No disc data or EA art on the site. Audiowide and Saira (OFL), original SVG art, the hub's numbers |
| D-WEB9 | The internal API is on a Unix socket, with a bearer read on stdin. It stays read-only until P12 is fixed. *P12 built 2026-12-10; writes come on with WB2 (hub.env `SSX3_INTERNAL_WRITES=1`); the peer-uid check before WB1 is on the box* |

---

## 12. Questions for the user (Q-WEB)

| # | Question | Suggested |
|---|---|---|
| Q-WEB1 | Toolchain: how do we build .NET without installing on the main PC? | **Answered (2026-12-10): the suggestion.** Built without a container (no Docker in the distro): the SDK pinned by sha512 into DEPS (3.10) |
| Q-WEB2 | When does the site go public (index, no sign-in wall)? This is also Q-LB6 (rider names on a public site) | **Answered (2026-12-10, relayed by the game session): the boards are public during the alpha**, with no sign-in to view them; rows show rider names only. Search indexing (dropping `noindex`) stays with WB7 |
| Q-WEB3 | Register `https://<domain>/signin-discord` as a second redirect URI in the existing Discord app? (You do this in Discord's developer portal) | **Answered (2026-12-11): registered** in the same Discord application, on the site's own name (since the domain move). To check at WB2's first sign-in: the registered path is exactly `/signin-discord` |
| Q-WEB4 | A GitHub Actions workflow in the public fork for `web/**`? | **Answered (2026-12-10): yes** (`.github/workflows/web.yml`) |
| Q-WEB5 | The site's name and header text: "SSX 3 Online"? (the game's sign-in says "Sign in to SSX 3 Online"). "SSX" is EA's trademark | **Answered (2026-12-10): the suggestion**: "SSX 3 Online" as plain text, the not-affiliated footer, no logo art. *Superseded (the user, 2026-12-14): the name SSX3+ with its badge, logo option B (6.11, round WHB)* |
| Q-WEB6 | Who gets roles at the start? | **Answered (2026-12-11):** the user alone, as the **root admin**, fixed by Discord id in the box's configuration (`/etc/ssx3/web.env`; never in git or the notes): always an admin, and the web can't demote or remove them. The root admin sets other users' roles and permissions in the admin panel (`/admin/roles`, WB3). This replaces the `ssx3-ops web role grant` bootstrap (3.7) |
| Q-WEB7 | Should `/get` serve the clean exe zip to signed-in testers, replacing `/alpha/`'s per-tester basic-auth (D3)? | **Answered (2026-12-11): yes** (WB6). `/alpha/` stays until then |
| Q-WEB8 | Account deletion: self-serve or admin-executed? And when an account is deleted, its races (other riders' results) are kept and anonymized? | **Answered in part (2026-12-10, relayed by the game session):** a deleted account's runs stay on the boards as "Deleted rider". Removing records and deleting an account are separate: the admin panel moderates records on their own (remove or restore one run; all of an account's runs on one board or on every board; an action log), with no editing of values. Self-serve or admin-executed deletion: admin-executed during the alpha (as suggested; built in WB7a, 2026-12-11) |
| Q-WEB9 | Are a rider's recent races public on their profile, or only to themselves? | **Answered (2026-12-11): public**, with a privacy setting in `/account` to hide them (public by default; WB4). Built in WB4 (web.db `profile_prefs`) |
| Q-WEB10 | Encrypt the Data Protection keys at rest (a certificate on the box) or rely on file permissions? | **Answered (2026-12-11): the suggestion**: file permissions (0700, its own uid) for the alpha |
| Q-WEB11 | News: written in the admin panel (web.db), or Markdown files in the repo, published by release? | **Answered (2026-12-11): the admin panel** for news (WB6). Patch notes generated from `tools/pc/RELEASES` |
| Q-WEB12 | The UX1 prototype's HTML (original CSS/SVG) is only in your claude.ai artifact. Export it to `~/ssx-scratch-backup/ux1/online_hub.html` so the repo agent can read it? Then: copy its CSS into the repo, or keep it private? | Yes, export it before WB0. Copy its CSS tokens into `web/` (they're ours); leave the artifact private. (2026-12-10: a session with the claude-artifacts connector reads it directly, so the export is only needed for sessions without one). **Answered (2026-12-10): the suggestion** (tokens.css) |
| Q-WEB13 | The site's look: which of the four directions in section 6.0 (A Hub, B Whiteout, C Timing, D Trail Map), or which mix? | **Answered (2026-12-10): A, Hub** (the user's choice); section 6.0 |
| Q-WEB14 | The legal pages' final text (WB7): who the privacy page names as running the alpha (a Discord handle, or another name); how a rider reaches the team about their data (the alpha's Discord server, or an email address); whether it says which country the servers are in | **Answered (2026-12-12):** the user's public handle as the operator, and the same handle on Discord as the contact (no Discord server yet); no country given, so the pages state none. Both live in the box's web.env (`WEB_OPERATOR`, `WEB_CONTACT`), never in git (round WB9) |
| Q-WEB15 | Should the admin panel refuse staff whose Discord account has no two-factor sign-in (ASVS V4.3.1)? Discord's `identify` reply says (`mfa_enabled`); the root admin's own account would need it too | **Answered (2026-12-12): yes**, for every staff member and the root admin (round WB9) |

---

## 13. Risks

- **The hub is a prototype** (ALPHA.md (private notes) 9.2: "No Postgres or Nakama until the real backend"). The internal-API contract
  is the seam that lets a future backend replace hub_stub.py without the site changing. Keep the contract tests honest.
- **A .NET 11 feature is still preview, or named differently than presented.** Section 0, rule 3: verify, fall back
  to the .NET 10 way, and note it.
- **Memory on a 3.7 GB box shared with live races.** Measure in WB1. If it's tight, the site can move to a second
  small box later (the internal socket becomes mTLS over a private link: a new design round, not a hack).
- **Copyright drift:** someone adds a screenshot or "just the logo". The WB0 CI step fails the build on any image in
  `wwwroot` not listed in `web/ART.md` with its origin.

---

## 14. The SSX3+ launcher's download key and update channel (round LW, 2026-12-14)

Built in the fork's `web/` from launcher/DESIGN.md 2.4 (its eight items) and 2.8, with the signed envelope of
round L1c1 (launcher/RELEASE.md). Not deployed: it goes to the box with the release that ships the launcher (0.8.0),
in the order of web/deploy/README.md's last section (OPS.md (private notes) 16.1). The contract the launcher calls is DESIGN.md
2.4's "As built".

- **web.db 7** (`0007_download_links.sql`): `download_links` (the key's SHA-256, never the key; created, last used,
  ended and why; the day's counters) and `link_codes` (the link code's SHA-256, the user code, pending / approved /
  declined / linked, 10 minutes; rows deleted after an hour). `LinkStore` holds every rule: a code is decided once
  and links once; 90 days unused end a link; ended links are deleted after 30 days; at most 1,000 codes wait.
- **The launcher's endpoints** (`Downloads/LauncherEndpoints.cs`, under `/get/`): link start, token poll, unlink,
  the envelope, the two update zips. Their own rate-limit policy (`Site:LinkPerMinute`, 60 a minute per address);
  every use of a key checks the account through the internal read (`LinkedAccounts`, kept a minute): banned or gone
  ends all its links (401); a hub that doesn't answer is 503. Update downloads count in the downloads table as
  `/get`'s do (per account, by zip name; a resume isn't counted) and have a daily cap per key
  (`Site:UpdateDailyCap`, 20; resumes 10x). No new setting is needed (`Site:UpdateChannel` defaults to `alpha`).
- **The envelope** (`Downloads/UpdateChannel.cs`): read from the folder `downloads/current` names, at each request,
  with the launcher's own `ReleaseManifest.cs` compiled into the site as a linked file (referenced, not ported: one
  reader, held to the Python twin by the shared vectors, which the site's tests also run). The site checks form,
  canonical form, schema, paths and channel; the signature is checked on the box by `ssx3-ops web downloads-add`
  (tools/pc/release_manifest.py, openssl, the public keys install-web.sh puts in /usr/local/share/ssx3/). A zip is
  served only when the envelope in use names it and its size matches, so the old envelope or zip is never served
  after a switch. The envelope is `no-store` and never in the output cache.
- **Pages:** `/link` (signed in; the code from the launcher's link or typed; the rider's name, "It can only download
  SSX3+ releases.", Link / Decline; linked, declined and a code that doesn't work, one message for unknown, used and
  expired); the account page's **Linked PCs** (`PC <first 8 hex of the key's SHA-256>`, linked, last used, Unlink);
  the admin account page's Linked PCs (End: `accounts.unlink`, the `accounts.revoke` permission, a reason, the staff
  guard, audited). The privacy page (dated 14 December 2026) and the export (`linked_pcs`: dates and why, no key or
  hash) say what is kept; account deletion erases both tables' rows.
- **The box** (`web/deploy/ssx3-web-ops`): `downloads-add DIR [--no-use] [--recovery]` takes release.sh --finish's
  `downloads/` folder (with `manifest.txt`) into `downloads/<id>@<seq>/` after checking the signature (backup key
  only with `--recovery`), the channel, a seq above the one in use, every zip against the manifest and the
  first-install zip's members, then checks the copy again before the switch; `downloads-use` refuses a lower seq
  and, once the channel is in use, a 0.7.x folder; rollback is a re-issue. 0.7.x folders still work until then
  (round CU2: always refused).
- **Tests:** LinkTests (10, in the component suite): a real Kestrel with the fake hub and the test's clock (the link
  flow; banned and deleted accounts; the hub down; ranges, resumes and the cap; the switch; unlinking and 90 days
  unused; downloads off; no key, link code or user code in any log at Trace) and the shared release vectors through
  the linked reader. E2E LinkTests (3, in the hub-state collection): the link flow over HTTP and in the browser at
  both widths with axe, the account and admin Linked PCs, Unlink then 401, sign-in keeping the code, no secret in
  the site's output. AccountTests' ban check (a 3 s wait for a 2 s re-check) failed twice in four full runs while
  LinkTests ran beside it, never alone or on the base: LinkTests joined the hub-state collection, and three full
  runs then passed. The ops
  script was gated in a user namespace against a dry-run release (`release.sh --launcher`, throwaway keys): 18
  checks (bad signature, stranger key, backup key without --recovery, a zip not matching, lower seq, classic folders
  once the channel is in use refused; good ones switched and served).
- **Found:** the shared vector `bad_envelope_crlf.txt` has LF lines on the fork's main (its CRs most likely lost
  when L1c1's patch was applied), so it is a valid envelope and the Python twin's vector run gives 44 of 45; the
  site's test builds the CRLF case itself (TODO.md (private notes), Launcher).
