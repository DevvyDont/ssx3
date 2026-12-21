<!-- Published copy of the working note port/AUDIO.md (privacy-scrubbed and regenerated): do not edit it here. -->

# PC port audio (plat/audio, milestone P8)

Rounds P8a, P8b, P8c and P8d (2026-12-03). They cover the driver tick, the output sinks (null / WAV / SDL3), a software
SPU2 that follows SNDDRV.IRX (its envelope, Gaussian interpolation and reverb, at the chip's 48 kHz), and SNDDRV.IRX's
own software mixer for the IOP-CPU voices, with IOP RAM as a host image. The FE title and main menu play their music
and menu sounds; a race plays its music, speech, sound effects and the board. Read with PLATFORM.md (plat/audio, risk 6), BOOT.md (crashes 33, 37),
RACE.md (crash 11) and INPUT.md (scripted input).

## Status

| Piece | State | Where |
|---|---|---|
| Driver tick (`SNDDRV_thread`'s work at the output rate) | done: the game's own thread, unchanged | host/plat/audio.c |
| Output sink | null / WAV / SDL3 (Windows), 48 kHz | host/plat/audioout.c |
| EE mixer (`MIX_`, render kind 4: music, movies, speech streams) | the game's C at 36 kHz, upsampled to 48 kHz | src (unchanged), audio.c `Upsample` |
| SPU2 voices (render kind 8: FE menu sounds) | software SPU2 at 48 kHz: PS-ADPCM, flags, ADSR, Gaussian, volumes | host/plat/spu2.c |
| SPU2 driver logic (key on / off, ended voices) | as SNDDRV.IRX's `SNDIOP_updatevoices` | audio.c `RunVoices` |
| SPU2 reverb | both cores; libsd's presets read from the disc's LIBSD.IRX at start | spu2.c, audio.c `LoadReverbPresets` |
| IOP-CPU voices (render kind 0x100: the board on surfaces above 3) | SNDDRV.IRX's mixer: 8 / 16-bit PCM, sustain loops, linear or nearest resampling, ramped gains, 24 kHz upsampled to 48 kHz | host/plat/iopcpu.c, audio.c `RunIopVoices` |
| IOP RAM (heap, SIF DMA destinations) | a 2 MB image; IOP addresses stay IOP addresses | host/plat/iop.c `IopRamPtr` |
| SPU2 RAM (kind-8 sample data) | **4 MB** (the PS2's 2 MB raised, round R2C2: "SPU2 RAM" below) | audio.c `SPU_RAM_SIZE`, hook spu_reverb_area |
| IOP effect RPC (function 2) | dropped and logged (`SNDDRV_callIopRpc` replaced) | audio.c |
| DTS output (spdif mode 2, SetMode 3) | not supported: init forces PCM stereo | audio.c |

## Imported tracks' banks and the seam (round R2D, 2026-12-06)

Tricky's crowd bank (Crowd.bnk's used patches, 0.39 MB of sound memory) goes to bank slot 9 and its swap banks (one
patch each, samples in main memory: the EE mixer plays them) one at a time to slot 27, next to the course bank on
slot 8 (docs/tracks/TRICKY.md 22.8). pc/tracks' sound calls run in the sound seam's presentation scope
(PcSndSeamPresentation, pc/net/sndseam.cpp: not recorded with a frame, so a re-simulation does not undo them) and on
pc/tracks' own copy of BXrandom.

## SPU2 RAM: raised to 4 MB (round R2C2, 2026-12-05)

Memory pc-raise-hardware-limits: an imported Tricky course's bank (pc/tracks/sounds.cpp, TRICKY.md 22) is 87-363 KB
of PS-ADPCM, and a race leaves 251,136 bytes of the PS2's 2 MB free (Megaplex, SNDSYS_getLargestUnusedMem at the
attach). An SSX (2000) course's bank (100-291 KB, round T7H) is its BNKl version-4 bank converted to version 5 at
import (OG.md 19.1) and takes the same path; the host's audio is unchanged by it. The host's SPU2 RAM is now 4 MB:
- `SPU_RAM_SIZE` 0x400000 (the image, `SNDPLATFORM_download`'s bound, `Spu2Init`). The allocator
  (`SNDPLATFORM_memalloc`, `SNDDRV_clipFreeGap`) counts 64-byte units in unsigned 16-bit fields (SNDDRV_state
  +0x1A98..+0x1A9E, the segment table), so its end (`SNDDRV_state.high`, `SPU_END_UNIT`) is unit 0xFFFF: 4 MB less
  64 bytes. A voice key carries 23 address bits (8 MB): no change there.
- The game's `SNDDRV_setupSpuReverb` puts the reverb work area at the top of the PS2's 2 MB ((0x200000 - its size) >>
  6 into +0x1A9E) and `SNDDRV_clipFreeGap` keeps every allocation below it, so the raise alone would add nothing. The
  host's reverb runs in its own buffer (spu2.c `ring`), not in SPU2 RAM, so hook **spu_reverb_area** (a host-only
  PC_HOOK line after that store; pc/tracks/sounds.cpp) moves the start to the end (`PlatAudioSpuEndUnit`).
- Every world, the classic one too: the allocator is first fit from the bottom, so every allocation that fitted under
  the PS2's work area keeps its address; only one that failed before can succeed. No game code reads the limits
  (`SNDSYS_getLargestUnusedMem` / `SNDSYS_setMemLimits` have no caller outside the library). Classic gate identical
  (-O0 and -O2); the PS2 build byte-identical (elf_check).
- Measured: Megaplex's attach finds 2,348,288 bytes free and its 329 KB bank attaches; every voice gets a handle.

## Environment

| Variable | Effect |
|---|---|
| `SSX3_AUDIO=null\|wav\|sdl` | the device. The default is `sdl` on Windows and `null` on Linux. Linux has no SDL audio, so `sdl` falls back to null. |
| `SSX3_AUDIO_WAV=path` | tees any device into a 16-bit WAV. `wav` alone writes `ssx3_audio.wav`. The sizes are rewritten every 0.5 s, so a killed run still leaves a valid file. |
| `SSX3_AUDIO_VOLUME=0..1` | SDL output gain (`SDL_SetAudioStreamGain`) |
| `SSX3_AUDIO_LOG=1` | logs each voice start on all three engines (an IOP-CPU voice's sample: address, format, frames, loop), and each SPU2 / IOP-CPU voice's end |
| `SSX3_AUDIO_SOLO=ee\|spu2\|iop` | keeps only one engine in the output (a listening / check aid) |
| `SSX3_SPU2=0` | uses the null SPU2 engine instead (every keyed voice ends at once) |
| `SSX3_AUDIO_REVERB=0..9` | sends every SPU2 voice to that reverb mode at return level 0x4000 (a listening / check aid; 5 is hall) |

Windows recipe: add the variables to `WSLENV` (`SSX3_AUDIO_WAV/p` for the path). Example:
`SSX3_AUDIO=sdl SSX3_AUDIO_VOLUME=0.2 ... WSLENV=...:SSX3_AUDIO:SSX3_AUDIO_VOLUME ./ssx3_host.exe`.
Every 30 s of output the log reports the request-to-receipt time and the SDL queue checks, and (P8d) how many
samples were at full scale: in the EE mixer's PCM (the game's own clamp) and in the output.

## Retail: what `SNDDRV_thread` does per buffer

Source: `src/ealib/seg_2B4578.c`. On the PS2, `SNDPLATFORM_init` does the following:
- picks the frame length `SNDDRV_state+0x1AB0`: 0x100 / 0x180 / 0x200 frames at 24 / 36 / 48 kHz;
- lays out the command buffer (`SNDDRV_buildIopCommandBuffer`);
- loads SNDDRV.IRX, binds RPC 0x534E44 ("SND") and registers SIF command handler 1 (`SNDDRV_handleSifCommand`);
- starts `SNDDRV_thread` at priority 6 (stack 0x6000), then sets the caller's priority to 100;
- installs `SNDDRV_vblankHandler` on INTC 2 when `updateperiod == -1` (`sndgs.unk_1C4` = 16.68 ms NTSC);
- sends RPC function 0 (20 bytes, below).

The IOP asks for each buffer with SIF command mode 0. The handler stores the value at `+0x1B04` and signals the
thread's semaphore `+0x1AA4` (max count 1). Mode 2 completes a sound-RAM transfer.

Per signal, the thread (unchanged on the host) runs:
1. the lock hook `gMutexLockFn` (`SNDI_mutexlock`), then `sndgs.profileenter`;
2. `SNDSYSI_timerservice(94)`: 36000 / 384 = 93.75 buffers per second, which catches the 100 Hz server up;
3. `updatetick++` when there is no vblank handler, then `SNDSYSI_variabletimerservice`;
4. copies the IOP's 576-byte reply from `+0xA40` to `+0x800`, then `SNDDRV_getEndedVoices` frees ended voices;
5. VU0 save, and the fast-RAM (scratchpad) save when `+0x1AAE` is set (0 in SSX 3);
6. `MIX_audio(pcm blocks, frame length)`: the EE mixer writes 16-bit PCM straight into the command buffer;
7. the DTS encoder hook when spdif mode bit 2 is set, or a copy of channel 0 to channel 1 for mono;
8. restores VU0 and the scratchpad, then `SNDPKTPLAYI_flushcallbackdata`;
9. stamps `servertick` into the head (tag 0) and tail (tag 5) words;
10. `FlushCache(0)`, then with interrupts off `sceSifSetDma(D_0050C800, 1)`, which sends the whole command buffer
    to the IOP;
11. `profileleave`, then unlock.

### Output format

The output is set by `cPS2SoundManager::SetMode`, modes 0-2:
- **Rate:** 36000 Hz for the EE mixer. The IOP-CPU voices run at 24000 Hz. The SPU2 itself always runs at 48 kHz:
  a buffer is 512 SPU2 samples at any of the three rates.
- **Buffers:** 384 frames each, 93.75 per second, as planar int16, one block per output channel.
- **Channels:** 2 (`outputchannels`), no LFE.
- **Voices:** 16 EE mixer, 8 IOP-CPU, 48 SPU2.
- **Render modes:** 72, 320, 68, 40, 288, 36.
  - Bit 4 is the EE mixer, bit 8 the SPU2 and bit 0x100 the IOP CPU.
  - 0x20 / 0x40 are not decoded.

Mode 3 (DTS) is different: 4 channels, 24 SPU2 voices doubled as "+0x18 twins", spdif mode 2, and `DTSENC_install`.

### The command buffer (`D_00512B80`, 11264 bytes, `SNDDRV_buildIopCommandBuffer`)

Tagged blocks, each a word tag first:

| Tag | Contents | Pointer |
|---|---|---|
| 0 | 0xC bytes: word 0 the tick stamp, word 1 the total length | `+0xCB4` |
| 3 | size word, then the 672-byte voice block (padded to 16) | `+0xCB0` |
| 2 | only with `routemaincpufxtoiopcpu`: the EE mixer's effect send, rate*4 bytes | `MIX_setFxSendOutput` |
| 1 | 0xC header (word 0 = PCM bytes), then per output channel `rate*512/48000` int16 frames | `+0x1ABC[]` |
| 4 | only in DTS mode: a 0x800-byte encoded block | `+0x1AF4` |
| 5 | 0xC bytes: word 0 the tick stamp again (a torn-read check) | `+0xCB8` |
| 6 | the end | |

### The voice block (672 bytes): what the voice engine reads

| Offset | Field | Written by |
|---|---|---|
| 0x000 | u64 fx mask: SPU2 voices sent to the reverb | `SNDPLATFORM_setfxlevel` (bus-0 send != 0) |
| 0x008 | u64 dry mask: SPU2 voices heard dry (init: all 48) | `SNDDRV_applyDryLevel` |
| 0x010..0x012 | reverb mode 0..9, then the echo / delay modes' delay and feedback (libsd's attr) | `SNDDRV_setupSpuReverb` (mode from bus type: 5 room, 10/20/30 studio A/B/C, 40 hall, 50 space, 100 pipe, 110 delay, 120 echo) |
| 0x013 | IOP-CPU resample quality | init |
| 0x014 / 0x016 | reverb output levels (pan * 32767) | `SNDDRV_setSpuReverbLevels` |
| 0x020 + 8*v | SPU2 voice v (48): `int key; short pitch; s8 gain[2]` | below |
| 0x1A0 + 16*v | IOP-CPU voice v (16): `int key; short pitch; s8 vol[6]; s8 fxsend[4]` | below |

- **Key.** `key = address | (sequence << 23)`. `SNDPLATFORM_playtimbre` adds 0x800000 to the sequence per voice.
  - For kind 8 the address is the sample's SPU2 RAM byte address; for kind 0x100 it is in the IOP heap.
  - 0 means off: `SNDPLATFORM_stop` clears it.
  - A new non-zero key means key-on at `key & 0x7FFFFF`.
- **SPU2 pitch.** `samplerate * 4096 / 48000 * finalpitch >> 12`, capped at 0x3FFF: a 4.12 step at 48 kHz.
- **IOP-CPU pitch.** The same against `outputrateiopcpu` (24000).
- **SPU2 gain bytes.** `speakerGain * finalvol * 127`.
  - +6 gets speaker 1's gain and +7 speaker 0's (`SNDDRV_applyVolume`).
  - The sign can be negative: phase inversion, used by surround panning.
- **What is not sent.** No ADSR, loop address or start-address register is on the EE side. SNDDRV.IRX sets them
  itself at each key-on: a fixed envelope and the safe loop (next section).

### The reply (576 bytes at `SNDDRV_state+0xA40`; the init RPC passes its address)

| Offset | Field |
|---|---|
| 0x000 | 15 words, not read on the EE side (found so far) |
| 0x03C + 8*v | SPU2 voice v: key echo, then the voice's current SPU2 address, 0 once it has ended |
| 0x1BC + 8*v | IOP-CPU voice v: key echo, then its play position in samples, -1 once it has ended |
| 0x23C | 1 word |

- **The EE's key copy.** `SNDDRV_getEndedVoices` compares the reply's key echo with the block's key. While they differ,
  the IOP has not seen the key-on yet, so the EE copy's address resets to `key & 0x7FFFFF`.
- **Ended voices.** When they match and the address is 0, the master voice's group is freed (`SNDVOICEI_free`).
- **Play position.** `SNDPLATFORM_getcurframe` turns the address into a position: `(addr - start) * 28 / 16`.
- **Init RPC (function 0).** 20 bytes: version 0x80303, reply address, a word, rate 36000 (u16), IOP-CPU rate 24000
  (u16), output channels, LFE, IOP-CPU voices, and the SPU2-fx-to-IOP route.
- **Other functions.** 1 stops the driver. 2 is the IOP-CPU effect (`SNDDRV_setupIopEffect`: "FX" or a custom effect's
  data).

## SNDDRV.IRX: the IOP side of the voices (round P8b)

Source: SNDDRV.IRX from the user's disc (`DATA/MODULES`), read in scratch only. It keeps its symbol table, so the
names below are its own. It drives the SPU2 through Sony's LIBSD.IRX (`sceSdSetParam` / `SetAddr` / `SetSwitch` /
`SetEffectAttr`). Voice v is core v / 24, voice v % 24. Once per received buffer, `SNDIOP_updatevoices` does this:

1. **Reverb** (`SNDIOP_checkspueffect`).
   - The return volume EVOL (both cores) moves toward block +0x14 / +0x16 by 2048 per tick.
   - A new mode at +0x10 first takes EVOL down to 0. Then it moves core 1's work-area end (0x1C0000 for a mode,
     0x1E0000 for none) and calls `sceSdSetEffectAttr` on both cores. The attr is `{core, mode, depth L / R = 0,
     delay = +0x11, feedback = +0x12}`.
   - It clears the work area by DMA, 4 KB per tick, and only then raises EVOL again.
