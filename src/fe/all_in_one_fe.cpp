#ifdef SKIP_ASM
// The inline functions whose copies the HEADER_INCLUDE_ASM lines ask for.
#pragma implementation "festatebuyattrib.h"
#pragma implementation "festatecareerstats.h"
#pragma implementation "festatelodge.h"
#pragma implementation "festatelodgeriderdetail.h"
#pragma implementation "hudradar.h"
#pragma implementation "messagecenter.h"
#pragma implementation "ovstate.h"
#pragma implementation "ovstateautosave.h"
#pragma implementation "ovstatebigchallenge.h"
#pragma implementation "ovstateenterlodge.h"
#pragma implementation "ovstateeventresults.h"
#pragma implementation "ovstatehud.h"
#pragma implementation "ovstatemap.h"
#pragma implementation "ovstatepause.h"
#pragma implementation "ovstatepreevent.h"
#pragma implementation "ovstateprofile.h"
#pragma implementation "ovstatereplay.h"
#pragma implementation "ovstaterewards.h"
#pragma implementation "ovstaterewardslist.h"
#pragma implementation "ovstatesaveoptions.h"
#pragma implementation "ovstatesavereplay.h"
#pragma implementation "ovstatetoptimes.h"
#pragma implementation "ovstatetransport.h"
#pragma implementation "ovstatetrophy.h"
#pragma implementation "ovtemplatedialog.h"
#endif
#include "vtable.h"
#include "common.h"
#include "eevarargs.h"
#include "be/beintnewrace.h"
#include "fe/ovstateprofile.h"
#include "fe/ovstateautosave.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "main/game.h"
#include "libc.h"
#include "fe/festatelodge.h"
#include "pc_hook.h"
#include "render/font.h"
#include "fe/ovstateeventresults.h"
#include "fe/ovstatetrophy.h"
#include "fe/ovstaterewardslist.h"
#include "fe/ovstatehud.h"
#include "ai/rider.h"
#include "fe/ovstatepreevent.h"
#include "fe/ovstateenterlodge.h"
#include "fe/ovstaterewards.h"
#include "fe/ovstatetoptimes.h"
#include "fe/ovstatereplay.h"
#include "fe/ovstatebigchallenge.h"
#include "fe/ovstatepause.h"
#include "fe/ovstatetransport.h"
#include "fe/ovstatemap.h"
#include "fe/ovstatesavereplay.h"
#include "fe/ovstatesaveoptions.h"
#include "fe/festatelodgeriderdetail.h"
#include "fe/festatebuyattrib.h"
#include "fe/festatecareerstats.h"
#include "fe/messagecenter.h"
#include "render/ps2graphicsman.h"
#include "scripter/ssxscriptengine.h"
#include "ai/ai.h"
#include "be/beintmission.h"
#include "main/sectionman.h"
#include "fe/all_in_one_fe.h"
#include "object/flagnode.h"
#include "be/beintoption.h"
#include "main/gamemode.h"
#include "ovstatehud.inl"
#include "hudquad.inl"
#ifdef SKIP_ASM
#include "ovstateeventresults.inl"
#endif

static const float kGlowEnd = 36.0f;    // how much of a glow's column or row is the texture's round end

// Two swings of a sine while frame goes from 0 to 1.
static inline float getSwing(float frame)
{
    return cSinCosTable_gSinCosTable[(int)(frame * 12.566370964050293f * 81.4873275756836f) & 0x1FF];
}

//100%
INCLUDE_ASM("fe/all_in_one_fe", func_00212680);
#ifdef SKIP_ASM
// Returns its first argument; nothing calls it.
extern "C" void* func_00212680(void* self, ...)
{
    return self;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_fe", func_002126C0);
#ifdef SKIP_ASM
// The STL's lexicographical_compare for characters: whether the first range sorts before the second.
extern "C" bool func_002126C0(const char* first1, const char* last1, const char* first2, const char* last2)
{
    for (; first1 != last1 && first2 != last2; ++first1, ++first2) {
        if (*first1 < *first2)
            return true;
        if (*first2 < *first1)
            return false;
    }
    return first1 == last1 && first2 != last2;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_fe", func_00212728);
#ifdef SKIP_ASM
// The STL's __lexicographical_compare_3way: -1, 0 or 1.
extern "C" int func_00212728(const char* first1, const char* last1, const char* first2, const char* last2)
{
    for (; first1 != last1 && first2 != last2; ++first1, ++first2) {
        if (*first1 < *first2)
            return -1;
        if (*first2 < *first1)
            return 1;
    }
    if (first2 == last2)
        return first1 != last1;
    return -1;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_fe", func_00212788);
#ifdef SKIP_ASM
// The STL's list and its clear().
struct tStlListNode {
    tStlListNode* next;
    tStlListNode* prev;
};
struct tStlList {
    int allocator;
    tStlListNode* head;     // of a ring: an empty list's head points to itself
};

extern "C" void func_00212788(tStlList* list)
{
    tStlListNode* node = list->head->next;
    while (node != list->head) {
        tStlListNode* dead = node;
        node = node->next;
        operator_delete((int*)dead);
    }
    list->head->next = list->head;
    list->head->prev = list->head;
}
#endif

INCLUDE_ASM("fe/all_in_one_fe", __sti__all_in_one_fe_cpp);

//100%
INCLUDE_ASM("fe/all_in_one_fe", __8cOVState);
#ifdef SKIP_ASM
cOVState::cOVState() : cUIState(0)
{
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_fe", cOVState_cOVState);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_8cOVState);

//100%
INCLUDE_ASM("fe/all_in_one_fe", allowPauseMenu__8cOVState);
#ifdef SKIP_ASM
bool cOVState::allowPauseMenu()
{
    return mAllowPauseMenu;
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_18cOVTemplate_Simple);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", cOVTemplate_Simple_cOVTemplate_Simple);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_18cOVTemplate_Dialog);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", cOVTemplate_Dialog_cOVTemplate_Dialog);

//100%
INCLUDE_ASM("fe/all_in_one_fe", onUpdate__18cOVTemplate_Dialog);
#ifdef SKIP_ASM
void cOVTemplate_Dialog::onUpdate()
{
    cOVState::onUpdate();
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_14cOVState_EMPTY);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_15cOVState_REPLAY);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __15cOVState_REPLAYP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_16cOVState_RESTART);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_13cOVState_QUIT);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __13cOVState_QUITP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_25cOVState_RESTARTCHALLENGE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_22cOVState_QUITCHALLENGE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_24cOVState_QUITCOMPETITION);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_15cOVState_GIVEUP);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_19cOVState_SAVEPROMPT);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_12cPDATemplate);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __12cPDATemplateP9cUIEngine);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_22cOVState_MESSAGECENTER);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __18cOVState_ViewPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_18cOVState_ViewPopup);

//100%
INCLUDE_ASM("fe/all_in_one_fe", onLoseTransition__18cOVState_ViewPopup);
#ifdef SKIP_ASM
bool cOVState_ViewPopup::onLoseTransition()
{
    return true;
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_fe", tRadarRiderInfo_Reset);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", ShowRadar__9cHUDRadarb);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", IsRadarShown__9cHUDRadar);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __13cOVStateHUD1P);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_13cOVStateHUD1P);

