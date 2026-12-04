int func_003B43C0(int x, int y, int w) {
    int bit = (x & 8) << 1;
    int lo = (y & 7) + ((x & 0x30) >> 1);
    int t = (y & 0x38) + (x & 7);
    int wb = w >> 7;
    int yb = y >> 6;
    int xb = x >> 6;
    int by;
    if (xb < wb) {
        x = (xb << 6) + t;
        by = (yb << 6) + lo;
    } else {
        int ys;
        int lo2;
        x = ((xb - wb) << 6) + t;
        ys = yb << 6;
        lo2 = lo + 0x20;
        by = ys + lo2;
    }
    return ((by * w / 2 + x) << 5) | bit;
}
