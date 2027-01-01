// pc/hub/hubload.cpp: the loading screen of an online race on pc/ui (round UX4; docs/online/UX1.md section 8.1,
// UX1C). Host build only.
//
// An online race (a descriptor race with a local rider: pc/net/race.h, from the hub's hand-off or ssx3_online.bat)
// keeps the game's own load module, cGameLoadScreen: its gainFocus starts the load, it drives the load timer, the
// loading music and the fade into the race. Only its 2D is replaced (UX1.md 8.3: the two-player 103MPStat screen
// cannot show six riders):
//   - hook game_load_pictures (loadTexture): its CharaPics / coursePics are not uploaded; pc/ui's warm-up starts;
//   - hook game_load_2d (render, when the fade does not cover the screen): nonzero skips cUIEngine::render2D and pc/ui
//     draws this screen in the same frame, at the fade's opacity.
// What it shows (the prototype's Loading, version 3):
//   - the riders down the left in start order, one landscape card each: the start number (orange for you, whose card
//     has an orange edge), the player's colour (pc/net/colours) along its left edge, the rider's 2:1 portrait (grey
//     while loading, colour with one shine when ready), the level slot, the name and a badge (YOU, AI, AUTO), the
//     rider, the pick and the ping (when known), and the card's own load bar with its percentage or READY;
//   - the event on the right: the course picture (COURSPIC's), the track, the mode, the riders (with the AI count) and
//     the server; the local load as the game counts it ("41% Loading...", cAppMan::LoadTimer), then READY and who
//     everyone waits for; one bar segment per rider (yours outlined) and "N of 6 ready"; a tip.
// The other riders' progress comes through the race server (round H3, protocol 5: UX1.md 8.4's kNetMsgLoading /
// kNetMsgLoadState): each frame sends this client's percentage (PcNetLoadProgress) and feeds the server's last word on
// every slot and the AUTO deadline (PcNetLoadState) to PcHubLoadSetSlot / PcHubLoadSetDeadline. No simulation effect:
// nothing here reaches the race.
// Round OL3 (HUB.md section 30): a loaded client stays here (hook game_load_hold, the screen's loseFocus) until the
// race server's go, which comes when every rider is loaded or at the load deadline (the late ones AUTO), so every
// rider's intro starts together and the race starts with little wait at the gates. READY on a card means loaded; the
// panel says who everyone waits for, the slowest named.
// Round RJ (fork issue #17; SESSION.md section 36): a late join (a rejoin, a start that came while loading) leaves
// this screen for a race far behind the server's: its catch-up runs behind it (pc/net PcNetCoverCatchUp: SYNCING,
// "Catching up  -  N%", the screen whole over each picture), and once the race runs at the server's present
// the screen dissolves as at a race's start (READY, "Caught up  -  in the race"). The plate names no heat then.
// Round K13b (online Conquer the Mountain): a career segment's panel names the place from the game's location table
// (the stations too) with its own course picture, or no picture box when the place has none (the stations: the game's
// own load screen shows location 0's there); a world segment has no intro, so its HUD is not drawn under the
// crossfade (PcHubLoadGameFrame / PcHubLoadRenderTop: the UI pass off for those frames, as pc/net/dropin.cpp's held
// frames); co-op segments leave out the solo tips that do not hold for two (the pause, the medal).
// Round COOPLOAD: a co-op career part's picture is pc/hub/coopload.cpp's (up since the last part's end); the hold, the
// loads and the crossfade are this file's as before.
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include <stdio.h>
#include <string.h>

#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/loadscreens.h"
#include "main/ssxapp.h"

#include "coopload.h"
#include "hubach.h"
#include "hub.h"
#include "hubpage.h"
#include "hubui.h"
#include "../classic.h"
#include "../net/format.h"
#include "../net/marathon.h"
#include "../net/nethub.h"
#include "../net/race.h"
#include "../net/replayview.h"
#include "../net/track.h"

#include "../../host/gfx/nullgraphicsman.h"

extern "C" unsigned long long PlatNetNowNs(void);  // host/plat/udp.h: the monotonic wall clock
extern "C" int PcPreRaceFastForward(void);         // pc/net/prerace.cpp: a skipped pre-race's fast-forward
#include "../../host/plat/hostlog.h"

extern tBELocationDB cBELibrary_locationDB[];
extern "C" int cRenderToggles_m_DisableHUD;     // the debug menu's HUD toggle: cGame::render's UI pass


