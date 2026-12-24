#ifndef UTIL_MENU_H
#define UTIL_MENU_H
#pragma interface

// cMenu: a debug/front-end text menu of up to 70 cMenuItem entries, driven by cMenuSys (EA's util/menu, unit
// src/util/menu.cpp). Derived menus (debugfe, festatenethelppopup, all_in_one_main, debugmenu, ...) derive from it
// (their vptr at 0x12C is cMenu's) and add their items, which they embed from 0x130 on: the retail object is 0x130
// bytes.
//
// Real C++ classes: cMenu and cMenuItem are polymorphic roots with their virtuals in retail vtable slot order; the
// derived menus and rows inherit them. cMenu has no base class: its vtable pointer sits after its data (gcc 2.95 puts
// the vptr after the members of the class that introduces it), at 0x12C, exactly as in SSX On Tour's cMenu (size
// 0x130, members 0x000-0x128). `#pragma interface`: no vtable or inline copy is emitted; the vtable equates after each
// class bind g++'s vtable names to the retail tables.
// Member names are EA's, from On Tour's PSP DWARF (class cMenu), placed by:
//   [P] the July 2003 preview's inline accessors, at the same offsets as retail (getNumItems = lw 0x0,
//       getItem = lw 0xC(this + 4i), getMenuSys = lw 0x124; layout_xlate sees 0x12C -> 0x12C);
//   [R] retail's own code: cMenu_cMenu (zeroes 0x0/0x4/0x8/0x124, stores _vt$5cMenu cMenu_vtbl at 0x12C);
//   [U] how retail code uses the field;
//   [O] On Tour's member order alone, where the fields on both sides of it are placed by [P], [R] or [U].
// Unnamed fields would be unk_XXX; rename only with evidence.

#include "layout.h"
#include "vtable.h"
#include "render/2drender.h"            // tRect (cExpandMenuItem::ItemRect, preRender results)
#include "bx/memman.h"                  // __builtin_delete (the root destructors' delete)

struct cBXString;
struct cFont;
struct cMenuItem;
struct cMenuSys;
struct tARGB;
struct tBxVertex;


struct cMenu {
    int NumItems;                    // 0x000 [P] getNumItems (lw 0x0); [R] zeroed by cMenu_cMenu; [U] item count in cMenu_addItem, cMenu_nextFocus (modulus)
    int FocusItem;                   // 0x004 [O]; [U] returned by cMenu_getFocus, stepped by cMenu_nextFocus/cMenu_prevFocus, set by cMenu_setFocus
    int TopItem;                     // 0x008 [O]; [U] first visible row: cMenu_render (cMenu::render) scrolls it towards FocusItem or resets it to 0
    cMenuItem* Items[70];            // 0x00C [P] getItem (lw 0xC(this + 4i), retail cMenu_getItem); [U] cMenu_addItem shifts and inserts here
    cMenuSys* MenuSys;               // 0x124 [P] getMenuSys (lw 0x124); [U] cMenu_onGainFocus(cMenuSys*) stores its argument,
                                     //       cMenu_onLoseFocus clears it; cMenu_render reads the display size through it
    int DrawLayer;                   // 0x128 [O] (On Tour: int, between MenuSys and the vptr); no retail access seen
    // vptr 0x12C [R] _vt$5cMenu (cMenu_vtbl), stored by the constructor and the destructor

    cMenu() __asm__("cMenu_cMenu__FPv");
    // The virtuals, in cMenu_vtbl's slot order (1-9).
    virtual ~cMenu();
    virtual int input() __asm__("cMenu_input");
    virtual int onCommand(cMenuItem* item, int arg) __asm__("cMenu_onCommand__FPv");
    virtual void onChange(cMenuItem* item) __asm__("cMenu_onChange__FPv");
    virtual void render() __asm__("cMenu_render");
    virtual void onGainFocus(cMenuSys* menuSys) __asm__("cMenu_onGainFocus");
    virtual void onLoseFocus() __asm__("cMenu_onLoseFocus");
    virtual void drawBox(const tRect& rect, const tARGB& col) __asm__("cMenu_drawBox");
    virtual void drawBox1(tRect* rect, bool on) __asm__("cMenu_drawBox1");

    // Methods bound to their retail symbols by asm labels.
    cMenuItem* getItem(int itemIndex) __asm__("cMenu_getItem");
    int getNumItems() __asm__("cMenu_getNumItems");
    void addItem(cMenuItem* item, int index) __asm__("cMenu_addItem");
    void remItem(int index) __asm__("cMenu_remItem");
    cMenuSys* getMenuSys() __asm__("cMenu_getMenuSys");
    cFont* getFont() __asm__("cMenu_getFont");
    void checkFocus() __asm__("cMenu_checkFocus");
    void setFocus(int index) __asm__("cMenu_setFocus");
    void nextFocus() __asm__("cMenu_nextFocus");
    void prevFocus() __asm__("cMenu_prevFocus");
    void renderUpArrow(const tRect& rect) __asm__("cMenu_renderUpArrow");
    void renderDownArrow(const tRect& rect) __asm__("cMenu_renderDownArrow");
    void remAllItems() __asm__("cMenu_remAllItems");
    void sortItems(int (*cmp)(int, int)) __asm__("cMenu_sortItems");
    int getFocus() __asm__("cMenu_getFocus");
    cMenuItem* getFocusItem() __asm__("cMenu_getFocusItem");
    static void preRender() __asm__("cMenu_preRender");
    static void postRender() __asm__("cMenu_postRender");

    static int (*sortCompareFunc)(int, int) __asm__("cMenu_sortCompareFunc");
};

CHECK_OFFSET(cMenu, NumItems, 0x000);
CHECK_OFFSET(cMenu, FocusItem, 0x004);
CHECK_OFFSET(cMenu, TopItem, 0x008);
CHECK_OFFSET(cMenu, Items, 0x00C);
CHECK_OFFSET(cMenu, MenuSys, 0x124);
CHECK_OFFSET(cMenu, DrawLayer, 0x128);
CHECK_SIZE(cMenu, 0x130);
RETAIL_VTABLE_ALIAS("_vt$5cMenu", "cMenu_vtbl")

// A menu item's input result (cMenuItem::input and the derived rows' input, cMenu::input): what the menu should do
// next. [O] On Tour's enum tMIR, names and values; [U] cMenuItem_input returns 1 for the back key and 2 for cancel,
// cMenuSys_input pops one menu on 1 and every menu on 2, and cMenu_input moves the focus down on 3 and up on 4.
enum tMIR {
    MIR_Null = 0,
    MIR_PopMenu = 1,
    MIR_ExitMenu = 2,
    MIR_NextItem = 3,
    MIR_PrevItem = 4
};

// Where the focus came from when a row gains it (cMenuItem's gainFocus slot). [O] On Tour's enum tMIGainFocus, names
// and values; [U] cMenu_nextFocus passes 0 (the row above had it), cMenu_prevFocus 1 and cMenu_setFocus 2, and
// cExpandMenuItem_gainFocus focuses its first sub-row for 0 and its last for 1.
enum tMIGainFocus {
    MIGF_FromAbove = 0,
    MIGF_FromBelow = 1,
    MIGF_FromOutside = 2
};

// cMenuItem: the base of every debug-menu row (cSpaceMenuItem, cIntMenuItem, cFloatMenuItem, cColorMenuItem,
// cRGBTitleMenuItem, cExpandMenuItem, ...; each derived constructor stores its own vtable at +0x10). Size 0x14: On
// Tour's, and retail's methods reach the vptr at +0x10 (g++ 2.95 puts it after the members). Member names are EA's,
// from On Tour's DWARF ([O]); [R] retail's constructor cMenuItem_cMenuItem; [U] how retail code uses the field.
struct tRect;

struct cMenuItem {
    cMenu* Menu;                     // 0x00 [O]; [U] cMenu_addItem fills it
    int Flags;                       // 0x04 [O]; [R] ctor = 1 (active)
    int ID;                          // 0x08 [O]; [R] ctor = its argument (-1 from derived items without one)
    void* Arg;                       // 0x0C [O]; [R] ctor = 0
    // vptr 0x10 [R] ctor = cMenuItem_vtbl; derived ctors store their own

