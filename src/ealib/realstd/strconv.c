#include "common.h"
#include "ealib/filesys.h"
#include "ealib/ustr.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/realstd/strconv", USTR_strcpyA);
#ifdef SKIP_ASM
/**
 * Copies a C string to a UCS-2 string, decoding "\xHHHH" escapes (4 lowercase hex digits) into one character each.
 *
 * @param dst  the UCS-2 output
 * @param src  the C string
 */
void USTR_strcpyA(short *dst, char *src) {
    while (*src != 0) {
        int ok = 0;
        int val = 0;
        int i;
        int digit;
        if (src[0] == '\\' && src[1] == 'x') {
            ok = 1;
            for (i = 0; i < 4 && src[i + 2] != 0; i++) {
                if (src[i + 2] >= '0' && src[i + 2] <= '9') {
                    digit = (unsigned char)src[i + 2] - '0';
                } else if (src[i + 2] >= 'a' && src[i + 2] <= 'f') {
                    digit = (unsigned char)src[i + 2] - 'a' + 10;
                } else {
                    ok = 0;
                    goto out;
                }
                val = (val << 4) + digit;
            }
        }
out:
        if (ok) {
            *dst++ = val;
            src += 6;
        } else {
            *dst++ = (unsigned char)*src;
            src++;
        }
    }
    *dst = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/strconv", USTR_strcpyW);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Copies a wide-character string to a narrow one, writing characters above 0xFF (and a literal "\x") as
 * "\x%04x" escapes.
 *
 * @param dst  the narrow output buffer; up to six bytes per input character
 * @param src  the wide-character string
 */
void USTR_strcpyW(char *dst, unsigned short *src) {
    int wideChar;
    while ((wideChar = *src) != 0) {
        if ((unsigned short)wideChar >= 0x100 || ((unsigned short)wideChar == 92 && src[1] == 0x78)) {
            sprintf(dst, "\\x%04x", *src);
            dst += 6;
        } else {
            *dst++ = *src;
        }
        src++;
    }
    *dst = 0;
}
#endif
