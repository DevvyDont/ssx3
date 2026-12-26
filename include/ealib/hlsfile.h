#ifndef EALIB_HLSFILE_H
#define EALIB_HLSFILE_H

// SCATTERREQUEST: one scatter load of REAL core's high-level file system (FILE_scatterload: load several named files
// into several buffers as one FILESYS_atomic operation). EA source: realcore/source/file/cmn/hlsfile.cpp (SSX On Tour:
// realcore 1.06.00; FILE_scatterload(int num, const char** names, void** buffers, int flags) keeps a local
// `SCATTERREQUEST req`). Retail code: unit ealib/realfile/hlsfile (FILE_scatterload and its atomic callback
// scatterloadatom).
//
// Names, member order and offsets: [O] On Tour struct SCATTERREQUEST (0x14); [U] retail scatterloadatom (the callback
// FILE_scatterload passes &req to) loops num times and FILE_loadz()s names[i] with flags into buffers[i].
// C struct. Tags: [O] SSX On Tour's DWARF; [U] retail use.

#include "layout.h"

#ifndef __cplusplus
typedef struct SCATTERREQUEST SCATTERREQUEST;
typedef struct FILEREQUEST FILEREQUEST;
#endif

struct SCATTERREQUEST {
    int num;                        // 0x00 [O]; [U] the loop bound
    const char** names;             // 0x04 [O]; [U] names[i] is loaded
    void** buffers;                 // 0x08 [O]; [U] into buffers[i]
    int flags;                      // 0x0C [O]; [U] FILE_loadz's flags
    int abortflag;                  // 0x10 [O]
};

CHECK_OFFSET(SCATTERREQUEST, num, 0x00);
CHECK_OFFSET(SCATTERREQUEST, names, 0x04);
CHECK_OFFSET(SCATTERREQUEST, buffers, 0x08);
CHECK_OFFSET(SCATTERREQUEST, flags, 0x0C);
CHECK_OFFSET(SCATTERREQUEST, abortflag, 0x10);
CHECK_SIZE(SCATTERREQUEST, 0x14);

// FILEREQUEST: the argument block of a single-file high-level load (0x14 [O]: On Tour's FILE_loadsize(const char* name,
// int* size, int flags) keeps a local `FILEREQUEST req` and hands it to FILESYS_atomic). [U] FILE_load / FILE_loadsize
// store name, abortflag 1 and flags; the z variants (FILE_loadz, FILE_loadsizez) store abortflag 0; loadfilesizeatom
// returns the size in parm. Names, member order and offsets: [O].
struct FILEREQUEST {
    const char* name;               // 0x00 [O]; [U] the path
    void* location;                 // 0x04 [O]
    int parm;                       // 0x08 [O]; [U] loadfilesizeatom stores the file size
    int abortflag;                  // 0x0C [O]; [U] 1 from FILE_load / FILE_loadsize, 0 from the z variants
    int flags;                      // 0x10 [O]; [U] the allocation flags (FILESYSOPTS::malloc)
};

CHECK_OFFSET(FILEREQUEST, name, 0x00);
CHECK_OFFSET(FILEREQUEST, location, 0x04);
CHECK_OFFSET(FILEREQUEST, parm, 0x08);
CHECK_OFFSET(FILEREQUEST, abortflag, 0x0C);
CHECK_OFFSET(FILEREQUEST, flags, 0x10);
CHECK_SIZE(FILEREQUEST, 0x14);

#ifdef __cplusplus
extern "C" {
#endif
extern int sync_priority;

// Whole files, at once: the caller waits. A name with a z: without the abort that the others ask for if it fails, which
// nothing in this build does.
int FILE_exists(char* name);
int FILE_size(const char* name);
int FILE_sizez(const char* name);
void* FILE_load(const char* name, int memFlags);
void* FILE_loadz(const char* name, int memFlags);
void* FILE_loadsize(const char* name, int* sizeOut, int memFlags);
void* FILE_loadsizez(const char* name, int* sizeOut, int memFlags);
int FILE_loadat(const char* name, void* address, int maxsize);
int FILE_loadatz(const char* name, void* address, int maxsize);
int FILE_scatterload(int fileCount, const char** names, void** buffers, int memFlags);
int FILE_scatterloadz(int fileCount, const char** names, void** buffers, int memFlags);
void* FILE_loadbigheader(const char* name, int memFlags);
void* FILE_loadbigheaderz(const char* name, int memFlags);
unsigned int FILE_save(char* name, char* data, int len);
unsigned int FILE_savez(char* name, char* data, int len);

// The same for files that RefPack may have packed (realfile/loadpack).
int FILE_unpacksize(const char* name);
int FILE_unpacksizez(const char* name);
void* FILE_loadpack(const char* name, int memFlags);
void* FILE_loadpackz(const char* name, int memFlags);
int FILE_loadpackat(const char* name, void* dst, int max);
int FILE_loadpackatz(const char* name, void* dst, int max);

// BIG archives (realfile/locatbig). header: the start of the archive, up to BIG_sizeofheader.
enum { kBIGTYPE_NONE = 0, kBIGTYPE_C0FB = 1, kBIGTYPE_BIGF = 2, kBIGTYPE_BIG = 3 };     // BIG_typeofheader; names ours
int BIG_typeofheader(void* header);
int BIG_sizeofheader(void* header);
int BIG_debuginfo(void* header, int* num, int* tag);
int BIG_version(void* header);
int BIG_count(void* header);
int BIG_stricmp(char* lhs, char* rhs);
char* BIG_locateentry(void* header, char* name, int index, int* offset, int* size);     // by name, or by index for
                                                                                        //      name 0
char* BIG_locateentryz(void* header, char* name, int index, int* offset, int* size);
int BIG_locateoffset(void* header, char* name);
int BIG_locateoffsetz(void* header, char* name);
void* BIG_pointer(void* header, int index);
void* BIG_pointerz(void* header, int index);
void* BIG_locate(void* header, char* name);
void* BIG_locatez(void* header, char* name);
void BIG_locatemany(void* header, char* names, void** out);
char* BIG_name(void* header, int index, char* dst);
char* BIG_namez(void* header, int index, char* dst);
#ifdef __cplusplus
}
#endif

#endif /* EALIB_HLSFILE_H */
