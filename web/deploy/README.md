# web/deploy: the website on the alpha VPS

Round WB1 (docs/online/WEB.md 3.8, 3.9). The website runs on the same box as the online hub, behind the same Caddy,
in its own container and as its own user. The hub's files are in `tools/online/vps/` (their runbook is installed on
the box as `/usr/local/share/ssx3/OPS.md`); these are the website's. Nothing here names the box, its address or the
domain: they come from the box itself at install.

| File | Installed as | What it is |
|---|---|---|
| `install-web.sh` | (run from a copy) | Sets up or updates the website's part of the box; idempotent |
| `ssx3-web.service` | `/etc/systemd/system/ssx3-web.service` | The container: the pinned image, its limits and mounts |
| `ssx3-web-ops` | `/usr/local/sbin/ssx3-web-ops` | `ssx3-ops web ...`: status, health, memory, start / stop, releases, patch notes (`news-add`) |
| `web.caddy` | `/etc/caddy/ssx3/modes/web.caddy` | `ssx3-ops site web`: hub routes, then the site; other names move |

## On the box

- **The user `ssx3web`** (system, no login, no home). Not `ssx3`: the race servers run as `ssx3` and can't become it.
  Its group `ssx3web` is also the internal API socket's group; the hub's `install.sh` and `install-web.sh` each make
  it if it is missing, so either may run first.
- **Folders:**
  - `/srv/ssx3/web/releases/ID/`: the published sites (root:ssx3web 0750, files 0640, with `SHA256SUMS`);
    `/srv/ssx3/web/current` points at the one in use.
  - `/srv/ssx3/web/data/` (ssx3web 0700): the only folder the site writes: `keys/` (ASP.NET Core Data Protection)
    and `web.db` (round WB3: the staff and their permissions, and the admin audit log; SQLite in WAL mode).
  - `/srv/ssx3/web/backup/` (root 0700): `ssx3-ops web backup`'s copies of `web.db` (`web-TIME.db.gz`, 30 kept).
  - `/srv/ssx3/web/sock/` (ssx3:ssx3web 2750) is the hub's: the internal API's socket (HUB.md 40), mounted read-only.
  - `/srv/ssx3/web/downloads/` and `/srv/ssx3/web/shots/` (root:ssx3web 0750, mounted read-only): `/get`'s releases
    (round WB6b) and the leaderboards' track pictures (round WLB), each with `current` naming the one in use.
- **The container** (`ssx3-web.service`): Microsoft's ASP.NET Core 11 runtime image, chiseled (no shell, no package
  manager), pinned by digest; the release mounted read-only at `/app`; `--read-only`, `--cap-drop ALL`,
  `no-new-privileges`, 400 MB of memory (no swap), 256 pids, a quarter of the hub's CPU weight; host networking with
  Kestrel on `127.0.0.1:47810` only.
