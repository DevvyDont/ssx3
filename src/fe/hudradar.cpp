#include "common.h"
#include "fe/hudradar.h"
#include "fe/ovstatehud.h"
#include "render/2drender.h"
#include "render/font.h"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
#include "ui/uiengine.h"
#include "ui/uifontinterface.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "be/beintoption.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#include "libc.h"
#include "placementnew.h"
#include "pc_hook.h"

#ifdef SKIP_ASM
static const float kWindowLength = 10000.0f;            // how much of the course the tracker shows
static const float kTextScale = 0.6667f;
static const float kMaxLateral = 2000.0f;
static const float kPixelsPerLateral = 0.0050000004f;   // (one bit above 0.005)
static const float kMaxLateralStep = 46.2963f;          // the most a rider's icon and distance move in a tick
static const float kMaxDistanceStep = 138.8889f;
static const float kBarHalfWidth = 5.499532f;

// What is drawn over what.
static const eGMDrawLayer kLayer_Bar = GM_DRAWLAYER_OVERLAY0;
static const eGMDrawLayer kLayer_Done = (eGMDrawLayer)10;       // and the arrows
static const eGMDrawLayer kLayer_Text = (eGMDrawLayer)10;
static const eGMDrawLayer kLayer_Marker = (eGMDrawLayer)11;
static const eGMDrawLayer kLayer_Viewer = (eGMDrawLayer)12;
static const eGMDrawLayer kLayer_Human = (eGMDrawLayer)13;
static const eGMDrawLayer kLayer_Computer = (eGMDrawLayer)14;

enum { kRule_NoCheckpoints = 9 };       // tBEMyRules::NoCheckPoints' bit
#endif

