#include "common.h"
#include "bx/math3d.h"
#include "be/beinterface.h"
#include "be/beintbagt.h"
#include "ui/uithing.h"
#include "ui/uitext.h"
#include "ui/uiicon.h"
#include "vtable.h"
#include "fe/festateubertrick.h"

//100%
INCLUDE_ASM("wscript/wscriptmission", cFEStateUberTrick_updateTrickMenu);
#ifdef SKIP_ASM
struct cList;
struct cUIText;
struct sWSMEntry4520;
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
int GetHashValue32(const char*) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
extern "C" tBEUber* cBEBAGTInterface_getUberVariants(void* iface, int player, int slot, void* out);
extern "C" int cBEBAGTInterface_chooseUberVar(void* iface, int player, int slot, int a3);
extern "C" int cBEBAGTInterface_isUberOffered(void* iface, int player, int slot, int idx);
extern "C" int cBEBAGTInterface_isUberForSale(void* iface, int player, int slot, int idx);
extern "C" const char* gGetGrabName(unsigned short id);
extern "C" int cUITextureBank_getElementByHashname(void* self, int id);
extern "C" void fitThingToTexture(void* obj, int colour, float a);
extern "C" void cUIText_getTextExtent(void* obj, void* out);
extern "C" void cUIThing_getAbsPosition(void* obj, void* out);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_Trickpct_02d[];
extern char str_ckpct_02d[];
extern char str_bsl2[];
extern char str_bsl1[];
extern char str_bsr1[];
extern char str_bsr2[];
extern char str_square_NML[];
extern char str_InstBtn0[];
extern char str_InstBtn1[];
extern char str_InstBtn2[];
extern char str_inst0[];
extern char str_inst1[];
extern char str_inst2[];

extern t3Vector t3vect_Zero;

struct sGateEntry_3DE0 {
    int f0;
    unsigned short name;    // 0x4
    unsigned short id;      // 0x6
};

struct sUIVtP_3DE0 { short delta; short index; void (*fn)(void*, void*); };

static inline int lookup_3DE0(char* self, char* name)
{
    char* mgr = *(char**)(self + 0x10);
    int h = GetHashValue32(name);
    return cUITextureBank_getElementByHashname(mgr + 0x58, h);
}

static inline char* getObj_3DE0(void* screen, char* name)
{
    return (char*)cUIScreen_getObjectByHashName(screen, GetHashValue32(name));
}

// colours a gate tab (a cUIIcon) and gives it its colour as the highlight: the icon shows texture element c
static inline void setHighlight_3DE0(cUIThing* thing, int c)
{
    cUIIcon* icon = static_cast<cUIIcon*>(thing);
    icon->mTextureID = -1;
    icon->mpTextureElem = (const cTextureElement*)c;
}

static inline void setTab_3DE0(cUIThing* t, int c)
{
    fitThingToTexture(t, c, 0.8f);
    setHighlight_3DE0(t, c);
}

/**
 * Fills the store's uber-trick screen with the tricks of the selected category; the name does not fit the
 * body.
 *
 * Shows each unlocked trick of the category (a grab, eGrabButtons: the selected menu item's misc data, default
 * kGrabButtons_L1) in "Trick00".."Trick08" with its check mark "ck00".., coloured as owned (+0x5C), current pick
 * (+0x54) or neither (+0x58). Then sets the button icons "InstBtn0".."InstBtn2" for the category's buttons
 * (bsl1/bsl2/bsr1/bsr2, "square NML") and lays out the instruction texts "inst0".."inst2" around them. Called by the
 * store's uber-trick states (fe/festatestore).
 *
 */
