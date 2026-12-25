#include "common.h"
#include "ui/uithing.h"
#include "util/consoleconfig.h"
#include "util/menu.h"
#include "util/bxmemcard.h"
#include "util/bxps2memcard.h"
#include "util/menusys.h"
#include "animation/gameanimmap.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

INCLUDE_ASM("util/all_in_one_util", func_002D2988);

//100%
INCLUDE_ASM("util/all_in_one_util", cMemCard__cMemCard);
#ifdef SKIP_ASM
/**
 * Destroys a memory-card object of the base class: stores the base vtable cMemCard_vtbl back and frees the object when
 * bit 0 of @p flags is set. Retail's out-of-line copy of the inline ~cMemCard (util/bxmemcard.h; slot 1 of
 * cMemCard_vtbl).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cMemCard__cMemCard(cMemCard* self, int flags) {
    self->cMemCard::~cMemCard();
    if (flags & 1) operator_delete((int*)self);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", IsDeviceChanged__8cMemCardi);
#ifdef SKIP_ASM
/**
 * Tells whether a port's card changed: the base class always says true (the port is unused).
 *
 * It is word 53 (slot 26) of both cMemCard_vtbl (the base memory-card vtable) and cPS2MemCard_vtbl, which does not
 * override it.
 *
 * @return true
 */
bool cMemCard::IsDeviceChanged(int)
{
    return true;
}
#endif

/**
 * Does nothing (the port is unused).
 *
 * It is word 55 (slot 27) of both cMemCard_vtbl (the base memory-card vtable) and cPS2MemCard_vtbl.
 */
void cMemCard::ClearDeviceChanges(int)
{
}

/**
 * Does nothing.
 *
 * It is word 57 (slot 28) of both cMemCard_vtbl (the base memory-card vtable) and cPS2MemCard_vtbl.
 */
void cMemCard::SetAllDevicesChanged()
{
}

//100%
INCLUDE_ASM("util/all_in_one_util", FileExistsError__8cMemCard);
#ifdef SKIP_ASM
/**
 * Tells whether the last card operation failed because the file exists: the base class always says false.
 *
 * It is word 149 (slot 74) of cMemCard_vtbl, the base memory-card vtable; cPS2MemCard_vtbl overrides that slot with
 * cPS2MemCard::FileExistsError.
 *
 * @return false
 */
bool cMemCard::FileExistsError()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", GetDevice__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the memory-card port the card object works on.
 *
 * An out-of-line inline (virtual slot 4): the whole body is `return mDevice;`.
 *
 * @return mDevice (0 or 1)
 */
int cPS2MemCard::GetDevice()
{
    return (mDevice);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", IsInvalid1__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tells whether the card in the current port (mDevice) is not a PS2 memory card: calls the card's virtual slot 48 (word
 * 97, cPS2MemCard::IsInvalid) with mDevice.
 *
 * It is word 99 (slot 49) of cPS2MemCard_vtbl.
 *
 * @return IsInvalid(mDevice)
 */
