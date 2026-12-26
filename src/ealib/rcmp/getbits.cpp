#include "common.h"
#include "ai/player.h"
#include "ealib/rcmpbase.h"
#include "ealib/ps2sonycodec.h"
#include "ealib/filesys.h"
#include "ealib/mpeg2.h"

#ifdef SKIP_ASM
struct layer_data;
extern layer_data* ld __asm__("D_0050A088") __attribute__((section(".bss")));
#endif

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Error__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the parser's error report, with its output removed.
 *
 * Called with an error text by sequence_scalable_extension ("temporal scalability not implemented") and picture_temporal_scalable_extension
 * ("temporal scalability not supported").
 */
void Error(void* self)
{
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/getbits", RCMP_isMpegChunkTag);
#ifdef SKIP_ASM
/**
 * Tells whether a chunk tag belongs to the MPEG codec ("MPCh" or "MPCd").
 *
 * Compares with the two tags in RCMP_mpegChunkTags. Called by RCMP_AV_PLAYER::getVideoChunk on each stream block's big-endian tag.
 *
 * @param chunkTag  the four-character tag as a big-endian word
 * @return true for an MPEG chunk
 */
extern "C" bool RCMP_isMpegChunkTag(int chunkTag)
{
    unsigned int i;
    for (i = 0; i < 2; i++) {
        if (RCMP_mpegChunkTags[i] == chunkTag) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Initialize_Buffer);
#ifdef SKIP_ASM
struct layer_data;


/**
 * Points the MPEG bit reader at new data and fills its bit buffer.
 *
 * Sets the read pointer (Rdptr) of the bit reader at ld to the data, clears the bit buffer (Bfr, next bit in the top
 * bit) and its count of valid bits (Incnt) and fills them with Flush_Buffer(0). Called by the
 * Sony codec's Init PS2_SONY_CODEC_INTERNAL::Init.
 *
 * @param data  the MPEG data
 */
extern "C" void Initialize_Buffer(void* data)
{
    layer_data* reader = ld;
    reader->Rdptr = (unsigned char*)data;
    reader->Incnt = 0;
    reader->Bfr = 0;
    Flush_Buffer(0);
}
#endif

struct layer_data;

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Show_Bits);
#ifdef SKIP_ASM
/**
 * Returns the next bits of the MPEG bit reader without consuming them.
 *
 * Shifts the bit buffer (ld->Bfr) right by 32 - n.
 *
 * @param numBits  how many bits (1..32)
 * @return the bits, right-aligned
 */
extern "C" unsigned int Show_Bits(int numBits)
{
    return ld->Bfr >> (unsigned int)(-numBits);
}
#endif

extern "C" unsigned int Get_Bits(int);

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Get_Bits1__FPv);
#ifdef SKIP_ASM
/**
 * Reads one bit from the MPEG bit reader.
 *
 * Calls Get_Bits(1); the argument is unused. Called by extra_bit_information.
 *
 * @return the bit
 */
unsigned int Get_Bits1(void* self)
{
    return Get_Bits(1);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Flush_Buffer);
#ifdef SKIP_ASM
// Reads the next byte into the bit buffer; taking the reader by reference matches the target's register copy.
static inline void FillByte_1290(layer_data*& r, int c)
{
    r->Bfr |= *r->Rdptr++ << (24 - c);
}

/**
 * Consumes bits from the MPEG bit reader and refills it a byte at a time.
 *
 * Shifts the bit buffer left by n, then while fewer than 25 bits remain ORs in the next byte at bit 24 - count and adds
 * 8. Never checks for the end of the data.
 *
 * @param n  how many bits to drop
 */
// Drops n bits from the bit buffer and refills it a byte at a time.
extern "C" void Flush_Buffer(int n)
{
    layer_data* reader = ld;
    reader->Bfr <<= n;
    int bitCount = reader->Incnt - n;
    while (bitCount < 25) {
        FillByte_1290(reader, bitCount);
        bitCount += 8;
    }
    ld->Incnt = bitCount;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/getbits", Get_Bits);
#ifdef SKIP_ASM
/**
 * Reads and consumes n bits from the MPEG bit reader.
 *
 * Show_Bits then Flush_Buffer (mpeg2decode getbits.c: unsigned int Get_Bits(int N)).
 *
 * @param n  how many bits
 * @return the bits, right-aligned
 */
extern "C" unsigned int Get_Bits(int n)
{
    unsigned int bits = Show_Bits(n);
    Flush_Buffer(n);
    return bits;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Flush_Buffer32);
#ifdef SKIP_ASM
// Reads the next byte into the bit buffer; taking the reader by reference matches the target's register copy.
static inline void FillByte_1340(layer_data*& r, int c)
{
    r->Bfr |= *r->Rdptr++ << (24 - c);
}

/**
 * Consumes all 32 bits of the MPEG bit reader's buffer and refills it.
 *
 * Clears the buffer, subtracts 32 from the count and refills a byte at a time. Called by Get_Bits32 and
 * extension_and_user_data.
 */
// Drops the whole 32-bit buffer and refills it a byte at a time.
extern "C" void Flush_Buffer32(void)
{
    layer_data* reader = ld;
    reader->Bfr = 0;
    int bitCount = reader->Incnt - 32;
    while (bitCount < 25) {
        FillByte_1340(reader, bitCount);
        bitCount += 8;
    }
    ld->Incnt = bitCount;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/getbits", Get_Bits32);
#ifdef SKIP_ASM
/**
 * Reads and consumes 32 bits from the MPEG bit reader.
 *
 * Show_Bits(32) then Flush_Buffer32. Called by Get_Hdr to read start codes.
 *
 * @return the 32 bits
 */
extern "C" unsigned int Get_Bits32(void)
{
    unsigned int bits = Show_Bits(0x20);
    Flush_Buffer32();
    return bits;
}
#endif
