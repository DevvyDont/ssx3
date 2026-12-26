# The script engine and its lists, cameras and tables (include/scripter/, include/camera/script/): where the names and the layouts come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and constructors;
*[U]* how retail uses it.

Names, members and the functions' signatures are On Tour's, unless a comment says "name ours".

## cSSXScriptEngine

- Size 0xA50 *[R]*: allocated as "ScriptEngine". The constructor sets `mpScriptEngine`, the destructor clears it.
- Four vtables: `cSSXScriptEngine_vtbl` (at 0x2A8, over `cBXScriptEngine`'s and `cScriptDatabaseObject`'s) and one each
  for `cInSeqComm` (0x2AC), `cVidEngine` (0x518) and `cDataManager` (0x528). g++ 2.95 puts a base's vptr after the
  base's own data.
- Its own members start at 0x52C; On Tour's at 0x520, because retail's `cVidEngine` is 0x1C bytes and not 0x10. From
  there retail is On Tour + 0xC up to `mNumFramesNoSkip`. After it retail has 50 anchor tables (On Tour 60), 2 camera
  managers (On Tour 4) and a `cScriptObjEvent` of 0xFC bytes (On Tour 0xF8).
- *[P]* `GetActiveNIS` reads 0x548, retail's 0x550; `IsBankAvailable` reads the banks at 0x628, as retail.
- *[R]* `Load` allocates `mpSetupInfoHeap` ("SetupInfoHeap", 10 of 0x14), `mpNISLists` ("NISLists", 2 of 0xCC) and
  `mpIdleLists` ("IdleLists", 2 of 0xCC). The constructor zeroes the 50 anchor tables, clears the 10 banks and builds
  the two camera managers (0x120 each), `cScriptObjGS` (0x910), `cScriptObjEvent` (0x92C) and the animation (0xA28) and
  sound (0xA38) bank managers.
- `kPodiumCategories` (0x00481E90, name ours) is what `AppendEndEventSequence` copies to the stack.

## The files (scripter/ssxscriptdata.h)

- The master table, the filter table of each course and the anchor tables store offsets, which the loads turn into
  pointers in place: On Tour's unions.
- `eSSXEntityType` (names ours): the header getter each type goes to, and what the `IsMatchingEntity` functions take.
- `eSSXScriptSubject` (names ours): `GetSubjectRider` and `BuildCharacterBitRoleArray` map 0-2 to the request's main and
  supporting characters, 3-4 to the players, 5-9 to the computer riders and then the actors, 10-14 the other way
  round and 15-20 to the riders by index.

## tNISList and cCircularBuffer

- 0xCC bytes a list *[R]*. The buffer is 5 entries of 0x1C, then its two indices and a flag (On Tour's is a template).

## The script cameras

- `cScriptObjCamera` and the script algorithms' members are On Tour's; the frames and headers they read are in
  scripter/ssxscriptdata.h.

## What EA's code does that looks wrong

- `tNISList::ReadyList` starts its search from the entry after a removed one, not the one that took its place.
- `tNISList::SkipForward` takes 0 for "no video", though 0 is a video handle too.
- `tNISList::AddByVideoCategory` doesn't look whether the head of the list is a video.
- `GetScriptFromCategory` collects the scripts that fit in a list of 100 and doesn't check for more.
- `cScriptObjCameraManager::SetTransitionObject(0)` uses the old object without asking whether there is one.
