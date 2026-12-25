#include "common.h"
#include "online/privatemessage.h"
#include "util/bxps2memcard.h"
#include "be/beintoption.h"
#include "online/commchannel.h"
#include "online/onlineevent.h"
#include "online/usbkeyboard.h"
#include "seg/kbreader.h"
#include "online/connman.h"
#include "online/buddyman.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "placementnew.h"
#include "be/beintstat.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/debugfe.h"
#include "fe/fereal.h"
#include "fe/ovstate.h"
#include "sce/libusbkb.h"

#ifdef SKIP_ASM
extern "C" void* MEM_fill(void* dst, int value, int size);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif

//100%
INCLUDE_ASM("online/usbkeyboard", createInstance__12cUsbKeyboard);
#ifdef SKIP_ASM
extern "C" void* __12cUsbKeyboard(cUsbKeyboard* self);

/**
 * Creates the USB keyboard reader singleton Keyboard.
 *
 * Allocates 1124 bytes tagged "cUsbKeyboard" and runs the constructor cUsbKeyboard::cUsbKeyboard on them. initOnline
 * calls it.
 */
void cUsbKeyboard::createInstance()
{
    Keyboard = new ("cUsbKeyboard", 0x20000000, 0) cUsbKeyboard;
}
#endif

//100%
INCLUDE_ASM("online/usbkeyboard", destroyInstance__12cUsbKeyboard);
#ifdef SKIP_ASM
/**
 * Destroys the USB keyboard reader singleton Keyboard, if there is one, and clears the pointer.
 *
 * Deletes it (cUsbKeyboard's destructor, then the free).
 */
