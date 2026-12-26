#include "common.h"
#include "ai/player.h"
#include "ealib/rcmpbase.h"
#include "ealib/ps2sonycodec.h"
#include "ealib/filesys.h"
#include "ealib/mpeg2.h"

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Error__FPv);
#ifdef SKIP_ASM
// Does nothing: the parser's error report, with its output removed.
void Error(void* self)
{
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/getbits", RCMP_isMpegChunkTag);
#ifdef SKIP_ASM
// Tells whether a chunk tag belongs to the MPEG codec ("MPCh" or "MPCd").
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
// Points the MPEG bit reader at new data and fills its bit buffer.
extern "C" void Initialize_Buffer(void* data)
{
    layer_data* reader = mpeg2_ld;
    reader->Rdptr = (unsigned char*)data;
    reader->Incnt = 0;
    reader->Bfr = 0;
    Flush_Buffer(0);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Show_Bits);
#ifdef SKIP_ASM
// Returns the next bits of the MPEG bit reader without consuming them.
extern "C" unsigned int Show_Bits(int numBits)
{
    return mpeg2_ld->Bfr >> (unsigned int)(-numBits);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Get_Bits1__FPv);
#ifdef SKIP_ASM
// Reads one bit from the MPEG bit reader.
unsigned int Get_Bits1(void* self)
{
    return Get_Bits(1);
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Flush_Buffer);
#ifdef SKIP_ASM
// Reads the next byte into the bit buffer; the reference is how retail copies the register.
static inline void fillByte(layer_data*& r, int c)
{
    r->Bfr |= *r->Rdptr++ << (24 - c);
}

// Consumes bits from the MPEG bit reader and refills it a byte at a time. Never checks for the end of the data.
extern "C" void Flush_Buffer(int n)
{
    layer_data* reader = mpeg2_ld;
    reader->Bfr <<= n;
    int bitCount = reader->Incnt - n;
    while (bitCount < 25) {
        fillByte(reader, bitCount);
        bitCount += 8;
    }
    mpeg2_ld->Incnt = bitCount;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/getbits", Get_Bits);
#ifdef SKIP_ASM
// Reads and consumes n bits from the MPEG bit reader.
extern "C" int Get_Bits(int n)
{
    unsigned int bits = Show_Bits(n);
    Flush_Buffer(n);
    return bits;
}
#endif

//100%
INCLUDE_ASM("ealib/rcmp/getbits", Flush_Buffer32);
#ifdef SKIP_ASM
// Consumes all 32 bits of the MPEG bit reader's buffer and refills it.
extern "C" void Flush_Buffer32(void)
{
    layer_data* reader = mpeg2_ld;
    reader->Bfr = 0;
    int bitCount = reader->Incnt - 32;
    while (bitCount < 25) {
        fillByte(reader, bitCount);
        bitCount += 8;
    }
    mpeg2_ld->Incnt = bitCount;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/rcmp/getbits", Get_Bits32);
#ifdef SKIP_ASM
// Reads and consumes 32 bits from the MPEG bit reader.
extern "C" unsigned int Get_Bits32(void)
{
    unsigned int bits = Show_Bits(0x20);
    Flush_Buffer32();
    return bits;
}
#endif
