extern "C" void func_0023C770(int* arr, unsigned int n) __asm__("shuffleIntArray");
extern char* cGameModeHandler_pManager_raw __asm__("cGameModeHandler_pManager");

struct sGM0023B0A8 {
    char pad0[0x18];
    int a18[10];
    int a40[10];
};

extern "C" void func_0023B0A8_impl(void) __asm__("func_0023B0A8");
extern "C" void func_0023B0A8_impl(void)
{
    int arr[10];
    int i;
    for (i = 0; i < 10; i++) {
        arr[i] = i;
    }
    func_0023C770(arr, 10);
    int n = 2;
    int* p = arr;
    sGM0023B0A8* gm0 = (sGM0023B0A8*)cGameModeHandler_pManager_raw;
    for (i = 0; i < 10; i++, p++) {
        int v = *p;
        sGM0023B0A8* g = gm0;
        int* list = g->a18;
        if (v != g->a18[0] && v != g->a18[1]) {
            if (n >= 10) {
                break;
            }
            int* q = list + n;
            *q = v;
            g->a40[n] = 0;
            n++;
        }
    }
}
