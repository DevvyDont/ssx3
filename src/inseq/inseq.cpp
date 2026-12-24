#include "common.h"
#include "replay/frame.h"
#include "ai/rider.h"
#include "inseq/scriptplayerchannel.h"
#include "inseq/scriptheap.h"
#include "inseq/inseq.h"
#include "inseq/scriptplayermain.h"
#include "inseq/scriptplayerentity.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "scripter/scanimmgr.h"

//100%
INCLUDE_ASM("inseq/inseq", __6cInSeqPvT1Uii);
#ifdef SKIP_ASM
// PORT: array new[] with a heap argument; same symbol as the unit's operator_new_array(void*). The heap is typed:
// clang takes operator new[](size_t, void*) for the reserved placement form and never calls it, so the host would
// build the array over the heap object itself.
void* operator new[](unsigned int size, cScriptHeap* heap) __asm__("operator_new_array__FPv");


/**
 * Constructs the in-game sequence (InSeq) manager: a heap over the caller's buffer and a pool of script
 * players.
 *
 * Sets up the heap member over @p pHeap, stores @p commInterface at +0x0 and @p count at +0x4, then allocates
 * @p count 0x58-byte script nodes from that heap (each constructs its cScriptPlayerMain), numbers them and links
 * them all into the free list (+0x18); the active list (+0x1C) starts empty. This build's symbol
 * __6cInSeqPvT1Uii mangles (void*, void*, unsigned int, int); the parameters carry the types the callers pass, as
 * On Tour's (char*, unsigned int, int, cInSeqComm*) do.
 *
 * @param pHeap     start of the memory the manager's heap manages
 * @param heapSize  size of that memory in bytes
 * @param count     number of script players to create (On Tour maxScripts)
 * @param commInterface  the comm interface (On Tour pCommInterface): cScriptPlayerMain_GetInSeqCommInterface() falls
 *                       back to it
 */
