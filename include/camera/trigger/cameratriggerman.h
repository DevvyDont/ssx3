#ifndef CAMERA_TRIGGER_CAMERATRIGGERMAN_H
#define CAMERA_TRIGGER_CAMERATRIGGERMAN_H

// cCameraTriggerMan: the level's camera trigger volumes. It holds the trigger list streamed in with the track
// (streamIn / resolve), registers the triggers of the current game mode in the world's space hash (setTriggers:
// in-game or replay), and per view keeps the triggers a human rider is inside (an active list) and the order it
// entered them (a trigger stack), from which checkCollisions plays the enter / exit camera actions. One global
// instance, gCamTriggerMan. EA's source: d:/ssx/code/source/camera/trigger/cameratriggerman.cpp (preview assert
// path); retail keeps the ctor, dtor, init and initOnRestart in camera/trigger/cameratriggerman and the rest in
// camera/trigger/cameratriggerman (0x0016C9B0 cleanupOnExit ... 0x0016D320 checkCollisions).
//
// Size 0x5C: [R] cCameraTriggerMan::cCameraTriggerMan constructs the trigger list at 0x0, 2 active lists 4 bytes apart
// from 0x14 and 2 trigger stacks 0x20 apart from 0x1C (ending at 0x5C); the static initialiser func_00175A20 builds
// gCamTriggerMan (D_004C5830) with it, and the next .bss object (cfm_sav_Render_Halo_SUN_kSunColour_chasecameras) is
// 0x60 further (0x5C rounded to 16).
// [O] On Tour's cCameraTriggerMan is 0x5C with the same three members at the same offsets. No bases, no vtable.
//
// A FLAT layout: every field at its retail offset, no C++ inheritance or virtuals.
// Tags: [R] the constructor / destructor / init; [U] how retail code uses the field; [O] SSX On Tour's DWARF.

#include "layout.h"
#include "camera/trigger/cameratriggerlist.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "ai/rider.h"
#include "bx/memory.h"
#include "intersect/bxnash.h"

struct cActiveTriggerNode;

// One trigger a view's rider is inside (On Tour class cActiveTriggerNode, 0xC with two bools; retail's bools are
// words, so 0x10). [R] cActiveTriggerList::add: cMemMan_alloc(0x10, "Active Camera Trigger"), Trigger = the item, Next
// = the old head, IsNewFlag = IsActiveFlag = 1; [U] cCameraTriggerMan::checkCollisions plays the enter action of nodes
// whose IsNewFlag is set and the exit action (then cActiveTriggerList::remove) of nodes whose IsActiveFlag is clear.
struct cActiveTriggerNode {
    tCameraTrigger* Trigger;        // 0x0 [O]; [R] add stores the item; [U] checkCollisions reads its TriggerID (+0x0)
                                    //       and Enter / Exit actions (+0xC / +0x10)
    cActiveTriggerNode* Next;       // 0x4 [O]; [R] add links the old head; [U] checkCollisions walks it
    int IsNewFlag;                  // 0x8 [O] bool (word); [R] add = 1; [U] checkCollisions: enter when set
    int IsActiveFlag;               // 0xC [O] bool (word); [R] add = 1; [U] checkCollisions: exit when clear
};

CHECK_OFFSET(cActiveTriggerNode, Trigger, 0x0);
CHECK_OFFSET(cActiveTriggerNode, Next, 0x4);
CHECK_OFFSET(cActiveTriggerNode, IsNewFlag, 0x8);
CHECK_OFFSET(cActiveTriggerNode, IsActiveFlag, 0xC);
CHECK_SIZE(cActiveTriggerNode, 0x10);

// The triggers a view's rider is currently inside (On Tour class cActiveTriggerList, 0x4): a singly linked node list
// (methods cActiveTriggerList_* in camera/trigger/cameratriggerman and cameratriggervolumes).
struct tCameraTrigger;


struct cActiveTriggerList {
    cActiveTriggerNode* Head;       // 0x0 [O]; [R] cActiveTriggerList::cActiveTriggerList zeroes it; [U] purge /
                                    //       find / add / remove walk it

    void purge();
    cActiveTriggerNode* begin() { return Head; }
    void clearFlags();
    cActiveTriggerNode* find(tCameraTrigger* key);
    tCameraTrigger* find(unsigned int triggerID);
    void add(tCameraTrigger* item);
    cActiveTriggerNode* remove(cActiveTriggerNode* target);

    // Constructor (bound to its retail symbol) / destructor (g++ 2.95 names it _$_<n>cX).
    cActiveTriggerList();
    ~cActiveTriggerList();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

CHECK_OFFSET(cActiveTriggerList, Head, 0x0);
CHECK_SIZE(cActiveTriggerList, 0x4);

// The order in which a view's rider entered the triggers it is inside (On Tour class cCameraTriggerStack, 0x20).
struct cCameraTriggerStack {
    unsigned int NumTriggers;       // 0x00 [O]; [R] cCameraTriggerStack::init stores 0; [U] recordEnter pushes at
                                    //      TriggerIDStack[NumTriggers++]; recordExitGetNext compares it unsigned (sltu)
    unsigned int LastEnterPlayed;   // 0x04 [O]; [R] init stores 0; [U] recordEnter stores the entered id;
                                    //      recordExitGetNext compares the new top with it
    unsigned int TriggerIDStack[6]; // 0x08 [O]; [U] recordEnter / recordExitGetNext (+0x8 + i * 4); the stride of
                                    //      cCameraTriggerMan's stack array (0x20) bounds it to 6

