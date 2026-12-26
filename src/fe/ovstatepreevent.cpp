#include "common.h"
#include "ui/uithing.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uimenu.h"
#include "ui/uitext.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintcharacter.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "be/beintscore.h"
#include "be/belibrary.h"
#include "be/belocationid.h"
#include "fe/ovstate.h"
#include "fe/ovstatepreevent.h"
#include "fe/ovtemplatedialog.h"
#include "fe/ovstatemanager.h"
#include "fe/ovstatemap.h"
#include "fe/ovstatepause.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "online/gamecomm.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "util/bxps2memcard.h"
#include "util/locale.h"
#include "util/string16.h"
#include "bx/bxutil.h"
#include "libc.h"
#include "pc_hook.h"

#ifdef SKIP_ASM
enum { kOverlayTicks = 1200 };      // how long an overlay may stay in a network game
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onCreateScreen__22cOVState_HEAT_PREEVENT);
#ifdef SKIP_ASM
// Before a race: which heat it is, what the player has to do and who rides.
void cOVState_HEAT_PREEVENT::onCreateScreen()
{
    char name[0x20];
    unsigned short location[0x38];
    unsigned short line[104];
    char riderName[0xD0];
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("40race_pre"), 0);
    if (mpScreen != 0)
        mpScreen->playFrame(0, 0);
    cUIScreen* background = getEngine()->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (background != 0)
        background->playFrame(0, 0);
    cOVTemplate_Simple::onCreateScreen();
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    cGameModeMan* modeMan = SSXApp->getGameManager();
    int heat = modeMan->iHeatNum;
    int rider1 = player->getHumanRider(false);
    int rider2 = player->getHumanRider(true);
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("track_event"));
    strcpy3(location, newRace->getLocationName());
    unsigned short* eventName = SSXApp->getFELocale()->getString("kT_cmnRaceCaps");
    sprintf2(line, "%s - %s", location, eventName);
    text->setUnicodeString(line);

    hideObjSafe("tab_qualifier");
    hideObjSafe("tab_semifinal");
    hideObjSafe("tab_final");
    if (newRace->getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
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
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title"));
        if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER)
            text->setUnicodeStringByID(GetHashValue32("kT_CMNStateMultiPlay"));
        else
            text->setUnicodeStringByID(GetHashValue32("kT_CMNStateQuickPlay"));
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("objTextLine1"));
    if (heat == cGameModeMan::kHeat1)
        text->setUnicodeStringByID(GetHashValue32("kT_CMNRaceTop3SemiFinal"));
    else if (heat == cGameModeMan::kHeat2)
        text->setUnicodeStringByID(GetHashValue32("kT_OVRRaceObjectives20"));
    else
        text->setUnicodeStringByID(GetHashValue32("kT_OVRRaceObjectives15"));

    int numRiders = SSXApp->getGame()->getAI()->getNumRiders();
    for (int i = 0; i < 6; i++) {
        int characterID = modeMan->iCharacters[i];
        int cheatCharacterID = modeMan->iCheatCharacters[i];
        sprintf(name, "rider%d", i + 1);
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        if (i < numRiders) {
            if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER && i == rider1) {
                const char* shortName = character->getShortNameByCharacter(characterID, cheatCharacterID);
                sprintf(riderName, "%s (%s)", shortName, player->getRiderName(rider1));
                text->setAsciiString(riderName);
            } else if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER && i == rider2) {
                const char* shortName = character->getShortNameByCharacter(characterID, cheatCharacterID);
                sprintf(riderName, "%s (%s)", shortName, player->getRiderName(rider2));
                text->setAsciiString(riderName);
            } else {
                text->setAsciiString(character->getShortNameByCharacter(characterID, cheatCharacterID));
            }
        } else {
            text->setVisible(0);
        }
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("topTime"));
    text->setAsciiString(formatMinutesSeconds(score->getCurrentHighScore(0)));
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
    cAudioInterface::bxAudio()->SpeakPAEventStart();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onGainFocus__22cOVState_HEAT_PREEVENTP8cUIState);
