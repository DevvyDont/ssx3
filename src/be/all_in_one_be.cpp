#include "common.h"
#include "be/beinterface.h"
#include "be/beintecon.h"
#include "be/beintsavefile.h"
#include "be/beintcharacter.h"
#include "ai/ridermetrix.h"
#include "fe/fereal.h"
#include "be/bestate.h"
#include "be/beintaggression.h"
#include "be/beintmission.h"
#include "be/beintbagt.h"
#include "be/beintoption.h"
#include "be/beintstat.h"
#include "be/beintplayer.h"
#include "be/beintscore.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

struct cReplayFramePtr;

//100%
INCLUDE_ASM("be/all_in_one_be", __sti__all_in_one_be_cpp);
#ifdef SKIP_ASM
#include "animation/gameanimmap.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/belibrary.h"
#include "be/beprofilelib.h"
#include "be/berewarddb.h"
#include "be/beuserawards.h"
#include "bx/bxstring.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"

// cBELibrary::profileLib as one object, so that g++ constructs the array (three profiles of ten characters) as it does
// for the static itself.
struct sProfileLib_B028 {
    cBECharProfileDB profiles[3][10];
};

extern "C" void* cBXString_cBXString2(void* self, const char* s);
extern "C" void cBXString__cBXString(void* self, int flags) __asm__("_$_9cBXString");      // ~cBXString
#ifndef HOST
extern "C" void cBECharProfileDB__cBECharProfileDB(void* self, int flags) __asm__("_$_16cBECharProfileDB");
#endif /* HOST */
extern "C" void cBERules_reset();
extern const char str_empty_B028[] __asm__("D_004A1278");
extern int kNullNameField_be;
extern int kNullNameField_be_word1;

CFM_SAV_DECLARE(be)
WPR_DECLARE(be)
extern tAnimID kAnimIDInvalid_be;

/**
 * Constructs the unit's static objects before main, or destroys them at exit.
 *
 * The colour constants (cfm_sav_*), the command line's track name, the bolt, reward and award databases, the
 * characters' career records and the backup record; cBERules_reset runs between them. The destructors run in the
 * reverse order.
 *
 * @param init  nonzero to construct
 * @param prio  initialisation priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void __sti__all_in_one_be_cpp(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init != 0) {
            CFM_SAV_CONSTRUCT_STATIC(be);
            new (&kAnimIDInvalid_be) tAnimID(-1, -1);
            cBXString_cBXString2(&cBENewRaceInterface::commandLineTrack, str_empty_B028);
            new (&cBELibrary_boltDB) cBEBoltDB;
            new (cBELibrary::profileLib) sProfileLib_B028;
            new (&cBELibrary::rewardDB) cBERewardDB;
            new (&cBELibrary::userAwards) cBEUserAwards;
            cBERules_reset();
            kNullNameField_be_word1 = 0;
            kNullNameField_be = 0;
            WPR_CONSTRUCT(be);
            new (cBEProfileLib::BackupCharProfile) cBECharProfileDB;
        } else {
            ((cBECharProfileDB*)cBEProfileLib::BackupCharProfile)->~cBECharProfileDB();
            cBELibrary::rewardDB.~cBERewardDB();
            // g++'s destruction of the static array: the last profile first, the last character first.
            if (cBELibrary::profileLib != 0) {
                cBECharProfileDB(*profile)[10] = cBELibrary::profileLib + 3;
                while (cBELibrary::profileLib != profile) {
                    profile--;
                    if (*profile != 0) {
                        cBECharProfileDB* record = *profile + 10;
                        while (*profile != record) {
                            record--;
#ifdef HOST
                            record->~cBECharProfileDB();
#else
                            cBECharProfileDB__cBECharProfileDB(record, 0);
#endif /* HOST */
                        }
                    }
                }
            }
            cBELibrary_boltDB.~cBEBoltDB();
            cBXString__cBXString(&cBENewRaceInterface::commandLineTrack, 2);
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", submit__12cBEInterface);
#ifdef SKIP_ASM
/**
 * Does nothing: the base back-end interface's submit (vtable slot 1 of cBEInterface's vtable cBEInterface_vtbl).
 */
void cBEInterface::submit()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", discard__12cBEInterface);
#ifdef SKIP_ASM
/**
 * Does nothing: the base back-end interface's discard (vtable slot 2 of cBEInterface's vtable cBEInterface_vtbl).
 */
void cBEInterface::discard()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", writeToReplayFrame__12cBEInterfaceP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Writes nothing to the replay frame: cBEInterface's writeToReplayFrame has an empty body.
 */
void cBEInterface::writeToReplayFrame(cReplayFramePtr*)
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", readFromReplayFrame__12cBEInterfaceP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Reads nothing from the replay frame: cBEInterface's readFromReplayFrame has an empty body.
 */
void cBEInterface::readFromReplayFrame(cReplayFramePtr*)
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", purgeInterface__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Frees the new-race interface singleton cBENewRaceInterface_instance (a plain delete) and clears it.
 */
