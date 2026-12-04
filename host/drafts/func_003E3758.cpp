/* ISO 9660 directory record (byte-packed; little-endian halves of the both-endian fields) */
struct IsoDirRec_3758 {
    signed char len;
    signed char ext_len;
    unsigned int lba;
    unsigned int lba_be;
    unsigned int size;
    unsigned int size_be;
    char date[7];
    unsigned char flags;
    char unit_size;
    char gap;
    short vol;
    short vol_be;
    signed char name_len;
    char name[1];
} __attribute__((packed));

struct IsoEntry_3758 {
    char path[0x100];
    unsigned int lba;
    unsigned int size;
};

struct sC40Read_3758 {              /* CDVD_state.f20 (struct sC40Read) */
    int f00;
    int f04;
    int f08;
    int f0C;                        /* sector */
    int f10;
    int f14;
    char *f18;
    int *f1C;
};
struct sC40_3758 {                  /* CDVD_state (struct sC40) */
    int f00;
    int f04;
    int f08;
    int f0C;
    int f10;
    int f14;
    int f18;
    int f1C;
    struct sC40Read_3758 f20;
};
extern struct sC40_3758 D_00519C40_3758 __asm__("CDVD_state");
extern char D_0051EC80[];
extern char CDVD_sectorBuffer[];
extern struct IsoEntry_3758 *D_00450C68_3758 __asm__("D_00450C68");
extern int D_00450C6C_3758 __asm__("D_00450C6C");

extern struct IsoDirRec_3758 *func_003E3618_3758(void) __asm__("func_003E3618");
extern void MEM_copy_3758(void *, void *, int) __asm__("MEM_copy");
extern void func_0041605C_3758(void *, void *, int) __asm__("func_0041605C");
extern void func_004162D0_3758(char *, char *) __asm__("func_004162D0");

/* Recursively adds a directory's files to the CD file table (D_00450C68). */
void func_003E3758(unsigned int lba, int nsect) {
    char name[16];
    char path[0x100];
    char sector[0x800];
    int saved;
    struct sC40Read_3758 *r;
    struct IsoDirRec_3758 *p;
    struct IsoEntry_3758 *e;

    r = &D_00519C40_3758.f20;
    saved = r->f0C;
    r->f0C = lba;
    p = func_003E3618_3758();
    p = (struct IsoDirRec_3758 *)((char *)p + p->len);
    p = (struct IsoDirRec_3758 *)((char *)p + p->len);
    for (;;) {
        if (p->len != 0) {
            if (p->flags & 2) {
                func_0041605C_3758(name, p->name, p->name_len);
                name[p->name_len] = '/';
                name[p->name_len + 1] = 0;
                strcpy(path, D_0051EC80);
                func_004162D0_3758(D_0051EC80, name);
                MEM_copy_3758(sector, CDVD_sectorBuffer, 0x800);
                func_003E3758(p->lba, (p->size + 0x7FF) >> 11);
                MEM_copy_3758(CDVD_sectorBuffer, sector, 0x800);
                strcpy(D_0051EC80, path);
            } else {
                MEM_copy_3758(name, p->name, p->name_len - 2);
                name[p->name_len - 2] = 0;
                if (name[p->name_len - 3] == '.') {
                    name[p->name_len - 3] = 0;
                }
                e = &D_00450C68_3758[D_00450C6C_3758];
                strcpy(e->path, D_0051EC80);
                func_004162D0_3758(e->path, name);
                e->lba = p->lba;
                e->size = p->size;
                D_00450C6C_3758++;
            }
            p = (struct IsoDirRec_3758 *)((char *)p + p->len);
        } else {
            if (--nsect == 0) {
                break;
            }
            r->f0C++;
            p = func_003E3618_3758();
        }
    }
    r->f0C = saved;
}
