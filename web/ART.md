# web/: every asset and its origin

The site ships no game data: no textures, fonts, logos, portraits, course pictures, sounds or screenshots from any
disc, and no Electronic Arts art (docs/online/WEB.md 6.2, D-WEB8). Every file under `src/Ssx3Web/wwwroot/` other
than the site's own CSS and JavaScript is listed here with its origin. A test fails the build on any file that is
not (`tests/Ssx3Web.Components.Tests/ArtListTests.cs`).

Each entry: the path under `wwwroot/`, its origin, its licence.

- `art/brand/ssx3plus_16.png`: SSX3+'s logo, the simplified badge at 16 pixels (round WHB: the site's icon). A copy
  of the fork's `tools/pc/brand/` rendering: original art drawn for this project (2026-12-14,
  `tools/pc/brand/make_logo.py`; no game art, no Electronic Arts logo). Its "3+" is set in Saira's black italic (SIL
  OFL 1.1; a rendering, which the OFL allows). This repository's licence.
- `art/brand/ssx3plus_32.png`: the same badge at 32 pixels (the site's icon, the header's badge). As above.
- `art/brand/ssx3plus_48.png`: the same badge at 48 pixels (an icon, the header's badge on a 1.5x screen). As above.
- `art/brand/ssx3plus_64.png`: SSX3+'s full logo at 64 pixels (the header's badge on a 2x screen). As above.
- `art/brand/ssx3plus_128.png`: the full logo at 128 pixels (home's badge). As above.
- `art/brand/ssx3plus_256.png`: the full logo at 256 pixels (home's badge on a 2x screen, the touch icon). As above.
- `art/backdrop-mountains.svg`: original (round WB0): the page backdrop's mountain line. This repository's licence.
- `art/tracks/generic.svg`: original (round WB0): a generic course illustration for track cards. This repository's
  licence.
- `art/tracks/snow-jam.svg`: original (round WB5b), drawn by `tools/track_art.py`: Snow Jam. This repository's licence.
- `art/tracks/metro-city.svg`: original (round WB5b), drawn by `tools/track_art.py`: Metro-City. This repository's licence.
- `art/tracks/ruthless-ridge.svg`: original (round WB5b), drawn by `tools/track_art.py`: Ruthless Ridge. This repository's licence.
- `art/tracks/intimidator.svg`: original (round WB5b), drawn by `tools/track_art.py`: Intimidator. This repository's licence.
- `art/tracks/gravitude.svg`: original (round WB5b), drawn by `tools/track_art.py`: Gravitude. This repository's licence.
- `art/tracks/r-and-b.svg`: original (round WB5b), drawn by `tools/track_art.py`: R&B. This repository's licence.
- `art/tracks/style-mile.svg`: original (round WB5b), drawn by `tools/track_art.py`: Style Mile. This repository's licence.
- `art/tracks/kick-doubt.svg`: original (round WB5b), drawn by `tools/track_art.py`: Kick Doubt. This repository's licence.
- `art/tracks/crows-nest.svg`: original (round WB5b), drawn by `tools/track_art.py`: Crow's Nest. This repository's licence.
- `art/tracks/launch-time.svg`: original (round WB5b), drawn by `tools/track_art.py`: Launch Time. This repository's licence.
- `art/tracks/much-2-much.svg`: original (round WB5b), drawn by `tools/track_art.py`: Much-2-Much. This repository's licence.
- `art/tracks/the-junction.svg`: original (round WB5b), drawn by `tools/track_art.py`: The Junction. This repository's licence.
- `art/tracks/schizophrenia.svg`: original (round WB5b), drawn by `tools/track_art.py`: Schizophrenia. This repository's licence.
- `art/tracks/perpendiculous.svg`: original (round WB5b), drawn by `tools/track_art.py`: Perpendiculous. This repository's licence.
- `art/tracks/happiness.svg`: original (round WB5b), drawn by `tools/track_art.py`: Happiness. This repository's licence.
- `art/tracks/ruthless.svg`: original (round WB5b), drawn by `tools/track_art.py`: Ruthless. This repository's licence.
- `art/tracks/the-throne.svg`: original (round WB5b), drawn by `tools/track_art.py`: The Throne. This repository's licence.
- `art/tracks/peak-1.svg`: original (round WB5b), drawn by `tools/track_art.py`: Peak 1. This repository's licence.
- `art/tracks/peak-2.svg`: original (round WB5b), drawn by `tools/track_art.py`: Peak 2. This repository's licence.
- `art/tracks/all-peak.svg`: original (round WB5b), drawn by `tools/track_art.py`: All Peak. This repository's licence.
- `fonts/Audiowide-Regular.ttf`: Audiowide by Astigmatic, from google/fonts, unmodified (its licence reserves the
  name). SIL OFL 1.1.
- `fonts/OFL-Audiowide.txt`: Audiowide's licence, from google/fonts.
- `fonts/Saira-Latin.woff2`: Saira by The Saira Project Authors (Omnibus-Type), from google/fonts, instanced and
  subset to Latin (`tools/fonts.sh`). SIL OFL 1.1.
- `fonts/Saira-Latin-Italic-800.woff2`: Saira Italic, from google/fonts: the 800 instance, subset to Latin
  (`tools/fonts.sh`). SIL OFL 1.1.
- `fonts/OFL-Saira.txt`: Saira's licence, from google/fonts.

`tools/fonts.sh` pins the google/fonts commit and checks each source file's sha256.
