#ifndef LUNO_LUNOOP_H
#define LUNO_LUNOOP_H

// The Luno virtual machine's instructions.

#include "layout.h"

// What an instruction does; A, B and C are its registers. The names are ours, from cLunoVM::execute. Why the compiler
// has two codes each for a move, an int and an int argument is not known; 26 does nothing.
enum eLunoOpCode {
    kLunoOp_Jump = 0,               // pc = the jump target
    kLunoOp_JumpIfTrue = 1,         // jump when register A is true
    kLunoOp_JumpIfFalse = 2,        // jump when register A is false
    kLunoOp_Equal = 3,              // A = B == C
    kLunoOp_NotEqual = 4,           // A = B != C
    kLunoOp_GreaterEqual = 5,       // A = B >= C
    kLunoOp_Greater = 6,            // A = B > C
    kLunoOp_LessEqual = 7,          // A = B <= C
    kLunoOp_Less = 8,               // A = B < C
    kLunoOp_Or = 9,                 // A = B || C
    kLunoOp_And = 10,               // A = B && C
    kLunoOp_Move = 11,              // A = B
    kLunoOp_Add = 12,               // A = B + C
    kLunoOp_Sub = 13,               // A = B - C
    kLunoOp_Mul = 14,               // A = B * C
    kLunoOp_Div = 15,               // A = B / C
    kLunoOp_Pow = 16,               // A = B ^ C (always nil)
    kLunoOp_Mod = 17,               // A = B % C
    kLunoOp_TableSet = 18,          // table A[B] = C
    kLunoOp_Move2 = 19,             // A = B, as Move
    kLunoOp_LoadIndex = 20,         // A = the next word as an index
    kLunoOp_LoadInt2 = 21,          // A = the next word as an int, as LoadInt
    kLunoOp_LoadInt = 22,           // A = the next word as an int
    kLunoOp_LoadFloat = 23,         // A = the next word as a float
    kLunoOp_TableGet = 24,          // A = table B[C]
    kLunoOp_NewTable = 25,          // A = a new 32-slot table
    kLunoOp_Call = 27,              // A = script function B(C), on a fresh cLunoVM
    kLunoOp_TableAppend = 28,       // table A[B] = C, then B's index + 1
    kLunoOp_LoadFunc = 29,          // A = function (the next word) of this chunk
    kLunoOp_LoadNil = 30,           // A = nil
    kLunoOp_Return = 31,            // return A
    kLunoOp_PushArg = 32,           // push C-function argument (key A, register B)
    kLunoOp_CallC = 33,             // A = gLunoCFunctions[B](the last C arguments)
    kLunoOp_Not = 34,               // A = !B
    kLunoOp_Neg = 35,               // A = -B
    kLunoOp_ForStep = 36,           // numeric for-loop step: A += C and jump while A has not passed B
    kLunoOp_PushInt = 37,           // push argument (key A, the next word as an int)
    kLunoOp_PushFloat = 38,         // push argument (key A, the next word as a float)
    kLunoOp_PushInt2 = 39,          // as PushInt
    kLunoOp_PushSmallInt = 40,      // push argument (key A, byte B as an int)
    kLunoOp_PushSmallFloat = 41,    // push argument (key A, byte B as a float)
    kLunoOp_ReturnNil = 42          // return nil
};

// An instruction, or the word of data that follows one.
union tOpCode {
    unsigned int Raw;
    int Int;
    float Float;
    struct {
        unsigned char Op;
        unsigned char A;
        unsigned char B;
        unsigned char C;
    } ABC;
    struct {
        unsigned char Op;
        unsigned char A;
        unsigned short Target;
    } Jump;
    struct {
        unsigned char Op;
        unsigned char Ret;
        unsigned char CFunc;
        unsigned char NumArgs;
    } CCall;
};

CHECK_SIZE(tOpCode, 0x4);

#endif /* LUNO_LUNOOP_H */
