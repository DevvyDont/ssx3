#include "common.h"
#include "be/bedbprofile.h"
#include "be/beintaggression.h"
#include "be/beintscore.h"
#include "be/beintnewrace.h"
#include "be/beintmission.h"
#include "be/beintcharacter.h"
#include "be/beintbagt.h"
#include "be/beintoption.h"
#include "be/beintecon.h"
#include "be/beintstat.h"
#include "be/beintbolt.h"
#include "be/bedbbolt.h"
#include "be/beintplayer.h"
#include "be/beintnetwork.h"
#include "be/beintreward.h"
#include "be/belibrary.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "be/beintsavefile.h"
#include "be/beprofilelib.h"
#include "be/berewarddb.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "be/beinterface.h"
#include "bx/memnew.h"
#include "fe/ovstate.h"

cBEInterface* cBENewRaceInterface_getThis();

//100%
INCLUDE_ASM("be/belibrary", __10cBELibrary);
#ifdef SKIP_ASM
extern "C" void loadData__10cBELibrary();
struct sStatDefaults_149860
{
    int v[0xA28 / 4];
};
extern sStatDefaults_149860 cBELibrary_highScores;
extern sStatDefaults_149860 kHighScoresDefault;

/**
 * Constructs the BE library: resets its data tables and creates every BE interface singleton.
 *
 * Calls cBELibrary::loadData() (resets the character, player and profile tables), copies the default score tables (26
 * entries of 0x64 bytes, kHighScoresDefault) into cBELibrary_highScores, then calls each interface's getThis(): new race, new
 * player, character, stat, option, save, BAGT, network, score, bolt (cBEBoltInterface::getThis), mission, econ, aggression
 * and reward.
 */
cBELibrary::cBELibrary()
{
    cBELibrary::loadData();
    cBELibrary_highScores = kHighScoresDefault;
    cBENewRaceInterface_getThis();
    cBENewPlayerInterface::getThis();
    cBECharacterInterface::getThis();
    cBEStatInterface::getThis();
    cBEOptionInterface_getThis();
    cBESaveInterface_getThis();
    cBEBAGTInterface::getThis();
    cBENetworkInterface_getThis();
    cBEScoreInterface::getThis();
    cBEBoltInterface::getThis();
    cBEMissionInterface::getThis();
    cBEEconInterface_getThis();
    cBEAggressionInterface_getThis();
    cBERewardInterface_getThis();
}
#endif

//100%
INCLUDE_ASM("be/belibrary", _$_10cBELibrary);
#ifdef SKIP_ASM
/**
 * Destroys the BE library: frees every BE interface singleton.
 *
 * Each interface is deleted (none has a destructor) and its pointer cleared; cBESaveInterface::purgeInterface() does
 * the save interface and frees its save buffer.
 */
cBELibrary::~cBELibrary()
{
    delete cBENewRaceInterface_instance;
    cBENewRaceInterface_instance = 0;
    delete cBENewPlayerInterface_instance;
    cBENewPlayerInterface_instance = 0;
    delete cBECharacterInterface_instance;
    cBECharacterInterface_instance = 0;
    delete cBEStatInterface_instance;
    cBEStatInterface_instance = 0;
    delete cBEOptionInterface_instance;
    cBEOptionInterface_instance = 0;
    cBESaveInterface::purgeInterface();
    delete cBEBAGTInterface_instance;
    cBEBAGTInterface_instance = 0;
    delete cBENetworkInterface_instance;
    cBENetworkInterface_instance = 0;
    delete cBEScoreInterface_instance;
    cBEScoreInterface_instance = 0;
    delete cBEBoltInterface_instance;
    cBEBoltInterface_instance = 0;
    delete cBEMissionInterface_instance;
    cBEMissionInterface_instance = 0;
    delete cBEEconInterface_instance;
    cBEEconInterface_instance = 0;
    delete cBEAggressionInterface_instance;
    cBEAggressionInterface_instance = 0;
    delete cBERewardInterface_instance;
    cBERewardInterface_instance = 0;
}
#endif