cInSeq::cInSeq(char* pHeap, unsigned int heapSize, unsigned int count, cInSeqComm* commInterface)
    : mHeap(pHeap, heapSize)
{
    mpCommInterface = commInterface;
    mMaxScripts = count;
    mpScriptHeap = 0;
    mpScriptUnused = 0;
    tScriptMainNode** slot = &mpScriptHeap;
    *slot = new (&mHeap) tScriptMainNode[count];
    for (unsigned int i = 0; i < mMaxScripts; i++) {
        mpScriptHeap[i].index = i;
        mpScriptHeap[i].pNext = &mpScriptHeap[i + 1];
        mpScriptHeap[i].pPrev = &mpScriptHeap[i - 1];
    }
    mpScriptHeap[0].pPrev = 0;
    mpScriptHeap[mMaxScripts - 1].pNext = 0;
    mpScriptUsed = 0;
    mpScriptUnused = mpScriptHeap;
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", _$_6cInSeq);
#ifdef SKIP_ASM
/**
 * Destroys an input sequence; the only work is freeing the object when asked to.
 */
cInSeq::~cInSeq()
{
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", cInSeq_UpdateFrame);
#ifdef SKIP_ASM
extern "C" void cScriptPlayerMain_UpdateFrame(cScriptPlayerMain* p);

/**
 * Updates every playing script: cScriptPlayerMain::UpdateFrame (cScriptPlayerMain_UpdateFrame) on each node of mpScriptUsed.
 */
void cInSeq::UpdateFrame()
{
    tScriptMainNode* n = mpScriptUsed;
    while (((char*)n) != 0) {
        n->script.UpdateFrame();
        n = (tScriptMainNode*)n->pNext;
    }
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", cInSeq_ReadyPlayer);
#ifdef SKIP_ASM
extern "C" void* cScriptPlayerMain_Init(void* data, void* src, void* owner, int id);



/**
 * Readies a script player for a script (On Tour ReadyPlayer(const char* pScriptData)).
 *
 * Pops the first node of the unused list (mpScriptUnused), initialises its cScriptPlayerMain with the script, the
 * sequencer and the node's id (cScriptPlayerMain_Init, cScriptPlayerMain::Init) and pushes it on the used list (mpScriptUsed).
 * There is no check for an empty unused list.
 *
 * @param src  the script data (On Tour pScriptData)
 * @return the readied player's id
 */
int cInSeq::ReadyPlayer(const char* src)
{
    tScriptMainNode* n = mpScriptUnused;
    mpScriptUnused = n->pNext;
    n->pNext = 0;
    if (mpScriptUnused != 0) {
        mpScriptUnused->pPrev = 0;
    }
    n->script.Init((tInSeqScriptHeader*)src, (char*)this, n->index);
    n->pNext = mpScriptUsed;
    if (mpScriptUsed != 0) {
        mpScriptUsed->pPrev = n;
    }
    mpScriptUsed = n;
    return n->index;
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", cInSeq_RecyclePlayer);
#ifdef SKIP_ASM
extern "C" void cInSeq_Stop(cInSeq* self, int a1);
extern "C" void cScriptPlayerMain_DeInit(cScriptPlayerMain* p);

/**
 * Gives a script player back to the free pool.
 *
 * Calls cInSeq_Stop() on it, shuts its cScriptPlayerMain down (cScriptPlayerMain_DeInit), unlinks its 0x58-byte node from
 * mpScriptUsed and pushes it on mpScriptUnused.
 *
 * @param playerID  the player id
 */
void cInSeq::RecyclePlayer(int playerID)
{
    Stop(playerID);
    tScriptMainNode* nodes = mpScriptHeap;
    tScriptMainNode* n = &nodes[playerID];
    n->script.DeInit();
    if (n->pPrev == 0) {
        mpScriptUsed = n->pNext;
        n->pNext = 0;
        if (mpScriptUsed != 0) {
            mpScriptUsed->pPrev = 0;
        }
    } else {
        n->pPrev->pNext = n->pNext;
        if (n->pNext != 0) {
            n->pNext->pPrev = n->pPrev;
        }
        n->pNext = 0;
        n->pPrev = 0;
    }
    n->pNext = mpScriptUnused;
    if (mpScriptUnused != 0) {
        mpScriptUnused->pPrev = n;
    }
    mpScriptUnused = n;
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", cInSeq_RecycleAll);
#ifdef SKIP_ASM
/**
 * Gives every playing script's player back to the free pool (cInSeq_RecyclePlayer, RecyclePlayer, on each used node).
 */
void cInSeq::RecycleAll()
{
    tScriptMainNode* n = mpScriptUsed;
    while (n != 0) {
        tScriptMainNode* next = n->pNext;
        RecyclePlayer(n->index);
        n = next;
    }
}
#endif
//100%
INCLUDE_ASM("inseq/inseq", cInSeq_Preview);
#ifdef SKIP_ASM
extern "C" void* cInSeq_GetPlayer(cInSeq* self, int a1);
extern "C" void cScriptPlayerMain_Preview(cScriptPlayerMain* self, int flag);

/**
 * Previews one script player (cScriptPlayerMain_Preview) through @p pPreviewCommInterface.
 *
 * @param playerID  the script player
 * @param pPreviewCommInterface  the comm interface to preview through ([O])
 */
void cInSeq::Preview(int playerID, cInSeqComm* pPreviewCommInterface)
{
    ((cScriptPlayerMain*)GetPlayer(playerID))->Preview(pPreviewCommInterface);
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", cInSeq_Play);
#ifdef SKIP_ASM
/**
 * Plays one script player (cScriptPlayerMain_Play1, cScriptPlayerMain::Play).
 *
 * @param playerID  the script player
 * @param loopScript  nonzero to loop the script
 */
void cInSeq::Play(int playerID, int loopScript)
{
    ((cScriptPlayerMain*)GetPlayer(playerID))->Play1(loopScript);
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", cInSeq_PlayAll);
#ifdef SKIP_ASM
/**
 * Plays every script player on the used list (mpScriptUsed, linked through +0x50) with cInSeq_Play.
 *
 * Each node's id (+0x4) is passed with @p loopScript.
 *
 * @param loopScript  non-zero to loop the scripts
 */
void cInSeq::PlayAll(int loopScript)
{
    tScriptMainNode* node;

    node = (tScriptMainNode*)((void*)mpScriptUsed);
    if (((void*)node) != 0) {
        do {
            Play(node->index, loopScript);
            node = (tScriptMainNode*)(((void*)node->pNext));
        } while (((void*)node) != 0);
    }
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", cInSeq_Stop);
#ifdef SKIP_ASM
extern "C" void cScriptPlayerMain_Stop(cScriptPlayerMain* p);

/**
 * Stops one script player (cScriptPlayerMain_Stop).
 *
 * @param playerID  the script player
 */
void cInSeq::Stop(int playerID)
{
    ((cScriptPlayerMain*)GetPlayer(playerID))->Stop();
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", cInSeq_StopAll);
#ifdef SKIP_ASM
/**
 * Stops every playing script player (cInSeq_Stop on each node of mpScriptUsed).
 */
void cInSeq::StopAll()
{
    tScriptMainNode* n;
    for (n = mpScriptUsed; n != 0; n = n->pNext) {
        Stop(n->index);
    }
}
#endif
//100%
INCLUDE_ASM("inseq/inseq", cInSeq_Pause);
#ifdef SKIP_ASM
extern "C" void cScriptPlayerMain_Pause(cScriptPlayerMain* self);

/**
 * Pauses one script player (cScriptPlayerMain_Pause).
 *
 * @param playerID  the script player
 */
void cInSeq::Pause(int playerID)
{
    ((cScriptPlayerMain*)GetPlayer(playerID))->Pause();
}
#endif
//100%
INCLUDE_ASM("inseq/inseq", cInSeq_PauseAll);
#ifdef SKIP_ASM
/**
 * Pauses every playing script player (cInSeq_Pause on each node of mpScriptUsed).
 */
void cInSeq::PauseAll()
{
    tScriptMainNode* n;
    for (n = mpScriptUsed; n != 0; n = n->pNext) {
        Pause(n->index);
    }
}
#endif
//100%
INCLUDE_ASM("inseq/inseq", cInSeq_Resume);
#ifdef SKIP_ASM
extern "C" void cScriptPlayerMain_Resume(cScriptPlayerMain* self);

/**
 * Resumes one script player (cScriptPlayerMain_Resume).
 *
 * @param playerID  the script player
 */
void cInSeq::Resume(int playerID)
{
    ((cScriptPlayerMain*)GetPlayer(playerID))->Resume();
}
#endif
//100%
INCLUDE_ASM("inseq/inseq", cInSeq_ResumeAll);
#ifdef SKIP_ASM
/**
 * Resumes every playing script player (cInSeq_Resume on each node of mpScriptUsed).
 */
void cInSeq::ResumeAll()
{
    tScriptMainNode* n;
    for (n = mpScriptUsed; n != 0; n = n->pNext) {
        Resume(n->index);
    }
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", cInSeq_GetPlayer);
#ifdef SKIP_ASM
/**
 * Returns the script player of pool slot @p playerID (mpScriptHeap[playerID].script) when it has script data
 * (mpData).
 *
 * @param playerID  the slot
 * @return the cScriptPlayerMain, or 0 when that slot's player is not set up
 */
void* cInSeq::GetPlayer(int playerID)
{
    tScriptMainNode* nodes = mpScriptHeap;
    tScriptMainNode* playerNode = &nodes[playerID];
    return playerNode->script.mpData != 0 ? &playerNode->script : 0;
}
#endif

//100%
INCLUDE_ASM("inseq/inseq", cInSeq_GetScriptDataProjectID);
#ifdef SKIP_ASM
extern "C" int cScriptPlayerMain_GetProjectID(tInSeqScriptHeader* scriptHeader);

/**
 * Returns the project id of an InSeq script by forwarding the script data to cScriptPlayerMain_GetProjectID (header
 * word +0x4). No retail caller was found.
 *
 * @param scriptData  the script data
 * @return its projectID
 */
int cInSeq::GetScriptDataProjectID(tInSeqScriptHeader* scriptData) {
    return cScriptPlayerMain::GetProjectID_impl(scriptData);
}
#endif
//100%
INCLUDE_ASM("inseq/inseq", cInSeq_GetScriptDataSize);
#ifdef SKIP_ASM
extern "C" int cScriptPlayerMain_GetDataSize(tInSeqScriptHeader* scriptHeader);

/**
 * Returns the size of an InSeq script by forwarding the script data to cScriptPlayerMain_GetDataSize (header word
 * +0x8). No retail caller was found.
 *
 * @param scriptData  the script data
 * @return its size in bytes
 */
int cInSeq::GetScriptDataSize(tInSeqScriptHeader* scriptData) {
    return cScriptPlayerMain::GetDataSize_impl(scriptData);
}
#endif
//100%
INCLUDE_ASM("inseq/inseq", cInSeq_GetScriptDataNumEntities);
#ifdef SKIP_ASM
extern "C" unsigned char cScriptPlayerMain_GetNumEntities(tInSeqScriptHeader* scriptHeader);

/**
 * Returns the entity count of an InSeq script by forwarding the script data to cScriptPlayerMain_GetNumEntities
 * (header byte +0x1). No retail caller was found.
 *
 * @param scriptData  the script data
 * @return its numEntities
 */
unsigned char cInSeq::GetScriptDataNumEntities(tInSeqScriptHeader* scriptData) {
    return cScriptPlayerMain::GetNumEntities_impl(scriptData);
}
#endif
//100%
INCLUDE_ASM("inseq/inseq", cInSeq_GetScriptDataNumEntityVariations);
#ifdef SKIP_ASM
extern "C" int cScriptPlayerEntity_GetNumVariations1(tInSeqScriptEntityBlockHeader* blockHeader);

/**
 * Returns the number of variations of one entity of an InSeq script.
 *
 * cScriptPlayerMain_GetEntityScriptData finds the entity's block; cScriptPlayerEntity_GetNumVariations1 reads its
 * numVariations. No retail caller was found.
 *
 * @param scriptData  the script data
 * @param entityIndex  the entity index
 * @return the entity's number of variations
 */
extern "C" int cInSeq_GetScriptDataNumEntityVariations(char* scriptData, int entityIndex) {
    char* entityBlock = cScriptPlayerMain_GetEntityScriptData(scriptData, entityIndex);
    return cScriptPlayerEntity::GetNumVariations1_impl((tInSeqScriptEntityBlockHeader*)entityBlock);
}
#endif
