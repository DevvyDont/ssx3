# cPlayer (include/ai/player.h): where the names come from

`cAI::InitPlayers` allocates 0x1950 bytes tagged "Player" for each human; cMissionRider ("MissionRider", the same
size) derives from it and adds nothing. Retail's code: src/ai/player.cpp (from 0x125C70; four functions of cRider
stand before it in the file) and three functions at the end of src/ai/all_in_one_ai_end.cpp. EA's file: ai/player.cpp
(asserts).

**Layout.** cRiderHandler 0x000, cPlayer's own members 0xDF0, the virtual base cRider 0xE10. `Input`, `Pad` and
`ReplayCache` are On Tour's names, placed by the July 2003 preview's `getInput` and `setInput` (0x40 lower) and by
retail's constructor. `mVibrationBump` and `mVibrationRumble` are ours: `vibrationBump` and `vibrationRumble` (names
from the preview) write them.

**The inputs.** `eInputStates` (input/input.h) is On Tour's enum. `getControlCmd` reads 45 inputs of retail's into
command fields, and each one's number is that of On Tour's input of the same name (17 JumpPressed, 25 Handplant, 46
ResetPath ...).
