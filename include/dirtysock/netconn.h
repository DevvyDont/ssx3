#ifndef DIRTYSOCK_NETCONN_H
#define DIRTYSOCK_NETCONN_H

// DirtySock's connection manager: the network library on the IOP (its 'netw' service) and the configurations on the
// memory card it can go online with.

typedef void (*NetConnIdleProcT)(void* context, int tick);

#ifndef __cplusplus
typedef struct NetConnIdleT NetConnIdleT;
#endif

// A routine NetConnIdle calls (names ours); pProc is 0 in a free place.
struct NetConnIdleT {
    NetConnIdleProcT pProc;
    void* pContext;
};

enum { kNETCONN_MAXIDLE = 16 };

#ifdef __cplusplus
extern "C" {
#endif
extern int NetConn_startedFlag;
extern int NetConn_moduleId;                        // the IOP's side
extern unsigned int _NetConn_uNextIdleTick;
extern char NetConn_macText[];
extern const char NetConn_hexDigits[16] __asm__("str_0123456789abcdefUSBD_IRX");    // no 0 at the end
extern struct NetConnIdleT _NETidle[kNETCONN_MAXIDLE];

int NetConnStartup(const char* params);
int NetConnShutdown(void);
int NetConnQuery(const char* device, void* configs, int maxConfigs);        // how many there are, 0x100 bytes each
int NetConnConnect(const char* config, int arg);
int NetConnDisconnect(void);
int NetConnStatus(int what, void* buf, int size);
char* NetConnMAC(void);
unsigned int NetConnElapsed(void);
void NetConnSleep(int ms);
int NetConnIdleAdd(NetConnIdleProcT proc, void* context);
int NetConnIdleDel(NetConnIdleProcT proc, void* context);
void NetConnIdle(void);                             // once a frame
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_NETCONN_H
