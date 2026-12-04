// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern char D_0048D840[];

// tMemBlock, tBlockGroup and cBlockMan come from bx/blockman.h (same layout as this draft's old copies).

extern "C" int func_00316A20(cBlockMan* self, int size) __asm__("cBlockMan_allignSize");   // cBlockMan::allignSize(int); retail symbol renamed

extern "C" void cBlockMan_init(cBlockMan* self, int num, const int (*numsize)[2], int allign)
{
    self->Allignment = allign;
    int hdr = func_00316A20(self, num * 16);
    self->MemorySize = hdr;
    for (int i = 0; i < num; i++) {
        self->MemorySize += numsize[i][0] * func_00316A20(self, numsize[i][1]);
    }
    char* mem = (char*)operator_new_tag(self->MemorySize, D_0048D840, 0, 0);
    self->NumGroups = num;
    char* p = mem + hdr;
    self->Groups = (tBlockGroup*)mem;
    self->Memory = mem;
    for (int i = 0; i < num; i++) {
        unsigned int size = func_00316A20(self, numsize[i][1]);
        int bytes = numsize[i][0] * size;
        self->Groups[i].Size = size;
        self->Groups[i].FreeBlocks = (tMemBlock*)p;
        self->Groups[i].MemBlock = p;
        self->Groups[i].MemBlockSize = bytes;
        int cnt = numsize[i][0];
        for (int j = 0; j < cnt - 1; j++) {
            ((tMemBlock*)(p + j * size))->Next = (tMemBlock*)(p + (j + 1) * size);
        }
        ((tMemBlock*)(p + size * (numsize[i][0] - 1)))->Next = 0;
        p += bytes;
    }
}
