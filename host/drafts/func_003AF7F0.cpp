extern "C" void f03B0_F0C8(void*, int) __asm__("RCMP_AV_SUBTITLE_SetPosY");
extern "C" void f03B8_F0C8(void*, int) __asm__("RCMP_AV_SUBTITLE_SetWidth");
extern "C" void f03C0_F0C8(void*, int) __asm__("RCMP_AV_SUBTITLE_SetHeight");
extern "C" void f03C8_F0C8(void*, unsigned int) __asm__("RCMP_AV_SUBTITLE_SetStrID");
extern "C" void f03D0_F0C8(void*, int) __asm__("RCMP_AV_SUBTITLE_SetFrameNumber");
// The unit's allocator view and constructor declaration when this draft was scored (retired there onto
// RCMP_RCMP_SYSTEM / RCMP_AV_SUBTITLE since), copied as they were.
struct sAlloc_F0C8 {
    void* (*alloc)(const char* tag, int size, int align, int d, int flags);
    void (*free)(void* p);
    int flags;
};
extern sAlloc_F0C8 D_00509430_F0C8 __asm__("RCMP_rcmp_sys");
extern "C" void* func_003B0340(void*) __asm__("RCMP_AV_SUBTITLE_AV_SUBTITLE");
extern char str_empty_q[];

extern "C" unsigned int strlen(const char* s);
extern "C" void func_003AF670(char** ps, unsigned int* plen, char** words, unsigned int* lens, unsigned int nwords, unsigned int* outIdx) __asm__("FindFirstCommand");
extern "C" int func_003AF560(unsigned char** pp, unsigned int* plen, int* out) __asm__("ReadNumber");
// The unit declares func_003AF428 returning unsigned int; this caller tests the result against -1 as an int.
extern "C" int f428_F7F0(char* s, unsigned int len) __asm__("FindJust");
extern "C" void func_003B03D8(void* row, int v) __asm__("RCMP_AV_SUBTITLE_SetJustifyX");
extern "C" void func_003B03E0(void* row, int v) __asm__("RCMP_AV_SUBTITLE_SetJustifyY");
extern "C" void func_003B03E8(void* row, int v) __asm__("RCMP_AV_SUBTITLE_SetShapeIndex");
// The unit declares func_003B03F0 with a signed char value; this caller passes the parsed int.
extern "C" void f03F0_F7F0(void* row, int v) __asm__("RCMP_AV_SUBTITLE_SetA");
// The unit declares func_003B03F8 with a signed char value; this caller passes the parsed int.
extern "C" void f03F8_F7F0(void* row, int v) __asm__("RCMP_AV_SUBTITLE_SetR");
// The unit declares func_003B0400 with a signed char value; this caller passes the parsed int.
extern "C" void f0400_F7F0(void* row, int v) __asm__("RCMP_AV_SUBTITLE_SetG");
// The unit declares func_003B0408 with a signed char value; this caller passes the parsed int.
extern "C" void f0408_F7F0(void* row, int v) __asm__("RCMP_AV_SUBTITLE_SetB");

// One row of the loaded table (0x34 bytes).
struct sRow_F7F0 {
    int f00;
    int f04;
    int f08;
    int f0C;
    unsigned int f10;
    int f14;
    int f18;
    int f1C;
    int f20;
    unsigned char f24;
    unsigned char f25;
    unsigned char f26;
    unsigned char f27;
    int pad28[3];
};

struct sTable_F7F0 {
    sRow_F7F0* rows;
    unsigned int count;
};

// The 13 column names (D_00495340).
struct sNames_F7F0 {
    char* e[13];
};
extern const sNames_F7F0 D_00495340;

// Index of the previous row (clamped to the first), whose values are the defaults for missing columns.
static inline int PrevRow_F7F0(unsigned int row)
{
    int r = (int)row - 1;
    if (r < 0) {
        r = 0;
    }
    return r;
}

