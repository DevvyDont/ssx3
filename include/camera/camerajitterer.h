#ifndef CAMERA_CAMERAJITTERER_H
#define CAMERA_CAMERAJITTERER_H

// cCameraJitterer: the random shaking of a hand-held camera, for the script cameras: sideways, upwards and in roll.
// Where the names and offsets come from: docs/classes/camera.md.

#include "layout.h"
#include "bx/math3d.h"

struct cCameraJitterer {
    float OldRandomSideJitter;          // 0x00 the offsets are -1 to 1
    float OldRandomUpJitter;            // 0x04
    float OldRandomRollJitter;          // 0x08
    float RandomSideJitter;             // 0x0C
    float RandomUpJitter;               // 0x10
    float RandomRollJitter;             // 0x14
    float FocusJitterFactor;            // 0x18 how strong; 0 is off
    float RollJitterFactor;             // 0x1C
    float CurrFocusJitterTime;          // 0x20 seconds since the last new offsets
    float CurrRollJitterTime;           // 0x24
    float FocusJitterTime;              // 0x28 seconds from one set of offsets to the next
    float RollJitterTime;               // 0x2C

    cCameraJitterer();
    void updatePositionalJitter(float posJitter) __asm__("cCameraJitterer_updatePositionalJitter");
    void updateRollJitter(float rollJitter) __asm__("cCameraJitterer_updateRollJitter");
    t4Vector getPositionalJitter(float heading, float pitch) __asm__("cCameraJitterer_getPositionalJitter");
    float getRollJitter() __asm__("cCameraJitterer_getRollJitter");
};

CHECK_OFFSET(cCameraJitterer, OldRandomSideJitter, 0x00);
CHECK_OFFSET(cCameraJitterer, OldRandomUpJitter, 0x04);
CHECK_OFFSET(cCameraJitterer, OldRandomRollJitter, 0x08);
CHECK_OFFSET(cCameraJitterer, RandomSideJitter, 0x0C);
CHECK_OFFSET(cCameraJitterer, RandomUpJitter, 0x10);
CHECK_OFFSET(cCameraJitterer, RandomRollJitter, 0x14);
CHECK_OFFSET(cCameraJitterer, FocusJitterFactor, 0x18);
CHECK_OFFSET(cCameraJitterer, RollJitterFactor, 0x1C);
CHECK_OFFSET(cCameraJitterer, CurrFocusJitterTime, 0x20);
CHECK_OFFSET(cCameraJitterer, CurrRollJitterTime, 0x24);
CHECK_OFFSET(cCameraJitterer, FocusJitterTime, 0x28);
CHECK_OFFSET(cCameraJitterer, RollJitterTime, 0x2C);
CHECK_SIZE(cCameraJitterer, 0x30);

#endif /* CAMERA_CAMERAJITTERER_H */
