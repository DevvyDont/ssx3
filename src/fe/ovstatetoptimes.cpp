#include "common.h"
#include "be/beintscore.h"
#include "ui/uiengine.h"
#include "main/gamestate.h"
#include "wscript/wscriptman.h"
#include "main/game.h"
#include "sound/ssxaudio.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "ui/uitext.h"
#include "fe/ovstateenterlodge.h"
#include "fe/ovstatetoptimes.h"
#include "fe/ovstatebigchallenge.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "ui/uimenu.h"
#include "ui/uiscreen.h"
#include "fe/ovstatemanager.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "bx/bxutil.h"
#include "fe/fereal.h"
#include "fe/ovstatepause.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"

#ifdef SKIP_ASM
struct cUIScreen;
#endif

//100%
INCLUDE_ASM("fe/ovstatetoptimes", onCreateScreen__17cOVState_TOPTIMES);
#ifdef SKIP_ASM
struct cUIText;
// PORT: bound with an int return by asm label; the unit declares it void
int cUIText_setAsciiString_i(cUIText* self, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
extern "C" int cBENewRaceInterface_getLocationName1(void* iface);
extern "C" char* getCurrentHighScore__17cBEScoreInterfacei(void* iface, int i);
extern "C" char* formatMinutesSeconds(char* s);
extern "C" void strcpy1(void* str, const unsigned short* src);
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...)
extern "C" void sprintf1_1F7958(void* dst, void* fmt, ...) __asm__("sprintf1");
extern char str_pct_S_Jam[];

