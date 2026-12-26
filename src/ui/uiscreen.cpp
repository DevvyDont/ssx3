#include "vtable.h"
#include "common.h"
#include "ui/uiicon.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "ui/uipair.h"
#include "ui/uiprogress.h"
#include "ui/uitext.h"
#include "ui/uitextscroll.h"
#include "ui/uivector.h"
#include "ui/uidata.h"
#include "ui/uithing.h"
#include "ui/uiinput.h"
#include "ui/uiengine.h"
#include "ui/uislider.h"
#include "ui/uiscrollbar.h"
#include "ui/uistate.h"
#include "ui/uiscreen.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/refpack.h"
#include "fe/festaterewards.h"
#include "util/list.h"

//100%
INCLUDE_ASM("ui/uiscreen", deleteThread__9cUIThread);
#ifdef SKIP_ASM
/**
 * Unlinks an animation thread from its screen's thread list and deletes it.
 */
void cUIThread::deleteThread()
{
    removeFromList();
    delete this;
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", cUIScreen__cUIScreen);
#ifdef SKIP_ASM
extern "C" void destroyListNode__9cListNode(void*);
extern "C" void cUIThing__cUIThing(void* self, int flags) __asm__("_$_8cUIThing");
extern void* cUIScreen_vtbl_view[] __asm__("cUIScreen_vtbl");
extern void* cUIGroup_vtbl_view[] __asm__("cUIGroup_vtbl");

/**
 * Destroys a UI screen: frees its object table and its own copy of the screen data, then the embedded lists
 * and group.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
#if RETAIL_VTABLES
extern "C" void cUIScreen__cUIScreen(cUIScreen* self, int flags)
{
    VPTR_OF(cListNode, self) = cUIScreen_vtbl_view;
    if ((void*)self->mppObjectList != 0) {
        cMemMan_free(self->mppObjectList);
    }
    if ((void*)self->mpBuffer != 0 && (self->mAttrScreen & 2)) {
        cMemMan_free(self->mpBuffer);
    }
    VPTR_OF(cList, &self->mRootGroup.mList) = cList_vtbl;
    VPTR_OF(cListNode, &self->mRootGroup) = cUIGroup_vtbl_view;
    self->mRootGroup.mList.destroyList();
    char* rootGroup = (char*)&self->mRootGroup;
    VPTR_OF(cListNode, &self->mRootGroup.mList.mEnd) = cListNode_vtbl;
    self->mRootGroup.mList.mEnd.destroyListNode();
    VPTR_OF(cListNode, &self->mRootGroup.mList.mStart) = cListNode_vtbl;
    destroyListNode__9cListNode(&self->mRootGroup.mList);
    cUIThing__cUIThing(rootGroup, 2);
    VPTR_OF(cList, &self->mThreads) = cList_vtbl;
    self->mThreads.destroyList();
    VPTR_OF(cListNode, &self->mThreads.mEnd) = cListNode_vtbl;
    self->mThreads.mEnd.destroyListNode();
    VPTR_OF(cListNode, &self->mThreads.mStart) = cListNode_vtbl;
    destroyListNode__9cListNode(&self->mThreads);
    VPTR_OF(cListNode, self) = cListNode_vtbl;
    self->destroyListNode();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a UI screen: frees its object table and, when the screen owns it (mAttrScreen bit 1), its copy of the
 * screen data; the root group, the thread list and the list node are then destroyed by their own destructors.
 */
cUIScreen::~cUIScreen()
{
    if ((void*)mppObjectList != 0) {
        cMemMan_free(mppObjectList);
    }
    if ((void*)mpBuffer != 0 && (mAttrScreen & 2)) {
        cMemMan_free(mpBuffer);
    }
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under its own name, with g++ 2.95's delete flag, for the C callers.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cUIScreen__cUIScreen(cUIScreen* self, int flags)
{
    self->cUIScreen::~cUIScreen();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("ui/uiscreen", setData__9cUIScreenP15tUIScreenHeader);
#ifdef SKIP_ASM
extern "C" void* unpack(void* src, void* dst);
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Points the screen at its screen data, unpacking it first into a new "UIScreenData" buffer when it is
 * compressed.
 *
 * Sets mBufferAlloc when a buffer was allocated, and finds the keyframe and object blocks from the header.
 *
 * @param data  the screen data (On Tour tUIScreenHeader* pScreenHeader)
 */
void cUIScreen::setData(tUIScreenHeader* data)
{
    int size = unpacksizez((unsigned char*)data);
    if (size != 0) {
        char* buf = (char*)operator_new(size, "UIScreenData", 0x100, 0);
        mpBuffer = buf;
        tUIScreenHeader* old = data;
        data = (tUIScreenHeader*)buf;
        unpack(old, data);
        mAttrScreen |= 2;
    } else {
        mAttrScreen &= ~2;
    }
    mpScreenHeader = data;
    // ORIGINAL-PTR: the screen data is a file blob; its header holds the byte offsets of the keyframe and object blocks
    mpKeyframeBlock = (tUIKeyframeBlock*)((char*)data + data->mFrameBlockOffset);
    mpObjectBlock = (tUIObjectBlock*)((char*)data + data->mObjectBlockOffset);
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", getFrameByIndex__9cUIScreenUs);
#ifdef SKIP_ASM
/**
 * Finds a screen's keyframe header by frame number.
 *
 * The keyframe block (mpKeyframeBlock, +0x34) starts with the frame count; each header follows the previous one by its
 * mByteSize (+0x4). Returns the first header whose 16-bit mFrameNumber (+0x8) equals @p frame.
 *
 * @param frame  the frame number to find (On Tour index)
 * @return the frame header (On Tour tUIFrameHeader), or 0
 */
tUIFrameHeader* cUIScreen::getFrameByIndex(unsigned short frame)
{
    tUIKeyframeBlock* list = mpKeyframeBlock;
    // ORIGINAL-PTR: the frames follow the block's count and are variable-length records (each mByteSize bytes)
    tUIFrameHeader* frameHeader = (tUIFrameHeader*)(list + 1);
    unsigned int i;
    for (i = 0; i < list->mNumFrames; i++) {
        if (frameHeader->mFrameNumber == frame) {
            return frameHeader;
        }
        frameHeader = (tUIFrameHeader*)(((char*)frameHeader) + (int)frameHeader->mByteSize);
    }
    return 0;
}
#endif


//100%
INCLUDE_ASM("ui/uiscreen", getFrameByLabel__9cUIScreenUi);
#ifdef SKIP_ASM
/**
 * Looks up a keyframe label's frame number in the screen's keyframe block.
 *
 * @param label  the label's hash (On Tour hashname)
 * @return the frame number, or kNoFrame (0xFFFF) when the label is not found
 */
unsigned short cUIScreen::getFrameByLabel(unsigned int label)
{
    tUIKeyframeBlock* list = mpKeyframeBlock;
    // ORIGINAL-PTR: the frames follow the block's count and are variable-length records (each mByteSize bytes)
    tUIFrameHeader* entry = (tUIFrameHeader*)(list + 1);
    unsigned int i;
    for (i = 0; i < list->mNumFrames; i++) {
        if (((int)entry->mHashID) == label) {
            return entry->mFrameNumber;
        }
        entry = (tUIFrameHeader*)((char*)entry + ((int)entry->mByteSize));
    }
    return kNoFrame;
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", getPrimaryThread__9cUIScreen);
#ifdef SKIP_ASM
/**
 * Returns the screen's primary animation thread: the first one in mThreads with mIsPrimary (bit 25 of its word
 * at +0x10) set.
 *
 * @return that thread, or 0 when there is none
 */
cUIThread* cUIScreen::getPrimaryThread()
{
    cUIThread* n = (cUIThread*)mThreads.first();
    if (n != 0) {
        for (; !n->isSentinel(); n = (cUIThread*)n->mpNext) {
            if ((*(int*)&n->mStopFrameNumber >> 25) & 1) { // mIsPrimary
                return n;
            }
        }
    }
    return 0;
}
#endif

extern "C" void playFrame__9cUIScreenUsi(void* self, unsigned short frame, int flag);

//99.75%
INCLUDE_ASM("ui/uiscreen", jumpToFrame__9cUIScreenUs);
#ifdef SKIP_ASM
/**
 * Restarts the screen's animation at a given frame.
 *
 * Deletes the primary animation thread if there is one, then calls cUIScreen::playFrame(self, frame, 0).
 *
 * @param frame  frame to play from
 */
void cUIScreen::jumpToFrame(unsigned short frame)
{
    cUIThread* thread = getPrimaryThread();
    if (thread != 0) {
        thread->deleteThread();
    }
    playFrame(frame, 0);
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", playFrame__9cUIScreenUsi);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.

// PORT: the unit declares cUIScreen::playFrame as void; the body returns the new thread. Bound by asm label.

/**
 * Starts an animation thread at a frame; a primary thread (type 0) replaces the screen's current primary
 * thread.
 *
 * @param frame  the frame to start at
 * @param ThreadType  0 for the primary thread, otherwise an extra thread
 * @return the new thread
 */
void* cUIScreen::playFrame(unsigned short frame, int ThreadType)
{
    if (ThreadType == 0) {
        cUIThread* pPrimary = getPrimaryThread();
        if (pPrimary != 0) {
            pPrimary->deleteThread();
        }
    }
    cUIThread* pNewThread = new ("UIThread", 0x100, 0) cUIThread;
    pNewThread->setFrameIncrement(1);
    pNewThread->setStopFrameNumber(0xFFFF);
    pNewThread->setCurrentFrameNumber(frame);
    pNewThread->setLastFrameNumber(0xFFFF);
    pNewThread->mpNext = pNewThread;
    pNewThread->mpPrev = pNewThread;
    pNewThread->setActive(true);
    pNewThread->setPrimary(ThreadType == 0);
    mThreads.addToEnd(pNewThread);
    return pNewThread;
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", playFrameByThread__9cUIScreenP9cUIThread);
#ifdef SKIP_ASM
// Command handlers: every one is called with (self, list, cmd, thread); the unit's definitions declare only the
// parameters each reads, so they're bound here by asm label with the full argument list.
extern void cUIScreen_parseKeyframeSpawn_4(void *, void *, void *, void *) __asm__("parseKeyframeSpawn__9cUIScreenPvP18tUIKCPKeyframeJump");
extern void cUIScreen_parseObjectAnim_4(void *, void *, void *, void *) __asm__("parseObjectAnim__9cUIScreenP14tUIFrameHeaderP19tUIKCPObjectAnimate");
extern void cUIScreen_parseObjectSetPos_4(void *, void *, void *, void *) __asm__("parseObjectSetPos__9cUIScreeniPi");
extern void cUIScreen_parseObjectVisible_4(void *, void *, void *, void *) __asm__("parseObjectVisible__9cUIScreen");
extern void cUIScreen_parseEventAudio_4(void *, void *, void *, void *) __asm__("parseEventAudio__9cUIScreen");
extern void cUIScreen_parseEventTrigger_4(void *, void *, void *, void *) __asm__("parseEventTrigger__9cUIScreenPvPi");
extern void cUIScreen_parseScreenFocusGain_4(void *, void *, void *, void *) __asm__("parseScreenFocusGain__9cUIScreen");
extern void cUIScreen_parseScreenFocusLose_4(void *, void *, void *, void *) __asm__("parseScreenFocusLose__9cUIScreen");
extern void cUIScreen_parseScreenStart_4(void *, void *, void *, void *) __asm__("parseScreenStart__9cUIScreen");

/**
 * Advances a thread one frame (toward its stop frame, if any) and runs the commands of the frame it was on.
 *
 * Commands (tUIKCPBase::eKCPTag) 0x10-0x12 are keyframe stop, jump and spawn, 0x2x object and 0x3x event commands,
 * 0x40-0x43 screen and focus events.
 *
 * @param thread  the thread (On Tour cUIThread* pThread)
 */
void cUIScreen::playFrameByThread(cUIThread* thread)
{
    cUIThread *uiThread = thread;
    tUIFrameHeader *list;
    tUIKCPBase *cmd;
    unsigned int i;
    unsigned short CurrentFrame = uiThread->getCurrentFrameNumber();
    uiThread->setLastFrameNumber(uiThread->getCurrentFrameNumber());
    if (uiThread->mStopFrameNumber != cUIScreen::kNoFrame) {
        if (uiThread->getFrameIncrement() > 0) {
            if (uiThread->mLastFrameNumber < uiThread->mStopFrameNumber) {
                uiThread->mCurrentFrameNumber = uiThread->getCurrentFrameNumber() + uiThread->getFrameIncrement();
            }
        } else if (uiThread->getFrameIncrement() < 0) {
            if (uiThread->mLastFrameNumber > uiThread->mStopFrameNumber) {
                uiThread->mCurrentFrameNumber = uiThread->getCurrentFrameNumber() + uiThread->getFrameIncrement();
            }
        }
    } else {
        uiThread->mCurrentFrameNumber = uiThread->getCurrentFrameNumber() + uiThread->getFrameIncrement();
    }
    list = getFrameByIndex(CurrentFrame);
    // ORIGINAL-PTR: the frame's key-channel packets follow its header in the loaded screen data and are
    // variable-length (each mPacketSize bytes), so they are walked by byte offsets
    cmd = (tUIKCPBase *)(list + 1);
    if (list != 0) {
        i = 0;
        if (list->mNumKCP != 0) {
            do {
                switch (cmd->mTag) {
                case tUIKCPBase::kKCP_KeyframePause:
                    parseKeyframePause(list, cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_KeyframeJump:
                    parseKeyframeJump(list, (tUIKCPKeyframeJump*)cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_KeyframeSpawn:
                    cUIScreen_parseKeyframeSpawn_4(this, list, cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_ObjectAnim:
                    cUIScreen_parseObjectAnim_4(this, list, cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_ObjectSetPos:
                    cUIScreen_parseObjectSetPos_4(this, list, cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_ObjectVisible:
                    cUIScreen_parseObjectVisible_4(this, list, cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_EventTrigger:
                    cUIScreen_parseEventTrigger_4(this, list, cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_EventAudio:
                    cUIScreen_parseEventAudio_4(this, list, cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_ScreenStart:
                    cUIScreen_parseScreenStart_4(this, list, cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_ScreenEnd:
                    parseScreenEnd(list, cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_ScreenFocusGain:
                    cUIScreen_parseScreenFocusGain_4(this, list, cmd, uiThread);
                    break;
                case tUIKCPBase::kKCP_ScreenFocusLose:
                    cUIScreen_parseScreenFocusLose_4(this, list, cmd, uiThread);
                    break;
                }
                i++;
                cmd = (tUIKCPBase *)((char *)cmd + cmd->mPacketSize);
            } while (i < list->mNumKCP);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseKeyframePause__9cUIScreenP14tUIFrameHeaderP10tUIKCPBaseP9cUIThread);
#ifdef SKIP_ASM
/**
 * Handles a keyframe pause command by stopping the playing thread.
 *
 * Clears bit 24 of the flags at +0x10 of the thread @p pThread; the frame and command are unused.
 *
 * @param pFrame  the frame header holding the command (On Tour pFrame)
 * @param pKCP  the command (On Tour pKCP)
 * @param pThread  the animation thread being played (On Tour pThread)
 */
void cUIScreen::parseKeyframePause(tUIFrameHeader* pFrame, tUIKCPBase* pKCP, cUIThread* pThread)
{
    *(unsigned int*)&pThread->mStopFrameNumber &= 0xFEFFFFFFU;
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", cUIScreen_parseKeyframeJump);
#ifdef SKIP_ASM
/**
 * Runs a keyframe jump command: moves the thread to the frame with the command's label.
 *
 * @param pFrame  the frame's command list (unused)
 * @param pKCP  the jump command; its label hash is mFrameHashName
 * @param pThread  the thread to move
 */
void cUIScreen::parseKeyframeJump(tUIFrameHeader* pFrame, tUIKCPKeyframeJump* pKCP, cUIThread* pThread)
{
    // ORIGINAL-PTR: the frames follow the block's count and are variable-length records (each mByteSize bytes)
    tUIFrameHeader* entry = (tUIFrameHeader*)(mpKeyframeBlock + 1);
    unsigned int i;
    for (i = 0; i < mpKeyframeBlock->mNumFrames; i++) {
        if (entry->mHashID == pKCP->mFrameHashName) {
            pThread->mCurrentFrameNumber = entry->mFrameNumber;
            return;
        }
        entry = (tUIFrameHeader*)((char*)entry + ((int)entry->mByteSize));
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseKeyframeSpawn__9cUIScreenPvP18tUIKCPKeyframeJump);
#ifdef SKIP_ASM
/**
 * Runs a keyframe spawn command: starts an extra thread at the frame with the command's label.
 *
 * @param pFrame  the frame's command list (unused; On Tour pFrame)
 * @param pKCP  the spawn command; its label hash is mFrameHashName (On Tour pKCP)
 */
void cUIScreen::parseKeyframeSpawn(void* pFrame, tUIKCPKeyframeJump* pKCP)
{
    // ORIGINAL-PTR: the frames follow the block's count and are variable-length records (each mByteSize bytes)
    tUIFrameHeader* entry = (tUIFrameHeader*)(mpKeyframeBlock + 1);
    unsigned int i;
    for (i = 0; i < mpKeyframeBlock->mNumFrames; i++) {
        if (entry->mHashID == pKCP->mFrameHashName) {
            playFrame(entry->mFrameNumber, 1);
            return;
        }
        entry = (tUIFrameHeader*)((char*)entry + ((int)entry->mByteSize));
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseObjectAnim__9cUIScreenP14tUIFrameHeaderP19tUIKCPObjectAnimate);
#ifdef SKIP_ASM
extern "C" cUIThing* getObjectByHashName__9cUIScreenUi(cUIScreen* self, int hash);
// PORT: callers pass a 5th arg (0) that cUIThing::playAnimation never reads
extern "C" void playAnimation__8cUIThingP12cUIAnimationUcUsb(void* self, void* anim, unsigned char mode, unsigned short v, int x);

/**
 * Handles a keyframe command that starts an animation on one of the screen's objects.
 *
 * The command holds the object hash (+0x8), the animation hash (+0x4) and the playback mode (+0xC). When both are found
 * the animation plays on the object from the frame number at @p pFrame +0x8, not expiring.
 *
 * @param pFrame  the frame header holding the command (On Tour pFrame)
 * @param msg  the command (On Tour pKCP)
 */
void cUIScreen::parseObjectAnim(tUIFrameHeader* pFrame, tUIKCPObjectAnimate* msg)
{
    void* obj = getObjectByHashName(msg->mObjectHashID);
    if (obj != 0) {
        void* anim = mpState->mpEngine->mAnimBank.getAnimationByHashName((int)msg->mAnimationID);
        if (anim != 0) {
            playAnimation__8cUIThingP12cUIAnimationUcUsb(obj, anim, *(unsigned char*)&msg->mPlaybackStatus, pFrame->mFrameNumber, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseObjectSetPos__9cUIScreeniPi);
#ifdef SKIP_ASM
/**
 * Handles a keyframe command that sets one of the screen's objects' channel values directly.
 *
 * Finds the object named by the hash in @p msg [1], removes any running animation from it and passes the channel count
 * @p msg [2] and the 16-bit values from @p msg [3] on to its setChannelDataKCP (virtual slot 13).
 *
 * @param pFrame  the frame header holding the command (On Tour pFrame)
 * @param msg  the command words (On Tour pKCP)
 */
void cUIScreen::parseObjectSetPos(int pFrame, int* msg)
{
    cUIThing* obj = getObjectByHashName(msg[1]);
    if (obj != 0) {
        obj->deleteAnimation();
        obj->setChannelDataKCP(msg[2], (short*)&msg[3]);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseObjectVisible__9cUIScreen);
#ifdef SKIP_ASM
/**
 * Handles a keyframe visibility command; does nothing in this build.
 */
void cUIScreen::parseObjectVisible()
{
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseEventAudio__9cUIScreen);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * cUIScreen::playFrameByThread dispatches keyframe command 0x31 to it (0x30 goes to cUIScreen::parseEventTrigger); it
 * sits between cUIScreen::parseObjectVisible and cUIScreen::parseEventTrigger.
 */
void cUIScreen::parseEventAudio()
{
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseEventTrigger__9cUIScreenPvPi);
#ifdef SKIP_ASM
/**
 * Handles a keyframe event command by raising a screen event.
 *
 * The owning state (mpState) gets the event hash @p msg [1] through onScreenEvent (virtual slot 16); when it does not
 * take it, its engine's custom interface (mpEngine->mpCustom), if any, gets it through its onScreenEvent (slot 3).
 *
 * @param pFrame  the frame header holding the command (On Tour pFrame)
 * @param msg  the command words; word 1 is the event hash (On Tour pKCP)
 */
void cUIScreen::parseEventTrigger(void* pFrame, int* msg)
{
    cUIState* state = mpState;
    if (!state->onScreenEvent(this, msg[1])) {
        cUICustomInterface* customInterface = mpState->mpEngine->mpCustom;
        if (customInterface != 0) {
            customInterface->onScreenEvent(this, msg[1]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseScreenFocusGain__9cUIScreen);
#ifdef SKIP_ASM
/**
 * Handles a keyframe command that marks the owning state as having gained focus.
 *
 * If the screen has an owning state (mpState), sets its mode to kGAINFOCUS.
 */
void cUIScreen::parseScreenFocusGain()
{
    cUIState* state = mpState;
    if (state != 0) {
        state->mAttrBits.mMode = cUIState::kGAINFOCUS;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseScreenFocusLose__9cUIScreen);
#ifdef SKIP_ASM
/**
 * Runs a screen focus-lose command: unfocuses the screen's root group and sets the owning state's mode to
 * kLOSETRANSITION.
 */
void cUIScreen::parseScreenFocusLose()
{
    mRootGroup.setFocus(0);
    cUIState* state = mpState;
    if (state != 0) {
        state->mAttrBits.mMode = cUIState::kLOSETRANSITION;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseScreenStart__9cUIScreen);
#ifdef SKIP_ASM
/**
 * Handles a keyframe screen-start command; does nothing in this build.
 */
void cUIScreen::parseScreenStart()
{
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", parseScreenEnd__9cUIScreenP14tUIFrameHeaderP10tUIKCPBaseP9cUIThread);
#ifdef SKIP_ASM
/**
 * Handles a keyframe screen-end command: stops the thread and marks the owning state as finished.
 *
 * Clears bit 24 of the thread's flags at +0x10, then, if the screen has an owning state (mpState), sets its mode to
 * kLOSEFOCUS.
 *
 * @param pFrame  the frame header holding the command (On Tour pFrame)
 * @param pKCP  the command (On Tour pKCP)
 * @param pThread  the animation thread being played (On Tour pThread)
 */
void cUIScreen::parseScreenEnd(tUIFrameHeader* pFrame, tUIKCPBase* pKCP, cUIThread* pThread)
{
    *(unsigned int*)&pThread->mStopFrameNumber &= 0xFEFFFFFFU;
    cUIState* state = mpState;
    if (state != 0) {
        state->mAttrBits.mMode = cUIState::kLOSEFOCUS;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", createAllObjects__9cUIScreen);
#ifdef SKIP_ASM
struct cListNode;
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
extern "C" cUIThing* createObjectByStruct__9cUIScreenP13tUIBaseObject(cUIScreen* self, tUIBaseObject* rec);
extern "C" void* MEM_fill(void* dst, int c, int n);

/**
 * Creates every widget described in the screen's object block, registers it by name and tells the state about
 * each one.
 *
 * The objects go into a "UIScreenObjs" table and the screen's list; the state's slot 18 (onWidgetCreate) then
 * sees each one.
 */
void cUIScreen::createAllObjects()
{
    tUIObjectBlock* data = mpObjectBlock;
    // ORIGINAL-PTR: the object records follow the block's count and are variable-length (each mByteSize bytes)
    tUIBaseObject* rec = (tUIBaseObject*)(data + 1);
    if (data->mNumObjects != 0) {
        mppObjectList =
            (cUIThing**)operator_new(data->mNumObjects * 4, "UIScreenObjs", 0x20000000, 0);
        MEM_fill(mppObjectList, 0, mpObjectBlock->mNumObjects * 4);
    }
    cUIThing** out = mppObjectList;
    for (unsigned int i = 0; i < mpObjectBlock->mNumObjects; i++) {
        cUIThing* obj = createObjectByStruct(rec);
        if (obj != 0) {
            *out++ = obj;
            obj->mHashName = rec->mHashID;
            mRootGroup.mList.addToEnd((cListNode*)obj);
        }
        rec = (tUIBaseObject*)((char*)rec + rec->mByteSize);
    }
    for (unsigned int i = 0; i < mpObjectBlock->mNumObjects; i++) {
        void* uiObj = mppObjectList[i];
        if (uiObj != 0) {
            cUIState* state = mpState;
            state->onWidgetCreate((cUIThing*)uiObj);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", createObjectByHashName__9cUIScreeni);
#ifdef SKIP_ASM
/**
 * Creates the object of a UI screen whose record has hash name @p key.
 *
 * Walks the screen's object records (mpObjectBlock's mNumObjects of them, each mByteSize long, matched by mHashID);
 * the match is built with cUIScreen::createObjectByStruct and gets @p key as its mHashName.
 *
 * @param key  the object hash name
 * @return the new object, or 0 when no record matches
 */
void* cUIScreen::createObjectByHashName(int key)
{
    // ORIGINAL-PTR: the object records follow the block's count and are variable-length (each mByteSize bytes)
    tUIBaseObject* record = (tUIBaseObject*)(mpObjectBlock + 1);
    unsigned int i;
    for (i = 0; i < mpObjectBlock->mNumObjects; i++) {
        if (((int)record->mHashID) == key) {
            cUIThing* obj = createObjectByStruct(record);
            obj->mHashName = key;
            return obj;
        }
        record = (tUIBaseObject*)((char*)record + record->mByteSize);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", createObjectByStruct__9cUIScreenP13tUIBaseObject);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as fresh memory (no aliasing with the record or the vtables).
extern "C" void* cUIThing_cUIThing(void* self, void* screen, int a2);
extern "C" void* tAttrIcon_tAttrIcon1(void* self);
extern "C" void* cList_cList(void* self);
extern "C" void* __9tAttrMenu(void* self);
extern "C" void* __9tAttrPair(void* self);
extern "C" void* cUIListBox_cUIListBox(void* mem, void* screen, int a2);
extern "C" void* cUITextScroll_cUITextScroll(void* mem, void* screen, int a2);
extern "C" void* cUIVector_cUIVector(void* mem, void* screen, int a2);

static inline void* alloc_D078(unsigned int size, const char* tag)
{
    return operator new(size, tag, 0x20000000, 0);
}

/**
 * Creates the widget a screen-data record describes, by record type, and adopts the child widgets it names.
 *
 * Types (tUIBaseObject::eUIObjectType): 0x10 group, 0x11 icon, 0x12 list box, 0x13 menu, 0x15 pair, 0x16 slider, 0x17
 * text, 0x18 vector, 0x19 progress, 0x20 text scroll, 0x21 scroll. Each kind is built inline or by its constructor and
 * reads the record in its virtual setUIData; the container kinds also adopt the children their records name (tUIGroup,
 * tUIMenu, tUIPair, tUIProgress, tUIScrollBar, tUISlider, tUITextScroll in ui/uidata.h).
 *
 * @param rec  the object record (On Tour tUIBaseObject* pObject)
 * @return the new widget, or 0 for an unknown type
 */
cUIThing* cUIScreen::createObjectByStruct(tUIBaseObject* rec)
{
    switch (rec->mTag) {
    case tUIBaseObject::kUIObj_Icon: {
#if RETAIL_VTABLES
        cUIIcon* created = (cUIIcon*)alloc_D078(sizeof(cUIIcon), "UIIcon");
        cUIThing_cUIThing(created, this, 0);
        VPTR_OF(cListNode, created) = cUIIcon_vtbl;
        tAttrIcon_tAttrIcon1(&created->mAttrIcon);
        created->mTextureID = -1;
        created->mpTextureElem = 0;
#else
        cUIIcon* created = new ("UIIcon", 0x20000000, 0) cUIIcon(this, 0);
#endif /* RETAIL_VTABLES */
        created->setUIData(rec);
        return created;
    }
    case tUIBaseObject::kUIObj_Group: {
        cUIGroup* created = new ("cUIGroup", 0x20000000, 0) cUIGroup(this, 0);
        tUIGroup* data = (tUIGroup*)rec;
        tUIPlaceWidget* pPBW = data->mWidgets;
        for (unsigned int i = 0; i < data->mNumWidgets; i++, pPBW++) {
            cUIThing* child = getObjectByHashName(pPBW->mHashID);
            if (child != 0) {
                child->removeFromList();
                child->mpParent = created;
                created->mList.addToEnd((cListNode*)child);
            }
        }
        created->setUIData(rec);
        return created;
    }
    case tUIBaseObject::kUIObj_ListBox: {
#if RETAIL_VTABLES
        cUIListBox* created =
            (cUIListBox*)cUIListBox_cUIListBox(alloc_D078(sizeof(cUIListBox), "UIListBox"), this, 0);
#else
        cUIListBox* created = new ("UIListBox", 0x20000000, 0) cUIListBox(this, 0);
#endif /* RETAIL_VTABLES */
        created->setUIData(rec);
        return created;
    }
    case tUIBaseObject::kUIObj_Menu: {
#if RETAIL_VTABLES
        cUIMenu* created = (cUIMenu*)alloc_D078(sizeof(cUIMenu), "UIMenu");
        cUIThing_cUIThing(created, this, 0);
        VPTR_OF(cListNode, created) = cUIGroup_vtbl_view;
        cList_cList(&created->mList);
        VPTR_OF(cListNode, created) = cUIMenu_vtbl;
        __9tAttrMenu(&created->mAttrMenu);
        created->mStoredIndex = 0xFF;
        created->mScrollItemCurrent = 0;
        created->mScrollItemNum = 0;
        created->mScrollItemNumVisible = 0;
        created->mScrollItemOffset = 0;
        created->mpScrollBar = 0;
        created->mpSelected = 0;
#else
        cUIMenu* created = new ("UIMenu", 0x20000000, 0) cUIMenu(this, 0);
#endif /* RETAIL_VTABLES */
        tUIMenu* data = (tUIMenu*)rec;
        tUIPlaceWidget* pPBW = data->mWidgets;
        for (unsigned int i = 0; i < data->mNumWidgets; i++, pPBW++) {
            cUIThing* child = getObjectByHashName(pPBW->mHashID);
            if (child != 0) {
                child->removeFromList();
                child->mpParent = created;
                created->mList.addToEnd((cListNode*)child);
            }
        }
        created->setUIData(rec);
        return created;
    }
    case tUIBaseObject::kUIObj_Pair: {
#if RETAIL_VTABLES
        cUIPair* created = (cUIPair*)alloc_D078(sizeof(cUIPair), "UIPair");
        tUIPlaceWidget* pPBW = ((tUIPair*)rec)->mWidgets;
        cUIThing_cUIThing(created, this, 0);
        VPTR_OF(cListNode, created) = cUIPair_vtbl;
        __9tAttrPair(&created->mAttrPair);
        created->mAttr.mActive = true;
        created->mpEntry = 0;
        created->mpWidget = 0;
#else
        cUIPair* created = new ("UIPair", 0x20000000, 0) cUIPair(this, 0);
        tUIPlaceWidget* pPBW = ((tUIPair*)rec)->mWidgets;
#endif /* RETAIL_VTABLES */
        created->setUIData(rec);
        cUIThing* child = getObjectByHashName(pPBW[0].mHashID);
        if (child != 0) {
            child->removeFromList();
            child->mpParent = created;
            cUIThing* old = created->mpEntry;
            if (old != 0)
                delete old;
            created->mpEntry = child;
        }
        child = getObjectByHashName(pPBW[1].mHashID);
        if (child != 0) {
            child->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
            child->removeFromList();
            child->mpParent = created;
            cUIThing* old = created->mpWidget;
            if (old != 0)
                delete old;
            created->mpWidget = child;
        }
        return created;
    }
    case tUIBaseObject::kUIObj_Progress: {
#if RETAIL_VTABLES
        cUIProgress* created = (cUIProgress*)alloc_D078(sizeof(cUIProgress), "cUIProgress");
        tUIProgress* data = (tUIProgress*)rec;
        cUIThing_cUIThing(created, this, 0);
        created->mpObjBackground = 0;
        created->mpObjKnob = 0;
        created->mValue = 0;
        created->mNumValues = 0;
        created->mBackWidth = 0;
        VPTR_OF(cListNode, created) = cUIProgress_vtbl;
#else
        cUIProgress* created = new ("cUIProgress", 0x20000000, 0) cUIProgress(this, 0);
        tUIProgress* data = (tUIProgress*)rec;
#endif /* RETAIL_VTABLES */
        created->setUIData(rec);
        {
            cUIThing* child = getObjectByHashName(data->mBackground.mHashID);
            if (child != 0) {
                child->removeFromList();
                child->mpParent = created;
                created->mpObjBackground = child;
            }
        }
        {
            cUIThing* child = getObjectByHashName(data->mKnob.mHashID);
            if (child != 0) {
                child->removeFromList();
                child->mpParent = created;
                created->mpObjKnob = child;
            }
        }
        return created;
    }
    case tUIBaseObject::kUIObj_ScrollBar: {
#if RETAIL_VTABLES
        cUIScrollBar* created = (cUIScrollBar*)alloc_D078(sizeof(cUIScrollBar), "cUIScroll");
        tUIScrollBar* data = (tUIScrollBar*)rec;
        cUIThing_cUIThing(created, this, 0);
        created->mpObjBackground = 0;
        created->mpObjKnob = 0;
        created->mpUpArrow = 0;
        created->mpDownArrow = 0;
        created->mpHideOnEmpty = 0;
        created->meHideState = 0;
        created->mValue = 0;
        created->mNumValues = 0;
        created->mPage = 0;
        created->mszUpAnimation[0] = 0;
        created->mszDownAnimation[0] = 0;
        VPTR_OF(cListNode, created) = cUIScrollBar_vtbl;
#else
        cUIScrollBar* created = new ("cUIScroll", 0x20000000, 0) cUIScrollBar(this, 0);
        tUIScrollBar* data = (tUIScrollBar*)rec;
#endif /* RETAIL_VTABLES */
        created->setUIData(rec);
        {
            cUIThing* child = getObjectByHashName(data->mBackground.mHashID);
            if (child != 0) {
                child->removeFromList();
                child->mpParent = created;
                created->mpObjBackground = child;
            }
        }
        {
            cUIThing* child = getObjectByHashName(data->mKnob.mHashID);
            if (child != 0) {
                child->removeFromList();
                child->mpParent = created;
                created->mpObjKnob = child;
            }
        }
        return created;
    }
    case tUIBaseObject::kUIObj_Slider: {
#if RETAIL_VTABLES
        cUISlider* created = (cUISlider*)alloc_D078(sizeof(cUISlider), "cUISlider");
        tUISlider* data = (tUISlider*)rec;
        cUIThing_cUIThing(created, this, 0);
        created->mValue = 0;
        created->mNumValues = 0;
        created->mStartPixel = 0;
        created->mBackWidth = 0;
        created->mpObjBackground = 0;
        created->mpObjKnob = 0;
        VPTR_OF(cListNode, created) = cUISlider_vtbl;
#else
        cUISlider* created = new ("cUISlider", 0x20000000, 0) cUISlider(this, 0);
        tUISlider* data = (tUISlider*)rec;
#endif /* RETAIL_VTABLES */
        created->setUIData(rec);
        {
            cUIThing* child = getObjectByHashName(data->mBackground.mHashID);
            if (child != 0) {
                child->removeFromList();
                child->mpParent = created;
                created->mpObjBackground = child;
            }
        }
        {
            cUIThing* child = getObjectByHashName(data->mKnob.mHashID);
            if (child != 0) {
                child->removeFromList();
                child->mpParent = created;
                created->mpObjKnob = child;
            }
        }
        return created;
    }
    case tUIBaseObject::kUIObj_Text: {
        cUIText* created = new ("UIText", 0x20000000, 0) cUIText(this, 0);
        created->setUIData(rec);
        return created;
    }
    case tUIBaseObject::kUIObj_TextScroll: {
#if RETAIL_VTABLES
        cUITextScroll* created =
            (cUITextScroll*)cUITextScroll_cUITextScroll(alloc_D078(sizeof(cUITextScroll), "cUITextScroll"), this, 0);
#else
        cUITextScroll* created = new ("cUITextScroll", 0x20000000, 0) cUITextScroll(this, 0);
#endif /* RETAIL_VTABLES */
        tUITextScroll* data = (tUITextScroll*)rec;
        // ORIGINAL-PTR: a text scroll's record is variable-length: its mNumItems item widgets follow it
        tUIPlaceWidget* pPBW = (tUIPlaceWidget*)(data + 1);
        for (unsigned int i = 0; i < data->mNumItems; i++, pPBW++) {
            cUIThing* child = getObjectByHashName(pPBW->mHashID);
            if (child != 0) {
                child->removeFromList();
                child->mpParent = created;
                created->mList.addToEnd((cListNode*)child);
            }
        }
        created->setUIData(rec);
        return created;
    }
    case tUIBaseObject::kUIObj_Vector: {
#if RETAIL_VTABLES
        cUIVector* created = (cUIVector*)cUIVector_cUIVector(alloc_D078(sizeof(cUIVector), "UIVector"), this, 0);
#else
        cUIVector* created = new ("UIVector", 0x20000000, 0) cUIVector(this, 0);
#endif /* RETAIL_VTABLES */
        created->setUIData(rec);
        return created;
    }
    }
    return 0;
}
#endif


//100%
INCLUDE_ASM("ui/uiscreen", onInput__9cUIScreenPC8cUIInput);
#ifdef SKIP_ASM
/**
 * Passes controller input to the screen's root group (mRootGroup).
 *
 * @param pInput  the input
 * @return whether the input was handled
 */
bool cUIScreen::onInput(const cUIInput* pInput)
{
    return mRootGroup.onInput(pInput);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ui/uiscreen", update__9cUIScreen);
#ifdef SKIP_ASM
/**
 * Runs the screen's animation threads for a frame, deleting finished ones, then updates the root group.
 *
 * The group is updated with the primary thread's frame (or the first thread's).
 */
void cUIScreen::update()
{
    cUIThread* n = (cUIThread*)mThreads.first();
    if (((void*)n) != 0) {
        while (!n->isSentinel()) {
            void* next = n->mpNext;
            if (n->mLastFrameNumber != n->mCurrentFrameNumber) {
                this->playFrameByThread(n);
#if RETAIL_VTABLES
                // the flag byte (0x13) read as a signed byte; mIsActive's word read keeps one more register
                int flags = *(signed char*)((char*)n + 0x13);
                if ((flags & 1) == 0) {
#else
                if (n->mIsActive == 0) {
#endif /* RETAIL_VTABLES */
                    n->removeFromList();
                    delete n;
                }
            }
            n = (cUIThread*)next;
        }
    }
    unsigned short frame = 0xFFFF;
    cUIThread* thread = this->getPrimaryThread();
    if (thread != 0) {
        frame = thread->mCurrentFrameNumber;
    } else {
        thread = (cUIThread*)mThreads.first();
        if (thread != 0) {
            frame = thread->mCurrentFrameNumber;
        }
    }
    mRootGroup.update(frame);
}
#endif

//100%
INCLUDE_ASM("ui/uiscreen", getObjectByHashName__9cUIScreenUi);
#ifdef SKIP_ASM
/**
 * Finds a screen widget by its name hash.
 *
 * @param hash  the name's hash (On Tour hashname)
 * @return the widget, or 0
 */
cUIThing* cUIScreen::getObjectByHashName(unsigned int hash)
{
    cUIThing** objs = mppObjectList;
    if (objs != 0) {
        for (unsigned int i = 0; i < mpObjectBlock->mNumObjects; i++) {
            cUIThing* uiObj = objs[i];
            if (((void*)uiObj) != 0 && uiObj->mHashName == hash) {
                return uiObj;
            }
        }
    }
    return 0;
}
#endif
