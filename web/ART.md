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
- `art/tracks/generic.svg`: original (round WB0): a generic course illustration, a course's picture where the box has
  no shot and no illustration is drawn (round WT: the track cards went with the track pages). This repository's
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

The ranks' badges, the level frames and the profile banners (round R5A): original, drawn by
`tools/pc/brand/make_ranks.py` (pure Python, flat shapes; the same script makes the game's copies, `pc/ui/uiart.inc`).
This repository's licence. Round LM: the divisions count upward (I one pip, III three: the tier's best); the pictures
are R5A's, only their numbers moved.

- `art/frames/plain.svg`: original (round R5A): the Plain level frame.
- `art/frames/powder.svg`: original (round R5A): the Powder level frame.
- `art/frames/ice.svg`: original (round R5A): the Ice level frame.
- `art/frames/glacier.svg`: original (round R5A): the Glacier level frame.
- `art/frames/aurora.svg`: original (round R5A): the Aurora level frame.
- `art/frames/summit.svg`: original (round R5A): the Summit level frame.
- `art/frames/storm.svg`: original (round R5A): the Storm level frame.
- `art/frames/avalanche.svg`: original (round R5A): the Avalanche level frame.
- `art/frames/cornice.svg`: original (round R5A): the Cornice level frame.
- `art/frames/couloir.svg`: original (round R5A): the Couloir level frame.
- `art/frames/peak.svg`: original (round R5A): the Peak level frame.
- `art/ranks/bronze-1.svg`: original (round R5A): the Bronze I rank badge.
- `art/ranks/bronze-2.svg`: original (round R5A): the Bronze II rank badge.
- `art/ranks/bronze-3.svg`: original (round R5A): the Bronze III rank badge.
- `art/ranks/silver-1.svg`: original (round R5A): the Silver I rank badge.
- `art/ranks/silver-2.svg`: original (round R5A): the Silver II rank badge.
- `art/ranks/silver-3.svg`: original (round R5A): the Silver III rank badge.
- `art/ranks/gold-1.svg`: original (round R5A): the Gold I rank badge.
- `art/ranks/gold-2.svg`: original (round R5A): the Gold II rank badge.
- `art/ranks/gold-3.svg`: original (round R5A): the Gold III rank badge.
- `art/ranks/platinum-1.svg`: original (round R5A): the Platinum I rank badge.
- `art/ranks/platinum-2.svg`: original (round R5A): the Platinum II rank badge.
- `art/ranks/platinum-3.svg`: original (round R5A): the Platinum III rank badge.
- `art/ranks/diamond-1.svg`: original (round R5A): the Diamond I rank badge.
- `art/ranks/diamond-2.svg`: original (round R5A): the Diamond II rank badge.
- `art/ranks/diamond-3.svg`: original (round R5A): the Diamond III rank badge.
- `art/ranks/champion.svg`: original (round R5A): the Champion badge.
- `art/ranks/unranked.svg`: original (round R5A): the unranked badge (placement, none).
- `art/frames/star.svg`: original (round R5A): the star past level 100.
- `art/banners/0.svg`: original (round R5A): profile banner 0.
- `art/banners/1.svg`: original (round R5A): profile banner 1.
- `art/banners/2.svg`: original (round R5A): profile banner 2.
- `art/banners/3.svg`: original (round R5A): profile banner 3.
- `art/banners/4.svg`: original (round R5A): profile banner 4.
- `art/banners/5.svg`: original (round R5A): profile banner 5.
- `art/banners/6.svg`: original (round R5A): profile banner 6.
- `art/banners/7.svg`: original (round R5A): profile banner 7.
- `art/banners/8.svg`: original (round R5A): profile banner 8.
- `art/banners/9.svg`: original (round R5A): profile banner 9.

The achievements' art (round ACART): original, drawn by `tools/pc/brand/make_rewards.py` (pure Python, flat shapes; the
same script makes the game's copies, `pc/ui/uirewards.inc`). This repository's licence. A nameplate and a loading card
are borders in nine slices, for `border-image` (`40 round` and `72 round`).

