#include "common.h"
#include "eeasm.h"
#include "minmax.h"
#include "be/beinterface.h"
#include "be/beintplayer.h"
#include "ui/uimenu.h"
#include "ui/uiicon.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "fe/ferider.h"
#include "be/berewarddb.h"
#include "fe/fereal.h"
#include "fe/festatecharsetup.h"
#include "ui/uistate.h"
#include "ui/uiinput.h"
#include "ui/uithing.h"
#include "be/beintnewrace.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "fe/festatecharselect.h"
#include "main/ssxapp.h"
#include "pc_hook.h"
#include "units.h"
#include "animation/rideranimbase.h"
#include "be/be.h"
#include "be/beintcharacter.h"
#include "be/beintreward.h"
#include "be/beintstat.h"
#include "fe/fecustom.h"
#include "ui/uiprogress.h"
#include "ui/uiscreen.h"
#if !RETAIL_VTABLES
// Host build: the classes constructed and the game's tagged operator new (cMemMan_alloc) for the new-expressions
// below; the PS2 build calls the constructors by their C names.
#include "fe/festateoptions.h"
#include "fe/festateprofile.h"
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

/**
 * Creates the character-select screen "08sel_char" and sets up the front-end camera and rider view.
 *
 * The camera (cFE::mCamera) gets (0, 200, 0) and the origin, probably position and target (cSimpleCamera_setupCamWithPosAndTarget),
 * and a field of view of 0.436 (25 degrees). Calls cFERider_setVisible with 0 on the user's front-end rider, sets
 * +0x80 to 1, +0x5C to -1 and +0x58 and +0x60 to 0.
 */
void cFEStateCharSelect::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("08sel_char"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cFE* cam = SSXApp->RealFE;
    t4Vector pos;
    pos.x = 0.0f;
    pos.y = 200.0f;
    pos.z = 0.0f;
    pos.w = 1.0f;
    t4Vector lookAt;
    lookAt.x = 0.0f;
    lookAt.y = 0.0f;
    lookAt.z = 0.0f;
    lookAt.w = 1.0f;
    cam->mCamera.setupCamWithPosAndTarget(&pos, &lookAt);
    cam->mCamera.View = deg2rad(25.0f);
    SSXApp->RealFE->mRiderManager.getHuman1(mUserNum)->setVisible(0);
    mbDraw3D = 1;
    mPan = -1.0f;
    mZoom = 0.0f;
    mPlayerRotation = 0.0f;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_onDestroyScreen);
#ifdef SKIP_ASM

/**
 * Destroys the character-select screen; off game path 0 it first resets the user's front-end rider.
 *
 * The rider (cFE::mRiderManager slot for mUserNum) gets cFERider_setVisible with 0, then cUIState_onDestroyScreen()
 * runs.
 */
void cFEStateCharSelect::onDestroyScreen()
{
    cBE::getBE()->getInterface(0);
    cFE* mgr = SSXApp->RealFE;
    if (((char*)mgr) != 0 && cBENewRaceInterface_newRace.cGamePath != 0) {
        mgr->mRiderManager.getHuman1(mUserNum)->setVisible(0);
    }
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_onGainTransition);
#ifdef SKIP_ASM
extern "C" void cFEStateCharSelect_updateWidget(void* self, int index, signed char charID);

/**
 * Shows the stats of the player's current character when the character-select gain transition starts.
 *
 * When @p on is nonzero, reads the character id for mUserNum from the new-player interface and passes both to
 * cFEStateCharSelect_updateWidget(), which fills the seven stat texts and bars and the overall average.
 *
 * @param on  the state's first-time flag as passed by the state stack; nonzero on the transition's first call
 * @return always 0
 */
