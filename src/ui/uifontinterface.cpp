#include "vtable.h"
#include "common.h"
#include "render/font.h"
#include "fe/ovstatehud.h"
#include "ui/uifontinterface.h"
#include "ui/uiscreen.h"
#include "ui/uiinput.h"
#include "ui/uiengine.h"
#include "ui/uilistbox.h"
#include "ui/uiicon.h"
#include "render/ps2graphicsman.h"
#include "util/locale.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festaterewards.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("ui/uifontinterface", getFontByHashName__16cUIFontInterfaceUi);
#ifdef SKIP_ASM
/**
 * Returns the font of the font-interface entry with hash name @p hashname, or 0.
 *
 * Searches the up to 4 entries (0xC bytes from +0x4; count at +0x34) for hash @p hashname and returns its font
 * (+0x8). The HUD (cOVStateHUD1P::onCreateScreen) and trophy screens fetch the "fefont" font with it.
 *
 * @param hashname  the font hash name
 * @return the font, or 0 when not found
 */
cFont* cUIFontInterface::getFontByHashName(unsigned int hashname)
{
    signed char i;
    for (i = 0; i < mFontCount; i++) {
        cUIFontEntry* entry = &((&mFontEntry[0]))[i];
        if (entry->mHashID == hashname) {
            return entry->mpFont;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uifontinterface", purgeFonts__16cUIFontInterface);
#ifdef SKIP_ASM
/**
 * Releases all fonts of a font interface and empties it.
 *
 * Each entry with a font (+0x8) has it destroyed with cFont::~cFont(font, 3); every entry's name and hash are cleared
 * and the count (+0x34) goes to 0. cSSXApp::purge calls it.
 */
void cUIFontInterface::purgeFonts()
{
    for (int i = 0; i < mFontCount; i++) {
        cUIFontEntry* fontEntry = &((&mFontEntry[0]))[i];
        delete (fontEntry->mpFont);
        fontEntry->mpFileName = 0;
        fontEntry->mHashID = 0;
    }
    mFontCount = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uifontinterface", addFontEntry__16cUIFontInterfaceiPcUi);
#ifdef SKIP_ASM
// cUIFontInterface::addFontEntry (On Tour): fill font slot `index` (cUIFontEntry::setFileName then
// setHashName, both inline here) and bump the font count.

static inline void uiFontSetFileName(cUIFontEntry* e, const char* name)
{
    (*(int*)&e->mpFileName) = (int)name;
}

static inline void uiFontSetHashName(cUIFontEntry* e, unsigned int hash)
{
    e->mHashID = hash;
}

/**
 * Fills font-interface entry @p index with a font file name and hash name and counts it, unless 4 entries are already
 * used.
 *
 * cSSXApp::initload adds "fefont" and "hudfont" with it; cUIFontInterface::setData adds the entries of a font table.
 *
 * @param index  the entry to fill, 0..3
 * @param pszFontName  the font file name
 * @param hashID  the font hash name
 */
void cUIFontInterface::addFontEntry(int index, char* pszFontName, unsigned int hashID)
{
    if (mFontCount < 4) {
        uiFontSetFileName(&((&mFontEntry[0]))[index], pszFontName);
        uiFontSetHashName(&((&mFontEntry[0]))[index], hashID);
        mFontCount++;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ui/uifontinterface", setData__16cUIFontInterfaceP18tUIFontTableHeader);
#ifdef SKIP_ASM
/**
 * Points a font interface at a font table and adds each of its records as a font entry.
 *
 * Stores @p hdr in mpFontTableHeader; each record (after the 4-byte count) has its hash name at +0x0, its size at
 * +0x4 and the file name from +0x8, and goes to cUIFontInterface::addFontEntry with its index. Nothing in the C code
 * calls it directly.
 *
 * @param hdr  the font table: a count followed by the records
 */
void cUIFontInterface::setData(tUIFontTableHeader* hdr)
{
    // ORIGINAL-PTR: the records are variable-length ({hash, name size, name}) in the loaded UI file's font chunk, so
    // the walk steps over each by its stored size
    char* rec = (char*)hdr + 4;
    mpFontTableHeader = hdr;
    unsigned int i = 0;
    if (hdr->mNumEntries != 0) {
        do {
            addFontEntry(i, rec + 8, *(int*)rec);
            i++;
            rec += *(int*)(rec + 4) + 8;
        } while (i < mpFontTableHeader->mNumEntries);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uifontinterface", loadFonts__16cUIFontInterface);
#ifdef SKIP_ASM
extern "C" int __5cFontPCci(void* mem, int name, int a2);

static inline int uiFontNameOf(cUIFontEntry* e)
{
    return ((int)e->mpFileName);
}

/**
 * Creates a cFont for each of the UI's font entries.
 */
void cUIFontInterface::loadFonts()
{
    for (int i = 0; i < mFontCount; i++) {
        signed char j = i;
#if RETAIL_VTABLES
        *(int*)&mFontEntry[j].mpFont = __5cFontPCci(cMemMan_alloc(132, "UI Font", 0, 0),
                uiFontNameOf(&((&mFontEntry[0]))[i]), 0);
#else
        mFontEntry[j].mpFont = new ("UI Font", 0, 0) cFont(mFontEntry[i].mpFileName, 0);
#endif /* RETAIL_VTABLES */
    }
}
#endif
