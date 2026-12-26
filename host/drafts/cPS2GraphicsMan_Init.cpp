// Sony EE kernel SemaParam / ThreadParam (eekernel.h). PORT/TODO: local until a shared SDK header exists.
struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    unsigned int attr;
    unsigned int option;
};
struct ThreadParam {
    int status;
    void* (*entry)(void*);
    void* stack;
    int stackSize;
    void* gpReg;
    int initPriority;
    int currentPriority;
    unsigned int attr;
    unsigned int option;
    int waitType;
    int waitId;
    int wakeupCount;
};
enum { kTHS_DORMANT = 0x10 };

// The VU0 helper context ($gp object; its first word is the VIF0 DMA channel, sceDmaGetChan(0)).
struct sVu0Context {
    void* mDmaChan;
    int unk_4;
};
extern sVu0Context vu0_context;

extern "C" void* sceDmaGetChan(int id);
extern "C" void vu0_uploadProgramChainA(sVu0Context* ctx);
extern "C" void vu0_uploadProgramChainB(sVu0Context* ctx);
extern "C" void sceDevVif0Reset(void);
extern "C" void sceDevVu0Reset(void);
extern "C" void sceDevVu1Reset(void);
extern "C" void sceGsResetPath(void);
extern "C" int sceDmaReset(int enable);
extern "C" void* memset(void* p, int c, unsigned int n);
int CreateSema_view(SemaParam* param) __asm__("CreateSema");
int StartThread_view(int id, void* arg) __asm__("StartThread");
extern "C" int DisableIntc_i(int) __asm__("DisableIntc"); // Sony: int DisableIntc(int)
extern "C" int EnableIntc(int);
extern "C" void DisableDmac(int);
int EnableDmac_view(int) __asm__("EnableDmac");
int AddIntcHandler2_view(int cause, int (*handler)(int, void*), int next, void* arg) __asm__("AddIntcHandler2");
extern "C" int AddDmacHandler2(int channel, int (*handler)(int, void*), int next, void* arg);
extern "C" int intc_handleVblankStart(int cause, void* graphicsMan);
extern "C" int dmac_handleVif1End(int cause, void* graphicsMan);
void* dma_runKickThread(void* self);
extern "C" void func_0037BB10(cPS2GraphicsMan* self);
extern "C" void tIntcHandlerTable_init(void* table);
extern char cPS2GraphicsMan_intcHandlerTable[];
extern sDrawState sDrawState_s_defaultDrawState_Init __asm__("sDrawState_s_defaultDrawState");
extern char _gp_Init[] __asm__("D_004A30F0"); // the linker's _gp
extern float D_00504730[];
extern float D_00508380[];
extern float D_005083C0[];
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

// Compile helper: a tRGB built in an argument (EA's tRGB has an (r, g, b) constructor).
struct tRGBInit : tRGB {
    tRGBInit(float r, float g, float b) { R = r; G = g; B = b; }
};
// setBrightnessColour takes the colour by const reference (the call passes a temporary).
extern "C" void cPS2GraphicsMan_setBrightnessColour_ref(cPS2GraphicsMan* self, const tRGB& colour)
    __asm__("setBrightnessColour__15cPS2GraphicsManP4tRGB");

// Compile helper: tRect built in an argument (EA's tRect has a (x, y, w, h) constructor).
struct tRectInit : tRect {
    tRectInit(float x, float y, float w, float h) { X = x; Y = y; W = w; H = h; }
};

// cGraphicsMan slot 8, SetDTV(int enable), as retail calls it (no result).
typedef void tSetDTV(void* self, int enable);
// cGraphicsMan slot 24, SetViewportWindow1(const tRect& rect, int applyScreenOffset).
typedef void tSetViewportWindow1(void* self, const tRect& rect, int applyScreenOffset);

