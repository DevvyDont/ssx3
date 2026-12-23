// pc/hub/hubui.h: round UX4's online screens on pc/ui (docs/online/UX1.md sections 2.2, 8 and 11). Host build only.
//
//   - pc/hub/hublobby.cpp: the lobby (the roster, the live assignment, the race card, the host's actions, Ready and
//     Leave), the track sheet over it, Match found (a quick match's line-up and "Loading in N"), and the lobby after a
//     race (the last race's standings and the Race Again vote); the shared drawing pieces below.
//   - pc/hub/hubload.cpp: the loading screen of an online race (UX1C: landscape 2:1 portrait cards down the left, the
//     event panel on the right), drawn instead of the game's load screen 2D (hooks game_load_2d / game_load_pictures),
//     from the race descriptor (pc/net/race.h) and the local load; the seam below takes the other riders' progress.
#ifndef PC_HUB_HUBUI_H
#define PC_HUB_HUBUI_H

#include "../ui/ui.h"

struct cUIEngine;
struct cUIState;

// ---- the screens (pc/hub/hublobby.cpp) ----
/** The lobby on pc/ui (with online_ui = new; PcHubNewLobby picks it). */
cUIState* PcHubNewLobbyUi(cUIEngine* engine);
/** Match found on pc/ui: the line-up, the server, "Loading in N", then Race ready. */
cUIState* PcHubNewFoundUi(cUIEngine* engine);

// ---- the loading screen's seam for the other riders' progress (pc/hub/hubload.cpp; round H3 feeds it) ----
enum {
    kPcHubLoadUnknown = -1,     ///< nothing heard yet: the card says "loading" (today: the protocol does not carry it)
    kPcHubLoadReady = 101,      ///< at the load barrier
    kPcHubLoadAuto = 0xFE,      ///< past the deadline: AUTO rides until they load and catch up
    kPcHubLoadEmpty = 0xFF      ///< an AI rider or an empty slot
};
/**
 * Slot @p slot's load as the race server last said (UX1.md 8.4's kNetMsgLoadState: 0 .. 100 loading, kPcHubLoad*),
 * @p pingMs its ping (-1: unknown). The loading screen shows it from the next frame; each race starts from unknown.
 */
void PcHubLoadSetSlot(int slot, int state, int pingMs);
/** The time left before the AUTO deadline, ms (-1: none known). */
void PcHubLoadSetDeadline(int msLeft);
struct PcRaceDesc;
/**
 * Round LS: race @p d's event as the lobby names it ("Race", "Slopestyle Jam", "Big Air Showoff", "Free Ride"), with
 * @p heat a match's first heat ("Race  -  Heat 1 of 3"); pc/hub/hubload.cpp.
 */
void PcHubLoadEventLabel(const PcRaceDesc& d, bool heat, char* buf, int size);
/**
 * Round MR2: descriptor @p d's track as the loading and return screens name it without the hub's title: a Marathon
 * run's name ("Peak 2", the game's), else the location's own ("Track" past 16).
 */
const char* PcHubLoadTrackName(const PcRaceDesc& d);
/** Round LS: race @p d's hub event (kPcHubEvent*: the game mode, a free ride's Free Ride); pc/hub/hubload.cpp. */
int PcHubLoadEvent(const PcRaceDesc& d);

// ---- the way back from a race (pc/hub/hubreturn.cpp, round LS) ----
/**
 * The results screen's crossfade into the hub's page: the hub's pages call it last in their pc/ui frame (before
 * PcUiEnd), so the results dissolve over the page's first frames. No-op otherwise.
 */
void PcHubReturnTop(void);
/** hub_return (pc/hub/hubrace.cpp): the hub's page opens now: the crossfade begins (the front end's fade not drawn). */
void PcHubReturnOpened(void);
/** pc/hub/hubrace.cpp: 1 while the next front end's start opens the hub (a hub race under way or just over). */
int PcHubRaceReturning(void);

