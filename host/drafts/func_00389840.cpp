struct sPtQuadric_9840 {
    char pad_0x0[0x10];
    float c[9][4];                  // 0x10: xx, yy, zz, xy, xz, yz, x, y, z
};

struct sV_9CB8;
struct sMat3_9CB8;

// The unit now declares func_00389840 (later) with a t4Vector* first parameter; defined here under an alias bound to it.
extern "C" void func_00389840_raw(sV_9CB8* out, sMat3_9CB8* mat, int i0, int i1) __asm__("func_00389840");
extern "C" void func_00389840_raw(sV_9CB8* out, sMat3_9CB8* mat, int i0, int i1)
{
    sPtQuadric_9840* self = (sPtQuadric_9840*)out;
    const float* m = (const float*)mat;
    float a = m[0];
    float b = m[1];
    float c = m[2];
    float d = m[3];
    float e = m[4];
    float f = m[5];
    float g = m[6];
    float h = m[7];
    float k = m[8];
    for (int i = i0; i <= i1; i++) {
        float yy = self->c[1][i];
        float xx = self->c[0][i];
        float xy = self->c[3][i];
        float yz = self->c[5][i];
        float zz = self->c[2][i];
        float xz = self->c[4][i];
        float y = self->c[7][i];
        float x = self->c[6][i];
        float z = self->c[8][i];
        self->c[0][i] = yy * b * b + zz * c * c + xy * a * b + xx * a * a + yz * b * c + xz * a * c;
        self->c[1][i] = yz * e * f + xz * d * f + yy * e * e + zz * f * f + xx * d * d + xy * d * e;
        self->c[2][i] = zz * k * k + xz * g * k + xy * g * h + yy * h * h + xx * g * g + yz * h * k;
        self->c[3][i] = xy * d * b + 2.0f * yy * b * e + xz * a * f + 2.0f * zz * c * f + yz * e * c + yz * b * f + xz * d * c + xy * a * e + 2.0f * xx * a * d;
        self->c[4][i] = xy * g * b + yz * h * c + xy * a * h + xz * a * k + 2.0f * xx * a * g + 2.0f * yy * b * h + 2.0f * zz * c * k + xz * g * c + yz * b * k;
        self->c[5][i] = 2.0f * xx * d * g + xy * d * h + xz * g * f + 2.0f * zz * f * k + yz * h * f + xz * d * k + yz * e * k + xy * g * e + 2.0f * yy * e * h;
        self->c[6][i] = z * c + y * b + x * a;
        self->c[7][i] = x * d + z * f + y * e;
        self->c[8][i] = z * k + y * h + x * g;
    }
}
