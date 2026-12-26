#ifndef FE_FESTATEREWARDS_H
#define FE_FESTATEREWARDS_H
#pragma interface

// cFEStateRewardGalleryBase: the reward gallery and store screens' shared state (a cFEState): a grid of reward icons
    // (up to 4 rows of 8 visible; On Tour 8 rows of 4) with a hilighter, page and cost texts and up/down arrows.
    // Methods in fe/festaterewards.

// Subclasses add their reward lists from 0xA24: cFEStateRewardGalleryPosters, TradingCards, ConceptArts, Toys,
// Videos and CheatChars (cFEReal creates them: cMemMan_alloc(2772, "cFEStateRewardGalleryPosters"), ...).
//
// Size 0xA24 (the subclasses' first own field; On Tour 0xA24). Derives from cFEState (fe/festate.h); its own members at
// their retail offsets. Member names are EA's, from SSX On Tour's PSP DWARF (cListNode, cUIState,
// cFEStateRewardGalleryBase); every retail use falls where On Tour's order puts it (the cUIState part as in
// fe/keyboardpopup.h: retail's bools are words, which keeps the same offsets there). Evidence tags:
//   [O] On Tour's member order; [U] how retail code uses the field.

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

struct cListNode;
struct cUIEngine;
struct cUIState;
struct cUIScreen;
struct cUIThing;
struct cUIIcon;
struct cUIText;

// One reward icon's file name and ID (On Tour tIconInfo, 0xC).
struct tIconInfo {
    char mName[5];                  // 0x0 [O]
    char unk_5[0x3];                // 0x5 padding
    int mID;                        // 0x8 [O]
};

struct SHAPEFILE;

struct cFEStateRewardGalleryBase : public cFEState {
    enum { kNumRows = 4, kNumColumns = 8, kMaxIcons = 180 };       // (names ours)
    // mLoadingState's bits (names ours).
    enum { kRewardsLoading = 1, kRewardsLoaded = 2, kIconsLoading = 4, kIconsLoaded = 8 };

    // cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [U] the subclasses' constructors install their vtables
    // cFEStateRewardGalleryBase's notes on cUIState's fields:
    //   mpEngine: [U] the state stack and screens
    //   mpScreen: [U] the gallery screen
    //   mUserNum: [U] the controlling player
    // --- cFEStateRewardGalleryBase
    // inline: the six galleries' destructors inline it (retail's out-of-line copy
    // cFEStateRewardGalleryBase::~cFEStateRewardGalleryBase stays a C function). The qualified call is the base's own
    // purgeRewards, the one a destructor runs.
    virtual ~cFEStateRewardGalleryBase()
    {
        cFEStateRewardGalleryBase::purgeRewards();
        purgeIcons();
    }
    // cFEStateRewardGalleryBase's own slots ([R] cFEStateRewardGalleryBase_vtbl; types and order [O] On Tour's class,
    // whose extra getIconID(const char*) is retail's non-virtual cFEStateRewardGalleryBase_getIconID):
    virtual const char* getIconsFileName() { return 0; }   // 25
    virtual int getIconID(int) { return -0x1; }   // 26
    virtual const cTextureElement* getTextureElement(int) { return 0; }                    // 27
    virtual void allocRewards() {}                                                    // 28
    virtual void purgeRewards() {}                                                    // 29
    virtual void buyReward(int rIndex);                                             // 30
    virtual void showReward(int rIndex);                                            // 31
    virtual void showBuyPopup(int rIndex);                                          // 32
    virtual void updateHelpText(int rIndex);                                        // 33
    virtual const void* getReward(int) { return 0; }                                       // 34
    virtual int getRewardCost(const void*) { return 0; }                                 // 35
    virtual int getRewardStoreNum(const void*) { return 0; }                             // 36
    virtual const char* getRewardName(const void*) { return 0; }                         // 37
    virtual bool isRewardOwned(int rIndex);                                         // 38
    virtual void updateRow(int rowNum);                                             // 39
    virtual void updateList();                                                      // 40
    virtual void updatePageNumber();                                                // 41
    virtual void updateRewardInfo();                                                // 42
    virtual void updateAvailableCash();                                             // 43
    virtual void updateCounter();                                                   // 44
    virtual void updateHighlither();                                                // 45
    virtual void updateArrows();                                                    // 46
    int mLoadingState;              // 0x048 [O]
    int mRewardType;                // 0x04C [O]
    int mCharID;                    // 0x050 [O]
    int mMoney;                     // 0x054 [O]
    int mMaxRewardRows;             // 0x058 [O]
    int mMaxRewardColumns;          // 0x05C [O]
    int mNumRows;                   // 0x060 [O]
    int mFirstVisibleRow;           // 0x064 [O]
    int mNumTotalRewards;           // 0x068 [O]; [U] each subclass sets it to its reward count
    int mNumUnlockedRewards;        // 0x06C [O]
    float mHorizHilighterOffset;    // 0x070 [O]
    float mVertHilighterOffset;     // 0x074 [O]
    int mNumIcons;                  // 0x078 [O]
    tIconInfo mIcons[kMaxIcons];          // 0x07C [O]
    int mIconsFileIndex;            // 0x8EC [O]
    int mStoreNum;                  // 0x8F0 [O]; getStoreNum, isInStore
    cUIThing* mpMenu;               // 0x8F4 [O]
    cUIThing* mpHilighter;          // 0x8F8 [O]
    cUIIcon* mpSelected;            // 0x8FC [O]
    cUIText* mpHelpText;            // 0x900 [O]
    cUIText* mpPageNumberText;      // 0x904 [O]
    cUIText* mpRewardNameText;      // 0x908 [O]
    cUIText* mpRewardCostText;      // 0x90C [O]
    cUIText* mpAvailableCashText;   // 0x910 [O]
    cUIText* mpNumRewards;          // 0x914 [O]
    cUIText* mpTotalRewards;        // 0x918 [O]
    cUIIcon* mpArrowUp;             // 0x91C [O]
    cUIIcon* mpArrowDown;           // 0x920 [O]
    // 0x924 [O] ([8][4] in On Tour); [U] retail indexes [row][col] with a 0x20 row stride
    cUIIcon* mpIcons[kNumRows][kNumColumns];
    //       (cFEStateRewardGalleryBase::updateRow: sll row, 5; onWidgetCreate fills [row][col])

