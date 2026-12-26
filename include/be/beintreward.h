#ifndef BE_BEINTREWARD_H
#define BE_BEINTREWARD_H

// cBERewardInterface: the back end's rewards interface (trophies, medals, unlockables, songs). One instance, created
// on demand by cBERewardInterface_getThis (`cMemMan_alloc(0x18, "BERewardInt", 0, 0)`) into
// cBERewardInterface_instance; the rest of the game reaches it as cBE_getInterface(cBE_getBE(), 13). EA's source was
// d:/ssx/code/source/be/beintreward.cpp (preview build assert path).
//
// A FLAT layout, like main/game.h: every field at its retail offset, no C++ inheritance yet.
// What the real class looked like: `class cBERewardInterface : cBEInterface` (On Tour). cBEInterface is the base of
// every BE interface (BEBoltInt, cBENewPlayerInterface, ...): three bools, then the vptr. With PS2 bools being 4 bytes
// that is 0x0/0x4/0x8 + vptr at 0xC = 0x10, which is the whole object in the July 2003 preview (getThis allocates 0x10
// there) and the size of the other BE interfaces in retail. Retail adds the last-event pair at 0x10; On Tour has the
// same two members first in the class (at 0x8 after its 8-byte base), followed by the mEventUnlockables /
// mEventAccomplishments arrays that retail does not have (On Tour size 0x298).
// cBERewardInterface overrides no virtual: its getThis stores the same vtable (cBEInterface_vtbl) as BEBoltInt's
// (cBEBoltInterface::getThis), whose slots are cBEInterface's own.
//
// Evidence tags:
//   [R] retail's own constructor (the inlined body in cBERewardInterface_getThis) and allocation tag;
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (class cBEInterface / cBERewardInterface), member order and names.
// Methods use `self` only as a handle (they read the BE library globals), so the fields are reached mostly through
// cBERewardInterface_instance or the cBE_getInterface(.., 13) pointer.

#include "common.h"
#include "layout.h"
#include "be/beinterface.h"
#include "be/bepeakid.h"

struct cBERewardDB;
struct cBEUserAwards;
struct tTrophyInfo;
struct tMedalInfo;
struct tPeakPassInfo;
struct tPosterInfo;
struct tTradingCardInfo;
struct tConceptArtInfo;
struct tToyInfo;
struct tVideoInfo;

// A medal (cBERewardInterface::mLastEventMedal). Names [O] from On Tour's enum eBEMedalID (kMEDAL_NONE -1,
// kMEDAL_GOLD 0, kMEDAL_SILVER 1, kMEDAL_BRONZE 2); retail ranks a platinum medal first (name ours), so the others
// are one higher: [U] cOVState_RACE_FINISHOV::onCreateScreen / cOVState_BASSSP_QUAL_FINISHOV::onCreateScreen show
// "platinum", "gold", "silver" and "bronze" for 0..3, and clearUserAwards stores kMEDAL_NONE.
enum eBEMedalID {
    kMEDAL_NONE = -1, kMEDAL_PLATINUM = 0, kMEDAL_GOLD = 1, kMEDAL_SILVER = 2, kMEDAL_BRONZE = 3
};

// A trophy, one of a peak's four (cFEStateTrophyRoom::mTrophyType, the trophy index of gMedalsInfo). [O] On Tour's
// enum eBETrophyID, names and values; [U] cFEStateTrophyRoom::onWidgetCreate titles them kT_TITLERaceTrophy,
// kT_TITLEFSTrophy, kT_TITLEExploreTrophy and kT_TITLEEarningsTrophy; cBERewardInterface::isTrophyOwned gives trophy 2
// for the collectibles and big challenges and trophy 3 for the earnings.
enum eBETrophyID {
    kTROPHY_NONE = -1, kTROPHY_RACE = 0, kTROPHY_FREESTYLE = 1, kTROPHY_EXPLORE = 2, kTROPHY_EARNINGS = 3,
    kTROPHY_NUM = 4
};

// gMedalsInfo[peak][trophy][5]: a trophy's event requirements, (event, location) byte pairs. An event of
// kMEDALSINFO_END ends a trophy's list (name ours): [U] cBERewardInterface::calculateUserTrackMedalRewards stops at it,
// isPeakConquered and isTrophyOwned at any negative event.
enum { kMEDALSINFO_END = -1 };
struct tMedalEvent {
    signed char event;              // eBEGameEvent, or kMEDALSINFO_END (names ours)
    signed char location;           // eBELocationID
};
extern tMedalEvent gMedalsInfo[3][4][5];