    cMenuItem(int id) __asm__("cMenuItem_cMenuItem__FP9cMenuItemPv");
    // The virtuals, in cMenuItem_vtbl's slot order (1-8; preRender and render are pure, __pure_virtual in retail).
    virtual ~cMenuItem();
    virtual int input() __asm__("cMenuItem_input");
    virtual int canHaveFocus() __asm__("cMenuItem_canHaveFocus");
    virtual tRect preRender() = 0;
    virtual void render(tRect* rect) = 0;
    virtual void gainFocus(tMIGainFocus from) __asm__("cMenuItem_gainFocus__FPv");
    virtual void loseFocus() __asm__("cMenuItem_loseFocus__FPv");
    virtual void zeroValue() __asm__("cMenuItem_zeroValue");

    // Methods bound to their retail symbols by asm labels.
    cMenu* getMenu() __asm__("cMenuItem_getMenu");
    void setID(int itemId) __asm__("cMenuItem_setID");
    int getID() __asm__("cMenuItem_getID");
    int getKey() __asm__("cMenuItem_getKey");
    void setArg(void* itemArg) __asm__("cMenuItem_setArg");
    void* getArg() __asm__("cMenuItem_getArg");
    cFont* getFont() __asm__("cMenuItem_getFont");
    int isActive() __asm__("cMenuItem_isActive");
    void activate(int enable) __asm__("cMenuItem_activate");
    int isLocked() __asm__("cMenuItem_isLocked");
    void lock(int enable) __asm__("cMenuItem_lock");
    float getLeft() __asm__("cMenuItem_getLeft__FPv");
    float getRight() __asm__("cMenuItem_getRight__FPv");
    float getUp() __asm__("cMenuItem_getUp__FPv");
    float getDown() __asm__("cMenuItem_getDown__FPv");
    void* getLeftShift() __asm__("cMenuItem_getLeftShift__FPv");
    void* getRightShift() __asm__("cMenuItem_getRightShift__FPv");
    void textRender(const tRect& rect, const char* left, const char* center, const char* right, const tARGB& style,
                    const tARGB& color)
        __asm__("cMenuItem_textRender");
    void textRender1(const tRect& rect, const char* left, const char* center, const char* right)
        __asm__("cMenuItem_textRender1");
    tRect textPreRender(const char* left, const char* center, const char* right) __asm__("cMenuItem_textPreRender");
};

CHECK_OFFSET(cMenuItem, Flags, 0x04);
CHECK_OFFSET(cMenuItem, Arg, 0x0C);
CHECK_SIZE(cMenuItem, 0x14);
RETAIL_VTABLE_ALIAS("_vt$9cMenuItem", "cMenuItem_vtbl")

// ---- The row classes and derived menus (added for the readability pass) ----
//
// cMenuItem is the base of the row classes below, cMenu of cExpandMenuItemMenu and cErrorMenu. The header above
// checks cMenuItem::Flags/Arg only; Menu and ID are checked here.
//
// The debug-menu classes of EA's util/menu (unit src/util/menu.cpp; the inline accessors and most destructors are out
// of line in src/seg/seg_1D3510.cpp): cMenu, a menu of up to 70 rows driven by cMenuSys (util/menusys.h), and its row
// classes, all derived from cMenuItem. Derived menus (main/debugmenu, fe/debugfe, fe/festatenethelppopup,
// main/all_in_one_main, cErrorMenu below) derive from cMenu (its vptr at 0x12C) and embed their rows from 0x130 on.
// Nothing in retail allocates a menu item on the heap: every row is a member of a menu (or of an expandable item), so
// the sizes come from On Tour's DWARF ([O]) together with the retail embedding strides and the last member each retail
// constructor stores.
//
// Real C++ classes: every field at its retail offset, the bases as C++ bases (each class lists its inherited members in
// a comment), the virtuals in retail slot order under their retail names (asm labels). Member rows of other menu
// classes are embedded by value (their types are defined here first); a row's constructor runs as the menu's
// mem-initializer, in declaration order, as retail does. g++ 2.95 puts a class's vptr after the data of the class that
// introduces virtuals: cMenu's at 0x12C, cMenuItem's at 0x10 (both exactly as in On Tour). Vtables are g++ 2.95
// non-thunk tables of 8-byte entries {short delta; short index; fn}, entry 0 unused:
//   cMenuItem entries: 1 destructor, 2 input, 3 canHaveFocus, 4 preRender (pure; returns a tRect by value), 5 render
//     (pure), 6 gainFocus(tMIGainFocus), 7 loseFocus, 8 zeroValue; cExpandMenuItem adds 9 onCommand, 10 onChange.
//     (In On Tour's method order, counting from 0 after the destructor: gainFocus/loseFocus are slots 4/5.)
//   cMenu entries: 1 destructor, 2 input, 3 onCommand(item, arg), 4 onChange(item), 5 render, 6 onGainFocus(cMenuSys*),
//     7 onLoseFocus, 8 drawBox(rect, tARGB), 9 drawBox(rect, bool).
// Enums and bools are words in retail (On Tour's bools are 1 byte). EA's source: util/menu.cpp / menu.h (the unit's
// directory; the preview build keeps the inline methods as .gnu.linkonce.t sections, no source path string).
//
// Evidence tags:
//   [R] retail constructors / destructors (the out-of-line ones in seg/seg_1D3510 included) and retail embedding
//       strides (consecutive member constructors of the derived menus);
//   [P] the July 2003 preview's inline accessors (setCaption, setValue, setMinMax, getID, getItem, ...): every one
//       uses the same offset as retail (and as its retail copy in seg/seg_1D3510);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (member names, types and order; On Tour's offsets match retail for every class here).

CHECK_OFFSET(cMenuItem, Menu, 0x00);
CHECK_OFFSET(cMenuItem, ID, 0x08);

struct cExpandMenuItem;
struct tARGB;
struct t3Vector;

// cBoolMenuItem (0x24): an on/off row; select (or left/right when both state texts are set) flips the flag.
// [O] size 0x24; [R] the constructor's last member, Flag, is at 0x20; no retail embedding. Base cMenuItem.
struct cBoolMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = id
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cBoolMenuItem_vtbl (ctor)
    const char* Caption;             // 0x14 [O]; [R] ctor; [P] setCaption (sw 0x14; retail cBoolMenuItem_setCaption);
                                     //       [U] preRender/render left text
    const char* OnText;              // 0x18 [O]; [R] ctor; [U] input/preRender/render (shown when *Flag != 0)
    const char* OffText;             // 0x1C [O]; [R] ctor; [U] input/preRender/render
    int* Flag;                       // 0x20 [O] (EA: bool*; retail bools are words); [R] ctor; [P] setValue (sw 0x20; retail
                                     //       cBoolMenuItem_setValue); [U] input xors bit 0 of *Flag (lw/sw), render reads it

    cBoolMenuItem(int id, int* flag, const char* caption, const char* onText, const char* offText)
        __asm__("cBoolMenuItem_cBoolMenuItem");

    // The cMenuItem virtuals it overrides (cBoolMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cBoolMenuItem_input");
    virtual tRect preRender() __asm__("cBoolMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cBoolMenuItem_render");

    // Methods bound to their retail symbols by asm labels.
    void setValue(int* value) __asm__("cBoolMenuItem_setValue");
    void setCaption(const char* value) __asm__("cBoolMenuItem_setCaption");
};

CHECK_OFFSET(cBoolMenuItem, Caption, 0x14);
CHECK_OFFSET(cBoolMenuItem, OnText, 0x18);
CHECK_OFFSET(cBoolMenuItem, OffText, 0x1C);
CHECK_OFFSET(cBoolMenuItem, Flag, 0x20);
CHECK_SIZE(cBoolMenuItem, 0x24);
RETAIL_VTABLE_ALIAS("_vt$13cBoolMenuItem", "cBoolMenuItem_vtbl")

// One {name, value} entry of a cEnumMenuItem's table (On Tour struct tCFMEnumTag, 0x8). [U] cEnumMenuItem_input/render
// read entries at 8-byte steps (name +0x0, value +0x4); setEnumTagsNullTerm stops at a null Text.
struct tCFMEnumTag {
    const char* Text;                // 0x0 [O]; [U] the name preRender/render print
    int Value;                       // 0x4 [O]; [U] compared with *Enum
};

CHECK_OFFSET(tCFMEnumTag, Text, 0x0);
CHECK_OFFSET(tCFMEnumTag, Value, 0x4);
CHECK_SIZE(tCFMEnumTag, 0x8);

