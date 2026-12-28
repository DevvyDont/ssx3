#include "common.h"
#include "seg/dirtynet.h"
#include "sce/eekernel.h"

#ifdef SKIP_ASM
extern int NetLib_resolveService(char *, int, int);
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnStartup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern void f5000(int) __asm__("NetLib_startQueue");
extern int f4C68e(char *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
/**
 * Starts the IOP network module ('netw'/'crea') once.
 *
 * Returns -1 when it is already open (NetConn_startedFlag). If the IOP request queue is not running (NetLib_isQueueStarted) it starts it
 * (NetLib_startQueue) and fetches the IOP's service directory (NetLib_fetchServiceDirectory). Then sends 'netw'/'crea' with the parameter
 * text and the argument '1731', waits for the module handle into NetConn_moduleId and sets NetConn_startedFlag. The cCommSystem
 * constructor calls it with "www.ea.com".
 *
 * @param startupParams  startup parameter text
 * @return 0, or -1 when already started
 */
int NetConnStartup(int startupParams) {
    char buf[16];
    if (NetConn_startedFlag != 0) return -1;
    if (NetLib_isQueueStarted() <= 0) {
        f5000(0);
        NetLib_fetchServiceDirectory();
    }
    NetLib_resolveService(buf, 'netw', 'crea');
    f4C68e(buf, 1, 0, '1731', startupParams, -1, 0, 0, 1, &NetConn_moduleId);
    NetConn_startedFlag = 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnQuery);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern int func_003F4C68b(char *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
/**
 * Fetches the list of network configurations from the IOP ('netw'/'list').
 *
 * Sends the device text (@p self) and waits for up to @p maxConfigs 0x100-byte entries into @p configList (flags 5: kick the IOP and
 * write back the buffer). cCommSystem fills cCommSystem_mNetConns (10 entries) with it.
 *
 * @param configList  output list of 0x100-byte configuration entries
 * @param maxConfigs  capacity in entries
 * @return the number of entries
 */
int NetConnQuery(int self, int configList, int maxConfigs) {
    char buf[16];
    int out;
    NetLib_resolveService(buf, 'netw', 'list');
    func_003F4C68b(buf, 5, NetConn_moduleId, 0, self, -1, configList, maxConfigs << 8, 1, &out);
    return out;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnConnect);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// FAKEMATCH: `if (a > 0)` around an identical copy of the body: the target has no compare; jump2 merges the arms and the leftover block boundary holds sched2 back; straight-line form 78.57%. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern int NetConn_moduleId;

extern int NetLib_resolveService(char *, int, int);
extern int f4C68s(char *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
/**
 * Starts connecting with a network configuration ('netw'/'star').
 *
 * Sends the configuration text (a NUL-terminated string) and waits for the IOP's result. Both arms of the original
 * branch on @p configName are identical (see the FAKEMATCH note). cCommSystem passes the text at +0x80 of the chosen
 * cCommSystem_mNetConns entry.
 *
 * @param configName  configuration text
 * @return the IOP's result
 */
// NOTE: retail had a branch on `a` whose two paths were identical (jump2
// cross-jumped them after sched2, leaving only a block boundary before the
// 'netw'/'star' setup). The original condition is unknown.
int NetConnConnect(int configName) {
    char buf[16];
    int out;
    if (configName > 0) {
        NetLib_resolveService(buf, 'netw', 'star');
        f4C68s(buf, 1, NetConn_moduleId, 0, configName, -1, 0, 0, 1, &out);
        return out;
    }
    NetLib_resolveService(buf, 'netw', 'star');
    f4C68s(buf, 1, NetConn_moduleId, 0, configName, -1, 0, 0, 1, &out);
    return out;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnStatus);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern int f4C68m(char *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
/**
 * Answers a network-status query by its four-character selector.
 *
 * 'open' returns the started flag NetConn_startedFlag without asking the IOP. The others send 'netw'/'stat' with a selector and
 * wait for the answer: 'onln' is whether 'host' is nonzero; 'conn' (flags 5, with @p statusBuf / @p statusBufSize as a reply buffer)
 * returns the connection state; 'host' and 'addr' return those words; 'macx' copies the MAC address into @p statusBuf and
 * returns 0; 'type' returns the interface type word and 'bbnd' its bit 2 (broadband). Any other selector returns -1.
 *
 * @param tag  selector ('open', 'onln', 'conn', 'host', 'addr', 'macx', 'type', 'bbnd')
 * @param statusBuf  reply buffer for 'conn', 'macx' and 'type'
 * @param statusBufSize  reply buffer size
 * @return the selected status, or -1 for an unknown selector
 */
int NetConnStatus(int tag, int statusBuf, int statusBufSize) {
    char buf[16];
    int statusReply;
    int addrReply;
    if (tag == 'open') {
        return NetConn_startedFlag;
    }
    if (tag == 'onln') {
        NetLib_resolveService(buf, 'netw', 'stat');
        f4C68m(buf, 1, NetConn_moduleId, 'host', 0, 0, 0, 0, 1, &statusReply);
        return statusReply != 0;
    }
    if (tag == 'conn') {
        NetLib_resolveService(buf, 'netw', 'stat');
        f4C68m(buf, 5, NetConn_moduleId, 'conn', 0, 0, statusBuf, statusBufSize, 1, &statusReply);
        return statusReply;
    }
    if (tag == 'host') {
        NetLib_resolveService(buf, 'netw', 'stat');
        f4C68m(buf, 1, NetConn_moduleId, 'host', 0, 0, 0, 0, 1, &addrReply);
        return addrReply;
    }
    if (tag == 'addr') {
        NetLib_resolveService(buf, 'netw', 'stat');
        f4C68m(buf, 1, NetConn_moduleId, 'addr', 0, 0, 0, 0, 1, &addrReply);
        return addrReply;
    }
    if (tag == 'macx') {
        NetLib_resolveService(buf, 'netw', 'stat');
        NetLib_callService(buf, 5, NetConn_moduleId, 'macx', 0, 0, statusBuf, statusBufSize, 1, 0);
        return 0;
    }
    if (tag == 'bbnd' || tag == 'type') {
        NetLib_resolveService(buf, 'netw', 'stat');
        f4C68m(buf, 1, NetConn_moduleId, 'type', 0, 0, statusBuf, statusBufSize, 1, &statusReply);
        if (tag == 'bbnd') {
            statusReply = (statusReply >> 2) & 1;
        }
        return statusReply;
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/netconn", NetConnMAC);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern const char str_0123456789abcdefUSBD_IRX[];
extern void f3CC0(int, unsigned char *, int) __asm__("NetConnStatus");
/**
 * Returns the console's MAC address as text: "$" followed by twelve lower-case hex digits.
 *
 * Built once into the static buffer NetConn_macText from NetConnStatus('macx'); later calls return the cached text. LobbyMan
 * sends it as the MID tag and cCommSystem copies it.
 *
 * @return the static MAC text
 */
char *NetConnMAC(void) {
    unsigned char macBytes[16];
    if (NetConn_macText[0] == 0) {
        f3CC0('macx', macBytes, 0x10);
        NetConn_macText[1] = str_0123456789abcdefUSBD_IRX[macBytes[0] >> 4];
        NetConn_macText[2] = str_0123456789abcdefUSBD_IRX[macBytes[0] & 0xF];
        NetConn_macText[3] = str_0123456789abcdefUSBD_IRX[macBytes[1] >> 4];
        NetConn_macText[4] = str_0123456789abcdefUSBD_IRX[macBytes[1] & 0xF];
        NetConn_macText[5] = str_0123456789abcdefUSBD_IRX[macBytes[2] >> 4];
        NetConn_macText[6] = str_0123456789abcdefUSBD_IRX[macBytes[2] & 0xF];
        NetConn_macText[7] = str_0123456789abcdefUSBD_IRX[macBytes[3] >> 4];
        NetConn_macText[8] = str_0123456789abcdefUSBD_IRX[macBytes[3] & 0xF];
        NetConn_macText[9] = str_0123456789abcdefUSBD_IRX[macBytes[4] >> 4];
        NetConn_macText[10] = str_0123456789abcdefUSBD_IRX[macBytes[4] & 0xF];
        NetConn_macText[11] = str_0123456789abcdefUSBD_IRX[macBytes[5] >> 4];
        NetConn_macText[12] = str_0123456789abcdefUSBD_IRX[macBytes[5] & 0xF];
        NetConn_macText[0] = '$';
        NetConn_macText[13] = 0;
    }
    return NetConn_macText;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnDisconnect);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern int NetLib_callService(char *, int, int, int, int, int, int, int, int, int);
/**
 * Asks the IOP network module to disconnect ('netw'/'shut') and waits for it.
 *
 * cCommSystem calls it when it drops its net connection; NetConnShutdown calls it before destroying the module.
 *
 * @return 0
 */
int NetConnDisconnect(void) {
    char buf[16];
    NetLib_resolveService(buf, 'netw', 'shut');
    NetLib_callService(buf, 1, NetConn_moduleId, 0, 0, 0, 0, 0, 1, 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnShutdown);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Shuts the IOP network module down: disconnects (NetConnDisconnect), sends 'netw'/'dest' and clears the started flag
 * NetConn_startedFlag.
 *
 * Nothing in retail calls it.
 *
 * @return 0, or -1 when the module was not started
 */
int NetConnShutdown(void) {
    char buf[16];
    if (NetConn_startedFlag == 0) return -1;
    NetConnDisconnect();
    NetLib_resolveService(buf, 'netw', 'dest');
    NetLib_callService(buf, 1, NetConn_moduleId, 0, 0, 0, 0, 0, 1, 0);
    NetConn_startedFlag = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnElapsed);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int NetTick(void);
/**
 * Returns the millisecond tick (NetTick).
 *
 * Nothing in retail calls it.
 *
 * @return milliseconds since the IOP queue's timer started
 */
int NetConnElapsed(void) { return NetTick(); }
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnSleep);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern unsigned int NetTicku(void) __asm__("NetTick");
/**
 * Busy-waits for @p n milliseconds of NetTick ticks (0 means 5).
 *
 * Nothing in retail calls it.
 *
 * @param n  milliseconds to wait
 */
void NetConnSleep(int n) {
    if (n == 0) n = 5;
    if (n > 0) {
        unsigned int end = NetTicku() + n;
        while (NetTicku() < end) NetTicku();
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnIdleAdd);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* _NETidle: the periodic callbacks run by NetConnIdle (fn 0 = free slot). */
struct sTick { void (*fn)(int, int); int arg; };

extern struct sTick _NETidle[16];

/**
 * Registers an idle callback for NetConnIdle in the first free of the 16 slots of _NETidle.
 *
 * NetConnIdle calls each registered function with its argument and the current tick.
 *
 * @param fn  the callback
 * @param procData  its argument
 * @return 0, or -1 when all slots are taken
 */
int NetConnIdleAdd(void (*fn)(int, int), int procData) {
    int i;
    struct sTick *idleSlot = _NETidle;
    for (i = 0; i < 16; i++) {
        if (idleSlot->fn == 0) {
            idleSlot->fn = fn;
            idleSlot->arg = procData;
            return 0;
        }
        idleSlot++;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnIdleDel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* _NETidle: the periodic callbacks run by NetConnIdle (fn 0 = free slot). */

/**
 * Removes an idle callback registered with NetConnIdleAdd (the slot whose function and argument both match).
 *
 * @param fn  the callback
 * @param procData  its argument
 * @return 0, or -1 when no slot matches
 */
int NetConnIdleDel(void (*fn)(int, int), int procData) {
    int i;
    struct sTick *idleSlot = _NETidle;
    for (i = 0; i < 16; i++) {
        if (idleSlot->fn == fn && idleSlot->arg == procData) {
            idleSlot->fn = 0;
            idleSlot->arg = 0;
            return 0;
        }
        idleSlot++;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnIdle);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* _NETidle: the periodic callbacks run by NetConnIdle (fn 0 = free slot). */

/**
 * Runs DirtySock's idle processing, at most every 5 ticks while the network connection is up.
 *
 * When NetConn_startedFlag is set it returns early until NetTick (the tick) reaches _NetConn_uNextIdleTick and then sets that to tick
 * + 5. Then NetLib_completeReplies runs and each of the 16 idle callbacks in _NETidle with a function is called with its
 * argument and the current tick. On Tour checks NetConnStatus('open') instead of the flag and runs the callbacks in
 * NetConnIdleProcs.
 */
void NetConnIdle(void) {
    int i;
    struct sTick *idleProc;
    if (NetConn_startedFlag != 0) {
        if (NetTick() < _NetConn_uNextIdleTick) return;
        _NetConn_uNextIdleTick = NetTick() + 5;
    }
    NetLib_completeReplies();
    idleProc = _NETidle;
    for (i = 0xF; i >= 0; i--) {
        if (idleProc->fn) idleProc->fn(idleProc->arg, NetTick());
        idleProc++;
    }
}
#endif
