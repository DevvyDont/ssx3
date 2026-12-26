#include "common.h"
#include "ai/rider.h"
#include "animation/animmodel.h"
#include "bx/math3d.h"
#include "bx/matrixvu.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ferider.h"
#include "render/particle.h"
#include "units.h"
#include "util/objectinterface.h"
#include "visualfx/attachedemitterfx.h"
#include "visualfx/fxrand.h"

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", __23cAttachedDynamicEmitter);
#ifdef SKIP_ASM
cAttachedDynamicEmitter::cAttachedDynamicEmitter() : mBoneIndex(0), mStopped(0), mPhase(0.0f)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", _$_23cAttachedDynamicEmitter);
#ifdef SKIP_ASM
cAttachedDynamicEmitter::~cAttachedDynamicEmitter()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", loadEmitterTypes__18cAttachedEmitterFX);
#ifdef SKIP_ASM
void cAttachedEmitterFX::loadEmitterTypes()
{
    mEmitterDataArray = (tAttachedEmitterTypeData*)operator_new(kNumEmitterTypes * sizeof(tAttachedEmitterTypeData),
                                                                "AttachedEmitterTypeData", 0, 0);
    fillEmitterTypes0To9();
    fillEmitterTypes10To19();
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", freeEmitterTypes__18cAttachedEmitterFX);
#ifdef SKIP_ASM
void cAttachedEmitterFX::freeEmitterTypes()
{
    freeEmitterTypes0To9();
    freeEmitterTypes10To19();
    if (mEmitterDataArray != 0) {
        cMemMan_free(mEmitterDataArray);
    }
    mEmitterDataArray = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", __18cAttachedEmitterFXP6cRider);
#ifdef SKIP_ASM
cAttachedEmitterFX::cAttachedEmitterFX(cRider* rider)
{
    mModel = 0;
    mFERider = 0;
    mRider = rider;
    init();
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", __18cAttachedEmitterFXP8cFERider);
#ifdef SKIP_ASM
// For a rider of the front end.
cAttachedEmitterFX::cAttachedEmitterFX(cFERider* feRider)
{
    mModel = 0;
    mRider = 0;
    mFERider = feRider;
    init();
    clearDisableSnowTrailSpray();
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", init__18cAttachedEmitterFX);
#ifdef SKIP_ASM
void cAttachedEmitterFX::init()
{
    if (mInstanceCount == 0) {
        loadEmitterTypes();
    }
    mInstanceCount++;
    for (int i = kMaxEmitters - 1; i >= 0; i--) {
        mEmitters[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", _$_18cAttachedEmitterFX);
#ifdef SKIP_ASM
cAttachedEmitterFX::~cAttachedEmitterFX()
{
    mInstanceCount--;
    if (mInstanceCount == 0) {
        freeEmitterTypes();
    }
    for (int i = 0; i < kMaxEmitters; i++) {
        delete mEmitters[i];
        mEmitters[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", setModel__18cAttachedEmitterFXP10cAnimModel);
#ifdef SKIP_ASM
void cAttachedEmitterFX::setModel(cAnimModel* model)
{
    mModel = model;
    mBonesLookedUp = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", clearDisableSnowTrailSpray__18cAttachedEmitterFX);
#ifdef SKIP_ASM
void cAttachedEmitterFX::clearDisableSnowTrailSpray()
{
    mDisableSnowTrailSpray = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", update__18cAttachedEmitterFX);
#ifdef SKIP_ASM
// FAKEMATCH: halfBoard is set in both arms, so that the compiler loads the constant in each, as retail does; with
// `+ 75.0f` and `- 75.0f` it loads it once, before the loop.
// Moves the emitters along with their bones. Whether one emits goes by the rider's speed, by chance, and by a pulse
// that comes and goes.
void cAttachedEmitterFX::update()
{
    if (!mBonesLookedUp) {
        lookUpBones();
    }
    t4Vector velocity = t4vect_Zero;
    mDisableSnowTrailSpray = 0;
    t4Vector normal(0.0f, 0.0f, 1.0f, 1.0f);
    if (mRider != 0) {
        velocity = *mRider->getVelocity();
        normal = t4Vector(mRider->mGroundNormal);
    }
    float speed = Vec4Length(velocity);
    for (int i = 0; i < kMaxEmitters; i++) {
        int emit = 0;
        if (mEmitters[i] == 0) continue;
        const tAttachedEmitterTypeData* type = mEmitters[i]->mTypeData;
        if (!mEmitters[i]->mStopped && kph2cps(type->minSpeed) <= speed && speed <= kph2cps(type->maxSpeed)) {
            emit = 1;
        }
        if (type->chance < 0.99f && type->chance < FXRand()) {
            emit = 0;
        }
        if (type->pulse < 0.99f) {
            mEmitters[i]->mPhase += type->pulseRate * (1.0f / 60.0f);
            if (mEmitters[i]->mPhase >= 4.0f) {
                mEmitters[i]->mPhase -= 4.0f;
            }
            if (type->pulse < (perlinNoise(3, mEmitters[i]->mPhase) + 1.0f) * 0.5f) {
                emit = 0;
            }
        }

        t4Vector position = mModel->getBonePosition(mBoneIndices[mEmitters[i]->mBoneIndex]);
        {
            // from the bone, in its own axes
            t4Vector offset(type->offX, type->offY, type->offZ, 1.0f);
            int attachPoint = mEmitters[i]->mBoneIndex;
            float halfBoard;
            if (attachPoint == kAttach_BoardLength) {
                mDisableSnowTrailSpray = 1;
                offset.x += FXRand(-85.0f, 85.0f);
                offset.z += FXRand(-14.0f, 14.0f);
            } else if (attachPoint == kAttach_BoardNose) {
                halfBoard = 75.0f;
                offset.x += halfBoard;
            } else if (attachPoint == kAttach_BoardTail) {
                halfBoard = 75.0f;
                offset.x -= halfBoard;
            }
            offset.x *= mModel->ScaleVect.x;
            offset.y *= mModel->ScaleVect.y;
            offset.z *= mModel->ScaleVect.z;
            if (offset.x != 0.0f || offset.y != 0.0f || offset.z != 0.0f) {
                t4MatrixVU bone = mModel->getSkelMatrices()[mBoneIndices[mEmitters[i]->mBoneIndex]];
                bone.row[3] = t4vect_Zero;
                offset = bone * offset;
                position += offset;
            }
        }
        if (emit) {
            t4Vector emitVelocity = velocity * type->velScale + normal * type->nrmScale
                                    + normal * type->nrmSpeedScale * speed;
            if (type->dirX != 0.0f || type->dirY != 0.0f || type->dirZ != 0.0f) {
                t4MatrixVU bone = mModel->getSkelMatrices()[mBoneIndices[mEmitters[i]->mBoneIndex]];
                bone.row[3] = t4vect_Zero;
                t4Vector direction(type->dirX, type->dirY, type->dirZ, 1.0f);
                direction = bone * direction;
                emitVelocity += direction;
            }
            mEmitters[i]->updateBASE(&position, &emitVelocity, 1, 1.0f / 60.0f);
        } else {
            mEmitters[i]->updateBASE(&position, 0, 0, 1.0f / 60.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", render__18cAttachedEmitterFX);
#ifdef SKIP_ASM
void cAttachedEmitterFX::render()
{
    for (int i = 0; i < kMaxEmitters; i++) {
        if (mEmitters[i] != 0) {
            int layer = GM_DRAWLAYER_FX;
            if (mFERider != 0) {
                layer = (mFERider->mDrawLayer < 0) ? GM_DRAWLAYER_OVERLAY0 + 13 : mFERider->mDrawLayer + 1;
            }
            if ((mRider != 0 && mRider->mIsOnScreen) || (mFERider != 0 && mFERider->mVisible)) {
                mEmitters[i]->render(layer);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", createEmitter__18cAttachedEmitterFXii);
#ifdef SKIP_ASM
// Puts an emitter of a type at an attach point (eEmitterAttachPoint). Returns its number, -1 if there is no more room.
int cAttachedEmitterFX::createEmitter(int typeIndex, int boneIndex)
{
    for (int i = 0; i < kMaxEmitters; i++) {
        if (mEmitters[i] == 0) {
            mEmitters[i] = new ("cAttachedDynamicEmitter", 0, 0) cAttachedDynamicEmitter;
            mEmitters[i]->mBoneIndex = boneIndex;
            mEmitters[i]->mStopped = 0;
            mEmitters[i]->mTypeData = &mEmitterDataArray[typeIndex];
            mEmitters[i]->setupEmitter(&mEmitters[i]->mTypeData->particle, mEmitters[i]->m_emitter.SeedX0);
            mEmitters[i]->reset();
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", deleteEmitter__18cAttachedEmitterFXi);
#ifdef SKIP_ASM
void cAttachedEmitterFX::deleteEmitter(int idx)
{
    delete mEmitters[idx];
    mEmitters[idx] = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", stopEmitter__18cAttachedEmitterFXi);
#ifdef SKIP_ASM
void cAttachedEmitterFX::stopEmitter(int emitterIndex)
{
    mEmitters[emitterIndex]->mStopped = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", resumeEmitter__18cAttachedEmitterFXi);
#ifdef SKIP_ASM
void cAttachedEmitterFX::resumeEmitter(int emitterIndex)
{
    mEmitters[emitterIndex]->mStopped = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", disableEmitter__18cAttachedEmitterFXi);
#ifdef SKIP_ASM
void cAttachedEmitterFX::disableEmitter(int emitterIndex)
{
    mEmitters[emitterIndex]->m_enabled = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", enableEmitter__18cAttachedEmitterFXi);
#ifdef SKIP_ASM
void cAttachedEmitterFX::enableEmitter(int emitterIndex)
{
    mEmitters[emitterIndex]->m_enabled = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/attachedemitterfx", lookUpBones__18cAttachedEmitterFX);
#ifdef SKIP_ASM
void cAttachedEmitterFX::lookUpBones()
{
    mBoneIndices[kAttach_Head] = mModel->getBoneSkelIndex(0, "head");
    mBoneIndices[kAttach_Neck] = mModel->getBoneSkelIndex(0, "neck");
    mBoneIndices[kAttach_UpperSpine] = mModel->getBoneSkelIndex(0, "upperspine");
    mBoneIndices[kAttach_MiddleSpine] = mModel->getBoneSkelIndex(0, "middlespine");
    mBoneIndices[kAttach_LowerSpine] = mModel->getBoneSkelIndex(0, "lowerspine");
    mBoneIndices[kAttach_Hips] = mModel->getBoneSkelIndex(0, "hips");
    mBoneIndices[kAttach_ClavicleLeft] = mModel->getBoneSkelIndex(0, "clavicleleft");
    mBoneIndices[kAttach_BicepLeft] = mModel->getBoneSkelIndex(0, "bicepleft");
    mBoneIndices[kAttach_BicepTwistLeft] = mModel->getBoneSkelIndex(0, "biceptwistleft");
    mBoneIndices[kAttach_ForearmLeft] = mModel->getBoneSkelIndex(0, "forearmleft");
    mBoneIndices[kAttach_HandLeft] = mModel->getBoneSkelIndex(0, "handleft");
    mBoneIndices[kAttach_ClavicleRight] = mModel->getBoneSkelIndex(0, "clavicleright");
    mBoneIndices[kAttach_BicepRight] = mModel->getBoneSkelIndex(0, "bicepright");
    mBoneIndices[kAttach_BicepTwistRight] = mModel->getBoneSkelIndex(0, "biceptwistright");
    mBoneIndices[kAttach_ForearmRight] = mModel->getBoneSkelIndex(0, "forearmright");
    mBoneIndices[kAttach_HandRight] = mModel->getBoneSkelIndex(0, "handright");
    mBoneIndices[kAttach_ThighLeft] = mModel->getBoneSkelIndex(0, "thighleft");
    mBoneIndices[kAttach_ShinLeft] = mModel->getBoneSkelIndex(0, "shinleft");
    mBoneIndices[kAttach_FootLeft] = mModel->getBoneSkelIndex(0, "footleft");
    mBoneIndices[kAttach_ThighRight] = mModel->getBoneSkelIndex(0, "thighright");
    mBoneIndices[kAttach_ShinRight] = mModel->getBoneSkelIndex(0, "shinright");
    mBoneIndices[kAttach_FootRight] = mModel->getBoneSkelIndex(0, "footright");
    mBoneIndices[kAttach_Board] = mModel->getBoneSkelIndex(1, "board_childg");
    mBoneIndices[kAttach_BoardNose] = mModel->getBoneSkelIndex(1, "board_childg");
    mBoneIndices[kAttach_BoardTail] = mModel->getBoneSkelIndex(1, "board_childg");
    mBoneIndices[kAttach_BoardLength] = mModel->getBoneSkelIndex(1, "board_childg");
    for (int i = 0; i < kNumAttachPoints; i++) {
        // empty in retail; EA's debug build may have checked each bone here
    }
    mBonesLookedUp = 1;
}
#endif
