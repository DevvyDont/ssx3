#ifndef SCE_LIBMC_H
#define SCE_LIBMC_H

// Sony's SDK: the libmc functions the game calls.

#ifdef __cplusplus
extern "C" {
#endif
int sceMcClose(int fileDesc);
int sceMcDelete(int cardPort, int cardSlot, char* filePath);
int sceMcFlush(int fileDesc);
int sceMcFormat(int cardPort, int cardSlot);
int sceMcGetDir(int h, int a1, char* name, int a3, int a4, void* buf);
int sceMcGetInfo(int cardPort, int cardSlot, int* typeOut, int* freeOut, int* formatOut);
int sceMcMkdir(int h, int a1, char* name);
int sceMcOpen(int h, int a1, char* name, int a3);
int sceMcRead(int fileDesc, int readBuf, int readSize);
int sceMcSeek(int fileDesc, int seekOffset, int seekOrigin);
int sceMcSync(int syncMode, int* cmdOut, int* resultOut);
int sceMcWrite(int h, int a1, int a2);
void sceMcInit(void);
#ifdef __cplusplus
}
#endif

#endif // SCE_LIBMC_H