- **Settings:** `/etc/ssx3/web.env` (install-web.sh rewrites it): the uid, the gid, the host names the site answers
  (every name on Caddy's site line, and loopback for `/healthz`), and `WEB_ROOT_ADMIN_DISCORD_ID`, the root admin's
  Discord id (WEB.md 3.6). That one is set by hand on the box and never in git; a rewrite keeps it, and empty means
  no root admin. Everything else is in the unit.
- **The site's own name** is the first on Caddy's site line: a move to a new domain lists both, the new one first
  (`new.example, old.example {`). install-web.sh writes it into the web mode in place of `WEB_CANONICAL`; a browser
  on another name gets a 308 to it, while the hub's routes, `/alpha/*` and `/healthz` answer on every name. Re-run
  install-web.sh after the site line changes (then `systemctl reload caddy` if the web mode is the site's).
- **The secrets:** the internal API's bearer, `SSX3_INTERNAL_SECRET`, and for the website's sign-in the Discord
  application's `DISCORD_CLIENT_ID` and `DISCORD_CLIENT_SECRET` (the game's application), lines of
  `/etc/ssx3/discord.env` (the hub's install made it). systemd hands that file to the container's standard input; the
  site reads it once at start. They are never in an environment variable, the image, a log or git. Without the
  Discord pair the site runs with sign-in off.
- **Sign-in's redirect:** the Discord application lists `https://SITE/signin-discord` (the site's own name) as a
  redirect, next to the game's. Sign-in works on the site's own name only (other names get the 308 first).
- **Logs:** journald (`journalctl -u ssx3-web`), the systemd format with priorities; no IP addresses; kept 14 days
  (`MaxRetentionSec` in the hub's `journald-ssx3.conf`).

## First install (alpha 0.6.0, in this order)

1. **The website's part:** copy `web/deploy/` to the box, then `sudo ./install-web.sh`. It makes the user and the
   folders, writes `web.env`, installs the unit (enabled, not started), the ops script and the `web` site mode, and
   pulls the image. It prints the user's uid.
2. **The hub's release** (its own runbook): `hub.env` gains `SSX3_INTERNAL_SOCK=/web/sock/internal.sock` and
   `SSX3_WEB_UID=<that uid>`, so the internal API answers the website's user only. `SSX3_INTERNAL_WRITES` stays off.
3. **A web release:** on a development machine, at a committed `web/`: `web/build.sh release`. Copy
   `web/out/ID.tar.gz` to the box, unpack it in a temporary folder, then
   `sudo ssx3-ops web release-add DIR/ID ID` and `sudo ssx3-ops web release-use ID` (it starts the website).
4. **Check it before Caddy sends anyone:** `sudo ssx3-ops web status`: the unit active, the release, health
   `{"web": "ok", "hub": "online"}`, the memory.
5. **Switch the site:** `sudo ssx3-ops site web`. In a browser: the home page, `/status` with the live counts, the
   game's sign-in still working (`/device`, `/auth/...` are still the hub's). **Rollback:** `sudo ssx3-ops site hub`.
6. **Measure the memory** (WEB.md 3.8: idle under 150 MB, cap 400 MB): `sudo ssx3-ops web memory` when idle, then
   after a few page loads, and during a race. Record it in the box's runbook.

## Website sign-in (round WB2, in this order)

1. **The root admin:** in `/etc/ssx3/web.env`, set `WEB_ROOT_ADMIN_DISCORD_ID=` to the root admin's Discord id (by
   hand; install-web.sh keeps it). Copy the new `web/deploy/` and run `sudo ./install-web.sh` (the unit passes it on).
2. **The hub's writes** (the hub's runbook, between races): maintenance on, `SSX3_INTERNAL_WRITES=1` in `hub.env`, the
   hub restarted, its log says the internal writes are on, maintenance off.
3. **The WB2 release:** steps 3 and 4 of the first install (`release-add`, `release-use`, `status`).
4. **Check it:** sign in at `/signin` with an alpha account; `/account` shows its rider name and devices; sign out.
   A Discord account without an alpha account is sent to `/signin/denied/invite`.

## The admin panel (round WB3a, in this order)

1. **The unit and the backup folder:** copy the new `web/deploy/` and run `sudo ./install-web.sh` (the unit gains
   `Site__DatabasePath=/data/web.db`; `backup/` is made; the ops script gains `backup`).
2. **The WB3a release:** steps 3 and 4 of the first install. The site makes `web.db` at its first start (its log:
   `web.db: migrated from version 0 to 1`).
