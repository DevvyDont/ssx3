// pc/net/netgame.cpp: the online session in the game (rounds N1B, N1C; notes/online/SESSION.md, DESIGN.md 4.1, 4.6,
// 5). Host build only; inert unless SSX3_SERVER or SSX3_CONNECT is set (the classic gate and offline play are
// unchanged).
//
// SSX3_SERVER=[host:]port (with SSX3_RACE=descfile and SSX3_DEDICATED=1): the server. It loads the race itself
// (pc/net/race), answers connects with the descriptor, waits at the load barrier for every human slot's ready,
// announces the start 0.5 s ahead and leaves the barrier then. At each frame's entry it closes the coming tick's input
// frame (each slot's input if it arrived, else the last one; released pads before the race proper; an absent player's
// from the input bot, pc/net/netglue.cpp PcNetGlueBot) and feeds it to the race; every kNetHashEvery ticks it adds its
// state hash and its groups. It never rolls back.
//
// SSX3_CONNECT=host:port: a client. It connects from the debug front end, loads the descriptor it gets in the accept
// (PcRaceLoad with its slot), reports ready at the barrier and leaves it at the server's start minus its lead. At each
// first-run frame's entry it takes the frames that arrived (once per tick); a confirmed input that differs from the
// one used means a rollback: the corrected inputs go to the race's timeline (PcRaceSetInput) and pc/net/rollback
// re-simulates from that tick at this frame's update. Then it quantises its own pad exactly as cInputSync sends it
// (R4) and feeds the decoded sample to its slot, and the newest confirmed input of every other slot (the prediction).
// At each tick's end it sends its inputs, compares hashes on confirmed ticks, confirms ticks to the results gate
// (PcRollbackConfirm) and sets the tick rate (time dilation through the vblank, HostSetVblankRate).
//
// Round N1C (DESIGN 4.6): a frame that would predict past the rollback ring's reach, or (catching up, watching) whose
// tick's frame has not come, holds: the frame hook waits inside, polling, up to 10 ms; then (round N1F) the frame is
// skipped (pc/net/race PcRaceSkipFrame: no tick, no ring point) and its picture drawn from the state as it is, with
// a notice on the performance overlay's row after 0.3 s ("connection lost" when nothing arrives).
// After a drop the client fast-forwards the server's log (the vblank up to 32 times as often, most pictures dropped)
// and takes its rider back at the handover's tick. A desync aborts the race (PcRaceAbort), loads it again and
// fast-forwards. A receive pump thread polls the socket every 2 ms (accurate arrival times, and the keep-alive
// during loads, when the game runs no frame); one recursive lock serialises it with the game's thread.
//
// Options: SSX3_NET_SIM (the conditioner, pc/net/transport.h; cut=MS,cutat=TICK cuts a client's link), SSX3_NET_LOG=N
// (a statistics line every N ticks), SSX3_NET_PAD=file (tests: a scripted client's pad, pc/net/race's input format, in
// place of the device), SSX3_NET_RESUME=file (a client's slot and resume token: written after the accept, read at
// the start, so a restarted process rejoins), SSX3_NET_SPECTATE=1 (watch), SSX3_NET_CAP=N|adaptive (the prediction
// cap), SSX3_NET_RING=N (the rollback ring's depth, default 24), SSX3_NET_PUMP=0 (no receive pump), SSX3_NET_SLOT=N
// (the human slot a client asks for: the launcher's; else the server's next free one), and the test
// faults: SSX3_NET_EXIT_AT=T (a client exits at race tick T without a goodbye: a crash), SSX3_NET_HITCH=T:MS[,T:MS]
// (the client freezes MS ms at tick T), SSX3_NET_DESYNC=T[,T2] (the client moves its rider from tick T on until the
// desync is seen).
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../../host/plat/eekernel.h"
#include "../../host/plat/perf.h"
#include "race.h"
#include "rollback.h"
#include "session.h"
#include "statehash.h"

extern "C" int PcNetGlueInputsLive(struct cGame* game);        // pc/net/netglue.cpp
extern "C" void PcNetGlueDevicePad(float* v);
extern "C" unsigned long long PcNetGlueHash(struct cGame* game, unsigned int* groups);
extern "C" int PcNetGlueBot(struct cGame* game, int rider, float* v);
extern "C" int PcNetGlueRiderFinished(struct cGame* game, int rider);
extern "C" void PcNetGluePerturb(struct cGame* game, int rider);
extern "C" void PcNetGlueDiscard(int on);

