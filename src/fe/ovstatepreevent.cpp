#include "common.h"
#include "ui/uithing.h"
#include "ui/uiscreen.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "main/gamestate.h"
#include "ui/uiengine.h"
#include "movie/mcoverlaymanager.h"
#include "fe/ovstate.h"
#include "sound/ssxaudio.h"
#include "ui/uistate.h"
#include "be/beintnewrace.h"
#include "fe/ovstateheat.h"
#include "fe/ovstaterewards.h"
#include "fe/ovstatepause.h"
#include "fe/ovstatesavereplay.h"
#include "fe/ovstatesaveoptions.h"
#include "main/gamemode.h"
#include "be/beintnetwork.h"
#include "online/gamecomm.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ui/uitext.h"
#include "util/locale.h"
#include "ui/uislider.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "pc_hook.h"
#include "be/beintcharacter.h"
#include "replay/replay.h"
#include "be/beintoption.h"
#include "be/belibrary.h"
#include "bx/bxutil.h"
#include "fe/festatecharequip.h"
#include "fe/ovstatemanager.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"
#include "fe/ovstateprofile.h"

#ifdef SKIP_ASM
extern "C" void sprintf1(unsigned short* dst, unsigned short* fmt, ...);
struct cUIScreen;
struct cUIText;
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_HEAT_PREEVENT_onCreateScreen);
#ifdef SKIP_ASM
#include "ai/ai.h"
extern "C" void cOVTemplate_Simple_onCreateScreen(void* self);
extern "C" char* cBENewRaceInterface_getLocationName1(void* iface);
extern "C" void* cBEScoreInterface_getCurrentHighScore(void* iface, int idx);
extern "C" char* formatMinutesSeconds(void* p);
extern "C" void sprintf2(unsigned short* buf, unsigned short* fmt, ...);
extern unsigned short str_pct_s_pct_s_k[];

// FELocale's getStringByHash (slot 4) by hand: its vtable slot is read before the key is hashed, and a real virtual
// call keeps the slot's address (vtable + 0x20) live across GetHashValue32 where retail indexes the vtable twice.
static inline unsigned short* lookupString_1FB6B8(char* name)
{
    cFELocale* g = SSXApp->FELocale;
    return g->getStringByHash(GetHashValue32(name));
}

/**
 * Builds the race pre-event overlay: the event title, the heat's tab and objective, and the rider list.
 *
 * Adds the "40race_pre" screen (kept in mpScreen) and the "OV_darkblue" backdrop, plays frame 0 of each and runs
 * cOVTemplate_Simple_onCreateScreen. "track_event" gets "<location> - <race>" (kT_cmnRaceCaps_b). In career (game path
 * 0) the heat's tab is shown ("tab_qualifier" for iHeatNum 0 / 1, "tab_semifinal" 2, "tab_final" 3) and "title_b"
 * hidden; other paths hide the tabs and title it kT_CMNStateMultiPlay (online) or kT_CMNStateQuickPlay.
 * "objTextLine1" reads kT_CMNRaceTop3SemiFinal (heat 1), kT_OVRRaceObjectives20 (heat 2) or kT_OVRRaceObjectives15.
 * Rows "rider1".."rider6" get each allocated rider's short name (GameModeMan's iCharacters / iCheatCharacters),
 * online the human riders' as "<name> (<player name>)"; rows past the AI's rider count are hidden. "topTime" shows the
 * event's record time (cBEScoreInterface_getCurrentHighScore on BE interface 8). Plays menu sound
 * keMenuSoundType_IGOverlayPopup and the announcer's event-start line.
 */
void cOVState_HEAT_PREEVENT::onCreateScreen()
{
    char name[0x20];
    unsigned short title[0x38];
    unsigned short line[104];
    char riderName[0xD0];
    cUIEngine* eng = mpEngine;
    cUIScreen* scr = (cUIScreen*)eng->addScreenByHashName(this, GetHashValue32("40race_pre"), 0);
    mpScreen = scr;
    if (scr != 0)
        scr->playFrame(0, 0);
    eng = mpEngine;
    scr = (cUIScreen*)eng->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (scr != 0)
        scr->playFrame(0, 0);
    cOVTemplate_Simple_onCreateScreen(this);
    cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBECharacterInterface* iface2 = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
    void* iface0 = cBE::getBE()->getInterface(0);
    void* iface8 = cBE::getBE()->getInterface(8);
    cGameModeMan* stats = SSXApp->GameModeMan;
    int heat = stats->iHeatNum;
    int human0 = players->getHumanRider(false);
    int human1 = players->getHumanRider(true);
    cUIText* textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("track_event"));
    strcpy3(title, cBENewRaceInterface_getLocationName1(iface0));
    unsigned short* race = lookupString_1FB6B8("kT_cmnRaceCaps");
    sprintf2(line, str_pct_s_pct_s_k, title, race);
    textObj->setUnicodeString(line);
    hideObjSafe("tab_qualifier");
    hideObjSafe("tab_semifinal");
    hideObjSafe("tab_final");
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        switch (heat) {
        case 0:
        case cGameModeMan::kHeat1:
            showObjSafe("tab_qualifier");
            break;
        case cGameModeMan::kHeat2:
            showObjSafe("tab_semifinal");
            break;
        case cGameModeMan::kFinalHeat:
            showObjSafe("tab_final");
            break;
        }
        hideObjSafe("title");
    } else {
        textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title"));
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER)
            textObj->setUnicodeStringByID(GetHashValue32("kT_CMNStateMultiPlay"));
        else
            textObj->setUnicodeStringByID(GetHashValue32("kT_CMNStateQuickPlay"));
    }
    textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("objTextLine1"));
    if (heat == cGameModeMan::kHeat1)
        textObj->setUnicodeStringByID(GetHashValue32("kT_CMNRaceTop3SemiFinal"));
    else if (heat == cGameModeMan::kHeat2)
        textObj->setUnicodeStringByID(GetHashValue32("kT_OVRRaceObjectives20"));
    else
        textObj->setUnicodeStringByID(GetHashValue32("kT_OVRRaceObjectives15"));
    int numRiders = SSXApp->Game->AI->NumberOfRidersAllocated;
    for (int i = 0; i < 6; i++) {
        int character = stats->iCharacters[i];
        int cheat = stats->iCheatCharacters[i];
        sprintf(name, "rider%d", i + 1);
        textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        if (i < numRiders) {
            if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER && i == human0) {
                char* shortName = (char*)iface2->getShortNameByCharacter(character, cheat);
                sprintf(riderName, "%s (%s)", shortName, players->getRiderName(human0));
                textObj->setAsciiString(riderName);
            } else if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER && i == human1) {
                char* shortName = (char*)iface2->getShortNameByCharacter(character, cheat);
                sprintf(riderName, "%s (%s)", shortName, players->getRiderName(human1));
                textObj->setAsciiString(riderName);
            } else {
                textObj->setAsciiString((char*)iface2->getShortNameByCharacter(character, cheat));
            }
        } else {
            textObj->setVisible(0);
        }
    }
    textObj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("topTime"));
    textObj->setAsciiString(formatMinutesSeconds(cBEScoreInterface_getCurrentHighScore(iface8, 0)));
    cAudioInterface_bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
    cAudioInterface_bxAudio()->SpeakPAEventStart();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_HEAT_PREEVENT_onGainFocus);
