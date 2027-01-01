// pc/hub/hubctm.cpp: online Conquer the Mountain in the client (round K5; docs/online/HUB.md section 74,
// CTM3_TECH.md 11, CTM3_DESIGN.md 9). Host build only.
//
// A hub started with --ctm names "ctm" in /v1/status's features (PcHubCtmOffered); only then does the hub's Play tab
// show the Conquer the Mountain entry, which opens this page. Nothing of it otherwise: a hub without --ctm (a 0.9.x
// box) shows the hub as before.
//   - The page: the rider card (the career's record of the chosen rider: money, the seven attributes as levels of 11,
//     each peak's medals; round K18: one career per account, so another rider changes the attributes and the gear
//     alone, here and at a lodge's door, where the session rides on with the one picked; round K19: and the medals it
//     has won, repeats included, as the service counts them), then Start (a solo session,
//     POST /v1/career/sessions), Continue / End for a parked session, and between segments the loading card (the same
//     card, the next place, a spinner).
//   - The hand-off: a session's segment is a race server's descriptor race with `career 1` (pc/ctm). career.segment
//     with a connect token brings the career file the segment starts from (GET /v1/career/file, cached under the save
//     folder's pc/ctm), gives it to pc/ctm (PcCtmProvide: the segment pins it, its hash checked) and hands the segment
//     to the race hand-off (pc/hub/hubrace.cpp: PcHubRaceReady), which connects, starts the game module and, at the
//     segment's end (a boundary: the server's goodbye), brings the front end back: hub_return opens this page while
//     the session is on, and the next career.segment starts the next segment from here.
//   - The game's own career screens on the online record: in a segment the records are pinned into profile 0
//     (pc/ctm), so the pause menu's Transport (the game's map: peaks, goals, events, All Mountain's completion) reads
//     the online record; its choice is a command (pc/ctm/world.cpp PcCtmLocalTransportMenu, hook ctm_transport).
//   - The offline profiles: the race layer puts the player's own profiles back after each segment
//     (pc/net/race.cpp UnpinProfiles); SSX3_CTM_SAVE_TEST dumps the offline save before and after a session.
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "coopload.h"
#include "hubach.h"
#include "hub.h"
#include "hubpage.h"
#include "hubui.h"
#include "fe/fecustom.h"
#include "fe/festate.h"
#include "fe/festatetransition.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uithing.h"
#include "util/list.h"
#include "be/beintbagt.h"
#include "be/beintnewrace.h"
#include "../ctm/coophud.h"
#include "../ctm/ctm.h"
#include "../ctm/event.h"
#include "../ctm/record.h"
#include "../net/nethub.h"
#include "../net/race.h"
#include "../ui/ui.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"

extern tBELocationDB cBELibrary_locationDB[];
void PcHubRaceReady(const PcHubRace& r);    // pc/hub/hubrace.cpp: the race hand-off (as hub.cpp's race.ready)
extern "C" int PcNetSessionOn(void);        // pc/net/netgame.cpp: a race session (the last segment's) still runs
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cListNode_isSentinel(cListNode*) __asm__("isSentinel__9cListNode");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag) __asm__("playFrame__9cUIScreenUsi");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