namespace {

enum {
    kOff, kServer, kClient,
    kPeriodNs = 16683333,       ///< the NTSC vblank: the game's tick
    kDefaultPort = 7777,
    kRollbackDepth = 24,        ///< the rollback ring's depth (the prediction cap, 15, plus late frames)
    kStartLeadMs = 500,         ///< the server announces the start this far ahead
    kHoldMaxMs = 15000,         ///< a hold gives up after this (the session's own time-out ends a dead link)
    kHoldSliceUs = 10000,       ///< a frame waits this long inside the hook before it is skipped (drawn, no tick)
    kNoticeAfterMs = 300,       ///< a hold this long shows the notice (shorter ones are hitches)
    kSilentMs = 500,            ///< nothing received for this long: the notice says the connection is lost
    kFastDrawEvery = 16         ///< while fast-forwarding, one picture in this many is drawn
};

#ifndef SSX3_BUILD_REV
#define SSX3_BUILD_REV "unknown"
#endif

/** The session's state in the game. */
struct Net {
    int mode;
    const char* addr;
    PcNetServer* srv;
    PcNetClient* cli;
    int opened, loaded, announced, started, numSlots;
    uint64_t startNs;
    int lastClosed;             ///< server: the newest tick whose frame is closed
    int lastBegun;              ///< client: the newest tick begun (BeginTick)
    int logEvery;
    unsigned int unrollable;    ///< client: rollbacks asked for a tick before the ring (pre-race)
    char desc[kNetMaxDesc];
    struct cGame* game;         ///< server: the game module of the frame being closed (the bot reads it)
    int finished[kNetMaxSlots]; ///< server: each slot's rider crossed the line (logged once)
    int loggedDesync[kNetMaxSlots];
    int resyncing;              ///< client: a desync's reload is under way
    int spectate, ring, pump, exitAt, hitch[4][2], nHitch, desync[2];
    unsigned int fastFrames;
    unsigned int tooDeep;       ///< client: pc/net/rollback's count of rollbacks past the ring, as last seen
    int catchUpRing;            ///< client: PcRollbackCatchUp is set
    int maxReach;               ///< client: the rollback ring's largest reach this race (PcRollbackRingTicks)
    int wantSlot;               ///< client: SSX3_NET_SLOT (-1: any)
    uint64_t holdNs;            ///< client: when the hold under way began (0: none)
    unsigned int holdSkips;     ///< client: frames skipped by the hold under way
    int notice;                 ///< client: the notice shown (0 none, 1 waiting, 2 connection lost)
    const char* resumePath;
    pthread_mutex_t mu;         ///< recursive: the game's thread and the receive pump
    pthread_t pumpThread;
    volatile int quit;
} g;

/** The build id every connect is checked against: the fork revision the build was made from. */
uint32_t BuildId()
{
    return PcNetFnv32(SSX3_BUILD_REV, (int)strlen(SSX3_BUILD_REV), 0);
}

/** The first descriptor of SSX3_RACE's list, as text, into g.desc. @return 1 when read */
int ReadDescriptor()
{
    char path[512];
    const char* list = getenv("SSX3_RACE");
    const char* comma;
    FILE* f;
    size_t n;
    if (!list || !*list) {
        return 0;
    }
    comma = strchr(list, ',');
    snprintf(path, sizeof path, "%.*s", comma ? (int)(comma - list) : (int)strlen(list), list);
    f = fopen(path, "rb");
    if (!f) {
        return 0;
    }
    n = fread(g.desc, 1, sizeof g.desc - 1, f);
    fclose(f);
    g.desc[n] = 0;
    return n > 0 && n < sizeof g.desc - 1;
}

/** One change of a scripted pad (SSX3_NET_PAD): from tick on, slot's value k is v. */
struct PadEvent {
    int tick, slot, k;
    float v;
};

PadEvent* sPadEv;               ///< SSX3_NET_PAD's changes, in file order (ticks ascending)
int sPadCount, sPadNext;
float sPadNow[kNetButtons];     ///< the scripted pad as of the last tick asked

/**
 * Reads SSX3_NET_PAD=file (tests: a scripted client): pc/net/race's input format, "tick slot k=v ...", a value holding
 * until changed (tools: the n1a round's ride2in.py). @return 1 when read
 */
int ReadPadScript()
{
    const char* path = getenv("SSX3_NET_PAD");
    char line[512];
    FILE* f = path && *path ? fopen(path, "r") : 0;
    int cap = 0;
    if (!f) {
        return 0;
    }
    while (fgets(line, sizeof line, f)) {
        int tick, slot, used;
        char* p = line;
        if (line[0] == '#' || sscanf(p, "%d %d%n", &tick, &slot, &used) != 2) {
            continue;
        }
        p += used;
        for (;;) {
            int k;
            float v;
            if (sscanf(p, " %d=%f%n", &k, &v, &used) != 2) {
                break;
            }
            p += used;
            if (k < 0 || k >= kNetButtons) {
                continue;
            }
            if (sPadCount == cap) {
                cap = cap ? cap * 2 : 1024;
                sPadEv = (PadEvent*)realloc(sPadEv, (size_t)cap * sizeof(PadEvent));
            }
            sPadEv[sPadCount].tick = tick;
            sPadEv[sPadCount].slot = slot;
            sPadEv[sPadCount].k = k;
            sPadEv[sPadCount].v = v;
            sPadCount++;
        }
    }
    fclose(f);
    fprintf(stderr, "[net] SSX3_NET_PAD: %d changes from %s\n", sPadCount, path);
    return 1;
}

/** The scripted pad of slot @p slot at tick @p tick (ticks asked in ascending order). */
void ScriptedPad(int slot, int tick, float* v)
{
    static int sLast = -1;
    if (tick < sLast) {
        sPadNext = 0;               // a resync reloaded the race: the script from its start
        memset(sPadNow, 0, sizeof sPadNow);
    }
    sLast = tick;
    while (sPadNext < sPadCount && sPadEv[sPadNext].tick <= tick) {
        if (sPadEv[sPadNext].slot == slot) {
            sPadNow[sPadEv[sPadNext].k] = sPadEv[sPadNext].v;
        }
        sPadNext++;
    }
    memcpy(v, sPadNow, sizeof sPadNow);
}

/** Feeds the quantised pad @p p to slot @p slot's tick @p tick of the race's input timeline. */
void Feed(int slot, int tick, const PcNetPad* p)
{
    PcPadSample smp;
    PcNetDecode(p, smp.v);
    PcRaceSetInput(slot, tick, &smp);
}

/** The server's input bot (PcNetBotFn) for absent slot @p slot: the glue's, quantised as any input. */
void Bot(int slot, int tick, PcNetPad* out)
{
    float v[kNetButtons];
    (void)tick;
    if (PcNetGlueBot(g.game, g.srv->cfg.slotRider[slot], v)) {
        PcNetQuantise(v, out);
    }
}

/** The receive pump: polls every 2 ms (accurate arrival times; the keep-alive while a load runs no frame). */
void* Pump(void* arg)
{
    (void)arg;
    while (!g.quit) {
        PlatNetSleepUs(2000);
        pthread_mutex_lock(&g.mu);
        if (!g.quit && g.srv) {
            PcNetServerPoll(g.srv, PlatNetNowNs());
        } else if (!g.quit && g.cli) {
            PcNetClientPoll(g.cli, PlatNetNowNs());
        }
        pthread_mutex_unlock(&g.mu);
    }
    return NULL;
}

/** Reads SSX3_NET_RESUME's file ("slot token") into the client: a restarted process rejoins its slot. */
void ReadResume(PcNetClient* c)
{
    FILE* f = g.resumePath ? fopen(g.resumePath, "r") : NULL;
    int slot;
    unsigned int token;
    if (f && fscanf(f, "%d %x", &slot, &token) == 2 && slot >= 0 && slot < kNetMaxSlots && token) {
        PcNetClientResume(c, slot, token);
        fprintf(stderr, "[net] client: rejoining slot %d (token %08x from %s)\n", slot, token, g.resumePath);
    }
    if (f) {
        fclose(f);
    }
}

/** Writes the accept's slot and token to SSX3_NET_RESUME's file. */
void WriteResume(const PcNetClient* c)
{
    FILE* f = g.resumePath && c->acc.slot < kNetMaxSlots ? fopen(g.resumePath, "w") : NULL;
    if (f) {
        fprintf(f, "%d %08x\n", c->acc.slot, c->acc.token);
        fclose(f);
    }
}

/** Opens the socket (the first frame hook). @return 1 when the session runs */
int Open()
{
    g.opened = 1;
    if (g.mode == kServer) {
        PcNetServerCfg cfg;
        PcRaceDesc d;
        char err[160];
        int i;
        memset(&cfg, 0, sizeof cfg);
        if (!ReadDescriptor() || !PcRaceParse(g.desc, &d, err, sizeof err)) {
            fprintf(stderr, "[net] SSX3_SERVER needs SSX3_RACE=descriptor: off\n");
            return g.mode = kOff, 0;
        }
        if (PlatNetParse(g.addr, "127.0.0.1", &cfg.bind) < 0 || cfg.bind.port < 1024) {
            PlatNetParse("7777", "127.0.0.1", &cfg.bind);
        }
        g.numSlots = cfg.numSlots = d.humans;
        for (i = 0; i < d.humans && i < kNetMaxSlots; i++) {
            cfg.slotRider[i] = (uint8_t)i;
        }
        cfg.buildId = BuildId();
        cfg.dataHash = 0;           // the simulation data hash is N3's (DESIGN 5); the build id covers the code
        cfg.raceId = d.seed;
        cfg.desc = g.desc;
        g.srv = (PcNetServer*)calloc(1, sizeof(PcNetServer));
        if (!g.srv || PcNetServerOpen(g.srv, &cfg) < 0) {
            return g.mode = kOff, 0;
        }
        g.srv->bot = Bot;
    } else {
        const char* cap = getenv("SSX3_NET_CAP");
        ReadPadScript();            // here, not in the constructor: the host's memory is set up by now
        g.cli = (PcNetClient*)calloc(1, sizeof(PcNetClient));
        if (!g.cli || PcNetClientOpen(g.cli, g.addr, BuildId(), 0, g.wantSlot, NULL) < 0) {
            return g.mode = kOff, 0;
        }
        if (g.spectate) {
            PcNetClientSpectate(g.cli);
        } else {
            ReadResume(g.cli);
        }
        if (cap && *cap) {
            g.cli->capFixed = !strcmp(cap, "adaptive") ? kNetCapAdaptive : atoi(cap) > 0 ? atoi(cap) : kNetPredictCap;
        }
        g.cli->holdDepth = g.ring - 2;
    }
    g.lastClosed = g.lastBegun = -1;
    if (g.pump && pthread_create(&g.pumpThread, NULL, Pump, NULL) != 0) {
        g.pump = 0;
    }
    return 1;
}

/** The server's part of a frame's entry: the start, then the coming tick's frame. */
void ServerFrame(struct cGame* game, uint64_t now)
{
    PcNetPad pads[kNetMaxSlots];
    int t, i;
    PcNetServerPoll(g.srv, now);
    if (!g.started) {
        if (game && !g.announced && PcRaceAtBarrier() && PcNetServerAllReady(g.srv)) {
            g.announced = 1;
            g.startNs = now + (uint64_t)kStartLeadMs * 1000000ull;
            PcNetServerStart(g.srv, g.startNs, kPeriodNs);
            fprintf(stderr, "[net] server: every player is ready: the race starts in %d ms\n", kStartLeadMs);
        }
        if (!g.announced || now < g.startNs) {
            return;
        }
        PcRaceStart();              // this frame leaves the barrier: it simulates tick 0
        g.started = 1;
    }
    if (!game) {
        return;
    }
    t = PcRaceTick() + 1;
    if (t <= g.lastClosed) {
        return;                     // the last frame simulated no tick (a pause): its frame stands
    }
    g.game = game;
    PcNetServerClose(g.srv, t, now, pads, !PcNetGlueInputsLive(game));
    for (i = 0; i < g.numSlots; i++) {
        const PcNetServerClient* c = &g.srv->cl[i];
        Feed(i, t, &pads[i]);
        if (c->desyncTick >= 0 && c->desyncTick != g.loggedDesync[i]) {
            char names[600];
            int b, n = 0;
            g.loggedDesync[i] = c->desyncTick;
            names[0] = 0;
            for (b = 0; b < kStateHashGroups && b < 64 && n < (int)sizeof names - 16; b++) {
                if (c->desyncMask & (1ull << b)) {
                    n += snprintf(names + n, sizeof names - (size_t)n, " %s", PcStateHashGroupName(b));
                }
            }
            fprintf(stderr, "[net] server: slot %d's desync at tick %d: the groups that differ:%s\n", i,
                    c->desyncTick, n ? names : " (none known)");
        }
    }
    g.lastClosed = t;
}

/** The on-screen notice of a hold (the performance overlay's notice line): @p kind 0 none, 1 waiting, 2 lost. */
void Notice(int kind)
{
    static const char* const kText[] = {0, "WAITING FOR THE SERVER", "CONNECTION LOST - WAITING FOR THE SERVER"};
    if (kind == g.notice) {
        return;
    }
    g.notice = kind;
    PlatPerfSetNotice(kText[kind]);
}

/** The hold under way ends at @p now (frames came, or it gave up): its time, the notice off. */
void EndHold(PcNetClient* c, uint64_t now, const char* why)
{
    uint32_t ms;
    if (!g.holdNs) {
        return;
    }
    ms = (uint32_t)((now - g.holdNs) / 1000000ull);
    c->st.holdMs += ms;
    if (ms >= kNoticeAfterMs) {
        fprintf(stderr, "[net] client: held %u ms (%u frames drawn, not simulated) at race tick %d: %s\n", ms,
                g.holdSkips, PcRaceTick() + 1, why);
    }
    g.holdNs = 0;
    g.holdSkips = 0;
    Notice(0);
}

/**
 * Holds the frame that would begin tick @p t while the session says so (the prediction at the ring's reach; catching
 * up or watching, the tick's frame not here yet). The frame waits here up to kHoldSliceUs, polling and acknowledging;
 * if the hold goes on, the frame is skipped (pc/net/race PcRaceSkipFrame: no tick, no ring point, its picture drawn
 * from the state as it is), and the next frame waits again. So the window stays live, and a hold past
 * kNoticeAfterMs shows a notice ("connection lost" when nothing has arrived for kSilentMs). After kHoldMaxMs it
 * gives up and the frame runs on.
 * @param c the client
 * @param t the tick the frame would begin
 * @param now the clock; the clock after the wait on return
 * @return 1 when the frame is skipped
 */
int Hold(PcNetClient* c, int t, uint64_t* now)
{
    uint64_t end = *now + kHoldSliceUs * 1000ull;
    if (!PcNetClientMustHold(c, t, *now)) {
        EndHold(c, *now, "frames came");
        return 0;
    }
    if (!g.holdNs) {
        g.holdNs = *now;
        c->st.holds++;
    }
    do {
        PlatNetSleepUs(500);
        *now = PlatNetNowNs();
        PcNetClientKeepAlive(c, *now);
    } while (c->state == kNetStarted && *now < end && PcNetClientMustHold(c, t, *now));
    if (c->state != kNetStarted || !PcNetClientMustHold(c, t, *now)) {
        EndHold(c, *now, "frames came");
        return 0;
    }
    if (*now - g.holdNs >= (uint64_t)kHoldMaxMs * 1000000ull) {
        EndHold(c, *now, "gave up");
        return 0;
    }
    if (*now - g.holdNs >= (uint64_t)kNoticeAfterMs * 1000000ull) {
        Notice(*now - c->lastRecvNs >= (uint64_t)kSilentMs * 1000000ull ? 2 : 1);
    }
    g.holdSkips++;
    PcRaceSkipFrame();
    return 1;
}

/**
 * The rollback ring during a catch-up (pc/net/rollback PcRollbackCatchUp): frames far before the server's tick take
 * no point (they cannot be a rollback's target), so a fast-forward costs only the updates. The target is the server's
 * estimated tick less 30 (the client catches up at or after it, so every tick it can then roll back to has a point);
 * it is cancelled at the catch-up's end. Then the hold's depth follows the ring's reach (PcRollbackRingTicks).
 */
void CatchUpRing(PcNetClient* c, int t, uint64_t now)
{
    int on = !g.spectate && c->ctrl == kNetCtrlCatchUp && !c->caughtUp, ai = PcRaceAiTick(t - 1), reach;
    int est = (int)PcNetClientServerTick(c, now) - 30;
    if (on && t >= 2 && ai >= 0 && est > t) {
        PcRollbackCatchUp(ai + (est - (t - 1)));
        g.catchUpRing = 1;
    } else if (!on && g.catchUpRing) {
        PcRollbackCatchUp(0);
        g.catchUpRing = 0;
    }
    // a rollback reaches confirmed + 1, at most hold - 1 back. While the ring fills (the race's first live ticks)
    // nothing older is live, so the session's depth stands; a reach that shrank (paused frames) binds.
    reach = PcRollbackRingTicks();
    if (reach > g.maxReach) {
        g.maxReach = reach;
    }
    c->holdDepth = reach <= 4 ? g.ring - 2 : reach < g.maxReach || reach - 1 > g.ring - 2 ? reach - 1 : g.ring - 2;
}

/** The client's part of a frame's entry: connect, load, ready, start; then the frames, the rollback and the inputs. */
void ClientFrame(struct cGame* game, uint64_t now)
{
    PcNetClient* c = g.cli;
    PcNetPad p;
    int t, s, u, m;
    if (c->state == kNetFailed) {
        fprintf(stderr, "[net] client: the session failed: exiting\n");
        exit(3);                    // nothing to race against (a later round: back to the front end)
    }
    if (g.started && game && PcNetClientResyncWanted(c) && !g.resyncing) {
        // a desync (DESIGN 4.6.3): the race again from its load, then the log fast-forwarded. A reload is a fresh
        // load (race.cpp's race_seed resets the scripts' play counts, RACE.md section 3): no scrub race since N1E.
        fprintf(stderr, "[net] client: resynchronising: the race is reloaded\n");
        g.resyncing = 1;
        g.started = 0;
        g.loaded = 0;
        g.lastBegun = -1;
        HostSetVblankRate(1.0);
        PcNetGlueDiscard(0);
        PcRaceAbort();
        return;
    }
    if (!g.started) {
        PcNetClientPoll(c, now);
        if ((c->state == kNetAccepted || g.resyncing) && !g.loaded && !(g.resyncing && game)) {
            PcRaceDesc d;
            char err[160];
            if (!PcRaceParse(c->acc.desc, &d, err, sizeof err)) {
                fprintf(stderr, "[net] client: the server's descriptor: %s\n", err);
                c->state = kNetFailed;
                return;
            }
            g.numSlots = c->acc.numSlots;
            if (!g.spectate) {
                PcRollbackOnline(g.ring);
            }
            if (!g.resyncing) {
                WriteResume(c);
            }
            g.loaded = PcRaceLoad(&d, c->acc.slot < kNetMaxSlots ? c->acc.slot : -1);
        }
        if (g.loaded && game && PcRaceAtBarrier()) {
            PcNetClientReady(c);
        }
        if (!PcNetClientStartDue(c, now) || (g.resyncing && !(g.loaded && game && PcRaceAtBarrier()))) {
            return;
        }
        PcRaceStart();
        g.started = 1;
        g.maxReach = 0;
        if (g.resyncing) {
            g.resyncing = 0;
            PcNetClientRestart(c);
        }
    }
    if (!game) {
        return;
    }
    t = PcRaceTick() + 1;
    if (t > g.lastBegun && c->state == kNetStarted) {
        CatchUpRing(c, t, now);
        if (Hold(c, t, &now)) {
            return;                 // skipped: drawn, not simulated; the next frame tries again
        }
        m = PcNetClientBeginTick(c, t, now);
        if (m >= 0) {
            // the corrected inputs into the race's timeline, then the rollback to m at this frame's update
            for (u = m; u < t; u++) {
                for (s = 0; s < g.numSlots; s++) {
                    PcNetClientInput(c, s, u, &p);
                    Feed(s, u, &p);
                }
            }
            if (PcRaceAiTick(m) >= 0) {
                if (PcRollbackRequest(PcRaceAiTick(m)) == kPcRollbackOutOfRing) {
                    PcNetClientLostSync(c, m, now, "a rollback past the ring");  // the ring has no point that old
                }
            } else {
                g.unrollable++;
            }
        }
        g.lastBegun = t;
    }
    if (c->state == kNetStarted || c->state == kNetEnded) {
        float v[kNetButtons];
        memset(&p, 0, sizeof p);
        if (c->acc.slot < kNetMaxSlots) {
            if (PcNetGlueInputsLive(game)) {
                if (sPadEv) {
                    ScriptedPad(c->acc.slot, t, v);
                } else {
                    PcNetGlueDevicePad(v);
                }
                PcNetQuantise(v, &p);   // R4: the sample sent is the sample used
            }
            PcNetClientLocal(c, t, &p);
        }
        for (s = 0; s < g.numSlots; s++) {
            PcNetClientInput(c, s, t, &p);
            Feed(s, t, &p);
        }
    }
}

/** The race's frame hook (pc/net/race PcRaceSetFrameHook): every frame's entry, held frames included. */
void Frame(struct cGame* game)
{
    if (g.mode == kOff || PcRollbackResimulating()) {
        return;
    }
    pthread_mutex_lock(&g.mu);
    if (g.opened || Open()) {
        if (g.mode == kServer) {
            ServerFrame(game, PlatNetNowNs());
        } else {
            ClientFrame(game, PlatNetNowNs());
        }
    }
    pthread_mutex_unlock(&g.mu);
}

/** At exit: the statistics and goodbye. */
void AtExit()
{
    char line[1600];
    pthread_mutex_lock(&g.mu);
    g.quit = 1;
    if (g.srv) {
        PcNetServerReport(g.srv, line, sizeof line);
        fprintf(stderr, "[net] server at tick %d: %s\n", g.lastClosed, line);
        PcNetServerShutdown(g.srv);
        g.srv = NULL;
    }
    if (g.cli) {
        unsigned int rb, fr, deep;
        PcNetClientReport(g.cli, line, sizeof line);
        PcRollbackOnlineStats(&rb, &fr, &deep);
        fprintf(stderr, "[net] client at tick %d (confirmed %d): %s; rollbacks done %u (%u frames), not in the ring "
                "%u, before the race %u, fast frames %u\n", g.lastBegun, g.cli->confirmed, line, rb, fr, deep,
                g.unrollable, g.fastFrames);
        PcNetClientShutdown(g.cli);
        g.cli = NULL;
    }
    pthread_mutex_unlock(&g.mu);
}

/** Reads the fault and test options (constructor time). */
void ReadOptions()
{
    const char* e;
    g.spectate = (e = getenv("SSX3_NET_SPECTATE")) && atoi(e) > 0;
    g.ring = (e = getenv("SSX3_NET_RING")) && atoi(e) >= 8 ? atoi(e) : kRollbackDepth;
    g.pump = !((e = getenv("SSX3_NET_PUMP")) && !atoi(e));
    g.exitAt = (e = getenv("SSX3_NET_EXIT_AT")) ? atoi(e) : -1;
    g.wantSlot = (e = getenv("SSX3_NET_SLOT")) && *e && atoi(e) >= 0 && atoi(e) < kNetMaxSlots ? atoi(e) : -1;
    g.resumePath = (e = getenv("SSX3_NET_RESUME")) && *e ? e : NULL;
    g.desync[0] = g.desync[1] = -1;
    if ((e = getenv("SSX3_NET_DESYNC"))) {
        sscanf(e, "%d,%d", &g.desync[0], &g.desync[1]);
    }
    for (e = getenv("SSX3_NET_HITCH"); e && *e && g.nHitch < 4; e = strchr(e, ',') ? strchr(e, ',') + 1 : NULL) {
        if (sscanf(e, "%d:%d", &g.hitch[g.nHitch][0], &g.hitch[g.nHitch][1]) == 2) {
            g.nHitch++;
        }
    }
}

/** SSX3_SERVER / SSX3_CONNECT, read before the game starts: the race waits at its barrier for the session. */
__attribute__((constructor)) void Boot()
{
    const char* sv = getenv("SSX3_SERVER");
    const char* cn = getenv("SSX3_CONNECT");
    const char* lg = getenv("SSX3_NET_LOG");
    pthread_mutexattr_t a;
    if (sv && *sv) {
        g.mode = kServer;
        g.addr = sv;
    } else if (cn && *cn) {
        g.mode = kClient;
        g.addr = cn;
    } else {
        return;
    }
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&g.mu, &a);
    g.logEvery = lg ? atoi(lg) : 0;
    ReadOptions();
    if (g.mode == kClient && !getenv("SSX3_PRES_POOL")) {
        // a client rolls back: the presentation pool (host/plat/rollset.c) must be on from the arena's set-up
#ifdef _WIN32
        _putenv("SSX3_PRES_POOL=1");
#else
        setenv("SSX3_PRES_POOL", "1", 0);
#endif
    }
    PcRaceManualStart();
    PcRaceSetFrameHook(Frame);
    atexit(AtExit);
}