namespace {

/** The go's reasons (pc/net/protocol.h kNetGo*: PcNetLoadGo). */
enum { kGoAll = 0, kGoDeadline = 1, kGoCap = 2, kGoStall = 3 };
/**
 * Round OL4: a rider's load still this long reads "no progress" (pc/net/session.h kNetLoadQuietMs: the race server's
 * countdown is then the stall's).
 */
const unsigned int kStillMs = 15000;

/** Tips for the panel's foot (one a race), per event (round LS: a trick event's tips are not a race's). */
const char* const kRaceTips[] = {
    "Online, every rider's stats are maxed: the line you pick is what counts.",
    "Lose the connection mid-race and AUTO rides for you until you are back.",
    "Boost is earned by tricks: a clean landing fills more of the bar.",
};
const char* const kTrickTips[] = {
    "Online, every rider's stats are maxed: your tricks and your line are what count.",
    "A trick scores only when you land it: a wipeout loses the points still in the air.",
    "Lose the connection mid-run and AUTO rides for you: your score holds until you are back.",
};
const char* const kJamTips[] = {
    "Jam: everyone rides the course at once, as ghosts. The best score wins.",
    "A trick scores only when you land it: a wipeout loses the points still in the air.",
    "Lose the connection mid-run and AUTO rides for you: your score holds until you are back.",
};
const char* const kShowoffTips[] = {
    "Showoff: one on one, side by side. The higher score wins.",
    "A trick scores only when you land it: a wipeout loses the points still in the air.",
    "Lose the connection mid-run and AUTO rides for you: your score holds until you are back.",
};
/**
 * Round K5: an online Conquer the Mountain segment's (CTM3_DESIGN.md 9: a hint line). Round K13b: no line on where the
 * career is saved (the user's concise UI text), and a co-op segment's lists without the solo-only lines (one pause
 * runs on in co-op, the medal is the duo's).
 */
const char* const kCtmTips[] = {
    "Pause freezes the mountain. Transport takes you to any peak you have unlocked.",
    "Medals, flakes and Big Challenges pay cash for attributes and gear.",
};
const char* const kCtmEventTips[] = {
    "Three heats: your place in the final decides the medal.",
    "Your career's attributes ride with you: earn and buy more to go faster.",
};
const char* const kCtmCoopTips[] = {
    "Medals, flakes and Big Challenges pay cash for attributes and gear.",
};
const char* const kCtmCoopEventTips[] = {
    "Your career's attributes ride with you: earn and buy more to go faster.",
};

const char* const kFreeRideTips[] = {
    "Free Ride: no clock to beat and no score. Ride the mountain together.",
    "Lose the connection and AUTO rides for you until you are back.",
    "Online, every rider's stats are maxed: go where you like.",
};

struct LoadOverlay {
    int race;                   ///< PcRaceNumber() of the race shown (0: none yet)
    PcRaceDesc desc;
    int local;
    int you;                    ///< the slot marked YOU: the local one, a replay's your own (-1: you did not ride)
    unsigned int openMs;        ///< PcUiNowMs at its first frame
    int state[kPcRaceSlots];    ///< PcHubLoadSetSlot's (kPcHubLoadUnknown until then)
    int ping[kPcRaceSlots];
    int deadlineMs;
    unsigned int readyMs[kPcRaceSlots];     ///< when the card turned ready (its shine), 0: not yet
    bool logged;
    bool heatInMode;            ///< round LS: the plate had no room for the heat: the panel's mode line gives it
    bool fed;                   ///< the race server's load states have come (round H3)
    bool localAuto;             ///< round OL3: the server's word on this client: AUTO (not loaded at the go)
    int movePct[kPcRaceSlots];  ///< round OL4: each slot's percent as last heard, and when it last changed
    unsigned int moveMs[kPcRaceSlots];
    unsigned long long feedNs;  ///< round OL4: the wall clock at the first NetFeed (the load's timeline, the log)
    float step;                 ///< round OL4: the game's load bar's step logged last (LoadTimer.target)
    bool doneSaid;              ///< round OL4: the load's time is logged
    bool syncing;               ///< round LS: the go came and its time is ahead: SYNCING (PcNetLoadSyncing)
    int syncLeftMs, syncSpanMs;
    unsigned int syncMs;        ///< round LS: PcUiNowMs at SYNCING's first frame (its sweep), 0: not yet
    int cross;                  ///< round LS: the crossfade into the race: 1 the screen left without its fade to
                                ///< black, 2 the game's first frame drawn (crossNs), 3 done
    unsigned long long crossNs; ///< round LS: the wall clock at the game's first drawn frame
    bool crossTrans;            ///< round LS: the intro's opening fade-in (cTransitionMan) not drawn yet
    int cover;                  ///< round RJ: a late join's catch-up behind the screen: 1 under way, 2 over
    int coverPct;               ///< its progress (PcNetCatchUpCover: 0 .. 99, -1 not known yet)
    bool lateJoin;              ///< round RJ: the race was under way at the load (PcNetLateJoin): no "Heat 1 of N"
    unsigned int coverUiMs;     ///< round RJ: PcUiNowMs at the cover's start
    unsigned int skewMs;        ///< round RJ: the ms the screen's clock gains on PcUiNowMs (a drawn frame's count:
                                ///< the cover draws a picture every 33 ms, and SYNCING's sweep keeps the wall's pace)
    bool hudOff;                ///< round K13b: cRenderToggles_m_DisableHUD set here for this frame's render
} gLoad;

/** Round LS: the crossfade's timing: the screen stays whole over the world's first frames, then dissolves. */
const double kCrossHoldMs = 250.0, kCrossFadeMs = 700.0;

/**
 * Round LS: the descriptor's event as the hub names it (pc/hub/hubrules.cpp PcHubEventName: the game mode 0 Race .. 3
 * Super Pipe; a free ride's descriptor is Free Ride; round EV: mode 6, the game's Rival Points, the backcountry Jam).
 */
int Event(const PcRaceDesc& d)
{
    if (d.fr.on)
        return kPcHubEventFreeRide;
    if (d.gameMode == 5)                    // round MR: a Marathon run's time run (events 6-8)
        return kPcHubEventMarathonRace;
    if (d.gameMode == 6 && d.gameEvent >= 9)    // ... its points run (9-11)
        return kPcHubEventMarathonJam;
    if (d.gameMode == 6)
        return kPcHubEventBackcountryJam;
    return d.gameMode >= kPcHubEventRace && d.gameMode <= kPcHubEventSuperPipe ? d.gameMode : kPcHubEventRace;
}

/**
 * Round LS: the event's label as the lobby gives it (the descriptor's format values are the hub's: Showoff 1, Jam 2;
 * round MF, fork issue #104: with its course type, "Race", "Backcountry  -  Race", "Big Air  -  Showoff", "Free
 * Ride": PcHubEventLabel), and with @p heat a match's heat ("Big Air  -  Jam  -  Heat 1 of 2": the loading screen is
 * a match's first heat; later heats have the between-heats card).
 */
void EventLabel(const PcRaceDesc& d, bool heat, char* buf, int size)
{
    if (d.ctm.on && d.fr.on) {
        snprintf(buf, size, "Free Roam");   // round K5: an online career's world segment
        return;
    }
    if (d.ctm.on) {                         // round K15: a career's event by its own name ("Rival Race")
        const int n = snprintf(buf, size, "%s", PcHubCtmEventName(d.location, d.gameEvent >= 4 ? d.gameEvent : 0));
        if (heat && !gLoad.lateJoin && (d.gameEvent < 4) && n > 0 && n < size)
            snprintf(buf + n, size - n, "  -  Heat 1 of 3");
        return;
    }
    int e = Event(d);
    int n = (int)strlen(PcHubEventLabel(e, d.format, PcNetBackcountry(&d), buf, size));
    if (heat && d.match.heats > 1 && !gLoad.lateJoin && n > 0 && n < size)
        snprintf(buf + n, size - n, "  -  Heat 1 of %d", d.match.heats);
}

/** A tip list's length. */
#define TIPS(list) (*out = (list), (int)(sizeof(list) / sizeof((list)[0])))

/** Round LS: the panel's tips for the event. @return their count, @p out the list */
int Tips(const PcRaceDesc& d, const char* const** out)
{
    int e = Event(d);
    if (d.ctm.on == 2)                                  // round K13b: co-op
        return d.fr.on ? TIPS(kCtmCoopTips) : TIPS(kCtmCoopEventTips);
    if (d.ctm.on)
        return d.fr.on ? TIPS(kCtmTips) : TIPS(kCtmEventTips);     // round K5
    if (e == kPcHubEventFreeRide)
        return TIPS(kFreeRideTips);
    if (!PcHubEventTrick(e))
        return TIPS(kRaceTips);
    return d.format == kPcHubFormatJam ? TIPS(kJamTips) : d.format == kPcHubFormatShowoff ? TIPS(kShowoffTips)
           : TIPS(kTrickTips);
}

#undef TIPS

bool On()
{
    if (PcClassic() || !PcHubNewUi() || !PcRaceActive() || PcRaceLocalSlot() < 0)
        return false;
    return true;
}

/** Starts the screen's state for the running race (once a race). */
void Open()
{
    int n = PcRaceNumber();
    if (gLoad.race == n && n)
        return;
    if (gLoad.hudOff)
        cRenderToggles_m_DisableHUD = 0;    // (round K13b: a race left between the frame's update and its render)
    memset(&gLoad, 0, sizeof gLoad);
    gLoad.race = n;
    PcRaceGetDesc(&gLoad.desc);
    gLoad.local = PcHubSpectating() ? -1 : PcRaceLocalSlot();  // (round SV2: a lobby spectator loads no rider's slot)
    gLoad.you = PcNetHubReplaying() ? PcHubWatchYouSlot() : gLoad.local;   // (round RW: the view's slot isn't you)
    gLoad.deadlineMs = -1;
    gLoad.lateJoin = PcNetLateJoin() != 0;  // round RJ (a rejoin's is known at its load; a late start's may come later)
    gLoad.coverPct = -1;
    for (int i = 0; i < kPcRaceSlots; i++) {
        gLoad.state[i] = i < gLoad.desc.humans ? kPcHubLoadUnknown : kPcHubLoadEmpty;
        gLoad.ping[i] = -1;
    }
}

/** Slot @p i's load: 0 .. 100, kPcHubLoad*; the local slot's from the game's load timer. */
int SlotState(int i, int localPercent)
{
    if (i == gLoad.local || PcNetHubReplaying())   // (round RP3: a replay's riders all load on this PC)
        return localPercent >= 100 ? kPcHubLoadReady : localPercent;
    return gLoad.state[i];
}

/** The player name of slot @p i ("Player n" when the descriptor has none). */
void SlotName(int i, char* buf, int size)
{
    if (i >= gLoad.desc.humans) {
        snprintf(buf, size, "AI rider");
        return;
    }
    if (!PcRaceSlotName(i, buf, size) || !buf[0])
        snprintf(buf, size, "Player %d", i + 1);
}

/** One rider's card. */
void Card(int i, const PcUiRect& r, float in, int localPercent, unsigned int now)
{
    const float ch = r.h, s = ch / 160.0f < 0.86f ? 0.86f : ch / 160.0f > 1.0f ? 1.0f : ch / 160.0f;
    bool ai = i >= gLoad.desc.humans, you = i == gLoad.you;
    int st = SlotState(i, localPercent);
    bool ready = ai || st == kPcHubLoadReady, autoRide = st == kPcHubLoadAuto;
    float a = in * (ai ? 0.88f : 1.0f);
    if (ready && !gLoad.readyMs[i])
        gLoad.readyMs[i] = now;
    PcUiShadow(r, PcUiAlpha(0x60000000u, a), -16.0f, 12.0f);
    PcUiBox(r, PcUiAlpha(0xF060460Eu, a), PcUiAlpha(0xF5302005u, a), false, -16.0f, 0, 0.0f);
    unsigned int edge = you ? kPcUiOrange : autoRide ? 0xFFFF8CB1u : 0x4DF5D678u;
    PcUiBox(r, 0, 0, false, -16.0f, PcUiAlpha(edge, a), you || autoRide ? 3.0f : 2.0f);
    char name[24];
    SlotName(i, name, sizeof name);
    const PcUiRect plate = {r.x + 60.0f + 2.0f * ch, r.y, r.w - 60.0f - 2.0f * ch, ch};
    if (!ai)
        PcHubUiNameplate(name, plate, a);       // round ACGAME: what the rider wears (the mark after the name)
    // the start number, the player's colour along the edge
    PcUiRect strip = {r.x, r.y, 60.0f, ch};
    if (you)
        PcUiBox(strip, PcUiAlpha(0xFF3886FFu, a), PcUiAlpha(0xFF0F53E9u, a), true, 0.0f, 0, 0.0f);
    else
        PcUiBox(strip, PcUiAlpha(0x12FFFFFFu, a), PcUiAlpha(0x12FFFFFFu, a), true, 0.0f, 0, 0.0f);
    PcUiRect bar = {r.x, r.y + 10.0f, 6.0f, ch - 20.0f};
    PcUiBox(bar, PcHubUiSlotColour(i, a), PcHubUiSlotColour(i, a), false, 0.0f, 0, 0.0f);
    char num[8];
    snprintf(num, sizeof num, "%d", i + 1);
    float ns = 44.0f * s;
    unsigned int numInk = you ? PcUiAlpha(kPcUiWhite, a) : PcHubUiSlotColour(i, a);
    PcUiText(r.x + 33.0f, r.y + 0.5f * ch - 0.5f * ns - 4.0f, ns, numInk,
             num, kPcUiAlignCentre | kPcUiBold | kPcUiShadow);
    // the portrait: grey while loading, colour with one shine when ready
    PcUiRect pic = {r.x + 60.0f, r.y, 2.0f * ch, ch};
    int character = ai ? -1 : gLoad.desc.slot[i].character;
    float colour = 1.0f;
    if (!ready)
        colour = 0.0f;
    else if (!ai && now - gLoad.readyMs[i] < 500u)
        colour = (now - gLoad.readyMs[i]) / 500.0f;
    if (colour < 1.0f)
        PcHubUiPortrait(pic, character, true, a * (autoRide ? 0.8f : 0.72f));
    if (colour > 0.0f)
        PcHubUiPortrait(pic, character, false, a * colour);
    if (ready && !ai && now - gLoad.readyMs[i] < 600u) {
        float t = (now - gLoad.readyMs[i]) / 600.0f;
        PcUiRect shine = {pic.x + (t * 1.6f - 0.3f) * pic.w, pic.y, 0.22f * pic.w, pic.h};
        PcUiSlantBox(shine, PcUiAlpha(0x00FFFFFFu, a), PcUiAlpha(0xA0FFFFFFu, a * (1.0f - t)), -0.4f);
    }
    // the player's info
    float x = pic.x + pic.w + 20.0f, right = r.x + r.w - 24.0f, y = r.y + 0.5f * ch;
    float nameS = 28.0f * s, subS = 20.0f, emS = 30.0f * s;
    float top = y - 0.5f * (nameS * 1.15f + subS * 1.3f + 14.0f + emS);
    PcHubUiRiderLevel(x + 15.0f, top + 0.5f * nameS * 1.15f, 15.0f * s, 0, ai ? "" : name, a);
    float nx = x + 42.0f * s;
    float nw = PcUiText(nx, top, nameS, ai ? PcUiAlpha(kPcUiSoft, a) : PcUiAlpha(kPcUiWhite, a), name, kPcUiBold);
    nw += ai ? 0.0f : PcHubUiMark(name, nx + nw, top + 0.57f * nameS, nameS, a);
    float bx = nx + nw + 12.0f, by = top + 0.5f * nameS * 1.1f;
    if (you)
        PcHubUiBadge(bx, by, "YOU", kPcUiWhite, 0xFF0C41C2u, a);
    else if (ai)
        PcHubUiBadge(bx, by, "AI", 0xFFF2E6CFu, 0xFF50350Bu, a);
    else if (autoRide)
        PcHubUiBadge(bx, by, "AUTO", 0xFFFF8CB1u, 0xFF330F1Au, a);
    char sub[64];
    // round H7 (HUB.md 22.7): the rider's name alone, no pick number (an AI rider's once the race named it, else "AI")
    int named = ai ? gLoad.desc.slot[i].character : character;
    int n = snprintf(sub, sizeof sub, "%s", named >= 0 ? PcHubCharacterName(named) : "AI");
    if (!ai && gLoad.ping[i] >= 0)
        snprintf(sub + n, sizeof sub - n, "  -  %d ms", gLoad.ping[i]);
    PcUiText(x, top + nameS * 1.15f, subS, PcUiAlpha(autoRide ? 0xFFA3E0FFu : kPcUiMuted, a), sub, 0);
    // the card's load bar and its number
    float barY = top + nameS * 1.15f + subS * 1.3f + 14.0f;
    float emW = 120.0f * s;
    PcUiRect track = {x, barY + 0.5f * emS - 5.0f, right - emW - 14.0f - x, 10.0f};
    PcUiSlantBox(track, PcUiAlpha(0x29FFFFFFu, a), PcUiAlpha(0x29FFFFFFu, a), -0.25f);
    char em[16];
    unsigned int fill = kPcUiInk, emC = kPcUiWhite;
    float q = 0.0f;
    if (ready) {
        q = 1.0f, fill = kPcUiLime, emC = kPcUiLime;
        snprintf(em, sizeof em, "READY");
    } else if (autoRide) {
        q = 1.0f, fill = 0xFFFF8CB1u, emC = 0xFFFF8CB1u;
        snprintf(em, sizeof em, "AUTO");
    } else if (st >= 0 && st <= 100) {
        q = st / 100.0f;
        snprintf(em, sizeof em, "%d%%", st);
    } else {                                        // nothing heard: a moving segment
        snprintf(em, sizeof em, "loading");
        emS *= 0.75f;
        float t = (float)((now - gLoad.openMs) % 1400u) / 1400.0f;
        PcUiRect seg = {track.x + t * (track.w * 0.8f), track.y, track.w * 0.2f, track.h};
        PcUiSlantBox(seg, PcUiAlpha(0x80FFF7EAu, a), PcUiAlpha(0x80FFF7EAu, a), -0.25f);
    }
    if (q > 0.0f) {
        PcUiRect f = {track.x, track.y, track.w * q, track.h};
        PcUiSlantBox(f, PcUiAlpha(fill, a), PcUiAlpha(fill, a), -0.25f);
    }
    PcUiText(right, barY + (st == kPcHubLoadUnknown && !ready ? 6.0f : 0.0f), emS, PcUiAlpha(emC, a), em,
             kPcUiAlignRight | kPcUiBold | kPcUiShadow);
    if (gLoad.syncing && ready && !autoRide) {
        // round LS: SYNCING: a light sweeps along each ready card in start order, again every 1.2 s
        unsigned int at = now - gLoad.syncMs, lag = 90u * (unsigned int)i;
        if (at >= lag) {
            float t = (float)((at - lag) % 1200u) / 700.0f;
            if (t < 1.0f) {
                PcUiRect sw = {r.x + 60.0f + t * (r.w - 60.0f) - 0.12f * r.w, r.y, 0.12f * r.w, ch};
                PcUiSlantBox(sw, PcUiAlpha(0x00FFFFFFu, a), PcUiAlpha(0x30FFFFFFu, a * (1.0f - t)), -0.4f);
                PcUiRect line = {track.x, track.y, track.w * t, track.h};
                PcUiSlantBox(line, PcUiAlpha(0x00FFFFFFu, a), PcUiAlpha(0x90FFFFFFu, a * (1.0f - t)), -0.25f);
            }
        }
    }
}

/** The event panel on the right. */
void Panel(const PcUiRect& p, float in, int localPercent, unsigned int now)
{
    const bool narrow = p.w < 600.0f;
    const float pad = narrow ? 20.0f : 24.0f;
    PcUiPanel(p, in);
    const PcRaceDesc& d = gLoad.desc;
    float x = p.x + pad, y = p.y + pad, art = narrow ? 196.0f : 292.0f;
    float uv[4];
    PcUiRect ar = {x, y, art, art};
    const bool ctm = d.ctm.on != 0;     // round K13b: a career segment: its place, never the lobby's last match
    const bool pic = PcHubUiCoursePicture(d.location, d.track.on ? d.track.engine : 0, uv) != 0;  // (LU: a pack's)
    if (pic) {
        PcUiShadow(ar, PcUiAlpha(0x70000000u, in), 0.0f, 10.0f);
        PcUiImage(PcHubUiCardInner(ar), uv, PcUiAlpha(kPcUiWhite, in), 0.0f, false);
        PcHubUiCard(ar, in);                    // round ACGAME: your loading card
    } else if (!ctm) {
        PcUiBox(ar, PcUiAlpha(0xFFB0805Au, in), PcUiAlpha(0xFF50301Au, in), true, 0.0f, PcUiAlpha(0xFFFEFBF4u, in),
                3.0f);
    }
    const bool box = pic || !ctm;       // round K13b: a career place with no picture: the text takes its room
    const PcHubMatch& m = PcHubGetMatch();
    bool hub = m.known && PcHubEnabled() && !PcReplayViewOn() && !ctm;  // (round RW: a replay's course, not the match)
    const char* track = ctm ? PcHubCtmPlaceName(d.location) : hub && m.track.title[0] ? m.track.title
                        : PcHubLoadTrackName(d);
    float tx = box ? x + art + (narrow ? 16.0f : 24.0f) : x, tw = p.x + p.w - pad - tx, ty = y + 4.0f;
    const char* pack = (hub ? m.track.pack >= 0 : d.track.on != 0) ? "Track Packs" : "SSX 3";
    float cw = PcUiTextWidth(17.0f, pack) + 20.0f;
    PcUiRect chip = {tx, ty, cw, 28.0f};
    PcUiBox(chip, PcUiAlpha(0xD11E1404u, in), PcUiAlpha(0xD11E1404u, in), false, 0.0f, 0, 0.0f);
    PcUiText(tx + 10.0f, ty + 4.0f, 17.0f, PcUiAlpha(kPcUiInk, in), pack, kPcUiBold);
    ty += 40.0f;
    const float ts = PcHubUiFitWord(track, narrow ? 34.0f : 40.0f, tw);
    ty += PcUiTextWrap(tx, ty, tw, ts, PcUiAlpha(kPcUiWhite, in), track, 0) + 4.0f;
    char mode[64];
    EventLabel(d, gLoad.heatInMode, mode, sizeof mode);    // round LS: the event's, not always "Race"
    if (d.statsMax) {
        size_t ml = strlen(mode);
        snprintf(mode + ml, sizeof mode - ml, "  -  stats maxed");
    }
    ty += PcUiTextWrap(tx, ty, tw, narrow ? 20.0f : 23.0f, PcUiAlpha(0xFFF2E6CFu, in), mode, 0);
    // the facts: riders, the server (round K13b: under the text when there is no picture)
    float fy = box ? y + art + 16.0f : ty + 24.0f, fw = (p.w - 2.0f * pad - 8.0f) * 0.5f;
    char v[64];
    int aiCount = d.riders - d.humans;
    PcUiRect f1 = {x, fy, fw, 62.0f}, f2 = {x + fw + 8.0f, fy, fw, 62.0f};
    PcUiBox(f1, PcUiAlpha(0x0FFFFFFFu, in), PcUiAlpha(0x0FFFFFFFu, in), false, 0.0f, 0, 0.0f);
    PcUiBox(f2, PcUiAlpha(0x0FFFFFFFu, in), PcUiAlpha(0x0FFFFFFFu, in), false, 0.0f, 0, 0.0f);
    PcUiText(f1.x + 14.0f, fy + 6.0f, 15.0f, PcUiAlpha(kPcUiSmall, in), "RIDERS", kPcUiBold);
    snprintf(v, sizeof v, aiCount > 0 ? "%d  -  %d AI" : "%d", d.riders, aiCount);
    PcUiText(f1.x + 14.0f, fy + 28.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), v, kPcUiBold);
    int watching = hub ? PcHubGetRace().spectators : 0;   // round SV2: the lobby's spectators (race.ready's count)
    if (watching > 0) {
        snprintf(v, sizeof v, "%d SPECTATING", watching);
        PcUiText(f1.x + f1.w - 14.0f, fy + 6.0f, 15.0f, PcUiAlpha(kPcUiAmber, in), v, kPcUiAlignRight | kPcUiBold);
    }
    char code[12];
    const bool replay = PcNetHubReplaying() && PcHubWatchCode(code, sizeof code);  // round RP3: its code instead
    PcUiText(f2.x + 14.0f, fy + 6.0f, 15.0f, PcUiAlpha(kPcUiSmall, in), replay ? "REPLAY" : "SERVER", kPcUiBold);
    // round LS: the race server's region (the hub's status names it: "Alpha"; the match's own name before that) and
    // this client's measured round trip to it (the race connection's), not the match's placeholder ping
    const PcHubStatus& hs = PcHubGetStatus();
    const bool status = (hub || ctm) && PcHubEnabled() && hs.known && hs.region[0];  // (round K13b: a career's too)
    const char* region = status ? hs.region : hub && m.server[0] ? m.server : "Dedicated";
    int ping = gLoad.local >= 0 && gLoad.local < kPcRaceSlots ? gLoad.ping[gLoad.local] : -1;  // (none: a spectator)
    if (replay)
        snprintf(v, sizeof v, "%s", code);
    else if (ping >= 0)
        snprintf(v, sizeof v, "%s  -  %d ms", region, ping);
    else
        snprintf(v, sizeof v, "%s", region);
    PcUiText(f2.x + 14.0f, fy + 28.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), v, kPcUiBold);
    // the foot, from the bottom up: the tip, "N of 6 ready", the segments, the local load
    const char* const* tips;
    int tipCount = Tips(d, &tips);
    const char* tipText = tips[(gLoad.race > 0 ? gLoad.race - 1 : 0) % tipCount];
    const char* stopped = d.ctm.on ? PcHubCtmStoppedLine() : 0;     // round CTMDROP1: why the last event ended
    if (stopped)
        tipText = stopped;
    const float tipS = stopped ? 24.0f : 20.0f;
    float th = PcUiTextHeight(p.w - 2.0f * pad, tipS, tipText);
    float by = p.y + p.h - pad - th;
    PcUiTextWrap(x, by, p.w - 2.0f * pad, tipS, PcUiAlpha(stopped ? kPcUiAmber : 0xFFF6EACFu, in), tipText, 0);
    PcUiRect rule = {x, by - 12.0f, p.w - 2.0f * pad, 1.0f};
    PcUiBox(rule, PcUiAlpha(0x40F5D678u, in), PcUiAlpha(0x40F5D678u, in), false, 0.0f, 0, 0.0f);
    by -= 12.0f + 14.0f + 21.0f;
    int ready = 0, waiting = 0, waitSlot = -1, waitPct = 101, autos = 0, autoSlot = -1;
    for (int i = 0; i < d.riders && i < kPcRaceSlots; i++) {
        int st = i >= d.humans ? kPcHubLoadReady : SlotState(i, localPercent);
        ready += st == kPcHubLoadReady || st == kPcHubLoadEmpty;
        if (i < d.humans && i != gLoad.local && st == kPcHubLoadAuto)
            autos++, autoSlot = autoSlot < 0 ? i : autoSlot;            // round OL4: the go left it on AUTO
        if (i < d.humans && i != gLoad.local && st != kPcHubLoadReady && st != kPcHubLoadAuto) {
            int pct = st >= 0 && st <= 100 ? st : -1;          // round OL3: the slowest is named (nothing heard first)
            if (waitSlot < 0 || pct < waitPct)
                waitSlot = i, waitPct = pct;
            waiting++;
        }
    }
    snprintf(v, sizeof v, "%d of %d ready", ready, d.riders);
    PcUiText(x, by, 21.0f, PcUiAlpha(0xFFF2E6CFu, in), v, 0);
    by -= 10.0f + 14.0f;
    float segW = (p.w - 2.0f * pad - 8.0f * (d.riders - 1) - 8.0f) / (d.riders > 0 ? d.riders : 1);
    for (int i = 0; i < d.riders && i < kPcRaceSlots; i++) {
        PcUiRect sg = {x + 4.0f + i * (segW + 8.0f), by, segW, 14.0f};
        PcUiSlantBox(sg, PcUiAlpha(0x29FFFFFFu, in), PcUiAlpha(0x29FFFFFFu, in), -0.25f);
        int st = i >= d.humans ? kPcHubLoadReady : SlotState(i, localPercent);
        float q = st == kPcHubLoadReady || st == kPcHubLoadAuto ? 1.0f : st >= 0 && st <= 100 ? st / 100.0f : 0.0f;
        unsigned int c = st == kPcHubLoadReady ? kPcUiLime : st == kPcHubLoadAuto ? 0xFFFF8CB1u : kPcUiInk;
        if (q > 0.0f) {
            PcUiRect f = {sg.x, sg.y, sg.w * q, sg.h};
            PcUiSlantBox(f, PcUiAlpha(c, in), PcUiAlpha(c, in), -0.25f);
        }
        if (i == gLoad.local) {
            PcUiRect o = {sg.x - 3.0f, sg.y - 3.0f, sg.w + 6.0f, sg.h + 6.0f};
            PcUiBox(o, 0, 0, false, 0.0f, PcUiAlpha(kPcUiOrange, in), 2.0f);
        }
    }
    int segs = d.riders < kPcRaceSlots ? d.riders : kPcRaceSlots;
    if (gLoad.syncing && segs > 0) {
        // round LS: SYNCING: a light runs along the segments once a beat, brightening to its leading edge: slices
        // (PcUiSlantBox fills top to bottom) clipped to each segment's own rectangle and slant
        const int kSlices = 24;
        float x0 = x + 4.0f, span = segs * segW + (segs - 1) * 8.0f, sw = 0.18f * span;
        float lead = x0 + (float)((now - gLoad.syncMs) % 1200u) / 1200.0f * (span + sw);
        for (int k = 0; k < kSlices; k++) {
            float s0 = lead - sw + sw * k / kSlices, s1 = s0 + sw / kSlices;
            unsigned int c = PcUiAlpha(((0xB0u * (unsigned int)(k + 1) / kSlices) << 24) | 0xFFFFFFu, in);
            for (int i = 0; i < segs; i++) {
                float a = x0 + i * (segW + 8.0f), b = a + segW;
                a = a > s0 ? a : s0, b = b < s1 ? b : s1;
                if (b > a) {
                    PcUiRect g = {a, by, b - a, 14.0f};
                    PcUiSlantBox(g, c, c, -0.25f);
                }
            }
        }
    }
    by -= 14.0f + 72.0f;
    char big[16], line[96];
    unsigned int bigC = kPcUiWhite, lineC = kPcUiWhite;
    if ((gLoad.cover == 1 || (gLoad.cover == 0 && gLoad.lateJoin)) && localPercent >= 100) {
        // round RJ: a late join's catch-up runs behind the screen: SYNCING until the race is at the server's present
        // (from its load's end: the go's words, "Starting  -  ...", are the race's start long ago)
        snprintf(big, sizeof big, "SYNCING");
        bigC = kPcUiInk;
        if (gLoad.coverPct >= 0)
            snprintf(line, sizeof line, "Catching up  -  %d%%", gLoad.coverPct);
        else
            snprintf(line, sizeof line, "Joining the event...");
    } else if (gLoad.cover == 2 && localPercent >= 100) {
        snprintf(big, sizeof big, "READY");     // round RJ: caught up: the screen dissolves into the race
        bigC = kPcUiLime;
        snprintf(line, sizeof line, "Caught up  -  in the event");
    } else if (localPercent < 100) {
        snprintf(big, sizeof big, "%d%%", localPercent);
        snprintf(line, sizeof line, "Loading...");
        if (gLoad.localAuto) {
            // round OL3: not loaded at the go: the race is on, AUTO rides this slot until we are in
            snprintf(line, sizeof line, "Loading...  -  AUTO rides until you join");
            lineC = kPcUiAmber;
        } else if (gLoad.deadlineMs >= 0) {
            // round H3 / OL3: a rider is loaded and the server's deadline runs: this slow rider starts on AUTO at 0
            int sec = (gLoad.deadlineMs + 999) / 1000;
            snprintf(line, sizeof line, "Loading...  -  AUTO in %d:%02d", sec / 60, sec % 60);
            lineC = kPcUiAmber;
        }
    } else if (gLoad.syncing) {
        // round LS: every rider loaded (or the late ones on AUTO): the go's time is ahead and every screen leaves
        // then; meanwhile the loading screens hold here, together
        snprintf(big, sizeof big, "SYNCING");
        bigC = kPcUiInk;
        char who[24];
        if (autos) {
            int why = PcNetLoadGo();
            const char* because = why == kGoStall ? "load stalled" : why == kGoDeadline ? "60 s load limit"
                                  : why == kGoCap ? "load cap" : "not loaded";
            SlotName(autoSlot, who, sizeof who);
            if (autos == 1)
                snprintf(line, sizeof line, "%s on AUTO (%s)", who, because);
            else
                snprintf(line, sizeof line, "%d riders on AUTO (%s)", autos, because);
            lineC = kPcUiAmber;
        } else {
            static const char* const kDots[] = {"All riders ready.", "All riders ready..", "All riders ready..."};
            snprintf(line, sizeof line, "%s", kDots[((now - gLoad.syncMs) / 400u) % 3u]);
        }
    } else {
        snprintf(big, sizeof big, "READY");
        bigC = kPcUiLime;
        char who[24];
        if (waiting == 1) {
            SlotName(waitSlot, who, sizeof who);
            bool still = gLoad.moveMs[waitSlot] && now - gLoad.moveMs[waitSlot] >= kStillMs;
            if (waitPct >= 0 && still)
                snprintf(line, sizeof line, "No progress from %s (%d%%)", who, waitPct);  // round OL4
            else if (waitPct >= 0)
                snprintf(line, sizeof line, "Waiting for %s (%d%%)", who, waitPct);   // round OL4: its load
            else
                snprintf(line, sizeof line, "Waiting for %s", who);
        } else if (waiting > 1) {
            SlotName(waitSlot, who, sizeof who);
            if (waitPct >= 0)
                snprintf(line, sizeof line, "Waiting for %d riders  -  %s at %d%%", waiting, who, waitPct);
            else
                snprintf(line, sizeof line, "Waiting for %d riders  -  %s", waiting, who);
        } else if (autos) {
            // round OL4: the go came with riders not loaded: they start on AUTO and join when loaded
            int why = PcNetLoadGo();
            const char* because = why == kGoStall ? "load stalled" : why == kGoDeadline ? "60 s load limit"
                                  : why == kGoCap ? "load cap" : "not loaded";
            SlotName(autoSlot, who, sizeof who);
            if (autos == 1)
                snprintf(line, sizeof line, "Starting  -  %s on AUTO (%s)", who, because);
            else
                snprintf(line, sizeof line, "Starting  -  %d riders on AUTO (%s)", autos, because);
            lineC = kPcUiAmber;
        } else {
            snprintf(line, sizeof line, "All riders ready  -  starting");
        }
        if (waiting && gLoad.deadlineMs >= 0) {
            int sec = (gLoad.deadlineMs + 999) / 1000;
            size_t n = strlen(line);
            snprintf(line + n, sizeof line - n, "  -  AUTO in %d:%02d", sec / 60, sec % 60);
            lineC = kPcUiAmber;
        }
    }
    float bw = PcUiText(x, by, 72.0f, PcUiAlpha(bigC, in), big, kPcUiBold | kPcUiShadow);
    // round OL4: the line beside the big word ends above the bar: a narrow panel (4:3) wraps it, so it gets smaller
    // (down to 19) and starts higher rather than run into the bar
    float lx = x + bw + 18.0f, lw = p.x + p.w - pad - lx, ls = 27.0f, lh = PcUiTextHeight(lw, ls, line);
    while (lh > 78.0f && ls > 19.0f)
        lh = PcUiTextHeight(lw, --ls, line);
    float ly = by + 78.0f - lh < by + 30.0f ? by + 78.0f - lh : by + 30.0f;
    PcUiTextWrap(lx, ly, lw, ls, PcUiAlpha(lineC, in), line, kPcUiBold);
}

