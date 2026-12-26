#include "common.h"
#include "ealib/snd.h"
#include "ealib/system.h"

// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

#ifdef SKIP_ASM
int SNDVOICEI_get(int soundHandle);
int iSNDdetunetolinear(int x);
void iSNDcalcpitch(int idx);
int iSNDpatchkey(int chanIndex, int *pos);
#endif

//100%
INCLUDE_ASM("ealib/snd/srandom", SNDI_randomseed);
#ifdef SKIP_ASM
// Seeds the sound system's random generator.
void SNDI_randomseed(int seed) {
    int i;
    for (i = 0; i < 6; i++) {
        SNDIrandseed[i] = SNDIrandseedorig[i] + seed;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/srandom", iSNDrandom);
#ifdef SKIP_ASM
// Returns the next number from the sound system's random generator.
unsigned int iSNDrandom(void) {
    unsigned int runningSum, carryBit, n;

    runningSum = SNDIrandseed[5] + SNDIrandseed[4];
    carryBit = 0;
    if (runningSum < SNDIrandseed[5] || runningSum < SNDIrandseed[4]) {
        carryBit = 1;
    }
    SNDIrandseed[4] = runningSum;
    runningSum = runningSum + SNDIrandseed[3] + carryBit;
    carryBit = runningSum < SNDIrandseed[3];
    SNDIrandseed[3] = runningSum;
    runningSum = runningSum + SNDIrandseed[2] + carryBit;
    carryBit = runningSum < SNDIrandseed[2];
    SNDIrandseed[2] = runningSum;
    n = ++SNDIrandseed[5];
    runningSum = runningSum + SNDIrandseed[1] + carryBit;
    carryBit = runningSum < SNDIrandseed[1];
    SNDIrandseed[1] = runningSum;
    runningSum = runningSum + SNDIrandseed[0] + carryBit;
    SNDIrandseed[0] = runningSum;
    if (n == 0) {
        if (++SNDIrandseed[4] == 0) {
            if (++SNDIrandseed[3] == 0) {
                if (++SNDIrandseed[2] == 0) {
                    if (++SNDIrandseed[1] == 0) {
                        runningSum = ++SNDIrandseed[0];
                    }
                }
            }
        }
    }
    return runningSum;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/srandom", SNDpitchbend);
#ifdef SKIP_ASM
// Sets a sound's pitch bend and recomputes its pitch.
int SNDpitchbend(int soundHandle, int bend) {
    int setChan;
    int chanIndex = SNDVOICEI_get(soundHandle);
    CHANPUB *channel;
    if (chanIndex >= 0) {
        setChan = -1;
        while (iSNDpatchkey(chanIndex, &setChan) != 0) {
            channel = &sndgs.chan[setChan];
            if (channel->pitchbend == bend)
                return 0;
            if (channel->bendrange != 0) {
                channel->detunepitch = 0;
                channel->pitchbend = bend;
                iSNDcalcpitch(setChan);
                SNDPLATFORM_setpitch(setChan);
            } else
                return 0;
        }
    }
    return chanIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/srandom", SNDI_sin);
#ifdef SKIP_ASM
// Returns the sine of an angle in radians from a 13th-order Taylor series.
float SNDI_sin(float x) {
    float x2, x3, x5, x7, x9, x11, x13;

    while (x > 6.2831855f) {
        x -= 6.2831855f;
    }
    x2 = x * x;
    x3 = x2 * x;
    x5 = x2 * x3;
    x7 = x2 * x5;
    x9 = x2 * x7;
    x11 = x2 * x9;
    x13 = x2 * x11;
    return x - x3 * 0.166666672f + x5 * 0.00833333004f - x7 * 0.000198412701f + x9 * 2.75573188e-06f
           - x11 * 2.50521079e-08f + x13 * 1.6059e-10f;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/srandom", SNDI_cos);
#ifdef SKIP_ASM
// Returns the cosine of an angle in radians from a 12th-order Taylor series.
float SNDI_cos(float x) {
    float x2, x4, x6, x8, x10, x12;

    while (x > 6.2831855f) {
        x -= 6.2831855f;
    }
    x2 = x * x;
    x4 = x2 * x2;
    x6 = x2 * x4;
    x8 = x4 * x4;
    x10 = x2 * x8;
    x12 = x6 * x6;
    return 1.0f - x2 * 0.5f + x4 * 0.0416666679f - x6 * 0.00138888892f + x8 * 2.48015876e-05f - x10 * 2.755732e-07f
            + x12 * 2.08767581e-09f;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/srandom", SNDREAL_exithandler);
#ifdef SKIP_ASM
// Shuts the sound system down at program exit (calls System_Restore).
void SNDREAL_exithandler(void) {
    System_Restore();
}
#endif
