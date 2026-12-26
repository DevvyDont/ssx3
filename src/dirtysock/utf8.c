#include "common.h"
#include "dirtysock/sortlist.h"
#include "ealib/ustr.h"

/* A code point range of an 8-bit translation table (Utf8_toByteString walks a list of them, ended by last == 0). */
typedef struct Utf8RangeT {
    unsigned int first;             /* 0x0 */
    unsigned int last;              /* 0x4 */
    unsigned char *map;             /* 0x8 the 8-bit codes from first on (0xFF: none) */
} Utf8RangeT;

//100%
INCLUDE_ASM("dirtysock/utf8", Utf8_getLeadLength);
#ifdef SKIP_ASM
/**
 * Returns the length a UTF-8 lead byte announces, plus one for multi-byte leads.
 *
 * Counts the leading 1 bits and adds 1 (at most 7): 1 for ASCII, 2 for a continuation byte, 3 for a two-byte lead
 * (110xxxxx), 4 for a three-byte lead.
 *
 * Likely bug: the callers use it as the sequence length, so they skip one byte too many per multi-byte character.
 *
 * @param x  the byte
 * @return the leading-one count + 1
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int Utf8_getLeadLength(unsigned char x) {
    int n;
    for (n = 1; n < 7 && (x & 0x80); n++) {
        x <<= 1;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("dirtysock/utf8", Utf8_decodeChar);
#ifdef SKIP_ASM
/**
 * Decodes one UTF-8 character (up to three bytes) into UCS-2.
 *
 * One-, two- and three-byte sequences are decoded into @p out; for a longer sequence nothing is written and
 * Utf8_getLeadLength's count is returned.
 *
 * @param out  receives the UCS-2 character
 * @param src  the UTF-8 text
 * @return the bytes consumed
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int Utf8_decodeChar(unsigned short* out, char* src) {
    unsigned char* in = (unsigned char*)src;
    int n;
    if (!(in[0] & 0x80)) {
        n = 1;
        *out = in[0];
    } else if ((in[0] & 0xE0) == 0xC0) {
        n = 2;
        *out = ((in[0] & ~0xE0) << 6) | (in[1] & ~0xC0);
    } else if ((in[0] & 0xF0) == 0xE0) {
        n = 3;
        *out = ((in[0] & ~0xF0) << 12) | ((in[1] & ~0xC0) << 6) | (in[2] & ~0xC0);
    } else {
        n = Utf8_getLeadLength(in[0]);
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("dirtysock/utf8", Utf8_encodeChar);
#ifdef SKIP_ASM
/**
 * Encodes a UCS-2 character as one to three UTF-8 bytes.
 *
 * @param dst  the output
 * @param ch  the character (its low 16 bits)
 * @return the number of bytes written
 */
