// Host platform layer: plat/gfx, the button prompts (see prompts.h; docs/port/INPUT.md "Button prompts"). Never
// compiled by the PS2 build.

#include <stdio.h>
#include <string.h>

#include "prompts.h"
#include "pcgraphicsman.h"
#include "render/2drender.h"            // tBxVertex
#include "../plat/hostlog.h"
#include "../plat/input.h"
#include "../plat/window.h"

#ifdef _WIN32
#include <SDL3/SDL.h>
#endif

namespace {

/** The elements of the button page that prompts redraw (their names: the .LUI hashes' 4-letter keys). */
enum eSlot {
    kSlotTriangle, kSlotSquare, kSlotCross, kSlotCircle,
    kSlotSelect,                    ///< "btsl": the grey bar
    kSlotStart,                     ///< "btst": the arrow
    kSlotLStick,                    ///< "astk"
    kSlotDpad,                      ///< "dpad"
    kSlotR1, kSlotL1, kSlotR2, kSlotL2,     ///< the tiles by their pictures ("bsl2" shows L1, "bsl1" L2)
    kSlotRStick,                    ///< "astR"
    kSlotPad,                       ///< the DualShock picture (Controller Settings)
    kSlots
};

/** The elements' rectangles on the 256 x 256 page (the four LUIs' texture tables: FE, OV, SU, GL). */
const float kSlotRect[kSlots][4] = {
    {12.5f, 123.5f, 32.5f, 142.5f}, {34.5f, 123.5f, 54.5f, 142.5f}, {56.5f, 123.5f, 76.5f, 142.5f},
    {78.5f, 123.5f, 97.5f, 142.5f}, {103.5f, 128.5f, 121.5f, 138.5f}, {125.5f, 127.5f, 144.5f, 140.5f},
    {4.5f, 156.5f, 40.5f, 192.5f}, {48.5f, 155.5f, 89.5f, 196.5f}, {121.5f, 157.5f, 148.5f, 172.5f},
    {151.5f, 157.5f, 178.5f, 172.5f}, {121.5f, 174.5f, 148.5f, 189.5f}, {151.5f, 174.5f, 178.5f, 189.5f},
    {191.5f, 156.5f, 226.5f, 191.5f}, {7.5f, 5.5f, 176.5f, 111.5f}};

/** Each slot's face position (ePlatFace) or atlas cell (prompt_atlas.py's kPadCells), and its 24-value index. */
const struct {
    int face;                       ///< ePlatFace, or -1
    int cell;                       ///< the gamepad atlas cell when face is -1
    int value;                      ///< the pad value (input.h) the keyboard shows the key of; -1: a composite
} kSlotIcon[kSlots] = {
    {kPlatFaceNorth, 0, 8}, {kPlatFaceWest, 0, 11}, {kPlatFaceSouth, 0, 10}, {kPlatFaceEast, 0, 9},
    {-1, 4, 0}, {-1, 5, 1}, {-1, 6, -1}, {-1, 8, -1}, {-1, 10, 13}, {-1, 9, 12}, {-1, 12, 15}, {-1, 11, 14},
    {-1, 7, -1}, {-1, -1, -1}};

/** The gamepad atlas cells of the inputs up to RB (ePlatPadInput order), -1: none (the face buttons: by label). */
const signed char kInputCell[] = {-1, -1, -1, -1, 4, -1, 5, 6, 7, 9, 10};

/** The keyboard composites (the 24 values in an inverted T: up; left, down, right). */
const int kComposite[3][4] = {{6, 5, 7, 4}, {22, 20, 23, 21}, {18, 16, 19, 17}};  // d-pad, left stick, right stick

/**
 * Round C2: the atlas cell of the group gamepad input @p src belongs to: the d-pad's directions the d-pad (8), the
 * sticks' directions their stick (6, 7); -1 for another input.
 */
int GroupCell(int src)
{
    if (src >= kPlatPadDpadUp && src <= kPlatPadDpadRight)
        return 8;
    if (src >= kPlatPadLeftXNeg && src <= kPlatPadLeftYPos)
        return 6;
    if (src >= kPlatPadRightXNeg && src <= kPlatPadRightYPos)
        return 7;
    return -1;
}

/**
 * Slot @p s's gamepad atlas cell on @p device: the cell of the input bound to its button (round K2:
 * PlatInputPadSource; the face buttons by their label on @p device), else the slot's own. Round C2: the sources
 * follow the context (the menus' layout, gameplay's bindings); a button bound to a d-pad or stick direction shows
 * that d-pad or stick; the d-pad and stick pictures show the d-pad or stick their four values come from, when one
 * gives all four.
 */
int PadCell(int s, int device)
{
    int value = kSlotIcon[s].value, src = value >= 0 ? PlatInputPadSource(value) : -1;
    if (value < 0 && (s == kSlotDpad || s == kSlotLStick || s == kSlotRStick)) {
        const int* comp = kComposite[s == kSlotDpad ? 0 : s == kSlotLStick ? 1 : 2];
        int cell = GroupCell(PlatInputPadSource(comp[0]));
        for (int k = 1; k < 4 && cell >= 0; k++)
            cell = GroupCell(PlatInputPadSource(comp[k])) == cell ? cell : -1;
        return cell >= 0 ? cell : kSlotIcon[s].cell;
    }
    if (GroupCell(src) >= 0)
        return GroupCell(src);
    int face = src >= kPlatPadSouth && src <= kPlatPadNorth ? src : src < 0 ? kSlotIcon[s].face : -1;
    if (face >= 0) {
        int label = PlatInputFaceLabel(device, face);
        return label > 0 ? (label - 1) & 3 : 0;
    }
    if (src == kPlatPadLeftTrigger || src == kPlatPadRightTrigger)
        return src == kPlatPadLeftTrigger ? 11 : 12;
    if (src == kPlatPadTouchpad)
        return 4;
    if (src > 0 && src < (int)sizeof kInputCell && kInputCell[src] >= 0)
        return kInputCell[src];
    return kSlotIcon[s].cell;       // no icon for it (a paddle, Guide): the button's own picture
}

/** Where the DualShock picture's buttons are (page texels: centre x, y, and the icon's size there). */
const float kPadSpot[13][3] = {
    {148.8f, 58.8f, 13}, {133.8f, 73.8f, 13}, {144.5f, 87.0f, 13}, {158.8f, 73.8f, 13},    // face, as eSlot
    {75.0f, 67.5f, 12}, {107.5f, 67.5f, 12}, {65.5f, 96.0f, 20}, {35.0f, 72.5f, 26},       // select .. d-pad
    {147.0f, 17.0f, 11}, {40.0f, 17.0f, 11}, {147.0f, 6.0f, 11}, {40.0f, 6.0f, 11},        // R1 L1 R2 L2
    {115.5f, 96.0f, 20}};

enum {
    kLevels = 3,                    ///< each atlas at cells of 128, 64 and 32 pixels
    kPadCols = 4, kKeyCols = 16,    ///< cells a row (prompt_atlas.py)
    kMaxCells = 128,
    kMaxQuads = 32
};

/** One family's atlas, loaded on first use. */
struct sAtlas {
    int tried;
    int tex[kLevels];               ///< texture ids (cPCGraphicsMan::promptTexture), -1: none
    int width, height, cell;        ///< level 0's size and cell
    int numCells;
    float box[kMaxCells][4];        ///< each cell's drawn part (alpha > 0), in level-0 pixels
};

sAtlas gAtlas[kGfxPromptFamilies];
unsigned char gPage[kGfxMaxTextures];          // 1: a button page
int gAnyPage = -1;                              // round K3: a texture that is a button page, or -1
cPCGraphicsMan* gMan;                           // round K3: the PC renderer (noted by promptStrip), or 0

/** Round K3: one given input's icon (GfxPromptDrawInput) in place of the swap's own choice for the next strip. */
struct sForced {
    int on;
    int family, device;
    int cell;                       ///< the atlas cell (not used by family ps2: the strip's own picture)
} gForced;
short gKeyCell[512];                            // SDL scancode -> keyboard cell (-1: none)
int gBlankCell = -1;                            // the keyboard's blank key (any key with no icon)
const char* const kFamilyName[kGfxPromptFamilies] = {"ps2", "xbox", "ps4", "ps5", "switch", "keyboard"};

/** The shape's long name (its 0x70 attachment), or "". */
const char* ShapeName(const unsigned char* shape)
{
    const unsigned char* p = shape;
    for (int n = 0; n < 16; n++) {
        unsigned int w0;
        memcpy(&w0, p, 4);
        if ((w0 & 0xFF) == 0x70)
            return (const char*)p + 4;
        if (!(w0 >> 8))
            break;
        p += w0 >> 8;
    }
    return "";
}

/** The slot whose rectangle the strip's UVs cover (within 0.75 texel), or -1. */
int MatchSlot(const tBxVertex* v)
{
    float u0 = 1e9f, v0 = 1e9f, u1 = -1e9f, v1 = -1e9f;
    for (int i = 0; i < 4; i++) {
        float q = v[i].one != 0.0f ? 1.0f / v[i].one : 1.0f;
        float u = v[i].u * q * 256.0f, t = v[i].v * q * 256.0f;
        u0 = u < u0 ? u : u0, u1 = u > u1 ? u : u1;
        v0 = t < v0 ? t : v0, v1 = t > v1 ? t : v1;
    }
    for (int s = 0; s < kSlots; s++)
        if (__builtin_fabsf(u0 - kSlotRect[s][0]) < 0.75f && __builtin_fabsf(v0 - kSlotRect[s][1]) < 0.75f
            && __builtin_fabsf(u1 - kSlotRect[s][2]) < 0.75f && __builtin_fabsf(v1 - kSlotRect[s][3]) < 0.75f)
            return s;
    return -1;
}

#ifdef _WIN32
/** Reads pc/assets/prompts/prompts_<family>.png (copied beside the executable) as RGBA8. */
unsigned char* LoadPng(const char* name, int* w, int* h)
{
    char path[1024];
    const char* base = SDL_GetBasePath();
    snprintf(path, sizeof path, "%sprompts\\%s", base ? base : "", name);
    SDL_Surface* s = SDL_LoadPNG(path);
    if (!s) {
        HostLog("gfx", "prompts: %s: %s", path, SDL_GetError());
        return 0;
    }
    SDL_Surface* c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(s);
    if (!c)
        return 0;
    unsigned char* rgba = new unsigned char[(size_t)c->w * c->h * 4];
    for (int y = 0; rgba && y < c->h; y++)
        memcpy(rgba + (size_t)y * c->w * 4, (const unsigned char*)c->pixels + (size_t)y * c->pitch, c->w * 4);
    *w = c->w, *h = c->h;
    SDL_DestroySurface(c);
    return rgba;
}

/**
 * prompts_keyboard.txt: "<scancode> <cell>" lines, read once (round H7: pc/ui's prompts ask too, from the EE main
 * thread, GfxPromptKeyCell; the table is made aside and copied in whole, so a reader never sees it half made).
 */
void LoadKeyCells()
{
    static volatile int done;
    if (done)
        return;
    char path[1024];
    const char* base = SDL_GetBasePath();
    snprintf(path, sizeof path, "%sprompts\\prompts_keyboard.txt", base ? base : "");
    short cells[512];
    int blank = -1;
    memset(cells, 0xFF, sizeof cells);
    FILE* f = fopen(path, "r");
    if (f) {
        char line[128];
        int code, cell;
        while (fgets(line, sizeof line, f))
            if (line[0] != '#' && sscanf(line, "%d %d", &code, &cell) == 2 && code >= 0 && code < 512) {
                if (code == 0)
                    blank = cell;
                else
                    cells[code] = (short)cell;
            }
        fclose(f);
    }
    memcpy(gKeyCell, cells, sizeof gKeyCell);
    gBlankCell = blank;
    done = 1;
}
#else
unsigned char* LoadPng(const char*, int*, int*)
{
    return 0;                       // the Linux host has no SDL: the game's own pictures
}

void LoadKeyCells()
{
    memset(gKeyCell, 0xFF, sizeof gKeyCell);
}
#endif

/** Halves an RGBA8 image (2 x 2 box, alpha-weighted colour). */
unsigned char* Half(const unsigned char* src, int w, int h)
{
    int hw = w / 2, hh = h / 2;
    unsigned char* out = new unsigned char[(size_t)hw * hh * 4];
    for (int y = 0; out && y < hh; y++)
        for (int x = 0; x < hw; x++) {
            int c[4] = {0, 0, 0, 0};
            for (int k = 0; k < 4; k++) {
                const unsigned char* p = src + ((size_t)(2 * y + (k >> 1)) * w + 2 * x + (k & 1)) * 4;
                for (int j = 0; j < 3; j++)
                    c[j] += p[j] * p[3];
                c[3] += p[3];
            }
            unsigned char* o = out + ((size_t)y * hw + x) * 4;
            for (int j = 0; j < 3; j++)
                o[j] = (unsigned char)(c[3] ? c[j] / c[3] : 0);
            o[3] = (unsigned char)((c[3] + 2) / 4);
        }
    return out;
}

/** A pixel's alpha. */
inline int Alpha(const unsigned char* rgba, int w, int x, int y)
{
    return rgba[((size_t)y * w + x) * 4 + 3];
}

/** The icon's box in a cell of family @p f, on level 0's pixels. */
const float* CellBox(int f, int cell)
{
    return gAtlas[f].box[cell];
}

/**
 * The position (x, y, z, w) at page texel (@p u, @p v) of a strip whose first three vertices have page texels @p uv
 * (an affine map: the game's quads are rectangles of the page, moved, scaled, turned or flipped).
 */
void MapUv(const tBxVertex* src, const float uv[3][2], float det, float u, float v, float* pos)
{
    float a = uv[1][0] - uv[0][0], b = uv[2][0] - uv[0][0], c = uv[1][1] - uv[0][1], d = uv[2][1] - uv[0][1];
    float r = u - uv[0][0], s = v - uv[0][1];
    float ps = (d * r - b * s) / det, pt = (a * s - c * r) / det;
    const float* p0 = &src[0].p.x;
    const float* p1 = &src[1].p.x;
    const float* p2 = &src[2].p.x;
    for (int i = 0; i < 4; i++)
        pos[i] = p0[i] + ps * (p1[i] - p0[i]) + pt * (p2[i] - p0[i]);
}

/** Position @p pos (x, y, z, w) through screenWorld matrix @p m: GS pixels in @p xy. */
void ToScreen(const t4Matrix& m, const float* pos, float* xy)
{
    float x = m.row[0].x * pos[0] + m.row[1].x * pos[1] + m.row[2].x * pos[2] + m.row[3].x * pos[3];
    float y = m.row[0].y * pos[0] + m.row[1].y * pos[1] + m.row[2].y * pos[2] + m.row[3].y * pos[3];
    float w = m.row[0].w * pos[0] + m.row[1].w * pos[1] + m.row[2].w * pos[2] + m.row[3].w * pos[3];
    xy[0] = w != 0.0f ? x / w : x;
    xy[1] = w != 0.0f ? y / w : y;
}

/**
 * The strip's scales at page texel (@p u, @p v) (round P2): @p unit its position units per page texel along u and v
 * (the game's 640 x 480 UI units, square on the 4:3 picture, where the pictures are round; GS pixels are not), and
 * @p half the page texels of half a GS pixel right and down. The GS samples pixel (i, j) at (i, j), so a quad from x0
 * to x1 shows its texture from x0 - 0.5 to x1 - 0.5 (the back ends reproduce it, gfxdraw.h): a box drawn edge to edge
 * loses its last half pixel at the right and bottom. Moving the quad's region of the map by @p half (positions and
 * texture alike) shows the whole box, at the place the strip's own texels show.
 */
void StripScales(const tBxVertex* src, const float uv[3][2], float det, const t4Matrix& m, float u, float v,
                 float unit[2], float half[2])
{
    float p[3][4], s[3][2];
    for (int i = 0; i < 3; i++) {
        MapUv(src, uv, det, u + (i == 1), v + (i == 2), p[i]);
        ToScreen(m, p[i], s[i]);
    }
    for (int i = 0; i < 2; i++) {
        float dx = p[i + 1][0] - p[0][0], dy = p[i + 1][1] - p[0][1];
        unit[i] = __builtin_sqrtf(dx * dx + dy * dy);
    }
    float ax = s[1][0] - s[0][0], ay = s[1][1] - s[0][1], bx = s[2][0] - s[0][0], by = s[2][1] - s[0][1];
    float d = ax * by - bx * ay;
    half[0] = __builtin_fabsf(d) > 1e-9f ? 0.5f * (by - bx) / d : 0.0f;
    half[1] = __builtin_fabsf(d) > 1e-9f ? 0.5f * (ax - ay) / d : 0.0f;
}

/** A vertex of strip @p src's map at page texel (@p u, @p v), its colour from vertex 0's. */
tBxVertex MapVertex(const tBxVertex* src, const float uv[3][2], float det, float u, float v)
{
    float pos[4];
    MapUv(src, uv, det, u, v, pos);
    tBxVertex r = src[0];
    r.p.x = pos[0], r.p.y = pos[1], r.p.z = pos[2], r.p.w = pos[3];
    r.u = u / 256.0f, r.v = v / 256.0f;
    r.one = 1.0f;
    return r;
}

/**
 * The rest of the picture of button strip @p src (round P2): up to 3 quads (4 vertices each, in @p q) that extend
 * it, through its own map, to show its picture whole. The elements' rects run from their first texel's centre to
 * their last one's, so the GS (and the back ends) never show the pictures' last column and row, which hold their
 * edges (up to alpha 1 on the shoulder tiles). The picture whole is the rect half a texel wider on each side (the
 * ring beyond is empty on the page) moved by @p half (StripScales); the strip already shows all of it but the far
 * column and row (the right and bottom on screen), which these quads add beside it. They share its vertices, so
 * the strip itself is drawn as the game drew it. @return the number of quads
 */
int PictureRest(const tBxVertex* src, const float uv[3][2], float det, const float half[2], tBxVertex q[12])
{
    float su[4], sv[4];
    for (int i = 0; i < 4; i++) {
        float w = src[i].one != 0.0f ? 1.0f / src[i].one : 1.0f;
        su[i] = src[i].u * w * 256.0f, sv[i] = src[i].v * w * 256.0f;
    }
    float u0 = su[0], u1 = su[0], v0 = sv[0], v1 = sv[0];
    for (int i = 1; i < 4; i++) {
        u0 = su[i] < u0 ? su[i] : u0, u1 = su[i] > u1 ? su[i] : u1;
        v0 = sv[i] < v0 ? sv[i] : v0, v1 = sv[i] > v1 ? sv[i] : v1;
    }
    if (half[0] == 0.0f || half[1] == 0.0f || u1 - u0 < 1.0f || v1 - v0 < 1.0f)
        return 0;
    float nu = half[0] > 0.0f ? u0 : u1, fu = half[0] > 0.0f ? u1 : u0;       // near / far side: the far one is cut
    float nv = half[1] > 0.0f ? v0 : v1, fv = half[1] > 0.0f ? v1 : v0;
    float fu2 = fu + (half[0] > 0.0f ? 0.5f : -0.5f) + half[0], fv2 = fv + (half[1] > 0.0f ? 0.5f : -0.5f) + half[1];
    int a = -1, b = -1, c = -1;     // the strip's vertices at (far u, near v), (far u, far v), (near u, far v)
    for (int i = 0; i < 4; i++) {
        a = su[i] == fu && sv[i] == nv ? i : a;
        b = su[i] == fu && sv[i] == fv ? i : b;
        c = su[i] == nu && sv[i] == fv ? i : c;
    }
    if (a < 0 || b < 0 || c < 0)
        return 0;
    tBxVertex d = MapVertex(src, uv, det, fu2, nv), e = MapVertex(src, uv, det, fu2, fv);
    tBxVertex f = MapVertex(src, uv, det, fu2, fv2), g = MapVertex(src, uv, det, fu, fv2);
    tBxVertex h = MapVertex(src, uv, det, nu, fv2);
    const tBxVertex quads[12] = {src[a], d, src[b], e,  src[b], e, g, f,  src[c], src[b], h, g};
    for (int i = 0; i < 12; i++)
        q[i] = quads[i];
    return 3;
}

/** Round K3: the button page's picture (eSlot) of gamepad input @p input on @p device, or -1. */
int InputSlot(int input, int device)
{
    static const signed char kFace[4] = {kSlotCross, kSlotCircle, kSlotSquare, kSlotTriangle};   // labels A .. Y
    static const signed char kSlot[] = {-1, -1, -1, -1, kSlotSelect, -1, kSlotStart, kSlotLStick, kSlotRStick,
                                        kSlotL1, kSlotR1};   // by ePlatPadInput to RB
    if (input >= kPlatPadSouth && input <= kPlatPadNorth) {
        int label = PlatInputFaceLabel(device, input);
        return label > 0 ? kFace[(label - 1) & 3] : -1;
    }
    if (input == kPlatPadLeftTrigger || input == kPlatPadRightTrigger)
        return input == kPlatPadLeftTrigger ? kSlotL2 : kSlotR2;
    return input >= 0 && input < (int)sizeof kSlot ? kSlot[input] : -1;
}

/** Round K3: input @p input's atlas cell in family @p f (loaded) on @p device, or -1 (no icon of its own). */
int InputCell(int f, int input, int device)
{
    int cell = -1;
    if (f == kGfxPromptKeyboard) {
        cell = input > 0 && input < 512 ? gKeyCell[input] : -1;
    } else if (input >= kPlatPadSouth && input <= kPlatPadNorth) {
        int label = PlatInputFaceLabel(device, input);
        cell = label > 0 ? (label - 1) & 3 : -1;
    } else if (input == kPlatPadLeftTrigger || input == kPlatPadRightTrigger) {
        cell = input == kPlatPadLeftTrigger ? 11 : 12;
    } else if (input >= 0 && input < (int)sizeof kInputCell) {
        cell = kInputCell[input];
    }
    return cell < gAtlas[f].numCells ? cell : -1;
}

/** Round K3: notes another button page in gAnyPage (the last one went), or -1. */
void FindPage()
{
    gAnyPage = -1;
    for (int i = 0; i < kGfxMaxTextures && gAnyPage < 0; i++)
        gAnyPage = gPage[i] ? i : -1;
}

/** One icon of a prompt: its atlas cell, centre and size in page texels. */
struct sPromptItem {
    int cell;
    float x, y, w, h;
};

/** Sets an icon item. */
void SetItem(sPromptItem* it, int cell, float x, float y, float w, float h)
{
    it->cell = cell, it->x = x, it->y = y, it->w = w, it->h = h;
}

/**
 * The fitted box of an icon of aspect @p aspect (w / h, as shown) in a box of @p w x @p h page texels around its
 * centre, on a strip of @p unit position units per texel (StripScales: the fit is in the UI's square units).
 */
void Fit(float aspect, float w, float h, const float unit[2], float* fw, float* fh)
{
    float uw = w * unit[0], uh = h * unit[1];
    if (uw / uh > aspect)
        *fh = h, *fw = uh * aspect / unit[0];
    else
        *fw = w, *fh = uw / aspect / unit[1];
}

} // namespace

