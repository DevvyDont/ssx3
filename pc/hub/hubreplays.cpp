// pc/hub/hubreplays.cpp: replays in the online hub (round RP3; docs/online/REPLAYS.md 5, 14; HUB.md 64). Host build
// only.
//
// - The Replays tab (the hub's tab after Records): Enter code (the game's keyboard, Paste), your recent matches and
//   your saved replays (GET /v1/me/replays), and the replay picked: its course, mode, date and riders (GET
//   /v1/replays/{code}: today's names), Watch, Save / Remove from Saved, Copy code. A replay this build cannot play
//   says why instead of Watch: "Preparing" (the log is still being saved), "Changed in 0.9.3" (the hub's `plays`),
//   "Update Track Packs to watch" (another conversion of a Track Packs course, unless its manifest's "board" keeps the
//   replay's), "Needs the SSX Tricky pack".
// - The lobby's Last match card has a replay band (PcHubReplayBand): the match's code with Copy, Save / Saved, Watch
//   ("Preparing" until the hub has the log: its info is asked for again every 2 s meanwhile).
// - Watching (PcHubWatchStart): the log into the save folder's replay cache (pc/replays/<CODE>-<sha12>.ssx3il, kept:
//   the next watch of it downloads nothing; the newest kCacheKeep logs stay) with the riders' names beside it
//   (<CODE>.names, RP1's "name <slot> <text>" lines), then RP1's viewer in this process (pc/net nethub.h
//   PcNetHubReplayOpen: the data hash and the log's checks, then the race from the front end as a hub race starts).
//   Its leave comes back to the front end; hook hub_return (PcHubWatchReturn) opens the page the watch began on: the
//   Replays tab, or the lobby on its Last match view. Watch again (the results card's Cross) loads the race again
//   from there. A refusal (the viewer's exit 6) or the race changed (exit 7) is a toast in the player's words.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "hub.h"
#include "hubpage.h"
#include "hubui.h"

#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"

#include "../net/nethub.h"
#include "../net/replayview.h"
#include "../tracks/packman.h"
#include "../tracks/packs.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../../host/plat/savefs.h"
#include "../../host/plat/textinput.h"

bool PcHubStartGameModule(void);                            // pc/hub/hubrace.cpp: the front end's case 23
extern "C" void PcFeMenuMusic(const char* page);            // pc/hub/hubrace.cpp (round AU)

