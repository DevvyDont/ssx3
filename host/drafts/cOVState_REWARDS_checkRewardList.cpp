// Host (round K16): the log, cash, medal and rider are locals, which an online career replaces (career_rewards_list).
#include "pc_hook.h"
void* cBE_getInterface_Fv_raw(void* be, int kind) __asm__("cBE_getInterface__Fv");
int cBELibrary_getRiderIndex(int i);
int cBELibrary_getCharacterID(int i);
// func_0014BDB8(void*) is called here without setting its argument register.
void* func_0014BDB8_F7B8() __asm__("cBEBoltInterface_getBoltDB__FPv");
void* func_00158F20(void* iface) __asm__("cBERewardInterface_getUserAwards__FPv");
int func_0015A768(void* q, int j) __asm__("cBEUserAwards_getAwardBits__FPvi");
extern "C" int func_0014D448(void* m, int cid, int s) __asm__("cBEBoltDB_findBoltIndex");
extern "C" void* func_0015A478() __asm__("cBERewardInterface_getDB");
extern "C" int func_0015A5F0(void* q, int v, int id) __asm__("cBEUserAwards_isBitSet");
extern "C" int func_0015A6F0(void* q) __asm__("cBEUserAwards_getTotalNumAwards");
extern "C" int func_0015A750(void* q, int i, int j) __asm__("cBEUserAwards_getNumAwards");
extern "C" char* func_0015AF40(void* r, int j, int v) __asm__("cBERewardDB_getRewardName");
extern "C" unsigned short* getDollarString(void* p);
extern "C" void strcpy1(unsigned short* dst, unsigned short* src);
extern "C" void sprintf1(unsigned short* dst, unsigned short* a, ...);
extern "C" void func_002C2718(unsigned short* dst, const char* fmt, ...) __asm__("usprintf");
extern void sprintf2_F7B8(unsigned short* dst, const char* fmt, ...) __asm__("sprintf2");
extern "C" void* func_00416210(void* p, int c, int n) __asm__("memset");
extern char* D_00441CE8[];
extern char* D_00441C68[];
extern char D_00470400[];
extern char D_00470418[];
extern char D_00470428[];
extern char D_00470440[];
extern char D_00470450[];
extern char D_004A22A0[];
extern char str_empty_e[];

struct sVE_F7B8 {
    short delta;
    short index;
    unsigned short* (*fn)(void*, int);
};

/**
 * The FE locale's string for a hash (SSXApp->FELocale, getStringByHash: vtable slot 4).
 *
 * The retail form reads cFELocale's vptr at +0x4 (g++ 2.95 puts it after the class's own data); the host's is at 0.
 */
static inline unsigned short* LocStr_F7B8(int hash)
{
#if RETAIL_VTABLES
    char* loc = *(char**)((char*)SSXApp + 0x8C);
    sVE_F7B8* vt = *(sVE_F7B8**)(loc + 4);
    return vt[4].fn(loc + vt[4].delta, hash);
#else
    return SSXApp->FELocale->getStringByHash(hash);
#endif /* RETAIL_VTABLES */
}


extern "C" void cOVState_REWARDS_checkRewardList(void* self, int a1, int idx)
{
    unsigned short* out = (unsigned short*)a1;
    void* iface = cBE_getInterface_Fv_raw(cBE_getBE(), 0xD);
    void* q = func_00158F20(iface);
    void* r = func_0015A478();
    int cash = *(int*)((char*)iface + 0x10), medal = *(int*)((char*)iface + 0x14), rider = 0;
    PC_HOOK(career_rewards_list, &q, &cash, &medal, &rider); // PC: an online career: this rider's (pc/ctm)
    int k = 0;
    int count = 0;
    int want = idx + 1;
    int buf[10];
    unsigned short tmp[0x68];
    unsigned short tmp2[0x68];
    unsigned short tmp3[0x68];
    if (func_0015A6F0(q) != 0 || cash != 0) {
        func_00416210(buf, 0, 0x28);
        if (cash != 0) {
            count++;
            k++;
            if (want == count) {
                unsigned short* t = tmp;
                {
                    unsigned short* str = LocStr_F7B8(GetHashValue32(D_00470400));
                    strcpy1(t, str);
                }
                sprintf1(out, t, getDollarString((void*)(long)cash));
                return;
            }
        }
        for (int i = 0; i < 0x20; i++) {
            count++;
            k++;
            for (int j = 0; j < 10; j++) {
                int n = func_0015A750(q, i, j);
                if (j == 8) {
                    if (n >= 10) {
                        count++;
                        if (want == count) {
                            {
                                unsigned short* str = LocStr_F7B8(GetHashValue32(D_00441CE8[j]));
                                strcpy1(tmp, str);
                            }
                            sprintf1(tmp2, tmp, func_0015AF40(r, j, n - 10));
                            sprintf2_F7B8(out, D_00470418, tmp2);
                            return;
                        }
                    }
                } else if (j == 9) {
                    if (n > 0) {
                        count++;
                        if (want == count) {
                            int cid = cBELibrary_getCharacterID(cBELibrary_getRiderIndex(rider));
                            int s = *(short*)((char*)q + 4);
                            char* m = (char*)func_0014BDB8_F7B8();
                            int e = func_0014D448(m, cid, s);
                            char* ent;
                            if (e < 0)
                                ent = 0;
                            else
                                ent = *(char**)(m + 4) + e * 0x38;
                            char* h = (*(int*)(ent + 0x34) & 0x800) ? D_00470428 : D_00470440;
                            {
                                unsigned short* str = LocStr_F7B8(GetHashValue32(h));
                                strcpy1(tmp3, str);
                            }
                            func_002C2718(tmp, D_00470418, tmp3);
                            sprintf1(out, tmp, *(int*)(ent + 0x14));
                            return;
                        }
                    }
                } else if (n > 0) {
                    int id = func_0015A768(q, j);
                    while (n > 0) {
                        if (func_0015A5F0(q, buf[j], id)) {
                            n--;
                            count++;
                            if (want == count) {
                                if (j != 2) {
                                    unsigned short* t2 = tmp2;
                                    {
                                        unsigned short* str = LocStr_F7B8(GetHashValue32(D_00441CE8[j]));
                                        strcpy1(t2, str);
                                    }
                                    func_002C2718(tmp, D_00470418, t2);
                                    sprintf1(out, tmp, func_0015AF40(r, j, buf[j]));
                                } else {
                                    {
                                        unsigned short* str = LocStr_F7B8(GetHashValue32(func_0015AF40(r, j, buf[j])));
                                        sprintf2_F7B8(out, D_00470418, str);
                                    }
                                }
                                return;
                            }
                        }
                        buf[j]++;
                    }
                }
            }
            if (k != count) {
                if (k == want) {
                    char* fmt = D_004A22A0;
                    if ((unsigned)(i - 0x11) < 3 && medal == 0) {
                        unsigned short* str = LocStr_F7B8(GetHashValue32(D_00470450));
                        sprintf2_F7B8(out, fmt, str);
                        return;
                    }
                    unsigned short* str = LocStr_F7B8(GetHashValue32(D_00441C68[i]));
                    sprintf2_F7B8(out, fmt, str);
                    return;
                }
                k = count;
            } else {
                k--;
                count = k;
            }
        }
    }
    if (idx == -1)
        *(int*)((char*)self + 0x9C) = k;
    else
        sprintf2_F7B8(out, str_empty_e);
}
