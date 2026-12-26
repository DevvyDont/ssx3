#ifndef BE_BEINTREWARD_H
#define BE_BEINTREWARD_H

// cBERewardInterface: the back end's rewards: medals, trophies, prizes, what a character owns of them, and the songs.
// Reach it with cBE::getBE()->getInterface(kInt_Reward). The game's own words: an award (eBEAwardCategory) is what a
// character has achieved; its prizes are rewards (tRewardType, be/berewarddb.h).
// Where the names come from: docs/classes/beintreward.md.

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

// A medal, best first. (On Tour's names; the platinum one is ours, On Tour has none.)
enum eBEMedalID {
    kMEDAL_NONE = -1, kMEDAL_PLATINUM = 0, kMEDAL_GOLD = 1, kMEDAL_SILVER = 2, kMEDAL_BRONZE = 3
};
enum { kMEDAL_NUM = 4 };

static inline bool isGoldOrPlatinum(int medal) { return (unsigned int)medal <= kMEDAL_GOLD; }     // (name ours)

// One of a peak's four trophies.
enum eBETrophyID {
    kTROPHY_NONE = -1, kTROPHY_RACE = 0, kTROPHY_FREESTYLE = 1, kTROPHY_EXPLORE = 2, kTROPHY_EARNINGS = 3,
    kTROPHY_NUM = 4
};

// The events that a trophy takes a medal in; an event of kMEDALSINFO_END ends a shorter list (names ours).
enum { kMEDALSINFO_END = -1, kMaxTrophyEvents = 5 };
struct tMedalEvent {
    signed char event;              // eBEGameEvent, or kMEDALSINFO_END
    signed char location;           // eBELocationID
};
extern tMedalEvent gMedalsInfo[3][4][kMaxTrophyEvents];     // [peak][trophy]

