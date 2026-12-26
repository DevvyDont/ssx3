# The reward galleries (include/fe/festaterewards.h): where the names and the layout come from

cFEStateRewardGalleryBase: the reward gallery and store screens' shared state (a cFEState): a grid of reward icons
(up to 4 rows of 8 visible; On Tour 8 rows of 4) with a hilighter, page and cost texts and up/down arrows. Methods
in fe/festaterewards.

Subclasses add their reward lists from 0xA24: cFEStateRewardGalleryPosters, TradingCards, ConceptArts, Toys, Videos
and CheatChars (cFEReal creates them: cMemMan_alloc(2772, "cFEStateRewardGalleryPosters"), ...).

Size 0xA24 (the subclasses' first own field; On Tour 0xA24). Derives from cFEState (fe/festate.h); its own members
at their retail offsets. Member names are EA's, from SSX On Tour's PSP DWARF (cListNode, cUIState,
cFEStateRewardGalleryBase); every retail use falls where On Tour's order puts it (the cUIState part as in
fe/keyboardpopup.h: retail's bools are words, which keeps the same offsets there). Evidence tags:
- [O] On Tour's member order; [U] how retail code uses the field.

## tIconInfo's members

One reward icon's file name and ID (On Tour tIconInfo, 0xC).

- `mName[5]` (0x0): [O]
- `unk_5[0x3]` (0x5): padding
- `mID` (0x8): [O]

## cFEStateRewardGalleryBase's members

- `mLoadingState` (0x048): [O]
- `mRewardType` (0x04C): [O]
- `mCharID` (0x050): [O]
- `mMoney` (0x054): [O]
- `mMaxRewardRows` (0x058): [O]
- `mMaxRewardColumns` (0x05C): [O]
- `mNumRows` (0x060): [O]
- `mFirstVisibleRow` (0x064): [O]
- `mNumTotalRewards` (0x068): [O]; [U] each subclass sets it to its reward count
- `mNumUnlockedRewards` (0x06C): [O]
- `mHorizHilighterOffset` (0x070): [O]
- `mVertHilighterOffset` (0x074): [O]
- `mNumIcons` (0x078): [O]
- `mIcons[kMaxIcons]` (0x07C): [O]
- `mIconsFileIndex` (0x8EC): [O]
- `mStoreNum` (0x8F0): [O]; getStoreNum, isInStore
- `mpMenu` (0x8F4): [O]
- `mpHilighter` (0x8F8): [O]
- `mpSelected` (0x8FC): [O]
- `mpHelpText` (0x900): [O]
- `mpPageNumberText` (0x904): [O]
- `mpRewardNameText` (0x908): [O]
- `mpRewardCostText` (0x90C): [O]
- `mpAvailableCashText` (0x910): [O]
- `mpNumRewards` (0x914): [O]
- `mpTotalRewards` (0x918): [O]
- `mpArrowUp` (0x91C): [O]
- `mpArrowDown` (0x920): [O]

## cFEStateRewardGalleryPosters's members

cFEStateRewardGalleryPosters: size 0xAD4 (see above).

- `mpPosters[kMaxPosters]` (0xA28): [O]; [R] all 0; [U] allocRewards fills mNumTotalRewards entries (database + i *
  entry size), purgeRewards clears them, getReward returns one, getIconID reads its icon name

## cFEStateRewardGalleryTradingCards's members

cFEStateRewardGalleryTradingCards: size 0xBF8 (see above).

## cFEStateRewardGalleryConceptArts's members

cFEStateRewardGalleryConceptArts: size 0xBB8 (see above).

## cFEStateRewardGalleryVideos's members

cFEStateRewardGalleryVideos: size 0xA30 (see above).

- `mpVideos[kMaxVideos]` (0xA28): [O]; [R] all 0; [U] allocRewards fills mNumTotalRewards entries (database + i *
  entry size), purgeRewards clears them, getReward returns one, getIconID reads its icon name

## cFEStateRewardGalleryToys's members

cFEStateRewardGalleryToys: size 0xA98 (see above).

- `mpToys[kMaxToys]` (0xA28): [O]; [R] all 0; [U] allocRewards fills mNumTotalRewards entries (database + i * entry
  size), purgeRewards clears them, getReward returns one, getIconID reads its icon name

## cFEStateRewardGalleryCheatChars's members

cFEStateRewardGalleryCheatChars: size 0xA98 (see above).

## The six galleries

The six reward galleries: each is a cFEStateRewardGalleryBase (written out inline below, one
copy per gallery; keep them in step with the base above) plus a pointer to its reward database array and a list of
pointers to its rewards. EA's source is fe/festaterewards.cpp (builds/x/v2 file_hints for the base's methods); retail
code: each gallery's ctor, getIconsFileName, getIconID, allocRewards, purgeRewards (CheatChars: getTextureElement) in
fe/festaterewards (0x001D1128 ... 0x001D1A60), the engine-less ctor copy, destructor, getReward, getRewardCost,
getRewardStoreNum and getRewardName out of line in fe/all_in_one_festate (0x001DFAF0 ... 0x001DFFC8).  Sizes (each [R]
= [O]; On Tour's gallery classes have exactly retail's sizes):

- [R] cFECustom_getNextState (fe/fecustom) allocates each with cMemMan_alloc(size, "<class>") and runs
  <class>_<class>(mem, pEngine, userNum, inStore), which runs cFEStateRewardGalleryBase::cFEStateRewardGalleryBase
  (.., rewardType), stores the gallery's vtable, zeroes mNumTotalRewards (0x68) and the database pointer (0xA24) and
  clears the list from its last element down (the last element's offset is in brackets): Posters 2772 = 0xAD4 (0xAD0:
  43 entries), TradingCards 3064 = 0xBF8 (0xBF4: 116), ConceptArts 3000 = 0xBB8 (0xBB4: 100), Videos 2608 = 0xA30
  (0xA2C: 2), Toys 2712 = 0xA98 (0xA94: 28), CheatChars 2712 = 0xA98 (0xA94: 28).
- [O] On Tour: mpDB<Rewards> at 0xA24, mp<Rewards>[N] at 0xA28 with the same N. [U] allocRewards stores the database
  array (cBERewardInterface::getDB() + a per-type offset) at 0xA24 and fills mNumTotalRewards entries of the list
  (database + i * entry size); purgeRewards clears all three again; getIconID / getReward / getTextureElement index
  the list. getRewardCost / getRewardStoreNum / getRewardName take the reward, not a member. Vtables (46 slots each;
  own slots 1 dtor, 25 getIconsFileName, 26 getIconID (CheatChars: 27 getTextureElement), 28 allocRewards, 29
  purgeRewards, 34 getReward, 35 getRewardCost, 36 getRewardStoreNum, 37 getRewardName; the rest
  cFEStateRewardGalleryBase's / cUIState's).  `isInStore` and the two `is...Loaded` tests: On Tour's names; the bits
  of mLoadingState are named after what loadIcons, updateIconsLoad, loadRewards and updateRewardsLoad do with them.
