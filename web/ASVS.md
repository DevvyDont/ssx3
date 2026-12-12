# ASVS walk-through (round WB7c)

The website (`web/`) against the [OWASP Application Security Verification Standard 4.0.3](https://github.com/OWASP/ASVS/tree/v4.0.3),
level 1: all 128 of its requirements, each in a few words of our own (the standard's text is OWASP's, CC BY-SA
4.0: read it there), with where the site meets it. Walked on 2026-12-11, before going public (WEB.md 10, WB7). Its
level 1 has no requirement in V1; V1's notes are WEB.md 3 and 7. The hub's own API is the game session's (HUB.md); it
counts here only where the site depends on it.

**Status:** Met; N/A (nothing on the site it applies to); Partly; Gap (open, with the way out). In all: Gap 1, Met 89, N/A 37, Partly 1.

**The security review** (WB7's changes, 2026-12-11, by a separate reviewer): no high or medium findings; its two low
ones (an IPv6 caller stepping through its /64 past the limits; the deletion Close reason reaching the rider unannounced)
and one bug (a page saying the hub didn't answer could be cached, a race page for a day) are fixed in WB7c
(SECURITY.md).

**The gap:** V8.3.3, the game's first sign-in shows no terms or privacy notice and asks no agreement (game side).
V4.3.1 (staff 2FA) closed in round WB9: the user chose to require it (Q-WEB15). **Partly:** V14.5.1, nothing alerts on unexpected methods.

## V2 Authentication

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V2.1.1 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.2 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.3 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.4 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.5 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.6 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.7 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.8 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.9 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.10 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.11 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.1.12 | Password rules | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.2.1 | Anti-automation against credential attacks | Met | No credentials to guess; sign-in limited per caller (30 a minute), pages per caller (WB7c, 429 page; E2E). |
| V2.2.2 | Weak authenticators only as a second factor | N/A | No SMS or email authenticators. |
| V2.2.3 | Notice after authentication details change | N/A | The site changes no authentication details; Discord notifies its own. |
| V2.3.1 | Random initial codes | Met | The one initial code is an invite, made by the hub (random, shown once, never logged: WB3b). |
| V2.5.1 | No recovery secret in clear text | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.5.2 | No hints or secret questions | Met | None exist. |
| V2.5.3 | Recovery doesn't reveal the password | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.5.4 | No shared or default accounts | Met | The root admin is one Discord id in the box's config; staff are named accounts (web.db). |
| V2.5.5 | Notice when a factor changes | N/A | No factors on the site: Discord's. |
| V2.5.6 | Secure recovery paths | N/A | No passwords: sign-in is Discord's OAuth (`identify`, PKCE); the site keeps no credential. |
| V2.7.1 | No clear-text out-of-band authenticators | N/A | No out-of-band or one-time codes: Discord signs the rider in. |
| V2.7.2 | Out-of-band codes expire | N/A | No out-of-band or one-time codes: Discord signs the rider in. |
| V2.7.3 | Out-of-band codes used once | N/A | No out-of-band or one-time codes: Discord signs the rider in. |
| V2.7.4 | Out-of-band channel secure | N/A | No out-of-band or one-time codes: Discord signs the rider in. |
| V2.8.1 | One-time passwords expire | N/A | No out-of-band or one-time codes: Discord signs the rider in. |

## V3 Session Management

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V3.1.1 | No session token in URLs | Met | The session is a cookie only. |
| V3.2.1 | New session at sign-in | Met | A new ticket and a new web.db session id at each sign-in (WB7c). |
| V3.2.2 | Session tokens with 64+ bits of entropy | Met | The ticket is Data Protection-encrypted; the session id is 128 random bits (WB7c). |
| V3.2.3 | Session kept in a secure cookie | Met | `__Host-ssx3web`: Secure, HttpOnly, SameSite=Lax, path /. |
| V3.3.1 | Signing out ends the session | Met | WB7c: signing out ends the web.db session; a copied cookie stops working at once (E2E). |
| V3.3.2 | Re-authentication after idle and periodically | Met | Players 8 h idle and 7 days at most; staff 1 h idle; the hub re-checked every 5 min (WB2), the panel's circuit every minute (WB3a). |
| V3.4.1 | Session cookie Secure | Met | SecurePolicy Always (E2E checks the attributes). |
| V3.4.2 | Session cookie HttpOnly | Met | As above. |
| V3.4.3 | Session cookie SameSite | Met | Lax (Discord's callback is a top-level GET). |
| V3.4.4 | Session cookie `__Host-` prefix | Met | `__Host-ssx3web`. |
| V3.4.5 | Cookie path when sharing a domain | Met | Host-only on the site's own name; the hub's API on the same name sets no cookies. |
| V3.7.1 | A full session or re-authentication before sensitive actions | Met | Destructive admin actions need a sign-in from the last 15 min, a reason and a typed name (WB3a); a rider's deletion request needs the name typed (WB7a). |

## V4 Access Control

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V4.1.1 | Access control on the server | Met | Policies and per-action permission checks on the server (web.db at each action); the menus only hide. |
| V4.1.2 | Access attributes not editable by users | Met | Roles from web.db and the box's root id; the cookie's role only shapes menus (WB3a). |
| V4.1.3 | Least privilege | Met | Per-action permissions, presets, staff guarded (WB3a/b). |
| V4.1.5 | Access control fails securely | Met | web.db unreadable: no staff access, and no signed-in session (WB7c). |
| V4.2.1 | No insecure direct object references | Met | A rider's pages and writes use the session's account id, never a form's; admin targets need the action's permission. |
| V4.2.2 | Anti-CSRF | Met | Blazor antiforgery on every form, SameSite=Lax, .NET 11's fetch-metadata check (E2E: forged posts refused). |
| V4.3.1 | Multi-factor authentication for admin interfaces | Met | Round WB9 (Q-WEB15): staff and the root admin get the panel only when Discord reported `mfa_enabled` true at their sign-in (scope identify; missing reads as off). `StaffAccess` reads it from the signed cookie at every page and action; without it the panel says how to get in (component and E2E tests). |
| V4.3.2 | No directory browsing | Met | None configured; static files come from the build's asset manifest only. |

## V5 Validation, Sanitization and Encoding

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V5.1.1 | HTTP parameter pollution | Met | Parameters bound by source (`SupplyParameterFromQuery` / `Form`), one value each. |
| V5.1.2 | Mass assignment | Met | Forms bind named fields only; no model binding of entities. |
| V5.1.3 | Positive input validation | Met | Allow-lists: rider names, slugs, board ids, download ids, run keys, reasons (1-200, no control characters). |
| V5.1.4 | Typed, schema-checked structured data | Met | Typed records; the hub's replies against `web/contracts/internal-api.json` (contract tests). |
| V5.1.5 | Redirects to allow-listed places only | Met | `LocalUrl`: local paths only (no scheme, no `//`). |
| V5.2.1 | HTML from editors sanitized | Met | News: Markdig without raw HTML, then an allow-list HtmlSanitizer (WB6a; tests parse the output). |
| V5.2.2 | Unstructured data limited | Met | Lengths and characters checked: reasons, notes, news (20,000), guide (64 KiB). |
| V5.2.3 | Mail injection | N/A | The site sends no mail. |
| V5.2.4 | No eval or dynamic code | Met | None; the CSP allows scripts from the site only. |
| V5.2.5 | Template injection | Met | Razor is compiled; no input becomes a template. |
| V5.2.6 | SSRF | Met | Outbound only to the hub's socket and Discord's fixed URLs, never a URL from input. |
| V5.2.7 | User SVG | N/A | No user SVG: the track art is the site's own (ART.md). |
| V5.2.8 | User Markdown and templates sandboxed | Met | News Markdown as V5.2.1; only staff with `news` write it. |
| V5.3.1 | Context-right output encoding | Met | Razor encodes; `MarkupString` only for the sanitized news HTML. |
| V5.3.2 | Encoding keeps Unicode | Met | UTF-8 throughout. |
| V5.3.3 | XSS protection | Met | As V5.3.1, plus the CSP (no inline scripts). |
| V5.3.4 | Parameterized queries | Met | Every web.db query uses parameters (Microsoft.Data.Sqlite). |
| V5.3.5 | Encoding where no parameterization | Met | Hub requests escape path segments and headers (X-Reason). |
| V5.3.6 | JSON injection | Met | System.Text.Json writes and reads; no string-built JSON from input. |
| V5.3.7 | LDAP injection | N/A | No LDAP. |
| V5.3.8 | OS command injection | Met | The site runs no commands. The box's ops script checks its inputs (downloads-add). |
| V5.3.9 | File inclusion | Met | Files by fixed paths: the build in `downloads/current`, art by allow-listed slug. |
| V5.3.10 | XPath and XML injection | N/A | No XML. |
| V5.5.1 | Serialized objects protected | Met | The only serialized object the browser holds is the encrypted, signed ticket. |
| V5.5.2 | XML parsers restricted | N/A | No XML parsing. |
| V5.5.3 | Untrusted deserialization | Met | Typed JSON from the hub only (source-generated); nothing from browsers. |
| V5.5.4 | JSON.parse, not eval | Met | The site's own scripts are Blazor's. |

## V6 Stored Cryptography

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V6.2.1 | Cryptography fails securely | Met | ASP.NET Core Data Protection (authenticated encryption). |

## V7 Error Handling and Logging

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V7.1.1 | No credentials or tokens logged | Met | No secrets, tokens, invite codes or Discord ids in logs (WB1/WB3b). |
| V7.1.2 | No other sensitive data logged | Met | No IP addresses; reasons only in the audit log. |
| V7.4.1 | A generic error message | Met | WB7c: the status page says not found, too many requests, or something went wrong; no details. |

## V8 Data Protection

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V8.2.1 | Anti-caching for sensitive data | Met | Signed-in answers `no-store` (WB2); the output cache stores anonymous answers only (WB7b). |
| V8.2.2 | No sensitive data in browser storage | Met | Only the encrypted session cookie; no localStorage. |
| V8.2.3 | Client data cleared at session end | Met | Signing out deletes the cookie and ends the session; pages are `no-store`. |
| V8.3.1 | Sensitive data not in query strings | Met | Query strings hold page numbers, filters and a return path only. |
| V8.3.2 | Users can export and delete their data | Met | Export (hub and web.db) and the deletion request (WB7a). |
| V8.3.3 | Clear language and opt-in consent | Gap (game side) | The privacy and terms pages exist; the game's first sign-in shows neither and asks no agreement (13+). The game session is raising it with the user. |
| V8.3.4 | Sensitive data identified, with a policy | Met | WEB.md section 2's privacy row and the privacy page. |

## V9 Communication

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V9.1.1 | TLS everywhere, no fallback | Met | Caddy: HTTP answers 308 to HTTPS; HSTS 180 days with subdomains (WB7c). |
| V9.1.2 | Strong cipher suites only | Met | Checked live 2026-12-11: ECDHE with AES-GCM on TLS 1.2; TLS 1.3's suites. |
| V9.1.3 | TLS 1.2 and 1.3 only | Met | Checked live 2026-12-11: TLS 1.0 and 1.1 refused. |

## V10 Malicious Code

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V10.3.1 | Signed updates over secure channels | N/A | The website doesn't update itself (the launcher's signed manifest is later: TODO.md). |
| V10.3.2 | Integrity: no code from untrusted sources | Met | No CDN; scripts from the site, by fingerprinted URLs; the CSP enforces it. |
| V10.3.3 | No subdomain takeover | Met (box) | One name, pointing at the user's own VPS; no dangling records known. The user's DNS. |

## V11 Business Logic

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V11.1.1 | Business flows in order | Met | Sign-in's OAuth state, PKCE and correlation cookie (WB2). |
| V11.1.2 | Business flows at human speed | Met | Sign-in and page limits; the hub's rename cooldown. |
| V11.1.3 | Per-user limits on business actions | Met | The hub's rules (rename cooldown, one open deletion request). |
| V11.1.4 | Anti-automation against excess calls | Met | WB7c: a per-caller page limit (token bucket, in memory; an IPv6 caller by its /64); the output cache for strangers (WB7b). |
| V11.1.5 | Business-risk limits | Met | WEB.md section 7's threat notes; staff guards; reversible moderation. |

## V12 Files and Resources

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V12.1.1 | No large files filling storage | N/A | No uploads. The build download is added on the box by root, size-checked. |
| V12.3.1 | User filenames not used for paths | Met | The download's id is compared with the build in use, never used as a path. |
| V12.3.2 | User filenames can't touch local files | Met | As V12.3.1. |
| V12.3.3 | User filenames can't fetch remote files | N/A | No user filenames. |
| V12.3.4 | No reflective file download | Met | Fixed names: `ssx3-online-account.json`, the build's own zip name. |
| V12.3.5 | File metadata not passed to the OS | N/A | No user files. |
| V12.4.1 | Untrusted files outside the web root | N/A | No untrusted files. The build zip is outside the app, mounted read-only. |
| V12.4.2 | Untrusted files scanned | N/A | No uploads. |
| V12.5.1 | Only known file types served | Met | MapStaticAssets serves the build's own asset manifest only. |
| V12.5.2 | Uploads never run as HTML | N/A | No uploads. |
| V12.6.1 | An allow list for outbound requests | Met | The hub socket and Discord's URLs, from config. |

## V13 API and Web Service

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V13.1.1 | One parser for URIs and files | Met | One stack (ASP.NET Core) behind Caddy. |
| V13.1.3 | No secrets in API URLs | Met | The internal API's secret is a header, read from standard input at start. |
| V13.2.1 | Only valid HTTP methods | Met | Endpoints map their method; others 405. |
| V13.2.2 | JSON schema validation | Met | The site accepts no JSON; the hub's replies are contract-tested. |
| V13.2.3 | CSRF on cookie-authenticated services | Met | The cookie endpoints are GETs without side effects (export, download count) and the antiforgery-checked sign-out POST. |
| V13.3.1 | XSD validation | N/A | No XML. |

## V14 Configuration

| # | Requirement (in short) | Status | Evidence |
|---|---|---|---|
| V14.2.1 | Components up to date | Met | Central versions with lock files; CI fails on a vulnerable package; .NET 11.0.1. |
| V14.2.2 | Unneeded features removed | Met | The gallery and dev paths answer in Development only. |
| V14.2.3 | SRI for external assets | N/A | No external assets: fonts and scripts are self-hosted. |
| V14.3.2 | Debug modes off in production | Met | Production environment; no developer exception page. |
| V14.3.3 | No version details in answers | Met | No Server header (Kestrel's off; checked live 2026-12-11). |
| V14.4.1 | Content-Type with a charset | Met | text/html; charset=utf-8 and the like. |
| V14.4.2 | API answers as attachments | Met | The export and the download carry Content-Disposition: attachment. |
| V14.4.3 | A Content Security Policy | Met | default-src 'self', no inline scripts, frame-ancestors 'none' (WB0). |
| V14.4.4 | X-Content-Type-Options: nosniff | Met | On every answer (E2E). |
| V14.4.5 | HSTS on every answer | Met | 180 days with includeSubDomains (WB7c). |
| V14.4.6 | A Referrer-Policy | Met | no-referrer. |
| V14.4.7 | Not embeddable by other sites | Met | X-Frame-Options DENY and frame-ancestors 'none'. |
| V14.5.1 | Only the methods in use; alerts on others | Partly | Unmapped methods get 405; nothing alerts on them. |
| V14.5.2 | Origin not used for access control | Met | Origin and fetch metadata feed only the CSRF check. |
| V14.5.3 | A strict CORS allow list | Met | No CORS: no Access-Control-Allow-Origin anywhere. |
