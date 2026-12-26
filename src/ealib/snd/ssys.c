#include "common.h"
#include "eeasm.h"
#include "ealib/shape.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"
#include "ealib/system.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/snd/ssys", Util_MemCpy);
#ifdef SKIP_ASM
// PORT: PS2-only hand-written memcpy (16-byte lq/sq blocks of 0x80, ld/sd and byte tails, unfilled delay slots; it
// branches into func_003C52C8, which loops back into it); the whole body is one asm block so the PS2 build stays
// byte-exact. A port replaces this function.
#if EE_INLINE_ASM
__asm__(
    ".set push\n.set noreorder\n.set noat\n"
    ".text\n.align 3\n.globl Util_MemCpy\n.type Util_MemCpy, @function\nUtil_MemCpy:\n"
    "slti $8, $6, 0x12\n"
    ".word 0x15000029 /* bnez $8, .L003C5294: raw word */\n"
    "andi $8, $4, 0xF\n"
    ".word 0x15000034 /* bnez $8, func_003C52C8: raw word (cross-function branch) */\n"
    "nop\n"
    ".L003C51FC:\n"
    "andi $8, $5, 0xF\n"
    ".word 0x15000024 /* bnez $8, .L003C5294: raw word */\n"
    "nop\n"
    "addiu $6, $6, -0x80\n"
    ".word 0x04C00015 /* bltz $6, .L003C5264: raw word */\n"
    "nop\n"
    ".L003C5214:\n"
    "lq $9, 0x0($5)\n"
    "lq $10, 0x10($5)\n"
    "lq $11, 0x20($5)\n"
    "lq $12, 0x30($5)\n"
    "sq $9, 0x0($4)\n"
    "sq $10, 0x10($4)\n"
    "sq $11, 0x20($4)\n"
    "sq $12, 0x30($4)\n"
    "lq $9, 0x40($5)\n"
    "lq $10, 0x50($5)\n"
    "lq $11, 0x60($5)\n"
    "lq $12, 0x70($5)\n"
    "sq $9, 0x40($4)\n"
    "sq $10, 0x50($4)\n"
    "sq $11, 0x60($4)\n"
    "sq $12, 0x70($4)\n"
    "addiu $6, $6, -0x80\n"
    "addiu $5, $5, 0x80\n"
    ".word 0x04C1FFED /* bgez $6, .L003C5214: raw word */\n"
    "addiu $4, $4, 0x80\n"
    ".L003C5264:\n"
    "addiu $6, $6, 0x78\n"
    ".word 0x04C00009 /* bltz $6, .L003C5290: raw word */\n"
    "nop\n"
    ".L003C5270:\n"
    "ld $9, 0x0($5)\n"
    "addiu $5, $5, 0x8\n"
    "sd $9, 0x0($4)\n"
    "addiu $6, $6, -0x8\n"
    ".word 0x04C1FFFB\n"
    "addiu $4, $4, 0x8\n"
    ".word 0x04C1FFF9 /* bgez $6, .L003C5270: raw word */\n"
    "nop\n"
    ".L003C5290:\n"
    "addiu $6, $6, 0x8\n"
    ".L003C5294:\n"
    "addiu $6, $6, -0x1\n"
    ".word 0x04C00009 /* bltz $6, .L003C52C0: raw word */\n"
    "nop\n"
    ".L003C52A0:\n"
    "addiu $6, $6, -0x1\n"
    "lbu $9, 0x0($5)\n"
    "addiu $5, $5, 0x1\n"
    "sb $9, 0x0($4)\n"
    ".word 0x04C1FFFB\n"
    "addiu $4, $4, 0x1\n"
    ".word 0x04C1FFF9 /* bgez $6, .L003C52A0: raw word */\n"
    "nop\n"
    ".L003C52C0:\n"
    "jr $31\n"
    "nop\n"
    ".size Util_MemCpy, . - Util_MemCpy\n"
    ".set pop\n");
