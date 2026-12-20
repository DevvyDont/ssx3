// Host platform layer: plat/input, cPCPadDevice at EA's pad factory seam (see input.h; docs/port/INPUT.md).
// Never compiled by the PS2 build.
//
// The class is a thin shell: it keeps a player number and forwards to input.c, so this C++ unit calls only C
// functions (win32 gives the game's members cdecl; nothing here meets libc++).
#ifndef SKIP_ASM
#define SKIP_ASM 1
#endif
#ifndef HOST
#define HOST 1
#endif
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "input/padcache.h"
#include "input/ps2pad.h"
#include "placementnew.h"
#pragma clang diagnostic pop

#include "hostlog.h"
#include "input.h"

#include "arena.h"                 // PlatHostObjectAlloc (round N0E)

extern void* PadCache;              // the game's cPadCache (input/padcache.h)

/**
 * cPCPadDevice: one player's controller (input.h): a gamepad, the keyboard and the script merged by input.c into the
 * DualShock 2's 24 values. Two motors, like cPS2PadDevice (numActuators 2), so the game's rumble code runs as on the
 * PS2; a player without a rumbling gamepad ignores them.
 */
class cPCPadDevice : public cPadDevice {
public:
    explicit cPCPadDevice(int player);
    virtual ~cPCPadDevice();
    virtual int sampleButtons(float* values, int maxValues);
    virtual int numActuators();
    virtual void setActuator(int actuator, float level);

private:
    int mPlayer;                    ///< 0 = player 1
};

cPCPadDevice::cPCPadDevice(int player)
    : mPlayer(player)
{
}

/** Stops the motors (the PS2 device closes its port). */
cPCPadDevice::~cPCPadDevice()
{
    PlatInputSetActuator(mPlayer, 0, 0.0f);
    PlatInputSetActuator(mPlayer, 1, 0.0f);
}

/**
 * cPadCache::cacheInput, once per vblank tick: the player's 24 values, or 0 when nothing is connected for it. Round
 * C1: plat/input keeps the sample's side data by the ring line cacheInput fills (CacheWritePos, which it advances
 * after every device), so the consume (cSSXApp::preUpdate's pad_line, at CacheReadPos) finds it.
 */
int cPCPadDevice::sampleButtons(float* values, int maxValues)
{
    const cPadCache* cache = (const cPadCache*)PadCache;
    int line = -1;
    if (cache && cache->CacheWritePos < 30 && mPlayer < 4
        && values == cache->InputCache[cache->CacheWritePos][mPlayer].Buttons)
        line = (int)cache->CacheWritePos;
    return PlatInputSampleLine(mPlayer, line, values, maxValues);
}

int cPCPadDevice::numActuators()
{
    return cPadDevice::kDualShockActuators;
}

/** Motor 0 (the big one, variable speed) or 1 (the small one, on / off) at @p level (0..1). */
void cPCPadDevice::setActuator(int actuator, float level)
{
    PlatInputSetActuator(mPlayer, actuator, level);
}

/**
 * cPadDevice_construct (replaced, host/replaced_functions.txt): on the PS2 a cPS2PadDevice per controller port, at
 * most two (cMemMan_alloc(0x180, "PS2Pad", 0x4000000, 0)); here a cPCPadDevice per player, also at most two, in the
 * host heap with that block as its stand-in in the game's (round N0E: PlatHostObjectAlloc).
 *
 * @param inputPads  cPadCache::PadDevices
 * @param n          its capacity (4)
 * @return the number of devices made
 */
int cPadDevice::construct(cPadDevice** inputPads, int n)
{
    if (n > kPlatInputPlayers)
        n = kPlatInputPlayers;
    for (int i = 0; i < n; i++) {
        void* mem = PlatHostObjectAlloc(sizeof(cPCPadDevice), 0x180, "PS2Pad", 0x4000000);
        inputPads[i] = new (mem) cPCPadDevice(i);
    }
    HostLog("input", "cPadDevice_construct: %d cPCPadDevice players", n);
    return n;
}
