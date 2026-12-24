#ifndef RENDER_BXPS2INTC_H
#define RENDER_BXPS2INTC_H

// render/bxps2intc.cpp: its functions and data outside a class.

struct tIntcHandlerTable;

extern "C" void tIntcHandlerTable_clearCounters(tIntcHandlerTable* self);
extern "C" void tIntcHandlerTable_installRenderHandlers(tIntcHandlerTable* self);
extern "C" void* tIntcHandlerTable_removeIntcHandler(tIntcHandlerTable* self, int ch);
extern "C" void* tIntcHandlerTable_removeRenderHandlers(tIntcHandlerTable* self);
void func_00361F90(void* self);
void* tIntcHandlerTable_shutdown(void* self);

#endif // RENDER_BXPS2INTC_H
