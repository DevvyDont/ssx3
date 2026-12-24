# ai/ridermetrix: tricks, points and the HUD's effects

The code: include/ai/ridermetrix.h, include/ai/hudfx.h, src/ai/ridermetrix.cpp. One cRiderMetrix belongs to each rider
(`cRider::mMetrix`, allocated by `cRider::addRiderMetrix` as "RiderMetrix", 460 bytes). It has no base class and no
virtual functions; the rider's controls and collisions tell it what happens through its `ev...` functions, and those return
the boost it is worth, which the caller passes to `cRider::flagEventBoostPowerUp`.

**Sources.** *On Tour*: the debug data of SSX On Tour (PSP) has cRiderMetrixState and cRiderMetrix with every member in
order, tTrickNameDef, tMonsterTrick, tHoldBonusDB, tRiderStats, cHUDFX, the enums eTrickNameGrab, eTrickNameHandplant,
eTrickNameMonster, eTrickNameUberGrind, eHUDFXID and eRiderMetrixCashSource, the functions' signatures and locals, and the
names of the tuning constants. *Retail*: the constructor, `linkToRider` and every use place the members; the values of
the constants and tables are retail's.

**Differences from On Tour.** Retail's bools are words. On Tour splits the class in two; here the members before `Rider`
(offset 0x1AC) are what On Tour calls cRiderMetrixState, and what a replay frame keeps.

| Retail | On Tour |
|---|---|
| cRiderMetrix 0x1CC bytes | 0x1F0 |
| tTrickNameDef 8 bytes: `takeoff` 3 bits, `orient` 2, `uberGrind` 3, `press` 4 | 12 bytes: 4, 3, 4, 5; `land` in the third word |
| gMonsterComboTable 24 entries | 48 |
| grab names: tweaks from 18, ubers from 34, 85 in all | two fewer grabs in each list |

**The words of a trick's name** are tables of strings, `gStrTrickName...`, one for each field of tTrickNameDef, in the order
`gGenTrickName` puts them together. EA's names, matched by the function that reads each table and by the words in it:
Rail, Railspin, Takeoff, Orient, Spin, Reps, Flip, Special, Postspin, UberGrind, Grab, Tolate, Handplant, Press, Land,
Monster. The values that index them are enums `eTrickName...`; On Tour has those for grabs, handplants, uber grinds and
monster tricks. The names in the others (`kTN_RAIL_*`, `kTN_TAKEOFF_*`, `kTN_ORIENT_*`, `kTN_FLIP_*`, `kTN_SPECIAL_*`,
`kTN_PRESS_*`, `kTN_LAND_*`) are ours, after the words.

| Name | Evidence |
|---|---|
| `eTrickNameGrab`'s `LISTHEAD`s | On Tour's names; retail's gStrTrickNameGrab has an empty string at each |
| `cHUDFX::isExpired`, `getAnimPercent` | On Tour's inline functions |
| `kGrabDB`'s points | read by cBEBAGTInterface::getGrabPoints; the table is in be/beintbagt |

**Compiler.** The file is built with `-fforce-addr` (configure.py), as the rest of EA's ai folder seems to have been: only
then do the methods of a member in the middle of an object (`HUDfx[i].getAnimPercent()`, `Lean.RateSlide(..)`) compile to
what retail has. Without it the compiler works out the member's address first.