    // 0x9A4 [O] ([8][4] in On Tour); [U] [row][col], 0x20 row stride (as mpIcons)
    cUIThing* mpIconBacks[kNumRows][kNumColumns];

    // Methods bound to their retail symbols by asm labels.
    cFEStateRewardGalleryBase() : cFEState(0) {}
    cFEStateRewardGalleryBase(cUIEngine* pEngine, signed char userNum, int inStore, int rewardType);
    int getIconID(const char* name) __asm__("cFEStateRewardGalleryBase_getIconID");
    int getStoreNum() const { return (mStoreNum); }
    unsigned int isInStore() const { return (unsigned int) ~(mStoreNum) >> 0x1F; }
    int isIconsLoaded() { return (mLoadingState >> 3) & 1; }
    int isRewardsLoaded() { return (mLoadingState >> 1) & 1; }
    void setHelpText(const char* id) { mpHelpText->setUnicodeStringByID(GetHashValue32(id)); }  // (name ours; inlined)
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


// ---------------------------------------------------------------------------------------------------------------------
// The six reward galleries: each is a cFEStateRewardGalleryBase (written out inline below, one copy per gallery; keep
// them in step with the base above) plus a pointer to its reward database array and a list of pointers to its
// rewards. EA's source is fe/festaterewards.cpp (builds/x/v2 file_hints for the base's methods); retail code: each
// gallery's ctor, getIconsFileName, getIconID, allocRewards, purgeRewards (CheatChars: getTextureElement) in
// fe/festaterewards (0x001D1128 ... 0x001D1A60), the engine-less ctor copy, destructor, getReward, getRewardCost,
// getRewardStoreNum and getRewardName out of line in fe/all_in_one_festate (0x001DFAF0 ... 0x001DFFC8).
//
// Sizes (each [R] = [O]; On Tour's gallery classes have exactly retail's sizes):
//   [R] cFECustom_getNextState (fe/fecustom) allocates each with cMemMan_alloc(size, "<class>") and runs
//       <class>_<class>(mem, pEngine, userNum, inStore), which runs
//       cFEStateRewardGalleryBase::cFEStateRewardGalleryBase (.., rewardType), stores the gallery's vtable, zeroes
//       mNumTotalRewards (0x68) and the database pointer (0xA24) and clears the list from its last element down (the
//       last element's offset is in brackets): Posters 2772 = 0xAD4 (0xAD0: 43 entries), TradingCards 3064 = 0xBF8
//       (0xBF4: 116), ConceptArts 3000 = 0xBB8 (0xBB4: 100), Videos 2608 = 0xA30 (0xA2C: 2), Toys 2712 = 0xA98 (0xA94:
//       28), CheatChars 2712 = 0xA98 (0xA94: 28).
//   [O] On Tour: mpDB<Rewards> at 0xA24, mp<Rewards>[N] at 0xA28 with the same N.
// [U] allocRewards stores the database array (cBERewardInterface::getDB() + a per-type offset) at 0xA24 and fills
// mNumTotalRewards entries of the list (database + i * entry size); purgeRewards clears all three again; getIconID /
// getReward / getTextureElement index the list. getRewardCost / getRewardStoreNum / getRewardName take the reward, not
// a member. Vtables (46 slots each; own slots 1 dtor, 25 getIconsFileName, 26 getIconID (CheatChars: 27
// getTextureElement), 28 allocRewards, 29 purgeRewards, 34 getReward, 35 getRewardCost, 36 getRewardStoreNum, 37
// getRewardName; the rest cFEStateRewardGalleryBase's / cUIState's).

struct tPosterInfo;
struct tTradingCardInfo;
struct tConceptArtInfo;
struct tVideoInfo;
struct tToyInfo;
struct tCheatCharInfo;

// cFEStateRewardGalleryPosters: size 0xAD4 (see above).
struct cFEStateRewardGalleryPosters : public cFEStateRewardGalleryBase {
    enum { kMaxPosters = 43 };     // (name ours)

    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateRewardGalleryPosters_vtbl (0x0046A248), stored by both ctors and the dtor
    // cFEStateRewardGalleryPosters's notes on cUIState's fields:
    //   mpEngine: [U] the state stack and screens
    //   mpScreen: [U] the gallery screen
    //   mUserNum: [U] the controlling player
    // cFEStateRewardGalleryBase (fe/festaterewards.h, 0xA24)
    // --- cFEStateRewardGalleryPosters
    // 0xA24 [O]; [R] 0; [U] allocRewards stores the database array, purgeRewards clears it
    const tPosterInfo* mpDBPosters;
    const tPosterInfo* mpPosters[kMaxPosters];// 0xA28 [O]; [R] all 0; [U] allocRewards fills mNumTotalRewards entries
                                    //       (database + i * entry size), purgeRewards clears them, getReward
                                    //       returns one, getIconID reads its icon name

