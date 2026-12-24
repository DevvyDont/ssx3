#include "common.h"
#include "bx/math3d.h"
#include "util/objectinterface.h"
#include "render/ps2graphicsman.h"
#include "ui/uithing.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "visualfx/avalanche.h"
#include "bx/memnew.h"
#include "libc.h"
#include "util/consoleconfig.h"
#include "util/menu.h"
#include "util/bxmemcard.h"
#include "util/bxps2memcard.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("util/commdata", put_float);
#ifdef SKIP_ASM
// PORT: later callers in the unit declare put_float as void; bound by asm label with its real int return.
int put_float_impl(signed char **stream, float v) __asm__("put_float");

// A float and its bit pattern (put_float writes the bits).
union uFloatBits {
    float f;
    unsigned int u;
};

/**
 * Writes @p value to the byte stream @p stream as 4 little-endian bytes of its bit pattern and advances the stream.
 *
 * @param stream  pointer to the write cursor
 * @param value  the float to write
 * @return 4, the bytes written
 */
int put_float_impl(signed char **stream, float value)
{
    uFloatBits floatBits;
    floatBits.f = value;
    unsigned int bits = floatBits.u;
    signed char *cursor = *stream;
    cursor[0] = bits;
    cursor[1] = bits >> 8;
    cursor[2] = bits >> 16;
    cursor[3] = bits >> 24;
    *stream += 4;
    return 4;
}
#endif
//100%
INCLUDE_ASM("util/commdata", put_uint);
#ifdef SKIP_ASM
/**
 * Writes @p value to the byte stream @p stream as 4 little-endian bytes and advances the stream.
 *
 * @param stream  pointer to the write cursor
 * @param value  the value to write
 * @return 4, the bytes written
 */
