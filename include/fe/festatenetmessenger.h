#ifndef FE_FESTATENETMESSENGER_H
#define FE_FESTATENETMESSENGER_H
#pragma interface

// cFEStateNetMessenger: the online messenger: the buddies, the blocked players and those who wrote or challenged,
// with a popup of what can be done with each. docs/classes/festatenetmessenger.md has the evidence for the layout and
// the names.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festatenet.h"
#include "bx/bxstring.h"
#include "bx/ptrvector.h"

struct cBXString;

// Their vector's _M_insert_aux (fe/debuglobbymenus.cpp).
extern "C" void vector_cBXString_M_insert_aux(vector<cBXString*>* self, cBXString** pos, cBXString* const& x);

inline void vector_insertAux(vector<cBXString*>* self, cBXString** pos, cBXString* const& x)
{
    vector_cBXString_M_insert_aux(self, pos, x);
}

struct cFEStateNetHelpPopup;
namespace online {
struct ErrorEvent;                  // online/onlineevent.h
struct FindPlayerEvent;             // online/onlineevent.h
}
typedef online::ErrorEvent online_ErrorEvent;
typedef online::FindPlayerEvent online_FindPlayerEvent;

struct cFEStateNetMessenger : public cFEStateNet {
    cBXString mszFoundName;         // 0x6D0
    cBXString mszSearchName;        // 0x6D4
    int mbFoundOnline;              // 0x6D8 (name ours)
    int mLastRefreshFrame;          // 0x6DC
    cBXString mszShownName;         // 0x6E0 (name ours)
    vector<cBXString*> mNames;      // 0x6E4
    int miScrollOffset;             // 0x6F4
    int miSelectedIndex;            // 0x6F8

    // miMiscData of the messenger's keyboard popups (names ours).
    enum {
        kKeyboardFindUser = 1,
        kKeyboardMessage = 2
    };

    // setRowStatusIcon's state (names ours).
    enum {
        kRowIconBlocked = 0,
        kRowIconMessage = 1,
        kRowIconChallenge = 2,
        kRowIconNone = 3
    };

    // getBuddyStatus's result (names ours).
    enum {
        kBuddyFlagged = 0,
        kBuddyOffline = 1,
        kBuddyOnline = 2
    };

    cFEStateNetMessenger(cUIEngine* pEngine, cFEStateNet* pParentState);
    cFEStateNetMessenger();
    virtual ~cFEStateNetMessenger();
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
    void startFindUser(const char* name);
    // Its own virtuals, slots 33-35:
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
    int findNameIndexByString(cBXString* name);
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
    // Overrides of base-class virtuals.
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
