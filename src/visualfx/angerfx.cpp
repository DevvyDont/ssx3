#include "common.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/beintaggression.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "mem/memfill.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/2drender.h"
#include "render/ps2graphicsman.h"
#include "replay/replay.h"
#include "visualfx/fxloader.h"

//100%
INCLUDE_ASM("visualfx/angerfx", cAngerFX_cAngerFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cAngerFX::cAngerFX()
{
    mSigns = new ("cAngerFX", 0, 0) tAngerSign[kNumSigns];
    clearViewState();
}
#endif

//100%
INCLUDE_ASM("visualfx/angerfx", _$_8cAngerFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cAngerFX::~cAngerFX()
{
    if (mSigns != 0) cMemMan_free(mSigns);
}
#endif

//100%
INCLUDE_ASM("visualfx/angerfx", clearViewState__8cAngerFX);
#ifdef SKIP_ASM
void cAngerFX::clearViewState()
{
    MEM_fill(mSigns, 0, kNumSigns * sizeof(tAngerSign));
}
#endif

//100%
INCLUDE_ASM("visualfx/angerfx", update__8cAngerFX);
#ifdef SKIP_ASM
// Works out for each player how angry this rider is with the rider the player looks at, and the sign that shows it.
void cAngerFX::update()
{
    if (isHuman()) {
        return;
    }
    for (unsigned int i = 0; i < SSXApp->getGame()->getViewMan()->getNumView(); i++) {
        cGame* game = SSXApp->Game;
        cRider* other = game->ViewMan->PlayerCamera[i]->ChaseController->Target->Rider;
        if (other == 0) {
            continue;
        }
        tAngerSign* sign = &mSigns[i];
        if (mIsInNIS) {
            sign->level = 0.0f;
            return;
        }
        if (game->Replay->isPlayback()) {
            sign->level = 0.0f;
            return;
        }
        int aggression = cBEAggressionInterface_getThis()->getAggression(getAIIndex(), other->getAIIndex());
        int oldAggression = sign->aggression;
        sign->aggression = aggression;
        if (aggression >= 4) {
            sign->colour = aggression4Colour;
        } else if (aggression >= 3) {
            sign->colour = aggression3Colour;
        } else if (aggression >= 2) {
            sign->colour = aggression2Colour;
        } else {
            sign->colour = aggressionLowColour;
        }
        if (aggression >= 2) {
            sign->level = rateslide(sign->level, 1.0f, 0.10000001f);
        } else {
            sign->level = rateslide(sign->level, 0.0f, 1.0f / 15.0f);
        }
        sign->colour.A = sign->level * 0.8f;

        if (sign->changePulse > 0 || oldAggression != aggression) {
            sign->changePulse++;
            sign->changePulse %= kChangeFrames;
        }
        if (sign->furyPulse > 0 || (aggression >= 4 && sign->changePulse == 0)) {
            sign->furyPulse++;
            sign->furyPulse %= kFuryFrames;
        }
        if (sign->risePulse > 0 || oldAggression < aggression) {
            if (oldAggression < aggression) {
                sign->risePulse = 0;
            }
            sign->risePulse++;
            sign->risePulse %= kRiseFrames;
            if (sign->changePulse > 0 || sign->furyPulse > 0) {
                sign->risePulse = 0;
            }
        }
        float level = sign->level;
        float width = level * kChangeWidth[sign->changePulse] * kFuryWidth[sign->furyPulse] *
                      kRiseWidth[sign->risePulse];
        float height = level * kChangeHeight[sign->changePulse] * kFuryHeight[sign->furyPulse] *
                       kRiseHeight[sign->risePulse];
        sign->width = width;
        sign->height = height;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/angerfx", render__8cAngerFX);
#ifdef SKIP_ASM
// Draws the sign over the rider's head, facing the camera. It grows with the distance, to stay readable, and fades out
// from 1500 to 2000 units away.
void cAngerFX::render()
{
    if (isHuman()) {
        return;
    }
    float fade = 1.0f;
    tAngerSign* sign = &mSigns[SSXApp->Game->ViewMan->m_uiCurrentView];
    if (sign->level == 0.0f) {
        return;
    }
    const t4Matrix& view = *GrMan->GetView();
    t4Vector head = mAnimModel->getBonePosition(mBoneHead);
    t4Vector headInView = view * head;
    float distance = headInView.z;
    if (distance <= 0.0f || 2000.0f <= distance) {
        return;
    }
    float distanceScale = distance * 0.003f;
    float width = sign->width + distanceScale;
    float height = sign->height + distanceScale;
    if (1500.0f < distance) {
        fade = (2000.0f - distance) * (1.0f / 500.0f);
    }
    t4Vector right(view.row[0].x, view.row[1].x, view.row[2].x, 0.0f);
    t4Vector up(view.row[0].y, view.row[1].y, view.row[2].y, 0.0f);
    t4Vector bottom = head + up * 35.0f;
    t4Vector top = bottom + up * (height * 18.0f);
    t4Vector side = right * (width * 9.0f);

    GrMan->PushDrawState();
    GrMan->SetDefaultDrawState();
    GrMan->SetDepthMask(1);
    GrMan->SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    GrMan->SetDrawLayer(GM_DRAWLAYER_FX);
    GrMan->SetTexture(GrMan->getEffectTexMap(kEffectTex_Exclamation), 0);

    tARGB colour = sign->colour;
    colour.A *= fade;
    tBxVertex vertices[4];
    SetVertex(vertices[0], 0.0f, 1.0f, colour, bottom - side);
    SetVertex(vertices[1], 1.0f, 1.0f, colour, bottom + side);
    SetVertex(vertices[2], 0.0f, 0.0f, colour, top - side);
    SetVertex(vertices[3], 1.0f, 0.0f, colour, top + side);
    GrMan->RenderTriStrip(4, vertices, 0);
    GrMan->PopDrawState();
}
#endif
