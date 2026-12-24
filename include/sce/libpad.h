#ifndef SCE_LIBPAD_H
#define SCE_LIBPAD_H

// Sony's SDK: the libpad functions the game calls.

#ifdef __cplusplus
extern "C" {
#endif
int scePadEnterPressMode(int port, int slot);
int scePadGetReqState(int port, int slot);
int scePadGetState(int port, int slot);
int scePadInfoAct(int port, int slot, int actIndex, int infoKind);
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadInfoPressMode(int port, int slot);
int scePadPortClose(int port, int slot);
int scePadRead(int port, int slot, unsigned char* data);
int scePadSetActAlign(int port, int slot, unsigned char* data);
int scePadSetActDirect(int port, int slot, unsigned char* src);
int scePadSetMainMode(int port, int slot, int modeIndex, int lockMode);
void scePadInit(int a);
#ifdef __cplusplus
}
#endif

#endif // SCE_LIBPAD_H
