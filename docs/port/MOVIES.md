<!-- Published copy of the working note port/MOVIES.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Movies on the PC port (round M1, 2026-12-03)

The boot logos (EA SPORTS BIG, THX), the intro, the title's attract movie and the FE's Previews play on both hosts,
with sound, paced by the game's own audio clock and skippable as on the PS2. Host code: `host/plat/movie.cpp`.
Decoder: libmpeg2 0.5.1 (**GPL-2+**), fetched and pinned by `tools/port/fetch_deps.sh`, compiled by
`tools/port/host_build.py`, never vendored into the fork. Its `COPYING` stays with the fetched source
(`refs/toolchains/libmpeg2/COPYING`). An executable that links it is a GPL-2+ combined work: ship its source with it.

## 1. The files [F]

`DATA\MOVIES\*.MPC` on the disc, 14 files. All are measured in place from the user's ISO; nothing is copied out of
scratch.

| File | Size | Pictures | Length | Audio | Played by |
|---|---|---|---|---|---|
| EABIG | 1.3 MB | 75 | 2.5 s | yes | cRealFE, boot (EABIG.MPC sits past 2 GB on the disc: BOOT.md crash 32) |
| THX | 2.4 MB | 332 | 11.1 s | yes | cRealFE, boot |
| INTRO_DJ | 178 MB | 6219 | 207.5 s | yes | cRealFE, boot (the intro with the DJ's voice) |
| INTRO | 178 MB | 6219 | 207.5 s | yes | cFEStateTitle's attract timer (1800 idle ticks, 30 s) |
| NFSXSELL, NFLXSELL, ST3XSELL | 26 / 40 / 29 MB | 1497 / 2340 / 1176 | 50 / 78 / 39 s | yes | the main menu's Previews (cFEStateVideoPlayer) |
| MTNALIVE | 143 MB | 6060 | 202 s | yes | not named by the ELF's strings (data-driven, or unused) |
| ABC1, DBC2, EBC3 (+ `WS` variants) | 13.6 to 14.9 MB | 850 / 927 / 928 | 28 to 31 s | **none** | the script engine's location table (cSSXScriptEngine, next to `cSSXScriptEngine_locationSectionTable`), through cVidEngine: the peaks' Big Challenge videos; `WS` = widescreen |

- **Container:** EA chunks, a 4-byte tag and a little-endian 4-byte size that counts the 8-byte header.
  - `MPCh`: exactly one MPEG picture, the first one led by the sequence header. `RCMP_isMpegChunkTag` also accepts
    `MPCd`, which no file uses.
  - `SCHl` (a `GSTR` header), `SCCl`, `SCDl`, `SCEl`: EA's SNDSTRM audio stream, interleaved with the video.
- **Video:** every file is MPEG-2 (sequence_extension present), main profile, 512 x 448, 4:2:0, progressive_sequence
  and low_delay (no B-pictures, so decode order is display order), 29.97 fps (frame_rate_code 4; libmpeg2's
  frame_period 900900).
  - The bit rate fields are 3.84 Mbit/s for the logos, the BC videos and NFLX / NFSX, and 5.75 Mbit/s for the intros,
    MTNALIVE and ST3X.
  - The sequence display extension has colour_description 5 / 5 / 4 (matrix 4, FCC). The PS2 ignores it: the IPU's
    colour conversion is fixed.
- **Check:** a standalone libmpeg2 decode of all 14 files (scratch `m1/mv/t/mpcdec.c`) gives 0 invalid states and
  frames == pictures == `MPCh` chunks in every file.

## 2. The seam

The game's movie stack stays the game's C on the host:
- `cMoviePlayer` (mem/memstd);
- EA's AV player `RCMP_AV_PLAYER` (ealib/seg_2AEDC0): STREAM reads the file, `RCMP_AV_AUDIO` feeds the audio chunks to
  SNDSTRM on the EE mixer (AUDIO.md, render kind 4), and `SyncedAudioTime` / `IsTimeForDecode` pace the frames by the
  audio clock;
- `RCMP::DECODER` and the chunk callbacks.

`host/replaced_functions.txt` replaces two factories:

| Game function | PS2 | Host (`host/plat/movie.cpp`) |
|---|---|---|
| `RCMP_createSonyCodec` | `PS2_SONY_CODEC_INTERNAL`, libmpeg on the IPU, frames as 32-bit SHAPEs in macroblock columns | `HostMpegCodec`, an `RCMP::CODEC` over libmpeg2 |
| `SSX_VD_create` | `SSX_VD_PS2_SINGLE_BUFFERD`: 32 x 3 GS texture tiles (16-pixel columns, strips of 256 / 128 / 64), re-uploaded per frame | `HostVideoDriver`: one texture, one quad |

The round-boot null player replaced the AV player itself (`RCMP_AV_PLAYER_Init` / `GetFirstFrame` / `GetFrame` /
`IsTimeForDecode` / `SetSpeed` / the destructor). Those six bodies are the game's again.

### HostMpegCodec

- **Init(decoder, first chunk):**
  - Checks for a sequence header (00 00 01 B3).
  - Takes the width, height and frame rate from it.
  - Creates libmpeg2.
  - Allocates the decoder's `m_MaxFramesOutstanding` frames plus a spare, on the host heap. The PS2 codec used the
    game's RCMP allocator, about 1 MB per frame plus a 1 MB work area; the host's frames leave the game arena alone.
- **GetFrame(goal):** like the Sony codec, decodes pictures until the frame number reaches the goal, releases the
  ones it passes, and returns 0 at the end of the stream.
  - Chunks come from `RCMP_DECODER::GetChunk`, the first being the one Init was offered.
  - Each chunk goes back with `ReleaseChunk` once libmpeg2 has consumed it. libmpeg2 copies the bytes, so
    `STATE_BUFFER` means the chunk can go.
  - The end of the stream (`GetChunk` gives 0) feeds a sequence end code, which completes the last picture.
- **Frame rate:** `27e6 / frame_period`. **Frame number:** the pictures decoded since Init. **Frames:** counted
  references, as the Sony codec's.
- **The frame:** an `RCMP::FRAME` of type FRAME_MPC with no SHAPE (only the host driver reads it). Its texels are
  PSMCT32 bytes (R, G, B, A = 0x80) in the next powers of two, 512 x 512. The rows and columns past the picture repeat
  its last ones, so a bilinear edge stays clean.
- **Colour:** BT.601 limited range, the IPU CSC's conversion, in 1/128 coefficients (Y 1.164, R 1.594, G -0.391 /
  -0.813, B 2.016). Chroma is not interpolated: each 4:2:0 sample colours its 2 x 2 pixels, as the IPU's macroblock
  conversion does.
