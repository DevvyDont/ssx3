#include "common.h"
#include "eevarargs.h"
#include "ealib/filesys.h"
#include "ealib/printstr.h"
#include "libc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_movedevice);
#ifdef SKIP_ASM
// Switches a debug print device on or off.
void PRINT_movedevice(int device, int enable) {
    PRINTDEVICEINFO* temp_4;

    temp_4 = &PRINTdevicelist[device];
    temp_4->enabled = enable & 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_movechannel);
#ifdef SKIP_ASM
// Switches a debug print channel (or a group of them) on or off. channel 0 sets all 64 channels, 1 the channels whose
// group flag (real) is set, any other value that one channel.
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
// Initialises the debug print devices and channels once.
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
// Marks the debug print system uninitialised. Nothing calls it.
void PRINT_restore(void) {
    if (PRINTinitialized != 0) {
        PRINTinitialized = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_vstring);
#ifdef SKIP_ASM
// Formats a message into an 8 KB buffer and passes it to every enabled print handler, if the channel is enabled.
void PRINT_vstring(int channel, const char *format, va_list ap) {
    char buf[0x2000];
    int i;
    if (PRINTinitialized == 0) {
        PRINT_init();
    }
    if (PRINTchannellist[channel].enabled) {
        vsprintf(buf, format, ap);
        for (i = 0; i < 8; i++) {
            PRINTDEVICEINFO *device = &PRINTdevicelist[i];
            if (device->enabled) {
                if (device->func) {
                    device->func(channel, buf);
                }
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_string);
#ifdef SKIP_ASM
// Formats a message and sends it to the debug print outputs.
void PRINT_string(int channel, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    PRINT_vstring(channel, fmt, ap);
    va_end(ap);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_string1);
#ifdef SKIP_ASM
// Prints a printf-style message on print channel 2.
void PRINT_string1(const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    PRINT_vstring(2, format, ap);
    va_end(ap);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_setdevicestate);
#ifdef SKIP_ASM
// Enables or disables a debug print device, initialising printing first if needed.
void PRINT_setdevicestate(int device, int enable) {
    if (PRINTdevicelist[device].func != 0) {
        if (PRINTinitialized == 0) {
            PRINT_init();
        }
        PRINT_movedevice(device, enable);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_getdevicestate);
#ifdef SKIP_ASM
// Tells whether a debug print device is enabled. Nothing calls it.
int PRINT_getdevicestate(int device) {
    PRINTDEVICEINFO* entry;
    if (PRINTinitialized == 0) {
        PRINT_init();
    }
    entry = &PRINTdevicelist[device];
    return entry->enabled;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_setdevicename);
#ifdef SKIP_ASM
// Installs a debug print device: its name and its output routine. Nothing calls it.
void PRINT_setdevicename(int device, const char *name, void (*func)(int, char *)) {
    if (PRINTinitialized == 0) {
        PRINT_init();
    }
    PRINTdevicelist[device].name = name;
    PRINTdevicelist[device].func = func;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_setchannelstate);
#ifdef SKIP_ASM
// Enables or disables a debug print channel, initialising printing first if needed.
void PRINT_setchannelstate(int channel, int enable) {
    if (PRINTinitialized == 0) {
        PRINT_init();
    }
    PRINT_movechannel(channel, enable);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_getchannelstate);
#ifdef SKIP_ASM
// Tells whether a debug print channel is enabled. Nothing calls it.
int PRINT_getchannelstate(int channel) {
    if (PRINTinitialized == 0) {
        PRINT_init();
    }
    return PRINTchannellist[channel].enabled;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_setchannelname);
#ifdef SKIP_ASM
// Sets a debug print channel's name. Nothing calls it.
void PRINT_setchannelname(int channel, const char *name) {
    if (PRINTinitialized == 0) {
        PRINT_init();
    }
    PRINTchannellist[channel].name = name;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/printstr", PRINT_todevice);
#ifdef SKIP_ASM
// Sends text straight to one debug print device. Nothing calls it.
void PRINT_todevice(int i, int channel, char *text) {
    PRINTDEVICEINFO *device;
    if (PRINTinitialized == 0) PRINT_init();
    if (PRINTdevicelist[i].func != 0) {
        device = &PRINTdevicelist[i];
        device->func(channel, text);
    }
}
#endif
