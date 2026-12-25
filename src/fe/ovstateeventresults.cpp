#include "common.h"
#include "fe/festateonlineagreement.h"
#include "ui/uithing.h"
#include "ui/uimenu.h"
#include "ui/uistate.h"
#include "main/gamemode.h"
#include "util/locale.h"
#include "be/beintreward.h"
#include "be/beintscore.h"
#include "fe/ovstate.h"
#include "sound/ssxaudio.h"
#include "bx/appman.h"
#include "fe/ovstateeventresults.h"
#include "fe/fesound.h"
#include "fe/festateselectmp.h"
#include "fe/festatestats.h"
#include "fe/festateaudiooptions.h"
#include "fe/festatetrophyroom.h"
#include "fe/festatenethelppopup.h"
#include "pc_hook.h"
#include "fe/festatevideoplayer.h"
#include "fe/festatebigradio.h"
#include "fe/festatecharequip.h"
#include "ui/uiinput.h"
#include "ui/uitextscroll.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uiscreen.h"
#include "fe/festaterewardsroom.h"
#include "fe/festatepeakroom.h"
#include "fe/festatempcircuit.h"
#include "fe/fepopupvideocalibration.h"
#include "fe/fepopupselectmultiplayermode.h"
#include "fe/fepopupscreenpos.h"
#include "fe/festateruleselect.h"
#include "fe/festateriderbio.h"
#include "fe/festatepreviewreward.h"
#include "fe/festatemountainroom.h"
#include "fe/festaterewards.h"
#include "fe/festatelogin.h"
#include "fe/festaterelogin.h"
#include "fe/festatenetcreateroompopup.h"
#include "fe/festateauthdnas.h"
#include "fe/festatenetquickmessages.h"
#include "fe/festatenetquickplaypopup.h"
#include "fe/festateonlinecharacterselect.h"
#include "fe/festatecreateduplicate.h"
#include "fe/festatenetchallenge.h"
#include "fe/festatenetaccount.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/messagecenter.h"
#include "fe/festatenetmessenger.h"
#include "fe/festatechatroom.h"
#include "fe/festatereadmessagepopup.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "online/gamecomm.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "input/ps2pad.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "be/be.h"
#include "be/beintcharacter.h"
#include "be/beintplayer.h"
#include "replay/replay.h"
#include "be/beintoption.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "fe/ovstatehud.h"
#include "fe/ovstatemanager.h"
#include "fe/ovstatemap.h"
#include "fe/ovstatepause.h"
#include "libc.h"
#include "seg/libgcc.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"
#include "ui/uitext.h"

#ifdef SKIP_ASM
struct cUIScreen;
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);
struct cUIText;
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__23cOVState_HEAT_STANDINGS);
#ifdef SKIP_ASM
extern void* cBENewRaceInterface_getLocationName1_5B80(void* iface) __asm__("cBENewRaceInterface_getLocationName1");
extern void sprintf2_5B80(unsigned short* dst, const unsigned short* fmt, ...) __asm__("sprintf2");
extern unsigned short str_pct_s_pct_s_k_5B80[] __asm__("str_pct_s_pct_s_k");




/**
 * Builds the freestyle heat standings overlay (overlay 10, vtable cOVState_HEAT_STANDINGS_vtbl, entry 4 onCreateScreen).
 *
 * Adds the "42freestyle_standings" screen (kept at +0x40) over "OV_darkblue", runs cOVState::onCreateScreen and fills
 * it: "track_event" reads "<location> - <Slope|Big Air|Pipe>" by the new race's cGameMode; the title is
 * kT_OVRCMNQFHeat1Stand (hiding "total") or kT_OVRCMNQFHeat2Stand by the game mode manager's heat; "heat1" reads
 * kT_OVRCMNScoreColon off the career path. Each standing row (cGameModeMan::iCharRank order) gets the rider's name
 * (cBECharacterInterface::getShortNameByCharacter), run 1 and run 2 scores and the total (cGameModeMan::getHeatScore)
 * or DNF for a human rider who gave up (cGameModeMan::bGiveUp); the player's help_current0N marker shows in heat 1
 * (kT_CMNHELPEarnedEnoughPoints in a final qualifying round), help_advance or help_sorry in heat 2, and the five
 * overlayOpt buttons take their option ids from
 * {1, 5, 6, 7, 8} (retail's constant D_0046E488; names cOVState::overlayOptionTextIDs, kT_OVRCMNFinalRound for a final
 * round), stored in their mMiscData.
 */
void cOVState_HEAT_STANDINGS::onCreateScreen()
{
    unsigned short title[0x38];
    unsigned short line[104];
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("42freestyle_standings"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    engine = mpEngine;
    screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    // PC: online, between a match's heats: the career's heat standings with the match's (pc/net/match.cpp)
    if (PC_HOOK_HANDLED(net_heat_standings, this))
        return;
    void* iface0 = cBE::getBE()->getInterface(0);
    cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBECharacterInterface* iface2 = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
    signed char event = cBENewRaceInterface_newRace.cGameMode;
    cGameModeMan* info = SSXApp->GameModeMan;
    int kind = info->iHeatNum;
    cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("track_event"));
    strcpy3(title, (char*)cBENewRaceInterface_getLocationName1_5B80(iface0));
    unsigned short* fmt = 0;
    switch (event) {
    case 1: {
        cFELocale* object = SSXApp->FELocale;
        fmt = object->getStringByHash(GetHashValue32("kT_cmnSlopeCaps"));
        break;
    }
    case 2: {
        cFELocale* object = SSXApp->FELocale;
        fmt = object->getStringByHash(GetHashValue32("kT_cmnBigAirCaps"));
        break;
    }
    case 3: {
        cFELocale* object = SSXApp->FELocale;
        fmt = object->getStringByHash(GetHashValue32("kT_cmnPipeCaps"));
        break;
    }
    }
    sprintf2_5B80(line, str_pct_s_pct_s_k_5B80, title, fmt);
    uiText->setUnicodeString(line);
    uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title"));
    switch (kind) {
    case 1:
        uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQFHeat1Stand"));
        hideObjSafe("total");
        break;
    case 2:
        uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQFHeat2Stand"));
        break;
    }
    uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("heat1"));
    if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_WORLDCIRCUIT) {
        uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNScoreColon"));
    }
    int flag = 0;
    if (kind == 1 && info->iNextHeat == 3) {
        flag = 1;
    }
    int pl0 = iface1->getHumanRider(false);
    int pl1;
    int any = 0;
    pl1 = iface1->getHumanRider(true);
    int last;
    {
        char name[32];
        char num[16];
        char num2[32];
        int i;
        for (i = 1; i < info->iNumberAI + 2; i++) {
            int idx = cGameModeMan::iCharRank[i - 1];
            sprintf(name, "rider_%d", i);
            int hl = 0;
            uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            if (i - 1 == cGameModeMan::iRanking[pl0]) {
                if (cGameModeMan::bGiveUp[pl0]) hl = 1; else hl = 0;
            } else if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER
                && i - 1 == cGameModeMan::iRanking[pl1]) {
                if (cGameModeMan::bGiveUp[pl1]) hl = 1; else hl = 0;
            }
            uiText->setAsciiString((char*)iface2->getShortNameByCharacter(info->iCharacters[idx],
                                                                          info->iCheatCharacters[idx]));
            sprintf(name, "run_1.%d", i);
            uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            if (hl && kind == 1) {
                uiText->setAsciiString("DNF");
                any = 1;
            } else {
                sprintf(num, "%d", info->getHeatScore(idx, 0));
                uiText->setAsciiString(num);
            }
            sprintf(name, "run_2.%d", i);
            uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            sprintf(name, "total_%d", i);
            cUIText* totalText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            if (kind == 2 || flag) {
                if (hl) {
                    uiText->setAsciiString("DNF");
                    any = 1;
                    totalText->setVisible(0);
                } else {
                    sprintf(num, "%d", info->getHeatScore(idx, 1));
                    uiText->setAsciiString(num);
                    int total = info->getHeatScore(idx, 0) + info->getHeatScore(idx, 1);
                    sprintf(num2, "%d", total);
                    totalText->setAsciiString(num2);
                    if (i - 1 == cGameModeMan::iRanking[pl0] && flag) {
                        uiText->setAsciiString("- - -");
                    }
                }
            } else {
                uiText->setAsciiString("- - -");
                totalText->setVisible(0);
            }
        }
        last = -1;
        int k;
        for (k = 1; k < 7; k++) {
            sprintf(name, "help_current0%d", k);
            int playerPlace = cGameModeMan::iRanking[iface1->getHumanRider(false)];
            int placeMarker = playerPlace < 6 ? playerPlace : 5;
            if (kind == 1 && placeMarker + 1 == k && !any) {
                last = k;
                showObjSafe(name);
            } else {
                hideObjSafe(name);
            }
        }
        if (flag) {
            sprintf(name, "help_current0%d", last);
            cUIText* object = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            object->setUnicodeStringByID(GetHashValue32("kT_CMNHELPEarnedEnoughPoints"));
        }
    }
    {
        int ids[5] = {1, 5, 6, 7, 8};
        char name[32];
        int i;
        hideObjSafe("help_advance");
        hideObjSafe("help_sorry");
        if (any) {
            ids[0] = 2;
        } else if (kind == 2) {
            if (cGameModeMan::iRanking[iface1->getHumanRider(false)] < 3) {
                showObjSafe("help_advance");
            } else {
                showObjSafe("help_sorry");
                ids[0] = kind;
            }
        }
        for (i = 0; i < 5; i++) {
            sprintf(name, "overlayOpt%d", i);
            cUIThing* object = mpScreen->getObjectByHashName(GetHashValue32(name));
            if (object != 0) {
                if (i < 5) {
                    ((cUIText*)object)->setUnicodeStringByID(GetHashValue32(cOVState::overlayOptionTextIDs[ids[i]]));
                    if (i == 0 && ids[0] == 1 && info->iNextHeat == 3) {
                        ((cUIText*)object)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNFinalRound"));
                    }
                    object->mMiscData = ids[i];
                } else {
                    object->setVisible(0);
                    object->setStatic(1);
                }
            }
        }
    }
}
#endif


