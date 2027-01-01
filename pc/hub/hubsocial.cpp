// pc/hub/hubsocial.cpp: friends, parties and invites on pc/ui (round S3; docs/online/SOCIAL.md 6, HUB.md section 55).
// Host build only.
//
// The views of pc/hub's social model (hub.cpp: PcHubGetSocial, PcHubGetParty, PcHubGetRecent), drawn by the screens
// that host them:
//   - the hub's Friends tab (hubplay.cpp; SOCIAL.md 6.1): a list on the left (Invites, Requests, Online with the
//     joinable first, Offline, then the tools: Add friend, Recent riders, Sent, Blocked, Settings) and a card on the
//     right (the focused row's rider, presence and buttons). Confirm does the row's primary (Join, Accept, Invite,
//     Profile), Alt the second (Invite to party, Decline), Option a small action sheet;
//   - the Play tab's party card (6.2) and invite banner (6.3), and the party's riders for the hero shot;
//   - the social overlays every host draws after its own sheets (PcHubSocialOverlays): the Friends tab's sheets
//     (Recent riders, Sent, Blocked, Settings), the action sheets (a friend's, a party member's, a lobby rider's),
//     the lobby's "Invite a friend" sheet and the confirm dialogs (Remove friend, Block, Leave party);
//   - the profile sheet's row of social buttons (Add friend / Accept / Friends / Request sent, Invite to party,
//     Block / Unblock).
// Each state is logged once ("ui: friends: ...") for the tests. Nothing here draws while racing (the hub's pages are
// not up then).
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "hubui.h"
#include "hub.h"
#include "hubach.h"
#include "../ui/ui.h"
#include "../../host/plat/hostlog.h"

namespace {

/** The Friends tab's list entries. */
enum EntryKind { kEntHeader = 0, kEntInvite, kEntRequest, kEntFriend, kEntTool };
enum Tool { kToolAdd = 0, kToolRecent, kToolSent, kToolBlocked, kToolSettings, kTools };
struct Entry {
    int kind;
    int index;                      ///< into the snapshot's invites, in, friends (sorted), or the Tool
    const char* header;
};
enum { kEntriesMax = 2 * kPcHubInvitesMax + kPcHubRequestsInMax + kPcHubFriendsMax + kTools + 6 };

Entry Ent(int kind, int index, const char* header)
{
    Entry e;
    e.kind = kind, e.index = index, e.header = header;
    return e;
}

/** The overlays (one at a time) and the dialogs. */
enum Overlay { kOvNone = 0, kOvRecent, kOvSent, kOvBlocked, kOvSettings, kOvActions, kOvInvite };
enum Confirm { kCfNone = 0, kCfRemove, kCfBlock, kCfLeave, kCfKick };

struct State {
    int overlay;
    int confirm;
    char name[kPcHubNameMax];       ///< the rider the action sheet or the dialog is about
    unsigned int actions;           ///< the action sheet's items (1 << PcHubSocialAct)
    int taken;                      ///< an action the host acts on itself (Remove from the lobby), once
    int firstRow;                   ///< the Friends list's first row shown
    int overlayRow;                 ///< an overlay list's first row
    int focus;                      ///< the Friends list's focused entry
    bool keyboard;                  ///< Add friend's keyboard asked for
};
State gS = {0, 0, "", 0u, -1, 0, 0, 0, false};
/** Each view's state as last logged (one line per view, so two views on one screen don't take turns). */
enum LogSlot { kLogTab = 0, kLogSheet, kLogCard, kLogBanner, kLogButtons, kLogSlots };
char gLogged[kLogSlots][160];

const char* const kToolNames[kTools] = {"Add friend", "Recent riders", "Sent", "Blocked", "Settings"};
const char* const kActNames[kPcHubSocialActs] = {"Profile", "Make spectator", "Make rider", "Remove from the lobby",
                                                 "Invite to party", "Invite to the lobby", "Add friend",
                                                 "Accept friend request", "Remove friend", "Block", "Unblock",
                                                 "Make leader", "Remove from the party", "Close"};

void Log(int slot, const char* fmt, const char* a, const char* b)
{
    char line[160];
    snprintf(line, sizeof line, fmt, a ? a : "", b ? b : "");
    if (strcmp(line, gLogged[slot]) != 0) {
        snprintf(gLogged[slot], sizeof gLogged[slot], "%s", line);
        HostLog("hub", "ui: friends: %s", line);
    }
}

/** A small button: focusable @p id in @p r, its label at @p size; @p primary in the blue. @return its state */
PcUiItemState Button(const char* id, const PcUiRect& r, const char* text, float size, int flags, const char* help,
                     bool primary, float in)
{
    PcUiItemState st = PcUiItem(id, r, flags, help);
    bool dis = (flags & kPcUiDisabled) != 0;
    float al = in * (dis ? 0.5f : 1.0f);
    PcUiRect shown = {r.x + 4.0f * st.focus, r.y, r.w, r.h};
    if (primary && !dis)
        PcUiBox(shown, PcUiAlpha(0xFF3886FFu, al), PcUiAlpha(0xFF0F53E9u, al), true, -12.0f, 0, 0.0f);
    else
        PcUiPanel(shown, al);
    PcUiFocusBox(shown, st.focus * in, st.shine, dis);
    PcUiText(shown.x + 0.5f * r.w, shown.y + 0.5f * r.h - 0.5f * size - 1.0f, size, PcUiAlpha(kPcUiWhite, al), text,
             kPcUiAlignCentre | kPcUiBold);
    return st;
}

/** The friends in the list's order: online (joinable first, then hub, searching, lobby, racing), then offline. */
int Sorted(const PcHubSocial& s, int* idx)
{
    static const int kRank[5] = {9, 1, 2, 3, 4};    // offline last
    int n = s.friendCount;
    for (int i = 0; i < n; i++)
        idx[i] = i;
    for (int i = 1; i < n; i++) {
        int k = idx[i], j = i - 1;
        const PcHubFriend& b = s.friends[k];
        int rb = b.presence.joinable ? 0 : kRank[b.presence.state % 5];
        for (; j >= 0; j--) {
            const PcHubFriend& a = s.friends[idx[j]];
            int ra = a.presence.joinable ? 0 : kRank[a.presence.state % 5];
            if (ra < rb || (ra == rb && strcasecmp(a.name, b.name) <= 0))
                break;
            idx[j + 1] = idx[j];
        }
        idx[j + 1] = k;
    }
    return n;
}

/** The Friends tab's list: headers, invites, requests, friends, tools. @return how many entries */
int Entries(const PcHubSocial& s, const int* sorted, Entry* out)
{
    int n = 0;
    if (s.inviteCount) {
        out[n++] = Ent(kEntHeader, 0, "INVITES");
        for (int i = 0; i < s.inviteCount; i++)
            out[n++] = Ent(kEntInvite, i, 0);
    }
    if (s.inCount) {
        out[n++] = Ent(kEntHeader, 0, "REQUESTS");
        for (int i = 0; i < s.inCount; i++)
            out[n++] = Ent(kEntRequest, i, 0);
    }
    int online = 0;
    for (int i = 0; i < s.friendCount; i++)
        online += s.friends[i].presence.state != kPcHubPresOffline;
    if (online) {
        out[n++] = Ent(kEntHeader, online, "ONLINE");
        for (int i = 0; i < online; i++)
            out[n++] = Ent(kEntFriend, sorted[i], 0);
    }
    if (s.friendCount > online) {
        out[n++] = Ent(kEntHeader, s.friendCount - online, "OFFLINE");
        for (int i = online; i < s.friendCount; i++)
            out[n++] = Ent(kEntFriend, sorted[i], 0);
    }
    out[n++] = Ent(kEntHeader, 0, "FRIENDS");
    for (int t = 0; t < kTools; t++)
        out[n++] = Ent(kEntTool, t, 0);
    return n;
}

/** Whether friend @p f can be invited to your party now (online, not in it, not invited, room, you may invite). */
bool CanInvite(const PcHubFriend& f, const char** why)
{
    const PcHubParty& p = PcHubGetParty();
    *why = "";
    if (f.presence.state == kPcHubPresOffline)
        *why = "Invite friends who are online.";
    else if (f.presence.state == kPcHubPresRacing)
        *why = "Their event is under way.";
    else if (f.inParty)
        *why = "Already in your party.";
    else if (f.invited)
        *why = "Invited: waiting for them.";
    else if (PcHubInParty() && !PcHubPartyLeader())
        *why = "Your party leader invites.";
    else if (p.in && p.count >= kPcHubSlots)
        *why = "The party is full.";
    return !(*why)[0];
}

/** Opens the action sheet about rider @p name with items @p acts (1 << PcHubSocialAct). */
void OpenActions(const char* name, unsigned int acts)
{
    gS.overlay = kOvActions;
    snprintf(gS.name, sizeof gS.name, "%s", name);
    gS.actions = acts | 1u << kPcHubActClose;
    gS.taken = -1;
    PcUiFocus("sa0");
    HostLog("hub", "ui: friends: the action sheet of %s opens", name);
}

/** The action sheet items for friend (or rider) @p name, as the Friends tab and the profile sheet offer them. */
unsigned int RiderActs(const char* name)
{
    unsigned int a = 1u << kPcHubActProfile;
    int rel = PcHubRelationOf(name);
    const PcHubFriend* f = PcHubFriendOf(name);
    const char* why;
    if (f && CanInvite(*f, &why))
        a |= 1u << kPcHubActInviteParty;
    const PcHubLobby& l = PcHubGetLobby();
    bool here = false;                      // (a rider already in your lobby needs no invite to it)
    for (int m = 0; m < l.count; m++)
        here = here || !strcasecmp(l.members[m].name, name);
    for (int m = 0; m < l.spectatorCount; m++)          // (round SV2: or one of its spectators)
        here = here || !strcasecmp(l.spectators[m].name, name);
    if (f && f->presence.state != kPcHubPresOffline && f->presence.state != kPcHubPresRacing
        && l.state != kPcHubLobbyNone && !here)
        a |= 1u << kPcHubActInviteLobby;
    if (rel == kPcHubRelNone)
        a |= 1u << kPcHubActAddFriend;
    if (rel == kPcHubRelWantsYou)
        a |= 1u << kPcHubActAccept;
    if (rel == kPcHubRelFriend)
        a |= 1u << kPcHubActRemoveFriend;
    a |= 1u << (rel == kPcHubRelBlocked ? kPcHubActUnblock : kPcHubActBlock);
    return a;
}

/** Runs action @p act on rider @p name (the host's own, Remove from the lobby, is kept for PcHubSocialTaken). */
void Act(int act, const char* name)
{
    char line[120];
    switch (act) {
    case kPcHubActProfile: PcHubProfileSheetOpen(name, "the action sheet"); break;
    case kPcHubActInviteParty: PcHubPartyInvite(name); break;
    case kPcHubActInviteLobby: PcHubLobbyInvite(name); break;
    case kPcHubActAddFriend: PcHubFriendAdd(name); break;
    case kPcHubActAccept: PcHubFriendAccept(name); break;
    case kPcHubActRemoveFriend:
    case kPcHubActBlock:
    case kPcHubActKick:
        gS.confirm = act == kPcHubActRemoveFriend ? kCfRemove : act == kPcHubActBlock ? kCfBlock : kCfKick;
        snprintf(gS.name, sizeof gS.name, "%s", name);
        break;
    case kPcHubActUnblock: PcHubUnblock(name); break;
    case kPcHubActPromote: PcHubPartyPromote(name); break;
    case kPcHubActRemoveLobby:
    case kPcHubActMakeSpectator:            // round SV2: the lobby acts on the host's moves
    case kPcHubActMakeRider: gS.taken = act; break;
    default: break;
    }
    snprintf(line, sizeof line, "%s: %s", kActNames[act % kPcHubSocialActs], name);
    HostLog("hub", "ui: friends: %s", line);
}

/** A title and a list of @p n rows in a centred sheet (the overlays): @return the sheet's rect */
PcUiRect Sheet(const char* title, const char* sub, float h, float in)
{
    float w = PcUiWidth(), pw = 820.0f;
    PcUiRect dim = {0.0f, 0.0f, w, 1080.0f};
    PcUiBox(dim, PcUiAlpha(0xB00A0703u, in), PcUiAlpha(0xB00A0703u, in), false, 0.0f, 0, 0.0f);
    PcUiRect p = {0.5f * (w - pw), 0.5f * (1080.0f - 128.0f - h) + (1.0f - in) * 40.0f, pw, h};
    PcUiPanel(p, in);
    PcUiText(p.x + 34.0f, p.y + 24.0f, 40.0f, PcUiAlpha(kPcUiWhite, in), title, 0);
    if (sub)
        PcUiTextWrap(p.x + 34.0f, p.y + 76.0f, pw - 68.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), sub, 0);
    return p;
}

