#include "pc_hook.h"
#include "common.h"
#include "minmax.h"
#include "be/beintnewrace.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/rider.h"
#include "wscript/wscriptman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "util/surfprop.h"
#include "units.h"
#include "ai/ai.h"
#include "be/be.h"
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "fe/ovstatehud.h"

//100%
INCLUDE_ASM("ai/topspeed", InitTerminalVelocityTable);
#ifdef SKIP_ASM
/**
 * Fills the terminal-velocity table used by cRider_updateTerminalVelocity.
 *
 * Each kTerminalVelocityTable[a][b][c][d] entry is 120 minus penalties: 5 when a == 0, 20/11/0 for b = 0/1/2,
 * 20/15/10/0 for c = 0..3 and 5 when d == 0 (cRider_updateTerminalVelocity indexes it as [speed attribute][surface][boost
 * level][tuck]).
 */
extern "C" void InitTerminalVelocityTable(void)
{
    for (int speedAttrib = 0; speedAttrib < 2; speedAttrib++) {
        for (int surface = 0; surface < 3; surface++) {
            for (int boostLevel = 0; boostLevel < 4; boostLevel++) {
                for (int tuck = 0; tuck < 2; tuck++) {
                    int va = speedAttrib ? 0 : 5;
                    int vb = surface ? (surface == 1 ? 11 : 0) : 20;
                    int vc = boostLevel ? (boostLevel == 1 ? 15 : (boostLevel == 2 ? 10 : 0)) : 20;
                    int vd = tuck ? 0 : 5;
                    kTerminalVelocityTable[speedAttrib][surface][boostLevel][tuck] = 120.0f - (float)(va + vb + vc + vd);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/topspeed", cRider_updateTerminalVelocity);
#ifdef SKIP_ASM
/**
 * Recomputes the rider's top speed from snow type, tuck, boost level and the rider's speed stat.
 *
 * Interpolates kTerminalVelocityTable (filled by InitTerminalVelocityTable) by surface property and tuck amount for each
 * speed-attribute row, mixes the rows by the rider's speed attribute (cBEStatInterface_getSpeedAttrib on the stat interface), scales by
 * 27.78 and smooths it into the old value (TerminalVelocity) with 0.9 (0.97 when slowing), losing 2% when off natural
 * stance (IsRidingFakie != IsGoofyStance) without boost. In motion state 1 the limit is 3333.33. At uber level 11+
 * while boosting it never drops below mBoostMaxSpeed. The tuck amount is slewed channel 4 (mSlewed[4].cur).
 */
// cRider::updateTerminalVelocity (On Tour name; pairing unverified, structure fits the retail asm)
void cRider::updateTerminalVelocity()
{
    float speedAttribute = ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getSpeedAttrib(mAIIndex, mStatsIndex);
    // NOTE: the retail code adds and subtracts 1.0 (likely an inlined bx range helper).
    speedAttribute = speedAttribute + 1.0f - 1.0f;
    cGame* surfPropCache = SSXApp->Game;
    tSurfData* snow = &surfPropCache->SurfPropCache->SurfData[mSurfaceType];
    const int motionState = getMotionState();
    const float surfaceProperty = (motionState == 0) ? snow->TerminalVelocity : 1.0f;
    const bool fasterThanPacked = 0.0f < surfaceProperty;
    const int lowSurfaceIndex = fasterThanPacked ? 1 : 0;
    const float surfaceFactor = fasterThanPacked ? surfaceProperty : surfaceProperty + 1.0f;
    float boostStrength = mBoostStrength;
    int boostFactor = 0;
    if (0.1f <= boostStrength) {
        boostFactor = 1;
        if (0.4f <= boostStrength) {
            boostFactor = 3;
            if (boostStrength < 0.8f) {
                boostFactor = 2;
            }
        }
    }
    PC_HOOK(track_powerup_speed, this, &boostFactor);   // PC: Tricky's speed boost's top speed (pc/tracks/race.cpp)
    const float crouchFactor = (motionState == 0) ? mSlewed[4].cur : 1.0f;
    float speeds[2];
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
        if (IsRidingFakie != IsGoofyStance) {
            if (mBoostStrength <= 0.0f) {
                newTerminalVelocity *= 0.98f;
            }
        }
        if (newTerminalVelocity < TerminalVelocity) {
            historyFactor = 0.97f;
        }
        newTerminalVelocity = (1.0f - historyFactor) * newTerminalVelocity + historyFactor * TerminalVelocity;
    }
    TerminalVelocity = newTerminalVelocity;
    if (mUberLevel >= 11 && 0.0f < mBoostStrength) {
        TerminalVelocity = MaxOf(mBoostMaxSpeed, newTerminalVelocity);
    }
}
#endif
