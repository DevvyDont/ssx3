/**
 * @file overlaystate.cpp
 * Round S9: which 2D the game has up, from its own UI state. Round S10: the back end uses only the movie state (a
 * frame during which a movie plays is 4:3, pillarboxed); the rest is logged (SSX3_FX_LOG). The 2D layout itself is
 * overlay.cpp's, the same in every state.
 *
 * In a race the game UI (SSXApp->Game->UI, a cUIEngine) keeps its overlays as cUIStates on mStateStack: the race
 * HUD (cOVStateHUD1P / 2P) and, over it, the pause menus, the results and record-time screens, the career's popups
 * (cOVStateManager's triggerOverlay / triggerPopup). cUIStateStack::render2D draws the states whose mVisible bit
 * (mAttrState bit 3) is set. A movie is up while cMoviePlayer::m_isPlaying is non-zero (startPlay increments it,
 * purge decrements it).
 */

// The game's declarations, seen as the game's host units see them (host_compile.py: -DSKIP_ASM -DHOST).
#define SKIP_ASM 1
#define HOST 1
#include "gfxdraw.h"
#include "../plat/hostlog.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "main/ssxapp.h"
#include "main/game.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "main/gamestate.h"
#pragma clang diagnostic pop

extern int cMoviePlayer_m_isPlaying;


int GfxOverlayState(int log)
{
    if (cMoviePlayer_m_isPlaying > 0)
        return kGfxOverlayStateMovie;
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!game || !game->UI)
        return kGfxOverlayStateHud;
    // The HUD rides alone only while the rider is in the gate, riding, or riding into a new section of the mountain
    // (eGFState); the pre-event screen, the finish, the results, the podium and the rest have their own 2D.
    int id = game->mCurrentStateID;
    int other = !(id == kGFSM_Gate || id == kGFSM_Riding || id == kGFSM_SectionLoad);
    // Overlays and popups (pause menus, career messages, dialogs) are pushed onto mStack; the HUD and the states
    // that live with it are explicit ones (mExplicitStack).
    cUIStateStack* stack = &game->UI->mStateStack;
    cList* lists[2] = {&stack->mStack, &stack->mExplicitStack};
    for (int l = 0; l < 2; l++) {
        cListNode* n = lists[l]->first();
        for (int guard = 0; n && !n->isSentinel() && guard < 64; guard++, n = n->mpNext) {
            cUIState* s = (cUIState*)n;
            int visible = (s->mAttrState >> 3) & 1;
            if (log)
                HostLog("gfx", "overlay state %d: list %d hash %08x attr %04x game state %d", guard, l,
                        (unsigned int)s->mHashName, (unsigned int)s->mAttrState & 0xFFFF, id);
            if (visible && l == 0)
                other = 1;
        }
    }
    if (log)
        HostLog("gfx", "overlay: game state %d -> %s", id, other ? "stretch" : "hud");
    return other ? kGfxOverlayStateOther : kGfxOverlayStateHud;
}
