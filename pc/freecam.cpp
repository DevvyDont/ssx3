// pc/freecam.cpp: the free camera, the console's `freecam` (round FCAM; freecam.h; docs/port/CONSOLE.md "freecam").
// Host build only; offline only; presentation only.
//
// - The view: the pose (an eye, a yaw about world z, a pitch, a vertical field of view) stands in for the game's camera
//   while a frame is drawn: pc/tracks/thumbcam.cpp's stand-in (hooks game_render_views / game_render_top), which also
//   hides the game's HUD meanwhile. The game's camera keeps running underneath and is never written, so `freecam off`
//   gives it back exactly.
// - The inputs: plat/input holds every port neutral while the camera is on (the riders get no input) and gives the
//   camera player 1's script and gamepads by position (PlatInputFreeCamPad), the keys (PlatInputKeyDown / KeyTake)
//   and plat/pointer the mouse's motion and wheel (captured: SDL's relative mode, while the console is closed). The
//   console keeps the keyboard while it is open. After the camera, the ports stay neutral until everything is
//   released, so the press that left it reaches no one.
// - The motion is time-based (the host's clock between frame ends, at most 0.1 s a step): the velocity eases toward
//   the sticks' and keys' (a time constant, not a per-frame blend), so it flies alike at any frame rate; the pacer's
//   in-between pictures (uncapped fps) interpolate the camera's steps, which it is told are no cut (GfxPaceViewLeap).
// - The freeze: race_hold skips cGame::update whole (no tick: the AI, the particles, the crowds and every track
//   behaviour hold, as at the online barrier) while the frames are still drawn; the sound pauses as the game's pause
//   pauses it (cSSXAudio::PauseAudio, with the pause state's flags, cPauseState_FlagsTable[2], so the frame's audio
//   update does not resume it). Both are put back at the unfreeze, before the next tick.
// - Offline only: online the camera would let a racer look ahead, so it refuses while a session runs.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "bx/appman.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "sound/ssxaudio.h"
#pragma clang diagnostic pop

#include "../host/gfx/framepace.h"
#include "../host/plat/console.h"
#include "../host/plat/eekernel.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/input.h"
#include "../host/plat/pointer.h"
#include "freecam.h"
#include "ui/ui.h"

extern "C" char* getenv(const char* name);      // not <stdlib.h> (common.h's ulong)
extern "C" int atoi(const char* s);
extern "C" double atof(const char* s);
extern "C" float sqrtf(float x);
extern "C" float expf(float x);
extern "C" cSSXAudio* cAudioInterface_bxAudio() __asm__("bxAudio__15cAudioInterface");
extern "C" int cPauseState_Flags;
extern "C" int cPauseState_FlagsTable[];
extern "C" int PcNetSessionOn(void);            // pc/net/netgame.cpp
extern "C" int PcNetIsServer(void);

