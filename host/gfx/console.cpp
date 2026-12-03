// Host graphics: gfx/console, the developer console's drawing (see console.h; notes/port/CONSOLE.md). Never compiled
// by the PS2 build.
#include "console.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../plat/console.h"
#include "../plat/hostlog.h"

namespace {

// font8x8_basic by Daniel Hepper (github.com/dhepper/font8x8), public domain: U+0020..U+007E, one byte per row from
// the top, bit 0 the leftmost pixel.
const unsigned char kFont[95][8] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // U+0020 space
    {0x18, 0x3C, 0x3C, 0x18, 0x18, 0x00, 0x18, 0x00}, // U+0021 !
    {0x36, 0x36, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // U+0022 "
    {0x36, 0x36, 0x7F, 0x36, 0x7F, 0x36, 0x36, 0x00}, // U+0023 #
    {0x0C, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x0C, 0x00}, // U+0024 $
    {0x00, 0x63, 0x33, 0x18, 0x0C, 0x66, 0x63, 0x00}, // U+0025 %
    {0x1C, 0x36, 0x1C, 0x6E, 0x3B, 0x33, 0x6E, 0x00}, // U+0026 &
    {0x06, 0x06, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00}, // U+0027 '
    {0x18, 0x0C, 0x06, 0x06, 0x06, 0x0C, 0x18, 0x00}, // U+0028 (
    {0x06, 0x0C, 0x18, 0x18, 0x18, 0x0C, 0x06, 0x00}, // U+0029 )
    {0x00, 0x66, 0x3C, 0xFF, 0x3C, 0x66, 0x00, 0x00}, // U+002A *
    {0x00, 0x0C, 0x0C, 0x3F, 0x0C, 0x0C, 0x00, 0x00}, // U+002B +
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x06}, // U+002C ,
    {0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00}, // U+002D -
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x00}, // U+002E .
    {0x60, 0x30, 0x18, 0x0C, 0x06, 0x03, 0x01, 0x00}, // U+002F /
    {0x3E, 0x63, 0x73, 0x7B, 0x6F, 0x67, 0x3E, 0x00}, // U+0030 0
    {0x0C, 0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x3F, 0x00}, // U+0031 1
    {0x1E, 0x33, 0x30, 0x1C, 0x06, 0x33, 0x3F, 0x00}, // U+0032 2
    {0x1E, 0x33, 0x30, 0x1C, 0x30, 0x33, 0x1E, 0x00}, // U+0033 3
    {0x38, 0x3C, 0x36, 0x33, 0x7F, 0x30, 0x78, 0x00}, // U+0034 4
    {0x3F, 0x03, 0x1F, 0x30, 0x30, 0x33, 0x1E, 0x00}, // U+0035 5
    {0x1C, 0x06, 0x03, 0x1F, 0x33, 0x33, 0x1E, 0x00}, // U+0036 6
    {0x3F, 0x33, 0x30, 0x18, 0x0C, 0x0C, 0x0C, 0x00}, // U+0037 7
    {0x1E, 0x33, 0x33, 0x1E, 0x33, 0x33, 0x1E, 0x00}, // U+0038 8
    {0x1E, 0x33, 0x33, 0x3E, 0x30, 0x18, 0x0E, 0x00}, // U+0039 9
    {0x00, 0x0C, 0x0C, 0x00, 0x00, 0x0C, 0x0C, 0x00}, // U+003A :
    {0x00, 0x0C, 0x0C, 0x00, 0x00, 0x0C, 0x0C, 0x06}, // U+003B ;
    {0x18, 0x0C, 0x06, 0x03, 0x06, 0x0C, 0x18, 0x00}, // U+003C <
    {0x00, 0x00, 0x3F, 0x00, 0x00, 0x3F, 0x00, 0x00}, // U+003D =
    {0x06, 0x0C, 0x18, 0x30, 0x18, 0x0C, 0x06, 0x00}, // U+003E >
    {0x1E, 0x33, 0x30, 0x18, 0x0C, 0x00, 0x0C, 0x00}, // U+003F ?
    {0x3E, 0x63, 0x7B, 0x7B, 0x7B, 0x03, 0x1E, 0x00}, // U+0040 @
    {0x0C, 0x1E, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x00}, // U+0041 A
    {0x3F, 0x66, 0x66, 0x3E, 0x66, 0x66, 0x3F, 0x00}, // U+0042 B
    {0x3C, 0x66, 0x03, 0x03, 0x03, 0x66, 0x3C, 0x00}, // U+0043 C
    {0x1F, 0x36, 0x66, 0x66, 0x66, 0x36, 0x1F, 0x00}, // U+0044 D
    {0x7F, 0x46, 0x16, 0x1E, 0x16, 0x46, 0x7F, 0x00}, // U+0045 E
    {0x7F, 0x46, 0x16, 0x1E, 0x16, 0x06, 0x0F, 0x00}, // U+0046 F
    {0x3C, 0x66, 0x03, 0x03, 0x73, 0x66, 0x7C, 0x00}, // U+0047 G
    {0x33, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x33, 0x00}, // U+0048 H
    {0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // U+0049 I
    {0x78, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E, 0x00}, // U+004A J
    {0x67, 0x66, 0x36, 0x1E, 0x36, 0x66, 0x67, 0x00}, // U+004B K
    {0x0F, 0x06, 0x06, 0x06, 0x46, 0x66, 0x7F, 0x00}, // U+004C L
    {0x63, 0x77, 0x7F, 0x7F, 0x6B, 0x63, 0x63, 0x00}, // U+004D M
    {0x63, 0x67, 0x6F, 0x7B, 0x73, 0x63, 0x63, 0x00}, // U+004E N
    {0x1C, 0x36, 0x63, 0x63, 0x63, 0x36, 0x1C, 0x00}, // U+004F O
    {0x3F, 0x66, 0x66, 0x3E, 0x06, 0x06, 0x0F, 0x00}, // U+0050 P
    {0x1E, 0x33, 0x33, 0x33, 0x3B, 0x1E, 0x38, 0x00}, // U+0051 Q
    {0x3F, 0x66, 0x66, 0x3E, 0x36, 0x66, 0x67, 0x00}, // U+0052 R
    {0x1E, 0x33, 0x07, 0x0E, 0x38, 0x33, 0x1E, 0x00}, // U+0053 S
    {0x3F, 0x2D, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // U+0054 T
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x3F, 0x00}, // U+0055 U
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00}, // U+0056 V
    {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00}, // U+0057 W
    {0x63, 0x63, 0x36, 0x1C, 0x1C, 0x36, 0x63, 0x00}, // U+0058 X
    {0x33, 0x33, 0x33, 0x1E, 0x0C, 0x0C, 0x1E, 0x00}, // U+0059 Y
    {0x7F, 0x63, 0x31, 0x18, 0x4C, 0x66, 0x7F, 0x00}, // U+005A Z
    {0x1E, 0x06, 0x06, 0x06, 0x06, 0x06, 0x1E, 0x00}, // U+005B [
    {0x03, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x40, 0x00}, // U+005C backslash
    {0x1E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x1E, 0x00}, // U+005D ]
    {0x08, 0x1C, 0x36, 0x63, 0x00, 0x00, 0x00, 0x00}, // U+005E ^
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF}, // U+005F _
    {0x0C, 0x0C, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00}, // U+0060 `
    {0x00, 0x00, 0x1E, 0x30, 0x3E, 0x33, 0x6E, 0x00}, // U+0061 a
    {0x07, 0x06, 0x06, 0x3E, 0x66, 0x66, 0x3B, 0x00}, // U+0062 b
    {0x00, 0x00, 0x1E, 0x33, 0x03, 0x33, 0x1E, 0x00}, // U+0063 c
    {0x38, 0x30, 0x30, 0x3E, 0x33, 0x33, 0x6E, 0x00}, // U+0064 d
    {0x00, 0x00, 0x1E, 0x33, 0x3F, 0x03, 0x1E, 0x00}, // U+0065 e
    {0x1C, 0x36, 0x06, 0x0F, 0x06, 0x06, 0x0F, 0x00}, // U+0066 f
    {0x00, 0x00, 0x6E, 0x33, 0x33, 0x3E, 0x30, 0x1F}, // U+0067 g
    {0x07, 0x06, 0x36, 0x6E, 0x66, 0x66, 0x67, 0x00}, // U+0068 h
    {0x0C, 0x00, 0x0E, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // U+0069 i
    {0x30, 0x00, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E}, // U+006A j
    {0x07, 0x06, 0x66, 0x36, 0x1E, 0x36, 0x67, 0x00}, // U+006B k
    {0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // U+006C l
    {0x00, 0x00, 0x33, 0x7F, 0x7F, 0x6B, 0x63, 0x00}, // U+006D m
    {0x00, 0x00, 0x1F, 0x33, 0x33, 0x33, 0x33, 0x00}, // U+006E n
    {0x00, 0x00, 0x1E, 0x33, 0x33, 0x33, 0x1E, 0x00}, // U+006F o
    {0x00, 0x00, 0x3B, 0x66, 0x66, 0x3E, 0x06, 0x0F}, // U+0070 p
    {0x00, 0x00, 0x6E, 0x33, 0x33, 0x3E, 0x30, 0x78}, // U+0071 q
    {0x00, 0x00, 0x3B, 0x6E, 0x66, 0x06, 0x0F, 0x00}, // U+0072 r
    {0x00, 0x00, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x00}, // U+0073 s
    {0x08, 0x0C, 0x3E, 0x0C, 0x0C, 0x2C, 0x18, 0x00}, // U+0074 t
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x33, 0x6E, 0x00}, // U+0075 u
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00}, // U+0076 v
    {0x00, 0x00, 0x63, 0x6B, 0x7F, 0x7F, 0x36, 0x00}, // U+0077 w
    {0x00, 0x00, 0x63, 0x36, 0x1C, 0x36, 0x63, 0x00}, // U+0078 x
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x3E, 0x30, 0x1F}, // U+0079 y
    {0x00, 0x00, 0x3F, 0x19, 0x0C, 0x26, 0x3F, 0x00}, // U+007A z
    {0x38, 0x0C, 0x0C, 0x07, 0x0C, 0x0C, 0x38, 0x00}, // U+007B {
    {0x18, 0x18, 0x18, 0x00, 0x18, 0x18, 0x18, 0x00}, // U+007C |
    {0x07, 0x0C, 0x0C, 0x38, 0x0C, 0x0C, 0x07, 0x00}, // U+007D }
    {0x6E, 0x3B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // U+007E ~
};

