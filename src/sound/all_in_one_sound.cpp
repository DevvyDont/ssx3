#include "common.h"
#include "bx/math3d.h"
#include "intersect/bxnash.h"
#include "sound/ssxaudio.h"
#include "sound/bankmanager.h"
#include "main/game.h"
#include "sound/icepick/worldsound.h"
#include "ai/rider.h"
#include "object/instancenode.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "sound/asyncsys.h"
#include "replay/frameptr.h"
#include "sound/bankmonitor.h"
#include "sound/crowdsys.h"
#include "sound/banksys.h"
#include "worldpainter/worldpainterquery.h"
#include "sound/speechsys.h"
#include "sound/musicsys.h"
#include "sound/songinstance.h"    // cMusicSys::MUSIC_SetDelay calls cSongInstance::ApplyDelay
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "placementnew.h"
#include "ealib/snd.h"

//100%
INCLUDE_ASM("sound/all_in_one_sound", func_002B83B8);
#ifdef SKIP_ASM
/**
 * Returns self; no other effect.
 *
 * Declared variadic; no caller found.
 *
 * @return self
 */
extern "C" void* func_002B83B8(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", nash_privy_QueryHelper_help1);
#ifdef SKIP_ASM
extern "C" void octreeNode_collectType5Items_2(void* node, void* list) __asm__("octreeNode_collectType5Items");

union sFloatBits83F8 {
    int i;
    float f;
};

// How a position relates to an octree cell, Classify83F8's result (names ours): nash_privy_QueryHelper_help1 sends a cell's items to
// the inside list for kOctInside and to the crossing list for kOctCrossing; Classify83F8 never reports kOctInside.
enum eOctOverlap83F8 { kOctInside = 0, kOctOutside = 1, kOctCrossing = 2 };

static inline int Classify83F8(const t4Vector* v, const nash_CellKey* key)
{
    sFloatBits83F8 u;
    u.i = (key->level + 0x7F) << 23;
    float size = u.f;
    if (v->x < ((float)key->x - 0.2f) * size)
        return kOctOutside;
    if (((float)(key->x + 1) + 0.2f) * size < v->x)
        return kOctOutside;
    if (v->y < ((float)key->y - 0.2f) * size)
        return kOctOutside;
    if (((float)(key->y + 1) + 0.2f) * size < v->y)
        return kOctOutside;
    if (v->z < ((float)key->z - 0.2f) * size)
        return kOctOutside;
    if (((float)(key->z + 1) + 0.2f) * size < v->z)
        return kOctOutside;
    return kOctCrossing;
}

/**
 * Recursively collects the octree's audio items (kSNT_AudioVolume) near a position into the crossing or inside list.
 *
 * A node whose cell (key, grown by 0.2 cells) contains the position adds its kSNT_AudioVolume items to *partial and
 * recurses into its children down to level 11; otherwise nothing. Quirk: the cell test only returns 1 or 2, so the
 * inside branch (all items to *inside via octreeNode_collectType5Items) is never taken. Called by cAudioOverlapList_update for each
 * root.
 *
 * @param partial  the callback (overlap list) for crossing cells (On Tour oncross)
 * @param inside  the callback (overlap list) for cells fully inside (On Tour oninside)
 * @param pos  the point test: the position
 * @param node  the octree cell
 * @param key  its cell key (level, x, y, z)
 */
void nash_privy_QueryHelper::help1(AudioOverlapCallback* partial, AudioOverlapCallback* inside,
                                   PointProximityTest* pos, nash_Cell* node, nash_CellKey* key)
{
    int overlap = Classify83F8(pos->position, key);
    if (overlap == kOctInside)
    {
        for (nash_Node* item = node->nodesinside[2].head; item != 0; item = item->next)
        {
            if (((cTypedSpaceNode*)item)->type == kSNT_AudioVolume)
            {
                cAudioOverlapList* list = inside->overlaplist;
                list->overlaps[list->numoverlaps++] = (tInstanceAudio*)item;
            }
        }
        if (node->children[0][0][0]) octreeNode_collectType5Items_2(node->children[0][0][0], inside);
        if (node->children[0][0][1]) octreeNode_collectType5Items_2(node->children[0][0][1], inside);
        if (node->children[0][1][0]) octreeNode_collectType5Items_2(node->children[0][1][0], inside);
        if (node->children[0][1][1]) octreeNode_collectType5Items_2(node->children[0][1][1], inside);
        if (node->children[1][0][0]) octreeNode_collectType5Items_2(node->children[1][0][0], inside);
        if (node->children[1][0][1]) octreeNode_collectType5Items_2(node->children[1][0][1], inside);
        if (node->children[1][1][0]) octreeNode_collectType5Items_2(node->children[1][1][0], inside);
        if (node->children[1][1][1]) octreeNode_collectType5Items_2(node->children[1][1][1], inside);
    }
    else if (overlap == kOctCrossing)
    {
        for (nash_Node* item = node->nodesinside[2].head; item != 0; item = item->next)
        {
            if (((cTypedSpaceNode*)item)->type == kSNT_AudioVolume)
            {
                cAudioOverlapList* list = partial->overlaplist;
                list->overlaps[list->numoverlaps++] = (tInstanceAudio*)item;
            }
        }
        if (key->level == nash_CellKey::kLeafLevel)
            return;
        nash_CellKey k;
        k.level = key->level - 1;
        k.x = key->x * 2;
        k.y = key->y * 2;
        k.z = key->z * 2;
        if (node->children[0][0][0]) help1(partial, inside, pos, node->children[0][0][0], &k);
        k.x++;
        if (node->children[1][0][0]) help1(partial, inside, pos, node->children[1][0][0], &k);
        k.y++;
        if (node->children[1][1][0]) help1(partial, inside, pos, node->children[1][1][0], &k);
        k.x--;
        if (node->children[0][1][0]) help1(partial, inside, pos, node->children[0][1][0], &k);
        k.z++;
        if (node->children[0][1][1]) help1(partial, inside, pos, node->children[0][1][1], &k);
        k.x++;
        if (node->children[1][1][1]) help1(partial, inside, pos, node->children[1][1][1], &k);
        k.y--;
        if (node->children[1][0][1]) help1(partial, inside, pos, node->children[1][0][1], &k);
        k.x--;
        if (node->children[0][0][1]) help1(partial, inside, pos, node->children[0][0][1], &k);
    }
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", __sti__all_in_one_sound_cpp);
#ifdef SKIP_ASM
struct sPair_8818 {
    int a;
    int b;
};

CFM_SAV_DECLARE(sound)
extern sPair_8818 kNullNameField_sound;
WPR_DECLARE(sound)

static inline void Pair_8818(sPair_8818* p)
{
    p->b = 0;
    p->a = 0;
}

extern "C" void __sti__all_in_one_sound_cpp_impl(int init, int prio) __asm__("__sti__all_in_one_sound_cpp");

/**
 * Static initializer of the unit: fills the colour tables cfm_sav_* and the 14 colour keys kWPR_*
 *
 * Runs only for (1, DEFAULT_INIT_PRIORITY): sets the float colour tables, clears kNullNameField_sound and gives each
 * key kWPR_* + 8k index and id k (0..13). Listed in the global constructor table.
 *
 * @param init  nonzero to initialise
 * @param prio  the initialisation priority (acts on DEFAULT_INIT_PRIORITY, 65535)
 */
extern "C" void __sti__all_in_one_sound_cpp_impl(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY && init) {
        CFM_SAV_CONSTRUCT(sound);
        Pair_8818(&kNullNameField_sound);
        WPR_CONSTRUCT(sound);
    }
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", bxLogPrint);
#ifdef SKIP_ASM
/**
 * Discards a formatted log message: the body is empty in this build.
 *
 * @param fmt  printf-style format string (ignored, as are the variable arguments)
 */
extern "C" void bxLogPrint(const char *fmt, ...) {
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSoundSys_GetSoundManager);
#ifdef SKIP_ASM
/**
 * Returns a cSoundSys's sound manager (pManager, its first word).
 *
 * @return pManager
 */
cSoundManager* cSoundSys::GetSoundManager()
{
    return pManager;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Instance);
#ifdef SKIP_ASM
/**
 * Returns mInst, the play-option stack's current level (read as volatile).
 *
 * @return mInst
 */
int cSndPlayOpts::OPTS_Instance()
{
    return mInst;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Current);
#ifdef SKIP_ASM
/**
 * Returns the current level's SNDPLAYOPTS record, &mCurrent[mInst].
 *
 * @return the current level's play options
 */
SNDPLAYOPTS* cSndPlayOpts::OPTS_Current()
{
    return &mCurrent[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetPos);
#ifdef SKIP_ASM
/**
 * Returns mPosition[mInst], the current level's sound position.
 *
 * @return the position vector pointer, or 0
 */
const t4Vector* cSndPlayOpts::OPTS_GetPos()
{
    return mPosition[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetStaticPos);
#ifdef SKIP_ASM
/**
 * Returns mPosStatic[mInst], the current level's static-position flag.
 *
 * @return nonzero when the position is static
 */
int cSndPlayOpts::OPTS_GetStaticPos()
{
    return mPosStatic[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetVol);
#ifdef SKIP_ASM
/**
 * Returns mBaseVol[mInst], the current level's unclamped base volume.
 *
 * @return the base volume
 */
int cSndPlayOpts::OPTS_GetVol()
{
    return mBaseVol[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetVolControl);
#ifdef SKIP_ASM
/**
 * Returns mVolControl[mInst], the current level's volume-control float pointer.
 *
 * @return the volume control, or 0
 */
float* cSndPlayOpts::OPTS_GetVolControl()
{
    return mVolControl[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetCallback);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns mCallback[mInst], the current level's sound callback (an 8-byte cController member-function pointer).
 *
 * @param opts  the play options
 * @return the callback
 */
// cSndPlayOpts::OPTS_GetCallback (prototype name)
tSndCallback cSndPlayOpts::OPTS_GetCallback()
{
    return mCallback[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetAzimuth);
#ifdef SKIP_ASM
/**
 * Returns the current level's azimuth, mCurrent[mInst].azimuth.
 *
 * @return the azimuth
 */
unsigned short cSndPlayOpts::OPTS_GetAzimuth()
{
    return mCurrent[mInst].azimuth;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetElevation);
#ifdef SKIP_ASM
/**
 * Returns the current level's elevation, mCurrent[mInst].elevation.
 *
 * @return the elevation
 */
short cSndPlayOpts::OPTS_GetElevation()
{
    return mCurrent[mInst].elevation;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetDelay);
#ifdef SKIP_ASM
/**
 * Returns the current level's delay settings, &mDelay[mInst].
 *
 * @return the cDelayOpts record
 */
cDelayOpts* cSndPlayOpts::OPTS_GetDelay()
{
    return &mDelay[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetPtr);
#ifdef SKIP_ASM
/**
 * Returns mPtr[mInst], the current level's user pointer.
 *
 * @return the user pointer
 */
void* cSndPlayOpts::OPTS_GetPtr()
{
    return mPtr[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetViewport);
#ifdef SKIP_ASM
/**
 * Returns mViewport[mInst], the current level's viewport.
 *
 * @return the viewport
 */
int cSndPlayOpts::OPTS_GetViewport()
{
    return mViewport[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetVanish);
#ifdef SKIP_ASM
/**
 * Returns mVanish[mInst], the current level's vanish distance.
 *
 * @return the vanish distance
 */
float cSndPlayOpts::OPTS_GetVanish()
{
    return mVanish[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetRadius);
#ifdef SKIP_ASM
/**
 * Returns mRadius[mInst], the current level's radius.
 *
 * @return the radius
 */
float cSndPlayOpts::OPTS_GetRadius()
{
    return mRadius[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetExternalVol);
#ifdef SKIP_ASM
/**
 * Returns mExternalVol[mInst], the current level's external-volume flag.
 *
 * @return the flag
 */
int cSndPlayOpts::OPTS_GetExternalVol()
{
    return mExternalVol[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetMapToMaxVol);
#ifdef SKIP_ASM
/**
 * Returns mMapToMaxVol[mInst], the current level's map-to-max-volume value.
 *
 * @return the value
 */
int cSndPlayOpts::OPTS_GetMapToMaxVol()
{
    return mMapToMaxVol[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetCloseOnEnd);
#ifdef SKIP_ASM
/**
 * Returns mCloseOnEnd[mInst], the current level's close-on-end flag.
 *
 * @return the flag
 */
int cSndPlayOpts::OPTS_GetCloseOnEnd()
{
    return mCloseOnEnd[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetTwoPlayerPan);
#ifdef SKIP_ASM
/**
 * Returns mTwoPlayerPan[mInst], the current level's two-player pan flag.
 *
 * @return the flag
 */
int cSndPlayOpts::OPTS_GetTwoPlayerPan()
{
    return mTwoPlayerPan[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetTwoPlayerSide);
#ifdef SKIP_ASM
/**
 * Returns mTwoPlayerSide[mInst], the current level's two-player side.
 *
 * @return the side
 */
int cSndPlayOpts::OPTS_GetTwoPlayerSide()
{
    return mTwoPlayerSide[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_LibDefault);
#ifdef SKIP_ASM
/**
 * Fills the current level's SNDPLAYOPTS (mCurrent[mInst]) with the audio library's defaults via SNDplaysetdef.
 *
 */
void cSndPlayOpts::OPTS_LibDefault()
{
    SNDplaysetdef((struct SNDPLAYOPTS*)(&mCurrent[mInst]));
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_SetDefault);
#ifdef SKIP_ASM
/**
 * Copies the current level's SNDPLAYOPTS (mCurrent[mInst]) into mDefault, the record each push starts from.
 */
void cSndPlayOpts::OPTS_SetDefault()
{
    mDefault = mCurrent[mInst];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Reset);
#ifdef SKIP_ASM
/**
 * Resets the current play-option level (mInst) to the defaults.
 *
 * mCurrent[mInst] gets mDefault and mBaseVol[mInst] its volume; mPosition, mPosStatic, mVolControl, mCallback,
 * mPtr, mViewport, mVanish, mRadius, mExternalVol, mTwoPlayerPan and mTwoPlayerSide are cleared; mDelay[mInst] becomes
 * time 100, count 0, feedback 90, level 50; mMapToMaxVol becomes 127 and mCloseOnEnd 1.
 *
 */
void cSndPlayOpts::OPTS_Reset()
{
    mCurrent[mInst] = mDefault;
    mPosition[mInst] = 0;
    mPosStatic[mInst] = 0;
    mBaseVol[mInst] = mCurrent[mInst].vol;
    mVolControl[mInst] = 0;
    // a null member-function pointer: g++ 2.95 clears the 8 bytes with memset(&mCallback[mInst], 0, 8)
    mCallback[mInst] = 0;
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
    mMapToMaxVol[mInst] = 127;
    mCloseOnEnd[mInst] = 1;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Open);
#ifdef SKIP_ASM
/**
 * Pushes a new play-option level: increments mInst, then resets that level as cSndPlayOpts_OPTS_Reset does.
 *
 * mCurrent[mInst] gets mDefault and mBaseVol[mInst] its volume; mPosition, mPosStatic, mVolControl, mCallback,
 * mPtr, mViewport, mVanish, mRadius, mExternalVol, mTwoPlayerPan and mTwoPlayerSide are cleared; mDelay[mInst] becomes
 * time 100, count 0, feedback 90, level 50; mMapToMaxVol becomes 127 and mCloseOnEnd 1.
 *
 * There is no check against the four levels the arrays hold.
 *
 */
void cSndPlayOpts::OPTS_Open()
{
    mInst++;
    mCurrent[mInst] = mDefault;
    mPosition[mInst] = 0;
    mPosStatic[mInst] = 0;
    mBaseVol[mInst] = mCurrent[mInst].vol;
    mVolControl[mInst] = 0;
    // a null member-function pointer: g++ 2.95 clears the 8 bytes with memset(&mCallback[mInst], 0, 8)
    mCallback[mInst] = 0;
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
    mMapToMaxVol[mInst] = 127;
    mCloseOnEnd[mInst] = 1;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Close);
#ifdef SKIP_ASM
/**
 * Pops the current play-option level: decrements mInst (no check against 0).
 *
 */
void cSndPlayOpts::OPTS_Close()
{
    mInst = mInst - 1;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Key);
#ifdef SKIP_ASM
/**
 * Sets the current level's key number, mCurrent[mInst].keynum, to @p value.
 *
 * @param value  the key number
 */
void cSndPlayOpts::OPTS_Key(signed char value)
{
    mCurrent[mInst].keynum = value;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Velocity);
#ifdef SKIP_ASM
/**
 * Sets the current level's velocity, mCurrent[mInst].velocity, to @p value.
 *
 * @param value  the velocity
 */
void cSndPlayOpts::OPTS_Velocity(signed char value)
{
    mCurrent[mInst].velocity = value;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Vol);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#define MIN_9810(a,b) ((a) < (b) ? (a) : (b))
#define MAX_9810(a,b) ((a) < (b) ? (b) : (a))
/**
 * Sets the current level's volume: mBaseVol[mInst] = @p vol and mCurrent[mInst].vol = @p vol clamped to 0..127.
 *
 * @param vol   the volume
 */
void cSndPlayOpts::OPTS_Vol(int vol)
{
    mBaseVol[mInst] = vol;
    mCurrent[mInst].vol = MAX_9810(MIN_9810(mBaseVol[mInst], 127), 0);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_ScaleVol);
#ifdef SKIP_ASM
#define MIN_98A8(a, b) ((a) < (b) ? (a) : (b))
#define MAX_98A8(a, b) ((a) >= (b) ? (a) : (b))

/**
 * Scales the current level's volume by a float factor.
 *
 * mBaseVol[mInst] becomes mBaseVol[mInst] * @p f clamped to 0..127 (truncated to int), and mCurrent[mInst].vol takes
 * that value.
 *
 * @param scale  the scale factor
 */
void cSndPlayOpts::OPTS_ScaleVol(float scale)
{
    mBaseVol[mInst] = (int)MAX_98A8(MIN_98A8(mBaseVol[mInst] * scale, 127.0f), 0.0f);
    mCurrent[mInst].vol = MAX_98A8(MIN_98A8(mBaseVol[mInst], 127), 0);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_ScaleVol1);
#ifdef SKIP_ASM
#define MIN_99E8(a, b) ((a) < (b) ? (a) : (b))
#define MAX_99E8(a, b) ((a) >= (b) ? (a) : (b))

/**
 * Scales the current level's volume by @p n / 127.
 *
 * mBaseVol[mInst] becomes mBaseVol[mInst] * @p n / 127 (integer division) clamped to 0..127, and mCurrent[mInst].vol
 * takes that value.
 *
 * @param n     the scale, 127 for unchanged
 */
void cSndPlayOpts::OPTS_ScaleVol1(int n)
{
    mBaseVol[mInst] = MAX_99E8(MIN_99E8(mBaseVol[mInst] * n / 127, 127), 0);
    mCurrent[mInst].vol = MAX_99E8(MIN_99E8(mBaseVol[mInst], 127), 0);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Bend);
#ifdef SKIP_ASM
/**
 * Sets the current level's pitch bend, mCurrent[mInst].bend, to @p value.
 *
 * @param value  the bend
 */
void cSndPlayOpts::OPTS_Bend(signed char value)
{
    mCurrent[mInst].bend = value;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_PitchMult);
#ifdef SKIP_ASM
/**
 * Sets the current level's pitch multiplier, mCurrent[mInst].pitchmult, to @p value.
 *
 * @param value  the pitch multiplier
 */
void cSndPlayOpts::OPTS_PitchMult(unsigned short value)
{
    mCurrent[mInst].pitchmult = value;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_DelayCount);
#ifdef SKIP_ASM
/**
 * Sets the current level's delay count, mDelay[mInst].mCount, to @p value.
 *
 * @param value  the new count
 */
void cSndPlayOpts::OPTS_DelayCount(int value)
{
    mDelay[mInst].mCount = value;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_DelayTime);
#ifdef SKIP_ASM
/**
 * Sets the current level's delay time, mDelay[mInst].mTime, to @p value.
 *
 * @param value  the new time
 */
void cSndPlayOpts::OPTS_DelayTime(int value)
{
    mDelay[mInst].mTime = value;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_DelayFeedback);
#ifdef SKIP_ASM
/**
 * Sets the current level's delay feedback, mDelay[mInst].mFeedback, to @p value.
 *
 * @param value  the new feedback
 */
void cSndPlayOpts::OPTS_DelayFeedback(int value)
{
    mDelay[mInst].mFeedback = value;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_DelayLevel);
#ifdef SKIP_ASM
/**
 * Sets the current level's delay level, mDelay[mInst].mLevel, to @p value.
 *
 * @param value  the new level
 */
void cSndPlayOpts::OPTS_DelayLevel(int value)
{
    mDelay[mInst].mLevel = value;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Azimuth);
#ifdef SKIP_ASM
/**
 * Sets the current level's azimuth, mCurrent[mInst].azimuth, to @p value.
 *
 * @param value  the azimuth
 */
void cSndPlayOpts::OPTS_Azimuth(unsigned short value)
{
    mCurrent[mInst].azimuth = value;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Elevation);
#ifdef SKIP_ASM
/**
 * Sets the current level's elevation, mCurrent[mInst].elevation, to @p value.
 *
 * @param value  the elevation
 */
void cSndPlayOpts::OPTS_Elevation(short value)
{
    mCurrent[mInst].elevation = value;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Position);
#ifdef SKIP_ASM
/**
 * Sets the current level's sound position, mPosition[mInst], to @p position.
 *
 * @param position  the position vector pointer (kept, not copied)
 */
void cSndPlayOpts::OPTS_Position(const t4Vector* position)
{
    mPosition[mInst] = position;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_StaticPos);
#ifdef SKIP_ASM
/**
 * Marks the current level's position as static: sets mPosStatic[mInst] to 1.
 *
 */
void cSndPlayOpts::OPTS_StaticPos()
{
    int *base = mPosStatic;
    base[mInst] = 1;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Viewport);
#ifdef SKIP_ASM
/**
 * Sets the current level's viewport, mViewport[mInst], to @p viewport.
 *
 * @param viewport  the viewport
 */
void cSndPlayOpts::OPTS_Viewport(int viewport)
{
    mViewport[mInst] = viewport;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_LowPassCutOffFrequency);
#ifdef SKIP_ASM
/**
 * Sets the current level's low-pass cutoff, mCurrent[mInst].lowpasscutoff, to @p value clamped to 0..0xFFFF.
 *
 * @param value  the cutoff frequency
 */
void cSndPlayOpts::OPTS_LowPassCutOffFrequency(int value)
{
    int clamped = (value <= 0xFFFF) ? value : 0xFFFF;
    mCurrent[mInst].lowpasscutoff = (clamped <= -1) ? 0 : clamped;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Ptr);
#ifdef SKIP_ASM
/**
 * Sets the current level's user pointer, mPtr[mInst], to @p userPtr.
 *
 * @param userPtr  the user pointer
 */
void cSndPlayOpts::OPTS_Ptr(void* userPtr)
{
    mPtr[mInst] = userPtr;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_VolControl);
#ifdef SKIP_ASM
/**
 * Sets the current level's volume control, mVolControl[mInst], to @p volControl.
 *
 * @param volControl  the float the sound's volume follows (a float pointer), or 0
 */
void cSndPlayOpts::OPTS_VolControl(float* volControl)
{
    mVolControl[mInst] = volControl;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Callback);
#ifdef SKIP_ASM
/**
 * Sets the current level's sound callback, mCallback[mInst], to @p callback (an 8-byte member-function pointer).
 *
 * @param callback  the cController member-function pointer
 */
void cSndPlayOpts::OPTS_Callback(tSndCallback callback)
{
    mCallback[mInst] = callback;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_ExternalVol);
#ifdef SKIP_ASM
/**
 * Sets the current level's external-volume flag, mExternalVol[mInst], to @p externalVol.
 *
 * @param externalVol  the flag
 */
void cSndPlayOpts::OPTS_ExternalVol(bool externalVol)
{
    mExternalVol[mInst] = externalVol;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_MapToMaxVol);
#ifdef SKIP_ASM
/**
 * Sets the current level's map-to-max-volume value, mMapToMaxVol[mInst], to @p mapToMaxVol.
 *
 * @param mapToMaxVol  the value (cSndPlayOpts_OPTS_Reset resets it to 127)
 */
void cSndPlayOpts::OPTS_MapToMaxVol(int mapToMaxVol)
{
    mMapToMaxVol[mInst] = mapToMaxVol;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_CloseOnEnd);
#ifdef SKIP_ASM
/**
 * Sets the current level's close-on-end flag, mCloseOnEnd[mInst], to @p closeOnEnd.
 *
 * @param closeOnEnd  the flag (cSndPlayOpts_OPTS_Reset resets it to 1)
 */
void cSndPlayOpts::OPTS_CloseOnEnd(bool closeOnEnd)
{
    int *base = mCloseOnEnd;
    base[mInst] = closeOnEnd;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_TwoPlayerPan);
#ifdef SKIP_ASM
/**
 * Sets the current level's two-player pan flag, mTwoPlayerPan[mInst], to @p twoPlayerPan.
 *
 * @param twoPlayerPan  the flag
 */
void cSndPlayOpts::OPTS_TwoPlayerPan(bool twoPlayerPan)
{
    int *base = mTwoPlayerPan;
    base[mInst] = twoPlayerPan;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_TwoPlayerSide);
#ifdef SKIP_ASM
/**
 * Sets the current level's two-player side, mTwoPlayerSide[mInst], to @p twoPlayerSide.
 *
 * @param twoPlayerSide  the side
 */
void cSndPlayOpts::OPTS_TwoPlayerSide(int twoPlayerSide)
{
    int *base = mTwoPlayerSide;
    base[mInst] = twoPlayerSide;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMonitor_MONITOR_Pause);
#ifdef SKIP_ASM
/**
 * Pauses the monitor: sets mPaused to 1.
 *
 */
void cMonitor::MONITOR_Pause()
{
    mPaused = 1;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMonitor_MONITOR_Resume);
#ifdef SKIP_ASM
/**
 * Resumes the monitor: clears mPaused.
 *
 */
void cMonitor::MONITOR_Resume()
{
    mPaused = 0;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMonitor_MONITOR_Paused);
#ifdef SKIP_ASM
/**
 * Returns the monitor's mPaused flag.
 *
 * @return mPaused
 */
int cMonitor::MONITOR_Paused()
{
    return (mPaused);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMonitor_MONITOR_Counter);
#ifdef SKIP_ASM
/**
 * Returns the monitor's tick counter, mCounter (read as volatile).
 *
 * @param monitor  the cMonitor
 * @return mCounter
 */
// From peak3project's fork (github.com/peak3project/ssx3).
// volatile keeps the load out of the jr delay slot, as in the target.
int cMonitor::MONITOR_Counter()
{
    return (mCounter);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMonitor_MONITOR_Delta);
#ifdef SKIP_ASM
/**
 * Returns the monitor ticks since the last call, in hundredths: (mCounter - mLastCounter) * 0.01.
 *
 * Stores mCounter in mLastCounter for the next call.
 *
 * @return the elapsed ticks times 0.01
 */
float cMonitor::MONITOR_Delta()
{
    int temp_2;
    int temp_3;

    temp_2 = (mCounter);
    temp_3 = ((int)mLastCounter);
    mLastCounter = temp_2;
    return (float) (temp_2 - temp_3) * 0.01f;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_GetInstance);
#ifdef SKIP_ASM
/**
 * Returns monitored sound @p instance's record, &mBankMonitorInstance[instance] (0xC0 bytes each).
 *
 * @param instance  the instance index (64 records)
 * @return the cBankMonitorInstance
 */
cBankMonitorInstance* cBankMonitor::BANKMONITOR_GetInstance(int instance)
{
    return &mBankMonitorInstance[instance];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_Paused);
#ifdef SKIP_ASM
/**
 * Returns the bank monitor's pause flag, mBankMonitorPaused.
 *
 * @return mBankMonitorPaused
 */
int cBankMonitor::BANKMONITOR_Paused()
{
    return (mBankMonitorPaused);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_SetDoppler);
#ifdef SKIP_ASM
/**
 * Sets the bank monitor's Doppler switch, mDopplerEnable, to @p enable.
 *
 * @param enable  nonzero to enable Doppler
 */
void cBankMonitor::BANKMONITOR_SetDoppler(bool enable)
{
    mDopplerEnable = enable;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_SetPositional);
#ifdef SKIP_ASM
/**
 * Sets the bank monitor's positional switch, mPositionalEnable, to @p enable.
 *
 * @param enable  nonzero to enable positional sound
 */
void cBankMonitor::BANKMONITOR_SetPositional(bool enable)
{
    mPositionalEnable = enable;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_DopplerEnabled);
#ifdef SKIP_ASM
/**
 * Returns the bank monitor's Doppler switch, mDopplerEnable.
 *
 * @return mDopplerEnable
 */
int cBankMonitor::BANKMONITOR_DopplerEnabled()
{
    return (mDopplerEnable);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_PositionalEnabled);
#ifdef SKIP_ASM
/**
 * Returns the bank monitor's positional switch, mPositionalEnable.
 *
 * @return mPositionalEnable
 */
int cBankMonitor::BANKMONITOR_PositionalEnabled()
{
    return (mPositionalEnable);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cAsyncSys_ASYNCSYS_Busy);
#ifdef SKIP_ASM
/**
 * Returns the async loader's busy flag (+0x4, On Tour cAsyncSys::mBusy).
 *
 * @return nonzero while a load is in progress
 */
int cAsyncSys::ASYNCSYS_Busy()
{
    return (mBusy);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cAsyncSys_ASYNCSYS_GetCurrOperationUserHandle);
#ifdef SKIP_ASM
/**
 * Returns the user handle of the async loader's current operation, or -1.
 *
 * -1 when the loader is not busy (+0x4) or its user-handle queue (On Tour mUserHandle, a circular buffer at +0x18C)
 * is empty (its +0x8 and +0xC indices equal); otherwise the queue's array entry at its +0xC index.
 *
 * @return the user handle, or -1
 */
int cAsyncSys::ASYNCSYS_GetCurrOperationUserHandle()
{
    int userHandle;
    if (mBusy != 0) {
        cCircBuffer *handleQueue = ((&mUserHandle));
        if (mUserHandle.Head == mUserHandle.Tail) userHandle = -1;
        else userHandle = handleQueue->Array[handleQueue->Tail];
    } else userHandle = -1;
    return userHandle;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cAsyncSys_ASYNCSYS_CancelCurrent);
#ifdef SKIP_ASM
/**
 * Cancels the async loader's current operation: cAsyncSys_DoCancel(@p asyncSys, 0).
 *
 */
void cAsyncSys::ASYNCSYS_CancelCurrent()
{
    DoCancel(false);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cAsyncSys_ASYNCSYS_CancelAll);
#ifdef SKIP_ASM
/**
 * Cancels every queued async load: cAsyncSys_DoCancel(@p asyncSys, 1).
 *
 */
void cAsyncSys::ASYNCSYS_CancelAll()
{
    DoCancel(true);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankManager_BANK_Status);
#ifdef SKIP_ASM
/**
 * Returns bank @p bankId's status (the first word of its 0x60-byte record in the cBankManager's bank array at +0xACC).
 *
 * On Tour's eBankStatus: 0 empty, 1 used, 2 loading.
 *
 * @param bankId  the bank index
 * @return the bank status
 */
int cBankManager::BANK_Status(int bankId)
{
    cBankInstance *base = mBank;
    return base[bankId].mBankStatus;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankManager_BANK_Used);
#ifdef SKIP_ASM
/**
 * Returns whether bank @p bankId is loaded: its status (cBankManager +0xACC record) is USED.
 *
 * @param bankId  the bank index
 * @return true when the bank's status is USED
 */
bool cBankManager::BANK_Used(int bankId)
{
    cBankInstance *base = mBank;
    return base[bankId].mBankStatus == USED;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankManager_BANK_Loading);
#ifdef SKIP_ASM
/**
 * Returns whether bank @p bankId is loading: its status (cBankManager +0xACC record) is LOADING.
 *
 * @param bankId  the bank index
 * @return true when the bank's status is LOADING
 */
bool cBankManager::BANK_Loading(int bankId)
{
    cBankInstance *base = mBank;
    return base[bankId].mBankStatus == LOADING;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankManager_BANK_InUse);
#ifdef SKIP_ASM
extern "C" int cBankManager_BANK_Handle(cBankManager*, int);

/**
 * Returns whether a loaded bank is in use by the audio library.
 *
 * Between SNDSYS_entercritical and SNDSYS_leavecritical (the lock pair cBankSys_SFX_End also uses around library calls), checks that
 * the bank's status is USED and then whether SNDbankinuse returns true for its handle (cBankManager_BANK_Handle).
 *
 * @param idx  the bank index
 * @return 1 when the bank is loaded and SNDbankinuse reports it in use, else 0
 */
int cBankManager::BANK_InUse(int idx)
{
    int ready = 0;
    SNDSYS_entercritical();
    bool ok = mBank[idx].mBankStatus != USED;
    if (!ok) {
        ready = SNDbankinuse(BANK_Handle(idx)) == true;
    }
    SNDSYS_leavecritical();
    return ready;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankManager_BANK_Handle);
#ifdef SKIP_ASM
/**
 * Returns bank @p bankId's library handle (the second word of its record) when the bank is loaded, else
 * kNoBankHandle (-1).
 *
 * @param bankId  the bank index
 * @return the bank handle, or cBankInstance::kNoBankHandle when its status is not USED
 */
int cBankManager::BANK_Handle(int bankId)
{
    cBankInstance *base = mBank;
    bool ne = base[bankId].mBankStatus != USED;
    if (!ne) {
        return base[bankId].mBankHandle;
    }
    return cBankInstance::kNoBankHandle;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Bank);
#ifdef SKIP_ASM
/**
 * Sets the bank of the current play-option level: mBank[mInst] = @p bank.
 *
 * mInst is read from the cBankManager's cBankMonitor (mpVBankManager + 0x1D8).
 *
 * @param bank  the bank index
 */
void cBankSys::SFX_Bank(int bank)
{
    int *base = mBank;
    base[mInst] = bank;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Patch);
#ifdef SKIP_ASM
/**
 * Sets the patch of the current play-option level: mPatch[mInst] = @p patch.
 *
 * mInst is read from the cBankManager's cBankMonitor (mpVBankManager + 0x1D8).
 *
 * @param patch  the patch index
 */
void cBankSys::SFX_Patch(int patch)
{
    int *base = mPatch;
    base[mInst] = patch;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Begin);
#ifdef SKIP_ASM
/**
 * Starts an SFX setup: pushes a play-option level.
 *
 * Through mpVBankManager, the cBankManager's play options (its cBankMonitor BankMonitor, mpVBankManager + 0x1D8) get a
 * new level exactly as cSndPlayOpts_OPTS_Open pushes one (mInst incremented, the level reset to mDefault and the
 * defaults).
 *
 */
void cBankSys::SFX_Begin()
{
    cBankManager* bankManager = this;
    cBankMonitor& playOpts = *bankManager;
    bankManager->mInst++;
    playOpts.mCurrent[bankManager->mInst] = bankManager->mDefault;
    bankManager->mPosition[bankManager->mInst] = 0;
    playOpts.mPosStatic[bankManager->mInst] = 0;
    playOpts.mBaseVol[bankManager->mInst] = playOpts.mCurrent[bankManager->mInst].vol;
    playOpts.mVolControl[bankManager->mInst] = 0;
    // a null member-function pointer: g++ 2.95 clears the 8 bytes with memset(&mCallback[mInst], 0, 8)
    playOpts.mCallback[bankManager->mInst] = 0;
    playOpts.mPtr[bankManager->mInst] = 0;
    playOpts.mViewport[bankManager->mInst] = 0;
    playOpts.mVanish[bankManager->mInst] = 0;
    playOpts.mRadius[bankManager->mInst] = 0;
    playOpts.mDelay[bankManager->mInst].mCount = 0;
    playOpts.mDelay[bankManager->mInst].mTime = 100;
    playOpts.mDelay[bankManager->mInst].mFeedback = 90;
    playOpts.mDelay[bankManager->mInst].mLevel = 50;
    playOpts.mExternalVol[bankManager->mInst] = 0;
    playOpts.mTwoPlayerPan[bankManager->mInst] = 0;
    playOpts.mTwoPlayerSide[bankManager->mInst] = 0;
    playOpts.mMapToMaxVol[bankManager->mInst] = 127;
    playOpts.mCloseOnEnd[bankManager->mInst] = 1;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Begin1);
#ifdef SKIP_ASM
/**
 * Starts an SFX setup for a bank: pushes a play-option level and sets its bank.
 *
 * Through mpVBankManager, the cBankManager's play options (its cBankMonitor BankMonitor, mpVBankManager + 0x1D8) get a
 * new level exactly as cSndPlayOpts_OPTS_Open pushes one (mInst incremented, the level reset to mDefault and the
 * defaults), then
 * mBank[mInst] = @p bank.
 *
 * @param bank  the bank index
 */
void cBankSys::SFX_Begin1(int bank)
{
    cBankManager* bankManager = this;
    cBankMonitor& playOpts = *bankManager;
    bankManager->mInst++;
    playOpts.mCurrent[bankManager->mInst] = bankManager->mDefault;
    bankManager->mPosition[bankManager->mInst] = 0;
    playOpts.mPosStatic[bankManager->mInst] = 0;
    playOpts.mBaseVol[bankManager->mInst] = playOpts.mCurrent[bankManager->mInst].vol;
    playOpts.mVolControl[bankManager->mInst] = 0;
    // a null member-function pointer: g++ 2.95 clears the 8 bytes with memset(&mCallback[mInst], 0, 8)
    playOpts.mCallback[bankManager->mInst] = 0;
    playOpts.mPtr[bankManager->mInst] = 0;
    playOpts.mViewport[bankManager->mInst] = 0;
    playOpts.mVanish[bankManager->mInst] = 0;
    playOpts.mRadius[bankManager->mInst] = 0;
    playOpts.mDelay[bankManager->mInst].mCount = 0;
    playOpts.mDelay[bankManager->mInst].mTime = 100;
    playOpts.mDelay[bankManager->mInst].mFeedback = 90;
    playOpts.mDelay[bankManager->mInst].mLevel = 50;
    playOpts.mExternalVol[bankManager->mInst] = 0;
    playOpts.mTwoPlayerPan[bankManager->mInst] = 0;
    playOpts.mTwoPlayerSide[bankManager->mInst] = 0;
    playOpts.mMapToMaxVol[bankManager->mInst] = 127;
    playOpts.mCloseOnEnd[bankManager->mInst] = 1;
    mBank[mInst] = bank;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Begin2);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Starts an SFX setup for a bank and patch: pushes a play-option level and sets both.
 *
 * Through mpVBankManager, the cBankManager's play options (its cBankMonitor BankMonitor, mpVBankManager + 0x1D8) get a
 * new level exactly as cSndPlayOpts_OPTS_Open pushes one (mInst incremented, the level reset to mDefault and the
 * defaults), then
 * mBank[mInst] = @p bank and mPatch[mInst] = @p patch.
 *
 * @param bank  the bank index
 * @param patch  the patch index
 */
void cBankSys::SFX_Begin2(int bank, int patch)
{
    cBankManager* bankManager = this;
    cBankMonitor& playOpts = *bankManager;
    bankManager->mInst++;
    playOpts.mCurrent[bankManager->mInst] = bankManager->mDefault;
    bankManager->mPosition[bankManager->mInst] = 0;
    playOpts.mPosStatic[bankManager->mInst] = 0;
    playOpts.mBaseVol[bankManager->mInst] = playOpts.mCurrent[bankManager->mInst].vol;
    playOpts.mVolControl[bankManager->mInst] = 0;
    // a null member-function pointer: g++ 2.95 clears the 8 bytes with memset(&mCallback[mInst], 0, 8)
    playOpts.mCallback[bankManager->mInst] = 0;
    playOpts.mPtr[bankManager->mInst] = 0;
    playOpts.mViewport[bankManager->mInst] = 0;
    playOpts.mVanish[bankManager->mInst] = 0;
    playOpts.mRadius[bankManager->mInst] = 0;
    playOpts.mDelay[bankManager->mInst].mCount = 0;
    playOpts.mDelay[bankManager->mInst].mTime = 100;
    playOpts.mDelay[bankManager->mInst].mFeedback = 90;
    playOpts.mDelay[bankManager->mInst].mLevel = 50;
    playOpts.mExternalVol[bankManager->mInst] = 0;
    playOpts.mTwoPlayerPan[bankManager->mInst] = 0;
    playOpts.mTwoPlayerSide[bankManager->mInst] = 0;
    playOpts.mMapToMaxVol[bankManager->mInst] = 127;
    playOpts.mCloseOnEnd[bankManager->mInst] = 1;
    mBank[mInst] = bank;
    mPatch[mInst] = patch;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Play2D);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Plays a bank patch with the default options: pushes a play-option level, sets its bank and patch, and plays it.
 *
 * Through mpVBankManager, the cBankManager's play options (its cBankMonitor BankMonitor, mpVBankManager + 0x1D8) get a
 * new level exactly as cSndPlayOpts_OPTS_Open pushes one (mInst incremented, the level reset to mDefault and the
 * defaults), then
 * mBank[mInst] = @p bank, mPatch[mInst] = @p patch, and cBankSys_SFX_End plays the patch (and pops the level).
 *
 * @param bank  the bank index
 * @param patch  the patch index
 * @return the voice handle (cBankSys_SFX_End), negative when the play failed
 */
int cBankSys::SFX_Play2D(int bank, int patch)
{
    cBankManager* bankManager = this;
    cBankMonitor& playOpts = *bankManager;
    bankManager->mInst++;
    playOpts.mCurrent[bankManager->mInst] = bankManager->mDefault;
    bankManager->mPosition[bankManager->mInst] = 0;
    playOpts.mPosStatic[bankManager->mInst] = 0;
    playOpts.mBaseVol[bankManager->mInst] = playOpts.mCurrent[bankManager->mInst].vol;
    playOpts.mVolControl[bankManager->mInst] = 0;
    // a null member-function pointer: g++ 2.95 clears the 8 bytes with memset(&mCallback[mInst], 0, 8)
    playOpts.mCallback[bankManager->mInst] = 0;
    playOpts.mPtr[bankManager->mInst] = 0;
    playOpts.mViewport[bankManager->mInst] = 0;
    playOpts.mVanish[bankManager->mInst] = 0;
    playOpts.mRadius[bankManager->mInst] = 0;
    playOpts.mDelay[bankManager->mInst].mCount = 0;
    playOpts.mDelay[bankManager->mInst].mTime = 100;
    playOpts.mDelay[bankManager->mInst].mFeedback = 90;
    playOpts.mDelay[bankManager->mInst].mLevel = 50;
    playOpts.mExternalVol[bankManager->mInst] = 0;
    playOpts.mTwoPlayerPan[bankManager->mInst] = 0;
    playOpts.mTwoPlayerSide[bankManager->mInst] = 0;
    playOpts.mMapToMaxVol[bankManager->mInst] = 127;
    playOpts.mCloseOnEnd[bankManager->mInst] = 1;
    mBank[mInst] = bank;
    mPatch[mInst] = patch;
    return SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Play2DVol);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#define MIN_A920(a,b) ((a) < (b) ? (a) : (b))
#define MAX_A920(a,b) ((a) < (b) ? (b) : (a))
/**
 * Plays a bank patch at a volume: pushes a play-option level, sets its bank, patch and volume, and plays it.
 *
 * Through mpVBankManager, the cBankManager's play options (its cBankMonitor BankMonitor, mpVBankManager + 0x1D8) get a
 * new level exactly as cSndPlayOpts_OPTS_Open pushes one (mInst incremented, the level reset to mDefault and the
 * defaults), then
 * mBank[mInst] = @p bank, mPatch[mInst] = @p patch, the level's volume is set as cSndPlayOpts_OPTS_Vol does
 * (mBaseVol = @p volume, SNDPLAYOPTS volume clamped to 0..127), and cBankSys_SFX_End plays the patch.
 *
 * @param bank  the bank index
 * @param patch  the patch index
 * @param volume  the volume
 */
void cBankSys::SFX_Play2DVol(int bank, int patch, int volume)
{
    cBankManager* bankManager = this;
    cBankMonitor& playOpts = *bankManager;
    bankManager->mInst++;
    playOpts.mCurrent[bankManager->mInst] = bankManager->mDefault;
    bankManager->mPosition[bankManager->mInst] = 0;
    playOpts.mPosStatic[bankManager->mInst] = 0;
    playOpts.mBaseVol[bankManager->mInst] = playOpts.mCurrent[bankManager->mInst].vol;
    playOpts.mVolControl[bankManager->mInst] = 0;
    // a null member-function pointer: g++ 2.95 clears the 8 bytes with memset(&mCallback[mInst], 0, 8)
    playOpts.mCallback[bankManager->mInst] = 0;
    playOpts.mPtr[bankManager->mInst] = 0;
    playOpts.mViewport[bankManager->mInst] = 0;
    playOpts.mVanish[bankManager->mInst] = 0;
    playOpts.mRadius[bankManager->mInst] = 0;
    playOpts.mDelay[bankManager->mInst].mCount = 0;
    playOpts.mDelay[bankManager->mInst].mTime = 100;
    playOpts.mDelay[bankManager->mInst].mFeedback = 90;
    playOpts.mDelay[bankManager->mInst].mLevel = 50;
    playOpts.mExternalVol[bankManager->mInst] = 0;
    playOpts.mTwoPlayerPan[bankManager->mInst] = 0;
    playOpts.mTwoPlayerSide[bankManager->mInst] = 0;
    playOpts.mMapToMaxVol[bankManager->mInst] = 127;
    playOpts.mCloseOnEnd[bankManager->mInst] = 1;
    mBank[mInst] = bank;
    mPatch[mInst] = patch;
    {
        cBankManager* volBankManager = this;
        cBankMonitor& volPlayOpts = *volBankManager;
        volPlayOpts.mBaseVol[volBankManager->mInst] = volume;
        volPlayOpts.mCurrent[volBankManager->mInst].vol =
            MAX_A920(MIN_A920(volPlayOpts.mBaseVol[volPlayOpts.mInst], 127), 0);
    }
    SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_Current);
#ifdef SKIP_ASM
/**
 * Returns the music system's current song instance, mCurrent.
 *
 * @return mCurrent, or 0 when no song is set up
 */
cSongInstance* cMusicSys::MUSIC_Current()
{
    return mSongInstance;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetStreamHandle);
#ifdef SKIP_ASM
/**
 * Returns the current song's stream handle: cSongInstance_GetStreamHandle(mCurrent), or -1 when there is no current song.
 *
 * @return the stream handle, or -1
 */
int cMusicSys::MUSIC_GetStreamHandle()
{
    cSongInstance* song;
    int handle;

    song = mSongInstance;
    handle = -1;
    if (song != 0) {
        handle = song->GetStreamHandle();
    }
    return handle;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetNumSongs);
#ifdef SKIP_ASM
/**
 * Returns mNumSongs, the number of songs in the music .ini.
 *
 * @return mNumSongs
 */
int cMusicSys::MUSIC_GetNumSongs()
{
    return (mNumSongs);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetNumActiveSongs);
#ifdef SKIP_ASM
/**
 * Returns mNumActiveSongs, the number of songs in the active playlist.
 *
 * @return mNumActiveSongs
 */
int cMusicSys::MUSIC_GetNumActiveSongs()
{
    return (mNumActiveSongs);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetNumFESongs);
#ifdef SKIP_ASM
/**
 * Returns mNumFESongs, the number of songs flagged for the front end (ADDTOFE).
 *
 * @return mNumFESongs
 */
int cMusicSys::MUSIC_GetNumFESongs()
{
    return (mNumFESongs);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_SongName);
#ifdef SKIP_ASM
/**
 * Returns the current song's section name, &mSongName[mCurrentSongNum] (11 bytes each).
 *
 * @return the song name
 */
char* cMusicSys::MUSIC_SongName()
{
    return mSongName[mCurrentSongNum];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetCurrentSongNum);
#ifdef SKIP_ASM
/**
 * Returns mCurrentSongNum, the current song's index.
 *
 * @return mCurrentSongNum
 */
int cMusicSys::MUSIC_GetCurrentSongNum()
{
    return (mCurrentSongNum);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_SetDelay);
#ifdef SKIP_ASM
/**
 * Applies the delay settings to the current song (cSongInstance::ApplyDelay on mSongInstance).
 *
 */
void cMusicSys::MUSIC_SetDelay()
{
    mSongInstance->ApplyDelay(this);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_IsSongPlaying);
#ifdef SKIP_ASM
/**
 * Returns whether a song is playing, mSongPlaying.
 *
 * @return mSongPlaying
 */
int cMusicSys::IsSongPlaying()
{
    return (mSongPlaying);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_clearSongPlaying);
#ifdef SKIP_ASM
/**
 * Clears the music system's mSongPlaying flag.
 *
 */
void cMusicSys::clearSongPlaying()
{
    mSongPlaying = 0;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_StoreDefaultActiveMap);
#ifdef SKIP_ASM
/**
 * Saves the active-song map as the default: mDefaultActiveMap = mActiveMap (64-bit).
 *
 * @param musicSys  the cMusicSys
 */
void cMusicSys::MUSIC_StoreDefaultActiveMap()
{
    mDefaultActiveMap = mActiveMap;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetDefaultActiveMap);
#ifdef SKIP_ASM
/**
 * Returns the default active-song map, mDefaultActiveMap (64-bit).
 *
 * @param musicSys  the cMusicSys
 * @return mDefaultActiveMap
 */
tSongMaskS cMusicSys::MUSIC_GetDefaultActiveMap()
{
    return SONG_S64(mDefaultActiveMap);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_setCurrentSongNum);
#ifdef SKIP_ASM
/**
 * Sets the current song index, mCurrentSongNum, to @p songNum.
 *
 * @param songNum  the song index
 */
void cMusicSys::setCurrentSongNum(int songNum)
{
    mCurrentSongNum = songNum;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_getMusicState);
#ifdef SKIP_ASM
/**
 * Returns the music system's mMusicState word.
 *
 * cMusicSys_StartSong sets it to -1; cMusicSys_SetMusicState compares and stores it.
 *
 * @return mMusicState
 */
int cMusicSys::getMusicState()
{
    return (mMusicState);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSpeechSys_GetSpeechVolumeIdentifier);
#ifdef SKIP_ASM
/**
 * Returns -1 (slot 2 of cSpeechSys's vtable cSpeechSys_vtbl).
 *
 * @return -1
 */
extern "C" int cSpeechSys_GetSpeechVolumeIdentifier(void) {
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSpeechSys_UpdateSpeechVolume);
#ifdef SKIP_ASM
/**
 * Returns 0 (slot 3 of cSpeechSys's vtable cSpeechSys_vtbl).
 *
 * @return 0
 */
extern "C" int cSpeechSys_UpdateSpeechVolume(void) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSpeechSys_getBigFileName);
#ifdef SKIP_ASM
/**
 * Returns big-file name @p i of the speech system, &mBigFileName[i] (20 bytes each).
 *
 * The constructor fills the five names ("audio/speech.big" and the four language files).
 *
 * @param i  the name index, 0-4
 * @return the file name
 */
char* cSpeechSys::getBigFileName(int i)
{
    int off = i * 20 + 344;
    return ((char*)this) + off;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cCrowdSys_CROWD_GetData);
#ifdef SKIP_ASM
/**
 * Returns the crowd system's cheer data for intensity @p i, &mCrowdData[i] (0x54 bytes each).
 *
 * @param i  the crowd intensity (three entries)
 * @return the tCrowdData
 */
tCrowdData* cCrowdSys::CROWD_GetData(int i)
{
    return &mCrowdData[i];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_resetPeakIntro);
#ifdef SKIP_ASM
/**
 * Sets three cSSXAudio words: mPeakIntroDone to 0, mFirstTimeOnPeak to 1 and mInTransport to 1.
 *
 */
void cSSXAudio::resetPeakIntro()
{
    mPeakIntroDone = 0;
    mFirstTimeOnPeak = 1;
    mInTransport = 1;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_isFirstTimeOnPeak);
#ifdef SKIP_ASM
/**
 * Returns cSSXAudio's mFirstTimeOnPeak (set by cSSXAudio_resetPeakIntro; cSSXAudio_SpeakDJBetweenEvents and cSSXAudio_ScheduleDJOpening use it).
 *
 * @return mFirstTimeOnPeak
 */
int cSSXAudio::isFirstTimeOnPeak()
{
    return (mFirstTimeOnPeak);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_isPeakIntroDone);
#ifdef SKIP_ASM
/**
 * Returns cSSXAudio's mPeakIntroDone (1 after construction, cleared by cSSXAudio_resetPeakIntro).
 *
 * @return mPeakIntroDone
 */
int cSSXAudio::isPeakIntroDone()
{
    return (mPeakIntroDone);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_SetRailSurface);
#ifdef SKIP_ASM
/**
 * Sets the rail surface type the audio uses for a rider on a rail, mRailType.
 *
 * @param railType  the rail surface type
 */
void cSSXAudio::SetRailSurface(int railType)
{
    mRailType = railType;
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetSFXPaused);
#ifdef SKIP_ASM
/**
 * Returns cSSXAudio's mSFXPaused flag.
 *
 * @return mSFXPaused
 */
int cSSXAudio::GetSFXPaused()
{
    return (mSFXPaused);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetRadioModeID);
#ifdef SKIP_ASM
/**
 * Returns cSSXAudio's unk_608C (2 selects a radio path in several methods).
 *
 * @return unk_608C
 */
int cSSXAudio::GetRadioModeID()
{
    return (mRadioModeID);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetRadioPlayList);
#ifdef SKIP_ASM
/**
 * Returns the radio playlist mask, mRadioPlayList (64-bit).
 *
 * @param audio  the cSSXAudio
 * @return mRadioPlayList
 */
tSongMaskS cSSXAudio::GetRadioPlayList()
{
    return (SONG_S64(mRadioPlayList));
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetNumPlayLists);
#ifdef SKIP_ASM
/**
 * Returns the number of radio playlists, mNumPlayLists.
 *
 * @return mNumPlayLists
 */
int cSSXAudio::GetNumPlayLists()
{
    return (mNumPlayLists);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetPlayListName);
#ifdef SKIP_ASM
/**
 * Returns the name of radio playlist @p i, &mPlayListName[i] (20 bytes each).
 *
 * @param i  the playlist index
 * @return the playlist name
 */
char* cSSXAudio::GetPlayListName(int i)
{
    return mPlayListName[i];
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetPlayListIndex);
#ifdef SKIP_ASM
/**
 * Returns the current radio playlist index, mPlayListIndex.
 *
 * @return mPlayListIndex
 */
int cSSXAudio::GetPlayListIndex()
{
    return (mPlayListIndex);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_getPathfinderCanChangeVolume);
#ifdef SKIP_ASM
/**
 * Returns cSSXAudio's mPathfinderCanChangeVolume.
 *
 * @return mPathfinderCanChangeVolume
 */
int cSSXAudio::getPathfinderCanChangeVolume()
{
    return (mPathfinderCanChangeVolume);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetMode);
#ifdef SKIP_ASM
/**
 * Returns cSSXAudio's audio mode, mAudioMode (eSOUNDDEF_MODE).
 *
 * @return mAudioMode
 */
int cSSXAudio::GetMode()
{
    return (mAudioMode);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetDJSpeech);
#ifdef SKIP_ASM
/**
 * Returns cSSXAudio's mDJSpeech (cSSXAudio_SetDJSpeech stores 1 or 0 there).
 *
 * @return mDJSpeech
 */
int cSSXAudio::GetDJSpeech()
{
    return (mDJSpeech);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetArcadeSFX);
#ifdef SKIP_ASM
/**
 * Returns cSSXAudio's mArcadeSFX flag.
 *
 * @return mArcadeSFX
 */
int cSSXAudio::GetArcadeSFX()
{
    return (mArcadeSFX);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetPreset);
#ifdef SKIP_ASM
/**
 * Returns the audio preset, mPreset.
 *
 * @return mPreset
 */
int cSSXAudio::GetPreset()
{
    return (mPreset);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetAudioUpdateState);
#ifdef SKIP_ASM
/**
 * Returns the audio update state, mAudioUpdateState.
 *
 * @return mAudioUpdateState
 */
int cSSXAudio::GetAudioUpdateState()
{
    return (mAudioUpdateState);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", octreeNode_collectType5Items);
#ifdef SKIP_ASM
struct Item_ADD0 { Item_ADD0* next; int pad; int type; };
struct List_ADD0 { int count; Item_ADD0* items[1]; };
struct Node_ADD0 { Node_ADD0* child[8]; int pad[2]; Item_ADD0* items; };

/**
 * Collects every type-5 item in an octree node and all its descendants into a list.
 *
 * Walks the node's item chain (+0x28; next at +0x0, type at +0x8), appending each item of type 5 to (*@p out)'s array
 * and incrementing its count, then recurses into each of the eight children that is set. nash_privy_QueryHelper_help1 calls it for
 * nodes that lie wholly inside the query box. No bound on the list's capacity.
 *
 * @param node  the octree node
 * @param out  the list to append to (count, then the item pointers)
 */
extern "C" void octreeNode_collectType5Items(Node_ADD0* node, List_ADD0** out) {
    Item_ADD0* it;
    for (it = node->items; it != 0; it = it->next) {
        if (it->type == 5) {
            List_ADD0* outList = *out;
            outList->items[outList->count++] = it;
        }
    }
    if (node->child[0]) octreeNode_collectType5Items(node->child[0], out);
    if (node->child[1]) octreeNode_collectType5Items(node->child[1], out);
    if (node->child[2]) octreeNode_collectType5Items(node->child[2], out);
    if (node->child[3]) octreeNode_collectType5Items(node->child[3], out);
    if (node->child[4]) octreeNode_collectType5Items(node->child[4], out);
    if (node->child[5]) octreeNode_collectType5Items(node->child[5], out);
    if (node->child[6]) octreeNode_collectType5Items(node->child[6], out);
    if (node->child[7]) octreeNode_collectType5Items(node->child[7], out);
}
#endif

//100%
INCLUDE_ASM("sound/all_in_one_sound", func_002BAEE8);
#ifdef SKIP_ASM
extern "C" void __sti__all_in_one_sound_cpp(int, int);

/**
 * Runs __sti__all_in_one_sound_cpp(1, 0xFFFF): the global constructor entry listed in the constructor table at 0x43CE88.
 *
 * __sti__all_in_one_sound_cpp is the static initializer in sound/icepick/worldtriggermanager; (1, 0xFFFF) asks it to initialise at
 * the default priority.
 */
extern "C" void func_002BAEE8(void) {
    __sti__all_in_one_sound_cpp(1, 0xFFFF);
}
#endif