#else
// Copies n bytes from src to dst, byte by byte (the host's version; the PS2 routine moves quadword blocks).
void Util_MemCpy(void *dst, void *src, int n) {
    unsigned char *dstBytes = (unsigned char *)dst;
    const unsigned char *srcBytes = (const unsigned char *)src;
    while (n-- > 0) {
        *dstBytes++ = *srcBytes++;
    }
}
#endif /* EE_INLINE_ASM */
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", func_003C52C8);
#ifdef SKIP_ASM
// Byte-copy head of Util_MemCpy for a destination that is not 16-byte aligned.

// PORT: PS2-only hand-written byte-align head of the memcpy above (jumps back into Util_MemCpy once the destination is
// 16-byte aligned); the whole body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
#if EE_INLINE_ASM
__asm__(
    ".set push\n.set noreorder\n.set noat\n"
    ".text\n.align 3\n.globl func_003C52C8\n.type func_003C52C8, @function\nfunc_003C52C8:\n"
    "andi $8, $4, 0xF\n"
    ".word 0x1100FFCB /* beqz $8, .L003C51FC: raw word (cross-function branch) */\n"
    "nop\n"
    "addiu $6, $6, -0x1\n"
    ".word 0x18C00005 /* blez $6, .L003C52F0: raw word */\n"
    "lbu $9, 0x0($5)\n"
    "addiu $5, $5, 0x1\n"
    "sb $9, 0x0($4)\n"
    "j func_003C52C8\n"
    "addiu $4, $4, 0x1\n"
    ".L003C52F0:\n"
    "jr $31\n"
    "nop\n"
    ".size func_003C52C8, . - func_003C52C8\n"
    ".set pop\n");
