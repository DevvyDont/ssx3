#include "common.h"
#include "dirtysock/netconn.h"
#include "dirtysock/netlib.h"

// DirtySock's connection manager (dirtysock/netconn.h). Most of these functions were matched in peak3project's fork
// (github.com/peak3project/ssx3).

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnStartup);
#ifdef SKIP_ASM
// Returns -1 when it is started already.
int NetConnStartup(const char* params) {
    int call[4];

    if (NetConn_startedFlag != 0) return -1;
    if (NetLib_isQueueStarted() <= 0) {
        NetLib_startQueue(0);
        NetLib_fetchServiceDirectory();
    }
    NetLib_resolveService(call, 'netw', 'crea');
    NetLib_callService(call, kNETLIB_SEND, 0, '1731', params, -1, 0, 0, NETLIB_WAIT, &NetConn_moduleId);
    NetConn_startedFlag = 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnQuery);
#ifdef SKIP_ASM
int NetConnQuery(const char* device, void* configs, int maxConfigs) {
    int call[4];
    int count;

    NetLib_resolveService(call, 'netw', 'list');
    NetLib_callService(call, kNETLIB_SENDRECV, NetConn_moduleId, 0, device, -1, configs, maxConfigs * 0x100,
                       NETLIB_WAIT, &count);
    return count;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnConnect);
