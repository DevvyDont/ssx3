#include "common.h"
#include "ealib/locale.h"
#include "ealib/ealib.h"
#include "ealib/filesys.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/realstd/reallocale", LOCALE_getstate);
#ifdef SKIP_ASM
/* little-endian 32- and 16-bit file fields, read byte by byte */
static __inline__ int get32_B9D8(const void *field) {
    const unsigned char *q = field;
    return (q[3] << 24) | (q[2] << 16) | (q[1] << 8) | q[0];
}
static __inline__ int get16_B9D8(const void *field) {
    const unsigned char *q = field;
    return (q[1] << 8) | q[0];
}
/**
 * Returns a value of a locale (.loc) file's header, read little-endian: state 0 the current languageid, 1 the
 * languagecount, 2 the current language's stringcount (its LOCALE_LANGUAGE chunk's offset is entry [languageid] of the
 * table after the header), 3 whether it has an index (bit 0 of the flags); 0 for other states. cLocaleFile::loadFile
 * reads state 2.
 *
 * @param table  the locale file
 * @param sel  the state
 * @return the value
 */
int LOCALE_getstate(unsigned char *table, int sel) {
    LOCALE_HEADER *header = (LOCALE_HEADER *)table;
    LOCALE_LANGUAGE *language;

    switch (sel) {
    case LOCALE_LANGUAGEID:
        return get16_B9D8(&header->languageid);
    case LOCALE_LANGUAGECOUNT:
        return get16_B9D8(&header->languagecount);
    case LOCALE_STRINGCOUNT:
        // ORIGINAL-PTR: a locale file blob: the per-language offset table follows the header chunk and holds byte
        // offsets from the file start.
        language = (LOCALE_LANGUAGE *)(table + get32_B9D8((unsigned int *)(header + 1) + header->languageid));
        return get32_B9D8(&language->stringcount);
    case LOCALE_HASINDEX:
        return get32_B9D8(&header->flags) & 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/reallocale", LOCALE_setstate);
#ifdef SKIP_ASM
/**
 * Sets a value of a locale file's header: only LOCALE_LANGUAGEID (0), the current languageid, is writable (stored, then
 * rewritten little-endian byte by byte).
 *
 * @param table  the locale file
 * @param which  the state
 * @param value  the new value
 */
void LOCALE_setstate(void *table, int which, unsigned int value) {
    LOCALE_HEADER *header = table;
    if (which == LOCALE_LANGUAGEID) {
        unsigned char *field = (unsigned char *)&header->languageid;
        header->languageid = value;
        field[0] = value;
        field[1] = value >> 8;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/reallocale", compare);
#ifdef SKIP_ASM
/**
 * Compares a string id with a locale index entry's little-endian id halfword (the binary search's comparator in
 * getstringidbyindex).
 *
 * @param key  the string id
 * @param entry  the index entry
 * @return the difference, negative when @p key sorts first
 */
int compare(unsigned short *key, void *entry) {
    unsigned char *entryId = entry;
    return *key - ((entryId[1] << 8) | entryId[0]);
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/reallocale", getstringidbyindex);
#ifdef SKIP_ASM
extern char compare_BAE8[] __asm__("compare");
int getstringidbyindex_impl(short key, unsigned char *p) __asm__("getstringidbyindex");
/**
 * Looks a string id up in a locale file's index: returns the entry's string number (its second little-endian halfword),
 * or -1 when the id is not there.
 *
 * Binary search (bsearch, comparator compare) over the index's 4-byte entries from +0x10, count at +0x8.
 *
 * @param key  the string id
 * @param indexTable  the index chunk
 * @return the string number, or -1
 */
int getstringidbyindex_impl(short key, unsigned char *indexTable) {
    short k = key;
    unsigned char *n = indexTable + 8;
    unsigned char *found;
    found = bsearch(&k, indexTable + 0x10, (n[3] << 24) | (n[2] << 16) | (n[1] << 8) | n[0], 4, compare_BAE8);
    if (found == 0) {
        return -1;
    }
    found += 2;
    return (found[1] << 8) | found[0];
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realstd/reallocale", LOCALE_getstr);
#ifdef SKIP_ASM
extern int getstringidbyindex_BB68(int, unsigned char *) __asm__("getstringidbyindex");
/* little-endian 32- and 16-bit file fields, read byte by byte */
static inline unsigned rd_BB68(const void *field) {
    const unsigned char *p = field;
    return p[3] << 24 | p[2] << 16 | p[1] << 8 | p[0];
}
static inline unsigned rd16_BB68(const void *field) {
    const unsigned char *p = field;
    return p[1] << 8 | p[0];
}
/**
 * Returns string @p idx of a locale file's current language, or 0 when it is out of range.
 *
 * A file with an index (header flags bit 0) maps @p idx through it first (getstringidbyindex; the index chunk follows
 * the header chunk, chunksize bytes in). The language chunk is entry [languageid] of the offset table after the header;
 * its string offsets follow it, stringcount of them. All values are little-endian.
 *
 * @param table  the locale file
 * @param idx  the string id (number, or hashed id when indexed)
 * @return the string, or 0
 */
unsigned char *LOCALE_getstr(unsigned char *table, int idx) {
    LOCALE_HEADER *header = (LOCALE_HEADER *)table;
    LOCALE_LANGUAGE *bank;
    unsigned char *str;
    if (rd_BB68(&header->flags) & 1) {
        idx = getstringidbyindex_BB68(idx & 0xFFFF, table + rd_BB68(&header->chunksize));
    }
    // ORIGINAL-PTR: a locale file blob: the per-language offset table follows the header chunk and each language's
    // string offset table follows its chunk; the offsets are byte offsets from the file / the language chunk.
    bank = (LOCALE_LANGUAGE *)(table + rd_BB68((unsigned int *)(header + 1) + rd16_BB68(&header->languageid)));
    str = (unsigned char *)bank;
    if (idx >= 0 && (unsigned)idx < rd_BB68(&bank->stringcount)) {
        str += rd_BB68((unsigned int *)(bank + 1) + idx);
    } else {
        str = 0;
    }
    return str;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/reallocale", LOCALE_create);
#ifdef SKIP_ASM
/**
 * Returns @p value unchanged (a locale file needs no set-up). No callers.
 *
 * @param value  the value
 * @return @p value
 */
int LOCALE_create(int value) {
    return value;
}
#endif