//100%
INCLUDE_ASM("fe/all_in_one_fe", tAttrIcon_tAttrIcon1);
#ifdef SKIP_ASM
// tAttrIcon's constructor, which its callers call by this name: no tiling, no mirror, no rotation.
extern "C" unsigned char* tAttrIcon_tAttrIcon1(unsigned char* attr)
{
    *attr &= 0xF0;
    return attr;
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_23cOVState_HEAT_STANDINGS);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __23cOVState_HEAT_STANDINGSP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_24cOVState_FINAL_STANDINGS);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __24cOVState_FINAL_STANDINGSP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_25cOVState_PEAKCHAL_RESULTS);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __25cOVState_PEAKCHAL_RESULTSP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_22cOVState_RACE_FINISHOV);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __22cOVState_RACE_FINISHOVP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_29cOVState_BASSSP_QUAL_FINISHOV);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __29cOVState_BASSSP_QUAL_FINISHOVP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_29cOVState_TOURNAMENT_STANDINGS);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __29cOVState_TOURNAMENT_STANDINGSP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __19cOVStateHiScoreList);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __19cOVStateHiScoreListP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_19cOVStateHiScoreList);

//100%
INCLUDE_ASM("fe/all_in_one_fe", textf2__5cFontffPCce);
#ifdef SKIP_ASM
// textf again; nothing calls this copy.
void cFont::textf2(float x, float y, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vtextf(x, y, fmt, args);
    va_end(args);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", cOVStateHUD1P_renderBoostPart);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Only the corners' x and y: a boost piece's z and w are set once.
static inline void setCornersXY(tBxVertex* verts, float x0, float y0, float x1, float y1)
{
    verts[0].p.x = x0;
    verts[0].p.y = y0;
    verts[1].p.x = x1;
    verts[1].p.y = y0;
    verts[2].p.x = x0;
    verts[2].p.y = y1;
    verts[3].p.x = x1;
    verts[3].p.y = y1;
}

static inline void setCornerDepth(t4Vector& corner)
{
    corner.z = 0.0f;
    corner.w = 1.0f;
}

// One of the boost meter's five parts (a row of mpAdrenalinElem), filled up to @p fill (0 .. 1): a bottom piece, the
// middle one pConfig->numMidSegments times and a top piece, from the bottom up. pFilled gets the place of what is
// drawn.
void cOVStateHUD1P::renderBoostPart(const tHUDDef* pHUDDef, signed char hudElem, int part, const tBarConfig* pConfig,
                                    float fill, const tARGB& colour, int reflect, tRect* pFilled, float scaleX,
                                    float scaleY)
{
    const float kPieceHeight = 23.0f;
    const float kTopHeight = 31.0f;
    t2Vector elemPos;
    t2Vector pos;
    t2Vector size;
    t2Vector scale;
    t2Vector one;
    cTextureElement** pieces = mpAdrenalinElem[part];
    const tHUDDef* pElem = &pHUDDef[hudElem];
    pElem->getPos(elemPos);
    pElem->getSize(size, 0);
    pElem->getScale(scale);
    scale.x *= scaleX;
    scale.y *= scaleY;
    size.x *= scale.x;
    size.y *= scale.y;
    scale.y *= pConfig->partScale;
    one.x = 1.0f;
    one.y = 1.0f;
    calcElemPos(pos, elemPos, size, one, pElem->pivotX, pElem->pivotY, reflect);
    GrMan->SetDrawLayer((eGMDrawLayer)pElem->layer);
    tBxVertex verts[4];
    for (int i = 0; i < 4; i++) {
        int alpha = (int)(colour.A * 128.0f);
        int red = (int)(colour.R * 128.0f);
        int green = (int)(colour.G * 128.0f);
        int blue = (int)(colour.B * 128.0f);
        verts[i].a = alpha;
        verts[i].r = red;
        verts[i].g = green;
        verts[i].b = blue;
        verts[i].one = 1.0f;
        setCornerDepth(verts[i].p);
    }
    if (fill == 1.0f) {
        if (pFilled != 0) {
            pFilled->X = pos.x;
            pFilled->Y = pos.y;
            pFilled->W = size.x;
            pFilled->H = size.y;
        }
        pos.y += size.y;
        {
            cTextureElement* piece = pieces[2];
            GrMan->SetTexture(piece->mSourceShape, 0);
            float height = scale.y * kPieceHeight;
            setUVs(verts, piece);
            setCornersXY(verts, pos.x, pos.y - height, pos.x + size.x, pos.y);
            GrMan->RenderTriStrip(4, verts, 0);
            pos.y -= height;
        }
        {
            cTextureElement* piece = pieces[1];
            GrMan->SetTexture(piece->mSourceShape, 0);
            float height = scale.y * kPieceHeight;
            setUVs(verts, piece);
            for (int i = 0; i < pConfig->numMidSegments; i++) {
                setCornersXY(verts, pos.x, pos.y - height, pos.x + size.x, pos.y);
                GrMan->RenderTriStrip(4, verts, 0);
                pos.y -= height;
            }
        }
        {
            cTextureElement* piece = pieces[0];
            GrMan->SetTexture(piece->mSourceShape, 0);
            setUVs(verts, piece);
            setCornersXY(verts, pos.x, pos.y - scale.y * kTopHeight, pos.x + size.x, pos.y);
            GrMan->RenderTriStrip(4, verts, 0);
        }
    } else {
        // Up to the fill line: the piece it goes through is cut there, texture and all, and is the last one.
        float bottom = pos.y + size.y;
        float fillY = pos.y + size.y * (1.0f - fill);
        if (pFilled != 0) {
            pFilled->X = pos.x;
            pFilled->H = bottom - fillY;
            pFilled->W = size.x;
            pFilled->Y = fillY;
        }
        {
            cTextureElement* piece = pieces[2];
            float height = scale.y * kPieceHeight;
            float y = bottom - height;
            float v = piece->mTop;
            int bCut = y <= fillY;
            if (bCut) {
                v = v + (piece->mBottom - v) * (fillY - y) / height;
                y = fillY;
            }
            GrMan->SetTexture(piece->mSourceShape, 0);
            setUVsFrom(verts, piece, v);
            setCornersXY(verts, pos.x, y, pos.x + size.x, bottom);
            GrMan->RenderTriStrip(4, verts, 0);
            bottom = y;
            if (bCut)
                return;
        }
        {
            cTextureElement* piece = pieces[1];
            float height = scale.y * kPieceHeight;
            GrMan->SetTexture(piece->mSourceShape, 0);
            setUVs(verts, piece);
            for (int i = 0; i < pConfig->numMidSegments; i++) {
                float y = bottom - height;
                int bCut = y <= fillY;
                if (bCut) {
                    float v = piece->mTop + (piece->mBottom - piece->mTop) * (fillY - y) / height;
                    verts[0].v = v;
                    verts[1].v = v;
                    y = fillY;
                }
                setCornersXY(verts, pos.x, y, pos.x + size.x, bottom);
                GrMan->RenderTriStrip(4, verts, 0);
                bottom = y;
                if (bCut)
                    return;
            }
        }
        {
            cTextureElement* piece = pieces[0];
            float height = scale.y * kTopHeight;
            float y = bottom - height;
            float v = piece->mTop;
            int bCut = y <= fillY;
            if (bCut) {
                v = v + (piece->mBottom - v) * (fillY - y) / height;
                y = fillY;
            }
            GrMan->SetTexture(piece->mSourceShape, 0);
            setUVsFrom(verts, piece, v);
            setCornersXY(verts, pos.x, y, pos.x + size.x, bottom);
            GrMan->RenderTriStrip(4, verts, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", cOVStateHUD1P_renderWipeoutMeter);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// How far the rider has got up again: the button to hammer, a bar with two caps and its fill (0 .. 1).
void cOVStateHUD1P::renderWipeoutMeter(const tHUDDef* pHUDDef, const tBarConfig* pConfig, int player, int bHelp,
                                       const t2Vector& meterScale, float fill, float alpha)
{
    const float kButtonSize = 20.0f;
    const float kButtonGap = 3.0f;
    const float kCapWidth = 9.0f;
    cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int mapping = players->getControllerMapping(mRiderInfo[player].rider);
    t2Vector elemPos;
    t2Vector scale;
    if (bHelp != 0) {
        tARGB colour;
        pHUDDef[kHUD_WipeOutRecoverMeterHelp].getPos(elemPos);
        pHUDDef[kHUD_WipeOutRecoverMeterHelp].getScale(scale);
        pHUDDef[kHUD_WipeOutRecoverMeterHelp].getColour(colour);
        if (mapping == 0) {
            drawTextPictLine(&mTextRecoverHelp, elemPos, scale, colour, pHUDDef[kHUD_WipeOutRecoverMeterHelp].pivotX,
                             pHUDDef[kHUD_WipeOutRecoverMeterHelp].pivotY);
        } else {
            drawTextPictLine(&mTextRecoverHelpAlt, elemPos, scale, colour, pHUDDef[kHUD_WipeOutRecoverMeterHelp].pivotX,
                             pHUDDef[kHUD_WipeOutRecoverMeterHelp].pivotY);
        }
    }
    t2Vector size;
    t2Vector pos;
    t2Vector work;      // the unit scale, then the button's size, then the bar's place
    pHUDDef[kHUD_WipeOutRecoverMeter].getPos(elemPos);
    pHUDDef[kHUD_WipeOutRecoverMeter].getSize(size, 0);
    pHUDDef[kHUD_WipeOutRecoverMeter].getScale(scale);
    scale.x *= meterScale.x;
    scale.y *= meterScale.y;
    size.x *= scale.x;
    size.y *= scale.y;
    work.x = 1.0f;
    work.y = 1.0f;
    calcElemPos(pos, elemPos, size, work, pHUDDef[kHUD_WipeOutRecoverMeter].pivotX,
                pHUDDef[kHUD_WipeOutRecoverMeter].pivotY, player);
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[kHUD_WipeOutRecoverMeter].layer);
    tBxVertex verts[4];
    for (int i = 0; i < 4; i++) {
        int vertAlpha = (int)(alpha * 128.0f);
        verts[i].a = vertAlpha;
        verts[i].r = 128;
        verts[i].g = 128;
        verts[i].b = 128;
        verts[i].one = 1.0f;
    }
    {
        cTextureElement* button = mpGenTexElem[mapping == 0 ? kGenTex_SquareButton : kGenTex_SquareButtonAlt];
        work.x = scale.x * kButtonSize;
        work.y = scale.y * kButtonSize;
        t2Vector buttonPos;
        buttonPos.x = pos.x;
        buttonPos.y = pos.y + (size.y - work.y) * 0.5f;
        GrMan->SetTexture(button->mSourceShape, 0);
        setUVs(verts, button);
        setCorners(verts, buttonPos, work.x, work.y);
        GrMan->RenderTriStrip(4, verts, 0);
    }
    float buttonSpan = work.x + scale.x * kButtonGap;
    pos.x += buttonSpan;
    size.x -= buttonSpan;
    work = pos;
    float capWidth = scale.x * (pConfig->partScale * kCapWidth);
    {
        cTextureElement* cap = mpGenTexElem[kGenTex_WipeoutBarCap];
        GrMan->SetTexture(cap->mSourceShape, 0);
        setUVs(verts, cap);
        setCorners(verts, pos, capWidth, size.y);
        GrMan->RenderTriStrip(4, verts, 0);
        pos.x += capWidth;
    }
    if (pConfig->numMidSegments > 0) {
        cTextureElement* middle = mpGenTexElem[kGenTex_WipeoutBarMid];
        GrMan->SetTexture(middle->mSourceShape, 0);
        float width = size.x - (capWidth + capWidth);
        setUVs(verts, middle);
        setCorners(verts, pos, width, size.y);
        GrMan->RenderTriStrip(4, verts, 0);
        pos.x += width;
    }
    {
        cTextureElement* cap = mpGenTexElem[kGenTex_WipeoutBarCap];
        GrMan->SetTexture(cap->mSourceShape, 0);
        setUVsMirrored(verts, cap);
        setCorners(verts, pos, capWidth, size.y);
        GrMan->RenderTriStrip(4, verts, 0);
        pos.x += capWidth;
    }
    if (fill <= 0.0f)
        return;
    {
        if (cOVStateHUD1P_renderWipeoutMeter_initFlag == 0) {
            cOVStateHUD1P_renderWipeoutMeter_initFlag = 1;
            cOVStateHUD1P_renderWipeoutMeter_fillInset.x = 3.0f;
            cOVStateHUD1P_renderWipeoutMeter_fillInset.y = 3.0f;
        }
        t2Vector inset;
        inset.x = cOVStateHUD1P_renderWipeoutMeter_fillInset.x * scale.x;
        inset.y = cOVStateHUD1P_renderWipeoutMeter_fillInset.y * scale.y;
        t2Vector fillSize;
        fillSize.x = (size.x - (inset.x + inset.x)) * fill;
        fillSize.y = size.y - (inset.y + inset.y);
        tARGB colour = kWipeoutRecoverFillColour;
        colour.A *= alpha;
        work.x += inset.x;
        work.y += inset.y;
        GrMan->SetDrawLayer((eGMDrawLayer)(pHUDDef[kHUD_WipeOutRecoverMeter].layer + 1));
        t2Vector one;
        one.x = 1.0f;
        one.y = 1.0f;
        renderQuad(work, fillSize, one, colour);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", renderRank__13cOVStateHUD1PPcPii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The rider's place: its digit and the ordinal's ending, and under that a slash and the number of riders. A new first
// place swings in size and another fades in (rankAnimFrame); both glow (rankGlowFrame).
void cOVStateHUD1P::renderRank(const tHUDDef* pHUDDef, const tHUDRiderInfo* pRiderInfo, int reflect)
{
    const float kGlowGrow = 1.8101751f;
    t2Vector one;
    tARGB colour;
    t2Vector scale;
    t2Vector elemPos;
    t2Vector ordinalSize;
    t2Vector digitSize;
    t2Vector size;
    t2Vector pos;
    tARGB totalColour;
    t2Vector totalSize;
    t2Vector ordinalPos;
    t2Vector glowPos;
    t2Vector digitGlowSize;
    t2Vector ordinalGlowSize;
    one.x = 1.0f;
    one.y = 1.0f;
    float swing = 1.0f;
    cRider* pRider = SSXApp->getGame()->getAI()->getRider(pRiderInfo->rider);
    rankHUDDefs[pRider->RaceRanking].getColour(colour);
    float animFrame = pRiderInfo->rankAnimFrame;
    if (animFrame >= 0.0f) {
        if (pRider->RaceRanking == 0) {
            swing = getSwing(animFrame) * 0.199636310338974f * (1.0f - animFrame * animFrame) + swing;
        } else {
            colour.A = colour.A * (animFrame * 0.5f + 0.5f);
        }
    }
    pHUDDef[kHUD_Rank].getScale(scale);
    pHUDDef[kHUD_Rank].getPos(elemPos);
    rankHUDDefs[kRankHUD_Ordinal].getSize(ordinalSize, 0);
    ordinalSize.x *= scale.x;
    ordinalSize.y *= scale.y;
    rankHUDDefs[pRider->RaceRanking].getSize(digitSize, mpNumWhite[pRider->RaceRanking]);
    digitSize.x *= scale.x;
    digitSize.y *= scale.y;
    size.x = digitSize.x + ordinalSize.x;
    size.y = digitSize.y;
    calcElemPos(pos, elemPos, size, one, pHUDDef[kHUD_Rank].pivotX, pHUDDef[kHUD_Rank].pivotY, reflect);
    pos.x += digitSize.x;
    pos.y += ordinalSize.y;
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[kHUD_Rank].layer);
    rankHUDDefs[kRankHUD_Slash].getColour(totalColour);
    rankHUDDefs[kRankHUD_Slash].getSize(totalSize, 0);
    totalSize.x *= scale.x;
    totalSize.y *= scale.y;
    renderBitmap(mpNumSlash, pos, totalSize, one, totalColour);
    pos.x += totalSize.x;
    rankHUDDefs[kRankHUD_Total].getColour(totalColour);
    rankHUDDefs[kRankHUD_Total].getSize(totalSize, 0);
    cBE::getBE()->getInterface(kInt_Newrace);
    renderBitmap(mpNumWhite[cBENewRaceInterface_newRace.iNumberRiders - 1], pos, totalSize, scale, totalColour);
    if (swing != 1.0f) {
        digitSize.x *= swing;
        digitSize.y *= swing;
        ordinalSize.x *= swing;
        ordinalSize.y *= swing;
        size.x *= swing;
        size.y *= swing;
    }
    calcElemPos(pos, elemPos, size, one, pHUDDef[kHUD_Rank].pivotX, pHUDDef[kHUD_Rank].pivotY, reflect);
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[kHUD_Rank].layer);
    renderBitmap(mpNumWhite[pRider->RaceRanking], pos, digitSize, one, colour);
    signed char ordinal = pRider->RaceRanking < 4 ? pRider->RaceRanking : 3;
    ordinalPos = pos;
    cTextureElement* pOrdinal = mpNumOrdinal[ordinal];
    ordinalPos.x += digitSize.x;
    renderBitmap(pOrdinal, ordinalPos, ordinalSize, one, colour);
    if (pRiderInfo->rankGlowFrame >= 0.0f) {
        GrMan->SetDrawLayer((eGMDrawLayer)(pHUDDef[kHUD_Rank].layer - 1));
        glowPos = pos;
        digitGlowSize = digitSize;
        renderGlow(colour, glowPos, digitGlowSize, pRiderInfo->rankGlowFrame, kGlowGrow, kGlowGrow, 0.5f, 1.0f);
        glowPos = ordinalPos;
        ordinalGlowSize = ordinalSize;
        renderGlow(colour, glowPos, ordinalGlowSize, pRiderInfo->rankGlowFrame, kGlowGrow, kGlowGrow, 0.5f, 1.0f);
    }
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_fe", calcElemPosX__C13cOVStateHUD1Pfffii);

HEADER_INCLUDE_ASM("fe/all_in_one_fe", calcElemPosY__C13cOVStateHUD1Pfffi);

//100%
INCLUDE_ASM("fe/all_in_one_fe", cOVStateHUD1P_renderGlow);
#ifdef SKIP_ASM
// The glow texture over a box, grown about its middle; pos and size come back grown (pos.x at the last column).
// animFrame 0 .. 2: the alpha goes from alphaMin to alphaMax and back. A box wider than two of the texture's round ends
// is drawn in three columns, the middle one stretched.
void cOVStateHUD1P::renderGlow(const tARGB& glowColour, t2Vector& pos, t2Vector& size, float animFrame, float growX,
                               float growY, float alphaMin, float alphaMax)
{
    tARGB faded = glowColour;
    tARGB& colour = faded;
    float range = alphaMax - alphaMin;
    colour.A = colour.A * (alphaMin + (animFrame > 1.0f ? range * (2.0f - animFrame) : range * animFrame));
    float extraX = size.X() * (growX - 1.0f);
    float extraY = size.Y() * (growY - 1.0f);
    pos.X() -= extraX * 0.5f;
    pos.Y() -= extraY * 0.5f;
    size.X() += extraX;
    size.Y() += extraY;
    int texture = mGlow.mSourceShape;
    GrMan->SetTexture(texture, 0);
    if (size.X() > 2.0f * kGlowEnd) {
        float middle = (mGlow.mLeft + mGlow.mRight) * 0.5f;
        renderGlowStrip(colour, pos, kGlowEnd, size.Y(), mGlow.mLeft, mGlow.mTop, middle, mGlow.mBottom);
        pos.X() += kGlowEnd;
        renderGlowStrip(colour, pos, size.X() - 2.0f * kGlowEnd, size.Y(), middle, mGlow.mTop, middle, mGlow.mBottom);
        pos.X() += size.X() - 2.0f * kGlowEnd;
        renderGlowStrip(colour, pos, kGlowEnd, size.Y(), middle, mGlow.mTop, mGlow.mRight, mGlow.mBottom);
    } else {
        renderGlowStrip(colour, pos, size.X(), size.Y(), mGlow.mLeft, mGlow.mTop, mGlow.mRight, mGlow.mBottom);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", cOVStateHUD1P_renderGlowStrip);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline void setGlowVertex(tBxVertex* verts, int i, const tARGB& colour, float left, float right)
{
    int alpha = (int)(colour.A * 128.0f);
    int red = (int)(colour.R * 128.0f);
    int green = (int)(colour.G * 128.0f);
    int blue = (int)(colour.B * 128.0f);
    verts[i].a = alpha;
    verts[i].r = red;
    verts[i].g = green;
    verts[i].b = blue;
    verts[i].one = 1.0f;
    if (i & 1)
        verts[i].u = right;
    else
        verts[i].u = left;
}

// One column of the glow, in three rows when it is tall (as renderGlow's columns).
void cOVStateHUD1P::renderGlowStrip(const tARGB& colour, const t2Vector& pos, float width, float height, float left,
                                    float top, float right, float bottom)
{
    if (height > 2.0f * kGlowEnd) {
        tBxVertex verts[8];
        for (int i = 0; i < 8; i++)
            setGlowVertex(verts, i, colour, left, right);
        verts[0].v = top;
        verts[1].v = top;
        verts[2].v = (top + bottom) * 0.5f;
        verts[3].v = (top + bottom) * 0.5f;
        verts[4].v = (top + bottom) * 0.5f;
        verts[5].v = (top + bottom) * 0.5f;
        verts[6].v = bottom;
        verts[7].v = bottom;
        verts[0].p = t4Vector(pos.x, pos.y, 0.0f, 1.0f);
        verts[1].p = t4Vector(pos.x + width, pos.y, 0.0f, 1.0f);
        verts[2].p = t4Vector(pos.x, pos.y + kGlowEnd, 0.0f, 1.0f);
        verts[3].p = t4Vector(pos.x + width, pos.y + kGlowEnd, 0.0f, 1.0f);
        verts[4].p = t4Vector(pos.x, pos.y + height - kGlowEnd, 0.0f, 1.0f);
        verts[5].p = t4Vector(pos.x + width, pos.y + height - kGlowEnd, 0.0f, 1.0f);
        verts[6].p = t4Vector(pos.x, pos.y + height, 0.0f, 1.0f);
        verts[7].p = t4Vector(pos.x + width, pos.y + height, 0.0f, 1.0f);
        GrMan->RenderTriStrip(8, verts, 0);
    } else {
        tBxVertex verts[4];
        for (int i = 0; i < 4; i++)
            setGlowVertex(verts, i, colour, left, right);
        verts[0].v = top;
        verts[1].v = top;
        verts[2].v = bottom;
        verts[3].v = bottom;
        setCorners(verts, pos, width, height);
        GrMan->RenderTriStrip(4, verts, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", cOVStateHUD1P_renderUberChar);
#ifdef SKIP_ASM
// renderGlow, but the box stays as it is. (EA's compiler put a copy of renderGlow's body here.)
static inline void renderGlowOver(cOVStateHUD1P* self, const tARGB& glowColour, const t2Vector& glowPos,
                                  const t2Vector& glowSize, float animFrame, float growX, float growY, float alphaMin,
                                  float alphaMax)
{
    tARGB colour = glowColour;
    t2Vector pos = glowPos;
    t2Vector size = glowSize;
    float range = alphaMax - alphaMin;
    colour.A = colour.A * (alphaMin + (animFrame > 1.0f ? range * (2.0f - animFrame) : range * animFrame));
    float extraX = size.x * (growX - 1.0f);
    float extraY = size.y * (growY - 1.0f);
    pos.x -= extraX * 0.5f;
    pos.y -= extraY * 0.5f;
    size.x += extraX;
    size.y += extraY;
    const cTextureElement& glow = self->mGlow;
    t2Vector& column = pos;
    GrMan->SetTexture(glow.mSourceShape, 0);
    if (size.x > 2.0f * kGlowEnd) {
        float end = kGlowEnd;
        float middle = (glow.mLeft + glow.mRight) * 0.5f;
        self->renderGlowStrip(colour, column, end, size.y, glow.mLeft, glow.mTop, middle, glow.mBottom);
        pos.x += end;
        self->renderGlowStrip(colour, column, size.x - 2.0f * kGlowEnd, size.y, middle, glow.mTop, middle,
                              glow.mBottom);
        pos.x += size.x - 2.0f * kGlowEnd;
        self->renderGlowStrip(colour, column, end, size.y, middle, glow.mTop, glow.mRight, glow.mBottom);
    } else {
        self->renderGlowStrip(colour, column, size.x, size.y, glow.mLeft, glow.mTop, glow.mRight, glow.mBottom);
    }
}

// A letter of UBERSUPER (0 .. 8): alone and faint while it is not earned, else on its background, and glowing once it
// is locked. scale comes back as the font's.
void cOVStateHUD1P::renderUberChar(const tHUDDef* pHUDDef, const tHUDRiderInfo* pRiderInfo, int reflect, int letter,
                                   t2Vector& scale, const t2Vector& bkgdScale, int state, int layerOffset)
{
    t2Vector one(1.0f, 1.0f);
    sUberCharElems mirrored = D_0046ED40;
    char text[2] = "*";
    t2Vector elemPos;
    t2Vector size;
    t2Vector pos;
    tARGB colour;
    signed char hudElem;
    if (reflect == 0) {
        hudElem = letter * 2 + kHUD_UberBuild0;
    } else {
        hudElem = mirrored.hudElem[letter];
    }
    tARGB* pColour = &colour;
    colour.A = 0.4f;
    colour.R = 1.0f;
    colour.G = 1.0f;
    colour.B = 1.0f;
    if (state == keUberCharState_UberLocked) {
        pHUDDef[hudElem].getColour(*pColour);
    }
    text[0] = uberLetters[letter];
    pHUDDef[hudElem].getPos(elemPos);
    pHUDDef[hudElem].getSize(size, 0);
    calcElemPos(pos, elemPos, size, scale, pHUDDef[hudElem].pivotX, pHUDDef[hudElem].pivotY, reflect);
    scale.X() = scale.X() * (1.0f / 18.0f) * size.X();
    scale.Y() = scale.Y() * (1.0f / 18.0f) * size.Y();
    GrMan->SetDrawLayer((eGMDrawLayer)(pHUDDef[hudElem].layer + layerOffset));
    mpHUDFont->setColor(colour);
    mpHUDFont->setScale(scale);
    mpHUDFont->text(pos.X(), pos.Y(), text);
    mpHUDFont->setScale(one);
    if (state != keUberCharState_Unlit) {
        int bkgdElem = hudElem + 1;
        const tHUDDef* pBkgd = &pHUDDef[bkgdElem];
        pBkgd->getPos(elemPos);
        pBkgd->getSize(size, 0);
        size.X() *= bkgdScale.X();
        size.Y() *= bkgdScale.Y();
        // (the letter's pivots)
        calcElemPos(pos, elemPos, size, one, pHUDDef[hudElem].pivotX, pHUDDef[hudElem].pivotY, reflect);
        pBkgd->getColour(*pColour);
        mpHUDFont->setColor(colour);
        GrMan->SetDrawLayer((eGMDrawLayer)(pBkgd->layer + layerOffset));
        renderBitmap(mpGenTexElem[kGenTex_UberCharBkgd], pos, size, one, *pColour);
        if (state == keUberCharState_UberLocked && pRiderInfo->uberGlowFrame >= 0.0f) {
            int glowOffset = layerOffset - 1;
            GrMan->SetDrawLayer((eGMDrawLayer)(pBkgd->layer + glowOffset));
            renderGlowOver(this, pRiderInfo->uberGlowColour, pos, size, pRiderInfo->uberGlowFrame, 3.4f, 3.4f,
                           0.26035488f, 0.49998537f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", renderTrickLevel__13cOVStateHUD1PPciiP8t2VectorT4f);
#ifdef SKIP_ASM
// A row of stars, one for each of the trick's levels (1 .. 5), in the element's place or about *pCentre.
void cOVStateHUD1P::renderTrickLevel(const tHUDDef* pHUDDef, int level, int reflect, const t2Vector* pCentre,
                                     const t2Vector* pScale, float alpha)
{
    const float kGap = 2.0f;
    if (level > 0) {
        tARGB colours[5] = { kTrickColourLevel1, kTrickColourLevel2, kTrickColourLevel3, kTrickColourLevel4,
                             kTrickColourLevel5 };
        t2Vector elemPos;
        t2Vector pos;
        t2Vector size;
        t2Vector scale;
        t2Vector rowSize;
        tARGB colour;
        pHUDDef[kHUD_TrickLevel].getPos(elemPos);
        pHUDDef[kHUD_TrickLevel].getSize(size, mpGenTexElem[kGenTex_TrickStar]);
        pHUDDef[kHUD_TrickLevel].getScale(scale);
        if (pScale) {
            scale.x *= pScale->x;
            scale.y *= pScale->y;
        }
        if (pCentre == 0) {
            rowSize.x = size.x * level + (level - 1) * kGap;
            rowSize.y = size.y;
            calcElemPos(pos, elemPos, rowSize, scale, pHUDDef[kHUD_TrickLevel].pivotX, pHUDDef[kHUD_TrickLevel].pivotY,
                        reflect);
        } else {
            pos = *pCentre;
            pos.x -= (size.x * level + (level - 1) * kGap) * scale.x * 0.5f;
            pos.y -= size.y * scale.y * 0.5f;
        }
        GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[kHUD_TrickLevel].layer);
        float step = (size.x + kGap) * scale.x;
        colour = colours[level - 1];
        colour.A *= alpha;
        for (int i = 0; i < level; i++) {
            renderBitmap(mpGenTexElem[kGenTex_TrickStar], pos, size, scale, colour);
            pos.x += step;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", renderFinishMessage__13cOVStateHUD1PiPiii);
#ifdef SKIP_ASM
// The finish banner with the rider's time or points under it, or the banner of a rider who ran out of time.
void cOVStateHUD1P::renderFinishMessage(const tHUDDef* pHUDDef, const tHUDRiderInfo* pRiderInfo, int reflect,
                                        int bTimeUp)
{
    const float kResultScale = 1.9075785f;
    t2Vector one;
    t2Vector pos;
    t2Vector elemPos;
    t2Vector size;
    t2Vector scale;
    tARGB colour;
    char text[64];
    tARGB resultColour;
    int hudElem = kHUD_Finish;
    cRider* pRider = SSXApp->getGame()->getAI()->getRider(pRiderInfo->rider);
    cTextureElement* pBanner = mpGenTexElem[kGenTex_Finish];
    if (bTimeUp) {
        pBanner = mpGenTexElem[kGenTex_TimeUp];
        hudElem = kHUD_TimeExpired;
    }
    one.x = 1.0f;
    one.y = 1.0f;
    pHUDDef[hudElem].getPos(elemPos);
    pHUDDef[hudElem].getSize(size, pBanner);
    pHUDDef[hudElem].getScale(scale);
    size.x *= scale.x;
    size.y *= scale.y;
    calcElemPos(pos, elemPos, size, one, pHUDDef[hudElem].pivotX, pHUDDef[hudElem].pivotY, reflect);
    pHUDDef[hudElem].getColour(colour);
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[hudElem].layer);
    renderBitmap(pBanner, pos, size, one, colour);
    if (bTimeUp == 0) {
        cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
        int gameMode = newRace->getGameMode();
        int aiIndex = pRider->getAIIndex();
        int result = cGameModeMan::uiFinalScores[aiIndex];
        PC_HOOK(career_coop_total, aiIndex, &result); // PC: co-op Freestyle: the duo's score on either screen (pc/ctm)
        if (gameMode == kGAMEMODE_RACE || gameMode == kGAMEMODE_TIMECHALLENGE) {
            int seconds = (int)((float)result * (1.0f / 60.0f));
            int secondsLeft = seconds % 3600;
            sprintf(text, "%02d:%02d:%02d", seconds / 3600, secondsLeft / 60, secondsLeft % 60);
        } else {
            sprintf(text, "%d", result + pRiderInfo->pointOffset);
        }
        pos.x += size.x * 0.5f;
        pos.y += size.y;
        scale.x *= kResultScale;
        scale.y *= kResultScale;
        mpHUDFont->setScale(scale);
        resultColour = kFinishResultsMsgColour;
        mpHUDFont->setColor(resultColour);
        mpHUDFont->centertext(pos.x, pos.y, text);
        mpHUDFont->setScale(one);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", renderCollectibles__13cOVStateHUD1PPcP6cRiderif);
#ifdef SKIP_ASM
// The collectibles' icon and "found/all" of the place the rider is in; it swings in size after a find (animFrame).
void cOVStateHUD1P::renderCollectibles(const tHUDDef* pHUDDef, cRider* pRider, int reflect, float animFrame)
{
    const float kSwingTime = 0.43995428f;
    t2Vector one;
    t2Vector pos;
    t2Vector elemPos;
    t2Vector size;
    t2Vector scale;
    tARGB colour;
    char text[64];
    cSectionMan* sectionMan = SSXApp->getGame()->getSectionMan();
    int location = sectionMan->mBELocationID;
    PC_HOOK(career_hud_location, &location); // PC: an online co-op career: the shown rider's own location (pc/ctm)
    if (sectionMan->isActive(location)) {
        float swing = 1.0f;
        one.x = 1.0f;
        one.y = 1.0f;
        cBEMissionInterface* mission = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
        if (animFrame < kSwingTime) {
            float frame = animFrame * 2.2729635f;
            swing = getSwing(frame) * 0.19996199011802673f * (1.0f - frame * frame) + 1.0f;
        }
        pHUDDef[kHUD_Collectibles].getPos(elemPos);
        pHUDDef[kHUD_Collectibles].getSize(size, mpGenTexElem[kGenTex_Collectibles]);
        pHUDDef[kHUD_Collectibles].getScale(scale);
        size.x *= swing;
        size.y *= swing;
        scale.x *= swing;
        scale.y *= swing;
        calcElemPos(pos, elemPos, size, one, pHUDDef[kHUD_Collectibles].pivotX, pHUDDef[kHUD_Collectibles].pivotY,
                    reflect);
        GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[kHUD_Collectibles].layer);
        colour.A = 1.0f;
        colour.R = 1.0f;
        colour.G = 1.0f;
        colour.B = 1.0f;
        renderBitmap(mpGenTexElem[kGenTex_Collectibles], pos, size, one, colour);
        pos.x += size.x;
        pos.y += (size.y - mpHUDFont->getMaxCharHeight() * scale.y) * 0.5f;
        if (animFrame > kSwingTime) {
            pHUDDef[kHUD_Collectibles].getColour(colour);
        } else {
            colour = kGetCollectibleCountChangeColour;
        }
        mpHUDFont->setScale(scale);
        mpHUDFont->setColor(colour);
        sprintf(text, "%d/%d", mission->getCurrentCollectForSection(pRider->getAIIndex(), location),
                mission->getTotalCollectForSection(location));
        mpHUDFont->text(pos.x, pos.y, text);
        mpHUDFont->setScale(one);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", cOVStateHUD1P_renderMissionIndicator);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The mission's number in a circle whose colour says whether it is done.
void cOVStateHUD1P::renderMissionIndicator(const tHUDDef* pHUDDef)
{
    const float kNumberScale = 0.7761135697364807f;
    t2Vector circleCentre;
    t2Vector pos;
    tARGB colour;
    t2Vector elemPos;
    t2Vector size;
    t2Vector circlePos;
    if (cOVStateHUD1P_renderMissionIndicator_scaleInitFlag == 0) {
        cOVStateHUD1P_renderMissionIndicator_scaleInitFlag = 1;
        cOVStateHUD1P_renderMissionIndicator_scale.x = 1.0f;
        cOVStateHUD1P_renderMissionIndicator_scale.y = 1.0f;
    }
    if (cOVStateHUD1P_renderMissionIndicator_circleOffsetInitFlag == 0) {
        cOVStateHUD1P_renderMissionIndicator_circleOffsetInitFlag = 1;
        cOVStateHUD1P_renderMissionIndicator_circleOffset.x = 6.0f;
        cOVStateHUD1P_renderMissionIndicator_circleOffset.y = 6.0f;
    }
    if (cOVStateHUD1P_renderMissionIndicator_circleSizeInitFlag == 0) {
        cOVStateHUD1P_renderMissionIndicator_circleSizeInitFlag = 1;
        cOVStateHUD1P_renderMissionIndicator_circleSize.x = 34.0f;
        cOVStateHUD1P_renderMissionIndicator_circleSize.y = 34.0f;
    }
    float half = 0.5f;
    pos.x = cOVStateHUD1P_renderMissionIndicator_circleSize.x * half;
    pos.y = cOVStateHUD1P_renderMissionIndicator_circleSize.y * half;
    circleCentre.x = cOVStateHUD1P_renderMissionIndicator_circleOffset.x + pos.x;
    circleCentre.y = cOVStateHUD1P_renderMissionIndicator_circleOffset.y + pos.y;
    int layer = pHUDDef[kHUD_MissionIndicator].layer;
    pHUDDef[kHUD_MissionIndicator].getPos(elemPos);
    pHUDDef[kHUD_MissionIndicator].getSize(size, mpGenTexElem[kGenTex_MissionBkgd]);
    calcElemPos(pos, elemPos, size, cOVStateHUD1P_renderMissionIndicator_scale, pHUDDef[kHUD_MissionIndicator].pivotX,
                pHUDDef[kHUD_MissionIndicator].pivotY, 0);
    pHUDDef[kHUD_MissionIndicator].getColour(colour);
    GrMan->SetDrawLayer((eGMDrawLayer)layer);
    renderBitmap(mpGenTexElem[kGenTex_MissionBkgd], pos, size, cOVStateHUD1P_renderMissionIndicator_scale, colour);
    cBEMissionInterface* mission = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    if (mission->isMissionCompleted(mLastMissionID) == 0) {
        colour = kMissionStatusIncompleteColour;
    } else {
        colour = kMissionStatusCompleteColour;
    }
    circlePos.x = pos.x + cOVStateHUD1P_renderMissionIndicator_circleOffset.x;
    // (retail's slip: pos.x for the y too)
    circlePos.y = pos.x + cOVStateHUD1P_renderMissionIndicator_circleOffset.y;
    layer++;
    GrMan->SetDrawLayer((eGMDrawLayer)layer);
    renderBitmap(mpGenTexElem[kGenTex_MissionCircle], circlePos, cOVStateHUD1P_renderMissionIndicator_circleSize,
                 cOVStateHUD1P_renderMissionIndicator_scale, colour);
    float halfTextHeight = mpHUDFont->getMaxCharHeight() * (kNumberScale * 0.5f);
    int index = mission->getMissionIdx(mLastMissionID);
    colour = kMissionIDColour;
    mpHUDFont->setColor(colour);
    mpHUDFont->setScale(kNumberScale, kNumberScale);
    layer += 2;
    GrMan->SetDrawLayer((eGMDrawLayer)layer);
    float centreX = circleCentre.x;
    float centreY = circleCentre.y;
    mpHUDFont->centertextf(pos.x + centreX, pos.y + centreY - halfTextHeight, "%d", index + 1);
    mpHUDFont->setScale(1.0f, 1.0f);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", cOVStateHUD1P_renderSpeed);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The unit, with the speed centred above it, smaller when it has three digits.
void cOVStateHUD1P::renderSpeed(const tHUDDef* pHUDDef, cRider* pRider, int reflect)
{
    cBEOptionInterface* option = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    tBEOptionDB options = option->getOptions();
    t2Vector elemPos;
    t2Vector scale;
    tARGB colour;
    tRect extent;
    t2Vector pos;
    t2Vector size;
    // FAKEMATCH: both names up front keep the second in its register across getVelocity; plain form (units = str_MPH in
    // the branch) 91.11%.
    char* kmh = str_KM_H;
    char* mph = str_MPH;
    char* units = kmh;
    float speed = Vec4Length(*pRider->getVelocity()) * 0.035999998450279236f;   // cm/s to km/h
    if (!options.iUseMetricUnits) {
        speed *= 0.6209999918937683f;
        units = mph;
    }
    pHUDDef[kHUD_Speed].getPos(elemPos);
    pHUDDef[kHUD_Speed].getScale(scale);
    pHUDDef[kHUD_Speed].getColour(colour);
    mpHUDFont->setColor(colour);
    mpHUDFont->setScale(scale);
    mpHUDFont->textExtent(units, &extent);
    size.x = extent.W;
    size.y = extent.H;
    calcElemPos(pos, elemPos, size, t2Vector(1.0f, 1.0f), pHUDDef[kHUD_Speed].pivotX, pHUDDef[kHUD_Speed].pivotY,
                reflect);
    mpHUDFont->text(pos.x, pos.y, units);
    char text[8];
    sprintf(text, "%d", (int)(speed + 0.5f));
    if (strlen(text) > 2)
        scale *= 1.1214120388031006f;
    else
        scale *= 1.3623675107955933f;
    mpHUDFont->setScale(scale);
    pos.x += size.x * 0.5f;
    pos.y -= mpHUDFont->getMaxCharHeight() * scale.y * 0.5f + 14.003287315368652f;
    mpHUDFont->centertext(pos.x, pos.y, text);
    mpHUDFont->setScale(t2Vector(1.0f, 1.0f));
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", func_002204A0);
#ifdef SKIP_ASM
// The radio's box with the song's lines (mBigRadioText): it slides in from the left or from below, then the lines fade
// in (mBigRadioBkgdAnimFrame, mBigRadioTextAnimFrame). (Name ours.)
void cOVStateHUD1P::renderBigRadio(const tHUDDef* pHUDDef, int bFromLeft)
{
    const float kLeftWidth = 42.0f;
    const float kRightWidth = 14.0f;
    const float kMargin = 20.0f;
    t2Vector one;
    tARGB colour;
    t2Vector elemPos;
    t2Vector scale;
    t2Vector size;
    t2Vector pos;
    float yScale = 1.0f / GrMan->GetTVDisplayFormat()->mfTVYScale;
    one.x = 1.0f;
    one.y = 1.0f;
    pHUDDef[kHUD_RadioBig].getPos(elemPos);
    pHUDDef[kHUD_RadioBig].getScale(scale);
    scale.y *= yScale;
    signed char align = pHUDDef[kHUD_RadioBig].pivotX;
    signed char layer = pHUDDef[kHUD_RadioBig].layer;
    size = mBigRadioBkgdSize;
    size.y *= yScale;
    calcElemPos(pos, elemPos, size, one, align, pHUDDef[kHUD_RadioBig].pivotY, 0);
    float frame = mBigRadioBkgdAnimFrame;
    if (frame < 1.0f) {
        float slide = 1.0f - frame;
        slide *= slide;
        if (bFromLeft) {
            pos.x -= slide * (pos.x + 30.0f + size.x);
        } else {
            pos.y += slide * (510.0f - pos.y);
        }
    }
    pHUDDef[kHUD_RadioBig].getColour(colour);
    {
        tBxVertex verts[4];
        for (int i = 0; i < 4; i++) {
            verts[i].a = 128;
            verts[i].r = 128;
            verts[i].g = 128;
            verts[i].b = 128;
            verts[i].one = 1.0f;
        }
        float widths[3] = { kLeftWidth, size.x - (kLeftWidth + kRightWidth), kRightWidth };
        float bottom = pos.y + size.y;
        t2Vector quadPos = pos;
        GrMan->SetDrawLayer((eGMDrawLayer)layer);
        for (int part = 0; part < 3; part++) {
            const float& width = widths[part];
            cTextureElement* pElem = mpGenTexElem[kGenTex_BigRadioLeft + part];
            float right = quadPos.x + width;
            setCorners(verts, quadPos.x, quadPos.y, right, bottom);
            setUVs(verts, pElem);
            GrMan->SetTexture(pElem->mSourceShape, 0);
            GrMan->RenderTriStrip(4, verts, 0);
            quadPos.x = right;
        }
    }
    t2Vector shadow;
    t2Vector feScale;
    shadow.x = 0.0f;
    shadow.y = 0.0f;
    mpHUDFont->setScale(scale);
    feScale.x = scale.x * 0.75001717f;
    feScale.y = scale.y * 0.75001717f;
    mpFEFont->setScale(feScale);
    mpHUDFont->setShadowOffset(shadow);
    mpFEFont->setShadowOffset(shadow);
    GrMan->SetDrawLayer((eGMDrawLayer)(layer + 2));
    pos.y += 14.002357f;
    for (int line = 0; line < mBigRadioTextLinesNum; line++) {
        cFont* pFont = mpFEFont;
        if (mBigRadioTextLineSongIndexMax < line) {
            colour = kBigRadioTextGeneralColour;
        } else if (line == 0) {
            pFont = mpHUDFont;
            colour = kBigRadioTextHeaderColour;
        } else {
            colour = kBigRadioTextSongColour;
        }
        colour.A *= mBigRadioTextAnimFrame;
        pFont->setColor(colour);
        if (align < 0) {
            pFont->text(pos.x + kMargin, pos.y, mBigRadioText[line].text);
        } else if (align > 0) {
            pFont->text(pos.x - kMargin - mBigRadioText[line].width, pos.y, mBigRadioText[line].text);
        } else {
            pFont->text(pos.x + (size.x - mBigRadioText[line].width) * 0.5f, pos.y, mBigRadioText[line].text);
        }
        pos.y += mBigRadioText[line].height * yScale;
    }
    feScale.x = 2.0f;
    feScale.y = 2.0f;
    mpHUDFont->setShadowOffset(feScale);
    mpFEFont->setShadowOffset(feScale);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", cOVStateHUD1P_renderNISSkipMessage);
#ifdef SKIP_ASM
// How to skip the scene, fading in and out (animFrame 0 .. 1). A script's scene has black bars unless the display is
// anamorphic: the line moves up.
void cOVStateHUD1P::renderNISSkipMessage(const tHUDDef* pHUDDef, float animFrame)
{
    t2Vector pos;
    t2Vector scale;
    pHUDDef[kHUD_NISSkip].getPos(pos);
    pHUDDef[kHUD_NISSkip].getScale(scale);
    cBEOptionInterface* option = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    tBEOptionDB options = option->getOptions();
    tARGB colour;
    if (ScriptEngine->mIsPlaying != 0 && options.iUseWidescreen != kWidescreen_Anamorphic) {
        scale.Y() *= 0.75f;
        pos.Y() -= 60.0f;
    }
    pHUDDef[kHUD_NISSkip].getColour(colour);
    if (animFrame <= 0.5f) {
        colour.A *= animFrame * 2.0f;
    } else {
        colour.A *= (1.0f - animFrame) * 2.0f;
    }
    t2Vector shadowOffset(2.0f, 2.0f);
    mSkipMessage.pFont->setShadowOffset(shadowOffset);
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[kHUD_NISSkip].layer);
    drawTextPictLine(&mSkipMessage, pos, scale, colour, pHUDDef[kHUD_NISSkip].pivotX, pHUDDef[kHUD_NISSkip].pivotY);
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_fe", __13cFEStateLodge);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_13cFEStateLodge);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __24cFEStateLodgeRiderDetail);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_24cFEStateLodgeRiderDetail);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __17cFEStateBuyAttrib);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_17cFEStateBuyAttrib);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __19cFEStateCareerStats);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_19cFEStateCareerStats);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_19cOVState_ENTERLODGE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __19cOVState_ENTERLODGEP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __27cOVState_BIGCHALLENGE_START);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __27cOVState_BIGCHALLENGE_STARTP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_27cOVState_BIGCHALLENGE_START);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __26cOVState_BIGCHALLENGE_FAIL);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __26cOVState_BIGCHALLENGE_FAILP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_26cOVState_BIGCHALLENGE_FAIL);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_17cOVState_TOPTIMES);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __17cOVState_TOPTIMESP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __18cOVState_TRANSPORT);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __18cOVState_TRANSPORTP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_18cOVState_TRANSPORT);

void cOVState_TRANSPORT::onMenuGainFocus(cUIGroup*)
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_fe", cOVState_MAP_cOVState_MAP1);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", cOVState_MAP_cOVState_MAP);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_12cOVState_MAP);

void cOVState_MAP::onMenuGainFocus(cUIGroup*)
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_fe", __23cOVState_PRIVATEMESSAGE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __23cOVState_PRIVATEMESSAGEP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_23cOVState_PRIVATEMESSAGE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __21cOVTemplate_PauseMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", cOVTemplate_PauseMenu_cOVTemplate_PauseMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_21cOVTemplate_PauseMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __22cOVState_PAUSE_COMPETE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __22cOVState_PAUSE_COMPETEP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_22cOVState_PAUSE_COMPETE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __22cOVState_PAUSE_BIGCHAL);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __22cOVState_PAUSE_BIGCHALP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_22cOVState_PAUSE_BIGCHAL);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __23cOVState_PAUSE_FREERIDE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __23cOVState_PAUSE_FREERIDEP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_23cOVState_PAUSE_FREERIDE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __20cOVState_PAUSE_SPOKE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __20cOVState_PAUSE_SPOKEP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_20cOVState_PAUSE_SPOKE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __24cOVState_PAUSE_QUICKPLAY);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __24cOVState_PAUSE_QUICKPLAYP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_24cOVState_PAUSE_QUICKPLAY);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __21cOVState_PAUSE_ONLINE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __21cOVState_PAUSE_ONLINEP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_21cOVState_PAUSE_ONLINE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_22cOVState_PAUSE_OPTIONS);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __22cOVState_PAUSE_OPTIONSP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __27cOVState_PAUSE_ONLINE_ERROR);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __27cOVState_PAUSE_ONLINE_ERRORP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_27cOVState_PAUSE_ONLINE_ERROR);

void cOVState_PAUSE_ONLINE_ERROR::onMenuGainFocus(cUIGroup*)
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_16cOVState_PROFILE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __16cOVState_PROFILE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_22cOVState_HEAT_PREEVENT);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __22cOVState_HEAT_PREEVENTP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_27cOVState_FREESTYLE_PREEVENT);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __27cOVState_FREESTYLE_PREEVENTP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_23cOVState_MULTI_PREEVENT);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __23cOVState_MULTI_PREEVENTP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_27cOVState_CHALLENGE_PREEVENT);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __27cOVState_CHALLENGE_PREEVENTP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_19cOVState_SAVEREPLAY);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __19cOVState_SAVEREPLAY);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_20cOVState_SAVEOPTIONS);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __20cOVState_SAVEOPTIONS);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __19cOVStateRewardsList);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __19cOVStateRewardsListP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_19cOVStateRewardsList);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_16cOVState_REWARDS);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __16cOVState_REWARDSP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_17cOVState_AUTOSAVE);

void cOVState_AUTOSAVE::onWidgetEvent(cUIThing*, unsigned int)
{
}

void cOVState_AUTOSAVE::hideActionButtons(bool)
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_fe", __17cOVState_AUTOSAVE);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __14cOVStateTrophy);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", __14cOVStateTrophyP9cUIEngine12tOVStateEnum);
HEADER_INCLUDE_ASM("fe/all_in_one_fe", _$_14cOVStateTrophy);

//100%
INCLUDE_ASM("fe/all_in_one_fe", centertextf2__5cFontffPCce);
#ifdef SKIP_ASM
// centertextf again; nothing calls this copy.
void cFont::centertextf2(float x, float y, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vcentertextf(x, y, fmt, args);
    va_end(args);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_fe", func_00222428);
#ifdef SKIP_ASM
extern "C" void __sti__all_in_one_fe_cpp(int bInitialise, int priority);

// The unit's entry in the table of static constructors.
extern "C" void func_00222428()
{
    __sti__all_in_one_fe_cpp(1, 0xFFFF);
}
#endif