//100%
INCLUDE_ASM("fe/ovstateeventresults", onUpdate__23cOVState_HEAT_STANDINGS);
#ifdef SKIP_ASM
/**
 * Updates the freestyle standings overlay: runs cOVState::onUpdate (vtable entry 12).
 */
void cOVState_HEAT_STANDINGS::onUpdate()
{
    cOVState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onGainFocus__23cOVState_HEAT_STANDINGSP8cUIState);
#ifdef SKIP_ASM
// cUIState::onGainFocus returns nothing (ends in a void vcall); the unit's later void* declaration is a guess.
void cUIState_onGainFocus_v(void* self) __asm__("onGainFocus__8cUIStateP8cUIState");

/**
 * Pulses the player's standings row when the freestyle standings overlay gains focus (vtable entry 6, onGainFocus).
 *
 * Runs cUIState::onGainFocus, fades the human rider's "rider_%d" row and the "run_%d_%d" entry (heat from the game mode
 * manager's first word) with "@TextPulseWhiteOrange" (cOVState::triggerTextFade; place capped at 6) and plays menu
 * sound 0xE.
 */
void cOVState_HEAT_STANDINGS::onGainFocus(cUIState*)
{
    char buf[32];
    cUIState_onGainFocus_v(this);
    // PC: online, between a match's heats: the match's standings, the local rider's row (pc/net/match.cpp)
    if (PC_HOOK_HANDLED(net_heat_standings_focus, this))
        return;
    int* heatData = (int*)SSXApp->GameModeMan;
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    int x = *heatData;
    int n = cGameModeMan::iRanking[iface->getHumanRider(false)] + 1;
    if (n >= 7) {
        n = 6;
    }
    sprintf(buf, "rider_%d", n);
    triggerTextFade(buf, "@TextPulseWhiteOrange");
    sprintf(buf, "run_%d.%d", x, n);
    triggerTextFade(buf, "@TextPulseWhiteOrange");
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onInputBegin__23cOVState_HEAT_STANDINGSP8cUIInput);
#ifdef SKIP_ASM
/**
 * Notes the input's pad in the replay while the standings menu has its third button highlighted (vtable entry 8).
 *
 * When the screen's "overlayMenu" has row 2 selected (+0x95; Replay in the default option list) passes the input's byte
 * +0x4 to the replay (cReplay::setReplayPadNum).
 *
 * @param input  the input
 * @return 0
 */
