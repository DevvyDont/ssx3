#include "common.h"
#include "be/beintnewrace.h"
#include "sound/ssxaudio.h"
#include "be/berewarddb.h"
#include "fe/feboltfilemanager.h"
#include "be/beintmission.h"
#include "be/beintscore.h"
#include "be/belibrary.h"
#include "bx/memnew.h"
#include "fe/ovstatehud.h"
#include "fe/fereal.h"
#include "be/bestate.h"
#include "be/beintaggression.h"
#include "be/beintoption.h"
#include "be/beintstat.h"
#include "be/beintplayer.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "be/bedbreward.h"
#include "bx/memory.h"

//100%
INCLUDE_ASM("be/bedbreward", __11cBERewardDB);
#ifdef SKIP_ASM
/**
 * Constructs the reward database: sets the load handle (+0x0) to -1 and zeroes the table pointers and counts.
 *
 * Zeroes +0x4 to +0x24 and +0x2C to +0x4C. It skips +0x28 and +0x50, the cheat-character table and count that
 * cBERewardDB::initRewards fills and cBERewardInterface::getTotalNumCheatChars reads (an oversight; the one instance,
 * cBELibrary::rewardDB, is a zeroed global anyway).
 */
cBERewardDB::cBERewardDB()
{
    mpRewardsFile = 0;
    mRewardFileIndex = -1;
    mpTrophies = 0;
    mpMedals = 0;
    mpPeakPasses = 0;
    mpPosters = 0;
    mpTradingCards = 0;
    mpConceptArts = 0;
    mpToys = 0;
    mpVideos = 0;
    mpStrings = 0;
    mNumTrophies = 0;
    mNumMedals = 0;
    mNumPeakPasses = 0;
    mNumPosters = 0;
    mNumTradingCards = 0;
    mNumConceptArts = 0;
    mNumToys = 0;
    mNumVideos = 0;
}
#endif

//100%
INCLUDE_ASM("be/bedbreward", _$_11cBERewardDB);
#ifdef SKIP_ASM
/**
 * Destroys the reward database: frees its data with cBERewardDB::purge and deletes the object when bit 0 of g++'s delete flag is set.
 */
cBERewardDB::~cBERewardDB()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("be/bedbreward", initRewards__11cBERewardDBPc);
#ifdef SKIP_ASM
#define FIXUP(e) if (e) e = mpStrings + ((int)e - 1)

/**
 * Parses a loaded reward file into the reward database's tables and turns its string offsets into pointers.
 *
 * Stores @p data at +0x4 (On Tour mpRewardsFile). The file starts with nine (type (tRewardType), count) word pairs,
 * each followed by its records: type 0 trophies and 1 medals (3 string words each), 2 peak passes (2), 3 posters, 4
 * trading cards, 5 concept arts, 6 videos, 7 toys and 8 cheat characters (16-byte records, 3 strings). The tables and
 * counts land at On Tour cBERewardDB's mpTrophies..mpCheatChars (+0x8 to +0x28) and mNumTrophies..mNumCheatChars (+0x30
 * to +0x50).
 *
 * After the pairs comes one word, then the string pool (+0x2C, mpStrings). Every non-zero string word is an offset + 1
 * into the pool and becomes strings + (offset - 1). cBERewardDB::init calls it after a synchronous load and
 * cBERewardDB::update calls it once an asynchronous load has finished.
 *
 * @param data  the loaded reward file (On Tour pFileData)
 */