    cFEStateRewardGalleryPosters(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryPosters() RETAIL_CTOR_NAME("cFEStateRewardGalleryPosters1__28cFEStateRewardGalleryPosters");
    virtual ~cFEStateRewardGalleryPosters() {}
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpPosters[i]; }
    virtual int getRewardStoreNum(const void* other)
    {
        tPosterInfo* poster = (tPosterInfo*)other;
        return poster->mStoreNum;
    }
    virtual const char* getRewardName(const void* other)
    {
        tPosterInfo* poster = (tPosterInfo*)other;
        return poster->mNameStringID;
    }
    virtual const char* getIconsFileName();
    virtual int getIconID(int index);
    virtual int getRewardCost(const void* pReward)
    {
        const tPosterInfo* reward = (const tPosterInfo*)pReward;
        int value = reward->mCost;
        if (value > 0) value = value * 10;
        return value;
    }
};

inline cFEStateRewardGalleryPosters::cFEStateRewardGalleryPosters() {}

CHECK_OFFSET(cFEStateRewardGalleryPosters, mpDBPosters, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryPosters, mpPosters, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryPosters, 0xAD4);
RETAIL_VTABLE_ALIAS("_vt$28cFEStateRewardGalleryPosters", "cFEStateRewardGalleryPosters_vtbl")

// cFEStateRewardGalleryTradingCards: size 0xBF8 (see above).
struct cFEStateRewardGalleryTradingCards : public cFEStateRewardGalleryBase {
    enum { kMaxTradingCards = 116 };     // (name ours)

    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateRewardGalleryTradingCards_vtbl (0x0046A0C8), stored by both ctors and the dtor
    // cFEStateRewardGalleryTradingCards's notes on cUIState's fields:
    //   mpEngine: [U] the state stack and screens
    //   mpScreen: [U] the gallery screen
    //   mUserNum: [U] the controlling player
    // cFEStateRewardGalleryBase (fe/festaterewards.h, 0xA24)
    // --- cFEStateRewardGalleryTradingCards
    // 0xA24 [O]; [R] 0; [U] allocRewards stores the database array, purgeRewards clears it
    const tTradingCardInfo* mpDBTradingCards;
    // 0xA28 [O]; [R] all 0; [U] allocRewards fills mNumTotalRewards entries
    const tTradingCardInfo* mpTradingCards[kMaxTradingCards];
                                    //       (database + i * entry size), purgeRewards clears them, getReward
                                    //       returns one, getIconID reads its icon name