// ---- shared drawing (pc/hub/hublobby.cpp) ----
/** The orange title plate at the top left ("Lobby", "Online - Race"), sliding in by @p in (0 .. 1). */
void PcHubUiPlate(const char* text, float in);
/** Slot @p slot's player colour (pc/net/colours: P1 blue ... P6 cyan) as a pc/ui colour, alpha @p a. */
unsigned int PcHubUiSlotColour(int slot, float a);
/**
 * Rider @p character's 2:1 portrait in @p r (CHARPIC's small_flat; an ice panel with the name when there is none, an
 * "AI" panel for -1), @p grey for a rider still loading, @p a its opacity. Chamfered as the cards.
 */
void PcHubUiPortrait(const PcUiRect& r, int character, bool grey, float a);
/**
 * Round LU (fork issue #77): the course picture of a track: Track Packs course @p engine's thumbnail (whole, 256 x 256:
 * PcUiThumbImage's large slot; the track browser's cards show it halved) when @p engine names one, else SSX 3 location
 * @p location's (COURSPIC.BIG; 0 .. 16). One course at a time: the lobby, Match found, the loading and results
 * screens. @return 1 with its atlas rect in @p uv, 0 when there is none (no thumbnail made yet: the empty box)
 */
int PcHubUiCoursePicture(int location, const char* engine, float uv[4]);
/** SSX 3 location @p location's name (the game's location table: "Snow Jam" ...; pc/hub/hubload.cpp), or "". */
const char* PcHubLocationName(int location);
/** Round OL1b: 1 once after the test step open:@p name (SSX3_HUB_TEST: the lobby opens that sheet), else 0. */
int PcHubTestOpen(const char* name);
/** Round R3: 1 once after the test step open:@p name:ARG, with ARG in @p arg (open:rider:NAME: a profile sheet). */
int PcHubTestOpenArg(const char* name, char* arg, int size);
/** Round UX2: whether SSX3_HUB_TEST still has a name:NAME step to run (sign-in then opens no keyboard by itself). */
int PcHubTestNaming(void);
/** The empty level / progress slot (HUB.md section 11) at (@p cx, @p cy). */
void PcHubUiLevel(float cx, float cy, float radius, int level, float a);
/** A small badge ("YOU", "AI", "AUTO", "HOST", "READY") at (@p x, @p cy) in @p fill with @p ink. @return its width */
float PcHubUiBadge(float x, float cy, const char* text, unsigned int fill, unsigned int ink, float a);
/** Round K16: a text size, at most @p size, at which @p text's longest word fits @p width (PcUiTextWrap breaks only at
 *  spaces: "Perpendiculous" left a 4:3 panel). */
float PcHubUiFitWord(const char* text, float size, float width);
/** A button (the lobby's Ready / Start, the dialogs' look): focusable @p id. @return its state */
PcUiItemState PcHubUiButton(const char* id, const PcUiRect& r, const char* text, int flags, const char* help,
                            bool primary, float a);

// ---- round K5: online Conquer the Mountain (pc/hub/hubctm.cpp; HUB.md section 74) ----
struct PcHubCtmRider;
struct PcHubMedalsWon;
/** The career's rider card at @p r (the career page's, the loading screen's): the portrait, @p player's name (0:
 *  none), the rider, money, collectibles, the 7 attributes as levels of 11, each peak's medals (@p rider 0: new), and
 *  with @p won (round K19) the medals the rider has won. */
void PcHubCtmCard(const PcUiRect& r, const PcHubCtmRider* rider, int character, const char* player, float a,
                  const PcHubMedalsWon* won = 0);
/** Round K13: a co-op loading screen's career strip under a rider's load card (money, collectibles, medals, the outfit,
 *  the attributes as levels of 11; @p rider 0: a new career's). */
void PcHubCtmStrip(const PcUiRect& r, const PcHubCtmRider* rider, const char* outfit, float a);

// ---- round TV2: matchmaking's track vote and the match lobby (pc/hub/hubvote.cpp; HUB.md section 65) ----
struct PcHubBallotOption;
struct PcHubTrack;
/** Ballot card @p o's event line in a @p format vote: the course type ("Big Air"), "Marathon Jam", a Track Packs
 *  course's event and pack ("Race  -  SSX Tricky"), Random's the format ("Jam"). */