- **The null movie** happens when movies are off (`movies = 0` in settings.ini, or `SSX3_MOVIES=0`), when the first
  chunk is not a sequence header, when the sequence is not 4:2:0, or when the build has no libmpeg2.
  - The codec makes no frames.
  - It destroys the player's audio object (`RCMP_AV_AUDIO__AV_AUDIO`) before `GetFirstFrame` starts it. Init runs
    inside that call, so `IsAudioFinished` says 1 and cMoviePlayer ends the movie on its first update. This is the
    state the round-boot null player had.

### HostVideoDriver

The PS2 driver's behaviour, with one texture:
- The texture `"VIDTEX"` is made from the first frame (`AddTexture1`, PSMCT32) and re-uploaded with
  `SetNewTextureData1` when `Draw` gets a frame with a new serial.
- Its position and size are the PS2's: centred at (64, 0) on the 640 x 448 screen, 512 x 448, scale 1, depth -0.
  `SetPosition` and `SetScale` move it.
- It draws as one textured strip in an orthographic screen viewport on the cMoviePlayer's draw layer (`iDrawLayer`):
  31 for the FE's movies, 9 for cVidEngine's.
- `Draw` holds the frame until `CompleteDraw` gives it back to the decoder; the destructor gives back a held frame.
  This is the PS2 driver's ownership, which `cMoviePlayer::purge` relies on.
