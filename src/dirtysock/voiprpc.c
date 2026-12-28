#include "common.h"
#include "dirtysock/netlib.h"
#include "dirtysock/voiprpc.h"
#include "sce/sifdev.h"

// The voice chat's calls to its module on the IOP (dirtysock/voiprpc.h). These functions were matched in peak3project's
// fork (github.com/peak3project/ssx3).

#define VOIP_SERVER 567
#define VOIP_BUFFER_SIZE 0x80

// The module's functions (names ours).
enum {
    kVOIP_SETSTATUSWORD = 0,        // where the module writes its state
    kVOIP_CONNECT = 2,
    kVOIP_DISCONNECT,
    kVOIP_VOICEON,
    kVOIP_VOICEOFF,
    kVOIP_SETLEVEL,
    kVOIP_GETLEVEL
};

extern struct sceSifClientData voipRpc_client;
extern int voipRpc_sendBuffer[];
extern int voipRpc_recvBuffer[];
extern int voipRpc_statusWord[];
extern int* voipRpc_uncachedStatusWord;
extern unsigned char voipRpc_boundFlag;

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_call);
#ifdef SKIP_ASM
void voipRpc_call(int function, int arg0, int arg1, void* receive, int receiveSize) {
    int* send = voipRpc_sendBuffer;

    if (voipRpc_boundFlag) {
        while (sceSifCheckStatRpc(&voipRpc_client) > 0) {
        }
        send[0] = arg0;
        send[1] = arg1;
        do {
            if (sceSifCallRpc(&voipRpc_client, function, 0, voipRpc_sendBuffer, VOIP_BUFFER_SIZE, receive, receiveSize,
                              0, 0) >= 0) break;
        } while (1);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_bind);
#ifdef SKIP_ASM
// Doesn't look whether the module answers.
void voipRpc_bind(void) {
    int* statusWord;

    voipRpc_boundFlag = 1;
    sceSifBindRpc(&voipRpc_client, VOIP_SERVER, 0);
    statusWord = NETLIB_UNCACHED(voipRpc_statusWord);
    voipRpc_uncachedStatusWord = statusWord;
    voipRpc_call(kVOIP_SETSTATUSWORD, (int)statusWord, 0, voipRpc_recvBuffer, VOIP_BUFFER_SIZE);
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_unbind);
#ifdef SKIP_ASM
void voipRpc_unbind(void) {
    voipRpc_boundFlag = 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_connect);
#ifdef SKIP_ASM
void voipRpc_connect(int address, unsigned short localPort, int remotePort) {
    voipRpc_call(kVOIP_CONNECT, address, localPort | (remotePort << 16), voipRpc_recvBuffer, VOIP_BUFFER_SIZE);
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_disconnect);
#ifdef SKIP_ASM
void voipRpc_disconnect(void) {
    voipRpc_call(kVOIP_DISCONNECT, 0, 0, voipRpc_recvBuffer, VOIP_BUFFER_SIZE);
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_turnVoiceOn);
#ifdef SKIP_ASM
void voipRpc_turnVoiceOn(void) {
    voipRpc_call(kVOIP_VOICEON, 0, 0, voipRpc_recvBuffer, VOIP_BUFFER_SIZE);
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_turnVoiceOff);
#ifdef SKIP_ASM
void voipRpc_turnVoiceOff(void) {
    voipRpc_call(kVOIP_VOICEOFF, 0, 0, voipRpc_recvBuffer, VOIP_BUFFER_SIZE);
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_getStatusBit0);
#ifdef SKIP_ASM
int voipRpc_getStatusBit0(void) {
    return voipRpc_getStatusWord() & 1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_getVoiceLevel);
#ifdef SKIP_ASM
void voipRpc_getVoiceLevel(int* level, int* maxLevel) {
    voipRpc_call(kVOIP_GETLEVEL, 0, 0, voipRpc_recvBuffer, VOIP_BUFFER_SIZE);
    *level = voipRpc_recvBuffer[0];
    *maxLevel = voipRpc_recvBuffer[1];
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_setVoiceLevel);
#ifdef SKIP_ASM
void voipRpc_setVoiceLevel(int level, int maxLevel) {
    voipRpc_call(kVOIP_SETLEVEL, level, maxLevel, voipRpc_recvBuffer, VOIP_BUFFER_SIZE);
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_getStatusWord);
#ifdef SKIP_ASM
int voipRpc_getStatusWord(void) {
    return *voipRpc_uncachedStatusWord;
}
#endif
