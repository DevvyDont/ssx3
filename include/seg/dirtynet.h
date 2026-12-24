#ifndef SEG_DIRTYNET_H
#define SEG_DIRTYNET_H

// HostentT: DirtySock's asynchronous host-name lookup (DirtyNet's SocketLookup(text, timeout) returns one; the caller
// polls Done until it is non-zero, reads addr, then calls Free). Retail code: unit seg/seg_2F41F8 (SocketLookup ->
// DirtyNet_startHostLookup, _SocketLookupDone, _SocketLookupFree; the lookup itself runs on the IOP). Users: BuddyApi's connect
// (BuddyApi_connect, BuddyApiRefT.mpHostLookup in seg/buddyapi.h) and LobbyMan's connect (online/lobbyman.h mpHostLookup).
//
// Name and the public members: [O] SSX On Tour's DWARF struct HostentT (0x5C) {int done; unsigned int addr;
// int (*Done)(); void (*Free)(); char name[64]; int sema; int thread; unsigned int timeout;} with SocketLookup /
// _SocketLookupDone(HostentT*) / _SocketLookupFree(HostentT*) (DirtySock dirtynetpsp*.c); [R] retail DirtyNet_startHostLookup
// allocates the same 92 bytes (RpcAlloc(92), zero-filled) and stores _SocketLookupDone at +0x8 and _SocketLookupFree at
// +0xC. The PS2 build keeps the IOP's lookup id at +0x58 (On Tour's PSP build has its own thread data in 0x10..0x5C);
// 0x10..0x57 is not touched on the EE.
//
// C struct, flat. Evidence tags: [O] On Tour's DWARF; [R] DirtyNet_startHostLookup / _SocketLookupDone / _SocketLookupFree;
// [U] retail use.

#include "layout.h"

struct HashTableT;
struct sAcctOut;
struct sNetInit;
struct sSess;
struct sSifQueue;

#ifndef __cplusplus
typedef struct HostentT HostentT;
#endif

struct HostentT {
    int done;                           // 0x00 [O]; [R] _SocketLookupDone: the IOP's 'name'/'done' answer (> 0 resolved,
                                        //      < 0 failed); [U] the return value of Done
    unsigned int addr;                  // 0x04 [O]; [R] _SocketLookupDone fetches 'name'/'addr' into it once resolved;
                                        //      [U] BuddyApi_update connects to it
    int (*Done)(struct HostentT* host); // 0x08 [O]; [R] = _SocketLookupDone; [U] BuddyApi_update polls it
    void (*Free)(struct HostentT* host);// 0x0C [O]; [R] = _SocketLookupFree; [U] BuddyApi_destroy / BuddyApi_disconnect /
                                        //      BuddyApi_update release a lookup through it
    char unk_10[0x48];                  // 0x10 [O] On Tour: name[64], sema, thread (PSP lookup thread); not touched on
                                        //      the PS2's EE side
    int unk_58;                         // 0x58 [R] the IOP's lookup id: DirtyNet_startHostLookup stores the 'name'/'look' reply,
                                        //      _SocketLookupDone / _SocketLookupFree send it back (On Tour: timeout)
};

CHECK_OFFSET(HostentT, done, 0x00);
CHECK_OFFSET(HostentT, addr, 0x04);
CHECK_OFFSET(HostentT, Done, 0x08);
CHECK_OFFSET(HostentT, Free, 0x0C);
CHECK_OFFSET(HostentT, unk_58, 0x58);
CHECK_SIZE(HostentT, 0x5C);