    cFEStateRewardGalleryTradingCards(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryTradingCards() RETAIL_CTOR_NAME("cFEStateRewardGalleryTradingCards1__33cFEStateRewardGalleryTradingCards");

    virtual ~cFEStateRewardGalleryTradingCards() {}
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpTradingCards[i]; }
    virtual int getRewardStoreNum(const void* other)
    {
        tTradingCardInfo* card = (tTradingCardInfo*)other;
        return card->mStoreNum;
    }
    virtual const char* getRewardName(const void* other)
    {
        tTradingCardInfo* card = (tTradingCardInfo*)other;
        return card->mNameStringID;
    }
    virtual const char* getIconsFileName();
    virtual int getIconID(int index);
    virtual int getRewardCost(const void* pReward)
    {
        const tTradingCardInfo* reward = (const tTradingCardInfo*)pReward;
        int value = reward->mCost;
        if (value > 0) value = value * 10;
        return value;
    }
};

inline cFEStateRewardGalleryTradingCards::cFEStateRewardGalleryTradingCards() {}

CHECK_OFFSET(cFEStateRewardGalleryTradingCards, mpDBTradingCards, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryTradingCards, mpTradingCards, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryTradingCards, 0xBF8);
// g++'s name for the retail vtable
RETAIL_VTABLE_ALIAS("_vt$33cFEStateRewardGalleryTradingCards", "cFEStateRewardGalleryTradingCards_vtbl")

// cFEStateRewardGalleryConceptArts: size 0xBB8 (see above).
struct cFEStateRewardGalleryConceptArts : public cFEStateRewardGalleryBase {
    enum { kMaxConceptArts = 100 };     // (name ours)

    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateRewardGalleryConceptArts_vtbl (0x00469F48), stored by both ctors and the dtor
    // cFEStateRewardGalleryConceptArts's notes on cUIState's fields:
    //   mpEngine: [U] the state stack and screens
    //   mpScreen: [U] the gallery screen
    //   mUserNum: [U] the controlling player
    // cFEStateRewardGalleryBase (fe/festaterewards.h, 0xA24)
    // --- cFEStateRewardGalleryConceptArts
    // 0xA24 [O]; [R] 0; [U] allocRewards stores the database array, purgeRewards clears it
    const tConceptArtInfo* mpDBConceptArts;
    // 0xA28 [O]; [R] all 0; [U] allocRewards fills mNumTotalRewards entries
    const tConceptArtInfo* mpConceptArts[kMaxConceptArts];
                                    //       (database + i * entry size), purgeRewards clears them, getReward
                                    //       returns one, getIconID reads its icon name

    cFEStateRewardGalleryConceptArts(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryConceptArts() RETAIL_CTOR_NAME("cFEStateRewardGalleryConceptArts1__32cFEStateRewardGalleryConceptArts");

    virtual ~cFEStateRewardGalleryConceptArts() {}
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpConceptArts[i]; }
    virtual int getRewardStoreNum(const void* other)
    {
        tConceptArtInfo* art = (tConceptArtInfo*)other;
        return art->mStoreNum;
    }
    virtual const char* getRewardName(const void* other)
    {
        tConceptArtInfo* art = (tConceptArtInfo*)other;
        return art->mNameStringID;
    }
    virtual const char* getIconsFileName();
    virtual int getIconID(int index);
    virtual int getRewardCost(const void* pReward)
    {
        const tConceptArtInfo* reward = (const tConceptArtInfo*)pReward;
        int value = reward->mCost;
        if (value > 0) value = value * 10;
        return value;
    }
};

inline cFEStateRewardGalleryConceptArts::cFEStateRewardGalleryConceptArts() {}

CHECK_OFFSET(cFEStateRewardGalleryConceptArts, mpDBConceptArts, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryConceptArts, mpConceptArts, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryConceptArts, 0xBB8);
// g++'s name for the retail vtable
RETAIL_VTABLE_ALIAS("_vt$32cFEStateRewardGalleryConceptArts", "cFEStateRewardGalleryConceptArts_vtbl")

// cFEStateRewardGalleryVideos: size 0xA30 (see above).
struct cFEStateRewardGalleryVideos : public cFEStateRewardGalleryBase {
    enum { kMaxVideos = 2 };     // (name ours)

    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateRewardGalleryVideos_vtbl (0x00469DC8), stored by both ctors and the dtor
    // cFEStateRewardGalleryVideos's notes on cUIState's fields:
    //   mpEngine: [U] the state stack and screens
    //   mpScreen: [U] the gallery screen
    //   mUserNum: [U] the controlling player
    // cFEStateRewardGalleryBase (fe/festaterewards.h, 0xA24)
    // --- cFEStateRewardGalleryVideos
    // 0xA24 [O]; [R] 0; [U] allocRewards stores the database array, purgeRewards clears it
    const tVideoInfo* mpDBVideos;
    const tVideoInfo* mpVideos[kMaxVideos];  // 0xA28 [O]; [R] all 0; [U] allocRewards fills mNumTotalRewards entries
                                    //       (database + i * entry size), purgeRewards clears them, getReward
                                    //       returns one, getIconID reads its icon name