extern "C" int put_uint(signed char **stream, unsigned int value)
{
    signed char *cursor = *stream;
    cursor[0] = value;
    cursor[1] = value >> 8;
    cursor[2] = value >> 16;
    cursor[3] = value >> 24;
    *stream += 4;
    return 4;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/commdata", put_t3Vector);
#ifdef SKIP_ASM
extern "C" void put_float(void* self, float v);

/**
 * Writes the 3 floats of @p vec3 to the byte stream @p self (put_float each).
 *
 * @param vec3  three floats
 * @return 12, the bytes written
 */
extern "C" int put_t3Vector(void* self, float* vec3)
{
    int i;
    for (i = 0; i < 3; i++) {
        put_float(self, vec3[i]);
    }
    return 0xC;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/commdata", put_t4Vector);
#ifdef SKIP_ASM
/**
 * Writes the 4 floats of @p vec4 to the byte stream @p self (put_float each).
 *
 * @param vec4  four floats
 * @return 16, the bytes written
 */
extern "C" int put_t4Vector(void* self, float* vec4)
{
    int i;
    for (i = 0; i < 4; i++) {
        put_float(self, vec4[i]);
    }
    return 0x10;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/commdata", put_t4Matrix);
#ifdef SKIP_ASM
/**
 * Writes the 16 floats of @p matrix to the byte stream @p self (put_float each).
 *
 * @param matrix  a 4x4 float matrix
 * @return 64, the bytes written
 */
extern "C" int put_t4Matrix(void* self, float* matrix)
{
    int i;
    for (i = 0; i < 16; i++) {
        put_float(self, matrix[i]);
    }
    return 0x40;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/commdata", put_tQuaternion);
#ifdef SKIP_ASM
/**
 * Writes the 4 floats of @p quat to the byte stream @p self, element 3 first, then elements 0, 1 and 2 (put_float
 * each).
 *
 * @param quat  four floats
 * @return 16, the bytes written
 */
extern "C" int put_tQuaternion(void* self, float* quat)
{
    put_float(self, quat[3]);
    put_float(self, quat[0]);
    put_float(self, quat[1]);
    put_float(self, quat[2]);
    return 0x10;
}
#endif
//100%
INCLUDE_ASM("util/commdata", put_char);
#ifdef SKIP_ASM
/**
 * Writes the byte @p value to the byte stream @p stream and advances it by one.
 *
 * @param stream  pointer to the write cursor
 * @param value  the byte
 * @return 1
 */
extern "C" int put_char(signed char **stream, signed char value) {
    **stream = value;
    *stream += 1;
    return 1;
}
#endif
//100%
INCLUDE_ASM("util/commdata", put_string);
#ifdef SKIP_ASM
/**
 * Writes the string @p str and its terminating 0 to the byte stream @p out (put_char per byte; strlen is
 * re-evaluated every iteration).
 *
 * @param out  pointer to the write cursor
 * @param str  the string
 * @return the bytes written, strlen + 1
 */
extern "C" int put_string(signed char** out, const char* str)
{
    unsigned int i;
    int n = 0;
    for (i = 0; i < strlen(str); i++) {
        n += put_char(out, str[i]);
    }
    put_char(out, 0);
    return n + 1;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/commdata", put_data);
#ifdef SKIP_ASM
/**
 * Writes a sized data block to the byte stream @p out: the block's byte count (put_uint), then that many bytes of
 * its data (put_char).
 *
 * @param out  pointer to the write cursor
 * @param pp  reference to the block pointer (a count, then a byte pointer)
 * @return the bytes written, 4 + count
 */
extern "C" int put_data(signed char** out, tCommDataBlock** pp)
{
    unsigned int i;
    int n = put_uint(out, (*pp)->Size);
    for (i = 0; i < (*pp)->Size; i++) {
        n += put_char(out, (*pp)->Data[i]);
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("util/commdata", get_float);
#ifdef SKIP_ASM
extern "C" int get_float_2510(unsigned char **pp, float *out) __asm__("get_float");
/**
 * Reads a little-endian 32-bit float from a byte stream and advances the cursor.
 *
 * @param pp   pointer to the read cursor, moved forward 4 bytes
 * @param out  receives the float
 * @return 4, the number of bytes read
 */
extern "C" int get_float_2510(unsigned char **pp, float *out) {
    unsigned char *bytes = *pp;
    union { unsigned int u; float f; } x;
    x.u = (bytes[3] << 24) | (bytes[2] << 16) | (bytes[1] << 8) | bytes[0];
    *out = x.f;
    *pp += 4;
    return 4;
}
#endif

//100%
INCLUDE_ASM("util/commdata", get_uint);
#ifdef SKIP_ASM
/**
 * Reads a little-endian 32-bit unsigned integer from a byte stream and advances the cursor.
 *
 * @param pp   pointer to the read cursor, moved forward 4 bytes
 * @param out  receives the value
 * @return 4, the number of bytes read
 */
extern "C" int get_uint(unsigned char **pp, unsigned int *out) {
    unsigned char *bytes = *pp;
    *out = (bytes[3] << 24) | (bytes[2] << 16) | (bytes[1] << 8) | bytes[0];
    *pp += 4;
    return 4;
}
#endif

//100%
INCLUDE_ASM("util/commdata", get_t3Vector);
#ifdef SKIP_ASM
extern "C" int get_float_25A0(void*, void*) __asm__("get_float");
/**
 * Reads a three-float vector from a comms data stream.
 *
 * @param src  the stream position
 * @param out  receives the vector
 * @return number of bytes read
 */
extern "C" int get_t3Vector(void *src, t3Vector *out) {
    t3Vector vec;
    int total = 0;
    int i;
    float *component = &vec.x;
    for (i = 0; i < 3; i++) {
        total += get_float_25A0(src, component);
        component++;
    }
    *out = vec;
    return total;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/commdata", get_t4Vector);
#ifdef SKIP_ASM
extern "C" int get_float(int, int);

/**
 * Reads four floats from a byte stream into four consecutive floats (four get_float calls).
 *
 * @param src  the read cursor, advanced 16 bytes
 * @param out  receives the four floats
 * @return the bytes read (16)
 */
extern "C" int get_t4Vector(int src, int out) {
    int temp_2;
    int outCursor;
    int remaining;
    int total;

    outCursor = out;
    remaining = 3;
    total = 0;
    do {
        temp_2 = get_float(src, outCursor);
        outCursor += 4;
        remaining -= 1;
        total += temp_2;
    } while (remaining >= 0);
    return total;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/commdata", get_t4Matrix);
#ifdef SKIP_ASM
/**
 * Reads sixteen floats from a byte stream into sixteen consecutive floats (16 get_float calls).
 *
 * @param src  the read cursor, advanced 64 bytes
 * @param out  receives the floats
 * @return the bytes read (64)
 */
extern "C" int get_t4Matrix(int src, int out) {
    int temp_2;
    int outCursor;
    int remaining;
    int total;

    outCursor = out;
    remaining = 0xF;
    total = 0;
    do {
        temp_2 = get_float(src, outCursor);
        outCursor += 4;
        remaining -= 1;
        total += temp_2;
    } while (remaining >= 0);
    return total;
}
#endif

//100%
INCLUDE_ASM("util/commdata", get_tQuaternion);
#ifdef SKIP_ASM
extern "C" int get_float_26F8(void*, void*) __asm__("get_float");
/**
 * Reads four floats from a byte stream into a 16-byte aligned vector, the first one read going to the last component.
 *
 * The floats are read in the order w, x, y, z (four get_float calls) and stored as x, y, z, w.
 *
 * @param src  the read cursor, advanced 16 bytes
 * @param out  receives the vector
 * @return the bytes read (16)
 */
extern "C" int get_tQuaternion(void *src, tQuaternion *out) {
    float readW, readX, readY, readZ;
    tQuaternion result;
    int total;
    total = get_float_26F8(src, &readW);
    total += get_float_26F8(src, &readX);
    total += get_float_26F8(src, &readY);
    total += get_float_26F8(src, &readZ);
    result.w = readW;
    result.x = readX;
    result.y = readY;
    result.z = readZ;
    *out = result;
    return total;
}
#endif

//100%
INCLUDE_ASM("util/commdata", get_char);
#ifdef SKIP_ASM
/**
 * Reads one byte from a byte stream and advances the cursor.
 *
 * get_string and get_data read with it.
 *
 * @param cursor  the read cursor, advanced 1 byte
 * @param out  receives the byte
 * @return 1, the bytes read
 */
extern "C" int get_char(unsigned char **cursor, unsigned char *out) {
    *out = **cursor;
    *cursor += 1;
    return 1;
}
#endif

//100%
INCLUDE_ASM("util/commdata", get_string);
#ifdef SKIP_ASM
extern char get_string_buffer[];
/**
 * Reads a null-terminated string from a byte stream into a newly allocated copy.
 *
 * Copies bytes into the static buffer get_string_buffer until a 0 or 1000 bytes (a string cut at 1000 is terminated at
 * byte 999), allocates that many bytes named "Comm String" (type 0x100) and copies the text there.
 *
 * @param src  pointer to the read cursor, advanced past the bytes read
 * @param out  receives the new string
 * @return the number of bytes read, including the terminator
 */
extern "C" int get_string(unsigned char **src, char **out) {
    int n = 0;
    char curChar = 1;
    do {
        n += get_char(src, (unsigned char*)&curChar);
        get_string_buffer[n - 1] = curChar;
    } while (curChar != 0 && n < 1000);
    if (n == 1000) get_string_buffer[999] = 0;
    char *copy = (char*)operator_new(n, "Comm String", 0x100, 0);
    *out = copy;
    strcpy(copy, get_string_buffer);
    return n;
}
#endif

//100%
INCLUDE_ASM("util/commdata", get_data);
#ifdef SKIP_ASM
extern "C" int get_uint_2868(unsigned char **, void *) __asm__("get_uint");
/**
 * Reads a length-prefixed byte block from a comms data stream into a new "Comm Data Block".
 *
 * @param src  the stream position, advanced past the block
 * @param out  receives the new block (count and "Comm Data" bytes)
 * @return number of bytes read
 */
extern "C" int get_data(unsigned char **src, tCommDataBlock **out) {
    unsigned int i = 0;
    tCommDataBlock *newData = (tCommDataBlock*)cMemMan_alloc(8, "Comm Data Block", 0x100, 0);
    newData->Size = 0;
    newData->Data = 0;
    *out = newData;
    int total = get_uint_2868(src, newData);
    tCommDataBlock *reloaded = *out;
    reloaded->Data = (char*)operator_new(reloaded->Size, "Comm Data", 0x100, 0);
    tCommDataBlock *current = *out;
    for (i = 0; i < current->Size; i++) {
        total += get_char(src, (unsigned char*)&current->Data[i]);
        current = *out;
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("util/commdata", func_002D2948);
#ifdef SKIP_ASM
/**
 * Returns its first argument.
 *
 * It is variadic: the prologue stores the other argument registers (integer and float) to the stack and nothing reads
 * them. Nothing in the build references it; func_002D4080 is the same code.
 *
 * @return @p self
 */
extern "C" int func_002D2948(int self, ...) {
    return self;
}
#endif
