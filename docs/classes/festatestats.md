# cFEStateStats (include/fe/festatestats.h): where the names and the layout come from

cFEStateStats: the online high-score / stats screen ("249Stats": overall, race and freestyle rankings per event and
course, ten result rows). A cFEStateNet (fe/festatenet.h, 0x6D0). EA's name from the preview's linkonce sections
(_$_13cFEStateStats, onMenuGainFocus__13cFEStateStatsP8cUIGroup). EA's source file is not known: no preview assert
falls in its methods (link order puts it after cFEStateOnlineMainMenu, whose cFEStateOnlineMainMenu::onWidgetCreate
asserts in festatenetmainmenu.cpp), so the header is named after the class.

Size 0x6F0: cMemMan_alloc(0x6F0, "cFEStateStats") + cFEStateStats::cFEStateStats(mem, pEngine)
(cFEStateOnlineMainMenu::onWidgetEvent); the constructor stores up to 0x6EC. Constructors
cFEStateStats::cFEStateStats and cFEStateStats::cFEStateStats (the default one), destructor
cFEStateStats__cFEStateStats (fe/all_in_one_festate; the preview's _$_13cFEStateStats). Retail vtable
cFEStateStats_vtbl (32 slots: 1 dtor, 4 onCreateScreen cFEStateStats::onCreateScreen, 7 onGainTransition
cFEStateStats::onGainTransition, 9 onInputAlways cFEStateStats::onInputAlways, 12 onUpdate cFEStateStats::onUpdate,
13 cFEStateStats::onMenuGainFocus, 18 onWidgetCreate cFEStateStats::onWidgetCreate, 19 onWidgetEvent
cFEStateStats::onWidgetEvent, 20 onWidgetMenu cFEStateStats::onWidgetMenu, 25 cFEStateStats::fillHelpPopup (help),
31 cFEStateStats::onNetEvent (net event 0xE1), 32 cFEStateStats::publishPresence). Methods: fe/festatestats
0x1C2D18-0x1C4F58. tools/layout_xlate.py: preview 0xC4 = retail 0x6E4 (+0x620).

Derives from cFEStateNet (fe/festatenet.h); its own members at their retail offsets. No On Tour DWARF and no preview
accessors exist for this class, so the own fields are named from their retail use. Evidence tags:
- [R] retail's constructors cFEStateStats::cFEStateStats / cFEStateStats::cFEStateStats and destructor
  cFEStateStats__cFEStateStats (and cFEStateNet's);
- [P] the July 2003 preview (see fe/festatenet.h);
- [U] how retail code uses the field;
- [O] SSX On Tour's DWARF for the cListNode/cUIState base only.

## cFEStateStats's members

- `mpMenus[4]` (0x6D0): [R] 0 (both ctors loop over the four); [U] onWidgetCreate cFEStateStats::onWidgetCreate: [0]
  "HeadingsMenu", [1] "EventsMenu", [2] "CoursesMenu", [3] "ResultsMenu" (scrollable, input map 1);
  cFEStateStats::focusNextMenu / cFEStateStats::focusPrevMenu move the focus with mpMenus[miFocusMenu];
  cFEStateStats::onNetEvent selects row 0 of [3]
- `miMode` (0x6E0): [R] 0; [U] cFEStateStats::setMode(self, mode) stores it (0 overall, 1 race, 2 freestyle: the
  "Txt_Overal" / "Txt_Race" / "Txt_FreeStyle" highlights); cFEStateStats::onWidgetEvent /
  cFEStateStats::fillEventList / cFEStateStats::fillCourseList switch on it
- `miFocusMenu` (0x6E4): [R] 0; [U] the focused mpMenus[] index: cFEStateStats::focusNextMenu /
  cFEStateStats::focusPrevMenu step it (0..3, wrapping); onInputAlways cFEStateStats::onInputAlways moves only while
  it is < 3
- `miFirstResult` (0x6E8): [R] 0; [U] the results list's scroll offset: onWidgetMenu cFEStateStats::onWidgetMenu
  stores it (event 4), cFEStateStats::fillResultRows shows rows miFirstResult..+9, cFEStateStats::requestResults
  resets it
- `mbShowTime` (0x6EC): [R] 1 (cFEStateStats::cFEStateStats); [U] cFEStateStats::setMode sets it for mode 1, clears
  it for 0 and 2; cFEStateStats::fillResultRows prints the score as a time (cFEStateStats::formatTime) when set,
  else as points

## sStatsCourseEntry's members

One row of cFEStateStats_courseTable (29 rows of 0x10 bytes): a course of an event on the high-score screen. The
struct's name is ours; its members are named from [U] cFEStateStats::fillCourseList's use.

- `miRankSlot` (0x0): [U] the "CourseList" entry's data; the LobbyMan rank slot that requestResults asks for (0..28)
- `miLocation` (0x4): [U] cBENewRaceInterface::getLocationName's id: the course's name
- `miEvent` (0x8): [U] compared with the selected "EventList" entry's data (the event key)
- `miMode` (0xC): [U] compared with cFEStateStats::miMode
