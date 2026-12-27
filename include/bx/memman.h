#ifndef BX_MEMMAN_H
#define BX_MEMMAN_H

// The game's global operator delete: the routine at 0x00317E50 (bx/bxnew, retail label operator_delete__FPi).
// g++ 2.95 calls the global operator delete by the assembler name __builtin_delete (from `delete p` and from the
// deleting destructors' `if (flags & 1)` tail), so that name is bound to the retail routine here: an equate, no code
// (gas resolves the relocations to operator_delete__FPi and keeps __builtin_delete out of the symbol table).
// Only g++ 2.95 calls __builtin_delete: elsewhere (clang, the host) the equate would only add an undefined reference
// to the 2.95 name.
#if defined(__GNUC__) && __GNUC__ < 3 && !defined(__clang__)
__asm__("__builtin_delete = operator_delete__FPi");
#endif

extern char bxIop_powerOffThreadStack[];
extern int bxIop_powerOffSema;
extern int bxIop_powerOffThreadId;
extern int OutputChannelMask;

extern "C" int bxIop_loadModule(void* self, const char* name, int retry, int argLen, const char* args);
extern "C" void bxIop_loadMsifrpc(void* self);
extern "C" void bxIop_installPowerOffHandler(void* self);
extern "C" void bxIop_buildModulePath(void* self, char* out, const char* name);
extern "C" void bxIop_getModuleDir(void* self, char* out);
extern "C" void bxIop_initIop(void* self);
extern "C" void bxIop_onPowerOff(int sema);
extern "C" void bxIop_powerOffThread(int sema);
extern "C" void bxIop_rebootWithDnasImage(void* self);

#endif /* BX_MEMMAN_H */