    cFEStateRewardGalleryVideos(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryVideos() RETAIL_CTOR_NAME("cFEStateRewardGalleryVideos1__27cFEStateRewardGalleryVideos");
    virtual ~cFEStateRewardGalleryVideos() {}
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpVideos[i]; }
    virtual int getRewardStoreNum(const void* other)
    {
        tVideoInfo* video = (tVideoInfo*)other;
        return video->mStoreNum;
    }
    virtual const char* getRewardName(const void* other)
    {
        tVideoInfo* video = (tVideoInfo*)other;
        return video->mNameStringID;
    }
    virtual const char* getIconsFileName();
    virtual int getIconID(int index);
    virtual int getRewardCost(const void* pReward)
    {
        const tVideoInfo* reward = (const tVideoInfo*)pReward;
        int value = reward->mCost;
        if (value > 0) value = value * 10;
        return value;
    }
};

inline cFEStateRewardGalleryVideos::cFEStateRewardGalleryVideos() {}

CHECK_OFFSET(cFEStateRewardGalleryVideos, mpDBVideos, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryVideos, mpVideos, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryVideos, 0xA30);
RETAIL_VTABLE_ALIAS("_vt$27cFEStateRewardGalleryVideos", "cFEStateRewardGalleryVideos_vtbl")

// cFEStateRewardGalleryToys: size 0xA98 (see above).
struct cFEStateRewardGalleryToys : public cFEStateRewardGalleryBase {
    enum { kMaxToys = 28 };     // (name ours)

    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateRewardGalleryToys_vtbl (0x00469C48), stored by both ctors and the dtor
    // cFEStateRewardGalleryToys's notes on cUIState's fields:
    //   mpEngine: [U] the state stack and screens
    //   mpScreen: [U] the gallery screen
    //   mUserNum: [U] the controlling player
    // cFEStateRewardGalleryBase (fe/festaterewards.h, 0xA24)
    // --- cFEStateRewardGalleryToys
    // 0xA24 [O]; [R] 0; [U] allocRewards stores the database array, purgeRewards clears it
    const tToyInfo* mpDBToys;
    const tToyInfo* mpToys[kMaxToys];     // 0xA28 [O]; [R] all 0; [U] allocRewards fills mNumTotalRewards entries
                                    //       (database + i * entry size), purgeRewards clears them, getReward
                                    //       returns one, getIconID reads its icon name

