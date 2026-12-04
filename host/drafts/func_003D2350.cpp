struct H_2350 {
    int magic;
    unsigned char ver;
    char pad5[7];
    unsigned char id;
    unsigned char nD;
    unsigned char padE;
    unsigned char nF;
    unsigned char n10;
    unsigned char pad11;
    unsigned short n12;
    char pad14[0xC];
    short data[1];
};
struct S16_2350 { int w[4]; };
struct E_2350 {
    char pad0[0x30];
    int mask;
    struct H_2350 *hdr;
    char pad38[0x928 - 0x38];
};
struct G_2350 {
    char pad0[0xC];
    int c;
    int d;
    int e;
    int f;
    char pad1C[0x34 - 0x1C];
    struct H_2350 *hdr;
    short *a;
    short *b;
    short *c40;
    int d44;
    int e48;
    int *f4C;
    int *g50;
    char *h54;
    char pad58[0xDC - 0x58];
    int arr[16];
};
extern unsigned char D_0044F42C_2350 __asm__("PATHI_initializedFlag");
extern int D_0044F430_2350 __asm__("PATHI_selectedId");
extern struct G_2350 *D_0044F420_2350 __asm__("PATHI_selectedPlayer");
extern struct E_2350 D_00517610_2350[4] __asm__("PATHI_players");
extern void f_2290_2350(void) __asm__("func_003D2290");
extern int f_4BB0_2350(int) __asm__("func_003D4BB0");
extern void memset_2350(void *, int, int) __asm__("func_00416210");

int func_003D2350(struct H_2350 *hdr) {
    int ret;
    int slot;
    int id;
    int cnt;
    int i;
    int j;
    struct E_2350 *e;
    struct G_2350 *g;
    char *h;
    char *t;
    int c;
    int x;

    ret = -1;
    slot = 4;
    if (D_0044F42C_2350 == 0) {
        f_2290_2350();
    }
    if (D_0044F430_2350 != 0) {
        return -18;
    }
    id = hdr->id;
    cnt = 0;
    for (i = 0; i < 4; i++) {
        if (D_00517610_2350[i].hdr == 0) {
            if (slot == 4) {
                slot = i;
            }
        } else if (D_00517610_2350[i].hdr->id == id) {
            cnt++;
        }
    }
    if (slot < 4 && hdr->magic == 0x50464478 && hdr->ver == 4) {
        memset_2350(&D_00517610_2350[slot], 0, 0x928);
        D_00517610_2350[slot].hdr = hdr;
        D_00517610_2350[slot].mask = (0x10000000 << cnt) | (0x01000000 << id);
        f_4BB0_2350(D_00517610_2350[slot].mask);
        g = D_0044F420_2350;
        h = (char *)g->hdr;
        g->a = g->hdr->data;
        g->b = g->a + g->hdr->n12;
        t = h + g->a[g->hdr->n12 - 1] * 4;
        x = (int)t + ((*(unsigned int *)(t + 4) >> 10) & 0x7C) + 0x13;
        g->c40 = (short *)(x & ~3);
        g->d44 = ((int)g->c40 + g->hdr->nF * 2 + 3) & ~3;
        t = h + g->c40[g->hdr->nF - 1] * 4;
        t += (*(unsigned short *)(t + 0xE) & 0x3F) * 16 + 16;
        x = ((int)t + 3) & ~3;
        g->e48 = x;
        g->f4C = (int *)(h + ((int *)x)[g->hdr->n10] * 4);
        g->g50 = g->f4C + g->hdr->nD + 1;
        g->h54 = h + g->f4C[g->hdr->nD] * 4;
        for (j = 15; j >= 0; j--) {
            g->arr[j] = 0;
        }
        D_0044F420_2350->c = 50;
        D_0044F420_2350->d = 10;
        D_0044F420_2350->e = 1000;
        D_0044F420_2350->f = 1;
        ret = id;
    }
    D_0044F430_2350 = 0;
    D_0044F420_2350 = 0;
    return ret;
}
