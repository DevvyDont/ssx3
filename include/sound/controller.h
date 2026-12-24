#ifndef SOUND_CONTROLLER_H
#define SOUND_CONTROLLER_H
#pragma interface

// cController: the sound controller, the base of the game's audio system cSSXAudio (sound/ssxaudio.h: cSSXAudio's
// cController part is 0x0-0x5728). It joins the crowd, music and speech systems over the shared stream system / bank
// manager / sound system and updates them each frame (cController_Update: async loads, crowd, bank monitor, music,
// speech, streams). EA's source file is not known (no preview assert names it); retail's methods are in the
// sound/controller unit (0x2AB200 ctor, 0x2AB478 dtor, 0x2AB7A0 BANKMONITOR_Update, 0x2AB8E8 MONITOR_Update, 0x2AB958
// Update), so the header sits in sound/. Class names: the July 2003 preview's vtables (_vt$11cController$...).
//   cController : cCrowdSys (0x0), cMusicSys (0x118), cSpeechSys (0x5560)
//   cCrowdSys : cMidiSys : cBankSys, virtual cBankManager; cMusicSys, cSpeechSys : virtual cStreamSys
//   (cStreamSys : virtual cBankManager; cBankManager : cAsyncSys, cBankMonitor, virtual cSoundSys)
// Primary vptr at 0xC: the ctor and dtor store _vt$9cCrowdSys (cCrowdSys_vtbl; slot 2 stays pure, so cController is
// abstract; cSSXAudio_vtbl replaces it). The secondary vptrs are the bases' own: cMusicSys's at 0x5558 (cMusicSys_vtbl) and
// cSpeechSys's at 0x571C (cSpeechSys_vtbl). The ctor also installs _vt$11cController$9cSoundSys / $12cBankMonitor /
// $12cBankManager (cController_cSoundSys_vtbl / cController_cBankMonitor_vtbl / cController_cBankManager_vtbl) inside the shared virtual bases.
//
// Non-virtual part 0x5728 [R]: in a complete cController the ctor (in charge) puts cSoundSys at +0x5728, cBankManager
// at +0x5730 and cStreamSys at +0x6200; in cSSXAudio (the only user, whose ctor builds it not in charge) cSSXAudio's
// own data starts at 0x5728.
//
// A real C++ class (`#pragma interface`; equates after the class): g++ 2.95 builds the three bases, and the virtual
// bases when in charge, and installs every vtable itself. Evidence tags:
//   [R] retail ctor cController_cController and dtor _$_11cController;
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF: cController's only own member is `int execFlag` (On Tour restructured the audio bases,
//       so only the name and type carry over).
// tools/layout_xlate.py pairs the dtor / Update (0xC, 0x118 unchanged; the vbase offsets 0x5558/0x571C moved).

#include "layout.h"
#include "vtable.h"
#include "sound/crowdsys.h"
#include "sound/musicsys.h"
#include "sound/speechsys.h"

struct cController : cCrowdSys, cMusicSys, cSpeechSys {
    // 0x0000 .. 0x0117: cCrowdSys (sound/crowdsys.h; with cMidiSys and cBankSys: the virtual-base pointer to the shared
    //         cBankManager at 0x0, the vptr at 0xC: [R] _vt$9cCrowdSys (cCrowdSys_vtbl) in the ctor and dtor)
    // 0x0118 .. 0x555F: cMusicSys (sound/musicsys.h; its virtual-base pointer to cStreamSys at 0x118, its vptr at
    //         0x5558: cMusicSys_vtbl); [U] every cController method reaches cBankManager as **(this + 0x118)
    // 0x5560 .. 0x571F: cSpeechSys (sound/speechsys.h; its vptr at 0x571C: cSpeechSys_vtbl); [U] cController_Update
    //         passes this + 0x5560 to the speech update (cSpeechSys_Update)
    int execFlag;                   // 0x5720 [O] (cController's only member in On Tour); [R] ctor 0
    // 0x5724: padding (the non-virtual part ends 8-aligned; cSoundSys starts at 0x5728)

    // The retail label on the PS2 build only (a class with virtual bases: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cController(int maxBanks, int maxStreams, int audioMode) __asm__("cController_cController");
#else
    cController(int maxBanks, int maxStreams, int audioMode);
#endif /* RETAIL_VTABLES */
    ~cController();  // overrides the virtual-base dtors (cController_cSoundSys_vtbl, cController_cBankManager_vtbl)

    // cBankMonitor's virtuals (cController_cBankMonitor_vtbl slots 1 and 5).
    void MONITOR_Update() __asm__("cController_MONITOR_Update");
    void BANKMONITOR_Update(float time) __asm__("cController_BANKMONITOR_Update");

    // Methods bound to their retail symbols by asm labels.
    void Update(float frameTime) __asm__("cController_Update");
};

CHECK_OFFSET(cController, execFlag, 0x5720);
CHECK_SIZE(cController, 0x6210);   // 0x5728 + the virtual bases (cStreamSys 0xAE4), 8-aligned
// The vptrs of cController's cMusicSys (at 0x118) and cSpeechSys (at 0x5560) bases, for the hand-written dtor.
#define CONTROLLER_MUSICSYS_VPTR (0x118 + MUSICSYS_VPTR)
#define CONTROLLER_SPEECHSYS_VPTR (0x5560 + SPEECHSYS_VPTR)
// cController adds no primary-table virtual: retail stores the bases' own tables in its primary, cMusicSys and
// cSpeechSys vptrs (cCrowdSys_vtbl, cMusicSys_vtbl, cSpeechSys_vtbl), so g++'s separate names are bound to them.
RETAIL_VTABLE_ALIAS("_vt$11cController", "cCrowdSys_vtbl")
RETAIL_VTABLE_ALIAS("_vt$11cController$9cMusicSys", "cMusicSys_vtbl")
RETAIL_VTABLE_ALIAS("_vt$11cController$10cSpeechSys", "cSpeechSys_vtbl")
// the cSoundSys-in-cController vtable
RETAIL_VTABLE_ALIAS("_vt$11cController$9cSoundSys", "cController_cSoundSys_vtbl")
// the cBankManager-in-cController vtable
RETAIL_VTABLE_ALIAS("_vt$11cController$12cBankManager", "cController_cBankManager_vtbl")
// the cBankMonitor-in-cController vtable
RETAIL_VTABLE_ALIAS("_vt$11cController$12cBankMonitor", "cController_cBankMonitor_vtbl")

#endif /* SOUND_CONTROLLER_H */