enum { kGlyph = 8 };

/** The panel's geometry for a target of a given size. */
struct sLayout {
    int scale;              ///< font pixels per screen pixel (whole)
    int cellW, cellH;       ///< a character cell
    int margin;
    int panelH;             ///< the panel's height (the top 40%)
    int border;             ///< the line under it
    int cols, rows;         ///< text columns; scrollback rows above the prompt
    int promptY;            ///< the prompt line's top
};

/** The panel's geometry on a @p width x @p height target. */
sLayout Layout(int width, int height)
{
    sLayout l;
    l.scale = (height + 270) / 540;     // 448 / 720: 1, 1080: 2, 1440: 3, 2160: 4
    if (l.scale < 1)
        l.scale = 1;
    l.cellW = kGlyph * l.scale;
    l.cellH = (kGlyph + 2) * l.scale;
    l.margin = 4 * l.scale;
    l.panelH = height * 2 / 5;
    l.border = 2 * l.scale;
    l.cols = (width - 2 * l.margin) / l.cellW;
    l.promptY = l.panelH - l.border - l.margin - l.cellH;
    l.rows = (l.promptY - l.margin) / l.cellH;
    if (l.rows < 0)
        l.rows = 0;
    if (l.cols > kPlatConsoleCols - 1)
        l.cols = kPlatConsoleCols - 1;
    return l;
}

