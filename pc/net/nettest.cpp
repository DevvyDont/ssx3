// pc/net/nettest.cpp: the online session's self-test (round N1B; docs/online/SESSION.md). Host build only.
//
// PcNetSelfTest runs the unit tests (quantisation against cInputSync's formulas, the packet codecs and a fuzz of their
// decoders, the conditioner's loss and delay) and then a loopback race: a server and two clients in this process,
// over real UDP sockets on 127.0.0.1, each with its own clock (the clients' skewed by seconds), driving a fake
// simulation (a state folded from every slot's input each tick, with a ring of saved states for rollback) from
// scripted pads (sticks that wander, short button presses). It checks that every confirmed hash agrees, that the final
// states agree tick for tick, and that no scripted press is lost. tools/pc/net_selftest.sh builds it as its own
// binary (PC_NET_SELFTEST_MAIN) for Linux and Windows; in the game it is linked but never called. Round N3A: the
// secure layer's tests (pc/net/sectest.cpp), races with connect tokens ("secure" in a race's spec), the fuzz
// (--fuzz SECONDS) and the backend's stand-ins (--gen-key FILE, --issue-token SPEC). Round L4: the input log's
// encoding, file and refusals (pc/net/inputlog.h; TestInputLog).
#include "inputlog.h"
#include "statehash.h"
#include "session.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

enum {
    kSlots = 2,
    kPeriodNs = 16683333,       ///< the NTSC vblank (the game's tick)
    kMaxTicks = 20000
};

int gFails;
int gSkipped;                    ///< secure races skipped: a build without Monocypher (PcSecAvailable 0)

#define CHECK(cond, ...)                                                                                              \
    do {                                                                                                              \
        if (!(cond)) {                                                                                                \
            gFails++;                                                                                                 \
            fprintf(stderr, "[selftest] FAIL %s:%d: ", __FILE__, __LINE__);                                           \
            fprintf(stderr, __VA_ARGS__);                                                                             \
            fprintf(stderr, "\n");                                                                                    \
        }                                                                                                             \
    } while (0)

