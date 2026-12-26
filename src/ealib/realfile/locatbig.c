#include "common.h"
#include "ealib/filesys.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_stricmp);
#ifdef SKIP_ASM
extern unsigned char _ctype__2490[] __asm__("_ctype_");
static inline int low_2490(unsigned char *t, int c) {
    int r = c;
    if (*(unsigned char *)(c + (int)t) & 1) r = c + 0x20;
    return r;
}

/**
 * Compares two strings ignoring case (upper-case letters per the ctype table (_ctype_ + 1) fold to lower case); returns
 * the difference at the first mismatch, 0 when equal.
 *
 * @param lhs  the first string
 * @param rhs  the second string
 * @return the difference
 */
int BIG_stricmp(signed char *lhs, signed char *rhs) {
    unsigned char *ctypeTable = (_ctype__2490 + 1);
    signed char *lhsPtr = lhs;
    signed char *rhsPtr = rhs;
    signed char lhsChar = *lhsPtr;
    signed char rhsChar = *rhsPtr;
    int diff;
    while ((diff = low_2490(ctypeTable, lhsChar) - low_2490(ctypeTable, rhsChar)) == 0 && lhsChar != 0) {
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
/**
 * Identifies a big-file (archive) header by its magic.
 *
 * @param header  the header
 * @return 1 for the compact 0xC0FB form, 2 for "BIGF", 3 for another "BIG" variant, 0 when not a big file
 */
int BIG_typeofheader(unsigned char *header) {
    int type;
    unsigned char byte0 = header[0];
    unsigned char byte1 = header[1];
    unsigned int magic;
    if (((byte0 << 8) | byte1) == 49403) {
        type = 1;
    } else {
        magic = (byte0 << 24) | (byte1 << 16) | (header[2] << 8) | header[3];
        if (magic == 'BIGF') {
            type = 2;
        } else {
            type = (((magic & 0xFFFFFF00) ^ 0x42494700) != 0) ? 0 : 3;
        }
    }
    return type;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_sizeofheader);
#ifdef SKIP_ASM
/**
 * Returns the header size of a BIG archive from its first bytes.
 *
 * For a 0xC0FB header (BIG_typeofheader() type 1) the size is the big-endian 16-bit value at byte 2 plus 4. For
 * "BIGF" and other "BIG" headers (types 2 and 3) it is the big-endian 32-bit value at byte 12.
 *
 * @param bigFile  start of the archive
 * @return the header size in bytes, or 0 if @p bigFile is not a BIG archive
 */
int BIG_sizeofheader(unsigned char *bigFile) {
    int headerSize = 0;
    int headerType = BIG_typeofheader(bigFile);
    if (headerType == 1) {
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
/**
 * Checks a big-file header for the 8-byte debug trailer: a letter and three digits, then a 4-byte tag.
 *
 * @param base  the big-file header
 * @param num  receives the three-digit number, or 0
 * @param tag  receives the tag, or 0
 * @return 8 (the trailer's size) when present, otherwise 0
 */
int BIG_debuginfo(char *base, int *num, int *tag) {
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
            *num = ((signed char)venomPtr[1] - 0x30) * 100 + ((signed char)venomPtr[2] - 0x30) * 10 + ((signed char)venomPtr[3] - 0x30);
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
void BIG_debuginfo_2740(int, int *, int) __asm__("BIG_debuginfo");
/**
 * Returns the version number of a BIG archive (the first value BIG_debuginfo reports), or 0.
 *
 * @param bigFile  the archive header
 * @return the version
 */
int BIG_version(int bigFile) {
    int x = 0;
    BIG_debuginfo_2740(bigFile, &x, 0);
    return x;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locateentryz);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

static inline unsigned rd4_LOC(unsigned char *p, int n) {
    if (n == 1) return p[0];
    if (n == 2) return p[0] << 8 | p[1];
    if (n == 3) return p[0] << 16 | p[1] << 8 | p[2];
    if (n == 4) return p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
    return 0;
}

static inline int64_t rd8_LOC(unsigned char *p, int n) {
    if (n < 5) return rd4_LOC(p, n);
    {
        int64_t hi = rd4_LOC(p, n - 4);
        return (hi << 32) | rd4_LOC(p + n - 4, 4);
    }
}

/**
 * Finds a big-file directory entry by name (case-insensitive) or, without a name, by index.
 *
 * Offset and size field widths follow the header type (3 bytes each in the compact form).
 *
 * @param base  the big-file header
 * @param name  the entry name, or 0 to look up by @p idx
 * @param idx  the entry index when @p name is 0
 * @param out1  receives the entry's offset, or 0
 * @param out2  receives the entry's size, or 0
 * @return the entry's name in the directory, or 0 when not found
 */
char *BIG_locateentryz(char *base, char *name, int idx, int *out1, int *out2) {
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
    case 2:
        break;
    case 3:
        sizeOfOffset = base[3] - 0x30;
        sizeOfLen = sizeOfOffset;
        if (sizeOfOffset > 4) sizeOfLen = 4;
        break;
    case 1:
        bigEntry = (unsigned char *)base + 6;
        sizeOfOffset = 3;
        sizeOfLen = 3;
        break;
    }
    if (name != 0) {
        while (bigEntry < end) {
            unsigned char *key = bigEntry + sizeOfOffset + sizeOfLen;
            if (BIG_stricmp((char *)key, name) == 0) {
                if (out1 != 0) *out1 = rd8_LOC(bigEntry, sizeOfOffset);
                if (out2 == 0) return (char *)key;
                *out2 = rd4_LOC(bigEntry + sizeOfOffset, sizeOfLen);
                return (char *)key;
            }
            i = strlen((char *)key);
            bigEntry = key + i + 1;
        }
    } else {
        while (bigEntry < end) {
            unsigned char *key = bigEntry + sizeOfOffset + sizeOfLen;
            if (i == idx) {
                if (out1 != 0) *out1 = rd8_LOC(bigEntry, sizeOfOffset);
                if (out2 == 0) return (char *)key;
                *out2 = rd4_LOC(bigEntry + sizeOfOffset, sizeOfLen);
                return (char *)key;
            }
            i++;
            bigEntry = key + strlen((char *)key) + 1;
        }
    }
    if (out1 != 0) *out1 = 0;
    if (out2 != 0) *out2 = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locateentry);
#ifdef SKIP_ASM
/**
 * Looks up a BIG archive entry by name or number: passes its five arguments straight to BIG_locateentryz (retail
 * leaves them in $a0-$t0) and returns its result.
 *
 * @param base  the big-file header
 * @param name  the entry name, or 0 to look up by @p idx
 * @param idx  the entry index when @p name is 0
 * @param out1  receives the entry's offset, or 0
 * @param out2  receives the entry's size, or 0
 * @return the entry's name in the directory, or 0 when not found
 */
char *BIG_locateentry(char *base, char *name, int idx, int *out1, int *out2) {
    return BIG_locateentryz(base, name, idx, out1, out2);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locateoffset);
#ifdef SKIP_ASM
extern void BIG_locateentry_2D00(int, int, int, void *, int) __asm__("BIG_locateentry");

/**
 * Returns the offset of a named entry in a BIG archive (through BIG_locateentry), or 0 for no name or no such entry.
 *
 * @param bigfileptr  the archive header
 * @param name  the entry name
 * @return the offset, or 0
 */
int BIG_locateoffset(int bigfileptr, int name)
{
    int offset;

    offset = 0;
    if (name != 0) {
        BIG_locateentry_2D00(bigfileptr, name, 0, &offset, 0);
    }
    return offset;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locateoffsetz);
#ifdef SKIP_ASM
extern void BIG_locateentryz_2D30(int, int, int, void *, int) __asm__("BIG_locateentryz");

/**
 * Returns the offset of a named entry in a BIG archive, calling BIG_locateentryz directly; 0 for no name or no such
 * entry.
 *
 * @param bigfileptr  the archive header
 * @param name  the entry name
 * @return the offset, or 0
 */
int BIG_locateoffsetz(int bigfileptr, int name)
{
    int offset;

    offset = 0;
    if (name != 0) {
        BIG_locateentryz_2D30(bigfileptr, name, 0, &offset, 0);
    }
    return offset;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_pointer);
#ifdef SKIP_ASM
extern int f_2D60_cb(int, int, int, int *, int) __asm__("BIG_locateentry");

/**
 * Returns a pointer to entry number @p x of a BIG archive (header + offset, through BIG_locateentry), or 0.
 *
 * @param base  the archive (its header first)
 * @param x  the entry number
 * @return the entry data, or 0
 */
int BIG_pointer(int base, int x) {
    int out;
    if (f_2D60_cb(base, 0, x, &out, 0) != 0)
        return base + out;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_pointerz);
#ifdef SKIP_ASM
extern int f_2DA8_cb(int, int, int, int *, int) __asm__("BIG_locateentryz");

/**
 * Returns a pointer to entry number @p x of a BIG archive (header + offset, through BIG_locateentryz), or 0.
 *
 * @param base  the archive (its header first)
 * @param x  the entry number
 * @return the entry data, or 0
 */
int BIG_pointerz(int base, int x) {
    int out;
    if (f_2DA8_cb(base, 0, x, &out, 0) != 0)
        return base + out;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locate);
#ifdef SKIP_ASM
/**
 * Returns a pointer to a named entry of a BIG archive (header + BIG_locateoffset's offset), or 0.
 *
 * @param bigBase  the archive (its header first)
 * @param name  the entry name
 * @return the entry data, or 0
 */
int BIG_locate(int bigBase, int name) {
    int temp_2;

    temp_2 = BIG_locateoffset(bigBase, name);
    return (temp_2 == 0) ? 0 : (bigBase + temp_2);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locatez);
#ifdef SKIP_ASM
/**
 * Returns a pointer to a named entry of a BIG archive (header + BIG_locateoffsetz's offset), or 0.
 *
 * @param bigBase  the archive (its header first)
 * @param name  the entry name
 * @return the entry data, or 0
 */
int BIG_locatez(int bigBase, int name) {
    int temp_2;

    temp_2 = BIG_locateoffsetz(bigBase, name);
    return (temp_2 == 0) ? 0 : (bigBase + temp_2);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_locatemany);
#ifdef SKIP_ASM
extern int BIG_locate_2E50(int, signed char *) __asm__("BIG_locate");

/**
 * Looks up a comma-separated list of entry names in a BIG archive, storing each entry pointer (BIG_locate, 0 when
 * missing) in turn in @p out. The commas are cut and put back, so @p names must be writable.
 *
 * @param bigBase  the archive (its header first)
 * @param names  the entry names, separated by commas
 * @param out  receives one pointer per name
 */
void BIG_locatemany(int bigBase, signed char *names, int *out) {
    signed char *temp_2;
    signed char *name = names;
    do {
        temp_2 = strchr(name, 44);
        if (temp_2 != 0) *temp_2 = 0;
        *out = BIG_locate_2E50(bigBase, name);
        out++;
        if (temp_2 == 0) break;
        *temp_2 = 44;
        temp_2++; name = temp_2;
    } while (temp_2 != 0);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/locatbig", BIG_count);
#ifdef SKIP_ASM
/**
 * Returns the number of entries in a BIG archive: the big-endian halfword at +0x4 for header type 1, the big-endian
 * word at +0x8 for types 2 and 3 (BIG_typeofheader), else 0.
 *
 * @param header  the archive header
 * @return the entry count
 */
int BIG_count(unsigned char *header) {
    int fileCount = 0;
    int headerType = BIG_typeofheader(header);
    if (headerType == 1) {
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
char *strcpy(char *, const char *);
char *BIG_locateentry_2F70(int, int, int, int, int) __asm__("BIG_locateentry");

/**
 * Copies the name of entry number @p index of a BIG archive (BIG_locateentry) into @p dst; returns @p dst, or 0 with an
 * empty @p dst when there is no such entry.
 *
 * @param bigBase  the archive header
 * @param index  the entry number
 * @param dst  receives the name
 * @return @p dst, or 0
 */
char *BIG_name(int bigBase, int index, char *dst) {
    char *entryName = BIG_locateentry_2F70(bigBase, 0, index, 0, 0);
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
char *BIG_locateentryz_2FC8(int, int, int, int, int) __asm__("BIG_locateentryz");

/**
 * Copies the name of entry number @p index of a BIG archive (BIG_locateentryz) into @p dst; returns @p dst, or 0 with
 * an empty @p dst when there is no such entry.
 *
 * @param bigBase  the archive header
 * @param index  the entry number
 * @param dst  receives the name
 * @return @p dst, or 0
 */
char *BIG_namez(int bigBase, int index, char *dst) {
    char *entryName = BIG_locateentryz_2FC8(bigBase, 0, index, 0, 0);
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
