// pc/net/netglue.cpp: what the net session reads from the game (rounds N1B, N1C; notes/online/SESSION.md). Host build
// only. Kept apart from pc/net/netgame.cpp: the game's headers and <stdint.h> do not mix (pc/net/rollback.cpp's note).
#define SKIP_ASM 1
#define HOST 1
#include <string.h>

#include "ai/ai.h"
#include "ai/rider.h"
#include "input/inputpad.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "replay/replay.h"

#include "statehash.h"
#include "../../host/gfx/nullgraphicsman.h"

/**
 * Whether the simulation takes the human slots' inputs at this frame's tick: the race proper (from the countdown,
 * cGame's flow Gate .. Finishline, recording), exactly where the rollback ring runs (pc/net/rollback.cpp Eligible).
 * Before it (the pre-race) every machine feeds released pads, so nothing there can be mispredicted or rolled back.
 * @param game the game module (null: not)
 * @return 1 when inputs are live
 */
extern "C" int PcNetGlueInputsLive(struct cGame* game)
{
    const cAI* ai = game ? game->AI : 0;
    int replay = game && game->Replay ? game->Replay->State : kGameRecording;
    return ai && ai->CurrentAIState >= AIS_Countdown && game->mCurrentStateID >= kGFSM_Gate
           && game->mCurrentStateID <= kGFSM_Finishline
           && (replay == kGameRecording || (replay >= kPreRace && replay <= kStartRace1));
}

/**
 * This machine's pad as the frame's cSSXApp::preUpdate left it (player 1's port): its 24 values.
 * @param v receives the values (zeros when there is no pad)
 */
extern "C" void PcNetGlueDevicePad(float* v)
{
    const cInputPad* dev = SSXApp ? SSXApp->InputPads[0] : 0;
    for (int k = 0; k < 24; k++)
        v[k] = dev && k < dev->NumButtons ? dev->Buttons[k].Value : 0.0f;
}

/**
 * The state hash the session compares: pc/net/statehash's groups without rand.bx, folded (FNV-1a 64). BXrandom is the
 * presentation's generator, drawn once per rendered frame: machines that render differently (a server's headless
 * frames, a client's uncapped ones) part there while the simulation agrees (notes/online/DETERMINISM.md section 6).
 * @param game   the game module
 * @param groups if not null, receives the kStateHashGroups group hashes, rand.bx's as 0 (a desync report's)
 * @return the hash, 0 without a race
 */
extern "C" unsigned long long PcNetGlueHash(struct cGame* game, unsigned int* groups)
{
    unsigned int g[kStateHashGroups];
    unsigned long long h = 14695981039346656037ull;
    if (!game || !game->AI)
        return 0;
    PcStateHash(game->AI, g);
    for (int i = 0; i < kStateHashGroups; i++) {
        if (!strcmp(PcStateHashGroupName(i), "rand.bx"))
            g[i] = 0;
    }
    if (groups)
        memcpy(groups, g, sizeof g);
    for (int i = 0; i < kStateHashGroups; i++) {
        if (!strcmp(PcStateHashGroupName(i), "rand.bx"))
            continue;
        for (int k = 0; k < 4; k++) {
            h ^= (g[i] >> (8 * k)) & 255u;
            h *= 1099511628211ull;
        }
    }
    return h;
}

namespace {

/** Race rider @p rider (cRider::mAIIndex) of @p game, or null. */
cRider* RiderOf(struct cGame* game, int rider)
{
    const cAI* ai = game ? game->AI : 0;
    if (!ai)
        return 0;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++)
        if (ai->Riders[i] && ai->Riders[i]->mAIIndex == rider)
            return ai->Riders[i];
    return 0;
}

/**
 * atan2 to about 0.005 rad (a polynomial: the bot steers with it; no C library math, which the determinism audit
 * keeps out of pc/ by name).
 */
float Atan2(float y, float x)
{
    float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, a, s, r;
    if (ax == 0.0f && ay == 0.0f)
        return 0.0f;
    a = ax > ay ? ay / ax : ax / ay;
    s = a * a;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0)
        r = 3.14159274f - r;
    return y < 0 ? -r : r;
}

