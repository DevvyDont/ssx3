#include "common.h"
#include "eeasm.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"

#ifdef SKIP_ASM
#include "ealib/sndftoi.h"
#endif

#ifdef SKIP_ASM
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
#endif

//100%
INCLUDE_ASM("ealib/snd/satospkr", SNDI_equalpower);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Computes an equal-power gain pair for an angle between two speaker angles.
 *
 * Angles are in 1/65535 of a turn. t = (angle - fromAngle) / (toAngle - fromAngle) * pi / 2; out[0] = sine(t)
 * (SNDI_sin), out[1] = cosine(t) (SNDI_cos). Called three times by SNDI_precalcaztospkrvol.
 *
 * @param out  receives the two gains
 * @param toAngle  the second speaker's angle
 * @param fromAngle  the first speaker's angle
 * @param angle  the source angle
 */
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
/* the speaker angles per output count, 6 per row (16 bits a turn); sndgs + 0x6C, addressed as its own symbol */
struct SPKRANGLES_C0B0 { unsigned short angle[6]; };
extern struct SPKRANGLES_C0B0 D_0050A954[];
extern char *sndaztospkr_C0B0[] __asm__("sndaztospkr");
extern unsigned char sndgs_C0B0[] __asm__("sndgs");
#define SPEAKERS_C0B0 sndgs_C0B0[0x47]
extern char *SNDMEMI_alloc_C0B0(int size) __asm__("SNDMEMI_alloc");

/**
 * Builds the azimuth to speaker gain tables (EA's SNDI_precalcaztospkrvol): one 256-byte table per output, indexed by
 * the azimuth's high byte.
 *
 * With one output every gain is 0x7F. Otherwise each azimuth lies between two neighbouring speakers, which share it at
 * equal power (SNDI_equalpower, 0..255); the others get 0. Below the first speaker's angle, five or more outputs pair
 * the first two speakers and fewer pair the first with the last (its angle less a turn); past the last one likewise.
 */
void SNDI_precalcaztospkrvol(void) {
    float gain[2];
    struct SPKRANGLES_C0B0 *spkr;
    int i;
    int k;
    int azimuth;
    int turn = 0xFFFF;

    SNDSYS_entercritical();
    sndaztospkr_buf = SNDMEMI_alloc_C0B0(SPEAKERS_C0B0 << 8);
    SNDSYS_leavecritical();
    for (k = 0; k < SPEAKERS_C0B0; k++) {
        sndaztospkr_C0B0[k] = sndaztospkr_buf + k * 0x100;
    }
    for (i = 0; i < 0x100; i++) {
        azimuth = i << 8;
        if (SPEAKERS_C0B0 == 1) {
            sndaztospkr_C0B0[0][i] = 0x7F;
            continue;
        }
        for (k = 0; k < SPEAKERS_C0B0; k++) {
            sndaztospkr_C0B0[k][i] = 0;
        }
        spkr = &D_0050A954[SPEAKERS_C0B0];
        if (azimuth <= spkr->angle[0]) {
            if (SPEAKERS_C0B0 >= 5) {
                SNDI_equalpower(gain, spkr->angle[0], spkr->angle[1], azimuth);
                sndaztospkr_C0B0[0][i] = SNDI_ftoiround(gain[0] * 65535.0f) >> 8;
                sndaztospkr_C0B0[1][i] = SNDI_ftoiround(gain[1] * 65535.0f) >> 8;
            } else {
                SNDI_equalpower(gain, spkr->angle[0], *(spkr->angle + SPEAKERS_C0B0 - 1) - turn, azimuth);
                sndaztospkr_C0B0[0][i] = SNDI_ftoiround(gain[0] * 65535.0f) >> 8;
                sndaztospkr_C0B0[SPEAKERS_C0B0 - 1][i] = SNDI_ftoiround(gain[1] * 65535.0f) >> 8;
            }
        } else if (azimuth >= *(spkr->angle + SPEAKERS_C0B0 - 1)) {
            SNDI_equalpower(gain, spkr->angle[0], *(spkr->angle + SPEAKERS_C0B0 - 1) - turn, azimuth - turn);
            sndaztospkr_C0B0[0][i] = SNDI_ftoiround(gain[0] * 65535.0f) >> 8;
            sndaztospkr_C0B0[SPEAKERS_C0B0 - 1][i] = SNDI_ftoiround(gain[1] * 65535.0f) >> 8;
        } else {
            for (k = 0; k < SPEAKERS_C0B0; k++) {
                unsigned short *pair = (unsigned short *)(k * 2 + (int)spkr);
                if (pair[0] <= azimuth && azimuth <= pair[1]) {
                    SNDI_equalpower(gain, pair[0], pair[1], azimuth);
                    sndaztospkr_C0B0[k][i] = SNDI_ftoiround(gain[0] * 65535.0f) >> 8;
                    sndaztospkr_C0B0[k + 1][i] = SNDI_ftoiround(gain[1] * 65535.0f) >> 8;
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/satospkr", SNDI_aztospkrvol);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndgs: the sound driver's state block (layout worked out from every use in this unit; field names are
   their offsets). Some fields are also reached through their own splat symbols (declared below), which the
   functions that address them directly must keep using. */
extern unsigned char* sndaztospkr[];
/**
 * Looks up the per-speaker gains for an azimuth.
 *
 * out[i] = speaker table i (sndaztospkr) at the azimuth's high byte / 255, for each configured speaker (options speaker
 * count). Called by SNDPLATFORM_setpan.
 *
 * @param azimuth  the azimuth (16 bits a turn)
 * @param out  receives one gain per speaker
 */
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
void SNDMEMI_free_C530(int) __asm__("SNDMEMI_free");
extern int sndaztospkr_buf_C530[] __asm__("sndaztospkr_buf");
extern char sndaztospkr_C530[] __asm__("sndaztospkr");

/**
 * Frees the speaker gain tables (sndaztospkr_buf) inside the critical section.
 *
 * Likely bug: the guard tests the address of sndaztospkr instead of its contents, so it is always true and the free
 * (SNDMEMI_free) runs even when no table was allocated (the free ignores unknown addresses). Called by the shutdown
 * SNDSYS_restore.
 */
void SNDI_freespkrtable(void) {
    SNDSYS_entercritical();
    if (sndaztospkr_C530 != 0) {
        SNDMEMI_free_C530(sndaztospkr_buf_C530[0]);
    }
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/satospkr", SNDI_pantoazimuth);
#ifdef SKIP_ASM
/**
 * Converts a MIDI pan (0..127) to an azimuth through the table sndpantoazimuthtab.
 *
 * @param pan  the pan
 * @return the azimuth
 */
unsigned short SNDI_pantoazimuth(int pan) {
    return sndpantoazimuthtab[pan];
}
#endif