#ifdef SKIP_ASM
// The players' own rows pulse. In a network game the overlay stays 20 seconds at most.
void cOVState_HEAT_PREEVENT::onGainFocus(cUIState* pPrevState)
{
    char name[32];
    cUIState::onGainFocus(pPrevState);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    sprintf(name, "rider%d", player->getHumanRider(false) + 1);
    triggerTextFade(name, "@TextPulseWhiteOrange");
    if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER) {
        sprintf(name, "rider%d", player->getHumanRider(true) + 1);
        triggerTextFade(name, "@TextPulseWhiteOrange");
    }
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->mOverlayTimeout = kOverlayTicks;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onLoseFocus__22cOVState_HEAT_PREEVENTP8cUIState);
#ifdef SKIP_ASM
void cOVState_HEAT_PREEVENT::onLoseFocus(cUIState*)
{
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->mOverlayTimeout = -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onUpdate__22cOVState_HEAT_PREEVENT);
#ifdef SKIP_ASM
void cOVState_HEAT_PREEVENT::onUpdate()
{
    cOVState::onUpdate();
    if (cGameComm_mGameComm != 0 && cGameComm_mGameComm->mOverlayTimeout == 0) {
        cGameComm_mGameComm->mOverlayTimeout = -1;
        cOVStateManager::mStatus = kOVSTATUS_GOTONEXT;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onCreateScreen__27cOVState_FREESTYLE_PREEVENT);
#ifdef SKIP_ASM
// Before a scored event: which heat it is, what the player has to do, the three best of the others so far and the
// player's own row. (From peak3project's fork.)
void cOVState_FREESTYLE_PREEVENT::onCreateScreen()
{
    unsigned short location[0x38];
    unsigned short line[104];
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("41freestyle_pre"), 0);
    if (mpScreen != 0)
        mpScreen->playFrame(0, 0);
    cUIScreen* background = getEngine()->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (background != 0)
        background->playFrame(0, 0);
    cOVTemplate_Simple::onCreateScreen();
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    cGameModeMan* modeMan = SSXApp->getGameManager();
    int heat = modeMan->iHeatNum;
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("track_event"));
    strcpy3(location, newRace->getLocationName());
    unsigned short* eventName = 0;
    switch (newRace->getGameMode()) {
    case kGAMEMODE_SLOPESTYLE:
        eventName = SSXApp->getFELocale()->getString("kT_cmnSlopeCaps");
        break;
    case kGAMEMODE_BIGAIR:
        eventName = SSXApp->getFELocale()->getString("kT_cmnBigAirCaps");
        break;
    case kGAMEMODE_HALFPIPE:
        eventName = SSXApp->getFELocale()->getString("kT_cmnPipeCaps");
        break;
    }
    sprintf2(line, "%s - %s", location, eventName);
    text->setUnicodeString(line);

    cUIText* goal1 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("objText1"));
    cUIText* goal2 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("objText2"));
    if (newRace->getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
        if (heat == cGameModeMan::kHeat1) {
            goal1->setUnicodeStringByID(GetHashValue32("kT_FSOBJ2HeatsQF"));
            goal2->setUnicodeStringByID(GetHashValue32("kT_FSOBJHeatsGrandTtl"));
        } else if (heat == cGameModeMan::kHeat2) {
            // What the player lacks for the third place, which is the last that goes on.
            int third = modeMan->getHeatScore(cGameModeMan::iCharRank[2], 0)
                        + modeMan->getHeatScore(cGameModeMan::iCharRank[2], 1);
            int points = third - modeMan->getHeatScore(player->getHumanRider(false), 0);
            if (points > 0) {
                unsigned short goal[800];
                unsigned short* format = SSXApp->getFELocale()->getString("kT_FSOBJEarnXpts");
                sprintf1(goal, format, points);
                goal1->setUnicodeString(goal);
            } else {
                goal1->setUnicodeStringByID(GetHashValue32("kT_CMNHELPEarnedEnoughPoints"));
            }
            goal2->setVisible(0);
            hideObjSafe("bullet1");
        } else {
            goal1->setUnicodeStringByID(GetHashValue32("kT_FSOBJFinalSolo"));
            goal2->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPlaceTop3Medal"));
        }
    } else {
        goal1->setUnicodeStringByID(GetHashValue32("kT_OVRCMNPlaceTop3Medal"));
        if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER)
            goal2->setVisible(0);
        else if (newRace->getGameMode() == kGAMEMODE_SLOPESTYLE)
            goal2->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCollPointAndMulti"));
        else
            goal2->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCollPointIcons"));
    }

    hideObjSafe("heat1_tab");
    hideObjSafe("heat2_tab");
    hideObjSafe("finalheat_tab");
    if (newRace->getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
        switch (heat) {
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
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title"));
        if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER)
            text->setUnicodeStringByID(GetHashValue32("kT_CMNStateMultiPlay"));
        else
            text->setUnicodeStringByID(GetHashValue32("kT_CMNStateQuickPlay"));
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("heat1"));
    if (newRace->getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
        if (heat >= cGameModeMan::kFinalHeat)
            text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNScoreColon"));
        else
            text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNHeat1"));
        if (heat == cGameModeMan::kHeat1 || heat == cGameModeMan::kFinalHeat) {
            hideObjSafe("column_secondrun");
            hideObjSafe("column_total");
        }
    } else {
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNScoreColon"));
        hideObjSafe("column_secondrun");
        hideObjSafe("column_total");
    }

    int place = 0;
    for (int i = 1; i < 4; i++, place++) {
        char name[0x20];
        char points[0x10];
        int rider = cGameModeMan::iCharRank[place];
        if (rider == player->getHumanRider(false)) {
            place++;
            rider = cGameModeMan::iCharRank[place];
        }
        sprintf(name, "rider_%d", i);
        cUIText* cell = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        if (cell != 0)
            cell->setAsciiString(
                    character->getShortNameByCharacter(modeMan->iCharacters[rider], modeMan->iCheatCharacters[rider]));
        sprintf(name, "run_1.%d", i);
        cell = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        if (cell != 0) {
            sprintf(points, "%d", modeMan->getHeatScore(rider, heat == cGameModeMan::kFinalHeat ? 2 : 0));
            cell->setAsciiString(points);
        }
        sprintf(name, "run_2.%d", i);
        cell = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        if (newRace->getGamePath() == kGAMEPATH_WORLDCIRCUIT && heat == cGameModeMan::kHeat2) {
            char totalName[0x20];
            char total[0x10];
            sprintf(points, "%d", modeMan->getHeatScore(rider, 1));
            cell->setAsciiString(points);
            sprintf(totalName, "total_%d", i);
            cell = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(totalName));
            int run1 = modeMan->getHeatScore(rider, 0);
            int run2 = modeMan->getHeatScore(rider, 1);
            sprintf(total, "%d", run1 + run2);
            cell->setAsciiString(total);
        } else {
            cell->setAsciiString("- - -");
        }
    }

    int rider = player->getHumanRider(false);
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("p0rider"));
    text->setAsciiString(
            character->getShortNameByCharacter(player->getRiderCharID(rider), player->getRiderCheatCharID(rider)));
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("p0run1"));
    if (newRace->getGamePath() == kGAMEPATH_WORLDCIRCUIT && heat == cGameModeMan::kHeat2) {
        char points[0x10];
        int run1 = modeMan->getHeatScore(player->getHumanRider(false), 0);
        sprintf(points, "%d", run1);
        text->setAsciiString(points);
    } else {
        text->setAsciiString("- - -");
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("p1rider"));
    if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER) {
        rider = player->getHumanRider(true);
        text->setAsciiString(
                character->getShortNameByCharacter(player->getRiderCharID(rider), player->getRiderCheatCharID(rider)));
    } else {
        text->setVisible(0);
        hideObjSafe("p1dashes");
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("topScore"));
    char points[0x10];
    int record = score->getCurrentHighScore(0);
    sprintf(points, "%d", record);
    text->setAsciiString(points);
    PC_HOOK(freestyle_preevent, this); // PC: a solo Freestyle's goal and clock (pc/tracks/freestyle.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onGainFocus__27cOVState_FREESTYLE_PREEVENTP8cUIState);