/** A level hexagon, a name and a line in row @p r (the lists' rows). */
void RiderRow(const PcUiRect& r, int level, const char* name, const char* line, unsigned int lineC, float in)
{
    // the two lines centred in the row (round R5B: in the Friends list's 54-pixel rows the line's descenders sat on
    // the focus box's edge)
    float top = r.y + 0.5f * (r.h - 50.0f);
    PcHubUiNameplate(name, r, in);              // round ACGAME: what the rider wears
    PcHubUiRiderLevel(r.x + 30.0f, r.y + 0.5f * r.h, 17.0f, level, name, in);
    const float nw = PcUiText(r.x + 60.0f, top, 24.0f, PcUiAlpha(kPcUiWhite, in), name, kPcUiBold);
    PcHubUiMark(name, r.x + 60.0f + nw, top + 14.0f, 24.0f, in);
    if (line && line[0])
        PcUiText(r.x + 60.0f, top + 27.0f, 18.0f, PcUiAlpha(lineC, in), line, 0);
}

/** A scrolling list's visible rows from @p first (kept in range for @p n rows, @p vis shown). */
void Scroll(int* first, int n, int vis)
{
    if (*first > n - vis)
        *first = n - vis > 0 ? n - vis : 0;
    if (*first < 0)
        *first = 0;
}

