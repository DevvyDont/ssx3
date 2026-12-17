# web/: security checklist

The website's security notes and its OWASP ASVS checklist (docs/online/WEB.md 7: level 2, walked in full before
round WB7 makes the site public). WEB.md names ASVS 4.0; ASVS 5.0 came out in 2025. Choose the version before the
walk, then keep one version throughout.

## In place since WB0

- **Content-Security-Policy** (`SecurityHeaders.cs`): `default-src 'self'; script-src 'self'; style-src 'self';
  img-src 'self' data:; font-src 'self'; connect-src 'self'; form-action 'self' https://discord.com;
  frame-ancestors 'none'; base-uri 'self'; object-src 'none'`. The browser tests check the header and fail every
  page with a CSP violation in the console.
  - No inline script or style: `<ImportMap />` is not rendered (it is an inline script); no `style` or `on*`
    attributes in markup (bUnit `PageTests` and the browser console check).
  - `base-uri 'self'` rather than WEB.md's `'none'`: Blazor's `<BasePath />` renders `<base href="/">`.
  - Blazor sends its own `frame-ancestors` policy with compressed WebSockets; `Program.cs` sets it to `'none'`, so
    both policies agree.
- **Other headers** (`SecurityHeaders.cs`, checked by the browser tests): `Referrer-Policy: no-referrer`,
  `X-Content-Type-Options: nosniff`, `X-Frame-Options: DENY`, `Cross-Origin-Opener-Policy: same-origin`, and a
  `Permissions-Policy` that turns off camera, microphone, geolocation, payment and USB. HSTS: see WB1.
- **`/dev/*` is a 404 outside Development** (`UseDevelopmentOnlyPaths`; the browser tests run a Production copy).
- **No third-party requests:** fonts, art and scripts are served from `wwwroot/`, and the CSP allows `'self'` only.
- **`noindex`** on every page until WB7 (`App.razor`).
- **The error page** shows a request id and nothing else.
- **Supply chain:** central package versions with transitive pinning; lock files, restored in locked mode in CI;
  warnings as errors with the .NET and Blazor analyzers; `build.sh vuln` fails on any vulnerable package, direct or
  transitive. The SDK is pinned by version and sha512, the CI actions by commit, and the CI token is read-only.
- **Nothing private in the repository:** no hostnames, addresses, the domain, Discord ids, personal data, secrets or
  invite codes. Configuration comes from the server at run time.

## In place since WB1

- **The internal API's secret** (`Ssx3Web.Hub/HubSecrets.cs`): read once at start from standard input (the unit
  hands it `/etc/ssx3/discord.env`) or a file; only `SSX3_INTERNAL_SECRET` is kept, and never from the environment
  or configuration. Without one the site runs and shows the hub as unreachable. The tests make a fresh random secret
  each run.
- **The hub over a Unix socket only** (`HubConnection.cs`): no redirects, cookies or proxy; a 5 s timeout; replies
  over 8 MiB refused; a reply the site can't read is an error, never a guess. WB1 wrote nothing; WB2's writes are
  below (the hub takes them only with `SSX3_INTERNAL_WRITES` on).
- **The contract** (`contracts/internal-api.json`): every hub reply the site reads is checked field by field against
  the real hub in CI (`build.sh contract`); a field the contract doesn't list fails.
- **HSTS from the app** (`max-age` 180 days) outside Development, over HTTPS only: Caddy forwards the scheme
  (`X-Forwarded-Proto`), believed from loopback only (the forwarded-headers default). The browser tests check both.
- **`/healthz`** answers a loopback `Host` only (`RequireHost`), so it is never served through Caddy;
  `web.caddy` refuses the path too. It says "ok" and the hub's state, nothing else.
- **`/robots.txt`** disallows everything until WB7, beside the `noindex` meta and the app's `X-Robots-Tag` (the app
  sends it: the box's Caddy 2.6.2 never sent the Caddyfile's `header >X-Robots-Tag`). No `Server` header from Kestrel.
