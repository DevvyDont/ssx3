#ifndef BX_PS2MAIN_H
#define BX_PS2MAIN_H

// bx/ps2main.cpp: its functions and data outside a class.

struct t4Vector;

extern int _gp;

extern "C" float det2x2(float mat00, float mat01, float mat10, float mat11);
extern "C" float det3x3(float mat00, float mat01, float mat02, float mat10, float mat11, float mat12, float mat20,
                        float mat21, float i);
extern "C" float det4x4(void* vm);
extern "C" float fCos(float x);
extern "C" float fSin(float x);
extern "C" void adjoint(void* vm);
extern "C" void fSinCos(float* sout, float* cout, float x);
extern "C" void systemInit();
extern "C" void t4mat_invert(void* mat);
extern "C" void tquat_prerotateto(t4Vector* quat, const t4Vector* fromVec, const t4Vector* toVec);

#endif // BX_PS2MAIN_H
