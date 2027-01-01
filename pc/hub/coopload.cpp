// pc/hub/coopload.cpp: co-op Conquer the Mountain's one loading screen (round COOPLOAD; pc/hub/coopload.h;
// docs/online/CTM3_TECH.md 11). Host build only; presentation only.
//
// Who draws it, module by module (each step of a boundary is the next module's, bx/appman's loop):
//   cPreFELoadScreen, cFELoadScreen   hooks fe_preload_2d, fe_load_2d (pc/hub/hubreturn.cpp): PcCoopLoadFrame
//   cRealFE (the career page)         hook fe_render: this screen in place of the front end's picture while the page
//                                     waits for the next part (PcCoopLoadPage); the page's update runs on under it
//   cPreGameLoadScreen                hook game_preload_2d
//   cGameLoadScreen, then the ride    pc/hub/hubload.cpp: PcCoopLoadGame, its crossfade into the ride as before
// Their sound is one too (hook loading_loop, round COFLOW): the loading loop that begins as the part ends plays on to
// the ride; the front end's load stopped it, and the next part's began it again about a second later.
// The modules' own fades (to and from black) are skipped while it is up. The page itself comes back at once when there
// is something to say or to choose: a failure, a session parked, nothing heard for kPageMs.
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include <stdio.h>
#include <string.h>

#include "fe/fereal.h"
#include "main/loadscreens.h"
#include "main/ssxapp.h"
#include "render/ps2graphicsman.h"
#include "main/loadindicator.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "sound/ssxaudiohelpers.h"

#include "coopload.h"
#include "hubach.h"
#include "hub.h"
#include "hubpage.h"
#include "hubui.h"
#include "lodgeduo.h"
#include "../classic.h"
#include "../ctm/coophud.h"
#include "../ctm/event.h"
#include "../ctm/world.h"
#include "../net/race.h"
#include "../net/teams.h"

#include "../../host/plat/hostlog.h"

extern "C" unsigned long long PlatNetNowNs(void);   // host/plat/udp.h: the monotonic wall clock
extern "C" void PcFeMenuMusic(const char* page);    // pc/hub/hubrace.cpp