/** An RGBA8 target: @c write stores colour and alpha (a texture the GPU blends), else blends over the picture. */
struct sTarget {
    unsigned char* px;
    int width, height, pitch;
    int write;
};

struct sColour {
    unsigned char r, g, b, a;
};

const sColour kBackground = {10, 12, 20, 205};
const sColour kBorder = {240, 150, 30, 255};
const sColour kText = {200, 205, 215, 255};
const sColour kCommand = {255, 225, 120, 255};
const sColour kPrompt = {255, 255, 255, 255};
const sColour kDim = {130, 135, 150, 255};

/** Fills [x0, x1) x [y0, y1) (clipped) with @p c. */
void Fill(const sTarget& t, int x0, int y0, int x1, int y1, sColour c)
{
    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 > t.width)
        x1 = t.width;
    if (y1 > t.height)
        y1 = t.height;
    for (int y = y0; y < y1; y++) {
        unsigned char* p = t.px + (size_t)y * t.pitch + (size_t)x0 * 4;
        for (int x = x0; x < x1; x++, p += 4) {
            if (t.write) {
                p[0] = c.r, p[1] = c.g, p[2] = c.b, p[3] = c.a;
            } else {
                p[0] = (unsigned char)((p[0] * (255 - c.a) + c.r * c.a + 127) / 255);
                p[1] = (unsigned char)((p[1] * (255 - c.a) + c.g * c.a + 127) / 255);
                p[2] = (unsigned char)((p[2] * (255 - c.a) + c.b * c.a + 127) / 255);
            }
        }
    }
}