//100%
INCLUDE_ASM("be/belibrary", newProfile__10cBELibraryc);
#ifdef SKIP_ASM
/**
 * Resets a player profile to a new one: clears its player entry, names it "Player n", re-initialises its character
 * records and resets the player, stat and BAGT interfaces.
 *
 * Zeroes the 0x1C-byte entry @p idx of cBELibrary_playerDB, sets iUseDualShock and cCharacterID 4,
 * and formats the localised kT_MEMPlayerName string (looked up through the FE locale's vtable) with @p idx + 1 as its
 * name. Then calls cBEProfileLib::init on profile @p idx of cBELibrary::profileLib and the discard virtual (vtable slot
 * 2) of the player (cBENewPlayerInterface::getThis), stat and BAGT interfaces. cBE's wrapper cBE::newProfile calls it
 * on cBE_library.
 *
 * @param idx  the profile slot (On Tour index)
 */
void cBELibrary::newProfile(char idx)
{
    char buf[64];
    cBEPlayerDB* playerEntry = &cBELibrary_playerDB[idx];
    memset(playerEntry, 0, sizeof(cBEPlayerDB));
    playerEntry->iUseDualShock = 1;
    playerEntry->cCharacterID = 4;
    cFELocale* locale = SSXApp->FELocale;
    strcpy2(buf, locale->getStringByHash(GetHashValue32("kT_MEMPlayerName")));
    sprintf(playerEntry->strUserName, buf, idx + 1);
    ((cBEProfileLib*)cBELibrary::profileLib[idx])->init(1);
    ((cBENewPlayerInterface*)cBENewPlayerInterface::getThis())->discard();
    ((cBEStatInterface*)cBEStatInterface::getThis())->discard();
    ((cBEBAGTInterface*)cBEBAGTInterface::getThis())->discard();
}
#endif

//100%
INCLUDE_ASM("be/belibrary", loadData__10cBELibrary);
#ifdef SKIP_ASM
extern "C" void* FILE_load(const char* name, int flags);
extern "C" void func_0041605C(void* dst, void* src, int n);



struct sCharStat_149BB8
{
    unsigned char v[15];
};

struct sCharSrc_149BB8
{
    unsigned char v[7];
};

extern char cBELibrary_rewardDB[];
extern char cBELibrary_characterDB[];
extern sCharStat_149BB8 cBELibrary_statDefault[10];
extern sCharSrc_149BB8 cBELibrary_IPCharacterStats[10];

extern int cBELibrary_grabPointsDB[0x2A8 / 4];

/**
 * Sets up the career databases at boot: rewards, race and player setup, character data, profiles and grab points.
 *
 * cBEBoltDB::load and cBERewardDB::init first; the race DB gets riders 0-5 in order and the 6 player entries are
 * cleared (character slot flag set, byte +0x11 = 4). The character file is copied into cBELibrary_characterDB (0x550
 * bytes) and freed; cBELibrary_statDefault gets each character's id, its 7 base stats from cBELibrary_IPCharacterStats
 * plus 5, and 11 for the maxima. cBELibrary::optionDB is cleared, the profiles of the 3 profile slots are initialised
 * (cBEProfileLib::init with reload), and cBELibrary_grabPointsDB
 * is filled with the {points, points per second} pairs.
 */
