// pc/graphicsoptions.cpp: the PC's Graphics Options page (round O1; docs/port/OPTIONS.md). Host build only.
//
// The settings of OPTIONS.md in four tabs (Display, Quality, Frame Rate, Interface) on the PC's tabbed page
// (pc/optionsmenu.h: the Custom Rules screen, the tab strip, the staged changes and their popups; round K2 moved them
// there). The rows are host/plat/gfxsettings.h's: a change is staged (PlatGfxStage), the rows are filled from the
// staged view (a change can grey out other rows or change their choices), square applies them (PlatGfxCommit: applied
// and written to settings.ini). When display rows (PlatGfxIsDisplayRow) were applied, "Keep these settings?" follows
// and reverts all of them after 15 s without a yes.
//
// The Interface tab's first row is the PS2's HUD Options setting, tBEOptionDB::iHUDDetail (Full / Minimal / None),
// staged like the others and applied as cFEStateOptionsHUD did: the HUD changed flag (the Options list's save prompt)
// is set, and the option interface is submitted when the page is left.
#define HOST 1
#include <stdio.h>
#include <string.h>

#include "pc_hook.h"
#include "optionsmenu.h"

#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintoption.h"

#include "../host/plat/gfxsettings.h"
#include "../host/plat/window.h"

#include <math.h>
#include <stdlib.h>

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern tBEOptionDB cBEOptionInterface_mOption;
extern int cFEStateOptions_hudChangedFlag;

cUIState* PcNewGraphicsOptions(cUIEngine* engine);

// Round F2: the riding camera's field of view in degrees (pc/fov.cpp).
extern "C" float PcFovDefaultVertical(void);
extern "C" void PcFovLimits(float* lo, float* hi);
extern "C" float PcFovHorizontal(float vertical, float aspect);
extern "C" float PcFovVerticalFor(float horizontal, float aspect);

