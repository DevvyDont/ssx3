#ifndef FE_FESTATEAUTHDNAS_H
#define FE_FESTATEAUTHDNAS_H
#pragma interface

// The DNAS authentication popups, which cFEStateNetConfig pushes.
//
// cFEStateAuthDNAS: runs the authentication and tells its parent how it went.
//
// cFEStateAuthDNASError: shows the error's three texts.
//
// docs/classes/festateauthdnas.md has the evidence for the layouts and the names.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"

struct DNASMan;
#include "fe/festatenet.h"

struct cUIThing;

struct cFEStateAuthDNAS : public cFEStateNet {
    // miState (names ours).
    enum { kState_Loading = 1, kState_Checking = 2, kState_Done = 3, kState_Cancelling = 4 };

    DNASMan* mpAuth;                // 0x6D0
    cUIText* mpTextAuth;            // 0x6D4
    cUIText* mpTextCancel;          // 0x6D8
    cUIThing* mpXButton;            // 0x6DC
    cUIThing* mpSubmitRect;         // 0x6E0
    int miState;                    // 0x6E4
    char unk_6E8[0xC];              // 0x6E8 no access seen
    int unk_6F4;                    // 0x6F4
    int unk_6F8;                    // 0x6F8
    unsigned short* mpustrText;     // 0x6FC

    cFEStateAuthDNAS(cUIEngine* pEngine, cFEStateNet* pParentState) __asm__("__16cFEStateAuthDNASP9cUIEngineP11cFEStateNet");
    cFEStateAuthDNAS() : cFEStateNet(0, 0)
    {
        mpAuth = 0;
        mpTextAuth = 0;
        miState = 0;
        unk_6F4 = 2;
        unk_6F8 = 0x1E;
        mpustrText = 0;
    }
    virtual ~cFEStateAuthDNAS();
    virtual void onCreateScreen();
    virtual bool onInputBegin(cUIInput* obj);
    virtual void onUpdate();
    virtual bool onLoseTransition() { return true; }
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int);
    virtual void onWidgetCreate(cUIThing* pWidget);
    int isOnlineState() { return 0; }
    virtual int handleEvent(int msg, void* pParam);
    virtual bool onGainTransition(bool) { return true; }
    virtual void publishPresence() {}
};

CHECK_OFFSET(cFEStateAuthDNAS, mpAuth, 0x6D0);
CHECK_OFFSET(cFEStateAuthDNAS, mpTextAuth, 0x6D4);
CHECK_OFFSET(cFEStateAuthDNAS, mpTextCancel, 0x6D8);
CHECK_OFFSET(cFEStateAuthDNAS, mpXButton, 0x6DC);
CHECK_OFFSET(cFEStateAuthDNAS, mpSubmitRect, 0x6E0);
CHECK_OFFSET(cFEStateAuthDNAS, miState, 0x6E4);
CHECK_OFFSET(cFEStateAuthDNAS, unk_6E8, 0x6E8);
CHECK_OFFSET(cFEStateAuthDNAS, unk_6F4, 0x6F4);
CHECK_OFFSET(cFEStateAuthDNAS, unk_6F8, 0x6F8);
CHECK_OFFSET(cFEStateAuthDNAS, mpustrText, 0x6FC);
CHECK_SIZE(cFEStateAuthDNAS, 0x700);
RETAIL_VTABLE_ALIAS("_vt$16cFEStateAuthDNAS", "cFEStateAuthDNAS_vtbl")

struct cFEStateAuthDNASError : public cFEStateNet {
    unsigned short* mpustrBody;     // 0x6D0
    unsigned short* mpustrFooter;   // 0x6D4
    unsigned short* mpustrTitle;    // 0x6D8
    cUIText* mpFooter;              // 0x6DC
    cUIText* mpBody;                // 0x6E0
    cUIText* mpTitle;               // 0x6E4

    cFEStateAuthDNASError(cUIEngine* pEngine, cFEStateNet* pParentState, unsigned short* pustrBody,
        unsigned short* pustrFooter, unsigned short* pustrTitle)
        __asm__("__21cFEStateAuthDNASErrorP9cUIEngineP11cFEStateNetPUsN23");
    virtual ~cFEStateAuthDNASError();
    cFEStateAuthDNASError() : cFEStateNet(0, 0)
    {
        mpustrBody = 0;
        mpustrFooter = 0;
        mpustrTitle = 0;
    }
    // onWidgetCreate is declared first: the vtable's key function.
    virtual void onWidgetCreate(cUIThing* obj);
    virtual bool onGainTransition(bool on);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual bool onLoseTransition() { return true; }
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int);
    int isOnlineState() { return 0; }
    virtual int handleEvent(int msg, void* pParam);
    virtual void onCreateScreen();
    virtual void publishPresence() {}
};

CHECK_OFFSET(cFEStateAuthDNASError, mpustrBody, 0x6D0);
CHECK_OFFSET(cFEStateAuthDNASError, mpustrFooter, 0x6D4);
CHECK_OFFSET(cFEStateAuthDNASError, mpustrTitle, 0x6D8);
CHECK_OFFSET(cFEStateAuthDNASError, mpFooter, 0x6DC);
CHECK_OFFSET(cFEStateAuthDNASError, mpBody, 0x6E0);
CHECK_OFFSET(cFEStateAuthDNASError, mpTitle, 0x6E4);
CHECK_SIZE(cFEStateAuthDNASError, 0x6E8);
RETAIL_VTABLE_ALIAS("_vt$21cFEStateAuthDNASError", "cFEStateAuthDNASError_vtbl")

#endif /* FE_FESTATEAUTHDNAS_H */
