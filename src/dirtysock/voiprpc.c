#include "common.h"
#include "seg/dirtynet.h"
#include "libc.h"
#include "sce/sifdev.h"

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_call);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* SIF RPC client (voipRpc_bind binds it): voipRpc_boundFlag = bound, voipRpc_client the client data, voipRpc_sendBuffer the
   send buffer. */

struct sRpcSend { int a; int b; };

extern struct sRpcSend voipRpc_sendBuffer[];

extern int f6F08(int *) __asm__("sceSifCheckStatRpc");
extern int f6D18(int *, int, int, struct sRpcSend *, int, int, int, int, int) __asm__("sceSifCallRpc");
void voipRpc_call_impl(int a, int b, int c, int d, int e) __asm__("voipRpc_call");
/**
 * Calls the voice-chat IOP module (VOIPF) through its SIF RPC client.
 *
 * Only when bound (voipRpc_boundFlag): waits for the previous call to finish (sceSifCheckStatRpc), puts two words in the send
 * buffer voipRpc_sendBuffer and calls RPC function @p rpcFunc (sceSifCallRpc on the client voipRpc_client, 0x80-byte send buffer),
 * retrying until the call is accepted.
 *
 * @param rpcFunc  RPC function number
 * @param argWord0  first argument word
 * @param argWord1  second argument word
 * @param recvBuf  receive buffer
 * @param recvSize  receive buffer size
 */
void voipRpc_call_impl(int rpcFunc, int argWord0, int argWord1, int recvBuf, int recvSize) {
    struct sRpcSend *sendBuf = voipRpc_sendBuffer;
    if (voipRpc_boundFlag) {
        while (f6F08(voipRpc_client) > 0) ;
        sendBuf->a = argWord0;
        sendBuf->b = argWord1;
        do {
            if (f6D18(voipRpc_client, rpcFunc, 0, voipRpc_sendBuffer, 0x80, recvBuf, recvSize, 0, 0) >= 0) break;
        } while (1);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_bind);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* SIF RPC client (voipRpc_bind binds it): voipRpc_boundFlag = bound, voipRpc_client the client data, voipRpc_sendBuffer the
   send buffer. */

extern void func_003F6960b(int, int, int, int *, int) __asm__("voipRpc_call");
/**
 * Binds the voice-chat SIF RPC client (server id 567, sceSifBindRpc) and registers the status word with the module.
 *
 * Marks the client bound first, keeps an uncached pointer to voipRpc_statusWord in voipRpc_uncachedStatusWord and sends it with RPC function 0.
 * initOnline calls it when VOIPF.IRX loaded. Quirk: the bind result is not checked.
 */
void voipRpc_bind(void) {
    int *statusWord;
    voipRpc_boundFlag = 1;
    sceSifBindRpc(voipRpc_client, 567, 0);
    // ORIGINAL-PTR: the IOP module gets the status word's EE address as an RPC argument word and writes it there, so
    // the EE reads it through the uncached segment (address & 0x0FFFFFFF | 0x20000000, a hardware address segment)
    statusWord = (int *)(((int)voipRpc_statusWord & 0xFFFFFFF) | 0x20000000);
    voipRpc_uncachedStatusWord = statusWord;
    func_003F6960b(0, (int)statusWord, 0, voipRpc_recvBuffer, 0x80);
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_unbind);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* SIF RPC client (voipRpc_bind binds it): voipRpc_boundFlag = bound, voipRpc_client the client data, voipRpc_sendBuffer the
   send buffer. */

/**
 * Marks the voice-chat RPC client unbound (voipRpc_boundFlag = 0), which turns every later call into a no-op.
 */
void voipRpc_unbind(void) { voipRpc_boundFlag = 0; }
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_connect);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern void voipRpc_call(int, int, int, int *, int);
/**
 * Connects voice chat to a peer: RPC function 2 with the address and the two 16-bit ports packed in one word.
 *
 * The voice manager (cVoipMan::connect) passes ports 6000 / 6000.
 *
 * @param peerAddr  peer address
 * @param firstPort  first port (low half)
 * @param secondPort  second port (high half)
 */
void voipRpc_connect(int peerAddr, unsigned short firstPort, int secondPort)
{
    voipRpc_call(2, peerAddr, firstPort | (secondPort << 16), voipRpc_recvBuffer, 0x80);
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_disconnect);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Stops voice chat: RPC function 3.
 */
void voipRpc_disconnect(void) { voipRpc_call(3, 0, 0, voipRpc_recvBuffer, 0x80); }
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_turnVoiceOn);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Turns the voice on: RPC function 4.
 */
void voipRpc_turnVoiceOn() { voipRpc_call(4, 0, 0, voipRpc_recvBuffer, 0x80); }
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_turnVoiceOff);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Turns the voice off: RPC function 5.
 */
void voipRpc_turnVoiceOff(void) { voipRpc_call(5, 0, 0, voipRpc_recvBuffer, 0x80); }
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_getStatusBit0);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns bit 0 of the voice module's status word (voipRpc_getStatusWord).
 *
 * @return the bit
 */
int voipRpc_getStatusBit0(void) { return voipRpc_getStatusWord() & 1; }
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_getVoiceLevel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Reads the voice level and its maximum from the voice module: RPC function 7, then the first two received words.
 *
 * @param levelOut  receives the level
 * @param maxOut  receives the maximum
 */
void voipRpc_getVoiceLevel(int *levelOut, int *maxOut) {
    func_003F6960b(7, 0, 0, voipRpc_recvBuffer, 0x80);
    *levelOut = voipRpc_recvBuffer[0];
    *maxOut = voipRpc_recvBuffer[1];
}
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_setVoiceLevel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Sets the voice level: RPC function 6 with the level and the maximum.
 *
 * @param level  voice level
 * @param maxLevel  maximum level
 */
void voipRpc_setVoiceLevel(int level, int maxLevel) { voipRpc_call(6, level, maxLevel, voipRpc_recvBuffer, 0x80); }
#endif

//100%
INCLUDE_ASM("dirtysock/voiprpc", voipRpc_getStatusWord);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns the voice module's status word, which the IOP writes into voipRpc_statusWord (read through the uncached pointer
 * voipRpc_uncachedStatusWord).
 *
 * @return the status word
 */
int voipRpc_getStatusWord(void) { return *voipRpc_uncachedStatusWord; }
#endif
