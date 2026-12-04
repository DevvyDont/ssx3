// PORT: 64-bit double soft-float helpers called directly (EE has no double FPU).
struct E_41A8 {
    short h0;
    unsigned short h2;
    unsigned int w4;
    unsigned int w8;
    unsigned int wC;
};
struct T_41A8 { int a; unsigned int len; };
struct G_41A8 {
    int f0;
    char pad4[0x34 - 0x4];
    char *hdr;
    short *idx;
    char pad3C[0x50 - 0x3C];
    struct T_41A8 *tab;
    char pad54[0x58 - 0x54];
    int a58[1];
};
struct R_41A8 { int f0; unsigned int f4; int f8; int fC; };
struct V_41A8 {
    char pad0[0x4];
    signed char f4;
    char pad5[0x20 - 0x5];
    unsigned int lo : 4;
    int ch : 5;
    unsigned int b9 : 5;
    unsigned int count : 5;
    unsigned int idx : 5;
    unsigned int hi : 8;
    char pad24[0x2F - 0x24];
    unsigned char f2F;
    struct E_41A8 *f30;
    signed char f34;
    char pad35;
    short h36;
    char pad38[0x40 - 0x38];
    unsigned int f40;
    unsigned int f44;
    int f48;
    int f4C;
    char pad50[0x54 - 0x50];
    int f54;
    int f58;
    char f5C[0xFC - 0x5C];
    struct R_41A8 *fFC;
    char pad100[0x10C - 0x100];
    unsigned int f10C;
};
struct B_41A8 { int f0; int f4; int f8; int fC; int f10; int f14; int f18; int f1C; };
struct S_41A8 { int a0; int a4; int a8; int ac; unsigned int a10; int a14; int a18; int a1c; };

extern struct G_41A8 *D_0044F420_41A8 __asm__("PATHI_selectedPlayer");
extern unsigned int D_0044F438_41A8 __asm__("PATHI_tick");
extern unsigned int D_0044F79C_41A8 __asm__("D_0044F79C");
extern int func_002AE7A8_41A8(int, int, void *, int, unsigned int, signed char, int, int) __asm__("func_002AE7A8");
extern int func_002AEAA8_41A8(int, unsigned int) __asm__("func_002AEAA8");
extern int func_002AF428_41A8(int) __asm__("func_002AF428");
extern int func_003D32B8_41A8(int, struct S_41A8 *) __asm__("func_003D32B8");
extern int func_003D3658_41A8(struct E_41A8 *, int, struct B_41A8 *) __asm__("func_003D3658");
extern double litodp_41A8(int) __asm__("litodp");
extern double func_00411FD8_41A8(double, double) __asm__("func_00411FD8");
extern int dptoli_41A8(double) __asm__("dptoli");

static __inline__ struct E_41A8 *ent_41A8(int i) {
    return (struct E_41A8 *)(D_0044F420_41A8->hdr + D_0044F420_41A8->idx[i] * 4);
}

static __inline__ void info_41A8(int h, struct S_41A8 *p) {
    if (func_003D32B8_41A8(h, p) < 0) {
        p->a4 = 0;
        p->a10 = 0xFFFFFFFF;
    }
}

static __inline__ int get_41A8(struct T_41A8 *tab, int i) {
    return *(int *)((char *)tab + i * 8);
}

static __inline__ int start_41A8(int i) {
    int v = 0;
    short t;
    if (i < 0) return 0;
    if (i >= *(unsigned short *)(D_0044F420_41A8->hdr + 0x12)) return 0;
    t = ent_41A8(i)->h0;
    if (t > 0) {
        v = get_41A8(D_0044F420_41A8->tab, t - 1);
    }
    return v;
}

