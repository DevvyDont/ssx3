struct O_BEC8 { int f0; void (*fn)(struct O_BEC8 *); };
extern int D_0044E898_BEC8[] __asm__("D_0044E898");
extern int *D_00515D40_BEC8[] __asm__("SNDMIXI_fxDescPtr");
extern struct O_BEC8 **D_00515D44_BEC8[] __asm__("D_00515D44");
extern int *D_00515D48_BEC8[] __asm__("SNDMIXI_fxOutputSlots");
extern int D_00515D4C_BEC8[] __asm__("D_00515D4C");
extern int D_00515D50_BEC8[] __asm__("D_00515D50");
extern int D_00515D54_BEC8[] __asm__("D_00515D54");
extern char D_00515D80_BEC8[] __asm__("MIX_fxSendBuffer");
extern int D_005175F8_BEC8[] __asm__("D_005175F8");
extern int D_005175FC_BEC8[] __asm__("D_005175FC");
extern void func_003B5E98_BEC8(void *) __asm__("func_003B5E98");
extern int func_003C72F8_BEC8(int *, int) __asm__("func_003C72F8");
extern void func_00416210_BEC8(char *, int, int) __asm__("func_00416210");

void func_003CBEC8(void) {
    int n;
    int i;

    if (D_0044E898_BEC8[0] != 0) {
        n = func_003C72F8_BEC8(&D_00515D40_BEC8[0][D_00515D54_BEC8[0] + 1], 4);
        if (n != 0) {
            for (i = 0; i < n; i++) {
                if (D_00515D44_BEC8[0][i]->fn != 0) {
                    D_00515D44_BEC8[0][i]->fn(D_00515D44_BEC8[0][i]);
                    D_00515D44_BEC8[0][i]->fn = 0;
                }
                if (D_00515D44_BEC8[0][i] != 0) {
                    func_003B5E98_BEC8(D_00515D44_BEC8[0][i]);
                    D_00515D44_BEC8[0][i] = 0;
                }
            }
        }
        if (D_00515D44_BEC8[0] != 0) {
            func_003B5E98_BEC8(D_00515D44_BEC8[0]);
            D_00515D44_BEC8[0] = 0;
        }
        for (i = 0; i < 6; i++) {
            if (D_00515D48_BEC8[0][i] != 0) {
                D_00515D48_BEC8[0][i] = 0;
            }
        }
        if (D_00515D48_BEC8[0] != 0) {
            func_003B5E98_BEC8(D_00515D48_BEC8[0]);
            D_00515D48_BEC8[0] = 0;
        }
        D_0044E898_BEC8[0] = 0;
        D_005175FC_BEC8[0] = 0;
        D_00515D50_BEC8[0] = 0;
        D_005175F8_BEC8[0] = (D_00515D4C_BEC8[0] = 0);
        func_00416210_BEC8(D_00515D80_BEC8, 0, 0x800);
    }
}
