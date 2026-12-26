/* PATHI event runner: applies one path event to every voice its mask selects. */
struct Ev_FC30 {                    /* 16-byte path event */
    int mask;                       /* 0x0: group byte | voice bits */
    int f4;
    unsigned int flags;             /* 0x8: byte 9 = action */
    union {
        int w;
        struct { short lo; short hi; } s;
        struct {
            unsigned int lo : 4;
            unsigned int sel : 4;
            unsigned int pad : 4;
            unsigned int id : 12;
            unsigned int top : 8;
        } b;
    } data;                         /* 0xC */
};

struct Hdr_FC30 {                   /* sPathEvent header */
    unsigned int f0;
    unsigned int f4;
    unsigned int f8;
    unsigned int lo : 16;
    unsigned int cnt : 6;
    unsigned int idx : 6;
    unsigned int hi : 4;
    struct Ev_FC30 ev[1];
};

struct V_FC30 {                     /* 0x110 voice (sPathVoice) */
    char pad00;
    unsigned char f01;
    char pad02;
    unsigned char f03;
    signed char f04;
    char pad05[0x2F - 0x5];
    unsigned char f2F;
    unsigned int *f30;
    signed char f34;
    char pad35;
    short f36;
    char pad38[0x4C - 0x38];
    unsigned int f4C;
    char pad50[0x54 - 0x50];
    int f54;
    char pad58[0x100 - 0x58];
    int f100;
    char pad104[0x110 - 0x104];
};

struct Ramp_FC30 { int dur; int mode; };

struct G_FC30 {                     /* sPath */
    int f00;
    unsigned int f04;
    int f08;
    unsigned int f0C;
    unsigned int f10;
    struct Ramp_FC30 f14[3];
    char pad2C[0x30 - 0x2C];
    unsigned int f30;
    unsigned int *f34;
    short *f38;
    short *f3C;
    short *f40;
    char pad44[0xBC - 0x44];
    short fBC[16];
    char padDC[0x91C - 0xDC];
    int f91C;
};

extern struct G_FC30 *D_0044F420_FC30 __asm__("PATHI_selectedPlayer");
extern unsigned int D_0044F438_FC30 __asm__("PATHI_tick");
extern int D_0044F43C_FC30 __asm__("PATHI_debugFlags");

extern struct V_FC30 *f_5290_FC30(unsigned int) __asm__("func_003D5290");
extern int func_002AEC28_FC30(int) __asm__("func_002AEC28");
extern int f_32B8_FC30(struct V_FC30 *, int *) __asm__("func_003D32B8");
extern void f_1658_FC30(const char *, int) __asm__("func_003D1658");
extern int func_002AF838_FC30(int) __asm__("func_002AF838");
extern int f_0CC8_FC30(struct V_FC30 *) __asm__("func_003D0CC8");
extern int f_3900_FC30(int, int, int) __asm__("func_003D3900");
extern int f_41A8_FC30(struct V_FC30 *) __asm__("PATHI_queueNode");
extern int func_002AF7A0_FC30(int, int) __asm__("func_002AF7A0");
extern void f_6378_FC30(struct V_FC30 *, int, int) __asm__("func_003D6378");
extern void f_63F8_FC30(struct V_FC30 *, int, int) __asm__("func_003D63F8");
extern void f_6448_FC30(struct V_FC30 *, int, int) __asm__("func_003D6448");
extern int func_002AF4E0_FC30(int, int, int) __asm__("func_002AF4E0");
extern int func_002AF580_FC30(int, int) __asm__("func_002AF580");
extern unsigned int f_copy_FC30(void *) __asm__("PATHI_copyevent");
extern int f_1F80_FC30(unsigned int, unsigned int) __asm__("func_003D1F80");
extern void f_2218_FC30(void) __asm__("func_003D2218");
extern void f_21C0_FC30(unsigned int *, int) __asm__("func_003D21C0");
extern void f_62C8_FC30(struct V_FC30 *, int) __asm__("func_003D62C8");
extern int func_002AF480_FC30(int) __asm__("func_002AF480");
extern int func_002AF4B0_FC30(int) __asm__("func_002AF4B0");
extern void f_0C20_FC30(struct Ev_FC30 *, struct Ev_FC30 *) __asm__("func_003D0C20");
extern void f_0B78_FC30(struct Ev_FC30 *, int, struct Ev_FC30 *) __asm__("func_003D0B78");