2. **Routing.** A changed dry mask (+0x08) writes VMIXL / VMIXR, and a changed fx mask (+0x00) writes VMIXEL / VMIXER.
3. **Pitch and volume.** Per voice, a changed pitch is written.
   - A changed gain byte starts a hardware volume sweep (`SNDIOP_spusetvol`). It reads the current VOLX, then picks
     a sweep rate from a 128-entry table in SNDDRV's .data, indexed by half the difference.
   - The table is sized so the sweep covers the difference in about one tick. The next tick writes the fixed volume
     once it is within 2.
   - The host ramps linearly to the new gain across the buffer instead, and embeds no table.
4. **Key-on.** A new non-zero key (`key & 0x7FFFFF`) is handled by its envelope:
   - **ENVX != 0** (the voice is still sounding): the voice is only keyed off. The key stays unseen, so the key-on
     happens on the next tick.
   - **Otherwise:** SSA = the address, LSAX = 0x5000, ADSR1 = 0x000F, ADSR2 = 0x0005, and VOLL / VOLR are set as
     fixed values: `b * 129` for b >= 0, else `(b << 7) & 0x7F80`. That is the 15-bit field, so a volume of about
     b * 258.
   - The voice joins the KON mask.
   - A cleared key joins the KOFF mask.
5. **Updates.** The IOP-CPU voices (`SNDIOP_updateiopvoices`), then KON and KOFF for both cores.
6. **Reply.** The key echo, then the address:
   - the key's address on a tick that keyed (or deferred) the voice;
   - otherwise NAX, or 0 when NAX < 0x5040.

What this means:
- **The envelope is fixed.** ADSR1 0x000F is the fastest linear attack (0 to 0x7FFF in 3 samples), with no decay
  because the sustain level is 0xF. ADSR2 0x0005 holds the sustain at the top (linear increase, rate 0) and releases
  linearly with shift 5: -512 a sample, 64 samples, 1.3 ms. Every envelope you hear is the sample's own shape and
  the EE's gains.
- **The safe loop.** `SNDIOP_init` uploads four silent blocks with flag 7 (loop start, end, repeat) to 0x5000..0x503F.
  This is why the sound-RAM range starts at unit 321 (0x5040).
  - A voice ends when it reads there: its sample's last block ends (with or without repeat) and no loop-start flag
    replaced LSAX.
  - A sample with a loop-start flag loops in place and is never reported ended. It must be stopped.
  - An end without repeat also mutes the voice at once (release, ENVX 0). An end with repeat into the safe loop
    keeps ENVX at the top, so the next key-on of that voice goes through the one-tick key-off above.
- **The reverb presets live in LIBSD.IRX,** not in the ELF or SNDDRV. Its .data holds 10 work-area sizes (32-bit
  words, in 8-byte units), then 10 records of 0x44 bytes, one per mode. Each record is a 32-bit register mask (0
  in the table: write all), then the 32 reverb registers in the psx-spx order (dAPF1 .. vRIN).
  - The address registers count 8-byte units, and libsd writes them `<< 2` as SPU2 word addresses.
  - These are the PS2 library's own values. The host uses them, not the PS1 presets psx-spx lists.
  - For echo (7) and delay (8), `sceSdSetEffectAttr` rewrites mLSAME, mRSAME, dLSAME, mLCOMB1 and mLAPF1 / mRAPF1
    from the delay, and vWALL = feedback * 258. It writes only those (mask 0x0C011C80). The other registers keep
    whatever the previous mode left.
  - The EE's `SNDDRV_reverbWorkSizeTable` is the same sizes in bytes, plus 0x20000 from mode 1 on: core 1's area.
- **The FE never sets a reverb mode** (mode 0) and sends nothing wet.

## SNDDRV.IRX: the IOP-CPU voices (round P8c)

