#include "common.h"
#include "eevarargs.h"
#include "ealib/filesys.h"
#include "ealib/ustr.h"
#include "seg/libgcc.h"
#include "libc.h"

// printf for 16-bit strings. Beyond printf: %C and %S take 8-bit ones.

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/realstd/ustrspf", USTR_format1);
#ifdef SKIP_ASM
// Formats a UCS-2 string with one insert: USTR_format2 with no second string.
void USTR_format1(unsigned short *dst, unsigned short *fmt, unsigned short *insert1) {
    USTR_format2(dst, fmt, insert1, 0);
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/ustrspf", USTR_format2);
#ifdef SKIP_ASM
// Formats a UCS-2 string: copies fmt to dst, replacing "%1" with insert1 and "%2" with insert2.
void USTR_format2(unsigned short *dst, unsigned short *fmt, unsigned short *insert1, unsigned short *insert2) {
    unsigned short cur, next;
    unsigned short *insert;
    cur = *fmt;
    if (cur != 0) {
        do {
            if (cur != '%') {
                *dst++ = *fmt++;
            } else {
                next = fmt[1];
                if (next == '1') {
                    USTR_copy(dst, insert1);
                    fmt += 2;
                    insert = insert1;
                    dst += USTR_length(insert);
                } else if (next == '2') {
                    USTR_copy(dst, insert2);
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
// Writes an unsigned number backwards in a base from a digit table, ending at out; returns the first character
// written.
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
// Writes a signed number backwards: its magnitude, through format_uint (output_number writes the sign).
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
// Writes a double backwards with prec decimals: the digits from fcvt, a '.' before the decimals, zeros where fcvt
// gave fewer digits; returns the first character written.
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
// USTR_vsprintf's flags. (E and G: output_number wants FLOAT with them to print a fraction, and nothing sets it.)
enum {
    kUFMT_PLUS = 0x1,
    kUFMT_PREFIX = 0x2,         // # : 0 or 0x
    kUFMT_SPACE = 0x4,
    kUFMT_ZERO = 0x8,
    kUFMT_LEFT = 0x10,
    kUFMT_UNSIGNED = 0x20,
    kUFMT_FLOAT = 0x40,
    kUFMT_E = 0x80,
    kUFMT_G = 0x100
};

// fill char ch in front of the text at p until it is width chars long
#define PAD_LEFT(p, ch, width) \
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

// append char ch at q until the length n reaches width; n becomes width
#define PAD_RIGHT(q, ch, n, width) \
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

// Formats one number for USTR_vsprintf into a wide-character string and appends it at *pp.
int output_number(unsigned short **pp, double val, int base, unsigned int flags, int width, int prec,
                  unsigned short *digits) {
    unsigned short *out = *pp;
    unsigned short buf[128];
    unsigned short *text = &buf[127];
    int len;
    *text = 0;
    if (flags & kUFMT_FLOAT) {
        // the three are one, but retail has the tests
        if (flags & kUFMT_E) {
            text = format_double(text, val, prec);
        } else if (flags & kUFMT_G) {
            text = format_double(text, val, prec);
        } else {
            text = format_double(text, val, prec);
        }
    } else if (flags & kUFMT_UNSIGNED) {
        text = format_uint(text, dptoul(val), base, digits);
    } else {
        text = format_int(text, dptoli(val), base, digits);
    }
    if ((flags & (kUFMT_LEFT | kUFMT_ZERO)) == kUFMT_ZERO) {
        PAD_LEFT(text, '0', width);
    }
    if (base == 10 && !(flags & kUFMT_UNSIGNED)) {
        if (dpcmp(val, 0.0) < 0) {
            *--text = '-';
        }
        if (dpcmp(val, 0.0) > 0 && (flags & kUFMT_PLUS)) {
            *--text = '+';
        }
        if (dpcmp(val, 0.0) == 0 && (flags & kUFMT_PLUS)) {
            *--text = ' ';
        }
        if (dpcmp(val, 0.0) >= 0 && (flags & (kUFMT_PLUS | kUFMT_SPACE)) == kUFMT_SPACE) {
            *--text = ' ';
        }
    }
    if (base == 8 && (flags & kUFMT_PREFIX)) {
        *--text = '0';
    }
    if (base == 16 && (flags & kUFMT_PREFIX)) {
        *--text = 'x';
        *--text = '0';
    }
    if (!(flags & kUFMT_LEFT)) {
        PAD_LEFT(text, (flags & kUFMT_ZERO) ? '0' : ' ', width);
    }
    len = USTR_length(text);
    USTR_copy(out, text);
    out += len;
    if (flags & kUFMT_LEFT) {
        PAD_RIGHT(out, ' ', len, width);
    }
    *pp = out;
    return len;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realstd/ustrspf", USTR_vsprintf);
#ifdef SKIP_ASM
// Formats a wide-character (UTF-16) string printf-style into dst, with no length limit.
void USTR_vsprintf(unsigned short *dst, const unsigned short *fmt, va_list ap) {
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
                flags |= kUFMT_LEFT;
                fmtChar = *fmt++;
                break;
            case '+':
                flags |= kUFMT_PLUS;
                fmtChar = *fmt++;
                break;
            case '0':
                flags |= kUFMT_ZERO;
                fmtChar = *fmt++;
                break;
            case ' ':
                flags |= kUFMT_SPACE;
                fmtChar = *fmt++;
                break;
            case '#':
                flags |= kUFMT_PREFIX;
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
            flags |= kUFMT_UNSIGNED;
            count += output_number(&dst, litodp(va_arg(ap, int)), 8, flags, width, prec, lower);
            break;
        case 'u':
            flags |= kUFMT_UNSIGNED;
            count += output_number(&dst, litodp(va_arg(ap, int)), 10, flags, width, prec, lower);
            break;
        case 'x':
        case 'X':
            flags |= kUFMT_UNSIGNED;
            count += output_number(&dst, litodp(va_arg(ap, int)), 16, flags, width, prec,
                                        fmtChar == 'x' ? lower : upper);
            break;
        case 'e':
        case 'E':
            count += output_number(&dst, va_arg(ap, double), 10, flags | kUFMT_E, width, prec, lower);
            break;
        case 'g':
        case 'G':
            count += output_number(&dst, va_arg(ap, double), 10, flags | kUFMT_G, width, prec, lower);
            break;
        case 'f':
            count += output_number(&dst, va_arg(ap, double), 10, flags | kUFMT_FLOAT, width, prec, lower);
            break;
        case 'n':
            *va_arg(ap, int *) = count;
            break;
        case 'p':
        case 'P':
            flags |= kUFMT_UNSIGNED | kUFMT_ZERO;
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
// Formats a 16-bit string printf-style.
void USTR_sprintf(unsigned short *dst, const unsigned short *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    USTR_vsprintf(dst, fmt, ap);
    va_end(ap);
}
#endif
