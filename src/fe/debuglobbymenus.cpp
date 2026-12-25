#include "vtable.h"
#include "common.h"
#include "util/menu.h"
#include "ui/uiengine.h"
#include "util/locale.h"
#include "fe/debuglobbymenus.h"
#include "fe/festatenethelppopup.h"
#include "ui/uitext.h"
#include "ui/uiicon.h"
#include "main/ssxapp.h"
#include "ui/uiscreen.h"
#include "bx/memory.h"
#include "fe/ovstateeventresults.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatereadmessagepopup.h"
#include "fe/festatenetmessenger.h"
#include "online/lobbyman.h"
#include "online/privatemessage.h"
#include "fe/festatelegal.h"
#include "fe/festate.h"
#include "fe/fepopupoptionreset.h"
#include "camera/camera.h"
#include "fe/fereal.h"
#include "fe/fepopupconfirm.h"
#include "fe/debugfe.h"
#include "fe/screenkeyboard.h"
#include "fe/festatememcard.h"
#include "fe/festateriderdetail.h"
#include "fe/fecustom.h"
#include "fe/festatecharsetup.h"
#include "fe/festateoptions.h"
#include "fe/festateload.h"
#include "fe/festateprofile.h"
#include "fe/feinput.h"
#include "fe/festatecredits.h"
#include "fe/festatetransition.h"
#include "fe/festatetitle.h"
#include "fe/festateoptionssound.h"
#include "fe/festateoptionshud.h"
#include "fe/festateoptionsgame.h"
#include "fe/festatemainmenu.h"
#include "fe/festatebonusmaterial.h"
#include "fe/fepopupvideocalibration.h"
#include "fe/festatecharselect.h"
#include "fe/festateubertrick.h"
#include "fe/keyboardpopup.h"
#include "fe/uistatebuypopup.h"
#include "fe/feblankpopup.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "dirtysock/tags.h"
#include "fe/festatenetchallenge.h"

//100%
INCLUDE_ASM("fe/debuglobbymenus", func_001DA540);
#ifdef SKIP_ASM
/**
 * Returns its first argument unchanged.
 *
 * Declared variadic: the body only spills the remaining argument registers (integer and float) to its stack frame
 * before returning. Nothing in the source calls it.
 *
 * @return @p self
 */
extern "C" void* func_001DA540(void* self, ...)
{
    return self;
}
#endif
//100%
INCLUDE_ASM("fe/debuglobbymenus", func_001DA580);
#ifdef SKIP_ASM
/**
 * Compares two character ranges lexicographically and reports whether the first is less than the second.
 *
 * Characters compare as signed chars; a range that is a proper prefix of the other is less. This is a char
 * instantiation of the STL lexicographical_compare; nothing in the source calls it.
 *
 * @param first1  start of the first range
 * @param last1  end of the first range
 * @param first2  start of the second range
 * @param last2  end of the second range
 * @return true when the first range sorts before the second
 */
extern "C" bool func_001DA580(const char* first1, const char* last1, const char* first2, const char* last2)
{
    for (; first1 != last1 && first2 != last2; ++first1, ++first2) {
        if (*first1 < *first2) return true;
        if (*first2 < *first1) return false;
    }
    return first1 == last1 && first2 != last2;
}
#endif
//100%
INCLUDE_ASM("fe/debuglobbymenus", func_001DA5E8);
#ifdef SKIP_ASM
/**
 * Compares two character ranges lexicographically, three-way.
 *
 * Characters compare as signed chars; a proper prefix sorts first. Nothing in the source calls it.
 *
 * @param first1  start of the first range
 * @param last1  end of the first range
 * @param first2  start of the second range
 * @param last2  end of the second range
 * @return -1 when the first range sorts first, 1 when it sorts after, 0 when the ranges are equal
 */