/** An angle wrapped to -pi .. pi. */
float Wrap(float a)
{
    while (a > 3.14159265f)
        a -= 6.2831853f;
    while (a < -3.14159265f)
        a += 6.2831853f;
    return a;
}

/** The input bot's memory per rider (the server's only: no determinism needed). */
struct BotState {
    int slow, jump, fall, refTick;
    float refZ;
} sBot[6];

} // namespace

/**
 * The server's input bot for an absent human (DESIGN 4.6.1; the debug autopilot of notes/port/MODES.md as its model):
 * the left stick toward the race's AI path ahead (cRider::IntersectPos, the look-ahead path point), stick up (tuck)
 * on the ground, a jump (Cross) after two seconds slow on the ground, and the fall line for ten seconds when the rider
 * has not dropped 400 units in ten seconds (stuck). No tricks. It reads the state after the previous tick.
 * @param game  the game module (null: no input)
 * @param rider the human's rider (cRider::mAIIndex)
 * @param v     receives the 24 pad values (cInputPad order)
 * @return 1 when it drove, 0 when the rider is missing or has finished (released pad)
 */
extern "C" int PcNetGlueBot(struct cGame* game, int rider, float* v)
{
    cRider* r = RiderOf(game, rider);
    memset(v, 0, 24 * sizeof *v);
    if (!r || rider < 0 || rider >= 6 || r->mFinishTime >= 0.0f)
        return 0;
    BotState& b = sBot[rider];
    int ms = r->getMotionState(), tick = game->AI->AITick;
    if (ms == 3)
        return 1;                                       // the autopilot's hands-off motion state
    if (tick - b.refTick >= 600 || tick < b.refTick) {
        if (b.fall == 0 && b.refZ - r->mPosition.z < 400.0f && b.refTick != 0 && tick > b.refTick)
            b.fall = 600;                               // stuck: the fall line for ten seconds
        b.refTick = tick;
        b.refZ = r->mPosition.z;
    }
    float tgt = Atan2(r->IntersectPos.y - r->mPosition.y, r->IntersectPos.x - r->mPosition.x);
    if (b.fall > 0) {
        b.fall--;
        tgt = Atan2(r->mGroundNormal.y, r->mGroundNormal.x);
    }
    float lx = -Wrap(tgt - Atan2(r->mMatrix.row[1].y, r->mMatrix.row[1].x)) * 3.0f;
    lx = lx > 1.0f ? 1.0f : lx < -1.0f ? -1.0f : lx;
    lx = (float)(int)(lx * 2.0f + (lx < 0 ? -0.5f : 0.5f)) / 2.0f;
    float sp2 = r->mVelocity.x * r->mVelocity.x + r->mVelocity.y * r->mVelocity.y;
    int ground = ms == 0;
    b.slow = ground && sp2 < 300.0f * 300.0f ? b.slow + 1 : 0;
    if (b.jump > 0)
        b.jump--;
    if (b.slow > 120 && b.jump == 0)
        b.jump = 40;
    v[10] = b.jump > 20 ? 1.0f : 0.0f;                  // Cross (input.c's value order)
    if (ground) {
        v[20] = lx < 0 ? -lx : 0.0f;                    // the left stick: x-, x+, y- (up: forward, the tuck)
        v[21] = lx > 0 ? lx : 0.0f;
        v[22] = 1.0f;
    }
    return 1;
}

/**
 * Whether race rider @p rider has crossed the finish line (cRider::mFinishTime >= 0).
 * @return 1 when finished, 0 when racing or missing
 */
extern "C" int PcNetGlueRiderFinished(struct cGame* game, int rider)
{
    const cRider* r = RiderOf(game, rider);
    return r && r->mFinishTime >= 0.0f;
}

/**
 * The forced desync test (SSX3_NET_DESYNC, pc/net/netgame.cpp): moves race rider @p rider by 2 units along x, a
 * simulation word the state hash covers, as a determinism bug would.
 */
extern "C" void PcNetGluePerturb(struct cGame* game, int rider)
{
    cRider* r = RiderOf(game, rider);
    if (r)
        r->mPosition.x += 2.0f;
}

/** The catch-up's fast-forward: the frames' pictures are built and dropped (cNullGraphicsMan's discard) while on. */
extern "C" void PcNetGlueDiscard(int on)
{
    cNullGraphicsMan::setDiscard(on);
}