namespace {

enum {
    kRecMoney = 0xAC4,          ///< cBECharProfileDB::mMoney (include/be/bedbprofile.h)
    kRecStats = 0xBDF,          ///< statDB: the seven attribute bytes
    kRecMedals = 0xBA0,         ///< mPeakMainEventMedals[3]: race, freestyle words per peak
    kRecPeakFlags = 0x278,      ///< the peaks' lock bits (career_rec.py PEAK2_LOCKED, PEAK3_LOCKED)
    kRecCollect = 0x004,        ///< mCollectibles[23]: 12 bytes a location, the count first
    kRecTricks = 0xBE6,         ///< round K7: mTrickChoices (six bytes a grab: first, second choice, the masks)
    kPeak2Locked = 1 << 12,     ///< (tools/online/career_rec.py PEAK2_LOCKED)
    kPeak3Locked = 1 << 13,
    kLastPlace = 21,            ///< the game's location table: 0-16 the courses, 17-21 the stations
    kPointsPerLevel = 5,        ///< an attribute's points per level (a new career's 5 each: level 1; 55: level 11)
    kRetryMs = 3000             ///< the session asked again while the page waits (the event stream may have dropped)
};

const char* const kAttributeNames[7] = {"Speed", "Acceleration", "Trick", "Edging", "Spin", "Toughness", "Stability"};

/** The hand-off's steps. */
enum Step { kIdle = 0, kFile, kHanded };

struct HandOff {
    int step;
    bool pending;               ///< a live segment waits to be handed on
    PcHubCtm seg;               ///< ... it (its connect token until handed on)
    int fileReq;                ///< the career file's download (0: none)
    int fileError;              ///< its answer (-1: none yet)
    int fetches;                ///< round K9: downloads for this segment (a co-op segment's two careers)
    int session, handed;        ///< the session and segment last handed to the race hand-off
    int joins;                  ///< round LODGE1: the segment's joins at that hand-off
    bool left;                  ///< round LODGE2: this player left that segment, its partner riding on (the lodge)
    bool lost;                  ///< round CTMDROP1: this client lost that segment's server (the hub may say it runs)
    char mate[kPcHubNameMax];   ///< round CTMDROP1: the last co-op session's partner (after a Quit: the way back)
    char stopped[96];           ///< round CTMDROP1: why the last event was cut short, on the page until the next segment
    int stoppedBack;            ///< ... is back in its turn (`back` then)
    int back;                   ///< segments this process came back from (hub_return)
    bool racing;                ///< a segment's game module was started (its return is a segment's)
    char failWhy[120];          ///< the newest hand-off failure (the page's popup)
    bool failNew;
    bool testOpen;              ///< SSX3_HUB_TEST's ctm:open asked (the Play tab opens the page)
    bool pageOpened;
    int saves;                  ///< SSX3_CTM_SAVE_TEST's dumps
    int orderSeen;              ///< round K6: the lodge's order last shown on the career page (its done or refused)
    bool unreachable;           ///< round K15: the last ask for the session got no answer from the service
} gHo;

/** The career files' cache: the save folder's pc/ctm (created on first use). @return it, or 0 */
const char* CacheDir()
{
    static char dir[kSaveFsPathMax];
    snprintf(dir, sizeof dir, "%s" SAVEFS_SEP "pc" SAVEFS_SEP "ctm", SaveFsRoot());
    return SaveFsMkdirs(dir) == 0 ? dir : 0;
}

/** Career @p hash's cache file into @p out. @return 1, or 0 (a bad hash, no folder) */
bool CachePath(const char* hash, char* out, int size)
{
    bool hex = hash && strlen(hash) == 64;
    for (const char* q = hash; hex && *q; q++)
        hex = (*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'f');
    const char* dir = hex ? CacheDir() : 0;
    if (!dir)
        return false;
    snprintf(out, size, "%s" SAVEFS_SEP "%s.ssx3car", dir, hash);
    return true;
}

/** The parsed career of @p hash from the cache (its hash checked), in a heap block kept for the next call. */
const PcCtmCareer* CachedCareer(const char* hash, unsigned char** fileOut = 0, unsigned int* sizeOut = 0)
{
    static PcCtmCareer* sC;
    static char sHash[65];
    char path[kSaveFsPathMax + 80], err[160], hex[65];
    if (!CachePath(hash, path, sizeof path))
        return 0;
    if (!sC && !(sC = (PcCtmCareer*)malloc(sizeof *sC)))
        return 0;
    unsigned char* data = 0;
    unsigned int n = 0;
    if (!fileOut && !strcmp(sHash, hash))
        return sC;                          // (parsed last time: the page reads it every frame)
    if (SaveFsReadAll(path, &data, &n) != 0)
        return 0;
    bool ok = PcCtmFileParse(data, n, sC, 0, err, sizeof err) != 0;
    if (ok) {
        PcCtmHex(sC->hash, hex);
        ok = !strcmp(hex, hash);
    }
    if (!ok) {
        HostLog("hub", "career: the cached file %.12s is not that career (%s): dropped", hash, err);
        SaveFsRemove(path);
        free(data);
        sHash[0] = 0;
        return 0;
    }
    snprintf(sHash, sizeof sHash, "%s", hash);
    if (fileOut) {
        *fileOut = data;
        *sizeOut = n;
    } else {
        free(data);
    }
    return sC;
}

/** A record's card. */
void RiderOf(const unsigned char* rec, int character, PcHubCtmRider* out)
{
    memset(out, 0, sizeof *out);
    out->character = character;
    memcpy(&out->money, rec + kRecMoney, 4);
    for (int i = 0; i < 7; i++)
        out->attributes[i] = (signed char)rec[kRecStats + i];
    for (int p = 0; p < 3; p++) {
        unsigned int race, trick;
        memcpy(&race, rec + kRecMedals + 8 * p, 4);
        memcpy(&trick, rec + kRecMedals + 8 * p + 4, 4);
        out->raceMedals[p] = (int)race;
        out->trickMedals[p] = (int)trick;
    }
    for (int loc = 0; loc < 23; loc++)
        out->collectibles += (signed char)rec[kRecCollect + 12 * loc];
    unsigned int peaks;
    memcpy(&peaks, rec + kRecPeakFlags, 4);
    out->peak2 = !(peaks & kPeak2Locked);
    out->peak3 = !(peaks & kPeak3Locked);
}

/** Wipes the hand-off's copy of a connect token. */
void Wipe(PcHubCtm* s)
{
    volatile unsigned char* t = s->token;
    for (int i = 0; i < kPcHubTokenBytes; i++)
        t[i] = 0;
    s->tokenBytes = 0;
}

void Fail(const char* why)
{
    HostLog("hub", "career: hand-off of segment %d failed: %s", gHo.seg.number, why);
    snprintf(gHo.failWhy, sizeof gHo.failWhy, "%s", why);
    gHo.failNew = true;
    Wipe(&gHo.seg);
    gHo.pending = false;
    gHo.step = kIdle;
}

/** The career file is here: to pc/ctm, then the segment to the race hand-off. */
void HandOn()
{
    unsigned char* data = 0;
    unsigned int n = 0;
    if (!CachedCareer(gHo.seg.segCareer, &data, &n)) {
        Fail("the career file is not readable");
        return;
    }
    int given = PcCtmProvide(0, data, (int)n);
    free(data);
    if (given && gHo.seg.segCareer2[0]) {       // round K9: a co-op segment: the partner's career in slot 1 too
        data = 0;
        if (!CachedCareer(gHo.seg.segCareer2, &data, &n)) {
            Fail("the career file is not readable");
            return;
        }
        given = PcCtmProvide(1, data, (int)n);
        free(data);
    }
    if (!given) {
        Fail("the career file is too large");
        return;
    }
    PcHubRace r;
    memset(&r, 0, sizeof r);
    r.known = true;
    r.raceId = gHo.seg.wireId;
    r.slot = gHo.seg.slot;
    snprintf(r.server, sizeof r.server, "%s", gHo.seg.server);
    r.expiresMs = 3600000;
    r.tokenBytes = gHo.seg.tokenBytes;
    memcpy(r.token, gHo.seg.token, sizeof r.token);
    HostLog("hub", "career: session %d's segment %d (%s at location %d): to the race hand-off (%s, slot %d)",
            gHo.seg.id, gHo.seg.number, gHo.seg.kind == kPcHubCtmEvent ? "an event" : "the world", gHo.seg.location,
            gHo.seg.server, gHo.seg.slot);
    PcHubRaceReady(r);
    memset(r.token, 0, sizeof r.token);
    Wipe(&gHo.seg);
    gHo.session = gHo.seg.id;
    gHo.handed = gHo.seg.number;
    gHo.joins = gHo.seg.joins;
    gHo.left = gHo.lost = false;
    gHo.pending = false;
    gHo.step = kHanded;
    gHo.racing = PcHubRacing() != 0;
    if (!gHo.racing)
        Fail("the race hand-off did not take it");
}

} // namespace

void PcHubCtmHeard(const PcHubCtm& s)
{
    if (s.id == gHo.session && s.away[0])
        gHo.left = true;
    if (s.partner[0])
        snprintf(gHo.mate, sizeof gHo.mate, "%s", s.partner);
    if (s.boundary[0]) {                    // (round LODGE2: over, its server about to go: never one to ride)
        if (gHo.pending && gHo.seg.id == s.id && gHo.seg.number == s.number) {
            Wipe(&gHo.seg);
            gHo.pending = false;
            gHo.step = kIdle;
        }
        return;
    }
    if (!s.live || s.tokenBytes != kPcHubTokenBytes || s.state != kPcHubCtmRunning)
        return;                             // (a session ending or ended: its last segment is the hub's to end)
    // (round LODGE1: the segment this player left for its lodge, again: its Continue joins it, the partner riding;
    // round LODGE2: never the partner, whose segment a late answer may still show running after its end)
    // round CTMDROP1: an event this client lost (its own link) runs on, the bot on its rider: back into it
    const bool rejoin = s.id == gHo.session && s.number == gHo.handed && !gHo.racing
                        && ((s.joins > gHo.joins && gHo.left) || (gHo.lost && !s.away[0]));
    if (s.id == gHo.session && s.number <= gHo.handed && !rejoin)
        return;                             // (handed on already: a repeat of its event)
    if (gHo.pending && gHo.seg.id == s.id && gHo.seg.number == s.number)
        return;
    Wipe(&gHo.seg);
    gHo.seg = s;
    gHo.pending = true;
    gHo.step = kIdle;
    gHo.fileReq = 0;
    gHo.fetches = 0;
    HostLog("hub", "career: segment %d of session %d is up (%s at location %d)", s.number, s.id,
            s.kind == kPcHubCtmEvent ? "an event" : "the world", s.location);
}

/** Round COSCREEN: the segment this player said it is ready for, and the one whose call was refused (a session's). */
static struct { int session, sent, refused; } sReady;

static void ReadySession()
{
    if (sReady.session != gHo.session)
        sReady.session = gHo.session, sReady.sent = sReady.refused = 0;
}

void PcHubCtmReply(const PcHubRequest& req, int error)
{
    if (req.kind == kPcHubReqCtmReady && error) {
        ReadySession();
        sReady.refused = req.flag;
        HostLog("hub", "career: the results' ready call refused (error %d): no wait", error);
    }
    if (req.kind == kPcHubReqCareerFile && req.id == gHo.fileReq)
        gHo.fileError = error;
    if (req.kind == kPcHubReqCtmSession)
        gHo.unreachable = error == kPcHubUnreachable;
    if (req.kind == kPcHubReqCtmStart || req.kind == kPcHubReqCtmContinue || req.kind == kPcHubReqCtmEnd) {
        if (error)
            HostLog("hub", "career: call %d refused (error %d)", req.kind, error);
    }
}