extern "C" int func_001DA5E8(const char* first1, const char* last1, const char* first2, const char* last2)
{
    for (; first1 != last1 && first2 != last2; ++first1, ++first2) {
        if (*first1 < *first2) return -1;
        if (*first2 < *first1) return 1;
    }
    if (first2 == last2) return first1 != last1;
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", __18AccountDetailsMenuRCP17cDebugLobbyScreenPCc);
#ifdef SKIP_ASM
struct cNullMenuItem;
struct cSpaceMenuItem;
void* cMenu_cMenu(void* self) __asm__("cMenu_cMenu__FPv");
cNullMenuItem* cNullMenuItem_cNullMenuItem(cNullMenuItem* self, void* text)
    __asm__("cNullMenuItem_cNullMenuItem__FP13cNullMenuItemPv");
cSpaceMenuItem* cSpaceMenuItem_cSpaceMenuItem(cSpaceMenuItem* self, void* text)
    __asm__("cSpaceMenuItem_cSpaceMenuItem__FP14cSpaceMenuItemPv");
extern "C" void* cTextMenuItem_cTextMenuItem(void* self, void* a1, const char* name);
extern "C" void* cCommandMenuItem_cCommandMenuItem2(void* self, int a1, void* a2, int a3);
extern "C" void* cPopMenuItem_cPopMenuItem(void* self, void* text);
extern char str_Create_Account[];
extern char str_Login_Name[];
extern char str_Password[];
extern char str_Cancel[];
extern char str_empty_d[];

static inline void copyName_1DA648(char* dst, const char* src)
{
    dst[0] = 0;
    strncat(dst, src, 0xF);
}

/**
 * Constructs the debug "Create Account" menu: a title, a spacer, "Login Name" and "Password" entries pre-filled with
 * up to 15 characters of SSXApp's UserName and Password, the action item labelled @p actionLabel and "Cancel".
 *
 * @param screen  the owning screen (the OnCreate functor's one word); onCommand creates the account through it
 * @param actionLabel  the action item's label
 */
AccountDetailsMenu::AccountDetailsMenu(cDebugLobbyScreen* const& screen, const char* actionLabel)
    : mScreen(screen), mTitleItem(str_Create_Account), mSpaceItem(10), mLoginNameItem(str_Login_Name, str_empty_d),
      mPasswordItem(str_Password, str_empty_d), mActionItem(0, actionLabel, 0), mCancelItem(str_Cancel)
{
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mLoginNameItem, -1);
    addItem(&mPasswordItem, -1);
    addItem(&mActionItem, -1);
    addItem(&mCancelItem, -1);
    copyName_1DA648(mLoginNameItem.Text, SSXApp->UserName.Str);
    copyName_1DA648(mPasswordItem.Text, SSXApp->Password.Str);
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", AccountDetailsMenu_AccountDetailsMenu1);
#ifdef SKIP_ASM
struct cNullMenuItem;
struct cSpaceMenuItem;
// g++'s name for ~AccountLoginMenu (fe/debuglobbymenus.h): retail's destructor of the OnLogin menu,
// AccountDetailsMenu__AccountDetailsMenu1 (fe/all_in_one_festate).
__asm__("_$_16AccountLoginMenu = AccountDetailsMenu__AccountDetailsMenu1");

static inline void copyName_1DA7E8(char* dst, const char* src)
{
    dst[0] = 0;
    strncat(dst, src, 0xF);
}

#if RETAIL_VTABLES
/**
 * Constructs the debug "Login" menu: the same items as AccountDetailsMenu::AccountDetailsMenu ("Create Account" title, "Login Name", "Password",
 * an action item, "Cancel") with the Login vtable.
 *
 * Runs cMenu_cMenu(), stores vtable AccountDetailsMenu1_vtbl (onCommand AccountLoginMenu::onCommand, which logs in with the typed name and
 * password) and the owner from @p vinfo at +0x130, builds and adds the six items, and pre-fills the name and password
 * entries (+0x180, +0x1AC) with up to 15 characters of SSXApp's UserName and Password. The title is "Create Account"
 * here too (likely a copy-paste slip; AccountMenu::AccountMenu labels the sub-menu "Login").
 *
 * @param vinfo  a holder whose first word (the debug front end) is stored at +0x130
 * @param actionLabel  the action item's label
 * @return @p self
 */
void* AccountDetailsMenu::AccountDetailsMenu1(void* vinfo, void* actionLabel)
{
    cMenu_cMenu(this);
    VPTR_OF(cMenu, this) = AccountDetailsMenu1_vtbl;
    mScreen = (cDebugLobbyScreen*)(*(int*)vinfo);
    cNullMenuItem_cNullMenuItem((cNullMenuItem*)(&mTitleItem), str_Create_Account);
    cSpaceMenuItem_cSpaceMenuItem((cSpaceMenuItem*)(&mSpaceItem), (void*)10);
    cTextMenuItem_cTextMenuItem(&mLoginNameItem, str_Login_Name, str_empty_d);
    cTextMenuItem_cTextMenuItem(&mPasswordItem, str_Password, str_empty_d);
    cCommandMenuItem_cCommandMenuItem2(&mActionItem, 0, actionLabel, 0);
    cPopMenuItem_cPopMenuItem(&mCancelItem, str_Cancel);
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mLoginNameItem, -1);
    addItem(&mPasswordItem, -1);
    addItem(&mActionItem, -1);
    addItem(&mCancelItem, -1);
    copyName_1DA7E8((char*)&mLoginNameItem.Text[0], SSXApp->UserName.Str);
    copyName_1DA7E8((char*)&mPasswordItem.Text[0], SSXApp->Password.Str);
    return ((void*)this);
}
#else
/**
 * Constructs the debug "Login" menu: the Create Account menu's rows (its "Create Account" title too, "Login Name" and
 * "Password" pre-filled from SSXApp, the action item labelled @p actionLabel, "Cancel"), with the Login vtable, whose
 * onCommand logs in with the typed name and password.
 *
 * @param screen  the owning screen (the OnLogin functor's one word); onCommand logs in through it
 * @param actionLabel  the action item's label
 */
AccountLoginMenu::AccountLoginMenu(cDebugLobbyScreen* const& screen, const char* actionLabel)
    : AccountDetailsMenu(screen, actionLabel)
{
}
#endif /* RETAIL_VTABLES */
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/debuglobbymenus", __11AccountMenuRCP17cDebugLobbyScreenT1);
#ifdef SKIP_ASM
extern char str_Login[];
extern char str_Login_Method[];

/**
 * Constructs the debug "Login Method" menu: the Create Account menu and the Login menu (their action items labelled
 * "Create Account" and "Login"), then the "Login Method" title, a spacer of 10 and two sub-menu items opening those
 * menus, added in that order. cDebugLobbyScreen's constructor builds it for its mLoginMenu.
 *
 * @param createScreen  the owning screen, for the Create Account menu (the OnCreate functor)
 * @param loginScreen  the owning screen, for the Login menu (the OnLogin functor)
 */
AccountMenu::AccountMenu(cDebugLobbyScreen* const& createScreen, cDebugLobbyScreen* const& loginScreen)
    : mCreateAccountMenu(createScreen, str_Create_Account), mLoginMenu(loginScreen, str_Login),
      mTitleItem(str_Login_Method), mSpaceItem(10), mCreateAccountItem(&mCreateAccountMenu, str_Create_Account),
      mLoginItem(&mLoginMenu, str_Login)
{
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mCreateAccountItem, -1);
    addItem(&mLoginItem, -1);
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", __17CreatePersonaMenuRCP17cDebugLobbyScreen);
#ifdef SKIP_ASM
extern char str_Create_Persona[];
extern char str_Persona_Name[];
extern char str_Create[];

/**
 * Constructs the debug "Create Persona" menu: a title, a spacer, a "Persona Name" entry and a "Create" item.
 *
 * Keeps the screen from @p screen (onCommand, CreatePersonaMenu::onCommand, creates the persona through it), builds the
 * "Create Persona" title, a spacer of 14, a text entry labelled "Persona Name" and a "Create" action item, and adds
 * them in that order.
 *
 * @param screen  the preview's OnCreatePersona functor (one word: the owning screen), by reference
 */