/** The test faults at the end of a client's first-run tick @p t: the crash, the freeze. */
void Faults(int t)
{
    int i;
    if (g.exitAt >= 0 && t >= g.exitAt) {
        fprintf(stderr, "[net] client: SSX3_NET_EXIT_AT: exiting at race tick %d without a goodbye\n", t);
        fflush(stderr);
        _exit(9);
    }
    for (i = 0; i < g.nHitch; i++) {
        if (g.hitch[i][0] == t) {
            fprintf(stderr, "[net] client: SSX3_NET_HITCH: frozen for %d ms at race tick %d\n", g.hitch[i][1], t);
            PlatNetSleepUs((unsigned int)g.hitch[i][1] * 1000u);
        }
    }
}

/** The tick's state hash with its groups to the session (server or client). */
void TickHash(struct cGame* game, int t)
{
    unsigned int groups[kStateHashGroups];
    unsigned long long h = PcNetGlueHash(game, groups);
    if (g.srv) {
        PcNetServerHash(g.srv, t, h, groups, kStateHashGroups);
    } else {
        PcNetClientTickHash(g.cli, t, h, groups, kStateHashGroups);
    }
}

} // namespace

/**
 * pc/hooks.cpp's tick_end, first: the state hash every kNetHashEvery ticks (the server sends it, a client keeps it for
 * the comparison, re-simulated ticks included); after a first-run tick a client sends its inputs, confirms the ticks
 * whose inputs are final to the results gate and sets its tick rate (the catch-up's fast-forward drops most pictures).
 * @param game the game module that has just simulated a tick
 */