namespace {

enum { kCacheKeep = 30 };           ///< the replay cache's logs kept (the newest)
// A replay's info is asked again every 3 s while its log is being saved (it comes at the race server's exit, seconds
// after the podium), every 15 s after its first 30 s (a log that never comes: the hub's 404 after 10 minutes), else
// at most once a minute: well inside the hub's 30 by-code calls a minute (REPLAYS.md 13's limits).
const unsigned int kPreparingMs = 3000, kPreparingLateMs = 15000, kPreparingSoonMs = 30000;
const unsigned int kInfoMaxAgeMs = 60000;
const float kBandH = 66.0f;         ///< the Last match card's replay band

// ---- the watch ----

enum WatchStep {
    kWatchIdle = 0,
    kWatchLog,                      ///< the log downloads into the cache
    kWatchOpen,                     ///< pc/net's view opens (the data hash, the log's checks), then the race's ask
    kWatchRacing                    ///< the game module runs the view; the front end comes back after it
};

struct Watch {
    int step;
    int from;                       ///< PcHubWatchFrom
    char code[kPcHubReplayCodeLen + 1];
    int logReq;
    bool opened;                    ///< pc/net's view is open (a restart keeps it)
    bool returning;                 ///< the next front end's start ends (or restarts) the watch: hub_return
    int slot;                       ///< the slot the view starts on (-1: the first human to finish)
    int you;                        ///< your slot (-1: you did not ride in it)
    char file[kSaveFsPathMax];
    char names[kSaveFsPathMax];
} gW;

bool gLobbyLast;                    ///< the lobby's next screen opens on the Last match view

/** The replay cache's folder (made when missing): <save folder>/pc/replays. @return 0 when it cannot be made */
const char* CacheDir()
{
    static char dir[kSaveFsPathMax];
    snprintf(dir, sizeof dir, "%s" SAVEFS_SEP "pc" SAVEFS_SEP "replays", SaveFsRoot());
    return SaveFsMkdirs(dir) == 0 ? dir : 0;
}

struct CacheList {
    int count;
    char name[64][64];
    long long mtime[64];
};

void ListLog(const SaveFsInfo* e, void* ctx)
{
    CacheList* l = (CacheList*)ctx;
    size_t n = strlen(e->name);
    if (e->isDir || n < 7 || n >= sizeof l->name[0] || strcmp(e->name + n - 7, ".ssx3il") || l->count >= 64)
        return;
    snprintf(l->name[l->count], sizeof l->name[0], "%s", e->name);
    l->mtime[l->count++] = e->mtime;
}

/** The cache keeps its newest kCacheKeep logs (and their names' files); @p keep (a file name) always stays. */
void Prune(const char* dir, const char* keep)
{
    static CacheList l;
    l.count = 0;
    if (SaveFsList(dir, ListLog, &l) < 0)
        return;
    int removed = 0;
    while (l.count > kCacheKeep) {
        int old = -1;
        for (int i = 0; i < l.count; i++)
            if (strcmp(l.name[i], keep) && (old < 0 || l.mtime[i] < l.mtime[old]))
                old = i;
        if (old < 0)
            break;
        char path[kSaveFsPathMax];
        snprintf(path, sizeof path, "%s" SAVEFS_SEP "%s", dir, l.name[old]);
        SaveFsRemove(path);
        snprintf(path, sizeof path, "%s" SAVEFS_SEP "%.8s.names", dir, l.name[old]);
        SaveFsRemove(path);
        removed++;
        l.count--;
        memmove(l.name[old], l.name[old + 1], sizeof l.name[0] * (size_t)(l.count - old));
        memmove(&l.mtime[old], &l.mtime[old + 1], sizeof l.mtime[0] * (size_t)(l.count - old));
    }
    if (removed)
        HostLog("hub", "replays: the cache keeps its newest %d logs (%d removed)", kCacheKeep, removed);
}

/** Replay @p r's riders' names as RP1's side file has them ("name <slot> <text>", up to 12 ASCII characters). */
bool WriteNames(const PcHubReplay& r, const char* path)
{
    char text[1024];
    int n = 0;
    for (int i = 0; i < r.count && n < (int)sizeof text - 32; i++) {
        const PcHubReplayRider& x = r.riders[i];
        if (x.ai || x.slot < 0 || x.slot >= kPcHubSlots)
            continue;
        char name[13];
        int k = 0;
        for (const char* p = x.deleted ? "Deleted" : x.name; *p && k < 12; p++)
            name[k++] = *p > ' ' && *p < 127 ? *p : '_';
        name[k] = 0;
        if (k)
            n += snprintf(text + n, sizeof text - (size_t)n, "name %d %s\n", x.slot, name);
    }
    return SaveFsWriteAtomic(path, text, (unsigned int)n) == 0;
}

/** The player's words for pc/net's refusal of a view (its exit 6's reason). */
const char* RefusalWords(const char* why)
{
    if (strstr(why, "data hash"))
        return "Your game data differs from the replay's.";
    if (strstr(why, "tables hash"))
        return "This replay changed in this version.";
    if (strstr(why, "imported track") || strstr(why, "Track Pack"))
        return "Update Track Packs to watch.";
    return "This replay can't play here.";
}

void Fail(const char* line)
{
    HostLog("hub", "replays: the watch of %.4s-%.4s ends: %s", gW.code, gW.code + 4, line);
    PcHubToastNow(line, kPcUiToneBad);
    gW.step = kWatchIdle;
    gW.opened = gW.returning = false;
}

/** The view opens (pc/net's session) or, after a restart, goes on: the race's ask comes in PcHubWatchFrame. */
void Open()
{
    if (!gW.opened) {
        if (!PcNetHubReplayOpen(gW.file, gW.names, gW.slot)) {
            Fail("Can't watch now: an event is under way.");
            return;
        }
        gW.opened = true;
    }
    gW.step = kWatchOpen;
}

// ---- the course check ----

/**
 * Whether this PC has replay @p r's Track Packs course as the replay rode it: kPcHubNeedsNothing (or an SSX 3
 * course; or a course with no manifest to read: the viewer's own check decides), kPcHubNeedsPack, kPcHubNeedsUpdate.
 * The manifest's track hash (or the "board" a reconversion keeps: round AK's map) against the replay's.
 */
int CourseNeeds(const PcHubReplay& r)
{
    static char lastCode[kPcHubReplayCodeLen + 1];
    static unsigned int lastGen = ~0u;
    static int lastNeeds;
    if (r.track.pack < 0 || !r.track.engine[0] || strlen(r.trackHash) != kPcHubReplayHashHex)
        return kPcHubNeedsNothing;
    PcPacksScan();
    unsigned int gen = PcPackmanGeneration();
    if (gen == lastGen && !strcmp(lastCode, r.code))
        return lastNeeds;
    snprintf(lastCode, sizeof lastCode, "%s", r.code);
    lastGen = gen;
    bool have = false;
    for (int p = 0; p < kPcPackCount && !have; p++)
        for (int i = 0; i < PcPacksCount(p) && !have; i++)
            have = !strcmp(PcPacksTrack(p, i)->engine, r.track.engine);
    if (!have)
        return lastNeeds = kPcHubNeedsPack;
    char path[64], file[1100], key[32];
    snprintf(path, sizeof path, "/DATA/WORLDS/%s.JSON", r.track.engine);
    const char* dir = PlatOverlayMountDir(PlatOverlayMountOf(path));
    unsigned char* data = 0;
    unsigned int size = 0;
    if (!dir || snprintf(file, sizeof file, "%s" SAVEFS_SEP "manifest.json", dir) >= (int)sizeof file
        || SaveFsReadAll(file, &data, &size) < 0 || !data)
        return lastNeeds = kPcHubNeedsNothing;
    char* text = (char*)malloc(size + 1);
    int needs = kPcHubNeedsNothing;
    if (text) {
        memcpy(text, data, size);
        text[size] = 0;
        // the converter's layout (json.dumps, sorted keys): "<ENGINE>": {"board": "<hex>", ..., "hash": "<hex>"}
        snprintf(key, sizeof key, "\"%s\": {", r.track.engine);
        const char* at = strstr(text, key);
        const char* hash = at ? strstr(at, "\"hash\": \"") : 0;
        const char* board = at ? strstr(at, "\"board\": \"") : 0;
        bool same = hash && !strncmp(hash + 9, r.trackHash, kPcHubReplayHashHex);
        bool kept = board && hash && board < hash && !strncmp(board + 10, r.trackHash, kPcHubReplayHashHex);
        needs = !hash || same || kept ? kPcHubNeedsNothing : kPcHubNeedsUpdate;
    }
    free(text);
    free(data);
    HostLog("hub", "replays: %.4s-%.4s's course %s here: %s", r.code, r.code + 4, r.track.engine,
            needs ? "another conversion" : "the replay's (or one that keeps its boards)");
    return lastNeeds = needs;
}

// ---- the views' pieces ----

/** Replay @p code's info asked again when due (@p r: its info, 0 while none). */
void Refresh(const char* code, const PcHubReplay* r)
{
    static char prepCode[kPcHubReplayCodeLen + 1];
    static unsigned int prepSince;
    unsigned int every = kInfoMaxAgeMs;
    if (r && !r->ready) {
        if (strcmp(prepCode, r->code)) {
            snprintf(prepCode, sizeof prepCode, "%s", r->code);
            prepSince = PcHubNowMs();
        }
        every = PcHubNowMs() - prepSince < kPreparingSoonMs ? kPreparingMs : kPreparingLateMs;
    }
    PcHubReplayFetch(code, every);
}

const char* const kMonths[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

/** "2026-12-17" as "Dec 17". */
const char* DateShown(const char* at, char* out, int size)
{
    int y = 0, m = 0, d = 0;
    if (sscanf(at, "%d-%d-%d", &y, &m, &d) == 3 && m >= 1 && m <= 12)
        snprintf(out, size, "%s %d", kMonths[m - 1], d);
    else
        snprintf(out, size, "%s", at);
    return out;
}

/** A place as "1st", "2nd" ... */
const char* Ordinal(int place, char* out, int size)
{
    const char* suffix = place % 100 >= 11 && place % 100 <= 13 ? "th" : place % 10 == 1 ? "st"
                         : place % 10 == 2 ? "nd" : place % 10 == 3 ? "rd" : "th";
    snprintf(out, size, "%d%s", place, suffix);
    return out;
}

/** The mode as the hub names it: "Race", "Big Air Showoff", "Slopestyle Jam, 2 heats". */
const char* ModeShown(const char* eventName, int format, int heats, char* out, int size)
{
    const char* f = format == kPcHubFormatShowoff ? " Showoff" : format == kPcHubFormatJam ? " Jam" : "";
    int n = snprintf(out, size, "%s%s", eventName[0] ? eventName : "Race", f);
    if (heats > 1 && n > 0 && n < size)
        snprintf(out + n, size - n, ", %d heats", heats);
    return out;
}

void CopyCode(const char* code)
{
    char shown[12];
    bool ok = PlatClipboardSet(PcHubReplayCodeShown(code, shown)) != 0;
    PcHubToastNow(ok ? "Code copied" : "The clipboard is not available here.", ok ? kPcUiToneInfo : kPcUiToneBad);
    HostLog("hub", "ui: replays: the code %s", ok ? "copied" : "not copied (no clipboard)");
}

int gSaveReq;                       ///< a Save / Remove under way (its buttons wait)

/** The save under way's answer: a refusal as a toast ("You have 20 saved replays. Remove one first."). */
void SaveFrame()
{
    char text[kPcHubTextMax];
    int e = gSaveReq ? PcHubReplayAnswer(gSaveReq, text, sizeof text) : -1;
    if (e < 0)
        return;
    gSaveReq = 0;
    if (e) {
        PcHubToastNow(text[0] ? text : PcHubErrorText(e), kPcUiToneBad);
        HostLog("hub", "ui: replays: the save refused: %s", text[0] ? text : PcHubErrorText(e));
    }
    PcHubReplaysFetch(true);        // the lists as the save left them
}

void Save(const char* code, bool on)
{
    if (gSaveReq)
        return;
    gSaveReq = PcHubReplaySave(code, on);
    HostLog("hub", "ui: replays: %s %.4s-%.4s", on ? "save" : "remove from saved", code, code + 4);
}

// ---- the Replays tab ----

enum { kListRecent = 0, kListSaved = 1 };

struct View {
    bool opened;
    int list;                       ///< kListRecent, kListSaved
    int first;                      ///< the list's first row shown
    char sel[kPcHubReplayCodeLen + 1];      ///< the replay shown on the right ("": none)
    char typed[16];                 ///< the code typed last (kept for the next try)
    bool removeShown;               ///< Square removes the focused saved row (the prompt bar)
    char removeCode[kPcHubReplayCodeLen + 1];
    char logged[2][200];            ///< the list's and the replay's state lines logged last
} gV;

enum { kLogList = 0, kLogDetail = 1 };

void LogState(int which, const char* line)
{
    if (!strcmp(line, gV.logged[which]))
        return;
    snprintf(gV.logged[which], sizeof gV.logged[which], "%s", line);
    HostLog("hub", "ui: replays: %s", line);
}

void Select(const char* code, const char* why)
{
    if (!strcmp(gV.sel, code))
        return;
    snprintf(gV.sel, sizeof gV.sel, "%s", code);
    PcHubReplayFetch(code, 0);
    HostLog("hub", "ui: replays: %.4s-%.4s shown (%s)", code, code + 4, why);
}

/** A message in the middle of @p r (the empty and error states). */
void Message(const PcUiRect& r, float y, const char* title, unsigned int colour, const char* body, float in)
{
    PcUiText(r.x + 0.5f * r.w, y, 28.0f, PcUiAlpha(colour, in), title, kPcUiAlignCentre | kPcUiBold);
    if (body && body[0])
        PcUiTextWrap(r.x + 0.5f * r.w, y + 44.0f, r.w - 80.0f, 21.0f, PcUiAlpha(kPcUiMuted, in), body,
                     kPcUiAlignCentre);
}

/** The Enter code tile at the top of @p r. @return true when it was activated */
bool CodeTile(const PcUiRect& r, float in)
{
    PcUiRect t = {r.x + 18.0f, r.y + 18.0f, r.w - 36.0f, 92.0f};
    PcUiItemState st = PcUiItem("rc", t, 0, "Watch a replay by its code.");
    PcUiBox(t, PcUiAlpha(0x14FFFFFFu, in), PcUiAlpha(0x0AFFFFFFu, in), true, -16.0f, 0, 0.0f);
    PcUiFocusBox(t, st.focus * in, st.shine, false);
    PcUiText(t.x + 24.0f, t.y + 14.0f, 17.0f, PcUiAlpha(kPcUiSmall, in), "ENTER CODE", kPcUiBold);
    char shown[16];
    char code[kPcHubReplayCodeLen + 1];
    bool typed = PcHubReplayCodeFrom(gV.typed, code) != 0;
    PcUiText(t.x + 24.0f, t.y + 40.0f, 32.0f, PcUiAlpha(typed ? kPcUiWhite : 0x80FFFFFFu, in),
             typed ? PcHubReplayCodeShown(code, shown) : "ABCD-EFGH", kPcUiBold);
    PcUiGlyph(t.x + t.w - 44.0f, t.y + 0.5f * t.h, 38.0f, kPcUiConfirm, in * (st.focused ? 1.0f : 0.5f));
    return st.activated;
}

/** List @p k shown (kListRecent, kListSaved): its first replay on the right unless the one shown is in it. */
void ShowList(int k, const char* why)
{
    gV.list = k;
    gV.first = 0;
    HostLog("hub", "ui: replays: the %s list (%s)", k ? "saved" : "recent", why);
    const PcHubReplays& l = PcHubGetReplays();
    const PcHubReplayRow* rows = k == kListSaved ? l.saved : l.recent;
    int n = k == kListSaved ? l.savedCount : l.recentCount;
    for (int i = 0; i < n; i++)
        if (!strcmp(rows[i].code, gV.sel))
            return;
    if (n)
        Select(rows[0].code, "the list's first");
}

/** The list's two tabs (Recent, Saved N / 20) at @p y. */
void ListTabs(const PcUiRect& r, float y, float in)
{
    const PcHubReplays& l = PcHubGetReplays();
    char saved[24];
    if (l.known)
        snprintf(saved, sizeof saved, "Saved %d/%d", l.savedCount, l.savedMax > 0 ? l.savedMax : kPcHubReplaysMax);
    else
        snprintf(saved, sizeof saved, "Saved");
    const char* const labels[2] = {"Recent", saved};
    const char* const ids[2] = {"rr", "rs"};
    float x = r.x + 18.0f;
    for (int k = 0; k < 2; k++) {
        float w = PcUiTextWidth(24.0f, labels[k]) + 36.0f;
        PcUiRect b = {x, y, w, 46.0f};
        PcUiItemState st = PcUiItem(ids[k], b, 0, k ? "Your saved replays." : "Your recent matches.");
        bool on = gV.list == k;
        PcUiBox(b, PcUiAlpha(on ? 0x40226AFFu : 0x10FFFFFFu, in), PcUiAlpha(on ? 0x20226AFFu : 0x08FFFFFFu, in),
                false, 23.0f, on ? PcUiAlpha(kPcUiOrange, in) : 0, on ? 2.0f : 0.0f);
        PcUiFocusBox(b, st.focus * in, st.shine, false);
        PcUiText(b.x + 18.0f, b.y + 10.0f, 24.0f, PcUiAlpha(on ? kPcUiWhite : kPcUiMuted, in), labels[k], kPcUiBold);
        if (st.activated && gV.list != k)
            ShowList(k, "its tab");
        x += w + 12.0f;
    }
}

/** One list row: the track and your place, the mode and the date, "Changed in X". */
void Row(const PcUiRect& row, const PcHubReplayRow& x, PcUiItemState& s, float in)
{
    bool sel = !strcmp(gV.sel, x.code);
    PcUiBox(row, PcUiAlpha(sel ? 0x30226AFFu : 0x10FFFFFFu, in), PcUiAlpha(sel ? 0x18226AFFu : 0x10FFFFFFu, in),
            false, -16.0f, sel ? PcUiAlpha(kPcUiOrange, in) : 0, sel ? 2.0f : 0.0f);
    PcUiFocusBox(row, s.focus * in, s.shine, false);
    const float lx = row.x + 18.0f, rx = row.x + row.w - 18.0f;
    char place[12] = "", mode[48], date[16], line[80];
    if (x.place > 0)
        Ordinal(x.place, place, sizeof place);
    float pw = place[0] ? PcUiText(rx, row.y + 8.0f, 26.0f, PcUiAlpha(x.place == 1 ? 0xFF3CC8F5u : kPcUiWhite, in),
                                   place, kPcUiAlignRight | kPcUiBold) : 0.0f;
    float ts = 23.0f;
    while (ts > 17.0f && PcUiTextWidth(ts, x.track.title) > rx - lx - pw - 16.0f)
        ts -= 1.0f;
    PcUiText(lx, row.y + 9.0f + (23.0f - ts) * 0.5f, ts, PcUiAlpha(kPcUiWhite, in), x.track.title, kPcUiBold);
    snprintf(line, sizeof line, "%s  -  %s", ModeShown(x.eventName, x.format, x.heats, mode, sizeof mode),
             DateShown(x.at, date, sizeof date));
    PcUiText(lx, row.y + 38.0f, 18.0f, PcUiAlpha(kPcUiMuted, in), line, 0);
    char chip[32] = "";
    unsigned int bg = kPcUiAmber, fg = 0xFF0B3A5Cu;     // (amber, dark text: why it can't play)
    if (x.plays == kPcHubPlaysNo)
        snprintf(chip, sizeof chip, "Changed in %s", x.changedIn[0] ? x.changedIn : "a new version");
    else if (!x.ready)
        snprintf(chip, sizeof chip, "Preparing");
    else if (x.saved && gV.list == kListRecent)
        snprintf(chip, sizeof chip, "Saved"), bg = 0x30FFFFFFu, fg = kPcUiInk;
    if (chip[0])
        PcHubUiBadge(rx - PcUiTextWidth(16.0f, chip) - 18.0f, row.y + 47.0f, chip, bg, fg, in);
}

/** The list (Recent or Saved) in @p r below @p top. */
void List(const PcUiRect& r, float top, float in)
{
    const PcHubReplays& l = PcHubGetReplays();
    const PcHubReadState& st = PcHubReplaysState();
    const float x = r.x + 18.0f, w = r.w - 36.0f;
    PcUiRect body = {r.x, top, r.w, r.y + r.h - top};
    gV.removeShown = false;
    if (!l.known && st.error) {
        const char* title = st.error == kPcHubUnreachable ? "Can't reach SSX 3 Online"
                            : st.error == kPcHubReplaysOff ? "Replays are off" : "Can't load your replays";
        Message(body, body.y + 0.5f * body.h - 90.0f, title, kPcUiAmber,
                st.error == kPcHubReplaysOff ? "" : st.text[0] ? st.text : PcHubErrorText(st.error), in);
        PcUiRect b = {r.x + 0.5f * r.w - 130.0f, body.y + 0.5f * body.h + 30.0f, 260.0f, 54.0f};
        if (st.error != kPcHubReplaysOff && PcHubUiButton("rt", b, "Try again", 0, "", true, in).activated)
            PcHubReplaysFetch(true);
        LogState(kLogList, "error");
        return;
    }
    if (!l.known) {
        PcUiSpinner(r.x + 0.5f * r.w, body.y + 0.5f * body.h, 22.0f);
        LogState(kLogList, "loading");
        return;
    }
    const PcHubReplayRow* rows = gV.list == kListSaved ? l.saved : l.recent;
    int n = gV.list == kListSaved ? l.savedCount : l.recentCount;
    if (!n) {
        Message(body, body.y + 0.5f * body.h - 40.0f, gV.list == kListSaved ? "No saved replays" : "No replays yet",
                kPcUiWhite, "", in);
        char line[48];
        snprintf(line, sizeof line, "%s: empty", gV.list == kListSaved ? "saved" : "recent");
        LogState(kLogList, line);
        return;
    }
    const float pitch = 82.0f;
    int fit = (int)((r.y + r.h - 18.0f - top) / pitch);
    fit = fit < 1 ? 1 : fit;
    if (gV.first > n - fit)
        gV.first = n - fit > 0 ? n - fit : 0;
    for (int j = 0; j < n; j++) {
        char id[8];
        snprintf(id, sizeof id, "r%d", j);
        bool visible = j >= gV.first && j < gV.first + fit;
        PcUiRect row = {x, top + (j - gV.first) * pitch, w, pitch - 10.0f};
        PcUiItemState s = PcUiItem(id, row, visible ? 0 : kPcUiNoPointer, "Select: show this replay.");
        if (s.focused && j < gV.first)
            gV.first = j;
        if (s.focused && j >= gV.first + fit)
            gV.first = j - fit + 1;
        if (s.activated)
            Select(rows[j].code, "the list");
        if (s.focused && gV.list == kListSaved) {
            gV.removeShown = true;
            snprintf(gV.removeCode, sizeof gV.removeCode, "%s", rows[j].code);
        }
        if (visible)
            Row(row, rows[j], s, in);
    }
    if (gV.first > 0)
        PcUiText(x + w, top - 24.0f, 17.0f, PcUiAlpha(kPcUiSmall, in), "more above", kPcUiAlignRight);
    if (gV.first + fit < n)
        PcUiText(x + w, r.y + r.h - 26.0f, 17.0f, PcUiAlpha(kPcUiSmall, in), "more below", kPcUiAlignRight);
    char line[64];
    snprintf(line, sizeof line, "%s: %d row(s)", gV.list == kListSaved ? "saved" : "recent", n);
    LogState(kLogList, line);
}

/** The replay's riders as a table from @p y in @p x .. @p x + @p w. @return the table's foot */
float Riders(const PcHubReplay& r, float x, float y, float w, float rowH, float in)
{
    for (int p = 0; p <= kPcHubSlots; p++)
        for (int i = 0; i < r.count; i++) {
            const PcHubReplayRider& s = r.riders[i];
            if (s.place != p && !(p == kPcHubSlots && (s.place <= 0 || s.place > kPcHubSlots)))
                continue;
            PcUiRect row = {x - 8.0f, y, w + 16.0f, rowH - 4.0f};
            if (s.you)
                PcUiBox(row, PcUiAlpha(0x40226AFFu, in), PcUiAlpha(0x10226AFFu, in), false, 0.0f,
                        PcUiAlpha(kPcUiOrange, in), 2.0f);
            char pl[8], val[24];
            snprintf(pl, sizeof pl, "%d", s.place);
            float cy = y + 0.5f * (rowH - 4.0f);
            PcUiText(x + 14.0f, cy - 15.0f, 26.0f, PcUiAlpha(kPcUiWhite, in), s.place > 0 ? pl : "-",
                     kPcUiAlignCentre | kPcUiBold);
            PcUiRect bar = {x + 34.0f, cy - 11.0f, 5.0f, 22.0f};
            PcUiBox(bar, PcHubUiSlotColour(s.slot, in), PcHubUiSlotColour(s.slot, in), false, 0.0f, 0, 0.0f);
            const char* nm = s.ai ? "AI rider" : s.deleted ? "Deleted rider" : s.name;
            float nx = x + 52.0f;
            float nw = PcUiText(nx, cy - 13.0f, 22.0f, PcUiAlpha(s.ai ? kPcUiSoft : kPcUiWhite, in), nm, kPcUiBold);
            float tx = nx + nw + 10.0f;
            if (s.character >= 0 && s.character < kPcHubCharacters)
                tx += 10.0f + PcUiText(tx, cy - 9.0f, 17.0f, PcUiAlpha(kPcUiMuted, in),
                                       PcHubCharacterName(s.character), 0);
            if (s.you)
                tx += 8.0f + PcHubUiBadge(tx, cy, "YOU", kPcUiWhite, 0xFF0C41C2u, in);
            if (s.autoRode && !s.ai)
                PcHubUiBadge(tx, cy, "AUTO", 0xFFFF8CB1u, 0xFF330F1Au, in);
            const char* v = s.dnf ? "DNF" : s.value < 0 ? "-" : PcHubRecordValue(s.value, r.time, val, sizeof val);
            PcUiText(x + w, cy - 13.0f, 22.0f, PcUiAlpha(kPcUiWhite, in), v, kPcUiAlignRight | kPcUiBold);
            y += rowH;
        }
    return y;
}

/** The replay picked, in @p r: its course, mode, date, riders; Watch, Save, Copy code (or why it can't play). */
void Detail(const PcUiRect& r, float in)
{
    const float pad = 26.0f;
    if (!gV.sel[0]) {
        Message(r, r.y + 0.5f * r.h - 20.0f, "No replay picked", kPcUiMuted, "", in);
        return;
    }
    const PcHubReplay* rp = PcHubGetReplay(gV.sel);
    const PcHubReadState& st = PcHubReplayState(gV.sel);
    Refresh(gV.sel, rp);
    char shown[12];
    PcHubReplayCodeShown(gV.sel, shown);
    if (!rp) {
        if (st.error) {
            Message(r, r.y + 0.5f * r.h - 60.0f, st.error == kPcHubReplayGone ? "No replay with that code" : shown,
                    kPcUiAmber, st.error == kPcHubReplayGone ? shown : st.text, in);
            char line[48];
            snprintf(line, sizeof line, "%s: %s", shown, st.error == kPcHubReplayGone ? "not found" : "error");
            LogState(kLogDetail, line);
        } else {
            PcUiSpinner(r.x + 0.5f * r.w, r.y + 0.5f * r.h, 22.0f);
        }
        return;
    }
    const bool narrow = r.w < 900.0f;
    const float art = narrow ? 150.0f : 196.0f;
    float x = r.x + pad, y = r.y + pad, w = r.w - 2.0f * pad;
    float uv[4];
    PcUiRect ar = {x, y, art, art};
    if (PcHubUiCoursePicture(rp->track.location, rp->track.pack >= 0 ? rp->track.engine : 0, uv)) {
        PcUiShadow(ar, PcUiAlpha(0x70000000u, in), 0.0f, 10.0f);
        PcUiImage(ar, uv, PcUiAlpha(kPcUiWhite, in), 0.0f, false);
    } else {
        PcUiBox(ar, PcUiAlpha(0xFFB0805Au, in), PcUiAlpha(0xFF50301Au, in), true, 0.0f, PcUiAlpha(0xFFFEFBF4u, in),
                3.0f);
    }
    float tx = x + art + 24.0f, tw = x + w - tx, ty = y + 2.0f;
    const char* pack = rp->track.pack >= 0 ? PcPacksName(rp->track.pack) : "SSX 3";
    float cw = PcUiTextWidth(17.0f, pack) + 20.0f;
    PcUiRect chip = {tx, ty, cw, 28.0f};
    PcUiBox(chip, PcUiAlpha(0xD11E1404u, in), PcUiAlpha(0xD11E1404u, in), false, 0.0f, 0, 0.0f);
    PcUiText(tx + 10.0f, ty + 4.0f, 17.0f, PcUiAlpha(kPcUiInk, in), pack, kPcUiBold);
    PcUiText(x + w, ty + 2.0f, 24.0f, PcUiAlpha(kPcUiMuted, in), shown, kPcUiAlignRight | kPcUiBold);
    ty += 40.0f;
    ty += PcUiTextWrap(tx, ty, tw, narrow ? 34.0f : 40.0f, PcUiAlpha(kPcUiWhite, in), rp->track.title, 0) + 4.0f;
    char mode[48], date[16], line[96];
    snprintf(line, sizeof line, "%s  -  %s", ModeShown(rp->eventName, rp->format, rp->heats, mode, sizeof mode),
             DateShown(rp->at, date, sizeof date));
    PcUiText(tx, ty, narrow ? 20.0f : 23.0f, PcUiAlpha(0xFFF2E6CFu, in), line, 0);
    // the riders
    float ry = y + art + 22.0f;
    const float footH = 54.0f, rowH = narrow ? 42.0f : 46.0f;
    float room = r.y + r.h - pad - footH - 20.0f - ry;
    float rh = rp->count > 0 && room / rp->count < rowH ? room / rp->count : rowH;
    Riders(*rp, x, ry, w, rh, in);
    // the foot: Watch (or why not), Save / Remove from Saved, Copy code
    char why[64];
    PcHubReplayWhyNot(*rp, why, sizeof why);
    bool opening = PcHubWatchOpening(rp->code) != 0;
    float fy = r.y + r.h - pad - footH, bx = x;
    PcUiRect wb = {bx, fy, narrow ? 200.0f : 240.0f, footH};
    PcUiItemState ws = PcHubUiButton("rw", wb, opening ? "Opening" : "Watch",
                                     why[0] || opening || PcHubWatching() ? kPcUiDisabled : 0,
                                     why[0] ? why : "Watch this replay.", true, in);
    if (ws.activated)
        PcHubWatchStart(rp->code, kPcHubWatchFromReplays);
    bx += wb.w + 14.0f;
    if (rp->canSave || rp->saved) {
        const char* label = rp->saved ? "Remove from Saved" : "Save";
        PcUiRect sb = {bx, fy, PcUiTextWidth(24.0f, label) + 60.0f, footH};
        bool busy = gSaveReq != 0;
        PcUiItemState ss = PcHubUiButton("rv", sb, label, busy ? kPcUiDisabled : 0,
                                         rp->saved ? "Remove it from your saved replays." : "Keep it in Saved.",
                                         false, in);
        if (ss.activated)
            Save(rp->code, !rp->saved);
        bx += sb.w + 14.0f;
    }
    PcUiRect cb = {bx, fy, PcUiTextWidth(24.0f, "Copy code") + 60.0f, footH};
    if (PcHubUiButton("ry", cb, "Copy code", 0, "Copy the code to the clipboard.", false, in).activated)
        CopyCode(rp->code);
    if (why[0]) {                   // why it can't play: beside the buttons where it fits, else above them
        bool beside = bx + cb.w + 18.0f + PcUiTextWidth(21.0f, why) <= x + w;
        PcUiText(x + w, beside ? fy + 15.0f : fy - 34.0f, 21.0f, PcUiAlpha(kPcUiAmber, in), why,
                 kPcUiAlignRight | kPcUiBold);
    }
    snprintf(line, sizeof line, "%s: %s, %s%s%s", shown, rp->track.title, why[0] ? why : "watchable",
             rp->saved ? ", saved" : "", rp->canSave ? "" : ", not yours");
    LogState(kLogDetail, line);
}

} // namespace

// ---- the watch (hubui.h) ----

const char* PcHubReplayWhyNot(const PcHubReplay& r, char* why, int size)
{
    why[0] = 0;
    int needs;
    if (!r.ready)
        snprintf(why, size, "Preparing");
    else if (r.plays == kPcHubPlaysNo)
        snprintf(why, size, "Changed in %s", r.changedIn[0] ? r.changedIn : "a new version");
    else if ((needs = CourseNeeds(r)) == kPcHubNeedsPack)
        snprintf(why, size, "Needs the %s pack", PcPacksName(r.track.pack));
    else if (needs == kPcHubNeedsUpdate)
        snprintf(why, size, "Update Track Packs to watch");
    else if (!PcNetHubArmed())
        snprintf(why, size, "Not available here");
    return why;
}

int PcHubWatchStart(const char* code, int from)
{
    const PcHubReplay* r = PcHubGetReplay(code);
    char why[64];
    if (!r || gW.step != kWatchIdle || PcHubRacing() || PcHubReplayWhyNot(*r, why, sizeof why)[0]) {
        HostLog("hub", "replays: no watch of %s (%s)", code, !r ? "no info" : gW.step ? "a watch is under way"
                : PcHubRacing() ? "a race is under way" : why);
        return 0;
    }
    const char* dir = CacheDir();
    if (!dir) {
        PcHubToastNow("The replay could not be saved on this PC.", kPcUiToneBad);
        return 0;
    }
    memset(&gW, 0, sizeof gW);
    snprintf(gW.code, sizeof gW.code, "%s", r->code);
    gW.from = from;
    gW.slot = gW.you = -1;
    for (int i = 0; i < r->count; i++)
        if (r->riders[i].you && !r->riders[i].ai)
            gW.slot = gW.you = r->riders[i].slot;
    char leaf[64];
    snprintf(leaf, sizeof leaf, "%s-%.12s.ssx3il", r->code, r->sha256);
    snprintf(gW.file, sizeof gW.file, "%s" SAVEFS_SEP "%s", dir, leaf);
    snprintf(gW.names, sizeof gW.names, "%s" SAVEFS_SEP "%s.names", dir, r->code);
    if (!WriteNames(*r, gW.names))
        gW.names[0] = 0;            // (the riders go by their slots)
    Prune(dir, leaf);
    SaveFsInfo info;
    bool have = SaveFsStat(gW.file, &info) && !info.isDir && info.size > 0 && (int)info.size == r->bytes;
    HostLog("hub", "replays: watch %.4s-%.4s (%s; the view starts on slot %d)", r->code, r->code + 4,
            have ? "in the cache" : "downloading", gW.slot);
    if (have) {
        Open();
    } else {
        gW.logReq = PcHubReplayDownload(r->code, gW.file);
        gW.step = gW.logReq > 0 ? kWatchLog : kWatchIdle;
    }
    if (from == kPcHubWatchFromLobby && gW.step != kWatchIdle)
        PcHubLobbyWatch(true);      // round ML: a match lobby's rider watching is out of its next vote until back
    return gW.step != kWatchIdle;
}

void PcHubWatchFrame(void)
{
    char text[kPcHubTextMax];
    switch (gW.step) {
    case kWatchLog: {
        int e = PcHubReplayAnswer(gW.logReq, text, sizeof text);
        if (e < 0)
            return;
        if (e) {
            char line[kPcHubTextMax + 40];
            snprintf(line, sizeof line, "Can't download the replay: %s", text[0] ? text : PcHubErrorText(e));
            Fail(line);
            return;
        }
        Open();
        break;
    }
    case kWatchOpen: {
        int st = PcNetHubReplayPoll();
        if (st == kPcNetHubFailed || st == kPcNetHubIdle) {
            snprintf(text, sizeof text, "%s", st == kPcNetHubFailed ? PcNetHubFailText() : "the view ended");
            HostLog("hub", "replays: the view of %.4s-%.4s is refused: %s", gW.code, gW.code + 4, text);
            PcNetHubReplayEnd();
            Fail(RefusalWords(text));
            return;
        }
        if (st != kPcNetHubLoad)
            return;
        if (!PcRaceFrontEndSubmit() || !PcHubStartGameModule()) {
            PcNetHubReplayEnd();
            Fail("The replay did not start.");
            return;
        }
        HostLog("hub", "replays: %.4s-%.4s: the game module loads the replay", gW.code, gW.code + 4);
        gW.step = kWatchRacing;
        gW.returning = true;
        break;
    }
    default:
        break;
    }
}

int PcHubWatching(void)
{
    return gW.step != kWatchIdle;
}

int PcHubWatchOpening(const char* code)
{
    return (gW.step == kWatchLog || gW.step == kWatchOpen) && code && !strcmp(code, gW.code);
}

int PcHubWatchReturning(void)
{
    return gW.returning;
}

int PcHubWatchRestarting(void)
{
    return gW.returning && PcNetHubReplayAgain();
}

const char* PcHubWatchBackText(void)
{
    return gW.from == kPcHubWatchFromLobby ? PcHubGetLobby().state != kPcHubLobbyNone ? "Back to the lobby"
                                                                                       : "Back to the results"
                                           : "Back to Replays";
}

int PcHubWatchCode(char* out, int size)
{
    if (gW.step == kWatchIdle || size < 10)
        return 0;
    char shown[12];
    snprintf(out, size, "%s", PcHubReplayCodeShown(gW.code, shown));
    return 1;
}

int PcHubWatchYouSlot(void)
{
    return gW.you;
}

void PcHubLobbyOpenLast(void)
{
    gLobbyLast = true;
}

/** pc/hub/hublobby.cpp: 1 once after PcHubLobbyOpenLast (the lobby's Last match view). */
int PcHubLobbyTakeOpenLast(void)
{
    bool was = gLobbyLast;
    gLobbyLast = false;
    return was ? 1 : 0;
}

int PcHubWatchReturn(struct cUIEngine* ui)
{
    if (!gW.returning || !ui)
        return 0;
    gW.returning = false;
    PcHubUpdate();                  // what came in during the view (the hub's events wait for a page)
    bool again = PcNetHubReplayAgain() != 0;
    int outcome = -1;
    if (again) {
        gW.step = kWatchOpen;       // the race loads again from the page's first frame (PcHubWatchFrame)
    } else {
        outcome = PcNetHubReplayEnd();
        gW.step = kWatchIdle;
        gW.opened = false;
        if (outcome == 7)
            PcHubToast("Replay stopped: the game changed in this version", kPcHubToastError, kPcUiToneInfo, 0,
                       "replay");
    }
    // (round ML: a match lobby gone during the watch, its next event started or the lobby closed: the Play tab, where
    // the hub's words wait (PcHubTakeLateNote); else the lobby screen, which tells the hub you are back: hublobby.cpp)
    bool lobby = gW.from == kPcHubWatchFromLobby
                 && (PcHubGetLobby().state != kPcHubLobbyNone
                     || (PcHubLastRaceShown() && !PcHubGetLastRace().matchmade));
    if (lobby && !again)
        PcHubLobbyOpenLast();
    ui->mStateStack.push(lobby ? PcHubNewLobby(ui, 0)
                               : PcHubNewHub(ui, gW.from == kPcHubWatchFromLobby ? 0 : kPcHubFocusReplays));
    if (!again) {
        PcFeMenuMusic("the hub");
        PcHubReturnOpened();        // the return screen dissolves over the page (pc/hub/hubreturn.cpp)
    }
    HostLog("hub", "back from replay %.4s-%.4s: %s; the %s", gW.code, gW.code + 4,
            again ? "watch again" : outcome == 7 ? "the race changed" : "left", lobby ? "lobby"
            : gW.from == kPcHubWatchFromLobby ? "Play tab (the match lobby is gone)" : "Replays tab");
    return 1;
}

// ---- the Replays tab (hubui.h) ----

int PcHubReplaysTab(const PcUiRect& area, float in, bool over)
{
    (void)over;
    if (!gV.opened) {
        gV.opened = true;
        gV.logged[0][0] = gV.logged[1][0] = 0;
        HostLog("hub", "ui: replays: open");
    }
    PcHubReplaysFetch(false);
    SaveFrame();
    const PcHubReplays& l = PcHubGetReplays();
    if (!gV.sel[0] && l.known) {    // the first look: the newest of the list shown
        const PcHubReplayRow* rows = gV.list == kListSaved ? l.saved : l.recent;
        int n = gV.list == kListSaved ? l.savedCount : l.recentCount;
        if (n)
            Select(rows[0].code, "the list's first");
    }
    const float gap = 20.0f;
    float lw = area.w >= 1600.0f ? 620.0f : 520.0f;
    PcUiRect left = {area.x, area.y, lw, area.h};
    PcUiRect right = {area.x + lw + gap, area.y, area.w - lw - gap, area.h};
    PcUiPanel(left, in);
    PcUiPanel(right, in);
    PcUiToastBottom(area.y + area.h - 26.0f - 54.0f - 14.0f);  // the toasts above the replay's buttons
    int ask = 0;
    if (CodeTile(left, in))
        ask = kPcHubReplaysKeyboard;
    ListTabs(left, left.y + 128.0f, in);
    List(left, left.y + 196.0f, in);
    Detail(right, in);
    char test[24];
    if (PcHubTestOpenArg("replay", test, sizeof test))     // SSX3_HUB_TEST's open:replay:CODE (frames)
        PcHubReplaysTyped(test);
    if (PcHubTestOpen("saved") && gV.list != kListSaved)
        ShowList(kListSaved, "SSX3_HUB_TEST");
    if (PcHubTestOpen("watch") && gV.sel[0])
        PcHubWatchStart(gV.sel, kPcHubWatchFromReplays);
    if (PcHubTestOpen("codekb"))
        ask = kPcHubReplaysKeyboard;
    if (!over && gV.removeShown && PcUiTake(kPcUiAlt))
        Save(gV.removeCode, false);
    return ask;
}

int PcHubReplaysPrompts(int* actions, const char** labels, int max)
{
    int n = 0;
    if (n < max)
        actions[n] = kPcUiConfirm, labels[n++] = "Select";
    if (gV.removeShown && n < max)
        actions[n] = kPcUiAlt, labels[n++] = "Remove";
    return n;
}

void PcHubReplaysTyped(const char* text)
{
    char code[kPcHubReplayCodeLen + 1];
    snprintf(gV.typed, sizeof gV.typed, "%s", text ? text : "");
    if (!PcHubReplayCodeFrom(gV.typed, code)) {
        PcHubToastNow("A replay code has eight letters and digits.", kPcUiToneBad);
        HostLog("hub", "ui: replays: not a code (%d characters)", (int)strlen(gV.typed));
        return;
    }
    snprintf(gV.typed, sizeof gV.typed, "%s", code);
    Select(code, "the code typed");
    PcHubReplayFetch(code, 0);
}

// ---- the Last match card's band (hubui.h) ----

float PcHubReplayBandHeight(const char* code)
{
    return code && code[0] ? kBandH : 0.0f;
}

void PcHubReplayBand(const PcUiRect& r, const char* code, float in, bool over)
{
    (void)over;
    if (!code || !code[0])
        return;
    const PcHubReplay* rp = PcHubGetReplay(code);
    Refresh(code, rp);
    SaveFrame();
    const PcHubReadState& st = PcHubReplayState(code);
    PcUiRect band = {r.x + 14.0f, r.y, r.w - 28.0f, kBandH - 10.0f};
    PcUiBox(band, PcUiAlpha(0x12FFFFFFu, in), PcUiAlpha(0x08FFFFFFu, in), false, -12.0f, 0, 0.0f);
    float x = band.x + 16.0f, cy = band.y + 0.5f * band.h;
    PcUiText(x, cy - 9.0f, 16.0f, PcUiAlpha(kPcUiSmall, in), "REPLAY", kPcUiBold);
    x += PcUiTextWidth(16.0f, "REPLAY") + 14.0f;
    char shown[12];
    x += PcUiText(x, cy - 14.0f, 26.0f, PcUiAlpha(kPcUiWhite, in), PcHubReplayCodeShown(code, shown), kPcUiBold);
    x += 14.0f;
    const float bh = 40.0f, by = cy - 0.5f * bh;
    PcUiRect cb = {x, by, PcUiTextWidth(20.0f, "Copy") + 40.0f, bh};
    if (PcHubUiButton("lrc", cb, "Copy", 0, "Copy the replay's code to the clipboard.", false, in).activated)
        CopyCode(code);
    // right: Save / Saved, Watch (Preparing until the log is in)
    char why[64] = "";
    bool gone = !rp && st.error == kPcHubReplayGone;
    if (rp)
        PcHubReplayWhyNot(*rp, why, sizeof why);
    bool opening = PcHubWatchOpening(code) != 0;
    const char* wl = opening ? "Opening" : !rp ? (gone ? "Gone" : "Preparing") : !rp->ready ? "Preparing" : "Watch";
    float ww = PcUiTextWidth(20.0f, wl) + 48.0f, rx = band.x + band.w - 10.0f;
    ww = ww < 150.0f ? 150.0f : ww;
    PcUiRect wb = {rx - ww, by, ww, bh};
    PcUiItemState ws = PcHubUiButton("lrw", wb, wl, !rp || why[0] || opening || PcHubWatching() ? kPcUiDisabled : 0,
                                     why[0] ? why : gone ? "No replay with that code." : "Watch this match's replay.",
                                     rp && !why[0], in);
    if (ws.activated)
        PcHubWatchStart(code, kPcHubWatchFromLobby);
    rx = wb.x - 10.0f;
    if (rp && (rp->canSave || rp->saved)) {
        const char* sl = rp->saved ? "Saved" : "Save";
        float sw = PcUiTextWidth(20.0f, sl) + 44.0f;
        sw = sw < 110.0f ? 110.0f : sw;
        PcUiRect sb = {rx - sw, by, sw, bh};
        PcUiItemState ss = PcHubUiButton("lrs", sb, sl, gSaveReq ? kPcUiDisabled : 0,
                                         rp->saved ? "Saved: Select removes it from your saved replays."
                                                   : "Keep it in your saved replays.", false, in);
        if (ss.activated)
            Save(code, !rp->saved);
        rx = sb.x - 10.0f;
    }
    if (why[0] && rp && rp->ready && PcUiTextWidth(18.0f, why) < rx - (cb.x + cb.w) - 20.0f)
        PcUiText(rx, cy - 10.0f, 18.0f, PcUiAlpha(kPcUiAmber, in), why, kPcUiAlignRight | kPcUiBold);
    char line[96];
    snprintf(line, sizeof line, "last match's replay %s: %s%s", shown, gone ? "gone" : !rp ? "asking" : !rp->ready
             ? "preparing" : why[0] ? why : "watchable", rp && rp->saved ? ", saved" : "");
    static char logged[96];
    if (strcmp(line, logged)) {
        snprintf(logged, sizeof logged, "%s", line);
        HostLog("hub", "ui: lobby: %s", line);
    }
}
