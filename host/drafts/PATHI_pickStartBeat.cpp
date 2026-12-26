extern int func_003D32B8_3658(void *, void *) __asm__("func_003D32B8");
extern char *D_0044F420_3658[] __asm__("PATHI_selectedPlayer");
struct Q8_3658 { int a, b; };

unsigned int PATHI_pickStartBeat(char *a0, char *a1, char *a2) {
    char *g = D_0044F420_3658[0];
    char *e = *(char **)(g + 0x34) + *(short *)(*(char **)(g + 0x38) + (*(unsigned int *)(a0 + 8) >> 20) * 2) * 4;
    int k;
    unsigned int t6, sel, v, t2, t3;
    struct Q8_3658 s;
    if (a1 == 0 || *(int *)(a1 + 0x30) == 0) {
        return (*(unsigned int *)(e + 8) & 0x300) == 0;
    }
    k = func_003D32B8_3658(a1, a2);
    t6 = *(unsigned int *)(a0 + 4);
    s = *(struct Q8_3658 *)(*(char **)(D_0044F420_3658[0] + 0x50) + *(short *)a0 * 8 - 8);
    sel = *(unsigned int *)(e + 8) & 0x300;
    if (sel == 0x200) {
        v = ((t6 >> 20 & 0xF) * (t6 >> 24 & 0xF)) - (*(unsigned int *)(a2 + 0x18) / *(unsigned int *)(a2 + 4)) + 1;
    } else if (sel == 0x100) {
        t2 = *(unsigned int *)a2 & 0xF;
        t3 = ((unsigned int)(k + 1) % t2) + 1;
        v = t3 == 0 ? t2 : t3;
    } else {
        v = sel == 0x300;
    }
    return v;
}
