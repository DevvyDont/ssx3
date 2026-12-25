#include "common.h"
#include "input/ps2pad.h"
#include "input/padcache.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("input/padcache", init__9cPadCache);
#ifdef SKIP_ASM
/**
 * Initialises the pad cache: creates the pad devices and resets the ring buffer positions.
 *
 * Stores the count cPadDevice::construct returns for the device array (+0x2EEC, up to 4) in +0x2EE8, sets the read
 * position (+0x2EE0) to 29 and the write position (+0x2EE4) to 0. Called by cSSXApp::init.
 */
void cPadCache::init()
{
    NumPadDevices = cPadDevice::construct(&PadDevices[0], 4);
    CacheReadPos = (unsigned int)29;
    CacheWritePos = (unsigned int)0;
}
#endif

//100%
INCLUDE_ASM("input/padcache", purge__9cPadCache);
#ifdef SKIP_ASM
/**
 * Destroys every pad device of the pad cache.
 *
 * Deletes each non-null device (its virtual destructor frees it). The array entries and the count (NumPadDevices)
 * are left as they were. Called by cSSXApp::purge.
 */
void cPadCache::purge()
{
    int i;
    for (i = 0; i < NumPadDevices; i++) {
        delete PadDevices[i];
    }
}
#endif

//100%
INCLUDE_ASM("input/padcache", clearAllVibrations__9cPadCache);
#ifdef SKIP_ASM
/**
 * Stops the vibration of every pad device of the pad cache.
 *
 * Calls cPadDevice::clearAllVibrations on each device. Called by cGame::update and cGame::updateUI.
 */
void cPadCache::clearAllVibrations()
{
    int i;
    for (i = 0; i < NumPadDevices; i++) {
        PadDevices[i]->clearAllVibrations();
    }
}
#endif

//100%
INCLUDE_ASM("input/padcache", nextInput__9cPadCache);
#ifdef SKIP_ASM
/**
 * Advances the pad cache's read position to the next cached input frame, if there is one.
 *
 * Moves the read position (+0x2EE0) one step round the 30-line ring unless that would reach the write position
 * (+0x2EE4). Called once per game tick by cSSXApp::preUpdate.
 *
 * @return true when it advanced, false when no newer frame is cached
 */
bool cPadCache::nextInput()
{
    unsigned int next = (CacheReadPos + 1) % 30;
    if (next == CacheWritePos) {
        return false;
    }
    CacheReadPos = next;
    return true;
}
#endif

//100%
INCLUDE_ASM("input/padcache", cacheInput__9cPadCache);
#ifdef SKIP_ASM
/**
 * Reads every pad device into the next slot of the 30-entry input ring buffer.
 */
void cPadCache::cacheInput()
{
    int i;
    for (i = 0; i < NumPadDevices; i++) {
        cPadDevice* device = PadDevices[i];
        InputCache[CacheWritePos][i].NumButtons = device->sampleButtons(InputCache[CacheWritePos][i].Buttons, 0x18);
    }
    CacheWritePos = (CacheWritePos + 1) % 30;
}
#endif

//100%
INCLUDE_ASM("input/padcache", flush__9cPadCache);
#ifdef SKIP_ASM
/**
 * Counts the input frames cached since the last flush and moves the read position to the newest one.
 *
 * @return the number of cached frames
 */
int cPadCache::flush()
{
    int tail = (int)CacheWritePos;
    int head = (int)CacheReadPos;
    CacheReadPos = (unsigned int)((tail + 29) % 30);
    return (tail - head + 30) % 30;
}
#endif

//100%
INCLUDE_ASM("input/padcache", numButtons__C9cPadCachei);
#ifdef SKIP_ASM
/**
 * Returns how many button values a pad delivered in the pad cache's current input frame.
 *
 * Reads NumButtons of line CacheReadPos, pad @p i. Called by cSSXApp::preUpdate and
 * cPreStartScreen::update together with cPadCache_buttonValues.
 *
 * @param i  the pad index (On Tour pad)
 * @return the number of button values
 */
int cPadCache::numButtons(int i) const
{
    return InputCache[(int)CacheReadPos][i].NumButtons;
}
#endif

//100%
INCLUDE_ASM("input/padcache", cPadCache_buttonValues);
#ifdef SKIP_ASM
/**
 * Returns the button values a pad delivered in the pad cache's current input frame.
 *
 * The values (Buttons, up to 24 floats) of line CacheReadPos, pad @p i.
 *
 * @param i  the pad index (On Tour pad)
 * @return the address of the values
 */
void* cPadCache::buttonValues(int i)
{
    return InputCache[(int)CacheReadPos][i].Buttons;
}
#endif
