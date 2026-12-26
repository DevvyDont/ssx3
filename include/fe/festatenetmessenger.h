#ifndef FE_FESTATENETMESSENGER_H
#define FE_FESTATENETMESSENGER_H
#pragma interface

// cFEStateNetMessenger: the online messenger (buddy list) screen, a cFEStateNet. It finds users by name, keeps the
// buddy names it shows in a vector and opens the read-message / challenge popups from it. EA source
// d:/ssx/code/source/fe/festatenetmessenger.cpp (an assert string of the July 2003 preview).
//
// Size 0x6FC: the cFEStateNet method cFEStateNet::openMessenger allocates it with cMemMan_alloc(0x6FC, "cFEStateNetMessenger")
// and constructs it with cFEStateNetMessenger::cFEStateNetMessenger(mem, mpEngine, self); the constructor stores up to 0x6F8.
// Constructor cFEStateNetMessenger::cFEStateNetMessenger (cFEStateNet ctor cFEStateNet::cFEStateNet, then vtable cFEStateNetMessenger_vtbl, mHashName 0x46 and its members),
// destructor cFEStateNetMessenger__cFEStateNetMessenger. Methods: fe/festatenetmessenger 0x1A3DC8-0x1A7390 (43
// functions) and the slots of cFEStateNetMessenger_vtbl.
//
// Derives from cFEStateNet (fe/festatenet.h); its own members at their retail offsets. No EA member names exist for
// this class (no On Tour DWARF, no preview accessors): the own fields are named from their retail use.
// Evidence tags:
//   [R] retail's constructor cFEStateNetMessenger::cFEStateNetMessenger / destructor cFEStateNetMessenger__cFEStateNetMessenger (and cFEStateNet's, see fe/festatenet.h);
//   [P] the July 2003 preview (see fe/festatenet.h);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF for the cListNode/cUIState base only.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festatenet.h"
#include "bx/bxstring.h"

struct cBXString;

// An EA STL vector of cBXString* (0x10 bytes; the begin/end/capacity triple follows one word).
struct tFEStringPtrVector {
    int unk_00;                     // 0x0 never read or written directly; the vector's address (0x6E4) is what the
                                    //     vector helpers (tFEStringPtrVector::insertAux insert) take
    cBXString** mpStart;            // 0x4 [R] 0; [U] element i = mpStart[i]; size = mpFinish - mpStart
    cBXString** mpFinish;           // 0x8 [R] 0; [U] push_back stores here and advances it, cFEStateNetMessenger::clearNames pops from it
    cBXString** mpEndOfStorage;     // 0xC [R] 0; [U] push_back compares mpFinish with it; the dtor frees
                                    //     [mpStart, mpEndOfStorage)

    void insertAux(cBXString** pos, cBXString* const& x)
        __asm__("vector_cBXString_M_insert_aux");

    // [L] gcc-2.95.3 libstdc++/stl/stl_vector.h's inline begin / operator[] (the vector is
    // std::vector<cBXString*>: insertAux is its _M_insert_aux).
    cBXString** begin() { return mpStart; }
    cBXString*& operator[](unsigned int n) { return *(begin() + n); }
};

CHECK_OFFSET(tFEStringPtrVector, unk_00, 0x0);
CHECK_OFFSET(tFEStringPtrVector, mpStart, 0x4);
CHECK_OFFSET(tFEStringPtrVector, mpFinish, 0x8);
CHECK_OFFSET(tFEStringPtrVector, mpEndOfStorage, 0xC);
CHECK_SIZE(tFEStringPtrVector, 0x10);

struct cFEStateNetHelpPopup;
namespace online {
struct ErrorEvent;                  // online/onlineevent.h
struct FindPlayerEvent;             // online/onlineevent.h
}
typedef online::ErrorEvent online_ErrorEvent;
typedef online::FindPlayerEvent online_FindPlayerEvent;