// cEnumMenuItem (0x24): a row that sets an int to one of a table's values (left/right step through the table).
// [O] size 0x24; [R] the constructors' last member, Enum, is at 0x20; no retail embedding. Base cMenuItem.
struct cEnumMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input calls Menu's entries 3/4 (onCommand/onChange)
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = id or -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cEnumMenuItem_vtbl (the three ctors)
    const char* Caption;             // 0x14 [O]; [R] ctors (0 or caption); [P] setCaption/getCaption (retail
                                     //       cEnumMenuItem_setCaption/getCaption); [U] preRender/render
    int NumTags;                     // 0x18 [O]; [R] ctors; [P] setEnumTags (sw a1, 0x18; retail cEnumMenuItem_setEnumTags);
                                     //       [U] setEnumTagsNullTerm counts into it, input/preRender/render loop bound
    const tCFMEnumTag* Tags;         // 0x1C [O]; [R] cEnumMenuItem_cEnumMenuItem2; [P] setEnumTags (sw a2, 0x1C);
                                     //       [U] setEnumTagsNullTerm, input/preRender/render
    int* Enum;                       // 0x20 [O]; [R] ctors; [P] setEnum (sw 0x20; retail cEnumMenuItem_setEnum); [U] input
                                     //       writes *Enum, render compares it

    cEnumMenuItem() __asm__("cEnumMenuItem_cEnumMenuItem");
    cEnumMenuItem(int id) __asm__("cEnumMenuItem_cEnumMenuItem1");
    cEnumMenuItem(int id, int* value, const char* caption, int numTags, const tCFMEnumTag* tags)
        __asm__("cEnumMenuItem_cEnumMenuItem2");

    // The cMenuItem virtuals it overrides (cEnumMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cEnumMenuItem_input");
    virtual tRect preRender() __asm__("cEnumMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cEnumMenuItem_render");

    // Methods bound to their retail symbols by asm labels.
    void setEnumTags(int numTags, const tCFMEnumTag* tagTable) __asm__("cEnumMenuItem_setEnumTags");
    void setEnum(int* value) __asm__("cEnumMenuItem_setEnum");
    void setCaption(const char* value) __asm__("cEnumMenuItem_setCaption");
    const char* getCaption() const __asm__("cEnumMenuItem_getCaption");
    void setEnumTagsNullTerm(int *table) __asm__("cEnumMenuItem_setEnumTagsNullTerm");
};

CHECK_OFFSET(cEnumMenuItem, Caption, 0x14);
CHECK_OFFSET(cEnumMenuItem, NumTags, 0x18);
CHECK_OFFSET(cEnumMenuItem, Tags, 0x1C);
CHECK_OFFSET(cEnumMenuItem, Enum, 0x20);
CHECK_SIZE(cEnumMenuItem, 0x24);
RETAIL_VTABLE_ALIAS("_vt$13cEnumMenuItem", "cEnumMenuItem_vtbl")

// cSubMenuItem (0x1C): a row that opens another menu (select pushes Sub onto the menu system).
// [O] size 0x1C; [R] embedding stride 0x1C (festatenethelppopup, debugmenu). Base cMenuItem.
struct cSubMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input pushes onto Menu->MenuSys
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cSubMenuItem_vtbl (ctor)
    const char* Caption;             // 0x14 [O]; [R] ctor (cap); [U] preRender/render centre text
    cMenu* Sub;                      // 0x18 [O]; [R] ctor (sub); [P] setMenu/getSubMenu (sw/lw 0x18; retail
                                     //       cSubMenuItem_setMenu/getSubMenu); [U] input: cMenuSys_pushMenu(MenuSys, Sub)

    cSubMenuItem(cMenu* sub, const char* caption) __asm__("cSubMenuItem_cSubMenuItem");

    // The cMenuItem virtuals it overrides (cSubMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cSubMenuItem_input");
    virtual tRect preRender() __asm__("cSubMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cSubMenuItem_render__FPvi");

    // Methods bound to their retail symbols by asm labels.
    void setMenu(cMenu* value) __asm__("cSubMenuItem_setMenu");
    cMenu* getSubMenu() __asm__("cSubMenuItem_getSubMenu");
};

CHECK_OFFSET(cSubMenuItem, Caption, 0x14);
CHECK_OFFSET(cSubMenuItem, Sub, 0x18);
CHECK_SIZE(cSubMenuItem, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$12cSubMenuItem", "cSubMenuItem_vtbl")

// cPopMenuItem (0x18): a "back" row; select pops the top menu. [O] size 0x18; [R] its constructor's last member,
// Caption, is at 0x14 and it is the last row of cErrorMenu (0x164 + 0x18 = cErrorMenu's size). Base cMenuItem.
struct cPopMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input pops Menu->MenuSys
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cPopMenuItem_vtbl (ctor)
    const char* Caption;             // 0x14 [O]; [R] ctor; [P] setCaption (sw 0x14; retail cPopMenuItem_setCaption);
                                     //       [U] preRender/render centre text

    cPopMenuItem(const char* caption) __asm__("cPopMenuItem_cPopMenuItem");

    // The cMenuItem virtuals it overrides (cPopMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cPopMenuItem_input");
    virtual tRect preRender() __asm__("cPopMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cPopMenuItem_render__FPvi");

    // Methods bound to their retail symbols by asm labels.
    void setCaption(const char* value) __asm__("cPopMenuItem_setCaption");
};

CHECK_OFFSET(cPopMenuItem, Caption, 0x14);
CHECK_SIZE(cPopMenuItem, 0x18);
RETAIL_VTABLE_ALIAS("_vt$12cPopMenuItem", "cPopMenuItem_vtbl")

// cCommandMenuItem (0x24): a row whose select calls the menu's onCommand(item, Arg). [O] size 0x24; [R] embedding
// stride 0x24 (festatenethelppopup; all_in_one_main's lobby lists are arrays of 0x24-byte command rows). Base cMenuItem.
struct cCommandMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input calls Menu's entry 3 (onCommand)
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = id or -1; [U] all_in_one_main stores list indices
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cCommandMenuItem_vtbl (the three ctors)
    const char* Caption;             // 0x14 [O]; [R] ctors, cCommandMenuItem_init; [P] setCaption/getCaption (retail
                                     //       cCommandMenuItem_setCaption/getCaption); [U] preRender/render
    const char* State;               // 0x18 [O]; [R] ctors = 0, init = 0; [P] setStateText (sw 0x18; retail
                                     //       cCommandMenuItem_setStateText); [U] preRender/render right text when set
    int CmdArg;                      // 0x1C [O] cCommandMenuItem::Arg (renamed: the base already has an Arg); [R] ctors,
                                     //       init; [U] input passes it to Menu's onCommand
    void* Data;                      // 0x20 [O]; [R] ctors = 0; [P] setData/getData (sw/lw 0x20; retail
                                     //       cCommandMenuItem_setData/getData)

    cCommandMenuItem() __asm__("cCommandMenuItem_cCommandMenuItem");
    cCommandMenuItem(int id) __asm__("cCommandMenuItem_cCommandMenuItem1");
    cCommandMenuItem(int id, const char* caption, int commandArg) __asm__("cCommandMenuItem_cCommandMenuItem2");

    // The cMenuItem virtuals it overrides (cCommandMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cCommandMenuItem_input");
    virtual tRect preRender() __asm__("cCommandMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cCommandMenuItem_render");

    // Methods bound to their retail symbols by asm labels.
    void setStateText(const char* value) __asm__("cCommandMenuItem_setStateText");
    void setCaption(const char* value) __asm__("cCommandMenuItem_setCaption");
    const char* getCaption() const __asm__("cCommandMenuItem_getCaption");
    void setData(void* value) __asm__("cCommandMenuItem_setData");
    void* getData() __asm__("cCommandMenuItem_getData");
    void init(const char* label, int commandArg) __asm__("cCommandMenuItem_init");
};

CHECK_OFFSET(cCommandMenuItem, Caption, 0x14);
CHECK_OFFSET(cCommandMenuItem, State, 0x18);
CHECK_OFFSET(cCommandMenuItem, CmdArg, 0x1C);
CHECK_OFFSET(cCommandMenuItem, Data, 0x20);
CHECK_SIZE(cCommandMenuItem, 0x24);
RETAIL_VTABLE_ALIAS("_vt$16cCommandMenuItem", "cCommandMenuItem_vtbl")

