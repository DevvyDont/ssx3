<!-- Published copy of the working note tracks/MUSIC.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Song packs: SSX Tricky's and SSX (2000)'s songs in SSX 3 (rounds MI, MO, MI2; 2026-12-18)

Status: current (round MI2's patch, not landed yet). The event songs of SSX Tricky (19) and SSX (2000) (17), converted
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
- The game lists them in the custom playlist after SSX 3's own songs, with their titles, artists and albums ("SSX
  Tricky", "SSX"), owned (no purchase), off until ticked. Square previews one: the song itself, about 20 s, then its
  fade and the menu song again.
- In an event a ticked pack song plays like SSX 3's own (the events' music states mapped onto its own events: MI and
  MO's DESIGN.md 4), and its intensity variants follow its own game's rule (section 5).
- The memory card keeps SSX 3's songs exactly as the PS2 does; the packs' ticks are kept in settings.ini
  (`music_pack_songs`, by song name: one list for every character).
- The lodge's store never lists them (never buyable, never counted in the store's free first 6 songs).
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
  gate drop restarts the intro). Reads the user's raw .bin through its .cue.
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
  profile. music_owned_songs: pack songs owned outside the store; music_list_count: the store lists SSX 3's songs only.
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

## 8. Open items

- SlayBreak (Tricky), Slaybreak and Pipedream (SSX (2000)): no artist on the discs.
- The mode 10 both games exempt from the level rule: not identified.
- The packs' ticks are one list for every character (the profile's playlist is per character).
- A change to the songs' converters alone converts the songs again only when the launcher next runs the pack's
  conversion (a courses' update or a re-add): the launcher compares the courses' version only.
- The preview's clip is the song's main part from its start, not a chosen excerpt (SSX 3's are authored clips).
