// pc/controls/state.h: round C1, the controls' groundwork (docs/port/CONTROLS.md 1.3, 12). Host build only.
//
// The controls' filters (round C2's menu layout, C3's keyboard Spin layer, C4's punch guard) act on a pad line when
// the game consumes it (cSSXApp::preUpdate, hook pad_line), before cInputPad sees it: the filtered line is what the
// game uses, its replay records and the online client sends, and rollback's re-simulation (which replays recorded
// pads and never runs preUpdate) never filters again. They key on the rider's state after the last tick, published
// here at each tick's end (hook tick_end), and on what plat/input kept of the sample (sPlatPadLine, host/plat/input.h).
// pc/controls/state.cpp is the driver: it evaluates the context, finds the line's side data and runs the filters in
// order. With no filter on (round C1, and classic) a line passes through untouched.
#ifndef PC_CONTROLS_STATE_H
#define PC_CONTROLS_STATE_H

#include "../../host/plat/input.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * The rider a pad port drives, as the last simulated tick left it (CONTROLS.md 1.1, 1.2). Offline: the human whose
 * pad is that port's device (cAI::InitPlayers: cPlayer::Pad); in a descriptor race (online): this machine's own slot,
 * for port 0 only. AI riders and other machines' humans are never published. A rail prewind is CS_Prewind with
 * MS_Railslide.
 */
typedef struct PcRiderState {
    int valid;                      ///< a rider is published: loaded, its AI between game init and shutdown
    int control;                    ///< eControlState (CS_Cruise ...; ai/riderhandler.h)
    int motion;                     ///< eMotionState (MS_Ground ...)
    int railMode;                   ///< eRailslideMode (cRiderState::RailslideMode; ai/rider.h)
    int finished;                   ///< past its finish line (cRiderState::mFinishTime >= 0)
    int aiState;                    ///< tAIState (cAI::CurrentAIState: 2 free ride, 3 pre-race, 4 countdown, 5 race)
    int aiTick;                     ///< cAI::AITick after the tick (it restarts at the countdown)
    int slot;                       ///< the rider's index in cAI::Players (-1: none)
    unsigned stamp;                 ///< PlatInputRiderStamp after this publication (it counts every tick's end)
} PcRiderState;

/** The state of the rider port @p pad (0: player 1) drives, after the last tick; never 0 (valid 0: none). */
const PcRiderState* PcControlsRider(int pad);

/**
 * One consumed pad line, as each filter gets it (pad_line). A filter reads and writes @c values in place, only
 * where its feature is on (its setting through PcSettingOr: classic = 1 is the PS2), and must be deterministic in
 * what it is given: the line, the side data, the rider state and its own state.
 */
typedef struct PcPadLine {
    int pad;                        ///< the port (0: player 1)
    int count;                      ///< the line's values (0: no device in the port; the driver runs no filter)
    float* values;                  ///< the line, 24 values (host/plat/input.h): what cInputPad::update gets
    const sPlatPadLine* side;       ///< what plat/input kept of the sample (0: none, e.g. a line sampled before C1)
    const PcRiderState* rider;      ///< the port's rider after the last tick (PcControlsRider)
    int context;                    ///< ePlatInputContext now (evaluated at this consume: exact)
    int late;                       ///< 1: a tick ran between the sample and this consume (side->stamp is older)
    unsigned line;                  ///< consumed lines so far, this one included (the driver's clock)
} PcPadLine;

/** The consume-time counters (the trace's summary): lines consumed, and those consumed late (port 0's side data). */
void PcControlsCounters(unsigned* lines, unsigned* late);

#ifdef __cplusplus
}
#endif
#endif /* PC_CONTROLS_STATE_H */
