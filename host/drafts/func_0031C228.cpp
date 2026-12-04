extern float D_004A3EE0;
extern float D_004A3EE4;
extern float D_004A3EE8;
extern float D_004A3EEC;

static inline float poly_31C228(float y)
{
    return y * (D_004A3EE0 + y * (D_004A3EE4 + y * (D_004A3EE8 + y * D_004A3EEC)));
}

static inline float sqrt_31C228(float v)
{
    float r;
    // PORT: sqrt.s (sqrtf without errno check)
// host/drafts: the PS2 branch (#if EE_INLINE_ASM) is not vendored; the harness draft has it
    r = SqrtF(v);
    return r;
}

// atan(x) through the asin polynomial: asin(x / sqrt(1 + x^2)).
extern "C" float func_0031C228(float x)
{
    float r;
    if (x < -1.0f) {
        float y = 1.0f / (x * x + 1.0f);
        x = sqrt_31C228(y);
        r = x * (poly_31C228(y) + 1.0f) + -1.5707963705062866f;
    } else if (x > 1.0f) {
        float y = 1.0f / (x * x + 1.0f);
        x = sqrt_31C228(y);
        r = 1.5707963705062866f - x * (poly_31C228(y) + 1.0f);
    } else {
        float y = x * x;
        float d = y + 1.0f;
        y = y / d;
        float s = sqrt_31C228(y);
        r = s * (poly_31C228(y) + 1.0f);
        if (x < 0.0f)
            r = -r;
    }
    return r;
}
