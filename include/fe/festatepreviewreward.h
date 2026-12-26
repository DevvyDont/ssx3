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
    enum { kSquare = 0, kHorizontal = 1, kVertical = 2, kNumOrientations = 3 };     // mOrientation (names ours)

    // cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of
    // cUIState (ui/uistate.h, 0x48)
    // --- cFEStatePreviewReward
    cUIIcon* mpIcon[kNumOrientations];             // 0x048 [O]
    cUIThing* mpGroup[kNumOrientations];           // 0x054 [O]
    void* mpReward;                 // 0x060 [O]
    int mCharID;                    // 0x064 [O]
    int mRewardType;                // 0x068 [O]
    int mTextureFileIndex;          // 0x06C [O]
    int mTextureID;                 // 0x070 [O]
    int mOrientation;               // 0x074 [O]

    // Methods bound to their retail symbols by asm labels.
    cFEStatePreviewReward(cUIEngine* pEngine, cUIState* pParentState, signed char userNum)
        __asm__("__21cFEStatePreviewRewardP9cUIEngineP8cUIStateSc");
    cFEStatePreviewReward() : cFEState(0) {}
    void setReward(int rewardType, void* pReward);
    void loadTexture(const char* fileName);
    void updateTextureLoad();
    virtual ~cFEStatePreviewReward();   // g++'s own symbol _$_21cFEStatePreviewReward (the retail label renamed)
    virtual void onCreateScreen();
    virtual void onUpdate();
    virtual bool onInputBegin(cUIInput* pInput);
    virtual void onWidgetCreate(cUIThing* pWidget);
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int);
    static int isRewardHorizontal() { return 0; }
    static int isRewardVertical() { return 0; }
    static int isRewardSquare() { return 1; }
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