int PcHubCtmReadyState(void)
{
    ReadySession();
    const PcHubCtm& c = PcHubGetCtm();
    if (!gHo.racing || gHo.handed <= 0 || !c.known || c.id != gHo.session || !c.partner[0] || c.partnerAway[0]
        || c.away[0] || sReady.refused == gHo.handed)
        return 0;
    return c.partnerReady >= gHo.handed ? 2 : 1;
}

void PcHubCtmReady(void)
{
    if (!PcHubCtmReadyState() || sReady.sent == gHo.handed)
        return;
    sReady.sent = gHo.handed;
    HostLog("hub", "career: segment %d's results: this player is ready", gHo.handed);
    PcHubCtmReadySend(gHo.handed);
}

// ---- round K7: online looks, uber tricks and cheat characters from the online career (HUB.md 76) ----
int PcHubCtmCheatOf(const PcCtmCareer* c, int character);
namespace {

/** The account's online career (GET /v1/me/career's hash) as cached: its own parsed copy (the career page's and the
 *  hand-off's CachedCareer may hold a session's newer one). 0: none, or not here yet. */
const PcCtmCareer* OnlineCareer()
{
    static PcCtmCareer* sC;
    static char sHash[65];
    const PcHubCareer& k = PcHubGetCareer();
    if (!PcHubCtmLooksOnline() || !k.known || !k.has || !k.hash[0])
        return 0;
    if (sC && !strcmp(sHash, k.hash))
        return sC;
    char path[kSaveFsPathMax + 80], err[160], hex[65];
    unsigned char* data = 0;
    unsigned int n = 0;
    if (!CachePath(k.hash, path, sizeof path) || SaveFsReadAll(path, &data, &n) != 0)
        return 0;
    if (!sC && !(sC = (PcCtmCareer*)malloc(sizeof *sC))) {
        free(data);
        return 0;
    }
    bool ok = PcCtmFileParse(data, n, sC, 0, err, sizeof err) != 0;
    free(data);
    if (ok) {
        PcCtmHex(sC->hash, hex);
        ok = !strcmp(hex, k.hash);
    }
    if (!ok) {
        sHash[0] = 0;
        return 0;
    }
    snprintf(sHash, sizeof sHash, "%s", k.hash);
    return sC;
}

/**
 * Each frame: the online looks follow the online career. With CTM on and signed in, the career is asked for once,
 * its file brought when not cached, and the Riders list sent again (PUT /v1/me/riders: its looks and uber tricks
 * filled from the online record, PcHubLooksFill) whenever the career's hash changes (a Customize, a lodge, a segment),
 * never during a race or a segment.
 */
void LooksFollow()
{
    static bool sAsked;
    static char sSent[65], sFetching[65];
    if (!PcHubCtmLooksOnline()) {
        sAsked = false;
        sSent[0] = 0;
        return;
    }
    if (!sAsked) {
        sAsked = true;
        PcHubCareerFetch();
        return;
    }
    const PcHubCareer& k = PcHubGetCareer();
    if (!k.known || PcHubRacing() || PcNetSessionOn() || gHo.pending)
        return;
    const char* want = k.has ? k.hash : "none";
    if (!strcmp(sSent, want))
        return;
    if (k.has && !OnlineCareer()) {
        if (strcmp(sFetching, k.hash)) {
            char path[kSaveFsPathMax + 80];
            snprintf(sFetching, sizeof sFetching, "%s", k.hash);
            if (CachePath(k.hash, path, sizeof path))
                PcHubCareerFileGet(k.hash, path);
        }
        return;
    }
    snprintf(sSent, sizeof sSent, "%s", want);
    HostLog("hub", "career: the online looks follow career %.12s: the Riders list sent again", want);
    PcHubSetRiders(PcHubGetRiders());       // (PUT /v1/me/riders: looks and ubers filled at the send)
}

} // namespace

int PcHubCtmLooksOnline(void)
{
    return PcHubCtmOffered() && PcHubGetMe().known && PcHubGetMe().nameSet;
}

const unsigned char* PcHubCtmOnlineRecord(int character)
{
    const PcCtmCareer* c = character >= 0 && character < kPcCtmRecords ? OnlineCareer() : 0;
    return c ? c->records[character] : 0;
}

int PcHubCtmOnlineCheat(int character)
{
    return PcHubCtmCheatOf(character >= 0 && character < kPcCtmRecords ? OnlineCareer() : 0, character);
}

/** Round K7: career @p c's chosen cheat character for @p character (the ext's "cheats": ten ids; 0 none). */
int PcHubCtmCheatOf(const PcCtmCareer* c, int character)
{
    int len = 0;
    const char* v = c ? PcCtmExtGet(c, "cheats", &len) : 0;
    for (int k = 0; v && len > 0 && k <= character; k++) {
        const int id = atoi(v);
        if (k == character)
            return id >= 10 && id < 34 ? id : 0;
        while (len > 0 && *v != ' ')
            v++, len--;
        while (len > 0 && *v == ' ')
            v++, len--;
    }
    return 0;
}

/** Round K7: the cache's file of career @p hash (pc/hub/hublodge.cpp). @return 1 with @p out */
int PcHubCtmCachePath(const char* hash, char* out, int size)
{
    return CachePath(hash, out, size) ? 1 : 0;
}

void PcHubCtmUbersOf(int character, unsigned char out[kPcHubUberGrabs])
{
    memset(out, 0, kPcHubUberGrabs);
    const unsigned char* rec = PcHubCtmOnlineRecord(character);
    if (!rec)
        return;
    for (int g = 0; g < kPcHubUberGrabs; g++) {
        const int grab = PcRaceUberGrab(g), v = rec[kRecTricks + grab * 6 + 1];
        if (grab < 0 || v < 2 || v >= kGrabDB[grab].numUbers) {
            memset(out, 0, kPcHubUberGrabs);    // (as PcRaceOwnUbers: one not offered, the defaults)
            return;
        }
        out[g] = (unsigned char)v;
    }
}

void PcHubCtmFrame(void)
{
    LooksFollow();
    if (gHo.step == kHanded && gHo.racing && !PcHubRacing()) {
        // the race hand-off ended before its game module came back (refused, or no reply from the server): the
        // session as the hub has it (a segment without its rider ends with the drop: parked)
        char why[200];
        if (!PcHubTakeRaceFailure(why, sizeof why))
            snprintf(why, sizeof why, "the segment's hand-off ended");
        gHo.racing = false;
        Fail(why);
        PcHubCareerFetch();
        return;
    }
    if (!gHo.pending || PcHubRacing() || PcNetSessionOn() || (PcHubLodgeOn() && !PcHubOnlineCustomizeOn()))
        return;                             // (a segment's game module or its session still runs: wait for its end; the
                                            // lodge puts the offline profile back first)
    if (gHo.step == kIdle) {
        char path[kSaveFsPathMax + 80];
        const char* need[2] = {gHo.seg.segCareer, gHo.seg.segCareer2};  // (round K9: a co-op segment's two)
        for (int i = 0; i < 2; i++) {
            if (i && !need[i][0])
                break;
            if (!CachePath(need[i], path, sizeof path)) {
                Fail("the segment names no career");
                return;
            }
            SaveFsInfo info;
            if (SaveFsStat(path, &info) && CachedCareer(need[i]))
                continue;
            if (++gHo.fetches > 4) {
                Fail("the career file did not come");
                return;
            }
            gHo.fileError = -1;
            gHo.fileReq = PcHubCareerFileGet(need[i], path);
            gHo.step = kFile;
            return;
        }
        HandOn();
        return;
    }
    if (gHo.step == kFile && gHo.fileError >= 0) {
        if (gHo.fileError)
            Fail("the career file did not come");
        else
            gHo.step = kIdle;               // (the next career, or the hand-off: round K9)
    }
}

