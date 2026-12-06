// pc/hub/hub.cpp: the online hub's client (round H1; pc/hub/hub.h). Host build only.
//
// One client per process: the back end the setting online_hub names (made at the first call), the model the events
// update, a queue of events for the pages, the Riders list and the player's hub choices in <save folder>/pc/hub.txt.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hub.h"
#include "../classic.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"
#include "../../host/plat/savefs.h"
#include "../../host/plat/settings.h"

extern signed char cFEStateCharSelect_characterOrder[];    // character select's order: index -> character id

namespace {

enum { kQueueMax = 32 };

const char* const kNames[kPcHubCharacters] = {"Moby", "Kaori", "Allegra", "Mac", "Zoe",
                                              "Griff", "Elise", "Nate", "Psymon", "Viggo"};
/** Character select's order (fe/festatecharselect: characterOrder), used when the game's table reads out of range. */
const signed char kOrder[kPcHubCharacters] = {4, 0, 8, 5, 9, 6, 7, 3, 2, 1};

const char* const kErrors[kPcHubErrorCount] = {
    "",
    "Can't reach SSX 3 Online. Check your connection.",
    "SSX 3 Online is down for maintenance.",
    "You are signed out. Sign in again.",
    "This account is banned.",
    "This version of the game is too old for SSX 3 Online. Update needed.",
    "Your game data differs from the server's. Check your disc and Track Packs.",
    "That lobby is full.",
    "No lobby has that code.",
    "Only the host can do that.",
    "No race server is free. Still waiting.",
};

/** The client: the model and the event queue (the back end's sink). */
struct Client : public PcHubSink {
    PcHubBackend* backend;
    int nextId, seq;
    PcHubEvent events[kQueueMax];
    int head, count;
    PcHubStatus status_;
    PcHubMe me_;
    PcHubQueue queue_;
    PcHubLobby lobby_;
    PcHubMatch match_;
    PcHubRace race_;

    void add(int type, int request, int kind, int error, const char* text)
    {
        if (count == kQueueMax) {           // the pages poll every frame; a full queue drops the oldest
            head = (head + 1) % kQueueMax;
            count--;
        }
        PcHubEvent& e = events[(head + count++) % kQueueMax];
        memset(&e, 0, sizeof e);
        e.type = type;
        e.seq = ++seq;
        e.request = request;
        e.kind = kind;
        e.error = error;
        snprintf(e.text, sizeof e.text, "%s", text ? text : "");
    }

    virtual void reply(const PcHubRequest& req, int error, const char* text)
    {
        if (error)
            HostLog("hub", "request %d (kind %d): error %d %s", req.id, req.kind, error, text ? text : "");
        add(kPcHubReply, req.id, req.kind, error, text && text[0] ? text : PcHubErrorText(error));
    }
    virtual void status(const PcHubStatus& s)
    {
        status_ = s;
        status_.known = true;
        add(kPcHubStatusChanged, 0, 0, s.error, s.message);
    }
    virtual void me(const PcHubMe& m)
    {
        me_ = m;
        me_.known = true;
        add(kPcHubMeChanged, 0, 0, 0, m.name);
    }
    virtual void queue(const PcHubQueue& q)
    {
        queue_ = q;
        add(kPcHubQueueChanged, 0, 0, 0, 0);
    }
    virtual void match(const PcHubMatch& m)
    {
        match_ = m;
        match_.known = true;
        HostLog("hub", "match.found %d: %s, %d riders, from %s", m.id, m.track.title, m.count,
                m.fromLobby ? "a lobby" : "quick match");
        for (int i = 0; i < m.count; i++)
            HostLog("hub", "  %d %-12s order %d -> %s", i, m.riders[i].id < 0 ? "(AI)" : m.riders[i].name,
                    m.riders[i].order, m.riders[i].id > 0 ? PcHubCharacterName(m.riders[i].assigned) : "AI rider");
        add(kPcHubMatchFound, 0, 0, 0, m.track.title);
    }
    virtual void race(const PcHubRace& r)
    {
        race_ = r;
        race_.known = true;
        HostLog("hub", "race.ready: race %d, slot %d, server %s (the hand-off to pc/net is round H3)", r.raceId, r.slot,
                r.server);
        add(kPcHubRaceReady, 0, 0, 0, r.server);
    }
    virtual void lobby(const PcHubLobby& l)
    {
        lobby_ = l;
        add(kPcHubLobbyChanged, 0, 0, 0, l.code);
    }
    virtual void lobbyGone(int type, const char* why)
    {
        memset(&lobby_, 0, sizeof lobby_);
        HostLog("hub", "lobby %s: %s", type == kPcHubLobbyKicked ? "kicked" : "closed", why ? why : "");
        add(type, 0, 0, 0, why);
    }
};

Client gClient;
bool gMade;

Client& Get()
{
    if (!gMade) {
        gMade = true;
        const char* kind = PlatSetting("online_hub");
        const char* script = PlatSetting("online_fake");
        if (!kind || strcmp(kind, "fake") != 0)
            HostLog("hub", "online_hub = \"%s\": only the fake back end exists (round H1); using it", kind ? kind : "");
        gClient.backend = PcHubNewFake(script ? script : "");
        HostLog("hub", "back end: %s (script \"%s\")", gClient.backend->name(), script ? script : "");
    }
    return gClient;
}

int Send(PcHubRequest& r)
{
    Client& c = Get();
    r.id = ++c.nextId;
    r.riders = PcHubGetRiders();
    c.backend->send(r);
    return r.id;
}

int Simple(int kind)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kind;
    return Send(r);
}