bool cFEStateCharSelect::onGainTransition(bool on)
{
    if (on != 0) {
        int id = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
        updateWidget(mUserNum, id);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_onGainFocus);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void cFEStateCharSelect_updateCharacter3DPos(cFEStateCharSelect* self);
extern signed char cFEStateCharSelect_characterOrder[];

/**
 * Gives the character-select screen the focus: selects the player's character in "Menu" and shows the rider.
 *
 * Finds the player's character among the 10 selectable ones (cFEStateCharSelect_characterOrder) and selects its entry. The front-end
 * rider is then set to cFEStateCharSelect_characterOrder[0] (not the player's character), its +0xCCC cleared, and cFEStateCharSelect_updateCharacter3DPos
 * places it before cUIState_onGainFocus() runs.
 *
 * @param pPrevState  the state that had focus before, passed on
 */
void cFEStateCharSelect::onGainFocus(cUIState* pPrevState)
{
    int i = 0;
    int id = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
    for (; i < 10; i++) {
        if (cFEStateCharSelect_characterOrder[i] == id) {
            cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu"));
            if (menu != 0)
                menu->setSelectedByIndex(i);
            break;
        }
    }
    SSXApp->RealFE->mRiderManager.setHumanCharacter(mUserNum, cFEStateCharSelect_characterOrder[0], 0);
    cFERider* feRider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
    feRider->mAnimateBoard = 0;
    updateCharacter3DPos();
    cUIState::onGainFocus(pPrevState);
}
#endif


//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_onRender2D__FPv);
#ifdef SKIP_ASM
/**
 * Renders the character-select state's 2D layer with the shared UI-state render routine cUIState_onRender2D().
 */
void cFEStateCharSelect::onRender2D()
{
    cUIState::onRender2D();
    PC_HOOK(char_select_render, this); // PC: Change rider's online frame over it (pc/hub/hubriders.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_onUpdate);
#ifdef SKIP_ASM

/**
 * Updates the character-select state: poses the front-end rider model, then runs the base UI-state update.
 *
 * cFEStateCharSelect_updateCharacter3DPos() places and turns the rider model once it is loaded and restarts its animation when the state
 * asks for it. cUIState_onUpdate() is the base UI-state update, which dispatches controller input to the state and
 * its screens.
 */
void cFEStateCharSelect::onUpdate()
{
    updateCharacter3DPos();
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_onInputBegin);
#ifdef SKIP_ASM
static inline float clamp_1450(float v, float lo, float hi)
{
    if (v >= lo) return MinOf(v, hi);
    return lo;
}

/**
 * Lets the player turn and adjust the character model on the select screen with the analogue inputs.
 *
 * While input 35 is held, axis 38 times 3 turns the model (+0x60, degrees, wrapped to 0-360). Inputs 33 and
 * 34 change +0x58 (clamped to 0-1) and +0x5C (clamped to -1-1) by their axes (36, 37) times -0.1.
 *
 * @param pInput  the input object
 * @return 1 when any of the values changed, else 0
 */
bool cFEStateCharSelect::onInputBegin(cUIInput* pInput)
{
    int changed = 0;
    if (pInput->isCamRotate()) {
        mPlayerRotation += pInput->getCamRotate() * 3.0f;
        if (mPlayerRotation >= 360.0f) {
            float angle = mPlayerRotation;
            do
                angle -= 360.0f;
            while (angle >= 360.0f);
            mPlayerRotation = angle;
        }
        float angle = mPlayerRotation;
        float minAngle = 0.0f;
        if (angle < minAngle) {
            float wrapped;
            do {
                wrapped = angle + 360.0f;
                angle = wrapped;
            } while (wrapped < minAngle);
            mPlayerRotation = wrapped;
        }
        changed = 1;
    }
    if (pInput->isCamZoom()) {
        mZoom = clamp_1450(mZoom + pInput->getCamZoom() * -0.1f, 0.0f, 1.0f);
        changed = 1;
    }
    if (pInput->isCamPan()) {
        mPan = clamp_1450(mPan + pInput->getCamPan() * -0.1f, -1.0f, 1.0f);
        changed = 1;
    }
    return changed;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
struct cUIText;
extern signed char cFEStateCharSelect_characterOrder[];
struct sCharKey_1620 { char c[2]; };
extern sCharKey_1620 str_0[];

/**
 * Sets up the character-select widgets: the name menu, the titles and the ten character names.
 *
 * "names menu" gets flag bit 0 cleared and bit 7 set. On kGAMEPATH_MULTIPLAYER "titlesel_character" is hidden and
 * "titlesel_character_multi" shows the player 1 or 2 title (by mUserNum); on other paths that one is hidden.
 * Texts "0" to "9" get the selectable characters' names, their index as id, and start hidden.
 *
 * @param pWidget  the widget being created
 */
void cFEStateCharSelect::onWidgetCreate(cUIThing* pWidget)
{
    int hashName = pWidget->mHashName;
    if (hashName == GetHashValue32("names menu")) {
        pWidget->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        pWidget->mAttr.mWrap = true;   // tAttrThing: mOrientation off, mWrap on
        return;
    }
    cBE::getBE()->getInterface(0);
    if (hashName == GetHashValue32("titlesel_character")
        && cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        pWidget->setVisible(0);
        return;
    }
    if (hashName == GetHashValue32("titlesel_character_multi")) {
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
            switch (mUserNum) {
            case 0:
                ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_TITLEPlayer1SelectCharacter"));
                break;
            case 1:
                ((cUIText*)pWidget)->setUnicodeStringByID(GetHashValue32("kT_TITLEPlayer2SelectCharacter"));
                break;
            }
            return;
        }
        pWidget->setVisible(0);
        return;
    }
    sCharKey_1620 key = str_0[0];
    for (int i = 0; i < 10; i++) {
        key.c[0] = '0' + i;
        if (hashName == GetHashValue32(key.c)) {
            ((cUIText*)pWidget)->setAsciiString(
                    (const char*)((cBECharacterInterface*)cBE::getBE()->getInterface(
                    2))->getShortNameByCharacter(cFEStateCharSelect_characterOrder[i], 0));
            pWidget->setMiscData(i);
            pWidget->setVisible(0);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_onWidgetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateOptions_cFEStateOptions1(void* mem, void* owner, int a2);
extern "C" void* cFEStateProfileLoad_cFEStateProfileLoad(void* mem, void* owner, int a2, unsigned char a3);
extern "C" void cFECustom_setPlayerCtrlMask(void* self, char rider, unsigned char mask);
extern "C" void cFEStateCharSelect_updateWidget(void* self, int index, signed char charID);
extern signed char cFEStateCharSelect_characterOrder[];

static inline char* riderSlot_17E8(cFEStateCharSelect* self)
{
    return (char*)SSXApp->RealFE->mRiderManager.getHuman1(self->mUserNum);
}


/**
 * Handles character-select events: picking or highlighting a character, back, options and profile load.
 *
 * kONNEXT sets +0xC20 (clearing +0xC1C) on the user's front-end rider, stores the controller, the character and +0x4C
 * in the player table, commits it, records the controller mask (cFECustom_setPlayerCtrlMask) and pushes the custom
 * interface's next state. kONGAINFOCUS shows the highlighted name and its stats (cFEStateCharSelect_updateWidget) and
 * stores the choice; kONLOSEFOCUS hides the name. kONPREV pushes the previous state; kONOPTION opens "FEOptions"
 * (state bits 0x100); kONMISC opens "cFEStateProfileLoad" for this controller.
 *
 * @param pWidget  the widget (ignored when 0); its miscellaneous data (mMiscData) is the character index
 * @param event  the widget event
 */
// Character select: widget event handler.
void cFEStateCharSelect::onWidgetEvent(cUIThing* pWidget, unsigned int event)
{
    cUIThing* widget = pWidget;
    if (widget == 0)
        return;
    if (PC_HOOK_HANDLED(char_select_event, this, widget, event))
        return;                             // PC: Change rider, back to the online hub's Riders (pc/hub/hubriders.cpp)
    switch (event) {
    case cUIState::kONNEXT: {
        int on = 1;
        cFERider* feRider = (cFERider*)riderSlot_17E8((this));
        feRider->mSelected = on;
        feRider->mCustomized = 0;
        int rider = mUserNum;
        int player = mCurrentCtrl;
        int ch = cFEStateCharSelect_characterOrder[widget->mMiscData];
        int board = mCheatCharID;
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        iface->setPlayerCtrlID(rider, player);
        iface->setPlayerCharID(rider, ch);
        iface->setPlayerCheatCharID(rider, board);
        iface->submit();
        unsigned char mask = on << mCurrentCtrl;
        cFECustom_setPlayerCtrlMask(*(void**)(char*)mpEngine, mUserNum, mask);
        cUIState* st = mpEngine->mpCustom->getNextState(this, widget->mMiscData);
        if (((void*)st) != 0)
            mpEngine->mStateStack.push(st);
        ((cFERider*)riderSlot_17E8((this)))->setVisible(0);
        mbDraw3D = 0;
        break;
    }
    case cUIState::kONPREV: {
        cUIState* st = mpEngine->mpCustom->getPrevState(this, widget->mMiscData);
        if (((void*)st) != 0) {
            mpEngine->mStateStack.push(st);
            ((cFERider*)riderSlot_17E8((this)))->setVisible(0);
            mbDraw3D = 0;
        }
        break;
    }
    case cUIState::kONGAINFOCUS: {
        widget->setVisible(1);
        updateWidget(mUserNum, cFEStateCharSelect_characterOrder[widget->mMiscData]);
        int rider = mUserNum;
        int player = mCurrentCtrl;
        int ch = cFEStateCharSelect_characterOrder[widget->mMiscData];
        int board = mCheatCharID;
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        iface->setPlayerCtrlID(rider, player);
        iface->setPlayerCharID(rider, ch);
        iface->setPlayerCheatCharID(rider, board);
        iface->submit();
        break;
    }
    case cUIState::kONLOSEFOCUS:
        widget->setVisible(0);
        break;
    case cUIState::kONSTART:
    case cUIState::kONSELECT:
        break;
    case cUIState::kONOPTION: {
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        iface->setPlayerCtrlID(mUserNum, mCurrentCtrl);
        iface->submit();
#if RETAIL_VTABLES
        cUIState* st = (cUIState*)cFEStateOptions_cFEStateOptions1(cMemMan_alloc(84, "FEOptions", 0x100, 0),
                                                                   (char*)mpEngine, 1);
#else
        cUIState* st = new ("FEOptions", 0x100, 0) cFEStateOptions(mpEngine, 1);
#endif /* RETAIL_VTABLES */
        st->mAttrState = (st->mAttrState & ~0x3F00) | 0x100;
        mpEngine->mStateStack.pushSpecial(st, false, false);
        ((cFERider*)riderSlot_17E8((this)))->setVisible(0);
        mbDraw3D = 0;
        break;
    }
    case cUIState::kONMISC: {
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        iface->setPlayerCtrlID(mUserNum, mCurrentCtrl);
        iface->submit();
#if RETAIL_VTABLES
        cUIState* st = (cUIState*)cFEStateProfileLoad_cFEStateProfileLoad(cMemMan_alloc(640, "cFEStateProfileLoad",
                0x100, 0), (char*)mpEngine, 2, 1 << mCurrentCtrl);
#else
        cUIState* st = new ("cFEStateProfileLoad", 0x100, 0) cFEStateProfileLoad(mpEngine, 2, 1 << mCurrentCtrl);
#endif /* RETAIL_VTABLES */
        mpEngine->mStateStack.push(st);
        char* top = *(char**)(char*)mpEngine;
        if (top != 0)
            *(int*)(top + 0xC) = 9;
        ((cFERider*)riderSlot_17E8((this)))->setVisible(0);
        mbDraw3D = 0;
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_updateWidget);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
struct cUIText;
extern "C" double fptodp(float f);
extern "C" void* memset(void* dst, int c, int n);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_pct_1f;
struct sStr9_181BD0 { char c[9]; };
struct sStr4_181BD0 { char c[4]; };
extern sStr9_181BD0 str_NumAttr0;
extern char str_0pb[];

// PORT: the unit declares cFEStateCharSelect_updateWidget with an int index; the body sign-extends both id arguments.

/**
 * Fills the character-select stats widgets for a character and puts it on the user's front-end rider.
 *
 * Reads the 7 attribute ratings from the player interface (cBE_getInterface kind 3: cBEStatInterface_getHumanAccel, cBEStatInterface_getHumanEdging,
 * cBEStatInterface_getHumanSpeed, cBEStatInterface_getHumanSpin, cBEStatInterface_getHumanStability, cBEStatInterface_getHumanToughness, cBEStatInterface_getHumanTrick). For attribute i it finds the text
 * "NumAttr<i>" and the bar "<i>pb" on the screen (+0x40); when both exist it shows the text with rating * 0.2 ("%.1f"),
 * sets the bar's style (+0x80) to 55 and its value to the rating (at least 0). The total, rounded down to a multiple of
 * 5, gives "NumAttrOver" (total / 35, "%.1f") and the "overall" bar (total / 7); neither of these two lookups is
 * null-checked. Finally sets the user's rider to the character (cFERiderManager_setHumanCharacter on the front end's rider manager at
 * +0xB0, flag 0).
 *
 * @param rider  the user (controller) index
 * @param charID  the character id
 */
void cFEStateCharSelect::updateWidget(signed char rider, signed char charID)
{
    sStr9_181BD0 name = str_NumAttr0;
    char bar[8];
    *(sStr4_181BD0*)bar = *(sStr4_181BD0*)str_0pb;
    memset(bar + 4, 0, 4);
    char buf[100];
    int stats[7];
    float k = 0.2f;
    cBEStatInterface* iface = (cBEStatInterface*)cBE::getBE()->getInterface(3);
    stats[0] = iface->getHumanAccel(rider, charID);
    stats[1] = iface->getHumanEdging(rider, charID);
    stats[2] = iface->getHumanSpeed(rider, charID);
    stats[3] = iface->getHumanSpin(rider, charID);
    stats[4] = iface->getHumanStability(rider, charID);
    stats[5] = iface->getHumanToughness(rider, charID);
    stats[6] = iface->getHumanTrick(rider, charID);
    PC_HOOK(char_select_stats, this, charID, stats); // PC: online, every rider's maximum (pc/hub/hubriders.cpp)
    int total = 0;
    for (int i = 0; i < 7; i++) {
        name.c[7] = '0' + i;
        cUIText* statText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name.c));
        bar[0] = '0' + i;
        char* statBar = (char*)mpScreen->getObjectByHashName(GetHashValue32(bar));
        if (statText != 0 && statBar != 0) {
            int statValue = stats[i];
            int barValue = MaxOf(statValue, 0);
            total += statValue;
            sprintf(buf, &str_pct_1f, fptodp((float)statValue * k));
            statText->setVisible(1);
            statText->setAsciiString(buf);
            *(int*)(statBar + 0x80) = 55;
            ((cUIProgress*)statBar)->setValue(barValue);
        }
    }
    total -= total % 5;
    char* ovr = "overall";
    cUIText* avg = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("NumAttrOver"));
    sprintf(buf, &str_pct_1f, fptodp((float)total * 0.028571429f));
    avg->setAsciiString(buf);
    char* ob = (char*)mpScreen->getObjectByHashName(GetHashValue32(ovr));
    *(int*)(ob + 0x80) = 55;
    ((cUIProgress*)ob)->setValue(total / 7);
    SSXApp->RealFE->mRiderManager.setHumanCharacter(rider, charID, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSelect_updateCharacter3DPos);
#ifdef SKIP_ASM
extern "C" void fSinCos(float* s, float* c, float angle);

struct sQuat_181EF0
{
    float x, y, z, w;
    sQuat_181EF0() {}
    // Assigns w first, like the w-first quaternion ctors elsewhere (CHEATSHEET "Quaternions").
    sQuat_181EF0(float ax, float ay, float az, float aw) { w = aw; x = ax; y = ay; z = az; }
} __attribute__((aligned(16)));


extern sQuat_181EF0 t4vect_XAxis;
extern sQuat_181EF0 t4vect_YAxis;
extern sQuat_181EF0 t4vect_ZAxis;

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sQuat_181EF0 QuatMul_181EF0(const sQuat_181EF0& a, const sQuat_181EF0& b)
{
#if EE_INLINE_ASM
    sQuat_181EF0 r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sQuat_181EF0 r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline sQuat_181EF0 AxisAngle_181EF0(const sQuat_181EF0& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return sQuat_181EF0(s * axis.x, s * axis.y, s * axis.z, c);
}

/**
 * Places the user's front-end rider on the character-select screen and shows it once its model is loaded.
 *
 * Gets the rider for the user (+0x44) from the rider manager (cFERiderManager_getHuman1). When it has a valid character loaded (id
 * below 10, +0xCB8 and +0xCB4 set) and the state's +0x80 flag is set: sets the rider pose (cFERider_setPose) to position
 * (136, -250, -82) turned about Z by the model angle (+0x60, degrees) + 100; when +0x54 is set, resets the rider
 * animation (+0xC) and plays animation 434, clears the rider's +0xCCC and +0x54; moves the board out of view to (0,
 * 10000, 0) (cFERider_setBoardPose) and makes the rider visible (cFERider_setVisible).
 *
 */
void cFEStateCharSelect::updateCharacter3DPos()
{
    cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
    int ok = 0;
    if (*(unsigned int*)rider < 10 && rider->mDoneLoadingTextures != 0) {
        ok = rider->mCompiledModel != 0;
    }
    if (ok && mbDraw3D != 0) {
        sQuat_181EF0 pos;
        tPose xf;
        float ang = mPlayerRotation;
        {
            sQuat_181EF0 position;
            position.x = 136.0f;
            position.y = -250.0f;
            position.z = -82.0f;
            position.w = 1.0f;
            pos = position;
            (*(sQuat_181EF0*)&xf.P) = position;
            (*(sQuat_181EF0*)&xf.Q).x = 0.0f;
            (*(sQuat_181EF0*)&xf.Q).y = 0.0f;
            (*(sQuat_181EF0*)&xf.Q).z = 0.0f;
            (*(sQuat_181EF0*)&xf.Q).w = 1.0f;
            (*(sQuat_181EF0*)&xf.Q) = QuatMul_181EF0((*(sQuat_181EF0*)&xf.Q), AxisAngle_181EF0(t4vect_XAxis, 0.0f));
        }
        (*(sQuat_181EF0*)&xf.Q) = QuatMul_181EF0((*(sQuat_181EF0*)&xf.Q), AxisAngle_181EF0(t4vect_YAxis, 0.0f));
        ang += 100.0f;
        ang *= deg2rad(1.0f);
        (*(sQuat_181EF0*)&xf.Q) = QuatMul_181EF0((*(sQuat_181EF0*)&xf.Q), AxisAngle_181EF0(t4vect_ZAxis, ang));
        rider->setPose(xf);
        if (mbIsFirst != 0) {
            void* anim = rider->mpRiderAnim;
            if (anim != 0) {
                ((cRiderAnimBase*)anim)->reset();
                ((cRiderAnimBase*)anim)->play(434, false, -1.0f);
            }
            rider->mAnimateBoard = 0;
            mbIsFirst = 0;
        }
        {
            sQuat_181EF0 position;
            position.x = 0.0f;
            position.y = 10000.0f;
            position.z = 0.0f;
            position.w = 1.0f;
            (*(sQuat_181EF0*)&xf.P) = position;
        }
        rider->setBoardPose(xf);
        rider->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCheatCharSelect_cFEStateCheatCharSelect);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" int cUITextureBank_getElementByHashname(void* self, int id);
extern char* cFEStateCheatCharSelect_facePicTable[];

/**
 * Constructs the cheat-character select state for a user and a base character.
 *
 * Builds the UI state (cUIState_cUIState1), sets state id 10, the cFEStateCheatCharSelect_vtbl vtable and the user.
 * Entry 0 is the base character itself: id 0, its face picture (cFEStateCheatCharSelect_facePicTable[@p slot], looked up in the engine's texture
 * bank) and its name (cBECharacterInterface_getShortNameByCharacter on interface 2). Then every reward-database
 * character (cBERewardInterface_getDB) that cBERewardInterface_isCheatCharOwned reports as owned by the user for @p
 * slot is appended with its id, picture and name (30 entries at most). Clears mCheatCharID, the six picture widgets and
 * mDone, and stores cFECustom_getPlayerCtrlMask's value for the user in mCtrlBits.
 *
 * @param engine  the UI engine
 * @param owner   the parent state
 * @param player  the user (controller) index
 * @param slot    the base character id
 */
cFEStateCheatCharSelect::cFEStateCheatCharSelect(cUIEngine* engine, cUIState* owner, signed char player, int slot)
    : cFEState(engine, owner)
{
    mHashName = 10;
    mUserNum = player;
    mNumCharacters = 1;
    mCheatCharID = 0;
    mCharIDs[0] = 0;
    cUIEngine* ui = mpEngine;
    int faceHash = GetHashValue32(cFEStateCheatCharSelect_facePicTable[slot]);
    mpCharElem[0] = (cTextureElement*)cUITextureBank_getElementByHashname(&ui->mTextureBank, faceHash);
    cBERewardInterface* iface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
    cBERewardDB* list = cBERewardInterface::getDB();
    int n = list->mNumCheatChars;
    for (int i = 0; i < n; i++) {
        tCheatCharInfo* charEntry = &(list->mpCheatChars)[i];
        if (iface->isCheatCharOwned(mUserNum, slot, charEntry->mCheatCharID)) {
            char* lbl = charEntry->mpIconName;
            mCharIDs[mNumCharacters] = charEntry->mCheatCharID;
            cUIEngine* entryEngine = mpEngine;
            int labelHash = GetHashValue32(lbl);
            mpCharElem[mNumCharacters] =
                (cTextureElement*)cUITextureBank_getElementByHashname(&entryEngine->mTextureBank, labelHash);
            mpCharNames[mNumCharacters] = charEntry->mNameStringID;
            mNumCharacters++;
        }
    }
    mpCharNames[0] = (const char*)((cBECharacterInterface*)cBE::getBE()->getInterface(
            2))->getShortNameByCharacter(slot, 0);
    for (int j = 5; j >= 0; j--)
        mpCharWidget[j] = 0;
    mDone = 0;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(mUserNum);
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCheatCharSelect_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

/**
 * Creates the cheat-character select screen "131cheat_char" and plays its first frame.
 */
void cFEStateCheatCharSelect::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("131cheat_char"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCheatCharSelect_onWidgetCreate);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern char* cFEStateCheatCharSelect_picWidgetNameTable[];
extern t3Vector gBigSize;

/**
 * Binds the cheat-character select widgets: picture menu, arrows, name text and picture slots.
 *
 * "6pics" is scrollable when there are 6 or more entries; "arrowleft" and "arrowright" show from 7 entries;
 * "nametext" starts empty. The six picture slots ("pic1" ...) take the first entries' values; slots past the
 * entry count are hidden and disabled, and the first slot gets the highlight colour.
 *
 * @param pWidget  the widget being created
 */
void cFEStateCheatCharSelect::onWidgetCreate(cUIThing* pWidget)
{
    int hashName = pWidget->mHashName;
    if (hashName == GetHashValue32("6pics")) {
        mpMenu = (cUIMenu*)pWidget;
        pWidget->mMiscData = 0;
        mpMenu->mAttr.mOrientation = 0;
        if (mNumCharacters >= 6) mpMenu->setScrollableMenu(mNumCharacters);
        return;
    }
    if (hashName == GetHashValue32("arrowleft")) {
        mpArrowPrev = pWidget;
        pWidget->setVisible(mNumCharacters >= 7);
        return;
    }
    if (hashName == GetHashValue32("arrowright")) {
        mpArrowNext = pWidget;
        pWidget->setVisible(mNumCharacters >= 7);
        return;
    }
    if (hashName == GetHashValue32("nametext")) {
        mpNameWidget = (cUIText*)pWidget;
        ((cUIText*)pWidget)->setAsciiString("");
        return;
    }
    int i = 0;
    char** tb = cFEStateCheatCharSelect_picWidgetNameTable;
    cUIIcon** sp = &mpCharWidget[0];
    for (; i < 6; sp++, tb++, i++) {
        if (hashName == GetHashValue32(*tb)) {
            *sp = (cUIIcon*)pWidget;
            pWidget->mMiscData = i;
            if (i == 0) {
                mpCharWidget[0]->setSize(gBigSize);
            }
            if (i >= mNumCharacters) {
                (*sp)->setVisible(0);
                (*sp)->setStatic(1);
            } else {
                cUIIcon* sl = *sp;
                sl->mpTextureElem = (&mpCharElem[0])[i];
                sl->mTextureID = -1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCheatCharSelect_onWidgetEvent);
#ifdef SKIP_ASM
struct cUIText;
extern t3Vector gSmallSize;


/**
 * Handles the cheat-character pictures: highlight, the shown name, picking one and backing out.
 *
 * kONGAINFOCUS highlights the picture and shows its entry's name, kONLOSEFOCUS restores its colour. kONNEXT stores the
 * entry's value (0 for the first entry) in +0x70 and in the player table (cBENewPlayerInterface_setPlayerCheatCharID), commits it, sets
 * +0x74 and closes the popup; 6 closes it with +0x70 = 0.
 *
 * @param menu  the picture widget (ignored when 0); its id plus the menu's scroll offset is the entry
 * @param msg  the widget event
 */
void cFEStateCheatCharSelect::onWidgetEvent(cUIThing* menu, unsigned int msg)
{
    if (((void*)menu) == 0)
        return;
    switch (msg) {
    case cUIState::kONLOSEFOCUS: {
        menu->setSize(gSmallSize);
        break;
    }
    case cUIState::kONGAINFOCUS: {
        int sel = menu->mMiscData + mpMenu->mScrollItemOffset;
        menu->setSize(gBigSize);
        mpNameWidget->setAsciiString(mpCharNames[sel]);
        break;
    }
    case cUIState::kONPREV:
        mCheatCharID = 0;
        mpEngine->mStateStack.pop(1);
        break;
    case cUIState::kONNEXT: {
        int sel = menu->mMiscData + mpMenu->mScrollItemOffset;
        if (sel == 0)
            mCheatCharID = 0;
        else
            mCheatCharID = mCharIDs[sel];
        cBENewPlayerInterface* pl = (cBENewPlayerInterface*)((char*)cBE::getBE()->getInterface(1));
        pl->setPlayerCheatCharID(mUserNum, mCheatCharID);
        pl->submit();
        mDone = 1;
        mpEngine->mStateStack.pop(1);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCheatCharSelect_onWidgetMenu);
#ifdef SKIP_ASM
extern "C" void cFEStateCheatCharSelect_updateCharWidgets(cFEStateCheatCharSelect* self);

/**
 * Handles the cheat-character menu's events: entry checks, picture refresh and which events pass on.
 *
 * @param pMenu  the menu (unused)
 * @param msg  the menu event
 * @param value  the entry index for kISHIGHLIGHTABLE
 * @return 0x100 for kONPREVIOUS, kONOPTION and kONMISC, for kISHIGHLIGHTABLE whether @p value is below the entry
 *         count, else 0x101 (kSCROLLCHANGE refreshes the pictures first)
 */
int cFEStateCheatCharSelect::onWidgetMenu(cUIMenu* pMenu, unsigned int msg, unsigned int value)
{
    switch (msg) {
    case cUIMenu::kONPREVIOUS:
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return 0x100;
    case cUIMenu::kISHIGHLIGHTABLE:
        return (int)value < mNumCharacters;
    case cUIMenu::kSCROLLCHANGE:
        updateCharWidgets();
        break;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCheatCharSelect_updateCharWidgets);
#ifdef SKIP_ASM
/**
 * Refreshes the cheat-character select's six picture slots from the menu's scroll position.
 *
 * Reads the first visible entry from the menu (+0x6C, byte +0x98) and gives each existing picture widget (+0x54) the
 * texture element of entry first + i (+0xF4) at +0x7C, with +0x78 set to -1. cFEStateCheatCharSelect_onWidgetMenu calls
 * it for menu event 5.
 */
void cFEStateCheatCharSelect::updateCharWidgets()
{
    int i;
    int idx = mpMenu->mScrollItemOffset;
    for (i = 0; i < 6; i++) {
        cUIIcon* it = (cUIIcon*)mpCharWidget[i];
        if (((void*)it) != 0) {
            int textureElem = ((int*)(&mpCharElem[0]))[idx + i];
            it->mTextureID = -1;
            it->mpTextureElem = (const cTextureElement*)textureElem;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharselect", cFEStateCharSetup_cFEStateCharSetup);
#ifdef SKIP_ASM

/**
 * Constructs the character-setup state for a user.
 *
 * Builds the UI state (cUIState_cUIState), sets state id 0xC, the cFEStateCharSetup_vtbl vtable and the user (+0x44),
 * stores cFECustom_getPlayerCtrlMask's value for the user at +0x15 and clears the show-rider flag (+0x4C).
 *
 * @param engine  the UI engine
 * @param idx  the user (controller) index
 */
cFEStateCharSetup::cFEStateCharSetup(cUIEngine* engine, signed char idx) : cFEState(engine)
{
    mHashName = 0xC;
    mUserNum = idx;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    mbDraw3D = 0;
}
#endif

