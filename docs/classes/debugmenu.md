# The visual effects' debug menus (include/main/debugmenu.h): where the names and the layout come from

Nineteen menus of main/visualeffectsmenu.cpp and two of main/aivisualeffectsmenu.cpp (EA's file names: retail's static
initialisers carry them, and On Tour's compile units have the same two).

**Sources.** *[O]* the debug data of SSX On Tour (PSP): the classes, their rows' names, types and order. The offsets and
sizes agree for 18 of the 21. cDepthFogMenu, cDetailSystemMenu and cBoardTrailMenu have more rows there; retail's are
placed by the captions and by On Tour's order. *[R]* retail's constructors, which give every row its caption, its setting
and its range, and the static menus' addresses: they stand back to back, each rounded up to 8, which gives the sizes.

**The rows' sizes** (util/menu.h): cNullMenuItem 0x1C, cSpaceMenuItem 0x18, cIntMenuItem 0x30, cFloatMenuItem 0x34,
cSubMenuItem 0x1C, cARGBMenuItem 0x65C. The first row is at 0x130, after cMenu.

**The destructors** are g++'s own: nothing is written in the classes, and that is what gives retail's code, the copies
that the static destruction has inlined too.

**cShellRendererMenu** has no entry in the menu of the menus and no static object.