// An award category (On Tour's int awardCategory; names ours): the bit of cBECharProfileDB::mAwardsReceived and the row
// of the user-awards log. [U] cBERewardInterface_awardUser gives 0 once the mountain is conquered and 1 once it is
// completed, 2 + peak for a completed peak; getAwardTrophyCategory maps a peak's trophy to 5 + 3 * trophy + peak;
// calculateUserTrackMedalRewards maps a medal at a peak to 17 + peak (events 0-3), 20 + peak (rival time), 23 + peak
// (rival points), 26 + peak (time challenges) and 29 + peak (points challenges).
enum eBEAwardCategory {
    kAWARD_MOUNTAIN_CONQUERED = 0, kAWARD_MOUNTAIN_COMPLETED = 1,
    kAWARD_PEAK1_COMPLETED = 2, kAWARD_PEAK2_COMPLETED = 3, kAWARD_PEAK3_COMPLETED = 4,
    kAWARD_PEAK1_RACE_TROPHY = 5, kAWARD_PEAK2_RACE_TROPHY = 6, kAWARD_PEAK3_RACE_TROPHY = 7,
    kAWARD_PEAK1_FREESTYLE_TROPHY = 8, kAWARD_PEAK2_FREESTYLE_TROPHY = 9, kAWARD_PEAK3_FREESTYLE_TROPHY = 10,
    kAWARD_PEAK1_EXPLORE_TROPHY = 11, kAWARD_PEAK2_EXPLORE_TROPHY = 12, kAWARD_PEAK3_EXPLORE_TROPHY = 13,
    kAWARD_PEAK1_EARNINGS_TROPHY = 14, kAWARD_PEAK2_EARNINGS_TROPHY = 15, kAWARD_PEAK3_EARNINGS_TROPHY = 16,
    kAWARD_PEAK1_EVENT_MEDAL = 17, kAWARD_PEAK2_EVENT_MEDAL = 18, kAWARD_PEAK3_EVENT_MEDAL = 19,
    kAWARD_PEAK1_RIVALTIME_MEDAL = 20, kAWARD_PEAK2_RIVALTIME_MEDAL = 21, kAWARD_PEAK3_RIVALTIME_MEDAL = 22,
    kAWARD_PEAK1_RIVALPOINTS_MEDAL = 23, kAWARD_PEAK2_RIVALPOINTS_MEDAL = 24, kAWARD_PEAK3_RIVALPOINTS_MEDAL = 25,
    kAWARD_PEAK1_TIMECHALLENGE_MEDAL = 26, kAWARD_PEAK2_TIMECHALLENGE_MEDAL = 27, kAWARD_PEAK3_TIMECHALLENGE_MEDAL = 28,
    kAWARD_PEAK1_POINTSCHALLENGE_MEDAL = 29, kAWARD_PEAK2_POINTSCHALLENGE_MEDAL = 30,
    kAWARD_PEAK3_POINTSCHALLENGE_MEDAL = 31, kAWARD_NUM = 32
};

struct cBERewardInterface : public cBEInterface {
    // cBEInterface (0x00-0x0F, be/beinterface.h):
    //   bCanSubmit: (On Tour: a bool at 0x0); no retail access seen
    //   bDataChanged: (On Tour: a bool at 0x1); no retail access seen
    //   bIsActive: (On Tour: a bool at 0x2); [R] getThis sets 0; [U] set 0/1 on every BE interface together
    //       (cBERaceState::onExit/cBERaceState::onEnter,
    //       cBEPostRaceState::onExit/cBEPostRaceState::onEnter/cBEPreRaceState::onExit/cBEPreRaceState::onEnter)
    //   the vptr (0x0C): [R] getThis stores cBEInterface_vtbl (cBEInterface's vtable, shared with BEBoltInt)
    // cBERewardInterface
    unsigned int mLastEventCashReward; // 0x010 [O] (On Tour 0x008, first own member); [U] cBERewardInterface::calculateUserTrackMedalRewards stores the cash
                                     //       from cBEEconInterface::getCashReward (halved when the medal isn't better); clearUserAwards
                                     //       zeroes it; cOVStateManager_gotoOverlay/cOVStateManager_gotoNextOverlay test it != 0
    int mLastEventMedal;             // 0x014 [O] eBEMedalID (On Tour 0x00C); [U] cBERewardInterface::calculateUserTrackMedalRewards stores the event's medal;
                                     //       clearUserAwards sets -1 (no medal, as in isBetterMedal); compared with
                                     //       0..3 by cOVState_RACE_FINISHOV::onCreateScreen/cOVState_BASSSP_QUAL_FINISHOV::onCreateScreen, ==0 by cSSXAudio::SpeakPAResult, read by
                                     //       cOVState_REWARDS::checkRewardList