3. **Check it:** signed in as the root admin, the header shows Admin; `/admin` shows the server, maintenance, the races
   and the riders signed in; `/admin/staff` and `/admin/audit` open. Turning maintenance on and off from the panel
   asks for a reason, and both writes are in the audit log (and in the hub's log, with the same request id).
4. **A first backup:** `sudo ssx3-ops web backup`, then `sudo ssx3-ops web backups`.

**Restoring web.db** (from `ssx3-ops web backups`): `sudo ssx3-ops web stop`; move `data/web.db` and any
`web.db-wal` / `web.db-shm` aside; `gunzip -c backup/web-TIME.db.gz > data/web.db`, then
`chown ssx3web:ssx3web data/web.db && chmod 0600 data/web.db`; `sudo ssx3-ops web start`. Staff and the audit log go
back to that time; the hub's own log keeps every write regardless.

## Downloads from /get (round WB6b, in this order)

1. **The unit and the folder:** copy the new `web/deploy/` and run `sudo ./install-web.sh` (the unit mounts
   `/srv/ssx3/web/downloads` read-only at `/downloads`; `web.env` gains `WEB_DOWNLOADS=true`; the ops script gains
   `downloads-add`, `downloads-use` and `downloads`).
2. **The WB6b release:** steps 3 and 4 of the first install (web.db migrates to version 4: the download counts).
   Until a build is added, `/get` says the download isn't available.
3. **A build:** since 0.8.0 a release is the launcher's: its folder and `downloads-add` are the next section's
   (step 3 there). The checks on every zip: a wrong name, a checksum that differs, a member outside the zip's one top
   folder, anything disc-like (disc images, PS2 executables and modules, memory cards), oversized or too many
   members, and a guide that isn't short UTF-8 text are refused; `downloads/current` names the folder in use. The
   site reads it per request: no restart. The three newest releases stay. A 0.7.x one-zip folder (no `manifest.txt`)
   is refused.
4. **Check it:** signed in, `/get` shows the build, its size and sha256, the guide and (when published) its patch
   notes; the download's sha256 matches; the admin panel's account page shows the download. **Off:** set
   `WEB_DOWNLOADS=false` in `/etc/ssx3/web.env` (kept by a rewrite), then `sudo ssx3-ops web restart`.

## The public site (round WB7b)

1. **The release first:** steps 3 and 4 of the first install (it reads `Site__Public` and `Site__Indexing` leniently:
   only "true" turns either on), **then** copy the new `web/deploy/` and run `sudo ./install-web.sh` (the unit passes
   `WEB_PUBLIC` and `WEB_INDEXING` from `web.env`, both `false`), then `sudo ssx3-ops web restart`. Nothing changes for
   visitors yet.
2. **Going public is the user's call** (WEB.md 10, WB7): set `WEB_PUBLIC=true` in `/etc/ssx3/web.env`, then
   `sudo ssx3-ops web restart`. The pages marked public* in WEB.md 4 then answer without a sign-in, from the output
   cache (anonymous answers only); the account, `/get` and the admin panel still need one. **Indexing** is a second
   switch: `WEB_INDEXING=true` (only counts with `WEB_PUBLIC=true`) drops `noindex` and opens robots.txt to the
   public pages. A rewrite by `install-web.sh` keeps both. **Back:** set them to `false`, restart. Before indexing,
   the box's Caddy must not add its own `X-Robots-Tag` to the site's pages (the game session's RH2 narrows it to the
   hub's paths).

## Who runs the site, staff two-factor, going public (round WB9)

1. **The release:** steps 3 and 4 of the first install, then copy the new `web/deploy/` and run
   `sudo ./install-web.sh` (the unit passes `WEB_OPERATOR` and `WEB_CONTACT` from `web.env`, both empty: the legal
   pages say "the alpha's team"), then `sudo ssx3-ops web restart`.
2. **Who runs it** (Q-WEB14, set by hand, kept by a rewrite, never in git): `WEB_OPERATOR=` and `WEB_CONTACT=` in
   `/etc/ssx3/web.env` (letters, digits, spaces and `@ . _ ( ) / : + -`, up to 80 each), then
   `sudo ssx3-ops web restart`. The privacy and terms pages show them.
3. **Staff two-factor** (Q-WEB15) needs nothing on the box: staff, the root admin included, get the admin panel only
   when their Discord account has two-factor on at sign-in. Everyone with staff access signs in again once.
4. **Going public** (the user's word, 2026-12-12): `WEB_PUBLIC=true` as in "The public site" above; `WEB_INDEXING`
   stays `false`.

## Sign-out on the server and the page limit (round WB7c)

1. **The release only:** steps 3 and 4 of the first install; no change to `web/deploy/`, `web.env` or the unit.
   web.db migrates to version 6 (`web_sessions`) at start: back it up first (`ssx3-ops web backup`).
2. **Everyone signed in on the website signs in again once:** their sessions predate the session list. The game's
   sign-ins are the hub's and don't change.
3. The page limit's defaults (120 at once, then 3 a second per address) are in the code; Caddy forwards each
   visitor's address, so one visitor's limit is theirs alone.

## Later

- **A new web release:** steps 3 and 4. A web release never needs a hub release, and the other way round.
  **Rollback:** `sudo ssx3-ops web release-use OLD-ID` (`ssx3-ops web releases` lists them).
- **A new runtime image:** change `WEB_IMAGE` and `WEB_IMAGE_DIGEST` in `ssx3-web.service` (in git), copy, run
  `install-web.sh` again, then `sudo ssx3-ops web restart`.
- **Rotating the secret:** replace the `SSX3_INTERNAL_SECRET` line in `/etc/ssx3/discord.env`, then restart the hub
  (between races) and the website.
- **The kill switch:** `ssx3-ops cut` serves the placeholder and remembers the `web` mode; `ssx3-ops uncut` puts it
  back. The website itself can't stop or cut anything (WEB.md 4).

## The SSX3+ launcher's download key and update channel (round LW, with release 0.8.0; in this order)

The launcher (docs/launcher/DESIGN.md 2.4, 2.8; notes/launcher/RELEASE.md) links each PC on `/link` and downloads
its updates from the site.

1. **The website's release first:** steps 3 and 4 of the first install. web.db migrates to version 7 (the launcher's
   links and link requests: `download_links`, `link_codes`). New pages and endpoints: `/link`, the account page's
   Linked PCs, `POST /get/link/start`, `POST /get/link/token`, `DELETE /get/link`, `GET /get/update/alpha` and
   `GET /get/update/alpha/<zip>`. No new setting is needed (`Site__UpdateChannel` defaults to `alpha`,
   `Site__UpdateDailyCap` to 20 update downloads per key and day, `Site__LinkPerMinute` to 60 launcher requests per
   address and minute); the update channel answers only while `WEB_DOWNLOADS=true`.
2. **The checker and the public keys:** put the fork's `tools/pc/release_manifest.py` and
   `launcher/keys/release.pub.pem` and `backup.pub.pem` (public halves only, after the user's key sitting:
   notes/launcher/RELEASE.md 6) beside this folder's copy, then `sudo ./install-web.sh`: they go to
   `/usr/local/share/ssx3/release_manifest.py` and `/usr/local/share/ssx3/launcher-keys/`; the ops script gains the
   launcher's form of `downloads-add`. The box needs `python3` and `openssl` (Debian's; check `openssl version`).
   A key change (DESIGN.md 2.2: rotation, recovery) copies the new public keys and runs install-web.sh again.
3. **A release:** after the hub's `release-add` with both builds accepted (OPS.md 12), copy release.sh --finish's
   `seq-<N>/downloads/` (the three zips, their `.sha256`, `manifest.txt`, `README.txt`, nothing else) to the box and
   run `sudo ssx3-ops web downloads-add DIR`. It checks the envelope's signature with the public keys (a manifest
   signed by the backup key only, a recovery launcher, needs `--recovery`), the channel, its seq **above the one in
   use**, each update zip's size, SHA-256 and members against the manifest, the first-install zip's members (the
   two parts' files, `launcher/manifest.txt` equal to the envelope, `README.txt`), the `.sha256` files and today's
   zip checks on all three; then `downloads/<id>@<seq>/` holds them, checked again there, and `downloads/current`
   names it: `/get` serves the first-install zip, the update channel the envelope and the two update zips, together.
   `--no-use` adds without switching (`downloads-use <id>@<seq>` then switches, with the same checks).
4. **Rollback:** never a switch back (a launcher that saw a newer seq refuses an older one, and `downloads-use`
   refuses it too): `release.sh --reissue OLD_ID` on the main PC, the user signs it, `--finish`, then
   `downloads-add` of that `seq-<M>/downloads/` (a new folder `<old id>@<M>`). A 0.7.x folder (no envelope) is
   refused by both verbs.
5. **Check it:** `curl -s https://<site>/get/update/alpha | head -1` reads `ssx3plus-envelope 1`; signed in, `/get`
   shows the first-install zip; a test PC's launcher links on `/link` and updates.

## The leaderboards' track pictures (round WLB; in this order)

The leaderboards show each course's picture: our own raw in-game shots (CLAUDE.md hard rule 1's 2026-12-14
exception), on the box only: **never in git, a backup off the box, CI or the client download.** A course with no
picture shows the site's SVG art, so they can come before or after the web release (docs/online/WEB.md 6.9).