struct cFEStateNetMessenger : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateNetMessenger_vtbl (vtables.tsv; 35 slots), stored by cFEStateNetMessenger::cFEStateNetMessenger
    //       after the cFEStateNet ctor and by the destructor cFEStateNetMessenger__cFEStateNetMessenger
    // cFEStateNetMessenger's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEStateNetMessenger::cFEStateNetMessenger stores 0x46
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateNetMessenger
    cBXString mszFoundName;         // 0x6D0 [R] cBXString: cFEStateNetMessenger::cFEStateNetMessenger stores the empty-string rep cBXString_EmptyString, the dtor
                                    //       destroys it; [U] cFEStateNetMessenger::showUserFoundPopup copies a find result's name (result + 0x8) into
                                    //       it and shows "kT_POPUP279UserFound" with it as option 0; cFEStateNetMessenger::onFoundUserPopupEvent (that
                                    //       XX
    cBXString mszSearchName;        // 0x6D4 [R] cBXString (as above); [U] cFEStateNetMessenger::startFindUser stores the name typed in the
                                    //       keyboard and submits the find ("kT_POPUP231SubmittingFind",
                                    //       LobbyMan::findPlayer); cFEStateNetMessenger::showFindUserError prints it into "kT_POPUP279InvalidName"
    int mbFoundOnline;              // 0x6D8 (name ours) [U] cFEStateNetMessenger::showUserFoundPopup copies the find result's online flag
                                    //       (online_FindPlayerEvent::mOnline); no read seen
    int mLastRefreshFrame;          // 0x6DC [R] 0; [U] onUpdate override cFEStateNetMessenger::onUpdate: when 1..59 frames have not
                                    //       passed since it (frame counter cAppMan_TheAppMan + 0x18) it only updates, else it
                                    //       stores the frame and rebuilds the list (cFEStateNetMessenger::redrawList)
    cBXString mszShownName;         // 0x6E0 (name ours) [R] cBXString (as above); [U] cFEStateNetMessenger::showBuddyDetails copies the shown
                                    //       buddy's roster name into it (cBXString_operatorE1)
    tFEStringPtrVector mNames;      // 0x6E4 [R] zeroed by cFEStateNetMessenger::cFEStateNetMessenger, freed by cFEStateNetMessenger__cFEStateNetMessenger after cFEStateNetMessenger::clearNames
                                    //       destroys every element; [U] cFEStateNetMessenger::appendFlaggedNames / cFEStateNetMessenger::rebuildNameList push_back
                                    //       cMemMan_alloc(4, "cBXString") copies of the session's buddy names,
                                    //       cFEStateNetMessenger::hasName/cFEStateNetMessenger::findNameIndex/cFEStateNetMessenger::findNameIndexByString search it by name
    int miScrollOffset;             // 0x6F4 [R] 0; [U] cFEStateNetMessenger::onWidgetMenu (onWidgetMenu override) stores the list's new top
                                    //       row (event 4), cFEStateNetMessenger::getNameIndexForRow returns it + row, cFEStateNetMessenger::onWidgetEvent adds it to
                                    //       the selected row
    int miSelectedIndex;            // 0x6F8 [R] -1; [U] cFEStateNetMessenger::selectPendingBuddy stores the index of the session's first pending
                                    //       name (cFEStateNetMessenger::findNameIndexByString) or -1; cFEStateNetMessenger::onInputBegin passes it to cFEStateNetMessenger::selectMenuItem

    // The ids the messenger's keyboard popups carry (the keyboard's miMiscData; names ours). [U]
    // cFEStateNetMessenger::onWidgetEvent opens the find-user keyboard with kKeyboardFindUser; cFEStateNet's
    // read-or-reply cFEStateNet::openPlayerMessages opens the reply keyboard with kKeyboardMessage; cFEStateNetMessenger::handleKeyboardText dispatches on them.
    enum {
        kKeyboardFindUser = 1,
        kKeyboardMessage = 2
    };

    // A buddy row's status icon (cFEStateNetMessenger::setRowStatusIcon's state; names ours). [U] cFEStateNetMessenger::setRowStatusIcon shows "IconBlocked%02d" for
    // kRowIconBlocked, "IconMessage%02d" for kRowIconMessage and "IconChallenge%02d" for kRowIconChallenge, and none
    // for any other value.
    enum {
        kRowIconBlocked = 0,
        kRowIconMessage = 1,
        kRowIconChallenge = 2
    };

    // A buddy's row class (cFEStateNetMessenger::getBuddyStatus's result; names ours). [U] cFEStateNetMessenger::getBuddyStatus returns kBuddyFlagged for a roster
    // entry with flag 0x100000 (BuddyMan::isTempEntry), kBuddyOnline when isOnline__8BuddyMani reports it online,
    // else kBuddyOffline;
    // cFEStateNetMessenger::colourRow colours the row grey, light blue or dark blue by it.
    enum {
        kBuddyFlagged = 0,
        kBuddyOffline = 1,
        kBuddyOnline = 2
    };

    cFEStateNetMessenger(cUIEngine* pEngine, cFEStateNet* pParentState);
    cFEStateNetMessenger();
    virtual ~cFEStateNetMessenger();   // g++'s own symbol _$_20cFEStateNetMessenger (the retail label renamed)
    virtual void onCreateScreen();
    virtual void onUpdate();
    virtual bool onInputBegin(cUIInput* obj);
    virtual bool onLoseTransition() { return true; }
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int event, unsigned int value);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onPopupEvent(cUIState* pPopup, unsigned int popupEvent);
    virtual void onWidgetCreate(cUIThing* pWidget);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    int getBuddyStatus(int idx);
    int getNameIndexForRow(int row);
    void handleKeyboardText();
    void startFindUser(void* text)
        __asm__("startFindUser__20cFEStateNetMessengerPCc");
    // Its own virtuals, slots 33-35 of cFEStateNetMessenger_vtbl:
    virtual void onFoundUserPopupEvent(void* popup, int event);                 // 33
    virtual void onUserActionsPopupEvent(void* popup, unsigned int kind);               // 34
    virtual void onOfflineUserActionsPopupEvent(void* popup, unsigned int kind);        // 35
    void showUserFoundPopup(online_FindPlayerEvent* src);
    void showLookingForSelfPopup();
    void showFindUserError(online_ErrorEvent* msg);
    void handleErrorEvent(int msgId, void* data);
    int onNetEvent(int eventType, void* eventData);
    void placeScrollThumb(int pos, int count);
    void selectPendingBuddy();
    void clearNames();
    void appendFlaggedNames();
    bool hasName(const char* name);
    int findNameIndex(const char* name);
    int findNameIndexByString(char** name)
        __asm__("findNameIndexByString__20cFEStateNetMessengerP9cBXString");
    void rebuildNameList();
    void showRowSelectIcon(int sel);
    bool showBuddyDetails(int idx);
    void setRowStatusIcon(unsigned int index, int state);
    void setRowName(unsigned int index, const char* str, int rosterIndex);
    void colourRow(unsigned int index, int flag);
    void redrawList();
    void selectMenuItem(int idx);
    void updatePendingHints();
    void removeStaleNames();
    void fillRow(unsigned int index, const char* name, int rosterIndex);
    virtual bool onGainTransition(bool)
    {
        publishPresence();
        return true;
    }
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void publishPresence();
};

CHECK_OFFSET(cFEStateNetMessenger, mszFoundName, 0x6D0);
CHECK_OFFSET(cFEStateNetMessenger, mszSearchName, 0x6D4);
CHECK_OFFSET(cFEStateNetMessenger, mbFoundOnline, 0x6D8);
CHECK_OFFSET(cFEStateNetMessenger, mLastRefreshFrame, 0x6DC);
CHECK_OFFSET(cFEStateNetMessenger, mszShownName, 0x6E0);
CHECK_OFFSET(cFEStateNetMessenger, mNames, 0x6E4);
CHECK_OFFSET(cFEStateNetMessenger, miScrollOffset, 0x6F4);
CHECK_OFFSET(cFEStateNetMessenger, miSelectedIndex, 0x6F8);
CHECK_SIZE(cFEStateNetMessenger, 0x6FC);
RETAIL_VTABLE_ALIAS("_vt$20cFEStateNetMessenger", "cFEStateNetMessenger_vtbl")

#endif /* FE_FESTATENETMESSENGER_H */
