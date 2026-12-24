#include "vtable.h"
#include "common.h"
#include "eeasm.h"
#include "be/beinterface.h"
#include "bx/math3d.h"
#include "fe/ferider.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/festateriderdetail.h"
#include "fe/festatecharsetup.h"
#include "pc_hook.h"
#include "ui/uiengine.h"
#include "ui/uithing.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "ui/uimenu.h"
#include "ui/uitext.h"
#include "placementnew.h"
#include "units.h"
#include "animation/rideranimbase.h"
#include "be/be.h"
#include "be/beintcharacter.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#if !RETAIL_VTABLES
// Host build: the classes constructed and the game's tagged operator new (cMemMan_alloc) for the new-expressions
// below; the PS2 build calls the constructors by their C names.
#include "fe/festateoptions.h"
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festatecharsetup", cFEStateCharSetup_onCreateScreen);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");
extern "C" void cFEStateCharSetup_updateWidget(cFEStateCharSetup* self);
extern "C" cSSXAudio* cAudioInterface_bxAudio();


static inline void showIdx_182928(cFEStateCharSetup* self, char* name, int idx)
{
    cUIThing* o = self->mpScreen->getObjectByHashName(GetHashValue32(name));
    if (o != 0) {
        o->setVisible(1);
        o->mMiscData = idx;
    }
}

/**
 * Builds the character setup screen ("09set_char"): rider name and model, title and option buttons.
 *
 * Fills "rider name" and sets up the camera and rider pose (cFEStateCharSetup_updateWidget), hides player mUserNum's front-end
 * rider and probably gives it the player's character (rider manager, RealFE + 0xB0), and sets the audio bank
 * mode to 1. In multiplayer (game path newRace.cGamePath == 2) "title" says "kT_TITLEPlayer1SetupCharacter" or
 * "kT_TITLEPlayer2SetupCharacter".
 *
 * "Option_Continue", "Option_Equip", "Option_Rider" and "Option_Radio" are shown with misc data 0 to 3;
 * "Option_GBA" is hidden and gets vtable slot 8 (cUIThing_setStatic) with 1.
 */
