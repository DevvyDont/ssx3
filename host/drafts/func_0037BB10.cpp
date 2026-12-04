struct sPtTexFmtBB10 {
    char name[0x88];        // 0x00
    int w;                  // 0x88
    int h;                  // 0x8C
    int field_0x90;         // 0x90
    int fmt;                // 0x94
    int field_0x98;         // 0x98
    int pad_0x9C[2];
};

extern sPtTexFmtBB10 D_0044B440[];
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int func_0037BC40(void* self, int w, int h, int a3, int fmt, int a5);
// PORT: explicit SN soft-float float->double (the varargs promotion); on PC pass the float directly.
extern "C" double fptodp(float f);

// Host: the unit declares it on cPS2GraphicsMan (NumDisplayModes 0x59C4, DisplayModes 0x59CC: the draft's fmtCount
// and fmts); the table's 0xA4-byte records are tDisplayMode's.
extern "C" void func_0037BB10(cPS2GraphicsMan* self)
{
    self->NumDisplayModes = 8;
    self->DisplayModes = (tDisplayMode*)D_0044B440;
    for (int i = 0; i < self->NumDisplayModes; i++) {
        int bpp;
        if (D_0044B440[i].fmt != 2) {
            bpp = 32;
            if (D_0044B440[i].fmt == 1) bpp = 24;
        } else {
            bpp = 16;
        }
        sprintf(D_0044B440[i].name, "%dx%dx%d (%.2fk)", D_0044B440[i].w, D_0044B440[i].h, bpp,
                fptodp((float)(func_0037BC40(self, D_0044B440[i].w, D_0044B440[i].h, D_0044B440[i].field_0x90,
                                                    D_0044B440[i].fmt, D_0044B440[i].field_0x98) << 8) * 0.0009765625f));
    }
}