#ifdef SKIP_ASM
extern "C" void cUIState_onGainFocus(void* self);

/**
 * Gains focus on the race pre-event overlay: pulses the riders' labels and starts the online overlay timeout.
 *
 * Runs cUIState_onGainFocus, then plays "@TextPulseWhiteOrange" (cOVState_triggerTextFade) on "rider<n>" for the first
 * human rider (cBENewPlayerInterface_getHumanRider(.., 0) + 1) and, in an online race (cBENewRaceInterface_newRace's
 * cGamePath == kGAMEPATH_MULTIPLAYER), for the second. With a cGameComm_mGameComm link it sets mOverlayTimeout to 1200
 * frames, after which cOVState_HEAT_PREEVENT_onUpdate closes the overlay. The overlay factory builds this state (vtable
 * cOVState_HEAT_PREEVENT_vtbl, screen "40race_pre") for overlay type 8. BE interface 0 is fetched and unused.
 */
void cOVState_HEAT_PREEVENT::onGainFocus(cUIState*)
{
    char buf[32];
    cUIState_onGainFocus(this);
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBE::getBE()->getInterface(0);
    sprintf(buf, "rider%d", iface->getHumanRider(false) + 1);
    triggerTextFade(buf, "@TextPulseWhiteOrange");
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        sprintf(buf, "rider%d", iface->getHumanRider(true) + 1);
        triggerTextFade(buf, "@TextPulseWhiteOrange");
    }
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->mOverlayTimeout = 1200;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_HEAT_PREEVENT_onLoseFocus);
#ifdef SKIP_ASM
/**
 * Loses focus on the race pre-event overlay: stops the online overlay timeout.
 *
 * Sets cGameComm_mGameComm's mOverlayTimeout to -1 when there is a link.
 */
void cOVState_HEAT_PREEVENT::onLoseFocus(cUIState*)
{
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->mOverlayTimeout = -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_HEAT_PREEVENT_onUpdate);
#ifdef SKIP_ASM
/**
 * Updates the race pre-event overlay and closes it when the online overlay timeout runs out.
 *
 * Runs cOVState_onUpdate; when cGameComm_mGameComm exists and its mOverlayTimeout has counted down to 0, sets it to -1
 * and cOVStateManager_mStatus to 1 (go to the next overlay).
 */
