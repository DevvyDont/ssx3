#include "common.h"
#include "seg/kbreader.h"
#include "ui/virtualkey.h"
#include "dirtysock/dirtydnas.h"
#include "libc.h"
#include "sce/libusbkb.h"
#include "sce/sifdev.h"

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_loadModules);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* struct sKbRead, a USB keyboard's read buffer: seg/kbreader.h. */

/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */
struct sKb {
    int fd[2];                          /* 0x00 */
    int info[2];                        /* 0x08 */
    unsigned char v[128];               /* 0x10: connected */
    int cnt;                            /* 0x90 */
    unsigned char prev[8];              /* 0x94 */
    unsigned st;                        /* 0x9C */
    unsigned char flag;                 /* 0xA0 */
    int cur;                            /* 0xA4 */
    struct sKbRead *ents;               /* 0xA8 */
    int a;                              /* 0xAC */
    int b;
    int tick;                           /* 0xB4 */
    int period;
    void (*onConnect)(int, int);        /* 0xBC: (names ours) [U] called with (keyboard, connected) on a change */
    int (*idleHook)(int);               /* 0xC0: [U] polled by kbReader_update */
};

extern struct sKb kbReader_state;

extern char *strcpy(char *, const char *);
extern int fBA68(char *, int, const char *) __asm__("sceSifLoadModule");
/**
 * Loads the USB driver modules USBD.IRX and USBKB.IRX from a directory.
 *
 * With @p name 0 it only marks both module ids in kbReader_state as -1 and returns 0. Otherwise loads @p name + "USBD.IRX"
 * without arguments and @p name + "USBKB.IRX" with @p str as its argument text (sceSifLoadModule, the SIF module loader),
 * keeping the ids in kbReader_state.fd[0] and fd[1]. Called by the USB keyboard setup kbReader_init.
 *
 * @param name  directory prefix of the IRX files, or 0
 * @param str  argument text for USBKB.IRX
 * @return 0, or -1 when @p str is 0 or a load fails
 */
int kbReader_loadModules(char *name, char *str) {
    char path[0x100];
    if (name == 0) {
        kbReader_state.fd[0] = -1;
        kbReader_state.fd[1] = -1;
        return 0;
    }
    if (str == 0) goto fail;
    strcpy(path, name);
    strcat(path, "USBD.IRX");
    kbReader_state.fd[0] = fBA68(path, 0, 0);
    if (kbReader_state.fd[0] < 0) goto fail;
    strcpy(path, name);
    strcat(path, "USBKB.IRX");
    kbReader_state.fd[1] = fBA68(path, strlen(str) + 1, str); if (kbReader_state.fd[1] < 0) return -1; return 0;
fail:
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_unloadModule);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int sceSifUnloadModule_view(int) __asm__("sceSifUnloadModule");
/**
 * Stops and unloads an IOP module by its id (sceSifStopModule, then sceSifUnloadModule).
 *
 * @param handle  module id (nothing is done when negative)
 * @param errorValue  value to return when either call fails
 * @return 0, or @p errorValue on failure
 */
