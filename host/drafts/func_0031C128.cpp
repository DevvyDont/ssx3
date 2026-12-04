extern float D_004A3EE0;
extern float D_004A3EE4;
extern float D_004A3EE8;
extern float D_004A3EEC;

static inline float poly_31C128(float y)
{
    return y * (D_004A3EE0 + y * (D_004A3EE4 + y * (D_004A3EE8 + y * D_004A3EEC)));
}

static inline float sqrt_31C128(float v)
{
    float r;
    // PORT: sqrt.s (sqrtf without errno check)
// host/drafts: the PS2 branch (#if EE_INLINE_ASM) is not vendored; the harness draft has it
    r = SqrtF(v);
    return r;
}

// asin(x): odd polynomial near 0, sqrt(1 - x^2) reduction near +-1.
extern "C" float func_0031C128(float x)
{
    if (x < -0.7071067690849304f) {
        float y = 1.0f - x * x;
        x = sqrt_31C128(y);
        return -1.5707963705062866f + x * (poly_31C128(y) + 1.0f);
    } else if (x > 0.7071067690849304f) {
        float y = 1.0f - x * x;
        x = sqrt_31C128(y);
        return 1.5707963705062866f - x * (poly_31C128(y) + 1.0f);
    } else {
        float y = x * x;
        return poly_31C128(y) * x + x;
    }
}
