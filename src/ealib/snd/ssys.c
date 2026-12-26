#include "common.h"
#include "eeasm.h"
#include "ealib/shape.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"
#include "ealib/system.h"

#ifdef SKIP_ASM
extern int SNDSYS_getopts_ret;
int SNDSYS_getopts(SNDSYSOPTS *out);
extern void SNDSYS_entercritical_5320() __asm__("SNDSYS_entercritical");
extern void SNDMEMI_free_5320(void *) __asm__("SNDMEMI_free");
extern void SNDSYS_leavecritical_5320() __asm__("SNDSYS_leavecritical");
int SNDSYS_restore(void);
extern void Util_MemCpy(void *, void *, int);
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", Util_MemCpy);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


// PORT: PS2-only hand-written memcpy (16-byte lq/sq blocks of 0x80, ld/sd and byte tails, unfilled delay slots; it branches into func_003C52C8, which loops back into it); the whole
// body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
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
/**
 * Copies @p n bytes from @p src to @p dst, byte by byte (the host's version; the PS2 routine moves quadword blocks).
 *
 * Nothing is copied when @p n is 0 or less. Overlapping ranges are not handled.
 *
 * @param dst  destination
 * @param src  source
 * @param n  number of bytes to copy
 */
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
/**
 * Byte-copy head of Util_MemCpy for a destination that is not 16-byte aligned.
 *
 * Copies one byte at a time (source $5 to destination $4, decrementing the count $6) until the destination is
 * 16-byte aligned, then branches back into Util_MemCpy's aligned path (.L003C51FC). Returns early if the decremented
 * count reaches zero. Only Util_MemCpy branches here (it routes copies under 0x12 bytes elsewhere).
 */
// From peak3project's fork (github.com/peak3project/ssx3).


// PORT: PS2-only hand-written byte-align head of the memcpy above (jumps back into Util_MemCpy once the destination is 16-byte aligned); the whole
// body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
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
extern void SNDSYS_setopts_52F8(void *) __asm__("SNDSYS_setopts");

/**
 * Sets the number of bank slots in the sound options (set.maxbanks) and applies them.
 *
 * Reads the options with SNDSYS_getopts, changes the field and writes them back with SNDSYS_setopts. No callers in the
 * game.
 *
 * @param value  the number of bank slots
 * @return 0
 */