#ifdef __cplusplus
extern "C" {
#endif
extern char crcIface_funcTable[];
extern char DirtyNet_lookupDoneService[];
extern char DirtyNet_lookupFreeService[];
extern char DirtyNet_lookupService[];
extern char NetConn_macText[];
extern char NetLib_queueThreadStack[];
extern char NetSession_connectService[];
extern char NetSession_createService[];
extern char NetSession_destroyService[];
extern char NetSession_disconnectService[];
extern char NetSession_sendService[];
extern char NetSession_statusService[];
extern char slogin_startedFlag;
extern char xorIface_funcTable[];
extern int crcIface_digest;
extern int NetConn_moduleId;
extern int NetConn_startedFlag;
extern int NetLib_queueStartedFlag;
extern int PingRpc_responseService[];
extern int voipRpc_client[];
extern int voipRpc_recvBuffer[];
extern int voipRpc_statusWord[];
extern int xorIface_cipherState;
extern int* voipRpc_uncachedStatusWord;
extern unsigned char HashTable_keyFoldTable[];
extern unsigned char voipRpc_boundFlag;
extern unsigned char* xorIface_keyCursor;
extern unsigned char* xorIface_keyEnd;
extern unsigned char* xorIface_keyStart;
extern unsigned int _NetConn_uNextIdleTick;
extern unsigned short crctab[];

char* crcIface_get(void);
char* NetConnMAC(void);
char* PingRpc_create(void);
char* slogin_copyStringBounded(char* dst, char* src, int n);
char* xorIface_get(void);
int _SocketLookupDone(int* self);
int func_003F4330(void);
int HashTable_addInt(struct HashTableT* table, int key, int value);
int HashTable_addNodes(struct HashTableT* table, int n);
int HashTable_addString(struct HashTableT* table, char* key, int value);
int HashTable_findInt(struct HashTableT* table, int key);
int HashTable_hashString(struct HashTableT* table, char* key);
int HashTable_removeInt(struct HashTableT* table, int key);
int HashTable_removeString(struct HashTableT* table, char* key);
int HashTable_takeAny(struct HashTableT* table);
int NetConnDisconnect(void);
int NetConnStatus(int tag, int statusBuf, int statusBufSize);
int NetLib_checkSharedBlock(unsigned int blockAddr, int* out);
int NetLib_completeReplies(void);
int NetLib_fetchServiceDirectory(void);
int NetLib_isQueueStarted(void);
int NetLib_onCountInterrupt(int cause, void* handlerArg);
int NetSession_connect(struct sSess* self, unsigned int addr, int port);
int NetSession_disconnect(struct sSess* self);
int NetSession_getStatus(struct sSess* self, int key);
int NetSession_getTick(void);
int NetSession_peek(struct sSess* self, unsigned int* kindOut, unsigned int* argOut, char** dataOut);
int NetSession_recv(struct sSess* self, int kindOut, int argOut, char* buf, int max);
int NetSession_send(int* self, int packetKind, int packetArg, char* str, int len);
int NetTick(void);
int slogin_advanceOperation(int* out);
int slogin_beginOperation(unsigned int operation);
int slogin_buildSaveDescription(void* port);
int slogin_checkIconCrc(int iconData);
int slogin_clearStarted(void);
int slogin_closeSaveRecords(void);
int slogin_createSession(struct sNetInit* initParams);
int slogin_defaultPhase2(void);
int slogin_endOperation(void);
int slogin_enterCardMode(int mode, unsigned char copy);
int slogin_enterFirstMode(int* statusOut, int* errorOut);
int slogin_enterNextCardMode(int* statusOut, int* errorOut);
int slogin_finishPhase(void);
int slogin_freeNameBuffer(int ignored);
int slogin_freePasswordBuffer(int ignored);
int slogin_freeSession(void);
int slogin_installCardFunctions(void);
int slogin_mapSaveRecordError(int sysError);
int slogin_onCardModeError(int* statusOut, int* errorInOut);
int slogin_onCloseModeError(void);
int slogin_onNameWritten(void);
int slogin_onPasswordWritten(void);
int slogin_onSaveCreated(void);
int slogin_onSaveOpened(void);
int slogin_openSaveRecords(void);
int slogin_pollCardMode(int* out);
int slogin_reportKeptError(int statusOut, int* errorOut);
int slogin_returnToIdle(void);
int slogin_runModeStep(int* out);
int slogin_setStarted(void);
int slogin_shutdown(void);
int slogin_startCloseSave(void);
int slogin_startCreateSave(void);
int slogin_startDeleteAccount(void);
int slogin_startDeleteSave(void);
int slogin_startOpenSave(void);
int slogin_startOperation(int operation);
int slogin_startReadAccount(struct sAcctOut* accountBuf);
int slogin_startReadName(void);
int slogin_startReadPassword(void);
int slogin_startSaveAccount(char* name);
int slogin_startWriteName(void);
int slogin_startWritePassword(void);
int slogin_update(int* out);
int voipRpc_getStatusWord(void);
struct HashTableT* HashTable_create(int n, int bucketCount);
struct HostentT* SocketLookup(void* hostName, int timeoutMs);
struct sSess* NetSession_create(int size);
unsigned int crcIface_makeTableEntry(unsigned int crc);
void _SocketLookupFree(int* self);
void HashTable_destroy(struct HashTableT* table);
void mcHook_getCrcInterface(char** out);
void mcHook_notifyBusy(void);
void NetConnIdle(void);
void NetLib_onPollAlarm(int alarmId, int alarmTime, struct sSifQueue* queue);
void NetSession_destroy(int* session);
void NetSession_update(void);
void PingRpc_destroy(void* block);
void slogin_init(struct sNetInit* initParams);
void slogin_onCloseModeDone(int* statusOut);
void slogin_onNameRead(void);
void slogin_onPasswordRead(void);
void voipRpc_bind(void);
void voipRpc_connect(int peerAddr, unsigned short firstPort, int secondPort);
void voipRpc_setVoiceLevel(int level, int maxLevel);
void voipRpc_turnVoiceOn(void);
void voipRpc_unbind(void);
#ifdef __cplusplus
}
#endif

#endif /* SEG_DIRTYNET_H */
