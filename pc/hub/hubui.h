// pc/hub/hubui.h: round UX4's online screens on pc/ui (notes/online/UX1.md sections 2.2, 8 and 11). Host build only.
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
/** SSX 3 location @p location's name (the game's location table: "Snow Jam" ...; pc/hub/hubload.cpp), or "". */
const char* PcHubLocationName(int location);
/** The empty level / progress slot (HUB.md section 11) at (@p cx, @p cy). */
void PcHubUiLevel(float cx, float cy, float radius, int level, float a);
/** A small badge ("YOU", "AI", "AUTO", "HOST", "READY") at (@p x, @p cy) in @p fill with @p ink. @return its width */
float PcHubUiBadge(float x, float cy, const char* text, unsigned int fill, unsigned int ink, float a);
/** A button (the lobby's Ready / Start, the dialogs' look): focusable @p id. @return its state */
PcUiItemState PcHubUiButton(const char* id, const PcUiRect& r, const char* text, int flags, const char* help,
                            bool primary, float a);

#endif /* PC_HUB_HUBUI_H */