    // Methods bound to their retail symbols by asm labels.
    void awardUser(int profile, int iCharacterID, int bit) __asm__("cBERewardInterface_awardUser");
    tTrophyInfo* getTrophy(int peakId, int trophyId);
    tMedalInfo* getMedal(int trophyId, int medalId);
    tPeakPassInfo* getPeakPass(int peakId, int charId);
    // the reward tables' getters return On Tour's types (const tTrophyInfo* getTrophies() and so on)
    const tTrophyInfo* getTrophies();
    const tMedalInfo* getMedals();
    const tPeakPassInfo* getPeakPasses();
    const tPosterInfo* getPosters();
    const tTradingCardInfo* getTradingCards();
    const tConceptArtInfo* getConceptArts();
    const tToyInfo* getToys();
    const tVideoInfo* getVideos();
    int getRandomLockedRewardIndex(int profile, int characterId, int kind) const;
    int getTotalNumRewards(int kind) const;
    int countOwnedRewards(int count, const char* bits) const;
    void markRewardOwned(int bit, char* bits) const;
    bool isRewardOwned(int bit, char* bits);
    bool isRewardOwned1(int profileIndex, int characterId, int kind, int bit);
    int getNumOwnedRewards(int profileIndex, int characterId, int kind) const;
    int getNumOwnedPosters(int profileIndex, int characterId) const;
    int getNumOwnedTradingCards(int profileIndex, int characterId) const;
    int getNumOwnedConceptArts(int profileIndex, int characterId) const;
    int getNumOwnedToys(int profileIndex, int characterId) const;
    int getNumOwnedVideos(int profileIndex, int characterId) const;
    int getNumOwnedCheatChars(int profileIndex, int characterId) const;
    bool isMountainConquered(int iProfileIndex, int iCharacterID) const;
    bool isMountainCompleted(int iProfileIndex, int iCharacterID) const;
    bool isPeakConquered(int iProfileIndex, int iCharacterID, int k) const;
    bool isPeakCompleted(int iProfileIndex, int iCharacterID, int peakID) const;
    int isPeakLocked(int rider, int peak);
    int isPeakLocked1(int profileIndex, int characterId, int peak);
    int isTrophyOwned(int iProfileIndex, int iCharacterID, int k, int i) const;
    bool isPosterOwned(int profileIndex, int characterId, int bit);
    bool isTradingCardOwned(int profileIndex, int characterId, int bit);
    bool isConceptArtOwned(int profileIndex, int characterId, int bit);
    bool isToyOwned(int profileIndex, int characterId, int bit);
    bool isVideoOwned(int profileIndex, int characterId, int bit);
    bool isCheatCharOwned(int profileIndex, int characterId, int bit);
    int buyReward(int profileIndex, int characterId, int kind, int bit, int give);
    int buyPoster(int profileIndex, int characterId, int bit, int give) const;
    int buyTradingCard(int profileIndex, int characterId, int bit, int give) const;
    int buyConceptArt(int profileIndex, int characterId, int bit, int give) const;
    int buyToy(int profileIndex, int characterId, int bit, int give) const;
    int buyVideo(int profile, int characterId, int idx, int award);
    int buySong(int profile, int characterId, int bit, bool award) const;
    int buyCheatChar(int profile, int characterId, int idx, int award) const;
    int getRadioMode(int profileIndex, int characterId) const;
    int64_t getOwnedSongList(int profileIndex, int characterId) const;
    int64_t getPlayList(int profileIndex, int characterId) const;
    int getNumOwnedSongs(int profileIndex, int characterId);
    int getNumSongsInPlayList(int iProfileIndex, int iCharacterID) const;
    void setRadioMode(int profileIndex, int characterId, int value) const __asm__("cBERewardInterface_setRadioMode");
    void setOwnedSongList(int profileIndex, int characterId, ulong value) const;
    void setPlayList(int profileIndex, int characterId, ulong value) const;
    int getCollectibleMedalTarget(int peakID, eBEMedalID medal);
    int getChallengesMedalTarget(int peakID, eBEMedalID medal);
    int calculateCollectibleMedal(int idx, int numCollected);
    int getTrackHighScore(int profileIndex, int characterId, int event, int locationId);
    int getCollectiblesMedal(int iProfileIndex, int iCharacterID, int kind) const;
    int getBigChallengesMedal(int iProfileIndex, int iCharacterID, int kind) const;
    int getEarningsMedal(int iProfileIndex, int iCharacterID, int medal) const;
    int calculateBigChallengeMedal(int idx, int numCompleted);
    int calculateEarningMedal(int idx, unsigned int totalCash);
    int calculateNextEarningsLevel(int iProfileIndex, int iCharacterID) const;
    int calculateNextCollectiblesLevel(int iProfileIndex, int iCharacterID, int kind) const;
    int calculateNextBigChallengesLevel(int iProfileIndex, int iCharacterID, int kind) const;
    void clearUserAwards() const;
    void awardUserPeakPass(int profile, int characterId, int row, eBEPeakID mode) const;
    int getAwardTrophyCategory(int iProfileIndex, int iCharacterID, int kind, int tier) const
        __asm__("cBERewardInterface_getAwardTrophyCategory");
    void awardUserTrophy(int iProfileIndex, int iCharacterID, int kind, int tier)
        __asm__("cBERewardInterface_awardUserTrophy");
    void calculateUserTrackMedalRewards(int profile, int charID, int mode, int event, int medal);
    void awardUserCash(int rider, unsigned int money) __asm__("cBERewardInterface_awardUserCash");
    void awardUserCash1(int profileIndex, int characterId, unsigned int amount)
        __asm__("cBERewardInterface_awardUserCash1");
    void awardUserCollectible(int rider, int k) __asm__("cBERewardInterface_awardUserCollectible");
    void awardUserBigChallenge(int rider, int k) __asm__("cBERewardInterface_awardUserBigChallenge");
    void awardUser1(int rider, int bit);
    int isAwardReceived(int iProfileIndex, int iCharacterID, int bit) const;
    int isBitSet(int bit, const unsigned char* bits) const;
    void setBit(int bit, unsigned char* bits) const;
    int getTrackPeakID(int locationID);
    int getTrackTrophyID(int eventID, int locationID);
    static cBERewardDB* getDB();
    bool isBetterMedal(int oldMedal, int newMedal) const __asm__("cBERewardInterface_isBetterMedal__FPvii");
    int getTotalNumPosters() const;
    int getTotalNumTradingCards() const;
    int getTotalNumConceptArts() const;
    int getTotalNumToys() const;
    int getTotalNumVideos() const;
    int getTotalNumCheatChars();
    int getEarningsTarget(int peakID);
    signed char getTrackMedal(int iProfileIndex, int iCharacterID, int eventID, int location) const;
    const cBEUserAwards* getUserAwards() const;
    int getTotalNumUserAwards() const;
    int getTotalNumSongs();
    int getRandomUnownedPeakBolt(int profileIndex, int characterId, int type)
        __asm__("cBERewardInterface_getRandomUnownedPeakBolt");
    int getRandomUnownedAwardBolt(int profileIndex, int characterId);
    int isSongInPlayList(int profileIndex, int characterId, int bit);
    void loadRewards();
    int isRewardsLoaded();
    static unsigned int getAwardedCash();
};

CHECK_OFFSET(cBERewardInterface, mLastEventCashReward, 0x10);
CHECK_OFFSET(cBERewardInterface, mLastEventMedal, 0x14);
CHECK_SIZE(cBERewardInterface, 0x18);

// The one instance (On Tour: cBERewardInterface::instance), created by cBERewardInterface_getThis.
extern cBERewardInterface* cBERewardInterface_instance;

extern int gBigChallengesMedalLevel[][4];
extern int gCollectiblesMedalLevel[][4];
extern int gNextBigChallengesLimit[];
extern int gNextCollectiblesLimit[];
extern unsigned int gEarningsMedalLevel[];
extern unsigned int gNextEarningsLimit;

void* cBERewardInterface_getThis();

#endif /* BE_BEINTREWARD_H */
