// pc/ui/ui.h: the PC port's own menu layer (round UX2; docs/online/UX1.md sections 3 and 4). Host build only.
//
// A screen of the online menus is a thin cFEState of the game (the FE keeps its backdrop, transitions and sounds);
// its 2D is drawn here instead of with the game's widgets. Immediate style: every frame the screen calls
// PcUiBegin, builds its groups from the client's model (PcHub) with the calls below, and PcUiEnd hands the list to
// the host's pass (host/gfx/uipass.h: D3D11 one draw call a run of shapes; the software back end into its dumps).
//   - **Canvas:** units of a 1080-high picture, as wide as the picture's shape (1440 at 4:3, 1920 at 16:9, 2520 at
//     21:9). Groups anchor to the safe area's edges (64 units in; the setting ui_width caps its width), nothing
//     stretches (memory native-ui-no-stretch).
//   - **Ids:** every focusable item and every animated group has a stable name; a small table keeps its focus
//     blend, age (slide / fade in) and shine.
//   - **Focus:** items register their box each frame; the next frame's input moves the focus among them: spatial
//     navigation (the gap to the next edge in the direction, nothing when they overlap across it, else twice the
//     centre distance), hover focuses, click selects. Layers (a sheet over the screen): only the top one's items take
//     input; the focus comes back to the item it left when a layer closes.
//   - **Actions:** Confirm (Cross / A / Enter), Back (Triangle / Y / Esc: the game's convention), Alt (Square / X),
//     Option (Circle / B), TabPrev / TabNext (L1 / R1), from the game's own input (the state's onInputBegin: pad and
//     keyboard through cPCPadDevice) and the mouse (plat/pointer: hover, click, wheel = up / down). The prompt bar
//     shows what works, by name, with the glyphs of the device in use: the game's button page (helpbutton_ps2) for
//     PlayStation pads, the port's atlases for Xbox / Switch (pc/assets/prompts), key caps for the keyboard; its
//     entries are clickable.
//   - **Assets:** the game's own, read from the user's disc when the first screen opens (pc/ui/uiassets.cpp): the
//     button page and the pictures; nothing is added to the game's heaps or texture slots.
//   - **Text** (round H8, pc/ui/uitext.cpp): no font of pc/ui's own. Every string is the game's: the front end's
//     menu font (FEFONT.SFN as the game loaded it) drawn by the game's cFont::text into the renderer, its draws moved
//     into pc/ui's list in order and drawn by each back end's own 2D drawing (the front-end text's texture, sampler
//     and blend); widths by cFont::textExtent.
// No simulation effect: pc/ui reads the model and the input, and never touches race state.
#ifndef PC_UI_UI_H
#define PC_UI_UI_H

/** A box on the canvas. */
struct PcUiRect {
    float x, y, w, h;
};

/** The named actions (the prompt bar shows them by these). */
enum PcUiAction {
    kPcUiConfirm = 0,
    kPcUiBack,
    kPcUiAlt,
    kPcUiOption,
    kPcUiTabPrev,
    kPcUiTabNext,
    kPcUiUp,
    kPcUiDown,
    kPcUiLeft,
    kPcUiRight,
    kPcUiView,                  ///< round HL2: the pad's Select (View / Share / -), the keys' Tab: a page's other view
    kPcUiActions
};

/** PcUiItem's flags. */
enum PcUiItemFlags {
    kPcUiDisabled = 1,          ///< focusable, but Confirm only shakes it (the help line says why)
    kPcUiDefault = 2,           ///< takes the focus when its layer opens
    kPcUiFlip = 4,              ///< left / right change its value (state.flip) instead of moving the focus
    kPcUiNoPointer = 8          ///< round TB: the mouse neither hovers nor clicks it (a card scrolled out of view: the
                                ///< pad and the keys still reach it, and the screen scrolls it in)
};

