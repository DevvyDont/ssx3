# tools/pc/brand: SSX3+'s logo, rank badges, level frames and banners

Original art for this project (2026-12-14, drawn with the user; logo B of the first round): hand-drawn SVG in the
website's Hub colours. No game art, no Electronic Arts logo or trademark artwork. The game's exe takes its icon from
here (`tools/pc/win_icon.py`, round DF); the launcher and the website are to reuse the same files.

| File | What |
|---|---|
| `ssx3plus_icon.svg` | the full logo (64 pixels and up): the source |
| `ssx3plus_icon_small.svg` | the simplified badge (16 to 48 pixels): the source |
| `ssx3plus_<N>.png` | renderings: N = 16, 24, 32, 48 (the badge), 64, 128, 256, 512 (the full logo); RGBA |
| `ssx3plus_wordmark.png` | the wordmark, 1200 x 400 |
| `make_logo.py` | drew the SVGs and rendered the PNGs (headless Chromium, which has the fonts) |
| `make_ranks.py` | round R5A: the rank badges, the level frames and the banners (below) |

The exe's .ico packs 16, 24, 32, 48, 64 and 256 (`win_icon.py`): to change the icon, replace those PNGs (and their
sources); the next Windows build packs them again.

**Fonts:** the "3+" and the wordmark are set in Saira's black italic (The Saira Project Authors), under the SIL Open
Font License 1.1; make_logo.py's other drafts also use Audiowide (Astigmatic), OFL 1.1 too. Their licence texts:
web/src/Ssx3Web/wwwroot/fonts/OFL-Saira.txt and OFL-Audiowide.txt. The SVGs name the fonts and embed none; the PNGs
are renderings, which the OFL allows. The art itself is this repository's licence.

## The ranks' badges, the level frames and the banners (round R5A)

`make_ranks.py` (pure Python, no network, about a second) is their one source: flat shapes, drawn in code, in the
Hub colours. Run it after any change, then commit what it writes:

- `web/src/Ssx3Web/wwwroot/art/ranks/<tier>-<1|2|3>.svg` (I, II, III), `champion.svg`, `unranked.svg`;
  `art/frames/<id>.svg` (plain, powder ... peak) and `star.svg`; `art/banners/<0-9>.svg`. Every one is listed in
  web/ART.md (`--art-list` prints the lines).
- `pc/ui/uiart.inc`: the same pictures rasterised by the script itself (16 sub-rows, exact coverage across), packed
  into one 1024-wide RGBA page at the sizes the hub draws (frames 30 / 60 / 120 px, badges 32 / 64, the star 16 /
  32), as a base64 PNG; the frames' names, levels and fallback colours; the banners' two colours. pc/ui/uiassets.cpp
  decodes it into the UI atlas's rows 2048 and up (`PcUiArt`, `PcUiArtFrame`, `PcUiArtBanner`: pc/ui/ui.h).
- `--sheet OUT.png` also writes the packed page as a PNG, to look at.

The badges: a pointy-top hexagon in the tier's metal, light from the left, an emblem per tier (Bronze one peak,
Silver two, Gold three, Platinum three under a sun, Diamond a gem, Champion a crown of peaks with a star), and three
pips filled by the division (III one, II two, I three). The frames: a flat-top hexagon whose middle stays dark for
the white level number, with a mark per frame (Powder puffs, Ice facets, Glacier a double edge, Aurora a green to
violet rim, Summit an orange peak on top, Storm a bolt, Avalanche a white rim with blocks, Cornice a lip, Couloir a
chute, Peak white and gold with a star); past level 100 a star pip. Banners 0-5 are the hub's six slot colours,
6-9 (levels 15, 25, 35, 45) two-colour gradients.
