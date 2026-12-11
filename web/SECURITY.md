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
  over 8 MiB refused; a reply the site can't read is an error, never a guess. The site writes nothing to the hub in
  WB1 (writes stay off on the hub: `SSX3_INTERNAL_WRITES`).
- **The contract** (`contracts/internal-api.json`): every hub reply the site reads is checked field by field against
  the real hub in CI (`build.sh contract`); a field the contract doesn't list fails.
- **HSTS from the app** (`max-age` 180 days) outside Development, over HTTPS only: Caddy forwards the scheme
  (`X-Forwarded-Proto`), believed from loopback only (the forwarded-headers default). The browser tests check both.
- **`/healthz`** answers a loopback `Host` only (`RequireHost`), so it is never served through Caddy;
  `web.caddy` refuses the path too. It says "ok" and the hub's state, nothing else.
- **`/robots.txt`** disallows everything until WB7, beside the `noindex` meta and the app's `X-Robots-Tag` (the app
  sends it: the box's Caddy 2.6.2 never sent the Caddyfile's `header >X-Robots-Tag`). No `Server` header from Kestrel.
- **No cookies on public pages:** the browser tests check every WB1 page for `Set-Cookie`.
- **The legal pages** (`/legal/privacy`, `/legal/terms`, `/legal/notices`): the privacy page lists exactly what the
  alpha stores (WEB.md section 2, "Privacy"); the terms carry the 13+ line.

## ASVS chapters (4.0 numbering)

- **V1 Architecture and threat modelling:** WEB.md 3 and 7's threat notes; review at WB7.
- **V2 Authentication:** planned for WB2: Discord OAuth (`identify` only), no local passwords, a sign-in rate limit.
- **V3 Session management:** planned for WB2: a `__Host-` cookie (Secure, HttpOnly, SameSite=Lax); players 8 hours
  sliding and 7 days at most, admins 1 hour idle; status and roles revalidated every 5 minutes.
- **V4 Access control:** planned for WB2-WB3: a policy per action, checked on the server; a fresh sign-in for
  destructive admin actions.
- **V5 Validation, sanitisation and encoding:** rider names render as text only (the WB0 components); planned for
  WB6: Markdig plus an allow-list sanitizer for news.
- **V6 Stored cryptography:** planned for WB2: Data Protection keys on disk, mode 0700 (Q-WEB10: encrypted at rest
  or not).
- **V7 Error handling and logging:** the error page (above); the site logs no IP addresses (ASP.NET Core's request
  logs are off at `Warning`); planned for WB1's deploy: journald, 14 days (`MaxRetentionSec`).
- **V8 Data protection:** public pages show rider names only; planned for WB2-WB7: data export and deletion.
- **V9 Communication:** Caddy terminates TLS (WEB.md 3.9); the site listens on loopback only.
- **V10 Malicious code:** the supply-chain checks (above).
- **V11 Business logic:** planned for WB3-WB5: no state-changing GETs; an audit log entry for every admin write.
- **V12 Files and resources:** not applicable while the site takes no uploads (none are planned).
- **V13 API and web service:** the internal API's bearer secret and the contract tests (WB1, above); `X-Actor` /
  `X-Reason` on writes from WB3.
- **V14 Configuration:** the headers and `/dev` gating (above); the secret on standard input (WB1, above; the hub
  does the same, so `/proc/PID/environ` holds nothing secret).