/** What PcUiItem reports for this frame. */
struct PcUiItemState {
    bool focused;
    bool activated;             ///< Confirm or a click on it (not when disabled)
    bool refused;               ///< Confirm on it while disabled
    int flip;                   ///< -1 / +1: left / right on a kPcUiFlip item (a wheel step on it too)
    float focus;                ///< 0 .. 1: the focus treatment's blend (120 ms)
    float shine;                ///< 0 .. 1: the shine across it after it took the focus (500 ms), else 0
};

/** Text alignment and style (PcUiText's flags). */
enum PcUiTextFlags {
    kPcUiAlignLeft = 0,
    kPcUiAlignCentre = 1,
    kPcUiAlignRight = 2,
    kPcUiShadow = 4,            ///< the front end's drop shadow (cUIText's offset; pc/ui's dark colour)
    kPcUiBold = 8               ///< round H8: no game equivalent (the font has one weight): the regular weight
};

/** Colours, 0xAABBGGRR. */
const unsigned int kPcUiInk = 0xFFFFF7EAu;          ///< text (#eaf7ff)
const unsigned int kPcUiMuted = 0xFFEAD6A9u;        ///< secondary text (#a9d6ea)
const unsigned int kPcUiSoft = 0xFFF2E3BFu;         ///< tile body text (#bfe3f2)
const unsigned int kPcUiSmall = 0xFFEAD39Fu;        ///< small captions (#9fd3ea)
const unsigned int kPcUiOrange = 0xFF226AFFu;       ///< focus and primary (#ff6a22)
const unsigned int kPcUiLime = 0xFF3CF0B8u;         ///< ready, ping, found (#b8f03c)
const unsigned int kPcUiAmber = 0xFF3DC2FFu;        ///< waits, banners (#ffc23d)
const unsigned int kPcUiRed = 0xFF4E4EFFu;          ///< errors
const unsigned int kPcUiWhite = 0xFFFFFFFFu;

// ---- frame ----
/** Starts a frame: the canvas, the mouse, the queued actions moved onto last frame's items. */
void PcUiBegin(void);
/** Ends it: the list goes to the host's pass. */
void PcUiEnd(void);
/** Drops the focus and the layers' memory (a screen opens). */
void PcUiReset(void);
/**
 * Logs the frames' cost since the last report (pc/ui's build, the host pass's CPU time, the quads; also at
 * PcUiReset and every 3600 frames) as `[ui] cost (@p why)`: a screen leaving calls it.
 */
void PcUiCostReport(const char* why);
/** The canvas's width (1080 high). */
float PcUiWidth(void);
/** The safe area: 64 units in from the canvas's edges, at most ui_width wide (centred). */
PcUiRect PcUiSafe(void);
/** The frame clock in ms (pc/ui's own frames at 59.94 Hz: deterministic for frame dumps). */
unsigned int PcUiNowMs(void);
/** The whole list's opacity (a screen fading out as it leaves). */
void PcUiSetOpacity(float alpha);
/**
 * Round LS: a mark in this frame's list (PcUiFadeSince): what is drawn after it can be faded on its own, e.g. a screen
 * dissolving over the page drawn under it in the same frame.
 */
struct PcUiMarkPos {
    int quads, textVertices;
};
PcUiMarkPos PcUiMark(void);
/** Round LS: everything drawn since @p mark (its shapes and its text) at @p alpha of its opacity. */
void PcUiFadeSince(const PcUiMarkPos& mark, float alpha);

// ---- input ----
/** Queues @p action (PcUiAction) for the next frame (the state's onInputBegin, the prompt bar's clicks). */
void PcUiPushAction(int action);
/** 1 when @p action came this frame and no item took it (Back, Alt, Option, the tabs); it is then taken. */
int PcUiTake(int action);
/** 1 when the mouse clicked inside @p r this frame (a non-focusable hit area: tabs, the docked search). */
int PcUiClicked(const PcUiRect& r);

