# cDebugFE and its screens (include/fe/debugfe.h): where the names and the layout come from

cDebugFE: the debug front end, the app module SSXApp runs instead of the real front end on debug boots: a debug menu
screen and a debug lobby screen (one active), the debug font, two textures and a heartbeat doodle. SSXApp keeps it
as cSSXApp::DebugFE (main/ssxapp.h, +0x80). EA's source: d:/ssx/code/source/fe/debugfe.cpp (preview assert
strings); retail code: cDebugFE::cDebugFE ... cDebugFE::render in fe/debugfe (0x0017F7B8 ... 0x0017FBF0) and the
out-of-line inlines getFont / getBoxTID / startlobby in fe/all_in_one_festate (0x001DC970 ... 0x001DC980).

Size 0x238: [R] cSSXApp::startFELoad: cMemMan_alloc(0x238, "FEModule") + cDebugFE::cDebugFE; the ctor's last store is
the heartbeat's HistoryIdx at 0x234. [O] On Tour's class is 0x234: one Screens slot (retail two), so every member
after Screens sits 4 bytes later in retail.
Base: cFadeScreen (main/fadescreen.h, 0xC: vptr, FadeTimer, IsEnding) : cAppModule (vptr only). The ctor runs
cFadeScreen::cFadeScreen and stores cDebugFE_vtbl (0x0046D900, 7 slots: 1 dtor, 2 load, 3 purge, 4 loseFocus,
5 gainFocus, 6 update, 7 render); the dtor stores cAppModule's vtable cAppModule_vtbl.

Real C++ classes (`#pragma interface`: no unit emits their vtables; the equates bind g++'s names to the retail
tables): cDebugFE : cFadeScreen with cAppModule's virtuals, and the screens cDebugMenuScreen / cDebugLobbyScreen :
cDebugScreen (virtual update / draw). Every field at its retail offset.
Evidence tags:

- [R] retail's constructor / destructor and the allocation size;
- [P] the July 2003 preview's inline accessors getFont / getBoxTID (lw 0x24 / 0x2C there; tools/layout_xlate.py
  measures preview -> retail -0xC for 0x18 ... 0x2C from the paired load/update/render/startlobby);
- [U] how retail code uses the field (the C bodies in src/fe/debugfe.cpp and src/main/all_in_one_main.cpp, the asm);
- [O] SSX On Tour's DWARF (class cDebugFE, cFadeScreen, cHeartBeat): names, types and order.
