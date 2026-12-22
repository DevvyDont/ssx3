// pc/tracks/sim.h: the simulation state of an imported track, two pages in the online rollback set (round TN;
// docs/online/SESSION.md section 38). Host build only.
//
// The behaviours' state that carries from one AI tick to the next (LapBoost and the forces' per-rider state, the
// delayed toggle groups, the Cracked panes, the catch-up's rivals, the reset leads, SSX 2000's effect nodes) lives
// in this page: rollback, its snapshots and the sync test restore it with the game's memory, and the state hash
// covers it. Each file keeps its own part (PcTracksSimPart) with its types; the part sizes below are the page's
// layout.
#ifndef PC_TRACKS_SIM_H
#define PC_TRACKS_SIM_H

#ifdef __cplusplus
extern "C" {
#endif

/** The page's parts, in their order in the page, and the bytes each may take. */
enum PcTracksSimPart {
    kPcTracksSimRace = 0,       /**< pc/tracks/race.cpp: LapBoost's state, the delayed groups' */
    kPcTracksSimHits = 1,       /**< pc/tracks/hits.cpp: the Cracked panes' */
    kPcTracksSimCatchup = 2,    /**< pc/tracks/catchup.cpp: the rivals and thresholds */
    kPcTracksSimReset = 3,      /**< pc/tracks/aipath.cpp: the reset leads */
    kPcTracksSimMachines = 4,   /**< pc/tracks/machines.cpp: SSX 2000's effect nodes (round OM5) */
    kPcTracksSimLoops = 5,      /**< pc/tracks/aipath.cpp: each rider's row of resets in one place (round DR1) */
    kPcTracksSimParts = 6
};
enum {
    kPcTracksSimRaceBytes = 1280,
    kPcTracksSimHitsBytes = 2112,
    kPcTracksSimCatchupBytes = 320,
    kPcTracksSimResetBytes = 256,
    kPcTracksSimMachinesBytes = 1280,
    kPcTracksSimLoopsBytes = 128,
    kPcTracksSimBytes = 8192    /**< two pages (the parts' sum fits: sim.cpp checks; round OM5: 4096 before) */
};

/**
 * Part @p part of the page (kPcTracksSimParts), zeroed at boot. The part holds no pointer, and its padding is only
 * ever zeroed or copied, so its bytes are the same on every machine that simulated the same ticks.
 */
void* PcTracksSimPart(int part);

/** Zeroes part @p part (a world picked or left). */
void PcTracksSimClear(int part);

/** The page as a range of the rollback set, [*lo, *hi), while a track holds location 22 (pc/net/rollback.cpp); else
 *  empty. */
void PcTracksRollRange(unsigned int* lo, unsigned int* hi);

/** The page's 32-bit FNV-1a over its words while a track holds location 22, else 0 (pc/net/statehash.cpp). */
unsigned int PcTracksSimHash(void);

#ifdef __cplusplus
}
#endif
#endif /* PC_TRACKS_SIM_H */
