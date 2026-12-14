// pc/tracks/machines.cpp: SSX 2000's effect nodes the simulation runs on an imported track (round OM5, fork issue
// #69: Megaplex's conveyors; docs/tracks/OG.md 34, COMPILER.md 60). Host build only.
//
// A conveyor of SSX 2000 is a chain of its effect nodes: a button's trigger counts on a Counter, whose full count makes
// a Boost (the belt's push), plays a ramp's animation and scrolls the belt for a time; the buttons go down when hit and
// back up when the ramp or the Counter ends, and their end arms their triggers again. The rules were read in
// SLUS_200.95 (OG.md 34.1): one node per instance (0x1234c8: a node record keeps a running node of its kind, replaces
// another kind); the Counter (0x122790: its update 0x122860 runs slot 4 and dies at a full count, else counts its
// life down to its death; its signal 0x1229d8 counts once per bit, in order, or always); the Boost (0x127240: its
// update 0x127440 counts its timer down, mode 1 lives while the timer is 1 or more or a rider touched it, mode 0 for
// ever, pushing no one while its timer runs; its signal 1, 0x127680, sets the timer to its life); the animations
// (0x19cc48, 0x19d348: from frame to frame, rate x 1/60 x 30 frames a tick; AnimDelta 0x19e688 / 0x19e770 steps only
// while its budget lasts, on the tick before's active flag); a timed UVScroll (0x1288c0); a node's death with its slot
// 3 (0x122278, 0x122960: the node stays until a startstop record ends it). [I] The order of the nodes' updates in a
// frame (SSX 2000's node list) is the load order here, and a node made in a tick first updates on the next.
//
// The nodes' state lives in the track's simulation page (pc/tracks/sim.h: rollback, the sync test and the state hash
// see it); their looks are SSX 3's own nodes made by unbound world scripts (game memory) when an op takes effect, and
// a Boost is a force of race.cpp that its node switches on (PcTracksMachinesForceOn).
#include <string.h>

#include "../../host/plat/hostlog.h"
#include "../net/rollback.h"
#include "sim.h"
#include "tracks.h"

namespace {

enum {
    kMaxNodes = 48,         ///< the nodes a track may have (tools/tracks/validate.py NODES_MAX)
    kMaxOps = 256,          ///< the ops (validate.py OPS_MAX)
    kMaxGroupOps = 64,      ///< the toggle groups that run ops
    kMaxWaits = 8,          ///< the ops sleeping on a wait at once
    kMaxForces = 256,       ///< race.cpp's kMaxForces (a Boost's force index)
    kMaxDepth = 8,          ///< ops running ops (a node's death in a node's death ...)
    kNodeSize = 52,         ///< a node in the member (COMPILER.md 60)
    kOpSize = 24,           ///< an op
    kGroupSize = 12         ///< a group's ops
};

/** A node's kind (the member's; compile.py BEH_NODE_KINDS). */
enum NodeKind { kCounter = 1, kBoost = 2, kDelta = 3, kAnim = 4, kTimer = 5 };
/** A node's flags. */
enum { kNodeAlive = 1, kNodeOnce = 2 };
/** An op's type (compile.py BEH_OPS). */
enum OpType { kOpMake = 1, kOpSignal = 2, kOpStop = 3, kOpArm = 4, kOpScript = 5, kOpWait = 6 };
const unsigned int kNone = 0xFFFFFFFFu;
const char* const kKindName[] = {"?", "Counter", "Boost", "AnimDelta", "AnimObject", "UVScroll"};

/** A node as the member gives it. */
struct Node {
    int kind;
    unsigned int handle;    ///< the instance its looks run on, or kNone
    int count;              ///< a Counter's count; a Boost's mode (0: for ever, paused by its timer; 1: timed)
    int life;               ///< frames; 0 or below: none (a Counter's, a timer's; a Boost's timer start)
    float from, to, step;   ///< an animation's frames
    unsigned int flags;     ///< kNodeAlive, kNodeOnce
    int force;              ///< a Boost's force (race.cpp), or -1
    int first3, n3;         ///< its slot 3 ops (its death's)
    int first4, n4;         ///< its slot 4 ops (a Counter's full count)
};

/** An op as the member gives it. */
struct Op {
    int type;
    int node;
    int a, b;
    float c;
    unsigned int script;    ///< the look's compiled script id, or kNone
};

struct GroupOps {
    unsigned int group;
    int first, count;
};

/** A node's state (simulation page). */
struct NodeState {
    signed char alive;      ///< 0 none, 1 there, 2 ended (its death ran its slot 3: still held, inert, until stopped)
    signed char active;     ///< AnimDelta's +12: its step runs on the tick before's value (0x19e688)
    signed char fresh;      ///< made this tick: its first update is the next tick's
    signed char ran;        ///< updated this tick (a Boost pushes; its death after the forces)
    signed char touched;    ///< a rider touched this Boost this tick
    signed char keep;       ///< a Boost lives on this tick without a touch (mode 0, or its timer at 1 or more)
    short mask;             ///< a Counter's counted bits (+54)
    int count;              ///< a Counter's count (+52)
    int life;               ///< a Counter's or a timer's life, a Boost's timer (frames)
    float time;             ///< an animation's time (frames)
    float budget;           ///< an AnimDelta's budget (frames, +104)
};

/** Ops asleep on a wait: they run on AI tick `at` (0: free). */
struct Wait {
    short first, count;
    int at;
};

/** This file's part of the simulation page. */
struct MachineSim {
    int tick;               ///< the AI tick the state is of
    int pad;
    NodeState node[kMaxNodes];
    Wait wait[kMaxWaits];
};
typedef char MachineSimFits[sizeof(MachineSim) <= kPcTracksSimMachinesBytes ? 1 : -1];

Node sNode[kMaxNodes];
Op sOp[kMaxOps];
GroupOps sGroup[kMaxGroupOps];
int sForceNode[kMaxForces];
int sNodes, sOps, sGroups, sTick;
struct cGame* sGame;        ///< the game of the tick running (the looks' world scripts)
int sDepth;
int sMade, sDied, sArmed;   ///< the log's counts this visit

MachineSim& Sim()
{
    return *static_cast<MachineSim*>(PcTracksSimPart(kPcTracksSimMachines));
}

unsigned int Le32(const unsigned char* p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned int)p[3] << 24; }