/** A small deterministic random stream (tests only). */
uint32_t Mix(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

// ---- unit tests -----------------------------------------------------------------------------------------------------

void TestQuantise(void)
{
    float v[kNetButtons], w[kNetButtons];
    PcNetPad p, q;
    unsigned char buf[32];
    int i, k, bad = 0;
    for (k = 0; k <= 1000; k++) {
        for (i = 0; i < kNetButtons; i++) {
            v[i] = (float)((k * 7 + i * 13) % 1001) / 1000.0f;
        }
        PcNetQuantise(v, &p);
        PcNetDecode(&p, w);
        for (i = 0; i < kNetButtons; i++) {
            unsigned char e = (unsigned char)(int)(v[i] * 255.0f);
            float d = e ? e * 0.003921568859368563f : 0.0f;
            bad += p.q[i] != e || w[i] != d;
        }
        PcNetQuantise(w, &q);                   // the decoded sample quantises back to itself (R4: sent == used)
        bad += !!memcmp(p.q, q.q, sizeof p.q);
        bad += PcNetPadUnpack(buf, PcNetPadPack(&p, buf), &q) < 0 || memcmp(p.q, q.q, sizeof p.q);
    }
    CHECK(bad == 0, "quantise / decode / pack: %d differences", bad);
}

/**
 * Round N5: the load cap's due test and the count of present slots (a zeroed server: no socket); a desync not
 * recovered (PcNetClientWatchOn): no resync, the hashes unchecked, watching, a later loss of sync ignored.
 */
void TestFinishAndCap(void)
{
    // (on the heap: the two structs are over 64 KB, and nettest.cpp links into the game too)
    PcNetServer* sp = (PcNetServer*)calloc(1, sizeof *sp);
    PcNetClient* cp = (PcNetClient*)calloc(1, sizeof *cp);
    if (!sp || !cp) {
        free(sp);
        free(cp);
        CHECK(0, "no memory for the finish / cap checks");
        return;
    }
    sp->cfg.numSlots = 3;
    CHECK(!PcNetServerLoadDue(sp, 5000), "no deadline, no cap: not due");
    sp->loadCapNs = 4000;
    CHECK(!PcNetServerLoadDue(sp, 3999) && PcNetServerLoadDue(sp, 4000), "the load cap falls at its time");
    sp->cl[0].used = sp->cl[1].used = sp->cl[1].absent = 1;
    CHECK(PcNetServerPresent(sp) == 1, "present slots: used and not absent (%d)", PcNetServerPresent(sp));
    cp->state = kNetStarted;
    cp->resync = 1;
    cp->ctrl = kNetCtrlCatchUp;
    PcNetClientWatchOn(cp, "the self-test");
    CHECK(!PcNetClientResyncWanted(cp) && cp->unchecked && cp->ctrl == kNetCtrlWatch && cp->caughtUp,
          "watch on: no resync, unchecked, watching");
    PcNetClientLostSync(cp, 900, 0, "the self-test");
    CHECK(!PcNetClientResyncWanted(cp) && cp->st.desyncs == 0, "watch on: a later loss of sync is ignored");
    free(sp);
    free(cp);
}

/** Round ACLOG (docs/online/SESSION.md 45): the time a pad is in use (PcNetHandsTick). */
void TestHands(void)
{
    PcNetPad none, held, pad;
    memset(&none, 0, sizeof none);
    held = none;
    held.q[22] = 255;
    PcNetHands h;
    memset(&h, 0, sizeof h);
    for (int t = 0; t < 5000; t++) {
        PcNetHandsTick(&h, &held, 0);
    }
    CHECK(h.ticks == 0, "hands: a stick wedged up from the start is nobody's (%u ticks)", h.ticks);
    memset(&h, 0, sizeof h);
    PcNetHandsTick(&h, &none, 0);
    for (int t = 0; t < 1200; t++) {
        pad = none;
        pad.q[20] = (unsigned char)(t % 15);
        PcNetHandsTick(&h, &pad, 0);
    }
    CHECK(h.ticks == 0, "hands: a worn stick's tremble is nobody's (%u ticks)", h.ticks);
    for (int t = 0; t < 1800; t++) {        // a turn each 5 s, 30 s; then the pad put down
        PcNetHandsTick(&h, t / 300 % 2 ? &none : &held, 0);
    }
    CHECK(h.ticks == 1800, "hands: a change each 5 s is in use all along (%u of 1800 ticks)", h.ticks);
    for (int t = 0; t < 5000; t++) {
        PcNetHandsTick(&h, &none, 0);
    }
    CHECK(h.ticks == 1501, "hands: put down, its quiet run counts no more (%u ticks, 1501 to the last change)", h.ticks);
    for (int t = 0; t < 600; t++) {
        PcNetHandsTick(&h, t / 30 % 2 ? &none : &held, 1);
    }
    CHECK(h.ticks == 1501, "hands: the bot's pad is nobody's (%u ticks)", h.ticks);
    PcNetHandsTick(&h, &held, 0);
    CHECK(h.ticks == 1502, "hands: the player back with a change (%u ticks)", h.ticks);
}

/**
 * Round R2 (RANKED.md Q-R16): the riding line's quiet ticks (PcNetRideStill). No input at all is quiet at any speed
 * (30 s of it is idle); a held tuck at speed never is; the same held pad with the rider stuck is (R1's rule); any
 * change, or the run's first tick, starts again.
 */
void TestRideStill(void)
{
    PcNetPad none, tuck, turn;
    memset(&none, 0, sizeof none);
    tuck = none;
    tuck.q[22] = 255;               // the left stick up (INPUT.md: 20-23 the left stick L R U D)
    turn = tuck;
    turn.q[20] = 128;
    unsigned int s = PcNetRideStill(0, &none, NULL, 0);
    CHECK(s == 0 && PcNetPadNeutral(&none) && !PcNetPadNeutral(&tuck), "ride still: the first tick; neutral");
    for (int t = 0; t < 1800; t++) {
        s = PcNetRideStill(s, &none, &none, 0);
    }
    CHECK(s == 1800, "ride still: 30 s with no input at speed: %u quiet ticks (idle from 1800)", s);
    unsigned int k = 0;
    for (int t = 0; t < 3000; t++) {
        k = PcNetRideStill(k, &tuck, &tuck, 0);
    }
    CHECK(k == 0, "ride still: a held tuck at speed is riding (%u)", k);
    for (int t = 0; t < 1800; t++) {
        k = PcNetRideStill(k, &tuck, &tuck, 1);
    }
    CHECK(k == 1800, "ride still: the same pad while stuck (R1's rule): %u", k);
    CHECK(PcNetRideStill(k, &turn, &tuck, 1) == 0 && PcNetRideStill(s, &tuck, &none, 0) == 0
          && PcNetRideStill(s, &none, &tuck, 0) == 0, "ride still: a change starts again");
}

/**
 * Round R2 (RANKED.md 3.6): a ranked match's minimum players at the go. With fewer connected than cfg.minHumans when
 * the go falls due (here the load cap), the server calls the race off (calledOff, no go); with no minimum the go
 * comes as before. A slot that said goodbye on its loading screen counts as not there.
 */
void TestRankedCallOff(void)
{
    PcNetServer* sp = (PcNetServer*)calloc(1, sizeof *sp);
    PcNetServerCfg cfg;
    if (!sp) {
        CHECK(0, "no memory for the call-off checks");
        return;
    }
    for (int min = 2; min >= 0; min -= 2) {
        memset(&cfg, 0, sizeof cfg);
        PlatNetResolve("127.0.0.1", 0, &cfg.bind);
        cfg.numSlots = 3;
        cfg.minHumans = min;
        cfg.loadCapMs = 20;
        cfg.desc = "selftest race\n";
        if (PcNetServerOpen(sp, &cfg) < 0) {
            CHECK(0, "the call-off checks' server (min %d) did not open", min);
            break;
        }
        uint64_t t0 = PlatNetNowNs();
        if (min) {
            sp->cl[0].used = 1;             // slot 0: a player, still loading
            sp->cl[0].lastInNs = t0;
            sp->cl[1].used = sp->cl[1].absent = 1;      // slot 1: said goodbye on its loading screen; slot 2: none
            sp->cl[1].lastInNs = t0;
        }
        while (!sp->goNs && !sp->calledOff && PlatNetNowNs() - t0 < 2000000000ull) {
            PcNetServerPoll(sp, PlatNetNowNs());
            PlatNetSleepUs(2000);
        }
        if (min) {
            CHECK(sp->calledOff && !sp->goNs, "min_humans 2 with 1 player at the go: called off, no go (%d, %llu)",
                  sp->calledOff, (unsigned long long)sp->goNs);
        } else {
            CHECK(!sp->calledOff && sp->goNs, "no min_humans: the load cap's go as before (%d, %llu)", sp->calledOff,
                  (unsigned long long)sp->goNs);
        }
        PcNetServerShutdown(sp);
    }
    // round R5C: every player loaded, so the go waits out its lead and SYNCING; slot 2 quits in between (a goodbye on
    // its loading screen): at the go's time it is a no-show (once), and the match goes on with min 2, is called off
    // with min 3
    for (int min = 2; min <= 3; min++) {
        memset(sp, 0, sizeof *sp);
        memset(&cfg, 0, sizeof cfg);
        PlatNetResolve("127.0.0.1", 0, &cfg.bind);
        cfg.numSlots = 3;
        cfg.minHumans = min;
        cfg.goSyncMs = 20;              // (the go 220 ms ahead: under kNetPauseMs between the polls)
        cfg.desc = "selftest race\n";
        if (PcNetServerOpen(sp, &cfg) < 0) {
            CHECK(0, "the go-time checks' server (min %d) did not open", min);
            break;
        }
        uint64_t t0 = PlatNetNowNs();
        for (int i = 0; i < 3; i++) {
            sp->cl[i].used = sp->cl[i].loaded = sp->cl[i].ready = 1;    // (ready: the test sends no GO to it)
            sp->cl[i].peer = -1;
            sp->cl[i].lastInNs = t0;
        }
        PcNetServerPoll(sp, t0);
        CHECK(sp->goNs > t0 && !sp->calledOff && !sp->noShows, "every player loaded: the go is decided, no no-show");
        sp->cl[2].absent = 1;               // slot 2 says goodbye on SYNCING
        PcNetServerPoll(sp, sp->goNs - 1);
        CHECK(!sp->noShows && !sp->goTimeChecked, "before the go's time: nothing yet (%u)", sp->noShows);
        PcNetServerPoll(sp, sp->goNs);
        PcNetServerPoll(sp, sp->goNs + 1000000ull);
        CHECK(sp->noShows == 4u && sp->goTimeChecked, "at the go's time: slot 2 a no-show (%u)", sp->noShows);
        CHECK(sp->calledOff == (min == 3), "min_humans %d with 2 players at the go's time: %s (%d)", min,
              min == 3 ? "called off" : "it runs", sp->calledOff);
        PcNetServerShutdown(sp);
    }
    free(sp);
}

void TestCodecs(void)
{
    static PcNetFrameMsg f, g;
    static PcNetInputMsg in, in2;
    unsigned char buf[kNetMaxPacket], junk[kNetMaxPacket];
    PcNetBuf b;
    PcNetClock k = { 123456789u, 42u, 7u }, k2;
    PcNetAcceptMsg a, a2;
    int i, s, n, t;
    memset(&a, 0, sizeof a);
    a.nonce = 99;
    a.raceId = 5;
    a.slot = 1;
    a.numSlots = 2;
    a.slotRider[1] = 3;
    strcpy(a.desc, "track=1\nseed=77\n");
    a.descLen = (uint16_t)strlen(a.desc);
    a.partLen = a.descLen;
    PcNetBufInit(&b, buf, sizeof buf, 0);
    n = PcNetWriteAccept(&b, &k, &a);
    PcNetBufInit(&b, buf, sizeof buf, n);
    CHECK(PcNetReadHead(&b, &k2) == kNetMsgAccept && PcNetReadAccept(&b, &a2) && a2.slot == 1 && a2.slotRider[1] == 3
          && !strcmp(a2.desc, a.desc) && k2.sendUs == k.sendUs && k2.holdUs == 7u, "accept round trip");
    {   // round N8 (protocol 7): a descriptor of two parts read into one message; a part past its end refused
        static PcNetAcceptMsg big, got;
        int ok = 1;
        memset(&big, 0, sizeof big);
        memset(&got, 0, sizeof got);
        big.nonce = 7;
        big.numSlots = 1;
        for (i = 0; i < 1500; i++) {
            big.desc[i] = (char)('a' + i % 26);
        }
        big.descLen = 1500;
        for (i = 0; i < big.descLen; i += kNetDescPart) {
            big.partOffset = (uint16_t)i;
            big.partLen = (uint16_t)(big.descLen - i < kNetDescPart ? big.descLen - i : kNetDescPart);
            PcNetBufInit(&b, buf, sizeof buf, 0);
            n = PcNetWriteAccept(&b, &k, &big);
            PcNetBufInit(&b, buf, sizeof buf, n);
            ok &= n > 0 && n <= kNetMaxPacket && PcNetReadHead(&b, &k2) == kNetMsgAccept && PcNetReadAccept(&b, &got);
        }
        CHECK(ok && got.descLen == 1500 && !memcmp(got.desc, big.desc, 1500) && !got.desc[1500], "accept in two parts");
        big.partOffset = kNetDescPart;
        big.partLen = 600;          // 1000 + 600 > 1500
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteAccept(&b, &k, &big);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgAccept && !PcNetReadAccept(&b, &got),
              "accept part past the end refused");
    }
    {   // round SV1: protocol 14's WATCH (a spectator's rider, or none) and WATCHERS (each rider's spectators)
        const uint8_t counts[kNetRiders] = {0, 4, 1, 0, 2, 3};
        uint8_t got[kNetRiders] = {9, 9, 9, 9, 9, 9};
        int r = -5;
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteWatch(&b, &k, 5);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgWatch && PcNetReadWatch(&b, &r) && r == 5, "watch round trip");
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteWatch(&b, &k, -1);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgWatch && PcNetReadWatch(&b, &r) && r == -1, "watch: no rider");
        buf[n - 1] = 6;             // past the riders
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgWatch && !PcNetReadWatch(&b, &r), "watch: rider 6 refused");
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteWatchers(&b, &k, counts);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgWatchers && PcNetReadWatchers(&b, got) && !memcmp(got, counts, 6),
              "watchers round trip");
        PcNetBufInit(&b, buf, sizeof buf, n - 1);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgWatchers && !PcNetReadWatchers(&b, got), "watchers: short refused");
    }
    {   // round K2: protocol 15's CAREER (an online career's command or its echo)
        PcNetCareerMsg cm = {3, 0x0601, 513, 70001}, cm2;
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteCareer(&b, &k, &cm);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgCareer && PcNetReadCareer(&b, &cm2) && cm2.kind == 3
              && cm2.arg == 0x0601 && cm2.seq == 513 && cm2.tick == 70001, "career round trip");
        PcNetBufInit(&b, buf, sizeof buf, n - 1);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgCareer && !PcNetReadCareer(&b, &cm2), "career: short refused");
    }
    {   // round SR1: protocol 16's RESTART (a solo event's restart request, the stage it is for)
        int stage = -1;
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteRestartReq(&b, &k, 131);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgRestartReq && PcNetReadRestartReq(&b, &stage) && stage == 131,
              "restart round trip");
        PcNetBufInit(&b, buf, sizeof buf, n - 1);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgRestartReq && !PcNetReadRestartReq(&b, &stage),
              "restart: short refused");
    }
    {   // round K12b: protocol 17's JOIN (a snapshot join's part, relayed by the server)
        static PcNetJoinMsg jm, jm2;
        memset(&jm, 0, sizeof jm);
        jm.kind = kNetJoinData;
        jm.slot = 1;
        jm.stream = 3;
        jm.flags = 2;
        jm.a = 70000;
        jm.b = 2048;
        jm.bits = 0x8000000000000001ull;
        jm.len = kNetJoinPart;
        for (int i = 0; i < kNetJoinPart; i++)
            jm.data[i] = (uint8_t)(i * 7);
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteJoin(&b, &k, &jm);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(n > 0 && n <= kNetMaxPacket && PcNetReadHead(&b, &k2) == kNetMsgJoin && PcNetReadJoin(&b, &jm2)
              && jm2.kind == kNetJoinData && jm2.slot == 1 && jm2.stream == 3 && jm2.flags == 2 && jm2.a == 70000
              && jm2.b == 2048 && jm2.bits == jm.bits && jm2.len == kNetJoinPart
              && !memcmp(jm2.data, jm.data, kNetJoinPart), "join round trip (a whole part fits a datagram)");
        PcNetBufInit(&b, buf, sizeof buf, n - 1);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgJoin && !PcNetReadJoin(&b, &jm2), "join: short refused");
        buf[13 + 20] = 0xFF;                // the length past a part
        buf[13 + 21] = 0xFF;
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgJoin && !PcNetReadJoin(&b, &jm2), "join: a length past a part refused");
    }
    {   // round OL1a: protocol 10's heats: START's heat and first tick, READY's heat, the host's END request
        PcNetStartMsg st = {5, 16683333, 0, 2, 4050}, st2;
        int heat = -1;
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteStart(&b, &k, &st);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgStart && PcNetReadStart(&b, &st2) && st2.heat == 2
              && st2.firstTick == 4050, "start's heat and first tick");
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteReadyHeat(&b, &k, 3);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgReady && PcNetReadReady(&b, &heat) && heat == 3, "ready's heat");
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteEndReq(&b, &k);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgEndReq, "the host's end request's type");
    }
    {   // round H3: protocol 5's load messages and START's late byte
        PcNetStartMsg st = {5, 16683333, 1}, st2;
        PcNetLoadStateMsg ls, ls2;
        int pct = -1;
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteStart(&b, &k, &st);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgStart && PcNetReadStart(&b, &st2) && st2.late == 1, "start's late byte");
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteLoading(&b, &k, 73);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgLoading && PcNetReadLoading(&b, &pct) && pct == 73,
              "loading round trip");
        memset(&ls, 0, sizeof ls);
        ls.numSlots = 3;
        ls.state[0] = kNetLoadReady;
        ls.state[1] = 40;
        ls.state[2] = kNetLoadAuto;
        ls.pingMs[0] = 31;
        ls.pingMs[1] = kNetNoPing;
        ls.pingMs[2] = 1234;
        ls.deadlineMs = 12345;
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteLoadState(&b, &k, &ls);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgLoadState && PcNetReadLoadState(&b, &ls2) && ls2.numSlots == 3
              && ls2.state[1] == 40 && ls2.state[2] == kNetLoadAuto && ls2.deadlineMs == 12345
              && ls2.pingMs[0] == 31 && ls2.pingMs[1] == kNetNoPing && ls2.pingMs[2] == 1234,
              "load state round trip (round LS: each slot's ping)");
        PcNetGoMsg go, go2;
        go.goUs = 0xFEDCBA98u;
        go.why = kNetGoDeadline;
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteGo(&b, &k, &go);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgGo && PcNetReadGo(&b, &go2) && go2.goUs == go.goUs
              && go2.why == kNetGoDeadline, "go round trip (round OL3)");
        PcNetBufInit(&b, buf, sizeof buf, 0);
        n = PcNetWriteLoading(&b, &k, kNetLoadReady);
        PcNetBufInit(&b, buf, sizeof buf, n);
        CHECK(PcNetReadHead(&b, &k2) == kNetMsgLoading && PcNetReadLoading(&b, &pct) && pct == kNetLoadReady,
              "loading's loaded (101, round OL3)");
    }
    memset(&f, 0, sizeof f);
    f.inputAck = 10;
    f.serverTick = 12;
    f.earlyMean = -300;
    f.earlySpread = 600;
    f.numSlots = kSlots;
    f.numHashes = 2;
    f.hashTick[0] = 30;
    f.hash[0] = 0x0123456789ABCDEFull;
    f.hashTick[1] = 0;
    f.hash[1] = 1;
    f.firstTick = 3;
    f.count = kNetMaxRun;
    for (i = 0; i < kNetMaxRun; i++) {
        for (s = 0; s < kSlots; s++) {
            f.frame[i].flags[s] = (uint8_t)(i & 3);
            for (t = 0; t < kNetButtons; t++) {
                f.frame[i].pad[s].q[t] = (Mix((uint32_t)(i * 100 + s * 30 + t)) & 3) ? 0 : (uint8_t)(1 + i + t);
            }
        }
    }
    PcNetBufInit(&b, buf, sizeof buf, 0);
    n = PcNetWriteFrame(&b, &k, &f);
    CHECK(n > 0 && n <= kNetMaxPacket && f.count > 0, "frame write: %d bytes, %d frames", n, f.count);
    PcNetBufInit(&b, buf, sizeof buf, n);
    CHECK(PcNetReadHead(&b, &k2) == kNetMsgFrame && PcNetReadFrame(&b, &g), "frame read");
    CHECK(g.count == f.count && g.hash[0] == f.hash[0] && g.earlyMean == -300 && g.frame[2].tick == 5
          && !memcmp(g.frame[f.count - 1].pad, f.frame[f.count - 1].pad, sizeof(PcNetPad) * kSlots)
          && g.frame[1].flags[1] == 1, "frame round trip");
    memset(&in, 0, sizeof in);
    in.frameAck = -1;
    in.simTick = 9;
    in.firstTick = 4;
    in.count = 6;
    in.pad[5].q[20] = 200;
    PcNetBufInit(&b, buf, sizeof buf, 0);
    n = PcNetWriteInput(&b, &k, &in);
    PcNetBufInit(&b, buf, sizeof buf, n);
    CHECK(PcNetReadHead(&b, &k2) == kNetMsgInput && PcNetReadInput(&b, &in2) && in2.count == 6
          && in2.pad[5].q[20] == 200 && in2.frameAck == -1, "input round trip");
    // fuzz: every truncation and random corruption must decode cleanly or be refused
    for (i = 0; i < 20000; i++) {
        int len = (int)(Mix((uint32_t)i) % (uint32_t)n) + 1;
        memcpy(junk, buf, (size_t)n);
        if (i & 1) {
            junk[Mix((uint32_t)i * 3u) % (uint32_t)len] ^= (unsigned char)(1u << (i % 8));
        }
        PcNetBufInit(&b, junk, sizeof junk, len);
        switch (PcNetReadHead(&b, &k2)) {
        case kNetMsgInput: PcNetReadInput(&b, &in2); break;
        case kNetMsgFrame: PcNetReadFrame(&b, &g); break;
        case kNetMsgAccept: PcNetReadAccept(&b, &a2); break;
        default: break;
        }
    }
}