    cFEStateRewardGalleryToys(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryToys() RETAIL_CTOR_NAME("cFEStateRewardGalleryToys1__25cFEStateRewardGalleryToys");
    virtual ~cFEStateRewardGalleryToys() {}
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpToys[i]; }
    virtual int getRewardStoreNum(const void* other)
    {
        tToyInfo* toy = (tToyInfo*)other;
        return toy->mStoreNum;
    }
    virtual const char* getRewardName(const void* other)
    {
        tToyInfo* toy = (tToyInfo*)other;
        return toy->mNameStringID;
    }
    virtual const char* getIconsFileName();
    virtual int getIconID(int index);
    virtual int getRewardCost(const void* pReward)
    {
        const tToyInfo* reward = (const tToyInfo*)pReward;
        int value = reward->mCost;
        if (value > 0) value = value * 10;
        return value;
    }
};

inline cFEStateRewardGalleryToys::cFEStateRewardGalleryToys() {}

CHECK_OFFSET(cFEStateRewardGalleryToys, mpDBToys, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryToys, mpToys, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryToys, 0xA98);
RETAIL_VTABLE_ALIAS("_vt$25cFEStateRewardGalleryToys", "cFEStateRewardGalleryToys_vtbl")

// cFEStateRewardGalleryCheatChars: size 0xA98 (see above).
struct cFEStateRewardGalleryCheatChars : public cFEStateRewardGalleryBase {
    enum { kMaxCheatChars = 28 };     // (name ours)

    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateRewardGalleryCheatChars_vtbl (0x00469AC8), stored by both ctors and the dtor
    // cFEStateRewardGalleryCheatChars's notes on cUIState's fields:
    //   mpEngine: [U] the state stack and screens
    //   mpScreen: [U] the gallery screen
    //   mUserNum: [U] the controlling player
    // cFEStateRewardGalleryBase (fe/festaterewards.h, 0xA24)
    // --- cFEStateRewardGalleryCheatChars
    // 0xA24 [O]; [R] 0; [U] allocRewards stores the database array, purgeRewards clears it
    const tCheatCharInfo* mpDBCheatChars;
    // 0xA28 [O]; [R] all 0; [U] allocRewards fills mNumTotalRewards entries
    const tCheatCharInfo* mpCheatChars[kMaxCheatChars];
                                    //       (database + i * entry size), purgeRewards clears them, getReward
                                    //       returns one; getTextureElement looks up its texture

    cFEStateRewardGalleryCheatChars(cUIEngine* pEngine, signed char userNum, int inStore);
    cFEStateRewardGalleryCheatChars() RETAIL_CTOR_NAME("cFEStateRewardGalleryCheatChars1__31cFEStateRewardGalleryCheatChars");

    virtual ~cFEStateRewardGalleryCheatChars() {}
    virtual const cTextureElement* getTextureElement(int index);
    virtual void allocRewards();
    virtual void purgeRewards();
    virtual const void* getReward(int i) { return mpCheatChars[i]; }
    virtual int getRewardStoreNum(const void* other)
    {
        tCheatCharInfo* cheatChar = (tCheatCharInfo*)other;
        return cheatChar->mStoreNum;
    }
    virtual const char* getRewardName(const void* other)
    {
        tCheatCharInfo* cheatChar = (tCheatCharInfo*)other;
        return cheatChar->mNameStringID;
    }
    virtual int getRewardCost(const void* pReward)
    {
        const tCheatCharInfo* reward = (const tCheatCharInfo*)pReward;
        int value = reward->mCost;
        if (value > 0) value = value * 10;
        return value;
    }
};

inline cFEStateRewardGalleryCheatChars::cFEStateRewardGalleryCheatChars() {}

CHECK_OFFSET(cFEStateRewardGalleryCheatChars, mpDBCheatChars, 0xA24);
CHECK_OFFSET(cFEStateRewardGalleryCheatChars, mpCheatChars, 0xA28);
CHECK_SIZE(cFEStateRewardGalleryCheatChars, 0xA98);
// g++'s name for the retail vtable
RETAIL_VTABLE_ALIAS("_vt$31cFEStateRewardGalleryCheatChars", "cFEStateRewardGalleryCheatChars_vtbl")

extern void* cFEStateRewardGalleryBase_vtbl[];
extern void* cFEStateRewardGalleryCheatChars_vtbl[];
extern void* cFEStateRewardGalleryConceptArts_vtbl[];
extern void* cFEStateRewardGalleryPosters_vtbl[];
extern void* cFEStateRewardGalleryToys_vtbl[];
extern void* cFEStateRewardGalleryTradingCards_vtbl[];
extern void* cFEStateRewardGalleryVideos_vtbl[];

extern "C" int countPeakEvents(int peakNum, int trophyType);
extern "C" int getChallengeMedal(int profileIndex, int characterID, int peakNum, int trophyType, int challenge);
extern "C" void setChallengeName(cUIText* text, int peakNum, int trophyType, int challenge);
extern "C" void setChallengeStats(cUIText* text, int profileIndex, int characterID, int peakNum, int trophyType,
                                  int challenge);

#endif /* FE_FESTATEREWARDS_H */