int GfxPromptKeyCell(int value, int* blank)
{
    LoadKeyCells();
    int keys[1];
    int cell = value >= 0 && PlatInputKeysFor(value, keys, 1) ? gKeyCell[keys[0] & 511] : -1;
    if (blank)
        *blank = cell < 0;
    return cell >= 0 ? cell : gBlankCell;
}

unsigned char* GfxPromptLoadAtlas(int family, int* width, int* height)
{
    char name[64];
    if (family <= kGfxPromptPS2 || family >= kGfxPromptFamilies)
        return 0;
    snprintf(name, sizeof name, "prompts_%s.png", kFamilyName[family]);
    return LoadPng(name, width, height);
}

void GfxPromptNoteTexture(int id, const void* shape)
{
    if (id < 0 || id >= kGfxMaxTextures)
        return;
    gPage[id] = shape && !strcmp(ShapeName((const unsigned char*)shape), "helpbutton_ps2");
    if (gPage[id])
        gAnyPage = id;
    else if (id == gAnyPage)
        FindPage();
}

void GfxPromptForgetTexture(int id)
{
    if (id < 0 || id >= kGfxMaxTextures)
        return;
    gPage[id] = 0;
    if (id == gAnyPage)
        FindPage();
}

int GfxPromptIsPage(int id)
{
    return id >= 0 && id < kGfxMaxTextures && gPage[id];
}

