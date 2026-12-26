#include "common.h"
#include "ealib/locale.h"
#include "ealib/ealib.h"
#include "ealib/filesys.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/realstd/reallocale", LOCALE_getstate);
#ifdef SKIP_ASM
// The file's numbers are little-endian, read by the byte.
static __inline__ int get32(const void *field) {
    const unsigned char *q = field;
    return (q[3] << 24) | (q[2] << 16) | (q[1] << 8) | q[0];
}
static __inline__ int get16(const void *field) {
    const unsigned char *q = field;
    return (q[1] << 8) | q[0];
}
// Returns a value of a locale (.loc) file's header, read little-endian: state 0 the current languageid, 1 the
// languagecount, 2 the current language's stringcount (its LOCALE_LANGUAGE chunk's offset is entry [languageid] of
// the table after the header), 3 whether it has an index (bit 0 of the flags); 0 for other states.
// cLocaleFile::loadFile reads state 2.
int LOCALE_getstate(unsigned char *table, int sel) {
    LOCALE_HEADER *header = (LOCALE_HEADER *)table;
    LOCALE_LANGUAGE *language;

    switch (sel) {
    case LOCALE_LANGUAGEID:
        return get16(&header->languageid);
    case LOCALE_LANGUAGECOUNT:
        return get16(&header->languagecount);
    case LOCALE_STRINGCOUNT:
        language = (LOCALE_LANGUAGE *)(table + get32((unsigned int *)(header + 1) + header->languageid));
        return get32(&language->stringcount);
    case LOCALE_HASINDEX:
        return get32(&header->flags) & 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/reallocale", LOCALE_setstate);
#ifdef SKIP_ASM
// Sets a value of a locale file's header: only LOCALE_LANGUAGEID (0), the current languageid, is writable (stored,
// then rewritten little-endian byte by byte).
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
// Compares a string id with a locale index entry's little-endian id halfword (the binary search's comparator in
// getstringidbyindex).
int compare(unsigned short *key, void *entry) {
    unsigned char *entryId = entry;
    return *key - ((entryId[1] << 8) | entryId[0]);
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/reallocale", getstringidbyindex);
#ifdef SKIP_ASM
// Looks a string id up in a locale file's index: returns the entry's string number (its second little-endian
// halfword), or -1 when the id is not there.
int getstringidbyindex(int key, unsigned char *indexTable) {
    short k = key;
    unsigned char *n = indexTable + 8;
    unsigned char *found;
    found = bsearch(&k, indexTable + 0x10, (n[3] << 24) | (n[2] << 16) | (n[1] << 8) | n[0], 4,
                    (int (*)(const void *, const void *))compare);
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
// Returns string idx of a locale file's current language, or 0 when it is out of range.
unsigned char *LOCALE_getstr(unsigned char *table, int idx) {
    LOCALE_HEADER *header = (LOCALE_HEADER *)table;
    LOCALE_LANGUAGE *bank;
    unsigned char *str;
    if (get32(&header->flags) & 1) {
        idx = getstringidbyindex(idx & 0xFFFF, table + get32(&header->chunksize));
    }
    bank = (LOCALE_LANGUAGE *)(table + get32((unsigned int *)(header + 1) + get16(&header->languageid)));
    str = (unsigned char *)bank;
    if (idx >= 0 && (unsigned)idx < get32(&bank->stringcount)) {
        str += get32((unsigned int *)(bank + 1) + idx);
    } else {
        str = 0;
    }
    return str;
}
#endif

//100%
INCLUDE_ASM("ealib/realstd/reallocale", LOCALE_create);
#ifdef SKIP_ASM
// Returns value unchanged (a locale file needs no set-up). No callers.
int LOCALE_create(int value) {
    return value;
}
#endif
