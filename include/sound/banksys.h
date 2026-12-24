#ifndef SOUND_BANKSYS_H
#define SOUND_BANKSYS_H
#pragma interface

// cBankSys: the bank-sample SFX player (SFX_Begin pushes a play-option level and records the bank/patch for it,
// SFX_End plays the patch through the shared cBankManager and hands the voice to its cBankMonitor).
//   cBankSys : virtual cBankManager (: cAsyncSys, cBankMonitor, virtual cSoundSys)
// Retail methods: sound/banksys unit 0x28FD00..0x290B58 (ctor cBankSys_cBankSys, dtor _$_8cBankSys, the two
// monitor callbacks, SFX_End cBankSys_SFX_End) and the out-of-line inlines in sound/all_in_one_sound
// 0x2B9FB8..0x2BAC30 (the
// preview's linkonce SFX_Bank, SFX_Patch, SFX_Begin x3, SFX_Play2D, SFX_Play2DVol). EA's source file is unknown (no
// asserts; the preview's .gnu.linkonce.t.SFX_*__8cBankSys* show the inlines live in its header); the path is ours.
// Non-virtual part 0x10 [R]: the ctor (in charge) puts the virtual base cSoundSys at this + 0x10 and cBankManager at
// this + 0x18 (sw this + 0x18 into 0x0, this + 0x10 into cBankManager + 0x1D8 = 0x1F0); vtable cBankSys_vtbl (one
// slot, cBankSys_SFX_Play2D) is stored at 0xC. cMidiSys / cCrowdSys / cController / cSSXAudio derive from it at offset
// 0 (sound/midisys.h, sound/crowdsys.h, sound/controller.h, sound/ssxaudio.h). The only instance is cSSXAudio + 0x0;
// the ctor stores it in gBankSys (EA name unknown).
// Vtables: cBankSys_vtbl is cBankSys's primary vtable (preview _vt$8cBankSys). cMidiSys adds no primary-table virtual,
// so its ctor/dtor (cMidiSys_cMidiSys, _$_8cMidiSys) store the same cBankSys_vtbl at 0xC; cBankSys's dtor lives in its
// virtual-base tables cBankSys_cSoundSys_vtbl (_vt$8cBankSys$9cSoundSys) and cBankSys_cBankManager_vtbl
// (_vt$8cBankSys$12cBankManager).
//
// A real C++ class with real virtual inheritance (`#pragma interface`; the equates after the class bind g++'s vtable
// names to the retail tables): g++ 2.95 writes the in-charge construction of the virtual bases and the not-in-charge
// vtable fix-ups itself. Evidence tags:
//   [R] retail constructor cBankSys_cBankSys (allocation tags) and destructor _$_8cBankSys;
//   [O] SSX On Tour's DWARF (class cBankSys: mBank at 0x4, mPatch at 0x8; same members);
//   [U] how the retail methods use the field (SFX_Begin / SFX_End: index by the play-option level, mInst).

#include "layout.h"
#include "vtable.h"
#include "sound/bankmanager.h"   // the virtual base

struct cMonitorInstance;

struct cBankSys : virtual cBankManager {
    // 0x000: g++ 2.95's virtual-base pointer to cBankManager ([R] this + 0x18 in a complete cBankSys; cSSXAudio +
    //        0x6C98); [U] every SFX_ method reaches the play options through it (cBankManager's cBankMonitor)
    int* mBank;                   // 0x004 [O]; [R] operator new(0x10, "mBank") (one per play-option level); [U] SFX_Bank (cBankSys_SFX_Bank) / SFX_Begin store mBank[mInst], SFX_End (cBankSys_SFX_End) reads it
    int* mPatch;                  // 0x008 [O]; [R] operator new(0x10, "mPath") (EA's tag spelling); [U] SFX_Patch (cBankSys_SFX_Patch) / SFX_Begin store mPatch[mInst], SFX_End reads it
    // 0x00C: g++ 2.95's vptr ([R] cBankSys_vtbl in the cBankSys / cMidiSys ctors and dtors, cCrowdSys_vtbl in
    //        cCrowdSys / cController, cSSXAudio_vtbl in cSSXAudio)

