#include "common.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/be.h"
#include "be/beintnetwork.h"
#include "be/beintnewrace.h"
#include "be/belocationid.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/ps2main.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/sectionman.h"
#include "main/ssxapp.h"
#include "render/2drender.h"
#include "render/ps2graphicsman.h"
#include "visualfx/fxloader.h"

//100%
INCLUDE_ASM("visualfx/playerindicatorfx", cPlayerIndicatorFX_cPlayerIndicatorFX);
#ifdef SKIP_ASM
cPlayerIndicatorFX::cPlayerIndicatorFX()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/playerindicatorfx", _$_18cPlayerIndicatorFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cPlayerIndicatorFX::~cPlayerIndicatorFX()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/playerindicatorfx", reset__18cPlayerIndicatorFX);
#ifdef SKIP_ASM
static const float kBeamHeight = 20000.0f;
static const float kBeamTipHeight = 130.0f;     // of each end, where the beam fades out
static const float kBeamWidth = 85.0f;          // to each side
static const float kBeamMinAlpha = 0.5f;
static const float kBeamMaxAlpha = 0.7f;

void cPlayerIndicatorFX::reset()
{
    MinColor = tARGB(kBeamMinAlpha, 1.0f, 0.0f, 0.0f);
    MaxColor = tARGB(kBeamMaxAlpha, 1.0f, 0.7f, 0.7f);
    CurColor = MinColor;
    PulseAng = 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/playerindicatorfx", update__18cPlayerIndicatorFX);
#ifdef SKIP_ASM
void cPlayerIndicatorFX::update()
{
    if (!isHuman()) {
        return;
    }
    PulseAng = minradian(PulseAng + kBeamPulseRate * (1.0f / 60.0f));
    float blend = fCos(PulseAng) * 0.5f + 0.5f;
    CurColor.A = blend * MinColor.A + (1.0f - blend) * MaxColor.A;
    CurColor.R = blend * MinColor.R + (1.0f - blend) * MaxColor.R;
    CurColor.G = blend * MinColor.G + (1.0f - blend) * MaxColor.G;
    CurColor.B = blend * MinColor.B + (1.0f - blend) * MaxColor.B;
}
#endif

//100%
INCLUDE_ASM("visualfx/playerindicatorfx", render__18cPlayerIndicatorFX);
#ifdef SKIP_ASM
// Only another player's rider is marked: in split screen in the other view, and in an online race. Alone, it is the
// rival of a challenge in the backcountry.
static inline int needsIndicator(cPlayerIndicatorFX* rider)
{
    int show = 0;
    if (SSXApp->Game->AI->NumberOfPlayersAllocated >= 2) {
        if (rider->isHuman()) {
            cGameViewMan* views = SSXApp->Game->ViewMan;
            if (views->m_uiNumView >= 2) {
                show = (int)views->m_uiCurrentView != rider->mViewIndex;
            }
        }
        SSXApp->BE->getInterface(kInt_Network);
        if (cBENetworkInterface_networkOpt.bIsNetworkGame) {
            show = rider->mIsLocal == 0;
        }
    } else if (!rider->isHuman()) {
        cBE::getBE()->getInterface(kInt_Newrace);
        int event = cBENewRaceInterface_newRace.cGameEvent;
        if (event == kGAMEEVENT_RIVALTIME || event == kGAMEEVENT_RIVALPOINTS) {
            int location = SSXApp->Game->SectionMan->mBELocationID;
            if (location >= kLOCATION_ABC1 && location <= kLOCATION_EBC3) show = 1;
        }
    }
    if (rider->mIsInNIS) {
        show = 0;
    }
    return show;
}

// Draws the beam of light over the rider's head, facing the camera.
void cPlayerIndicatorFX::render()
{
    if (!needsIndicator(this)) {
        return;
    }
    GrMan->PushDrawState();
    GrMan->SetDefaultDrawState();
    GrMan->SetDepthMask(1);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE, 0);
    GrMan->SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    GrMan->SetDrawLayer(GM_DRAWLAYER_FX);
    GrMan->SetTexture(GrMan->getEffectTexMap(kEffectTex_Beam), 0);

    const t4Matrix& view = *GrMan->GetView();
    t4Vector right(view.row[0].x, view.row[1].x, view.row[2].x, 0.0f);
    t4Vector up(view.row[0].y, view.row[1].y, view.row[2].y, 0.0f);
    const t4Vector& bottom = mAnimModel->getBonePosition(mBoneHead);
    t4Vector top = bottom + up * (kBeamHeight + 2.0f * kBeamTipHeight);
    t4Vector upper = bottom + up * (kBeamHeight + kBeamTipHeight);
    t4Vector lower = bottom + up * kBeamTipHeight;
    t4Vector side = right * kBeamWidth;
    tARGB clear(0.0f, CurColor.R, CurColor.G, CurColor.B);
    tBxVertex vertices[8];
    SetVertex(vertices[0], 0.0f, 1.0f, clear, bottom - side);
    SetVertex(vertices[1], 1.0f, 1.0f, clear, bottom + side);
    SetVertex(vertices[2], 0.0f, 0.0f, CurColor, lower - side);
    SetVertex(vertices[3], 1.0f, 0.0f, CurColor, lower + side);
    SetVertex(vertices[4], 0.0f, 1.0f, CurColor, upper - side);
    SetVertex(vertices[5], 1.0f, 1.0f, CurColor, upper + side);
    SetVertex(vertices[6], 0.0f, 0.0f, clear, top - side);
    SetVertex(vertices[7], 1.0f, 0.0f, clear, top + side);
    GrMan->RenderTriStrip(8, vertices, 0);
    GrMan->PopDrawState();
}
#endif
