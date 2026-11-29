#include "common.h"
#include "bx/blockman.h"

#include "bx/bigfile.h"

//100%
INCLUDE_ASM("bx/bigfile", cBigFile_cBigFile__FP8cBigFile);
#ifdef SKIP_ASM
/**
 * Constructs a closed big file: no handle (-1) and the open flag cleared.
 */
cBigFile::cBigFile()
{
    Mounted = 0;
    Handle = -1;
}
#endif

//100%
INCLUDE_ASM("bx/bigfile", cBigFile_cBigFile1__FP8cBigFile);
#ifdef SKIP_ASM
/**
 * Constructs a big file and opens it at once.
 *
 * Sets the handle to -1 and the open flag to 0, then opens @p name with memory class @p memtype (open; the load
 * screens pass 0x100).
 *
 * @param name  the archive's path
 * @param memtype  the memory class passed to open
 */
cBigFile::cBigFile(const char* name, int memtype)
{
    Mounted = 0;
    Handle = -1;
    open(name, memtype);
}
#endif


//100%
INCLUDE_ASM("bx/bigfile", _$_8cBigFile);
#ifdef SKIP_ASM
/**
 * Destroys a big file: closes it.
 */
cBigFile::~cBigFile()
{
    close();
}
#endif

extern "C" void FILESYS_delbigsync(void* handle, int arg);

//100%
INCLUDE_ASM("bx/bigfile", cBigFile_close__FP8cBigFile);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// The unit declares FILESYS_delbigsync as returning void; it returns int (the result is tested).
int FILESYS_delbigsync_ret(int handle, int arg) __asm__("FILESYS_delbigsync");

/**
 * Closes the big file if it is open (FILESYS_delbigsync with 100) and marks it closed.
 *
 * @return 1 when it was not open or closed cleanly, otherwise 0
 */
int cBigFile::close()
{
    int result = 1;
    if (Mounted != 0) {
        result = FILESYS_delbigsync_ret(Handle, 100) != 0;
    }
    Mounted = 0;
    return result;
}
#endif

//100%
INCLUDE_ASM("bx/bigfile", cBigFile_open);
#ifdef SKIP_ASM
extern int MEM_defaultClass;
extern "C" int FILESYS_existssync(const char* name, int a1);
extern "C" int FILESYS_addbigsync(const char* name, int memtype, int a2, cBigFile* out);

// PORT: the unit declares cBigFile_open(cBigFile*) returning void; the body takes
// (self, name, memtype) and returns field_0x4. Bound by asm label.

/**
 * Opens a big (archive) file in a memory class, if it exists.
 *
 * The memory class is set in MEM_defaultClass for the duration of the open (FILESYS_addbigsync) and then restored.
 *
 * @param name  the big file's path (On Tour bigname)
 * @param memtype  memory class for its data
 * @return 1 when the file is open, otherwise 0
 */
int cBigFile::open(const char* name, int memtype)
{
    if (FILESYS_existssync(name, 100) == 0) {
        return 0;
    }
    int saved = MEM_defaultClass;
    MEM_defaultClass = memtype;
    if (FILESYS_addbigsync(name, memtype, 100, this) != 0) {
        Mounted = 1;
    }
    MEM_defaultClass = saved;
    return Mounted;
}
#endif

//100%
INCLUDE_ASM("bx/bigfile", cBlockMan_cBlockMan__FPv);
#ifdef SKIP_ASM
/**
 * Constructs an empty block manager: no memory, size or groups, and an alignment (+0x10) of 16.
 *
 * Called on gBlockMan during static initialisation.
 */
cBlockMan::cBlockMan()
{
    Memory = 0;
    Allignment = 0x10;
    MemorySize = 0;
    Groups = 0;
    NumGroups = 0;
}
#endif

//100%
INCLUDE_ASM("bx/bigfile", cBlockMan_allignSize);
#ifdef SKIP_ASM
/**
 * Rounds a size up to a multiple of the block manager's alignment (+0x10).
 *
 * cBlockMan_init uses it for the block sizes and the total memory size.
 *
 * @param size  the size in bytes
 * @return @p size rounded up
 */
int cBlockMan::allignSize(int size)
{
    int align = Allignment;
    return align * ((size + align - 1) / align);
}
#endif

