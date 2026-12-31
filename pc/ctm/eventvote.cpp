// pc/ctm/eventvote.cpp: online Conquer the Mountain, a co-op career event's End Event and Restart Event (round COCHAL,
// 2026-12-30; docs/online/CTM3_TECH.md 11). Host build only; inert outside a co-op event segment.
//
// The pause menu's row asks the server (the END and RESTART requests of rounds OL1a and SR1); its grant is a flag of
// the asker's slot in the next closed frame (simulation input: the input log and a player who catches up have it), and
// the vote opens on every machine kPcMatchCommitTicks later. The partner answers from its pad as the simulation fed it,
// so a rollback reads the same answer again. The Transport vote's card, its sounds and its 15 s; not its buttons: the
// riders are racing, and Cross is the jump (a partner who only rides on would have said yes within seconds). Accepted,
// it is done kPcMatchCommitTicks later: by then every client has the answer's tick confirmed (event.cpp ends or
// restarts).
#include <stdio.h>
#include <string.h>

#include "../../host/plat/hostlog.h"
#include "../net/match.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "../net/session.h"
#include "../net/teamui.h"
#include "../net/viewer.h"
#include "coophud.h"
#include "ctm.h"
#include "event.h"
#include "eventvote.h"

extern "C" int PcNetSessionOn(void);                    // pc/net/netgame.cpp
extern "C" int PcNetConfirmedTick(void);                // an online client's confirmed tick (else INT_MAX)

namespace {

enum {
    kVoteTicks = 900,               ///< 15 s for the partner's answer (the Transport vote's)
    kShowTicks = 180,               ///< the answer on the asker's screen, 3 s
    kChordTicks = 30,               ///< Cross and Triangle held together this long: Yes
    kPadTriangle = 8, kPadCross = 10,   ///< the pad sample's values (cInputPad order, host/plat/input.c)
    kAsks = 8
};

struct Ask {
    int tick, rider, what, gone;
};

PcCtmEventVote* sV;                 ///< event.cpp's (null: no co-op event)
Ask sAsk[kAsks];                    ///< per process, by tick: read again by a re-simulated tick
int sAsks;

const char* Name(int what)
{
    return what == kPcCtmVoteEnd ? "End Event" : "Restart Event";
}

void Accept(int rider, int what)
{
    sV->rider = -1;
    sV->outRider = rider;
    sV->outWhat = what;
    sV->outcome = 1;
    sV->end = PcRaceTick();
    sV->apply = what;
    sV->applyTick = PcRaceTick() + kPcMatchCommitTicks;
}

void Close(int outcome)
{
    sV->outRider = sV->rider;
    sV->outWhat = sV->what;
    sV->outcome = outcome;
    sV->end = PcRaceTick();
    sV->rider = -1;
}

/** 1 once what happened at race tick @p t is confirmed (online: no rollback undoes it). */
int Sure(int t)
{
    return !PcNetSessionOn() || t <= PcNetConfirmedTick();
}

} // namespace

extern "C" void PcCtmEventVoteBegin(struct PcCtmEventVote* v)
{
    sV = v;
    sAsks = 0;
    if (!v)
        return;
    memset(v, 0, sizeof *v);
    v->rider = -1;
    v->applyTick = -1;
}

extern "C" int PcCtmEventVoteRow(int what)
{
    return sV && PcRaceActive() && (what != kPcCtmVoteRestart || PcCtmEventRestartOk());
}

extern "C" int PcCtmEventVoteCan(int slot, int what, const char** why)
{
    const char* no = 0;
    if (!sV || !PcRaceActive() || slot < 0 || slot > 1)
        no = "not a co-op event's rider";
    else if (!PcCtmEventRiding())
        no = "not riding (before the start or past the heat's end)";
    else if (sV->rider >= 0 || sV->apply || (sAsks && sAsk[(sAsks - 1) % kAsks].tick > PcRaceTick()))
        no = "a vote is open";
    else if (what == kPcCtmVoteRestart && !PcCtmEventRestartOk())
        no = "the event's restarts are used up";
    if (why)
        *why = no ? no : "allowed";
    return no == 0;
}

extern "C" int PcCtmEventVoteSeen(const unsigned char* flags, int t)
{
    if (!sV || !flags)
        return 0;
    for (int k = 0; k < 2; k++) {
        const int what = flags[k] & kNetSlotEndEvent ? kPcCtmVoteEnd
                         : flags[k] & kNetSlotRestart ? kPcCtmVoteRestart : 0;
        if (!what)
            continue;
        const Ask a = {t + kPcMatchCommitTicks, k, what, (flags[1 - k] & kNetSlotAuto) != 0};
        if (sAsks && sAsk[(sAsks - 1) % kAsks].tick >= a.tick)
            continue;                       // (seen already; one ask a frame)
        sAsk[sAsks++ % kAsks] = a;
        HostLog("ctm", "co-op event: rider %d asks: %s, at race tick %d%s", k, Name(what), a.tick,
                a.gone ? " (the partner is away: no vote)" : "");
        if (PcRaceTick() >= a.tick)
            HostLog("ctm", "co-op event: the ask of race tick %d came too late (race tick %d): this machine desyncs",
                    a.tick, PcRaceTick());
    }
    return 1;
}

