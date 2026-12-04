extern int (*D_0044FF9C_8598[])(void) __asm__("D_0044FF9C");

int func_003D8598(void) {
    int r;
    if (D_0044FF9C_8598[0] == 0) {
        r = 1;
    } else {
        r = D_0044FF9C_8598[0]();
    }
    return r;
}