// Tab-separated table parser: find the header line, allocate one row per data line,
// then parse each data line's columns into the rows (missing columns repeat the previous row).
extern "C" void func_003AF7F0(sTable_F7F0* self, char* text, unsigned int len)
{
    sNames_F7F0 names = D_00495340;
    unsigned int lens[13];
    int c0 = -1;
    int c1 = -1;
    int c4 = -1;
    int c5 = -1;
    int c6 = -1;
    int c7 = -1;
    int c8 = -1;
    int c2 = -1;
    int c3 = -1;
    int c9 = -1;
    int c10 = -1;
    int c11 = -1;
    int c12 = -1;
    unsigned int k;
    unsigned int i;
    int header = -1;
    int lines = 0;
    int lineStart;
    int saved;
    unsigned int idx;

    for (k = 0; k < 13; k++) {
        lens[k] = strlen(names.e[k]);
    }
    saved = 0;
    lineStart = 1;
    for (i = 0; i < len; i++) {
        char* s = &text[i];
        if (text[i] == '\t' || lineStart == 1) {
            lineStart = 0;
            if (header == -1) {
                char* q = s;
                unsigned int ql = len - i;
                func_003AF670(&q, &ql, names.e, lens, 13, &idx);
                if (idx != 0xFFFFFFFF) {
                    header = lines;
                }
            }
        }
        if (*s == '\n') {
            lines++;
            lineStart = 1;
        }
    }
    if (header == -1) {
        self->rows = 0;
        self->count = 0;
        return;
    }
    unsigned int count = lines - header - 1;
    {
        int n = count - 1;
        unsigned int* raw = (unsigned int*)D_00509430_F0C8.alloc(str_empty_q, count * 0x34 + 0x10, 0, 0, D_00509430_F0C8.flags);
        char* arr = (char*)raw + 0x10;
        char* p = arr;
        *raw = count;
        if (n != -1) {
            do {
                n--;
                func_003B0340(p);
                p += 0x34;
            } while (n != -1);
        }
        self->rows = (sRow_F7F0*)arr;
        self->count = count;
    }
    unsigned int col = 0;
    unsigned int ln = 0;
    for (i = 0; i < len; i++) {
        if (text[i] == '\n') {
            ln++;
        }
        if (ln == (unsigned int)header) {
            break;
        }
    }
    lineStart = 1;
    for (; i < len; i++) {
        char* s = text + i;
        if (*s == '\t' || lineStart == 1) {
            char* q = s;
            unsigned int ql = len - i;
            lineStart = 0;
            func_003AF670(&q, &ql, names.e, lens, 13, &idx);
            switch (idx) {
            case 0: c0 = col; break;
            case 1: c1 = col; break;
            case 2: c2 = col; break;
            case 3: c3 = col; break;
            case 4: c4 = col; break;
            case 5: c5 = col; break;
            case 6: c6 = col; break;
            case 7: c7 = col; break;
            case 8: c8 = col; break;
            case 9: c9 = col; break;
            case 10: c10 = col; break;
            case 11: c11 = col; break;
            case 12: c12 = col; break;
            }
            col++;
        }
        if (*s == '\n') {
            i++;
            lineStart = 1;
            break;
        }
    }
    col = 0;
    unsigned int row = 0;
    while (i < len) {
        char* s = text + i;
        if (*s == '\t' || lineStart == 1) {
            if (lineStart == 0) {
                i++;
            }
            unsigned int nextCol = col + 1;
            unsigned int n = 0;
            while (i + n < len && (unsigned int)((unsigned char)text[i + n] - 9) >= 2) {
                n++;
            }
            unsigned int end = i + n;
            if (end != len) {
                saved = text[end];
                text[end] = 0;
            }
            lineStart = 0;
            if (col == (unsigned int)c0) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f14;
                func_003AF560(&ptr, &plen, &val);
                f03D0_F0C8(&self->rows[row], val);
            } else if (col == (unsigned int)c1) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f10;
                func_003AF560(&ptr, &plen, &val);
                f03C8_F0C8(&self->rows[row], val);
            } else if (col == (unsigned int)c4) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f08;
                func_003AF560(&ptr, &plen, &val);
                f03B8_F0C8(&self->rows[row], val);
            } else if (col == (unsigned int)c5) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f0C;
                func_003AF560(&ptr, &plen, &val);
                f03C0_F0C8(&self->rows[row], val);
            } else if (col == (unsigned int)c6) {
                int v = f428_F7F0(text + i, len - i);
                if (v != -1) {
                    func_003B03D8(&self->rows[row], v);
                } else {
                    func_003B03D8(&self->rows[row], self->rows[PrevRow_F7F0(row)].f18);
                }
            } else if (col == (unsigned int)c7) {
                int v = f428_F7F0(text + i, len - i);
                if (v != -1) {
                    func_003B03E0(&self->rows[row], v);
                } else {
                    func_003B03E0(&self->rows[row], self->rows[PrevRow_F7F0(row)].f1C);
                }
            } else if (col == (unsigned int)c8) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f20;
                func_003AF560(&ptr, &plen, &val);
                func_003B03E8(&self->rows[row], val);
            } else if (col == (unsigned int)c2) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f00;
                func_003AF560(&ptr, &plen, &val);
                f03A8_F0C8(&self->rows[row], val);
            } else if (col == (unsigned int)c3) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f04;
                func_003AF560(&ptr, &plen, &val);
                f03B0_F0C8(&self->rows[row], val);
            } else if (col == (unsigned int)c9) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f24;
                func_003AF560(&ptr, &plen, &val);
                f03F0_F7F0(&self->rows[row], val);
            } else if (col == (unsigned int)c10) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f25;
                func_003AF560(&ptr, &plen, &val);
                f03F8_F7F0(&self->rows[row], val);
            } else if (col == (unsigned int)c11) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f26;
                func_003AF560(&ptr, &plen, &val);
                f0400_F7F0(&self->rows[row], val);
            } else if (col == (unsigned int)c12) {
                unsigned char* ptr = (unsigned char*)text + i;
                unsigned int plen = len - i;
                int val = self->rows[PrevRow_F7F0(row)].f27;
                func_003AF560(&ptr, &plen, &val);
                f0408_F7F0(&self->rows[row], val);
            }
            col = nextCol;
            if (end != len) {
                text[end] = saved;
            }
        } else {
            i++;
            if (*s == '\n') {
                row++;
                self->rows[row < self->count - 1 ? row : self->count - 1] = self->rows[row - 1];
                col = 0;
                lineStart = 1;
            }
        }
    }
}
