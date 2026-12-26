#include "common.h"
#include "ealib/refpack.h"

//100%
INCLUDE_ASM("ealib/realcodec/refdecode", REF_decode);
#ifdef SKIP_ASM
/**
 * Decodes RefPack-compressed data (EA's LZ77 variant).
 *
 * Reads the two-byte header (0x8000: 32-bit sizes, 0x100: a compressed-size field to skip), the unpacked length,
 * then executes the literal and back-reference commands until the end code, writing to @p dst.
 *
 * @param dst   where to write the unpacked bytes
 * @param src   the compressed data
 * @param used  when not null, receives the number of compressed bytes read
 * @return the unpacked length, or 0 for a null @p src
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int REF_decode(unsigned char *dst, unsigned char *src, int *used) {
    unsigned char *srcPos = src;
    unsigned char *ref;
    unsigned int type;
    unsigned char first;
    unsigned int second;
    unsigned int third;
    unsigned int fourth;
    unsigned int run;
    int len = 0;

    if (src != 0) {
        type = srcPos[0];
        type = (type << 8) + srcPos[1];
        srcPos = src + 2;
        if (type & 0x8000) {
            if (type & 0x100) {
                srcPos = src + 6;
            }
            len = *srcPos++;
            len = (len << 8) + *srcPos++;
            len = (len << 8) + *srcPos++;
            len = (len << 8) + *srcPos++;
        } else {
            if (type & 0x100) {
                srcPos = src + 5;
            }
            len = *srcPos++;
            len = (len << 8) + *srcPos++;
            len = (len << 8) + *srcPos++;
        }
        for (;;) {
            first = *srcPos++;
            if (!(first & 0x80)) {
                second = *srcPos++;
                run = first & 3;
                while (run--) *dst++ = *srcPos++;
                ref = dst - 1 - (((first & 0x60) << 3) + second);
                run = ((first & 0x1C) >> 2) + 3 - 1;
                do *dst++ = *ref++; while (run--);
                continue;
            }
            if (!(first & 0x40)) {
                second = *srcPos++;
                third = *srcPos++;
                run = second >> 6;
                while (run--) *dst++ = *srcPos++;
                ref = dst - 1 - (((second & 0x3F) << 8) + third);
                run = (first & 0x3F) + 4 - 1;
                do *dst++ = *ref++; while (run--);
                continue;
            }
            if (!(first & 0x20)) {
                second = *srcPos++;
                third = *srcPos++;
                fourth = *srcPos++;
                run = first & 3;
                while (run--) *dst++ = *srcPos++;
                ref = dst - 1 - ((((first & 0x10) >> 4) << 16) + (second << 8) + third);
                run = ((first & 0x0C) << 6) + fourth + 5 - 1;
                do *dst++ = *ref++; while (run--);
                continue;
            }
            run = ((first & 0x1F) << 2) + 4;
            if (run <= 0x70) {
                while (run--) *dst++ = *srcPos++;
                continue;
            }
            run = first & 3;
            while (run--) *dst++ = *srcPos++;
            break;
        }
    }
    if (used != 0) {
        *used = srcPos - src;
    }
    return len;
}
#endif

//100%
INCLUDE_ASM("ealib/realcodec/refdecode", sizerefpack);
#ifdef SKIP_ASM
/**
 * Reads a RefPack stream's unpacked size and, optionally, measures its packed length.
 *
 * The 24-bit big-endian unpacked size follows the 2-byte header (or 5 bytes when bit 0 of the first byte says a packed
 * size is stored). With outlen it walks the commands (2-, 3- and 4-byte copies with their 0..3 literals, literal runs
 * of 4..112 bytes) up to the end command 0xFC..0xFF. Called by SHAPE_size.
 *
 * @param packed  the compressed data, or 0
 * @param outlen  receives the packed length in bytes, or 0 to skip
 * @return the unpacked size, or 0 without data
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
int sizerefpack(unsigned char *packed, int *outlen) {
    unsigned char *cursor;
    int n = 0;
    unsigned int command;
    unsigned int k;

    if (packed) {
        cursor = packed + 2;
        if ((packed[0] << 8) & 0x100) cursor = packed + 5;
        n = *cursor++;
        n = (n << 8) + *cursor++;
        n = (n << 8) + *cursor++;
        if (outlen) {
            for (;;) {
                command = *cursor++;
                if (!(command & 0x80)) {
                    cursor++;
                    cursor += command & 3;
                    continue;
                }
                if (!(command & 0x40)) {
                    unsigned int nextByte = cursor[0];
                    cursor += 2;
                    cursor += nextByte >> 6;
                    continue;
                }
                if (!(command & 0x20)) {
                    cursor += 3;
                    cursor += command & 3;
                    continue;
                }
                {
                    k = ((command & 0x1F) << 2) + 4;
                    if (k < 113) {
                        cursor += k;
                        continue;
                    }
                }
                cursor += command & 3;
                break;
            }
            k = cursor - packed;
            *outlen = k;
        }
    }
    return n;
}
#endif
