#ifndef FE_FESTATEREWARDS_H
#define FE_FESTATEREWARDS_H
#pragma interface

// The lodge's and the stores' reward galleries: a grid of pictures, four rows of eight, one screen for each kind of
// reward. cFEStateRewardGalleryBase does the work; the six classes below it know their own table of the reward
// database.
// Where the names come from: docs/classes/festaterewards.md.

#include "layout.h"
#include "vtable.h"

class cUISoundInterface;
struct cTextureElement;

#include "bx/hashvalue.h"
#include "ui/uiicon.h"
#include "ui/uistate.h"
#include "ui/uitext.h"
#include "fe/festate.h"
#include "be/berewarddb.h"

// A picture of the icon file: its name there and the texture made of it.
struct tIconInfo {
    char mName[5];                  // 0x0
    char unk_5[0x3];                // 0x5 padding
    int mID;                        // 0x8
};

struct SHAPEFILE;

struct cFEStateRewardGalleryBase : public cFEState {
    enum { kNumRows = 4, kNumColumns = 8, kMaxIcons = 180 };       // (names ours)
    // mLoadingState's bits (names ours).
    enum { kRewardsLoading = 1, kRewardsLoaded = 2, kIconsLoading = 4, kIconsLoaded = 8 };

    // (The qualified call is the base's own purgeRewards, the one a destructor runs.)
    virtual ~cFEStateRewardGalleryBase()
    {
        cFEStateRewardGalleryBase::purgeRewards();
        purgeIcons();
    }
    // What each kind of reward answers; a reward is its record in the database (tPosterInfo and so on).
    virtual const char* getIconsFileName() { return 0; }
    virtual int getIconID(int) { return -1; }
    virtual const cTextureElement* getTextureElement(int) { return 0; }
    virtual void allocRewards() {}
    virtual void purgeRewards() {}
    virtual void buyReward(int rIndex);
    virtual void showReward(int rIndex);
    virtual void showBuyPopup(int rIndex);
    virtual void updateHelpText(int rIndex);
    virtual const void* getReward(int) { return 0; }
    virtual int getRewardCost(const void*) { return 0; }
    virtual int getRewardStoreNum(const void*) { return 0; }
    virtual const char* getRewardName(const void*) { return 0; }
    virtual bool isRewardOwned(int rIndex);
    virtual void updateRow(int rowNum);
    virtual void updateList();
    virtual void updatePageNumber();
    virtual void updateRewardInfo();
    virtual void updateAvailableCash();
    virtual void updateCounter();
    virtual void updateHighlither();
    virtual void updateArrows();
    int mLoadingState;              // 0x048
    int mRewardType;                // 0x04C
    int mCharID;                    // 0x050
    int mMoney;                     // 0x054
    int mMaxRewardRows;             // 0x058
    int mMaxRewardColumns;          // 0x05C
    int mNumRows;                   // 0x060
    int mFirstVisibleRow;           // 0x064
    int mNumTotalRewards;           // 0x068
    int mNumUnlockedRewards;        // 0x06C
    float mHorizHilighterOffset;    // 0x070
    float mVertHilighterOffset;     // 0x074
    int mNumIcons;                  // 0x078
    tIconInfo mIcons[kMaxIcons];          // 0x07C
    int mIconsFileIndex;            // 0x8EC
    int mStoreNum;                  // 0x8F0 1 to 3, or -1 in the lodge
    cUIThing* mpMenu;               // 0x8F4
    cUIThing* mpHilighter;          // 0x8F8
    cUIIcon* mpSelected;            // 0x8FC
    cUIText* mpHelpText;            // 0x900
    cUIText* mpPageNumberText;      // 0x904
    cUIText* mpRewardNameText;      // 0x908
    cUIText* mpRewardCostText;      // 0x90C
    cUIText* mpAvailableCashText;   // 0x910
    cUIText* mpNumRewards;          // 0x914
    cUIText* mpTotalRewards;        // 0x918
    cUIIcon* mpArrowUp;             // 0x91C
    cUIIcon* mpArrowDown;           // 0x920
    cUIIcon* mpIcons[kNumRows][kNumColumns];        // 0x924
    cUIThing* mpIconBacks[kNumRows][kNumColumns];   // 0x9A4