- The screen keeps the PS2 picture: a 512-wide movie with 64-pixel black bars inside the 4:3 frame. S8 pillarboxes
  that frame in the window (the quad is an overlay of layer 9 and up, not screen-wide, so it stays centred).
  On D3D11 the 2D draws at the window's resolution: the dumped picture at 1920 x 1080 is 1440 x 1080, bilinear
  from 512 x 448, with no tile seams.

## 3. Behaviour checked

Linux (software back end) and Windows (hidden, D3D11), fork 076abb74 plus patches M1_01 / M1_02. Every run used
`SSX3_AUDIO=wav` and `SSX3_SAVE_DIR`, with the outputs in scratch `m1/runs/`.

| Run | Result |
|---|---|
| boot, Linux / Windows | EABIG 75 frames, THX 332, then INTRO_DJ; 0 decode errors. The audio RMS per second shows the EA sting at 4-7 s and the THX deep note at 8-19 s on both hosts; output real time (29.1 s of WAV in 29.5 s). |
| skip (`SSX3_PAD_SCRIPT=1500-+6:start`) | INTRO_DJ closes after 142 frames and the title follows; its music replaces the intro's audio. |
| attract | after 30 s idle the title starts INTRO.MPC; Cross at tick 3700 skips it (48 frames). |
| Previews (`1500 start, +300 start, +400 down, +100 down, +100 cross, +400 cross`) | NFSXSELL plays over the Previews screen. |
| `SSX3_MOVIES=0` | the three boot movies log "skipped (movies off)"; the title at once. |
| trap_check | 0 on both binaries. |
| cc_check | 0 fatal. |

| career, TrackStart (round M1_04, both hosts; `s0f_ctm_route.txt` with movies off, `1500 start, +300 start, +400 down, +100 cross, +300 cross` with movies on) | movies on: ABC1ws.mpc plays (850 frames, 0 errors), Cross skips it (closed after 352), then free roam on Peak 1. Movies off: "ABC1ws.mpc: skipped (movies off)", then free roam; `s0f_ctm_lodge.txt` runs to frame 9,900. |
| Single Event (`s0c_realfe_route_ara1.txt`; movies on: its first two presses replaced by `1500 start, +300 start, +400 cross`) | the race runs on Linux both ways (frame 8,400 / 9,300, 1:21 / 1:17 on the race clock). |
| null path mid-boot (a scratch build that treats THX as headerless) | "thx.mpc: skipped (no MPEG sequence header)"; no deep note in the WAV; INTRO_DJ follows at once. |

- **Decode cost:** libmpeg2 at -O2 plus the conversion at the host's -O0, measured by the codec's close line.
  - Windows: 0.94 to 1.56 ms mean per frame, 3.1 ms max.
  - Linux: 1.0 to 1.6 ms mean. The first frame took 20.7 ms once (cold caches).
  - At 29.97 fps that is under 5% of a 60 Hz frame.
- **Memory:** about 3 MB of host heap per movie: two 1 MB frames, plus libmpeg2's three 4:2:0 buffers and its chunk
  buffer. All of it is freed when the decoder deletes the codec (`cMoviePlayer::purge` -> `~RCMP_AV_PLAYER`).
  - Linux VmRSS over 170 s with four attract movies started and skipped: 24 MB between movies and 26 MB during each,
    no growth.
  - The game arena only gets the player's own RCMP allocations (stream buffers, the AV objects, the 0x1C-byte
    decoder, the codec and driver objects), as on the PS2 minus the Sony codec's frames and work area.

- **Subtitles:** the game has none. Nothing outside the AV unit calls `RCMP_AV_PLAYER_SetSubtitle` or `GetSubtitle`,
  so no player has a subtitle table.

