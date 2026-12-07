// pc/net/pause.cpp: the pause menu in an online race (round N3E; notes/online/SESSION.md section 14). Host build only;
// inert offline (the classic gate and split screen pause as on the PS2).
//
// Online the race is shared: a machine that stopped its simulation for the pause menu stopped sending its inputs, the
// server's bot took its slot after 0.5 s, and the client fast-forwarded on its return (SESSION.md section 8.3); a long
// pause also filled the rollback ring with paused frames, so the next late correction lay outside it and the client
// reloaded the race from tick 0 (the user's "replay at 10x speed", section 14.1). So online the pause menu opens over
// the running race: the pause state keeps the race's flags (cPauseState_Flags), the frame simulates as any other, the
// sound plays on, and the player's rider rides on with neutral input while the menu has the pad (and until the button
// that closed it is released). The menu's rows are the 2003 network game's (gOnlinePauseMenu: Return, Options, Quit;
// no Restart: it would run a race no other machine runs), and Quit leaves the race at once, as a drop: the session
// says goodbye, the server's bot takes the slot, and the game goes back to the menus (pc/net/race.cpp's leave).
//
// The 2003 game's own network pause (cOVStateManager_triggerPauseMenu with bIsNetworkGame) opened kOVSTATE_PAUSE_ONLINE
// and sent a pause command to the other machines (cGameComm_sendPauseCmd, a 60 s pause time-out and a 30 s overlay
// time-out): a shared pause. Its pause state 2 had the offline flags (cPauseState_FlagsTable[2] = 0xFFFFFFDF: the
// simulation stops). A dedicated server cannot stop the race for one of six players, so the PC's online pause stops
// nothing.
//
// Everything here runs in re-simulated frames as in their first runs: the hooks answer from the session's mode alone,
// and the menu itself (its UI state, the pause stack) is in the rollback set; the neutral input is decided on the
// first run and kept in the race's input timeline.
#define HOST 1
#include "pc_hook.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "main/game.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "race.h"
#include "../classic.h"
#include "../../host/plat/input.h"

extern "C" int PcNetClientRacing(void);                         // pc/net/netgame.cpp
extern "C" void PcNetClientQuit(const char* why);               // pc/net/netgame.cpp
extern "C" void PcRaceLeave(const char* why);                   // pc/net/race.cpp

