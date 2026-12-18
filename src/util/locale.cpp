#include "common.h"
#include "ui/uithing.h"
#include "ui/uiicon.h"
#include "ui/uitext.h"
#include "be/beinterface.h"
#include "vtable.h"
#include "sound/ssxaudio.h"
#include "fe/festateaudiooptions.h"
#include "util/locale.h"
#include "be/beintoption.h"
#include "pc_hook.h"
#include "ui/uiengine.h"
#include "main/ssxapp.h"
#include "util/localefile.h"

//100%
INCLUDE_ASM("util/locale", cFELocale_addFile);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is probably the game's overloaded operator new(size, tag, flags, align). Calling it as
// operator new gives gcc's malloc-like (REG_NOALIAS) aliasing that the target shows. On PC use a real operator new.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void cLocaleFile_loadFile(void* file, const char* name, signed char lang);
extern char str_LocaleFile[];
extern const char* gLocaleFilenames[];
extern signed char cFELocale_fileLanguageTable[];


/**
 * Loads the common string file for a language unless it is already loaded.
 *
 * For lang 0-3 this is data/locale/cmnamer, cmnfren, cmngrmn or cmnspan.loc, loaded by cLocaleFile_loadFile() into a
 * new cLocaleFile ("LocaleFile", 0x14 bytes) in mpLocaleFile[lang]. A negative lang does nothing.
 *
 * @param lang  language index (0 English, 1 French, 2 German, 3 Spanish)
 */