// ---- the PC save: pc/hub.txt ----

bool gLoaded;
PcHubRiders gRiders;
PcHubQueueRequest gQueueChoices;
PcHubLobbySettings gLobbyChoices;

void Path(char* path, unsigned int n)
{
    snprintf(path, n, "%s/pc/hub.txt", SaveFsRoot());
}

void DefaultTrack(PcHubTrack* t)
{
    memset(t, 0, sizeof *t);
    t->pack = -1;
    t->location = 0;
    snprintf(t->title, sizeof t->title, "Snow Jam");
    t->mode = 0;
}

void Load()
{
    if (gLoaded)
        return;
    gLoaded = true;
    PcHubDefaultRiders(&gRiders);
    memset(&gQueueChoices, 0, sizeof gQueueChoices);
    memset(&gLobbyChoices, 0, sizeof gLobbyChoices);
    DefaultTrack(&gLobbyChoices.track);
    char path[512];
    Path(path, sizeof path);
    unsigned char* data = 0;
    unsigned int size = 0;
    if (SaveFsReadAll(path, &data, &size) != 0 || !data) {
        HostLog("hub", "%s: none yet; the default Riders list", path);
        return;
    }
    PcHubRiders r = gRiders;
    char* p = (char*)data;
    char* end = p + size;
    int ranks = 0;
    while (p < end) {
        char* nl = (char*)memchr(p, '\n', end - p);
        char line[256];
        unsigned int len = (unsigned int)((nl ? nl : end) - p);
        if (len >= sizeof line)
            len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;
        p = nl ? nl + 1 : end;
        int rank, ch, it[kPcHubLookItems], a, b, c;
        char engine[16], title[40];
        if (sscanf(line, "rider %d %d %d %d %d %d %d %d %d %d", &rank, &ch, &it[0], &it[1], &it[2], &it[3], &it[4],
                   &it[5], &it[6], &it[7]) == 2 + kPcHubLookItems && rank >= 1 && rank <= kPcHubSlots) {
            r.rank[rank - 1].character = (signed char)ch;
            for (int k = 0; k < kPcHubLookItems; k++)
                r.rank[rank - 1].items[k] = (unsigned short)it[k];
            ranks++;
        } else if (sscanf(line, "quick_match %d %d %d", &a, &b, &c) == 3) {
            gQueueChoices.mode = a, gQueueChoices.pool = b, gQueueChoices.region = c;
        } else if (sscanf(line, "lobby %d %d %d", &a, &b, &c) == 3) {
            gLobbyChoices.emptySlots = a, gLobbyChoices.visibility = b, gLobbyChoices.region = c;
        } else if (sscanf(line, "lobby_track %d %d %d %15s %39[^\n]", &a, &b, &c, engine, title) == 5) {
            PcHubTrack& t = gLobbyChoices.track;
            t.pack = a, t.location = b, t.mode = c;
            snprintf(t.engine, sizeof t.engine, "%s", strcmp(engine, "-") ? engine : "");
            snprintf(t.title, sizeof t.title, "%s", title);
        }
    }
    free(data);
    if (ranks == kPcHubSlots && PcHubRidersValid(r))
        gRiders = r;
    else
        HostLog("hub", "%s: the Riders list is not six distinct riders; the default list", path);
    HostLog("hub", "%s: riders %s %s %s %s %s %s", path, PcHubCharacterName(gRiders.rank[0].character),
            PcHubCharacterName(gRiders.rank[1].character), PcHubCharacterName(gRiders.rank[2].character),
            PcHubCharacterName(gRiders.rank[3].character), PcHubCharacterName(gRiders.rank[4].character),
            PcHubCharacterName(gRiders.rank[5].character));
}

