#ifndef RENDER_BXPS2DS_H
#define RENDER_BXPS2DS_H

// render/bxps2ds.cpp: its functions and data outside a class.

extern "C" int intc_handleVif1();
extern "C" int intc_handleVu1();
extern "C" void restoreFpuRegisters(void* buf);
extern "C" void saveFpuRegisters(void* buf);

#endif // RENDER_BXPS2DS_H
