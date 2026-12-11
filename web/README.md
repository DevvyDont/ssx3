# web/: the SSX 3 Online website

The website for this fork's online play: public pages (status, leaderboards, race results, rider profiles) and an
admin panel, served beside the online hub. Its design is [docs/online/WEB.md](../docs/online/WEB.md); code
comments cite it as "WEB.md" with a section number.

**Status:** round WB0, the foundation: the toolchain, the solution, CI, the design tokens, the fonts, and the Hub
component set with its gallery. Round WB1 (in progress): the hub's internal API, its contract and client; then the
site's shell, `/` and `/status`, and the deploy. The rest comes in rounds WB2-WB7 (WEB.md 10).

A fan project, not affiliated with or endorsed by Electronic Arts. The site ships no game data: no textures,
fonts, logos, portraits or screenshots from any disc. Its art is original SVG.

## Stack

- ASP.NET Core and Blazor on **.NET 11** (SDK 11.0.101, pinned in `build.sh` and `global.json`). Public pages are
  static server rendering; the admin panel will be Interactive Server.
- The online hub is the only source of truth. The site reaches it over an internal API on a Unix socket
  (WEB.md 3.5; `contracts/internal-api.json`, from docs/online/HUB.md section 40); the browser never calls the hub.
- Tests: xUnit v3 on Microsoft.Testing.Platform, bUnit for components, Playwright (Chromium) with axe-core for
  pages.

## Build, run, test

Everything goes through `build.sh`. It fetches the pinned SDK into the shared toolchain folder (DEPS, from
`tools/pc/env.sh`), checks its sha512, and never installs anything system-wide.

```sh
web/build.sh sdk         # once: the pinned .NET SDK
web/build.sh build       # Release; warnings are errors
web/build.sh test        # unit and component tests, then the contract tests
web/build.sh contract    # the internal API's contract against the real hub (tools/online/hub_stub.py; python3)
web/build.sh browsers    # once: Playwright's Chromium (and any missing system libraries, without sudo)
web/build.sh publish     # the site as the box runs it (bin/Release/net11.0/publish)
web/build.sh release     # a release for the box: web/out/ID.tar.gz (web/deploy/README.md)
web/build.sh e2e         # browser tests: axe on every page, the CSP, the live dialogs; saves page snapshots
web/build.sh run         # the site in Development on http://127.0.0.1:5280
web/build.sh ci          # what CI runs (.github/workflows/web.yml)
```

The component gallery is at `/dev/gallery` (Development only; `/dev/*` is a 404 in every other environment). The
browser tests save full-page snapshots of every page they check (1440 and 390 px; `-hub` when the Production site
read the fixture hub) to `web/TestResults/gallery/`.

After changing a package version, run `web/build.sh restore` and commit the updated `packages.lock.json` files: CI
restores in locked mode. `web/build.sh vuln` fails on any vulnerable package, direct or transitive.

## Layout

```
web/
  build.sh, global.json             the toolchain
  Directory.Build.props             shared settings (nullable, warnings as errors, lock files)
  Directory.Packages.props          every package version, central and transitively pinned
  Ssx3Web.slnx
  contracts/internal-api.json       the hub's internal API (OpenAPI 3.1); contracts/README.md says how it's checked
  src/Ssx3Web.Hub/                  the internal API's client: the socket, the secret, typed replies, the status cache
  src/Ssx3Web/
    Program.cs, SecurityHeaders.cs  the pipeline and the headers (CSP and friends)
    Components/App.razor, Routes.razor
    Components/Layout/              the site layout, the reconnect dialog
    Components/Hub/                 the Hub component set (WEB.md 6.5): panels, plates, buttons, rows, cards, ...
    Components/Pages/               the pages; Dev/ holds the gallery
    wwwroot/css/tokens.css          the design tokens (WEB.md 6.3)
    wwwroot/css/hub.css             the components' styles
    wwwroot/fonts/                  Audiowide and Saira (SIL OFL 1.1; licences beside them)
  tests/Ssx3Web.Components.Tests/   unit and bUnit tests
  tests/Ssx3Web.Contract.Tests/     the contract against the real hub on its fixture (HUB.md 40.7)
  tests/Ssx3Web.E2E/                Playwright + axe tests
  tests/Shared/                     the hub on its fixture, for both
  deploy/                           the website on the alpha VPS: the unit, install-web.sh, ssx3-web-ops, web.caddy
  tools/fonts.sh                    rebuilds wwwroot/fonts from the pinned upstream files
  ART.md, SECURITY.md               every asset's origin; the security checklist
```

## Rules for code here

- **The CSP is strict** (`SecurityHeaders.cs`): no inline scripts, no `style` attributes, no `on*` handlers. Style
  with classes in `hub.css`; script goes in `.js` files under `wwwroot/` or colocated `.razor.js` modules. The
  browser tests fail on any CSP violation.
- **Accessibility:** WCAG 2.2 AA (WEB.md 6.6). Every page goes through axe at desktop and phone widths, with no
  sideways scrolling. Text on the orange focus box is white.
- **Never commit** hostnames, IP addresses, the domain, Discord ids, personal data, secrets or invite codes.
  Configuration comes from the server's environment files at run time (WEB.md 3.8); examples use `example.invalid`.
  The hub's fixture (HUB.md 40.7) is made up, its ids too; tests make a fresh random secret each run.
- Source text is ASCII (use entities or `\u` escapes) and lines stay within 120 columns.

## Fonts

`wwwroot/fonts/` holds Audiowide (Astigmatic) and Saira (The Saira Project Authors), both under the SIL Open Font
License 1.1 (`OFL-*.txt`). Audiowide's licence reserves its name, so it is served as the unmodified upstream file.
Saira is instanced and subset to Latin (WOFF2), which its licence allows. `tools/fonts.sh` rebuilds both from the
pinned google/fonts commit and checks each source's sha256. `ART.md` lists every asset the site serves and its
origin; a test fails the build on any file it doesn't list.