void cOVState_HEAT_PREEVENT::onUpdate()
{
    cOVState::onUpdate();
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0 && gameComm->mOverlayTimeout == 0) {
        gameComm->mOverlayTimeout = -1;
        cOVStateManager_mStatus = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_FREESTYLE_PREEVENT_onCreateScreen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

















static inline unsigned short* lookupString_1FBD20(char* name)
{
    cFELocale* g = SSXApp->FELocale;
    return g->getStringByHash(GetHashValue32(name));
}

static inline void* getObj_1FBD20(cUIState* self, char* name)
{
    return self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Builds the freestyle pre-event overlay: the event title, the heat's objectives and tab, and the standings table.
 *
 * Adds the "41freestyle_pre" screen (kept in mpScreen) and the "OV_darkblue" backdrop, plays frame 0 of each and runs
 * cOVTemplate_Simple_onCreateScreen (cOVState_onCreateScreen plus the "overlayMenu" option). Reads cBENewRaceInterface_newRace's cGameMode
 * and cGamePath and SSXApp->GameModeMan's iHeatNum.
 *
 * "track_event" gets "<location> - <event>" ("%s - %s" through sprintf2; the location name from cBENewRaceInterface_getLocationName1, the
 * event kT_cmnSlopeCaps / kT_cmnBigAirCaps / kT_cmnPipeCaps for cGameMode 1 / 2 / 3). On game path 0 (career) the
 * objectives depend on the heat: heat 1 shows kT_FSOBJ2HeatsQF and kT_FSOBJHeatsGrandTtl; heat 2 shows how many points
 * the player still needs (kT_FSOBJEarnXpts with the third-placed rider's two-heat total minus the player's heat-1
 * score, or kT_CMNHELPEarnedEnoughPoints) and hides "objText2" and "bullet1"; otherwise kT_FSOBJFinalSolo and
 * kT_OVRCMNPlaceTop3Medal. Other paths show kT_OVRCMNPlaceTop3Medal and, offline, kT_OVRCMNCollPointAndMulti
 * (slopestyle) or kT_OVRCMNCollPointIcons; online "objText2" is hidden. Career shows the tab of the current heat
 * ("heat1_tab", "heat2_tab", "finalheat_tab") and hides "title_b"; other paths hide the tabs and title it
 * kT_CMNStateMultiPlay (online) or kT_CMNStateQuickPlay.
 *
 * The table: column "heat1" reads kT_OVRCMNHeat1, or kT_OVRCMNScoreColon in the final heat and outside career, where
 * "column_secondrun" and "column_total" are hidden too (also in heat 1). Rows "rider1".."rider3" list the first three
 * riders of the standings order cGameModeMan::iCharRank other than the human player: name
 * (cBECharacterInterface_getShortNameByCharacter with GameModeMan's
 * iCharacters / iCheatCharacters), heat score (cGameModeMan_getHeatScore heat 0, or 2 in the final), and in career heat
 * 2 the second-run and total scores; "- - -" otherwise. "p0rider" gets the player's name and "p0run1" the player's
 * heat-1 score in career heat 2 ("- - -" otherwise); "p1rider" gets the second player online, else it and "p1dashes"
 * are hidden. "topScore" shows the event's record (cBEScoreInterface_getCurrentHighScore on BE interface 8) with "%d".
 */
void cOVState_FREESTYLE_PREEVENT::onCreateScreen()
{
    unsigned short title[0x38];
    unsigned short line[104];
    cOVState* overlay = (cOVState*)this;
    cUIEngine* eng = overlay->mpEngine;
    cUIScreen* scr = (cUIScreen*)eng->addScreenByHashName(this, GetHashValue32("41freestyle_pre"), 0);
    overlay->mpScreen = scr;
    if (scr != 0)
        scr->playFrame(0, 0);
    eng = overlay->mpEngine;
    scr = (cUIScreen*)eng->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (scr != 0)
        scr->playFrame(0, 0);
    cOVTemplate_Simple_onCreateScreen(this);
    void* iface0 = cBE::getBE()->getInterface(0);
    cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBECharacterInterface* iface2 = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
    void* iface8 = cBE::getBE()->getInterface(8);
    cGameModeMan* stats = SSXApp->GameModeMan;
    int mode = stats->iHeatNum;
    cUIText* textObj = (cUIText*)getObj_1FBD20(overlay, "track_event");
    strcpy3(title, cBENewRaceInterface_getLocationName1(iface0));
    unsigned short* str = 0;
    switch (cBENewRaceInterface_newRace.cGameMode) {
    case kGAMEMODE_SLOPESTYLE:
        str = lookupString_1FBD20("kT_cmnSlopeCaps");
        break;
    case kGAMEMODE_BIGAIR:
        str = lookupString_1FBD20("kT_cmnBigAirCaps");
        break;
    case kGAMEMODE_HALFPIPE:
        str = lookupString_1FBD20("kT_cmnPipeCaps");
        break;
    }
    sprintf2(line, str_pct_s_pct_s_k, title, str);
    textObj->setUnicodeString(line);
    cUIText* text = (cUIText*)getObj_1FBD20(overlay, "objText1");
    cUIText* sub = (cUIText*)getObj_1FBD20(overlay, "objText2");
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        if (mode == cGameModeMan::kHeat1) {
            text->setUnicodeStringByID(GetHashValue32("kT_FSOBJ2HeatsQF"));
            sub->setUnicodeStringByID(GetHashValue32("kT_FSOBJHeatsGrandTtl"));
        } else if (mode == cGameModeMan::kHeat2) {
            int total = stats->getHeatScore(cGameModeMan::iCharRank[2],
                                            0) + stats->getHeatScore(cGameModeMan::iCharRank[2], 1);
            int n = total - stats->getHeatScore(iface1->getHumanRider(false), 0);
            if (n > 0) {
                unsigned short buf[800];
                unsigned short* fmt = lookupString_1FBD20("kT_FSOBJEarnXpts");
                sprintf1(buf, fmt, n);
                text->setUnicodeString(buf);
            } else {
                text->setUnicodeStringByID(GetHashValue32("kT_CMNHELPEarnedEnoughPoints"));
            }
            sub->setVisible(0);
            hideObjSafe("bullet1");
        } else {
            text->setUnicodeStringByID(GetHashValue32("kT_FSOBJFinalSolo"));
            sub->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPlaceTop3Medal"));
        }
    } else {
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPlaceTop3Medal"));
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER)
            sub->setVisible(0);
        else if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_SLOPESTYLE)
            sub->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCollPointAndMulti"));
        else
            sub->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCollPointIcons"));
    }
    hideObjSafe("heat1_tab");
    hideObjSafe("heat2_tab");
    hideObjSafe("finalheat_tab");
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        switch (mode) {
        case 0:
        case cGameModeMan::kHeat1:
            showObjSafe("heat1_tab");
            break;
        case cGameModeMan::kHeat2:
            showObjSafe("heat2_tab");
            break;
        case cGameModeMan::kFinalHeat:
            showObjSafe("finalheat_tab");
            break;
        }
        hideObjSafe("title");
    } else {
        textObj = (cUIText*)getObj_1FBD20(overlay, "title");
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER)
            textObj->setUnicodeStringByID(GetHashValue32("kT_CMNStateMultiPlay"));
        else
            textObj->setUnicodeStringByID(GetHashValue32("kT_CMNStateQuickPlay"));
    }
    textObj = (cUIText*)getObj_1FBD20(overlay, "heat1");
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        if (mode >= 3)
            textObj->setUnicodeStringByID(GetHashValue32("kT_OVRCMNScoreColon"));
        else
            textObj->setUnicodeStringByID(GetHashValue32("kT_OVRCMNHeat1"));
        if (mode == cGameModeMan::kHeat1 || mode == cGameModeMan::kFinalHeat) {
            hideObjSafe("column_secondrun");
            hideObjSafe("column_total");
        }
    } else {
        textObj->setUnicodeStringByID(GetHashValue32("kT_OVRCMNScoreColon"));
        hideObjSafe("column_secondrun");
        hideObjSafe("column_total");
    }
    {
        int k = 0;
        for (int i = 1; i < 4; i++, k++) {
            char name[0x20];
            char num[0x10];
            int id = cGameModeMan::iCharRank[k];
            if (id == iface1->getHumanRider(false)) {
                k++;
                id = cGameModeMan::iCharRank[k];
            }
            sprintf(name, "rider_%d", i);
            cUIText* cell = (cUIText*)getObj_1FBD20(overlay, name);
            if (cell != 0)
                cell->setAsciiString((char*)iface2->getShortNameByCharacter(stats->iCharacters[id],
                                                                            stats->iCheatCharacters[id]));
            sprintf(name, "run_1.%d", i);
            cell = (cUIText*)getObj_1FBD20(overlay, name);
            if (cell != 0) {
                sprintf(num, "%d", stats->getHeatScore(id, mode == cGameModeMan::kFinalHeat ? 2 : 0));
                cell->setAsciiString(num);
            }
            sprintf(name, "run_2.%d", i);
            cell = (cUIText*)getObj_1FBD20(overlay, name);
            if (cBENewRaceInterface_newRace.cGamePath == 0 && mode == cGameModeMan::kHeat2) {
                char name2[0x20];
                char total[0x10];
                sprintf(num, "%d", stats->getHeatScore(id, 1));
                cell->setAsciiString(num);
                sprintf(name2, "total_%d", i);
                cell = (cUIText*)getObj_1FBD20(overlay, name2);
                int run1Score = stats->getHeatScore(id, 0);
                int run2Score = stats->getHeatScore(id, 1);
                sprintf(total, "%d", run1Score + run2Score);
                cell->setAsciiString(total);
            } else {
                cell->setAsciiString("- - -");
            }
        }
    }
    int idx = iface1->getHumanRider(false);
    textObj = (cUIText*)getObj_1FBD20(overlay, "p0rider");
    textObj->setAsciiString((char*)iface2->getShortNameByCharacter(iface1->getRiderCharID(idx),
                                                                   iface1->getRiderCheatCharID(idx)));
    textObj = (cUIText*)getObj_1FBD20(overlay, "p0run1");
    if (cBENewRaceInterface_newRace.cGamePath == 0 && mode == cGameModeMan::kHeat2) {
        char buf[0x10];
        int score = stats->getHeatScore(iface1->getHumanRider(false), 0);
        sprintf(buf, "%d", score);
        textObj->setAsciiString(buf);
    } else {
        textObj->setAsciiString("- - -");
    }
    textObj = (cUIText*)getObj_1FBD20(overlay, "p1rider");
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        idx = iface1->getHumanRider(true);
        textObj->setAsciiString((char*)iface2->getShortNameByCharacter(iface1->getRiderCharID(idx),
                                                                       iface1->getRiderCheatCharID(idx)));
    } else {
        ((cUIThing*)textObj)->setVisible(0);
        hideObjSafe("p1dashes");
    }
    textObj = (cUIText*)getObj_1FBD20(overlay, "topScore");
    {
        char buf[0x10];
        void* recordScore = cBEScoreInterface_getCurrentHighScore(iface8, 0);
        sprintf(buf, "%d", recordScore);
        textObj->setAsciiString(buf);
    }
    PC_HOOK(freestyle_preevent, this); // PC: a solo Freestyle's goal and clock (pc/tracks/freestyle.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_FREESTYLE_PREEVENT_onGainFocus);
