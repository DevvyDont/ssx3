#ifndef DIRTYSOCK_KBREADER_H
#define DIRTYSOCK_KBREADER_H

// DirtySock's reader of USB keyboards, on Sony's libusbkb. It asks one keyboard after another for its keys, a step in
// each kbReader_update, and now and then which ones are connected.

#include "layout.h"

#ifndef __cplusplus
typedef struct sKbKey sKbKey;
typedef struct sKbMapEntry sKbMapEntry;
typedef struct sKbRead sKbRead;
#endif

// What a keyboard says at a time: Sony's USBKBDATA_t, and whether it is new.
struct sKbRead {
    unsigned int led;               // 0x00 bit 0 Num Lock, 1 Caps Lock, 2 Scroll Lock
    unsigned int mkey;              // 0x04 the modifier keys that are down
    int len;                        // 0x08 how many key codes there are
    unsigned short keycode[62];     // 0x0C USB's numbers of the keys that are down
    unsigned char ready;            // 0x88 nobody has taken it yet
};

CHECK_OFFSET(sKbRead, keycode, 0x0C);
CHECK_OFFSET(sKbRead, ready, 0x88);
CHECK_SIZE(sKbRead, 0x8C);

// A key as the game sees it.
struct sKbKey {
    unsigned char virtualKey;       // ui/virtualkey.h
    unsigned char character;        // 0: none
};

// The tables from USB's numbers to virtual keys.
struct sKbMapEntry {
    unsigned char unk_0;
    unsigned char virtualKey;
};

typedef void (*KbConnectProcT)(int keyboard, int connected);
typedef int (*KbIdleProcT)(int busy);

#ifdef __cplusplus
extern "C" {
#endif
extern struct sKbKey kbReader_translatedKey;
extern unsigned char kbReader_keypadCharTable[];
extern struct sKbMapEntry kbReader_defaultKeyTable[];
extern struct sKbMapEntry kbReader_numLockKeypadTable[];
// The other map's keys 46 up to 53 and 135 up to 139; both symbols stand where key 0 would be.
extern struct sKbMapEntry kbReader_altKeyTable[] __asm__("D_004513DC");
extern struct sKbMapEntry kbReader_altIntlKeyTable[] __asm__("D_0045133A");

// dir: where USBD.IRX and USBKB.IRX are, 0 when they are loaded. buffers: one for each keyboard, up to eight.
int kbReader_init(const char* dir, const char* args, struct sKbRead* buffers, KbConnectProcT onConnect,
                  KbIdleProcT idleHook);
int kbReader_shutdown(void);
int kbReader_loadModules(const char* dir, const char* args);
int kbReader_unloadModule(int module, int errorValue);
void kbReader_startInfoQuery(void);
int kbReader_finishInfoQuery(void);
int kbReader_findFreeKeyboard(int i);
void kbReader_startRead(void);
int kbReader_finishRead(void);
int kbReader_defaultIdleHook(int busy);
int kbReader_getMaxKeyboards(void);
void kbReader_defaultOnConnect(int keyboard, int connected);
void kbReader_setQueryPeriod(int updates);
void kbReader_update(void);
struct sKbRead* kbReader_takeReadBuffer(int keyboard);      // 0 when there is nothing new
int kbReader_isConnected(int keyboard);
int kbReader_updateAnyConnected(void);
struct sKbMapEntry* kbReader_getAltKeyMapEntry(unsigned int keyCode);
// map: 0, or not 0 for the other key map; the characters come from Sony's map of this number.
void kbReader_getVirtualKey(struct sKbKey* key, struct sKbRead* read, int map, int keyCode);
void kbReader_getKeyChar(struct sKbKey* key, struct sKbRead* read, int map, unsigned int keyCode);
int kbReader_testModifierKey(unsigned int modifiers, unsigned int virtualKey, unsigned int* down);
int kbReader_testLockKey(int leds, unsigned int virtualKey, unsigned int* on);
int kbReader_isKeyDown(struct sKbRead* read, int map, int i, int virtualKey);
struct sKbKey* kbReader_translateKey(struct sKbRead* read, int map, int i);     // good until the next call
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_KBREADER_H
