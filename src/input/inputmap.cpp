#include "common.h"
#include "input/inputpad.h"
#include "input/inputmap.h"
#include "input/inputparse.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"

//100%
INCLUDE_ASM("input/inputmap", init__9cInputMapi);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d), like cMemMan_alloc.
extern "C" void MEM_fill(void* dst, unsigned int value, int size);

/**
 * Initialises an input map with room for a number of compiled statements.
 *
 * Allocates the statement offset table ("InputMapTable", count words) and fills it with -1 (no code yet), and
 * clears the op-code buffer pointer (+0x14), its capacity (+0xC) and its used size (+0x10).
 *
 * @param count  number of statement slots (input state ids)
 */
void cInputMap::init(int count)
{
    MaxMaps = count;
    MapOffset = (int*)operator_new(count * 4, "InputMapTable", 0, 0);
    MEM_fill(MapOffset, 0xFFFFFFFF, MaxMaps * 4);
    OpCodeBuf = 0;
    OpCodeLen = 0;
    OpCodeTop = 0;
}
#endif

//100%
INCLUDE_ASM("input/inputmap", purge__9cInputMap);
#ifdef SKIP_ASM
/**
 * Frees an input map's statement offset table and op-code buffer.
 *
 * Frees MapOffset (+0x4) and the op-code buffer (+0x14) with cMemMan_free when they are set. The pointers are not
 * cleared afterwards. Nothing calls it.
 */
void cInputMap::purge()
{
    void *buffer = MapOffset;
    if (buffer != 0) {
        cMemMan_free(buffer);
    }
    buffer = (void*)OpCodeBuf;
    if (buffer != 0) {
        cMemMan_free(buffer);
    }
}
#endif
//100%
INCLUDE_ASM("input/inputmap", loadMapFile1__9cInputMapPCc);
#ifdef SKIP_ASM
void cInputMap_loadMapFile_vvi(void* self, void* data, int size) __asm__("loadMapFile__9cInputMapPCci");
extern "C" void* FILE_loadsize(const char* path, int* size, int a2);

/**
 * Loads an input map script from a file and compiles it into the map.
 *
 * Reads the whole file with FILE_loadsize (flag 0x100), passes the text and its size to loadMapFile__9cInputMapPCci
 * and then
 * frees the buffer. Nothing calls it.
 *
 * @param path  the map file's path (On Tour fn)
 */
void cInputMap::loadMapFile1(const char* path)
{
    int size;
    void* data = FILE_loadsize(path, &size, 0x100);
    cInputMap_loadMapFile_vvi(this, data, size);
    if (data != 0) {
        cMemMan_free(data);
    }
}
#endif

//100%
INCLUDE_ASM("input/inputmap", loadMapFile__9cInputMapPCci);
#ifdef SKIP_ASM
/**
 * Creates the parser for an input-map script that is already in memory.
 *
 * Allocates a cInputMapParser ("InputParser", 0x109EC bytes) over the text and keeps it at +0x8; the parser's
 * constructor parses the whole file. Statements are compiled later with cInputMap::compileMap().
 *
 * @param mem  the map file's text
 * @param len  the text's length in bytes
 */
void cInputMap::loadMapFile(void* mem, void* len)
{
    Parser = new ("InputParser", 0x100, 0) cInputMapParser(mem, len);
}
#endif

//100%
INCLUDE_ASM("input/inputmap", compileMap__9cInputMapiPCc);
#ifdef SKIP_ASM
/**
 * Compiles one named statement of the loaded map file into the map's op-code buffer.
 *
 * First makes sure at least 256 words are free, growing the buffer by 1024 words ("TempOpCodes") and copying
 * the old code across. Then records where the statement's code starts in the offset table and appends what
 * compileStatement__15cInputMapParserPCcP12tInputOpCodei16eButtonModifiers() emits.
 *
 * @param idx  statement slot (input state id) that receives the code
 * @param src  name of the statement in the map file
 */
void cInputMap::compileMap(int idx, const char* src)
{
    if (OpCodeLen - OpCodeTop < 0x100) {
        int newCap = OpCodeLen + 0x400;
        int* buf = (int*)operator_new(newCap * 4, "TempOpCodes", 0x100, 0);
        if ((int*)OpCodeBuf != 0) {
            MEM_copy(buf, (int*)OpCodeBuf, OpCodeLen * 4);
            if ((int*)OpCodeBuf != 0) {
                cMemMan_free((int*)OpCodeBuf);
            }
        }
        OpCodeBuf = (tInputOpCode*)buf;
        OpCodeLen = newCap;
    }
    MapOffset[idx] = OpCodeTop;
    OpCodeTop += Parser->compileStatement(src, (int*)&OpCodeBuf[OpCodeTop], OpCodeLen - OpCodeTop, 5);
}
#endif

//100%
INCLUDE_ASM("input/inputmap", purgeMapFile__9cInputMap);
#ifdef SKIP_ASM
// PORT: operator new with tag args bound by asm label

/**
 * Frees the map file's parser and trims the op-code buffer to the code actually compiled.
 *
 * Deletes the parser (+0x8), copies the used words into a new buffer of exactly that size ("InputOpCodes"),
 * frees the old one and sets the capacity to the used size.
 */
