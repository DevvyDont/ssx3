struct H_7418 { unsigned short h0; unsigned short h2; unsigned short h4; };
struct R_7418 { unsigned int f0; short h; unsigned char c; unsigned char d; short s8; short next; struct H_7418 *p; int arr[20]; };
struct G_7418 { int z[8]; int a[8]; int b[8]; int n; struct R_7418 r[16]; };
extern struct G_7418 D_0044FFF8_7418 __asm__("SPCHI_requestState");
struct E_7418 { unsigned char *p; int x; };
extern struct E_7418 D_0044FFB8_7418[] __asm__("SPCHI_bankSlots");
struct K_7418 { unsigned char b[4]; };
extern int D_004A4848;
extern int SPCHI_lastPostTime;
extern short SPCHI_lastPostSeq;
unsigned short *func_003D7110(unsigned char *arg0);
int func_003D72A0(unsigned int arg0, int arg1, int arg2);
void func_003D7C38(unsigned int);
extern int func_003DB5C0(int, int);
int func_003DB9A0(void);

static __inline__ int find_7418(unsigned char *arg0, int *arg1) {
    struct E_7418 *res;
    int ret = 0;
    struct E_7418 **pres = &res;
    int found = 0;
    int i = 0;
    do {
        unsigned char *q = D_0044FFB8_7418[i].p;
        if (q != 0 && q[9] == arg0[2] && q[8] == arg0[3]) {
            *pres = &D_0044FFB8_7418[i];
            found = 1;
            goto done;
        }
        i++;
    } while (i < 8);
done:
    if (found) {
        ret = 1;
        *arg1 = res->x;
    }
    return ret;
}

int SPCHI_queueRequest(unsigned char *arg0) {
    struct K_7418 k;
    int x;
    int ret = 0;
    int a = -1;
    int c = -1;
    unsigned char *q;
    int flag;
    int idx;
    int xi;
    unsigned int h;
    int t;
    int i;

    if (D_004A4848 == 0) {
        D_004A4848 = 1;
        k = *(struct K_7418 *)arg0;
        q = (unsigned char *)func_003D7110((unsigned char *)&k);
        if (q != 0 && find_7418((unsigned char *)&k, &x)) {
            flag = (q[0xA] >> 5) & 1;
            if (flag) {
                unsigned int ta, tc;
                int ok;
                xi = x;
                ta = D_0044FFF8_7418.b[xi];
                tc = D_0044FFF8_7418.a[xi];
                ok = tc < 16;
                if (ta >= 16) ok = 0;
                if (!ok) {
                    goto out;
                }
                a = ta;
                c = tc;
                h = D_0044FFF8_7418.r[a].p->h4;
            } else {
                if ((signed char)q[9] < func_003DB5C0(100, -1)) {
                    goto out;
                }
                h = *(unsigned short *)(q + 4);
                xi = x;
            }
            idx = func_003D72A0(h, xi, flag);
            if (idx < 0) {
                if (flag) {
                    func_003D7C38(a);
                }
                goto out;
            }
            t = func_003DB9A0();
            if (t == SPCHI_lastPostTime) {
                SPCHI_lastPostSeq++;
            } else {
                SPCHI_lastPostSeq = 0;
            }
            SPCHI_lastPostTime = t;
            D_0044FFF8_7418.r[idx].p = (struct H_7418 *)q;
            D_0044FFF8_7418.r[idx].d = x;
            D_0044FFF8_7418.r[idx].h = SPCHI_lastPostSeq;
            D_0044FFF8_7418.r[idx].f0 = t;
            D_0044FFF8_7418.r[idx].next = -1;
            D_0044FFF8_7418.r[idx].s8 = flag;
            if (flag) {
                D_0044FFF8_7418.r[c].next = idx;
            }
            for (i = 0; i < 20; i++) {
                D_0044FFF8_7418.r[idx].arr[i] = ((int *)arg0)[i];
            }
            if (!flag) {
                D_0044FFF8_7418.z[x]++;
            }
            D_0044FFF8_7418.r[idx].c = 1;
            D_0044FFF8_7418.a[x] = idx;
            if (!flag) {
                D_0044FFF8_7418.b[x] = idx;
            }
            ret = 1;
        }
    }
out:
    D_004A4848 = 0;
    return ret;
}
