#ifndef SEG_KBREADER_H
#define SEG_KBREADER_H

// A USB keyboard's 0x8C-byte read buffer (sceUsbKbRead fills it), from the keyboard reader in dirtysock/kbreader
// (kbReader_*). [U] kbReader_startRead / kbReader_finishRead compare the first two words with the last read's,
// kbReader_finishRead tests the key count, kbReader_translateKey / kbReader_isKeyDown read the key codes from +0xC,
// kbReader_getVirtualKey / kbReader_getKeyChar read the LED and modifier words; the reader keeps its ready flag at
// +0x88; kbReader_takeReadBuffer hands one to cUsbKeyboard::update (online/usbkeyboard.h), which copies the LED word's
// bit 0 into its slot flags. The first 0x88 bytes look like Sony libusbkb's USBKBDATA_t (LED, modifiers, count, key
// codes). Name ours.

#include "layout.h"

#ifndef __cplusplus
typedef struct sKbRead sKbRead;
#endif

struct sKbRead {
    unsigned led;                       /* 0x00: LED word (bit 0 Num Lock) */
    unsigned mkey;                      /* 0x04: modifier-key word */
    int len;                            /* 0x08: number of key codes */
    unsigned short keycode[62];         /* 0x0C: USB HID key codes */
    unsigned char ready;                /* 0x88: 1 when the buffer holds unread data */
};

CHECK_OFFSET(sKbRead, led, 0x00);
CHECK_OFFSET(sKbRead, mkey, 0x04);
CHECK_OFFSET(sKbRead, len, 0x08);
CHECK_OFFSET(sKbRead, keycode, 0x0C);
CHECK_OFFSET(sKbRead, ready, 0x88);
CHECK_SIZE(sKbRead, 0x8C);

#ifdef __cplusplus
extern "C" {
#endif
extern char kbReader_translatedKey;
extern unsigned char kbReader_keypadCharTable[];

int kbReader_defaultIdleHook(void);
int kbReader_findFreeKeyboard(int i);
int kbReader_finishInfoQuery(void);
int kbReader_finishRead(void);
int kbReader_getMaxKeyboards(void);
int kbReader_isConnected(int keyboard);
int kbReader_isKeyDown(struct sKbRead* kbdState, int mapMode, int idx, int virtKey);
int kbReader_loadModules(char* name, char* str);
int kbReader_shutdown(void);
int kbReader_testLockKey(int lockFlags, unsigned int mode, int* out);
int kbReader_testModifierKey(unsigned int flags, unsigned int key, unsigned int* out);
int kbReader_unloadModule(int handle, int errorValue);
short* kbReader_getAltKeyMapEntry(unsigned int keyCode);
struct sKbRead* kbReader_takeReadBuffer(int n);
void kbReader_defaultOnConnect(int keyboard, int on);
void kbReader_getKeyChar(unsigned char* self, int* fl, int kb, unsigned int code);
void kbReader_getVirtualKey(char* out, struct sKbRead* flags, int mode, int keyCode);
void kbReader_startInfoQuery(void);
void kbReader_startRead(void);
void kbReader_update(void);
#ifdef __cplusplus
}
#endif

#endif /* SEG_KBREADER_H */