void TestConditioner(void)
{
    PcNetSimCfg c;
    PcNetTransport a, z;
    PlatNetAddr lo, to, from;
    unsigned char msg[64];
    int i, n, peer, got = 0, pz;
    double sumMs = 0, maxMs = 0, minMs = 1e9;
    CHECK(PcNetSimParse("lat=50,jit=10,loss=2", &c) == 1 && c.latMs == 50 && c.jitMs == 10 && c.lossPct == 2.0f,
          "parse");
    CHECK(PcNetSimParse("lat=x", &c) < 0 && PcNetSimParse("", &c) == 0, "parse errors");
    PcNetSimParse("lat=40,jit=10,loss=5", &c);
    PlatNetResolve("127.0.0.1", 0, &lo);
    CHECK(PcNetTransportOpen(&a, &lo, &c) == 0, "open a");
    c.latMs = 0;
    c.jitMs = 0;
    c.lossPct = 0;
    CHECK(PcNetTransportOpen(&z, &lo, &c) == 0, "open z");
    PlatNetResolve("127.0.0.1", PlatUdpLocalPort(z.sock), &to);
    pz = PcNetPeerFind(&a, &to, 1);
    for (i = 0; i < 1000; i++) {
        uint64_t now = PlatNetNowNs();
        memcpy(msg, &now, sizeof now);
        PcNetSend(&a, pz, msg, sizeof now, now);
        PlatNetSleepUs(200);
        while ((n = PcNetRecv(&z, PlatNetNowNs(), &from, &peer, msg, sizeof msg)) > 0) {
            uint64_t sent;
            double ms;
            memcpy(&sent, msg, sizeof sent);
            ms = (double)(PlatNetNowNs() - sent) / 1e6;
            sumMs += ms;
            maxMs = ms > maxMs ? ms : maxMs;
            minMs = ms < minMs ? ms : minMs;
            got++;
        }
    }
    for (i = 0; i < 200; i++) {
        PlatNetSleepUs(500);
        PcNetFlush(&a, PlatNetNowNs());
        while ((n = PcNetRecv(&z, PlatNetNowNs(), &from, &peer, msg, sizeof msg)) > 0) {
            uint64_t sent;
            double ms;
            memcpy(&sent, msg, sizeof sent);
            ms = (double)(PlatNetNowNs() - sent) / 1e6;
            sumMs += ms;
            maxMs = ms > maxMs ? ms : maxMs;
            minMs = ms < minMs ? ms : minMs;
            got++;
        }
    }
    fprintf(stderr, "[selftest] conditioner lat=40 jit=10 loss=5 one way: %d of 1000 arrived, delay %.1f / %.1f / "
            "%.1f ms (min / mean / max)\n", got, minMs, got ? sumMs / got : 0.0, maxMs);
    CHECK(got >= 920 && got <= 975, "loss: %d of 1000 arrived (5%% expected)", got);
    CHECK(minMs >= 19.9 && maxMs <= 33.0 && sumMs / got > 23.0 && sumMs / got < 28.0, "delay 20 + 0..10 ms");
    PcNetTransportClose(&a);
    PcNetTransportClose(&z);
}

// ---- the loopback race --------------------------------------------------------------------------------------------