bool cOVState_HEAT_STANDINGS::onInputBegin(cUIInput* input)
{
    cUIMenu* obj = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("overlayMenu"));
    if (obj != 0) {
        if (obj->mScrollItemCurrent == 2) {
            SSXApp->Game->Replay->setReplayPadNum(input->mPadNum);
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetMenu__23cOVState_HEAT_STANDINGSP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the freestyle standings menu's events (vtable entry 20, onWidgetMenu): 257 for kONNEXT, else 0.
 *
 * @param widget  the menu
 * @param event   the menu event
 * @return 257 or 0
 */
int cOVState_HEAT_STANDINGS::onWidgetMenu(cUIMenu* widget, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__23cOVState_HEAT_STANDINGSP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Passes the chosen option of the freestyle standings overlay to the overlay manager (vtable entry 19, onWidgetEvent).
 *
 * On kONNEXT sets cOVStateManager_mStatus to 1 and cOVStateManager_mMiscData to the widget's option id (mMiscData),
 * which cOVStateManager_gotoNextOverlay then acts on.
 *
 * @param popup  the widget
 * @param event  the widget event
 */
void cOVState_HEAT_STANDINGS::onWidgetEvent(cUIThing* popup, unsigned int event)
{
    if (popup != 0 && event == cUIState::kONNEXT) {
        int popupId = popup->mMiscData;
        cOVStateManager_mStatus = 1;
        cOVStateManager_mMiscData = popupId;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__24cOVState_FINAL_STANDINGS);
#ifdef SKIP_ASM
/**
 * Creates the final standings overlay's screens (overlay 11, vtable cOVState_FINAL_STANDINGS_vtbl, entry 4 onCreateScreen).
 *
 * Adds "43final_standings" (kept at +0x40) over "OV_darkblue", runs cOVState::onCreateScreen and sets +0x9C so the next
 * onGainTransition fills the screen.
 */
void cOVState_FINAL_STANDINGS::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("43final_standings"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    engine = mpEngine;
    screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    doInit = 1;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onGainTransition__24cOVState_FINAL_STANDINGSb);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Declarations shared by the functions of this unit.
struct cUIText;

















extern "C" void sprintf2(void* dst, const char* fmt, ...);
extern "C" const char* cBENewRaceInterface_getLocationName1(void* iface);
extern char str_pct_s_Jam_b[];

// The localised string for @p name (FELocale's getStringByHash).
static inline unsigned short* Loc1E6718(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

/**
 * Fills the final standings overlay on its first transition (vtable entry 7, onGainTransition).
 *
 * Runs only while +0x9C is set, which it clears. Sets "track_event" to "<location> - <Race|Slope|Big Air|Pipe>" ("%s -
 * Jam" for game mode 6), the title by game path and mode (multiplayer, quick play, qualifier / semi-final / final
 * results, rival challenge, final results), the Time or Score column, then up to six rider rows (two for rival
 * challenges and two-player games, the AI's rider count for races) with names and times, scores or DNF; the help text
 * (won / lost challenge, go to the semi-final, sorry, platinum / gold / silver / bronze, or the two-player winner line
 * kT_OVRCMNCongratP1); the medal icons (platinum instead of gold when cOVState::platinumMedalFlag is set) and the
 * option buttons from D_0046E648, or only option 8 in a network game. Raises "screenData" (y = 200) in two-player and
 * challenge games.
 *
 * @return 0 (the transition is not finished)
 */
bool cOVState_FINAL_STANDINGS::onGainTransition(bool)
{
    if (doInit != 0) {
        doInit = 0;
        void* player = cBE::getBE()->getInterface(1);
        void* iface0 = cBE::getBE()->getInterface(0);
        void* net = cBE::getBE()->getInterface(2);
        cGameModeMan* raceSetup = SSXApp->GameModeMan;
        int mode = raceSetup->iHeatNum;
        int track = cBENewRaceInterface_newRace.cGameMode;
        int players = cBENewRaceInterface_newRace.cGamePath;
        if ((track != 0 && players == 2) || (track == 5 || track == 6)) {
            cUIThing* dataPanel = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("screenData"));
            dataPanel->setVisible(1);
            t3Vector pos = dataPanel->mPosition;
            t3Vector raisedPos;
            raisedPos.x = pos.x;
            raisedPos.y = 200.0f;
            raisedPos.z = pos.z;
            dataPanel->mPosition = raisedPos;
        }
        cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("track_event"));
        unsigned short name[0x38];
        strcpy3(name, (char*)cBENewRaceInterface_getLocationName1(iface0));
        unsigned short* str = 0;
        switch (cBENewRaceInterface_newRace.cGameMode) {
        case 0:
        case 5:
            str = Loc1E6718("kT_cmnRaceCaps");
            break;
        case 1:
            str = Loc1E6718("kT_cmnSlopeCaps");
            break;
        case 2:
            str = Loc1E6718("kT_cmnBigAirCaps");
            break;
        case 3:
            str = Loc1E6718("kT_cmnPipeCaps");
            break;
        }
        unsigned short title[104];
        // titleFmt ("%s - %s") is a variable: the target loads its %hi before the track test, which a literal
        // argument (loaded in the else arm only) does not.
        char* titleFmt = "%s - %s";
        if (track == 6) {
            sprintf2(title, str_pct_s_Jam_b, name);
        } else {
            sprintf2(title, titleFmt, name, str);
        }
        uiText->setUnicodeString(title);
        uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title"));
        if (players == 2) {
            uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNMultiPlayResults"));
        } else if (players == 1) {
            uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQuickPlayResults"));
        } else if (track == 0) {
            switch (mode) {
            case 1:
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRQualifierResults"));
                break;
            case 2:
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRSemiFinalResults"));
                break;
            case 3:
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRFinalResults"));
                break;
            }
        } else if (track == 5 || track == 6) {
            uiText->setUnicodeStringByID(GetHashValue32("kT_TITLERivalChallenge"));
        } else {
            uiText->setUnicodeStringByID(GetHashValue32("kT_OVRFinalResults"));
        }
        uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("finalScoreTime"));
        if (track == 0 || track == 5) {
            uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNTime"));
        } else {
            uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNScore"));
        }
        int count = 6;
        if (track == 5 || track == 6) {
            count = 2;
        } else if (track == 0) {
            count = SSXApp->Game->AI->NumberOfRidersAllocated;
        } else if (players == 2) {
            count = 2;
        }
        PC_HOOK(freestyle_results, &count); // PC: a solo Freestyle lists its rider alone (pc/tracks/freestyle.cpp)
        PC_HOOK(net_results_rows, &count); // PC: an online match's standings over its heats (pc/net/match.cpp)
        int pl0 = ((cBENewPlayerInterface*)player)->getHumanRider(false);
        int pl1;
        int done = 0;
        pl1 = ((cBENewPlayerInterface*)player)->getHumanRider(true);
        char buf[48];
        char text[0x70];
        for (int i = 0; i < 6; i++) {
            int idx = cGameModeMan::iCharRank[i];
            if (i < count) {
                sprintf(buf, "rider%d", i + 1);
                int finished = 0;
                uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
                if (i == cGameModeMan::iRanking[pl0]) {
                    if (cGameModeMan::bDidNotFinish[pl0] != 0) {
                        finished = 1;
                    }
                } else if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER
                    && i == cGameModeMan::iRanking[pl1]) {
                    if (cGameModeMan::bDidNotFinish[pl1] != 0) {
                        finished = 1;
                    }
                }
                if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER
                    && i == cGameModeMan::iRanking[pl0]) {
                    uiText->setAsciiString(((cBENewPlayerInterface*)player)->getRiderName(pl0));
                } else if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER
                    && i == cGameModeMan::iRanking[pl1]) {
                    uiText->setAsciiString(((cBENewPlayerInterface*)player)->getRiderName(pl1));
                } else {
                    int rider = raceSetup->iCharacters[idx];
                    int outfit = raceSetup->iCheatCharacters[idx];
                    uiText->setAsciiString(
                            (char*)((cBECharacterInterface*)net)->getShortNameByCharacter(rider, outfit));
                }
                PC_HOOK(net_results_name, uiText, idx); // PC: an online race's humans by their names (pc/net/race.cpp)
                sprintf(buf, "timePoints%d", i + 1);
                uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
                if (finished) {
                    uiText->setAsciiString("DNF");
                    done = 1;
                } else if (track == 0 || track == 5) {
                    uiText->setAsciiString(
                        formatMinutesSeconds(fptoui(cGameModeMan::uiFinalScores[idx] * (1.0f / 60.0f))));
                } else {
                    unsigned int time = cGameModeMan::uiFinalScores[idx];
                    sprintf(text, "%d", time);
                    uiText->setAsciiString(text);
                }
            } else {
                sprintf(buf, "rider%d", i + 1);
                hideObjSafe(buf);
                sprintf(buf, "timePoints%d", i + 1);
                hideObjSafe(buf);
                sprintf(buf, "rank%d", i + 1);
                hideObjSafe(buf);
            }
        }
        int ids[5] = {2, 5, 6, 7, 8};
        int same = 0;
        if (players == 2 && track != 0 && track != 5) {
            same = cGameModeMan::uiFinalScores[pl0] == cGameModeMan::uiFinalScores[pl1];
        }
        uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext"));
        if (players != 2) {
            if (track == 5 || track == 6) {
                if (cGameModeMan::iRanking[pl0] == 0) {
                    uiText->setUnicodeStringByID(GetHashValue32("kT_HELPCongratWonChal"));
                } else {
                    uiText->setUnicodeStringByID(GetHashValue32("kT_OVRHELPSorryLose"));
                }
            } else if (track == 0 && mode < 3) {
                if (cGameModeMan::iRanking[pl0] < 3) {
                    ids[0] = 1;
                    if (mode == 1) {
                        uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCongratGoToSemi"));
                    } else {
                        uiText->setUnicodeStringByID(GetHashValue32("kT_OVRRaceObjectives7"));
                    }
                } else if (mode == 1) {
                    uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNSorryGetThirdSemi"));
                } else {
                    uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCMNSorryGetThird"));
                }
            } else if (cOVState::platinumMedalFlag != 0) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCongratulationsPlatinum"));
            } else if (cGameModeMan::iRanking[pl0] == 0) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCongratulationsGold"));
            } else if (cGameModeMan::iRanking[pl0] == 1) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCongratulationsSilver"));
            } else if (cGameModeMan::iRanking[pl0] == 2) {
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRCongratulationsBronze"));
            } else {
                uiText->setUnicodeStringByID(GetHashValue32("kT_OVRHELPSorryLose"));
            }
            if (players == 1) {
                ids[0] = 3;
            }
        } else {
            ids[0] = 3;
            if (SSXApp->Game->AI->NumberOfRidersAllocated != players || same) {
                ((cUIThing*)uiText)->setVisible(0);
            } else {
                if (cGameModeMan::iRanking[pl0] < cGameModeMan::iRanking[pl1]) {
                    strcpy3((unsigned short*)text, ((cBENewPlayerInterface*)player)->getRiderName(pl0));
                } else {
                    strcpy3((unsigned short*)text, ((cBENewPlayerInterface*)player)->getRiderName(pl1));
                }
                unsigned short msg[200];
                unsigned short* msgFmt = Loc1E6718("kT_OVRCMNCongratP1");
                sprintf1(msg, msgFmt, (unsigned short*)text);
                uiText->setUnicodeStringWrap(msg);
            }
        }
        if (done && players != 2 && players != 1) {
            ids[0] = 2;
        }
        int show2 = 0;
        hideObjSafe("gold");
        hideObjSafe("silver");
        hideObjSafe("bronze");
        int show1 = 1;
        if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_MULTIPLAYER && (track == 5 || track == 6)
            && cGameModeMan::iRanking[pl0] != 0) {
            show1 = 0;
        }
        if (pl1 != -1 && cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
            show2 = 1;
            if ((track >= 1 && track <= 3) || track == 5 || track == 6) {
                if (cGameModeMan::iRanking[pl0] < cGameModeMan::iRanking[pl1]) {
                    show2 = 0;
                } else {
                    show1 = 0;
                }
            }
        }
        if (same) {
            show1 = 0;
            show2 = 0;
        }
        if (mode == 3 || track == 5 || track == 6) {
            if (show1) {
                if (cGameModeMan::iRanking[pl0] == 0) {
                    showObjSafe("gold");
                } else if (cGameModeMan::iRanking[pl0] == 1) {
                    showObjSafe("silver");
                } else if (cGameModeMan::iRanking[pl0] == 2) {
                    showObjSafe("bronze");
                }
                if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT
                    && cOVState::platinumMedalFlag != 0) {
                    cUIIcon* goldIcon = (cUIIcon*)mpScreen->getObjectByHashName(GetHashValue32("gold"));
                    goldIcon->setTextureByHashValue(GetHashValue32("platinum"));
                }
            }
            if (show2) {
                if (cGameModeMan::iRanking[pl1] == 0) {
                    showObjSafe("gold");
                } else if (cGameModeMan::iRanking[pl1] == 1) {
                    showObjSafe("silver");
                } else if (cGameModeMan::iRanking[pl1] == 2) {
                    showObjSafe("bronze");
                }
            }
        }
        PC_HOOK(net_results_medals, this); // PC: an online race's medals, every human's (pc/net/race.cpp)
        PC_HOOK(freestyle_results_medal, this); // PC: a solo Freestyle has no medal (pc/tracks/freestyle.cpp)
        int netIds[1] = { 8 };
        for (int i = 0; i < 5; i++) {
            sprintf(text, "overlayOpt%d", i);
            cUIThing* button = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(text));
            if (button != 0) {
                SSXApp->BE->getInterface(7);
                // PC: an online race's results have the network game's one choice, leave (pc/net/race.cpp)
                if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 || PC_HOOK_HANDLED(net_results_menu, this)) {
                    if (i < 1) {
                        ((cUIText*)button)->setUnicodeStringByID(
                                GetHashValue32(cOVState::overlayOptionTextIDs[netIds[i]]));
                        button->mMiscData = netIds[i];
                    } else {
                        button->setVisible(0);
                        button->setStatic(1);
                    }
                } else {
                    if (i < 5) {
                        ((cUIText*)button)->setUnicodeStringByID(
                                GetHashValue32(cOVState::overlayOptionTextIDs[ids[i]]));
                        if (i == 0 && ids[0] == 1 && raceSetup->iNextHeat == 3) {
                            ((cUIText*)button)->setUnicodeStringByID(GetHashValue32("kT_OVRCMNFinalRound"));
                        }
                        button->mMiscData = ids[i];
                        // PC: an imported track's results have no Go To Map or Next Event (pc/tracks)
                        if (PC_HOOK_HANDLED(track_results_option, ids[i])) {
                            button->setVisible(0);
                            button->setStatic(1);
                        }
                    } else {
                        button->setVisible(0);
                        button->setStatic(1);
                    }
                }
            }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetCreate__24cOVState_FINAL_STANDINGSP8cUIThing);