// ---- items and layers ----
/** Opens layer @p name over the screen (a sheet): its items take the input until PcUiPopLayer. */
void PcUiPushLayer(const char* name);
void PcUiPopLayer(void);
/**
 * Registers focusable item @p id with box @p r on the current layer; @p help is the line the prompt bar shows while
 * it has the focus (may be 0). @return this frame's state
 */
PcUiItemState PcUiItem(const char* id, const PcUiRect& r, int flags, const char* help);
/** The help line of the focused item ("" when none). */
const char* PcUiHelp(void);
/** 1 when the pad or the keys moved the focus this frame (the screen plays its navigation sound). */
int PcUiFocusMoved(void);
/** Moves the focus to item @p id (it takes it next frame). */
void PcUiFocus(const char* id);
/** 0 .. 1 over @p ms since @p id was first drawn (slide / fade in); restarts after it was gone a frame. */
float PcUiAppear(const char* id, float ms);

// ---- drawing (canvas units) ----
/**
 * A box: @p fill to @p fill2 (left to right, or top to bottom when @p vertical), corners rounded by @p radius
 * (> 0) or the panels' chamfer (< 0: the top-right and bottom-left corners cut by -radius), an inner outline of
 * @p stroke in @p line.
 */
void PcUiBox(const PcUiRect& r, unsigned int fill, unsigned int fill2, bool vertical, float radius, unsigned int line,
             float stroke);
/** A box slanted by @p skew (its top moves right by skew per unit above its middle), @p fill to @p fill2 top to
 *  bottom: the title plate's end, the search's pips. */
void PcUiSlantBox(const PcUiRect& r, unsigned int fill, unsigned int fill2, float skew);
/** A soft shadow / glow of a box (blur @p soft). */
void PcUiShadow(const PcUiRect& r, unsigned int colour, float radius, float soft);
/** A circle (@p stroke > 0: a ring of that width in @p line inside its edge). */
void PcUiCircle(float cx, float cy, float radius, unsigned int fill, unsigned int line, float stroke);
/** A hexagon (points left and right): the level / progress slot. */
void PcUiHexagon(float cx, float cy, float radius, unsigned int fill, unsigned int line, float stroke);
/** The glass panel (dark teal, an inner ice line and the top light, chamfered) of the prototype. */
void PcUiPanel(const PcUiRect& r, float alpha);
/** The focus treatment: orange fill, white inner edge (@p t its blend 0 .. 1) and the shine (@p shine). */
void PcUiFocusBox(const PcUiRect& r, float t, float shine, bool disabled);
/**
 * Text in the game's menu font at @p size units (a line's height; the capitals are about 0.7 of it), top-left at
 * (@p x, @p y) (or its centre / right per @p flags), drawn by the game's own text path (round H8: pc/ui/uitext.cpp).
 * @return its width (cFont::textExtent's)
 */
float PcUiText(float x, float y, float size, unsigned int colour, const char* text, int flags);
/** The width of @p text at @p size. */
float PcUiTextWidth(float size, const char* text);
/** @p text wrapped into lines of at most @p width. @return the height drawn (lines x @p size x 1.15) */
float PcUiTextWrap(float x, float y, float width, float size, unsigned int colour, const char* text, int flags);
/** The height PcUiTextWrap would take. */
float PcUiTextHeight(float width, float size, const char* text);
/**
 * Round OL4: the strings pc/ui asked the game to draw that it did not draw where a back end shows them (no draw, not
 * the font's texture, a skipped draw, away from their place); each kind is logged once as "[ui] text: NOT DRAWN".
 */
int PcUiTextFaults(void);
/**
 * The glyph of @p action (PcUiAction) for the device in use, @p h high, left edge at @p x: the picture the game's own
 * prompts show for it (round H7: gfx/prompts' choice for every family). @return its width
 */