1. **The folder and the mount:** copy the new `web/deploy/` and run `sudo ./install-web.sh` (it makes
   `/srv/ssx3/web/shots`, root:ssx3web 0750; the unit mounts it read-only at `/shots` with `Site__ShotsPath=/shots`;
   the ops script gains `shots-add`, `shots-use` and `shots`), then `sudo ssx3-ops web restart`.
2. **The web release** with round WLB's page: steps 3 and 4 of the first install. No web.db change.
3. **A set:** on the developer's PC, `python -I web/tools/shots.py THUMBS --out SET` (a Python with Pillow and WebP;
   THUMBS holds the raw 16:9 PNGs: `<ENGINE>.png` for a pack course, `ssx3-<slug>.png` for SSX 3's; SET outside the
   fork). Copy SET to the box over SSH, then `sudo ssx3-ops web shots-add DIR`. It refuses any other file, a course
   without all of 480, 960 and 1280, a file that isn't a WebP of its name's width at 16:9, sizes past 4 MiB a file or
   256 MiB in all, and a SHA256SUMS that doesn't match; copies the set to `shots/<UTC time>-<8 hex>/` (files 0640),
   checks the copy, and points `shots/current` at it. The site reads `current` every 30 s: no restart. Three sets are
   kept; `shots-use ID` puts one back, `shots` lists them. Delete the copy you sent.
