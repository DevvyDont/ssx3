#ifndef AI_FOCUSBOX_H
#define AI_FOCUSBOX_H

// cFocusMan: the AI's focus manager - keeps up to 6 focus boxes (riders, the script engine's focus box) and the list of
// world instances currently "in focus" around them. update walks the game's nash cell tree when a box moved 2000 or
// more (or every 20 AI ticks), collects the instances in range (FocusQuery::addcell), flags them (0x100 in focus, 0x200
// pass parity) and runs cWScriptMan_up/downFocusScript for those that entered / left focus. One instance in
// cAI::FocusMan (ai/ai.h, 0xA4). EA's source: d:/ssx/code/source/ai/focusbox.cpp (10 of the preview's 12 references
// to that assert path are inside its FocusQuery::addcell and cFocusMan methods, 0x00101380 .. 0x00103240); retail code
// is in ai/focusbox.cpp (0x00101B60 .. 0x0010369C).
// Size 0x8E0: [R] cAI::cAI does cMemMan_alloc(0x8E0, "FocusMan", 0, 0) and constructs it inline: NumBoxes = 0, six
// empty FocusRecord ctors, LastUpdateTick = -1, IsEven = 1 (a word: sw), NumFocusInstances = 0. cAI's destructor frees
// it with plain operator delete. No base classes, no vtable.
//
// A FLAT layout, like main/game.h. Tags: [R] the inline constructor and allocation in cAI::cAI; [U] how retail code
// uses the field (ai/focusbox.cpp, the asm); [O] SSX On Tour's DWARF (class cFocusMan, size 0x8E0; struct FocusRecord,
// size 0x20): the same members at the same offsets (On Tour's bool IsEven is padded to the next int anyway).
// No preview evidence (no accessors; layout_xlate has no observations).

#include "layout.h"
#include "bx/math3d.h"   // t4Vector
#include "world/instancerecord.h"

struct cReplayFramePtr;
struct sFocusBoxes;
struct t4Vector;


// A focus box (On Tour class cFocusBox, 0x10: t4Vector Position): a point around which the world streams instances in.
// cRider owns one (cRider::mFocusBox, set by cRider::addFocusBox). [Staged by views group A.]
struct cFocusBox {
    t4Vector Position;              // 0x0 [O]; [U] cFocusMan::addbox copies it (lq); cRiderHandler::readFromReplayFrame
                                    //      copies the rider's mPosition into it (view sQuad_00111D98)
};

CHECK_OFFSET(cFocusBox, Position, 0x0);
CHECK_SIZE(cFocusBox, 0x10);

struct tInstanceRecord;    // a world instance record; [U] +0x8 flags (0x100 in focus, 0x200 parity), +0x78 section id (byte)

// One focus box slot. [O] struct FocusRecord (size 0x20: Box at 0x0, LastUpdatePos at 0x10).
struct FocusRecord {
    cFocusBox* Box;                 // 0x000 [O]; [U] cFocusMan::addbox stores the box; removebox looks it up; update reads
                                    //       the box's position through it
    char unk_004[0xC];              // 0x004 padding (t4Vector alignment)
    t4Vector LastUpdatePos;         // 0x010 [O]; [U] addbox copies the box's position into it (lq/sq); update compares the
                                    //       current position with it (moved >= 2000) and stores it after a pass

    FocusRecord() {}                // [R] cAI::cAI runs six of these empty constructors (an empty countdown loop)
};
CHECK_OFFSET(FocusRecord, Box, 0x0);
CHECK_OFFSET(FocusRecord, unk_004, 0x4);
CHECK_OFFSET(FocusRecord, LastUpdatePos, 0x10);
CHECK_SIZE(FocusRecord, 0x20);

struct cBxReplayFrame;
struct tInstanceRecord;

struct cFocusMan {
    int NumBoxes;                   // 0x000 [O]; [R] 0; [U] addbox appends at it, removebox shifts the boxes down and
                                    //       decrements it; update / write/readFromReplayFrame loop over it
    char unk_004[0xC];              // 0x004 padding (FocusRecord is 16-aligned)
    // The boxes' room (name ours; On Tour's MaxBoxes): 6 on the PS2, where a race adds one per human and mission
    // rider (cRider::addFocusBox) and one per script camera in use (cScriptObjCameraManager::OnStartObjectUse): 2 + 1
    // + 2. addbox has no capacity check. The host's online races seat up to 6 humans (cAI::Players; a 6-human race
    // had 7 boxes, a 7th overwrote LastUpdateTick on the PS2 layout), so the host form has room for 6 riders and 6
    // cameras: its own layout (HOST_OWN_LAYOUT below).
#ifdef HOST
    enum { kMaxBoxes = 12 };
#else
    enum { kMaxBoxes = 6 };
#endif /* HOST */
    FocusRecord Boxes[kMaxBoxes];   // 0x010 [O]; [R] six FocusRecord ctors (empty); [U] addbox / removebox / update;
                                    //       writeToReplayFrame / readFromReplayFrame save 0x10 bytes of each
    int LastUpdateTick;             // 0x0D0 [O]; [R] -1; [U] update stores the AI tick (negative = no pass yet); reset /
                                    //       addbox / removebox set -1 to force a pass; saved in the replay frame
    int IsEven;                     // 0x0D4 [O] (bool; a word: sw 1 in the ctor); [U] update flips it (the 0x200 parity);
                                    //       addfocusinstance tests it; readFromReplayFrame sets 1
    int NumFocusInstances;          // 0x0D8 [O]; [R] 0; [U] addfocusinstance appends, purgesection compacts, reset zeroes it
    tInstanceRecord* FocusInstances[512]; // 0x0DC [O]; [U] update rebuilds it (MEM_copy of the new list); purgesection
                                    //       drops the instances of a section (+0x78); saved / restored in the replay frame

