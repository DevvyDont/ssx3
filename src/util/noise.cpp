#include "common.h"
#include "render/font.h"
#include "ui/uiinput.h"
#include "render/ps2graphicsman.h"
#include "util/menu.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "camera/camera.h"
#include "fe/ovstate.h"
#include "util/objectinterface.h"
#include "wscript/wscriptman.h"

//100%
INCLUDE_ASM("util/noise", noiseValue);
#ifdef SKIP_ASM
/**
 * Returns a smooth 1D noise value: @p phase * 160 split into an index and a fraction, interpolated linearly between entries
 * index % 160 and index % 160 + 1 of the float table kClintsNoiseFunction.
 *
 * Negative inputs give a negative index (truncation and % keep the sign), so they read before the table.
 *
 * @param phase  noise coordinate (one period is 1.0)
 * @return the interpolated table value
 */
extern "C" float noiseValue(float phase)
{
    phase = phase * 160.0f;
    int i = (int)phase;
    phase = phase - (float)i;
    i = i % 160;
    return kClintsNoiseFunction[i] * (1.0f - phase) + kClintsNoiseFunction[i + 1] * phase;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/noise", perlinNoise);
#ifdef SKIP_ASM
/**
 * Returns fractal noise: the sum of @p n octaves of noiseValue, octave k sampled at @p x * 2^k with weight 0.5^k.
 *
 * Likely bug: the last octave's value is added once more after the loop, so the result is sum + last octave (and 0 for
 * @p n = 0). The board wake and seg_1F1548's pulse use 3 octaves.
 *
 * @param n  number of octaves
 * @param x  noise coordinate
 * @return the summed noise
 */
extern "C" float perlinNoise(int n, float x)
{
    float sum = 0.0f;
    float amp = 1.0f;
    float octave = 0.0f;
    float freq = 1.0f;
    int i;
    for (i = 0; i < n; i++) {
        float scaledX = x * freq;
        freq = freq * 2.0f;
        octave = noiseValue(scaledX) * amp;
        amp = amp * 0.5f;
        sum = sum + octave;
    }
    return sum + octave;
}
#endif
