#include "common.h"
#include "ealib/filesys.h"
#include "ealib/ustr.h"

// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_length);
#ifdef SKIP_ASM
// Counts the characters of a zero-terminated 16-bit (wide) string.
int USTR_length(const unsigned short *str) {
    int length = 0;

    while (*str != 0) {
        str++;
        length++;
    }
    return length;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_findchar);
#ifdef SKIP_ASM
// Returns the index of the first wanted character in a UCS-2 string, or 0xFFFF when it is absent.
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
// Returns the index of the first occurrence of target in UCS-2 string src, or 0xFFFF.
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
// Compares two UCS-2 strings: USTR_ncompare with no length limit.
int USTR_compare(const unsigned short *lhs, const unsigned short *rhs) {
    return USTR_ncompare(lhs, rhs, 0x7FFFFFFF);
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_ncompare);
#ifdef SKIP_ASM
// Compares up to n characters of two UCS-2 strings; returns the difference of the first pair that differs, 0 when
// equal (stopping at the end of lhs).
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
// Copies a zero-terminated wide string with no length limit.
void USTR_copy(unsigned short *dst, const unsigned short *src) {
    USTR_ncopy(dst, src, 0x7FFFFFFF);
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_ncopy);
#ifdef SKIP_ASM
// Copies at most n characters of a wide string and always terminates the copy.
void USTR_ncopy(unsigned short *dst, const unsigned short *src, int n) {
    int i;
    for (i = 0; i < n && src[i] != 0; i++) dst[i] = src[i];
    dst[i] = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrcore", USTR_copycstr);
#ifdef SKIP_ASM
// Copies an 8-bit C string into a 16-bit (UCS-2) string.
void USTR_copycstr(short *dst, signed char *csrc) {
    int i = 0;

    while (csrc[i] != 0) {
        dst[i] = (unsigned char)csrc[i];
        i++;
    }
    dst[i] = 0;
}
#endif