/** The frame: the backdrop, the title plate, the cards, the panel. */
void Draw(float opacity)
{
    PcUiBegin();
    PcUiSetOpacity(opacity);
    unsigned int now = PcUiNowMs() + gLoad.skewMs;
    if (!gLoad.openMs)
        gLoad.openMs = now ? now : 1;
    float t = (now - gLoad.openMs) / 1000.0f;
    int localPercent = SSXApp ? (int)(SSXApp->LoadTimer.loadpercent + 0.5f) : 0;
    localPercent = localPercent < 0 ? 0 : localPercent > 100 ? 100 : localPercent;
    if (gLoad.desc.ctm.on == 2) {   // round COOPLOAD: a co-op part's: the screen that is up since the last one's end
        PcCoopLoadNow c;
        c.local = gLoad.local;
        c.percent = localPercent;
        for (int i = 0; i < 2; i++)
            c.state[i] = SlotState(i, localPercent);
        c.deadlineMs = gLoad.deadlineMs;
        c.syncing = gLoad.syncing && !gLoad.lateJoin;
        c.catchUp = gLoad.cover == 1 ? gLoad.coverPct : -2;
        PcCoopLoadGame(c);
        PcHubAchNewsDraw(false);     // round ACGAME: what was earned
        PcUiEnd();
        return;
    }
    float w = PcUiWidth();
    PcUiRect all = {0.0f, 0.0f, w, 1080.0f};
    PcUiBox(all, 0xFF5A2E0Cu, 0xFF1E1404u, true, 0.0f, 0, 0.0f);    // the night sky behind the line-up
    PcUiRect glow = {-0.1f * w, 700.0f, 1.2f * w, 600.0f};
    PcUiShadow(glow, 0x30F5D678u, 300.0f, 220.0f);
    PcUiRect safe = PcUiSafe();
    bool narrow = w < 1600.0f;
    float colW = narrow ? 760.0f : 940.0f, panelW = narrow ? 512.0f : 760.0f;
    // round LS: the plate names the event as the lobby does, and a match's heat; what would run under the panel
    // goes, the heat first (to the panel's mode line), then "Online"
    char plate[96], event[64];
    int k = gLoad.desc.ctm.on ? 2 : 0;      // round K16: a career's names its event alone ("Conquer the Mountain  -"
    for (; k < 3; k++) {                    // fitted before some events only); the heat in the mode line
        EventLabel(gLoad.desc, k == 0, event, sizeof event);
        snprintf(plate, sizeof plate, k < 2 ? (PcNetHubReplaying() ? "Replay  -  %s" : "Online  -  %s") : "%s",
                 event);                    // (round RP3: a replay's)
        if (safe.x + PcUiTextWidth(54.0f, plate) + 74.0f + 24.0f <= safe.x + safe.w - panelW)
            break;                          // (its end at least 24 short of the panel)
    }
    gLoad.heatInMode = k > 0;
    PcHubUiPlate(plate, t / 0.2f > 1.0f ? 1.0f : t / 0.2f);
    if (gLoad.desc.ctm.on) {
        // round K5 (CTM3_DESIGN.md 9, solo): one card, the career's rider on the online record (the pinned one)
        float in = t / 0.2f > 1.0f ? 1.0f : t / 0.2f, ease = 1.0f - (1.0f - in) * (1.0f - in);
        PcHubCtmRider rider;
        char name[40];
        bool have = PcHubCtmRiderPinned(&rider) != 0;
        SlotName(0, name, sizeof name);
        PcUiRect r = {safe.x - (1.0f - ease) * 120.0f, 172.0f, colW < 780.0f ? colW : 780.0f, 680.0f};
        PcHubCtmCard(r, have ? &rider : 0, have ? rider.character : gLoad.desc.slot[0].character, name, ease);
        float pin = t / 0.2f > 1.0f ? 1.0f : t / 0.2f;
        PcUiRect p = {safe.x + safe.w - panelW + (1.0f - pin) * 80.0f, 54.0f, panelW, 1080.0f - 128.0f - 54.0f};
        Panel(p, pin, localPercent, now);
        PcHubAchNewsDraw(false);     // round ACGAME: what was earned
        PcUiEnd();
        return;
    }
    int n = gLoad.desc.riders < 1 ? 1 : gLoad.desc.riders > kPcRaceSlots ? kPcRaceSlots : gLoad.desc.riders;
    float ch = (780.0f - 10.0f * (n - 1)) / n;
    ch = ch > 160.0f ? 160.0f : (float)(int)ch;
    float colTop = 172.0f, colBottom = 1080.0f - 128.0f;
    float y = colTop + 0.5f * (colBottom - colTop - (n * ch + (n - 1) * 10.0f));
    for (int i = 0; i < n; i++) {
        float in = (t - 0.03f * i) / 0.2f;     // quick: a fast PC loads a track in under a second
        in = in < 0.0f ? 0.0f : in > 1.0f ? 1.0f : in;
        float ease = 1.0f - (1.0f - in) * (1.0f - in);
        PcUiRect r = {safe.x - (1.0f - ease) * 120.0f, y + i * (ch + 10.0f), colW, ch};
        Card(i, r, ease, localPercent, now);
    }
    float pin = t / 0.2f > 1.0f ? 1.0f : t / 0.2f;
    PcUiRect p = {safe.x + safe.w - panelW + (1.0f - pin) * 80.0f, 54.0f, panelW, 1080.0f - 128.0f - 54.0f};
    Panel(p, pin, localPercent, now);
    PcHubAchNewsDraw(false);     // round ACGAME: what was earned
    PcUiEnd();
}

} // namespace

