#ifndef EALIB_EALIB_H
#define EALIB_EALIB_H

// EA's library code around ealib.

struct FILEOPERATION_def;
struct HANDLE_def;
struct REQUESTSTRUCTtag;
struct sCond;
struct sSel;
struct sSelSet;
struct sTblEnt;

#ifdef __cplusplus
extern "C" {
#endif
extern char currentdirectory[256];
extern char* CDdevicename;
extern float coeff_table[];
extern int DEBUG_breakEnabled[];
extern int gotcaps;
extern int hashcollision;
extern int inctable[];
extern int opcount;
extern void* pFileDeviceMem;
extern int reentry;
extern int stream_requestidcounter[];
extern int Temporal_Reference_Base[];
extern int Temporal_Reference_GOP_Reset[];
extern unsigned char freekey;
extern unsigned int bitmask[];

// memset as EA's library declares it: with another type for the size it is never the compiler's builtin, so clearing 16
// aligned bytes is a call too.
void* memset_call(void* dst, int value, int size) __asm__("memset");

int compare(unsigned short* key, void* entry);
int fi_cmp(const void* lhs, const void* rhs);
int SFILTER_rsf(void* pstate, int frames, void* psrc, void* pdst, int req);
int inbetween(unsigned int start, unsigned int end, unsigned int addr);
int randrange(int range);
struct FILEOPERATION_def* reserveop(void);
struct HANDLE_def* reservehandle(void);
struct REQUESTSTRUCTtag* locaterequest(int requestId);
void crossfade(float* curBuf, float* nextBuf, float* out, int n, int k);
void DEBUG_breakIfEnabled(void);
void iSNDcalcvol(int chanIndex);
void SNDI_precalcaztospkrvol(void);
void MIX_setlowpass(int voice, float leakage);
void SNDMIXI_destroyFxGraph(void);
void sceSifInitRpc(int);
void lpcSynthesisFilter(int blockCount, const float* coefs, float* history, float* samples);
void SORT_shell(int n, int* keys, int* vals);
void* func_0041605C(void* dst, const void* src, unsigned int n);     // newlib's memcpy
void Util_MemCpy(void* dst, void* src, int n);
#ifdef __cplusplus
}
#endif

#endif // EALIB_EALIB_H
