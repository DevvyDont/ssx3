#include "common.h"
#include "fe/fereal.h"
#include "util/locale.h"
#include "ui/uiengine.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "ui/uithing.h"
#include "ui/uiicon.h"
#include "ui/uitext.h"
#include "sound/ssxaudio.h"
#include "fe/festateaudiooptions.h"
#include "be/beintoption.h"
#include "pc_hook.h"
#include "main/ssxapp.h"
#include "util/localefile.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "fe/festatebigradio.h"

//100%
INCLUDE_ASM("util/locale", __9cFELocale);
#ifdef SKIP_ASM
// memset as an ordinary function: under its own name gcc takes it for its built-in, and retail's code did not.
extern "C" void fill(void* dst, int value, int size) __asm__("memset");

/**
 * Constructs the front-end locale with no string files loaded.
 *
 * Zeroes the base's first three bytes, stores the base vtable, clears the low 5 bits of byte 3
 * (tAttrLocale_tAttrLocale) and byte 0x58, then stores the cFELocale vtable, sets byte 2 to 4 and zeroes the 20 file
 * slots at +0x8.
 */
cFELocale::cFELocale() : mModule(kModuleNone)
{
    mNumLanguages = 4;
    fill(mpLocaleFile, 0, sizeof(mpLocaleFile));
}
#endif

//100%
INCLUDE_ASM("util/locale", _$_9cFELocale);
#ifdef SKIP_ASM
extern "C" void deleteAllFiles__9cFELocale(cFELocale* self);

/**
 * Destroys the front-end locale: deletes all its string files (deleteAllFiles); the cUILocaleInterface part does the
 * rest and frees it when asked.
 */
cFELocale::~cFELocale()
{
    deleteAllFiles();
}
#endif

//100%
INCLUDE_ASM("util/locale", deleteAllFiles__9cFELocale);
#ifdef SKIP_ASM
/**
 * Deletes all 20 string files of the front-end locale (cFELocale::deleteFile for each index).
 */
void cFELocale::deleteAllFiles()
{
    signed char i;
    for (i = 0; i < 20; i++) {
        deleteFile(i);
    }
}
#endif

//100%
INCLUDE_ASM("util/locale", addFile__9cFELocalec);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is probably the game's overloaded operator new(size, tag, flags, align). Calling it as
// operator new gives gcc's malloc-like (REG_NOALIAS) aliasing that the target shows. On PC use a real operator new.


/**
 * Loads the common string file for a language unless it is already loaded.
 *
 * For lang 0-3 this is data/locale/cmnamer, cmnfren, cmngrmn or cmnspan.loc, loaded by cLocaleFile::loadFile() into a
 * new cLocaleFile ("LocaleFile", 0x14 bytes) in mpLocaleFile[lang]. A negative lang does nothing.
 *
 * @param lang  language index (0 English, 1 French, 2 German, 3 Spanish)
 */
