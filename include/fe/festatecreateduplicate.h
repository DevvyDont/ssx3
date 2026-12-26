#ifndef FE_FESTATECREATEDUPLICATE_H
#define FE_FESTATECREATEDUPLICATE_H
#pragma interface

// cFEStateCreateDuplicate: the server refused a new account or persona name; offers the names it proposes, or another
// try. docs/classes/festatecreateduplicate.md has the evidence for the layout and the names.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festatenet.h"

struct tLobbyAccount;

struct cFEStateNetHelpPopup;
struct cUIState;

struct cFEStateCreateDuplicate : public cFEStateNet {
    int mbAccount;                  // 0x6D0
    int mbAskSave;                  // 0x6D4
    tLobbyAccount* mpAccount;       // 0x6D8
    int unk_6DC;                    // 0x6DC no access seen (inside the 0x6E0 allocation)

    enum { kNumNames = 4 };              // suggested names; the row after them asks for another (name ours)

    cFEStateCreateDuplicate(cUIEngine* pEngine, int bAccount)
        __asm__("__23cFEStateCreateDuplicateP9cUIEnginei");
    cFEStateCreateDuplicate() : cFEStateNet(0, 0) {}
    virtual ~cFEStateCreateDuplicate() {}
    virtual void onCreateScreen();
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onUpdate();
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    virtual void onWidgetCreate(cUIThing* pWidget);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void resubmitAccount();
    void createPersona(const char* name);
    void showNameSuggestions();
    int onNetEvent(int id, void* data);
    void onVerifyPopupEvent(cUIState* popup, int event);
    void onSaveAccountPopupEvent(cUIState* popup, int kind);
    void onAccountMemPopupEvent(cUIState* popup, int event);
    int isOnlineState() { return 0; }
};

CHECK_OFFSET(cFEStateCreateDuplicate, mbAccount, 0x6D0);
CHECK_OFFSET(cFEStateCreateDuplicate, mbAskSave, 0x6D4);
CHECK_OFFSET(cFEStateCreateDuplicate, mpAccount, 0x6D8);
CHECK_OFFSET(cFEStateCreateDuplicate, unk_6DC, 0x6DC);
CHECK_SIZE(cFEStateCreateDuplicate, 0x6E0);
RETAIL_VTABLE_ALIAS("_vt$23cFEStateCreateDuplicate", "cFEStateCreateDuplicate_vtbl")

#endif /* FE_FESTATECREATEDUPLICATE_H */
