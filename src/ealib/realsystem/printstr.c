#include "common.h"
#include "eevarargs.h"
#include "ealib/filesys.h"
#include "ealib/printstr.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_movedevice);
#ifdef SKIP_ASM
/**
 * Switches a debug print device on or off.
 *
 * Copies bit 0 of @p enable into bit 0 of the device's flags (PRINTdevicelist entry +0x8).
 *
 * @param device  the device index
 * @param enable  nonzero to enable
 */
void PRINT_movedevice(int device, int enable) {
    PRINTDEVICEINFO* temp_4;

    temp_4 = &PRINTdevicelist[device];
    temp_4->enabled = enable & 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_movechannel);
#ifdef SKIP_ASM
/**
 * Switches a debug print channel (or a group of them) on or off.
 *
 * @p channel 0 sets all 64 channels, 1 the channels whose group flag (real) is set, any other value that one channel.
 *
 * @param channel  the channel (0: all, 1: flagged group)
 * @param enable  nonzero to enable
 */
void PRINT_movechannel(int channel, int enable) {
    int i;
    if (channel == 0) {
        for (i = 0; i < 64; i++) {
            PRINTchannellist[i].enabled = (enable != 0);
        }
    } else if (channel == 1) {
        for (i = 0; i < 64; i++) {
            if (PRINTchannellist[i].real) {
                PRINTchannellist[i].enabled = (enable != 0);
            }
        }
    } else {
        PRINTchannellist[channel].enabled = (enable != 0);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_init);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Initialises the debug print devices and channels once.
 *
 * When PRINTinitialized is 0: sets it, switches the 8 devices and 64 channels off, clears the entries of devices
 * 4..7 and channels 14..63, then enables channel 2 and device 2 with PRINT_setchannelstate(2, 1) and
 * PRINT_setdevicestate(2, 1).
 */
void PRINT_init(void) {
    int i;
    if (PRINTinitialized == 0) {
        PRINTinitialized = 1;
        for (i = 0; i < 8; i++) {
            PRINTdevicelist[i].enabled = 0;
        }
        for (i = 0; i < 64; i++) {
            PRINTCHANNELINFO *channel = &PRINTchannellist[i];
            channel->enabled = 0;
        }
        for (i = 4; i < 8; i++) {
            PRINTdevicelist[i].name = 0;
            PRINTdevicelist[i].func = 0;
        }
        for (i = 14; i < 64; i++) {
            PRINTCHANNELINFO *channel = &PRINTchannellist[i];
            channel->name = 0;
            channel->real = 0;
        }
        PRINT_setchannelstate(2, 1);
        PRINT_setdevicestate(2, 1);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_restore);
#ifdef SKIP_ASM
extern int PRINTinitialized_5C60[4] __asm__("PRINTinitialized");

/**
 * Marks the debug print system uninitialised.
 *
 * Clears PRINTinitialized when it is set, so the next print call runs PRINT_init again. Nothing in the build calls it.
 */
void PRINT_restore(void) {
    if (PRINTinitialized_5C60[0] != 0) {
        PRINTinitialized_5C60[0] = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_vstring);
#ifdef SKIP_ASM
extern int PRINTinitialized_5C78[] __asm__("PRINTinitialized");

void PRINT_vstring_5C78(int, char *, va_list) __asm__("PRINT_vstring");
/**
 * Formats a message into an 8 KB buffer and passes it to every enabled print handler, if the channel is
 * enabled.
 *
 * Sets the print system up on first use.
 *
 * @param idx  the print channel (On Tour PRINTCHANNEL channel)
 * @param fmt  printf-style format
 * @param ap  the arguments (va_list)
 */
void PRINT_vstring_5C78(int idx, char *fmt, va_list ap) {
    char buf[0x2000];
    int i;
    if (PRINTinitialized_5C78[0] == 0) {
        PRINT_init();
    }
    if (PRINTchannellist[idx].enabled) {
        vsprintf(buf, fmt, ap);
        for (i = 0; i < 8; i++) {
            PRINTDEVICEINFO *device = &PRINTdevicelist[i];
            if (device->enabled) {
                if (device->func) {
                    device->func(idx, buf);
                }
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_string);
#ifdef SKIP_ASM
extern void PRINT_vstring(char *, const char *, va_list);

/**
 * Formats a message and sends it to the debug print outputs.
 *
 * Passes its variable arguments to PRINT_vstring(), which formats into an 8 KB buffer and hands the text to
 * every enabled output when the channel is enabled. Despite its type, @p dst is that channel number: callers
 * pass 2 (SYSTEM_abortmessage, memstd).
 *
 * @param dst  debug channel number, declared as a char pointer
 * @param fmt  printf-style format; the arguments follow
 */
void PRINT_string(char *dst, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    PRINT_vstring(dst, fmt, ap);
    va_end(ap);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_string1);
#ifdef SKIP_ASM
extern void PRINT_vstring_5D78(int, int, va_list) __asm__("PRINT_vstring");

/**
 * Prints a printf-style message on print channel 2.
 *
 * @param format  the format (const char*, passed as int; On Tour format)
 */
void PRINT_string1(int format, ...) {
    va_list ap;
    va_start(ap, format);
    PRINT_vstring_5D78(2, format, ap);
    va_end(ap);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_setdevicestate);
#ifdef SKIP_ASM
struct S_5DC8 { int a; int b; int c; };
extern int PRINTinitialized_5DC8[] __asm__("PRINTinitialized");
extern struct S_5DC8 PRINTdevicelist_5DC8[] __asm__("PRINTdevicelist");

/**
 * Enables or disables a debug print device, initialising printing first if needed.
 *
 * Only acts on a device that is present in PRINTdevicelist.
 *
 * @param device  the device index
 * @param enable  nonzero to enable
 */
void PRINT_setdevicestate(int device, int enable) {
    if (PRINTdevicelist_5DC8[device].b != 0) {
        if (PRINTinitialized_5DC8[0] == 0) {
            PRINT_init();
        }
        PRINT_movedevice(device, enable);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_getdevicestate);
#ifdef SKIP_ASM
extern int PRINTinitialized_1008[] __asm__("PRINTinitialized");

/**
 * Tells whether a debug print device is enabled.
 *
 * Runs PRINT_init first when printing is not set up, then returns bit 0 of the device's flags (PRINTdevicelist entry,
 * +8). Nothing in the build calls it.
 *
 * @param device  the device index (0-7)
 * @return 1 when the device is enabled, 0 otherwise
 */
int PRINT_getdevicestate(int device) {
    PRINTDEVICEINFO* entry;
    if (PRINTinitialized_1008[0] == 0) {
        PRINT_init();
    }
    entry = &PRINTdevicelist[device];
    return entry->enabled;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_setdevicename);
#ifdef SKIP_ASM
struct S_5E88 { int a; int b; int c; };
extern struct S_5E88 PRINTdevicelist_5E88[] __asm__("PRINTdevicelist");
extern int PRINTinitialized_5E88[] __asm__("PRINTinitialized");

/**
 * Installs a debug print device: its name and its output routine.
 *
 * Runs PRINT_init first when printing is not set up, then stores @p deviceName and @p outputFunc in the device's PRINTdevicelist entry
 * (+0 and +4; device 2 is preset to "debugger" with PRINT_debuggerfunc). The device's enable flag is left as it was. Nothing
 * in the build calls it.
 *
 * @param device  the device index (0-7)
 * @param deviceName  the device name
 * @param outputFunc  the routine that receives (channel, text) for every message
 */
void PRINT_setdevicename(int device, int deviceName, int outputFunc) {
    if (PRINTinitialized_5E88[0] == 0) {
        PRINT_init();
    }
    PRINTdevicelist_5E88[device].a = deviceName;
    PRINTdevicelist_5E88[device].b = outputFunc;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_setchannelstate);
#ifdef SKIP_ASM
extern int PRINTinitialized_1008[] __asm__("PRINTinitialized");

/**
 * Enables or disables a debug print channel, initialising printing first if needed.
 *
 * @param channel  the channel (0: all, 1: flagged group)
 * @param enable  nonzero to enable
 */
void PRINT_setchannelstate(int channel, int enable) {
    if (PRINTinitialized_1008[0] == 0) {
        PRINT_init();
    }
    PRINT_movechannel(channel, enable);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_getchannelstate);
#ifdef SKIP_ASM
struct P_5F48 { int a; int b; };
extern struct P_5F48 PRINTchannellist_5F48[] __asm__("PRINTchannellist");
extern int PRINTinitialized_5F48[] __asm__("PRINTinitialized");

/**
 * Tells whether a debug print channel is enabled.
 *
 * Runs PRINT_init first when printing is not set up, then returns bit 0 of the channel's flags (PRINTchannellist entry,
 * +4). Nothing in the build calls it.
 *
 * @param channel  the channel index (0-63)
 * @return 1 when the channel is enabled, 0 otherwise
 */
int PRINT_getchannelstate(int channel) {
    if (PRINTinitialized_5F48[0] == 0) {
        PRINT_init();
    }
    return (PRINTchannellist_5F48 + channel)->b & 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_setchannelname);
#ifdef SKIP_ASM
extern int PRINTchannellist_0E08[] __asm__("PRINTchannellist");
extern int PRINTinitialized_1008[] __asm__("PRINTinitialized");

/**
 * Sets a debug print channel's name.
 *
 * Runs PRINT_init first when printing is not set up, then stores @p channelName in the channel's PRINTchannellist entry (+0;
 * the preset ones are "all", "real", "alert", "general" and so on). Nothing in the build calls it.
 *
 * @param channel  the channel index (0-63)
 * @param channelName  the channel name
 */
void PRINT_setchannelname(int channel, int channelName) {
    if (PRINTinitialized_1008[0] == 0) {
        PRINT_init();
    }
    PRINTchannellist_0E08[channel * 2] = channelName;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_todevice);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
typedef struct { int a; void (*fn)(int, int); int c; } E_5FF0;
extern int PRINTinitialized_5FF0[] __asm__("PRINTinitialized");
extern E_5FF0 PRINTdevicelist_5FF0[] __asm__("PRINTdevicelist");

/**
 * Sends text straight to one debug print device.
 *
 * Runs PRINT_init first when printing is not set up, then calls the device's output routine (PRINTdevicelist entry +4)
 * with @p channel and @p text when it has one, whether or not the device or channel is enabled. Nothing in the build calls it.
 *
 * @param i  the device index (0-7)
 * @param channel  the channel number passed to the routine
 * @param text  the text
 */
void PRINT_todevice(int i, int channel, int text) {
    E_5FF0 *deviceEntry;
    if (PRINTinitialized_5FF0[0] == 0) PRINT_init();
    if (PRINTdevicelist_5FF0[i].fn != 0) {
        deviceEntry = &PRINTdevicelist_5FF0[i];
        deviceEntry->fn(channel, text);
    }
}
#endif