void PcHubLoadEventLabel(const PcRaceDesc& d, bool heat, char* buf, int size)
{
    EventLabel(d, heat, buf, size);
}

int PcHubLoadEvent(const PcRaceDesc& d)
{
    return Event(d);
}

const char* PcHubLoadTrackName(const PcRaceDesc& d)
{
    if (PcNetMarathonKind(&d))              // round MR2: a Marathon run's own name (the game's: "Peak 2")
        return PcNetMarathonName(d.gameEvent);
    const char* title = d.track.on ? PcNetTrackTitle(&d.track) : 0;    // round RW: an imported course's own name
    if (title)
        return title;
    return d.location >= 0 && d.location <= 16 ? PcHubLocationName(d.location) : "Track";
}

const char* PcHubLocationName(int location)
{
    return location >= 0 && location <= 16 ? cBELibrary_locationDB[location].locationName : "";
}

void PcHubLoadSetSlot(int slot, int state, int pingMs)
{
    if (slot < 0 || slot >= kPcRaceSlots)
        return;
    gLoad.state[slot] = state;
    gLoad.ping[slot] = pingMs;
}

void PcHubLoadSetDeadline(int msLeft)
{
    gLoad.deadlineMs = msLeft;
}

namespace {

/** Round H3: the local load to the race server, and its word on every slot and the deadline into the cards. */
void NetFeed()
{
    int pct = SSXApp ? (int)(SSXApp->LoadTimer.loadpercent + 0.5f) : 0;
    PcNetLoadProgress(pct);
    // round OL4: the load's timeline in the log (each step of the game's load bar, then the load's end), for the
    // slow PCs' load times (docs/online/HUB.md section 32)
    unsigned int now = PcUiNowMs();
    unsigned long long wall = PlatNetNowNs();   // the wall clock: PcUiNowMs counts drawn frames, few in a load
    if (!gLoad.feedNs)
        gLoad.feedNs = wall ? wall : 1;
    if (SSXApp && !gLoad.doneSaid) {
        float target = SSXApp->LoadTimer.target;
        if (target != gLoad.step) {
            gLoad.step = target;
            HostLog("hub", "loading: the load bar's step to %.1f%% at %.2f s", target, (wall - gLoad.feedNs) / 1e9);
        }
        if (SSXApp->LoadState == cAppMan::kLoadFinished) {
            gLoad.doneSaid = true;
            HostLog("hub", "loading: the race's load took %.2f s (from the loading screen's first frame)",
                    (wall - gLoad.feedNs) / 1e9);
        }
    }
    unsigned char st[kPcRaceSlots];
    int deadline = -1, ping = -1, pings[kPcRaceSlots];
    int n = PcNetLoadState(st, kPcRaceSlots, &deadline, &ping);
    int np = PcNetLoadPings(pings, kPcRaceSlots);         // round LS: every rider's ping (protocol 13)
    bool was = gLoad.syncing;
    gLoad.syncing = PcNetLoadSyncing(&gLoad.syncLeftMs, &gLoad.syncSpanMs) != 0;
    if (gLoad.syncing && !was) {
        gLoad.syncMs = now ? now : 1;
        HostLog("hub", "loading: SYNCING: the go in %d ms (%.2f s after the screen's first feed)", gLoad.syncLeftMs,
                (wall - gLoad.feedNs) / 1e9);
    }
    for (int i = 0; i < n && i < gLoad.desc.humans; i++) {
        if (i == gLoad.local)
            gLoad.ping[i] = ping, gLoad.localAuto = st[i] == 0xFE;  // (its load is the game's own counter)
        else
            PcHubLoadSetSlot(i, st[i] == 0xFF ? kPcHubLoadUnknown : st[i], i < np ? pings[i] : -1);
        if (st[i] != gLoad.movePct[i] || !gLoad.moveMs[i])
            gLoad.movePct[i] = st[i], gLoad.moveMs[i] = now ? now : 1;     // round OL4: its load moved
    }
    if (n) {
        if (!gLoad.fed)
            HostLog("hub", "loading: the race server's load states arrive (%d slots)", n);
        gLoad.fed = true;
        PcHubLoadSetDeadline(deadline);
    }
}

} // namespace

