#ifndef SCE_SIFDEV_H
#define SCE_SIFDEV_H

// Sony's SDK: the sifdev functions the game calls.

struct S6B48;

#ifdef __cplusplus
extern "C" {
#endif
int isceSifDmaStat(int);
int isceSifSendCmd(int cmdId, int packet, int packetSize, int extraSrc, int extraDest, int extraSize);
int isceSifSetDma(void*, int);
int sceDevctl(char*, int, char*, unsigned int, int, unsigned int);
int sceLseek(int fileDesc, int offset, int whence);
int sceOpen(unsigned char* filePath, unsigned int flags, ...);
int sceRead(int fileDesc, int readBuf, int readSize);
int sceSifAllocIopHeap(int allocSize);
int sceSifBindRpc(struct S6B48* client, int rpcNumber, int mode);
int sceSifDmaStat(int);
int sceSifLoadModule(char*, int, int);
int sceSifRebootIop(const char* img);
int sceSifSearchModuleByName(char* modName);
int sceSifSetDma(void*, int);
int sceSifStopModule(int, int, int, int*);
int sceSifSyncIop(void);
void sceClose(int);
void sceFsReset(void);
void sceSifAddCmdHandler(int, void*, void*);
void sceSifExitCmd(void);
void sceSifInitCmd(void);
void sceSifInitIopHeap(void);
void sceSifSendCmd(int, void*, int, int, int, int);
void sceSifSetCmdBuffer(void*, int);
void sceSifUnloadModule(int fd);
#ifdef __cplusplus
}
#endif

#endif // SCE_SIFDEV_H