int GfxPromptHasInput(int family, int device, int input)
{
    if (!gMan || gAnyPage < 0 || family < kGfxPromptPS2 || family >= kGfxPromptFamilies)
        return 0;
    if (family == kGfxPromptPS2)
        return InputSlot(input, device) >= 0;
    return gMan->promptAtlas(family) && InputCell(family, input, device) >= 0;
}

int GfxPromptDrawInput(int family, int device, int input, const float box[4], float alpha, int layer)
{
    if (!GfxPromptHasInput(family, device, input) || !(box[2] > box[0] && box[3] > box[1]))
        return 0;
    // The strip: a picture of the page (family ps2: the input's; the others: Cross's, which the swap replaces with
    // the forced cell, fitted in its extent), its extent (the rect and half a texel around) on the box.
    int slot = family == kGfxPromptPS2 ? InputSlot(input, device) : kSlotCross;
    const float* r = kSlotRect[slot];
    float tw = r[2] - r[0] + 1.0f, th = r[3] - r[1] + 1.0f, x0 = box[0], y0 = box[1], w = box[2] - x0, h = box[3] - y0;
    if (family == kGfxPromptPS2) {  // the help bar's scale (its face buttons: 18 x 18 units for 20 x 19 texels) at most
        float k = 18.0f / 19.0f, pw = tw * 18.0f / 20.0f, ph = th * k, s = h / (20.0f * k);
        s = pw * s > w ? w / pw : s, s = ph * s > h ? h / ph : s;
        x0 += (w - pw * s) * 0.5f, y0 += (h - ph * s) * 0.5f, w = pw * s, h = ph * s;
    }
    float kx = w / tw, ky = h / th;
    tBxVertex q[4];
    memset(q, 0, sizeof q);
    for (int i = 0; i < 4; i++) {
        q[i].p.x = x0 + kx * ((i & 1) ? tw - 0.5f : 0.5f);
        q[i].p.y = y0 + ky * ((i & 2) ? th - 0.5f : 0.5f);
        q[i].p.w = 1.0f;
        q[i].u = ((i & 1) ? r[2] : r[0]) / 256.0f;
        q[i].v = ((i & 2) ? r[3] : r[1]) / 256.0f;
        q[i].one = 1.0f;
        q[i].r = q[i].g = q[i].b = 128;
        q[i].a = (int)((alpha < 0.0f ? 0.0f : alpha > 1.0f ? 1.0f : alpha) * 128.0f);
    }
    int cell = family == kGfxPromptPS2 ? -1 : InputCell(family, input, device);
    sDrawState*& ds = gMan->m_pCurrentDrawState;     // as cUIIcon::render2D: a copy of the state, blended, the layer
    ds[1] = ds[0];
    ds++;
    ds->m_textureState.m_texid[0] = gAnyPage;
    ds->m_bitGroups[0] |= 0xC;
    ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x3E0u) | (((unsigned)(layer + 9) << 5) & 0x3E0u);
    gForced.on = 1, gForced.family = family, gForced.device = device, gForced.cell = cell;
    gMan->RenderTriStrip(4, q, 0);
    gForced.on = 0;
    ds--;
    return 1;
}

