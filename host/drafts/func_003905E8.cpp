typedef unsigned long u64;

struct sLmPre5E8 { char pad[0x10D8]; };
class cLm5E8 : public sLmPre5E8 {
public:
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual unsigned int v10();
    virtual unsigned int v11();
};
struct sRect5E8 {
    unsigned short x, y, w, h;
};
struct sVRect5E8 {
    volatile unsigned short x, y, w, h;
};
struct sEntry5E8 {
    float v[6];
};

// PORT: GS packet words are built as 64-bit stores.
extern "C" void func_003905E8(void* vself, int idx, int* mark)
{
    cLm5E8* self = (cLm5E8*)vself;
    char* base = (char*)vself;
    float* e = ((sEntry5E8*)(base + 0x6CA4))[idx].v;
    int a = *(int*)(base + 0x5A84);
    int b = *(int*)(base + 0x5A80);
    sRect5E8* rc = (sRect5E8*)(base + 0x59B0) + idx;
    int h = rc->h;
    int w = rc->w;
    int x0 = rc->x;
    int y0 = rc->y;
    int cr = (int)(e[3] * 127.5f);
    int cg = (int)(e[4] * 127.5f);
    int cb = (int)(e[5] * 127.5f);
    int cols = w / 32;
    int cx = (((0x1000 - w) / 2) + x0) * 16;
    int cy = (((0x1000 - h) / 2) + y0) * 16;
    int flag = 0;
    if (cr > 0 || cg > 0 || cb > 0) flag = 1;
    u64* p = (u64*)((char*)*mark + 0x10);
    p[1] = 0xE;
    p[0] = (u64)(cols * 4 + 10 + (cols * 2 + 3) * flag) | ((u64)0x8000 << 45);
    p[2] = (u64)(unsigned)a | ((u64)(unsigned)(self->v10() >> 6) << 16);
    p[3] = 0x4C;
    p[4] = (u64)(unsigned)(b | 0x1000000) | ((u64)0x8000 << 17);
    p[5] = 0x4E;
    p[6] = 0x30000;
    p[7] = 0x47;
    p[8] = (u64)cx | ((u64)cy << 32);
    p[9] = 0x18;
    p[10] = (u64)x0 | ((u64)(x0 + w - 1) << 16) | ((u64)y0 << 32) | ((u64)(y0 + h - 1) << 48);
    p[11] = 0x40;
    p[12] = 5;
    p[13] = 8;
    p[14] = 0;
    p[15] = 0x14;
    p[16] = (u64)(unsigned)(a << 5) | ((u64)(unsigned)(self->v10() >> 6) << 14) | ((u64)0xD500 << 19);
    p[17] = 6;
    p[18] = 0x116;
    p[19] = 0;
    p[20] = (u64)(int)(e[0] * 127.5f) | ((u64)(int)(e[1] * 127.5f) << 8) | ((u64)(int)(e[2] * 127.5f) << 16) | (((((u64)0x3F800000 << 16) | 0x8000) << 16));
    p[21] = 1;
    p += 22;
    for (int i = 0; i < cols; i++) {
        int ox = i * 0x200;
        p[0] = (u64)(x0 * 16 + 8 + ox) | ((u64)(y0 * 16 + 8) << 16);
        p[1] = 3;
        p[2] = (u64)(x0 * 16 + cx + ox) | ((u64)(cy + y0 * 16) << 16) | ((u64)0xFFFF << 32);
        p[3] = 5;
        p[4] = (u64)(x0 * 16 + 0x208 + ox) | ((u64)((y0 + h) * 16 + 8) << 16);
        p[5] = 3;
        p[6] = (u64)(x0 * 16 + 0x200 + cx + ox) | ((u64)(cy + (y0 + h) * 16) << 16) | ((u64)0xFFFF << 32);
        p[7] = 5;
        p += 8;
    }
    if (flag) {
        p[0] = 0x48;
        p[1] = 0x42;
        p[2] = 0x46;
        p[4] = (u64)cr | ((u64)cg << 8) | ((u64)cb << 16) | (((((u64)0x3F800000 << 16) | 0x8000) << 16));
        p[5] = 1;
        p[3] = 0;
        p += 6;
        for (int i = 0; i < cols; i++) {
            int ox = i * 0x200;
            p[0] = (u64)(x0 * 16 + cx + ox) | ((u64)(cy + y0 * 16) << 16) | ((u64)0xFFFF << 32);
            p[1] = 5;
            p[2] = (u64)(x0 * 16 + 0x200 + cx + ox) | ((u64)(cy + (y0 + h) * 16) << 16) | ((u64)0xFFFF << 32);
            p[3] = 5;
            p += 4;
        }
    }
    u64* start = (u64*)*mark;
    start[0] = ((int)(p - start) / 2 - 1) | 0x10000000;
    ((u64*)*mark)[1] = 0;
    p[0] = 0x10000004;
    p[2] = ((u64)0x10000000 << 32) | 0x8003;
    p[3] = 0xE;
    p[1] = 0;
    int a2 = *(int*)(base + 0x5A84);
    p[5] = 0x4C;
    p[4] = (u64)(unsigned)a2 | ((u64)(unsigned)(self->v10() >> 6) << 16);
    unsigned int ox = (0x1000 - self->v10()) >> 1;
    unsigned int oy = (0x1000 - self->v11()) >> 1;
    p[7] = 0x18;
    p[6] = (u64)(ox << 4) | ((u64)(oy << 4) << 32);
    volatile sVRect5E8* sc = (volatile sVRect5E8*)(base + 0x5900);
    p[9] = 0x40;
    p[8] = (u64)sc->x | ((u64)(sc->x - 1 + sc->w) << 16) | ((u64)sc->y << 32) | ((u64)(sc->y - 1 + sc->h) << 48);
    p += 10;
    *mark = (int)p;
}