CreatePersonaMenu::CreatePersonaMenu(cDebugLobbyScreen* const& screen)
    : mScreen(screen), mTitleItem(str_Create_Persona), mSpaceItem(14), mPersonaNameItem(str_Persona_Name, str_empty_d),
      mCreateItem(0, str_Create, 0)
{
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mPersonaNameItem, -1);
    addItem(&mCreateItem, -1);
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", __17DeletePersonaMenuRCP17cDebugLobbyScreen);
#ifdef SKIP_ASM
extern char str_Delete_Persona[];

/**
 * Constructs the debug "Delete Persona" menu: a title, a spacer and four blank persona lines.
 *
 * Keeps the screen from @p screen (onCommand, DeletePersonaMenu::onCommand, deletes the chosen persona through it),
 * builds the "Delete Persona" title and a spacer of 14 (the four command items are default-constructed) and adds all
 * six. DeletePersonaMenu::setpersonas later fills in the persona lines.
 *
 * @param screen  the preview's OnDeletePersona functor (one word: the owning screen), by reference
 */
DeletePersonaMenu::DeletePersonaMenu(cDebugLobbyScreen* const& screen)
    : mScreen(screen), mTitleItem(str_Delete_Persona), mSpaceItem(14)
{
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    int j;
    for (j = 0; j < 4; j++) {
        addItem(&mPersonaItems[j], -1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", __11PersonaMenuRCP17cDebugLobbyScreenN21);
#ifdef SKIP_ASM
extern char str_Select_Persona[];

/**
 * Constructs the debug "Select Persona" menu with four persona lines and "Create Persona" / "Delete Persona" sub-menus.
 *
 * Builds the Create Persona and Delete Persona menus with their functors, keeps the screen from @p selectScreen
 * (onCommand, PersonaMenu::onCommand, selects the chosen persona through it), then builds the "Select Persona" title, a
 * spacer of 14, four empty command items and cSubMenuItems for the two sub-menus, adding them in that order.
 * PersonaMenu::setpersonas fills in the persona lines; cDebugLobbyScreen's constructor builds it at +0x74C.
 *
 * @param selectScreen  the preview's OnSelectPersona functor (one word: the owning screen), by reference
 * @param createScreen  the OnCreatePersona functor, passed to the Create Persona menu
 * @param deleteScreen  the OnDeletePersona functor, passed to the Delete Persona menu
 */
PersonaMenu::PersonaMenu(cDebugLobbyScreen* const& selectScreen, cDebugLobbyScreen* const& createScreen,
                         cDebugLobbyScreen* const& deleteScreen)
    : mCreatePersonaMenu(createScreen), mDeletePersonaMenu(deleteScreen), mScreen(selectScreen),
      mTitleItem(str_Select_Persona), mSpaceItem(14), mCreatePersonaItem(&mCreatePersonaMenu, str_Create_Persona),
      mDeletePersonaItem(&mDeletePersonaMenu, str_Delete_Persona)
{
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    int j;
    for (j = 0; j < 4; j++) {
        addItem(&mPersonaItems[j], -1);
    }
    addItem(&mCreatePersonaItem, -1);
    addItem(&mDeletePersonaItem, -1);
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", __9LobbyMenuRCP17cDebugLobbyScreen);
#ifdef SKIP_ASM
extern char str_Select_Room[];

/**
 * Constructs the debug "Select Room" menu: a title, a spacer and twelve blank room lines.
 *
 * Keeps the screen from @p screen (onCommand, LobbyMenu::onCommand, joins the chosen room through it), builds the
 * "Select Room" title and a spacer of 14 (the twelve command items are default-constructed) and adds all fourteen.
 * LobbyMenu::updaterooms fills in the room names.
 *
 * @param screen  the preview's OnSelectRoom functor (one word: the owning screen), by reference
 */
LobbyMenu::LobbyMenu(cDebugLobbyScreen* const& screen) : mScreen(screen), mTitleItem(str_Select_Room), mSpaceItem(14)
{
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    int j;
    for (j = 0; j < 12; j++) {
        addItem(&mRoomItems[j], -1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", __8RoomMenuRCP17cDebugLobbyScreenT1);
#ifdef SKIP_ASM
extern char str_Room_Occupants[];
extern char str_Chat[];

/**
 * Constructs the debug "Room Occupants" menu: a title, a spacer, 24 blank occupant lines and a "Chat" item.
 *
 * Keeps the screens from @p selectUserScreen (used for an occupant) and @p chatScreen (used by "Chat"; onCommand is
 * RoomMenu::onCommand), builds the "Room Occupants" title, a spacer of 14, 24 empty command items and a "Chat" action
 * item with ID kItem_Chat, and adds them in that order. RoomMenu::updateusers fills in the occupants.
 *
 * @param selectUserScreen  the preview's OnSelectUser functor (one word: the owning screen), by reference
 * @param chatScreen  the OnChat functor, by reference
 */
RoomMenu::RoomMenu(cDebugLobbyScreen* const& selectUserScreen, cDebugLobbyScreen* const& chatScreen)
    : mSelectUserScreen(selectUserScreen), mChatScreen(chatScreen), mTitleItem(str_Room_Occupants), mSpaceItem(14),
      mChatItem(kItem_Chat, str_Chat, 0)
{
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    int j;
    for (j = 0; j < 0x18; j++) {
        addItem(&mUserItems[j], -1);
    }
    addItem(&mChatItem, -1);
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", __8ChatMenuRCP17cDebugLobbyScreen);
#ifdef SKIP_ASM
extern char str_Chat_Menu[];
extern char str_Enter_Chat[];

/**
 * Constructs the debug "Chat Menu": a title, a spacer, an "Enter Chat" entry and fourteen canned chat lines.
 *
 * Keeps the screen from @p screen (onCommand, ChatMenu::onCommand, sends the chosen line as a lobby chat message
 * through it), builds the "Chat Menu" title, a spacer of 14 and a text entry labelled "Enter Chat", then gives the
 * fourteen command items ID j and the label ChatMenu::cannedLines[j] (canned lines such as "Assassins!"). Adds the
 * title, the spacer and the fourteen lines; likely bug: the "Enter Chat" entry is built but never added to the menu.
 *
 * @param screen  the preview's OnMessage functor (one word: the owning screen), by reference
 */
ChatMenu::ChatMenu(cDebugLobbyScreen* const& screen)
    : mScreen(screen), mTitleItem(str_Chat_Menu), mSpaceItem(14), mEnterChatItem(str_Enter_Chat, str_empty_d)
{
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    int j;
    for (j = 0; j < 0xE; j++) {
        cCommandMenuItem* item = &mMessageItems[j];
        item->ID = j;
        item->Caption = (const char*)ChatMenu::cannedLines[j];
        addItem(item, -1);
    }
}
#endif

void* cMenu_cMenu(void* self) __asm__("cMenu_cMenu__FPv");

//100%
INCLUDE_ASM("fe/debuglobbymenus", ChallengeResponseMenu_ChallengeResponseMenu);
#ifdef SKIP_ASM
struct cNullMenuItem;
struct cSpaceMenuItem;

extern "C" void cCommandMenuItem_cCommandMenuItem2_2(char*, int, const char*, int)
    __asm__("cCommandMenuItem_cCommandMenuItem2");
void cNullMenuItem_cNullMenuItem_2(cNullMenuItem* self, void* label)
    __asm__("cNullMenuItem_cNullMenuItem__FP13cNullMenuItemPv");
void cSpaceMenuItem_cSpaceMenuItem_2(cSpaceMenuItem* self, void* height)
    __asm__("cSpaceMenuItem_cSpaceMenuItem__FP14cSpaceMenuItemPv");

extern char str_You_ve_been_Challenged[];
extern char str_by[];
extern char str_empty_v[];
extern const char str_Accept[];
extern const char str_Decline[];

#if RETAIL_VTABLES
/**
 * Constructs the debug front end's "You've been Challenged!" menu; despite its name it is not a static
 * initializer.
 *
 * The items are "You've been Challenged!", "by", an empty line, a spacer and the Accept and Decline items.
 * Accept and Decline later call cDebugLobbyScreen::acceptChallenge / cDebugLobbyScreen::declineChallenge with the owner stored at +0x130 / +0x134.
 *
 * @param acceptOwner  the Accept functor (one word: the owning screen), copied to mAcceptScreen (+0x130)
 * @param declineOwner  the Decline functor (one word: the owning screen), copied to mDeclineScreen (+0x134)
 * @return self
 */
extern "C" char* ChallengeResponseMenu_ChallengeResponseMenu(ChallengeResponseMenu* self,
                                                             cDebugLobbyScreen* const* acceptOwner,
                                                             cDebugLobbyScreen* const* declineOwner)
{
    char* item0 = (char*)&self->mTitleItem;
    char* item1 = (char*)&self->mByItem;
    char* item2 = (char*)&self->mChallengerItem;
    char* item3 = (char*)&self->mSpaceItem;
    char* item4 = (char*)&self->mAcceptItem;
    char* item5 = (char*)&self->mDeclineItem;
    cMenu_cMenu(self);
    VPTR_OF(cMenu, self) = (void**)ChallengeResponseMenu_vtbl;
    self->mAcceptScreen = *acceptOwner;
    self->mDeclineScreen = *declineOwner;
    cNullMenuItem_cNullMenuItem_2((cNullMenuItem*)item0, str_You_ve_been_Challenged);
    cNullMenuItem_cNullMenuItem_2((cNullMenuItem*)item1, str_by);
    cNullMenuItem_cNullMenuItem_2((cNullMenuItem*)item2, str_empty_v);
    cSpaceMenuItem_cSpaceMenuItem_2((cSpaceMenuItem*)item3, (void*)0xE);
    cCommandMenuItem_cCommandMenuItem2_2(item4, ChallengeResponseMenu::kItem_Accept, "Accept", 0);
    cCommandMenuItem_cCommandMenuItem2_2(item5, ChallengeResponseMenu::kItem_Decline, "Decline", 0);
    self->addItem((cMenuItem*)item0, -1);
    self->addItem((cMenuItem*)item1, -1);
    self->addItem((cMenuItem*)item2, -1);
    self->addItem((cMenuItem*)item3, -1);
    self->addItem((cMenuItem*)item4, -1);
    self->addItem((cMenuItem*)item5, -1);
    return ((char*)self);
}
#else
/**
 * Constructs the debug front end's "You've been Challenged!" menu.
 *
 * The items are "You've been Challenged!", "by", an empty line, a spacer and the Accept and Decline items.
 * Accept and Decline later call cDebugLobbyScreen::acceptChallenge / cDebugLobbyScreen::declineChallenge with
 * mAcceptScreen / mDeclineScreen.
 *
 * @param acceptScreen  the Accept functor (one word: the owning screen)
 * @param declineScreen  the Decline functor (one word: the owning screen)
 */
ChallengeResponseMenu::ChallengeResponseMenu(cDebugLobbyScreen* const& acceptScreen,
                                             cDebugLobbyScreen* const& declineScreen)
    : mAcceptScreen(acceptScreen), mDeclineScreen(declineScreen), mTitleItem(str_You_ve_been_Challenged),
      mByItem(str_by), mChallengerItem(str_empty_v), mSpaceItem(0xE),
      mAcceptItem(kItem_Accept, str_Accept, 0), mDeclineItem(kItem_Decline, str_Decline, 0)
{
    addItem(&mTitleItem, -1);
    addItem(&mByItem, -1);
    addItem(&mChallengerItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mAcceptItem, -1);
    addItem(&mDeclineItem, -1);
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", __9AbortMenuRCP17cDebugLobbyScreen);
#ifdef SKIP_ASM
extern int str_Abort[];

/**
 * Constructs the debug online front end's "Abort" menu: a cMenu with one command item.
 *
 * Keeps the screen from @p screen and adds a command item with ID 0 and caption "Abort"; selecting it runs
 * AbortMenu::onCommand. cDebugLobbyScreen's constructor builds it at +0x1AAC.
 *
 * @param screen  the preview's OnAbortChallenge functor (one word: the owning debug lobby screen), by reference
 */
AbortMenu::AbortMenu(cDebugLobbyScreen* const& screen) : mScreen(screen), mAbortItem(0, (const char*)str_Abort, 0)
{
    addItem(&mAbortItem, -1);
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", setpersonas__17DeletePersonaMenuP8LobbyMan);
#ifdef SKIP_ASM
// Separate inline accessor: its own `i * 0x24` (not CSE'd with the call's address).
static inline void setPersonaCaption(cCommandMenuItem* item, const char* name)
{
    item->Caption = name;
}

/**
 * Fills the debug "Delete Persona" menu with every persona except the first.
 *
 * For each persona i from 1 to LobbyMan::mNumPersonas - 1 it uses command item i - 1 (mPersonaItems, 0x24 bytes each
 * from +0x168): the item's Caption becomes mPersonas[i], the item is activated (cMenuItem_activate with 1) and its ID
 * is set to i. The remaining items up to 4 are deactivated. Persona 0 is never offered for deletion.
 *
 * The object is the Delete Persona menu (built by DeletePersonaMenu::DeletePersonaMenu).
 *
 * @param src  the lobby manager (LobbyMan): mNumPersonas at +0x6C, mPersonas at +0x70
 */
void DeletePersonaMenu::setpersonas(LobbyMan *src)
{
    int i = 0;
    int next;
    while (i < src->mNumPersonas - 1) {
        next = i + 1;
        setPersonaCaption(&mPersonaItems[i], (src->mPersonas + next)->Str);
        mPersonaItems[i].activate(1);
        (mPersonaItems + i)->ID = next;
        i = next;
    }
    while (i < 4) {
        mPersonaItems[i].activate(0);
        i++;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/debuglobbymenus", setpersonas__11PersonaMenuP8LobbyMan);
#ifdef SKIP_ASM
/**
 * Fills the debug "Select Persona" menu from the lobby manager's persona list.
 *
 * For each of LobbyMan::mNumPersonas personas, the command item at +0x518 + i * 0x24 gets the persona name as its
 * caption, is activated (cMenuItem_activate) and gets ID i; the remaining items up to 4 are deactivated. It then refreshes
 * the Delete Persona submenu at +0x2E8 (DeletePersonaMenu::setpersonas), enables the "Delete Persona" item (+0x5C4) only when there are
 * at least 2 personas, and the "Create Persona" item (+0x5A8) only while there are fewer than 4.
 *
 * The object is the Select Persona menu (built by PersonaMenu::PersonaMenu).
 *
 * @param src  the lobby manager (LobbyMan): mNumPersonas at +0x6C, mPersonas at +0x70
 */
void PersonaMenu::setpersonas(LobbyMan* src)
{
    int i = 0;
    for (; i < src->mNumPersonas; i++) {
        const char* name = src->mPersonas[i].Str;
        cCommandMenuItem* it = &((&mPersonaItems[0]))[i];
        it->Caption = name;
        it->activate(1);
        it->ID = i;
    }
    for (; i < 4; i++) {
        ((&mPersonaItems[0]))[i].activate(0);
    }
    mDeletePersonaMenu.setpersonas(src);
    mDeletePersonaItem.activate(src->mNumPersonas >= 2);
    mCreatePersonaItem.activate(src->mNumPersonas < 4);
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", updaterooms__9LobbyMenuP8LobbyMan);
#ifdef SKIP_ASM
extern char str_Receiving_Room_List[];

/**
 * Fills the debug "Select Room" menu with the lobby's room names.
 *
 * Asks LobbyMan::getnumrooms for the room count and gives command item i (12 items of 0x24 bytes from +0x168) the name from
 * LobbyMan::getRoomNameAt(src, i), activates it and sets its ID to i. With no rooms yet, the first item shows "Receiving Room
 * List" with ID -1 (which the menu's command handler LobbyMenu::onCommand ignores). The remaining items are
 * deactivated.
 *
 * The object is the Select Room menu (built by LobbyMenu::LobbyMenu).
 *
 * @param src  the lobby manager (LobbyMan)
 */
void LobbyMenu::updaterooms(LobbyMan* src)
{
    int i = 0;
    int n = src->getnumrooms();
    for (; i < n; i++) {
        cCommandMenuItem* it = &((&mRoomItems[0]))[i];
        it->Caption = (const char*)src->getRoomNameAt(i);
        it->activate(1);
        it->ID = i;
    }
    if (i == 0) {
        mRoomItems[0].Caption = str_Receiving_Room_List;
        i = 1;
        ((&mRoomItems[0]))[0].activate(1);
        ((&mRoomItems[0]))[0].ID = -1;
    }
    for (; i < 12; i++) {
        ((&mRoomItems[0]))[i].activate(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", updateusers__8RoomMenuP8LobbyMan);
#ifdef SKIP_ASM
extern char str_No_users_in_room[];

/**
 * Fills the debug "Room Occupants" menu with the users in the current room.
 *
 * Asks LobbyMan::getNumUsers for the user count and gives command item i (24 items of 0x24 bytes from +0x16C) the name from
 * LobbyMan::getUserName(src, i, 0), activates it and sets its ID to i. An empty room shows "No users in room" with ID
 * kItem_NoUsers (which the command handler RoomMenu::onCommand ignores). The remaining items are deactivated.
 *
 * The object is the Room Occupants menu (built by RoomMenu::RoomMenu).
 *
 * @param src  the lobby manager (LobbyMan)
 */
void RoomMenu::updateusers(LobbyMan* src)
{
    int i = 0;
    int n = src->getNumUsers();
    for (; i < n; i++) {
        cCommandMenuItem* it = &((&mUserItems[0]))[i];
        it->Caption = (const char*)src->getUserName(i, 0);
        it->activate(1);
        it->ID = i;
    }
    if (i == 0) {
        mUserItems[0].Caption = str_No_users_in_room;
        i = 1;
        ((&mUserItems[0]))[0].activate(1);
        ((&mUserItems[0]))[0].ID = kItem_NoUsers;
    }
    for (; i < 24; i++) {
        ((&mUserItems[0]))[i].activate(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", clear__10sEventList);
#ifdef SKIP_ASM
/**
 * Empties a std::list: frees every node and leaves the head node linked to itself.
 *
 * Walks from the head's next node back to the head (mpHead, +0x4), freeing each node with operator_delete, then sets
 * the head's next and prev to the head. The head itself is kept. The LobbyMan destructor uses it on mEventList; the
 * async-file and lobby-tag code use it on their own lists.
 */
void sEventList::clear()
{
    tEventListNode* node = (tEventListNode*)mpHead->_M_next;
    while (node != mpHead) {
        tEventListNode* n = node;
        node = (tEventListNode*)node->_M_next;
        operator_delete((int *)n);
    }
    mpHead->_M_next = mpHead;
    mpHead->_M_prev = mpHead;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", insertAux__18tFEStringPtrVectorPP9cBXStringRCP9cBXString);
#ifdef SKIP_ASM
static inline cBXString** sPtrVecDB778_allocate(unsigned int n)
{
    if (n == 1)
        return (cBXString**)cMemMan_alloc(4, "StlBlock", 0x20000000, 0);
    return (cBXString**)operator_new(n * 4, "StlBlock", 0x20000000, 0);
}

static inline void sPtrVecDB778_deallocate(cBXString** p, unsigned int n)
{
    if (p != 0) {
        if (n == 1)
            operator_delete((int*)p);
        else
            cMemMan_free(p);
    }
}

static inline cBXString** sPtrVecDB778_copy(cBXString** first, cBXString** last, cBXString** result)
{
    func_0041610C(result, first, (last - first) * sizeof(cBXString*));
    return result + (last - first);
}

static inline cBXString** sPtrVecDB778_ucopy(cBXString** first, cBXString** last, cBXString** result)
{
    return sPtrVecDB778_copy(first, last, result);
}

static inline void sPtrVecDB778_construct(cBXString** p, cBXString* const& v)
{
    if (p != 0)
        *p = v;
}

static inline cBXString** sPtrVecDB778_copy_backward(cBXString** first, cBXString** last, cBXString** result)
{
    int n = last - first;
    func_0041610C(result - n, first, n * sizeof(cBXString*));
    return result - n;
}

/**
 * Inserts a pointer into a vector of cBXString pointers at a position, growing the storage when it is full.
 *
 * The EA STL vector's insert helper. With spare capacity it copies the last element one slot up, moves [pos, finish -
 * 1) up by one with func_0041610C (memmove) and stores the value at @p pos. When full it allocates twice the old size
 * (1 when empty) from "StlBlock" (cMemMan_alloc for one element, operator_new__FUi otherwise), copies the elements
 * before @p pos, the new value and the rest, frees the old block (operator_delete for one element, cMemMan_free
 * otherwise) and updates start, finish and end of storage. The net messenger uses it on its tFEStringPtrVector.
 *
 * The vector holds an allocator word, then start (+0x4), finish (+0x8) and end of storage (+0xC).
 *
 * @param pos  where to insert
 * @param x  the pointer to insert (passed by reference)
 */
void tFEStringPtrVector::insertAux(cBXString** pos, cBXString* const& x)
{
    if (mpFinish != mpEndOfStorage) {
        if (mpFinish != 0)
            *mpFinish = mpFinish[-1];
        ++mpFinish;
        cBXString* x_copy = x;
        sPtrVecDB778_copy_backward(pos, mpFinish - 2, mpFinish - 1);
        *pos = x_copy;
    } else {
        unsigned int old_size = mpFinish - mpStart;
        unsigned int len = old_size != 0 ? 2 * old_size : 1;
        cBXString** new_start = sPtrVecDB778_allocate(len);
        cBXString** new_finish = new_start;
        new_finish = sPtrVecDB778_ucopy(mpStart, pos, new_start);
        sPtrVecDB778_construct(new_finish, x);
        ++new_finish;
        new_finish = sPtrVecDB778_ucopy(pos, mpFinish, new_finish);
        sPtrVecDB778_deallocate(mpStart, mpEndOfStorage - mpStart);
        mpStart = new_start;
        mpFinish = new_finish;
        mpEndOfStorage = new_start + len;
    }
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", insertAux__23tFEPrivateMessageVectorPP15cPrivateMessageRCP15cPrivateMessage);
#ifdef SKIP_ASM
static inline cPrivateMessage** sPtrVecDB918_allocate(unsigned int n)
{
    if (n == 1)
        return (cPrivateMessage**)cMemMan_alloc(4, "StlBlock", 0x20000000, 0);
    return (cPrivateMessage**)operator_new(n * 4, "StlBlock", 0x20000000, 0);
}

static inline void sPtrVecDB918_deallocate(cPrivateMessage** p, unsigned int n)
{
    if (p != 0) {
        if (n == 1)
            operator_delete((int*)p);
        else
            cMemMan_free(p);
    }
}

static inline cPrivateMessage** sPtrVecDB918_copy(cPrivateMessage** first, cPrivateMessage** last,
        cPrivateMessage** result)
{
    func_0041610C(result, first, (last - first) * sizeof(cPrivateMessage*));
    return result + (last - first);
}

static inline cPrivateMessage** sPtrVecDB918_ucopy(cPrivateMessage** first, cPrivateMessage** last,
        cPrivateMessage** result)
{
    return sPtrVecDB918_copy(first, last, result);
}

static inline void sPtrVecDB918_construct(cPrivateMessage** p, cPrivateMessage* const& v)
{
    if (p != 0)
        *p = v;
}

static inline cPrivateMessage** sPtrVecDB918_copy_backward(cPrivateMessage** first, cPrivateMessage** last,
        cPrivateMessage** result)
{
    int n = last - first;
    func_0041610C(result - n, first, n * sizeof(cPrivateMessage*));
    return result - n;
}

/**
 * Inserts a pointer into a vector of cPrivateMessage pointers at a position, growing the storage when it is full.
 *
 * The same EA STL vector insert helper as tFEStringPtrVector::insertAux, instantiated for the read-message popup's
 * tFEPrivateMessageVector: with spare capacity it shifts [pos, finish) up by one (func_0041610C) and stores the value;
 * when full it allocates twice the old size (1 when empty) from "StlBlock", copies both halves around the new value,
 * frees the old block and updates start, finish and end of storage.
 *
 * The vector holds an allocator word, then start (+0x4), finish (+0x8) and end of storage (+0xC).
 *
 * @param pos  where to insert
 * @param x  the pointer to insert (passed by reference)
 */
void tFEPrivateMessageVector::insertAux(cPrivateMessage** pos, cPrivateMessage* const& x)
{
    if (mpFinish != mpEndOfStorage) {
        if (mpFinish != 0)
            *mpFinish = mpFinish[-1];
        ++mpFinish;
        cPrivateMessage* x_copy = x;
        sPtrVecDB918_copy_backward(pos, mpFinish - 2, mpFinish - 1);
        *pos = x_copy;
    } else {
        unsigned int old_size = mpFinish - mpStart;
        unsigned int len = old_size != 0 ? 2 * old_size : 1;
        cPrivateMessage** new_start = sPtrVecDB918_allocate(len);
        cPrivateMessage** new_finish = new_start;
        new_finish = sPtrVecDB918_ucopy(mpStart, pos, new_start);
        sPtrVecDB918_construct(new_finish, x);
        ++new_finish;
        new_finish = sPtrVecDB918_ucopy(pos, mpFinish, new_finish);
        sPtrVecDB918_deallocate(mpStart, mpEndOfStorage - mpStart);
        mpStart = new_start;
        mpFinish = new_finish;
        mpEndOfStorage = new_start + len;
    }
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", onCommand__9AbortMenuP9cMenuItemi);
#ifdef SKIP_ASM
/**
 * Handles the debug "Abort" menu's command: hands control back to the debug front end via cDebugLobbyScreen::abortChallenge.
 *
 * It is the onCommand slot of the Abort menu's vtable AbortMenu_vtbl. cDebugLobbyScreen::abortChallenge pushes the Room Occupants menu, sets
 * the debug front end's state to 0xC and calls LobbyMan::cancelChallenge on the lobby manager.
 *
 * @return 0
 */
int AbortMenu::onCommand(cMenuItem*, int)
{
    mScreen->abortChallenge();
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", onCommand__21ChallengeResponseMenuP9cMenuItemi);
#ifdef SKIP_ASM
/**
 * Handles the debug challenge menu's commands: Accept or Decline.
 *
 * It is the onCommand slot of the challenge menu's vtable ChallengeResponseMenu_vtbl (built by
 * ChallengeResponseMenu_ChallengeResponseMenu). Item ID kItem_Accept calls cDebugLobbyScreen::acceptChallenge with the owner at +0x130,
 * which answers the challenge through LobbyMan::lockChallenge; ID kItem_Decline calls cDebugLobbyScreen::declineChallenge with the owner at +0x134,
 * which declines through LobbyMan::sendDecline.
 *
 * @param item  the chosen item; its ID is at +0x8
 * @return 0
 */
int ChallengeResponseMenu::onCommand(cMenuItem* item, int)
{
    int temp_3;

    temp_3 = item->ID;
    if (temp_3 == kItem_Accept) {
        mAcceptScreen->acceptChallenge();
    } else if (temp_3 == kItem_Decline) {
        mDeclineScreen->declineChallenge();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", onCommand__8ChatMenuP9cMenuItemi);
#ifdef SKIP_ASM
extern "C" void sendChatLine__17cDebugLobbyScreeni(cDebugLobbyScreen* screen, const char* messageText);

/**
 * Handles the debug "Chat Menu" command: sends the chosen line as a lobby chat message.
 *
 * It is the onCommand slot of the chat menu's vtable ChatMenu_vtbl (built by ChatMenu::ChatMenu). It passes the item's caption
 * (+0x14, one of the canned lines in ChatMenu_cannedLines) to cDebugLobbyScreen::sendChatLine with the debug front end at +0x130, which returns to
 * the Room Occupants menu and sends the text with LobbyMan::sendChatMessage ("mesg").
 *
 * @param item  the chosen command item
 * @return 0
 */
int ChatMenu::onCommand(cMenuItem* item, int)
{
    sendChatLine__17cDebugLobbyScreeni(mScreen, ((cCommandMenuItem*)item)->Caption);
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", onCommand__8RoomMenuP9cMenuItemi);
#ifdef SKIP_ASM
extern "C" void cDebugLobbyScreen_selectOccupant_BB48(cDebugLobbyScreen* screen, int user) __asm__("selectOccupant__17cDebugLobbyScreen");

/**
 * Handles the debug "Room Occupants" menu's commands.
 *
 * It is the onCommand slot of vtable RoomMenu_vtbl (built by RoomMenu::RoomMenu). The "Chat" item (ID kItem_Chat) calls
 * cDebugLobbyScreen::openChatMenu with the owner at +0x134, which opens the chat menu; an occupant (ID 0 and up) calls cDebugLobbyScreen::selectOccupant with
 * the owner at +0x130 and the occupant's index; the placeholder line (ID kItem_NoUsers) does nothing.
 *
 * @param item  the chosen item; its ID is at +0x8
 * @return 0
 */
int RoomMenu::onCommand(cMenuItem* item, int)
{
    int itemValue = item->ID;
    if (itemValue == kItem_Chat) {
        mChatScreen->openChatMenu();
    } else if (itemValue != kItem_NoUsers) {
        cDebugLobbyScreen_selectOccupant_BB48(mSelectUserScreen, itemValue);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", onCommand__9LobbyMenuP9cMenuItemi);
#ifdef SKIP_ASM
/**
 * Handles the debug "Select Room" menu's command: joins the chosen room.
 *
 * It is the onCommand slot of vtable LobbyMenu_vtbl (built by LobbyMenu::LobbyMenu). For an item ID of 0 or more it calls
 * cDebugLobbyScreen::joinRoom with the debug front end at +0x130 and the room index (state 11, then LobbyMan::joinRoomAt on the lobby
 * manager); the "Receiving Room List" placeholder (ID -1) is ignored.
 *
 * @param item  the chosen item; its ID is at +0x8
 * @return 0
 */
int LobbyMenu::onCommand(cMenuItem* item, int)
{
    int temp_5;

    temp_5 = item->ID;
    if (temp_5 >= 0) {
        mScreen->joinRoom(temp_5);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", onCommand__11PersonaMenuP9cMenuItemi);
#ifdef SKIP_ASM
/**
 * Handles the debug "Select Persona" menu's command: selects the chosen persona.
 *
 * It is the onCommand slot of vtable PersonaMenu_vtbl (built by PersonaMenu::PersonaMenu). It calls cDebugLobbyScreen::selectPersona with the debug front
 * end stored at +0x4E0 and the item's ID (the persona index), which sets state 7 and calls LobbyMan::selectPersonaAt on the lobby
 * manager.
 *
 * @param item  the chosen item; its ID is at +0x8
 * @return 0
 */
int PersonaMenu::onCommand(cMenuItem* item, int)
{
    mScreen->selectPersona(item->ID);
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", onCommand__17CreatePersonaMenuP9cMenuItemi);
#ifdef SKIP_ASM
extern "C" void cDebugLobbyScreen_createPersona_BBE8(cDebugLobbyScreen* screen, void *name) __asm__("createPersona__17cDebugLobbyScreeni");

/**
 * Handles the debug "Create Persona" menu's command: creates a persona with the typed name.
 *
 * It is the onCommand slot of vtable CreatePersonaMenu_vtbl (built by CreatePersonaMenu::CreatePersonaMenu). It calls cDebugLobbyScreen::createPersona with the debug front
 * end at +0x130 and the persona name buffer at +0x180 (the text-entry item at +0x168), which sets state 8 and calls
 * LobbyMan::createPersona on the lobby manager. It ignores which item was chosen.
 *
 * @return 0
 */
int CreatePersonaMenu::onCommand(cMenuItem*, int)
{
    cDebugLobbyScreen_createPersona_BBE8(mScreen, &mPersonaNameItem.Text[0]);
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", onCommand__17DeletePersonaMenuP9cMenuItemi);
#ifdef SKIP_ASM
/**
 * Handles the debug "Delete Persona" menu's command: deletes the chosen persona.
 *
 * It is the onCommand slot of vtable DeletePersonaMenu_vtbl (built by DeletePersonaMenu::DeletePersonaMenu). It calls cDebugLobbyScreen::deletePersona with the debug front
 * end at +0x130 and the item's ID (the persona index set by DeletePersonaMenu::setpersonas), which sets state 9 and calls LobbyMan::deletePersona
 * on the lobby manager.
 *
 * @param item  the chosen item; its ID is at +0x8
 * @return 0
 */
int DeletePersonaMenu::onCommand(cMenuItem* item, int)
{
    mScreen->deletePersona(item->ID);
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", onCommand__18AccountDetailsMenuP9cMenuItemi);
#ifdef SKIP_ASM
/**
 * Handles the debug "Create Account" menu's command: creates an account with the typed name and password.
 *
 * It is the onCommand slot of vtable AccountDetailsMenu_vtbl (built by AccountDetailsMenu::AccountDetailsMenu). It calls cDebugLobbyScreen::createAccount with the debug front
 * end at +0x130, the login-name buffer at +0x180 and the password buffer at +0x1AC; that fills the lobby manager's
 * mNewAccount form and sends it with LobbyMan::createAccount. It ignores which item was chosen.
 *
 * The object is the Create Account menu.
 *
 * @return 0
 */
int AccountDetailsMenu::onCommand(cMenuItem*, int)
{
    mScreen->createAccount(&mLoginNameItem.Text[0], &mPasswordItem.Text[0]);
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/debuglobbymenus", onCommand__16AccountLoginMenuP9cMenuItemi);
#ifdef SKIP_ASM
/**
 * Handles the debug "Login" menu's command: logs in with the typed name and password.
 *
 * It is the onCommand slot of vtable AccountDetailsMenu1_vtbl (built by AccountDetailsMenu_AccountDetailsMenu1). It calls cDebugLobbyScreen::login with the debug front
 * end at +0x130, the login-name buffer at +0x180 and the password buffer at +0x1AC; that copies them into the lobby
 * manager's mUserName / mPassword and calls LobbyMan::authenticate. It ignores which item was chosen.
 *
 * The object is the Login menu.
 *
 * @return 0
 */
int AccountLoginMenu::onCommand(cMenuItem*, int)
{
    mScreen->login(&mLoginNameItem.Text[0], &mPasswordItem.Text[0]);
    return 0;
}
#endif