void cBELibrary::loadData()
{
    int i;
    void* buf;
    int* grabPoints;

    cBELibrary_boltDB.load();
    ((cBERewardDB*)cBELibrary_rewardDB)->init(false);
    memset(&cBELibrary::raceDB, 0, 76);
    for (i = 0; i < 6; i++) {
        cBELibrary::raceDB.playerID[i] = i;
        cBELibrary::raceDB.riderID[i] = i;
    }
    memset(cBELibrary_playerDB, 0, sizeof(cBELibrary_playerDB));
    for (i = 0; i < 6; i++) {
        cBELibrary_playerDB[i].strUserName[0] = 0;
        cBELibrary_playerDB[i].iUseDualShock = 1;
        cBELibrary_playerDB[i].cCharacterID = 4;
    }
    buf = FILE_load("data/be/charDB.dbl", 0x100);
    func_0041605C(cBELibrary_characterDB, buf, 1360);
    if (buf != 0) {
        cMemMan_free(buf);
    }
    for (i = 0; i < 10; i++) {
        cBELibrary_statDefault[i].v[0] = i;
        cBELibrary_statDefault[i].v[1] = cBELibrary_IPCharacterStats[i].v[0] + 5;
        cBELibrary_statDefault[i].v[2] = cBELibrary_IPCharacterStats[i].v[1] + 5;
        cBELibrary_statDefault[i].v[3] = cBELibrary_IPCharacterStats[i].v[2] + 5;
        cBELibrary_statDefault[i].v[4] = cBELibrary_IPCharacterStats[i].v[3] + 5;
        cBELibrary_statDefault[i].v[5] = cBELibrary_IPCharacterStats[i].v[4] + 5;
        cBELibrary_statDefault[i].v[6] = cBELibrary_IPCharacterStats[i].v[5] + 5;
        cBELibrary_statDefault[i].v[7] = cBELibrary_IPCharacterStats[i].v[6] + 5;
        cBELibrary_statDefault[i].v[9] = 11;
        cBELibrary_statDefault[i].v[11] = 11;
        cBELibrary_statDefault[i].v[8] = 11;
        cBELibrary_statDefault[i].v[12] = 11;
        cBELibrary_statDefault[i].v[14] = 11;
        cBELibrary_statDefault[i].v[13] = 11;
        cBELibrary_statDefault[i].v[10] = 11;
    }
    memset(cBELibrary::optionDB, 0, 648);
    for (i = 0; i < 3; i++) {
        ((cBEProfileLib*)cBELibrary::profileLib[i])->init(1);
    }
    grabPoints = cBELibrary_grabPointsDB;
    grabPoints[0x0 / 4] = 0;
    grabPoints[0x4 / 4] = 0;
    grabPoints[0x18 / 4] = 200;
    grabPoints[0x1C / 4] = 400;
    grabPoints[0x20 / 4] = 200;
    grabPoints[36 / 4] = 400;
    grabPoints[40 / 4] = 200;
    grabPoints[44 / 4] = 400;
    grabPoints[0x30 / 4] = 200;
    grabPoints[52 / 4] = 400;
    grabPoints[0x38 / 4] = 250;
    grabPoints[0x3C / 4] = 400;
    grabPoints[0x40 / 4] = 250;
    grabPoints[68 / 4] = 400;
    grabPoints[72 / 4] = 250;
    grabPoints[76 / 4] = 400;
    grabPoints[80 / 4] = 300;
    grabPoints[84 / 4] = 400;
    grabPoints[88 / 4] = 300;
    grabPoints[92 / 4] = 400;
    grabPoints[0x60 / 4] = 300;
    grabPoints[100 / 4] = 400;
    grabPoints[104 / 4] = 300;
    grabPoints[108 / 4] = 400;
    grabPoints[0x70 / 4] = 350;
    grabPoints[116 / 4] = 400;
    grabPoints[0x78 / 4] = 300;
    grabPoints[0x7C / 4] = 400;
    grabPoints[0x80 / 4] = 300;
    grabPoints[132 / 4] = 400;
    grabPoints[136 / 4] = 300;
    grabPoints[140 / 4] = 400;
    grabPoints[152 / 4] = 200;
    grabPoints[156 / 4] = 500;
    grabPoints[160 / 4] = 200;
    grabPoints[164 / 4] = 500;
    grabPoints[168 / 4] = 200;
    grabPoints[172 / 4] = 500;
    grabPoints[176 / 4] = 200;
    grabPoints[180 / 4] = 500;
    grabPoints[184 / 4] = 200;
    grabPoints[188 / 4] = 500;
    grabPoints[0xC0 / 4] = 200;
    grabPoints[196 / 4] = 500;
    grabPoints[200 / 4] = 200;
    grabPoints[204 / 4] = 500;
    grabPoints[208 / 4] = 200;
    grabPoints[212 / 4] = 500;
    grabPoints[216 / 4] = 200;
    grabPoints[220 / 4] = 500;
    grabPoints[0xE0 / 4] = 200;
    grabPoints[228 / 4] = 500;
    grabPoints[232 / 4] = 200;
    grabPoints[236 / 4] = 500;
    grabPoints[0xF0 / 4] = 200;
    grabPoints[244 / 4] = 500;
    grabPoints[0xF8 / 4] = 200;
    grabPoints[0xFC / 4] = 500;
    grabPoints[0x100 / 4] = 200;
    grabPoints[260 / 4] = 500;
    grabPoints[264 / 4] = 200;
    grabPoints[268 / 4] = 500;
    grabPoints[328 / 4] = 1000;
    grabPoints[332 / 4] = 3000;
    grabPoints[344 / 4] = 2000;
    grabPoints[348 / 4] = 3000;
    grabPoints[360 / 4] = 2500;
    grabPoints[364 / 4] = 3000;
    grabPoints[336 / 4] = 1000;
    grabPoints[340 / 4] = 3000;
    grabPoints[352 / 4] = 2000;
    grabPoints[356 / 4] = 3000;
    grabPoints[368 / 4] = 2500;
    grabPoints[372 / 4] = 3000;
    grabPoints[376 / 4] = 1000;
    grabPoints[380 / 4] = 3000;
    grabPoints[392 / 4] = 2000;
    grabPoints[396 / 4] = 3000;
    grabPoints[408 / 4] = 2500;
    grabPoints[412 / 4] = 3000;
    grabPoints[0x180 / 4] = 1000;
    grabPoints[388 / 4] = 3000;
    grabPoints[400 / 4] = 2000;
    grabPoints[404 / 4] = 3000;
    grabPoints[416 / 4] = 2500;
    grabPoints[420 / 4] = 3000;
    grabPoints[424 / 4] = 1000;
    grabPoints[428 / 4] = 3000;
    grabPoints[440 / 4] = 2000;
    grabPoints[444 / 4] = 3000;
    grabPoints[456 / 4] = 2500;
    grabPoints[460 / 4] = 3000;
    grabPoints[432 / 4] = 1000;
    grabPoints[436 / 4] = 3000;
    grabPoints[0x1C0 / 4] = 2000;
    grabPoints[452 / 4] = 3000;
    grabPoints[464 / 4] = 2500;
    grabPoints[468 / 4] = 3000;
    grabPoints[280 / 4] = 1000;
    grabPoints[284 / 4] = 3000;
    grabPoints[296 / 4] = 2000;
    grabPoints[300 / 4] = 3000;
    grabPoints[312 / 4] = 2500;
    grabPoints[316 / 4] = 3000;
    grabPoints[288 / 4] = 1000;
    grabPoints[292 / 4] = 3000;
    grabPoints[304 / 4] = 2000;
    grabPoints[308 / 4] = 3000;
    grabPoints[320 / 4] = 2500;
    grabPoints[324 / 4] = 3000;
    grabPoints[520 / 4] = 1000;
    grabPoints[524 / 4] = 3000;
    grabPoints[536 / 4] = 2000;
    grabPoints[540 / 4] = 3000;
    grabPoints[552 / 4] = 2500;
    grabPoints[556 / 4] = 3000;
    grabPoints[528 / 4] = 1000;
    grabPoints[532 / 4] = 3000;
    grabPoints[544 / 4] = 2000;
    grabPoints[548 / 4] = 3000;
    grabPoints[560 / 4] = 2500;
    grabPoints[564 / 4] = 3000;
    grabPoints[472 / 4] = 1000;
    grabPoints[476 / 4] = 3000;
    grabPoints[488 / 4] = 2000;
    grabPoints[492 / 4] = 3000;
    grabPoints[0x1F8 / 4] = 2500;
    grabPoints[0x1FC / 4] = 3000;
    grabPoints[0x1E0 / 4] = 1000;
    grabPoints[484 / 4] = 3000;
    grabPoints[0x1F0 / 4] = 2000;
    grabPoints[500 / 4] = 3000;
    grabPoints[0x200 / 4] = 2500;
    grabPoints[516 / 4] = 3000;
    grabPoints[568 / 4] = 3000;
    grabPoints[572 / 4] = 4000;
    grabPoints[576 / 4] = 3000;
    grabPoints[580 / 4] = 4000;
    grabPoints[584 / 4] = 3000;
    grabPoints[588 / 4] = 4000;
    grabPoints[592 / 4] = 3000;
    grabPoints[596 / 4] = 4000;
    grabPoints[600 / 4] = 3000;
    grabPoints[604 / 4] = 4000;
    grabPoints[608 / 4] = 3000;
    grabPoints[612 / 4] = 4000;
    grabPoints[616 / 4] = 3000;
    grabPoints[620 / 4] = 4000;
    grabPoints[624 / 4] = 3000;
    grabPoints[628 / 4] = 4000;
    grabPoints[632 / 4] = 3000;
    grabPoints[636 / 4] = 4000;
    grabPoints[640 / 4] = 3000;
    grabPoints[644 / 4] = 4000;
    grabPoints[648 / 4] = 5000;
    grabPoints[652 / 4] = 5000;
    grabPoints[656 / 4] = 5000;
    grabPoints[660 / 4] = 5000;
    grabPoints[664 / 4] = 5000;
    grabPoints[668 / 4] = 5000;
    grabPoints[672 / 4] = 5000;
    grabPoints[676 / 4] = 5000;
}
#endif


