// Host platform layer: plat/audio's software SPU2 (spu2.c): the PS2 sound chip's 48 voices, played from the SPU2 RAM
// image. Never compiled by the PS2 build.
#ifndef HOST_PLAT_SPU2_H
#define HOST_PLAT_SPU2_H
#ifdef __cplusplus
extern "C" {
#endif

#define SPU2_VOICES 48

/** Points the voices at the SPU2 RAM image (@p ramSize bytes) they read their PS-ADPCM samples from. */
void Spu2Init(const unsigned char* ram, unsigned int ramSize);

/** Keys voice @p v on at SPU2 byte address @p addr (a 16-byte block boundary): it plays from there. */
void Spu2KeyOn(int v, unsigned int addr);

/** Keys voice @p v off: a short release, then silence. */
void Spu2KeyOff(int v);

/** Sets voice @p v's pitch: a 4.12 step at 48 kHz (0x1000: the sample's own rate is 48 kHz). */
void Spu2SetPitch(int v, int pitch);

/** Sets voice @p v's gains, -1..1 (negative: phase inverted), reached over the next rendered buffer. */
void Spu2SetVolume(int v, float left, float right);

/** Adds every sounding voice into @p acc (interleaved stereo, @p frames frames) at @p rate Hz. */
void Spu2Render(int* acc, int frames, int rate);

/** Voice @p v's current SPU2 address, or 0 once it has ended (an end flag without a loop, or a finished release). */
unsigned int Spu2Address(int v);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_SPU2_H */