/** The scripted pad of slot @p s at tick @p t: wandering sticks, a tuck held for a while, short presses. */
void Script(int s, int t, PcNetPad* p)
{
    int seg = t / 37, i;
    uint32_t h = Mix((uint32_t)(s * 1000003 + seg));
    memset(p, 0, sizeof *p);
    p->q[20 + (h & 3)] = (uint8_t)(64 + (h >> 8) % 192);        // a left stick half-axis
    if ((h >> 4) & 1) {
        p->q[12] = 255;                                         // a held button (tuck) for the segment
    }
    for (i = 0; i < 3; i++) {
        // short presses: 1-3 ticks at a pseudo-random point of each 50-tick window
        uint32_t w = Mix((uint32_t)(s * 7919 + (t / 50) * 31 + i));
        int start = (t / 50) * 50 + (int)(w % 45), len = 1 + (int)((w >> 8) % 3);
        if (t >= start && t < start + len) {
            p->q[i * 2] = 255;
        }
    }
}

/** The fake simulation: a state folded from each tick's pads (any input difference changes every later state). */
uint64_t Step(uint64_t state, int tick, const PcNetPad* pads)
{
    uint64_t h = state ^ (uint64_t)(uint32_t)tick * 0x9E3779B97F4A7C15ull;
    int s, i;
    for (s = 0; s < kSlots; s++) {
        for (i = 0; i < kNetButtons; i++) {
            h = (h ^ pads[s].q[i]) * 0x100000001B3ull;
        }
    }
    return h;
}

/** A scenario of the loopback race (Race's spec after the conditioner: "key=value" items). */
struct Scenario {
    int hitchMs;                ///< hitch=MS: client 1 stalls MS ms once at the race's middle (its inputs come late)
    int dropTick, dropMs;       ///< drop=T:MS: client 1's link is cut at its tick T for MS ms (its process runs on)
    int crashTick, crashMs;     ///< crash=T:MS: client 2 dies at its tick T; a new one rejoins MS ms later (the token)
    int desync[2];              ///< desync=T1[:T2]: client 1's state is perturbed at those ticks (every run of them)
    int spectTick;              ///< spect=T[xN]: N spectators (1 .. kNetMaxSpectators + 1) connect from server tick T
    int spectN;                 ///< round SV1: ... N (the one past the cap is refused: the event is full)
    int spectCrashTick, spectCrashMs;   ///< round SV1: spectcrash=T:MS: spectator 1 dies at its tick T (no goodbye);
                                        ///< a new process MS ms later, its token: its place kept (secure)
    int spectByeTick;           ///< round SV1: spectbye=T: spectator 2 says goodbye at its tick T (its place freed)
    int secure;                 ///< secure: a key, connect tokens and sealed packets (round N3A)
};

/** Round SV1: the loopback race's nodes: the server, two riders, the spectators and one past their cap. */
const int kSpectNode = 3, kNodes = kSpectNode + kNetMaxSpectators + 1;

/** Round N3A: a race's secure set-up (secure scenario): the key and each client's token (slots 0, 1, spectators). */
struct SecureRace {
    PcSecServer srv;
    uint8_t tok[2 + kNetMaxSpectators + 1][kSecTokenBytes];
};

/**
 * Issues a test token for 127.0.0.1:@p port: slot @p slot (-1 .. -N: spectator N, each its own player), race
 * @p race, valid @p secs.
 */
int TestToken(const uint8_t key[kSecKeyBytes], int port, int slot, uint64_t race, int64_t secs, uint8_t* out)
{
    PcSecTokenSpec sp;
    memset(&sp, 0, sizeof sp);
    sp.playerId = 1000 + (slot < 0 ? 9 - slot : slot);
    sp.raceId = race;
    sp.validSeconds = secs;
    sp.slot = slot < 0 ? -1 : slot;
    sp.numAddrs = 1;
    PlatNetResolve("127.0.0.1", port, &sp.addr[0]);
    return PcSecTokenIssue(key, &sp, out);
}

/** The game's rollback ring: a client rolling back further than this would desync (the fake keeps every state). */
const int kFakeRing = 24;

struct Node {
    PcNetServer srv;
    PcNetClient cli;
    int isServer, tick, loaded;
    int64_t skewNs;             ///< this node's clock = the host's + skew
    uint64_t nextNs, loadAtNs;
    uint64_t before[kMaxTicks + 1];   ///< state before each tick (rollback restores it)
    uint64_t after[kMaxTicks];        ///< state after each tick (the newest run's)
    PcNetPad applied[kMaxTicks][kSlots];   ///< the server: what each tick used
    double rateSum;
    int rateN, rateHi, rateLo;
    int perturb[2];             ///< ticks whose every run is perturbed while armed (the k-th desync not yet seen)
    int dead;                   ///< crashed: nothing runs until reviveNs
    uint64_t reviveNs;
    int tooDeep, holds;
};

uint64_t Now(const Node* n)
{
    return (uint64_t)((int64_t)PlatNetNowNs() + n->skewNs);
}

/** The fake simulation's step for client node @p n, with its scripted perturbations (a desync test). */
uint64_t ClientStepState(Node* n, int t, const PcNetPad* pads)
{
    uint64_t v = Step(n->before[t], t, pads);
    int k;
    for (k = 0; k < 2; k++) {
        if (n->perturb[k] == t && (int)n->cli.st.desyncs <= k) {
            v ^= 0xBADull << (8 * k);
        }
    }
    return v;
}

/** The server's bot (DESIGN 4.6.1) in the fake: a pad from the slot and the tick, the same on every run. */
void FakeBot(int slot, int tick, PcNetPad* out)
{
    uint32_t h = Mix((uint32_t)(slot * 31 + tick / 20));
    memset(out, 0, sizeof *out);
    out->q[20 + (h & 3)] = (uint8_t)(h >> 8);
    out->q[22] = 255;
}

/** Runs one client tick: the rollback if one is due, then the tick itself. */
void ClientTick(Node* n)
{
    PcNetPad pads[kSlots], mine;
    int t = n->tick, m = PcNetClientBeginTick(&n->cli, t, Now(n)), s, u;
    if (m >= 0) {
        if (t - m > kFakeRing) {
            n->tooDeep++;
        }
        for (u = m; u < t; u++) {
            for (s = 0; s < kSlots; s++) {
                PcNetClientInput(&n->cli, s, u, &pads[s]);
            }
            n->after[u] = ClientStepState(n, u, pads);
            n->before[u + 1] = n->after[u];
            PcNetClientTickHash(&n->cli, u, n->after[u], (const uint32_t*)&n->after[u], 2);
        }
    }
    if (n->cli.acc.slot < kSlots) {
        Script(n->cli.acc.slot, t, &mine);
        PcNetClientLocal(&n->cli, t, &mine);
    }
    for (s = 0; s < kSlots; s++) {
        PcNetClientInput(&n->cli, s, t, &pads[s]);
    }
    n->after[t] = ClientStepState(n, t, pads);
    n->before[t + 1] = n->after[t];
    PcNetClientTickHash(&n->cli, t, n->after[t], (const uint32_t*)&n->after[t], 2);
    PcNetClientEndTick(&n->cli, t, Now(n));
    n->rateSum += n->cli.rate;
    n->rateN++;
    n->rateHi += n->cli.rate > 1.0001;
    n->rateLo += n->cli.rate < 0.9999;
    n->tick++;
}

/** The server's part of one loop pass: the start once all are ready, then a tick at each deadline, never waiting. */
void ServerStep(Node* sv, int ticks)
{
    PcNetServerPoll(&sv->srv, Now(sv));
    if (!sv->srv.started && PcNetServerAllReady(&sv->srv)) {
        sv->nextNs = Now(sv) + 400000000ull;
        PcNetServerStart(&sv->srv, sv->nextNs, kPeriodNs);
    }
    while (sv->srv.started && sv->tick < ticks && Now(sv) >= sv->nextNs) {
        PcNetPad pads[kSlots];
        PcNetServerClose(&sv->srv, sv->tick, Now(sv), pads, 0);
        memcpy(sv->applied[sv->tick], pads, sizeof pads);
        sv->after[sv->tick] = Step(sv->before[sv->tick], sv->tick, pads);
        sv->before[sv->tick + 1] = sv->after[sv->tick];
        if (sv->tick % kNetHashEvery == 0) {
            PcNetServerHash(&sv->srv, sv->tick, sv->after[sv->tick], (const uint32_t*)&sv->after[sv->tick], 2);
        }
        sv->tick++;
        sv->nextNs += kPeriodNs;
    }
    if (sv->tick >= ticks && sv->srv.endTick < 0) {
        PcNetServerEnd(&sv->srv, ticks - 1);
    }
    if (sv->tick >= ticks && Now(sv) >= sv->nextNs) {
        sv->nextNs += kPeriodNs;        // past the end: the frames a client still lacks, once a tick
        PcNetServerResend(&sv->srv, Now(sv));
    }
}

/**
 * Client @p idx's part of one loop pass: connect, load (0.5 / 0.8 s), ready, start, then a tick whenever due at its
 * own rate (or a hold). @p hitchMs > 0 stalls it that long at the race's middle once. @return 1 when it holds every
 * frame of the race and has run past it, 0 while racing, -1 when it failed
 */
