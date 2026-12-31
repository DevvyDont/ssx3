// pc/net/pause.cpp: the pause menu in an online race (round N3E; docs/online/SESSION.md section 14). Host build only;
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
// Round SR1 (docs/online/MODES_ONLINE.md section 28): a solo event's menu has Restart (Return, Restart, Options, Quit;
// a host's End Match before Quit): its dialog's Yes asks the server, which restarts the event on every machine
// (pc/net/match.cpp); the game's own restart never runs online.
//
// The 2003 game's own network pause (cOVStateManager_triggerPauseMenu with bIsNetworkGame) opened kOVSTATE_PAUSE_ONLINE
// and sent a pause command to the other machines (cGameComm::sendPauseCmd, a 60 s pause time-out and a 30 s overlay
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
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#include "race.h"
#include "../classic.h"
#include "../hub/hub.h"
#include "../../host/plat/input.h"
#include "../ctm/coopmission.h"
#include "../ctm/eventvote.h"
#include "viewer.h"

extern "C" int PcNetClientRacing(void);                         // pc/net/netgame.cpp
extern "C" void PcNetClientQuit(const char* why);               // pc/net/netgame.cpp
extern "C" void PcRaceLeave(const char* why);                   // pc/net/race.cpp

extern "C" int PcRollbackResimulating(void);                    // pc/net/rollback.cpp
extern "C" int PcRollbackRequest(int aiTick);
extern "C" int PcRaceAiTick(int raceTick);                      // pc/net/race.cpp
extern "C" int cOVStateManager_pauseOverlayActive(void);
extern "C" int PcNetRequestEnd(void);                           // pc/net/netgame.cpp (round OL1a)
extern "C" int PcNetMatchIsHost(int slot);                      // pc/net/match.cpp
extern "C" int PcRaceLocalSlot(void);                           // pc/net/race.cpp
extern "C" int PcNetMatchHeats(void);                           // pc/net/match.cpp
extern "C" int PcNetMatchBetweenHeats(void);
extern "C" int PcNetPauseForceClose(const char* why);           // below
extern "C" int PcNetRequestRestart(void);                       // pc/net/netgame.cpp (round SR1)
extern "C" int PcNetMatchRestartRow(void);                      // pc/net/match.cpp (round SR1)
extern "C" void PcNetMatchRestartAsked(void);
extern "C" int PcNetRequestEventVote(int what);                 // pc/net/netgame.cpp (round COCHAL)
struct cUIText;
struct cUIThing;
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash) __asm__("getObjectByHashName__9cUIScreenUi");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
void cUIText_setAsciiString(cUIText* self, const char* str) __asm__("setAsciiString__7cUITextPCc");
int cInput_getState(void* input, int state) __asm__("cInput_getState__FPvi");
extern void* cOVStateManager_mpPDATemplate;
int GetHashValue32(const char* name) __asm__("GetHashValue32__FPc");
extern "C" void* cAudioInterface_bxAudio(void) __asm__("bxAudio__15cAudioInterface");
extern "C" void cSSXAudio_PlayPauseSound(void* audio) __asm__("PlayPauseSound__9cSSXAudio");
extern int cPauseState_StackIdx;
extern int cPauseState_Flags;
extern int cPauseState_Stack[];
extern int cPauseState_FlagsTable[];
extern char str_cOVTemplate_PauseMenu[];                        // the pause menu's state name (its UI state's hash)
extern char* gMenuItemIcons[];                                  // each option's PDA icon group ("<name>_group")
extern "C" void cOVStateManager_removePDATemplate(void);