/**
 * Family @p f's atlas: on first use, prompts_<family>.png (and for the keyboard prompts_keyboard.txt) from beside the
 * executable, made into kLevels textures (cells of 128, 64, 32 pixels: each draw samples the smallest one at least
 * its size, so a 40-pixel icon at 720p is not a 128-pixel cell minified 3 times). Alpha goes to the PS2's 0x80 = 1.0
 * (gfxdraw.h). @return 1 when it is there
 */
int cPCGraphicsMan::promptAtlas(int f)
{
    sAtlas& a = gAtlas[f];
    if (a.tried)
        return a.tex[0] >= 0;
    a.tried = 1;
    a.tex[0] = a.tex[1] = a.tex[2] = -1;
    char name[64];
    snprintf(name, sizeof name, "prompts_%s.png", kFamilyName[f]);
    int w = 0, h = 0;
    unsigned char* rgba = LoadPng(name, &w, &h);
    int cols = f == kGfxPromptKeyboard ? kKeyCols : kPadCols;
    if (!rgba || w % cols || w / cols < 32) {
        delete[] rgba;
        return 0;
    }
    if (f == kGfxPromptKeyboard)
        LoadKeyCells();
    a.width = w, a.height = h, a.cell = w / cols;
    a.numCells = cols * (h / a.cell);
    a.numCells = a.numCells > kMaxCells ? kMaxCells : a.numCells;
    for (int c = 0; c < a.numCells; c++) {
        int cx = (c % cols) * a.cell, cy = (c / cols) * a.cell, x0 = a.cell, y0 = a.cell, x1 = -1, y1 = -1;
        for (int y = 0; y < a.cell; y++)
            for (int x = 0; x < a.cell; x++)
                if (Alpha(rgba, w, cx + x, cy + y) > 8) {
                    x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1;
                    y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
                }
        float* b = a.box[c];
        if (x1 < 0)
            b[0] = b[1] = 0.0f, b[2] = b[3] = (float)a.cell;
        else
            b[0] = (float)x0, b[1] = (float)y0, b[2] = (float)(x1 + 1), b[3] = (float)(y1 + 1);
        b[0] += cx, b[1] += cy, b[2] += cx, b[3] += cy;
    }
    unsigned char* level = rgba;
    for (int l = 0; l < kLevels && level; l++) {
        int lw = w >> l, lh = h >> l;
        for (size_t i = 0; i < (size_t)lw * lh; i++)
            level[i * 4 + 3] = (unsigned char)((level[i * 4 + 3] * 128 + 127) / 255);
        a.tex[l] = promptTexture(name, lw, lh, level);
        for (size_t i = 0; i < (size_t)lw * lh; i++)          // back to 0..255 for the next halving
            level[i * 4 + 3] = (unsigned char)(level[i * 4 + 3] >= 128 ? 255 : level[i * 4 + 3] * 255 / 128);
        unsigned char* next = l + 1 < kLevels ? Half(level, lw, lh) : 0;
        delete[] level;
        level = next;
    }
    delete[] level;
    HostLog("gfx", "prompts: %s %dx%d, %d cells (textures %d %d %d)", name, w, h, a.numCells, a.tex[0], a.tex[1],
            a.tex[2]);
    return a.tex[0] >= 0;
}