float PcUiGlyph(float x, float cy, float h, int action, float alpha);
/** PcUiGlyph's width, nothing drawn. */
float PcUiGlyphWidth(float h, int action);
/** A spinner (the search running). */
void PcUiSpinner(float cx, float cy, float radius);
/**
 * The prompt bar at the canvas's bottom: the help line on the left, then each of @p n entries (@p actions[i] with
 * @p labels[i]) on the right, clickable (a click queues its action).
 */
void PcUiPromptBar(const char* help, const int* actions, const char* const* labels, int n);
/** PcUiToast's and PcUiDialog's tones. */
enum PcUiTone {
    kPcUiToneInfo = 0,          ///< the glass panel
    kPcUiToneNet = 1,           ///< a violet edge: the connection (AUTO rides for you)
    kPcUiToneBad = 2            ///< a red edge: an error
};
/**
 * Shows @p text as a toast: one line over the prompt bar, about 2.4 s (3.2 s for kPcUiToneNet), on whichever pc/ui
 * screen is up (it outlives a screen change). A new toast replaces the one showing.
 */
void PcUiToast(const char* text, int tone);
/** This frame's toast sits with its bottom at @p y (default: over the prompt bar; a screen whose content is there
 *  lifts it above that). */
void PcUiToastBottom(float y);
/**
 * Round R3: 1 while a toast shows (or waits for its first frame), with its tone in @p tone (may be 0); else 0. The
 * hub's toast queue (PcHubToast) gives pc/ui the next one only once this reads 0.
 */
int PcUiToastShowing(int* tone);
/**
 * A dialog: a centred sheet over a dimmed screen with @p title, the wrapped @p body and @p n (1 .. 3) buttons in a
 * row, the safe one first and the primary last; @p def is focused when it opens. Call it every frame while it is
 * open (its own layer: the screen's items take no input). Back chooses button 0. @return the button chosen this
 * frame, else -1
 */
int PcUiDialog(const char* title, const char* body, const char* const* buttons, int n, int def, int tone);
/**
 * Round UX4: atlas picture @p uv (0 .. 1: PcUiPortrait, PcUiCoursePicture) drawn into @p r, tinted by @p tint (white:
 * as it is), its corners as PcUiBox's @p radius; @p grey draws its texels in grey (a rider still loading).
 */
void PcUiImage(const PcUiRect& r, const float uv[4], unsigned int tint, float radius, bool grey);
/** A colour @p c with its alpha times @p a. */
unsigned int PcUiAlpha(unsigned int c, float a);
/** The mix of colours @p a and @p b by @p t. */
unsigned int PcUiMix(unsigned int a, unsigned int b, float t);

// ---- assets (pc/ui/uiassets.cpp) ----
/** Loads the game's button page from the disc and builds the atlas, once. @return 1 when ready */
int PcUiAssetsLoad(void);
/**
 * Starts building the atlas (and the D3D11 pass's shaders) on a thread, once, so the first pc/ui screen does not
 * wait for them (round UX3: the main menu calls it while online is on). PcUiAssetsLoad joins it.
 */
void PcUiWarm(void);

enum { kPcUiRiders = 10 };      ///< the riders with a portrait: character ids 0 Moby .. 9 Viggo (pc/hub's)
/**
 * Round UX4: the portrait of rider @p character (0 .. 9): CHARPIC.BIG's `<rider>_small_flat` (256 x 128: the head and
 * shoulders over an ice-blue panel, its name strip and white frame baked in), all ten read from the disc at the first
 * call. @return 1 with its atlas rect in @p uv, 0 when there is none (a guest, or the disc lacks it)
 */
int PcUiPortrait(int character, float uv[4]);
/**
 * Round K16: the face of cheat character @p cheat (the reward database's ids, 10 Brodi .. 29 Far East Myth), as the
 * game's cheat character menu shows it (100 x 128, FE_1.SSH's CharsOnline pages), read when first asked for into one of
 * five slots. @return 1 with its atlas rect in @p uv, else 0
 */