#define DONE_FC30 0x4000000

#define CMP_FC30(val)                                               \
    switch ((p->flags >> 23) & 7) {                                 \
    case 0: p->flags |= DONE_FC30; break;                           \
    case 1: if (d == (val)) p->flags |= DONE_FC30; break;           \
    case 2: if (d != (val)) p->flags |= DONE_FC30; break;           \
    case 3: if (d < (val)) p->flags |= DONE_FC30; break;            \
    case 4: if (d > (val)) p->flags |= DONE_FC30; break;            \
    case 5: if (d <= (val)) p->flags |= DONE_FC30; break;           \
    case 6: if (d >= (val)) p->flags |= DONE_FC30; break;           \
    }

int PATHI_executeEvent(PATHEVENT *event, PATHITEM *item) {
    struct Hdr_FC30 *e = (struct Hdr_FC30 *)event;
    struct Ev_FC30 *p = (struct Ev_FC30 *)item;
    struct V_FC30 saved;
    int info[8];
    int i;
    int d;
    int bit;
    unsigned int id;
    int n91C;
    int res;
    struct V_FC30 *v;
    unsigned int *node;
    int nodeIx;
    int grp;
    short cur;
    unsigned int k;
    int st;
    int val;
    int cv;
    unsigned int ev;

    d = p->data.w;
    n91C = D_0044F420_FC30->f91C;
    res = 0;
    for (i = 0; i < 24; i++) {
        bit = 1;
        bit <<= i;
        if (!(p->mask & bit)) continue;
        id = 0xFF000000 & p->mask;
        v = f_5290_FC30((id & D_0044F420_FC30->f30) | bit);
        if (v == 0) continue;
        switch ((unsigned int)((unsigned char *)p)[9]) {
        case 2:
            if (D_0044F438_FC30 - e->f8 < d) break;
            p->flags |= DONE_FC30;
            break;
        case 3:
            func_002AEC28_FC30(v->f54);
            if (f_32B8_FC30(v, info) < 0) break;
            ((char *)p)[9] = 2;
            switch (((unsigned int)p->data.w >> 4) & 0xF) {
            case 0:
                p->data.w = info[4];
                break;
            case 1:
                p->data.w = info[5];
                break;
            case 2:
                p->data.w = info[6];
                break;
            case 3:
                {
                struct G_FC30 *g = D_0044F420_FC30;
                node = g->f34 + g->f38[v->f36];
                }
                if (p->data.b.lo == 0) {
                    p->data.b.id = node[2] >> 20;
                    p->data.b.lo = 1;
                }
                if (p->data.b.id != node[2] >> 20) {
                    ((char *)p)[9] = 2;
                    p->data.w = info[6];
                    e->f8 = D_0044F438_FC30;
                } else {
                    ((char *)p)[9] = 3;
                }
                break;
            }
            break;
        case 4:
            saved = *v;
            nodeIx = (short)d;
            grp = (d << 8) >> 24;
            if (nodeIx >= -31 && nodeIx <= -16) {
                nodeIx = D_0044F420_FC30->fBC[-nodeIx & 0xF];
            }
            if (grp <= -16 && nodeIx >= -31) {
                grp = D_0044F420_FC30->fBC[-grp & 0xF];
            }
            if (nodeIx < 0 || ((unsigned short *)D_0044F420_FC30->f34)[9] < nodeIx) {
                if (D_0044F43C_FC30 & 0x20) {
                    f_1658_FC30("PATHACTION_BRANCHTO got a bad node ID. A part was probably removed from an event... ID = %d, \n", nodeIx);
                }
                nodeIx = -1;
            } else if (nodeIx == -33) {
                nodeIx = v->f36;
            } else if (grp == -32) {
                grp = D_0044F420_FC30->f08;
            }
            if (grp >= 0) {
                for (k = 0; k < ((unsigned short *)D_0044F420_FC30->f34)[9]; k++) {
                    node = D_0044F420_FC30->f34 + D_0044F420_FC30->f38[k];
                    if (((node[0] >> 21) & 0x3F) == grp && *(short *)node == 0) {
                        if (--nodeIx == 0) {
                            nodeIx = k;
                            break;
                        }
                    }
                }
                if (k >= ((unsigned short *)D_0044F420_FC30->f34)[9]) nodeIx = -1;
            }
            cur = v->f36;
            if (d & 0x1000000) {
                func_002AF838_FC30(v->f54);
            } else if (v->f4C != 0 && v->f2F == 0) {
                f_0CC8_FC30(v);
                if (v->f100 != 2 && v->f100 != 5) res = -9999;
            }
            if (res != -9999) {
                v->f36 = f_3900_FC30(cur, nodeIx, v->f01);
                res = f_41A8_FC30(v);
            }
            if (res >= 0) {
                p->flags |= DONE_FC30;
            } else if (res != -9999) {
                D_0044F420_FC30->f91C = n91C;
                *v = saved;
            }
            break;
        case 5:
            val = d & 1;
            func_002AF7A0_FC30(v->f54, val);
            v->f03 = val;
            p->flags |= DONE_FC30;
            break;
        case 6:
            {
            struct G_FC30 *g = D_0044F420_FC30;
            int mode = (d << 17) >> 25;
            g->f14[0].mode = mode;
            g->f14[0].dur = (unsigned int)d >> 16;
            f_6378_FC30(v, (signed char)d, mode);
            }
            p->flags |= DONE_FC30;
            break;
        case 11:
            {
            struct G_FC30 *g = D_0044F420_FC30;
            int mode = (d << 17) >> 25;
            g->f14[1].mode = mode;
            g->f14[1].dur = (unsigned int)d >> 16;
            f_63F8_FC30(v, (signed char)d, mode);
            }
            p->flags |= DONE_FC30;
            break;
        case 16:
            {
            struct G_FC30 *g = D_0044F420_FC30;
            int mode = (d << 17) >> 25;
            g->f14[2].mode = mode;
            g->f14[2].dur = (unsigned int)d >> 16;
            f_6448_FC30(v, (signed char)d, mode);
            }
            p->flags |= DONE_FC30;
            break;
        case 7:
            func_002AF4E0_FC30(v->f54, (signed char)d, (d << 16) >> 24);
            p->flags |= DONE_FC30;
            break;
        case 8:
            func_002AF580_FC30(v->f54, (signed char)d);
            p->flags |= DONE_FC30;
            break;
        case 12:
            {
            struct G_FC30 *g = D_0044F420_FC30;
            ev = f_copy_FC30(g->f34 + g->f40[(signed char)d]);
            }
            f_1F80_FC30(D_0044F420_FC30->f30, ev);
            p->flags |= DONE_FC30;
            break;
        case 13:
        case 14:
        case 15:
            if ((signed char)d == -1) {
                f_2218_FC30();
            } else {
                struct G_FC30 *g = D_0044F420_FC30;
                f_21C0_FC30(g->f34 + g->f40[(signed char)d], (d << 16) >> 24);
            }
            p->flags |= DONE_FC30;
            break;
        case 9:
            v->f34 = d;
            f_62C8_FC30(v, v->f04);
            p->flags |= DONE_FC30;
            break;
        case 10:
            if (((unsigned int)d << 8) >> 24 < 16) {
                if ((short)d == -33) {
                    d &= 0xFFFF0000;
                    d |= (unsigned short)v->f36;
                } else if ((short)d == -32) {
                    d &= 0xFFFF0000;
                    d |= (unsigned short)D_0044F420_FC30->f08;
                }
                D_0044F420_FC30->fBC[(d << 8) >> 24] = d;
            }
            p->flags |= DONE_FC30;
            break;
        case 1:
            switch ((p->flags >> 16) & 0xF) {
            case 1:
                st = f_0CC8_FC30(v);
                if (d == 5) {
                    if (st == 2) p->flags |= DONE_FC30;
                } else if (d == 6) {
                    p->flags = (p->flags & ~0xF0000) | 0x20000;
                    p->flags |= 0x400000;
                    p->flags |= DONE_FC30;
                    {
                    int cur36 = v->f36;
                    p->data.s.lo = cur36;
                    p->data.s.hi = 0;
                    }
                    break;
                }
                if (d == st) p->flags |= DONE_FC30;
                break;
            case 2:
                {
                struct G_FC30 *g = D_0044F420_FC30;
                node = g->f34 + g->f38[(short)d];
                }
                switch ((p->flags >> 23) & 7) {
                case 0:
                    p->flags |= DONE_FC30;
                    break;
                case 1:
                    switch (d >> 16) {
                    case 0:
                        if (v->f36 == (short)d) p->flags |= DONE_FC30;
                        break;
                    case 1:
                        if (node != 0 && *(short *)node == 0 && v->f30 != 0 &&
                            (node[2] & 0xFFF00000) == (v->f30[2] & 0xFFF00000)) p->flags |= DONE_FC30;
                        break;
                    case 2:
                        if (v->f30 != 0 && ((v->f30[0] >> 21) & 0x3F) == (short)d) p->flags |= DONE_FC30;
                        break;
                    }
                    break;
                case 2:
                    switch (d >> 16) {
                    case 0:
                        if (v->f36 != (short)d) p->flags |= DONE_FC30;
                        break;
                    case 1:
                        if (v->f30 != 0 && node != 0 && *(short *)node == 0 &&
                            (node[2] & 0xFFF00000) != (v->f30[2] & 0xFFF00000)) p->flags |= DONE_FC30;
                        break;
                    case 2:
                        if (v->f30 != 0 && ((v->f30[0] >> 21) & 0x3F) != (short)d) p->flags |= DONE_FC30;
                        break;
                    }
                    break;
                case 3:
                    switch (d >> 16) {
                    case 0:
                        if ((short)d < v->f36) p->flags |= DONE_FC30;
                        break;
                    case 1:
                        if (v->f30 != 0 && node != 0 && *(short *)node == 0 &&
                            node[2] >> 20 < v->f30[2] >> 20) p->flags |= DONE_FC30;
                        break;
                    case 2:
                        if (v->f30 != 0 && (short)d < ((v->f30[0] >> 21) & 0x3F)) p->flags |= DONE_FC30;
                        break;
                    }
                    break;
                case 4:
                    switch (d >> 16) {
                    case 0:
                        if ((short)d > v->f36) p->flags |= DONE_FC30;
                        break;
                    case 1:
                        if (v->f30 != 0 && node != 0 && *(short *)node == 0 &&
                            node[2] >> 20 > v->f30[2] >> 20) p->flags |= DONE_FC30;
                        break;
                    case 2:
                        if (v->f30 != 0 && (short)d > ((v->f30[0] >> 21) & 0x3F)) p->flags |= DONE_FC30;
                        break;
                    }
                    break;
                case 5:
                    switch (d >> 16) {
                    case 0:
                        if ((short)d <= v->f36) p->flags |= DONE_FC30;
                        break;
                    case 1:
                        if (node != 0 && *(short *)node == 0 && v->f30 != 0 &&
                            node[2] >> 20 <= v->f30[2] >> 20) p->flags |= DONE_FC30;
                        break;
                    case 2:
                        if (v->f30 != 0 && (short)d <= ((v->f30[0] >> 21) & 0x3F)) p->flags |= DONE_FC30;
                        break;
                    }
                    break;
                case 6:
                    switch (d >> 16) {
                    case 0:
                        if ((short)d >= v->f36) p->flags |= DONE_FC30;
                        break;
                    case 1:
                        if (node != 0 && *(short *)node == 0 && v->f30 != 0 &&
                            node[2] >> 20 >= v->f30[2] >> 20) p->flags |= DONE_FC30;
                        break;
                    case 2:
                        if (v->f30 != 0 && (short)d >= ((v->f30[0] >> 21) & 0x3F)) p->flags |= DONE_FC30;
                        break;
                    }
                    break;
                }
                break;
            case 3:
                {
                cv = v->f34;
                CMP_FC30(cv)
                }
                break;
            case 5:
                {
                cv = func_002AF480_FC30(v->f54);
                CMP_FC30(cv)
                }
                break;
            case 4:
                {
                cv = func_002AF4B0_FC30(v->f54);
                CMP_FC30(cv)
                }
                break;
            case 0:
                p->flags |= DONE_FC30;
                break;
            }
            if (!(p->flags & DONE_FC30)) {
                f_0C20_FC30(p, &e->ev[e->cnt - 1]);
            }
            if (p->flags & 0x400000) {
                p->flags = (p->flags & ~DONE_FC30) | (((((int)p->flags >> 26) ^ 1) & 1) << 26);
            }
            if ((p->flags & 0x300000) == 0x100000 || (p->flags & 0x300000) == 0x200000) {
                if (p->flags & DONE_FC30) {
                    f_0B78_FC30(p, (p->flags >> 26) & 1, &e->ev[e->cnt - 1]);
                }
                p->flags |= DONE_FC30;
            }
            break;
        default:
            p->flags |= DONE_FC30;
            break;
        }
    }
    return (p->flags >> 26) & 1;
}