- `art/signs/green.svg`: original (round ACART): the green circle trail sign.
- `art/signs/blue.svg`: original (round ACART): the blue square trail sign.
- `art/signs/black.svg`: original (round ACART): the black diamond trail sign.
- `art/signs/double.svg`: original (round ACART): the double black diamond trail sign.
- `art/marks/signature.svg`: original (round ACART): the Signature name mark.
- `art/marks/lightning.svg`: original (round ACART): the Lightning name mark.
- `art/marks/paw-print.svg`: original (round ACART): the Paw Print name mark.
- `art/marks/two-up.svg`: original (round ACART): the Two Up name mark.
- `art/frames/four-corners.svg`: original (round ACART): the Four Corners level frame.
- `art/frames/compass.svg`: original (round ACART): the Compass level frame.
- `art/frames/everest.svg`: original (round ACART): the Everest level frame.
- `art/frames/last-chair.svg`: original (round ACART): the Last Chair level frame.
- `art/crest.svg`: original (round ACART): Last Chair's crest (every achievement; its ribbon is for the date).
- `art/banners/three-peaks.svg`: original (round ACART): the Three Peaks banner.
- `art/banners/snowfall.svg`: original (round ACART): the Snowfall banner.
- `art/banners/start-gate.svg`: original (round ACART): the Start Gate banner.
- `art/banners/finish-line.svg`: original (round ACART): the Finish Line banner.
- `art/banners/cloud-line.svg`: original (round ACART): the Cloud Line banner.
- `art/banners/untouched.svg`: original (round ACART): the Untouched banner.
- `art/banners/full-house.svg`: original (round ACART): the Full House banner.
- `art/banners/ten-riders.svg`: original (round ACART): the Ten Riders banner.
- `art/banners/split-screen.svg`: original (round ACART): the Split Screen banner.
- `art/banners/three-peaks-stripe.svg`: original (round ACART): the Three Peaks banner as a stripe (one repeat).
- `art/banners/snowfall-stripe.svg`: original (round ACART): the Snowfall banner as a stripe (one repeat).
- `art/banners/start-gate-stripe.svg`: original (round ACART): the Start Gate banner as a stripe (one repeat).
- `art/banners/finish-line-stripe.svg`: original (round ACART): the Finish Line banner as a stripe (one repeat).
- `art/banners/cloud-line-stripe.svg`: original (round ACART): the Cloud Line banner as a stripe (one repeat).
- `art/banners/untouched-stripe.svg`: original (round ACART): the Untouched banner as a stripe (one repeat).
- `art/banners/full-house-stripe.svg`: original (round ACART): the Full House banner as a stripe (one repeat).
- `art/banners/ten-riders-stripe.svg`: original (round ACART): the Ten Riders banner as a stripe (one repeat).
- `art/banners/split-screen-stripe.svg`: original (round ACART): the Split Screen banner as a stripe (one repeat).
- `art/nameplates/pinewood.svg`: original (round ACART): the Pinewood nameplate (nine slices of 40).
- `art/nameplates/blue-run.svg`: original (round ACART): the Blue Run nameplate (nine slices of 40).
- `art/nameplates/rope.svg`: original (round ACART): the Rope nameplate (nine slices of 40).
- `art/nameplates/podium.svg`: original (round ACART): the Podium nameplate (nine slices of 40).
- `art/nameplates/brushed-steel.svg`: original (round ACART): the Brushed Steel nameplate (nine slices of 40).
- `art/nameplates/neon.svg`: original (round ACART): the Neon nameplate (nine slices of 40).
- `art/nameplates/disco.svg`: original (round ACART): the Disco nameplate (nine slices of 40).
- `art/nameplates/blueprint.svg`: original (round ACART): the Blueprint nameplate (nine slices of 40).
- `art/cards/trail-map.svg`: original (round ACART): the Trail Map loading card's border (nine slices of 72).
- `art/cards/photo-finish.svg`: original (round ACART): the Photo Finish loading card's border (nine slices of 72).
- `art/cards/postcard.svg`: original (round ACART): the Postcard loading card's border (nine slices of 72).
- `art/cards/film-strip.svg`: original (round ACART): the Film Strip loading card's border (nine slices of 72).
