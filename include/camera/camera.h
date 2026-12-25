#ifndef CAMERA_CAMERA_H
#define CAMERA_CAMERA_H
#pragma interface

// cCamera: a player's camera in the game: its controllers (free, chase, cut-scene), the blend of what they ask for, the
// shake, the ground it stays out of and the stream focus that loads the world around it. cGameViewMan has one a view.
// cSimpleCamera, its base, is a view, a pose and the matrix made of them; the front end's camera is one too.
// Where the names and offsets come from: docs/classes/camera.md.

#include "layout.h"
#include "vtable.h"
#include "ai/surfacetype.h"
#include "bx/math3d.h"
#include "intersect/worldinttypes.h"   // tIntHint
#include "camera/cameraalgorithms.h"
#include "camera/cameracontroller.h"
#include "camera/race/directionchasealgo.h"    // cDEFAULT_3ChaseAlgorithm

struct cRider;
struct cManualCameraController;
struct cChaseCameraController;
struct cScriptCameraController;

// What a chase camera follows. Everything is a rider in this game: cRiderCameraTarget.
class cCameraTarget {
public:
    virtual t4Vector getPosition() const = 0;                      // 1
    virtual tQuaternion getRotation() const = 0;                   // 2
    virtual t4Vector getVelocity() const = 0;                      // 3
    virtual t4Vector getFront() const = 0;                         // 4
    virtual t4Vector getSide() const = 0;                          // 5
    virtual t4Vector getUp() const = 0;                            // 6
    virtual float getLean() const = 0;                             // 7
    virtual t4Vector getNormal() const = 0;                        // 8 of the ground
    virtual t4Vector getLastGroundNormal() const = 0;              // 9
    virtual const t4Vector& getHandplantSplineTangent() const = 0; // 10
    virtual const t4Vector& getHandplantTarget() const = 0;        // 11
    virtual float getTotalAirTime() const = 0;                     // 12 predicted, seconds
    virtual float getRemainingAirTime() const = 0;                 // 13
    virtual const t4Vector& getApexPos() const = 0;                // 14
    virtual float getApexTime() const = 0;                         // 15
    virtual const t4Vector& getHalfPipeNormal() const = 0;         // 16
    virtual float getBoostWarp() const = 0;                        // 17
    virtual float getCrouch() const = 0;                           // 18
    virtual bool isAirPredictorDone() const = 0;                   // 19
    virtual eSurfaceType getSurfaceType() const = 0;               // 20
    virtual float getVerticalJump() const = 0;                     // 21
    virtual bool didPop() const = 0;                               // 22
    virtual float getLandingAngle() const = 0;                     // 23 radians
    virtual bool isRidingFlexRail() const = 0;                     // 24
    virtual const t4Vector& getLandingNormal() const = 0;          // 25
    virtual const t4Vector& getLandingVelocity() const = 0;        // 26
};

CHECK_SIZE(cCameraTarget, 0x4);

struct cRiderCameraTarget : public cCameraTarget {
    cRider* Rider;                      // 0x4

    void setRider(cRider* rider);
    cRider* getRider();
    virtual t4Vector getPosition() const;
    virtual tQuaternion getRotation() const;
    virtual t4Vector getVelocity() const;
    virtual t4Vector getFront() const;
    virtual t4Vector getSide() const;
    virtual t4Vector getUp() const;
    virtual float getLean() const;
    virtual t4Vector getNormal() const;
    virtual t4Vector getLastGroundNormal() const;
    virtual const t4Vector& getHandplantSplineTangent() const;
    virtual const t4Vector& getHandplantTarget() const;
    virtual float getTotalAirTime() const;
    virtual float getRemainingAirTime() const;
    virtual const t4Vector& getApexPos() const;
    virtual float getApexTime() const;
    virtual const t4Vector& getHalfPipeNormal() const;
    virtual float getBoostWarp() const;
    virtual float getCrouch() const;
    virtual bool isAirPredictorDone() const;
    virtual eSurfaceType getSurfaceType() const;
    virtual float getVerticalJump() const;
    virtual bool didPop() const;
    virtual float getLandingAngle() const;
    virtual bool isRidingFlexRail() const;
    virtual const t4Vector& getLandingNormal() const;
    virtual const t4Vector& getLandingVelocity() const;
};