void cBERewardDB::initRewards(char* data)
{
    // ORIGINAL-PTR: a reward file blob (On Tour initRewards(char* pFileData)): variable-length records, each
    // (type, count) pair followed by its count records, whose char* strings (On Tour tTrophyInfo::mNameStringID and
    // the like) hold pool offsets + 1 that are relocated in place.
    int n;
    int* cursor = (int*)data;
    mpRewardsFile = data;
    for (n = 0; n < 9; n++) {
        unsigned int type = *cursor++;
        int count = *cursor++;
        if (count != 0) {
            switch (type) {
            case kRewardTrophy:
                mpTrophies = (tTrophyInfo*)cursor;
                mNumTrophies = count;
                cursor = (int*)((tTrophyInfo*)cursor + count);
                break;
            case kRewardMedal:
                mpMedals = (tMedalInfo*)cursor;
                mNumMedals = count;
                cursor = (int*)((tMedalInfo*)cursor + count);
                break;
            case kRewardPeakPass:
                mpPeakPasses = (tPeakPassInfo*)cursor;
                mNumPeakPasses = count;
                cursor = (int*)((tPeakPassInfo*)cursor + count);
                break;
            case kRewardPoster:
                mpPosters = (tPosterInfo*)cursor;
                mNumPosters = count;
                cursor = (int*)((tPosterInfo*)cursor + count);
                break;
            case kRewardCard:
                mpTradingCards = (tTradingCardInfo*)cursor;
                mNumTradingCards = count;
                cursor = (int*)((tTradingCardInfo*)cursor + count);
                break;
            case kRewardArt:
                mpConceptArts = (tConceptArtInfo*)cursor;
                mNumConceptArts = count;
                cursor = (int*)((tConceptArtInfo*)cursor + count);
                break;
            case kRewardVideo:
                mpVideos = (tVideoInfo*)cursor;
                mNumVideos = count;
                cursor = (int*)((tVideoInfo*)cursor + count);
                break;
            case kRewardToy:
                mpToys = (tToyInfo*)cursor;
                mNumToys = count;
                cursor = (int*)((tToyInfo*)cursor + count);
                break;
            case kRewardCheatChar:
                mpCheatChars = (tCheatCharInfo*)cursor;
                mNumCheatChars = count;
                cursor = (int*)((tCheatCharInfo*)cursor + count);
                break;
            }
        }
    }
    cursor++;
    mpStrings = (char*)cursor;
    for (int i = 0; i < mNumTrophies; i++) {
        tTrophyInfo* e = &mpTrophies[i];
        FIXUP(e->mNameStringID);
        FIXUP(e->mpTextureFileName);
        FIXUP(e->mpIconName);
    }
    for (int i = 0; i < mNumMedals; i++) {
        tMedalInfo* e = &mpMedals[i];
        FIXUP(e->mNameStringID);
        FIXUP(e->mpTextureFileName);
        FIXUP(e->mpIconName);
    }
    for (int i = 0; i < mNumPeakPasses; i++) {
        tPeakPassInfo* e = &mpPeakPasses[i];
        FIXUP(e->mNameStringID);
        FIXUP(e->mpTextureFileName);
    }
    for (int i = 0; i < mNumPosters; i++) {
        tPosterInfo* e = &mpPosters[i];
        FIXUP(e->mNameStringID);
        FIXUP(e->mpTextureFileName);
        FIXUP(e->mpIconName);
    }
    for (int i = 0; i < mNumTradingCards; i++) {
        tTradingCardInfo* e = &mpTradingCards[i];
        FIXUP(e->mNameStringID);
        FIXUP(e->mpTextureFileName);
        FIXUP(e->mpIconName);
    }
    for (int i = 0; i < mNumConceptArts; i++) {
        tConceptArtInfo* e = &mpConceptArts[i];
        FIXUP(e->mNameStringID);
        FIXUP(e->mpTextureFileName);
        FIXUP(e->mpIconName);
    }
    for (int i = 0; i < mNumVideos; i++) {
        tVideoInfo* e = &mpVideos[i];
        FIXUP(e->mNameStringID);
        FIXUP(e->mpVideoFileName);
        FIXUP(e->mpIconName);
    }
    for (int i = 0; i < mNumToys; i++) {
        tToyInfo* e = &mpToys[i];
        FIXUP(e->mNameStringID);
        FIXUP(e->mpTextureFileName);
        FIXUP(e->mpIconName);
    }
    for (int i = 0; i < mNumCheatChars; i++) {
        tCheatCharInfo* e = &mpCheatChars[i];
        FIXUP(e->mNameStringID);
        FIXUP(e->mpIconName);
        FIXUP(e->mpHelpStringID);
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbreward", init__11cBERewardDBb);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
extern "C" int BXFILE_sizez(int file);
extern "C" void FILE_loadatz(int file, void* data, int size);
int cFEBoltFileManager_requestFile_view(void* self, int bank, int id, int a3, int a4,
                                        int a5) __asm__("cFEBoltFileManager_requestFile");

/**
 * Loads the reward database "data/be/rwrdps2.dat", at once or through the front end's asynchronous loader.
 *
 * Synchronously it reads the whole file into a "Rewards File" block, parses it (initRewards) and stores -1
 * at +0x0; otherwise it stores the request id that cFEBoltFileManager_requestFile returns for the front end's +0x1A70 object.
 *
 * @param async  0 to load now, else passed on to the asynchronous request
 */
void cBERewardDB::init(bool async)
{
    if (async == 0)
    {
        int size = BXFILE_sizez(gRewardsFileName);
        void* data = operator_new(size, "Rewards File", 0, 0);
        FILE_loadatz(gRewardsFileName, data, size);
        initRewards((char*)data);
        *((int*)this) = -1;
    }
    else
    {
        *((int*)this) = cFEBoltFileManager_requestFile_view(
                SSXApp->RealFE->mBoltFileManager, 0, gRewardsFileName, 10, async, 0);
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbreward", purge__11cBERewardDB);
#ifdef SKIP_ASM
/**
 * Releases the reward database: cancels its pending file request, frees the loaded rewards file and clears the fields.
 *
 * A request id at +0x0 that is not negative is dropped on the front end's loader (SSXApp->RealFE + 0x1A70) with
 * cFEBoltFileManager::releaseFile and cFEBoltFileManager::freeFile. The file buffer (+0x4) is freed with cMemMan_free. Then +0x0 becomes -1 and the
 * other words up to +0x4C become 0, except +0x28, which is left as it was (likely an oversight).
 */
void cBERewardDB::purge()
{
    if (mRewardFileIndex >= 0)
    {
        cFEBoltFileManager* snd = (cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager;
        snd->releaseFile(0, mRewardFileIndex);
        snd->freeFile(0, mRewardFileIndex);
    }
    if (mpRewardsFile != 0)
    {
        cMemMan_free(mpRewardsFile);
    }
    mRewardFileIndex = -1;
    mpRewardsFile = 0;
    mpTrophies = 0;
    mpMedals = 0;
    mpPeakPasses = 0;
    mpPosters = 0;
    mpTradingCards = 0;
    mpConceptArts = 0;
    mpToys = 0;
    mpVideos = 0;
    mpStrings = 0;
    mNumTrophies = 0;
    mNumMedals = 0;
    mNumPeakPasses = 0;
    mNumPosters = 0;
    mNumTradingCards = 0;
    mNumConceptArts = 0;
    mNumToys = 0;
    mNumVideos = 0;
}
#endif

//100%
INCLUDE_ASM("be/bedbreward", update__11cBERewardDB);
#ifdef SKIP_ASM
/**
 * Finishes an asynchronous rewards-file load once the file has arrived.
 *
 * When the request id at +0x0 is not negative and the front end's loader (SSXApp->RealFE + 0x1A70) reports it done
 * (cFEBoltFileManager::isFileLoaded), parses the loaded data (initRewards with the buffer from
 * cFEBoltFileManager::detachFileData), releases the request (cFEBoltFileManager::releaseFile) and sets +0x0 to -1.
 * cBERewardDB::init starts such a load when called with async set.
 */
void cBERewardDB::update()
{
    if (*((int*)this) >= 0) {
        cFEBoltFileManager* snd = (cFEBoltFileManager*)SSXApp->RealFE->mBoltFileManager;
        if (snd->isFileLoaded(0, *((int*)this)) != 0) {
            initRewards((char*)snd->detachFileData(0, *((int*)this)));
            snd->releaseFile(0, *((int*)this));
            *((int*)this) = -1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbreward", getRewardName__C11cBERewardDBii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sRec12_AF40 { int id; int f4; int f8; };
struct sRec16_AF40 { int id; int f4; int f8; int fC; };

/**
 * Returns the first word (the name) of reward record @p idx in the table of reward type @p type, or 0 for type 9.
 *
 * Types 0 and 1 use 12-byte records (tables at +0x8, +0xC), type 2 8-byte records (+0x10), types 3-8 16-byte records
 * (+0x14, +0x18, +0x1C, then type 6 at +0x24, type 7 at +0x20, type 8 at +0x28). No bounds check.
 *
 * @param type  the reward type (tRewardType), 0-9
 * @param idx  the record index
 * @return the record's first word
 */
// Returns the id of entry idx in the reward table of the given type.
int cBERewardDB::getRewardName(int type, int idx) const
{
    switch (type) {
    case kRewardTrophy: { int off = idx * 12; return *(int*)((char*)(sRec12_AF40*)mpTrophies + off); }
    case kRewardMedal: { int off = idx * 12; return *(int*)((char*)(sRec12_AF40*)mpMedals + off); }
    case kRewardPeakPass: { int off = idx * 8; return *(int*)((char*)mpPeakPasses + off); }
    case kRewardPoster: { int off = idx * 16; return *(int*)((char*)(sRec16_AF40*)mpPosters + off); }
    case kRewardCard: { int off = idx * 16; return *(int*)((char*)(sRec16_AF40*)mpTradingCards + off); }
    case kRewardArt: { int off = idx * 16; return *(int*)((char*)(sRec16_AF40*)mpConceptArts + off); }
    case kRewardVideo: { int off = idx * 16; return *(int*)((char*)(sRec16_AF40*)mpVideos + off); }
    case kRewardToy: { int off = idx * 16; return *(int*)((char*)(sRec16_AF40*)mpToys + off); }
    case kRewardCheatChar: { int off = idx * 16; return *(int*)((char*)(sRec16_AF40*)mpCheatChars + off); }
    case kRewardBolt: break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/bedbreward", func_0015AFE8);
#ifdef SKIP_ASM
/**
 * Returns @p self; any further arguments (it is variadic) are spilled to the stack and ignored.
 *
 * Only the register save area of a varargs function remains, so this is probably a compiled-out debug helper. It sits
 * just before the unit's static initializer __sti__all_in_one_be_cpp, like func_003150B8 in animation/gameanimmap.
 *
 * @return @p self
 */
extern "C" void* func_0015AFE8(void* self, ...)
{
    return self;
}
#endif