void PcHubVoteLine(const PcHubBallotOption& o, int format, char* buf, int size);
/** A ballot card as PcHubUiVoteCard draws it. */
struct PcHubVoteCard {
    const PcHubBallotOption* option;
    int format;                 ///< the vote's PcHubFormat (Random's line)
    bool mine;                  ///< your vote (the orange edge and the tick)
    bool winner;                ///< decided: it won (the lime edge, a little larger)
    float dim;                  ///< its opacity (decided: 0.45 for a card that lost)
    float flip;                 ///< Random's win: 0 .. 1 the flip to @p drawn (-1: none)
    const PcHubTrack* drawn;    ///< Random's drawn track (0: not decided)
    int voters;                 ///< the voters' chips: names, slots (colours), yours
    const char* voterNames[6];
    int voterSlots[6];
    bool voterYou[6];
    float focus, shine;         ///< the focus treatment (PcUiItemState's)
};
/** Ballot card @p c in @p r at @p a: the picture (Random's "?"), the tag, the count, the name, the line, the chips. */
void PcHubUiVoteCard(const PcUiRect& r, const PcHubVoteCard& c, float a);
/** The vote's timer ring at (@p cx, @p cy): the time left @p frac (0 .. 1) as an orange arc, @p text inside. */
void PcHubUiVoteRing(float cx, float cy, float radius, float frac, const char* text, float a);
/** A match lobby rider's state chip (PcHubWhere; -1: an AI rider's) right-aligned at @p right. @return its width */
float PcHubUiWhereChip(float right, float cy, int where, float a);
/** Your vote's tick (@p size square) at (@p x, @p y). */
void PcHubUiCheck(float x, float y, float size, unsigned int colour);
/**
 * The late rider's note (HUB.md 63.4): @p text (the hub's words, PcHubTakeLateNote: "Your group started the next
 * event." or "Your match lobby closed.") with OK and Search again, as a dialog (call it each frame while it is up).
 * @return the button chosen (1: Search again), else -1
 */
int PcHubLateNote(const char* text, int* searchAgain);

// ---- round R3: the Profile view (pc/hub/hubprofile.cpp; HUB.md section 53) ----
/** The level hexagon in frame @p frame's colours ("plain", "powder" ...; 0: plain), the level's number in it. */
void PcHubUiLevelFrame(float cx, float cy, float radius, int level, const char* frame, float a);
/** A rank chip ("Gold II +20": the change green or red; @p change kPcHubNoChange: the label alone, "Placement 3/5")
 *  at (@p x, @p cy) in its tier's colour. @return its width */
float PcHubUiRankChip(float x, float cy, const char* label, int change, float a);
/** PcHubUiRankChip's width. */
float PcHubUiRankChipWidth(const char* label, int change);
struct PcHubLadderLine;
/** Round LM: a results row's rank mark at (@p x, @p cy): the badge and the RP change, no rank words (the placement's
 *  badge and "3/5"; "Placed"; "No-show"); @p draw false measures only. @return its width */
float PcHubUiRankMark(float x, float cy, const PcHubLadderLine& l, float a, bool draw);
/** What the Profile tab asks its screen to do (PcHubProfileTab's return). */
enum PcHubProfileAction { kPcHubProfileNone = 0, kPcHubProfileSignOut = 1 };
/** The Profile tab (your own: every section) in @p area; @p over: a sheet or dialog is up (no keys). @return the
 *  action (PcHubProfileAction) */
int PcHubProfileTab(const PcUiRect& area, float in, bool over);
/** The Profile tab's prompts (Select, Order, Matches). @return their count */
int PcHubProfileTabPrompts(int* actions, const char** labels, int max);
/** 1 when the tab's Back belongs to it (a match's detail is open): the screen leaves Back to it. */
bool PcHubProfileTabBack(void);
/** Opens rider @p name's profile sheet (0 / "": yours) over the screen; @p why for the log. */
void PcHubProfileSheetOpen(const char* name, const char* why);
/** 1 while the profile sheet is up. */
int PcHubProfileSheetShown(void);
/** The profile sheet over the screen (a layer; Back closes it): a screen calls it last. @return 1 while it is up */
int PcHubProfileSheetBuild(void);
/** The sheet's prompts (Select, Order, Close). @return their count */
int PcHubProfileSheetPrompts(int* actions, const char** labels, int max);