int ClientStep(Node* n, int idx, int ticks, int hitchMs, int* hitchDone)
{
    PcNetClient* c = &n->cli;
    if (n->dead) {
        return 0;
    }
    if (c->state == kNetFailed) {
        return -1;
    }
    if (c->state < kNetStarted || !n->nextNs) {
        PcNetClientPoll(c, Now(n));
        if (c->state == kNetAccepted && !n->loadAtNs) {
            n->loadAtNs = Now(n) + (uint64_t)(200 + 300 * idx) * 1000000ull;
        }
        if (c->state == kNetAccepted && Now(n) >= n->loadAtNs) {
            PcNetClientReady(c);
        }
        if (PcNetClientStartDue(c, Now(n))) {
            n->nextNs = Now(n);
        }
    }
    if (PcNetClientResyncWanted(c)) {
        PcNetClientRestart(c);          // the fake's reload: back to the race's start, the log fast-forwarded
        n->tick = 0;
        n->nextNs = Now(n) + 300000000ull;
    }
    if (hitchMs && !*hitchDone && n->tick == ticks / 2) {
        *hitchDone = 1;                 // a stall (a hitch): its inputs come late afterwards
        n->nextNs = Now(n) + (uint64_t)hitchMs * 1000000ull;
    }
    if (n->nextNs && Now(n) >= n->nextNs && n->tick < kMaxTicks - 1) {
        if (c->state == kNetStarted && PcNetClientMustHold(c, n->tick, Now(n))) {
            PcNetClientKeepAlive(c, Now(n));    // the game blocks its frame hook the same way
            n->holds++;
            return c->confirmed >= ticks - 1 && n->tick >= ticks;
        }
        ClientTick(n);
        n->nextNs += (uint64_t)((double)kPeriodNs / c->rate);
        if (Now(n) > n->nextNs + kPeriodNs) {
            n->nextNs = Now(n);         // fell behind: no burst of ticks (the host's vblank does the same)
        }
    }
    return c->confirmed >= ticks - 1 && n->tick > ticks + 1;
}

/** Parses Race's scenario items from @p spec into @p sc; the conditioner's part is copied to @p simSpec. */
void ParseScenario(const char* spec, Scenario* sc, char* simSpec, int cap)
{
    const char* p = spec;
    int n = 0;
    memset(sc, 0, sizeof *sc);
    sc->dropTick = sc->crashTick = sc->desync[0] = sc->desync[1] = sc->spectTick = -1;
    sc->spectN = 1;
    sc->spectCrashTick = sc->spectByeTick = -1;
    simSpec[0] = 0;
    while (*p) {
        const char* e = strchr(p, ',');
        int len = e ? (int)(e - p) : (int)strlen(p);
        if (!strncmp(p, "hitch=", 6)) {
            sc->hitchMs = atoi(p + 6);
        } else if (!strncmp(p, "drop=", 5)) {
            sscanf(p + 5, "%d:%d", &sc->dropTick, &sc->dropMs);
        } else if (!strncmp(p, "crash=", 6)) {
            sscanf(p + 6, "%d:%d", &sc->crashTick, &sc->crashMs);
        } else if (!strncmp(p, "desync=", 7)) {
            sscanf(p + 7, "%d:%d", &sc->desync[0], &sc->desync[1]);
        } else if (!strncmp(p, "spect=", 6)) {
            sscanf(p + 6, "%dx%d", &sc->spectTick, &sc->spectN);
            sc->spectN = sc->spectN < 1 ? 1 : sc->spectN > kNetMaxSpectators + 1 ? kNetMaxSpectators + 1 : sc->spectN;
        } else if (!strncmp(p, "spectcrash=", 11)) {
            sscanf(p + 11, "%d:%d", &sc->spectCrashTick, &sc->spectCrashMs);
        } else if (!strncmp(p, "spectbye=", 9)) {
            sc->spectByeTick = atoi(p + 9);
        } else if (len == 6 && !strncmp(p, "secure", 6)) {
            sc->secure = 1;
        } else if (n + len + 2 < cap) {
            n += snprintf(simSpec + n, (size_t)(cap - n), "%s%.*s", n ? "," : "", len, p);
        }
        p += len + (e ? 1 : 0);
    }
}