void Save()
{
    char text[2048], path[512], dir[512];
    int n = snprintf(text, sizeof text, "# SSX 3 PC: the online hub's Riders list and choices (pc/hub/hub.cpp)\n"
                     "version 1\n");
    for (int i = 0; i < kPcHubSlots; i++) {
        const PcHubLook& l = gRiders.rank[i];
        n += snprintf(text + n, sizeof text - n, "rider %d %d", i + 1, l.character);
        for (int k = 0; k < kPcHubLookItems; k++)
            n += snprintf(text + n, sizeof text - n, " %u", l.items[k]);
        n += snprintf(text + n, sizeof text - n, "\n");
    }
    n += snprintf(text + n, sizeof text - n, "quick_match %d %d %d\nlobby %d %d %d\n", gQueueChoices.mode,
                  gQueueChoices.pool, gQueueChoices.region, gLobbyChoices.emptySlots, gLobbyChoices.visibility,
                  gLobbyChoices.region);
    const PcHubTrack& t = gLobbyChoices.track;
    n += snprintf(text + n, sizeof text - n, "lobby_track %d %d %d %s %s\n", t.pack, t.location, t.mode,
                  t.engine[0] ? t.engine : "-", t.title);
    snprintf(dir, sizeof dir, "%s/pc", SaveFsRoot());
    SaveFsMkdirs(dir);
    Path(path, sizeof path);
    if (SaveFsWriteAtomic(path, text, (unsigned int)n) != 0)
        HostLog("hub", "%s: not written (%s)", path, SaveFsError());
}

} // namespace

int PcHubEnabled(void)
{
    return atoi(PcSettingOr("online", "0")) != 0;
}

unsigned int PcHubNowMs(void)
{
    // the game's frames, not the host clock: the front end runs one frame per 59.94 Hz tick in real time and in
    // lockstep alike, so a scripted run sees the Fake's timers at the same frames every time
    int frame = PlatInputFrame();
    return frame < 0 ? 0u : (unsigned int)((unsigned long long)frame * 1001ull / 60ull);
}

void PcHubUpdate(void)
{
    Client& c = Get();
    c.backend->pump(PcHubNowMs(), c);
}

int PcHubPoll(PcHubEvent* ev)
{
    Client& c = Get();
    if (c.count == 0)
        return 0;
    *ev = c.events[c.head];
    c.head = (c.head + 1) % kQueueMax;
    c.count--;
    return 1;
}

void PcHubFlush(void)
{
    Client& c = Get();
    c.head = c.count = 0;
}

int PcHubRequestStatus(void) { return Simple(kPcHubReqStatus); }
int PcHubRequestMe(void) { return Simple(kPcHubReqMe); }
int PcHubQueueCancel(void) { return Simple(kPcHubReqQueueCancel); }
int PcHubLobbyLeave(void) { return Simple(kPcHubReqLobbyLeave); }
int PcHubLobbyStart(void) { return Simple(kPcHubReqLobbyStart); }

int PcHubQueueStart(const PcHubQueueRequest& q)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqQueue;
    r.queue = q;
    return Send(r);
}

int PcHubLobbyCreate(const PcHubLobbySettings& s)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbyCreate;
    r.settings = s;
    return Send(r);
}

int PcHubLobbyJoin(const char* code)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbyJoin;
    snprintf(r.code, sizeof r.code, "%s", code ? code : "");
    return Send(r);
}

int PcHubLobbyReady(bool ready)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbyReady;
    r.flag = ready ? 1 : 0;
    return Send(r);
}

int PcHubLobbySetSettings(const PcHubLobbySettings& s)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbySettings;
    r.settings = s;
    return Send(r);
}

int PcHubLobbyKick(int member)
{
    PcHubRequest r;
    memset(&r, 0, sizeof r);
    r.kind = kPcHubReqLobbyKick;
    r.member = member;
    return Send(r);
}

const PcHubStatus& PcHubGetStatus(void) { return Get().status_; }
const PcHubMe& PcHubGetMe(void) { return Get().me_; }
const PcHubQueue& PcHubGetQueue(void) { return Get().queue_; }
const PcHubLobby& PcHubGetLobby(void) { return Get().lobby_; }
const PcHubMatch& PcHubGetMatch(void) { return Get().match_; }
const PcHubRace& PcHubGetRace(void) { return Get().race_; }

