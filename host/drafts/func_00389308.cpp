struct sSHRow_9308 {
    float c[4];
};

extern "C" void func_00389308(void* self, void* dst, float k, float x, float y, float z)
{
    float (*m)[4] = (float (*)[4])self;
    float* d = (float*)self;
    float* col = (float*)dst;
    float z2 = 3.0f * z * z - 1.0f;
    float x2y2 = x * x - y * y;
    int i;
    for (i = 0; i < 3; i++) {
        float c = col[i] * k;
        float sh[9];
        sh[0] = c * 0.2820949852466583f;
        float t1 = c * 0.48860299587249756f;
        sh[1] = t1 * y;
        sh[2] = t1 * z;
        sh[3] = t1 * x;
        float t2 = c * 1.0925480127334595f;
        sh[4] = t2 * x * y;
        sh[5] = t2 * y * z;
        sh[6] = c * 0.31539198756217957f * z2;
        sh[7] = t2 * x * z;
        sh[8] = c * 0.5462740063667297f * x2y2;
        *d += sh[0] * 0.886227011680603f - sh[6] * 0.24770799279212952f;
        m[1][i] += sh[8] * 0.4290429949760437f;
        m[2][i] -= sh[8] * 0.4290429949760437f;
        m[3][i] += sh[6] * 0.7431250214576721f;
        m[4][i] += sh[4] * 0.8580859899520874f;
        m[5][i] += sh[7] * 0.8580859899520874f;
        m[6][i] += sh[5] * 0.8580859899520874f;
        sSHRow_9308* v = (sSHRow_9308*)m[7];
        v->c[i] += sh[3] * 1.0233279466629028f;
        v = (sSHRow_9308*)m[8];
        v->c[i] += sh[1] * 1.0233279466629028f;
        v = (sSHRow_9308*)m[9];
        v->c[i] += sh[2] * 1.0233279466629028f;
        d++;
    }
}