/**
 * Round LS (HUB.md section 35): the crossfade from the loading screen into the race. At the go the loading screen
 * leaves without its fade to black (game_load_hold), the game's own fade from black is not drawn
 * (PcHubLoadGameFrame), and the screen stays on top of the game's first frames (PcHubLoadRenderTop, from
 * game_render_top): whole for kCrossHoldMs once the world is drawn, then 1 -> 0 over kCrossFadeMs. Render side only:
 * the race's ticks and the intro run as before; offline, classic, Multi Play and races without pc/ui's screen keep
 * the game's fades.
 */
extern "C" void PcHubLoadGameFrame(struct cGame* game)
{
    if (gLoad.cross == 1 && game)
        game->FadeTimer = 0.0f;         // the race's fade from black: the loading screen covers its first frames
}

/** The views' render (prerace.cpp's game_render_views). */
extern "C" void PcHubLoadRenderViews(struct cGame* game)
{
    // round K13b: a career world segment has no intro: its HUD (the speed, the cash, the boost meter) would show
    // through the dissolve, so this frame's render draws no UI pass while the screen covers it (PcHubLoadRenderTop
    // puts the toggle back; round COCHAL: set at the render, not in the frame's update: a rollback point taken there
    // held it, and a rollback to that point left the whole segment with no HUD and no cards). Presentation only, as
    // pc/net/dropin.cpp's held frames; a debug menu's own toggle stays.
    if ((gLoad.cross == 1 || gLoad.cross == 2) && game && gLoad.desc.ctm.on && gLoad.desc.fr.on
        && !cRenderToggles_m_DisableHUD) {
        cRenderToggles_m_DisableHUD = 1;
        gLoad.hudOff = true;
    }
}