// ---- round LB3: the Records view (pc/hub/hubrecords.cpp; HUB.md section 41) ----
/**
 * The Records view opens: on board @p board (its track focused), on your bests (@p bests), or as it was left (0).
 * The view keeps its board, peak and view between opens.
 */
void PcHubRecordsOpen(const char* board, bool bests);
/**
 * The Records view in canvas rect @p area at @p in (0 .. 1): with @p picker the picker (Your bests, the peak, the
 * tracks) on the left and the board or your bests on the right; without, the board alone (the lobby's sheet). It
 * fetches what it shows (pc/hub's records reads: each once a minute at most) and draws the loading, empty and error
 * states. Call it each frame inside the screen's pc/ui frame; Back stays the screen's.
 */
void PcHubRecordsBuild(const PcUiRect& area, float in, bool picker);
/** The view's own prompt-bar entries (at most @p max) into @p actions / @p labels. @return their count */
int PcHubRecordsPrompts(int* actions, const char** labels, int max);

// ---- round H4: the rider scene (pc/hub/hubscene.cpp; HUB.md section 17) ----
/** One rider of the scene. */
struct PcHubSceneRider {
    int character;              ///< 0-9 (-1: none: an AI or open slot shows no rider)
    const unsigned short* items;    ///< their look (PcHubLook::items); ignored for you (your career gear)
    const char* name;           ///< the tag's name
    const char* sub;            ///< the tag's second line (the character, the status), or 0
    int level;                  ///< the tag's level slot (0: drawn empty, HUB.md section 11)
    int slot;                   ///< the player colour (PcHubUiSlotColour)
    bool you;
};
/**
 * Match found's staging: shows @p n riders (you first) standing in the canvas rects @p stages (their feet on a rect's
 * bottom edge, the front rider as tall as it; riders go to the stages in turn, each stage's in an arc, its first in
 * front at the middle), their name tags at @p alpha. Call it every frame from the screen's build(), before the panels
 * (they draw over the tags). A rider whose character or look changed reloads; the others stay. Round TV2: @p places
 * (> 0) spaces each stage for that many riders whatever it holds, so a rider added later (a joiner of the track vote)
 * takes the next place and the others stay where they stand.
 */
void PcHubScene(const PcHubSceneRider* riders, int n, const PcUiRect* stages, int nStages, float alpha,
                int places = 0);
/**
 * Round H4C: the hero shot (the lobby, the hub's Play tab; HUB.md section 19). Shows @p n riders (you first) in one
 * formation in the world: you in front, the others behind and to the sides. The camera frames the focused rider full
 * body in the canvas rect @p frame (centred across it, the head at its top, the feet at its bottom); the others stand
 * around it, behind the panels where they fall. @p focusSlot is the PcHubSceneRider::slot to focus (-1, or a slot with
 * no rider: you); when it changes the camera moves to that rider in about half a second, eased (the riders never
 * move). Small name tags above the heads at @p alpha. Call it every frame from the screen's build(), before the
 * panels (they cover the tags behind them). Round H7: no tag's top above @p tagTop (the lobby: below its header row,
 * the code chip and its buttons; HUB.md 22.6). Round UX2: a tag that would meet one of the @p avoidCount rects
 * @p avoid (the panels in front) or another tag is not drawn, rather than drawn cut or over one; the focused rider's
 * tag is kept first, then the nearest riders' (HUB.md 28.4).
 */
void PcHubSceneHero(const PcHubSceneRider* riders, int n, const PcUiRect& frame, int focusSlot, float alpha,
                    float tagTop = 0.0f, const PcUiRect* avoid = 0, int avoidCount = 0);
/** The hero shot's frame: the rider's head at y 185 and its feet at 905 (the idle pose stands a little lower: its
 * soles about 935, clear of the prompt bar), between @p left and @p right on the canvas. */
inline PcUiRect PcHubSceneHeroFrame(float left, float right)
{
    PcUiRect r = {left, 185.0f, right - left, 720.0f};
    return r;
}
/** Ends the scene: its riders hidden, FE rider 1 handed back to player 2. A screen without the scene calls it. */
void PcHubSceneHide(void);

