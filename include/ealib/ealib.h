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
extern int availablefilesystems[];
extern int DEBUG_breakEnabled[];
extern int freequeue[];
extern int gotcaps;
extern int hashcollision[];
extern int inctable[];
extern int mpeg2_picture_coding_type[];
extern int mpeg2_picture_structure[];
extern int mpeg2_temporal_reference[];
extern int mpeg2_top_field_first[];
extern int opcount;
extern int pFileDeviceMem[];
extern int reentry;
extern int stream_requestidcounter[];
extern int sync_priority[];
extern int Temporal_Reference_Base[];
extern int Temporal_Reference_GOP_Reset[];
extern unsigned char freekey;
extern unsigned char mpeg2_scan[];
extern unsigned int bitmask[];

int compare(unsigned short* key, void* entry);
int fi_cmp(unsigned int* lhs, unsigned int* rhs);
int func_003B43C0(int, int, int);
int func_003CB540(void* pstate, int frames, void* psrc, void* pdst, int req);
int func_003D7418(unsigned char* arg0);
int func_003D88C8(struct sSelSet*, unsigned char*, struct sSel*, struct sCond*, struct sTblEnt*);
int func_003E4648(int fileIndex, int buffer, int fileOffset, int byteCount);
int inbetween(unsigned int start, unsigned int end, unsigned int addr);
int randrange(int range);
struct FILEOPERATION_def* reserveop(void);
struct HANDLE_def* reservehandle(void);
struct REQUESTSTRUCTtag* locaterequest(int requestId);
void crossfade(float* curBuf, float* nextBuf, float* out, int n, int k);
void DEBUG_breakIfEnabled(void);
void func_003BA7B0(int chanIndex);
void func_003BC0B0(void);
void func_003C38E0(int);
void func_003C8D00(int voice, float leakage);
void func_003CBEC8(void);
void func_00426408(int);
void loadfilereadcallback(int request, int status, int* job);
void lpcSynthesisFilter(int blockCount, const float* coefs, float* history, float* samples);
void newrequestid(unsigned char* req);
void readsamples(char* bs, int flag, float* out, int stride);
void SORT_shell(int n, int* keys, int* vals);
void Util_MemCpy(void* dst, void* src, int n);
void* queuefetch(void** queue);
#ifdef __cplusplus
}
#endif

#endif // EALIB_EALIB_H
