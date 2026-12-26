#include "common.h"
#include "ealib/shape.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/snd/smath", SNDI_rootof1plusx);
#ifdef SKIP_ASM
/**
 * Returns an 8-term series approximation of sqrt(1 + @p fparg0), good for small arguments.
 *
 * The terms are 1 + x/2 - x^2/8 + x^3/16 - 5x^4/128 ... built by multiplying each by -0.25, -0.5, -0.625, -0.7, -0.75
 * and -0.7857 times x. SFILTER_modifyRESON uses it for sqrt(1 - c^2).
 *
 * @param fparg0  x
 * @return about sqrt(1 + x)
 */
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
/**
 * Returns a delay length in samples that is 16 times a prime: SNDI_findprime(rate, delay / 16) * 16.
 *
 * @param rate  the sample rate
 * @param delayMs  the delay in milliseconds
 * @return the length in samples, a multiple of 16
 */
int SNDI_findmult16(int rate, int delayMs) {
    return SNDI_findprime(rate, delayMs / 16) * 16;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smath", SNDI_cheapsqrt);
#ifdef SKIP_ASM
/**
 * Returns the integer square root of @p n (the largest i with i * i <= n), found by counting up from 0.
 *
 * @param n  a non-negative number
 * @return floor(sqrt(n))
 */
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
/**
 * Returns the smallest prime number of samples at least @p duration ms long at @p rate (at least 3).
 *
 * Converts to samples (duration * rate / 1000) and tests candidates by trial division up to SNDI_cheapsqrt's integer
 * square root + 1, stepping by 1 until one has no divisor.
 *
 * @param rate  the sample rate
 * @param duration  the length in milliseconds
 * @return the prime sample count
 */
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

INCLUDE_ASM("ealib/snd/smath", func_003CFC30);
