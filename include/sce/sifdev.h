#ifndef SCE_SIFDEV_H
#define SCE_SIFDEV_H

// Sony's SDK: the sifdev functions the game calls.

// One DMA of sceSifSetDma.
struct sceSifDmaData {
    unsigned int data;
    unsigned int addr;
    unsigned int size;
    unsigned int mode;
};

// The head of a SIF command packet.
struct sceSifCmdHdr {
    unsigned int psize : 8;
    unsigned int dsize : 24;
    unsigned int daddr;
    unsigned int fcode;
    unsigned int opt;
};

// The client's side of a SIF RPC binding.
struct sceSifClientData {
    void* paddr;
    unsigned int pid;
    int tid;
    unsigned int mode;
    unsigned int command;
    void* buff;
    void* gp;
    void* func;
    void* para;
    void* serve;                // 0 until the server answers sceSifBindRpc
};

#ifdef __cplusplus
extern "C" {
#endif
int isceSifDmaStat(int);
int isceSifSendCmd(int cmdId, void* packet, int packetSize, int extraSrc, int extraDest, int extraSize);
int isceSifSetDma(void*, int);
int sceDevctl(char*, int, char*, unsigned int, int, unsigned int);
int sceLseek(int fileDesc, int offset, int whence);
int sceOpen(unsigned char* filePath, unsigned int flags, ...);
int sceRead(int fileDesc, int readBuf, int readSize);
int sceSifAllocIopHeap(int allocSize);
int sceSifFreeIopHeap(int addr);
int sceSifCallRpc(void* client, int function, int mode, void* send, int sendSize, void* receive, int receiveSize,
                  void* endFunction, void* endParam);
int sceSifCheckStatRpc(void* client);
int sceSifBindRpc(void* client, int rpcNumber, int mode);
int sceSifDmaStat(int);
int sceSifLoadModule(const char* path, int argSize, const char* args);
int sceSifRebootIop(const char* img);
int sceSifSearchModuleByName(char* modName);
int sceSifSetDma(void*, int);
int sceSifStopModule(int, int, int, int*);
int sceSifSyncIop(void);
int sceClose(int fd);
int sceWrite(int fd, const void* buffer, int size);
void sceFsReset(void);
void sceSifAddCmdHandler(int, void*, void*);
void sceSifExitCmd(void);
void sceSifInitCmd(void);
void sceSifInitIopHeap(void);
int sceSifSendCmd(int, void*, int, int, int, int);
void sceSifSetCmdBuffer(void*, int);
int sceSifUnloadModule(int module);
#ifdef __cplusplus
}
#endif

#endif // SCE_SIFDEV_H