namespace {

/** The front end's id of the HUD Options state (cFECustom::getNextState / getPrevState), which this one replaces. */
enum { kStateHudOptions = 30 };

/** Round F2: how far the value column moves left (the screen's units), so that a slider and "103 (Default)" fit
 *  between the value arrows; the longest name (HUD width on ultrawide, 214 units) still clears the focus bar's end. */
const float kValueShift = 88.0f;

/** The setting row key of the game's own HUD option (tBEOptionDB::iHUDDetail); the others are gfxsettings rows. */
const char kHudKey[] = "hud";

/** A setting row: its key (a gfxsettings row, or kHudKey), name and help line. */
struct sRow {
    const char* key;
    const char* label;
    const char* help;
};

const sRow kDisplayRows[] = {
    {"window_mode", "Window mode", "Windowed, borderless or exclusive fullscreen."},
    {"resolution", "Resolution", "The window's size, or the fullscreen display mode."},
    {"refresh", "Refresh rate", "The display mode's refresh rate (exclusive fullscreen)."},
    {"monitor", "Monitor", "The monitor the game is shown on."},
    {"aspect", "Aspect ratio", "Dynamic follows the window's shape."},
    {"aspect_scaling", "Aspect scaling", "With a fixed aspect ratio: black bars, or stretched."},
    {"fov_vertical", "Field of view", "The horizontal view while riding, in degrees at the window's shape."},
    {"widescreen", "Widescreen 3D", "A wide 3D view, in races only, or the PS2's 4:3."},
    {"cutscene_letterbox", "Cutscene letterbox", "Auto: the PS2's letterbox only with Widescreen 3D off."},
    {"brightness", "Brightness", "The picture's brightness. 50 is the PS2's."},
};

const sRow kQualityRows[] = {   // round D2: upscaling, its quality, sharpening, the DLSS preset (docs/port/AA.md)
    {"upscaling", "Upscaling", "The 3D at a lower resolution, rebuilt at the window's. DLSS needs an NVIDIA RTX GPU."},
    {"upscaling_quality", "Upscaling quality",
     "Quality 67%, Balanced 58%, Performance 50%, Ultra Performance 33% of the window. Auto: by the window's size."},
    {"render_resolution", "Render resolution", "The 3D view's resolution, in percent of the window. TAA upscales it."},
    {"antialiasing", "Anti-aliasing",
     "Smoother edges. FXAA and TAA cost the least; MSAA is the sharpest; DLAA is NVIDIA's AI anti-aliasing."},
    {"sharpening", "Sharpening", "AMD FidelityFX RCAS after TAA, DLAA or upscaling. Auto: with FSR 1 only."},
    {"dlss_preset", "DLSS preset", "NVIDIA DLSS's model. Recommended: NVIDIA's choice for each mode."},
    {"anisotropy", "Texture filtering", "Sharper textures at a distance."},
    {"shadow_scale", "Shadow quality", "The shadows' detail. Low is the PS2's."},
    {"texture_pack", "HD texture pack", "The HD texture pack. Applies at the next load."},
};

const sRow kFrameRateRows[] = {
    {"fps", "Frame rate limit", "The frame rate in races. 60 is the PS2's."},
    {"menu_fps", "Menu frame rate limit", "A lower limit for the menus and the pause menu."},
    {"vsync", "V-Sync", "Wait for the display: no tearing, more latency."},
    {"frame_smoothing", "Frame smoothing", "Above 60 fps, blend the pictures between ticks."},
    {"ps2_30fps_lock", "PS2 30 fps sections", "Split screen and heavy areas at 30 fps, as on the PS2."},
    {"background_fps", "Background frame rate", "The frame rate while the window is not focused."},
};

const sRow kInterfaceRows[] = {
    {kHudKey, "HUD", 0},    // help: kHudHelp
    {"ui", "HUD layout", "Anchored keeps the HUD in the corners; 4:3 centres it."},
    {"ui_width", "HUD width on ultrawide", "How far the HUD spreads on screens wider than 16:9."},
    {"ui_images", "Full-screen images", "Menu and full-screen pictures on a wide screen."},
    {"subtle_monster_tricks", "Subtle monster tricks",
     "Monster tricks: the words by the trick's name, the sound cut before the voice-over."},
    {"perf_overlay", "Performance overlay", "Frame rate and timings in a corner of the screen."},
    {"perf_fps", "Overlay: FPS", "Show the frame rate in the overlay."},
    {"perf_frametime", "Overlay: Frame time", "Show the frame time in the overlay."},
    {"perf_cpu", "Overlay: CPU", "Show the CPU time in the overlay."},
    {"perf_gpu", "Overlay: GPU", "Show the GPU time in the overlay."},
    {"perf_latency", "Overlay: Latency", "Show the input latency in the overlay."},
    {"perf_ping", "Overlay: Ping", "Online races: the round trip to the server."},
    {"perf_jitter", "Overlay: Jitter", "Online races: how much the round trip varies."},
    {"perf_loss", "Overlay: Packet loss", "Online races: packets lost from and to the server."},
    {"perf_lead", "Overlay: Input lead", "Online races: how early your inputs reach the server."},
    {"perf_rollback", "Overlay: Rollback", "Online races: ticks replayed a second, and the deepest replay."},
    {"perf_servertick", "Overlay: Server tick", "Online races: the server's tick, and how far ahead you run."},
    {"perf_netstate", "Overlay: Connection", "Online races: playing, catching up, watching or waiting."},
};

/** A tab: its name and rows. */
struct sTab {
    const char* name;
    const sRow* rows;
    int count;
};

const sTab kTabs[] = {
    {"Display", kDisplayRows, (int)(sizeof(kDisplayRows) / sizeof(kDisplayRows[0]))},
    {"Quality", kQualityRows, (int)(sizeof(kQualityRows) / sizeof(kQualityRows[0]))},
    {"Frame Rate", kFrameRateRows, (int)(sizeof(kFrameRateRows) / sizeof(kFrameRateRows[0]))},
    {"Interface", kInterfaceRows, (int)(sizeof(kInterfaceRows) / sizeof(kInterfaceRows[0]))},
};
enum { kTabCount = sizeof(kTabs) / sizeof(kTabs[0]) };

/** The HUD detail's values (tBEOptionDB::iHUDDetail 0..2): the game's names (the pause menu's) and help lines. */
const char* const kHudNames[3] = {"kT_CMNHUDFull", "kT_CMNHUDMinimal", "kT_CMNHUDNone"};
const char* const kHudHelp[3] = {"All HUD elements on screen.", "Only the main HUD elements on screen.",
                                 "No HUD on screen."};

/** The tabs' names, in kTabs' order. */
const char* const kTabNames[] = {"Display", "Quality", "Frame Rate", "Interface"};

/** The suffix of a value set by hand in settings.ini (PlatGfxChoices: "100 (custom)"). */
const char kCustom[] = " (custom)";

/** Queries in the staged view (PlatGfxStagedView) while it lives. */
struct cStagedView {
    cStagedView() : mWas(PlatGfxStagedView(1)) {}
    ~cStagedView() { PlatGfxStagedView(mWas); }
    int mWas;
};

/**
 * Round F2: the shape (width / height) of a race's 3D picture at the staged settings, as the D3D11 back end lays it
 * out: aspect's fixed shape, else the window's; 4:3 with Widescreen 3D off or a window narrower than 4:3.
 */
float RaceAspect()
{
    cStagedView view;
    char wide[16], shape[16];
    PlatGfxValue("widescreen", wide, sizeof wide);
    PlatGfxValue("aspect", shape, sizeof shape);
    float a = 0.0f, b = 0.0f, aspect = 0.0f;
    if (sscanf(shape, "%f:%f", &a, &b) == 2 && a > 0.0f && b > 0.0f)
        aspect = a / b;
    else if (sscanf(shape, "%f", &a) == 1 && a > 0.5f && a < 5.0f)
        aspect = a;
    if (aspect <= 0.0f) {
        int w = 0, h = 0;
        PlatWindowPixelSize(&w, &h);
        aspect = w > 0 && h > 0 ? (float)w / (float)h : 16.0f / 9.0f;
    }
    return !strcmp(wide, "0") || aspect < 4.0f / 3.0f ? 4.0f / 3.0f : aspect;
}

/**
 * Round F2: the field of view's choices: every whole degree of the horizontal angle at the race's picture shape
 * (RaceAspect) that fov_vertical's range holds, each the vertical angle that gives it; the PS2's ("default") in the
 * place of its own rounded degree, labelled "N (Default)". @p current: the place of the value now (rounded).
 */
int FovChoices(sPlatChoice* out, int max, int* current)
{
    float aspect = RaceAspect(), lo, hi;
    PcFovLimits(&lo, &hi);
    char now[kPlatChoiceValueMax];
    {
        cStagedView view;
        PlatGfxValue("fov_vertical", now, sizeof now);
    }
    float vertical = strcmp(now, "default") ? (float)atof(now) : PcFovDefaultVertical();
    int first = (int)ceilf(PcFovHorizontal(lo, aspect) - 0.01f);
    int last = (int)floorf(PcFovHorizontal(hi, aspect) + 0.01f);
    int ps2 = (int)lroundf(PcFovHorizontal(PcFovDefaultVertical(), aspect));
    int at = (int)lroundf(PcFovHorizontal(vertical, aspect));
    int n = 0;
    *current = 0;
    for (int h = first; h <= last && n < max; h++, n++) {
        if (h == ps2) {
            snprintf(out[n].value, sizeof out[n].value, "default");
            snprintf(out[n].label, sizeof out[n].label, "%d (Default)", h);
        } else {
            snprintf(out[n].value, sizeof out[n].value, "%.2f", PcFovVerticalFor((float)h, aspect));
            snprintf(out[n].label, sizeof out[n].label, "%d", h);
        }
        if (h <= at)
            *current = n;
    }
    return n;
}

/** Whether @p row is the game's HUD option. */
bool IsHud(const sRow& row)
{
    return !strcmp(row.key, kHudKey);
}

/** Whether @p row is the field of view (round F2: FovChoices). */
bool IsFov(const sRow& row)
{
    return !strcmp(row.key, "fov_vertical");
}

} // namespace