extern "C" void PcNetTickEnd(struct cGame* game)
{
    int t = PcRaceTick(), k;
    if (g.mode == kOff || !g.started || t < 0) {
        return;
    }
    pthread_mutex_lock(&g.mu);
    for (k = 0; k < 2 && g.cli; k++) {
        // every run of the ticks from T until the desync is seen (a state that re-derives the position, a rail's,
        // can undo one move), at most 300 ticks
        if (g.desync[k] >= 0 && t >= g.desync[k] && t < g.desync[k] + 300 && (int)g.cli->st.desyncs <= k) {
            // a spectator (no slot) moves slot 0's rider: its resynchronisation's test (N1F)
            PcNetGluePerturb(game, g.cli->acc.slotRider[g.cli->acc.slot < kNetMaxSlots ? g.cli->acc.slot : 0]);
            if (!PcRollbackResimulating() && t == g.desync[k]) {
                fprintf(stderr, "[net] client: SSX3_NET_DESYNC: our rider moved from race tick %d\n", t);
            }
        }
    }
    if (t % kNetHashEvery == 0 && t > 0) {
        // not tick 0: the countdown's 180 AI ticks all have race tick 0, so its hash depends on when it was taken
        TickHash(game, t);
    }
    if (g.cli && !PcRollbackResimulating()) {
        PcNetClient* c = g.cli;
        int conf = c->confirmed < t ? c->confirmed : t, fast;
        unsigned int rb, fr, deep;
        PcRollbackOnlineStats(&rb, &fr, &deep);
        if (deep > g.tooDeep) {
            // a rollback the ring could not reach (the request's answer covers it: this is the backstop): the state
            // may part from the server's from that tick on, so the desync's recovery (DESIGN 4.6.3)
            g.tooDeep = deep;
            PcNetClientLostSync(c, conf + 1, PlatNetNowNs(), "a rollback past the ring");
        }
        PcNetClientEndTick(c, t, PlatNetNowNs());
        HostSetVblankRate(c->state == kNetStarted ? c->rate : 1.0);
        fast = c->state == kNetStarted && c->rate > 1.5;
        g.fastFrames += fast;
        PcNetGlueDiscard(fast && t % kFastDrawEvery != 0);
        if (conf >= 0 && PcRaceAiTick(conf) >= 0) {
            PcRollbackConfirm(PcRaceAiTick(conf));
        }
        if (g.logEvery > 0 && t % g.logEvery == 0) {
            char line[1600];
            PcNetClientReport(c, line, sizeof line);
            fprintf(stderr, "[net] tick %d, rate %.3f, control %d: %s\n", t, c->rate, c->ctrl, line);
        }
        Faults(t);
    } else if (g.srv) {
        int i;
        for (i = 0; i < g.numSlots; i++) {
            if (!g.finished[i] && PcNetGlueRiderFinished(game, g.srv->cfg.slotRider[i])) {
                g.finished[i] = 1;
                fprintf(stderr, "[net] server: slot %d crossed the finish line at race tick %d (%s; the bot drove %u "
                        "ticks)\n", i, t, g.srv->cl[i].autoMode ? "the bot driving" : "the player driving",
                        g.srv->cl[i].botTicks);
            }
        }
        if (g.logEvery > 0 && t % g.logEvery == 0) {
            char line[1600];
            PcNetServerReport(g.srv, line, sizeof line);
            fprintf(stderr, "[net] tick %d: %s\n", t, line);
        }
    }
    pthread_mutex_unlock(&g.mu);
}