int System_SetMaxBanks(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.maxbanks = value;
    SNDSYS_setopts_52F8(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_GetMaxBanks);
#ifdef SKIP_ASM
/**
 * Reads the number of bank slots (set.maxbanks) from the sound options (SNDSYS_getopts). No callers in the game.
 *
 * @param outValue  receives the count
 * @return 0
 */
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
extern void SNDSYS_setopts_5368(void *) __asm__("SNDSYS_setopts");

/**
 * Sets the maximum number of streams in the sound options (set.maxstreams) and applies them.
 *
 * SNDPLATFORM_outputset caps the value at 32. No callers in the game.
 *
 * @param value  the number of streams
 * @return 0
 */
int System_SetMaxStreams(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.maxstreams = value;
    SNDSYS_setopts_5368(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetStealEqualPriorityVoices);
#ifdef SKIP_ASM
extern void SNDSYS_setopts_53A0(void *) __asm__("SNDSYS_setopts");

/**
 * Sets whether a new sound may steal a voice of equal priority (set.stealequalpriorityvoices) and applies the options.
 *
 * SNDVOICEI_alloc only steals lower priorities when it is 0; SNDSYS_getopts defaults it to 1. No callers in the game.
 *
 * @param value  non-zero to allow it
 * @return 0
 */
int System_SetStealEqualPriorityVoices(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.stealequalpriorityvoices = value;
    SNDSYS_setopts_53A0(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetRandomSeed);
#ifdef SKIP_ASM
extern void SNDSYS_setopts_53D8(void *) __asm__("SNDSYS_setopts");

/**
 * Sets the random seed in the sound options (set.randomseed) and applies them.
 *
 * The start-up SNDSYSI_init seeds the generator with it (SNDI_randomseed). No callers in the game.
 *
 * @param value  the seed
 * @return 0
 */
int System_SetRandomSeed(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.randomseed = value;
    SNDSYS_setopts_53D8(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetUpdateRate);
#ifdef SKIP_ASM
extern void SNDSYS_setopts_view(void *) __asm__("SNDSYS_setopts");

/**
 * Sets the sound update rate: stores the period 1000 / rate ms in the options (set.updateperiod) and applies them.
 *
 * A negative rate is stored as is (the -1.0f default makes SNDPLATFORM_init drive the sound thread from VBlank). No
 * callers in the game.
 *
 * @param rate  updates per second, or negative for the default
 * @return 0
 */
int System_SetUpdateRate(float rate) {
    SNDSYSOPTS opts;

    if (rate >= 0.0f) {
        rate = 1000.0f / rate;
    }
    SNDSYS_getopts(&opts);
    opts.set.updateperiod = rate;
    SNDSYS_setopts_view(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_GetUpdateRate);
#ifdef SKIP_ASM
/**
 * Reads the sound update rate: 1000 / the period in the options (set.updateperiod), or the negative default as is.
 *
 * No callers in the game.
 *
 * @param outRate  receives the rate
 * @return 0
 */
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
/**
 * Reports whether an output mode is supported.
 *
 * Mono (0), DTS 4.0 (4), DTS 5.1 (5) and Dolby Pro Logic II (8) always are; stereo (1) when the platform allows at
 * least two output channels (options byte +0x05); the others (4.0, 5.1, Dolby Digital, Pro Logic) are not. Called by
 * System_SetOutputMode.
 *
 * @param kind  the output mode (as System_GetOutputModeName names them)
 * @param out  receives 1 when supported, else 0
 * @return RESULT_OK
 */
int System_CapOutputMode(unsigned int kind, int *out) {
    unsigned char info[0xE0];
    *out = 0;
    SNDSYS_getopts(info);
    switch (kind) {
    case OUTPUTMODE_STEREO:
        if (info[5] >= 2U) {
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

/**
 * Returns the name of an output mode.
 *
 * 0 "Mono", 1 "Stereo", 2 "4.0", 3 "5.1", 4 "DTS 4.0", 5 "DTS 5.1", 6 "Dolby Digital 5.1", 7 "Dolby ProLogic", 8 "Dolby
 * ProLogic II". No callers in the game.
 *
 * @param kind  the output mode
 * @param out  receives the name
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for an unknown mode
 */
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
extern int outputmode_5600[] __asm__("outputmode");

/**
 * Selects the output mode used at the next start (outputmode), if System_CapOutputMode says it is supported.
 *
 * System_Init builds the render modes and output channels from it. No callers in the game.
 *
 * @param outputMode  the output mode
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) when unsupported
 */
int System_SetOutputMode(int outputMode) {
    int buf[4];
    System_CapOutputMode(outputMode, buf);
    if (buf[0] == 0) {
        return RESULT_ERR_INVOPT;
    }
    outputmode_5600[0] = outputMode;
    return RESULT_OK;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_GetOutputMode);
#ifdef SKIP_ASM
extern int outputmode_5648[4] __asm__("outputmode");

/**
 * Reads the selected output mode (outputmode). No callers in the game.
 *
 * @param outMode  receives the mode
 * @return 0
 */
int System_GetOutputMode(int *outMode) {
    *outMode = outputmode_5648[0];
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_CapOutputSampleRate);
#ifdef SKIP_ASM
/**
 * Returns the supported output rate closest to a requested one for a device.
 *
 * Devices 0 and 1 (DEVICE_MAIN, DEVICE_IOP) round up to 24000, 36000 or 48000 (anything above 36000 gives 48000). Reads
 * the options but does not use them. No callers in the game.
 *
 * @param mode  the device (0 or 1)
 * @param rate  the requested rate
 * @param out  receives the supported rate
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for an unknown device
 */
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
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Sets a device's output rate in the sound options and applies them.
 *
 * The value is capped at 0xFFFF; device 0 sets set.outputrate (the mixer rate), device 1 set.outputrateiopcpu. A stray
 * store first puts the low byte into outputrate, which device 1 leaves behind (likely bug). No callers in the game.
 *
 * @param index  the device (0 or 1)
 * @param value  the rate in Hz
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for an unknown device
 */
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
    SNDSYS_setopts_view(&opts);
    return RESULT_OK;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_GetOutputSampleRate);
#ifdef SKIP_ASM
/**
 * Reads a device's output rate from the sound options (set.outputrate for 0, set.outputrateiopcpu for 1). No callers in
 * the game.
 *
 * @param index  the device
 * @param outValue  receives the rate (0 for an unknown device)
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for an unknown device
 */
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
/**
 * Returns the most voices a device supports: options byte +0x06, +0x07 or +0x08 for device 0, 1 or 2.
 *
 * No callers in the game.
 *
 * @param index  the device
 * @param outValue  receives the limit (0 for an unknown device)
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for an unknown device
 */
int System_CapVoices(int index, int *outValue) {
    unsigned char buf[0xE0];
    *outValue = 0;
    SNDSYS_getopts(buf);
    switch (index) {
    case DEVICE_MAIN: *outValue = buf[6]; break;
    case DEVICE_IOP: *outValue = buf[7]; break;
    case DEVICE_HARDWARE: *outValue = buf[8]; break;
    default: return RESULT_ERR_INVOPT;
    }
    return RESULT_OK;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetVoices);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Stores v into config byte 0x2E/0x2F/0x30 (which 0..2) and writes the config back.
extern void SNDSYS_setopts_5880(void *) __asm__("SNDSYS_setopts");

/**
 * Sets a device's voice count (set.voicesmaincpu, voicesiopcpu or voicesspu: options byte +0x2E, +0x2F or +0x30) and
 * applies the options.
 *
 * No callers in the game.
 *
 * @param which  the device (0-2)
 * @param value  the number of voices
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for an unknown device
 */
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
    SNDSYS_setopts_5880(&opts);
    return RESULT_OK;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_GetVoices);
#ifdef SKIP_ASM
/**
 * Reads a device's voice count (set.voicesmaincpu, voicesiopcpu or voicesspu: options byte +0x2E, +0x2F or +0x30). No
 * callers in the game.
 *
 * @param index  the device (0-2)
 * @param outValue  receives the count
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for an unknown device
 */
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
extern void SNDSYS_setopts_5998(void *) __asm__("SNDSYS_setopts");

/**
 * Sets a device's resampling quality: quality * 100 into set.resamplequality (device 0) or
 * set.iopcpuresamplequality (device 1).
 *
 * No callers in the game.
 *
 * @param index  the device
 * @param value  the quality (0-1)
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for an unknown device
 */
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
    SNDSYS_setopts_5998(&opts);
    return RESULT_OK;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_GetResampleQuality);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Reads byte 0x40 (which 0) or 0x41 (which 1) of the current config as a 0..1 float.

/**
 * Reads a device's resampling quality: set.resamplequality or iopcpuresamplequality (options byte +0x40 or +0x41)
 * times 0.01. No callers in the game.
 *
 * @param which  the device
 * @param out  receives the quality
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for an unknown device
 */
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
/**
 * Unsupported option setter: returns -5. No callers in the game.
 *
 * @return -5
 */
int func_003C5AA0(void) {
    return -5;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", func_003C5AA8);
#ifdef SKIP_ASM
/**
 * Unsupported option setter: returns -5. No callers in the game.
 *
 * @return -5
 */
int func_003C5AA8(void) {
    return -5;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", func_003C5AB0);
#ifdef SKIP_ASM
/**
 * Unsupported option setter: returns -5. No callers in the game.
 *
 * @return -5
 */
int func_003C5AB0(void) {
    return -5;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", func_003C5AB8);
#ifdef SKIP_ASM
/**
 * Unsupported option setter: returns -5. No callers in the game.
 *
 * @return -5
 */
int func_003C5AB8(void) {
    return -5;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetSndLoadsIopModules);
#ifdef SKIP_ASM
extern void SNDSYS_setopts_5AC0(void *) __asm__("SNDSYS_setopts");

/**
 * Sets whether the sound system loads its own IOP modules (set.loadiopmodules) and applies the options.
 *
 * SNDPLATFORM_init loads them at the first start when it is set. No callers in the game.
 *
 * @param value  non-zero to load them
 * @return 0
 */
int System_SetSndLoadsIopModules(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.loadiopmodules = value;
    SNDSYS_setopts_5AC0(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetIopModulePath);
#ifdef SKIP_ASM
extern void SNDSYS_setopts_5AF8(void *) __asm__("SNDSYS_setopts");

/**
 * Sets the directory the IOP sound modules are loaded from (set.iopmodulepath) and applies the options.
 *
 * SNDPLATFORM_init builds the module paths from it. No callers in the game.
 *
 * @param value  the directory string
 * @return 0
 */
int System_SetIopModulePath(char *value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.iopmodulepath = value;
    SNDSYS_setopts_5AF8(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetDtsQuality);
#ifdef SKIP_ASM
/**
 * Sets the DTS encoder quality: quality * 100 into set.dtsquality, then applies the options.
 *
 * SNDPLATFORM_outputset caps it at 100 and SNDPLATFORM_init hands it to the encoder's size and setup hooks. No callers in the
 * game.
 *
 * @param value  the quality (0-1)
 * @return 0
 */
int System_SetDtsQuality(float value) {
    SNDSYSOPTS sysOpts;
    SNDSYS_getopts(&sysOpts);
    sysOpts.set.dtsquality = (int)(value * 100.0f);
    SNDSYS_setopts_view(&sysOpts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetRouteMainFxToIop);
#ifdef SKIP_ASM
extern void SNDSYS_setopts_5B80(void *) __asm__("SNDSYS_setopts");

/**
 * Sets set.routemaincpufxtoiopcpu and applies the options.
 *
 * When set, SNDDRV_buildIopCommandBuffer adds the extra tagged block to the IOP command buffer and SNDDRV_setupIopEffect / SNDDRV_applyFxBus route
 * the mixer's effect to the IOP (SNDMIXI_sendFxToIop). No callers in the game.
 *
 * @param value  the flag
 * @return 0
 */
int System_SetRouteMainFxToIop(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.routemaincpufxtoiopcpu = value;
    SNDSYS_setopts_5B80(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetRouteHardwareFxToIop);
#ifdef SKIP_ASM
extern void SNDSYS_setopts_5BB8(void *) __asm__("SNDSYS_setopts");

/**
 * Sets set.routespufxtoiopcpu and applies the options.
 *
 * SNDPLATFORM_init passes it in the IOP init command when there are at least four output channels. No callers in the game.
 *
 * @param value  the flag
 * @return 0
 */
int System_SetRouteHardwareFxToIop(int value) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.routespufxtoiopcpu = value;
    SNDSYS_setopts_5BB8(&opts);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", func_003C5BF0);
#ifdef SKIP_ASM
/**
 * Unsupported option setter: returns -5. No callers in the game.
 *
 * @return -5
 */
int func_003C5BF0(void) {
    return -5;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_SetAbortHandler);
#ifdef SKIP_ASM
extern void SNDSYS_setopts_5BF8(void *) __asm__("SNDSYS_setopts");

/**
 * Installs the sound library's abort-message handler: stores @p value in the options' vector block (SNDSYSVEC abortmsg,
 * options +0xC8, D_0050A9B0) and applies the options.
 *
 * System_VectorToReal5 fills the same slot with SNDREAL_abortmsg. No callers in the game.
 *
 * @param value  the abort-message routine
 * @return 0
 */
int System_SetAbortHandler(void (*value)(void)) {
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.vec.abortmsg = value;
    SNDSYS_setopts_5BF8(&opts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_Init);
#ifdef SKIP_ASM
int SNDSYS_setopts_i(void *) __asm__("SNDSYS_setopts");
extern int SNDSYSI_init_view(int, int, int) __asm__("SNDSYSI_init");
extern int pheap;
extern unsigned int outputmode;
extern int heapsize;

/**
 * Starts the sound system with the selected output mode, in the heap set by Memory_SetHeap.
 *
 * Builds the render-mode list (set.numrendermodes / set.rendermode): 0x24 and 0x28 always, 0x120 when there are IOP-CPU
 * voices (set.voicesiopcpu), and 0x44, 0x140, 0x48 for Dolby Pro Logic II (OUTPUTMODE_PROLOGIC2, outputmode). Output
 * channels: 1 for mono, 4 / 5 for DTS 4.0 / 5.1 (outputspdifmode 2, DTS), 2 otherwise; outputlfe is cleared. The IOP
 * output rate follows the main one unless they are equal or 36000 / 24000. Then SNDSYS_setopts and SNDSYSI_init(pheap,
 * heapsize, @p headerVersion).
 *
 * @param headerVersion  passed to SNDSYSI_init as its third argument
 * @return RESULT_OK
 */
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
    SNDSYS_setopts_i(&info);
    SNDSYSI_init_view(pheap, heapsize, headerVersion);
    return RESULT_OK;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", System_IsInited);
#ifdef SKIP_ASM
/**
 * Returns whether the sound system is started (+0x174 of sndgs, D_0050AA5C, equal to 1).
 *
 * @return 1 when started, else 0
 */
int System_IsInited(void) {
    return sndgs.installed == 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", System_Restore);
#ifdef SKIP_ASM
extern int pheap_5E08[] __asm__("pheap");
/**
 * Shuts the sound system down (SNDSYS_restore) and clears the heap pointer pheap.
 *
 * SNDREAL_exithandler calls it at program exit.
 *
 * @return 0
 */
int System_Restore(void) {
    SNDSYS_restore();
    pheap_5E08[0] = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", Memory_SetHeap);
#ifdef SKIP_ASM
extern int pheap_5E30[] __asm__("pheap");
extern int heapsize_5E30[] __asm__("heapsize");
/**
 * Sets the heap the sound system starts in: pheap and heapsize for device 0.
 *
 * System_Init passes them to SNDSYSI_init. No callers in the game.
 *
 * @param device  the device (only 0)
 * @param heap  the heap
 * @param heapSize  its size
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for another device
 */
int Memory_SetHeap(int device, int heap, int heapSize) {
    if (device == DEVICE_MAIN) {
        pheap_5E30[0] = heap;
        heapsize_5E30[0] = heapSize;
        return RESULT_OK;
    }
    return RESULT_ERR_INVOPT;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/ssys", Memory_GetHeap);
#ifdef SKIP_ASM
extern int pheap_5E58[] __asm__("pheap");
extern int heapsize_5E58[] __asm__("heapsize");

/**
 * Returns the sound heap of device 0 (pheap, heapsize), once the system is started (System_IsInited).
 *
 * Both outputs are cleared first. No callers in the game.
 *
 * @param device  the device (only 0)
 * @param outHeap  receives the heap
 * @param outSize  receives its size
 * @return 0, -4 when not started, -5 for another device
 */
int Memory_GetHeap(int device, int *outHeap, int *outSize) {
    *outHeap = 0;
    *outSize = 0;
    if (device == 0) {
        if (System_IsInited() == 0) {
            return -4;
        }
        *outHeap = pheap_5E58[0];
        *outSize = heapsize_5E58[0];
    } else {
        return -5;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", Memory_SetHeapFastRam);
#ifdef SKIP_ASM
typedef struct { char pad0[0x64]; int a; int b; char pad1[0xE0 - 0x6C]; } S_5ED0;

/**
 * Sets a fast work buffer and its size (options +0x64, +0x68) and applies the options.
 *
 * SNDPLATFORM_init uses it as the DTS encoder's work area (typically the scratchpad) when it is big enough, saving and
 * restoring it around each encode. No callers in the game.
 *
 * @param firstValue  the buffer
 * @param secondValue  its size
 * @return 0
 */
int Memory_SetHeapFastRam(int firstValue, int secondValue) {
    S_5ED0 sysOpts;
    SNDSYS_getopts(&sysOpts);
    sysOpts.a = firstValue;
    sysOpts.b = secondValue;
    SNDSYS_setopts_view(&sysOpts);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", Memory_SetHeapThreshold);
#ifdef SKIP_ASM
void SNDSYS_setopts_5F18(SNDSYSOPTS *) __asm__("SNDSYS_setopts");

/**
 * Sets device 0's heap threshold: threshold * 100 into set.sndheapthreshold (options byte +0x4B), then applies the
 * options.
 *
 * SNDSYS_getopts defaults the byte to 90. No callers in the game.
 *
 * @param index  the device (only DEVICE_MAIN)
 * @param value  the threshold (0-1)
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for another device
 */
int Memory_SetHeapThreshold(int index, float value) {
    SNDSYSOPTS opts;
    if (index == DEVICE_MAIN) {
        SNDSYS_getopts(&opts);
        opts.set.sndheapthreshold = (int)(value * 100.0f);
        SNDSYS_setopts_5F18(&opts);
        return RESULT_OK;
    }
    return RESULT_ERR_INVOPT;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/ssys", Memory_GetHeapThreshold);
#ifdef SKIP_ASM
/**
 * Reads device 0's heap threshold: set.sndheapthreshold (options byte +0x4B) times 0.01. No callers in the game.
 *
 * @param index  the device (only DEVICE_MAIN)
 * @param outValue  receives the threshold (0 for another device)
 * @return RESULT_OK, or RESULT_ERR_INVOPT (-5) for another device
 */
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
typedef struct { char pad0[0xCC]; int a; int b; char pad1[0xE0 - 0xD4]; } S_5FD0;

/**
 * Installs the sound library's function-profiler hooks: stores @p firstValue and @p secondValue in the options' vector
 * block (SNDSYSVEC profileenter / profileleave, options +0xCC / +0xD0) and applies the options.
 *
 * Nothing in this build calls the hooks back. No callers in the game.
 *
 * @param firstValue  the hook for function entry (profileenter)
 * @param secondValue  the hook for function exit (profileleave)
 * @return 0
 */
int Profile_SetFunctionProfiler(int firstValue, int secondValue) {
    S_5FD0 sysOpts;
    SNDSYS_getopts(&sysOpts);
    sysOpts.a = firstValue;
    sysOpts.b = secondValue;
    SNDSYS_setopts_view(&sysOpts);
    return 0;
}
#endif