void cFELocale::addFile(int lang)
{
    signed char i = lang;
    if (i >= 0) {
        if (mpLocaleFile[i] == 0) {
            cLocaleFile* file = (cLocaleFile*)operator new(20, str_LocaleFile, 0, 0);
            mpLocaleFile[i] = file;
            file->mLanguage = -1;
            file->mpStringTableData = 0;
            file->mpHashTableHeader = 0;
            cLocaleFile_loadFile(file, gLocaleFilenames[i], cFELocale_fileLanguageTable[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("util/locale", cFELocale_deleteFile);
#ifdef SKIP_ASM
extern "C" void _$_11cLocaleFile(void*, int);

struct s195A50Arr {
    void* items[4];
};

/**
 * Deletes the locale file of entry @p i: when the entry (the pointer table at +0x8) is set, destroys and frees it with
 * cLocaleFile::~cLocaleFile(file, 3) and clears the entry.
 *
 * @param i  the file entry index (0 .. 19)
 */
void cFELocale::deleteFile(signed char i)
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
INCLUDE_ASM("util/locale", cFELocale_setLanguage);
#ifdef SKIP_ASM
extern "C" void cFELocale_deleteAllFiles(void* self);
extern "C" void cFELocale_loadFE(cFELocale* self);
extern "C" void cFELocale_loadOV(cFELocale* self);
extern "C" void cFELocale_addFile(cFELocale* self, int lang);

/**
 * Switches the front-end locale to another language and reloads its string files.
 *
 * Does nothing when @p lang is already the language (+0x1). Otherwise it stores it and, unless bit 0 of the locale
 * flags (+0x3, On Tour's tAttrLocale mLocaleTest) is set, deletes every file (cFELocale_deleteAllFiles), loads the
 * common file for languages 0-3 (cFELocale_addFile; -1, which loads nothing, for any other value), then the front-end
 * set (cFELocale_loadFE) when the module byte (+0x58) is kModuleFrontEnd, else the in-game set (cFELocale_loadOV).
 * Locale vtable slot 3.
 *
 * @param lang  the language index (the options' eOptionSpeechLanguage: kOPTLANG_English, French, German, Spanish)
 */
void cFELocale::setLanguage(signed char lang)
{
    if (mLanguage != lang) {
        mLanguage = lang;
        int flags = *(signed char*)&mAttrLocale;
        if ((flags & 1) == 0) {
            cFELocale_deleteAllFiles(this);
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
INCLUDE_ASM("util/locale", cFELocale_loadCommon);
#ifdef SKIP_ASM
extern "C" void cFELocale_addFile(cFELocale* self, int lang);

/**
 * Loads the string file shared by every front-end screen for the current language.
 *
 * Maps the language at +0x1 (kOPTLANG_English to kOPTLANG_Spanish) to the matching file entry (0 to 3), or -1 for
 * any other value, and passes it to cFELocale_addFile.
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
INCLUDE_ASM("util/locale", cFELocale_loadFE);
#ifdef SKIP_ASM
extern "C" void cFELocale_addFile(cFELocale* self, int lang);

/**
 * Loads the front-end string files for the current language: sets the module byte (+0x58) to kModuleFrontEnd and adds
 * file entries 4-7, 8-11 and 16-19, the one of each group that matches the language (+0x1, kOPTLANG_English to
 * kOPTLANG_Spanish) with cFELocale_addFile. Any other language adds nothing.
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
INCLUDE_ASM("util/locale", cFELocale_unloadFE);
#ifdef SKIP_ASM
extern "C" void cFELocale_deleteFile(cFELocale* self, signed char i);

/**
 * Unloads the front-end string files: unless bit 0 of the locale flags (+0x3, mLocaleTest) is set, deletes file entries
 * 4-7 and 16-19 with cFELocale_deleteFile. Entries 8-11, which cFELocale_loadFE also loads, stay loaded, and the module byte is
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
INCLUDE_ASM("util/locale", cFELocale_loadOV);
#ifdef SKIP_ASM
extern "C" void cFELocale_addFile(cFELocale* self, int lang);

/**
 * Loads the in-game string file for the current language: sets the module byte (+0x58) to kModuleInGame and adds
 * file entry 12-15, the one matching the language (+0x1, kOPTLANG_English to kOPTLANG_Spanish), with
 * cFELocale_addFile (-1, nothing, for any other language).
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
INCLUDE_ASM("util/locale", cFELocale_unloadOV);
#ifdef SKIP_ASM
extern "C" void cFELocale_deleteFile(cFELocale* self, signed char i);

/**
 * Unloads the in-game string files: unless bit 0 of the locale flags (+0x3, mLocaleTest) is set, deletes file entries
 * 12-15 with cFELocale_deleteFile.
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
INCLUDE_ASM("util/locale", cFELocale_getStringByHash);
#ifdef SKIP_ASM
extern "C" unsigned short* cLocaleFile_getStringByHash(void* file, int key);
extern "C" void sprintf2(unsigned short* dst, const char* src);
extern char str_sp[];

struct cFELocale_getStringByHash_sLocale {
    signed char useDefault;
    signed char lang;
    char pad2[6];
    signed char* files[20];
};

/**
 * Returns the front-end string with a given hash.
 *
 * The PC port's hook locale_text may return its own text first (pc/text.cpp: the PC wording); the PS2 has none.
 *
 * When the display mode (+0x0) is 0, searches the 20 file entries (+0x8) for loaded files whose language byte equals
 * the current language (+0x1) and returns the first cLocaleFile_getStringByHash hit. Otherwise, or when no file has it, it writes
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
                unsigned short* foundString = cLocaleFile_getStringByHash(localeFile, key);
                if (foundString != 0) {
                    return foundString;
                }
            }
        }
    }
    unsigned short* buf = TempString;
    sprintf2(buf, str_sp);
    return buf;
}
#endif

//100%
INCLUDE_ASM("util/locale", cFELocale_getStringByIndex);
#ifdef SKIP_ASM
/**
 * Returns the string at an index from the first loaded locale file that has one: calls cLocaleFile_getStringByIndex__FPv on each of
 * the 20 file entries (+0x8) and returns the first nonzero result, or 0.
 *
 * Unlike cFELocale_getStringByHash it does not check the files' language. Locale vtable slot 5.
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

//100%
INCLUDE_ASM("util/locale", cFEStateAudioOptions_cFEStateAudioOptions);
#ifdef SKIP_ASM
extern "C" unsigned char cFECustom_getPlayerCtrlMask(void* self, signed char a1);
extern "C" void* cUITextureBank_getElementByHashname(void* self, int id);
extern "C" int cBERewardInterface_getRadioMode(void* self, int a1, int a2);
extern "C" int cBERewardInterface_getNumSongsInPlayList(void* self, int a1, int a2);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");
int GetHashValue32(const char*) __asm__("GetHashValue32__FPc");
extern char str_checkbox[];
extern char str_empty_box[];

/**
 * Constructs the audio options state for one player.
 *
 * Clears the widget pointers, looks up the "checkbox" and "empty box" entries (cUITextureBank_getElementByHashname on the engine's
 * +0x58 table) shown in the mode boxes, and reads the player's character, the selected music mode
 * (cBERewardInterface_getRadioMode; going by the menu items' ids, probably 0 radio big, 1 request line, 2 big mountain, 3
 * playlist) and whether the playlist has any songs (on the host, a song pack's ticked song counts: pc/packmusic.cpp).
 *
 * @param engine   the UI engine
 * @param idx      player (user) number (On Tour userNum)
 * @param inStore  nonzero when opened from the store (+0x74)
 */
cFEStateAudioOptions::cFEStateAudioOptions(cUIEngine* engine, signed char idx, int inStore) : cFEState(engine)
{
    mHashName = 0x10;
    mUserNum = idx;
    void* feCustom = (void*)mpEngine->mpCustom;
    if (feCustom != 0) {
        mCtrlBits = cFECustom_getPlayerCtrlMask(feCustom, idx);
    }
    mpHelpText = 0;
    mpEditRequestOption = 0;
    mpRequestLineOption = 0;
    mpPlaylistOption = 0;
    for (int i = 3; i >= 0; i--) {
        ((int*)(&mpChecks[0]))[i] = 0;
    }
    mInStore = inStore;
    cUIEngine* engineObj = mpEngine;
    int hash = GetHashValue32(str_checkbox);
    mpCheckBox = (cTextureElement*)cUITextureBank_getElementByHashname(&engineObj->mTextureBank, hash);
    cUIEngine* engineObj2 = mpEngine;
    int emptyBoxHash = GetHashValue32(str_empty_box);
    mpEmptyBox = (cTextureElement*)cUITextureBank_getElementByHashname(&engineObj2->mTextureBank, emptyBoxHash);
    mCharID = cBENewPlayerInterface_getPlayerCharID(cBE_getInterface_Fv(cBE_getBE(), 1), mUserNum);
    void* ri = cBE_getInterface_Fv(cBE_getBE(), 13);
    mRadioMode = cBERewardInterface_getRadioMode(ri, mUserNum, mCharID);
    mCreatedRequestList = cBERewardInterface_getNumSongsInPlayList(ri, mUserNum, mCharID) > 0;
    PC_HOOK(music_playlist_created, &mCreatedRequestList); // PC: the packs' ticked songs count (pc/packmusic.cpp)
}
#endif

//100%
INCLUDE_ASM("util/locale", cFEStateAudioOptions_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char*) __asm__("GetHashValue32__FPc");
extern char str_hud[];
extern char str_142audio_pda[];
extern char str_140audio[];
extern "C" cUIState* cUIStateStack_findState(void* list, int hash);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void cUIScreen_playFrame(void* screen, int a1, int a2);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_SetFrontEndMusicMode(void* self, int a1);

/**
 * Opens the audio options screen: the PDA version ("142audio_pda") in game, otherwise "140audio".
 *
 * In game it tells the "hud" state handleEvent(3, 0); in the front end it calls
 * cSSXAudio_SetFrontEndMusicMode(cAudioInterface_bxAudio(), 4).
 * The new screen is kept at +0x40 and starts at frame 0.
 */
void cFEStateAudioOptions::onCreateScreen()
{
    char* name;
    if ((void*)SSXApp->Game != 0) {
        name = str_142audio_pda;
        cUIState* obj = cUIStateStack_findState(&mpEngine->mStateStack, GetHashValue32(str_hud));
        if (obj != 0) {
            obj->handleEvent(3, 0);
        }
    } else {
        name = str_140audio;
        cSSXAudio_SetFrontEndMusicMode(cAudioInterface_bxAudio(), 4);
    }
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(name), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("util/locale", cFEStateAudioOptions_onDestroyScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char*) __asm__("GetHashValue32__FPc");
extern char str_hud[];

extern "C" cUIState* cUIStateStack_findState(void* list, int hash);

/**
 * Closes the audio options screen; in game it first tells the "hud" state handleEvent(4, 0).
 */
void cFEStateAudioOptions::onDestroyScreen()
{
    if ((void*)SSXApp->Game != 0) {
        cUIState* obj = cUIStateStack_findState(&mpEngine->mStateStack,
                GetHashValue32(str_hud));
        if (obj != 0) {
            obj->handleEvent(4, 0);
        }
    }
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("util/locale", cFEStateAudioOptions_onGainTransition);
#ifdef SKIP_ASM
/**
 * On the first transition with an empty playlist, hides the options that need songs.
 *
 * Hides "request line", "playlist", the "2box" and "3box" ticks and, unless opened from the store, "edit
 * req".
 *
 * @param bFirstTime  nonzero on the state's first transition
 * @return always 0
 */
bool cFEStateAudioOptions::onGainTransition(int bFirstTime)
{
    if (bFirstTime != 0 && mCreatedRequestList == 0) {
        mpRequestLineOption->setVisible(0);
        mpPlaylistOption->setVisible(0);
        mpChecks[1]->setVisible(0);
        mpChecks[3]->setVisible(0);
        if (mInStore == 0) {
            mpEditRequestOption->setVisible(0);
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("util/locale", cFEStateAudioOptions_onGainFocus);
#ifdef SKIP_ASM
extern tARGB gDisableColour;

/**
 * When the playlist is empty, shows the song options but greyed out and disabled.
 *
 * "request line", "playlist" and (unless in the store) "edit req" are made visible, switched to the disabled
 * colour and disabled; the "2box" and "3box" ticks are made visible and coloured with gDisableColour. Then
 * runs cFEState_onGainFocus().
 *
 * @param pPrevState  the state that had focus before (On Tour cUIState*)
 */
void cFEStateAudioOptions::onGainFocus(cUIState* pPrevState)
{
    if (mCreatedRequestList == 0) {
        mpRequestLineOption->setVisible(1);
        mpChecks[1]->setVisible(1);
        mpEditRequestOption->setVisible(1);
        mpPlaylistOption->setVisible(1);
        mpChecks[3]->setVisible(1);
        mpRequestLineOption->setUseDisabledColour(1);
        mpRequestLineOption->setEnabled(0);
        mpChecks[1]->setColour(gDisableColour);
        mpPlaylistOption->setUseDisabledColour(1);
        mpPlaylistOption->setEnabled(0);
        mpChecks[3]->setColour(gDisableColour);
        if (mInStore == 0) {
            mpEditRequestOption->setUseDisabledColour(1);
            mpEditRequestOption->setEnabled(0);
        }
    }
    cFEState::onGainFocus(pPrevState);
}
#endif

