#include "vtable.h"
#include "common.h"
#include "bx/appman.h"
#include "main/game.h"
#include "main/streampause.h"
#include "bx/bxstring.h"
#include "placementnew.h"

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern const char str_GenericStreamPause[];

//99.67%
INCLUDE_ASM("main/streampause", cStreamPause_construct__Fv);
#ifdef SKIP_ASM
/**
 * Allocates and constructs the game's stream-pause object.
 *
 * `new` allocates the 4-byte cGenericStreamPause through cMemMan_alloc, named "GenericStreamPause" (type
 * 0x20000000; there is no null check). cGame_load keeps the result in StreamPause.
 *
 * @return the new stream pause
 */
cStreamPause* cStreamPause::construct()
{
    return new (str_GenericStreamPause, 0x20000000, 0) cGenericStreamPause;
}
#endif

//100%
INCLUDE_ASM("main/streampause", func_00242D50);
#ifdef SKIP_ASM
/**
 * Returns @p self; the variadic body only spills the argument registers (no callers or references).
 *
 * @return @p self
 */
extern "C" void* func_00242D50(void* self, ...)
{
    return self;
}
#endif
//100%
INCLUDE_ASM("main/streampause", lexicographical_compare1);
#ifdef SKIP_ASM
/**
 * Compares two signed-char ranges lexicographically (the STL lexicographical_compare).
 *
 * @param first1  start of the first range
 * @param last1  end of the first range
 * @param first2  start of the second range
 * @param last2  end of the second range
 * @return true when the first range orders before the second (a smaller element first, or a proper prefix)
 */
extern "C" bool lexicographical_compare1(signed char *first1, signed char *last1, signed char *first2, signed char *last2) {
    for (; first1 != last1 && first2 != last2; ++first1, ++first2) {
        if (*first1 < *first2) return true;
        if (*first2 < *first1) return false;
    }
    return first1 == last1 && first2 != last2;
}
#endif
//100%
INCLUDE_ASM("main/streampause", __lexicographical_compare_3way1);
#ifdef SKIP_ASM
/**
 * Three-way compares two signed-char ranges lexicographically (the STL lexicographical_compare_3way).
 *
 * @param first1  start of the first range
 * @param last1  end of the first range
 * @param first2  start of the second range
 * @param last2  end of the second range
 * @return -1 when the first range orders first, 1 when the second does, 0 when they are equal
 */
extern "C" int __lexicographical_compare_3way1(signed char *first1, signed char *last1, signed char *first2, signed char *last2) {
    for (; first1 != last1 && first2 != last2; ++first1, ++first2) {
        if (*first1 < *first2) return -1;
        if (*first2 < *first1) return 1;
    }
    if (first2 == last2) return first1 != last1;
    return -1;
}
#endif
//100%
INCLUDE_ASM("main/streampause", stlList_clear);
#ifdef SKIP_ASM
void operator_delete(int* ptr);

/**
 * Clears a linked list: frees every node of the circular list whose sentinel is at +0x4, then relinks the sentinel to
 * itself.
 *
 * Each node's next link is at +0x0 and is freed with operator_delete(); the sentinel's next (+0x0) and prev (+0x4) are
 * set back to the sentinel.
 */
extern "C" void stlList_clear(void *self) {
    int **head = *(int ***)((char*)self + 4);
    int **node = (int **)*head;
    int **next;

    while (node != head) {
        next = (int **)*node;
        operator_delete((int*)node);
        node = next;
        head = *(int ***)((char*)self + 4);
    }
    **(int ***)((char*)self + 4) = *(int **)((char*)self + 4);
    *(int ***)((char*)*(int ***)((char*)self + 4) + 4) = *(int ***)((char*)self + 4);
}
#endif

//100%
INCLUDE_ASM("main/streampause", func_00242EB8);
#ifdef SKIP_ASM

