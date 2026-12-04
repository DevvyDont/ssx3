struct sBTRect4;

struct sBTQ_B938 {
    float x, y, z, w;
};

struct sBTV4_B938 {
    float x, y, z, w;
    sBTV4_B938() {}
} __attribute__((aligned(16)));

struct sBTC4_B938 {
    int r, g, b, a;
} __attribute__((aligned(16)));

struct sBTVert_B938 {
    sBTV4_B938 uv;
    sBTC4_B938 col;
    sBTV4_B938 pos;
};

static inline void copyVert_B938(sBTVert_B938* d, const sBTVert_B938* s) { *d = *s; }

// Host (round S0): the graphics manager through its class. The tools/.harness/allc draft read the draw state through
// +0xE84 and the retail vptr at +0x10D8 (slot 71 RenderTriStrip); the host's cGraphicsMan has its vptr at 0.
extern cGraphicsMan* cGraphicsMan_TheGraphicsMan_B938 __asm__("cGraphicsMan_TheGraphicsMan");

// PORT: the uv rect pointer arrives as an int (its loads stay after the stack stores)
extern "C" void func_002EB938_impl(sBTRect4* pos_, int rect_, sBTRect4* color_, float z) __asm__("func_002EB938");
extern "C" void func_002EB938_impl(sBTRect4* pos_, int rect_, sBTRect4* color_, float z)
{
    sBTVert_B938 v[4];
    sBTQ_B938* pos = (sBTQ_B938*)pos_;
    sBTQ_B938* rect = (sBTQ_B938*)rect_; // PORT: pointer passed as int
    sBTQ_B938* color = (sBTQ_B938*)color_;
    if (cGraphicsMan_TheGraphicsMan_B938->m_pCurrentDrawState->m_textureState.m_texid[0] != sTextureState::kNoTexture) {
        v[0].col.r = (int)(color->y * 128.0f);
        v[0].col.g = (int)(color->z * 128.0f);
        v[0].col.b = (int)(color->w * 128.0f);
        v[0].col.a = (int)(color->x * 128.0f);
    } else {
        v[0].col.r = (int)(color->y * 255.0f);
        v[0].col.g = (int)(color->z * 255.0f);
        v[0].col.b = (int)(color->w * 255.0f);
        v[0].col.a = (int)(color->x * 128.0f);
    }
    sBTV4_B938 p;
    p.x = pos->x;
    p.y = pos->y;
    p.z = z;
    p.w = 1.0f;
    v[0].uv.z = 1.0f;
    v[0].pos = p;
    copyVert_B938(&v[1], &v[0]);
    copyVert_B938(&v[2], &v[0]);
    copyVert_B938(&v[3], &v[0]);
    p.x = pos->x + pos->z; v[1].pos = p;
    p.x = pos->x; p.y = pos->y + pos->w; v[2].pos = p;
    p.x = pos->x + pos->z; v[3].pos = p;
    float u0 = rect->x;
    float v0 = rect->y;
    float u1 = rect->x + rect->z;
    float v1 = rect->y + rect->w;
    v[0].uv.x = u0; v[0].uv.y = v0;
    v[1].uv.x = u1; v[1].uv.y = v0;
    v[2].uv.x = u0; v[2].uv.y = v1;
    v[3].uv.x = u1; v[3].uv.y = v1;
    cGraphicsMan_TheGraphicsMan_B938->RenderTriStrip(4, (tBxVertex*)v, 0);
}