// ---- round S3: friends and parties on pc/ui (pc/hub/hubsocial.cpp; SOCIAL.md 6, HUB.md section 55) ----
/** The action sheet's items (PcHubSocialActions' @p acts: 1 << each). */
enum PcHubSocialAct {
    kPcHubActProfile = 0,
    kPcHubActMakeSpectator,     ///< round SV2: the lobby host's move of a rider to spectator (PcHubSocialTaken)
    kPcHubActMakeRider,         ///< round SV2: the lobby host's move of a spectator to rider (PcHubSocialTaken)
    kPcHubActRemoveLobby,       ///< the lobby host's Remove (the host acts on it: PcHubSocialTaken)
    kPcHubActInviteParty,
    kPcHubActInviteLobby,
    kPcHubActAddFriend,
    kPcHubActAccept,
    kPcHubActRemoveFriend,      ///< (a confirm dialog first)
    kPcHubActBlock,             ///< (a confirm dialog first)
    kPcHubActUnblock,
    kPcHubActPromote,           ///< the party leader's: make leader
    kPcHubActKick,              ///< the party leader's: remove from the party (a confirm dialog first)
    kPcHubActClose,
    kPcHubSocialActs
};
/** PcHubFriendsTab's ask: open Add friend's keyboard (the screen owns the game's keyboard). */
enum { kPcHubFriendsKeyboard = 1 };
/** The Friends tab's label: "Friends", or "Friends 2" with requests and invites waiting (@p narrow: no count). */
const char* PcHubFriendsTabLabel(char* out, int size, bool narrow);
/** The requests and invites waiting (the tab's count). */
int PcHubFriendsWaiting(void);
/** The Friends tab in @p area (@p over: a sheet or dialog over it). @return kPcHubFriendsKeyboard or 0 */
int PcHubFriendsTab(const PcUiRect& area, float in, bool over);
/** Add friend's keyboard gave @p name: the request goes (an invalid name: a toast). */
void PcHubFriendsTyped(const char* name);
/** The Friends tab's prompt bar (before the screen's Back). @return how many */
int PcHubFriendsPrompts(int* actions, const char** labels, int max);
/** 1 while a social sheet or confirm dialog is up (the host's Back, tabs and Square wait). */
int PcHubSocialOverlayShown(void);
/** The social sheets and dialogs, over everything (each host calls it after its own sheets and the profile sheet). */
void PcHubSocialOverlays(void);
/** The overlays' prompt bar. @return how many */
int PcHubSocialOverlayPrompts(int* actions, const char** labels, int max);
/** Opens the action sheet about rider @p name: items @p acts, plus (@p withRider) the rider's social items. */
void PcHubSocialActions(const char* name, unsigned int acts, bool withRider);
/** The action the host acts on itself (kPcHubActRemoveLobby; round SV2: kPcHubActMakeSpectator, kPcHubActMakeRider)
 *  chosen since the last call (-1: none); its rider:
 *  PcHubSocialTakenName. */
int PcHubSocialTaken(void);
const char* PcHubSocialTakenName(void);
/** The lobby's "Invite a friend" sheet (an open slot's Confirm). */
void PcHubInviteSheetOpen(void);
/** Asks "Leave the party?" (the overlays draw it). */
void PcHubSocialLeaveParty(void);
/** Closes any social sheet or dialog (a screen going away). */
void PcHubSocialClose(void);
/** The Play tab's party card at (@p x, @p y), @p w wide. @return its height (negative: the alone tile was activated:
 *  the host opens the Friends tab) */
float PcHubPartyCard(float x, float y, float w, float in, bool over);
/** The Play tab's invite banner (the newest invite; 6.3). @return its height (70) or 0 (none) */
float PcHubInviteBanner(float x, float y, float w, float in, bool over);
/** The party's riders for the hero shot (you first; up to @p max), each with @p sub's line. @return how many */
int PcHubPartyScene(PcHubSceneRider* out, char (*sub)[48], int max);
/** The profile sheet's social buttons for rider @p name in @p row (Add friend, Invite to party, Block). */
void PcHubSocialButtons(const char* name, const PcUiRect& row, float in);
/** The party card's Invite asks for the Friends tab (PcHubSocialTakeOpenFriends: the hub takes it, once). */
void PcHubSocialOpenFriends(void);
int PcHubSocialTakeOpenFriends(void);
/** SSX3_HUB_TEST's open:social:WHAT (recent, sent, blocked, settings, invite, actions:NAME, block:NAME, leave). */
void PcHubSocialTestOpen(const char* what);