int PcHubCtmHandingOff(void)
{
    return gHo.pending || (gHo.step == kHanded && PcHubRacing());
}

int PcHubCtmNext(int page, int* kind, int* event, int* location)
{
    const PcHubCtm& s = PcHubGetCtm();
    if (!s.known || (s.away[0] && strcmp(s.away, "joining")))
        return 0;                               // ("joining": this player's Continue, back to its riding partner)
    if (s.number && !s.boundary[0] && (s.id != gHo.session || s.number > gHo.handed
                                       || (page && s.number == gHo.handed && PcHubCtmHandingOff()))) {
        *kind = s.kind, *event = s.event, *location = s.location;
        return 1;
    }
    if (page && !s.number && s.nextLocation >= 0) {     // (the session's start, or its Continue: no segment yet)
        *kind = s.nextKind, *event = s.nextEvent, *location = s.nextLocation;
        return 1;
    }
    return 0;
}

/** Round K6 (the lodge, pc/hub/hublodge.cpp): career @p hash as cached (0: not there). */
const PcCtmCareer* PcHubCtmCareerCached(const char* hash)
{
    return hash && hash[0] ? CachedCareer(hash) : 0;
}

void PcHubCtmRiderRead(const unsigned char* record, int character, PcHubCtmRider* out)
{
    RiderOf(record, character, out);
}

int PcHubCtmRiderFrom(const char* hash, int character, PcHubCtmRider* out)
{
    const PcCtmCareer* c = hash && hash[0] && character >= 0 && character < kPcCtmRecords ? CachedCareer(hash) : 0;
    if (!c)
        return 0;
    RiderOf(c->records[character], character, out);
    return 1;
}

int PcHubCtmRiderPinned(PcHubCtmRider* out)
{
    PcRaceDesc d;
    if (!PcCtmOn() || !PcRaceGetDesc(&d) || !d.ctm.on)
        return 0;
    const int character = d.slot[0].character;
    const unsigned char* rec = PcCtmRecordNow(0, character);
    if (!rec)
        return 0;
    RiderOf(rec, character, out);
    return 1;
}

int PcHubCtmRiderOf(int slot, PcHubCtmRider* out)
{
    PcRaceDesc d;
    if (!PcCtmOn() || !PcRaceGetDesc(&d) || !d.ctm.on || slot < 0 || slot >= (d.ctm.on == 2 ? 2 : 1))
        return 0;
    const int character = d.slot[slot].character;
    const unsigned char* rec = PcCtmRecordNow(slot, character);
    if (!rec)
        return 0;
    RiderOf(rec, character, out);
    return 1;
}

/** Round K15: a career's place by the game's location table: the courses, the backcountry, the five stations. */
const char* PcHubCtmPlaceName(int location)
{
    const char* name = location >= 0 && location <= kLastPlace ? cBELibrary_locationDB[location].locationName : 0;
    return name && name[0] ? name : "The mountain";
}

/** Round K15: a career event's name: the course's own (@p event 0), or a backcountry's (the game's events 4-11). */
const char* PcHubCtmEventName(int location, int event)
{
    static const char* const kBackcountry[8] = {"Rival Race", "Rival Freestyle", "Peak 1 Race", "Peak 2 Race",
                                                "All Peak Race", "Peak 1 Freestyle", "Peak 2 Freestyle",
                                                "All Peak Freestyle"};
    if (event >= 4 && event <= 11)
        return kBackcountry[event - 4];
    return location >= 5 && location <= 7 ? "Slopestyle" : location >= 8 && location <= 10 ? "Big Air"
           : location >= 11 && location <= 13 ? "Super Pipe" : "Race";
}

int PcHubCtmSegmentOver(int* over)
{
    if (!gHo.racing)
        return 0;
    // a drop of this player's own leaves the segment to the partner, and this rider is back in it when the link is
    // (s.away): the server's to say. Else a parked session, another segment or none: this one is over
    const PcHubCtm& s = PcHubGetCtm();
    if (s.known && s.away[0] && s.id == gHo.session && s.runs >= 0 && s.runs != gHo.handed) {
        *over = 1;                          // round CTMDROP1: the partner rode on to another segment meanwhile
        return 1;
    }
    *over = s.known && !s.away[0] && (s.id != gHo.session || s.number > gHo.handed || s.state == kPcHubCtmParked
                                      || s.state == kPcHubCtmEnded);
    return 1;
}

void PcHubCtmLost(void)
{
    gHo.lost = gHo.racing;
}

void PcHubCtmEventStopped(void)
{
    const PcHubCtm& s = PcHubGetCtm();
    char* line = gHo.stopped;
    const int size = sizeof gHo.stopped;
    if (!s.partner[0] || PcCtmEventAgreed())
        return;                             // (round COCHAL: both agreed to its end, or this player quit)
    if (s.known && s.state == kPcHubCtmParked)
        snprintf(line, size, "The event was stopped: %s", s.note[0] ? s.note : "the service ended it.");
    else
        snprintf(line, size, "The event was stopped: %s quit.", s.partner);
    gHo.stoppedBack = gHo.back + 1;         // (this one's return comes after)
    HostLog("hub", "ui: career: %s", line);
}

const char* PcHubCtmStoppedLine(void)
{
    return gHo.stopped[0] && gHo.back <= gHo.stoppedBack ? gHo.stopped : 0;
}

int PcHubCtmTestOpen(void)
{
    gHo.testOpen = !gHo.pageOpened;
    return gHo.pageOpened;
}

int PcHubCtmSegmentsBack(void)
{
    return gHo.back;
}

void PcHubCtmSaveDump(const char* why)
{
    if (PcCtmSaveDump(gHo.saves, why))
        gHo.saves++;
}

/**
 * hub_return's question (pc/hub/hubrace.cpp): a segment's game module came back. @return 1 when the career page opens
 * in place of the hub (the session is on, or this was its last segment: the page shows how it ended)
 */
int PcHubCtmReturn(void)
{
    if (!gHo.racing)
        return 0;                           // (round K15: an event's results take a while: the next segment is up
    gHo.racing = false;                     // by then and waits (pending), and this one's return passed for a race's:
    if (gHo.step == kHanded)                // the hub's page came up in between)
        gHo.step = kIdle;
    gHo.back++;
    HostLog("hub", "career: back from segment %d (%d this process)", gHo.handed, gHo.back);
    PcHubCareerFetch();                     // (the session as it stands, the career's new hash)
    return 1;
}

/** 1 once after SSX3_HUB_TEST's ctm:open (the Play tab opens the page). */
int PcHubCtmTakeTestOpen(void)
{
    if (!gHo.testOpen)
        return 0;
    gHo.testOpen = false;
    return 1;
}