/**
 * The Graphics Options page. Its id is HUD Options' (30), which it replaces in the Options list, so the front end's
 * way back (cFECustom::getPrevState) is the Options list's.
 */
struct cPCStateGraphicsOptions : public cPCStateTabbedMenu {
    explicit cPCStateGraphicsOptions(cUIEngine* engine)
        : cPCStateTabbedMenu(engine, kStateHudOptions, "Graphics Options", "graphics options", kTabNames, kTabCount),
          mHudStaged(-1)
    {
    }

  protected:
    virtual int rowCount(int tab) { return kTabs[tab].count; }
    virtual const char* rowLabel(int tab, int row) { return kTabs[tab].rows[row].label; }
    virtual int rowChoices(int tab, int row, sPlatChoice* out, int max, int* current);
    virtual bool rowWraps(int tab, int row);
    virtual bool rowSlider(int tab, int row);
    virtual float valueShift() { return kValueShift; }
    virtual bool rowActive(int tab, int row);
    virtual bool rowStaged(int tab, int row);
    virtual void changeRow(int tab, int row, const sPlatChoice& to);
    virtual void rowHelp(int tab, int row, char* buf, int size);
    virtual bool pending() { return PlatGfxStagedCount() > 0 || mHudStaged >= 0; }
    virtual void commit();
    virtual void discard();
    virtual void submit() { cBE::getBE()->getInterface(kInt_Option)->submit(); }
    virtual bool keepPrompt() { return PlatGfxDisplayPending() != 0; }
    virtual void onKeep(bool keep);

  private:
    /** The HUD detail's value now (the staged one, else the game's). */
    int hud() { return (mHudStaged >= 0 ? mHudStaged : cBEOptionInterface_mOption.iHUDDetail) % 3; }

    int mHudStaged;                 ///< the staged HUD detail (tBEOptionDB::iHUDDetail), -1 when none
};