//100%
INCLUDE_ASM("be/belibrary", debugReloadData__10cBELibrary);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function; cBE::reloadData calls it with cBE_library).
 */
void cBELibrary::debugReloadData() {

}
#endif

extern int cBELibrary_raceDB[];

//100%
INCLUDE_ASM("be/belibrary", cBELibrary_getCharacterID__Fi);
#ifdef SKIP_ASM
/**
 * Returns the character ID of the player in a rider slot.
 *
 * Maps the slot to a player through the race settings copy at cBELibrary_raceDB and reads mCharID from that player's
 * cBELibrary_playerDB record.
 *
 * @param index  rider slot
 * @return the character ID
 */
signed char cBELibrary_getCharacterID(int index)
{
    int charID = cBELibrary_raceDB[index];
    cBEPlayerDB* entry = &cBELibrary_playerDB[charID];
    return entry->cCharacterID;
}
#endif

//100%
INCLUDE_ASM("be/belibrary", getCheatCharacterID__10cBELibraryi);
#ifdef SKIP_ASM
/**
 * Returns the cheat character selected for a race rider, from the rider's player record.
 *
 * @param index  race rider slot (On Tour iRider)
 * @return the cheat character ID (byte 0x12 of the record)
 */
signed char cBELibrary::getCheatCharacterID(int index)
{
    int charID = cBELibrary_raceDB[index];
    return cBELibrary_playerDB[charID].cCheatCharacterID;
}
#endif


