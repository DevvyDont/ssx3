#ifndef BX_BXUTIL_H
#define BX_BXUTIL_H

// bx/bxutil.cpp: its functions and data outside a class.

#include "common.h"

extern const uint AIrandom[];
extern const uint BXrandom[];
extern void* InitSeed[];

extern "C" uint cBxPseudoRng_NextInt(uint* state);
extern "C" void cBxPseudoRng_Seed(uint* state, uint seed);
float AIrandf(float low, float high);
float AIrangernd(float param_1, float param_2);
int GetHashValue32(const char* param_1) __asm__("GetHashValue32__FPc");
unsigned int AIrand();
unsigned int BXrand();
void AIgetseed(void* self);
void AIsetseed(void* self);
void BXsrand(uint seed);
void cRandom_init(void* self);

#endif // BX_BXUTIL_H
