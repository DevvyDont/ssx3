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

/** Finishes the WAV file (its sizes) and closes the device. Safe to call more than once; also run at exit. */
void AudioOutClose(void);

/**
 * Online rollback (pc/net/rollback.cpp): while held, the driver tick's alarm asks for no buffer, so the game's sound
 * thread (SNDDRV_thread) does not run while the simulation is restored and re-simulated; the sound requests the
 * re-simulation makes are then dropped with the sound state it puts back (notes/online/ROLLBACK.md). A hold is taken
 * only while the thread is idle: no driver tick asked for and not yet sent back (it would run on the restored state).
 * @param hold  1 to hold, 0 to release
 * @return 1 when done; 0 when a hold could not be taken (a driver tick is out: try again at a later frame)
 */
int PlatAudioHold(int hold);
/** The allocator's end of the host's SPU2 RAM in 64-byte units (audio.c; hook spu_reverb_area). */
unsigned int PlatAudioSpuEndUnit(void);

/** The driver ticks postponed by holds so far (for the log). */
unsigned int PlatAudioHeldTicks(void);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_AUDIOOUT_H */
