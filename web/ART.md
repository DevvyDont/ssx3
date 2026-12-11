# web/: every asset and its origin

The site ships no game data: no textures, fonts, logos, portraits, course pictures, sounds or screenshots from any
disc, and no Electronic Arts art (docs/online/WEB.md 6.2, D-WEB8). Every file under `src/Ssx3Web/wwwroot/` other
than the site's own CSS and JavaScript is listed here with its origin. A test fails the build on any file that is
not (`tests/Ssx3Web.Components.Tests/ArtListTests.cs`).

Each entry: the path under `wwwroot/`, its origin, its licence.

- `favicon.svg`: original, drawn for this site (round WB0): the level hexagon with an orange slash. This
  repository's licence.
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
