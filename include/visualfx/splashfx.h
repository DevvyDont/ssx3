#ifndef VISUALFX_SPLASHFX_H
#define VISUALFX_SPLASHFX_H
#pragma interface

// cSplashManager: the snow on a view's lens, as drops and ice crystals. docs/classes/splashfx.md says where the names
// and offsets come from.

#include "layout.h"
#include "vtable.h"
#include "object/objnode.h"
#include "bx/math3d.h"
#include "render/argb.h"

struct cObjNode;

// A snow drop on the screen.
struct tDrop {
    int mActive;                    // 0x000
    t2Vector mPosition;             // 0x004
    t2Vector mSize;                 // 0x00C of the texels, in bytes
    t2Vector mVelocity;             // 0x014
    float mAge;                     // 0x01C
    float mDeath;                   // 0x020 the age it ends at
    tARGB mColour;               // 0x024
    float mRotation;                // 0x034
    float mRotationChangeOverLifetime; // 0x038

    tDrop();
    void init(t2Vector basePosition, const t2Vector& maxSize);
    void update(float cameraSpeed);
    void render(t2Vector& offset);
};

CHECK_OFFSET(tDrop, mActive, 0x000);
CHECK_OFFSET(tDrop, mPosition, 0x004);
CHECK_OFFSET(tDrop, mSize, 0x00C);
CHECK_OFFSET(tDrop, mVelocity, 0x014);
CHECK_OFFSET(tDrop, mAge, 0x01C);
CHECK_OFFSET(tDrop, mDeath, 0x020);
CHECK_OFFSET(tDrop, mColour, 0x024);
CHECK_OFFSET(tDrop, mRotation, 0x034);
CHECK_OFFSET(tDrop, mRotationChangeOverLifetime, 0x038);
CHECK_SIZE(tDrop, 0x03C);

// An ice crystal on the screen; it sheds drops.
struct tCrystal {
    int mNumSpawned;                // 0x000 drops it has shed
    int mActive;                    // 0x004
    t2Vector mPosition;             // 0x008
    t2Vector mSize;                 // 0x010 of the texels, in bytes
    t2Vector mVelocity;             // 0x018
    float mAge;                     // 0x020
    float mDeath;                   // 0x024 the age it ends at
    tARGB mColour;               // 0x028
    float mRotation;                // 0x038
    float mRotationChangeOverLifetime; // 0x03C
    float mSmallMovementTimeLeft;   // 0x040 until it moves the other way
    float mSmallMovementX;          // 0x044
    float mSmallMovementY;          // 0x048

    tCrystal();
    void init(t2Vector basePosition, int crystalNum);   // the later ones of a group are smaller
    void update(float cameraSpeed);
    void render(t2Vector& offset);
};

CHECK_OFFSET(tCrystal, mNumSpawned, 0x000);
CHECK_OFFSET(tCrystal, mActive, 0x004);
CHECK_OFFSET(tCrystal, mPosition, 0x008);
CHECK_OFFSET(tCrystal, mSize, 0x010);
CHECK_OFFSET(tCrystal, mVelocity, 0x018);
CHECK_OFFSET(tCrystal, mAge, 0x020);
CHECK_OFFSET(tCrystal, mDeath, 0x024);
CHECK_OFFSET(tCrystal, mColour, 0x028);
CHECK_OFFSET(tCrystal, mRotation, 0x038);
CHECK_OFFSET(tCrystal, mRotationChangeOverLifetime, 0x03C);
CHECK_OFFSET(tCrystal, mSmallMovementTimeLeft, 0x040);
CHECK_OFFSET(tCrystal, mSmallMovementX, 0x044);
CHECK_OFFSET(tCrystal, mSmallMovementY, 0x048);
CHECK_SIZE(tCrystal, 0x04C);

struct cCamera;
struct cSplashManager : public cObjNode {
    virtual void reset();
    // --- cSplashManager
    unsigned int mViewIndex;        // 0x010
    int mNumActiveDrops;            // 0x014
    int mNumActiveCrystals;         // 0x018
    tDrop mDropList[30];            // 0x01C
    tCrystal mCrystalList[30];      // 0x724
    int mLastCameraPositionValid;   // 0x100C 0: the camera has jumped
    t4Vector mLastCameraPosition;   // 0x1010
    float mLastCameraSpeed;         // 0x1020
    float mNumSplashesToAdd;        // 0x1024 with what is left of one
    float mLastSnowfallIntensity;   // 0x1028
    char unk_102C[0x4];             // 0x102C tail padding to the 16-byte-aligned size 0x1030

    cSplashManager(int bucket, unsigned int viewIndex);
    virtual ~cSplashManager();
    void AddCrystal(const t2Vector& basePosition, int numCrystalsInGroup);
    void AddDrop(const t2Vector& basePosition, const t2Vector& maxSize);
    void AddSplashes();
    static void ReportImpact(float intensity, const t4Vector& position);
    void ReportImpactLocal(float intensity, const t4Vector& position);
    void ReportSnowfall(float intensity);
    virtual void render();
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void update();
    static void CameraSnapped(cCamera* camera);
};

CHECK_OFFSET(cSplashManager, mViewIndex, 0x010);
CHECK_OFFSET(cSplashManager, mNumActiveDrops, 0x014);
CHECK_OFFSET(cSplashManager, mNumActiveCrystals, 0x018);
CHECK_OFFSET(cSplashManager, mDropList, 0x01C);
CHECK_OFFSET(cSplashManager, mCrystalList, 0x724);
CHECK_OFFSET(cSplashManager, mLastCameraPositionValid, 0x100C);
CHECK_OFFSET(cSplashManager, mLastCameraPosition, 0x1010);
CHECK_OFFSET(cSplashManager, mLastCameraSpeed, 0x1020);
CHECK_OFFSET(cSplashManager, mNumSplashesToAdd, 0x1024);
CHECK_OFFSET(cSplashManager, mLastSnowfallIntensity, 0x1028);
CHECK_OFFSET(cSplashManager, unk_102C, 0x102C);
CHECK_SIZE(cSplashManager, 0x1030);
RETAIL_VTABLE_ALIAS("_vt$14cSplashManager", "cSplashManager_vtbl")

extern t2Vector kSplashScreenCenter;
extern t2Vector t2vect_Zero[];        // [0]; unsized, as retail does not address it by $gp

#endif /* VISUALFX_SPLASHFX_H */
