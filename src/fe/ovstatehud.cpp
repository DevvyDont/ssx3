#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "vu0.h"
#include "be/beinterface.h"
#include "render/font.h"
#include "render/2drender.h"
#include "bx/math3d.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "fe/textpictline.h"
#include "fe/ovstatehud.h"
#include "ui/uithing.h"
#include "be/beintnewrace.h"
#include "fe/festatelodge.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/graphicsman.h"
#include "util/locale.h"
#include "ui/uifontinterface.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "ealib/ustr.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/ridermetrix.h"
#include "ai/hudfx.h"
#include "be/begamemode.h"
#include "be/beintnetwork.h"
#include "be/beintoption.h"
#include "main/gamemode.h"
#include "main/gameviewman.h"
#include "main/pausestate.h"
#include "pc_hook.h"
#include "scripter/ssxscriptengine.h"
#include "wscript/wscriptman.h"
#include "be/beintscore.h"
#include "util/string16.h"

static inline cAI* AI() { return SSXApp->getGame()->getAI(); }

//100%
INCLUDE_ASM("fe/ovstatehud", onCreateScreen__19cOVStateHiScoreList);
#ifdef SKIP_ASM
/** Opens the high scores after an event. The help lines that belong to a new record go when there is none. */
void cOVStateHiScoreList::onCreateScreen()
{
    mpScreen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("hiscorelist"), 0);
    if (mpScreen != 0)
        mpScreen->playFrame(0, 0);
    cOVState::onCreateScreen();
    cBE::getBE()->getInterface(kInt_Newrace);
    switch (cBENewRaceInterface_newRace.cGameMode) {
    case kGAMEMODE_RACE:
    case kGAMEMODE_TIMECHALLENGE:
        showObjSafe("helptext02");
        break;
    case kGAMEMODE_SLOPESTYLE:
    case kGAMEMODE_BIGAIR:
    case kGAMEMODE_HALFPIPE:
    case kGAMEMODE_FREERIDE:
    case kGAMEMODE_PNTSCHALLENGE:
    default:
        hideObjSafe("helptext01");
        break;
    }
    cBEScoreInterface* pScoreInt = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    if (!pScoreInt->isNewTrackHighScore()) {
        hideObjSafe("helptxt01");
        hideObjSafe("helptxt02");
    }
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", onWidgetEvent__19cOVStateHiScoreListP8cUIThingUi);
#ifdef SKIP_ASM
/** Cross on the item with choice 1 goes on to the state the engine's custom interface names. */
void cOVStateHiScoreList::onWidgetEvent(cUIThing* item, unsigned int Event)
{
    if (item != 0 && Event == kONNEXT) {
        cUIState* pNextState = 0;
        if (item->mMiscData == 1)
            pNextState = mpEngine->mpCustom->getNextState(this, 1);
        // (Retail pushes for the other items too: no state at all, which the stack does not check.)
        mpEngine->mStateStack.push(pNextState);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", getColour__C7tHUDDefR5tARGB);
#ifdef SKIP_ASM
void tHUDDef::getColour(tARGB& clr) const
{
    clr.A = a;
    clr.R = r;
    clr.G = g;
    clr.B = b;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", getColour__C7tHUDDefR8t4Vector);
#ifdef SKIP_ASM
void tHUDDef::getColour(t4Vector& clr) const
{
    clr.w = a;
    clr.x = r;
    clr.y = g;
    clr.z = b;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", getPos__C7tHUDDefR8t2Vector);
#ifdef SKIP_ASM
void tHUDDef::getPos(t2Vector& pos) const
{
    pos.x = px;
    pos.y = py;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", getSize__C7tHUDDefR8t2VectorP15cTextureElement);
#ifdef SKIP_ASM
/** The element's width and height; what the layout leaves out (-1) is the texture's, or 0 without one. */
void tHUDDef::getSize(t2Vector& size, cTextureElement* pTexture) const
{
    float width = sx;
    if (width >= 0.0f) {
        size.x = width;
    } else {
        size.x = 0.0f;
        if (pTexture != 0)
            size.x = pTexture->mWidth;
    }
    float height = sy;
    if (height >= 0.0f) {
        size.y = height;
    } else {
        size.y = 0.0f;
        if (pTexture != 0)
            size.y = pTexture->mHeight;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", getScale__C7tHUDDefR8t2Vector);
#ifdef SKIP_ASM
void tHUDDef::getScale(t2Vector& scale) const
{
    scale.x = xx;
    scale.y = xy;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", splitTextPictLine);
#ifdef SKIP_ASM
/**
 * Lays out a line of text with pictures in it: "@name" stands for a button's picture, up to the next space.
 *
 * The line's elements take turns, text then picture; a text may be empty. Nothing stops a line with more than six
 * elements or a name that gTextPictDB does not have.
 */
extern "C" void splitTextPictLine(tTextPictLine* pTextPictLine)
{
    int numElemSpec = 0;
    cFont* pFont = pTextPictLine->pFont;
    tTextPictElemSpec* pElemSpecs = pTextPictLine->elems;
    tRect extent;
    char graphicElemName[32];
    pFont->setScale(pTextPictLine->fontScaleBase);
    pTextPictLine->elems[0].width = 0;
    float maxHeight = pTextPictLine->elems[0].width;
    pTextPictLine->numElems = 0;
    pTextPictLine->elems[0].pText = pTextPictLine->text;
    unsigned short* pCurrChar = pTextPictLine->elems[0].pText;
    float width = maxHeight;
    while (*pCurrChar != 0) {
        if (*pCurrChar == '@') {
            *pCurrChar = 0;
            pCurrChar++;
            if (*pElemSpecs[numElemSpec].pText != 0) {
                float textWidth = pFont->textExtent(pElemSpecs[numElemSpec].pText, &extent, true);
                width += textWidth;
                pElemSpecs[numElemSpec].width = textWidth;
            }
            numElemSpec++;
            char* pNameChar = graphicElemName;
            do {
                if (*pCurrChar == ' ' || *pCurrChar == 0)
                    break;
                *pNameChar = *pCurrChar;
                pCurrChar++;
                pNameChar++;
            } while (true);
            *pNameChar = 0;
            int ident = GetHashValue32(graphicElemName);
            tHUDPictureDB* pPictureElem = 0;
            for (tHUDPictureDB* pCurrPict = gTextPictDB; (int)pCurrPict->ident != 0; pCurrPict++) {
                if ((int)pCurrPict->ident == ident) {
                    pPictureElem = pCurrPict;
                    break;
                }
            }
            pElemSpecs[numElemSpec].pPicture = pPictureElem;
            float pictureWidth = pPictureElem->size.x;
            pElemSpecs[numElemSpec].width = pictureWidth;
            width += pictureWidth;
            numElemSpec++;
            if (maxHeight < pPictureElem->size.y)
                maxHeight = pPictureElem->size.y;
            pElemSpecs[numElemSpec].pText = pCurrChar;
            pElemSpecs[numElemSpec].width = 0;
            if (*pCurrChar != 0)
                pCurrChar++;
        } else {
            pCurrChar++;
        }
    }
    if (*pElemSpecs[numElemSpec].pText != 0) {
        float textWidth = pFont->textExtent(pElemSpecs[numElemSpec].pText, &extent, false);
        width += textWidth;
        pElemSpecs[numElemSpec].width = textWidth;
        numElemSpec++;
    }
    pTextPictLine->numElems = numElemSpec;
    float textHeight = pFont->getMaxCharHeight() * pTextPictLine->fontScaleBase.y;
    pTextPictLine->width = width;
    float height = MaxOf(textHeight, maxHeight);
    pTextPictLine->height = height;
    pTextPictLine->fontOffsetY = (height - textHeight) * 0.5f;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", makeTextPictLineAscii);
#ifdef SKIP_ASM
/** Makes a line of @p pText, whose "@name"s are pictures. */
extern "C" void makeTextPictLineAscii(tTextPictLine* pTextPictLine, const char* pText, cFont* pFont,
                                      const t2Vector& scaleBase)
{
    strcpy3(pTextPictLine->text, pText);
    pTextPictLine->pFont = pFont;
    pTextPictLine->fontScaleBase = scaleBase;
    splitTextPictLine(pTextPictLine);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", makeTextPictLine);
#ifdef SKIP_ASM
extern "C" void makeTextPictLine(tTextPictLine* pTextPictLine, const unsigned short* pText, cFont* pFont,
                                 const t2Vector& scaleBase)
{
    strcpy1(pTextPictLine->text, pText);
    pTextPictLine->pFont = pFont;
    pTextPictLine->fontScaleBase = scaleBase;
    splitTextPictLine(pTextPictLine);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", drawTextPictLine);
#ifdef SKIP_ASM
// A quad's four corners on the screen.
static inline void setCorners(tBxVertex* verts, float x0, float y0, float x1, float y1)
{
    verts[0].p = t4Vector(x0, y0, 0.0f, 1.0f);
    verts[1].p = t4Vector(x1, y0, 0.0f, 1.0f);
    verts[2].p = t4Vector(x0, y1, 0.0f, 1.0f);
    verts[3].p = t4Vector(x1, y1, 0.0f, 1.0f);
}

/**
 * Draws a line that splitTextPictLine has laid out. The pivots say where @p pos is in it: 0 the middle, above 0 the
 * right or the bottom edge, below 0 the left or the top one.
 */
extern "C" void drawTextPictLine(tTextPictLine* pTextPictLine, t2Vector pos, const t2Vector& scale, const tARGB& colour,
                                 int pivotX, int pivotY)
{
    if (pTextPictLine->numElems == 0)
        return;
    float alpha = colour.A;
    tARGB oldShadowColour = pTextPictLine->pFont->ShadowColor;
    tARGB shadowColour = oldShadowColour;
    t2Vector fontScale(pTextPictLine->fontScaleBase.x * scale.X(), pTextPictLine->fontScaleBase.y * scale.Y());
    shadowColour.A *= alpha;
    pTextPictLine->pFont->setScale(fontScale);
    pTextPictLine->pFont->setColor(colour);
    pTextPictLine->pFont->setShadowColour(shadowColour);
    if (pivotX == 0)
        pos.x -= pTextPictLine->width * scale.X() * 0.5f;
    else if (pivotX > 0)
        pos.x -= pTextPictLine->width * scale.X();
    if (pivotY == 0)
        pos.y -= pTextPictLine->height * scale.Y() * 0.5f;
    else if (pivotY > 0)
        pos.y -= pTextPictLine->height * scale.Y();
    float fontOffsetY = pTextPictLine->fontOffsetY * scale.y;
    float centreY = pos.y + pTextPictLine->height * scale.Y() * 0.5f;
    tBxVertex verts[4];
    for (int i = 0; i < 4; i++) {
        verts[i].a = (int)(colour.A * 128.0f);
        verts[i].r = (int)(colour.R * 128.0f);
        verts[i].g = (int)(colour.G * 128.0f);
        verts[i].b = (int)(colour.B * 128.0f);
        verts[i].one = 1.0f;
    }
    tTextPictElemSpec* pCurrElem = pTextPictLine->elems;
    for (int i = 0; i < pTextPictLine->numElems; i++, pCurrElem++) {
        if (!(i & 1)) {
            unsigned short* pText = pCurrElem->pText;
            if (*pText != 0) {
                pTextPictLine->pFont->text1(pos.x, pos.y + fontOffsetY, pText);
                pos.x += pCurrElem->width * scale.X();
            }
        } else {
            tHUDPictureDB* pCurrPict = pCurrElem->pPicture;
            t2Vector size(pCurrPict->size.x * scale.x, pCurrPict->size.y * scale.y);
            float x0 = pos.x;
            float x1 = x0 + size.x;
            float y0 = centreY - size.y * 0.5f;
            float y1 = y0 + size.y;
            verts[0].u = pCurrPict->uv0.x;
            verts[0].v = pCurrPict->uv0.y;
            verts[1].u = pCurrPict->uv1.x;
            verts[1].v = pCurrPict->uv0.y;
            verts[2].u = pCurrPict->uv0.x;
            verts[2].v = pCurrPict->uv1.y;
            verts[3].u = pCurrPict->uv1.x;
            verts[3].v = pCurrPict->uv1.y;
            setCorners(verts, x0, y0, x1, y1);
            GrMan->SetTexture(pCurrPict->texID, 0);
            GrMan->RenderTriStrip(4, verts, 0);
            pos.x += size.x;
        }
    }
    pTextPictLine->pFont->setShadowColour(oldShadowColour);
    pTextPictLine->pFont->setScale(t2Vector(1.0f, 1.0f));
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", __13cOVStateHUD1PP9cUIEnginei);
#ifdef SKIP_ASM
cOVStateHUD1P::cOVStateHUD1P(cUIEngine* engine, int) : cUIState(engine), mbHideHUD(0), mHideHUDOV(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", onCreateScreen__13cOVStateHUD1P);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Fits a bar of texture pieces, 23 pixels each on a base of 54, to a height.
static inline void setupBar(tBarConfig* pBar, const float& height)
{
    float middle = height - 54.0f;
    if (middle > 23.0f) {
        pBar->numMidSegments = (int)(middle * (1.0f / 23.0f));
        if ((pBar->numMidSegments + 0.5f) * 23.0f < middle)
            pBar->numMidSegments++;
    } else {
        pBar->numMidSegments = 1;
    }
    pBar->partScale = height / (pBar->numMidSegments * 23.0f + 54.0f);
}

// The same for the wipeout meter, on its side: two ends of 9 with a middle that stretches, or without one.
static inline void setupWipeoutMeter(tBarConfig& bar, t2Vector& size)
{
    bar.numMidSegments = 1;
    bar.partScale = 1.0f;
    size.x -= 23.0f;
    if (size.x - 18.0f < 0.0f) {
        bar.numMidSegments = 0;
        bar.partScale = size.x * (1.0f / 18.0f);
    }
}

/** Looks up the textures and the fonts, clears the state, gives each player here a panel and makes the help lines. */
void cOVStateHUD1P::onCreateScreen()
{
    mHashName = GetHashValue32("hud");
    for (tHUDPictureDB* pCurrPict = gTextPictDB; pCurrPict->ident != 0; pCurrPict++) {
        cTextureElement* pCurrTexElem = getEngine()->getElement(pCurrPict->texHashID);
        pCurrPict->texID = pCurrTexElem->mSourceShape;
        pCurrPict->uv0 = t2Vector(pCurrTexElem->mLeft, pCurrTexElem->mTop);
        pCurrPict->uv1 = t2Vector(pCurrTexElem->mRight, pCurrTexElem->mBottom);
    }
    mEventStateHFX = kHUD_Num;
    mLastSongNameHashId = kNoSong;
    mTimeAlertAnimFrame = -1.0f;
    mEventStateFrame = -1.0f;
    mEventStateData = 0;
    mBigRadioAnimFrame = -1.0f;
    mBigRadioBkgdAnimFrame = 0.0f;
    mBigRadioTextAnimFrame = 0.0f;
    mBigRadioTextLinesNum = 0;
    mBigRadioTextLineSongIndexMax = 0;
    mMessageFrame = 0.0f;
    mNISSkipMessageFrame = -1.0f;
    mRenderFlags = 0;
    for (int i = 0; i < 2; i++) {
        mRiderInfo[i].currRank = -1;
        mRiderInfo[i].rider = -1;
        mRiderInfo[i].playerID = -1;
        mRiderInfo[i].rankAnimFrame = 1.0f;
        mRiderInfo[i].rankGlowFrame = -1.0f;
        mRiderInfo[i].uberGlowColour = tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        mRiderInfo[i].uberGlowFrame = -1.0f;
        mRiderInfo[i].uberSpinFrame = 0.5f;
        mRiderInfo[i].lastPotentialTrickLevel = -1;
        mRiderInfo[i].potentialTrickLevelChangeAnimFrame = -1.0f;
        mRiderInfo[i].beatPointChallenge = 0;
        mRiderInfo[i].pointChallengeSuccessAnimFrame = -1.0f;
        mRiderInfo[i].renderFilterMask = 0;
        mRiderInfo[i].renderAddMask = 0;
        mRiderInfo[i].renderCenterAreaDisplay = 0;
        mRiderInfo[i].pointOffset = 0;
    }
    mbFlashIcon = 0;
    mFlashIconPhase = 0.0f;
    mFlashIconTime = 0.0f;
    for (int i = 0; i < 3; i++)
        mSlopeStylePlaceInfo[i].aiIndex = -1;

    signed char numPanels = 0;
    for (int i = 0; i < AI()->getNumPlayers(); i++) {
        cPlayer* pPlayer = AI()->getPlayer(i);
        if (pPlayer->isLocal()) {
            mRiderInfo[numPanels].playerID = i;
            mRiderInfo[numPanels].rider = pPlayer->getAIIndex();
            numPanels++;
        }
    }
    tRect screen;
    screen.X = 0.0f;
    screen.Y = 0.0f;
    screen.W = 640.0f;
    screen.H = 480.0f;
    if (numPanels == 1) {
        t2Vector pos;
        t2Vector size;
        t2Vector scale;
        gHUD1P[kHUD_Radar].getPos(pos);
        gHUD1P[kHUD_Radar].getSize(size, 0);
        gHUD1P[kHUD_Radar].getScale(scale);
        size.x *= scale.x;
        size.y *= scale.y;
        t2Vector outPos(1.0f, 1.0f);
        scale = outPos;
        calcElemPos(outPos, pos, size, scale, gHUD1P[kHUD_Radar].pivotX, gHUD1P[kHUD_Radar].pivotY, 0);
        tRect area;
        area.X = outPos.x;
        area.Y = outPos.y;
        area.W = size.x;
        area.H = size.y;
        mRiderInfo[0].radar.init(&screen, &area);
        mRiderInfo[1].radar.init(&screen, &area);
    } else {
        t2Vector pos;
        t2Vector size;
        t2Vector scale;
        gHUD2P[kHUD_Radar].getPos(pos);
        gHUD2P[kHUD_Radar].getSize(size, 0);
        gHUD2P[kHUD_Radar].getScale(scale);
        size.x *= scale.x;
        size.y *= scale.y;
        t2Vector outPos(1.0f, 1.0f);
        scale = outPos;
        calcElemPos(outPos, pos, size, scale, gHUD2P[kHUD_Radar].pivotX, gHUD2P[kHUD_Radar].pivotY, 0);
        tRect area;
        area.X = outPos.x;
        area.Y = outPos.y;
        area.W = size.x;
        area.H = size.y;
        mRiderInfo[0].radar.init(&screen, &area);
        calcElemPos(outPos, pos, size, scale, gHUD2P[kHUD_Radar].pivotX, gHUD2P[kHUD_Radar].pivotY, 1);
        tRect mirrored;
        mirrored.X = outPos.x;
        mirrored.Y = outPos.y;
        mirrored.W = size.x;
        mirrored.H = size.y;
        mRiderInfo[1].radar.init(&screen, &mirrored);
    }
    cBE::getBE()->getInterface(kInt_Option);

    mpFEFont = getEngine()->getFontInterface()->getFontByHashName(GetHashValue32("fefont"));
    mpHUDFont = getEngine()->getFontInterface()->getFontByHashName(GetHashValue32("hudfont"));
    mpCountdownElements[3] = getEngine()->getElement(GetHashValue32("nm3w"));
    mpCountdownElements[2] = getEngine()->getElement(GetHashValue32("nm2w"));
    mpCountdownElements[1] = getEngine()->getElement(GetHashValue32("nm1w"));
    mpCountdownElements[0] = getEngine()->getElement(GetHashValue32("go"));
    mpSwitchElem = getEngine()->getElement(GetHashValue32("switch"));
    for (int i = 0; i < 26; i++)
        mpGenTexElem[i] = getEngine()->getElement(kGenTexElemID[i]);
    mGlow.mSourceShape = GrMan->getEffectTexMap(0);
    mGlow.mHashID = 0xDEEDDEED;
    mGlow.mWidth = (unsigned int)GrMan->GetTextureWidth(mGlow.mSourceShape);
    mGlow.mHeight = (unsigned int)GrMan->GetTextureHeight(mGlow.mSourceShape);
    mpNumWhite[0] = getEngine()->getElement(GetHashValue32("nm1w"));
    mpNumWhite[1] = getEngine()->getElement(GetHashValue32("nm2w"));
    mpNumWhite[2] = getEngine()->getElement(GetHashValue32("nm3w"));
    mpNumWhite[3] = getEngine()->getElement(GetHashValue32("nm4w"));
    mpNumWhite[4] = getEngine()->getElement(GetHashValue32("nm5w"));
    mpNumWhite[5] = getEngine()->getElement(GetHashValue32("nm6w"));
    mpNumOrdinal[0] = getEngine()->getElement(GetHashValue32("st_w"));
    mpNumOrdinal[1] = getEngine()->getElement(GetHashValue32("nd_w"));
    mpNumOrdinal[2] = getEngine()->getElement(GetHashValue32("rd_w"));
    mpNumOrdinal[3] = getEngine()->getElement(GetHashValue32("th_w"));
    mpNumSlash = getEngine()->getElement(GetHashValue32("slash"));
    for (int currPart = 0; currPart < 5; currPart++) {
        for (int currSection = 0; currSection < 3; currSection++)
            mpAdrenalinElem[currPart][currSection] =
                getEngine()->getElement(kAdrenalinElemTexID[currPart][currSection]);
    }
    mpSphereElem = getEngine()->getElement(GetHashValue32("Sphere"));
    {
        t2Vector size;
        gHUD1P[kHUD_BoostBar].getSize(size, 0);
        setupBar(&mBoostBarConfig[0], size.y);
        gHUD2P[kHUD_BoostBar].getSize(size, 0);
        setupBar(&mBoostBarConfig[1], size.y);
        gHUD1P[kHUD_WipeOutRecoverMeter].getSize(size, 0);
        setupWipeoutMeter(mWipeoutMeterConfig1P, size);
        gHUD2P[kHUD_WipeOutRecoverMeter].getSize(size, 0);
        setupWipeoutMeter(mWipeoutMeterConfig2P, size);
    }
    switch (cBEOptionInterface::getOptions().iLanguage) {
    case kOPTLANG_English:
    case kOPTLANG_German:
        mpTimeDivider = kpTimeDividerColon;
        break;
    case kOPTLANG_French:
    case kOPTLANG_Spanish:
        mpTimeDivider = kpTimeDividerQuote;
        break;
    }
    mTimeSeparatorWidth = mpHUDFont->textExtent(mpTimeDivider, 0, 0, 1.0f, 1.0f);
    mTimeValueWidth = mpHUDFont->textExtent("00", 0, 0, 1.0f, 1.0f);
    mTimePrefixWidth = mpHUDFont->textExtent("-", 0, 0, 1.0f, 1.0f);
    mDigitOneOffsetX = (mTimeValueWidth - mpHUDFont->textExtent("11", 0, 0, 1.0f, 1.0f)) * 0.25f;
    mTimeHour = 0;
    mTimeMin = 0;
    mTimeSec = 0;
    mTimeSecFrac = 0;
    mLastMissionID = kNoMission;

    mTextUberIndexLast = BXrand() & 1;
    makeTextPictLineAscii(&mTextUberHelp, kpHelpTextUber[mTextUberIndexLast], mpFEFont, kHelpTextScaleBase);
    makeTextPictLineAscii(&mTextRecoverHelp, kpHelpTextRecover, mpFEFont, kHelpTextScaleBase);
    makeTextPictLineAscii(&mTextRecoverHelpAlt, kpHelpTextRecover, mpFEFont, kHelpTextScaleBase);
    unsigned short formatText[32];
    USTR_strcpyA((short*)formatText, "%s @skip %s");
    unsigned short* pPress = SSXApp->FELocale->getStringByHash(GetHashValue32("kT_OVRCMNPress"));
    unsigned short* pToSkip = SSXApp->FELocale->getStringByHash(GetHashValue32("kT_OVRCMNToSkip"));
    unsigned short skipText[32];
    USTR_sprintf(skipText, formatText, pPress, pToSkip);
    makeTextPictLine(&mSkipMessage, skipText, mpFEFont, kSkipTextScaleBase);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", onUpdate__13cOVStateHUD1P);
#ifdef SKIP_ASM
/**
 * Moves an animation's phase on and stops it at the end.
 *
 * @param animPercent  the phase; -1 once it has been at @p end for a step
 * @param step  how far it moves
 * @param end  where it ends
 * @return false when it has ended
 */
static inline bool updateAnimPlayOnce(float& animPercent, float step, float end)
{
    if (animPercent >= end) {
        animPercent = -1.0f;
        return false;
    }
    animPercent += step;
    if (animPercent > end)
        animPercent = end;
    return true;
}

/** Moves a looping animation's phase on by @p step; past @p end it starts again. */
static inline void updateAnimPlayCycle(float& animPercent, float step, float end)
{
    animPercent += step;
    while (animPercent > end)
        animPercent -= end;
}

/** cSSXScriptEngine::IsNISActive, inline: a cut-scene list is playing. */
static inline bool isNISActive(cSSXScriptEngine* engine) { return engine->mPlayingNISList != keNISList_Num; }

// Seconds of an update, and the phase steps of the animations: the seconds over each one's length (names ours, after
// On Tour's kNISSkipTextAnimCycleLength, kMessageDuration, kRankGlowCycle ...).
const float kUpdateTime = 1.0f / 60.0f;
const float kNISSkipTextStep = 1.0f / 120.0f;
const float kMessageStep = 0.0033334857f;
const float kRankChangeStep = 0.14841716f;
const float kFirstPlaceChangeStep = 0.026456889f;
const float kRankGlowStep = 0.026782159f;
const float kUberGlowCycleMin = 0.02997256f;    // seconds of a cycle as the uber runs out ...
const float kUberGlowCycleRange = 0.9104144f;   // ... and how much longer it is at the start
const float kUberSpinStep = 0.087916344f;
const float kTrickLevelStep = 1.0f / 48.0f;
// The box with the radio's title (names ours).
const float kTextScale = 0.75001717f;       // the song's lines against the heading
const float kHeadingHeight = 20.99884f;
const float kTitleGap = 2.999871f;          // under the title's last line
const float kBoxMarginX = 40.0f;
const float kBoxMarginY = 28.004713f;

/**
 * Updates the HUD (cUIState's onUpdate, once a frame): what is shown, and the phases of its animations. onRender2D
 * draws from what this leaves in the members.
 *
 * In order: the HUD elements of the event (mRenderFlags); the "press X to skip" line; the "Now Playing" box, whose
 * text is laid out in its first frame and which lives 8 seconds; the three score targets, with the player's score at
 * its place; the career's mission (Big Challenge) and its counters; the mission's start and success and the message
 * line; the clock, which counts down with a time limit and warns in its last ten seconds; the flashing icon; what the
 * minimal HUD and the end of the race leave out. Then each local rider's panel: finished or not, the centre message,
 * the rank, the uber letters' glow, the trick in progress and the point target.
 */
void cOVStateHUD1P::onUpdate()
{
    cBE::getBE()->getInterface(0);
    int gameEvent = cBENewRaceInterface_newRace.cGameEvent;
#ifdef HOST
    int gameMode = cBENewRaceInterface_newRace.cGameMode;
    PC_HOOK(freeride_hud, &gameEvent, &gameMode); // PC: a standalone free ride's HUD (pc/tracks/freeride.cpp)
#endif /* HOST */
    mRenderFlags = kGameEventHUDElem[gameEvent] | (mRenderFlags & 0x70000);
    PC_HOOK(freestyle_hud, (int*)&mRenderFlags); // PC: a solo Freestyle: no standings panel (pc/tracks/freestyle.cpp)
    cGameModeMan* pGameMode = SSXApp->getGameManager();
#ifndef HOST
    int gameMode = cBENewRaceInterface_newRace.cGameMode;
#endif /* !HOST */
    bool doHeatPointAcc = false;
    if (pGameMode->iHeatNum == cGameModeMan::kHeat2
        && (gameMode == kGAMEMODE_SLOPESTYLE || gameMode == kGAMEMODE_BIGAIR || gameMode == kGAMEMODE_HALFPIPE))
        doHeatPointAcc = true;
    if (pGameMode->bHasPointTarget) {
        mRenderFlags |= kRenderFlag_PointTarget | 0x2;
        mRenderFlags &= ~0x100;
    }
    if (AI()->getNumPlayers() + AI()->getNumComputers() >= 2) {
        mRenderFlags |= kRenderFlag_Rank;
        mRenderFlags &= ~(kRenderFlag_ScoreTargets | kRenderFlag_PointTarget);
        cBE::getBE()->getInterface(7);
        if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_MULTIPLAYER
            || cBENetworkInterface_networkOpt.bIsNetworkGame) {
            if (gameMode != kGAMEMODE_RACE && gameMode != kGAMEMODE_TIMECHALLENGE)
                mRenderFlags |= 0x8000000;
        }
    }
#ifdef HOST
    // PC (round UX2): online trick events: the standings panel with every rider's live score (pc/net/format.cpp)
    int liveId[3], liveScore[3];
    const bool live = PC_HOOK_HANDLED(net_hud_standings, (int*)&mRenderFlags, liveId, liveScore);
#endif /* HOST */
    int showClockState = kClock_None;
    if (gameMode != kGAMEMODE_FREERIDE) {
        if (AI()->getAIState() != AIS_EndRace) {
            showClockState = kClock_Event;
            if (AI()->getAIState() != AIS_Race)
                mRenderFlags &= ~kRenderFlag_Rank;
        } else {
            mRenderFlags &= ~(kRenderFlag_ScoreTargets | kRenderFlag_PointTarget);
        }
    }
    if (cPauseState::isActive(cPauseState::kStopScripts) && isNISActive(ScriptEngine)
        && ScriptEngine->IsActiveNISSkippable()
        && !PC_HOOK_HANDLED(nis_skip_prompt, 0)) { // PC: no prompt where no skip is taken (pc/net/dropin.cpp)
        if (mNISSkipMessageFrame >= 0.0f)
            updateAnimPlayCycle(mNISSkipMessageFrame, kNISSkipTextStep, 1.0f);
        else
            mNISSkipMessageFrame = 0.0f;
    } else {
        mNISSkipMessageFrame = -1.0f;
    }
    if (cPauseState::isPaused())
        return;

    if (mRenderFlags & kRenderFlag_BigRadio) {
        float frame = mBigRadioAnimFrame;
        float lineHeight = 0.0f;
        if (frame < 0.0f) {
            mBigRadioAnimFrame = 0.0f;
            mBigRadioBkgdAnimFrame = 0.0f;
            mBigRadioTextAnimFrame = 0.0f;
            mBigRadioTextLinesNum = 0;
            mBigRadioTextLineSongIndexMax = 0;
            t2Vector shadow(0.0f, 0.0f);
            float height;
            float maxWidth = height = 0.0f;
            t2Vector scale;
            gHUD1P[kHUD_RadioBig].getScale(scale);
            mpHUDFont->setScale(scale);
            mpFEFont->setScale(t2Vector(scale.x * kTextScale, scale.y * kTextScale));
            mpHUDFont->setShadowOffset(shadow);
            mpFEFont->setShadowOffset(shadow);
            lineHeight = mpFEFont->getMaxCharHeight() * scale.y * kTextScale;
            cSSXAudio* audio = cAudioInterface::bxAudio();
            strcpy(mBigRadioText[mBigRadioTextLinesNum].text, kpBigRadioTitle);
            mBigRadioText[mBigRadioTextLinesNum].width =
                mpHUDFont->textExtent(mBigRadioText[mBigRadioTextLinesNum].text);
            if (maxWidth < mBigRadioText[mBigRadioTextLinesNum].width)
                maxWidth = mBigRadioText[mBigRadioTextLinesNum].width;
            height = mBigRadioText[mBigRadioTextLinesNum].height = kHeadingHeight;
            mBigRadioTextLinesNum++;
            const char* pStr = audio->GetSongTitle(-1);
            do {
                pStr = mpFEFont->textSmartLimit(pStr, mBigRadioText[mBigRadioTextLinesNum].text, 0x60, 300.0f);
                mBigRadioText[mBigRadioTextLinesNum].width =
                    mpFEFont->textExtent(mBigRadioText[mBigRadioTextLinesNum].text);
                if (maxWidth < mBigRadioText[mBigRadioTextLinesNum].width)
                    maxWidth = mBigRadioText[mBigRadioTextLinesNum].width;
                mBigRadioText[mBigRadioTextLinesNum].height = lineHeight;
                height += mBigRadioText[mBigRadioTextLinesNum].height;
                mBigRadioTextLinesNum++;
            } while (pStr);
            mBigRadioTextLineSongIndexMax = mBigRadioTextLinesNum - 1;
            mBigRadioText[mBigRadioTextLineSongIndexMax].height += kTitleGap;
            height += kTitleGap;
            strcpy(mBigRadioText[mBigRadioTextLinesNum].text, audio->GetSongArtist(-1));
            mBigRadioText[mBigRadioTextLinesNum].width =
                mpFEFont->textExtent(mBigRadioText[mBigRadioTextLinesNum].text);
            if (maxWidth < mBigRadioText[mBigRadioTextLinesNum].width)
                maxWidth = mBigRadioText[mBigRadioTextLinesNum].width;
            mBigRadioText[mBigRadioTextLinesNum].height = lineHeight;
            height += mBigRadioText[mBigRadioTextLinesNum].height;
            mBigRadioTextLinesNum++;
            strcpy(mBigRadioText[mBigRadioTextLinesNum].text, audio->GetSongAlbum(-1));
            mBigRadioText[mBigRadioTextLinesNum].width =
                mpFEFont->textExtent(mBigRadioText[mBigRadioTextLinesNum].text);
            if (maxWidth < mBigRadioText[mBigRadioTextLinesNum].width)
                maxWidth = mBigRadioText[mBigRadioTextLinesNum].width;
            mBigRadioText[mBigRadioTextLinesNum].height = lineHeight;
            height += mBigRadioText[mBigRadioTextLinesNum].height;
            mBigRadioTextLinesNum++;
            mBigRadioBkgdSize.x = maxWidth + kBoxMarginX;
            mBigRadioBkgdSize.y = height + kBoxMarginY;
            t2Vector defShadow(2.0f, 2.0f);
            mpHUDFont->setScale(t2Vector(1.0f, 1.0f));
            mpFEFont->setScale(t2Vector(1.0f, 1.0f));
            mpHUDFont->setShadowOffset(defShadow);
            mpFEFont->setShadowOffset(defShadow);
        } else {
            mBigRadioAnimFrame += kUpdateTime;
            if (mBigRadioAnimFrame < 0.4f) {
                mBigRadioTextAnimFrame = 0.0f;
                mBigRadioBkgdAnimFrame = mBigRadioAnimFrame * 2.5f;
            } else if (mBigRadioAnimFrame < 0.8f) {
                mBigRadioBkgdAnimFrame = 1.0f;
                mBigRadioTextAnimFrame = (mBigRadioAnimFrame - 0.4f) * 2.5f;
            } else if (mBigRadioAnimFrame < 7.2f) {
                mBigRadioBkgdAnimFrame = 1.0f;
                mBigRadioTextAnimFrame = 1.0f;
            } else if (mBigRadioAnimFrame < 7.6f) {
                mBigRadioBkgdAnimFrame = 1.0f;
                mBigRadioTextAnimFrame = 1.0f - (mBigRadioAnimFrame - 7.2f) * 2.5f;
            } else if (mBigRadioAnimFrame < 8.0f) {
                mBigRadioTextAnimFrame = 0.0f;
                mBigRadioBkgdAnimFrame = 1.0f - (mBigRadioAnimFrame - 7.6f) * 2.5f;
            } else {
                mLastSongNameHashId = kNoSong;
                mRenderFlags &= ~kRenderFlag_BigRadio;
                mBigRadioAnimFrame = -1.0f;
                mBigRadioBkgdAnimFrame = 0.0f;
                mBigRadioTextAnimFrame = 0.0f;
                mBigRadioTextLinesNum = 0;
                mBigRadioTextLineSongIndexMax = 0;
            }
        }
    }

    if (mRenderFlags & kRenderFlag_ScoreTargets) {
        cPlayer* pCurrPlayer = AI()->getPlayer(0);
        int pointTotal = pCurrPlayer->mMetrix->Totals.TotalPoints;
        if (doHeatPointAcc)
            pointTotal += pGameMode->getHeatScore(pCurrPlayer->getAIIndex(), 0);
        t2Vector placeTextScale;
        gHUD1P[kHUD_PointTarget].getScale(placeTextScale);
        mpHUDFont->setScale(placeTextScale);
        mMaxScoreTextWidth = 0.0f;
        int currRankIndex = 0;
        for (signed char placeInfoIndex = 0; placeInfoIndex < 3; placeInfoIndex++) {
#ifdef HOST
            if (live) { // PC: the live standings (a place no rider holds: empty, not drawn)
                tSSPlaceInfo& place = mSlopeStylePlaceInfo[placeInfoIndex];
                place.aiIndex = liveId[placeInfoIndex] < -1 ? -1 : liveId[placeInfoIndex];
                place.scoreText[0] = 0;
                if (liveId[placeInfoIndex] >= -1)
                    sprintf(place.scoreText, "%d", liveScore[placeInfoIndex]);
                place.scoreOffsetX = mpHUDFont->textExtent(place.scoreText);
                if (place.scoreOffsetX > mMaxScoreTextWidth)
                    mMaxScoreTextWidth = place.scoreOffsetX;
                continue;
            }
#endif /* HOST */
            signed char riderIndex = cGameModeMan::iCharRank[currRankIndex];
            int currRankScore = cGameModeMan::uiFinalScores[riderIndex];
            if (pointTotal >= currRankScore) {
                mSlopeStylePlaceInfo[placeInfoIndex].aiIndex = pCurrPlayer->getAIIndex();
                sprintf(mSlopeStylePlaceInfo[placeInfoIndex].scoreText, "%d", pointTotal);
                pointTotal = -1;
            } else {
                mSlopeStylePlaceInfo[placeInfoIndex].aiIndex = -1;
                sprintf(mSlopeStylePlaceInfo[placeInfoIndex].scoreText, "%d", currRankScore);
                currRankIndex++;
            }
            float scoreWidth = mpHUDFont->textExtent(mSlopeStylePlaceInfo[placeInfoIndex].scoreText);
            mSlopeStylePlaceInfo[placeInfoIndex].scoreOffsetX = scoreWidth;
            if (scoreWidth > mMaxScoreTextWidth)
                mMaxScoreTextWidth = scoreWidth;
        }
        for (signed char placeInfoIndex = 0; placeInfoIndex < 3; placeInfoIndex++)
            mSlopeStylePlaceInfo[placeInfoIndex].scoreOffsetX =
                mMaxScoreTextWidth - mSlopeStylePlaceInfo[placeInfoIndex].scoreOffsetX;
    }

    PC_HOOK(career_hud_bank, 1); // PC: a co-op career: the shown rider's Big Challenge (pc/ctm/coopmission.cpp)
    cWScriptMan* pWScriptMan = cWScriptMan::TheWScriptMan;
    unsigned int currMissionID = pWScriptMan->LocalMissionId;
    if (currMissionID != kNoMission && pWScriptMan->isLocalMissionActive()) {
        mLastMissionID = currMissionID;
        mRenderFlags |= kRenderFlag_MissionIndicator;
        mRenderFlags &= ~0x80;
        if (pWScriptMan->MissionPointsEnable) {
            mRenderFlags |= kRenderFlag_MissionPoints;
            mRenderFlags &= ~0x302;
        }
        if (pWScriptMan->MissionCountEnable)
            mRenderFlags |= kRenderFlag_MissionCount;
        if (pWScriptMan->MissionHeightEnable)
            mRenderFlags |= kRenderFlag_MissionHeight;
        if (pWScriptMan->MissionTrickEnable)
            mRenderFlags |= 0x6000;
        if (pWScriptMan->MissionTicksEnable)
            showClockState = kClock_Mission;
    }
    PC_HOOK(career_hud_bank, 0);

    if (mEventStateHFX != kHUD_Num) {
        if (!updateAnimPlayOnce(mEventStateFrame, kUpdateTime, 1.0f)) {
            mEventStateHFX = kHUD_Num;
            mEventStateFrame = 0.0f;
        }
    }
    if (mRenderFlags & kRenderFlag_Message) {
        if (!updateAnimPlayOnce(mMessageFrame, kMessageStep, 1.0f)) {
            mRenderFlags &= ~kRenderFlag_Message;
            mMessage[0] = 0;
        }
    }

    bool newEventState = false;
    // PC: a multi-rider free ride: the session clock (pc/net)
    PC_HOOK(freeroam_hud, (int*)&mRenderFlags, &showClockState);
    if (showClockState != kClock_None) {
        int timeTicks;
        int isTimedEvent = 0;
        mRenderFlags |= kRenderFlag_Clock;
        if (showClockState == kClock_Event) {
            timeTicks = AI()->getEventTimerTick();
            isTimedEvent = pGameMode->bIsTimedEvent && !cBERules_mRules.getNoCheckPoints();
            if (isTimedEvent) {
                int timeLimit = (int)(unsigned int)(SSXApp->getGameManager()->uiTimeLimit * kUpdateTime);
                timeTicks = timeLimit * 60 - timeTicks;
                PC_HOOK(net_hud_clock, &timeTicks); // PC: online Jam: the local rider's own clock (pc/net/format.cpp)
            }
        } else {
            PC_HOOK(career_hud_bank, 1); // PC: the same rider's clock
            isTimedEvent = pWScriptMan->MissionTicksDir < 0;
            timeTicks = pWScriptMan->MissionTicks;
            PC_HOOK(career_hud_bank, 0);
            mRenderFlags |= kRenderFlag_ClockFraction;
        }
        PC_HOOK(freeroam_hud_clock, &timeTicks, &isTimedEvent); // PC: a multi-rider free ride's time left (pc/net)
#ifdef HOST
        int alertTicks = 600;           // PC: online, the stopwatch turned countdown (pc/net/leaver.cpp)
        PC_HOOK(net_finish_clock, &timeTicks, &isTimedEvent, (int*)&mRenderFlags, &alertTicks);
#else
        const int alertTicks = 600;
#endif /* HOST */
        if (timeTicks <= 0) {
            mTimeHour = 0;
            mTimeMin = 0;
            mTimeSec = 0;
            mTimeSecFrac = 0;
        } else {
            float timeFloat = timeTicks * kUpdateTime;
            int timeInt = (int)timeFloat;
            if (!(mRenderFlags & kRenderFlag_ClockFraction)) {
                mTimeSecFrac = 0;
                if (isTimedEvent && timeTicks - timeInt * 60 > 0)
                    timeInt++;
            } else {
                mTimeSecFrac = (int)((timeFloat - timeInt) * 100.0f);
            }
            mTimeHour = timeInt / 3600;
            timeInt = timeInt % 3600;
            mTimeMin = timeInt / 60;
            mTimeSec = timeInt % 60;
        }
#ifdef HOST
        if (isTimedEvent && alertTicks < 0) // PC: always the warning colour, without the flashing
            mTimeAlertAnimFrame = 0.5f;
        else
#endif /* HOST */
        if (isTimedEvent && timeTicks <= alertTicks) {
            if (timeTicks > 0) {
                if (mTimeAlertAnimFrame < 0.0f)
                    mTimeAlertAnimFrame = 0.0f;
                else
                    updateAnimPlayCycle(mTimeAlertAnimFrame, kUpdateTime, 1.0f);
            } else {
                mTimeAlertAnimFrame = 0.5f;
            }
        } else {
            mTimeAlertAnimFrame = -1.0f;
        }
    }

    if (mbFlashIcon && !mbHideHUD && !mHideHUDOV) {
        mRenderFlags |= kRenderFlag_FlashIcon;
        updateAnimPlayCycle(mFlashIconPhase, kUpdateTime, 1.0f);
        if (!updateAnimPlayOnce(mFlashIconTime, kUpdateTime, 5.0f)) {
            mbFlashIcon = 0;
            mFlashIconPhase = 0.0f;
            mFlashIconTime = 0.0f;
            mRenderFlags &= ~kRenderFlag_FlashIcon;
        }
    }

    if (SSXApp->getGame()->getViewMan()->getNumView() >= 2)
        mRenderFlags &= ~0x1000000;

    cBENewPlayerInterface* pPlayerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBE::getBE()->getInterface(4);
    bool isMinHUD = false;
    tBEOptionDB options = cBEOptionInterface::mOption;
    if (options.iHUDDetail == 1) {
        isMinHUD = true;
        mRenderFlags &= 0xF8EF7FBF;
        if (!(mRenderFlags & 0x2000))
            mRenderFlags &= ~0x4000;
    }
    if (AI()->isRaceFinished())
        mRenderFlags &= 0x170000;

    for (int currRiderIndex = 0; currRiderIndex < 2; currRiderIndex++) {
        tHUDRiderInfo* pCurrRiderInfo = &mRiderInfo[currRiderIndex];
        pCurrRiderInfo->renderFilterMask = 0;
        pCurrRiderInfo->renderAddMask = 0;
        pCurrRiderInfo->pointOffset = 0;
        pCurrRiderInfo->renderCenterAreaDisplay = 0;
        if (pCurrRiderInfo->rider < 0)
            break;
        cRider* pRider = AI()->getRider(pCurrRiderInfo->rider);
        if (doHeatPointAcc)
            pCurrRiderInfo->pointOffset = pGameMode->getHeatScore(pRider->getAIIndex(), 0);
        if (gameMode != kGAMEMODE_FREERIDE && pRider->isPastFinishLine()) {
            if (pRider->mDidNotFinish)
                pCurrRiderInfo->renderCenterAreaDisplay = 2;
            else
                pCurrRiderInfo->renderCenterAreaDisplay = 1;
            pCurrRiderInfo->renderFilterMask = 0xFFEFFFFF;
            continue;
        }
        if (pPlayerInt->hasVisitedPeakWC(pCurrRiderInfo->rider, 1)
            || pPlayerInt->hasVisitedPeakWC(pCurrRiderInfo->rider, 2))
            pCurrRiderInfo->renderFilterMask |= 0x1000000;
        cRiderMetrix* pRiderMetrix = pRider->mMetrix;
        if (mRenderFlags & kRenderFlag_CenterArea) {
            if ((mRenderFlags & kRenderFlag_Clock) && (pRiderMetrix->hasActiveHUDfx(kHFX_CheckpointTime)
                                                       || pRiderMetrix->hasActiveHUDfx(kHFX_SplitTime)
                                                       || pRiderMetrix->hasActiveHUDfx(kHFX_SplitPoints))) {
                pCurrRiderInfo->renderFilterMask |= kRenderFlag_CenterArea;
            } else if (pRiderMetrix->hasActiveHUDfx(kHFX_WrongWay)) {
                pCurrRiderInfo->renderCenterAreaDisplay = 4;
            } else if ((mRenderFlags & 0x4000) && pRiderMetrix->hasActiveHUDfx(kHFX_EarnMonsterTrick)) {
                pCurrRiderInfo->renderCenterAreaDisplay = 5;
            } else if (pRiderMetrix->hasActiveHUDfx(kHFX_Frag)) {
                pCurrRiderInfo->renderCenterAreaDisplay = 6;
            }
        }
        if (pRiderMetrix->hasActiveHUDfx(kHFX_EarnCollectible)) {
            pCurrRiderInfo->renderAddMask |= 0x80;
            pCurrRiderInfo->renderFilterMask |= 0x8400031;
            if (pCurrRiderInfo->renderCenterAreaDisplay == 0 || pCurrRiderInfo->renderCenterAreaDisplay >= 4)
                pCurrRiderInfo->renderCenterAreaDisplay = 3;
        }
        if (pRiderMetrix->hasActiveHUDfx(kHFX_WipeoutRecover) || pRiderMetrix->hasActiveHUDfx(kHFX_EarnWipeoutRecover))
            pCurrRiderInfo->renderFilterMask |= 0x4000;
        if (mRenderFlags & kRenderFlag_Rank) {
            bool inFirstPlace = pRider->RaceRanking == 0;
            if (pCurrRiderInfo->currRank >= 0) {
                if (pCurrRiderInfo->rankAnimFrame >= 0.0f) {
                    float animStep = kRankChangeStep;
                    if (inFirstPlace)
                        animStep = kFirstPlaceChangeStep;
                    updateAnimPlayOnce(pCurrRiderInfo->rankAnimFrame, animStep, 1.0f);
                }
                if (pCurrRiderInfo->currRank != pRider->RaceRanking)
                    pCurrRiderInfo->rankAnimFrame = 0.0f;
            }
            pCurrRiderInfo->currRank = pRider->RaceRanking;
            if (inFirstPlace) {
                if (pCurrRiderInfo->rankGlowFrame >= 0.0f)
                    updateAnimPlayCycle(pCurrRiderInfo->rankGlowFrame, kRankGlowStep, 2.0f);
                else
                    pCurrRiderInfo->rankGlowFrame = 0.0f;
            } else {
                pCurrRiderInfo->rankGlowFrame = -1.0f;
            }
        } else if (pCurrRiderInfo->currRank >= 0) {
            pCurrRiderInfo->currRank = -1;
            pCurrRiderInfo->rankAnimFrame = -1.0f;
            pCurrRiderInfo->rankGlowFrame = -1.0f;
        }

        cHUDFX* hfx = pRiderMetrix->getHUDfx(kHFX_UberState);
        if (!hfx->isExpired()) {
            int uberState = hfx->getData();
            if (uberState < 5)
                pCurrRiderInfo->uberGlowColour = kUberGlowColourLevel1;
            else if (uberState < 10)
                pCurrRiderInfo->uberGlowColour = kUberGlowColourLevel2;
            else if (uberState == 10)
                pCurrRiderInfo->uberGlowColour = kUberGlowColourLevel3;
            else
                pCurrRiderInfo->uberGlowColour = kUberGlowColourLevel4;
            if (hfx->getAnimPercent() == 1.0f) {
                pCurrRiderInfo->uberGlowFrame = -1.0f;
                mTextUberIndexLast = (mTextUberIndexLast + 1) % 2;
                makeTextPictLineAscii(&mTextUberHelp, kpHelpTextUber[mTextUberIndexLast], mpFEFont, kHelpTextScaleBase);
            } else {
                if (pCurrRiderInfo->uberGlowFrame < 0.0f)
                    pCurrRiderInfo->uberGlowFrame = 1.0f;
                else
                    updateAnimPlayCycle(pCurrRiderInfo->uberGlowFrame,
                                        kUpdateTime * 2.0f
                                        / ((1.0f - hfx->getAnimPercent()) * kUberGlowCycleRange + kUberGlowCycleMin),
                                        2.0f);
                if (!pRiderMetrix->hasActiveHUDfx(kHFX_TrickName)
                    && !pRiderMetrix->hasActiveHUDfx(kHFX_EarnWipeoutRecover)
                    && !pRiderMetrix->hasActiveHUDfx(kHFX_WipeoutRecover))
                    pCurrRiderInfo->renderAddMask |= 0x2000000;
            }
        } else {
            pCurrRiderInfo->uberGlowFrame = -1.0f;
        }

        hfx = pRiderMetrix->getHUDfx(kHFX_AirUber);
        if (!hfx->isExpired()) {
            if (pCurrRiderInfo->uberSpinFrame < 0.0f)
                pCurrRiderInfo->uberSpinFrame = 0.5f;
            else
                updateAnimPlayCycle(pCurrRiderInfo->uberSpinFrame, kUberSpinStep, 1.0f);
        } else {
            pCurrRiderInfo->uberSpinFrame = -1.0f;
        }

        hfx = pRiderMetrix->getHUDfx(kHFX_PotentialPoints);
        if (!hfx->isExpired()) {
            int currTrickLevel = hfx->getData();
            if (pCurrRiderInfo->potentialTrickLevelChangeAnimFrame >= 0.0f)
                updateAnimPlayOnce(pCurrRiderInfo->potentialTrickLevelChangeAnimFrame, kTrickLevelStep, 1.0f);
            if (pCurrRiderInfo->lastPotentialTrickLevel >= 0
                && pCurrRiderInfo->lastPotentialTrickLevel != currTrickLevel)
                pCurrRiderInfo->potentialTrickLevelChangeAnimFrame = 0.0f;
            pCurrRiderInfo->lastPotentialTrickLevel = currTrickLevel;
        } else if (pCurrRiderInfo->lastPotentialTrickLevel >= 0) {
            pCurrRiderInfo->lastPotentialTrickLevel = -1;
            pCurrRiderInfo->potentialTrickLevelChangeAnimFrame = -1.0f;
        }

        if (mRenderFlags & kRenderFlag_PointTarget) {
            int pointTotal = pRider->mMetrix->Totals.TotalPoints;
            int pointTarget = pGameMode->uiPointTarget;
            if (pCurrRiderInfo->pointChallengeSuccessAnimFrame >= 0.0f) {
                updateAnimPlayOnce(pCurrRiderInfo->pointChallengeSuccessAnimFrame, kUpdateTime, 1.0f);
            } else if (!pCurrRiderInfo->beatPointChallenge && pointTotal >= pointTarget) {
                pCurrRiderInfo->pointChallengeSuccessAnimFrame = 0.0f;
                pCurrRiderInfo->beatPointChallenge = 1;
            } else if (pCurrRiderInfo->beatPointChallenge && pointTotal < pointTarget) {
                pCurrRiderInfo->beatPointChallenge = 0;
                pCurrRiderInfo->pointChallengeSuccessAnimFrame = -1.0f;
            }
        } else if (pCurrRiderInfo->beatPointChallenge && !pGameMode->bHasPointTarget) {
            pCurrRiderInfo->beatPointChallenge = 0;
            pCurrRiderInfo->pointChallengeSuccessAnimFrame = -1.0f;
        }

        if (!newEventState) {
            cHUDFX* hfx = pRiderMetrix->getHUDfx(kHFX_MissionStart);
            if (!hfx->isExpired() && hfx->getAnimPercent() == 0.0f) {
                newEventState = true;
                mEventStateFrame = 0.0f;
                mEventStateHFX = kHUD_CountGo;
                mEventStateData = 0;
            }
        }
        if (!newEventState) {
            cHUDFX* hfx = pRiderMetrix->getHUDfx(kHFX_MissionSuccess);
            if (!hfx->isExpired()) {
                mRenderFlags |= kRenderFlag_MissionIndicator;
                if (hfx->getAnimPercent() == 0.0f) {
                    newEventState = true;
                    mEventStateFrame = 0.0f;
                    mEventStateHFX = kHUD_MissionSuccessText;
                    mEventStateData = hfx->getDisplayInt();
                }
            }
        }
        if (isMinHUD)
            pCurrRiderInfo->renderAddMask &= 0xF8EF7FBF;
    }
    if (mEventStateHFX != kHUD_Num)
        mRenderFlags &= ~kRenderFlag_CenterArea;
    cHUDRadar::showRadarFlag = ((int)mRenderFlags >> 6) & 1;
    updateRadarRiders();
    PC_HOOK(marathon_radar, mRenderFlags); // PC: a Marathon run's progress bar: the whole run (pc/net/marathon.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", handleEvent__13cOVStateHUD1PiPv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * What the game tells the HUD: a script or an overlay wants it out of the way, a song starts, the race starts or
 * restarts, a message to show.
 */
int cOVStateHUD1P::handleEvent(int msg, void* pParam)
{
    const unsigned short* pText = (const unsigned short*)pParam;
    switch (msg) {
    case HUD_HIDESCRIPT:
        mbHideHUD = 1;
        break;
    case HUD_SHOWSCRIPT:
        mbHideHUD = 0;
        break;
    case HUD_ZEROREFCOUNT:
        mHideHUDOV = 0;
        break;
    case HUD_HIDEOV:
        mHideHUDOV++;
        break;
    case HUD_SHOWOV:
        if (mHideHUDOV > 0)
            mHideHUDOV--;
        break;
    case HUD_SHOWMESSAGE:
        mRenderFlags |= kRenderFlag_Message;
        mMessageFrame = 0.0f;
        strcpy1(mMessage, pText);
        break;
    case HUD_HIDEMESSAGE:
        mMessage[0] = 0;
        mMessageFrame = 0.0f;
        mRenderFlags &= ~kRenderFlag_Message;
        break;
    case HUD_SHOWNETSTATUS:
        mRenderFlags |= kRenderFlag_NetStatus;
        strcpy1(mNetStatusMessage, pText);
        break;
    case HUD_HIDENETSTATUS:
        mNetStatusMessage[0] = 0;
        mRenderFlags &= ~kRenderFlag_NetStatus;
        break;
    case HUD_SHOWSONGSTATS: {
        mRenderFlags &= ~kRenderFlag_BigRadio;
        const char* pSongTitle = cAudioInterface::bxAudio()->GetSongTitle(-1);
        unsigned int songNameHashId = kNoSong;
        if (pSongTitle != 0 && *pSongTitle != 0) {
            mRenderFlags |= kRenderFlag_BigRadio;
            songNameHashId = GetHashValue32(pSongTitle);
        }
        // The box starts again for another song only.
        if (!(mRenderFlags & kRenderFlag_BigRadio) || songNameHashId != mLastSongNameHashId) {
            mLastSongNameHashId = songNameHashId;
            mBigRadioAnimFrame = -1.0f;
            mBigRadioTextAnimFrame = 0.0f;
            mBigRadioTextLinesNum = 0;
            mBigRadioTextLineSongIndexMax = 0;
            mBigRadioBkgdAnimFrame = 0.0f;
        }
        break;
    }
    case HUD_COUNTDOWNGO:
        mEventStateData = 0;
        mEventStateFrame = 0.0f;
        mEventStateHFX = kHUD_CountGo;
        break;
    case HUD_RESET:
        mRenderFlags &= ~(0x3C00 | kRenderFlag_Message | kRenderFlag_MissionIndicator);
        mEventStateHFX = kHUD_Num;
        mEventStateFrame = 0.0f;
        mMessageFrame = 0.0f;
        mMessage[0] = 0;
        mLastMissionID = kNoMission;
        break;
    case HUD_SHOWFLASHICON:
        mFlashIconTime = 0.0f;
        mbFlashIcon = 1;
        break;
    case HUD_HIDEFLASHICON:
        mbFlashIcon = 0;
        mFlashIconTime = 0.0f;
        mFlashIconPhase = 0.0f;
        break;
    }
    return 0;
}
#endif

INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_onRender2D);

//100%
INCLUDE_ASM("fe/ovstatehud", calcElemPos__13cOVStateHUD1PR8t2VectorRC8t2VectorN22iii);
#ifdef SKIP_ASM
/**
 * The top left corner of an element: @p pos is where its pivot is. @p reflect: bit 0 mirrors it to the screen's other
 * side (player 2's half), its pivot too unless bit 1 is set.
 */
void cOVStateHUD1P::calcElemPos(t2Vector& outPos, const t2Vector& pos, const t2Vector& size, const t2Vector& scale,
                                int pivotX, int pivotY, int reflect)
{
    outPos.x = calcElemPosX(pos.x, size.x, scale.x, pivotX, reflect);
    outPos.y = calcElemPosY(pos.y, size.y, scale.y, pivotY);
}
#endif

// EA had these two here, after their first caller: calls above, inlined below.
#include "ovstatehud.inl"

//100%
INCLUDE_ASM("fe/ovstatehud", renderBitmap__13cOVStateHUD1PP15cTextureElementRC8t2VectorN22RC5tARGB);
#ifdef SKIP_ASM
void cOVStateHUD1P::renderBitmap(cTextureElement* pElem, const t2Vector& pos, const t2Vector& size,
                                 const t2Vector& scale, const tARGB& colour)
{
    if (pElem == 0)
        return;
    GrMan->SetTexture(pElem->mSourceShape, 0);
    tBxVertex verts[4];
    int alpha = (int)(colour.A * 128.0f);
    int red = (int)(colour.R * 128.0f);
    int green = (int)(colour.G * 128.0f);
    int blue = (int)(colour.B * 128.0f);
    for (int i = 0; i < 4; i++) {
        verts[i].a = alpha;
        verts[i].r = red;
        verts[i].g = green;
        verts[i].b = blue;
        verts[i].one = 1.0f;
    }
    float x0 = pos.x;
    float y0 = pos.y;
    float x1 = x0 + size.x * scale.x;
    float y1 = y0 + size.y * scale.y;
    verts[0].u = pElem->mLeft;
    verts[0].v = pElem->mTop;
    verts[1].u = pElem->mRight;
    verts[1].v = pElem->mTop;
    verts[2].u = pElem->mLeft;
    verts[2].v = pElem->mBottom;
    verts[3].u = pElem->mRight;
    verts[3].v = pElem->mBottom;
    setCorners(verts, x0, y0, x1, y1);
    GrMan->RenderTriStrip(4, verts, 0);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderQuad__13cOVStateHUD1PRC8t2VectorN21RC5tARGB);
#ifdef SKIP_ASM
/** Draws a plain coloured quad. Its colour comes out twice as bright as renderBitmap's: 1.0 is 255 here, 128 there. */
void cOVStateHUD1P::renderQuad(const t2Vector& pos, const t2Vector& size, const t2Vector& scale, const tARGB& colour)
{
    tBxVertex verts[4];
    int alpha = (int)(colour.A * 128.0f);
    int red = (int)(colour.R * 255.0f);
    int green = (int)(colour.G * 255.0f);
    int blue = (int)(colour.B * 255.0f);
    for (int i = 0; i < 4; i++) {
        verts[i].a = alpha;
        verts[i].r = red;
        verts[i].g = green;
        verts[i].b = blue;
        verts[i].one = 1.0f;
    }
    float x0 = pos.x;
    float y0 = pos.y;
    float x1 = x0 + size.x * scale.x;
    float y1 = y0 + size.y * scale.y;
    setCorners(verts, x0, y0, x1, y1);
    GrMan->SetTexture(sTextureState::kNoTexture, 0);
    GrMan->RenderTriStrip(4, verts, 0);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderExplodeText__13cOVStateHUD1PPCcfP5cFontff);
#ifdef SKIP_ASM
/**
 * Draws a text whose letters fly apart as @p animFrame goes from 0 to 1. A letter's code and its distance from the
 * middle say how far it goes: upwards, and to the side of the text it is on.
 */
void cOVStateHUD1P::renderExplodeText(const char* pText, float animFrame, cFont* pFont, float x, float y)
{
    t2Vector scale = pFont->getScale();
    int len = strlen(pText);
    char letter[2];
    letter[1] = 0;
    for (int i = 0; i < len; i++) {
        letter[0] = pText[i];
        int dist = i - (len >> 1);
        int left = 0;
        if (dist == 0) {
            dist = 1;
        } else if (dist < 0) {
            left = 1;
            dist = -dist;
        }
        unsigned char code = letter[0];
        int dist2 = dist * 2;
        int halfCode = (code & 0x7F) >> 1;
        int offsetY = (dist2 * halfCode * 5) & 0x7F;
        int offsetX = (dist * (code & 0xF) * 4) & 0x7F;
        float dy = (float)offsetY;
        float dx = (float)offsetX;
        dy = -dy;
        if (left)
            dx = -dx;
        pFont->text(x + animFrame * dx, y + animFrame * dy, letter);
        const tGlyph* pGlyph = pFont->findChar(letter[0]);
        x += (pGlyph->xoffset + pGlyph->width) * scale.x;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderTime__13cOVStateHUD1PiiiiiPC7tHUDDefiiPC8t2VectorT9PC5tARGB);
#ifdef SKIP_ASM
/** Draws a time at an element of the layout; the scale, the offset and the colour are optional. */
void cOVStateHUD1P::renderTime(int hour, int minute, int sec, int secFrac, int timeRenderFlags, const tHUDDef* pHUDDef,
                               int hudElem, int reflect, const t2Vector* pScale, const t2Vector* pOffset,
                               const tARGB* pColour)
{
    t2Vector pos;
    t2Vector scale;
    tARGB colour;
    pHUDDef[hudElem].getPos(pos);
    pHUDDef[hudElem].getScale(scale);
    if (pScale != 0) {
        scale.x *= pScale->x;
        scale.y *= pScale->y;
    }
    if (pOffset != 0) {
        pos.x += pOffset->x;
        pos.y += pOffset->y;
    }
    if (pColour == 0)
        pHUDDef[hudElem].getColour(colour);
    else
        colour = *pColour;
    renderTime(hour, minute, sec, secFrac, timeRenderFlags, pos, scale, colour, pHUDDef[hudElem].pivotX,
               pHUDDef[hudElem].pivotY, reflect);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderTime__13cOVStateHUD1PiiiiiRC8t2VectorT6RC5tARGBiii);
#ifdef SKIP_ASM
// How far a pair of digits moves right for its 1s, which are narrower than the rest.
static inline float getDigitOneOffset(const char* pDigits, float digitOneOffsetX)
{
    float offset = 0.0f;
    if (pDigits[0] == '1')
        offset = digitOneOffsetX;
    if (pDigits[1] == '1')
        offset += digitOneOffsetX;
    return offset;
}

/** Draws a time as "hh:mm:ss", every field as wide as "00" so that it stands still while it counts. */
void cOVStateHUD1P::renderTime(int hour, int minute, int sec, int secFrac, int timeRenderFlags, const t2Vector& pos,
                               const t2Vector& scale, const tARGB& colour, int pivotX, int pivotY, int reflect)
{
    t2Vector size;
    t2Vector outPos;
    char fields[3][4];
    float numFields = 3.0f;
    if (timeRenderFlags & kTimeRenderFlag_Fraction)
        numFields = 4.0f;
    size.y = mpHUDFont->getMaxCharHeight();
    size.x = mTimeValueWidth * numFields + (mTimeSeparatorWidth + 2.0f + 2.0f) * (numFields - 1.0f);
    calcElemPos(outPos, pos, size, scale, pivotX, pivotY, reflect);
    mpHUDFont->setScale(scale);
    mpHUDFont->setColor(colour);
    float valueWidth = (mTimeValueWidth + 2.0f) * scale.x;
    float separatorWidth = (mTimeSeparatorWidth + 2.0f) * scale.x;
    float digitOneOffsetX = mDigitOneOffsetX * scale.x;
    if (timeRenderFlags & (kTimeRenderFlag_Minus | kTimeRenderFlag_Plus)) {
        if (timeRenderFlags & kTimeRenderFlag_Minus)
            mpHUDFont->text(outPos.x, outPos.y, "-");
        else
            mpHUDFont->text(outPos.x, outPos.y, "+");
        outPos.x += mTimePrefixWidth;
    }
    sprintf(fields[0], "%02d", hour);
    sprintf(fields[1], "%02d", minute);
    sprintf(fields[2], "%02d", sec);
    mpHUDFont->text(outPos.x + getDigitOneOffset(fields[0], digitOneOffsetX), outPos.y, fields[0]);
    outPos.x += valueWidth;
    for (int i = 1; i < 3; i++) {
        mpHUDFont->text(outPos.x, outPos.y, mpTimeDivider);
        outPos.x += separatorWidth;
        char* pField = fields[i];
        mpHUDFont->text(outPos.x + getDigitOneOffset(pField, digitOneOffsetX), outPos.y, pField);
        outPos.x += valueWidth;
    }
    if (timeRenderFlags & kTimeRenderFlag_Fraction)
        mpHUDFont->textf(outPos.x, outPos.y, ".%02d", secFrac);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderText__13cOVStateHUD1PP5cFontPC7tHUDDefiPCciPC8t2VectorT6PC5tARGBP5tRectii);
#ifdef SKIP_ASM
/**
 * Draws a text at an element of the layout, its shadow as transparent as itself. Optional: the scale, the offset, the
 * colour, @p pRect, which gets the text's place, and the pivots (kPivotFromDef: the element's own).
 */
void cOVStateHUD1P::renderText(cFont* pFont, const tHUDDef* pHUDDef, int hudElem, const char* pText,
                               int reflect, const t2Vector* pScale, const t2Vector* pOffset, const tARGB* pColour,
                               tRect* pRect, int pivotX, int pivotY)
{
    t2Vector one(1.0f, 1.0f);
    t2Vector pos;
    t2Vector scale;
    tRect extent;
    t2Vector outPos;
    t2Vector size;
    tARGB colour;
    pHUDDef[hudElem].getPos(pos);
    pHUDDef[hudElem].getScale(scale);
    if (pScale != 0) {
        scale.x *= pScale->x;
        scale.y *= pScale->y;
    }
    pFont->setScale(scale);
    pFont->textExtent(pText, &extent, false);
    int elemPivotX = pivotX == kPivotFromDef ? pHUDDef[hudElem].pivotX : pivotX;
    int elemPivotY = pivotY == kPivotFromDef ? pHUDDef[hudElem].pivotY : pivotY;
    size.x = extent.W;
    size.y = extent.H;
    calcElemPos(outPos, pos, size, one, elemPivotX, elemPivotY, reflect);
    if (pOffset != 0) {
        outPos.x += pOffset->x;
        outPos.y += pOffset->y;
    }
    if (pRect != 0) {
        pRect->X = outPos.x;
        pRect->Y = outPos.y;
        pRect->W = extent.W;
        pRect->H = extent.H;
    }
    if (pColour == 0)
        pHUDDef[hudElem].getColour(colour);
    else
        colour = *pColour;
    tARGB shadowColour(colour.A, 0.0f, 0.0f, 0.0f);
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[hudElem].layer);
    pFont->setColor(colour);
    pFont->setShadowColour(shadowColour);
    pFont->text(outPos.x, outPos.y, pText);
    pFont->setShadowColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    pFont->setScale(one);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderText__13cOVStateHUD1PP5cFontPC7tHUDDefiifPCciPC8t2VectorT8PC5tARGBP5tRectii);
#ifdef SKIP_ASM
/**
 * Draws a text on its way from one element of the layout to another, fading out as it goes: @p animFrame is 0 at
 * @p hudElem0 and 1 at @p hudElem1.
 *
 * (Whatever the elements, the layer is element 26's.)
 */
void cOVStateHUD1P::renderText(cFont* pFont, const tHUDDef* pHUDDef, int hudElem0, int hudElem1, float animFrame,
                               const char* pText, int reflect, const t2Vector* pScale, const t2Vector* pOffset,
                               const tARGB* pColour, tRect* pRect, int pivotX, int pivotY)
{
    t2Vector one(1.0f, 1.0f);
    tRect extent;
    t2Vector pos0;
    t2Vector scale0;
    t2Vector pos1;
    t2Vector scale1;
    t2Vector outPos0;
    t2Vector outPos1;
    t2Vector size0;
    t2Vector size1;
    pFont->setScale(one);
    pFont->textExtent(pText, &extent, false);
    pHUDDef[hudElem0].getPos(pos0);
    pHUDDef[hudElem0].getScale(scale0);
    if (pScale != 0) {
        scale0.x *= pScale->x;
        scale0.y *= pScale->y;
    }
    pHUDDef[hudElem1].getPos(pos1);
    pHUDDef[hudElem1].getScale(scale1);
    if (pScale != 0) {
        scale1.x *= pScale->x;
        scale1.y *= pScale->y;
    }
    size0.x = extent.W * scale0.x;
    size0.y = extent.H * scale0.y;
    size1.x = extent.W * scale1.x;
    size1.y = extent.H * scale1.y;
    char pivotX0 = pivotX == kPivotFromDef ? pHUDDef[hudElem0].pivotX : pivotX;
    char pivotY0 = pivotY == kPivotFromDef ? pHUDDef[hudElem0].pivotY : pivotY;
    char pivotX1 = pivotX == kPivotFromDef ? pHUDDef[hudElem1].pivotX : pivotX;
    char pivotY1 = pivotY == kPivotFromDef ? pHUDDef[hudElem1].pivotY : pivotY;
    calcElemPos(outPos0, pos0, size0, one, pivotX0, pivotY0, reflect);
    calcElemPos(outPos1, pos1, size1, one, pivotX1, pivotY1, reflect);
    t2Vector scale = (scale1 - scale0) * animFrame + scale0;
    t2Vector pos = (outPos1 - outPos0) * animFrame + outPos0;
    if (pOffset != 0) {
        pos.x += pOffset->x;
        pos.y += pOffset->y;
    }
    if (pRect != 0) {
        pRect->X = pos.x;
        pRect->Y = pos.y;
        pRect->W = extent.W * scale.x;
        pRect->H = extent.H * scale.y;
    }
    tARGB colour;
    if (pColour == 0) {
        t4Vector colour0;
        t4Vector colour1;
        pHUDDef[hudElem0].getColour(colour0);
        pHUDDef[hudElem1].getColour(colour1);
        colour1.w = 0.0f;
        t4Vector blend = (colour1 - colour0) * animFrame + colour0;
        colour = tARGB(blend.w, blend.x, blend.y, blend.z);
    } else {
        colour = *pColour;
        colour.A *= 1.0f - animFrame;
    }
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[kHUD_Time].layer);
    pFont->setColor(colour);
    pFont->setScale(scale);
    pFont->text(pos.x, pos.y, pText);
    pFont->setScale(one);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderText__13cOVStateHUD1PP5cFontPC7tHUDDefiPCUsiPC8t2VectorT6PC5tARGBP5tRectii);
#ifdef SKIP_ASM
void cOVStateHUD1P::renderText(cFont* pFont, const tHUDDef* pHUDDef, int hudElem, const unsigned short* pText,
                               int reflect, const t2Vector* pScale, const t2Vector* pOffset, const tARGB* pColour,
                               tRect* pRect, int pivotX, int pivotY)
{
    t2Vector one(1.0f, 1.0f);
    t2Vector pos;
    t2Vector scale;
    tRect extent;
    t2Vector outPos;
    t2Vector size;
    tARGB colour;
    pHUDDef[hudElem].getPos(pos);
    pHUDDef[hudElem].getScale(scale);
    if (pScale != 0) {
        scale.x *= pScale->x;
        scale.y *= pScale->y;
    }
    pFont->setScale(scale);
    pFont->textExtent(pText, &extent, false);
    int elemPivotX = pivotX == kPivotFromDef ? pHUDDef[hudElem].pivotX : pivotX;
    int elemPivotY = pivotY == kPivotFromDef ? pHUDDef[hudElem].pivotY : pivotY;
    size.x = extent.W;
    size.y = extent.H;
    calcElemPos(outPos, pos, size, one, elemPivotX, elemPivotY, reflect);
    if (pOffset != 0) {
        outPos.x += pOffset->x;
        outPos.y += pOffset->y;
    }
    if (pRect != 0) {
        pRect->X = outPos.x;
        pRect->Y = outPos.y;
        pRect->W = extent.W;
        pRect->H = extent.H;
    }
    if (pColour == 0)
        pHUDDef[hudElem].getColour(colour);
    else
        colour = *pColour;
    tARGB shadowColour(colour.A, 0.0f, 0.0f, 0.0f);
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[hudElem].layer);
    pFont->setColor(colour);
    pFont->setShadowColour(shadowColour);
    pFont->text1(outPos.x, outPos.y, pText);
    pFont->setShadowColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    pFont->setScale(one);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderText__13cOVStateHUD1PP5cFontPC7tHUDDefiifPCUsiPC8t2VectorT8PC5tARGBP5tRectii);
#ifdef SKIP_ASM
// (Nothing calls this one.)
void cOVStateHUD1P::renderText(cFont* pFont, const tHUDDef* pHUDDef, int hudElem0, int hudElem1, float animFrame,
                               const unsigned short* pText, int reflect, const t2Vector* pScale,
                               const t2Vector* pOffset, const tARGB* pColour, tRect* pRect, int pivotX, int pivotY)
{
    t2Vector one(1.0f, 1.0f);
    tRect extent;
    t2Vector pos0;
    t2Vector scale0;
    t2Vector pos1;
    t2Vector scale1;
    t2Vector outPos0;
    t2Vector outPos1;
    t2Vector size0;
    t2Vector size1;
    pFont->setScale(one);
    pFont->textExtent(pText, &extent, false);
    pHUDDef[hudElem0].getPos(pos0);
    pHUDDef[hudElem0].getScale(scale0);
    if (pScale != 0) {
        scale0.x *= pScale->x;
        scale0.y *= pScale->y;
    }
    pHUDDef[hudElem1].getPos(pos1);
    pHUDDef[hudElem1].getScale(scale1);
    if (pScale != 0) {
        scale1.x *= pScale->x;
        scale1.y *= pScale->y;
    }
    size0.x = extent.W * scale0.x;
    size0.y = extent.H * scale0.y;
    size1.x = extent.W * scale1.x;
    size1.y = extent.H * scale1.y;
    char pivotX0 = pivotX == kPivotFromDef ? pHUDDef[hudElem0].pivotX : pivotX;
    char pivotY0 = pivotY == kPivotFromDef ? pHUDDef[hudElem0].pivotY : pivotY;
    char pivotX1 = pivotX == kPivotFromDef ? pHUDDef[hudElem1].pivotX : pivotX;
    char pivotY1 = pivotY == kPivotFromDef ? pHUDDef[hudElem1].pivotY : pivotY;
    calcElemPos(outPos0, pos0, size0, one, pivotX0, pivotY0, reflect);
    calcElemPos(outPos1, pos1, size1, one, pivotX1, pivotY1, reflect);
    t2Vector scale = (scale1 - scale0) * animFrame + scale0;
    t2Vector pos = (outPos1 - outPos0) * animFrame + outPos0;
    if (pOffset != 0) {
        pos.x += pOffset->x;
        pos.y += pOffset->y;
    }
    if (pRect != 0) {
        pRect->X = pos.x;
        pRect->Y = pos.y;
        pRect->W = extent.W * scale.x;
        pRect->H = extent.H * scale.y;
    }
    tARGB colour;
    if (pColour == 0) {
        t4Vector colour0;
        t4Vector colour1;
        pHUDDef[hudElem0].getColour(colour0);
        pHUDDef[hudElem1].getColour(colour1);
        colour1.w = 0.0f;
        t4Vector blend = (colour1 - colour0) * animFrame + colour0;
        colour = tARGB(blend.w, blend.x, blend.y, blend.z);
    } else {
        colour = *pColour;
        colour.A *= 1.0f - animFrame;
    }
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[kHUD_Time].layer);
    pFont->setColor(colour);
    pFont->setScale(scale);
    pFont->text1(pos.x, pos.y, pText);
    pFont->setScale(one);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderMultiText__13cOVStateHUD1PP5cFontPC7tHUDDefiPCciP5tRect);
#ifdef SKIP_ASM
/**
 * Draws a text in lines no wider than its element. @p pRect gets its place.
 *
 * (The buffer has five lines and nothing stops a sixth. The lines are cut in mpFEFont, whatever @p pFont is.)
 */
void cOVStateHUD1P::renderMultiText(cFont* pFont, const tHUDDef* pHUDDef, int hudElem, const char* pText,
                                    int reflect, tRect* pRect)
{
    t2Vector size;
    t2Vector pos;
    t2Vector scale;
    char lines[kMaxLines][kMaxLineLength];
    tARGB colour;
    int numLines = 0;
    pHUDDef[hudElem].getSize(size, 0);
    pHUDDef[hudElem].getPos(pos);
    pHUDDef[hudElem].getScale(scale);
    mpFEFont->setScale(scale);
    const char* pRemaining = pText;
    while (pRemaining != 0) {
        pRemaining = mpFEFont->textSmartLimit(pRemaining, lines[numLines], kMaxLineLength, size.x);
        numLines++;
    }
    pHUDDef[hudElem].getColour(colour);
    pFont->setColor(colour);
    float numLinesFloat = (float)numLines;
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[hudElem].layer);
    float lineHeight = pFont->getMaxCharHeight() * scale.y;
    float height = lineHeight * numLinesFloat;
    float y = calcElemPosY(pos.y, height, 1.0f, pHUDDef[hudElem].pivotY);
    if (pRect != 0) {
        pRect->X = 65536.0f;
        pRect->Y = y;
        pRect->W = 0.0f;
        pRect->H = height;
    }
    for (int i = 0; i < numLines; i++) {
        float width = pFont->textExtent(lines[i]);
        float x = calcElemPosX(pos.x, width, 1.0f, pHUDDef[hudElem].pivotX, reflect);
        pFont->text(x, y, lines[i]);
        if (pRect != 0) {
            if (x < pRect->X)
                pRect->X = x;
            if (pRect->W < width)
                pRect->W = width;
        }
        y += lineHeight;
    }
    pFont->setScale(t2Vector(1.0f, 1.0f));
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderMultiText__13cOVStateHUD1PP5cFontPC7tHUDDefiPCUsiP5tRect);
#ifdef SKIP_ASM
/** (The lines are as wide as element 29's, not as @p hudElem's: retail's mistake.) */
void cOVStateHUD1P::renderMultiText(cFont* pFont, const tHUDDef* pHUDDef, int hudElem, const unsigned short* pText,
                                    int reflect, tRect* pRect)
{
    t2Vector size;
    t2Vector pos;
    t2Vector scale;
    unsigned short lines[kMaxLines][kMaxLineLength];
    tARGB colour;
    int numLines = 0;
    pHUDDef[kHUD_Trick].getSize(size, 0);
    pHUDDef[hudElem].getPos(pos);
    pHUDDef[hudElem].getScale(scale);
    mpFEFont->setScale(scale);
    const unsigned short* pRemaining = pText;
    while (pRemaining != 0) {
        pRemaining = mpFEFont->textSmartLimit(pRemaining, lines[numLines], kMaxLineLength, size.x);
        numLines++;
    }
    pHUDDef[hudElem].getColour(colour);
    pFont->setColor(colour);
    float numLinesFloat = (float)numLines;
    GrMan->SetDrawLayer((eGMDrawLayer)pHUDDef[hudElem].layer);
    float lineHeight = pFont->getMaxCharHeight() * scale.y;
    float height = lineHeight * numLinesFloat;
    float y = calcElemPosY(pos.y, height, 1.0f, pHUDDef[hudElem].pivotY);
    if (pRect != 0) {
        pRect->X = 65536.0f;
        pRect->Y = y;
        pRect->W = 0.0f;
        pRect->H = height;
    }
    for (int i = 0; i < numLines; i++) {
        float width = pFont->textExtent(lines[i]);
        float x = calcElemPosX(pos.x, width, 1.0f, pHUDDef[hudElem].pivotX, reflect);
        pFont->text1(x, y, lines[i]);
        if (pRect != 0) {
            if (x < pRect->X)
                pRect->X = x;
            if (pRect->W < width)
                pRect->W = width;
        }
        y += lineHeight;
    }
    pFont->setScale(t2Vector(1.0f, 1.0f));
}
#endif
