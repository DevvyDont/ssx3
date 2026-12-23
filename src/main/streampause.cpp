#include "vtable.h"
#include "common.h"
#include "bx/appman.h"
#include "main/game.h"
#include "main/streampause.h"
#include "bx/bxstring.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"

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

CFM_SAV_DECLARE(main)
extern char D_004C9428[];
extern char GMrandom[];
extern int kNullNameField_main;
extern int kNullNameField_main_word1;
WPR_DECLARE(main)
extern sSlot_2EB8 kAnimIDInvalid_main;

/**
 * Runs the static constructors or destructors of this unit's globals (g++'s static initialization and destruction).
 *
 * Only priority DEFAULT_INIT_PRIORITY (0xFFFF) does anything. With @p init set it constructs the 56 four-float
 * constants cfm_sav_* (colour and blend vectors), the fifteen two-word slots kAnimIDInvalid_main (-1) and
 * kWPR_* (0..13) whose first word packs the number twice (8 + 24 bits), clears kNullNameField_main /
 * kNullNameField_main_word1, constructs the application object at D_004C9428 with cSSXApp_cSSXApp and GMrandom with
 * cRandom_init. With @p init clear it destroys the application object (its three cBXString members, then the cAppMan
 * base). func_00247E20 calls it with (1, 0xFFFF) and func_00247E40 with (0, 0xFFFF).
 *
 * @param init  1 to construct, 0 to destroy
 * @param prio  the init priority; only DEFAULT_INIT_PRIORITY is handled
 */
extern "C" void func_00242EB8(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init != 0) {
            CFM_SAV_CONSTRUCT(main);
            new (&kAnimIDInvalid_main) sSlot_2EB8(-1);
            kNullNameField_main_word1 = 0;
            kNullNameField_main = 0;
            WPR_CONSTRUCT(main);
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