#ifdef SKIP_ASM
/**
 * Preselects the second button of the final standings menu on the quick-play path (vtable entry 18, onWidgetCreate).
 *
 * When the created widget is "overlayMenu" and the new race's cGamePath is kGAMEPATH_SINGLEEVENT, selects its
 * row 1.
 *
 * @param menu  the widget being created
 */
void cOVState_FINAL_STANDINGS::onWidgetCreate(cUIThing* menu)
{
    int hash = menu->mHashName;
    if (hash == GetHashValue32("overlayMenu")) {
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_SINGLEEVENT) {
            ((cUIMenu*)menu)->setSelectedByIndex(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onGainFocus__24cOVState_FINAL_STANDINGSP8cUIState);
#ifdef SKIP_ASM
// cUIState::onGainFocus returns nothing (ends in a void vcall); the unit's later void* declaration is a guess.


/**
 * Highlights the players' rows and sets up online chat when the final standings overlay gains focus (vtable entry 6).
 *
 * Runs cUIState::onGainFocus, fades the human riders' "rider%d" and "timePoints%d" entries with "@TextPulseWhiteOrange"
 * (player 1, and player 2 online; neither online in freestyle or challenge modes). In a connected network game shows
 * "ChatGroup", sets "chatText" to kT_POPUP235Chat, shows "helptexts" and prepares "textScrollChat" (chat window mode,
 * selected colour cOVState_FINAL_STANDINGS::chatSelectedColour, input map 1, hidden). Plays menu sound 0xE.
 */
void cOVState_FINAL_STANDINGS::onGainFocus(cUIState*)
{
    char buf[32];
    int second = 0;
    cUIState_onGainFocus_v(this);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBE::getBE()->getInterface(0);
    int gamePath = cBENewRaceInterface_newRace.cGamePath;
    int gameMode = cBENewRaceInterface_newRace.cGameMode;
    int first = 1;
    if (gamePath == kGAMEPATH_MULTIPLAYER) {
        second = 1;
        if ((gameMode >= kGAMEMODE_SLOPESTYLE && gameMode <= kGAMEMODE_HALFPIPE) ||
            gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_PNTSCHALLENGE) {
            first = 0;
            second = 0;
        }
    }
    PC_HOOK(net_results_highlight, this, &first, &second); // PC: an online race's local human (pc/net/race.cpp)
    if (first) {
        sprintf(buf, "rider%d", cGameModeMan::iRanking[player->getHumanRider(false)] + 1);
        triggerTextFade(buf, "@TextPulseWhiteOrange");
        sprintf(buf, "timePoints%d", cGameModeMan::iRanking[player->getHumanRider(false)] + 1);
        triggerTextFade(buf, "@TextPulseWhiteOrange");
    }
    if (second) {
        sprintf(buf, "rider%d", cGameModeMan::iRanking[player->getHumanRider(true)] + 1);
        triggerTextFade(buf, "@TextPulseWhiteOrange");
        sprintf(buf, "timePoints%d", cGameModeMan::iRanking[player->getHumanRider(true)] + 1);
        triggerTextFade(buf, "@TextPulseWhiteOrange");
    }
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 && cGameComm_mGameComm != 0 && cGameComm_mGameComm->mConnected != 0) {
        cUIThing* groupWidget = mpScreen->getObjectByHashName(GetHashValue32("ChatGroup"));
        if (groupWidget != 0) {
            groupWidget->setVisible(1);
        }
        cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("chatText"));
        if (uiText != 0) {
            uiText->setUnicodeStringByID(GetHashValue32("kT_POPUP235Chat"));
        }
        groupWidget = mpScreen->getObjectByHashName(GetHashValue32("helptexts"));
        if (groupWidget != 0) {
            groupWidget->setVisible(1);
        }
        cUITextScroll* chatScroll =
            (cUITextScroll*)mpScreen->getObjectByHashName(GetHashValue32("textScrollChat"));
        chatScroll->mAttrTextScroll.mMode = 1;
        chatScroll->mSelectedColour = cOVState_FINAL_STANDINGS::chatSelectedColour;
        chatScroll->setInputMap(1);
        chatScroll->setVisible(0);
    }
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onLoseFocus__24cOVState_FINAL_STANDINGSP8cUIState);
#ifdef SKIP_ASM
/**
 * Does nothing when the final standings overlay loses focus (vtable entry 11, onLoseFocus).
 */