extern "C" int PcRollbackResimulating(void);                    // pc/net/rollback.cpp
extern "C" int cOVStateManager_pauseOverlayActive(void);
extern "C" int PcNetRequestEnd(void);                           // pc/net/netgame.cpp (round OL1a)
extern "C" int PcNetMatchIsHost(int slot);                      // pc/net/match.cpp
extern "C" int PcRaceLocalSlot(void);                           // pc/net/race.cpp
struct cUIText;
struct cUIThing;
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
void cUIText_setAsciiString(cUIText* self, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
int cInput_getState(void* input, int state) __asm__("cInput_getState__FPvi");
extern void* cOVStateManager_mpPDATemplate;
int GetHashValue32(const char* name) __asm__("GetHashValue32__FPc");
extern "C" void* cAudioInterface_bxAudio(void);
extern "C" void cSSXAudio_PlayPauseSound(void* audio);
extern int cPauseState_StackIdx;
extern int cPauseState_Flags;
extern int cPauseState_Stack[];
extern int cPauseState_FlagsTable[];

namespace {

enum {
    kOptReturn = 1,                 ///< str_H_J's option ids (cOVTemplate_PauseMenu::onWidgetEvent)
    kOptOptions = 3,
    kOptQuit = 5,
    kOptQuitOnline = 13,
    kReleaseTicks = 60,             ///< after the menu, neutral until the pad is released (at most this long)
    kUiUp = 114,                    ///< the UI's input states (cFEInput::isUp, isDown: cInput_getState)
    kUiDown = 115,
    kMaxMoveLines = 400
};

const float kBackdropAlpha = 0.45f; ///< the PDA template (the full-screen MComm backdrop) over the live race
const float kMenuAlpha = 0.9f;      ///< the menu's own screens (the rows, Options)

int sNeutral;                       ///< the menu had the pad: neutral until every button is released
int sNeutralTicks;
int sOpens;                         ///< menus opened this run (logged)
int sEndRow;                        ///< round OL1a: this pause menu shows End match (the private lobby's host)
int sEndAsk;                        ///< round OL1a: End match chose: the game's Quit dialog asks it

/** Round OL1a: the private lobby's host's own online race (End match is its pause menu's). */
int HostRacing()
{
    return PcNetClientRacing() && PcNetMatchIsHost(PcRaceLocalSlot());
}

/**
 * Round N3G: SSX3_PAUSE_LOG=1 logs each frame the open pause menu reads Up or Down (a move: online and offline),
 * first-run frames only, and a line per menu; SSX3_PAUSE_HOLD=D:H (a test) holds Down on player 1's device for H pad
 * samples D frames after the menu opens, then Up as long 30 frames later (back to the first row): the d-pad gate of
 * the user's "insanely sensitive" online pause (notes/online/SESSION.md section 16).
 */
struct Moves {
    int read, log, holdAt, hold;    ///< the options (read once)
    int lastFrame;                  ///< the pad frame of the last open-menu frame (a gap: another menu)
    int frames, downs, ups, lines;
} sMoves;

/** The open menu's frame (cGame::update, the menu open): the log and the test's hold. */
void MenuFrame(struct cGame* game)
{
    Moves& m = sMoves;
    if (!m.read) {
        m.read = 1;
        m.log = getenv("SSX3_PAUSE_LOG") && atoi(getenv("SSX3_PAUSE_LOG")) > 0;
        if (!getenv("SSX3_PAUSE_HOLD") || sscanf(getenv("SSX3_PAUSE_HOLD"), "%d:%d", &m.holdAt, &m.hold) != 2)
            m.hold = 0;
        m.lastFrame = -1000;
    }
    if ((!m.log && !m.hold) || PcRollbackResimulating() || !game || !SSXApp)
        return;
    int frame = PlatInputFrame();
    if (frame == m.lastFrame)
        return;                     // onCreateScreen's call in the frame that opened it
    if (frame - m.lastFrame > 1) {
        if (m.log && m.frames)
            fprintf(stderr, "[pause] menu: %d frames, %d Down, %d Up\n", m.frames, m.downs, m.ups);
        m.frames = m.downs = m.ups = 0;
    }
    m.lastFrame = frame;
    if (m.hold && m.frames == m.holdAt)
        PlatInputTestPress(0, 0x0040, m.hold);
    if (m.hold && m.frames == m.holdAt + m.hold + 30)
        PlatInputTestPress(0, 0x0010, m.hold);
    m.frames++;
    void* in = SSXApp->Inputs[game->PauseOwner == 1 ? 1 : 0];
    int down = in && cInput_getState(in, kUiDown), up = in && cInput_getState(in, kUiUp);
    m.downs += down;
    m.ups += up;
    if (m.log && (down || up) && m.lines++ < kMaxMoveLines)
        fprintf(stderr, "[pause] menu frame %d (pad frame %d): %s\n", m.frames - 1, frame, down ? "Down" : "Up");
}

} // namespace

/**
 * pause_open (cGame::update's overlays, the pause menu just triggered and its pause state pushed): online, the race
 * runs on under the menu. The pause state keeps the flags of the state under it (the race's), the pause sound plays,
 * the sound is not paused, and the frame simulates (the site returns 1, as a frame without the menu does).
 * @param game the game module
 * @return 1 online (handled), 0 offline: the PS2's pause
 */
extern "C" int PcHook_pause_open(struct cGame* game)
{
    (void)game;
    if (!PcNetClientRacing())
        return 0;
    cPauseState_Flags = cPauseState_StackIdx > 0 ? cPauseState_FlagsTable[cPauseState_Stack[cPauseState_StackIdx - 1]]
                                                 : 0;
    cSSXAudio_PlayPauseSound(cAudioInterface_bxAudio());
    if (sOpens++ < 50)
        fprintf(stderr, "[net] pause menu %d: the race runs on under it (flags %#x)\n", sOpens,
                (unsigned int)cPauseState_Flags);
    return 1;
}

/**
 * pause_live (cGame::update, the pause menu open; cOVTemplate_PauseMenu::onCreateScreen, its sound pause): online,
 * nonzero: the frame simulates under the open menu, and the menu does not pause the sound. Round N3G: the menu's
 * moves log (SSX3_PAUSE_LOG) and its test hold (SSX3_PAUSE_HOLD), online and offline.
 * @param game the game module
 */
extern "C" int PcHook_pause_live(struct cGame* game)
{
    MenuFrame(game);
    return PcNetClientRacing();
}

/**
 * pause_menu (cOVTemplate_PauseMenu::onCreateScreen, after track_pause_menu): online, the 2003 network game's rows
 * (gOnlinePauseMenu: Return, Options, Quit), Quit as the quick play menu's (5).
 * @param options the menu's option ids (8)
 * @param count   their number
 */
extern "C" void PcHook_pause_menu(int* options, int* count)
{
    if (!PcNetClientRacing() || !options || !count)
        return;
    options[0] = kOptReturn;
    options[1] = kOptOptions;
    options[2] = kOptQuit;
    *count = 3;
    sEndAsk = 0;
    sEndRow = HostRacing();
    if (sEndRow) {
        options[2] = kOptQuitOnline;    // round OL1a: End match (its label: pause_menu_text), then Quit
        options[3] = kOptQuit;
        *count = 4;
    }
}

/**
 * Round OL1a: pause_menu_text (cOVTemplate_PauseMenu::onCreateScreen, after the rows' labels): the private lobby's
 * host's End match row (option kOptQuitOnline, which no online menu shows otherwise) is labelled.
 * @param screen  the pause screen (rows "0" .. "7")
 * @param options the rows' option ids
 * @param count   the rows
 */
extern "C" void PcHook_pause_menu_text(void* screen, int* options, int count)
{
    if (!sEndRow || !screen || !options)
        return;
    char name[2] = {0, 0};
    for (int i = 0; i < count && i < 8; i++) {
        name[0] = (char)('0' + i);
        cUIThing* row = options[i] == kOptQuitOnline ? cUIScreen_getObjectByHashName(screen, GetHashValue32(name)) : 0;
        if (row)
            cUIText_setAsciiString((cUIText*)row, "END MATCH");
    }
}

/**
 * Round OL1a: net_end_title (cOVTemplate_Dialog::onCreateScreen, after the title's switch): the Quit dialog that
 * End match opened asks about the match instead.
 * @param title the dialog's title text
 * @param type  the dialog's type (cOVTemplate_Dialog::kDialogQuit: 1)
 */
extern "C" void PcHook_net_end_title(cUIText* title, int type)
{
    if (sEndAsk && type == 1 && title)
        cUIText_setAsciiString(title, "END THE MATCH FOR EVERYONE?");
}

/**
 * Round OL1a: net_end_yes (cOVTemplate_Dialog::onWidgetEvent, Yes): End match's Yes: the request goes to the server
 * (which ends the match for everyone at a shared tick), and the dialog closes back to the race; the game's quit is
 * not run.
 * @param type the dialog's type
 * @return 1 when handled
 */
extern "C" int PcHook_net_end_yes(int type)
{
    if (!sEndAsk || type != 1)
        return 0;
    sEndAsk = 0;
    PcNetRequestEnd();
    return 1;
}

/**
 * pause_quit (cOVTemplate_PauseMenu::onWidgetEvent, Quit chosen): online, the race is left at once as a drop (the
 * session's goodbye: the server's bot takes the slot) for the menus, with no Quit dialog (the 2003 network game's
 * leave from its results did the same).
 * @param option the option chosen (5 or 13)
 * @return 1 when handled
 */
extern "C" int PcHook_pause_quit(int option)
{
    if (!PcNetClientRacing() || (option != kOptQuit && option != kOptQuitOnline))
        return 0;
    if (option == kOptQuitOnline && sEndRow) {
        sEndAsk = 1;                // round OL1a: End match: the game's yes / no dialog (net_end_title, net_end_yes)
        return 0;
    }
    PcNetClientQuit("Quit from the pause menu");
    PcRaceLeave("Quit from the pause menu");
    return 1;
}

/**
 * Round OL4: pause_hold (cGame::activatePauseMenu, first): online, no pause menu before the race's start (before the
 * barrier, the intro, the gate's countdown: kGFSM_EventStart .. kGFSM_Gate). A menu opened in the countdown stayed
 * open as the race started under it (kGFSM_Gate -> kGFSM_Riding); the start dropped the menu but left its pause
 * state on the stack, so each later menu took that state's flags (0xFFFFFFDF: the simulation stops) and the race
 * stopped under it (a loopback Race, START in the countdown).
 * @param game the game module
 * @return 1 online before the start (no menu), else 0
 */
extern "C" int PcHook_pause_hold(struct cGame* game)
{
    static int sLogged;
    int st = game ? game->mCurrentStateID : -1;
    if (PcClassic() || !PcRaceActive() || !(PcRaceTick() < 0 || (st >= kGFSM_EventStart && st <= kGFSM_Gate)))
        return 0;
    if (!sLogged && !PcRollbackResimulating()) {
        sLogged = 1;
        fprintf(stderr, "[net] pause: no menu before the race's start (race tick %d, game state %d)\n", PcRaceTick(),
                st);
    }
    return 1;
}

/**
 * Round OL4: pause_ctrl (cGame::activatePauseMenu, a local rider's controller id before its START is read, and the
 * pause owner it becomes): online, this machine's pad, port 0. The descriptor binds human slot 1 to port 1 (the
 * PS2's second pad); the race rebuilds that port's pad from the slot's samples for each tick (pc/net/race.cpp
 * PcRaceTickInput, which reads the local samples from port 0), but the pause check runs before the tick, on the
 * device pads, and a PC has no pad on port 1: a client in slot 1 never opened the pause menu (the user's races, slot
 * 1; their Slopestyle, slot 0). Port 0 also gives the menu the pad (the UI's pad number is the owner's).
 * @param ctrlId in: the slot's controller id; out: 0 in a descriptor race with a local rider (online)
 */
extern "C" void PcHook_pause_ctrl(int* ctrlId)
{
    if (ctrlId && *ctrlId != 0 && !PcClassic() && PcRaceActive() && PcRaceLocalSlot() >= 0) {
        static int sSaid;
        if (!sSaid && !PcRollbackResimulating()) {
            sSaid = 1;
            fprintf(stderr, "[net] pause: this machine's pad is port 0 (the slot's port %d)\n", *ctrlId);
        }
        *ctrlId = 0;
    }
}

/**
 * The local pad of a first-run tick while online (pc/net/netgame.cpp): 1 when it must be neutral, the pause menu
 * having the pad, or the button that closed it still held (at most kReleaseTicks).
 * @param v       the device's sample (the menu reads the same pad)
 * @param n       its values
 */
extern "C" int PcNetPauseNeutral(const float* v, int n)
{
    if (cOVStateManager_pauseOverlayActive()) {
        sNeutral = 1;
        sNeutralTicks = 0;
        return 1;
    }
    if (!sNeutral)
        return 0;
    int held = 0;
    for (int k = 0; v && k < n; k++)
        held |= v[k] > 0.2f || v[k] < -0.2f;
    if (held && ++sNeutralTicks < kReleaseTicks)
        return 1;
    sNeutral = 0;
    return 0;
}

/**
 * The fade of a UI state's draws (host/gfx/uigroups.cpp, cUIStateStack::render2D): online, while the pause menu is
 * open, the menu is drawn over the running race, which shows through: the PDA template's backdrop at kBackdropAlpha,
 * the menu's screens at kMenuAlpha; the HUD as it is. 1 offline and with no menu.
 * @param state the state about to draw
 * @param hash  its hash name
 */
extern "C" float PcNetUiFade(const void* state, unsigned int hash)
{
    static unsigned int hud;
    if (!PcNetClientRacing() || !cOVStateManager_pauseOverlayActive())
        return 1.0f;
    if (!hud)
        hud = (unsigned int)GetHashValue32("hud");
    if (hash == hud)
        return 1.0f;
    return state == cOVStateManager_mpPDATemplate ? kBackdropAlpha : kMenuAlpha;
}
