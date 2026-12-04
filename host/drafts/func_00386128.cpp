struct sPtStream_6128 {
    int count;                      // 0x0
    int num;                        // 0x4
    int f8;
};

struct sPtBatchHdr_6128 {
    char pad_0x0[0x10];
    sPtStream_6128 s[(0x18C - 0x10) / 12];   // 0x10
    char pad_0x184[0x18C - 0x184];
    int nstreams;                   // 0x18C
    char pad_0x190[0x1A8 - 0x190];
    int qwc;                        // 0x1A8
};

struct sPtRec_6128 {
    int stride;                     // 0x0
    char* col;                      // 0x4
    char* pos;                      // 0x8
    char* idx;                      // 0xC
};

extern char D_2320[];
extern char D_2358[];
extern "C" void MEM_fill(void* dst, int c, int n);

// VIF code in the upper word: addr | (num << 16 | FLG) | cmd << 24.
static inline unsigned long VifCode_6128(int addr, int numFlg, int cmd)
{
    return (unsigned long)(addr | numFlg | (cmd << 24)) << 32;
}

// PORT: VU microprogram addresses held in int; 64-bit VIF/GIF words are `ulong`.
// PORT: VU microprogram addresses held in int; 64-bit VIF/GIF words are `ulong`.
// QW(bytes): quadwords needed for `bytes`, rounded up.
#define QW_6128(bytes) ((bytes) / 16 + (((bytes) & 0xF) != 0))

extern "C" void func_00386128_impl(sPtBatchHdr_6128* self, int a1, int stride, sPtRec_6128* recs, unsigned long* p) __asm__("func_00386128");
extern "C" void func_00386128_impl(sPtBatchHdr_6128* self, int a1, int stride, sPtRec_6128* recs, unsigned long* p)
{
    unsigned int prog0 = (unsigned int)D_2320 >> 3;
    unsigned int prog1 = (unsigned int)D_2358 >> 3;
    MEM_fill(p, 0, self->qwc << 4);
    p[0] = (self->qwc - 3) | 0x10000000;
    p[1] = 0;
    p += 2;
    int r = 0;
    for (int i = 0; i < self->nstreams; i++) {
        int base = 0x1B;
        if (i != 0) {
            base = 0;
        }
        p[0] = 0x0500000001000101;
        p[1] = 0x3000000000000000;
        p[2] = 0x3F8000003F800000;
        p[3] = 0x3F8000003F800000;
        p += 4;
        p[0] = 0x0400000000000000;
        p[1] = (unsigned long)(unsigned int)(base | 0x6C028000) << 32;
        p[2] = self->s[i].num | 0x8000 | ((unsigned long)0xB900 << 38) | ((unsigned long)3 << 60);
        p[3] = 0x412;
        p[4] = self->s[i].count;
        p[5] = self->s[i].num;
        p[6] = 0;
        p[7] = VifCode_6128((base + 2), (self->s[i].count << 16) | 0x8000, 0x66);
        p += 8;
        short* sp = (short*)p;
        for (int j = 0; j < self->s[i].count; j++) {
            *sp++ = stride;
        }
        p += QW_6128(self->s[i].count * 2) * 2;
        int hdr = self->s[i].count + 2;
        int a = base + hdr;
        int b = a + self->s[i].num;
        int c = b + self->s[i].num;
        p[0] = 0x5050505020000000;
        p[1] = VifCode_6128(b, (self->s[i].num << 16) | 0x8000, 0x75);
        p += 2;
        char* pos = (char*)p;
        p += QW_6128(self->s[i].num * 4) * 2;
        p[0] = 0x4040404020000000;
        p[1] = VifCode_6128(a, (self->s[i].num << 16) | 0x8000, 0x79);
        p += 2;
        char* col = (char*)p;
        p += QW_6128(self->s[i].num * 6) * 2;
        p[0] = (unsigned long)0x1000101 << 32;
        p[1] = VifCode_6128(c, (self->s[i].num << 16) | 0x8000, 0x6F);
        p += 2;
        char* idx = (char*)p;
        p += QW_6128(self->s[i].num * 2) * 2;
        if (i == 0) {
            p[0] = 0;
            p[1] = (unsigned long)(prog0 | 0x14000000) << 32;
            p += 2;
        } else {
            p[0] = 0;
            p[1] = (unsigned long)(prog1 | 0x14000000) << 32;
            p += 2;
        }
        for (int j = 0; j < self->s[i].count; j++) {
            recs[r].stride = stride;
            recs[r].col = col + j * stride * 6;
            recs[r].pos = pos + j * stride * 4;
            recs[r].idx = idx + j * stride * 2;
            r++;
        }
    }
    p[0] = 0x60000001;
    p[1] = 0;
    p[2] = 0;
    p[3] = (unsigned long)0x1000101 << 32;
}
