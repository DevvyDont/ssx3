#include "common.h"
#include "util/surfprop.h"
#include "util/localefile.h"
#include "util/bxmemcard.h"
#include "util/bxps2memcard.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/locale.h"
#include "ealib/mem.h"
#include "fe/ovstate.h"
#include "libc.h"

//100%
INCLUDE_ASM("util/localefile", _$_11cLocaleFile);
#ifdef SKIP_ASM
/**
 * Destroys a locale file (the 0x14-byte "LocaleFile" entry cFELocale::addFile creates): frees its loaded data (+0x4)
 * with MEM_free when set and, when bit 0 of g++'s delete flag is set, frees the object with operator_delete.
 */
cLocaleFile::~cLocaleFile()
{
    void* buffer = mpStringTableData;
    if (buffer != 0) {
        MEM_free(buffer);
    }
}
#endif

// LOCALE_getstr(const void* localefile, int stringid) (On Tour)

//100%
INCLUDE_ASM("util/localefile", getStringByIndex__11cLocaleFilei);
#ifdef SKIP_ASM
/**
 * Returns the string at an index of the loaded locale data: LOCALE_getstr on the file data (+0x4).
 *
 * @param index  the string index
 * @return LOCALE_getstr's result (the string, or 0)
 */
unsigned short* cLocaleFile::getStringByIndex(int index)
{
    return (unsigned short*)LOCALE_getstr((unsigned char*)mpStringTableData, index);
}
#endif

//100%
INCLUDE_ASM("util/localefile", getStringByHash__11cLocaleFileUi);
#ifdef SKIP_ASM
/**
 * Looks a string up by its hash in the locale file's sorted {hash, string} table (+0x10, +0x8 entries).
 *
 * Returns 0 when the file has no "LOCT" table (+0xC is 0), when the key lies outside the first and last keys, or when
 * the binary search does not find it. The range check and the search start at entry [+0x8], one past the entries
 * cLocaleFile::loadFile converts (likely bug, unless the table ends with a sentinel).
 *
 * @param key  the string's hash (GetHashValue32 of its id)
 * @return the string, or 0
 */
int cLocaleFile::getStringByHash(unsigned int key)
{
    int lo = 0;
    int hi = ((int)mNumEntries);
    if (mpHashTableHeader != 0) {
        if (mpHashTableData[hi].mHashID < key || key < mpHashTableData[0].mHashID) {
            return 0;
        }
        int mid = hi >> 1;
        while (mpHashTableData[mid].mHashID != key) {
            if (key < mpHashTableData[mid].mHashID) {
                hi = mid;
            } else {
                lo = mid;
            }
            int next = ((hi - lo) >> 1) + lo;
            if (next == mid) {
                return 0;
            }
            mid = next;
        }
        return ((int)(mpHashTableData)[mid].mID);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("util/localefile", loadFile__11cLocaleFilePCcc);
#ifdef SKIP_ASM
extern "C" void* FILE_load(const char* name, int flags);

struct cLocaleFile_loadFile_sChunk {
    int id;
    int size;
};

/**
 * Loads a locale (.loc) file into this entry.
 *
 * Stores @p kind (the language) at +0x0, loads the file with FILE_load into +0x4 and counts its strings with
 * LOCALE_getstate(data, 2) into +0x8. The chunk after the first one (data + its size) must be "LOCT"; otherwise +0xC is
 * set to 0 and the function returns. Then +0xC points at that chunk, +0x10 at the {hash, index} table after it, and
 * each entry's index is replaced by its string pointer (cLocaleFile::getStringByIndex).
 *
 * @param name  the file path
 * @param kind  the language byte stored at +0x0 (cFELocale::addFile passes the file's cFELocale_fileLanguageTable
 * entry)
 */
void cLocaleFile::loadFile(const char* name, char kind)
{
    unsigned int i;
    int size;
    mLanguage = kind;
    // ORIGINAL-PTR: variable-length records: the "LOCT" chunk sits the first chunk's size word after the file start,
    // the table that chunk's size word after it; and On Tour's tHashEntry::mID is unsigned int, yet it receives
    // getStringByIndex's string (unsigned short* in On Tour).
    mpStringTableData = (char*)FILE_load(name, 0);
    mNumEntries = LOCALE_getstate((unsigned char*)mpStringTableData, 2);
    size = ((cLocaleFile_loadFile_sChunk*)mpStringTableData)->size;
    mpHashTableHeader = mpStringTableData + size;
    if (strncmp(mpHashTableHeader, "LOCT", 4) != 0) {
        mpHashTableHeader = 0;
        return;
    }
    size = ((cLocaleFile_loadFile_sChunk*)mpHashTableHeader)->size;
    mpHashTableData = (tHashEntry*)(mpHashTableHeader + size);
    for (i = 0; i < ((int)mNumEntries); i++) {
        mpHashTableData[i].mID = (unsigned int)getStringByIndex(mpHashTableData[i].mID);
    }
}
#endif
