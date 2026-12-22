// pc/hub/hubrecords.cpp: the Records view on pc/ui (round LB3, fork issue #20; docs/online/LEADERBOARDS.md step L3,
// HUB.md section 41). Host build only.
//
// The hub's Records tab (pc/hub/hubplay.cpp) and the lobby's board sheet (pc/hub/hublobby.cpp: the Last match card's
// "#N") draw it. What it shows, read from the service's leaderboards (LEADERBOARDS.md section 9, through pc/hub's
// records model: PcHubRecordsFetch):
//   - the picker (left): Your bests, the peak (left / right), then that peak's tracks as the boards' index lists
//     them: the thumbnail (round HUI, fork issue #84: a Track Packs course's too, by its engine), the title, the
//     event (left / right on a track with two boards: Race | Backcountry), and your rank there ("#N", gold in the
//     top 3) or its riders. The pad's or the keys' focus picks a board once it rests a moment; Confirm or a click
//     picks it at once;
//   - the board (right): its name, the epoch (a small badge: the alpha's "Alpha"), the top 10 (rank, portrait, name,
//     character, the time as m:ss.cc on the game's clock or the score), your row in the Last match card's orange,
//     then the rows around yours when you are not in the top 10;
//   - your bests (right, from the picker's first row): your rank and value on every board you have run; Confirm on
//     one opens its board;
//   - round LE: a Showoff's run (the API's `format` showoff; it shares its event's Jam board) carries a small "1v1"
//     tag after its row's text, on a board and in your bests; the columns stay where they are; round K15 (HUB.md
//     77): an online career's run (the API's `career`) reads "Career", a co-op career's "Co-op", as on the website;
//   - the empty, loading and error states (no runs yet; only you; the service unreachable, with Try again).
// Rows are shown as the API gives them ("Deleted rider" included); round R3: a row with a rider's name opens their
// profile sheet (pc/hub/hubprofile.cpp; the screen hosting the view builds the sheet).
#include <stdio.h>
#include <string.h>
#include "hubui.h"
#include "hub.h"
#include "../tracks/packs.h"
#include "../ui/ui.h"
#include "../../host/plat/hostlog.h"