/** Recent riders (2.1): the riders of your last races; Add friend on each (a sheet). */
void RecentSheet()
{
    const PcHubRecent& rr = PcHubGetRecent();
    float in = PcUiAppear("recent-sheet", 200.0f);
    PcUiRect p = Sheet("Recent riders", "The riders of your last online events. Add the ones you'd ride with again.",
                       700.0f, in);
    float y = p.y + 124.0f, rowH = 64.0f;
    int vis = 8;
    if (!rr.known) {
        PcUiSpinner(p.x + 0.5f * p.w, p.y + 0.5f * p.h, 16.0f);
        Log(kLogSheet, "recent riders: loading", 0, 0);
    } else if (!rr.count) {
        PcUiTextWrap(p.x + 34.0f, y + 20.0f, p.w - 68.0f, 22.0f, PcUiAlpha(kPcUiInk, in),
                     rr.error ? "Recent riders show once records are on." : "No one yet: ride an online event first.",
                     0);
        Log(kLogSheet, "recent riders: none", 0, 0);
    } else {
        Scroll(&gS.overlayRow, rr.count, vis);
        for (int i = gS.overlayRow; i < rr.count && i < gS.overlayRow + vis; i++) {
            const PcHubRecentRow& x = rr.rows[i];
            char id[8], line[96];
            snprintf(id, sizeof id, "rr%d", i);
            PcUiRect row = {p.x + 24.0f, y, p.w - 48.0f, rowH - 6.0f};
            int rel = PcHubRelationOf(x.name);
            const char* label = rel == kPcHubRelFriend ? "Friends" : rel == kPcHubRelSent ? "Sent"
                                : rel == kPcHubRelWantsYou ? "Accept" : rel == kPcHubRelBlocked ? "Blocked"
                                : "Add friend";
            bool can = rel == kPcHubRelNone || rel == kPcHubRelWantsYou;
            PcUiItemState st = PcUiItem(id, row, can ? 0 : kPcUiDisabled,
                                        can ? "Select sends a friend request." : "Nothing to send.");
            if (st.focused) {
                if (i == gS.overlayRow && i > 0)
                    gS.overlayRow--;
                else if (i == gS.overlayRow + vis - 1 && i < rr.count - 1)
                    gS.overlayRow++;
            }
            PcUiFocusBox(row, st.focus * in, st.shine, !can);
            snprintf(line, sizeof line, "%s%s%s", x.course, x.lastRaced[0] ? "  -  " : "",
                     x.lastRaced[0] ? x.lastRaced : "in your lobby");
            RiderRow(row, x.level, x.name, line, kPcUiSoft, in);
            PcHubUiBadge(row.x + row.w - 16.0f - PcUiTextWidth(17.0f, label) - 24.0f, row.y + 0.5f * row.h, label,
                         can ? 0xFF0F53E9u : 0x30FFFFFFu, kPcUiWhite, in);
            if (st.activated && rel == kPcHubRelWantsYou)
                PcHubFriendAccept(x.name);
            else if (st.activated)
                PcHubFriendAdd(x.name);
            y += rowH;
        }
        char line[48];
        snprintf(line, sizeof line, "recent riders: %d", rr.count);
        Log(kLogSheet, line, 0, 0);
    }
}

/** Sent (n) and Blocked (n): one list with Cancel / Unblock on each row. */
void NamesSheet(bool blocked)
{
    const PcHubSocial& s = PcHubGetSocial();
    float in = PcUiAppear(blocked ? "blocked-sheet" : "sent-sheet", 200.0f);
    int n = blocked ? s.blockedCount : s.outCount;
    char title[32];
    snprintf(title, sizeof title, "%s (%d)", blocked ? "Blocked" : "Sent", n);
    int shownRows = n < 1 ? 1 : n > 8 ? 8 : n;
    PcUiRect p = Sheet(title, blocked ? "Blocked riders can't send you requests or invites, join you from Friends or "
                       "see you online. Matchmaking can still put you in the same event."
                       : "Your friend requests waiting for an answer (ten at most).",
                       (blocked ? 194.0f : 170.0f) + shownRows * 64.0f, in);
    float y = p.y + (blocked ? 156.0f : 132.0f), rowH = 64.0f;     // (Blocked's words take three lines)
    int vis = 8;
    if (!n) {
        PcUiText(p.x + 34.0f, y + 20.0f, 22.0f, PcUiAlpha(kPcUiInk, in), blocked ? "No one is blocked."
                 : "No requests waiting.", 0);
    }
    Scroll(&gS.overlayRow, n, vis);
    for (int i = gS.overlayRow; i < n && i < gS.overlayRow + vis; i++) {
        const char* name = blocked ? s.blocked[i].name : s.out[i].name;
        const char* at = blocked ? s.blocked[i].at : s.out[i].at;
        char id[8], line[48];
        snprintf(id, sizeof id, "nm%d", i);
        PcUiRect row = {p.x + 24.0f, y, p.w - 48.0f, rowH - 6.0f};
        PcUiItemState st = PcUiItem(id, row, 0, blocked ? "Select unblocks them." : "Select cancels the request.");
        if (st.focused) {
            if (i == gS.overlayRow && i > 0)
                gS.overlayRow--;
            else if (i == gS.overlayRow + vis - 1 && i < n - 1)
                gS.overlayRow++;
        }
        PcUiFocusBox(row, st.focus * in, st.shine, false);
        snprintf(line, sizeof line, "%s %s", blocked ? "Blocked" : "Sent", at);
        RiderRow(row, 0, name, line, kPcUiSoft, in);
        const char* label = blocked ? "Unblock" : "Cancel";
        PcHubUiBadge(row.x + row.w - 16.0f - PcUiTextWidth(17.0f, label) - 24.0f, row.y + 0.5f * row.h, label,
                     0x30FFFFFFu, kPcUiWhite, in);
        if (st.activated) {
            if (blocked)
                PcHubUnblock(name);
            else
                PcHubFriendCancel(name);
        }
        y += rowH;
    }
    char line[48];
    snprintf(line, sizeof line, "%s: %d", blocked ? "blocked" : "sent", n);
    Log(kLogSheet, line, 0, 0);
}

/** Settings: who may send requests, Appear offline, and a pointer to the profile's privacy. */
void SettingsSheet()
{
    const PcHubSocial& s = PcHubGetSocial();
    float in = PcUiAppear("settings-sheet", 200.0f);
    PcUiRect p = Sheet("Friends settings", 0, 460.0f, in);
    static const char* const kFrom[3] = {"Anyone", "Friends of friends", "Nobody"};
    float y = p.y + 100.0f;
    struct {
        const char* id;
        const char* label;
        const char* value;
        const char* help;
    } rows[3] = {
        {"st0", "Friend requests from", kFrom[s.requestsFrom % 3],
         "Who can send you friend requests. Left and right change it."},
        {"st1", "Appear offline", s.appearOffline ? "On" : "Off",
         "On: your friends see you offline (your lobby still sees you). Left and right change it."},
        {"st2", "Profile privacy", "In Profile > Account",
         "Hide my stats is in your Profile tab's Account section."},
    };
    for (int i = 0; i < 3; i++) {
        PcUiRect row = {p.x + 24.0f, y, p.w - 48.0f, 72.0f};
        PcUiItemState st = PcUiItem(rows[i].id, row, i < 2 ? kPcUiFlip : 0, rows[i].help);
        PcUiFocusBox(row, st.focus * in, st.shine, false);
        PcUiText(row.x + 24.0f, row.y + 22.0f, 24.0f, PcUiAlpha(kPcUiWhite, in), rows[i].label, kPcUiBold);
        float vx = row.x + row.w - 24.0f;
        unsigned int arrow = st.focus > 0.5f ? kPcUiWhite : kPcUiOrange;  // (round R5B: orange vanished on focus)
        if (i < 2) {
            PcUiText(vx, row.y + 22.0f, 24.0f, PcUiAlpha(arrow, in), ">", kPcUiAlignRight | kPcUiBold);
            vx -= 30.0f;
        }
        PcUiText(vx, row.y + 22.0f, 24.0f, PcUiAlpha(i < 2 ? kPcUiInk : kPcUiMuted, in), rows[i].value,
                 kPcUiAlignRight);
        if (i < 2) {
            PcUiText(vx - PcUiTextWidth(24.0f, rows[i].value) - 16.0f, row.y + 22.0f, 24.0f,
                     PcUiAlpha(arrow, in), "<", kPcUiAlignRight | kPcUiBold);
        }
        int step = st.flip ? st.flip : st.activated ? 1 : 0;
        if (i == 0 && step)
            PcHubSocialPrefs((s.requestsFrom + 3 + step) % 3, -1, -1);
        else if (i == 1 && step)
            PcHubSocialPrefs(-1, s.appearOffline ? 0 : 1, -1);
        y += 84.0f;
    }
    Log(kLogSheet, "settings: requests %s%s", kFrom[s.requestsFrom % 3], s.appearOffline ? ", appear offline" : "");
}

