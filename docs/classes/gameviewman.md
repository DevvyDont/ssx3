# cGameViewMan (include/main/gameviewman.h): where the names and the layout come from

One instance, cGame::ViewMan. cGame::load allocates 0x38 bytes ("GameViewMan") for one view online and one a human
offline. No base class, no vtable.

**Sources.** *[O]* SSX On Tour's debug data: class cGameViewMan (0x60: four cameras and rectangles where retail has two),
members, methods and signatures. *[R]* retail's constructor and destructor. *[U]* how retail uses the field.

## Members

**cGameViewMan**

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `m_uiNumPlayers` | [O]; [R] ctor: the player count; [U] the ctor creates that many cameras, the destructor deletes them; updateViewState returns when it is 1 |
| 0x004 | `PlayerCamera` | [O] (On Tour [4]); [R] ctor: cCamera_cCamera(cMemMan_alloc(1200, "GameCamera"), i) for i < m_uiNumPlayers, else 0; [U] the destructor deletes them (slot 1); updateAll / snapAll / updateStreamFocus / isStreamReady index it; cGame_getGameView(i) |
| 0x00C | `m_GFState` | [O] eGFState; [R] ctor: 0; [U] updateViewState compares it with cGame::mCurrentStateID (0x214) and stores the new state |
| 0x010 | `m_uiNumView` | [O]; [R] ctor: 1; [U] updateViewState: 2 in states 3-5, else 1; the update loops run to it; the destructor zeroes it; cGame_getNumGameView, game.cpp, menu.cpp read it |
| 0x014 | `m_uiCurrentView` | [O]; [R] ctor: 0; [U] updateViewState zeroes it; cGame_getCurrentRenderViewNum, boardwakefx / angerfx / menu.cpp read it (the view being rendered) |
| 0x018 | `m_ViewRect` | [O] (On Tour [4]); [R] ctor: rect 0 = {0, 0, screen width, screen height} (X / Y stored as integer 0); [U] updateViewState splits it into two halves; avalanche.cpp reads m_ViewRect[m_uiCurrentView] |