namespace {

enum { kTracksMax = 24, kSettleMs = 250 };

/** A track of the index: its boards (one, or two: a race and a jam) in the index's order. */
struct Track {
    int board[2];               ///< indexes into PcHubGetBoards().boards
    int count;
};

struct View {
    char board[kPcHubBoardIdMax];   ///< the board shown ("": none yet: the first of the peak once the index is in)
    bool bests;                     ///< your bests shown instead
    int peak;                       ///< the picker's peak (1-3)
    char pending[kPcHubBoardIdMax]; ///< the board the focus rests on ("*": your bests; "": none)
    unsigned int pendingAt;
    char focus[kPcHubBoardIdMax];   ///< the item to focus at the next build (a board id: its track's row; "": none)
    int firstBest;                  ///< the bests list's first row shown
    char logged[160];               ///< the last state logged (the tests read it)
    bool opened;
} gView;

/** The index's tracks of peak @p peak, in its order (boards of one location and type share a track). */
int Tracks(int peak, Track* out)
{
    const PcHubBoards& b = PcHubGetBoards();
    int n = 0;
    for (int i = 0; i < b.count; i++) {
        const PcHubBoardInfo& x = b.boards[i];
        if (x.peak != peak)
            continue;
        int t = 0;
        while (t < n && !(b.boards[out[t].board[0]].location == x.location
                          && b.boards[out[t].board[0]].type == x.type
                          && !strcmp(b.boards[out[t].board[0]].engine, x.engine)))     // (round TO: a pack's track)
            t++;
        if (t == n) {
            if (n == kTracksMax)
                continue;
            out[n].count = 0;
            n++;
        }
        if (out[t].count < 2)
            out[t].board[out[t].count++] = i;
    }
    return n;
}

/** The value column's width: the widest value a board shows (a time below an hour, a score of six digits). */
float ValueColumn()
{
    float a = PcUiTextWidth(23.0f, "999999 pts"), b = PcUiTextWidth(23.0f, "59:59.99");
    return a > b ? a : b;
}

/** The rank badge column's width: the widest badge ("#9999"; PcHubUiBadge's padding). */
float BadgeColumn()
{
    return PcUiTextWidth(16.0f, "#9999") + 18.0f;
}

/** @p r moved right by @p dx (a focused row's nudge). */
PcUiRect Nudge(const PcUiRect& r, float dx)
{
    PcUiRect s = {r.x + dx, r.y, r.w, r.h};
    return s;
}

/** The picker's item id of board @p b's track ("rk:" location, type; round TO: a Track Packs track's engine too). */
void TrackItemOf(const PcHubBoardInfo& b, char* out, int size)
{
    snprintf(out, size, "rk:%d.%d%s%s", b.location, b.type, b.engine[0] ? "." : "", b.engine);
}

/** The picker's item id of board @p id's track (either of a track's boards focuses it). */
void TrackItem(const char* id, char* out, int size)
{
    const PcHubBoardInfo* b = PcHubBoardInfoOf(id);
    if (b)
        TrackItemOf(*b, out, size);
    else
        snprintf(out, size, "rb");
}

/** Round TO: the picker's "peaks": SSX 3's three, then one per Track Pack (SSX (2000), SSX Tricky). */
const int kPeaks = kPcHubRecordsPackPeak + 1;

/** The picker's name of peak @p peak ("Peak 2"; round TO: "SSX Tricky", its Track Pack's boards) into @p out. */
const char* PeakName(int peak, char* out, int size)
{
    if (peak >= kPcHubRecordsPackPeak)
        snprintf(out, size, "%s", PcPacksName(peak - kPcHubRecordsPackPeak));
    else
        snprintf(out, size, "Peak %d", peak);
    return out;
}

/** Board @p b's event as its track's row names it: its name past the track's title ("Snow Jam - Race": "Race";
 *  "Peak 1 Jam": "Jam"), else the API's event name (round TO: a Track Packs board's, its name carrying its game). */
const char* EventLabel(const PcHubBoardInfo& b)
{
    if (b.pack >= 0)
        return b.eventName;
    size_t n = strlen(b.title);
    const char* rest = n && !strncmp(b.name, b.title, n) ? b.name + n : "";
    while (*rest == ' ' || *rest == '-')
        rest++;
    return rest[0] ? rest : b.eventName;
}

void Select(const char* board, const char* why)
{
    char id[kPcHubBoardIdMax];
    snprintf(id, sizeof id, "%s", board);       // (it may be gView.pending)
    gView.pending[0] = 0;
    if (!strcmp(id, "*")) {
        if (!gView.bests)
            HostLog("hub", "ui: records: your bests (%s)", why);
        gView.bests = true;
        return;
    }
    if (!gView.bests && !strcmp(gView.board, id))
        return;
    gView.bests = false;
    snprintf(gView.board, sizeof gView.board, "%s", id);
    const PcHubBoardInfo* b = PcHubBoardInfoOf(id);
    if (b)
        gView.peak = b->peak;
    HostLog("hub", "ui: records: board %s (%s)", id, why);
}

/** Logs @p line once (the view's state as the tests read it: hub_check's check_records_ui). */
void LogState(const char* line)
{
    if (!strcmp(line, gView.logged))
        return;
    snprintf(gView.logged, sizeof gView.logged, "%s", line);
    HostLog("hub", "ui: records: %s", line);
}

/** A message in the middle of @p r: a title and a line (the empty and error states). */
void Message(const PcUiRect& r, float y, const char* title, unsigned int colour, const char* body, float in)
{
    PcUiText(r.x + 0.5f * r.w, y, 30.0f, PcUiAlpha(colour, in), title, kPcUiAlignCentre | kPcUiBold);
    float w = r.w - 120.0f;
    PcUiTextWrap(r.x + 0.5f * r.w, y + 48.0f, w, 22.0f, PcUiAlpha(kPcUiMuted, in), body, kPcUiAlignCentre);
}

/** The error state in @p r for read state @p st: the words, Try again (id "rt"). @return 1 on Try again */
bool Error(const PcUiRect& r, const PcHubReadState& st, float in)
{
    const char* title = st.error == kPcHubUnreachable ? "Can't reach SSX 3 Online"
                        : st.error == kPcHubRecordsOff ? "Records are off" : "Can't load the records";
    const char* body = st.error == kPcHubUnreachable ? "Check your connection, then choose Try again."
                       : st.text[0] ? st.text : PcHubErrorText(st.error);
    float y = r.y + 0.5f * r.h - 110.0f;
    Message(r, y, title, kPcUiAmber, body, in);
    PcUiRect b = {r.x + 0.5f * r.w - 130.0f, y + 130.0f, 260.0f, 54.0f};
    PcUiItemState s = PcHubUiButton("rt", b, "Try again", 0, "Asks SSX 3 Online for the records again.", true, in);
    return s.activated;
}

/** A run's tag, as the website's (BoardText.Tag): round K15, "Career" or "Co-op" (an online career's event), else
 *  round LE's "1v1" of a Showoff's; 0: none. */
const char* TagOf(const PcHubRecordRow& row)
{
    return row.career == kPcHubRunCareer ? "Career" : row.career == kPcHubRunCoop ? "Co-op" : row.showoff ? "1v1" : 0;
}

/** Round LE: @p row's tag at (@p x, @p cy), discreet (the epoch badge's look). @return its width (0: none) */
float RowTag(const PcHubRecordRow& row, float x, float cy, float in)
{
    const char* tag = TagOf(row);
    return tag ? PcHubUiBadge(x, cy, tag, 0x40FFFFFFu, kPcUiInk, in) : 0.0f;
}

/**
 * One board row at @p y: rank, portrait, name, character, value (round LE: a Showoff's tag); yours highlighted. Round
 * R3: the row is item @p id: Select opens the rider's profile sheet (RANKED.md 6.4).
 */
void Row(const PcUiRect& r, float y, const PcHubRecordRow& row, bool time, float in, const char* id)
{
    const float x = r.x + 22.0f, w = r.w - 44.0f;
    PcUiRect line = {x - 8.0f, y, w + 16.0f, 36.0f};
    if (row.you)
        PcUiBox(line, PcUiAlpha(0x40226AFFu, in), PcUiAlpha(0x10226AFFu, in), false, 0.0f, PcUiAlpha(kPcUiOrange, in),
                2.0f);
    if (PcHubNameValid(row.name, 0, 0)) {
        PcUiItemState st = PcUiItem(id, line, 0, row.you ? "Select: your profile." : "Select: this rider's profile.");
        PcUiFocusBox(line, st.focus * in, st.shine, false);
        if (st.activated)
            PcHubProfileSheetOpen(row.you ? 0 : row.name, "the Records board");
    }
    char rk[12], val[24];
    snprintf(rk, sizeof rk, "%d", row.rank);
    PcUiText(x + 24.0f, y + 4.0f, 26.0f, PcUiAlpha(row.rank <= 3 ? 0xFF3CC8F5u : kPcUiWhite, in), rk,
             kPcUiAlignCentre | kPcUiBold);
    PcUiRect pic = {x + 60.0f, y + 2.0f, 64.0f, 32.0f};
    PcHubUiPortrait(pic, row.character >= 0 && row.character < kPcHubCharacters ? row.character : -1, false, in);
    float tx = x + 140.0f + PcUiText(x + 140.0f, y + 6.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), row.name, kPcUiBold);
    if (row.character >= 0 && row.character < kPcHubCharacters)
        tx += 10.0f + PcUiText(tx + 10.0f, y + 10.0f, 18.0f, PcUiAlpha(kPcUiMuted, in),
                               PcHubCharacterName(row.character), 0);
    RowTag(row, tx + 12.0f, y + 18.0f, in);     // round LE: after the row's text (the columns stay put)
    PcUiText(x + w, y + 6.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), PcHubRecordValue(row.value, time, val, sizeof val),
             kPcUiAlignRight | kPcUiBold);
}