namespace {

/** Round K19: the medals won (@p won) as a table across the card @p r from @p y down (150 high). */
void MedalsWon(const PcUiRect& r, float y, const PcHubMedalsWon& won, float a)
{
    static const char* const kKinds[kPcHubMedalKinds] = {"Race", "Freestyle", "Rivals", "Peak runs"};
    static const char* const kMedals[kPcHubMedals] = {"Platinum", "Gold", "Silver", "Bronze"};
    static const unsigned int kInk[kPcHubMedals] = {kPcUiWhite, 0xFF3CC8F5u, 0xFFD8D0C8u, 0xFF66A0E0u};
    const float right = r.x + r.w - 30.0f, step = 112.0f;
    PcUiText(r.x + 30.0f, y, 20.0f, PcUiAlpha(kPcUiSmall, a), "MEDALS WON", kPcUiBold);
    for (int m = 0; m < kPcHubMedals; m++)
        PcUiText(right - (kPcHubMedals - 1 - m) * step, y, 20.0f, PcUiAlpha(kInk[m], a), kMedals[m], kPcUiAlignRight);
    for (int i = 0; i < kPcHubMedalKinds; i++) {
        y += 30.0f;
        PcUiText(r.x + 30.0f, y, 24.0f, PcUiAlpha(kPcUiSoft, a), kKinds[i], 0);
        for (int m = 0; m < kPcHubMedals; m++) {
            char n[16];
            snprintf(n, sizeof n, "%d", won.n[i][m]);
            PcUiText(right - (kPcHubMedals - 1 - m) * step, y, 24.0f,
                     won.n[i][m] ? PcUiAlpha(kPcUiWhite, a) : PcUiAlpha(kPcUiMuted, 0.6f * a), n, kPcUiAlignRight);
        }
    }
}

} // namespace

/** The rider card at @p r (the page's, the loading screen's): the portrait, @p player's name (0: none), the rider,
 *  money, collectibles, the attributes as levels of 11, each peak's medals (@p rider 0: a new career's), and with
 *  @p won (the page's, round K19) the medals this rider has won, in closer rows. */
void PcHubCtmCard(const PcUiRect& r, const PcHubCtmRider* rider, int character, const char* player, float a,
                  const PcHubMedalsWon* won)
{
    const float attributeStep = won ? 34.0f : 38.0f, peakStep = won ? 32.0f : 36.0f;
    PcUiPanel(r, a);
    PcUiRect pic = {r.x + 24.0f, r.y + 24.0f, 320.0f, 160.0f};
    PcHubUiPortrait(pic, character, false, a);
    float tx = pic.x + pic.w + 28.0f, ty = r.y + 30.0f;
    if (player && player[0]) {
        PcUiText(tx, ty - 6.0f, 20.0f, PcUiAlpha(kPcUiSmall, a), player, kPcUiBold);
        ty += 22.0f;
    }
    PcUiText(tx, ty, 44.0f, PcUiAlpha(kPcUiWhite, a), PcHubCharacterName(character), 0);
    char line[64];
    if (rider) {
        snprintf(line, sizeof line, "$%d", rider->money);
        PcUiText(tx, ty + 60.0f, 34.0f, PcUiAlpha(kPcUiLime, a), line, kPcUiBold);
        snprintf(line, sizeof line, "%d collectible%s", rider->collectibles, rider->collectibles == 1 ? "" : "s");
        PcUiText(tx, ty + 104.0f, 24.0f, PcUiAlpha(kPcUiSoft, a), line, 0);
    } else {
        PcUiText(tx, ty + 60.0f, 26.0f, PcUiAlpha(kPcUiMuted, a), "New career", 0);
    }
    float y = pic.y + pic.h + 30.0f;
    for (int i = 0; i < 7; i++) {
        PcUiText(r.x + 30.0f, y, 24.0f, PcUiAlpha(kPcUiSoft, a), kAttributeNames[i], 0);
        int level = rider ? rider->attributes[i] / kPointsPerLevel : 1;     // (a new career's: level 1 each)
        level = level < 0 ? 0 : level > 11 ? 11 : level;
        for (int k = 0; k < 11; k++) {
            PcUiRect pip = {r.x + 260.0f + k * 32.0f, y + 4.0f, 26.0f, 18.0f};
            unsigned int c = k < level ? kPcUiOrange : 0x38FFFFFFu;
            PcUiSlantBox(pip, PcUiAlpha(c, a), PcUiAlpha(c, a), 0.25f);
        }
        y += attributeStep;
    }
    y += 12.0f;
    for (int p = 0; p < 3; p++) {
        bool open = p == 0 || (rider && (p == 1 ? rider->peak2 : rider->peak3));    // (a new career's: Peak 1)
        snprintf(line, sizeof line, "Peak %d", p + 1);
        PcUiText(r.x + 30.0f, y, 24.0f, PcUiAlpha(open ? kPcUiSoft : kPcUiMuted, a), line, 0);
        if (!open)
            snprintf(line, sizeof line, "Locked");
        else
            snprintf(line, sizeof line, "Race %d   Freestyle %d", rider ? rider->raceMedals[p] : 0,
                     rider ? rider->trickMedals[p] : 0);
        PcUiText(r.x + 260.0f, y, 24.0f, PcUiAlpha(open ? kPcUiWhite : kPcUiMuted, a), line, 0);
        y += peakStep;
    }
    if (won)
        MedalsWon(r, y + 14.0f, *won, a);
}

// ---- the page ----

namespace {

/** The page's id: the hub's (the front end's Back from it is handled here). */
const int kPageId = 9;

/** A place's name: SSX 3's location ("Snow Jam", "Green Base Station"), with an event segment's event after it. */
void PlaceName(int location, int kind, int event, char* out, int size)
{
    const char* name = PcHubCtmPlaceName(location);
    if (kind == kPcHubCtmEvent)
        snprintf(out, size, "%s  -  %s", name, PcHubCtmEventName(location, event));
    else
        snprintf(out, size, "%s", name);
}

/** Online Conquer the Mountain's page (see the file comment). */
struct cPCHubCareer : public cFEState {
    cPCHubCareer(cUIEngine* engine)
        : cFEState(engine), mLeaving(false), mFrames(0), mLeaveFrame(0), mCharacter(-1), mReq(0), mTogether(0),
          mDialog(0), mAskedMs(0), mLogged(-1), mShared(false), mFileMs(0)
    {
        mHashName = kPageId;
        mTitle[0] = mBody[0] = mFileHash[0] = 0;
    }

    virtual void onCreateScreen()
    {
        mpScreen = (cUIScreen*)cUIEngine_addScreenByHashName(mpEngine, this, GetHashValue32("11my_rules"), 0);
        if (mpScreen)
            cUIScreen_playFrame(mpScreen, 0, 0);
        PcUiReset();
        PcHubFlush();
        PcHubCareerFetch();
        mAskedMs = PcHubNowMs();
        gHo.pageOpened = true;
        HostLog("hub", "ui: the career page opens");
    }