/** The action sheet about gS.name (gS.actions' items, Close last). */
void ActionsSheet()
{
    float in = PcUiAppear("actions-sheet", 160.0f);
    int items[kPcHubSocialActs], n = 0;
    for (int a = 0; a < kPcHubSocialActs; a++)
        if (gS.actions & 1u << a)
            items[n++] = a;
    PcUiRect p = Sheet(gS.name, 0, 110.0f + n * 66.0f, in);
    for (int i = 0; i < n; i++) {
        char id[8];
        snprintf(id, sizeof id, "sa%d", i);
        PcUiRect r = {p.x + 34.0f, p.y + 90.0f + i * 66.0f, p.w - 68.0f, 56.0f};
        bool red = items[i] == kPcHubActBlock || items[i] == kPcHubActRemoveFriend || items[i] == kPcHubActKick
                   || items[i] == kPcHubActRemoveLobby;
        if (Button(id, r, kActNames[items[i]], 24.0f, i == 0 ? kPcUiDefault : 0, 0, false, in).activated) {
            gS.overlay = kOvNone;
            if (items[i] != kPcHubActClose)
                Act(items[i], gS.name);
        }
        if (red)
            PcUiBox(r, 0, 0, false, -12.0f, PcUiAlpha(0x80F0503Cu, in), 1.5f);
    }
    Log(kLogSheet, "action sheet: %s", gS.name, 0);
}

/** The lobby's "Invite a friend" (6.4): your online friends not in the lobby, Invite on each. */
void InviteSheet()
{
    const PcHubSocial& s = PcHubGetSocial();
    const PcHubLobby& l = PcHubGetLobby();
    float in = PcUiAppear("invite-sheet", 200.0f);
    int idx[kPcHubFriendsMax], rows[kPcHubFriendsMax], n = 0;
    int all = Sorted(s, idx);
    for (int i = 0; i < all; i++) {
        const PcHubFriend& f = s.friends[idx[i]];
        bool here = false;
        for (int m = 0; m < l.count; m++)
            here = here || !strcasecmp(l.members[m].name, f.name);
        for (int m = 0; m < l.spectatorCount; m++)      // (round SV2: its spectators too)
            here = here || !strcasecmp(l.spectators[m].name, f.name);
        if (f.presence.state != kPcHubPresOffline && !here)
            rows[n++] = idx[i];
    }
    int shownRows = n < 1 ? 1 : n > 7 ? 7 : n;
    PcUiRect p = Sheet("Invite a friend", "An invite holds for a minute. Friends who join take an open slot.",
                       150.0f + shownRows * 64.0f, in);
    float y = p.y + 124.0f, rowH = 64.0f;
    int vis = 7;
    if (!n)
        PcUiText(p.x + 34.0f, y + 20.0f, 22.0f, PcUiAlpha(kPcUiInk, in), "No friends online right now.", 0);
    Scroll(&gS.overlayRow, n, vis);
    for (int i = gS.overlayRow; i < n && i < gS.overlayRow + vis; i++) {
        const PcHubFriend& f = s.friends[rows[i]];
        char id[8], line[96];
        snprintf(id, sizeof id, "iv%d", i);
        PcUiRect row = {p.x + 24.0f, y, p.w - 48.0f, rowH - 6.0f};
        bool busy = f.presence.state == kPcHubPresRacing;
        PcUiItemState st = PcUiItem(id, row, f.invited || busy ? kPcUiDisabled : 0,
                                    f.invited ? "Invited: waiting for them." : busy ? "Their event is under way."
                                    : "Select invites them to this lobby.");
        if (st.focused) {
            if (i == gS.overlayRow && i > 0)
                gS.overlayRow--;
            else if (i == gS.overlayRow + vis - 1 && i < n - 1)
                gS.overlayRow++;
        }
        PcUiFocusBox(row, st.focus * in, st.shine, f.invited || busy);
        RiderRow(row, f.level, f.name, PcHubPresenceText(f.presence, line, sizeof line), kPcUiSoft, in);
        const char* label = f.invited ? "Invited" : "Invite";
        PcHubUiBadge(row.x + row.w - 16.0f - PcUiTextWidth(17.0f, label) - 24.0f, row.y + 0.5f * row.h, label,
                     f.invited || busy ? 0x30FFFFFFu : 0xFF0F53E9u, kPcUiWhite, in);
        if (st.activated)
            PcHubLobbyInvite(f.name);
        y += rowH;
    }
    char line[48];
    snprintf(line, sizeof line, "invite a friend: %d online", n);
    Log(kLogSheet, line, 0, 0);
}

/** The confirm dialogs (UX1.md 2.1: the safe button first). */
void ConfirmDialog()
{
    char title[64], body[240];
    const char* yes = "Remove";
    switch (gS.confirm) {
    case kCfRemove:
        snprintf(title, sizeof title, "Remove %s?", gS.name);
        snprintf(body, sizeof body, "%s leaves your friends. You can add each other again later.", gS.name);
        break;
    case kCfBlock:
        snprintf(title, sizeof title, "Block %s?", gS.name);
        snprintf(body, sizeof body, "They can't send you requests or invites, join you from Friends or see you "
                 "online, and they leave your friends. Matchmaking can still put you in the same event.");
        yes = "Block";
        break;
    case kCfKick:
        snprintf(title, sizeof title, "Remove %s from the party?", gS.name);
        snprintf(body, sizeof body, "They go back to the hub on their own and can't join from Friends again "
                 "until you invite them.");
        break;
    default:
        snprintf(title, sizeof title, "Leave the party?");
        snprintf(body, sizeof body, "You go on alone. The party goes on without you.");
        yes = "Leave";
        break;
    }
    const char* buttons[2] = {"Cancel", yes};
    int b = PcUiDialog(title, body, buttons, 2, 0, kPcUiToneInfo);
    if (b < 0)
        return;
    int which = gS.confirm;
    gS.confirm = kCfNone;
    if (b != 1)
        return;
    if (which == kCfRemove)
        PcHubFriendRemove(gS.name);
    else if (which == kCfBlock)
        PcHubBlock(gS.name);
    else if (which == kCfKick)
        PcHubPartyKick(gS.name);
    else
        PcHubPartyLeave();
    HostLog("hub", "ui: friends: %s confirmed", title);
}