//100%
INCLUDE_ASM("be/belibrary", cBELibrary_getProfileIndex__Fi);
#ifdef SKIP_ASM
/**
 * Returns the profile a race rider belongs to: 0 or 1 for a human player, probably 2 for a computer rider.
 *
 * @param index  race rider slot
 * @return the profile index, or 2 when the record's +0xC is kNoController (-1, a computer rider)
 */
int cBELibrary_getProfileIndex(int index)
{
    int charID = cBELibrary_raceDB[index];
    cBEPlayerDB* entry = &cBELibrary_playerDB[charID];
    if (entry->iControllerID == cBEPlayerDB::kNoController) {
        return 2;
    }
    return entry->iHumanID;
}
#endif

//100%
INCLUDE_ASM("be/belibrary", cBELibrary_getRiderIndex__Fi);
#ifdef SKIP_ASM
/**
 * Finds the first race rider slot whose player record belongs to a profile.
 *
 * Computer records also have a profile bit, so this is meant for human profiles 0 and 1.
 *
 * @param flag  profile index (0 or 1)
 * @return the rider slot (0-5), or -1 when none matches
 */
int cBELibrary_getRiderIndex(int flag)
{
    int* base = cBELibrary_raceDB;
    int count = 0;
    while (1) {
        int charID = *base;
        cBEPlayerDB* entry = &cBELibrary_playerDB[charID];
        int bit = entry->iHumanID;
        if (bit == flag) {
            return count;
        }
        count++;
        if (count < 6) {
            base++;
            continue;
        }
        return -1;
    }
}
#endif