extern "C" void PcHubLoadRenderTop(struct cGame* game)
{
    if (gLoad.hudOff) {                 // round K13b: the UI pass was off for this render (PcHubLoadGameFrame)
        cRenderToggles_m_DisableHUD = 0;
        gLoad.hudOff = false;
    }
    if (!gLoad.cross || gLoad.cross == 3 || !game)
        return;
    unsigned long long now = PlatNetNowNs();
    if (gLoad.cover == 1) {
        // round RJ: a late join's catch-up behind the screen: the screen whole over each picture drawn (pc/net draws
        // one every 33 ms), with SYNCING's sweep; at its end (the race at the server's present) the hold and the
        // dissolve run from the next drawn picture, as at a race's start
        int pct = -1;
        if (!PcNetCatchUpCover(&pct)) {
            gLoad.cover = 2;
            gLoad.syncing = false;
            gLoad.cross = 1;
            HostLog("hub", "loading: SYNCING over: caught up %.2f s after the screen left; the crossfade into the race",
                    (now - gLoad.crossNs) / 1e9);
        } else {
            gLoad.coverPct = pct > gLoad.coverPct ? pct : gLoad.coverPct;   // (the estimate's jitter: never back)
            if ((!cNullGraphicsMan::discarding() || cNullGraphicsMan::uiOnly()) && PcUiAssetsLoad()) {
                unsigned int wall = (unsigned int)((now - gLoad.crossNs) / 1000000ull), ui = PcUiNowMs() + 17u;
                if (wall > ui - gLoad.coverUiMs + gLoad.skewMs)
                    gLoad.skewMs = wall - (ui - gLoad.coverUiMs);   // (the coming frame's PcUiBegin adds one)
                Draw(1.0f);
            }
            return;
        }
    }
    if (cNullGraphicsMan::discarding()) {
        // round FR: a skipped intro's fast-forward (pc/net/prerace.cpp) is never seen, so the last picture shown, the
        // whole screen, stays: the hold starts again at the next drawn frame (a fade already under way runs on). A
        // rollback's re-simulated frame, discarded too, leaves the clock alone (a rollback each frame would hold it).
        if (gLoad.cross == 2 && PcPreRaceFastForward()
            && now - gLoad.crossNs <= (unsigned long long)(kCrossHoldMs * 1e6))
            gLoad.crossNs = now ? now : 1;
        return;
    }
    if (gLoad.cross == 1) {
        gLoad.cross = 2;
        gLoad.crossNs = now ? now : 1;
        HostLog("hub", "loading: the crossfade: the race's first frame drawn under the loading screen");
    }
    double ms = (double)(unsigned int)((now - gLoad.crossNs) / 1000000ull);    // (whole ms first: no x87)
    float a = ms <= kCrossHoldMs ? 1.0f : (float)(1.0 - (ms - kCrossHoldMs) / kCrossFadeMs);
    if (a <= 0.0f || !PcUiAssetsLoad()) {
        gLoad.cross = 3;
        if (gLoad.desc.ctm.on == 2)
            PcCoopLoadDone();
        HostLog("hub", "loading: the crossfade done (%.0f ms after the race's first frame)", ms);
        return;
    }
    Draw(a);
}

