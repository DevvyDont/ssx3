#ifndef LUNO_LUNOVM_H
#define LUNO_LUNOVM_H

// luno::cLunoVM: runs one function of a compiled Luno script (src/luno/lunovm.cpp). It is no more than the function's
// registers, which run allocates and execute frees, so callers build one on the stack for each call.

#include "layout.h"
#include "luno/lunofunc.h"
#include "luno/lunotable.h"
#include "luno/lunovar.h"

namespace luno {

class cLunoVM {
public:
    cLunoVar* Registers;            // 0x0

    cLunoVM() __asm__("__Q24luno7cLunoVM");      // [O]
    ~cLunoVM() {}
    // Runs a function with the table it sees as its globals, and gets what it returned.
    void run(const luno_cLunoFunc& func, const cLunoTable& table, cLunoVar& result)
        __asm__("run__Q24luno7cLunoVMRCQ24luno9cLunoFuncRCQ24luno10cLunoTableRQ24luno8cLunoVar"); // [O]
};

} // namespace luno

typedef luno::cLunoVM luno_cLunoVM;

CHECK_OFFSET(luno_cLunoVM, Registers, 0x0);
CHECK_SIZE(luno_cLunoVM, 0x4);

extern "C" void func_00225DE8(int initialize, int priority);

#endif /* LUNO_LUNOVM_H */
