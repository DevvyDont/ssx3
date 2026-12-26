struct T4_9FB0 { char c[4]; };
struct R_9FB0 { struct T4_9FB0 tag; int v[20]; };
struct C_9FB0 {
    struct T4_9FB0 tag;
    int pad[3];
};
struct E_9FB0 { short x; char pad[2]; unsigned char start; unsigned char len; unsigned char cur; unsigned char flag; };
struct HH_9FB0 { struct E_9FB0 ent[12]; unsigned char b60; unsigned char b61; unsigned char tbl[0xCE]; };
struct H_9FB0 {
    unsigned char id[2];
    char pad[4];
    unsigned char n6;
    unsigned char lo : 4;
    signed char hi : 4;
    signed char lim;
    char pad9;
    unsigned char flags;
    char padb;
};
struct S_9FB0 { unsigned short id; int count; };
extern struct S_9FB0 D_00450660_9FB0[] __asm__("SPCHI_channelLines");
extern int D_004506A0_9FB0[] __asm__("SPCHI_channelModes");
extern struct H_9FB0 *func_003D7110_9FB0(struct C_9FB0 *) __asm__("func_003D7110");
extern int func_003D81F0_9FB0(struct C_9FB0 *, int *) __asm__("func_003D81F0");
extern unsigned short func_003D82B0_9FB0(struct C_9FB0 *) __asm__("func_003D82B0");
extern int func_003DB208_9FB0(struct C_9FB0 *, struct H_9FB0 *, int *, unsigned char *) __asm__("func_003DB208");
extern void func_003D8CB0_9FB0(struct H_9FB0 *, unsigned char *) __asm__("func_003D8CB0");
extern int func_003D9ED0_9FB0(struct H_9FB0 *, unsigned char *, struct R_9FB0 *) __asm__("func_003D9ED0");
extern int func_003D9088_9FB0(struct HH_9FB0 *, unsigned char *, struct R_9FB0 *, int, int, int) __asm__("func_003D9088");
extern int func_003D95B8_9FB0(struct C_9FB0 *, struct HH_9FB0 *, unsigned char *, int, int) __asm__("func_003D95B8");
extern void func_003D9AC8_9FB0(struct HH_9FB0 *, int, struct H_9FB0 *, unsigned char *, int, struct R_9FB0 *) __asm__("func_003D9AC8");
extern int func_003DB5C0(int, int);

static __inline__ void init_9FB0(struct HH_9FB0 *p) {
    int i;
    p->b61 = 0;
    p->b60 = 0;
    for (i = 11; i >= 0; i--) {
        p->ent[i].flag = 0;
    }
}

int SPCHI_buildPhrase(struct R_9FB0 *req) {
    unsigned char order[112];
    struct HH_9FB0 hh;
    struct C_9FB0 key;
    unsigned char negmask;
    int idx;
    struct H_9FB0 *h;
    unsigned char *e;
    unsigned short *ids;
    unsigned int w;
    int mode;
    int ok;
    int k;
    int j;
    int i;
    int t;
    int v;
    int sel;
    int bits;
    unsigned short bit;
    int n;
    int result;
    int r20;
    int cbits;
    int flag8;
    int r2c;

    negmask = 0;
    key.tag = req->tag;
    k = 0;
    h = func_003D7110_9FB0(&key);
    result = 0;
    cbits = 0;
    r2c = 0;
    if (h == 0) goto end;
    if (!func_003D81F0_9FB0(&key, &idx)) goto end;
    ok = 1;
    if (*(unsigned short *)h->id == D_00450660_9FB0[idx].id && h->lim > 0) {
        if (D_00450660_9FB0[idx].count >= h->lim) ok = 0;
    }
    if (!ok) goto end;
    mode = D_004506A0_9FB0[idx];
    if (!(h->flags & 1)) {
        if (mode == 1) mode = 0;
    }
    if (mode != 0) {
        r2c = func_003D82B0_9FB0(&key);
    }
    r20 = func_003DB208_9FB0(&key, h, (int *)req, &negmask);
    func_003D8CB0_9FB0(h, order);
    n = h->n6;
    if (n <= 0) {
        result = -1;
        goto end;
    }
    ok = 1;
    flag8 = (h->flags >> 3) & 1;
    if (flag8) {
        w = *(unsigned int *)((unsigned char *)h + (((n * 2 + 3) & 0x3FC) + 0xC) + ((h->lo * 3 + 3) & ~3) + ((h->hi * 3 + 3) & ~3));
        bits = 0;
        bit = 1;
        for (i = 0; i < 20; i++) {
            v = req->v[i];
            sel = (w >> (i * 2)) & 3;
            t = 0;
            if (sel == 1) {
                t = 1;
                if (v == 0) t = 0;
            } else if (sel == 2) {
                t = 1;
                if (~v == 0) t = 0;
            }
            if (t) bits |= bit;
            bit <<= 1;
        }
        cbits = bits;
    }
    result = 0;
    if (ok) {
        ids = (unsigned short *)((unsigned char *)h + 0xC);
        for (; k < n; k++) {
            j = order[k];
            ok = 1;
            if (j < 0 || j >= n) break;
            e = (unsigned char *)h + ids[j] * 4;
            if (func_003DB5C0(100, -1) < e[1] && func_003D9ED0_9FB0(h, e, req)) {
                if (flag8) {
                    if (*(unsigned short *)((unsigned char *)h + (((h->n6 * 2 + 3) & 0x3FC) + 0xC) + ((h->lo * 3 + 3) & ~3) + ((h->hi * 3 + 3) & ~3) + j * 2 + 4) != cbits) ok = 0;
                }
                if (ok) {
                    init_9FB0(&hh);
                    if (func_003D9088_9FB0(&hh, e, req, r20, negmask, mode) > 0) {
                        result = func_003D95B8_9FB0(&key, &hh, e, mode, r2c);
                        if (result != 0) {
                            func_003D9AC8_9FB0(&hh, idx, h, e, j, req);
                        }
                    }
                }
            }
            if (result != 0) break;
        }
    }
end:
    return result;
}