    virtual void onUpdate()
    {
        cFEState::onUpdate();
        mFrames++;
        if (mLeaving) {
            PcCoopLoadPage(mShared);        // (into the shared lodge: the screen stands until that is up)
            return;
        }
        PcHubUpdate();
        PcHubEvent ev;
        while (!mLeaving && PcHubPoll(&ev)) {
            if (ev.type == kPcHubReply && mReq && ev.request == mReq) {
                mReq = 0;
                if (ev.error)
                    error("Not now", ev.text[0] ? ev.text : PcHubErrorText(ev.error));
            } else if (ev.type == kPcHubReply && ev.error && ev.request && ev.request == PcHubLodgeOrderRequest()) {
                error("Order refused", ev.text[0] ? ev.text : PcHubErrorText(ev.error));    // round CTMDROP1
            }
        }
        if (gHo.failNew && !mDialog) {
            gHo.failNew = false;
            error("Can't reach your session", gHo.failWhy);
        }
        // the session asked again while waiting (a dropped event stream must not leave the page waiting forever)
        const PcHubCtm& s = PcHubGetCtm();
        // round COLODGE: both are in the lodge: this player's opens by itself, under the loading screen
        if (s.known && s.state == kPcHubCtmParked && s.lodge.on && !mDialog && !PcHubLodgeOn())
            shared(s);
        bool waits = s.known && (s.state == kPcHubCtmWaiting || s.state == kPcHubCtmStarting
                                 || s.state == kPcHubCtmRunning || s.state == kPcHubCtmEnding);
        if (waits && !gHo.pending && PcHubNowMs() - mAskedMs > kRetryMs) {
            mAskedMs = PcHubNowMs();
            PcHubCareerFetch();
        }
        if (!PcHubRacing() && PcHubNeedsSignIn()) {
            HostLog("hub", "ui: the career page: not signed in: the sign-in screen");
            go(PcHubNewSignIn(mpEngine));
        } else if (!PcHubCtmOffered() && PcHubGetStatus().known && !PcHubCtmActive()) {
            HostLog("hub", "ui: the career page: the service does not offer it: the hub");
            go(PcHubNewHub(mpEngine, 0));
        }
        // round COOPLOAD: a co-op session's loading screen stands over the page while it waits for the next part
        PcCoopLoadPage(!mLeaving && !mDialog && s.partner[0] && !s.partnerAway[0] && !gHo.unreachable
                       && (waits || PcHubCtmHandingOff() || s.lodge.on));
    }

    virtual bool onInputBegin(cUIInput* input)
    {
        if (!input || mLeaving || PcCoopLoadOn())
            return true;
        if (input->isNext())
            PcUiPushAction(kPcUiConfirm);
        if (input->isPrevious())
            PcUiPushAction(kPcUiBack);
        if (input->isOption())
            PcUiPushAction(kPcUiAlt);
        if (input->isUp())
            PcUiPushAction(kPcUiUp);
        if (input->isDown())
            PcUiPushAction(kPcUiDown);
        if (input->isLeft())
            PcUiPushAction(kPcUiLeft);
        if (input->isRight())
            PcUiPushAction(kPcUiRight);
        return true;
    }

    virtual void onRender2D()
    {
        if (mpScreen) {
            static const int kKeep[] = {0x00000687, 0x00006894, 0x08FD646E, 0x0832D0CE};  // bg, art, the ice art
            for (cListNode* n = mpScreen->mRootGroup.mList.first(); n && !cListNode_isSentinel(n); n = n->mpNext) {
                cUIThing* thing = static_cast<cUIThing*>(n);
                bool keep = false;
                for (unsigned i = 0; i < sizeof kKeep / sizeof kKeep[0]; i++)
                    keep = keep || thing->mHashName == kKeep[i];
                thing->setVisible(keep);
            }
            cFEState::onRender2D();
        }
        build();
    }

  private:
    /** Round COLODGE: into the lodge both share, once this player's career is here. */
    void shared(const PcHubCtm& s)
    {
        if (!PcHubCtmCareerCached(s.career)) {
            char path[kSaveFsPathMax + 80];
            if (strcmp(mFileHash, s.career) || PcHubNowMs() - mFileMs > kRetryMs) {
                snprintf(mFileHash, sizeof mFileHash, "%s", s.career);
                mFileMs = PcHubNowMs();
                if (CachePath(s.career, path, sizeof path))
                    PcHubCareerFileGet(s.career, path);
            }
            return;
        }
        char why[120];
        if (cUIState* next = PcHubLodgeOpen(mpEngine, why, sizeof why)) {
            HostLog("hub", "ui: career: into the lodge with %s", s.partner);
            mShared = true;
            go(next);
        } else {
            error("The lodge", why);
        }
    }

    void sound(int which)
    {
        if (mpEngine->mpSound)
            mpEngine->mpSound->playSound(which);
    }

    void go(cUIState* next)
    {
        if (!next || mLeaving)
            return;
        mLeaving = true;
        mLeaveFrame = mFrames;
        PcHubGo(this, next);        // (round K15: with the screen's "TransitionOut": a state only goes once it has
                                    // played; without it Back, the lodge and the sign-in never came up)
    }

    void error(const char* title, const char* body)
    {
        mDialog = 1;
        snprintf(mTitle, sizeof mTitle, "%s", title);
        snprintf(mBody, sizeof mBody, "%s", body);
        sound(cUISoundInterface::kMenuError);
        HostLog("hub", "ui: career: dialog: %s: %s", title, body);
    }

    /** The rider the page shows: the session's, else the one picked; before a pick (round K15) the one the career last
     *  rode, or the Riders list's top rider for a new career. */
    int rider()
    {
        const PcHubCtm& s = PcHubGetCtm();
        if (PcHubCtmActive())
            return s.character;
        if (mCharacter >= 0)
            return mCharacter;
        const PcHubCareer& k = PcHubGetCareer();
        const int c = k.known && k.has && k.rider >= 0 ? k.rider : PcHubGetRiders().rank[0].character;
        return c >= 0 && c < kPcHubCharacters ? c : 4;
    }

    /** The rider row ("<   Zoe   >") at (@p x, @p y). @return -1, 0 or 1: the way it was turned */
    int riderRow(float x, float y, float w, int ch, float in)
    {
        char line[48];
        PcUiRect fr = {x, y, w, 64.0f};
        PcUiItemState st = PcUiItem("rider", fr, kPcUiFlip, "Change rider.");
        PcUiRect shown = {fr.x + 6.0f * st.focus, fr.y, fr.w, fr.h};
        PcUiBox(shown, PcUiAlpha(0x40000000u, in), PcUiAlpha(0x40000000u, in), false, -12.0f, 0, 0.0f);
        PcUiFocusBox(shown, st.focus * in, st.shine, false);
        snprintf(line, sizeof line, "<   %s   >", PcHubCharacterName(ch));
        PcUiText(shown.x + shown.w * 0.5f, shown.y + 14.0f, 32.0f, PcUiAlpha(kPcUiWhite, in), line, kPcUiAlignCentre);
        return st.flip;
    }

    /** The party of two's ride asked for (riding as @p ch): the partner's Join, or its running session at once. */
    void together(int ch)
    {
        sound(cUISoundInterface::kMenuSelect);
        mReq = PcHubCtmStartTogether(ch);
        mTogether = 1;
        HostLog("hub", "ui: career: ride together with %s (request %d)", PcHubCharacterName(ch), mReq);
    }

    /** What the page shows (logged once per change: the tests read it). */
    enum View { kViewStart, kViewLoading, kViewParked, kViewLodge };

    void logView(int v, const char* line)
    {
        if (v == mLogged)
            return;
        mLogged = v;
        HostLog("hub", "ui: career: %s", line);
    }