//100%
INCLUDE_ASM("be/belibrary", printMemory__10cBELibrary);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function; nothing calls it).
 */
void cBELibrary::printMemory() {

}
#endif

//100%
INCLUDE_ASM("be/belibrary", cBELibrary_writeToData);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sBlk4C_A188 { char b[0x4C]; };
struct sBlkF88_A188 { char b[0xF88]; };
struct sBlk9B50_A188 { char b[0x9B50]; };

// The whole player table (cBELibrary_playerDB) as one block: the copy below keeps cBEPlayerDB's 4-byte alignment, which a
// memcpy from a char* would not (gcc's inline block move takes the smaller alignment of its two pointers).
struct sProfileBlk_A188 {
    cBEPlayerDB entries[6];
};

extern sBlkF88_A188 D_004B07F8_A188[] __asm__("D_004B07F8");
extern sBlk9B50_A188 D_004BA348_A188 __asm__("D_004BA348");

/**
 * Writes the career data into a save buffer, in the layout cBELibrary_readFromData reads back.
 *
 * Copies, in order: the 0x4C-byte race DB (cBELibrary_raceDB), the 0xA8-byte player DB (cBELibrary_playerDB), player
 * 0's character record from profile 0 of cBELibrary::profileLib, player 1's character record from profile 1
 * (D_004B07F8) when player 1 has a character (cCharacterID >= 0), the 0x9B50-byte profile D_004BA348 (profile 2) and
 * the 0x20 bytes at cBERules_mRules. cBE_writeToData calls it and appends the CRC.
 *
 * @param data  the save buffer to fill
 */
extern "C" void cBELibrary_writeToData(char* data)
{
    int rider;
    *(sBlk4C_A188*)data = *(sBlk4C_A188*)cBELibrary_raceDB;
    data += sizeof(sBlk4C_A188);
    *(sProfileBlk_A188*)data = *(sProfileBlk_A188*)cBELibrary_playerDB;
    data += sizeof(cBELibrary_playerDB);
    rider = cBELibrary_playerDB[0].cCharacterID;
    *(sBlkF88_A188*)data = ((sBlkF88_A188*)cBELibrary::profileLib)[rider];
    data += sizeof(sBlkF88_A188);
    rider = cBELibrary_playerDB[1].cCharacterID;
    if (rider >= 0) {
        *(sBlkF88_A188*)data = D_004B07F8_A188[rider];
        data += sizeof(sBlkF88_A188);
    }
    *(sBlk9B50_A188*)data = D_004BA348_A188;
    data += sizeof(sBlk9B50_A188);
    *(tBERuleOptionDB*)data = (*(&cBERules_mRules));
}
#endif

//100%
INCLUDE_ASM("be/belibrary", cBELibrary_readFromData);
#ifdef SKIP_ASM
cBEInterface* cBENewRaceInterface_getThis();

struct sBlk4C_14A5E0 { char d[0x4C]; };
struct sBlkF88_14A5E0 { char d[0xF88]; };
struct sBlk9B50_14A5E0 { char d[0x9B50]; };

extern sBlkF88_14A5E0 cBELibrary_profileLib_14A5E0[] __asm__("cBELibrary_profileLib");
extern sBlkF88_14A5E0 D_004B07F8[];
extern sBlk9B50_14A5E0 D_004BA348;


/**
 * Restores the career data from a loaded save buffer.
 *
 * Reads, in order: the 0x4C-byte race DB (then cBENewRaceInterface's virtual slot 2), the 0xA8-byte player DB (then
 * cBENewPlayerInterface's), player 0's character profile into cBELibrary::profileLib, player 1's into the next profile
 * slot when player 1 has a character, a 0x9B50-byte profile slot into D_004BA348 and 0x20 bytes into cBERules_mRules, then
 * calls discard (slot 2) on the BAGT, mission, score and stat interfaces.
 *
 * @param data  the save buffer (On Tour data)
 */