/** The board panel: board @p id in @p r. */
void Board(const PcUiRect& r, const char* id, float in)
{
    const PcHubBoardInfo* info = PcHubBoardInfoOf(id);
    const PcHubReadState& st = PcHubRecordsState(kPcHubReadBoard, id);
    const PcHubBoard* b = PcHubGetBoard(id);
    const PcHubBoards& idx = PcHubGetBoards();
    const float x = r.x + 22.0f, w = r.w - 44.0f;
    float y = r.y + 18.0f;
    PcUiText(x, y, 30.0f, PcUiAlpha(kPcUiWhite, in), info ? info->name : id, kPcUiBold);
    float ew = 0.0f;
    if (idx.epochLabel[0]) {                    // the epoch, discreetly (the alpha's: "Alpha")
        ew = PcUiTextWidth(16.0f, idx.epochLabel) + 18.0f;
        PcHubUiBadge(x + w - ew, y + 16.0f, idx.epochLabel, 0x40FFFFFFu, kPcUiInk, in);
    }
    if (st.busy)
        PcUiSpinner(x + w - ew - 26.0f, y + 16.0f, 11.0f);
    bool time = info ? info->time : true;
    char sub[64];
    if (b && b->total > 0)
        snprintf(sub, sizeof sub, "%s  -  %d rider%s", time ? "Fastest times" : "Top scores", b->total,
                 b->total == 1 ? "" : "s");
    else
        snprintf(sub, sizeof sub, "%s", time ? "Fastest times" : "Top scores");
    PcUiText(x, y + 40.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), sub, 0);
    y = r.y + 96.0f;
    if (!b && st.error) {
        if (Error(r, st, in))
            PcHubRecordsFetch(kPcHubReadBoard, id, true);
        LogState("error");
        return;
    }
    if (!b) {
        PcUiSpinner(r.x + 0.5f * r.w, r.y + 0.5f * r.h, 22.0f);
        LogState("loading");
        return;
    }
    char log[160];
    if (b->total == 0) {
        Message(r, r.y + 0.5f * r.h - 60.0f, "No runs yet", kPcUiWhite,
                time ? "Race this track online to set its first time." : "Ride this event online to set its first "
                "score.", in);
        snprintf(log, sizeof log, "board %s: empty", id);
        LogState(log);
        return;
    }
    // the columns
    PcUiText(x + 24.0f, y, 16.0f, PcUiAlpha(kPcUiSmall, in), "RANK", kPcUiAlignCentre | kPcUiBold);
    PcUiText(x + 140.0f, y, 16.0f, PcUiAlpha(kPcUiSmall, in), "RIDER", kPcUiBold);
    PcUiText(x + w, y, 16.0f, PcUiAlpha(kPcUiSmall, in), time ? "TIME" : "SCORE", kPcUiAlignRight | kPcUiBold);
    y += 28.0f;
    bool youTop = false;
    int tagged = 0, career = 0;                 // round LE: the top's Showoff runs; K15: careers' (the log's)
    for (int i = 0; i < b->count; i++) {
        char rid[8];
        snprintf(rid, sizeof rid, "rr%d", i);
        Row(r, y, b->rows[i], time, in, rid);
        youTop = youTop || b->rows[i].you;
        tagged += b->rows[i].showoff;
        career += b->rows[i].career != 0;
        y += 37.0f;
    }
    y += 10.0f;
    int last = b->count ? b->rows[b->count - 1].rank : 0;
    int shown = 0;
    if (!b->hasYou) {
        PcUiText(x, y + 4.0f, 21.0f, PcUiAlpha(kPcUiMuted, in), "You have no run on this board yet.", 0);
    } else if (youTop && b->total == 1) {
        PcUiText(x, y + 4.0f, 21.0f, PcUiAlpha(kPcUiMuted, in), "Only your run so far.", 0);
    } else if (!youTop) {                       // the rows around yours, below the top
        PcUiRect sep = {x, y + 2.0f, w, 2.0f};
        PcUiBox(sep, PcUiAlpha(0x30FFFFFFu, in), PcUiAlpha(0x30FFFFFFu, in), false, 0.0f, 0, 0.0f);
        PcUiText(x, y + 10.0f, 16.0f, PcUiAlpha(kPcUiSmall, in), "AROUND YOU", kPcUiBold);
        y += 36.0f;
        for (int i = 0; i < b->aroundCount; i++) {
            if (b->around[i].rank <= last && !b->around[i].you)
                continue;                       // already in the top
            char rid[8];
            snprintf(rid, sizeof rid, "ra%d", i);
            Row(r, y, b->around[i], time, in, rid);
            y += 37.0f;
            shown++;
        }
    }
    char you[24] = "no row of yours";
    if (b->hasYou)
        snprintf(you, sizeof you, "you #%d", b->you.rank);
    int n = snprintf(log, sizeof log, "board %s: %d of %d rows, %d around, %s", id, b->count, b->total, shown, you);
    if (tagged && n > 0 && n < (int)sizeof log)
        n += snprintf(log + n, sizeof log - (size_t)n, ", %d 1v1", tagged);
    if (career && n > 0 && n < (int)sizeof log)
        snprintf(log + n, sizeof log - (size_t)n, ", %d career", career);
    LogState(log);
}