// cCallbackMenuItem (0x1C): a row whose select calls a function. [O] size 0x1C; [R] the constructors' last member,
// Callback, is at 0x18; no retail embedding. Base cMenuItem.
struct cCallbackMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = id or -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cCallbackMenuItem_vtbl (both ctors)
    const char* Caption;             // 0x14 [O]; [R] ctors, cCallbackMenuItem_init; [P] setCaption/getCaption (retail
                                     //       cCallbackMenuItem_setCaption/getCaption); [U] preRender/render
    void (*Callback)();              // 0x18 [O]; [R] ctors, init; [U] input calls it (jalr) on select

    cCallbackMenuItem() __asm__("cCallbackMenuItem_cCallbackMenuItem");
    cCallbackMenuItem(int id, const char* caption, void (*callback)())
        __asm__("cCallbackMenuItem_cCallbackMenuItem1");

    // The cMenuItem virtuals it overrides (cCallbackMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cCallbackMenuItem_input");
    virtual tRect preRender() __asm__("cCallbackMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cCallbackMenuItem_render__FPvi");

    // Methods bound to their retail symbols by asm labels.
    void setCaption(const char* value) __asm__("cCallbackMenuItem_setCaption");
    const char* getCaption() const __asm__("cCallbackMenuItem_getCaption");
    void init(const char* label, void (*callback)()) __asm__("cCallbackMenuItem_init");
};

CHECK_OFFSET(cCallbackMenuItem, Caption, 0x14);
CHECK_OFFSET(cCallbackMenuItem, Callback, 0x18);
CHECK_SIZE(cCallbackMenuItem, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$17cCallbackMenuItem", "cCallbackMenuItem_vtbl")

// cNullMenuItem (0x1C): a text-only row that never takes the focus. [O] size 0x1C; [R] embedding stride 0x1C
// (cErrorMenu 0x130 -> 0x14C, festatenethelppopup, debugmenu). Base cMenuItem.
struct cNullMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cNullMenuItem_vtbl (ctor)
    const char* Caption;             // 0x14 [O]; [R] ctor (text); [P] setCaption (sw 0x14; retail cNullMenuItem_setCaption);
                                     //       [U] preRender/render centre text
    const char* State;               // 0x18 [O]; [P] setStateText (sw 0x18; retail cNullMenuItem_setStateText); the ctor
                                     //       leaves it unset, preRender/render never read it

    cNullMenuItem(const char* caption) __asm__("cNullMenuItem_cNullMenuItem__FP13cNullMenuItemPv");

    // The cMenuItem virtuals it overrides (cNullMenuItem_vtbl slots, in order).
    virtual int canHaveFocus() __asm__("cNullMenuItem_canHaveFocus__FPv");
    virtual tRect preRender() __asm__("cNullMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cNullMenuItem_render__FPvi");

    // Methods bound to their retail symbols by asm labels.
    void setCaption(const char* value) __asm__("cNullMenuItem_setCaption");
    void setStateText(const char* value) __asm__("cNullMenuItem_setStateText");
};

CHECK_OFFSET(cNullMenuItem, Caption, 0x14);
CHECK_OFFSET(cNullMenuItem, State, 0x18);
CHECK_SIZE(cNullMenuItem, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$13cNullMenuItem", "cNullMenuItem_vtbl")

// cSpaceMenuItem (0x18): an empty spacer row of a given height. [O] size 0x18; [R] embedding stride 0x18 (cErrorMenu
// 0x14C -> 0x164, festatenethelppopup, debugmenu). Base cMenuItem.
struct cSpaceMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cSpaceMenuItem_vtbl (ctor)
    int Space;                       // 0x14 [O]; [R] ctor (callers pass 10 or 30); [U] preRender returns it (as float) as
                                     //       the row height

    cSpaceMenuItem(int space) __asm__("cSpaceMenuItem_cSpaceMenuItem__FP14cSpaceMenuItemPv");

    // The cMenuItem virtuals it overrides (cSpaceMenuItem_vtbl slots, in order).
    virtual int canHaveFocus() __asm__("cSpaceMenuItem_canHaveFocus__FPv");
    virtual tRect preRender() __asm__("cSpaceMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cSpaceMenuItem_render__FPv");
};

CHECK_OFFSET(cSpaceMenuItem, Space, 0x14);
CHECK_SIZE(cSpaceMenuItem, 0x18);
RETAIL_VTABLE_ALIAS("_vt$14cSpaceMenuItem", "cSpaceMenuItem_vtbl")

// cCharMenuItem (0x2C): a row that edits a signed byte within [Min, Max]. [O] size 0x2C; [R] the constructors' last
// member, Fraction, is at 0x28; no retail embedding. Base cMenuItem.
struct cCharMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input calls Menu's entry 4 (onChange)
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = id or -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cCharMenuItem_vtbl (the three ctors)
    const char* Caption;             // 0x14 [O]; [R] ctors; [P] setCaption (sw 0x14; retail cCharMenuItem_setCaption);
                                     //       [U] preRender/render
    signed char* Value;              // 0x18 [O] (char*); [R] ctors; [P] setValue (sw 0x18; retail cCharMenuItem_setValue);
                                     //       [U] input/zeroValue/setMinMax write *Value (sb), render reads it (lb)
    signed char Min;                 // 0x1C [O] (char); [R] ctors (sb); [U] setMinMax (sb), zeroValue/input (lb)
    signed char Max;                 // 0x1D [O] (char); [R] ctors (sb); [U] setMinMax (sb), input (lb)
    char unk_01E[0x2];               // 0x01E padding
    int AccelCount;                  // 0x20 [O]; [R] ctors = 0; [U] input: frames the direction is held
    int AccelDir;                    // 0x24 [O]; [R] ctors = 0; [U] input: -1, 0, 1
    float Fraction;                  // 0x28 [O]; [R] ctors = 0; [U] input: the sub-step accumulator (lwc1/swc1)

    cCharMenuItem() __asm__("cCharMenuItem_cCharMenuItem");
    cCharMenuItem(int id) __asm__("cCharMenuItem_cCharMenuItem1");
    cCharMenuItem(int id, signed char* value, signed char minValue, signed char maxValue, const char* caption)
        __asm__("cCharMenuItem_cCharMenuItem2");

    // The cMenuItem virtuals it overrides (cCharMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cCharMenuItem_input");
    virtual tRect preRender() __asm__("cCharMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cCharMenuItem_render");
    virtual void zeroValue() __asm__("cCharMenuItem_zeroValue");

    // Methods bound to their retail symbols by asm labels.
    void setValue(signed char* value) __asm__("cCharMenuItem_setValue");
    void setCaption(const char* value) __asm__("cCharMenuItem_setCaption");
    void setMinMax(int lo, int hi) __asm__("cCharMenuItem_setMinMax");
};

CHECK_OFFSET(cCharMenuItem, Caption, 0x14);
CHECK_OFFSET(cCharMenuItem, Value, 0x18);
CHECK_OFFSET(cCharMenuItem, Min, 0x1C);
CHECK_OFFSET(cCharMenuItem, Max, 0x1D);
CHECK_OFFSET(cCharMenuItem, unk_01E, 0x1E);
CHECK_OFFSET(cCharMenuItem, AccelCount, 0x20);
CHECK_OFFSET(cCharMenuItem, AccelDir, 0x24);
CHECK_OFFSET(cCharMenuItem, Fraction, 0x28);
CHECK_SIZE(cCharMenuItem, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$13cCharMenuItem", "cCharMenuItem_vtbl")

// cIntMenuItem (0x30): a row that edits an int within [Min, Max]. [O] size 0x30; [R] embedding stride 0x30 (debugmenu's
// switch lists). Base cMenuItem.
struct cIntMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input calls Menu's entry 4 (onChange)
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = id or -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cIntMenuItem_vtbl (the three ctors)
    const char* Caption;             // 0x14 [O]; [R] ctors; [P] setCaption (sw 0x14; retail cIntMenuItem_setCaption);
                                     //       [U] preRender/render
    int* Value;                      // 0x18 [O]; [R] ctors; [P] setValue (sw 0x18; retail cIntMenuItem_setValue); [U] input,
                                     //       zeroValue, setMinMax write *Value, render prints it
    int Min;                         // 0x1C [O]; [R] ctors; [U] setMinMax, zeroValue, input clamp
    int Max;                         // 0x20 [O]; [R] ctors; [U] setMinMax, input clamp
    int AccelCount;                  // 0x24 [O]; [R] ctors = 0; [U] input: frames the direction is held
    int AccelDir;                    // 0x28 [O]; [R] ctors = 0; [U] input: -1, 0, 1
    float Fraction;                  // 0x2C [O]; [R] ctors = 0; [U] input: the sub-step accumulator (lwc1/swc1)

    cIntMenuItem() __asm__("cIntMenuItem_cIntMenuItem1");
    cIntMenuItem(int id) __asm__("cIntMenuItem_cIntMenuItem2");
    cIntMenuItem(int id, int* value, int minValue, int maxValue, const char* caption)
        __asm__("cIntMenuItem_cIntMenuItem");

    // The cMenuItem virtuals it overrides (cIntMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cIntMenuItem_input");
    virtual tRect preRender() __asm__("cIntMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cIntMenuItem_render");
    virtual void zeroValue() __asm__("cIntMenuItem_zeroValue");

    // Methods bound to their retail symbols by asm labels.
    void setValue(int* value) __asm__("cIntMenuItem_setValue");
    void setCaption(const char* value) __asm__("cIntMenuItem_setCaption");
    void setMinMax(int minValue, int maxValue) __asm__("cIntMenuItem_setMinMax");
};

