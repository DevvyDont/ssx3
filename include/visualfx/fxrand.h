#ifndef VISUALFX_FXRAND_H
#define VISUALFX_FXRAND_H

// The visual effects' own random numbers (On Tour's gFXRandSeed and FXRand), so that what is drawn does not disturb
// the game's. The seed is kept as the bits of a float from 1 to 2.
extern int gFXRandSeed;

// 0 to 1
inline float FXRand()
{
    gFXRandSeed = ((gFXRandSeed * 102349 + 15290492) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&gFXRandSeed - 1.0f;
}

inline float FXRandTo(float max) { return FXRand() * max; }     // (name ours)
inline float FXRand(float min, float max) { return min + (max - min) * FXRand(); }

#endif // VISUALFX_FXRAND_H