/** A host-owned texture (an id from the game's non-bind range, kept for the run). @return the id */
int cPCGraphicsMan::promptTexture(const char* name, int w, int h, const unsigned char* rgba)
{
    int id = newTextureId(-1, true);
    setTexture(id, 0, name, (unsigned int)w, (unsigned int)h, 0, GM_TEXEL_ARGB8888, 0, 0);
    mTexFunc[id] = kGfxTfxModulate;
    mTexLodK[id] = 0.0f;
    mBackend->CreateTexture(id, w, h, rgba, 1, 0.0f);
    return id;
}

/**
 * RenderTriStrip's prompt swap: a 4-vertex strip on a button page whose UVs are one of the button elements is drawn
 * as the family's icon(s) instead. The icon keeps the element's box (its picture's extent): fitted to the icon's own
 * shape in the UI's square units, centred, through the strip's own UV -> position map (so rotation, flips, scale and
 * the vertex colour carry over), half a GS pixel on (StripScales). Family ps2 outside classic draws the game's
 * picture whole (PictureRest); in classic the strip is left to the caller, as on the PS2. The DualShock
 * picture: family ps4 / ps5 keep it and add their Share / Options and shoulder icons; the others draw only their icons
 * at its buttons' places, so Controller Settings' lines point at them. @return 1 when the strip was drawn here
 */