#ifdef SKIP_ASM
void cOVState_FREESTYLE_PREEVENT::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cGameModeMan* modeMan = SSXApp->getGameManager();
    triggerTextFade("p0rider", "@TextPulseWhiteOrange");
    if (modeMan->iHeatNum == cGameModeMan::kHeat2) {
        triggerTextFade("p0dashes", "@TextPulseWhiteOrange");
    } else {
        triggerTextFade("p0run1", "@TextPulseWhiteOrange");
    }
    if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER) {
        triggerTextFade("p1rider", "@TextPulseWhiteOrange");
        triggerTextFade("p1dashes", "@TextPulseWhiteOrange");
    }
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
    cAudioInterface::bxAudio()->SpeakPAEventStart();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onCreateScreen__23cOVState_MULTI_PREEVENT);
#ifdef SKIP_ASM
// Before an event for two: who rides against whom, for what, and the record.
void cOVState_MULTI_PREEVENT::onCreateScreen()
{
    unsigned short location[0x38];
    unsigned short line[104];
    char rider2Name[0x20];
    unsigned short versus[304];
    char points[0x20];
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("50multifs_pre"), 0);
    if (mpScreen != 0)
        mpScreen->playFrame(0, 0);
    cUIScreen* background = getEngine()->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (background != 0)
        background->playFrame(0, 0);
    cOVState::onCreateScreen();
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    int gameEvent = newRace->getGameEvent();
    int gameMode = newRace->getGameMode();
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title1"));
    text->setUnicodeStringByID(GetHashValue32("kT_CMNStateMultiPlay"));
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title2"));
    strcpy3(location, newRace->getLocationName());
    unsigned short* eventName = 0;
    switch (newRace->getGameMode()) {
    case kGAMEMODE_TIMECHALLENGE:
        eventName = SSXApp->getFELocale()->getString("kT_cmnRaceCaps");
        break;
    case kGAMEMODE_SLOPESTYLE:
        eventName = SSXApp->getFELocale()->getString("kT_cmnSlopeCaps");
        break;
    case kGAMEMODE_BIGAIR:
        eventName = SSXApp->getFELocale()->getString("kT_cmnBigAirCaps");
        break;
    case kGAMEMODE_HALFPIPE:
        eventName = SSXApp->getFELocale()->getString("kT_cmnPipeCaps");
        break;
    }
    // Retail's bug: the second call forgets eventName. On the PS2 it is still in the register of the fourth argument.
    const char* format = "%s - %s";
    if (gameMode == kGAMEMODE_PNTSCHALLENGE)
        sprintf2(line, "%s - Jam", location, eventName);
    else if (!PC_HOOK_HANDLED(quirk_preevent_title, line, (unsigned short*)format, location, eventName))
        sprintf2(line, format, location);
    text->setUnicodeString(line);

    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("name"));
    if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER)
        text->setAsciiString(player->getRiderName(0));
    else
        text->setAsciiString(character->getShortName(player->getHumanRider(false)));
    cUIText* goal1 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("obj1"));
    if (gameMode >= kGAMEMODE_SLOPESTYLE && gameMode <= kGAMEMODE_HALFPIPE) {
        showObjSafe("obj2");
        showObjSafe("bullet2");
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("obj2"));
        if (gameMode == kGAMEMODE_SLOPESTYLE)
            text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCollPointAndMulti"));
        else
            text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNCollPointIcons"));
    } else {
        hideObjSafe("obj2");
        hideObjSafe("bullet2");
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title1"));
    text->setUnicodeStringByID(GetHashValue32("kT_CMNStateMultiPlay"));
    if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER)
        strcpy(rider2Name, player->getRiderName(1));
    else
        strcpy(rider2Name, character->getShortName(player->getHumanRider(true)));
    unsigned short* versusFormat = SSXApp->getFELocale()->getString("kT_OVRCMNVs");
    sprintf1(versus, versusFormat, rider2Name);
    ((cUIText*)mpScreen->getObjectByHashName(GetHashValue32("vs")))->setUnicodeString(versus);

    if (gameMode >= kGAMEMODE_BIGAIR && gameMode <= kGAMEMODE_HALFPIPE) {
        hideObjSafe("screendata1");
    } else if (gameMode >= kGAMEMODE_TIMECHALLENGE && gameMode <= kGAMEMODE_PNTSCHALLENGE) {
        hideObjSafe("screendata");
        hideObjSafe("screendata1");
    }
    if (gameEvent == kGAMEEVENT_RIVALTIME)
        goal1->setUnicodeStringByID(GetHashValue32("kT_HELPFirstToBottom"));
    else
        goal1->setUnicodeStringByID(GetHashValue32("kT_OVRCMNBeatOppMaxTrick"));
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("topScoreLabel"));
    if (gameEvent == kGAMEEVENT_RIVALTIME || gameEvent == kGAMEEVENT_RACE) {
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNRecordTime"));
        int record = score->getCurrentHighScore(0);
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("topScore"));
        text->setAsciiString(formatMinutesSeconds(record));
    } else {
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNRecordScore"));
        int record = score->getCurrentHighScore(0);
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("topScore"));
        sprintf(points, "%d", record);
        text->setAsciiString(points);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onGainTransition__23cOVState_MULTI_PREEVENTb);
