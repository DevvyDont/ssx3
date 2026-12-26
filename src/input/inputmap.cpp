#include "common.h"
#include "input/inputpad.h"
#include "input/inputmap.h"
#include "input/inputparse.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/hlsfile.h"
#include "ealib/mem.h"

//100%
INCLUDE_ASM("input/inputmap", init__9cInputMapi);
#ifdef SKIP_ASM
// PORT: the fill value is unsigned here; mem/memfill.h has it as int, which loads -1 with another instruction.
extern "C" void MEM_fill(void* dst, unsigned int value, int size);

// Room for count statements, none of them compiled yet.
void cInputMap::init(int count)
{
    MaxMaps = count;
    MapOffset = new ("InputMapTable", 0, 0) int[count];
    MEM_fill(MapOffset, 0xFFFFFFFF, MaxMaps * sizeof(int));
    OpCodeBuf = 0;
    OpCodeLen = 0;
    OpCodeTop = 0;
}
#endif

//100%
INCLUDE_ASM("input/inputmap", purge__9cInputMap);
#ifdef SKIP_ASM
void cInputMap::purge()
{
    if (MapOffset != 0) {
        cMemMan_free(MapOffset);
    }
    if (OpCodeBuf != 0) {
        cMemMan_free(OpCodeBuf);
    }
}
#endif

//100%
INCLUDE_ASM("input/inputmap", loadMapFile1__9cInputMapPCc);
#ifdef SKIP_ASM
void cInputMap::loadMapFile1(const char* path)
{
    int size;
    char* data = (char*)FILE_loadsize(path, &size, 0x100);
    loadMapFile(data, size);
    if (data != 0) {
        cMemMan_free(data);
    }
}
#endif

//100%
INCLUDE_ASM("input/inputmap", loadMapFile__9cInputMapPCci);
#ifdef SKIP_ASM
// Reads a map script. Its statements are compiled one by one after this (compileMap), then purgeMapFile lets it go.
void cInputMap::loadMapFile(const char* mem, int len)
{
    Parser = new ("InputParser", 0x100, 0) cInputMapParser(mem, len);
}
#endif

//100%
INCLUDE_ASM("input/inputmap", compileMap__9cInputMapiPCc);
#ifdef SKIP_ASM
// Compiles the script's statement src as map idx.
void cInputMap::compileMap(int idx, const char* src)
{
    if (OpCodeLen - OpCodeTop < 256) {
        int newlen = OpCodeLen + 1024;
        tInputOpCode* codes = new ("TempOpCodes", 0x100, 0) tInputOpCode[newlen];
        if (OpCodeBuf != 0) {
            MEM_copy(codes, OpCodeBuf, OpCodeLen * sizeof(tInputOpCode));
            if (OpCodeBuf != 0) {
                cMemMan_free(OpCodeBuf);
            }
        }
        OpCodeBuf = codes;
        OpCodeLen = newlen;
    }
    MapOffset[idx] = OpCodeTop;
    OpCodeTop += Parser->compileStatement(src, &OpCodeBuf[OpCodeTop], OpCodeLen - OpCodeTop, kButtonModifier_Default);
}
#endif

//100%
INCLUDE_ASM("input/inputmap", purgeMapFile__9cInputMap);
#ifdef SKIP_ASM
// All is compiled: the script goes, and the code gets a buffer of its own size.
void cInputMap::purgeMapFile()
{
    if (Parser != 0) {
        operator_delete((int*)Parser);
    }
    Parser = 0;
    tInputOpCode* codes = new ("InputOpCodes", 0, 0) tInputOpCode[OpCodeTop];
    MEM_copy(codes, OpCodeBuf, OpCodeTop * sizeof(tInputOpCode));
    if (OpCodeBuf != 0) {
        cMemMan_free(OpCodeBuf);
    }
    OpCodeBuf = codes;
    OpCodeLen = OpCodeTop;
}
#endif

//100%
INCLUDE_ASM("input/inputmap", getValue__9cInputMapP9cInputPadi);
#ifdef SKIP_ASM
float cInputMap::getValue(cInputPad* inputPad, int id)
{
    cInputExec exec;
    return exec.execute(inputPad, &OpCodeBuf[MapOffset[id]]);
}
#endif

//100%
INCLUDE_ASM("input/inputmap", getValue1__9cInputMapP9cInputPadi16eButtonModifiersffffffff);
#ifdef SKIP_ASM
// With what a button without a modifier stands for, and the script's arg0 to arg7.
float cInputMap::getValue1(cInputPad* inputPad, int id, eButtonModifiers modifier, float c0, float c1, float c2,
                           float c3, float c4, float c5, float c6, float c7)
{
    cInputExec exec;
    exec.DefaultButtonModifier = modifier;
    exec.Config[kConfig_FirstArg + 0] = c0;
    exec.Config[kConfig_FirstArg + 1] = c1;
    exec.Config[kConfig_FirstArg + 2] = c2;
    exec.Config[kConfig_FirstArg + 3] = c3;
    exec.Config[kConfig_FirstArg + 4] = c4;
    exec.Config[kConfig_FirstArg + 5] = c5;
    exec.Config[kConfig_FirstArg + 6] = c6;
    exec.Config[kConfig_FirstArg + 7] = c7;
    return exec.execute(inputPad, &OpCodeBuf[MapOffset[id]]);
}
#endif

//100%
INCLUDE_ASM("input/inputmap", getState__9cInputMapP9cInputPadi);
#ifdef SKIP_ASM
bool cInputMap::getState(cInputPad* inputPad, int id)
{
    cInputExec exec;
    return exec.execute(inputPad, &OpCodeBuf[MapOffset[id]]) != 0.0f;
}
#endif

//100%
INCLUDE_ASM("input/inputmap", getState1__9cInputMapP9cInputPadi16eButtonModifiersffffffff);
#ifdef SKIP_ASM
bool cInputMap::getState1(cInputPad* inputPad, int id, eButtonModifiers modifier, float c0, float c1, float c2,
                          float c3, float c4, float c5, float c6, float c7)
{
    cInputExec exec;
    exec.DefaultButtonModifier = modifier;
    exec.Config[kConfig_FirstArg + 0] = c0;
    exec.Config[kConfig_FirstArg + 1] = c1;
    exec.Config[kConfig_FirstArg + 2] = c2;
    exec.Config[kConfig_FirstArg + 3] = c3;
    exec.Config[kConfig_FirstArg + 4] = c4;
    exec.Config[kConfig_FirstArg + 5] = c5;
    exec.Config[kConfig_FirstArg + 6] = c6;
    exec.Config[kConfig_FirstArg + 7] = c7;
    return exec.execute(inputPad, &OpCodeBuf[MapOffset[id]]) != 0.0f;
}
#endif