/**
 * Round FR: the loading screen is still drawn over the race (its crossfade not done): pc/net/prerace.cpp then leaves
 * its own black fade-in out after a free ride's skipped opening.
 * @return nonzero while the crossfade covers the race's frames
 */
extern "C" int PcHubLoadCovering(void)
{
    return gLoad.cross == 1 || gLoad.cross == 2;
}

/**
 * Round LS: transition_alpha (pc/net/prerace.cpp; cTransitionMan::render's alpha): the intro's opening fade from black
 * is not drawn under the crossfade, until it has run out (its alpha 0) or for 3 s at most.
 */
extern "C" void PcHubLoadTransition(float* alpha)
{
    if (!gLoad.crossTrans || !alpha)
        return;
    if (*alpha <= 0.0f || (gLoad.crossNs && PlatNetNowNs() - gLoad.crossNs > 3000000000ull)) {
        gLoad.crossTrans = false;
        return;
    }
    *alpha = 0.0f;
}

/** game_load_pictures (cGameLoadScreen::loadTexture): online, the screen's pictures are not uploaded. */
extern "C" int PcHook_game_load_pictures(struct cGameLoadScreen* screen)
{
    if (!On())
        return 0;
    Open();
    PcUiWarm();                 // the atlas and the pass's shaders on a thread (the .bat's race never opened the hub)
    return 1;
}

