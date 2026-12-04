// pc/prompts.cpp: the button prompts (round K1; notes/port/INPUT.md "Button prompts"). Host build only.
//
// The game's PS2 button pictures (the "helpbutton_ps2" page) are redrawn for the player's controller or keyboard by
// host/gfx/prompts.cpp; this file decides which family. Setting button_prompts: auto (the device used last: a key
// press switches to the keyboard's keys, a gamepad press to that pad's family), xbox, ps4, ps5, switch, keyboard, or
// ps2 (the game's own pictures; classic = 1 gives ps2).

#include <string.h>

#include "classic.h"
#include "../host/gfx/prompts.h"
#include "../host/plat/input.h"
#include "../host/plat/settings.h"

namespace {

/** The setting's families by name (button_prompts), with the device whose face labels each shows. */
const struct {
    const char* name;
    int family;
    int device;
} kNames[] = {
    {"ps2", kGfxPromptPS2, kPlatDevicePS3}, {"xbox", kGfxPromptXbox, kPlatDeviceXbox},
    {"ps4", kGfxPromptPS4, kPlatDevicePS4}, {"ps5", kGfxPromptPS5, kPlatDevicePS5},
    {"switch", kGfxPromptSwitch, kPlatDeviceSwitch}, {"keyboard", kGfxPromptKeyboard, kPlatDeviceKeyboard}};

/** The family of input device @p device (auto). */
int DeviceFamily(int device)
{
    switch (device) {
    case kPlatDeviceKeyboard:
        return kGfxPromptKeyboard;
    case kPlatDeviceXbox:
    case kPlatDeviceGameCube:       // A / B / X / Y labels: the Xbox art, with the GameCube's own positions
        return kGfxPromptXbox;
    case kPlatDevicePS4:
        return kGfxPromptPS4;
    case kPlatDevicePS5:
        return kGfxPromptPS5;
    case kPlatDeviceSwitch:
        return kGfxPromptSwitch;
    default:                        // a DualShock 3 (the PS2's Select / Start), or no device yet
        return kGfxPromptPS2;
    }
}

} // namespace

extern "C" int PcPromptFamily(int player, int* device)
{
    static unsigned int sGeneration = ~0u;
    static int sFixed = -1;         // the setting's index in kNames, or -1: auto
    if (sGeneration != PlatSettingsGeneration()) {
        sGeneration = PlatSettingsGeneration();
        const char* v = PcSettingOr("button_prompts", "ps2");
        sFixed = -1;
        for (int i = 0; i < (int)(sizeof kNames / sizeof kNames[0]); i++)
            if (!strcmp(v, kNames[i].name))
                sFixed = i;
    }
    if (sFixed >= 0) {
        *device = kNames[sFixed].device;
        return kNames[sFixed].family;
    }
    *device = PlatInputLastDevice(player);
    return DeviceFamily(*device);
}

/**
 * Whether family ps2 shows the game's button pictures whole (round P2, notes/port/INPUT.md "Button prompts"): the
 * .LUI rects stop on the last texel's centre, so the PS2 never drew the pictures' right column and bottom row.
 * Classic keeps the PS2's cut. @return 1 to draw them whole
 */
extern "C" int PcPromptWholePictures(void)
{
    return !PcClassic();
}

/** Round K3: DeviceFamily for the Controls page (its Controller tab's icons follow its own device choice). */
extern "C" int PcPromptDeviceFamily(int device)
{
    return DeviceFamily(device);
}
