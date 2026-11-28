#include "common.h"
#include "sound/bankmonitor.h"

//100%
INCLUDE_ASM("sound/ps2soundman", cSndPlayOpts_cSndPlayOpts);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator_new_9350(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" void SNDplaysetdef(void* desc);
extern char str_mCurrent[];
extern char str_mPosStatic[];
extern char str_mBaseVol[];
extern char str_mVolControl[];
extern char str_mPtr[];
extern char str_mViewport[];
extern char str_mVanish[];
extern char str_mRadius[];
extern char str_mDelay[];
extern char str_mExternalVol[];
extern char str_mMapToMaxVol[];
extern char str_mCloseOnEnd[];
extern char str_mTwoPlayerPan[];
extern char str_mTwoPlayerSide[];

/**
 * Constructs the sound play options: a stack of option sets for the next sound to play.
 *
 * In charge, g++ also constructs the cSoundSys virtual base (at +0x88) with @p audioMode; not in charge, it installs
 * the adjusted stack copy of the cSoundSys vtable. It allocates one array per option ("mCurrent", "mPosStatic",
 * "mBaseVol", "mVolControl", "mPtr", "mViewport", "mVanish", "mRadius", "mDelay", "mExternalVol", "mMapToMaxVol",
 * "mCloseOnEnd", "mTwoPlayerPan", "mTwoPlayerSide"). Level 0 gets the defaults (max volume 127, close on end), which
 * are copied to the current set; the depth is back at -1. mInst is a volatile member (sound/bankmonitor.h), so every
 * use reloads it.
 *
 * @param audioMode  the audio mode passed to the cSoundSys base (On Tour audioMode)
 */
cSndPlayOpts::cSndPlayOpts(int audioMode) : cSoundSys(audioMode)
{
    mInst = -1;
    mCurrent = (SNDPLAYOPTS*)operator_new_9350(0x60, str_mCurrent, 0, 0);
    mPosStatic = (int*)operator_new_9350(0x10, str_mPosStatic, 0, 0);
    mBaseVol = (int*)operator_new_9350(0x10, str_mBaseVol, 0, 0);
    mVolControl = (float**)operator_new_9350(0x10, str_mVolControl, 0, 0);
    mPtr = (void**)operator_new_9350(0x10, str_mPtr, 0, 0);
    mViewport = (int*)operator_new_9350(0x10, str_mViewport, 0, 0);
    mVanish = (float*)operator_new_9350(0x10, str_mVanish, 0, 0);
    mRadius = (float*)operator_new_9350(0x10, str_mRadius, 0, 0);
    mDelay = (cDelayOpts*)operator_new_9350(0x40, str_mDelay, 0, 0);
    mExternalVol = (int*)operator_new_9350(0x10, str_mExternalVol, 0, 0);
    mMapToMaxVol = (int*)operator_new_9350(0x10, str_mMapToMaxVol, 0, 0);
    mCloseOnEnd = (int*)operator_new_9350(0x10, str_mCloseOnEnd, 0, 0);
    mTwoPlayerPan = (int*)operator_new_9350(0x10, str_mTwoPlayerPan, 0, 0);
    mTwoPlayerSide = (int*)operator_new_9350(0x10, str_mTwoPlayerSide, 0, 0);
    mInst++;
    mCurrent[mInst] = mDefault;
    mPosition[mInst] = 0;
    mPosStatic[mInst] = 0;
    mBaseVol[mInst] = mCurrent[mInst].vol;
    mVolControl[mInst] = 0;
    mCallback[mInst] = 0;   // a null member-function pointer: g++ 2.95 clears the 8 bytes with memset
    mPtr[mInst] = 0;
    mViewport[mInst] = 0;
    mVanish[mInst] = 0;
    mRadius[mInst] = 0;
    mDelay[mInst].mCount = 0;
    mDelay[mInst].mTime = 100;
    mDelay[mInst].mFeedback = 90;
    mDelay[mInst].mLevel = 50;
    mExternalVol[mInst] = 0;
    mTwoPlayerPan[mInst] = 0;
    mTwoPlayerSide[mInst] = 0;
    mMapToMaxVol[mInst] = kSNDMaxVol;
    mCloseOnEnd[mInst] = 1;
    SNDplaysetdef(&mCurrent[mInst]);
    mDefault = mCurrent[mInst];
    mInst--;
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", _$_12cSndPlayOpts);
#ifdef SKIP_ASM
void cMemMan_free(void* p);

/**
 * Destroys a sound play-option set: frees its per-level option arrays, then its virtual base and memory if asked.
 *
 * g++ points the virtual base's vtable at cSndPlayOpts_cSoundSys_vtbl (not in charge: at the stack copy with the
 * this-delta of entry 1 adjusted), runs the body, then destroys the cSoundSys virtual base (bit 1 of its flags) and
 * frees the object (bit 0). The body frees (cMemMan_free) each non-null per-level array. The cMonitor destructor calls
 * it with flags 0.
 */
cSndPlayOpts::~cSndPlayOpts()
{
    if (mCurrent != 0) {
        cMemMan_free(mCurrent);
    }
    if (mPosStatic != 0) {
        cMemMan_free(mPosStatic);
    }
    if (mBaseVol != 0) {
        cMemMan_free(mBaseVol);
    }
    if (mVolControl != 0) {
        cMemMan_free(mVolControl);
    }
    if (mPtr != 0) cMemMan_free(mPtr);
    if (mViewport != 0) cMemMan_free(mViewport);
    if (mVanish != 0) cMemMan_free(mVanish);
    if (mRadius != 0) cMemMan_free(mRadius);
    if (mDelay != 0) cMemMan_free(mDelay);
    if (mExternalVol != 0) cMemMan_free(mExternalVol);
    if (mMapToMaxVol != 0) cMemMan_free(mMapToMaxVol);
    if (mCloseOnEnd != 0) cMemMan_free(mCloseOnEnd);
    if (mTwoPlayerPan != 0) cMemMan_free(mTwoPlayerPan);
    if (mTwoPlayerSide != 0) cMemMan_free(mTwoPlayerSide);
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", cSndPlayOpts_OPTS_Radius);
#ifdef SKIP_ASM
/**
 * Sets the current play-option level's two 3D distances; a negative second one copies the first.
 *
 * Stores @p dist at +0x6C[level] and @p vanish, or @p dist when @p vanish is negative, at +0x68[level]; the level is
 * the current one (+0x1C). The audio code passes 100 for the rider loops, 30 for landings, 300 and about 30 elsewhere,
 * always with -1 for @p vanish.
 *
 * @param dist  the first distance (+0x6C)
 * @param vanish  the second distance (+0x68); negative to use @p dist
 */
void cSndPlayOpts::OPTS_Radius(float dist, float vanish)
{
    mRadius[(int)mInst] = dist;
    if (vanish < 0.0f) {
        mVanish[(int)mInst] = dist;
        return;
    }
    mVanish[(int)mInst] = vanish;
}
#endif

