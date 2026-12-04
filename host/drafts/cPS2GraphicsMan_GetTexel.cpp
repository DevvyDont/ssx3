// A texel colour of the 2x2 footprint GetTexel filters (x, y, z, w = B, G, R, A in 0..255; a 16-byte aligned quad).
// The empty constructor is what gives the local array g++'s (empty) construction loop.
struct sTexel_89F0 {
    float x, y, z, w;
    sTexel_89F0() {}
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sTexel_89F0 Scale_89F0(const sTexel_89F0& v, float s)
{
    sTexel_89F0 r;
    int t;
    *(t4Vector*)&r = Vec4Scale(*(const t4Vector*)&v, s);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline sTexel_89F0 Add_89F0(const sTexel_89F0& a, const sTexel_89F0& b)
{
    sTexel_89F0 r;
    *(t4Vector*)&r = Vec4Add(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// The texture's width / height in texels (1 << TW / TH of its GS TEX0 word; the preview's Tex.Width() / Height()).
// PORT: 64-bit `ulong` bitfield (GS TEX0 register layout)
static inline int TexWidth_89F0(tTexInfo* tex) { return 1 << tex->mTEX0Bits.TW; }
static inline int TexHeight_89F0(tTexInfo* tex) { return 1 << tex->mTEX0Bits.TH; }

static inline int Clamp_89F0(int c, int hi)
{
    return c < 0 ? 0 : (hi < c ? hi : c);
}

/**
 * Reads the colour of a texture at a texture coordinate, bilinearly filtered.
 *
 * Looks the texture up in the texture manager's table (mTexMan); a missing texture gives the colour 1, 1, 0, 1. Otherwise
 * the fractional parts of @p u and @p v are scaled by the texture's width and height (the TEX0 log2 fields), the 2x2
 * footprint around that point is clamped to 0 .. width / height and its four texels are read: ARGB8888 textures
 * directly, INDEX8S / INDEX4S (swizzled) ones through their CLUT. Other formats read no texel. The four colours are
 * blended with the bilinear weights (VU0) and returned as A, R, G, B in 0..1. @p filter is not used.
 *
 * @return the colour, through the hidden result pointer
 */
// PORT: GS-swizzled 8-bit / 4-bit texel addressing; VU0 inline asm in the helpers.
extern "C" tARGB cPS2GraphicsMan_GetTexel(cPS2GraphicsMan* self, unsigned int textureId, float u, float v, int filter)
{
    tTexInfo* tex = self->mTexMan->m_pTexInfo[textureId].pTexInfo;
    if (tex == 0) {
        return tARGB(1.0f, 1.0f, 0.0f, 1.0f);
    }
    u -= (float)(int)u;
    v -= (float)(int)v;
    u *= (float)TexWidth_89F0(tex);
    v *= (float)TexHeight_89F0(tex);
    unsigned char* texels = (unsigned char*)tex->mpTexels;
    float u0 = u - 0.5f;
    float u1 = u + 0.5f;
    float v0 = v - 0.5f;
    float v1 = v + 0.5f;
    if (u0 < 0.0f) {
        u0 = 0.0f;
    } else if ((float)TexWidth_89F0(tex) < u0) {
        u0 = (float)TexWidth_89F0(tex);
    }
    if (u1 < 0.0f) {
        u1 = 0.0f;
    } else if ((float)TexWidth_89F0(tex) < u1) {
        u1 = (float)TexWidth_89F0(tex);
    }
    if (v0 < 0.0f) {
        v0 = 0.0f;
    } else if ((float)TexHeight_89F0(tex) < v0) {
        v0 = (float)TexHeight_89F0(tex);
    }
    if (v1 < 0.0f) {
        v1 = 0.0f;
    } else if ((float)TexHeight_89F0(tex) < v1) {
        v1 = (float)TexHeight_89F0(tex);
    }

    // The footprint's columns (x0, x1) and rows (y0, y1), clamped to the texture.
    int coord[4];
    coord[0] = Clamp_89F0((int)u0, TexWidth_89F0(tex));
    coord[1] = Clamp_89F0((int)u1, TexWidth_89F0(tex));
    coord[2] = Clamp_89F0((int)v0, TexHeight_89F0(tex));
    coord[3] = Clamp_89F0((int)v1, TexHeight_89F0(tex));

    int col = 0x7FFFFFFF;
    sTexel_89F0 texel[4];
    sTexel_89F0* t = texel;
    for (int i = 0; i < 4; i++, t++) {
        int x = coord[i >> 1];
        int y = coord[(i & 1) + 2];
        int format = tex->mFormat;
        if (format == GM_TEXEL_ARGB8888) {
            col = *(int*)(texels + (y * TexWidth_89F0(tex) + x) * 4);
        } else if (format == GM_TEXEL_INDEX8S) {
            int row = ((y >> 6) << 5) + (((y & 0x3C) >> 1) + (y & 1));
            int column = ((x >> 7) << 6) + (((x & 0x70) >> 1) + ((x & 7) ^ ((y & 2) << 1) ^ (y & 4)));
            int bit = (((row * TexWidth_89F0(tex)) / 2 + column) << 5) + (((x & 8) << 1) + ((y & 2) << 2));
            int b = texels[bit >> 3];
            int index = (b & 7) | ((b & 8) << 1) | ((b & 0x10) >> 1) | (b & 0xE0);
            col = *(int*)((char*)tex->mCLUTData + index * 4);
        } else if (format == GM_TEXEL_INDEX4S) {
            int row = ((y >> 7) << 5) + ((((x & 0x60) >> 2) + ((y & 0xC) >> 1)) + (y & 1));
            int column = ((x >> 7) << 6) + (((y & 0x70) >> 1) + ((x & 7) ^ ((y & 2) << 1) ^ (y & 4)));
            int bit = (((row * TexWidth_89F0(tex)) / 2 + column) << 5) + ((x & 0x18) + ((y & 2) << 1));
            int b = texels[bit >> 3];
            int index;
            if (bit & 4) {
                index = b >> 4;
            } else {
                index = b & 0xF;
            }
            col = *(int*)((char*)tex->mCLUTData + index * 4);
        }
        t->w = (float)((col >> 24) & 0xFF);
        t->x = (float)((col >> 16) & 0xFF);
        t->y = (float)((col >> 8) & 0xFF);
        t->z = (float)(col & 0xFF);
    }

    // Bilinear weights from the fractional position inside the footprint.
    float fu = u0 - (float)(int)u0;
    float fv = v0 - (float)(int)v0;
    texel[0] = Add_89F0(Add_89F0(Add_89F0(Scale_89F0(texel[0], (1.0f - fu) * (1.0f - fv)),
                                          Scale_89F0(texel[1], (1.0f - fu) * fv)),
                                 Scale_89F0(texel[2], fu * (1.0f - fv))),
                        Scale_89F0(texel[3], fu * fv));
    float k = 1.0f / 255.0f;
    tARGB result(texel[0].w * k, texel[0].z * k, texel[0].y * k, texel[0].x * k);
    return result;
}
