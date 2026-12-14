# tools/pc/brand: SSX3+'s logo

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

The exe's .ico packs 16, 24, 32, 48, 64 and 256 (`win_icon.py`): to change the icon, replace those PNGs (and their
sources); the next Windows build packs them again.

**Fonts:** the "3+" and the wordmark are set in Saira's black italic (The Saira Project Authors), under the SIL Open
Font License 1.1; make_logo.py's other drafts also use Audiowide (Astigmatic), OFL 1.1 too. Their licence texts:
web/src/Ssx3Web/wwwroot/fonts/OFL-Saira.txt and OFL-Audiowide.txt. The SVGs name the fonts and embed none; the PNGs
are renderings, which the OFL allows. The art itself is this repository's licence.