float LeF(const unsigned char* p)
{
    unsigned int u = Le32(p);
    float f;
    memcpy(&f, &u, 4);
    return f;
}

void RunOps(int first, int count);

/** The look of an op that took effect: its script on its node's instance, or on @p handle. */
void Look(unsigned int script, unsigned int handle)
{
    if (script != kNone && handle != kNone && sGame)
        PcTracksRaceScript(sGame, script, handle);
}

/** Node @p n gone (SSX 2000's die(0), a startstop 0: no slot 3). */
void Kill(int n)
{
    memset(&Sim().node[n], 0, sizeof(NodeState));
    sDied++;
}

/** Node @p n's death with its slot 3 (die(1): 0x122278 / 0x122960): its slot 3 runs and the node stays, inert, until
 *  a startstop ends it; with no slot 3 it is gone. */
void Die(int n)
{
    const Node& d = sNode[n];
    if (!PcRollbackResimulating())
        HostLog("tracks", "machines: tick %d: node %d (%s) ends%s", sTick, n, kKindName[d.kind],
                d.n3 ? ": its slot 3" : "");
    if (!d.n3) {
        Kill(n);
        return;
    }
    Sim().node[n].alive = 2;
    RunOps(d.first3, d.n3);
}

/** A node record on node @p n's instance (0x1234c8): a node there (of its kind: one per instance, the importer's)
 *  is kept, else it is made. @return 1 when made (its look runs) */
int Make(int n)
{
    NodeState& s = Sim().node[n];
    const Node& d = sNode[n];
    if (s.alive)
        return 0;
    memset(&s, 0, sizeof s);
    s.alive = 1;
    s.fresh = 1;
    if (!PcRollbackResimulating())
        HostLog("tracks", "machines: tick %d: node %d (%s) made", sTick, n, kKindName[d.kind]);
    if (d.kind == kCounter) {
        s.count = d.count;
        s.life = d.life;
    } else if (d.kind == kBoost) {
        s.life = d.count == 1 ? d.life : 0;    // 0x127240: +92 the timer, the life in mode 1, 0 in mode 0
    } else if (d.kind == kTimer) {
        s.life = d.life;
    } else {
        s.time = d.from;
        s.active = d.kind == kAnim;            // 0x19cea8: an AnimObject plays at once; AnimDelta 0x19e620 waits
    }
    sMade++;
    return 1;
}