/** Draws @p text from (@p x, @p y), at most @p maxCols characters. */
void Text(const sTarget& t, const sLayout& l, int x, int y, const char* text, int maxCols, sColour c)
{
    for (int i = 0; text[i] && i < maxCols; i++, x += l.cellW) {
        unsigned char ch = (unsigned char)text[i];
        if (ch <= 0x20 || ch > 0x7E)
            continue;
        const unsigned char* g = kFont[ch - 0x20];
        for (int row = 0; row < kGlyph; row++)
            for (int col = 0; col < kGlyph; col++)
                if (g[row] >> col & 1)
                    Fill(t, x + col * l.scale, y + row * l.scale, x + (col + 1) * l.scale, y + (row + 1) * l.scale,
                         c);
    }
}

/** The whole console into @p t (its top @c panelH rows). @p cursorOn: the cursor's blink phase. */
void Raster(const sTarget& t, const sLayout& l, const sPlatConsoleView& v, int cursorOn)
{
    Fill(t, 0, 0, t.width, l.panelH - l.border, kBackground);
    Fill(t, 0, l.panelH - l.border, t.width, l.panelH, kBorder);
    int y = l.promptY - v.numLines * l.cellH;
    for (int i = 0; i < v.numLines; i++, y += l.cellH) {
        const char* line = v.lines[i];
        Text(t, l, l.margin, y, line, l.cols, line[0] == ']' && line[1] == ' ' ? kCommand : kText);
    }
    Text(t, l, l.margin, l.promptY, "]", 1, kPrompt);
    int inputCols = l.cols - 2;
    int from = v.cursor > inputCols - 1 ? v.cursor - (inputCols - 1) : 0;    // keep the cursor in view
    Text(t, l, l.margin + 2 * l.cellW, l.promptY, v.input + from, inputCols, kPrompt);
    if (cursorOn) {
        int cx = l.margin + (2 + v.cursor - from) * l.cellW;
        Fill(t, cx, l.promptY + (kGlyph - 1) * l.scale, cx + l.cellW, l.promptY + (kGlyph + 1) * l.scale, kPrompt);
    }
    if (v.scrolled > 0) {
        char mark[32];
        int n = snprintf(mark, sizeof mark, "[-%d]", v.scrolled);
        Text(t, l, l.margin + (l.cols - n) * l.cellW, l.promptY, mark, n, kDim);
    }
}

/** The cursor's blink phase: on for 30 draws, off for 30 (about 2 Hz at 60 frames a second). */
int CursorPhase()
{
    static unsigned int draws;
    return (draws++ / 30) % 2 == 0;
}

} // namespace

void GfxConsoleDrawRgba(unsigned char* rgba, int width, int height, int pitch)
{
    static sPlatConsoleView view;
    sLayout l = Layout(width, height);
    if (!PlatConsoleView(&view, l.rows))
        return;
    sTarget t = {rgba, width, height, pitch, 0};
    Raster(t, l, view, CursorPhase());
}

#ifdef _WIN32

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