CHECK_OFFSET(cIntMenuItem, Caption, 0x14);
CHECK_OFFSET(cIntMenuItem, Value, 0x18);
CHECK_OFFSET(cIntMenuItem, Min, 0x1C);
CHECK_OFFSET(cIntMenuItem, Max, 0x20);
CHECK_OFFSET(cIntMenuItem, AccelCount, 0x24);
CHECK_OFFSET(cIntMenuItem, AccelDir, 0x28);
CHECK_OFFSET(cIntMenuItem, Fraction, 0x2C);
CHECK_SIZE(cIntMenuItem, 0x30);
RETAIL_VTABLE_ALIAS("_vt$12cIntMenuItem", "cIntMenuItem_vtbl")

// cFloatMenuItem (0x34): a row that edits a float, shown as Value * ValueScale + ValueOffset within [Min, Max].
// [O] size 0x34; [R] embedding stride 0x34 (debugmenu; cVectorMenuItem's X/Y/Z rows). Base cMenuItem.
struct cFloatMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input calls Menu's entry 4 (onChange)
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = id or -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cFloatMenuItem_vtbl (both ctors)
    const char* Caption;             // 0x14 [O]; [R] ctors; [P] setCaption (sw 0x14; retail cFloatMenuItem_setCaption);
                                     //       [U] preRender/render
    float* Value;                    // 0x18 [O]; [R] ctors; [P] setValue(float*) (sw 0x18; retail cFloatMenuItem_setValue),
                                     //       setValue(float)/getValue (lw 0x18, then *Value; retail
                                     //       cFloatMenuItem_setValue1/getValue); [U] input, zeroValue, render
    float Min;                       // 0x1C [O]; [R] ctors; [P] setMinMax (swc1 0x1C; retail cFloatMenuItem_setMinMax);
                                     //       [U] input clamp, zeroValue
    float Max;                       // 0x20 [O]; [R] ctors; [P] setMinMax (swc1 0x20); [U] input clamp
    float ValueScale;                // 0x24 [O]; [R] ctors = 1.0; [P] setValueScale/getValue (0x24; retail
                                     //       cFloatMenuItem_setValueScale/getValue); [U] input, render; cVectorMenuItem_input
    float ValueOffset;               // 0x28 [O]; [R] ctors = 0; [P] setValueScale/getValue (0x28); [U] input, render;
                                     //       cVectorMenuItem_input
    int AccelCount;                  // 0x2C [O]; [R] ctors = 0; [U] input: frames the direction is held
    int AccelDir;                    // 0x30 [O]; [R] ctors = 0; [U] input: -1, 0, 1

    cFloatMenuItem() __asm__("cFloatMenuItem_cFloatMenuItem1");
    cFloatMenuItem(int id, float* value, float minValue, float maxValue, const char* caption)
        __asm__("cFloatMenuItem_cFloatMenuItem");

    // The cMenuItem virtuals it overrides (cFloatMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cFloatMenuItem_input");
    virtual tRect preRender() __asm__("cFloatMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cFloatMenuItem_render");
    virtual void zeroValue() __asm__("cFloatMenuItem_zeroValue");

    // Methods bound to their retail symbols by asm labels.
    void setValue(float* value) __asm__("cFloatMenuItem_setValue");
    void setMinMax(float fparg0, float fparg1) __asm__("cFloatMenuItem_setMinMax");
    void setCaption(const char* value) __asm__("cFloatMenuItem_setCaption");
    void setValueScale(float fparg0, float fparg1) __asm__("cFloatMenuItem_setValueScale");
    void setValue1(float fparg0) __asm__("cFloatMenuItem_setValue1");
    float getValue() __asm__("cFloatMenuItem_getValue");
};

CHECK_OFFSET(cFloatMenuItem, Caption, 0x14);
CHECK_OFFSET(cFloatMenuItem, Value, 0x18);
CHECK_OFFSET(cFloatMenuItem, Min, 0x1C);
CHECK_OFFSET(cFloatMenuItem, Max, 0x20);
CHECK_OFFSET(cFloatMenuItem, ValueScale, 0x24);
CHECK_OFFSET(cFloatMenuItem, ValueOffset, 0x28);
CHECK_OFFSET(cFloatMenuItem, AccelCount, 0x2C);
CHECK_OFFSET(cFloatMenuItem, AccelDir, 0x30);
CHECK_SIZE(cFloatMenuItem, 0x34);
RETAIL_VTABLE_ALIAS("_vt$14cFloatMenuItem", "cFloatMenuItem_vtbl")

// cAngleMenuItem (0x2C): a row that edits an angle in radians (shown in degrees) within [Min, Max]. [O] size 0x2C;
// [R] the constructor's last member, AccelDir, is at 0x28; no retail embedding. Base cMenuItem.
struct cAngleMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input calls Menu's entry 4 (onChange)
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = id
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cAngleMenuItem_vtbl (ctor)
    const char* Caption;             // 0x14 [O]; [R] ctor; [P] setCaption (sw 0x14; retail cAngleMenuItem_setCaption);
                                     //       [U] preRender/render
    float* Value;                    // 0x18 [O]; [R] ctor; [P] setValue (sw 0x18; retail cAngleMenuItem_setValue);
                                     //       [U] input writes *Value, render prints it * 57.2958
    float Min;                       // 0x1C [O]; [R] ctor; [P] setMinMax (swc1 0x1C; retail cAngleMenuItem_setMinMax);
                                     //       [U] input clamp
    float Max;                       // 0x20 [O]; [R] ctor; [P] setMinMax (swc1 0x20); [U] input clamp
    int AccelCount;                  // 0x24 [O]; [R] ctor = 0; [U] input: frames the direction is held
    int AccelDir;                    // 0x28 [O]; [R] ctor = 0; [U] input: -1, 0, 1

    cAngleMenuItem(int id, float* value, const char* caption, float minValue, float maxValue)
        __asm__("cAngleMenuItem_cAngleMenuItem");

    // The cMenuItem virtuals it overrides (cAngleMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cAngleMenuItem_input");
    virtual tRect preRender() __asm__("cAngleMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cAngleMenuItem_render");

    // Methods bound to their retail symbols by asm labels.
    void setValue(float* value) __asm__("cAngleMenuItem_setValue");
    void setMinMax(float fparg0, float fparg1) __asm__("cAngleMenuItem_setMinMax");
    void setCaption(const char* value) __asm__("cAngleMenuItem_setCaption");
};

