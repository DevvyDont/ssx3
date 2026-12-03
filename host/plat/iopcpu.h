// Host platform layer: plat/audio's IOP-CPU voices (iopcpu.c): render kind 0x100, the sounds SNDDRV.IRX mixes in
// software on the IOP (EA's MIX_ library built for the IOP) at 24 kHz, from samples in IOP memory. Never compiled by
// the PS2 build.
#ifndef HOST_PLAT_IOPCPU_H
#define HOST_PLAT_IOPCPU_H
#ifdef __cplusplus
extern "C" {
#endif

#define IOPCPU_RATE 24000       // the IOP mixer's rate (sndgs outputrateiopcpu): IopCpuRender's frames
#define IOPCPU_VOICES 16        // the voice block's IOP-CPU entries (SSX 3 sets 8 of them up)
#define IOPCPU_CHANNELS 6       // gains per voice: one per output channel (speaker), as the voice block carries them

/**
 * Sets the resampler: SNDDRV.IRX's MIX_setpitch takes the nearest sample when the IOP-CPU resample quality (the voice
 * block's +0x13) is below 25, else interpolates linearly (SFILTERI_rs16nearest / SFILTERI_rs16linear).
 */
void IopCpuSetQuality(int quality);

/**
 * Starts voice @p v on the IOP sample at @p sample: a 16-byte header (byte 0 the codec version, byte 1 the format:
 * 8 16-bit PCM, 9 8-bit PCM, 10 EA-XA; then the sustain start, sustain end and frame count as 32-bit words), then
 * the data. A sustain end of 1 or more loops sustain start..end for ever. The gains already set take effect at once.
 * @return 0 when the format has no decoder here (the voice is not started)
 */
int IopCpuKeyOn(int v, const unsigned char* sample);

/** Stops voice @p v at once (MIX_stop); its last output level fades to 0 over the next render, as the mixer's does. */
void IopCpuStop(int v);

/** Sets voice @p v's pitch: a 4.12 step at 24 kHz (0x1000: the sample plays at 24 kHz), capped at 4.0. */
void IopCpuSetPitch(int v, int pitch);

/**
 * Sets voice @p v's gain on output channel @p ch, Q15 (0x8000 = 1.0, negative: phase inverted). A sounding voice
 * ramps to it over the next render; a voice not started yet takes it at its key-on.
 */
void IopCpuSetGain(int v, int ch, int gain);

/** Voice @p v's position in sample frames (MIX_getframe), or -1 once it has ended or been stopped. */
int IopCpuPosition(int v);

/**
 * Adds every sounding voice into @p acc: @p frames frames at 24 kHz, interleaved stereo in the host's order. The
 * output channels are speakers: channel 1 goes left and channel 0 right (AUDIO.md, "Channel order").
 */
void IopCpuRender(int* acc, int frames);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_IOPCPU_H */
