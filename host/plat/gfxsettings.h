// Host platform layer: plat/gfxsettings, the settings behind the PC's Graphics Options menu (round O2; the spec is
// notes/port/OPTIONS.md, the keys notes/port/SETTINGS.md). Never compiled by the PS2 build. C API for pc/ and host/.
//
// One row of the menu is one name here (the spec's key, or a row made of several keys: resolution, refresh,
// perf_<item>). For each row: its choices (PlatGfxChoices: value + label, dynamic where the spec says so: display
// modes, monitors, refresh rates), its effective value (PlatGfxValue), and a change (PlatGfxSet) that applies at once
// and is written to settings.ini (PlatSettingSet). Sliders (brightness) have a range instead of choices;
// the field of view (fov_vertical) is pc/graphicsoptions.cpp's.
//
// Display rows (window_mode, resolution, refresh, monitor) can be tried and reverted: PlatGfxDisplayBegin snapshots
// them, PlatGfxSet then applies the changes but holds their write to settings.ini until PlatGfxDisplayConfirm;
// PlatGfxDisplayRevert puts the snapshot back (applied, nothing written). The 15 s timer is the menu's.
//
// Staging (round O3, the menu's Apply): PlatGfxStage is PlatGfxSet into a staged view (nothing applied or written);
// PlatGfxValue / Choices / RowActive answer from that view while PlatGfxStagedView is on, so dependent rows follow
// the staged values; PlatGfxCommit applies and writes them all (the display keys through PlatGfxDisplayBegin, kept
// or reverted together), PlatGfxDiscard drops them. PlatGfxSet itself (the console's `set`) applies at once as before.
//
// Threads: call from the game's main thread (the front end, the console). Changes that touch the window or the GPU
// are applied by the window's thread at its next frame (the same thread: the D3D11 back end pumps there).
#ifndef HOST_PLAT_GFXSETTINGS_H
#define HOST_PLAT_GFXSETTINGS_H
#ifdef __cplusplus
extern "C" {
#endif

enum {
    kPlatChoiceValueMax = 40,   ///< a choice's value, with its terminating 0
    kPlatChoiceLabelMax = 48,   ///< a choice's label (ASCII, sentence case; the menu shows about 11 characters)
    kPlatChoicesMax = 128       ///< the most choices a row lists (display modes, the field of view's degrees)
};

/** One choice of a row: the value PlatGfxSet takes and PlatGfxValue returns, and the label the menu shows. */
typedef struct {
    char value[kPlatChoiceValueMax];
    char label[kPlatChoiceLabelMax];
} sPlatChoice;

/**
 * The choices of row @p row (up to @p max into @p out), in the menu's order. An effective value that is not in the
 * list (a hand-edited settings.ini: fps = 100) is added at its place, labelled "100 (custom)". @return the number of
 * choices; 0 for a slider (PlatGfxRange) or an unknown row
 */
int PlatGfxChoices(const char* row, sPlatChoice* out, int max);

/** The index in @p choices (@p n of them, PlatGfxChoices') of row @p row's effective value, or -1. */
int PlatGfxChoiceIndex(const char* row, const sPlatChoice* choices, int n);

/**
 * Row @p row's effective value into @p buf (@p size bytes): what the game uses now (a menu change, else the
 * environment's SSX3_<KEY>, else settings.ini, else the default). @return @p buf ("" for an unknown row)
 */
const char* PlatGfxValue(const char* row, char* buf, int size);

/**
 * A slider row's range: brightness 0..100 (50 = PS2). (Round F2: the field of view row, fov_vertical, is the
 * vertical angle in degrees, or default for the PS2's: PlatGfxValue / PlatGfxSet; pc/graphicsoptions.cpp makes its
 * choices.)
 * @return 1, or 0 when @p row is not a slider
 */
int PlatGfxRange(const char* row, int* min, int* max, int* step);

/**
 * Sets row @p row to @p value (a choice's value, or a slider's number): applied at once, written to settings.ini
 * (held while a display change is being tried, PlatGfxDisplayBegin). texture_pack applies to the textures loaded
 * after it (the next race or menu load). @return 1, or 0 (an unknown row or a value it does not take)
 */
int PlatGfxSet(const char* row, const char* value);

/**
 * 1 when row @p row means something now: refresh only in exclusive fullscreen, monitor only with several monitors,
 * resolution not in borderless (the monitor's own size), aspect_scaling only with a fixed aspect; else 0 (shown
 * greyed, or skipped: the menu's choice).
 */
int PlatGfxRowActive(const char* row);

/**
 * Round D2: a note the menu adds to row @p row's help line: why DLSS / DLAA is not offered ("DLSS: needs an NVIDIA
 * RTX GPU.") on the upscaling, antialiasing and dlss_preset rows. @return the note, or "" (a static buffer)
 */
const char* PlatGfxRowNote(const char* row);
/** 1 for the display rows (window_mode, resolution, refresh, monitor): the menu asks "Keep these settings?". */
int PlatGfxIsDisplayRow(const char* row);

/** Snapshots the display rows; their changes from now on apply but are not written until confirmed. */
void PlatGfxDisplayBegin(void);
/** Keeps the display changes since PlatGfxDisplayBegin: writes them to settings.ini. */
void PlatGfxDisplayConfirm(void);
/** Puts the display rows back as they were at PlatGfxDisplayBegin (applied at once; settings.ini unchanged). */
void PlatGfxDisplayRevert(void);
/** 1 between PlatGfxDisplayBegin and its confirm / revert. */
int PlatGfxDisplayPending(void);

/** Round O3: stages row @p row = @p value (as PlatGfxSet, in the staged view; a change back is dropped). @return 1 */
int PlatGfxStage(const char* row, const char* value);
/** Round O3: 1 = the queries above answer from the staged view, 0 = from the settings. @return the previous state */
int PlatGfxStagedView(int on);
/** Round O3: the number of staged keys (each differs from its setting). */
int PlatGfxStagedCount(void);
/** Round O3: 1 when row @p row's value in the staged view differs from the settings'. */
int PlatGfxRowStaged(const char* row);
/** Round O3: drops every staged change. */
void PlatGfxDiscard(void);
/**
 * Round O3: applies and writes every staged change, then drops them. Display keys among them start a display try
 * first (PlatGfxDisplayBegin: confirm or revert follows; PlatGfxDisplayPending says so). @return the keys applied
 */
int PlatGfxCommit(void);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_GFXSETTINGS_H */
