#ifndef SHAREDLOGIN_SAVEDESCRIPTION_H
#define SHAREDLOGIN_SAVEDESCRIPTION_H

/* The memory-card save's icon.sys (Sony libmc sceMcIconSys, 0x3C4 bytes). */
typedef int iconIVECTOR[4];
typedef float iconFVECTOR[4];
typedef struct {
    unsigned char Head[4];
    unsigned short Reserv1;
    unsigned short OffsLF;
    unsigned Reserv2;
    unsigned TransRate;
    iconIVECTOR BgColor[4];
    iconFVECTOR LightDir[3];
    iconFVECTOR LightColor[3];
    iconFVECTOR Ambient;
    unsigned short TitleName[34];
    unsigned char FnameView[64];
    unsigned char FnameCopy[64];
    unsigned char FnameDel[64];
    unsigned char Reserve3[512];
} sceMcIconSys;
/* What the shared login tells of its save (976 bytes). */
typedef struct {
    void *port;                         /* +0x000: the icon data (slogin_buildSaveDescription's parameter) */
    int id;                             /* +0x004: the icon data size (10606) */
    sceMcIconSys icon;                  /* +0x008 */
    int recordSize;                     /* +0x3CC: [U] slogin_buildSaveDescription stores 34, mcHook_computeNewSaveSize reads it */
} sMcSaveParam;

#ifdef __cplusplus
extern "C" {
#endif
int saveRec_setSaveDescription(sMcSaveParam *saveDesc);
#ifdef __cplusplus
}
#endif

#endif // SHAREDLOGIN_SAVEDESCRIPTION_H
