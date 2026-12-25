#ifndef FE_FESTATEUBERTRICK_H
#define FE_FESTATEUBERTRICK_H
#pragma interface

// cFEStateUberTrick: the store's uber trick screen (a cFEState). Methods in fe/festateubertrick and
// fe/festateubertrick.
// Size 0x60 [R] (the retail allocation; On Tour's is the same). Derives from cFEState (fe/festate.h); member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access in the methods
// falls on a member start. Enums and bools are words; members of class type are byte arrays (type in
// the comment).

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festate.h"

struct cListNode;
struct cTextureElement;
struct cUIEngine;
struct cUIMenu;
struct cUIScreen;
struct cUIState;

struct cFEStateUberTrick : public cFEState {
    // cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEStateUberTrick
    int mbModelVisible;             // 0x048 [O] bool
    cUIMenu* mpMainMenu;            // 0x04C [O]
    cUIMenu* mpTrickMenu;           // 0x050 [O]
    cTextureElement* mpCheckmark;   // 0x054 [O]
    cTextureElement* mpCheckbox;    // 0x058 [O]
    cTextureElement* mpDollarSign;  // 0x05C [O]

    cFEStateUberTrick(cUIEngine* engine, signed char userNum);
    void activateMainMenu();
    void activateTrickMenu();
    void costVisible(int on);
    void previewVisible(int on);
    void trickVisible(int on);
    void updateTrickMenu();
    void updateTrickMenuEntry();
    virtual ~cFEStateUberTrick();   // g++'s own symbol _$_17cFEStateUberTrick (the retail label renamed)
    virtual void onCreateScreen();
    virtual void onDestroyScreen();
    virtual bool onGainTransition(bool on);
    virtual void onUpdate();
    virtual void onWidgetCreate(cUIThing* widget);
    virtual void onPopupEvent(cUIState* item, unsigned int msg);
    virtual void onWidgetEvent(cUIThing* item, unsigned int msg);
    virtual void onGainFocus(cUIState* prevState);
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int);
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void onMenuGainFocus(cUIGroup* pRootGroup);
};

CHECK_OFFSET(cFEStateUberTrick, mbModelVisible, 0x048);
CHECK_OFFSET(cFEStateUberTrick, mpMainMenu, 0x04C);
CHECK_OFFSET(cFEStateUberTrick, mpTrickMenu, 0x050);
CHECK_OFFSET(cFEStateUberTrick, mpCheckmark, 0x054);
CHECK_OFFSET(cFEStateUberTrick, mpCheckbox, 0x058);
CHECK_OFFSET(cFEStateUberTrick, mpDollarSign, 0x05C);
CHECK_SIZE(cFEStateUberTrick, 0x60);
RETAIL_VTABLE_ALIAS("_vt$17cFEStateUberTrick", "cFEStateUberTrick_vtbl")

#endif
