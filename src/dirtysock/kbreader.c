#include "common.h"
#include "dirtysock/kbreader.h"
#include "ui/virtualkey.h"
#include "libc.h"
#include "sce/libusbkb.h"
#include "sce/sifdev.h"

// DirtySock's reader of USB keyboards (dirtysock/kbreader.h). Most of these functions were matched in peak3project's
// fork (github.com/peak3project/ssx3).

#define KB_MAX 8

enum { kKB_IDLE, kKB_QUERY, kKB_READ, kKB_HOOK };       // what kbReader_state.state waits for (names ours)

// libusbkb's modifier bits.
#define KB_LCTRL 0x01
#define KB_LSHIFT 0x02
#define KB_LALT 0x04
#define KB_LWIN 0x08
#define KB_RCTRL 0x10
#define KB_RSHIFT 0x20
#define KB_RALT 0x40
#define KB_RWIN 0x80

// libusbkb's LED bits.
#define KB_NUMLOCK 1
#define KB_CAPSLOCK 2
#define KB_SCRLOCK 4

// USB's numbers of the keypad's keys: / * - + and Enter, then the ones with a digit.
#define KEY_KEYPAD 84
#define KEY_KEYPAD_DIGITS 89

struct sKbState {
    int modules[2];                     // 0x00 USBD.IRX and USBKB.IRX
    struct {
        int maxConnect;
        int nowConnect;
        unsigned char status[128];      // connected
    } info;                             // 0x08 as sceUsbKbGetInfo fills it
    int count;                          // 0x90
    unsigned char wasConnected[KB_MAX]; // 0x94
    unsigned int state;                 // 0x9C
    unsigned char busy;                 // 0xA0
    int current;                        // 0xA4
    struct sKbRead* buffers;            // 0xA8
    unsigned int lastLed;               // 0xAC of the current keyboard, before the read
    unsigned int lastMkey;              // 0xB0
    int updates;                        // 0xB4 since the last query
    int queryPeriod;                    // 0xB8
    KbConnectProcT onConnect;           // 0xBC
    KbIdleProcT idleHook;               // 0xC0 0: is there something to do first, 1: is it done
};