namespace {

const char kShader[] =
    "Texture2D<float4> gPanel : register(t0);\n"
    "void vs(uint id : SV_VertexID, out float4 pos : SV_Position)\n"
    "{\n"
    "    float2 uv = float2((id << 1) & 2, id & 2);\n"
    "    pos = float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);\n"
    "}\n"
    "float4 ps(float4 pos : SV_Position) : SV_Target\n"
    "{\n"
    "    return gPanel.Load(int3(pos.xy, 0));\n"
    "}\n";

/** The D3D11 resources (made on first use, for one device; the texture follows the panel's size). */
struct sD3D11 {
    ID3D11Device* device;
    ID3D11VertexShader* vs;
    ID3D11PixelShader* ps;
    ID3D11BlendState* blend;
    ID3D11RasterizerState* raster;
    ID3D11Texture2D* texture;
    ID3D11ShaderResourceView* view;
    int texWidth, texHeight;
    unsigned char* pixels;          ///< the panel on the CPU (texWidth x texHeight RGBA8)
    sPlatConsoleView last;          ///< what the texture shows (redrawn only when this changes)
    int lastCursor, valid, failed;
};
sD3D11 g;

/** Releases a COM object and clears the pointer. */
template <class T> void Release(T*& p)
{
    if (p)
        p->Release();
    p = 0;
}

/** Shaders and states for @p device. @return 0 (logged once) when one cannot be made */
int Create(ID3D11Device* device)
{
    typedef HRESULT(WINAPI * tCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR,
                                       UINT, UINT, ID3DBlob**, ID3DBlob**);
    HMODULE dll = LoadLibraryA("d3dcompiler_47.dll");
    tCompile compile = dll ? (tCompile)(void*)GetProcAddress(dll, "D3DCompile") : 0;
    ID3DBlob *vs = 0, *ps = 0, *errors = 0;
    int ok = 0;
    if (compile && SUCCEEDED(compile(kShader, sizeof kShader - 1, "console", 0, 0, "vs", "vs_4_0", 0, 0, &vs, &errors))
        && SUCCEEDED(compile(kShader, sizeof kShader - 1, "console", 0, 0, "ps", "ps_4_0", 0, 0, &ps, &errors))
        && SUCCEEDED(device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), 0, &g.vs))
        && SUCCEEDED(device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), 0, &g.ps))) {
        D3D11_BLEND_DESC bd;
        memset(&bd, 0, sizeof bd);
        bd.RenderTarget[0].BlendEnable = TRUE;
        bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
        bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
        bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
        bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        D3D11_RASTERIZER_DESC rd;
        memset(&rd, 0, sizeof rd);
        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = D3D11_CULL_NONE;
        rd.DepthClipEnable = TRUE;
        ok = SUCCEEDED(device->CreateBlendState(&bd, &g.blend))
             && SUCCEEDED(device->CreateRasterizerState(&rd, &g.raster));
    }
    if (errors)
        HostLog("console", "D3D11: shader: %.300s", (const char*)errors->GetBufferPointer());
    Release(vs);
    Release(ps);
    Release(errors);
    if (!ok)
        HostLog("console", "D3D11: cannot make the console's shaders / states: the console is not drawn");
    return ok;
}

/** The panel texture at @p width x @p height (remade when the size changes). */
int Texture(ID3D11Device* device, int width, int height)
{
    if (g.texture && g.texWidth == width && g.texHeight == height)
        return 1;
    Release(g.view);
    Release(g.texture);
    free(g.pixels);
    g.pixels = 0;
    g.valid = 0;
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = (UINT)width;
    td.Height = (UINT)height;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DYNAMIC;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateTexture2D(&td, 0, &g.texture))
        || FAILED(device->CreateShaderResourceView(g.texture, 0, &g.view))) {
        Release(g.texture);
        return 0;
    }
    g.pixels = (unsigned char*)malloc((size_t)width * height * 4);
    g.texWidth = width;
    g.texHeight = height;
    return g.pixels != 0;
}