struct sV4_2EB8 {
    float x, y, z, w;
    sV4_2EB8(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

struct sSlot_2EB8 {
    unsigned a : 8;
    unsigned b : 24;
    int c;
    sSlot_2EB8(int n) { a = n; b = n; }
};

extern "C" void* cSSXApp_cSSXApp(void* self);
void cRandom_init(void* self);
void cAppMan__cAppMan(void* self, int flags);

struct sAppMan_2EB8 {
    char pad[0xC4];
    ~sAppMan_2EB8() { cAppMan__cAppMan(this, 2); }
};

struct sSSXApp_2EB8 : sAppMan_2EB8 {
    cBXString s0;
    cBXString s1;
    cBXString s2;
};

extern char cfm_sav_Render_Halo_SUN_kSunColour_12[], cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_12[], cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_12[], cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_12[], cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_12[], cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_12[], D_004C9108[], D_004C9118[], D_004C9128[], D_004C9138[], D_004C9148[], D_004C9158[], D_004C9168[], D_004C9178[], D_004C9188[], D_004C9198[], D_004C91A8[], D_004C91B8[], D_004C91C8[], D_004C91D8[], D_004C91E8[], D_004C91F8[], D_004C9208[], D_004C9218[], D_004C9228[], D_004C9238[], D_004C9248[], D_004C9258[], D_004C9268[], D_004C9278[], D_004C9288[], D_004C9298[], D_004C92A8[], D_004C92B8[], D_004C92C8[], D_004C92D8[], D_004C92E8[], D_004C92F8[], D_004C9308[], D_004C9318[], D_004C9328[], D_004C9338[], D_004C9348[], D_004C9358[], D_004C9368[], D_004C9378[], D_004C9388[], D_004C9398[], D_004C93A8[], D_004C93B8[], D_004C93C8[], D_004C93D8[], D_004C93E8[], D_004C93F8[], D_004C9408[], D_004C9418[];
extern char D_004C9428[];
extern char GMrandom[];
extern int D_004A4F70;
extern int D_004A4F74;
extern sSlot_2EB8 D_004A4F68, D_004A4F78, D_004A4F80, D_004A4F88, D_004A4F90, D_004A4F98, D_004A4FA0, D_004A4FA8, D_004A4FB0, D_004A4FB8, D_004A4FC0, D_004A4FC8, D_004A4FD0, D_004A4FD8, D_004A4FE0;

/**
 * Runs the static constructors or destructors of this unit's globals (g++'s static initialization and destruction).
 *
 * Only priority DEFAULT_INIT_PRIORITY (0xFFFF) does anything. With @p init set it constructs the 56 four-float
 * constants cfm_sav_Render_Halo_SUN_kSunColour_12..D_004C9418 (colour and blend vectors), the fifteen two-word slots D_004A4F68 (-1) and
 * D_004A4F78..D_004A4FE0 (0..13) whose first word packs the number twice (8 + 24 bits), clears D_004A4F70 / D_004A4F74,
 * constructs the application object at D_004C9428 with cSSXApp_cSSXApp and GMrandom with cRandom_init. With @p init
 * clear it destroys the application object (its three cBXString members, then the cAppMan base). func_00247E20 calls it
 * with (1, 0xFFFF) and func_00247E40 with (0, 0xFFFF).
 *
 * @param init  1 to construct, 0 to destroy
 * @param prio  the init priority; only DEFAULT_INIT_PRIORITY is handled
 */
extern "C" void func_00242EB8(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init != 0) {
            new (cfm_sav_Render_Halo_SUN_kSunColour_12) sV4_2EB8(1.0f, 1.0f, 1.0f, 0.5f);
            new (cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_12) sV4_2EB8(0.499868f, 1.0f, 1.0f, 0.0f);
            new (cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_12) sV4_2EB8(0.129517f, 1.0f, 1.0f, 0.0f);
            new (cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_12) sV4_2EB8(0.224269f, 0.940231f, 0.542506f, 0.000403f);
            new (cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_12) sV4_2EB8(0.465208f, 0.321705f, 0.994344f, 0.0f);
            new (cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_12) sV4_2EB8(0.177926f, 1.0f, 1.0f, 0.0f);
            new (D_004C9108) sV4_2EB8(0.441174f, 0.413886f, 0.321126f, 0.439824f);
            new (D_004C9118) sV4_2EB8(0.500997f, 0.248496f, 1.0f, 1.0f);
            new (D_004C9128) sV4_2EB8(0.276873f, 0.639562f, 0.134239f, 0.0f);
            new (D_004C9138) sV4_2EB8(0.893644f, 0.526347f, 0.505145f, 0.86873f);
            new (D_004C9148) sV4_2EB8(1.0f, 1.0f, 1.0f, 1.0f);
            new (D_004C9158) sV4_2EB8(1.0f, 0.0f, 0.0f, 0.0f);
            new (D_004C9168) sV4_2EB8(1.0f, 0.55f, 0.535f, 0.55f);
            new (D_004C9178) sV4_2EB8(1.0f, 1.0f, 1.0f, 1.0f);
            new (D_004C9188) sV4_2EB8(1.0f, 1.0f, 1.0f, 1.0f);
            new (D_004C9198) sV4_2EB8(1.0f, 0.0f, 0.0f, 0.0f);
            new (D_004C91A8) sV4_2EB8(1.0f, 0.0f, 0.0f, 0.0f);
            new (D_004C91B8) sV4_2EB8(1.0f, 1.0f, 1.0f, 1.0f);
            new (D_004C91C8) sV4_2EB8(1.0f, 0.5f, 1.0f, 0.5f);
            new (D_004C91D8) sV4_2EB8(1.0f, 0.5f, 1.0f, 0.5f);
            new (D_004C91E8) sV4_2EB8(1.0f, 0.5f, 1.0f, 0.5f);
            new (D_004C91F8) sV4_2EB8(1.0f, 0.782812f, 0.061719f, 0.039844f);
            new (D_004C9208) sV4_2EB8(1.0f, 1.0f, 0.798826f, 0.0f);
            new (D_004C9218) sV4_2EB8(0.988671f, 0.92305f, 0.343117f, 0.0f);
            new (D_004C9228) sV4_2EB8(1.0f, 1.0f, 1.0f, 1.0f);
            new (D_004C9238) sV4_2EB8(1.0f, 1.0f, 0.797643f, 0.0f);
            new (D_004C9248) sV4_2EB8(1.0f, 0.922267f, 0.341797f, 0.0f);
            new (D_004C9258) sV4_2EB8(1.0f, 0.784764f, 0.060547f, 0.040625f);
            new (D_004C9268) sV4_2EB8(1.0f, 0.8f, 0.45f, 1.0f);
            new (D_004C9278) sV4_2EB8(1.0f, 0.328126f, 1.0f, 0.353906f);
            new (D_004C9288) sV4_2EB8(1.0f, 1.0f, 1.0f, 1.0f);
            new (D_004C9298) sV4_2EB8(1.0f, 1.0f, 1.0f, 1.0f);
            new (D_004C92A8) sV4_2EB8(1.0f, 0.861329f, 0.381248f, 0.0f);
            new (D_004C92B8) sV4_2EB8(1.0f, 1.0f, 1.0f, 1.0f);
            new (D_004C92C8) sV4_2EB8(1.0f, 0.324438f, 1.0f, 0.0f);
            new (D_004C92D8) sV4_2EB8(1.0f, 1.0f, 1.0f, 1.0f);
            new (D_004C92E8) sV4_2EB8(1.0f, 1.0f, 0.0f, 0.0f);
            new (D_004C92F8) sV4_2EB8(0.700706f, 0.0f, 0.0f, 0.0f);
            new (D_004C9308) sV4_2EB8(1.0f, 0.782853f, 0.061406f, 0.041463f);
            new (D_004C9318) sV4_2EB8(1.0f, 0.324876f, 1.0f, 0.352801f);
            new (D_004C9328) sV4_2EB8(1.0f, 1.0f, 0.797736f, 0.0f);
            new (D_004C9338) sV4_2EB8(1.0f, 0.493749f, 1.0f, 0.491797f);
            new (D_004C9348) sV4_2EB8(1.0f, 1.0f, 1.0f, 1.0f);
            new (D_004C9358) sV4_2EB8(1.0f, 0.8f, 1.0f, 0.8f);
            new (D_004C9368) sV4_2EB8(1.0f, 1.0f, 0.0f, 0.0f);
            new (D_004C9378) sV4_2EB8(1.0f, 1.0f, 0.0f, 0.0f);
            new (D_004C9388) sV4_2EB8(1.0f, 1.0f, 0.0f, 0.0f);
            new (D_004C9398) sV4_2EB8(1.0f, 0.327342f, 1.0f, 0.353905f);
            new (D_004C93A8) sV4_2EB8(1.0f, 1.0f, 0.061f, 0.039f);
            new (D_004C93B8) sV4_2EB8(1.0f, 1.0f, 0.799998f, 0.0f);
            new (D_004C93C8) sV4_2EB8(1.0f, 0.958984f, 0.614379f, 0.0f);
            new (D_004C93D8) sV4_2EB8(1.0f, 0.928515f, 0.339984f, 0.0f);
            new (D_004C93E8) sV4_2EB8(1.0f, 0.873825f, 0.249317f, 0.017578f);
            new (D_004C93F8) sV4_2EB8(1.0f, 0.784374f, 0.061328f, 0.039453f);
            new (D_004C9408) sV4_2EB8(1.0f, 0.0f, 1.0f, 0.0f);
            new (D_004C9418) sV4_2EB8(1.0f, 1.0f, 0.0f, 0.0f);
            new (&D_004A4F68) sSlot_2EB8(-1);
            D_004A4F74 = 0;
            D_004A4F70 = 0;
            new (&D_004A4F78) sSlot_2EB8(0);
            new (&D_004A4F80) sSlot_2EB8(1);
            new (&D_004A4F88) sSlot_2EB8(2);
            new (&D_004A4F90) sSlot_2EB8(3);
            new (&D_004A4F98) sSlot_2EB8(4);
            new (&D_004A4FA0) sSlot_2EB8(5);
            new (&D_004A4FA8) sSlot_2EB8(6);
            new (&D_004A4FB0) sSlot_2EB8(7);
            new (&D_004A4FB8) sSlot_2EB8(8);
            new (&D_004A4FC0) sSlot_2EB8(9);
            new (&D_004A4FC8) sSlot_2EB8(10);
            new (&D_004A4FD0) sSlot_2EB8(11);
            new (&D_004A4FD8) sSlot_2EB8(12);
            new (&D_004A4FE0) sSlot_2EB8(13);
            cSSXApp_cSSXApp(D_004C9428);
            cRandom_init(GMrandom);
        } else {
            ((sSSXApp_2EB8*)D_004C9428)->~sSSXApp_2EB8();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/streampause", cGame__cGame);
#ifdef SKIP_ASM
void operator_delete(int* ptr);
extern void* cGameState_vtbl[];
extern void* cAppModule_vtbl[];

/**
 * Destroys the game object: restores its vtable and resets the 16 embedded game-flow states to the cGameState
 * base vtable (cGameState_vtbl).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cGame__cGame(cGame* self, int flags)
{
#if RETAIL_VTABLES
    void** gameStateVtbl = cGameState_vtbl;
    VPTR_OF(cAppModule, self) = cAppModule_vtbl;
    VPTR_OF(cGameState, &self->mReplayStartState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mSessionTeleportState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mUserSelectState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mNextHeatState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mPodiumState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mSectionLoadState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mTrackStartState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mTransportWaitState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mEndWaitState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mPostEventState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mEndState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mFinishlineState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mRidingState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mGateState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mPreEventState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mEventStartState) = gameStateVtbl;
#else
    self->cGame::~cGame();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif
#if !RETAIL_VTABLES

/**
 * Destroys the game module (host build). The body is empty: the sixteen game states and the cFadeScreen /
 * cAppModule bases are destroyed implicitly, as in the retail destructor above. Declared on the host only (main/game.h)
 * as cGame's key function.
 */
cGame::~cGame()
{
}
#endif /* !RETAIL_VTABLES */


//100%
INCLUDE_ASM("main/streampause", func_002438B0);
#ifdef SKIP_ASM
void operator_delete(int* ptr);
extern void* cAppModule_vtbl[];

/**
 * Destroys an object of a cAppModule-derived class: resets the vtable to the cAppModule vtable cAppModule_vtbl and frees the
 * object when asked (unreferenced copy).
 *
 * @param flags  destructor flags; bit 0 frees the memory with operator_delete()
 */
extern "C" void func_002438B0(cAppModule* self, int flags)
{
#if RETAIL_VTABLES
    VPTR_OF(cAppModule, self) = cAppModule_vtbl;
#else
    self->cAppModule::~cAppModule();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif
//100%
INCLUDE_ASM("main/streampause", func_002438E0);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body; no callers or references).
 */
extern "C" void func_002438E0(void) {

}
#endif
//100%
INCLUDE_ASM("main/streampause", func_002438E8);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body; no callers or references).
 */
extern "C" void func_002438E8(void) {

}
#endif