bool cPS2MemCard::IsInvalid1()
{
    return IsInvalid(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", IsAvailable1__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tells whether the card in the current port (mDevice) is usable: calls the card's virtual slot 52 (word 105,
 * cPS2MemCard::IsAvailable) with mDevice.
 *
 * It is word 107 (slot 53) of cPS2MemCard_vtbl.
 *
 * @return IsAvailable(mDevice)
 */
bool cPS2MemCard::IsAvailable1()
{
    return IsAvailable(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", IsActionable__11cPS2MemCardi);
#ifdef SKIP_ASM
/**
 * Tells whether the card in a port is ready for use.
 *
 * Through the card's own cMemCard virtuals, with port @p x: not IsInvalid (slot 48, word 97, cPS2MemCard::IsInvalid), not
 * IsDamaged (slot 50, word 101, cPS2MemCard::IsDamaged, which always returns 0), IsFormatted1 (slot 56, word 113,
 * cPS2MemCard::IsFormatted1) and IsAvailable (slot 52, word 105, cPS2MemCard::IsAvailable). It is word 109 (slot 54) of
 * cPS2MemCard_vtbl, cMemCard::IsActionable; the profile and options screens call it before using a card.
 *
 * @param x  the port (0 or 1)
 * @return true when every test passes
 */
bool cPS2MemCard::IsActionable(int x)
{
    return !IsInvalid(x) && !IsDamaged(x) && IsFormatted1(x) && IsAvailable(x);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", IsFormatted__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tells whether the card in the current port (mDevice) is formatted: calls the card's virtual slot 56 (word 113,
 * cPS2MemCard::IsFormatted1) with mDevice.
 *
 * It is word 111 (slot 55) of cPS2MemCard_vtbl, cMemCard::IsFormatted.
 *
 * @return IsFormatted1(mDevice)
 */
bool cPS2MemCard::IsFormatted()
{
    return IsFormatted1(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", func_002D3920);
#ifdef SKIP_ASM
/**
 * Tells whether the current port holds the wrong kind of device: never on PS2 (word 119, slot 59 of cPS2MemCard_vtbl,
 * cMemCard::IsWrongDevice).
 *
 * @return false
 */
bool cPS2MemCard::IsWrongDevice()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", func_002D3928);
#ifdef SKIP_ASM
/**
 * Tells whether a port holds the wrong kind of device: never on PS2 (word 121, slot 60 of cPS2MemCard_vtbl,
 * cMemCard::IsWrongDevice1; the port is unused).
 *
 * @return false
 */
bool cPS2MemCard::IsWrongDevice1(int)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", CardChanged__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Tells whether the card in the current port has changed: calls CardChanged(mDevice) (cPS2MemCard::CardChanged, a
 * direct call).
 *
 * It is word 127 (slot 63) of cPS2MemCard_vtbl, cMemCard::CardChanged.
 *
 * @return CardChanged(mDevice)
 */
bool cPS2MemCard::CardChanged()
{
    return CardChanged(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", GetStatus__11cPS2MemCardPUs);
#ifdef SKIP_ASM
/**
 * Writes the status line of the card in the current port: calls GetStatus(mDevice, @p outText)
 * (cPS2MemCard::GetStatus, a direct call).
 *
 * It is word 129 (slot 64) of cPS2MemCard_vtbl, cMemCard::GetStatus.
 *
 * @param outText  the 16-bit text buffer
 */
void cPS2MemCard::GetStatus(unsigned short* outText)
{
    GetStatus(mDevice, outText);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", GetMaxFiles__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the number of save-file slots, mMaxFiles (6 after a reset).
 *
 * It is word 137 (slot 68) of cPS2MemCard_vtbl.
 *
 * @return mMaxFiles
 */
int cPS2MemCard::GetMaxFiles()
{
    return (mMaxFiles);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", GetMaxDevices__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns 2, the number of memory-card ports.
 *
 * It is word 139 (slot 69) of cPS2MemCard_vtbl.
 *
 * @return 2
 */
int cPS2MemCard::GetMaxDevices()
{
    return 2;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", GetDeviceNameRaw__11cPS2MemCardiPUsi);
#ifdef SKIP_ASM
/**
 * Passes its three arguments on to the card's GetDeviceName (slot 70, word 141, cPS2MemCard::GetDeviceName).
 *
 * The PS2 card has no custom device names (slot 72 returns 0), so its raw name is its display name;
 * cPS2MemCard::GetDeviceName reads only the port and the buffer. It is word 143 (slot 71) of cPS2MemCard_vtbl,
 * cMemCard::GetDeviceNameRaw.
 *
 * @param device  the port
 * @param dst  the 16-bit buffer for the name
 * @param dstLen  the buffer's length, passed on
 */
void cPS2MemCard::GetDeviceNameRaw(int device, unsigned short* dst, int dstLen)
{
    GetDeviceName(device, dst, dstLen);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", func_002D39A8);
#ifdef SKIP_ASM
/**
 * Tells whether the card has custom device names: no on PS2 (word 145, slot 72 of cPS2MemCard_vtbl,
 * cMemCard::HasCustomDeviceName).
 *
 * @return false
 */
bool cPS2MemCard::HasCustomDeviceName()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", IsFileInfoValid__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns mFileInfoValid, the outcome flag of the last card operation (cPS2MemCard::Update sets it to 0 or 1).
 *
 * It is word 151 (slot 75) of cPS2MemCard_vtbl.
 *
 * @return mFileInfoValid
 */
bool cPS2MemCard::IsFileInfoValid()
{
    return mFileInfoValid;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", GetLastError1__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the last libmc result of the current port: calls GetLastError(mDevice) (cPS2MemCard::GetLastError, a direct
 * call). Nothing in the build calls it.
 *
 * @return GetLastError(mDevice)
 */
int cPS2MemCard::GetLastError1()
{
    return GetLastError(mDevice);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", GetState__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the memory card's state word mState (+4).
 *
 * Nothing in the build calls it.
 *
 * @return mState
 */
int cPS2MemCard::GetState()
{
    return (mState);
}
#endif

/**
 * Does nothing. Nothing in the build references it.
 */
extern "C" void cPS2MemCard_UnMount(void) {
}

//100%
INCLUDE_ASM("util/all_in_one_util", GetNumDirTable__C11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns the number of directory entries read from the card, mNumDirTable (+0x54).
 *
 * Nothing in the build calls it.
 *
 * @return mNumDirTable
 */
int cPS2MemCard::GetNumDirTable() const
{
    return (mNumDirTable);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", GetResult__11cPS2MemCard);
#ifdef SKIP_ASM
/**
 * Returns cPS2MemCard::mcResult, the static word where the memory-card code keeps the last libmc result.
 *
 * Nothing in the build calls it.
 *
 * @return cPS2MemCard::mcResult
 */
int cPS2MemCard::GetResult() {
    return cPS2MemCard::mcResult;
}
#endif

/**
 * Does nothing: the base menu item's word 17 (slot 8), which the menu-item vtables without an override share.
 *
 * cIntMenuItem_vtbl, cFloatMenuItem_vtbl and cCharMenuItem_vtbl put their own functions in that slot.
 */
extern "C" void cMenuItem_zeroValue(void) {
}

//100%
INCLUDE_ASM("util/all_in_one_util", setID__9cMenuItemi);
#ifdef SKIP_ASM
/**
 * Sets a menu item's ID (+8).
 *
 * @param itemId  the new ID
 */
void cMenuItem::setID(int itemId)
{
    ID = itemId;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getID__9cMenuItem);
#ifdef SKIP_ASM
/**
 * Returns a menu item's ID (+8).
 *
 * @return the ID
 */
int cMenuItem::getID()
{
    return (ID);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setArg__9cMenuItemPv);
#ifdef SKIP_ASM
/**
 * Sets a menu item's Arg word (+0xC).
 *
 * @param itemArg  the new value
 */
void cMenuItem::setArg(void* itemArg)
{
    Arg = itemArg;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getArg__9cMenuItem);
#ifdef SKIP_ASM
/**
 * Returns a menu item's Arg word (+0xC).
 *
 * @return Arg
 */
void* cMenuItem::getArg()
{
    return Arg;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getMenu__9cMenuItem);
#ifdef SKIP_ASM
/**
 * Returns the menu a menu item belongs to (Menu, +0; cMenu::addItem fills it).
 *
 * @return the menu
 */
cMenu* cMenuItem::getMenu()
{
    return Menu;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getItem__5cMenui);
#ifdef SKIP_ASM
/**
 * Returns one of a menu's items: Items[@p itemIndex] (+0xC + 4 * index). The index is not checked.
 *
 * @param itemIndex  the item index
 * @return the item
 */
cMenuItem* cMenu::getItem(int itemIndex)
{
    return Items[itemIndex];
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getNumItems__5cMenu);
#ifdef SKIP_ASM
/**
 * Returns the number of items in a menu (NumItems, +0).
 *
 * @return NumItems
 */
int cMenu::getNumItems()
{
    return NumItems;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getMenuSys__5cMenu);
#ifdef SKIP_ASM
/**
 * Returns the menu system that shows a menu (MenuSys, +0x124; cMenu::onGainFocus sets it).
 *
 * @return MenuSys
 */
cMenuSys* cMenu::getMenuSys()
{
    return MenuSys;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getFont__5cMenu);
#ifdef SKIP_ASM
/**
 * Returns the font of a menu's menu system: the word at +0x58 of MenuSys (+0x124).
 *
 * @return the font
 */
cFont* cMenu::getFont()
{
    return MenuSys->Font;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getFont__9cMenuItem);
#ifdef SKIP_ASM
/**
 * Returns the font of the menu system that shows a menu item: the word at +0x58 of the MenuSys (+0x124) of the item's
 * Menu (+0).
 *
 * @return the font
 */
cFont* cMenuItem::getFont()
{
    return Menu->MenuSys->Font;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cBoolMenuItem__cBoolMenuItem);
#ifdef SKIP_ASM
extern "C" void cMenuItem__cMenuItem(int, int) __asm__("_$_9cMenuItem");

/**
 * Destroys an on/off menu item: passes the object and the destructor flags on to cMenuItem__cMenuItem.
 *
 * It is word 3 (slot 1) of cBoolMenuItem_vtbl.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cBoolMenuItem__cBoolMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cBoolMenuItem_setValue);
#ifdef SKIP_ASM
/**
 * Sets the flag an on/off menu item toggles (the flag pointer, +0x20).
 *
 * @param value  the flag's address
 */
void cBoolMenuItem::setValue(int* value)
{
    Flag = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__13cBoolMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets an on/off menu item's caption (+0x14).
 *
 * @param value  the caption text
 */
void cBoolMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cEnumMenuItem__cEnumMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a list-choice menu item: passes the object and the destructor flags on to cMenuItem__cMenuItem.
 *
 * It is word 3 (slot 1) of cEnumMenuItem_vtbl.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cEnumMenuItem__cEnumMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setEnumTags__13cEnumMenuItemiPC11tCFMEnumTag);
#ifdef SKIP_ASM
/**
 * Sets the entries a list-choice menu item offers: the entry count (+0x18) and the table of {name, value} entries
 * (+0x1C).
 *
 * @param numTags  the number of entries
 * @param tagTable  the entries, 8 bytes each
 */
void cEnumMenuItem::setEnumTags(int numTags, const tCFMEnumTag* tagTable)
{
    NumTags = numTags;
    Tags = tagTable;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setEnum__13cEnumMenuItemPi);
#ifdef SKIP_ASM
/**
 * Sets the int a list-choice menu item sets (the value pointer, +0x20).
 *
 * @param value  the int's address
 */
void cEnumMenuItem::setEnum(int* value)
{
    Enum = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__13cEnumMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a list-choice menu item's caption (+0x14).
 *
 * @param value  the caption text
 */
void cEnumMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getCaption__C13cEnumMenuItem);
#ifdef SKIP_ASM
/**
 * Returns a list-choice menu item's caption (+0x14).
 *
 * @return the caption
 */
const char* cEnumMenuItem::getCaption() const
{
    return Caption;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cSubMenuItem__cSubMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a sub-menu item (a menu entry that opens another menu) through the base cMenuItem destructor.
 *
 * It restores cMenuItem's vtable and frees the object when bit 0 of the flags is set.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cSubMenuItem__cSubMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setMenu__12cSubMenuItemP5cMenu);
#ifdef SKIP_ASM
/**
 * Sets the sub-menu a sub-menu item opens (+0x18).
 *
 * @param value  the sub-menu
 */
void cSubMenuItem::setMenu(cMenu* value)
{
    Sub = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getSubMenu__12cSubMenuItem);
#ifdef SKIP_ASM
/**
 * Returns the sub-menu a sub-menu item opens (+0x18).
 *
 * @return the sub-menu
 */
cMenu* cSubMenuItem::getSubMenu()
{
    return Sub;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cPopMenuItem__cPopMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a "back" menu item: passes the object and the destructor flags on to cMenuItem__cMenuItem.
 *
 * It is word 3 (slot 1) of cPopMenuItem_vtbl.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cPopMenuItem__cPopMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__12cPopMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a "back" menu item's caption (+0x14).
 *
 * @param value  the caption text
 */
void cPopMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cCommandMenuItem__cCommandMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a command menu item: passes the object and the destructor flags on to cMenuItem__cMenuItem.
 *
 * It is word 3 (slot 1) of cCommandMenuItem_vtbl.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cCommandMenuItem__cCommandMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setStateText__16cCommandMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a command menu item's state text (+0x18), shown next to its caption.
 *
 * @param value  the text
 */
void cCommandMenuItem::setStateText(const char* value)
{
    State = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__16cCommandMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a command menu item's caption (+0x14).
 *
 * @param value  the caption text
 */
void cCommandMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getCaption__C16cCommandMenuItem);
#ifdef SKIP_ASM
/**
 * Returns a command menu item's caption (+0x14).
 *
 * @return the caption
 */
const char* cCommandMenuItem::getCaption() const
{
    return Caption;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setData__16cCommandMenuItemPv);
#ifdef SKIP_ASM
/**
 * Sets a command menu item's data word (+0x20).
 *
 * @param value  the data
 */
void cCommandMenuItem::setData(void* value)
{
    Data = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getData__16cCommandMenuItem);
#ifdef SKIP_ASM
/**
 * Returns a command menu item's data word (+0x20).
 *
 * @return the data
 */
void* cCommandMenuItem::getData()
{
    return Data;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cCallbackMenuItem__cCallbackMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a callback menu item: passes the object and the destructor flags on to cMenuItem__cMenuItem.
 *
 * It is word 3 (slot 1) of cCallbackMenuItem_vtbl.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cCallbackMenuItem__cCallbackMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__17cCallbackMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a callback menu item's caption (+0x14).
 *
 * @param value  the caption text
 */
void cCallbackMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getCaption__C17cCallbackMenuItem);
#ifdef SKIP_ASM
/**
 * Returns a callback menu item's caption (+0x14).
 *
 * @return the caption
 */
const char* cCallbackMenuItem::getCaption() const
{
    return Caption;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cNullMenuItem__cNullMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a null (empty) debug menu item: only the cMenuItem destructor, called with the same object and flags.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cNullMenuItem__cNullMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__13cNullMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a text-only menu item's text (+0x14).
 *
 * @param value  the text
 */
void cNullMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setStateText__13cNullMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Stores a text pointer at +0x18 of a text-only menu item (cNullMenuItem::cNullMenuItem does not set this word).
 *
 * @param value  the text
 */
void cNullMenuItem::setStateText(const char* value)
{
    State = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cSpaceMenuItem__cSpaceMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a spacer debug menu item: only the cMenuItem destructor, called with the same object and flags.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cSpaceMenuItem__cSpaceMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cCharMenuItem__cCharMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a signed-byte menu item: passes the object and the destructor flags on to cMenuItem__cMenuItem.
 *
 * It is word 3 (slot 1) of cCharMenuItem_vtbl.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cCharMenuItem__cCharMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cCharMenuItem_setValue);
#ifdef SKIP_ASM
/**
 * Sets the signed byte a signed-byte menu item edits (the value pointer, +0x18).
 *
 * @param value  the byte's address
 */
void cCharMenuItem::setValue(signed char* value)
{
    Value = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__13cCharMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a signed-byte menu item's caption (+0x14).
 *
 * @param value  the caption text
 */
void cCharMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cIntMenuItem__cIntMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys an integer menu item through the base cMenuItem destructor.
 *
 * It restores cMenuItem's vtable and frees the object when bit 0 of the flags is set.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cIntMenuItem__cIntMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setValue__12cIntMenuItemPi);
#ifdef SKIP_ASM
/**
 * Sets the int an int menu item edits (the variable's address, +0x18).
 *
 * @param value  the int's address
 */
void cIntMenuItem::setValue(int* value)
{
    Value = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__12cIntMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets an int menu item's caption (+0x14).
 *
 * @param value  the caption text
 */
void cIntMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cFloatMenuItem__cFloatMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a float menu item through the base cMenuItem destructor.
 *
 * It restores cMenuItem's vtable and frees the object when bit 0 of the flags is set.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cFloatMenuItem__cFloatMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setValue__14cFloatMenuItemPf);
#ifdef SKIP_ASM
/**
 * Sets the float a float menu item edits (the variable's address, +0x18).
 *
 * @param value  the float's address
 */
void cFloatMenuItem::setValue(float* value)
{
    Value = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setMinMax__14cFloatMenuItemff);
#ifdef SKIP_ASM
/**
 * Sets a float menu item's range: minimum (+0x1C) and maximum (+0x20).
 *
 * @param fparg0  the minimum
 * @param fparg1  the maximum
 */
void cFloatMenuItem::setMinMax(float fparg0, float fparg1)
{
    Min = fparg0;
    Max = fparg1;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__14cFloatMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a float menu item's caption (+0x14).
 *
 * @param value  the caption text
 */
void cFloatMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setValueScale__14cFloatMenuItemff);
#ifdef SKIP_ASM
/**
 * Sets how a float menu item shows its value: the display scale (+0x24) and offset (+0x28); the item shows scale *
 * value + offset.
 *
 * @param fparg0  the scale
 * @param fparg1  the offset
 */
void cFloatMenuItem::setValueScale(float fparg0, float fparg1)
{
    ValueScale = fparg0;
    ValueOffset = fparg1;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setValue1__14cFloatMenuItemf);
#ifdef SKIP_ASM
/**
 * Writes a new value into the float a float menu item edits (through the value pointer, +0x18).
 *
 * The value is stored as given, without the display scale and offset.
 *
 * @param fparg0  the new value
 */
void cFloatMenuItem::setValue1(float fparg0)
{
    *(Value) = fparg0;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", getValue__14cFloatMenuItem);
#ifdef SKIP_ASM
/**
 * Returns a float menu item's value as displayed: scale (+0x24) * the edited float (through +0x18) + offset (+0x28).
 *
 * @return the displayed value
 */
float cFloatMenuItem::getValue()
{
    return ((ValueScale) * *(Value)) + (ValueOffset);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cAngleMenuItem__cAngleMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys an angle menu item through the base cMenuItem destructor.
 *
 * It restores cMenuItem's vtable and frees the object when bit 0 of the flags is set.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cAngleMenuItem__cAngleMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setValue__14cAngleMenuItemPf);
#ifdef SKIP_ASM
/**
 * Sets the float an angle menu item edits (the value pointer, +0x18).
 *
 * @param value  the float's address
 */
void cAngleMenuItem::setValue(float* value)
{
    Value = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setMinMax__14cAngleMenuItemff);
#ifdef SKIP_ASM
/**
 * Sets an angle menu item's range: minimum (+0x1C) and maximum (+0x20).
 *
 * @param fparg0  the minimum
 * @param fparg1  the maximum
 */
void cAngleMenuItem::setMinMax(float fparg0, float fparg1)
{
    Min = fparg0;
    Max = fparg1;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__14cAngleMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets an angle menu item's caption (+0x14).
 *
 * @param value  the caption text
 */
void cAngleMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cTextMenuItem__cTextMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a text-entry menu item: passes the object and the destructor flags on to cMenuItem__cMenuItem.
 *
 * It is word 3 (slot 1) of cTextMenuItem_vtbl.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cTextMenuItem__cTextMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cTextMenuItem_gettext);
#ifdef SKIP_ASM
/**
 * Returns a text-entry menu item's text: the address of its 16-byte buffer (+0x18).
 *
 * @param menuItem  the text-entry item
 * @return the buffer address
 */
extern "C" int cTextMenuItem_gettext(int menuItem) {
    return menuItem + 0x18;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cTextMenuItem_settext);
#ifdef SKIP_ASM
extern "C" int strncat_3D48(char*, int, int) __asm__("strncat");
/**
 * Sets a text-entry menu item's text: clears the 16-byte buffer at +0x18 and copies @p text into it with strncat
 * (at most 15 characters).
 *
 * @param text  the new text
 * @return what strncat returns
 */
int cTextMenuItem::settext(int text)
{
    char *textBuf = Text;
    *textBuf = 0;
    return strncat_3D48(textBuf, text, 0xF);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cColorMenuItem__cColorMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a colour-channel menu item through the base cMenuItem destructor, called with the same object and flags.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cColorMenuItem__cColorMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cExpandMenuItemMenu__cExpandMenuItemMenu);
#ifdef SKIP_ASM
extern "C" void cMenu__cMenu(int, int) __asm__("_$_5cMenu");

/**
 * Destroys an expand-menu-item menu through the base cMenu destructor.
 *
 * @param menu  the menu
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cExpandMenuItemMenu__cExpandMenuItemMenu(int menu, int flags) {
    cMenu__cMenu(menu, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cExpandMenuItem__cExpandMenuItem);
#ifdef SKIP_ASM
extern void cMenuItem__cMenuItem_3DB0(int, int) __asm__("_$_9cMenuItem");

/**
 * Destroys an expand menu item: its embedded sub-menu, then the cMenuItem base.
 *
 * Runs cMenu__cMenu() on the menu at offset 0x18 with flags 2 (no free), then cMenuItem__cMenuItem().
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed to cMenuItem__cMenuItem(); bit 0 set frees the item's memory
 */
extern "C" void cExpandMenuItem__cExpandMenuItem(int menuItem, int flags) {
    cMenu__cMenu(menuItem + 0x18, 2);
    cMenuItem__cMenuItem_3DB0(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cRGBTitleMenuItem__cRGBTitleMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a coloured-title debug menu item: only the cMenuItem destructor, called with the same object and flags.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cRGBTitleMenuItem__cRGBTitleMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__17cRGBTitleMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets the title text of a colour editor's title row (+0x18).
 *
 * @param value  the title text
 */
void cRGBTitleMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cARGBMenuItem__cARGBMenuItem);
#ifdef SKIP_ASM
extern void cMenuItem__cMenuItem_3E20(int, int) __asm__("_$_9cMenuItem");

/**
 * Destroys a colour (ARGB) debug-menu item: its five channel items and embedded menu, then the cMenuItem
 * base.
 *
 * @param menuItem  the menu item
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cARGBMenuItem__cARGBMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem_3E20(menuItem + 1600, 2);
    cMenuItem__cMenuItem_3E20(menuItem + 1564, 2);
    cMenuItem__cMenuItem_3E20(menuItem + 1528, 2);
    cMenuItem__cMenuItem_3E20(menuItem + 1492, 2);
    cMenuItem__cMenuItem_3E20(menuItem + 1456, 2);
    cMenu__cMenu(menuItem + 0x18, 2);
    cMenuItem__cMenuItem_3E20(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__13cARGBMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a colour editor menu item's caption: the title text (+0x18) of its embedded title row (+0x640), i.e. +0x658.
 *
 * @param value  the caption text
 */
void cARGBMenuItem::setCaption(const char* value)
{
    TitleItem.Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cVectorTitleMenuItem__cVectorTitleMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a vector title menu item: passes the object and the destructor flags on to cMenuItem__cMenuItem.
 *
 * It is word 3 (slot 1) of cVectorTitleMenuItem_vtbl.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cVectorTitleMenuItem__cVectorTitleMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__20cVectorTitleMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a vector title menu item's caption (+0x18).
 *
 * @param value  the caption text
 */
void cVectorTitleMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cVectorMenuItem__cVectorMenuItem);
#ifdef SKIP_ASM
extern void cMenuItem__cMenuItem_3ED0(int, int) __asm__("_$_9cMenuItem");

/**
 * Destroys a vector debug-menu item: its four component items and embedded menu, then the cMenuItem base.
 *
 * @param menuItem  the menu item
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cVectorMenuItem__cVectorMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem_3ED0(menuItem + 1620, 2);
    cMenuItem__cMenuItem_3ED0(menuItem + 1568, 2);
    cMenuItem__cMenuItem_3ED0(menuItem + 1516, 2);
    cMenuItem__cMenuItem_3ED0(menuItem + 1464, 2);
    cMenu__cMenu(menuItem + 0x18, 2);
    cMenuItem__cMenuItem_3ED0(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__15cVectorMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a vector editor menu item's caption: the caption (+0x18) of its embedded title row (+0x654), i.e. +0x66C.
 *
 * @param value  the caption text
 */
void cVectorMenuItem::setCaption(const char* value)
{
    TitleItem.Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cGraphMenuItem__cGraphMenuItem);
#ifdef SKIP_ASM
/**
 * Destroys a graph menu item: passes the object and the destructor flags on to cMenuItem__cMenuItem.
 *
 * It is word 3 (slot 1) of cGraphMenuItem_vtbl.
 *
 * @param menuItem  the item
 * @param flags  g++ destructor flags, passed on (bit 0: free the memory)
 */
extern "C" void cGraphMenuItem__cGraphMenuItem(int menuItem, int flags) {
    cMenuItem__cMenuItem(menuItem, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", setCaption__14cGraphMenuItemPCc);
#ifdef SKIP_ASM
/**
 * Sets a graph menu item's caption (+0x14).
 *
 * @param value  the caption text
 */
void cGraphMenuItem::setCaption(const char* value)
{
    Caption = value;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cErrorMenu__cErrorMenu);
#ifdef SKIP_ASM
/**
 * Destroys an error menu.
 *
 * Destroys its three embedded items in reverse order of construction, each with cMenuItem__cMenuItem and flags 2: the
 * "back" item (+0x164), the space (+0x14C) and the text item (+0x130). Then runs cMenu__cMenu with @p flags. It is word
 * 3 (slot 1) of cErrorMenu_vtbl, the vtable cErrorMenu::cErrorMenu installs.
 *
 * @param menu  the error menu
 * @param flags  passed to cMenu__cMenu (bit 0: free the memory)
 */
extern "C" void cErrorMenu__cErrorMenu(int menu, int flags) {
    cMenuItem__cMenuItem(menu + 356, 2);
    cMenuItem__cMenuItem(menu + 332, 2);
    cMenuItem__cMenuItem(menu + 304, 2);
    cMenu__cMenu(menu, flags);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", _$_17cPS2ConsoleConfig);
#ifdef SKIP_ASM
/**
 * Destroys the PS2 console configuration object.
 *
 * Nothing of its own to release: the inline ~cConsoleConfig stores cConsoleConfig_vtbl back at the vptr, and the
 * object is freed when the destructor is called to delete it.
 */
cPS2ConsoleConfig::~cPS2ConsoleConfig()
{
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cMenu_compareSortItems);
#ifdef SKIP_ASM
/**
 * Compares two menu-item pointers for cMenu::sortItems: calls the comparison function in cMenu::sortCompareFunc with
 * the two items.
 *
 * cMenu::sortItems stores its comparison function in cMenu::sortCompareFunc and passes this function to the qsort
 * qsort. The C declares no return value; the comparison's result is left in the return register.
 *
 * @param lhsItem  points to the first item pointer
 * @param rhsItem  points to the second item pointer
 */
extern "C" void cMenu_compareSortItems(int *lhsItem, int *rhsItem) {
    cMenu::sortCompareFunc(*lhsItem, *rhsItem);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", cConsoleConfig__cConsoleConfig);
#ifdef SKIP_ASM
/**
 * Destroys a console configuration object: stores the vtable cConsoleConfig_vtbl at +0x34 and frees the object when bit 0 of
 * @p flags is set.
 *
 * It is word 3 (slot 1) of cConsoleConfig_vtbl: retail's out-of-line copy of the inline ~cConsoleConfig, kept as a C
 * function. Its code is the same as ~cPS2ConsoleConfig's.
 *
 * @param flags  bit 0: free the memory
 */
extern "C" void cConsoleConfig__cConsoleConfig(cConsoleConfig* self, int flags) {
    self->cConsoleConfig::~cConsoleConfig();
    if (flags & 1) operator_delete((int*)self);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/all_in_one_util", func_002D4060);
#ifdef SKIP_ASM
extern "C" void func_002D2988(int, int);

/**
 * Runs a static initializer of this unit: func_002D2988 with initialize 1 and priority 0xFFFF.
 *
 * It is word 24 of the global constructor table __CTOR_LIST__ (walked by __do_global_ctors).
 */
extern "C" void func_002D4060(void) {
    func_002D2988(1, 0xFFFF);
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", func_002D4080);
#ifdef SKIP_ASM
/**
 * Returns its first argument.
 *
 * It is variadic: the prologue stores the other argument registers (integer and float) to the stack and nothing reads
 * them. Nothing in the build references it; func_002D2948 is the same code.
 *
 * @return @p self
 */
extern "C" int func_002D4080(int self, ...) {
    return self;
}
#endif

//100%
INCLUDE_ASM("util/all_in_one_util", func_002D40C0);
#ifdef SKIP_ASM
extern tAnimID kAnimIDInvalid_unit25;
CFM_SAV_DECLARE(unit25)

/**
 * Constructs this unit's static four-float values (a g++ static-initialization function).
 *
 * Only for @p initialize nonzero and @p priority 0xFFFF: fills the 56 16-byte values cfm_sav_* with
 * their constant floats, and sets both bit-fields of kAnimIDInvalid_unit25 (8 and 24 bits) to -1. func_002D48D0 calls
 * it.
 *
 * @param initialize  nonzero to construct
 * @param priority  the init priority; only 0xFFFF does anything
 */
extern "C" void func_002D40C0(int initialize, int priority)
{
    if (priority == 0xFFFF && initialize != 0) {
        CFM_SAV_CONSTRUCT(unit25);
        new (&kAnimIDInvalid_unit25) tAnimID(-1, -1);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/all_in_one_util", func_002D48D0);
#ifdef SKIP_ASM
extern "C" void func_002D40C0(int, int);

/**
 * Runs a static initializer of this unit: func_002D40C0 with initialize 1 and priority 0xFFFF.
 *
 * It is word 25 of the global constructor table __CTOR_LIST__ (walked by __do_global_ctors).
 */
extern "C" void func_002D48D0(void) {
    func_002D40C0(1, 0xFFFF);
}
#endif