CHECK_OFFSET(cRiderCameraTarget, Rider, 0x4);
CHECK_SIZE(cRiderCameraTarget, 0x8);
RETAIL_VTABLE_ALIAS("_vt$18cRiderCameraTarget", "cRiderCameraTarget_vtbl")

struct cSimpleCamera {
    float View;                         // 0x00 the field of view, radians
    float Near;                         // 0x04
    float Far;                          // 0x08
    float MaxView;                      // 0x0C
    float MinNear;                      // 0x10
    float MaxFar;                       // 0x14
    int ViewIndex;                      // 0x18
    char unk_1C[0x4];                   // 0x1C fills up to Pose; main/gamerender.cpp's view of a camera counts on it
    tPose Pose;                         // 0x20
    t4Matrix CamMat;                    // 0x40 from the world to the camera
    t4Vector Direction;                 // 0x80
    // 0x90 the vtable pointer

    cSimpleCamera();
    virtual ~cSimpleCamera() {}                                                                     // 1
    virtual void init(float v, float nearPlane, float farPlane, int riderIndex); // 2
    virtual void update();                                     // 3
    void updateCamMat();
    void setupCamWithPosAndTarget(const t4Vector& camPos, const t4Vector& camTargetPos);
    float getHeading();
    float getPitch();
    float getFOV();
    float getNear();
    float getFar();
    const t4Matrix& getCamMat();
    const t4Vector& getPosition();
    const tPose& getPose();
    const t4Vector& getDirection();
    void setFOV(float fov);
    void setMaxFOV(float maxFOV);
    void setMinNear(float minNear);
    void setMaxFar(float maxFar);
    void setPosition(const t4Vector& position);
    void setOrientation(const tQuaternion& orientation) __asm__("cSimpleCamera_setOrientation");
    void setPose(const tPose& pose);
};