    // Methods bound to their retail symbols by asm labels.
    void init();
    void recordEnter(unsigned int triggerId);
    bool recordExitGetNext(unsigned int triggerID, bool* playEnter, unsigned int* enterToPlay);

    cCameraTriggerStack();
};

CHECK_OFFSET(cCameraTriggerStack, NumTriggers, 0x00);
CHECK_OFFSET(cCameraTriggerStack, LastEnterPlayed, 0x04);
CHECK_OFFSET(cCameraTriggerStack, TriggerIDStack, 0x08);
CHECK_SIZE(cCameraTriggerStack, 0x20);

struct cRider;

struct cCameraTriggerMan {
    cCameraTriggerList TriggerList;             // 0x00 [O]; [R] the ctor runs
                                                //       cCameraTriggerList::cCameraTriggerList on this, the dtor
                                                //       cCameraTriggerList::~cCameraTriggerList; [U] init
                                                //       (cCameraTriggerList::init), streamIn (loadFromBuffer),
                                                //       loadTriggers (loadFromFile), purge / setTriggers / streamOut
                                                //       (cCameraTriggerMan_reset) walk Triggers (0x0) and NumTriggers (0x4);
                                                //       getTriggerList returns this
    cActiveTriggerList ActiveTriggerList[2];    // 0x14 [O]; [R] the ctor's 2-element loop (stride 4), the dtor's
                                                //       reverse loop; [U] init / initOnRestart / cleanupOnExit / purge
                                                //       purge both; checkCollisions uses [rider->mViewIndex]
    cCameraTriggerStack CameraTriggerStack[2];  // 0x1C [O]; [R] the ctor's 2-element loop (stride 0x20); [U] init /
                                                //       initOnRestart / cleanupOnExit / purge / streamOut reset 0x1C
                                                //       and 0x3C; checkCollisions uses [rider->mViewIndex]

    // Methods bound to their retail symbols by asm labels.
    void cleanupOnExit();
    void purge();
    void reset() __asm__("cCameraTriggerMan_reset");
    void streamOut();
    int loadTriggers(const char* file);
    void streamIn(char* stream);
    void init();
    void initOnRestart();
    void loadTriggersIfNotStreaming(const char* fileName);
    void unresolve();
    void setInGameTriggers();
    void setReplayTriggers();
    void checkCollisions(cRider& rider);
    static void doTriggerAction(cCTAction* action, cRider& rider);
    void resolve(void* rid, char* stream) __asm__("cCameraTriggerMan_resolve");

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    ~cCameraTriggerMan();
    static void operator delete(void* p) { operator_delete((int*)p); }
    cCameraTriggerMan();
    void setTriggers(int mask) __asm__("cCameraTriggerMan_setTriggers");
};

CHECK_OFFSET(cCameraTriggerMan, TriggerList, 0x00);
CHECK_OFFSET(cCameraTriggerMan, ActiveTriggerList, 0x14);
CHECK_OFFSET(cCameraTriggerMan, CameraTriggerStack, 0x1C);
CHECK_SIZE(cCameraTriggerMan, 0x5C);

struct cRider;

// checkCollisions' octree query (intersect/nash.h): flags the triggers the rider is in, or adds them to the list.
struct CameraCollisionCallback {
    cActiveTriggerList& ActiveTriggerList;
    cRider& rider;

    CameraCollisionCallback(cActiveTriggerList& atl, cRider& r) : ActiveTriggerList(atl), rider(r) {}

    void operator()(const nash::Cell& cell) const
    {
        for (nash::Node* node = cell.getinsidehead(nash::typed); node; node = node->getnextnode()) {
            cTypedSpaceNode* tnode = (cTypedSpaceNode*)node;
            if (tnode->gettype() != kSNT_CameraTrigger) continue;
            tCameraTrigger* trig = ((cCTNode*)tnode)->Trigger;
            if (!trig->Volume->containsPoint(*rider.getPosition())) continue;
            cActiveTriggerNode* active = ActiveTriggerList.find(trig);
            if (active) {
                active->IsActiveFlag = 1;
            } else {
                ActiveTriggerList.add(trig);
            }
        }
    }
};

CHECK_SIZE(CameraCollisionCallback, 0x8);

// The one instance (D_004C5830; built by the static initialiser func_00175A20, destroyed by it with flags 2).
extern cCameraTriggerMan gCamTriggerMan;

extern "C" int readBoundObj(void* reader, void** out);
extern "C" int readVolume(void* reader, void** out);
void gCamTriggerMan_resolve(void* self, int pFileBuffer);

#endif /* CAMERA_TRIGGER_CAMERATRIGGERMAN_H */
