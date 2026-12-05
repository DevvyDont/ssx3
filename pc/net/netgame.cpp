// pc/net/netgame.cpp: the online session in the game (round N1B; notes/online/SESSION.md, DESIGN.md 4.1, 5). Host
// build only; inert unless SSX3_SERVER or SSX3_CONNECT is set (the classic gate and offline play are unchanged).
//
// SSX3_SERVER=[host:]port (with SSX3_RACE=descfile and SSX3_DEDICATED=1): the server. It loads the race itself
// (pc/net/race), answers connects with the descriptor, waits at the load barrier for every human slot's ready,
// announces the start 0.5 s ahead and leaves the barrier then. At each frame's entry it closes the coming tick's input
// frame (each slot's input if it arrived, else the last one; released pads before the race proper) and feeds it to the
// race; every kNetHashEvery ticks it adds its state hash. It never rolls back.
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
// Options: SSX3_NET_SIM (the conditioner, pc/net/transport.h), SSX3_NET_LOG=N (a statistics line every N ticks),
// SSX3_NET_PAD=file (tests: a scripted client's pad, pc/net/race's input format, in place of the device).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../host/plat/eekernel.h"
#include "race.h"
#include "rollback.h"
#include "session.h"

extern "C" int PcNetGlueInputsLive(struct cGame* game);        // pc/net/netglue.cpp
extern "C" void PcNetGlueDevicePad(float* v);
extern "C" unsigned long long PcNetGlueHash(struct cGame* game);

namespace {

enum {
    kOff, kServer, kClient,
    kPeriodNs = 16683333,       ///< the NTSC vblank: the game's tick
    kDefaultPort = 7777,
    kRollbackDepth = 24,        ///< the rollback ring's depth (the prediction cap, 15, plus late frames)
    kStartLeadMs = 500          ///< the server announces the start this far ahead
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
    } else {
        ReadPadScript();            // here, not in the constructor: the host's memory is set up by now
        g.cli = (PcNetClient*)calloc(1, sizeof(PcNetClient));
        if (!g.cli || PcNetClientOpen(g.cli, g.addr, BuildId(), 0, -1, NULL) < 0) {
            return g.mode = kOff, 0;
        }
    }
    g.lastClosed = g.lastBegun = -1;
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
    PcNetServerClose(g.srv, t, now, pads, !PcNetGlueInputsLive(game));
    for (i = 0; i < g.numSlots; i++) {
        Feed(i, t, &pads[i]);
    }
    g.lastClosed = t;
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
    if (!g.started) {
        PcNetClientPoll(c, now);
        if (c->state == kNetAccepted && !g.loaded) {
            PcRaceDesc d;
            char err[160];
            if (!PcRaceParse(c->acc.desc, &d, err, sizeof err)) {
                fprintf(stderr, "[net] client: the server's descriptor: %s\n", err);
                c->state = kNetFailed;
                return;
            }
            g.numSlots = c->acc.numSlots;
            PcRollbackOnline(kRollbackDepth);
            g.loaded = PcRaceLoad(&d, c->acc.slot);
        }
        if (g.loaded && game && PcRaceAtBarrier()) {
            PcNetClientReady(c);
        }
        if (!PcNetClientStartDue(c, now)) {
            return;
        }
        PcRaceStart();
        g.started = 1;
    }
    if (!game) {
        return;
    }
    t = PcRaceTick() + 1;
    if (t > g.lastBegun && c->state == kNetStarted) {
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
                PcRollbackRequest(PcRaceAiTick(m));
            } else {
                g.unrollable++;
            }
        }
        g.lastBegun = t;
    }
    if (c->state == kNetStarted || c->state == kNetEnded) {
        float v[kNetButtons];
        memset(&p, 0, sizeof p);
        if (PcNetGlueInputsLive(game)) {
            if (sPadEv) {
                ScriptedPad(c->acc.slot, t, v);
            } else {
                PcNetGlueDevicePad(v);
            }
            PcNetQuantise(v, &p);   // R4: the sample sent is the sample used
        }
        PcNetClientLocal(c, t, &p);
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
    if (!g.opened && !Open()) {
        return;
    }
    if (g.mode == kServer) {
        ServerFrame(game, PlatNetNowNs());
    } else {
        ClientFrame(game, PlatNetNowNs());
    }
}

/** At exit: the statistics and goodbye. */
void AtExit()
{
    char line[1200];
    if (g.srv) {
        PcNetServerReport(g.srv, line, sizeof line);
        fprintf(stderr, "[net] server at tick %d: %s\n", g.lastClosed, line);
        PcNetServerShutdown(g.srv);
    }
    if (g.cli) {
        unsigned int rb, fr, deep;
        PcNetClientReport(g.cli, line, sizeof line);
        PcRollbackOnlineStats(&rb, &fr, &deep);
        fprintf(stderr, "[net] client at tick %d (confirmed %d): %s; rollbacks done %u (%u frames), not in the ring "
                "%u, before the race %u\n", g.lastBegun, g.cli->confirmed, line, rb, fr, deep, g.unrollable);
        PcNetClientShutdown(g.cli);
    }
}

/** SSX3_SERVER / SSX3_CONNECT, read before the game starts: the race waits at its barrier for the session. */
__attribute__((constructor)) void Boot()
{
    const char* sv = getenv("SSX3_SERVER");
    const char* cn = getenv("SSX3_CONNECT");
    const char* lg = getenv("SSX3_NET_LOG");
    if (sv && *sv) {
        g.mode = kServer;
        g.addr = sv;
    } else if (cn && *cn) {
        g.mode = kClient;
        g.addr = cn;
    } else {
        return;
    }
    g.logEvery = lg ? atoi(lg) : 0;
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

} // namespace

/**
 * pc/hooks.cpp's tick_end, first: the state hash every kNetHashEvery ticks (the server sends it, a client keeps it for
 * the comparison, re-simulated ticks included); after a first-run tick a client sends its inputs, confirms the ticks
 * whose inputs are final to the results gate and sets its tick rate.
 * @param game the game module that has just simulated a tick
 */
extern "C" void PcNetTickEnd(struct cGame* game)
{
    int t = PcRaceTick();
    if (g.mode == kOff || !g.started || t < 0) {
        return;
    }
    if (t % kNetHashEvery == 0) {
        unsigned long long h = PcNetGlueHash(game);
        if (g.srv) {
            PcNetServerHash(g.srv, t, h);
        } else {
            PcNetClientTickHash(g.cli, t, h);
        }
    }
    if (g.cli && !PcRollbackResimulating()) {
        PcNetClient* c = g.cli;
        PcNetClientEndTick(c, t, PlatNetNowNs());
        HostSetVblankRate(c->state == kNetStarted ? c->rate : 1.0);
        if (c->confirmed >= 0 && PcRaceAiTick(c->confirmed) >= 0) {
            PcRollbackConfirm(PcRaceAiTick(c->confirmed));
        }
        if (g.logEvery > 0 && t % g.logEvery == 0) {
            char line[1200];
            PcNetClientReport(c, line, sizeof line);
            fprintf(stderr, "[net] tick %d, rate %.3f: %s\n", t, c->rate, line);
        }
    } else if (g.srv && g.logEvery > 0 && t % g.logEvery == 0) {
        char line[1200];
        PcNetServerReport(g.srv, line, sizeof line);
        fprintf(stderr, "[net] tick %d: %s\n", t, line);
    }
}
