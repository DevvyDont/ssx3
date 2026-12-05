// pc/net/netglue.cpp: what the net session reads from the game (round N1B; notes/online/SESSION.md). Host build only.
// Kept apart from pc/net/netgame.cpp: the game's headers and <stdint.h> do not mix (pc/net/rollback.cpp's note).
#define SKIP_ASM 1
#define HOST 1
#include <string.h>

#include "ai/ai.h"
#include "input/inputpad.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "replay/replay.h"

#include "statehash.h"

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
 * @param game the game module
 * @return the hash, 0 without a race
 */
extern "C" unsigned long long PcNetGlueHash(struct cGame* game)
{
    unsigned int groups[kStateHashGroups];
    unsigned long long h = 14695981039346656037ull;
    if (!game || !game->AI)
        return 0;
    PcStateHash(game->AI, groups);
    for (int i = 0; i < kStateHashGroups; i++) {
        if (!strcmp(PcStateHashGroupName(i), "rand.bx"))
            continue;
        for (int k = 0; k < 4; k++) {
            h ^= (groups[i] >> (8 * k)) & 255u;
            h *= 1099511628211ull;
        }
    }
    return h;
}
