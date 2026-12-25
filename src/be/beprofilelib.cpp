#include "common.h"
#include "be/beprofilelib.h"
#include "be/bestate.h"
#include "be/beintaggression.h"
#include "be/beintnewrace.h"
#include "be/beintbagt.h"
#include "be/beintoption.h"
#include "be/beintstat.h"
#include "be/beintplayer.h"
#include "be/beintnetwork.h"
#include "be/beintmission.h"
#include "be/beintscore.h"
#include "be/bedbbolt.h"
#include "bx/memnew.h"
#include "ealib/mem.h"

//100%
INCLUDE_ASM("be/beprofilelib", init__13cBEProfileLibi);
#ifdef SKIP_ASM
/**
 * Resets all ten character profiles of a player profile.
 *
 * Calls cBECharProfileDB::init (cBECharProfileDB::init) for characters 0-9 with the character index and @p reload.
 *
 * @param reload  nonzero to reload each character's item data first
 */
void cBEProfileLib::init(int reload)
{
    int i;
    for (i = 0; i < 10; i++) {
        charProfile[i].init(i, reload);
    }
}
#endif

//100%
INCLUDE_ASM("be/beprofilelib", resetAllRelations__13cBEProfileLib);
#ifdef SKIP_ASM
/**
 * Runs cBECharProfileDB::resetRelations on each of a profile's ten character records (0xF88 bytes apart), passing the character index.
 *
 * cBECharProfileDB::resetRelations is the part of cBECharProfileDB::init that sets a character kind's defaults. The network interface calls
 * this when it resets a player's profile.
 */
void cBEProfileLib::resetAllRelations()
{
    int i;
    for (i = 0; i < 10; i++) {
        charProfile[i].resetRelations(i);
    }
}
#endif

//100%
INCLUDE_ASM("be/beprofilelib", cBEProfileLib_copy);
#ifdef SKIP_ASM
struct sEnt_156858
{
    short id;
    unsigned short flags;
};

struct sProfile_156858
{
    char pad[0x288];
    short* index;       // 0x288
};

/**
 * Copies a profile's ten character records over another profile's, keeping the destination's bolt lookup tables.
 *
 * For each character, copies the 0xF88-byte record but puts back the destination's lookup pointer (+0x288), then
 * rebuilds that lookup: all kBolt_Num ids are set to -1, and each of the 525 bolt entries (+0x290) with an id of 0 or
 * more maps its id to its index.
 *
 * @param dst  the destination profile (10 character records)
 * @param src  the source profile (On Tour pSrcProfileLib)
 */
extern "C" void cBEProfileLib_copy(char* dst, char* src)
{
    int i;
    for (i = 0; i < 10; i++) {
        char* charRecord = dst + i * 3976;
        short* index = ((sProfile_156858*)charRecord)->index;
        MEM_copy(charRecord, src + i * 3976, 3976);
        ((sProfile_156858*)charRecord)->index = index;
        int j;
        for (j = 0; j < kBolt_Num; j++)
            index[j] = -1;
        sEnt_156858* boltEntry = (sEnt_156858*)(dst + i * 0xF88 + 0x290);
        int n;
        for (n = 0; n < 525; n++, boltEntry++) {
            short k = boltEntry->id;
            if (k >= 0)
                index[k] = n;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/beprofilelib", backupCharProfile__13cBEProfileLibi);
#ifdef SKIP_ASM
/**
 * Saves one character record of a profile into the backup buffer cBEProfileLib::BackupCharProfile and remembers its
 * character index in cBEProfileLib::backupCharIndex.
 *
 * @param idx  the character whose record is saved
 */
void cBEProfileLib::backupCharProfile(int idx)
{
    cBEProfileLib::backupCharIndex = idx;
    MEM_copy(cBEProfileLib::BackupCharProfile, &charProfile[idx], 3976);
}
#endif

//100%
INCLUDE_ASM("be/beprofilelib", restoreCharProfile__13cBEProfileLib);
#ifdef SKIP_ASM
/**
 * Copies the backup buffer cBEProfileLib::BackupCharProfile back into the profile's character record that
 * cBEProfileLib::backupCharProfile saved (index cBEProfileLib::backupCharIndex).
 *
 */
void cBEProfileLib::restoreCharProfile()
{
    MEM_copy(&charProfile[cBEProfileLib::backupCharIndex], cBEProfileLib::BackupCharProfile, 3976);
}
#endif
