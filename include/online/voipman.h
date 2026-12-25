#ifndef ONLINE_VOIPMAN_H
#define ONLINE_VOIPMAN_H

// cVoipMan: the voice-chat manager for online races (the headset). It connects the voice module to the peer's address
// (cVoipMan::connect, from cGameConnMan's cGameConnMan::connect), turns the voice on / off / toggles it, and sets the voice level
// from the options (cVoipMan_voiceLevel, cOVState_PAUSE_OPTIONS).
// EA's source: d:/ssx/code/source/online/voipman.cpp (the July 2003 preview's assert strings, with "!VoipMan" and the
// allocation tag "cVoipMan"). Retail code: online/voipman 0x00266CA0..0x00266F90. One instance, VoipMan:
// cVoipMan::createInstance creates it, cVoipMan::destroyInstance destroys it. No On Tour counterpart.
//
// Size 8: [R] cVoipMan::createInstance: cMemMan_alloc(8, "cVoipMan", 0x20000000) + the constructor cVoipMan::cVoipMan (clears both
// words). No vtable, no base class (the destructor cVoipMan::~cVoipMan is called directly).
//
// A FLAT layout, like main/game.h. Evidence tags: [R] the constructor; [U] how retail code uses the field
// (src/online/voipman.cpp). Names are ours.

#include "layout.h"
#include "bx/memory.h"


struct cVoipMan {
    int mConnected;                 // 0x0 [R] ctor 0; [U] cVoipMan::connect sets 1 after voipRpc_connect (connect),
                                    //     cVoipMan::disconnect clears it; every other method tests it first
    int mVoiceOn;                   // 0x4 [R] ctor 0; [U] cVoipMan::turnVoiceOn sets 1 (voipRpc_turnVoiceOn), cVoipMan::turnVoiceOff clears
                                    //     it (voipRpc_turnVoiceOff), cVoipMan::toggleVoice toggles on it

    // Methods bound to their retail symbols by asm labels.
    void connect(unsigned int peerAddr);
    void disconnect();
    void turnVoiceOn();
    void turnVoiceOff();
    void toggleVoice();
    void* getVoiceStatus();
    void setVoiceLevel(int level, int maxLevel);
    void getVoiceLevel(void* outLevel, void* outMax);

    // Constructor (bound to its retail symbol) / destructor (g++ 2.95 names it _$_<n>cX).
    cVoipMan();
    ~cVoipMan();
    static void operator delete(void* p) { operator_delete((int*)p); }
    static void createInstance();
    static void destroyInstance();

    static int voiceLevel __asm__("cVoipMan_voiceLevel");
};

CHECK_OFFSET(cVoipMan, mConnected, 0x0);
CHECK_OFFSET(cVoipMan, mVoiceOn, 0x4);
CHECK_SIZE(cVoipMan, 0x8);

extern cVoipMan* VoipMan;

#endif /* ONLINE_VOIPMAN_H */