/** One race over loopback with the conditioner and the scenario of @p spec (on the server). @return failures */
int Race(const char* spec, int ticks)
{
    char simSpec[128];
    Scenario sc;
    int hitchDone = 0;
    Node* node = (Node*)calloc(kNodes, sizeof(Node));  // heap, not .bss: the game image stays small (WIN32.md)
    PcNetSimCfg sim, none, drop;
    PcNetServerCfg cfg;
    char addr[32], line[1400];
    int i, s, lost = 0, presses = 0, fails0 = gFails, nodes = 3, crashSlot = -1, specCrashed = 0, specBye = 0;
    int refused = 0, watch[kNetRiders] = {0};
    uint32_t crashToken = 0;
    uint64_t t0 = PlatNetNowNs(), deadline;
    static SecureRace sr;
    ParseScenario(spec, &sc, simSpec, sizeof simSpec);
    if (sc.secure && !PcSecAvailable()) {
        // a build without Monocypher (a clone outside the workspace finds no refs/toolchains: tools/pc/env.sh,
        // SSX3_DEPS): its server can't open sealed, so the race is skipped and said so, not failed at "server open"
        fprintf(stderr, "[selftest] race '%s': SKIPPED (built without Monocypher: tools/pc/fetch_deps.sh, or set "
                "SSX3_DEPS to the workspace's refs/toolchains)\n", spec);
        gSkipped++;
        free(node);
        return 0;
    }
    memset(&none, 0, sizeof none);
    if (PcNetSimParse(simSpec, &sim) < 0) {
        CHECK(0, "bad conditioner '%s'", simSpec);
        return 1;
    }
    if (!node) {
        return 1;
    }
    memset(&cfg, 0, sizeof cfg);
    PlatNetResolve("127.0.0.1", 0, &cfg.bind);
    cfg.numSlots = kSlots;
    cfg.slotRider[0] = 0;
    cfg.slotRider[1] = 1;
    cfg.buildId = 0xB1Du;
    cfg.dataHash = 0xDA7Au;
    cfg.raceId = 1;
    // round N8: a descriptor of three accept parts (protocol 7), so every scenario's connects assemble one
    static char longDesc[2600];
    if (!longDesc[0]) {
        int at = snprintf(longDesc, sizeof longDesc, "selftest race\n");
        for (int l = 0; at < 2400; l++) {
            at += snprintf(longDesc + at, sizeof longDesc - at, "# the accept's parts (round N8): line %03d\n", l);
        }
    }
    cfg.desc = longDesc;
    cfg.sim = &sim;
    node[0].isServer = 1;
    if (sc.secure) {
        // the server's port is known after it opens: its address check takes any address on the port it gets
        memset(&sr, 0, sizeof sr);
        if (PcSecRandom(sr.srv.key, kSecKeyBytes) < 0) {
            CHECK(0, "no random key");
            return 1;
        }
        sr.srv.raceId = cfg.raceId;
        cfg.sec = &sr.srv;
    }
    if (PcNetServerOpen(&node[0].srv, &cfg) < 0) {
        CHECK(0, "server open");
        return 1;
    }
    node[0].srv.bot = FakeBot;
    snprintf(addr, sizeof addr, "127.0.0.1:%d", PlatUdpLocalPort(node[0].srv.tr.sock));
    if (sc.secure) {
        int port = PlatUdpLocalPort(node[0].srv.tr.sock);
        PlatNetResolve("127.0.0.1", port, &node[0].srv.tr.secSrv->pub);
        for (i = 0; i < 2 + kNetMaxSpectators + 1; i++) {
            CHECK(TestToken(sr.srv.key, port, i < 2 ? i : 1 - i, cfg.raceId, 600, sr.tok[i]) == 0, "token %d", i);
        }
    }
    drop = none;
    drop.cutMs = sc.dropMs;
    drop.cutTick = sc.dropTick;
    for (i = 1; i <= 2; i++) {
        node[i].skewNs = i == 1 ? 3700000000ll : -1234567890ll;
        if (PcNetClientOpen(&node[i].cli, addr, 0xB1Du, 0xDA7Au, -1, i == 1 && sc.dropMs ? &drop : &none) < 0
            || (sc.secure && PcNetClientSecure(&node[i].cli, sr.tok[i - 1]) < 0)) {
            CHECK(0, "client open");
            return 1;
        }
    }
    node[1].perturb[0] = sc.desync[0];
    node[1].perturb[1] = sc.desync[1];
    for (i = 2; i < kNodes; i++) {
        node[i].perturb[0] = node[i].perturb[1] = -1;
    }
    deadline = t0 + (uint64_t)(ticks + 2400) * kPeriodNs;
    for (;;) {
        uint64_t real = PlatNetNowNs();
        int done = 1;
        if (real > deadline) {
            CHECK(0, "the race did not finish in time");
            break;
        }
        ServerStep(&node[0], ticks);
        if (sc.spectTick >= 0 && nodes < kSpectNode + sc.spectN
            && node[0].tick >= sc.spectTick + 40 * (nodes - kSpectNode)) {
            Node* v = &node[nodes];     // a spectator joins (round SV1: up to the cap, 40 ticks apart; one past it)
            v->skewNs = 777000000ll + 1000000ll * nodes;
            if (PcNetClientOpen(&v->cli, addr, 0xB1Du, 0xDA7Au, -1, &none) < 0
                || (sc.secure && PcNetClientSecure(&v->cli, sr.tok[nodes - 1]) < 0)) {
                CHECK(0, "spectator open");
                return 1;
            }
            PcNetClientSpectate(&v->cli);
            PcNetClientSetWatching(&v->cli, (nodes - kSpectNode) % 2);   // round SV1: the riders' eye counts
            nodes++;
        }
        if (sc.spectCrashTick >= 0 && nodes > kSpectNode && !specCrashed
            && node[kSpectNode].tick >= sc.spectCrashTick) {
            specCrashed = 1;            // round SV1: spectator 1 dies (no goodbye): its place waits for its token
            PcNetTransportClose(&node[kSpectNode].cli.tr);
            node[kSpectNode].dead = 1;
            node[kSpectNode].reviveNs = Now(&node[kSpectNode]) + (uint64_t)sc.spectCrashMs * 1000000ull;
        }
        if (node[kSpectNode].dead && Now(&node[kSpectNode]) >= node[kSpectNode].reviveNs) {
            Node* v = &node[kSpectNode];
            int64_t skew = v->skewNs;
            memset(v, 0, sizeof *v);    // a new process: watches again with its token (secure: the same place)
            v->skewNs = skew;
            v->perturb[0] = v->perturb[1] = -1;
            if (PcNetClientOpen(&v->cli, addr, 0xB1Du, 0xDA7Au, -1, &none) < 0
                || (sc.secure && PcNetClientSecure(&v->cli, sr.tok[2]) < 0)) {
                CHECK(0, "spectator rejoin open");
                return 1;
            }
            PcNetClientSpectate(&v->cli);
            PcNetClientSetWatching(&v->cli, 1);     // (it comes back on the other rider)
        }
        if (sc.spectByeTick >= 0 && nodes > kSpectNode + 1 && !specBye
            && node[kSpectNode + 1].tick >= sc.spectByeTick) {
            specBye = 1;                // round SV1: spectator 2 stops watching (its goodbye frees its place)
            PcNetClientShutdown(&node[kSpectNode + 1].cli);
            node[kSpectNode + 1].dead = 1;
            node[kSpectNode + 1].reviveNs = ~0ull;
        }
        if (sc.crashTick >= 0 && !node[2].dead && crashSlot < 0 && node[2].tick >= sc.crashTick) {
            crashSlot = node[2].cli.acc.slot;      // client 2 dies: no goodbye, its process is gone
            crashToken = node[2].cli.token;
            PcNetTransportClose(&node[2].cli.tr);
            node[2].dead = 1;
            node[2].reviveNs = Now(&node[2]) + (uint64_t)sc.crashMs * 1000000ull;
        }
        if (node[2].dead && Now(&node[2]) >= node[2].reviveNs) {
            int64_t skew = node[2].skewNs;
            memset(&node[2], 0, sizeof node[2]);   // a new process: rejoins with the token
            node[2].skewNs = skew;
            node[2].perturb[0] = node[2].perturb[1] = -1;
            if (PcNetClientOpen(&node[2].cli, addr, 0xB1Du, 0xDA7Au, -1, &none) < 0
                || (sc.secure && PcNetClientSecure(&node[2].cli, sr.tok[1]) < 0)) {   // the same token, a new port
                CHECK(0, "rejoin open");
                return 1;
            }
            PcNetClientResume(&node[2].cli, crashSlot, crashToken);
        }
        for (i = 1; i < nodes; i++) {
            if (i == kSpectNode + kNetMaxSpectators && !node[i].dead && node[i].cli.state == kNetFailed) {
                CHECK(node[i].cli.rejectReason == kNetRejectFull, "spectator %d past the cap: refused with %d", i,
                      node[i].cli.rejectReason);
                refused = 1;            // round SV1: the one past the cap: the event is full for it
                PcNetClientShutdown(&node[i].cli);
                node[i].dead = 1;
                node[i].reviveNs = ~0ull;
            }
            if (node[i].dead && node[i].reviveNs == ~0ull) {
                continue;               // (gone for good: a goodbye, or refused)
            }
            int r = ClientStep(&node[i], i, ticks, i == 1 ? sc.hitchMs : 0, &hitchDone);
            if (r < 0) {
                CHECK(0, "client %d failed", i);
                return 1;
            }
            done &= r;
        }
        if (done) {
            break;
        }
        PlatNetSleepUs(200);
    }
    // the end: every final state agrees with the server's, tick for tick; hashes checked; no press lost
    for (i = 1; i < nodes; i++) {
        int bad = 0, first = -1, t, want = sc.desync[0] >= 0 && i == 1 ? 1 + (sc.desync[1] >= 0) : 0;
        if (node[i].dead && node[i].reviveNs == ~0ull) {
            continue;                   // round SV1: a spectator that left or was refused
        }
        if (i >= kSpectNode && node[i].cli.watching >= 0) {
            watch[node[i].cli.watching]++;
        }
        for (t = 0; t < ticks; t++) {
            if (node[i].after[t] != node[0].after[t]) {
                bad++;
                first = first < 0 ? t : first;
            }
        }
        CHECK(bad == 0, "client %d: %d ticks differ from the server's (first %d)", i, bad, first);
        CHECK(node[i].cli.st.hashBad == (unsigned)want && (int)node[i].cli.st.hashChecked >= ticks / kNetHashEvery - 2,
              "client %d: hashes %u checked, %u bad", i, node[i].cli.st.hashChecked, node[i].cli.st.hashBad);
        CHECK(node[i].tooDeep == 0, "client %d: %d rollbacks beyond the ring", i, node[i].tooDeep);
        CHECK(!strcmp(node[i].cli.acc.desc, cfg.desc), "client %d: the descriptor (%d bytes in parts) differs", i,
              (int)strlen(cfg.desc));
        CHECK(i >= kSpectNode || node[i].cli.ctrl == (want == 2 ? kNetCtrlWatch : kNetCtrlPlayer),
              "client %d ends in control state %d", i, node[i].cli.ctrl);
        PcNetClientReport(&node[i].cli, line, sizeof line);
        fprintf(stderr, "[selftest]   client %d %s; rate mean %.4f, %d%% faster, %d%% slower; holds %d\n", i, line,
                node[i].rateN ? node[i].rateSum / node[i].rateN : 1.0, node[i].rateN ? 100 * node[i].rateHi /
                node[i].rateN : 0, node[i].rateN ? 100 * node[i].rateLo / node[i].rateN : 0, node[i].holds);
    }
    for (s = 0; s < kSlots; s++) {
        int t, b;
        for (t = 1; t < ticks - 64; t++) {
            PcNetPad now, prev;
            int autoSeen = 0, u;
            for (u = t - 64 > 0 ? t - 64 : 0; u < t + 64 && u < ticks; u++) {
                autoSeen |= PcNetServerFrame(&node[0].srv, u)->flags[s] & (kNetSlotAuto | kNetSlotAbsent);
            }
            if (autoSeen) {
                continue;               // the bot's time: the player's presses are not expected
            }
            Script(s, t, &now);
            Script(s, t - 1, &prev);
            for (b = 0; b < 6; b += 2) {
                if (now.q[b] && !prev.q[b]) {
                    int seen = 0;
                    presses++;
                    for (u = t; u < t + 64 && !seen; u++) {
                        seen = node[0].applied[u][s].q[b] != 0;
                    }
                    lost += !seen;
                }
            }
        }
    }
    CHECK(lost == 0, "%d of %d scripted presses never reached the server's frames", lost, presses);
    // round SV1: each rider's client heard how many spectators watch each rider (the last WATCHERS: the spectators
    // still there at the end); the one past the cap refused; a goodbye's and a crash's places freed or kept
    CHECK(refused == (sc.spectN > kNetMaxSpectators), "spectators: the one past the cap %s",
          refused ? "refused (not expected)" : "not refused");
    if (sc.spectTick >= 0) {
        for (i = 1; i <= 2; i++) {
            const PcNetClient* c = &node[i].cli;
            int r, ok = 1;
            for (r = 0; r < kNetRiders; r++) {
                ok &= PcNetClientWatchers(c, r) == watch[r];
            }
            CHECK(ok, "client %d: spectators watching riders 0 and 1: %d %d, want %d %d", i, PcNetClientWatchers(c, 0),
                  PcNetClientWatchers(c, 1), watch[0], watch[1]);
        }
        int used = 0, rejoins = 0;
        for (i = kNetMaxSlots; i < kNetMaxClients; i++) {
            used += node[0].srv.cl[i].used;
            rejoins += node[0].srv.cl[i].used ? (int)node[0].srv.cl[i].rejoins : 0;
        }
        const int want = (sc.spectN > kNetMaxSpectators ? kNetMaxSpectators : sc.spectN) - (specBye ? 1 : 0);
        CHECK(used == want && rejoins == (specCrashed && sc.secure ? 1 : 0),
              "spectators: %d places in use at the end, want %d; %d came back to theirs", used, want, rejoins);
        fprintf(stderr, "[selftest]   spectators: %d in use, watching riders 0 and 1: %d %d\n", used, watch[0],
                watch[1]);
    }
    if (sc.secure) {
        const PcSecStats* st = &node[0].srv.tr.secSt;
        CHECK(st->connects >= (unsigned)(nodes - 1) && st->badMac == 0 && st->badToken == 0 && st->plain == 0,
              "secure race: %u handshakes for %d clients, %u bad MACs, %u bad tokens, %u plain", st->connects,
              nodes - 1, st->badMac, st->badToken, st->plain);
    }
    PcNetServerReport(&node[0].srv, line, sizeof line);
    fprintf(stderr, "[selftest]   server %s; presses %d, lost %d\n", line, presses, lost);
    fprintf(stderr, "[selftest] race '%s', %d ticks: %s (%.1f s)\n", spec, ticks, gFails == fails0 ? "OK" : "FAILED",
            (double)(PlatNetNowNs() - t0) / 1e9);
    for (i = 1; i < nodes; i++) {
        if (!node[i].dead) {
            PcNetClientShutdown(&node[i].cli);
        }
    }
    PcNetServerShutdown(&node[0].srv);
    free(node);
    return gFails - fails0;
}

