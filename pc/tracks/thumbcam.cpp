// pc/tracks/thumbcam.cpp: the game side of the thumbnail cameras (round TH; docs/tracks/THUMBNAILS.md). Host build
// only; presentation only: nothing here reaches the simulation (the camera is stood in for while a frame is drawn,
// hooks game_render_views / game_render_top, as pc/net/prerace.cpp's wait camera; the game's toggles that hide the
// riders, their trails and the HUD are the debug menu's render toggles, set for that frame and put back after it).
//
// pc/tracks/thumbs.cpp holds the cameras, the files and the pictures; this file reads and stands in for the game's
// own camera, names the course location 22 holds and reads the front end's font for the thumbnails' names.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "placementnew.h"
#include "camera/camera.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/font.h"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
#include "ui/uifontinterface.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "be/be.h"
#include "be/beintnewrace.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../freecam.h"
#include "thumbs.h"
#include "tracks.h"

extern "C" void free(void* p);                         // not <stdlib.h> (common.h's ulong)
extern tBELocationDB cBELibrary_locationDB[];   // the 23 location records (location 22: the imported course)
extern "C" int cRenderToggles_m_DisableHUD;
extern "C" int cRenderToggles_m_DisablePlayerStrips;
extern "C" int cRenderToggles_m_DisableShadows;
extern "C" int cRenderToggles_m_DisableBoardWake;
extern "C" int cRenderToggles_m_DisableBoardTrail;
extern "C" int cRenderToggles_m_DisableAIBoardTrail;
extern "C" int cRenderToggles_m_DisableAIVisualFX;
extern "C" int cRenderToggles_m_DisableSnowFall;

namespace {

const float kPi = 3.14159265f;

/** The render toggles a thumbnail sets: the riders, their shadows, trails and wakes, their effects, the HUD. */
int* const kToggles[] = {&cRenderToggles_m_DisableHUD, &cRenderToggles_m_DisablePlayerStrips,
                         &cRenderToggles_m_DisableShadows, &cRenderToggles_m_DisableBoardWake,
                         &cRenderToggles_m_DisableBoardTrail, &cRenderToggles_m_DisableAIBoardTrail,
                         &cRenderToggles_m_DisableAIVisualFX};
const int kNumToggles = (int)(sizeof kToggles / sizeof kToggles[0]);

/** The camera's fields a drawn frame stands in for (as pc/net/prerace.cpp's sCamFields). */
struct sFields {
    cCameraController* controller;
    tPose pose;
    t4Matrix camMat;
    t4Vector direction;
    float view, nearZ, farZ;
};

unsigned char sCamBuf[sizeof(cCamera)] __attribute__((aligned(16)));

struct {
    int hold;                       ///< a thumbnail camera stands in for the game's (PcThumbHold)
    PcThumbCamera cam;
    int snow;                       ///< the camera keeps the snowfall (PcThumbCamera::snow)
    int swapped;                    ///< this frame's render has the stand-in (PcThumbCamRestore puts it back)
    cCamera* real;
    sFields own;
    int toggles[8];
    int snowfall;
    int frames;                     ///< frames drawn with the stand-in since PcThumbHold
} s;

void ReadFields(const cCamera* c, sFields* f)
{
    f->controller = c->Controller;
    f->pose = c->Pose;
    f->camMat = c->CamMat;
    f->direction = c->Direction;
    f->view = c->View;
    f->nearZ = c->Near;
    f->farZ = c->Far;
}

void WriteFields(cCamera* c, const sFields* f)
{
    c->Controller = f->controller;
    c->Pose = f->pose;
    c->CamMat = f->camMat;
    c->Direction = f->direction;
    c->View = f->view;
    c->Near = f->nearZ;
    c->Far = f->farZ;
}

/** The game's camera of view 0 (one view: the thumbnail camera never runs in split screen), or 0. */
cCamera* ViewCamera(cGame* game)
{
    cGameViewMan* vm = game ? game->ViewMan : 0;
    return vm && vm->m_uiNumView == 1 ? vm->PlayerCamera[0] : 0;
}

cGame* Game()
{
    return SSXApp ? SSXApp->Game : 0;
}

/** The front end's menu font (FEFONT.SFN: SSXApp->Fonts' entry 0, pc/ui's), or 0. */
cFont* Font()
{
    cUIFontInterface* fonts = SSXApp ? SSXApp->Fonts : 0;
    return fonts && fonts->mFontCount > 0 ? fonts->mFontEntry[0].mpFont : 0;
}

} // namespace

extern "C" void PcThumbHold(const PcThumbCamera* cam)
{
    s.hold = cam != 0;
    if (cam) {
        s.cam = *cam;
        s.frames = 0;
    }
}

extern "C" int PcThumbHeldFrames(void)
{
    return s.hold ? s.frames : -1;
}

extern "C" int PcThumbGameCamera(PcThumbCamera* out)
{
    cCamera* c = ViewCamera(Game());
    if (!c)
        return 0;
    const sFields* f = 0;
    sFields now;
    if (s.swapped) {
        f = &s.own;                             // (between the hooks the camera holds the stand-in)
    } else {
        ReadFields(c, &now);
        f = &now;
    }
    memset(out, 0, sizeof *out);
    out->eye[0] = f->pose.P.x, out->eye[1] = f->pose.P.y, out->eye[2] = f->pose.P.z;
    const float d = 1000.0f;                    // a point 10 m down the view (the game's units: cm)
    out->at[0] = f->pose.P.x + f->direction.x * d;
    out->at[1] = f->pose.P.y + f->direction.y * d;
    out->at[2] = f->pose.P.z + f->direction.z * d;
    // View is the half angle across the 4:3 picture; the vertical angle is the one every shape keeps (Hor+)
    out->fov = 2.0f * __builtin_atanf(0.75f * __builtin_tanf(f->view)) * 180.0f / kPi;
    return 1;
}