The IOP-CPU voices run on a copy of EA's `MIX_` library built into SNDDRV.IRX. It is an integer build (the IOP has no
FPU), and older and smaller than the EE's: `MIX_playinit` knows three formats. Once per received buffer,
`SNDIOP_updateiopvoices` does this for voices 0..7 (the voice block's +0x1A0 entries):

1. A new resample quality (+0x13) goes to `MIX_setresamplequality`. Then each voice's key is echoed into the reply.
2. A changed pitch goes to `MIX_setpitch(v, pitch << 4)`: a 16.16 step at 24 kHz, capped at 4.0.
   - The first call puts a resampler node into the voice's chain: `SFILTERI_rs16linear` when the quality is 25 or
     more, else `SFILTERI_rs16nearest`.
   - SSX 3 sets quality 50, so the IOP-CPU voices interpolate linearly.
3. Changed gain bytes call `SNDMIX_setdrygain` for every output channel (`SNDIOP_setiopvoicevol`).
   - The gain is `b * 258` (or `b << 8` when negative). The mixer uses it `>> 8`, and the 24 kHz mix is `>> 7` on
     output, so the gain is `b * 258 / 32768`, as for the SPU2.
   - Channel j is speaker j, as for the EE mixer's blocks. `SNDDRV_applyVolume` writes `finalvol * drylevel / 127 *
     speaker gain * 127`.
4. A changed effect send (+0xC) calls `SNDMIX_setwetgain(v, 0, b << 8)`. It feeds the IOP's own effect, which
   RPC 2 sets up.
5. A new key does the following:
   - `MIX_stop` if the voice plays;
   - `MIX_playinit(v, hdr[1], 1, hdr + 16, -1, 0, 1, total, sustainStart, sustainEnd, 0, 0, hdr[0], 0)` on the
     16-byte sample header at `key & 0x7FFFFF` (below);
   - `MIX_setpitch`, the gains, the effect send, and `MIX_play`;
   - position 0 in the reply.

   A cleared key stops the voice and replies -1.
6. A voice that plays replies `MIX_getframe` (the decoder's frame, at least 0).
   - The mixer's channel-over callback `SNDIOP_mixvoicefree` clears the voice and replies -1 once its sample has run
     out.
   - `SNDDRV_getEndedVoices` on the EE then frees it.

**The sample header** (IOP RAM, 16 bytes, then the data):

| Offset | Field |
|---|---|
| +0 | the codec version |
| +1 | the format: 8 is 16-bit PCM, 9 is 8-bit PCM (`SNDI_decode8to32`: the byte << 8), 10 is EA-XA |
| +4 | sustain start |
| +8 | sustain end |
| +12 | the frame count |

A sustain end of 1 or more picks the looping unpacker `SFILTER_unpacklf`. It plays up to the sustain end, then
wraps to the sustain start for ever, so the voice has to be stopped. Otherwise `SFILTER_unpackf` plays the frame
count and ends.

**Output.** `SNDIOP_ee36_iop24_spu48` builds the SPU2's 48 kHz input:
- the EE's 36 kHz PCM, interpolated linearly;
- plus the 24 kHz IOP mix, each sample used twice through an average;
- plus the SPU input buffer;
- clamped to 16 bits.

The host upsamples both with its windowed sinc instead (`Upsample`, 2 phases for 24 kHz).

**What uses it.** Only the board. BANKS.INF has `BOARD = "zboard.bnk"` (the IOP bank) and `SPUBOARD =
"zboardSPU.bnk"`. `cSSXAudio_GetBoardBank` picks BOARD for surfaces above 3 and SPUBOARD for 0..3. `BeginGlide` plays
patch `n * 8 + 4` and `BeginCarve` plays `n * 8 + 3`. Their gains come every frame from `GlideProgram` / the carve
program (the rider's speed), through a bank-monitor instance.

A scan of every bank on the disc found exactly one with an IOP-CPU section (`iopcpusize` > 0): the 131 in AUDIO.BIG
and the 11 loose ones. That bank is zboard.bnk, 0x40660 bytes. It holds six samples, all format 9 (8-bit), version 0:
five sustain loops (115303, 35898, 29157, 40182 and 29220 frames) and one one-shot of 13858 frames. **EA-XA is never
used on the IOP**, so the host has no decoder for it. A format-10 voice is logged and ends at once.

**IOP addresses.** The key packs the sample's IOP address into 23 bits. The old host heap (`calloc`, mmap'd high) did
not fit, so plat/iop now keeps IOP RAM as a 2 MB host image (`IopRamPtr`):
- `sceSifAllocIopHeap` returns IOP addresses from 0x80000 up, first fit in 256-byte units.
- `func_0042AD08` (`sceSifFreeIopHeap`, `SNDPLATFORM_memfree`'s kind 0x100) frees.
- `sceSifSetDma` copies other transfers into the image. The sound driver's own transfer goes to `AudioSifDma`.
- `SNDPLATFORM_download` and the voice engine translate through the image.

The EE side never dereferences an IOP address. Its users are:
- `SNDPLATFORM_memalloc` / `memfree` and `SNDbankadd`'s downloads;
- the real `SNDPLATFORM_init`'s 4 KB block (replaced on the host);
- `NetLib_startQueue`, which ORs KSEG1 into the address and passes it to the IOP by SIF DMA and command 1.

## What a race plays (round P8c: Linux, `SSX3_DEBUGFE=1`, Start at 1300, scripted rides of 100 and 210 s)

| Engine | What |
|---|---|
| EE mixer (kind 4, render mode 0x24) | the music (one 6-channel 32 kHz stream), and mono voices at 16 kHz (30 in 210 s) and 22.05 kHz (13), stereo ones at 22.05 / 32 kHz: speech, the crowd's MIDI cheers, ambience |
| SPU2 (kind 8) | the sound effects: the board on surfaces 0..3 (zboardSPU.bnk: three voices keyed at the start, at gain 0), landings, the crowd's patches, the mountain's ambience. Mostly 16 / 22.05 kHz, all panned to the centre in this ride (L/R correlation 1.000) |
| IOP-CPU (kind 0x100) | the board on surfaces 4..7 only (zboard.bnk). The scripted rides on ARA1 never reached one: the rider's surface stayed 0 |
| SPU2 reverb | none: block +0x10 stays 0, the fx mask stays 0, no voice is sent wet |
| IOP effect (RPC 2) | never called |

## What the FE plays (`SSX3_AUDIO_LOG=1`, Linux, script `900-+6:start,+300-+6:down,...`)

| When | Engine | What |
|---|---|---|
| 5.8 s (title) on | EE mixer voices 0-5 | one 6-channel 32 kHz stream, render mode 0x24: the FE music (likely 5.1: in stereo the layout mutes channel 5) |
| 14.8 s (START) | SPU2 voices 0-5 | three stereo pairs at 44.1 kHz. Voices 2/3 are panned 40/0 and 0/40 and last 1.0 s. Voices 0/1 and 4/5 start at gain 0 and get gains later (the level after 1.0 s is theirs), and last 1.9 s. |
| each menu move | SPU2, the next free voice | mono sample at 0x013020, pitch 0xEB3 (44.1 kHz), gains 73/73, 0.30 s, ended by its end flag |
| (none) | IOP-CPU | no kind-0x100 voice in the FE |

No effect sends (fx mask) in the FE, so there is no reverb.

## Channel order (deduced, to confirm by ear)

The speakers are numbered by the layout's angles. The stereo layout is `virtualspkrcfg3d` row 1 (0x4000, 0xC000).
A stereo SFX pair puts sample channel 0 (left, by every EA convention) on gain byte +6, which is speaker 1's gain.
So +6 is the SPU2's left volume, and **speaker 1 is left, speaker 0 is right** (clockwise angles: 0xC000 = 270° =
left).

The EE mixer writes output block i for speaker i, so the host sends block 1 as left and block 0 as right
(`IopReceive`). The SPU2 voices use +6 as left. If the stereo image sounds mirrored, both of those lines flip
together.

## The race mix's clipping (round P8d)

**Finding: the clipping is the game's own and a PS2 clips there too.** It happens inside the EE mixer, in
`SFILTER_ft16`, the stage that clamps the float mix to 16 bits. The host leaves it as it is, and no host stage adds
any.

**Stage by stage.** Linux, `SSX3_DEBUGFE=1`, P8c's `ride2.txt` ride, Start at 21.7 s. A scratch measurement build
read each stage. The counts are samples above full scale (both channels):

| Stage | 20-30 s | 30-40 s | after 40 s |
|---|---|---|---|
| EE float mix (`pmixbuf`, before the clamp), 36 kHz | 874, max 43956 | 1551, max 60682 (+5.4 dBFS) | none, max 26-30k |
| EE PCM (after the clamp) | 874 at full scale | 1551 | none |
| EE PCM upsampled to 48 kHz | 591, max 32995 | 990, max 35850 | none |
| plus the SPU2 and IOP-CPU voices | 591 | 997 | none |
| output (int16), full scale per 10 s (`clip.py`; the patched build's own run) | 752 | 1120 | 26, then 0 |

- The first two rows have the same counts: every sample over full scale in the float mix is clamped by the game's
  own stage.
- The upsampler's overshoot (to 35850) is ringing around clipped flat tops. The host clamps it at the output, and it
  gives fewer full-scale samples at 48 kHz than the 36 kHz PCM holds. The PS2's linear interpolation has no overshoot.
- The voices added after the EE stage add 7 clipped samples in 20 s.
- The fork HEAD build gives the same profile: 753 / 1117 / 8.

**What sums over full scale.** It all happens in the race intro, 22-40 s. Per class, as float mixes:

| Source | Alone |
|---|---|
| The intro stream (6 channels, 32 kHz, 23.7-34.5 s, `finalvol` 0.82) | max 55884, 176 samples over full scale |
| The other mixer voices | max 65848 |

- **The 6-channel fold.** For 5 or 6 channels into 2 speakers, `func_003C38E0` takes layout row 3. That row is
  `SNDI_setDefaultSpeakerLayouts`' copy of the retail table `D_0044E210`:
  - channel azimuth offsets E000, 0, 2000, 2000, E000, with gain 0x7FFF, and channel 5 (the LFE) at gain 0;
  - so front left and surround left go fully to the left speaker, front right and surround right fully to the right,
    and the centre goes to both at 181/255 (0.71).
  - The measured gains are exactly that: L = 0.82 x (FL + SL) + 0.58 x C. That fold has no headroom.
- **A doubled sound.** Bank 9 patch 1 is a 7.1 s, 16 kHz positional sound. A Luno world script starts it (at 22.3 s
  and 28.5 s) through `AttachAudioFunc`, `cSSXAudio_AttachSound`, `cBankSys_SFX_End` and `SNDBANK_play`.
  - The patch has two timbres that are the same apart from their records: velocity and key 0..127, pan 64, volume
    127, 114252 frames, sample offset 19776.
  - `SNDBANKI_playpatch` (matched) starts both, so the same sample plays twice in step: +6 dB. The source peak is
    30043, at about 0.46 per copy per speaker.
- **Data and code.** The tables are retail data. `func_003C38E0`'s draft differs from retail only in relocation
  spelling (stuck.md (private notes)). The bank comes from the disc. The volumes are the defaults (no memory card).

**What a PS2 does after the EE.** From SNDDRV.IRX and LIBSD.IRX:
1. `SNDIOP_ee36_iop24_spu48` interpolates the EE's PCM linearly, with no scale, adds the IOP mix (`>> 7`) and the SPU
   buffer, and clamps to 16 bits.
2. The SPU2 takes the result as core 0's sound-data input (`sceSdBlockTrans` core 0, write | loop).
3. The volumes are all unity, so nothing attenuates:
   - core 0's BVOL is 0x7FFF. `SNDIOP_updatevoices` sets it on its third tick (0 before that).
   - MMIX is 0xFC0 on core 0 and 0xFCC on core 1.
   - MVOL is 0x3FFF on both cores, from the end of `SNDIOP_init`.
   - Core 1's AVOL is 0x7FFF, from libsd's init.
4. In every stereo mode the command buffer carries two PCM blocks, so 6-channel content never leaves the EE.

**A limiter.** It would have to act before the clamp, since a limiter after the IOP stage cannot undo it. One way is
for plat/audio to replace the output nodes' `filterfn` (`sndmix.ft16s[i]`) with a host function that scales by a
headroom and then calls `SFILTER_ft16`. It would be about 20 lines, off by default. Not built: the default stays
faithful (a PS2 clips here too); an opt-in headroom setting belongs with the PC settings work (RENDERER3D S8).

## The board's gains (round P8d)

**Finding: the gain path works.** The zboardSPU voices' gain 0 in P8c's rides is the game's design: the rider was
rarely on the ground.

`cSSXAudio::HandleGlide` sets volume 0 in these cases:
- in MS_Air or MS_Handplant (no glide program runs);
- in MS_Wipeout;
- when paused.

In MS_Static (the intro) the speed is 0, so the glide program gives 0.

A scratch src patch logged the glide's inputs every 30 calls. The ride (ride2, 22-69 s) ran:
- MS_Static from 22 to 31 s;
- then each time Air (2-3 s), MS_Wipeout (3-5 s) and the ground (3-6 s).

That is 19 of 94 half-second samples on the ground.

On the ground, the gains are not 0:

| Surface | Glide volume | SPU2 gain bytes |
|---|---|---|
| 1 (powder, eST 2) | 13-34 | 2-15 (zboardSPU patch 12, the glide; patch 11, the carve, a stereo pair) |
| 0 (packed snow, the normal piste) | 16-86 | 3-21 (patch 4) |

- **Surface 0 is normal.** `cSSXAudio::Surface` maps packed snow (and undefined, slush, ...) to 0.
- **For S0c.** In this scripted ride the rider wipes out after every jump, with SnowOffset -5..-41 while in
  MS_Wipeout. Whether that comes from the script (input held through the landing) or from the landing physics is
  worth a look.

## The MicroTalk decoder trusts its stream (round N1J)

`CMTBLKDecf_Decode` (codec version 1) applies raw-PCM patches whose offset and count come from the stream, with no
bound (both are 16-bit). A decoder that reads bytes that are not its sample writes up to 32,767 samples from its
frame buffer on, over whatever follows it in EA's sound heap. That happens when a bank is reloaded under a voice still
playing it. Round N1J's crash was such a voice: a looped sound orphaned by a re-simulation without the sound seam
(docs/online/ROLLBACK.md §6.1). It overwrote another voice's resampler node, and the mixer called a sample. The
retail decoder behaves the same; the bug is a voice that outlives its bank, so the decoder stays as it is.

## Host design

- **Init.** `SNDPLATFORM_init` (replaced) does the real init's EE half in its order:
  - frame length, the command buffer, dry mask, reverb levels, sound-RAM range 321..0x8000 units;
  - the semaphore, the IOP heap block, `SNDDRV_thread` at priority 6, `applyFxBus(8 / 4)`;
  - `MIX_create`, the vblank handler, `started`, `SNDI_setDefaultSpeakerLayouts`. The old null init skipped the
    speaker layouts, so every gain would have been 0.
  - It loads no module and binds no RPC.
- **The IOP's request.** An EE kernel alarm chain (`TickAlarm`; alarms are delivered at scheduling points) calls the
  game's `SNDDRV_handleSifCommand` with mode 0 once per buffer.
  - The schedule comes from the host clock. A tick more than 100 ms late resynchronises instead of catching up.
  - With SDL, the device's queue (`SDL_GetAudioStreamQueued`) also steers it: below 2 buffers it asks early, above 8
    it waits a buffer.
  - An underrun plays silence inside SDL. The game thread never waits on the device.
- **The IOP's receipt.** `sceSifSetDma` is plat/iop's (P8c; P8a had it in audio.c).
  - It hands the sound driver's descriptor `D_0050C800` to audio.c's `AudioSifDma`.
  - It copies any other transfer into the IOP RAM image, and stops the run when the destination is outside IOP RAM.

  On receipt, `IopReceive`:
  - logs voice starts;
  - upsamples the EE PCM (`Upsample`, below);
  - runs the IOP-CPU voices (`RunIopVoices`, P8c) at 24 kHz and upsamples their mix the same way;
  - runs the SPU2 voices (`RunVoices`): `SNDIOP_updatevoices`' logic above, a 512-sample render into the mix, and
    the reply;
  - clamps the mix to int16 and writes it to the sink.
- **48 kHz output (P8b).** The SPU2 runs at 48 kHz, and the sink does too.
  - The EE mixer's 384 frames at 36 kHz go up to 512 with a polyphase windowed sinc. It has 4 phases, 32 taps each,
    a Blackman window, and a cutoff at 0.45 of the input rate. 24 kHz uses 2 phases; 48 kHz passes through.
  - The PS2 is built the same way: the IOP resamples the EE PCM for the 48 kHz SPU2.
  - The alternative was rendering the SPU2 at 48 kHz and then downsampling to 36 kHz. It needs the same kind of
    filter, and the voices would then be resampled twice on a 48 kHz device (48 to 36 by the host, then 36 to 48 by
    SDL). With a 48 kHz output, voices and reverb are rendered at their own rate and never resampled. The music is
    resampled once (by the host instead of SDL), and SDL passes 48 kHz through on a 48 kHz device.
- **The software SPU2 (spu2.c),** after psx-spx's SPU chapters (the SPU2 cores run the same voice and reverb logic):
  - PS-ADPCM blocks and their flags. Loop start sets LSAX. End jumps to LSAX, and an end without repeat also sets
    the release with ENVX 0. The voice keeps reading.
  - A 4.12 pitch counter and the 4-point Gaussian interpolation over the chip's 512-entry table. The table is a
    hardware constant documented in psx-spx and cross-checked.
  - The ADSR: rates as shift / step, linear and exponential, and the exponential increase slowing above 0x6000.
    Decay ends at once when the level is already below the sustain level. That differs from emulators that take
    one decay step first: with sustain 0xF they dip to half for a sample at each key-on.
  - Volumes are fixed at key-on, and later changes are ramped over the buffer.
  - A voice silent in a block that loops on itself (the safe loop) is parked and costs nothing.
  - **Reverb, per core** (24 voices each):
    - The wet sum goes down to 24 kHz through the 39-tap half-band filter. The psx-spx formula (same-side and
      cross reflections, 4 combs, 2 all-passes) runs in a ring the size of the mode's work area. The result comes
      back up through the same filter, times EVOL.
    - The two cores' outputs are summed; the PS2's core-to-core routing is not modelled.
- **Reverb presets from the disc.** At the first tick, `LoadReverbPresets` reads `DATA/MODULES/LIBSD.IRX` from
  `SSX3_ISO` through a small ISO 9660 walk. It finds the table by its shape in the module's .data, as described
  above. `IsReverbTable` checks:
  - the record shape;
  - mode 0's input volumes at 0 and the other modes' at 0x8000;
  - every address register inside its mode's work area;
  - the sizes against the EE's `SNDDRV_reverbWorkSizeTable`.

  Exactly one match is required, otherwise the reverb is off and the log says why. Nothing from the module is in
  the source.
- **Uncached command buffer.** The builder writes the command buffer through the EE's uncached view
  (`D_00512B80 | 0x20000000`).
  - On Windows that view of .data / .bss is emulated page by page (mem.c), and the mixer stalled the game: 14 frames
    in 45 s.
  - The init moves the buffer's pointers to the cached view (`UseCachedCommandBuffer`). The host is coherent, so
    this is behaviour-preserving.
  - Tag 2 (unused by SSX 3) would still sit in the mirror.

## Verification (2026-12-03)

- **Linux, 70 s run** (title, then START, then four menu moves; `final.wav` in scratch).
  - 36000 Hz stereo; the first sound is 5.85 s into the output, and it is continuous from there to the end (69.2 s)
    with no silent run of 192 frames or more.
  - RMS: about -28 dBFS on the title, -16 dBFS in the main menu (louder music), -24 / -18 dBFS during the START
    sound.
  - Spectrum peaks at 59 / 177 / 156 Hz; centroid 3.6 kHz.
  - No clicks: the mean |sample jump| at buffer joins is 476, against 470 elsewhere. No jump exceeds
    max(4 x p99.9, 2000).
  - The menu moves lift the mix from -16 to -12 dBFS for 0.3 s.
  - Request to receipt: mean 0.07 ms, max 0.48 ms.
- **SPU2 only** (`SSX3_AUDIO_SOLO=spu2`).
  - The START sound is a 1.9 s whoosh decaying smoothly from -17 to -45 dBFS.
  - Each menu move is a 0.30 s sound, peak -19 dBFS, centroid 1.6 kHz.
  - Every voice ends by its own end flag, and the voices are freed.
- **Windows, hidden, 45 s each.** A measurement-only `window.c` (not in the patch) gave the frame gaps after pump 600:

  | Run | Mean | Max | > 20 ms | > 33 ms | Pumps |
  |---|---|---|---|---|---|
  | Before (fork HEAD, no sound), two runs | 16.68-16.71 ms | 35.8-38.3 ms | 323-410 | 28-48 | 2504-2524 |
  | `SSX3_AUDIO=null` | 16.69 ms | 36.7 ms | 336 | 49 | 2504 |
  | `SSX3_AUDIO=sdl` (volume 0.1) | 16.68 ms | 20.1 ms | 1 | 0 | 2534 |

  - With `SSX3_AUDIO=sdl` there were 0 underrun checks, and the device asked early (low queue) 36 times in 30 s. The
    SDL tee WAV matches the Linux one.
  - The pacing is no worse. The SDL run was steadier, probably because an open audio device changes Windows' timer
    behaviour.

## Verification, round P8b (2026-12-03)

Scratch `audio2/`: `ut/` holds the spu2.c unit checks, and `lin0` is the fork HEAD build used as the P8a baseline.

**Envelope.**
- The driver's ADSR traced per sample through `Spu2Envelope`: 14336, 28672, then 0x7FFF from the third sample. At
  key-off, -512 a sample, so 0 after 64 samples (1.3 ms).
- A general set of rates, against the psx-spx formulas:

  | Case | Measured | Expected |
  |---|---|---|
  | Linear attack, rate 0x28 | 0x7FFF after 2340 samples | 2341 |
  | Exponential decay, shift 4, 0x7FFF to sustain 0x4000 | 22 samples | 22 |
  | Exponential release, shift 10, half level | 1299 samples | about 1420; the step's floor makes it shorter |

**Interpolation.** A 1 s sine at 44.1 kHz was PS-ADPCM-encoded and played at pitch 0xEB3:

| Tone | P8a (linear, 36 kHz): image | P8b (Gaussian, 48 kHz): image |
|---|---|---|
| 5 kHz | -35.5 dB, folded to 3.1 kHz | -57.7 dB at 8.9 kHz |
| 12 kHz | -16.5 dB at 3.9 kHz | -29.4 dB at 15.9 kHz |

- The Gaussian's high-frequency roll-off is the hardware's: -0.3 dB at 5 kHz and -1.8 dB at 12 kHz against linear.

**Reverb.** A click on a wet voice, with LIBSD's presets read from the scratch copy of the module:
- Stable in every mode: the output decays, with no growth.
- Room falls 60 dB in 1.0 s; hall, space and pipe take longer than 4 s.
- L/R correlation is 0.00-0.17.

**In the game, Linux, 75 s** (title, START, four menu moves):

| Check | P8b (48 kHz) | P8a |
|---|---|---|
| RMS | -28 dBFS title, -16 dBFS menu | the same |
| Spectrum peaks | 59 / 177 / 156 Hz | the same |
| Continuity | continuous from 5.87 s; no silent run of 256 frames or more | |
| Mean jump at buffer joins | 367.6 (367.7 elsewhere) | |
| Jumps above max(4 x p99.9, 2000) | none | |
| Request to receipt | mean 0.06-0.07 ms | the same |

The voice timings in the log are P8a's: START 1.0 s / 1.9 s, menu moves 28 buffers. Every voice ends through the
safe loop.

**SPU2 only.**

| Sound | Onset | End | 10 ms RMS | 14-18 kHz | 18-22.05 kHz | > 22.05 kHz (images) |
|---|---|---|---|---|---|---|
| Menu move | about 2 samples (the Gaussian's history) | the end flag repeats into the safe loop, so the tail fades 93, 66, 6 | as P8a | -62.7 dB (P8a -57.9, with folded aliases) | -67.4 dB | -72.9 dB |
| START | | | as P8a | -39.8 dB (P8a -36.5) | -47.9 dB | -55.5 dB |

- The menu move's P8a end was a step from 95 to 0.

**`SSX3_AUDIO_REVERB=5` (hall) on the menu.** The menu move gets a tail falling about 2 dB per 50 ms, and its L/R
correlation drops from 1.00 to 0.84.

**Windows, hidden.**
- A 45 s WAV run: the presets load from the disc through the Windows path. No jumps, and the buffer joins match
  elsewhere.
- One SDL run of 40 s (volume 0.15): a 48 kHz stream; in 30 s the device asked early 48 times and had 1 underrun
  check.

## Verification, round P8c (2026-12-03)

Scratch `audio3/`. `ut/ut_iop.c` runs the unit checks of iopcpu.c on zboard.bnk's IOP section. `tools/wavan.c` is the
WAV statistics tool (no numpy on this machine). The `lint` / `wint` builds add a scratch-only src patch,
`testpatch/90-test-surface.patch`, which is not delivered:
- `SSX3_TEST_SURFACE=4` maps surfaces 0..3 to 4 in `BeginGlide` / `BeginCarve`, so the board plays from zboard.bnk on
  the IOP-CPU voices;
- `SSX3_TEST_MODE=3` forces `cPS2SoundManager::SetMode(3)` (DTS).

**Unit checks.**

| Check | Result |
|---|---|
| The 13858-frame one-shot at pitch 1.0 | ends in buffer 54 of 256 frames (expected 54); position -1 after |
| The 115303-frame loop (sustain 5..115299), 20 s at pitch 1.0 | positions stay in 66..115266, 4 wraps (expected 4); the seam step is 0, and no output step exceeds the sample's own |
| An 8-bit 1000 Hz sine at 22.05 kHz, pitch 0xEB3 | 1000.2 Hz out, peak 25604 (100 << 8 = 25600) |
| Gain 1.0 to 0.5 | ramps across one render: peak 24921 in the first quarter, 15354 in the last, 12797 in the next |
| Stop | the last level 12709 fades 12659, 6305, 0 over the next render; position -1 |

**In the game, Linux, `SSX3_TEST_SURFACE=4`, ride script.**
- At the race start, glide and carve key 4 IOP-CPU voices: the loop on two voices, the one-shot on two.
- The one-shots end by themselves after 42 buffers (0.44 s). That matches 13858 frames at pitch 0x153E.
- The loops take the game's gains: bytes 1..5 while riding, from `GlideProgram` and the carve program.
- In 90 s, 36 key-ons and 16 self-ends.
- The voice keys now carry the IOP addresses (0x081000, 0x09D280). A cross-check against the EE's copy of each start
  (SNDDRV_state +0xEB0) matched on every key-on.

`SSX3_AUDIO_SOLO=iop`:

| Measure | Value |
|---|---|
| Sound | starts with the rider's movement (37 s): the gains are 0 while standing |
| RMS | -43..-57 dBFS |
| Peak | 1019 |
| Spectrum | centroid 1.5 kHz; most energy 0.5-2 kHz; 12-18 kHz at -59.6 dB; above 18 kHz -61.4 dB |
| Clicks | the mean step at buffer joins is 4.7 (4.6 elsewhere); no step above max(4 x p99.9, 2000) |

**The full race mix** (Linux, ride script, 68 s from the Start):
- The RMS is -8..-17 dBFS, dominated by the music (`SSX3_AUDIO_SOLO=ee` alone gives the same levels).
- There are no steps at buffer joins: the mean is 790.7 there and 798.2 elsewhere.
- Full scale is reached about 1000 times per 10 s in the 20 s after the Start. It is the same with `SSX3_AUDIO_SOLO=ee`,
  so it comes from the EE mixer's own output (music plus speech at the race start), not from the voices added here.
- The SPU2 voices alone stay below -17 dBFS RMS (peak 21586). They are mono and centred in this ride.

**The FE** (the P8b script, 75 s) matches P8b: -28 / -16 dBFS, the same spectrum, joins 362.6 against 362.6
elsewhere.

**DTS at boot** (`SSX3_TEST_MODE=3`):
- The init logs "DTS output (spdif mode 2, 4 channels) is not supported: PCM stereo instead" and runs with 2 channels
  and the mode's 24 SPU2 voices.
- The FE plays at P8b's levels. Its L/R correlation is 0.986 against 0.923 in stereo: the game's mode-3 panning,
  mixed to two speakers.
- At run time, `SNDPLATFORM_outputset` refuses any spdif-mode change once the system is installed.
  `cPS2SoundManager::SetMode` refuses a switch between the stereo and DTS groups (its mModeGroup test). So DTS
  arrives only through the init.

**Windows, hidden, `SSX3_AUDIO=wav`, `SSX3_TEST_SURFACE=4`, 75 s.** The same key-ons at the same IOP addresses, the
one-shots ending after 42 buffers, and the mix at Linux's levels (joins 777.1 against 776.3).

## Verification, round P8d (2026-12-03)

Scratch `audio4/`. The patch only adds the full-scale counts to the 30 s log line; the mix is unchanged.

| Run | Result |
|---|---|
| Linux FE (the P8b script, 75 s) | the same as the fork HEAD build: -28 / -16 dBFS, peak 29800, joins 337.7 against 338.1; no full-scale line |
| Linux race (ride2, 75 s) | full scale per 10 s 752 / 1120 / 26 (HEAD: 753 / 1117 / 8); joins 632.5 against 626.1, no jumps |
| Windows, hidden, `SSX3_AUDIO=wav`, race | the same profile (756 / 908 / 594); log: 920 and 1267 PCM samples at full scale per 30 s |
| `trap_check.py` | 0 (Linux and the .exe) |

## Next (after round P8d)

1. **Listen** to a race (a Windows SDL run). Expected:
   - the music, loud at the start, with the announcer and the crowd's cheers;
   - the sound effects on the SPU2;
   - the board's glide and carve, quiet at low speed. On surfaces above 3 they come from the IOP-CPU voices: 8-bit
     samples, so a grainier scrape.
2. **A ride that reaches a surface above 3** (S0c's ride script), to hear the IOP-CPU voices without the test patch.
   The SPU2 board voices' gain 0 is explained (P8d): the rider was off the ground.
6. **The race intro clips** (P8d), as on a PS2: an opt-in headroom before `SFILTER_ft16` if the user wants one.
3. **The IOP effect (RPC 2)** and the IOP-CPU wet send: not modelled. SSX 3 never calls it in the FE or a race.
4. **`SNDPLATFORM_restore`** (the options screen's restart: SSXAUDIO_DeInit / Init) is still untested.
5. **Not modelled in spu2.c:** noise, pitch modulation, the cores' routing into each other, the IRQ address, and the
   driver's exact volume-sweep curve. The decay-step choice (P8b) stands until a hardware capture says otherwise.

## The rejoin's catch-up: the crackle and the music's hold; the menu music after a PC return (round AU, 2026-12-09)

Fork issues #41 and #42. Round RJ (docs/online/SESSION.md section 36) mutes the sound effects while a rejoin or a
late start catches up behind the loading screen: hook `mix_voice_out` (MIX_audioslice) leaves every EE mixer voice but
the music's out, PlatAudioMuteEffects the SPU2 and IOP-CPU voices. The player still heard a crackle, and the music
followed the catch-up's world: variation changes and song skips at 32 times the race's speed.

### The crackle (#41): the mixer's gain ramp

**Measured** (a Linux loopback rejoin, Snow Jam race, the first client gone at race tick 2400, the rejoin 20 s later,
its audio into a WAV; `wavclick.py`: clicks = a second difference of 2000 or more and 6 times the block's RMS):

| Window | Before (HEAD) | After |
|---|---|---|
| The catch-up behind the loading screen (about 1.3 s) | -36 dBFS, 74-90 clicks/s | silent (-180 dBFS), 0 clicks |
| The race after the restore | -14..-20 dBFS, 0-8 clicks/s | the same |
| Hashes | 460 checked, 0 bad | 485 checked, 0 bad |
| The driver's requests | request to receipt mean 0.05 ms, max 4.0 ms | mean 0.05 ms, max 3.7 ms |

Not a starved thread: the driver's ticks were answered on time throughout. Every click sat at a buffer offset of
21-23 or 42-44 frames, 10.67 ms apart: the 32-tap resampler's delay (about 21 output frames) after the start of a 36 kHz
slice. So the leaked sound was the first frames of each slice.

**Cause:** in `MIX_audioslice`, a voice whose gains changed since the last slice (`gainchanged`: the game moves its
volumes and pans every frame for the rider's sounds, the crowd and the wind) first goes through `SNDMIXI_volramp`.
That routine pulls 16 frames and mixes them into the outputs and the effect send itself, ramping from the old gains
to the new ones. Only then does the slice pull the rest and reach the `mix_voice_out` hook. So under RJ's mute every
moving voice still leaked 16 frames per slice: a 94 Hz buzz of fragments. A second, smaller leak: `MIX_stop` adds a
stopping voice's last sample times its gains (`lastmixed`) to the leftovers that `MIXI_interpolateto0` fades out, so a
muted voice that stopped left a step.

**Fix:**
- A new hook, `mix_voice_ramp`, in `SNDMIXI_volramp` (src/ealib/seg_2B4578.c; one host-only line, after the pull):
  `PlatAudioMixRamp` (host/plat/audio.c) applies RJ's rule to those 16 frames. Below full gain, a voice other than the
  music's is ramped at the effects' gain (the same `MIXI_interpolatemix` / `sndmix.mix` calls, gains scaled), or left
  out at 0. Its previous gains are then set to the targets, as the ramp would leave them.
- Both hooks scale `lastmixed` by the effects' gain, so `MIX_stop` fades out only what was heard.

### The music during the catch-up (#41): the prepare phase held

- **The game's own prepare phase:** music state 36. `cSSXAudio::InGameInit` starts a race's song in it before the
  gate (`StartLocationMusic(36, ...)`; the career's transport and loading too, through `PostMusicRequest` kinds 2 and
  3; `OnFinishEvent` between heats). The gate drop (`CountdownGateDrop`) sets state 0.
- **The game's own hold:** `cMusicSys::SetHoldEvents` (used by `PlayCharTune`). `cSongInstance::SendMusicEvent`
  then drops every unforced event, though `cMusicSys::SetMusicState` still records the state in `mMusicState`. A
  parked event (the song's first state, sent when its streams open) is forced, so a song that starts meanwhile still
  gets its prepare phase.
- **What changes** (pc/net/netglue.cpp `PcNetGlueMusicHold`, from RJ's `SfxMute`, each frame of the mute): the hold
  is set on the current song (each frame, so a new song gets it too).
- **The world's triggers:** hook `audio_world_painter` (`cSSXAudio::UpdateAudioWorldPainter`) skips the painter's
  music triggers (`func_0028D988`: variation changes, `SwitchToNextSong`), its mix presets and the mountain's
  ambience. They write only the audio's own state, which is outside the rollback set and the hashes. The call itself
  stays in the sound seam's record.
- **At the restore:** the hold ends and the song gets the race's present state (`mMusicState`, forced; parked in
  `mPendingEvent` if its streams are not open yet). The painter's next tick reads the rider's region afresh.
- **The log:**

  ```
  [music] held for the catch-up ... at race tick -1
  [music] a song starts under the catch-up's hold (song 14, tag -1): its state 36
  [music] the music state 36 -> 0 under the catch-up's hold (held back)
  [music] released at race tick 4240 (held from -1): the song in state 0 (the race's, was the held one's);
          1 state changes and 4661 world painter calls held back, 1 songs started
  ```

- `SSX3_NET_MUSIC_HOLD=0` turns the hold off and logs the changes the music then plays.

### No menu music after an online or Track Packs event (#42)

- **How the music starts:** after a game module, `cRealFE_load` runs `cSSXAudio::FrontEndLoad`, which starts the
  menu song with no music state (front-end music mode 10). Retail's return path then pushes the title, whose screen
  sets mode 0 (`SetFrontEndMusicMode`: state 0, or 9 when a state was already set), and the menus after it set mode 1
  (main menu, online main menu, lodge, rider screens).
- **The cause:** the PC's return hooks (`hub_return`, `track_packs_return`, in `cRealFE::loadStartState`'s title
  case) open the hub or the Track Packs browser in place of the title. So no state came, and the song stayed silent
  until a retail screen set its mode, as the issue says (change rider, leaving the hub).
- **The fix:** both hooks call `PcFeMenuMusic` (pc/hub/hubrace.cpp), which sets mode 1, the main menu's, and logs
  it.
- **A Track Packs race** still returns through the title, as retail's single events do, so it already had its music.

**Checked** (Linux, real time, audio into a WAV; the level over the 20-25 s after the return):

| Path | Before (HEAD) | After |
|---|---|---|
| Hub loopback: a lobby started alone (5 AI), the host's End match 30 s in, back to the lobby | silent (-180 dBFS) | -16 dBFS, as in the lobby before the race |
| Track Packs: Garibaldi's Free Ride, Quit from the pause menu, back to the browser | silent | -16 dBFS |

Both log `menu music: ... front-end music mode 10 -> 1, music state -1 -> 1 (song tag 301)`.

## The online events' music: the opening's song, the rejoin, Big Air's heats (round MU, 2026-12-10)

Fork issues #51, #52 and #53, from the user's 0.5.0 test: one song should play from an event's opening into the
event, through a rejoin's catch-up and, in Big Air, through every heat.

### How a song starts and ends (the game's rules)

- **The event's song:** `cSSXAudio::InGameInit` (from `cGame::gainFocus`) picks a song and starts it in its prepare
  phase, music state 36 (`StartLocationMusic(36)`). The gate drop (`CountdownGateDrop`) sets state 0, the event's.
  In the career the transport's song is still playing at that point, so `InGameInit` starts nothing.
- **A script's song change:** the openings' NIS scripts send music events (`cScriptObjEvent::OnInSeqKeyEvent` ->
  `cSSXAudio::HandleMusicEvent`). Ids 21-25 pick a new song, fade the current one out over 1 s and start the new one
  3 s later (`PostMusicRequest` kind 3, then `StartLocationMusic(36)`). In the career this is how the event's song
  replaces the transport's.
- **A heat's end:** `cSSXAudio::OnFinishEvent` (the focus rider's finish). In Big Air and Super Pipe (game modes 2
  and 3) with another heat to come (`iHeatNum < iNextHeat`), the song goes back to state 36 and `mRaceMusicOn` is
  cleared, so the next gate drop sets state 37 instead of 0. Otherwise it sets state 10: the song plays out its ending
  and no song is current (`cSSXAudio::SetMusicState` clears `mSongPlaying`). The next heat's countdown then picks a
  new song (`CountdownBeep(1)`).

### The trace

Every change of the music is logged as a `[music]` line (pc/net/netglue.cpp `PcNetGlueMusicTrace`, each online game
frame and after each music call through the sound seam): a song's start (its number, name and tag), each change of its
music state, its end, the next song picked, the loading screen's loop. Each line has the race tick and the audio
output's time (a WAV's seconds). `SSX3_MUSIC_TRACE=0` turns it off; 2 logs every state change (else a song's first
24); 3 also logs the music's volume control (`mSoundVolume[1]`, with its duck and mix levels). `SSX3_NET_MUSIC_KEEP=0`
turns off this round's three fixes (the 0.5.0 music, for comparison).

### The opening's song (#51)

**Cause:** the online events have no transport, so `InGameInit` starts song A in state 36. The trick events'
openings (round IS) then send music event 23 at the opening's start, which picks song B and starts it 3 s later. Song B
took the gate (Slopestyle Jam on loopback: `'Night'` started, then `'Silver'` played the event). The race's quick
fly-by sends no music event, so races already kept one song.

**Fix:** hook `music_event` (`HandleMusicEvent`) leaves out a script's song change (21-25) while a playlist song (tag
-1) plays and the event is before its countdown (`PcRaceBeforeCountdown`, pc/net/race.cpp) or under the rejoin's
music hold. It logs `music event 23 ... (before the countdown): a song change, left out: the song carries on`.

**Checked** (Linux loopbacks, a client and the server's bot; the client's `[music]` lines):

| Event | Before (`SSX3_NET_MUSIC_KEEP=0`) | After |
|---|---|---|
| Slopestyle Jam, Snow Jam (location 6) | `'Night'` starts in 36; event 23 picks `'Silver'`, which starts 3 s later and takes the gate (36 -> 0) | event 23 left out; `'Night'` 36 -> 0 at the gate (race tick 179), on to the finish (state 10 at race tick 13192) |
| Race, Snow Jam (the quick fly-by) | one song: `'Knows'` 36 -> 0 at the gate (no music event) | the same |
| Backcountry Race, Happiness (location 14: the helicopter) | - | the transport's song (`'pktrans'`, tag 401, started by the helicopter's arrival) 1 -> 0 at the gate, then the race's variations: one song from the drop to the finish, as the game's countdown keeps a transport song (`CountdownBeep` picks a new one only after a peak or character song). *Round HB: that song is a 1.6 s loop, the bug of fork issue #81: fixed, "The helicopter's song on the backcountry events" below* |

Hashes: 0 bad in every run.

### The rejoin's catch-up (#52)

The user heard: the loading music stop abruptly, a song whose volume cut in and out, then a skip to the next song at
the hand-back. The chosen sequence is the issue's (b): one song in its prepare phase through the catch-up, its state
0 at the hand-back.

**Causes:**
- **The skip:** the same music event as #51. Under round AU's hold the new song's start waited, and it began at the
  hand-back in state 36 mid-event; it then stayed in its prepare phase until the finish.
- **The volume:** the speech's ducking. `DuckVolume` / `UpdateDuck` lower the music's control for each DJ or PA line
  and step it back per frame. The speech itself is muted during the catch-up, but its ducks ran at the catch-up's 32
  times the race's pace: the music's control went from 0.91 to 0.61 (-3.5 dB) and back, twice in 0.8 s.
- **The abrupt stop:** `StopLoadingLoop` fades the loop out over 1 s, but RJ's mute stopped keeping its channel as soon
  as its handle was cleared, so it went silent at once.

**Fixes:**
- Hook `music_event`, as for #51.
- Hook `audio_duck` (`cSSXAudio::DuckVolume`) leaves out a duck (a level below 1) under the hold. An un-duck still
  runs, so a duck from before the hold ends.
- `PcNetGlueMusicChannels` keeps the loading loop's channel for 2 s after its stop, while it fades out.

**Checked** (Linux loopback, Slopestyle Jam on Snow Jam; the first client gone at race tick 2400 and back 10 s
later; the rejoiner's `[music]` lines with `SSX3_MUSIC_TRACE=3`, its audio into a WAV):

| | Before (`SSX3_NET_MUSIC_KEEP=0`) | After |
|---|---|---|
| The opening's music event (run fast behind the loading screen) | `'Silver'` picked; `'Night'` fades | left out |
| The music's control under the hold (`mSoundVolume[1]`) | 0.59 .. 0.91 (21 moves of 0.04 or more in 0.84 s: down, up, down) | 0.91 .. 0.91 (2 ducks left out) |
| At the hand-back | released in state 0, then `'Silver'` starts in state 36 and stays there to the finish | `'Night'` released in state 0 (36 -> 0), plays on |
| The loading loop's stop (a race's rejoin, the WAV's 100 ms levels) | from -22 dBFS to silence within 0.1 s | fades over 1 s (-21 .. -37 dBFS, then silence) |
| Hashes (the rejoiner) | 404 checked, 0 bad | 454 checked, 0 bad |

In these loopbacks the ducks fell in the silent second before the song's stream started (the disc read from the
Windows drive through WSL), so the WAV shows the song's level unchanged. On the test PC the catch-up lasts 7-32 s
(the 0.4.1 logs: 12,190 race ticks in 7.7 s, 58,309 in 32.1 s), so most of the ducks there fell on the playing song.

**The quiet before the song** (about 0.8 s after the loop's fade, 1.7 s before; rejoin WAVs): the song's stream
starts its voice about 1.8 s after `StartSong` (its disc reads run in real time, here from the Windows drive through
WSL). The mute keeps that voice from the next frame after it starts (the `[audio] ... keeps the channels` lines), so
the quiet is the stream's start, not the mute. Outside a catch-up the sound effects play over it.

With the fixes the rejoin's `[music]` lines read:

```
[music] the loading screen's loop stops at race tick -1, 6.51 s (cSSXAudio_StopLoadingLoop)
[music] song 1 'Night' (tag -1) starts in state 36 at race tick -1, 6.51 s (cSSXAudio_InGameInit)
[music] a song starts under the catch-up's hold (song 1, tag -1): its state 36
[music] music event 23 at race tick -1, 6.57 s (before the countdown): a song change, left out: the song carries on
[music] the music state 36 -> 0 under the catch-up's hold (held back)
[music] released at race tick 3601 (held from -1): the song in state 0 (the race's, was the held one's); ...
[music] the music's volume control under the hold: 0.91 .. 0.91; 2 volume ducks left out
[music] song 1 'Night': state 0 -> 10: the song ends (it plays out its ending; no song is current) at race tick 13192
```

A race's rejoin (Snow Jam, no music event) gives the same: `'Knows'` from the rejoin's start to the finish, the
control 0.91 .. 0.91 with 2 ducks left out (before: 0.61 .. 0.91, down and up twice), 438 hashes checked, 0 bad.

### Big Air's heats (#53)

**The career's rule** (`OnFinishEvent`, above): Big Air and Super Pipe keep their song between heats; races and
Slopestyle end it at each heat, and the next heat picks a new one. A restart (`cGame::restart`, `PartialRestart`,
`RestartEvent`) does not touch the song.

**Cause online:** the online events use the quick event's handler, which sets `iHeatNum = iNextHeat = 3` (heat 3 of
3) at every heat's start. So every heat read as the last, and each one ended the song.

**Fix:** hook `music_heats` (pc/net/match.cpp), in `OnFinishEvent`, gives the career's rule the match's heats: heat
`h` of `n` reads as `iHeatNum = h`, `iNextHeat = h + 1` while `h < n`. So Big Air and Super Pipe keep their song as in
the career, and the other events end it per heat, also as in the career. The last heat ends the song. Races and
Slopestyle play as in 0.5.0 (a song per heat), which is already the career's rule for them.

**Checked** (Linux loopback, Big Air Jam on Launch Time (location 9), 3 heats, the total; the client's lines):

```
[music] song 13 'Ride' (tag -1) starts in state 36 at race tick -1 (cSSXAudio_InGameInit)
[music] song 13 'Ride': state 36 -> 0 at race tick 179 (cSSXAudio_CountdownGateDrop)
[music] heat 1 of 3 finished (game mode 2): the song holds its prepare phase until the next heat's gate (...)
[music] song 13 'Ride': state 0 -> 36 at race tick 2524 (cSSXAudio_OnFinishEvent)
[music] song 13 'Ride': state 36 -> 37 at race tick 2739 (cSSXAudio_CountdownGateDrop)
[music] song 13 'Ride': state 37 -> 36 at race tick 5099 (cSSXAudio_OnFinishEvent)
[music] song 13 'Ride': state 36 -> 37 at race tick 5314 (cSSXAudio_CountdownGateDrop)
[music] heat 3 of 3 finished (game mode 2): the match's last heat: the song ends
[music] song 13 'Ride': state 37 -> 10: the song ends (it plays out its ending; no song is current) at race tick 7607
```

One song from the opening to the last heat's finish; 268 hashes checked, 0 bad. Before (`SSX3_NET_MUSIC_KEEP=0`), the
same match played four songs: `'Ride'` from `InGameInit`, `'Care'` from the opening's music event (it took the gate),
then `'Patrol'` and `'Like This'`, each started by its heat's countdown (`CountdownBeep`) after the previous heat's
finish ended its song (state 10).

## Music while spectating and between heats (round HS, 2026-12-12: research and a prototype)

The user's 0.7.0 play-test: after finishing, a player watches the others in silence, and the gap between heats is
silent too. What SSX 3's music does (the decomp: src/sound/ssxAudio.cpp, bankmanager.cpp; round MU's trace above):

- **Songs and states.** A song (cMusicSys, cSongInstance: EA's interactive music on Pathfinder streams) is driven by
  music states sent to it (`cSSXAudio::SetMusicState`): 36 its prepare phase (the opening and the countdown; the
  career's hold between Big Air and Super Pipe heats), 0 the event (the gate drop), 37 the event again after a held
  prepare phase (the gate drop with `mRaceMusicOn` cleared), 10 its ending (played out; no song is current after it),
  18 a song change (`SwitchToNextSong`), 12 the peak theme, 1-3 and 30 the menus' and the transport's. Which song: the
  playlist or radio mode (`PickRandomSong`, `IsMusicRadioMode`), a new one at a countdown when none is current
  (`CountdownBeep`).
- **Intensity.** It follows one rider, the audio's focus rider (`cSSXAudio::GetFocusRider(-1)`: the leading local
  human; in a replay player 0): the world painter's music triggers (`func_0028D988`, the course region the rider is
  in) start and end rider music events (`StartRiderMusicEvent` / `EndRiderMusicEvent`: the song's variations, owned by
  that rider's AI index), and `UpdateAirTimeVolume` ducks the music in its long airs. The DJ and the PA duck it too.
- **A finish** (`OnFinishEvent`, for the focus rider only): Big Air and Super Pipe with another heat to come hold the
  prepare phase (36); everything else ends the song (10). So online, a player who finishes first watches the others
  with no song (Slopestyle, races, every last heat), and Slopestyle's and races' gaps between heats are silent until
  the next countdown picks a new song. Spectating (pc/net/spectate.cpp) moves the camera and the listener to the
  watched rider, never the focus rider: the music stays the local rider's.

**The options for spectating:**

| Option | What it takes | For | Against |
|---|---|---|---|
| A. The player's own state (today) | nothing | the career's rule | the song ends at the player's finish: silence while watching |
| B. Follow the watched rider | a hook in `GetFocusRider` (the watched rider while spectating), the music event's owner released at each switch, `OnFinishEvent` kept to the local rider (else the watched rider's finish plays the finish music and the PA's place line) | the music reacts to what the player watches (its regions, its airs) | the most work (about a round, its own tests); a switch (L1 / R1) jumps the variation; `GetFocusRider` also drives the wind and the finish |
| C. The prepare phase while watching (recommended) | one hook (`music_finish`, below) | the game's own calm state, the one the career holds between Big Air heats; one song carried from heat to heat, with no new rule; cheap | static: it does not follow the watched rider's tricks; a long watch (a Slopestyle run) loops the prepare phase |

**Prototyped (C), on the online heats' path:** hook `music_finish` (cSSXAudio::OnFinishEvent, after the game's
choice; pc/net/match.cpp `PcHook_music_finish`): online, a finish with a human still riding, or with another heat of
the match to come, holds the song in its prepare phase (36, `mRaceMusicOn` cleared, as the game's Big Air branch
does) instead of ending it; the next heat's gate drop takes it on (37), and the race's results end it
(`PcNetMatchMusicFrame`: 10 at the last heat's finish line, its ending played out over the results). The race's
last finish ends the song as before. `SSX3_NET_MUSIC_KEEP=0` turns it off with round MU's fixes.

Measured (a 2-heat Slopestyle Jam at Style Mile, a Windows client against the Linux race server, the client's WAV):
before, the song ended at the local finish and the break fell to -25 .. -29 dBFS (the crowd only) for about 6 s,
until heat 2's countdown started a new song; with the hook the song's prepare phase plays through the break at
-15 / -16 dBFS (the riding level: -12 .. -17) and heat 2's gate drop takes it on (36 -> 37).
(Round MUS, fork issue #99: Race and Slopestyle heats now move to the next song at each heat, as the career; the
hold while watching stays. Section "The song order, and the next song between heats".)

## The Marathon's music: the start and every station (round MA, 2026-12-14; fork issue #56)

The user's 0.7.2 test (online, Peak 1): the song changed only at the transition into Metro-City. The game's rules
for a peak run's music (the decomp; round MU's trace, `SSX3_MUSIC_TRACE=2`, plus a scratch log of the world
painter's music triggers):

- **The start.** A peak run (time or points challenge, modes 5 / 6) has no gate. Its pre-event overlay
  (`cOVState_CHALLENGE_PREEVENT`, game path 0) starts the event's music when the player accepts it (Cross:
  `onWidgetEvent` -> `cSSXAudio::StartEventWithNoStartGate`): the playing song to its event phase (music state 0), or
  a new song in it. Multi Play's overlay (`cOVState_MULTI_PREEVENT`) makes the same call as it closes.
- **Each station** (the transition segments, locations 17-21) has a world painter region with music trigger 11
  (`func_0028D988`). In a peak challenge it moves to the next song (`SwitchToNextSong`: the song's ending, state 18,
  a 2 s fade, the next song of the playlist in state 0) when the last music state it recorded
  (`SetLastMusicState`) was not already 11. The courses' location-part triggers (13, 14-17) record theirs, so each
  station changes the song once.
- **The career's first visit to a peak** (`cGFTrackStartState::preloadInit`, path 0 at 14-16 when the profile has
  never been there: `mFirstTimeOnPeak`, `mInTransport`) plays the helicopter's arrival with the transport song
  (`'pktrans'`, tag 401, state 1). At the arrival's end (music event 19, `EndTransportMusic`) the first visit's music
  follows: on Peak 1 the peak theme (`'Peak1'`, tag 1, state 12) with the music state 11 recorded as done; on Peaks 2
  and 3 a new song and the DJ's welcome. In the career a peak run never comes on a first visit.

**Cause.** A Marathon run is path 0 at 14-16 with the boot's profile (never on the peak), and round IS / MW play its
helicopter as the career's first visit. So:
1. at the arrival's end, Peak 1's first-visit music started the peak theme and recorded state 11;
2. the race layer closes the pre-event overlay at the start without the player's press (pc/net/race.cpp, the
   intro's skip: the overlay manager's "next overlay"), so `StartEventWithNoStartGate` never ran: no event phase;
3. station A's trigger 11 found state 11 already recorded: no song change. The peak theme played on through the
   backcountry, station A and Snow Jam (its states following the painter's variations); Snow Jam's location-part
   triggers (13, 14) recorded theirs, so station B's trigger changed the song: the one change the user heard.

Offline the same: a descriptor run (lockstep or real time) is the online client's code. The career's own peak run
(the decomp; not scripted in this round) comes after the first visit and its overlay is accepted with Cross.

**The helicopter's song is no riding song.** `'pktrans'` is a loop of 1.62 s: a scratch probe of its play position
(`cSongInstance::GetPlayPosition` every half second) read 0 .. 1,624 ms over and over, in state 1 (the helicopter) and
the same after a state 0. The career plays it only for a first visit's arrival, never into an event.

**Fix** (pc/net/netglue.cpp, presentation only; `SSX3_NET_MUSIC_KEEP=0` turns it off with MU's and HS's fixes):
- hook `music_event`, in a Marathon run at the transport's end (19): `mFirstTimeOnPeak` cleared first, so the game's
  19 does what it does on a later visit (nothing in a time or points challenge): no peak theme, no state 11
  recorded, no first-visit DJ lines;
- `PcNetGlueMusicPreEventDone` (from the intro's skip in pc/net/race.cpp), in a Marathon run: the helicopter's loop
  stopped (`cMusicSys::StopSong`, only when the playing song is `kSONGTAG_PkTrans`), then the overlay's own call,
  `StartEventWithNoStartGate`, which with no song playing picks one from the location's playlist and starts it in
  its event phase (state 0) with the DJ's song announcement: a peak run's start in the career. Both in the sound
  seam's presentation scope (never recorded with a frame).

**The state log, Peak 1 Race** (2 humans: slot 0 the autopilot, slot 1 the input bot offline, the server's bot on
the loopback; the client's [music] lines and the painter's triggers; logs in the round's scratch backup):

| Moment (race tick, offline / loopback) | Before (fork ac32bab6) | After |
|---|---|---|
| The helicopter (-1) | `'pktrans'` starts in state 1 | the same |
| Its end, music event 19 (-1) | the first visit's music: the peak theme `'Peak1'` starts in state 12 at 174 | left out: the run is not the career's first visit |
| The start (-1 / 0) | no event phase | the helicopter's loop stopped; a playlist song starts in state 0 (`'Rock Star'`) |
| The backcountry (1,970-10,143 offline) | `'Peak1'` 12 -> 5 -> 6 -> 5 -> 6 -> 9 | the song's 0 -> 5 -> 6 -> 5 -> 6 -> 9 |
| Station A, trigger 11 (11,724 / 14,914) | last state 11 recorded: no change | the song 9 -> 18 (its ending); the next starts in state 0 120 ticks later (`'Clockworks'` / `'Poor Leno'`) |
| Station A's exit, trigger 13 (13,032 / 17,293) | `'Peak1'` 9 -> 13 | the new song 0 -> 13 |
| Snow Jam (20,395-25,783 offline) | `'Peak1'` 13 -> 1 -> 2 -> 9 | the song 13 -> 1 -> 2 -> 9 |
| Station B, trigger 11 (28,423 / 67,523) | `'Peak1'` 9 -> 18; a playlist song starts in state 0 | the song 9 -> 18; the next starts in state 0 (`'Thing'` / `'Screw Up'`) |
| Station B's exit, Metro-City | 0 -> 13 -> 9 | the same |
| The last finish (41,870 / 87,882) | 9 -> 10 (the song ends) | the same |

The simulation is unchanged: offline, the two runs' state hashes are identical to the finish (`compare_runs.py
--realtime`, 43,201 ticks; rand.bx, the presentation stream, ignored); the loopbacks (Linux server and client, lat 40
jitter 10) 2,943 hashes checked, 0 bad, before and after, the same standings. (The loopback's autopilot spends 30,000
ticks in station A, hence its later ticks.) A Snow Jam race and a career event never reach the new code
(`PcNetMarathonOn`); their state logs are unchanged (Linux, fork HEAD against this round, the [music] lines):
- a Snow Jam race (a descriptor, 2 humans, 4 computers): `'Poor Leno'` 36 -> 0 at the gate (race tick 180) -> 1 ->
  2 -> 9, the local finish's hold (9 -> 36 at 10,769): the same 9 lines in both;
- the career's path (World Circuit, the debug front end's Free Ride on Happiness, the profile's first visit):
  `'pktrans'` in state 1, the peak theme `'Peak1'` in state 12, 12 -> 13, then a playlist song in state 36 (the
  first visit's music, as cause 1 above): the same states in both, the random song differing (the real-time front
  end's presentation stream).

**Proof** (the round's scratch backup, final/shots): a video with sound of the start (the helicopter's last
seconds, the drop, `'Rock Star'` from the start with the game's on-screen song announcement) and of station A
(`'Clockworks'` after the old song's ending), from the Windows build at -O2.

## A monster trick's speech (round MT, 2026-12-15; fork issue #86)

**The PS2's sound.** A local human's monster trick (`cRiderMetrix::LandedMonsterCombo`) calls
`cSSXAudio::SpeakArcadeUberMilestone(8)`, which posts speech event 8499 (`SPCH_makeKey(1, 0, 8499)`). The speech
system plays it on stream 0 (`cSpeechSys::PlayEvent` -> `cSpeechInstance::PlayEvent`): `data\speech\char\
Arcade_Uber.dat`, bank 16 at offset 0, every time (one variant), 22,050 Hz stereo on two EE mixer voices, 8.7 s. Heard
alone (the other voices muted in a scratch build): 0 to 0.76 s a sting (steady tones, most energy at 1 to 3 kHz);
at 0.77 s the announcer's voice-over cuts in (80 to 700 Hz up 9 dB in 50 ms, a voice's pitch contours at 150 to
280 Hz, centred) over the sting's tail, to the end. The music is neither ducked (`ApplyRMSData`: the arcade class
gives 1.0) nor stopped. The rising chime after a big trick is the boost bar's fill (absent when the bar is full),
not the monster's.

**The cut** (round MT's first version, superseded by round AU2's own stream below, which keeps it only as the fallback;
pc/monstertricks.cpp, setting `subtle_monster_tricks`, OPTIONS.md "Round MT"). The speech system keeps
running: only the stream's volume changes. `cStreamInstance::Update` applies `mBaseVol * *mVolControl` to its stream
every frame (`cSSXAudio::Update` -> `STREAM_Update`). The hooks:
- `arcade_milestone` (in `SpeakArcadeUberMilestone`, after the post): marks the next event 8499 as a monster's (the
  same event serves the other milestones, which are left alone);
- `speech_play` (in `cSpeechSys::PlayEvent`, once the stream request is made): arms the cut with the instance's
  stream and its request handle;
- `snd_update` (the first statement of `cSSXAudio::Update`): while that request is the stream's current one, from
  650 ms of its play time (`cStreamInstance::GetTime`) points `mVolControl` at a level of ours that falls to 0 over
  40 ms, and restores the pointer once another request plays (or after 30 s). Silent from the first frame past
  690 ms (by 707 ms at 60 fps, 724 ms at 30), before the voice-over at 770 ms.

Stopping the stream instead (`StopEvent`) would end the request early: a line queued behind it would start sooner
than on the PS2, and the speech system's state would differ. A muted stream keeps every queue and timer as before.
Skipping the event at its post would lose the sting as well, which the issue keeps.

**Online.** The simulation's call (`LandedMonsterCombo` -> `SpeakArcadeUberMilestone`) is a sound-seam call
(pc/net/sndseam.cpp): recorded in race frames, played once, never on a re-simulated tick. The hooks run inside the
sound subsystem, so a rollback replays nothing twice: the sync test across two forced monster tricks cut each speech
once, 0 failures.

**Measured** (Linux, lockstep, the EE mixer alone, the same race with monster tricks forced, `SSX3_AUDIO_SOLO=ee`):
two runs with the row off already differ a little before the trick (from 20.7 s; the presentation stream's random
choices) and agree within -90 dB around it. Off against on: the same until 0.666 s into the speech (the fade's
start, logged at 660 ms), the whole speech's level (about -11 dBFS) missing from 0.706 s to its end at 8.7 s, 60 ms
before the voice-over's start; the music and the other sounds as with the row off.

## The monster trick's sting on a stream of its own (round AU2, 2026-12-15; fork issue #86)

**The user's tweaks** to round MT's cut (0.8.1): a faded, slightly longer cut, starting the instant the trick lands, on
its own channel (it waited behind other sounds, such as the boost zones' upgrade lines), about 50 % quieter.

**Why it waited.** `cSSXAudio` has three streams: 0 the speech system's (`cSpeechInstance`, the "CHAR" section: every
DJ, PA, character and arcade line, one at a time), 2 the music's (`cMusicSys_OpenStream`), 1 never created. A line
asked for while stream 0 plays waits behind it (`cSpeechInstance::PlayEvent` queues it with hold -1) or lapses in the
driver's queue. Measured (Linux lockstep, Snow Jam, a monster trick forced by a scratch patch): at race tick 1561
with stream 0 idle, the speech request came a tick later (the driver's next update) and the sting was heard from tick
1566; at tick 443, during the DJ's artist intro (stream 0 busy to tick 853), it was never heard.

**The sting's own stream** (setting on; pc/monstertricks.cpp, hooks `monster_speech`, `snd_update`; the setting off
is round MT's PS2 path, unchanged):
- `monster_speech` (in `SpeakArcadeUberMilestone`, its checks passed: arcade speech on, a rider before its finish, no
  replay; before the speech request): for a monster trick (milestone 8) the speech request is not made. The line is
  queued at once on stream 1 with the game's `cSSXAudio::PlayPositional` as the speech system would queue it: the
  file of speech bank `Arcade_Uber` named as `PlayEvent` names it (`data/` + the bank language's big file + the
  bank's path + `.dat`: `data/audio/speech.big|data\speech\char\Arcade_Uber.dat`, offset 0), non-positional,
  identity 12. Stream 1 is made the first time with the game's `STREAM_Create(1, &level, 0, 0x20000)` (the speech
  stream's buffer); its memory ("StreamBuffer", "Stream") is the sound subsystem's, from the presentation pool when
  rollback is on.
- `snd_update` (each audio update, before `STREAM_Update` applies the volumes): the stream plays at the arcade class's
  level (`UpdateSpeechVolume(0, 10, ..)`, what the speech system gives an arcade line) times 0.5 to 650 ms into the
  line, then a cubic fade (-5 dB at 700 ms, -14 dB at the voice-over's start, 770 ms, -30 dB at 850 ms) to silence at
  940 ms (round MT's cut was silent from 690 ms), when stream 1 is purged. A monster trick while one still plays cuts
  it short and starts again.
- Without stream 1 or the bank (never seen), round MT's way serves: the speech system plays it on stream 0 and its
  volume control follows the same level while it plays.

**Measured** (the same races, the setting on): the line queued in the landing's tick (1561) and heard from tick 1564
(53 ms: the stream's first read and buffer, as for any stream; the speech system's way, 85 ms); at tick 443 during
the DJ's line, heard from tick 447 while the DJ goes on. Its level 0.341 (the arcade class's 0.682 times 0.5); the
fade from the first frame past 650 ms (661 ms), 0 from 938 ms, the stream purged at 959 ms. The state hashes of the
setting off and on agree in every simulation column (rand.bx, the presentation stream, varies between runs anyway).
On Windows (-O2, lockstep, the same forced trick, the two WAVs subtracted): the sting from the landing's frame with the
row on, 340 ms later with it off (the speech system's way there); the difference before the PS2's sting starts is the
half-level sting alone. The music does not duck under it (the speech system's lines duck the music; this stream is not
one of them). The sync test (`SSX3_SYNCTEST=8`, `SSX3_SYNCTEST_WRONG=2`, three forced monster tricks, each re-simulated
9 times): 0 failures over 2,571 rollbacks, the sting once per trick. Online: as round MT's, `LandedMonsterCombo` is a
sound seam call, run once in a first-run frame, never again in a
re-simulation; the hooks act inside it and in the render's `cSSXAudio::Update`.

**A Free Ride reset's next song** (round AU2, fork issue #92): a local human's reset in Free Ride makes a transition
spot's song change (`SetLastMusicState(18)`, `SwitchToNextSong(0)`), one switch at a time; tracks/FREERIDE.md 8.

## The helicopter's song on the backcountry events (round HB, 2026-12-15; fork issue #81)

The user's 0.8.0 test: on Happiness online (the Race and the trick event) the helicopter's song stayed on and the
chosen music never started, so the race had no music. An earlier attempt did not fix it.

**Cause** (the decomp; the round's traces, `SSX3_MUSIC_TRACE=2`, offline descriptor races at 14-16):
- InGameInit (`cGame::gainFocus`, the load) starts the event's song in its prepare phase (music state 36), as at
  every online event. Round IS's opening then plays the helicopter (hook `track_intro`), and at Happiness only (14)
  the track start plays its song: `cGFTrackStartState_preloadUpdate` calls `cSSXAudio::PlayPkTransSong` ('pktrans',
  tag 401, state 1, the 1.6 s loop), which replaces the event's song. Ruthless (15) and The Throne (16) play none:
  their helicopter keeps InGameInit's song (`'Avalanche'` 36 -> 0 at the gate: unchanged, no bug there).
- Nothing on game path 2 ends it. The transport's end (music event 19, `EndTransportMusic`) needs
  `cSSXAudio::mInTransport`, which only the career's first visit sets (`preloadInit` on path 0); the countdown
  (`CountdownBeep`) replaces only a peak theme or a character song; the trick event's pre-event overlay
  (`cOVState_MULTI_PREEVENT::onLoseFocus` -> `StartEventWithNoStartGate`) found a song playing and only set its state
  0. The loop played to the finish (the base trace: `'pktrans'` 1 -> 0 at the gate, race tick 180, then on; the
  Jam: 1 -> 0 at race tick 2).
- **Why the earlier attempts did not cover it:** round MU (its table above) read this very case as a single song from
  the drop to the finish, not knowing the song is a 1.6 s loop; round MA found the loop and fixed it in the
  Marathon only: both its parts are gated on `PcNetMarathonOn()` (the transport end's 19, which path 2 never sends,
  and `PcNetGlueMusicPreEventDone`'s stop).

**Fix** (pc/net/netglue.cpp `PcNetGlueMusicPreEventDone`, from the intro's skip in pc/net/race.cpp, before the
countdown; presentation only, the sound seam's presentation scope; `SSX3_NET_MUSIC_KEEP=0` turns it off with the
rest): in any descriptor race whose playing song is the helicopter's, the loop stops and the event's music starts as
in any other event:
- a Race (game modes with a gate): a song of the player's playlist (`PickRandomSong`) in its prepare phase
  (`StartLocationMusic(36)`, InGameInit's call outside the World Circuit); the gate's drop takes it to state 0 with
  the DJ's intro, as at every other online race;
- a Backcountry Jam / Showoff (mode 6): nothing more here: the overlay's own `StartEventWithNoStartGate`, two ticks
  later, finds no song and starts one of the playlist in state 0 with the DJ's song announcement;
- the Marathon: round MA's start, unchanged (the same calls in the same order).

**The state log** (offline lockstep descriptor races, Linux -O2, race ticks; logs in the round's scratch backup):

| Event | Before | After |
|---|---|---|
| Race, Happiness (2 humans, 4 AI) | `'pktrans'` 1 from the helicopter, 1 -> 0 at the gate (180), the loop to the finish | `'pktrans'` 1; at the helicopter's end it stops and `'Danse'` starts in 36; 36 -> 0 at the gate (180); 0 -> 5 at 2,181 (the painter's variations) |
| Backcountry Jam, Happiness | `'pktrans'` 1 -> 0 at race tick 2 (the overlay's call), the loop to the end | the loop stops at the helicopter's end; `'Avalanche'` starts in 0 at race tick 2 (the overlay's call); 0 -> 5 at 1,970 |
| Race, Ruthless / The Throne; Jam, Ruthless | a playlist song 36 -> 0 at the gate (Jam: race tick 2) | the same lines |
| Peak 1 Race (the Marathon); Snow Jam race | MA's start (`'Rock Star'` in 0); `'Poor Leno'` 36 -> 0 at 180 | the same lines |

The simulation is unchanged: `compare_runs.py --realtime` before / after identical on all five (2,580-3,500 ticks
each, rand.bx ignored). Online: the loopbacks in the round's notes (MODES_ONLINE.md 16.6).

## The PA online: spectating, the backcountry and the Marathon (round ANN, 2026-12-15)

The user's 0.8.2 test, online: (1) after finishing, flipping through spectating targets made the announcer say
"<rider> is in 1st place" with the player's own rider's name, and on Snow Jam, flipping in the last part of the race,
over and over; (2) the announcer must not speak at all on the backcountry or in a Marathon run, the DJ and the music
staying. The user's rule for (1): while spectating, no such line, or only about the watched rider at its own events,
never on a flip.

**The game's voices** (the identity a line's request asks for, `cSpeechSys::AddRequest`): the DJ (10, Radio Big), the
PA (11, the event's announcer: `cSSXAudio::SpeakPAEventStart` .. `SpeakPALine8379`, every one identity 11), the
arcade voice (12: boosts, uber and monster tricks) and the riders (their character). The PA's lines:

| Line | What | Asked for by |
|---|---|---|
| 8379, 8387 | the location's welcome | `StartEvent` on paths 1 and 2; the gate's drop of path 0's last heat |
| 8388 | "<rider> is in <place>" | world audio trigger 77 (`kAUDIO_TRIGGER_PA_Trigger`, the PA's spots on a course: `SpeakPAPlace(0, 1, view)`, the view's focus rider); a non-race event's finish |
| 8389 | "<rider> finishes in <place>" | `OnFinishEvent`, the focus rider's finish in a race (`IsRaceEvent`: a race course, a race or a time challenge) |
| 8384-8386, 8391 | the career's event start and result | the events' scripts |

**The PS2's rules.** Its backcountry events are the rival race and jam (events 4 and 5): `SpeakPAPlace` and
`SpeakPARiderPlace` hand their place line to the rider's own voice (a 1 s monitor, `SpeakPlace`: line 8377); the
welcome is asked for at 14-16 but the speech data has none (nothing plays); and the backcountry's world has no PA
spot (none fired along a whole Happiness race). So the PS2 never plays the PA on the backcountry: the user's rule is
the PS2's own there. A peak run (events 6-11) makes no 8388 (`SpeakPAPlace` returns at once for them), but
`SpeakPARiderPlace` has no such test: the run's finish asks for 8389 and it plays (measured on the Marathon's
descriptor, which runs the career's own peak event): the user's Marathon rule goes one line beyond the PS2.

**Causes** (offline lockstep descriptor races and Linux loopbacks with every speech request and start logged):
1. **Spectating.** Trigger 77 fires where the camera is: `cGame::update` calls `cWorldSound::TriggerWorldAudio` with
   each view camera's position, and spectating (pc/net/spectate.cpp) moves the camera to the watched rider. A switch
   to a rider inside a PA spot, or the watched rider riding into one, makes a new trigger instance, whose first update
   asks for 8388 about the view's focus rider (`GetFocusRider(0)`: the local rider, finished: "1st" from its
   `RaceRanking`). Each switch out of the spot and back makes another instance and another line, as soon as the
   speech stream is free (`SpeakPAPlace`'s `CanTakeSpeech`): the spam. Snow Jam's spot is at about 85 % of the
   course (the local rider passes it near race tick 9,300 of 11,000), where the riders behind the player are when it
   finishes. Not a rollback: the trigger runs inside the seamed `cWorldSound_TriggerWorldAudio`, once per first-run
   frame.
2. **The backcountry's Race** (round EV: the online Race, game mode 0, at 14-16) is a race event: its finish asked
   for 8389, a line no PS2 backcountry event plays.
3. **A Marathon run**: 8389 at the run's finish, as the career's peak run asks for it.

**Fix** (hook `speech_request`, one host-only line at the top of `cSpeechSys::AddRequest`; pc/net/announcer.cpp;
presentation only): in a descriptor race the PA's requests (identity 11) are refused on the backcountry (the race's
location 14-16, any event), in a Marathon run (events 6-11), and once this machine has switched its view to another
rider (`PcNetSpectateStarted`: from the first switch to the race's end, the view back on the local rider included,
so no switch ever speaks). A refused 8388 counts as played for its trigger (`SpeakPAPlace` returns true): the
instance plays nothing more while the camera stays in the spot. The riders' own lines (the backcountry jam's 8377
included), the DJ and the arcade voice are unchanged; offline games keep the PS2's rules. Option (b), the PA speaking
of the watched rider at its own spots, was left: a switch into a spot creates the trigger instance like a ride into it,
so it needs the instance's birth tied to the switch (more state for a line the PS2 never says about another rider).
`SSX3_SPEECH_TRACE=1` logs every speech request (`[speech] request <line> by <voice> ... : refused, <why>`).

**Proof** (Linux -O2 with a scratch diagnosis of every speech post and start, before = fork 2033646a, after = the
fix; `SSX3_SPEECH_TRACE=1`; logs in the round's scratch backup, no recordings kept):

| Run | Before | After |
|---|---|---|
| Offline lockstep, Snow Jam, 2 humans + 4 AI; the local rider (the autopilot) finishes 1st at race tick 11,147, then the spectate test's picks | at the switch to MAC (race tick 11,610, MAC in the PA's spot) 8388 about the local rider, "1st", plays | the switch into the spot at 11,560: 8388 refused (spectating); no PA line after the finish |
| Loopback (2 clients, 40 ms, 4 AI), Snow Jam; client 0 spectating from race tick 10,300 (`SSX3_NET_SPECTATE_FROM`; it finished last on the autopilot), 16 picks every 80 ticks | 8388 about the local rider ("6th") plays at three switches (11,070, 11,291, 11,551); trigger 77 asked every frame while the stream was busy | 8388 refused at four switches; the PA's 8379 (start) and 8388 at 3,409 (the local rider's own ride) as before; the DJ 5 lines, 5 before |
| Loopback (2 clients, 4 AI), the backcountry Race at Happiness with the drop-in (client 0 on the autopilot) | the PA's 8389 plays at client 0's finish (race tick 13,550; 2 starts); the DJ 5 starts | 8379 and 8389 refused (the backcountry): no PA start; the DJ 5 starts; the riders' lines as before |
| Loopback (2 clients), the Marathon's Peak 1 Race (14, Snow Jam, 18, 1); client 0 on the autopilot finishes at race tick 69,861 | (offline lockstep below: 8389 plays at the run's end) | 8389 and 8391 refused (a Marathon run): no PA start; the PA's spots at Snow Jam silent by the PS2's own peak-run test; the DJ 8 starts, the arcade voice 4, the riders' lines; 2,343 hashes, 0 bad on each client |
| Offline lockstep: the online Race at Happiness (drop-in); a Marathon run (Peak 1 Race) | 8389 plays at the finish (PA: 2 starts); Marathon: 8389 at the run's end (2 starts) | refused (the backcountry; a Marathon run): no PA start; the DJ 5 and 8 lines as before |
| Offline lockstep: Backcountry Jam, Free Ride at 14, the Single Event's rival race (path 1) | no PA start (8379 asked, no data); the riders' 8377 | the same lines |

The simulation is unchanged: `compare_runs.py` before / after identical on the offline runs (4,900-65,700 ticks;
the Snow Jam pair with rand.bx ignored, the machine's presentation random, where two runs of one build differ too);
every loopback client's hashes checked with 0 bad (466 to 2,343 each).

**Offline** (the menus' games: no descriptor, unchanged): the Single Event's backcountry rival race and jam play no
PA (the rider's own 8377 at the finish), nor does Free Ride; the career's peak runs end with the PA's 8389 as on the
PS2. No offline mistake to fix.

## The song order, and the next song between heats (round MUS, 2026-12-15; fork issues #95, #99)

The user's 0.8.2 play: a song coming back right after the next one (A, B, then A again), more often than chance would
suggest (#95). And (#99): an online match's heats should move to the next song at each new heat, except in Big Air
and Super Pipe, as the career does.

### The PS2's rule (#95)

- **The pick** (`cSSXAudio::PickRandomSong`, src/sound/bankmanager.cpp): a start index from the random number
  (`(r & 0x7FFF) * mNumFESongs / 0x7FFF`, 35 songs), then 1 to 10 steps (a second number; 11 at its one top value)
  to the next active song of the event's category (`NextActiveSong(1, GetSongCategory())`: data/config/music.inf's
  CATEGORY, 0 race, 1 Slopestyle, 2 Big Air, 3 Super Pipe, 4 backcountry; the peak challenges' events first). If that
  is the song the last start played (`mLastPlaylistSong`, set by `StartLocationMusic`), one more step, then one
  without the category. **Its memory is one song:** no shuffle bag, no rule against the song before it.
- **The random numbers:** `cSoundSys_SndRand` is `BXrand`, the game's presentation generator (particles, cameras,
  crowds draw it too), seeded once at boot from the clock (`systemInit`: `BXsrand`; the host's `sceCdReadClock` is
  the PC's clock, as the PS2's RTC). Online, a descriptor race seeds it again from the race seed at its load and at
  each heat (pc/net/race.cpp `SeedStreams`; the hub's seed is 31 random bits): each race's song is still random, and
  every client of a race picks the same ones. A rollback restores it with the set (round N0A5); a seamed music call
  is never run again in a re-simulation (pc/net/sndseam.cpp), and the render's music triggers keep their own state
  (not rolled back): no pick is replayed.
- **The pools** (the radio, every song on; the default, and online's boot profile): 22 songs in a race's category,
  30 in Slopestyle's, 22 in Big Air's, 9 in Super Pipe's, 7 in the backcountry's. A playlist (EA Trax) narrows them
  to its songs of that category (the whole playlist when it has none).

**What the rule gives** (a scratch simulator: the game's generator and `PickRandomSong` copied from the decomp, 1-2
million picks; the A-B-A rate is how often a song is the one two songs back):

| Songs in the pool | 3 | 4 | 5 | 7 (backcountry) | 9 (Super Pipe) | 22 (race, Big Air) | 30 (Slopestyle) |
|---|---|---|---|---|---|---|---|
| A-B-A, 1 / (pool - 1) | 50 % | 33 % | 25 % | 16.7 % | 12.5 % | 4.8 % | 3.4 % |
| A-B-A, the simulator (the PS2's code) | | | | 16.4 % | 12.4 % | 4.8 % | 3.5 % |
| At least one A-B-A in 10 songs | 99.6 % | 96 % | 90 % | 77 % | 66 % | 32 % | 24 % |

It is any song but the current one, about evenly: each song is the one two back with chance 1 / (pool - 1),
whatever came before, so in a 9-song pool two A-B-As in a row of 10 songs are common. The generator is not at fault:
the simulator gives the same rates with a fresh seed per pick, one stream, and the runs' own gaps between picks.

### The port measured (#95)

Offline descriptor Free Ride (Linux -O2, lockstep, a reset every 300 ticks: round AU2's next song; a scratch log of
every pick with the generator's state before it):

| Run (400,000 race ticks unless said) | Songs heard | Restarts (a song started again) | Picks | A-B-A (the rule) | Music still changing at the end |
|---|---|---|---|---|---|
| Before: Snow Jam (location 0, the race pool, 22) | 85 | 53 | 154 | 4 / 83 = 4.8 % (4.8 %) | no: stopped at tick 47,700 (the monitor full of retries) |
| Before: the backcountry (location 14, 7 songs) | 248 | 148 | 461 | 51 / 246 = 20.7 % (16.4 %) | no: stopped at 140,300 |
| Before: The Junction (location 11, Super Pipe's 9) | 32 | 28 | 68 | 5 / 30 = 16.7 % (12.4 %) | no: stopped at 13,900 |
| After: Snow Jam | 622 | 0 | 622 | 37 / 620 = 6.0 % (4.8 %) | yes (the last song at 399,962) |
| After: the backcountry | 636 | 0 | 636 | 122 / 634 = 19.2 % (16.4 %) | yes (399,823) |
| After, the sync test (`SSX3_SYNCTEST=8`, the backcountry, 12,000 ticks, the final build) | | | | | passed: 0 failures over 11,991 rollbacks |

The A-B-A rates after the fix sit a little above the rule's (+1.4 and +1.9 standard deviations; the before runs +0 to
+1.7). The simulator fed with these runs' own generator gaps between picks gives the rule's rates, and every pick is
the PS2's from its state, so I read it as chance or the test's fixed reset rhythm, not a port deviation.
Online, where each race reseeds the generator from its random seed, the simulator's per-race mode (a random 31-bit
seed per pick through `SeedStreams`' mix, 0 or 200 draws before the pick) gives the same rates too.

- **The port picks as the PS2 does:** every logged pick, recomputed from its logged generator state with the
  simulator's copy of the PS2's code, gives the same song (1,941 picks, 0 differ); every heard song's pick avoided
  the song heard just before it. Re-running the simulator with a run's own gaps between picks (2 to 10,326 draws
  of the generator, from L14) gives the rule's rates. So the A-B-A the user hears is the PS2's own rule, most often
  in the small pools.
- **A port bug found on the way** (round AU2's reset switch, pc/freeridemusic.cpp): its one-switch-at-a-time rule ended
  too soon in two cases. A switch held by an arcade or DJ line (`SwitchToNextSong` arms `RetrySwitchToNextSong`
  every 100 ms; the old song plays on in state 0) looked finished, and the gap after a switch (music state 18 clears
  `mSongPlaying`) was not seen. So later resets made more switches: two or three at once, each picking a song and
  each restarting the last pick 2 s later (46 restarts in 71 songs over 40,000 ticks), and under a line that never
  ended the retries piled up until they filled the monitor's 48 timed callbacks: the music stopped changing for the
  rest of the session (L0 at tick 48,000, L11 at 13,900). Fixed (below). With the mountain radio a reset faded the
  peak ambience out for good: now it changes nothing, as a transition spot (the painter's triggers need
  `IsMusicRadioMode`).

**Fix** (pc/freeridemusic.cpp): a pending `RetrySwitchToNextSong` (a scan of the monitor's callbacks) and the state-18
gap (at most `kGiveUpTicks`) count as a switch under way, our switch waits for the next song even while a retry
holds it, the bookkeeping skips a re-simulated frame's render (its earlier race tick read as a new race), and a reset
with the radio off does nothing. The pick is unchanged.

### An optional rule against near repeats (decided: Shuffle by default, round SHF below)

The PS2's rule repeats often in small pools (above). A PC option could keep the PS2's as the default ("Classic") and
offer "Shuffle": no song again until the pool's others have played (a shuffle bag per category; at a new bag the last
two songs played are left for later), or the simpler rule of never one of the last N (N = half the pool). Either makes A-B-A
impossible for 3 songs or more. Cost: one host-only hook after `PickRandomSong`'s pick (it replaces
`mCurrentSongNum`, drawing the same generator), a settings row, the classic gate; online it stays each client's own
presentation. TODO.md (private notes).

### The next song between heats (#99)

**The career's rule** (`cSSXAudio::OnFinishEvent`, src/sound/ssxAudio.cpp): at a heat's finish, Big Air and Super Pipe
with another heat to come hold the song in its prepare phase (36, `mRaceMusicOn` cleared; the next gate drop sends
37); every other finish ends the song (10: it plays out its ending), and the next heat's countdown picks the next
song (`CountdownBeep(1)`: no song current and `mRaceMusicOn` set: `PickRandomSong`, `StartLocationMusic`, paused until
the gate drop, which sends 0 and queues the DJ's song announcement on heat 2 and the last heat). Round MU's
`music_heats` hook gives online heats the career's heat numbers, so Big Air and Super Pipe already held; round HS's
`music_finish` then held the song through the gap in every mode (one song for the whole match).

**Fix** (pc/net/match.cpp): another heat to come carries the song only in Big Air and Super Pipe. In a Race or
Slopestyle heat the song is still held while the player watches others ride (round HS's reason), then ends at the
heat's end (its finish line, or the next heat's restart if that comes first) with `mRaceMusicOn` set again, and the
next countdown picks the next song: the career's path from there. A heat whose last finish is the player's ends the
song at once, as the career does. Offline multi-heat events run the PS2's code (both hooks act only in an online
match). `SSX3_NET_MUSIC_KEEP=0` turns it off with the rest.

**Tests** (tools/online/heat_start_check.sh: a Linux loopback of the race server and one client, lat 130 jit 30,
forced rollbacks, the server's bot in slot 1; the client's `SSX3_MUSIC_TRACE` lines; "before" is fork main):

| Run | Before (one song for the match) | After (round MUS) |
|---|---|---|
| Race at Snow Jam (location 0), 3 heats, 4 AI | 'Thing' held at each heat's finish (36), taken on at each gate (37), ends at heat 3 | 'Thing', then 'Leave' (heat 2's countdown), then 'Ride' (heat 3's); PASS, 1,516 hashes, 0 bad |
| Slopestyle Jam at location 6, 2 heats | 'Night' through both heats (held at heat 1's finish, 37 at heat 2's gate) | 'Night', then 'Silver' (heat 2's countdown); heat 2: held while the bot rides, ends at the results; PASS, 775 hashes, 0 bad |
| Slopestyle Jam, 3 heats (the hold in a non-last heat) | | heat 1 'Night' ends at its finish; heat 2 'Silver' held while the bot rides (22,369), ends at heat 2's end (22,853: the next heat's countdown picks the next song); heat 3 'Jerk' from its countdown (22,974); PASS, 1,132 hashes, 0 bad |
| Super Pipe Jam at The Junction (location 11), 2 heats (the control) | | 'Who' carries on: 0 -> 36 at heat 1's finish, 36 -> 37 at heat 2's gate, ends at heat 2's finish (as before); PASS, 283 hashes, 0 bad |

Before and after, the Race and the 2-heat Slopestyle start heat 2 on the same race tick (13,149; 11,090) with the same
hash counts, 0 bad (presentation only). Big Air takes Super Pipe's path (`CarriesSong`); not run here.

## The music order: Shuffle or Classic (round SHF, 2026-12-15; fork issue #95)

The user's decision on MUS's proposal (2026-12-15): a **Music order** setting, **Shuffle by default**, **Classic** the
PS2's. Sound Options' row "Music order" (OPTIONS.md "Round SHF"), the key `music_order` (SETTINGS.md; `classic` = 1
gives Classic), pc/musicorder.cpp, hook `music_pick` at `cSSXAudio::PickRandomSong`'s end (src/sound/bankmanager.cpp).

**Shuffle:**
- **A bag per pool.** The pool is what the PS2's pick steps through (`NextActiveSong(1, GetSongCategory())`): the
  active songs (the radio's, or the player's EA Trax playlist) of the event's category, or every active song when
  none of that category is active (the PS2's unfiltered step). Its bag holds the songs not heard this cycle; when it is
  empty it is filled again with the whole pool (a new cycle). Up to 8 pools keep their bags (the least recently used
  slot goes to a new pool), for the session (the process).
- **The next song** comes from the bag, never one of the last two songs heard when the pool has 3 or more: a new cycle
  starts with neither the song that just played nor the one before it, so A-B-A cannot happen, across a refill too.
  Which one: the PS2's own pick when the bag allows it ("kept"), else one drawn uniformly from the allowed songs with
  the file's own generator ("replaced"; xorshift64*, seeded once from `BXrandom`'s state, read and never drawn).
- **Heard** is the song that last started (`mLastPlaylistSong`, set by `StartLocationMusic`), struck from every bag
  that holds it: a song heard in a race is not the next Slopestyle event's first.
- **Kept as the PS2's:** a pool of one song (a request line's, a playlist's only song of the category).

**What it covers:** every pick passes `PickRandomSong`: the race's (the countdown, the gate, each heat's), the career's
transition spots, **Free Ride's reset switch** (pc/freeridemusic.cpp: `SwitchToNextSong` picks, so Shuffle applies to
it), the radio's mode and playlist changes. **The mountain radio** (the peaks' ambience) and the stations' peak themes
pick nothing: unchanged. The front end never picks (its songs are the FE's own).

**Determinism.** The hook runs after the PS2's pick has drawn its two numbers from `BXrand` (`cSoundSys_SndRand`), so
Shuffle and Classic draw the game's generators the same; it writes only `cMusicSys::mCurrentSongNum` (the sound
subsystem, in the presentation pool, outside the rollback set and the state hash). A pick is never run again in a
re-simulation (the sound seam); should one be, it gets the first run's song and the bags are left alone. Online, each
player hears their own setting's songs: presentation, like the volume. The setting is read at each pick.

**Proof** (Linux -O2, lockstep, the round's pick log `[music] pick N (shuffle|classic): song .., kept | replaced
(the PS2's ..)`, each song's start from the music trace; scratch analysis of the songs heard in order):

| Run | Songs heard | A-A | A-B-A | Cycles (full) | A song twice in one cycle |
|---|---|---|---|---|---|
| Free Ride, the backcountry (location 14, 7 songs), a reset every 300 ticks, 200,000 ticks: Shuffle | 310 (184 kept, 127 replaced) | 0 | 0 / 308 | 45 (44) | 0 |
| the same, Classic | 307 | 0 | 55 / 305 = 18.0 % | | |
| Free Ride, Snow Jam (location 0, the race pool, 22): Shuffle | 309 (161 kept, 148 replaced) | 0 | 0 / 307 | 15 (14) | 0 |
| the same, Classic | 306 | 0 | 12 / 304 = 3.9 % | | |
| Races at the backcountry (random seeds, each abandoned at race tick 1,500; one process): Shuffle | 24 | 0 | 0 / 22 | 4 (3) | 0 |
| the same, Classic | 24 | 0 | 2 / 22 = 9.1 % | | |
| Races at Snow Jam (the same, 40 races): Shuffle | 40 (20 kept, 20 replaced) | 0 | 0 / 38 | 2 (1) | 0 |
| the same, Classic | 40 | 0 | 4 / 38 = 10.5 % (a small sample; the rule's 4.8 %) | | |

- **No repeat within a cycle, no A-B-A** with Shuffle, refills included (every new cycle started with neither of the
  last two songs); Classic gives MUS's rates (16.4 % and 4.8 % by the rule).
- **The same random numbers:** the state hashes of the Free Ride runs, Shuffle against Classic, agree in every
  simulation group at all 200,001 ticks at both locations. `rand.bx` (the presentation stream; the session compares
  without it) is identical through the first replaced pick (race tick 4,451; 5,754 at Snow Jam) and differs from
  about 600 ticks later: the other song's switch comes at another tick (the next pick at 5,135 against 5,075), so the
  same two draws fall at another time. Two Classic runs agree in `rand.bx` too (all 200,001 ticks).
- **The sync test** (`SSX3_SYNCTEST=8`, the backcountry's Free Ride, Shuffle, 12,000 ticks): passed, 0 failures over
  11,991 rollbacks, 15 picks, none in a re-simulation.
- **Online** (Linux loopback, plain UDP): tools/online/load_test.sh, Snow Jam with 2 heats, 3 clients on different
  orders (Shuffle at 30 ms; Classic at 100 ms; Shuffle at 100 ms on a slow machine, rollback-heavy): passed, each
  client 1,032 hashes checked, 0 bad, 0 desyncs. (Heat 1's song is the same everywhere, as an empty bag keeps the
  PS2's pick; heat 2's differed already by the PS2's own picks, 'Go', 'Thing' and 'Way': the presentation stream
  differs between clients by the heat's countdown.)
  And an online Free Ride at the backcountry (a server and two clients, each rider resetting every 300 ticks, 480 s):
  Shuffle on one client, Classic on the other: each 919 hashes checked, 0 bad; their songs differed (41 and 40
  heard); the Shuffle client's 41 had no A-B-A and no song twice in a cycle (6 cycles), the Classic one's A-B-A 6 / 38.
  (Once a peak theme, 'Peak1', cut in after a pick on the Shuffle client: the stations' peak themes pick nothing; the
  picked song had not started, so it stayed in the bag.)
- **classic** (`tools/pc/classic_check.sh`, `classic` = 1 gives Classic): identical at -O2 and -O0.
- **The PS2 build** is unchanged: the hooks compile to nothing there (tools/elf_check.sh: byte-identical).
- **A crash found on the way (not this round's):** a list of race descriptors at the backcountry (location 14), each
  abandoned at race tick 1,500, crashes the process in its 25th race's intro (`cSpeechSys_ApplyRequest`, from
  `cSpeechSys_Update`: signal 11 at a bad pointer), with Classic too, and on the fork's main without this round (a
  control build: its 25th race, the same bad address). Snow Jam's list ran its 40 races. A test fault's path
  (`SSX3_RACE_ABORT`), so far seen only there: TODO.md (private notes).

## The watched rider's sounds: spectating and replays (round SS, 2026-12-17; fork issue #105)

The play-test report: when watching another rider of the event (spectating after the finish, or in the replay viewer),
you hear your own rider's sounds (the trick points ticking, boosting, monster tricks, the recover taps, uber
landings) and never the watched rider's. The user's rule: watching someone plays all their sounds as if you were the
one playing; no hack, and say so if the engine has a limit.

**The game's rule.** The simulation calls the sound subsystem for every rider (`cRider::setupBoostWarp`'s turbo calls,
`cWipeoutControl::update`'s recover hits, `cRiderMetrix`'s points, uber and monster events), and the test sits inside
each sound function:

| Family | Functions (src/sound/soundsys.cpp) | The game's test | Played |
|---|---|---|---|
| A. The player's own sounds | TurboOn / Off / Deny, MaxPowerEvent, LoseMaxPowerEvent, UberRailDeny, PlayerResetEvent, Tweak, PointsEvent, BoostBar, Start / EndUberSpin, LandedUberTrick, LandedMonsterCombo, WallCollision, KnockdownSFX, PlayIconSound, HandPlantSound, PlayWipeoutRecoverHit / Full, the bindings | a local human (`mIsHuman && mIsLocal`); per-view state indexed by `mViewIndex` | non-positional |
| A'. The same each frame | UpdateBoostBar (the bar's rising ticks, the uber countdown's beeps), UpdateLandedUber (the super-uber line) | riders 0 / 1 that are local humans (round N11's `boost_bar_rider`); `GetFocusRider(-1)` | non-positional |
| B. The arcade voice | SpeakArcadeBoost, SpeakArcadeResult, SpeakArcadeCheckpoint | `GetFocusRider(-1)`, the leading local human | the speech stream |
| C. The riders' voices | SpeakBigAir .. SpeakOffBalance, PlayGrunt | a local human, else the focus rider | positional |
| D. Board and body loops | BeginChatter, BeginGlide, BeginCarve, Land, the wipeouts | a local human gets the player's programs; others the AI's, near a camera | positional |
| E. Crowd, music, the finish, triggers, the PA | `GetFocusRider(view)` users | the local player | positional / music |

