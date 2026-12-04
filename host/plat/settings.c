// Host platform layer: plat/settings, the PC port's settings file (see settings.h). Never compiled by the PS2 build.
#include "settings.h"

#include "hostlog.h"
#include "savefs.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** One setting: its key, default and the comment written beside it (the first run's file). */
typedef struct {
    const char* section;    ///< the [section] it is written under (only a new section starts a header)
    const char* key;
    const char* value;      ///< the default
    const char* comment;
} sSettingDef;

static const sSettingDef kDefs[] = {
    {"display", "window_width", "1920", "the window's size at start, in pixels (made to fit the desktop)"},
    {"display", "window_height", "1080", ""},
    {"display", "fullscreen", "0", "1: start in borderless fullscreen; Alt+Enter toggles it"},
    {"display", "render_scale", "0", "0: render at the window's size; 1 to 8: the PS2's 640 x 448 times N, scaled"},
    {"display", "aspect", "auto", "the picture's shape: auto (the window's), 4:3, 16:9, 16:10 or 21:9 (bars fill the "
                                  "rest)"},
    {"display", "widescreen", "1", "1: the 3D fills a wide picture with a wider view (Hor+), races and menus; race: "
                                   "races only; 0: 4:3, pillarboxed (movies always play 4:3)"},
    {"display", "ui", "native", "the 2D (HUD, menus, text) over a wide picture: native = its own shape at the "
                                "picture's height, the HUD's edge widgets at the edges, the rest centred; 43 = the 4:3 "
                                "layout centred; stretch = stretched across (as PCSX2's widescreen patches)"},
    {"display", "ui_width", "2.4", "ui=native: the widest the HUD's edges sit apart, as an aspect (2.4: a 21:9 "
                                   "monitor's whole width, the middle of a 32:9 one; full = the picture's edges)"},
    {"display", "ui_images", "centre", "full-screen pictures and backdrops (menus, the MComm frame): centre = their "
                                       "own shape; extend = their own shape, their edge columns continued across the "
                                       "sides; stretch = across the picture"},
    {"display", "vsync", "1", "1: wait for the display's refresh (the game paces itself at 59.94 Hz either way)"},
    {"display", "fps", "native", "native: one picture per game tick (59.94 Hz, as the PS2); uncapped: pictures "
                                 "between the ticks too, interpolated, as many as the display takes (vsync) or the "
                                 "PC draws; 10 to 1000: interpolated, at most that many per second. The game logic "
                                 "keeps its 59.94 Hz tick either way"},
    {"quality", "msaa", "4", "multisample anti-aliasing of the 3D scene: 1 (off), 2, 4 or 8"},
    {"quality", "anisotropy", "16", "1: the PS2's own mip selection (TEX1 K / L); 2 to 16: anisotropic filtering"},
    {"quality", "shadow_scale", "4", "rider shadow textures: the PS2's 128 x 128 times N (1 to 4)"},
    {"textures", "texture_pack", "1", "1: use the PCSX2-format texture pack in texture_pack_dir"},
    {"textures", "texture_pack_dir", "", "a folder holding replacements\\ (PCSX2's layout); empty: "
                                         "%USERPROFILE%\\Documents\\PCSX2\\textures\\SLUS-20772 when it exists"},
    {"textures", "texture_pack_preload", "1", "1: read every replacement at start on a background thread; 0: each on "
                                              "first use"},
    {"game", "movies", "1", "1: play the movies (the EA and THX logos, the intro, the Previews and reward videos); "
                            "0: skip them"},
    {"game", "console", "1", "1: the grave key (left of 1) opens the developer console (CONSOLE.md); 0: off"},
};

enum { kNumDefs = sizeof kDefs / sizeof kDefs[0], kMaxValue = 512 };

static char sValues[kNumDefs][kMaxValue];   // the file's values (or the defaults)
static char sPath[1024];
static int sLoaded;

/** Keys of earlier rounds that a settings file may still hold: read without effect (round S10: hud and fe -> ui). */
static const char* const kRetired[] = {"hud", "fe"};

static int Retired(const char* key)
{
    for (int i = 0; i < (int)(sizeof kRetired / sizeof kRetired[0]); i++)
        if (!strcmp(kRetired[i], key))
            return 1;
    return 0;
}

static int FindKey(const char* key)
{
    for (int i = 0; i < kNumDefs; i++)
        if (!strcmp(kDefs[i].key, key))
            return i;
    return -1;
}