#ifdef SKIP_ASM
/**
 * Gains focus on the freestyle pre-event overlay: pulses the players' rows and plays its menu sound.
 *
 * Runs cUIState_onGainFocus and plays "@TextPulseWhiteOrange" (cOVState_triggerTextFade) on "p0rider" and on "p0dashes"
 * in heat 2 (SSXApp->GameModeMan's iHeatNum, kHeat2) or "p0run1" otherwise; in an online race
 * (cBENewRaceInterface_newRace's cGamePath == kGAMEPATH_MULTIPLAYER) also on "p1rider" and "p1dashes". Then plays menu
 * sound 0xE (cSSXAudio_MenuSound) and calls cSSXAudio_SpeakPAEventStart on the sound system (cAudioInterface_bxAudio()). BE interface
 * 0 is fetched and unused.
 */
void cOVState_FREESTYLE_PREEVENT::onGainFocus(cUIState*)
{
    cUIState_onGainFocus(this);
    cBE::getBE()->getInterface(0);
    int* mode = (int*)SSXApp->GameModeMan;
    triggerTextFade("p0rider", "@TextPulseWhiteOrange");
    if (*mode == cGameModeMan::kHeat2) {
        triggerTextFade("p0dashes", "@TextPulseWhiteOrange");
    } else {
        triggerTextFade("p0run1", "@TextPulseWhiteOrange");
    }
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        triggerTextFade("p1rider", "@TextPulseWhiteOrange");
        triggerTextFade("p1dashes", "@TextPulseWhiteOrange");
    }
    cAudioInterface_bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
    cAudioInterface_bxAudio()->SpeakPAEventStart();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_MULTI_PREEVENT_onCreateScreen);
#ifdef SKIP_ASM
// self is a pause-menu UI state (no header yet): +0x10 its UI engine, +0x40 its screen.
struct cUIText;
extern unsigned short str_pct_s_Jam_b[];

static inline unsigned short* lookupString_1FC878(char* name)
{
    cFELocale* g = SSXApp->FELocale;
    return g->getStringByHash(GetHashValue32(name));
}

static inline int getField_1FC878(signed char* g, int off)
{
    return g[off];
}