int func_003D41A8(struct V_41A8 *a) {
    struct B_41A8 buf;
    struct S_41A8 s;
    int chv;
    int fired;
    int prev;
    int pan;
    int x;
    int sum;
    int r;
    int start;
    int vol;
    int restart;
    int prog;
    unsigned int i;
    unsigned int m;
    struct E_41A8 *e;
    struct R_41A8 *rec;

    prev = 0;
    vol = 0;
    restart = 0;
    prog = 0;
    fired = 0;
    if (D_0044F420_41A8->f0 >= 0) {
        prev = D_0044F420_41A8->a58[D_0044F420_41A8->f0];
    }
    sum = 0;
    if (a->h36 >= 0) {
        for (i = 0; i < a->count; i++) {
            r = func_002AEAA8_41A8(a->f54, i);
            if (r >= 0) {
                sum += r;
            }
        }
        e = ent_41A8(a->h36);
        if (a->f2F == 0) {
            if (sum <= 0) {
                restart = -1;
                if (a->f4C == 0) {
                    a->f4C = D_0044F438_41A8;
                }
            }
            a->ch = -1;
        } else if (a->ch <= 0) {
            prog = 1;
            vol = a->ch = func_003D3658_41A8(e, prev, &buf);
            if (a->ch <= 0) {
                a->ch = 1;
            }
        }
        chv = a->ch;
        pan = dptoli_41A8(func_00411FD8_41A8(func_00411FD8_41A8(litodp_41A8(a->f4), 0.01), litodp_41A8(a->f34)));
        if (pan < 0) {
            pan = func_002AF428_41A8(a->f54);
        }
        a->f30 = ent_41A8(e->w8 >> 20);
        a->f40 = a->f44 = D_0044F420_41A8->tab[e->h0 - 1].len;
        start = start_41A8(a->h36);
        if (a->f2F != 0) {
            if (prev != 0 && prev != (int)a
                && ((m = a->f30->w8 & 0x300) == 0x100 || m == 0x200 || m == 0x300)) {
                if (e->w4 & 0xF00000) {
                    a->f44 /= (e->w4 >> 20) & 0xF;
                }
                if (e->w4 & 0xF000000) {
                    a->f40 /= ((e->w4 >> 24) & 0xF) * ((e->w4 >> 20) & 0xF);
                }
                if (prog == 0) {
                    if (a->f10C != 0) {
                        if (a->f10C >= D_0044F438_41A8 + 5) {
                            return -9999;
                        }
                        a->f10C = 0;
                        info_41A8(prev, &s);
                        x = s.a10;
                        if (s.a4 / 2 >= x) {
                            x = s.a10 + s.a4;
                        }
                        a->f48 = x + D_0044F438_41A8;
                    } else {
                        info_41A8(prev, &s);
                        x = s.a10;
                        if ((int)a->f40 / 2 >= x) {
                            x += s.a4;
                        }
                        a->f48 = D_0044F438_41A8 + x;
                    }
                } else {
                    m = a->f30->w8 & 0x300;
                    if (m == 0x100 || m == 0x300) {
                        a->f48 = 0;
                        x = buf.f10;
                        a->f10C = x + D_0044F438_41A8;
                        a->f10C -= a->f10C % 10;
                        return -9999;
                    } else if (m == 0x200) {
                        if (vol < 0) {
                            vol = -vol;
                            x = buf.f10 + vol * buf.f4;
                        } else {
                            x = buf.f10;
                        }
                        a->f48 = D_0044F438_41A8 + x;
                    }
                }
                if (D_0044F438_41A8 - D_0044F79C_41A8 >= a->f40 >> 1) {
                    fired = 1;
                    a->f58 = func_002AE7A8_41A8(a->f54, restart, a->f5C, start, a->f40, pan, a->ch, 0);
                    D_0044F79C_41A8 = D_0044F438_41A8;
                }
            } else {
                a->f48 = 0;
                a->f58 = func_002AE7A8_41A8(a->f54, restart, a->f5C, start, a->f40, pan, a->ch, 0);
            }
            a->f4C = 0;
            if (fired != 0) {
                if (!(a->ch++ < (int)(((e->w4 >> 24) & 0xF) * ((e->w4 >> 20) & 0xF)) && (e->wC & 2))) {
                    a->ch = 0;
                }
            }
        } else {
            a->f58 = func_002AE7A8_41A8(a->f54, restart, a->f5C, start, a->f40, pan, a->ch, 0);
        }
        if (a->f58 >= 0) {
            unsigned int n;
            rec = &a->fFC[a->idx];
            e = ent_41A8(a->h36);
            rec->fC = a->f58;
            rec->f0 = a->h36;
            rec->f4 = D_0044F420_41A8->tab[e->h0 - 1].len;
            rec->f8 = chv;
            a->idx++;
            if (a->idx >= (n = a->count)) {
                a->idx = 0;
            }
        }
    } else {
        a->f58 = -1;
        a->ch = 0;
        a->h36 = -1;
        a->f30 = 0;
        return 0;
    }
    return a->f58;
}