    // The retail label on the PS2 build only (a class with virtual bases: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cBankSys(int count, int audioMode) __asm__("cBankSys_cBankSys");
#else
    cBankSys(int count, int audioMode);
#endif /* RETAIL_VTABLES */
    ~cBankSys();     // overrides the virtual-base dtors (cBankSys_cSoundSys_vtbl, cBankSys_cBankManager_vtbl slot 1)

    // The virtual in cBankSys_vtbl's slot 1.
    virtual int SFX_Play2D(int bank, int patch) __asm__("cBankSys_SFX_Play2D");   // 1

    // Methods bound to their retail symbols by asm labels.
    void SFX_Bank(int bank) __asm__("cBankSys_SFX_Bank");
    void SFX_Patch(int patch) __asm__("cBankSys_SFX_Patch");
    void SFX_Begin() __asm__("cBankSys_SFX_Begin");
    void SFX_Begin(int bank) __asm__("cBankSys_SFX_Begin1");
    void SFX_Begin(int bank, int patch) __asm__("cBankSys_SFX_Begin2");
    void SFX_Play2DVol(int bank, int patch, int volume) __asm__("cBankSys_SFX_Play2DVol");
    int Play2DCallback(cMonitorInstance* req) __asm__("cBankSys_Play2DCallback");
    int Play2DCallbackWithPitchMult(cMonitorInstance* req) __asm__("cBankSys_Play2DCallbackWithPitchMult");
    int SFX_End() __asm__("cBankSys_SFX_End");
};

CHECK_OFFSET(cBankSys, mBank, 0x004);
CHECK_OFFSET(cBankSys, mPatch, 0x008);
CHECK_SIZE(cBankSys, 0x10 + sizeof(cBankManager));
// g++'s primary vptr (after cBankSys's own fields), for the hand vtable calls that keep their C form.
#define BANKSYS_VPTR 0xC
RETAIL_VTABLE_ALIAS("_vt$8cBankSys", "cBankSys_vtbl")
RETAIL_VTABLE_ALIAS("_vt$8cBankSys$9cSoundSys", "cBankSys_cSoundSys_vtbl")   // the cSoundSys-in-cBankSys vtable
// the cBankManager-in-cBankSys vtable
RETAIL_VTABLE_ALIAS("_vt$8cBankSys$12cBankManager", "cBankSys_cBankManager_vtbl")
// retail stores cBankMonitor's own table there
RETAIL_VTABLE_ALIAS("_vt$8cBankSys$12cBankMonitor", "cBankMonitor_vtbl")

// The bank SFX system: cBankSys_cBankSys stores itself here (the cBankSys base of the one cSSXAudio). EA name unknown.
extern cBankSys* gBankSys;          // [O] On Tour gBankSys; [R] cBankSys_cBankSys stores self, the dtor clears it

inline void cBankSys::SFX_Bank(int bank) { mBank[mInst] = bank; }
inline void cBankSys::SFX_Patch(int patch) { mPatch[mInst] = patch; }
inline void cBankSys::SFX_Begin() { OPTS_Open(); }

inline void cBankSys::SFX_Begin(int bank)
{
    OPTS_Open();
    SFX_Bank(bank);
}

inline void cBankSys::SFX_Begin(int bank, int patch)
{
    OPTS_Open();
    SFX_Bank(bank);
    SFX_Patch(patch);
}

inline int cBankSys::SFX_Play2D(int bank, int patch)
{
    SFX_Begin(bank, patch);
    return SFX_End();
}

inline void cBankSys::SFX_Play2DVol(int bank, int patch, int volume)
{
    SFX_Begin(bank, patch);
    OPTS_Vol(volume);
    SFX_End();
}

#endif /* SOUND_BANKSYS_H */
