# cBERewardInterface (include/be/beintreward.h): where the names and the layout come from

cBERewardInterface: the back end's rewards interface (trophies, medals, unlockables, songs). One instance, created
on demand by cBERewardInterface_getThis (`cMemMan_alloc(0x18, "BERewardInt", 0, 0)`) into
cBERewardInterface_instance; the rest of the game reaches it as cBE_getInterface(cBE_getBE(), 13). EA's source was
d:/ssx/code/source/be/beintreward.cpp (preview build assert path).

A FLAT layout, like main/game.h: every field at its retail offset, no C++ inheritance yet. What the real class
looked like: `class cBERewardInterface : cBEInterface` (On Tour). cBEInterface is the base of every BE interface
(BEBoltInt, cBENewPlayerInterface, ...): three bools, then the vptr. With PS2 bools being 4 bytes that is
0x0/0x4/0x8 + vptr at 0xC = 0x10, which is the whole object in the July 2003 preview (getThis allocates 0x10 there)
and the size of the other BE interfaces in retail. Retail adds the last-event pair at 0x10; On Tour has the same two
members first in the class (at 0x8 after its 8-byte base), followed by the mEventUnlockables / mEventAccomplishments
arrays that retail does not have (On Tour size 0x298). cBERewardInterface overrides no virtual: its getThis stores
the same vtable (cBEInterface_vtbl) as BEBoltInt's (cBEBoltInterface::getThis), whose slots are cBEInterface's own.

Evidence tags:
- [R] retail's own constructor (the inlined body in cBERewardInterface_getThis) and allocation tag;
- [U] how retail code uses the field;
- [O] SSX On Tour's DWARF (class cBEInterface / cBERewardInterface), member order and names. Methods use `self` only
  as a handle (they read the BE library globals), so the fields are reached mostly through
  cBERewardInterface_instance or the cBE_getInterface(.., 13) pointer.

## cBERewardInterface's members

- `mLastEventCashReward` (0x010): [O] (On Tour 0x008, first own member); [U]
  cBERewardInterface::calculateUserTrackMedalRewards stores the cash from cBEEconInterface::getCashReward (halved
  when the medal isn't better); clearUserAwards zeroes it;
  cOVStateManager_gotoOverlay/cOVStateManager_gotoNextOverlay test it != 0
- `mLastEventMedal` (0x014): [O] eBEMedalID (On Tour 0x00C); [U] cBERewardInterface::calculateUserTrackMedalRewards
  stores the event's medal; clearUserAwards sets -1 (no medal, as in isBetterMedal); compared with 0..3 by
  cOVState_RACE_FINISHOV::onCreateScreen/cOVState_BASSSP_QUAL_FINISHOV::onCreateScreen, ==0 by
  cSSXAudio::SpeakPAResult, read by cOVState_REWARDS::checkRewardList

## The enums and the constants

- `eBEMedalID`: On Tour has kMEDAL_NONE -1, kMEDAL_GOLD 0, kMEDAL_SILVER 1, kMEDAL_BRONZE 2. Retail ranks a platinum
  medal first (name ours), so the others are one higher: cOVState_RACE_FINISHOV::onCreateScreen and
  cOVState_BASSSP_QUAL_FINISHOV::onCreateScreen show "platinum", "gold", "silver" and "bronze" for 0 .. 3, and
  clearUserAwards stores kMEDAL_NONE.
- `eBETrophyID`: On Tour's names and values. cFEStateTrophyRoom::onWidgetCreate titles them kT_TITLERaceTrophy,
  kT_TITLEFSTrophy, kT_TITLEExploreTrophy and kT_TITLEEarningsTrophy.
- `kMEDALSINFO_END` (name ours): calculateUserTrackMedalRewards stops at it, isPeakConquered and isTrophyOwned at any
  negative event.
- `eBEAwardCategory` (names ours; On Tour's parameter is int awardCategory): awardUser gives 0 once the mountain is
  conquered and 1 once it is completed, 2 + peak for a completed peak; getAwardTrophyCategory maps a peak's trophy to
  5 + 3 * trophy + peak; calculateUserTrackMedalRewards maps a medal at a peak to 17 + peak (events 0 .. 3), 20 + peak
  (rival time), 23 + peak (rival points), 26 + peak (time challenges) and 29 + peak (points challenges).
- `kFirstCheatChar`: isCheatCharOwned and buyCheatChar take it off the id to find the bit; the ids below are the ten
  riders' (kCHAR_NUM).
- `tBEBoltDef::kFlag_Peak1Prize` .. `kFlag_ChallengePrize` (names ours): what getRandomUnownedPeakBolt (from the award
  categories 17 .. 19) and getRandomUnownedAwardBolt (20 .. 31) draw from.
- `cBECharProfileDB::bPeak1TimeRCLocked` and its kind are On Tour's names: RC the rival's challenge, TC and FC the
  peak's time and freestyle (points) challenge.

## Likely bugs in retail

- awardUserCollectible and awardUserBigChallenge give the exploration trophy only when it was owned *before* the count
  moved; awardUserCash1 asks for the opposite. awardUser gives every trophy that is due whenever it gives any award,
  so the prizes come later, not never.
- calculateUserTrackMedalRewards leaves the award category at -1 for a free ride or a mission.
- Nothing calls isSongInPlayList; it stands where On Tour has isSongOwned, but reads the playlist.