/** The card right of the list: the focused entry's rider and buttons. */
void Card(const PcUiRect& c, const Entry& e, const PcHubSocial& s, float in)
{
    PcUiPanel(c, in);
    float x = c.x + 30.0f, y = c.y + 28.0f, bw = 250.0f, bh = 56.0f;
    char line[160];
    const char* why;
    if (e.kind == kEntFriend) {
        const PcHubFriend& f = s.friends[e.index];
        PcHubUiRiderLevel(x + 34.0f, y + 34.0f, 30.0f, f.level, f.name, in);
        float nw = PcUiText(x + 84.0f, y + 6.0f, 36.0f, PcUiAlpha(kPcUiWhite, in), f.name, kPcUiBold);
        nw += PcHubUiMark(f.name, x + 84.0f + nw, y + 27.0f, 34.0f, in);
        if (f.inParty)
            PcHubUiBadge(x + 84.0f + nw + 16.0f, y + 26.0f, "PARTY", 0xFF0F53E9u,
                         kPcUiWhite, in);
        PcUiText(x + 84.0f, y + 50.0f, 22.0f,
                 PcUiAlpha(f.presence.state == kPcHubPresOffline ? kPcUiMuted : kPcUiLime, in),
                 PcHubPresenceText(f.presence, line, sizeof line), 0);
        y += 110.0f;
        if (f.presence.why[0] && !f.presence.joinable && f.presence.state != kPcHubPresOffline) {
            PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiAmber, in), f.presence.why, 0);
            y += 34.0f;
        }
        snprintf(line, sizeof line, "Friends since %s", f.since[0] ? f.since : "today");
        PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiMuted, in), line, 0);
        y += 56.0f;
        bool canInvite = CanInvite(f, &why);
        PcUiRect b1 = {x, y, bw, bh}, b2 = {x + bw + 14.0f, y, bw, bh}, b3 = {x + 2 * (bw + 14.0f), y, 180.0f, bh};
        if (b3.x + b3.w > c.x + c.w - 20.0f)    // 4:3: the third button under the first
            b3.x = x, b3.y = y + bh + 14.0f;
        const char* joinWhy = f.presence.joinable ? (f.presence.state == kPcHubPresLobby ? "Join their lobby."
                                                     : "Join their party.")
                              : f.presence.why[0] ? f.presence.why : "Nothing to join right now.";
        if (Button("fcj", b1, "Join", 26.0f, f.presence.joinable ? 0 : kPcUiDisabled, joinWhy, true, in).activated)
            PcHubFriendJoin(f.name);
        if (Button("fci", b2, f.invited ? "Invited" : "Invite to party", 24.0f, canInvite ? 0 : kPcUiDisabled,
                   canInvite ? "Invite them to your party (an invite holds for a minute)." : why, false, in)
                .activated)
            PcHubPartyInvite(f.name);
        if (Button("fcp", b3, "Profile", 24.0f, 0, "Their profile.", false, in).activated)
            PcHubProfileSheetOpen(f.name, "the Friends tab");
    } else if (e.kind == kEntRequest) {
        const PcHubRequestRow& r = s.in[e.index];
        PcHubUiRiderLevel(x + 34.0f, y + 34.0f, 30.0f, r.level, r.name, in);
        const float nw = PcUiText(x + 84.0f, y + 6.0f, 36.0f, PcUiAlpha(kPcUiWhite, in), r.name, kPcUiBold);
        PcHubUiMark(r.name, x + 84.0f + nw, y + 27.0f, 34.0f, in);
        snprintf(line, sizeof line, "Wants to be friends  -  sent %s", r.at);
        PcUiText(x + 84.0f, y + 50.0f, 22.0f, PcUiAlpha(kPcUiInk, in), line, 0);
        y += 140.0f;
        PcUiRect b1 = {x, y, bw, bh}, b2 = {x + bw + 14.0f, y, bw, bh}, b3 = {x + 2 * (bw + 14.0f), y, 180.0f, bh};
        if (b3.x + b3.w > c.x + c.w - 20.0f)
            b3.x = x, b3.y = y + bh + 14.0f;
        if (Button("fcj", b1, "Accept", 26.0f, 0, "You become friends.", true, in).activated)
            PcHubFriendAccept(r.name);
        if (Button("fci", b2, "Decline", 24.0f, 0, "They aren't told.", false, in).activated)
            PcHubFriendDecline(r.name);
        if (Button("fcp", b3, "Profile", 24.0f, 0, "Their profile.", false, in).activated)
            PcHubProfileSheetOpen(r.name, "the Friends tab");
    } else if (e.kind == kEntInvite) {
        const PcHubInvite& v = s.invites[e.index];
        PcUiText(x, y + 6.0f, 32.0f, PcUiAlpha(kPcUiWhite, in), v.kind == kPcHubInviteLobby ? "Lobby invite"
                 : "Party invite", kPcUiBold);
        PcUiTextWrap(x, y + 54.0f, c.w - 60.0f, 22.0f, PcUiAlpha(kPcUiInk, in), PcHubInviteText(v, line, sizeof line),
                     0);
        int left = PcHubInviteLeftS(v);
        snprintf(line, sizeof line, "%s %d:%02d", left ? "Expires in" : "Expired", left / 60, left % 60);
        PcUiText(x, y + 120.0f, 20.0f, PcUiAlpha(left ? kPcUiMuted : kPcUiAmber, in), line, 0);
        y += 170.0f;
        PcUiRect b1 = {x, y, bw, bh}, b2 = {x + bw + 14.0f, y, bw, bh};
        bool lobbyUp = PcHubGetLobby().state != kPcHubLobbyNone;
        if (Button("fcj", b1, "Accept", 26.0f, left && !lobbyUp ? 0 : kPcUiDisabled,
                   lobbyUp ? "Leave the lobby first." : left ? "Join them." : "That invite has expired.", true, in)
                .activated)
            PcHubInviteAccept(v.id);
        if (Button("fci", b2, "Decline", 24.0f, 0, "They aren't told.", false, in).activated)
            PcHubInviteDecline(v.id);
    } else {
        static const char* const kSays[kTools] = {
            "Send a friend request by rider name. They see it in their Friends tab.",
            "The riders of your last online events: add the ones you'd ride with again.",
            "Your friend requests that wait for an answer. Cancel one here.",
            "Riders you blocked. Unblock them here.",
            "Who can send you requests, and Appear offline.",
        };
        PcUiText(x, y + 6.0f, 32.0f, PcUiAlpha(kPcUiWhite, in), kToolNames[e.index], kPcUiBold);
        PcUiTextWrap(x, y + 58.0f, c.w - 60.0f, 22.0f, PcUiAlpha(kPcUiInk, in), kSays[e.index], 0);
        if (!s.friendCount && !s.inCount && !s.inviteCount)
            PcUiTextWrap(x, y + 150.0f, c.w - 60.0f, 22.0f, PcUiAlpha(kPcUiMuted, in),
                         "No friends yet. Add riders you've ridden with from Recent riders, or by name.", 0);
    }
}

/** A tool's row's activation: its sheet, or Add friend's keyboard. */
void OpenTool(int t)
{
    gS.overlayRow = 0;
    if (t == kToolAdd) {
        gS.keyboard = true;
        HostLog("hub", "ui: friends: add friend: the keyboard");
        return;
    }
    gS.overlay = t == kToolRecent ? kOvRecent : t == kToolSent ? kOvSent : t == kToolBlocked ? kOvBlocked
                 : kOvSettings;
    if (t == kToolRecent)
        PcHubRecentFetch();
    PcUiFocus(t == kToolSettings ? "st0" : t == kToolRecent ? "rr0" : "nm0");
    HostLog("hub", "ui: friends: %s opens", kToolNames[t]);
}

} // namespace

// ---- the Friends tab ----

const char* PcHubFriendsTabLabel(char* out, int size, bool narrow)
{
    const PcHubSocial& s = PcHubGetSocial();
    int waiting = s.inCount + s.inviteCount;
    if (!waiting || narrow)
        snprintf(out, size, "Friends");
    else
        snprintf(out, size, "Friends %d", waiting);
    return out;
}

int PcHubFriendsWaiting(void)
{
    const PcHubSocial& s = PcHubGetSocial();
    return s.inCount + s.inviteCount;
}

