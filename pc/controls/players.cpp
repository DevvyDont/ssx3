// pc/controls/players.cpp: the controllers' game side (round C5; docs/port/CONTROLS.md 6.3 rules 4 and 8). Host build
// only.
//
// plat/input decides which gamepad drives which player (pc/controls/devices.h); two things it cannot see come from
// the game here:
//   - **Multi Play** (rule 4: Player 2 has a gamepad only there): entered when the main menu's Multi Play row is
//     chosen (hook main_menu_select), left when the main menu shows again without a choice (hook main_menu_online,
//     each of its frames). The front end's Multi Play screens and their events stay inside. Online (the hub, a
//     descriptor race) never passes the Multi Play row.
//   - **the layout at an event's start** (rule 8): game_start (cSSXApp::startGameLoad, before cAI::InitPlayers reads
//     cBENewPlayerInterface::getControllerMapping) sets each human's cControlMap (Default / Pro) and vibration flag
//     from the controller driving that human's pad (its port's active gamepad, else the one that drove it last), so
//     the layout is held for the event. A controller seen for the first time takes the game's own rows (its save)
//     once (PlatInputControllerAdopt: the migration). Round C6: the keyboard is a controller here too: when it plays
//     that port and was used there last (or no gamepad ever did), its layout (controllers.ini [keyboard] layout;
//     not set yet: the game's row, kept from then on); it has no vibration. Not in a descriptor race (online: the layout is the race
//     descriptor's; a change there would desync) nor with classic = 1 (the game's rows as the PS2 screen set them).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "fe/festatemainmenu.h"
#include "ui/uithing.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"
#include "../classic.h"
#include "../net/race.h"
#include "players.h"

namespace {

/** The main menu row's mMiscData for Multi Play (cFEStateMainMenu::onWidgetEvent's case 22). */
const int kMultiPlayRow = 22;

cBENewPlayerInterface* Players()
{
    return (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
}

} // namespace

extern "C" void PcControlsMainMenu(struct cFEStateMainMenu* state)
{
    if (state && !state->mGoToNextState)
        PlatInputSetMultiPlay(0);
}

extern "C" void PcControlsMainMenuSelect(struct cFEStateMainMenu* state, struct cUIThing* widget)
{
    (void)state;
    if (widget)
        PlatInputSetMultiPlay(widget->mMiscData == kMultiPlayRow);
}

extern "C" void PcControlsGameStart(void)
{
    if (PcClassic() || PcRaceActive())
        return;
    cBENewPlayerInterface* players = Players();
    int humans = cBENewRaceInterface_newRace.iNumberHumans;
    for (int i = 0; players && i < humans && i < kPlatInputPlayers; i++) {
        int port = players->getRiderCtrlID(i);
        if (port < 0 || port >= kPlatInputPlayers)
            port = i;
        int layout = players->getControllerMapping(i) != 0, vibration = players->getUseDualShock(i) != 0;
        PlatInputControllerAdopt(port, layout, vibration);
        char id[112], value[16];
        bool pad = PlatInputPlayerController(port, id, sizeof id);
        if (PlatInputKeyboardPlayer() == port && (!pad || PlatInputLastDevice(port) == kPlatDeviceKeyboard)) {
            int wantLayout = PlatInputKeyboardLayout();     // round C6: the keyboard drives it (or alone on it)
            if (wantLayout < 0)                             // not set yet: the game's row, kept from now on
                PlatInputSetKeyboardLayout(wantLayout = layout);
            if (wantLayout != layout)
                players->setControllerMapping(i, wantLayout);
            HostLog("input", "event start: human %d (pad %d) plays the keyboard: layout %s%s", i + 1, port + 1,
                    wantLayout ? "Pro" : "Default", wantLayout != layout ? " (set from the keyboard)" : "");
            continue;
        }
        if (!pad)
            continue;
        int wantLayout = PlatInputControllerGet(id, "layout", value, sizeof value) && !strcmp(value, "pro");
        int wantVibration = !PlatInputControllerGet(id, "vibration", value, sizeof value) || atoi(value) > 0;
        if (wantLayout != layout)
            players->setControllerMapping(i, wantLayout);
        if (wantVibration != vibration)
            players->setUseDualShock(i, wantVibration);
        HostLog("input", "event start: human %d (pad %d) plays \"%s\": layout %s, vibration %s%s", i + 1, port + 1, id,
                wantLayout ? "Pro" : "Default", wantVibration ? "on" : "off",
                wantLayout != layout || wantVibration != vibration ? " (set from the controller)" : "");
    }
}
