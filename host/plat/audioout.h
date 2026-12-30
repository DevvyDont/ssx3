// Host platform layer: plat/audio's output sinks (audioout.c): where the sound driver's mixed PCM goes.
// Never compiled by the PS2 build.
#ifndef HOST_PLAT_AUDIOOUT_H
#define HOST_PLAT_AUDIOOUT_H
#ifdef __cplusplus
extern "C" {
#endif

/**
 * Opens the output for 16-bit interleaved PCM at @p rate Hz, @p channels channels. SSX3_AUDIO picks the device:
 * "null" (discard; the Linux default), "wav" (SSX3_AUDIO_WAV, else ssx3_audio.wav) or "sdl" (SDL3; the Windows
 * default). SSX3_AUDIO_WAV also tees any device into that file. SSX3_AUDIO_VOLUME (0..1) scales the SDL output.
 * A second call is ignored.
 */
void AudioOutOpen(int rate, int channels);

/** Queues @p frames frames of interleaved PCM. Never blocks: a device that is behind or gone drops nothing here. */
void AudioOutWrite(const short* pcm, int frames);

/**
 * The frames the device has queued and not yet played, or -1 when the sink has no device clock (null, wav): the
 * driver tick then paces itself by the host clock alone.
 */
int AudioOutQueued(void);

/**
 * Round MU: the output's position: the frames written so far over the rate, in seconds (a WAV's time; the music
 * trace's lines give it), or -1 before the sink opens.
 */
double AudioOutSeconds(void);

/** Finishes the WAV file (its sizes) and closes the device. Safe to call more than once; also run at exit. */
void AudioOutClose(void);

/**
 * Online rollback (pc/net/rollback.cpp): while held, the driver tick's alarm asks for no buffer, so the game's sound
 * thread (SNDDRV_thread) does not run while the simulation is restored and re-simulated; the sound requests the
 * re-simulation makes are then dropped with the sound state it puts back (docs/online/ROLLBACK.md). A hold is taken
 * only while the thread is idle: no driver tick asked for and not yet sent back (it would run on the restored state).
 * @param hold  1 to hold, 0 to release
 * @return 1 when done; 0 when a hold could not be taken (a driver tick is out: try again at a later frame)
 */
int PlatAudioHold(int hold);
/** The allocator's end of the host's SPU2 RAM in 64-byte units (audio.c; hook spu_reverb_area). */
unsigned int PlatAudioSpuEndUnit(void);
/** Reads @p n bytes at byte @p at of the file at ISO 9660 path @p path ("DATA/X/Y.BIG") of the user's own disc image
 *  (SSX3_ISO): for a sound of the disc's that the game has not loaded (pc/net/promptsound.cpp). @return 1 when read */
int PlatDiscRead(const char* path, unsigned int at, void* buf, unsigned int n);

/** The driver ticks postponed by holds so far (for the log). */
unsigned int PlatAudioHeldTicks(void);

/**
 * Round RJ (fork issue #17; docs/online/SESSION.md section 36): an online client's catch-up runs out of sight (behind
 * the loading screen, or under RECONNECTING...), so its sound effects are not heard: with @p on, the SPU2 and IOP-CPU
 * voices (the board, landings, collisions, the crowd's and the mountain's patches) and every EE mixer voice but the
 * music's (speech, cheers, ambience streams) fade out over 43 ms (a quarter a buffer); 0 fades them in again. The
 * voices themselves run on as always (keys, envelopes, ends, the driver's replies; a stream keeps its place), only
 * their output is left out, so the restore is exact. The game's sound thread is never paused.
 * @param keep  with @p on, the music's 3 channel handles, whose EE mixer voices play on (-1: none): the song's stream,
 *              its overlay stream (pc/net: cMusicSys' song) and the loading screen's loop (cSSXAudio's
 *              mLoadingLoopHandle, fading out as the screen leaves)
 */
void PlatAudioMuteEffects(int on, const int* keep);
/** Round RJ: 1 while PlatAudioMuteEffects has the effects muted. */
int PlatAudioEffectsMuted(void);
/**
 * Round RJ, hook mix_voice_out (MIX_audioslice: EE mixer voice @p voice's @p frames are pulled, before they are added
 * to the outputs at frame @p offset): below full gain, a voice that is not the music's is added at the effects' gain.
 * @return 1 when done here (the slice's own adds skipped), 0 to mix as always
 */
int PlatAudioMixVoice(int voice, int frames, int offset);
struct SNDMIXVOICE;
/**
 * Round AU (fork issue #41), hook mix_voice_ramp (SNDMIXI_volramp: a voice whose gains changed has had its first 16
 * frames pulled, which the ramp adds itself): the same rule as PlatAudioMixVoice for them, the ramp at the effects'
 * gain or left out; the voice's gains reach their targets as the ramp's do, and its last level is scaled alike (the
 * level MIX_stop fades out).
 * @return 1 when done here (the ramp's own adds skipped), 0 to mix as always
 */
int PlatAudioMixRamp(struct SNDMIXVOICE* voice);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_AUDIOOUT_H */