int PcHubFriendsTab(const PcUiRect& area, float in, bool over)
{
    const PcHubSocial& s = PcHubGetSocial();
    static int sorted[kPcHubFriendsMax];
    static Entry e[kEntriesMax];
    Sorted(s, sorted);
    int n = Entries(s, sorted, e);
    float listW = area.w < 1500.0f ? 580.0f : 700.0f;
    PcUiRect list = {area.x, area.y, listW, area.h}, card = {area.x + listW + 14.0f, area.y, area.w - listW - 14.0f,
                                                             area.h};
    PcUiPanel(list, in);
    if (!s.known) {
        PcUiSpinner(list.x + 0.5f * list.w, list.y + 0.5f * list.h, 16.0f);
        PcUiText(list.x + 0.5f * list.w, list.y + 0.5f * list.h + 30.0f, 22.0f, PcUiAlpha(kPcUiMuted, in),
                 "Loading your friends...", kPcUiAlignCentre);
        Log(kLogTab, "loading", 0, 0);
        return 0;
    }
    const float rowH = 60.0f, top = list.y + 14.0f;
    int vis = (int)((list.h - 28.0f) / rowH);
    // the focused entry stays in view; headers aren't focusable
    if (gS.focus >= n)
        gS.focus = n - 1;
    Scroll(&gS.firstRow, n, vis);
    int focused = -1;
    for (int i = gS.firstRow; i < n && i < gS.firstRow + vis; i++) {
        float y = top + (i - gS.firstRow) * rowH;
        PcUiRect row = {list.x + 12.0f, y, list.w - 24.0f, rowH - 6.0f};
        char line[120], id[8];
        if (e[i].kind == kEntHeader) {
            snprintf(line, sizeof line, e[i].index ? "%s (%d)" : "%s", e[i].header, e[i].index);
            PcUiText(row.x + 12.0f, row.y + 22.0f, 18.0f, PcUiAlpha(kPcUiSmall, in), line, kPcUiBold);
            continue;
        }
        snprintf(id, sizeof id, "fl%d", i);
        const char* help = "";
        if (e[i].kind == kEntFriend)
            help = "Select: join (or invite, or the profile). Square: invite to party. Circle: more.";
        else if (e[i].kind == kEntRequest)
            help = "Select accepts. Square declines.";
        else if (e[i].kind == kEntInvite)
            help = "Select accepts. Square declines.";
        PcUiItemState st = PcUiItem(id, row, i == gS.focus ? kPcUiDefault : 0, help);
        if (st.focused) {
            focused = i;
            gS.focus = i;
            if (i == gS.firstRow && i > 0)
                gS.firstRow--;
            else if (i == gS.firstRow + vis - 1 && i < n - 1)
                gS.firstRow++;
        }
        PcUiRect shown = {row.x + 4.0f * st.focus, row.y, row.w, row.h};
        PcUiFocusBox(shown, st.focus * in, st.shine, false);
        const char* primary = 0;
        unsigned int primaryC = 0xFF0F53E9u;
        if (e[i].kind == kEntFriend) {
            const PcHubFriend& f = s.friends[e[i].index];
            unsigned int c = f.presence.state == kPcHubPresOffline ? kPcUiMuted
                             : st.focus > 0.5f ? kPcUiInk   // (round R5B: lime on the orange focus was unreadable)
                             : f.presence.joinable ? kPcUiLime : kPcUiSoft;
            RiderRow(shown, f.level, f.name, PcHubPresenceText(f.presence, line, sizeof line), c, in);
            const char* why;
            primary = f.presence.joinable ? "Join" : CanInvite(f, &why) ? "Invite" : f.inParty ? "Party"
                      : f.invited ? "Invited" : 0;
            if (f.inParty || f.invited)
                primaryC = 0x30FFFFFFu;
            if (st.activated) {
                if (f.presence.joinable)
                    PcHubFriendJoin(f.name);
                else if (CanInvite(f, &why))
                    PcHubPartyInvite(f.name);
                else
                    PcHubProfileSheetOpen(f.name, "the Friends tab");
            }
        } else if (e[i].kind == kEntRequest) {
            const PcHubRequestRow& r = s.in[e[i].index];
            RiderRow(shown, r.level, r.name, "Wants to be friends", kPcUiInk, in);
            primary = "Accept";
            if (st.activated)
                PcHubFriendAccept(r.name);
        } else if (e[i].kind == kEntInvite) {
            const PcHubInvite& v = s.invites[e[i].index];
            int left = PcHubInviteLeftS(v);
            snprintf(line, sizeof line, "%s  %d:%02d", v.kind == kPcHubInviteLobby ? (v.course[0] ? v.course
                                                                                      : "Their lobby")
                     : "Their party", left / 60, left % 60);
            RiderRow(shown, 0, v.from, line, kPcUiInk, in);
            primary = "Accept";
            if (st.activated && PcHubGetLobby().state == kPcHubLobbyNone)
                PcHubInviteAccept(v.id);
        } else {
            int t = e[i].index;
            char label[32];
            if (t == kToolSent)
                snprintf(label, sizeof label, "Sent (%d)", s.outCount);
            else if (t == kToolBlocked)
                snprintf(label, sizeof label, "Blocked (%d)", s.blockedCount);
            else
                snprintf(label, sizeof label, "%s", kToolNames[t]);
            PcUiText(shown.x + 24.0f, shown.y + 13.0f, 24.0f, PcUiAlpha(kPcUiWhite, in), label, kPcUiBold);
            PcUiText(shown.x + shown.w - 20.0f, shown.y + 11.0f, 26.0f, PcUiAlpha(kPcUiOrange, in), ">",
                     kPcUiAlignRight | kPcUiBold);
            if (st.activated)
                OpenTool(t);
        }
        if (primary)
            PcHubUiBadge(shown.x + shown.w - 16.0f - PcUiTextWidth(17.0f, primary) - 24.0f, shown.y + 0.5f * row.h,
                         primary, primaryC, kPcUiWhite, in);
    }
    if (n > vis) {                  // the list's scroll position
        float th = list.h - 28.0f, bh = th * vis / n, by = top + th * gS.firstRow / n;
        PcUiRect bar = {list.x + list.w - 8.0f, by, 4.0f, bh};
        PcUiBox(bar, PcUiAlpha(0x60FFFFFFu, in), PcUiAlpha(0x60FFFFFFu, in), false, 2.0f, 0, 0.0f);
    }
    int f = focused >= 0 ? focused : gS.focus;
    if (f < 0 || f >= n || e[f].kind == kEntHeader)
        for (f = 0; f < n && e[f].kind == kEntHeader; f++) {
        }
    Card(card, e[f], s, in);
    // the row's second action and the action sheet (Alt is free on this tab; 6.5)
    if (!over && focused >= 0) {
        const Entry& x = e[focused];
        if (PcUiTake(kPcUiAlt)) {
            const char* why;
            if (x.kind == kEntFriend && CanInvite(s.friends[x.index], &why))
                PcHubPartyInvite(s.friends[x.index].name);
            else if (x.kind == kEntRequest)
                PcHubFriendDecline(s.in[x.index].name);
            else if (x.kind == kEntInvite)
                PcHubInviteDecline(s.invites[x.index].id);
        }
        if (x.kind == kEntFriend && PcUiTake(kPcUiOption))
            OpenActions(s.friends[x.index].name, RiderActs(s.friends[x.index].name));
    }
    char line[96], counts[64];
    snprintf(counts, sizeof counts, "%d friends, %d requests, %d invites", s.friendCount, s.inCount, s.inviteCount);
    snprintf(line, sizeof line, "%s", f < n && e[f].kind == kEntFriend ? s.friends[e[f].index].name
             : f < n && e[f].kind == kEntTool ? kToolNames[e[f].index] : "-");
    Log(kLogTab, "tab: %s; focus %s", counts, line);
    if (gS.keyboard) {
        gS.keyboard = false;
        return kPcHubFriendsKeyboard;
    }
    return 0;
}

void PcHubFriendsTyped(const char* name)
{
    if (!PcHubNameValid(name, 0, 0)) {
        PcHubToastNow("A rider name has 3 to 12 letters, digits, - or _.", kPcUiToneBad);
        return;
    }
    PcHubFriendAdd(name);
}

int PcHubFriendsPrompts(int* actions, const char** labels, int max)
{
    int n = 0;
    if (n < max)
        actions[n] = kPcUiConfirm, labels[n++] = "Select";
    if (n < max)
        actions[n] = kPcUiAlt, labels[n++] = "Invite / Decline";
    if (n < max)
        actions[n] = kPcUiOption, labels[n++] = "More";
    return n;
}

// ---- the overlays ----

int PcHubSocialOverlayShown(void)
{
    return gS.overlay != kOvNone || gS.confirm != kCfNone;
}

void PcHubSocialOverlays(void)
{
    if (gS.overlay != kOvNone) {
        PcUiPushLayer("social");
        switch (gS.overlay) {
        case kOvRecent: RecentSheet(); break;
        case kOvSent: NamesSheet(false); break;
        case kOvBlocked: NamesSheet(true); break;
        case kOvSettings: SettingsSheet(); break;
        case kOvActions: ActionsSheet(); break;
        case kOvInvite: InviteSheet(); break;
        default: break;
        }
        if (gS.confirm == kCfNone && (PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption))) {
            gS.overlay = kOvNone;
            HostLog("hub", "ui: friends: the sheet closed");
        }
        PcUiPopLayer();
    }
    if (gS.confirm != kCfNone)
        ConfirmDialog();
}

