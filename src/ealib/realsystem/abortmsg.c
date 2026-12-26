#include "common.h"
#include "ealib/printstr.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "eevarargs.h"
#include "ealib/filesys.h"
#include "ealib/real.h"
#include "ealib/system.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/realsystem/abortmsg", REAL_abortmessage);
#ifdef SKIP_ASM
// Formats an abort message and hands it to the installed abort handler.
void REAL_abortmessage(const char *fmt, ...) {
    char buf[0x200];
    if (fmt) {
        va_list ap;
        va_start(ap, fmt);
        vsprintf(buf, fmt, ap);
        va_end(ap);
    } else {
        buf[0] = 0;
    }
    REALabortmessage("%s", buf);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/abortmsg", SYSTEM_abortmessage);
#ifdef SKIP_ASM
extern char str_ERROR_pct_s[];
extern char str_FILE_pct_s_LINE_pct_d[];

// Prints "ERROR: " and a formatted message, plus the recorded source file and line when set, then exits the program.
void SYSTEM_abortmessage(char *fmt, ...) {
    char buf[512];
    if (fmt != 0) {
        va_list ap;
        va_start(ap, fmt);
        vsprintf(buf, fmt, ap);
        va_end(ap);
    } else {
        buf[0] = 0;
    }
    PRINT_string(2, str_ERROR_pct_s, buf);
    if (REALabortfilename != 0) {
        PRINT_string(2, str_FILE_pct_s_LINE_pct_d, REALabortfilename, REALabortlinenum);
    }
    REAL_exit();
}
#endif