void cFEStateUberTrick::updateTrickMenu()
{
    void* screen = mScreens.first();
    char* labels[9];
    char* marks[9];
    for (int i = 0; i < 9; i++) {
        char name[0x10];
        sprintf(name, str_Trickpct_02d, i);
        cUIThing* uiObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(name));
        char** lp = &labels[i];
        if (((char*)uiObj) != 0) {
            *lp = ((char*)uiObj);
            uiObj->setStatic(1);
            uiObj->setVisible(0);
            uiObj->mMiscData = -1;
        } else {
            *lp = 0;
        }
        sprintf(name, str_ckpct_02d, i);
        uiObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(name));
        char** mp = &marks[i];
        if (((char*)uiObj) != 0) {
            *mp = ((char*)uiObj);
            uiObj->setVisible(0);
            uiObj->mMiscData = -1;
        } else {
            *mp = 0;
        }
    }
    t3Vector textSize0, textSize1, textSize2, spareVec, instPos0, instPos1, instPos2, btnPos0, btnPos1, btnPos2, btnSize0, btnSize1, btnSize2;
    int count;
    int cur;
    int slot = kGrabButtons_L1;
    char* rider = *(char**)((char*)mpMainMenu + 0xA0);
    if (rider != 0)
        slot = *(signed char*)(rider + 0x18);
    int shown = 0;
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 6);
    sGateEntry_3DE0* tbl = (sGateEntry_3DE0*)cBEBAGTInterface_getUberVariants(iface, mUserNum, slot, &count);
    cur = cBEBAGTInterface_chooseUberVar(iface, mUserNum, slot, 1);
    for (int j = 0; j < count; j++) {
        if (cBEBAGTInterface_isUberOffered(iface, mUserNum, slot, j)) {
            cUIThing* uiObj = (cUIThing*)labels[shown];
            if (((char*)uiObj) != 0) {
                cUIText_setAsciiString((cUIText*)uiObj, gGetGrabName(tbl[j].name));
                uiObj->setVisible(1);
                uiObj->setStatic(0);
                uiObj->mMiscData = j;
            }
            uiObj = (cUIThing*)marks[shown];
            if (((char*)uiObj) != 0) {
                uiObj->setVisible(1);
                if (cBEBAGTInterface_isUberForSale(iface, mUserNum, slot, j))
                    setHighlight_3DE0(uiObj, (int)mpDollarSign);
                else if (cur == j)
                    setHighlight_3DE0(uiObj, (int)mpCheckmark);
                else
                    setHighlight_3DE0(uiObj, (int)mpCheckbox);
            }
            shown++;
        }
    }
    int ca = 0;
    int cb = 0;
    int iconL2 = lookup_3DE0(((char*)this), str_bsl2);
    int iconL1 = lookup_3DE0(((char*)this), str_bsl1);
    int iconR1 = lookup_3DE0(((char*)this), str_bsr1);
    int iconR2 = lookup_3DE0(((char*)this), str_bsr2);
    int iconSquare = lookup_3DE0(((char*)this), str_square_NML);
    switch (slot) {
    case kGrabButtons_L1:
        ca = iconL1;
        break;
    case kGrabButtons_R2:
        ca = iconR2;
        break;
    case kGrabButtons_L2:
        ca = iconL2;
        break;
    case kGrabButtons_L2L1:
        ca = iconL2;
        cb = iconL1;
        break;
    case kGrabButtons_R1R2:
        cb = iconR2;
        ca = iconR1;
        break;
    case kGrabButtons_R1:
        ca = iconR1;
        break;
    }
    float gap = 10.0f;
    cUIThing* instBtn0 = (cUIThing*)getObj_3DE0(screen, str_InstBtn0);
    setTab_3DE0(instBtn0, ca);
    cUIThing* instBtn1 = (cUIThing*)getObj_3DE0(screen, str_InstBtn1);
    setTab_3DE0(instBtn1, cb);
    cUIThing* instBtn2 = (cUIThing*)getObj_3DE0(screen, str_InstBtn2);
    setTab_3DE0(instBtn2, iconSquare);
    char* w0 = getObj_3DE0(screen, str_inst0);
    cUIThing* w1 = (cUIThing*)getObj_3DE0(screen, str_inst1);
    char* w2 = getObj_3DE0(screen, str_inst2);
    cUIText_getTextExtent(w0, &textSize0);
    textSize0.x += gap;
    cUIText_getTextExtent(w1, &textSize1);
    cUIText_getTextExtent(w2, &textSize2);
    textSize2.x += gap;
    cUIThing_getAbsPosition(w0, &instPos0);
    cUIThing_getAbsPosition(w2, &instPos2);
    btnPos0 = *(t3Vector*)&instBtn0->mPosition;
    btnPos1 = *(t3Vector*)&instBtn1->mPosition;
    btnPos2 = *(t3Vector*)&instBtn2->mPosition;
    instBtn0->getSize(&btnSize0);