/** Your bests in @p r: one focusable row each ("bN"); Confirm opens its board. */
void Bests(const PcUiRect& r, float in)
{
    const PcHubReadState& st = PcHubRecordsState(kPcHubReadBests, 0);
    const PcHubBests& bs = PcHubGetBests();
    const float x = r.x + 22.0f, w = r.w - 44.0f;
    PcUiText(x, r.y + 18.0f, 30.0f, PcUiAlpha(kPcUiWhite, in), "Your bests", kPcUiBold);
    if (st.busy)
        PcUiSpinner(x + w - 12.0f, r.y + 34.0f, 11.0f);
    if (!bs.known && st.error) {
        if (Error(r, st, in))
            PcHubRecordsFetch(kPcHubReadBests, 0, true);
        LogState("bests: error");
        return;
    }
    if (!bs.known) {
        PcUiSpinner(r.x + 0.5f * r.w, r.y + 0.5f * r.h, 22.0f);
        LogState("bests: loading");
        return;
    }
    char sub[48];
    snprintf(sub, sizeof sub, "Your rank and best on %d board%s", bs.count, bs.count == 1 ? "" : "s");
    PcUiText(x, r.y + 58.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), bs.count ? sub : "Your online runs", 0);
    if (!bs.count) {
        Message(r, r.y + 0.5f * r.h - 60.0f, "No runs yet", kPcUiWhite,
                "Finish an online event and your best on its board shows here.", in);
        LogState("bests: empty");
        return;
    }
    // the boards in the index's order (the picker's); a list that scrolls with the focus
    const PcHubBoards& idx = PcHubGetBoards();
    int order[kPcHubBoardsMax], n = 0;
    for (int i = 0; i < idx.count && n < kPcHubBoardsMax; i++)
        for (int k = 0; k < bs.count; k++)
            if (!strcmp(bs.bests[k].board, idx.boards[i].id))
                order[n++] = k;
    for (int k = 0; k < bs.count && n < kPcHubBoardsMax; k++)    // a board the index no longer lists: last
        if (!PcHubBoardInfoOf(bs.bests[k].board))
            order[n++] = k;
    const float top = r.y + 100.0f, pitch = 54.0f;
    int fit = (int)((r.y + r.h - 16.0f - top) / pitch);
    for (int j = 0; j < n; j++) {
        char id[8];
        snprintf(id, sizeof id, "b%d", j);
        const PcHubBest& be = bs.bests[order[j]];
        const PcHubBoardInfo* info = PcHubBoardInfoOf(be.board);
        bool visible = j >= gView.firstBest && j < gView.firstBest + fit;
        PcUiRect row = {x - 8.0f, top + (j - gView.firstBest) * pitch, w + 16.0f, pitch - 6.0f};
        PcUiItemState s = PcUiItem(id, row, visible ? 0 : kPcUiNoPointer, "Opens this board.");
        if (s.focused && j < gView.firstBest)
            gView.firstBest = j;
        if (s.focused && j >= gView.firstBest + fit)
            gView.firstBest = j - fit + 1;
        if (s.activated && info) {
            Select(be.board, "your bests");
            snprintf(gView.focus, sizeof gView.focus, "%s", be.board);
        }
        if (!visible)
            continue;
        // a table's row: no focus nudge, so its columns stay put on the focused row too
        PcUiBox(row, PcUiAlpha(0x10FFFFFFu, in), PcUiAlpha(0x10FFFFFFu, in), false, -16.0f, 0, 0.0f);
        PcUiFocusBox(row, s.focus * in, s.shine, false);
        char rk[12], val[24], riders[24];
        snprintf(rk, sizeof rk, "#%d", be.row.rank);
        const float cy = row.y + row.h * 0.5f, bx = row.x + 14.0f;
        PcHubUiBadge(bx, cy, rk, be.row.rank <= 3 ? 0xFF3CC8F5u : kPcUiMuted, 0xFF50350Bu, in);
        float nx = bx + BadgeColumn() + 14.0f;
        nx += PcUiText(nx, row.y + 10.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), info ? info->name : be.board, kPcUiBold);
        RowTag(be.row, nx + 12.0f, cy, in);     // round LE: after the board's name (the columns stay put)
        bool time = info ? info->time : true;
        const float vx = row.x + row.w - 14.0f;        // the value's column, right-aligned, as wide as the widest
        PcUiText(vx, row.y + 10.0f, 23.0f, PcUiAlpha(kPcUiWhite, in),
                 PcHubRecordValue(be.row.value, time, val, sizeof val), kPcUiAlignRight | kPcUiBold);
        snprintf(riders, sizeof riders, "of %d", be.entries);
        PcUiText(vx - ValueColumn() - 28.0f, row.y + 13.0f, 19.0f, PcUiAlpha(kPcUiMuted, in), riders,
                 kPcUiAlignRight);
    }
    if (gView.firstBest > 0)
        PcUiText(x + w, top - 26.0f, 18.0f, PcUiAlpha(kPcUiSmall, in), "more above", kPcUiAlignRight);
    if (gView.firstBest + fit < n)
        PcUiText(x + w, r.y + r.h - 30.0f, 18.0f, PcUiAlpha(kPcUiSmall, in), "more below", kPcUiAlignRight);
    int tagged = 0;                             // round LE: your bests set in a Showoff (the log's "K 1v1")
    int career = 0;                             // round K15: ... or in an online career
    for (int j = 0; j < n; j++) {
        tagged += bs.bests[order[j]].row.showoff;
        career += bs.bests[order[j]].row.career != 0;
    }
    char log[64];
    int k = snprintf(log, sizeof log, "bests: %d board(s)", n);
    if (tagged)
        k += snprintf(log + k, sizeof log - (size_t)k, ", %d 1v1", tagged);
    if (career)
        snprintf(log + k, sizeof log - (size_t)k, ", %d career", career);
    LogState(log);
}

