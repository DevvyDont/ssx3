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

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_AUDIOOUT_H */
