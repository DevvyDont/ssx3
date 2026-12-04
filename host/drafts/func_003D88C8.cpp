struct E_88C8 { short x; short y; unsigned char start; unsigned char len; unsigned char cur; unsigned char flag; };
struct HH_88C8 { struct E_88C8 ent[12]; unsigned char b60; unsigned char n; unsigned char tbl[200]; };
struct C_88C8 { char pad[4]; signed char n; char pad2[3]; unsigned char a[8]; unsigned char b[8]; };
extern int func_003D85C8_88C8(unsigned char *, struct C_88C8 *, int *, unsigned char *) __asm__("func_003D85C8");
extern int func_003D8780_88C8(struct E_88C8 *, unsigned char *, int) __asm__("func_003D8780");
extern unsigned char **D_004A4824_88C8 __asm__("SPCHI_tableSlots");

static __inline__ int hasfe_88C8(struct C_88C8 *p) {
    int i;
    int r = 0;
    int n = p->n;
    for (i = 0; i < n; i++) {
        if (p->a[i] == 0xFE) {
            r = 1;
            break;
        }
    }
    return r;
}

static __inline__ int chk_88C8(struct C_88C8 *arg0, unsigned char *arg1, int *arg2) {
    int *q;
    int n;
    int ok;
    int i;
    unsigned char c;

    ok = 1;
    n = arg1[4] & 0xF;
    i = 0;
    q = (int *)(arg1 + ((arg1[5] * (n + 2) + 0xF) & 0x3FFC));
    if (n != 0) {
        do {
            c = arg0->a[i];
            if (c != 0 && c != 0xFF && c != 0xFE) {
                if (!(q[i] & arg2[c])) {
                    ok = 0;
                    break;
                }
            }
            i++;
        } while (i < n);
    }
    return ok;
}

static __inline__ int add_88C8(struct HH_88C8 *hh, int v) {
    int r = 0;
    if (hh->n < 200) {
        hh->tbl[hh->n] = v;
        hh->n++;
        r = 1;
    }
    return r;
}

int func_003D88C8_impl(struct HH_88C8 *hh, unsigned char *l, struct E_88C8 *ent, struct C_88C8 *c, int *vals) __asm__("func_003D88C8");
int func_003D88C8_impl(struct HH_88C8 *hh, unsigned char *l, struct E_88C8 *ent, struct C_88C8 *c, int *vals) {
    int nrec;
    int best;
    int bestidx;
    int stride;
    int found;
    int res;
    int i;
    int j;
    int r;
    int cn;
    unsigned char *hp;
    unsigned char *p;
    int *masks;

    res = 0;
    best = 0;
    bestidx = -1;
    found = hasfe_88C8(c);
    hp = D_004A4824_88C8[ent->x];
    if (chk_88C8(c, hp, vals)) {
        unsigned char *next;
        unsigned char *base;

        nrec = hp[5];
        base = hp + 0xC;
        stride = (hp[4] & 0xF) + 2;
        p = hp + 0xE;
        for (i = 0; i < nrec; i++, p = next) {
            next = p + stride;
            if (func_003D85C8_88C8(l, c, vals, p) && func_003D8780_88C8(ent, hp, i)) {
                r = func_003D6E30(hp, i);
                if (r > 0) {
                    if (best < r) {
                        best = r;
                        bestidx = i;
                    }
                } else {
                    res += add_88C8(hh, i);
                    if (found) {
                        masks = (int *)(l + ((((l[4] >> 2) + 3) & 0xFFFFFFFC) + 8) + ((l[6] * 4 + 3) & 0xFFFFFFFC));
                        cn = c->n;
                        for (j = 0; j < cn; j++) {
                            if (c->a[j] == 0xFE && (c->b[j] & 0x80)) {
                                masks[c->b[j] & 0x7F] |= 1 << p[j];
                            }
                        }
                    }
                }
            }
        }
        if (res == 0 && bestidx != -1) {
            res = add_88C8(hh, bestidx);
            if (found) {
                p = base + bestidx * stride + 2;
                masks = (int *)(l + ((((l[4] >> 2) + 3) & ~3) + 8) + l[6] * 4);
                cn = c->n;
                for (j = 0; j < cn; j++) {
                    if (c->a[j] == 0xFE && (c->b[j] & 0x80)) {
                        masks[c->b[j] & 0x7F] |= 1 << p[j];
                    }
                }
            }
        }
    }
    return res;
}
