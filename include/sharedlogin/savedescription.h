#ifndef SHAREDLOGIN_SAVEDESCRIPTION_H
#define SHAREDLOGIN_SAVEDESCRIPTION_H

// How the shared login's save looks in the console's browser.

#include "layout.h"

typedef int iconIVECTOR[4];
typedef float iconFVECTOR[4];

// The file icon.sys, with the names of Sony's libmc.
typedef struct {
    unsigned char Head[4];              // "PS2D"
    unsigned short Reserv1;
    unsigned short OffsLF;              // where the title's second line starts, in bytes
    unsigned Reserv2;
    unsigned TransRate;
    iconIVECTOR BgColor[4];
    iconFVECTOR LightDir[3];
    iconFVECTOR LightColor[3];
    iconFVECTOR Ambient;
    unsigned short TitleName[34];       // Shift-JIS
    unsigned char FnameView[64];
    unsigned char FnameCopy[64];
    unsigned char FnameDel[64];
    unsigned char Reserve3[512];
} sceMcIconSys;

// (names ours, from use)
typedef struct {
    void* iconData;                     // 0x000 the file view.ico
    int iconSize;                       // 0x004
    sceMcIconSys icon;                  // 0x008
    int recordSize;                     // 0x3CC what the records take
} sMcSaveParam;

#endif // SHAREDLOGIN_SAVEDESCRIPTION_H
