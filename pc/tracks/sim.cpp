// pc/tracks/sim.cpp: the simulation state page of an imported track (round TN; pc/tracks/sim.h,
// docs/online/SESSION.md section 38). Host build only.
//
// Before round TN each behaviour kept its per-tick state in a ring of 256 AI ticks keyed by the tick, outside the
// rollback set: a rollback within the ring re-read the state of the tick before, but a restore from further back (a
// desync's snapshot, 5 to 15 s old) found another tick's entry and started from the start state, and the state hash
// never saw it. The state is now one entry per behaviour in this page, which the rollback set restores (as pc/net's
// own pages: format.cpp, match.cpp); the entries keep their AI tick, so a race's first tick and a restart still start
// from the start state.
#include <string.h>

#include "sim.h"
#include "tracks.h"

namespace {

const unsigned int kPartBytes[kPcTracksSimParts] = {kPcTracksSimRaceBytes, kPcTracksSimHitsBytes,
                                                    kPcTracksSimCatchupBytes, kPcTracksSimResetBytes,
                                                    kPcTracksSimMachinesBytes, kPcTracksSimLoopsBytes};
typedef char PartsFit[kPcTracksSimRaceBytes + kPcTracksSimHitsBytes + kPcTracksSimCatchupBytes +
                      kPcTracksSimResetBytes + kPcTracksSimMachinesBytes + kPcTracksSimLoopsBytes <= kPcTracksSimBytes
                      ? 1 : -1];            // they fit

struct Page {
    unsigned int words[kPcTracksSimBytes / 4];
} __attribute__((aligned(4096)));
Page sPage;

unsigned int Offset(int part)
{
    unsigned int at = 0;
    for (int k = 0; k < part; k++)
        at += kPartBytes[k];
    return at;
}

} // namespace

extern "C" void* PcTracksSimPart(int part)
{
    return (unsigned char*)sPage.words + Offset(part < 0 || part >= kPcTracksSimParts ? 0 : part);
}

extern "C" void PcTracksSimClear(int part)
{
    if (part >= 0 && part < kPcTracksSimParts)
        memset(PcTracksSimPart(part), 0, kPartBytes[part]);
}

extern "C" void PcTracksRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(unsigned long)&sPage;
    *hi = PcTracksActive() ? *lo + (unsigned int)sizeof sPage : *lo;
}

extern "C" unsigned int PcTracksSimHash(void)
{
    if (!PcTracksActive())
        return 0;
    unsigned int h = 2166136261u;
    for (unsigned int i = 0; i < sizeof sPage.words / 4; i++)
        for (int b = 0; b < 4; b++)
            h = (h ^ (sPage.words[i] >> (8 * b) & 0xFF)) * 16777619u;
    return h ? h : 1;
}