int PcHubSocialOverlayPrompts(int* actions, const char** labels, int max)
{
    int n = 0;
    if (gS.confirm != kCfNone) {
        if (n < max)
            actions[n] = kPcUiConfirm, labels[n++] = "Select";
        if (n < max)
            actions[n] = kPcUiBack, labels[n++] = "Cancel";
        return n;
    }
    if (n < max)
        actions[n] = kPcUiConfirm, labels[n++] = gS.overlay == kOvSettings ? "Change" : "Select";
    if (n < max)
        actions[n] = kPcUiBack, labels[n++] = "Close";
    return n;
}

void PcHubSocialActions(const char* name, unsigned int acts, bool withRider)
{
    OpenActions(name, acts | (withRider ? RiderActs(name) : 0u));
}

int PcHubSocialTaken(void)
{
    int t = gS.taken;
    gS.taken = -1;
    return t;
}

const char* PcHubSocialTakenName(void)
{
    return gS.name;
}

void PcHubInviteSheetOpen(void)
{
    gS.overlay = kOvInvite;
    gS.overlayRow = 0;
    PcUiFocus("iv0");
    HostLog("hub", "ui: friends: invite a friend opens");
}

void PcHubSocialLeaveParty(void)
{
    gS.confirm = kCfLeave;
}

void PcHubSocialClose(void)
{
    gS.overlay = kOvNone;
    gS.confirm = kCfNone;
}

// ---- the Play tab: the party card, the invite banner, the hero shot's party ----

float PcHubPartyCard(float x, float y, float w, float in, bool over)
{
    const PcHubParty& p = PcHubGetParty();
    bool party = PcHubInParty();
    char line[96];
    if (!party) {                   // alone: a compact tile (Invite: the Friends tab's online friends)
        PcUiRect r = {x, y, w, 76.0f};
        PcUiItemState st = PcUiItem("pinv", r, 0, "Invite a friend: your online friends are in the Friends tab.");
        PcUiRect shown = {r.x + 4.0f * st.focus, r.y, r.w, r.h};
        PcUiPanel(shown, in);
        PcUiFocusBox(shown, st.focus * in, st.shine, false);
        PcUiText(shown.x + 26.0f, shown.y + 12.0f, 24.0f, PcUiAlpha(kPcUiWhite, in), "Party: just you", 0);
        PcUiText(shown.x + 26.0f, shown.y + 44.0f, 19.0f, PcUiAlpha(kPcUiMuted, in), "Invite a friend", 0);
        PcUiText(shown.x + shown.w - 22.0f, shown.y + 22.0f, 28.0f, PcUiAlpha(kPcUiOrange, in), "+",
                 kPcUiAlignRight | kPcUiBold);
        Log(kLogCard, "party card: just you", 0, 0);
        return st.activated ? -(r.h) : r.h;     // (negative: activated: the host opens the Friends tab)
    }
    bool lead = PcHubPartyLeader();
    float rowH = 50.0f, h = 66.0f + p.count * rowH + 10.0f + 56.0f + (lead ? 58.0f : 0.0f) + 16.0f;
    PcUiRect card = {x, y, w, h};
    PcUiPanel(card, in);
    snprintf(line, sizeof line, "Party %d of %d", p.count, kPcHubSlots);
    PcUiText(x + 26.0f, y + 18.0f, 24.0f, PcUiAlpha(kPcUiWhite, in), line, 0);
    snprintf(line, sizeof line, "%s", lead ? "You lead" : p.leader);
    PcUiText(x + w - 24.0f, y + 21.0f, 20.0f, PcUiAlpha(kPcUiOrange, in), line, kPcUiAlignRight | kPcUiBold);
    float ry = y + 60.0f;
    for (int i = 0; i < p.count; i++) {
        const PcHubPartyMember& m = p.members[i];
        char id[8];
        snprintf(id, sizeof id, "pm%d", i);
        PcUiRect row = {x + 12.0f, ry, w - 24.0f, rowH - 4.0f};
        PcUiItemState st = PcUiItem(id, row, 0, lead && !m.you ? "Select: make leader, remove, or the profile."
                                    : m.you ? "You." : "Select: their profile.");
        PcUiFocusBox(row, st.focus * in, st.shine, false);
        PcHubUiNameplate(m.name, row, in * (1.0f - 0.6f * st.focus));       // round ACGAME: what the rider wears
        PcHubUiRiderLevel(row.x + 22.0f, row.y + 0.5f * row.h, 13.0f, m.level, m.name, in);
        float tw = PcUiText(row.x + 46.0f, row.y + 4.0f, 21.0f, PcUiAlpha(m.you ? kPcUiOrange : kPcUiWhite, in),
                            m.name, kPcUiBold);
        tw += PcHubUiMark(m.name, row.x + 46.0f + tw, row.y + 16.0f, 21.0f, in);
        if (m.leader) {             // the crown: three points over a band
            float cx = row.x + 46.0f + tw + 10.0f, cy = row.y + 12.0f;
            PcUiRect band = {cx, cy + 8.0f, 20.0f, 5.0f};
            PcUiBox(band, PcUiAlpha(0xFFF5C842u, in), PcUiAlpha(0xFFF5C842u, in), false, 1.0f, 0, 0.0f);
            for (int k = 0; k < 3; k++)
                PcUiCircle(cx + 2.0f + k * 8.0f, cy + 4.0f, 3.0f, PcUiAlpha(0xFFF5C842u, in), 0, 0.0f);
        }
        const char* status = m.away ? "Reconnecting" : m.busy[0] ? "Customizing" : 0;
        int c = m.riders.rank[0].character;
        snprintf(line, sizeof line, "%s", c >= 0 ? PcHubCharacterName(c) : "");
        PcUiText(row.x + 46.0f, row.y + 27.0f, 16.0f, PcUiAlpha(kPcUiSoft, in), line, 0);
        if (status)
            PcUiText(row.x + row.w - 12.0f, row.y + 13.0f, 17.0f, PcUiAlpha(kPcUiAmber, in), status, kPcUiAlignRight);
        if (st.activated && !over) {
            if (m.you)
                PcHubProfileSheetOpen(0, "the party card");
            else if (lead)
                OpenActions(m.name, 1u << kPcHubActPromote | 1u << kPcHubActKick | 1u << kPcHubActProfile);
            else
                PcHubProfileSheetOpen(m.name, "the party card");
        }
        ry += rowH;
    }
    ry += 10.0f;
    float bw = 0.5f * (w - 24.0f - 12.0f);
    PcUiRect bi = {x + 12.0f, ry, bw, 48.0f}, bl = {x + 12.0f + bw + 12.0f, ry, bw, 48.0f};
    bool full = p.count >= kPcHubSlots;
    if (Button("pin", bi, "Invite", 22.0f, !lead || full ? kPcUiDisabled : 0,
               !lead ? "Your party leader invites." : full ? "The party is full."
               : "Invite a friend: your online friends are in the Friends tab.", false, in).activated && !over)
        PcHubSocialOpenFriends();
    if (Button("plv", bl, "Leave", 22.0f, 0, "Leave the party.", false, in).activated && !over)
        gS.confirm = kCfLeave;
    ry += 58.0f;
    if (lead) {                     // the flip row: Friends can join / Invite only
        PcUiRect fr = {x + 12.0f, ry, w - 24.0f, 48.0f};
        PcUiItemState st = PcUiItem("popen", fr, kPcUiFlip, "Who can join the party from Friends. Left and right "
                                    "change it.");
        PcUiFocusBox(fr, st.focus * in, st.shine, false);
        PcUiText(fr.x + 14.0f, fr.y + 12.0f, 20.0f, PcUiAlpha(kPcUiInk, in), p.open ? "<  Friends can join  >"
                 : "<  Invite only  >", 0);
        if ((st.flip || st.activated) && !over)
            PcHubSocialPrefs(-1, -1, p.open ? 0 : 1);
    }
    snprintf(line, sizeof line, "party card: %d of 6, %s%s", p.count, lead ? "you lead" : p.leader,
             p.open ? ", friends can join" : ", invite only");
    Log(kLogCard, line, 0, 0);
    return h;
}

