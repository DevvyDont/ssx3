struct G_A7B0 { char pad[0x175]; signed char f175; char pad2[0x1F0-0x176]; char *f1F0; };
struct E_A7B0 { char pad0[0x2B]; signed char f2B; char pad1[0x3A-0x2C]; short f3A; char pad2[0x42-0x3C]; short f42; char pad3[0x48-0x44]; float f48; char pad4[0x67-0x4C]; unsigned char f67; char pad5[0x70-0x68]; signed char *f70; char pad6[0x78-0x74]; signed char *f78; };
extern struct G_A7B0 D_0050A8E8_A7B0 __asm__("sndgs");
void func_003BA7B0(int idx) {
    struct E_A7B0 *p = (struct E_A7B0 *)(D_0050A8E8_A7B0.f1F0 + idx * 0x8C);
    p->f48 = (float)(p->f2B * p->f3A * p->f42) / 2048383.0f;
    if (p->f78) {
        p->f48 = p->f48 * (float)p->f78[p->f67] / 127.0f;
    }
    if (p->f70) {
        p->f48 = (float)p->f70[(int)(p->f48 * 127.0f)];
    }
    p->f48 = p->f48 * (float)D_0050A8E8_A7B0.f175 / 127.0f;
}