void cFEStateCharSetup::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName((this), GetHashValue32("09set_char"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    updateWidget();
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    int charId = iface->getPlayerCharID(mUserNum);
    iface->discard();
    SSXApp->RealFE->mRiderManager.setHumanVisible(mUserNum, 0);
    SSXApp->RealFE->mRiderManager.setHumanCharacter(mUserNum, charId, 0);
    cAudioInterface_bxAudio()->SetFrontEndMusicMode(1);
    cUIText* txt = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("title"));
    if (txt != 0) {
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
            switch (mUserNum) {
            case 0:
                txt->setUnicodeStringByID(GetHashValue32("kT_TITLEPlayer1SetupCharacter"));
                break;
            case 1:
                txt->setUnicodeStringByID(GetHashValue32("kT_TITLEPlayer2SetupCharacter"));
                break;
            }
        }
    }
    showIdx_182928((this), "Option_Continue", 0);
    showIdx_182928((this), "Option_Equip", 1);
    showIdx_182928((this), "Option_Rider", 2);
    showIdx_182928((this), "Option_Radio", 3);
    cUIThing* gbaOption = mpScreen->getObjectByHashName(GetHashValue32("Option_GBA"));
    if (gbaOption != 0) {
        gbaOption->setVisible(0);
        gbaOption->setStatic(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharsetup", cFEStateCharSetup_onDestroyScreen);
#ifdef SKIP_ASM
extern "C" void cFEStateCharSetup_show3DCharacter(cFEStateCharSetup* self, int a1);

/**
 * Hides the user's 3D rider (cFEStateCharSetup_show3DCharacter with 0), then destroys the screens (cUIState_onDestroyScreen).
 *
 * It fills the onDestroyScreen slot (+0x2C) of cFEStateCharSetup_vtbl and cFEStateRiderDetail_vtbl.
 */
void cFEStateCharSetup::onDestroyScreen()
{
    show3DCharacter(0);
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharsetup", cFEStateCharSetup_onUpdate);
#ifdef SKIP_ASM
extern "C" void cFEStateCharSetup_updateCharacter3DPos(cFEStateCharSetup* self);

/**
 * Updates the character-setup state: runs the base UI-state update, then poses the front-end rider model.
 *
 * cUIState_onUpdate() is the base UI-state update, which dispatches controller input to the state and its screens.
 * cFEStateCharSetup_updateCharacter3DPos() places the loaded rider model and, when the state asks for it, restarts its animation.
 */
void cFEStateCharSetup::onUpdate()
{
    cUIState::onUpdate();
    updateCharacter3DPos();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharsetup", cFEStateCharSetup_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Answers the character-setup menu's events: 0x100 for kONMISC, otherwise 0x101.
 *
 * It fills the onWidgetMenu slot (+0xA4) of cFEStateCharSetup_vtbl and cFEStateRiderDetail_vtbl.
 *
 * @param menu  the menu (unused)
 * @param event  the menu event
 * @return 0x100 for kONMISC, else 0x101
 */
int cFEStateCharSetup::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    return event != cUIMenu::kONMISC ? 257 : 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/festatecharsetup", cFEStateCharSetup_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateOptions_cFEStateOptions1(void* self, void* engine, int reset);


/**
 * Handles the character setup screen's widget events: next state, previous state, or the options screen.
 *
 * kONNEXT pushes the custom interface's getNextState result, if any, and always hides the rider
 * (cFEStateCharSetup_show3DCharacter(self, 0)); kONPREV does the same with slot 5 (probably getPrevState) but hides the
 * rider only when a state came back. kONOPTION builds a cFEStateOptions (0x54 bytes, "FEOptions"), sets its mode
 * (mAttrState bits 8-13) to 1 and pushes it with cUIStateStack_pushSpecial(.., 0, 0).
 *
 * @param item  the widget (On Tour pWidget)
 * @param event  the event (On Tour Event)
 */
void cFEStateCharSetup::onWidgetEvent(cUIThing* item, unsigned int event)
{
    if (((void*)item) == 0)
        return;
    if (PC_HOOK_HANDLED(char_setup_event, this, item, event))
        return;                             // PC: back to the Riders menu that opened it (pc/hub/hubriders.cpp)
    switch (event) {
    case cUIState::kONNEXT: {
        cUICustomInterface* factory = (cUICustomInterface*)((char*)mpEngine->mpCustom);
        void* nextState = factory->getNextState((cUIState*)this, item->mMiscData);
        if (nextState != 0)
            mpEngine->mStateStack.push((cUIState*)nextState);
        show3DCharacter(0);
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* factory = (cUICustomInterface*)((char*)mpEngine->mpCustom);
        void* nextState = factory->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
            show3DCharacter(0);
        }
        break;
    }
    case cUIState::kONOPTION: {
#if RETAIL_VTABLES
        cUIState* st = (cUIState*)cFEStateOptions_cFEStateOptions1(cMemMan_alloc(84, "FEOptions", 0x100, 0), mpEngine,
                                                                   1);
#else
        cUIState* st = new ("FEOptions", 0x100, 0) cFEStateOptions(mpEngine, 1);
#endif /* RETAIL_VTABLES */
        st->mAttrState = (st->mAttrState & ~0x3F00) | 0x100; // tAttrState mMode (bits 8-13) = 1
        mpEngine->mStateStack.pushSpecial(st, false, false);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharsetup", cFEStateCharSetup_updateWidget);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");

/**
 * Shows the user's character name and sets up the front-end camera and rider for the character-setup screen.
 *
 * Sets the "rider_name" text to the name of the user's character (cBENewPlayerInterface_getPlayerCharID, then
 * cBECharacterInterface_getShortNameByCharacter on interface 2). Points the camera (cFE +0x10) from (0, 200, 0) at the origin (cSimpleCamera_setupCamWithPosAndTarget) with a
 * field of view of 0.436 (25 degrees), shows the rider (cFEStateCharSetup_show3DCharacter with 1), sets the restart-animation flag (+0x48)
 * and places the rider (cFEStateCharSetup_updateCharacter3DPos). Called by cFEStateCharSetup_onCreateScreen and
 * cFEStateRiderDetail_onCreateScreen.
 */
void cFEStateCharSetup::updateWidget()
{
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("rider name"));
    signed char cid = cBENewPlayerInterface_getPlayerCharID(cBE::getBE()->getInterface(1), mUserNum);
    text->setAsciiString(
            (const char*)((cBECharacterInterface*)cBE::getBE()->getInterface(2))->getShortNameByCharacter(cid, 0));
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
    show3DCharacter(1);
    mbIsFirst = 1;
    updateCharacter3DPos();
}
#endif

//100%
INCLUDE_ASM("fe/festatecharsetup", cFEStateCharSetup_updateCharacter3DPos);
#ifdef SKIP_ASM
extern "C" void fSinCos(float* s, float* c, float angle);

// A t4Vector with EA's constructors (ours has none): the pose position and the rotation quaternions.
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW() {}
    t4VectorXYZW(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

extern t4Vector t4vect_XAxis;
extern t4Vector t4vect_YAxis;
extern t4Vector t4vect_ZAxis;

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline t4VectorXYZW QuatMul_182EC0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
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
    t4VectorXYZW r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline t4VectorXYZW AxisAngle_182EC0(const t4Vector& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return t4VectorXYZW(s * axis.x, s * axis.y, s * axis.z, c);
}

/**
 * Places the user's front-end rider on the character-setup screen and restarts its animation when asked.
 *
 * Gets the user's rider (cFERiderManager_getHuman1). When it has a valid character loaded (id below 10, +0xCB8 and +0xCB4 set) and
 * the show-rider flag (+0x4C) is set: sets the rider pose (cFERider_setPose) to position (136, -250, -82) turned 100
 * degrees about Z, moves the board out of view to (0, 10000, 0) (cFERider_setBoardPose), and when +0x48 is set resets the rider
 * animation and plays animation 435, clears the rider's +0xCCC and +0x48 and calls cFERider_speak on the rider; finally
 * makes the rider visible (cFERider_setVisible).
 *
 */
void cFEStateCharSetup::updateCharacter3DPos()
{
    cFERider* rider = SSXApp->RealFE->mRiderManager.getHuman1(mUserNum);
    int ok = 0;
    if (*(unsigned int*)rider < 10 && rider->mDoneLoadingTextures != 0) {
        ok = rider->mCompiledModel != 0;
    }
    if (ok && mbDraw3D != 0) {
        t4VectorXYZW pos;
        tPose xf;
        {
            t4VectorXYZW position;
            position.x = 136.0f;
            position.y = -250.0f;
            position.z = -82.0f;
            position.w = 1.0f;
            pos = position;
            xf.P = position;
            xf.Q.x = 0.0f;
            xf.Q.w = 1.0f;
            xf.Q.y = 0.0f;
            xf.Q.z = 0.0f;
            xf.Q = QuatMul_182EC0(xf.Q, AxisAngle_182EC0(t4vect_XAxis, 0.0f));
        }
        xf.Q = QuatMul_182EC0(xf.Q, AxisAngle_182EC0(t4vect_YAxis, 0.0f));
        xf.Q = QuatMul_182EC0(xf.Q, AxisAngle_182EC0(t4vect_ZAxis, deg2rad(100.0f)));
        rider->setPose(xf);
        {
            t4VectorXYZW position;
            position.x = 0.0f;
            position.y = 10000.0f;
            position.z = 0.0f;
            position.w = 1.0f;
            xf.P = position;
        }
        rider->setBoardPose(xf);
        if (mbIsFirst != 0) {
            void* anim = rider->mpRiderAnim;
            if (anim != 0) {
                ((cRiderAnimBase*)anim)->reset();
                ((cRiderAnimBase*)anim)->play(435, false, -1.0f);
            }
            rider->mAnimateBoard = 0;
            mbIsFirst = 0;
            rider->speak();
        }
        rider->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharsetup", cFEStateCharSetup_show3DCharacter);
#ifdef SKIP_ASM

/**
 * Turns the character-setup screen's 3D rider on or off.
 *
 * Does nothing without a front end. Off hides the user's rider (cFERider_setVisible with 0) and sets the restart-animation
 * flag (+0x48); either way the show-rider flag (+0x4C) becomes @p on. Turning it on does not show the rider directly;
 * cFEStateCharSetup_updateCharacter3DPos does once the model is loaded.
 *
 * @param on  nonzero to show the rider
 */
void cFEStateCharSetup::show3DCharacter(int on)
{
    cFE* mgr = SSXApp->RealFE;
    if (((char*)mgr) != 0) {
        cFERider* rider = mgr->mRiderManager.getHuman1(mUserNum);
        if (on == 0) {
            rider->setVisible(0);
        }
        mbDraw3D = on;
        if (on == 0) {
            mbIsFirst = 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatecharsetup", cFEStateRiderDetail_cFEStateRiderDetail);
#ifdef SKIP_ASM
extern "C" void* cFEStateCharSetup_cFEStateCharSetup(void* self, void* engine, signed char idx);
extern void* cFEStateRiderDetail_vtbl[];

#if RETAIL_VTABLES
/**
 * Constructs the rider-detail state for a user on top of the character-setup state.
 *
 * Runs the character-setup constructor (cFEStateCharSetup_cFEStateCharSetup), then sets state id 13, the cFEStateRiderDetail_vtbl vtable, the
 * user (+0x44), cFECustom_getPlayerCtrlMask's value for the user at +0x15 and clears the show-rider flag (+0x4C).
 *
 * @param engine  the UI engine
 * @param idx  the user (controller) index
 * @return @p self
 */
extern "C" void* cFEStateRiderDetail_cFEStateRiderDetail(cFEStateRiderDetail* self, cUIEngine* engine, signed char idx)
{
    cFEStateCharSetup_cFEStateCharSetup(self, engine, idx);
    self->mHashName = 13;
    VPTR_OF(cListNode, self) = cFEStateRiderDetail_vtbl;
    self->mUserNum = idx;
    self->mCtrlBits = ((cFECustom*)self->mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    self->mbDraw3D = 0;
    return ((void*)self);
}
#else
/**
 * Constructs the rider-detail state for a user on top of the character-setup state.
 *
 * Sets state id 13, the user (mUserNum), the user's controller bits (cFECustom_getPlayerCtrlMask) and clears the
 * show-rider flag (mbDraw3D). The fork models the class on cFEState with cFEStateCharSetup's fields written out, so
 * this skips the character-setup constructor: it stores the same four fields (state id 12), all stored again here.
 *
 * @param engine  the UI engine
 * @param idx  the user (controller) index
 */
cFEStateRiderDetail::cFEStateRiderDetail(cUIEngine* engine, signed char idx) : cFEState(engine)
{
    mHashName = 13;
    mUserNum = idx;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    mbDraw3D = 0;
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C callers (the front end's state factories).
 *
 * @param self    the state's memory
 * @param engine  the UI engine
 * @param idx     the user (controller) index
 * @return the state (@p self)
 */
extern "C" void* cFEStateRiderDetail_cFEStateRiderDetail(cFEStateRiderDetail* self, cUIEngine* engine, signed char idx)
{
    return new (self) cFEStateRiderDetail(engine, idx);
}
#endif /* !RETAIL_VTABLES */