/** The picker in @p r: Your bests, the peak, the peak's tracks. */
void Picker(const PcUiRect& r, float in)
{
    const PcHubBoards& idx = PcHubGetBoards();
    const float x = r.x + 18.0f, w = r.w - 36.0f;
    const bool nav = PcUiFocusMoved() != 0;
    float y = r.y + 18.0f;
    // Your bests
    PcUiRect rb = {x, y, w, 58.0f};
    PcUiItemState s = PcUiItem("rb", rb, 0, "Your rank and best on every board you have run.");
    PcUiRect sh = Nudge(rb, 6.0f * s.focus);
    unsigned int on = gView.bests ? 0x30226AFFu : 0x10FFFFFFu;
    PcUiBox(sh, PcUiAlpha(on, in), PcUiAlpha(on, in), false, -16.0f, gView.bests ? PcUiAlpha(kPcUiOrange, in) : 0,
            gView.bests ? 2.0f : 0.0f);
    PcUiFocusBox(sh, s.focus * in, s.shine, false);
    PcUiText(sh.x + 20.0f, sh.y + 15.0f, 26.0f, PcUiAlpha(kPcUiWhite, in), "Your bests", kPcUiBold);
    if (PcHubGetBests().known) {
        char c[8];
        snprintf(c, sizeof c, "%d", PcHubGetBests().count);
        PcUiText(sh.x + sh.w - 20.0f, sh.y + 15.0f, 26.0f, PcUiAlpha(kPcUiMuted, in), c, kPcUiAlignRight | kPcUiBold);
    }
    if (s.activated)
        Select("*", "picked");
    else if (s.focused && nav)
        snprintf(gView.pending, sizeof gView.pending, "*"), gView.pendingAt = PcUiNowMs();
    y += 68.0f;
    // the peak
    Track tracks[kTracksMax];
    PcUiRect rp = {x, y, w, 58.0f};
    s = PcUiItem("rp", rp, kPcUiFlip, "Left / right: the peak, or a Track Pack.");
    if (s.flip || s.activated) {
        // round TO: past Peak 3, each Track Pack that has boards (SSX (2000), SSX Tricky)
        for (int k = 0; k < kPeaks; k++) {
            gView.peak = (gView.peak - 1 + (s.flip ? s.flip : 1) + kPeaks) % kPeaks + 1;
            if (gView.peak < kPcHubRecordsPackPeak || Tracks(gView.peak, tracks))
                break;
        }
        int n = Tracks(gView.peak, tracks);
        if (n)          // the peak's first board follows once the focus rests
            snprintf(gView.pending, sizeof gView.pending, "%s", idx.boards[tracks[0].board[0]].id),
                gView.pendingAt = PcUiNowMs();
    }
    sh = Nudge(rp, 6.0f * s.focus);
    PcUiBox(sh, PcUiAlpha(0x10FFFFFFu, in), PcUiAlpha(0x10FFFFFFu, in), false, -16.0f, 0, 0.0f);
    PcUiFocusBox(sh, s.focus * in, s.shine, false);
    char peak[32];
    PeakName(gView.peak, peak, sizeof peak);
    PcUiText(sh.x + 0.5f * sh.w, sh.y + 15.0f, 26.0f, PcUiAlpha(kPcUiWhite, in), peak, kPcUiAlignCentre | kPcUiBold);
    PcUiText(sh.x + 24.0f, sh.y + 15.0f, 26.0f, PcUiAlpha(0xCCFFFFFFu, in), "<", kPcUiAlignCentre);
    PcUiText(sh.x + sh.w - 24.0f, sh.y + 15.0f, 26.0f, PcUiAlpha(0xCCFFFFFFu, in), ">", kPcUiAlignCentre);
    y += 76.0f;
    // the tracks
    int n = Tracks(gView.peak, tracks);
    const float pitch = n > 0 ? ((r.y + r.h - 14.0f - y) / n < 84.0f ? (r.y + r.h - 14.0f - y) / n : 84.0f) : 84.0f;
    for (int t = 0; t < n; t++) {
        const Track& tr = tracks[t];
        int cur = 0;                            // the track's board shown, else its first
        for (int k = 0; k < tr.count; k++)
            if (!gView.bests && !strcmp(idx.boards[tr.board[k]].id, gView.board))
                cur = k;
        const PcHubBoardInfo& b = idx.boards[tr.board[cur]];
        char id[32];
        TrackItemOf(b, id, sizeof id);
        PcUiRect row = {x, y, w, pitch - 8.0f};
        s = PcUiItem(id, row, tr.count > 1 ? kPcUiFlip : 0,
                     tr.count > 1 ? "Left / right: the event." : "Shows this board.");
        if (s.flip && tr.count > 1) {
            cur = (cur + 1) % tr.count;         // two boards: either way flips
            Select(idx.boards[tr.board[cur]].id, "the event");
        } else if (s.activated) {
            Select(b.id, "picked");
        } else if (s.focused && nav) {
            snprintf(gView.pending, sizeof gView.pending, "%s", b.id);
            gView.pendingAt = PcUiNowMs();
        }
        const PcHubBoardInfo& bb = idx.boards[tr.board[cur]];
        bool sel = !gView.bests && !strcmp(bb.id, gView.board);
        sh = Nudge(row, 6.0f * s.focus);
        unsigned int fill = sel ? 0x30226AFFu : 0x10FFFFFFu;
        PcUiBox(sh, PcUiAlpha(fill, in), PcUiAlpha(fill, in), false, -16.0f, sel ? PcUiAlpha(kPcUiOrange, in) : 0,
                sel ? 2.0f : 0.0f);
        PcUiFocusBox(sh, s.focus * in, s.shine, false);
        float th = sh.h - 12.0f, uv[4];
        PcUiRect pic = {sh.x + 6.0f, sh.y + 6.0f, th, th};
        // round HUI (fork issue #84): a Track Packs board's picture is its course's thumbnail (made on this PC from
        // the player's disc, keyed by its engine: location 22 has no course picture), as the track browser's card
        if (bb.engine[0] ? PcUiThumbImage(bb.engine, uv, 0) : PcUiCourseThumb(bb.location, uv))
            PcUiImage(pic, uv, PcUiAlpha(kPcUiWhite, in), 0.0f, false);
        else
            PcUiBox(pic, PcUiAlpha(0xFFB0805Au, in), PcUiAlpha(0xFF50301Au, in), true, 0.0f, 0, 0.0f);
        float tx = pic.x + th + 14.0f;
        PcUiText(tx, sh.y + 0.5f * sh.h - 26.0f, 24.0f, PcUiAlpha(kPcUiWhite, in), bb.title, kPcUiBold);
        float ex = tx;                          // the event (two: both, the shown one lit)
        for (int k = 0; k < tr.count; k++) {
            const PcHubBoardInfo& e = idx.boards[tr.board[k]];
            bool lit = tr.count == 1 || k == cur;
            if (k)
                ex += PcUiText(ex, sh.y + 0.5f * sh.h + 2.0f, 19.0f, PcUiAlpha(kPcUiSmall, in), "|", 0) + 8.0f;
            ex += PcUiText(ex, sh.y + 0.5f * sh.h + 2.0f, 19.0f, PcUiAlpha(lit ? kPcUiLime : kPcUiSmall, in),
                           EventLabel(e), lit ? kPcUiBold : 0) + 8.0f;
        }
        const PcHubBest* best = PcHubBestOf(bb.id);
        const float rx = row.x + row.w - 14.0f;     // the rank column: right-aligned, not nudged with the focus
        if (best) {                             // your rank there, gold in the top 3 (the Last match card's badge)
            char rk[12];
            snprintf(rk, sizeof rk, "#%d", best->row.rank);
            float bw = PcUiTextWidth(16.0f, rk) + 18.0f;
            PcHubUiBadge(rx - bw, sh.y + 0.5f * sh.h, rk, best->row.rank <= 3 ? 0xFF3CC8F5u : kPcUiMuted,
                         0xFF50350Bu, in);
        } else {
            char c[24];
            if (bb.entries)
                snprintf(c, sizeof c, "%d rider%s", bb.entries, bb.entries == 1 ? "" : "s");
            else
                snprintf(c, sizeof c, "No runs");
            PcUiText(rx, sh.y + 0.5f * sh.h - 11.0f, 19.0f, PcUiAlpha(kPcUiMuted, in), c, kPcUiAlignRight);
        }
        y += pitch;
    }
}

} // namespace