void cInputMap::purgeMapFile()
{
    if ((int*)Parser != 0) {
        operator_delete((int*)Parser);
    }
    Parser = 0;
    void* copy = operator_new(OpCodeTop << 2, "InputOpCodes", 0, 0);
    MEM_copy(copy, OpCodeBuf, OpCodeTop << 2);
    if (OpCodeBuf != 0) {
        cMemMan_free(OpCodeBuf);
    }
    OpCodeBuf = (tInputOpCode*)copy;
    OpCodeLen = OpCodeTop;
}
#endif

//100%
INCLUDE_ASM("input/inputmap", getValue__9cInputMapP9cInputPadi);
#ifdef SKIP_ASM
/**
 * Evaluates one compiled map statement against a controller pad and returns its value.
 *
 * Builds a local evaluator (cInputExec) and runs cInputExec::execute() on the op-code stream at the statement's offset.
 *
 * @param inputPad  the controller pad to read (On Tour cInputPad*)
 * @param id  statement slot (input state id) to evaluate
 * @return the statement's value
 */
float cInputMap::getValue(cInputPad* inputPad, int id)
{
    cInputExec parser;
    return parser.execute(inputPad, &OpCodeBuf[MapOffset[id]]);
}
#endif

//100%
INCLUDE_ASM("input/inputmap", getValue1__9cInputMapP9cInputPadi16eButtonModifiersffffffff);
#ifdef SKIP_ASM
/**
 * Evaluates one compiled map statement against a controller pad with a default button modifier and eight config values.
 *
 * Like cInputMap::getValue, but before running the statement through cInputExec::execute it stores @p modifier as the evaluator's
 * default button modifier (DefaultButtonModifier) and @p config0..@p config7 as its config values 1..8 (Config[1..8];
 * config 0 always reads 0).
 * Called by cInput::getValue1, the cInput wrapper beside cInput_getValue.
 *
 * @param inputPad  the controller pad to read (On Tour cInputPad*)
 * @param stateId  statement slot (input state id) to evaluate
 * @param modifier  the button modifier used for buttons the script leaves unqualified (On Tour eButtonModifiers)
 * @param config0  config value 1 (On Tour c0)
 * @param config1  config value 2
 * @param config2  config value 3
 * @param config3  config value 4
 * @param config4  config value 5
 * @param config5  config value 6
 * @param config6  config value 7
 * @param config7  config value 8 (On Tour c7)
 * @return the statement's value
 */
float cInputMap::getValue1(cInputPad* inputPad, int stateId, int modifier, float config0, float config1, float config2,
                           float config3, float config4, float config5, float config6, float config7)
{
    cInputExec parser;
    parser.DefaultButtonModifier = modifier;
    parser.Config[1] = config0;
    parser.Config[2] = config1;
    parser.Config[3] = config2;
    parser.Config[4] = config3;
    parser.Config[5] = config4;
    parser.Config[6] = config5;
    parser.Config[7] = config6;
    parser.Config[8] = config7;
    return parser.execute(inputPad, &OpCodeBuf[MapOffset[stateId]]);
}
#endif

//100%
INCLUDE_ASM("input/inputmap", getState__9cInputMapP9cInputPadi);
#ifdef SKIP_ASM
/**
 * Evaluates one compiled map statement against a controller pad and tells whether it is nonzero.
 *
 * Same evaluation as cInputMap::getValue().
 *
 * @param inputPad  the controller pad to read (On Tour cInputPad*)
 * @param id  statement slot (input state id) to evaluate
 * @return true when the statement's value is not 0.0
 */
bool cInputMap::getState(cInputPad* inputPad, int id)
{
    cInputExec parser;
    return parser.execute(inputPad, &OpCodeBuf[MapOffset[id]]) != 0.0f;
}
#endif

//100%
INCLUDE_ASM("input/inputmap", getState1__9cInputMapP9cInputPadi16eButtonModifiersffffffff);
#ifdef SKIP_ASM
/**
 * Tells whether one compiled map statement is nonzero for a controller pad, with a default button modifier and eight
 * config values.
 *
 * Same evaluation as cInputMap::getValue1 (modifier into DefaultButtonModifier, config values into Config[1..8]),
 * compared with 0.0 like
 * cInputMap::getState. Called by cInput::getState1, the cInput wrapper beside cInput_getState.
 *
 * @param inputPad  the controller pad to read (On Tour cInputPad*)
 * @param stateId  statement slot (input state id) to evaluate
 * @param modifier  the button modifier used for buttons the script leaves unqualified (On Tour eButtonModifiers)
 * @param config0  config value 1 (On Tour c0)
 * @param config1  config value 2
 * @param config2  config value 3
 * @param config3  config value 4
 * @param config4  config value 5
 * @param config5  config value 6
 * @param config6  config value 7
 * @param config7  config value 8 (On Tour c7)
 * @return true when the statement's value is not 0.0
 */
bool cInputMap::getState1(cInputPad* inputPad, int stateId, int modifier, float config0, float config1, float config2,
                          float config3, float config4, float config5, float config6, float config7)
{
    cInputExec parser;
    parser.DefaultButtonModifier = modifier;
    parser.Config[1] = config0;
    parser.Config[2] = config1;
    parser.Config[3] = config2;
    parser.Config[4] = config3;
    parser.Config[5] = config4;
    parser.Config[6] = config5;
    parser.Config[7] = config6;
    parser.Config[8] = config7;
    return parser.execute(inputPad, &OpCodeBuf[MapOffset[stateId]]) != 0.0f;
}
#endif