- **No cookies on public pages:** the browser tests check every public page for `Set-Cookie`; only signing in sets
  one (WB2, below).
- **The legal pages** (`/legal/privacy`, `/legal/terms`, `/legal/notices`): the privacy page lists exactly what the
  alpha stores (WEB.md section 2, "Privacy"); the terms carry the 13+ line.

## In place since WB2 (website sign-in)

- **Discord OAuth** (`Account/SiteAuth.cs`), ASP.NET Core's own OAuth handler (no third-party package): the game's
  Discord application, scope `identify` only, PKCE (S256), the state checked against a `__Secure-` correlation
  cookie, callback `/signin-discord`, no tokens kept. The client id and secret come on standard input with the
  internal secret (`HubSecrets.cs`; never the environment); without them sign-in is off. The site creates no
  accounts: the hub's `by-discord` answers ok, banned or none, and only ok signs in (banned and unknown ids get a page
  saying why).
- **The session:** one cookie, `__Host-ssx3web` (Secure, HttpOnly, SameSite=Lax, path `/`), Data Protection
  encrypted; it holds the account id, rider name and roles, never the Discord id. Players 8 hours sliding, admins
  1 hour, 7 days at most from sign-in. Every 5 minutes the hub is asked again: a ban or a deleted account ends the
  session at the next request; an unreachable hub is asked again a minute later. Signing out is a POST.
- **The root admin** (Q-WEB6) is a Discord id in the box's `/etc/ssx3/web.env`, never in git; it gets the `admin`
  and `root` roles at sign-in. Other admins come with WB3.
- **Forged requests:** .NET 11's cross-origin check (`Sec-Fetch-Site`, then `Origin`) on every POST; the account
  forms and `/signout` refuse a cross-site POST with 400 (the browser tests forge both). No state-changing GETs.
- **Open redirects:** the return address after sign-in is a local path only (`AccountEndpoints.LocalUrl`).
- **No caching of a signed-in user's pages:** every response to a signed-in user is `Cache-Control: no-store`
  unless it sets its own (the static files; `SecurityHeaders.UsePrivateNoStore`).
- **Rate limit:** sign-in (`/signin*`, `/signin-discord`) allows 30 requests a minute per caller.
- **Writes to the hub** (`HubClient.WriteAsync`): each names its actor (`X-Actor`: the signed-in account) and a
  reason (`X-Reason`); a player writes only to their own account (rename after the hub's name check, sign out a
  device). The export is the hub's, served as a download to its owner only.

## In place since WB3a (the admin panel)