void cUsbKeyboard::destroyInstance() {
    if (Keyboard != 0) {
        delete Keyboard;
        Keyboard = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/usbkeyboard", __12cUsbKeyboard);
#ifdef SKIP_ASM
extern "C" int kbReader_init(int a0, int a1, void* name, void* cb, int a4);

/**
 * Constructs the USB keyboard reader: starts the keyboard library and clears the 8 key rings.
 *
 * Calls kbReader_init(0, 0, cUsbKeyboard::readerBuffers, usbkeyboard_setupKeyboard, 0) (cUsbKeyboard::readerBuffers
 * the library's read buffers, usbkeyboard_setupKeyboard its keyboard-connect callback) and sets the enabled word
 * (+0x460) only when it succeeds, then zeroes the 0x460 bytes of
 * rings (8 x 0x8C).
 */
cUsbKeyboard::cUsbKeyboard()
{
    mEnabled = 0;
    if (kbReader_init(0, 0, cUsbKeyboard::readerBuffers, (void*)usbkeyboard_setupKeyboard, 0) >= 0) {
        mEnabled = 1;
    }
    MEM_fill(this, 0, 1120);
}
#endif

//100%
INCLUDE_ASM("online/usbkeyboard", _$_12cUsbKeyboard);
#ifdef SKIP_ASM
/**
 * Destroys the USB keyboard reader: shuts the keyboard library down (kbReader_shutdown) when it was started.
 *
 * Clears mEnabled.
 */
cUsbKeyboard::~cUsbKeyboard()
{
    if (mEnabled != 0) {
        kbReader_shutdown();
        mEnabled = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/usbkeyboard", usbkeyboard_setupKeyboard);
#ifdef SKIP_ASM
/**
 * Sets up a newly connected USB keyboard: the connect callback cUsbKeyboard::cUsbKeyboard registers.
 *
 * Runs the library's default callback kbReader_defaultOnConnect (LED setup), then sceUsbKbSetArrangement and
 * sceUsbKbSetReadMode with @p keyboard and 0, which put that keyboard's two modes back to 0.
 *
 * @param keyboard  the keyboard number
 * @param on  the connect state kbReader passes (passed on)
 */
extern "C" void usbkeyboard_setupKeyboard(int keyboard, int on)
{
    kbReader_defaultOnConnect(keyboard, on);
    sceUsbKbSetArrangement(keyboard, 0);
    sceUsbKbSetReadMode(keyboard, 0);
}
#endif

//100%
INCLUDE_ASM("online/usbkeyboard", update__12cUsbKeyboard);
#ifdef SKIP_ASM
extern "C" unsigned char* kbReader_translateKey(sKbRead* readBuf, int mapMode, int keyIndex);

static inline int ringIdx_668E8(int w)
{
    return w % 64;
}

/**
 * Updates the USB keyboard reader: reads every connected keyboard's new keys into its 64-entry ring.
 *
 * Does nothing unless enabled (+0x460). Polls the library (kbReader_update), marks each of the 8 slots active when
 * kbReader_isConnected reports a keyboard (clearing all its flags otherwise), then for each active slot below the connect
 * count (kbReader_getMaxKeyboards) takes the ready read block (kbReader_takeReadBuffer): each key code is translated by kbReader_translateKey and,
 * when either result byte is non-zero, the pair is appended to the ring (the oldest entry is dropped once 64 are
 * waiting). Flag bit 4 is set from kbReader_isKeyDown(block, 0, 0, 0x10) and bits 1..3 from bit 0 of the block's first word.
 * cSSXApp::preUpdate calls it.
 */
void cUsbKeyboard::update()
{
    if (mEnabled == 0)
        return;
    kbReader_update();
    for (int i = 0; i < 8; i++) {
        tUsbKeyboardSlot* keyboardSlot = &mSlots[i];
        keyboardSlot->mBits.active = kbReader_isConnected(i) == 1;
        if (!keyboardSlot->mBits.active)
            keyboardSlot->mFlags = 0;
    }
    int n = kbReader_getMaxKeyboards();
    for (int j = 0; j < n; j++) {
        if (mSlots[j].mBits.active) {
            sKbRead* readBlock = (sKbRead*)kbReader_takeReadBuffer(j);
            if (readBlock != 0) {
                for (int k = 0; k < readBlock->len; k++) {
                    unsigned char* translated = kbReader_translateKey(readBlock, 0, k);
                    if (translated[0] != 0 || translated[1] != 0) {
                        int w = mSlots[j].mCount;
                        int idx = ringIdx_668E8(w);
                        int ringStart = mSlots[j].mRead;
                        if (w - ringStart >= 0x40)
                            mSlots[j].mRead = ringStart + 1;
                        mSlots[j].mKeys[idx][0] = translated[0];
                        mSlots[j].mKeys[idx][1] = translated[1];
                        mSlots[j].mCount++;
                    }
                }
                if (kbReader_isKeyDown((struct sKbRead*)readBlock, 0, 0, 0x10))
                    mSlots[j].mBits.shiftDown = 1;
                else
                    mSlots[j].mBits.shiftDown = 0;
                mSlots[j].mBits.ledBitB = readBlock->led & 1;
                mSlots[j].mBits.ledBitC = readBlock->led & 1;
                mSlots[j].mBits.ledBitA = readBlock->led & 1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/usbkeyboard", clearKeys__12cUsbKeyboardi);
#ifdef SKIP_ASM
/**
 * Empties one USB keyboard slot's key ring (count and read position set to 0), when the reader is enabled.
 *
 * @param idx  the keyboard slot, 0..7
 */
void cUsbKeyboard::clearKeys(int idx)
{
    if (mEnabled != 0) {
        mSlots[idx].mRead = 0;
        mSlots[idx].mCount = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/usbkeyboard", readKey__12cUsbKeyboardiPiT2);
#ifdef SKIP_ASM
/**
 * Takes the next key pair from a USB keyboard slot's ring.
 *
 * Both outputs start at -1 and a zero byte leaves its output at -1. Does nothing when the reader is disabled or @p ch
 * is not below the connect count (kbReader_getMaxKeyboards). cFEInput::update and cMenuSys::input call it.
 *
 * @param ch         the keyboard slot
 * @param firstOut   receives the pair's first byte, or -1
 * @param secondOut  receives the pair's second byte, or -1
 * @return true when a pair was taken, false when the ring is empty
 */
// Pops the next (a, b) pair from channel ch's 64-entry ring; zero entries leave the outputs at -1.
bool cUsbKeyboard::readKey(int ch, int* firstOut, int* secondOut)
{
    *firstOut = -1;
    *secondOut = -1;
    if (mEnabled != 0 && ch < kbReader_getMaxKeyboards()) {
        if (mSlots[ch].mRead < mSlots[ch].mCount) {
            int i = mSlots[ch].mRead;
            i %= 64;
            if (mSlots[ch].mKeys[i][0] != 0)
                *firstOut = mSlots[ch].mKeys[i][0];
            if (mSlots[ch].mKeys[i][1] != 0)
                *secondOut = mSlots[ch].mKeys[i][1];
            mSlots[ch].mRead++;
            return true;
        }
    }
    return false;
}
#endif
