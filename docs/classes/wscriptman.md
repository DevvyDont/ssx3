# The world scripts' manager (include/wscript/wscriptman.h): where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and constructors;
*[U]* how retail uses it.

Names, members and the functions' signatures are On Tour's, unless a comment says "name ours".

- `cWScriptMan` is 0x498 bytes *[R]* (allocated as "WScriptMan"; On Tour 0x548), with its vptr last (0x494) and one slot,
  the destructor.
- Its base `cWScriptManState` (0x28C; On Tour 0x310) is what a replay frame holds, written as one block.
- Retail's differences from On Tour: a trick is 8 bytes (On Tour 0xC), so an event is 12 and the list 0x184 (0x204);
  there is no `LastMedalWon`; there are 50 global tables (60).
- `cCollectPool` is 0x10C, `cProcessList` one pointer. *[R]* The constructor's loop over the pools runs once.
- `eWScriptMissionCmd` (names ours): what `doMissionCmd` does for each value; 11 goes into the front end's queue and
  nothing there reads it.
- `eWScriptGateResult` (names ours): `CheckGateFunc` plays the gate's sound for 1.
- `eWScriptEventType` (names ours): the function each value goes to in `cWScriptProcess::dispatchProcessEvent` and
  `cWScriptTask::dispatchTaskEvent`.

## What EA's code does that looks wrong

- `cProcessList::unloadSection` deletes a section's processes at the front of the list and right behind the first other
  one, and leaves the latter's `Next` pointing at them.
- `cWScriptMan::collectInst` and `cCollectPool::collectInst` don't check the pool's 64 places.
- `tMissionMenuQueue::addEntry` doesn't check for a full queue, nor `tWScriptEventList::push` for more than 32 events.
