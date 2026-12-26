#include "common.h"
#include "ealib/filesys.h"
#include "ealib/hlsfile.h"
#include "ealib/ealib.h"
#include "libc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_stricmp);
#ifdef SKIP_ASM
extern unsigned char _ctype_[];         // newlib's; 1: an upper-case letter

static inline int lower(unsigned char *t, int c) {
    int r = c;
    if (*(unsigned char *)(c + (int)t) & 1) r = c + 0x20;
    return r;
}

// Compares two strings ignoring case (upper-case letters per the ctype table (_ctype_ + 1) fold to lower case);
// returns the difference at the first mismatch, 0 when equal.
int BIG_stricmp(char *lhs, char *rhs) {
    unsigned char *ctypeTable = (_ctype_ + 1);
    signed char *lhsPtr = (signed char *)lhs;
    signed char *rhsPtr = (signed char *)rhs;
    signed char lhsChar = *lhsPtr;
    signed char rhsChar = *rhsPtr;
    int diff;
    while ((diff = lower(ctypeTable, lhsChar) - lower(ctypeTable, rhsChar)) == 0 && lhsChar != 0) {
        rhsPtr++;
        lhsPtr++;
        lhsChar = *lhsPtr;
        rhsChar = *rhsPtr;
    }
    return diff;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_typeofheader);
#ifdef SKIP_ASM
// Identifies a big-file (archive) header by its magic.
int BIG_typeofheader(void *bigFile) {
    unsigned char *header = bigFile;
    int type;
    unsigned char byte0 = header[0];
    unsigned char byte1 = header[1];
    unsigned int magic;
    if (((byte0 << 8) | byte1) == 0xC0FB) {
        type = kBIGTYPE_C0FB;
    } else {
        magic = (byte0 << 24) | (byte1 << 16) | (header[2] << 8) | header[3];
        if (magic == 'BIGF') {
            type = kBIGTYPE_BIGF;
        } else {
            type = (((magic & 0xFFFFFF00) ^ 0x42494700) != 0) ? kBIGTYPE_NONE : kBIGTYPE_BIG;
        }
    }
    return type;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_sizeofheader);
#ifdef SKIP_ASM
// Returns the header size of a BIG archive from its first bytes.
int BIG_sizeofheader(void *header) {
    unsigned char *bigFile = header;
    int headerSize = 0;
    int headerType = BIG_typeofheader(bigFile);
    if (headerType == kBIGTYPE_C0FB) {
        headerSize = ((bigFile[2] << 8) | bigFile[3]) + 4;
    } else if (headerType > 0) {
        if (headerType < 4) {
            unsigned char *sizeField = bigFile + 12;
            headerSize = (sizeField[0] << 24) | (sizeField[1] << 16) | (sizeField[2] << 8) | sizeField[3];
        }
    }
    return headerSize;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_debuginfo);
