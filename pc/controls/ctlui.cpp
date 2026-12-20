// pc/controls/ctlui.cpp: round C6, the Controls page's shared drawing (see ctlui.h; docs/port/CONTROLS.md 6.6).
// Host build only.
#define SKIP_ASM 1
#define HOST 1
#include "ctlui.h"

#include "../../host/plat/input.h"
#include "../ui/ui.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ui/uithing.h"
#pragma clang diagnostic pop

float PcCtlX(float x)
{
    return (PcUiWidth() - 1440.0f) * 0.5f + x * 2.25f;
}

float PcCtlY(float y)
{
    return y * 2.25f;
}

unsigned int PcCtlColour(const tARGB& c, float alpha)
{
    float a = c.A * alpha;
    const float ch[4] = {c.R, c.G, c.B, a};
    unsigned int out = 0;
    for (int k = 0; k < 4; k++) {
        float v = ch[k] < 0.0f ? 0.0f : ch[k] > 1.0f ? 1.0f : ch[k];
        out |= (unsigned int)(v * 255.0f + 0.5f) << (8 * k);
    }
    return out;
}

int PcCtlBadgeOf(int device)
{
    switch (device) {
    case kPlatDeviceXbox:
        return kPcCtlBadgeXbox;
    case kPlatDevicePS3:
    case kPlatDevicePS4:
    case kPlatDevicePS5:
        return kPcCtlBadgePS;
    case kPlatDeviceSwitch:
        return kPcCtlBadgeSwitch;
    case kPlatDeviceKeyboard:
        return kPcCtlBadgeKeyboard;
    default:
        return kPcCtlBadgeOther;
    }
}

float PcCtlBadge(float x, float cy, float h, int kind, float alpha)
{
    // the mockup's colours (#2f6f2f, #24467d, #b22a2a, #3b3f46, #555555) and letters
    static const struct {
        unsigned int fill;
        const char* letters;
    } kLook[] = {{0xFF2F6F2Fu, "XB"}, {0xFF7D4624u, "PS"}, {0xFF2A2AB2u, "NS"}, {0xFF463F3Bu, ""}, {0xFF555555u, "?"}};
    const unsigned int edge = PcUiAlpha(0xFF000000u, alpha), fill = PcUiAlpha(kLook[kind].fill, alpha);
    const unsigned int ink = PcUiAlpha(0xFFFFFFFFu, alpha), keys = PcUiAlpha(0xFFDDDDDDu, alpha);
    const float w = h * 1.34f;
    if (kind == kPcCtlBadgeKeyboard) {  // a keyboard: two rows of keys and the space bar
        const PcUiRect body = {x, cy - 0.34f * h, w, 0.68f * h};
        PcUiBox(body, fill, fill, false, 0.1f * h, edge, 0.04f * h);
        const float k = 0.13f * h, step = (w - 0.2f * h) / 6.0f;
        for (int r = 0; r < 2; r++)
            for (int c = 0; c < 6; c++) {
                const PcUiRect key = {x + 0.1f * h + c * step + (step - k) * 0.5f, cy - 0.22f * h + r * 0.19f * h, k, k};
                PcUiBox(key, keys, keys, false, 0.0f, 0, 0.0f);
            }
        const PcUiRect space = {x + 0.33f * w, cy + 0.17f * h, 0.34f * w, 0.09f * h};
        PcUiBox(space, keys, keys, false, 0.0f, 0, 0.0f);
        return w;
    }
    // a gamepad: the body and its two grips
    PcUiCircle(x + 0.24f * w, cy + 0.16f * h, 0.26f * h, edge, 0, 0.0f);
    PcUiCircle(x + 0.76f * w, cy + 0.16f * h, 0.26f * h, edge, 0, 0.0f);
    PcUiCircle(x + 0.24f * w, cy + 0.16f * h, 0.22f * h, fill, 0, 0.0f);
    PcUiCircle(x + 0.76f * w, cy + 0.16f * h, 0.22f * h, fill, 0, 0.0f);
    const PcUiRect body = {x, cy - 0.32f * h, w, 0.5f * h};
    PcUiBox(body, fill, fill, false, 0.22f * h, edge, 0.04f * h);
    PcUiText(x + 0.5f * w, cy - 0.31f * h, 0.42f * h, ink, kLook[kind].letters, kPcUiAlignCentre | kPcUiBold);
    return w;
}

float PcCtlChip(float right, float cy, float h, const char* text, int look, float alpha)
{
    // lime (#b8f03c, dark ink), amber (#ffc23d, dark ink), grey (#5a6f83), dark (#2b2f36): the mockup's chips
    static const unsigned int kFill[4] = {0xFF3CF0B8u, 0xFF3DC2FFu, 0xFF836F5Au, 0xFF362F2Bu};
    static const unsigned int kInk[4] = {0xFF10151Du, 0xFF10151Du, 0xFFF5EEE8u, 0xFFD6CEC9u};
    const float size = 0.7f * h, w = PcUiTextWidth(size, text) + 0.8f * h;
    const PcUiRect r = {right - w, cy - 0.5f * h, w, h};
    PcUiBox(r, PcUiAlpha(kFill[look], alpha), PcUiAlpha(kFill[look], alpha), false, 0.5f * h, 0, 0.0f);
    PcUiText(right - 0.5f * w, cy - 0.5f * size - 0.04f * h, size, PcUiAlpha(kInk[look], alpha), text,
             kPcUiAlignCentre | kPcUiBold);
    return w;
}

void PcCtlOutline(float x, float y, float w, unsigned int fill, unsigned int line, float alpha)
{
    // the mockup's outline: a body with two grips below its ends (shapes only)
    const float s = w / 300.0f;
    const unsigned int f = PcUiAlpha(fill, alpha), l = PcUiAlpha(line, alpha);
    PcUiCircle(x + 52.0f * s, y + 128.0f * s, 52.0f * s, l, 0, 0.0f);
    PcUiCircle(x + 248.0f * s, y + 128.0f * s, 52.0f * s, l, 0, 0.0f);
    PcUiCircle(x + 52.0f * s, y + 128.0f * s, 48.0f * s, f, 0, 0.0f);
    PcUiCircle(x + 248.0f * s, y + 128.0f * s, 48.0f * s, f, 0, 0.0f);
    const PcUiRect body = {x, y + 20.0f * s, w, 116.0f * s};
    PcUiBox(body, f, f, false, 50.0f * s, l, 4.0f * s);
    const PcUiRect bridge = {x + 40.0f * s, y + 96.0f * s, 220.0f * s, 36.0f * s};   // (hides the grips' tops)
    PcUiBox(bridge, f, f, false, 0.0f, 0, 0.0f);
}