/** Signal @p sig (argument @p arg) to node @p n. @return 1 when it reached a node (its look runs) */
int Signal(int n, int sig, float arg)
{
    NodeState& s = Sim().node[n];
    const Node& d = sNode[n];
    if (!s.alive)
        return 0;                               // an instance holding no node drops it
    if (d.kind == kCounter) {                   // 0x1229d8
        const int bit = arg == 1.0f ? 1 : arg == 2.0f ? 2 : arg == 3.0f ? 4 : arg == 4.0f ? 8 : 0;
        int counted = 0;
        if (sig == 1 && !(s.mask & bit)) {
            s.mask = (short)(s.mask | bit);
            counted = 1;
        } else if (sig == 2 && !(s.mask & bit) && (arg == 1.0f || (s.mask & (bit >> 1)))) {
            s.mask = (short)(s.mask | (arg == 1.0f ? 1 : bit));
            counted = 1;
        } else if (sig == 3) {
            counted = 1;
        }
        if (counted && s.count > 0)
            s.count--;
    } else if (d.kind == kBoost && sig == 1) {
        s.life = d.life;                        // 0x127680: the timer to the life (the argument is not read)
    } else if (d.kind == kDelta && sig == 2) {
        s.budget += arg;                        // 0x19e770
    }
    return 1;
}

/** An animation's step (0x19d348): on its active flag, its time moves on; a play-once animation that reaches its end
 *  frame stops there and dies (die(1)). */
void Step(int n)
{
    NodeState& s = Sim().node[n];
    const Node& d = sNode[n];
    if (!s.active)
        return;
    s.time += d.step;
    if (s.time >= d.to) {
        s.time = d.to;
        Die(n);
    }
}

/** Node @p n's update (once a tick, but the tick it is made). */
void Update(int n)
{
    NodeState& s = Sim().node[n];
    const Node& d = sNode[n];
    s.ran = 1;
    switch (d.kind) {
    case kCounter:                              // 0x122860
        if (s.count <= 0) {
            if (!PcRollbackResimulating())
                HostLog("tracks", "machines: tick %d: Counter %d full: its slot 4", sTick, n);
            RunOps(d.first4, d.n4);             // slot 4, then die(0)
            if (Sim().node[n].alive)
                Kill(n);
        } else if (s.life > 0 && --s.life == 0) {
            Die(n);
        }
        break;
    case kBoost:                                // 0x127440: the touches come from race.cpp's forces
        s.keep = d.count == 0;
        if (s.life > 0) {
            s.life--;
            if (s.life >= 1)
                s.keep = 1;
        }
        break;
    case kDelta:                                // 0x19e688
        if (s.budget >= 0.0f) {
            if (s.budget > 0.0f) {
                const float a = d.step < 0.0f ? -d.step : d.step;
                s.budget = s.budget - a < 0.0f ? 0.0f : s.budget - a;
            }
            const float budget = s.budget;
            Step(n);
            if (Sim().node[n].alive == 1)
                Sim().node[n].active = budget > 0.0f;
        }
        break;
    case kAnim:
        Step(n);
        break;
    case kTimer:                                // 0x1288c0
        if (s.life > 0 && --s.life == 0)
            Die(n);
        break;
    }
}