// What a character can achieve, for which it gets prizes: the bit of cBECharProfileDB::mAwardsReceived and the row of
// the log of awards (names ours).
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
    // The cheat characters' ids follow the ten riders'. A complete set of posters, cards, art or toys brings one (names
    // ours).
    enum {
        kFirstCheatChar = 10, kNumCheatChars = 20,
        kCheatChar_AllTradingCards = 17, kCheatChar_AllToys = 19, kCheatChar_AllPosters = 20,
        kCheatChar_AllConceptArts = 22
    };
    enum { kMaxSongs = 64, kSongPrice = 5000 };

    unsigned int mLastEventCashReward; // 0x010 what the event just finished paid, 0 before
    int mLastEventMedal;             // 0x014 its medal

    void awardUser(int profileIndex, int characterID, int awardCategory) __asm__("cBERewardInterface_awardUser");
    tTrophyInfo* getTrophy(int peakID, int trophyID);
    tMedalInfo* getMedal(int trophyID, int medalID);
    tPeakPassInfo* getPeakPass(int peakID, int characterID);
    const tTrophyInfo* getTrophies();
    const tMedalInfo* getMedals();
    const tPeakPassInfo* getPeakPasses();
    const tPosterInfo* getPosters();
    const tTradingCardInfo* getTradingCards();
    const tConceptArtInfo* getConceptArts();
    const tToyInfo* getToys();
    const tVideoInfo* getVideos();
    int getRandomLockedRewardIndex(int profileIndex, int characterID, int rewardType) const;
    int getTotalNumRewards(int rewardType) const;
    int countOwnedRewards(int nRewards, const char* flags) const;
    void markRewardOwned(int rewardIndex, char* flags) const;
    bool isRewardOwned(int rewardIndex, char* flags);
    bool isRewardOwned1(int profileIndex, int characterID, int rewardType, int rewardIndex);
    int getNumOwnedRewards(int profileIndex, int characterID, int rewardType) const;
    int getNumOwnedPosters(int profileIndex, int characterID) const;
    int getNumOwnedTradingCards(int profileIndex, int characterID) const;
    int getNumOwnedConceptArts(int profileIndex, int characterID) const;
    int getNumOwnedToys(int profileIndex, int characterID) const;
    int getNumOwnedVideos(int profileIndex, int characterID) const;
    int getNumOwnedCheatChars(int profileIndex, int characterID) const;
    bool isMountainConquered(int profileIndex, int characterID) const;
    bool isMountainCompleted(int profileIndex, int characterID) const;
    bool isPeakConquered(int profileIndex, int characterID, int peakID) const;
    bool isPeakCompleted(int profileIndex, int characterID, int peakID) const;
    int isPeakLocked(int rider, int peakID);
    int isPeakLocked1(int profileIndex, int characterID, int peakID);
    int isTrophyOwned(int profileIndex, int characterID, int peakID, int trophyID) const;
    bool isPosterOwned(int profileIndex, int characterID, int rewardIndex);
    bool isTradingCardOwned(int profileIndex, int characterID, int rewardIndex);
    bool isConceptArtOwned(int profileIndex, int characterID, int rewardIndex);
    bool isToyOwned(int profileIndex, int characterID, int rewardIndex);
    bool isVideoOwned(int profileIndex, int characterID, int rewardIndex);
    bool isCheatCharOwned(int profileIndex, int characterID, int cheatCharID);
    int buyReward(int profileIndex, int characterID, int rewardType, int rewardIndex, int payForIt);
    int buyPoster(int profileIndex, int characterID, int rewardIndex, int payForIt) const;
    int buyTradingCard(int profileIndex, int characterID, int rewardIndex, int payForIt) const;
    int buyConceptArt(int profileIndex, int characterID, int rewardIndex, int payForIt) const;
    int buyToy(int profileIndex, int characterID, int rewardIndex, int payForIt) const;
    int buyVideo(int profileIndex, int characterID, int rewardIndex, int payForIt);
    int buySong(int profileIndex, int characterID, int songIndex, bool payForIt) const;
    int buyCheatChar(int profileIndex, int characterID, int cheatCharID, int payForIt) const;
    int getRadioMode(int profileIndex, int characterID) const;
    int64_t getOwnedSongList(int profileIndex, int characterID) const;
    int64_t getPlayList(int profileIndex, int characterID) const;
    int getNumOwnedSongs(int profileIndex, int characterID);
    int getNumSongsInPlayList(int profileIndex, int characterID) const;
    void setRadioMode(int profileIndex, int characterID, int radioMode) const
        __asm__("cBERewardInterface_setRadioMode");
    void setOwnedSongList(int profileIndex, int characterID, ulong ownedSongList) const;
    void setPlayList(int profileIndex, int characterID, ulong playList) const;
    int getCollectibleMedalTarget(int peakID, eBEMedalID medal);
    int getChallengesMedalTarget(int peakID, eBEMedalID medal);
    int calculateCollectibleMedal(int peakID, int numCollected);
    int getTrackHighScore(int profileIndex, int characterID, int eventID, int locationID);
    int getCollectiblesMedal(int profileIndex, int characterID, int peakID) const;
    int getBigChallengesMedal(int profileIndex, int characterID, int peakID) const;
    int getEarningsMedal(int profileIndex, int characterID, int peakID) const;
    int calculateBigChallengeMedal(int peakID, int numCompletedChallenges);
    int calculateEarningMedal(int peakID, unsigned int totalCashEarned);
    int calculateNextEarningsLevel(int profileIndex, int characterID) const;
    int calculateNextCollectiblesLevel(int profileIndex, int characterID, int peakID) const;
    int calculateNextBigChallengesLevel(int profileIndex, int characterID, int peakID) const;
    void clearUserAwards() const;
    void awardUserPeakPass(int profileIndex, int characterID, int awardCategory, eBEPeakID peakID) const;
    int getAwardTrophyCategory(int profileIndex, int characterID, int peakID, int trophyID) const
        __asm__("cBERewardInterface_getAwardTrophyCategory");
    void awardUserTrophy(int profileIndex, int characterID, int peakID, int trophyID)
        __asm__("cBERewardInterface_awardUserTrophy");
    void calculateUserTrackMedalRewards(int profileIndex, int characterID, int eventID, int locationID, int medalID);
    void awardUserCash(int rider, unsigned int cash) __asm__("cBERewardInterface_awardUserCash");
    void awardUserCash1(int profileIndex, int characterID, unsigned int cash)
        __asm__("cBERewardInterface_awardUserCash1");
    void awardUserCollectible(int rider, int peakID) __asm__("cBERewardInterface_awardUserCollectible");
    void awardUserBigChallenge(int rider, int peakID) __asm__("cBERewardInterface_awardUserBigChallenge");
    void awardUser1(int rider, int awardCategory);
    int isAwardReceived(int profileIndex, int characterID, int awardCategory) const;
    int isBitSet(int bitIndex, const unsigned char* bits) const;
    void setBit(int bitIndex, unsigned char* bits) const;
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
    signed char getTrackMedal(int profileIndex, int characterID, int eventID, int locationID) const;
    const cBEUserAwards* getUserAwards() const;
    int getTotalNumUserAwards() const;
    int getTotalNumSongs();
    int getRandomUnownedPeakBolt(int profileIndex, int characterID, int peakID)
        __asm__("cBERewardInterface_getRandomUnownedPeakBolt");
    int getRandomUnownedAwardBolt(int profileIndex, int characterID);
    int isSongInPlayList(int profileIndex, int characterID, int songIndex);
    void loadRewards();
    int isRewardsLoaded();
    static unsigned int getAwardedCash();
};

CHECK_OFFSET(cBERewardInterface, mLastEventCashReward, 0x10);
CHECK_OFFSET(cBERewardInterface, mLastEventMedal, 0x14);
CHECK_SIZE(cBERewardInterface, 0x18);

// The one instance; cBERewardInterface_getThis makes it.
extern cBERewardInterface* cBERewardInterface_instance;

// What a peak's medals take, and the next one's amount for the player (0: none left).
extern int gBigChallengesMedalLevel[][4];       // [peak][medal]
extern int gCollectiblesMedalLevel[][4];
extern unsigned int gEarningsMedalLevel[];      // [peak]
extern int gNextBigChallengesLimit[];           // [peak]
extern int gNextCollectiblesLimit[];
extern unsigned int gNextEarningsLimit;

void* cBERewardInterface_getThis();

#endif /* BE_BEINTREWARD_H */