/** The choices of a row in menu order: the HUD's three, a slider's steps (PlatGfxRange), else PlatGfxChoices'. */
int cPCStateGraphicsOptions::rowChoices(int tab, int row, sPlatChoice* out, int max, int* current)
{
    const sRow& r = kTabs[tab].rows[row];
    int n = 0;
    *current = 0;
    if (IsHud(r)) {
        for (; n < 3 && n < max; n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", n);
            snprintf(out[n].label, sizeof out[n].label, "%s", kHudNames[n]);
        }
        *current = hud();
        return n;
    }
    if (IsFov(r))
        return FovChoices(out, max, current);
    cStagedView view;
    int lo, hi, step;
    if (PlatGfxRange(r.key, &lo, &hi, &step)) {
        char buf[40];
        int value = 0;
        sscanf(PlatGfxValue(r.key, buf, sizeof buf), "%d", &value);
        for (int v = lo; v <= hi && n < max; v += step > 0 ? step : 1, n++) {
            snprintf(out[n].value, sizeof out[n].value, "%d", v);
            snprintf(out[n].label, sizeof out[n].label, v == 50 ? "%d (PS2)" : "%d", v);
            if (v <= value)
                *current = n;
        }
        return n;
    }
    n = PlatGfxChoices(r.key, out, max);
    int index = PlatGfxChoiceIndex(r.key, out, n);
    *current = index < 0 ? 0 : index;
    return n;
}

/** A slider (PlatGfxRange: brightness; the field of view) stops at its ends; lists wrap. */
bool cPCStateGraphicsOptions::rowWraps(int tab, int row)
{
    const sRow& r = kTabs[tab].rows[row];
    int lo, hi, step;
    return IsHud(r) || (!IsFov(r) && !PlatGfxRange(r.key, &lo, &hi, &step));
}

/** Round F2: the field of view, brightness and the render resolution are drawn as the game's sliders. */
bool cPCStateGraphicsOptions::rowSlider(int tab, int row)
{
    const sRow& r = kTabs[tab].rows[row];
    return IsFov(r) || !strcmp(r.key, "brightness") || !strcmp(r.key, "render_resolution");
}

/** Whether a row can be changed now (gfxsettings greys some out: e.g. the refresh rate outside exclusive). */
bool cPCStateGraphicsOptions::rowActive(int tab, int row)
{
    const sRow& r = kTabs[tab].rows[row];
    cStagedView view;
    return IsHud(r) || PlatGfxRowActive(r.key);
}

bool cPCStateGraphicsOptions::rowStaged(int tab, int row)
{
    const sRow& r = kTabs[tab].rows[row];
    return IsHud(r) ? mHudStaged >= 0 : PlatGfxRowStaged(r.key) != 0;
}

void cPCStateGraphicsOptions::changeRow(int tab, int row, const sPlatChoice& to)
{
    const sRow& r = kTabs[tab].rows[row];
    if (IsHud(r)) {
        int v = 0;
        sscanf(to.value, "%d", &v);
        mHudStaged = v == (int)(cBEOptionInterface_mOption.iHUDDetail % 3) ? -1 : v;
        return;
    }
    cStagedView view;
    PlatGfxStage(r.key, to.value);
}

void cPCStateGraphicsOptions::rowHelp(int tab, int row, char* buf, int size)
{
    const sRow& r = kTabs[tab].rows[row];
    if (IsHud(r)) {
        snprintf(buf, size, "%s", kHudHelp[hud()]);
        return;
    }
    sPlatChoice choices[kPlatChoicesMax];
    int current = -1;
    int n = rowChoices(tab, row, choices, kPlatChoicesMax, &current);
    const char* label = current >= 0 && current < n ? choices[current].label : "";
    size_t len = strlen(label), k = sizeof kCustom - 1;
    bool custom = len > k && !strcmp(label + len - k, kCustom);
    const char* note = PlatGfxRowNote(r.key);       // round D2: why DLSS / DLAA is not offered
    snprintf(buf, size, "%s%s%s%s", r.help, custom ? " A value set in settings.ini." : "", note[0] ? " " : "", note);
}

void cPCStateGraphicsOptions::commit()
{
    if (mHudStaged >= 0) {
        cBEOptionInterface_mOption.iHUDDetail = mHudStaged;
        cFEStateOptions_hudChangedFlag = 1;
        mHudStaged = -1;
    }
    PlatGfxCommit();
}

void cPCStateGraphicsOptions::discard()
{
    PlatGfxDiscard();
    mHudStaged = -1;
}

void cPCStateGraphicsOptions::onKeep(bool keep)
{
    if (keep)
        PlatGfxDisplayConfirm();
    else
        PlatGfxDisplayRevert();
    log("display settings %s", keep ? "kept" : "reverted");
}

/** A new Graphics Options state, for the Options list (pc/options.cpp). */
cUIState* PcNewGraphicsOptions(cUIEngine* engine)
{
    return new ("cPCStateGraphicsOptions", 0, 0) cPCStateGraphicsOptions(engine);
}
