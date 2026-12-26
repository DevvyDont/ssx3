#ifndef RENDER_ARGB_H
#define RENDER_ARGB_H

// EA's colour (type name from the preview's setColour__8cUIThingRC5tARGB). 16 bytes, only 4-byte aligned on the PS2
// (it sits at cUIThing+0x1C; copied with two ldl/ldr pairs). Members from On Tour's DWARF (struct tARGB: A R G B).
// Constructors and operator[] [O] (On Tour: tARGB(), tARGB(float ia, float ir, float ig, float ib), float&
// operator[](int i)): the default one is empty ([R] cPunchFX's constructor runs an empty loop over its tARGB array);
// the channel one stores through operator[] ([R] retail's temporaries: member initialisers or stores to A .. B move
// the temporary's address into a register, as in cSSXApp::init's white load indicator), so operator[] comes first.
struct tRGB;

struct tARGB {
    float A, R, G, B;
    tARGB() {}
    float& operator[](int i) { return (&A)[i]; }
    tARGB(float ia, float ir, float ig, float ib)
    {
        (*this)[0] = ia;
        (*this)[1] = ir;
        (*this)[2] = ig;
        (*this)[3] = ib;
    }
    explicit tARGB(const tRGB& c);      // opaque; with tRGB, in render/playerlights.h

    void set(float a, float r, float g, float b)
    {
        A = a;
        R = r;
        G = g;
        B = b;
    }
};

inline tARGB operator-(const tARGB& a, const tARGB& b) { return tARGB(a.A - b.A, a.R - b.R, a.G - b.G, a.B - b.B); }
inline tARGB operator+(const tARGB& a, const tARGB& b) { return tARGB(a.A + b.A, a.R + b.R, a.G + b.G, a.B + b.B); }
inline tARGB operator*(const tARGB& a, float s) { return tARGB(a.A * s, a.R * s, a.G * s, a.B * s); }

#endif
