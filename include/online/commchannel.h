#ifndef ONLINE_COMMCHANNEL_H
#define ONLINE_COMMCHANNEL_H
#pragma interface

// cCommChannel: the abstract peer-to-peer channel of the online code; cDSockChannel (online/dsockchannel.h) is the
// only implementation. cCommSystem::mChannels holds them. EA's source: d:/ssx/code/source/online/commchannel.cpp
// (the preview build's assert string). Size 0xC: two 4-byte bools, then the vptr (g++ 2.95 puts it after the data of the class
// that declares the virtuals); cDSockChannel's first own field is at 0xC. Retail vtable D_00481320.
// Retail methods: constructor cCommChannel_cCommChannel (stores the vtable, clears both flags), destructor cCommChannel__cCommChannel,
// channelOpen cCommChannel_channelOpen, channelClose cCommChannel_channelClose (all in online/commchannel), and the
// default virtuals in tagsunk
// (cCommChannel_disconnect = channelClose, update/isConnected/getChannelType/readPacket/writePacket return 0,
// getLatency returns 1/60). Retail keeps out-of-line copies of the preview's inline isChannelOpen/setError/getError
// (cCommChannel_isChannelOpen/setError/getError, 0x267D88..0x267DA0).
//
// A FLAT layout, like main/game.h. Evidence tags:
//   [R] retail's constructor/destructor; [P] the July 2003 preview's inline accessors (same offsets as retail);
//   [U] how retail code uses the field; [O] SSX On Tour's DWARF (class cCommChannel: mChannelOpen, mError as 1-byte
//   bools at 0/1, vptr at 4; retail's bools are words).

#include "layout.h"
#include "vtable.h"

struct cCommChannel {
    int mChannelOpen;   // 0x0 [O]; [P] isChannelOpen__C12cCommChannel = lw 0x0; [R] ctor 0; [U] channelOpen sets 1,
                        //     channelClose clears it; cCommSystem's closeChannel tests it before disconnecting
    int mError;         // 0x4 [O]; [P] getError = lw 0x4, setError = sw 1 at 0x4; [R] ctor 0; [U] channelOpen /
                        //     channelClose clear it; cCommSystem getError (cCommSystem_getError) returns it
    // the vptr (0x8): [R] D_00481320 cCommChannel_vtbl (cCommChannel), D_004812D0 cDSockChannel_vtbl (cDSockChannel)

    // The virtuals in retail's slot order (cCommChannel_vtbl, preview _vt$12cCommChannel). Names from the preview's
    // slot functions (disconnect__12cCommChannel ... writePacket__12cCommChannelPCvi, isConnected__C13cDSockChannel);
    // isConnected / writePacket are yes/no answers (bool, 0 / 1 as the preview's cDSockChannel_isConnected); readPacket
    // returns the payload length.
    virtual ~cCommChannel();   // 1 (retail cCommChannel__cCommChannel, a C function in online/commchannel)
    virtual void disconnect() __asm__("cCommChannel_disconnect__FPv");                                      // 2
    virtual void update() __asm__("cCommChannel_update__FPv");                                              // 3
    virtual bool isConnected() const __asm__("cCommChannel_isConnected__FPv");                             // 4
    virtual float getLatency() const __asm__("cCommChannel_getLatency");                                          // 5
    virtual int getChannelType() const __asm__("cCommChannel_getChannelType__FPv");                              // 6
    virtual int readPacket(void* data, int maxSize) __asm__("cCommChannel_readPacket__FPv");               // 7
    virtual bool writePacket(const void* data, int size) __asm__("cCommChannel_writePacket__FPv");         // 8

    // Methods bound to their retail symbols by asm labels.
    void setError() __asm__("cCommChannel_setError");
    int getError() const __asm__("cCommChannel_getError");
    int channelOpen() __asm__("cCommChannel_channelOpen__FPv");
    int isChannelOpen() const __asm__("cCommChannel_isChannelOpen");
#if !RETAIL_VTABLES
    // Host build: the constructor; the PS2 build keeps retail's cCommChannel_cCommChannel__FPv as a C function.
    cCommChannel();
#endif
    void channelClose() __asm__("cCommChannel_channelClose");
};

CHECK_OFFSET(cCommChannel, mChannelOpen, 0x0);
CHECK_OFFSET(cCommChannel, mError, 0x4);
CHECK_SIZE(cCommChannel, 0xC);
RETAIL_VTABLE_ALIAS("_vt$12cCommChannel", "cCommChannel_vtbl")

extern void* cCommChannel_vtbl[];

extern "C" void cCommChannel__cCommChannel(cCommChannel* self, int flags);
void* cCommChannel_cCommChannel(void* vself);

#endif /* ONLINE_COMMCHANNEL_H */