int PcUiFace(int cheat, float uv[4]);
/**
 * Round UX4: the course picture of SSX 3 location @p location (eBELocationID 0 .. 16: COURSPIC.BIG's `<code>.ssh`,
 * 256 x 256), read when first asked for into one of eight slots. @return 1 with its atlas rect in @p uv, else 0
 */
int PcUiCoursePicture(int location, float uv[4]);
/**
 * Round TB: the course picture of @p location halved (128 x 128), each location's in a slot of its own once read (the
 * track browser shows them all at once: more than PcUiCoursePicture's eight). @return 1 with its atlas rect in @p uv
 */
int PcUiCourseThumb(int location, float uv[4]);
/**
 * Round TH: Track Packs course @p engine's thumbnail (pc/tracks/thumbs.h: made on this PC from its camera), halved
 * (128 x 128) as PcUiCourseThumb's, in one of 32 slots (the least recently used goes); @p big: the whole 256 x 256 in
 * one of the four large slots (round TV2p: the vote's three cards at once; the first is the console's preview's).
 * @return 1 with its atlas rect in @p uv, 0 while it has none
 */
int PcUiThumbImage(const char* engine, float uv[4], int big);
/**
 * Round TV2p (TRACKVOTE.md 15): the vote's Random card picture, a white "?" (160 x 256, its coverage in alpha) drawn
 * into the atlas from its outline when first asked for (our own art: the font's glyph, magnified, looked smudged).
 * Tint it with PcUiImage. @return 1 with its atlas rect in @p uv
 */
int PcUiRandomArt(float uv[4]);
/**
 * Round FE3: the Track Packs menu's card picture of course @p engine: its thumbnail as PcUiThumbImage's (halved, in
 * those 32 slots), else its loading picture from the disc, game path @p picture (the track's JSON's "picture": an SSH
 * in its pack's mount), halved; the online browser keeps its empty box for that course. @return 1 with the thumbnail's
 * atlas rect in @p uv, 2 with the loading picture's, 0 when it has neither
 */
int PcUiPackPicture(const char* engine, const char* picture, float uv[4]);
/**
 * Round TH: the console's preview (`thumbcam shot`): @p rgba (kPcThumbSize square), when not null, put in the large
 * slot. @return 1 with its atlas rect in @p uv while the large slot holds the preview
 */
int PcUiThumbPreview(const unsigned char* rgba, float uv[4]);
/** Round TH: @p engine's thumbnail read again at its next use (0: every course's; a thumbnail run wrote them). */
int PcUiThumbReload(const char* engine);
/** Round TH: counts PcUiThumbReload's calls (a menu holding a thumbnail of its own makes it again). */
int PcUiThumbGeneration(void);

// ---- round R5A: SSX3+'s own art (tools/pc/brand/make_ranks.py; RANKED.md 3.1, 5.5): no game art, no EA art ----
/**
 * The atlas rect in @p uv of our picture @p id, for a draw @p size canvas units across: "frame-<frame>" (a level frame:
 * plain, powder ... peak; its flat-top hexagon's radius 0.4 of the square, the middle left dark for the number),
 * "badge-<tier>-<3|2|1>" (bronze .. diamond), "badge-champion", "badge-unranked" (its pointy-top hexagon 0.92 of the
 * square's height), "star" (a level pip past 100), "banner-<0..9>" (a stripe, stretched). Each is drawn at a few sizes:
 * the smallest at least @p size is picked (else the largest). Built into the atlas with it (PcUiAssetsLoad).
 * @return 1, or 0 when there is no such picture or the atlas isn't ready (the caller draws its plain shapes)
 */
int PcUiArt(const char* id, float size, float uv[4]);
/**
 * The art's fallback colours of level frame @p frame ("plain" ... "peak"; anything else: plain): its hexagon's fill
 * and line (0xAABBGGRR) in @p fill, @p line (either may be 0). @return the frame's id as the art names it
 */