#ifdef SKIP_ASM
// Moves the parts of the screen into the places of the hidden ones.
bool cOVState_MULTI_PREEVENT::onGainTransition(bool bFirstTime)
{
    if (bFirstTime) {
        cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
        int gameMode = newRace->getGameMode();
        if (gameMode == kGAMEMODE_BIGAIR || gameMode == kGAMEMODE_HALFPIPE) {
            cUIThing* group = mpScreen->getObjectByHashName(GetHashValue32("screendata"));
            t3Vector position;
            group->getPosition(position);
            group->setPosition(t3Vector(position.x + 130.0f, position.y, position.z));
        } else if (gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_PNTSCHALLENGE) {
            cUIThing* group = mpScreen->getObjectByHashName(GetHashValue32("vsGroup"));
            t3Vector position;
            group->getPosition(position);
            group->setPosition(t3Vector(position.x, position.y + 40.0f, position.z));
            group = mpScreen->getObjectByHashName(GetHashValue32("objectives"));
            group->getPosition(position);
            group->setPosition(t3Vector(position.x, position.y + 67.0f, position.z));
            group = mpScreen->getObjectByHashName(GetHashValue32("topScoreGroup"));
            group->getPosition(position);
            group->setPosition(t3Vector(position.x, position.y - 48.0f, position.z));
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onGainFocus__23cOVState_MULTI_PREEVENTP8cUIState);
#ifdef SKIP_ASM
void cOVState_MULTI_PREEVENT::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->mOverlayTimeout = kOverlayTicks;
    }
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onLoseFocus__23cOVState_MULTI_PREEVENTP8cUIState);
#ifdef SKIP_ASM
void cOVState_MULTI_PREEVENT::onLoseFocus(cUIState*)
{
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->mOverlayTimeout = -1;
    }
    if (!PC_HOOK_HANDLED(event_music, 0)) // PC: a later drop-in heat's song starts at its GO (pc/net/dropin.cpp)
        cAudioInterface::bxAudio()->StartEventWithNoStartGate();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onUpdate__23cOVState_MULTI_PREEVENT);