- **Permissions from web.db at every read** (`Admin/StaffAccess.cs`): the root admin (the cookie's `root` role, from
  the box's configuration) has every permission; anyone else has exactly their `staff_permissions` rows. Every admin
  page reads them when it opens and every 30 s, and every action reads them again: a removed moderator loses an open
  panel within 30 s and can't act at all. The cookie's `admin` role only gives staff the 1-hour session.
- **Managing staff is the root admin's alone:** no permission grants it, so nobody can make an admin or raise
  themselves; the root admin can't be added or edited.
- **One write path** (`Admin/AdminActions.cs`): permission (a refusal is audited), then a sign-in under 15 minutes old
  for destructive actions (maintenance, staff; ban and delete since WB3b, ending races with WB3c), then a reason of 1-200
  characters, then the hub write with `X-Actor`, `X-Reason` and a fresh `X-Request-Id`, then the audit row with the
  hub's answer and the same id. The pages call nothing else to change anything.
- **The audit log** (`Data/AuditStore.cs`, web.db's `audit_log`): append-only; database triggers refuse UPDATE and
  DELETE. Read by `audit.view` only.
- **The panel's circuits** (Blazor Server, `/admin` only): `/_blazor` answers the site's own `Origin` only (403
  otherwise, the WebSocket included), and outside Development a signed-in user only (401); a circuit re-checks its
  user with the hub every minute (banned or deleted ends it). At most 20 disconnected circuits are kept, for a minute.
- **web.db** (`/srv/ssx3/web/data/web.db`, the site's 0700 folder): numbered SQL migrations, parameterized queries
  only; backups (`ssx3-ops web backup`) are root-only on the box.

## In place since WB3b (accounts and invites)

- **The staff guard** (`AdminActions`, with the account or Discord id an action targets): only the root admin acts on
  a staff member's account or on the root admin's own (found through the hub's by-Discord lookup of the configured
  id; when the hub can't say, only the root admin acts); nobody bans or deletes their own account from the web. A
  refusal is audited (`denied: staff account`, `root account`, `own account`). A Discord-id ban is checked as the
  account that has the id, and the root admin's id is refused outright.
- **Discord data needs `accounts.discord`:** without it, the account list hides the Discord columns and drops any row
  the hub matched by Discord name or id only, so a search can't tell whose account a Discord id is.
- **Invite codes are shown once:** the code comes back in the hub's POST reply only, the page holds it in memory
  until "Done" or leaving, and it is never in the audit log (the note is), a log, or a later page (the hub keeps a
  hash). Copy uses the Clipboard API from `hub.js` (`script-src 'self'`; nothing inline).
- **Destructive account actions** (ban, a Discord-id ban, delete) need a sign-in under 15 minutes old; delete also
  asks for the rider's name, typed exactly.

## In place since WB3c (races and crash reports)

- **Ending races** (one, or all) needs `races.end`, a reason and a sign-in under 15 minutes old, and goes through
  `AdminActions` (audited with the race's track and run key); the hub runs it as the host's End match.
- **Crash texts render as text only** (a `<pre>` with Razor's encoding; never markup), behind `crashes`; the hub keeps
  them 30 days. Race results only read.

## In place since WB4 (race results and rider profiles)

- **`/races/{run_key}` and `/riders/{name}` need a sign-in while `Site:Public` is false** (the `viewer` policy;
  signed-in answers are `no-store`). Their caches (WEB.md 4) start with the public site (WB7), for anonymous answers
  only, so a "You" badge never lands in a shared cache.
- **A profile shows public fields only:** the rider name, member since, and recent races unless the rider hid them.
  Never devices, Discord, invites or ban reasons, though the hub's account reply carries them. A deleted account is
  404; a banned one keeps its profile. The run key and the name are escaped into the hub's path.
- **The profile setting** (web.db `profile_prefs`) is a plain antiforgery form on `/account` that changes only the
  signed-in rider's own row. A rider who hid their races still sees them on their own profile.

## In place since WB5a (the boards)

- **`/leaderboards`, `/leaderboards/{board}`, the profile's bests and home's highlights are read-only** and, like
  WB4's pages, need a sign-in until `Site:Public` (the header's link and home's highlights too).
- **The viewer's account id goes only to the internal API** (`viewer=`, `around=`, to mark your row and "Around you");
  never in a URL of the site, a page or a log. Rows carry rider names only, as the hub gives them (never an id).
- **A board id is checked** (`^[a-z0-9-]{1,40}$`) before it reaches the hub's path; other ids are 404. The page and
  epoch go into the hub's query escaped.
- **Removed runs never show:** the hub leaves them out of every public read (moderation is WB5c's).

## In place since WB5b (the tracks) and round RD (the profile's Riders list)

- **`/tracks` and `/tracks/{track}` are read-only** and need a sign-in until `Site:Public`, like the boards.
  *Removed in round WT:* they are 301s now (below).
- **A track's address is checked** (`^[a-z0-9-]{1,40}$`) before any hub call, then matched against the hub's board
  catalogue; anything else is 404. Only the catalogue's own code and event go into the races query, escaped.
- **Round WT: the old track addresses are 301s** to the site's own `/leaderboards` (to a course's tile when the address
  is one: `TrackText.OldAddress`). The target is built from a fixed path, a known game key and a slug checked against
  `^[a-z0-9-]{1,40}$`, so it can't point anywhere else (no open redirect); no hub call and no sign-in, so the answer
  says nothing about the hub or the reader.
- **The illustrations are original** (`web/tools/track_art.py` draws them from shapes; ART.md lists each, and a test
  fails the build on an unlisted file or one the site doesn't know).
- **A track's recent races show each race's winner by rider name**, as the race result pages already do (public
  results, Q-WEB9); the profile setting hides a rider's own races list, not their results.
- **The Riders list** is the hub's optional `riders` (character names only); an older hub omits it and the profile
  shows none.

## In place since WB6a (news)

- **News Markdown is made safe twice** (V5): Markdig parses it with raw HTML off (HTML shows as text), then an
  allow-list sanitizer (HtmlSanitizer) keeps only text, headings, lists, quotes, code, tables and links with `href`
  (http, https, mailto or the site's own), adding `rel="nofollow noopener noreferrer"`. No images, styles, classes or
  handlers, so a post can't load anything from elsewhere (the CSP forbids it too). The preview in `/admin/news` is the
  same renderer. Tests parse the output for each attack (a script, handlers, javascript:/data: links, an image).
- **Only staff with `news` write** (V4), through `AdminActions` (every save, publish, take-down and delete is audited;
  taking down and deleting ask a reason). A post once published keeps its address and is taken down, never deleted.
- **Drafts and taken-down posts are 404 on `/news/{slug}`**; the address is checked (`^[a-z0-9-]{1,60}$`) before the
  query, which is parameterized. Authors' names show only in the admin panel.
- **Packages:** Markdig 1.6.0 (BSD-2-Clause), HtmlSanitizer 11.0.88 (MIT; AngleSharp 1.11.1, AngleSharp.Css 1.6.0,
  MIT), pinned in Directory.Packages.props and the lock files; CI's vulnerability check covers them.

## In place since WB6b (downloads from /get)

- **Only signed-in accounts** see `/get` and download (V4): both need a sign-in (an account comes with an invite;
  banned accounts can't sign in). Only the build /get shows is served (another id is 404); the id never names a path:
  the file is the one `downloads/current` points at.
- **The box checks every zip before it is offered** (`ssx3-ops web downloads-add`, root): the name, the sha256, one
  top folder, nothing disc-like (images, PS2 executables and modules, memory cards; rule 1), size and member limits
  (a zip bomb), a short UTF-8 guide. The site's container mounts the folder read-only and can't change it.
- **The guide shows as text** (Razor encodes it). The sha256 on the page is the release's own `.sha256`, which
  downloads-add checked against the zip.
- **What is kept:** a count per account and build, with the first and last time (web.db `downloads`), for the admin
  panel. A resumed download (a Range request) isn't counted again. No IP addresses.

## In place since WB7b (the public site's switches and output cache)

- **Two switches, both off** (`WEB_PUBLIC`, `WEB_INDEXING` in web.env; only "true" turns either on; indexing only
  counts while public). The user flips them (WB7's acceptance). Public pages show rider names only (Q-LB6), never an
  account or Discord id; the account, `/get`, the export and the admin panel keep needing a sign-in (tested on a
  public site in E2E).
- **The output cache stores and serves anonymous answers only:** our own policy (`SiteCache`), no default. It looks up
  and stores only a GET or HEAD with no session cookie (not even an expired one), no Authorization header and no
  signed-in user, and stores only a 200 without Set-Cookie. A signed-in rider's page (their name, `no-store`) is never
  stored and never served from the cache (tested).
- **Made-up query keys don't bust the cache:** each page varies by its own query keys only, so a made-up key is served
  from the cache instead of reaching the hub (tested). New values of a page's own keys (`?page=01`, `?view=x1`) are
  each a miss: the per-caller limit (WB7c) is what bounds those. 64 MiB in all, 2 MiB per answer.
- **Changes show at once:** every admin write to the hub evicts the pages showing its data (a removed run, a rename, a
  deletion); news changes evict the news pages; a rider's profile setting evicts too. A change made outside the panel
  (the hub's console) shows within the page's time: 60 s for a board, 5 min for the indexes, 1 day for a
  race result (which doesn't change once recorded, except a deletion's "Deleted rider").
- **Indexing:** no `noindex` (header or meta) and a robots.txt that disallows `/admin`, `/account`, `/get`, `/signin`
  and `/_blazor`; while not indexed, both stay as they were.

## In place since WB7a (deletion requests and the export's website part)

- **Only the account itself asks or withdraws** (V4): the account id comes from the session, never the form; both are
  antiforgery-checked posts; asking needs the rider name typed (case ignored), so a stray click can't ask.
- **A request widens nobody's powers.** The account is deleted only by the admin account page's Delete
  (`accounts.delete`, destructive: a sign-in from the last 15 minutes, the name typed, a reason, audited here and in
  the hub's log). Closing a request and finishing one need `accounts.delete` and a reason, audited; finishing first
  asks the hub, and only a 404 (the account is gone) lets it through.
- **The erasure is one transaction** (web.db): the request's name, the profile setting, the download counts and any
  staff role. The audit log stays (append-only; the privacy page says so).
- **The export's website part** holds only the signed-in account's own rows; for staff, their own admin actions (the
  newest 1,000), which they saw when they did them. Still a download with `no-store`, signed in only.
- **The privacy page** now lists what web.db keeps (it said the website stored nothing, untrue since WB3).

## In place since WB5c (the boards' moderation)

- **Removing and restoring runs** (one run, or all of an account's on one board or every board) needs
  `runs.moderate` and a reason, goes through `AdminActions` (audited on the website's side, `mod_log` on the hub's
  with the actor's account id), and is reversible, so it asks for no fresh sign-in.
- **Never on one's own runs** (`NeverOwn`: a moderator can't restore a run of theirs that someone removed), and a staff
  member's or the root admin's runs only by the root admin; refusals are audited as `denied: ...`.

## In place since WB7c (the walk-through before going public)

- **The ASVS walk-through:** [ASVS.md](ASVS.md), all of level 1 (4.0.3) with the evidence for each; two gaps left
  (staff 2FA, closed in WB9; consent at the game's first sign-in, the game side) and one partly (no alert on
  unexpected methods).
- **Signing out ends the session on the server (V3.3.1):** each sign-in gets a random 128-bit id in web.db
  (`web_sessions`, migration 0006), carried in the cookie's ticket; every signed-in request checks it is live, and so
  does the admin panel's circuit each minute; `/signout` ends it, so a copy of the cookie taken before stops working
  (E2E). Deleting an account deletes its rows; rows go after 8 days. web.db unreadable: no signed-in session (fail
  closed), where before a player kept theirs. A session from before WB7c has no id: its rider signs in again once.
- **A per-caller limit on pages and endpoints (V11.1.4):** a token bucket per address (`Site:RequestBurst` 120,
  then `Site:RequestsPerSecond` 3), in memory, over the pages, the account endpoints and the download; static files
  are not counted; the sign-in limit stays. Answers 429 with the status page ("Too many requests"); the page itself
  is exempt (re-executed, it would be refused again).
- **The status page says what happened (V7.4.1):** not found, too many requests, or something went wrong; nothing
  else.
- **HSTS with `includeSubDomains` (V14.4.5):** the site's own name has no subdomains of its own.
- **From the WB7 security review (2026-12-11; no high or medium findings):** an IPv6 caller counts against both
  limits by its /64, so it can't step through its own addresses; a page that says the hub didn't answer
  (unreachable, out of time, a server error, an unreadable reply; an unreachable status, cached or not) is never stored
  by the output cache (a race page would have kept it 24 hours; every page's header shows the hub's status, so while
  the hub is down nothing is stored, and the page limit bounds the renders); the deletion Close dialog tells the admin that the
  rider sees the reason in their data download (right of access: the export keeps it).

## In place since WB9 (going public)

- **Staff need Discord two-factor (V4.3.1, Q-WEB15):** at sign-in the site reads Discord's `mfa_enabled` (scope
  identify; missing reads as off) and, for staff and the root admin only, notes it in the signed cookie
  (`ssx3:mfa`). `StaffAccess`, which every admin page and every write reads, gives no access without it, the root
  admin included; the panel and the account page say how to get in (turn it on in Discord, sign out, sign in again).
  Discord tells the site at sign-in only: turning two-factor off later counts from the next sign-in (an admin session
  ends after 1 hour idle, every session after 7 days). A sign-in from before WB9 has no note: staff sign in again
  once.
- **The legal pages name who runs the site and how to reach them** (Q-WEB14) from the box's configuration
  (`WEB_OPERATOR`, `WEB_CONTACT` in web.env; never in git; checked characters only), and say that rider names,
  riders, race results and bests are public.
- **The public switch (`WEB_PUBLIC=true`)** opens the pages marked public* in WEB.md 4 to anyone (the account, `/get`
  and the admin panel still need a sign-in); search engines stay out (`WEB_INDEXING=false`).

## In place since LW (the SSX3+ launcher's download key and update channel)

- **A second kind of credential, the download key** (`dk_` + 32 random bytes, base64url; the launcher's DESIGN.md
  2.4): it can only download the update channel's two zips. It never signs in, never reaches a page, never writes.
  Only its SHA-256 is kept (`download_links.key_hash`); the key is shown once, to the launcher's poll.
- **Linking** in RFC 8628's shape (as the hub's device sign-in): the link code is the launcher's polling secret (only
  its SHA-256 kept); the user code (8 consonants, 20^8) is approved only by a signed-in rider on `/link` (static SSR,
  antiforgery), decided once, 10 minutes to live, rows deleted after an hour; an unknown, used or expired code gets
  one message. At most 1,000 requests wait at once. A banned or deleted account's approved code gives no key.
- **Every key use checks the account** through the internal read, kept a minute: banned or gone ends all its links
  (401). A hub that doesn't answer is 503, never 401 (a 401 makes the launcher delete its key). Links end after 90
  days unused, on Unlink (the launcher or the account page), or by an admin (`accounts.unlink`, `accounts.revoke`
  permission, a reason, audited; the staff guard applies).
- **Limits:** the launcher's endpoints are a fixed window per address (`Site:LinkPerMinute`, 60), as sign-in; update
  downloads have a per-key daily cap (`Site:UpdateDailyCap`, 20 starts; resumes, a range past the first byte, 10x).
- **The update channel serves only what downloads-add checked:** the envelope's signature is checked on the box with
  the release's public keys (`ssx3-ops web downloads-add`: tools/pc/release_manifest.py, openssl); the site reads the
  envelope with the launcher's own reader (form, canonical form, schema, paths, channel) from the folder
  `downloads/current` names at each request, and serves a zip only when that envelope names it and its size matches.
  The envelope is `no-store`, never in the output cache; a seq at or below the one in use is refused by both verbs.
- **No secret in a log:** no key, link code or user code in any log line (LinkTests: every category at Trace; the
  E2E site's own output). JSON errors only; nothing echoes a secret back.

## In place since WR (accounts and invites on the website)

- **Who may make an account is still the hub's call** (`POST /i/v1/accounts/redeem`: the device flow's invite rules,
  the game's name rules; bearer secret, writes on). The website only signs in what the hub made (V4): a Discord id
  with no account gets `/redeem`, never a session.
- **The Discord id stays on the server** while the tester redeems: in memory (`RedeemStore`, 10 minutes, at most
  2,000), found by a 128-bit random ticket in `__Host-ssx3web-redeem` (Secure, HttpOnly, Lax). No cookie holds the id
  and no page shows it. Made, banned or too many tries: the ticket and both cookies go.
- **The invite code is in no log, address or referrer:** an invite link's code moves into `__Host-ssx3web-invite`
  (Data Protection, 30 minutes) and the answer is a redirect to `/redeem` before anything renders; the form posts it
  (static SSR, antiforgery). The E2E checks both the site's and the hub's output for it.
- **Limits (V11):** the hub's (5 wrong codes per Discord id, then 10 minutes; the per-address invite bucket in alpha
  mode); the site's (10 submits per ticket, then a new Discord sign-in; `Site:RedeemPerMinute`, 10, per caller; the
  sign-in and page limits). A name is checked before a code is tried.
- **`/get` is public; its download is not:** the build, its facts, the guide and `/get/download/{id}` need a sign-in
  as before (tested signed out on the published site).
- **No new stored data:** the hub keeps what the game's sign-in kept; web.db is unchanged; the caller's address goes to
  the hub for its limit, in memory only.

## ASVS chapters (4.0 numbering)

- **V1 Architecture and threat modelling:** WEB.md 3 and 7's threat notes; level 1 walked in WB7c (ASVS.md).
- **V2 Authentication:** Discord OAuth (`identify` only, PKCE), no local passwords, a sign-in rate limit (WB2).
- **V3 Session management:** a `__Host-` cookie (Secure, HttpOnly, SameSite=Lax); players 8 hours sliding and 7 days
  at most, admins and staff 1 hour; status revalidated every 5 minutes (WB2); an admin circuit every minute (WB3a);
  sessions in web.db, ended on the server at sign-out (WB7c).
- **V4 Access control:** WB2: a player's pages and writes act on their own account only, checked on the server;
  WB3a: a permission per admin action read from web.db at each action, a fresh sign-in for destructive ones, staff
  management by the root admin only; WB3b: staff and the root admin's accounts acted on by the root admin only,
  Discord ids and Discord-matched searches behind `accounts.discord`; WB4: race and rider pages signed-in only until
  `Site:Public`, a profile's races hidden from others when its rider says so; WB5c: run moderation never on one's
  own runs, staff's by the root admin only.
- **V5 Validation, sanitisation and encoding:** rider names and crash texts render as text only (Razor's
  encoding; WB0, WB3c); planned for
  WB6: Markdig plus an allow-list sanitizer for news.
- **V6 Stored cryptography:** Data Protection keys on disk in the site's own folder, mode 0700, not encrypted at
  rest (Q-WEB10: file permissions for the alpha).
- **V7 Error handling and logging:** the error page (above); the site logs no IP addresses (ASP.NET Core's request
  logs are off at `Warning`); planned for WB1's deploy: journald, 14 days (`MaxRetentionSec`).
- **V8 Data protection:** public pages show rider names only; the data export on `/account` (WB2); a profile's
  recent races can be hidden (WB4, Q-WEB9); deletion requests carried out by an admin and the export's website part
  (WB7a, Q-WEB8).
- **V9 Communication:** Caddy terminates TLS (WEB.md 3.9); the site listens on loopback only.
- **V10 Malicious code:** the supply-chain checks (above).
- **V11 Business logic:** no state-changing GETs; an audit log entry for every admin write, refusals included
  (WB3a; WB3b's accounts and invites, WB3c's race ends and WB5c's run moderation go the same path).
- **V12 Files and resources:** not applicable while the site takes no uploads (none are planned).
- **V13 API and web service:** the internal API's bearer secret and the contract tests (WB1, above); `X-Actor` /
  `X-Reason` on every write (WB2).
- **V14 Configuration:** the headers and `/dev` gating (above); the secret on standard input (WB1, above; the hub
  does the same, so `/proc/PID/environ` holds nothing secret).
