#include "common.h"
#include "eevarargs.h"
#include "ealib/filesys.h"
#include "ealib/ustr.h"
#include "seg/libgcc.h"
#include "libc.h"

#ifdef SKIP_ASM
int USTR_length(const unsigned short *str);
void USTR_copycstr(short *dst, signed char *csrc);
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrspf", USTR_format1);
#ifdef SKIP_ASM
extern void USTR_format2(int, int, int, int);

/**
 * Formats a UCS-2 string with one insert: USTR_format2 with no second string.
 *
 * @param dst  the output
 * @param fmt  the format, with "%1"
 * @param insert1  the string for "%1"
 */
void USTR_format1(int dst, int fmt, int insert1) {
    USTR_format2(dst, fmt, insert1, 0);
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrspf", USTR_format2);
#ifdef SKIP_ASM
extern void ucopy_BEF0(unsigned short *, const unsigned short *) __asm__("USTR_copy");

void fBEF0_BEF0(unsigned short *d, unsigned short *s, unsigned short *a2, unsigned short *a3) __asm__("USTR_format2");
/**
 * Formats a UCS-2 string: copies @p fmt to @p dst, replacing "%1" with @p insert1 and "%2" with @p insert2.
 *
 * @param dst  the output
 * @param fmt  the format
 * @param insert1  the string for "%1"
 * @param insert2  the string for "%2"
 */
void fBEF0_BEF0(unsigned short *dst, unsigned short *fmt, unsigned short *insert1, unsigned short *insert2) {
    unsigned short cur, next;
    unsigned short *insert;
    cur = *fmt;
    if (cur != 0) {
        do {
            if (cur != 37) {
                *dst++ = *fmt++;
            } else {
                next = fmt[1];
                if (next == 49) {
                    ucopy_BEF0(dst, insert1);
                    fmt += 2;
                    insert = insert1;
                    dst += USTR_length(insert);
                } else if (next == 50) {
                    ucopy_BEF0(dst, insert2);
                    fmt += 2;
                    insert = insert2;
                    dst += USTR_length(insert);
                } else {
                    *dst++ = *fmt++;
                }
            }
            cur = *fmt;
        } while (cur != 0);
    }
    *dst = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrspf", format_uint);
#ifdef SKIP_ASM
/**
 * Writes an unsigned number backwards in a base from a digit table, ending at @p out; returns the first character
 * written.
 *
 * @param out  the end of the output buffer
 * @param n  the value
 * @param base  the base
 * @param digits  the digit characters
 * @return the start of the digits
 */
unsigned short *format_uint(unsigned short *out, unsigned int n, unsigned int base, unsigned short *digits) {
    if (n == 0) {
        *--out = digits[0];
    } else {
        do {
            *--out = digits[n % base];
            n /= base;
        } while (n != 0);
    }
    return out;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realstd/ustrspf", format_int);
#ifdef SKIP_ASM
/**
 * Writes a signed number backwards: its magnitude, through format_uint (output_number writes the sign).
 *
 * @param out  the end of the output buffer
 * @param value  the value
 * @param base  the base
 * @param digits  the digit characters
 * @return the start of the digits
 */
unsigned short *format_int(unsigned short *out, int value, unsigned int base, unsigned short *digits) {
    if (value < 0) {
        value = -value;
    }
    return format_uint(out, value, base, digits);
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrspf", format_double);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Writes a double backwards with @p prec decimals: the digits from fcvt, a '.' before the decimals, zeros where fcvt
 * gave fewer digits; returns the first character written.
 *
 * @param dst  the end of the output buffer
 * @param val  the value
 * @param prec  the number of decimals
 * @return the start of the text
 */
unsigned short *format_double(unsigned short *dst, double val, int prec) {
    int exp, sign;
    int i = 0;
    int k = 0;
    char *digits = fcvt(val, prec, &exp, &sign);
    int len = strlen(digits);
    int total = exp + prec;
    for (; i != total + 1; i++) {
        if (i == prec) {
            *--dst = '.';
        } else {
            int digitPos = total - k;
            if (len < digitPos) {
                *--dst = '0';
            } else {
                *--dst = digits[digitPos - 1];
            }
            k++;
        }
    }
    return dst;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrspf", output_number);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void ucopy_C148(unsigned short *, const unsigned short *) __asm__("USTR_copy");

/* fill char ch in front of the text at p until it is width chars long */
#define PAD_LEFT_C148(p, ch, width) \
    { \
        unsigned short c_ = (ch); \
        int n_ = USTR_length(p); \
        if (n_ < (width)) { \
            n_ = (width) - n_; \
            do { \
                *--(p) = c_; \
            } while (--n_ != 0); \
        } \
    }

/* append char ch at q until the length n reaches width; n becomes width */
#define PAD_RIGHT_C148(q, ch, n, width) \
    { \
        unsigned short c_ = (ch); \
        if ((n) < (width)) { \
            (n) = (width) - (n); \
            do { \
                *(q)++ = c_; \
            } while (--(n) != 0); \
            (n) = (width); \
        } \
    }

/**
 * Formats one number for USTR_vsprintf into a wide-character string and appends it at *pp.
 *
 * Flags: 1 '+', 2 '#', 4 ' ', 8 '0', 0x10 '-', 0x20 unsigned integer, 0x40/0x80/0x100 for f/e/g. Integers
 * arrive
 * converted to double. The e and g forms are formatted exactly like f in this build.
 *
 * @param pp  the output pointer, advanced past the text (On Tour pdst)
 * @param val  the value (On Tour value)
 * @param base  number base: 8, 10 or 16
 * @param flags  format flags (above)
 * @param width  minimum field width
 * @param prec  digits after the decimal point for f, e and g
 * @param digits  the digit characters to use (lower- or upper-case hex)
 * @return number of characters written
 */
int output_number(unsigned short **pp, double val, int base, unsigned int flags, int width, int prec,
                  unsigned short *digits) {
    unsigned short *out = *pp;
    unsigned short buf[128];
    unsigned short *text = &buf[127];
    int len;
    *text = 0;
    if (flags & 0x40) {
        // the 0x80 / 0x100 / default arms are identical in the release build, but the binary keeps the
        // two tests and three separate call copies (the prototype likely differed in a debug-only detail)
        if (flags & 0x80) {
            text = format_double(text, val, prec);
        } else if (flags & 0x100) {
            text = format_double(text, val, prec);
        } else {
            text = format_double(text, val, prec);
        }
    } else if (flags & 0x20) {
        text = format_uint(text, dptoul(val), base, digits);
    } else {
        text = format_int(text, dptoli(val), base, digits);
    }
    if ((flags & 0x18) == 8) {
        PAD_LEFT_C148(text, 0x30, width);
    }
    if (base == 10 && !(flags & 0x20)) {
        if (dpcmp(val, 0.0) < 0) {
            *--text = 45;
        }
        if (dpcmp(val, 0.0) > 0 && (flags & 1)) {
            *--text = 43;
        }
        if (dpcmp(val, 0.0) == 0 && (flags & 1)) {
            *--text = 0x20;
        }
        if (dpcmp(val, 0.0) >= 0 && (flags & 5) == 4) {
            *--text = 0x20;
        }
    }
    if (base == 8 && (flags & 2)) {
        *--text = 0x30;
    }
    if (base == 16 && (flags & 2)) {
        *--text = 0x78;
        *--text = 0x30;
    }
    if (!(flags & 0x10)) {
        PAD_LEFT_C148(text, (flags & 8) ? 0x30 : 0x20, width);
    }
    len = USTR_length(text);
    ucopy_C148(out, text);
    out += len;
    if (flags & 0x10) {
        PAD_RIGHT_C148(out, 0x20, len, width);
    }
    *pp = out;
    return len;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realstd/ustrspf", USTR_vsprintf);
#ifdef SKIP_ASM
/**
 * Formats a wide-character (UTF-16) string printf-style into @p dst, with no length limit.
 *
 * Supports flags - + 0 space #, width and precision (also *), and c C d i o u x X e E f g G n p P s S:
 * lower-case
 * c and s take wide characters, C and S narrow ones; null strings print "(null)". The output is terminated.
 *
 * @param dst  output buffer
 * @param fmt  wide-character format
 * @param ap  the arguments (va_list)
 */
void USTR_vsprintf(unsigned short *dst, unsigned short *fmt, va_list ap) {
    unsigned short lower[24];
    unsigned short upper[24];
    unsigned short fmtChar;
    int count;
    int flags;
    int width;
    int prec;
    int more;

    count = 0;
    USTR_copycstr((short *)lower, "0123456789abcdef");
    USTR_copycstr((short *)upper, "0123456789ABCDEF");
    fmtChar = *fmt++;
    for (;;) {
        while (fmtChar != 0 && fmtChar != '%') {
            count++;
            *dst++ = fmtChar;
            fmtChar = *fmt++;
        }
        if (fmtChar == 0) {
            break;
        }
        more = 1;
        fmtChar = *fmt++;
        flags = 0;
        width = 0;
        prec = 6;
        while (more) {
            switch (fmtChar) {
            case '-':
                flags |= 0x10;
                fmtChar = *fmt++;
                break;
            case '+':
                flags |= 1;
                fmtChar = *fmt++;
                break;
            case '0':
                flags |= 8;
                fmtChar = *fmt++;
                break;
            case ' ':
                flags |= 4;
                fmtChar = *fmt++;
                break;
            case '#':
                flags |= 2;
                fmtChar = *fmt++;
                break;
            default:
                more = 0;
                break;
            }
        }
        switch (fmtChar) {
        case '*':
            width = va_arg(ap, int);
            fmtChar = *fmt++;
            break;
        case '1' ... '9':
            width = 0;
            while ((unsigned int)(fmtChar - '0') < 10) {
                width = width * 10 + (fmtChar - '0');
                fmtChar = *fmt++;
            }
            break;
        }
        if (fmtChar == '.') {
            fmtChar = *fmt++;
            switch (fmtChar) {
            case '*':
                prec = va_arg(ap, int);
                fmtChar = *fmt++;
                break;
            case '1' ... '9':
                prec = 0;
                while ((unsigned int)(fmtChar - '0') < 10) {
                    prec = prec * 10 + (fmtChar - '0');
                    fmtChar = *fmt++;
                }
                break;
            }
        }
        switch (fmtChar) {
        case 'c':
            count++;
            *dst++ = va_arg(ap, int);
            break;
        case 'C':
            count++;
            { char ch = va_arg(ap, int); *dst++ = ch; }
            break;
        case 'd':
        case 'i':
            count += output_number(&dst, litodp(va_arg(ap, int)), 10, flags, width, prec, lower);
            break;
        case 'o':
            flags |= 0x20;
            count += output_number(&dst, litodp(va_arg(ap, int)), 8, flags, width, prec, lower);
            break;
        case 'u':
            flags |= 0x20;
            count += output_number(&dst, litodp(va_arg(ap, int)), 10, flags, width, prec, lower);
            break;
        case 'x':
        case 'X':
            flags |= 0x20;
            count += output_number(&dst, litodp(va_arg(ap, int)), 16, flags, width, prec,
                                        fmtChar == 'x' ? lower : upper);
            break;
        case 'e':
        case 'E':
            count += output_number(&dst, va_arg(ap, double), 10, flags | 0x80, width, prec, lower);
            break;
        case 'g':
        case 'G':
            count += output_number(&dst, va_arg(ap, double), 10, flags | 0x100, width, prec, lower);
            break;
        case 'f':
            count += output_number(&dst, va_arg(ap, double), 10, flags | 0x40, width, prec, lower);
            break;
        case 'n':
            *va_arg(ap, int *) = count;
            break;
        case 'p':
        case 'P':
            flags |= 0x28;
            count += output_number(&dst, litodp(va_arg(ap, int)), 16, flags, 8, prec,
                                        fmtChar == 'p' ? lower : upper);
            break;
        case 's': {
            unsigned short *strArg = va_arg(ap, unsigned short *);
            if (strArg != 0) {
                unsigned short ch;
                while ((ch = *strArg++) != 0) {
                    count++;
                    *dst++ = ch;
                }
            } else {
                *dst++ = '(';
                *dst++ = 'n';
                *dst++ = 'u';
                *dst++ = 'l';
                *dst++ = 'l';
                *dst++ = ')';
                count += 6;
            }
            break;
        }
        case 'S': {
            char *strArg = va_arg(ap, char *);
            if (strArg != 0) {
                char ch;
                while ((ch = *strArg++) != 0) {
                    count++;
                    *dst++ = ch;
                }
            } else {
                *dst++ = '(';
                *dst++ = 'n';
                *dst++ = 'u';
                *dst++ = 'l';
                *dst++ = 'l';
                *dst++ = ')';
                count += 6;
            }
            break;
        }
        default:
            count++;
            *dst++ = fmtChar;
            break;
        }
        fmtChar = *fmt++;
    }
    *dst++ = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realstd/ustrspf", USTR_sprintf);
#ifdef SKIP_ASM
/**
 * Formats a 16-bit string printf-style.
 *
 * Collects the variable arguments and passes them to USTR_vsprintf.
 *
 * @param dst  the 16-bit destination
 * @param fmt  the format string
 */
void USTR_sprintf(unsigned short *dst, const unsigned short *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    USTR_vsprintf(dst, fmt, ap);
    va_end(ap);
}
#endif