extern struct sKbState kbReader_state;

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_loadModules);
#ifdef SKIP_ASM
int kbReader_loadModules(const char* dir, const char* args) {
    char path[0x100];

    if (dir == 0) {
        kbReader_state.modules[0] = -1;
        kbReader_state.modules[1] = -1;
        return 0;
    }
    if (args == 0) goto fail;
    strcpy(path, dir);
    strcat(path, "USBD.IRX");
    kbReader_state.modules[0] = sceSifLoadModule(path, 0, 0);
    if (kbReader_state.modules[0] < 0) goto fail;
    strcpy(path, dir);
    strcat(path, "USBKB.IRX");
    kbReader_state.modules[1] = sceSifLoadModule(path, strlen(args) + 1, args);
    if (kbReader_state.modules[1] < 0) return -1;
    return 0;
fail:
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_unloadModule);
#ifdef SKIP_ASM
int kbReader_unloadModule(int module, int errorValue) {
    int stopResult[4];
    int result = 0;

    if (module >= 0) {
        if (sceSifStopModule(module, 0, 0, stopResult) < 0) result = errorValue;
        if (sceSifUnloadModule(module) < 0) result = errorValue;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_startInfoQuery);
#ifdef SKIP_ASM
void kbReader_startInfoQuery(void) {
    int i;

    for (i = 0; i < kbReader_state.count; i++) kbReader_state.wasConnected[i] = kbReader_state.info.status[i];
    if (sceUsbKbGetInfo(&kbReader_state.info) == 0) {
        kbReader_state.state = kKB_QUERY;
        kbReader_state.busy = 1;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_finishInfoQuery);
#ifdef SKIP_ASM
// Tells onConnect what has changed. Returns not 0 while the query runs.
int kbReader_finishInfoQuery(void) {
    int result;
    int running;
    int i;

    running = sceUsbKbSync(1, &result);
    if (running != 0) return running;
    for (i = 0; i < kbReader_state.count; i++) {
        if (kbReader_state.wasConnected[i] != kbReader_state.info.status[i]) {
            kbReader_state.onConnect(i, kbReader_state.info.status[i]);
        }
    }
    kbReader_state.busy = 0;
    kbReader_state.state = kKB_IDLE;
    return running;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_findFreeKeyboard);
#ifdef SKIP_ASM
// The next connected keyboard from i on whose buffer has been taken; -1: none.
int kbReader_findFreeKeyboard(int i) {
    int n;

    for (n = 0; n < kbReader_state.count; n++) {
        if (i >= kbReader_state.count) i = 0;
        if (kbReader_state.info.status[i] != 0) {
            if (kbReader_state.buffers[i].ready == 0) return i;
        }
        i++;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_startRead);
#ifdef SKIP_ASM
void kbReader_startRead(void) {
    int keyboard = kbReader_findFreeKeyboard(kbReader_state.current + 1);
    sKbRead* read;

    if (keyboard != -1) {
        kbReader_state.current = keyboard;
        read = &kbReader_state.buffers[keyboard];
        kbReader_state.lastLed = read->led;
        kbReader_state.lastMkey = read->mkey;
        if (sceUsbKbRead(keyboard, read) == 0) {
            kbReader_state.state = kKB_READ;
            kbReader_state.busy = 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_finishRead);
#ifdef SKIP_ASM
int kbReader_finishRead(void) {
    int result;
    int error;

    error = sceUsbKbSync(0, &result);
    if (error != 0) return error;
    {
        sKbRead* read = &kbReader_state.buffers[kbReader_state.current];
        if (read->len > 0 || read->mkey != kbReader_state.lastMkey || read->led != kbReader_state.lastLed) {
            read->ready = 1;
        }
    }
    kbReader_state.busy = 0;
    kbReader_state.state = kKB_IDLE;
    return error;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_defaultIdleHook);
#ifdef SKIP_ASM
int kbReader_defaultIdleHook(int busy) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_init);
#ifdef SKIP_ASM
static inline struct sKbState* getState(void) {
    return &kbReader_state;
}

int kbReader_init(const char* dir, const char* args, sKbRead* buffers, KbConnectProcT onConnect,
                  KbIdleProcT idleHook) {
    int i;

    if (kbReader_loadModules(dir, args) < 0) return -1;
    if (sceUsbKbInit(&kbReader_state.count) == -1) return -1;
    if (getState()->count > KB_MAX) getState()->count = KB_MAX;
    getState()->buffers = buffers;
    for (i = 0; i < getState()->count; i++) {
        getState()->info.status[i] = 0;
        getState()->wasConnected[i] = 0;
        buffers[i].ready = 0;
    }
    kbReader_state.current = 0;
    kbReader_state.queryPeriod = 60;
    kbReader_state.updates = 60;
    kbReader_state.busy = 0;
    kbReader_state.onConnect = onConnect ? onConnect : kbReader_defaultOnConnect;
    kbReader_state.idleHook = idleHook ? idleHook : kbReader_defaultIdleHook;
    kbReader_startInfoQuery();
    while (kbReader_finishInfoQuery()) {
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_shutdown);
#ifdef SKIP_ASM
// Returns 1 and 2 for the modules that didn't stop.
int kbReader_shutdown(void) {
    int errors;

    sceUsbKbEnd();
    errors = kbReader_unloadModule(kbReader_state.modules[1], 1);
    return errors | kbReader_unloadModule(kbReader_state.modules[0], 2);
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_getMaxKeyboards);
#ifdef SKIP_ASM
int kbReader_getMaxKeyboards(void) {
    return kbReader_state.count;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_defaultOnConnect);
#ifdef SKIP_ASM
void kbReader_defaultOnConnect(int keyboard, int connected) {
    int result;

    if (connected) {
        result = sceUsbKbSetLEDStatus(keyboard, KB_NUMLOCK);
        if (result == 0) sceUsbKbSync(0, &result);
        result = sceUsbKbSetLEDMode(keyboard, 1);
        if (result == 0) sceUsbKbSync(0, &result);
        sceUsbKbClearRbuf(keyboard);
        sceUsbKbSetRepeat(keyboard, 30, 2);
        sceUsbKbSetCodeType(keyboard, 0);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_setQueryPeriod);
#ifdef SKIP_ASM
void kbReader_setQueryPeriod(int updates) {
    kbReader_state.queryPeriod = updates;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_update);
#ifdef SKIP_ASM
// Once a frame. A read goes on all the time, but every queryPeriod updates it is asked which keyboards are there.
void kbReader_update(void) {
    switch (kbReader_state.state) {
    case kKB_QUERY:
        kbReader_finishInfoQuery();
        break;
    case kKB_IDLE:
        break;
    case kKB_READ:
        kbReader_finishRead();
        break;
    case kKB_HOOK:
        if (kbReader_state.idleHook(1) != 0) kbReader_state.state = kKB_IDLE;
        break;
    }
    if (kbReader_state.state == kKB_IDLE) {
        if (kbReader_state.idleHook(0) != 0) kbReader_state.state = kKB_HOOK;
        if (kbReader_state.state == kKB_IDLE) {
            kbReader_state.updates = kbReader_state.updates + 1;
            if (kbReader_state.queryPeriod < kbReader_state.updates) {
                kbReader_state.updates = 0;
                kbReader_startInfoQuery();
            } else {
                kbReader_startRead();
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_takeReadBuffer);
#ifdef SKIP_ASM
sKbRead* kbReader_takeReadBuffer(int keyboard) {
    if (kbReader_state.buffers[keyboard].ready == 1) {
        kbReader_state.buffers[keyboard].ready = 0;
        return &kbReader_state.buffers[keyboard];
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_isConnected);
#ifdef SKIP_ASM
int kbReader_isConnected(int keyboard) {
    return kbReader_state.info.status[keyboard] != 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/kbreader", kbReader_updateAnyConnected);
#ifdef SKIP_ASM
int kbReader_updateAnyConnected(void) {
    int i;

    kbReader_update();
    for (i = 0; i < kbReader_getMaxKeyboards(); i++) {
        if (kbReader_isConnected(i) == 1) return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_getAltKeyMapEntry);
#ifdef SKIP_ASM
sKbMapEntry* kbReader_getAltKeyMapEntry(unsigned int keyCode) {
    if (keyCode - 46 < 8) return &kbReader_altKeyTable[keyCode];
    if (keyCode - 135 >= 5) return &kbReader_defaultKeyTable[keyCode];
    return &kbReader_altIntlKeyTable[keyCode];
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_getVirtualKey);
#ifdef SKIP_ASM
void kbReader_getVirtualKey(sKbKey* key, sKbRead* read, int map, int keyCode) {
    sKbMapEntry* entry;
    unsigned int keypadKey;

    if ((read->led & KB_NUMLOCK) && (keypadKey = keyCode - KEY_KEYPAD_DIGITS, keypadKey < 11)) {
        entry = &kbReader_numLockKeypadTable[keypadKey];
    } else if (map == 0) {
        entry = &kbReader_defaultKeyTable[keyCode];
    } else {
        entry = kbReader_getAltKeyMapEntry(keyCode);
    }
    key->virtualKey = entry->virtualKey;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_getKeyChar);
#ifdef SKIP_ASM
void kbReader_getKeyChar(sKbKey* key, sKbRead* read, int map, unsigned int keyCode) {
    unsigned int keypadKey = keyCode - KEY_KEYPAD;

    if (keypadKey < 16) {
        if (keyCode < KEY_KEYPAD_DIGITS || (read->led & KB_NUMLOCK)) {
            key->character = kbReader_keypadCharTable[keypadKey];
        } else {
            key->character = 0;
        }
    } else {
        int character = sceUsbKbCnvRawCode(map, read->mkey, read->led, keyCode & 0xFFFF);
        if (character < 0x100) {
            key->character = character;
        } else {
            key->character = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_testModifierKey);
#ifdef SKIP_ASM
// Returns whether the key is a modifier at all. Shift and Alt look at the left key only, Control at both.
int kbReader_testModifierKey(unsigned int modifiers, unsigned int virtualKey, unsigned int* down) {
    int isModifier = 1;
    unsigned int bits = 0;

    switch (virtualKey) {
    case kVK_LWin:
        bits = modifiers & KB_LWIN;
        break;
    case kVK_RControl:
        bits = modifiers & KB_RCTRL;
        break;
    case kVK_RShift:
        bits = modifiers & KB_RSHIFT;
        break;
    case kVK_LShift:
    case kVK_Shift:
        bits = modifiers & KB_LSHIFT;
        break;
    case kVK_Menu:
    case kVK_LMenu:
        bits = modifiers & KB_LALT;
        break;
    case kVK_Control:
        bits = modifiers & (KB_LCTRL | KB_RCTRL);
        break;
    case kVK_RWin:
        bits = modifiers & KB_RWIN;
        break;
    case kVK_LControl:
        bits = modifiers & KB_LCTRL;
        break;
    case kVK_RMenu:
        bits = modifiers & KB_RALT;
        break;
    default:
        isModifier = 0;
        break;
    }
    if (isModifier) *down = bits;
    return isModifier;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_testLockKey);
#ifdef SKIP_ASM
// Returns whether the key is one with a light.
int kbReader_testLockKey(int leds, unsigned int virtualKey, unsigned int* on) {
    int isLock = 1;
    int light = 0;

    switch (virtualKey) {
    case kVK_NumLock:
        light = leds & KB_NUMLOCK;
        break;
    case kVK_Capital:
        light = leds & KB_CAPSLOCK;
        break;
    case kVK_Scroll:
        light = leds & KB_SCRLOCK;
        break;
    default:
        isLock = 0;
        break;
    }
    if (isLock) *on = light;
    return isLock;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_isKeyDown);
#ifdef SKIP_ASM
// A modifier or a lock key is down as the read says; for another key only its i-th key code is looked at.
int kbReader_isKeyDown(sKbRead* read, int map, int i, int virtualKey) {
    unsigned int down = 0;
    sKbKey key;
    int keyCode = read->keycode[i];

    if (kbReader_testModifierKey(read->mkey, virtualKey, &down) == 0) {
        if (kbReader_testLockKey(read->led, virtualKey, &down) == 0) {
            kbReader_getVirtualKey(&key, read, map, keyCode);
            if (key.virtualKey == virtualKey) down = 1;
        }
    }
    return down;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_translateKey);
#ifdef SKIP_ASM
sKbKey* kbReader_translateKey(sKbRead* read, int map, int i) {
    unsigned int keyCode = read->keycode[i];

    kbReader_getVirtualKey(&kbReader_translatedKey, read, map, keyCode);
    kbReader_getKeyChar(&kbReader_translatedKey, read, map, keyCode);
    return &kbReader_translatedKey;
}
#endif