/**
 * One process of a race across processes (or machines): the server (@p serve) on @p addr, or a client joining
 * @p addr. Prints the state every kNetHashEvery ticks and at the end ("[selftest] state T HASH") for comparison.
 * @return 0 when the race ran to its end
 */
int Solo(int serve, const char* addr, int ticks)
{
    static Node* np;
    PcNetServerCfg cfg;
    char line[1024];
    int t, hitchDone = 0, r = 0;
    uint64_t endNs = 0, openNs;
    np = (Node*)calloc(1, sizeof(Node));
    if (!np) {
        return 1;
    }
    Node& n = *np;
    n.perturb[0] = n.perturb[1] = -1;
    if (serve) {
        memset(&cfg, 0, sizeof cfg);
        if (PlatNetParse(addr, "127.0.0.1", &cfg.bind) < 0) {
            return 1;
        }
        cfg.numSlots = kSlots;
        cfg.slotRider[1] = 1;
        cfg.buildId = 0xB1Du;
        cfg.dataHash = 0xDA7Au;
        cfg.desc = "selftest race\n";
        if (PcNetServerOpen(&n.srv, &cfg) < 0) {
            return 1;
        }
        openNs = Now(&n);
        for (;;) {
            ServerStep(&n, ticks);
            if (!n.srv.started && Now(&n) - openNs > 60000000000ull) {
                fprintf(stderr, "[selftest] the server: no start in 60 s\n");
                return 1;
            }
            if (n.tick >= ticks) {
                int s, all = 1;
                for (s = 0; s < kSlots; s++) {
                    all &= n.srv.cl[s].frameAck >= ticks - 1;
                }
                endNs = endNs ? endNs : Now(&n);
                if (all || Now(&n) - endNs > 3000000000ull) {
                    break;
                }
            }
            PlatNetSleepUs(200);
        }
        PcNetServerReport(&n.srv, line, sizeof line);
        PcNetServerShutdown(&n.srv);
    } else {
        if (PcNetClientOpen(&n.cli, addr, 0xB1Du, 0xDA7Au, -1, NULL) < 0) {
            return 1;
        }
        while ((r = ClientStep(&n, 1, ticks, 0, &hitchDone)) == 0) {
            PlatNetSleepUs(200);
        }
        PcNetClientReport(&n.cli, line, sizeof line);
        PcNetClientShutdown(&n.cli);
        if (r < 0) {
            fprintf(stderr, "[selftest] the client failed\n");
            return 1;
        }
    }
    fprintf(stderr, "[selftest] %s %s\n", serve ? "server" : "client", line);
    for (t = 0; t < ticks; t += kNetHashEvery) {
        printf("[selftest] state %d %016llx\n", t, (unsigned long long)n.after[t]);
    }
    printf("[selftest] state %d %016llx\n", ticks - 1, (unsigned long long)n.after[ticks - 1]);
    return 0;
}

/**
 * Round L4 (pc/net/inputlog.h): the input log's frames survive the encoding (runs, literals, every slot), the file
 * keeps every header field, and a changed or cut file, or another version's, is refused. Round RP1: version 2's
 * motion hashes and hash versions come back, and a version 1 file (none of them) still reads.
 */