static inline unsigned short* Loc1F7958(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

/**
 * Builds the top-times panel ("61toptimes" over "OV_darkblue") for the current event and fills its five rows.
 *
 * "track_xxx" names the event as the rewards overlay does. Race modes (cGameMode 0 / 5) show time, top5record
 * and helptext01, other modes points, top5scores and helptext02; ngca, xba and ps2x are shown, and both help
 * texts hidden while cOVStateManager_mMiscData is set. Rows 1-5 get name0N / with0N / time0N from the score interface (8),
 * the time formatted by formatMinutesSeconds or the points as "%d". Plays UI event 0xE.
 * getPeakChallengeEventName gets the event kind (retail's call finds it already in $a0).
 */
void cOVState_TOPTIMES::onCreateScreen()
{
    char buf[0x40];
    char line[0x40];
    unsigned short wtext[104];
    unsigned short wfmt[0x10];
    int full;
    mIsNextScreenPending = 0;
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("61toptimes"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    engine = mpEngine;
    screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    full = 1;
    cOVState::onCreateScreen();
    void* race = cBE::getBE()->getInterface(0);
    cBEScoreInterface* stats = (cBEScoreInterface*)cBE::getBE()->getInterface(8);
    int ev = cBENewRaceInterface_newRace.cGameEvent;
    int mode = cBENewRaceInterface_newRace.cGameMode;
    switch (ev) {
    case kGAMEEVENT_TIME_PEAK1 ... kGAMEEVENT_POINTS_PEAK3:
        strcpy1(wtext, getPeakChallengeEventName(ev));
        break;
    case kGAMEEVENT_RIVALPOINTS:
        strcpy3(wfmt, str_pct_S_Jam);
        sprintf1_1F7958(wtext, wfmt, cBENewRaceInterface_getLocationName1(race));
        break;
    default: {
        unsigned short* name = 0;
        switch (mode) {
        case kGAMEMODE_RACE:
        case kGAMEMODE_TIMECHALLENGE:
            name = Loc1F7958("kT_cmnRaceCaps");
            break;
        case kGAMEMODE_SLOPESTYLE:
            name = Loc1F7958("kT_cmnSlopeCaps");
            break;
        case kGAMEMODE_BIGAIR:
            name = Loc1F7958("kT_cmnBigAirCaps");
            break;
        case kGAMEMODE_HALFPIPE:
            name = Loc1F7958("kT_cmnPipeCaps");
            break;
        }
        strcpy3(wfmt, "%S - %s");
        sprintf1_1F7958(wtext, wfmt, cBENewRaceInterface_getLocationName1(race), name);
        break;
    }
    }
    ((cUIText*)mpScreen->getObjectByHashName(GetHashValue32("track_xxx")))->setUnicodeString(wtext);
    int gameMode = cBENewRaceInterface_newRace.cGameMode;
    if (gameMode == kGAMEMODE_RACE || gameMode == kGAMEMODE_TIMECHALLENGE) {
        showObjSafe("time");
        hideObjSafe("points");
        showObjSafe("top5record");
        hideObjSafe("top5scores");
        showObjSafe("helptext01");
        hideObjSafe("helptext02");
    } else {
        hideObjSafe("time");
        showObjSafe("points");
        hideObjSafe("top5record");
        showObjSafe("top5scores");
        hideObjSafe("helptext01");
        showObjSafe("helptext02");
        full = 0;
    }
    showObjSafe("ngca");
    showObjSafe("xba");
    showObjSafe("ps2x");
    if (cOVStateManager_mMiscData != 0) {
        hideObjSafe("helptext01");
        hideObjSafe("helptext02");
    }
    for (int i = 1; i < 6; i++) {
        sprintf(buf, "name0%d", i);
        cUIText* nameText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        cUIText_setAsciiString_i(nameText, (char*)stats->getCurrentHighScoreName(i - 1));
        sprintf(buf, "with0%d", i);
        cUIText* withText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        cUIText_setAsciiString_i(withText, (char*)stats->getCurrentHighScoreCharacter(i - 1));
        sprintf(buf, "time0%d", i);
        cUIText* timeText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        if (full == true) {
            sprintf(line, formatMinutesSeconds(getCurrentHighScore__17cBEScoreInterfacei(stats, i - 1)));
        } else {
            sprintf(line, "%d", getCurrentHighScore__17cBEScoreInterfacei(stats, i - 1));
        }
        timeText->setAsciiString(line);
    }
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetoptimes", onWidgetCreate__17cOVState_TOPTIMESP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline int isHashTOPTIMES(int id, char* s)
{
    return id == GetHashValue32(s);
}

/**
 * Sets up the top-times buttons: Continue (choice 0) or Return, and Save Records (choice 1).
 *
 * "continue" reads kT_CMNContinue, or kT_OVRCMNReturn while cOVStateManager_mMiscData is set; "saverecords" gets miscData 1.
 *
 * @param pWidget  the widget being created
 */
void cOVState_TOPTIMES::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* w = (cUIText*)pWidget;
    int id = w->mHashName;
    if (isHashTOPTIMES(id, "continue")) {
        if (cOVStateManager_mMiscData == 0) {
            w->setUnicodeStringByID(GetHashValue32("kT_CMNContinue"));
        } else {
            w->setUnicodeStringByID(GetHashValue32("kT_OVRCMNReturn"));
        }
        w->mMiscData = 0;
    } else if (isHashTOPTIMES(id, "saverecords")) {
        w->mMiscData = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetoptimes", onGainFocus__17cOVState_TOPTIMESP8cUIState);
#ifdef SKIP_ASM
extern char D_004A2440[];

static inline void LoadRider1F7F08(void* self, int n)
{
    char name[32];
    sprintf(name, D_004A2440, n);
    ((cOVState*)self)->triggerTextFade(name, "@TextPulseWhiteOrange");
    sprintf(name, "name0%d", n);
    ((cOVState*)self)->triggerTextFade(name, "@TextPulseWhiteOrange");
    sprintf(name, "with0%d", n);
    ((cOVState*)self)->triggerTextFade(name, "@TextPulseWhiteOrange");
    sprintf(name, "time0%d", n);
    ((cOVState*)self)->triggerTextFade(name, "@TextPulseWhiteOrange");
}

/**
 * Runs the base focus handling, then pulses the rows of the players' new top-five entries.
 *
 * For the new record rank at score interface (8) +0x18, and at +0x1C when cGamePath is 2, plays
 * "@TextPulseWhiteOrange" (cOVState::triggerTextFade) on that row's 0N, name0N, with0N and time0N texts; a
 * negative rank means no new record.
 *
 * @param pPrevState  the state that had the focus before (passed on)
 */
void cOVState_TOPTIMES::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
    cBEScoreInterface* prof = (cBEScoreInterface*)((char*)cBE::getBE()->getInterface(8));
    cBE::getBE()->getInterface(0);
    int id = prof->mNewTrackHighScoreIndex[0];
    if (id >= 0) {
        LoadRider1F7F08(this, id + 1);
    }
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        int id2 = prof->mNewTrackHighScoreIndex[1];
        if (id2 >= 0) {
            LoadRider1F7F08(this, id2 + 1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetoptimes", onWidgetMenu__17cOVState_TOPTIMESP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Picks the top-times menu's button feedback: only Cross animates and plays a sound.
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (6 Cross)
 * @return 0x101 for kONNEXT, else 0
 */
int cOVState_TOPTIMES::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetoptimes", onWidgetEvent__17cOVState_TOPTIMESP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * On Cross, passes the chosen button to the panel's virtual slot 26 (cOVState_TOPTIMES::handleNext: continue or save
 * records).
 *
 * The call passes only this object, while cOVState_TOPTIMES::handleNext takes the item as its second argument: it gets
 * @p pWidget only because the argument register still holds it, so a port must pass it explicitly.
 *
 * @param pWidget  the chosen item; ignored when null
 * @param Event  the widget event; only 5 (Cross) acts
 */
void cOVState_TOPTIMES::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (((void*)pWidget) != 0) {
        if (Event == cUIState::kONNEXT) {
            handleNext(pWidget);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatetoptimes", handleNext__17cOVState_TOPTIMESP8cUIThing);
#ifdef SKIP_ASM
/**
 * Acts on the button chosen on the top-times panel: continue, or save the records.
 *
 * Only acts once (+0xA0 still 0). The chosen item's index (@p pWidget +0x18) 0 sets +0xA0 and cOVStateManager_mStatus
 * to kOVSTATUS_GOTONEXT (continue); 1 sets +0xA0 and opens kOVSTATE_SAVEOPTIONS with cOVStateManager_triggerOverlay()
 * (save). It is virtual slot 26, called by cOVState_TOPTIMES::onWidgetEvent() on Cross.
 *
 * @param pWidget  the chosen item (On Tour: cUIThing *pWidget)
 */
void cOVState_TOPTIMES::handleNext(cUIThing* pWidget)
{
    if (mIsNextScreenPending == 0) {
        int choice = pWidget->mMiscData;
        switch (choice) {
        case 0:
            mIsNextScreenPending = 1;
            cOVStateManager_mStatus = kOVSTATUS_GOTONEXT;
            break;
        case 1:
            mIsNextScreenPending = choice;
            cOVStateManager_triggerOverlay(kOVSTATE_SAVEOPTIONS);
            break;
        }
    }
}
#endif
