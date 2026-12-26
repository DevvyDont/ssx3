#include "common.h"
#include "be/bedbprofile.h"
#include "be/beintplayer.h"
#include "be/beintnewrace.h"
#include "be/beintstat.h"
#include "be/beintnetwork.h"
#include "be/beintoption.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "placementnew.h"
#include "pc_hook.h"
#include "be/be.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "libc.h"
#include "util/bxps2memcard.h"

extern int cBELibrary_raceDB[];
extern "C" void discard__21cBENewPlayerInterface(cBENewPlayerInterface* self);
extern "C" void defaultCtrl__21cBENewPlayerInterface(cBENewPlayerInterface* self);

//100%
INCLUDE_ASM("be/beintplayer", __21cBENewPlayerInterface);
#ifdef SKIP_ASM
/**
 * Constructs the back end's player interface and resets its player records and controller assignments.
 *
 * Zeroes bIsActive (+0x8), then calls cBENewPlayerInterface::discard() and cBENewPlayerInterface::defaultCtrl(). Its
 * retail symbol is mangled for a one-argument function of the view cBENewPlayerInterfaceCtor, which getThis still
 * calls through.
 */
cBENewPlayerInterface::cBENewPlayerInterface()
{
    bIsActive = 0;
    cBENewPlayerInterface::discard();
    defaultCtrl();
}
// getThis's view of the constructor (same symbol)
#endif


//99.24%
INCLUDE_ASM("be/beintplayer", getThis__21cBENewPlayerInterface);
#ifdef SKIP_ASM
/**
 * Returns the player interface singleton, creating it on first use.
 *
 * The instance lives in cBENewPlayerInterface_instance; it is allocated as 0x10 bytes tagged "BENewPlayerInt".
 *
 * @return the player interface
 */
