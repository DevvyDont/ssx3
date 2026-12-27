#ifndef UTIL_CODEX_H
#define UTIL_CODEX_H

// EA's codex "about" block: every EA compression codex (HUFF, REF, BTREE ...) has an <codec>_about() that allocates and
// fills one to describe itself. In SSX 3 there is one, HUFF_about (util/huff.cpp).
//

#include "layout.h"

#ifndef __cplusplus
typedef struct CODEXABOUT CODEXABOUT;
#endif

struct CODEXABOUT {
    int signature;                  // 0x00
    int size;                       // 0x04
    int version;                    // 0x08
    unsigned int decode : 1;        // 0x0C bit 0
    unsigned int encode : 1;        // 0x0C bit 1
    unsigned int lossless : 1;      // 0x0C bit 2
    unsigned int overlap : 1;       // 0x0C bit 3
    unsigned int external : 1;      // 0x0C bit 4
    unsigned int pad : 12;          // 0x0C bits 5-16
    unsigned int pad2 : 16;         // 0x10 bits 0-15
    int encodememory;               // 0x14
    int decodememory;               // 0x18
    int encodebuffers;              // 0x1C
    int decodebuffers;              // 0x20
    char authorstr[32];             // 0x24
    char versionstr[8];             // 0x44
    char shorttypestr[8];           // 0x4C
    char wordtypestr[16];           // 0x54
    char longtypestr[32];           // 0x64
};

CHECK_OFFSET(CODEXABOUT, signature, 0x00);
// (size at 0x04: CHECK_OFFSET(CODEXABOUT, size, ...) would declare check_CODEXABOUT_size, the CHECK_SIZE typedef's name)
CHECK_OFFSET(CODEXABOUT, version, 0x08);
CHECK_OFFSET(CODEXABOUT, encodememory, 0x14);
CHECK_OFFSET(CODEXABOUT, decodememory, 0x18);
CHECK_OFFSET(CODEXABOUT, encodebuffers, 0x1C);
CHECK_OFFSET(CODEXABOUT, decodebuffers, 0x20);
CHECK_OFFSET(CODEXABOUT, authorstr, 0x24);
CHECK_OFFSET(CODEXABOUT, versionstr, 0x44);
CHECK_OFFSET(CODEXABOUT, shorttypestr, 0x4C);
CHECK_OFFSET(CODEXABOUT, wordtypestr, 0x54);
CHECK_OFFSET(CODEXABOUT, longtypestr, 0x64);
CHECK_SIZE(CODEXABOUT, 0x84);

#endif /* UTIL_CODEX_H */