void cFELocale::addFile(char lang)
{
    signed char i = lang;
    if (i >= 0) {
        if (mpLocaleFile[i] == 0) {
            cLocaleFile* file = (cLocaleFile*)operator new(20, "LocaleFile", 0, 0);
            mpLocaleFile[i] = file;
            file->mLanguage = -1;
            file->mpStringTableData = 0;
            file->mpHashTableHeader = 0;
            file->loadFile(gLocaleFilenames[i], cFELocale::fileLanguageTable[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("util/locale", deleteFile__9cFELocalec);
#ifdef SKIP_ASM
struct s195A50Arr {
    void* items[4];
};

/**
 * Deletes the locale file of entry @p i: when the entry (the pointer table at +0x8) is set, destroys and frees it with
 * cLocaleFile::~cLocaleFile(file, 3) and clears the entry.
 *
 * @param i  the file entry index (0 .. 19)
 */
void cFELocale::deleteFile(char i)
{
    s195A50Arr* arr = (s195A50Arr*)&mpLocaleFile;
    if (arr->items[i] != 0) {
        delete (cLocaleFile*)arr->items[i];
        arr->items[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("util/locale", func_00195A98);
#ifdef SKIP_ASM
/**
 * Does nothing. Nothing in retail references it.
 */
extern "C" void func_00195A98(void) {

}
#endif

//100%
INCLUDE_ASM("util/locale", setLanguage__9cFELocalec);
#ifdef SKIP_ASM
extern "C" void loadFE__9cFELocale(cFELocale* self);
extern "C" void loadOV__9cFELocale(cFELocale* self);

/**
 * Switches the front-end locale to another language and reloads its string files.
 *
 * Does nothing when @p lang is already the language (+0x1). Otherwise it stores it and, unless bit 0 of the locale
 * flags (+0x3, On Tour's tAttrLocale mLocaleTest) is set, deletes every file (cFELocale::deleteAllFiles), loads the
 * common file for languages 0-3 (cFELocale::addFile; -1, which loads nothing, for any other value), then the front-end
 * set (cFELocale::loadFE) when the module byte (+0x58) is kModuleFrontEnd, else the in-game set (cFELocale::loadOV).
 * Locale vtable slot 3.
 *
 * @param lang  the language index (the options' eOptionSpeechLanguage: kOPTLANG_English, French, German, Spanish)
 */
void cFELocale::setLanguage(char lang)
{
    if (mLanguage != lang) {
        mLanguage = lang;
        int flags = *(signed char*)&mAttrLocale;
        if ((flags & 1) == 0) {
            deleteAllFiles();
            int langIndex = -1;
            switch (lang) {
            case kOPTLANG_English:
                langIndex = 0;
                break;
            case kOPTLANG_French:
                langIndex = 1;
                break;
            case kOPTLANG_German:
                langIndex = 2;
                break;
            case kOPTLANG_Spanish:
                langIndex = 3;
                break;
            }
            addFile(langIndex);
            if (mModule == cFELocale::kModuleFrontEnd) {
                loadFE();
            } else {
                loadOV();
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/locale", loadCommon__9cFELocale);
#ifdef SKIP_ASM
/**
 * Loads the string file shared by every front-end screen for the current language.
 *
 * Maps the language at +0x1 (kOPTLANG_English to kOPTLANG_Spanish) to the matching file entry (0 to 3), or -1 for
 * any other value, and passes it to cFELocale::addFile.
 */
void cFELocale::loadCommon()
{
    int lang = -1;
    switch (mLanguage) {
    case kOPTLANG_English:
        lang = 0;
        break;
    case kOPTLANG_French:
        lang = 1;
        break;
    case kOPTLANG_German:
        lang = 2;
        break;
    case kOPTLANG_Spanish:
        lang = 3;
        break;
    }
    addFile(lang);
}
#endif

//100%
INCLUDE_ASM("util/locale", loadFE__9cFELocale);
#ifdef SKIP_ASM
/**
 * Loads the front-end string files for the current language: sets the module byte (+0x58) to kModuleFrontEnd and adds
 * file entries 4-7, 8-11 and 16-19, the one of each group that matches the language (+0x1, kOPTLANG_English to
 * kOPTLANG_Spanish) with cFELocale::addFile. Any other language adds nothing.
 *
 */
void cFELocale::loadFE()
{
    int id = -1;
    mModule = kModuleFrontEnd;
    switch (mLanguage) {
    case kOPTLANG_English:
        id = 4;
        break;
    case kOPTLANG_French:
        id = 5;
        break;
    case kOPTLANG_German:
        id = 6;
        break;
    case kOPTLANG_Spanish:
        id = 7;
        break;
    }
    addFile(id);
    switch (mLanguage) {
    case kOPTLANG_English:
        id = 8;
        break;
    case kOPTLANG_French:
        id = 9;
        break;
    case kOPTLANG_German:
        id = 10;
        break;
    case kOPTLANG_Spanish:
        id = 11;
        break;
    }
    addFile(id);
    id = -1;
    switch (mLanguage) {
    case kOPTLANG_English:
        id = 0x10;
        break;
    case kOPTLANG_French:
        id = 17;
        break;
    case kOPTLANG_German:
        id = 18;
        break;
    case kOPTLANG_Spanish:
        id = 19;
        break;
    }
    addFile(id);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/locale", unloadFE__9cFELocale);
#ifdef SKIP_ASM
/**
 * Unloads the front-end string files: unless bit 0 of the locale flags (+0x3, mLocaleTest) is set, deletes file entries
 * 4-7 and 16-19 with cFELocale::deleteFile. Entries 8-11, which cFELocale::loadFE also loads, stay loaded, and the module byte is
 * not changed.
 */
void cFELocale::unloadFE()
{
    int flags = *(signed char*)&mAttrLocale;
    if ((flags & 1) == 0) {
        deleteFile(4);
        deleteFile(5);
        deleteFile(6);
        deleteFile(7);
        deleteFile(0x10);
        deleteFile(17);
        deleteFile(18);
        deleteFile(19);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/locale", loadOV__9cFELocale);
#ifdef SKIP_ASM
/**
 * Loads the in-game string file for the current language: sets the module byte (+0x58) to kModuleInGame and adds
 * file entry 12-15, the one matching the language (+0x1, kOPTLANG_English to kOPTLANG_Spanish), with
 * cFELocale::addFile (-1, nothing, for any other language).
 */
void cFELocale::loadOV()
{
    int file = -1;
    mModule = kModuleInGame;
    switch (mLanguage) {
    case kOPTLANG_English:
        file = 0xC;
        break;
    case kOPTLANG_French:
        file = 13;
        break;
    case kOPTLANG_German:
        file = 0xE;
        break;
    case kOPTLANG_Spanish:
        file = 0xF;
        break;
    }
    addFile(file);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/locale", unloadOV__9cFELocale);
#ifdef SKIP_ASM
/**
 * Unloads the in-game string files: unless bit 0 of the locale flags (+0x3, mLocaleTest) is set, deletes file entries
 * 12-15 with cFELocale::deleteFile.
 */
void cFELocale::unloadOV()
{
    int flags = *(signed char*)&mAttrLocale;
    if ((flags & 1) == 0) {
        deleteFile(0xC);
        deleteFile(13);
        deleteFile(0xE);
        deleteFile(0xF);
    }
}
#endif

//100%
INCLUDE_ASM("util/locale", getStringByHash__9cFELocaleUi);
#ifdef SKIP_ASM
extern "C" unsigned short* getStringByHash__11cLocaleFileUi(void* file, int key);
extern "C" void sprintf2(unsigned short* dst, const char* src);

/**
 * Returns the front-end string with a given hash.
 *
 * The PC port's hook locale_text may return its own text first (pc/text.cpp: the PC wording); the PS2 has none.
 *
 * When the display mode (+0x0) is 0, searches the 20 file entries (+0x8) for loaded files whose language byte equals
 * the current language (+0x1) and returns the first cLocaleFile::getStringByHash hit. Otherwise, or when no file has it, it writes
 * str_sp (a single space) into the 16-bit buffer at +0x5A with sprintf2 and returns that buffer. Locale vtable slot
 * 4.
 *
 * @param key  the string's hash (GetHashValue32 of its id)
 * @return the string, or the buffer at +0x5A
 */
unsigned short* cFELocale::getStringByHash(unsigned int key)
{
    if (mDisplayMode == 0) {
        unsigned short* pcText;
        if (PC_HOOK_HANDLED(locale_text, mLanguage, key, &pcText)) {
            return pcText;              // the PC's wording (pc/text.cpp); never on the PS2
        }
        for (signed char i = 0; i < 20; i++) {
            signed char* localeFile = ((signed char*)mpLocaleFile[i]);
            if (localeFile != 0 && *localeFile == mLanguage) {
                unsigned short* foundString = getStringByHash__11cLocaleFileUi(localeFile, key);
                if (foundString != 0) {
                    return foundString;
                }
            }
        }
    }
    unsigned short* buf = TempString;
    sprintf2(buf, " ");
    return buf;
}
#endif

//100%
INCLUDE_ASM("util/locale", getStringByIndex__9cFELocaleUi);
#ifdef SKIP_ASM
/**
 * Returns the string at an index from the first loaded locale file that has one: calls cLocaleFile::getStringByIndex on each of
 * the 20 file entries (+0x8) and returns the first nonzero result, or 0.
 *
 * Unlike cFELocale::getStringByHash it does not check the files' language. Locale vtable slot 5.
 *
 * @param stringIndex  the string index
 * @return the string, or 0
 */
unsigned short* cFELocale::getStringByIndex(unsigned int stringIndex)
{
    signed char i;
    for (i = 0; i < 20; i++) {
        if (mpLocaleFile[i] != 0) {
            unsigned short* found = mpLocaleFile[i]->getStringByIndex(stringIndex);
            if (found != 0) {
                return found;
            }
        }
    }
    return 0;
}
#endif
