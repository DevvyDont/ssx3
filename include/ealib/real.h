#ifndef EALIB_REAL_H
#define EALIB_REAL_H

// EA's library code around real.

#ifdef __cplusplus
extern "C" {
#endif
extern char* REALabortfilename;
extern int REALabortflag __attribute__((section(".bss")));
extern int REALabortlinenum;
extern void (*REALabortmessage)(char* format, char* message);

void REAL_abortmessage(const char* fmt, ...);
void REAL_addexit(void (*exitFunc)(void));
void REAL_exit(void);
void REAL_restore(void);
#ifdef __cplusplus
}
#endif

#endif // EALIB_REAL_H
