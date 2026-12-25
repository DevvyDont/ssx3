#ifndef ONLINE_USBKEYBOARD_H
#define ONLINE_USBKEYBOARD_H

// cUsbKeyboard: the USB keyboard reader for the online front end (chat, account forms). It starts Sony's USB keyboard
// library, and once per frame (cUsbKeyboard_update, from cSSXApp::preUpdate) copies each connected keyboard's new key codes
// into a 64-entry ring per keyboard; the front end's input (cFEInput::update, cMenuSys_input) takes them one pair at a
// time (cUsbKeyboard_readKey).
// EA's source: d:/ssx/code/source/online/usbkeyboard.cpp and ../source/online/usbkeyboard.h (the July 2003 preview's
// assert strings: "!Keyboard", "(device >= 0) && (device < kMaxKeyboard)", "device >= 0", and the allocation tag
// "cUsbKeyboard"). Retail code: online/usbkeyboard 0x00266788..0x00266BA8. One instance, Keyboard:
// cUsbKeyboard_createInstance
// creates it, cUsbKeyboard_destroyInstance destroys it. No On Tour counterpart.
//
// Size 0x464: [R] cUsbKeyboard_createInstance: cMemMan_alloc(1124, "cUsbKeyboard", 0x20000000) + the constructor cUsbKeyboard::cUsbKeyboard, which
// sets mEnabled (0x460) and MEM_fill's the 0x460 bytes of slots. No vtable, no base class (the destructor _$_12cUsbKeyboard
// is called directly).
//
// A FLAT layout, like main/game.h. Evidence tags: [R] the constructor / destructor; [U] how retail code uses the field
// (src/online/usbkeyboard.cpp views sSlots_668E8 / sSlot_668E8, sEntTable / sEnt8C, sChanSet_266BA8 / sChan_266BA8).
// Names are ours (no EA member names survive); the slot count 8 is the preview's kMaxKeyboard (asserted range).

#include "layout.h"
#include "bx/memory.h"

// A slot's flag word as cUsbKeyboard_update writes it: one-bit fields (names ours, after their use).
struct tUsbKeyboardFlags {
    unsigned active : 1;            // bit 0 [U] a keyboard is connected (kbReader_isConnected(slot) == 1)
    unsigned ledBitA : 1;           // bits 1..3 [U] all three take bit 0 of the read buffer's LED word (sKbRead::led);
    unsigned ledBitB : 1;           //      the online keyboard popup (fe/fepopup) shows bit 1 as caps lock
    unsigned ledBitC : 1;
    unsigned shiftDown : 1;         // bit 4 [U] kbReader_isKeyDown(.., 0x10) (VK_SHIFT)
};

// One keyboard's key ring (0x8C bytes).
struct tUsbKeyboardSlot {
    int mCount;                     // 0x00 [U] keys written so far: cUsbKeyboard_update stores at mKeys[mCount % 64] and
                                    //      increments; cUsbKeyboard_clearKeys clears it
    int mRead;                      // 0x04 [U] keys taken: cUsbKeyboard_readKey reads mKeys[mRead % 64] while mRead < mCount;
                                    //      cUsbKeyboard_update drops the oldest (mRead + 1) once 64 are waiting
    unsigned char mKeys[64][2];     // 0x08 [U] the translated key pair (kbReader_translateKey's two result bytes)
    union {
        unsigned int mFlags;        // 0x88 [U] bit 0 a keyboard is connected (kbReader_isConnected), bits 1..3
                                    //      bit 0 of the read block's first word, bit 4 kbReader_isKeyDown(.., 0x10);
                                    //      the whole word is cleared when no keyboard is present
        tUsbKeyboardFlags mBits;    // 0x88 the same word as bit-fields (cUsbKeyboard_update sets them one by one)
    };
};

CHECK_OFFSET(tUsbKeyboardSlot, mCount, 0x00);
CHECK_OFFSET(tUsbKeyboardSlot, mRead, 0x04);
CHECK_OFFSET(tUsbKeyboardSlot, mKeys, 0x08);
CHECK_OFFSET(tUsbKeyboardSlot, mFlags, 0x88);
CHECK_OFFSET(tUsbKeyboardSlot, mBits, 0x88);
CHECK_SIZE(tUsbKeyboardFlags, 0x4);
CHECK_SIZE(tUsbKeyboardSlot, 0x8C);


struct cUsbKeyboard {
    tUsbKeyboardSlot mSlots[8];     // 0x000 [R] ctor MEM_fill 0x460 bytes; [U] indexed by keyboard number (0..7)
    int mEnabled;                   // 0x460 [R] ctor: 1 when the library started (kbReader_init >= 0), else 0;
                                    //       dtor shuts the library down and clears it; [U] every method tests it

    // Methods bound to their retail symbols by asm labels.
    void update() __asm__("cUsbKeyboard_update");
    void clearKeys(int idx) __asm__("cUsbKeyboard_clearKeys");
    bool readKey(int ch, int* firstOut, int* secondOut) __asm__("cUsbKeyboard_readKey");

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cUsbKeyboard();
    ~cUsbKeyboard();
    static void operator delete(void* p) { operator_delete((int*)p); }
    static void createInstance() __asm__("cUsbKeyboard_createInstance");
    static void destroyInstance() __asm__("cUsbKeyboard_destroyInstance");

    static char readerBuffers[] __asm__("cUsbKeyboard_readerBuffers");
};

CHECK_OFFSET(cUsbKeyboard, mSlots, 0x000);
CHECK_OFFSET(cUsbKeyboard, mEnabled, 0x460);
CHECK_SIZE(cUsbKeyboard, 0x464);

extern cUsbKeyboard* Keyboard;

extern "C" void usbkeyboard_setupKeyboard(int keyboard, int on);

#endif /* ONLINE_USBKEYBOARD_H */