CHECK_OFFSET(cAngleMenuItem, Caption, 0x14);
CHECK_OFFSET(cAngleMenuItem, Value, 0x18);
CHECK_OFFSET(cAngleMenuItem, Min, 0x1C);
CHECK_OFFSET(cAngleMenuItem, Max, 0x20);
CHECK_OFFSET(cAngleMenuItem, AccelCount, 0x24);
CHECK_OFFSET(cAngleMenuItem, AccelDir, 0x28);
CHECK_SIZE(cAngleMenuItem, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$14cAngleMenuItem", "cAngleMenuItem_vtbl")

// cTextMenuItem (0x2C): a text-entry row (16-byte buffer edited with the pad or a USB keyboard). [O] size 0x2C;
// [R] embedding stride 0x2C (festatenethelppopup 0x168 -> 0x194 -> 0x1C0). Base cMenuItem.
struct cTextMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input reads Menu->MenuSys's VKey/AsciiKey
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cTextMenuItem_vtbl (ctor)
    const char* Caption;             // 0x14 [O]; [R] ctor; [U] preRender/render left text
    char Text[16];                   // 0x18 [O]; [R] ctor strncpy(Text, name, 15), Text[15] = 0; [P] gettext (addiu 0x18),
                                     //       settext (sb 0, then copy; retail cTextMenuItem_gettext/settext); [U] input
                                     //       edits it byte by byte, preRender/render print it
    int CursorPos;                   // 0x28 [O]; [R] ctor = 0; [U] input moves it, preRender/render draw the cursor there

    cTextMenuItem(const char* caption, const char* text) __asm__("cTextMenuItem_cTextMenuItem");

    // The cMenuItem virtuals it overrides (cTextMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cTextMenuItem_input");
    virtual tRect preRender() __asm__("cTextMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cTextMenuItem_render");

    // Methods bound to their retail symbols by asm labels.
    int settext(int text) __asm__("cTextMenuItem_settext");
};

CHECK_OFFSET(cTextMenuItem, Caption, 0x14);
CHECK_OFFSET(cTextMenuItem, Text, 0x18);
CHECK_OFFSET(cTextMenuItem, CursorPos, 0x28);
CHECK_SIZE(cTextMenuItem, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$13cTextMenuItem", "cTextMenuItem_vtbl")

// cColorMenuItem (0x24): a row that edits one channel (0 A, 1 R, 2 G, 3 B; On Tour enum tCMIColor) of a tARGB.
// [O] size 0x24; [R] embedding stride 0x24 (cARGBMenuItem's Alpha..Blue at 0x5B0/0x5D4/0x5F8/0x61C). Base cMenuItem.
struct cColorMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input calls Menu's entry 4, render entry 9 (drawBox)
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cColorMenuItem_vtbl (ctor)
    tARGB* Color;                    // 0x14 [O]; [R] ctor; [U] input/preRender/render read and write channel Adjust of it
    int Adjust;                      // 0x18 [O] (tCMIColor); [R] ctor; [U] channel index (<< 2) and name index (ColorNames)
    int AccelCount;                  // 0x1C [O]; [U] input: frames the direction is held (the ctor leaves it unset)
    int AccelDir;                    // 0x20 [O]; [U] input: -1, 0, 1 (the ctor leaves it unset)

    cColorMenuItem(tARGB* color, int adjust) __asm__("cColorMenuItem_cColorMenuItem");

    // The cMenuItem virtuals it overrides (cColorMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cColorMenuItem_input");
    virtual tRect preRender() __asm__("cColorMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cColorMenuItem_render");
};

CHECK_OFFSET(cColorMenuItem, Color, 0x14);
CHECK_OFFSET(cColorMenuItem, Adjust, 0x18);
CHECK_OFFSET(cColorMenuItem, AccelCount, 0x1C);
CHECK_OFFSET(cColorMenuItem, AccelDir, 0x20);
CHECK_SIZE(cColorMenuItem, 0x24);
RETAIL_VTABLE_ALIAS("_vt$14cColorMenuItem", "cColorMenuItem_vtbl")

// cRGBTitleMenuItem (0x1C): the title row of a cARGBMenuItem (caption plus a colour swatch); never takes the focus.
// [O] size 0x1C; [R] embedded at cARGBMenuItem+0x640, which ends at 0x65C (cARGBMenuItem's embedding stride).
// Base cMenuItem.
struct cRGBTitleMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cRGBTitleMenuItem_vtbl (ctor)
    tARGB* Color;                    // 0x14 [O]; [R] ctor; [U] render draws the swatch in it
    const char* Caption;             // 0x18 [O]; [R] ctor; [P] setCaption (sw 0x18; retail cRGBTitleMenuItem_setCaption);
                                     //       [U] preRender/render left text

    cRGBTitleMenuItem(const char* caption, tARGB* color) __asm__("cRGBTitleMenuItem_cRGBTitleMenuItem");

    // The cMenuItem virtuals it overrides (cRGBTitleMenuItem_vtbl slots, in order).
    virtual int canHaveFocus() __asm__("cRGBTitleMenuItem_canHaveFocus__FPv");
    virtual tRect preRender() __asm__("cRGBTitleMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cRGBTitleMenuItem_render");

    // Methods bound to their retail symbols by asm labels.
    void setCaption(const char* value) __asm__("cRGBTitleMenuItem_setCaption");
};

CHECK_OFFSET(cRGBTitleMenuItem, Color, 0x14);
CHECK_OFFSET(cRGBTitleMenuItem, Caption, 0x18);
CHECK_SIZE(cRGBTitleMenuItem, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$17cRGBTitleMenuItem", "cRGBTitleMenuItem_vtbl")

// cVectorTitleMenuItem (0x1C): the title row of a cVectorMenuItem (caption plus "x, y, z"); never takes the focus.
// [O] size 0x1C; [R] embedded at cVectorMenuItem+0x654, followed by cVectorMenuItem::Normalize at 0x670.
// Base cMenuItem.
struct cVectorTitleMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cVectorTitleMenuItem_vtbl (ctor)
    t3Vector* Vector;                // 0x14 [O]; [R] ctor; [U] preRender/render print its three floats
    const char* Caption;             // 0x18 [O]; [R] ctor; [P] setCaption (sw 0x18; retail cVectorTitleMenuItem_setCaption);
                                     //       [U] preRender/render left text

    cVectorTitleMenuItem(const char* caption, t3Vector* vector)
        __asm__("cVectorTitleMenuItem_cVectorTitleMenuItem");

    // The cMenuItem virtuals it overrides (cVectorTitleMenuItem_vtbl slots, in order).
    virtual int canHaveFocus() __asm__("cVectorTitleMenuItem_canHaveFocus__FPv");
    virtual tRect preRender() __asm__("cVectorTitleMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cVectorTitleMenuItem_render");

    // Methods bound to their retail symbols by asm labels.
    void setCaption(const char* value) __asm__("cVectorTitleMenuItem_setCaption");
};

CHECK_OFFSET(cVectorTitleMenuItem, Vector, 0x14);
CHECK_OFFSET(cVectorTitleMenuItem, Caption, 0x18);
CHECK_SIZE(cVectorTitleMenuItem, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$20cVectorTitleMenuItem", "cVectorTitleMenuItem_vtbl")

// cGraphMenuItem (0x44): an editable curve of NumPoints (x, y) points with per-point axis locks and a slope rule.
// [O] size 0x44; [R] the constructor's last member, IsEditMode, is at 0x40; no retail embedding. Base cMenuItem.
struct cGraphMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x00 [O] cMenuItem::Menu; [U] input calls Menu's entry 4, render entry 9 (drawBox)
    //   Flags 0x04 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x08 [O] cMenuItem::ID; [R] = -1
    //   Arg 0x0C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x10 [R] cGraphMenuItem_vtbl (ctor)
    const char* Caption;             // 0x14 [O]; [R] ctor = "Hello there!" (str_Hello_there); [P] setCaption (sw 0x14; retail
                                     //       cGraphMenuItem_setCaption); [U] preRender/render
    int NumPoints;                   // 0x18 [O]; [R] ctor; [U] input/render loop bound
    unsigned int XLock;              // 0x1C [O]; [R] ctor; [U] input: bit i set = point i's x is fixed
    unsigned int YLock;              // 0x20 [O]; [R] ctor; [U] input: bit i set = point i's y is fixed
    int OnPoint;                     // 0x24 [O]; [R] ctor = 0; [U] input selects it (keys 4/5), render marks it
    t2Vector* Points;                // 0x28 [O] (NumPoints {x, y} pairs); [R] ctor; [U] input/render
    float MinPoint[2];               // 0x2C [O] t2Vector (x, y); [R] ctor copies *minPoint (sdl/sdr, 8 bytes); [U] input
                                     //       clamps, render scales by it (lwc1 0x2C/0x30)
    float MaxPoint[2];               // 0x34 [O] t2Vector (x, y); [R] ctor copies *maxPoint (sdl/sdr); [U] input, render
                                     //       (lwc1 0x34/0x38)
    int Slope;                       // 0x3C [O]; [R] ctor; [U] input: > 0 keeps y rising, < 0 falling, 0 free
    int IsEditMode;                  // 0x40 [O] (bool; retail word); [R] ctor = 0; [U] input toggles it (key 6),
                                     //       cGraphMenuItem_gainFocus clears it, preRender/render test it

    cGraphMenuItem(int numPoints, int xLockBits, int yLockBits, int slope, t2Vector* points, t2Vector* minPoint,
        t2Vector* maxPoint) __asm__("cGraphMenuItem_cGraphMenuItem");

    // The cMenuItem virtuals it overrides (cGraphMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cGraphMenuItem_input");
    virtual tRect preRender() __asm__("cGraphMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cGraphMenuItem_render");
    virtual void gainFocus(tMIGainFocus from) __asm__("cGraphMenuItem_gainFocus");

    // Methods bound to their retail symbols by asm labels.
    void setCaption(const char* value) __asm__("cGraphMenuItem_setCaption");
};

