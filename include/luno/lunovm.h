#ifndef LUNO_LUNOVM_H
#define LUNO_LUNOVM_H

// luno::cLunoVM: runs one function of a compiled Luno script. It is no more than the function's registers, which run
// allocates and execute frees, so callers build one on the stack for each call.

#include "layout.h"
#include "luno/lunofunc.h"
#include "luno/lunotable.h"
#include "luno/lunovar.h"

namespace luno {

class cLunoVM {
public:
    cLunoVar* Registers;            // 0x0 0: the globals, 1: the function's argument

    cLunoVM();
    ~cLunoVM() {}
    // Runs a function with the table it sees as its globals (and an argument), and gets what it returned.
    void run(const cLunoFunc& func, const cLunoTable& global, cLunoVar& retVar);
    void run(const cLunoFunc& func, const cLunoTable& global, const cLunoVar& args, cLunoVar& retVar);
    void execute(const cLunoFunc& func, cLunoVar& retVar);
};

CHECK_OFFSET(cLunoVM, Registers, 0x0);
CHECK_SIZE(cLunoVM, 0x4);

// The C functions a script can call, by number (wscript/wscriptfunc.cpp).
typedef cLunoVar (*tLunoCFunc)(int numArgs, cLunoCArg* args);
extern tLunoCFunc gLunoCFuncHooks[] __asm__("D_00441F38");

} // namespace luno

typedef luno::cLunoVM luno_cLunoVM;

extern "C" void func_00225DE8(int initialize, int priority);

#endif /* LUNO_LUNOVM_H */
