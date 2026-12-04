// Host (round S0): GrMan through its class. The draft read the retail vptr at +0x10D8 (slots 42 GetTVDisplayFormat and
// 71 RenderTriStrip) and the draw state through +0xE84 (retail offsets; the host's cGraphicsMan has its vptr at 0).
extern cGraphicsMan* GrMan_04A0 __asm__("GrMan");

struct V2_04A0 { float x, y; };
struct V4_04A0 { float x, y, z, w; };
struct V4A_04A0 { float x, y, z, w; } __attribute__((aligned(16)));
struct Vtx_04A0 {
    float u, v, q;
    int pad;
    int r, g, b, a;
    V4A_04A0 pos;
    Vtx_04A0() {}
};
struct Tex_04A0 { int id; float f4, f8, v0, u0, u1, v1; };
struct Holder_04A0 { char pad[0x50]; Tex_04A0* tex[3]; };
struct Ent_04A0 { char name[0x60]; float w; float h; };
struct Self_04A0 { char pad[0x19C]; Ent_04A0 ent[8]; };
// Host: under their own names (__sti__all_in_one_fe_cpp, spliced into the same unit, declares them as char arrays).
extern V4_04A0 D_004C86A8_04A0 __asm__("D_004C86A8");
extern V4_04A0 D_004C86C8_04A0 __asm__("D_004C86C8");
extern V4_04A0 D_004C86E8_04A0 __asm__("D_004C86E8");
extern "C" void func_001E91F8(void*, void*) __asm__("tHUDDef_getPos");
void func_001E9290(void*, void*) __asm__("tHUDDef_getScale__FPvT0");
void func_001E91A8(void*, void*) __asm__("tHUDDef_getColour__FPvT0");
extern "C" void func_001F10F8(void*, void*, void*, void*, void*, int, int, int) __asm__("cOVStateHUD1P_calcElemPos");
extern "C" void func_00391CB0(void*, float, float, char*) __asm__("cFont_text");

extern "C" void func_002204A0(char* self, char* obj, int flag) {
    V2_04A0 one;
    V4_04A0 col;
    V2_04A0 a;
    V2_04A0 sc;
    V2_04A0 size;
    V2_04A0 p;
    float ratio = 1.0f / GrMan_04A0->GetTVDisplayFormat()->mfTVYScale;
    one.x = 1.0f;
    one.y = 1.0f;
    func_001E91F8(obj + 0x870, &a);
    func_001E9290(obj + 0x870, &sc);
    sc.y *= ratio;
    signed char align = obj[0x890];
    signed char layer = obj[0x892];
    size = *(V2_04A0*)(self + 0x3AC);
    size.y *= ratio;
    func_001F10F8(self, &p, &a, &size, &one, align, obj[0x891], 0);
    float k = *(float*)(self + 0x194);
    if (k < 1.0f) {
        float d = 1.0f - k;
        d *= d;
        if (flag) {
            p.x -= d * (p.x + 30.0f + size.x);
        } else {
            p.y += d * (510.0f - p.y);
        }
    }
    func_001E91A8(obj + 0x870, &col);
    {
        Vtx_04A0 v[4];
        int i;
        Holder_04A0* h = (Holder_04A0*)(self + 0x494);
        for (i = 0; i < 4; i++) {
            v[i].a = 0x80;
            v[i].r = 0x80;
            v[i].g = 0x80;
            v[i].b = 0x80;
            v[i].q = 1.0f;
        }
        float w[3] = { 42.0f, size.x - 56.0f, 14.0f };
        float y1 = p.y + size.y;
        V2_04A0 pos = p;
        GrMan_04A0->SetDrawLayer(layer);
        Tex_04A0** tex = h->tex;
        float* pw = w;
        int j;
        for (j = 0; j < 3; j++) {
            V4A_04A0 t;
            float x0 = pos.x;
            float x1 = x0 + *pw++;
            Tex_04A0* T = *tex++;
            t.x = x0; t.z = 0.0f; t.y = pos.y; t.w = 1.0f; v[0].pos = t;
            t.x = x1; t.z = 0.0f; v[1].pos = t;
            t.x = x0; t.z = 0.0f; t.y = y1; v[2].pos = t;
            t.x = x1; t.z = 0.0f; v[3].pos = t;
            v[0].u = T->u0;
            v[0].v = T->v0;
            v[1].u = T->u1;
            v[1].v = T->v0;
            v[2].u = T->u0;
            v[2].v = T->v1;
            v[3].u = T->u1;
            v[3].v = T->v1;
            int id = T->id;
            GrMan_04A0->SetTexture(id, 0);
            GrMan_04A0->RenderTriStrip(4, (tBxVertex*)v, 0);
            pos.x = x1;
        }
    }
    V2_04A0 zero;
    V2_04A0 hs;
    zero.x = 0.0f;
    zero.y = 0.0f;
    char* t = *(char**)(self + 0x42C);
    *(float*)(t + 0x38) = *(float*)(t + 0x30) * sc.x;
    *(float*)(t + 0x3C) = *(float*)(t + 0x34) * sc.y;
    hs.x = sc.x * 0.7500171661376953f;
    hs.y = sc.y * 0.7500171661376953f;
    t = *(char**)(self + 0x428);
    *(float*)(t + 0x38) = *(float*)(t + 0x30) * hs.x;
    *(float*)(t + 0x3C) = *(float*)(t + 0x34) * hs.y;
    *(V2_04A0*)(*(char**)(self + 0x42C) + 0x28) = zero;
    *(V2_04A0*)(*(char**)(self + 0x428) + 0x28) = zero;
    GrMan_04A0->SetDrawLayer(layer + 2);
    p.y += 14.00235652923584f;
    Self_04A0* me = (Self_04A0*)self;
    int i;
    for (i = 0; i < *(int*)(self + 0x3A4); i++) {
        char* tx = *(char**)(self + 0x428);
        if (*(int*)(self + 0x3A8) < i) {
            col = D_004C86E8_04A0;
        } else if (i == 0) {
            tx = *(char**)(self + 0x42C);
            col = D_004C86A8_04A0;
        } else {
            col = D_004C86C8_04A0;
        }
        col.x *= *(float*)(self + 0x198);
        *(V4_04A0*)(tx + 0x40) = col;
        if (align < 0) {
            func_00391CB0(tx, p.x + 20.0f, p.y, me->ent[i].name);
        } else if (align > 0) {
            func_00391CB0(tx, p.x - 20.0f - me->ent[i].w, p.y, me->ent[i].name);
        } else {
            func_00391CB0(tx, p.x + (size.x - me->ent[i].w) * 0.5f, p.y, me->ent[i].name);
        }
        p.y += me->ent[i].h * ratio;
    }
    hs.x = 2.0f;
    hs.y = 2.0f;
    *(V2_04A0*)(*(char**)(self + 0x42C) + 0x28) = hs;
    *(V2_04A0*)(*(char**)(self + 0x428) + 0x28) = hs;
}
