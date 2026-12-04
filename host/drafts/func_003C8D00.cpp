/* MIX_setlowpass (EA snd library, smixlowp.c) */
struct SFILTERNODE_8D00 {
    int (*filterfn)();
    void (*restorefn)();
    struct SFILTERNODE_8D00 *pfnnext;
    struct SFILTERNODE_8D00 *pfnnext2;
    struct SFILTERNODE_8D00 *pfnprev1;
    struct SFILTERNODE_8D00 *pfnprev2;
    unsigned short priority;
    unsigned char requester;
    unsigned char clean;
};
struct LPFRCSTATE_8D00 { struct SFILTERNODE_8D00 sfn; int lpf[3]; };
struct SNDMIXVOICE_8D00 {
    char pad00[0x40];
    struct SFILTERNODE_8D00 *filterhead;
    char pad44[0x58 - 0x44];
    struct LPFRCSTATE_8D00 *plps;
    void *phps;
};
struct sndgs_8D00 { char pad00[0x2A]; unsigned short outputrate; };
extern struct sndgs_8D00 sndgs_8D00 __asm__("sndgs");
extern struct SNDMIXVOICE_8D00 *sndmix_smv_8D00 __asm__("D_00515D1C");
extern void *SNDMEMI_alloc_8D00(int size) __asm__("func_003B5C60");
extern void SNDMEMI_free_8D00(void *paddr) __asm__("func_003B5E98");
extern int SFILTER_createLPFRC_8D00(struct LPFRCSTATE_8D00 *pls) __asm__("func_003CA870");
extern void SFILTER_modifyLPFRC_8D00(struct LPFRCSTATE_8D00 *pls, int *pparams) __asm__("func_003CA8A0");
extern void SFILTER_add_8D00(struct SFILTERNODE_8D00 **pphead, struct LPFRCSTATE_8D00 *pnew) __asm__("func_003C8F48");
extern void SFILTER_remove_8D00(struct SFILTERNODE_8D00 **pphead, struct LPFRCSTATE_8D00 *pcur) __asm__("func_003C8FB0");

static __inline__ int SNDI_ftoiround_8D00(float val) {
    return (int)(val + ((val < 0.0f) ? -0.5f : 0.5f));
}

void MIX_setlowpass_8D00(int voice, float leakage) __asm__("func_003C8D00");
void MIX_setlowpass_8D00(int voice, float leakage) {
    struct SNDMIXVOICE_8D00 *psmv;
    int params[3];

    psmv = &sndmix_smv_8D00[voice];
    if (leakage < 1.0f) {
        if (psmv->plps == 0) {
            psmv->plps = SNDMEMI_alloc_8D00(0x28);
            psmv->plps->sfn.restorefn = 0;
            psmv->plps->sfn.priority = 0x28;
            psmv->plps->sfn.requester = 0;
            SFILTER_createLPFRC_8D00(psmv->plps);
            SFILTER_add_8D00(&psmv->filterhead, psmv->plps);
        }
        params[1] = sndgs_8D00.outputrate << 8;
        params[0] = SNDI_ftoiround_8D00(leakage * (float)sndgs_8D00.outputrate) << 7;
        params[2] = 0x100;
        SFILTER_modifyLPFRC_8D00(psmv->plps, params);
    } else if (psmv->plps) {
        SFILTER_remove_8D00(&psmv->filterhead, psmv->plps);
        SNDMEMI_free_8D00(psmv->plps);
        psmv->plps = 0;
    }
}
