#ifndef CAMERA_TRIGGER_CAMERATRIGGERLIST_H
#define CAMERA_TRIGGER_CAMERATRIGGERLIST_H

// cCameraTriggerList: the camera triggers of a level, loaded from a buffer: the trigger array ("Camera Trigger
// Array", one tCameraTrigger* per trigger), their count, the next trigger ID, the format cookie (version; loading
// requires 7) and a time stamp. Methods in camera/trigger/cameratriggerlist and camera/trigger/cameratriggerlist.
//
// Size 0x14 (On Tour's; retail's methods reach Time at size - 4). Member names are EA's, from SSX On Tour's PSP DWARF
// ([O]); every retail access through `this` falls on a member start (tools/gen/self_offsets.py). [U] retail use.

#include "intersect/bxnash.h"
#include "layout.h"
#include "bx/memory.h"

struct tCameraTrigger;
struct cCTVolume;               // camera/trigger/cameratriggervolumes.h
struct cCTAction;               // camera/trigger/cameratriggeractions.h

// A trigger's node in the world's octree, of type kSNT_CameraTrigger.
struct cCTNode : cTypedSpaceNode {
    tCameraTrigger* Trigger;        // 0 while it is not filed
};

CHECK_OFFSET(cCTNode, Trigger, 0x0C);
CHECK_SIZE(cCTNode, 0x10);

// Where it is, and what it does to the camera of a rider who comes in or goes out. The names are EA's, from SSX On
// Tour's debug data.
struct tCameraTrigger {
    unsigned int TriggerID;         // 0x00 [O]; [R] ctor 0; [U] checkCollisions: recordEnter / recordExit key
    unsigned int GameMode;          // 0x04 [O]; [R] ctor 3
    cCTVolume* Volume;              // 0x08 [O]; [R] ctor 0
    cCTAction* EnterAction;         // 0x0C [O]; [R] ctor 0; [U] checkCollisions plays it on entry
    cCTAction* ExitAction;          // 0x10 [O]; [R] ctor 0; [U] checkCollisions plays it on exit
    cCTNode SpaceNode;              // 0x14 [O]; [R] ctor: type (0x1C) = 4

    tCameraTrigger()
    {
        SpaceNode.settype(kSNT_CameraTrigger);
        Volume = 0;
        EnterAction = 0;
        ExitAction = 0;
        TriggerID = 0;
        GameMode = 3;
    }
    ~tCameraTrigger();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

CHECK_OFFSET(tCameraTrigger, TriggerID, 0x00);
CHECK_OFFSET(tCameraTrigger, GameMode, 0x04);
CHECK_OFFSET(tCameraTrigger, Volume, 0x08);
CHECK_OFFSET(tCameraTrigger, EnterAction, 0x0C);
CHECK_OFFSET(tCameraTrigger, ExitAction, 0x10);
CHECK_OFFSET(tCameraTrigger, SpaceNode, 0x14);
CHECK_SIZE(tCameraTrigger, 0x24);

// The camera trigger loaders' result. [O] On Tour's enum eCamLoadErrorStatus, names and values (loadFromBuffer and
// readHeader return it); [U] cCameraTriggerList::loadFromBuffer returns eCamLoadErrorCookieMismatch for a file whose
// cookie is not kCookie.
enum eCamLoadErrorStatus {
    eCamLoadErrorNone = 0, eCamLoadErrorMissingFile = 1, eCamLoadErrorCouldNotLoadFile = 2,
    eCamLoadErrorCookieMismatch = 3, eCamLoadErrorInvalidVolumeType = 4, eCamLoadErrorInvalidBoundObjType = 5,
    eCamLoadErrorInvalidActionType = 6
};


struct cCameraTriggerList {
    // The trigger file version this build reads (name ours): [U] loadFromBuffer rejects any other Cookie and passes it
    // to readHeader and readTrigger.
    enum { kCookie = 7, kMaxTriggers = 120 };
    tCameraTrigger** Triggers;      // 0x00 [O]; [U] loadFromBuffer allocates it (NumTriggers entries)
    int NumTriggers;                // 0x04 [O]; [U] readHeader reads it from the stream
    unsigned int NextID;            // 0x08 [O]; [U] readHeader reads it
    int Cookie;                     // 0x0C [O]; [U] readCookie reads it; loadFromBuffer requires kCookie and stores it
    int Time;                       // 0x10 [O]; [U] readHeader reads it

    // Methods bound to their retail symbols by asm labels.
    void init();
    void reset();
    void purge();
    int* findTrigger(int key);
    int loadFromFile(const char* name);
    int loadFromBuffer(char* buffer);
    bool insert(tCameraTrigger* trigger, int index);
    void initHeader();
    void readCookie(char** src);
    int readHeader(char** src, int cookie);

    // Constructor (bound to its retail symbol) / destructor (g++ 2.95 names it _$_<n>cX).
    cCameraTriggerList();
    ~cCameraTriggerList();
    static void operator delete(void* p) { operator_delete((int*)p); }
    static int headerSize();
};

CHECK_OFFSET(cCameraTriggerList, Triggers, 0x00);
CHECK_OFFSET(cCameraTriggerList, Cookie, 0x0C);
CHECK_SIZE(cCameraTriggerList, 0x14);

extern "C" void BracketHeadingRadians(float* angle);
extern "C" void BracketPitchRadians(float* angle);

#endif /* CAMERA_TRIGGER_CAMERATRIGGERLIST_H */
