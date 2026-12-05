// pc/tracks/sky.cpp: an imported track's sky clear colour (track import round R4; notes/tracks/COMPILER.md 14,
// TRICKY.md 15). Host build only.
//
// SSX 3's game frames clear to black (the load screens, cGame::loseFocus and a scripted scene's frame,
// cGame_renderVideo, set it; nothing sets another colour in the game). SSX Tricky's sky models are open bands (+19.7
// degrees at the top on 9 worlds): Tricky clears its frame to a colour of each world's own (SLUS_203.26's world table,
// set when its game module gains focus), and above the band the player sees that colour. A compiled world may carry
// it in its sky member, data/worlds/<world>.sky (tools/tracks/compile.py sky_member):
//  - read once, when the dev selector picks the world (PcTracksSkyLoad, beside the behaviour member);
//  - hook track_clear_colour (cGame::render and cGame_renderVideo, just before DrawFrame): while a track holds location
//    22, each world frame clears to the member's colour. The host's DrawFrame reads the colour then (x 255, alpha 0x80,
//    as the PS2's clear); the load screens and cGame::loseFocus set black again, as Tricky's module does on leaving.
// Render only: no game state changes, so lockstep, prediction and re-simulation are unaffected. Retail locations and
// the classic route: no track holds location 22, the frame stays black.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "render/ps2graphicsman.h"
#include "render/playerlights.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "pc_hook.h"
#include "tracks.h"

namespace {

enum { kSkyVersion = 1, kSkySize = 16, kSkyClear = 1 };

/** The picked world's sky member: whether it sets a clear colour, and the colour (0-255). */
struct SkyState {
    int clear;
    unsigned char rgb[3];
};
SkyState sSky;

unsigned int Be32(const unsigned char* p)
{
    return (unsigned int)p[0] << 24 | (unsigned int)p[1] << 16 | (unsigned int)p[2] << 8 | p[3];
}

unsigned int Le32(const unsigned char* p)
{
    return (unsigned int)p[3] << 24 | (unsigned int)p[2] << 16 | (unsigned int)p[1] << 8 | p[0];
}

/**
 * Finds member @p want (an exact, lower-case name, as the compiler writes it) in the BIGF big @p path through the
 * overlay: its offset and size. The same walk as race.cpp's FindMember (file-local there). @return 1 when found
 */
int FindSkyMember(const char* path, const char* want, unsigned int* off, unsigned int* len)
{
    static unsigned char dir[0x800];
    unsigned int size = 0;
    if (PlatOverlayReadPath(path, 0, dir, 16, &size) != 16 || memcmp(dir, "BIGF", 4) != 0)
        return 0;
    unsigned int count = Be32(dir + 8), hsize = Be32(dir + 12);
    if (hsize < 16 || hsize > sizeof dir || PlatOverlayReadPath(path, 0, dir, hsize, 0) != (long)hsize)
        return 0;
    for (unsigned int i = 0, o = 16; i < count && o + 8 < hsize; i++) {
        unsigned int at = o + 8, end = at;
        while (end < hsize && dir[end])
            end++;
        if (end >= hsize)
            return 0;
        if (strcmp((const char*)dir + at, want) == 0) {
            *off = Be32(dir + o);
            *len = Be32(dir + o + 4);
            return *off <= size && *len <= size - *off;
        }
        o = end + 1;
    }
    return 0;
}

} // namespace

/**
 * Reads world @p world's sky member from the big at overlay path @p path (PcTracksDevGameStart, once the world is
 * picked). A world without one keeps SSX 3's black; a malformed one stops the game (HostFatal), as the behaviour
 * member does. Layout (little-endian; COMPILER.md 14): "PCTS", u32 version 1, u32 flags (1: the clear colour), u8 r, g,
 * b, 0.
 * @param world  the engine name (the compiler's lower-case member names: data/worlds/<world>.sky)
 * @param path   the world big's overlay path
 */
extern "C" void PcTracksSkyLoad(const char* world, const char* path)
{
    char want[48];
    unsigned char buf[kSkySize];
    unsigned int off = 0, len = 0;
    memset(&sSky, 0, sizeof sSky);
    snprintf(want, sizeof want, "data/worlds/%s.sky", world);
    for (char* c = want; *c; c++)
        *c = *c >= 'A' && *c <= 'Z' ? (char)(*c + 32) : *c;
    if (!FindSkyMember(path, want, &off, &len)) {
        HostLog("tracks", "%s: no sky member (the frame clears to black)", world);
        return;
    }
    if (len != kSkySize || PlatOverlayReadPath(path, off, buf, len, 0) != (long)len || memcmp(buf, "PCTS", 4) != 0 ||
        Le32(buf + 4) != kSkyVersion)
        HostFatal("tracks", "%s: %s is not a version-%d sky member: recompile the track (tools/tracks/compile.py)",
                  world, want, kSkyVersion);
    sSky.clear = (Le32(buf + 8) & kSkyClear) != 0;
    memcpy(sSky.rgb, buf + 12, 3);
    if (sSky.clear)
        HostLog("tracks", "%s: the frame clears to %u, %u, %u (the source game's sky colour)", world, sSky.rgb[0],
                sSky.rgb[1], sSky.rgb[2]);
}

/**
 * Hook track_clear_colour (cGame::render and cGame_renderVideo, just before DrawFrame): while a track holds location 22
 * and its sky member sets a clear colour, the frame clears to that colour.
 * @param game  the game (unused: the colour is the picked world's)
 */
extern "C" void PcHook_track_clear_colour(struct cGame* game)
{
    (void)game;
    if (!sSky.clear || !PcTracksActive())
        return;
    tRGB c;
    c.R = (float)sSky.rgb[0] / 255.0f;
    c.G = (float)sSky.rgb[1] / 255.0f;
    c.B = (float)sSky.rgb[2] / 255.0f;
    GrMan->SetScreenClearColour(c);
}