    cFEStateRewardGalleryBase() : cFEState(0) {}
    cFEStateRewardGalleryBase(cUIEngine* pEngine, signed char userNum, int inStore, int rewardType);
    int getIconID(const char* name) __asm__("cFEStateRewardGalleryBase_getIconID");
    int getStoreNum() const { return mStoreNum; }
    unsigned int isInStore() const { return mStoreNum >= 0; }
    int isIconsLoaded() { return (mLoadingState & kIconsLoaded) != 0; }
    int isRewardsLoaded() { return (mLoadingState & kRewardsLoaded) != 0; }
    void setHelpText(const char* id) { mpHelpText->setUnicodeStringByID(GetHashValue32(id)); }  // (name ours; inlined)
    void setBuyHelpText(int storeNum, const void* reward);  // (name ours; inlined in the .cpp)
    void loadIcons();
    void updateIconsLoad();
    void allocIcons(SHAPEFILE* pFile);
    void purgeIcons();
    void loadRewards();
    void updateRewardsLoad();
    virtual void onCreateScreen();
    virtual void onUpdate();
    virtual bool onInputBegin(cUIInput* pInput);
    virtual void onGainFocus(cUIState*);
    virtual void onPopupEvent(cUIState* popup, unsigned int event);
    virtual void onWidgetCreate(cUIThing* pWidget);

    static char* iconBackWidgetNameTable[][8] __asm__("cFEStateRewardGalleryBase_iconBackWidgetNameTable");
    static char* iconWidgetNameTable[][8] __asm__("cFEStateRewardGalleryBase_iconWidgetNameTable");
};

CHECK_OFFSET(cFEStateRewardGalleryBase, mLoadingState, 0x048);
CHECK_OFFSET(cFEStateRewardGalleryBase, mRewardType, 0x04C);
CHECK_OFFSET(cFEStateRewardGalleryBase, mCharID, 0x050);
CHECK_OFFSET(cFEStateRewardGalleryBase, mMoney, 0x054);
CHECK_OFFSET(cFEStateRewardGalleryBase, mMaxRewardRows, 0x058);
CHECK_OFFSET(cFEStateRewardGalleryBase, mMaxRewardColumns, 0x05C);
CHECK_OFFSET(cFEStateRewardGalleryBase, mNumRows, 0x060);
CHECK_OFFSET(cFEStateRewardGalleryBase, mFirstVisibleRow, 0x064);
CHECK_OFFSET(cFEStateRewardGalleryBase, mNumTotalRewards, 0x068);
CHECK_OFFSET(cFEStateRewardGalleryBase, mNumUnlockedRewards, 0x06C);
CHECK_OFFSET(cFEStateRewardGalleryBase, mHorizHilighterOffset, 0x070);
CHECK_OFFSET(cFEStateRewardGalleryBase, mVertHilighterOffset, 0x074);
CHECK_OFFSET(cFEStateRewardGalleryBase, mNumIcons, 0x078);
CHECK_OFFSET(cFEStateRewardGalleryBase, mIcons, 0x07C);
CHECK_OFFSET(cFEStateRewardGalleryBase, mIconsFileIndex, 0x8EC);
CHECK_OFFSET(cFEStateRewardGalleryBase, mStoreNum, 0x8F0);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpMenu, 0x8F4);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpHilighter, 0x8F8);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpSelected, 0x8FC);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpHelpText, 0x900);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpPageNumberText, 0x904);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpRewardNameText, 0x908);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpRewardCostText, 0x90C);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpAvailableCashText, 0x910);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpNumRewards, 0x914);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpTotalRewards, 0x918);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpArrowUp, 0x91C);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpArrowDown, 0x920);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpIcons, 0x924);
CHECK_OFFSET(cFEStateRewardGalleryBase, mpIconBacks, 0x9A4);
CHECK_SIZE(cFEStateRewardGalleryBase, 0xA24);
RETAIL_VTABLE_ALIAS("_vt$25cFEStateRewardGalleryBase", "cFEStateRewardGalleryBase_vtbl")


// The six galleries. Each has its table of the database and a list of what it shows of it (all of it), which
// allocRewards fills and purgeRewards empties; the lists' lengths are retail's (kMax..., names ours).
struct cFEStateRewardGalleryPosters : public cFEStateRewardGalleryBase {
    enum { kMaxPosters = 43 };

    const tPosterInfo* mpDBPosters; // 0xA24
    const tPosterInfo* mpPosters[kMaxPosters];  // 0xA28

