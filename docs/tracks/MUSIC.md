<!-- Published copy of the working note tracks/MUSIC.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Song packs: SSX Tricky's and SSX (2000)'s songs in SSX 3 (rounds MI, MO, MI2, MI3, MI4; 2026-12-18)

Status: current (rounds MI, MO, MI2 landed in fork d54f6873; round MI3's patch, the lodge's playlist screen, not
landed yet; round MI4's patch, the SSX (2000) songs' variant scale and the parts each song reaches (section 5),
not landed yet). The event songs of SSX Tricky (19) and SSX (2000) (17), converted
on the player's PC from the player's own discs with the Track Packs, join SSX 3's custom playlist (EA Trax: "Custom
Playlist"): ticked or not, previewed with Square, played in events with their own game's variant rule. Radio BIG (the
default) is unchanged: it never plays them. Base: fork 40dd6572 (0.9.5) + round MI's prototype + round MO's converter.
Rounds MI and MO: their DESIGN.md in ~/ssx-scratch-backup/mi/final/ and mo/final/ (local, not shared: formats,
mappings, measurements).

## 1. What the player gets

- The launcher's Track Packs add (or update) converts a pack's songs after its courses, from the same disc: SSX
  Tricky's into `TrackPacks\tricky\DATA\AUDIO\TRICKY\`, SSX (2000)'s into `TrackPacks\ssx\DATA\AUDIO\SSX2000\` (a
  song's .MPF map, its .MUS stream, the folder's MUSIC.INF). About 400 MB (Tricky) and 250 MB (SSX (2000)) more per
  pack. Removing a pack removes its songs.
- The game lists them in the custom playlist (Music, Edit Playlist: in the lodge and outside it) after SSX 3's own
  songs, with their titles, artists and albums ("SSX Tricky", "SSX"), owned (no purchase), off until ticked. Square
  previews one: the song itself, about 20 s, then its fade and the menu song again.
- In an event a ticked pack song plays like SSX 3's own (the events' music states mapped onto its own events: MI and
  MO's DESIGN.md 4), and its intensity variants follow its own game's rule (section 5).
- The memory card keeps SSX 3's songs exactly as the PS2 does; the packs' ticks are kept in settings.ini
  (`music_pack_songs`, by song name: one list for every character).
- In the lodge the playlist screen is the store (round MI3): the pack songs are listed there too, owned, never for
  sale (no price, no dollar sign, no purchase); the store's free songs (6 while fewer are owned), their markers,
  prices, help and cash count SSX 3's songs alone, as on the PS2. A playlist of pack songs alone opens the custom
  modes (Custom Playlist, DJ or no DJ) like one of SSX 3's songs.
- classic = 1: no pack songs (the PS2's list).

## 2. The converters and the Track Packs flow

- **tools/tracks/music_convert.py** (SSX Tricky; rounds MI, MI2): `convert_disc(disc, out)` reads the player's image in
  place (MUSIC.BIG, 451 MB, read in parts: `disc_source`, ISO 9660 extents; a raw 2352-byte track too), converts each
  event song's Pathfinder map from version 3 to SSX 3's version 4 and copies its EA-XA stream as it is, and writes
  MUSIC.INF. The titles and artists come from the disc: Tricky's jukebox lists its songs from a table in
  the game's ELF, one record per JUKEBOX.INF SONG line, each three string pointers (title, artist, length "m:ss");
  `jukebox_table` finds it as the only run of that many records whose third strings read m:ss (SLUS_203.26: 21
  records), and `match_jukebox` maps an event song to its record by the map's file name, else by its title (one match
  only). `--variants tricky` (the default) writes no random selectors: the game drives the selector (section 5).
- **tools/tracks/music_og.py** (SSX (2000); round MO, its `convert_disc` from MI2): version 1 maps to version 4, the
  streams' patches realigned to 128 bytes (2 bytes per patch; no re-encoding), the titles and artists from SSX (2000)'s
  credits (its CREDITS table, read from DATA/LANG/AMERICAN.LOC), `--gate intro` (the default: SSX (2000)'s rule, the
  gate drop restarts the intro). Reads the user's raw .bin through its .cue. The branches keep SSX (2000)'s own
  selector units (round MI4, section 5): SSX 3's selector byte s plays as SSX (2000)'s min(s, 99).
- **convert_pack.py** runs the pack's songs after its courses (PACKS' "music": the folder, the module, the disc reader),
  built in `<pack>.work/music` and moved in whole (MUSIC.INF last). The manifest gains
  `"music": {"songs": N, "hash": <content hash of the folder's files>, "files": {...}, "converter": <music version>}`.
  A song failure is logged (`music: not converted (...)`) and leaves no "music": the courses' result and exit code are
  unchanged. No progress line of its own (the launcher's parser is unchanged). `--check` verifies the songs when the
  manifest lists them. `--sources` names the music files too (the release ships them).
- **The versions.** The music converters (MUSIC_SOURCES: music_convert.py, music_og.py) are outside the courses'
  converter version; the songs carry their own (`music_version`: those and the two disc readers). The songs are kept
  while their version built them and their files are intact, whatever the courses' version; a new courses' converter
  keeps them, a new songs' converter converts them again (selftest 10, 10b, 10c).
- **One update when this lands.** convert_pack.py's own change (the songs' step) changes the courses' converter version
  once (cf28a9fc.. on 40dd6572 -> this patch's), so each player's packs read "needs updating" once. That update is what
  brings the songs to a pack converted before: the launcher needs no change. Its courses convert again to the same
  files (the content hashes of all 11 Tricky courses are equal: section 7), so their boards stay; the box reconverts
  its packs once too (without songs).
- **The race server** never plays music: `ssx3-ops packs-build` passes `--no-music` (when the release's converter knows
  it), so the box's packs have no songs.
- **The launcher**: the pack's size counts its whole DATA folder (the songs too); removal already deletes the folder.

## 3. The songs

SSX Tricky (album "SSX Tricky"; titles and artists from its jukebox; names "T" + section, 10 characters):

| Song | Title | Artist |
|---|---|---|
| TBASSINVAD | Bass Invaders | John Morgan |
| TSHAKEWHAT | Shake What Yo' Mama Gave Ya | Skank |
| TGIN&SIN | Gin & Sin | John Morgan |
| TSYSTEMOVE | System Overload | Huda Hudia |
| TKINGOFBEA | King of Beats | Aphrodite |
| TREALITYDE | Reality Detached | The Forth |
| TSMARTBOMB | Smartbomb (Plump DJ's Remix) | BT |
| TADAM'SREV | Adam's Revenge | John Morgan |
| TPEAKTIME | Peaktime | Rasmus |
| TBOARDBURN | Board Burner | Mixmaster Mike |
| TDOWNTIME | Downtime Remix | John Morgan |
| THIPHOPPHE | Hip Hop Phenomenon | BT / Tsunami One |
| TMOVEITWIT | Move It With Your Mind | Plump DJ's |
| TTOPBOMB | Top Bomb | John Morgan |
| TFINISHEDS | Finished Symphony | Hybrid |
| TSONGFORDO | Song For Dot | Space Raiders |
| TSUPERWOMA | Superwoman | Rasmus |
| TSLAYBOARD | Slayboarder | Mixmaster Mike / Rahzel |
| TSLAYBREAK | SlayBreak | (none) |

SlayBreak is named by no source on the disc (not the jukebox, not the credits in DATA/LANG/AMERICAN.LOC, not either
ELF): its artist stays empty. The menu songs (Menu, QuadMenu) are not converted.

SSX (2000) (album "SSX"; titles and artists from its credits, round MO; names "O" + section):

| Song | Title | Artist |
|---|---|---|
| ODOWNTIM | Downtime | John Morgan |
| OSHAKE | Shake What Yo' Mama Gave Ya | Skank |
| OSUPERWOMA | Superwoman | Rasmus |
| OVENGANCE | Vengeance of the 4/4 Beat | Rasmus |
| OCHARTRP | Chartertrip | Rasmus |
| OPEAKTIME | Peaktime | Rasmus |
| OGINSIN | Gin and Sin | John Morgan |
| OPUNKSHOCK | Punk Shock | Rasmus |
| OTOPBOMB | Top Bomb | John Morgan |
| OSURPRIZE | Suprize Packidge (Remix) | Mix Master Mike |
| OSYMPHONY | Finished Symphony | Hybrid |
| ODROPTOP | Drop Top Caddy | Aphrodite and Mickey Finn |
| OSLAYBOARD | Slayboarder | Mix Master Mike and Rahzel |
| ODREAMERS | Dreamers of the Dreams (Chesty Cough Mix) | Politika |
| OSLAYBREAK | Slaybreak | (none) |
| OSONGFORDO | Song for Dot | Space Raiders |
| OPIPEDREAM | Pipedream | (none) |

Slaybreak and Pipedream have no credited artist: empty. The menu song is not converted. Songs both games have (Gin
& Sin, Peaktime, Top Bomb, ...) are listed once per game (each with its own game's map), told apart by the album.

## 4. The game side (pc/packmusic.cpp; hooks in pc/hooks.tsv)

- **The bank**: cMusicSys's song arrays and masks hold 128 songs on the host (include/sound/songmask.h: `tSongMask`, two
  64-bit words, C++98; the PS2's stays `ulong`, so the PS2 build is byte-identical). Every mask user goes through
  SONG_BIT / SONG_MASK_S64 / SONG_S64 / SONG_U64 / SONG_PROFILE, which are the PS2's own expressions there; the request
  line (cFEStateRequestLine) widens with it (its allocations take sizeof: 528 on the PS2). pc/musicorder.cpp's shuffle
  bags are tSongMasks. 45 + 19 + 17 = 81 songs in all.
- **music_songs** (cMusicSys's constructor): each pack folder's MUSIC.INF (/DATA/AUDIO/TRICKY/, /DATA/AUDIO/SSX2000/)
  read through the overlay; the songs inserted after SSX 3's 35 front-end songs and counted with them, the themes moved
  up (found by name). A name SSX 3 has already is left out. The overlay mounts a pack's DATA/AUDIO/<folder> files as
  well as its DATA/WORLDS (host/plat/overlay.c).
- **The playlist**: music_playlist_load (the request line's constructors, cSSXAudio::InGameInit) keeps the profile
  word's SSX 3 bits and adds the ticked pack songs from `music_pack_songs`; music_playlist_save (leaving the screen)
  writes the ticks back by name (a missing pack's names are kept). SONG_PROFILE stores only SSX 3's bits in the
  profile.
- **The playlist screen** (cFEStateRequestLine; round MI3): music_owned_songs makes the pack songs owned, in the store
  too. In the lodge the screen runs as the store (mInStore = gInLodge: cRealFE::loadStartState's lodge state 39); MI2
  cut the list to SSX 3's songs there (music_list_count, removed), which hid the pack songs from the user's test.
  music_list_order (after generatePlayList's owned-then-the-rest order) moves the pack songs after SSX 3's, the
  store's for sale included. The store's rules go through SONG_STORE (include/sound/songmask.h: the owned mask's SSX 3
  bits on the host, the mask itself on the PS2, so the PS2 build is byte-identical): every count of mOwnedSong in
  src/fe/messagecenter.cpp (the free-song markers and "free songs" line, the help, the buttons, the menu's refusal,
  the buy popup, the price line, buySong) and cFEStateRequestLine::getNumOwnedSongs. A pack song is owned, so it is
  never offered for sale and never reaches buySong. music_playlist_created (cFEStateAudioOptions's constructor, after
  mCreatedRequestList = the profile's playlist has songs): a ticked pack song counts, so a playlist of pack songs
  alone opens the custom modes (the profile's word then holds no song: SONG_PROFILE).
- **The guard**: music_active_songs (cMusicSys::SetActiveSongs): an empty list (a playlist of pack songs only, the pack
  since removed) gets Radio BIG's songs (mDefaultActiveMap's front-end songs), where the PS2's NextActiveSong would
  loop for ever. Without packs the list and PickRandomSong are the PS2's (mNumFESongs 35).

## 5. The preview and the variants

- **The preview** (music_preview, cMusicSys::PreviewSong): SSX 3's songs send their PREVIEW event (11-45) to the menu
  song "charsel", whose map cuts to a 14-26 s clip (median 20) and back. A pack song has no clip there, so it plays
  itself: PlaySong, the menu song's tag, level 80, event 0 (the part its intro flows into), then after 20 s its own fade
  (event 19) and 3.2 s later the menu song again (cSSXAudio::PlayCharSelSong). The menu song returns at once when the
  screen closes or another song is previewed; an SSX 3 song's PREVIEW event then waits until the menu song plays (its
  path at a node: about 100 audio updates, 1.7 s, measured; sent before, it silenced the menu song for good, measured
  twice), given up after 10 s. Timed by the audio output's clock.
- **The variants** (music_ramp, in place of cSSXAudio::UpdateMusicRamp while a pack song plays). SSX 3's own rule is a
  time ramp: 0 to 127 over 800-1,200 updates, reset at a song's start, a wipeout and a reset (func_0028F108; round
  MO's finding). Tricky and SSX (2000) share another, from their ELFs (Tricky 0x20ee58, 0x215220, 0x2117c4; SSX (2000)
  0x1f85a0, 0x1fcda0): level 80 at a song's start; rand() % 100 when riding begins and at a song's start while riding;
  then at every update while riding, with 2 riders or more, 99 - place * 99 / (riders - 1) (the leader 99, the last
  0), and alone trunc(min(boost meter * 1.5, 1) * 99). Both pass the level to Pathfinder unscaled (Tricky 0x2c1288,
  SSX (2000) 0x2280e8 store the byte). For a pack song the driver writes that level at every update in place of the
  ramp's (so the ramp's resets never reach it), from the focus rider (GetFocusRider(-1); the watched rider while
  spectating). Not identified: the mode both games number 10, where they leave the level alone with one rider (here
  the boost rule applies there too). The random level comes from packmusic's own generator (seeded by reading
  BXrandom, never drawing).
- **The scale** (round MI4). Round MO rebuilt SSX (2000)'s branches for SSX 3's ramp, 0-127, with 127 standing for
  SSX (2000)'s 99 (`og = round(s * 99 / 127)`); since MI2 the driver writes SSX (2000)'s own 0-99, so the two scalings
  stacked: the leader's 99 played as SSX (2000)'s 77, and every level as about 0.78 of itself. That is the user's
  Slayboarder report: its top layer (the lyrics: a 250-3,500 Hz part over the beat, measured), which SSX (2000) plays
  to a rider at about 86
  and up (the leader, 99), never played. music_og.py now builds the branches in SSX (2000)'s units, selector s as
  min(s, 99) (no value above 99 comes from the driver; SSX 3's one-update writes at a song's start would play as 99).
  The converted maps follow SSX (2000)'s exactly: MO's equivalence check (every selector 0-127, events 0-9, 300
  steps) finds 0 sequence differences for all 17 songs. Tricky's v3 maps were copied with their own ranges (0-127,
  Tricky's driver writes 0-99 into them as ours does), so the Tricky songs were right and are unchanged.
- **SSX3_DEV_MUSIC_LEVEL=<0-99>** (a test switch, round MI4): a pack song holds that level while riding, in place of
  the place and boost rules (99: the leader's variants), traced as "variants: level L (SSX3_DEV_MUSIC_LEVEL)".

### The parts each song reaches (round MI4's audit)

Method: a reachability walk over each converted map (~/ssx-scratch-backup/mi4/scripts/reach.py, audit.py; local): from
the song's start (state 36), at every segment end any level 0-99 may hold (every rule's range) and any of the event's
states may arrive; a node counts when some timeline reaches it within 420 s (a race is 2-5 minutes). "The source
game" is its own map under its own rules (SSX (2000): event 0 at the start, 8 from its code-9 race-line markers, 9 at
the results; Tricky: 0, its zone events 1-6, 9, 10), with the maps the converter now writes (equivalent to the source,
above; Tricky's 255-repeat loops counted as Tricky's). SSX 3's courses send the states their world painter has: Snow
Jam 1, 2, 9; others 5, 6, 9 or 1-6, 9 (the backcountry); an imported Track Packs course sends none (36, 0, 10 only).
"Never reached (both)": the nodes no rule reaches in either game, at any time (map content no branch or event the
game sends leads to).

SSX (2000) (nodes: the song's sample nodes; reached within 420 s):

| Song | Nodes | Never reached (both) | SSX (2000) | Before MI4 | Now, SSX 3 course | Now, imported course |
|---|---|---|---|---|---|---|
| ODOWNTIM | 107 | 6 | 101 | 101 | 101 | 97 (76-79: from event 8) |
| OSHAKE | 128 | 5 | 123 | 94 (1-30: the top layer) | 123 | 123 |
| OSUPERWOMA | 131 | 16 | 115 | 115 | 115 | 115 |
| OVENGANCE | 162 | 22 | 140 | 140 | 140 | 133 (82-88: from event 8) |
| OCHARTRP | 107 | 30 | 77 | 77 | 77 | 77 |
| OPEAKTIME | 82 | 2 | 80 | 80 | 80 | 80 |
| OGINSIN | 164 | 17 | 147 | 147 | 147 | 147 |
| OPUNKSHOCK | 88 | 12 | 76 | 76 | 76 | 72 (83-86: from event 8) |
| OTOPBOMB | 104 | 16 | 88 | 88 | 88 | 88 |
| OSURPRIZE | 53 | 0 | 53 | 53 | 53 | 53 |
| OSYMPHONY | 133 | 50 | 83 | 83 | 83 | 83 |
| ODROPTOP | 177 | 53 | 124 | 120 (18-21) | 124 | 121 (74, 75, 77: from event 8) |
| OSLAYBOARD | 158 | 40 | 118 | 101 (30-38, 46-53: the lyrics) | 118 | 118 |
| ODREAMERS | 110 | 41 | 69 | 69 | 69 | 69 |
| OSLAYBREAK | 65 | 0 | 65 | 65 | 65 | 65 |
| OSONGFORDO | 77 | 2 | 75 | 75 | 75 | 75 |
| OPIPEDREAM | 140 | 97 | 43 | 43 | 43 | 43 |

The node counts hide the other half of the scale's error: a node reached at some level is not reached at the right
level. A 180 s race at each place of 6 (SSX (2000)'s level for that place, held), before MI4: 15 of the 17 songs
played other variants than SSX (2000) at some place (all but OPIPEDREAM and OSLAYBREAK); now none does (the maps are
equivalent).

SSX Tricky (its maps unchanged by MI4):

| Song | Nodes | Never reached (both) | SSX Tricky | Ours: zones 1-6, 9 | Snow Jam (zones 1, 2, 9) | Imported course |
|---|---|---|---|---|---|---|
| TBASSINVAD | 445 | 0 | 445 | 445 | 397 | 381 |
| TSHAKEWHAT | 192 | 3 | 189 | 189 | 189 | 181 |
| TGIN&SIN | 461 | 0 | 461 | 461 | 461 | 445 |
| TSYSTEMOVE | 318 | 16 | 302 | 302 | 302 | 210 |
| TKINGOFBEA | 316 | 8 | 308 | 308 | 288 | 280 |
| TREALITYDE | 309 | 34 | 243 | 243 | 147 | 131 |
| TSMARTBOMB | 317 | 24 | 293 | 293 | 261 | 257 |
| TADAM'SREV | 440 | 8 | 432 | 432 | 416 | 400 |
| TPEAKTIME | 231 | 8 | 223 | 223 | 211 | 203 |
| TBOARDBURN | 243 | 0 | 243 | 243 | 237 | 221 |
| TDOWNTIME | 568 | 16 | 552 | 552 | 520 | 488 |
| THIPHOPPHE | 224 | 12 | 212 | 212 | 196 | 188 |
| TMOVEITWIT | 234 | 16 | 218 | 218 | 200 | 194 |
| TTOPBOMB | 202 | 0 | 202 | 202 | 194 | 186 |
| TFINISHEDS | 213 | 16 | 197 | 197 | 181 | 173 |
| TSONGFORDO | 243 | 0 | 243 | 243 | 215 | 199 |
| TSUPERWOMA | 268 | 0 | 268 | 268 | 260 | 252 |
| TSLAYBOARD | 166 | 0 | 166 | 166 | 158 | 150 |
| TSLAYBREAK | 49 | 0 | 49 | 49 | 49 | 49 |

(Never reached in either game: TSHAKEWHAT's 3, TSMARTBOMB's 16 of 24 and TDOWNTIME's 16 sit behind branches only a level
of 100-127 takes, which Tricky's driver never writes, as ours does not. TREALITYDE: 32 more nodes that SSX Tricky
reaches only after 7 minutes of one song, from a loop exit's 255-count, are never reached by ours: SSX 3's exit counter
has 4 bits, so the converter caps it at 15 and the exit's branches for counts 16-127 never play.) Within 420 s the
Tricky songs lose no node to the driver or the converter; what they lose is their breaks (the parts zone events 1-6
start, the high node numbers) on a course without those zones. SSX Tricky sends them from its own race lines' zones
(codes 2-7, ELF 0x21c0a0: every race course has the first zone, events 1 and 2; alaska, aloha, elysium, gari, merquer
and mesa the second, 3 and 4; aloha and gari the third, 5 and 6), SSX 3's courses from their world painter's zones of
the same ids, so which breaks play is the SSX 3 course's choice.

**Reached as in the original, reached differently, never reached** (every song, every event):

- *As in the original*: every part the level reaches (the place in a race, the boost meter alone, the random level at
  the start), in a Race, a trick event and Free Ride, on SSX 3's courses and the imported ones: since MI4 for SSX
  (2000)'s songs, since MI2 for Tricky's. The ending (event 9 for SSX (2000), 10 for Tricky) at the finish.
- *Reached differently*:
  - SSX (2000)'s event 8 (its final stretch: Slayboarder's last lyrics, 51-53 after 110) comes from SSX 3's zone 9,
    the painter's last zone (in the user's races 20 s and 37 s before the finish; Race, Slopestyle and the
    backcountry have one); SSX (2000) sends it from two code-9 markers 170-470 m before the finish on 7 of its
    courses. A short course reaches it before the level has played the song's later layers, as on SSX (2000)'s.
  - The ending: at SSX 3's finish (state 10) or a trick event's end (18); SSX (2000) at the results screen.
  - The gate drop (state 0) restarts the intro (`--gate intro`, SSX (2000)'s rule after its race-start setup); the
    song's positions count from the drop.
  - Tricky's breaks: SSX 3's painter zones, above.
- *Never reached*: on an imported Track Packs course, SSX (2000)'s event 8 (ODOWNTIM, OVENGANCE, OPUNKSHOCK, ODROPTOP
  lose 3-7 nodes) and SSX Tricky's breaks (8-112 nodes in 18 of the 19 songs): location 22 has no world painter, and the
  importers drop the source courses' music markers (SSX (2000)'s codes 1-9, Tricky's codes 2-8: tools/tracks/
  importers/og/ograce.py's "a music cue", Tricky's race.py). SSX 3's own songs lose their zone parts there too. The
  nodes no rule reaches in either game (the counts above): the source maps' own unused content.

## 6. Determinism

Every hook runs in the sound subsystem (cSSXAudio::Update, the music system, the front end's playlist), outside the
rollback set and the state hash (pc/net/sndseam.cpp). The race state is only read (the focus rider's place and boost
meter, the rider counts, the game state). cSSXAudio::PickRandomSong draws its two numbers from BXrand with or without a
pack (the song count only scales them); the shuffle and the random level use their own generators. The proofs: section
7.

## 7. Gates (round MI2)

- The PS2 build: tools/elf_check.sh byte-identical (the asm-only build's checksum, the hybrid build).
- The determinism audit, trap, ODR (-O2 and -O0), fmt, override and pun checks pass, at their baselines.
- The classic gate: a classic race identical to the reference at -O2 and -O0 (3,000 race ticks).
- net_selftest passes. tools/online/track_check.sh --retail (Snow Jam online, 2 humans, Linux loopback): the client
  with the Tricky pack's songs (SSX3_DEV_SONG=TBASSINVAD: the song and its variants traced, the level following the
  place) against a server without: 535 hashes, 0 bad; the control without the pack: 535, 0 bad.
- Replays: the control race's input log re-run by the race server (inputlog_check.py): MATCH (535 motion hashes,
  crossings equal); played in the game's viewer with both packs' songs (SSX3_DEV_SONG=OSLAYBREAK: an SSX (2000)
  song, its variants and its ending traced) and without packs: both MATCH, 535 state hashes, 0 differ.
- The converters on the user's discs: the Tricky pack's 11 courses keep their content hashes (main's converter and
  this one: all 11 equal); 19 + 17 songs; `--check` passes on both packs; tools/tracks/selftest.py 14 of 14.
- The preview (front end, Linux, the audio's level every 4 s): pack songs loud for 20 s, their fade, the menu song;
  a pack song after a pack song; an SSX 3 song's preview right after a pack song's (it plays: it was silent before
  the wait for the menu song).
- The launcher's tests (177 unit, 2 UI) pass with the size change. The win32, Linux and server builds link.
- Windows (the dev build's exe): a Snow Jam race with a pack song read from the packs over the network path: the 36
  songs listed, the variants traced, the music audible.
- Run on fork 40dd6572 and again (the builds, the C++ gates, an online race with SSX (2000)'s songs) on b93f6368.

### Round MI3 (the lodge's playlist screen; fork 064c0c78)

- The user's test of MI2's dev build: the imported songs missing from the playlist screen in the lodge. Reproduced
  with fork main: the lodge's list ends with SSX 3's last song though the log lists the 36 pack songs.
- Frames (Linux, the software back end; a career saved by the route of docs/port/CAREER.md, the lodge door, Music,
  Edit Playlist; pad scripts in ~/ssx-scratch-backup/mi3/scripts): a fresh profile in the lodge has SSX 3's songs for
  sale with the 6 free song credits and, after them, SSX Tricky's and SSX (2000)'s songs owned (an empty box, the
  "Song by" artist, no cost line, Add song); the credits drop to 3 after 3 claimed songs and are gone after 6 with
  the 36 pack songs owned all along; then an SSX 3 song costs $5,000 ("Save more cash"), the pack songs stay owned.
  A pack song previews (Square) and ticks there; a playlist of that pack song alone opens Custom Playlist (DJ / No
  DJ); back in the game the radio's next song is the pack song (the now playing card: title, artist, "SSX Tricky").
  Outside the lodge (Single Event, Setup Character's Music) the same list, the pack song ticked.
- Windows (-O2, D3D11, hidden): the lodge route, the same list, the preview and the saved tick.
- The PS2 build: elf_check byte-identical. The determinism audit, trap, ODR (-O2, -O0), fmt, override, pun at their
  baselines. The win32 and Linux builds link. No simulation code changed (the front end's playlist screen and audio
  options, the music trace).

### Round MI4 (the SSX (2000) songs' variant scale; fork 3332abcb)

- Node traces (Linux, SSX3_DEV_SONG=OSLAYBOARD, SSX3_DEV_MUSIC_NODES=1; ~/ssx-scratch-backup/mi4/traces, local): a Snow
  Jam race at the leader's level (SSX3_DEV_MUSIC_LEVEL=99), the converted maps before MI4: 72, 13-17, then the middle
  layer 78-113 (no lyrics), 74-75; with MI4's: 72, 13-21, 82-89, the top layer 30-53 (the lyrics in 31-37 and 42-53,
  from about 1:30 after the drop), 18-21, 82-88, zone 9 -> 110, 51-53, 18-21, the finish -> 155-157. The WAVs of both
  (the same 46 s of the race; local only): the 250-8,000 Hz bands 3-4 dB louder with MI4's (the lyric layer), the bass
  equal.
- Windows (the dev build's exe, -O2, hidden, the packs over the network path): the same Snow Jam race at the
  leader's level, the same path to the top layer (30-33 by race tick 6,000), the audio not silent.
- Online loopback (tools/online/track_check.sh --retail, Linux -O2): the client with SSX (2000)'s songs
  (SSX3_DEV_SONG=OSLAYBOARD, its path and the place's level traced), the server without (SSX 3's own song): 535
  hashes, 0 bad.
- The autopilot races (no level switch): Snow Jam in last place (the low layer 113-154, 110 at zone 9, the ending at
  the finish) and imported Snow Dream (the low layer; only states 36, 0, 10: no zone, as the audit says).
- The audit (above); the place paths and the equivalence check (section 5).
- music_og.py --selftest; the SSX (2000) pack reconverted with convert_pack.py (the courses kept: converter version
  unchanged; 17 songs converted again, their streams byte-identical to MI2's, every map changed); `--check` passes.
- The gates: see the round's report (~/ssx-scratch-backup/mi4/final/REPORT.md).

## 8. Open items

- Imported Track Packs courses have no music zones: SSX (2000)'s final stretch (event 8) and SSX Tricky's breaks
  never play there (section 5, the audit). A fix from the source games' own data: the music converters (or the
  course importers) keep each source course's music markers (SSX (2000)'s race-line codes 1-9, Tricky's codes 2-8
  with their regions) as distance-to-finish ranges on the course's track path, and the music driver sends SSX 3's
  states from the focus rider's distance left on an imported course (Tricky's enter / 1 s-after-exit rule from its
  ELF, 0x21c0a0 / 0x21c370). Not done: a decision for the user (the course data path, boards' hashes if the importers
  carry them).
- A change to the songs' converters (MI4's music_og.py) reaches a player's songs with the pack's next conversion:
  before 0.9.6 ships the songs, none has them yet.

- SlayBreak (Tricky), Slaybreak and Pipedream (SSX (2000)): no artist on the discs.
- The mode 10 both games exempt from the level rule: not identified.
- The packs' ticks are one list for every character (the profile's playlist is per character).
- A change to the songs' converters alone converts the songs again only when the launcher next runs the pack's
  conversion (a courses' update or a re-add): the launcher compares the courses' version only.
- The preview's clip is the song's main part from its start, not a chosen excerpt (SSX 3's are authored clips).