int kbReader_unloadModule(int handle, int errorValue) {
    int buf[4];
    int result = 0;
    if (handle >= 0) {
        if (sceSifStopModule(handle, 0, 0, buf) < 0) result = errorValue;
        if (sceSifUnloadModule_view(handle) < 0) result = errorValue;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_startInfoQuery);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */

/**
 * Starts an asynchronous USB keyboard connection query.
 *
 * Copies each keyboard's connected flag (kbReader_state +0x10) to the previous flags (+0x94), then asks for the keyboard
 * info (sceUsbKbGetInfo into +0x8); when the request is accepted sets the state (+0x9C) to 1 and the busy flag (+0xA0).
 * kbReader_finishInfoQuery finishes it.
 */
void kbReader_startInfoQuery(void) {
    int i;
    for (i = 0; i < kbReader_state.cnt; i++) kbReader_state.prev[i] = kbReader_state.v[i];
    if (sceUsbKbGetInfo(kbReader_state.info) == 0) {
        kbReader_state.st = 1;
        kbReader_state.flag = 1;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_finishInfoQuery);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */

/**
 * Finishes the USB keyboard connection query started by kbReader_startInfoQuery.
 *
 * Polls the request without waiting (sceUsbKbSync with mode 1). When it has finished, calls the connect callback
 * (+0xBC) with (keyboard, connected) for every keyboard whose connected flag changed, and clears the busy flag and the
 * state.
 *
 * @return the poll result: nonzero while the query is still running
 */
int kbReader_finishInfoQuery(void) {
    int syncResult;
    int syncBusy;
    int i;
    syncBusy = sceUsbKbSync(1, &syncResult);
    if (syncBusy != 0) return syncBusy;
    for (i = 0; i < kbReader_state.cnt; i++) {
        if (kbReader_state.prev[i] != kbReader_state.v[i]) kbReader_state.onConnect(i, kbReader_state.v[i]);
    }
    kbReader_state.flag = 0;
    kbReader_state.st = 0;
    return syncBusy;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_findFreeKeyboard);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */

/**
 * Finds the next connected USB keyboard, starting at @p i and wrapping, whose read buffer is not holding unread data
 * (ready flag at +0x88 of its 0x8C-byte buffer clear).
 *
 * @param i  keyboard to start from
 * @return the keyboard index, or -1 when there is none
 */
int kbReader_findFreeKeyboard(int i) {
    int checked;
    for (checked = 0; checked < kbReader_state.cnt; checked++) {
        if (i >= kbReader_state.cnt) i = 0;
        if (kbReader_state.v[i] != 0) {
            if (kbReader_state.ents[i].ready == 0) return i;
        }
        i++;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_startRead);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */

/**
 * Starts reading the next USB keyboard that has room (kbReader_findFreeKeyboard from the one after the current, +0xA4).
 *
 * Makes it current, remembers its buffer's first two words (LED and modifier state, +0xAC / +0xB0) and starts an
 * asynchronous read into the buffer (sceUsbKbRead); when accepted sets the state to 2 and the busy flag.
 */
void kbReader_startRead(void) {
    int id = kbReader_findFreeKeyboard(kbReader_state.cur + 1);
    struct sKbRead *readBuf;
    if (id != -1) {
        kbReader_state.cur = id;
        readBuf = &kbReader_state.ents[id];
        kbReader_state.a = readBuf->led;
        kbReader_state.b = readBuf->mkey;
        if (sceUsbKbRead(id, readBuf) == 0) {
            kbReader_state.st = 2;
            kbReader_state.flag = 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_finishRead);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */

/**
 * Finishes the USB keyboard read started by kbReader_startRead.
 *
 * Waits for the read to finish (sceUsbKbSync with mode 0, the blocking wait). Then marks the current keyboard's buffer
 * ready (+0x88 = 1) if it holds key codes or its LED / modifier words changed from the remembered ones, and clears the
 * busy flag and the state.
 *
 * @return 0, or sceUsbKbSync's error (-1 when the keyboard library is not running)
 */
int kbReader_finishRead(void) {
    int syncResult;
    int syncStatus;
    syncStatus = sceUsbKbSync(0, &syncResult);
    if (syncStatus != 0) return syncStatus;
    {
        struct sKbRead *readBuf = &kbReader_state.ents[kbReader_state.cur];
        if (readBuf->len > 0 || readBuf->mkey != kbReader_state.b || readBuf->led != kbReader_state.a) readBuf->ready = 1;
    }
    kbReader_state.flag = 0;
    kbReader_state.st = 0;
    return syncStatus;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_defaultIdleHook);
#ifdef SKIP_ASM
/**
 * Default idle hook of the USB keyboard reader: does nothing and returns 0 (never claims the update).
 *
 * @return 0
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int kbReader_defaultIdleHook(void) { return 0; }
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_init);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */

static inline struct sKb *ctl(void) { return &kbReader_state; }
/**
 * Starts the USB keyboard reader.
 *
 * Loads the USB modules (kbReader_loadModules with @p name / @p str) and initialises the keyboard library (sceUsbKbInit with
 * the max-connect word D_00526010, capped at 8). Clears every keyboard's connected and previous flags and the ready
 * flag of each 0x8C-byte buffer in @p ents, resets the current keyboard, sets the info-refresh period and counter to 60
 * updates, installs the callbacks (defaults kbReader_defaultOnConnect and kbReader_defaultIdleHook) and runs one connection query to
 * completion (kbReader_startInfoQuery, then kbReader_finishInfoQuery until done). The USB keyboard reader object (cUsbKeyboard::cUsbKeyboard) calls it
 * with no module path, so the modules are expected to be loaded already (initOnline loads them).
 *
 * @param name  directory of USBD.IRX / USBKB.IRX, or 0 to skip loading
 * @param str  argument text for USBKB.IRX
 * @param ents  read buffers, 0x8C bytes per keyboard
 * @param onConnect  called with (keyboard, connected) when a keyboard connects or disconnects (0 for kbReader_defaultOnConnect)
 * @param idleHook  idle hook polled by kbReader_update (0 for kbReader_defaultIdleHook)
 * @return 0, or -1 when a module or the library fails to start
 */
int kbReader_init(char *name, char *str, struct sKbRead *ents, void (*onConnect)(int, int), int (*idleHook)(int)) {
    int i;
    if (kbReader_loadModules(name, str) < 0) return -1;
    if (sceUsbKbInit(&kbReader_state.cnt) == -1) return -1;
    if (ctl()->cnt > 8) ctl()->cnt = 8;
    ctl()->ents = ents;
    for (i = 0; i < ctl()->cnt; i++) {
        ctl()->v[i] = 0;
        ctl()->prev[i] = 0;
        ents[i].ready = 0;
    }
    kbReader_state.cur = 0;
    kbReader_state.period = 0x3C;
    kbReader_state.tick = 0x3C;
    kbReader_state.flag = 0;
    kbReader_state.onConnect = onConnect ? onConnect : kbReader_defaultOnConnect;
    kbReader_state.idleHook = idleHook ? idleHook : kbReader_defaultIdleHook;
    kbReader_startInfoQuery();
    while (kbReader_finishInfoQuery()) ;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_shutdown);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */

/**
 * Shuts the USB keyboard reader down: ends the keyboard library (sceUsbKbEnd) and unloads USBKB.IRX and USBD.IRX
 * (kbReader_unloadModule with error values 1 and 2).
 *
 * @return 0, or the OR of the error values of the unloads that failed
 */
int kbReader_shutdown(void) {
    int unloadErrors;
    sceUsbKbEnd();
    unloadErrors = kbReader_unloadModule(kbReader_state.fd[1], 1);
    return unloadErrors | kbReader_unloadModule(kbReader_state.fd[0], 2);
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_getMaxKeyboards);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns the number of USB keyboards the reader handles (the max-connect word kbReader_state.cnt).
 *
 * @return the keyboard count
 */
int kbReader_getMaxKeyboards(void) { return kbReader_state.cnt; }
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_defaultOnConnect);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Default connect callback of the USB keyboard reader: sets up a keyboard that has just connected.
 *
 * When @p on is set: LED status 1 and LED mode 1 (each waited for with sceUsbKbSync), clears its buffered keys
 * (sceUsbKbClearRbuf), sets key repeat to delay 30, rate 2 (sceUsbKbSetRepeat) and the code type to 0 (sceUsbKbSetCodeType).
 *
 * @param keyboard  keyboard index
 * @param on  nonzero when it connected
 */
void kbReader_defaultOnConnect(int keyboard, int on) {
    int res;
    if (on) {
        res = sceUsbKbSetLEDStatus(keyboard, 1);
        if (res == 0) sceUsbKbSync(0, &res);
        res = sceUsbKbSetLEDMode(keyboard, 1);
        if (res == 0) sceUsbKbSync(0, &res);
        sceUsbKbClearRbuf(keyboard);
        sceUsbKbSetRepeat(keyboard, 0x1E, 2);
        sceUsbKbSetCodeType(keyboard, 0);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_setQueryPeriod);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Sets how many reader updates pass between USB keyboard connection queries (kbReader_state +0xB8).
 *
 * @param queryPeriod  the period in updates
 */
void kbReader_setQueryPeriod(int queryPeriod) { kbReader_state.period = queryPeriod; }
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */

/**
 * Runs one step of the USB keyboard reader.
 *
 * By state (+0x9C): 1 finishes a connection query (kbReader_finishInfoQuery), 2 finishes a read (kbReader_finishRead), 3 polls the idle
 * hook with 1 until it returns nonzero. When idle (state 0), a nonzero idle hook with 0 moves to state 3; otherwise the
 * counter (+0xB4) advances, and past the period (+0xB8) it restarts at 0 and queries the connections (kbReader_startInfoQuery),
 * else it starts reading the next keyboard (kbReader_startRead).
 */
void kbReader_update(void) {
    switch (kbReader_state.st) {
    case 1: kbReader_finishInfoQuery(); break;
    case 0: break;
    case 2: kbReader_finishRead(); break;
    case 3: if (kbReader_state.idleHook(1) != 0) kbReader_state.st = 0; break;
    }
    if (kbReader_state.st == 0) {
        if (kbReader_state.idleHook(0) != 0) kbReader_state.st = 3;
        if (kbReader_state.st == 0) {
            kbReader_state.tick = kbReader_state.tick + 1;
            if (kbReader_state.period < kbReader_state.tick) { kbReader_state.tick = 0; kbReader_startInfoQuery(); } else { kbReader_startRead(); }
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_takeReadBuffer);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */

/**
 * Takes a USB keyboard's read buffer when it holds unread data.
 *
 * @param n  keyboard index
 * @return the 0x8C-byte buffer (its ready flag is cleared), or 0 when nothing new arrived
 */
struct sKbRead *kbReader_takeReadBuffer(int n) {
    if (kbReader_state.ents[n].ready == 1) {
        kbReader_state.ents[n].ready = 0;
        return &kbReader_state.ents[n];
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_isConnected);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* kbReader_state: the USB keyboard state. D_00525F88 (+8) is the sceUsbKbGetInfo block and D_00526010 (+0x90) the
   max-connect word handed to sceUsbKbInit; ents[] are 0x8C-byte read buffers with a ready flag at +0x88. */

/**
 * Returns whether a USB keyboard is connected (its flag at kbReader_state +0x10).
 *
 * @param keyboard  keyboard index
 * @return 1 when connected, else 0
 */
int kbReader_isConnected(int keyboard) { return kbReader_state.v[keyboard] != 0; }
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/kbreader", kbReader_updateAnyConnected);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Runs the USB keyboard reader once (kbReader_update) and returns 1 when any keyboard is connected, else 0.
 *
 * Nothing in retail calls it.
 *
 * @return 1 when a keyboard is connected
 */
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
// From peak3project's fork (github.com/peak3project/ssx3).
extern short D_004513DC[], D_0045133A[], kbReader_defaultKeyTable[];
/**
 * Returns the 2-byte key-map entry for a USB key code in the alternate layout: codes 46..53 use D_004513DC, codes
 * 135..139 D_0045133A, every other code the default map kbReader_defaultKeyTable (all indexed by the code).
 *
 * @param keyCode  USB HID key code
 * @return the key-map entry
 */
short *kbReader_getAltKeyMapEntry(unsigned int keyCode) {
    if (keyCode - 46 < 8) return &D_004513DC[keyCode];
    if (keyCode - 135 >= 5) return &kbReader_defaultKeyTable[keyCode];
    return &D_0045133A[keyCode];
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_getVirtualKey);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern short kbReader_numLockKeypadTable[], kbReader_defaultKeyTable[];
/**
 * Translates a USB key code to its virtual-key byte (byte 1 of its key-map entry).
 *
 * With Num Lock on (bit 0 of the LED word at @p flags) the keypad codes 89..99 use kbReader_numLockKeypadTable; otherwise map mode 0
 * uses the default map kbReader_defaultKeyTable and any other mode the alternate one (kbReader_getAltKeyMapEntry).
 *
 * @param out  receives the virtual-key byte
 * @param flags  the keyboard read buffer (LED word first)
 * @param mode  key-map mode
 * @param keyCode  USB HID key code
 */
void kbReader_getVirtualKey(char *out, struct sKbRead *flags, int mode, int keyCode) {
    unsigned char *mapEntry;
    unsigned int keypadIndex;
    if ((flags->led & 1) && (keypadIndex = keyCode - 89, keypadIndex < 11)) {
        mapEntry = (unsigned char *)&kbReader_numLockKeypadTable[keypadIndex];
    } else if (mode == 0) {
        mapEntry = (unsigned char *)&kbReader_defaultKeyTable[keyCode];
    } else {
        mapEntry = (unsigned char *)kbReader_getAltKeyMapEntry(keyCode);
    }
    *out = mapEntry[1];
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_getKeyChar);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Translates a USB key code to its character, stored in byte 1 of the output pair @p self.
 *
 * Keypad codes 84..99 come from kbReader_keypadCharTable (its first four are the "/", "*", "-" and "+" keys); the digit and period
 * keys (89 and up) give 0 unless Num Lock (bit 0 of @p fl[0]) is on. Other codes go through sceUsbKbCnvRawCode with
 * the layout @p kb, the modifier word @p fl[1] and the LED word; results of 0x100 or more give 0.
 *
 * @param fl  the keyboard read buffer: LED word, modifier word
 * @param kb  keyboard layout passed to sceUsbKbCnvRawCode
 * @param code  USB HID key code
 */
void kbReader_getKeyChar(unsigned char *self, int *fl, int kb, unsigned code) {
    unsigned keypadIndex = code - 84;
    if (keypadIndex < 0x10) {
        if (code < 89 || (fl[0] & 1)) self[1] = kbReader_keypadCharTable[keypadIndex];
        else self[1] = 0;
    } else {
        int converted = sceUsbKbCnvRawCode(kb, fl[1], fl[0], code & 0xFFFF);
        if (converted < 0x100) self[1] = converted;
        else self[1] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_testModifierKey);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Tests a modifier key, named by its Windows virtual-key code, in a USB keyboard modifier word.
 *
 * VK_LWIN 91 bit 0x8, VK_RWIN 92 bit 0x80, VK_SHIFT 16 and VK_LSHIFT 160 bit 0x2, VK_RSHIFT 161 bit 0x20, VK_CONTROL 17
 * bits 0x11, VK_LCONTROL 162 bit 0x1, VK_RCONTROL 163 bit 0x10, VK_MENU 18 and VK_LMENU 164 bit 0x4, VK_RMENU 165 bit
 * 0x40. Quirk: VK_SHIFT and VK_MENU only test the left key, while VK_CONTROL tests both.
 *
 * @param flags  modifier word
 * @param key  virtual-key code
 * @param out  receives the masked bits when @p key is a modifier
 * @return 1 when @p key is a modifier, else 0
 */
int kbReader_testModifierKey(unsigned flags, unsigned key, unsigned *out) {
    int ok = 1;
    unsigned modifierBits = 0;
    switch (key) {
    case kVK_LWin: modifierBits = flags & 0x8; break;
    case kVK_RControl: modifierBits = flags & 0x10; break;
    case kVK_RShift: modifierBits = flags & 0x20; break;
    case kVK_LShift:
    case kVK_Shift: modifierBits = flags & 0x2; break;
    case kVK_Menu:
    case kVK_LMenu: modifierBits = flags & 0x4; break;
    case kVK_Control: modifierBits = flags & 0x11; break;
    case kVK_RWin: modifierBits = flags & 0x80; break;
    case kVK_LControl: modifierBits = flags & 0x1; break;
    case kVK_RMenu: modifierBits = flags & 0x40; break;
    default: ok = 0; break;
    }
    if (ok) *out = modifierBits;
    return ok;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_testLockKey);
#ifdef SKIP_ASM
/**
 * Tests a lock key, named by its Windows virtual-key code, in a USB keyboard LED word: VK_NUMLOCK 144 bit 0x1,
 * VK_CAPITAL 20 bit 0x2, VK_SCROLL 145 bit 0x4.
 *
 * @param lockFlags  LED word
 * @param mode  virtual-key code
 * @param out  receives the masked bit when @p mode is a lock key
 * @return 1 when @p mode is a lock key, else 0
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int kbReader_testLockKey(int lockFlags, unsigned int mode, int *out) {
    int handled = 1;
    int lockState = 0;
    switch (mode) {
    case kVK_NumLock: lockState = lockFlags & 1; break;
    case kVK_Capital: lockState = lockFlags & 2; break;
    case kVK_Scroll: lockState = lockFlags & 4; break;
    default: handled = 0; break;
    }
    if (handled) *out = lockState;
    return handled;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_isKeyDown);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns whether a virtual key is down in a USB keyboard read buffer.
 *
 * Modifier keys are tested in the modifier word (kbReader_testModifierKey) and lock keys in the LED word (kbReader_testLockKey); any
 * other key compares the virtual-key byte of the buffer's @p idx-th key code (kbReader_getVirtualKey) with @p virtKey. The
 * keyboard reader update (cUsbKeyboard::update) asks it for VK_SHIFT (0x10).
 *
 * @param kbdState  the read buffer: LED word, modifier word, count, key codes
 * @param mapMode  key-map mode for kbReader_getVirtualKey
 * @param idx  index of the key code to test
 * @param virtKey  virtual-key code
 * @return nonzero when the key is down
 */
int kbReader_isKeyDown(struct sKbRead *kbdState, int mapMode, int idx, int virtKey) {
    int res = 0;
    char buf[8];
    int key = kbdState->keycode[idx];
    if (kbReader_testModifierKey(kbdState->mkey, virtKey, &res) == 0) {
        if (kbReader_testLockKey(kbdState->led, virtKey, &res) == 0) {
            kbReader_getVirtualKey(buf, kbdState, mapMode, key);
            if ((unsigned char)buf[0] == virtKey) res = 1;
        }
    }
    return res;
}
#endif

//100%
INCLUDE_ASM("dirtysock/kbreader", kbReader_translateKey);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Translates one key code of a USB keyboard read buffer into the static pair kbReader_translatedKey: virtual-key byte
 * (kbReader_getVirtualKey) and character (kbReader_getKeyChar).
 *
 * @param readBuf  the read buffer (key codes from +0xC)
 * @param mapMode  key-map mode / layout
 * @param keyIndex  index of the key code
 * @return kbReader_translatedKey (overwritten by the next call)
 */
char *kbReader_translateKey(struct sKbRead *readBuf, int mapMode, int keyIndex) {
    unsigned int keyCode = readBuf->keycode[keyIndex];
    kbReader_getVirtualKey(&kbReader_translatedKey, readBuf, mapMode, keyCode);
    kbReader_getKeyChar(&kbReader_translatedKey, readBuf, mapMode, keyCode);
    return &kbReader_translatedKey;
}
#endif