    cFEStateRewardGalleryPosters(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryPosters() RETAIL_CTOR_NAME("cFEStateRewardGalleryPosters1__28cFEStateRewardGalleryPosters");
    virtual ~cFEStateRewardGalleryPosters() {}
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpPosters[i]; }
    virtual int getRewardStoreNum(const void* reward) { return ((const tPosterInfo*)reward)->mStoreNum; }
    virtual const char* getRewardName(const void* reward) { return ((const tPosterInfo*)reward)->mNameStringID; }
    virtual const char* getIconsFileName();
    virtual int getIconID(int index);
    virtual int getRewardCost(const void* reward) { return ((const tPosterInfo*)reward)->getCost(); }
};

inline cFEStateRewardGalleryPosters::cFEStateRewardGalleryPosters() {}

CHECK_OFFSET(cFEStateRewardGalleryPosters, mpDBPosters, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryPosters, mpPosters, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryPosters, 0xAD4);
RETAIL_VTABLE_ALIAS("_vt$28cFEStateRewardGalleryPosters", "cFEStateRewardGalleryPosters_vtbl")

struct cFEStateRewardGalleryTradingCards : public cFEStateRewardGalleryBase {
    enum { kMaxTradingCards = 116 };

    const tTradingCardInfo* mpDBTradingCards; // 0xA24
    const tTradingCardInfo* mpTradingCards[kMaxTradingCards];  // 0xA28

    cFEStateRewardGalleryTradingCards(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryTradingCards()
        RETAIL_CTOR_NAME("cFEStateRewardGalleryTradingCards1__33cFEStateRewardGalleryTradingCards");
    virtual ~cFEStateRewardGalleryTradingCards() {}
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpTradingCards[i]; }
    virtual int getRewardStoreNum(const void* reward) { return ((const tTradingCardInfo*)reward)->mStoreNum; }
    virtual const char* getRewardName(const void* reward) { return ((const tTradingCardInfo*)reward)->mNameStringID; }
    virtual const char* getIconsFileName();
    virtual int getIconID(int index);
    virtual int getRewardCost(const void* reward) { return ((const tTradingCardInfo*)reward)->getCost(); }
};

inline cFEStateRewardGalleryTradingCards::cFEStateRewardGalleryTradingCards() {}

CHECK_OFFSET(cFEStateRewardGalleryTradingCards, mpDBTradingCards, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryTradingCards, mpTradingCards, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryTradingCards, 0xBF8);
RETAIL_VTABLE_ALIAS("_vt$33cFEStateRewardGalleryTradingCards", "cFEStateRewardGalleryTradingCards_vtbl")

struct cFEStateRewardGalleryConceptArts : public cFEStateRewardGalleryBase {
    enum { kMaxConceptArts = 100 };

    const tConceptArtInfo* mpDBConceptArts; // 0xA24
    const tConceptArtInfo* mpConceptArts[kMaxConceptArts];  // 0xA28

    cFEStateRewardGalleryConceptArts(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryConceptArts()
        RETAIL_CTOR_NAME("cFEStateRewardGalleryConceptArts1__32cFEStateRewardGalleryConceptArts");
    virtual ~cFEStateRewardGalleryConceptArts() {}
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpConceptArts[i]; }
    virtual int getRewardStoreNum(const void* reward) { return ((const tConceptArtInfo*)reward)->mStoreNum; }
    virtual const char* getRewardName(const void* reward) { return ((const tConceptArtInfo*)reward)->mNameStringID; }
    virtual const char* getIconsFileName();
    virtual int getIconID(int index);
    virtual int getRewardCost(const void* reward) { return ((const tConceptArtInfo*)reward)->getCost(); }
};

inline cFEStateRewardGalleryConceptArts::cFEStateRewardGalleryConceptArts() {}

CHECK_OFFSET(cFEStateRewardGalleryConceptArts, mpDBConceptArts, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryConceptArts, mpConceptArts, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryConceptArts, 0xBB8);
RETAIL_VTABLE_ALIAS("_vt$32cFEStateRewardGalleryConceptArts", "cFEStateRewardGalleryConceptArts_vtbl")

struct cFEStateRewardGalleryVideos : public cFEStateRewardGalleryBase {
    enum { kMaxVideos = 2 };

    const tVideoInfo* mpDBVideos;   // 0xA24
    const tVideoInfo* mpVideos[kMaxVideos];  // 0xA28