#ifdef SKIP_ASM
// FAKEMATCH: retail branches on something here, with the same call on both sides (jump2 merges the arms, and the
// leftover block boundary holds sched2 back); on what is not known. Straight-line form 78.57%. Byte-identical and
// behaves like the plain form; replace it when an honest spelling matches.
int NetConnConnect(const char* config, int arg) {
    int call[4];
    int result;

    if ((int)config > 0) {
        NetLib_resolveService(call, 'netw', 'star');
        NetLib_callService(call, kNETLIB_SEND, NetConn_moduleId, 0, config, -1, 0, 0, NETLIB_WAIT, &result);
        return result;
    }
    NetLib_resolveService(call, 'netw', 'star');
    NetLib_callService(call, kNETLIB_SEND, NetConn_moduleId, 0, config, -1, 0, 0, NETLIB_WAIT, &result);
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnStatus);
#ifdef SKIP_ASM
// 'open': started. 'onln': online. 'conn': the connection's state, four letters. 'host': whether there is an address.
// 'addr': the address. 'macx': puts the MAC address in buf. 'type': the interface's type bits. 'bbnd': broadband.
int NetConnStatus(int what, void* buf, int size) {
    int call[4];
    int result;
    int answer;

    if (what == 'open') {
        return NetConn_startedFlag;
    }
    if (what == 'onln') {
        NetLib_resolveService(call, 'netw', 'stat');
        NetLib_callService(call, kNETLIB_SEND, NetConn_moduleId, 'host', 0, 0, 0, 0, NETLIB_WAIT, &result);
        return result != 0;
    }
    if (what == 'conn') {
        NetLib_resolveService(call, 'netw', 'stat');
        NetLib_callService(call, kNETLIB_SENDRECV, NetConn_moduleId, 'conn', 0, 0, buf, size, NETLIB_WAIT, &result);
        return result;
    }
    if (what == 'host') {
        NetLib_resolveService(call, 'netw', 'stat');
        NetLib_callService(call, kNETLIB_SEND, NetConn_moduleId, 'host', 0, 0, 0, 0, NETLIB_WAIT, &answer);
        return answer;
    }
    if (what == 'addr') {
        NetLib_resolveService(call, 'netw', 'stat');
        NetLib_callService(call, kNETLIB_SEND, NetConn_moduleId, 'addr', 0, 0, 0, 0, NETLIB_WAIT, &answer);
        return answer;
    }
    if (what == 'macx') {
        NetLib_resolveService(call, 'netw', 'stat');
        NetLib_callService(call, kNETLIB_SENDRECV, NetConn_moduleId, 'macx', 0, 0, buf, size, NETLIB_WAIT, 0);
        return 0;
    }
    if (what == 'bbnd' || what == 'type') {
        NetLib_resolveService(call, 'netw', 'stat');
        NetLib_callService(call, kNETLIB_SEND, NetConn_moduleId, 'type', 0, 0, buf, size, NETLIB_WAIT, &result);
        if (what == 'bbnd') {
            result = (result >> 2) & 1;
        }
        return result;
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/netconn", NetConnMAC);
#ifdef SKIP_ASM
// The MAC address as text: "$" and twelve digits.
char* NetConnMAC(void) {
    unsigned char mac[16];

    if (NetConn_macText[0] == 0) {
        NetConnStatus('macx', mac, sizeof(mac));
        NetConn_macText[1] = NetConn_hexDigits[mac[0] >> 4];
        NetConn_macText[2] = NetConn_hexDigits[mac[0] & 0xF];
        NetConn_macText[3] = NetConn_hexDigits[mac[1] >> 4];
        NetConn_macText[4] = NetConn_hexDigits[mac[1] & 0xF];
        NetConn_macText[5] = NetConn_hexDigits[mac[2] >> 4];
        NetConn_macText[6] = NetConn_hexDigits[mac[2] & 0xF];
        NetConn_macText[7] = NetConn_hexDigits[mac[3] >> 4];
        NetConn_macText[8] = NetConn_hexDigits[mac[3] & 0xF];
        NetConn_macText[9] = NetConn_hexDigits[mac[4] >> 4];
        NetConn_macText[10] = NetConn_hexDigits[mac[4] & 0xF];
        NetConn_macText[11] = NetConn_hexDigits[mac[5] >> 4];
        NetConn_macText[12] = NetConn_hexDigits[mac[5] & 0xF];
        NetConn_macText[0] = '$';
        NetConn_macText[13] = 0;
    }
    return NetConn_macText;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnDisconnect);
#ifdef SKIP_ASM
int NetConnDisconnect(void) {
    int call[4];

    NetLib_resolveService(call, 'netw', 'shut');
    NetLib_callService(call, kNETLIB_SEND, NetConn_moduleId, 0, 0, 0, 0, 0, NETLIB_WAIT, 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnShutdown);
#ifdef SKIP_ASM
int NetConnShutdown(void) {
    int call[4];

    if (NetConn_startedFlag == 0) return -1;
    NetConnDisconnect();
    NetLib_resolveService(call, 'netw', 'dest');
    NetLib_callService(call, kNETLIB_SEND, NetConn_moduleId, 0, 0, 0, 0, 0, NETLIB_WAIT, 0);
    NetConn_startedFlag = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnElapsed);
#ifdef SKIP_ASM
unsigned int NetConnElapsed(void) {
    return NetTick();
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnSleep);
#ifdef SKIP_ASM
void NetConnSleep(int ms) {
    if (ms == 0) ms = 5;
    if (ms > 0) {
        unsigned int end = (unsigned int)NetTick() + ms;
        while ((unsigned int)NetTick() < end) NetTick();
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnIdleAdd);
#ifdef SKIP_ASM
int NetConnIdleAdd(NetConnIdleProcT proc, void* context) {
    int i;
    NetConnIdleT* idle = _NETidle;

    for (i = 0; i < kNETCONN_MAXIDLE; i++) {
        if (idle->pProc == 0) {
            idle->pProc = proc;
            idle->pContext = context;
            return 0;
        }
        idle++;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnIdleDel);
#ifdef SKIP_ASM
int NetConnIdleDel(NetConnIdleProcT proc, void* context) {
    int i;
    NetConnIdleT* idle = _NETidle;

    for (i = 0; i < kNETCONN_MAXIDLE; i++) {
        if (idle->pProc == proc && idle->pContext == context) {
            idle->pProc = 0;
            idle->pContext = 0;
            return 0;
        }
        idle++;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netconn", NetConnIdle);
#ifdef SKIP_ASM
// Takes the IOP's answers and calls the idle routines; once it is started, every 5 ms at most.
void NetConnIdle(void) {
    int i;
    NetConnIdleT* idle;

    if (NetConn_startedFlag != 0) {
        if (NetTick() < _NetConn_uNextIdleTick) return;
        _NetConn_uNextIdleTick = NetTick() + 5;
    }
    NetLib_completeReplies();
    idle = _NETidle;
    for (i = kNETCONN_MAXIDLE - 1; i >= 0; i--) {
        if (idle->pProc) idle->pProc(idle->pContext, NetTick());
        idle++;
    }
}
#endif
