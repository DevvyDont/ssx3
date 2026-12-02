#include "common.h"
#include "vtable.h"
#include "fe/fereal.h"
#include "util/locale.h"
#include "ui/uiengine.h"
#include "render/ps2graphicsman.h"
#include "fe/feboltfilemanager.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("fe/festatecharequip", cFE_cFE);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void* cFadeScreen_cFadeScreen(void* self);
extern "C" void* cSimpleCamera_cSimpleCamera(void* self);
extern "C" void* __15cFERiderManager(void* self);
extern "C" void* __18cFEBoltFileManager(void* self);
extern void* cFE_vtbl[];
extern void* cFECamera_vtbl[];
extern char str_UIEngine[];
extern char str_FXLoader_FE[];

// Constructors bound to their unmangled symbols (g++ 2.95 ctors return this).
class cFEObjK1956F8_1 {
public:
    cFEObjK1956F8_1(int a) __asm__("cFXLoader_cFXLoader");
};

#if RETAIL_VTABLES
/**
 * Constructs the front end: its camera, rider manager, asynchronous files, UI engine and effects loader.
 *
 * Runs the base constructor cFadeScreen_cFadeScreen, stores the vtable cFE_vtbl, builds the camera at +0x10 (vtable
 * at +0xA0) and sets it up with cSimpleCamera_init (pi/4, 5, 5000), the rider manager at +0xB0 (On Tour
 * mRiderManager) and the object at +0x1A70, and allocates the UI engine ("UIEngine", +0xC) and an effects
 * loader ("FXLoader FE", +0xB5AA0). A C function: as cFE::cFE(), g++ would build the rider manager (a member with a
 * constructor) before the camera.
 *
 * @return @p self
 */
extern "C" void* cFE_cFE(cFE* self)
{
    cFadeScreen_cFadeScreen(self);
    VPTR_OF(cAppModule, self) = cFE_vtbl;
    cSimpleCamera_cSimpleCamera(&self->mCamera);
    VPTR_AT(&self->mCamera, SIMPLECAMERA_VPTR) = cFECamera_vtbl;
    __15cFERiderManager(&self->mRiderManager);
    __18cFEBoltFileManager(self->mBoltFileManager);
    self->mpUI = new (str_UIEngine, 0, 0) cUIEngine;
    self->mCamera.init(0.7853981852531433f, 5.0f, 5000.0f, 0);
    self->mFXLoader = (cFXLoader*)(new (str_FXLoader_FE, 0, 0) cFEObjK1956F8_1(1));
    return ((void*)self);
}
#else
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
    mpUI = new (str_UIEngine, 0, 0) cUIEngine;
    mCamera.init(0.7853981852531433f, 5.0f, 5000.0f, 0);
    mFXLoader = (cFXLoader*)(new (str_FXLoader_FE, 0, 0) cFEObjK1956F8_1(1));
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("fe/festatecharequip", _$_3cFE);
#ifdef SKIP_ASM
extern "C" void cGraphicsMan_PurgeTextures(void* p);
extern "C" void cFXLoader__cFXLoader(void* p, int flags);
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
    cGraphicsMan_PurgeTextures(GrMan);
    if (mFXLoader != 0) {
        cFXLoader__cFXLoader(mFXLoader, 3);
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
extern "C" void cFELocale_deleteFile(void* self, int i);

/**
 * Deletes all 20 string files of the front-end locale (cFELocale_deleteFile for each index).
 */
void cFELocale::deleteAllFiles()
{
    signed char i;
    for (i = 0; i < 20; i++) {
        cFELocale_deleteFile(this, i);
    }
}
#endif

