#include "common.h"
#include "minmax.h"
#include "pc_hook.h"
#include "units.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/beintstat.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "util/surfprop.h"

//100%
INCLUDE_ASM("ai/topspeed", InitTerminalVelocityTable);
#ifdef SKIP_ASM
/** The top speeds in km/h: 120, less what the rider lacks in skill, snow, boost and crouch. */
extern "C" void InitTerminalVelocityTable(void)
{
    const int minCharacterPenalty = 5;
    const int powderPenalty = 20;
    const int packedPenalty = 11;
    const int noBoostPenalty = 20;
    const int minBoostPenalty = 15;
    const int medBoostPenalty = 10;
    const int noTuckPenalty = 5;
    for (int c = 0; c < 2; c++) {
        for (int s = 0; s < 3; s++) {
            for (int b = 0; b < 4; b++) {
                for (int t = 0; t < 2; t++) {
                    int characterPenalty = c ? 0 : minCharacterPenalty;
                    int surfacePenalty = s ? (s == 1 ? packedPenalty : 0) : powderPenalty;
                    int boostPenalty = b ? (b == 1 ? minBoostPenalty : (b == 2 ? medBoostPenalty : 0)) : noBoostPenalty;
                    int tuckPenalty = t ? 0 : noTuckPenalty;
                    kTerminalVelocityTable[c][s][b][t] =
                        120.0f - (float)(characterPenalty + surfacePenalty + boostPenalty + tuckPenalty);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/topspeed", updateTerminalVelocity__6cRider);
#ifdef SKIP_ASM
/**
 * The rider's top speed: from the table, between its rows for the skill, the snow and the crouch, and smoothed over the
 * ticks. 2 % less riding fakie without boost.
 */
void cRider::updateTerminalVelocity()
{
    float speedAttribute = getStatInterface()->getSpeedAttrib(mAIIndex, mStatsIndex);
    speedAttribute = speedAttribute + 1.0f - 1.0f; // retail does this
    const tSurfData* snow = SSXApp->Game->SurfPropCache->getSurfData(mSurfaceType);
    const int motionState = getMotionState();

    // -1 is powder, 0 packed snow, 1 the fastest there is; between two of them the speed is, too.
    const float surfaceProperty = motionState == MS_Ground ? snow->TerminalVelocity : 1.0f;
    const bool fasterThanPacked = 0.0f < surfaceProperty;
    const int lowSurfaceIndex = fasterThanPacked ? 1 : 0;
    const float surfaceFactor = fasterThanPacked ? surfaceProperty : surfaceProperty + 1.0f;
    float boostWarp = mBoostStrength;
    int boostFactor = 0;
    if (0.1f <= boostWarp) {
        boostFactor = 1;
        if (0.4f <= boostWarp) {
            boostFactor = 3;
            if (boostWarp < 0.8f)
                boostFactor = 2;
        }
    }
    PC_HOOK(track_powerup_speed, this, &boostFactor);   // PC: Tricky's speed boost's top speed (pc/tracks/race.cpp)
    const float crouchFactor = motionState == MS_Ground ? Crouch.cur : 1.0f;

    float speeds[2]; // of a rider without speed skill, and with all of it
    float newTerminalVelocity;
    float historyFactor;
    int i;
    for (i = 0; i < 2; i++) {
        const float lowTucLowSurface = kTerminalVelocityTable[i][lowSurfaceIndex][boostFactor][0];
        const float hiTucLowSurface = kTerminalVelocityTable[i][lowSurfaceIndex][boostFactor][1];
        const float lowTucHiSurface = kTerminalVelocityTable[i][lowSurfaceIndex + 1][boostFactor][0];
        const float hiTucHiSurface = kTerminalVelocityTable[i][lowSurfaceIndex + 1][boostFactor][1];
        const float lowTucLowSurfaceArea = (1.0f - surfaceFactor) * (1.0f - crouchFactor);
        const float lowTucHiSurfaceArea = surfaceFactor * (1.0f - crouchFactor);
        const float hiTucLowSurfaceArea = (1.0f - surfaceFactor) * crouchFactor;
        const float hiTucHiSurfaceArea = surfaceFactor * crouchFactor;
        speeds[i] = lowTucLowSurfaceArea * lowTucLowSurface + lowTucHiSurfaceArea * lowTucHiSurface
                  + hiTucLowSurfaceArea * hiTucLowSurface + hiTucHiSurfaceArea * hiTucHiSurface;
    }
    if (motionState == MS_Air) {
        newTerminalVelocity = kph2cps(120.0f);
    } else {
        newTerminalVelocity = kph2cps(speedAttribute * speeds[1] + (1.0f - speedAttribute) * speeds[0]);
        ConsecutiveAirFrames = 0;
        historyFactor = 0.9f;
        if (getFakie() && mBoostStrength <= 0.0f)
            newTerminalVelocity *= 0.98f;
        if (newTerminalVelocity < TerminalVelocity)
            historyFactor = 0.97f;
        newTerminalVelocity = (1.0f - historyFactor) * newTerminalVelocity + historyFactor * TerminalVelocity;
    }
    TerminalVelocity = newTerminalVelocity;
    if (mUberLevel >= eUS_UltraUber && 0.0f < mBoostStrength)
        TerminalVelocity = MaxOf(mBoostMaxSpeed, newTerminalVelocity);
}
#endif