namespace {

enum {
    kOptReturn = 1,                 ///< str_H_J's option ids (cOVTemplate_PauseMenu::onWidgetEvent)
    kOptRestart = 2,                ///< round SR1: a solo event's Restart (its dialog: kDialogRestart)
    kOptOptions = 3,
    kOptQuit = 5,
    kOptQuitOnline = 13,
    kOptTransport = 11,             ///< round K5: an online career's world segment: the game's map (MAP style 2)
    kOptRestartChal = 7,            ///< round COCHAL: the offline Big Challenge menu's Restart and Quit Challenge
    kOptQuitChal = 8,
    kOptSession = 10,               ///< round K14: the map's session points (the race's location's)
    kReleaseTicks = 60,             ///< after the menu, neutral until the pad is released (at most this long)
    kUiUp = 114,                    ///< the UI's input states (cFEInput::isUp, isDown: cInput_getState)
    kUiDown = 115,
    kMaxMoveLines = 400,
    kPauseMenuState = 2,            ///< the pause menu's pause state (cGame::update's push; cPauseState_FlagsTable[2])
    kStartButton = 0x0008,          ///< the DualShock's START (PlatInputTestPress)
    kDownButton = 0x0040,           ///< its DOWN (SSX3_PAUSE_DOWN)
    kTestPressSamples = 4,
    kTestSelectSamples = 8,         ///< round FRC: Cross and Circle (a menu's choice: SSX3_NET_PAUSE's 8)
    kAppInputs = 2,                 ///< round CF: cSSXApp::Inputs' pads (cPadDevice::construct's 2 ports)
    kDialogRestart = 0,             ///< round SR1: cOVTemplate_Dialog::kDialogRestart (the pause menu's Restart)
    kDialogRestartChal = 2,         ///< round COCHAL: its kDialogRestartChallenge, kDialogQuitChallenge
    kDialogQuitChal = 3
};

/**
 * Round PM (fork issue #45): End Match's PDA icon: Restart's U-turn arrow (rstarticon: back, here to the lobby), which
 * no online pause menu shows (Return conticon, Options opticon, Quit hexicon; an online race has no Restart). Option
 * 13 (the 2003 network game's quit) had Quit's hexagon, so the one hexagon group went to Quit's row and End Match's
 * row had none. The other unused icons (SSX3_PAUSE_ROWS=1,0,10,11,12,3,5): transporticon (arrows three ways),
 * sessionicon (an S), mapicon (peaks), messicon (an envelope), radioicon (headphones).
 */
char kEndIcon[] = "rstarticon";
char kEndIconSolo[] = "sessionicon";    ///< round SR1: End Match's beside a solo event's Restart (rstarticon is its);
                                        ///< round COCHAL: End Event's beside Restart Event, Quit Challenge's
const char kEndLabel[] = "End Match";  ///< the rows' case ("Return", "Options", "Quit")
const char kEndEvent[] = "End Event", kRestartEvent[] = "Restart Event";   ///< round COCHAL
const char kStopLabel[] = "Stop Watching";  ///< round SV1: a live spectator's Quit (back to the lobby)
const float kBackdropAlpha = 0.45f; ///< the PDA template (the full-screen MComm backdrop) over the live race
const float kMenuAlpha = 0.9f;      ///< the menu's own screens (the rows, Options)

int sNeutral;                       ///< the menu had the pad: neutral until every button is released
int sNeutralTicks;
int sOpens;                         ///< menus opened this run (logged)
int sEndRow;                        ///< round OL1a: this pause menu shows End match (the private lobby's host)
int sEndAsk;                        ///< round OL1a: End match chose: the game's Quit dialog asks it
int sTestRows;                      ///< round PM: SSX3_PAUSE_ROWS set this menu's rows (a test: option 13 labelled)
int sEventRows;                     ///< round COCHAL: this pause menu shows End Event (a co-op career event)
int sRestartRow;                    ///< round SR1: this pause menu shows Restart (a solo event)

/**
 * Round PM: SSX3_PAUSE_AT=T (a test) presses START on player 1's pad at this machine's first-run race tick T (heats
 * count on: a tick of a later heat is past the earlier heats' ticks), so the pause menu opens there: fork issue #46's
 * pause just before an event's end. Online only (the first-run ticks of PcNetPauseNeutral).
 * Round FRC: SSX3_PAUSE_KEYS=KEYS (a test, with SSX3_PAUSE_AT) then presses each key of KEYS in turn, 45 ticks apart
 * from 120 ticks after the START (the menu takes no input while it opens: a press 60 ticks after it was lost): U, D,
 * L, R (the d-pad), X (Cross), O (Circle; these two held 8 samples, as SSX3_NET_PAUSE's Cross). The host's End match
 * and its dialog's Yes (the dialog preselects No): DDXUX. B (3 ticks after the key before it) asks a rollback to the
 * tick before that key's press, as a late correction would (online): its frames are re-simulated, the press with them
 * (DDXUXB: the Yes re-simulated, the 0.8.1 crash).
 */
void PauseAtTest()
{
    static int sAt = -2, sDown, sDownAt, sKeyTick = -1;
    static const char* sKeys;
    if (sAt == -2) {
        const char* e = getenv("SSX3_PAUSE_AT");
        sAt = e && *e ? atoi(e) : -1;
        e = getenv("SSX3_PAUSE_DOWN");      // round PM: then N presses of DOWN in the menu (a row's help line)
        sDown = e && *e ? atoi(e) : 0;
        sKeys = sAt >= 0 ? getenv("SSX3_PAUSE_KEYS") : 0;
    }
    if (sDown > 0 && sAt == -1 && PcRaceTick() >= sDownAt) {
        fprintf(stderr, "[pause] SSX3_PAUSE_DOWN: DOWN at race tick %d\n", PcRaceTick());
        PlatInputTestPress(0, kDownButton, kTestPressSamples);
        sDown--;
        sDownAt = PcRaceTick() + 45;
    }
    if (sKeys && *sKeys && sAt == -1 && sDown <= 0 && PcRaceTick() >= sDownAt + (sKeyTick < 0 ? 60 : 0)) {
        static const char kKeys[] = "UDLRXO";
        static const unsigned int kButtons[] = {0x0010, 0x0040, 0x0080, 0x0020, 0x4000, 0x2000};
        const char* k = *sKeys == 'B' ? 0 : strchr(kKeys, *sKeys);
        if (k) {
            fprintf(stderr, "[pause] SSX3_PAUSE_KEYS: %c at race tick %d\n", *sKeys, PcRaceTick());
            PlatInputTestPress(0, kButtons[k - kKeys], k - kKeys >= 4 ? kTestSelectSamples : kTestPressSamples);
            sKeyTick = PcRaceTick();
        } else if (*sKeys == 'B' && sKeyTick > 0) {
            const int ai = PcRaceAiTick(sKeyTick - 1);
            fprintf(stderr, "[pause] SSX3_PAUSE_KEYS: B at race tick %d: a rollback to AI tick %d (%d)\n",
                    PcRaceTick(), ai, ai >= 0 ? PcRollbackRequest(ai) : -9);
        }
        sKeys++;
        sDownAt = PcRaceTick() + (*sKeys == 'B' ? 3 : 45);
    }
    if (sAt < 0 || PcRaceTick() < sAt)
        return;
    fprintf(stderr, "[pause] SSX3_PAUSE_AT=%d: START at race tick %d (game state %d)\n", sAt, PcRaceTick(),
            SSXApp && SSXApp->Game ? SSXApp->Game->mCurrentStateID : -1);
    sAt = -1;
    sDownAt = PcRaceTick() + 60;
    PlatInputTestPress(0, kStartButton, kTestPressSamples);
}

/**
 * Round PM: the event is over: the game flow at or past the finish line (its results, the podium, the next heat), or
 * a match between heats (the card, the next heat's load and barrier).
 */
int EventOver(int st)
{
    return st == kGFSM_Finishline || st == kGFSM_End || st == kGFSM_PostEvent || st == kGFSM_EndWait
           || st == kGFSM_Podium || st == kGFSM_NextHeat || PcNetMatchBetweenHeats();
}

/**
 * Round FRC: the pause menu is open (cOVStateManager_pauseOverlayActive), asked only while the game and its UI are
 * there: it reads SSXApp->Game->UI, and the front end's frames have no game (0.8.1: the front end's loading screen,
 * drawn while the client still counted as racing, crashed in PcNetUiFade's question).
 */
int MenuOpen()
{
    return SSXApp && SSXApp->Game && SSXApp->Game->UI && cOVStateManager_pauseOverlayActive();
}

/**
 * Round PM: SSX3_PAUSE_ROWS=a,b,... (a test, online and offline) gives the pause menu these option ids (at most 8;
 * cOVTemplate_PauseMenu's, by gMenuItemIcons: 0 transporticon, 1 conticon (Return), 2 rstarticon (Restart), 3 opticon
 * (Options), 4 radioicon (Audio), 5 hexicon (Quit), 10 sessionicon, 11 mapicon, 12 messicon, 13 the online quit):
 * their labels and PDA icons side by side (fork issue #45's choice of End Match's icon).
 * @return 1 when the test set the rows
 */
int TestRows(int* options, int* count)
{
    const char* e = getenv("SSX3_PAUSE_ROWS");
    if (!e || !*e || !options || !count)
        return 0;
    int n = 0;
    for (const char* p = e; *p && n < 8; p = strchr(p, ',') ? strchr(p, ',') + 1 : p + strlen(p)) {
        const int v = atoi(p);
        if (v >= 0 && v < 14)
            options[n++] = v;
    }
    *count = n;
    fprintf(stderr, "[pause] SSX3_PAUSE_ROWS=%s: %d rows\n", e, n);
    sTestRows = 1;
    return 1;
}

/**
 * Round PM (fork issue #45): option 13 (End Match) gets its own PDA icon. cOVTemplate_PauseMenu::onGainTransition
 * shows each row's "<icon>_group" at its row; option 13 shared Quit's hexicon with option 5, so the host's menu
 * (Return, Options, End Match, Quit) moved the one hexagon to Quit's row and End Match's row had none.
 */
void EndIcon(const int* options, int count)
{
    bool restart = false;
    for (int i = 0; i < count; i++)
        restart |= options[i] == kOptRestart;
    for (int i = 0; i < count; i++)
        if (options[i] == kOptQuitOnline)
            gMenuItemIcons[kOptQuitOnline] = restart ? kEndIconSolo : kEndIcon;
}

/**
 * Round SV1: a live spectator is the private lobby's host (the hub's lobby says so; its slot is only presented, so the
 * descriptor's host slot is not it). Its End match goes through the hub (POST /v1/lobbies/{id}/end), as the race
 * server takes no END request from a spectator.
 */
int SpectatorHost()
{
    if (!PcRaceSpectator() || !PcHubEnabled())
        return 0;
    const PcHubMember* you = PcHubLobbyYou();
    return you && you->host;
}

/** Round OL1a: the private lobby's host's own online race (End match is its pause menu's). */
int HostRacing()
{
    if (!PcNetClientRacing())
        return 0;
    return PcRaceSpectator() ? SpectatorHost() : PcNetMatchIsHost(PcRaceLocalSlot());
}

/**
 * Round N3G: SSX3_PAUSE_LOG=1 logs each frame the open pause menu reads Up or Down (a move: online and offline),
 * first-run frames only, and a line per menu; SSX3_PAUSE_HOLD=D:H (a test) holds Down on player 1's device for H pad
 * samples D frames after the menu opens, then Up as long 30 frames later (back to the first row): the d-pad gate of
 * the user's "insanely sensitive" online pause (docs/online/SESSION.md section 16).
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
    PcCtmLocalPause(1);             // round K2: a career world segment's solo pause freezes the world (pc/ctm)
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
    if (PcCtmPauseHolds() || PcCtmPromptHolds())
        return 0;                   // round K2: a career world segment's solo pause or prompt: frozen under it (pc/ctm)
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
    static char* sHexagon = gMenuItemIcons[kOptQuitChal];   // round COCHAL: Quit's too, and the PDA has one: offline
    gMenuItemIcons[kOptQuitChal] = sHexagon;                // that menu has no Quit, here Quit's row takes it
    if (TestRows(options, count)) {
        EndIcon(options, *count);
        return;
    }
    if (!PcNetClientRacing() || !options || !count)
        return;
    options[0] = kOptReturn;
    options[1] = kOptOptions;
    options[2] = kOptQuit;
    *count = 3;
    sEndAsk = 0;
    sEndRow = HostRacing();
    sEventRows = 0;
    if (PcCtmWorldOn()) {               // round K5: a career world segment: Transport on the online record (pc/ctm)
        int n = 1;
        if (PcCtmMissionRunning(PcNetViewRider())) {
            // round COCHAL: a co-op rider's Big Challenge: the offline menu's rows for one (gPauseBigChallengeMenu:
            // no Transport, no Session)
            options[n++] = kOptRestartChal;
            options[n++] = kOptOptions;
            options[n++] = kOptQuitChal;
            options[n++] = kOptQuit;
            *count = n;
            gMenuItemIcons[kOptQuitChal] = kEndIconSolo;
            return;
        }
        if (!PcCtmMissionHolds(PcNetViewRider()))
            options[n++] = kOptTransport;
        if (PcCtmSessionRow())
            options[n++] = kOptSession; // round K14: Session, as offline (pc/ctm/world.cpp's career command)
        options[n++] = kOptOptions;
        options[n++] = kOptQuit;
        *count = n;
        return;
    }
    sEventRows = PcCtmEventVoteRow(kPcCtmVoteEnd) && !PcRaceSpectator();
    if (sEventRows) {                   // round COCHAL: a co-op career event: both asked of the partner
        int k = 1;
        if (PcCtmEventVoteRow(kPcCtmVoteRestart))
            options[k++] = kOptRestart;
        options[k++] = kOptOptions;
        options[k++] = kOptQuitOnline;
        options[k++] = kOptQuit;
        *count = k;
        EndIcon(options, *count);
        return;
    }
    sRestartRow = PcNetMatchRestartRow() && !PcRaceSpectator();
    int n = 1;
    if (sRestartRow)
        options[n++] = kOptRestart;     // round SR1: a solo event: Restart, as offline (net_end_yes asks the server)
    options[n++] = kOptOptions;
    if (sEndRow)
        options[n++] = kOptQuitOnline;  // round OL1a: End match (its label: pause_menu_text), then Quit
    options[n++] = kOptQuit;
    *count = n;
    if (sEndRow)
        EndIcon(options, *count);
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
    const bool stop = PcRaceSpectator() && PcNetClientRacing();    // round SV1: a spectator's Quit: Stop Watching
    if (!(sEndRow || sEventRows || sTestRows || stop) || !screen || !options)
        return;
    char name[2] = {0, 0};
    for (int i = 0; i < count && i < 8; i++) {
        name[0] = (char)('0' + i);
        const char* label = options[i] == kOptQuitOnline ? sEventRows ? kEndEvent : kEndLabel
                            : options[i] == kOptRestart && sEventRows ? kRestartEvent
                            : options[i] == kOptQuit && stop ? kStopLabel : 0;
        cUIThing* row = label ? cUIScreen_getObjectByHashName(screen, GetHashValue32(name)) : 0;
        if (row)
            cUIText_setAsciiString((cUIText*)row, label);       // round PM (fork issue #45): was "END MATCH"
    }
}

/**
 * Round SVH: pause_menu_help (cOVTemplate_PauseMenu::onWidgetEvent, a row's focus, after the game set the row's help
 * line): online, Quit leaves for the lobby at once (pause_quit), not the title screen the game's line names, and a
 * spectator's Quit is Stop Watching; End match ends the match for everyone.
 * @param text   the help line
 * @param option the focused row's option id
 */
extern "C" void PcHook_pause_menu_help(cUIText* text, int option)
{
    if (!text || !PcNetClientRacing())
        return;
    const char* help = 0;
    if (sEventRows && (option == kOptQuitOnline || option == kOptRestart))
        help = option == kOptRestart ? "Ask your partner to restart the event." : "Ask your partner to end the event.";
    else if (option == kOptQuitOnline && sEndRow)
        help = "End the match for everyone.";
    else if (option == kOptQuit && PcCtmOn())
        help = "Save and end the session.";     // round K5: an online career segment
    else if (option == kOptQuit)
        help = "Back to the lobby.";       // a rider's Quit and a spectator's Stop Watching alike
    if (help)
        cUIText_setAsciiString(text, help);
}

/**
 * Round FRC: the Quit dialog (type 1) in a re-simulated frame is End match's while the host races: online the pause
 * menu's Quit leaves at once (pause_quit: no dialog), so its only Quit dialog is End match's. sEndAsk is this
 * process's (not in the rollback set): a first run's Yes clears it, and the dialog, which is in the set, came back
 * with a rollback to a frame before that Yes. Its re-simulated Yes then ran the game's own Quit (cGame_exit): the
 * game went to the front end behind the session's back (still racing) and the loading screen's fade asked the pause
 * menu through the game that was gone (0.8.1: a crash after the host's End match in a 3-rider Free Ride).
 */
namespace {
int EndAsked(int type)
{
    return type == 1 && (sEndAsk || (PcRollbackResimulating()
                                     && (HostRacing() || (PcNetClientRacing() && PcCtmEventVoteRow(kPcCtmVoteEnd)))));
}
} // namespace

/**
 * Round OL1a: net_end_title (cOVTemplate_Dialog::onCreateScreen, after the title's switch): the Quit dialog that
 * End match opened asks about the match instead.
 * @param title the dialog's title text
 * @param type  the dialog's type (cOVTemplate_Dialog::kDialogQuit: 1)
 */
extern "C" void PcHook_net_end_title(cUIText* title, int type)
{
    const bool event = PcNetClientRacing() && PcCtmEventVoteRow(kPcCtmVoteEnd);    // round COCHAL
    if (event && title && (type == kDialogRestart || EndAsked(type)))
        cUIText_setAsciiString(title, type == kDialogRestart ? "RESTART THE EVENT?" : "END THE EVENT?");
    else if (EndAsked(type) && title)
        cUIText_setAsciiString(title, "END THE MATCH FOR EVERYONE?");
}

/**
 * Round OL1a: net_end_yes (cOVTemplate_Dialog::onWidgetEvent, Yes): End match's Yes: the request goes to the server
 * (which ends the match for everyone at a shared tick), and the dialog closes back to the race; the game's quit is
 * not run. Round FRC: a re-simulated frame's Yes is handled as its first run's was (EndAsked), the request sent once.
 * @param type the dialog's type
 * @return 1 when handled
 */
extern "C" int PcHook_net_end_yes(int type)
{
    if (PcNetClientRacing() && PcCtmEventVoteRow(kPcCtmVoteEnd) && (type == kDialogRestart || EndAsked(type))) {
        sEndAsk = 0;                // round COCHAL: a co-op career event's: the partner is asked (first runs only)
        if (!PcRollbackResimulating())
            PcNetRequestEventVote(type == kDialogRestart ? kPcCtmVoteRestart : kPcCtmVoteEnd);
        return 1;
    }
    if (type == kDialogRestart && PcNetClientRacing()) {
        // round SR1: Restart's Yes online: the request goes to the server (first runs only; a re-simulated Yes is
        // handled the same way, so the game's own restart never runs); the restart card comes up at once
        if (!PcRollbackResimulating() && PcNetRequestRestart())
            PcNetMatchRestartAsked();
        return 1;
    }
    if ((type == kDialogRestartChal || type == kDialogQuitChal) && PcNetClientRacing() && PcCtmCoop()) {
        // round COCHAL: the co-op challenge's Restart or Quit: a command for this rider's bank (pc/ctm/coopmission.cpp)
        if (!PcRollbackResimulating())
            PcCtmMissionMenu(type == kDialogQuitChal ? kPcCtmMissionQuit : kPcCtmMissionRestart);
        return 1;
    }
    if (!EndAsked(type))
        return 0;
    sEndAsk = 0;
    if (!PcRollbackResimulating() && PcRaceSpectator()) {
        PcHubLobbyEnd();            // round SV1: a spectator host's End match: the hub ends it (the race server's ctl)
        fprintf(stderr, "[net] client: End match: the spectator host asks the hub\n");
    } else if (!PcRollbackResimulating()) {
        PcNetRequestEnd();
    }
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
    if (option == kOptQuitOnline && (sEndRow || sEventRows)) {
        sEndAsk = 1;                // round OL1a: End match: the game's yes / no dialog (net_end_title, net_end_yes)
        return 0;
    }
    const char* why = PcRaceSpectator() ? "Stop Watching from the pause menu" : "Quit from the pause menu";
    PcCtmLocalQuit();               // round K2: a career world segment: the server commits and ends (pc/ctm)
    PcNetClientQuit(why);           // (round SV1: a spectator's goodbye frees its place on the server)
    PcRaceLeave(why);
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
    static int sLogged, sLoggedEnd;
    int st = game ? game->mCurrentStateID : -1;
    if (PcClassic() || !PcRaceActive())
        return 0;
    if (EventOver(st)) {        // round PM (fork issue #46): none once the event is over (the finish, a heat's card)
        if (!sLoggedEnd && !PcRollbackResimulating()) {
            sLoggedEnd = 1;
            fprintf(stderr, "[net] pause: no menu after the event's end (race tick %d, game state %d)\n",
                    PcRaceTick(), st);
        }
        return 1;
    }
    if (!(PcRaceTick() < 0 || (st >= kGFSM_EventStart && st <= kGFSM_Gate)))
        return 0;
    if (!sLogged && !PcRollbackResimulating()) {
        sLogged = 1;
        fprintf(stderr, "[net] pause: no menu before the race's start (race tick %d, game state %d)\n", PcRaceTick(),
                st);
    }
    return 1;
}

/**
 * Round PM (fork issue #46): net_finish_unpause (cGFFinishlineState::gainFocus, first: the event's end, a heat's
 * too): a descriptor race's pause menu open at the event's end is closed first, as its Return closes it
 * (cOVTemplate_PauseMenu::onWidgetEvent): the menu's states, the PDA backdrop, the menu's pause state.
 *
 * Online the race runs on under the menu, so the event could end with it open (the user's 2-heat Big Air Jam, the
 * menu open from heat 1). The finish line's gainFocus purges the UI's normal states, the menu with them, but left the
 * menu's pause state on the pause stack and its PDA backdrop on the explicit stack: the backdrop stayed over the
 * finish (no longer faded: the menu was gone), and the next heat's restart ran with the stale pause state under the
 * race's, so the next menu's close reloaded that state's flags (0xFFFFFFDF: the simulation stops): the client
 * stopped at its next pause, the server's bot took its rider (RECONNECTING) and the match was lost. The menu and its
 * pause state are in the rollback set, so a re-simulated finish closes it alike; logged in a first run only.
 * @param game the game module (the finish line's)
 */
extern "C" void PcHook_net_finish_unpause(struct cGame* game)
{
    if (PcClassic() || !PcRaceActive() || !game)
        return;
    PcNetPauseForceClose(PcNetMatchHeats() > 1 ? "a heat's end" : "the event's end");
}

/**
 * Round OL4: pause_ctrl (cGame::activatePauseMenu, a local rider's controller id before its START is read, and the
 * pause owner it becomes): online, this machine's pad, port 0. The descriptor binds human slot 1 to port 1 (the
 * PS2's second pad); the race rebuilds that port's pad from the slot's samples for each tick (pc/net/race.cpp
 * PcRaceTickInput, which reads the local samples from port 0), but the pause check runs before the tick, on the
 * device pads, and a PC has no pad on port 1: a client in slot 1 never opened the pause menu (the user's races, slot
 * 1; their Slopestyle, slot 0). Port 0 also gives the menu the pad (the UI's pad number is the owner's).
 * Round CF: any game, a controller id outside cSSXApp::Inputs (a player record with no pad: -1) is port 0 too; the
 * PS2 read past the array there (InputPads[1]'s first word as a pointer), the host faults (the 0.7.0 results' leave,
 * whose player records were put back inside the frame: pc/net/race.cpp LeaveAsk).
 * @param ctrlId in: the slot's controller id; out: 0 in a descriptor race with a local rider (online), or outside 0..1
 */
extern "C" void PcHook_pause_ctrl(int* ctrlId)
{
    if (ctrlId && (*ctrlId < 0 || *ctrlId >= kAppInputs)) {
        static int sOut;
        if (!sOut) {
            sOut = 1;
            fprintf(stderr, "[net] pause: a local rider's controller id %d has no pad: port 0's read instead\n",
                    *ctrlId);
        }
        *ctrlId = 0;
        return;
    }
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
 * Round PM (fork issue #46): closes an open pause menu as its Return does (cOVTemplate_PauseMenu::onWidgetEvent, case
 * 1): the UI states from the top down to the menu (the menu, and an Options or End match dialog over it), the PDA
 * backdrop, and the pause stack back under the menu's pause state (its flags reloaded). Nothing when no menu is open:
 * neither the menu's state on the UI stack nor the menu's pause state on top of the pause stack with the backdrop up
 * (the finish line's purge takes the menu's UI state, not the other two).
 * @param why logged (first runs)
 * @return 1 when a menu was closed
 */
extern "C" int PcNetPauseForceClose(const char* why)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!game || !game->UI)
        return 0;
    cUIStateStack* stack = &game->UI->mStateStack;
    cUIState* menu = (cUIState*)stack->findState(GetHashValue32(str_cOVTemplate_PauseMenu));
    int top = -1;                   // the menu's pause state: the topmost kPauseMenuState
    for (int i = cPauseState_StackIdx; i > 0 && top < 0; i--)
        top = cPauseState_Stack[i] == kPauseMenuState ? i : -1;
    if (!menu && !(top > 0 && top == cPauseState_StackIdx && cOVStateManager_mpPDATemplate))
        return 0;
    int above = 0;
    if (menu) {                     // the states over the menu, then the menu (cUIStateStack::pop marks them leaving)
        for (cUIState* s = (cUIState*)stack->mStack.first(); s && s != menu && above < 16; s = (cUIState*)s->mpNext)
            above++;
        stack->pop(above + 1);
    }
    const int pda = cOVStateManager_mpPDATemplate != 0;
    cOVStateManager_removePDATemplate();
    const int was = cPauseState_StackIdx;
    if (top > 0) {
        cPauseState_StackIdx = top - 1;
        cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[cPauseState_StackIdx]];
    }
    sEndAsk = 0;
    sNeutral = 1;                   // the pad stays neutral until its buttons are released (the menu had it)
    sNeutralTicks = 0;
    if (!PcRollbackResimulating())
        fprintf(stderr, "[net] pause: %s with the pause menu open: the menu closed first (UI states %d, PDA %d, "
                "pause stack %d -> %d, flags %#x; game state %d, race tick %d)\n", why, menu ? above + 1 : 0, pda,
                was, cPauseState_StackIdx, (unsigned int)cPauseState_Flags, game->mCurrentStateID, PcRaceTick());
    return 1;
}

/**
 * The local pad of a first-run tick while online (pc/net/netgame.cpp): 1 when it must be neutral, the pause menu
 * having the pad, or the button that closed it still held (at most kReleaseTicks).
 * @param v       the device's sample (the menu reads the same pad)
 * @param n       its values
 */
extern "C" int PcNetPauseNeutral(const float* v, int n)
{
    PauseAtTest();
    if (MenuOpen() || PcCtmMissionCardOpen()) {   // round K10: a co-op Big Challenge offer's card has the pad (pc/ctm)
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
    if (!PcNetClientRacing() || !MenuOpen())
        return 1.0f;
    if (!hud)
        hud = (unsigned int)GetHashValue32("hud");
    if (hash == hud)
        return 1.0f;
    return state == cOVStateManager_mpPDATemplate ? kBackdropAlpha : kMenuAlpha;
}