void RunOps(int first, int count)
{
    if (sDepth >= kMaxDepth || first < 0 || count <= 0 || first + count > sOps)
        return;
    sDepth++;
    for (int i = first; i < first + count; i++) {
        const Op& o = sOp[i];
        switch (o.type) {
        case kOpMake:
            if (Make(o.node))
                Look(o.script, sNode[o.node].handle);
            break;
        case kOpSignal:
            if (Signal(o.node, o.a, o.c))
                Look(o.script, sNode[o.node].handle);
            break;
        case kOpStop:
            if (Sim().node[o.node].alive) {
                if (o.a)
                    Die(o.node);
                else
                    Kill(o.node);
            }
            break;
        case kOpArm:
            PcTracksRaceArm((unsigned int)o.a);
            sArmed++;
            if (!PcRollbackResimulating())
                HostLog("tracks", "machines: tick %d: toggle group %d armed again", sTick, o.a);
            break;
        case kOpScript:
            Look(o.script, (unsigned int)o.a);
            break;
        case kOpWait: {
            Wait* w = 0;
            for (int k = 0; k < kMaxWaits && !w; k++)
                if (!Sim().wait[k].at)
                    w = &Sim().wait[k];
            if (!w) {                           // the importer's tracks never sleep 8 at once
                if (!PcRollbackResimulating())
                    HostLog("tracks", "machines: more than %d waits at once: ops %d-%d run now", (int)kMaxWaits,
                            o.a, o.a + o.b - 1);
                RunOps(o.a, o.b);
                break;
            }
            w->first = (short)o.a;
            w->count = (short)o.b;
            w->at = sTick + PcTracksDelayTicks(o.c);
            break;
        }
        }
    }
    sDepth--;
}

} // namespace

extern "C" unsigned int PcTracksMachinesLoad(const unsigned char* p, unsigned int len, int nForces,
                                             unsigned int nGroups)
{
    PcTracksMachinesClear();
    if (len < 12)
        return 0;
    const unsigned int nn = Le32(p), no = Le32(p + 4), ng = Le32(p + 8);
    if (nn > kMaxNodes || no > kMaxOps || ng > kMaxGroupOps || len != 12 + kNodeSize * nn + kOpSize * no +
                                                                         kGroupSize * ng)
        return 0;
    const unsigned char* q = p + 12;
    for (unsigned int i = 0; i < nn; i++, q += kNodeSize) {
        Node& d = sNode[i];
        d.kind = (int)Le32(q);
        d.handle = Le32(q + 4);
        d.count = (int)Le32(q + 8);
        d.life = (int)Le32(q + 12);
        d.from = LeF(q + 16);
        d.to = LeF(q + 20);
        d.step = LeF(q + 24);
        d.flags = Le32(q + 28);
        d.force = (int)Le32(q + 32);
        d.first3 = (int)Le32(q + 36);
        d.n3 = (int)Le32(q + 40);
        d.first4 = (int)Le32(q + 44);
        d.n4 = (int)Le32(q + 48);
        const int anim = d.kind == kDelta || d.kind == kAnim;
        if (d.kind < kCounter || d.kind > kTimer || (d.flags & ~(unsigned int)(kNodeAlive | kNodeOnce)) ||
            ((d.flags & kNodeAlive) && d.kind != kBoost) || (anim && (!(d.from < d.to) || !(d.step > 0.0f) ||
                                                                    !(d.flags & kNodeOnce))) ||
            (d.kind == kBoost) != (d.force >= 0) || d.force >= nForces || d.force >= kMaxForces ||
            (d.kind == kBoost && d.count != 0 && d.count != 1) || d.life > 36000 || d.count < 0 ||
            d.first3 < 0 || d.n3 < 0 || d.first3 + d.n3 > (int)no || d.first4 < 0 || d.n4 < 0 ||
            d.first4 + d.n4 > (int)no || (d.n4 && d.kind != kCounter))
            return 0;
    }
    for (unsigned int i = 0; i < no; i++, q += kOpSize) {
        Op& o = sOp[i];
        o.type = (int)Le32(q);
        o.node = (int)Le32(q + 4);
        o.a = (int)Le32(q + 8);
        o.b = (int)Le32(q + 12);
        o.c = LeF(q + 16);
        o.script = Le32(q + 20);
        const int onNode = o.type == kOpMake || o.type == kOpSignal || o.type == kOpStop;
        if (o.type < kOpMake || o.type > kOpWait || (onNode != (o.node >= 0 && o.node < (int)nn)) ||
            (!onNode && o.node != -1) || (o.type == kOpStop && o.a != 0 && o.a != 1) ||
            (o.type == kOpArm && (o.a < 0 || (unsigned int)o.a >= nGroups)) ||
            (o.type == kOpWait && (o.a < 0 || o.b <= 0 || o.a + o.b > (int)no || !(o.c > 0.0f && o.c <= 600.0f))) ||
            ((o.type == kOpMake || o.type == kOpSignal || o.type == kOpScript) && o.script != kNone &&
             (o.type == kOpScript ? (unsigned int)o.a == kNone : sNode[o.node].handle == kNone)))
            return 0;
    }
    for (unsigned int i = 0; i < ng; i++, q += kGroupSize) {
        GroupOps& g = sGroup[i];
        g.group = Le32(q);
        g.first = (int)Le32(q + 4);
        g.count = (int)Le32(q + 8);
        if (g.group >= nGroups || g.first < 0 || g.count < 0 || g.first + g.count > (int)no)
            return 0;
    }
    for (unsigned int i = 0; i < nn; i++)
        if (sNode[i].force >= 0) {
            if (sForceNode[sNode[i].force] >= 0)
                return 0;                       // one node a force
            sForceNode[sNode[i].force] = (int)i;
        }
    sNodes = (int)nn;
    sOps = (int)no;
    sGroups = (int)ng;
    PcTracksSimClear(kPcTracksSimMachines);
    Sim().tick = -2;                            // no tick yet: the first is a start
    HostLog("tracks", "machines: %d effect node(s), %d op(s), %d toggle group(s) with ops", sNodes, sOps, sGroups);
    return len;
}

