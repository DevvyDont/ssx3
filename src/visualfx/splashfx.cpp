#include "common.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "camera/camera.h"
#include "bx/mathconst.h"
#include "eefpu.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "placementnew.h"
#include "render/ps2graphicsman.h"
#include "units.h"
#include "visualfx/fxloader.h"
#include "visualfx/fxrand.h"
#include "visualfx/renderstateman.h"
#include "visualfx/splashfx.h"
#include "visualfx/visualeffectsman.h"

#ifdef SKIP_ASM
static const float kSplashScreenWidth = 640.0f;
static const float kSplashScreenHeight = 480.0f;
static const float kUpdateTime = 1.0f / 60.0f;
// The camera's speed, in km/h, at which it pushes what is on the lens off the most.
static const float kMaxPushOffVelocity = 120.0f;
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", __5tDrop);
#ifdef SKIP_ASM
tDrop::tDrop()
{
    mActive = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", init__5tDropG8t2VectorRC8t2Vector);
#ifdef SKIP_ASM
void tDrop::init(t2Vector basePosition, const t2Vector& maxSize)
{
    float maxHeight = maxSize.y;
    float maxWidth = maxSize.x;
    float width = FXRand(cSplashToggles::DropMinSize(), maxWidth);
    float height = bracket(cSplashToggles::DropMinSize(),
                           width + FXRand(-cSplashToggles::DropMaxWidthHeightDifference(),
                                          cSplashToggles::DropMaxWidthHeightDifference()),
                           maxHeight);
    mAge = 0.0f;
    mDeath = FXRand(cSplashToggles::DropMinLifeSpan(), cSplashToggles::DropMaxLifeSpan());
    mActive = 1;
    mSize = t2Vector(width, height);
    mPosition = basePosition;
    mVelocity = t2vect_Zero[0];
    mRotation = FXRand() * 360.0f;
    mRotationChangeOverLifetime =
        FXRand(-cSplashToggles::DropMaxRotationChange(), cSplashToggles::DropMaxRotationChange());
    float tint = FXRand();
    mColour = cSplashToggles::DropTintMin() * (1.0f - tint) + cSplashToggles::DropTintMax() * tint;
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", update__5tDropf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// A drop trembles, grows, and is driven outwards when the camera is fast.
void tDrop::update(float cameraSpeed)
{
    mAge += kUpdateTime;
    mVelocity.X() += FXRand(cSplashToggles::DropMinVelocityJiggleX(),
                                 cSplashToggles::DropMaxVelocityJiggleX());
    mVelocity.Y() += FXRand(cSplashToggles::DropMinVelocityJiggleY(),
                                 cSplashToggles::DropMaxVelocityJiggleY());
    t2Vector outwards = !(mPosition - kSplashScreenCenter);
    float push = bracket(0.0f, (cameraSpeed - cSplashToggles::MinVelocityForPushoff()) /
                                   (kMaxPushOffVelocity - cSplashToggles::MinVelocityForPushoff()), 1.0f);
    mVelocity += outwards * push *
                 FXRand(cSplashToggles::DropMinPushOffSpeed(), cSplashToggles::DropMaxPushOffSpeed());
    float speed = ~mVelocity;
    mSize.X() += FXRand(cSplashToggles::DropMinSizeGrowth(), cSplashToggles::DropMaxSizeGrowth());
    mSize.Y() += FXRand(cSplashToggles::DropMinSizeGrowth(), cSplashToggles::DropMaxSizeGrowth());
    float maxSpeed = cSplashToggles::DropMaxVelocity();
    if (speed > maxSpeed) {
        mVelocity = !mVelocity * maxSpeed;
    }
    mPosition += t2Vector(FXRand(mVelocity.X() * cSplashToggles::DropMinVelocityUsage(),
                                 mVelocity.X() * cSplashToggles::DropMaxVelocityUsage()),
                          FXRand(mVelocity.Y() * cSplashToggles::DropMinVelocityUsage(),
                                 mVelocity.Y() * cSplashToggles::DropMaxVelocityUsage()));
    if (mAge >= mDeath || mPosition.x + mSize.x <= 0.0f || kSplashScreenWidth <= mPosition.x - mSize.x ||
        mPosition.y + mSize.y <= 0.0f || kSplashScreenHeight <= mPosition.y - mSize.y) {
        mActive = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", render__5tDropR8t2Vector);
#ifdef SKIP_ASM
// The function's static locals and g++'s flags for them, written out.
extern t2Vector tDrop_render_uv0;
extern int tDrop_render_uv0InitFlag;
extern t2Vector tDrop_render_uv1;
extern int tDrop_render_uv1InitFlag;

void tDrop::render(t2Vector& offset)
{
    if (!tDrop_render_uv0InitFlag) {
        tDrop_render_uv0InitFlag = 1;
        new (&tDrop_render_uv0) t2Vector(0.0f, 0.0f);
    }
    if (!tDrop_render_uv1InitFlag) {
        tDrop_render_uv1InitFlag = 1;
        new (&tDrop_render_uv1) t2Vector(1.0f, 1.0f);
    }
    float fade = mAge / mDeath;
    tARGB colour = mColour;
    fade = 1.0f - fade * fade;
    colour.A *= fade;
    float rotation = mRotation + mAge / mDeath * mRotationChangeOverLifetime;
    GrMan->SetTexture(GrMan->getEffectTexMap(kEffectTex_IceSmall), 0);
    cGraphicsMan_TheGraphicsMan->DrawRotatedSprite(t4Vector(mPosition + offset, 0.0f, 1.0f), mSize, tDrop_render_uv0,
                                                   tDrop_render_uv1, colour, deg2rad(rotation), 1);
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", __8tCrystal);
#ifdef SKIP_ASM
tCrystal::tCrystal()
{
    mActive = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", init__8tCrystalG8t2Vectori);
#ifdef SKIP_ASM
void tCrystal::init(t2Vector basePosition, int crystalNum)
{
    float width = FXRand(cSplashToggles::CrystalMinSize(), cSplashToggles::CrystalMaxSize());
    float height = bracket(cSplashToggles::CrystalMinSize(),
                           width + FXRand(-cSplashToggles::CrystalMaxWidthHeightDifference(),
                                          cSplashToggles::CrystalMaxWidthHeightDifference()),
                           cSplashToggles::CrystalMaxSize());
    for (int i = 0; i < crystalNum; i++) {
        width *= 0.7f;
        height *= 0.7f;
    }
    mAge = 0.0f;
    mDeath = FXRand(cSplashToggles::CrystalMinLifeSpan(), cSplashToggles::CrystalMaxLifeSpan());
    mActive = 1;
    mSize = t2Vector(width, height);
    mPosition = basePosition;
    mVelocity = t2vect_Zero[0];
    float tint = FXRand();
    mColour = cSplashToggles::CrystalTintMin() * (1.0f - tint) + cSplashToggles::CrystalTintMax() * tint;
    mRotation = FXRand() * 360.0f;
    mRotationChangeOverLifetime =
        FXRand(-cSplashToggles::CrystalMaxRotationChange(), cSplashToggles::CrystalMaxRotationChange());
    mSmallMovementTimeLeft = 0.0f;
    mSmallMovementX = 0.0f;
    mSmallMovementY = 0.0f;
    mNumSpawned = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", update__8tCrystalf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// As a drop, but it drifts one way for a while instead of trembling.
void tCrystal::update(float cameraSpeed)
{
    mSmallMovementTimeLeft -= kUpdateTime;
    mAge += kUpdateTime;
    if (mSmallMovementTimeLeft < 0.0f) {
        mSmallMovementTimeLeft = FXRand(cSplashToggles::CrystalMinJiggleTime(), cSplashToggles::CrystalMaxJiggleTime());
        mSmallMovementX = FXRand(cSplashToggles::CrystalMinVelocityJiggleX(),
                                 cSplashToggles::CrystalMaxVelocityJiggleX());
        mSmallMovementY = FXRand(cSplashToggles::CrystalMinVelocityJiggleY(),
                                 cSplashToggles::CrystalMaxVelocityJiggleY());
    }
    mVelocity.X() += mSmallMovementX;
    mVelocity.Y() += mSmallMovementY;
    t2Vector outwards = !(mPosition - kSplashScreenCenter);
    float push = bracket(0.0f, (cameraSpeed - cSplashToggles::MinVelocityForPushoff()) /
                                   (kMaxPushOffVelocity - cSplashToggles::MinVelocityForPushoff()), 1.0f);
    mVelocity += outwards * push *
                 FXRand(cSplashToggles::CrystalMinPushOffSpeed(), cSplashToggles::CrystalMaxPushOffSpeed());
    float speed = ~mVelocity;
    mSize.X() += FXRand(cSplashToggles::CrystalMinSizeGrowth(), cSplashToggles::CrystalMaxSizeGrowth());
    mSize.Y() += FXRand(cSplashToggles::CrystalMinSizeGrowth(), cSplashToggles::CrystalMaxSizeGrowth());
    float maxSpeed = cSplashToggles::CrystalMaxVelocity();
    if (speed > maxSpeed) {
        mVelocity = !mVelocity * maxSpeed;
    }
    mPosition += mVelocity;
    if (mAge >= mDeath || mPosition.x + mSize.x <= 0.0f || kSplashScreenWidth <= mPosition.x - mSize.x ||
        mPosition.y + mSize.y <= 0.0f || kSplashScreenHeight <= mPosition.y - mSize.y) {
        mActive = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", render__8tCrystalR8t2Vector);
#ifdef SKIP_ASM
// The function's static locals and g++'s flags for them, written out.
extern t2Vector tCrystal_render_uv0;
extern int tCrystal_render_uv0InitFlag;
extern t2Vector tCrystal_render_uv1;
extern int tCrystal_render_uv1InitFlag;

void tCrystal::render(t2Vector& offset)
{
    if (!tCrystal_render_uv0InitFlag) {
        tCrystal_render_uv0InitFlag = 1;
        new (&tCrystal_render_uv0) t2Vector(0.0f, 0.0f);
    }
    if (!tCrystal_render_uv1InitFlag) {
        tCrystal_render_uv1InitFlag = 1;
        new (&tCrystal_render_uv1) t2Vector(1.0f, 1.0f);
    }
    float fade = mAge / mDeath;
    tARGB colour = mColour;
    fade = 1.0f - fade * fade;
    colour.A *= fade;
    GrMan->SetTexture(GrMan->getEffectTexMap(kEffectTex_IceLarge), 0);
    cGraphicsMan_TheGraphicsMan->DrawRotatedSprite(t4Vector(mPosition + offset, 0.0f, 1.0f), mSize, tCrystal_render_uv0,
                                                   tCrystal_render_uv1, colour,
                                                   deg2rad(mRotation + mAge / mDeath * mRotationChangeOverLifetime), 1);
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", __14cSplashManageriUi);
#ifdef SKIP_ASM
cSplashManager::cSplashManager(int bucket, unsigned int viewIndex)
    : cObjNode(bucket), mViewIndex(viewIndex), mNumActiveDrops(0), mNumActiveCrystals(0),
      mLastCameraPositionValid(0), mLastCameraPosition(0.0f, 0.0f, 0.0f, 1.0f), mLastCameraSpeed(0.0f),
      mNumSplashesToAdd(0.0f)
{
    cSplashManager::reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", _$_14cSplashManager);
#ifdef SKIP_ASM
cSplashManager::~cSplashManager()
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/splashfx", AddCrystal__14cSplashManagerRC8t2Vectori);
#ifdef SKIP_ASM
void cSplashManager::AddCrystal(const t2Vector& basePosition, int numCrystalsInGroup)
{
    for (int i = 0; i < numCrystalsInGroup; i++) {
        if (mNumActiveCrystals < cSplashToggles::NumIceCrystals()) {
            t2Vector offset;
            offset.x = FXRand(-cSplashToggles::CrystalGroupSpacingX(), cSplashToggles::CrystalGroupSpacingX());
            offset.y = FXRand(-cSplashToggles::CrystalGroupSpacingY(), cSplashToggles::CrystalGroupSpacingY());
            mCrystalList[mNumActiveCrystals].init(basePosition + offset, i);
            mNumActiveCrystals++;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/splashfx", AddDrop__14cSplashManagerRC8t2VectorT1);
#ifdef SKIP_ASM
void cSplashManager::AddDrop(const t2Vector& basePosition, const t2Vector& maxSize)
{
    if (mNumActiveDrops < cSplashToggles::NumDrops()) {
        mDropList[mNumActiveDrops].init(basePosition, maxSize);
        mNumActiveDrops++;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/splashfx", AddSplashes__14cSplashManager);
#ifdef SKIP_ASM
void cSplashManager::AddSplashes()
{
    float numSplashes = mNumSplashesToAdd;
    int count = (int)numSplashes;
    mNumSplashesToAdd = numSplashes - (float)count;
    while (count > 0) {
        t2Vector position;
        position.x = FXRandTo(kSplashScreenWidth);
        position.y = FXRandTo(kSplashScreenHeight);
        if (FXRand() < cSplashToggles::PercentageIceCrystal()) {
            int numInGroup = cSplashToggles::IceCrystalMinGrouping() +
                             BXrand() % (unsigned int)(cSplashToggles::IceCrystalMaxGrouping() -
                                                       cSplashToggles::IceCrystalMinGrouping());
            if (numInGroup <= 0) numInGroup = 1;
            count -= numInGroup;
            AddCrystal(position, numInGroup);
        } else {
            AddDrop(position, t2Vector(cSplashToggles::DropMaxSize(), cSplashToggles::DropMaxSize()));
            count--;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", reset__14cSplashManager);
#ifdef SKIP_ASM
void cSplashManager::reset()
{
    mLastCameraPositionValid = 0;
    mNumSplashesToAdd = 0.0f;
    mNumActiveDrops = 0;
    mNumActiveCrystals = 0;
    mLastSnowfallIntensity = 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", update__14cSplashManager);
#ifdef SKIP_ASM
void cSplashManager::update()
{
    if (cSplashToggles::Enable() == 0) return;
    cGameViewMan* views = SSXApp->Game->ViewMan;
    if (mViewIndex >= views->m_uiNumView) return;
    t4Vector position = views->PlayerCamera[mViewIndex]->Pose.P;
    if (mLastCameraPositionValid) {
        mLastCameraSpeed = cps2kph(Vec4Length(position - mLastCameraPosition) * 59.999996f);
    } else {
        mLastCameraSpeed = 0.0f;
        mLastCameraPositionValid = 1;
    }
    if (mLastCameraSpeed > 1000.0f) {       // the camera jumped
        reset();
        mLastCameraSpeed = 0.0f;
    }
    mLastCameraPosition = position;
    AddSplashes();

    // The last one takes the place of one that is gone.
    int i = 0;
    while (i < mNumActiveDrops) {
        tDrop* drop = &mDropList[i];
        drop->update(mLastCameraSpeed);
        if (drop->mActive) {
            i++;
        } else {
            mDropList[i] = mDropList[mNumActiveDrops - 1];
            mNumActiveDrops--;
        }
    }

    // Now and then a crystal loses a drop; the more there are, the less often.
    int spawning = -1;
    if (frand() * (float)mNumActiveCrystals / (float)cSplashToggles::NumIceCrystals() <
            cSplashToggles::PercentageIceCrystalSpawnChance() && mNumActiveCrystals > 0) {
        spawning = BXrand() % mNumActiveCrystals;
    }
    i = 0;
    while (i < mNumActiveCrystals) {
        tCrystal* crystal = &mCrystalList[i];
        crystal->update(mLastCameraSpeed);
        if (crystal->mActive) {
            if (spawning == i && mCrystalList[i].mNumSpawned < cSplashToggles::MaxSpawnPerCrystal()) {
                mCrystalList[i].mNumSpawned++;
                t2Vector size = crystal->mSize * 0.6f;
                if (size.x > cSplashToggles::DropMinSize() && size.y > cSplashToggles::DropMinSize()) {
                    AddDrop(mCrystalList[i].mPosition, size);
                }
            }
            i++;
        } else {
            mCrystalList[i] = mCrystalList[mNumActiveCrystals - 1];
            mNumActiveCrystals--;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/splashfx", render__14cSplashManager);
#ifdef SKIP_ASM
void cSplashManager::render()
{
    if (cSplashToggles::Enable() == 0) return;
    if (cSplashToggles::Render() == 0) return;
    if (mViewIndex != SSXApp->Game->ViewMan->m_uiCurrentView) return;
    if (cRenderStateMan::m_indoor) {
        reset();
        return;
    }
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    int i = 0;
    gfx->PushViewport();
    const tRect& window = gfx->GetViewportWindow();
    t2Vector offset(window.X, window.Y);
    gfx->SetViewportOrthographic(0.0f, 0.0f, kSplashScreenWidth, kSplashScreenHeight, 0.0f, 1.0f, 1, 0);
    gfx->PushView();
    gfx->SetView1(t4mat_Identity);
    gfx->PushDrawState();
    gfx->SetDefaultDrawState();
    gfx->SetDrawLayer(GM_DRAWLAYER_SCREENFX);
    gfx->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_NONE, 0);
    gfx->SetAlphaSort(GM_SORT_OPAQUE, 0);
    gfx->SetDepthMask(1);
    for (i = 0; i < mNumActiveDrops; i++) {
        mDropList[i].render(offset);
    }
    for (i = 0; i < mNumActiveCrystals; i++) {
        mCrystalList[i].render(offset);
    }
    gfx->PopDrawState();
    gfx->PopView();
    gfx->PopViewport();
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", ReportImpact__14cSplashManagerfRC8t4Vector);
#ifdef SKIP_ASM
// Something hit the snow: it splashes on the lens of every camera near enough.
void cSplashManager::ReportImpact(float intensity, const t4Vector& position)
{
    for (unsigned int i = 0; i < SSXApp->getGame()->getViewMan()->getNumView(); i++) {
        SSXApp->getGame()->getSplashManager(i)->ReportImpactLocal(intensity, position);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", CameraSnapped__14cSplashManagerP7cCamera);
#ifdef SKIP_ASM
void cSplashManager::CameraSnapped(cCamera* camera)
{
    for (unsigned int i = 0; i < SSXApp->getGame()->getViewMan()->getNumView(); i++) {
        cGame* game = SSXApp->Game;
        if (camera == game->ViewMan->PlayerCamera[i]) {
            if (game->getSplashManager(i) != 0) {
                SSXApp->Game->getSplashManager(i)->reset();
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", ReportImpactLocal__14cSplashManagerfRC8t4Vector);
#ifdef SKIP_ASM
void cSplashManager::ReportImpactLocal(float intensity, const t4Vector& position)
{
    float nearness = 1.0f - Vec4Length(mLastCameraPosition - position) / cSplashToggles::FarthestImpactDistance();
    if (nearness > 0.0f && mLastSnowfallIntensity > cSplashToggles::MinimumSnowfallForImpacts()) {
        float lowest = cSplashToggles::LowestImpactItensity();
        float strength = bracket(0.0f, (cps2kph(intensity) - lowest) / (kMaxPushOffVelocity - lowest), 1.0f);
        mNumSplashesToAdd += nearness * strength * cSplashToggles::ImpactMultiplier();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/splashfx", ReportSnowfall__14cSplashManagerf);
#ifdef SKIP_ASM
// Called every frame with how hard it snows here: what lands on the lens grows with the camera's speed.
void cSplashManager::ReportSnowfall(float intensity)
{
    mLastSnowfallIntensity = intensity;
    if (cSplashToggles::LowestSnowfallAmount() < intensity) {
        mNumSplashesToAdd += intensity * (mLastCameraSpeed + 10.0f) *
                             (cSplashToggles::SnowfallMultiplier() * (1.0f / 130.0f));
    }
}
#endif