#if RETAIL_VTABLES
    sUIVtP_3DE0* vt1 = *(sUIVtP_3DE0**)((char*)instBtn1 + 8);
    vt1[20].fn(vthis(instBtn1, vt1[20]), &btnSize1);
    sUIVtP_3DE0* vt2 = (sUIVtP_3DE0*)VPTR_OF(cListNode, instBtn2);
    vt2[20].fn(vthis(instBtn2, vt2[20]), &btnSize2);
#else
    instBtn1->getSize(&btnSize1);
    instBtn2->getSize(&btnSize2);
#endif /* RETAIL_VTABLES */
    float x = instPos0.x + textSize0.x;
    btnPos0.x = x;
    btnPos1.x = x;
    if (static_cast<cUIIcon*>(instBtn1)->mpTextureElem != 0) {
        btnSize1.x += gap;
        btnPos1.x = x + (btnSize0.x + gap);
    } else {
        btnSize1 = t3vect_Zero;
    }
    btnPos2.x = instPos2.x + textSize2.x;
    *(t3Vector*)&instBtn0->mPosition = btnPos0;
    *(t3Vector*)&instBtn1->mPosition = btnPos1;
    *(t3Vector*)&instBtn2->mPosition = btnPos2;
    instPos0 = *(t3Vector*)(w0 + 0x44);
    instPos1 = *(t3Vector*)&w1->mPosition;
    instPos1.x = instPos0.x + textSize0.x + 10.0f + btnSize0.x + btnSize1.x;
    *(t3Vector*)&w1->mPosition = instPos1;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptmission", cFEStateUberTrick_updateTrickMenuEntry);
#ifdef SKIP_ASM
struct cList;
struct cUIText;


struct sWSMRider4520 {
    char pad0[0x18];
    signed char slot;           // 0x18
};

struct sWSMPlayer4520 {
    char pad0[0xA0];
    sWSMRider4520* rider;       // 0xA0
};


extern char str_cost_num[];
extern char str_have_num[];
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
int cBENewPlayerInterface_getPlayerCharID(void* self, int index) __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");
int GetHashValue32(const char*) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
extern "C" tBEUber* cBEBAGTInterface_getUberVariants(void* iface, int player, int slot, void* out);
extern "C" int cBEEconInterface_getMoney(void* iface, int player, int charID);
extern "C" const char* getDollarString(int id);

/**
 * Refreshes the uber-trick screen's price readouts: "cost_num" shows the selected trick's cost and "have_num" the
 * player's money.
 *
 * Takes the selected items' mMiscData of the category menu (+0x4C) and trick menu (+0x50), gets the category's trick
 * table with cBEBAGTInterface_getUberVariants on cBE interface 6 for the player (+0x44), and on the first screen of the state's list
 * (+0x24) sets "cost_num" to getDollarString of the trick entry's cost (halfword at +0x6 of its 8-byte entry) and
 * "have_num" to getDollarString of cBEEconInterface_getMoney (interface 11) for the player and their character
 * (cBENewPlayerInterface_getPlayerCharID on interface 1). A missing text object is skipped.
 * cFEStateUberTrick_onPopupEvent calls it after a trick is bought, cFEStateUberTrick_onWidgetEvent when a trick is
 * highlighted.
 */
void cFEStateUberTrick::updateTrickMenuEntry()
{
    signed char categoryIndex = ((sWSMPlayer4520*)mpMainMenu)->rider->slot;
    signed char trickIndex = ((sWSMPlayer4520*)mpTrickMenu)->rider->slot;
    char buf[16];
    tBEUber* tbl = cBEBAGTInterface_getUberVariants(cBE_getInterface_Fv(cBE_getBE(), 6), mUserNum, categoryIndex, buf);
    void* screen = mScreens.first();
    cUIText* costText = (cUIText*)cUIScreen_getObjectByHashName(screen, GetHashValue32(str_cost_num));
    if (costText != 0) {
        cUIText_setAsciiString(costText, getDollarString(tbl[trickIndex].cost));
    }
    cUIText* moneyText = (cUIText*)cUIScreen_getObjectByHashName(screen, GetHashValue32(str_have_num));
    if (moneyText != 0) {
        signed char cid = cBENewPlayerInterface_getPlayerCharID(cBE_getInterface_Fv(cBE_getBE(), 1), mUserNum);
        cUIText_setAsciiString(moneyText, getDollarString(cBEEconInterface_getMoney(cBE_getInterface_Fv(cBE_getBE(),
                11), mUserNum, cid)));
    }
}
#endif

