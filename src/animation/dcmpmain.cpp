#include "common.h"
#include "animation/adfdatasource.h"
#include "animation/rideranimbase.h"
#include "bx/memory.h"

//100%
INCLUDE_ASM("animation/dcmpmain", dcmpGetFrame);
#ifdef SKIP_ASM
// Packed animation channel table (built by dcmpInitFrameAccessor, sampled here).
struct sRabChannel {
    int type;      // 0x0
    float v4;      // 0x4
    float v8;      // 0x8
    float vC;      // 0xC (key index for types 6..9)
    float v10;     // 0x10
};

struct sRabChannelSet {
    sRabChannel* channels;   // 0x0
    unsigned char* data4;    // 0x4: type 6 keys, u8, one row per frame
    unsigned char* data8;    // 0x8: type 7 keys, u8, one row per 2 frames
    unsigned char* dataC;    // 0xC: type 8 keys, u16
    unsigned char* data10;   // 0x10: type 9 keys, float
    unsigned char count6;    // 0x14
    unsigned char count7;    // 0x15
    unsigned char count8;    // 0x16
    unsigned char count9;    // 0x17
};

/**
 * Decodes @p count compressed animation channels, starting at channel @p first, at frame index @p frameIndex into @p out.
 *
 * Each 0x14-byte channel has a type (eChanType) and four constants (v4, v8, vC, v10): eCT_Zero gives 0, eCT_Constant
 * the constant v4, eCT_Linear to eCT_Cubic a polynomial in @p frameIndex of degree 1-3, eCT_TwoLine a line t * v4 + v8
 * that continues with slope vC after t = v10. The quantized types and eCT_Raw read a key from per-frame tables (vC is
 * the key's column): eCT_QuantizeByte u8 per frame, eCT_QuantizeByte2 u8 every second frame, eCT_QuantizeShort u16 per
 * frame (all three scaled by v8 plus v4), eCT_Raw a raw float per frame. Keys are interpolated linearly to the next row
 * by the fraction of @p frameIndex (the half-frame fraction for eCT_QuantizeByte2); fractions below 0.001 count as 0,
 * and with both 0 no interpolation is done. The loop tests for the end after each channel, so @p count must be at least
 * 1.
 *
 * @param first  the first channel to decode
 * @param count  the number of channels
 * @param frameIndex  the frame index (time x 30, may be fractional)
 * @param out  receives @p count floats
 */