namespace {

const float kPi = 3.14159265f;
const float kDeg = kPi / 180.0f;

/** The PS2 button word's bits (plat/input's script layout). */
enum {
    kSelect = 0x0001, kL3 = 0x0002, kR3 = 0x0004, kUp = 0x0010, kDown = 0x0040, kL2 = 0x0100, kR2 = 0x0200,
    kL1 = 0x0400, kR1 = 0x0800, kTriangle = 0x1000, kCircle = 0x2000, kCross = 0x4000, kSquare = 0x8000
};
enum { kLX, kLY, kRX, kRY, kAL2, kAR2 };

/** SDL's scancodes (the USB HID usages) of the keys the camera reads. */
enum {
    kKeyA = 4, kKeyD = 7, kKeyE = 8, kKeyF = 9, kKeyH = 11, kKeyQ = 20, kKeyS = 22, kKeyW = 26, kKeyReturn = 40,
    kKeyEscape = 41, kKeyKpEnter = 88, kKeyLCtrl = 224, kKeyLShift = 225, kKeyRCtrl = 228, kKeyRShift = 229
};

const float kMinSpeed = 0.5f, kMaxSpeed = 500.0f;      ///< m/s (the bumpers halve / double it)
const float kBoost = 4.0f, kFast = 4.0f, kSlow = 0.25f; ///< a stick click; Shift; Ctrl
const float kMoveEase = 0.12f;      ///< s: the velocity's time constant (eases to the sticks' and keys')
const float kLookEase = 0.06f;      ///< s: the right stick's turn rate's
const float kStickTurn = 150.0f;    ///< degrees a second at full stick, sensitivity 1
const float kMouseTurn = 0.12f;     ///< degrees a mouse count, sensitivity 1
const float kMaxPitch = 85.0f;      ///< degrees up or down
const float kFovStep = 5.0f;        ///< degrees a wheel step or d-pad press
const float kMinFov = 10.0f, kMaxFov = 120.0f;
const unsigned kMsgMs = 4000;       ///< an action's line under the overlay

/** The session's settings (console arguments; kept until the game exits). */
struct {
    float speed;                    ///< m/s
    float sens;
    int invert;                     ///< 1: up on the stick or the mouse looks down
    int hud;                        ///< the overlay shown
} cfg = {10.0f, 1.0f, 0, 1};

struct {
    int on;
    cGame* game;                    ///< the game module it started in (off when another runs)
    float eye[3];                   ///< world units (cm), z up
    float yaw, pitch;               ///< radians: about world z from +x; up from the horizon
    float fov;                      ///< the vertical angle, degrees
    float vel[3];                   ///< the eased velocity, cm/s
    float turn[2];                  ///< the right stick's eased turn rates (yaw, pitch), radians/s
    unsigned padPrev;               ///< last frame's buttons (their presses)
    unsigned long long lastNs;
    int frames;                     ///< frame ends since on
    int frozen;
    int savedFlags;                 ///< cPauseState_Flags before the freeze
    int pausedAudio;                ///< the freeze paused the sound (it was playing)
    char msg[96];
    unsigned msgMs;
    int shotSeen;                   ///< a thumbnail shot was under way at the last frame end
} s;

cGame* Game()
{
    return SSXApp ? SSXApp->Game : 0;
}

/** Why the camera cannot run now (0: it can): the game module with its world and one view, offline. */
const char* Refusal(cGame* g)
{
    if (PcNetSessionOn() || PcNetIsServer())
        return "offline only (online it would let a racer look ahead)";
    if (!g || SSXApp->ActiveModule != static_cast<cAppModule*>(g) || !g->ViewMan || !g->AI || !g->World)
        return "no race is running (ride a course first)";
    if (g->ViewMan->m_uiNumView != 1)
        return "one view only (not in split screen)";
    return 0;
}

void Message(const char* text)
{
    snprintf(s.msg, sizeof s.msg, "%s", text);
    s.msgMs = PcUiNowMs();
    HostLog("freecam", "%s", text);
}

void Dir(float* d)
{
    d[0] = __builtin_cosf(s.pitch) * __builtin_cosf(s.yaw);
    d[1] = __builtin_cosf(s.pitch) * __builtin_sinf(s.yaw);
    d[2] = __builtin_sinf(s.pitch);
}

void View(PcThumbCamera* out)
{
    float d[3];
    Dir(d);
    memset(out, 0, sizeof *out);
    for (int i = 0; i < 3; i++)
        out->eye[i] = s.eye[i], out->at[i] = s.eye[i] + d[i] * 1000.0f;   // 10 m down the view, as thumbcam's
    out->fov = s.fov;
}

void Freeze(int on)
{
    if (on == s.frozen)
        return;
    cSSXAudio* a = cAudioInterface_bxAudio();
    if (on) {
        s.savedFlags = cPauseState_Flags;
        cPauseState_Flags = cPauseState_FlagsTable[2];     // the pause state's flags: the sound stays paused
        s.pausedAudio = a && !a->mAudioPaused;
        if (s.pausedAudio)
            a->PauseAudio();
    } else {
        cPauseState_Flags = s.savedFlags;
        if (s.pausedAudio && a)
            a->ResumeAudio();
        s.pausedAudio = 0;
    }
    s.frozen = on;
    Message(on ? "World frozen" : "World running");
}

void Off(const char* why)
{
    if (!s.on)
        return;
    Freeze(0);
    PlatInputSetFreeCam(0);
    PlatPointerWantRelative(0);
    s.on = 0;
    HostLog("freecam", "off (%s) after %d frames: the game's camera again", why, s.frames);
    PlatConsolePrint("freecam: off (%s): the game's camera again", why);
}

int On()
{
    cGame* g = Game();
    if (const char* why = Refusal(g)) {
        PlatConsolePrint("freecam: %s", why);
        return 0;
    }
    PcThumbRelease();               // a camera the console's thumbcam held: the free camera's view instead
    PcThumbCamera c;
    if (!PcThumbGameCamera(&c)) {
        PlatConsolePrint("freecam: no camera to start from");
        return 0;
    }
    float d[3] = {c.at[0] - c.eye[0], c.at[1] - c.eye[1], c.at[2] - c.eye[2]};
    memset(&s, 0, sizeof s);
    s.game = g;
    for (int i = 0; i < 3; i++)
        s.eye[i] = c.eye[i];
    s.yaw = __builtin_atan2f(d[1], d[0]);
    s.pitch = __builtin_atan2f(d[2], sqrtf(d[0] * d[0] + d[1] * d[1]));
    s.fov = c.fov >= kMinFov && c.fov <= kMaxFov ? c.fov : 50.0f;
    s.lastNs = HostMonotonicNs();
    s.on = 1;
    PlatInputSetFreeCam(1);
    PlatPointerWantRelative(1);
    float dx, dy;
    int wheel;
    PlatPointerTakeLook(&dx, &dy, &wheel);      // the motion before it is not the camera's
    HostLog("freecam", "on at (%.0f, %.0f, %.0f) yaw %.1f pitch %.1f fov %.1f; speed %.1f m/s sens %.2f invert %d",
            s.eye[0], s.eye[1], s.eye[2], s.yaw / kDeg, s.pitch / kDeg, s.fov, cfg.speed, cfg.sens, cfg.invert);
    PlatConsolePrint("freecam: on (the riders get no input; F or Square / X freezes, Esc or Back leaves)");
    return 1;
}

float Clampf(float v, float lo, float hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

void Preview()
{
    PcThumbCamera c;
    View(&c);
    int r = PcThumbFreeShot(&c);
    Message(r > 0 ? "Thumbnail: shooting" : r < 0 ? "Thumbnail: a shot is under way"
                                                 : "Thumbnails need an imported course (Track Packs)");
}

void Save()
{
    PcThumbCamera c;
    char engine[16] = "", line[96];
    View(&c);
    int r = PcThumbFreeSave(&c, engine, sizeof engine);
    if (r > 0)
        snprintf(line, sizeof line, "Thumbnail camera saved for %s", engine);
    else
        snprintf(line, sizeof line, "%s", r < 0 ? "Thumbnail camera NOT saved"
                                                : "Thumbnails need an imported course (Track Packs)");
    Message(line);
}

void Print()
{
    char pose[96] = "";
    if (s.fov > 0.0f)               // (it has been on: its last pose)
        snprintf(pose, sizeof pose, " at (%.0f, %.0f, %.0f) yaw %.1f pitch %.1f fov %.1f%s", s.eye[0], s.eye[1],
                 s.eye[2], s.yaw / kDeg, s.pitch / kDeg, s.fov, s.frozen ? " (frozen)" : "");
    PlatConsolePrint("freecam: %s%s; speed %.1f m/s sens %.2f invert %d hud %d", s.on ? "on" : "off", pose, cfg.speed,
                     cfg.sens, cfg.invert, cfg.hud);
}

/** The face button's name at position @p face (ePlatFace) on device @p device. */
const char* FaceName(int device, int face)
{
    switch (PlatInputFaceLabel(device, face)) {
    case kPlatLabelA: return "A";
    case kPlatLabelB: return "B";
    case kPlatLabelX: return "X";
    case kPlatLabelY: return "Y";
    case kPlatLabelCross: return "Cross";
    case kPlatLabelCircle: return "Circle";
    case kPlatLabelSquare: return "Square";
    case kPlatLabelTriangle: return "Triangle";
    default: return "?";
    }
}

} // namespace

extern "C" int PcFreeCamView(PcThumbCamera* out)
{
    if (!s.on)
        return 0;
    View(out);
    return 1;
}

extern "C" int PcFreeCamOn(void)
{
    return s.on;
}

extern "C" int PcFreeCamHold(struct cGame* game)
{
    return s.on && s.frozen && game == s.game;
}

extern "C" void PcFreeCamCommand(int argc, char** argv)
{
    const char* sub = argc > 1 ? argv[1] : "";
    if (!*sub || !strcmp(sub, "toggle")) {
        if (s.on)
            Off("freecam");
        else
            On();
        return;
    }
    if (!strcmp(sub, "on")) {
        if (!s.on)
            On();
        return;
    }
    if (!strcmp(sub, "off")) {
        if (s.on)
            Off("freecam off");
        else
            PlatConsolePrint("freecam: already off");
        return;
    }
    if (!strcmp(sub, "show"))
        return Print();
    if (!strcmp(sub, "freeze")) {
        if (!s.on)
            return PlatConsolePrint("freecam: the freeze needs the free camera on");
        Freeze(argc > 2 ? atoi(argv[2]) != 0 : !s.frozen);
        return PlatConsolePrint("freecam: the world %s", s.frozen ? "frozen" : "running");
    }
    if (argc < 3)
        return PlatConsolePrint("freecam [on|off|freeze [0|1]|hud 0|1|speed M|sens S|invert 0|1|fov DEG|show]");
    float v = (float)atof(argv[2]);
    if (!strcmp(sub, "speed"))
        cfg.speed = Clampf(v, kMinSpeed, kMaxSpeed);
    else if (!strcmp(sub, "sens"))
        cfg.sens = Clampf(v, 0.05f, 10.0f);
    else if (!strcmp(sub, "invert"))
        cfg.invert = atoi(argv[2]) != 0;
    else if (!strcmp(sub, "hud"))
        cfg.hud = atoi(argv[2]) != 0;
    else if (!strcmp(sub, "fov") && !s.on)
        return PlatConsolePrint("freecam: it starts at the game camera's field of view: set it while on");
    else if (!strcmp(sub, "fov"))
        s.fov = Clampf(v, kMinFov, kMaxFov);
    else
        return PlatConsolePrint("freecam: unknown '%s' (help freecam)", sub);
    Print();
}

extern "C" void PcFreeCamFrame(void)
{
    if (!s.on)
        return;
    cGame* g = Game();
    if (g != s.game || Refusal(g))
        return Off(g != s.game ? "the race was left" : Refusal(g));
    const unsigned long long now = HostMonotonicNs();
    static int sFixed = -1, sTrace = -1;
    if (sFixed < 0) {
        const char* e = getenv("SSX3_FREECAM_FIXED");   // tests: a step of 1/59.94 s a frame (the same path each run)
        const char* t = getenv("SSX3_FREECAM_TRACE");   // tests: the pose every N frames in the log
        sFixed = e && *e == '1';
        sTrace = t ? atoi(t) : 0;
    }
    // The gap clamped as an integer (at most 0.1 s), then a 32-bit int to float: an unsigned 64-bit to float
    // conversion takes x87 arithmetic on i386 (fild + fadd of 2^64), which the determinism audit refuses.
    const unsigned long long gap = now - s.lastNs;
    const int gapNs = gap > 100000000ull ? 100000000 : (int)gap;
    float dt = sFixed ? 1.0f / 59.94f : (float)gapNs * 1e-9f;
    dt = Clampf(dt, 0.0f, 0.1f);
    s.lastNs = now;
    s.frames++;

    sPlatFreeCamPad pad;
    PlatInputFreeCamPad(&pad);
    const unsigned press = pad.buttons & ~s.padPrev;
    s.padPrev = pad.buttons;
    const int console = PlatConsoleIsOpen();
    float mx, my;
    int wheel;
    PlatPointerTakeLook(&mx, &my, &wheel);
    int keyEsc = PlatInputKeyTake(kKeyEscape), keyF = PlatInputKeyTake(kKeyF), keyH = PlatInputKeyTake(kKeyH);
    int keyEnter = PlatInputKeyTake(kKeyReturn) + PlatInputKeyTake(kKeyKpEnter), keyS = PlatInputKeyTake(kKeyS);
    if (console)                    // the console has the keyboard and the mouse
        mx = my = 0.0f, wheel = keyEsc = keyF = keyH = keyEnter = keyS = 0;
    const int ctrl = PlatInputKeyDown(kKeyLCtrl) || PlatInputKeyDown(kKeyRCtrl);
    const int shift = PlatInputKeyDown(kKeyLShift) || PlatInputKeyDown(kKeyRShift);

    // a thumbnail being shot (its camera stands in) or one the console holds: the free camera waits
    if (PcThumbShooting() || PcThumbConsoleHeld()) {
        s.shotSeen |= PcThumbShooting();
        s.vel[0] = s.vel[1] = s.vel[2] = s.turn[0] = s.turn[1] = 0.0f;
        return;
    }
    if (s.shotSeen) {
        s.shotSeen = 0;
        Message("Thumbnail written: preview top right (thumbcam save or Ctrl+S keeps the camera)");
    }

    if ((press & kSelect) || keyEsc)
        return Off(keyEsc ? "Esc" : "Back");
    if ((press & kSquare) || keyF)
        Freeze(!s.frozen);
    if ((press & kCircle) || keyH) {
        cfg.hud = !cfg.hud;
        HostLog("freecam", "overlay %s", cfg.hud ? "shown" : "hidden");
    }
    if (press & kL1)
        cfg.speed = Clampf(cfg.speed * 0.5f, kMinSpeed, kMaxSpeed);
    if (press & kR1)
        cfg.speed = Clampf(cfg.speed * 2.0f, kMinSpeed, kMaxSpeed);
    if (press & (kL1 | kR1))
        HostLog("freecam", "speed %.1f m/s", cfg.speed);
    if ((press & kUp) || (press & kDown) || wheel) {
        s.fov -= kFovStep * (float)wheel + ((press & kUp) ? kFovStep : 0.0f) - ((press & kDown) ? kFovStep : 0.0f);
        s.fov = Clampf(s.fov, kMinFov, kMaxFov);
    }
    if ((press & kCross) || keyEnter)
        return Preview();           // the shot's camera is this frame's pose
    if ((press & kTriangle) || (keyS && ctrl))
        Save();

    // look: the right stick's rate (eased; squared for fine aim), the mouse's counts as they come
    const float inv = cfg.invert ? -1.0f : 1.0f;
    float sx = pad.axis[kRX], sy = pad.axis[kRY];
    float want[2] = {-sx * (sx < 0 ? -sx : sx), -sy * (sy < 0 ? -sy : sy) * inv};
    const float le = 1.0f - expf(-dt / kLookEase);
    for (int i = 0; i < 2; i++)
        s.turn[i] += (want[i] * kStickTurn * kDeg * cfg.sens - s.turn[i]) * le;
    s.yaw += s.turn[0] * dt - mx * kMouseTurn * kDeg * cfg.sens;
    s.pitch += s.turn[1] * dt - my * kMouseTurn * kDeg * cfg.sens * inv;
    s.pitch = Clampf(s.pitch, -kMaxPitch * kDeg, kMaxPitch * kDeg);
    if (s.yaw > kPi)
        s.yaw -= 2.0f * kPi;
    else if (s.yaw < -kPi)
        s.yaw += 2.0f * kPi;

    // move: forward along the view, right along the horizon, up along world z
    const int keys = !console;
    float fwd = -pad.axis[kLY] + (keys ? (float)PlatInputKeyDown(kKeyW) - (float)(PlatInputKeyDown(kKeyS) && !ctrl)
                                       : 0.0f);
    float right = pad.axis[kLX] + (keys ? (float)PlatInputKeyDown(kKeyD) - (float)PlatInputKeyDown(kKeyA) : 0.0f);
    float down = pad.axis[kAL2] > 0.0f ? pad.axis[kAL2] : (pad.buttons & kL2) ? 1.0f : 0.0f;
    float up = pad.axis[kAR2] > 0.0f ? pad.axis[kAR2] : (pad.buttons & kR2) ? 1.0f : 0.0f;
    up += (keys ? (float)PlatInputKeyDown(kKeyE) - (float)PlatInputKeyDown(kKeyQ) : 0.0f) - down;
    fwd = Clampf(fwd, -1.0f, 1.0f), right = Clampf(right, -1.0f, 1.0f), up = Clampf(up, -1.0f, 1.0f);
    float speed = cfg.speed * 100.0f;                       // cm/s
    if (pad.buttons & (kL3 | kR3))
        speed *= kBoost;
    if (keys && shift)
        speed *= kFast;
    if (keys && ctrl)
        speed *= kSlow;
    float d[3];
    Dir(d);
    const float r[3] = {__builtin_sinf(s.yaw), -__builtin_cosf(s.yaw), 0.0f};
    const float me = 1.0f - expf(-dt / kMoveEase);
    float step = 0.0f;
    for (int i = 0; i < 3; i++) {
        float target = (d[i] * fwd + r[i] * right + (i == 2 ? up : 0.0f)) * speed;
        s.vel[i] += (target - s.vel[i]) * me;
        s.eye[i] += s.vel[i] * dt;
        step += s.vel[i] * dt * s.vel[i] * dt;
    }
    if (s.frames > 1)
        GfxPaceViewLeap(sqrtf(step));   // a move, not a cut: the in-between pictures interpolate it
    if (sTrace > 0 && s.frames % sTrace == 0)
        HostLog("freecam", "frame %d pad %d: (%.0f, %.0f, %.0f) yaw %.1f pitch %.1f fov %.1f speed %.1f%s", s.frames,
                PlatInputFrame(), s.eye[0], s.eye[1], s.eye[2], s.yaw / kDeg, s.pitch / kDeg, s.fov, cfg.speed,
                s.frozen ? " frozen" : "");
}

extern "C" void PcFreeCamDraw(void)
{
    if (!s.on)
        return;
    float uv[4];
    const bool preview = PcThumbsPreviewReady(uv) != 0;
    const bool overlay = cfg.hud && !PcThumbShooting();
    if (!overlay && !preview)
        return;
    if (!overlay) {
        PcUiBegin();
        PcThumbsPreviewDraw(uv);
        PcUiEnd();
        return;
    }
    const int dev = PlatInputLastDevice(0);
    const bool pad = dev != kPlatDeviceKeyboard && dev != kPlatDeviceNone;
    const bool ps = dev == kPlatDevicePS3 || dev == kPlatDevicePS4 || dev == kPlatDevicePS5;
    const bool nx = dev == kPlatDeviceSwitch;
    char l1[160], l2[160], l3[160], l4[160];
    snprintf(l1, sizeof l1, "Speed %.1f m/s   FOV %.0f   Position %.0f %.0f %.0f", cfg.speed, s.fov, s.eye[0],
             s.eye[1], s.eye[2]);
    if (pad) {
        const char* lb = ps ? "L1" : nx ? "L" : "LB";
        const char* rb = ps ? "R1" : nx ? "R" : "RB";
        const char* lt = ps ? "L2" : nx ? "ZL" : "LT";
        const char* rt = ps ? "R2" : nx ? "ZR" : "RT";
        const char* back = dev == kPlatDevicePS3 ? "Select" : dev == kPlatDevicePS4 ? "Share"
                           : dev == kPlatDevicePS5 ? "Create" : nx ? "Minus" : "View";
        snprintf(l2, sizeof l2, "Left stick move   Right stick look   %s / %s down / up   %s / %s speed", lt, rt, lb,
                 rb);
        snprintf(l3, sizeof l3, "Stick click boost   D-pad FOV   %s freeze   %s overlay", FaceName(dev, kPlatFaceWest),
                 FaceName(dev, kPlatFaceEast));
        snprintf(l4, sizeof l4, "%s thumbnail preview   %s save   %s leave", FaceName(dev, kPlatFaceSouth),
                 FaceName(dev, kPlatFaceNorth), back);
    } else {
        snprintf(l2, sizeof l2, "WASD move   Mouse look   Q / E down / up   Shift fast   Ctrl slow");
        snprintf(l3, sizeof l3, "Wheel FOV   F freeze   H overlay");
        snprintf(l4, sizeof l4, "Enter thumbnail preview   Ctrl+S save   Esc leave");
    }
    const bool msg = s.msg[0] && PcUiNowMs() - s.msgMs < kMsgMs;
    const float size = 22.0f, line = 30.0f, x = 64.0f, y = 56.0f;
    float w = 0.0f;
    const char* lines[] = {l1, l2, l3, l4, s.msg};
    for (int i = 0; i < (msg ? 5 : 4); i++) {
        float tw = PcUiTextWidth(size, lines[i]);
        w = tw > w ? tw : w;
    }
    PcUiBegin();
    PcUiRect r = {x, y, w + 40.0f, 46.0f + line * (msg ? 5.0f : 4.0f) + 10.0f};
    PcUiPanel(r, 0.85f);
    PcUiText(x + 20.0f, y + 12.0f, 26.0f, kPcUiOrange, "FREE CAMERA", kPcUiBold);
    if (s.frozen)
        PcUiText(x + 20.0f + PcUiTextWidth(26.0f, "FREE CAMERA") + 24.0f, y + 12.0f, 26.0f, kPcUiAmber, "FROZEN",
                 kPcUiBold);
    for (int i = 0; i < (msg ? 5 : 4); i++)
        PcUiText(x + 20.0f, y + 50.0f + line * (float)i, size, i == 0 ? kPcUiInk : i == 4 ? kPcUiLime : kPcUiSoft,
                 lines[i], 0);
    if (preview)
        PcThumbsPreviewDraw(uv);
    PcUiEnd();
}