    cFEStateRewardGalleryVideos(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryVideos() RETAIL_CTOR_NAME("cFEStateRewardGalleryVideos1__27cFEStateRewardGalleryVideos");
    virtual ~cFEStateRewardGalleryVideos() {}
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpVideos[i]; }
    virtual int getRewardStoreNum(const void* reward) { return ((const tVideoInfo*)reward)->mStoreNum; }
    virtual const char* getRewardName(const void* reward) { return ((const tVideoInfo*)reward)->mNameStringID; }
    virtual const char* getIconsFileName();
    virtual int getIconID(int index);
    virtual int getRewardCost(const void* reward) { return ((const tVideoInfo*)reward)->getCost(); }
};

inline cFEStateRewardGalleryVideos::cFEStateRewardGalleryVideos() {}

CHECK_OFFSET(cFEStateRewardGalleryVideos, mpDBVideos, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryVideos, mpVideos, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryVideos, 0xA30);
RETAIL_VTABLE_ALIAS("_vt$27cFEStateRewardGalleryVideos", "cFEStateRewardGalleryVideos_vtbl")

struct cFEStateRewardGalleryToys : public cFEStateRewardGalleryBase {
    enum { kMaxToys = 28 };

    const tToyInfo* mpDBToys;       // 0xA24
    const tToyInfo* mpToys[kMaxToys];  // 0xA28

    cFEStateRewardGalleryToys(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryToys() RETAIL_CTOR_NAME("cFEStateRewardGalleryToys1__25cFEStateRewardGalleryToys");
    virtual ~cFEStateRewardGalleryToys() {}
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpToys[i]; }
    virtual int getRewardStoreNum(const void* reward) { return ((const tToyInfo*)reward)->mStoreNum; }
    virtual const char* getRewardName(const void* reward) { return ((const tToyInfo*)reward)->mNameStringID; }
    virtual const char* getIconsFileName();
    virtual int getIconID(int index);
    virtual int getRewardCost(const void* reward) { return ((const tToyInfo*)reward)->getCost(); }
};

inline cFEStateRewardGalleryToys::cFEStateRewardGalleryToys() {}

CHECK_OFFSET(cFEStateRewardGalleryToys, mpDBToys, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryToys, mpToys, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryToys, 0xA98);
RETAIL_VTABLE_ALIAS("_vt$25cFEStateRewardGalleryToys", "cFEStateRewardGalleryToys_vtbl")

struct cFEStateRewardGalleryCheatChars : public cFEStateRewardGalleryBase {
    enum { kMaxCheatChars = 28 };

    const tCheatCharInfo* mpDBCheatChars; // 0xA24
    const tCheatCharInfo* mpCheatChars[kMaxCheatChars];  // 0xA28

    cFEStateRewardGalleryCheatChars(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryCheatChars()
        RETAIL_CTOR_NAME("cFEStateRewardGalleryCheatChars1__31cFEStateRewardGalleryCheatChars");
    virtual ~cFEStateRewardGalleryCheatChars() {}
    virtual const cTextureElement* getTextureElement(int index);
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpCheatChars[i]; }
    virtual int getRewardStoreNum(const void* reward) { return ((const tCheatCharInfo*)reward)->mStoreNum; }
    virtual const char* getRewardName(const void* reward) { return ((const tCheatCharInfo*)reward)->mNameStringID; }
    virtual int getRewardCost(const void* reward) { return ((const tCheatCharInfo*)reward)->getCost(); }
};

inline cFEStateRewardGalleryCheatChars::cFEStateRewardGalleryCheatChars() {}

CHECK_OFFSET(cFEStateRewardGalleryCheatChars, mpDBCheatChars, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryCheatChars, mpCheatChars, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryCheatChars, 0xA98);
RETAIL_VTABLE_ALIAS("_vt$31cFEStateRewardGalleryCheatChars", "cFEStateRewardGalleryCheatChars_vtbl")

// The events that a trophy asks for (gMedalsInfo), by their number: how many, a character's medal in one, its name and
// the character's result there.
extern "C" int countPeakEvents(int peakNum, int trophyType);
extern "C" int getChallengeMedal(int profileIndex, int characterID, int peakNum, int trophyType, int challenge);
extern "C" void setChallengeName(cUIText* text, int peakNum, int trophyType, int challenge);
extern "C" void setChallengeStats(cUIText* text, int profileIndex, int characterID, int peakNum, int trophyType,
                                  int challenge);

#endif /* FE_FESTATEREWARDS_H */
