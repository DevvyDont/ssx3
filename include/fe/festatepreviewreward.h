#ifndef FE_FESTATEPREVIEWREWARD_H
#define FE_FESTATEPREVIEWREWARD_H
#pragma interface

// cFEStatePreviewReward: the reward preview screen (a cFEState); the reward gallery (fe/festaterewards) creates it
// with cMemMan_alloc(0x78, "cFEStatePreviewReward").
// Size 0x78 [R] (the retail allocation; On Tour's is the same). Derives from cFEState (fe/festate.h); member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access in the methods
// falls on a member start. Enums and bools are words; members of class type are byte arrays (type in
// the comment).

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festate.h"

struct cListNode;
struct cUIEngine;
struct cUIIcon;
struct cUIScreen;
struct cUIState;
struct cUIThing;

struct cFEStatePreviewReward : public cFEState {
    // cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEStatePreviewReward
    cUIIcon* mpIcon[3];             // 0x048 [O]
    cUIThing* mpGroup[3];           // 0x054 [O]
    void* mpReward;                 // 0x060 [O]
    int mCharID;                    // 0x064 [O]
    int mRewardType;                // 0x068 [O]
    int mTextureFileIndex;          // 0x06C [O]
    int mTextureID;                 // 0x070 [O]
    int mOrientation;               // 0x074 [O]

    // Methods bound to their retail symbols by asm labels.
    cFEStatePreviewReward(cUIEngine* engine, cUIState* owner, signed char player)
        __asm__("cFEStatePreviewReward_cFEStatePreviewReward");
    cFEStatePreviewReward() __asm__("cFEStatePreviewReward_cFEStatePreviewReward1");
    void setReward(int kind, void* data) __asm__("cFEStatePreviewReward_setReward");
    void loadTexture(const char* fileName) __asm__("cFEStatePreviewReward_loadTexture");
    void updateTextureLoad() __asm__("cFEStatePreviewReward_updateTextureLoad");
    virtual ~cFEStatePreviewReward();   // g++'s own symbol _$_21cFEStatePreviewReward (the retail label renamed)
    virtual void onCreateScreen() __asm__("cFEStatePreviewReward_onCreateScreen");
    virtual void onUpdate() __asm__("cFEStatePreviewReward_onUpdate");
    virtual bool onInputBegin(cUIInput* obj) __asm__("cFEStatePreviewReward_onInputBegin");
    virtual void onWidgetCreate(cUIThing* pWidget) __asm__("cFEStatePreviewReward_onWidgetCreate");
    virtual int onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
        __asm__("cFEStatePreviewReward_onWidgetMenu");
    static int isRewardHorizontal() __asm__("cFEStatePreviewReward_isRewardHorizontal");
    static int isRewardVertical() __asm__("cFEStatePreviewReward_isRewardVertical");
    static int isRewardSquare() __asm__("cFEStatePreviewReward_isRewardSquare");
};

CHECK_OFFSET(cFEStatePreviewReward, mpIcon, 0x048);
CHECK_OFFSET(cFEStatePreviewReward, mpGroup, 0x054);
CHECK_OFFSET(cFEStatePreviewReward, mpReward, 0x060);
CHECK_OFFSET(cFEStatePreviewReward, mCharID, 0x064);
CHECK_OFFSET(cFEStatePreviewReward, mRewardType, 0x068);
CHECK_OFFSET(cFEStatePreviewReward, mTextureFileIndex, 0x06C);
CHECK_OFFSET(cFEStatePreviewReward, mTextureID, 0x070);
CHECK_OFFSET(cFEStatePreviewReward, mOrientation, 0x074);
CHECK_SIZE(cFEStatePreviewReward, 0x78);
RETAIL_VTABLE_ALIAS("_vt$21cFEStatePreviewReward", "cFEStatePreviewReward_vtbl")

#endif
