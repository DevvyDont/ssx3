#include "common.h"
#include "ui/uithing.h"
#include "ui/uimenu.h"
#include "ui/uistate.h"
#include "ui/uiinput.h"
#include "ui/uitext.h"
#include "ui/uitextscroll.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "ui/uiscreen.h"
#include "main/gamemode.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "util/string16.h"
#include "util/bxps2memcard.h"
#include "be/be.h"
#include "be/beintreward.h"
#include "be/beintscore.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "be/beintcharacter.h"
#include "be/beintplayer.h"
#include "fe/ovstate.h"
#include "fe/ovstateeventresults.h"
#include "fe/ovstatemanager.h"
#include "fe/ovstatemap.h"
#include "fe/ovstatepause.h"
#include "sound/ssxaudio.h"
#include "sound/audiointerface.h"
#include "bx/appman.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "online/gamecomm.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "replay/replay.h"
#include "libc.h"
#include "pc_hook.h"

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__23cOVState_HEAT_STANDINGS);
#ifdef SKIP_ASM
// Freestyle between the heats: a row per rider with the runs and their total, whether the player goes on, and what
// to do next.
void cOVState_HEAT_STANDINGS::onCreateScreen()
{
    unsigned short location[0x38];
    unsigned short line[104];
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("42freestyle_standings"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cUIScreen* background = getEngine()->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (background != 0) {
        background->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    // PC: online, between a match's heats: the career's heat standings with the match's (pc/net/match.cpp)
    if (PC_HOOK_HANDLED(net_heat_standings, this))
        return;
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
    signed char gameMode = newRace->getGameMode();
    cGameModeMan* modeMan = SSXApp->getGameManager();
    int heat = modeMan->iHeatNum;
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("track_event"));
    strcpy3(location, newRace->getLocationName());
    unsigned short* eventName = 0;
    switch (gameMode) {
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

    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title"));
    switch (heat) {
    case cGameModeMan::kHeat1:
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQFHeat1Stand"));
        hideObjSafe("total");
        break;
    case cGameModeMan::kHeat2:
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQFHeat2Stand"));
        break;
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("heat1"));
    if (newRace->getGamePath() != kGAMEPATH_WORLDCIRCUIT) {
        text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNScoreColon"));
    }

    // The first heat was good enough for the final already: the second one falls away.
    int bSkipsHeat2 = 0;
    if (heat == cGameModeMan::kHeat1 && modeMan->iNextHeat == cGameModeMan::kFinalHeat) {
        bSkipsHeat2 = 1;
    }
    int rider1 = player->getHumanRider(false);
    int rider2 = player->getHumanRider(true);
    int bDNF = 0;
    {
        char name[32];
        char score[16];
        char total[32];
        for (int i = 1; i < modeMan->iNumberAI + 2; i++) {
            int rider = cGameModeMan::iCharRank[i - 1];
            sprintf(name, "rider_%d", i);
            int bGaveUp = 0;
            text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            if (i - 1 == modeMan->getRanking(rider1)) {
                if (cGameModeMan::bGiveUp[rider1]) {
                    bGaveUp = 1;
                } else {
                    bGaveUp = 0;
                }
            } else if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER && i - 1 == modeMan->getRanking(rider2)) {
                if (cGameModeMan::bGiveUp[rider2]) {
                    bGaveUp = 1;
                } else {
                    bGaveUp = 0;
                }
            }
            text->setAsciiString(
                    character->getShortNameByCharacter(modeMan->iCharacters[rider], modeMan->iCheatCharacters[rider]));

            sprintf(name, "run_1.%d", i);
            text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            if (bGaveUp && heat == cGameModeMan::kHeat1) {
                text->setAsciiString("DNF");
                bDNF = 1;
            } else {
                sprintf(score, "%d", modeMan->getHeatScore(rider, 0));
                text->setAsciiString(score);
            }

            sprintf(name, "run_2.%d", i);
            text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            sprintf(name, "total_%d", i);
            cUIText* totalText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            if (heat == cGameModeMan::kHeat2 || bSkipsHeat2) {
                if (bGaveUp) {
                    text->setAsciiString("DNF");
                    bDNF = 1;
                    totalText->setVisible(0);
                } else {
                    sprintf(score, "%d", modeMan->getHeatScore(rider, 1));
                    text->setAsciiString(score);
                    int sum = modeMan->getHeatScore(rider, 0) + modeMan->getHeatScore(rider, 1);
                    sprintf(total, "%d", sum);
                    totalText->setAsciiString(total);
                    if (i - 1 == modeMan->getRanking(rider1) && bSkipsHeat2) {
                        text->setAsciiString("- - -");
                    }
                }
            } else {
                text->setAsciiString("- - -");
                totalText->setVisible(0);
            }
        }

        // After the first heat a marker stands at the player's row.
        int markedPlace = -1;
        for (int i = 1; i < 7; i++) {
            sprintf(name, "help_current0%d", i);
            int place = modeMan->getRanking(player->getHumanRider(false));
            int row = place < 6 ? place : 5;
            if (heat == cGameModeMan::kHeat1 && row + 1 == i && !bDNF) {
                markedPlace = i;
                showObjSafe(name);
            } else {
                hideObjSafe(name);
            }
        }
        if (bSkipsHeat2) {
            sprintf(name, "help_current0%d", markedPlace);
            cUIText* marker = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            marker->setUnicodeStringByID(GetHashValue32("kT_CMNHELPEarnedEnoughPoints"));
        }
    }

    {
        int options[] = { kOPTION_NEXTHEAT, kOPTION_RESTART, kOPTION_REPLAY, kOPTION_RECORDS, kOPTION_QUIT };
        char name[32];
        hideObjSafe("help_advance");
        hideObjSafe("help_sorry");
        if (bDNF) {
            options[0] = kOPTION_GOTOMAP;
        } else if (heat == cGameModeMan::kHeat2) {
            if (modeMan->getRanking(player->getHumanRider(false)) < 3) {
                showObjSafe("help_advance");
            } else {
                showObjSafe("help_sorry");
                options[0] = kOPTION_GOTOMAP;
            }
        }
        for (int i = 0; i < 5; i++) {
            sprintf(name, "overlayOpt%d", i);
            cUIText* button = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
            if (button != 0) {
                if (i < 5) {
                    button->setUnicodeStringByID(GetHashValue32(overlayOptionTextIDs[options[i]]));
                    if (i == 0 && options[0] == kOPTION_NEXTHEAT && modeMan->iNextHeat == cGameModeMan::kFinalHeat) {
                        button->setUnicodeStringByID(GetHashValue32("kT_OVRCMNFinalRound"));
                    }
                    button->setMiscData(options[i]);
                } else {
                    button->setVisible(0);
                    button->setStatic(1);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onUpdate__23cOVState_HEAT_STANDINGS);
#ifdef SKIP_ASM
void cOVState_HEAT_STANDINGS::onUpdate()
{
    cOVState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onGainFocus__23cOVState_HEAT_STANDINGSP8cUIState);
#ifdef SKIP_ASM
// The player's own name and run pulse.
void cOVState_HEAT_STANDINGS::onGainFocus(cUIState* pPrevState)
{
    char name[32];
    cUIState::onGainFocus(pPrevState);
    // PC: online, between a match's heats: the match's standings, the local rider's row (pc/net/match.cpp)
    if (PC_HOOK_HANDLED(net_heat_standings_focus, this))
        return;
    cGameModeMan* modeMan = SSXApp->getGameManager();
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int heat = modeMan->iHeatNum;
    int row = modeMan->getRanking(player->getHumanRider(false)) + 1;
    if (row > 6) {
        row = 6;
    }
    sprintf(name, "rider_%d", row);
    triggerTextFade(name, "@TextPulseWhiteOrange");
    sprintf(name, "run_%d.%d", heat, row);
    triggerTextFade(name, "@TextPulseWhiteOrange");
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onInputBegin__23cOVState_HEAT_STANDINGSP8cUIInput);
#ifdef SKIP_ASM
// The pad that chooses Replay is the one that steers it.
bool cOVState_HEAT_STANDINGS::onInputBegin(cUIInput* input)
{
    enum { kReplayRow = 2 };
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("overlayMenu"));
    if (menu != 0) {
        if (menu->getSelectedIndex() == kReplayRow) {
            SSXApp->getGame()->getReplay()->setReplayPadNum(input->mPadNum);
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetMenu__23cOVState_HEAT_STANDINGSP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cOVState_HEAT_STANDINGS::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? cUIMenu::kREPLY_DEFAULT : cUIMenu::kREPLY_NOTHING;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__23cOVState_HEAT_STANDINGSP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_HEAT_STANDINGS::onWidgetEvent(cUIThing* button, unsigned int event)
{
    if (button != 0 && event == kONNEXT) {
        cOVStateManager::mMiscData = button->getMiscData();
        cOVStateManager::mStatus = kOVSTATUS_GOTONEXT;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__24cOVState_FINAL_STANDINGS);
#ifdef SKIP_ASM
void cOVState_FINAL_STANDINGS::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("43final_standings"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cUIScreen* background = getEngine()->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (background != 0) {
        background->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    doInit = 1;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onGainTransition__24cOVState_FINAL_STANDINGSb);
#ifdef SKIP_ASM
// Fills the screen the first time it comes up: the event, a row per rider, what the result means for the player, the
// medal and what to do next. (From peak3project's fork.)
bool cOVState_FINAL_STANDINGS::onGainTransition(bool)
{
    if (doInit != 0) {
        doInit = 0;
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
        cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
        cGameModeMan* modeMan = SSXApp->getGameManager();
        int heat = modeMan->iHeatNum;
        int gameMode = newRace->getGameMode();
        int gamePath = newRace->getGamePath();
        // Two rows only: the table moves up.
        if ((gameMode != kGAMEMODE_RACE && gamePath == kGAMEPATH_MULTIPLAYER)
            || (gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_PNTSCHALLENGE)) {
            cUIThing* table = mpScreen->getObjectByHashName(GetHashValue32("screenData"));
            table->setVisible(1);
            t3Vector pos;
            table->getPosition(pos);
            table->setPosition(t3Vector(pos.x, 200.0f, pos.z));
        }

        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("track_event"));
        unsigned short location[0x38];
        strcpy3(location, newRace->getLocationName());
        unsigned short* eventName = 0;
        switch (newRace->getGameMode()) {
        case kGAMEMODE_RACE:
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
        unsigned short title[104];
        const char* format = "%s - %s";     // (a variable: retail loads it before the test)
        if (gameMode == kGAMEMODE_PNTSCHALLENGE) {
            sprintf2(title, "%s - Jam", location);
        } else {
            sprintf2(title, format, location, eventName);
        }
        text->setUnicodeString(title);

        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title"));
        if (gamePath == kGAMEPATH_MULTIPLAYER) {
            text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNMultiPlayResults"));
        } else if (gamePath == kGAMEPATH_SINGLEEVENT) {
            text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNQuickPlayResults"));
        } else if (gameMode == kGAMEMODE_RACE) {
            switch (heat) {
            case cGameModeMan::kHeat1:
                text->setUnicodeStringByID(GetHashValue32("kT_OVRQualifierResults"));
                break;
            case cGameModeMan::kHeat2:
                text->setUnicodeStringByID(GetHashValue32("kT_OVRSemiFinalResults"));
                break;
            case cGameModeMan::kFinalHeat:
                text->setUnicodeStringByID(GetHashValue32("kT_OVRFinalResults"));
                break;
            }
        } else if (gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_PNTSCHALLENGE) {
            text->setUnicodeStringByID(GetHashValue32("kT_TITLERivalChallenge"));
        } else {
            text->setUnicodeStringByID(GetHashValue32("kT_OVRFinalResults"));
        }
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("finalScoreTime"));
        if (gameMode == kGAMEMODE_RACE || gameMode == kGAMEMODE_TIMECHALLENGE) {
            text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNTime"));
        } else {
            text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNScore"));
        }

        int numRows = 6;
        if (gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_PNTSCHALLENGE) {
            numRows = 2;
        } else if (gameMode == kGAMEMODE_RACE) {
            numRows = SSXApp->getGame()->getAI()->getNumRiders();
        } else if (gamePath == kGAMEPATH_MULTIPLAYER) {
            numRows = 2;
        }
        PC_HOOK(freestyle_results, &numRows); // PC: a solo Freestyle lists its rider alone (pc/tracks/freestyle.cpp)
        PC_HOOK(net_results_rows, &numRows); // PC: an online match's standings over its heats (pc/net/match.cpp)
        int rider1 = player->getHumanRider(false);
        int rider2 = player->getHumanRider(true);
        int bDNF = 0;
        char name[48];
        char buffer[0x70];
        for (int i = 0; i < 6; i++) {
            int rider = cGameModeMan::iCharRank[i];
            if (i < numRows) {
                sprintf(name, "rider%d", i + 1);
                int bHumanDNF = 0;
                text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
                if (i == modeMan->getRanking(rider1)) {
                    if (cGameModeMan::bDidNotFinish[rider1] != 0) {
                        bHumanDNF = 1;
                    }
                } else if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER && i == modeMan->getRanking(rider2)) {
                    if (cGameModeMan::bDidNotFinish[rider2] != 0) {
                        bHumanDNF = 1;
                    }
                }
                if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER && i == modeMan->getRanking(rider1)) {
                    text->setAsciiString(player->getRiderName(rider1));
                } else if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER && i == modeMan->getRanking(rider2)) {
                    text->setAsciiString(player->getRiderName(rider2));
                } else {
                    int characterID = modeMan->iCharacters[rider];
                    int cheatCharacterID = modeMan->iCheatCharacters[rider];
                    text->setAsciiString(character->getShortNameByCharacter(characterID, cheatCharacterID));
                }
                PC_HOOK(net_results_name, text, rider); // PC: an online race's humans by their names (pc/net/race.cpp)
                sprintf(name, "timePoints%d", i + 1);
                text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
                if (bHumanDNF) {
                    text->setAsciiString("DNF");
                    bDNF = 1;
                } else if (gameMode == kGAMEMODE_RACE || gameMode == kGAMEMODE_TIMECHALLENGE) {
                    text->setAsciiString(
                            formatMinutesSeconds((unsigned int)(cGameModeMan::uiFinalScores[rider] * (1.0f / 60.0f))));
                } else {
                    unsigned int score = cGameModeMan::uiFinalScores[rider];
                    sprintf(buffer, "%d", score);
                    text->setAsciiString(buffer);
                }
            } else {
                sprintf(name, "rider%d", i + 1);
                hideObjSafe(name);
                sprintf(name, "timePoints%d", i + 1);
                hideObjSafe(name);
                sprintf(name, "rank%d", i + 1);
                hideObjSafe(name);
            }
        }

        int options[] = { kOPTION_GOTOMAP, kOPTION_RESTART, kOPTION_REPLAY, kOPTION_RECORDS, kOPTION_QUIT };
        int bTie = 0;
        if (gamePath == kGAMEPATH_MULTIPLAYER && gameMode != kGAMEMODE_RACE && gameMode != kGAMEMODE_TIMECHALLENGE) {
            bTie = cGameModeMan::uiFinalScores[rider1] == cGameModeMan::uiFinalScores[rider2];
        }
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext"));
        if (gamePath != kGAMEPATH_MULTIPLAYER) {
            if (gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_PNTSCHALLENGE) {
                if (modeMan->getRanking(rider1) == 0) {
                    text->setUnicodeStringByID(GetHashValue32("kT_HELPCongratWonChal"));
                } else {
                    text->setUnicodeStringByID(GetHashValue32("kT_OVRHELPSorryLose"));
                }
            } else if (gameMode == kGAMEMODE_RACE && heat < cGameModeMan::kFinalHeat) {
                if (modeMan->getRanking(rider1) < 3) {
                    options[0] = kOPTION_NEXTHEAT;
                    if (heat == cGameModeMan::kHeat1) {
                        text->setUnicodeStringByID(GetHashValue32("kT_OVRCongratGoToSemi"));
                    } else {
                        text->setUnicodeStringByID(GetHashValue32("kT_OVRRaceObjectives7"));
                    }
                } else if (heat == cGameModeMan::kHeat1) {
                    text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNSorryGetThirdSemi"));
                } else {
                    text->setUnicodeStringByID(GetHashValue32("kT_OVRCMNSorryGetThird"));
                }
            } else if (platinumMedalFlag != 0) {
                text->setUnicodeStringByID(GetHashValue32("kT_OVRCongratulationsPlatinum"));
            } else if (modeMan->getRanking(rider1) == 0) {
                text->setUnicodeStringByID(GetHashValue32("kT_OVRCongratulationsGold"));
            } else if (modeMan->getRanking(rider1) == 1) {
                text->setUnicodeStringByID(GetHashValue32("kT_OVRCongratulationsSilver"));
            } else if (modeMan->getRanking(rider1) == 2) {
                text->setUnicodeStringByID(GetHashValue32("kT_OVRCongratulationsBronze"));
            } else {
                text->setUnicodeStringByID(GetHashValue32("kT_OVRHELPSorryLose"));
            }
            if (gamePath == kGAMEPATH_SINGLEEVENT) {
                options[0] = kOPTION_NEXTEVENT;
            }
        } else {
            options[0] = kOPTION_NEXTEVENT;
            if (SSXApp->getGame()->getAI()->getNumRiders() != 2 || bTie) {
                text->setVisible(0);
            } else {
                // "Congratulations, <the winner>"
                unsigned short* winner = (unsigned short*)buffer;
                if (modeMan->getRanking(rider1) < modeMan->getRanking(rider2)) {
                    strcpy3(winner, player->getRiderName(rider1));
                } else {
                    strcpy3(winner, player->getRiderName(rider2));
                }
                unsigned short message[200];
                unsigned short* congratulations = SSXApp->getFELocale()->getString("kT_OVRCMNCongratP1");
                sprintf1(message, congratulations, winner);
                text->setUnicodeStringWrap(message);
            }
        }
        if (bDNF && gamePath != kGAMEPATH_MULTIPLAYER && gamePath != kGAMEPATH_SINGLEEVENT) {
            options[0] = kOPTION_GOTOMAP;
        }

        // One medal: the better one of two players against each other.
        int bRider2Medal = 0;
        hideObjSafe("gold");
        hideObjSafe("silver");
        hideObjSafe("bronze");
        int bRider1Medal = 1;
        if (newRace->getGamePath() != kGAMEPATH_MULTIPLAYER
            && (gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_PNTSCHALLENGE)
            && modeMan->getRanking(rider1) != 0) {
            bRider1Medal = 0;
        }
        if (rider2 != -1 && newRace->getGamePath() == kGAMEPATH_MULTIPLAYER) {
            bRider2Medal = 1;
            if ((gameMode >= kGAMEMODE_SLOPESTYLE && gameMode <= kGAMEMODE_HALFPIPE)
                || gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_PNTSCHALLENGE) {
                if (modeMan->getRanking(rider1) < modeMan->getRanking(rider2)) {
                    bRider2Medal = 0;
                } else {
                    bRider1Medal = 0;
                }
            }
        }
        if (bTie) {
            bRider1Medal = 0;
            bRider2Medal = 0;
        }
        if (heat == cGameModeMan::kFinalHeat || gameMode == kGAMEMODE_TIMECHALLENGE
            || gameMode == kGAMEMODE_PNTSCHALLENGE) {
            if (bRider1Medal) {
                if (modeMan->getRanking(rider1) == 0) {
                    showObjSafe("gold");
                } else if (modeMan->getRanking(rider1) == 1) {
                    showObjSafe("silver");
                } else if (modeMan->getRanking(rider1) == 2) {
                    showObjSafe("bronze");
                }
                if (newRace->getGamePath() == kGAMEPATH_WORLDCIRCUIT && platinumMedalFlag != 0) {
                    cUIIcon* icon = (cUIIcon*)mpScreen->getObjectByHashName(GetHashValue32("gold"));
                    icon->setTextureByHashValue(GetHashValue32("platinum"));
                }
            }
            if (bRider2Medal) {
                if (modeMan->getRanking(rider2) == 0) {
                    showObjSafe("gold");
                } else if (modeMan->getRanking(rider2) == 1) {
                    showObjSafe("silver");
                } else if (modeMan->getRanking(rider2) == 2) {
                    showObjSafe("bronze");
                }
            }
        }
        PC_HOOK(net_results_medals, this); // PC: an online race's medals, every human's (pc/net/race.cpp)
        PC_HOOK(freestyle_results_medal, this); // PC: a solo Freestyle has no medal (pc/tracks/freestyle.cpp)

        int netOptions[] = { kOPTION_QUIT };
        for (int i = 0; i < 5; i++) {
            sprintf(buffer, "overlayOpt%d", i);
            cUIText* button = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buffer));
            if (button != 0) {
                cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
                // PC: an online race's results have the network game's one choice, leave (pc/net/race.cpp)
                if (network->getIsNetworkGame() != 0 || PC_HOOK_HANDLED(net_results_menu, this)) {
                    if (i < 1) {
                        button->setUnicodeStringByID(GetHashValue32(overlayOptionTextIDs[netOptions[i]]));
                        button->setMiscData(netOptions[i]);
                    } else {
                        button->setVisible(0);
                        button->setStatic(1);
                    }
                } else {
                    if (i < 5) {
                        button->setUnicodeStringByID(GetHashValue32(overlayOptionTextIDs[options[i]]));
                        if (i == 0 && options[0] == kOPTION_NEXTHEAT
                            && modeMan->iNextHeat == cGameModeMan::kFinalHeat) {
                            button->setUnicodeStringByID(GetHashValue32("kT_OVRCMNFinalRound"));
                        }
                        button->setMiscData(options[i]);
                        // PC: an imported track's results have no Go To Map or Next Event (pc/tracks)
                        if (PC_HOOK_HANDLED(track_results_option, options[i])) {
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
// In a quick event the menu starts on Restart, not on the next event.
void cOVState_FINAL_STANDINGS::onWidgetCreate(cUIThing* widget)
{
    if (widget->getHashName() == GetHashValue32("overlayMenu")) {
        cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
        if (newRace->getGamePath() == kGAMEPATH_SINGLEEVENT) {
            ((cUIMenu*)widget)->setSelectedByIndex(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onGainFocus__24cOVState_FINAL_STANDINGSP8cUIState);
#ifdef SKIP_ASM
// The players' own rows pulse, and in a network game the chat opens. (Two players in a scored event have a row each
// and nobody else: nothing pulses.)
void cOVState_FINAL_STANDINGS::onGainFocus(cUIState* pPrevState)
{
    char name[32];
    int bPulse2 = 0;
    cUIState::onGainFocus(pPrevState);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    int gamePath = newRace->getGamePath();
    int gameMode = newRace->getGameMode();
    int bPulse1 = 1;
    if (gamePath == kGAMEPATH_MULTIPLAYER) {
        bPulse2 = 1;
        if ((gameMode >= kGAMEMODE_SLOPESTYLE && gameMode <= kGAMEMODE_HALFPIPE)
            || gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_PNTSCHALLENGE) {
            bPulse1 = 0;
            bPulse2 = 0;
        }
    }
    PC_HOOK(net_results_highlight, this, &bPulse1, &bPulse2); // PC: an online race's local human (pc/net/race.cpp)
    if (bPulse1) {
        sprintf(name, "rider%d", cGameModeMan::getRanking(player->getHumanRider(false)) + 1);
        triggerTextFade(name, "@TextPulseWhiteOrange");
        sprintf(name, "timePoints%d", cGameModeMan::getRanking(player->getHumanRider(false)) + 1);
        triggerTextFade(name, "@TextPulseWhiteOrange");
    }
    if (bPulse2) {
        sprintf(name, "rider%d", cGameModeMan::getRanking(player->getHumanRider(true)) + 1);
        triggerTextFade(name, "@TextPulseWhiteOrange");
        sprintf(name, "timePoints%d", cGameModeMan::getRanking(player->getHumanRider(true)) + 1);
        triggerTextFade(name, "@TextPulseWhiteOrange");
    }
    cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
    if (network->getIsNetworkGame() != 0 && cGameComm_mGameComm != 0 && cGameComm_mGameComm->mConnected != 0) {
        cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("ChatGroup"));
        if (widget != 0) {
            widget->setVisible(1);
        }
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("chatText"));
        if (text != 0) {
            text->setUnicodeStringByID(GetHashValue32("kT_POPUP235Chat"));
        }
        widget = mpScreen->getObjectByHashName(GetHashValue32("helptexts"));
        if (widget != 0) {
            widget->setVisible(1);
        }
        cUITextScroll* chat = (cUITextScroll*)mpScreen->getObjectByHashName(GetHashValue32("textScrollChat"));
        chat->mAttrTextScroll.mMode = 1;
        chat->mSelectedColour = chatSelectedColour;
        chat->setInputMap(1);
        chat->setVisible(0);
    }
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onLoseFocus__24cOVState_FINAL_STANDINGSP8cUIState);
#ifdef SKIP_ASM
void cOVState_FINAL_STANDINGS::onLoseFocus(cUIState*)
{
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onUpdate__24cOVState_FINAL_STANDINGS);
#ifdef SKIP_ASM
// In a network game: a chat line takes the help text's place, a lost connection closes the chat, and when the time
// for this screen is up the game ends as if Quit had been chosen.
void cOVState_FINAL_STANDINGS::onUpdate()
{
    cOVState::onUpdate();
    if (cGameComm_mGameComm != 0) {
        if (cGameComm_mGameComm->mConnected != 0) {
            if (onUpdate_HandleIncomingChat() != 0) {
                cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("helptext"));
                if (widget != 0) {
                    widget->setVisible(0);
                }
                widget = mpScreen->getObjectByHashName(GetHashValue32("helptexts"));
                if (widget != 0) {
                    widget->setVisible(0);
                }
            }
        }
        if (cAppMan_TheAppMan->TimerTick % 30 == 0 && cGameComm_mGameComm->mConnected == 0) {
            cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("ChatGroup"));
            if (widget != 0) {
                widget->setVisible(0);
            }
            cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("chatText"));
            if (text != 0) {
                text->setUnicodeStringByID(GetHashValue32("kT_POPUP235Chat"));
            }
        }
        if (cGameComm_mGameComm->mOverlayTimeout == 0) {
            cGameComm_mGameComm->mOverlayTimeout = -1;
            cOVStateManager::mMiscData = kOPTION_QUIT;
            cOVStateManager::mStatus = kOVSTATUS_GOTONEXT;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onInputBegin__24cOVState_FINAL_STANDINGSP8cUIInput);
#ifdef SKIP_ASM
bool cOVState_FINAL_STANDINGS::onInputBegin(cUIInput* input)
{
    enum { kReplayRow = 2 };
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("overlayMenu"));
    if (menu != 0) {
        if (menu->getSelectedIndex() == kReplayRow) {
            SSXApp->getGame()->getReplay()->setReplayPadNum(input->mPadNum);
        }
    }
    cBENetworkInterface* network = (cBENetworkInterface*)SSXApp->getBE()->getInterface(kInt_Network);
    if (network->getIsNetworkGame() != 0 && cGameComm_mGameComm != 0 && cGameComm_mGameComm->mConnected != 0) {
        if (input->isLShift1() != 0) {
            cOVStateManager::triggerOverlay(kOVSTATE_PRIVATEMESSAGE);
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetMenu__24cOVState_FINAL_STANDINGSP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cOVState_FINAL_STANDINGS::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? cUIMenu::kREPLY_DEFAULT : cUIMenu::kREPLY_NOTHING;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__24cOVState_FINAL_STANDINGSP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_FINAL_STANDINGS::onWidgetEvent(cUIThing* button, unsigned int event)
{
    if (button != 0 && event == kONNEXT) {
        cOVStateManager::mMiscData = button->getMiscData();
        cOVStateManager::mStatus = kOVSTATUS_GOTONEXT;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__22cOVState_RACE_FINISHOV);
#ifdef SKIP_ASM
// The finish of a race, over the picture of the ride: the player's time, place and medal.
void cOVState_RACE_FINISHOV::onCreateScreen()
{
    char name[32];
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("finishov"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    mElapsedTime = 0.0f;
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu0000"));
    if (menu != 0) {
        menu->setDisableDirSound(true);
    }
    cGameModeMan* modeMan = SSXApp->getGameManager();
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    cBERewardInterface* reward = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    int rider = player->getHumanRider(false);
    PC_HOOK(career_coop_rider, &rider); // PC: a co-op career's partner sees its own finish (pc/ctm)
    int heat = modeMan->iHeatNum;
    int place = modeMan->getRanking(rider);
    hideObjSafe("firstrun");
    hideObjSafe("secondrun");
    hideObjSafe("thirdrun");
    hideObjSafe("finalrun");
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("pointstotal"));
    text->setAsciiString(formatMinutesSeconds((unsigned int)(cGameModeMan::uiFinalScores[rider] * (1.0f / 60.0f))));
    for (int i = 1; i < 7; i++) {
        sprintf(name, "place%d", i);
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        text->setVisible(0);
        if (i == place + 1) {
            text->setVisible(1);
        }
    }

    // A medal in a final or against a rival.
    if (reward->mLastEventMedal == kMEDAL_PLATINUM
        && (heat == cGameModeMan::kFinalHeat || newRace->getGameEvent() == kGAMEEVENT_RIVALTIME)) {
        platinumMedalFlag = 1;
        showObjSafe("platinum");
    } else {
        platinumMedalFlag = 0;
        hideObjSafe("platinum");
    }
    if (reward->mLastEventMedal == kMEDAL_GOLD
        && (heat == cGameModeMan::kFinalHeat || newRace->getGameEvent() == kGAMEEVENT_RIVALTIME)) {
        showObjSafe("gold");
    } else {
        hideObjSafe("gold");
    }
    if (reward->mLastEventMedal == kMEDAL_SILVER
        && (heat == cGameModeMan::kFinalHeat || newRace->getGameEvent() == kGAMEEVENT_RIVALTIME)) {
        showObjSafe("silver");
    } else {
        hideObjSafe("silver");
    }
    if (reward->mLastEventMedal == kMEDAL_BRONZE
        && (heat == cGameModeMan::kFinalHeat || newRace->getGameEvent() == kGAMEEVENT_RIVALTIME)) {
        showObjSafe("bronze");
    } else {
        hideObjSafe("bronze");
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("new_record"));
    if (score->isNewTrackHighScore()) {
        text->setVisible(1);
    } else {
        text->setVisible(0);
    }

    cRider* human = SSXApp->getGame()->getAI()->getRider(rider);
    if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER || human->mDidNotFinish != 0
        || newRace->getGameEvent() == kGAMEEVENT_TIME_PEAK1 || newRace->getGameEvent() == kGAMEEVENT_TIME_PEAK2
        || newRace->getGameEvent() == kGAMEEVENT_TIME_PEAK3) {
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
// Goes on by itself after three seconds, after one for a rider who gave up.
void cOVState_RACE_FINISHOV::onUpdate()
{
    float limit = 3.0f;
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int rider = player->getHumanRider(false);
    cRider* human = SSXApp->getGame()->getAI()->getRider(rider);
    if (human->mDidNotFinish != 0) {
        limit = 1.0f;
    }
    cOVState::onUpdate();
    mElapsedTime += 1.0f / 60.0f;
    if (mCanContinue != 0 && mElapsedTime >= limit) {
        SSXApp->getGame()->getUI()->mStateStack.purgeNormalStates();
        SSXApp->getGame()->doNextState();
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__22cOVState_RACE_FINISHOVP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_RACE_FINISHOV::onWidgetEvent(cUIThing* button, unsigned int event)
{
    if (button != 0) {
        if (event == kONNEXT && mCanContinue != 0) {
            cGame* game = SSXApp->getGame();
            game->getUI()->mStateStack.purgeNormalStates();
            game->doNextState();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", cOVState_RACE_FINISHOV_onWidgetMenu);
#ifdef SKIP_ASM
int cOVState_RACE_FINISHOV::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int)
{
    int reply = cUIMenu::kREPLY_NOTHING;
    if (event == cUIMenu::kONNEXT) {
        if (mCanContinue == 0) {
            reply = cUIMenu::kREPLY_NOTHING;
        } else {
            return cUIMenu::kREPLY_DEFAULT;
        }
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", handleEvent__22cOVState_RACE_FINISHOViPv);
#ifdef SKIP_ASM
int cOVState_RACE_FINISHOV::handleEvent(int message, void*)
{
    switch (message) {
    case kMSG_HOLD:
        mCanContinue = 0;
        break;
    case kMSG_CONTINUE:
        mCanContinue = 1;
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__29cOVState_BASSSP_QUAL_FINISHOV);
#ifdef SKIP_ASM
// The finish of a scored event (big air, slopestyle, superpipe): as after a race, with points for the time.
void cOVState_BASSSP_QUAL_FINISHOV::onCreateScreen()
{
    char name[32];
    unsigned short format[104];
    unsigned short points[104];
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("finishov"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    mElapsedTime = 0.0f;
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu0000"));
    if (menu != 0) {
        menu->setDisableDirSound(true);
    }
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    cBERewardInterface* reward = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    cGameModeMan* modeMan = SSXApp->getGameManager();
    signed char gameMode = newRace->getGameMode();
    hideObjSafe("firstrun");
    hideObjSafe("secondrun");
    hideObjSafe("thirdrun");
    hideObjSafe("finalrun");
    int heat = modeMan->iHeatNum;
    if (gameMode != kGAMEMODE_PNTSCHALLENGE) {
        switch (heat) {
        case 0:
        case cGameModeMan::kHeat1:
            showObjSafe("firstrun");
            break;
        case cGameModeMan::kHeat2:
            showObjSafe("secondrun");
            break;
        case cGameModeMan::kFinalHeat:
            showObjSafe("finalrun");
            break;
        }
    }
    int rider = player->getHumanRider(false);
    PC_HOOK(career_coop_rider, &rider); // PC: a co-op career's partner sees its own finish (pc/ctm)
    int place = modeMan->getRanking(rider);

    // A medal in a final or against a rival.
    if (reward->mLastEventMedal == kMEDAL_PLATINUM
        && (heat == cGameModeMan::kFinalHeat || newRace->getGameEvent() == kGAMEEVENT_RIVALTIME
            || newRace->getGameEvent() == kGAMEEVENT_RIVALPOINTS)) {
        platinumMedalFlag = 1;
        showObjSafe("platinum");
    } else {
        platinumMedalFlag = 0;
        hideObjSafe("platinum");
    }
    if (reward->mLastEventMedal == kMEDAL_GOLD
        && (heat == cGameModeMan::kFinalHeat || newRace->getGameEvent() == kGAMEEVENT_RIVALPOINTS)) {
        showObjSafe("gold");
    } else {
        hideObjSafe("gold");
    }
    if (reward->mLastEventMedal == kMEDAL_SILVER
        && (heat == cGameModeMan::kFinalHeat || newRace->getGameEvent() == kGAMEEVENT_RIVALPOINTS)) {
        showObjSafe("silver");
    } else {
        hideObjSafe("silver");
    }
    if (reward->mLastEventMedal == kMEDAL_BRONZE
        && (heat == cGameModeMan::kFinalHeat || newRace->getGameEvent() == kGAMEEVENT_RIVALPOINTS)) {
        showObjSafe("bronze");
    } else {
        hideObjSafe("bronze");
    }
    cUIText* text;
    for (int i = 1; i < 7; i++) {
        sprintf(name, "place%d", i);
        text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        text->setVisible(0);
        if (i == place + 1) {
            text->setVisible(1);
        }
    }
    if ((unsigned int)place >= 6) {
        showObjSafe("place6");
    }

    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("pointstotal"));
    strcpy1(format, SSXApp->getFELocale()->getString("kT_OVRCMNPointstotal"));
    sprintf1(points, format, cGameModeMan::uiFinalScores[rider]);
    text->setUnicodeString(points);
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("new_record"));
    if (score->isNewTrackHighScore()) {
        text->setVisible(1);
    } else {
        text->setVisible(0);
    }

    cRider* human = SSXApp->getGame()->getAI()->getRider(rider);
    if (newRace->getGamePath() == kGAMEPATH_MULTIPLAYER || human->mDidNotFinish != 0
        || newRace->getGameEvent() == kGAMEEVENT_POINTS_PEAK1 || newRace->getGameEvent() == kGAMEEVENT_POINTS_PEAK2
        || newRace->getGameEvent() == kGAMEEVENT_POINTS_PEAK3
        || (heat == cGameModeMan::kHeat1 && modeMan->iNextHeat == cGameModeMan::kFinalHeat)) {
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
void cOVState_BASSSP_QUAL_FINISHOV::onUpdate()
{
    float limit = 3.0f;
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int rider = player->getHumanRider(false);
    cRider* human = SSXApp->getGame()->getAI()->getRider(rider);
    if (human->mDidNotFinish != 0) {
        limit = 1.0f;
    }
    cOVState::onUpdate();
    mElapsedTime += 1.0f / 60.0f;
    if (mCanContinue != 0 && mElapsedTime >= limit) {
        SSXApp->getGame()->getUI()->mStateStack.purgeNormalStates();
        SSXApp->getGame()->doNextState();
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__29cOVState_BASSSP_QUAL_FINISHOVP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_BASSSP_QUAL_FINISHOV::onWidgetEvent(cUIThing* button, unsigned int event)
{
    if (button != 0) {
        if (event == kONNEXT && mCanContinue != 0) {
            cGame* game = SSXApp->getGame();
            game->getUI()->mStateStack.purgeNormalStates();
            game->doNextState();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetMenu__29cOVState_BASSSP_QUAL_FINISHOVP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cOVState_BASSSP_QUAL_FINISHOV::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int)
{
    int reply = cUIMenu::kREPLY_NOTHING;
    if (event == cUIMenu::kONNEXT) {
        if (mCanContinue == 0) {
            reply = cUIMenu::kREPLY_NOTHING;
        } else {
            return cUIMenu::kREPLY_DEFAULT;
        }
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", handleEvent__29cOVState_BASSSP_QUAL_FINISHOViPv);
#ifdef SKIP_ASM
int cOVState_BASSSP_QUAL_FINISHOV::handleEvent(int message, void*)
{
    switch (message) {
    case kMSG_HOLD:
        mCanContinue = 0;
        break;
    case kMSG_CONTINUE:
        mCanContinue = 1;
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__25cOVState_PEAKCHAL_RESULTS);
#ifdef SKIP_ASM
// A peak challenge's result: the time or score to beat beside the player's.
void cOVState_PEAKCHAL_RESULTS::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("70peakchal_results"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cUIScreen* background = getEngine()->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (background != 0) {
        background->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cGameModeMan* modeMan = SSXApp->getGameManager();
    int gameEvent = newRace->getGameEvent();
    int rider = player->getHumanRider(false);
    PC_HOOK(career_coop_rider, &rider); // PC: a co-op career's partner sees its own finish (pc/ctm)
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title1"));
    text->setUnicodeStringByID(GetHashValue32("kT_TITLERivalChallenge"));
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title2"));
    if (gameEvent <= kGAMEEVENT_POINTS_PEAK3) {
        if (gameEvent >= kGAMEEVENT_TIME_PEAK1) {
            text->setUnicodeString(getPeakChallengeEventName(gameEvent));
        }
    }

    cUIText* targetLabel = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("label_target_timescore"));
    cUIText* target = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("target_timescore"));
    cUIText* resultLabel = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("label_timescore"));
    cUIText* result = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("timescore"));
    if (gameEvent >= kGAMEEVENT_TIME_PEAK1 && gameEvent <= kGAMEEVENT_TIME_PEAK3) {
        targetLabel->setUnicodeStringByID(GetHashValue32("kT_OVRCMNTimeToBeatColon"));
        resultLabel->setUnicodeStringByID(GetHashValue32("kT_OVRCMNYourTimeColon"));
        target->setAsciiString(formatMinutesSeconds((unsigned int)(modeMan->uiTimeLimit * (1.0f / 60.0f))));
        if (cGameModeMan::bDidNotFinish[0] != 0) {
            result->setAsciiString("DNF");
        } else {
            result->setAsciiString(
                    formatMinutesSeconds((unsigned int)(cGameModeMan::uiFinalScores[0] * (1.0f / 60.0f))));
        }
    } else {
        char score[32];
        targetLabel->setUnicodeStringByID(GetHashValue32("kT_OVRCMNScoreToBeatColon"));
        resultLabel->setUnicodeStringByID(GetHashValue32("kT_CMNYourScore"));
        sprintf(score, "%d", modeMan->uiPointTarget);
        target->setAsciiString(score);
        if (cGameModeMan::bDidNotFinish[0] != 0) {
            result->setAsciiString("DNF");
        } else {
            sprintf(score, "%d", cGameModeMan::uiFinalScores[0]);
            result->setAsciiString(score);
        }
    }

    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("helptext"));
    if (modeMan->getRanking(rider) == 0 || modeMan->getRanking(rider) == 1 || modeMan->getRanking(rider) == 2
        || modeMan->getRanking(rider) == 3) {
        text->setUnicodeStringByID(GetHashValue32("kT_HELPCongratWonChal"));
    } else if (gameEvent >= kGAMEEVENT_TIME_PEAK1 && gameEvent <= kGAMEEVENT_TIME_PEAK3) {
        text->setUnicodeStringByID(GetHashValue32("kT_HELPSorryBeatTime"));
    } else {
        text->setUnicodeStringByID(GetHashValue32("kT_HELPSorryBeatScore"));
    }
    if (cGameModeMan::bGiveUp[rider] != 0) {
        text->setVisible(0);
    }

    int options[] = { kOPTION_GOTOMAP, kOPTION_RESTART, kOPTION_QUIT };
    char name[32];
    for (int i = 0; i < 5; i++) {
        sprintf(name, "overlayOpt%d", i);
        cUIText* button = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        if (button != 0) {
            if (i < 3) {
                button->setUnicodeStringByID(GetHashValue32(overlayOptionTextIDs[options[i]]));
                button->setMiscData(options[i]);
            } else {
                button->setVisible(0);
                button->setStatic(1);
            }
        }
    }
    PC_HOOK(freeride_screen, this); // PC: a standalone free ride's results (pc/tracks/freeride.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onUpdate__25cOVState_PEAKCHAL_RESULTS);
#ifdef SKIP_ASM
void cOVState_PEAKCHAL_RESULTS::onUpdate()
{
    cOVState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onInputBegin__25cOVState_PEAKCHAL_RESULTSP8cUIInput);
#ifdef SKIP_ASM
bool cOVState_PEAKCHAL_RESULTS::onInputBegin(cUIInput*)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetMenu__25cOVState_PEAKCHAL_RESULTSP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cOVState_PEAKCHAL_RESULTS::onWidgetMenu(cUIMenu*, unsigned int event, unsigned int)
{
    return event == cUIMenu::kONNEXT ? cUIMenu::kREPLY_DEFAULT : cUIMenu::kREPLY_NOTHING;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__25cOVState_PEAKCHAL_RESULTSP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_PEAKCHAL_RESULTS::onWidgetEvent(cUIThing* button, unsigned int event)
{
    if (button != 0 && event == kONNEXT) {
        cOVStateManager::mMiscData = button->getMiscData();
        cOVStateManager::mStatus = kOVSTATUS_GOTONEXT;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onGainFocus__25cOVState_PEAKCHAL_RESULTSP8cUIState);
#ifdef SKIP_ASM
void cOVState_PEAKCHAL_RESULTS::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onCreateScreen__29cOVState_TOURNAMENT_STANDINGS);
#ifdef SKIP_ASM
void cOVState_TOURNAMENT_STANDINGS::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("109MultiplayerStandings"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cUIScreen* background = getEngine()->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (background != 0) {
        background->playFrame(0, 0);
    }
    func_001E8FC0(this);
    cOVState::onCreateScreen();
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", func_001E8FC0__FPv);
#ifdef SKIP_ASM
// Empty in retail: the tournament's standings were never filled in.
void func_001E8FC0(void*)
{
}
#endif

//100%
INCLUDE_ASM("fe/ovstateeventresults", onWidgetEvent__29cOVState_TOURNAMENT_STANDINGSP8cUIThingUi);
#ifdef SKIP_ASM
void cOVState_TOURNAMENT_STANDINGS::onWidgetEvent(cUIThing* button, unsigned int event)
{
    if (button != 0 && event == kONNEXT) {
        cOVStateManager::mMiscData = button->getMiscData();
        cOVStateManager::mStatus = kOVSTATUS_GOTONEXT;
    }
}
#endif