extern "C" void cBELibrary_readFromData(char* data)
{
    cBEInterface* beInterface;
    int idx;

    *(sBlk4C_14A5E0*)cBELibrary_raceDB = *(sBlk4C_14A5E0*)data;
    cBENewRaceInterface_getThis()->discard();
    data += 0x4C;
    memcpy(cBELibrary_playerDB, data, sizeof(cBELibrary_playerDB));
    ((cBEInterface*)cBENewPlayerInterface::getThis())->discard();
    data += 0xA8;
    idx = cBELibrary_playerDB[0].cCharacterID;
    cBELibrary_profileLib_14A5E0[idx] = *(sBlkF88_14A5E0*)data;
    data += 0xF88;
    idx = cBELibrary_playerDB[1].cCharacterID;
    if (idx >= 0) {
        D_004B07F8[idx] = *(sBlkF88_14A5E0*)data;
        data += 0xF88;
    }
    D_004BA348 = *(sBlk9B50_14A5E0*)data;
    data += 0x9B50;
    (*(&cBERules_mRules)) = *(tBERuleOptionDB*)data;
    beInterface = (cBEInterface*)cBEBAGTInterface::getThis();
    beInterface->discard();
    beInterface = (cBEInterface*)cBEMissionInterface::getThis();
    beInterface->discard();
    beInterface = (cBEInterface*)cBEScoreInterface::getThis();
    beInterface->discard();
    beInterface = (cBEInterface*)cBEStatInterface::getThis();
    beInterface->discard();
}
#endif

//100%
INCLUDE_ASM("be/belibrary", getHighScoreTable__10cBELibraryii);
#ifdef SKIP_ASM
struct sScoreTable_0014AB20 {
    char data[0x64];
};
extern sScoreTable_0014AB20 cBELibrary_highScores_2[] __asm__("cBELibrary_highScores");
extern "C" int cBELibrary_getScoreType(int a, int b);

/**
 * Returns the 5-entry high-score table for a location and event, or null when the pair has none.
 *
 * The index is cBELibrary_getScoreType(@p locationId, @p gameEvent); kNoScoreType (26) means none. The tables are
 * cBELibrary_highScores, 0x64 bytes each (five 0x14-byte entries: score, character ID, 12-byte name).
 *
 * @param locationId  the location (On Tour eBELocationID)
 * @param gameEvent  the game event or stat kind
 * @return the table, or null
 */
void* cBELibrary::getHighScoreTable(int locationId, int gameEvent)
{
    int type = cBELibrary::getScoreType(locationId, gameEvent);
    if (type == kNoScoreType) {
        return 0;
    }
    return &cBELibrary_highScores_2[type];
}
#endif

//100%
INCLUDE_ASM("be/belibrary", cBELibrary_getScoreType);
#ifdef SKIP_ASM
struct sScoreTypeMap {
    int key;
    int type;
};
extern sScoreTypeMap cBELibrary_getScoreType_kScoreTypeMap[][2];

/**
 * Maps a location and an event or stat kind to an index into the 26-entry score tables (0x1A means none).
 *
 * Kinds 6 to 11 map to 0 to 5 at any location. Otherwise the location's row of cBELibrary_getScoreType_kScoreTypeMap (two key/type pairs)
 * gives the index: kind 0 to 3 at locations 0 to 13 gives 12 to 25, kinds 4 and 5 at locations 14 to 16 give 6
 * to 11. Callers use it to pick a score stats record in the character profile and in cBELibrary_highScores.
 *
 * @param locationId  the location (On Tour eBELocationID); above 16 gives 26
 * @param gameEvent  the event or stat kind
 * @return the score type index, or 26 when the pair has none
 */
int cBELibrary::getScoreType(int locationId, int gameEvent)
{
    int i;
    if (locationId > 16) {
        return 26;
    }
    if ((unsigned)(gameEvent - 6) < 3) {
        return gameEvent - 6;
    }
    if ((unsigned)(gameEvent - 9) < 3) {
        return gameEvent - 6;
    }
    sScoreTypeMap* row = cBELibrary_getScoreType_kScoreTypeMap[locationId];
    for (i = 0; i < 2; i++) {
        if (row[i].key == gameEvent) {
            return row[i].type;
        }
    }
    return 26;
}
#endif