/** @p s without leading and trailing blanks, in place. */
static char* Trim(char* s)
{
    while (*s && isspace((unsigned char)*s))
        s++;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1]))
        s[--n] = 0;
    return s;
}

/** The first run's file: every key at its default, with its comment. */
static void WriteDefaults(void)
{
    static char text[8192];
    int n = snprintf(text, sizeof text,
                     "; SSX 3 PC settings (notes/port/SETTINGS.md). Written with the defaults on the first run; edit "
                     "and restart.\n; Any key can be overridden by an environment variable SSX3_<KEY>, e.g. "
                     "SSX3_MSAA=1.\n");
    const char* section = "";
    for (int i = 0; i < kNumDefs && n < (int)sizeof text; i++) {
        if (strcmp(section, kDefs[i].section)) {
            section = kDefs[i].section;
            n += snprintf(text + n, sizeof text - n, "\n[%s]\n", section);
        }
        if (kDefs[i].comment[0] && n < (int)sizeof text)
            n += snprintf(text + n, sizeof text - n, "; %s\n", kDefs[i].comment);
        if (n < (int)sizeof text)
            n += snprintf(text + n, sizeof text - n, "%s = %s\n", kDefs[i].key, kDefs[i].value);
    }
    if (n >= (int)sizeof text)
        return;
    if (SaveFsWriteAtomic(sPath, text, (unsigned int)n) == 0)
        HostLog("settings", "wrote the defaults to %s", sPath);
    else
        HostLog("settings", "cannot write %s: %s", sPath, SaveFsError());
}

static void Load(void)
{
    unsigned char* data = 0;
    unsigned int size = 0;

    sLoaded = 1;
    for (int i = 0; i < kNumDefs; i++)
        snprintf(sValues[i], kMaxValue, "%s", kDefs[i].value);
    const char* path = getenv("SSX3_SETTINGS");
    if (path && *path) {
        snprintf(sPath, sizeof sPath, "%s", path);
    } else {
        const char* root = SaveFsRoot();
        SaveFsMkdirs(root);
#ifdef _WIN32
        snprintf(sPath, sizeof sPath, "%s\\settings.ini", root);
#else
        snprintf(sPath, sizeof sPath, "%s/settings.ini", root);
#endif
    }
    if (SaveFsReadAll(sPath, &data, &size) != 0) {
        WriteDefaults();
        return;
    }
    char* text = (char*)malloc(size + 1);
    if (!text) {
        free(data);
        return;
    }
    memcpy(text, data, size);
    text[size] = 0;
    free(data);
    int line = 0;
    for (char* s = text; s && *s; line++) {
        char* next = strchr(s, '\n');
        if (next)
            *next++ = 0;
        char* semi = strchr(s, ';');
        if (semi)
            *semi = 0;
        char* l = Trim(s);
        char* eq = strchr(l, '=');
        if (*l && *l != '[' && *l != '#') {
            if (!eq) {
                HostLog("settings", "%s line %d: not key = value", sPath, line + 1);
            } else {
                *eq = 0;
                int k = FindKey(Trim(l));
                if (k < 0 && Retired(Trim(l)))
                    HostLog("settings", "%s line %d: %s is retired (round S10: see ui), ignored", sPath, line + 1,
                            Trim(l));
                else if (k < 0)
                    HostLog("settings", "%s line %d: unknown key %s", sPath, line + 1, Trim(l));
                else
                    snprintf(sValues[k], kMaxValue, "%s", Trim(eq + 1));
            }
        }
        s = next;
    }
    free(text);
    HostLog("settings", "read %s", sPath);
}

const char* PlatSetting(const char* key)
{
    char env[96];
    int k = FindKey(key);

    if (!sLoaded)
        Load();
    if (k < 0)
        return "";
    int n = snprintf(env, sizeof env, "SSX3_");
    for (const char* p = key; *p && n < (int)sizeof env - 1; p++)
        env[n++] = (char)toupper((unsigned char)*p);
    env[n] = 0;
    const char* e = getenv(env);
    if (e)
        return e;
    return sValues[k];
}

int PlatSettingInt(const char* key, int fallback)
{
    const char* v = PlatSetting(key);
    char* end;
    long n = strtol(v, &end, 10);
    return *v && end != v ? (int)n : fallback;
}

const char* PlatSettingsPath(void)
{
    if (!sLoaded)
        Load();
    return sPath;
}
