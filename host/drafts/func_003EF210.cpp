/* Declared in the unit when this draft was scored (now lobbyman_alloc / lobbyman_free). */
extern int* func_002591E8(int) __asm__("lobbyman_alloc");
extern void func_00259210(void*) __asm__("lobbyman_free");
typedef int (*func_003EF210_cmp)(int*, int, int);
/* The unit declares func_003EF210 with SortListT types; defined here under an alias bound to it. */
void func_003EF210_raw(int* ctx, int base, int n, int size, void* cmpfn) __asm__("func_003EF210");
void func_003EF210_raw(int* ctx, int base, int n, int size, void* cmpfn) {
    int localRuns[512];
    int* bufs[2];
    int localBuf0[512];
    int localBuf1[512];
    char localTmp[1024];
    int* runs;
    char* tmp;
    int* p;
    int cur;
    int end;
    int* r;
    int pass;
    int* dst;
    int* rp;
    int la;
    int lb;
    int* a;
    int* aend;
    int* b;
    int* bend;
    int i;
    int j;
    int k;

    if (n < 2) {
        return;
    }
    if (n < 512) {
        runs = localRuns;
        bufs[0] = localBuf0;
        bufs[1] = localBuf1;
    } else {
        runs = func_002591E8(n * 4);
        bufs[0] = func_002591E8(n * 4);
        bufs[1] = func_002591E8(n * 4);
    }
    if (size <= 1024) {
        tmp = localTmp;
    } else {
        tmp = (char*)func_002591E8(size);
    }

    p = bufs[0];
    cur = base + size;
    *p = base;
    end = base + n * size;
    r = runs;
    *r = 1;
    while (cur != end) {
        if (((func_003EF210_cmp)cmpfn)(ctx, *p, cur) <= 0) {
            (*r)++;
        } else {
            *++r = 1;
        }
        *++p = cur;
        cur += size;
    }
    r++;
    r[0] = 0;
    r[1] = 0;

    pass = 0;
    while (runs[1] != 0) {
        p = bufs[pass & 1];
        dst = bufs[(pass & 1) ^ 1];
        r = runs;
        rp = runs;
        pass++;
        for (;;) {
            la = *rp++;
            lb = *rp++;
            b = p + la;
            bend = b + lb;
            a = p;
            aend = b;
            if (la == 0) {
                break;
            }
            for (;;) {
                if (a == aend) {
                    if (b == bend) break;
                    *dst++ = *b++;
                } else if (b == bend) {
                    *dst++ = *a++;
                } else if (((func_003EF210_cmp)cmpfn)(ctx, *a, *b) <= 0) {
                    *dst++ = *a++;
                } else {
                    *dst++ = *b++;
                }
            }
            *r++ = la + lb;
            p = bend;
        }
        r[0] = 0;
        r[1] = 0;
    }

    if (pass != 0) {
        p = bufs[pass & 1];
        for (i = 0; i < n; i++) {
            if (p[i]) {
                func_0041605C(tmp, (void*)p[i], size);
                j = (p[i] - base) / size;
                k = i;
                while (j != i) {
                    func_0041605C((void*)p[k], (void*)p[j], size);
                    p[k] = 0;
                    k = j;
                    j = (p[k] - base) / size;
                }
                func_0041605C((void*)p[k], tmp, size);
                p[k] = 0;
            }
        }
    }

    if (runs != localRuns) {
        func_00259210(runs);
        func_00259210(bufs[0]);
        func_00259210(bufs[1]);
    }
    if (tmp != localTmp) {
        func_00259210(tmp);
    }
}