//100%
INCLUDE_ASM("fe/hudradar", __9cHUDRadar);
#ifdef SKIP_ASM
cHUDRadar::cHUDRadar()
{
    tRect screen;
    screen.X = 0.0f;
    screen.Y = 0.0f;
    screen.W = 640.0f;
    screen.H = 480.0f;
    calcLayout(&screen, &screen);
    instanceCount++;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", _$_9cHUDRadar);
#ifdef SKIP_ASM
// The last one lets the next look its pictures up again: they go with the UI file.
cHUDRadar::~cHUDRadar()
{
    if (--instanceCount == 0) {
        texturesLoadedFlag = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", init__9cHUDRadarP5tRectT1);
#ifdef SKIP_ASM
// Looks up the pictures and the font once, then lays the tracker out in pArea.
void cHUDRadar::init(tRect* pScreen, tRect* pArea)
{
    if (texturesLoadedFlag == 0) {
        cUIEngine* engine = SSXApp->getGame()->getUI();
        for (int i = 0; i < kNumIcons; i++) {
            IconTable[i].mpTexture = engine->getElement(IconTable[i].mHashName);
        }
        Font = engine->getFontInterface()->getFontByHashName(GetHashValue32("fefont"));
        texturesLoadedFlag = 1;
    }
    calcLayout(pScreen, pArea);
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", calcLayout__9cHUDRadarP5tRectT1);
#ifdef SKIP_ASM
// From the top: a row of arrows, the bar, another row of arrows, the percentage.
void cHUDRadar::calcLayout(tRect*, tRect* pArea)
{
    float textHeight;
    if (texturesLoadedFlag != 0) {
        textHeight = Font->getMaxCharHeight() * kTextScale;
    } else {
        textHeight = 30.0f;
    }
    float arrowHeight = IconTable[kIcon_Arrow].mHeight;
    mTextPosition = t2Vector(pArea->X + pArea->W * 0.5f, (pArea->Y + pArea->H) - textHeight);
    mTop = pArea->Y;
    mBottomArrowY = pArea->Y + pArea->H - textHeight - arrowHeight;
    mCentreX = pArea->X + pArea->W * 0.5f;
    mBarTop = pArea->Y + arrowHeight;
    mBarBottom = mBottomArrowY;
    mPixelsPerUnit = (mBottomArrowY - mTop - arrowHeight) * (1.0f / kWindowLength);
    mArea = *pArea;
    mSplitPixelsPerUnit = mArea.H * (1.0f / kWindowLength);
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", updateRadarRiders);
#ifdef SKIP_ASM
extern "C" void updateRadarRiders()
{
    if (cHUDRadar::mpRadarHeader != 0) {
        cAI* ai = SSXApp->getGame()->getAI();
        for (int i = 0; i < ai->getNumRiders(); i++) {
            updateRadarRider(i);
            cHUDRadar::RiderInfo[i].mReset = 0;
        }
        cHUDRadar::ridersResetFlag = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", renderTracker__9cHUDRadarP6cRider);
#ifdef SKIP_ASM
// (EA's static locals of the function below: the percentage's colours and its shadow's offset.)
extern int cHUDRadar_renderTracker_textColourInitFlag;
extern int cHUDRadar_renderTracker_shadowColourInitFlag;
extern int cHUDRadar_renderTracker_shadowOffsetInitFlag __asm__("D_004A4EC8");
extern tARGB cHUDRadar_renderTracker_textColour;
extern tARGB cHUDRadar_renderTracker_shadowColour;
extern t2Vector cHUDRadar_renderTracker_shadowOffset __asm__("D_004A4EC0");

// A corner of a picture, through the local vector `corner`. (A macro: by a function's reference, or as a temporary, g++
// writes the 1 again for each corner, which retail does not.)
#define SET_CORNER(vert, px, py) \
    (corner.x = (px), corner.y = (py), corner.z = 0.0f, corner.w = 1.0f, (vert).p = corner)

static inline float limitStep(float value, float last, float maxStep)
{
    float step = value - last;
    if (step > maxStep)
        value = last + maxStep;
    else if (step < -maxStep)
        value = last - maxStep;
    return value;
}

// One player's tracker: a bar for the stretch of course around the rider, who is in its middle. The riders and the
// markers on that stretch stand on it, the riders to the side they ride on; an arrow above or below stands for each
// one who is not on it. The part of the course that is done is red. (From peak3project's fork.)
void cHUDRadar::renderTracker(cRider* pRider)
{
    if (ridersResetFlag != 0)
        return;
    if (showRadarFlag == 0)
        return;
    if (pRider == 0)
        return;
    sRadarMarker* markers = Markers;
    sRadarHeader* course = mpRadarHeader;
    if (course == 0)
        return;
    int viewer = pRider->getAIIndex();
    cAI* ai = SSXApp->getGame()->getAI();
    float viewerDistance = RiderInfo[viewer].mDistance;
    float viewerLateral = RiderInfo[viewer].mLateralPos;
    int numRiders = ai->getNumRiders();
    for (int i = 0; i < kMaxRiders; i++) {
        if (mLastViewer != viewer)
            RiderInfo[i].mRelLateralValid = 0;
        if (i < numRiders) {
            float lateral = RiderInfo[i].mLateralPos - viewerLateral;
            if (lateral < -kMaxLateral)
                lateral = -kMaxLateral;
            else if (lateral > kMaxLateral)
                lateral = kMaxLateral;
            if (RiderInfo[i].mRelLateralValid != 0)
                lateral = limitStep(lateral, RiderInfo[i].mRelLateralPos, kMaxLateralStep);
            RiderInfo[i].mRelLateralPos = lateral;
            RiderInfo[i].mRelLateralValid = 1;
        }
    }
    tBxVertex verts[4];
    for (int i = 0; i < 4; i++) {
        verts[i].r = 128;
        verts[i].g = 128;
        verts[i].b = 128;
        verts[i].a = 128;
        verts[i].one = 1.0f;
    }
    GrMan->PushView();
    GrMan->PushDrawState();
    GrMan->SetDefaultDrawState();
    GrMan->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_NONE, 20);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    GrMan->SetView1(t4mat_Identity);

    float windowStart = viewerDistance - kWindowLength * 0.5f;
    float windowEnd = windowStart + kWindowLength;
    float done = RiderInfo[viewer].mDistance / course->mCourseLength;
    if (cHUDRadar_renderTracker_textColourInitFlag == 0) {
        new (&cHUDRadar_renderTracker_textColour) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        cHUDRadar_renderTracker_textColourInitFlag = 1;
    }
    if (cHUDRadar_renderTracker_shadowColourInitFlag == 0) {
        new (&cHUDRadar_renderTracker_shadowColour) tARGB(1.0f, 0.0f, 0.0f, 0.0f);
        cHUDRadar_renderTracker_shadowColourInitFlag = 1;
    }
    if (cHUDRadar_renderTracker_shadowOffsetInitFlag == 0) {
        new (&cHUDRadar_renderTracker_shadowOffset) t2Vector(2.0f, 2.0f);
        cHUDRadar_renderTracker_shadowOffsetInitFlag = 1;
    }
    char text[16];
    sprintf(text, "%d%%", (int)(done * 100.0f + 0.5f));
    Font->setColor(cHUDRadar_renderTracker_textColour);
    Font->setScale(kTextScale, kTextScale);
    Font->setShadowColour(cHUDRadar_renderTracker_shadowColour);
    Font->setShadowOffset(cHUDRadar_renderTracker_shadowOffset);
    GrMan->SetDrawLayer(kLayer_Text);
    Font->centertext(mTextPosition[0], mTextPosition[1], text);
    Font->setScale(1.0f, 1.0f);

    tRadarIcon* arrow = &IconTable[kIcon_Arrow];
    cTextureElement* arrowTexture = arrow->mpTexture;
    for (int i = 0; i < numRiders; i++) {
        float distance = RiderInfo[i].mDistance;
        if (windowStart <= distance && distance <= windowEnd)
            continue;
        // The picture points up; for a rider behind it is turned over.
        float vTop = arrowTexture->mBottom;
        float vBottom = arrowTexture->mTop;
        float y = mBottomArrowY;
        float x = mCentreX + -RiderInfo[i].mRelLateralPos * kPixelsPerLateral;
        float halfWidth = arrow->mWidth * 0.5f;
        if (distance > windowEnd) {
            y = mTop;
            vTop = arrowTexture->mTop;
            vBottom = arrowTexture->mBottom;
        }
        verts[0].u = arrowTexture->mLeft;
        verts[0].v = vTop;
        verts[1].u = arrowTexture->mRight;
        verts[1].v = vTop;
        verts[2].u = arrowTexture->mLeft;
        verts[2].v = vBottom;
        verts[3].u = arrowTexture->mRight;
        verts[3].v = vBottom;
        t4Vector corner;
        SET_CORNER(verts[0], x - halfWidth, y);
        SET_CORNER(verts[1], x + halfWidth, y);
        SET_CORNER(verts[2], x - halfWidth, y + arrow->mHeight);
        SET_CORNER(verts[3], x + halfWidth, y + arrow->mHeight);
        GrMan->SetDrawLayer(kLayer_Done);
        GrMan->SetTexture(arrowTexture->mSourceShape, 0);
        GrMan->RenderTriStrip(4, verts, 0);
        PC_HOOK(net_radar, 0, i, viewer, (int*)0, verts); // PC: a human's arrow tinted (pc/net)
    }

    // The bar, shorter when the course begins or ends on it.
    cTextureElement* barTexture = IconTable[kIcon_Bar].mpTexture;
    float barBottom = mBarBottom;
    float barTop = mBarTop;
    if (course->mCourseLength < windowEnd)
        barTop += (windowEnd - course->mCourseLength) * mPixelsPerUnit;
    if (windowStart < 0.0f)
        barBottom += windowStart * mPixelsPerUnit;
    verts[0].u = barTexture->mLeft;
    verts[0].v = barTexture->mTop;
    verts[1].u = barTexture->mRight;
    verts[1].v = barTexture->mTop;
    verts[2].u = barTexture->mLeft;
    verts[2].v = barTexture->mBottom;
    verts[3].u = barTexture->mRight;
    verts[3].v = barTexture->mBottom;
    t4Vector corner;
    SET_CORNER(verts[0], mCentreX - kBarHalfWidth, barBottom);
    SET_CORNER(verts[1], mCentreX + kBarHalfWidth, barBottom);
    SET_CORNER(verts[2], mCentreX - kBarHalfWidth, barTop);
    SET_CORNER(verts[3], mCentreX + kBarHalfWidth, barTop);
    GrMan->SetDrawLayer(kLayer_Bar);
    GrMan->SetTexture(barTexture->mSourceShape, 0);
    GrMan->RenderTriStrip(4, verts, 0);

    float doneTop = barBottom + (barTop - barBottom) * done;
    SET_CORNER(verts[0], mCentreX - kBarHalfWidth * 0.5f, barBottom);
    SET_CORNER(verts[1], mCentreX + kBarHalfWidth * 0.5f, barBottom);
    SET_CORNER(verts[2], mCentreX - kBarHalfWidth * 0.5f, doneTop);
    SET_CORNER(verts[3], mCentreX + kBarHalfWidth * 0.5f, doneTop);
    for (int i = 0; i < 4; i++) {
        verts[i].r = 128;
        verts[i].g = 0;
        verts[i].b = 0;
    }
    GrMan->SetDrawLayer(kLayer_Done);
    GrMan->SetTexture(-1, 0);
    GrMan->RenderTriStrip(4, verts, 0);
    for (int i = 0; i < 4; i++) {
        verts[i].r = 128;
        verts[i].g = 128;
        verts[i].b = 128;
    }

    // An icon that sticks out of the bar is cut off there, so those just outside the window count too.
    float margin = 20.0f / mPixelsPerUnit;
    float iconStart = windowStart - margin;
    float iconEnd = windowEnd + margin;
    for (int i = 0; i < numRiders; i++) {
        float distance = RiderInfo[i].mDistance;
        if (distance < iconStart)
            continue;
        if (distance > iconEnd)
            continue;
        float x = mCentreX;
        float y = mBarBottom - (distance - windowStart) * mPixelsPerUnit;
        int layer = kLayer_Viewer;
        int iconID = kIcon_Viewer;
        if (viewer != i) {
            x -= RiderInfo[i].mRelLateralPos * kPixelsPerLateral;
            cRider* rider = ai->getRider(i);
            if (rider->isHuman()) {
                layer = kLayer_Human;
                iconID = kIcon_Human;
            } else {
                layer = kLayer_Computer;
                iconID = kIcon_Computer;
            }
        }
        PC_HOOK(net_radar, 1, i, viewer, &iconID, (struct tBxVertex*)0); // PC: a human's icon (pc/net/colours.cpp)
        tRadarIcon* icon = &IconTable[iconID];
        cTextureElement* texture = icon->mpTexture;
        float halfHeight = icon->mHeight * 0.5f;
        float top = y - halfHeight;
        float bottom = y + halfHeight;
        if (mBarBottom <= top)
            continue;
        if (bottom <= mBarTop)
            continue;
        float vTop = texture->mTop;
        float vBottom = texture->mBottom;
        if (top < mBarTop) {
            vTop = vBottom + (vTop - vBottom) * (bottom - mBarTop) / (halfHeight * 2.0f);
            top = mBarTop;
        } else if (mBarBottom < bottom) {
            vBottom = vTop + (vBottom - vTop) * (mBarBottom - top) / (halfHeight * 2.0f);
            bottom = mBarBottom;
        }
        verts[0].u = texture->mLeft;
        verts[0].v = vTop;
        verts[1].u = texture->mRight;
        verts[1].v = vTop;
        verts[2].u = texture->mLeft;
        verts[2].v = vBottom;
        verts[3].u = texture->mRight;
        verts[3].v = vBottom;
        float halfWidth = icon->mWidth * 0.5f;
        SET_CORNER(verts[0], x - halfWidth, top);
        SET_CORNER(verts[1], x + halfWidth, top);
        SET_CORNER(verts[2], x - halfWidth, bottom);
        SET_CORNER(verts[3], x + halfWidth, bottom);
        GrMan->SetDrawLayer((eGMDrawLayer)layer);
        GrMan->SetTexture(texture->mSourceShape, 0);
        GrMan->RenderTriStrip(4, verts, 0);
        PC_HOOK(net_radar, 2, i, viewer, (int*)0, verts); // PC: a human's fill (pc/net)
    }

    if (course->mNumMarkers != 0) {
        int bCheckpoints = 1;
        if ((cBERules_mRules.MyRules.Flags >> kRule_NoCheckpoints) & 1) {
            if (SSXApp->getGameManager()->bIsTimedEvent != 0)
                bCheckpoints = 0;
        }
        for (int i = 0; i < course->mNumMarkers; i++) {
            float distance = markers[i].mDistance;
            if (distance < iconStart)
                continue;
            if (distance > iconEnd)
                continue;
            if (markers[i].mType == sRadarMarker::kCheckpoint && !bCheckpoints)
                continue;
            tRadarIcon* icon = &IconTable[markers[i].mType + kIcon_Marker];
            cTextureElement* texture = icon->mpTexture;
            float y = mBarBottom - (distance - windowStart) * mPixelsPerUnit;
            float halfWidth = icon->mWidth * 0.5f;
            float halfHeight = icon->mHeight * 0.5f;
            float top = y - halfHeight;
            float bottom = y + halfHeight;
            if (mBarBottom <= top)
                continue;
            if (bottom <= mBarTop)
                continue;
            float vTop = texture->mTop;
            float vBottom = texture->mBottom;
            if (top < mBarTop) {
                vTop = vBottom + (vTop - vBottom) * (bottom - mBarTop) / icon->mHeight;
                top = mBarTop;
            } else if (mBarBottom < bottom) {
                vBottom = vTop + (vBottom - vTop) * (mBarBottom - top) / icon->mHeight;
                bottom = mBarBottom;
            }
            verts[0].u = texture->mLeft;
            verts[0].v = vTop;
            verts[1].u = texture->mRight;
            verts[1].v = vTop;
            verts[2].u = texture->mLeft;
            verts[2].v = vBottom;
            verts[3].u = texture->mRight;
            verts[3].v = vBottom;
            SET_CORNER(verts[0], mCentreX - halfWidth, top);
            SET_CORNER(verts[1], mCentreX + halfWidth, top);
            SET_CORNER(verts[2], mCentreX - halfWidth, bottom);
            SET_CORNER(verts[3], mCentreX + halfWidth, bottom);
            GrMan->SetDrawLayer(kLayer_Marker);
            GrMan->SetTexture(texture->mSourceShape, 0);
            GrMan->RenderTriStrip(4, verts, 0);
        }
    }
    GrMan->PopDrawState();
    GrMan->PopView();
    mLastViewer = viewer;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", renderSplitTracker__9cHUDRadarP6cRideri);
#ifdef SKIP_ASM
// Split screen's: a thin line down the panel's inner edge, the riders and the markers beside it. They fade out towards
// its ends. bRight: the right panel's, whose line is on its left. (From peak3project's fork.)
void cHUDRadar::renderSplitTracker(cRider* pRider, int bRight)
{
    if (ridersResetFlag != 0)
        return;
    if (showRadarFlag == 0)
        return;
    if (pRider == 0)
        return;
    sRadarMarker* markers = Markers;
    sRadarHeader* course = mpRadarHeader;
    if (course == 0)
        return;
    int viewer = pRider->getAIIndex();
    cAI* ai = SSXApp->getGame()->getAI();
    float viewerDistance = RiderInfo[viewer].mDistance;
    float viewerLateral = RiderInfo[viewer].mLateralPos;
    int numRiders = ai->getNumRiders();
    for (int i = 0; i < kMaxRiders; i++) {
        if (mLastViewer != viewer)
            RiderInfo[i].mRelLateralValid = 0;
        if (i < numRiders) {
            float lateral = RiderInfo[i].mLateralPos - viewerLateral;
            if (lateral < -kMaxLateral)
                lateral = -kMaxLateral;
            else if (lateral > kMaxLateral)
                lateral = kMaxLateral;
            if (RiderInfo[i].mRelLateralValid != 0)
                lateral = limitStep(lateral, RiderInfo[i].mRelLateralPos, kMaxLateralStep);
            RiderInfo[i].mRelLateralPos = lateral;
            RiderInfo[i].mRelLateralValid = 1;
        }
    }
    tBxVertex verts[4];
    for (int i = 0; i < 4; i++) {
        verts[i].r = 128;
        verts[i].g = 128;
        verts[i].b = 128;
        verts[i].a = 128;
        verts[i].one = 1.0f;
    }
    float x = mArea.X;
    if (bRight == 0)
        x += mArea.W;
    GrMan->PushView();
    GrMan->PushDrawState();
    GrMan->SetDefaultDrawState();
    GrMan->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_NONE, 20);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    GrMan->SetView1(t4mat_Identity);

    cTextureElement* barTexture = IconTable[kIcon_Bar].mpTexture;
    float barTop = mArea.Y;
    float barBottom = barTop + mArea.H;
    float windowStart = viewerDistance - kWindowLength * 0.5f;
    float windowEnd = windowStart + kWindowLength;
    t4Vector corner;
    verts[0].u = barTexture->mLeft;
    verts[0].v = barTexture->mTop;
    verts[1].u = barTexture->mRight;
    verts[1].v = barTexture->mTop;
    verts[2].u = barTexture->mLeft;
    verts[2].v = barTexture->mBottom;
    verts[3].u = barTexture->mRight;
    verts[3].v = barTexture->mBottom;
    SET_CORNER(verts[0], x - kBarHalfWidth * 0.5f, barBottom);
    SET_CORNER(verts[1], x + kBarHalfWidth * 0.5f, barBottom);
    SET_CORNER(verts[2], x - kBarHalfWidth * 0.5f, barTop);
    SET_CORNER(verts[3], x + kBarHalfWidth * 0.5f, barTop);
    GrMan->SetDrawLayer(kLayer_Bar);
    GrMan->SetTexture(barTexture->mSourceShape, 0);
    GrMan->RenderTriStrip(4, verts, 0);

    float topFade = barTop + 60.0f;
    float bottomFade = barBottom - 60.0f;
    for (int i = 0; i < numRiders; i++) {
        float distance = RiderInfo[i].mDistance;
        if (distance < windowStart)
            continue;
        if (distance > windowEnd)
            continue;
        int layer = kLayer_Viewer;
        int iconID = kIcon_SplitViewer;
        float y = barBottom - (distance - windowStart) * mSplitPixelsPerUnit;
        if (viewer != i) {
            cRider* rider = ai->getRider(i);
            if (rider->isHuman()) {
                layer = kLayer_Human;
                iconID = kIcon_SplitHuman;
            } else {
                layer = kLayer_Computer;
                iconID = kIcon_SplitComputer;
            }
        }
        tRadarIcon* icon = &IconTable[iconID];
        cTextureElement* texture = icon->mpTexture;
        float top = y - icon->mHeight * 0.5f;
        float bottom = y + icon->mHeight * 0.5f;
        if (top <= barTop)
            continue;
        if (barBottom <= bottom)
            continue;
        float fade = 1.0f;
        if (top < topFade)
            fade = 1.0f - (topFade - top) * (1.0f / 60.0f);
        else if (bottom > bottomFade)
            fade = 1.0f - (bottom - bottomFade) * (1.0f / 60.0f);
        if (fade < 0.0f)
            fade = 0.0f;
        // The pictures point to the line from its right side.
        float uLeft = texture->mLeft;
        float uRight = texture->mRight;
        if (bRight == 0) {
            uLeft = texture->mRight;
            uRight = texture->mLeft;
        }
        int alpha = (int)(fade * 128.0f);
        for (int k = 0; k < 4; k++)
            verts[k].a = alpha;
        verts[0].u = uLeft;
        verts[0].v = texture->mTop;
        verts[1].u = uRight;
        verts[1].v = texture->mTop;
        verts[2].u = uLeft;
        verts[2].v = texture->mBottom;
        verts[3].u = uRight;
        verts[3].v = texture->mBottom;
        if (bRight != 0) {
            SET_CORNER(verts[0], x, top);
            SET_CORNER(verts[1], x + icon->mWidth, top);
            SET_CORNER(verts[2], x, bottom);
            SET_CORNER(verts[3], x + icon->mWidth, bottom);
        } else {
            SET_CORNER(verts[0], x - icon->mWidth, top);
            SET_CORNER(verts[1], x, top);
            SET_CORNER(verts[2], x - icon->mWidth, bottom);
            SET_CORNER(verts[3], x, bottom);
        }
        GrMan->SetDrawLayer((eGMDrawLayer)layer);
        GrMan->SetTexture(texture->mSourceShape, 0);
        GrMan->RenderTriStrip(4, verts, 0);
    }

    for (int i = 0; i < 4; i++)
        verts[i].a = 128;
    if (course->mNumMarkers != 0) {
        int bCheckpoints = 1;
        if ((cBERules_mRules.MyRules.Flags >> kRule_NoCheckpoints) & 1) {
            if (SSXApp->getGameManager()->bIsTimedEvent != 0)
                bCheckpoints = 0;
        }
        for (int i = 0; i < course->mNumMarkers; i++) {
            float distance = markers[i].mDistance;
            if (distance < windowStart)
                continue;
            if (distance > windowEnd)
                continue;
            if (markers[i].mType == sRadarMarker::kCheckpoint && !bCheckpoints)
                continue;
            // Half a picture: the other half would be beyond the line.
            tRadarIcon* icon = &IconTable[markers[i].mType + kIcon_Marker];
            cTextureElement* texture = icon->mpTexture;
            float halfWidth = icon->mWidth * 0.5f;
            float halfHeight = icon->mHeight * 0.5f;
            float y = barBottom - (distance - windowStart) * mSplitPixelsPerUnit;
            float top = y - halfHeight;
            float bottom = y + halfHeight;
            if (top <= barTop)
                continue;
            if (barBottom <= bottom)
                continue;
            float fade = 1.0f;
            if (top < topFade)
                fade = 1.0f - (topFade - top) * (1.0f / 60.0f);
            else if (bottom > bottomFade)
                fade = 1.0f - (bottom - bottomFade) * (1.0f / 60.0f);
            if (fade < 0.0f)
                fade = 0.0f;
            float uLeft = texture->mLeft;
            float uRight = texture->mRight;
            if (bRight != 0)
                uLeft = (uLeft + uRight) * 0.5f;
            else
                uRight = (uLeft + uRight) * 0.5f;
            verts[0].u = uLeft;
            verts[0].v = texture->mTop;
            verts[1].u = uRight;
            verts[1].v = texture->mTop;
            verts[2].u = uLeft;
            verts[2].v = texture->mBottom;
            verts[3].u = uRight;
            verts[3].v = texture->mBottom;
            int alpha = (int)(fade * 128.0f);
            for (int k = 0; k < 4; k++)
                verts[k].a = alpha;
            if (bRight != 0) {
                SET_CORNER(verts[0], x, top);
                SET_CORNER(verts[1], x + halfWidth, top);
                SET_CORNER(verts[2], x, bottom);
                SET_CORNER(verts[3], x + halfWidth, bottom);
            } else {
                SET_CORNER(verts[0], x - halfWidth, top);
                SET_CORNER(verts[1], x, top);
                SET_CORNER(verts[2], x - halfWidth, bottom);
                SET_CORNER(verts[3], x, bottom);
            }
            GrMan->SetDrawLayer(kLayer_Marker);
            GrMan->SetTexture(texture->mSourceShape, 0);
            GrMan->RenderTriStrip(4, verts, 0);
        }
    }
    GrMan->PopDrawState();
    GrMan->PopView();
    mLastViewer = viewer;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", setRadarRiderResetFlag);
#ifdef SKIP_ASM
// The rider was put somewhere else: the next update takes the new place at once.
extern "C" void setRadarRiderResetFlag(int riderIndex)
{
    cHUDRadar::RiderInfo[riderIndex].mReset = 1;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", setRadarCourseData);
#ifdef SKIP_ASM
extern "C" void setRadarCourseData(sRadarHeader* pRadarHeader)
{
    sRadarPathNode* pathNodes = pRadarHeader->getPathNodes();
    sRadarMarker* markers = pRadarHeader->getMarkers();
    cHUDRadar::mpRadarHeader = pRadarHeader;
    cHUDRadar::PathNodes = pathNodes;
    cHUDRadar::Markers = markers;
    resetRadarRiders();
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", clearRadarCourseData);
#ifdef SKIP_ASM
extern "C" void clearRadarCourseData()
{
    cHUDRadar::mpRadarHeader = 0;
    cHUDRadar::PathNodes = 0;
    cHUDRadar::Markers = 0;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", updateRadarRider);
#ifdef SKIP_ASM
// How far the rider is, on which piece of the course and how far to the side. The distance changes by so much at most:
// it jumps where the way to the finish does.
extern "C" void updateRadarRider(int riderIndex)
{
    sRadarHeader* course = cHUDRadar::mpRadarHeader;
    sRadarPathNode* pathNodes = cHUDRadar::PathNodes;
    if (course == 0)
        return;
    cAI* ai = SSXApp->getGame()->getAI();
    if (riderIndex >= ai->getNumRiders())
        return;
    float distance = course->mCourseLength - ai->getRider(riderIndex)->getDistanceLeft();
    if (cHUDRadar::RiderInfo[riderIndex].mReset == 0) {
        float maxStep = kMaxDistanceStep;
        distance = limitStep(distance, cHUDRadar::RiderInfo[riderIndex].mDistance, maxStep);
    }
    if (distance <= 0.0f) {
        cHUDRadar::RiderInfo[riderIndex].mPathNode = 0;
        cHUDRadar::RiderInfo[riderIndex].mDistance = 0.0f;
        cHUDRadar::RiderInfo[riderIndex].mLateralPos = getRadarRiderLateralPos(riderIndex);
    } else {
        int last = course->numRadarPathNodes - 1;
        if (pathNodes[last].mDistance <= distance) {
            cHUDRadar::RiderInfo[riderIndex].mPathNode = last;
            cHUDRadar::RiderInfo[riderIndex].mDistance = course->mCourseLength;
            cHUDRadar::RiderInfo[riderIndex].mLateralPos = getRadarRiderLateralPos(riderIndex);
        } else {
            int node = cHUDRadar::RiderInfo[riderIndex].mPathNode;
            while (pathNodes[node].mDistance <= distance)
                node++;
            while (distance < pathNodes[node].mDistance)
                node--;
            cHUDRadar::RiderInfo[riderIndex].mPathNode = node;
            cHUDRadar::RiderInfo[riderIndex].mDistance = distance;
            cHUDRadar::RiderInfo[riderIndex].mLateralPos = getRadarRiderLateralPos(riderIndex);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", getRadarRiderLateralPos);
#ifdef SKIP_ASM
// The rider's place across the course: from its piece's origin along its axis.
extern "C" float getRadarRiderLateralPos(int riderIndex)
{
    sRadarPathNode* pathNodes = cHUDRadar::PathNodes;
    t4Vector position = *SSXApp->getGame()->getAI()->getRider(riderIndex)->getPosition();
    float offsetY = pathNodes[cHUDRadar::RiderInfo[riderIndex].mPathNode].getOffsetY(position);
    float offsetX = pathNodes[cHUDRadar::RiderInfo[riderIndex].mPathNode].getOffsetX(position);
    float lateral = offsetY * pathNodes[cHUDRadar::RiderInfo[riderIndex].mPathNode].getAxisY()
                    + offsetX * pathNodes[cHUDRadar::RiderInfo[riderIndex].mPathNode].getAxisX();
    if (cHUDRadar::RiderInfo[riderIndex].mReset) {
        cHUDRadar::RiderInfo[riderIndex].mRelLateralValid = 0;
    }
    return lateral;
}
#endif

//100%
INCLUDE_ASM("fe/hudradar", resetRadarRiders);
#ifdef SKIP_ASM
extern "C" void resetRadarRiders()
{
    for (int i = 0; i < cHUDRadar::kMaxRiders; i++) {
        cHUDRadar::RiderInfo[i].Reset();
    }
    cHUDRadar::ridersResetFlag = 1;
}
#endif