extern "C" void dcmpGetFrame(sRabChannelSet* self, int first, int count, float frameIndex, float* out)
{
    float half = frameIndex * 0.5f;
    int it = (int)frameIndex;
    int ih = (int)half;
    float frac = frameIndex - (float)it;
    float fracHalf = half - (float)ih;
    sRabChannel* ch = self->channels + first;
    sRabChannel* end = ch + count;
    unsigned char* row4 = self->data4 + it * self->count6;
    unsigned char* row8 = self->data8 + ih * self->count7;
    unsigned short* rowC = (unsigned short*)self->dataC + it * self->count8;
    float* row10 = (float*)self->data10 + it * self->count9;
    if (frac < 0.001f) {
        frac = 0.0f;
    }
    if (fracHalf < 0.001f) {
        fracHalf = 0.0f;
    }
    if (frac != 0.0f || fracHalf != 0.0f) {
        unsigned char* next4 = row4 + self->count6;
        unsigned char* next8 = row8 + self->count7;
        unsigned short* nextC = rowC + self->count8;
        float* next10 = row10 + self->count9;
        for (;;) {
            switch (ch->type) {
            case eCT_Zero:
                *out++ = 0.0f;
                break;
            case eCT_Constant:
                *out++ = ch->v4;
                break;
            case eCT_Linear:
                *out++ = frameIndex * ch->v4 + ch->v8;
                break;
            case eCT_Quadratic:
                *out++ = frameIndex * (frameIndex * ch->v4 + ch->v8) + ch->vC;
                break;
            case eCT_Cubic:
                *out++ = frameIndex * (frameIndex * (frameIndex * ch->v4 + ch->v8) + ch->vC) + ch->v10;
                break;
            case eCT_TwoLine: {
                float split = ch->v10;
                float a = ch->v4;
                float intercept = ch->v8;
                float tailSlope = ch->vC;
                if (frameIndex <= split) {
                    *out++ = frameIndex * a + intercept;
                } else {
                    *out++ = a * split + intercept + tailSlope * (frameIndex - split);
                }
                break;
            }
            case eCT_QuantizeByte: {
                int k = *(int*)&ch->vC;
                float a = row4[k];
                *out++ = (a + frac * ((float)next4[k] - a)) * ch->v8 + ch->v4;
                break;
            }
            case eCT_QuantizeByte2: {
                int k = *(int*)&ch->vC;
                float a = row8[k];
                *out++ = (a + fracHalf * ((float)next8[k] - a)) * ch->v8 + ch->v4;
                break;
            }
            case eCT_QuantizeShort: {
                int k = *(int*)&ch->vC;
                float a = rowC[k];
                *out++ = (a + frac * ((float)nextC[k] - a)) * ch->v8 + ch->v4;
                break;
            }
            case eCT_Raw: {
                int k = *(int*)&ch->vC;
                float a = row10[k];
                *out++ = a + frac * (next10[k] - a);
                break;
            }
            }
            ch++;
            if (ch == end) return;
        }
    } else {
        for (;;) {
            switch (ch->type) {
            case eCT_Zero:
                *out++ = 0.0f;
                break;
            case eCT_Constant:
                *out++ = ch->v4;
                break;
            case eCT_Linear:
                *out++ = frameIndex * ch->v4 + ch->v8;
                break;
            case eCT_Quadratic:
                *out++ = frameIndex * (frameIndex * ch->v4 + ch->v8) + ch->vC;
                break;
            case eCT_Cubic:
                *out++ = frameIndex * (frameIndex * (frameIndex * ch->v4 + ch->v8) + ch->vC) + ch->v10;
                break;
            case eCT_TwoLine: {
                float split = ch->v10;
                float a = ch->v4;
                float intercept = ch->v8;
                float tailSlope = ch->vC;
                if (frameIndex <= split) {
                    *out++ = frameIndex * a + intercept;
                } else {
                    *out++ = a * split + intercept + tailSlope * (frameIndex - split);
                }
                break;
            }
            case eCT_QuantizeByte:
                *out++ = (float)row4[*(int*)&ch->vC] * ch->v8 + ch->v4;
                break;
            case eCT_QuantizeByte2:
                *out++ = (float)row8[*(int*)&ch->vC] * ch->v8 + ch->v4;
                break;
            case eCT_QuantizeShort:
                *out++ = (float)rowC[*(int*)&ch->vC] * ch->v8 + ch->v4;
                break;
            case eCT_Raw:
                *out++ = row10[*(int*)&ch->vC];
                break;
            }
            ch++;
            if (ch == end) break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/dcmpmain", dcmpInitFrameAccessor);
#ifdef SKIP_ASM
// PORT: reinterprets packed 24-bit float bits
static inline float bitsToFloat_003130A8(int x)
{
    union { int i; float f; } u;
    u.i = x;
    return u.f;
}

#define READ24_003130A8(p, o) bitsToFloat_003130A8(((p)[o] << 8) | ((p)[(o) + 1] << 16) | ((p)[(o) + 2] << 24))

static inline void setType_003130A8(sRabChannelSet* self, sRabChannel* ch, int type)
{
    if (type == eCT_QuantizeByte) {
        *(int*)&ch->vC = self->count6++;
    } else if (type == eCT_QuantizeByte2) {
        *(int*)&ch->vC = self->count7++;
    } else if (type == eCT_QuantizeShort) {
        *(int*)&ch->vC = self->count8++;
    } else if (type == eCT_Raw) {
        *(int*)&ch->vC = self->count9++;
    }
    ch->type = type;
}

/**
 * Sets up a compressed-animation frame accessor from a packed channel buffer.
 *
 * Reads the channel count (first byte; 0 leaves the accessor untouched), one 4-bit type per channel (high nibble
 * first) and each channel's constants as 24-bit floats (the top three bytes; eCT_TwoLine adds a 16-bit integer).
 * Channels of the quantized types and eCT_Raw get an index within their type, and the four key streams that follow
 * are located: eCT_QuantizeByte (a byte per frame), eCT_QuantizeByte2 (half rate), eCT_QuantizeShort (16-bit,
 * padded to an even offset) and eCT_Raw (floats, after further padding).
 *
 * @param data    the packed channel buffer (On Tour: chanBuf)
 * @param frames  number of frames in the animation (On Tour: numFrames)
 */
extern "C" void dcmpInitFrameAccessor(sRabChannelSet* self, unsigned char* data, int frames)
{
    unsigned char* ptr = data;
    int numChan = *ptr;
    ptr++;
    if (numChan == 0) {
        return;
    }
    sRabChannel* ch = self->channels;
    self->count6 = 0;
    self->count7 = 0;
    self->count8 = 0;
    self->count9 = 0;
    sRabChannel* end = ch + numChan;
    while (1) {
        setType_003130A8(self, ch, *ptr >> 4);
        if (++ch == end) break;
        setType_003130A8(self, ch, *ptr & 0xF);
        if (++ch == end) break;
        ptr++;
    }
    ptr++;
    ch = self->channels;
    do {
        switch (ch->type) {
        case eCT_Constant:
            ch->v4 = READ24_003130A8(ptr, 0);
            ptr += 3;
            break;
        case eCT_Quadratic:
            ch->v4 = READ24_003130A8(ptr, 0);
            ch->v8 = READ24_003130A8(ptr, 3);
            ch->vC = READ24_003130A8(ptr, 6);
            ptr += 9;
            break;
        case eCT_Cubic:
            ch->v4 = READ24_003130A8(ptr, 0);
            ch->v8 = READ24_003130A8(ptr, 3);
            ch->vC = READ24_003130A8(ptr, 6);
            ch->v10 = READ24_003130A8(ptr, 9);
            ptr += 12;
            break;
        case eCT_TwoLine:
            ch->v4 = READ24_003130A8(ptr, 0);
            ch->v8 = READ24_003130A8(ptr, 3);
            ch->vC = READ24_003130A8(ptr, 6);
            ch->v10 = (float)(ptr[9] | (ptr[10] << 8));
            ptr += 11;
            break;
        case eCT_Linear:
        case eCT_QuantizeByte:
        case eCT_QuantizeByte2:
        case eCT_QuantizeShort:
            ch->v4 = READ24_003130A8(ptr, 0);
            ch->v8 = READ24_003130A8(ptr, 3);
            ptr += 6;
            break;
        }
        ch++;
    } while (ch != end);
    int sizeQB = frames * self->count6;
    int sizeQB2 = ((frames - 2) / 2 + 2) * self->count7;
    int sizeShort = frames * self->count8 * 2;
    int ofs = (ptr - data) + sizeQB + sizeQB2;
    self->data4 = ptr;
    self->data8 = ptr + sizeQB;
    int alignPad = ofs & 1;
    self->dataC = ptr + sizeQB + sizeQB2 + alignPad;
    self->data10 = ptr + sizeQB + sizeQB2 + sizeShort + ((ofs + sizeShort + alignPad) & 3);
}
#endif
