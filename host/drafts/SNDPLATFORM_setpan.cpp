/* per-voice speaker gain setup (mono / stereo / surround pan tables) */
struct Voice_38E0 {
    char pad0[4];
    short ch[6];
    char pad10[0xC];
    unsigned short f1C;
    char pad1E[5];
    unsigned char n23;
    unsigned short f24;
    char pad26[0x50 - 0x26];
    unsigned short f50[6];
    char pad5C[0x8C - 0x5C];
};
struct Spk_38E0 {
    float g[7];
    short s1C;
    short s1E;
};
struct G_38E0 {
    char pad0[0x47];
    unsigned char f47;
    unsigned char f48;
    char pad49[0x1F0 - 0x49];
    struct Voice_38E0 *voices;
};
struct Pan_38E0 { short a; short b; };
extern struct G_38E0 D_0050A8E8_38E0 __asm__("sndgs");
extern struct Spk_38E0 D_0050BB98_38E0[] __asm__("D_0050BB98");
extern struct Pan_38E0 D_0050AB20_38E0[][6] __asm__("D_0050AB20");
extern void f_2A50_38E0(int) __asm__("func_003C2A50");
extern void f_3728_38E0(unsigned short, float *) __asm__("func_003C3728");
extern void f_3780_38E0(unsigned short, float *, float *, short, short) __asm__("func_003C3780");
extern void f_C4C0_38E0(int, float *) __asm__("func_003BC4C0");

/* host: the unit calls SNDPLATFORM_setpan before any declaration (an implicit `int SNDPLATFORM_setpan()` in C), so the
   definition takes the symbol through an asm label under another C name */
void SNDPLATFORM_setpan_def(int idx) __asm__("SNDPLATFORM_setpan");
void SNDPLATFORM_setpan_def(int idx) {
    float tmp[8];
    struct Voice_38E0 *v;
    struct Spk_38E0 *spk;
    int sel;
    int i;
    int j;
    int s;

    v = &D_0050A8E8_38E0.voices[idx];
    spk = &D_0050BB98_38E0[idx];
    sel = 0;
    if (D_0050A8E8_38E0.f47 == 1) {
        for (i = 0; i < v->n23; i++) {
            s = v->ch[i];
            D_0050BB98_38E0[s].g[1] = 0.70710682868957520f;
            D_0050BB98_38E0[s].g[0] = 0.70710682868957520f;
        }
        if (v->n23 == 6) {
            D_0050BB98_38E0[v->ch[5]].g[0] = 0.0f;
            D_0050BB98_38E0[v->ch[5]].g[1] = 0.0f;
        }
        f_2A50_38E0(idx);
        return;
    }
    if (v->n23 == 1) {
        if (D_0050A8E8_38E0.f48) {
            spk->g[D_0050A8E8_38E0.f47] = 0.0f;
        }
        if (v->f24 & 0x40) {
            f_3728_38E0(v->f1C, spk->g);
            f_3780_38E0(v->f1C, &spk->g[1], &spk->g[0], spk->s1C, spk->s1E);
            spk->s1C = spk->g[1] * 32767.0f;
            spk->s1E = spk->g[0] * 32767.0f;
        } else {
            f_C4C0_38E0(v->f1C, spk->g);
        }
        if (D_0050A8E8_38E0.f47 == 5 && (v->f24 & 8)) {
            f_C4C0_38E0((unsigned short)(v->f1C + 0x8000), tmp);
            spk->g[4] = tmp[2];
            spk->g[1] = tmp[3];
        }
    } else {
        if (D_0050A8E8_38E0.f47 == 5 && D_0050A8E8_38E0.f48 == 0) {
            if (v->n23 == 6) sel = 1;
        } else if (D_0050A8E8_38E0.f47 == 4) {
            if (v->n23 == 5 || v->n23 == 6) sel = 2;
        } else if (D_0050A8E8_38E0.f47 == 2) {
            if (v->f24 & 0x40) {
                sel = v->n23 == 6;
            } else if (v->n23 == 5 || v->n23 == 6) {
                sel = 3;
            } else if (v->n23 == 4) {
                sel = 5;
            }
        }
        for (i = 0; i < v->n23; i++) {
            if (i == 5 && D_0050A8E8_38E0.f48) {
                for (j = 0; j < D_0050A8E8_38E0.f47; j++) {
                    D_0050BB98_38E0[v->ch[i]].g[j] = 0.0f;
                }
                D_0050BB98_38E0[v->ch[i]].g[j] = 1.0f;
            } else if (v->f24 & 0x40) {
                f_3728_38E0(v->f50[i] + D_0050AB20_38E0[sel][i].a, D_0050BB98_38E0[v->ch[i]].g);
            } else {
                f_C4C0_38E0(v->f50[i] + D_0050AB20_38E0[sel][i].a, D_0050BB98_38E0[v->ch[i]].g);
                if (v->n23 >= 5 && i == 1 && D_0050A8E8_38E0.f47 == 5 && (v->f24 & 8)) {
                    f_C4C0_38E0(0x8000, tmp);
                    D_0050BB98_38E0[v->ch[i]].g[4] = tmp[2];
                    D_0050BB98_38E0[v->ch[i]].g[1] = tmp[3];
                }
            }
            if (D_0050A8E8_38E0.f47 + D_0050A8E8_38E0.f48) {
                j = 0;
                do {
                    D_0050BB98_38E0[v->ch[i]].g[j] =
                        D_0050BB98_38E0[v->ch[i]].g[j] * D_0050AB20_38E0[sel][i].b / 32767.0f;
                } while (++j < D_0050A8E8_38E0.f47 + D_0050A8E8_38E0.f48);
            }
            if (v->f24 & 0x40) {
                s = v->f50[i] + D_0050AB20_38E0[sel][i].a;
                if (s > 0x4000 && s < 0xC000) {
                    D_0050BB98_38E0[v->ch[i]].g[0] = -D_0050BB98_38E0[v->ch[i]].g[0];
                }
            }
        }
    }
    f_2A50_38E0(idx);
}