// PORT: PS2 hardware registers (DMAC, VIF1, GIF, GS CSR, scratchpad).
extern "C" void cPS2GraphicsMan_Init(cPS2GraphicsMan* self)
{
    int i;

    vu0_context.mDmaChan = sceDmaGetChan(0);
    vu0_uploadProgramChainA(&vu0_context);
    vu0_uploadProgramChainB(&vu0_context);
    self->mViewStackIdx = 0;
    self->mViewportDepth = 0;
    self->mViewportStack[0].mZBias = 0.0f;
    self->mCurrentView = self->mViewStack;
    self->mpScratchpad = (void*)0x70000000;
    self->CurrentDisplayMode = -1;
    sceDevVif0Reset();
    sceDevVu0Reset();
    sceDevVu1Reset();
    sceGsResetPath();
    sceDmaReset(1);
    self->mMatricesValid = 0;

    self->mpVifBuffRaw = new ("VifBuff", 0, 0) char[0x199940];
    self->mBuildIndex = 0;
    self->mVifBuffBase = ((unsigned int)self->mpVifBuffRaw + 0x7F) & ~0x7F;
    self->mVifCursor = self->mVifHalfStart = (ulong*)self->mVifBuffBase;
    self->mpGifBuffRaw = new ("GifBuff", 0, 0) char[0x4CC40];
    self->mGifBuildIndex = 0;
    self->mGifBuffBase = ((unsigned int)self->mpGifBuffRaw + 0x7F) & ~0x7F;
    self->mGifCursor = self->mGifHalfStart = (ulong*)self->mGifBuffBase;
    self->SetLensFXCallBack(0, 0);

    *(volatile unsigned int*)0x1000E010 = 0xA006;
    *(volatile unsigned int*)0x10009000 = 0x81;
    *(volatile unsigned int*)0x1000A000 = 0x81;
    *(volatile unsigned int*)0x10003000 = 1;
    *(volatile unsigned int*)0x10003C10 = 9;
    *(volatile unsigned int*)0x10003C20 = 0;
    for (int delay = 0; delay < 10000; delay++) {
    }
    ((unsigned long*)0x70000000)[1] = 0;
    *(volatile unsigned long*)0x70000000 = 0;
    while (*(volatile int*)0x10009000 & 0x100) {
    }
    *(volatile unsigned int*)0x10009010 = 0x80000000;
    *(volatile int*)0x10009020 = 1;
    *(volatile int*)0x10009000 = 0x101;
    while (*(volatile int*)0x10009000 & 0x100) {
    }
    do {
    } while (*(volatile int*)0x1000A000 & 0x100);
    do {
    } while (*(volatile int*)0x10003C00 & 0x1F000003);
    do {
    } while ((*(volatile unsigned long*)0x12001000 & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY);

    self->mKickState = 0;
    self->mBufState[0] = 0;
    self->mBufState[1] = 0;
    self->mInFlightIndex = -1;
    self->mQueuedIndex = 1;
    self->mMinFlipWait = 1;
    self->mVblankCounter = 0;

    SemaParam sema;
    memset(&sema, 0, sizeof(sema));
    sema.maxCount = 16;
    sema.initCount = 0;
    self->mKickSema = CreateSema_view(&sema);
    sema.maxCount = 1;
    sema.initCount = 1;
    self->mQueueMutex = CreateSema_view(&sema);

    ThreadParam thread;
    memset(&thread, 0, sizeof(thread));
    thread.status = kTHS_DORMANT;
    thread.entry = dma_runKickThread;
    thread.stackSize = sizeof(self->mKickThreadStack);
    thread.stack = self->mKickThreadStack;
    thread.gpReg = _gp_Init;
    thread.initPriority = 5;
    thread.currentPriority = 5;
    thread.attr = 0;
    thread.option = 0;
    self->mKickThreadId = CreateThread(&thread);

    DisableIntc_i(kINTC_VBLANK_S);
    self->mIntcHandlerId = AddIntcHandler2_view(kINTC_VBLANK_S, intc_handleVblankStart, 0, self);
    EnableIntc(kINTC_VBLANK_S);
    DisableDmac(kDMAC_VIF1);
    self->mDmacHandlerId = AddDmacHandler2(kDMAC_VIF1, dmac_handleVif1End, 0, self);
    EnableDmac_view(kDMAC_VIF1);
    StartThread_view(self->mKickThreadId, self);
    func_0037BB10(self);

    self->mpDeferMan = new ("DEFER MAN", 0, 0) cPS2DeferManager;
    self->mpDeferMan->buildPresetStates();
    cTextureMan* texMan = (cTextureMan*)cMemMan_alloc(0x6740, "TEX MAN", 0, 0);
    *(char**)(texMan->mMainHeap + 0x1FF0) = texMan->mMainHeap;
    *(char**)(texMan->mTempHeap + 0x1FF0) = texMan->mTempHeap;
    self->mTexMan = texMan;
    texMan->init();
    tIntcHandlerTable_init(cPS2GraphicsMan_intcHandlerTable);
    *self->m_pCurrentDrawState = sDrawState_s_defaultDrawState_Init;
    self->mDither = 1;
    int dither[16] = { 0, 4, 1, 5, 6, 2, 7, 3, 1, 5, 0, 4, 7, 3, 6, 2 };
    self->setDitherMatrix(dither);

    self->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
    self->mFilterEnabled = 1;
    float brightness = 1.0f;
    self->mScreenBrightness = brightness;
    cPS2GraphicsMan_setBrightnessColour_ref(self, tRGBInit(brightness, brightness, brightness));
    self->setScreenFade(0.0f);
    self->SetTVDisplayFormat(GM_FULLSCREEN);
#if RETAIL_VTABLES
    // A hand slot call until cGraphicsMan::SetDTV returns void (retail's base body is empty; this caller keeps no
    // result): slot 8, SetDTV(int enable).
    sVEntry<tSetDTV>* vtDTV = (sVEntry<tSetDTV>*)VPTR_OF(cGraphicsMan, self);
    vtDTV[8].fn(vthis(self, vtDTV[8]), 0);
    // A hand slot call: retail keeps &vt[24].fn (not &vt[24]) across the argument's calls, which a virtual call
    // does not reproduce (LEARNINGS, "g++ vcalls with branchy arguments").
    sVEntry<tSetViewportWindow1>* vt = (sVEntry<tSetViewportWindow1>*)VPTR_OF(cGraphicsMan, self);
    tSetViewportWindow1** setViewportWindow1 = &vt[24].fn;
    (*setViewportWindow1)(vthis(self, vt[24]),
                          tRectInit(0.0f, 0.0f, (float)(unsigned int)self->GetScreenWidth(),
                                    (float)(unsigned int)self->GetScreenHeight()),
                          1);
#else
    self->SetDTV(false);
    self->SetViewportWindow1(tRectInit(0.0f, 0.0f, (float)(unsigned int)self->GetScreenWidth(),
                                       (float)(unsigned int)self->GetScreenHeight()),
                             1);
#endif /* RETAIL_VTABLES */
    self->IdentityView();
    self->mShinyBoarder = 0;

    D_00504730[0] = 1.73f;
    D_00504730[1] = 0.5f;
    D_00504730[2] = 6.0f;
    D_00504730[3] = 0.0f;
    D_00504730[4] = -0.9486830234527588f;
    D_00504730[5] = 0.3162280023097992f;
    D_00504730[6] = -1.7300000190734863f;
    D_00504730[7] = 0.5f;
    D_00504730[8] = -6.0f;
    D_00508380[0] = 1.0f;
    D_00508380[1] = 1.0f;
    D_00508380[2] = 0.8500000238418579f;
    D_00508380[3] = 1.0f;
    D_00508380[4] = 0.6000000238418579f;
    D_00508380[5] = 0.6000000238418579f;
    D_00508380[6] = 0.699999988079071f;
    D_00508380[7] = 1.0f;
    D_00508380[8] = 0.30000001192092896f;
    D_00508380[9] = 0.5f;
    D_00508380[10] = 0.30000001192092896f;
    D_00508380[11] = 1.0f;
    D_00508380[12] = 0.15000000596046448f;
    D_00508380[13] = 0.15000000596046448f;
    D_00508380[14] = 0.15000000596046448f;
    D_00508380[15] = 128.0f;
    D_005083C0[0] = 1.0f;
    D_005083C0[1] = 1.0f;
    D_005083C0[2] = 1.0f;
    D_005083C0[3] = 1.0f;

    self->unk_6C50 = 0;
    for (int j = 3; j >= 0; j--) {
        self->unk_6C54[j] = 0;
    }
    self->mStripPacketStart = 0;
    self->mStripCursor = 0;
    for (i = 0; i < 2; i++) {
        self->RenderFullScreenEffects(i);
    }
    self->RenderFullScreenEffects(-1);
}
