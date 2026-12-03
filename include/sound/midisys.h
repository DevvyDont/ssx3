#ifndef SOUND_MIDISYS_H
#define SOUND_MIDISYS_H
#pragma interface

// cMidiSys: plays MIDI sequences ("MIDx" data) from loaded banks through the shared cBankManager (MIDI_Begin pushes a
// play-option level and records the bank + sequence for it; MIDI_End plays it and hands the voice to the cBankMonitor
// as a MONITOR_MIDI instance). EA source d:/ssx/code/source/sound/midisys.cpp (preview assert strings "MIDIBANKS",
// "mpSettings", "pData[ 0 ] == 'M' && ... == 'x'"); retail methods in the sound/soundsys unit 0x2A8140..0x2A8C20.
//   cMidiSys : cBankSys (0x0), virtual cBankManager
// Non-virtual part 0x14 [R]: the ctor (cMidiSys_cMidiSys, 0x2A8140; the preview names its dtor cMidiSys::<virtual
// slot 1>) puts cSoundSys at this + 0x14 and cBankManager at this + 0x1C in a complete cMidiSys, runs cBankSys's
// ctor not in charge and stores cBankSys_vtbl at 0xC (cBankSys's vtable; cMidiSys's own dtor sits in its virtual-base
// tables cMidiSys_cSoundSys_vtbl / cMidiSys_cBankManager_vtbl). cCrowdSys (sound/crowdsys.h) and so cSSXAudio derive
// from it. The ctor stores the instance in cMidiSys_instance (EA name unknown).
//
// A real C++ class (`#pragma interface`; equates after the class). Evidence tags:
//   [R] the constructor (0x2A8140) and destructor _$_8cMidiSys; [O] SSX On Tour's DWARF (cBankSys members; On Tour
//   has no cMidiSys); [U] how the retail methods use the field.

#include "layout.h"
#include "vtable.h"
#include "sound/banksys.h"   // the base

// One cMidiSys::mMidiBanks level (8 bytes; member names are ours). [U] MIDI_Begin (cMidiSys_OpenMidiOpts) stores (bank,
// data) at [mInst]; MIDI_End (cMidiSys_PlayMidi) plays data from bank, passes them to cBankMonitorInstance SetMIDI
// (cBankMonitorInstance_SetMIDI, On Tour SetMIDI(void* pData, int Bank)) and to the delay-echo monitors.
struct tMidiBank {
    int mBank;    // 0x0 [U] cBankManager bank index (BANK_Handle'd before playing)
    void* mpData; // 0x4 [U] the MIDI sequence inside the bank (On Tour SetMIDI's pData)
};

struct cMonitorInstance;

struct cMidiSys : cBankSys {
    // 0x000 .. 0x00F: cBankSys (sound/banksys.h; its vptr at 0xC holds [R] cBankSys_vtbl in the cMidiSys ctor/dtor)
    tMidiBank* mMidiBanks;        // 0x010 [R] operator new(0x20, "MIDIBANKS") (4 play-option levels); dtor cMemMan_free()s it; [U] cMidiSys_OpenMidiOpts / cMidiSys_PlayMidi

    // The retail label on the PS2 build only (a class with virtual bases: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cMidiSys(int count, int audioMode) __asm__("cMidiSys_cMidiSys");
#else
    cMidiSys(int count, int audioMode);
#endif /* RETAIL_VTABLES */
    ~cMidiSys();     // overrides the virtual-base dtors (cMidiSys_cSoundSys_vtbl, cMidiSys_cBankManager_vtbl slot 1)

    // Methods bound to their retail symbols by asm labels.
    int EchoCallback(cMonitorInstance* obj) __asm__("cMidiSys_EchoCallback");
    void OpenMidiOpts(int bankIndex, int midiData) __asm__("cMidiSys_OpenMidiOpts");   // MIDI_Begin
    int PlayMidi() __asm__("cMidiSys_PlayMidi");                                      // MIDI_End
};

CHECK_OFFSET(tMidiBank, mBank, 0x0);
CHECK_OFFSET(tMidiBank, mpData, 0x4);
CHECK_SIZE(tMidiBank, 0x8);
CHECK_OFFSET(cMidiSys, mMidiBanks, 0x010);
CHECK_SIZE(cMidiSys, 0x14 + sizeof(cBankManager));
// cMidiSys adds no virtual of its own: retail stores cBankSys's table at 0xC, so g++'s separate name is bound to it.
RETAIL_VTABLE_ALIAS("_vt$8cMidiSys", "cBankSys_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cMidiSys$9cSoundSys", "cMidiSys_cSoundSys_vtbl")   // the cSoundSys-in-cMidiSys vtable
// the cBankManager-in-cMidiSys vtable
RETAIL_VTABLE_ALIAS("_vt$8cMidiSys$12cBankManager", "cMidiSys_cBankManager_vtbl")
// retail stores cBankMonitor's own table there
RETAIL_VTABLE_ALIAS("_vt$8cMidiSys$12cBankMonitor", "cBankMonitor_vtbl")

// The MIDI system: its constructor stores itself here (the cMidiSys base of the one cSSXAudio). EA name unknown.
extern cMidiSys* cMidiSys_instance;        // [R] the cMidiSys ctor stores self, its dtor _$_8cMidiSys clears it

#endif /* SOUND_MIDISYS_H */