/**
 * game_load_hold (cGameLoadScreen::loseFocus, every frame once the game module has loaded): round OL3: an online
 * race's client keeps this screen until the race server's go (pc/net PcNetLoadHold), with or without pc/ui's screen.
 */
extern "C" int PcHook_game_load_hold(struct cGameLoadScreen* screen)
{
    (void)screen;
    if (PcClassic() || !PcRaceActive() || PcRaceLocalSlot() < 0)
        return 0;
    if (!SSXApp || SSXApp->LoadState != cAppMan::kLoadFinished)
        return 0;               // (kLoadEnd: the game is closing; never held)
    int hold = PcNetLoadHold();
    if (!hold && screen && !gLoad.cross && On() && gLoad.race == PcRaceNumber() && gLoad.logged
        && SSXApp->LoadTimer.loadpercent == 100.0f) {
        // round LS: the screen leaves now (cLoadScreen::loseFocus's test passes: no fade to black) and stays on top of
        // the race's first frames (the crossfade)
        screen->FadeTimer = 0.2f;
        gLoad.cross = 1;
        gLoad.crossTrans = true;
        HostLog("hub", "loading: the screen left with no fade to black: the crossfade into the race");
        if (PcNetCoverCatchUp()) {
            // round RJ: a late join: its catch-up runs behind the screen first (PcHubLoadRenderTop)
            gLoad.cover = 1;
            gLoad.coverPct = -1;
            gLoad.lateJoin = true;
            gLoad.syncing = true;
            gLoad.syncMs = PcUiNowMs() ? PcUiNowMs() : 1;
            gLoad.crossNs = PlatNetNowNs();
            gLoad.coverUiMs = PcUiNowMs();
            HostLog("hub", "loading: SYNCING: the race is under way: its catch-up runs behind the screen");
        }
    }
    return hold;
}

/** game_load_2d (cGameLoadScreen::render): online, pc/ui's loading screen instead of the screen's 2D. */
extern "C" int PcHook_game_load_2d(struct cGameLoadScreen* screen)
{
    if (!On() || !PcUiAssetsLoad())
        return 0;
    Open();
    NetFeed();
    if (!gLoad.logged) {
        gLoad.logged = true;
        HostLog("hub", "loading: pc/ui's loading screen, race %d, %d riders (%d humans), local slot %d", gLoad.race,
                gLoad.desc.riders, gLoad.desc.humans, gLoad.local);
    }
    if (screen && PcCoopLoadOn() && !gLoad.cross)
        screen->FadeTimer = 0.0f;   // round COOPLOAD: its picture is up already: no fade from black
    float fade = screen ? 1.0f - screen->FadeTimer / 0.2f : 1.0f;
    Draw(fade < 0.0f ? 0.0f : fade > 1.0f ? 1.0f : fade);
    return 1;
}
