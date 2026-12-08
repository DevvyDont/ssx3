// Host graphics: gfx/versionlabel, the build's version always on screen (round VS; docs/port/TELEMETRY.md, "The
// version label"). Never compiled by the PS2 build.
//
// A small, semi-transparent line at the bottom-right corner of the picture on every screen: boot, loading screens,
// the title, menus, the hub, races, pause, results and movies. Testers' screenshots and clips then show which build
// they run (round VS: "ALPHA 0.2.0 (579dd0a6)"; a development build "ALPHA 0.2.0 dev (2fd4882f+local)": hostlog.h
// HostBuildLabel). No setting hides it; SSX3_VERSION_LABEL=0 does, for tests only.
//   - **The font:** the game's own front-end font (FEFONT.SFN: SSXApp->Fonts' entry 0, as pc/ui's text uses it): its
//     glyph table and its texture's coverage as the renderer decoded it at upload (GfxVersionLabelNoteTexture keeps
//     the fonts' atlases: the texels in the game's memory are gone by the next frame), drawn once on the game thread
//     (GfxVersionLabelUpdate, at the PC renderer's DrawFrame) into a mask of the whole line at the font's own size.
//     Until the game has loaded the font (its first textures, before any movie or menu), nothing is drawn.
//   - **Layout:** anchored to the picture's bottom-right corner like the race HUD's right-hand elements, in units of a
//     1080-high canvas (pc/ui's): a 20-unit line, its right end 12 units in from the picture's right edge and its
//     baseline 9 units up from the bottom, so it stays under everything the game and pc/ui put in that corner at
//     4:3, 16:9 and 21:9 (the loading screen's "Press X to skip", the race HUD's boost meter, the menus' button
//     legends and pc/ui's prompt bar end at least 40 units higher). Nothing stretches; the line is at least 12
//     pixels high in a small window.
//   - **Look:** white at 70% over a dark shadow at 55%, offset down-right by 1.5 units, the characters a pixel of the
//     font apart (two more each side of '+'); drawn after the picture, pc/ui, the performance overlay and the console.
//   - **Frame dumps:** none by default, so dumps and reference images stay the same from build to build: the D3D11
//     back end draws the label after its window dump (SSX3_FRAME_WINDOW) and the software back end leaves it out of
//     its frames. SSX3_VERSION_LABEL=1 puts it into both, for checking it by eye.
// Presentation only: it reads the font, never game state.
#ifndef HOST_GFX_VERSIONLABEL_H
#define HOST_GFX_VERSIONLABEL_H

/** SSX3_VERSION_LABEL's modes (read once). */
enum eGfxVersionLabel {
    kGfxVersionLabelOff = 0,        ///< SSX3_VERSION_LABEL=0: never drawn (tests)
    kGfxVersionLabelScreen = 1,     ///< unset: on screen, not in frame dumps
    kGfxVersionLabelDumps = 2       ///< SSX3_VERSION_LABEL=1 (or any other value): on screen and in frame dumps
};

/** The mode (eGfxVersionLabel). */
int GfxVersionLabelMode();

/**
 * Game thread, at each texture upload (cPCGraphicsMan::uploadTexture): keeps the coverage of a font's atlas (a
 * texture named "font:"; @p rgba @p width x @p height as decoded, GS alpha) until the label is built.
 */
void GfxVersionLabelNoteTexture(int id, const char* name, const unsigned char* rgba, int width, int height);

/**
 * Game thread, at the PC renderer's frame end (cPCGraphicsMan::DrawFrame): the first time the game's front-end font
 * is loaded, builds the label's mask from it (once per run). Cheap afterwards.
 */
void GfxVersionLabelUpdate();

/**
 * The software back end: blends the label over its frame (@p rgba, @p width x @p height RGBA8, @p pitch bytes a
 * row) at the bottom-right, the frame being the picture; only in mode kGfxVersionLabelDumps.
 */
void GfxVersionLabelDrawRgba(unsigned char* rgba, int width, int height, int pitch);

#ifdef _WIN32
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;
/**
 * The D3D11 back end, in its present: draws the label on @p target (the back buffer, @p width x @p height) at the
 * bottom-right of picture rectangle @p rect (left, top, width, height), unless the mode is kGfxVersionLabelOff.
 */
void GfxVersionLabelDrawD3D11(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target,
                              int width, int height, const int rect[4]);
#endif

#endif /* HOST_GFX_VERSIONLABEL_H */
