#ifndef SCE_LIBUSBKB_H
#define SCE_LIBUSBKB_H

// Sony's SDK: the libusbkb functions the game calls.

#ifdef __cplusplus
extern "C" {
#endif
int sceUsbKbEnd(void);
int sceUsbKbGetInfo(void* info);
int sceUsbKbInit(int* out);
int sceUsbKbRead(unsigned int kbdNo, void* data);
int sceUsbKbSetLEDMode(int kbdNo, unsigned int mode);
int sceUsbKbSetLEDStatus(int kbdNo, unsigned char ledStatus);
int sceUsbKbSync(int mode, int* out);
unsigned short sceUsbKbCnvRawCode(int mode, int modKeys, int ledState, unsigned short ch);
void sceUsbKbClearRbuf(int);
void sceUsbKbSetArrangement(int keyboard, int arrangement);
void sceUsbKbSetCodeType(int, int);
void sceUsbKbSetReadMode(int keyboard, int readMode);
void sceUsbKbSetRepeat(int, int, int);
#ifdef __cplusplus
}
#endif

#endif // SCE_LIBUSBKB_H