#else
// Host: no C counterpart. Only Util_MemCpy's PS2 asm branches here; its host C copies every byte itself.
#endif /* EE_INLINE_ASM */
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetMaxBanks);
#ifdef SKIP_ASM
// Sets the number of bank slots in the sound options (set.maxbanks) and applies them. Nothing calls it.
int System_SetMaxBanks(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.maxbanks = value;
    SNDSYS_setopts(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_GetMaxBanks);
#ifdef SKIP_ASM
// Reads the number of bank slots (set.maxbanks) from the sound options (SNDSYS_getopts). Nothing calls it.
int System_GetMaxBanks(int *outValue) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    *outValue = opts.set.maxbanks;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetMaxStreams);
#ifdef SKIP_ASM
// Sets the maximum number of streams in the sound options (set.maxstreams) and applies them. Nothing calls it.
int System_SetMaxStreams(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.maxstreams = value;
    SNDSYS_setopts(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetStealEqualPriorityVoices);
#ifdef SKIP_ASM
// Sets whether a new sound may steal a voice of equal priority (set.stealequalpriorityvoices) and applies the
// options. Nothing calls it.
int System_SetStealEqualPriorityVoices(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.stealequalpriorityvoices = value;
    SNDSYS_setopts(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetRandomSeed);
#ifdef SKIP_ASM
// Sets the random seed in the sound options (set.randomseed) and applies them. Nothing calls it.
int System_SetRandomSeed(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.randomseed = value;
    SNDSYS_setopts(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetUpdateRate);
#ifdef SKIP_ASM
// Sets the sound update rate: stores the period 1000 / rate ms in the options (set.updateperiod) and applies them.
// Nothing calls it.
int System_SetUpdateRate(float rate) {
    SNDSYSOPTS opts;

    if (rate >= 0.0f) {
        rate = 1000.0f / rate;
    }
    SNDSYS_getopts(&opts);
    opts.set.updateperiod = rate;
    SNDSYS_setopts(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_GetUpdateRate);
#ifdef SKIP_ASM
// Reads the sound update rate: 1000 / the period in the options (set.updateperiod), or the negative default as is.
// Nothing calls it.
int System_GetUpdateRate(float *outRate) {
    SNDSYSOPTS opts;
    float period;

    SNDSYS_getopts(&opts);
    period = opts.set.updateperiod;
    *outRate = period;
    if (period >= 0.0f) {
        *outRate = 1000.0f / period;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_CapOutputMode);
#ifdef SKIP_ASM
// Reports whether an output mode is supported.
int System_CapOutputMode(unsigned int kind, int *out) {
    SNDSYSOPTS info;
    *out = 0;
    SNDSYS_getopts(&info);
    switch (kind) {
    case OUTPUTMODE_STEREO:
        if (info.cap.outputchannelsmax >= 2U) {
            *out = 1;
        }
        break;
    case OUTPUTMODE_MONO:
    case OUTPUTMODE_DTS4POINT0:
    case OUTPUTMODE_DTS5POINT1:
    case OUTPUTMODE_PROLOGIC2:
        *out = 1;
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_GetOutputModeName);
#ifdef SKIP_ASM
extern char str_DTS_4_0[];
extern char str_DTS_5_1[];
extern char str_Dolby_Digital_5_1[];
extern char str_Dolby_ProLogic[];
extern char str_Dolby_ProLogic_II[];

// Returns the name of an output mode. 0 "Mono", 1 "Stereo", 2 "4.0", 3 "5.1", 4 "DTS 4.0", 5 "DTS 5.1", 6 "Dolby
// Digital 5.1", 7 "Dolby ProLogic", 8 "Dolby ProLogic II". Nothing calls it.
int System_GetOutputModeName(unsigned int kind, char **out) {
    switch (kind) {
    case OUTPUTMODE_MONO:
        *out = "Mono";
        break;
    case OUTPUTMODE_STEREO:
        *out = "Stereo";
        break;
    case OUTPUTMODE_4POINT0:
        *out = "4.0";
        break;
    case OUTPUTMODE_5POINT1:
        *out = "5.1";
        break;
    case OUTPUTMODE_DTS4POINT0:
        *out = str_DTS_4_0;
        break;
    case OUTPUTMODE_DTS5POINT1:
        *out = str_DTS_5_1;
        break;
    case OUTPUTMODE_DD5POINT1:
        *out = str_Dolby_Digital_5_1;
        break;
    case OUTPUTMODE_PROLOGIC:
        *out = str_Dolby_ProLogic;
        break;
    case OUTPUTMODE_PROLOGIC2:
        *out = str_Dolby_ProLogic_II;
        break;
    default:
        return RESULT_ERR_INVOPT;
    }
    return RESULT_OK;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetOutputMode);
#ifdef SKIP_ASM
// Selects the output mode used at the next start (outputmode), if System_CapOutputMode says it is supported. Nothing
// calls it.
int System_SetOutputMode(int outputMode) {
    int buf[4];
    System_CapOutputMode(outputMode, buf);
    if (buf[0] == 0) {
        return RESULT_ERR_INVOPT;
    }
    outputmode = outputMode;
    return RESULT_OK;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_GetOutputMode);
#ifdef SKIP_ASM
// Reads the selected output mode (outputmode). Nothing calls it.
int System_GetOutputMode(int *outMode) {
    *outMode = outputmode;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_CapOutputSampleRate);
#ifdef SKIP_ASM
// Returns the supported output rate closest to a requested one for a device. Nothing calls it.
int System_CapOutputSampleRate(int mode, int rate, int *out) {
    struct SNDSYSOPTS cfg;
    SNDSYS_getopts(&cfg);
    switch (mode) {
    case DEVICE_MAIN:
        if (rate <= 24000) *out = 24000;
        else if (rate <= 36000) *out = 36000;
        else *out = 48000;
        break;
    case DEVICE_IOP:
        if (rate <= 24000) *out = 24000;
        else if (rate <= 36000) *out = 36000;
        else *out = 48000;
        break;
    default:
        return RESULT_ERR_INVOPT;
    }
    return RESULT_OK;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetOutputSampleRate);
#ifdef SKIP_ASM
// Sets a device's output rate in the sound options and applies them. A stray store first puts the low byte into
// outputrate, which device 1 leaves behind (likely bug). Nothing calls it.
int System_SetOutputSampleRate(int index, int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    { int lim = 0xFFFF; value = value > lim ? lim : value; }
    opts.set.outputrate = value & 0xFF;
    switch (index) {
    case DEVICE_MAIN:
        opts.set.outputrate = value;
        break;
    case DEVICE_IOP:
        opts.set.outputrateiopcpu = value;
        break;
    default:
        return RESULT_ERR_INVOPT;
    }
    SNDSYS_setopts(&opts);
    return RESULT_OK;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_GetOutputSampleRate);
#ifdef SKIP_ASM
// Reads a device's output rate from the sound options (set.outputrate for 0, set.outputrateiopcpu for 1). Nothing
// calls it.
int System_GetOutputSampleRate(int index, int *outValue) {
    SNDSYSOPTS opts;

    *outValue = 0;
    SNDSYS_getopts(&opts);
    switch (index) {
    case DEVICE_MAIN:
        *outValue = opts.set.outputrate;
        break;
    case DEVICE_IOP:
        *outValue = opts.set.outputrateiopcpu;
        break;
    default:
        return RESULT_ERR_INVOPT;
    }
    return RESULT_OK;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_CapVoices);
#ifdef SKIP_ASM
// Nothing calls it.
int System_CapVoices(int index, int *outValue) {
    SNDSYSOPTS opts;
    *outValue = 0;
    SNDSYS_getopts(&opts);
    switch (index) {
    case DEVICE_MAIN: *outValue = opts.cap.voicesmaincpumax; break;
    case DEVICE_IOP: *outValue = opts.cap.voicesiopcpumax; break;
    case DEVICE_HARDWARE: *outValue = opts.cap.voicesspumax; break;
    default: return RESULT_ERR_INVOPT;
    }
    return RESULT_OK;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetVoices);
#ifdef SKIP_ASM
// Stores v into config byte 0x2E/0x2F/0x30 (which 0..2) and writes the config back.

// Sets a device's voice count and applies the options. Nothing calls it.
int System_SetVoices(int which, int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    switch (which) {
    case DEVICE_MAIN:
        opts.set.voicesmaincpu = value;
        break;
    case DEVICE_IOP:
        opts.set.voicesiopcpu = value;
        break;
    case DEVICE_HARDWARE:
        opts.set.voicesspu = value;
        break;
    default:
        return RESULT_ERR_INVOPT;
    }
    SNDSYS_setopts(&opts);
    return RESULT_OK;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_GetVoices);
#ifdef SKIP_ASM
// Reads a device's voice count. Nothing calls it.
int System_GetVoices(int index, int *outValue) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    switch (index) {
    case DEVICE_MAIN: *outValue = opts.set.voicesmaincpu; break;
    case DEVICE_IOP: *outValue = opts.set.voicesiopcpu; break;
    case DEVICE_HARDWARE: *outValue = opts.set.voicesspu; break;
    default: return RESULT_ERR_INVOPT;
    }
    return RESULT_OK;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetResampleQuality);
#ifdef SKIP_ASM
// Sets a device's resampling quality: quality * 100 into set.resamplequality (device 0) or set.iopcpuresamplequality
// (device 1). Nothing calls it.
int System_SetResampleQuality(int index, float value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    switch (index) {
    case DEVICE_MAIN:
        opts.set.resamplequality = (int)(value * 100.0f);
        break;
    case DEVICE_IOP:
        opts.set.iopcpuresamplequality = (int)(value * 100.0f);
        break;
    default:
        return RESULT_ERR_INVOPT;
    }
    SNDSYS_setopts(&opts);
    return RESULT_OK;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_GetResampleQuality);
#ifdef SKIP_ASM
// Reads byte 0x40 (which 0) or 0x41 (which 1) of the current config as a 0..1 float.

// Reads a device's resampling quality: set.resamplequality or iopcpuresamplequality times 0.01. Nothing calls it.
int System_GetResampleQuality(int which, float *out) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    switch (which) {
    case DEVICE_MAIN:
        *out = opts.set.resamplequality * 0.01f;
        break;
    case DEVICE_IOP:
        *out = opts.set.iopcpuresamplequality * 0.01f;
        break;
    default:
        return RESULT_ERR_INVOPT;
    }
    return RESULT_OK;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", func_003C5AA0);
#ifdef SKIP_ASM
// Unsupported option setter: returns -5. Nothing calls it.
int func_003C5AA0(void) {
    return -5;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", func_003C5AA8);
#ifdef SKIP_ASM
// Unsupported option setter: returns -5. Nothing calls it.
int func_003C5AA8(void) {
    return -5;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", func_003C5AB0);
#ifdef SKIP_ASM
// Unsupported option setter: returns -5. Nothing calls it.
int func_003C5AB0(void) {
    return -5;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", func_003C5AB8);
#ifdef SKIP_ASM
// Unsupported option setter: returns -5. Nothing calls it.
int func_003C5AB8(void) {
    return -5;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetSndLoadsIopModules);
#ifdef SKIP_ASM
// Sets whether the sound system loads its own IOP modules (set.loadiopmodules) and applies the options. Nothing calls
// it.
int System_SetSndLoadsIopModules(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.loadiopmodules = value;
    SNDSYS_setopts(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetIopModulePath);
#ifdef SKIP_ASM
// Sets the directory the IOP sound modules are loaded from (set.iopmodulepath) and applies the options. Nothing calls
// it.
int System_SetIopModulePath(char *value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.iopmodulepath = value;
    SNDSYS_setopts(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetDtsQuality);
#ifdef SKIP_ASM
// Sets the DTS encoder quality: quality * 100 into set.dtsquality, then applies the options. Nothing calls it.
int System_SetDtsQuality(float value) {
    SNDSYSOPTS sysOpts;
    SNDSYS_getopts(&sysOpts);
    sysOpts.set.dtsquality = (int)(value * 100.0f);
    SNDSYS_setopts(&sysOpts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetRouteMainFxToIop);
#ifdef SKIP_ASM
// Sets set.routemaincpufxtoiopcpu and applies the options. Nothing calls it.
int System_SetRouteMainFxToIop(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.routemaincpufxtoiopcpu = value;
    SNDSYS_setopts(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetRouteHardwareFxToIop);
#ifdef SKIP_ASM
// Sets set.routespufxtoiopcpu and applies the options. Nothing calls it.
int System_SetRouteHardwareFxToIop(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.routespufxtoiopcpu = value;
    SNDSYS_setopts(&opts);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", func_003C5BF0);
#ifdef SKIP_ASM
// Unsupported option setter: returns -5. Nothing calls it.
int func_003C5BF0(void) {
    return -5;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetAbortHandler);
#ifdef SKIP_ASM
// Installs the sound library's abort-message handler: stores value in the options' vector block and applies the
// options. Nothing calls it.
int System_SetAbortHandler(void (*value)(void)) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.vec.abortmsg = value;
    SNDSYS_setopts(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_Init);
#ifdef SKIP_ASM
// Starts the sound system with the selected output mode, in the heap set by Memory_SetHeap.
int System_Init(int headerVersion) {
    SNDSYSOPTS info;
    int mainRate;
    int ia;

    SNDSYS_getopts(&info);
    info.set.numrendermodes = 0;
    if (outputmode == OUTPUTMODE_PROLOGIC2) {
        info.set.rendermode[0] = 68;
        info.set.numrendermodes = 1;
    }
    info.set.rendermode[info.set.numrendermodes] = 36;
    info.set.numrendermodes += 1;
    if (info.set.voicesiopcpu != 0) {
        if (outputmode == OUTPUTMODE_PROLOGIC2) {
            info.set.rendermode[info.set.numrendermodes] = 320;
            info.set.numrendermodes += 1;
        }
        info.set.rendermode[info.set.numrendermodes] = 288;
        info.set.numrendermodes += 1;
    }
    if (outputmode == OUTPUTMODE_PROLOGIC2) {
        info.set.rendermode[info.set.numrendermodes] = 72;
        info.set.numrendermodes += 1;
    }
    info.set.rendermode[info.set.numrendermodes] = 40;
    info.set.outputspdifmode = kSNDSPDIF_Pcm;
    info.set.outputlfe = 0;
    info.set.numrendermodes += 1;
    switch (outputmode) {
    case OUTPUTMODE_MONO:
        info.set.outputchannels = 1;
        break;
    case OUTPUTMODE_DTS4POINT0:
        info.set.outputchannels = 4;
        info.set.outputspdifmode = kSNDSPDIF_Dts;
        break;
    case OUTPUTMODE_DTS5POINT1:
        info.set.outputchannels = 5;
        info.set.outputspdifmode = kSNDSPDIF_Dts;
        break;
    case OUTPUTMODE_STEREO:
    case OUTPUTMODE_PROLOGIC2:
        info.set.outputchannels = 2;
        break;
    }
    ia = info.set.outputrate;
    mainRate = ia & 0xFFFF;
    if (mainRate != info.set.outputrateiopcpu && (mainRate != 36000 || info.set.outputrateiopcpu != 24000)) {
        info.set.outputrateiopcpu = ia;
    }
    SNDSYS_setopts(&info);
    SNDSYSI_init(pheap, heapsize, headerVersion);
    return RESULT_OK;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_IsInited);
#ifdef SKIP_ASM
// Returns whether the sound system is started.
int System_IsInited(void) {
    return sndgs.installed == 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_Restore);
#ifdef SKIP_ASM
// Shuts the sound system down (SNDSYS_restore) and clears the heap pointer pheap.
int System_Restore(void) {
    SNDSYS_restore();
    pheap = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", Memory_SetHeap);
#ifdef SKIP_ASM
// Sets the heap the sound system starts in: pheap and heapsize for device 0. Nothing calls it.
int Memory_SetHeap(int device, void *heap, int heapSize) {
    if (device == DEVICE_MAIN) {
        pheap = heap;
        heapsize = heapSize;
        return RESULT_OK;
    }
    return RESULT_ERR_INVOPT;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", Memory_GetHeap);
#ifdef SKIP_ASM
// Returns the sound heap of device 0 (pheap, heapsize), once the system is started (System_IsInited). Nothing calls
// it.
int Memory_GetHeap(int device, void **outHeap, int *outSize) {
    *outHeap = 0;
    *outSize = 0;
    if (device == 0) {
        if (System_IsInited() == 0) {
            return -4;
        }
        *outHeap = pheap;
        *outSize = heapsize;
    } else {
        return -5;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", Memory_SetHeapFastRam);
#ifdef SKIP_ASM
// Gives the mixer memory on the scratchpad. Nothing calls it.
int Memory_SetHeapFastRam(void *address, int size) {
    SNDSYSOPTS sysOpts;
    SNDSYS_getopts(&sysOpts);
    sysOpts.set.fastramaddr = address;
    sysOpts.set.fastramsize = size;
    SNDSYS_setopts(&sysOpts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", Memory_SetHeapThreshold);
#ifdef SKIP_ASM
// Sets device 0's heap threshold: threshold * 100 into set.sndheapthreshold, then applies the options. Nothing calls
// it.
int Memory_SetHeapThreshold(int index, float value) {
    SNDSYSOPTS opts;
    if (index == DEVICE_MAIN) {
        SNDSYS_getopts(&opts);
        opts.set.sndheapthreshold = (int)(value * 100.0f);
        SNDSYS_setopts(&opts);
        return RESULT_OK;
    }
    return RESULT_ERR_INVOPT;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", Memory_GetHeapThreshold);
#ifdef SKIP_ASM
// Reads device 0's heap threshold: set.sndheapthreshold times 0.01. Nothing calls it.
int Memory_GetHeapThreshold(int index, float *outValue) {
    SNDSYSOPTS opts;

    *outValue = 0.0f;
    if (index == DEVICE_MAIN) {
        SNDSYS_getopts(&opts);
        *outValue = (float)opts.set.sndheapthreshold * 0.01f;
        return RESULT_OK;
    }
    return RESULT_ERR_INVOPT;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", Profile_SetFunctionProfiler);
#ifdef SKIP_ASM
// Nothing calls it.
int Profile_SetFunctionProfiler(void (*enter)(void), void (*leave)(void)) {
    SNDSYSOPTS sysOpts;
    SNDSYS_getopts(&sysOpts);
    sysOpts.vec.profileenter = enter;
    sysOpts.vec.profileleave = leave;
    SNDSYS_setopts(&sysOpts);
    return 0;
}
#endif
