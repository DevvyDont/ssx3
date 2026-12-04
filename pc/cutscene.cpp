// pc/cutscene.cpp: the cut scenes' picture (round W1; notes/port/RENDERER3D.md "W1 results"). Host build only.
//
// The game's cut scenes (the race intros, event intros and the other NIS of the cut-scene list) change the picture's
// shape: cCutSceneTransitionMan::FindTVParameters derives a cut-scene TV format from the regular one (TV format 1: a
// letterbox band 56 to 392 of the 448 lines; the projection's x times 0.75 and y times 0.63, so the 3D is 19% too
// wide for its height) and blends it in over half a second (cCutSceneTransitionMan::update, through the graphics
// manager's SetTVDisplayFormat1). The PS2 does the same; the host reproduces it exactly.
//
// The setting cutscene_letterbox: 0 keeps the cut scenes in the gameplay's picture (no bars, no squash, no blend);
// 1 is the PS2's letterbox; auto (the default) is 1 with widescreen = 0 (the PS2's 4:3 picture) and 0 otherwise. The
// host applies it (cNullGraphicsMan::applyTVFormat): with 0 it keeps the regular format in effect and reports it to
// the game too (GetTVDisplayFormat), so the HUD and the transitions that read the band agree with the picture. A pc/
// feature that changes the game's picture: `classic = 1` gives the PS2's (PcSettingOr). Read again whenever the
// settings change.
#define HOST 1
#include "classic.h"

#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"

#include <stdlib.h>
#include <string.h>

/**
 * Whether the game's cut-scene TV format (the letterbox and its squash) is shown: the setting cutscene_letterbox (1
 * with classic = 1; auto: 1 only with widescreen = 0). Read again when the settings change.
 *
 * @return 1: the PS2's letterbox in cut scenes; 0: the gameplay's picture throughout
 */
extern "C" int PcCutSceneLetterbox(void)
{
    static int sOn = -1;
    static unsigned int sGen;
    if (sOn < 0 || sGen != PlatSettingsGeneration()) {
        sGen = PlatSettingsGeneration();
        const char* v = PcSettingOr("cutscene_letterbox", "1");
        int on = strcmp(v, "auto") ? atoi(v) != 0 : strcmp(PlatSetting("widescreen"), "0") == 0;
        if (on != sOn)
            HostLog("pc", "cutscene_letterbox %s: %s", v,
                    on ? "the PS2's letterbox in cut scenes" : "cut scenes keep the gameplay's picture");
        sOn = on;
    }
    return sOn;
}