In split screen both humans are local: family A plays for both, its per-view state by their views 0 and 1.
Computers, and the 2003 online guest (another machine's human: `mIsLocal` 0, view -2, as the port sets them), get
none of A. The game's own replay mutes A and B (`cSSXAudio::ReplayMode`); the port's viewer re-simulates a live race,
so it is not that replay. Spectating moves the camera and the listener, so C and D already followed the watched rider
by distance; A and B stayed the local rider's (in the viewer its slot rides on: all of them played).

**The port's rule since round SS** (pc/net/watchsound.cpp; RACE.md 17): while this machine's view is on another
rider W (the spectate choice of the simulated tick; the replay viewer's too), W is the audio's player:
- `snd_player` (after the test in 25 functions of A and A'): nonzero when this machine's answer differs from the
  game's; W plays, the local rider does not;
- `snd_player_view` (BoostBar, UpdateBoostBar, ResetWipeoutRecoverHit, PlayWipeoutRecoverHit / Full): W's per-view
  state is view 0, the local rider's view 1, a view a descriptor race never shows;
- `snd_focus_rider` (after `GetFocusRider(-1)` in B, ChangePosition's 1st place chime, UpdateLandedUber): W;
- `boost_bar_rider` gives view 0 to W when it has the HUD bank (a computer has none: below);
- at each switch (`PcNetWatchSoundTick`, a tick's first run, in the seam's presentation scope): the old player's
  turbo and uber spin loops stop, and the new one's bar, uber timer, uber level and points state are taken up, so the
  switch makes no tick, beep or line; a boost under way starts its loop;
- C, D and E are unchanged (positional at the camera, or the local player's: rounds HS, MUS, ANN), and Free Ride's
  reset song change (round AU2) stays the local rider's. *Since round RM1 (below): the music zones, the mix and
  ambience regions, the music's dip after a crash or reset, its duck in a long air, the crowd's fall cheer and Free
  Ride's finish-zone song change follow W.*

**Determinism.** Every hooked function is void and changes only the sound object (a kept range, outside the rollback
set), monitors and speech requests; speech's random draws are the presentation stream (rand.bx), which the session's
and the viewer's hashes leave out. The answers come from the choice by tick, so a re-simulated call that runs (no
match in the sound seam) answers as its tick's first run did.

**Limitations (the engine's):**
- A computer's `cRiderMetrix` has no HUD effects (`cRiderMetrix::linkToRider` makes them only for a rider with a
  view), and the game ties the points ticks, max power, the uber spin and the bar's ticks to them: a watched computer
  plays its boosts, tweaks, uber landings, recover taps, walls and icons, not those.
- Online, a watched remote human is predicted: a press's sound comes late by the rollback, once; a held input
  predicted past its release can start a sound the corrected ticks do not make (the seam stops it if still playing).
  Option: remote riders' player sounds from confirmed ticks only (TODO.md (private notes)).

**Switches:** `SSX3_NET_WATCH_SOUND=0` keeps the game's rule; `SSX3_SND_PLAYER_TRACE=1` logs each call of A / A' while
watching (the function, the rider, played or silent, re-simulated or not), each switch, and the watched rider's
boost bar.

**Measured** (Linux -O2; a Snow Jam race (location 0), 2 humans and 4 computers; this machine's slot 0 rides a pad
script, the other human is the server's scripted bot; the view on the other human from race tick 2,600, on a
computer from 7,000, back on the human from 9,000, home at the local rider's finish):
- **Before and after, the same replay** (a loopback's log, the viewer at 4x, the view on the other human from race
  tick 1,500, the computer from 7,000, the human again from 9,000, home at the local rider's finish): with
  `SSX3_NET_WATCH_SOUND=0` (the game's rule) the local rider's 840 player-sound calls while watching played
  (`PointsEvent` 718, `TurboDeny` 55, `BoostBar` 32, recover hits 10, ...) and the watched riders' 850 were silent
  (`PointsEvent` 715, `TurboOn` / `TurboOff` 20 / 20, `TurboDeny` 27, recover hits 7, `Tweak` 5, ...). With the hooks
  the same calls, reversed: the watched riders' 850 played, the local rider's 840 silent. Both runs: 648 state and
  648 motion hashes compared, 0 differ (MATCH): the simulation is the same.
- **Online** (Linux loopback, the latency simulated): at 100 ms (84 rollbacks, mean 8.5 ticks) the watched riders'
  843 calls played and the local rider's 996 were silent, 610 hashes checked, 0 bad; at 40 ms with
  `SSX3_SNDSEAM_TEST=5` (every 5th matched call of a re-simulation run again: 2,581) 781 and 837, 616 hashes, 0 bad;
  4 switches each, each handed over. No player-sound call ran in a re-simulation in either run, so the late or
  phantom cases above were not seen. The replay of the 100 ms race's log: 611 hashes, MATCH.
- **The computer** (watched 2,000 ticks): its `TurboOn` / `TurboOff` 10 / 10, `Tweak` 5, `LandedUberTrick` 2 and
  `BoostBar` 6 played; no points (no HUD bank), as expected.
- **The boost bar** (a fourth loopback: the other human never boosts, watched from race tick 1,200): its bar rose
  0 -> 1 -> 2 tenths at race ticks 14,554 and 14,560, the rises `UpdateBoostBar` ticks for (view 0, the watched
  rider). The scripted grabs fill the bar slowly: in the other runs it never reached a tenth while watched (their
  boost presses were mostly denied: `TurboDeny`). Monster tricks and a human's uber landing: the scripts make none.
- The PS2 build is unchanged (tools/elf_check.sh: byte-identical); the determinism audit, trap, ODR, fmt, override
  and pun checks pass at -O0 and -O2; net_selftest passes; the win32, Linux and server builds link.

## The watched rider's music and crowd (round RM1, 2026-12-21)

The play-test report (0.9.9): in a replay, the main player's (the viewer's own slot's) out-of-bounds warp or reset hit
the watched rider's picture, and the user suspected the dynamic music zones did the same. Round SS had left family E (the music, the crowd,
the world triggers) the local player's; what a rider's own riding does to the music now follows W too
(pc/net/watchsound.cpp, src/sound host-only lines; the reset's white fade: REPLAYS.md 16):

| Effect | The game's rule | Since RM1, while the view is on W |
|---|---|---|
| Music zones, mix presets, ambience regions (`cSSXAudio::UpdateAudioWorldPainter`: the music triggers `func_0028D988`, `ReactToWPMixEvent`, `ReactToWPAmbienceEvent`) | queried at the rider of view 0 / 1 (the local rider) | queried at W's place (hook `audio_world_painter`, `PcNetWatchSoundPainter`); the local rider stays the rider passed, so the focus and owner checks and the trigger's memory are the game's. After the local rider's finish the game's own (round HS's finish music). |
| The music's dip after a crash or a reset (`func_0028F108`: the music ramp from silence), the crowd's fall cheer (`cSSXAudio::Wipeout`) | the focus rider's (`GetFocusRider`) | W's: `snd_player`, `snd_player_view` and `snd_focus_rider` in `Wipeout`, `snd_focus_rider` in `PlayerResetEvent` |
| The duck and wind in a long air (`cSSXAudio::UpdateAirTimeVolume`) | the focus rider's air | W's (`snd_focus_rider`) |
| Free Ride's finish-zone song change (FREERIDE.md 8) | (ours) the local rider's | the rider shown's (`PcNetViewRider`) |

Unchanged (the local player's): the finish's music (round HS), the PA (silent while watching), and the length of
the music's ramp back (`UpdateMusicRamp` reads the focus rider's character level).

**Measured** (Linux -O2, the viewer at 4x on one loopback log of Snow Jam's race, 2 humans and 4 computers, to race
tick 12,200; `SSX3_MUSIC_TRACE=2`): the music zones' state changes (0 -> 1 -> 2 -> 9) came at race ticks 4,723,
7,883 and 11,699 as slot 0 (as on the live client) and at 4,148, 6,201 and 9,640 as slot 1. Slot 0 watching slot 1
from race tick 300: fork main 4,723 / 7,883 / 11,699 (the local rider's zones: the report), RM1 4,148 / 6,201 / 9,640
(the watched rider's); its finish's state 36 (slot 1's own finish at 11,011) did not follow, as intended. Every run:
406 state hashes compared, 0 differ.

## Song packs: SSX Tricky's and SSX (2000)'s songs (rounds MI, MO, MI2, 2026-12-18)

Moved to docs/tracks/MUSIC.md: the songs converted with the Track Packs, the 128-song host bank
(include/sound/songmask.h), the custom playlist's pack songs (pc/packmusic.cpp), their preview and their games'
variant rule in place of UpdateMusicRamp's time ramp.
