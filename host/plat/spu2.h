// Host platform layer: plat/audio's software SPU2 (spu2.c): the PS2 sound chip's 48 voices on its two cores, played
// from the SPU2 RAM image at the chip's own 48 kHz, with each core's reverb. Never compiled by the PS2 build.
#ifndef HOST_PLAT_SPU2_H
#define HOST_PLAT_SPU2_H
#ifdef __cplusplus
extern "C" {
#endif

#define SPU2_RATE 48000         // the chip's sample rate: Spu2Render's frames
#define SPU2_VOICES 48          // 24 per core: voices 0..23 are core 0's, 24..47 core 1's
#define SPU2_REVERB_REGS 32     // the reverb registers, in the order of the psx-spx / libsd presets (spu2.c)

/** Points the voices at the SPU2 RAM image (@p ramSize bytes) they read their PS-ADPCM samples from. */
void Spu2Init(const unsigned char* ram, unsigned int ramSize);

/**
 * Keys voice @p v on: it plays from byte address @p start (SSA) with @p loop as its loop address (LSAX) until a
 * loop-start flag in the sample replaces it; the envelope restarts from 0 in its attack.
 */
void Spu2KeyOn(int v, unsigned int start, unsigned int loop);

/** Keys voice @p v off: its envelope enters the release from its current level. The voice keeps reading blocks. */
void Spu2KeyOff(int v);

/** Sets voice @p v's envelope registers ADSR1 / ADSR2 (the SPU2's bit layout; psx-spx "SPU Volume and ADSR"). */
void Spu2SetAdsr(int v, unsigned short adsr1, unsigned short adsr2);

/** Sets voice @p v's pitch: a 4.12 step at 48 kHz (0x1000: the sample's own rate is 48 kHz), capped at 0x3FFF. */
void Spu2SetPitch(int v, int pitch);

/**
 * Sets voice @p v's left / right volume, -0x8000..0x7FFF (negative: phase inverted): at once (@p ramp 0, a fixed
 * volume written at key-on) or as a linear ramp over the next Spu2Render (the driver's volume sweeps).
 */
void Spu2SetVolume(int v, int left, int right, int ramp);

/** Routes voice @p v: @p dry to the output (VMIXL / VMIXR), @p wet to its core's reverb (VMIXEL / VMIXER). */
void Spu2SetMix(int v, int dry, int wet);

/** Voice @p v's envelope level (ENVX), 0..0x7FFF. */
int Spu2Envelope(int v);

/** The SPU2 address of the block voice @p v is reading (NAX at block granularity); 0 before its first key-on. */
unsigned int Spu2Address(int v);

/**
 * Writes core @p core's reverb registers: @p regs in preset order, only those whose bit is set in @p mask (0: all,
 * as libsd's sceSdSetEffectAttr does). @p size is the work area in samples (16-bit words), the ring the reverb runs
 * in; a new size or @p clear zeroes it. A size of 0 turns the core's reverb off.
 */
void Spu2SetReverb(int core, const short* regs, unsigned int mask, unsigned int size, int clear);

/** Sets the reverb return volume (EVOL) of both cores, -0x8000..0x7FFF. */
void Spu2SetReverbVolume(int left, int right);

/** Adds every sounding voice and both cores' reverb into @p acc (interleaved stereo, @p frames frames at 48 kHz). */
void Spu2Render(int* acc, int frames);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_SPU2_H */