const char* PcUiArtFrame(const char* frame, unsigned int* fill, unsigned int* line);
/** Banner @p banner's colours (0-5 the slot colours, 6-9 at levels 15-45; others: 0), left and right. */
void PcUiArtBanner(int banner, unsigned int* left, unsigned int* right);

// ---- round ACART: the achievements' art (pc/ui/uirewards.cpp; tools/pc/brand/make_rewards.py; ACHIEVEMENTS.md (private notes)
// 1, 6): every picture reward of tools/online/ssx3hub/achievements.json by its id there. Each call draws and returns 1,
// or draws nothing and returns 0 for an id it doesn't know (0 and "" too) or before the atlas is ready. The new level
// frames (four-corners, compass, everest, last-chair) are PcUiArt's and PcUiArtFrame's, as the others. ----
/**
 * The trail sign @p sign ("green", "blue", "black", "double": achievements.json's words), as large as fits in the middle
 * of @p r (a square shows it best; the double one is square too, its two diamonds side by side). Edged for light and dark
 * pages; reads from 16 units up.
 */
int PcUiArtSign(const char* sign, const PcUiRect& r, float alpha);
/**
 * Banner @p id ("three-peaks" ... "split-screen", or a level banner's number as text, "0" .. "9": a look's "banner")
 * filling @p r. Up to 20 units high it is a stripe (the profile's); higher, its picture stands at the right end and the
 * left runs on in its colours, dark enough for white text. @p text: how far from @p r's left edge a name on it reaches
 * (0: none): the part of the picture under it is toned down, so a name of 16 wide letters stays readable.
 */
int PcUiArtBannerId(const char* id, const PcUiRect& r, float alpha, float text = 0.0f);
/**
 * Nameplate @p id ("pinewood" ... "blueprint"): a border inside @p r's edges, for a name's row or card of any shape from
 * about 90 x 32 up. The middle is left as it is: draw the row first, then this, then the text.
 */
int PcUiArtNameplate(const char* id, const PcUiRect& r, float alpha);
/** How far a nameplate's border reaches in from @p r's edges (its corners reach 2.5 times as far): the text's margin. */
float PcUiArtNameplateInset(const PcUiRect& r);
/** Name mark @p id ("signature", "lightning", "paw-print", "two-up") in the square of @p size with its top left corner at
 *  (@p x, @p y); reads from 16 units up, on snow and on the dark pages. */
int PcUiArtMark(const char* id, float x, float y, float size, float alpha);
/** Loading card @p id ("trail-map", "photo-finish", "postcard", "film-strip"): the border of the loading picture, just
 *  inside @p r's edges (any shape from about 120 x 120 up). Draw the picture first, in PcUiArtCardInner: a course picture
 *  has its name along its top, which the border would cover. Its corners (a stamp, a stopwatch) lie over the picture. */
int PcUiArtCard(const char* id, const PcUiRect& r, float alpha);
/** Where the picture goes inside card @p id drawn in @p r (all of @p r for an id it doesn't know). */
PcUiRect PcUiArtCardInner(const char* id, const PcUiRect& r);
/** Last Chair's crest (the 100 %), 4 wide to 5 high, as large as fits in the middle of @p r. */
int PcUiArtCrest(const PcUiRect& r, float alpha);
/** The crest's ribbon in @p r, left empty for the date (dark text, centred). */
PcUiRect PcUiArtCrestDate(const PcUiRect& r);

/** The atlas rect (0 .. 1) of the game's button page element for @p action, and its texel size. @return 0: none */
int PcUiPageGlyph(int action, float uv[4], float* w, float* h);
/**
 * The atlas rect of cell @p cell of family @p family's icon atlas (the port's Xbox, PS4, PS5 and Switch cells, the
 * keyboard's keys: gfx/prompts), its drawn part only, and that part's width / height in @p aspect (may be 0).
 * @return 0: none (family ps2, or no atlas: the Linux host)
 */
int PcUiFamilyCell(int family, int cell, float uv[4], float* aspect);

#endif /* PC_UI_UI_H */