CHECK_OFFSET(cGraphMenuItem, Caption, 0x14);
CHECK_OFFSET(cGraphMenuItem, NumPoints, 0x18);
CHECK_OFFSET(cGraphMenuItem, XLock, 0x1C);
CHECK_OFFSET(cGraphMenuItem, YLock, 0x20);
CHECK_OFFSET(cGraphMenuItem, OnPoint, 0x24);
CHECK_OFFSET(cGraphMenuItem, Points, 0x28);
CHECK_OFFSET(cGraphMenuItem, MinPoint, 0x2C);
CHECK_OFFSET(cGraphMenuItem, MaxPoint, 0x34);
CHECK_OFFSET(cGraphMenuItem, Slope, 0x3C);
CHECK_OFFSET(cGraphMenuItem, IsEditMode, 0x40);
CHECK_SIZE(cGraphMenuItem, 0x44);
RETAIL_VTABLE_ALIAS("_vt$14cGraphMenuItem", "cGraphMenuItem_vtbl")

// cExpandMenuItemMenu (0x134): the inner menu of a cExpandMenuItem; it forwards onCommand / onChange to the item that
// owns it. [O] size 0x134; [R] embedded at cExpandMenuItem+0x18 with cExpandMenuItem::ItemRect at 0x14C. Base cMenu.
struct cExpandMenuItemMenu : cMenu {
    // inherited from cMenu (0x000-0x12F):
    //   NumItems 0x000 [O] cMenu::NumItems; [R] cMenu_cMenu; [U] cExpandMenuItem_preRender/render/setTitle
    //   FocusItem 0x004 [O] cMenu::FocusItem; [U] cExpandMenuItem_input
    //   TopItem 0x008 [O] cMenu::TopItem
    //   Items 0x00C [O] cMenu::Items; [U] cExpandMenuItem_input/preRender/render/setTitle
    //   MenuSys 0x124 [O] cMenu::MenuSys; [U] cExpandMenuItem_preRender copies the parent menu's into it
    //   DrawLayer 0x128 [O] cMenu::DrawLayer
    //   vptr 0x12C [R] cExpandMenuItem ctors store cExpandMenuItemMenu_vtbl (at item+0x144)
    cExpandMenuItem* Item;           // 0x130 [O]; [R] cExpandMenuItem ctors store the item (at item+0x148); [U]
                                     //       cExpandMenuItemMenu_onCommand/onChange call its entries 9/10

    // The cMenu virtuals it overrides (cExpandMenuItemMenu_vtbl slots, in order).
    virtual int onCommand(cMenuItem* item, int arg) __asm__("cExpandMenuItemMenu_onCommand");
    virtual void onChange(cMenuItem* item) __asm__("cExpandMenuItemMenu_onChange");
};

CHECK_OFFSET(cExpandMenuItemMenu, Item, 0x130);
CHECK_SIZE(cExpandMenuItemMenu, 0x134);
RETAIL_VTABLE_ALIAS("_vt$19cExpandMenuItemMenu", "cExpandMenuItemMenu_vtbl")

// cExpandMenuItem (0x5AC): a row that holds its own inner menu of rows, shown while it has the focus (title first).
// [O] size 0x5AC; [R] cARGBMenuItem's and cVectorMenuItem's own members start at 0x5AC. Base cMenuItem.
struct cExpandMenuItem : cMenuItem {
    // inherited from cMenuItem (0x00-0x13):
    //   Menu 0x000 [O] cMenuItem::Menu; [U] onCommand/onChange call Menu's entries 3/4;
    //   gainFocus/preRender read Menu->MenuSys
    //   Flags 0x004 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x008 [O] cMenuItem::ID; [R] = id or -1
    //   Arg 0x00C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x010 [R] cExpandMenuItem_vtbl (both ctors)
    cMenuItem* Title;                // 0x014 [O]; [R] ctors (title or 0); [U] setTitle, remAllItems; preRender/render compare
                                     //       rows with it
    cExpandMenuItemMenu ExpandMenu;  // 0x018 [O]; [R] ctors: cMenu_cMenu(this + 0x18), vtable at 0x144, Item at 0x148;
                                     //       destructor ~cMenu (_$_5cMenu(this + 0x18, 2)); [U] addItem/remItem/
                                     //       setFocus on it
    tRect ItemRect[70];              // 0x14C [O]; [U] preRender stores each row's rect (sq/lq at 0x14C + 16i), render
                                     //       draws each row in it

    cExpandMenuItem(int id, cMenuItem* title) __asm__("cExpandMenuItem_cExpandMenuItem");
    // The default constructor, as a method: its embedded menu is built by hand (cMenu_cMenu, then the vptr), as
    // retail does; g++'s implicit member construction keeps &ExpandMenu in a register.
    void* cExpandMenuItem1() __asm__("cExpandMenuItem_cExpandMenuItem1");

    // The cMenuItem virtuals it overrides (cExpandMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cExpandMenuItem_input");
    virtual tRect preRender() __asm__("cExpandMenuItem_preRender");
    virtual void render(tRect* rect) __asm__("cExpandMenuItem_render");
    virtual void gainFocus(tMIGainFocus from) __asm__("cExpandMenuItem_gainFocus");
    virtual void loseFocus() __asm__("cExpandMenuItem_loseFocus");
    virtual void zeroValue() __asm__("cExpandMenuItem_zeroValue");
    virtual int onCommand(cMenuItem* item, int arg) __asm__("cExpandMenuItem_onCommand");
    virtual void onChange(cMenuItem* item) __asm__("cExpandMenuItem_onChange");

    // Methods bound to their retail symbols by asm labels.
    void addItem(cMenuItem* item, int index) __asm__("cExpandMenuItem_addItem__FPvT0");
    void remItem(int index) __asm__("cExpandMenuItem_remItem");
    void remAllItems() __asm__("cExpandMenuItem_remAllItems");
    void setTitle(cMenuItem* item) __asm__("cExpandMenuItem_setTitle");
};

CHECK_OFFSET(cExpandMenuItem, Title, 0x014);
CHECK_OFFSET(cExpandMenuItem, ExpandMenu, 0x018);
CHECK_OFFSET(cExpandMenuItem, ItemRect, 0x14C);
CHECK_SIZE(cExpandMenuItem, 0x5AC);
RETAIL_VTABLE_ALIAS("_vt$15cExpandMenuItem", "cExpandMenuItem_vtbl")

