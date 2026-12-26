// PORT: 64-bit `long` (8 bytes on EE); use int64_t off-PS2.
struct T4_25F0 {
    unsigned int a : 8;
    unsigned int b : 8;
    unsigned int c : 16;
};
struct E16_25F0 { int w0; int w4; int w8; int wC; };
struct V_25F0 {
    unsigned char b0;
    unsigned char b1;
    unsigned char b2;
    char pad3;
    unsigned char b4;
    char pad5[0xC - 5];
    signed char bC;
    signed char bD;
    signed char bE;
    char padF[0x14 - 0xF];
    signed char b14;
    signed char b15;
    signed char b16;
    char pad17[0x1C - 0x17];
    signed char b1C;
    signed char b1D;
    char pad1E[2];
    unsigned int lo : 4;
    int ch : 5;
    unsigned int mid : 5;
    unsigned int n : 5;
    unsigned int hi : 13;
    int w24;
    char pad28[0x2C - 0x28];
    short h2C;
    signed char b2E;
    unsigned char b2F;
    char pad30[4];
    struct T4_25F0 t34;
    struct T4_25F0 t38;
    struct T4_25F0 t3C;
    char pad40[0x54 - 0x40];
    int w54;
    int w58;
    char name[0x80];
    char tag[0x20];
    struct E16_25F0 *ents;
    int w100;
    char pad104[0x110 - 0x104];
};
struct G_25F0 {
    char pad0[0x2C];
    unsigned char b2C;
    char pad2D[0x58 - 0x2D];
    struct V_25F0 *voices[32];
};
extern unsigned char D_0044F42C_25F0 __asm__("PATHI_initializedFlag");
extern unsigned char D_0044F42E_25F0 __asm__("PATHI_masterLevel");
extern int D_0044F430_25F0 __asm__("PATHI_selectedId");
extern struct G_25F0 *D_0044F420_25F0 __asm__("PATHI_selectedPlayer");
extern char D_00495B90_25F0[] __asm__("D_00495B90");
extern int f5450_25F0(int) __asm__("func_003D5450");
extern int f4BB0_25F0(unsigned int) __asm__("func_003D4BB0");
extern int f5330_25F0(unsigned int) __asm__("func_003D5330");
extern void f6210_25F0(void *, int, int) __asm__("func_00416210");
extern char *strcpy_25F0(char *, char *) __asm__("strcpy");
extern int strlen_25F0(char *) __asm__("strlen");
extern int sprintf_25F0(char *, char *, ...) __asm__("sprintf");
extern void fAE048_25F0(void *, void *) __asm__("func_002AE048");
extern int fAE4C0_25F0(char *, int, int, int, char *, int) __asm__("func_002AE4C0");
extern char func_003D54C8_25F0[] __asm__("func_003D54C8");
extern char func_003D54E8_25F0[] __asm__("func_003D54E8");

int PATH_openVoice(int id, char *name, int rate, void *playOpts, int n, int a5, void *mem, int size) {
    unsigned int mask = id;
    int a3 = (int)playOpts;
    char *buf = mem;
    struct V_25F0 *v;
    struct T4_25F0 t;
    struct T4_25F0 u;
    unsigned int hi;
    char *p;
    unsigned char *q;
    int ret;
    int i;
    int j;
    int c;

    i = 0;
    q = (unsigned char *)buf;
    if (D_0044F42C_25F0 == 0 || D_0044F430_25F0 != 0 || f5450_25F0(-1) == 0) {
        return -18;
    }
    while ((unsigned int)i < 24 && ((((int)((long)(int)mask >> i)) ^ 1) & 1)) {
        i++;
    }
    hi = mask & 0xFF000000;
    f4BB0_25F0(mask & hi);
    if (D_0044F420_25F0->voices[i] != 0) {
        ret = -13;
        goto done;
    }
    v = (struct V_25F0 *)buf;
    f6210_25F0(v, 0, 0x110);
    buf += 0x110;
    v->ents = (struct E16_25F0 *)buf;
    buf += n * 16;
    buf += 16 - (buf - (char *)q) % 16;
    size -= buf - (char *)q;
    f6210_25F0(v->ents, 0, n * 16);
    for (j = 0; j < n; j++) {
        v->ents[j].wC = -1;
    }
    v->b0 = i;
    u = t;
    u.a = 0xFF;
    u.b = 0;
    u.c = 0xFFFF;
    v->b1 = D_0044F420_25F0->b2C;
    v->b2 = 0;
    v->b4 = D_0044F42E_25F0;
    v->t34 = u;
    v->w24 = (unsigned short)rate;
    v->t34.a = 0x7F;
    v->t3C = u;
    v->b2E = -1;
    v->w100 = 2;
    v->bD = v->bC = v->bE = -1;
    v->b15 = v->b14 = v->b16 = -1;
    v->b1D = v->b1C = -1;
    v->h2C = -1;
    v->n = (unsigned char)n;
    if (rate < 50) {
        v->b2F = 1;
    } else {
        v->ch = -1;
    }
    v->t38 = u;
    strcpy_25F0(v->name, name);
    for (q = (unsigned char *)name + strlen_25F0(name); q >= (unsigned char *)name; q--) {
        if (*q == '\\' || *q == '/' || *q == ':') {
            break;
        }
    }
    j = 0;
    while (j < 4 && (int)(((long)hi >> (j + 28)) & 1) == 0) {
        j++;
    }
    sprintf_25F0(v->tag, D_00495B90_25F0, j + 1, (char *)q + 1);
    c = 'a';
    for (q = (unsigned char *)v->tag + 1; q < (unsigned char *)&v->ents; q++) {
        c = (c != 0 && *q != 0) ? (*q | 0x20) : 0;
        if ((unsigned int)(c - 'a') < 26) {
            continue;
        }
        if ((unsigned int)(c - '0') < 10) {
            continue;
        }
        c = 0;
        if (q >= (unsigned char *)v->tag + 12) {
            *q = 0;
            break;
        }
        *q = ' ';
    }
    D_0044F420_25F0->voices[i] = v;
    if (f5330_25F0(0x0F000000) == 1) {
        fAE048_25F0(func_003D54C8_25F0, func_003D54E8_25F0);
    }
    v->tag[11] = 0;
    v->w54 = fAE4C0_25F0(v->tag, a3, n, a5, buf, size);
    if (v->w54 < 0) {
        D_0044F420_25F0->voices[i] = 0;
        ret = v->w54;
    } else {
        v->w58 = -1;
        ret = 0;
    }
done:
    D_0044F430_25F0 = 0;
    D_0044F420_25F0 = 0;
    return ret;
}
