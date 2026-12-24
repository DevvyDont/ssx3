#ifndef WSCRIPT_WSCRIPTMISSION_H
#define WSCRIPT_WSCRIPTMISSION_H
#pragma interface

// cWScriptMission: a world-script process that is a mission (challenge): a cWScriptProcess plus the mission's scope,
// sort key and four mission scripts. cWScriptMan_addProcess1 creates one per mission definition of a world section;
// processStart flags the mission start on the rider, missionPass pays the reward and unlocks the next mission (BE
// mission interface), missionFail makes it available again, missionRestart ends and restarts it.
// EA's source: d:/ssx/code/source/wscript/wscriptmission.cpp (builds/x/v2 file_hints: preview assert lines of
// func_003071F0 / func_00307308). Retail methods: the unnamed splat unit wscript/wscriptmission (0x00307128 ctor ..
// 0x00307568 missionUpdateWorld) and three one-line accessors in wscript/all_in_one_wscript (0x0030D478 getSortKey,
// 0x0030D480 isMission, 0x0030D488 isScopeLocal).
//
// Size 0x78: [R] cWScriptMan_addProcess1 allocates cMemMan_alloc(0x78, "WScriptMission"); the ctor writes up to
// MissionScriptCode[3] (0x74). On Tour: 0x7C (it adds eBEMedalID MedalLevel at 0x78, which retail does not have:
// no retail method reads past 0x74 and the allocation ends there).
// Base cWScriptProcess (wscript/wscriptprocess.h, 0x60; vptr at 0x5C) at 0x00. The ctor runs the base constructor
// cWScriptProcess_cWScriptProcess(self, manager, sectionId, data), then stores cWScriptMission_vtbl
// (0x00489A30, 20 slots: 1 dtor, 2 processComplete, 3 isMission, 4 processStart, 5/6 cWScriptProcess_processUpdate /
// processEnd, 7-16 the cWScriptProcess_eventOn* handlers, 17 missionRestart, 18 missionPass, 19 missionFail,
// 20 missionUpdateWorld).
//
// A real C++ class (`#pragma interface`; the equate binds _vt$15cWScriptMission, the preview's name, to the retail
// table). Evidence tags:
//   [R] retail ctor cWScriptMission_cWScriptMission and dtor _$_15cWScriptMission (plus the base's,
//       documented in wscript/wscriptprocess.h);
//   [P] tools/layout_xlate.py: 6 paired methods show 0x0, 0x10, 0x20, 0x5C, 0x70, 0x74 unchanged; the preview's
//       inline getSortKey reads 0x64 (bracketed 0x5C..0x70);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (cWScriptMission: Scope 0x60, SortKey 0x64, MissionScriptCode[4] 0x68, MedalLevel 0x78;
//       cWScriptProcess / cWScriptProcessState).

#include "layout.h"
#include "vtable.h"
#include "wscript/wscriptprocess.h"

struct tWScriptMissionData;

// A mission's scope (Scope): [U] isScopeLocal ([O] On Tour's name) and cWScriptMan_isLocalMissionActive test it for
// 2. The name is ours; the other values are not known.
enum { kMissionScope_Local = 2 };

struct cWScriptMission : public cWScriptProcess {
    // [U] processComplete calls the virtuals processEnd and missionPass, missionRestart processEnd and processStart,
    // missionFail missionUpdateWorld; State 2 (running) is tested by missionRestart / missionFail; Manager resolves
    // the scripts, its first word (Being) indexes the game's riders, ProcessId is the BE mission ID.
    // --- cWScriptMission
    int Scope;                         // 0x60 [O]; [R] ctor = the mission data's word +0x50; [U] isScopeLocal (== 2)
    int SortKey;                       // 0x64 [O]; [P] getSortKey (lw 0x64); [R] ctor = key; [U]
                                       //      cWScriptMission_getSortKey
    char* MissionScriptCode[4];        // 0x68 [O] (const char* there); [R] ctor: cWScriptMan_getScriptCode(Manager,
                                       //      data's 4 script IDs at +0x40); [U] [1] (0x6C) missionPass, [2] (0x70)
                                       //      missionFail, [3] (0x74) missionUpdateWorld; [0] is never read in retail

    // Methods bound to their retail symbols by asm labels; the virtuals in cWScriptMission_vtbl's slot order (it
    // keeps cWScriptProcess's processUpdate, processEnd and eventOn* in slots 5-16).
    cWScriptMission(cWScriptMan* manager, int sectionId, const tWScriptMissionData* data, int key)
        __asm__("cWScriptMission_cWScriptMission");
    virtual ~cWScriptMission();                                              // 1 (_$_15cWScriptMission)
    virtual void processComplete() __asm__("cWScriptMission_processComplete");  // 2
    virtual int isMission() const __asm__("cWScriptMission_isMission__FPv");          // 3
    virtual void processStart() __asm__("cWScriptMission_processStart");        // 4
    virtual void missionRestart() __asm__("cWScriptMission_missionRestart");    // 17
    virtual void missionPass() __asm__("cWScriptMission_missionPass");          // 18
    virtual void missionFail() __asm__("cWScriptMission_missionFail");          // 19
    virtual void missionUpdateWorld() __asm__("cWScriptMission_missionUpdateWorld");  // 20
    int getSortKey() const __asm__("cWScriptMission_getSortKey");
    bool isScopeLocal() const __asm__("cWScriptMission_isScopeLocal");
};
RETAIL_VTABLE_ALIAS("_vt$15cWScriptMission", "cWScriptMission_vtbl")

CHECK_OFFSET(cWScriptMission, Scope, 0x60);
CHECK_OFFSET(cWScriptMission, SortKey, 0x64);
CHECK_OFFSET(cWScriptMission, MissionScriptCode, 0x68);
CHECK_SIZE(cWScriptMission, 0x78);

extern "C" bool isGameEvent(unsigned int i);

#endif /* WSCRIPT_WSCRIPTMISSION_H */
