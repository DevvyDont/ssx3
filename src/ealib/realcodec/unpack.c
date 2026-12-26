#include "common.h"
#include "ealib/refpack.h"

//100%
INCLUDE_ASM("ealib/realcodec/unpack", unpackz);
#ifdef SKIP_ASM
/**
 * Unpacks compressed data when it is in a known format; returns the unpacked size.
 *
 * Only RefPack data (second byte 0xFB) of type 0x10 or 0x90 (the flag 0x01 ignored) is decoded, with
 * REF_decode(dst, src, 0); the other recognised type codes (0x18..0x1E, 0x30..0x46 and their 0x80 forms) are
 * accepted but not decoded in this build, and give 0 like unknown data.
 *
 * @param src  the packed data
 * @param dst  where to write the unpacked bytes
 * @return the number of bytes written, or 0
 */
int unpackz(unsigned char *src, unsigned char *dst) {
    int len = 0;
    if (src[1] == 251) {
        switch (src[0] & 0xFE) {
        case 0x10:
        case 144:
            len = REF_decode(dst, src, 0);
            break;
        case 0x18: case 26: case 0x1C: case 0x1E:
        case 0x30: case 50: case 52: case 70:
        case 152: case 154: case 156: case 158:
        case 176: case 178: case 180: case 198:
            break;
        }
    }
    return len;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realcodec/unpack", unpack);
#ifdef SKIP_ASM
/**
 * Unpacks compressed data (the public entry point); forwards to unpackz.
 *
 * Retail leaves the source and destination pointers in $4 and $5 for the tail call.
 *
 * @param src  the packed data
 * @param dst  the destination
 * @return unpackz's unpacked size
 */
int unpack(unsigned char *src, unsigned char *dst) {
    return unpackz(src, dst);
}
#endif

//100%
INCLUDE_ASM("ealib/realcodec/unpack", unpacksizez);
#ifdef SKIP_ASM
static __inline__ int get24_4818(unsigned char *q) { return (q[0] << 16) | (q[1] << 8) | q[2]; }
static __inline__ int get32_4818(unsigned char *q) { return (q[0] << 24) | (q[1] << 16) | (q[2] << 8) | q[3]; }
/**
 * Reads the unpacked size of compressed data from its header.
 *
 * For RefPack data (second byte 0xFB) the size follows the two type bytes: 24 bits big-endian for types
 * 0x10..0x46, 32 bits for their 0x80 forms (0x90..0xC6); type 0xC0 and unknown data give 0.
 *
 * @param src  the packed data
 * @return the unpacked size in bytes, or 0
 */
int unpacksizez(unsigned char *src) {
    int len = 0;
    if (src[1] == 251) {
        switch (src[0] & 0xFE) {
        case 0x10: case 0x18: case 26: case 0x1E:
        case 0x30: case 50: case 52: case 70:
            len = get24_4818(src + 2);
            break;
        case 144: case 152: case 154: case 158:
        case 176: case 178: case 180: case 198:
            len = get32_4818(src + 2);
            break;
        case 0xC0:
            break;
        }
    }
    return len;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realcodec/unpack", unpacksize);
#ifdef SKIP_ASM
/**
 * Returns the unpacked size of compressed data (forwards to unpacksizez). Nothing in the code or data calls it.
 *
 * @param src  the packed data (retail leaves it in $a0 for the tail call)
 * @return the unpacked size in bytes, or 0
 */
int unpacksize(unsigned char *src) {
    return unpacksizez(src);
}
#endif
