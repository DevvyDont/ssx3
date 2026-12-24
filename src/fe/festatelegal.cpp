#include "common.h"
#include "vtable.h"
#include "be/beinterface.h"
#include "ui/uiengine.h"
#include "fe/festatelegal.h"
#include "fe/festateoptions.h"
#include "ui/uiscreen.h"
#include "be/be.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/beintbolt.h"
#include "be/beintecon.h"
#include "be/beintreward.h"

//100%
INCLUDE_ASM("fe/festatelegal", cFEStateLegal_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

/**
 * Creates the autosave notice screen ("122bAutosave") and resets its frame counter.
 */
void cFEStateLegal::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("122bAutosave"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mDisplayTicks = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatelegal", cFEStateLegal_onUpdate);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
struct cUIScreen;

/**
 * Shows the autosave notice for 240 frames, then plays "TransitionOut" and closes it.
 */
void cFEStateLegal::onUpdate()
{
    cUIState::onUpdate();
    if (++mDisplayTicks == cFEStateLegal::kDisplayTicks) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
        mpEngine->mStateStack.pop(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelegal", applyCheatCode);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" char* strcpy(char* dst, const char* src);
extern "C" void lowercaseString(char* s);
extern int kBolt_boardGroup;

static inline int ItemType_7D38(char* item)
{
    return item[2];
}

/**
 * Applies a cheat code: lower-cases @p code, hashes it and, when the hash is a known code, unlocks rewards or items for
 * every character of profile 0.
 *
 * Copies @p code into a 128-byte buffer (strcpy, no length check), lower-cases it (lowercaseString()) and compares
 * GetHashValue32() of it (recomputed for every comparison) against a fixed list. Uses the BE interfaces 11 (econ), 13
 * (rewards) and 9 (profiles). Most codes call cBERewardInterface_buyCheatChar() for characters 0-9 with one reward index (10, 11, 13, 15,
 * 17-28) and no money award. 0x82DE683 unlocks peak 1 and 0x4B1FF67 peaks 1 and 2 for all characters through
 * cBEEconInterface_getPeakPass(). 0x61F9F02 sets every bit below cBERewardInterface_getTotalNumSongs()'s count with cBERewardInterface_buySong() and stores the mask with
 * cBERewardInterface_setPlayList(); 0x5B65653, 0xA0CF7C4, 0xB5D8914, 0x717257D and 0x74F6CF4 do every index below the matching count
 * (cBERewardInterface_getTotalNumPosters, cBERewardInterface_getTotalNumTradingCards, cBERewardInterface_getTotalNumConceptArts, cBERewardInterface_getTotalNumVideos, cBERewardInterface_getTotalNumToys) with cBERewardInterface_buyPoster, cBERewardInterface_buyTradingCard,
 * cBERewardInterface_buyConceptArt, cBERewardInterface_buyVideo and cBERewardInterface_buyToy. 0xBCF3974 marks every library item of types 1-3 that passes
 * cBEBoltDB_isBoltAncestor() against kBolt_boardGroup as owned (cBECharProfileDB_setBoltBought()) for profiles 0-2 and characters 0-9; 0x70694D5 does the
 * same for every type-1 item without the check. cFEStateOptions_onWidgetEvent() calls it with the text typed into its
 * popup.
 *
 * @param code  the typed code (copied, not modified)
 * @return true when the code was recognised and applied
 */
extern "C" bool applyCheatCode(char* code)
{
    cBEEconInterface* gear = (cBEEconInterface*)cBE::getBE()->getInterface(11);
    cBERewardInterface* unlocks = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    cBEBoltInterface* profiles = (cBEBoltInterface*)cBE::getBE()->getInterface(9);
    char buf[0x80];
    strcpy(buf, code);
    lowercaseString(buf);
    if (GetHashValue32(buf) == 0x7E68D) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 11, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x699649F) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 13, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x80C4F45) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 0xF, 0);
        return true;
    } else if (GetHashValue32(buf) == 0xFA26044) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 17, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x539AB42) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 10, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x61C8197) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 18, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x64694E5) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 19, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x3F22E2B) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 20, 0);
        return true;
    } else if (GetHashValue32(buf) == 0xCD28689) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 21, 0);
        return true;
    } else if (GetHashValue32(buf) == 0xB582D1C) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 22, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x1CB90E5) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 23, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x715E0E4) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 0x18, 0);
        return true;
    } else if (GetHashValue32(buf) == 0xF3223E) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 25, 0);
        return true;
    } else if (GetHashValue32(buf) == 0xEAFC69E) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 27, 0);
        return true;
    } else if (GetHashValue32(buf) == 0xDD36D88) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 0x1C, 0);
        return true;
    } else if (GetHashValue32(buf) == 0xDE3475) {
        for (int i = 0; i < 10; i++)
            unlocks->buyCheatChar(0, i, 26, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x82DE683) {
        for (int i = 0; i < 10; i++)
            gear->getPeakPass(0, i, 1, 1);
        return true;
    } else if (GetHashValue32(buf) == 0x4B1FF67) {
        for (int i = 0; i < 10; i++) {
            gear->getPeakPass(0, i, 1, 1);
            gear->getPeakPass(0, i, 2, 1);
        }
        return true;
    } else if (GetHashValue32(buf) == 0x61F9F02) {
        int n = unlocks->getTotalNumSongs();
        for (int i = 0; i < 10; i++) {
            int64_t mask = 0;
            for (int j = 0; j < n; j++) {
                unlocks->buySong(0, i, j, false);
                mask |= (int64_t)1 << j;
            }
            unlocks->setPlayList(0, i, mask);
        }
        return true;
    } else if (GetHashValue32(buf) == 0x5B65653) {
        int n = unlocks->getTotalNumPosters();
        for (int j = 0; j < n; j++)
            for (int i = 0; i < 10; i++)
                unlocks->buyPoster(0, i, j, 0);
        return true;
    } else if (GetHashValue32(buf) == 0xA0CF7C4) {
        int n = unlocks->getTotalNumTradingCards();
        for (int j = 0; j < n; j++)
            for (int i = 0; i < 10; i++)
                unlocks->buyTradingCard(0, i, j, 0);
        return true;
    } else if (GetHashValue32(buf) == 0xB5D8914) {
        int n = unlocks->getTotalNumConceptArts();
        for (int j = 0; j < n; j++)
            for (int i = 0; i < 10; i++)
                unlocks->buyConceptArt(0, i, j, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x717257D) {
        int n = unlocks->getTotalNumVideos();
        for (int j = 0; j < n; j++)
            for (int i = 0; i < 10; i++)
                unlocks->buyVideo(0, i, j, 0);
        return true;
    } else if (GetHashValue32(buf) == 0x74F6CF4) {
        int n = unlocks->getTotalNumToys();
        for (int j = 0; j < n; j++)
            for (int i = 0; i < 10; i++)
                unlocks->buyToy(0, i, j, 0);
        return true;
    } else if (GetHashValue32(buf) == 0xBCF3974) {
        for (int team = 0; team < 3; team++) {
            for (int type = 0; type < 10; type++) {
                cBEBoltDB* db = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
                char* item = (char*)db->getCharBolts(type);
                int count = db->getNumCharBolts(type);
                cBECharProfileDB* prof = (cBECharProfileDB*)profiles->getCharProfile(team, type);
                for (int k = 0; k < count; k++, item += 0x38) {
                    if (ItemType_7D38(item) == 1 || ItemType_7D38(item) == 2 || ItemType_7D38(item) == 3) {
                        if (db->isBoltAncestor((tBEBoltDef*)item, kBolt_boardGroup))
                            prof->setBoltBought(*(short*)(item + 4), 1);
                    }
                }
            }
        }
        return true;
    } else if (GetHashValue32(buf) == 0x70694D5) {
        for (int team = 0; team < 3; team++) {
            for (int type = 0; type < 10; type++) {
                char* item = (char*)((cBEBoltDB*)cBEBoltInterface::getBoltDB())->getCharBolts(type);
                int count = ((cBEBoltDB*)cBEBoltInterface::getBoltDB())->getNumCharBolts(type);
                cBECharProfileDB* prof = (cBECharProfileDB*)profiles->getCharProfile(team, type);
                for (int k = 0; k < count; k++, item += 0x38) {
                    if (ItemType_7D38(item) == 1)
                        prof->setBoltBought(*(short*)(item + 4), 1);
                }
            }
        }
        return true;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatelegal", cFEStateOptions_cFEStateOptions1);
#ifdef SKIP_ASM
struct sFlowState_887A0 {
    signed char count;
    char* states;
};
// NOTE: placeholder for the object at $gp+0x1D90 (no symbol in the target)
extern sFlowState_887A0 gFlowState;
extern "C" void cFEFlowState_setValue(void* self, char a1, char a2);

/**
 * Constructs the options state: base cUIState, cFEStateOptions_vtbl, state id 0x18, optionally resetting its flow
 * entry.
 *
 * Runs the cUIState constructor cUIState_cUIState(), stores mHashName 0x18 and cFEStateOptions_vtbl. When @p reset is
 * non-zero, writes 0 to entry 0x18 of the flow-state table gFlowState (cFEFlowState_setValue()). Callers allocate 84 bytes
 * ("cFEStateOptions" or "FEOptions").
 *
 * @param engine  the UI engine (passed to the base constructor)
 * @param reset  non-zero to clear the options entry in gFlowState
 */
cFEStateOptions::cFEStateOptions(cUIEngine* engine, int reset) : cFEState(engine)
{
    mHashName = 0x18;
    if (reset != 0) {
        cFEFlowState_setValue(&gFlowState, 0x18, 0);
    }
}
#endif