    // [R] EA's inline constructor, as cAI::cAI expands it after cMemMan_alloc(0x8E0, "FocusMan"): NumBoxes 0, the six
    // FocusRecord constructors, then LastUpdateTick -1, IsEven 1, NumFocusInstances 0.
    cFocusMan() : NumBoxes(0) { LastUpdateTick = -1; IsEven = 1; NumFocusInstances = 0; }

    void addfocusinstance(tInstanceRecord* instance);
    void purgesection(unsigned int sectionId);
    void reset();
    void addbox(cFocusBox *focusBox);
    void removebox(cFocusBox* id);
    void writeToReplayFrame(cReplayFramePtr* data);
    void readFromReplayFrame(cReplayFramePtr* data);
};
// The PS2 layout; the host's has room for more boxes (kMaxBoxes): a runtime-only struct (allocated by cAI's
// constructor, its fields written to replay frames one by one), never read from disc or a save.
HOST_OWN_LAYOUT(cFocusMan);
CHECK_OFFSET(cFocusMan, NumBoxes, 0x0);
CHECK_OFFSET(cFocusMan, unk_004, 0x4);
CHECK_OFFSET(cFocusMan, Boxes, 0x10);
CHECK_OFFSET(cFocusMan, LastUpdateTick, 0xD0);
CHECK_OFFSET(cFocusMan, IsEven, 0xD4);
CHECK_OFFSET(cFocusMan, NumFocusInstances, 0xD8);
CHECK_OFFSET(cFocusMan, FocusInstances, 0xDC);
CHECK_SIZE(cFocusMan, 0x8E0);

// The per-cell visitor cFocusMan's update runs over the nash cell tree (On Tour struct FocusCallback, 0xC:
// FocusCallback(FocusQuery& q, const tBoundBox* b, int nb), operator()(const Cell&, const CellKey&)). [R] FocusCallback::operatorCall
// is that operator: it tests the cell (CellKey level / x / y / z, widened by 0.2) against each 0x20-byte box, calls
// FocusQuery::addcell(query, cell, isleaf) and recurses into the eight children. On Tour's reference is a pointer here.
// NOTE: src/ai/focusbox.cpp defines the same struct locally (members list / boxes / count, with the inline operator()
// cFocusMan_update inlines). This definition replaces it: that unit must drop its local struct (list -> query, count ->
// numboxes) and keep its operator() as an inline member declared here, or the two collide. [Staged by views2 group A.]
struct tBoundBox;

// The instances found in the cells the focus boxes touch (On Tour class FocusQuery, size 0x804: numinstances,
// instances[512]; FocusQuery(), addcell(const Cell*, bool isleaf), getnuminstances, getinstance, getinstances).
// [U] FocusQuery::addcell appends the cell's focus instances at numinstances (no bound check); cFocusMan_update keeps
// one on its stack (512 entries, its local view sFocusList).
namespace nash { struct Cell; }

struct FocusQuery {
    int numinstances;                   // 0x000 [O]; [U] FocusQuery::addcell (count, then the pointers)
    tInstanceRecord* instances[512];    // 0x004 [O]; [U] FocusQuery::addcell stores the instances

    void addcell(nash::Cell* node, int recurse);
};

CHECK_OFFSET(FocusQuery, numinstances, 0x000);
CHECK_OFFSET(FocusQuery, instances, 0x004);
CHECK_SIZE(FocusQuery, 0x804);

namespace nash { struct CellKey; }

struct FocusCallback {
    FocusQuery* query;              // 0x0 [O] FocusQuery&; [U] FocusQuery::addcell's first argument
    const tBoundBox* boxes;         // 0x4 [O]; [U] the boxes the cell is tested against (stride 0x20)
    int numboxes;                   // 0x8 [O]; [U] the loop bound

    void operatorCall(nash::Cell* node, nash::CellKey* key);
};

CHECK_OFFSET(FocusCallback, query, 0x0);
CHECK_OFFSET(FocusCallback, boxes, 0x4);
CHECK_OFFSET(FocusCallback, numboxes, 0x8);
CHECK_SIZE(FocusCallback, 0xC);

// The order the instances get in and out of focus in: by their numbers.
struct InstanceCompare {
    bool operator()(const tInstanceRecord* a, const tInstanceRecord* b) const { return a->m_RID < b->m_RID; }
};

// Sorts [first, last) into out; the input is scratch. (EA's are templates; retail has one copy of each.)
extern "C" void mergesort(tInstanceRecord** first, tInstanceRecord** last, tInstanceRecord** out,
                          const InstanceCompare& compare);
extern "C" void mergesort__(tInstanceRecord** first, tInstanceRecord** last, tInstanceRecord** out,
                            const InstanceCompare& compare);

extern t4Vector kRiderBoxOffset;    // half a focus box: 150 m each way

extern "C" void cFocusMan_update(sFocusBoxes* self);

#endif /* AI_FOCUSBOX_H */