#ifdef SKIP_ASM
// Checks a big-file header for the 8-byte debug trailer: a letter and three digits, then a 4-byte tag.
int BIG_debuginfo(void *base, int *num, int *tag) {
    int infoSize = 0;
    // ORIGINAL-PTR: a BIG file header blob: the optional 8-byte debug trailer ends the variable-size header
    // (BIG_sizeofheader); On Tour's BIG_debuginfo keeps a byte pointer into it (`const char* venomptr`).
    unsigned char *headerEnd = (unsigned char *)base + BIG_sizeofheader(base);
    unsigned char firstChar = headerEnd[-8];
    unsigned char *venomPtr = headerEnd - 8;
    if (((unsigned)(firstChar - 65) < 26 || (unsigned)(firstChar - 97) < 26)
        && (unsigned)(venomPtr[1] - 0x30) < 10
        && (unsigned)(venomPtr[2] - 0x30) < 10
        && (unsigned)(venomPtr[3] - 0x30) < 10) {
        infoSize = 8;
        if (num != 0) {
            *num = ((signed char)venomPtr[1] - 0x30) * 100 + ((signed char)venomPtr[2] - 0x30) * 10
                   + ((signed char)venomPtr[3] - 0x30);
        }
        if (tag != 0) {
            unsigned char *flagsPtr = headerEnd - 4;
            *tag = (flagsPtr[0] << 24) | (flagsPtr[1] << 16) | (flagsPtr[2] << 8) | flagsPtr[3];
        }
    }
    return infoSize;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/locatbig", BIG_version);
#ifdef SKIP_ASM
// Returns the version number of a BIG archive (the first value BIG_debuginfo reports), or 0.
int BIG_version(void *bigFile) {
    int x = 0;
    BIG_debuginfo(bigFile, &x, 0);
    return x;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locateentryz);
#ifdef SKIP_ASM
static inline unsigned read4(unsigned char *p, int n) {
    if (n == 1) return p[0];
    if (n == 2) return p[0] << 8 | p[1];
    if (n == 3) return p[0] << 16 | p[1] << 8 | p[2];
    if (n == 4) return p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
    return 0;
}

static inline int64_t read8(unsigned char *p, int n) {
    if (n < 5) return read4(p, n);
    {
        int64_t hi = read4(p, n - 4);
        return (hi << 32) | read4(p + n - 4, 4);
    }
}

// Finds a big-file directory entry by name (case-insensitive) or, without a name, by index.
char *BIG_locateentryz(void *base, char *name, int index, int *offset, int *size) {
    // ORIGINAL-PTR: a BIG directory: variable-length entries (offset and size fields of 3..5 bytes, then a zero-
    // terminated name) after the 16-byte (compact type: 6-byte) header; On Tour walks it with byte pointers
    // (`const unsigned char* bigentry`, `unsigned char* hend`).
    unsigned char *bigEntry = (unsigned char *)base + 0x10;
    int sizeOfOffset = 4;
    int sizeOfLen = 4;
    int i = 0;
    int dbg;
    unsigned char *end;
    int headerType;

    dbg = BIG_debuginfo(base, 0, 0);
    end = (unsigned char *)base + BIG_sizeofheader(base) - dbg;
    headerType = BIG_typeofheader(base);
    switch (headerType) {
    case kBIGTYPE_BIGF:
        break;
    case kBIGTYPE_BIG:
        sizeOfOffset = ((char *)base)[3] - 0x30;
        sizeOfLen = sizeOfOffset;
        if (sizeOfOffset > 4) sizeOfLen = 4;
        break;
    case kBIGTYPE_C0FB:
        bigEntry = (unsigned char *)base + 6;
        sizeOfOffset = 3;
        sizeOfLen = 3;
        break;
    }
    if (name != 0) {
        while (bigEntry < end) {
            unsigned char *key = bigEntry + sizeOfOffset + sizeOfLen;
            if (BIG_stricmp((char *)key, name) == 0) {
                if (offset != 0) *offset = read8(bigEntry, sizeOfOffset);
                if (size == 0) return (char *)key;
                *size = read4(bigEntry + sizeOfOffset, sizeOfLen);
                return (char *)key;
            }
            i = strlen((char *)key);
            bigEntry = key + i + 1;
        }
    } else {
        while (bigEntry < end) {
            unsigned char *key = bigEntry + sizeOfOffset + sizeOfLen;
            if (i == index) {
                if (offset != 0) *offset = read8(bigEntry, sizeOfOffset);
                if (size == 0) return (char *)key;
                *size = read4(bigEntry + sizeOfOffset, sizeOfLen);
                return (char *)key;
            }
            i++;
            bigEntry = key + strlen((char *)key) + 1;
        }
    }
    if (offset != 0) *offset = 0;
    if (size != 0) *size = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locateentry);
#ifdef SKIP_ASM
// Looks up a BIG archive entry by name or number: passes its five arguments straight to BIG_locateentryz (retail
// leaves them in $a0-$t0) and returns its result.
char *BIG_locateentry(void *base, char *name, int index, int *offset, int *size) {
    return BIG_locateentryz(base, name, index, offset, size);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locateoffset);
#ifdef SKIP_ASM
// Returns the offset of a named entry in a BIG archive (through BIG_locateentry), or 0 for no name or no such entry.
int BIG_locateoffset(void *header, char *name)
{
    int offset;

    offset = 0;
    if (name != 0) {
        BIG_locateentry(header, name, 0, &offset, 0);
    }
    return offset;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locateoffsetz);
#ifdef SKIP_ASM
// Returns the offset of a named entry in a BIG archive, calling BIG_locateentryz directly; 0 for no name or no such
// entry.
int BIG_locateoffsetz(void *header, char *name)
{
    int offset;

    offset = 0;
    if (name != 0) {
        BIG_locateentryz(header, name, 0, &offset, 0);
    }
    return offset;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_pointer);
#ifdef SKIP_ASM
// Returns a pointer to entry number x of a BIG archive (header + offset, through BIG_locateentry), or 0.
void *BIG_pointer(void *base, int index) {
    int out;
    if (BIG_locateentry(base, 0, index, &out, 0) != 0)
        return (char *)base + out;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_pointerz);
#ifdef SKIP_ASM
// Returns a pointer to entry number x of a BIG archive (header + offset, through BIG_locateentryz), or 0.
void *BIG_pointerz(void *base, int index) {
    int out;
    if (BIG_locateentryz(base, 0, index, &out, 0) != 0)
        return (char *)base + out;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locate);
#ifdef SKIP_ASM
// Returns a pointer to a named entry of a BIG archive (header + BIG_locateoffset's offset), or 0.
void *BIG_locate(void *header, char *name) {
    int offset;

    offset = BIG_locateoffset(header, name);
    return (offset == 0) ? 0 : (char *)header + offset;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locatez);
#ifdef SKIP_ASM
// Returns a pointer to a named entry of a BIG archive (header + BIG_locateoffsetz's offset), or 0.
void *BIG_locatez(void *header, char *name) {
    int offset;

    offset = BIG_locateoffsetz(header, name);
    return (offset == 0) ? 0 : (char *)header + offset;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locatemany);
#ifdef SKIP_ASM
// Looks up a comma-separated list of entry names in a BIG archive, storing each entry pointer (BIG_locate, 0 when
// missing) in turn in out.
void BIG_locatemany(void *header, char *names, void **out) {
    char *comma;
    char *name = names;
    do {
        comma = strchr(name, ',');
        if (comma != 0) *comma = 0;
        *out = BIG_locate(header, name);
        out++;
        if (comma == 0) break;
        *comma = ',';
        comma++;
        name = comma;
    } while (comma != 0);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_count);
#ifdef SKIP_ASM
int BIG_count(void *bigFile) {
    unsigned char *header = bigFile;
    int fileCount = 0;
    int headerType = BIG_typeofheader(header);
    if (headerType == kBIGTYPE_C0FB) {
        fileCount = (header[4] << 8) | header[5];
    } else if (headerType > 0) {
        if (headerType < 4) {
            unsigned char *countField = header + 8;
            fileCount = (countField[0] << 24) | (countField[1] << 16) | (countField[2] << 8) | countField[3];
        }
    }
    return fileCount;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_name);
#ifdef SKIP_ASM
// Copies the name of entry number index of a BIG archive (BIG_locateentry) into dst; returns dst, or 0 with an empty
// dst when there is no such entry.
char *BIG_name(void *header, int index, char *dst) {
    char *entryName = BIG_locateentry(header, 0, index, 0, 0);
    char *result;
    if (!entryName) {
        *dst = 0;
        result = 0;
    } else {
        strcpy(dst, entryName);
        result = dst;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_namez);
#ifdef SKIP_ASM
// Copies the name of entry number index of a BIG archive (BIG_locateentryz) into dst; returns dst, or 0 with an empty
// dst when there is no such entry.
char *BIG_namez(void *header, int index, char *dst) {
    char *entryName = BIG_locateentryz(header, 0, index, 0, 0);
    char *result;
    if (!entryName) {
        *dst = 0;
        result = 0;
    } else {
        strcpy(dst, entryName);
        result = dst;
    }
    return result;
}
#endif