extern "C" int PcThumbCourse(char* engine, int size, char* world)
{
    if (!PcTracksActive())
        return 0;
    const char* name = cBELibrary_locationDB[kPcTracksLocation].bigfileName;   // "<engine>_F" while a world rides
    int n = (int)strnlen(name, sizeof cBELibrary_locationDB[0].bigfileName);
    char w = 0;
    if (n > 2 && name[n - 2] == '_' && (name[n - 1] == 'F' || name[n - 1] == 'R' || name[n - 1] == 'S'))
        w = name[n - 1], n -= 2;
    snprintf(engine, size, "%.*s", n, name);
    if (world)
        *world = w;
    return n > 0;
}

/**
 * game_render_views (pc/net/prerace.cpp's hook, before the views are drawn): with a thumbnail camera held, the view's
 * camera shows it for this render (a copy of the camera set up from the eye and the target, the lens from the
 * vertical angle, the far plane the camera's or the thumbnail's), and the render toggles hide the riders, their trails
 * and the HUD. PcThumbCamRestore puts it all back. Round FCAM: with none held, the free camera (pc/freecam.cpp) stands
 * in the same way while it is on, hiding only the game's HUD (the riders, their trails and the snowfall stay).
 */
extern "C" void PcThumbCamRender(struct cGame* game)
{
    PcThumbCamera free;
    const bool freecam = !s.hold && PcFreeCamView(&free);
    if ((!s.hold && !freecam) || s.swapped)
        return;
    cCamera* cam = ViewCamera(game);
    if (!cam)
        return;
    const PcThumbCamera& use = freecam ? free : s.cam;
    s.real = cam;
    ReadFields(cam, &s.own);
    cCamera* c = new (sCamBuf) cCamera(*cam);   // a placement copy, never destroyed (it owns nothing of its own)
    t4Vector eye, at;
    eye.x = use.eye[0], eye.y = use.eye[1], eye.z = use.eye[2], eye.w = 1.0f;
    at.x = use.at[0], at.y = use.at[1], at.z = use.at[2], at.w = 1.0f;
    c->setupCamWithPosAndTarget(&eye, &at);
    sFields f;
    ReadFields(c, &f);
    float fov = use.fov >= 10.0f && use.fov <= 120.0f ? use.fov : 50.0f;     // (pc/fov.cpp: not the riding lens)
    f.view = __builtin_atanf(__builtin_tanf(fov * 0.5f * kPi / 180.0f) / 0.75f);
    f.nearZ = s.own.nearZ;
    f.farZ = use.farClip > 0.0f ? use.farClip : s.own.farZ;
    WriteFields(cam, &f);
    for (int i = 0; i < kNumToggles; i++) {
        s.toggles[i] = *kToggles[i];
        if (!freecam || kToggles[i] == &cRenderToggles_m_DisableHUD)
            *kToggles[i] = 1;
    }
    s.snowfall = cRenderToggles_m_DisableSnowFall;
    cRenderToggles_m_DisableSnowFall = freecam || use.snow ? s.snowfall : 1;
    s.swapped = 1;
    if (!freecam)
        s.frames++;
}

/** game_render_top (pc/net/prerace.cpp's hook, after the UI): the camera's own fields and the toggles back. */
extern "C" void PcThumbCamRestore(struct cGame* game)
{
    (void)game;
    if (!s.swapped)
        return;
    WriteFields(s.real, &s.own);
    for (int i = 0; i < kNumToggles; i++)
        *kToggles[i] = s.toggles[i];
    cRenderToggles_m_DisableSnowFall = s.snowfall;
    s.swapped = 0;
}

extern "C" int PcThumbFontInfo(int* texture, int* line)
{
    cFont* f = Font();
    if (!f)
        return 0;
    *texture = f->TextureID;
    *line = f->MaxCharHeight;
    return 1;
}

extern "C" int PcThumbFontGlyph(int code, PcThumbGlyph* out)
{
    cFont* f = Font();
    for (int i = 0; f && i < f->NumGlyphs; i++) {
        const tGlyph& g = f->Glyphs[i];
        if (g.code != code)
            continue;
        out->u = g.u, out->v = g.v, out->w = g.width, out->h = g.height;
        out->advance = g.advance, out->xoffset = g.xoffset, out->yoffset = g.yoffset;
        return 1;
    }
    return 0;
}

extern "C" int PcThumbTexture(const char* engine)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    unsigned char* pic = gfx ? PcThumbLoad(engine) : 0;
    if (!pic)
        return -1;
    for (int i = 0; i < kPcThumbSize * kPcThumbSize; i++)
        pic[i * 4 + 3] = 0x80;                  // the PS2's opaque
    int id = gfx->AddTexture1((const char*)pic, "pcthumb", kPcThumbSize, kPcThumbSize, 0, GM_TEXEL_ARGB8888, 0, 0, 0,
                              1, -1);
    free(pic);
    return id;
}

extern "C" void PcThumbTextureFree(int texture)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (texture >= 0 && gfx)
        gfx->RemoveTexture(texture);
}