static inline void* getObj_1FC878(cUIState* self, char* name)
{
    return self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Builds the two-player pre-event overlay: titles, both players' names, the objectives and the event record.
 *
 * Adds the "50multifs_pre" screen (kept in mpScreen) and the "OV_darkblue" backdrop, plays frame 0 of each and runs
 * cOVState_onCreateScreen. Reads cBENewRaceInterface_newRace's cGameMode, cGamePath and cGameEvent.
 *
 * "title1" reads kT_CMNStateMultiPlay (set twice). "title2" gets "<location> - <event>" ("%s - %s" through sprintf2;
 * the location from cBENewRaceInterface_getLocationName1, the event kT_cmnRaceCaps_b / kT_cmnSlopeCaps / kT_cmnBigAirCaps / kT_cmnPipeCaps for
 * cGameMode 5 / 1 / 2 / 3, kGAMEMODE_TIMECHALLENGE / _SLOPESTYLE / _BIGAIR / _HALFPIPE), or "<location> - Jam" for
 * cGameMode 6 (kGAMEMODE_PNTSCHALLENGE). Quirk: the "%s - %s" call passes only the location;
 * the event string reaches it because the compiler keeps it in $a3 (fine on the PS2, garbage elsewhere: the host's
 * hook quirk_preevent_title passes it, docs/port/QUIRKS.md). "name" gets
 * player 1 (the online player name cBENewPlayerInterface_getRiderName on game path 2, else cBECharacterInterface_getShortName of the first
 * human rider); "vs" gets kT_OVRCMNVs formatted with player 2's name, found the same way.
 *
 * For cGameMode 1-3 "obj2" and "bullet2" are shown with kT_OVRCMNCollPointAndMulti (slopestyle) or
 * kT_OVRCMNCollPointIcons, otherwise hidden; modes 2-3 hide "screendata1", modes 5-6 hide "screendata" and
 * "screendata1". "obj1" reads kT_HELPFirstToBottom for cGameEvent 4, else kT_OVRCMNBeatOppMaxTrick. For cGameEvent 4 or
 * 0 "topScoreLabel" reads kT_OVRCMNRecordTime and "topScore" the record as a time (formatMinutesSeconds); otherwise
 * kT_OVRCMNRecordScore and the record with "%d". The record is cBEScoreInterface_getCurrentHighScore on BE interface 8.
 */
void cOVState_MULTI_PREEVENT::onCreateScreen()
{
    unsigned short title[0x38];
    unsigned short line[104];
    char rider[0x20];
    unsigned short label[304];
    char num[0x20];
    cOVState* overlay = (cOVState*)this;
    cUIEngine* eng = overlay->mpEngine;
    cUIScreen* scr = (cUIScreen*)eng->addScreenByHashName(this, GetHashValue32("50multifs_pre"), 0);
    overlay->mpScreen = scr;
    if (scr != 0)
        scr->playFrame(0, 0);
    eng = overlay->mpEngine;
    scr = (cUIScreen*)eng->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (scr != 0)
        scr->playFrame(0, 0);
    cOVState::onCreateScreen();
    signed char* gs = (signed char*)&cBENewRaceInterface_newRace;
    cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    void* iface0 = cBE::getBE()->getInterface(0);
    cBECharacterInterface* iface2 = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
    void* iface8 = cBE::getBE()->getInterface(8);
    int mode4A = getField_1FC878(gs, 74);
    int mode48 = getField_1FC878(gs, 72);
    cUIText* widget = (cUIText*)getObj_1FC878(overlay, "title1");
    widget->setUnicodeStringByID(GetHashValue32("kT_CMNStateMultiPlay"));
    widget = (cUIText*)getObj_1FC878(overlay, "title2");
    strcpy3(title, cBENewRaceInterface_getLocationName1(iface0));
    unsigned short* str = 0;
    switch (getField_1FC878(gs, 72))
    {
    case kGAMEMODE_TIMECHALLENGE:
        str = lookupString_1FC878("kT_cmnRaceCaps");
        break;
    case kGAMEMODE_SLOPESTYLE:
        str = lookupString_1FC878("kT_cmnSlopeCaps");
        break;
    case kGAMEMODE_BIGAIR:
        str = lookupString_1FC878("kT_cmnBigAirCaps");
        break;
    case kGAMEMODE_HALFPIPE:
        str = lookupString_1FC878("kT_cmnPipeCaps");
        break;
    }
    unsigned short* lineFmt = str_pct_s_pct_s_k;
    if (mode48 == kGAMEMODE_PNTSCHALLENGE)
        sprintf2(line, str_pct_s_Jam_b, title, str);
    else if (!PC_HOOK_HANDLED(quirk_preevent_title, line, lineFmt, title, str))
        sprintf2(line, lineFmt, title);
    widget->setUnicodeString(line);
    widget = (cUIText*)getObj_1FC878(overlay, "name");
    if (getField_1FC878((signed char*)&cBENewRaceInterface_newRace, 73) == kGAMEPATH_MULTIPLAYER)
        widget->setAsciiString(iface1->getRiderName(0));
    else
        widget->setAsciiString((char*)iface2->getShortName(iface1->getHumanRider(false)));
    cUIText* status = (cUIText*)getObj_1FC878(overlay, "obj1");
    if (mode48 >= 1 && mode48 <= 3)
    {
        showObjSafe("obj2");
        showObjSafe("bullet2");
        widget = (cUIText*)getObj_1FC878(overlay, "obj2");
        if (mode48 == kGAMEMODE_SLOPESTYLE)
            widget->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCollPointAndMulti"));
        else
            widget->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCollPointIcons"));
    }
    else
    {
        hideObjSafe("obj2");
        hideObjSafe("bullet2");
    }
    widget = (cUIText*)getObj_1FC878(overlay, "title1");
    widget->setUnicodeStringByID(GetHashValue32("kT_CMNStateMultiPlay"));
    if (getField_1FC878((signed char*)&cBENewRaceInterface_newRace, 73) == kGAMEPATH_MULTIPLAYER)
        strcpy(rider, iface1->getRiderName(1));
    else
        strcpy(rider, (char*)iface2->getShortName(iface1->getHumanRider(true)));
    unsigned short* fmt = lookupString_1FC878("kT_OVRCMNVs");
    sprintf1(label, fmt, rider);
    ((cUIText*)getObj_1FC878(overlay, "vs"))->setUnicodeString(label);
    if (mode48 >= 2 && mode48 <= 3)
    {
        hideObjSafe("screendata1");
    }
    else if (mode48 >= 5 && mode48 <= 6)
    {
        hideObjSafe("screendata");
        hideObjSafe("screendata1");
    }
    if (mode4A == kGAMEEVENT_RIVALTIME)
        status->setUnicodeStringByID(GetHashValue32("kT_HELPFirstToBottom"));
    else
        status->setUnicodeStringByID(GetHashValue32("kT_OVRCMNBeatOppMaxTrick"));
    widget = (cUIText*)getObj_1FC878(overlay, "topScoreLabel");
    if (mode4A == kGAMEEVENT_RIVALTIME || mode4A == kGAMEEVENT_RACE)
    {
        widget->setUnicodeStringByID(GetHashValue32("kT_OVRCMNRecordTime"));
        void* record = cBEScoreInterface_getCurrentHighScore(iface8, 0);
        widget = (cUIText*)getObj_1FC878(overlay, "topScore");
        widget->setAsciiString(formatMinutesSeconds(record));
    }
    else
    {
        widget->setUnicodeStringByID(GetHashValue32("kT_OVRCMNRecordScore"));
        void* record = cBEScoreInterface_getCurrentHighScore(iface8, 0);
        widget = (cUIText*)getObj_1FC878(overlay, "topScore");
        sprintf(num, "%d", record);
        widget->setAsciiString(num);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_MULTI_PREEVENT_onGainTransition);
#ifdef SKIP_ASM
// mPosition is copied through this constructed vector: a plain t3Vector temporary grows the frame against retail.
struct sVec3_1FCEC0
{
    float x, y, z;
    sVec3_1FCEC0() {}
    sVec3_1FCEC0(float a, float b, float c) : x(a), y(b), z(c) {}
};

/**
 * Shifts the two-player pre-event overlay's groups for the event kind when its transition starts.
 *
 * Only when @p msg is nonzero. For cGameMode (cBENewRaceInterface_newRace, newRace.cGameMode) kGAMEMODE_BIGAIR or
 * kGAMEMODE_HALFPIPE it moves "screendata" 130 units right; for kGAMEMODE_TIMECHALLENGE or kGAMEMODE_PNTSCHALLENGE it
 * moves "vsGroup" by +40 and "objectives" by +67 on y and "topScoreGroup" by -48 on y (the
 * object's mPosition). BE interface 0 is fetched and unused.
 *
 * @param msg  nonzero on the transition the layout is applied for (the first-time flag)
 * @return always false
 */
bool cOVState_MULTI_PREEVENT::onGainTransition(bool msg)
{
    if (msg != 0)
    {
    cBE::getBE()->getInterface(0);
    int mode = cBENewRaceInterface_newRace.cGameMode;
    if (mode == kGAMEMODE_BIGAIR || mode == kGAMEMODE_HALFPIPE)
    {
        cUIThing* group = mpScreen->getObjectByHashName(GetHashValue32("screendata"));
        sVec3_1FCEC0 position = *(sVec3_1FCEC0*)&group->mPosition;
        *(sVec3_1FCEC0*)&group->mPosition = sVec3_1FCEC0(position.x + 130.0f, position.y, position.z);
    }
    else if (mode == kGAMEMODE_TIMECHALLENGE || mode == kGAMEMODE_PNTSCHALLENGE)
    {
        cUIThing* group = mpScreen->getObjectByHashName(GetHashValue32("vsGroup"));
        sVec3_1FCEC0 position = *(sVec3_1FCEC0*)&group->mPosition;
        *(sVec3_1FCEC0*)&group->mPosition = sVec3_1FCEC0(position.x, position.y + 40.0f, position.z);
        group = mpScreen->getObjectByHashName(GetHashValue32("objectives"));
        position = *(sVec3_1FCEC0*)&group->mPosition;
        *(sVec3_1FCEC0*)&group->mPosition = sVec3_1FCEC0(position.x, position.y + 67.0f, position.z);
        group = mpScreen->getObjectByHashName(GetHashValue32("topScoreGroup"));
        position = *(sVec3_1FCEC0*)&group->mPosition;
        *(sVec3_1FCEC0*)&group->mPosition = sVec3_1FCEC0(position.x, position.y - 48.0f, position.z);
    }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_MULTI_PREEVENT_onGainFocus);
#ifdef SKIP_ASM
/**
 * Gains focus on the two-player pre-event overlay: starts the online overlay timeout and plays its menu sound.
 *
 * Runs cUIState_onGainFocus, sets cGameComm_mGameComm's mOverlayTimeout to 1200 frames when there is a link
 * (cOVState_MULTI_PREEVENT_onUpdate closes the overlay when it runs out) and plays menu sound 0xE (cSSXAudio_MenuSound).
 */
void cOVState_MULTI_PREEVENT::onGainFocus(cUIState*)
{
    cUIState_onGainFocus(this);
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->mOverlayTimeout = 1200;
    }
    cAudioInterface_bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_MULTI_PREEVENT_onLoseFocus);
#ifdef SKIP_ASM
/**
 * Loses focus on the two-player pre-event overlay: stops the online overlay timeout and calls cSSXAudio_StartEventWithNoStartGate.
 *
 * Sets cGameComm_mGameComm's mOverlayTimeout to -1 when there is a link, then calls cSSXAudio_StartEventWithNoStartGate on the sound system
 * (cAudioInterface_bxAudio()).
 */
void cOVState_MULTI_PREEVENT::onLoseFocus(cUIState*)
{
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->mOverlayTimeout = -1;
    }
    if (!PC_HOOK_HANDLED(event_music, 0)) // PC: a later drop-in heat's song starts at its GO (pc/net/dropin.cpp)
        cAudioInterface_bxAudio()->StartEventWithNoStartGate();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_MULTI_PREEVENT_onUpdate);
#ifdef SKIP_ASM
/**
 * Updates the two-player pre-event overlay and closes it when the online overlay timeout runs out.
 *
 * Runs cOVState_onUpdate; when cGameComm_mGameComm exists and its mOverlayTimeout has counted down to 0, sets it to -1
 * and cOVStateManager_mStatus to 1 (go to the next overlay).
 */
void cOVState_MULTI_PREEVENT::onUpdate()
{
    cOVState::onUpdate();
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0 && gameComm->mOverlayTimeout == 0) {
        gameComm->mOverlayTimeout = -1;
        cOVStateManager_mStatus = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", getPeakChallengeEventName);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Looks up a localized string by the hash of its key (SSXApp->FELocale's virtual slot 4).
static inline unsigned short* sendHash_1FD190(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}
/**
 * Returns the localized name of a peak challenge event.
 *
 * Looks up the string through SSXApp->FELocale's virtual slot 4 by the hash of its key: 6 kT_EventPk1Race_b, 7
 * kT_EventPk2Race_b, 8 kT_EventAllPeakRace_b, 9 kT_EventPk1Jam_b, 10 kT_EventPk2Jam_b, 11 kT_EventAllPeakJam_b. The map
 * template (cUITemplate_MAP_setupMenus, cUITemplate_MAP_setupPeakGoals), cOVState_REWARDS_onGainTransition,
 * cOVState_TOPTIMES_onCreateScreen and cOVState_CHALLENGE_PREEVENT_onGainTransition use it.
 *
 * @param id  the event id, kGAMEEVENT_TIME_PEAK1 to kGAMEEVENT_POINTS_PEAK3 (cBENewRaceInterface_newRace's cGameEvent)
 * @return the 16-bit string, or 0 for any other id
 */
extern "C" unsigned short* getPeakChallengeEventName(int id)
{
    switch (id) {
    case kGAMEEVENT_TIME_PEAK1: return sendHash_1FD190("kT_EventPk1Race");
    case kGAMEEVENT_TIME_PEAK2: return sendHash_1FD190("kT_EventPk2Race");
    case kGAMEEVENT_TIME_PEAK3: return sendHash_1FD190("kT_EventAllPeakRace");
    case kGAMEEVENT_POINTS_PEAK1: return sendHash_1FD190("kT_EventPk1Jam");
    case kGAMEEVENT_POINTS_PEAK2: return sendHash_1FD190("kT_EventPk2Jam");
    case kGAMEEVENT_POINTS_PEAK3: return sendHash_1FD190("kT_EventAllPeakJam");
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_CHALLENGE_PREEVENT_onCreateScreen);
#ifdef SKIP_ASM
/**
 * Builds the rival-challenge pre-event overlay's screens.
 *
 * Adds the "68rival_pre" screen (kept in mpScreen) and the "OV_darkblue" backdrop, plays frame 0 of each, runs
 * cOVState_onCreateScreen and plays menu sound 0xE (cSSXAudio_MenuSound). The texts are filled in by cOVState_CHALLENGE_PREEVENT_onGainTransition.
 */
void cOVState_CHALLENGE_PREEVENT::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("68rival_pre"), 0);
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
    cAudioInterface_bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_CHALLENGE_PREEVENT_onGainTransition);
#ifdef SKIP_ASM
extern "C" int cBERewardInterface_isPeakLocked(void* iface, int a1, int a2);
extern "C" void* fptoui(float x);
// strcpy3 returns dst (the unit declares it void)

static inline unsigned short* lookupString_1FD320(char* name)
{
    cFELocale* g = SSXApp->FELocale;
    return g->getStringByHash(GetHashValue32(name));
}

static inline int getField_1FD320(signed char* g, int off)
{
    return g[off];
}

static inline void* getObj_1FD320(cUIState* self, char* name)
{
    return self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Fills the rival-challenge pre-event overlay's texts when its transition starts: title, challenger, objectives and
 * target.
 *
 * Only when @p firstTime is nonzero. Works from cBENewRaceInterface_newRace's cGameEvent (4 kGAMEEVENT_RIVALTIME, 5
 * kGAMEEVENT_RIVALPOINTS, 6-8 kGAMEEVENT_TIME_PEAK1-3, 9-11 kGAMEEVENT_POINTS_PEAK1-3). "name" first gets the player's
 * short character name, then (wrapped) the challenge line: kT_OVRCMNChallengeBy (events 4-5), kT_HELPChalPeakRace (6-8)
 * or kT_HELPChalPeakJam (9-11) formatted with the rival's name (cBECharacterInterface_getShortNameByCharacter of cBENewRaceInterface_getRival), which replaces it.
 * "title1" reads kT_TITLERivalChallenge; "title2" gets "<location> - <kT_cmnRaceCaps_b>" (event 4), "<location> - Jam"
 * (5) or the event name getPeakChallengeEventName (6-11).
 *
 * Objectives ("obj1", "obj2"): event 4 kT_HELPFirstToBottom and kT_HELPBeatChallengePeakRace, event 5
 * kT_HELPGetToBottomPoints and kT_HELPBeatChallPeakJam; both hide "obj2" and "bullet2" on kGAMEPATH_SINGLEEVENT or when
 * the peak event (6-8 for race, 9-11 for jam) of the current location (kLOCATION_ABC1, kLOCATION_DBC2, kLOCATION_EBC3)
 * is already unlocked
 * (cBENewPlayerInterface_isEventLocked), and hide "timescoretobeat". Events 6-8 show "<Time to beat:> <time>"
 * (kT_OVRCMNTimeToBeatColon and SSXApp->GameModeMan's uiTimeLimit / 60 as a time string, formatMinutesSeconds), with
 * kT_HELPRaceToBottom and kT_HELPBeatPostedTime, or kT_HELPBeatPostedTimePass while that peak (1 for event 6, 2 for
 * event 7) is still locked for the player (cBERewardInterface_isPeakLocked on BE interface 13; event 8 always uses the plain text).
 * Events 9-11 do the same with kT_OVRCMNScoreToBeatColon and uiPointTarget, kT_HELPMakeWayDnSlope and
 * kT_HELPBeatPostedScore(Pass).
 *
 * @param firstTime  nonzero on the transition the texts are filled for (the first-time flag)
 * @return always false
 */
bool cOVState_CHALLENGE_PREEVENT::onGainTransition(bool firstTime)
{
    unsigned short out[304];
    unsigned short fmt[0x18];
    unsigned short title[0x18];
    unsigned short name[0x20];
    unsigned short line[400];
    unsigned short num[0x20];
    unsigned short text[304];
    if (firstTime != 0) {
        cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        cBENewRaceInterface* iface0 = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
        cBECharacterInterface* iface2 = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
        void* iface13 = cBE::getBE()->getInterface(13);
        cGameModeMan* stats = SSXApp->GameModeMan;
        int mode = getField_1FD320((signed char*)&cBENewRaceInterface_newRace, 74);
        cUIText* widget = (cUIText*)getObj_1FD320(this, "name");
        widget->setAsciiString((char*)iface2->getShortName(iface1->getHumanRider(false)));
        widget = (cUIText*)getObj_1FD320(this, "title2");
        switch (mode) {
        case kGAMEEVENT_RIVALTIME:
            strcpy3(title, cBENewRaceInterface_getLocationName1(iface0));
            strcpy3(fmt, "%s - %s");
            sprintf1(out, fmt, title, lookupString_1FD320("kT_cmnRaceCaps"));
            widget->setUnicodeString(out);
            break;
        case kGAMEEVENT_RIVALPOINTS:
            strcpy3(title, cBENewRaceInterface_getLocationName1(iface0));
            strcpy3(fmt, (char*)str_pct_s_Jam_b);
            sprintf1(out, fmt, title);
            widget->setUnicodeString(out);
            break;
        case kGAMEEVENT_TIME_PEAK1:
        case kGAMEEVENT_TIME_PEAK2:
        case kGAMEEVENT_TIME_PEAK3:
        case kGAMEEVENT_POINTS_PEAK1:
        case kGAMEEVENT_POINTS_PEAK2:
        case kGAMEEVENT_POINTS_PEAK3:
            widget->setUnicodeString(getPeakChallengeEventName(mode));
            break;
        }
        cUIText* statusA = (cUIText*)getObj_1FD320(this, "obj1");
        cUIText* statusB = (cUIText*)getObj_1FD320(this, "obj2");
        widget = (cUIText*)getObj_1FD320(this, "title1");
        widget->setUnicodeStringByID(GetHashValue32("kT_TITLERivalChallenge"));
        strcpy3(name, (char*)iface2->getShortNameByCharacter(iface0->getRival(), 0));
        unsigned short* lineFmt;
        if (mode >= 4 && mode <= 5)
            lineFmt = lookupString_1FD320("kT_OVRCMNChallengeBy");
        else if (mode >= 6 && mode <= 8)
            lineFmt = lookupString_1FD320("kT_HELPChalPeakRace");
        else
            lineFmt = lookupString_1FD320("kT_HELPChalPeakJam");
        sprintf1(line, lineFmt, name);
        ((cUIText*)getObj_1FD320(this, "name"))->setUnicodeStringWrap(line);
        switch (mode) {
        case kGAMEEVENT_RIVALTIME:
            statusA->setUnicodeStringByID(GetHashValue32("kT_HELPFirstToBottom"));
            statusB->setUnicodeStringByID(GetHashValue32("kT_HELPBeatChallengePeakRace"));
            if (getField_1FD320((signed char*)&cBENewRaceInterface_newRace, 73) == kGAMEPATH_SINGLEEVENT
                || (iface0->getLocationID() == kLOCATION_ABC1
                    && !iface1->isEventLocked(0, cBELibrary_getCharacterID(0), 6))
                || (iface0->getLocationID() == kLOCATION_DBC2
                    && !iface1->isEventLocked(0, cBELibrary_getCharacterID(0), 7))
                || (iface0->getLocationID() == kLOCATION_EBC3
                    && !iface1->isEventLocked(0, cBELibrary_getCharacterID(0), 8))) {
                hideObjSafe("obj2");
                hideObjSafe("bullet2");
            }
            hideObjSafe("timescoretobeat");
            break;
        case kGAMEEVENT_RIVALPOINTS:
            statusA->setUnicodeStringByID(GetHashValue32("kT_HELPGetToBottomPoints"));
            statusB->setUnicodeStringByID(GetHashValue32("kT_HELPBeatChallPeakJam"));
            if (getField_1FD320((signed char*)&cBENewRaceInterface_newRace, 73) == kGAMEPATH_SINGLEEVENT
                || (iface0->getLocationID() == kLOCATION_ABC1
                    && !iface1->isEventLocked(0, cBELibrary_getCharacterID(0), 9))
                || (iface0->getLocationID() == kLOCATION_DBC2
                    && !iface1->isEventLocked(0, cBELibrary_getCharacterID(0), 10))
                || (iface0->getLocationID() == kLOCATION_EBC3
                    && !iface1->isEventLocked(0, cBELibrary_getCharacterID(0), 11))) {
                hideObjSafe("obj2");
                hideObjSafe("bullet2");
            }
            hideObjSafe("timescoretobeat");
            break;
        case kGAMEEVENT_TIME_PEAK1:
        case kGAMEEVENT_TIME_PEAK2:
        case kGAMEEVENT_TIME_PEAK3: {
            widget = (cUIText*)getObj_1FD320(this, "timescoretobeat");
            float mins = (float)stats->uiTimeLimit * (1.0f / 60.0f);
            void* wholeSeconds = fptoui(mins);
            strcpy3(num, formatMinutesSeconds(wholeSeconds));
            unsigned short* labelText = lookupString_1FD320("kT_OVRCMNTimeToBeatColon");
            strcpy3(title, "%s %s");
            sprintf1(text, title, labelText, num);
            widget->setUnicodeStringWrap(text);
            statusA->setUnicodeStringByID(GetHashValue32("kT_HELPRaceToBottom"));
            if (mode == kGAMEEVENT_TIME_PEAK3
                || (mode == kGAMEEVENT_TIME_PEAK2 && !cBERewardInterface_isPeakLocked(iface13, 0, 2))
                || (mode == kGAMEEVENT_TIME_PEAK1 && !cBERewardInterface_isPeakLocked(iface13, 0, 1)))
                statusB->setUnicodeStringByID(GetHashValue32("kT_HELPBeatPostedTime"));
            else
                statusB->setUnicodeStringByID(GetHashValue32("kT_HELPBeatPostedTimePass"));
            break;
        }
        case kGAMEEVENT_POINTS_PEAK1:
        case kGAMEEVENT_POINTS_PEAK2:
        case kGAMEEVENT_POINTS_PEAK3: {
            int n = (int)stats->uiPointTarget;
            unsigned short* labelText = lookupString_1FD320("kT_OVRCMNScoreToBeatColon");
            strcpy3(title, "%s %d");
            sprintf1(num, title, labelText, n);
            ((cUIText*)getObj_1FD320(this, "timescoretobeat"))->setUnicodeStringWrap(num);
            statusA->setUnicodeStringByID(GetHashValue32("kT_HELPMakeWayDnSlope"));
            if (mode == kGAMEEVENT_POINTS_PEAK3
                || (mode == kGAMEEVENT_POINTS_PEAK2 && !cBERewardInterface_isPeakLocked(iface13, 0, 2))
                || (mode == kGAMEEVENT_POINTS_PEAK1 && !cBERewardInterface_isPeakLocked(iface13, 0, 1)))
                statusB->setUnicodeStringByID(GetHashValue32("kT_HELPBeatPostedScore"));
            else
                statusB->setUnicodeStringByID(GetHashValue32("kT_HELPBeatPostedScorePass"));
            break;
        }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_CHALLENGE_PREEVENT_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Answers the rival-challenge pre-event overlay's menu events: feedback 0x101 (animation and sound) for kONNEXT,
 * else 0.
 *
 * @param menu  the menu (unused)
 * @param event  the menu event (tUIMenuEvent)
 * @return 0x101 for kONNEXT, 0 otherwise
 */
int cOVState_CHALLENGE_PREEVENT::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", cOVState_CHALLENGE_PREEVENT_onWidgetEvent);
#ifdef SKIP_ASM
/**
 * Starts the rival challenge when the pre-event overlay's button is selected.
 *
 * On kONNEXT (select) with a widget: sets cOVStateManager_mStatus to 3 (close the overlay), sets mOverlayDone of
 * the current game state (SSXApp->Game->mCurrentState) to 1 as the overlay manager does to let the game state continue,
 * calls cSSXAudio_StartEventWithNoStartGate on the sound system (cAudioInterface_bxAudio()) and pops the top state of
 * the engine's state stack (cUIStateStack_pop(&mpEngine->mStateStack, 1)).
 *
 * @param widget  the widget the event is for; nothing happens when it is null
 * @param event  the widget event
 */
void cOVState_CHALLENGE_PREEVENT::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget != 0 && event == cUIState::kONNEXT) {
        cOVStateManager_mStatus = 3;
        (((SSXApp)->Game)->mCurrentState)->mOverlayDone = 1;
        cAudioInterface_bxAudio()->StartEventWithNoStartGate();
        mpEngine->mStateStack.pop(1);
    }
}
#endif
