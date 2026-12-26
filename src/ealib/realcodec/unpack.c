#include "common.h"
#include "ealib/refpack.h"
#include "ealib/shape.h"

//100%
INCLUDE_ASM("ealib/realcodec/unpack", unpackz);
#ifdef SKIP_ASM
int unpackz(unsigned char *src, unsigned char *dst) {
    int len = 0;
    if (src[1] == kREFPACK_MAGIC) {
        switch (src[0] & 0xFE) {
        case 0x10:
        case 0x90:
            len = REF_decode(dst, src, 0);
            break;
        case 0x18: case 0x1A: case 0x1C: case 0x1E:
        case 0x30: case 0x32: case 0x34: case 0x46:
        case 0x98: case 0x9A: case 0x9C: case 0x9E:
        case 0xB0: case 0xB2: case 0xB4: case 0xC6:
            break;
        }
    }
    return len;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realcodec/unpack", unpack);
#ifdef SKIP_ASM
int unpack(void *src, void *dst) {
    return unpackz(src, dst);
}
#endif

//100%
INCLUDE_ASM("ealib/realcodec/unpack", unpacksizez);
#ifdef SKIP_ASM
static __inline__ int get24(unsigned char *q) { return (q[0] << 16) | (q[1] << 8) | q[2]; }
static __inline__ int get32(unsigned char *q) { return (q[0] << 24) | (q[1] << 16) | (q[2] << 8) | q[3]; }
int unpacksizez(unsigned char *src) {
    int len = 0;
    if (src[1] == kREFPACK_MAGIC) {
        switch (src[0] & 0xFE) {
        case 0x10: case 0x18: case 0x1A: case 0x1E:
        case 0x30: case 0x32: case 0x34: case 0x46:
            len = get24(src + 2);
            break;
        case 0x90: case 0x98: case 0x9A: case 0x9E:
        case 0xB0: case 0xB2: case 0xB4: case 0xC6:
            len = get32(src + 2);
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
int unpacksize(unsigned char *src) {
    return unpacksizez(src);
}
#endif