int cPCGraphicsMan::promptStrip(const tBxVertex* src, int numVerts)
{
    sDrawState* ds = m_pCurrentDrawState;
    int page = ds->m_textureState.m_texid[0];
    gMan = this;
    if (numVerts != 4 || !GfxPromptIsPage(page))
        return 0;
    int slot = MatchSlot(src);
    if (slot < 0)
        return 0;
    int device = kPlatDeviceNone;
    int f = gForced.on ? (device = gForced.device, gForced.family) : PcPromptFamily(-1, &device);
    int whole = f == kGfxPromptPS2 && PcPromptWholePictures();     // the game's picture, its last texels too
    if (!whole && (f <= kGfxPromptPS2 || f >= kGfxPromptFamilies || !promptAtlas(f)))
        return 0;

    // The strip's affine map: page texels (u, v) -> position, from its first three vertices.
    float uv[3][2];
    for (int i = 0; i < 3; i++) {
        float q = src[i].one != 0.0f ? 1.0f / src[i].one : 1.0f;
        uv[i][0] = src[i].u * q * 256.0f, uv[i][1] = src[i].v * q * 256.0f;
    }
    float det = (uv[1][0] - uv[0][0]) * (uv[2][1] - uv[0][1]) - (uv[2][0] - uv[0][0]) * (uv[1][1] - uv[0][1]);
    if (__builtin_fabsf(det) < 1e-6f)
        return 0;
    t4Matrix sw = screenWorld();
    float unit[2], half[2];
    StripScales(src, uv, det, sw, kSlotRect[slot][0], kSlotRect[slot][1], unit, half);
    if (!(unit[0] > 0.0f && unit[1] > 0.0f))
        return 0;
    tBxVertex q[12];
    if (whole) {
        addStrip(src, 4);
        for (int i = 0, nq = PictureRest(src, uv, det, half, q); i < nq; i++)
            addStrip(q + 4 * i, 4);
        return 1;
    }

    sPromptItem items[kMaxQuads];          // the icons: cell, centre and size in page texels
    int n = 0, keepPicture = 0;
    sAtlas& at = gAtlas[f];
    int first = slot, last = slot;
    if (slot == kSlotPad) {
        keepPicture = f == kGfxPromptPS4 || f == kGfxPromptPS5;
        first = 0, last = kSlotRStick;
    }
    for (int s = first; s <= last && n <= kMaxQuads - 4; s++) {
        if (keepPicture && s != kSlotSelect && s != kSlotStart && (s < kSlotR1 || s > kSlotL2))
            continue;
        float cx, cy, bw, bh;
        if (slot == kSlotPad) {
            float k = keepPicture || (s >= kSlotR1 && s <= kSlotL2) ? 1.0f : 1.25f;   // the shoulders: stacked
            cx = kPadSpot[s][0], cy = kPadSpot[s][1], bw = bh = kPadSpot[s][2] * k;
        } else {            // the picture's extent: the rect ends on its first and last texels' centres
            cx = (kSlotRect[s][0] + kSlotRect[s][2]) * 0.5f, cy = (kSlotRect[s][1] + kSlotRect[s][3]) * 0.5f;
            bw = kSlotRect[s][2] - kSlotRect[s][0] + 1.0f, bh = kSlotRect[s][3] - kSlotRect[s][1] + 1.0f;
        }
        if (f == kGfxPromptKeyboard && !gForced.on) {
            int value = kSlotIcon[s].value, keys[4], cells[4], m = 0;
            if (value >= 0) {
                m = 1;
                cells[0] = PlatInputKeysFor(value, keys, 1) ? gKeyCell[keys[0] & 511] : -1;
            } else {
                const int* comp = kComposite[s == kSlotDpad ? 0 : s == kSlotLStick ? 1 : 2];
                for (m = 0; m < 4; m++)
                    cells[m] = PlatInputKeysFor(comp[m], keys, 1) ? gKeyCell[keys[0] & 511] : -1;
            }
            for (int i = 0; i < m; i++)
                if (cells[i] < 0 || cells[i] >= at.numCells)
                    cells[i] = gBlankCell >= 0 && gBlankCell < at.numCells ? gBlankCell : 0;
            if (m == 1) {
                const float* box = CellBox(f, cells[0]);
                float fw, fh;
                Fit((box[2] - box[0]) / (box[3] - box[1]), bw, bh, unit, &fw, &fh);
                SetItem(&items[n++], cells[0], cx, cy, fw, fh);
            } else {                // three keys wide, two high: up on top; left, down, right below
                float kw, kh, k = slot == kSlotPad && s != kSlotDpad ? 1.4f : 1.0f;   // the sticks' spots are small
                Fit(1.5f, bw * k, bh * k, unit, &kw, &kh);
                kw /= 3.0f, kh /= 2.0f;
                static const float kAt[4][2] = {{0.0f, -0.5f}, {-1.0f, 0.5f}, {0.0f, 0.5f}, {1.0f, 0.5f}};
                for (int i = 0; i < 4; i++)
                    SetItem(&items[n++], cells[i], cx + kAt[i][0] * kw, cy + kAt[i][1] * kh, kw * 0.94f, kh * 0.94f);
            }
            continue;
        }
        int cell = gForced.on ? gForced.cell : PadCell(s, device);
        const float* box = CellBox(f, cell);
        float fw, fh;
        Fit((box[2] - box[0]) / (box[3] - box[1]), bw, bh, unit, &fw, &fh);
        SetItem(&items[n++], cell, cx, cy, fw, fh);
    }

    // The level: the smallest whose icons are at least the drawn size (window pixels).
    int level = 0, ww = 0, wh = 0;
    PlatWindowPixelSize(&ww, &wh);
    if (wh > 0 && n > 0) {
        t4Matrix m = screenWorld();
        float py[2];
        for (int i = 0; i < 2; i++) {
            float pos[4];
            MapUv(src, uv, det, items[0].x, items[0].y + (i ? 0.5f : -0.5f) * items[0].h, pos);
            float y = m.row[0].y * pos[0] + m.row[1].y * pos[1] + m.row[2].y * pos[2] + m.row[3].y * pos[3];
            float w = m.row[0].w * pos[0] + m.row[1].w * pos[1] + m.row[2].w * pos[2] + m.row[3].w * pos[3];
            py[i] = w != 0.0f ? y / w : y;
        }
        float drawn = __builtin_fabsf(py[1] - py[0]) * (float)wh / (float)kGfxScreenHeight;
        const float* box = CellBox(f, items[0].cell);
        float iconPx = box[3] - box[1];
        while (level + 1 < kLevels && at.tex[level + 1] >= 0 && iconPx / (float)(2 << level) >= drawn)
            level++;
    }
    int tex = at.tex[level] >= 0 ? at.tex[level] : at.tex[0];

    if (keepPicture) {
        addStrip(src, 4);
        for (int i = 0, nq = PictureRest(src, uv, det, half, q); i < nq; i++)
            addStrip(q + 4 * i, 4);
    }
    for (int i = 0; i < n; i++) {
        const sPromptItem& it = items[i];
        const float* box = CellBox(f, it.cell);
        for (int k = 0; k < 4; k++) {          // the icon's region of the map moved by half: all of it shows
            float du = (k & 1) ? 0.5f : -0.5f, dv = (k & 2) ? 0.5f : -0.5f, pos[4];
            MapUv(src, uv, det, it.x + du * it.w + half[0], it.y + dv * it.h + half[1], pos);
            q[k] = src[0];
            q[k].p.x = pos[0], q[k].p.y = pos[1], q[k].p.z = pos[2], q[k].p.w = pos[3];
            q[k].u = (((k & 1) ? box[2] : box[0]) + half[0] * (box[2] - box[0]) / it.w) / (float)at.width;
            q[k].v = (((k & 2) ? box[3] : box[1]) + half[1] * (box[3] - box[1]) / it.h) / (float)at.height;
            q[k].one = 1.0f;
        }
        ds->m_textureState.m_texid[0] = tex;
        addStrip(q, 4);
    }
    ds->m_textureState.m_texid[0] = page;
    return 1;
}