struct PcHubReplay;

// ---- round RP3: replays (pc/hub/hubreplays.cpp; docs/online/REPLAYS.md 14, HUB.md 64) ----
/** Where a watch was started: the page the hub opens again after it. */
enum PcHubWatchFrom { kPcHubWatchFromReplays = 0, kPcHubWatchFromLobby = 1 };
/** PcHubReplaysTab's ask: open the replay code's keyboard (the screen owns the game's keyboard). */
enum { kPcHubReplaysKeyboard = 1 };
/** The Replays tab in @p area (@p over: a sheet or dialog over it). @return kPcHubReplaysKeyboard or 0 */
int PcHubReplaysTab(const PcUiRect& area, float in, bool over);
/** The Replays tab's prompt bar (before the screen's Back). @return how many */
int PcHubReplaysPrompts(int* actions, const char** labels, int max);
/** The code's keyboard gave @p text: a code shows its replay (another text: a toast). */
void PcHubReplaysTyped(const char* text);
/**
 * The Last match card's replay band in @p r (the match's code with Copy, Save / Saved, Watch: "Preparing" until the
 * hub has its log) for replay @p code (8 characters). @p over: a sheet or dialog over the card.
 */
void PcHubReplayBand(const PcUiRect& r, const char* code, float in, bool over);
/** The band's height (0: none: the service gave the match no replay). */
float PcHubReplayBandHeight(const char* code);
/**
 * Starts watching replay @p code (its info known and playable here: PcHubReplayWhyNot gives ""): the log into the
 * replay cache (kept when it is there), then RP1's viewer in this process (pc/net nethub.h PcNetHubReplayOpen); the
 * hub opens the page @p from (PcHubWatchFrom) again after it. @return 1 when it starts
 */
int PcHubWatchStart(const char* code, int from);
/** The watch's frame (PcHubUpdate's, every hub page's frame): the download, the view's open and its start. */
void PcHubWatchFrame(void);
/** 1 while a watch is under way (the download to the view's end). */
int PcHubWatching(void);
/** 1 while the code being watched is @p code and the watch has not reached the game yet (its button: Opening). */
int PcHubWatchOpening(const char* code);
/**
 * Why replay @p r cannot be watched now, in the player's words ("Preparing", "Changed in 0.9.3", "Update Track
 * Packs to watch", the pack it needs), into @p why; "" when it can. @return @p why
 */
const char* PcHubReplayWhyNot(const PcHubReplay& r, char* why, int size);
/** hub_return (pc/hub/hubrace.cpp): after a watch, the hub's page it left (or the viewer again). @return 1 pushed */
int PcHubWatchReturn(struct cUIEngine* ui);
/** 1 while the next front end's start ends a watch (hubreturn's screen: its words; no screen on a restart). */
int PcHubWatchReturning(void);
/** 1 when that start restarts the view (Watch again): no return screen. */
int PcHubWatchRestarting(void);
/** The return screen's foot ("Back to Replays", "Back to the lobby"). */
const char* PcHubWatchBackText(void);
/** Your slot in the watched replay (-1: you did not ride in it). */
int PcHubWatchYouSlot(void);
/** The code of the replay being watched, shown ABCD-EFGH, into @p out (10+ bytes). @return 1, 0 with no watch */
int PcHubWatchCode(char* out, int size);
/** pc/hub/hublobby.cpp: the lobby's next screen opens on the Last match view (back from its replay). */
void PcHubLobbyOpenLast(void);
/** 1 once after PcHubLobbyOpenLast (the lobby's screen takes it). */
int PcHubLobbyTakeOpenLast(void);


#endif /* PC_HUB_HUBUI_H */
