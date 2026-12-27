#ifndef LUNO_LUNOFUNC_H
#define LUNO_LUNOFUNC_H
#pragma interface

// A compiled Luno script ("chunk") and a reference to one of its functions. The names' sources: docs/classes/luno.md.

#include "layout.h"

class cBxReplayFrame;

// One function of a chunk.
struct tFunctionRecord {
    int ChunkOffset;                // 0x0
    int StartAddress;               // 0x4 its first instruction, in words after the header
    int NumRegisters;               // 0x8
    int NumCallParams;              // 0xC the most C function arguments it has pushed at a time
};

CHECK_OFFSET(tFunctionRecord, ChunkOffset, 0x0);
CHECK_OFFSET(tFunctionRecord, StartAddress, 0x4);
CHECK_OFFSET(tFunctionRecord, NumRegisters, 0x8);
CHECK_OFFSET(tFunctionRecord, NumCallParams, 0xC);
CHECK_SIZE(tFunctionRecord, 0x10);

// The start of a chunk. The instruction words follow it, up to the function table.
struct tChunkHeader {
    int Signature;                  // 0x0
    int FunctionOffset;             // 0x4 bytes from the chunk's start to its tFunctionRecord array
    int LiteralOffset;              // 0x8
    int ChunkSize;                  // 0xC

    const tFunctionRecord* getFunctions() const                 // (name ours)
    {
        return (const tFunctionRecord*)((const char*)this + FunctionOffset);
    }
};

CHECK_OFFSET(tChunkHeader, Signature, 0x0);
CHECK_OFFSET(tChunkHeader, FunctionOffset, 0x4);
CHECK_OFFSET(tChunkHeader, LiteralOffset, 0x8);
CHECK_OFFSET(tChunkHeader, ChunkSize, 0xC);
CHECK_SIZE(tChunkHeader, 0x10);

namespace luno {

class cLunoFunc {
public:
    const tChunkHeader* Chunk;      // 0x0
    int FuncNum;                    // 0x4 the function's index in the chunk's table

    cLunoFunc()
    {
        Chunk = 0;
        FuncNum = 0;
    }
    cLunoFunc(const char* data, int funcNum) { init(data, funcNum); }

    void init(const char* data, int funcNum)
    {
        Chunk = (const tChunkHeader*)data;
        FuncNum = funcNum;
    }
    // In a replay the chunk is its distance from base: the script may be loaded somewhere else by then.
    void writeToReplayFrame(cBxReplayFrame* data, const char* base) const;
    void readFromReplayFrame(cBxReplayFrame* data, const char* base);
};

CHECK_OFFSET(cLunoFunc, Chunk, 0x0);
CHECK_OFFSET(cLunoFunc, FuncNum, 0x4);
CHECK_SIZE(cLunoFunc, 0x8);

} // namespace luno

typedef luno::cLunoFunc luno_cLunoFunc;

#endif /* LUNO_LUNOFUNC_H */