### The TrackStart hang (fork 013b5d54, fixed by M1_04)

With the M1 landing, the career stalled after Select Character with movies on or off: the main thread spun in
`RCMP_AV_PLAYER::getVideoChunk` (`<- RCMP_DECODER::GetFrame <- RCMP_AV_PLAYER_GetFirstFrame <- cMoviePlayer_startPlay
<- cVidEngine_PlayVideo <- tNISList_Play <- cGFTrackStartState_gainFocus`).
- TrackStart plays the peak's NIS video through `tNISList::GetVideoDBRecord`. That function takes the WS table
  `D_0048247C` unless the option's widescreen field ((flags & 0x300000) >> 20) is 2; then it takes `D_004823DC`.
  Category 29 is ABC1(ws), 30 DBC2(ws), 31 EBC3(ws).
- splat wrote ABC1ws's file-name pointer as a string (HOSTDATA.md, "Pointers written as strings"). The host's
  record named a PS2 address, so `STREAM_queuefile` got a garbage name, the stream never read anything, and
  `getVideoChunk` waited for a first chunk that never came. The codec doesn't exist before that first chunk, so the
  `movies` setting could not help.
- 076abb74 passed because the null player replaced `GetFirstFrame` and never looked at the name.
- The fix is in the workspace's gen_hostdata.py, so a build picks it up only when hostdata is regenerated
  (`host_build.py --hostdata`, or a full build). The other five records were already symbolized.

### Pad-script routes and the boot movies

With movies on, the boot plays EA BIG and THX (407 movie frames, about 810 ticks), then INTRO_DJ. The whole boot
added about 4,800 pad frames in S9's route runs. An FE route written for the null-movie boot therefore needs
one of two things:
- `SSX3_MOVIES=0` (or `movies = 0` in settings.ini): the routes keep their timings. In the career, ABC1ws then ends
  on its first update.
- Or a prefix: `1500-+6:start` skips INTRO_DJ, and the title's Start moves from tick 900 to about 1800. Leave about
  400 ticks after it before the first menu press, because earlier presses are ignored (for example
  `1500-+6:start,+300-+6:start,+400-+6:down,...`). A route that crosses a NIS video (ABC1ws at TrackStart, about
  1,700 ticks) can skip it with a Cross.

A switch that skips only the boot movies (for example `movies = 2`: everything except EABIG / THX / INTRO_DJ) would
cost a few lines in HostMpegCodec::Init: the boot movies' names are fixed. It is not built. Movies off covers the
FE routes, and the prefix covers a movies-on run.

## 4. Open items

- ABC1 / DBC2 / EBC3 (and their `WS` variants, through cVidEngine on layer 9) are the peaks' TrackStart NIS videos
  (above), not Big Challenge videos. ABC1ws is checked in game; DBC2 and EBC3 need a career at peaks 2 and 3.
  Libmpeg2 decodes all six standalone.
- MTNALIVE.MPC: no reference found in the ELF's strings.
- No comparison with the reference PCSX2 frames yet. Unchecked: the 64-pixel bars, the colours (BT.601 vs the
  stream's FCC matrix), and whether the IPU's alpha thresholds ever make texels transparent (the host uses 0x80
  everywhere).
- The D3D11 back end re-creates the texture on every upload (`CreateTexture` per new frame, 30 per second). An
  update in place (UpdateSubresource) would be cheaper. That is S8's back end, so it is left as it is.
- A movie whose file can't be opened hangs. The bad ABC1ws name showed it: the game's STREAM never reports the end
  of a stream it could not open, so `getVideoChunk` (`STREAM_get` + `SYNCTASK_run` until a chunk arrives or
  `STREAM_isendofstream`) spins forever, before any host code runs. Every name the game uses now resolves (the
  14 files on the disc). A guard would have to sit at `cMoviePlayer_init` or in the STREAM / FILESYS code.
