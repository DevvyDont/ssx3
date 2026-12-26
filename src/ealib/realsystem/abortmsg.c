#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "eevarargs.h"
#include "ealib/filesys.h"
#include "ealib/real.h"
#include "ealib/system.h"
#include "libc.h"

#ifdef SKIP_ASM
void REAL_restore(void);
void REAL_exit(void);
#endif

//100%
INCLUDE_ASM("ealib/realsystem/abortmsg", REAL_abortmessage);
#ifdef SKIP_ASM
/**
 * Formats an abort message and hands it to the installed abort handler.
 *
 * Formats into a 512-byte buffer (empty for a null @p fmt) and calls the handler in REALabortmessage with "%s" and
 * the text. The default handler is SYSTEM_abortmessage(), which prints it and exits.
 *
 * @param fmt  printf-style format, or 0; the arguments follow
 */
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
    REALabortmessage[0]("%s", buf);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/abortmsg", SYSTEM_abortmessage);
#ifdef SKIP_ASM
extern void PRINT_string_60E8(int, char *, ...) __asm__("PRINT_string");
extern char str_ERROR_pct_s[];
extern char str_FILE_pct_s_LINE_pct_d[];

/**
 * Prints "ERROR: " and a formatted message, plus the recorded source file and line when set, then exits the
 * program.
 *
 * @param fmt  printf-style format, or 0 for no message
 */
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
    PRINT_string_60E8(2, str_ERROR_pct_s, buf);
    if (REALabortfilename[0] != 0) {
        PRINT_string_60E8(2, str_FILE_pct_s_LINE_pct_d, REALabortfilename[0], REALabortlinenum[0]);
    }
    REAL_exit();
}
#endif
