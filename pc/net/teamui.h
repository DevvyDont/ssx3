// pc/net/teamui.h: the drawing the team events and the co-op prompts share (round DUOUI; docs/online/CTM3_TECH.md 11):
// the card (the game's own radio box, at its place), the standings by team over the game's two tables (overlays 10 and
// 11), and each prompt's sound. Host build only. Presentation only: nothing here reads back into the simulation.
#ifndef PC_NET_TEAMUI_H
#define PC_NET_TEAMUI_H

struct cOVStateHUD1P;
struct cUIState;

/** What a prompt sounds like: the game's own menu sounds (cSSXAudio::MenuSound), by what the prompt is. */
enum PcUiSound {
    kPcUiSilent = 0,
    kPcUiTransport,                 ///< a Transport request
    kPcUiAsk,                       ///< another question (an event's gate, a Big Challenge)
    kPcUiNews,                      ///< an answer came, a notice
    kPcUiAccept,                    ///< this player's yes
    kPcUiDecline,                   ///< this player's no
    kPcUiRefused,                   ///< the partner's no, no answer, not possible
    kPcUiPanel                      ///< standings and results: the game's panels
};

enum { kPcCardLines = 4 };

/** One card: a heading, up to three lines, a line of buttons. */
struct PcCard {
    int key;                        ///< the prompt it is (its kind and tick): its sound plays once a key
    int sound;                      ///< PcUiSound
    int dark;                       ///< bit i: line i in the box's dark text (what is known; the light: what it is about)
    char head[24];
    char line[kPcCardLines - 1][64];
    char buttons[64];               ///< "@cross Yes   @triangle No   0:13", "" none
};

/**
 * A frame of the HUD's card: @p want (null: none) slides in as the radio's does, stays while it is wanted, and slides
 * out. A wanted card with another key takes the box over. Between PcNetCardBegin and PcNetCardEnd. Its first frame
 * plays its sound (PcUiSoundOnce).
 */
void PcCardFrame(cOVStateHUD1P* h, const PcCard* want);
/** The card alone, at once (beside the pause menu): its top left at (@p x, @p y), without its buttons. */
void PcCardAt(cOVStateHUD1P* h, const PcCard* c, float x, float y);
/** 1 while a card stands at the radio's place (the speed and the radio wait). */
int PcCardUp(void);
/** Its top edge, of the picture's height (1: no card). */
float PcCardTop(void);
/** Forgets the card shown (a race's load); the prompts sounded stay (their keys are the segment's). */
void PcCardReset(void);

/**
 * Sound @p sound for the prompt @p key (named @p what in the log), once: not again for a key sounded before (a
 * rollback's or a catch-up's repeated ticks, a player who comes back to the same prompt). Outside the simulation's
 * sounds, so no re-simulation repeats or stops it.
 */
void PcUiSoundOnce(int sound, int key, const char* what);

/** A text in the HUD's font (@p fe: the front end's), its top at @p y, @p align -1 left, 0 middle, 1 right. */
void PcTeamText(cOVStateHUD1P* h, int fe, const char* text, float x, float y, int align, float scale,
                const float argb[4], int layer);
/** PcTeamText over the world: the HUD's font with a dark edge all round. */
void PcTeamOutlined(cOVStateHUD1P* h, const char* text, float x, float y, int align, float scale,
                    const float argb[4], int layer);
/** The width of @p text in the HUD's font at scale 1. */
float PcTeamWidth(cOVStateHUD1P* h, const char* text);
/** What a prompt or a table counts down, apart from its words and the same everywhere: "0:19". */
void PcCountText(int seconds, char* out, int size);
void PcTeamQuad(cOVStateHUD1P* h, float x, float y, float w, float ht, const float argb[4], int layer);
/** Moves the draws that follow to the group placed from (@p x, @p y) (a HUD at a wide picture keeps to its edges). */
void PcTeamGroup(float x, float y);

enum { kPcTableRows = 6, kPcTableCells = 5 };

/** A row of the standings: rank, name, and three columns ("" empty). */
struct PcTableRow {
    char cell[kPcTableCells][28];
    int team;                       ///< the team whose colour its name has, -1: the table's own
    int member;                     ///< 1: a rider listed under its team's name (set in)
};

/** The standings by team: overlay 10's five columns (a heat's), or overlay 11's three and a drawn one (the final). */
struct PcTable {
    char title[40];                 ///< the second line ("Heat 1 Standings")
    char head[3][12];               ///< the last three columns' heads ("" none)
    int rows;
    PcTableRow row[kPcTableRows];
    int barFrom[kPcTableRows];      ///< by team shown: its bar's first row,
    int barRows[kPcTableRows];      ///<   its rows,
    int barTeam[kPcTableRows];      ///<   its team
    int bars;
    int line;                       ///< a line between this many rows and the next: who goes on (0 none)
    int wide;                       ///< a heat's columns: 1 scores (long), 0 places
    char help[80];                  ///< what it means for this player
    char menu[32];                  ///< the menu's one row
};

/** Fills the heat standings @p state (cOVState_HEAT_STANDINGS, its screens made) with @p t. */
void PcTableHeatFill(cUIState* state, const PcTable* t);
/** Its menu's row: @p text. */
void PcTableHeatMenu(cUIState* state, const char* text);
/** Fills the final standings @p state (cOVState_FINAL_STANDINGS, the game's own filling done). Its medals: PcTableMedal. */
void PcTableFinalFill(cUIState* state, const PcTable* t);
/** The final standings' menu row: @p text (any event's: the table need not be ours). */
void PcTableFinalMenu(cUIState* state, const char* text);
/** The final standings @p state filled by the game, its first two rows one duo's: their names in @p team's colour. Each
 * frame. */
void PcTableFinalDuo(cUIState* state, int team);
/** Medal icon @p icon (0 gold, 1 silver, 2 bronze) of the final standings beside row @p row (0-based), or hidden (-1). */
void PcTableMedal(cUIState* state, int icon, int row);
/** After each update of @p top, the UI's top state: the table's columns where this layout has them (an entrance may
 *  move them back). */
void PcTableFrame(cUIState* top);
/** What the table adds to the game's: the teams' bars, the line, the final's extra column. After @p state is drawn. */
void PcTableDraw(cOVStateHUD1P* h, cUIState* state);
/** 1 when @p state is the table filled last. */
int PcTableOn(const cUIState* state);
/** Whether any screen has one now (the spectate prompt keeps away). */
int PcTableUp(void);

#endif // PC_NET_TEAMUI_H
