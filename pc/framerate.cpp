// pc/framerate.cpp: the PS2's 30 fps locks (round M2; notes/port/FRAMERATE.md §7). Host build only.
//
// cGame::update (src/main/gameload.cpp) decides cAppMan::mLock30Fps once per tick: 1 with two views (split screen),
// else when the world painter's value at view 0's camera is over 0.9 (render state 6, the SkyBox query's float,
// cRenderStateMan_SkyBoxRotation(6), painted 1.0 inside the region, 0 elsewhere): the areas the level designers painted
// as too heavy for 60 pictures per second, such as Metro City's tunnel and rooftops (race time 20 to 42 s).
// cAppMan_mainLoop then renders after every second update only. The logic stays at 60 ticks per second, but the
// pictures (the 3D, the effects and the HUD) drop to 30.
//
// The setting ps2_30fps_lock: `off` (the default) renders every tick there too; `classic` keeps the PS2's lock, as
// does the master switch `classic = 1` (classic.h); round O2: it changes live. The hook game_lock30fps runs after
// the PS2's decision and clears it when off. render() only draws: the race is the same tick for tick with the lock
// on and off (FRAMERATE.md §7).
//
// Round F2: the sun's lens flare between ticks (FRAMERATE.md section 12). cSunHalo::Render draws the sun and its lens
// elements as 2D sprites at the sun's screen point of the tick; with `fps` not native the hooks sun_place and
// sun_flare hand the pacer the sun's world point and the sprites' places on the flare's line, and each picture
// moves them with the sun as its camera sees it (host/gfx: GfxSunPlace, GfxSunFlareBegin). Presentation only.
#include <string.h>

#define HOST 1
#include "pc_hook.h"

#define SKIP_ASM 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "visualfx/lensfx.h"
#pragma clang diagnostic pop

#include "classic.h"

#include "../host/plat/hostlog.h"
#include "../host/plat/input.h"
#include "../host/plat/settings.h"

void GfxSunPlace(const void* key, const float world[4]);                   // host/gfx/gfxdraw.h
void GfxSunFlareBegin(const void* key, const float* factors, int count);
void GfxSunFlareEnd();

namespace {

/**
 * ps2_30fps_lock (classic with `classic = 1`): 1 classic (the PS2's lock), 0 off. Others: logged, off. Round O2: read
 * again when the settings change (the Graphics Options menu).
 */
int Classic()
{
    static int sClassic = -1;
    static unsigned int sGen;
    if (sClassic < 0 || sGen != PlatSettingsGeneration()) {
        sGen = PlatSettingsGeneration();
        const char* value = PcSettingOr("ps2_30fps_lock", "classic");
        sClassic = !strcmp(value, "classic");
        if (!sClassic && strcmp(value, "off"))
            HostLog("pc", "ps2_30fps_lock = %s: neither off nor classic; off", value);
    }
    return sClassic;
}

} // namespace

/**
 * cGame::update decided the 30 fps lock (@p lock: cAppMan::mLock30Fps). Logs each change of the PS2's decision (the
 * first 64), then clears the lock unless ps2_30fps_lock is classic.
 *
 * @param lock  cAppMan::mLock30Fps, as the PS2 code set it this tick
 * @param views  the number of views (2: split screen, which locks always)
 */
extern "C" void PcHook_game_lock30fps(int* lock, unsigned int views)
{
    static int sLast, sChanges;
    int ps2 = *lock != 0;
    if (ps2 != sLast) {
        sLast = ps2;
        if (sChanges++ < 64)
            HostLog("pc", "pad frame %d: the PS2's 30 fps lock %s%s: %s", PlatInputFrame(), ps2 ? "on" : "off",
                    !ps2 ? "" : views >= 2 ? " (split screen)" : " (a painted area)",
                    Classic() ? "kept (ps2_30fps_lock = classic)" : "lifted (ps2_30fps_lock = off)");
    }
    if (!Classic())
        *lock = 0;
}

/**
 * cSunHalo_Process placed the sun at @p world this frame (on screen): kept for its flare (GfxSunPlace; with `fps`
 * native nothing).
 *
 * @param sun  the view's sun
 * @param world  the sun's world point (the camera plus its direction at the far clip less 500)
 */
extern "C" void PcHook_sun_place(struct cSunHalo* sun, const struct t4Vector* world)
{
    GfxSunPlace(sun, &world->x);
}

/**
 * cSunHalo::Render: @p begin 1 before the sun's sprite, 0 after its lens elements. The flare's draws are tagged in
 * that order: the sun (factor 1), then each element at its place on the line from the screen centre through the sun
 * (cSunHalo_RenderLens: centre + (sun - centre) x mPosition).
 *
 * @param sun  the view's sun
 * @param begin  1: its sprites follow; 0: they are done
 */
extern "C" void PcHook_sun_flare(struct cSunHalo* sun, int begin)
{
    if (!begin) {
        GfxSunFlareEnd();
        return;
    }
    float factors[17];
    int n = sun->mNumLens < 0 ? 0 : (sun->mNumLens > 16 ? 16 : sun->mNumLens);
    factors[0] = 1.0f;
    for (int i = 0; i < n; i++)
        factors[1 + i] = sun->mSunLens[i].mPosition;
    GfxSunFlareBegin(sun, factors, 1 + n);
}
