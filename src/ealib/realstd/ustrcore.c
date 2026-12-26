#include "common.h"
#include "ealib/filesys.h"
#include "ealib/ustr.h"

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_length);
#ifdef SKIP_ASM
/**
 * Counts the characters of a zero-terminated 16-bit (wide) string.
 *
 * @param str  the wide string
 * @return the number of 16-bit characters before the terminating 0
 */
int USTR_length(const unsigned short *str) {
    int var_3;
    unsigned short *var_4;

    var_4 = str;
    var_3 = 0;
    if (*var_4 != 0) {
        do {
            var_4 += 1;
            var_3 += 1;
        } while (*var_4 != 0);
    }
    return var_3;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_findchar);
#ifdef SKIP_ASM
/**
 * Returns the index of the first @p wanted character in a UCS-2 string, or 0xFFFF when it is absent.
 *
 * @param str  the string
 * @param wanted  the character
 * @return the index, or 0xFFFF
 */
int USTR_findchar(unsigned short *str, int wanted) {
    int i;
    unsigned short key = wanted;

    i = 0;
    if (*str != 0) {
        do {
            if (*str == key) {
                return i;
            }
            str++;
            i++;
        } while (*str != 0);
    }
    return 0xFFFF;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_find);
#ifdef SKIP_ASM
/* Index of sub in s (UCS-2), or 0xFFFF. */
/**
 * Returns the index of the first occurrence of @p target in UCS-2 string @p src, or 0xFFFF.
 *
 * Compares @p target's length (USTR_length) at each position with USTR_ncompare.
 *
 * @param src  the string to search
 * @param target  the string to find
 * @return the index, or 0xFFFF
 */
int USTR_find(const unsigned short *src, const unsigned short *target) {
    int n = USTR_length(target);
    int i;
    for (i = 0; src[i] != 0; i++) {
        if (USTR_ncompare(&src[i], target, n) == 0) {
            return i;
        }
    }
    return 0xFFFF;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_compare);
#ifdef SKIP_ASM
/**
 * Compares two UCS-2 strings: USTR_ncompare with no length limit (0x7FFFFFFF).
 *
 * @param lhs  the first string
 * @param rhs  the second string
 * @return the difference of the first characters that differ, 0 when equal
 */
int USTR_compare(const unsigned short *lhs, const unsigned short *rhs) {
    return USTR_ncompare(lhs, rhs, 0x7FFFFFFF);
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_ncompare);
#ifdef SKIP_ASM
/* UCS-2 strncmp. */
/**
 * Compares up to @p n characters of two UCS-2 strings; returns the difference of the first pair that differs, 0 when
 * equal (stopping at the end of @p lhs).
 *
 * @param lhs  the first string
 * @param rhs  the second string
 * @param n  the maximum number of characters
 * @return the difference, 0 when equal
 */
int USTR_ncompare(const unsigned short *lhs, const unsigned short *rhs, int n) {
    int i;
    int diff = 0;
    for (i = 0; i < n; i++, rhs++, lhs++) {
        if (diff != 0) {
            break;
        }
        diff = *lhs - *rhs;
        if (*lhs == 0) {
            break;
        }
    }
    return diff;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_copy);
#ifdef SKIP_ASM
extern void USTR_ncopy(int, int, int);

/**
 * Copies a zero-terminated wide string with no length limit.
 *
 * Calls USTR_ncopy() with a count of 0x7FFFFFFF, so the copy stops only at the source's terminator.
 *
 * @param dst  destination wide string
 * @param src  source wide string
 */
void USTR_copy(int dst, int src) {
    USTR_ncopy(dst, src, 0x7FFFFFFF);
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_ncopy);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void USTR_ncopy_impl(unsigned short *d, unsigned short *s, int n) __asm__("USTR_ncopy");
/**
 * Copies at most @p n characters of a wide string and always terminates the copy.
 *
 * Stops early at the source's 0, then writes a 0 after the last character copied, so @p dst needs room for
 * n + 1 characters.
 *
 * @param dst  destination wide string
 * @param src  source wide string
 * @param n  maximum number of characters to copy
 */
void USTR_ncopy_impl(unsigned short *dst, unsigned short *src, int n) {
    int i;
    for (i = 0; i < n && src[i] != 0; i++) dst[i] = src[i];
    dst[i] = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_copycstr);
#ifdef SKIP_ASM
/**
 * Copies an 8-bit C string into a 16-bit (UCS-2) string.
 *
 * Each byte is zero-extended into one character of @p dst, and the result is 0-terminated.
 *
 * @param dst  the 16-bit destination
 * @param csrc  the 8-bit source string
 */
void USTR_copycstr(short *dst, signed char *csrc) {
    short *var_3;
    int var_6;
    signed char *var_5;
    unsigned char temp_2;

    var_5 = csrc;
    var_6 = 0;
    if (*var_5 != 0) {
        var_3 = dst;
        do {
            temp_2 = *var_5;
            var_6 += 1;
            var_5 += 1;
            *var_3 = (short) temp_2;
            var_3 += 1;
        } while (*var_5 != 0);
    }
    dst[var_6] = 0;
}
#endif