void* cBENewPlayerInterface::getThis()
{
    if (cBENewPlayerInterface_instance == 0) {
        void* mem = cMemMan_alloc(0x10, "BENewPlayerInt", 0, 0);
        cBENewPlayerInterface_instance = (cBENewPlayerInterface*)(new (mem) cBENewPlayerInterface);
    }
    return cBENewPlayerInterface_instance;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", submit__21cBENewPlayerInterface);
#ifdef SKIP_ASM
/**
 * Commits the working player table cBENewPlayerInterface_tempPlayers to the library's cBELibrary_playerDB.
 *
 * When the player interface singleton's flag at +0x8 is set the whole 0xA8-byte table is copied; otherwise
 * only the names and iUseDualShock (flag bit 1) of the six entries (cBENewPlayerInterface::ingameSubmit).
 */
void cBENewPlayerInterface::submit()
{
    if (cBENewPlayerInterface_instance->bIsActive != 0) {
        memcpy(cBELibrary_playerDB, cBENewPlayerInterface_tempPlayers, sizeof(cBELibrary_playerDB));
    } else {
        ingameSubmit();
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", ingameSubmit__21cBENewPlayerInterface);
#ifdef SKIP_ASM
/**
 * Commits part of the player table: for each of the six entries, copies iUseDualShock (pad vibration) and the 12-byte name
 * from cBENewPlayerInterface_tempPlayers to cBELibrary_playerDB.
 *
 * cBENewPlayerInterface::submit runs it instead of the whole-table copy while the interface's word at +0x8 is clear.
 */
void cBENewPlayerInterface::ingameSubmit()
{
    for (int i = 0; i < 6; i++)
    {
        cBELibrary_playerDB[i].iUseDualShock = cBENewPlayerInterface_tempPlayers[i].iUseDualShock;
        strncpy(cBELibrary_playerDB[i].strUserName, cBENewPlayerInterface_tempPlayers[i].strUserName, 0xC);
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", discard__21cBENewPlayerInterface);
#ifdef SKIP_ASM
/**
 * Throws away player-table edits: copies cBELibrary_playerDB back over the working table cBENewPlayerInterface_tempPlayers.
 */
void cBENewPlayerInterface::discard()
{
    memcpy(cBENewPlayerInterface_tempPlayers, cBELibrary_playerDB, sizeof(cBENewPlayerInterface_tempPlayers));
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", defaultCtrl__21cBENewPlayerInterface);
#ifdef SKIP_ASM
/**
 * Resets the library's six player entries (cControlMap cleared, iUseDualShock set), then reloads the working copy.
 *
 * The reload is the interface's slot 2 (discard).
 */
void cBENewPlayerInterface::defaultCtrl()
{
    int i;
    cBEPlayerDB* entry = cBELibrary_playerDB;
    for (i = 0; i < 6; i++)
    {
        entry[i].cControlMap = 0;
        entry[i].iUseDualShock = 1;
    }
    discard();
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", isFirstTimeWC__C21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
int cBELibrary_getProfileIndex(int);
extern cBECharProfileDB cBELibrary_profileLib[][10];

/**
 * Returns a rider's first-time-in-career flag: bFirstTimeWorldCircuit of its character record in cBELibrary_profileLib.
 *
 * The record is profile cBELibrary_getProfileIndex(@p index), character tempPlayers[getPlayerID(@p index)].cCharacterID.
 * Starting the career with the flag set opens on location 14, where the rider starts at the back-country drop-off.
 *
 * @param index  the rider (On Tour iRider)
 * @return the flag word
 */
bool32 cBENewPlayerInterface::isFirstTimeWC(int index) const
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    return cBELibrary_profileLib[profile][charId].bFirstTimeWorldCircuit;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setIsFirstTimeWC__21cBENewPlayerInterfaceib);
#ifdef SKIP_ASM
/**
 * Sets a rider's first-time-in-career flag: bFirstTimeWorldCircuit of its character record in cBELibrary_profileLib.
 *
 * The record is profile cBELibrary_getProfileIndex(@p index), character tempPlayers[getPlayerID(@p index)].cCharacterID.
 *
 * @param index  the rider (On Tour iRider)
 * @param value  the new flag
 */
void cBENewPlayerInterface::setIsFirstTimeWC(int index, bool value)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    cBELibrary_profileLib[profile][charId].bFirstTimeWorldCircuit = value;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_isFirstTimeOnTrack);
#ifdef SKIP_ASM
/**
 * Tells whether a rider has never been to a location before.
 *
 * Uses the profile of @p index (cBELibrary_getProfileIndex) and the character of its player
 * (cBENewPlayerInterface_tempPlayers[getPlayerID].cCharacterID) to find the cBELibrary_profileLib record, then tests bit @p
 * bit of the visited mask mVisitLocFlags.
 *
 * @param index  the rider (On Tour iRider)
 * @param bit  the location (On Tour eBELocationID locTrack)
 * @return true when the location has not been visited
 */
bool cBENewPlayerInterface::isFirstTimeOnTrack(int index, int bit) const
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int characterId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    int mask = 1 << bit;
    // The profile's row first, then the character: retail adds the profile offset before the character's.
    return ((*(cBELibrary_profileLib + profile))[characterId].mVisitLocFlags & mask) == 0;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_setFirstTimeOnTrack);
#ifdef SKIP_ASM
/**
 * Marks a location as new or already visited for a rider's character.
 *
 * Finds the rider's character profile as cBENewPlayerInterface_isFirstTimeOnTrack does and calls cBECharProfileDB_setLocationVisited
 * (cBECharProfileDB::setLocationVisited) with !@p flag.
 *
 * @param flag  On Tour value: true marks the location as not yet visited
 * @param index  the rider (On Tour iRider)
 * @param bit  the location (On Tour eBELocationID locTrack)
 */
void cBENewPlayerInterface::setFirstTimeOnTrack(bool flag, int index, int bit) const
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int characterId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    cBELibrary_profileLib[profile][characterId].setLocationVisited(bit, !flag);
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", hasVisitedPeakWC__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns whether a rider's character has visited any location of a peak.
 *
 * Passes the rider's character record (profile cBELibrary_getProfileIndex(@p index), character
 * tempPlayers[getPlayerID(@p index)].cCharacterID) to cBECharProfileDB::hasVisitedPeak, which tests its visited-location mask.
 *
 * @param index  the rider (On Tour iRider)
 * @param kind  the peak, 0-2
 * @return 1 when visited, else 0
 */
int cBENewPlayerInterface::hasVisitedPeakWC(int index, int kind)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    return cBELibrary_profileLib[profile][charId].hasVisitedPeak(kind);
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", hasPlayedEvent__21cBENewPlayerInterfaceiii);
#ifdef SKIP_ASM
/**
 * Returns whether a rider's character has a result for an event on a location: the first byte of its score record.
 *
 * The record is cBECharProfileDB_getScoreStats(@p locationId, @p event) on the rider's character record (profile
 * cBELibrary_getProfileIndex(@p index), character tempPlayers[getPlayerID(@p index)].cCharacterID). There is no null
 * check: for a pair with no score record getScoreStats returns 0 and the byte is read from address 0.
 *
 * @param index  the rider (On Tour iRider)
 * @param locationId  the location (On Tour eBELocationID)
 * @param event  the game event (On Tour eBEGameEvent)
 * @return true when the byte is nonzero
 */
bool cBENewPlayerInterface::hasPlayedEvent(int index, int locationId, int event)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    signed char* stats = (signed char*)cBELibrary_profileLib[profile][charId].getScoreStats(locationId, event);
    return *stats != 0;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_isPeakLocked);
#ifdef SKIP_ASM
/**
 * Tells whether a peak is locked for a character: bPeak2Locked (peak 1) or bPeak3Locked (peak 2) of its profile record.
 *
 * Peak 0 is never locked; the flags share a 64-bit unit at +0x278 of the character's profile record.
 *
 * @param iProfileIndex  profile index
 * @param iCharacterID  character id
 * @param peak  the peak (eBEPeakID), 0-2
 * @return 1 when locked, else 0
 */
// PORT: the peak flags share a 64-bit unit with locLastHub (ld at +0x278).
bool32 cBENewPlayerInterface::isPeakLocked(int iProfileIndex, int iCharacterID, int peak) const
{
    if (peak != kPEAK_1)
    {
        if (peak == kPEAK_2)
        {
            return cBELibrary_profileLib[iProfileIndex][iCharacterID].bPeak2Locked;
        }
        else
        {
            return cBELibrary_profileLib[iProfileIndex][iCharacterID].bPeak3Locked;
        }
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_isPeakLocked1);
#ifdef SKIP_ASM
int cBELibrary_getCharacterID(int);

/**
 * Checks whether a peak is locked for a rider given by rider index.
 *
 * Resolves the rider's profile index and character id through cBELibrary and passes them on to
 * cBENewPlayerInterface_isPeakLocked().
 *
 * @param rider  rider index passed to cBELibrary_getProfileIndex() and cBELibrary_getCharacterID()
 * @param peak   peak to test
 * @return the result of cBENewPlayerInterface_isPeakLocked()
 */
bool32 cBENewPlayerInterface::isPeakLocked1(int rider, int peak) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    return isPeakLocked(profile, cBELibrary_getCharacterID(rider), peak);
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setPeakLocked__21cBENewPlayerInterfaceiii);
#ifdef SKIP_ASM
/**
 * Locks or unlocks a peak for a rider's character: bPeak2Locked of its profile record for peak 1, bPeak3Locked for
 * any other.
 *
 * The record is profile cBELibrary_getProfileIndex(@p index), character
 * tempPlayers[getPlayerID(@p index)].cCharacterID; the bits cBENewPlayerInterface_isPeakLocked reads.
 *
 * @param index  the rider (On Tour iRider)
 * @param kind  the peak (eBEPeakID): kPEAK_2, or kPEAK_3 (any other value also writes bit 13)
 * @param value  1 to lock, 0 to unlock
 */
void cBENewPlayerInterface::setPeakLocked(int index, int kind, int value)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    signed char charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    if (kind == kPEAK_2) {
        cBELibrary_profileLib[profile][charId].bPeak2Locked = value;
    } else {
        cBELibrary_profileLib[profile][charId].bPeak3Locked = value;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_isRivalChallengePlayed);
#ifdef SKIP_ASM
/**
 * Returns whether a rider's character has played a peak's rival challenge.
 *
 * Reads bPeak<n>RivalTimeChallengePlayed (when @p flag is set) or bPeak<n>RivalPtsChallengePlayed (n = @p kind + 1)
 * of the character record (profile cBELibrary_getProfileIndex(@p index), character
 * tempPlayers[getPlayerID(@p index)].cCharacterID): bit 3 + @p kind of the flags at +0x278, else bit @p kind.
 *
 * @param index  the rider (On Tour iRider)
 * @param kind  the peak (eBEPeakID), 0-2; any other gives 0
 * @param flag  selects bits 3-5 when nonzero, bits 0-2 when 0 (the end-of-event script passes game mode == 0)
 * @return the bit, 0 or 1
 */
// PORT: the peak flags share a 64-bit unit with locLastHub (ld at +0x278).
int cBENewPlayerInterface::isRivalChallengePlayed(int index, int kind, bool flag) const
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    signed char charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    if (flag) {
        if (kind == kPEAK_1) {
            return cBELibrary_profileLib[profile][charId].bPeak1RivalTimeChallengePlayed;
        } else if (kind == kPEAK_2) {
            return cBELibrary_profileLib[profile][charId].bPeak2RivalTimeChallengePlayed;
        } else if (kind == kPEAK_3) {
            return cBELibrary_profileLib[profile][charId].bPeak3RivalTimeChallengePlayed;
        }
    } else {
        if (kind == kPEAK_1) {
            return cBELibrary_profileLib[profile][charId].bPeak1RivalPtsChallengePlayed;
        } else if (kind == kPEAK_2) {
            return cBELibrary_profileLib[profile][charId].bPeak2RivalPtsChallengePlayed;
        } else if (kind == kPEAK_3) {
            return cBELibrary_profileLib[profile][charId].bPeak3RivalPtsChallengePlayed;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_setRivalChallengePlayed);
#ifdef SKIP_ASM
/**
 * Sets or clears the played mark of a peak's rival challenge for a rider's character.
 *
 * Writes bPeak<n>RivalTimeChallengePlayed (when @p flag is set) or bPeak<n>RivalPtsChallengePlayed (n = @p kind + 1)
 * of the character record (profile cBELibrary_getProfileIndex(@p index), character
 * tempPlayers[getPlayerID(@p index)].cCharacterID), the bit cBENewPlayerInterface_isRivalChallengePlayed reads. A peak
 * outside 0-2 writes nothing.
 *
 * @param index  the rider (On Tour iRider)
 * @param kind  the peak (eBEPeakID), 0-2
 * @param flag  selects bits 3-5 when nonzero, bits 0-2 when 0
 * @param value  the new bit
 */
void cBENewPlayerInterface::setRivalChallengePlayed(int index, int kind, bool flag, bool value)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    signed char charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    if (flag) {
        if (kind == kPEAK_1) {
            cBELibrary_profileLib[profile][charId].bPeak1RivalTimeChallengePlayed = value;
        } else if (kind == kPEAK_2) {
            cBELibrary_profileLib[profile][charId].bPeak2RivalTimeChallengePlayed = value;
        } else if (kind == kPEAK_3) {
            cBELibrary_profileLib[profile][charId].bPeak3RivalTimeChallengePlayed = value;
        }
    } else {
        if (kind == kPEAK_1) {
            cBELibrary_profileLib[profile][charId].bPeak1RivalPtsChallengePlayed = value;
        } else if (kind == kPEAK_2) {
            cBELibrary_profileLib[profile][charId].bPeak2RivalPtsChallengePlayed = value;
        } else if (kind == kPEAK_3) {
            cBELibrary_profileLib[profile][charId].bPeak3RivalPtsChallengePlayed = value;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_isRivalEventLocked);
#ifdef SKIP_ASM
/**
 * Returns whether a peak's rival event is still locked for a character.
 *
 * Reads bPeak<n>TimeRCLocked (when @p flag is set) or bPeak<n>FreeRCLocked (n = @p kind + 1) of character
 * @p character's record in the profile of @p index (cBELibrary_getProfileIndex): bit 6 + @p kind of the flags at
 * +0x278, else bit 9 + @p kind.
 *
 * @param index  the rider whose profile is used (On Tour iRider)
 * @param character  the character (On Tour eBECharacters)
 * @param kind  the peak (eBEPeakID), 0-2; any other gives 0
 * @param flag  selects bits 6-8 when nonzero, bits 9-11 when 0 (the map passes 1 for event kind 4, 0 for kind 5)
 * @return 1 when locked, else 0
 */
// PORT: the peak flags share a 64-bit unit with locLastHub (ld at +0x278).
bool32 cBENewPlayerInterface::isRivalEventLocked(int index, int character, int kind, int flag)
{
    int profile = cBELibrary_getProfileIndex(index);
    if (flag) {
        switch (kind) {
        case kPEAK_1:
            {
            return cBELibrary_profileLib[profile][character].bPeak1TimeRCLocked;
        }
        case kPEAK_2:
            {
            return cBELibrary_profileLib[profile][character].bPeak2TimeRCLocked;
        }
        case kPEAK_3:
            {
            return cBELibrary_profileLib[profile][character].bPeak3TimeRCLocked;
        }
        }
    } else {
        switch (kind) {
        case kPEAK_1:
            {
            return cBELibrary_profileLib[profile][character].bPeak1FreeRCLocked;
        }
        case kPEAK_2:
            {
            return cBELibrary_profileLib[profile][character].bPeak2FreeRCLocked;
        }
        case kPEAK_3:
            {
            return cBELibrary_profileLib[profile][character].bPeak3FreeRCLocked;
        }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", isRivalEventLocked1__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
struct sTrackInfo_1466A0 {
    char pad0[0x54];
    int kind;                   // 0x54
    char pad58[0x64 - 0x58];
};
extern sTrackInfo_1466A0 cBELibrary_locationDB[];

/**
 * Returns whether the rival event of the current peak is still locked for a rider's character.
 *
 * The peak is the word at +0x54 of the current location's cBELibrary_locationDB record (location: cBELibrary_raceDB
 * +0x40). When the committed game mode (cBELibrary_raceDB byte +0x48) is kGAMEMODE_TIMECHALLENGE, reads
 * bPeak<n>TimeRCLocked (n = peak + 1) of the character record (profile cBELibrary_getProfileIndex(@p index), character
 * tempPlayers[getPlayerID(@p index)].cCharacterID), else bPeak<n>FreeRCLocked. A peak outside 0-2 gives 0.
 *
 * @param index  the rider (On Tour iRider)
 * @return 1 when locked, else 0
 */
// PORT: the peak flags share a 64-bit unit with locLastHub (ld at +0x278).
int cBENewPlayerInterface::isRivalEventLocked1(int index)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    signed char charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    int kind = cBELibrary_locationDB[cBELibrary_raceDB[16]].kind;
    if (*(signed char*)&cBELibrary_raceDB[18] == kGAMEMODE_TIMECHALLENGE) {
        switch (kind) {
        case kPEAK_1:
            {
            return cBELibrary_profileLib[profile][charId].bPeak1TimeRCLocked;
        }
        case kPEAK_2:
            {
            return cBELibrary_profileLib[profile][charId].bPeak2TimeRCLocked;
        }
        case kPEAK_3:
            {
            return cBELibrary_profileLib[profile][charId].bPeak3TimeRCLocked;
        }
        }
    } else {
        switch (kind) {
        case kPEAK_1:
            {
            return cBELibrary_profileLib[profile][charId].bPeak1FreeRCLocked;
        }
        case kPEAK_2:
            {
            return cBELibrary_profileLib[profile][charId].bPeak2FreeRCLocked;
        }
        case kPEAK_3:
            {
            return cBELibrary_profileLib[profile][charId].bPeak3FreeRCLocked;
        }
        }
    }
    return 0;
}
#endif
//100%
INCLUDE_ASM("be/beintplayer", setRivalEventLocked__21cBENewPlayerInterfaceiiiii);
#ifdef SKIP_ASM
/**
 * Locks or unlocks a peak's rival event for a character.
 *
 * Writes bPeak<n>TimeRCLocked (when @p flag is set) or bPeak<n>FreeRCLocked (n = @p kind + 1) of character
 * @p character's record in the profile of @p index (cBELibrary_getProfileIndex), the bit
 * cBENewPlayerInterface_isRivalEventLocked reads. A peak outside 0-2 writes nothing.
 *
 * @param index  the rider whose profile is used (On Tour iRider)
 * @param character  the character (On Tour eBECharacters)
 * @param kind  the peak (eBEPeakID), 0-2
 * @param flag  selects bits 6-8 when nonzero, bits 9-11 when 0
 * @param value  1 to lock, 0 to unlock
 */
void cBENewPlayerInterface::setRivalEventLocked(int index, int character, int kind, int flag, int value)
{
    int profile = cBELibrary_getProfileIndex(index);
    if (flag) {
        switch (kind) {
        case kPEAK_1:
            cBELibrary_profileLib[profile][character].bPeak1TimeRCLocked = value;
            break;
        case kPEAK_2:
            cBELibrary_profileLib[profile][character].bPeak2TimeRCLocked = value;
            break;
        case kPEAK_3:
            cBELibrary_profileLib[profile][character].bPeak3TimeRCLocked = value;
            break;
        }
    } else {
        switch (kind) {
        case kPEAK_1:
            cBELibrary_profileLib[profile][character].bPeak1FreeRCLocked = value;
            break;
        case kPEAK_2:
            cBELibrary_profileLib[profile][character].bPeak2FreeRCLocked = value;
            break;
        case kPEAK_3:
            cBELibrary_profileLib[profile][character].bPeak3FreeRCLocked = value;
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_isEventLocked);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Tells whether an event is still locked for a character.
 *
 * Reads cBELibrary_profileLib[profile of @p index][@p character]'s lock flags: events 6-11 map to bPeak1TCLocked ..
 * bPeak3TCLocked and bPeak1FCLocked .. bPeak3FCLocked (bits 14-19); other events return 0 (unlocked).
 *
 * @param index  the rider whose profile is used (On Tour iRider)
 * @param character  the character (On Tour eBECharacters character)
 * @param kind  the event (On Tour eBEGameEvent event)
 * @return 1 when locked
 */
// PORT: the peak flags share a 64-bit unit with locLastHub (ld at +0x278).
bool32 cBENewPlayerInterface::isEventLocked(int index, int character, int kind)
{
    int profile = cBELibrary_getProfileIndex(index);
    switch (kind) {
    case kGAMEEVENT_TIME_PEAK1: {
        return cBELibrary_profileLib[profile][character].bPeak1TCLocked;
    }
    case kGAMEEVENT_TIME_PEAK2: {
        return cBELibrary_profileLib[profile][character].bPeak2TCLocked;
    }
    case kGAMEEVENT_TIME_PEAK3: {
        return cBELibrary_profileLib[profile][character].bPeak3TCLocked;
    }
    case kGAMEEVENT_POINTS_PEAK1: {
        return cBELibrary_profileLib[profile][character].bPeak1FCLocked;
    }
    case kGAMEEVENT_POINTS_PEAK2: {
        return cBELibrary_profileLib[profile][character].bPeak2FCLocked;
    }
    case kGAMEEVENT_POINTS_PEAK3: {
        return cBELibrary_profileLib[profile][character].bPeak3FCLocked;
    }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setEventLocked__21cBENewPlayerInterfaceiiii);
#ifdef SKIP_ASM
/**
 * Locks or unlocks an event for a character: bit 8 + @p event (events 6-11, bits 14-19) of its profile flags.
 *
 * Writes bPeak1TCLocked .. bPeak3FCLocked of character @p character's record in the profile of @p rider
 * (cBELibrary_getProfileIndex), the bits cBENewPlayerInterface_isEventLocked reads. Other events write nothing.
 *
 * @param rider  the rider whose profile is used (On Tour iRider)
 * @param character  the character (On Tour eBECharacters)
 * @param event  the game event (eBEGameEvent), kGAMEEVENT_TIME_PEAK1 to kGAMEEVENT_POINTS_PEAK3
 * @param locked  1 to lock, 0 to unlock
 */
void cBENewPlayerInterface::setEventLocked(int rider, int character, int event, int locked)
{
    int profile = cBELibrary_getProfileIndex(rider);
    switch (event) {
    case kGAMEEVENT_TIME_PEAK1:
        cBELibrary_profileLib[profile][character].bPeak1TCLocked = locked;
        break;
    case kGAMEEVENT_TIME_PEAK2:
        cBELibrary_profileLib[profile][character].bPeak2TCLocked = locked;
        break;
    case kGAMEEVENT_TIME_PEAK3:
        cBELibrary_profileLib[profile][character].bPeak3TCLocked = locked;
        break;
    case kGAMEEVENT_POINTS_PEAK1:
        cBELibrary_profileLib[profile][character].bPeak1FCLocked = locked;
        break;
    case kGAMEEVENT_POINTS_PEAK2:
        cBELibrary_profileLib[profile][character].bPeak2FCLocked = locked;
        break;
    case kGAMEEVENT_POINTS_PEAK3:
        cBELibrary_profileLib[profile][character].bPeak3FCLocked = locked;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getLastHub__C21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the last hub location of a rider's character (locLastHub of its profile record).
 *
 * @param index  the rider (On Tour: iRider); mapped to the profile and the player's character
 * @return the location id
 */
int cBENewPlayerInterface::getLastHub(int index) const
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int charID = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    return cBELibrary_profileLib[profile][charID].locLastHub;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_setLastHub);
#ifdef SKIP_ASM
/**
 * Remembers the hub a rider's character was last at.
 *
 * Writes @p value to locLastHub of the rider's character profile record in cBELibrary_profileLib.
 *
 * @param index  the rider (On Tour iRider)
 * @param value  the hub location (On Tour locHub)
 */
void cBENewPlayerInterface::setLastHub(int index, int value)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int characterId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    cBELibrary_profileLib[profile][characterId].locLastHub = value;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getHumanRider__21cBENewPlayerInterfaceb);
#ifdef SKIP_ASM
/**
 * Finds the rider slot of the first or second human player.
 *
 * A slot counts as human when its player record (cBENewPlayerInterface_tempPlayers, On Tour tempPlayers) has a controller ID of 0 or
 * more (+0xC, set by cBENewPlayerInterface::setRiderCtrlID()).
 *
 * @param second  0 for the first human, nonzero for the second (On Tour bSecond)
 * @return the rider slot (0-5), or -1 when there is no such human
 */
int cBENewPlayerInterface::getHumanRider(bool second)
{
    int n = 0;
    for (int i = 0; i < 6; i++)
    {
        int id = cBENewPlayerInterface_getPlayerID(i);
        if (cBENewPlayerInterface_tempPlayers[id].iControllerID >= 0)
        {
            if (second == 0)
                return i;
            if (n == 1)
                return i;
            n++;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setRiderName__21cBENewPlayerInterfaceiPCc);
#ifdef SKIP_ASM
/**
 * Sets a rider's name: copies up to 12 characters of @p name into its player entry.
 *
 * The entry is cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(@p index)]; strncpy leaves a
 * 12-character name unterminated.
 *
 * @param index  the rider
 * @param name  the new name
 */
void cBENewPlayerInterface::setRiderName(int index, const char* name)
{
    strncpy((char*)&cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(index)], name, 0xC);
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getRiderName__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
extern unsigned int cBEOptionInterface_mOption[];
extern char str_PLAYER_pct_d[];
extern char str_JOUEUR_pct_d[];
extern char str_SPIELER_pct_d[];
extern char str_JUGADOR_pct_d[];

/**
 * Returns rider @p idx's display name, first giving an empty name a default "player n" text in the menu language.
 *
 * In a network game (cBENetworkInterface_networkOpt word 0 set) riders 0 and 1 use the online names: on the host
 * (bIsHost, +0x8) rider 0 is this player's name (+0x488) and rider 1 the opponent's (+0x498), on the other console the
 * reverse. Otherwise, when the name of the rider's entry (tempPlayers[getPlayerID(@p idx)]) is empty, formats
 * str_PLAYER_pct_d, str_JOUEUR_pct_d, str_SPIELER_pct_d or str_JUGADOR_pct_d with @p idx + 1 into it, by the language
 * field (eOptionSpeechLanguage, bits 22-24 of cBEOptionInterface_mOption[0]; a language above 3 leaves it empty), and
 * returns that name.
 *
 * @param idx  the rider
 * @return the name string
 */
// Returns the display name for player idx (network names in a net game, else a default "Player N").
char* cBENewPlayerInterface::getRiderName(int idx)
{
    SSXApp->BE->getInterface(7);
    tBENetworkDB* net = &cBENetworkInterface_networkOpt;
    if (*(int*)net != 0 && idx < 2) {
        if (net->bIsHost != 0) {
            if (idx == 0)
                return net->strMyName;
            return net->strOpponentName;
        }
        if (idx == 0)
            return net->strOpponentName;
        return net->strMyName;
    }
    if (cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(idx)].strUserName[0] == 0) {
        cBE::getBE()->getInterface(4);
        switch ((int)((cBEOptionInterface_mOption[0] >> 22) & 7)) {
        case kOPTLANG_English:
            sprintf(cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(idx)].strUserName, str_PLAYER_pct_d, idx + 1);
            break;
        case kOPTLANG_French:
            sprintf(cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(idx)].strUserName, str_JOUEUR_pct_d, idx + 1);
            break;
        case kOPTLANG_German:
            sprintf(cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(idx)].strUserName, str_SPIELER_pct_d, idx + 1);
            break;
        case kOPTLANG_Spanish:
            sprintf(cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(idx)].strUserName, str_JUGADOR_pct_d, idx + 1);
            break;
        }
    }
    return cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(idx)].strUserName;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setPlayerName__21cBENewPlayerInterfaceiPCc);
#ifdef SKIP_ASM
/**
 * Sets a player slot's name: copies up to 12 characters of @p name into cBENewPlayerInterface_tempPlayers[@p playerIndex].
 *
 * The slot is used directly (no rider mapping); strncpy leaves a 12-character name unterminated.
 *
 * @param playerIndex  the player slot (On Tour iPlayer)
 * @param name  the new name
 */
void cBENewPlayerInterface::setPlayerName(int playerIndex, const char* name)
{
    strncpy(cBENewPlayerInterface_tempPlayers[playerIndex].strUserName, name, 0xC);
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getPlayerName__C21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
extern "C" void sprintf1(unsigned short* dst, unsigned short* fmt, int n);



/**
 * Returns a player's name, filling in the default "kT_MEMPlayerName" text with the player number when empty.
 *
 * @param idx  the player slot (On Tour: iPlayer)
 * @return the name stored in the player table
 */
char* cBENewPlayerInterface::getPlayerName(int idx) const
{
    char* name = (char*)&cBENewPlayerInterface_tempPlayers[idx];
    if (strlen(name) == 0)
    {
        unsigned short buf[104];
        cFELocale* db = SSXApp->FELocale;
        sprintf1(buf, db->getStringByHash(GetHashValue32("kT_MEMPlayerName")), idx + 1);
        strcpy2(name, buf);
    }
    return name;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setRiderCtrlID__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Assigns a controller to a rider's player entry.
 *
 * A valid controller (0 or more) also clears the mission-man bit and stores the player id in the 1-bit field
 * bit 0 (so only its low bit).
 *
 * @param index  the rider; mapped to its player with cBENewPlayerInterface_getPlayerID()
 * @param ctrl  the controller id, or negative for none
 */
void cBENewPlayerInterface::setRiderCtrlID(int index, int ctrl)
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    cBENewPlayerInterface_tempPlayers[id].iControllerID = ctrl;
    if (ctrl >= 0) {
        cBEPlayerDB* entry = &cBENewPlayerInterface_tempPlayers[id];
        entry->iHumanID = id;
        entry->iIsMissionMan = 0;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getRiderCtrlID__C21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns which controller drives a rider.
 *
 * cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)].iControllerID; negative means no controller (an AI rider), see
 * cBENewPlayerInterface::setPlayerCtrlID.
 *
 * @param index  the rider (On Tour iRider)
 * @return the controller id
 */
int cBENewPlayerInterface::getRiderCtrlID(int index) const
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    return cBENewPlayerInterface_tempPlayers[id].iControllerID;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setPlayerCtrlID__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Assigns a controller to a player slot.
 *
 * cBENewPlayerInterface_tempPlayers[@p iPlayer].iControllerID = @p ctrlID; with a controller (@p ctrlID >= 0), iHumanID (flag bit 0) of the
 * record's +0x10 word takes the low bit of @p iPlayer and bit 2 is cleared. Storing the slot's low bit in a 1-bit flag looks
 * like it should have been a constant.
 *
 * @param iPlayer  the player slot (On Tour iPlayer)
 * @param ctrlID  the controller id, negative for none
 */
void cBENewPlayerInterface::setPlayerCtrlID(int iPlayer, int ctrlID)
{
    cBENewPlayerInterface_tempPlayers[iPlayer].iControllerID = ctrlID;
    if (ctrlID >= 0) {
        cBEPlayerDB* playerRec = &cBENewPlayerInterface_tempPlayers[iPlayer];
        playerRec->iHumanID = iPlayer;
        playerRec->iIsMissionMan = 0;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getPlayerCtrlID__C21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns which controller is assigned to a player slot.
 *
 * cBENewPlayerInterface_tempPlayers[@p iPlayer].iControllerID, the field cBENewPlayerInterface::setPlayerCtrlID writes.
 *
 * @param iPlayer  the player slot (On Tour iPlayer)
 * @return the controller id, negative for none
 */
int cBENewPlayerInterface::getPlayerCtrlID(int iPlayer) const
{
    return cBENewPlayerInterface_tempPlayers[iPlayer].iControllerID;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setRiderCharID__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
static inline int func_00147338_isLocked(cBEPlayerDB* e)
{
    return (*(unsigned int*)((char*)e + 0x10) >> 2) & 1;
}

/**
 * Sets the character of the player in a rider slot.
 *
 * When bit 2 of the player record's flag word (+0x10) is set, player 0's character is copied instead
 * of @p charID.
 *
 * @param index   rider slot, mapped to a player through cBENewPlayerInterface_getPlayerID()
 * @param charID  character ID to store
 */
void cBENewPlayerInterface::setRiderCharID(int index, int charID)
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    cBEPlayerDB* entry = &cBENewPlayerInterface_tempPlayers[id];
    if (func_00147338_isLocked(entry) == true)
    {
        entry->cCharacterID = cBENewPlayerInterface_tempPlayers[0].cCharacterID;
    }
    else
    {
        entry->cCharacterID = charID;
    }
}
#endif


//100%
INCLUDE_ASM("be/beintplayer", getRiderCharID__C21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the character ID of the player in a rider slot (cCharacterID of its player record).
 *
 * @param riderIndex  rider slot, mapped to a player through cBENewPlayerInterface_getPlayerID()
 * @return the character ID
 */
signed char cBENewPlayerInterface::getRiderCharID(int riderIndex) const
{
    int playerID = cBENewPlayerInterface_getPlayerID(riderIndex);
    cBEPlayerDB* entry = &cBENewPlayerInterface_tempPlayers[playerID];
    return entry->cCharacterID;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setRiderCheatCharID__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets the cheat character a rider appears as.
 *
 * cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)].cCheatCharacterID = @p value (read back by
 * cBELibrary::getCheatCharacterID).
 *
 * @param index  the rider (On Tour iRider)
 * @param value  the cheat character id, 0 for none
 */
void cBENewPlayerInterface::setRiderCheatCharID(int index, int value)
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    cBENewPlayerInterface_tempPlayers[id].cCheatCharacterID = value;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getRiderCheatCharID__C21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the cheat character a rider appears as (0 for none).
 *
 * Signed byte +0x12 of cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)], the field
 * cBENewPlayerInterface::setRiderCheatCharID writes.
 *
 * @param index  the rider (On Tour iRider)
 * @return the cheat character id
 */
signed char cBENewPlayerInterface::getRiderCheatCharID(int index) const
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    return cBENewPlayerInterface_tempPlayers[id].cCheatCharacterID;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setPlayerCharID__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
// The bit is read through an int-returning helper: that is what keeps setPlayerCharID's compare as retail has it.
static inline int cBENewPlayerInterface_setPlayerCharID_isMissionMan(cBEPlayerDB* p)
{
    return p->iIsMissionMan;
}

/**
 * Chooses the character a player slot rides as.
 *
 * Writes @p charID to byte +0x11 (cCharacterID) of cBENewPlayerInterface_tempPlayers[@p iPlayer]; when the slot's iIsMissionMan (flag bit 2)
 * (mission man, set by cBENewPlayerInterface::setToMissionMan) is set, player 0's character is stored instead.
 *
 * @param iPlayer  the player slot (On Tour iPlayer)
 * @param charID  the character to ride as
 */
void cBENewPlayerInterface::setPlayerCharID(int iPlayer, int charID)
{
    cBEPlayerDB* playerRec = &cBENewPlayerInterface_tempPlayers[iPlayer];
    if (cBENewPlayerInterface_setPlayerCharID_isMissionMan(playerRec) == true) {
        playerRec->cCharacterID = cBENewPlayerInterface_tempPlayers[0].cCharacterID;
    } else {
        playerRec->cCharacterID = charID;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getPlayerCharID__C21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns a player's character id (cCharacterID, +0x11 of its player table entry).
 *
 * @param index  the player slot
 * @return the character id
 */
signed char cBENewPlayerInterface::getPlayerCharID(int index) const
{
    return cBENewPlayerInterface_tempPlayers[index].cCharacterID;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setPlayerCheatCharID__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets the cheat character of player slot @p playerId: byte +0x12 of cBENewPlayerInterface_tempPlayers[@p playerId].
 *
 * @param playerId  the player slot (On Tour iPlayer)
 * @param value  the cheat character id, 0 for none
 */
void cBENewPlayerInterface::setPlayerCheatCharID(int playerId, int value)
{
    cBEPlayerDB* playerEntry = &cBENewPlayerInterface_tempPlayers[playerId];
    playerEntry->cCheatCharacterID = value;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getPlayerCheatCharID__C21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the cheat character of player slot @p playerId: signed byte +0x12 of cBENewPlayerInterface_tempPlayers.
 *
 * @param playerId  the player slot (On Tour iPlayer)
 * @return the cheat character id, 0 for none
 */
signed char cBENewPlayerInterface::getPlayerCheatCharID(int playerId) const
{
    cBEPlayerDB* playerEntry = &cBENewPlayerInterface_tempPlayers[playerId];
    return playerEntry->cCheatCharacterID;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getUseDualShock__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns whether a rider's pad vibration is on: iUseDualShock (flag bit 1) at +0x10 of its player entry.
 *
 * The entry is cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)]; cBENewPlayerInterface::defaultCtrl sets the
 * bit for every entry.
 *
 * @param index  the rider (On Tour iRider)
 * @return 1 when on, else 0
 */
int cBENewPlayerInterface::getUseDualShock(int index)
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    cBEPlayerDB* playerEntry = &cBENewPlayerInterface_tempPlayers[id];
    return playerEntry->iUseDualShock;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setUseDualShock__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Turns a rider's pad vibration on or off: iUseDualShock (flag bit 1) at +0x10 of tempPlayers[getPlayerID(@p index)].
 *
 * @param index  the rider (On Tour iRider)
 * @param value  the new setting
 */
void cBENewPlayerInterface::setUseDualShock(int index, int value)
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    cBEPlayerDB* playerEntry = &cBENewPlayerInterface_tempPlayers[id];
    playerEntry->iUseDualShock = value;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getHelpDone__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns iIsHelpDone (flag bit 3) at +0x10 of a rider's player entry (tempPlayers[getPlayerID(@p index)]).
 *
 * The bit is set once the world script has opened the message center (requestMessageCenter), after which canOpenMessageCenter stops
 * offering it.
 *
 * @param index  the rider (On Tour iRider)
 * @return the bit, 0 or 1
 */
int cBENewPlayerInterface::getHelpDone(int index)
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    cBEPlayerDB* playerEntry = &cBENewPlayerInterface_tempPlayers[id];
    return playerEntry->iIsHelpDone;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setHelpDone__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets or clears iIsHelpDone (flag bit 3) at +0x10 of a rider's player entry (tempPlayers[getPlayerID(@p index)]).
 *
 * @param index  the rider (On Tour iRider)
 * @param value  the new bit
 */
void cBENewPlayerInterface::setHelpDone(int index, int value)
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    cBEPlayerDB* playerEntry = &cBENewPlayerInterface_tempPlayers[id];
    playerEntry->iIsHelpDone = value;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getControllerMapping__C21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the button layout a rider's player has chosen.
 *
 * Signed byte +0x13 (cControlMap) of cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)].
 *
 * @param index  the rider (On Tour iRider)
 * @return the controller mapping id
 */
signed char cBENewPlayerInterface::getControllerMapping(int index) const
{
    return cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(index)].cControlMap;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setControllerMapping__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets a rider's button layout: byte +0x13 of cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)].
 *
 * @param index  the rider (On Tour iRider)
 * @param value  the controller mapping id
 */
void cBENewPlayerInterface::setControllerMapping(int index, int value)
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    cBENewPlayerInterface_tempPlayers[id].cControlMap = value;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getCamera__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the word at +0x14 of a rider's player entry (cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)]).
 *
 * @param index  the rider
 * @return the word
 */
int cBENewPlayerInterface::getCamera(int index)
{
    return cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(index)].iCamera;
}
#endif
//100%
INCLUDE_ASM("be/beintplayer", setCamera__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets the word at +0x14 of a rider's player entry (cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)]).
 *
 * @param index  the rider
 * @param value  the new word
 */
void cBENewPlayerInterface::setCamera(int index, int value)
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    cBENewPlayerInterface_tempPlayers[id].iCamera = value;
}
#endif
//100%
INCLUDE_ASM("be/beintplayer", func_00147718);
#ifdef SKIP_ASM
/**
 * Returns the word at +0x18 of a rider's player entry (cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)]).
 *
 * @param index  the rider
 * @return the word
 */
int cBENewPlayerInterface::func_00147718(int index)
{
    return cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(index)].unk_018;
}
#endif
//100%
INCLUDE_ASM("be/beintplayer", func_00147758);
#ifdef SKIP_ASM
/**
 * Sets the word at +0x18 of a rider's player entry (cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)]).
 *
 * @param index  the rider
 * @param value  the new word
 */
void cBENewPlayerInterface::func_00147758(int index, int value)
{
    int id = cBENewPlayerInterface_getPlayerID(index);
    cBENewPlayerInterface_tempPlayers[id].unk_018 = value;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_getPlayerID__Fi);
#ifdef SKIP_ASM
/**
 * Maps a rider slot to its player: playerID[index] of the race settings copy at cBELibrary_raceDB (a cBERaceDB).
 *
 * @param index  rider slot, 0 to 5
 * @return the player ID
 */
int cBENewPlayerInterface_getPlayerID(int index)
{
    return cBELibrary_raceDB[index];
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getRiderHumanIndex__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns iHumanID (flag bit 0) of player slot @p index's entry, or -1 when the slot has no controller.
 *
 * The slot indexes cBENewPlayerInterface_tempPlayers directly; a controller id (+0xC) of kNoController (-1) gives -1,
 * otherwise the
 * result is bit 0 of the flags at +0x10.
 *
 * @param index  the player slot
 * @return -1, 0 or 1
 */
int cBENewPlayerInterface::getRiderHumanIndex(int index)
{
    if (cBENewPlayerInterface_tempPlayers[index].iControllerID == cBEPlayerDB::kNoController) {
        return -1;
    }
    return cBENewPlayerInterface_tempPlayers[index].iHumanID;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", cBENewPlayerInterface_isMissionMan__Fi);
#ifdef SKIP_ASM
/**
 * Tells whether a rider's player is the mission man (bit 2 of the entry's flags).
 *
 * @param index  the rider; mapped to its player
 * @return 1 or 0
 */
int cBENewPlayerInterface_isMissionMan(int index)
{
    int playerID = cBENewPlayerInterface_getPlayerID(index);
    return cBENewPlayerInterface_tempPlayers[playerID].iIsMissionMan;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setToMissionMan__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Turns a rider into a 'mission man': a copy of player 0's character used in missions.
 *
 * The rider's player record (cBENewPlayerInterface_tempPlayers[getPlayerID(@p index)]) takes player 0's cCharacterID and
 * gets iIsMissionMan (flag bit 2) at +0x10.
 *
 * @param index  the rider (On Tour iRider)
 */
void cBENewPlayerInterface::setToMissionMan(int index)
{
    cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(index)].cCharacterID = cBENewPlayerInterface_tempPlayers[0].cCharacterID;
    cBEPlayerDB* playerRec = &cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(index)];
    playerRec->iIsMissionMan = 1;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", resetFromMissionMan__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Turns a rider's player back from the mission man: character id 0 and the mission-man bit cleared.
 *
 * @param index  the rider; mapped to its player
 */
void cBENewPlayerInterface::resetFromMissionMan(int index)
{
    cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(index)].cCharacterID = 0;
    cBEPlayerDB* entry = &cBENewPlayerInterface_tempPlayers[cBENewPlayerInterface_getPlayerID(index)];
    entry->iIsMissionMan = 0;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getRiderMessages__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the message list of a rider's character: +0xE38 of its character record in cBELibrary_profileLib.
 *
 * The record is profile cBELibrary_getProfileIndex(@p index), character tempPlayers[getPlayerID(@p index)].cCharacterID.
 *
 * @param index  the rider
 * @return a pointer into the character record
 */
void* cBENewPlayerInterface::getRiderMessages(int index)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    cBECharProfileDB* charRecord = &cBELibrary_profileLib[profile][charId];
    return (char*)&charRecord->mMessages[0][0];
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getMessageGroupFlag__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Tests message flag @p bit of a rider's character: bit @p bit of the bit array mMessageGroupFlags of its character
 * record.
 *
 * The record is profile cBELibrary_getProfileIndex(@p index), character tempPlayers[getPlayerID(@p index)].cCharacterID;
 * the word is @p bit / 32 and the mask 1 << @p bit (shift taken mod 32). No range check.
 *
 * @param index  the rider
 * @param bit  the flag number
 * @return true when set
 */
bool cBENewPlayerInterface::getMessageGroupFlag(int index, int bit)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    int mask = 1 << bit;
    // The profile's row first, then the character: retail adds the profile offset before the character's.
    return ((*(cBELibrary_profileLib + profile))[charId].mMessageGroupFlags[bit / 32] & mask) != 0;
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", setMessageGroupFlag__21cBENewPlayerInterfaceiii);
#ifdef SKIP_ASM
/**
 * Sets or clears message flag @p bit of a rider's character, in the bit array at +0xF08 of its character record.
 *
 * The record is profile cBELibrary_getProfileIndex(@p index), character tempPlayers[getPlayerID(@p index)].cCharacterID.
 * No range check.
 *
 * @param index  the rider
 * @param bit  the flag number
 * @param on  nonzero sets the flag, 0 clears it
 */
void cBENewPlayerInterface::setMessageGroupFlag(int index, int bit, int on)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    int off = profile * 39760 + charId * 3976;
    char* charRecord = (char*)cBELibrary_profileLib + off;
    charRecord += 0xF08;
    int w = bit / 32;
    int bitInWord = bit - w * 32;
    if (on)
        *(unsigned int*)(charRecord + (w << 2)) |= 1 << bitInWord;
    else
        *(unsigned int*)(charRecord + (w << 2)) &= ~(1 << bitInWord);
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getNumPeakRaceMedals__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns uiNumRaceMedals of pair @p slot of mPeakMainEventMedals in a rider's character record.
 *
 * The record is profile cBELibrary_getProfileIndex(@p index), character tempPlayers[getPlayerID(@p index)].cCharacterID.
 *
 * @param index  the rider
 * @param slot  the pair index (no range check)
 * @return mPeakMainEventMedals[@p slot].uiNumRaceMedals
 */
int cBENewPlayerInterface::getNumPeakRaceMedals(int index, int slot)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    // The profile's row first, then the character: retail adds the profile offset before the character's.
    return (*(cBELibrary_profileLib + profile))[charId].mPeakMainEventMedals[slot].uiNumRaceMedals;
}
#endif
//100%
INCLUDE_ASM("be/beintplayer", getNumPeakFreestyleMedals__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns uiNumFreeStyleMedals of pair @p slot of mPeakMainEventMedals in a rider's character record.
 *
 * The record is profile cBELibrary_getProfileIndex(@p index), character tempPlayers[getPlayerID(@p index)].cCharacterID.
 *
 * @param index  the rider
 * @param slot  the pair index (no range check)
 * @return mPeakMainEventMedals[@p slot].uiNumFreeStyleMedals
 */
int cBENewPlayerInterface::getNumPeakFreestyleMedals(int index, int slot)
{
    int profile = cBELibrary_getProfileIndex(index);
    int id = cBENewPlayerInterface_getPlayerID(index);
    int charId = cBENewPlayerInterface_tempPlayers[id].cCharacterID;
    // The profile's row first, then the character: retail adds the profile offset before the character's.
    return (*(cBELibrary_profileLib + profile))[charId].mPeakMainEventMedals[slot].uiNumFreeStyleMedals;
}
#endif
//100%
INCLUDE_ASM("be/beintplayer", setDifficultyLevel__21cBENewPlayerInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets a difficulty level of the first profile's current character and resets its win/loss streak.
 *
 * The character is cBELibrary_getCharacterID(0) in profile 0 of cBELibrary_profileLib. With @p flag set, stores
 * @p value in mDifficulty and clears mDifference; otherwise the pair mFreestyleDifficulty / mFreestyleDifference.
 *
 * @param value  the level, 0-2 (cBENewPlayerInterface::recordDifficultyWin caps it at 2)
 * @param flag  picks the pair: nonzero mDifficulty, 0 mFreestyleDifficulty
 */
void cBENewPlayerInterface::setDifficultyLevel(int value, int flag)
{
    int charId = cBELibrary_getCharacterID(0);
    if (flag != 0) {
        cBELibrary_profileLib[0][charId].mDifficulty = value;
        cBELibrary_profileLib[0][charId].mDifference = 0;
    } else {
        cBELibrary_profileLib[0][charId].mFreestyleDifficulty = value;
        cBELibrary_profileLib[0][charId].mFreestyleDifference = 0;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getDifficultyLevel__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns a difficulty level of the first profile's current character (cBELibrary_getCharacterID(0), profile 0).
 *
 * mDifficulty of the character record when @p which is set, else mFreestyleDifficulty.
 *
 * @param which  picks the pair: nonzero mDifficulty, 0 mFreestyleDifficulty (cComputer passes game mode == 0)
 * @return the level, 0-2
 */
short cBENewPlayerInterface::getDifficultyLevel(int which)
{
    short level;
    if (PC_HOOK_HANDLED(career_difficulty, which, &level)) // PC: an online co-op career event: the higher (pc/ctm)
        return level;
    int charId = cBELibrary_getCharacterID(0);
    if (which != 0)
    {
        return cBELibrary_profileLib[0][charId].mDifficulty;
    }
    else
    {
        return cBELibrary_profileLib[0][charId].mFreestyleDifficulty;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", recordDifficultyWin__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Records a win toward a difficulty level of the first profile's current character.
 *
 * Adds 1 to the streak short (+0x282 when @p which is set, else +0x286) of the character cBELibrary_getCharacterID(0)
 * in profile 0; when it reaches 2 the streak resets to 0 and the level before it (+0x280 / +0x284) goes up by one, to
 * at most 2. The game mode code calls it after a career win.
 *
 * @param which  picks the pair: nonzero +0x280 / +0x282, 0 +0x284 / +0x286
 */
void cBENewPlayerInterface::recordDifficultyWin(int which)
{
    int profile = 0;
    int charId = cBELibrary_getCharacterID(0);
    short difference, level;
    if (which)
    {
        level = cBELibrary_profileLib[profile][charId].mDifficulty;
        difference = cBELibrary_profileLib[profile][charId].mDifference;
    }
    else
    {
        level = cBELibrary_profileLib[profile][charId].mFreestyleDifficulty;
        difference = cBELibrary_profileLib[profile][charId].mFreestyleDifference;
    }
    difference++;
    if (difference >= 2)
    {
        if (level < 2) level++;
        difference = 0;
    }
    if (which)
    {
        cBELibrary_profileLib[profile][charId].mDifficulty = level;
        cBELibrary_profileLib[profile][charId].mDifference = difference;
    }
    else
    {
        cBELibrary_profileLib[profile][charId].mFreestyleDifficulty = level;
        cBELibrary_profileLib[profile][charId].mFreestyleDifference = difference;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", recordDifficultyLoss__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Records a loss toward a difficulty level of the first profile's current character.
 *
 * Takes 1 from the streak short (+0x282 when @p which is set, else +0x286) of the character
 * cBELibrary_getCharacterID(0) in profile 0; when it falls to -2 the streak resets to 0 and the level before it
 * (+0x280 / +0x284) goes down by one, to no less than 0. The game mode code calls it after a career loss.
 *
 * @param which  picks the pair: nonzero +0x280 / +0x282, 0 +0x284 / +0x286
 */
void cBENewPlayerInterface::recordDifficultyLoss(int which)
{
    int profile = 0;
    int charId = cBELibrary_getCharacterID(0);
    short difference, level;
    if (which)
    {
        level = cBELibrary_profileLib[profile][charId].mDifficulty;
        difference = cBELibrary_profileLib[profile][charId].mDifference;
    }
    else
    {
        level = cBELibrary_profileLib[profile][charId].mFreestyleDifficulty;
        difference = cBELibrary_profileLib[profile][charId].mFreestyleDifference;
    }
    difference--;
    if (difference < -1)
    {
        if (level != 0) level--;
        difference = 0;
    }
    if (which)
    {
        cBELibrary_profileLib[profile][charId].mDifficulty = level;
        cBELibrary_profileLib[profile][charId].mDifference = difference;
    }
    else
    {
        cBELibrary_profileLib[profile][charId].mFreestyleDifficulty = level;
        cBELibrary_profileLib[profile][charId].mFreestyleDifference = difference;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintplayer", getDifficultyDifference__21cBENewPlayerInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the win/loss streak beside a difficulty level of the first profile's current character.
 *
 * mDifference (when @p flag is set) or mFreestyleDifference of the record of cBELibrary_getCharacterID(0) in profile 0;
 * the win and loss counters cBENewPlayerInterface::recordDifficultyWin and cBENewPlayerInterface::recordDifficultyLoss move it.
 *
 * @param flag  picks the pair: nonzero mDifference, 0 mFreestyleDifference
 * @return the streak, -1 to 1
 */
short cBENewPlayerInterface::getDifficultyDifference(int flag)
{
    int charId = cBELibrary_getCharacterID(0);
    short result;
    if (flag == 0) {
        result = cBELibrary_profileLib[0][charId].mFreestyleDifference;
    } else {
        result = cBELibrary_profileLib[0][charId].mDifference;
    }
    return result;
}
#endif
