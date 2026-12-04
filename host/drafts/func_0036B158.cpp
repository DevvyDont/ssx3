// PORT: ulong is 64-bit here (GIF/DMA packet words).
struct sGmVE_B158 {
    short delta;
    short index;
    unsigned int (*fn)(void*);
};

static inline unsigned int gmCall_B158(char* self, int slot)
{
    sGmVE_B158* vt = *(sGmVE_B158**)(self + 0x10D8);
    return vt[slot].fn(self + vt[slot].delta);
}

struct sGmRect_B158 {
    unsigned short x;
    unsigned short y;
    unsigned short w;
    unsigned short h;
};

struct sGmOwner_B158 {
    char pad[0x59B0];
    sGmRect_B158 rects[1];
};

static inline int rectX_B158(sGmRect_B158* r) { return r->x; }
static inline int rectY_B158(sGmRect_B158* r) { return r->y; }
static inline int rectW_B158(sGmRect_B158* r) { return r->w; }
static inline int rectH_B158(sGmRect_B158* r) { return r->h; }

extern "C" void func_0036B158(void* vself, int idx, int y, char** pp)
{
    char* self = (char*)vself;
    unsigned int full = 0x1000;
    int y0 = rectY_B158(&((sGmOwner_B158*)self)->rects[idx]);
    int x0 = rectX_B158(&((sGmOwner_B158*)self)->rects[idx]);
    int ww = rectW_B158(&((sGmOwner_B158*)self)->rects[idx]);
    int y1 = y0 + rectH_B158(&((sGmOwner_B158*)self)->rects[idx]);
    int offX = (((full - gmCall_B158(self, 10)) >> 1) + x0) << 4;
    int offY = (((full - gmCall_B158(self, 11)) >> 1) + y0) << 4;
    int cols = ww / 32;
    int fbp = *(int*)(self + 0x5A84);
    int zbp = *(int*)(self + 0x5A80);
    ulong* p = (ulong*)*pp;
    p[0] = 0x10000000 | (cols * 4 + 0xC);
    ((ulong*)*pp)[1] = 0;
    p += 2;
    p[0] = (cols * 4 + 0xB) | ((ulong)0x8000 << 45);
    p[1] = 0xE;
    unsigned int fbw = gmCall_B158(self, 10) >> 6;
    p[2] = (ulong)(unsigned int)fbp | ((ulong)fbw << 16);
    p[3] = 0x4C;
    p[4] = (ulong)(unsigned int)(zbp | 0x1000000) | ((ulong)0x8000 << 17);
    p[5] = 0x4E;
    p[6] = 0x70000;
    p[7] = 0x47;
    p[8] = offX | ((ulong)offY << 32);
    p[9] = 0x18;
    p[10] = 1;
    p[11] = 0x42;
    p[12] = 0;
    p[13] = 0x3F;
    p[14] = x0 | ((ulong)(x0 + ww - 1) << 16) | ((ulong)y0 << 32) | ((ulong)(y1 - 1) << 48);
    p[15] = 0x40;
    p[16] = 0;
    p[17] = 0x14;
    unsigned int tbw = gmCall_B158(self, 10) >> 6;
    p[18] = (ulong)(unsigned int)(fbp << 5) | ((ulong)tbw << 14) | ((ulong)y << 37) | ((ulong)0xEA9B << 20) | ((ulong)0x8000 << 46);
    p[19] = 6;
    p[20] = 0x156;
    p[21] = 0;
    p[22] = 0x3F80000080808080;
    p[23] = 1;
    p += 24;
    for (int i = 0; i < cols; i++) {
        int j = i * 0x200;
        p[0] = (x0 * 16 + 8 + j) | ((ulong)(y0 * 16 + 8) << 16);
        p[1] = 3;
        p[2] = (x0 * 16 + offX + j) | ((ulong)(offY + y0 * 16) << 16) | ((ulong)0xFFFF << 32);
        p[3] = 5;
        p[4] = (x0 * 16 + 0x208 + j) | ((ulong)(y1 * 16 + 8) << 16);
        p[5] = 3;
        p[6] = (x0 * 16 + 0x200 + offX + j) | ((ulong)(offY + y1 * 16) << 16) | ((ulong)0xFFFF << 32);
        p[7] = 5;
        p += 8;
    }
    p[0] = 0x10000004;
    p[1] = 0;
    p[2] = ((ulong)0x10000000 << 32) | 0x8003;
    p[3] = 0xE;
    unsigned int fbw2 = gmCall_B158(self, 10) >> 6;
    p[4] = (ulong)(unsigned int)*(int*)(self + 0x5A84) | ((ulong)fbw2 << 16);
    p[5] = 0x4C;
    full = 0x1000;
    int ox2 = ((full - gmCall_B158(self, 10)) >> 1) << 4;
    int oy2 = ((full - gmCall_B158(self, 11)) >> 1) << 4;
    p[6] = ox2 | ((ulong)oy2 << 32);
    p[7] = 0x18;
    sGmRect_B158* s = (sGmRect_B158*)(self + 0x5900);
    p[8] = s->x | ((ulong)(s->x - 1 + s->w) << 16) | ((ulong)s->y << 32) | ((ulong)(s->y - 1 + s->h) << 48);
    p[9] = 0x40;
    p += 10;
    *pp = (char*)p;
}