float PcHubInviteBanner(float x, float y, float w, float in, bool over)
{
    const PcHubSocial& s = PcHubGetSocial();
    PcHubSocialPlayShown();
    if (!s.inviteCount)
        return 0.0f;
    const PcHubInvite& v = s.invites[0];
    int left = PcHubInviteLeftS(v);
    char line[120];
    PcUiRect r = {x, y, w, 70.0f};
    PcUiPanel(r, in);
    PcUiBox(r, 0, 0, false, -20.0f, PcUiAlpha(0xFF3886FFu, in), 2.5f);
    float bw = 104.0f, bx = x + w - 12.0f - 2.0f * bw - 10.0f;
    float tw = bx - x - 20.0f - 10.0f;
    // two lines: who and what ("kaori_s invites you to their party"), then a lobby's course and the time left
    snprintf(line, sizeof line, "%s invites you to their %s", v.from, v.kind == kPcHubInviteLobby ? "lobby" : "party");
    while (PcUiTextWidth(18.0f, line) > tw && strlen(line) > 4)     // a long name: cut with "..."
        snprintf(line + strlen(line) - 4, 4, "...");
    PcUiText(x + 20.0f, y + 10.0f, 18.0f, PcUiAlpha(kPcUiWhite, in), line, kPcUiBold);
    if (v.kind == kPcHubInviteLobby) {
        char what[100];
        PcHubInviteText(v, what, sizeof what);
        const char* to = strstr(what, " to ");
        snprintf(line, sizeof line, "%s  %d:%02d", to ? to + 4 : "", left / 60, left % 60);
    } else {
        snprintf(line, sizeof line, "%d:%02d", left / 60, left % 60);
    }
    float cw = PcUiText(x + 20.0f, y + 40.0f, 17.0f, PcUiAlpha(left ? kPcUiMuted : kPcUiAmber, in), line, 0);
    if (s.inviteCount > 1) {
        snprintf(line, sizeof line, "+%d", s.inviteCount - 1);
        PcHubUiBadge(x + 20.0f + cw + 12.0f, y + 49.0f, line, 0x30FFFFFFu, kPcUiWhite, in);
    }
    PcUiRect ba = {bx, y + 11.0f, bw, 48.0f}, bd = {bx + bw + 10.0f, y + 11.0f, bw, 48.0f};
    if (Button("iba", ba, "Accept", 20.0f, left ? 0 : kPcUiDisabled, left ? "Join them." : "That invite has expired.",
               true, in).activated && !over)
        PcHubInviteAccept(v.id);
    if (Button("ibd", bd, "Decline", 20.0f, 0, "They aren't told.", false, in).activated && !over)
        PcHubInviteDecline(v.id);
    snprintf(line, sizeof line, "invite banner: %s (+%d)", v.from, s.inviteCount - 1);
    Log(kLogBanner, line, 0, 0);
    return 70.0f;
}

int PcHubPartyScene(PcHubSceneRider* out, char (*sub)[48], int max)
{
    const PcHubParty& p = PcHubGetParty();
    int n = 0;
    for (int i = 0; PcHubInParty() && i < p.count && n < max; i++) {
        const PcHubPartyMember& m = p.members[i];
        PcHubSceneRider& r = out[n];
        memset(&r, 0, sizeof r);
        r.character = m.you ? PcHubGetRiders().rank[0].character : m.riders.rank[0].character;
        if (r.character < 0)
            continue;
        r.items = m.you ? PcHubGetRiders().rank[0].items : m.riders.rank[0].items;
        r.name = m.name;
        snprintf(sub[n], sizeof sub[n], "%s%s", PcHubCharacterName(r.character), m.leader ? "  -  Leader"
                 : m.away ? "  -  Reconnecting" : m.busy[0] ? "  -  Customizing" : "");
        r.sub = sub[n];
        r.level = m.level;
        r.slot = i;
        r.you = m.you;
        n++;
    }
    for (int i = 1; i < n; i++)     // you first: the front of the arc
        if (out[i].you) {
            PcHubSceneRider t = out[i];
            memmove(&out[1], &out[0], sizeof out[0] * i);
            out[0] = t;
        }
    return n;
}

// ---- the profile sheet's buttons ----

void PcHubSocialButtons(const char* name, const PcUiRect& row, float in)
{
    if (!PcHubSocialOn() || !name || !name[0] || PcHubRelationOf(name) == kPcHubRelYou)
        return;
    int rel = PcHubRelationOf(name);
    const PcHubFriend* f = PcHubFriendOf(name);
    const char* why = "Invite your online friends.";
    bool canInvite = f && CanInvite(*f, &why);
    const char* add = rel == kPcHubRelFriend ? "Friends" : rel == kPcHubRelSent ? "Request sent"
                      : rel == kPcHubRelWantsYou ? "Accept request" : rel == kPcHubRelBlocked ? "Blocked"
                      : "Add friend";
    bool addOn = rel == kPcHubRelNone || rel == kPcHubRelWantsYou;
    float bw = (row.w - 2.0f * 14.0f) / 3.0f;
    PcUiRect b1 = {row.x, row.y, bw, row.h}, b2 = {row.x + bw + 14.0f, row.y, bw, row.h},
             b3 = {row.x + 2.0f * (bw + 14.0f), row.y, bw, row.h};
    if (Button("psa", b1, add, 22.0f, addOn ? 0 : kPcUiDisabled,
               addOn ? "Send a friend request." : rel == kPcHubRelFriend ? "You're friends." : "Nothing to send.",
               addOn, in).activated) {
        if (rel == kPcHubRelWantsYou)
            PcHubFriendAccept(name);
        else
            PcHubFriendAdd(name);
    }
    if (Button("psi", b2, f && f->invited ? "Invited" : "Invite to party", 22.0f, canInvite ? 0 : kPcUiDisabled,
               canInvite ? "Invite them to your party." : why, false, in).activated)
        PcHubPartyInvite(name);
    if (Button("psb", b3, rel == kPcHubRelBlocked ? "Unblock" : "Block", 22.0f, 0,
               rel == kPcHubRelBlocked ? "Unblock them." : "Block them (social only).", false, in).activated) {
        if (rel == kPcHubRelBlocked)
            PcHubUnblock(name);
        else
            gS.confirm = kCfBlock, snprintf(gS.name, sizeof gS.name, "%s", name);
    }
    char line[96];
    snprintf(line, sizeof line, "profile sheet: %s: %s", name, add);
    Log(kLogButtons, line, 0, 0);
}

// ---- the Friends tab's own opening (the party card's Invite, the tests) ----

static bool gOpenFriends;

void PcHubSocialOpenFriends(void)
{
    gOpenFriends = true;
}

int PcHubSocialTakeOpenFriends(void)
{
    bool o = gOpenFriends;
    gOpenFriends = false;
    return o;
}

void PcHubSocialTestOpen(const char* what)
{
    if (!strcmp(what, "recent"))
        OpenTool(kToolRecent);
    else if (!strcmp(what, "sent"))
        OpenTool(kToolSent);
    else if (!strcmp(what, "blocked"))
        OpenTool(kToolBlocked);
    else if (!strcmp(what, "settings"))
        OpenTool(kToolSettings);
    else if (!strcmp(what, "invite"))
        PcHubInviteSheetOpen();
    else if (!strncmp(what, "actions:", 8))
        OpenActions(what + 8, RiderActs(what + 8));
    else if (!strncmp(what, "block:", 6))
        gS.confirm = kCfBlock, snprintf(gS.name, sizeof gS.name, "%s", what + 6);
    else if (!strcmp(what, "leave"))
        gS.confirm = kCfLeave;
}