void cBENewRaceInterface::purgeInterface()
{
    delete cBENewRaceInterface_instance;
    cBENewRaceInterface_instance = 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getNumberRiders__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Returns the number of riders in the race being set up: cBENewRaceInterface_newRace.iNumberRiders.
 *
 * @return humans + mission riders + AI riders
 */
int cBENewRaceInterface::getNumberRiders() {
    return cBENewRaceInterface_newRace.iNumberRiders;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getNumberHumans__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Returns the number of human riders in the race being set up: cBENewRaceInterface_newRace.iNumberHumans.
 *
 * @return iNumberHumans
 */
int cBENewRaceInterface::getNumberHumans() {
    return cBENewRaceInterface_newRace.iNumberHumans;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getAIRiders_Num__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Returns the number of AI riders in the race being set up: cBENewRaceInterface_newRace.iNumberAI.
 *
 * @return iNumberAI
 */
int cBENewRaceInterface::getAIRiders_Num() {
    return cBENewRaceInterface_newRace.iNumberAI;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getNumberMission__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Returns the number of mission riders in the race being set up: cBENewRaceInterface_newRace.iNumberMissionRiders.
 *
 * @return iNumberMissionRiders
 */
int cBENewRaceInterface::getNumberMission() {
    return cBENewRaceInterface_newRace.iNumberMissionRiders;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setRaceTime__19cBENewRaceInterfacei);
#ifdef SKIP_ASM
/**
 * Sets cBENewRaceInterface_newRace.iRaceTime to @p raceTime (@p self is unused).
 *
 * @param raceTime  the race time
 */
void cBENewRaceInterface::setRaceTime(int raceTime)
{
    cBENewRaceInterface_newRace.iRaceTime = raceTime;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getRaceTime__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Returns cBENewRaceInterface_newRace.iRaceTime (set by cBENewRaceInterface::setRaceTime).
 *
 * @return the race time
 */
int cBENewRaceInterface::getRaceTime() {
    return cBENewRaceInterface_newRace.iRaceTime;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getGameMode__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Returns the race's game mode: the signed byte cBENewRaceInterface_newRace.cGameMode (set by
 * cBENewRaceInterface_setGameMode).
 *
 * @return cGameMode, sign-extended
 */
int cBENewRaceInterface::getGameMode() {
    return cBENewRaceInterface_newRace.cGameMode;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getGameEvent__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Returns the race's game event: the signed byte cBENewRaceInterface_newRace.cGameEvent (set by
 * cBENewRaceInterface_setGameEvent).
 *
 * @return cGameEvent, sign-extended
 */
int cBENewRaceInterface::getGameEvent() {
    return cBENewRaceInterface_newRace.cGameEvent;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getGamePath__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Returns the race's game path: the signed byte cBENewRaceInterface_newRace.cGamePath (0, 1, 2 = online; set by
 * cBENewRaceInterface_setGamePath).
 *
 * @return cGamePath, sign-extended
 */
int cBENewRaceInterface::getGamePath() {
    return cBENewRaceInterface_newRace.cGamePath;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setLocationID__19cBENewRaceInterfacei);
#ifdef SKIP_ASM
/**
 * Sets the race's location: cBENewRaceInterface_newRace.iLocationIdx = @p locationIndex, and sets the flag
 * cBENewRaceInterface::bIsBamLocation to 1.
 *
 * cBENewRaceInterface::bIsBamLocation is read by cBENewRaceInterface::isDebugBAMLocation and cleared by
 * cBENewRaceInterface::setDebugNonBAMLocation (it sits where On Tour keeps
 * cBENewRaceInterface::bIsBamLocation). @p self is unused.
 *
 * @param locationIndex  the location index
 */
void cBENewRaceInterface::setLocationID(int locationIndex)
{
    cBENewRaceInterface_newRace.iLocationIdx = locationIndex;
    cBENewRaceInterface::bIsBamLocation = 1;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setNextLocationID__19cBENewRaceInterfacei);
#ifdef SKIP_ASM
/**
 * Stores @p nextLocation in cBENewRaceInterface::mNextLocation (@p self is unused).
 *
 * @param nextLocation  the location to go to next
 */
void cBENewRaceInterface::setNextLocationID(int nextLocation)
{
    cBENewRaceInterface::mNextLocation = nextLocation;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getNextLocationID__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Returns cBENewRaceInterface::mNextLocation (set by cBENewRaceInterface::setNextLocationID).
 *
 * @return the next location
 */
int cBENewRaceInterface::getNextLocationID() {
    return cBENewRaceInterface::mNextLocation;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", isDebugBAMLocation__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Returns the flag cBENewRaceInterface::bIsBamLocation: set by cBENewRaceInterface::setLocationID when a location is
 * chosen, cleared by cBENewRaceInterface::setDebugNonBAMLocation.
 *
 * @return the flag
 */
int cBENewRaceInterface::isDebugBAMLocation() {
    return cBENewRaceInterface::bIsBamLocation;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setDebugNonBAMLocation__19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Clears the flag cBENewRaceInterface::bIsBamLocation (see cBENewRaceInterface::setLocationID and
 * cBENewRaceInterface::isDebugBAMLocation).
 */
void cBENewRaceInterface::setDebugNonBAMLocation() {
    cBENewRaceInterface::bIsBamLocation = 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setCmdLineTrack__19cBENewRaceInterfacePCc);
#ifdef SKIP_ASM
extern "C" void cBXString_operatorE1(int* string, const char* src);

/**
 * Re-initialises the static string cBENewRaceInterface::commandLineTrack from @p track.
 *
 * Calls cBXString_operatorE1(&cBENewRaceInterface::commandLineTrack, @p track). The string's previous buffer is not
 * released. cBENewRaceInterface_getCmdLineTrack returns a copy. No caller is left in the retail build.
 *
 * @param track  the track name (a C string)
 */
void cBENewRaceInterface::setCmdLineTrack(const char* track)
{
    cBXString_operatorE1(&cBENewRaceInterface::commandLineTrack, track);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", cBENewRaceInterface_getCmdLineTrack);
#ifdef SKIP_ASM
extern "C" void cBXString_cBXString1(void*, int*);

/**
 * Returns a copy of the static string cBENewRaceInterface::commandLineTrack (set by
 * cBENewRaceInterface::setCmdLineTrack): copy-constructs @p self from it.
 *
 * @return @p self, the returned cBXString
 */
void* cBENewRaceInterface::getCmdLineTrack()
{
    cBXString_cBXString1(this, &cBENewRaceInterface::commandLineTrack);
    return ((void*)this);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setNewRaceActive__19cBENewRaceInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets bIsActive (+0x8) of the new-race interface singleton cBENewRaceInterface_instance to @p isActive.
 *
 * @param isActive  1 while the interface may be used, 0 otherwise
 */
void cBENewRaceInterface::setNewRaceActive(bool isActive) {
    cBENewRaceInterface_instance->bIsActive = isActive;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", __19cBENewRaceInterface);
#ifdef SKIP_ASM
/**
 * Constructs the new-race interface in place (its vptr at +0xC: cBENewRaceInterface_vtbl).
 *
 * The vtable's submit and discard (slots 1, 2) are cBENewRaceInterface::submit and cBENewRaceInterface::discard; the
 * replay slots are cBEInterface's.
 */
cBENewRaceInterface::cBENewRaceInterface()
{
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", purgeInterface__21cBENewPlayerInterface);
#ifdef SKIP_ASM
/**
 * Frees the new-player interface singleton cBENewPlayerInterface_instance (a plain delete)
 * and clears it.
 */
void cBENewPlayerInterface::purgeInterface()
{
    delete cBENewPlayerInterface_instance;
    cBENewPlayerInterface_instance = 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setNewPlayerActive__21cBENewPlayerInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets bIsActive (+0x8) of the new-player interface singleton cBENewPlayerInterface_instance to @p isActive.
 *
 * @param isActive  1 while the interface may be used, 0 otherwise
 */
void cBENewPlayerInterface::setNewPlayerActive(bool isActive) {
    cBENewPlayerInterface_instance->bIsActive = isActive;
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", submit__19cBEMissionInterface);
#ifdef SKIP_ASM
/**
 * Does nothing: the mission interface's submit (slot 1 of its vtable cBEMissionInterface_vtbl).
 */
void cBEMissionInterface::submit()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", discard__19cBEMissionInterface);
#ifdef SKIP_ASM
/**
 * Does nothing: the mission interface's discard (slot 2 of its vtable cBEMissionInterface_vtbl).
 */
void cBEMissionInterface::discard()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", purgeInterface__19cBEMissionInterface);
#ifdef SKIP_ASM
/**
 * Frees the mission interface singleton cBEMissionInterface_instance (a plain delete) and clears it.
 */
void cBEMissionInterface::purgeInterface()
{
    delete cBEMissionInterface_instance;
    cBEMissionInterface_instance = 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getNextSessionID__19cBEMissionInterface);
#ifdef SKIP_ASM
/**
 * Returns the mission interface's next session ID (+0x10): the session point the map overlay chose, which
 * cBEMissionInterface::setNextSessionID stores.
 *
 * @return the flag
 */
int cBEMissionInterface::getNextSessionID()
{
    return ((int)nextSessionID);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setNextSessionID__19cBEMissionInterfaceUi);
#ifdef SKIP_ASM
/**
 * Sets the mission interface's next session ID (+0x10), which cBEMissionInterface::getNextSessionID returns.
 *
 * @param sessionID  the session point to start the next session at
 */
void cBEMissionInterface::setNextSessionID(unsigned int sessionID)
{
    nextSessionID = sessionID;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setMissionActive__19cBEMissionInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets bIsActive (+0x8) of the mission interface singleton cBEMissionInterface_instance to @p isActive.
 *
 * @param isActive  1 while the interface may be used, 0 otherwise
 */
void cBEMissionInterface::setMissionActive(bool isActive) {
    cBEMissionInterface_instance->bIsActive = isActive;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", __19cBEMissionInterface);
#ifdef SKIP_ASM
/**
 * Constructs the mission interface in place (its vptr at +0xC: cBEMissionInterface_vtbl).
 *
 * The vtable holds cBEMissionInterface::submit / cBEMissionInterface::discard (submit, discard) and
 * cBEMissionInterface::writeToReplayFrame / cBEMissionInterface::readFromReplayFrame (replay write, read).
 */
cBEMissionInterface::cBEMissionInterface()
{
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", purgeInterface__18cBEOptionInterface);
#ifdef SKIP_ASM
/**
 * Frees the option interface singleton cBEOptionInterface_instance (a plain delete) and clears it.
 */
void cBEOptionInterface::purgeInterface()
{
    delete cBEOptionInterface_instance;
    cBEOptionInterface_instance = 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", cBEOptionInterface_getOptions);
#ifdef SKIP_ASM
struct sBEOpt_BE10 { int v[0xA2]; };
extern sBEOpt_BE10 cBEOptionInterface_mOption;

/**
 * Returns a copy of the option block: copies all 0x288 bytes of cBEOptionInterface_mOption to @p dst.
 *
 * @param dst  the returned option block
 * @return @p dst
 */
extern "C" sBEOpt_BE10* cBEOptionInterface_getOptions(sBEOpt_BE10* dst)
{
    *dst = cBEOptionInterface_mOption;
    return dst;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", cBEOptionInterface_setOptions);
#ifdef SKIP_ASM
/**
 * Replaces the option block: copies the 0x288 bytes at @p src into cBEOptionInterface_mOption (@p self is unused).
 *
 * @param src  the new options
 */
extern "C" void cBEOptionInterface_setOptions(cBEOptionInterface* self, sBEOpt_BE10* src)
{
    cBEOptionInterface_mOption = *src;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setUseMetricUnits__18cBEOptionInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets the metric-units option: bit 19 of the first option word (cBEOptionInterface_mOption) = @p useMetricUnits != 0.
 *
 * @param useMetricUnits  nonzero for metric units
 */
void cBEOptionInterface::setUseMetricUnits(bool useMetricUnits)
{
    int enabled = useMetricUnits != 0;
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0x80000) | (enabled << 19);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setUseWidescreen__18cBEOptionInterfaceUc);
#ifdef SKIP_ASM
/**
 * Sets the widescreen option: bits 20-21 of the first option word (cBEOptionInterface_mOption) = @p widescreen & 3.
 *
 * @param widescreen  the widescreen mode, 0-3
 */
void cBEOptionInterface::setUseWidescreen(unsigned char widescreen)
{
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0x300000) | ((widescreen & 3) << 20);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setLanguage__18cBEOptionInterfaceUc);
#ifdef SKIP_ASM
/**
 * Sets the language option: bits 22-24 of the first option word (cBEOptionInterface_mOption) = @p language & 7.
 *
 * @param language  the language index, 0-7
 */
void cBEOptionInterface::setLanguage(unsigned char language)
{
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0x1C00000) | ((language & 7) << 22);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setBrightness__18cBEOptionInterfaceUc);
#ifdef SKIP_ASM
/**
 * Sets the brightness option: bits 25-28 of the first option word (cBEOptionInterface_mOption) = @p brightness & 0xF.
 *
 * @param brightness  the brightness level, 0-15
 */
void cBEOptionInterface::setBrightness(unsigned char brightness)
{
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0x1E000000) | ((brightness & 0xF) << 25);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setReplayOption__18cBEOptionInterfaceUc);
#ifdef SKIP_ASM
/**
 * Sets the replay option: bit 29 of the first option word (cBEOptionInterface_mOption) = @p replayOption & 1.
 *
 * @param replayOption  the replay setting, 0 or 1
 */
void cBEOptionInterface::setReplayOption(unsigned char replayOption)
{
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0x20000000) | ((replayOption & 1) << 29);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getUseAutoLoad__18cBEOptionInterface);
#ifdef SKIP_ASM
/**
 * Returns 0 (a constant: the option it would report is always off).
 *
 * @return 0
 */
int cBEOptionInterface::getUseAutoLoad() {
    return 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getLanguage__18cBEOptionInterface);
#ifdef SKIP_ASM
/**
 * Returns the language option: bits 22-24 of the first option word (cBEOptionInterface_mOption).
 *
 * @return the language index, 0-7
 */
int cBEOptionInterface::getLanguage()
{
    return ((unsigned)cBEOptionInterface_mOption.v[0] >> 22) & 7;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setSoundMode__18cBEOptionInterfaceUc);
#ifdef SKIP_ASM
/**
 * Sets the sound mode: bits 12-13 of the first option word (cBEOptionInterface_mOption) = @p soundMode & 3.
 *
 * @param soundMode  the sound output mode, 0-3
 */
void cBEOptionInterface::setSoundMode(unsigned char soundMode)
{
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0x3000) | ((soundMode & 3) << 12);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setAudioMix__18cBEOptionInterfaceUc);
#ifdef SKIP_ASM
/**
 * Sets the audio mix: bits 14-15 of the first option word (cBEOptionInterface_mOption) = @p audioMix & 3.
 *
 * @param audioMix  the mix setting, 0-3
 */
void cBEOptionInterface::setAudioMix(unsigned char audioMix)
{
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0xC000) | ((audioMix & 3) << 14);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setRadioBigVolume__18cBEOptionInterfaceUc);
#ifdef SKIP_ASM
/**
 * Sets the music (radio) volume: bits 0-3 of the first option word (cBEOptionInterface_mOption) = @p radioVolume & 0xF.
 *
 * @param radioVolume  the volume, 0-15
 */
void cBEOptionInterface::setRadioBigVolume(unsigned char radioVolume)
{
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0xF) | (radioVolume & 0xF);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setCharacterVolume__18cBEOptionInterfaceUc);
#ifdef SKIP_ASM
/**
 * Sets the character (speech) volume: bits 4-7 of the first option word (cBEOptionInterface_mOption) =
 * @p charVolume & 0xF.
 *
 * @param charVolume  the volume, 0-15
 */
void cBEOptionInterface::setCharacterVolume(unsigned char charVolume)
{
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0xF0) | ((charVolume & 0xF) << 4);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setSFXVolume__18cBEOptionInterfaceUc);
#ifdef SKIP_ASM
/**
 * Sets the sound-effects volume: bits 8-11 of the first option word (cBEOptionInterface_mOption) = @p sfxVolume & 0xF.
 *
 * @param sfxVolume  the volume, 0-15
 */
void cBEOptionInterface::setSFXVolume(unsigned char sfxVolume)
{
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0xF00) | ((sfxVolume & 0xF) << 8);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setUseArcadeSFX__18cBEOptionInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets the arcade sound-effects option: bit 16 of the first option word (cBEOptionInterface_mOption) =
 * @p useArcadeSfx != 0.
 *
 * @param useArcadeSfx  nonzero to enable
 */
void cBEOptionInterface::setUseArcadeSFX(bool useArcadeSfx)
{
    int enabled = useArcadeSfx != 0;
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0x10000) | (enabled << 16);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setUseDJSpeechSFX__18cBEOptionInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets the DJ speech option: bit 17 of the first option word (cBEOptionInterface_mOption) = @p useDJSpeech != 0.
 *
 * @param useDJSpeech  nonzero to enable
 */
void cBEOptionInterface::setUseDJSpeechSFX(bool useDJSpeech)
{
    int enabled = useDJSpeech != 0;
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0x20000) | (enabled << 17);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setUseVOIP__18cBEOptionInterfacei);
#ifdef SKIP_ASM
/**
 * Sets the voice-chat option: bit 18 of the first option word (cBEOptionInterface_mOption) = @p useVoip != 0.
 *
 * @param useVoip  nonzero to enable
 */
void cBEOptionInterface::setUseVOIP(int useVoip)
{
    int enabled = useVoip != 0;
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & ~0x40000) | (enabled << 18);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getSoundMode__18cBEOptionInterface);
#ifdef SKIP_ASM
/**
 * Returns the sound mode: bits 12-13 of the first option word (cBEOptionInterface_mOption).
 *
 * @return the sound output mode, 0-3
 */
int cBEOptionInterface::getSoundMode()
{
    return ((unsigned)cBEOptionInterface_mOption.v[0] >> 12) & 3;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getAudioMix__18cBEOptionInterface);
#ifdef SKIP_ASM
/**
 * Returns the audio mix: bits 14-15 of the first option word (cBEOptionInterface_mOption).
 *
 * @return the mix setting, 0-3
 */
int cBEOptionInterface::getAudioMix()
{
    return ((unsigned)cBEOptionInterface_mOption.v[0] >> 14) & 3;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getRadioBigVolume__18cBEOptionInterface);
#ifdef SKIP_ASM
/**
 * Returns the music (radio) volume: bits 0-3 of the first option word (cBEOptionInterface_mOption).
 *
 * @return the volume, 0-15
 */
int cBEOptionInterface::getRadioBigVolume()
{
    return cBEOptionInterface_mOption.v[0] & 0xF;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", cBEOptionInterface_getCharacterVolume);
#ifdef SKIP_ASM
/**
 * Returns the character (speech) volume: bits 4-7 of the first option word (its first byte shifted right by 4).
 *
 * @return the volume, 0-15
 */
extern "C" ulong cBEOptionInterface_getCharacterVolume(void)
{
    return (ulong)*(unsigned char*)&cBEOptionInterface_mOption >> 4;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getSFXVolume__18cBEOptionInterface);
#ifdef SKIP_ASM
/**
 * Returns the sound-effects volume: bits 8-11 of the first option word (cBEOptionInterface_mOption).
 *
 * @return the volume, 0-15
 */
int cBEOptionInterface::getSFXVolume()
{
    return ((unsigned)cBEOptionInterface_mOption.v[0] >> 8) & 0xF;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getUseArcadeSFX__18cBEOptionInterface);
#ifdef SKIP_ASM
extern char D_00535612[];

/**
 * Returns the arcade sound-effects option: bit 16 of the first option word, read as bit 0 of its upper halfword
 * (D_00535612 = cBEOptionInterface_mOption + 2).
 *
 * @return 1 when enabled, else 0
 */
int cBEOptionInterface::getUseArcadeSFX()
{
    int upperHalf = *(short*)D_00535612;
    return upperHalf & 1;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getUseDJSpeechSFX__18cBEOptionInterface);
#ifdef SKIP_ASM
/**
 * Returns the DJ speech option: bit 17 of the first option word (cBEOptionInterface_mOption).
 *
 * @return 1 when enabled, else 0
 */
int cBEOptionInterface::getUseDJSpeechSFX()
{
    return (cBEOptionInterface_mOption.v[0] >> 17) & 1;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getUseVOIP__18cBEOptionInterface);
#ifdef SKIP_ASM
/**
 * Returns the voice-chat option: bit 18 of the first option word (cBEOptionInterface_mOption).
 *
 * @return 1 when enabled, else 0
 */
int cBEOptionInterface::getUseVOIP()
{
    return (cBEOptionInterface_mOption.v[0] >> 18) & 1;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setQuickKeyMessage__18cBEOptionInterfaceiPCc);
#ifdef SKIP_ASM
extern char D_00535617[];

/**
 * Copies @p name into quick-chat message slot @p idx: the 64-byte entries starting at cBEOptionInterface_mOption + 7.
 *
 * No length or bounds check (strcpy). @p self is unused.
 *
 * @param idx  the message slot
 * @param name  the message text
 */
void cBEOptionInterface::setQuickKeyMessage(int idx, const char* name)
{
    strcpy(D_00535617 + (idx << 6), name);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", cBEOptionInterface_setHUDDetail);
#ifdef SKIP_ASM
/**
 * Sets bits 30-31 of the first option word (cBEOptionInterface_mOption) to @p value (shifted left by 30, not masked).
 *
 * cBEOptionInterface::defaultHUD, the HUD step of cBEOptionInterface::revert, resets the same two bits to 0.
 *
 * @param value  the new value of the top bits
 */
void cBEOptionInterface::setHUDDetail(int value)
{
    cBEOptionInterface_mOption.v[0] = (cBEOptionInterface_mOption.v[0] & 0x3FFFFFFF) | (value << 30);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setVtDelta__18cBEOptionInterfaceSc);
#ifdef SKIP_ASM
extern char D_00535615[];

/**
 * Stores @p vertDelta as the signed byte at cBEOptionInterface_mOption + 5 (where On Tour keeps the vertical screen offset
 * iVtDelta). @p self is unused.
 *
 * @param vertDelta  the new value
 */
void cBEOptionInterface::setVtDelta(signed char vertDelta)
{
    *(char*)D_00535615 = vertDelta;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setHzDelta__18cBEOptionInterfaceSc);
#ifdef SKIP_ASM
extern char D_00535616[];

/**
 * Stores @p horzDelta as the signed byte at cBEOptionInterface_mOption + 6 (where On Tour keeps the horizontal screen offset
 * iHzDelta). @p self is unused.
 *
 * @param horzDelta  the new value
 */
void cBEOptionInterface::setHzDelta(signed char horzDelta)
{
    *(char*)D_00535616 = horzDelta;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setOptionActive__18cBEOptionInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets bIsActive (+0x8) of the option interface singleton cBEOptionInterface_instance to @p isActive.
 *
 * @param isActive  1 while the interface may be used, 0 otherwise
 */
void cBEOptionInterface::setOptionActive(bool isActive) {
    cBEOptionInterface_instance->bIsActive = isActive;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", __18cBEOptionInterface);
#ifdef SKIP_ASM
/**
 * Constructs the option interface in place (its vptr at +0xC: cBEOptionInterface_vtbl).
 *
 * The vtable's submit and discard are cBEOptionInterface::submit and cBEOptionInterface::discard; the replay slots are
 * cBEInterface's.
 */
cBEOptionInterface::cBEOptionInterface()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", cBERules_reset);
#ifdef SKIP_ASM
// MEM_fill looks like memset(dst, value, size).
extern "C" void* MEM_fill(void* dst, int value, int size);

/**
 * Clears the 0x20-byte rules block cBERules_mRules (MEM_fill with 0).
 *
 * The block holds two 12-byte bragging-rights records {flags, starting points, head-start seconds} and the "my rules"
 * pair {flags, AI head-start seconds} (On Tour tBERuleOptionDB, which has four records); be/beintoption's cBERules_getPlayerStartDelaySecs
 * .. cBERules_swap read and swap them. The unit's static initializer calls it.
 */
extern "C" void cBERules_reset()
{
    MEM_fill(((char*)&cBERules_mRules), 0, 0x20);
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", purgeInterface__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Frees the network interface singleton cBENetworkInterface_instance (a plain delete) and clears it.
 */
void cBENetworkInterface::purgeInterface()
{
    delete cBENetworkInterface_instance;
    cBENetworkInterface_instance = 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setIsNetworkGame__19cBENetworkInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets cBENetworkInterface_networkOpt.bIsNetworkGame (whether the race is an online one). @p self is unused.
 *
 * @param isNetworkGame  nonzero for an online game
 */
void cBENetworkInterface::setIsNetworkGame(bool isNetworkGame)
{
    cBENetworkInterface_networkOpt.bIsNetworkGame = isNetworkGame;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getIsNetworkGame__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns cBENetworkInterface_networkOpt.bIsNetworkGame (nonzero in an online game).
 *
 * @return bIsNetworkGame
 */
int cBENetworkInterface::getIsNetworkGame() {
    return cBENetworkInterface_networkOpt.bIsNetworkGame;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setIsRankedGame__19cBENetworkInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets cBENetworkInterface_networkOpt.bIsRankedGame. @p self is unused.
 *
 * @param isRanked  nonzero for a ranked game
 */
void cBENetworkInterface::setIsRankedGame(bool isRanked)
{
    cBENetworkInterface_networkOpt.bIsRankedGame = isRanked;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getIsRankedGame__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns whether the online game is ranked (cBENetworkInterface_networkOpt.bIsRankedGame).
 *
 * @return bIsRankedGame
 */
int cBENetworkInterface::getIsRankedGame() {
    return cBENetworkInterface_networkOpt.bIsRankedGame;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setIsHost__19cBENetworkInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets cBENetworkInterface_networkOpt.bIsHost: whether this console hosts the online game. @p self is
 * unused.
 *
 * @param isHost  nonzero when hosting
 */
void cBENetworkInterface::setIsHost(bool isHost)
{
    cBENetworkInterface_networkOpt.bIsHost = isHost;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getIsHost__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns cBENetworkInterface_networkOpt.bIsHost: nonzero when this console hosts the online game.
 *
 * @return bIsHost
 */
int cBENetworkInterface::getIsHost() {
    return cBENetworkInterface_networkOpt.bIsHost;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setPort__19cBENetworkInterfacei);
#ifdef SKIP_ASM
/**
 * Sets cBENetworkInterface_networkOpt.iPort, the network port. @p self is unused.
 *
 * @param port  the port
 */
void cBENetworkInterface::setPort(int port)
{
    cBENetworkInterface_networkOpt.iPort = port;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getPort__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns cBENetworkInterface_networkOpt.iPort, the network port.
 *
 * @return iPort
 */
int cBENetworkInterface::getPort() {
    return cBENetworkInterface_networkOpt.iPort;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setLatency__19cBENetworkInterfacef);
#ifdef SKIP_ASM
/**
 * Sets cBENetworkInterface_networkOpt.fLatency, the measured network latency.
 *
 * @param latency  the latency
 */
void cBENetworkInterface::setLatency(float latency) {
    cBENetworkInterface_networkOpt.fLatency = latency;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getLatency__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns cBENetworkInterface_networkOpt.fLatency, the network latency.
 *
 * @return fLatency
 */
float cBENetworkInterface::getLatency() {
    return cBENetworkInterface_networkOpt.fLatency;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setClientID__19cBENetworkInterfacei);
#ifdef SKIP_ASM
/**
 * Sets cBENetworkInterface_networkOpt.iClientID. @p self is unused.
 *
 * @param clientID  the client id
 */
void cBENetworkInterface::setClientID(int clientID)
{
    cBENetworkInterface_networkOpt.iClientID = clientID;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getClientID__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns this console's network client id (cBENetworkInterface_networkOpt.iClientID).
 *
 * @return iClientID
 */
int cBENetworkInterface::getClientID() {
    return cBENetworkInterface_networkOpt.iClientID;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setHostName__19cBENetworkInterfacePCc);
#ifdef SKIP_ASM
/**
 * Copies @p name into cBENetworkInterface_networkOpt.strHostName (cBENetworkInterface_networkOpt.strHostName, 120 bytes; strcpy, no length check).
 *
 * @param name  the host name
 */
// Copies the caller's name string (a1) into a static buffer; the receiver (a0) is unused.
void cBENetworkInterface::setHostName(const char* name)
{
    strcpy(cBENetworkInterface_networkOpt.strHostName, name);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getHostName__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns the online game's host name (cBENetworkInterface_networkOpt.strHostName).
 *
 * @return the host name buffer
 */
void* cBENetworkInterface::getHostName() {
    return cBENetworkInterface_networkOpt.strHostName;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setGameName__19cBENetworkInterfacePCc);
#ifdef SKIP_ASM
/**
 * Copies @p name into cBENetworkInterface_networkOpt.strGameName (cBENetworkInterface_networkOpt.strGameName, 120 bytes; strcpy, no length check).
 *
 * @param name  the online game's name
 */
// Copies the caller's name string (a1) into a static buffer; the receiver (a0) is unused.
void cBENetworkInterface::setGameName(const char* name)
{
    strcpy(cBENetworkInterface_networkOpt.strGameName, name);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getGameName__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns the online game's name (cBENetworkInterface_networkOpt.strGameName).
 *
 * @return the game name buffer
 */
void* cBENetworkInterface::getGameName() {
    return cBENetworkInterface_networkOpt.strGameName;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setPassword__19cBENetworkInterfacePCc);
#ifdef SKIP_ASM
/**
 * Copies @p name into cBENetworkInterface_networkOpt.strPassword (cBENetworkInterface_networkOpt.strPassword, 30 bytes; strcpy, no length check).
 *
 * @param name  the game password
 */
// Copies the caller's name string (a1) into a static buffer; the receiver (a0) is unused.
void cBENetworkInterface::setPassword(const char* name)
{
    strcpy(cBENetworkInterface_networkOpt.strPassword, name);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getPassword__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns the online game's password (cBENetworkInterface_networkOpt.strPassword).
 *
 * @return the password buffer
 */
void* cBENetworkInterface::getPassword() {
    return cBENetworkInterface_networkOpt.strPassword;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setNetworkActive__19cBENetworkInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets bIsActive of the network interface singleton cBENetworkInterface_instance to @p isActive.
 *
 * @param isActive  1 while the interface may be used, 0 otherwise
 */
void cBENetworkInterface::setNetworkActive(bool isActive) {
    cBENetworkInterface_instance->bIsActive = isActive;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setMyCharacterID__19cBENetworkInterfacei);
#ifdef SKIP_ASM
/**
 * Sets cBENetworkInterface_networkOpt.MyCharacterID: this player's character in the online race.
 * @p self is unused.
 *
 * @param characterID  the character id
 */
void cBENetworkInterface::setMyCharacterID(int characterID)
{
    cBENetworkInterface_networkOpt.MyCharacterID = characterID;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getMyCharacterID__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns this player's character id (cBENetworkInterface_networkOpt.MyCharacterID).
 *
 * @return this player's character id
 */
int cBENetworkInterface::getMyCharacterID() {
    return cBENetworkInterface_networkOpt.MyCharacterID;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setOpponentCharacterID__19cBENetworkInterfacei);
#ifdef SKIP_ASM
/**
 * Sets cBENetworkInterface_networkOpt.OpponentCharacterID: the remote player's character. @p self is
 * unused.
 *
 * @param characterID  the character id
 */
void cBENetworkInterface::setOpponentCharacterID(int characterID)
{
    cBENetworkInterface_networkOpt.OpponentCharacterID = characterID;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getOpponentCharacterID__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns the online opponent's character id (cBENetworkInterface_networkOpt.OpponentCharacterID).
 *
 * @return the remote player's character id
 */
int cBENetworkInterface::getOpponentCharacterID() {
    return cBENetworkInterface_networkOpt.OpponentCharacterID;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setMyStats__19cBENetworkInterfaceRC11tRiderStats);
#ifdef SKIP_ASM
/**
 * Copies the 0xAC-byte rider stats at @p src into cBENetworkInterface_networkOpt.MyStats. @p self is
 * unused.
 *
 * @param src  this player's rider stats (tRiderStats)
 */
void cBENetworkInterface::setMyStats(const tRiderStats& src)
{
    (*(&cBENetworkInterface_networkOpt.MyStats)) = src;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getMyStats__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns the address of cBENetworkInterface_networkOpt.MyStats, this player's rider stats.
 *
 * @return the stats block
 */
tRiderStats* cBENetworkInterface::getMyStats() {
    return (&cBENetworkInterface_networkOpt.MyStats);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setOpponentStats__19cBENetworkInterfaceRC11tRiderStats);
#ifdef SKIP_ASM
/**
 * Copies the 0xAC-byte rider stats at @p src into cBENetworkInterface_networkOpt.OpponentStats. @p self
 * is unused.
 *
 * @param src  the remote player's rider stats (tRiderStats)
 */
void cBENetworkInterface::setOpponentStats(const tRiderStats& src)
{
    (*(&cBENetworkInterface_networkOpt.OpponentStats)) = src;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getOpponentStats__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns the address of cBENetworkInterface_networkOpt.OpponentStats, the remote player's rider stats.
 *
 * @return the stats block
 */
tRiderStats* cBENetworkInterface::getOpponentStats() {
    return (&cBENetworkInterface_networkOpt.OpponentStats);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getOpponentName__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns the address of the 16-byte name buffer cBENetworkInterface_networkOpt.strOpponentName, the opponent's name
 * (filled by cBENetworkInterface::setOpponentName; prefixes received chat lines).
 *
 * @return the name buffer
 */
void* cBENetworkInterface::getOpponentName() {
    return cBENetworkInterface_networkOpt.strOpponentName;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getMyName__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns the address of the 16-byte name buffer cBENetworkInterface_networkOpt.strMyName, this player's online name
 * (filled by cBENetworkInterface::setMyName; prefixes our own chat lines).
 *
 * @return the name buffer
 */
void* cBENetworkInterface::getMyName() {
    return cBENetworkInterface_networkOpt.strMyName;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setOpponentAttributes__19cBENetworkInterfacePCUc);
#ifdef SKIP_ASM
/**
 * Copies the 7 attribute bytes at @p attributes into cBENetworkInterface_networkOpt.oppCharacterAttributes (a 7-byte
 * block copy). The interface itself is not used.
 *
 * @param attributes  the remote rider's seven attribute levels
 */
void cBENetworkInterface::setOpponentAttributes(const unsigned char* attributes)
{
    __builtin_memcpy(cBENetworkInterface_networkOpt.oppCharacterAttributes, attributes, 7);
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getOpponentAttributes__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns cBENetworkInterface_networkOpt.oppCharacterAttributes, the remote rider's 7 attribute bytes.
 *
 * @return the attribute bytes
 */
unsigned char* cBENetworkInterface::getOpponentAttributes() {
    return cBENetworkInterface_networkOpt.oppCharacterAttributes;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getRankedGameCharacterLevel__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns the constant 8.
 *
 * @return 8
 */
int cBENetworkInterface::getRankedGameCharacterLevel() {
    return 8;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", getOverallOpponentLevel__19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Returns the opponent's overall level: the sum of the 7 bytes of oppCharacterAttributes divided by 35.
 *
 * @return the overall level
 */
int cBENetworkInterface::getOverallOpponentLevel()
{
    int sum = 0;
    for (int i = 0; i < 7; i++) {
        sum += cBENetworkInterface_networkOpt.oppCharacterAttributes[i];
    }
    return sum / 35;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", __19cBENetworkInterface);
#ifdef SKIP_ASM
/**
 * Constructs the network interface in place (its vptr at +0xC: cBENetworkInterface_vtbl).
 *
 * The vtable's submit and discard are cBENetworkInterface::submit / cBENetworkInterface::discard (copy networkOpt to
 * and from the library).
 */
cBENetworkInterface::cBENetworkInterface()
{
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", purgeInterface__16cBEStatInterface);
#ifdef SKIP_ASM
/**
 * Frees the stat interface singleton cBEStatInterface_instance (a plain delete) and clears it.
 */
void cBEStatInterface::purgeInterface()
{
    delete cBEStatInterface_instance;
    cBEStatInterface_instance = 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setStatActive__16cBEStatInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets bIsActive (+0x8) of the stat interface singleton cBEStatInterface_instance to @p isActive.
 *
 * @param isActive  1 while the interface may be used, 0 otherwise
 */
void cBEStatInterface::setStatActive(bool isActive) {
    cBEStatInterface_instance->bIsActive = isActive;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", __16cBEStatInterface);
#ifdef SKIP_ASM
/**
 * Constructs the stat interface in place (its vptr at +0xC: cBEStatInterface_vtbl).
 */
cBEStatInterface::cBEStatInterface()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", submit__21cBECharacterInterface);
#ifdef SKIP_ASM
/**
 * Does nothing: the character interface's submit (slot 1 of its vtable cBECharacterInterface_vtbl).
 */
void cBECharacterInterface::submit()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", discard__21cBECharacterInterface);
#ifdef SKIP_ASM
/**
 * Does nothing: the character interface's discard (slot 2 of its vtable cBECharacterInterface_vtbl).
 */
void cBECharacterInterface::discard()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", submit__16cBESaveInterface);
#ifdef SKIP_ASM
/**
 * Does nothing: the save interface's submit (slot 1 of its vtable cBESaveInterface_vtbl).
 */
void cBESaveInterface::submit()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", discard__16cBESaveInterface);
#ifdef SKIP_ASM
/**
 * Does nothing: the save interface's discard (slot 2 of its vtable cBESaveInterface_vtbl).
 */
void cBESaveInterface::discard()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", purgeInterface__16cBEBAGTInterface);
#ifdef SKIP_ASM
/**
 * Frees the BAGT (board and grab tricks) interface singleton cBEBAGTInterface_instance (a plain
 * delete) and clears it.
 */
void cBEBAGTInterface::purgeInterface()
{
    delete cBEBAGTInterface_instance;
    cBEBAGTInterface_instance = 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setBAGTActive__16cBEBAGTInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets bIsActive (+0x8) of the BAGT interface singleton cBEBAGTInterface_instance to @p isActive.
 *
 * @param isActive  1 while the interface may be used, 0 otherwise
 */
void cBEBAGTInterface::setBAGTActive(bool isActive) {
    cBEBAGTInterface_instance->bIsActive = isActive;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", __16cBEBAGTInterface);
#ifdef SKIP_ASM
/**
 * Constructs the BAGT interface in place (its vptr at +0xC: cBEBAGTInterface_vtbl).
 *
 * The vtable's submit and discard are cBEBAGTInterface::submit and cBEBAGTInterface::discard.
 */
cBEBAGTInterface::cBEBAGTInterface()
{
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", purgeInterface__17cBEScoreInterface);
#ifdef SKIP_ASM
/**
 * Frees the score interface singleton cBEScoreInterface_instance (a plain delete) and clears it.
 */
void cBEScoreInterface::purgeInterface()
{
    delete cBEScoreInterface_instance;
    cBEScoreInterface_instance = 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", isNewPersonalHighScore__17cBEScoreInterface);
#ifdef SKIP_ASM
/**
 * Returns 1 if either profile set a new personal high score: the words at +0x10 or +0x14 are nonzero.
 *
 * cBEScoreInterface::discard clears both words.
 *
 * @return 1 or 0
 */
int cBEScoreInterface::isNewPersonalHighScore()
{
    int var_3;

    var_3 = 0;
    if (((bNewHighScore[0]) != 0) || ((bNewHighScore[1]) != 0)) {
        var_3 = 1;
    }
    return var_3;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", isNewTrackHighScore__C17cBEScoreInterface);
#ifdef SKIP_ASM
/**
 * Returns 1 if either profile set a new track high score: the index words at +0x18 or +0x1C are not negative.
 *
 * cBEScoreInterface::discard resets both to -1.
 *
 * @return 1 or 0
 */
int cBEScoreInterface::isNewTrackHighScore() const
{
    int var_3;

    var_3 = 0;
    if (((mNewTrackHighScoreIndex[0]) >= 0) || ((mNewTrackHighScoreIndex[1]) >= 0)) {
        var_3 = 1;
    }
    return var_3;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", GetRiderNewTrackHighScoreIndex__C17cBEScoreInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the new track high-score index of profile @p profileIndex (mNewTrackHighScoreIndex).
 *
 * @param profileIndex  the profile, 0 or 1
 * @return the high-score table index, or -1 when the profile set none
 */
int cBEScoreInterface::GetRiderNewTrackHighScoreIndex(int profileIndex) const {
    return mNewTrackHighScoreIndex[profileIndex];
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setScoreActive__17cBEScoreInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets bIsActive (+0x8) of the score interface singleton cBEScoreInterface_instance to @p isActive.
 *
 * @param isActive  1 while the interface may be used, 0 otherwise
 */
void cBEScoreInterface::setScoreActive(bool isActive) {
    cBEScoreInterface_instance->bIsActive = isActive;
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", submit__16cBEEconInterface);
#ifdef SKIP_ASM
/**
 * Does nothing: the economy interface's submit (slot 1 of its vtable cBEEconInterface_vtbl).
 */
void cBEEconInterface::submit()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", discard__16cBEEconInterface);
#ifdef SKIP_ASM
/**
 * Does nothing: the economy interface's discard (slot 2 of its vtable cBEEconInterface_vtbl).
 */
void cBEEconInterface::discard()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", purgeInterface__22cBEAggressionInterface);
#ifdef SKIP_ASM
/**
 * Frees the aggression interface singleton cBEAggressionInterface_instance (a plain delete) and
 * clears it.
 */
void cBEAggressionInterface::purgeInterface()
{
    delete cBEAggressionInterface_instance;
    cBEAggressionInterface_instance = 0;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", setAggressionActive__22cBEAggressionInterfaceb);
#ifdef SKIP_ASM
/**
 * Sets bIsActive (+0x8) of the aggression interface singleton cBEAggressionInterface_instance to @p isActive.
 *
 * @param isActive  1 while the interface may be used, 0 otherwise
 */
void cBEAggressionInterface::setAggressionActive(bool isActive) {
    cBEAggressionInterface_instance->bIsActive = isActive;
}
#endif
//100%
INCLUDE_ASM("be/all_in_one_be", __22cBEAggressionInterface);
#ifdef SKIP_ASM
/**
 * Constructs the aggression interface in place (its vptr at +0xC: cBEAggressionInterface_vtbl).
 */
cBEAggressionInterface::cBEAggressionInterface()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", purgeState__15cBEPreRaceState);
#ifdef SKIP_ASM
/**
 * Frees the cBEPreRaceState singleton and clears its pointer.
 *
 * The object goes to operator delete without a destructor call; cBEPreRaceState::instance is set to 0 so the next
 * cBEPreRaceState_getState() creates a new one.
 */
void cBEPreRaceState::purgeState()
{
    operator_delete((int*)cBEPreRaceState::instance);
    cBEPreRaceState::instance = 0;
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", __15cBEPreRaceState);
#ifdef SKIP_ASM
/**
 * Constructs the pre-race back-end state; its nextState is left unset (getState builds the singleton with one).
 */
cBEPreRaceState::cBEPreRaceState()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", purgeState__12cBERaceState);
#ifdef SKIP_ASM
/**
 * Frees the cBERaceState singleton and clears its pointer.
 *
 * The object goes to operator delete without a destructor call; cBERaceState::instance is set to 0 so the next
 * cBERaceState_getState() creates a new one.
 */
void cBERaceState::purgeState()
{
    operator_delete((int*)cBERaceState::instance);
    cBERaceState::instance = 0;
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", __12cBERaceState);
#ifdef SKIP_ASM
/**
 * Constructs the race back-end state; its nextState is left unset (getState builds the singleton with one).
 */
cBERaceState::cBERaceState()
{
}
#endif

//100%
INCLUDE_ASM("be/all_in_one_be", purgeState__16cBEPostRaceState);
#ifdef SKIP_ASM
/**
 * Frees the cBEPostRaceState singleton and clears its pointer.
 *
 * The object goes to operator delete without a destructor call; cBEPostRaceState::instance is set to 0 so the next
 * cBEPostRaceState_getState() creates a new one.
 */
void cBEPostRaceState::purgeState()
{
    operator_delete((int*)cBEPostRaceState::instance);
    cBEPostRaceState::instance = 0;
}
#endif

extern "C" void __sti__all_in_one_be_cpp(int, int);

//100%
INCLUDE_ASM("be/all_in_one_be", __16cBEPostRaceState);
#ifdef SKIP_ASM
/**
 * Constructs the post-race back-end state; its nextState is left unset (getState builds the singleton with one).
 */
cBEPostRaceState::cBEPostRaceState()
{
}
#endif

//99.38%
INCLUDE_ASM("be/all_in_one_be", be_runStaticConstructors__FPv);
#ifdef SKIP_ASM
/**
 * Runs the unit's static initializer: __sti__all_in_one_be_cpp(1, 0xFFFF) (an entry of the global constructor list
 * __CTOR_LIST__).
 */
void be_runStaticConstructors(void* self)
{
    __sti__all_in_one_be_cpp(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("be/all_in_one_be", be_runStaticDestructors__FPv);
#ifdef SKIP_ASM
/**
 * Runs the unit's static destructors: __sti__all_in_one_be_cpp(0, 0xFFFF) (an entry of the global destructor list
 * D_0043CEE4).
 */
void be_runStaticDestructors(void* self)
{
    __sti__all_in_one_be_cpp(0, 0xffff);
}
#endif
