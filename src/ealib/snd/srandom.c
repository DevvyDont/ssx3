#include "common.h"
#include "ealib/snd.h"
#include "ealib/system.h"

#ifdef SKIP_ASM
int SNDVOICEI_get(int soundHandle);
int iSNDdetunetolinear(int x);
void iSNDcalcpitch(int idx);
int iSNDpatchkey(int chanIndex, int *pos);
#endif

//100%
INCLUDE_ASM("ealib/snd/srandom", SNDI_randomseed);
#ifdef SKIP_ASM
/**
 * Seeds the sound system's random generator.
 *
 * Each of the six state words (SNDIrandseed) becomes its constant (SNDIrandseedorig) plus the seed. The init SNDSYSI_init
 * passes the options' seed field.
 *
 * @param seed  the seed
 */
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
extern unsigned int SNDIrandseed_C5C8[6] __asm__("SNDIrandseed");

/**
 * Returns the next number from the sound system's random generator.
 *
 * Adds the six state words (SNDIrandseed) into each other from the last towards the first with carries, then increments
 * the last word, carrying into the others when it wraps. The randrange-style caller at randrange scales its low 15
 * bits into a signed range.
 *
 * @return the new first state word
 */
unsigned int iSNDrandom(void) {
    unsigned int runningSum, carryBit, n;

    runningSum = SNDIrandseed_C5C8[5] + SNDIrandseed_C5C8[4];
    carryBit = 0;
    if (runningSum < SNDIrandseed_C5C8[5] || runningSum < SNDIrandseed_C5C8[4]) {
        carryBit = 1;
    }
    SNDIrandseed_C5C8[4] = runningSum;
    runningSum = runningSum + SNDIrandseed_C5C8[3] + carryBit;
    carryBit = runningSum < SNDIrandseed_C5C8[3];
    SNDIrandseed_C5C8[3] = runningSum;
    runningSum = runningSum + SNDIrandseed_C5C8[2] + carryBit;
    carryBit = runningSum < SNDIrandseed_C5C8[2];
    SNDIrandseed_C5C8[2] = runningSum;
    n = ++SNDIrandseed_C5C8[5];
    runningSum = runningSum + SNDIrandseed_C5C8[1] + carryBit;
    carryBit = runningSum < SNDIrandseed_C5C8[1];
    SNDIrandseed_C5C8[1] = runningSum;
    runningSum = runningSum + SNDIrandseed_C5C8[0] + carryBit;
    SNDIrandseed_C5C8[0] = runningSum;
    if (n == 0) {
        if (++SNDIrandseed_C5C8[4] == 0) {
            if (++SNDIrandseed_C5C8[3] == 0) {
                if (++SNDIrandseed_C5C8[2] == 0) {
                    if (++SNDIrandseed_C5C8[1] == 0) {
                        runningSum = ++SNDIrandseed_C5C8[0];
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
/**
 * Sets a sound's pitch bend and recomputes its pitch.
 *
 * For each grouped channel with a bend range (bendrange): stores the bend (pitchbend), clears the cached pitch
 * (detunepitch) and
 * recomputes it (iSNDcalcpitch, SNDPLATFORM_setpitch). Quirk: a channel already at that bend, or one without a bend range,
 * makes it return 0 at once, skipping the rest of the group.
 *
 * @param soundHandle  the sound handle
 * @param bend  the bend (0x40 = centre)
 * @return the channel index, -8 for a dead handle, or 0
 */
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
/**
 * Returns the sine of an angle in radians from a 13th-order Taylor series.
 *
 * Only angles above 2 pi are wrapped; negative ones go into the series unchanged, and accuracy falls off far from 0.
 * SNDI_equalpower uses it for equal-power gains (angles 0..pi/2).
 *
 * @param x  the angle
 * @return the sine
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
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
    return x - x3 * 0.166666672f + x5 * 0.00833333004f - x7 * 0.000198412701f + x9 * 2.75573188e-06f - x11 * 2.50521079e-08f + x13 * 1.6059e-10f;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/srandom", SNDI_cos);
#ifdef SKIP_ASM
/**
 * Returns the cosine of an angle in radians from a 12th-order Taylor series.
 *
 * Only angles above 2 pi are wrapped; negative ones go into the series unchanged. SNDI_equalpower uses it for equal-power
 * gains.
 *
 * @param x  the angle
 * @return the cosine
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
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
    return 1.0f - x2 * 0.5f + x4 * 0.0416666679f - x6 * 0.00138888892f + x8 * 2.48015876e-05f - x10 * 2.755732e-07f + x12 * 2.08767581e-09f;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/srandom", SNDREAL_exithandler);
#ifdef SKIP_ASM
/**
 * Shuts the sound system down at program exit (calls System_Restore).
 *
 * System_VectorToReal5 registers it with REAL_addexit in the exit-handler table that REAL_restore runs; System_Restore calls
 * the sound shutdown SNDSYS_restore.
 */
void SNDREAL_exithandler(void) {
    System_Restore();
}
#endif