const PcHubMember* PcHubLobbyYou(void)
{
    const PcHubLobby& l = Get().lobby_;
    for (int i = 0; l.state != kPcHubLobbyNone && i < l.count; i++)
        if (l.members[i].you)
            return &l.members[i];
    return 0;
}

const PcHubRiders& PcHubGetRiders(void)
{
    Load();
    return gRiders;
}

void PcHubSetRiders(const PcHubRiders& r)
{
    Load();
    if (!PcHubRidersValid(r)) {
        HostLog("hub", "Riders list refused: not six distinct riders");
        return;
    }
    gRiders = r;
    Save();
    HostLog("hub", "riders saved: %s %s %s %s %s %s", PcHubCharacterName(r.rank[0].character),
            PcHubCharacterName(r.rank[1].character), PcHubCharacterName(r.rank[2].character),
            PcHubCharacterName(r.rank[3].character), PcHubCharacterName(r.rank[4].character),
            PcHubCharacterName(r.rank[5].character));
    Simple(kPcHubReqRiders);                // PUT /v1/me/riders (Send attaches the list)
}

void PcHubDefaultRiders(PcHubRiders* r)
{
    memset(r, 0, sizeof *r);
    for (int i = 0; i < kPcHubSlots; i++)
        r->rank[i].character = (signed char)PcHubCharacterAt(i);
}

int PcHubRidersValid(const PcHubRiders& r)
{
    unsigned int seen = 0;
    for (int i = 0; i < kPcHubSlots; i++) {
        int c = r.rank[i].character;
        if (c < 0 || c >= kPcHubCharacters || (seen >> c & 1))
            return 0;
        seen |= 1u << c;
    }
    return 1;
}

const PcHubQueueRequest& PcHubGetQueueChoices(void)
{
    Load();
    return gQueueChoices;
}

void PcHubSetQueueChoices(const PcHubQueueRequest& q)
{
    Load();
    gQueueChoices = q;
    Save();
}

const PcHubLobbySettings& PcHubGetLobbyChoices(void)
{
    Load();
    return gLobbyChoices;
}

void PcHubSetLobbyChoices(const PcHubLobbySettings& s)
{
    Load();
    gLobbyChoices = s;
    Save();
}

void PcHubAssign(PcHubMember* m, int n)
{
    int idx[kPcHubSlots], humans = 0;
    for (int i = 0; i < n && i < kPcHubSlots; i++) {
        m[i].assigned = -1;
        if (m[i].id > 0)
            idx[humans++] = i;
    }
    for (int a = 1; a < humans; a++)        // by order, then account id (insertion sort: six at most)
        for (int b = a; b > 0; b--) {
            const PcHubMember& x = m[idx[b - 1]];
            const PcHubMember& y = m[idx[b]];
            int xo = x.order > 0 ? x.order : 1 << 30, yo = y.order > 0 ? y.order : 1 << 30;
            if (xo < yo || (xo == yo && x.id <= y.id))
                break;
            int t = idx[b - 1];
            idx[b - 1] = idx[b];
            idx[b] = t;
        }
    unsigned int taken = 0;
    for (int h = 0; h < humans; h++) {
        PcHubMember& p = m[idx[h]];
        for (int k = 0; k < kPcHubSlots && p.assigned < 0; k++) {
            int c = p.riders.rank[k].character;
            if (c >= 0 && c < kPcHubCharacters && !(taken >> c & 1)) {
                p.assigned = (signed char)c;
                taken |= 1u << c;
            }
        }
        for (int c = 0; p.assigned < 0 && c < kPcHubCharacters; c++)   // only with a list that is not six distinct
            if (!(taken >> PcHubCharacterAt(c) & 1)) {
                p.assigned = (signed char)PcHubCharacterAt(c);
                taken |= 1u << p.assigned;
            }
    }
}

const char* PcHubCharacterName(int character)
{
    return character >= 0 && character < kPcHubCharacters ? kNames[character] : "?";
}

int PcHubCharacterAt(int index)
{
    if (index < 0 || index >= kPcHubCharacters)
        return -1;
    int c = cFEStateCharSelect_characterOrder[index];
    return c >= 0 && c < kPcHubCharacters ? c : kOrder[index];
}

const char* PcHubErrorText(int error)
{
    return error > 0 && error < kPcHubErrorCount ? kErrors[error] : "";
}
