#ifndef BE_BELIBRARY_H
#define BE_BELIBRARY_H

// cBELibrary: the BE library, the owner of the back end's static databases and interface singletons. [O] On Tour's
// class cBELibrary is all statics (size 1); [R] cBE_getBE allocates 1 byte ("BELibrary") and constructs it into
// cBE_library, cBE_purgeBE deletes it. Its constructor and destructor are in be/beintstat; they reach only statics
// (cBELibrary_loadData, cBELibrary_highScores, the interfaces' getThis / instance).

#include "layout.h"

void operator_delete(int* p);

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
};

CHECK_SIZE(cBELibrary, 0x1);

#endif /* BE_BELIBRARY_H */
