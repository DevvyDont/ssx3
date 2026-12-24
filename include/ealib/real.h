#ifndef EALIB_REAL_H
#define EALIB_REAL_H

// EA's library code around real.

#ifdef __cplusplus
extern "C" {
#endif
extern char* REALabortfilename[];
extern int REALabortflag[];
extern int REALabortlinenum[];
extern void (*REALabortmessage[])(char*, char*);

void REAL_abortmessage(const char* fmt, ...);
void REAL_addexit(int exitFunc);
void REAL_exit(void);
void REAL_restore(void);
#ifdef __cplusplus
}
#endif

#endif // EALIB_REAL_H