namespace {

enum {
    kSlots = 2,
    kPoints = 5,                ///< an attribute's points a level (pc/hub/hubctm.cpp)
    kLevels = 11,
    kFadeMs = 200,              ///< the screen's fade in over black or the page, and out over the page
    kPageMs = 45000,            ///< the next part's server not up for so long (it takes 4 to 16 s): the page
    kNoPageMs = 3000,           ///< the front end back for so long and no career page: the screen goes
    kRetryFrames = 30           ///< a career's file looked for this often until it is there
};

/** The local bar's share of each step (percent): a boundary's steps measured, about in proportion. */
const float kPreEnd = 5.0f, kFrontEnd = 40.0f, kPageEnd = 60.0f;

enum Step { kOff = 0, kLeave, kPage, kGame };

const char* const kNames[7] = {"Speed", "Acceleration", "Trick", "Edging", "Spin", "Toughness", "Stability"};

struct Rider {
    char name[24];
    int character;              ///< -1: not known yet
    int points[7];
    bool have;                  ///< points[] known
    char career[65];            ///< the career they were read from ("": the ride's record)
};

struct Next {
    bool known;                 ///< title, place and event below
    char title[40];
    int location;               ///< -1: not known
    bool event;
};

struct Cover {
    int step;                   ///< Step
    int race;                   ///< the part ended or loading (PcRaceNumber)
    int local;                  ///< this player's slot
    Rider rider[kSlots];
    Next next;
    bool partnerRides;          ///< the partner rides on in it: only this player loads (back from the lodge)
    float bar[kSlots], base;    ///< the bars as shown; the local one's at the game's own load
    unsigned long long openNs, stepNs, heardNs, outNs, pageNs, feNs;    ///< feNs: the front end's first frame under it
    unsigned int stepMs[4];     ///< the log: each step's time
    int firstFrame, drawn;      ///< the renderer's frame at the first picture, the pictures drawn
    int lastFrame;              ///< ... at the last one (a gap: something else was shown)
    bool page;                  ///< the career page waits for the part (its update said so)
    bool quiet;                 ///< the front end's menu music was not started
    bool loop;                  ///< the loading loop plays on past the front end's load (hook loading_loop)
    int retry;
    bool catchUp;               ///< the part's catch-up runs behind the screen (back from the lodge, a rejoin),
    bool wasCatchUp;            ///< ... and did at the last picture
} gC;

/** The last co-op part this process loaded: what its end needs once the race is gone. */
struct Last {
    int race;
    PcRaceDesc desc;
    int local;
    Rider rider[kSlots];
} gLast;

int gLeft;                      ///< the race whose end was decided on (PcCoopLoadLeaving, once a race),
bool gLeftOurs;                 ///< ... and whether this screen takes it
bool gGaveUp;                   ///< the page took over from a wait too long: until it waits no more

double MsSince(unsigned long long ns)
{
    const unsigned long long now = PlatNetNowNs();
    return ns && now > ns ? (double)(unsigned int)((now - ns) / 1000000ull) : 0.0;
}

float Clamp(float v)
{
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

void GoTo(int step)
{
    if (gC.step == step)
        return;
    const unsigned long long now = PlatNetNowNs();
    if (gC.step)
        gC.stepMs[gC.step] += (unsigned int)MsSince(gC.stepNs);
    gC.step = step;
    gC.stepNs = now;
}

void Open(int step, const char* why)
{
    memset(&gC, 0, sizeof gC);
    gC.openNs = PlatNetNowNs();
    gC.next.location = -1;
    gC.rider[0].character = gC.rider[1].character = -1;
    GoTo(step);
    HostLog("hub", "co-op loading: the screen opens (%s)", why);
}

/** The loading loop kept past the front end's load ends: there is no next part's load to take it over. */
void LoopOver()
{
    if (!gC.loop)
        return;
    gC.loop = false;
    if (cSSXAudio* audio = cAudioInterface::bxAudio())
        audio->StopLoadingLoop(1.0f);
}

void Close(const char* why)
{
    if (!gC.step)
        return;
    GoTo(kOff);
    LoopOver();
    const int frames = gC.drawn ? gC.lastFrame - gC.firstFrame : 0;
    HostLog("hub", "co-op loading: the screen closes (%s) after %.2f s: the way back %.2f, the next part's server "
            "%.2f, its load %.2f; the next part known at %.2f; %d of %d pictures its own", why,
            MsSince(gC.openNs) / 1000.0, gC.stepMs[kLeave] / 1000.0, gC.stepMs[kPage] / 1000.0,
            gC.stepMs[kGame] / 1000.0, gC.heardNs ? (gC.heardNs - gC.openNs) / 1e9 : -1.0, gC.drawn, frames);
    if (gC.quiet)
        PcFeMenuMusic("the career page");
}

// ---- what comes next ---------------------------------------------------------------------------------------------

void SetNext(bool event, int gameEvent, int location)
{
    Next n;
    memset(&n, 0, sizeof n);
    n.known = true;
    n.event = event;
    n.location = location;
    snprintf(n.title, sizeof n.title, "%s", event ? PcHubCtmEventName(location, gameEvent) : "Free Roam");
    if (gC.next.known && gC.next.location == location && !strcmp(gC.next.title, n.title))
        return;
    gC.next = n;
    gC.heardNs = gC.heardNs ? gC.heardNs : PlatNetNowNs();
    HostLog("hub", "co-op loading: next: %s at %s (%.2f s)", n.title,
            location >= 0 ? PcHubCtmPlaceName(location) : "a place not known yet", MsSince(gC.openNs) / 1000.0);
}

/** The next part as the hub has it, its riders and their careers. */
void HubSays(bool fromPage)
{
    int kind = 0, event = 0, location = -1;
    const bool next = PcHubCtmNext(fromPage, &kind, &event, &location) != 0;
    if (next)
        SetNext(kind == kPcHubCtmEvent, event, location);
    const PcHubCtm& s = PcHubGetCtm();
    if (!s.known || !s.partner[0])
        return;
    const int me = s.coopSlot == 1 ? 1 : 0;
    gC.local = me;
    const PcHubMe& self = PcHubGetMe();
    if (!gC.rider[me].name[0] && self.known)
        snprintf(gC.rider[me].name, sizeof gC.rider[me].name, "%s", self.name);
    if (!gC.rider[1 - me].name[0])
        snprintf(gC.rider[1 - me].name, sizeof gC.rider[1 - me].name, "%s", s.partner);
    // each rider's attributes from the careers the part starts on, once their files are here
    const char* career[kSlots] = {"", ""};
    career[me] = s.career;
    if (s.segCareer2[0])
        career[1 - me] = me ? s.segCareer : s.segCareer2;
    if (fromPage)
        gC.partnerRides = next && s.number && s.joins > 0;      // (back into the running part: only this player loads)
    const int who[kSlots] = {me ? s.partnerCharacter : s.character, me ? s.character : s.partnerCharacter};
    const bool look = --gC.retry <= 0;
    if (look)
        gC.retry = kRetryFrames;
    for (int i = 0; i < kSlots; i++) {
        Rider& r = gC.rider[i];
        PcHubCtmRider rec;
        if (who[i] < 0 || who[i] >= kPcHubCharacters)
            continue;
        if (r.character != who[i])
            r.character = who[i], r.have = false, r.career[0] = 0;
        if (!look || !career[i][0] || !strcmp(r.career, career[i]) || !PcHubCtmRiderFrom(career[i], who[i], &rec))
            continue;
        memcpy(r.points, rec.attributes, sizeof r.points);
        r.have = true;
        snprintf(r.career, sizeof r.career, "%s", career[i]);
    }
}

// ---- the picture -------------------------------------------------------------------------------------------------

/** Two riders' cards, their attributes side by side, the place and whom the load waits for (CTM_PLAY2.md, picture 13).
 *  @p state each slot's load (0 .. 100, kPcHubLoad*, kRiding), @p line the panel's foot */
enum { kRiding = 200 };

void Draw(const int state[kSlots], const char* line, unsigned int lineC, float in)
{
    const float w = PcUiWidth(), H = 1080.0f;
    const unsigned int now = PcUiNowMs();
    const bool narrow = w < 1600.0f;
    PcUiRect all = {0.0f, 0.0f, w, H};
    PcUiBox(all, 0xFF5A2E0Cu, 0xFF1E1404u, true, 0.0f, 0, 0.0f);
    PcUiRect glow = {-0.1f * w, 700.0f, 1.2f * w, 600.0f};
    PcUiShadow(glow, 0x30F5D678u, 300.0f, 220.0f);
    const PcUiRect safe = PcUiSafe();
    PcHubUiPlate(gC.next.known ? gC.next.title : "Conquer the Mountain", in);
    const float colW = narrow ? 760.0f : 1000.0f, gap = 16.0f, hw = (colW - gap) * 0.5f, ph = 0.5f * hw;
    const PcUiRect bg = {safe.x, 172.0f, colW, H - 128.0f - 172.0f};
    for (int i = 0; i < kSlots; i++) {
        const Rider& r = gC.rider[i];
        const float x = bg.x + i * (hw + gap), y = bg.y;
        const PcUiRect card = {x, y, hw, ph + 86.0f}, pic = {x, y, hw, ph}, edge = {x, y + ph, hw, 5.0f};
        // (a load not begun is no number: the moving light, not a bar that stands at 0%)
        const int st = state[i] >= 0 && state[i] <= 100 && gC.bar[i] < 1.0f ? (int)kPcHubLoadUnknown : state[i];
        const bool ready = st == kPcHubLoadReady || st == kRiding, autoRide = st == kPcHubLoadAuto;
        unsigned char c[3];
        PcTeamsColour(PcTeamOf(i), gC.local, c);
        const unsigned int team = 0xFF000000u | (unsigned int)c[2] << 16 | (unsigned int)c[1] << 8 | c[0];
        PcUiShadow(card, 0x60000000u, -16.0f, 12.0f);
        PcUiBox(card, 0xF060460Eu, 0xF5302005u, true, 0.0f, 0, 0.0f);
        PcHubUiPortrait(pic, r.character, !ready, ready ? 1.0f : 0.75f);
        PcUiBox(edge, team, team, false, 0.0f, 0, 0.0f);
        char em[16] = "";
        if (ready)
            snprintf(em, sizeof em, st == kRiding ? "RIDING" : "READY");
        else if (autoRide)
            snprintf(em, sizeof em, "AUTO");
        else if (st >= 0)
            snprintf(em, sizeof em, "%d%%", (int)(gC.bar[i] + 0.5f));
        const unsigned int ink = ready ? kPcUiLime : autoRide ? 0xFFFF8CB1u : kPcUiWhite;
        const float emW = PcUiTextWidth(30.0f, "READY") + 14.0f;    // (its room kept: the name's size stays)
        float ns = 34.0f;
        const float markW = PcHubUiMarkWidth(r.name, 30.0f);        // round ACGAME: what the rider wears
        while (ns > 18.0f && PcUiTextWidth(ns, r.name) > hw - 36.0f - emW - markW)
            ns -= 1.0f;
        const PcUiRect plate = {x, y + ph + 5.0f, hw, 81.0f};
        PcHubUiNameplate(r.name, plate, 1.0f);
        const float nw = PcUiText(x + 18.0f, y + ph + 13.0f + 0.55f * (34.0f - ns), ns, kPcUiWhite, r.name,
                                  kPcUiBold | kPcUiShadow);
        PcHubUiMark(r.name, x + 18.0f + nw, y + ph + 32.0f, 30.0f, 1.0f);
        PcUiText(x + hw - 18.0f, y + ph + 15.0f, 30.0f, ink, em, kPcUiAlignRight | kPcUiBold | kPcUiShadow);
        const PcUiRect track = {x + 18.0f, y + ph + 62.0f, hw - 36.0f, 10.0f};
        PcUiSlantBox(track, 0x29FFFFFFu, 0x29FFFFFFu, -0.25f);
        PcUiRect fill = track;
        if (st < 0) {                           // (nothing heard of the partner's load yet: a moving light)
            fill.x += (now % 1400u) / 1400.0f * 0.8f * track.w;
            fill.w = 0.2f * track.w;
            PcUiSlantBox(fill, 0x80FFF7EAu, 0x80FFF7EAu, -0.25f);
        } else {
            fill.w *= ready || autoRide ? 1.0f : gC.bar[i] / 100.0f;
            const unsigned int f = ready || autoRide ? ink : kPcUiInk;
            if (fill.w > 0.5f)
                PcUiSlantBox(fill, f, f, -0.25f);
        }
    }
    // the attributes: a row each, its name between the two riders' bars
    const float top = bg.y + ph + 86.0f + 14.0f, rowH = (bg.y + bg.h - top - 28.0f) / 7.0f;
    const PcUiRect tab = {bg.x, top, colW, bg.y + bg.h - top};
    PcUiPanel(tab, 1.0f);
    const float nameW = narrow ? 210.0f : 280.0f, bw = 0.5f * (colW - nameW) - 74.0f, mid = bg.x + 0.5f * colW;
    for (int k = 0; k < 7; k++) {
        const float cy = top + 14.0f + (k + 0.5f) * rowH;
        PcUiText(mid, cy - 14.0f, 24.0f, kPcUiSoft, kNames[k], kPcUiAlignCentre);
        for (int i = 0; i < kSlots; i++) {
            const Rider& r = gC.rider[i];
            const PcUiRect track = {i ? mid + 0.5f * nameW : mid - 0.5f * nameW - bw, cy - 9.0f, bw, 18.0f};
            PcUiBox(track, 0x24FFFFFFu, 0x24FFFFFFu, false, 0.0f, 0, 0.0f);
            if (!r.have)
                continue;
            int v = r.points[k] / kPoints;
            v = v < 0 ? 0 : v > kLevels ? kLevels : v;
            PcUiRect fill = track;
            fill.w = bw * v / kLevels;
            if (!i)
                fill.x = track.x + bw - fill.w;
            unsigned int duo[2];                // (the duo's blue, light at the bar's tip)
            PcDuoColours(i, gC.local, duo);
            if (v)
                PcUiBox(fill, duo[!i], duo[i], false, 0.0f, 0, 0.0f);
            char n[8];
            snprintf(n, sizeof n, "%d", v);
            PcUiText(i ? track.x + bw + 12.0f : track.x - 12.0f, cy - 15.0f, 25.0f, kPcUiWhite, n,
                     (i ? kPcUiAlignLeft : kPcUiAlignRight) | kPcUiBold);
        }
    }
    // the place: its picture, its name, the event; the foot
    const float px = bg.x + colW + (narrow ? 24.0f : 40.0f), pw = safe.x + safe.w - px, pc = px + 0.5f * pw;
    const PcUiRect p = {px, bg.y, pw, bg.h};
    PcUiPanel(p, 1.0f);
    float uv[4], y = p.y + 24.0f;
    const float art = pw - 48.0f < 420.0f ? pw - 48.0f : 420.0f;
    if (gC.next.known && gC.next.location >= 0) {
        if (PcHubUiCoursePicture(gC.next.location, 0, uv)) {
            const PcUiRect ar = {pc - 0.5f * art, y, art, art};
            PcUiImage(PcHubUiCardInner(ar), uv, kPcUiWhite, 0.0f, false);
            PcHubUiCard(ar, 1.0f);              // round ACGAME: your loading card
            y += art + 22.0f;
        } else {                                // (a station has no picture: its name where the eye looks for it)
            y += 0.5f * art - 40.0f;
        }
        const char* place = PcHubCtmPlaceName(gC.next.location);
        float s = 50.0f;
        while (s > 26.0f && PcUiTextWidth(s, place) > pw - 48.0f)
            s -= 1.0f;
        PcUiText(pc, y, s, kPcUiWhite, place, kPcUiAlignCentre | kPcUiBold | kPcUiShadow);
        if (gC.next.event)
            PcUiText(pc, y + 62.0f, 28.0f, 0xFFF2E6CFu, gC.next.title, kPcUiAlignCentre);
    }
    float fy = p.y + p.h - 64.0f;
    if (line[0]) {
        float s = 34.0f;
        while (s > 18.0f && PcUiTextWidth(s, line) > pw - 40.0f)
            s -= 1.0f;
        PcUiText(pc, fy + 0.5f * (34.0f - s), s, lineC, line, kPcUiAlignCentre | kPcUiBold | kPcUiShadow);
    }
    const char* stopped = PcHubCtmStoppedLine();        // (round CTMDROP1: why the last event was cut short)
    if (stopped) {
        const float h = PcUiTextHeight(pw - 48.0f, 24.0f, stopped);
        PcUiTextWrap(px + 24.0f, fy - 16.0f - h, pw - 48.0f, 24.0f, kPcUiAmber, stopped, 0);
    }
    const int frame = GrMan ? GrMan->getCurrentFrameCount() : 0;
    if (!gC.drawn++)
        gC.firstFrame = frame - 1;
    else if (gC.catchUp || gC.wasCatchUp)
        gC.firstFrame += frame - gC.lastFrame - 1;      // (the frames of ticks run again: counted, never shown)
    else if (frame - gC.lastFrame > 1)
        HostLog("hub", "co-op loading: %d pictures not its own at %.2f s (step %d)", frame - gC.lastFrame - 1,
                MsSince(gC.openNs) / 1000.0, gC.step);
    gC.lastFrame = frame;
    gC.wasCatchUp = gC.catchUp;
}

/** The local bar goes to @p goal (it never goes back), the partner's to @p other. */
void Bars(float goal, float other)
{
    float to[kSlots];
    to[gC.local] = goal, to[1 - gC.local] = other;
    for (int i = 0; i < kSlots; i++)
        if (to[i] > gC.bar[i])
            gC.bar[i] += (to[i] - gC.bar[i]) * 0.2f;
}

/** The screen before the next part's own load: on the way back, in the front end, at the pre-game screen. */
void DrawWaiting(void)
{
    const float pct = SSXApp ? SSXApp->LoadTimer.loadpercent : 0.0f;
    const float s = (float)(MsSince(gC.openNs) / 300.0);
    float goal = kPreEnd * (1.0f + s) / (2.0f + s);     // (never at 0, never still)
    if (gC.step == kLeave && gC.pageNs)         // (the front end's load: its load screen is up)
        goal = kPreEnd + (kFrontEnd - kPreEnd) * Clamp(pct / 100.0f);
    else if (gC.step == kPage) {                // (no count to show for a server's start: slower and slower)
        const float t = (float)(MsSince(gC.stepNs) / 4000.0), from = gC.base;
        goal = from + (kPageEnd - from) * t / (1.0f + t);
    }
    Bars(goal, 0.0f);
    int state[kSlots];
    state[gC.local] = (int)gC.bar[gC.local];
    state[1 - gC.local] = gC.partnerRides ? (int)kRiding : (int)kPcHubLoadUnknown;
    Draw(state, "", kPcUiWhite, 1.0f);
}

/** A pre-load screen's next module, a load screen (cFELoadScreen, cGameLoadScreen), starts without its fade in. */
void NoFadeIn(void)
{
    if (SSXApp->LoadingModule)
        static_cast<cFadeScreen*>(SSXApp->LoadingModule)->FadeTimer = 0.0f;
}

/** The screen whole over the front end: nothing of the page's own picture is drawn. */
bool Whole(void)
{
    return gC.step == kLeave || (gC.step == kPage && !gC.outNs && (!gC.pageNs || MsSince(gC.pageNs) >= kFadeMs));
}

} // namespace

int PcCoopLoadOn(void)
{
    return gC.step != kOff && !gC.outNs;
}

/**
 * loading_loop (cSSXAudio::StartLoadingLoop, @p fade -1; StopLoadingLoop, its fade in seconds, 0 at the sound's own
 * unload): the front end's load under this screen leaves the loop playing, and the next part's load takes it over.
 * @return 1 (handled: nothing started or stopped)
 */
extern "C" int PcHook_loading_loop(struct cSSXAudio* audio, float fade)
{
    const int handle = audio->mLoadingLoopHandle;
    const bool plays = handle >= 0 && !IsSoundOver(handle);
    if (fade < 0.0f) {
        const bool kept = gC.loop && plays;
        gC.loop = false;
        return kept;
    }
    if (gC.step != kLeave || !plays || fade == 0.0f)
        return 0;
    gC.loop = true;
    return 1;
}

// ---- the next part's load (pc/hub/hubload.cpp) -------------------------------------------------------------------

void PcCoopLoadGame(const PcCoopLoadNow& n)
{
    PcRaceDesc d;
    const bool desc = PcRaceGetDesc(&d) && d.ctm.on == 2;
    if (!gC.step) {
        Open(kGame, "the next part's load");
        HubSays(true);                         // (the hand-off came before the page's first word: the lodge's Continue)
        const PcHubCtm& s = PcHubGetCtm();
        gC.partnerRides = s.known && s.partner[0] && !s.partnerAway[0] && s.number && s.joins > 0;
    }
    if (gC.step != kGame) {
        GoTo(kGame);
        gC.base = gC.bar[gC.local];
        gC.outNs = 0;
        gC.quiet = false;                       // (the ride's own music from here)
    }
    gC.race = PcRaceNumber();
    gC.local = n.local == 1;
    if (desc) {
        SetNext(!d.fr.on, d.gameEvent >= 4 ? d.gameEvent : 0, d.location);
        for (int i = 0; i < kSlots; i++) {
            Rider& r = gC.rider[i];
            PcTeamsRiderName(i, r.name, sizeof r.name);
            PcHubCtmRider rec;
            // (back from the lodge the segment's record is the one from before it: the career's from the page stays)
            if (r.have && r.career[0] && gC.partnerRides && r.character == d.slot[i].character)
                continue;
            r.character = d.slot[i].character;
            if (PcHubCtmRiderOf(i, &rec)) {
                memcpy(r.points, rec.attributes, sizeof r.points);
                r.have = true;
                r.career[0] = 0;
            }
        }
        gLast.race = gC.race;
        gLast.desc = d;
        gLast.local = gC.local;
        memcpy(gLast.rider, gC.rider, sizeof gLast.rider);
    }
    const int mate = 1 - gC.local, there = n.state[mate];
    const float span = 100.0f - gC.base;
    const bool heard = there >= 0 && there <= 100;
    if (heard && gC.bar[mate] < gC.base)
        gC.bar[mate] = gC.base;                 // (its game is at this load too: the steps before it are done)
    Bars(gC.base + span * n.percent / 100.0f, heard ? gC.base + span * there / 100.0f : 0.0f);
    int state[kSlots];
    state[gC.local] = n.percent >= 100 && n.catchUp == -2 ? (int)kPcHubLoadReady : n.percent;
    state[mate] = gC.partnerRides ? (int)kRiding : there;
    char line[64] = "";
    unsigned int c = kPcUiWhite;
    gC.catchUp = n.catchUp > -2;
    const int left = n.deadlineMs >= 0 ? (n.deadlineMs + 999) / 1000 : -1;
    if (n.catchUp > -2) {
        if (n.catchUp >= 0)
            snprintf(line, sizeof line, "Catching up  %d%%", n.catchUp);
        else
            snprintf(line, sizeof line, "Catching up");
    } else if (n.percent < 100) {
        if (left >= 0)
            snprintf(line, sizeof line, "AUTO in %d:%02d", left / 60, left % 60), c = kPcUiAmber;
    } else if (!n.syncing && there != kPcHubLoadReady && there != kPcHubLoadAuto && !gC.partnerRides) {
        const int len = snprintf(line, sizeof line, "Waiting for %s", gC.rider[mate].name);
        if (left >= 0)
            snprintf(line + len, sizeof line - len, "  %d:%02d", left / 60, left % 60);
        c = kPcUiAmber;
    }
    const float t = (float)(MsSince(gC.openNs) / kFadeMs);
    Draw(state, line, c, gC.stepMs[kLeave] || gC.stepMs[kPage] ? 1.0f : Clamp(t));
}

void PcCoopLoadDone(void)
{
    gC.quiet = false;
    Close("the ride");
}

// ---- the way back (pc/hub/hubreturn.cpp) -------------------------------------------------------------------------

int PcCoopLoadLeaving(void)
{
    const int race = PcRaceNumber();
    if (race == gLeft)
        return gLeftOurs && gC.step == kLeave;
    if (!PcHubRaceReturning())
        return 0;                               // (no way back: a race's own load)
    gLeft = race;
    gLeftOurs = false;
    Close("another part ended");
    if (PcClassic() || !PcHubNewUi() || race <= 0 || gLast.race != race || PcHubWatchReturning())
        return 0;
    PcHubListen();
    const PcHubCtm& s = PcHubGetCtm();
    if (s.known && (!s.partner[0] || s.partnerAway[0]))
        return 0;                               // (the partner is gone: what comes next is this player's alone)
    PcRaceResultRow rows[kPcRaceSlots];
    PcRaceDesc d;
    int over = 0, local = -1, event = 0, location = -1, how = kPcCtmNextNone;
    if (gLast.desc.fr.on) {
        how = PcCtmWorldNext(gLast.local, &location, &event);
    } else if (PcRaceLastResults(rows, kPcRaceSlots, &over, &local, &d) > 0 && over == race && !PcCtmEventCut()) {
        // an event's end: the mountain at its course (a peak run's leaves the riders elsewhere: the hub says where),
        // or a peak run missed again
        const bool again = PcCtmRunMissed() != 0;
        how = again ? kPcCtmNextEvent : kPcCtmNextWorld;
        event = again ? gLast.desc.gameEvent : 0;
        location = again || gLast.desc.gameEvent < 6 ? gLast.desc.location : -1;
    }
    if (how == kPcCtmNextNone)
        return 0;                               // (a Quit, a drop, a lost server: the page says what is next)
    Open(kLeave, "a part's end");
    gLeftOurs = true;
    gC.race = race;
    gC.local = gLast.local;
    memcpy(gC.rider, gLast.rider, sizeof gC.rider);
    if (how == kPcCtmNextLodge) {
        gC.next.known = true;
        gC.next.location = location;
        snprintf(gC.next.title, sizeof gC.next.title, "Lodge");
    } else {
        SetNext(how == kPcCtmNextEvent, event, location);
    }
    return 1;
}

int PcCoopLoadFrame(bool frontEnd)
{
    if (gC.step != kLeave || !PcUiAssetsLoad())
        return 0;
    if (!frontEnd) {
        SSXApp->LoadIndicator->alpha = 0.0f;    // (its fade: nothing to wait for)
        NoFadeIn();
    }
    if (frontEnd && !gC.pageNs)
        gC.pageNs = PlatNetNowNs();             // (the front end's load begins: DrawWaiting's count)
    PcHubListen();
    HubSays(false);
    PcUiBegin();
    const PcUiMarkPos mark = PcUiMark();
    DrawWaiting();
    PcUiFadeSince(mark, Clamp((float)(MsSince(gC.openNs) / kFadeMs)));
    PcHubAchNewsDraw(false);        // round ACGAME: what was earned
    PcUiEnd();
    return 1;
}

// ---- the front end (pc/hub/hubctm.cpp's page) --------------------------------------------------------------------

void PcCoopLoadPage(bool loading)
{
    if (!loading)
        gGaveUp = false;
    if (gC.step == kGame || (gC.outNs && MsSince(gC.outNs) >= kFadeMs))
        Close("the career page");
    if (!gC.step || gC.outNs) {
        if (!loading || gGaveUp || gC.outNs || PcClassic())
            return;
        Open(kPage, "the career page waits for the next part");
        gC.pageNs = gC.openNs;
    } else if (gC.step == kLeave) {
        GoTo(kPage);
        gC.base = gC.bar[gC.local];
        gC.pageNs = 0;
        gC.quiet = true;
    }
    if (gC.step != kPage)
        return;
    if (loading && !PcHubCtmHandingOff() && MsSince(gC.stepNs) > kPageMs) {
        gGaveUp = true;
        loading = false;
    }
    if (loading) {
        HubSays(true);
        return;
    }
    gC.outNs = PlatNetNowNs();
    LoopOver();
    if (gC.quiet)
        PcFeMenuMusic("the career page");
    gC.quiet = false;
}

void PcCoopLoadOver(void)
{
    if (gC.step != kPage)
        return;
    const float a = gC.outNs ? 1.0f - (float)(MsSince(gC.outNs) / kFadeMs)
                             : gC.pageNs ? (float)(MsSince(gC.pageNs) / kFadeMs) : 1.0f;
    if (a <= 0.0f) {
        if (gC.outNs)
            Close("the career page");
        return;
    }
    const PcUiMarkPos mark = PcUiMark();
    DrawWaiting();
    PcUiFadeSince(mark, Clamp(a));
}

/** fe_render (cRealFE::render, before its fade): the screen whole in place of the front end's picture. */
extern "C" int PcHook_fe_render(struct cRealFE* fe)
{
    if (!gC.step || gC.step == kGame || !Whole() || !PcUiAssetsLoad()) {
        if (PcHubLodgeShared())
            PcLodgePanelFrame();                // round COLODGE: the partner beside the shop's menus
        return 0;
    }
    if (gC.step == kLeave && !gC.feNs)
        gC.feNs = PlatNetNowNs();
    if (gC.step == kLeave && MsSince(gC.feNs) > kNoPageMs) {
        Close("the front end came back without the career page");
        return 0;
    }
    if (fe)     // no fade from black, and none to it: the next module takes over at once (cFadeScreen::loseFocus)
        fe->FadeTimer = SSXApp && SSXApp->LoadingModule ? 0.2f : 0.0f;
    PcUiBegin();
    DrawWaiting();
    PcUiEnd();
    GrMan->DrawFrame();
    cAudioInterface::bxAudio()->Update(0.02f, false);       // (as the front end's own frame ends)
    return 1;
}

/** game_preload_2d (cPreGameLoadScreen::render): the screen instead of the load indicator on black. */
extern "C" int PcHook_game_preload_2d(struct cPreGameLoadScreen* screen)
{
    (void)screen;
    if (gC.step != kPage || gC.outNs || !PcUiAssetsLoad())
        return 0;
    SSXApp->LoadIndicator->alpha = 0.0f;        // (its fade: nothing to wait for)
    NoFadeIn();
    PcUiBegin();
    DrawWaiting();
    PcUiEnd();
    return 1;
}