extern "C" int PcCtmEventVoteTick(void)
{
    if (!sV)
        return 0;
    const int t = PcRaceTick();
    const bool first = !PcRollbackResimulating();
    if (sV->apply && t >= sV->applyTick) {
        const int what = sV->apply;
        sV->apply = 0;
        return what;
    }
    PcPadSample p;
    for (int i = sAsks > kAsks ? sAsks - kAsks : 0; i < sAsks; i++) {
        const Ask& a = sAsk[i % kAsks];
        if (a.tick != t || sV->rider >= 0 || sV->apply)
            continue;
        if (a.gone) {
            Accept(a.rider, a.what);
            continue;
        }
        sV->rider = a.rider;
        sV->what = a.what;
        sV->tick = t;
        sV->chord = 0;
        sV->tri = 2;
        if (first)
            HostLog("ctm", "co-op event: race tick %d: rider %d's %s: the partner's card (%d s)", t, a.rider,
                    Name(a.what), kVoteTicks / 60);
    }
    if (sV->rider < 0)
        return 0;
    const int partner = 1 - sV->rider;
    const int known = PcRaceSampleAt(partner, t, &p);
    const int cross = known && p.v[kPadCross] >= 0.5f, tri = known && p.v[kPadTriangle] >= 0.5f;
    sV->chord = cross && tri ? sV->chord + 1 : 0;
    const int no = !tri && sV->tri == 1;    // (Triangle pressed and let go with no Cross meanwhile)
    sV->tri = !tri ? 0 : cross ? 2 : sV->tri ? sV->tri : 1;
    const int yes = sV->chord >= kChordTicks;
    if (!yes && !no && t < sV->tick + kVoteTicks)
        return 0;
    if (first)
        HostLog("ctm", "co-op event: race tick %d: rider %d %s rider %d's %s", t, partner, yes ? "accepts"
                : no ? "declines" : "did not answer", sV->rider, Name(sV->what));
    if (yes)
        Accept(sV->rider, sV->what);
    else
        Close(no ? 2 : 3);
    return 0;
}

extern "C" int PcCtmEventVoteHeatEnd(void)
{
    if (!sV)
        return 0;
    const int what = sV->apply;
    sV->apply = 0;
    if (sV->rider >= 0)
        Close(3);
    return what;
}

extern "C" int PcCtmEventVoteCard(struct PcCard* c)
{
    const int view = PcNetViewRider();
    if (!sV || view < 0 || view > 1 || !c)
        return 0;
    const int t = PcRaceTick(), open = sV->rider >= 0, asks = (open ? sV->rider : sV->outRider) == view;
    if (!open && sV->outcome && !asks && t - sV->end < kShowTicks && Sure(sV->end))
        PcUiSoundOnce(sV->outcome == 1 ? kPcUiAccept : sV->outcome == 2 ? kPcUiDecline : kPcUiRefused,
                      0x60000000 | 3 << 24 | (sV->end & 0xFFFFFF), "event vote, own answer");
    if (open ? !Sure(sV->tick) : !(sV->outcome && asks && Sure(sV->end) && t - sV->end < kShowTicks))
        return 0;
    char partner[32];
    PcCtmPartnerName(1 - view, partner, sizeof partner);
    const int what = open ? sV->what : sV->outWhat, left = open ? (sV->tick + kVoteTicks - t + 59) / 60 : 0;
    snprintf(c->head, sizeof c->head, "%s", what == kPcCtmVoteEnd ? "END EVENT" : "RESTART EVENT");
    snprintf(c->line[0], sizeof c->line[0], "%s", partner);
    const int n = (open ? sV->tick : sV->end) & 0xFFFFFF;
    if (open && !asks) {
        snprintf(c->buttons, sizeof c->buttons, "@cross + @triangle Yes   @triangle No   %d", left);
        c->key = 21 << 24 | n;
        c->sound = kPcUiAsk;
        return 1;
    }
    static const char* const kAnswer[4] = {"", "Yes", "No", "No answer"};
    c->dark = 1;
    if (open)
        snprintf(c->line[0], sizeof c->line[0], "Waiting for %s  %d", partner, left);
    else
        snprintf(c->line[0], sizeof c->line[0], "%s: %s", partner, kAnswer[sV->outcome & 3]);
    c->key = (open ? 22 : 23) << 24 | n;
    c->sound = open ? kPcUiAccept : sV->outcome == 1 ? kPcUiNews : kPcUiRefused;
    return 1;
}
