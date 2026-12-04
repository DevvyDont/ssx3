extern void MEM_copy_4648(void *, void *, int) __asm__("MEM_copy");
extern void func_00423DC0_4648(int) __asm__("func_00423DC0");
extern void iFILESYS_CommandCompleteCallback_4648(int) __asm__("iFILESYS_CommandCompleteCallback");

struct CdReq_4648 { int left; int rest; int ofs; int lba; int count; char *buf; };
struct CdState_4648 {
    int flags;
    int f4;
    int f8;
    int sema;
    int state;
    int cached;
    char pad18[0x1C - 0x18];
    char mode[4];
    struct CdReq_4648 req;
    char *files;
    char *sector;
};

extern struct CdState_4648 D_00519C40_4648 __asm__("CDVD_state");
extern int D_00450C5C;

int func_003E4648_impl(int idx, char *dst, int ofs, int len) __asm__("func_003E4648");
int func_003E4648_impl(int idx, char *dst, int ofs, int len) {
    char *e;
    struct CdReq_4648 *r;
    int avail;
    int n;

    e = D_00519C40_4648.files + (idx - 1) * (D_00450C5C + 0xC);
    r = &D_00519C40_4648.req;
    avail = *(int *)(e + 8) - ofs;
    r->ofs = ofs % 0x800;
    if (avail < len) {
        n = avail;
    } else {
        n = len;
    }
    r->buf = dst;
    if (r->ofs != 0) {
        r->count = 1;
        D_00519C40_4648.flags |= 1;
        r->left = (r->ofs + n > 0x800) ? 0x800 - r->ofs : n;
    } else if (n < 0x800) {
        r->count = 1;
        r->left = n;
        D_00519C40_4648.flags |= 1;
    } else if ((int)dst & 0x3F) {
        r->count = 1;
        r->left = 0x800;
        D_00519C40_4648.flags |= 1;
    } else {
        D_00519C40_4648.flags &= ~1;
        r->left = n & ~0x7FF;
        r->count = r->left >> 11;
    }
    r->rest = n - r->left;
    r->lba = *(int *)(e + 4) + ofs / 0x800;
    if (r->lba == D_00519C40_4648.cached && r->left <= 0x800) {
        MEM_copy_4648(r->buf, D_00519C40_4648.sector + r->ofs, r->left);
        if (r->rest > 0) {
            r->ofs = 0;
            r->buf += r->left;
            r->lba++;
            if (r->rest < 0x800) {
                r->count = 1;
                r->left = r->rest;
                D_00519C40_4648.flags |= 1;
            } else if ((int)r->buf & 0x3F) {
                r->count = 1;
                r->left = 0x800;
                D_00519C40_4648.flags |= 1;
            } else {
                D_00519C40_4648.flags &= ~1;
                r->left = r->rest & ~0x7FF;
                r->count = r->left >> 11;
            }
            r->rest -= r->left;
        } else {
            D_00519C40_4648.flags &= ~2;
            iFILESYS_CommandCompleteCallback_4648(1);
            return n;
        }
    }
    D_00519C40_4648.state = 3;
    D_00519C40_4648.flags |= 0xA;
    func_00423DC0_4648(D_00519C40_4648.sema);
    return n;
}
