#ifndef RENDER_VU1PROGRAMS_H
#define RENDER_VU1PROGRAMS_H

// Where the programs of the vector units start: the symbols are addresses in the units' own memory, eight bytes to an
// instruction (VIF_MSCAL). The names are the addresses. A pair is a program's start, which also reads the view's
// constants, and the place where any packet after the first comes in.

// Of the models' programs (kVifCode_Models).
extern char D_12B0[];       // triangle strips
extern char D_12B8[];
extern char D_2320[];       // grid meshes
extern char D_2358[];
extern char D_3A00[];       // the ribbons of board trails and wakes
extern char D_3A08[];
extern char D_3BF0[];       // cubic curves

// Of the particles' (kVifCode_Particles) and the snow's (kVifCode_Snow).
extern char D_0[];          // an emitter that stands still, or a box of snow flakes
extern char D_408[];        // a box of larger flakes
extern char D_510[];        // an emitter that moves
extern char D_A00[];        // the same with colours
extern char D_F10[];        // the same for an avalanche

// Of the characters'.
extern char D_70[];         // two that take the matrices in
extern char D_80[];
extern char D_398[];        // draws

// Of the patches'.
extern char D_1460[];       // sparkles

// The defer manager's packets that load the programs, and the constants of two of them.
extern char vu1_deferProgramChain1[];
extern char vu1_deferProgramChain2[];
extern char vu1_deferProgramChain3[];
extern char vu1_deferProgramChain4[];
extern char vu1_deferProgramChain5[];
extern char vu1_deferProgramChain6[];
extern char vu1_deferProgram1Constants[];
extern char vu1_deferProgram3Constants[];

// A program of VU0, the unit beside the processor: a box against the view (cPS2GraphicsMan::ClipBoundBox).
extern char D_570[];

#endif // RENDER_VU1PROGRAMS_H
