#include "common.h"
#include "ealib/shape.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/snd/smath", SNDI_rootof1plusx);
#ifdef SKIP_ASM
// Returns an 8-term series approximation of sqrt(1 + fparg0), good for small arguments.
float SNDI_rootof1plusx(float fparg0) {
    float temp_f0;
    float temp_f1;
    float temp_f2;
    float temp_f4;
    float temp_f5;
    float temp_f6;

    temp_f0 = fparg0 * 0.5f;
    temp_f1 = temp_f0 * -0.25f * fparg0;
    temp_f2 = temp_f1 * -0.5f * fparg0;
    temp_f4 = temp_f2 * -0.625f * fparg0;
    temp_f5 = temp_f4 * -0.7f * fparg0;
    temp_f6 = temp_f5 * -0.75f * fparg0;
    return temp_f0 + 1.0f + temp_f1 + temp_f2 + temp_f4 + temp_f5 + temp_f6 + (temp_f6 * -0.7857f * fparg0);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smath", SNDI_findmult16);
#ifdef SKIP_ASM
// Returns a delay length in samples that is 16 times a prime: SNDI_findprime(rate, delay / 16) * 16.
int SNDI_findmult16(int rate, int delayMs) {
    return SNDI_findprime(rate, delayMs / 16) * 16;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smath", SNDI_cheapsqrt);
#ifdef SKIP_ASM
// Returns the integer square root of n (the largest i with i * i <= n), found by counting up from 0.
int SNDI_cheapsqrt(int n) {
    int i = 0, sq;
    for (;;) {
        sq = i * i;
        i++;
        if (sq != n) {
            if (n < sq) return i - 2;
        } else
            return i - 1;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smath", SNDI_findprime);
#ifdef SKIP_ASM
// Returns the smallest prime number of samples at least duration ms long at rate (at least 3).
int SNDI_findprime(int rate, int duration) {
    int lim;
    int length;
    int n;
    int divisor;

    length = (int) (duration * rate) / 1000;
    n = (length <= 2) ? 3 : length;
    for (;;) {
        lim = SNDI_cheapsqrt(n) + 1;
        for (divisor = 2; lim >= divisor; divisor++) {
            if ((n % divisor) == 0) {
                n += 1;
                break;
            }
            if (divisor == lim) {
                return n;
            }
        }
    }
}
#endif
