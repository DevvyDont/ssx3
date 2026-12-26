#include "common.h"
#include "bx/appman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/file.h"
#include "ealib/mem.h"
#include "ealib/shape.h"
#include "render/ps2graphicsman.h"
#include "visualfx/crowdanim2d.h"

//100%
INCLUDE_ASM("visualfx/crowdrender2d", __14cCrowdRender2D);
#ifdef SKIP_ASM
cCrowdRender2D::cCrowdRender2D()
{
    init();
}
#endif

//100%
INCLUDE_ASM("visualfx/crowdrender2d", _$_14cCrowdRender2D);
#ifdef SKIP_ASM
cCrowdRender2D::~cCrowdRender2D()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("visualfx/crowdrender2d", init__14cCrowdRender2D);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cCrowdRender2D::init()
{
    m_pShpFile = (char*)FILE_load("data/textures/crwd.ssh", 0x5000000);
    for (int i = 0; i < kCAnim_Num; i++) {
        for (int j = 0; j < mAnimTable[i].iNumFrame; j++) {
            SHAPE* shape = SHAPE_locate((SHAPEFILE*)m_pShpFile, mAnimTable[i].sFrames[j]);
            mAnimTable[i].pShpFrames[j] = shape;
            mAnimTable[i].iTexID[j] =
                cGraphicsMan_TheGraphicsMan->AddTexture(shape, mAnimTable[i].sFrames[j], GM_TEXTYPE_DYNAMIC, 0, -1);
        }
    }
    SHAPE* first = mAnimTable[kCA_Cheer].pShpFrames[0];
    m_iWidth = first->width;
    m_iHeight = first->height;
    m_uiType = first->type;
}
#endif

//100%
INCLUDE_ASM("visualfx/crowdrender2d", purge__14cCrowdRender2D);
#ifdef SKIP_ASM
void cCrowdRender2D::purge()
{
    for (int i = 0; i < kCAnim_Num; i++) {
        for (int j = 0; j < mAnimTable[i].iNumFrame; j++) {
            cGraphicsMan_TheGraphicsMan->RemoveTexture(mAnimTable[i].iTexID[j]);
        }
    }
    MEM_free(m_pShpFile);
}
#endif

//100%
INCLUDE_ASM("visualfx/crowdrender2d", constructCrowdAnim2D__14cCrowdRender2D);
#ifdef SKIP_ASM
cCrowdAnim2D* cCrowdRender2D::constructCrowdAnim2D()
{
    return new ("cCrowdAnim2D", 0x20000000, 0) cCrowdAnim2D(this);
}
#endif

//100%
INCLUDE_ASM("visualfx/crowdrender2d", __12cCrowdAnim2DP14cCrowdRender2D);
#ifdef SKIP_ASM
cCrowdAnim2D::cCrowdAnim2D(cCrowdRender2D* pCR2D)
{
    m_pCR2D = pCR2D;
    m_CurrentPlayType = kAT_CycLoop;
    m_CurrentAnimation = kCA_Cheer;
    m_iCurrentFrame = 0;
    m_iCurrentFrameTexID = pCR2D->getAnimFramTexID(kCA_Cheer, 0);
    m_TargetState = kCState_Default;
    m_iLastTick = cAppMan_TheAppMan->Tick;
    m_iUpdateTick = 3;
}
#endif

//100%
INCLUDE_ASM("visualfx/crowdrender2d", advanceFrame__12cCrowdAnim2DiiR13eAnimPlayType);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int cCrowdAnim2D::advanceFrame(int iCurrFrame, int iNumFrame, eAnimPlayType& PlayType)
{
    switch (PlayType) {
    case kAT_Fwd:
        iCurrFrame++;
        if (iCurrFrame >= iNumFrame) {
            iCurrFrame = iNumFrame - 1;
        }
        break;
    case kAT_Bck:
        iCurrFrame--;
        if (iCurrFrame < 0) {
            iCurrFrame = 0;
        }
        break;
    case kAT_CycF:
        if (iNumFrame == 1) {
            break;
        }
        iCurrFrame++;
        if (iCurrFrame >= iNumFrame) {
            PlayType = kAT_CycB;
            iCurrFrame = iNumFrame - 2;
        }
        break;
    case kAT_CycB:
        if (iNumFrame == 1) {
            break;
        }
        iCurrFrame--;
        if (iCurrFrame < 0) {
            PlayType = kAT_CycF;
            iCurrFrame = 1;
        }
        break;
    case kAT_CycLoop:
        if (iNumFrame == 1) {
            break;
        }
        iCurrFrame++;
        if (iCurrFrame >= iNumFrame) {
            iCurrFrame = 0;
        }
        break;
    }
    return iCurrFrame;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/crowdrender2d", update__12cCrowdAnim2D);
#ifdef SKIP_ASM
void cCrowdAnim2D::update()
{
    int iTick = cAppMan_TheAppMan->Tick;
    if (iTick - m_iLastTick < m_iUpdateTick) {
        return;
    }
    m_iLastTick = iTick;
    tAnimState& state =
        cCrowdRender2D::mAnimStateMap[m_CurrentAnimation][cCrowdRender2D::mTargetAnimCrowdState[m_TargetState]];
    if (state.Anim == m_CurrentAnimation) {
        m_iCurrentFrame = advanceFrame(m_iCurrentFrame, m_pCR2D->getNumAnimFrame(state.Anim), m_CurrentPlayType);
    } else {
        switch (state.EType) {
        case kAE_First: {
            eAnimPlayType& PlayType = m_CurrentPlayType;
            if (PlayType == kAT_Fwd) {
                PlayType = kAT_Bck;
            }
            if (m_iCurrentFrame == 0) {
                m_CurrentAnimation = state.Anim;
                m_CurrentPlayType = state.AType;
                if (m_CurrentPlayType == kAT_Bck) {
                    m_iCurrentFrame = m_pCR2D->getNumAnimFrame(m_CurrentAnimation) - 1;
                } else {
                    m_iCurrentFrame = 0;
                }
            } else {
                m_iCurrentFrame =
                    advanceFrame(m_iCurrentFrame, m_pCR2D->getNumAnimFrame(m_CurrentAnimation), PlayType);
            }
            break;
        }
        case kAE_Last: {
            eAnimPlayType& PlayType = m_CurrentPlayType;
            if (PlayType == kAT_Bck) {
                PlayType = kAT_Fwd;
            }
            int iNumFrame = m_pCR2D->getNumAnimFrame(m_CurrentAnimation);
            if (m_iCurrentFrame == iNumFrame - 1) {
                m_CurrentAnimation = state.Anim;
                m_CurrentPlayType = state.AType;
                if (m_CurrentPlayType == kAT_Bck) {
                    m_iCurrentFrame = m_pCR2D->getNumAnimFrame(m_CurrentAnimation) - 1;
                } else {
                    m_iCurrentFrame = 0;
                }
            } else {
                m_iCurrentFrame = advanceFrame(m_iCurrentFrame, iNumFrame, PlayType);
            }
            break;
        }
        case kAE_Any:
            m_CurrentAnimation = state.Anim;
            m_CurrentPlayType = state.AType;
            m_iCurrentFrame =
                advanceFrame(m_iCurrentFrame, m_pCR2D->getNumAnimFrame(m_CurrentAnimation), m_CurrentPlayType);
            break;
        }
    }
    m_iCurrentFrameTexID = m_pCR2D->getAnimFramTexID(m_CurrentAnimation, m_iCurrentFrame);
}
#endif
