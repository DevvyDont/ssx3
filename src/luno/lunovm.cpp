#include "luno/lunovm.h"
#include "common.h"
#include "vtable.h"
#include "pc_hook.h"
#include "bx/memnew.h"
#include "luno/lunoop.h"
#include "replay/bxreplayframe.h"

#include "lunovar.inl"

//100%
INCLUDE_ASM("luno/lunovm", calcCRC16);
#ifdef SKIP_ASM
extern unsigned short calcCRC16_table[];

// CRC-16/IBM (polynomial 0xA001, reflected) with a start value of its own. Nothing calls it.
extern "C" unsigned int calcCRC16(const unsigned char* data, int len)
{
    const unsigned char* end = data + len;
    unsigned int crc = 0xFBEA;
    while (data < end) {
        crc = calcCRC16_table[(*data++ ^ crc) & 0xFF] ^ (crc >> 8);
    }
    return crc;
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", lunoMessages__Fv);
#ifdef SKIP_ASM
// What is left of an error message: a script called a function that is not there.
int lunoMessages()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", __Q24luno7cLunoVM);
#ifdef SKIP_ASM
luno::cLunoVM::cLunoVM()
{
}
#endif

// Unused.
extern "C" void func_002224B0(void)
{
}

//100%
INCLUDE_ASM("luno/lunovm", run__Q24luno7cLunoVMRCQ24luno9cLunoFuncRCQ24luno10cLunoTableRQ24luno8cLunoVar);
#ifdef SKIP_ASM
// Both take the register count of the chunk's first function, whichever one they run.
void luno::cLunoVM::run(const cLunoFunc& func, const cLunoTable& global, cLunoVar& retVar)
{
    Registers = new ("LunoVMRegister", 0x20000000, 0) cLunoVar[func.Chunk->getFunctions()->NumRegisters];
    Registers[0] = global;
    Registers[1] = gLunoNil;
    execute(func, retVar);
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", run__Q24luno7cLunoVMRCQ24luno9cLunoFuncRCQ24luno10cLunoTableRCQ24luno8cLunoVarRQ24luno8cLunoVar);
#ifdef SKIP_ASM
void luno::cLunoVM::run(const cLunoFunc& func, const cLunoTable& global, const cLunoVar& args, cLunoVar& retVar)
{
    Registers = new ("LunoVMRegister", 0x20000000, 0) cLunoVar[func.Chunk->getFunctions()->NumRegisters];
    Registers[0] = global;
    Registers[1] = args;
    execute(func, retVar);
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", execute__Q24luno7cLunoVMRCQ24luno9cLunoFuncRQ24luno8cLunoVar);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Runs a function until it returns or its chunk's code ends, then frees the registers. The arguments of C functions
// have a stack of their own; a script function gets a virtual machine of its own.
void luno::cLunoVM::execute(const cLunoFunc& func, cLunoVar& retVar)
{
    const tChunkHeader* chunk = func.Chunk;
    const tFunctionRecord* record = chunk->getFunctions();
    record += func.FuncNum;
    const tOpCode* block = (const tOpCode*)(chunk + 1);
    int numOpCodes = (chunk->FunctionOffset - sizeof(tChunkHeader)) / sizeof(tOpCode);
    cLunoCArg* argStack = 0;
    int argDepth = 0;
    int argDepthMax = record->NumCallParams;

    if (argDepthMax > 0) {
        argStack = new ("LunoVMCallParam", 0xA0000000, 0) cLunoCArg[argDepthMax];
    }
    int index = record->StartAddress;
    while (index < numOpCodes) {
        tOpCode op = block[index++];
        switch (op.ABC.Op) {
        case kLunoOp_PushArg:
            argStack[argDepth].Index = op.ABC.A;
            argStack[argDepth].Arg = Registers[op.ABC.B];
            argDepth++;
            break;
        case kLunoOp_LoadFloat: {
            tOpCode arg = block[index++];
            Registers[op.ABC.A] = arg.Float;
            break;
        }
        case kLunoOp_LoadInt: {
            tOpCode arg = block[index++];
            Registers[op.ABC.A] = arg.Int;
            break;
        }
        case kLunoOp_JumpIfTrue:
            if (Registers[op.ABC.A].isTrue()) {
                index = op.Jump.Target;
            }
            break;
        case kLunoOp_JumpIfFalse:
            if (Registers[op.ABC.A].isFalse()) {
                index = op.Jump.Target;
            }
            break;
        case kLunoOp_Jump:
            index = op.Jump.Target;
            break;
        case kLunoOp_Not:
            Registers[op.ABC.A] = !Registers[op.ABC.B];
            break;
        case kLunoOp_Neg:
            Registers[op.ABC.A] = -Registers[op.ABC.B];
            break;
        case kLunoOp_Equal:
            Registers[op.ABC.A] = Registers[op.ABC.B] == Registers[op.ABC.C];
            break;
        case kLunoOp_NotEqual:
            Registers[op.ABC.A] = Registers[op.ABC.B] != Registers[op.ABC.C];
            break;
        case kLunoOp_GreaterEqual:
            Registers[op.ABC.A] = Registers[op.ABC.B] >= Registers[op.ABC.C];
            break;
        case kLunoOp_Greater:
            Registers[op.ABC.A] = Registers[op.ABC.B] > Registers[op.ABC.C];
            break;
        case kLunoOp_LessEqual:
            Registers[op.ABC.A] = Registers[op.ABC.B] <= Registers[op.ABC.C];
            break;
        case kLunoOp_Less:
            Registers[op.ABC.A] = Registers[op.ABC.B] < Registers[op.ABC.C];
            break;
        case kLunoOp_Or:
            Registers[op.ABC.A] = Registers[op.ABC.B] || Registers[op.ABC.C];
            break;
        case kLunoOp_And:
            Registers[op.ABC.A] = Registers[op.ABC.B] && Registers[op.ABC.C];
            break;
        case kLunoOp_Move:
            Registers[op.ABC.A] = Registers[op.ABC.B];
            break;
        case kLunoOp_Add:
            Registers[op.ABC.A] = Registers[op.ABC.B] + Registers[op.ABC.C];
            break;
        case kLunoOp_Sub:
            Registers[op.ABC.A] = Registers[op.ABC.B] - Registers[op.ABC.C];
            break;
        case kLunoOp_Mul:
            Registers[op.ABC.A] = Registers[op.ABC.B] * Registers[op.ABC.C];
            break;
        case kLunoOp_Div:
            Registers[op.ABC.A] = Registers[op.ABC.B] / Registers[op.ABC.C];
            break;
        case kLunoOp_Mod:
            Registers[op.ABC.A] = Registers[op.ABC.B] % Registers[op.ABC.C];
            break;
        case kLunoOp_Pow:
            Registers[op.ABC.A] = Registers[op.ABC.B] ^ Registers[op.ABC.C];
            break;
        case kLunoOp_Call:
            if (Registers[op.ABC.B].Type != eLunoVar_Nil) {
                cLunoVar& args = Registers[op.ABC.C];
                cLunoVM vm;
                vm.run(Registers[op.ABC.B].castFunc(), Registers[0].castTable(), args, Registers[op.ABC.A]);
            } else {
                lunoMessages();
            }
            break;
        case kLunoOp_CallC:
#ifdef HOST
            if (PC_HOOK_HANDLED(wscript_callc, op.CCall.CFunc, op.CCall.NumArgs, &argStack[argDepth - op.CCall.NumArgs],
                                &Registers[op.CCall.Ret])) {
                argDepth -= op.CCall.NumArgs;           // PC: a Jam pickup's take for one rider (index/net/jampickups)
                break;
            }
#endif /* HOST */
            Registers[op.CCall.Ret] = gLunoCFuncHooks[op.CCall.CFunc](
                op.CCall.NumArgs, &argStack[argDepth - op.CCall.NumArgs]);
            argDepth -= op.CCall.NumArgs;
            break;
        case kLunoOp_TableSet:
            Registers[op.ABC.A].castTable().set(Registers[op.ABC.B], Registers[op.ABC.C]);
            break;
        case kLunoOp_TableAppend:
            Registers[op.ABC.A].castTable().set(Registers[op.ABC.B], Registers[op.ABC.C]);
            Registers[op.ABC.B].Data.Index++;
            break;
        case kLunoOp_Move2:
            Registers[op.ABC.A] = Registers[op.ABC.B];
            break;
        case kLunoOp_LoadIndex: {
            unsigned int arg = block[index++].Raw;
            Registers[op.ABC.A] = arg;
            break;
        }
        case kLunoOp_LoadInt2: {
            tOpCode arg = block[index++];
            Registers[op.ABC.A] = arg.Int;
            break;
        }
        case kLunoOp_LoadFunc: {
            cLunoFunc value((const char*)chunk, block[index++].Int);
            Registers[op.ABC.A] = value;
            break;
        }
        case kLunoOp_ForStep: {
            int target = block[index++].Int;
            int down = Registers[op.ABC.C] < cLunoVar(0.0f);
            if (down) {
                if (Registers[op.ABC.A] >= Registers[op.ABC.B]) {
                    Registers[op.ABC.A] += Registers[op.ABC.C];
                    index = target;
                }
            } else {
                if (Registers[op.ABC.A] <= Registers[op.ABC.B]) {
                    Registers[op.ABC.A] += Registers[op.ABC.C];
                    index = target;
                }
            }
            break;
        }
        case kLunoOp_TableGet:
            Registers[op.ABC.A] = Registers[op.ABC.B].castTable().get(Registers[op.ABC.C]);
            break;
        case kLunoOp_NewTable:
            Registers[op.ABC.A] = *new ("cLunoTable", 0x20000000, 0) cLunoTable(32);
            break;
        case kLunoOp_LoadNil:
            Registers[op.ABC.A] = gLunoNil;
            break;
        case kLunoOp_Return:
            retVar = Registers[op.ABC.A];
            index = numOpCodes;
            break;
        case kLunoOp_PushInt: {
            tOpCode arg = block[index++];
            argStack[argDepth].Index = op.ABC.A;
            argStack[argDepth].Arg = arg.Int;
            argDepth++;
            break;
        }
        case kLunoOp_PushFloat: {
            tOpCode arg = block[index++];
            argStack[argDepth].Index = op.ABC.A;
            argStack[argDepth].Arg = arg.Float;
            argDepth++;
            break;
        }
        case kLunoOp_PushInt2: {
            tOpCode arg = block[index++];
            argStack[argDepth].Index = op.ABC.A;
            argStack[argDepth].Arg = arg.Int;
            argDepth++;
            break;
        }
        case kLunoOp_PushSmallInt:
            argStack[argDepth].Index = op.ABC.A;
            argStack[argDepth].Arg = op.ABC.B;
            argDepth++;
            break;
        case kLunoOp_PushSmallFloat:
            argStack[argDepth].Index = op.ABC.A;
            argStack[argDepth].Arg = (float)op.ABC.B;
            argDepth++;
            break;
        case kLunoOp_ReturnNil:
            retVar = gLunoNil;
            index = numOpCodes;
            break;
        }
    }
    delete[] argStack;
    delete[] Registers;
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", writeToReplayFrame__CQ24luno9cLunoFuncP14cBxReplayFramePCc);
#ifdef SKIP_ASM
void luno::cLunoFunc::writeToReplayFrame(cBxReplayFrame* data, const char* base) const
{
    int offset = (const char*)Chunk - base;
    data->write((const char*)&offset, sizeof(offset));
    int funcNum = FuncNum;
    data->write((const char*)&funcNum, sizeof(funcNum));
}
#endif

//100%
INCLUDE_ASM("luno/lunovm", readFromReplayFrame__Q24luno9cLunoFuncP14cBxReplayFramePCc);
#ifdef SKIP_ASM
void luno::cLunoFunc::readFromReplayFrame(cBxReplayFrame* data, const char* base)
{
    int offset;
    data->read((char*)&offset, sizeof(offset));
    Chunk = (const tChunkHeader*)(base + offset);
    int funcNum;
    data->read((char*)&funcNum, sizeof(funcNum));
    FuncNum = funcNum;
}
#endif
