#ifndef BE_BELIBRARY_H
#define BE_BELIBRARY_H

// cBELibrary: the BE library, the owner of the back end's static databases and interface singletons. [O] On Tour's
// class cBELibrary is all statics (size 1); [R] cBE_getBE allocates 1 byte ("BELibrary") and constructs it into
// cBE_library, cBE_purgeBE deletes it. Its constructor and destructor are in be/belibrary; they reach only statics
// (cBELibrary_loadData, cBELibrary_highScores, the interfaces' getThis / instance).

#include "layout.h"
#include "be/bedbprofile.h"
#include "be/beintbagt.h"
#include "be/beintcharacter.h"
#include "be/beintmission.h"
#include "be/beintnewrace.h"
#include "bx/memory.h"

struct cBERaceDB;
struct cBERewardDB;
struct cBEUserAwards;
struct tBENetworkDB;


struct cBELibrary {
    // Constructor (bound to its retail symbol) / destructor (g++ 2.95 names it _$_<n>cX).
    cBELibrary() __asm__("cBELibrary_cBELibrary");
    ~cBELibrary();
    void newProfile(char idx) __asm__("cBELibrary_newProfile");   // [O] signature
    static void operator delete(void* p) { operator_delete((int*)p); }
    static void loadData() __asm__("cBELibrary_loadData");
    void debugReloadData() __asm__("cBELibrary_debugReloadData");
    static signed char getCheatCharacterID(int index) __asm__("cBELibrary_getCheatCharacterID");
    static void printMemory() __asm__("cBELibrary_printMemory");
    static void* getHighScoreTable(int locationId, int gameEvent) __asm__("cBELibrary_getHighScoreTable");
    static int getScoreType(int locationId, int gameEvent) __asm__("cBELibrary_getScoreType");

    static cBECharProfileDB profileLib[][10] __asm__("cBELibrary_profileLib");
    static cBERaceDB raceDB __asm__("cBELibrary_raceDB");
    static cBERewardDB rewardDB __asm__("cBELibrary_rewardDB");
    static cBEUserAwards userAwards __asm__("cBELibrary_userAwards");
    static char optionDB[] __asm__("cBELibrary_optionDB");
    static short highlightLevel[][3] __asm__("cBELibrary_highlightLevel");
    static signed char secCollectibles[] __asm__("cBELibrary_secCollectibles");
    static tBECharacterDB characterDB[] __asm__("cBELibrary_characterDB");
    static tBEGrabPointsDB grabPointsDB[] __asm__("cBELibrary_grabPointsDB");
    static tBELocationDB locationDB[] __asm__("cBELibrary_locationDB");
    static tBEMissionInfo missionInfo[] __asm__("cBELibrary_missionInfo");
    static tBEModeDB gameModeDB[] __asm__("cBELibrary_gameModeDB");
    static tBENetworkDB networkDB __asm__("cBELibrary_networkDB");
    static tBEPeakDB peakDB[] __asm__("cBELibrary_peakDB");
    static tBEPictureDB pictureDB[] __asm__("cBELibrary_pictureDB");
    static void* attribCost[] __asm__("cBELibrary_attribCost");
};

CHECK_SIZE(cBELibrary, 0x1);

extern "C" void cBELibrary_writeToData(char* data);
int cBELibrary_getProfileIndex(int index);
int cBELibrary_getRiderIndex(int flag);
signed char cBELibrary_getCharacterID(int index);

#endif /* BE_BELIBRARY_H */