// cARGBMenuItem (0x65C): an expandable row that edits a tARGB: a title row with a swatch and one cColorMenuItem per
// channel. [O] size 0x65C; [R] embedding stride 0x65C (debugmenu's colour lists); the destructor's last member is
// Title at 0x640. Base cExpandMenuItem (itself on cMenuItem).
struct cARGBMenuItem : cExpandMenuItem {
    // inherited from cExpandMenuItem (0x000-0x5AB), with its cMenuItem base (0x000-0x013):
    //   Menu 0x000 [O] cMenuItem::Menu
    //   Flags 0x004 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x008 [O] cMenuItem::ID; [R] = id
    //   Arg 0x00C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x010 [R] cARGBMenuItem_vtbl (ctor, after cExpandMenuItem's)
    //   Title 0x014 [O] cExpandMenuItem::Title; [R] = &this->TitleItem (the expand ctor's title)
    //   ExpandMenu 0x018 [O] cExpandMenuItem::ExpandMenu; [R] destructor ~cMenu (_$_5cMenu(this + 0x18, 2))
    //   ItemRect 0x14C [O] cExpandMenuItem::ItemRect
    tARGB* Color;                    // 0x5AC [O]; [R] ctor
    cColorMenuItem Alpha;            // 0x5B0 [O]; [R] ctor cColorMenuItem_cColorMenuItem(this + 0x5B0, color, 0), dtor
    cColorMenuItem Red;              // 0x5D4 [O]; [R] ctor (channel 1), dtor
    cColorMenuItem Green;            // 0x5F8 [O]; [R] ctor (channel 2), dtor
    cColorMenuItem Blue;             // 0x61C [O]; [R] ctor (channel 3), dtor
    cRGBTitleMenuItem TitleItem;     // 0x640 [O] cARGBMenuItem::Title (renamed: the base already has a Title); [R] ctor,
                                     //       dtor; [P] setCaption writes TitleItem.Caption (sw 0x658; retail
                                     //       cARGBMenuItem_setCaption)

    cARGBMenuItem(int id, const char* caption, tARGB* color) __asm__("cARGBMenuItem_cARGBMenuItem");

    // The cExpandMenuItem virtuals it overrides (cARGBMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cARGBMenuItem_input__FPv");

    // Methods bound to their retail symbols by asm labels.
    void setCaption(const char* value) __asm__("cARGBMenuItem_setCaption");
};

CHECK_OFFSET(cARGBMenuItem, Color, 0x5AC);
CHECK_OFFSET(cARGBMenuItem, Alpha, 0x5B0);
CHECK_OFFSET(cARGBMenuItem, Red, 0x5D4);
CHECK_OFFSET(cARGBMenuItem, Green, 0x5F8);
CHECK_OFFSET(cARGBMenuItem, Blue, 0x61C);
CHECK_OFFSET(cARGBMenuItem, TitleItem, 0x640);
CHECK_SIZE(cARGBMenuItem, 0x65C);
RETAIL_VTABLE_ALIAS("_vt$13cARGBMenuItem", "cARGBMenuItem_vtbl")

// cVectorMenuItem (0x674): an expandable row that edits a t3Vector: a title row and one cFloatMenuItem per component,
// optionally kept normalised. [O] size 0x674; [R] the constructor's last member, Normalize, is at 0x670; no retail
// embedding. Base cExpandMenuItem (itself on cMenuItem).
struct cVectorMenuItem : cExpandMenuItem {
    // inherited from cExpandMenuItem (0x000-0x5AB), with its cMenuItem base (0x000-0x013):
    //   Menu 0x000 [O] cMenuItem::Menu
    //   Flags 0x004 [O] cMenuItem::Flags; [R] = 1 (base ctor)
    //   ID 0x008 [O] cMenuItem::ID; [R] = id
    //   Arg 0x00C [O] cMenuItem::Arg; [R] = 0
    //   vptr 0x010 [R] cVectorMenuItem_vtbl (ctor, after cExpandMenuItem's)
    //   Title 0x014 [O] cExpandMenuItem::Title; [R] = &this->TitleItem (the expand ctor's title)
    //   ExpandMenu 0x018 [O] cExpandMenuItem::ExpandMenu; [R] destructor ~cMenu (_$_5cMenu(this + 0x18, 2))
    //   ItemRect 0x14C [O] cExpandMenuItem::ItemRect
    t3Vector* Vector;                // 0x5AC [O]; [R] ctor
    float Min;                       // 0x5B0 [O]; no retail access seen (the ctor passes min/max straight to X, Y, Z)
    float Max;                       // 0x5B4 [O]; no retail access seen
    cFloatMenuItem X;                // 0x5B8 [O]; [R] ctor cFloatMenuItem_cFloatMenuItem(this + 0x5B8, 0, &v->x, ...), dtor;
                                     //       [U] input reads Value/ValueScale/ValueOffset (0x5D0/0x5DC/0x5E0)
    cFloatMenuItem Y;                // 0x5EC [O]; [R] ctor, dtor; [U] input
    cFloatMenuItem Z;                // 0x620 [O]; [R] ctor, dtor; [U] input
    cVectorTitleMenuItem TitleItem;  // 0x654 [O] cVectorMenuItem::Title (renamed: the base already has a Title); [R] ctor,
                                     //       dtor; [P] setCaption writes TitleItem.Caption (sw 0x66C; retail
                                     //       cVectorMenuItem_setCaption)
    int Normalize;                   // 0x670 [O] (bool; retail word); [R] ctor = 0; [U] input renormalises the vector when set

    cVectorMenuItem(int id, t3Vector* vector, const char* caption, float minValue, float maxValue)
        __asm__("cVectorMenuItem_cVectorMenuItem");

    // The cExpandMenuItem virtuals it overrides (cVectorMenuItem_vtbl slots, in order).
    virtual int input() __asm__("cVectorMenuItem_input");

    // Methods bound to their retail symbols by asm labels.
    void setCaption(const char* value) __asm__("cVectorMenuItem_setCaption");
};

CHECK_OFFSET(cVectorMenuItem, Vector, 0x5AC);
CHECK_OFFSET(cVectorMenuItem, Min, 0x5B0);
CHECK_OFFSET(cVectorMenuItem, Max, 0x5B4);
CHECK_OFFSET(cVectorMenuItem, X, 0x5B8);
CHECK_OFFSET(cVectorMenuItem, Y, 0x5EC);
CHECK_OFFSET(cVectorMenuItem, Z, 0x620);
CHECK_OFFSET(cVectorMenuItem, TitleItem, 0x654);
CHECK_OFFSET(cVectorMenuItem, Normalize, 0x670);
CHECK_SIZE(cVectorMenuItem, 0x674);
RETAIL_VTABLE_ALIAS("_vt$15cVectorMenuItem", "cVectorMenuItem_vtbl")

// cErrorMenu (0x17C): a menu that shows an error text and a button that closes it. [O] size 0x17C; [R] its rows at
// 0x130/0x14C/0x164 (ctors and the destructor, util/all_in_one_util's cErrorMenu__cErrorMenu). Vtable cErrorMenu_vtbl.
// Base cMenu.
struct cErrorMenu : cMenu {
    // inherited from cMenu (0x000-0x12F):
    //   NumItems 0x000 [O] cMenu::NumItems; [R] cMenu_cMenu
    //   FocusItem 0x004 [O] cMenu::FocusItem; [R] cMenu_cMenu
    //   TopItem 0x008 [O] cMenu::TopItem; [R] cMenu_cMenu
    //   Items 0x00C [O] cMenu::Items; [U] cMenu_addItem (the three rows)
    //   MenuSys 0x124 [O] cMenu::MenuSys; [R] cMenu_cMenu
    //   DrawLayer 0x128 [O] cMenu::DrawLayer
    //   vptr 0x12C [R] both ctors store cErrorMenu_vtbl
    cNullMenuItem Error;             // 0x130 [O]; [R] ctors cNullMenuItem_cNullMenuItem(this + 0x130, text), dtor
    cSpaceMenuItem Space;            // 0x14C [O]; [R] ctors (space 10 or 30), dtor
    cPopMenuItem Ok;                 // 0x164 [O]; [R] ctors cPopMenuItem_cPopMenuItem(this + 0x164, caption), dtor

    cErrorMenu() __asm__("cErrorMenu_cErrorMenu");
    cErrorMenu(const char* text, const char* okText) __asm__("cErrorMenu_cErrorMenu1");

};

CHECK_OFFSET(cErrorMenu, Error, 0x130);
CHECK_OFFSET(cErrorMenu, Space, 0x14C);
CHECK_OFFSET(cErrorMenu, Ok, 0x164);
CHECK_SIZE(cErrorMenu, 0x17C);
RETAIL_VTABLE_ALIAS("_vt$10cErrorMenu", "cErrorMenu_vtbl")

extern char* ColorNames[];
extern tARGB kBoxSelectedColor;
extern tARGB kBoxUnselectedColor;
extern void* cExpandMenuItem_vtbl[];
extern void* cExpandMenuItemMenu_vtbl[];

extern "C" cBXString prettyFloat(float value);
extern "C" void drawTexturedScreenQuad(tBxVertex* quadVerts, float* screenRect, float* texRect);

#endif /* UTIL_MENU_H */
