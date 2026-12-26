#include "common.h"
#include "eeasm.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

#include "ealib/sndftoi.h"

//100%
INCLUDE_ASM("ealib/snd/satospkr", SNDI_equalpower);
#ifdef SKIP_ASM
// Computes an equal-power gain pair for an angle between two speaker angles.
void SNDI_equalpower(float *out, int toAngle, int fromAngle, int angle) {
    float fa = (float)toAngle / 65535.0f * 2.0f * 3.1415927f;
    float fb = (float)fromAngle / 65535.0f * 2.0f * 3.1415927f;
    float fc = (float)angle / 65535.0f * 2.0f * 3.1415927f;
    float blendAngle = (fc - fb) / (fa - fb) * 1.5707964f;
    out[0] = SNDI_sin(blendAngle);
    out[1] = SNDI_cos(blendAngle);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/satospkr", SNDI_precalcaztospkrvol);
#ifdef SKIP_ASM
// The speakers' angles, a row for each number of outputs (65536 to a turn).
struct SPEAKERANGLES { unsigned short angle[6]; };
extern struct SPEAKERANGLES D_0050A954[];       // a row before sndgs.sso.set.virtualspkrcfg3d
#define NUMSPEAKERS sndgs.sso.set.outputchannels

// Builds the azimuth to speaker gain tables (EA's SNDI_precalcaztospkrvol): one 256-byte table per output, indexed by
// the azimuth's high byte.
void SNDI_precalcaztospkrvol(void) {
    float gain[2];
    struct SPEAKERANGLES *spkr;
    int i;
    int k;
    int azimuth;
    int turn = 0xFFFF;

    SNDSYS_entercritical();
    sndaztospkr_buf = SNDMEMI_alloc(NUMSPEAKERS << 8);
    SNDSYS_leavecritical();
    for (k = 0; k < NUMSPEAKERS; k++) {
        sndaztospkr[k] = sndaztospkr_buf + k * 0x100;
    }
    for (i = 0; i < 0x100; i++) {
        azimuth = i << 8;
        if (NUMSPEAKERS == 1) {
            sndaztospkr[0][i] = 0x7F;
            continue;
        }
        for (k = 0; k < NUMSPEAKERS; k++) {
            sndaztospkr[k][i] = 0;
        }
        spkr = &D_0050A954[NUMSPEAKERS];
        if (azimuth <= spkr->angle[0]) {
            if (NUMSPEAKERS >= 5) {
                SNDI_equalpower(gain, spkr->angle[0], spkr->angle[1], azimuth);
                sndaztospkr[0][i] = SNDI_ftoiround(gain[0] * 65535.0f) >> 8;
                sndaztospkr[1][i] = SNDI_ftoiround(gain[1] * 65535.0f) >> 8;
            } else {
                SNDI_equalpower(gain, spkr->angle[0], *(spkr->angle + NUMSPEAKERS - 1) - turn, azimuth);
                sndaztospkr[0][i] = SNDI_ftoiround(gain[0] * 65535.0f) >> 8;
                sndaztospkr[NUMSPEAKERS - 1][i] = SNDI_ftoiround(gain[1] * 65535.0f) >> 8;
            }
        } else if (azimuth >= *(spkr->angle + NUMSPEAKERS - 1)) {
            SNDI_equalpower(gain, spkr->angle[0], *(spkr->angle + NUMSPEAKERS - 1) - turn, azimuth - turn);
            sndaztospkr[0][i] = SNDI_ftoiround(gain[0] * 65535.0f) >> 8;
            sndaztospkr[NUMSPEAKERS - 1][i] = SNDI_ftoiround(gain[1] * 65535.0f) >> 8;
        } else {
            for (k = 0; k < NUMSPEAKERS; k++) {
                unsigned short *pair = (unsigned short *)(k * 2 + (int)spkr);
                if (pair[0] <= azimuth && azimuth <= pair[1]) {
                    SNDI_equalpower(gain, pair[0], pair[1], azimuth);
                    sndaztospkr[k][i] = SNDI_ftoiround(gain[0] * 65535.0f) >> 8;
                    sndaztospkr[k + 1][i] = SNDI_ftoiround(gain[1] * 65535.0f) >> 8;
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/satospkr", SNDI_aztospkrvol);
#ifdef SKIP_ASM
// Looks up the per-speaker gains for an azimuth. out[i] = speaker table i (sndaztospkr) at the azimuth's high byte /
// 255, for each configured speaker (options speaker count).
void SNDI_aztospkrvol(int azimuth, float* out)
{
    int idx = (azimuth & 0xFFFF) >> 8;
    int i;
    for (i = 0; i < sndgs.sso.set.outputchannels; i++) {
        out[i] = (float)sndaztospkr[i][idx] / 255.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/satospkr", SNDI_freespkrtable);
#ifdef SKIP_ASM
// Frees the speaker gain tables (sndaztospkr_buf) inside the critical section. EA's slip: the guard tests the address
// of sndaztospkr instead of its contents, so it is always true and the free (SNDMEMI_free) runs even when no table
// was allocated (the free ignores unknown addresses).
void SNDI_freespkrtable(void) {
    SNDSYS_entercritical();
    if (sndaztospkr != 0) {
        SNDMEMI_free(sndaztospkr_buf);
    }
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/satospkr", SNDI_pantoazimuth);
#ifdef SKIP_ASM
// Converts a MIDI pan (0..127) to an azimuth through the table sndpantoazimuthtab.
int SNDI_pantoazimuth(int pan) {
    return sndpantoazimuthtab[pan];
}
#endif