    void build()
    {
        PcUiBegin();
        PcUiRect safe = PcUiSafe();
        float in = PcUiAppear("career", 300.0f);
        in = 1.0f - (1.0f - in) * (1.0f - in);
        if (mLeaving)
            PcUiSetOpacity(1.0f - (mFrames - mLeaveFrame) / 12.0f);
        if (PcUiFocusMoved())
            sound(cUISoundInterface::kMenuNavVertical);
        PcHubUiPlate("Conquer the Mountain", in);
        const PcHubCtm& s = PcHubGetCtm();
        const PcHubCareer& c = PcHubGetCareer();
        const int ch = rider();
        // the record: the session's career, else the account's (its file cached by a segment, or asked for here)
        const char* hash = PcHubCtmActive() && s.career[0] ? s.career : c.has ? c.hash : "";
        PcHubCtmRider card;
        bool have = hash[0] && PcHubCtmRiderFrom(hash, ch, &card);
        if (hash[0] && !have && strcmp(mFileHash, hash) && !PcHubCtmHandingOff()) {
            char path[kSaveFsPathMax + 80];     // (once per career, not while a hand-off brings its own: a refusal
                                                // leaves the card's record out)
            snprintf(mFileHash, sizeof mFileHash, "%s", hash);
            if (CachePath(hash, path, sizeof path))
                PcHubCareerFileGet(hash, path);
        }
        float x = safe.x + (1.0f - in) * -60.0f;
        const PcHubMedalsWon* won = have && c.has && c.wonKnown ? &c.won[ch] : 0;       // (round K19)
        PcUiRect r = {x, 186.0f, 720.0f, won ? 744.0f : 680.0f};
        PcHubCtmCard(r, have ? &card : 0, ch, 0, in, won);
        if (have && c.has && c.completion >= 0 && !strcmp(hash, c.hash)) {
            char pct[32];
            snprintf(pct, sizeof pct, "%d.%d%% complete", c.completion / 10, c.completion % 10);
            PcUiText(r.x + r.w - 30.0f, r.y + 30.0f, 24.0f, PcUiAlpha(kPcUiSoft, in), pct, kPcUiAlignRight);
        }
        // the right column: what comes next
        const bool lodge = s.known && s.state == kPcHubCtmParked && s.stationLocation >= 0 && s.stationArg == 4
                           && !PcHubCtmHandingOff();
        float px = safe.x + safe.w - 560.0f + (1.0f - in) * 60.0f;
        PcUiRect p = {px, 186.0f, 560.0f, lodge ? 550.0f : 470.0f};
        PcUiPanel(p, in);
        int actions[4];
        const char* labels[4];
        int n = 0;
        bool over = mDialog != 0;
        bool loading = s.known && (s.state == kPcHubCtmWaiting || s.state == kPcHubCtmStarting
                                   || s.state == kPcHubCtmRunning || s.state == kPcHubCtmEnding);
        char line[140];
        if (loading || PcHubCtmHandingOff()) {
            // between segments: the loading card (the next place, a spinner); the hand-off starts the segment
            logView(kViewLoading, "loading");
            int loc = s.number ? s.location : s.nextLocation;
            PlaceName(loc, s.number ? s.kind : s.nextKind, s.number ? s.event : s.nextEvent, line, sizeof line);
            PcUiText(p.x + 30.0f, p.y + 30.0f, 22.0f, PcUiAlpha(kPcUiSmall, in), "NEXT", kPcUiBold);
            PcUiText(p.x + 30.0f, p.y + 62.0f, 40.0f, PcUiAlpha(kPcUiWhite, in), loc >= 0 ? line : "Your session",
                     0);
            float uv[4];
            PcUiRect pic = {p.x + 30.0f, p.y + 130.0f, 300.0f, 150.0f};
            if (loc >= 0 && loc <= 16 && PcHubUiCoursePicture(loc, 0, uv))
                PcUiImage(pic, uv, PcUiAlpha(kPcUiWhite, in), 10.0f, false);
            if (PcHubCtmStoppedLine())
                PcUiTextWrap(p.x + 30.0f, p.y + 314.0f, p.w - 60.0f, 24.0f, PcUiAlpha(kPcUiAmber, in),
                             PcHubCtmStoppedLine(), 0);
            PcUiSpinner(p.x + p.w - 70.0f, p.y + p.h - 70.0f, 26.0f);
            PcUiText(p.x + 30.0f, p.y + p.h - 84.0f, 26.0f, PcUiAlpha(gHo.unreachable ? kPcUiAmber : kPcUiMuted, in),
                     gHo.unreachable ? "Can't reach SSX 3 Online" : s.state == kPcHubCtmWaiting ? "Waiting for a server"
                     : "Loading", 0);
        } else if (s.known && s.state == kPcHubCtmParked) {
            // round K6: at a lodge's door, Enter the lodge first; Continue rides on past the station
            const bool checking = s.orderState == kPcHubCtmOrderRunning;
            logView(lodge ? kViewLodge : kViewParked, lodge ? "parked at a lodge" : "parked");
            PcUiText(p.x + 30.0f, p.y + 30.0f, 22.0f, PcUiAlpha(kPcUiSmall, in), lodge ? "LODGE" : s.away[0] ? "AWAY"
                     : "PAUSED", kPcUiBold);   // (round K12: AWAY: dropped from a co-op session, the partner rides)
            if (s.partner[0]) {
                snprintf(line, sizeof line, "WITH %s%s", s.partner, s.partnerAway[0] ? " (AWAY)" : "");
                PcUiText(p.x + p.w - 30.0f, p.y + 30.0f, 22.0f, PcUiAlpha(kPcUiSoft, in), line,
                         kPcUiBold | kPcUiAlignRight);
            }
            PlaceName(s.nextLocation, kPcHubCtmWorld, 0, line, sizeof line);
            PcUiText(p.x + 30.0f, p.y + 62.0f, 40.0f, PcUiAlpha(kPcUiWhite, in), line, 0);
            if (s.note[0])                      // round K15: why ("Connection lost", "The server stopped")
                PcUiText(p.x + 30.0f, p.y + 114.0f, 24.0f, PcUiAlpha(kPcUiAmber, in), s.note, 0);
            float by = p.y + 160.0f;
            PcUiItemState st;
            bool enter = false;
            if (lodge) {                        // round K18: who rides on: the account's career, that rider's own
                const int turn = riderRow(p.x + 30.0f, by, p.w - 60.0f, ch, in);    // attributes and gear
                if (turn && !mReq && !checking) {
                    sound(cUISoundInterface::kMenuNavVertical);
                    mReq = PcHubCtmSwitchRider((ch + turn + kPcHubCharacters) % kPcHubCharacters);
                }
                by += 80.0f;
                PcUiRect b0 = {p.x + 30.0f, by, p.w - 60.0f, 64.0f};
                st = PcHubUiButton("lodge", b0, "Enter the lodge", kPcUiDefault, "Gear and attributes.", true, in);
                enter = (st.activated || PcHubLodgeTakeTestOpen()) && !mReq && !checking;
                by += 80.0f;
            }
            if (enter) {
                char why[120];
                sound(cUISoundInterface::kMenuSelect);
                cUIState* next = PcHubLodgeOpen(mpEngine, why, sizeof why);
                if (next) {
                    HostLog("hub", "ui: career: enter the lodge");
                    go(next);
                } else {
                    HostLog("hub", "ui: career: the lodge did not open (%s)", why);
                    error("The lodge", why);
                }
            }
            PcUiRect b1 = {p.x + 30.0f, by, p.w - 60.0f, 64.0f};
            st = PcHubUiButton("cont", b1, s.away[0] ? "Rejoin" : "Continue", lodge ? 0 : kPcUiDefault,
                               s.away[0] ? "Ride with your partner again." : "Ride on from here.", !lodge, in);
            if (st.activated && !mReq && !checking) {
                sound(cUISoundInterface::kMenuSelect);
                mReq = PcHubCtmContinue();
                HostLog("hub", "ui: career: continue (request %d)", mReq);
            }
            by += 80.0f;
            PcUiRect b2 = {p.x + 30.0f, by, p.w - 60.0f, 64.0f};
            st = PcHubUiButton("end", b2, "End session", 0, "Your progress is kept.", false, in);
            if (st.activated && !mReq) {
                sound(cUISoundInterface::kMenuSelect);
                mReq = PcHubCtmEnd();
                HostLog("hub", "ui: career: end (request %d)", mReq);
            }
            // the lodge's order: checked by the hub (a spinner), then in (the card shows the new record) or refused
            if (checking) {
                PcUiSpinner(p.x + p.w - 70.0f, p.y + p.h - 50.0f, 22.0f);
                PcUiText(p.x + 30.0f, p.y + p.h - 64.0f, 24.0f, PcUiAlpha(kPcUiMuted, in), "Checking your order", 0);
            } else if (s.orderState == kPcHubCtmOrderDone) {
                PcUiText(p.x + 30.0f, p.y + p.h - 64.0f, 24.0f, PcUiAlpha(kPcUiSoft, in), "Order complete", 0);
            }
            if (s.orderId != gHo.orderSeen && (s.orderState == kPcHubCtmOrderDone
                                            || s.orderState == kPcHubCtmOrderRefused)) {
                gHo.orderSeen = s.orderId;
                HostLog("hub", "ui: career: order %d %s%s%s", s.orderId, s.orderState == kPcHubCtmOrderDone ? "done"
                        : "refused", s.orderWhy[0] ? ": " : "", s.orderWhy);
                if (s.orderState == kPcHubCtmOrderRefused)
                    error("Order refused", s.orderWhy[0] ? s.orderWhy : "The lodge's order was refused.");
            }
        } else {
            logView(kViewStart, "start");
            PcUiText(p.x + 30.0f, p.y + 30.0f, 22.0f, PcUiAlpha(kPcUiSmall, in), "RIDER", kPcUiBold);
            const int turn = riderRow(p.x + 30.0f, p.y + 62.0f, p.w - 60.0f, ch, in);
            PcUiItemState st;
            if (turn && !PcHubCtmActive()) {
                mCharacter = (ch + turn + kPcHubCharacters) % kPcHubCharacters;
                sound(cUISoundInterface::kMenuNavVertical);
            }
            // round K12: a party of two rides together (the other's invite: Join; CTM3_DESIGN.md 2.3)
            const PcHubParty& party = PcHubGetParty();
            const char* mate = 0;
            for (int i = 0; party.in && party.count == 2 && i < party.count; i++)
                if (!party.members[i].you)
                    mate = party.members[i].name;
            // round CTMDROP1: after a Quit from their co-op ride: the way back first
            const bool again = mate && gHo.back && !PcHubCtmActive() && !strcmp(gHo.mate, mate);
            if (again) {
                PcUiRect b0 = {p.x + 30.0f, p.y + 160.0f, p.w - 60.0f, 64.0f};
                snprintf(line, sizeof line, "Rejoin %s", mate);
                st = PcHubUiButton("together", b0, line, kPcUiDefault, "Ride with your partner again.", true, in);
                if (st.activated && !mReq)
                    together(ch);
            }
            PcUiRect b1 = {p.x + 30.0f, p.y + (again ? 240.0f : 160.0f), p.w - 60.0f, 64.0f};
            st = PcHubUiButton("start", b1, c.known && !c.has ? "Start career" : again ? "Ride alone" : "Ride",
                               again ? 0 : kPcUiDefault, "Ride your online career.", !again, in);
            if (st.activated && !mReq) {
                sound(cUISoundInterface::kMenuSelect);
                mReq = PcHubCtmStart(ch);
                HostLog("hub", "ui: career: start with %s (request %d)", PcHubCharacterName(ch), mReq);
            }
            if (mate) {
                const bool asked = !strcmp(PcHubCtmInviteFrom(), mate);
                PcUiRect b2 = {p.x + 30.0f, p.y + 240.0f, p.w - 60.0f, 64.0f};
                snprintf(line, sizeof line, asked ? "Join %s" : "Ride with %s", mate);
                if (!again) {
                    st = PcHubUiButton("together", b2, line, 0, "Conquer the Mountain together.", true, in);
                    if (st.activated && !mReq)
                        together(ch);
                }
                if (mTogether && !PcHubCtmActive()) {
                    snprintf(line, sizeof line, "Waiting for %s", mate);
                    PcUiText(p.x + 30.0f, p.y + p.h - 64.0f, 24.0f, PcUiAlpha(kPcUiMuted, in), line, 0);
                }
            } else if (party.in && party.count > 2) {   // round K16: a larger party: the button says why it can't
                PcUiRect b2 = {p.x + 30.0f, p.y + 240.0f, p.w - 60.0f, 64.0f};
                st = PcHubUiButton("together", b2, "Ride together", kPcUiDisabled, "For a party of two.", true, in);
                if (st.refused)
                    sound(cUISoundInterface::kMenuError);
            }
        }
        if (mDialog) {
            static const char* const kOk[1] = {"OK"};
            if (PcUiDialog(mTitle, mBody, kOk, 1, 0, kPcUiToneBad) >= 0) {
                mDialog = 0;
                sound(cUISoundInterface::kMenuCancel);
            }
        }
        if (!over && PcUiTake(kPcUiBack)) {
            sound(cUISoundInterface::kMenuCancel);
            if (mTogether && !PcHubCtmActive()) {   // round K15: no longer waiting: the request is taken back, or the
                PcHubCtmEnd();                      // partner's Join would pull this rider out of whatever comes next
                HostLog("hub", "ui: career: no longer waiting for the partner");
            }
            HostLog("hub", "ui: career: back to the hub");
            go(PcHubNewHub(mpEngine, 0));
        }
        actions[n] = kPcUiConfirm, labels[n++] = "Select";
        actions[n] = kPcUiBack, labels[n++] = mDialog ? "OK" : "Hub";
        PcUiPromptBar(mDialog ? "" : PcUiHelp(), actions, labels, n);
        PcHubAchNewsDraw(true);     // round ACGAME: what was earned
        PcHubReturnTop();
        PcCoopLoadOver();
        PcUiEnd();
    }

    bool mLeaving;
    int mFrames, mLeaveFrame;
    int mCharacter;             ///< the rider picked (-1: none picked: rider())
    int mReq;                   ///< the session call under way
    int mTogether;              ///< round K12: a ride-together request sent (its pair waits for the other's)
    int mDialog;
    unsigned int mAskedMs;      ///< when the session was last asked for
    int mLogged;                ///< the view last logged
    bool mShared;               ///< round COLODGE: left for the lodge both share
    unsigned int mFileMs;       ///< ... when its career's file was asked for
    char mFileHash[65];         ///< the career whose file was asked for (the card's record)
    char mTitle[64];
    char mBody[kPcHubTextMax + 40];
};

} // namespace

cUIState* PcHubNewCareer(cUIEngine* engine)
{
    return new ("cPCHubCareer", 0, 0) cPCHubCareer(engine);
}