int Utf8_encodeChar(char* dst, int ch) {
    unsigned short codePoint = ch;
    int n;
    if (codePoint < 0x80) {
        dst[0] = codePoint;
        n = 1;
    } else if (codePoint < 0x800) {
        n = 2;
        dst[0] = (codePoint >> 6) | 0xC0;
        dst[1] = (codePoint & 0x3F) | 0x80;
    } else {
        n = 3;
        dst[0] = (codePoint >> 12) | 0xE0;
        dst[1] = ((codePoint >> 6) & 0x3F) | 0x80;
        dst[2] = (codePoint & 0x3F) | 0x80;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("dirtysock/utf8", Utf8_translateChar);
#ifdef SKIP_ASM
/**
 * Translates a UCS-2 character to an 8-bit character through a table of ranges.
 *
 * @p range is a list of 12-byte entries (low, high, byte map) ended by a high of 0. In the first range that holds @p
 * codePoint the byte is map[codePoint - low]; a mapped 0xFF becomes @p ch when that is non-zero. When no range holds
 * it, @p ch is written if non-zero.
 *
 * @param dst  the output
 * @param range  the range table
 * @param codePoint  the character
 * @param ch  the replacement byte, or 0 for none
 * @return the bytes written (0 or 1)
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int Utf8_translateChar(unsigned char* dst, Utf8RangeT* range, unsigned short codePoint, signed char ch) {
    int found = 0;
    unsigned char* dstStart = dst;
    for (; range->last; range++) {
        if (codePoint < range->first) {
            continue;
        }
        if (range->last < codePoint) {
            continue;
        }
        {
            unsigned char mapped;
            codePoint = codePoint - range->first;
            mapped = range->map[codePoint];
            if (mapped != 0xFF) {
                *dst = mapped;
            } else if (ch) {
                *dst = ch;
            } else {
                *dst = mapped;
            }
            dst++;
            found = 1;
            break;
        }
    }
    if (!found && ch) {
        *dst++ = ch;
    }
    return dst - dstStart;
}
#endif

//100%
INCLUDE_ASM("dirtysock/utf8", Utf8_stripNonAscii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Strips the non-ASCII characters from a UTF-8 string (Utf8_replaceNonAscii with no replacement byte).
 *
 * No retail code calls it.
 *
 * @param dst  the output
 * @param maxLen  the output size
 * @param src  the UTF-8 string
 */
void Utf8_stripNonAscii(char* dst, int maxLen, char* src) {
    Utf8_replaceNonAscii(dst, maxLen, src, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/utf8", Utf8_replaceNonAscii);
#ifdef SKIP_ASM
/**
 * Replaces each non-ASCII character of a UTF-8 string with a byte, or drops it.
 *
 * It is written for @p dst == @p src: the leading ASCII run is not copied, and a pure-ASCII string writes nothing and
 * returns 0. From the first multi-byte character on, ASCII bytes are copied and each multi-byte sequence becomes @p ch
 * (or nothing) while fewer than @p max bytes are written; then a terminator follows (possibly at index @p max).
 *
 * Quirk: Utf8_getLeadLength returns one more than the sequence length (3 for a two-byte sequence), so every multi-byte
 * character skips one byte too many, and a multi-byte character at the end skips the terminator.
 *
 * @param dst  the output (normally the input itself)
 * @param max  the output limit
 * @param src  the UTF-8 string
 * @param ch  the replacement byte, or 0 to drop
 * @return the output length including the terminator, or 0 when the string is pure ASCII
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int Utf8_replaceNonAscii(char* dst, int max, char* src, signed char ch) {
    int i = 0;
    int j = 0;
    while (!(src[i] & 0x80) && src[i]) {
        i++;
    }
    if (src[i]) {
        j = i;
        while (src[i] && j < max) {
            if (src[i] & 0x80) {
                i += Utf8_getLeadLength(src[i]);
                if (ch) {
                    dst[j++] = ch;
                }
            } else {
                dst[j++] = src[i++];
            }
        }
        dst[j++] = 0;
    }
    return j;
}
#endif

//100%
INCLUDE_ASM("dirtysock/utf8", Utf8_countChars);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Counts the characters of a UTF-8 string.
 *
 * Quirk: Utf8_getLeadLength returns one more than the sequence length (3 for a two-byte sequence), so every multi-byte
 * character skips one byte too many, and a multi-byte character at the end skips the terminator. No retail code calls
 * it.
 *
 * @param utf8  the UTF-8 string
 * @return the character count
 */
int Utf8_countChars(char* utf8) {
    int i = 0;
    int count = 0;
    if (utf8[0]) {
        do {
            if (utf8[i] & 0x80) {
                i += Utf8_getLeadLength(utf8[i]);
            } else {
                i++;
            }
            count++;
        } while (utf8[i]);
    }
    return count;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/utf8", Utf8_encodeString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Encodes a UCS-2 string as UTF-8.
 *
 * Encodes characters while the output is below @p size - 2 and then terminates it; a three-byte character started at
 * size - 3 puts the terminator at index @p size, one byte past the buffer. No retail code calls it.
 *
 * @param dst  the output
 * @param size  the output size
 * @param src  the UCS-2 string
 * @return the bytes written including the terminator
 */
int Utf8_encodeString(char* dst, int size, unsigned short* src) {
    int i = 0;
    int lim = size - 2;
    if (*src && lim > 0) {
        do {
            i += Utf8_encodeChar(dst + i, *src++);
        } while (*src && i < lim);
    }
    dst[i] = 0;
    return i + 1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/utf8", _Utf8DecodeStringToUCS2);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Decodes a UTF-8 string into UCS-2.
 *
 * Decodes with Utf8_decodeChar while fewer than @p size - 1 characters are written; sequences longer than three bytes are
 * skipped. cFEStateNet::showBuddyPresence and cFEStateNetConfig::loadConfigs call it.
 *
 * @param dst  the UCS-2 output
 * @param size  the output size in characters
 * @param src  the UTF-8 string
 * @return the characters written including the terminator
 */
int _Utf8DecodeStringToUCS2(unsigned short* dst, int size, char* src) {
    int di = 0;
    int si = 0;
    int lim = size - 1;
    if (*src && lim > 0) {
        do {
            int consumed = Utf8_decodeChar(dst + di, src + si);
            si += consumed;
            if (consumed <= 3) {
                di++;
            }
        } while (src[si] && di < lim);
    }
    dst[di] = 0;
    return di + 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/utf8", Utf8_fromByteString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Converts an 8-bit string to UTF-8 through a 256-entry UCS-2 table.
 *
 * Each byte is looked up in @p tbl and encoded with Utf8_encodeChar while the output is below @p size - 2. No retail code
 * calls it.
 *
 * @param dst  the output
 * @param size  the output size
 * @param src  the 8-bit string
 * @param tbl  the byte-to-UCS-2 table
 * @return the bytes written including the terminator
 */
int Utf8_fromByteString(char* dst, int size, char* src, unsigned short* tbl) {
    int i = 0;
    int lim = size - 2;
    if (*src && lim > 0) {
        do {
            unsigned short* tblEntry = &tbl[(unsigned char)*src++];
            i += Utf8_encodeChar(dst + i, *tblEntry);
        } while (*src && i < lim);
    }
    dst[i] = 0;
    return i + 1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/utf8", Utf8_toByteString);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Converts a UTF-8 string to 8-bit characters through range tables.
 *
 * Decodes each character (Utf8_decodeChar) and translates it with Utf8_translateChar while fewer than @p size - 1 bytes are
 * written. No retail code calls it.
 *
 * @param dst  the output
 * @param size  the output size
 * @param src  the UTF-8 string
 * @param ch  the replacement byte for unmapped characters, or 0
 * @param ranges  the range table
 * @return the bytes written including the terminator
 */
int Utf8_toByteString(unsigned char* dst, int size, char* src, signed char ch, Utf8RangeT* ranges) {
    int di = 0;
    int si = 0;
    int lim = size - 1;
    if (*src && lim > 0) {
        unsigned short codePoint;
        do {
            si += Utf8_decodeChar(&codePoint, src + si);
            di += Utf8_translateChar(dst + di, ranges, codePoint, ch);
        } while (src[si] && di < lim);
    }
    dst[di] = 0;
    return di + 1;
}
#endif
