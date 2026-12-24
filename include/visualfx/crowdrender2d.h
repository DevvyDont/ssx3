#ifndef CROWDRENDER2D_H
#define CROWDRENDER2D_H

#include "common.h"
#include "bx/memory.h"

// The ctor's retail name mangles an int parameter; it receives the allocated block.
int* cCrowdRender2D_cCrowdRender2D(int* block) __asm__("cCrowdRender2D_cCrowdRender2D__Fi");
void* cCrowdRender2D_constructCrowdAnim2D(void* param);
void cCrowdRender2D_init(int* self) __asm__("cCrowdRender2D_init__Fv");
void* cCrowdAnim2D_cCrowdAnim2D(void* memory, void* param_1);
int cCrowdRender2D_purge(int* param_1);

extern int cCrowdRender2D_mTargetAnimCrowdState[];

void cCrowdRender2D__cCrowdRender2D(int* param_1, int param_2);

#endif /* CROWDRENDER2D_H */