void TestInputLog(void)
{
    enum { kTicks = 3000, kLogSlots = 4 };
    // on the heap, not static: ~940 KB that would sit in the exe's image below the game arena (layout_check; BOOT.md)
    PcNetFrameRec* fr = (PcNetFrameRec*)calloc(kTicks, sizeof(PcNetFrameRec));
    // (one more: the "too few bytes" case decodes kTicks + 1 ticks into it, and the decoder clears them all first)
    PcNetFrameRec* back = (PcNetFrameRec*)calloc(kTicks + 1, sizeof(PcNetFrameRec));
    uint64_t* hashes = (uint64_t*)calloc(kTicks / kNetHashEvery + 1, sizeof(uint64_t));
    uint64_t* motion = (uint64_t*)calloc(kTicks / kNetHashEvery + 1, sizeof(uint64_t));
    PcInputLog L, R;
    char err[200], desc[600];
    long bytes = 0, raw = (long)kTicks * kLogSlots * kPcInputLogColumns;
    const char* path = "selftest_inputlog.tmp";
    int t, s, k, same = 1;
    if (!fr || !back || !hashes || !motion) {
        CHECK(0, "input log: no memory for the test's frames");
        free(fr), free(back), free(hashes), free(motion);
        return;
    }
    for (t = 0; t < kTicks; t++) {
        fr[t].tick = t;
        for (s = 0; s < kLogSlots; s++) {
            const uint32_t r = Mix((uint32_t)(t / (s + 3)) * 2654435761u + (uint32_t)s);
            fr[t].flags[s] = (unsigned char)(t > 2000 && s == 2 ? kNetSlotAuto : t % 97 == 0 ? kNetSlotLate : 0);
            fr[t].pad[s].q[0] = (unsigned char)((t / 40 + s) % 3 == 0 ? 255 : 0);       // a held button
            fr[t].pad[s].q[16] = (unsigned char)(r & 0xFF);                             // a wandering stick
            fr[t].pad[s].q[17] = (unsigned char)(s == 3 ? Mix((uint32_t)t) : 128);      // noise; centred
        }
    }
    const long n = PcInputLogEncode(fr, kTicks, kLogSlots, NULL);
    unsigned char* enc = (unsigned char*)malloc((size_t)n + 1);
    CHECK(enc && PcInputLogEncode(fr, kTicks, kLogSlots, enc) == n, "input log: the encoding's two passes differ");
    CHECK(enc && PcInputLogDecode(enc, n, kTicks, kLogSlots, back), "input log: its own encoding is refused");
    for (t = 0; t < kTicks && same; t++) {
        same = !memcmp(fr[t].flags, back[t].flags, kLogSlots) && !memcmp(fr[t].pad, back[t].pad,
                                                                          kLogSlots * sizeof fr[t].pad[0]);
    }
    CHECK(same, "input log: tick %d decodes to other bytes", t - 1);
    CHECK(n < raw / 3, "input log: %ld bytes for %ld raw (the runs are not taken)", n, raw);
    CHECK(enc && !PcInputLogDecode(enc, n - 1, kTicks, kLogSlots, back), "input log: a cut encoding is taken");
    CHECK(enc && !PcInputLogDecode(enc, n, kTicks + 1, kLogSlots, back), "input log: too few bytes are taken");
    free(enc);
    // the descriptor's names: blank in the slot lines, the name lines left out
    CHECK(PcInputLogBlankNames("ssx3race 1\nslot 0 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name "
                               "4b657374726f6e0000000000\nname 0 Kestron\nseed 0x1\n", desc, (int)sizeof desc)
          && !strcmp(desc, "ssx3race 1\nslot 0 ctrl 0 char 4 cheat 0 map 0 flags 0x02 camera 0 aux 0 name "
                     "000000000000000000000000\nseed 0x1\n"), "input log: the names are not blank: %s", desc);
    // the file
    memset(&L, 0, sizeof L);
    snprintf(L.build, sizeof L.build, "0.0.0-test+00000000");
    snprintf(L.epoch, sizeof L.epoch, "alpha");
    L.buildId = 0x12345678u;
    L.dataHash = 0x9abcdef0u;
    L.tablesHash = 0x0badf00du;
    L.slots = kLogSlots;
    L.ticks = kTicks;
    L.heats = 2;
    L.heatFirst[1] = 1500;
    L.endClosed = 2800;
    L.endTick = 2832;
    L.numFinish = 2;
    L.finish[0].heat = 1, L.finish[0].slot = 1, L.finish[0].tick = 1400, L.finish[0].bot = 0;
    L.finish[1].heat = 2, L.finish[1].slot = 2, L.finish[1].tick = 2700, L.finish[1].bot = 1;
    L.hashEvery = kNetHashEvery;
    L.numHashes = kTicks / kNetHashEvery;
    for (k = 1; k < L.numHashes; k++) {
        hashes[k] = ((uint64_t)Mix((uint32_t)k) << 32) | Mix((uint32_t)k + 7u);
        motion[k] = ((uint64_t)Mix((uint32_t)k + 3u) << 32) | Mix((uint32_t)k + 11u);
    }
    L.hashes = hashes;
    L.motion = motion;
    L.hashVersion = kStateHashVersion;
    L.motionVersion = kMotionHashVersion;
    L.desc = desc;
    L.descLen = (int)strlen(desc);
    L.frames = fr;
    CHECK(PcInputLogWrite(path, &L, &bytes, err, (int)sizeof err), "input log: not written: %s", err);
    CHECK(PcInputLogRead(path, &R, err, (int)sizeof err), "input log: not read back: %s", err);
    CHECK(!strcmp(R.build, L.build) && !strcmp(R.epoch, "alpha") && R.buildId == L.buildId
          && R.dataHash == L.dataHash && R.tablesHash == L.tablesHash && R.slots == kLogSlots && R.ticks == kTicks
          && R.heats == 2 && R.heatFirst[1] == 1500 && R.endClosed == 2800 && R.endTick == 2832 && R.numFinish == 2
          && R.finish[1].tick == 2700 && R.finish[1].bot == 1 && R.numHashes == L.numHashes
          && R.hashes && !memcmp(R.hashes, hashes, sizeof(uint64_t) * (size_t)L.numHashes)
          && R.desc && !strcmp(R.desc, desc) && R.frames && !memcmp(R.frames[1234].pad, fr[1234].pad,
                                                                     sizeof fr[0].pad),
          "input log: the file does not give back what was written");
    CHECK(R.version == 2 && R.numCareers == 0 && R.hashVersion == kStateHashVersion
          && R.motionVersion == kMotionHashVersion && R.motion
          && !memcmp(R.motion, motion, sizeof(uint64_t) * (size_t)L.numHashes),
          "input log: version 2's motion hashes do not come back");
    PcInputLogFree(&R);
    {
        // round K3: version 3's careers (a career file's runs of zeros, a literal stretch, a run at the very end)
        static unsigned char car[2][9000];
        for (k = 0; k < 9000; k++) {
            car[0][k] = k < 128 ? (unsigned char)Mix((uint32_t)k) : k % 977 == 0 ? (unsigned char)k : 0;
            car[1][k] = k > 8990 ? 0x5a : (unsigned char)(k * 7);
        }
        snprintf(L.test, sizeof L.test, "SSX3_CTM_TEST_SCORES=200000,10 SSX3_CTM_TEST_MAXSTATS=1");   // (round K14b)
        L.numCareers = 2;
        L.careerSlot[0] = 0, L.careerLen[0] = 9000, L.career[0] = car[0];
        L.careerSlot[1] = 1, L.careerLen[1] = 8999, L.career[1] = car[1];
        long coded = 0;
        CHECK(PcInputLogWrite(path, &L, &coded, err, (int)sizeof err), "input log: careers not written: %s", err);
        CHECK(PcInputLogRead(path, &R, err, (int)sizeof err), "input log: careers not read: %s", err);
        CHECK(R.version == 3 && R.numCareers == 2 && R.careerSlot[1] == 1 && R.careerLen[0] == 9000
              && R.careerLen[1] == 8999 && !memcmp(R.career[0], car[0], 9000) && !memcmp(R.career[1], car[1], 8999)
              && R.motion && R.frames && !memcmp(R.frames[1234].pad, fr[1234].pad, sizeof fr[0].pad),
              "input log: version 3's careers do not come back");
        CHECK(!strcmp(R.test, L.test), "input log: the test knobs' line does not come back (%s)", R.test);
        fprintf(stderr, "[selftest] input log: two careers (9,000 and 8,999 bytes): the file %ld bytes\n", coded);
        PcInputLogFree(&R);
        L.numCareers = 0;
        L.test[0] = 0;
    }
    // round RP1: a version 1 file (no motion hashes, no hash versions) still reads
    L.version = 1;
    L.motion = NULL;
    CHECK(PcInputLogWrite(path, &L, NULL, err, (int)sizeof err), "input log: version 1 not written: %s", err);
    CHECK(PcInputLogRead(path, &R, err, (int)sizeof err), "input log: version 1 not read: %s", err);
    CHECK(R.version == 1 && !R.motion && R.numHashes == L.numHashes && R.hashes
          && !memcmp(R.hashes, hashes, sizeof(uint64_t) * (size_t)L.numHashes) && R.frames
          && !memcmp(R.frames[2345].pad, fr[2345].pad, sizeof fr[0].pad),
          "input log: a version 1 file does not read back");
    PcInputLogFree(&R);
    L.version = 0;
    L.motion = motion;
    CHECK(PcInputLogWrite(path, &L, &bytes, err, (int)sizeof err), "input log: not written again: %s", err);
    fprintf(stderr, "[selftest] input log: %d ticks of %d slots: %ld bytes (the frames %ld, raw %ld)\n", kTicks,
            kLogSlots, bytes, n, raw);
    // a changed byte, a cut file, another version: refused
    FILE* f = fopen(path, "r+b");
    if (f) {
        fseek(f, -9, SEEK_END);
        const int c = fgetc(f);
        fseek(f, -9, SEEK_END);
        fputc(c ^ 1, f);
        fclose(f);
    }
    CHECK(!PcInputLogRead(path, &R, err, (int)sizeof err) && strstr(err, "changed or damaged"),
          "input log: a changed byte is taken (%s)", err);
    f = fopen(path, "ab");
    if (f) {
        fputc(0, f);
        fclose(f);
    }
    CHECK(!PcInputLogRead(path, &R, err, (int)sizeof err) && strstr(err, "size"), "input log: a longer file is "
          "taken (%s)", err);
    f = fopen(path, "wb");
    if (f) {
        fputs("ssx3inputlog 4\nslots 1\nticks 0\nhashes 0\ndesc 0\nframes 0\nsum 0\n.\n", f);
        fclose(f);
    }
    CHECK(!PcInputLogRead(path, &R, err, (int)sizeof err) && strstr(err, "version"), "input log: version 4 is "
          "taken (%s)", err);
    remove(path);
    free(fr), free(back), free(hashes), free(motion);
}

} // namespace

int PcSecSelfTest(void);            // pc/net/sectest.cpp
int PcSecFuzz(int seconds);

/**
 * The session's self-test: the unit tests, then a loopback race per conditioner setting.
 * @param ticks the race length in ticks (0: 1200)
 * @param sims  conditioner strings (SSX3_NET_SIM's form; "" = none), null-terminated; null: none, then lat 50 / 100 /
 *              150 ms with 10 ms jitter and 2% loss
 * @return the number of failed checks
 */
int PcNetSelfTest(int ticks, const char* const* sims)
{
    static const char* const kDefault[] = { "", "lat=50,jit=10,loss=2", "lat=100,jit=10,loss=2",
                                            "lat=150,jit=10,loss=2", "lat=50,jit=10,loss=2,hitch=300",
                                            "lat=100,jit=10,loss=2,drop=500:2500",
                                            "lat=50,jit=10,loss=2,crash=400:1500,spect=700",
                                            "lat=50,jit=10,loss=2,desync=300:800", "hitch=2000", "secure",
                                            "lat=50,jit=10,loss=2,secure,crash=400:1500,spect=700",
                                            "lat=100,jit=10,loss=2,secure,drop=500:2500",
                                            "lat=50,jit=10,loss=2,secure,spect=600x4,spectcrash=800:1200,spectbye=950",
                                            "lat=50,jit=10,loss=2,spect=600x5", NULL };
    int i;
    gFails = 0;
    gSkipped = 0;
    TestQuantise();
    TestCodecs();
    TestFinishAndCap();
    TestConditioner();
    TestInputLog();                 // round L4
    TestRankedCallOff();            // round R2
    TestRideStill();                // round R2 (Q-R16)
    TestHands();                    // round ACLOG
    fprintf(stderr, "[selftest] unit tests: %s\n", gFails ? "FAILED" : "OK");
    gFails += PcSecSelfTest();
    for (i = 0; (sims ? sims : kDefault)[i]; i++) {
        Race((sims ? sims : kDefault)[i], ticks > 0 && ticks < kMaxTicks - 400 ? ticks : 1200);
    }
    fprintf(stderr, "[selftest] %s: %d failed checks", gFails ? "FAILED" : "PASSED", gFails);
    if (gSkipped) {
        fprintf(stderr, "; %d secure races SKIPPED (no Monocypher in this build)", gSkipped);
    }
    fprintf(stderr, "\n");
    return gFails;
}

#ifdef PC_NET_SELFTEST_MAIN
/**
 * The standalone test binary: net_selftest [ticks] [conditioner ...] (all in one process), or one process of a race
 * across processes: net_selftest --serve [host:]port ticks / net_selftest --join host:port ticks. Round N3A:
 * --fuzz SECONDS, --gen-key FILE, --issue-token "key=FILE,race=N,server=IP:PORT,slot=N|spectate,player=N,expire=S,
 * out=FILE" (pc/net/secure.h PcSecIssueMain).
 */
int main(int argc, char** argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc > 2 && !strcmp(argv[1], "--fuzz")) {
        return PcSecFuzz(atoi(argv[2])) ? 1 : 0;
    }
    if (argc > 2 && !strcmp(argv[1], "--gen-key")) {
        return PcSecKeyGenerate(argv[2]) < 0 ? 1 : 0;
    }
    if (argc > 2 && !strcmp(argv[1], "--issue-token")) {
        return PcSecIssueMain(argv[2]);
    }
    if (argc > 3 && (!strcmp(argv[1], "--serve") || !strcmp(argv[1], "--join"))) {
        return Solo(!strcmp(argv[1], "--serve"), argv[2], atoi(argv[3]));
    }
    return PcNetSelfTest(argc > 1 ? atoi(argv[1]) : 0, argc > 2 ? (const char* const*)argv + 2 : NULL) ? 1 : 0;
}
#endif