4. **Check it:** a tile on `/leaderboards` has `data-shot="photo"`; its picture (`/shots/<set>/<file>`) answers 200
   with `Cache-Control: public, max-age=31536000, immutable`. **Off:** `sudo rm /srv/ssx3/web/shots/current` (the
   art again within 30 s).

## Profiles, ranked and "Hide my stats" (round R4, with release 0.9.0; in this order)

0.9.0's website reads the rider profiles and the ladders from the hub, and the profile's "Hide my stats" is the hub's
now (the game's Profile tab has it too; docs/online/RANKED.md 6.5, 7.4). Until the hub has imported the website's
old choices, it shows **every** rider's stats as hidden to everyone but themselves, so nothing a rider hid on the
website shows in between. The import runs **once**, with the hub stopped, and never again.

1. **The hub's 0.9.0 release** (its own runbook, OPS.md; the TODO's note on copying `hub_state.json` and
   `hub_state.social.json` before `release-use`). The hub needs `SSX3_INTERNAL_WRITES=1` (round WB3a's step 2) for
   the website to save the choice; without it the account page says "The game server isn't taking changes right
   now" and nothing changes.
2. **A copy of web.db, read-only:** `sudo ssx3-ops web backup` (or wait for the night's copy), then unzip the newest
   `/srv/ssx3/web/backup/web-TIME.db.gz` to `/tmp/web-copy.db`, readable by root and the hub's user only. The import
   only reads it (SQLite `mode=ro`); the live `web.db` is never opened by the hub.
3. **The import, with the hub stopped** (maintenance on, between races): `sudo systemctl stop ssx3-hub`, then run
   the new release's hub once in the hub's image, as the hub's user, against the state file `start-hub` passes
   (`/srv/ssx3/state/hub_state.json`, `/state/hub_state.json` inside), with the copy mounted read-only, in a root
   shell (`sudo -s`):

       . /etc/ssx3/hub.env
       docker run --rm --pull never --network none --user "$SSX3_UID:$SSX3_GID" --read-only --tmpfs /tmp \
           -v /srv/ssx3/current:/opt/ssx3:ro -v /srv/ssx3/state:/state -v /tmp/web-copy.db:/import/web.db:ro \
           "$SSX3_IMAGE" python3 /opt/ssx3/hub/hub_stub.py --state /state/hub_state.json \
           --import-profile-prefs /import/web.db

   It logs one line: how many riders were private on the website, how many it newly hid, and how many are hidden
   now. Any hide wins: a rider hidden on the website or in the game stays hidden. It sets `prefs_imported_at` in the
   state; from then on each rider's own choice decides. Don't run it twice (a rider who chose "show" in the game
   since would be hidden again). Then `sudo systemctl start ssx3-hub`, maintenance off, and delete the copy.
4. **The web release** with round R4's pages: steps 3 and 4 of the first install. No web.db change: the website no
   longer writes `profile_prefs`; a rider's old row goes when they save "Hide my stats" on the account page, and the
   export lists it until then. New pages: `/ranked` and `/ranked/trick` (round URW: `/ranked/showoff` is a 301 to
   it).
5. **Check it:** a rider who hid their races on the website reads "X keeps their stats private" on `/riders/X` to
   another rider, and sees their own stats marked "Only you see"; a rider who never hid them shows their totals;
   `/ranked` lists the placed riders (or "No one is placed ... yet"); `/account`'s Hide my stats saves, and the game's
   Profile tab shows the same choice.

## Accounts on the website (round WR; with the hub release that has the redeem call; in this order)

A new tester makes their account on the website: Discord's sign-in, then "Redeem your invite" (`/redeem`: the invite
code and the rider name), then `/get` (docs/online/WEB.md 6.14). The hub makes the account
(`POST /i/v1/accounts/redeem`, docs/online/HUB.md 40.5), so **the hub's release comes first, or with it**.

1. **The hub's release** with round WR's hub (its own runbook, OPS.md). The hub needs `SSX3_INTERNAL_WRITES=1`
   (round WB3a's step 2; on since WB2); without it `/redeem` says "Accounts can't be made right now".
2. **The web release** with round WR's pages: steps 3 and 4 of the first install. No web.db or web.env change
   (`Site__RedeemPerMinute` may lower the site's 10 submits a minute per caller). On an older hub `/redeem` says
   "Accounts can't be made on the website yet" (the hub's 404) and a new tester redeems in the game, as before.
3. **Check it:** `/get` answers 200 signed out with "Sign in with Discord" and "Have an invite? Sign in to redeem
   it"; `/get/download/ID` signed out still redirects to `/signin`; `/redeem?code=AAAAA-BBBBB` answers a 302 to
   `/redeem` with the cookie `__Host-ssx3web-invite`. The first real tester's redeem: the admin's invite list shows the
   invite used, and the tester signs in to the game with the same Discord account.
4. **Hand out:** an invite's code as before, or the link `https://SITE/redeem?code=XXXXX-XXXXX` (the code never
   reaches a log: the site drops it from the address at once; Caddy writes no access log).

## The Freestyle ladder and upward divisions (round LM; with the next hub and web release, in this order)

1. **The hub:** its release as usual (OPS.md). On its first open, results.db's `trick` (and any v2 `showoff`) ladder
   rows become `freestyle` (ratings, rating events, penalties, races, a season's per-ladder parameters): one
   transaction, one log line ("round LM: the ladder trick renamed freestyle (N row(s))"), nothing on later opens. For
   one release the hub still reads `trick` and `showoff` where a client names a ladder. Rank labels count upward from
   it (Bronze I lowest, Diamond III best); the RP thresholds are unchanged, so no rider's rank moves.
2. **The web release:** steps 3 and 4 of the first install. `/ranked/freestyle` is the second ladder's page;
   `/ranked/trick` (0.9.0's) and `/ranked/showoff` are 301s to it, with their query. The badges' files keep their
   names, their pictures swapped 1 and 3 (`gold-3.svg` is Gold III, three pips).
3. **Check it:** a rider's profile reads "Freestyle" for the second ladder; an old `/ranked/trick` link lands on
   `/ranked/freestyle`.

## Replay codes on the website (round RP4; with or after the hub release that has replays, round RP2)

1. **The hub first** (or with it): round RP2's hub gives every match a replay code (`replay` on the internal API's
   races, board rows and profile rows; `replay_info` on a race; `POST /i/v1/replays/{code}/remove|restore`). On an
   older hub the site shows no codes, the admin's race page says "None." under Replay, and nothing fails.
2. **The web release:** steps 3 and 4 of the first install. No web.db or web.env change. The page loads one more
   script, `js/copy.js` (the Copy buttons; same origin, so the CSP is unchanged).
3. **Check it:** a board's rows, an event's page and a profile's recent events show "ABCD-EFGH" with Copy; a rider
   who hides their stats shows others none. As staff with "Moderate boards", an event's admin page
   (`/admin/events/{run_key}`) shows its replay with Remove replay / Restore replay; the board moderation log names
   the replay.