#ifdef SKIP_ASM
void cOVState_MULTI_PREEVENT::onUpdate()
{
    cOVState::onUpdate();
    if (cGameComm_mGameComm != 0 && cGameComm_mGameComm->mOverlayTimeout == 0) {
        cGameComm_mGameComm->mOverlayTimeout = -1;
        cOVStateManager::mStatus = kOVSTATUS_GOTONEXT;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", getPeakChallengeEventName);
#ifdef SKIP_ASM
// (From peak3project's fork.)
extern "C" unsigned short* getPeakChallengeEventName(int gameEvent)
{
    switch (gameEvent) {
    case kGAMEEVENT_TIME_PEAK1:
        return SSXApp->getFELocale()->getString("kT_EventPk1Race");
    case kGAMEEVENT_TIME_PEAK2:
        return SSXApp->getFELocale()->getString("kT_EventPk2Race");
    case kGAMEEVENT_TIME_PEAK3:
        return SSXApp->getFELocale()->getString("kT_EventAllPeakRace");
    case kGAMEEVENT_POINTS_PEAK1:
        return SSXApp->getFELocale()->getString("kT_EventPk1Jam");
    case kGAMEEVENT_POINTS_PEAK2:
        return SSXApp->getFELocale()->getString("kT_EventPk2Jam");
    case kGAMEEVENT_POINTS_PEAK3:
        return SSXApp->getFELocale()->getString("kT_EventAllPeakJam");
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onCreateScreen__27cOVState_CHALLENGE_PREEVENT);
#ifdef SKIP_ASM
void cOVState_CHALLENGE_PREEVENT::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("68rival_pre"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cUIScreen* background = getEngine()->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (background != 0) {
        background->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onGainTransition__27cOVState_CHALLENGE_PREEVENTb);
#ifdef SKIP_ASM
// Fills the screen: who challenges the player to what, the time or score to beat, and what a win brings: the peak's
// challenge, or the pass to the next peak, as long as it is still locked.
bool cOVState_CHALLENGE_PREEVENT::onGainTransition(bool bFirstTime)
{
    unsigned short line[304];
    unsigned short format[0x18];
    unsigned short buffer[0x18];
    unsigned short rivalName[0x20];
    unsigned short challenge[400];
    unsigned short target[0x20];
    unsigned short targetLine[304];
    if (bFirstTime) {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
        cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
        cBERewardInterface* reward = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
        cGameModeMan* modeMan = SSXApp->getGameManager();
        int gameEvent = newRace->getGameEvent();
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("name"));
        text->setAsciiString(character->getShortName(player->getHumanRider(false)));
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title2"));
        switch (gameEvent) {
        case kGAMEEVENT_RIVALTIME:
            strcpy3(buffer, newRace->getLocationName());
            strcpy3(format, "%s - %s");
            sprintf1(line, format, buffer, SSXApp->getFELocale()->getString("kT_cmnRaceCaps"));
            text->setUnicodeString(line);
            break;
        case kGAMEEVENT_RIVALPOINTS:
            strcpy3(buffer, newRace->getLocationName());
            strcpy3(format, "%s - Jam");
            sprintf1(line, format, buffer);
            text->setUnicodeString(line);
            break;
        case kGAMEEVENT_TIME_PEAK1:
        case kGAMEEVENT_TIME_PEAK2:
        case kGAMEEVENT_TIME_PEAK3:
        case kGAMEEVENT_POINTS_PEAK1:
        case kGAMEEVENT_POINTS_PEAK2:
        case kGAMEEVENT_POINTS_PEAK3:
            text->setUnicodeString(getPeakChallengeEventName(gameEvent));
            break;
        }
        cUIText* goal1 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("obj1"));
        cUIText* goal2 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("obj2"));
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title1"));
        text->setUnicodeStringByID(GetHashValue32("kT_TITLERivalChallenge"));
        strcpy3(rivalName, character->getShortNameByCharacter(newRace->getRival(), 0));
        unsigned short* challengeFormat;
        if (gameEvent >= kGAMEEVENT_RIVALTIME && gameEvent <= kGAMEEVENT_RIVALPOINTS)
            challengeFormat = SSXApp->getFELocale()->getString("kT_OVRCMNChallengeBy");
        else if (gameEvent >= kGAMEEVENT_TIME_PEAK1 && gameEvent <= kGAMEEVENT_TIME_PEAK3)
            challengeFormat = SSXApp->getFELocale()->getString("kT_HELPChalPeakRace");
        else
            challengeFormat = SSXApp->getFELocale()->getString("kT_HELPChalPeakJam");
        sprintf1(challenge, challengeFormat, rivalName);
        ((cUIText*)mpScreen->getObjectByHashName(GetHashValue32("name")))->setUnicodeStringWrap(challenge);

        switch (gameEvent) {
        case kGAMEEVENT_RIVALTIME:
            goal1->setUnicodeStringByID(GetHashValue32("kT_HELPFirstToBottom"));
            goal2->setUnicodeStringByID(GetHashValue32("kT_HELPBeatChallengePeakRace"));
            if (newRace->getGamePath() == kGAMEPATH_SINGLEEVENT
                || (newRace->getLocationID() == kLOCATION_ABC1
                    && !player->isEventLocked(0, cBELibrary_getCharacterID(0), kGAMEEVENT_TIME_PEAK1))
                || (newRace->getLocationID() == kLOCATION_DBC2
                    && !player->isEventLocked(0, cBELibrary_getCharacterID(0), kGAMEEVENT_TIME_PEAK2))
                || (newRace->getLocationID() == kLOCATION_EBC3
                    && !player->isEventLocked(0, cBELibrary_getCharacterID(0), kGAMEEVENT_TIME_PEAK3))) {
                hideObjSafe("obj2");
                hideObjSafe("bullet2");
            }
            hideObjSafe("timescoretobeat");
            break;
        case kGAMEEVENT_RIVALPOINTS:
            goal1->setUnicodeStringByID(GetHashValue32("kT_HELPGetToBottomPoints"));
            goal2->setUnicodeStringByID(GetHashValue32("kT_HELPBeatChallPeakJam"));
            if (newRace->getGamePath() == kGAMEPATH_SINGLEEVENT
                || (newRace->getLocationID() == kLOCATION_ABC1
                    && !player->isEventLocked(0, cBELibrary_getCharacterID(0), kGAMEEVENT_POINTS_PEAK1))
                || (newRace->getLocationID() == kLOCATION_DBC2
                    && !player->isEventLocked(0, cBELibrary_getCharacterID(0), kGAMEEVENT_POINTS_PEAK2))
                || (newRace->getLocationID() == kLOCATION_EBC3
                    && !player->isEventLocked(0, cBELibrary_getCharacterID(0), kGAMEEVENT_POINTS_PEAK3))) {
                hideObjSafe("obj2");
                hideObjSafe("bullet2");
            }
            hideObjSafe("timescoretobeat");
            break;
        case kGAMEEVENT_TIME_PEAK1:
        case kGAMEEVENT_TIME_PEAK2:
        case kGAMEEVENT_TIME_PEAK3: {
            text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("timescoretobeat"));
            unsigned int seconds = (unsigned int)(modeMan->uiTimeLimit * (1.0f / 60.0f));
            strcpy3(target, formatMinutesSeconds(seconds));
            unsigned short* label = SSXApp->getFELocale()->getString("kT_OVRCMNTimeToBeatColon");
            strcpy3(buffer, "%s %s");
            sprintf1(targetLine, buffer, label, target);
            text->setUnicodeStringWrap(targetLine);
            goal1->setUnicodeStringByID(GetHashValue32("kT_HELPRaceToBottom"));
            if (gameEvent == kGAMEEVENT_TIME_PEAK3
                || (gameEvent == kGAMEEVENT_TIME_PEAK2 && !reward->isPeakLocked(0, 2))
                || (gameEvent == kGAMEEVENT_TIME_PEAK1 && !reward->isPeakLocked(0, 1)))
                goal2->setUnicodeStringByID(GetHashValue32("kT_HELPBeatPostedTime"));
            else
                goal2->setUnicodeStringByID(GetHashValue32("kT_HELPBeatPostedTimePass"));
            break;
        }
        case kGAMEEVENT_POINTS_PEAK1:
        case kGAMEEVENT_POINTS_PEAK2:
        case kGAMEEVENT_POINTS_PEAK3: {
            int points = modeMan->uiPointTarget;
            unsigned short* label = SSXApp->getFELocale()->getString("kT_OVRCMNScoreToBeatColon");
            strcpy3(buffer, "%s %d");
            sprintf1(target, buffer, label, points);
            ((cUIText*)mpScreen->getObjectByHashName(GetHashValue32("timescoretobeat")))->setUnicodeStringWrap(target);
            goal1->setUnicodeStringByID(GetHashValue32("kT_HELPMakeWayDnSlope"));
            if (gameEvent == kGAMEEVENT_POINTS_PEAK3
                || (gameEvent == kGAMEEVENT_POINTS_PEAK2 && !reward->isPeakLocked(0, 2))
                || (gameEvent == kGAMEEVENT_POINTS_PEAK1 && !reward->isPeakLocked(0, 1)))
                goal2->setUnicodeStringByID(GetHashValue32("kT_HELPBeatPostedScore"));
            else
                goal2->setUnicodeStringByID(GetHashValue32("kT_HELPBeatPostedScorePass"));
            break;
        }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onWidgetMenu__27cOVState_CHALLENGE_PREEVENTP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cOVState_CHALLENGE_PREEVENT::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? cUIMenu::kREPLY_DEFAULT : cUIMenu::kREPLY_NOTHING;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatepreevent", onWidgetEvent__27cOVState_CHALLENGE_PREEVENTP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_CHALLENGE_PREEVENT::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget != 0 && event == kONNEXT) {
        cOVStateManager::mStatus = kOVSTATUS_PURGENORMAL;
        SSXApp->getGame()->getCurrentStateInstance()->mOverlayDone = 1;
        cAudioInterface::bxAudio()->StartEventWithNoStartGate();
        getEngine()->mStateStack.pop(1);
    }
}
#endif
