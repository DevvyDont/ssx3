#ifndef ONLINE_DSOCKCHANNEL_H
#define ONLINE_DSOCKCHANNEL_H
#pragma interface

// cDSockChannel: the DirtySock implementation of cCommChannel: one peer-to-peer game link (NetGameUtil to connect or
// listen on "addr:port:port", then a NetGameLink to send and receive packets). Created by
// cCommSystem_openDSockChannel: `cMemMan_alloc(0x20, "cDSockChannel", ...)` + the constructor cDSockChannel_cDSockChannel, then
// cDSockChannel_connect (mode 0x102) when the host flag isListener is set, else cDSockChannel_listen (0x101). Size 0x20
// [R]. Base class cCommChannel (online/commchannel.h, 0xC bytes: two words and the vptr). Retail vtable D_004812D0
// (cDSockChannel_vtbl; its slots override cCommChannel's: online/commchannel.h).
// EA's source: d:/ssx/code/source/online/dsockchannel.cpp (the preview build's assert string).
//
// A FLAT layout, like main/game.h: every field at its retail offset. Evidence tags:
//   [R] retail's constructor cDSockChannel_cDSockChannel / destructor cDSockChannel__cDSockChannel and the allocation;
//   [P] the July 2003 preview's inline accessors (cCommChannel's and isConnected__C13cDSockChannel = lw 0xC == 2;
//       same offsets as retail);
//   [U] how retail code uses the field (the methods cDSockChannel_cDSockChannel..cDSockChannel_getLatency in seg_156860 and the two inline
//       virtuals cDSockChannel_isConnected / cDSockChannel_getChannelType in tagsunk);
//   [O] SSX On Tour's DWARF (class cDSockChannel, size 0x1C): the same five members in the same order, 4 bytes
//       earlier (its base is 8 bytes: 1-byte bools); its mPacketError is a 1-byte bool.

#include "layout.h"
#include "online/commchannel.h"

struct NetGameUtilRefT;
struct NetGameLinkRefT;

struct cDSockChannel : public cCommChannel {
    // mState's values (names ours, from the comment on mState below: [P] isConnected; [U] the update functions).
    enum eState {
        kState_Closed = 0,
        kState_Connecting = 1,
        kState_Connected = 2,
        kState_TimedOut = 3,
        kState_PacketError = 4
    };

    // --- cCommChannel (0x0-0xB): mChannelOpen ([U] connect/listen call channelOpen, disconnect calls channelClose),
    //     mError ([U] listen clears it; updateConnected sets 1 on a timeout or a lost link; writePacket requires 0),
    //     the vptr ([R] D_004812D0 cDSockChannel_vtbl: ctor and dtor)
    // --- cDSockChannel
    int mState;                     // 0x0C [O]; [P] isConnected = (mState == 2); [R] 0; [U] 0 closed, 1 connecting
                                    //      (connect/listen), 2 connected (updateConnecting), 3 timed out and 4 packet
                                    //      error (updateConnected); update (cDSockChannel_update) switches on it
    float mLatency;                 // 0x10 [O]; [R] 0.1; [U] updateConnected smooths the link's ping into it
                                    //      ((4 * old + new) / 5, capped at 1 s); getLatency (cDSockChannel_getLatency) returns it
    int mPacketError;               // 0x14 [O] (On Tour: bool); [R] 0; [U] readPacket (cDSockChannel_readPacket) sets 1 on a
                                    //      packet of the wrong kind; updateConnected turns it into state 4
    NetGameUtilRefT* mGameUtil;     // 0x18 [O]; [R] 0; [U] connect/listen store the NetGameUtil (NetGameUtilCreate) and
                                    //      start it (NetGameUtilConnect, 0x101 listen / 0x102 connect); disconnect destroys it
    NetGameLinkRefT* mGameLink;     // 0x1C [O]; [R] 0; [U] updateConnecting creates it (NetGameLinkCreate) once the util
                                    //      completes; read/writePacket and updateConnected use it; disconnect destroys it

    // The overridden virtuals (cDSockChannel_vtbl slots 2-8).
#if !RETAIL_VTABLES
    // Host build: the constructor and destructor; the PS2 build keeps retail's cDSockChannel_cDSockChannel and
    // cDSockChannel__cDSockChannel as C functions.
    cDSockChannel();
    virtual ~cDSockChannel();
#endif
    virtual void disconnect() __asm__("cDSockChannel_disconnect");                    // 2
    virtual void update() __asm__("cDSockChannel_update");                            // 3
    virtual bool isConnected() const __asm__("cDSockChannel_isConnected");    // 4 [P] isConnected__C13cDSockChannel
    virtual float getLatency() const __asm__("cDSockChannel_getLatency");                   // 5
    virtual int getChannelType() const __asm__("cDSockChannel_getChannelType__FPv");        // 6
    virtual int readPacket(void* data, int maxSize) __asm__("cDSockChannel_readPacket");       // 7
    virtual bool writePacket(const void* data, int size) __asm__("cDSockChannel_writePacket"); // 8

    // Methods bound to their retail symbols by asm labels.
    void listen(int addr, int port) __asm__("cDSockChannel_listen");
    void connect(int addr, int port) __asm__("cDSockChannel_connect");
    void updateConnecting() __asm__("cDSockChannel_updateConnecting");
    void updateConnected() __asm__("cDSockChannel_updateConnected");
};

CHECK_OFFSET(cDSockChannel, mState, 0x0C);
CHECK_OFFSET(cDSockChannel, mLatency, 0x10);
CHECK_OFFSET(cDSockChannel, mPacketError, 0x14);
CHECK_OFFSET(cDSockChannel, mGameUtil, 0x18);
CHECK_OFFSET(cDSockChannel, mGameLink, 0x1C);
CHECK_SIZE(cDSockChannel, 0x20);

extern char cDSockChannel_vtbl[];

extern "C" void* cDSockChannel_cDSockChannel(cDSockChannel* channel);

#endif /* ONLINE_DSOCKCHANNEL_H */