extern "C" void PcTracksMachinesClear(void)
{
    if (sNodes)
        HostLog("tracks", "machines: %d node(s) made, %d gone, %d trigger(s) armed this visit", sMade, sDied, sArmed);
    sNodes = sOps = sGroups = 0;
    sMade = sDied = sArmed = 0;
    for (int k = 0; k < kMaxForces; k++)
        sForceNode[k] = -1;
    PcTracksSimClear(kPcTracksSimMachines);
}

extern "C" void PcTracksMachinesBegin(struct cGame* game, int tick)
{
    if (!sNodes)
        return;
    sGame = game;
    sTick = tick;
    MachineSim& m = Sim();
    if (m.tick == tick - 1 && tick > 0) {
        m.tick = tick;
        return;
    }
    memset(&m, 0, sizeof m);                    // the race's first tick, a restart: the start state
    m.tick = tick;
    for (int n = 0; n < sNodes; n++)
        if (sNode[n].flags & kNodeAlive) {
            m.node[n].alive = 1;
            m.node[n].life = sNode[n].count == 1 ? sNode[n].life : 0;
        }
}

extern "C" void PcTracksMachinesGroup(struct cGame* game, unsigned int group)
{
    sGame = game;
    for (int k = 0; k < sGroups; k++)
        if (sGroup[k].group == group)
            RunOps(sGroup[k].first, sGroup[k].count);
}

extern "C" void PcTracksMachinesTick(struct cGame* game)
{
    if (!sNodes)
        return;
    sGame = game;
    MachineSim& m = Sim();
    for (int k = 0; k < kMaxWaits; k++)
        if (m.wait[k].at && sTick >= m.wait[k].at) {
            const int first = m.wait[k].first, count = m.wait[k].count;
            m.wait[k].at = 0;
            RunOps(first, count);
        }
    for (int n = 0; n < sNodes; n++)
        m.node[n].ran = m.node[n].touched = 0;
    for (int n = 0; n < sNodes; n++)
        if (m.node[n].alive == 1 && !m.node[n].fresh)
            Update(n);
    for (int n = 0; n < sNodes; n++)
        m.node[n].fresh = 0;
}

extern "C" int PcTracksMachinesForceOn(int force)
{
    if (force < 0 || force >= kMaxForces || sForceNode[force] < 0)
        return 1;
    const int n = sForceNode[force];
    const NodeState& s = Sim().node[n];
    return s.alive == 1 && s.ran && (sNode[n].count == 1 || s.life == 0);   // mode 0: paused while its timer runs
}

extern "C" void PcTracksMachinesTouched(int force)
{
    if (force >= 0 && force < kMaxForces && sForceNode[force] >= 0)
        Sim().node[sForceNode[force]].touched = 1;
}

extern "C" void PcTracksMachinesForcesDone(struct cGame* game)
{
    if (!sNodes)
        return;
    sGame = game;
    for (int n = 0; n < sNodes; n++) {
        const NodeState& s = Sim().node[n];
        if (sNode[n].kind == kBoost && s.alive == 1 && s.ran && !s.keep && !s.touched)
            Die(n);                             // 0x127440: no time left and no rider on it
    }
}
