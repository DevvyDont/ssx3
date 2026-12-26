#include "common.h"
#include "vtable.h"
#include "be/beintnewrace.h"
#include "be/bedbprofile.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "be/beuserawards.h"
#include "be/berewarddb.h"
#include "be/beintreward.h"
#include "fe/feboltfilemanager.h"
#include "pc_hook.h"
#include "be/be.h"
#include "be/bedbbolt.h"
#include "be/beintbolt.h"
#include "be/beintecon.h"
#include "be/beintmission.h"
#include "be/beintscore.h"
#include "be/beinterface.h"
#include "be/belibrary.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/messagecenter.h"

//99.84%
INCLUDE_ASM("be/beintreward", cBERewardInterface_getThis__Fv);
#ifdef SKIP_ASM
/** The one reward interface, made the first time it is asked for. */
void* cBERewardInterface_getThis()
{
    if (cBERewardInterface_instance == 0) {
#if RETAIL_VTABLES
        cBERewardInterface* mem = (cBERewardInterface*)cMemMan_alloc(0x18, "BERewardInt", 0, 0);
        mem->bIsActive = 0;
        VPTR_OF(cBEInterface, mem) = cBEInterface_vtbl;
#else
        // Retail stores cBEInterface's own vtable: cBERewardInterface overrides nothing, so the host's
        // cBERewardInterface vtable holds the same functions.
        cBERewardInterface* mem = new ("BERewardInt", 0, 0) cBERewardInterface;
        mem->bIsActive = 0;
#endif /* RETAIL_VTABLES */
        cBERewardInterface_instance = mem;
    }
    return cBERewardInterface_instance;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", loadRewards__18cBERewardInterface);
#ifdef SKIP_ASM
/** Starts loading the reward database in the background; isRewardsLoaded says when it is there. */
void cBERewardInterface::loadRewards()
{
    cBELibrary::rewardDB.init(true);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isRewardsLoaded__18cBERewardInterface);
#ifdef SKIP_ASM
int cBERewardInterface::isRewardsLoaded()
{
    int result = 0;
    if (cBELibrary::rewardDB.mRewardFileIndex == kNoBoltFile) {     // (no request is under way)
        result = cBELibrary::rewardDB.mpRewardsFile != 0;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", cBERewardInterface_isBetterMedal__FPvii);
#ifdef SKIP_ASM
/** The lower medal is the better one; none (kMEDAL_NONE) is worse than any. */
bool cBERewardInterface::isBetterMedal(int oldMedal, int newMedal) const
{
    if (newMedal == kMEDAL_NONE) {
        return false;
    }
    if (oldMedal == kMEDAL_NONE) {
        return true;
    }
    return newMedal < oldMedal;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTrophy__18cBERewardInterfaceii);
#ifdef SKIP_ASM
tTrophyInfo* cBERewardInterface::getTrophy(int peakID, int trophyID)
{
    return &getDB()->mpTrophies[trophyID * kPEAK_NUM + peakID];
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getMedal__18cBERewardInterfaceii);
#ifdef SKIP_ASM
tMedalInfo* cBERewardInterface::getMedal(int trophyID, int medalID)
{
    return &getDB()->mpMedals[trophyID * kMEDAL_NUM + medalID];
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getPeakPass__18cBERewardInterfaceii);
#ifdef SKIP_ASM
tPeakPassInfo* cBERewardInterface::getPeakPass(int peakID, int characterID)
{
    return &getDB()->mpPeakPasses[characterID * kPEAK_NUM + peakID];
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTrophies__18cBERewardInterface);
#ifdef SKIP_ASM
// The reward database's tables.
const tTrophyInfo* cBERewardInterface::getTrophies()
{
    return getDB()->mpTrophies;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getMedals__18cBERewardInterface);
#ifdef SKIP_ASM
const tMedalInfo* cBERewardInterface::getMedals()
{
    return getDB()->mpMedals;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getPeakPasses__18cBERewardInterface);
#ifdef SKIP_ASM
const tPeakPassInfo* cBERewardInterface::getPeakPasses()
{
    return getDB()->mpPeakPasses;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getPosters__18cBERewardInterface);
#ifdef SKIP_ASM
const tPosterInfo* cBERewardInterface::getPosters()
{
    return getDB()->mpPosters;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTradingCards__18cBERewardInterface);
#ifdef SKIP_ASM
const tTradingCardInfo* cBERewardInterface::getTradingCards()
{
    return getDB()->mpTradingCards;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getConceptArts__18cBERewardInterface);
#ifdef SKIP_ASM
const tConceptArtInfo* cBERewardInterface::getConceptArts()
{
    return getDB()->mpConceptArts;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getToys__18cBERewardInterface);
#ifdef SKIP_ASM
const tToyInfo* cBERewardInterface::getToys()
{
    return getDB()->mpToys;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getVideos__18cBERewardInterface);
#ifdef SKIP_ASM
const tVideoInfo* cBERewardInterface::getVideos()
{
    return getDB()->mpVideos;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", cBERewardInterface_getRandomUnownedPeakBolt);
#ifdef SKIP_ASM
/** Draws one of the items that an event medal on the peak can win and the character does not have: its id. */
int cBERewardInterface::getRandomUnownedPeakBolt(int profileIndex, int characterID, int peakID)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    int n = 0;
    cBEBoltDB* boltDB = cBEBoltInterface::getBoltDB();
    int count = boltDB->getNumCharBolts(characterID);
    tBEBoltDef* def = boltDB->getCharBolts(characterID);
    for (int i = 0; i < count; i++, def++) {
        if (peakID == kPEAK_1 && def->hasFlags(tBEBoltDef::kFlag_Peak1Prize)) {
            if (!profile->isBoltBought(def->id)) {
                n++;
            }
        } else if (peakID == kPEAK_2 && def->hasFlags(tBEBoltDef::kFlag_Peak2Prize)) {
            if (!profile->isBoltBought(def->id)) {
                n++;
            }
        } else if (peakID == kPEAK_3 && def->hasFlags(tBEBoltDef::kFlag_Peak3Prize)) {
            if (!profile->isBoltBought(def->id)) {
                n++;
            }
        }
    }
    if (n > 0) {
        PC_HOOK(career_rand, profileIndex, 1); // PC: an online career's draw, from the career's own stream (pc/ctm)
        n = BXrand() % n;
        PC_HOOK(career_rand, profileIndex, 0);
        def = boltDB->getCharBolts(characterID);
        for (int j = 0; j < count; j++, def++) {
            if (peakID == kPEAK_1 && def->hasFlags(tBEBoltDef::kFlag_Peak1Prize)) {
                short id = def->id;
                if (!profile->isBoltBought(id)) {
                    if (--n < 0) {
                        return id;
                    }
                }
            } else if (peakID == kPEAK_2 && def->hasFlags(tBEBoltDef::kFlag_Peak2Prize)) {
                short id = def->id;
                if (!profile->isBoltBought(id)) {
                    if (--n < 0) {
                        return id;
                    }
                }
            } else if (peakID == kPEAK_3 && def->hasFlags(tBEBoltDef::kFlag_Peak3Prize)) {
                short id = def->id;
                if (!profile->isBoltBought(id)) {
                    if (--n < 0) {
                        return id;
                    }
                }
            }
        }
    }
    return kNoBoltID;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getRandomUnownedAwardBolt__18cBERewardInterfaceii);
#ifdef SKIP_ASM
/** The same among the items that the rivals' and the peaks' challenges can win. */
int cBERewardInterface::getRandomUnownedAwardBolt(int profileIndex, int characterID)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    int n = 0;
    cBEBoltDB* boltDB = cBEBoltInterface::getBoltDB();
    int count = boltDB->getNumCharBolts(characterID);
    tBEBoltDef* def = boltDB->getCharBolts(characterID);
    for (int i = 0; i < count; i++, def++) {
        if (def->hasFlags(tBEBoltDef::kFlag_ChallengePrize)) {
            if (!profile->isBoltBought(def->id)) {
                n++;
            }
        }
    }
    if (n > 0) {
        PC_HOOK(career_rand, profileIndex, 1); // PC: an online career's draw, from the career's own stream (pc/ctm)
        n = BXrand() % n;
        PC_HOOK(career_rand, profileIndex, 0);
        def = boltDB->getCharBolts(characterID);
        for (int j = 0; j < count; j++, def++) {
            if (def->hasFlags(tBEBoltDef::kFlag_ChallengePrize)) {
                short id = def->id;
                if (!profile->isBoltBought(id)) {
                    if (--n < 0) {
                        return id;
                    }
                }
            }
        }
    }
    return kNoBoltID;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getRandomLockedRewardIndex__C18cBERewardInterfaceiii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/** Draws one of the rewards of a kind (kRewardPoster .. kRewardToy) that the character does not own; -1: all owned. */
int cBERewardInterface::getRandomLockedRewardIndex(int profileIndex, int characterID, int rewardType) const
{
    int total = getTotalNumRewards(rewardType);
    int result = -1;
    int owned = getNumOwnedRewards(profileIndex, characterID, rewardType);
    if (owned >= total) {
        return -1;
    }
    PC_HOOK(career_rand, profileIndex, 1); // PC: an online career's draw, from the career's own stream (pc/ctm)
    unsigned int n = BXrand() % (unsigned int)(total - owned);
    PC_HOOK(career_rand, profileIndex, 0);
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    signed char* bits = 0;
    switch (rewardType) {
    case kRewardPoster: bits = (signed char*)profile->mRewards.bPosters; break;
    case kRewardCard: bits = (signed char*)profile->mRewards.bTradingCards; break;
    case kRewardArt: bits = (signed char*)profile->mRewards.bConceptArts; break;
    case kRewardVideo: bits = (signed char*)profile->mRewards.bVideos; break;
    case kRewardToy: bits = (signed char*)profile->mRewards.bToys; break;
    }
    // the n-th clear bit
    for (int i = 0; result < 0; i++) {
        for (int bit = 0; bit < 8; bit++) {
            if (!((bits[i] >> bit) & 1)) {
                if (n == 0) {
                    result = i * 8 + bit;
                    break;
                }
                n--;
            }
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTotalNumRewards__C18cBERewardInterfacei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/** How many rewards of a kind there are: 0 for the kinds that are not bought one by one. */
int cBERewardInterface::getTotalNumRewards(int rewardType) const
{
    switch (rewardType) {
    case kRewardPoster: return getTotalNumPosters();
    case kRewardCard: return getTotalNumTradingCards();
    case kRewardArt: return getTotalNumConceptArts();
    case kRewardVideo: return getTotalNumVideos();
    case kRewardToy: return getTotalNumToys();
    case kRewardCheatChar: return kNumCheatChars;
    case kRewardBolt: return 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTotalNumPosters__C18cBERewardInterface);
#ifdef SKIP_ASM
int cBERewardInterface::getTotalNumPosters() const
{
    return getDB()->mNumPosters;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTotalNumTradingCards__C18cBERewardInterface);
#ifdef SKIP_ASM
int cBERewardInterface::getTotalNumTradingCards() const
{
    return getDB()->mNumTradingCards;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTotalNumConceptArts__C18cBERewardInterface);
#ifdef SKIP_ASM
int cBERewardInterface::getTotalNumConceptArts() const
{
    return getDB()->mNumConceptArts;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTotalNumToys__C18cBERewardInterface);
#ifdef SKIP_ASM
int cBERewardInterface::getTotalNumToys() const
{
    return getDB()->mNumToys;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTotalNumVideos__C18cBERewardInterface);
#ifdef SKIP_ASM
int cBERewardInterface::getTotalNumVideos() const
{
    return getDB()->mNumVideos;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTotalNumSongs__18cBERewardInterface);
#ifdef SKIP_ASM
int cBERewardInterface::getTotalNumSongs()
{
    return cAudioInterface::bxAudio()->mNumFESongs;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTotalNumCheatChars__18cBERewardInterface);
#ifdef SKIP_ASM
int cBERewardInterface::getTotalNumCheatChars()
{
    return getDB()->mNumCheatChars;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", countOwnedRewards__C18cBERewardInterfaceiPCc);
#ifdef SKIP_ASM
/** The set bits among the first @p nRewards, each byte's lowest bit first. */
int cBERewardInterface::countOwnedRewards(int nRewards, const char* flags) const
{
    int i = 0;
    int total = 0;
    while (i < nRewards) {
        signed char byte = *flags++;
        for (int bit = 0; bit < 8 && i < nRewards; bit++) {
            i++;
            total += (byte >> bit) & 1;
        }
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", markRewardOwned__C18cBERewardInterfaceiPc);
#ifdef SKIP_ASM
void cBERewardInterface::markRewardOwned(int rewardIndex, char* flags) const
{
    int bit = rewardIndex % 8;
    flags[(unsigned int)rewardIndex / 8] |= 1 << bit;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isRewardOwned__18cBERewardInterfaceiPc);
#ifdef SKIP_ASM
bool cBERewardInterface::isRewardOwned(int rewardIndex, char* flags)
{
    int bit = rewardIndex % 8;
    return (flags[(unsigned int)rewardIndex / 8] >> bit) & 1;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isRewardOwned1__18cBERewardInterfaceiiii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
bool cBERewardInterface::isRewardOwned1(int profileIndex, int characterID, int rewardType, int rewardIndex)
{
    switch (rewardType) {
    case kRewardPoster: return isPosterOwned(profileIndex, characterID, rewardIndex);
    case kRewardCard: return isTradingCardOwned(profileIndex, characterID, rewardIndex);
    case kRewardArt: return isConceptArtOwned(profileIndex, characterID, rewardIndex);
    case kRewardVideo: return isVideoOwned(profileIndex, characterID, rewardIndex);
    case kRewardToy: return isToyOwned(profileIndex, characterID, rewardIndex);
    case kRewardCheatChar: return isCheatCharOwned(profileIndex, characterID, rewardIndex + kFirstCheatChar);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getNumOwnedRewards__C18cBERewardInterfaceiii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int cBERewardInterface::getNumOwnedRewards(int profileIndex, int characterID, int rewardType) const
{
    switch (rewardType) {
    case kRewardPoster: return getNumOwnedPosters(profileIndex, characterID);
    case kRewardCard: return getNumOwnedTradingCards(profileIndex, characterID);
    case kRewardArt: return getNumOwnedConceptArts(profileIndex, characterID);
    case kRewardVideo: return getNumOwnedVideos(profileIndex, characterID);
    case kRewardToy: return getNumOwnedToys(profileIndex, characterID);
    case kRewardCheatChar: return getNumOwnedCheatChars(profileIndex, characterID);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getNumOwnedPosters__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::getNumOwnedPosters(int profileIndex, int characterID) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return countOwnedRewards(getDB()->mNumPosters, profile->mRewards.bPosters);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getNumOwnedTradingCards__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::getNumOwnedTradingCards(int profileIndex, int characterID) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return countOwnedRewards(getDB()->mNumTradingCards, profile->mRewards.bTradingCards);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getNumOwnedConceptArts__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::getNumOwnedConceptArts(int profileIndex, int characterID) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return countOwnedRewards(getDB()->mNumConceptArts, profile->mRewards.bConceptArts);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getNumOwnedToys__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::getNumOwnedToys(int profileIndex, int characterID) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return countOwnedRewards(getDB()->mNumToys, profile->mRewards.bToys);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getNumOwnedVideos__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::getNumOwnedVideos(int profileIndex, int characterID) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return countOwnedRewards(getDB()->mNumVideos, profile->mRewards.bVideos);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getNumOwnedCheatChars__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::getNumOwnedCheatChars(int profileIndex, int characterID) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return countOwnedRewards(kNumCheatChars, profile->mRewards.bCheatChars);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isMountainConquered__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
/** Conquered: gold on all three peaks (isPeakConquered) and every level of the eight career highlights. */
bool cBERewardInterface::isMountainConquered(int profileIndex, int characterID) const
{
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        if (!isPeakConquered(profileIndex, characterID, peak)) {
            return false;
        }
    }
    int total = 0;
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    for (int i = 0; i < 8; i++) {
        total += score->getCurrentHighlightLevel(i);
    }
    PC_HOOK(career_highlights, profileIndex, characterID, &total); // PC: a co-op partner's own highlights (pc/ctm)
    return total >= 8 * 3;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isMountainCompleted__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
/** Completed: every trophy of every peak. */
bool cBERewardInterface::isMountainCompleted(int profileIndex, int characterID) const
{
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        if (!isPeakCompleted(profileIndex, characterID, peak)) {
            return false;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isPeakConquered__C18cBERewardInterfaceiii);
#ifdef SKIP_ASM
/**
 * Conquered: gold or platinum in each of the peak's events, platinum for its collectibles and big challenges. Any medal
 * will do for the rivals and the peak's time and points challenges; the earnings do not count.
 */
bool cBERewardInterface::isPeakConquered(int profileIndex, int characterID, int peakID) const
{
    for (int trophy = 0; trophy < kTROPHY_NUM; trophy++) {
        for (int i = 0; i < kMaxTrophyEvents; i++) {
            int event = gMedalsInfo[peakID][trophy][i].event;
            int location = gMedalsInfo[peakID][trophy][i].location;
            if (event < 0) {
                break;
            }
            if (trophy == kTROPHY_EARNINGS) {
                continue;
            }
            if (trophy == kTROPHY_EXPLORE) {
                if (getCollectiblesMedal(profileIndex, characterID, peakID) != kMEDAL_PLATINUM) {
                    return false;
                }
                if (getBigChallengesMedal(profileIndex, characterID, peakID) != kMEDAL_PLATINUM) {
                    return false;
                }
            } else {
                int medal = getTrackMedal(profileIndex, characterID, event, location);
                if (event >= kGAMEEVENT_RIVALTIME && event <= kGAMEEVENT_POINTS_PEAK3) {
                    if (!isBetterMedal(kMEDAL_NONE, medal)) {
                        return false;
                    }
                } else if ((unsigned int)medal > kMEDAL_GOLD) {
                    return false;
                }
            }
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isPeakCompleted__C18cBERewardInterfaceiii);
#ifdef SKIP_ASM
/** Completed: all four trophies. */
bool cBERewardInterface::isPeakCompleted(int profileIndex, int characterID, int peakID) const
{
    for (int trophy = 0; trophy < kTROPHY_NUM; trophy++) {
        if (!isTrophyOwned(profileIndex, characterID, peakID, trophy)) {
            return false;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isPeakLocked__18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::isPeakLocked(int rider, int peakID)
{
    int profileIndex = cBELibrary_getProfileIndex(rider);
    return isPeakLocked1(profileIndex, cBELibrary_getCharacterID(rider), peakID);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isPeakLocked1__18cBERewardInterfaceiii);
#ifdef SKIP_ASM
/** The first peak is always open; awardUserPeakPass opens the others. */
int cBERewardInterface::isPeakLocked1(int profileIndex, int characterID, int peakID)
{
    if (peakID == kPEAK_2) {
        return cBELibrary::profileLib[profileIndex][characterID].bPeak2Locked;
    }
    if (peakID == kPEAK_3) {
        return cBELibrary::profileLib[profileIndex][characterID].bPeak3Locked;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isTrophyOwned__C18cBERewardInterfaceiiii);
#ifdef SKIP_ASM
/**
 * A trophy takes any medal in each of its events (gMedalsInfo); the exploration one a medal for the collectibles and
 * one for the big challenges, the earnings one the peak's sum of money.
 */
int cBERewardInterface::isTrophyOwned(int profileIndex, int characterID, int peakID, int trophyID) const
{
    switch (trophyID) {
    case kTROPHY_RACE:
    case kTROPHY_FREESTYLE:
        for (int i = 0; i < kMaxTrophyEvents; i++) {
            int event = gMedalsInfo[peakID][trophyID][i].event;
            int location = gMedalsInfo[peakID][trophyID][i].location;
            if (event < 0) {
                break;
            }
            if (!isBetterMedal(kMEDAL_NONE, getTrackMedal(profileIndex, characterID, event, location))) {
                return 0;
            }
        }
        return 1;
    case kTROPHY_EXPLORE: {
        int owned = 0;
        if (isBetterMedal(kMEDAL_NONE, getCollectiblesMedal(profileIndex, characterID, peakID))) {
            owned = isBetterMedal(kMEDAL_NONE, getBigChallengesMedal(profileIndex, characterID, peakID)) != 0;
        }
        return owned;
    }
    case kTROPHY_EARNINGS:
        return isBetterMedal(kMEDAL_NONE, getEarningsMedal(profileIndex, characterID, peakID));
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isPosterOwned__18cBERewardInterfaceiii);
#ifdef SKIP_ASM
bool cBERewardInterface::isPosterOwned(int profileIndex, int characterID, int rewardIndex)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return isRewardOwned(rewardIndex, profile->mRewards.bPosters);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isTradingCardOwned__18cBERewardInterfaceiii);
#ifdef SKIP_ASM
bool cBERewardInterface::isTradingCardOwned(int profileIndex, int characterID, int rewardIndex)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return isRewardOwned(rewardIndex, profile->mRewards.bTradingCards);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isConceptArtOwned__18cBERewardInterfaceiii);
#ifdef SKIP_ASM
bool cBERewardInterface::isConceptArtOwned(int profileIndex, int characterID, int rewardIndex)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return isRewardOwned(rewardIndex, profile->mRewards.bConceptArts);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isToyOwned__18cBERewardInterfaceiii);
#ifdef SKIP_ASM
bool cBERewardInterface::isToyOwned(int profileIndex, int characterID, int rewardIndex)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return isRewardOwned(rewardIndex, profile->mRewards.bToys);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isVideoOwned__18cBERewardInterfaceiii);
#ifdef SKIP_ASM
bool cBERewardInterface::isVideoOwned(int profileIndex, int characterID, int rewardIndex)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return isRewardOwned(rewardIndex, profile->mRewards.bVideos);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isSongInPlayList__18cBERewardInterfaceiii);
#ifdef SKIP_ASM
/** Nothing calls it. On Tour has isSongOwned here: perhaps that, reading the wrong list. */
int cBERewardInterface::isSongInPlayList(int profileIndex, int characterID, int songIndex)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return (int)((profile->mRewards.iPlayList >> songIndex) & 1);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isCheatCharOwned__18cBERewardInterfaceiii);
#ifdef SKIP_ASM
bool cBERewardInterface::isCheatCharOwned(int profileIndex, int characterID, int cheatCharID)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return isRewardOwned(cheatCharID - kFirstCheatChar, profile->mRewards.bCheatChars);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", buyReward__18cBERewardInterfaceiiiii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int cBERewardInterface::buyReward(int profileIndex, int characterID, int rewardType, int rewardIndex, int payForIt)
{
    switch (rewardType) {
    case kRewardPoster: return buyPoster(profileIndex, characterID, rewardIndex, payForIt);
    case kRewardCard: return buyTradingCard(profileIndex, characterID, rewardIndex, payForIt);
    case kRewardArt: return buyConceptArt(profileIndex, characterID, rewardIndex, payForIt);
    case kRewardVideo: return buyVideo(profileIndex, characterID, rewardIndex, payForIt);
    case kRewardToy: return buyToy(profileIndex, characterID, rewardIndex, payForIt);
    case kRewardCheatChar: return buyCheatChar(profileIndex, characterID, rewardIndex + kFirstCheatChar, payForIt);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", buyPoster__C18cBERewardInterfaceiiii);
#ifdef SKIP_ASM
/**
 * The buy functions make a reward the character's, for its price or, without @p payForIt, for nothing.
 * The last one of a kind also brings a cheat character; the videos have none.
 *
 * @return the money left
 */
int cBERewardInterface::buyPoster(int profileIndex, int characterID, int rewardIndex, int payForIt) const
{
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    markRewardOwned(rewardIndex, profile->mRewards.bPosters);
    if (payForIt) {
        tPosterInfo* poster = &getDB()->mpPosters[rewardIndex];
        econ->reduceMoney(profileIndex, characterID, poster->getCost());
    }
    if (getNumOwnedPosters(profileIndex, characterID) == getTotalNumPosters()) {
        buyCheatChar(profileIndex, characterID, kCheatChar_AllPosters, 0);
    }
    return econ->getMoney(profileIndex, characterID);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", buyTradingCard__C18cBERewardInterfaceiiii);
#ifdef SKIP_ASM
int cBERewardInterface::buyTradingCard(int profileIndex, int characterID, int rewardIndex, int payForIt) const
{
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    markRewardOwned(rewardIndex, profile->mRewards.bTradingCards);
    if (payForIt) {
        tTradingCardInfo* card = &getDB()->mpTradingCards[rewardIndex];
        econ->reduceMoney(profileIndex, characterID, card->getCost());
    }
    if (getNumOwnedTradingCards(profileIndex, characterID) == getTotalNumTradingCards()) {
        buyCheatChar(profileIndex, characterID, kCheatChar_AllTradingCards, 0);
    }
    return econ->getMoney(profileIndex, characterID);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", buyConceptArt__C18cBERewardInterfaceiiii);
#ifdef SKIP_ASM
int cBERewardInterface::buyConceptArt(int profileIndex, int characterID, int rewardIndex, int payForIt) const
{
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    markRewardOwned(rewardIndex, profile->mRewards.bConceptArts);
    if (payForIt) {
        tConceptArtInfo* art = &getDB()->mpConceptArts[rewardIndex];
        econ->reduceMoney(profileIndex, characterID, art->getCost());
    }
    if (getNumOwnedConceptArts(profileIndex, characterID) == getTotalNumConceptArts()) {
        buyCheatChar(profileIndex, characterID, kCheatChar_AllConceptArts, 0);
    }
    return econ->getMoney(profileIndex, characterID);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", buyToy__C18cBERewardInterfaceiiii);
#ifdef SKIP_ASM
int cBERewardInterface::buyToy(int profileIndex, int characterID, int rewardIndex, int payForIt) const
{
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    markRewardOwned(rewardIndex, profile->mRewards.bToys);
    if (payForIt) {
        tToyInfo* toy = &getDB()->mpToys[rewardIndex];
        econ->reduceMoney(profileIndex, characterID, toy->getCost());
    }
    if (getNumOwnedToys(profileIndex, characterID) == getTotalNumToys()) {
        buyCheatChar(profileIndex, characterID, kCheatChar_AllToys, 0);
    }
    return econ->getMoney(profileIndex, characterID);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", buyVideo__18cBERewardInterfaceiiii);
#ifdef SKIP_ASM
int cBERewardInterface::buyVideo(int profileIndex, int characterID, int rewardIndex, int payForIt)
{
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    markRewardOwned(rewardIndex, profile->mRewards.bVideos);
    if (payForIt) {
        tVideoInfo* video = &getDB()->mpVideos[rewardIndex];
        econ->reduceMoney(profileIndex, characterID, video->getCost());
    }
    return econ->getMoney(profileIndex, characterID);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", buySong__C18cBERewardInterfaceiiib);
#ifdef SKIP_ASM
int cBERewardInterface::buySong(int profileIndex, int characterID, int songIndex, bool payForIt) const
{
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    profile->mRewards.iOwnedSongList |= (ulong)1 << songIndex;
    if (payForIt) {
        econ->reduceMoney(profileIndex, characterID, kSongPrice);
    }
    return econ->getMoney(profileIndex, characterID);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", buyCheatChar__C18cBERewardInterfaceiiii);
#ifdef SKIP_ASM
int cBERewardInterface::buyCheatChar(int profileIndex, int characterID, int cheatCharID, int payForIt) const
{
    cheatCharID -= kFirstCheatChar;
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    markRewardOwned(cheatCharID, profile->mRewards.bCheatChars);
    if (payForIt) {
        tCheatCharInfo* cheatChar = &getDB()->mpCheatChars[cheatCharID];
        econ->reduceMoney(profileIndex, characterID, cheatChar->getCost());
    }
    return econ->getMoney(profileIndex, characterID);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getRadioMode__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::getRadioMode(int profileIndex, int characterID) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return profile->mRadioMode;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getOwnedSongList__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
/** One bit for each song, as in the playlist. */
int64_t cBERewardInterface::getOwnedSongList(int profileIndex, int characterID) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return profile->mRewards.iOwnedSongList;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getPlayList__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
int64_t cBERewardInterface::getPlayList(int profileIndex, int characterID) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return profile->mRewards.iPlayList;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getNumOwnedSongs__18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::getNumOwnedSongs(int profileIndex, int characterID)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return countOwnedRewards(kMaxSongs, (const char*)&profile->mRewards.iOwnedSongList);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getNumSongsInPlayList__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::getNumSongsInPlayList(int profileIndex, int characterID) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return countOwnedRewards(kMaxSongs, (const char*)&profile->mRewards.iPlayList);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", cBERewardInterface_setRadioMode);
#ifdef SKIP_ASM
void cBERewardInterface::setRadioMode(int profileIndex, int characterID, int radioMode) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    profile->mRadioMode = radioMode;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", setOwnedSongList__C18cBERewardInterfaceiiUl);
#ifdef SKIP_ASM
void cBERewardInterface::setOwnedSongList(int profileIndex, int characterID, ulong ownedSongList) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    profile->mRewards.iOwnedSongList = ownedSongList;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", setPlayList__C18cBERewardInterfaceiiUl);
#ifdef SKIP_ASM
void cBERewardInterface::setPlayList(int profileIndex, int characterID, ulong playList) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    profile->mRewards.iPlayList = playList;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getCollectibleMedalTarget__18cBERewardInterfacei10eBEMedalID);
#ifdef SKIP_ASM
/** The collectibles that a peak's medal takes. */
int cBERewardInterface::getCollectibleMedalTarget(int peakID, eBEMedalID medal)
{
    return gCollectiblesMedalLevel[peakID][medal];
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getChallengesMedalTarget__18cBERewardInterfacei10eBEMedalID);
#ifdef SKIP_ASM
/** The big challenges that a peak's medal takes. */
int cBERewardInterface::getChallengesMedalTarget(int peakID, eBEMedalID medal)
{
    return gBigChallengesMedalLevel[peakID][medal];
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getEarningsTarget__18cBERewardInterfacei);
#ifdef SKIP_ASM
/** The money, earned in all, that a peak's earnings trophy takes. */
int cBERewardInterface::getEarningsTarget(int peakID)
{
    return gEarningsMedalLevel[peakID];
}
#endif

//100%
INCLUDE_ASM("be/beintreward", calculateCollectibleMedal__18cBERewardInterfaceii);
#ifdef SKIP_ASM
/** The best medal that a number of collectibles reaches. */
int cBERewardInterface::calculateCollectibleMedal(int peakID, int numCollected)
{
    int* targets = gCollectiblesMedalLevel[peakID];
    for (int medal = 0; medal < kMEDAL_NUM; medal++) {
        if (numCollected >= targets[medal]) {
            return medal;
        }
    }
    return kMEDAL_NONE;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTrackMedal__C18cBERewardInterfaceiiii);
#ifdef SKIP_ASM
signed char cBERewardInterface::getTrackMedal(int profileIndex, int characterID, int eventID, int locationID) const
{
    tBETrackScore* score =
        (tBETrackScore*)cBELibrary::profileLib[profileIndex][characterID].getScoreStats(locationID, eventID);
    if (score == 0) {
        return kMEDAL_NONE;
    }
    return score->BestMedal;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTrackHighScore__18cBERewardInterfaceiiii);
#ifdef SKIP_ASM
/** The best score, or the best time in 1/60 s; 0 for an event that has none. */
int cBERewardInterface::getTrackHighScore(int profileIndex, int characterID, int eventID, int locationID)
{
    tBETrackScore* score =
        (tBETrackScore*)cBELibrary::profileLib[profileIndex][characterID].getScoreStats(locationID, eventID);
    if (score == 0) {
        return 0;
    }
    return score->uiHighScore;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getCollectiblesMedal__C18cBERewardInterfaceiii);
#ifdef SKIP_ASM
int cBERewardInterface::getCollectiblesMedal(int profileIndex, int characterID, int peakID) const
{
    cBEMissionInterface* missions = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    int collected = missions->getCurrentCollectForPeakByChar(profileIndex, characterID, peakID);
    int* targets = gCollectiblesMedalLevel[peakID];
    for (int medal = 0; medal < kMEDAL_NUM; medal++) {
        if (collected >= targets[medal]) {
            return medal;
        }
    }
    return kMEDAL_NONE;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getBigChallengesMedal__C18cBERewardInterfaceiii);
#ifdef SKIP_ASM
int cBERewardInterface::getBigChallengesMedal(int profileIndex, int characterID, int peakID) const
{
    cBEMissionInterface* missions = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    int completed = missions->getNumberCompletedMissionsOnPeakByChar(profileIndex, characterID, peakID);
    PC_HOOK(career_missions_done, profileIndex, characterID, peakID, &completed); // PC: a co-op partner's own (pc/ctm)
    int* targets = gBigChallengesMedalLevel[peakID];
    for (int medal = 0; medal < kMEDAL_NUM; medal++) {
        if (completed >= targets[medal]) {
            return medal;
        }
    }
    return kMEDAL_NONE;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getEarningsMedal__C18cBERewardInterfaceiii);
#ifdef SKIP_ASM
/** The earnings know one medal only: gold. */
int cBERewardInterface::getEarningsMedal(int profileIndex, int characterID, int peakID) const
{
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    unsigned int earned = econ->getTotalMoneyEarned(profileIndex, characterID);
    if (earned >= gEarningsMedalLevel[peakID]) {
        return kMEDAL_GOLD;
    }
    return kMEDAL_NONE;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", calculateBigChallengeMedal__18cBERewardInterfaceii);
#ifdef SKIP_ASM
int cBERewardInterface::calculateBigChallengeMedal(int peakID, int numCompletedChallenges)
{
    int* targets = gBigChallengesMedalLevel[peakID];
    for (int medal = 0; medal < kMEDAL_NUM; medal++) {
        if (numCompletedChallenges >= targets[medal]) {
            return medal;
        }
    }
    return kMEDAL_NONE;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", calculateEarningMedal__18cBERewardInterfaceiUi);
#ifdef SKIP_ASM
int cBERewardInterface::calculateEarningMedal(int peakID, unsigned int totalCashEarned)
{
    return totalCashEarned < gEarningsMedalLevel[peakID] ? kMEDAL_NONE : kMEDAL_GOLD;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", calculateNextEarningsLevel__C18cBERewardInterfaceii);
#ifdef SKIP_ASM
/** The next sum of money that brings a trophy; 0 when the character has all three. */
int cBERewardInterface::calculateNextEarningsLevel(int profileIndex, int characterID) const
{
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        if (!isBetterMedal(kMEDAL_NONE, getEarningsMedal(profileIndex, characterID, peak))) {
            return gEarningsMedalLevel[peak];
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", calculateNextCollectiblesLevel__C18cBERewardInterfaceiii);
#ifdef SKIP_ASM
/** The number of collectibles that brings the next better medal; 0 when the character has the best. */
int cBERewardInterface::calculateNextCollectiblesLevel(int profileIndex, int characterID, int peakID) const
{
    int medal = getCollectiblesMedal(profileIndex, characterID, peakID);
    int next = 0;
    for (int i = 0; i < kMEDAL_NUM; i++) {
        if (isBetterMedal(medal, i)) {
            if (next == 0 || gCollectiblesMedalLevel[peakID][i] < next) {
                next = gCollectiblesMedalLevel[peakID][i];
            }
        }
    }
    return next;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", calculateNextBigChallengesLevel__C18cBERewardInterfaceiii);
#ifdef SKIP_ASM
int cBERewardInterface::calculateNextBigChallengesLevel(int profileIndex, int characterID, int peakID) const
{
    int medal = getBigChallengesMedal(profileIndex, characterID, peakID);
    int next = 0;
    for (int i = 0; i < kMEDAL_NUM; i++) {
        if (isBetterMedal(medal, i)) {
            if (next == 0 || gBigChallengesMedalLevel[peakID][i] < next) {
                next = gBigChallengesMedalLevel[peakID][i];
            }
        }
    }
    return next;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", clearUserAwards__C18cBERewardInterface);
#ifdef SKIP_ASM
/** Empties the log of awards before an event, and notes what the player next earns one for. */
void cBERewardInterface::clearUserAwards() const
{
    cBELibrary::userAwards.clear();
    int characterID = cBELibrary_getCharacterID(cBELibrary_getRiderIndex(0));
    gNextEarningsLimit = calculateNextEarningsLevel(0, characterID);
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        gNextCollectiblesLimit[peak] = calculateNextCollectiblesLevel(0, characterID, peak);
    }
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        gNextBigChallengesLimit[peak] = calculateNextBigChallengesLevel(0, characterID, peak);
    }
    cBERewardInterface* rewards = cBERewardInterface_instance;
    rewards->mLastEventCashReward = 0;
    rewards->mLastEventMedal = kMEDAL_NONE;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getUserAwards__C18cBERewardInterface);
#ifdef SKIP_ASM
// The log of awards.
const cBEUserAwards* cBERewardInterface::getUserAwards() const
{
    return &cBELibrary::userAwards;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTotalNumUserAwards__C18cBERewardInterface);
#ifdef SKIP_ASM
int cBERewardInterface::getTotalNumUserAwards() const
{
    return cBELibrary::userAwards.getTotalNumAwards();
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getAwardedCash__18cBERewardInterface);
#ifdef SKIP_ASM
unsigned int cBERewardInterface::getAwardedCash()
{
    return cBELibrary::userAwards.mAwards.iCash;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", awardUserPeakPass__C18cBERewardInterfaceiii9eBEPeakID);
#ifdef SKIP_ASM
/** Opens the peaks up to @p peakID. Each one that was locked is logged as a peak pass under @p awardCategory. */
void cBERewardInterface::awardUserPeakPass(int profileIndex, int characterID, int awardCategory, eBEPeakID peakID) const
{
    cBEUserAwards* awards = &cBELibrary::userAwards;
    switch (peakID) {
    case kPEAK_1:
        break;
    case kPEAK_3:
        if (cBELibrary::profileLib[profileIndex][characterID].bPeak3Locked) {
            cBELibrary::profileLib[profileIndex][characterID].bPeak3Locked = 0;
            awards->setAward(awardCategory, kRewardPeakPass, characterID * kPEAK_NUM + kPEAK_3);
        }
        // (and the second)
    case kPEAK_2:
        if (cBELibrary::profileLib[profileIndex][characterID].bPeak2Locked) {
            cBELibrary::profileLib[profileIndex][characterID].bPeak2Locked = 0;
            awards->setAward(awardCategory, kRewardPeakPass, characterID * kPEAK_NUM + kPEAK_2);
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintreward", cBERewardInterface_getAwardTrophyCategory);
#ifdef SKIP_ASM
int cBERewardInterface::getAwardTrophyCategory(int profileIndex, int characterID, int peakID, int trophyID) const
{
    int category = -1;
    switch (trophyID) {
    case kTROPHY_RACE:
        if (peakID == kPEAK_1)
            category = kAWARD_PEAK1_RACE_TROPHY;
        else if (peakID == kPEAK_2)
            category = kAWARD_PEAK2_RACE_TROPHY;
        else if (peakID == kPEAK_3)
            category = kAWARD_PEAK3_RACE_TROPHY;
        break;
    case kTROPHY_FREESTYLE:
        if (peakID == kPEAK_1)
            category = kAWARD_PEAK1_FREESTYLE_TROPHY;
        else if (peakID == kPEAK_2)
            category = kAWARD_PEAK2_FREESTYLE_TROPHY;
        else if (peakID == kPEAK_3)
            category = kAWARD_PEAK3_FREESTYLE_TROPHY;
        break;
    case kTROPHY_EXPLORE:
        if (peakID == kPEAK_1)
            category = kAWARD_PEAK1_EXPLORE_TROPHY;
        else if (peakID == kPEAK_2)
            category = kAWARD_PEAK2_EXPLORE_TROPHY;
        else if (peakID == kPEAK_3)
            category = kAWARD_PEAK3_EXPLORE_TROPHY;
        break;
    case kTROPHY_EARNINGS:
        if (peakID == kPEAK_1)
            category = kAWARD_PEAK1_EARNINGS_TROPHY;
        else if (peakID == kPEAK_2)
            category = kAWARD_PEAK2_EARNINGS_TROPHY;
        else if (peakID == kPEAK_3)
            category = kAWARD_PEAK3_EARNINGS_TROPHY;
        break;
    }
    return category;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", cBERewardInterface_awardUserTrophy);
#ifdef SKIP_ASM
/** Gives a trophy's prizes, once. */
void cBERewardInterface::awardUserTrophy(int profileIndex, int characterID, int peakID, int trophyID)
{
    int awardCategory = getAwardTrophyCategory(profileIndex, characterID, peakID, trophyID);
    if (!isAwardReceived(profileIndex, characterID, awardCategory)) {
        awardUser(profileIndex, characterID, awardCategory);
    }
}
#endif

//100%
INCLUDE_ASM("be/beintreward", calculateUserTrackMedalRewards__18cBERewardInterfaceiiiii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void setChallengeMessagePending(int peakID, int gameEvent, int won);

/**
 * Pays an event's medal and gives all that comes with it: a prize for the first gold or platinum, the trophy and the
 * mountain when they are complete now, and the peak's next challenges.
 *
 * A medal no better than the one held pays half. (Likely a bug: a free ride or a mission leaves the award category at
 * -1, and a gold there would award that.)
 */
void cBERewardInterface::calculateUserTrackMedalRewards(int profileIndex, int characterID, int eventID, int locationID,
                                                        int medalID)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    int awardCategory = -1;
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    tBETrackScore* score = (tBETrackScore*)profile->getScoreStats(locationID, eventID);
    int trophy = getTrackTrophyID(eventID, locationID);
    int peak = getTrackPeakID(locationID);
    unsigned int cash;
    int oldMedal = score->BestMedal;
    if (eventID == kGAMEEVENT_TIME_PEAK1 || eventID == kGAMEEVENT_POINTS_PEAK1)
        peak = kPEAK_1;
    else if (eventID == kGAMEEVENT_TIME_PEAK2 || eventID == kGAMEEVENT_POINTS_PEAK2)
        peak = kPEAK_2;
    else if (eventID == kGAMEEVENT_TIME_PEAK3 || eventID == kGAMEEVENT_POINTS_PEAK3)
        peak = kPEAK_3;
    cash = econ->getCashReward(medalID, locationID, eventID);
    switch (eventID) {
    case kGAMEEVENT_RACE:
    case kGAMEEVENT_SLOPESTYLE:
    case kGAMEEVENT_SUPERPIPE:
    case kGAMEEVENT_BIGAIR:
        awardCategory = peak + kAWARD_PEAK1_EVENT_MEDAL;
        break;
    case kGAMEEVENT_RIVALTIME:
        awardCategory = peak + kAWARD_PEAK1_RIVALTIME_MEDAL;
        break;
    case kGAMEEVENT_RIVALPOINTS:
        awardCategory = peak + kAWARD_PEAK1_RIVALPOINTS_MEDAL;
        break;
    case kGAMEEVENT_TIME_PEAK1:
    case kGAMEEVENT_TIME_PEAK2:
    case kGAMEEVENT_TIME_PEAK3:
        awardCategory = peak + kAWARD_PEAK1_TIMECHALLENGE_MEDAL;
        break;
    case kGAMEEVENT_POINTS_PEAK1:
    case kGAMEEVENT_POINTS_PEAK2:
    case kGAMEEVENT_POINTS_PEAK3:
        awardCategory = peak + kAWARD_PEAK1_POINTSCHALLENGE_MEDAL;
        break;
    case kGAMEEVENT_FREERIDE:
    case kGAMEEVENT_MISSION:
        break;
    }
    if (isGoldOrPlatinum(medalID)) {
        // PC: a rider's own item
        PC_HOOK(career_medal_item, profileIndex, characterID, eventID, locationID, awardCategory,
                score->iNumGoldOrPlat);
        if (score->iNumGoldOrPlat == 0) {
            awardUser(profileIndex, characterID, awardCategory);
        }
    } else if (eventID >= kGAMEEVENT_TIME_PEAK1 && eventID <= kGAMEEVENT_POINTS_PEAK3
               && cBELibrary::raceDB.cGamePath == kGAMEPATH_WORLDCIRCUIT) {
        if (medalID == kMEDAL_BRONZE) {
            setChallengeMessagePending(peak, eventID, 0);
        } else if (medalID == kMEDAL_SILVER) {
            setChallengeMessagePending(peak, eventID, 1);
        }
    }
    if (isBetterMedal(oldMedal, medalID)) {
        int hadTrophy = isTrophyOwned(profileIndex, characterID, peak, trophy);
        awardUserCash1(profileIndex, characterID, cash);
        profile->updateMedalStats(locationID, eventID, medalID);
        if (isTrophyOwned(profileIndex, characterID, peak, trophy) && !hadTrophy) {
            awardUserTrophy(profileIndex, characterID, peak, trophy);
        }
    } else {
        profile->updateMedalStats(locationID, eventID, medalID);
        cash >>= 1;
        awardUserCash1(profileIndex, characterID, cash);
    }
    if (isMountainConquered(profileIndex, characterID)
        && !isAwardReceived(profileIndex, characterID, kAWARD_MOUNTAIN_CONQUERED)) {
        awardUser(profileIndex, characterID, kAWARD_MOUNTAIN_CONQUERED);
    }
    cBERewardInterface_instance->mLastEventMedal = medalID;
    cBERewardInterface_instance->mLastEventCashReward = cash;
    if (!isBetterMedal(kMEDAL_NONE, medalID)) {
        return;
    }

    // A medal in each of the trophy's events before the rival's opens the rival; one there too, the peak's challenge.
    int rivalSeen = 0;
    int rivalOpen = 1;
    int challengeOpen = 1;
    for (int i = 0; i < kMaxTrophyEvents; i++) {
        int location = gMedalsInfo[peak][trophy][i].location;
        int event = gMedalsInfo[peak][trophy][i].event;
        if (event == kMEDALSINFO_END) {
            PC_HOOK(career_rand, profileIndex, 1); // PC: an online career's message pick: its stream (pc/ctm)
            if (cBELibrary::raceDB.cGamePath == kGAMEPATH_WORLDCIRCUIT)
                queueForeshadowMessage(peak);
            PC_HOOK(career_rand, profileIndex, 0);
            break;
        }
        if (event >= kGAMEEVENT_RIVALTIME && event <= kGAMEEVENT_RIVALPOINTS) {
            rivalSeen = 1;
            if (!isBetterMedal(kMEDAL_NONE, getTrackMedal(profileIndex, characterID, event, location))) {
                challengeOpen = 0;
                break;
            }
        } else {
            if (!isBetterMedal(kMEDAL_NONE, getTrackMedal(profileIndex, characterID, event, location))) {
                if (!rivalSeen) {
                    PC_HOOK(career_rand, profileIndex, 1); // PC: an online career's message pick: its stream (pc/ctm)
                    if (cBELibrary::raceDB.cGamePath == kGAMEPATH_WORLDCIRCUIT)
                        queueForeshadowMessage(peak);
                    PC_HOOK(career_rand, profileIndex, 0);
                    rivalOpen = 0;
                    challengeOpen = 0;
                }
                break;
            }
        }
    }
    if (rivalOpen) {
        if (trophy == kTROPHY_RACE) {
            if (peak == kPEAK_1)
                profile->bPeak1TimeRCLocked = 0;
            else if (peak == kPEAK_2)
                profile->bPeak2TimeRCLocked = 0;
            else if (peak == kPEAK_3)
                profile->bPeak3TimeRCLocked = 0;
        } else {
            if (peak == kPEAK_1)
                profile->bPeak1FreeRCLocked = 0;
            else if (peak == kPEAK_2)
                profile->bPeak2FreeRCLocked = 0;
            else if (peak == kPEAK_3)
                profile->bPeak3FreeRCLocked = 0;
        }
        if (cBELibrary::raceDB.cGamePath == kGAMEPATH_WORLDCIRCUIT) {
            flagForeshadowGroups(peak);
        }
    }
    if (challengeOpen) {
        if (trophy == kTROPHY_RACE) {
            if (peak == kPEAK_1)
                profile->bPeak1TCLocked = 0;
            else if (peak == kPEAK_2)
                profile->bPeak2TCLocked = 0;
            else if (peak == kPEAK_3)
                profile->bPeak3TCLocked = 0;
        } else {
            if (peak == kPEAK_1)
                profile->bPeak1FCLocked = 0;
            else if (peak == kPEAK_2)
                profile->bPeak2FCLocked = 0;
            else if (peak == kPEAK_3)
                profile->bPeak3FCLocked = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/beintreward", cBERewardInterface_awardUserCash);
#ifdef SKIP_ASM
void cBERewardInterface::awardUserCash(int rider, unsigned int cash)
{
    int profileIndex = cBELibrary_getProfileIndex(rider);
    awardUserCash1(profileIndex, cBELibrary_getCharacterID(rider), cash);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", cBERewardInterface_awardUserCash1);
#ifdef SKIP_ASM
/** Pays a character, and gives the earnings trophies that the new sum reaches. */
void cBERewardInterface::awardUserCash1(int profileIndex, int characterID, unsigned int cash)
{
    cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    cBELibrary::userAwards.mAwards.iCash += cash;
    if (gNextEarningsLimit != 0
        && (unsigned int)(econ->getTotalMoneyEarned(profileIndex, characterID) + cash) >= gNextEarningsLimit) {
        int hadTrophy[kPEAK_NUM];
        int peak;
        for (peak = 0; peak < kPEAK_NUM; peak++) {
            hadTrophy[peak] = isTrophyOwned(profileIndex, characterID, peak, kTROPHY_EARNINGS);
        }
        econ->addMoney(profileIndex, characterID, cash);
        gNextEarningsLimit = calculateNextEarningsLevel(profileIndex, characterID);
        for (peak = 0; peak < kPEAK_NUM; peak++) {
            if (!hadTrophy[peak] && isTrophyOwned(profileIndex, characterID, peak, kTROPHY_EARNINGS)) {
                awardUserTrophy(profileIndex, characterID, peak, kTROPHY_EARNINGS);
            }
        }
    } else {
        econ->addMoney(profileIndex, characterID, cash);
    }
}
#endif

//100%
INCLUDE_ASM("be/beintreward", cBERewardInterface_awardUserCollectible);
#ifdef SKIP_ASM
/**
 * Call it for a collectible found: gives the exploration trophy at the count of the lowest medal.
 *
 * (Likely a bug: it gives the trophy only if it was owned before; awardUserCash1 asks for the opposite. awardUser
 * makes up for it with the next award of any kind.)
 */
void cBERewardInterface::awardUserCollectible(int rider, int peakID)
{
    cBEMissionInterface* missions = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    int collected = missions->getCurrentCollectForPeak(rider, peakID);
    int* next = &gNextCollectiblesLimit[peakID];
    if (*next <= 0) {
        return;
    }
    if (collected < *next) {
        return;
    }
    int profileIndex = cBELibrary_getProfileIndex(rider);
    int characterID = cBELibrary_getCharacterID(rider);
    int hadTrophy = isTrophyOwned(profileIndex, characterID, peakID, kTROPHY_EXPLORE);
    *next = calculateNextCollectiblesLevel(profileIndex, characterID, peakID);
    if (hadTrophy && collected == gCollectiblesMedalLevel[peakID][kMEDAL_BRONZE]) {
        awardUserTrophy(profileIndex, characterID, peakID, kTROPHY_EXPLORE);
    }
    if (isMountainConquered(profileIndex, characterID)) {
        if (!isAwardReceived(profileIndex, characterID, kAWARD_MOUNTAIN_CONQUERED)) {
            awardUser(profileIndex, characterID, kAWARD_MOUNTAIN_CONQUERED);
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/beintreward", cBERewardInterface_awardUserBigChallenge);
#ifdef SKIP_ASM
/** The same for a big challenge won, likely bug included. */
void cBERewardInterface::awardUserBigChallenge(int rider, int peakID)
{
    cBEMissionInterface* missions = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    int completed = missions->getNumberCompletedMissionsOnPeak(peakID);
    PC_HOOK(career_missions_done, cBELibrary_getProfileIndex(rider), cBELibrary_getCharacterID(rider), peakID,
            &completed); // PC
    int* next = &gNextBigChallengesLimit[peakID];
    if (*next <= 0) {
        return;
    }
    if (completed < *next) {
        return;
    }
    int profileIndex = cBELibrary_getProfileIndex(rider);
    int characterID = cBELibrary_getCharacterID(rider);
    int hadTrophy = isTrophyOwned(profileIndex, characterID, peakID, kTROPHY_EXPLORE);
    *next = calculateNextBigChallengesLevel(profileIndex, characterID, peakID);
    if (hadTrophy && completed == gBigChallengesMedalLevel[peakID][kMEDAL_BRONZE]) {
        awardUserTrophy(profileIndex, characterID, peakID, kTROPHY_EXPLORE);
    }
    if (isMountainConquered(profileIndex, characterID)) {
        if (!isAwardReceived(profileIndex, characterID, kAWARD_MOUNTAIN_CONQUERED)) {
            awardUser(profileIndex, characterID, kAWARD_MOUNTAIN_CONQUERED);
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/beintreward", awardUser1__18cBERewardInterfaceii);
#ifdef SKIP_ASM
void cBERewardInterface::awardUser1(int rider, int awardCategory)
{
    int profileIndex = cBELibrary_getProfileIndex(rider);
    awardUser(profileIndex, cBELibrary_getCharacterID(rider), awardCategory);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", cBERewardInterface_awardUser);
#ifdef SKIP_ASM
/**
 * Gives an award's prizes and logs them, then every award that is due now (it calls itself for those). Each is given
 * once, but for the event medals: there the caller sees to it.
 *
 * The first peak's trophies bring four trading cards, a poster and the second peak; the second's a toy, two concept
 * arts and the third peak; the third's, a completed peak and the mountain a cheat character; a medal an item to wear.
 */
void cBERewardInterface::awardUser(int profileIndex, int characterID, int awardCategory)
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    cBEUserAwards* awards = &cBELibrary::userAwards;
    int cards[4] = { -1, -1, -1, -1 };
    int arts[2] = { -1, -1 };
    int boltID = kNoBoltID;
    int cheatCharID = 0;

    if (awardCategory < kAWARD_PEAK1_EVENT_MEDAL || awardCategory > kAWARD_PEAK3_EVENT_MEDAL) {
        if (isAwardReceived(profileIndex, characterID, awardCategory)) {
            return;
        }
    }

    switch (awardCategory) {
    case kAWARD_MOUNTAIN_CONQUERED:
        queueMountainConqueredMessage();
        cheatCharID = 29;
        break;
    case kAWARD_MOUNTAIN_COMPLETED:
        queueMountainCompletedMessage();
        cheatCharID = 24;
        break;
    case kAWARD_PEAK1_COMPLETED:
        queuePeakCompletedMessage(kPEAK_1);
        cheatCharID = 18;
        break;
    case kAWARD_PEAK2_COMPLETED:
        queuePeakCompletedMessage(kPEAK_2);
        cheatCharID = 25;
        break;
    case kAWARD_PEAK3_COMPLETED:
        queuePeakCompletedMessage(kPEAK_3);
        cheatCharID = 26;
        break;
    case kAWARD_PEAK1_RACE_TROPHY:
    case kAWARD_PEAK1_FREESTYLE_TROPHY:
    case kAWARD_PEAK1_EXPLORE_TROPHY:
    case kAWARD_PEAK1_EARNINGS_TROPHY: {
        int i;
        for (i = 0;
             i < 4 && (cards[i] = getRandomLockedRewardIndex(profileIndex, characterID, kRewardCard)) >= 0;
             i++) {
            buyTradingCard(profileIndex, characterID, cards[i], 0);
            awards->setAward(awardCategory, kRewardCard, cards[i]);
        }
        int poster = getRandomLockedRewardIndex(profileIndex, characterID, kRewardPoster);
        if (poster >= 0) {
            buyPoster(profileIndex, characterID, poster, 0);
            awards->setAward(awardCategory, kRewardPoster, poster);
        }
        if (awardCategory == kAWARD_PEAK1_EXPLORE_TROPHY) {
            queueTrophyMessages(profileIndex);
        }
        awardUserPeakPass(profileIndex, characterID, awardCategory, kPEAK_2);
        break;
    }
    case kAWARD_PEAK2_RACE_TROPHY:
    case kAWARD_PEAK2_FREESTYLE_TROPHY:
    case kAWARD_PEAK2_EXPLORE_TROPHY:
    case kAWARD_PEAK2_EARNINGS_TROPHY: {
        int i;
        int toy = getRandomLockedRewardIndex(profileIndex, characterID, kRewardToy);
        if (toy >= 0) {
            buyToy(profileIndex, characterID, toy, 0);
            awards->setAward(awardCategory, kRewardToy, toy);
        }
        for (i = 0; i < 2 && (arts[i] = getRandomLockedRewardIndex(profileIndex, characterID, kRewardArt)) >= 0; i++) {
            buyConceptArt(profileIndex, characterID, arts[i], 0);
            awards->setAward(awardCategory, kRewardArt, arts[i]);
        }
        if (awardCategory == kAWARD_PEAK2_EXPLORE_TROPHY) {
            queueTrophyMessages(profileIndex);
        }
        awardUserPeakPass(profileIndex, characterID, awardCategory, kPEAK_3);
        break;
    }
    case kAWARD_PEAK3_RACE_TROPHY:
        cheatCharID = 27;
        break;
    case kAWARD_PEAK3_FREESTYLE_TROPHY:
        cheatCharID = 23;
        break;
    case kAWARD_PEAK3_EXPLORE_TROPHY:
        cheatCharID = 28;
        break;
    case kAWARD_PEAK3_EARNINGS_TROPHY:
        cheatCharID = 21;
        break;
    case kAWARD_PEAK1_EVENT_MEDAL:
        boltID = getRandomUnownedPeakBolt(profileIndex, characterID, kPEAK_1);
        break;
    case kAWARD_PEAK2_EVENT_MEDAL:
        boltID = getRandomUnownedPeakBolt(profileIndex, characterID, kPEAK_2);
        break;
    case kAWARD_PEAK3_EVENT_MEDAL:
        boltID = getRandomUnownedPeakBolt(profileIndex, characterID, kPEAK_3);
        break;
    case kAWARD_PEAK1_RIVALTIME_MEDAL:
    case kAWARD_PEAK2_RIVALTIME_MEDAL:
    case kAWARD_PEAK3_RIVALTIME_MEDAL:
    case kAWARD_PEAK1_RIVALPOINTS_MEDAL:
    case kAWARD_PEAK2_RIVALPOINTS_MEDAL:
    case kAWARD_PEAK3_RIVALPOINTS_MEDAL:
    case kAWARD_PEAK1_TIMECHALLENGE_MEDAL:
    case kAWARD_PEAK2_TIMECHALLENGE_MEDAL:
    case kAWARD_PEAK3_TIMECHALLENGE_MEDAL:
    case kAWARD_PEAK1_POINTSCHALLENGE_MEDAL:
    case kAWARD_PEAK2_POINTSCHALLENGE_MEDAL:
    case kAWARD_PEAK3_POINTSCHALLENGE_MEDAL:
        boltID = getRandomUnownedAwardBolt(profileIndex, characterID);
        break;
    }

    setBit(awardCategory, profile->mAwardsReceived);
    if (cheatCharID != 0) {
        awards->setAward(awardCategory, kRewardCheatChar, cheatCharID);
        buyCheatChar(profileIndex, characterID, cheatCharID, 0);
    }
    if (boltID != kNoBoltID) {
        cBEBoltInterface* bolts = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
        awards->setAward(awardCategory, kRewardBolt, boltID);
        bolts->buyBolt(profileIndex, characterID, boltID, 0);
    }
    if (isMountainConquered(profileIndex, characterID)) {
        if (!isAwardReceived(profileIndex, characterID, kAWARD_MOUNTAIN_CONQUERED)) {
            awardUser(profileIndex, characterID, kAWARD_MOUNTAIN_CONQUERED);
        }
    }
    if (isMountainCompleted(profileIndex, characterID)) {
        if (!isAwardReceived(profileIndex, characterID, kAWARD_MOUNTAIN_COMPLETED)) {
            awardUser(profileIndex, characterID, kAWARD_MOUNTAIN_COMPLETED);
        }
    }
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        if (isPeakCompleted(profileIndex, characterID, peak)) {
            if (!isAwardReceived(profileIndex, characterID, peak + kAWARD_PEAK1_COMPLETED)) {
                awardUser(profileIndex, characterID, peak + kAWARD_PEAK1_COMPLETED);
            }
        }
    }
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        for (int trophy = 0; trophy < kTROPHY_NUM; trophy++) {
            int trophyCategory = getAwardTrophyCategory(profileIndex, characterID, peak, trophy);
            if (isTrophyOwned(profileIndex, characterID, peak, trophy)) {
                if (!isAwardReceived(profileIndex, characterID, trophyCategory)) {
                    awardUserTrophy(profileIndex, characterID, peak, trophy);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isAwardReceived__C18cBERewardInterfaceiii);
#ifdef SKIP_ASM
int cBERewardInterface::isAwardReceived(int profileIndex, int characterID, int awardCategory) const
{
    cBECharProfileDB* profile = &cBELibrary::profileLib[profileIndex][characterID];
    return isBitSet(awardCategory, profile->mAwardsReceived);
}
#endif

//100%
INCLUDE_ASM("be/beintreward", isBitSet__C18cBERewardInterfaceiPCUc);
#ifdef SKIP_ASM
int cBERewardInterface::isBitSet(int bitIndex, const unsigned char* bits) const
{
    int bit = bitIndex % 8;
    return (bits[(unsigned int)bitIndex / 8] >> bit) & 1;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", setBit__C18cBERewardInterfaceiPUc);
#ifdef SKIP_ASM
void cBERewardInterface::setBit(int bitIndex, unsigned char* bits) const
{
    int bit = bitIndex % 8;
    bits[(unsigned int)bitIndex / 8] |= 1 << bit;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTrackPeakID__18cBERewardInterfacei);
#ifdef SKIP_ASM
int cBERewardInterface::getTrackPeakID(int locationID)
{
    return cBELibrary::locationDB[locationID].segmentID;
}
#endif

//100%
INCLUDE_ASM("be/beintreward", getTrackTrophyID__18cBERewardInterfaceii);
#ifdef SKIP_ASM
/** The trophy that an event at a location counts for, or -1. A peak's challenge has the event alone to go by. */
int cBERewardInterface::getTrackTrophyID(int eventID, int locationID)
{
    for (int peak = 0; peak < kPEAK_NUM; peak++) {
        for (int trophy = 0; trophy < kTROPHY_NUM; trophy++) {
            for (int i = 0; i < kMaxTrophyEvents; i++) {
                if (gMedalsInfo[peak][trophy][i].event == eventID) {
                    if (gMedalsInfo[peak][trophy][i].location == locationID || eventID == kGAMEEVENT_TIME_PEAK1
                        || eventID == kGAMEEVENT_TIME_PEAK2 || eventID == kGAMEEVENT_TIME_PEAK3
                        || eventID == kGAMEEVENT_POINTS_PEAK1 || eventID == kGAMEEVENT_POINTS_PEAK2
                        || eventID == kGAMEEVENT_POINTS_PEAK3) {
                        return trophy;
                    }
                }
            }
        }
    }
    return -1;
}
#endif

INCLUDE_ASM("be/beintreward", getDB__18cBERewardInterface);
#ifdef SKIP_ASM
cBERewardDB* cBERewardInterface::getDB()
{
    return &cBELibrary::rewardDB;
}
#endif
