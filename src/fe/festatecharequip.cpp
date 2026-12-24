#include "common.h"
#include "vtable.h"
#include "fe/fereal.h"
#include "util/locale.h"
#include "ui/uiengine.h"
#include "render/ps2graphicsman.h"
#include "fe/feboltfilemanager.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "visualfx/fxloader.h"

//100%
INCLUDE_ASM("fe/festatecharequip", cFE_cFE);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.
extern "C" void* cFadeScreen_cFadeScreen(void* self);
extern "C" void* cSimpleCamera_cSimpleCamera(void* self);
extern "C" void* __15cFERiderManager(void* self);
extern "C" void* __18cFEBoltFileManager(void* self);

// Constructors bound to their unmangled symbols (g++ 2.95 ctors return this).
class cFEObjK1956F8_1 {
public:
    cFEObjK1956F8_1(int a) __asm__("cFXLoader_cFXLoader");
};

/**
 * Constructs the front end: its camera, rider manager, asynchronous files, UI engine and effects loader.
 *
 * The camera (mCamera), the rider manager (mRiderManager) and the bolt file manager (mBoltFileManager, built in its
 * raw storage) come first, in that order. Then the UI engine is allocated ("UIEngine", mpUI), the camera set up
 * (pi/4, 5, 5000) and an effects loader allocated ("FXLoader FE", mFXLoader).
 */
cFE::cFE()
{
    new (mBoltFileManager) cFEBoltFileManager;
    mpUI = new ("UIEngine", 0, 0) cUIEngine;
    mCamera.init(0.7853982f, 5.0f, 5000.0f, 0);
    mFXLoader = (cFXLoader*)(new ("FXLoader FE", 0, 0) cFEObjK1956F8_1(1));
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", _$_3cFE);
#ifdef SKIP_ASM
extern "C" void _$_18cFEBoltFileManager(void* p, int flags);

/**
 * Destroys the front-end module's base part.
 *
 * Deletes the UI engine when present, purges the graphics manager's textures, deletes the FX loader when present, then
 * destroys the bolt file manager (cFEBoltFileManager::~cFEBoltFileManager); the rider manager's destructor (a member),
 * the camera's inline destructor (cSimpleCamera's vtable back) and the base destructors (cFadeScreen, cAppModule)
 * follow. cRealFE's destructor calls it as its base destructor.
 */
cFE::~cFE()
{
    delete mpUI;
    GrMan->PurgeTextures();
    if (mFXLoader != 0) {
        cFXLoader__cFXLoader((int*)mFXLoader, 3);
    }
    _$_18cFEBoltFileManager(mBoltFileManager, 2);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", cFELocale_cFELocale);
#ifdef SKIP_ASM
extern "C" void memset(void* dst, int value, int size);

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
    memset(mpLocaleFile, 0, sizeof(mpLocaleFile));
}
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", _$_9cFELocale);
#ifdef SKIP_ASM
extern "C" void cFELocale_deleteAllFiles(cFELocale* self);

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
INCLUDE_ASM("fe/festatecharequip", cFELocale_deleteAllFiles);
#ifdef SKIP_ASM
/**
 * Deletes all 20 string files of the front-end locale (cFELocale_deleteFile for each index).
 */
void cFELocale::deleteAllFiles()
{
    signed char i;
    for (i = 0; i < 20; i++) {
        deleteFile(i);
    }
}
#endif