void PcHubRecordsOpen(const char* board, bool bests)
{
    gView.opened = true;
    gView.pending[0] = gView.logged[0] = 0;
    gView.firstBest = 0;
    if (bests) {
        gView.bests = true;
        snprintf(gView.focus, sizeof gView.focus, "rb");
    } else if (board && board[0]) {
        gView.bests = false;
        snprintf(gView.board, sizeof gView.board, "%s", board);
        const PcHubBoardInfo* b = PcHubBoardInfoOf(board);
        gView.peak = b ? b->peak : gView.peak;
        snprintf(gView.focus, sizeof gView.focus, "%s", board);
    } else if (!gView.bests && gView.board[0]) {
        snprintf(gView.focus, sizeof gView.focus, "%s", gView.board);
    } else {
        snprintf(gView.focus, sizeof gView.focus, "rb");
    }
    HostLog("hub", "ui: records: open (%s)", gView.bests ? "your bests" : gView.board[0] ? gView.board : "first");
}

void PcHubRecordsBuild(const PcUiRect& area, float in, bool picker)
{
    if (!gView.opened)
        PcHubRecordsOpen(0, false);
    if (gView.peak < 1 || gView.peak > kPeaks)
        gView.peak = 1;
    PcHubRecordsFetch(kPcHubReadBoards, 0, false);      // what it shows (each read keeps its own minute)
    PcHubRecordsFetch(kPcHubReadBests, 0, false);
    const PcHubBoards& idx = PcHubGetBoards();
    const PcHubReadState& ist = PcHubRecordsState(kPcHubReadBoards, 0);
    if (!gView.board[0] && idx.count) {                 // the first look: the peak's first board, focused
        Track tracks[kTracksMax];
        if (Tracks(gView.peak, tracks))
            snprintf(gView.board, sizeof gView.board, "%s", idx.boards[tracks[0].board[0]].id);
        if (!gView.bests)
            snprintf(gView.focus, sizeof gView.focus, "%s", gView.board);
    }
    if (gView.pending[0] && PcUiNowMs() - gView.pendingAt >= (unsigned int)kSettleMs)
        Select(gView.pending, "the focus rested");
    if (!gView.bests && gView.board[0])
        PcHubRecordsFetch(kPcHubReadBoard, gView.board, false);
    const float gap = 20.0f;
    float pw = !picker ? 0.0f : area.w >= 1600.0f ? 560.0f : 470.0f;
    PcUiRect left = {area.x, area.y, pw, area.h};
    PcUiRect right = {area.x + (picker ? pw + gap : 0.0f), area.y, area.w - (picker ? pw + gap : 0.0f), area.h};
    if (!idx.known) {                                   // the index first: the picker comes from it
        PcUiPanel(area, in);
        if (ist.error) {
            if (Error(area, ist, in))
                PcHubRecordsFetch(kPcHubReadBoards, 0, true);
            LogState("error");
        } else {
            PcUiSpinner(area.x + 0.5f * area.w, area.y + 0.5f * area.h, 22.0f);
            LogState("loading");
        }
        return;
    }
    if (gView.focus[0] && picker) {                     // (once the picker's rows exist)
        char item[16];
        if (strcmp(gView.focus, "rb"))
            TrackItem(gView.focus, item, sizeof item);
        PcUiFocus(strcmp(gView.focus, "rb") ? item : "rb");
        gView.focus[0] = 0;
    }
    if (picker) {
        PcUiPanel(left, in);
        Picker(left, in);
    }
    PcUiPanel(right, in);
    if (gView.bests && picker)
        Bests(right, in);
    else if (gView.board[0])
        Board(right, gView.board, in);
}

int PcHubRecordsPrompts(int* actions, const char** labels, int max)
{
    int n = 0;
    if (n < max)
        actions[n] = kPcUiConfirm, labels[n++] = "Select";
    return n;
}
