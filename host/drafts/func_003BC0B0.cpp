struct G_C0B0 {
    char pad0[0x47];
    unsigned char n;
};
struct Ang_C0B0 { unsigned short a[6]; };
extern struct G_C0B0 D_0050A8E8_C0B0 __asm__("sndgs");
extern struct Ang_C0B0 D_0050A954_C0B0[] __asm__("D_0050A954");
extern char *D_0050AC30_C0B0 __asm__("sndaztospkr_buf");
extern char *D_0050AC38_C0B0[] __asm__("sndaztospkr");
extern void f58A0_C0B0(void) __asm__("func_003B58A0");
extern void f58D8_C0B0(void) __asm__("func_003B58D8");
extern char *f5C60_C0B0(int) __asm__("func_003B5C60");
extern void fC000_C0B0(float *, int, int, int) __asm__("func_003BC000");

// PORT: cvt.w.s + mfc1 asm helper (float->int, truncating); (int)f off-PS2.
static __inline__ int ftoi_C0B0(float f) {
    int i;
    float t;
// host/drafts: the PS2 branch (#if EE_INLINE_ASM) is not vendored; the harness draft has it
    i = (int)f;     /* cvt.w.s truncates toward zero */
    (void)t;
    return i;
}

void func_003BC0B0(void) {
    float g[2];
    struct Ang_C0B0 *t;
    float x;
    float r;
    int i;
    int k;
    int pos;
    int full;

    full = 0xFFFF;
    f58A0_C0B0();
    D_0050AC30_C0B0 = f5C60_C0B0(D_0050A8E8_C0B0.n << 8);
    f58D8_C0B0();
    for (k = 0; k < D_0050A8E8_C0B0.n; k++) {
        D_0050AC38_C0B0[k] = D_0050AC30_C0B0 + k * 0x100;
    }
    for (i = 0; i < 0x100; i++) {
        pos = i << 8;
        if (D_0050A8E8_C0B0.n == 1) {
            D_0050AC38_C0B0[0][i] = 0x7F;
            continue;
        }
        for (k = 0; k < D_0050A8E8_C0B0.n; k++) {
            D_0050AC38_C0B0[k][i] = 0;
        }
        t = &D_0050A954_C0B0[D_0050A8E8_C0B0.n];
        if (pos <= t->a[0]) {
            if (D_0050A8E8_C0B0.n >= 5) {
                fC000_C0B0(g, t->a[0], t->a[1], pos);
                x = g[0] * 65535.0f;
                r = 0.5f;
                if (x < 0.0f) {
                    r = -0.5f;
                }
                r += x;
                D_0050AC38_C0B0[0][i] = ftoi_C0B0(r) >> 8;
                x = g[1] * 65535.0f;
                r = 0.5f;
                if (x < 0.0f) {
                    r = -0.5f;
                }
                r += x;
                D_0050AC38_C0B0[1][i] = ftoi_C0B0(r) >> 8;
            } else {
                fC000_C0B0(g, t->a[0], *(t->a + D_0050A8E8_C0B0.n - 1) - full, pos);
                x = g[0] * 65535.0f;
                r = 0.5f;
                if (x < 0.0f) {
                    r = -0.5f;
                }
                r += x;
                D_0050AC38_C0B0[0][i] = ftoi_C0B0(r) >> 8;
                x = g[1] * 65535.0f;
                r = 0.5f;
                if (x < 0.0f) {
                    r = -0.5f;
                }
                r += x;
                D_0050AC38_C0B0[D_0050A8E8_C0B0.n - 1][i] = ftoi_C0B0(r) >> 8;
            }
        } else if (pos >= *(t->a + D_0050A8E8_C0B0.n - 1)) {
            fC000_C0B0(g, t->a[0], *(t->a + D_0050A8E8_C0B0.n - 1) - full, pos - full);
            x = g[0] * 65535.0f;
            r = 0.5f;
            if (x < 0.0f) {
                r = -0.5f;
            }
            r += x;
            D_0050AC38_C0B0[0][i] = ftoi_C0B0(r) >> 8;
            x = g[1] * 65535.0f;
            r = 0.5f;
            if (x < 0.0f) {
                r = -0.5f;
            }
            r += x;
            D_0050AC38_C0B0[D_0050A8E8_C0B0.n - 1][i] = ftoi_C0B0(r) >> 8;
        } else {
            for (k = 0; k < D_0050A8E8_C0B0.n; k++) {
                if (t->a[k] <= pos && pos <= t->a[k + 1]) {
                    fC000_C0B0(g, t->a[k], t->a[k + 1], pos);
                    x = g[0] * 65535.0f;
                    r = 0.5f;
                    if (x < 0.0f) {
                        r = -0.5f;
                    }
                    r += x;
                    D_0050AC38_C0B0[k][i] = ftoi_C0B0(r) >> 8;
                    x = g[1] * 65535.0f;
                    r = 0.5f;
                    if (x < 0.0f) {
                        r = -0.5f;
                    }
                    r += x;
                    D_0050AC38_C0B0[k + 1][i] = ftoi_C0B0(r) >> 8;
                }
            }
        }
    }
}