void cOVState_FINAL_STANDINGS::onLoseFocus(cUIState*)
{
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onUpdate__24cOVState_FINAL_STANDINGS);
#ifdef SKIP_ASM
/**
 * Updates the final standings overlay and its online chat (vtable entry 12, onUpdate).
 *
 * Runs cOVState::onUpdate. With a game connection: when incoming chat arrives (cOVState::onUpdate_HandleIncomingChat)
 * hides "helptext" and "helptexts"; every 30 frames while disconnected hides "ChatGroup" and resets "chatText"; when
 * cGameComm's mOverlayTimeout reaches 0 sets it to -1 and chooses option 8 (cOVStateManager_mMiscData 8, mStatus 1).
 */
void cOVState_FINAL_STANDINGS::onUpdate()
{
    cOVState::onUpdate();
    if (cGameComm_mGameComm != 0) {
        if (cGameComm_mGameComm->mConnected != 0) {
            if (onUpdate_HandleIncomingChat() != 0) {
                cUIThing* panelWidget = mpScreen->getObjectByHashName(GetHashValue32("helptext"));
                if (panelWidget != 0) {
                    panelWidget->setVisible(0);
                }
                panelWidget = mpScreen->getObjectByHashName(GetHashValue32("helptexts"));
                if (panelWidget != 0) {
                    panelWidget->setVisible(0);
                }
            }
        }
        if (cAppMan_TheAppMan->TimerTick % 30 == 0 && cGameComm_mGameComm->mConnected == 0) {
            cUIThing* panelWidget = mpScreen->getObjectByHashName(GetHashValue32("ChatGroup"));
            if (panelWidget != 0) {
                panelWidget->setVisible(0);
            }
            cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("chatText"));
            if (text != 0) {
                text->setUnicodeStringByID(GetHashValue32("kT_POPUP235Chat"));
            }
        }
        if (cGameComm_mGameComm->mOverlayTimeout == 0) {
            cGameComm_mGameComm->mOverlayTimeout = -1;
            cOVStateManager_mMiscData = 8;
            cOVStateManager_mStatus = 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onInputBegin__24cOVState_FINAL_STANDINGSP8cUIInput);
#ifdef SKIP_ASM
/**
 * Handles input on the final standings overlay (vtable entry 8, onInputBegin).
 *
 * Passes the input's pad byte (+0x4) to the replay (cReplay::setReplayPadNum) while "overlayMenu" has row 2 selected; in a
 * connected network game triggers overlay 40 when the input's vtable entry 27 answers nonzero.
 *
 * @param input  the input
 * @return 0
 */
bool cOVState_FINAL_STANDINGS::onInputBegin(cUIInput* input)
{
    cUIMenu* obj = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("overlayMenu"));
    if (obj != 0) {
        if (obj->mScrollItemCurrent == 2) {
            SSXApp->Game->Replay->setReplayPadNum(input->mPadNum);
        }
    }
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 && cGameComm_mGameComm != 0 && cGameComm_mGameComm->mConnected != 0) {
        if (input->isLShift1() != 0) {
            cOVStateManager_triggerOverlay(40);
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetMenu__24cOVState_FINAL_STANDINGSP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the final standings menu's events (vtable entry 20, onWidgetMenu): 257 for kONNEXT, else 0.
 *
 * @param widget  the menu
 * @param event   the menu event
 * @return 257 or 0
 */
int cOVState_FINAL_STANDINGS::onWidgetMenu(cUIMenu* widget, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__24cOVState_FINAL_STANDINGSP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Passes the chosen option of the final standings overlay to the overlay manager (vtable entry 19, onWidgetEvent).
 *
 * On kONNEXT sets cOVStateManager_mStatus to 1 and cOVStateManager_mMiscData to the widget's option id (mMiscData).
 *
 * @param popup  the widget
 * @param event  the widget event
 */
void cOVState_FINAL_STANDINGS::onWidgetEvent(cUIThing* popup, unsigned int event)
{
    if (popup != 0 && event == cUIState::kONNEXT) {
        int popupId = popup->mMiscData;
        cOVStateManager_mStatus = 1;
        cOVStateManager_mMiscData = popupId;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__22cOVState_RACE_FINISHOV);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Builds the race finish overlay (overlay 12, vtable cOVState_RACE_FINISHOV_vtbl, entry 4 onCreateScreen).
 *
 * Adds the "finishov" screen (kept at +0x40), runs cOVState::onCreateScreen, zeroes the timer (mElapsedTime), sets flag
 * 8 in "Menu0000"'s +0x90, hides the run labels, shows the human rider's time in "pointstotal" (frames / 60) and only
 * their "place%d". Shows the platinum, gold, silver or bronze icon by the reward interface's mLastEventMedal
 * (kMEDAL_PLATINUM .. kMEDAL_BRONZE) in a final (heat 3) or kGAMEEVENT_RIVALTIME, setting cOVState::platinumMedalFlag
 * for platinum, and "new_record" when the score interface has a new record (+0x18 or +0x1C not negative). Online, when
 * the human rider's word +0x480 is set, or for the time challenges (kGAMEEVENT_TIME_PEAK1..3) hides "screendata" and
 * "3D_Ov"; otherwise plays menu sound 0xE.
 */
void cOVState_RACE_FINISHOV::onCreateScreen()
{
    char buf[32];
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("finishov"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    mElapsedTime = 0.0f;
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu0000"));
    if (menu != 0) {
        menu->mAttrMenu.mDisableDirSound = true;
    }
    int* modeData = (int*)SSXApp->GameModeMan;
    cBE::getBE()->getInterface(0);
    cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBEScoreInterface* iface8 = (cBEScoreInterface*)cBE::getBE()->getInterface(8);
    cBERewardInterface* ifaceD = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    int pl = iface1->getHumanRider(false);
    PC_HOOK(career_coop_rider, &pl); // PC: a co-op career's partner sees its own finish (pc/ctm)
    int mode = *modeData;
    int sel = cGameModeMan::iRanking[pl];
    hideObjSafe("firstrun");
    hideObjSafe("secondrun");
    hideObjSafe("thirdrun");
    hideObjSafe("finalrun");
    cUIText* screenWidget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("pointstotal"));
    screenWidget->setAsciiString(formatMinutesSeconds(fptoui(cGameModeMan::uiFinalScores[pl] * (1.0f / 60.0f))));
    int i;
    for (i = 1; i < 7; i++) {
        sprintf(buf, "place%d", i);
        screenWidget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        screenWidget->setVisible(0);
        if (i == sel + 1) {
            screenWidget->setVisible(1);
        }
    }
    if (ifaceD->mLastEventMedal == kMEDAL_PLATINUM
        && (mode == 3 || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALTIME)) {
        cOVState::platinumMedalFlag = 1;
        showObjSafe("platinum");
    } else {
        cOVState::platinumMedalFlag = 0;
        hideObjSafe("platinum");
    }
    if (ifaceD->mLastEventMedal == kMEDAL_GOLD
        && (mode == 3 || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALTIME)) {
        showObjSafe("gold");
    } else {
        hideObjSafe("gold");
    }
    if (ifaceD->mLastEventMedal == kMEDAL_SILVER
        && (mode == 3 || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALTIME)) {
        showObjSafe("silver");
    } else {
        hideObjSafe("silver");
    }
    if (ifaceD->mLastEventMedal == kMEDAL_BRONZE
        && (mode == 3 || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALTIME)) {
        showObjSafe("bronze");
    } else {
        hideObjSafe("bronze");
    }
    screenWidget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("new_record"));
    int vis = 0;
    if (iface8->mNewTrackHighScoreIndex[0] >= 0 || iface8->mNewTrackHighScoreIndex[1] >= 0) {
        vis = 1;
    }
    if (vis) {
        screenWidget->setVisible(1);
    } else {
        screenWidget->setVisible(0);
    }
    cRider* humanRider = SSXApp->Game->AI->Riders[pl];
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER
        || humanRider->mDidNotFinish != 0
        || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_TIME_PEAK1
        || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_TIME_PEAK2
        || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_TIME_PEAK3) {
        hideObjSafe("screendata");
        hideObjSafe("3D Ov");
    } else {
        cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onUpdate__22cOVState_RACE_FINISHOV);
#ifdef SKIP_ASM
/**
 * Moves the race finish overlay on after a delay (vtable entry 12, onUpdate).
 *
 * Runs cOVState::onUpdate and adds 1/60 to the timer (mElapsedTime); when mCanContinue is set and the timer reaches 3
 * seconds (1 second when the human rider's mDidNotFinish is set) purges the normal states and calls
 * cGame::doNextState.
 */
void cOVState_RACE_FINISHOV::onUpdate()
{
    float limit = 3.0f;
    int idx = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getHumanRider(false);
    cRider* rider = SSXApp->Game->AI->Riders[idx];
    if (rider->mDidNotFinish != 0) {
        limit = 1.0f;
    }
    cOVState::onUpdate();
    mElapsedTime += 1.0f / 60.0f;
    if (mCanContinue != 0 && mElapsedTime >= limit) {
        SSXApp->Game->UI->mStateStack.purgeNormalStates();
        SSXApp->Game->doNextState();
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__22cOVState_RACE_FINISHOVP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Moves the race finish overlay on when its button is pressed while mCanContinue is set (vtable entry 19,
 * onWidgetEvent).
 *
 * On kONNEXT purges the normal UI states and calls cGame::doNextState.
 *
 * @param popup  the widget
 * @param event  the widget event
 */
void cOVState_RACE_FINISHOV::onWidgetEvent(cUIThing* popup, unsigned int event)
{
    if (popup != 0) {
        if (event == cUIState::kONNEXT && mCanContinue != 0) {
            cGame* game = SSXApp->Game;
            game->UI->mStateStack.purgeNormalStates();
            game->doNextState();
        }
    }
}
#endif

//88.13% - logic verified correct; GCC allocates v0 to the comparison
// constant and v1 to the result, the target does the reverse. No source
// shape tried (temp local, early return, nested ternary) flips it.
//100%
INCLUDE_ASM("fe/ovstateeventresults", cOVState_RACE_FINISHOV_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Answers the race finish menu's events (vtable entry 20): 257 for kONNEXT while mCanContinue is set, else 0.
 *
 * @param widget  the menu
 * @param key     the menu event
 * @return 257 or 0
 */
int cOVState_RACE_FINISHOV::onWidgetMenu(cUIMenu* widget, unsigned int key, unsigned int)
{
    int result = 0;
    if (key == cUIMenu::kONNEXT) {
        if (mCanContinue == 0) {
            result = 0;
        } else {
            return 257;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", handleEvent__22cOVState_RACE_FINISHOViPv);
#ifdef SKIP_ASM
/**
 * Sets the race finish overlay's may-continue flag (mCanContinue) from a message (vtable entry 24, handleEvent).
 *
 * Message 0 clears it and 1 sets it (the overlay factory starts it at 1); others are ignored.
 *
 * @param message  the message
 * @return 0
 */
int cOVState_RACE_FINISHOV::handleEvent(int message, void*)
{
    switch (message) {
    case 0:
        mCanContinue = 0;
        break;
    case 1:
        mCanContinue = 1;
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__29cOVState_BASSSP_QUAL_FINISHOV);
#ifdef SKIP_ASM
// Wide-string copy; returns dst.
extern "C" unsigned short* strcpy1(unsigned short* dst, const unsigned short* src);

/**
 * Builds the event finish overlay for scored runs (overlay 13, vtable cOVState_BASSSP_QUAL_FINISHOV_vtbl, entry 4 onCreateScreen).
 *
 * Like the race finish overlay: "finishov" screen, timer reset, "Menu0000" flag 8. Shows firstrun / secondrun /
 * finalrun by the game mode manager's heat (not for kGAMEMODE_PNTSCHALLENGE), the medal icon by the reward interface's
 * mLastEventMedal in a final or kGAMEEVENT_RIVALTIME / kGAMEEVENT_RIVALPOINTS (platinum also sets
 * cOVState::platinumMedalFlag), the human rider's "place%d" (or "place6" past sixth), "pointstotal" as
 * kT_OVRCMNPointstotal with the rider's points and "new_record". Hides "screendata" and "3D_Ov" online, when the human
 * rider's word +0x480 is set, for the points challenges (kGAMEEVENT_POINTS_PEAK1..3) or in a final qualifying round;
 * plays menu sound 0xE.
 */
void cOVState_BASSSP_QUAL_FINISHOV::onCreateScreen()
{
    char buf[32];
    unsigned short fmt[104];
    unsigned short text[104];
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("finishov"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    mElapsedTime = 0.0f;
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu0000"));
    if (menu != 0) {
        menu->mAttrMenu.mDisableDirSound = true;
    }
    cBE::getBE()->getInterface(0);
    cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBEScoreInterface* iface8 = (cBEScoreInterface*)cBE::getBE()->getInterface(8);
    cBERewardInterface* ifaceD = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    int* modeData = (int*)SSXApp->GameModeMan;
    signed char event = cBENewRaceInterface_newRace.cGameMode;
    hideObjSafe("firstrun");
    hideObjSafe("secondrun");
    hideObjSafe("thirdrun");
    hideObjSafe("finalrun");
    int mode = *modeData;
    if (event != kGAMEMODE_PNTSCHALLENGE) {
        switch (mode) {
        case 0:
        case 1:
            showObjSafe("firstrun");
            break;
        case 2:
            showObjSafe("secondrun");
            break;
        case 3:
            showObjSafe("finalrun");
            break;
        }
    }
    int pl = iface1->getHumanRider(false);
    PC_HOOK(career_coop_rider, &pl); // PC: a co-op career's partner sees its own finish (pc/ctm)
    int sel = cGameModeMan::iRanking[pl];
    if (ifaceD->mLastEventMedal == kMEDAL_PLATINUM
        && (mode == 3 || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALTIME
            || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALPOINTS)) {
        cOVState::platinumMedalFlag = 1;
        showObjSafe("platinum");
    } else {
        cOVState::platinumMedalFlag = 0;
        hideObjSafe("platinum");
    }
    if (ifaceD->mLastEventMedal == kMEDAL_GOLD
        && (mode == 3 || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALPOINTS)) {
        showObjSafe("gold");
    } else {
        hideObjSafe("gold");
    }
    if (ifaceD->mLastEventMedal == kMEDAL_SILVER
        && (mode == 3 || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALPOINTS)) {
        showObjSafe("silver");
    } else {
        hideObjSafe("silver");
    }
    if (ifaceD->mLastEventMedal == kMEDAL_BRONZE
        && (mode == 3 || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALPOINTS)) {
        showObjSafe("bronze");
    } else {
        hideObjSafe("bronze");
    }
    int i;
    cUIText* screenWidget;
    for (i = 1; i < 7; i++) {
        sprintf(buf, "place%d", i);
        screenWidget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        screenWidget->setVisible(0);
        if (i == sel + 1) {
            screenWidget->setVisible(1);
        }
    }
    if ((unsigned int)sel >= 6) {
        showObjSafe("place6");
    }
    screenWidget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("pointstotal"));
    cFELocale* loc = SSXApp->FELocale;
    strcpy1(fmt, loc->getStringByHash(GetHashValue32("kT_OVRCMNPointstotal")));
    sprintf1(text, fmt, cGameModeMan::uiFinalScores[pl]);
    screenWidget->setUnicodeString(text);
    screenWidget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("new_record"));
    int vis = 0;
    if (iface8->mNewTrackHighScoreIndex[0] >= 0 || iface8->mNewTrackHighScoreIndex[1] >= 0) {
        vis = 1;
    }
    if (vis) {
        screenWidget->setVisible(1);
    } else {
        screenWidget->setVisible(0);
    }
    cRider* humanRider = SSXApp->Game->AI->Riders[pl];
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER
        || humanRider->mDidNotFinish != 0
        || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_POINTS_PEAK1
        || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_POINTS_PEAK2
        || cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_POINTS_PEAK3
        || (mode == 1 && modeData[0x70 / 4] == 3)) {
        hideObjSafe("screendata");
        hideObjSafe("3D Ov");
    }
    PC_HOOK(freeride_screen, this); // PC: a standalone free ride's finish (pc/tracks/freeride.cpp)
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onUpdate__29cOVState_BASSSP_QUAL_FINISHOV);
#ifdef SKIP_ASM
/**
 * Moves the event finish overlay on after a delay (vtable entry 12, onUpdate).
 *
 * Runs cOVState::onUpdate and adds 1/60 to the timer (mElapsedTime); when mCanContinue is set and the timer reaches 3
 * seconds (1 second when the human rider's mDidNotFinish is set) purges the normal states and calls
 * cGame::doNextState.
 */
void cOVState_BASSSP_QUAL_FINISHOV::onUpdate()
{
    float limit = 3.0f;
    int idx = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getHumanRider(false);
    cRider* rider = SSXApp->Game->AI->Riders[idx];
    if (rider->mDidNotFinish != 0) {
        limit = 1.0f;
    }
    cOVState::onUpdate();
    mElapsedTime += 1.0f / 60.0f;
    if (mCanContinue != 0 && mElapsedTime >= limit) {
        SSXApp->Game->UI->mStateStack.purgeNormalStates();
        SSXApp->Game->doNextState();
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__29cOVState_BASSSP_QUAL_FINISHOVP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Moves the event finish overlay on when its button is pressed while mCanContinue is set (vtable entry 19,
 * onWidgetEvent).
 *
 * On kONNEXT purges the normal UI states and calls cGame::doNextState.
 *
 * @param popup  the widget
 * @param event  the widget event
 */
void cOVState_BASSSP_QUAL_FINISHOV::onWidgetEvent(cUIThing* popup, unsigned int event)
{
    if (popup != 0) {
        if (event == cUIState::kONNEXT && mCanContinue != 0) {
            cGame* game = SSXApp->Game;
            game->UI->mStateStack.purgeNormalStates();
            game->doNextState();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetMenu__29cOVState_BASSSP_QUAL_FINISHOVP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the event finish menu's events (vtable entry 20): 257 for kONNEXT while mCanContinue is set, else 0.
 *
 * @param widget  the menu
 * @param key     the menu event
 * @return 257 or 0
 */
int cOVState_BASSSP_QUAL_FINISHOV::onWidgetMenu(cUIMenu* widget, unsigned int key, unsigned int)
{
    int result = 0;
    if (key == cUIMenu::kONNEXT) {
        if (mCanContinue == 0) {
            result = 0;
        } else {
            return 257;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", handleEvent__29cOVState_BASSSP_QUAL_FINISHOViPv);
#ifdef SKIP_ASM
/**
 * Sets the event finish overlay's may-continue flag (mCanContinue) from a message (vtable entry 24, handleEvent).
 *
 * Message 0 clears it and 1 sets it (the overlay factory starts it at 1); others are ignored.
 *
 * @param message  the message
 * @return 0
 */
int cOVState_BASSSP_QUAL_FINISHOV::handleEvent(int message, void*)
{
    switch (message) {
    case 0:
        mCanContinue = 0;
        break;
    case 1:
        mCanContinue = 1;
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__25cOVState_PEAKCHAL_RESULTS);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Builds the peak challenge results overlay (overlay 22, vtable cOVState_PEAKCHAL_RESULTS_vtbl, entry 4 onCreateScreen).
 *
 * Adds "70peakchal_results" (kept at +0x40) over "OV_darkblue" and runs cOVState::onCreateScreen. "title1" reads
 * kT_TITLERivalChallenge and "title2" getPeakChallengeEventName's name for game events 6-11. For events 6-8 the labels read
 * kT_OVRCMNTimeToBeatColon / kT_OVRCMNYourTimeColon with the target time (mode data +0x78) and the rider's time or DNF;
 * otherwise kT_OVRCMNScoreToBeatColon / kT_CMNYourScore with the target score (+0x7C). The help text is
 * kT_HELPCongratWonChal for places 0-3, else kT_HELPSorryBeatTime or kT_HELPSorryBeatScore, hidden when the player gave
 * up; the first three overlayOpt buttons take option ids from D_0046E9B0 and the rest are hidden.
 */
void cOVState_PEAKCHAL_RESULTS::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("70peakchal_results"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    engine = mpEngine;
    screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    cBE::getBE()->getInterface(0);
    cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cGameModeMan* modeData = SSXApp->GameModeMan;
    int trk = cBENewRaceInterface_newRace.cGameEvent;
    int pl = iface1->getHumanRider(false);
    PC_HOOK(career_coop_rider, &pl); // PC: a co-op career's partner sees its own finish (pc/ctm)
    cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title1"));
    uiText->setUnicodeStringByID(GetHashValue32("kT_TITLERivalChallenge"));
    uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title2"));
    if (trk < 12) {
        if (trk >= 6) {
            uiText->setUnicodeString(getPeakChallengeEventName(trk));
        }
    }
    cUIText* targetLabel = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("label_target_timescore"));
    cUIText* targetValue = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("target_timescore"));
    cUIText* resultLabel = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("label_timescore"));
    cUIText* resultValue = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("timescore"));
    if (trk >= 6 && trk <= 8) {
        targetLabel->setUnicodeStringByID(GetHashValue32("kT_OVRCMNTimeToBeatColon"));
        resultLabel->setUnicodeStringByID(GetHashValue32("kT_OVRCMNYourTimeColon"));
        targetValue->setAsciiString(formatMinutesSeconds(fptoui(modeData->uiTimeLimit * (1.0f / 60.0f))));
        if (cGameModeMan::bDidNotFinish[0] != 0) {
            resultValue->setAsciiString("DNF");
        } else {
            resultValue->setAsciiString(
                formatMinutesSeconds(fptoui(cGameModeMan::uiFinalScores[0] * (1.0f / 60.0f))));
        }
    } else {
        char buf[32];
        targetLabel->setUnicodeStringByID(GetHashValue32("kT_OVRCMNScoreToBeatColon"));
        resultLabel->setUnicodeStringByID(GetHashValue32("kT_CMNYourScore"));
        sprintf(buf, "%d", (int)modeData->uiPointTarget);
        targetValue->setAsciiString(buf);
        if (cGameModeMan::bDidNotFinish[0] != 0) {
            resultValue->setAsciiString("DNF");
        } else {
            sprintf(buf, "%d", cGameModeMan::uiFinalScores[0]);
            resultValue->setAsciiString(buf);
        }
    }
    cUIThing* screenWidget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("helptext"));
    int playerPlace = cGameModeMan::iRanking[pl];
    if (playerPlace == 0) goto yes;
    if (playerPlace == 1) goto yes;
    if (playerPlace == 2) goto yes;
    if (playerPlace != 3) goto no;
yes:
    ((cUIText*)screenWidget)->setUnicodeStringByID(GetHashValue32("kT_HELPCongratWonChal"));
    goto done;
no:
    if (trk >= 6 && trk <= 8) {
        ((cUIText*)screenWidget)->setUnicodeStringByID(GetHashValue32("kT_HELPSorryBeatTime"));
    } else {
        ((cUIText*)screenWidget)->setUnicodeStringByID(GetHashValue32("kT_HELPSorryBeatScore"));
    }
done:
    if (cGameModeMan::bGiveUp[pl] != 0) {
        screenWidget->setVisible(0);
    }
    {
        int ids[3] = {2, 5, 8};
        char name[32];
        int i;
        for (i = 0; i < 5; i++) {
            sprintf(name, "overlayOpt%d", i);
            screenWidget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32(name));
            if (screenWidget != 0) {
                if (i < 3) {
                    ((cUIText*)screenWidget)->setUnicodeStringByID(
                            GetHashValue32(cOVState::overlayOptionTextIDs[ids[i]]));
                    screenWidget->mMiscData = ids[i];
                } else {
                    screenWidget->setVisible(0);
                    screenWidget->setStatic(1);
                }
            }
        }
    }
    PC_HOOK(freeride_screen, this); // PC: a standalone free ride's results (pc/tracks/freeride.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onUpdate__25cOVState_PEAKCHAL_RESULTS);
#ifdef SKIP_ASM
/**
 * Updates the peak challenge results overlay: runs cOVState::onUpdate (vtable entry 12).
 */
void cOVState_PEAKCHAL_RESULTS::onUpdate()
{
    cOVState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onInputBegin__25cOVState_PEAKCHAL_RESULTSP8cUIInput);
#ifdef SKIP_ASM
/**
 * Ignores input on the peak challenge results overlay (vtable entry 8, onInputBegin).
 *
 * @return false
 */
bool cOVState_PEAKCHAL_RESULTS::onInputBegin(cUIInput*)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetMenu__25cOVState_PEAKCHAL_RESULTSP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the peak challenge results menu's events (vtable entry 20, onWidgetMenu): 257 for kONNEXT, else 0.
 *
 * @param widget  the menu
 * @param event   the menu event
 * @return 257 or 0
 */
int cOVState_PEAKCHAL_RESULTS::onWidgetMenu(cUIMenu* widget, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__25cOVState_PEAKCHAL_RESULTSP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Passes the chosen option of the peak challenge results overlay to the overlay manager (vtable entry 19).
 *
 * On kONNEXT sets cOVStateManager_mStatus to 1 and cOVStateManager_mMiscData to the widget's option id (mMiscData).
 *
 * @param popup  the widget
 * @param event  the widget event
 */
void cOVState_PEAKCHAL_RESULTS::onWidgetEvent(cUIThing* popup, unsigned int event)
{
    if (popup != 0 && event == cUIState::kONNEXT) {
        int popupId = popup->mMiscData;
        cOVStateManager_mStatus = 1;
        cOVStateManager_mMiscData = popupId;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onGainFocus__25cOVState_PEAKCHAL_RESULTSP8cUIState);
#ifdef SKIP_ASM
extern "C" void* onGainFocus__8cUIStateP8cUIState(void* self);

/**
 * Plays menu sound 0xE when the peak challenge results overlay gains focus, after cUIState::onGainFocus (vtable entry
 * 6).
 */
void cOVState_PEAKCHAL_RESULTS::onGainFocus(cUIState*)
{
    onGainFocus__8cUIStateP8cUIState(this);
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__29cOVState_TOURNAMENT_STANDINGS);
#ifdef SKIP_ASM
/**
 * Creates the multiplayer standings overlay's screens (overlay 35, vtable cOVState_TOURNAMENT_STANDINGS_vtbl, entry 4 onCreateScreen).
 *
 * Adds "109MultiplayerStandings" (kept at +0x40) over "OV_darkblue", calls the empty func_001E8FC0, runs
 * cOVState::onCreateScreen and plays menu sound 0xE.
 */
void cOVState_TOURNAMENT_STANDINGS::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("109MultiplayerStandings"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    engine = mpEngine;
    screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    func_001E8FC0(this);
    cOVState::onCreateScreen();
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", func_001E8FC0__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing (the multiplayer standings overlay's fill step, called from its onCreateScreen).
 */
void func_001E8FC0(void* self)
{
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__29cOVState_TOURNAMENT_STANDINGSP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Passes the chosen option of the multiplayer standings overlay to the overlay manager (vtable entry 19).
 *
 * On kONNEXT sets cOVStateManager_mStatus to 1 and cOVStateManager_mMiscData to the widget's option id (mMiscData).
 *
 * @param popup  the widget
 * @param event  the widget event
 */
void cOVState_TOURNAMENT_STANDINGS::onWidgetEvent(cUIThing* popup, unsigned int event)
{
    if (popup != 0 && event == cUIState::kONNEXT) {
        int popupId = popup->mMiscData;
        cOVStateManager_mStatus = 1;
        cOVStateManager_mMiscData = popupId;
    }
}
#endif