/** The pipeline state the console's draw changes, saved and put back (the back end may rely on any of it). */
struct sSavedState {
    ID3D11RenderTargetView* rtv;
    ID3D11DepthStencilView* dsv;
    ID3D11BlendState* blend;
    FLOAT blendFactor[4];
    UINT sampleMask;
    ID3D11DepthStencilState* depth;
    UINT stencilRef;
    ID3D11RasterizerState* raster;
    UINT numViewports, numScissors;
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    D3D11_RECT scissors[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    ID3D11InputLayout* layout;
    D3D11_PRIMITIVE_TOPOLOGY topology;
    ID3D11VertexShader* vs;
    ID3D11PixelShader* ps;
    ID3D11ShaderResourceView* srv;

    /** Reads the state from @p c (each object it returns is referenced). */
    void save(ID3D11DeviceContext* c)
    {
        c->OMGetRenderTargets(1, &rtv, &dsv);
        c->OMGetBlendState(&blend, blendFactor, &sampleMask);
        c->OMGetDepthStencilState(&depth, &stencilRef);
        c->RSGetState(&raster);
        numViewports = numScissors = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
        c->RSGetViewports(&numViewports, viewports);
        c->RSGetScissorRects(&numScissors, scissors);
        c->IAGetInputLayout(&layout);
        c->IAGetPrimitiveTopology(&topology);
        c->VSGetShader(&vs, 0, 0);
        c->PSGetShader(&ps, 0, 0);
        c->PSGetShaderResources(0, 1, &srv);
    }

    /** Puts the saved state back on @p c and drops the references. */
    void restore(ID3D11DeviceContext* c)
    {
        c->OMSetRenderTargets(1, &rtv, dsv);
        c->OMSetBlendState(blend, blendFactor, sampleMask);
        c->OMSetDepthStencilState(depth, stencilRef);
        c->RSSetState(raster);
        c->RSSetViewports(numViewports, viewports);
        c->RSSetScissorRects(numScissors, scissors);
        c->IASetInputLayout(layout);
        c->IASetPrimitiveTopology(topology);
        c->VSSetShader(vs, 0, 0);
        c->PSSetShader(ps, 0, 0);
        c->PSSetShaderResources(0, 1, &srv);
        Release(rtv);
        Release(dsv);
        Release(blend);
        Release(depth);
        Release(raster);
        Release(layout);
        Release(vs);
        Release(ps);
        Release(srv);
    }
};

} // namespace

void GfxConsoleDrawD3D11(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target,
                         int width, int height)
{
    static sPlatConsoleView view;
    if (g.failed || !device || !context || !target || width <= 0 || height <= 0)
        return;
    sLayout l = Layout(width, height);
    if (!PlatConsoleView(&view, l.rows)) {
        g.valid = 0;
        return;
    }
    if (g.device != device) {
        g.device = device;
        if (!Create(device)) {
            g.failed = 1;
            return;
        }
    }
    if (l.panelH <= 0 || !Texture(device, width, l.panelH))
        return;
    int cursor = CursorPhase();
    if (!g.valid || cursor != g.lastCursor || memcmp(&view, &g.last, sizeof view)) {
        sTarget t = {g.pixels, width, l.panelH, width * 4, 1};
        Raster(t, l, view, cursor);
        D3D11_MAPPED_SUBRESOURCE m;
        if (FAILED(context->Map(g.texture, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
            return;
        for (int y = 0; y < l.panelH; y++)
            memcpy((unsigned char*)m.pData + (size_t)y * m.RowPitch, g.pixels + (size_t)y * width * 4,
                   (size_t)width * 4);
        context->Unmap(g.texture, 0);
        memcpy(&g.last, &view, sizeof view);
        g.lastCursor = cursor;
        g.valid = 1;
    }
    sSavedState saved;
    saved.save(context);
    D3D11_VIEWPORT vp = {0.0f, 0.0f, (float)width, (float)l.panelH, 0.0f, 1.0f};
    D3D11_RECT all = {0, 0, width, l.panelH};
    static const FLOAT kNoFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    context->OMSetRenderTargets(1, &target, 0);
    context->OMSetBlendState(g.blend, kNoFactor, 0xFFFFFFFFu);
    context->OMSetDepthStencilState(0, 0);
    context->RSSetState(g.raster);
    context->RSSetViewports(1, &vp);
    context->RSSetScissorRects(1, &all);
    context->IASetInputLayout(0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(g.vs, 0, 0);
    context->PSSetShader(g.ps, 0, 0);
    context->PSSetShaderResources(0, 1, &g.view);
    context->Draw(3, 0);
    saved.restore(context);
}

#endif /* _WIN32 */