CHECK_OFFSET(cSimpleCamera, View, 0x00);
CHECK_OFFSET(cSimpleCamera, Near, 0x04);
CHECK_OFFSET(cSimpleCamera, Far, 0x08);
CHECK_OFFSET(cSimpleCamera, MaxView, 0x0C);
CHECK_OFFSET(cSimpleCamera, MinNear, 0x10);
CHECK_OFFSET(cSimpleCamera, MaxFar, 0x14);
CHECK_OFFSET(cSimpleCamera, ViewIndex, 0x18);
CHECK_OFFSET(cSimpleCamera, Pose, 0x20);
CHECK_OFFSET(cSimpleCamera, CamMat, 0x40);
CHECK_OFFSET(cSimpleCamera, Direction, 0x80);
CHECK_SIZE(cSimpleCamera, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$13cSimpleCamera", "cSimpleCamera_vtbl")
#define SIMPLECAMERA_VPTR 0x90      // where cSimpleCamera's vptr sits (it follows its own data)

enum eCamShakeType {
    eCST_Avalanche = 0, eCST_MinBoost = 1, eCST_MedBoost = 2, eCST_MaxBoost = 3, eCST_Wipeout = 4, eCST_Num = 5
};

enum eStreamFocusID { kStreamFocus_Unknown = -1, kStreamFocus_0 = 0, kStreamFocus_1 = 1, kStreamFocus_Num = 2 };

struct cCamera : public cSimpleCamera {
    cCameraController* Controller;      // 0x0A0 the one in charge, one of the next three
    cManualCameraController* ManualController; // 0x0A4
    cChaseCameraController* ChaseController;   // 0x0A8
    cScriptCameraController* ScriptController; // 0x0AC
    eStreamFocusID StreamFocusID;       // 0x0B0
    bool bStreamIsReady;                // 0x0B4 the world around the camera is loaded
    cDEFAULT_3ChaseAlgorithm ResultAlgorithm; // 0x0C0 the blend of the controller's algorithms
    eCamShakeType DominantCamShakeType; // 0x450 the strongest shake asked for this tick
    float MaxShakeVariance;             // 0x454 and its strength
    bool DoingCamShake;                 // 0x458
    bool DoingCamShakeLastFrame;        // 0x45C
    float LastGroundMove;               // 0x460 how far the ground pushes the eye up
    t4Vector LastGroundNormal;          // 0x470
    tIntHint IntersectionHint;          // 0x480
    t4Vector LastSafePosition;          // 0x490 the last eye with a free view of the rider
    bool UsingSafePositionLastFrame;    // 0x4A0
    bool LastSafePositionInvalid;       // 0x4A4

    cCamera(int viewIndex);
    ~cCamera();
    virtual void init(float v, float nearPlane, float farPlane, int riderIndex);
    virtual void update();
    void setCurrentController(eCamControllerType type) __asm__("cCamera_setCurrentController");
    void switchChaseControllerTargetRider(cRider* rider);
    void snapResultAlgorithm();
    void shakeCamera(eCamShakeType type, float arbitraryScalar, float sourceDistance) __asm__("cCamera_shakeCamera");
    void applyCameraShake();
    void avoidGround();
    void updateCamMat();
    void updateStreamFocus();
    cCameraController* getCurrentController();
    cManualCameraController* getManualController();
    cChaseCameraController* getChaseController();
    cScriptCameraController* getScriptController();
    bool isStreamReady();
    eStreamFocusID getStreamFocusID();

    // For the cameras of every view.
    static void resetChaseControllerSwitches();
    static void invalidateSafePosition(); // (the first view's only)
    static void snapChaseControllers();
    static void onRestart();
};

CHECK_OFFSET(cCamera, Controller, 0x0A0);
CHECK_OFFSET(cCamera, ManualController, 0x0A4);
CHECK_OFFSET(cCamera, ChaseController, 0x0A8);
CHECK_OFFSET(cCamera, ScriptController, 0x0AC);
CHECK_OFFSET(cCamera, StreamFocusID, 0x0B0);
CHECK_OFFSET(cCamera, bStreamIsReady, 0x0B4);
CHECK_OFFSET(cCamera, ResultAlgorithm, 0x0C0);
CHECK_OFFSET(cCamera, DominantCamShakeType, 0x450);
CHECK_OFFSET(cCamera, MaxShakeVariance, 0x454);
CHECK_OFFSET(cCamera, DoingCamShake, 0x458);
CHECK_OFFSET(cCamera, DoingCamShakeLastFrame, 0x45C);
CHECK_OFFSET(cCamera, LastGroundMove, 0x460);
CHECK_OFFSET(cCamera, LastGroundNormal, 0x470);
CHECK_OFFSET(cCamera, IntersectionHint, 0x480);
CHECK_OFFSET(cCamera, LastSafePosition, 0x490);
CHECK_OFFSET(cCamera, UsingSafePositionLastFrame, 0x4A0);
CHECK_OFFSET(cCamera, LastSafePositionInvalid, 0x4A4);
CHECK_SIZE(cCamera, 0x4B0);
RETAIL_VTABLE_ALIAS("_vt$7cCamera", "cCamera_vtbl")

extern t4Matrix CamAxisFlip; // from the world's axes (x ahead, z up) to the camera's
// What makes up a type of shake: the seconds between two random offsets and how much more they may be, the offset at
// strength 1 and the distance from which nothing is felt (-1: none).
enum { kMinTimeStep = 0, kTimeVariance = 1, kSpatialVariance = 2, kMaxRange = 3 };
extern float kCamShakeValues[eCST_Num][4];
extern bool kCamShakeDependsOnDistance[eCST_Num];
extern int kNullNameField_camera;
extern int kNullNameField_camera_word1;
extern void* cSimpleCamera_vtbl[];

extern "C" void InitCamShakeValuesTable();

#endif /* CAMERA_CAMERA_H */
